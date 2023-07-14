// May be imported already from other headers, but making what's used explicit
// doesn't hurt.
#include "bitmap.h"
#include "cli.h"
#include "otherAsserts.h"
#include "versions.h"

#include <assert.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

/* To prevent doing work and failing execution on a smaller problem, we acquire
 * all needed ressources as early as we learn about them (-> mostly during flag
 * parsing). If the execution fails, we have to undo all observable changes.
 * Ex.: we create the outfile in the beginning, but if we don't get a correct
 * decoded image, the output file persists, empty or in another bad state.
 * Args might get extended as needed.
 */
void
cleanBeforeExitError(struct Settings *settings, struct Image *image)
{
	// Out file, only delete if we "own" it -> if we have the file handle, not
	// just the name.
	if (settings)
	{
		if (settings->fileOut != NULL && settings->fileOutName != NULL)
		{
			fclose(settings->fileOut);
			remove(settings->fileOutName);
		}
		free(settings->fileOutName);
		settings->fileOutName = NULL;
	}

	if (image)
	{
		free(image->colorTable);
		image->colorTable = NULL;
		free(image->data);
		image->data = NULL;
	}
}

/* Time execution of version n times. Writes totalDuration into time ptr.
 * If print == true: Prints arithmetic mean (1/repetitions * totalDuration).
 *  -> timeManyVersions dispatches to timeOneVersion but uses it's own print.
 *  -> if benchmark == false we also don't want to print (we still measure the
 *     time though).
 *  Returns 0 if execution was succesfull.
 */
int
timeOneVersion(bool print, uint64_t version, uint64_t repetitions, double *time,
			   const uint8_t *rle_data, size_t len, size_t width, size_t height,
			   uint8_t *img)
{
	assert(version < __E_VERSION_length && repetitions > 0);
	assert(time != NULL && rle_data != NULL && img != NULL);
	assert(width > 0 && height > 0);

	int (*bmp_rle)(const uint8_t *, size_t, size_t, size_t, uint8_t *) =
		getVersions()[(size_t)version].bmp_rle;
	int error = 0;

	struct timespec start;
	struct timespec end;

	error = clock_gettime(CLOCK_MONOTONIC, &start);
	for (uint64_t rep = 0; rep < repetitions && !error; rep++)
	{
		error |= (*bmp_rle)(rle_data, len, width, height, img);
	}
	error |= clock_gettime(CLOCK_MONOTONIC, &end);

	if (error)
	{
		return 1;
	}

	// Time in seconds.
	*time = (end.tv_sec - start.tv_sec) + 1e-9 * (end.tv_nsec - start.tv_nsec);

	double avg = *time / (double)repetitions;
	if (print)
	{
		if (*time < 2.0)
		{
			printf(
				"WARNING: Total execution time below 2s (%lf), result may be "
				"inaccurate.\n",
				*time);
		}
		printf("Arithmetic mean: %lf\tseconds\n", avg);
	}

	return 0;
}

/* Time execution of all versions n times. Write results into time-array.
 * Time array needs to have space for all versions, also main:
 *   main gets filled out for convenience, but the value from the version that
 *   main maps to is copied; doesn't measure the main version twice.
 * Version 0 is not timed, since 0 points to another implementation that would
 * get timed twice.
 * Prints arithmetic mean (1/n * SUM(times)) for each version.
 * Returns non-zero on error.
 */
