#include "bitmap.h"
#include "cli.h"
#include "otherAsserts.h"

// Some may be imported from other headers, but making what's used explicit
// doesn't hurt.
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

// todo: change to return value from bmp_rld
bool decodingError = false;

/* all bmp_rld versions take same args:
 * rle_data : run length encoded data as read from file
 * len      : length of rle_data
 * width    : image width in pixel
 * height   : image height in pixel
 * img      : pointer to uncompressed img (2d array of color indices)
 *            img size is height * stride (with stride >= width)
 */

// todo: move implementations into their own file?
// todo: do timer at beginning and end? or timer in calling function?
// todo?: 3/4 of the implementation is catching bad data, is this right?
// todo: delete out file if (a. it previously didn't exist (fileOut != NULL) &&
// an error occurred during program execution) -> might require to first run the
// program and create file after succesfull walkthrough; or don't use abort()
// TODO!: CHANGE FUNCTION SIGNATURE TO RETURN 0 IF SUCCESSFUL, != 0 OTHERWISE
/* Main implementation
 */
void
bmp_rld(const uint8_t *rle_data, size_t len, size_t width, size_t height,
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
				decodingError = true;
				return;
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
					decodingError = true;
					return;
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
						decodingError = true;
						return;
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
				decodingError = true;
				return;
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
			return;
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
				decodingError = true;
				return;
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
				abort();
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
			decodingError = true;
			return;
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
				decodingError = true;
				return;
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
}

/* To prevent doing work and failing execution on a smaller problem, we acquire
 * all needed ressources as early as we learn about them (-> mostly during flag
 * parsing). If the execution fails, we have to undo all observable changes.
 * Ex.: we create the outfile in the beginning, but if we don't get a correct
 * decoded image, the output file persists, empty or in another bad state.
 * Args might get extended as needed.
 */
void
cleanBeforeExitError(struct Settings settings)
{
	// Out file, only delete if we "own" it -> if we have the file handle, not
	// just the name.
	if (settings.fileOut != NULL && settings.fileOutName != NULL)
	{
		fclose(settings.fileOut);
		remove(settings.fileOutName);
	}
}

// todo?: permissive flag where bad values (ex. reserved != 0) give a warning
// but don't halt execution?
// todo?: flag that allows crashing (of any kind) when bad bmp files are given,
// but disables all checks while decoding rle8
// todo: generate rle8 bitmaps as test data; also helps to test implementations
// of common prorgrams how they handle questionable / not strictly defined rle8
// data.
int
main(int argc, char **argv)
{
	runTests(); // Helper; if (NDEBUG): function has emtpy body.

	// 1. Settings
	struct Settings settings = parseArgs(argc, argv);

	if (settings.exit)
	{
		cleanBeforeExitError(settings);
		return settings.exitCode;
	}

	// 2. Header / get data
	struct Image image = {0};
	if (loadImage(settings.fileIn, &image))
	{
		cleanBeforeExitError(settings);
		return 1;
	}

	// Get rle data for testing.
	// fwrite(image.data, 1, image.fileHeader.size, stdout);
	// return 0;

	// https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-bitmapinfoheader#calculating-surface-stride
	size_t stride =
		((((image.infoHeader.widthPx * image.infoHeader.bitsPerPixel) + 31) &
		  ~31) >>
		 3);
	size_t uncompressedSize = abs(image.infoHeader.heightPx) * stride;

	// 3. Run
	uint8_t *uncomprImg = malloc(uncompressedSize);
	if (uncomprImg == NULL)
	{
		fprintf(stderr, "Couldn't malloc buffer for uncompressed image.\n");
		cleanBeforeExitError(settings);
		return 1;
	}

	bmp_rld(image.data, image.fileHeader.size, image.infoHeader.widthPx,
			image.infoHeader.heightPx, uncomprImg);
	if (decodingError)
	{
		cleanBeforeExitError(settings);
		return 1;
	}

	// Get result data for testing.
	// fwrite(uncomprImg, 1, uncompressedSize, stdout);
	// return 0;

	// for (size_t i = 0; i < image.fileHeader.size && i < 20; i++)
	// {
	// 	printf("%x ", uncomprImg[i]);
	// }
	// printf("\n");

	// 4. Write file
	if (settings.fileOut != NULL)
	{
		free(image.data);
		image.data = uncomprImg;
		if (writeImage(settings.fileOut, &image, stride))
		{
			cleanBeforeExitError(settings);
			return 1;
		}
	}
	return 0;
}
