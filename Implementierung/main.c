// May be imported already from other headers, but making what's used explicit
// doesn't hurt.
#include "bitmap.h"
#include "cli.h"
#include "otherAsserts.h"
#include "versions.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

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

	// todo: this might be confusing; how much work would be a switch statement?
	// Check after benchmarking + repeat executions + at least 1 different
	// version is implemented.
	int (*bmp_rle)(const uint8_t *, size_t, size_t, size_t, uint8_t *) =
		getVersions()[(size_t)settings.version].bmp_rle;

	if ((*bmp_rle)(image.data, image.fileHeader.size, image.infoHeader.widthPx,
				   image.infoHeader.heightPx, uncomprImg))
	{
		cleanBeforeExitError(settings);
		return 1;
	}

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
