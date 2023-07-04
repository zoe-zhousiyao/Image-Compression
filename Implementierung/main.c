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
cleanBeforeExitError(struct Settings settings)
{
	// Out file, only delete if we "own" it -> if we have the file handle, not
	// just the name.
	if (settings.fileOut != NULL && settings.fileOutName != NULL)
	{
		fclose(settings.fileOut);
		remove(settings.fileOutName);
	}

	// todo: free memory (malloc'd); ? search all for malloc, pass possible
	// pointers here? make them global?
	free(settings.fileOutName);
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
		fprintf(stderr, "Error in benchmark.\n");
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
			  bool reseed, unsigned int seed)
{
	double time[__E_VERSION_length];

	// https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-bitmapinfoheader#calculating-surface-stride
	size_t stride = ((((width * 8) + 31) & ~31) >> 3);
	uint64_t resultLen;
	uint8_t *rleData =
		genRleData(&resultLen, width, height, UINT8_MAX, reseed, seed);
	// aligned_alloc fails when allocating less than the alignment size (at
	// least on macOS).
	uint32_t alignedAllocSize = stride * height < 16 ? 16 : stride * height;
	uint8_t *result = aligned_alloc(16, alignedAllocSize);
	if (rleData == NULL || result == NULL ||
		posix_memalign((void **)&result, 16, alignedAllocSize))
	{
		fprintf(
			stderr,
			"Couldn't aligned_alloc or posix_memalign for generated tests.\n");
		free(rleData);
		free(result);
		return 1;
	}
	assert(((size_t)result & 0xF) == 0);
	printf("Width: %" PRIu32 "\tHeight %" PRIu32 "\n", width, height);
	if (timeAllVersions(true, repetitions, time, rleData, resultLen, width,
						height, result))
	{
		free(rleData);
		free(result);
		return 1;
	}
	free(rleData);
	free(result);
	return 0;
}

/* Non zero return value when error occurs.
 */
int
generatedTests(void)
{
	printf("Running generated tests.\n");

	generatedTest(6000, 512, 512, true, 1);
	printf("\n");
	generatedTest(4000, 1000, 1000, true, 1);
	printf("\n");
	generatedTest(2000, 1920, 1080, true, 1);
	printf("\n");
	generatedTest(500, 4000, 4000, true, 1);
	printf("\n");

	return 0;
}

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

	if (settings.test)
	{
		if (generatedTests())
		{
			cleanBeforeExitError(settings);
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
		cleanBeforeExitError(settings);
		return 1;
	}
	// Assert image data is 16 Byte aligned.
	assert(((size_t)image.data & 0xF) == 0);

	// https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-bitmapinfoheader#calculating-surface-stride
	size_t stride =
		((((image.infoHeader.widthPx * image.infoHeader.bitsPerPixel) + 31) &
		  ~31) >>
		 3);
	size_t uncompressedSize = abs(image.infoHeader.heightPx) * stride;

	// 3. Run
	// aligned_alloc fails when allocating less than the alignment size (at
	// least on macOS).
	uint32_t alignedAllocSize = uncompressedSize < 16 ? 16 : uncompressedSize;
	uint8_t *uncomprImg = aligned_alloc(16, alignedAllocSize);
	// Assert result array is 16 Byte aligned.
	assert(((size_t)uncomprImg & 0xF) == 0);
	if (uncomprImg == NULL ||
		posix_memalign((void **)&uncomprImg, 16, alignedAllocSize))
	{
		fprintf(stderr, "Couldn't aligned_alloc or posix_memalign for "
						"uncompressed image.\n");
		cleanBeforeExitError(settings);
		return 1;
	}

	// __E_VERSION_length is special: is out of bounds of array, and means we
	// test all algorithms (starting at index 1, since 0 maps to one of the
	// other implementations).
	/* todo: ensure that repetitions are not optimized away
	 */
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

	// todo: make sure memory is freed
	// Let the OS cloes our remaining files?
	// Files: C17: 7.21.3.5
	return 0;
}
