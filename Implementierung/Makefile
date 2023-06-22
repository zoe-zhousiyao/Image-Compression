CC = gcc
CFLAGS = --std=c17 -Wall -Wextra -Wpedantic

.PHONY: all
all: rle8 debug_rle8

rle8: main.c
	$(CC) $(CFLAGS) -O3 -o $@ main.c

debug_rle8: main.c
	$(CC) $(CFLAGS) -O0 -g -o $@ main.c
	rm -r $@.dSYM || true # clang specific, prevent failing build when gcc is used.

.PHONY: clean
clean:
	$(RM) rle8
	$(RM) debug_rle8
