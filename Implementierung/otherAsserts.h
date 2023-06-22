/* This header contains a few sanity checks (assertions) that don't fit anyhwere
 * else. It contains one method (void assertSanity(void)) that behaves becomes
 * an empty function when NDEBUG is defined.
 */

// No include guard + assertions not disabled.
#if !defined(OTHER_ASSERTS_H) && !defined(NDEBUG)
#define OTHER_ASSERTS_H

#include <assert.h>
#include <stdint.h>

// todo: test if function gets defined correctly.
/* Collection of sanity checks that don't make sense to move into other methods.
 */
void
assertSanity(void)
{
	assert(sizeof(unsigned long long) == sizeof(uint64_t));
}

// No include guard + assertions disabled.
#else if !defined(OTHER_ASSERTS_H) && defined(NDEBUG)
#define OTHER_ASSERTS_H

// todo: test if function gets defined correctly.
void
runAssertions(void)
{}

#endif /* OTHER_ASSERTS_H */
