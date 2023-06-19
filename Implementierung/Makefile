CC = gcc
CFLAGS = --std=c17 -Wall -Wextra -Wpedantic -O3

.PHONY: all
all: rle8
rle8: main.c
	$(CC) $(CFLAGS) -o rle8 main.c
	

.PHONY: clean
clean:
	rm debug_rle8 rle8
