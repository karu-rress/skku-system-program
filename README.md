# [SKKU] System Program

This repository contains the assignment for the **[SWE2001] System Program** course at Sungkyunkwan University in Fall 2026. The assignment covers program profiling & optimization.

## Course Information

| Field | Details |
|---|---|
| **Course Title** | **System Program**<br>시스템프로그램 |
| **Institution** | Sungkyunkwan University |
| **Department** | Dept. of Computer Science and Engineering |
| **Semester** | Fall 2026 |
| **Grade** | A+ |

## Assignment Overview

### Objective
- Profiling and optimizing a given target program through multiple stages of optimization.
- Target program: Bigram Analyzer
  - Remove special characters from input text files (except single quotes).
  - Convert all consecutive blank characters into a single blank character.
  - Perform additional operations such as lowercase conversion, hashing, scanning, and sorting.

### Details
- Using the `gprof` tool in a Linux environment, the assignment will be conducted in the following sequence:
  1. Implement and test/validate the target program.
  2. Profile the target program's performance and analyze the results.
  3. Based on the analysis, select functions for optimization.
  4. Perform code optimization on the selected functions and validate the changes.
  5. Repeat steps 2-4 for the optimized program.
  6. Terminate the process when sufficient optimization is achieved.
- Note: It is recommended to fix the optimization level of `gcc` to the default (`-Og`).
- Use `input.txt` as the input file for testing and validation.


## Requirements

- GCC 14 or higher, supporting C23 standard
- gprof

## Getting Started

1. Clone the repository
2. Navigate to the project directory
3. Compile the target program:
   ```bash
   $ gcc -o "OUTPUT" "SOURCE" -std=c23 -Wall -Wextra -Og -pg
   ```
4. Run the program:
   ```bash
   $ ./OUTPUT input.txt
   ```
5. Generate profiling data:
   ```bash
   $ gprof "OUTPUT" gmon.out > "OUTPUT".result
   ```
