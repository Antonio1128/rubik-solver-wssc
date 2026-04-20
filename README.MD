# Rubik's Cube Solver — Wenglor Students Software Challenge 2026

## Description

A 3×3×3 Rubik’s Cube solver using the **Kociemba Two-Phase algorithm**, implemented in pure C (no external dependencies).

It solves 10,000 cubes from `input.txt` and writes the solutions to `solutions.txt`.

## Algorithm

The Kociemba Two-Phase algorithm splits the solving process into two stages:

1. **Phase 1** — Reduces the cube to the subgroup  
   G1 = ⟨U, D, R2, F2, L2, B2⟩  
   by correcting edge orientation, corner orientation, and the UD-slice position.  
   Uses IDA* with pruning tables (CO × UD-slice and EO × UD-slice).

2. **Phase 2** — Solves the cube completely from G1, using only the moves:  
   U, U', U2, D, D', D2, R2, F2, L2, B2.  
   Pruning tables: CP × UD-slice-permutation and Edge8 × UD-slice-permutation.

## Data Structures

- **Cubie representation**: 8 corners (permutation + orientation) and 12 edges (permutation + orientation)
- **Move tables**: Precomputed tables for all 18 moves on each coordinate
- **Pruning tables**: ~4 MB total, generated via BFS at startup (~0.3s)

## Performance

- **Solutions**: average ~21 moves per cube
- **Speed**: ~20 seconds for 10,000 cubes
- **Memory usage**: ~8 MB (move tables + pruning tables)

## Compilation

### Windows (MinGW / GCC)

    gcc -O2 -o solver.exe solver.c

### Linux

    gcc -O2 -o solver solver.c

## Usage

    # Place input.txt in the same folder as the executable
    solver.exe
    # Results will be written to solutions.txt

## Input Format

Each line contains 54 characters representing the cube state:

    U(9) [L(3) F(3) R(3) B(3)] × 3 rows  D(9)

Color notation:
- Y = yellow (top)
- R = red (left)
- G = green (front)
- O = orange (right)
- B = blue (back)
- W = white (bottom)

Example of a solved cube:

    YYYYYYYYYRRRGGGOOOBBBRRRGGGOOOBBBRRRGGGOOOBBBWWWWWWWWW

## Output Format

Each line contains the solution for the corresponding cube, as a sequence of moves separated by spaces:

    U R2 F' D2 L B2 ...

Moves:
- U, R, F, D, L, B (90° clockwise)
- U2, R2, F2, D2, L2, B2 (180°)
- U', R', F', D', L', B' (90° counterclockwise)

## Project Structure

    ├── solver.c          # Full source code
    ├── solver.exe        # Windows executable
    ├── input.txt         # 10,000 cubes to solve
    ├── solutions.txt     # Generated solutions
    ├── validator.exe     # Official validator
    └── README.md

## Author

Wenglor Students Software Challenge 2026

## Status

This project is a work in progress.

- The solver is partially functional.
- Phase 1 is implemented and working.
- Phase 2 is not fully optimized / may fail for some cases.
- Some cubes may not be solved correctly or may produce invalid solutions.

Further improvements and bug fixes are in progress.