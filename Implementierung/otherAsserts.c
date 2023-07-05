/* This file is a collection of all unittests or sanity checks.
 *
 * Since all tests are run before the actual program gets executed, all tests
 * here should be as small as possible. Testing algorithm implementations for
 * correctness should be done somewhere else and controlled through cli flag(s)
 * -> prevents slowing down debugging, allows testing while NDEBUG and O3 are
 * enabled.
 *
 * The file layout is as follows (might get long, so adhere strictly):
 * - if NDEBUG: void runTests(void): empty
 * - sanityChecks (probably 1 function for all):
 * 		tiny checks; assert implementation defined / platform dependent stuff
 * 		works as expected
 * 		fail with failing assert
 * - unittests:
 * 		all functions have to work in isolation and without command line
 * 		arguments
 * 		fail with failing assert
 * - void runTests(void):
 * 		1 function that executes all sanityChecks and unittests
 */

#include "otherAsserts.h"

#ifdef NDEBUG
void
runTests(void)
{}
#else

#include "bitmap.h"
#include "versions.h"

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* Collection of sanity checks that don't make sense to move into other methods.
 */
void
assertSanity(void)
{
	assert(sizeof(unsigned long long) == sizeof(uint64_t));
	assert((int64_t)__E_VERSION_length > 0);
}

/* Although we tried to make the program not be dependent on the order of fields
 * in RGBQuad, we might've missed something some place. Check that RGBQuad field
 * order is the same as described in microsoft documentation (blue, green, red,
 * reserved)
 * https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-rgbquad
 */
void
fieldOrderRGBQuad(void)
{
	union u {
		struct RGBQuad color;
		uint8_t arr[4];
	};
	union u helper;

	uint8_t blue = 0;
	uint8_t green = 1;
	uint8_t red = 2;
	uint8_t reserved = 4;

	helper.color.blue = blue;
	helper.color.green = green;
	helper.color.red = red;
	helper.color.reserved = reserved;

	assert(helper.arr[0] == blue);
	assert(helper.arr[1] == green);
	assert(helper.arr[2] == red);
	assert(helper.arr[3] == reserved);
}

/* Make sure all versions have a function mapped to them, and none of them are
 * mapped to the same function, except main implementation. First one (0 -> Main
 * Impl.) is special, since it maps to a specific implementation.
 */
void
versionFunctionPointers(void)
{
	const struct VersionManager *versions = getVersions();
	assert(versions[0].bmp_rle != NULL);
	for (uint64_t i = 1; i < (uint64_t)__E_VERSION_length; i++)
	{
		assert(versions[i].bmp_rle != NULL);
		for (uint64_t j = i + 1; j < (uint64_t)__E_VERSION_length; j++)
		{
			assert(versions[i].bmp_rle != versions[j].bmp_rle);
		}
	}

	// Last one doesn't get checked above, so none are checked twice.
	assert(versions[__E_VERSION_length - 1].bmp_rle != NULL);
}

/* Make sure that all versions have a unique version number.
 */
void
versionNumberUnique(void)
{
	const struct VersionManager *versions = getVersions();

	for (uint64_t i = 0; i < (uint64_t)__E_VERSION_length; i++)
	{
		for (uint64_t j = i + 1; j < (uint64_t)__E_VERSION_length; j++)
		{
			// Assert fails when there is a duplicate version number (check
			// versions array).
			assert(versions[i].version != versions[j].version);
		}
	}
}

/* Make sure that main is mapped to another version.
 */
void
versionMainMapped(void)
{
	enum AvailableVersions v = getMainVersion();
	assert(v != E_VERSION_0);		// Can't be mapped to it self.
	assert(v < __E_VERSION_length); // Mapped into version enum?
}

/* Make sure that multiple calls with a seed to generate rle data actually
 * generate the same data.
 */
void
bitmapGenRleData(void)
{
	uint32_t width = 20;
	uint32_t height = 20;
	int seed = 5;

	uint64_t ignored = 0;

	uint8_t *t1 = genRleData(&ignored, width, height, UINT8_MAX, 0, true, seed);
	uint8_t *t2 = genRleData(&ignored, width, height, UINT8_MAX, 0, true, seed);
	uint8_t *t3 = genRleData(&ignored, width, height, UINT8_MAX, 0, true, seed);
	if (t1 == NULL || t2 == NULL || t3 == NULL)
	{
		free(t1);
		free(t2);
		free(t3);
		assert(false);
	}

	size_t i = 0;
	while (true)
	{
		assert(t1[i] == t2[i] && t1[i] == t3[i]);
		assert(t1[i + 1] == t2[i + 1] && t1[i + 1] == t3[i + 1]);

		// Exit only after escape sequence has been checked too.
		if (t1[i] == 0 && t1[i + 1] == 1)
		{
			break;
		}
		i += 2;
	}
}

void
runTests(void)
{
	assertSanity();
	fieldOrderRGBQuad();
	versionFunctionPointers();
	versionNumberUnique();
	versionMainMapped();
	bitmapGenRleData();
}

#endif
