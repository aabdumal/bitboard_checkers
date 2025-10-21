#include "checkers.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

/* Bit helpers */
static inline U64 bit(int i) {
    if (i < 0 || i >= 64) return 0ull;
    return (1ull << i);
}

/* Bitboard masks for board edges to prevent wrap-around moves */
static const U64 FILE_A = 0x0101010101010101ull; /* column a bits */
static const U64 FILE_H = 0x8080808080808080ull; /* column h bits */
static const U64 RANK_1 = 0x00000000000000FFull;
static const U64 RANK_8 = 0xFF00000000000000ull;

/* Start position - standard checkers initial layout on dark squares
   We'll place red on top (bits high) and black on bottom (bits low)
   BUT to match the bit numbering in spec (0..63 with bit 0 at top-left?),
   we'll follow the PDF mapping assumption: bit 0 is top-left, bit 63 bottom-right.
   We'll populate initial squares by reading standard checkers starting rows.
*/

/* Helper to set piece on board */
static void set_piece(U64 *board, int pos) { *board |= bit(pos); }
static void clear_piece(U64 *board, int pos) { *board &= ~bit(pos); }
static int get_bit_u64(U64 b, int pos) { return ( (b & bit(pos)) != 0 ) ? 1 : 0; }

/* Initialize a typical start position (top 3 rows: black; bottom 3 rows: red) */
/* Note: players orientation: red moves "up" (towards lower bit index or higher?).
   We'll define:
   - Red is player 0 and moves "upwards" (toward decreasing rank numbers in our coordinate a1-h8).
   - Black is player 1 and moves "downwards".
   To avoid confusion, our legal move directions check using row/col arithmetic.
*/
void InitStartingPosition(GameState *g) {
    memset(g, 0, sizeof(GameState));
    /* We'll use a standard visual mapping: bit index -> row, col
       index = row * 8 + col, row 0 = top (rank 8 visually), row 7 = bottom (rank 1)
       But for simplicity, we'll initialize pieces on the dark squares used by checkers:
       Top three rows (rows 0-2) as black pieces, bottom three rows (rows 5-7) as red pieces.
    */
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 8; ++col) {
            if ( (row + col) % 2 == 1 ) {
                int idx = row * 8 + col;
                set_piece(&g->black, idx);
            }
        }
    }
    for (int row = 5; row < 8; ++row) {
        for (int col = 0; col < 8; ++col) {
            if ( (row + col) % 2 == 1 ) {
                int idx = row * 8 + col;
                set_piece(&g->red, idx);
            }
        }
    }
    g->red_k = 0ull;
    g->black_k = 0ull;
    g->turn = 0; /* red starts (commonly black or red can start; we pick red) */
    g->move_number = 1;
}

/* Print a single bitboard */
void PrintBitboard(U64 b) {
    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 8; ++col) {
            int idx = row * 8 + col;
            putchar( (b & bit(idx)) ? '1' : '.' );
            putchar(' ');
        }
        putchar('\n');
    }
}

/* PrintBoard - ASCII with coordinates.
   We'll print rows 8 down to 1 to match human chess/checkers board standard.
   Coordinates: a1 is bottom-left; a8 top-left.
   Index mapping: idx = (7 - rvis) * 8 + col  OR we'll compute coordinates accordingly.
*/
void PrintBoard(const GameState *g) {
    puts("    a  b  c  d  e  f  g  h");
    puts("   ------------------------");
    for (int display_row = 8; display_row >= 1; --display_row) {
        int r = display_row - 1; /* 0..7 bottom->top */
        printf("%d |", display_row);
        for (int col = 0; col < 8; ++col) {
            int idx = (7 - r) * 8 + col; /* map display row to bit index */
            char ch = '.';
            if (get_bit_u64(g->red, idx)) ch = 'r';
            if (get_bit_u64(g->red_k, idx)) ch = 'R';
            if (get_bit_u64(g->black, idx)) ch = 'b';
            if (get_bit_u64(g->black_k, idx)) ch = 'B';
            printf(" %c ", ch);
        }
        printf("| %d\n", display_row);
    }
    puts("   ------------------------");
    puts("    a  b  c  d  e  f  g  h");
    printf("Turn: %s (move %d)\n", (g->turn==0) ? "Red" : "Black", g->move_number);
}

