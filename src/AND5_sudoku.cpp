#include "AND5_app.h"

#define AND5_SDK_BIT(p_Digit) ((WORD)(1u << (p_Digit)))

// State of a node in the variant tree (calc_decision in the 2019 version).
typedef enum _AND5_SDK_STATE
{
    AND5_NodeNew,       // not calculated yet (-1)
    AND5_NodeMiddle,    // calculated, a guess is necessary (1)
    AND5_NodeDead,      // contradiction (2)
    AND5_NodeSolved     // all cells are set (3)
} AND5_SDK_STATE;

typedef struct _AND5_SDK_BOARD
{
    AND5_SDK_GRID Grid;                             // gl_M
    WORD Marks[AND5_SDK_SIZE][AND5_SDK_SIZE];       // gl_V: candidates of an empty cell, bit d = digit d
} AND5_SDK_BOARD, *PAND5_SDK_BOARD;

typedef struct _AND5_SDK_NODE
{
    AND5_SDK_STATE State;
    BOOL Expanded;
    AND5_SDK_BOARD Board;
} AND5_SDK_NODE, *PAND5_SDK_NODE;

static ULONG AND5_SdkBitCount(_In_ WORD p_Marks)
{
    ULONG count = 0;

    while (p_Marks)
    {
        p_Marks = (WORD)(p_Marks & (p_Marks - 1));
        count++;
    }

    return count;
}

static ULONG AND5_SdkFirstDigit(_In_ WORD p_Marks)
{
    for (ULONG digit = 1; digit <= AND5_SDK_SIZE; digit++)
        if (p_Marks & AND5_SDK_BIT(digit))
            return digit;

    return 0;
}

// Block numbers: 0 1 2 / 3 4 5 / 6 7 8. Index in the block: the same order.
static VOID AND5_SdkBlockCell(_In_ ULONG p_Block, _In_ ULONG p_Index, _Out_ ULONG *p_Row, _Out_ ULONG *p_Col)
{
    *p_Row = (p_Block / 3) * 3 + p_Index / 3;
    *p_Col = (p_Block % 3) * 3 + p_Index % 3;
}

static ULONG AND5_SdkFilled(_In_ const AND5_SDK_BOARD *p_Board)
{
    ULONG filled = 0;

    for (ULONG row = 0; row < AND5_SDK_SIZE; row++)
        for (ULONG col = 0; col < AND5_SDK_SIZE; col++)
            if (p_Board->Grid.Cells[row][col])
                filled++;

    return filled;
}

// is_row_contains, is_col_contains, is_block_contains
static BOOL AND5_SdkIsFree(_In_ const AND5_SDK_BOARD *p_Board, _In_ ULONG p_Row, _In_ ULONG p_Col, _In_ ULONG p_Digit)
{
    ULONG row0 = p_Row - p_Row % 3;
    ULONG col0 = p_Col - p_Col % 3;

    for (ULONG i = 0; i < AND5_SDK_SIZE; i++)
    {
        if (p_Board->Grid.Cells[p_Row][i] == p_Digit || p_Board->Grid.Cells[i][p_Col] == p_Digit)
            return FALSE;
        if (p_Board->Grid.Cells[row0 + i / 3][col0 + i % 3] == p_Digit)
            return FALSE;
    }

    return TRUE;
}

static BOOL AND5_SdkSee(_In_ BYTE p_Digit, _Inout_ WORD *p_Seen)
{
    if (!p_Digit)
        return TRUE;

    if (p_Digit > AND5_SDK_SIZE || (*p_Seen & AND5_SDK_BIT(p_Digit)))
        return FALSE;

    *p_Seen = (WORD)(*p_Seen | AND5_SDK_BIT(p_Digit));
    return TRUE;
}

// step_1_1_clear_gl_V + step_1_1_fill_gl_V
static VOID AND5_SdkFillMarks(_Inout_ PAND5_SDK_BOARD p_Board)
{
    for (ULONG row = 0; row < AND5_SDK_SIZE; row++)
    {
        for (ULONG col = 0; col < AND5_SDK_SIZE; col++)
        {
            p_Board->Marks[row][col] = 0;

            if (p_Board->Grid.Cells[row][col])
                continue;

            for (ULONG digit = 1; digit <= AND5_SDK_SIZE; digit++)
                if (AND5_SdkIsFree(p_Board, row, col, digit))
                    p_Board->Marks[row][col] = (WORD)(p_Board->Marks[row][col] | AND5_SDK_BIT(digit));
        }
    }
}

