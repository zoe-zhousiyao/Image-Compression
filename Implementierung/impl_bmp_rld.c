#include "implementations.h"

#include <assert.h>
#include <stdio.h>

/* Version without stride checking since stride is equal to width in most common
 * formats.
 */
int
noStrideCheck(const uint8_t *rle_data, size_t len, size_t width, size_t height,
			  uint8_t *img)
{
	size_t xPos = 0;
	size_t yPos = 0;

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

		uint8_t repetitions = rle_data[dataPos++];
		uint8_t color = rle_data[dataPos];

		// run length
		// 16 performed best in our tests.
		if (repetitions > 16)
		{
			size_t newX = xPos + repetitions;
			size_t newY = yPos + (newX / width);
			if (newX % width != 0)
			{
				// Wrap newX
				newX = newX % width;
			}
			else
			{
				// Undo 1 wrap that didn't happen.
				newY = newY - 1;
			}

			// If newY == height && newX == 0, writing will be within bounds.
			if (newY >= height && newX > 0)
			{
				fprintf(stderr,
						"rle8 contains bad data (write outside of "
						"uncompressed image height). Stopping execution.\n");
				return 1;
			}

			size_t finalPos = newY * width + newX;
			for (size_t i = yPos * width + xPos; i < finalPos; i++)
			{
				img[i] = color;
			}
			yPos = newY;
			xPos = newX;
			continue;
		}
		if (repetitions != 0)
		{
			size_t cur = yPos * width + xPos;
			for (uint8_t i = 0; i < repetitions; i++)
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
				img[cur++] = color;
				xPos++;
			}
			continue;
		}

		// encoded mode (3 different markers) (color contains the marker)

		// Marker 0: end of line
		if (color == 0)
		{
			if (yPos >= height)
			{
				fprintf(stderr, "rle8 contains bad data (write outside of "
								"image height). Stopping execution.\n");
				return 1;
			}

			// Fill, to prevent reading from memory that hasn't been written to.
			for (; xPos < width; xPos++)
			{
				img[yPos * width + xPos] = 0;
			}
			xPos = 0;
			yPos++;

			continue;
		}

		// Marker 1: end of file
		if (color == 1)
		{
			break;
		}

		// Marker 2: move write position as specified by next 2 bytes:
		// "00 02 <horizontal offset from beginning of line> <vertical offset
		// from xPos>"
		if (color == 2)
		{
			if (dataPos + 2 >= len)
			{
				fprintf(stderr,
						"rle8 contains bad data (can't read all bytes of "
						"cmd `00 02 _ _`). Stopping execution.\n");
				return 1;
			}

			dataPos++;
			size_t newX = xPos + rle_data[dataPos];
			dataPos++;
			size_t newY = yPos + rle_data[dataPos];

			// Comparing against stride doesn't make sense here.
			if (newX >= width || newY >= height)
			{
				fprintf(stderr,
						"rle8 contains bad data (`00 02 _ _` wants to jump "
						"outside of image dimensions). Stopping execution.\n");
				return 1;
			}

			// Prevent reading from memory that hasn't been written to.
			size_t cur = yPos * width + xPos;
			for (; yPos < newY; yPos++)
			{
				for (; xPos < width; xPos++)
				{
					img[cur++] = 0;
				}
				xPos = 0;
			}
			// In final row (y): only write until newX
			for (; xPos < newX; xPos++)
			{
				img[cur++] = 0;
			}
			continue;
		}

		// Marker 3-255: absolute mode (copy next n values)
		if (dataPos + color >= len)
		{
			fprintf(stderr, "rle8 contains bad data (absolute mode reads "
							"outside of image). Stopping execution.\n");
			return 1;
		}
		// Increment dataPos after all values are copied.
		size_t cur = yPos * width + xPos;
		for (uint8_t i = 0; i < color; i++)
		{
			if (xPos >= width)
			{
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
			img[cur++] = rle_data[dataPos + i + 1];
			xPos++;
		}
		dataPos += color;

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
	size_t tmp = yPos * width + xPos;
	while (yPos++ < height)
	{
		while (xPos++ < width)
		{
			img[tmp++] = 0;
		}
	}

	return 0;
}