/* Helpers to check occupancy and ownership */
int IsOccupied(const GameState *g, int pos) {
    U64 all = g->red | g->red_k | g->black | g->black_k;
    return get_bit_u64(all, pos);
}
int IsRed(const GameState *g, int pos) {
    return get_bit_u64(g->red, pos) || get_bit_u64(g->red_k, pos);
}
int IsBlack(const GameState *g, int pos) {
    return get_bit_u64(g->black, pos) || get_bit_u64(g->black_k, pos);
}
int IsKing(const GameState *g, int pos) {
    return get_bit_u64(g->red_k, pos) || get_bit_u64(g->black_k, pos);
}

/* Convert human coordinate like "a1" to index 0..63
   a1 bottom-left -> correspond to bit index (row 0 bottom) ?
   We'll map:
   - file a..h -> col 0..7
   - rank 1..8 -> row 0..7 (bottom->top)
   - bit index = (7 - row) * 8 + col  (so that top row maps to low index?)
   This mirrors the PrintBoard mapping: idx = (7 - (rank-1))*8 + col
   So "a1": rank 1 row=0 -> idx=(7-0)*8+0=56
*/
int IndexFromCoord(const char *coord) {
    if (!coord || strlen(coord) < 2) return -1;
    char file = tolower(coord[0]);
    char rankc = coord[1];
    if (file < 'a' || file > 'h') return -1;
    if (rankc < '1' || rankc > '8') return -1;
    int col = file - 'a';
    int row = (rankc - '1'); /* 0..7 bottom->top */
    int idx = (7 - row) * 8 + col;
    return idx;
}

/* CoordFromIndex */
void CoordFromIndex(int idx, char *out) {
    if (idx < 0 || idx >= 64) { strcpy(out, "??"); return; }
    int row_from_top = idx / 8; /* 0..7 top->bottom */
    int col = idx % 8;
    int row_vis = 7 - row_from_top; /* 0..7 bottom->top */
    char file = 'a' + col;
    char rankc = '1' + row_vis;
    out[0] = file; out[1] = rankc; out[2] = '\0';
}

/* Movement rules:
   - non-king: red moves up the board (toward decreasing row_from_top index?)
     With our mapping, red pieces start at bottom rows; red moves "up" visually (toward higher display ranks).
   - We'll compute row/col of from/to to validate diagonals and capture jumps.
*/

/* Helper to compute row/col from index with display orientation */
static void rc_from_index(int idx, int *r_out, int *c_out) {
    /* idx 0..63 top->bottom left->right -> row_from_top = idx/8 */
    int row_from_top = idx / 8;
    int col = idx % 8;
    /* visualize row bottom->top */
    int row_vis = 7 - row_from_top;
    *r_out = row_vis;
    *c_out = col;
}

