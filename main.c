#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "bitops.h"
#include "checkers.h"

void RunPhase1Tests(void) {
    puts("=== Phase 1: Bit Ops Tests ===");
    unsigned int v = 0u;
    v = SetBit(v, 3);
    printf("Set bit 3: "); PrintBinary(v);
    printf("Count bits: %d (expect 1)\n", CountBits(v));
    v = ToggleBit(v, 3);
    printf("Toggle bit 3 -> "); PrintBinary(v);
    v = SetBit(v, 0); v = SetBit(v, 31);
    printf("Set 0 and 31 -> "); PrintBinary(v);
    printf("Hex: "); PrintHex(v);
    v = ShiftLeft(v, 2);
    printf("Shift left 2 -> "); PrintBinary(v);
    v = ShiftRight(v, 2);
    printf("Shift right 2 -> "); PrintBinary(v);
    puts("Phase 1 tests done.\n");
}

static char *read_token(char *buf, size_t buflen) {
    if (!fgets(buf, buflen, stdin)) return NULL;
   
    size_t L = strlen(buf);
    while (L > 0 && (buf[L-1] == '\n' || buf[L-1] == '\r')) { buf[L-1] = '\0'; L--; }
    return buf;
}

int parse_move_input(const char *s, int *from, int *to, char *cmd, char *arg) {
   
    *from = *to = -1;
    cmd[0] = arg[0] = '\0';
    if (!s || !*s) return 0;
   
    char tmp[128];
    strncpy(tmp, s, sizeof(tmp)-1); tmp[sizeof(tmp)-1]=0;
    char *tok = strtok(tmp, " \t");
    if (!tok) return 0;
  
    if (strcasecmp(tok, "save") == 0) {
        char *fn = strtok(NULL, " \t");
        if (!fn) return -1;
        strncpy(cmd, "save", 32); strncpy(arg, fn, 96); return 1;
    }
    if (strcasecmp(tok, "load") == 0) {
        char *fn = strtok(NULL, " \t");
        if (!fn) return -1;
        strncpy(cmd, "load", 32); strncpy(arg, fn, 96); return 1;
    }
    if (strcasecmp(tok, "show") == 0) { strncpy(cmd, "show", 32); return 1; }
    if (strcasecmp(tok, "exit") == 0) { strncpy(cmd, "exit", 32); return 1; }
   
    char *tok2 = strtok(NULL, " \t");
    if (!tok2) return -1;
   
    int a = -1, b = -1;
    bool a_is_num = true, b_is_num = true;
    for (size_t i = 0; i < strlen(tok); ++i) if (!isdigit((unsigned char)tok[i])) a_is_num = false;
    for (size_t i = 0; i < strlen(tok2); ++i) if (!isdigit((unsigned char)tok2[i])) b_is_num = false;
    if (a_is_num && b_is_num) {
        a = atoi(tok); b = atoi(tok2);
        *from = a; *to = b; return 2;
    }
   
    *from = IndexFromCoord(tok);
    *to = IndexFromCoord(tok2);
    if (*from < 0 || *to < 0) return -1;
    return 2;
}

int main(void) {
    puts("BitBoard Checkers - CS3503 Project 1 Implementation (C)");
    puts("Reference: project specification provided. See README for full instructions.\n");
    RunPhase1Tests();

    GameState g;
    InitStartingPosition(&g);

    puts("Starting checkers game.\nCommands:");
    puts(" - Move by coordinates: e.g., \"b6 c5\" or indices: \"56 47\" (index 0..63).");
    puts(" - save <filename>  -- save game to a file");
    puts(" - load <filename>  -- load game from a file");
    puts(" - show             -- display board");
    puts(" - exit             -- quit\n");

    char line[256];
    PrintBoard(&g);
    while (1) {
        printf("%s to move. Enter your move: ", (g.turn==0) ? "Red" : "Black");
        if (!fgets(line, sizeof(line), stdin)) break;
       
        size_t L = strlen(line);
        while (L>0 && (line[L-1]=='\n' || line[L-1]=='\r')) { line[L-1]=0; L--; }
        if (L==0) continue;
        int from=-1,to=-1;
        char cmd[64], arg[128];
        int parsed = parse_move_input(line, &from, &to, cmd, arg);
        if (parsed == 1) {
            if (strcmp(cmd, "save")==0) {
                if (SaveGame(&g, arg)) printf("Saved to %s\n", arg);
                else printf("Failed to save.\n");
                continue;
            } else if (strcmp(cmd, "load")==0) {
                if (LoadGame(&g, arg)) { printf("Loaded %s\n", arg); PrintBoard(&g); continue; }
                else { printf("Failed to load %s\n", arg); continue; }
            } else if (strcmp(cmd, "show")==0) { PrintBoard(&g); continue; }
            else if (strcmp(cmd, "exit")==0) break;
            else continue;
        } else if (parsed == 2) {
            char errmsg[128];
            if (MakeMove(&g, from, to, true, errmsg, sizeof(errmsg))) {
                PrintBoard(&g);
                int winner;
                if (IsWin(&g, &winner)) {
                    printf("Game over. Winner: %s\n", (winner==0) ? "Red" : "Black");
                    break;
                }
            } else {
                printf("Illegal move: %s\n", errmsg);
            }
            continue;
        } else {
            puts("Failed to parse input. Use: \"b6 c5\" or \"56 47\" or commands like save/load/show/exit.");
            continue;
        }
    }

    puts("Exiting. Good luck!");
    return 0;
}

