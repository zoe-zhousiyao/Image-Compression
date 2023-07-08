/* This file declares all of our implementations. Every implementation gets it's
 * own file, don't forget to pass that file to c compiler (add to make).
 * Might be neat to prefix all file names with impl_ so they are at the same
 * position in the file explorer (at least alphabetically).
 *
 * REMINDER:
 * all bmp_rld versions take same args:
 * rle_data : run length encoded data as read from file
 * len      : length of rle_data
 * width    : image width in pixel
 * height   : image height in pixel
 * img      : pointer to uncompressed img (2d array of color indices)
 *            img size is height * stride (with stride >= width)
 */

#ifndef IMPLEMENTATIONS_H
#define IMPLEMENTATIONS_H

#include <stddef.h>
#include <stdint.h>

/* todo: the final implementation should maybe have the name from the exercise
 * sheet?
 * Could also be something like:
 * void bmp_rle(...) { int ignored = mostOptimized(...); }
 * technically correct makes it findable with ctrl+f with name from exercise
 * sheet
 */

int
naive(const uint8_t *rle_data, size_t len, size_t width, size_t height,
	  uint8_t *img);

int
runLengthBoundCheck(const uint8_t *rle_data, size_t len, size_t width,
					size_t height, uint8_t *img);

int
reducedMemAccess(const uint8_t *rle_data, size_t len, size_t width,
				 size_t height, uint8_t *img);

int
reducedMemAccLocArr(const uint8_t *rle_data, size_t len, size_t width,
					size_t height, uint8_t *img);

int
testSimdMemset(const uint8_t *rle_data, size_t len, size_t width, size_t height,
			   uint8_t *img);
int
combined_2_3(const uint8_t *rle_data, size_t len, size_t width, size_t height,
			 uint8_t *img);
int
memSetCpy(const uint8_t *rle_data, size_t len, size_t width, size_t height,
		  uint8_t *img);

#endif /* IMPLEMENTATIONS_H */
