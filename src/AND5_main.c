#include "AND5_app.h"

#define AND5_MAIN_STYLE (WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX)
#define AND5_MAIN_FILTER L"Sudoku files (*.txt)\0*.txt\0All files (*.*)\0*.*\0"
#define AND5_MAIN_TEXT_START L"Enter digits or open a file. F5 solves."
#define AND5_MAIN_TEXT_EDIT L"Press F5 to solve."

static WCHAR gl_MainStatus[AND5_MAIN_STATUS_CCH];
static PCWSTR gl_MainFile;      // file from the command line, opened in WM_CREATE

static VOID AND5_MainSetStatus(_In_ HWND p_Window, _In_ _Printf_format_string_ PCWSTR p_Format, ...)
{
    va_list args;

    va_start(args, p_Format);
    StringCchVPrintfW(gl_MainStatus, ARRAYSIZE(gl_MainStatus), p_Format, args);
    va_end(args);

    InvalidateRect(p_Window, NULL, TRUE);
}

static PCWSTR AND5_MainFileName(_In_ PCWSTR p_Path)
{
    PCWSTR name = wcsrchr(p_Path, L'\\');

    return name ? name + 1 : p_Path;
}

// The client size comes from the grid. p_Suggested is the rectangle of WM_DPICHANGED.
static VOID AND5_MainResize(_In_ HWND p_Window, _In_ UINT p_Dpi, _In_opt_ const RECT *p_Suggested)
{
    SIZE size;
    RECT rect;

    AND5_GridSetDpi(p_Dpi);
    AND5_GridGetSize(&size);

    SetRect(&rect, 0, 0, size.cx, size.cy);
    AdjustWindowRectExForDpi(&rect, AND5_MAIN_STYLE, TRUE, 0, p_Dpi);

    if (p_Suggested)
        SetWindowPos(p_Window, NULL, p_Suggested->left, p_Suggested->top, rect.right - rect.left, rect.bottom - rect.top, SWP_NOZORDER | SWP_NOACTIVATE);
    else
        SetWindowPos(p_Window, NULL, 0, 0, rect.right - rect.left, rect.bottom - rect.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);

    InvalidateRect(p_Window, NULL, TRUE);
}

static VOID AND5_MainLoad(_In_ HWND p_Window, _In_ PCWSTR p_Path)
{
    AND5_SDK_GRID grid;

    if (!AND5_FileLoad(p_Path, &grid))
    {
        MessageBoxW(p_Window, p_Path, L"File is not a sudoku (81 digits 0-9 are necessary)", MB_OK | MB_ICONWARNING);
        return;
    }

    AND5_GridLoad(&grid);
    AND5_MainSetStatus(p_Window, L"Opened %s. F5 solves.", AND5_MainFileName(p_Path));
}

static VOID AND5_MainOpen(_In_ HWND p_Window)
{
    OPENFILENAMEW ofn = { sizeof(ofn) };
    WCHAR path[MAX_PATH] = { 0 };

    ofn.hwndOwner = p_Window;
    ofn.lpstrFilter = AND5_MAIN_FILTER;
    ofn.lpstrFile = path;
    ofn.nMaxFile = ARRAYSIZE(path);
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

    if (GetOpenFileNameW(&ofn))
        AND5_MainLoad(p_Window, path);
}

static VOID AND5_MainSave(_In_ HWND p_Window)
{
    OPENFILENAMEW ofn = { sizeof(ofn) };
    WCHAR path[MAX_PATH] = { 0 };
    AND5_SDK_GRID grid;

    ofn.hwndOwner = p_Window;
    ofn.lpstrFilter = AND5_MAIN_FILTER;
    ofn.lpstrFile = path;
    ofn.nMaxFile = ARRAYSIZE(path);
    ofn.lpstrDefExt = L"txt";
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;

    if (!GetSaveFileNameW(&ofn))
        return;

    AND5_GridGetAll(&grid);

    if (!AND5_FileSave(path, &grid))
    {
        MessageBoxW(p_Window, path, L"File is not saved", MB_OK | MB_ICONWARNING);
        return;
    }

    AND5_MainSetStatus(p_Window, L"Saved %s.", AND5_MainFileName(path));
}

// Only the digits of the user go to the solver. The old solution is removed first.
static VOID AND5_MainSolve(_In_ HWND p_Window)
{
    AND5_SDK_GRID grid;
    AND5_SDK_RESULT result;

    AND5_GridClearSolution();
    AND5_GridGetGiven(&grid);

    if (!AND5_SdkIsValid(&grid))
    {
        AND5_MainSetStatus(p_Window, L"A digit is two times in a row, column or block.");
        return;
    }

    if (!AND5_gl_sudoku(&grid, &result))
    {
        AND5_MainSetStatus(p_Window, L"Not enough memory.");
        return;
    }

    if (result.Solutions)
        AND5_GridShowSolution(&result.First);

    if (!result.Solutions && result.Complete)
        AND5_MainSetStatus(p_Window, L"No solution for this sudoku.");
    else if (!result.Solutions)
        AND5_MainSetStatus(p_Window, L"No solution found. Not all variants are checked.");
    else if (!result.Complete)
        AND5_MainSetStatus(p_Window, L"Found at least %lu solutions. Shown: the first.", result.Solutions);
    else if (result.Solutions == 1)
        AND5_MainSetStatus(p_Window, L"Solved. The solution is unique.");
    else
        AND5_MainSetStatus(p_Window, L"Found %lu solutions. Shown: the first.", result.Solutions);
}

static VOID AND5_MainEdit(_In_ HWND p_Window, _In_ WCHAR p_Char)
{
    if (AND5_GridChar(p_Char))
        AND5_MainSetStatus(p_Window, AND5_MAIN_TEXT_EDIT);
}

