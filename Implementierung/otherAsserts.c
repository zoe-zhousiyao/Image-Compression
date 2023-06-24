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

#include "versions.h"

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

// todo: test if function gets defined correctly.
/* Collection of sanity checks that don't make sense to move into other methods.
 */
void
assertSanity(void)
{
	assert(sizeof(unsigned long long) == sizeof(uint64_t));
	assert((int64_t)__E_VERSION_length > 0);
}

void
runTests(void)
{
	assertSanity();
}

#endif
