# AND5_sudoku

Full description: [docs/README_FULL.md](docs/README_FULL.md).

![C](https://img.shields.io/badge/c-%2300599C.svg?style=for-the-badge&logo=c&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-%23008FBA.svg?style=for-the-badge&logo=cmake&logoColor=white)
![Visual Studio](https://img.shields.io/badge/Visual%20Studio%202022-%235C2D91.svg?style=for-the-badge&logo=visualstudio&logoColor=white)
![Windows](https://img.shields.io/badge/Win32%20API-%230078D6.svg?style=for-the-badge&logo=windows&logoColor=white)
![Markdown](https://img.shields.io/badge/markdown-%23000000.svg?style=for-the-badge&logo=markdown&logoColor=white)
![Mermaid](https://img.shields.io/badge/Mermaid-%23FF3670.svg?style=for-the-badge&logo=mermaid&logoColor=white)

<hr>

A small Windows sudoku solver. One window with a 9 x 9 grid and a menu. You type the digits or open a text file, press F5, and the program shows the solution. The solver is the logic of the 2019 console version, ported to C. The logic was first written in 2019 [`docs/sudoku.c`](docs/sudoku.c).

**Status: working.** Built with MSVC, `/W4`, 0 warnings. The solver is tested on 7 puzzles, the window with screenshots. A real mouse click and a real DPI change are not tested yet.

## 📥 Download

You can download the latest stable version of the program on the releases page:

[![Download Latest Release](https://img.shields.io/github/v/release/AndreyNaralchuk/AND5_sudoku?style=for-the-badge&label=Download&logo=github)](https://github.com/AndreyNaralchuk/AND5_sudoku/releases/latest)

| Platform | File | Size | Note |
| :--- | :--- | ---: | :--- |
| **Windows** | [`sudoku.exe`](https://github.com/AndreyNaralchuk/AND5_sudoku/releases/latest/download/sudoku.exe) | 264 KB | Windows 10 and later, x64, one file, no installer |

## UI example

Open a file or type the digits, then press F5.

![UI example: Sudoku window with a solved puzzle](docs/UI_example.png)

- Black digits: your digits (from the keyboard or the file).
- Blue digits: the solution.
- The line below the grid: the result (unique solution, more solutions, no solution, error).

## Quick start

Download `sudoku.exe` (see [Download](#-download)) and start it, or build from the source:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
.\bin\sudoku.exe .\docs\AND5_sudoku_EXAMPLE.txt
```

Then press F5.

## Commands

| Command | Action |
|---|---|
| File → Open... (Ctrl+O) | Open a sudoku file |
| File → Save... (Ctrl+S) | Save the grid (with the solution, if it is shown) |
| Sudoku → Clear (Ctrl+N) | Empty grid |
| Sudoku → Generate New → Easy / Middle / Hard | New random sudoku with one solution: 38 / 30 / 24 digits |
| Sudoku → Solve (F5) | Solve |
| Help → About | About window |

Keyboard in the grid: `1`..`9` set a digit, `0` / space / `.` clear the cell, Backspace / Delete clear without a move, arrows move. A click selects a cell. A change removes the old solution.

Command line: `sudoku.exe [file]` opens the file at the start.

## Sudoku file in short

9 lines, 9 digits each, `0` = empty cell (format of the 2019 version):

```
8,0,0,0,0,0,0,0,0
0,0,3,6,0,0,0,0,0
0,7,0,0,9,0,2,0,0
```

- Also allowed: `.` for an empty cell, no commas, a printed grid with `|`, `-`, `+`.
- Exactly 81 cells. Other characters: the file is not loaded.

Full example: [`docs/AND5_sudoku_EXAMPLE.txt`](docs/AND5_sudoku_EXAMPLE.txt).

## Solver in short

The solver fills the cells with the 5 logic steps of the 2019 version (block singles two times, pointing pairs, naked singles, hidden pairs). When the steps stop, it makes a tree of guesses and counts all solutions. The tree has a limit of 2000 nodes. Then the result is "Found at least N solutions".

Details and the problems of the 2019 code: [docs/README_FULL.md](docs/README_FULL.md#source-analysis).

## Tech stack

- C17, no C++, no runtime.
- Win32 API: one window, GDI drawing, menu and accelerators from the resources, `GetOpenFileNameW`.
- CMake + MSVC (Visual Studio 2022), x64, `/MT`, Unicode, `/W4`. The exe is about 260 KB (the icon is about 115 KB of it).

## Program structure

Diagrams of the modules, data model, life cycle and solver: [docs/README_FULL.md](docs/README_FULL.md#program-structure).

## License

MIT License. Copyright (c) 2026 Andrey Naralchuk. See [LICENSE](LICENSE).
