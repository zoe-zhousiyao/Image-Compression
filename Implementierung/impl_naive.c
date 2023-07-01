#include "implementations.h"

#include <stdio.h>
#include <assert.h>

// todo: move implementations into their own file?
// todo: do timer at beginning and end? or timer in calling function?
// todo: -a flag to run n repetitions on all implementations on the given file
// (or -V a for all, or -V E_Versions_length?)
// todo?: 3/4 of the implementation
// is catching bad data, is this right?
// TODO!: CHANGE FUNCTION SIGNATURE TO RETURN 0 IF SUCCESSFUL, != 0 OTHERWISE
/* Main implementation
 */
int
naive(const uint8_t *rle_data, size_t len, size_t width, size_t height,
		uint8_t *img)
{
	// todo?: change to if and return normally?
	// This function should only get called by us and we shouldn't call it with
	// bad args.
	assert(rle_data != NULL);
	assert(len > 0);
	assert(width > 0);
	assert(height > 0);
	assert(img != NULL);

	// Naive implementation.
	// Undefined values get set to 0, since 0 is guaranteed to exist in the
	// color table (it has to contain at least 1 color).
	// example: encoded mode reads `end of line` but line actually continues

	// https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-bitmapinfoheader#calculating-surface-stride
	// 8 bits per pixel (position in color table)
	// stride = row length; values after width are ignored and used for padding.
	size_t stride = ((((width * 8) + 31) & ~31) >> 3);

	// Point so that (x,y) is not yet written to.
	// Before writing, both x and y have to be checked if they are within img.
	// Check with `yPos >= dimension` since it's possible to move yPos by more
	// than 1 so using `==` doesn't catch all possible bad inputs. xPos gets
	// wrapped in most cases, but if needs to be checked, remember checking
	// against `stride` and not `width`.
	size_t xPos = 0;
	size_t yPos = 0;

	for (size_t dataPos = 0; dataPos < len; dataPos++)
	{
		// Invariant checking helps with debugging (0 cost when NDEBUG).
		assert(dataPos % 2 == 0);

		// We will have to read at least one more byte (one case has to read 3
		// more bytes, gets another check).
		if (dataPos + 1 >= len)
		{
			// We have to check this, since we can't trust input, and
			// reading outside might crash our program.
			if (dataPos >= len)
			{
				fprintf(stderr, "rle8 contains bad data (read outside of data "
								"array). Stopping execution.\n");
				return 1;
			}
		}

		// run length
		if (rle_data[dataPos] != 0)
		{
			uint8_t repetitions = rle_data[dataPos];
			dataPos++;

			for (uint8_t i = 0; i < repetitions; i++)
			{
				if (yPos >= height)
				{
					fprintf(stderr,
							"rle8 contains bad data (write outside of "
							"uncompressed image height). Stopping execution.");
					return 1;
				}

				// Lines have to wrap automatically, without explicit EOL.
				if (xPos >= width)
				{
					// Write value to arr to prevent UB when reading.
					for (; xPos < stride; xPos++)
					{
						// Value is undefined.
						img[yPos * stride + xPos] = 0;
					}

					// Increment height and wrap (and test out of bounds).
					xPos = 0;
					yPos++;
					// Again, 0 trust into input files.
					if (yPos >= height)
					{
						fprintf(stderr, "rle8 contains bad data (write outside "
										"of uncompressed image dimensions). "
										"Stopping execution.\n");
						return 1;
					}
				}

				// Write color index to img.
				img[yPos * stride + xPos] = rle_data[dataPos];
				xPos++;
			}
			continue;
		}

		// encoded mode (3 different markers)
		dataPos++;

		// Marker 0: end of line
		if (rle_data[dataPos] == 0)
		{
			if (yPos >= height)
			{
				fprintf(stderr, "rle8 contains bad data (write outside of "
								"image height). Stopping execution.\n");
				return 1;
			}

			// Fill, to prevent reading from memory that hasn't been written to.
			for (; xPos < stride; xPos++)
			{
				img[yPos * stride + xPos] = 0;
			}
			xPos = 0;
			yPos++;

			continue;
		}

		// Marker 1: end of file
		if (rle_data[dataPos] == 1)
		{
			// Fill img with 0 (value undefined) to prevent reading from memory
			// that hasn't been written to.
			for (; yPos < height; yPos++)
			{
				for (; xPos < stride; xPos++)
				{
					img[yPos * stride + xPos] = 0;
				}
			}
			return 0;
		}

		// Marker 2: move write position as specified by next 2 bytes:
		// "00 02 <horizontal offset from beginning of line> <vertical offset
		// from xPos>"
		// todo: how to handle wrapping? When to throw an error? Don't wrap x,
		// throw when either out of bounds
		if (rle_data[dataPos] == 2)
		{
			if (dataPos + 2 >= len)
			{
				fprintf(stderr,
						"rle8 contains bad data (can't read all bytes of "
						"cmd `00 02 _ _`). Stopping execution.\n");
				return 1;
			}

			dataPos++;
			uint8_t newX = rle_data[dataPos];
			dataPos++;
			uint8_t newY = rle_data[dataPos] + yPos;

			// Comparing against stride doesn't make sense here.
			if (newX >= width || newY >= height)
			{
				fprintf(stderr,
						"rle8 contains bad data (`00 02 _ _` wants to jump "
						"outside of image dimensions). Stopping execution.\n");
				return 1;
			}

			// Prevent reading from memory that hasn't been written to.
			for (; yPos < newY; yPos++)
			{
				for (; xPos < stride; xPos++)
				{
					img[yPos * stride + xPos] = 0;
				}
				xPos = 0;
			}
			// In final row (y): only write until newX
			for (; xPos < newX; xPos++)
			{
				img[yPos * stride + xPos] = 0;
			}
			continue;
		}

		// Marker 3-255: absolute mode (copy next n values)
		if (dataPos + rle_data[dataPos] >= len)
		{
			fprintf(stderr, "rle8 contains bad data (absolute mode reads "
							"outside of image). Stopping execution.\n");
			return 1;
		}
		// Increment dataPos after all values are copied.
		for (uint8_t i = 0; i < rle_data[dataPos]; i++)
		{
			if (xPos >= width)
			{
				for (; xPos < stride; xPos++)
				{
					img[yPos * stride + xPos] = 0;
				}
				xPos = 0;
				yPos++;
			}
			if (yPos >= height)
			{
				fprintf(stderr, "rle8 contains bad data (absolute mode writes "
								"beyond image). Stopping execution.\n");
				return 1;
			}
			// dataPos + i is 1 before the value we need, example (__ padding):
			// `00 03 01 02 03 __` -> i = 0 means `01` but dataPos + i points to
			// `00 >03< 01 02 03 __`
			img[yPos * stride + xPos] = rle_data[dataPos + i + 1];
			xPos++;
		}
		dataPos += rle_data[dataPos];

		// absolute mode is padded to achieve 2 Byte alignment. for loop will
		// increment again, so this check is inverted (we need to align with odd
		// number so the loop increment aligns with even number)
		if (dataPos % 2 == 0)
		{
			dataPos++;
			// Now points to the padding value.
		}
	}
	// todo: if rle8 stops mid image, we should fill the rest of the output img
	// so we don't get undefined behaviour when the buffer is read (if it gets
	// read, it gets read fully).

	return 0;
}
