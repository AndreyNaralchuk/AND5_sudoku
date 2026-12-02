// The logic of this solver was first written in docs\sudoku.c (2019 console version, C++).
// This file is its port to C17. The functions have the names of sudoku.c with the prefix AND5_.

#include "AND5_app.h"

#define AND5_SDK_BIT(p_Digit) ((WORD)(1u << (p_Digit)))
#define AND5_SDK_DEAD_MISSING 3     // gl_check_solution: 1..3 empty cells = unsolved variant

// calc_decision of the 2019 version.
typedef enum _AND5_SDK_STATE
{
    AND5_NodeNew,       // -1: not checked or calculated yet
    AND5_NodeMiddle,    // 1: middle solution, a guess is necessary
    AND5_NodeDead,      // 2: end solution and unsolved variant
    AND5_NodeSolved     // 3: end solution SOLVED
} AND5_SDK_STATE;

typedef struct _AND5_SDK_BOARD
{
    AND5_SDK_GRID Grid;                         // gl_M; gl_I is Cells != 0
    WORD Marks[AND5_SDK_SIZE][AND5_SDK_SIZE];   // gl_V: bit d = digit d, always in ascending order
} AND5_SDK_BOARD, *PAND5_SDK_BOARD;

// gl_calc_stack
typedef struct _AND5_SDK_NODE
{
    AND5_SDK_STATE State;   // calc_decision
    ULONG Children;         // child_ids.size()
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

// gl_V[i][j].at(0): the smallest candidate.
static ULONG AND5_SdkFirstDigit(_In_ WORD p_Marks)
{
    for (ULONG digit = 1; digit <= AND5_SDK_SIZE; digit++)
        if (p_Marks & AND5_SDK_BIT(digit))
            return digit;

    return 0;
}

// block_to_coordinates. Blocks: 0 1 2 / 3 4 5 / 6 7 8 (1..9 in 2019). Cells in a block: the same order.
static VOID AND5_block_to_coordinates(_In_ ULONG p_Block, _In_ ULONG p_Index, _Out_ ULONG *p_Row, _Out_ ULONG *p_Col)
{
    *p_Row = (p_Block / 3) * 3 + p_Index / 3;
    *p_Col = (p_Block % 3) * 3 + p_Index % 3;
}

// is_row_contains
static BOOL AND5_is_row_contains(_In_ const AND5_SDK_BOARD *p_Board, _In_ ULONG p_Digit, _In_ ULONG p_Row)
{
    for (ULONG i = 0; i < AND5_SDK_SIZE; i++)
        if (p_Board->Grid.Cells[p_Row][i] == p_Digit)
            return TRUE;

    return FALSE;
}

// is_col_contains
static BOOL AND5_is_col_contains(_In_ const AND5_SDK_BOARD *p_Board, _In_ ULONG p_Digit, _In_ ULONG p_Col)
{
    for (ULONG i = 0; i < AND5_SDK_SIZE; i++)
        if (p_Board->Grid.Cells[i][p_Col] == p_Digit)
            return TRUE;

    return FALSE;
}

// is_block_contains: the block of the cell p_Row, p_Col.
static BOOL AND5_is_block_contains(_In_ const AND5_SDK_BOARD *p_Board, _In_ ULONG p_Digit, _In_ ULONG p_Row, _In_ ULONG p_Col)
{
    ULONG row0 = p_Row - p_Row % 3;
    ULONG col0 = p_Col - p_Col % 3;

    for (ULONG i = 0; i < AND5_SDK_SIZE; i++)
        if (p_Board->Grid.Cells[row0 + i / 3][col0 + i % 3] == p_Digit)
            return TRUE;

    return FALSE;
}

// do_V_del_char: 1 if the candidate is removed.
static ULONG AND5_do_V_del_char(_Inout_ PAND5_SDK_BOARD p_Board, _In_ ULONG p_Row, _In_ ULONG p_Col, _In_ ULONG p_Digit)
{
    if (!(p_Board->Marks[p_Row][p_Col] & AND5_SDK_BIT(p_Digit)))
        return 0;

    p_Board->Marks[p_Row][p_Col] = (WORD)(p_Board->Marks[p_Row][p_Col] & ~AND5_SDK_BIT(p_Digit));
    return 1;
}

// attach_correction. As in 2019, only the cell itself loses its candidates:
// its row, column and block keep the digit as a candidate until the next step_1_1.
static VOID AND5_attach_correction(_Inout_ PAND5_SDK_BOARD p_Board, _In_ ULONG p_Row, _In_ ULONG p_Col, _In_ ULONG p_Digit)
{
    p_Board->Grid.Cells[p_Row][p_Col] = (BYTE)p_Digit;
    p_Board->Marks[p_Row][p_Col] = 0;
}

// step_1_1_clear_gl_V + step_1_1_fill_gl_V
static VOID AND5_step_1_1_fill_gl_V(_Inout_ PAND5_SDK_BOARD p_Board)
{
    for (ULONG row = 0; row < AND5_SDK_SIZE; row++)
    {
        for (ULONG col = 0; col < AND5_SDK_SIZE; col++)
        {
            p_Board->Marks[row][col] = 0;

            if (p_Board->Grid.Cells[row][col])
                continue;

            for (ULONG digit = 1; digit <= AND5_SDK_SIZE; digit++)
                if (!AND5_is_row_contains(p_Board, digit, row) && !AND5_is_col_contains(p_Board, digit, col) &&
                    !AND5_is_block_contains(p_Board, digit, row, col))
                    p_Board->Marks[row][col] = (WORD)(p_Board->Marks[row][col] | AND5_SDK_BIT(digit));
        }
    }
}

// step_1_1_check_block: cells of the block with the candidate. p_Row, p_Col: the last of them.
// The digits of the block are not checked.
static ULONG AND5_step_1_1_check_block(_In_ const AND5_SDK_BOARD *p_Board, _In_ ULONG p_Block, _In_ ULONG p_Digit, _Out_ ULONG *p_Row, _Out_ ULONG *p_Col)
{
    ULONG count = 0;
    ULONG row;
    ULONG col;

    *p_Row = 0;
    *p_Col = 0;

    for (ULONG index = 0; index < AND5_SDK_SIZE; index++)
    {
        AND5_block_to_coordinates(p_Block, index, &row, &col);

        if (p_Board->Marks[row][col] & AND5_SDK_BIT(p_Digit))
        {
            *p_Row = row;
            *p_Col = col;
            count++;
        }
    }

    return count;
}

// step_2_1_num_contained_in_block: 0 if the digit is in the block already.
static ULONG AND5_step_2_1_num_contained_in_block(_In_ const AND5_SDK_BOARD *p_Board, _In_ ULONG p_Block, _In_ ULONG p_Digit)
{
    ULONG count = 0;
    ULONG row;
    ULONG col;

    for (ULONG index = 0; index < AND5_SDK_SIZE; index++)
    {
        AND5_block_to_coordinates(p_Block, index, &row, &col);

        if (p_Board->Grid.Cells[row][col] == p_Digit)
            return 0;
        if (p_Board->Marks[row][col] & AND5_SDK_BIT(p_Digit))
            count++;
    }

    return count;
}

// step_1_1: fresh candidates, then a digit with one place in a block goes to this place.
// Again while a digit is set.
static ULONG AND5_step_1_1(_Inout_ PAND5_SDK_BOARD p_Board)
{
    ULONG modifs = 0;
    ULONG changes;
    ULONG row;
    ULONG col;

    do
    {
        AND5_step_1_1_fill_gl_V(p_Board);
        changes = 0;

        // step_1_1_check_corrections
        for (ULONG block = 0; block < AND5_SDK_SIZE; block++)
        {
            for (ULONG digit = 1; digit <= AND5_SDK_SIZE; digit++)
            {
                if (AND5_step_1_1_check_block(p_Board, block, digit, &row, &col) == 1)
                {
                    AND5_attach_correction(p_Board, row, col, digit);
                    changes++;
                }
            }
        }

        modifs += changes;
    } while (changes);

    return modifs;
}

// step_2_1_if_they_are_in_one_line + step_2_1_do_correction: the two places of the digit in the block.
// On one row (or column) the digit is removed from the other cells of this row (or column).
static ULONG AND5_step_2_1_if_they_are_in_one_line(_Inout_ PAND5_SDK_BOARD p_Board, _In_ ULONG p_Block, _In_ ULONG p_Digit)
{
    ULONG modifs = 0;
    BOOL isFirst = FALSE;
    ULONG first[2] = { 0, 0 };      // row, col
    ULONG second[2] = { 0, 0 };
    ULONG row;
    ULONG col;

    for (ULONG index = 0; index < AND5_SDK_SIZE; index++)
    {
        AND5_block_to_coordinates(p_Block, index, &row, &col);

        if (!(p_Board->Marks[row][col] & AND5_SDK_BIT(p_Digit)))
            continue;

        if (!isFirst)
        {
            first[0] = row;
            first[1] = col;
            isFirst = TRUE;
        }
        else
        {
            second[0] = row;
            second[1] = col;
        }
    }

    if (first[0] == second[0])
    {
        for (ULONG i = 0; i < AND5_SDK_SIZE; i++)
            if (i != first[1] && i != second[1])
                modifs += AND5_do_V_del_char(p_Board, first[0], i, p_Digit);
    }
    else if (first[1] == second[1])
    {
        for (ULONG i = 0; i < AND5_SDK_SIZE; i++)
            if (i != first[0] && i != second[0])
                modifs += AND5_do_V_del_char(p_Board, i, first[1], p_Digit);
    }

    return modifs;
}

// step_2_1: a digit with two places in a block.
static ULONG AND5_step_2_1(_Inout_ PAND5_SDK_BOARD p_Board)
{
    ULONG modifs = 0;

    for (ULONG block = 0; block < AND5_SDK_SIZE; block++)
        for (ULONG digit = 1; digit <= AND5_SDK_SIZE; digit++)
            if (AND5_step_2_1_num_contained_in_block(p_Board, block, digit) == 2)
                modifs = AND5_step_2_1_if_they_are_in_one_line(p_Board, block, digit);     // as in 2019: "=", not "+="

    return modifs;
}

// step_2_2 + step_2_2_fill_num_in_block: a digit with one place in a block goes to this place.
static ULONG AND5_step_2_2(_Inout_ PAND5_SDK_BOARD p_Board)
{
    ULONG row;
    ULONG col;

    for (ULONG block = 0; block < AND5_SDK_SIZE; block++)
    {
        for (ULONG digit = 1; digit <= AND5_SDK_SIZE; digit++)
        {
            if (AND5_step_2_1_num_contained_in_block(p_Board, block, digit) != 1)
                continue;

            for (ULONG index = 0; index < AND5_SDK_SIZE; index++)
            {
                AND5_block_to_coordinates(block, index, &row, &col);

                if (p_Board->Grid.Cells[row][col] == digit)
                    break;
                if (p_Board->Marks[row][col] & AND5_SDK_BIT(digit))
                    AND5_attach_correction(p_Board, row, col, digit);
            }
        }
    }

    // As in 2019: the number of changes is not returned.
    return 0;
}

// step_2_3: a cell with one candidate gets it.
static ULONG AND5_step_2_3(_Inout_ PAND5_SDK_BOARD p_Board)
{
    ULONG modifs = 0;

    for (ULONG row = 0; row < AND5_SDK_SIZE; row++)
    {
        for (ULONG col = 0; col < AND5_SDK_SIZE; col++)
        {
            if (AND5_SdkBitCount(p_Board->Marks[row][col]) == 1)
            {
                AND5_attach_correction(p_Board, row, col, AND5_SdkFirstDigit(p_Board->Marks[row][col]));
                modifs++;
            }
        }
    }

    return modifs;
}

// Places of the digit in the block: bit i = index i in the block.
static WORD AND5_SdkBlockPlaces(_In_ const AND5_SDK_BOARD *p_Board, _In_ ULONG p_Block, _In_ ULONG p_Digit)
{
    WORD places = 0;
    ULONG row;
    ULONG col;

    for (ULONG index = 0; index < AND5_SDK_SIZE; index++)
    {
        AND5_block_to_coordinates(p_Block, index, &row, &col);

        if (p_Board->Marks[row][col] & AND5_SDK_BIT(p_Digit))
            places = (WORD)(places | (1u << index));
    }

    return places;
}

// step_3_1_correct_naked_pairs: two digits with the same two places in the block.
// The two cells keep only these two digits.
static ULONG AND5_step_3_1_correct_naked_pairs(_Inout_ PAND5_SDK_BOARD p_Board, _In_ ULONG p_Block)
{
    ULONG modifs = 0;
    WORD pairDigits = 0;    // cleaned_v: digits not in the block with two places
    WORD places;
    WORD keep;
    ULONG row;
    ULONG col;

    // step_3_1_is_block_contains_3: the digits that are not in the block
    for (ULONG digit = 1; digit <= AND5_SDK_SIZE; digit++)
    {
        BOOL found = FALSE;

        for (ULONG index = 0; index < AND5_SDK_SIZE; index++)
        {
            AND5_block_to_coordinates(p_Block, index, &row, &col);

            if (p_Board->Grid.Cells[row][col] == digit)
                found = TRUE;
        }

        if (!found && AND5_SdkBitCount(AND5_SdkBlockPlaces(p_Board, p_Block, digit)) == 2)
            pairDigits = (WORD)(pairDigits | AND5_SDK_BIT(digit));
    }

    // The pairs in ascending order. The places are read again: an earlier pair can remove a candidate.
    for (ULONG first = 1; first <= AND5_SDK_SIZE; first++)
    {
        if (!(pairDigits & AND5_SDK_BIT(first)))
            continue;

        for (ULONG second = first + 1; second <= AND5_SDK_SIZE; second++)
        {
            if (!(pairDigits & AND5_SDK_BIT(second)))
                continue;

            places = AND5_SdkBlockPlaces(p_Board, p_Block, first);
            if (places != AND5_SdkBlockPlaces(p_Board, p_Block, second))
                continue;

            keep = (WORD)(AND5_SDK_BIT(first) | AND5_SDK_BIT(second));

            // With one place left, 2019 also cleaned gl_V[-1][-1] (out of the array). This cell is skipped.
            for (ULONG index = 0; index < AND5_SDK_SIZE; index++)
            {
                if (!(places & (1u << index)))
                    continue;

                AND5_block_to_coordinates(p_Block, index, &row, &col);
                modifs += AND5_SdkBitCount((WORD)(p_Board->Marks[row][col] & ~keep));
                p_Board->Marks[row][col] = (WORD)(p_Board->Marks[row][col] & keep);
            }
        }
    }

    return modifs;
}

// step_3_1
static ULONG AND5_step_3_1(_Inout_ PAND5_SDK_BOARD p_Board)
{
    ULONG modifs = 0;

    for (ULONG block = 0; block < AND5_SDK_SIZE; block++)
        modifs += AND5_step_3_1_correct_naked_pairs(p_Board, block);

    return modifs;
}

// gl_do_calculation. As in 2019: the steps stop when the number of changes is the same
// as in the pass before (the first pass counts one more).
static VOID AND5_gl_do_calculation(_Inout_ PAND5_SDK_BOARD p_Board)
{
    ULONG modifs = 1;
    ULONG prevModifs = 0;

    for (;;)
    {
        modifs += AND5_step_1_1(p_Board);
        modifs += AND5_step_2_1(p_Board);
        modifs += AND5_step_2_2(p_Board);
        modifs += AND5_step_2_3(p_Board);
        modifs += AND5_step_3_1(p_Board);

        if (modifs == prevModifs)
            break;

        prevModifs = modifs;
        modifs = 0;
    }
}

// gl_check_solution: only the number of empty cells is checked.
static AND5_SDK_STATE AND5_gl_check_solution(_In_ const AND5_SDK_BOARD *p_Board)
{
    ULONG missing = 0;

    for (ULONG row = 0; row < AND5_SDK_SIZE; row++)
        for (ULONG col = 0; col < AND5_SDK_SIZE; col++)
            if (!p_Board->Grid.Cells[row][col])
                missing++;

    if (!missing)
        return AND5_NodeSolved;
    if (missing > AND5_SDK_DEAD_MISSING)
        return AND5_NodeMiddle;

    return AND5_NodeDead;
}

// gl_populate_middle_solutions for one node: one child for each candidate of the first cell
// with the fewest candidates. After AND5_SDK_MAX_NODES the other candidates are skipped.
static VOID AND5_gl_populate_middle_solutions(_Inout_ PAND5_SDK_NODE p_Nodes, _Inout_ ULONG *p_Count, _In_ ULONG p_Index)
{
    PAND5_SDK_NODE node = &p_Nodes[p_Index];
    PAND5_SDK_NODE child;
    ULONG smallest = AND5_SDK_SIZE;
    ULONG guessRow = 0;
    ULONG guessCol = 0;
    BOOL found = FALSE;

    for (ULONG row = 0; row < AND5_SDK_SIZE; row++)
        for (ULONG col = 0; col < AND5_SDK_SIZE; col++)
            if (!node->Board.Grid.Cells[row][col] && AND5_SdkBitCount(node->Board.Marks[row][col]) < smallest)
                smallest = AND5_SdkBitCount(node->Board.Marks[row][col]);

    for (ULONG row = 0; row < AND5_SDK_SIZE && !found; row++)
    {
        for (ULONG col = 0; col < AND5_SDK_SIZE && !found; col++)
        {
            if (!node->Board.Grid.Cells[row][col] && AND5_SdkBitCount(node->Board.Marks[row][col]) == smallest)
            {
                guessRow = row;
                guessCol = col;
                found = TRUE;
            }
        }
    }

    for (ULONG digit = 1; digit <= AND5_SDK_SIZE; digit++)
    {
        if (!(node->Board.Marks[guessRow][guessCol] & AND5_SDK_BIT(digit)))
            continue;
        if (*p_Count >= AND5_SDK_MAX_NODES)
            continue;

        child = &p_Nodes[(*p_Count)++];
        child->State = AND5_NodeNew;
        child->Children = 0;
        child->Board = node->Board;
        AND5_attach_correction(&child->Board, guessRow, guessCol, digit);

        node->Children++;
    }
}

// gl_prepare_calculation: the last node that is not calculated.
static PAND5_SDK_NODE AND5_gl_prepare_calculation(_In_ PAND5_SDK_NODE p_Nodes, _In_ ULONG p_Count)
{
    for (ULONG i = p_Count; i > 0; i--)
        if (p_Nodes[i - 1].State == AND5_NodeNew)
            return &p_Nodes[i - 1];

    return NULL;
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

// Check of the input for the UI. The 2019 version has no such check, the solver does not use it.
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

// gl_sudoku + gl_print_result: a tree of variants. Each node is calculated with the steps.
// A middle node gets one child per candidate. The solutions are counted in the order of the tree.
BOOL AND5_gl_sudoku(_In_ const AND5_SDK_GRID *p_Grid, _Out_ PAND5_SDK_RESULT p_Result)
{
    PAND5_SDK_NODE nodes;
    PAND5_SDK_NODE node;
    ULONG count = 1;

    ZeroMemory(p_Result, sizeof(*p_Result));

    nodes = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, AND5_SDK_MAX_NODES * sizeof(AND5_SDK_NODE));
    if (!nodes)
        return FALSE;

    // gl_do_backup_root
    nodes[0].State = AND5_NodeNew;
    nodes[0].Board.Grid = *p_Grid;

    for (;;)
    {
        // gl_pre_calculation_actions
        for (ULONG i = 0; i < count; i++)
            if (nodes[i].State == AND5_NodeMiddle && !nodes[i].Children)
                AND5_gl_populate_middle_solutions(nodes, &count, i);

        // gl_has_uncalculated_variants, gl_prepare_calculation
        node = AND5_gl_prepare_calculation(nodes, count);
        if (!node)
            break;

        // gl_do_calculation, gl_post_calculation_actions
        AND5_gl_do_calculation(&node->Board);
        node->State = AND5_gl_check_solution(&node->Board);
    }

    for (ULONG i = 0; i < count; i++)
    {
        if (nodes[i].State != AND5_NodeSolved)
            continue;

        if (!p_Result->Solutions)
            p_Result->First = nodes[i].Board.Grid;
        p_Result->Solutions++;
    }

    p_Result->Nodes = count;
    p_Result->Complete = count < AND5_SDK_MAX_NODES;

    HeapFree(GetProcessHeap(), 0, nodes);

    return TRUE;
}
