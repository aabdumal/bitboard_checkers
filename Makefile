# Makefile for Bitboard Checkers

CC = gcc
CFLAGS = -Wall -Wextra -std=c11

# Object files
OBJS = bitops.o checkers.o main.o

# Target executable
TARGET = checkers

# Default build rule
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(TARGET)

# Compile .c files into .o files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Clean up build files
clean:
	rm -f $(OBJS) $(TARGET)
