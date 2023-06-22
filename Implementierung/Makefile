CC = gcc
CFLAGS = --std=c17 -Wall -Wextra -Wpedantic

SOURCES = main.c cli.c bitmap.c

.PHONY: all
all: rle8 debug_rle8

rle8: main.c cli.c
	$(CC) $(CFLAGS) -O3 -D NDEBUG -o $@ $(SOURCES)

debug_rle8: main.c cli.c
	$(CC) $(CFLAGS) -O0 -g -o $@ $(SOURCES)
	rm -r $@.dSYM || true # clang specific, prevent failing build when gcc is used.

.PHONY: clean
clean:
	$(RM) rle8
	$(RM) debug_rle8