int
timeAllVersions(bool print, uint64_t repetitions, double *time,
				const uint8_t *rle_data, size_t len, size_t width,
				size_t height, uint8_t *img)
{
	assert(repetitions > 0);
	assert(time != NULL && rle_data != NULL && img != NULL);
	assert(width > 0 && height > 0);

	/*
REGARDING SIMD AND WHY WE DON'T USE IT:
-V 5 implements the tested action with simd
We got here while testing the simplest case to "optimize" with simd, just fill
an array of memory with the same value.

---

While testing filling memory after for loop (rle_data doesn't contain the data
to fill the image, but the rle_bmp function fills the memory to prevent reading
uninitialized memory).

Called rle_data functions 2k times like this:
rle_data( {(uint8_t)argc, 0}, 2, 4000, 4000, {{img ptr}} )

Problem: rather different results.

Iterating versions backwards:
-V 0:	0.000003	seconds.
-V 1:	0.000003	seconds.
-V 2:	0.000003	seconds.
-V 3:	0.000001	seconds.
-V 4:	0.000003	seconds.
-V 5:	0.000554	seconds.

Iterating versions forwards:
-V 0:	0.000006	seconds.	*2
-V 1:	0.000006	seconds.	*2
-V 2:	0.000004	seconds.	*4/3
-V 3:	0.000002	seconds.	*2
-V 4:	0.000004	seconds.	*4/3
-V 5:	0.000533	seconds.	==

When same test run with runOneVersion() for each (~ -> similar to):
-V 1:	0.000005	seconds. (~ forwards)
-V 2:	0.000005	seconds. (~ forwards)
-V 3:	0.000002	seconds. (~ forwards)
-V 4:	0.000006	seconds. (significantly slower than forwards)
-V 5:	0.000570	seconds. (==)
using memset: 0.000535
(I had a version with memset as sanity check but didn't keep it. When it's
referenced, it existed and was tested.)

These differences are consistent, multiplications are rather accurate (I
compared the total times too instead of the averages to have more precise
doubles.)

To reduce some optimizations introduced by the compiler that we can't
reproduce in single case executions, we will use forward iteration. It still
introduces minor differences, but they are minor and they behave to eachother
similar as when versions are timed with runOneVersion().

This test was done to test the easiest thing that could be implemented with simd
(manual memset 16 at once) which was significantly worse than anything else,
even memset. Since the behaviour is the same on the `Rechnerhalle`, I don't
expect the change to come from memset being able to use simd with more than 16B
and it doesn't explain the huge time increase compared to
`for() { for() { single byte transfer } }`.

In one test I temporarily changed the output array to volatile and printed a
checksum after so I don't expect the compiler could just remove the function in
the versions that are ~100 times faster than simd and memset. It was just a lot
faster in another way:

Godbolt tells us(-O3 -std=gnu17):
Just the part where we fill the array:
 - for(){for(){}} uses memset
 - memset version uses memset
 - simd doesn't use memset
	-> we believe our simd doesn't beat memset
	-> we can just use memset instead
	-> we don't want to use memset since for for uses it better
The full functions:
 - for for uses memset 7 times (ctrl+f)
 - simd uses memset 7 times (ctrl+f)
 -> memset was probably used at the same positions (the functions are only
	different at the very end) and we don't understand the actual asm (400+ loc)
	to find out the strong optimization that gets used for the for for version.

Since we don't have any calculations to do, just branching and reading/writing
memory, there seems no obvious way to improve the optimizations introduced by
the compiler vs simd. That is in the best case for the simd implementation. (No
checks, just loop in 16B steps, although: unaligned.) Also memset is just as
fast or a bit faster, but still pales to the most simple version.

Since the test was based on an edge case (>99% of the image needs to get filled
with undefined data) there is no way to run this test without editing the code
and recompile. For convenience it's enough to uncomment a single line (see
beginning of main()).
	 */
	// Backwards:
	// for (uint64_t v = (uint64_t)__E_VERSION_length - 1; v > 0; v--)
	for (uint64_t v = 1; v < (uint64_t)__E_VERSION_length; v++)
	{
		int error = timeOneVersion(false, v, repetitions, time + v, rle_data,
								   len, width, height, img);
		if (error)
		{
			// If something goes wrong, the message is already printed.
			return error;
		}
	}

	uint64_t mainMapped = getMainVersion();
	time[0] = time[mainMapped];
	if (print)
	{
		for (uint64_t v = 0; v < (uint64_t)__E_VERSION_length; v++)
		{
			if (time[v] < 2)
			{
				printf("WARNING: Total execution time of `-V %" PRIu64
					   "` below 2s "
					   "(%lf), result may be inaccurate.\n",
					   v, time[v]);
			}
		}

		// Print times.
		printf("Main implementation is same as -V %" PRIu64
			   ", result has been copied "
			   "from there.\n",
			   mainMapped);
		printf("Arithmetic mean for each version, %" PRIu64 " repetitions.\n",
			   repetitions);
		for (uint64_t v = 0; v < (uint64_t)__E_VERSION_length; v++)
		{
			double avg = time[v] / (double)repetitions;
			printf("-V %" PRIu64 ":\t%lf\tseconds.\n", v, avg);
		}
	}

	return 0;
}

/* Repetitions need to be adjusted based on image size.
 * Returns non-zero on error.
 */
int
generatedTest(uint64_t repetitions, uint32_t width, uint32_t height,
			  uint8_t maxRleLen, bool reseed, unsigned int seed)
{
	double time[__E_VERSION_length];

	// https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-bitmapinfoheader#calculating-surface-stride
	size_t stride = ((((width * 8) + 31) & ~31) >> 3);
	uint64_t resultLen;
	uint8_t *rleData = genRleData(&resultLen, width, height, UINT8_MAX,
								  maxRleLen, reseed, seed);
	uint8_t *result = malloc(stride * height);
	if (rleData == NULL || result == NULL)
	{
		fprintf(stderr, "Couldn't malloc for generated tests.\n");
		free(rleData);
		rleData = NULL;
		free(result);
		result = NULL;
		return 1;
	}
	assert(((size_t)result & 0xF) == 0);
	printf("Width: %" PRIu32 "\tHeight %" PRIu32 "\n", width, height);
	if (timeAllVersions(true, repetitions, time, rleData, resultLen, width,
						height, result))
	{
		free(rleData);
		rleData = NULL;
		free(result);
		result = NULL;
		return 1;
	}
	free(rleData);
	rleData = NULL;
	free(result);
	result = NULL;
	return 0;
}

