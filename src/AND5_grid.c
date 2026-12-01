#include "AND5_app.h"

// Sizes in pixels at 96 DPI.
#define AND5_GRID_MARGIN 8
#define AND5_GRID_CELL 30
#define AND5_GRID_THIN 1
#define AND5_GRID_THICK 3
#define AND5_GRID_GAP 4
#define AND5_GRID_STATUS 20

#define AND5_GRID_COLOR_GIVEN RGB(17, 24, 39)
#define AND5_GRID_COLOR_SOLVED RGB(37, 99, 235)
#define AND5_GRID_COLOR_CELL RGB(255, 255, 255)
#define AND5_GRID_COLOR_SELECT RGB(219, 234, 254)
#define AND5_GRID_COLOR_THIN RGB(156, 163, 175)
#define AND5_GRID_COLOR_THICK RGB(17, 24, 39)

typedef struct _AND5_GRID_VIEW
{
    AND5_SDK_GRID Grid;
    BOOL Given[AND5_SDK_SIZE][AND5_SDK_SIZE];   // TRUE: digit from the user or the file, FALSE: solved
    ULONG Row;
    ULONG Col;
    UINT Dpi;
    HFONT DigitFont;
    HFONT StatusFont;
} AND5_GRID_VIEW;

static AND5_GRID_VIEW gl_GridView = { 0 };

static LONG AND5_GridScale(_In_ LONG p_Value)
{
    return MulDiv(p_Value, (int)gl_GridView.Dpi, USER_DEFAULT_SCREEN_DPI);
}

// Left (or top) of a cell. Between the blocks the line is thick.
static LONG AND5_GridCellPos(_In_ ULONG p_Index)
{
    LONG cell = AND5_GridScale(AND5_GRID_CELL);
    LONG thin = max(1, AND5_GridScale(AND5_GRID_THIN));
    LONG thick = AND5_GridScale(AND5_GRID_THICK);

    return AND5_GridScale(AND5_GRID_MARGIN) + thick + (LONG)p_Index * (cell + thin) + (LONG)(p_Index / 3) * (thick - thin);
}

static LONG AND5_GridSide(VOID)
{
    return AND5_GridCellPos(AND5_SDK_SIZE - 1) + AND5_GridScale(AND5_GRID_CELL) + AND5_GridScale(AND5_GRID_THICK) - AND5_GridScale(AND5_GRID_MARGIN);
}

static VOID AND5_GridCellRect(_In_ ULONG p_Row, _In_ ULONG p_Col, _Out_ RECT *p_Rect)
{
    LONG cell = AND5_GridScale(AND5_GRID_CELL);

    SetRect(p_Rect, AND5_GridCellPos(p_Col), AND5_GridCellPos(p_Row), AND5_GridCellPos(p_Col) + cell, AND5_GridCellPos(p_Row) + cell);
}

static VOID AND5_GridFill(_In_ HDC p_Dc, _In_ const RECT *p_Rect, _In_ COLORREF p_Color)
{
    HBRUSH brush = CreateSolidBrush(p_Color);

    if (!brush)
        return;

    FillRect(p_Dc, p_Rect, brush);
    DeleteObject(brush);
}

