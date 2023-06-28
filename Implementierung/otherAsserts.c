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

void
runTests(void)
{
	assertSanity();
	fieldOrderRGBQuad();
}

#endif