/* Non zero return value when error occurs.
 */
int
generatedTests(uint8_t maxRleLen)
{
	printf("Running generated tests.\n");

	generatedTest(4000, 512, 512, maxRleLen, true, 1);
	printf("\n");
	generatedTest(3000, 1000, 1000, maxRleLen, true, 1);
	printf("\n");
	generatedTest(2000, 1920, 1080, maxRleLen, true, 1);
	printf("\n");
	generatedTest(500, 4000, 4000, maxRleLen, true, 1);
	printf("\n");

	return 0;
}

/* Test simplest simd case.
 */
void
weDontUseSimd(int argc)
{
	double times[__E_VERSION_length];
	uint8_t rle_data[2] = {(uint8_t)argc, 0};
	uint8_t *img = malloc(4000 * 4000);
	if (img == NULL)
	{
		return;
	}
	timeAllVersions(true, 2000, times, rle_data, 2, 4000, 4000, img);
	for (size_t i = 0; i < __E_VERSION_length; i++)
	{
		printf("time total: %lf\n", times[i]);
	}
	free(img);
	img = NULL;
}

int
main(int argc, char **argv)
{
	runTests(); // Helper; if (NDEBUG): function has emtpy body.

	// See long comment in the beginning of timeAllVersions():
	// weDontUseSimd(argc); return 0;

	// 1. Settings
	struct Settings settings = parseArgs(argc, argv);

	if (settings.exit)
	{
		cleanBeforeExitError(&settings, NULL);
		return settings.exitCode;
	}

	if (settings.test)
	{
		if (generatedTests(settings.testMaxRleLen))
		{
			cleanBeforeExitError(&settings, NULL);
			return 1;
		}
		if (settings.fileIn == NULL)
		{
			return 0;
		}
		printf("Finished generated tests.\n\n");
	}

	// 2. Header / get data
	struct Image image = {0};
	if (loadImage(settings.fileIn, &image))
	{
		cleanBeforeExitError(&settings, &image);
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
		fprintf(stderr, "Couldn't malloc uncompressed image.\n");
		cleanBeforeExitError(&settings, &image);
		return 1;
	}

	// __E_VERSION_length is special: is out of bounds of array, and means we
	// test all algorithms (starting at index 1, since 0 maps to one of the
	// other implementations).
	// versionsUsed defaults to 1 for times-array size with single version.
	size_t versionsUsed = 1;
	if (settings.version == __E_VERSION_length)
	{
		versionsUsed = (size_t)__E_VERSION_length;
	}

	double times[versionsUsed];
	for (size_t i = 0; i < versionsUsed; i++)
	{
		// Make it stand out if values are used that haven't been initialized as
		// expected.
		times[i] = -1;
	}

	// Maybe questionable: we always measure time, if benchmark is off we just
	// don't print it.
	int error = 0;
	if (versionsUsed == 1)
	{
		error = timeOneVersion(settings.benchmark, (uint64_t)settings.version,
							   settings.repetitions, times, image.data,
							   image.infoHeader.imageSizeBytes,
							   image.infoHeader.widthPx,
							   image.infoHeader.heightPx, uncomprImg);
	}
	else
	{
		error = timeAllVersions(settings.benchmark, settings.repetitions, times,
								image.data, image.infoHeader.imageSizeBytes,
								image.infoHeader.widthPx,
								image.infoHeader.heightPx, uncomprImg);
	}

	if (error)
	{
		free(image.data);
		image.data = uncomprImg;
		cleanBeforeExitError(&settings, &image);
		return 1;
	}

	// 4. Write file
	if (settings.fileOut != NULL)
	{
		free(image.data);
		image.data = uncomprImg;
		if (writeImage(settings.fileOut, &image, stride))
		{
			cleanBeforeExitError(&settings, &image);
			return 1;
		}
	}

	// Let the OS close our remaining files on regular program execution.
	// Files: C17: 7.21.3.5
	// Valgrind does complain though (up to 2 blocks, they go away when we use
	// fclose).

	free(uncomprImg);
	// Only free image.data if it wasn't free'd before (if file gets written,
	// uncomprImg and image.data are the same, so we have to check here).
	if (image.data != uncomprImg)
	{
		free(image.data);
	}
	free(settings.fileOutName);
	free(image.colorTable);
	return 0;
}
