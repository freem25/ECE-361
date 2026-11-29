# ECE 361 - Homework 9

## Overview

This assignment implements a hash table abstract data type (ADT) in C using separate chaining with linked lists. The hash table stores nonnegative integer keys, tracks how many times each key is added, counts distinct keys, and determines the length of the longest chain.

## Files

- `ht.h`: Public hash table ADT interface.
- `ht.c`: Hash table implementation.
- `tests/test_ht.c`: Functional test suite.
- `Makefile`: Build, test, memory verification, and cleanup commands.
- `README.md`: Assignment documentation.
- `AI_USAGE.md`: Documentation of AI assistance.

## Build and Test

Compile the program:

```bash
make
```

Run the functional tests:

```bash
make test
```

Check for memory leaks and memory errors using Valgrind:

```bash
make memcheck
```

Remove generated object files and executables:

```bash
make clean
```

## Table 2 Results

| Keys Added | Buckets | Longest Chain |
|---|---:|---:|
| 1, 2, 3, ..., 1000 | 10 | 100 |
| 1, 2, 3, ..., 1000 | 1000 | 1 |
| 10, 20, 30, ..., 10000 | 1000 | 10 |
| 10, 20, 30, ..., 10000 | 1009 | 1 |

## Table 2 Explanation

Row 3 produces a longest chain of 10 instead of 1 because the keys are multiples of 10 and 1000 is divisible by 10, causing the modulo operation to distribute 1000 keys across only 100 buckets. Using 1009 buckets fixes this because 1009 and 10 are relatively prime, so the first 1000 multiples of 10 produce distinct bucket indices and a longest chain of 1.

## Verification Results

- All 12 functional tests passed.
- All four Table 2 scenarios passed.
- Individual PASS and FAIL reporting verified.
- Nonzero exit status on failure verified.
- Simulated memory allocation failures handled correctly.
- Valgrind reported zero memory leaks.
- Valgrind reported zero memory errors.
