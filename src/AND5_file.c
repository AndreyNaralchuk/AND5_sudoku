#include "AND5_app.h"

#define AND5_FILE_MAX_CB 4096
#define AND5_FILE_TEXT_CB (AND5_SDK_SIZE * (AND5_SDK_SIZE * 2 + 1))

static BOOL AND5_FileIsSpace(_In_ CHAR p_Char)
{
    switch (p_Char)
    {
    case ' ':
    case '\t':
    case '\r':
    case '\n':
    case ',':
    case ';':
    case '|':
    case '-':
    case '+':
        return TRUE;
    default:
        break;
    }

    return FALSE;
}

// A cell is a digit 0..9 or '.'; 0 and '.' are an empty cell. Spaces, commas and
// the lines of a printed grid ("|", "-", "+") are skipped. Exactly 81 cells.
static BOOL AND5_FileParse(_In_reads_(p_Cb) const CHAR *p_Text, _In_ ULONG p_Cb, _Out_ PAND5_SDK_GRID p_Grid)
{
    ULONG count = 0;
    ULONG start = 0;
    CHAR ch;

    ZeroMemory(p_Grid, sizeof(*p_Grid));

    // UTF-8 BOM
    if (p_Cb >= 3 && (BYTE)p_Text[0] == 0xEF && (BYTE)p_Text[1] == 0xBB && (BYTE)p_Text[2] == 0xBF)
        start = 3;

    for (ULONG i = start; i < p_Cb; i++)
    {
        ch = p_Text[i];

        if ((ch >= '0' && ch <= '9') || ch == '.')
        {
            if (count >= AND5_SDK_SIZE * AND5_SDK_SIZE)
                return FALSE;

            p_Grid->Cells[count / AND5_SDK_SIZE][count % AND5_SDK_SIZE] = (BYTE)(ch == '.' ? 0 : ch - '0');
            count++;
        }
        else if (!AND5_FileIsSpace(ch))
            return FALSE;
    }

    return count == AND5_SDK_SIZE * AND5_SDK_SIZE;
}

BOOL AND5_FileLoad(_In_ PCWSTR p_Path, _Out_ PAND5_SDK_GRID p_Grid)
{
    CHAR text[AND5_FILE_MAX_CB];
    HANDLE file;
    DWORD size = 0;
    BOOL ok;

    ZeroMemory(p_Grid, sizeof(*p_Grid));

    file = CreateFileW(p_Path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE)
        return FALSE;

    ok = ReadFile(file, text, sizeof(text), &size, NULL);
    CloseHandle(file);

    // A full buffer: the file is too big for a sudoku.
    if (!ok || size >= sizeof(text))
        return FALSE;

    return AND5_FileParse(text, size, p_Grid);
}

// Format of the 2019 version: 9 lines "1,7,0,2,0,0,0,0,4".
BOOL AND5_FileSave(_In_ PCWSTR p_Path, _In_ const AND5_SDK_GRID *p_Grid)
{
    CHAR text[AND5_FILE_TEXT_CB];
    ULONG length = 0;
    HANDLE file;
    DWORD written = 0;
    BOOL ok;

    for (ULONG row = 0; row < AND5_SDK_SIZE; row++)
    {
        for (ULONG col = 0; col < AND5_SDK_SIZE; col++)
        {
            text[length++] = (CHAR)('0' + p_Grid->Cells[row][col]);
            if (col < AND5_SDK_SIZE - 1)
                text[length++] = ',';
        }

        text[length++] = '\r';
        text[length++] = '\n';
    }

    file = CreateFileW(p_Path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE)
        return FALSE;

    ok = WriteFile(file, text, length, &written, NULL) && written == length;
    CloseHandle(file);

    return ok;
}
