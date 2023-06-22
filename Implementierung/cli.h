/* Parse and validate the command line arguments.
 * (CLI = command line interface)
 */

#ifndef CLI_H
#define CLI_H

#include <stdbool.h>
#include <stdio.h>

/* Contains parsed cmd line args and possible error information.
 */
struct Settings {
	// Opened in "rb".
	// Keeping file opened may prevent error (implementation defined): validate
	// path, but when used again not valid anymore.
	FILE *fileIn;

	// Opened in "wb".
	// Keeping file opened may prevent error (implementation defined): validate
	// path, but when used again not valid anymore.
	FILE *fileOut;

	// -V; defaults to 0 (main implementation).
	int version;

	// -B; defaults to false, 1.
	bool benchmark;
	int repitions;

	// -h, --help
	bool help;

	// Output string, when set program should probably print and terminate:
	// msg != NULL && !help => error; msg != NULL && help => no error
	char *msg;
};

#endif /* CLI_H */
