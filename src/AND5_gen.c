#include "AND5_app.h"

// Generator of new sudoku puzzles.
// 1. Fill an empty grid with random digits (backtracking, random digit order).
// 2. Remove digits in random order. A digit stays removed only if the puzzle still has one solution.
// 3. Stop at the target count of digits for the level. The level is set by the count of digits only.

#define AND5_GEN_CELLS (AND5_SDK_SIZE * AND5_SDK_SIZE)
#define AND5_GEN_ALL 0x3FE      // bits 1..9
#define AND5_GEN_TRIES 30       // Hard: tries, the puzzle with the fewest digits is kept

typedef struct _AND5_GEN_STATE
{
    WORD Row[AND5_SDK_SIZE];
    WORD Col[AND5_SDK_SIZE];
    WORD Box[AND5_SDK_SIZE];
    BYTE Cell[AND5_GEN_CELLS];
} AND5_GEN_STATE, *PAND5_GEN_STATE;

static ULONG64 gl_GenSeed;

// xorshift64. The seed comes from the time and the process id.
static ULONG AND5_GenRandom(_In_ ULONG p_Count)
{
    if (!gl_GenSeed)
    {
        LARGE_INTEGER counter;

        QueryPerformanceCounter(&counter);
        gl_GenSeed = (ULONG64)counter.QuadPart ^ (GetTickCount64() << 20) ^ GetCurrentProcessId();
        if (!gl_GenSeed)
            gl_GenSeed = 0x9E3779B97F4A7C15ULL;
    }

    gl_GenSeed ^= gl_GenSeed << 13;
    gl_GenSeed ^= gl_GenSeed >> 7;
    gl_GenSeed ^= gl_GenSeed << 17;

    return (ULONG)(gl_GenSeed % p_Count);
}

static VOID AND5_GenShuffle(_Inout_updates_(p_Count) BYTE *p_Items, _In_ ULONG p_Count)
{
    for (ULONG i = p_Count; i > 1; i--)
    {
        ULONG j = AND5_GenRandom(i);
        BYTE item = p_Items[i - 1];

        p_Items[i - 1] = p_Items[j];
        p_Items[j] = item;
    }
}

static ULONG AND5_GenBox(_In_ ULONG p_Cell)
{
    return (p_Cell / 27) * 3 + (p_Cell % 9) / 3;
}

static VOID AND5_GenSet(_Inout_ PAND5_GEN_STATE p_State, _In_ ULONG p_Cell, _In_ BYTE p_Digit)
{
    WORD bit = (WORD)(1 << p_Digit);

    p_State->Cell[p_Cell] = p_Digit;
    p_State->Row[p_Cell / 9] |= bit;
    p_State->Col[p_Cell % 9] |= bit;
    p_State->Box[AND5_GenBox(p_Cell)] |= bit;
}

static VOID AND5_GenUnset(_Inout_ PAND5_GEN_STATE p_State, _In_ ULONG p_Cell)
{
    WORD bit = (WORD)~(1 << p_State->Cell[p_Cell]);

    p_State->Cell[p_Cell] = 0;
    p_State->Row[p_Cell / 9] &= bit;
    p_State->Col[p_Cell % 9] &= bit;
    p_State->Box[AND5_GenBox(p_Cell)] &= bit;
}

static VOID AND5_GenInit(_Out_ PAND5_GEN_STATE p_State, _In_reads_(AND5_GEN_CELLS) const BYTE *p_Cells)
{
    ZeroMemory(p_State, sizeof(*p_State));

    for (ULONG i = 0; i < AND5_GEN_CELLS; i++)
        if (p_Cells[i])
            AND5_GenSet(p_State, i, p_Cells[i]);
}