/* MakeMove:
   - from, to are indices 0..63
   - if apply_if_valid == true, perform the move on g; otherwise only validate
   - returns true if valid (and applied if apply_if_valid)
   - captures: single jumps only (chain jumps not automatically enforced; after a capture the player may continue manually)
*/
bool MakeMove(GameState *g, int from, int to, bool apply_if_valid, char *errmsg, size_t errmsg_len) {
    if (errmsg && errmsg_len) errmsg[0] = '\0';
    if (from < 0 || from >= 64 || to < 0 || to >= 64) {
        if (errmsg) snprintf(errmsg, errmsg_len, "Position out of range.");
        return false;
    }
    if (from == to) {
        if (errmsg) snprintf(errmsg, errmsg_len, "From and To are the same.");
        return false;
    }
    if (!IsOccupied(g, from)) {
        if (errmsg) snprintf(errmsg, errmsg_len, "No piece at from square.");
        return false;
    }
    int player = g->turn; /* 0=red,1=black */
    int owner_is_red = IsRed(g, from);
    if ( (player == 0 && !owner_is_red) || (player == 1 && owner_is_red) ) {
        if (errmsg) snprintf(errmsg, errmsg_len, "Not your piece.");
        return false;
    }
    if (IsOccupied(g, to)) {
        if (errmsg) snprintf(errmsg, errmsg_len, "Destination occupied.");
        return false;
    }
    /* compute row/col */
    int fr, fc, tr, tc;
    rc_from_index(from, &fr, &fc);
    rc_from_index(to, &tr, &tc);
    int dr = tr - fr;
    int dc = tc - fc;
    /* must be diagonal move: abs(dc) == abs(dr) */
    if (abs(dc) != abs(dr)) {
        if (errmsg) snprintf(errmsg, errmsg_len, "Move must be diagonal.");
        return false;
    }
    bool from_is_king = IsKing(g, from);
    /* Non-king move directions: red moves up (dr > 0), black moves down (dr < 0) */
    if (!from_is_king) {
        if (player == 0 && dr <= 0) {
            if (errmsg) snprintf(errmsg, errmsg_len, "Red pieces move upward (to higher ranks).");
            return false;
        }
        if (player == 1 && dr >= 0) {
            if (errmsg) snprintf(errmsg, errmsg_len, "Black pieces move downward (to lower ranks).");
            return false;
        }
    }
    /* Simple move (one diagonal step) */
    if (abs(dr) == 1 && abs(dc) == 1) {
        if (!apply_if_valid) return true;
        /* move piece */
        bool was_king = from_is_king;
        /* remove from source */
        if (IsRed(g, from)) {
            clear_piece(&g->red, from);
            clear_piece(&g->red_k, from);
        } else {
            clear_piece(&g->black, from);
            clear_piece(&g->black_k, from);
        }
        /* place at destination (king status preserved or promoted) */
        bool promote = false;
        if (player == 0 && tr == 7) promote = true; /* red reaches rank 8 (vis) -> top? careful chose mapping */
        if (player == 1 && tr == 0) promote = true; /* black reaches rank 1 */
        if (IsRed(g, from) || was_king) {
            if (promote) set_piece(&g->red_k, to);
            else if (was_king) set_piece(&g->red_k, to);
            else set_piece(&g->red, to);
        } else {
            if (promote) set_piece(&g->black_k, to);
            else if (was_king) set_piece(&g->black_k, to);
            else set_piece(&g->black, to);
        }
        g->turn = (g->turn == 0) ? 1 : 0;
        g->move_number++;
        return true;
    }
    /* Capture (jump) must be exactly 2 diagonal steps and middle square occupied by opponent */
    if (abs(dr) == 2 && abs(dc) == 2) {
        int midr = (fr + tr) / 2;
        int midc = (fc + tc) / 2;
        int mid_idx = (7 - midr) * 8 + midc;
        /* mid must be opponent piece */
        if (player == 0 && !IsBlack(g, mid_idx)) {
            if (errmsg) snprintf(errmsg, errmsg_len, "No opponent piece to capture.");
            return false;
        }
        if (player == 1 && !IsRed(g, mid_idx)) {
            if (errmsg) snprintf(errmsg, errmsg_len, "No opponent piece to capture.");
            return false;
        }
        if (!apply_if_valid) return true;
        /* Remove captured */
        if (player == 0) {
            clear_piece(&g->black, mid_idx);
            clear_piece(&g->black_k, mid_idx);
        } else {
            clear_piece(&g->red, mid_idx);
            clear_piece(&g->red_k, mid_idx);
        }
        /* move piece from->to */
        bool was_king = from_is_king;
        if (IsRed(g, from)) { clear_piece(&g->red, from); clear_piece(&g->red_k, from); }
        else { clear_piece(&g->black, from); clear_piece(&g->black_k, from); }
        bool promote = false;
        if (player == 0 && tr == 7) promote = true;
        if (player == 1 && tr == 0) promote = true;
        if ((player==0 && (IsRed(g, from) || was_king)) || (player==0 && !was_king && IsRed(g, from))) {
            if (promote) set_piece(&g->red_k, to);
            else if (was_king) set_piece(&g->red_k, to);
            else set_piece(&g->red, to);
        } else {
            if (promote) set_piece(&g->black_k, to);
            else if (was_king) set_piece(&g->black_k, to);
            else set_piece(&g->black, to);
        }
        /* After capture, turn changes (we do not force multiple jumps) */
        g->turn = (g->turn == 0) ? 1 : 0;
        g->move_number++;
        return true;
    }
    if (errmsg) snprintf(errmsg, errmsg_len, "Illegal move distance.");
    return false;
}

