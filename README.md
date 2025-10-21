# BitBoard Checkers — CS3503 Project 1

Reference: project specification (Phase 1 + Phase 2). See instructor PDF used to implement this. :contentReference[oaicite:1]{index=1}

## Files in this project
- `bitops.h`, `bitops.c` — Phase 1 bit-manipulation functions and tests
- `checkers.h`, `checkers.c` — Phase 2 bitboard checkers engine (64-bit)
- `main.c` — CLI program (Phase 1 test + playable game)
- `Makefile` — build rules

## Build
Requirements: `gcc` (or any C11 compatible compiler), make.

```bash
# in the project folder
make
# produces executable: ./checkers

