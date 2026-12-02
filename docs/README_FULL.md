# AND5_sudoku - full description

Short version: [README.md](../README.md).

![C](https://img.shields.io/badge/c-%2300599C.svg?style=for-the-badge&logo=c&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-%23008FBA.svg?style=for-the-badge&logo=cmake&logoColor=white)
![Visual Studio](https://img.shields.io/badge/Visual%20Studio%202022-%235C2D91.svg?style=for-the-badge&logo=visualstudio&logoColor=white)
![Windows](https://img.shields.io/badge/Win32%20API-%230078D6.svg?style=for-the-badge&logo=windows&logoColor=white)
![Markdown](https://img.shields.io/badge/markdown-%23000000.svg?style=for-the-badge&logo=markdown&logoColor=white)
![Mermaid](https://img.shields.io/badge/Mermaid-%23FF3670.svg?style=for-the-badge&logo=mermaid&logoColor=white)

<hr>

A small Windows sudoku solver. One window with a 9 x 9 grid and a menu. You type the digits or open a text file, press F5, and the program shows the solution. The solver is the logic of the 2019 console version, ported to C17 and the AND5 code style. The logic was first written in [`docs/sudoku.c`](sudoku.c) (C++).

**Status: working.** Built with MSVC, `/W4`, 0 warnings. The solver and the file module are tested with console test programs, the window with screenshots (see [Test results](#test-results-2026-12-02)). A real mouse click and a real DPI change are not tested yet.

---

## Contents

1. [UI example](#ui-example)
2. [Source analysis](#source-analysis)
3. [Commands](#commands)
4. [Decisions](#decisions)
5. [Tech stack](#tech-stack)
6. [Project layout](#project-layout)
7. [Sudoku file](#sudoku-file)
8. [Solver](#solver)
9. [Program structure](#program-structure)
10. [Build](#build)
11. [Run](#run)
12. [Test results (2026-12-02)](#test-results-2026-12-02)
13. [Open items](#open-items)
14. [License](#license)

---

## UI example

The window after a sudoku is loaded and F5 (screenshot of an older version):

![UI example: Sudoku window with a solved puzzle](UI_example.png)

- Black digits: the digits of the user (keyboard or file). Only these go to the solver.
- Blue digits: the solution.
- Light blue cell: the selected cell. The keyboard writes into it.
- Thick lines: the borders of the 3 x 3 blocks.
- The line below the grid: the status. It tells the result of the last action.

---

## Source analysis

| Old file | Content |
|---|---|
| `sudoku.c` (2019-09-11) | C++ (`iostream`, `vector`, `string`) in a file with the extension `.c`. Console program: `sudoku.exe -input_file=<file>`, prints all solutions. |

The file is in `docs\sudoku.c` without change. It is not in the build.

The functions of `AND5_sudoku.cpp` have the names of `sudoku.c` with the prefix `AND5_`.

| 2019 function | New function (`AND5_sudoku.cpp`) |
|---|---|
| `block_to_coordinates` | `AND5_block_to_coordinates` |
| `is_row_contains`, `is_col_contains`, `is_block_contains` | `AND5_is_row_contains`, `AND5_is_col_contains`, `AND5_is_block_contains` |
| `do_V_del_char` | `AND5_do_V_del_char` |
| `attach_correction` | `AND5_attach_correction` |
| `step_1_1` (`step_1_1_clear_gl_V`, `step_1_1_check_corrections` are in it) | `AND5_step_1_1` |
| `step_1_1_fill_gl_V` | `AND5_step_1_1_fill_gl_V` |
| `step_1_1_check_block` | `AND5_step_1_1_check_block` |
| `step_2_1` | `AND5_step_2_1` |
| `step_2_1_num_contained_in_block` | `AND5_step_2_1_num_contained_in_block` |
| `step_2_1_if_they_are_in_one_line` (`step_2_1_do_correction` is in it) | `AND5_step_2_1_if_they_are_in_one_line` |
| `step_2_2` (`step_2_2_fill_num_in_block` is in it) | `AND5_step_2_2` |
| `step_2_3` | `AND5_step_2_3` |
| `step_3_1` | `AND5_step_3_1` |
| `step_3_1_correct_naked_pairs` (`step_3_1_is_block_contains_3` is in it) | `AND5_step_3_1_correct_naked_pairs` |
| `gl_do_calculation` | `AND5_gl_do_calculation` |
| `gl_check_solution` | `AND5_gl_check_solution` |
| `gl_populate_middle_solutions` | `AND5_gl_populate_middle_solutions` |
| `gl_prepare_calculation` | `AND5_gl_prepare_calculation` |
| `gl_sudoku` | `AND5_gl_sudoku` |
| `gl_read_input_file` | `AND5_FileLoad` (`AND5_file.c`) |
| `log_print_matrix`, `gl_print_result` | `AND5_GridPaint` (`AND5_grid.c`) and the status line |

### Problems found

1. The file is C++, but the extension is `.c`. A C compiler cannot build it.
2. `block_to_coordinates` returns a pointer to a local array. The memory is not valid after the return (undefined behavior).
3. `step_3_1_correct_naked_pairs` uses `char sea[2]` (no end zero) as a `std::string`. The string reads after the end of the array (undefined behavior).
4. `gl_check_solution`: "3 or fewer empty cells" means "no solution", "4 or more" means "guess again". This is a guess, not a check. A branch with 1 to 3 empty cells can have a solution and is lost. A branch with a contradiction and 4 or more empty cells is expanded again.
5. There is no check for a digit two times in a row, column or block. A full grid with a contradiction can be counted as a solution.
6. `step_2_2` always returns 0. Its changes are not counted.
7. `gl_do_calculation` compares the count of changes with the count of the last round. It can stop too early or make an extra round.
8. `gl_read_input_file` calls `std::stoi` on one character. A short line or a letter stops the program with an exception.
9. The node limit is 100 (`gl_max_reserved_ID`). A hard puzzle stops with "TOO SMALL AMOUNT OF NUMBERS".
10. `child_ids` keeps full copies of the child nodes. They are not used.

Fixed in the port: 1 to 8. Item 9: the limit is now 2000 nodes, and the status tells that not all variants are checked. Item 10: the new tree has no child list.

---

## Commands

| Menu | Key | Action |
|---|---|---|
| File → Open... | Ctrl+O | Open a sudoku file. A bad file: message "File is not a sudoku (81 digits 0-9 are necessary)" |
| File → Save... | Ctrl+S | Save the grid in the 2019 format. The solution is saved too, if it is shown |
| File → Exit | | Close the program |
| Sudoku → Clear | Ctrl+N | Empty grid |
| Sudoku → Generate New → Easy | | New random sudoku, 38 digits, one solution (`AND5_gen.c`) |
| Sudoku → Generate New → Middle | | New random sudoku, 30 digits, one solution |
| Sudoku → Generate New → Hard | | New random sudoku, 24 digits, one solution (the best of 30 tries) |
| Sudoku → Solve | F5 | Solve the digits of the user |
| Help → About | | About window |

Keyboard in the grid:

| Key | Action |
|---|---|
| `1`..`9` | Set the digit, go to the next cell |
| `0`, space, `.` | Clear the cell, go to the next cell |
| Backspace, Delete | Clear the cell, stay |
| Arrows | Move the selection. At the border it goes to the other side |
| Mouse click | Select the cell |

A change of a digit removes the shown solution, because it is not valid for the new digits.

Status texts after F5:

| Status | Meaning |
|---|---|
| `Solved. The solution is unique.` | One solution, all variants are checked |
| `Found N solutions. Shown: the first.` | More than one solution, all variants are checked |
| `Found at least N solutions. Shown: the first.` | The limit of 2000 nodes is reached |
| `No solution for this sudoku.` | All variants are checked, none is a solution |
| `No solution found. Not all variants are checked.` | The limit is reached, no solution yet |
| `A digit is two times in a row, column or block.` | Error in the digits of the user. The solver does not start |

---

## Decisions

| Question | Decision |
|---|---|
| Language | C17 like AND5_Toolbar_Runner. The C++ code is ported, not linked. |
| UI | One window, the grid is drawn with GDI. No edit controls: 81 controls are more code and cannot center the digit vertically. |
| Menu and keys | From the resources (`MENU`, `ACCELERATORS` in `AND5_app.rc`). |
| Window size | Fixed. Calculated from the grid size and the DPI (`AdjustWindowRectExForDpi`). |
| Candidates | A bit mask (`WORD`, bit d = digit d) instead of `std::vector<char>`. |
| Set a digit | `AND5_SdkSet` also removes the digit from the candidates of the row, the column and the block. The 2019 code did this only in the next `step_1_1`. |
| Contradiction | A digit two times, or an empty cell without candidates. Replaces the "3 empty cells" rule. |
| Tree | Fixed array of `AND5_SDK_MAX_NODES` = 2000 nodes, one `HeapAlloc` (about 500 KB). No pointers into a growing array. |
| Order | As in 2019: the last node that is not calculated goes first (depth first). All solutions are counted. |
| File format | The 2019 format (`1,7,0,...`), also `.` and a printed grid. Save writes the 2019 format. |
| Original source | `docs\sudoku.c` stays without change, as the reference. The logic was first written there. |
| Solver file name | `AND5_sudoku.cpp`. The code is C17. `CMakeLists.txt` compiles it as C (`LANGUAGE C`, MSVC `/TC`). As C++ it does not build: the result of `HeapAlloc` (`void *`) needs a cast. |

---

## Tech stack

- Language: C17, no C++, no runtime.
- UI: Win32 API, one window, GDI (`FillRect`, `DrawTextW`), font Segoe UI.
- Menu and keys: resources, `TranslateAcceleratorW`.
- Files: `CreateFileW`, `ReadFile`, `WriteFile`; dialogs `GetOpenFileNameW`, `GetSaveFileNameW`.
- DPI: PerMonitorV2 in the manifest, `GetDpiForWindow`, `WM_DPICHANGED`.
- Build: CMake + MSVC (Visual Studio 2022), x64, `/MT`, Unicode, `/W4`, SubSystem Windows.
- Size of the exe: 265 728 bytes (Release). The icon (9 sizes, 16 to 256 px) is about 115 KB of it.

Source of the badges: [markdown-badges](https://ileriayo.github.io/markdown-badges/).

---

## Project layout

```
AND5_sudoku\
├── CMakeLists.txt
├── README.md                    short description
├── LICENSE                      MIT License
├── docs\
│   ├── sudoku.c                 2019 console version (C++): the logic was first written here. Reference only, not in the build
│   ├── README_FULL.md           full description (this file)
│   ├── UI_example.png           screenshot of the window
│   └── AND5_sudoku_EXAMPLE.txt  example sudoku file
├── bin\
│   └── sudoku.exe               build result
└── src\
    ├── AND5_app.h               common types, constants, prototypes
    ├── AND5_main.c              wWinMain, window, menu commands, status line
    ├── AND5_grid.c              drawing of the grid, keyboard and mouse, given and solved digits
    ├── AND5_sudoku.cpp          solver: logic steps and tree of guesses (C code, compiled as C)
    ├── AND5_file.c              read and write a sudoku file
    ├── AND5_gen.c               generate a new sudoku (Easy, Middle, Hard)
    ├── AND5_resource.h          ids of the icon, menu and commands
    ├── AND5_app.rc              icon, menu, accelerators
    ├── AND5_sudoku.ico          program icon: 9 sizes (16 to 256 px), drawn for each size, transparent corners
    ├── AND5_sudoku.jpeg         design picture of the icon (not in the build)
    └── AND5_app.manifest        Common Controls v6, PerMonitorV2, asInvoker
```

| File | Taken from AND5_Toolbar_Runner |
|---|---|
| `CMakeLists.txt` | structure, options, `bin\` output |
| `src\AND5_app.manifest` | the same file |
| `src\AND5_main.c` | `wWinMain`, window class, message loop |
| `.gitignore`, `LICENSE` | the same files (the `AND5_SCRIPTS_HOME` lines are removed) |

---

## Sudoku file

Example: [`AND5_sudoku_EXAMPLE.txt`](AND5_sudoku_EXAMPLE.txt) (the puzzle of Arto Inkala, 2012).

```
8,0,0,0,0,0,0,0,0
0,0,3,6,0,0,0,0,0
0,7,0,0,9,0,2,0,0
0,5,0,0,0,7,0,0,0
0,0,0,0,4,5,7,0,0
0,0,0,1,0,0,0,3,0
0,0,1,0,0,0,0,6,8
0,0,8,5,0,0,0,1,0
0,9,0,0,0,0,4,0,0
```

| Character | Result |
|---|---|
| `1`..`9` | Digit |
| `0`, `.` | Empty cell |
| space, tab, line end, `,` `;` `\|` `-` `+` | Skipped |
| anything else | The file is not loaded |

Rules:

- Exactly 81 cells, read line by line from the top left.
- A UTF-8 BOM at the start is skipped.
- Maximum file size: 4 KB.
- Save writes 9 lines `d,d,d,d,d,d,d,d,d` with CRLF.

---

## Solver

One run of `AND5_gl_sudoku`:

1. The root node gets the digits of the user.
2. Calculate the last node that is not calculated (`AND5_gl_do_calculation`). The 5 steps run again while they set new digits:
   1. `step_1_1`: fresh candidates, then block singles (a digit with one place in a block), again while something is set.
   2. `step_2_1`: pointing pairs (a digit with two places in a block on one line is removed from the rest of the line).
   3. `step_2_2`: block singles with the new candidates.
   4. `step_2_3`: naked singles (a cell with one candidate).
   5. `step_3_1`: hidden pairs (two digits with the same two places in a block; the two cells keep only these digits).
3. Check the node (`AND5_gl_check_solution`): contradiction → dead, all cells set → solved, else → middle.
4. A middle node gets one child per candidate of the cell with the fewest candidates (`AND5_gl_populate_middle_solutions`).
5. Go to step 2 until no node is left, or the limit of 2000 nodes is reached.

The first solution is shown, all solutions are counted. Two children always differ in one cell, so a solution is never counted two times.

---

## Program structure

### Modules

Source: `src\*.c`.

```mermaid
flowchart LR
    USER[/Keyboard, mouse, menu/]
    FILE[(sudoku file .txt)]

    subgraph EXE [sudoku.exe]
        direction LR
        MAIN["AND5_main.c<br/>window, commands, status"]
        GRID["AND5_grid.c<br/>drawing, input"]
        SDK["AND5_sudoku.cpp<br/>solver"]
        FIO["AND5_file.c<br/>read, write"]
    end

    USER --> MAIN
    MAIN --> GRID
    MAIN --> SDK
    MAIN --> FIO
    FIO --> FILE
    FILE --> FIO

    classDef core fill:#DBEAFE,stroke:#2563EB,color:#172554
    classDef data fill:#FEF3C7,stroke:#D97706,color:#422006
    classDef ui fill:#DCFCE7,stroke:#16A34A,color:#14532D
    classDef ext fill:#FEE2E2,stroke:#DC2626,color:#7F1D1D
    class MAIN core
    class FIO,FILE data
    class GRID,USER ui
    class SDK ext
    style EXE fill:#F8FAFC,stroke:#64748B
```

### Data model

Source: `AND5_app.h` (public types), `AND5_sudoku.cpp` and `AND5_grid.c` (file-local types).

```mermaid
classDiagram
    class AND5_SDK_GRID {
        BYTE Cells[9][9]
    }
    class AND5_SDK_RESULT {
        ULONG Solutions
        ULONG Nodes
        BOOL Complete
        AND5_SDK_GRID First
    }
    class AND5_SDK_BOARD {
        AND5_SDK_GRID Grid
        WORD Marks[9][9]
    }
    class AND5_SDK_NODE {
        AND5_SDK_STATE State
        BOOL Expanded
        AND5_SDK_BOARD Board
    }
    class AND5_SDK_STATE {
        <<enumeration>>
        AND5_NodeNew
        AND5_NodeMiddle
        AND5_NodeDead
        AND5_NodeSolved
    }
    class AND5_GRID_VIEW {
        AND5_SDK_GRID Grid
        BOOL Given[9][9]
        ULONG Row
        ULONG Col
        UINT Dpi
        HFONT DigitFont
        HFONT StatusFont
    }
    AND5_SDK_RESULT *-- AND5_SDK_GRID : First
    AND5_SDK_BOARD *-- AND5_SDK_GRID : Grid
    AND5_SDK_NODE *-- AND5_SDK_BOARD : Board
    AND5_SDK_NODE --> AND5_SDK_STATE
    AND5_GRID_VIEW *-- AND5_SDK_GRID : Grid

    style AND5_SDK_GRID fill:#DBEAFE,stroke:#2563EB,stroke-width:2px,color:#172554
    style AND5_SDK_RESULT fill:#DCFCE7,stroke:#16A34A,stroke-width:2px,color:#14532D
    style AND5_SDK_BOARD fill:#DBEAFE,stroke:#2563EB,stroke-width:2px,color:#172554
    style AND5_SDK_NODE fill:#DBEAFE,stroke:#2563EB,stroke-width:2px,color:#172554
    style AND5_SDK_STATE fill:#FEF3C7,stroke:#D97706,stroke-width:2px,color:#422006
    style AND5_GRID_VIEW fill:#DCFCE7,stroke:#16A34A,stroke-width:2px,color:#14532D
```

- `Cells`: 0 = empty, 1..9 = digit.
- `Marks`: candidates of an empty cell, bit d = digit d (`gl_V` in 2019). 0 for a set cell.
- `Given`: TRUE = digit of the user (black), FALSE = solved digit (blue) or empty.
- `AND5_SDK_STATE` values in 2019 (`calc_decision`): New = -1, Middle = 1, Dead = 2, Solved = 3.
- Memory: the tree is one `HeapAlloc` of 2000 `AND5_SDK_NODE`, released at the end of `AND5_gl_sudoku`.

### Life cycle

```mermaid
stateDiagram-v2
    [*] --> Create : wWinMain
    Create --> Idle : AND5_MainResize<br/>AND5_MainLoad (file argument)
    Idle --> Edit : WM_CHAR, WM_KEYDOWN, WM_LBUTTONDOWN
    Edit --> Idle : AND5_GridChar / AND5_GridKey / AND5_GridClick
    Idle --> Solve : F5
    Solve --> Idle : AND5_gl_sudoku + status
    Idle --> FileIO : Ctrl+O, Ctrl+S
    FileIO --> Idle : AND5_FileLoad / AND5_FileSave
    Idle --> Idle : WM_DPICHANGED / AND5_MainResize
    Idle --> Shutdown : Exit
    Shutdown --> [*] : AND5_GridFree

    classDef start fill:#DBEAFE,stroke:#2563EB,color:#172554
    classDef work fill:#FEF3C7,stroke:#D97706,color:#422006
    classDef idle fill:#DCFCE7,stroke:#16A34A,color:#14532D
    classDef stop fill:#FEE2E2,stroke:#DC2626,color:#7F1D1D

    class Create start
    class Edit,Solve,FileIO work
    class Idle idle
    class Shutdown stop
```

### Solve

Source: `AND5_MainSolve` in `AND5_main.c`, `AND5_gl_sudoku` in `AND5_sudoku.cpp`.

```mermaid
flowchart TD
    A["F5<br/>AND5_MainSolve"] --> B{"AND5_SdkIsValid"}
    B -->|no| X["status<br/>A digit is two times"]
    B -->|yes| C["root node<br/>digits of the user"]
    C --> D["AND5_gl_populate_middle_solutions<br/>each middle node"]
    D --> E{"node not calculated?<br/>AND5_gl_prepare_calculation"}
    E -->|no| R["result<br/>first solution, count, Complete"]
    E -->|yes| F["AND5_gl_do_calculation<br/>step_1_1 ... step_3_1"]
    F --> G{"AND5_gl_check_solution"}
    G -->|dead| D
    G -->|middle| D
    G -->|solved| H["count, keep the first"]
    H --> D
    R --> S["AND5_GridShowSolution<br/>status"]

    style A fill:#DBEAFE,stroke:#2563EB,color:#172554
    style B fill:#FEF3C7,stroke:#D97706,color:#422006
    style E fill:#FEF3C7,stroke:#D97706,color:#422006
    style G fill:#FEF3C7,stroke:#D97706,color:#422006
    style X fill:#FEE2E2,stroke:#DC2626,color:#7F1D1D
    style C fill:#DCFCE7,stroke:#16A34A,color:#14532D
    style D fill:#DCFCE7,stroke:#16A34A,color:#14532D
    style F fill:#DCFCE7,stroke:#16A34A,color:#14532D
    style H fill:#DCFCE7,stroke:#16A34A,color:#14532D
    style R fill:#DCFCE7,stroke:#16A34A,color:#14532D
    style S fill:#DCFCE7,stroke:#16A34A,color:#14532D
```

### Key press

```mermaid
%%{init: {'theme':'base','themeVariables': {'actorBkg':'rgb(219,234,254)','actorBorder':'rgb(37,99,235)','actorTextColor':'rgb(23,37,84)','actorLineColor':'rgb(37,99,235)','signalColor':'rgb(23,37,84)','signalTextColor':'rgb(23,37,84)','noteBkgColor':'rgb(254,243,199)','noteBorderColor':'rgb(217,119,6)','noteTextColor':'rgb(66,32,6)','activationBkgColor':'rgb(220,252,231)','activationBorderColor':'rgb(22,163,74)'}}}%%
sequenceDiagram
    actor User
    box rgb(219, 234, 254) sudoku.exe
        participant Main as AND5_main.c
        participant Grid as AND5_grid.c
    end

    User->>Main: WM_CHAR digit
    Main->>+Grid: AND5_GridChar
    alt 1..9, 0, space, dot, Backspace
        Grid->>Grid: AND5_GridClearSolution
        Grid-->>Main: TRUE
        Main->>Main: status "Press F5 to solve."
        Main->>Grid: WM_PAINT / AND5_GridPaint
    else other character
        Grid-->>Main: FALSE
    end
    deactivate Grid
```

---

## Build

Needed: Visual Studio 2022 with the workload "Desktop development with C++" (it includes CMake).

From Developer PowerShell for VS 2022, in the project folder:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

Result: `bin\sudoku.exe`. One file, no installer. The folder `build` has only intermediate files.

---

## Run

```powershell
.\bin\sudoku.exe                                 # empty grid
.\bin\sudoku.exe .\docs\AND5_sudoku_EXAMPLE.txt  # open the file at the start
```

---

## Test results (2026-12-02)

MSVC 14.37, Release x64, `/W4`, 0 warnings.

Solver (`AND5_sudoku.cpp` with a console test program):

| Test | Expected | Result |
|---|---|---|
| Example of the 2019 help text | 1 solution | OK: 1 solution, 3 nodes, 0.2 ms |
| Puzzle of Arto Inkala (`AND5_sudoku_EXAMPLE.txt`) | 1 solution | OK: 1 solution, 297 nodes, 4.8 ms |
| Puzzle with 17 digits | 1 solution | OK: 1 solution, logic only (1 node) |
| Empty grid | limit, "at least" | OK: 923 solutions, Complete = FALSE, 11.7 ms |
| Only the first 3 lines of the example | limit, "at least" | OK: 940 solutions, Complete = FALSE |
| `12345678.` and a 9 in the column of the empty cell | no solution | OK: 0 solutions, Complete = TRUE |
| `11` in row 1 | `AND5_SdkIsValid` = FALSE | OK |
| Each found solution (debug run, 662 solutions of a puzzle with many solutions) | full, valid, has the digits of the user, no repeat | OK: 0 bad, 0 repeated |

File (`AND5_file.c` with a console test program):

| Test | Expected | Result |
|---|---|---|
| Load `AND5_sudoku_EXAMPLE.txt` | TRUE | OK |
| Save, load again | the same grid | OK |
| Format with `.`, no commas, UTF-8 BOM | the same grid | OK |
| 3 digits only | FALSE | OK |
| A letter in the file | FALSE | OK |
| File is missing | FALSE | OK |

Window (`PrintWindow` screenshots, commands sent with `SendMessage`):

| Test | Expected | Result |
|---|---|---|
| Start with the file argument | grid with black digits, status "Opened ..." | OK |
| `IDM_SDK_SOLVE` | blue solution, "Solved. The solution is unique." | OK (screenshot in [UI example](#ui-example)) |
| `8`, `8` with `WM_CHAR`, then arrow down | two 8 in row 1, selection goes down | OK |
| `IDM_SDK_SOLVE` with two 8 in a row | status "A digit is two times in a row, column or block." | OK |
| `IDM_FILE_EXIT` | exit code 0 | OK |
| Real mouse click, real keyboard | | Not tested (needs a person at the screen) |
| Open and Save dialogs | | Not tested (needs a person at the screen) |
| DPI change between monitors | | Not tested (one monitor, 96 DPI) |

---

## Open items

- [x] Port of the 2019 logic to C17.
- [x] Window with the grid, menu, keyboard, file open and save.
- [ ] Test with a person: mouse, dialogs, DPI 125 % and 150 %.
- [ ] Button or menu item "Next solution" when there are more solutions.
- [ ] Show the time of the solve and the count of nodes in the status line.

---

## License

MIT License. Copyright (c) 2026 Andrey Naralchuk. See [LICENSE](../LICENSE).
