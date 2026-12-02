cmake_minimum_required(VERSION 3.21)
project(AND5_sudoku C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# The exe goes to bin\ for every configuration.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE ${CMAKE_SOURCE_DIR}/bin)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG ${CMAKE_SOURCE_DIR}/bin)

add_executable(AND5_sudoku WIN32
    src/AND5_main.c
    src/AND5_grid.c
    src/AND5_sudoku.cpp
    src/AND5_file.c
    src/AND5_gen.c
    src/AND5_app.h
    src/AND5_resource.h
    src/AND5_app.rc
    src/AND5_app.manifest
)

# The solver has the extension .cpp, but the code is C17. Compile it as C (/TC).
set_source_files_properties(src/AND5_sudoku.cpp PROPERTIES LANGUAGE C)

# The result file is bin\sudoku.exe.
set_target_properties(AND5_sudoku PROPERTIES OUTPUT_NAME sudoku)

target_compile_definitions(AND5_sudoku PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN)
target_compile_options(AND5_sudoku PRIVATE /W4)
target_link_libraries(AND5_sudoku PRIVATE user32 gdi32 shell32 comdlg32)