/* Breakeven performance wise of precalculate bounds check before looping
 * over repetitions is at ~16.
 *
 * One more change: where possible, pulled out index calculation to local var
 * that gets incremented instead of recalculated. Only in some places, wasn't a
 * positive change everywhere.
 *
 * Changed for loops from this style (; x < y; x++) to while(x++ < y) in some
 * places. Wasn't good change everywhere, mostly got possible from pulling out
 * index calculation to local var.
 */
int
bmp_rld(const uint8_t *rle_data, size_t len, size_t width, size_t height,
		uint8_t *img)
{
	assert(rle_data != NULL);
	assert(width > 0);
	assert(height > 0);
	assert(img != NULL);

	// https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-bitmapinfoheader#calculating-surface-stride
	// 8 bits per pixel (position in color table)
	// stride = row length; values after width are ignored and used for padding.
	size_t stride = ((((width * 8) + 31) & ~31) >> 3);
	if (stride == width)
	{
		return noStrideCheck(rle_data, len, width, height, img);
	}

	size_t xPos = 0;
	size_t yPos = 0;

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

		uint8_t repetitions = rle_data[dataPos++];
		uint8_t color = rle_data[dataPos];

		// run length
		// 16 performed best in our tests.
		if (repetitions > 16)
		{
			size_t newX = xPos + repetitions;
			size_t newY = yPos + (newX / width);
			if (newX % width != 0)
			{
				// Wrap newX
				newX = newX % width;
			}
			else
			{
				// Undo 1 wrap that didn't happen.
				newY = newY - 1;
			}

			// If newY == height && newX == 0, writing will be within bounds.
			if (newY >= height && newX > 0)
			{
				fprintf(stderr,
						"rle8 contains bad data (write outside of "
						"uncompressed image height). Stopping execution.\n");
				return 1;
			}

			size_t finalPos = newY * stride + newX;
			for (size_t i = yPos * stride + xPos; i < finalPos; i++)
			{
				img[i] = color;
			}
			yPos = newY;
			xPos = newX;
			continue;
		}
		if (repetitions != 0)
		{
			for (uint8_t i = 0; i < repetitions; i++)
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
				img[yPos * stride + xPos] = color;
				xPos++;
			}
			continue;
		}

		// encoded mode (3 different markers) (color contains the marker)

		// Marker 0: end of line
		if (color == 0)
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
		if (color == 1)
		{
			break;
		}

		// Marker 2: move write position as specified by next 2 bytes:
		// "00 02 <horizontal offset from beginning of line> <vertical offset
		// from xPos>"
		if (color == 2)
		{
			if (dataPos + 2 >= len)
			{
				fprintf(stderr,
						"rle8 contains bad data (can't read all bytes of "
						"cmd `00 02 _ _`). Stopping execution.\n");
				return 1;
			}

			dataPos++;
			size_t newX = xPos + rle_data[dataPos];
			dataPos++;
			size_t newY = yPos + rle_data[dataPos];

			// Comparing against stride doesn't make sense here.
			if (newX >= width || newY >= height)
			{
				fprintf(stderr,
						"rle8 contains bad data (`00 02 _ _` wants to jump "
						"outside of image dimensions). Stopping execution.\n");
				return 1;
			}

			// Prevent reading from memory that hasn't been written to.
			size_t cur = yPos * stride + xPos;
			for (; yPos < newY; yPos++)
			{
				for (; xPos < stride; xPos++)
				{
					img[cur++] = 0;
				}
				xPos = 0;
			}
			// In final row (y): only write until newX
			for (; xPos < newX; xPos++)
			{
				img[cur++] = 0;
			}
			continue;
		}

		// Marker 3-255: absolute mode (copy next n values)
		if (dataPos + color >= len)
		{
			fprintf(stderr, "rle8 contains bad data (absolute mode reads "
							"outside of image). Stopping execution.\n");
			return 1;
		}
		// Increment dataPos after all values are copied.
		size_t cur = yPos * stride + xPos;
		for (uint8_t i = 0; i < color; i++)
		{
			if (xPos >= width)
			{
				for (; xPos < stride; xPos++)
				{
					img[cur++] = 0;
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
			img[cur++] = rle_data[dataPos + i + 1];
			xPos++;
		}
		dataPos += color;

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
	size_t tmp = yPos * stride + xPos;
	while (yPos++ < height)
	{
		while (xPos++ < stride)
		{
			img[tmp++] = 0;
		}
	}

	return 0;
}