// attach_correction. The digit is also removed from the candidates of its row, column and block,
// so the next steps do not use an old candidate.
static VOID AND5_SdkSet(_Inout_ PAND5_SDK_BOARD p_Board, _In_ ULONG p_Row, _In_ ULONG p_Col, _In_ ULONG p_Digit)
{
    WORD keep = (WORD)~AND5_SDK_BIT(p_Digit);
    ULONG row0 = p_Row - p_Row % 3;
    ULONG col0 = p_Col - p_Col % 3;

    p_Board->Grid.Cells[p_Row][p_Col] = (BYTE)p_Digit;
    p_Board->Marks[p_Row][p_Col] = 0;

    for (ULONG i = 0; i < AND5_SDK_SIZE; i++)
    {
        p_Board->Marks[p_Row][i] = (WORD)(p_Board->Marks[p_Row][i] & keep);
        p_Board->Marks[i][p_Col] = (WORD)(p_Board->Marks[i][p_Col] & keep);
        p_Board->Marks[row0 + i / 3][col0 + i % 3] = (WORD)(p_Board->Marks[row0 + i / 3][col0 + i % 3] & keep);
    }
}

// step_1_1_check_corrections, step_2_2: a digit with only one place in a block goes to this place.
static ULONG AND5_SdkBlockSingles(_Inout_ PAND5_SDK_BOARD p_Board)
{
    ULONG changes = 0;
    ULONG count;
    ULONG row;
    ULONG col;
    ULONG lastRow;
    ULONG lastCol;

    for (ULONG block = 0; block < AND5_SDK_SIZE; block++)
    {
        for (ULONG digit = 1; digit <= AND5_SDK_SIZE; digit++)
        {
            count = 0;
            lastRow = 0;
            lastCol = 0;

            for (ULONG index = 0; index < AND5_SDK_SIZE; index++)
            {
                AND5_SdkBlockCell(block, index, &row, &col);

                if (p_Board->Marks[row][col] & AND5_SDK_BIT(digit))
                {
                    count++;
                    lastRow = row;
                    lastCol = col;
                }
            }

            if (count == 1)
            {
                AND5_SdkSet(p_Board, lastRow, lastCol, digit);
                changes++;
            }
        }
    }

    return changes;
}

// step_1_1: fresh candidates, then block singles. Again while a digit is set.
static VOID AND5_SdkFillAndSet(_Inout_ PAND5_SDK_BOARD p_Board)
{
    do
    {
        AND5_SdkFillMarks(p_Board);
    } while (AND5_SdkBlockSingles(p_Board));
}

// step_2_1: a digit with two places in a block, on one row or one column.
// The digit is not possible in the rest of this row or column.
static VOID AND5_SdkPointingPairs(_Inout_ PAND5_SDK_BOARD p_Board)
{
    ULONG rows[2];
    ULONG cols[2];
    ULONG count;
    ULONG row;
    ULONG col;
    WORD keep;

    for (ULONG block = 0; block < AND5_SDK_SIZE; block++)
    {
        for (ULONG digit = 1; digit <= AND5_SDK_SIZE; digit++)
        {
            count = 0;
            rows[0] = rows[1] = 0;
            cols[0] = cols[1] = 0;

            for (ULONG index = 0; index < AND5_SDK_SIZE; index++)
            {
                AND5_SdkBlockCell(block, index, &row, &col);

                if (p_Board->Marks[row][col] & AND5_SDK_BIT(digit))
                {
                    if (count < 2)
                    {
                        rows[count] = row;
                        cols[count] = col;
                    }
                    count++;
                }
            }

            if (count != 2)
                continue;

            keep = (WORD)~AND5_SDK_BIT(digit);

            for (ULONG i = 0; i < AND5_SDK_SIZE; i++)
            {
                if (rows[0] == rows[1] && i / 3 != cols[0] / 3)
                    p_Board->Marks[rows[0]][i] = (WORD)(p_Board->Marks[rows[0]][i] & keep);
                if (cols[0] == cols[1] && i / 3 != rows[0] / 3)
                    p_Board->Marks[i][cols[0]] = (WORD)(p_Board->Marks[i][cols[0]] & keep);
            }
        }
    }
}