// Counts the solutions, but stops at p_Limit. The cell with the fewest candidates goes first.
// p_Random: the digits are tried in random order. When p_Limit is reached, the solution stays in p_State.
static ULONG AND5_GenCount(_Inout_ PAND5_GEN_STATE p_State, _In_ ULONG p_Limit, _In_ BOOL p_Random)
{
    ULONG best = AND5_GEN_CELLS;
    ULONG bestCount = 10;
    WORD bestMask = 0;
    BYTE digits[AND5_SDK_SIZE];
    ULONG count = 0;
    ULONG total = 0;

    for (ULONG i = 0; i < AND5_GEN_CELLS && bestCount > 1; i++)
    {
        WORD mask;
        ULONG bits = 0;

        if (p_State->Cell[i])
            continue;

        mask = (WORD)(AND5_GEN_ALL & ~(p_State->Row[i / 9] | p_State->Col[i % 9] | p_State->Box[AND5_GenBox(i)]));
        for (BYTE d = 1; d <= AND5_SDK_SIZE; d++)
            if (mask & (1 << d))
                bits++;

        if (!bits)
            return 0;

        if (bits < bestCount)
        {
            best = i;
            bestCount = bits;
            bestMask = mask;
        }
    }

    if (best == AND5_GEN_CELLS)
        return 1;   // all cells are set: one solution

    for (BYTE d = 1; d <= AND5_SDK_SIZE; d++)
        if (bestMask & (1 << d))
            digits[count++] = d;

    if (p_Random)
        AND5_GenShuffle(digits, count);

    for (ULONG i = 0; i < count; i++)
    {
        AND5_GenSet(p_State, best, digits[i]);
        total += AND5_GenCount(p_State, p_Limit - total, p_Random);

        if (total >= p_Limit)
            return total;

        AND5_GenUnset(p_State, best);
    }

    return total;
}

static BOOL AND5_GenIsUnique(_In_reads_(AND5_GEN_CELLS) const BYTE *p_Cells)
{
    AND5_GEN_STATE state;

    AND5_GenInit(&state, p_Cells);
    return AND5_GenCount(&state, 2, FALSE) == 1;
}

// One try: a new full grid, then digits are removed while the solution stays unique.
static ULONG AND5_GenTry(_In_ ULONG p_Target, _Out_writes_(AND5_GEN_CELLS) BYTE *p_Cells)
{
    AND5_GEN_STATE state;
    BYTE order[AND5_GEN_CELLS];
    ULONG clues = AND5_GEN_CELLS;

    ZeroMemory(&state, sizeof(state));
    AND5_GenCount(&state, 1, TRUE);
    CopyMemory(p_Cells, state.Cell, AND5_GEN_CELLS);

    for (ULONG i = 0; i < AND5_GEN_CELLS; i++)
        order[i] = (BYTE)i;
    AND5_GenShuffle(order, AND5_GEN_CELLS);

    for (ULONG i = 0; i < AND5_GEN_CELLS && clues > p_Target; i++)
    {
        BYTE cell = order[i];
        BYTE digit = p_Cells[cell];

        p_Cells[cell] = 0;

        if (AND5_GenIsUnique(p_Cells))
            clues--;
        else
            p_Cells[cell] = digit;
    }

    return clues;
}

ULONG AND5_GenNew(_In_ AND5_GEN_LEVEL p_Level, _Out_ PAND5_SDK_GRID p_Grid)
{
    static const ULONG targets[] = { 38, 30, 24 };     // Easy, Middle, Hard: digits in the puzzle
    BYTE best[AND5_GEN_CELLS];
    BYTE cells[AND5_GEN_CELLS];
    ULONG target = targets[p_Level <= AND5_GenHard ? p_Level : AND5_GenHard];
    ULONG tries = p_Level == AND5_GenHard ? AND5_GEN_TRIES : 1;
    ULONG bestClues = AND5_GEN_CELLS + 1;

    // A try can stop above the target: no other digit can be removed. Hard keeps the best try.
    for (ULONG i = 0; i < tries && bestClues > target; i++)
    {
        ULONG clues = AND5_GenTry(target, cells);

        if (clues < bestClues)
        {
            bestClues = clues;
            CopyMemory(best, cells, sizeof(best));
        }
    }

    for (ULONG i = 0; i < AND5_GEN_CELLS; i++)
        p_Grid->Cells[i / 9][i % 9] = best[i];

    return bestClues;
}
