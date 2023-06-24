/* Header is kept minimal: 1 function to run sanity checks and test, no
 * includes.
 * On program execution, all tests will be run before the actual program gets
 * executed (unless NDEBUG is defined).
 */

#ifndef OTHER_ASSERTS_H
#define OTHER_ASSERTS_H

void
runTests(void);

#endif /* OTHER_ASSERTS_H */