static HFONT AND5_GridFont(_In_ LONG p_Height, _In_ LONG p_Weight)
{
    return CreateFontW(-p_Height, 0, 0, 0, p_Weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
}

VOID AND5_GridSetDpi(_In_ UINT p_Dpi)
{
    AND5_GridFree();

    gl_GridView.Dpi = p_Dpi ? p_Dpi : USER_DEFAULT_SCREEN_DPI;
    gl_GridView.DigitFont = AND5_GridFont(AND5_GridScale(AND5_GRID_CELL * 2 / 3), FW_SEMIBOLD);
    gl_GridView.StatusFont = AND5_GridFont(MulDiv(9, (int)gl_GridView.Dpi, 72), FW_NORMAL);
}

VOID AND5_GridFree(VOID)
{
    if (gl_GridView.DigitFont)
        DeleteObject(gl_GridView.DigitFont);
    if (gl_GridView.StatusFont)
        DeleteObject(gl_GridView.StatusFont);

    gl_GridView.DigitFont = NULL;
    gl_GridView.StatusFont = NULL;
}

VOID AND5_GridGetSize(_Out_ SIZE *p_Size)
{
    LONG margin = AND5_GridScale(AND5_GRID_MARGIN);
    LONG side = AND5_GridSide();

    p_Size->cx = 2 * margin + side;
    p_Size->cy = margin + side + AND5_GridScale(AND5_GRID_GAP) + AND5_GridScale(AND5_GRID_STATUS) + AND5_GridScale(AND5_GRID_GAP);
}

VOID AND5_GridPaint(_In_ HDC p_Dc, _In_ PCWSTR p_Status)
{
    LONG margin = AND5_GridScale(AND5_GRID_MARGIN);
    LONG side = AND5_GridSide();
    LONG cell = AND5_GridScale(AND5_GRID_CELL);
    ULONG row;
    ULONG col;
    BYTE digit;
    RECT rect;
    WCHAR text[2];
    HGDIOBJ oldFont;

    // The whole grid is dark (thick lines). The blocks are gray (thin lines). The cells are painted over them.
    SetRect(&rect, margin, margin, margin + side, margin + side);
    AND5_GridFill(p_Dc, &rect, AND5_GRID_COLOR_THICK);

    for (ULONG block = 0; block < AND5_SDK_SIZE; block++)
    {
        row = (block / 3) * 3;
        col = (block % 3) * 3;
        SetRect(&rect, AND5_GridCellPos(col), AND5_GridCellPos(row), AND5_GridCellPos(col + 2) + cell, AND5_GridCellPos(row + 2) + cell);
        AND5_GridFill(p_Dc, &rect, AND5_GRID_COLOR_THIN);
    }

    SetBkMode(p_Dc, TRANSPARENT);
    oldFont = SelectObject(p_Dc, gl_GridView.DigitFont);

    for (row = 0; row < AND5_SDK_SIZE; row++)
    {
        for (col = 0; col < AND5_SDK_SIZE; col++)
        {
            AND5_GridCellRect(row, col, &rect);
            AND5_GridFill(p_Dc, &rect, row == gl_GridView.Row && col == gl_GridView.Col ? AND5_GRID_COLOR_SELECT : AND5_GRID_COLOR_CELL);

            digit = gl_GridView.Grid.Cells[row][col];
            if (!digit)
                continue;

            text[0] = (WCHAR)(L'0' + digit);
            text[1] = UNICODE_NULL;
            SetTextColor(p_Dc, gl_GridView.Given[row][col] ? AND5_GRID_COLOR_GIVEN : AND5_GRID_COLOR_SOLVED);
            DrawTextW(p_Dc, text, 1, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        }
    }

    SelectObject(p_Dc, gl_GridView.StatusFont);
    SetTextColor(p_Dc, GetSysColor(COLOR_WINDOWTEXT));
    SetRect(&rect, margin, margin + side + AND5_GridScale(AND5_GRID_GAP), margin + side, margin + side + AND5_GridScale(AND5_GRID_GAP) + AND5_GridScale(AND5_GRID_STATUS));
    DrawTextW(p_Dc, p_Status, -1, &rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);

    SelectObject(p_Dc, oldFont);
}

BOOL AND5_GridClick(_In_ LONG p_X, _In_ LONG p_Y)
{
    POINT point = { p_X, p_Y };
    RECT rect;

    for (ULONG row = 0; row < AND5_SDK_SIZE; row++)
    {
        for (ULONG col = 0; col < AND5_SDK_SIZE; col++)
        {
            AND5_GridCellRect(row, col, &rect);

            if (PtInRect(&rect, point))
            {
                gl_GridView.Row = row;
                gl_GridView.Col = col;
                return TRUE;
            }
        }
    }

    return FALSE;
}

// Arrow keys move the selection. The selection wraps at the border.
BOOL AND5_GridKey(_In_ WPARAM p_Key)
{
    BOOL moved = TRUE;

    switch (p_Key)
    {
    case VK_LEFT:
        gl_GridView.Col = (gl_GridView.Col + AND5_SDK_SIZE - 1) % AND5_SDK_SIZE;
        break;
    case VK_RIGHT:
        gl_GridView.Col = (gl_GridView.Col + 1) % AND5_SDK_SIZE;
        break;
    case VK_UP:
        gl_GridView.Row = (gl_GridView.Row + AND5_SDK_SIZE - 1) % AND5_SDK_SIZE;
        break;
    case VK_DOWN:
        gl_GridView.Row = (gl_GridView.Row + 1) % AND5_SDK_SIZE;
        break;
    default:
        moved = FALSE;
        break;
    }

    return moved;
}

// 1..9 set a digit, 0 / space / '.' clear the cell; these go to the next cell.
// Backspace clears the cell and stays. A change removes the old solution: it is not valid any more.
BOOL AND5_GridChar(_In_ WCHAR p_Char)
{
    BYTE digit = 0;
    BOOL next = TRUE;

    if (p_Char >= L'1' && p_Char <= L'9')
        digit = (BYTE)(p_Char - L'0');
    else if (p_Char == L'\b')
        next = FALSE;
    else if (p_Char != L'0' && p_Char != L' ' && p_Char != L'.')
        return FALSE;

    AND5_GridClearSolution();
    gl_GridView.Grid.Cells[gl_GridView.Row][gl_GridView.Col] = digit;
    gl_GridView.Given[gl_GridView.Row][gl_GridView.Col] = digit != 0;

    if (next)
    {
        gl_GridView.Col++;
        if (gl_GridView.Col == AND5_SDK_SIZE)
        {
            gl_GridView.Col = 0;
            gl_GridView.Row = (gl_GridView.Row + 1) % AND5_SDK_SIZE;
        }
    }

    return TRUE;
}

VOID AND5_GridLoad(_In_ const AND5_SDK_GRID *p_Grid)
{
    gl_GridView.Grid = *p_Grid;
    gl_GridView.Row = 0;
    gl_GridView.Col = 0;

    for (ULONG row = 0; row < AND5_SDK_SIZE; row++)
        for (ULONG col = 0; col < AND5_SDK_SIZE; col++)
            gl_GridView.Given[row][col] = p_Grid->Cells[row][col] != 0;
}

VOID AND5_GridGetGiven(_Out_ PAND5_SDK_GRID p_Grid)
{
    for (ULONG row = 0; row < AND5_SDK_SIZE; row++)
        for (ULONG col = 0; col < AND5_SDK_SIZE; col++)
            p_Grid->Cells[row][col] = gl_GridView.Given[row][col] ? gl_GridView.Grid.Cells[row][col] : 0;
}

VOID AND5_GridGetAll(_Out_ PAND5_SDK_GRID p_Grid)
{
    *p_Grid = gl_GridView.Grid;
}

VOID AND5_GridClearSolution(VOID)
{
    for (ULONG row = 0; row < AND5_SDK_SIZE; row++)
        for (ULONG col = 0; col < AND5_SDK_SIZE; col++)
            if (!gl_GridView.Given[row][col])
                gl_GridView.Grid.Cells[row][col] = 0;
}

VOID AND5_GridShowSolution(_In_ const AND5_SDK_GRID *p_Grid)
{
    for (ULONG row = 0; row < AND5_SDK_SIZE; row++)
        for (ULONG col = 0; col < AND5_SDK_SIZE; col++)
            if (!gl_GridView.Given[row][col])
                gl_GridView.Grid.Cells[row][col] = p_Grid->Cells[row][col];
}
