#include "implementations.h"

#include <assert.h>
#include <stdio.h>

/* Single bound check for any write operation, instead of one per pixel.
 * -> if (target within range) => for (from; from < target; from++)
 * Additionally: in the undefined place between width and stride, we will
 * not necessarily write 0, but whatever allows us to reduce if-statements,
 * since we precalculate the final index.
 */
int
runLengthBoundCheck(const uint8_t *rle_data, size_t len, size_t width,
					size_t height, uint8_t *img)
{
	// (Many comments deleted for code readability, changes are summed up in
	// method description)
	assert(rle_data != NULL);
	assert(len > 0);
	assert(width > 0);
	assert(height > 0);
	assert(img != NULL);

	// https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-bitmapinfoheader#calculating-surface-stride
	size_t stride = ((((width * 8) + 31) & ~31) >> 3);

	size_t xPos = 0;
	size_t yPos = 0;

	for (size_t dataPos = 0; dataPos < len; dataPos++)
	{
		assert(dataPos % 2 == 0);

		if (dataPos + 1 >= len)
		{
			fprintf(stderr, "rle8 contains bad data (read outside of data "
							"array). Stopping execution.\n");
			return 1;
		}

		// run length
		if (rle_data[dataPos] != 0)
		{
			uint8_t repetitions = rle_data[dataPos];
			dataPos++;

			/* If newX doesn't point to the end of a line (behind the last
			 * element: newX % width == 0) we do automatic wrapping.
			 * Otherwise it may be followed by a eol where we already wrapped,
			 * so we would falsely insert an * empty line instead of just
			 * terminating the current one.
			 * If we haven't wrapped one line, increase newY by one less.
			 */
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
				img[i] = rle_data[dataPos];
			}
			yPos = newY;
			xPos = newX;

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
			for (size_t i = yPos * stride + xPos; i < height * stride; i++)
			{
				img[i] = 0;
			}
			return 0;
		}

		// Marker 2: move write position as specified by next 2 bytes:
		// "00 02 <horizontal offset from beginning of line> <vertical offset
		// from xPos>"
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
			size_t target = newY * stride + newX;
			for (size_t i = yPos * stride + xPos; i < target; i++)
			{
				img[i] = 0;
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
