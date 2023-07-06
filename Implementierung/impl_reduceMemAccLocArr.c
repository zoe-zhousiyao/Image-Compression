#include "implementations.h"

#include <assert.h>
#include <stdio.h>

/* Load rle_data values into array stored on stack to compare local array
 * performance vs variable performance (would enable loading in 16 B chunks).
 * Tested loading absolute mode values into array in a seperate loop too, that
 * makes it worse.
 * No other changes to reduceMemAccess.
 */
int
reducedMemAccLocArr(const uint8_t *rle_data, size_t len, size_t width,
					size_t height, uint8_t *img)
{
	assert(rle_data != NULL);
	assert(len > 0);
	assert(width > 0);
	assert(height > 0);
	assert(img != NULL);

	// https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-bitmapinfoheader#calculating-surface-stride
	// 8 bits per pixel (position in color table)
	// stride = row length; values after width are ignored and used for padding.
	size_t stride = ((((width * 8) + 31) & ~31) >> 3);

	size_t xPos = 0;
	size_t yPos = 0;
	uint8_t loadedRle[2];

	for (size_t dataPos = 0; dataPos < len; dataPos++)
	{
		// Invariant checking helps with debugging (0 cost when NDEBUG).
		assert(dataPos % 2 == 0);

		if (dataPos + 1 >= len)
		{
			fprintf(stderr, "rle8 contains bad data (read outside of data "
							"array). Stopping execution.\n");
			return 1;
		}

		loadedRle[0] = rle_data[dataPos++];
		loadedRle[1] = rle_data[dataPos];

		// run length
		if (loadedRle[0] != 0)
		{
			for (uint8_t i = 0; i < loadedRle[0]; i++)
			{
				if (yPos >= height)
				{
					fprintf(
						stderr,
						"rle8 contains bad data (write outside of "
						"uncompressed image height). Stopping execution.\n");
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
				img[yPos * stride + xPos] = loadedRle[1];
				xPos++;
			}
			continue;
		}

		// encoded mode (3 different markers) (loadedRle[1] contains the marker)

		// Marker 0: end of line
		if (loadedRle[1] == 0)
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
		if (loadedRle[1] == 1)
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
		if (loadedRle[1] == 2)
		{
			if (dataPos + 2 >= len)
			{
				fprintf(stderr,
						"rle8 contains bad data (can't read all bytes of "
						"cmd `00 02 _ _`). Stopping execution.\n");
				return 1;
			}

			dataPos++;
			uint16_t newX = xPos + rle_data[dataPos];
			dataPos++;
			uint16_t newY = yPos + rle_data[dataPos];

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
		if (dataPos + loadedRle[1] >= len)
		{
			fprintf(stderr, "rle8 contains bad data (absolute mode reads "
							"outside of image). Stopping execution.\n");
			return 1;
		}
		// Increment dataPos after all values are copied.
		for (uint8_t i = 0; i < loadedRle[1]; i++)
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
		dataPos += loadedRle[1];

		// absolute mode is padded to achieve 2 Byte alignment. for loop will
		// increment again, so this check is inverted (we need to align with odd
		// number so the loop increment aligns with even number)
		if (dataPos % 2 == 0)
		{
			dataPos++;
			// Now points to the padding value.
		}
	}

	// Fill the rest of the buffer with 0.
	for (; yPos < height; yPos++)
	{
		for (; xPos < stride; xPos++)
		{
			img[yPos * stride + xPos] = 0;
		}
	}

	return 0;
}