// step_2_3: a cell with one candidate gets it.
static VOID AND5_SdkNakedSingles(_Inout_ PAND5_SDK_BOARD p_Board)
{
    for (ULONG row = 0; row < AND5_SDK_SIZE; row++)
        for (ULONG col = 0; col < AND5_SDK_SIZE; col++)
            if (!p_Board->Grid.Cells[row][col] && AND5_SdkBitCount(p_Board->Marks[row][col]) == 1)
                AND5_SdkSet(p_Board, row, col, AND5_SdkFirstDigit(p_Board->Marks[row][col]));
}

// step_3_1: two digits that have the same two places in a block and no other places.
// The two cells keep only these two digits.
static VOID AND5_SdkHiddenPairs(_Inout_ PAND5_SDK_BOARD p_Board)
{
    WORD places[AND5_SDK_SIZE + 1];     // bit i = index i in the block
    WORD pair;
    ULONG row;
    ULONG col;

    for (ULONG block = 0; block < AND5_SDK_SIZE; block++)
    {
        for (ULONG digit = 1; digit <= AND5_SDK_SIZE; digit++)
        {
            places[digit] = 0;

            for (ULONG index = 0; index < AND5_SDK_SIZE; index++)
            {
                AND5_SdkBlockCell(block, index, &row, &col);

                if (p_Board->Marks[row][col] & AND5_SDK_BIT(digit))
                    places[digit] = (WORD)(places[digit] | (1u << index));
            }
        }

        for (ULONG first = 1; first <= AND5_SDK_SIZE; first++)
        {
            if (AND5_SdkBitCount(places[first]) != 2)
                continue;

            for (ULONG second = first + 1; second <= AND5_SDK_SIZE; second++)
            {
                if (places[second] != places[first])
                    continue;

                pair = (WORD)(AND5_SDK_BIT(first) | AND5_SDK_BIT(second));

                for (ULONG index = 0; index < AND5_SDK_SIZE; index++)
                {
                    if (!(places[first] & (1u << index)))
                        continue;

                    AND5_SdkBlockCell(block, index, &row, &col);
                    p_Board->Marks[row][col] = (WORD)(p_Board->Marks[row][col] & pair);
                }
            }
        }
    }
}

// gl_do_calculation: the steps run again while they set new digits.
static VOID AND5_SdkCalculate(_Inout_ PAND5_SDK_BOARD p_Board)
{
    ULONG before;

    do
    {
        before = AND5_SdkFilled(p_Board);

        AND5_SdkFillAndSet(p_Board);        // step_1_1
        AND5_SdkPointingPairs(p_Board);     // step_2_1
        AND5_SdkBlockSingles(p_Board);      // step_2_2
        AND5_SdkNakedSingles(p_Board);      // step_2_3
        AND5_SdkHiddenPairs(p_Board);       // step_3_1
    } while (AND5_SdkFilled(p_Board) != before);
}

// gl_check_solution. A contradiction is a digit two times in a row, column or block,
// or an empty cell without candidates.
static AND5_SDK_STATE AND5_SdkCheck(_In_ const AND5_SDK_BOARD *p_Board)
{
    ULONG empty = 0;

    if (!AND5_SdkIsValid(&p_Board->Grid))
        return AND5_NodeDead;

    for (ULONG row = 0; row < AND5_SDK_SIZE; row++)
    {
        for (ULONG col = 0; col < AND5_SDK_SIZE; col++)
        {
            if (p_Board->Grid.Cells[row][col])
                continue;

            if (!p_Board->Marks[row][col])
                return AND5_NodeDead;

            empty++;
        }
    }

    return empty ? AND5_NodeMiddle : AND5_NodeSolved;
}

