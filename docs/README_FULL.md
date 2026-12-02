# AND5_sudoku - full description

Short version: [README.md](../README.md).

![C](https://img.shields.io/badge/c-%2300599C.svg?style=for-the-badge&logo=c&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-%23008FBA.svg?style=for-the-badge&logo=cmake&logoColor=white)
![Visual Studio](https://img.shields.io/badge/Visual%20Studio%202022-%235C2D91.svg?style=for-the-badge&logo=visualstudio&logoColor=white)
![Windows](https://img.shields.io/badge/Win32%20API-%230078D6.svg?style=for-the-badge&logo=windows&logoColor=white)
![Markdown](https://img.shields.io/badge/markdown-%23000000.svg?style=for-the-badge&logo=markdown&logoColor=white)
![Mermaid](https://img.shields.io/badge/Mermaid-%23FF3670.svg?style=for-the-badge&logo=mermaid&logoColor=white)

<hr>

A small Windows sudoku solver. One window with a 9 x 9 grid and a menu. You type the digits, open a text file or generate a new sudoku, press F5, and the program shows the solution. The solver is the logic of the 2019 console version, ported to C17 and the AND5 code style. The logic was first written in [`docs/sudoku.c`](sudoku.c) (C++). The functions of the solver have the names of `sudoku.c` with the prefix `AND5_`.

**Status: working.** Built with MSVC, `/W4`, 0 warnings. A real mouse click and a real DPI change are not tested yet.

---

## Contents

1. [UI example](#ui-example)
2. [Commands](#commands)
3. [Decisions](#decisions)
4. [Tech stack](#tech-stack)
5. [Project layout](#project-layout)
6. [Sudoku file](#sudoku-file)
7. [Solver](#solver)
8. [Program structure](#program-structure)
9. [Build and run](#build-and-run)
10. [Open items](#open-items)
11. [License](#license)

---

## UI example

The window after a sudoku is loaded and F5 (screenshot of an older version):

![UI example: Sudoku window with a solved puzzle](UI_example.png)

- Black digits: the digits of the user (keyboard, file or generator). Only these go to the solver.
- Blue digits: the solution.
- Light blue cell: the selected cell. The keyboard writes into it.
- The line below the grid: the status. It tells the result of the last action.

---

## Commands

| Menu | Key | Action |
|---|---|---|
| File → Open... | Ctrl+O | Open a sudoku file. A bad file: message "File is not a sudoku (81 digits 0-9 are necessary)" |
| File → Save... | Ctrl+S | Save the grid in the 2019 format. The solution is saved too, if it is shown |
| File → Exit | | Close the program |
| Sudoku → Clear | Ctrl+N | Empty grid |
| Sudoku → Generate New → Easy / Middle / Hard | | New random sudoku with one solution: 38 / 30 / 24 digits |
| Sudoku → Solve | F5 | Solve the digits of the user |
| Help → About | | About window |

| Key in the grid | Action |
|---|---|
| `1`..`9` | Set the digit, go to the next cell |
| `0`, space, `.` | Clear the cell, go to the next cell |
| Backspace, Delete | Clear the cell, stay |
| Arrows | Move the selection. At the border it goes to the other side |
| Mouse click | Select the cell |

A change of a digit removes the shown solution.

| Status after F5 | Meaning |
|---|---|
| `Solved. The solution is unique.` | One solution, all variants are checked |
| `Found N solutions. Shown: the first.` | More than one solution, all variants are checked |
| `Found at least N solutions. Shown: the first.` | The limit of 100 nodes is reached |
| `No solution for this sudoku.` | All variants are checked, none is a solution |
| `No solution found. Not all variants are checked.` | The limit is reached, no solution yet |
| `A digit is two times in a row, column or block.` | Error in the digits of the user. The solver does not start |

---

## Decisions

| Question | Decision |
|---|---|
| Language | C17 like AND5_Toolbar_Runner. The 2019 C++ code is ported, not linked. |
| UI | One window, the grid is drawn with GDI. No edit controls: 81 controls are more code and cannot center the digit vertically. |
| Window size | Fixed. Calculated from the grid size and the DPI (`AdjustWindowRectExForDpi`). |
| Solver logic | As in 2019, step by step, also the limits of 2019 (100 nodes, end of a branch by the count of empty cells). |
| Candidates | A bit mask (`WORD`, bit d = digit d) instead of `std::vector<char>`. |
| Generator | Random full grid, then digits are removed in random order while the solution stays unique. The level is set by the count of digits only. Own backtracking check, not the 2019 solver. |
| File format | The 2019 format (`1,7,0,...`), also `.` and a printed grid. Save writes the 2019 format. |
| Solver file name | `AND5_sudoku.cpp`, but the code is C17. `CMakeLists.txt` compiles it as C (`LANGUAGE C`, MSVC `/TC`). |

---

## Tech stack

- Language: C17, no C++, no runtime.
- UI: Win32 API, one window, GDI (`FillRect`, `DrawTextW`), font Segoe UI.
- Menu and keys: resources (`MENU`, `ACCELERATORS`), `TranslateAcceleratorW`.
- Files: `CreateFileW`, `ReadFile`, `WriteFile`; dialogs `GetOpenFileNameW`, `GetSaveFileNameW`.
- DPI: PerMonitorV2 in the manifest, `GetDpiForWindow`, `WM_DPICHANGED`.
- Build: CMake + MSVC (Visual Studio 2022), x64, `/MT`, Unicode, `/W4`. The exe is about 265 KB, the icon is about 115 KB of it.

Source of the badges: [markdown-badges](https://ileriayo.github.io/markdown-badges/).

---

## Project layout

```
AND5_sudoku\
├── CMakeLists.txt
├── README.md                    short description
├── LICENSE                      MIT License
├── docs\
│   ├── sudoku.c                 2019 console version (C++): the logic was first written here. Not in the build
│   ├── README_FULL.md           full description (this file)
│   ├── UI_example.png           screenshot of the window
│   └── AND5_sudoku_EXAMPLE.txt  example sudoku file
├── bin\
│   └── sudoku.exe               build result
└── src\
    ├── AND5_app.h               common types, constants, prototypes
    ├── AND5_main.c              wWinMain, window, menu commands, status line
    ├── AND5_grid.c              drawing of the grid, keyboard and mouse
    ├── AND5_sudoku.cpp          solver: logic steps and tree of guesses (C code, compiled as C)
    ├── AND5_gen.c               generator of a new sudoku
    ├── AND5_file.c              read and write a sudoku file
    ├── AND5_resource.h          ids of the icon, menu and commands
    ├── AND5_app.rc              icon, menu, accelerators
    ├── AND5_sudoku.ico          program icon, 9 sizes (16 to 256 px)
    ├── AND5_sudoku.jpeg         design picture of the icon (not in the build)
    └── AND5_app.manifest        Common Controls v6, PerMonitorV2, asInvoker
```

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

Exactly 81 cells, read line by line from the top left. A UTF-8 BOM is skipped. Maximum file size: 4 KB. Save writes 9 lines `d,d,d,d,d,d,d,d,d` with CRLF.

---

## Solver

One run of `AND5_gl_sudoku`:

1. The root node gets the digits of the user.
2. Calculate the last node that is not calculated (`AND5_gl_do_calculation`). The 5 steps run again until the count of changes is the same as in the pass before:
   1. `step_1_1`: fresh candidates, then block singles (a digit with one place in a block).
   2. `step_2_1`: pointing pairs (a digit with two places in a block on one line is removed from the rest of the line).
   3. `step_2_2`: block singles with the new candidates.
   4. `step_2_3`: naked singles (a cell with one candidate).
   5. `step_3_1`: hidden pairs (two digits with the same two places in a block; the two cells keep only these digits).
3. Check the node (`AND5_gl_check_solution`) by the count of empty cells: 0 → solved, 1 to 3 → dead, 4 or more → middle.
4. A middle node gets one child per candidate of the cell with the fewest candidates (`AND5_gl_populate_middle_solutions`).
5. Go to step 2 until no node is left, or the limit of 100 nodes is reached.

The first solution is shown, all solutions are counted.

---

## Program structure

### Modules

```mermaid
flowchart LR
    USER[/Keyboard, mouse, menu/]
    FILE[(sudoku file .txt)]

    subgraph EXE [sudoku.exe]
        direction LR
        MAIN["AND5_main.c<br/>window, commands, status"]
        GRID["AND5_grid.c<br/>drawing, input"]
        SDK["AND5_sudoku.cpp<br/>solver"]
        GEN["AND5_gen.c<br/>generator"]
        FIO["AND5_file.c<br/>read, write"]
    end

    USER --> MAIN
    MAIN --> GRID
    MAIN --> SDK
    MAIN --> GEN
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
    class SDK,GEN ext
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
        ULONG Children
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
- Memory: the tree is one `HeapAlloc` of 100 `AND5_SDK_NODE` (`AND5_SDK_MAX_NODES`), released at the end of `AND5_gl_sudoku`.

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

---

## Build and run

Needed: Visual Studio 2022 with the workload "Desktop development with C++" (it includes CMake). From Developer PowerShell for VS 2022, in the project folder:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

Result: `bin\sudoku.exe`. One file, no installer.

```powershell
.\bin\sudoku.exe                                 # empty grid
.\bin\sudoku.exe .\docs\AND5_sudoku_EXAMPLE.txt  # open the file at the start
```

---

## Open items

- [ ] Solver: on some generated sudoku F5 shows "Found N solutions", but the sudoku has one solution (limits of the 2019 logic).
- [ ] Test with a person: mouse, dialogs, DPI 125 % and 150 %.
- [ ] Button or menu item "Next solution" when there are more solutions.
- [ ] Show the time of the solve and the count of nodes in the status line.

---

## License

MIT License. Copyright (c) 2026 Andrey Naralchuk. See [LICENSE](../LICENSE).
