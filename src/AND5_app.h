#pragma once

#include <windows.h>
#include <shellapi.h>
#include <commdlg.h>
#include <strsafe.h>
#include "AND5_resource.h"

#define AND5_APP_NAME L"AND5_sudoku"
#define AND5_APP_TITLE L"Sudoku"
#define AND5_APP_ABOUT_TEXT L"Sudoku solver created by Andrey Naralchuk.\nLogic 2019, Win32 UI 2026.\nCopyright 2026."
#define AND5_SDK_SIZE 9
#define AND5_SDK_MAX_NODES 100      // gl_max_reserved_ID of the 2019 version
#define AND5_MAIN_STATUS_CCH 128

typedef struct _AND5_SDK_GRID
{
    BYTE Cells[AND5_SDK_SIZE][AND5_SDK_SIZE];   // 0 = empty, 1..9 = digit
} AND5_SDK_GRID, *PAND5_SDK_GRID;

typedef struct _AND5_SDK_RESULT
{
    ULONG Solutions;
    ULONG Nodes;
    BOOL Complete;          // FALSE: AND5_SDK_MAX_NODES is reached, not all variants are checked
    AND5_SDK_GRID First;    // first solution
} AND5_SDK_RESULT, *PAND5_SDK_RESULT;

// AND5_sudoku.cpp (C code, compiled as C)
BOOL AND5_SdkIsValid(_In_ const AND5_SDK_GRID *p_Grid);
BOOL AND5_gl_sudoku(_In_ const AND5_SDK_GRID *p_Grid, _Out_ PAND5_SDK_RESULT p_Result);

// AND5_gen.c
typedef enum _AND5_GEN_LEVEL
{
    AND5_GenEasy,
    AND5_GenMiddle,
    AND5_GenHard
} AND5_GEN_LEVEL;

ULONG AND5_GenNew(_In_ AND5_GEN_LEVEL p_Level, _Out_ PAND5_SDK_GRID p_Grid);   // returns the count of digits

// AND5_file.c
BOOL AND5_FileLoad(_In_ PCWSTR p_Path, _Out_ PAND5_SDK_GRID p_Grid);
BOOL AND5_FileSave(_In_ PCWSTR p_Path, _In_ const AND5_SDK_GRID *p_Grid);

// AND5_grid.c
VOID AND5_GridSetDpi(_In_ UINT p_Dpi);
VOID AND5_GridFree(VOID);
VOID AND5_GridGetSize(_Out_ SIZE *p_Size);
VOID AND5_GridPaint(_In_ HDC p_Dc, _In_ PCWSTR p_Status);
BOOL AND5_GridClick(_In_ LONG p_X, _In_ LONG p_Y);
BOOL AND5_GridKey(_In_ WPARAM p_Key);
BOOL AND5_GridChar(_In_ WCHAR p_Char);
VOID AND5_GridLoad(_In_ const AND5_SDK_GRID *p_Grid);
VOID AND5_GridGetGiven(_Out_ PAND5_SDK_GRID p_Grid);
VOID AND5_GridGetAll(_Out_ PAND5_SDK_GRID p_Grid);
VOID AND5_GridClearSolution(VOID);
VOID AND5_GridShowSolution(_In_ const AND5_SDK_GRID *p_Grid);
