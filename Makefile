CC = gcc
# --std=c17 doesn't implement CLOCK_MONOTONIC
CFLAGS = --std=gnu17 -Wall -Wextra -Wpedantic

FILES = main cli bitmap otherAsserts versions \
	impl_naive \
	impl_runLengthBoundCheck \
	impl_reduceMemAccess \
	impl_reduceMemAccLocArr \
	impl_testSimdMemset \
	impl_combined_2_3 \
	impl_memSetCpy

SRC_DIR = Implementierung/
SOURCES = $(FILES:%=$(SRC_DIR)%.c)

OUT_DIR = out/

.PHONY: all
all: rle8 debug_rle8

rle8: $(SOURCES)
	$(CC) $(CFLAGS) -O3 -D NDEBUG -o $(OUT_DIR)$@ $(SOURCES)

debug_rle8: $(SOURCES)
	$(CC) $(CFLAGS) -O0 -g -o $(OUT_DIR)$@ $(SOURCES)

.PHONY: clean
clean:
	$(RM) $(OUT_DIR)rle8
	$(RM) $(OUT_DIR)debug_rle8
	# clang specific; prevent failing if it doesn't exist.
	rm -rd $(OUT_DIR)debug_rle8.dSYM || true