/* HasAnyMoves: brute-force check all pieces for possible moves */
bool HasAnyMoves(const GameState *g, int player) {
    U64 pieces = (player == 0) ? (g->red | g->red_k) : (g->black | g->black_k);
    for (int idx = 0; idx < 64; ++idx) {
        if (!get_bit_u64(pieces, idx)) continue;
        /* try 4 diagonal directions */
        int fr, fc; rc_from_index(idx, &fr, &fc);
        int drs[4] = {1,1,-1,-1};
        int dcs[4] = {1,-1,1,-1};
        for (int d = 0; d < 4; ++d) {
            int tr = fr + drs[d];
            int tc = fc + dcs[d];
            if (tr < 0 || tr > 7 || tc < 0 || tc > 7) continue;
            int to = (7 - tr) * 8 + tc;
            char err[128];
            if (MakeMove((GameState*)g, idx, to, false, err, sizeof(err))) return true;
            /* check captures */
            int tr2 = fr + 2*drs[d];
            int tc2 = fc + 2*dcs[d];
            if (tr2 < 0 || tr2 > 7 || tc2 < 0 || tc2 > 7) continue;
            int to2 = (7 - tr2) * 8 + tc2;
            if (MakeMove((GameState*)g, idx, to2, false, err, sizeof(err))) return true;
        }
    }
    return false;
}

/* IsWin: set winner to 0/1 if someone has no pieces or no moves; return true if game ended */
bool IsWin(const GameState *g, int *winner) {
    int red_count = 0, black_count = 0;
    for (int i = 0; i < 64; ++i) {
        if (get_bit_u64(g->red, i) || get_bit_u64(g->red_k, i)) red_count++;
        if (get_bit_u64(g->black, i) || get_bit_u64(g->black_k, i)) black_count++;
    }
        /* check if any pieces remain */
    if (red_count == 0 && black_count == 0) {
        if (winner) *winner = -1;  // draw (shouldn’t happen)
        return true;
    }
    if (red_count == 0) {
        if (winner) *winner = 1; // black wins
        return true;
    }
    if (black_count == 0) {
        if (winner) *winner = 0; // red wins
        return true;
    }

    /* check move availability */
    bool red_can_move = HasAnyMoves(g, 0);
    bool black_can_move = HasAnyMoves(g, 1);

    if (!red_can_move && !black_can_move) {
        if (winner) *winner = -1; // no moves for both → draw
        return true;
    }
    if (!red_can_move) {
        if (winner) *winner = 1; // black wins
        return true;
    }
    if (!black_can_move) {
        if (winner) *winner = 0; // red wins
        return true;
    }

    return false;

}

/* Save/Load in simple text format */
bool SaveGame(const GameState *g, const char *filename) {
    FILE *f = fopen(filename, "w");
    if (!f) return false;
    fprintf(f, "%llu\n%llu\n%llu\n%llu\n%d\n%d\n",
            (unsigned long long)g->red,
            (unsigned long long)g->red_k,
            (unsigned long long)g->black,
            (unsigned long long)g->black_k,
            g->turn,
            g->move_number);
    fclose(f);
    return true;
}

bool LoadGame(GameState *g, const char *filename) {
    FILE *f = fopen(filename, "r");
    if (!f) return false;
    unsigned long long r, rk, b, bk;
    int t, m;
    if (fscanf(f, "%llu\n%llu\n%llu\n%llu\n%d\n%d\n", &r, &rk, &b, &bk, &t, &m) != 6) {
        fclose(f); return false;
    }
    g->red = (U64) r; g->red_k = (U64) rk; g->black = (U64) b; g->black_k = (U64) bk; g->turn = t; g->move_number = m;
    fclose(f);
    return true;
}

