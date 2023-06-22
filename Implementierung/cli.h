/* Parse and validate the command line arguments.
 * (CLI = command line interface)
 */

#ifndef CLI_H
#define CLI_H

#include "versions.h"

#include <stdbool.h>
#include <stdint.h>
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

	// Version to run.
	enum AvailableVersions version;

	// -B; defaults to: false, 1.
	bool benchmark;
	uint32_t repetions;

	// -h, --help
	bool help;

	// Output string and error indicator. We use use than just `--help` which
	// may return a message without failing.
	bool error;
	const char *msg;
};

// todo: decide if just return pointer (or make struct static?)
/* Load settings.
 */
struct Settings
parseArgs(int argc, char **argv);

#endif /* CLI_H */