// gl_populate_middle_solutions: one child for each candidate of the cell with the fewest candidates.
// FALSE: AND5_SDK_MAX_NODES is reached.
static BOOL AND5_SdkExpand(_Inout_ PAND5_SDK_NODE p_Nodes, _Inout_ ULONG *p_Count, _In_ ULONG p_Index)
{
    PAND5_SDK_NODE node = &p_Nodes[p_Index];
    PAND5_SDK_NODE child;
    ULONG best = AND5_SDK_SIZE + 1;
    ULONG bestRow = 0;
    ULONG bestCol = 0;
    ULONG count;

    // Set first: a node that hits the limit is not expanded again.
    node->Expanded = TRUE;

    for (ULONG row = 0; row < AND5_SDK_SIZE; row++)
    {
        for (ULONG col = 0; col < AND5_SDK_SIZE; col++)
        {
            if (node->Board.Grid.Cells[row][col])
                continue;

            count = AND5_SdkBitCount(node->Board.Marks[row][col]);

            if (count < best)
            {
                best = count;
                bestRow = row;
                bestCol = col;
            }
        }
    }

    for (ULONG digit = 1; digit <= AND5_SDK_SIZE; digit++)
    {
        if (!(node->Board.Marks[bestRow][bestCol] & AND5_SDK_BIT(digit)))
            continue;

        if (*p_Count >= AND5_SDK_MAX_NODES)
            return FALSE;

        child = &p_Nodes[(*p_Count)++];
        child->State = AND5_NodeNew;
        child->Expanded = FALSE;
        child->Board = node->Board;
        AND5_SdkSet(&child->Board, bestRow, bestCol, digit);
    }

    return TRUE;
}

// gl_prepare_calculation: the last node that is not calculated.
static PAND5_SDK_NODE AND5_SdkFindNew(_In_ PAND5_SDK_NODE p_Nodes, _In_ ULONG p_Count)
{
    for (ULONG i = p_Count; i > 0; i--)
        if (p_Nodes[i - 1].State == AND5_NodeNew)
            return &p_Nodes[i - 1];

    return NULL;
}

BOOL AND5_SdkIsValid(_In_ const AND5_SDK_GRID *p_Grid)
{
    WORD rowSeen;
    WORD colSeen;
    WORD blockSeen;

    for (ULONG unit = 0; unit < AND5_SDK_SIZE; unit++)
    {
        rowSeen = 0;
        colSeen = 0;
        blockSeen = 0;

        for (ULONG i = 0; i < AND5_SDK_SIZE; i++)
        {
            if (!AND5_SdkSee(p_Grid->Cells[unit][i], &rowSeen) || !AND5_SdkSee(p_Grid->Cells[i][unit], &colSeen))
                return FALSE;
            if (!AND5_SdkSee(p_Grid->Cells[(unit / 3) * 3 + i / 3][(unit % 3) * 3 + i % 3], &blockSeen))
                return FALSE;
        }
    }

    return TRUE;
}

// gl_sudoku: a tree of variants. Each node is calculated with the steps.
// A node that needs a guess gets one child per candidate. All solutions are counted.
BOOL AND5_SdkSolve(_In_ const AND5_SDK_GRID *p_Grid, _Out_ PAND5_SDK_RESULT p_Result)
{
    PAND5_SDK_NODE nodes;
    PAND5_SDK_NODE node;
    ULONG count = 1;

    ZeroMemory(p_Result, sizeof(*p_Result));
    p_Result->Complete = TRUE;

    nodes = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, AND5_SDK_MAX_NODES * sizeof(AND5_SDK_NODE));
    if (!nodes)
        return FALSE;

    nodes[0].State = AND5_NodeNew;
    nodes[0].Board.Grid = *p_Grid;

    for (;;)
    {
        for (ULONG i = 0; i < count; i++)
            if (nodes[i].State == AND5_NodeMiddle && !nodes[i].Expanded && !AND5_SdkExpand(nodes, &count, i))
                p_Result->Complete = FALSE;

        node = AND5_SdkFindNew(nodes, count);
        if (!node)
            break;

        AND5_SdkCalculate(&node->Board);
        node->State = AND5_SdkCheck(&node->Board);

        if (node->State == AND5_NodeSolved)
        {
            if (!p_Result->Solutions)
                p_Result->First = node->Board.Grid;
            p_Result->Solutions++;
        }
    }

    p_Result->Nodes = count;
    HeapFree(GetProcessHeap(), 0, nodes);

    return TRUE;
}
