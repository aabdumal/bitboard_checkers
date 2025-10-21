#include "bitops.h"

unsigned int CreateMask(int position) {
    if (position < 0 || position >= 32) return 0u;
    return (1u << position);
}

unsigned int SetBit(unsigned int value, int position) {
    unsigned int mask = CreateMask(position);
    return value | mask;
}

unsigned int ClearBit(unsigned int value, int position) {
    unsigned int mask = CreateMask(position);
    return value & ~mask;
}

unsigned int ToggleBit(unsigned int value, int position) {
    unsigned int mask = CreateMask(position);
    return value ^ mask;
}

int GetBit(unsigned int value, int position) {
    if (position < 0 || position >= 32) return 0;
    return ( (value & CreateMask(position)) != 0 ) ? 1 : 0;
}

int CountBits(unsigned int value) {
    int count = 0;
    while (value) {
        value &= (value - 1u);
        count++;
    }
    return count;
}

unsigned int ShiftLeft(unsigned int value, int positions) {
    if (positions <= 0) return value;
    if (positions >= 32) return 0u;
    return (value << positions);
}

unsigned int ShiftRight(unsigned int value, int positions) {
    if (positions <= 0) return value;
    if (positions >= 32) return 0u;
    return (value >> positions);
}

void PrintBinary(unsigned int value) {
    for (int i = 31; i >= 0; --i) {
        putchar( (value & (1u << i)) ? '1' : '0' );
        if (i % 4 == 0 && i != 0) putchar(' ');
    }
    putchar('\n');
}

void PrintHex(unsigned int value) {
    printf("0x%08X\n", value);
}

