#ifndef CHECKERS_H
#define CHECKERS_H

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

/* Using unsigned long long (64-bit) for bitboards */
typedef unsigned long long U64;

typedef struct {
    U64 red;    /* player 1 pieces (e.g., red) */
    U64 red_k;  /* player 1 kings */
    U64 black;  /* player 2 pieces (e.g., black) */
    U64 black_k;/* player 2 kings */
    int turn;   /* 0 = red, 1 = black */
    int move_number;
} GameState;

/* Initialization */
void InitStartingPosition(GameState *g);

/* Printing/display */
void PrintBoard(const GameState *g);
void PrintBitboard(U64 b);

/* Utilities */
int IsOccupied(const GameState *g, int pos);
int IsRed(const GameState *g, int pos);
int IsBlack(const GameState *g, int pos);
int IsKing(const GameState *g, int pos);
int IndexFromCoord(const char *coord); /* "a1".."h8" -> bit index (0..63) */
void CoordFromIndex(int idx, char *out); /* write 2-char coord */

/* Movement */
bool MakeMove(GameState *g, int from, int to, bool apply_if_valid, char *errmsg, size_t errmsg_len);
bool HasAnyMoves(const GameState *g, int player);
bool IsWin(const GameState *g, int *winner);

/* Save/Load */
bool SaveGame(const GameState *g, const char *filename);
bool LoadGame(GameState *g, const char *filename);

#endif /* CHECKERS_H */