static VOID AND5_MainGenerate(_In_ HWND p_Window, _In_ AND5_GEN_LEVEL p_Level, _In_ PCWSTR p_Name)
{
    AND5_SDK_GRID grid;
    ULONG digits;
    HCURSOR cursor = SetCursor(LoadCursorW(NULL, IDC_WAIT));

    digits = AND5_GenNew(p_Level, &grid);
    SetCursor(cursor);

    AND5_GridLoad(&grid);
    AND5_MainSetStatus(p_Window, L"New %s sudoku, %lu digits. F5 solves.", p_Name, digits);
}

static VOID AND5_MainCommand(_In_ HWND p_Window, _In_ UINT p_Id)
{
    AND5_SDK_GRID empty = { 0 };

    switch (p_Id)
    {
    case IDM_FILE_OPEN:
        AND5_MainOpen(p_Window);
        break;
    case IDM_FILE_SAVE:
        AND5_MainSave(p_Window);
        break;
    case IDM_FILE_EXIT:
        DestroyWindow(p_Window);
        break;
    case IDM_SDK_CLEAR:
        AND5_GridLoad(&empty);
        AND5_MainSetStatus(p_Window, AND5_MAIN_TEXT_START);
        break;
    case IDM_SDK_GEN_EASY:
        AND5_MainGenerate(p_Window, AND5_GenEasy, L"Easy");
        break;
    case IDM_SDK_GEN_MIDDLE:
        AND5_MainGenerate(p_Window, AND5_GenMiddle, L"Middle");
        break;
    case IDM_SDK_GEN_HARD:
        AND5_MainGenerate(p_Window, AND5_GenHard, L"Hard");
        break;
    case IDM_SDK_SOLVE:
        AND5_MainSolve(p_Window);
        break;
    case IDM_HELP_ABOUT:
        MessageBoxW(p_Window, AND5_APP_ABOUT_TEXT, L"About", MB_OK | MB_ICONINFORMATION);
        break;
    default:
        break;
    }
}

static LRESULT CALLBACK AND5_MainWndProc(_In_ HWND p_Window, _In_ UINT p_Message, _In_ WPARAM p_wParam, _In_ LPARAM p_lParam)
{
    switch (p_Message)
    {
    case WM_CREATE:
        AND5_MainResize(p_Window, GetDpiForWindow(p_Window), NULL);
        AND5_MainSetStatus(p_Window, AND5_MAIN_TEXT_START);
        if (gl_MainFile)
            AND5_MainLoad(p_Window, gl_MainFile);
        return 0;
    case WM_DPICHANGED:
        AND5_MainResize(p_Window, HIWORD(p_wParam), (const RECT *)p_lParam);
        return 0;
    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(p_Window, &ps);

            AND5_GridPaint(dc, gl_MainStatus);
            EndPaint(p_Window, &ps);
        }
        return 0;
    case WM_LBUTTONDOWN:
        if (AND5_GridClick((SHORT)LOWORD(p_lParam), (SHORT)HIWORD(p_lParam)))
            InvalidateRect(p_Window, NULL, FALSE);
        return 0;
    case WM_KEYDOWN:
        if (p_wParam == VK_DELETE)
            AND5_MainEdit(p_Window, L'\b');
        else if (AND5_GridKey(p_wParam))
            InvalidateRect(p_Window, NULL, FALSE);
        return 0;
    case WM_CHAR:
        AND5_MainEdit(p_Window, (WCHAR)p_wParam);
        return 0;
    case WM_COMMAND:
        AND5_MainCommand(p_Window, LOWORD(p_wParam));
        return 0;
    case WM_DESTROY:
        AND5_GridFree();
        PostQuitMessage(0);
        return 0;
    default:
        break;
    }

    return DefWindowProcW(p_Window, p_Message, p_wParam, p_lParam);
}

int WINAPI wWinMain(_In_ HINSTANCE p_Instance, _In_opt_ HINSTANCE p_PrevInstance, _In_ PWSTR p_CmdLine, _In_ int p_CmdShow)
{
    WNDCLASSEXW wc = { sizeof(wc) };
    PWSTR *argv;
    int argc;
    HWND window;
    HACCEL accel;
    MSG msg = { 0 };

    UNREFERENCED_PARAMETER(p_PrevInstance);
    UNREFERENCED_PARAMETER(p_CmdLine);

    argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    gl_MainFile = argv && argc > 1 ? argv[1] : NULL;

    wc.lpfnWndProc = AND5_MainWndProc;
    wc.hInstance = p_Instance;
    wc.hIcon = LoadIconW(p_Instance, MAKEINTRESOURCEW(IDI_APP));
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszMenuName = MAKEINTRESOURCEW(IDR_MENU);
    wc.lpszClassName = AND5_APP_NAME;

    if (!RegisterClassExW(&wc))
    {
        LocalFree(argv);
        return 1;
    }

    // WM_CREATE opens gl_MainFile, so argv is released after CreateWindowExW.
    window = CreateWindowExW(0, AND5_APP_NAME, AND5_APP_TITLE, AND5_MAIN_STYLE, CW_USEDEFAULT, CW_USEDEFAULT, 0, 0, NULL, NULL, p_Instance, NULL);
    gl_MainFile = NULL;
    LocalFree(argv);

    if (!window)
        return 1;

    accel = LoadAcceleratorsW(p_Instance, MAKEINTRESOURCEW(IDR_ACCEL));
    ShowWindow(window, p_CmdShow);
    UpdateWindow(window);

    while (GetMessageW(&msg, NULL, 0, 0) > 0)
    {
        if (accel && TranslateAcceleratorW(window, accel, &msg))
            continue;

        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return (int)msg.wParam;
}
