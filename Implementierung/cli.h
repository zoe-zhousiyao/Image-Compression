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

	// Opened in "wbx".
	// Keeping file opened may prevent error (implementation defined): validate
	// path, but when used again not valid anymore.
	FILE *fileOut;
	// Store the path to delete the file, if there is an error during execution.
	// Is allocated on heap.
	char *fileOutName;

	// Version to run.
	enum AvailableVersions version;

	// -B; defaults to: false, 1.
	bool benchmark;
	uint64_t repetitions;

	// -h, --help
	bool help;

	// Run tests (algorithms for correctness, not unittests).
	bool test;

	// The are about evenly distributed in the generated data, between 1 and
	// this value inclusive.
	uint8_t testMaxRleLen;

	// Output is handled locally. This indicates to caller if (and how) program
	// should exit.
	bool exit;
	int exitCode;
};

/* Load settings.
 */
struct Settings
parseArgs(int argc, char **argv);

#endif /* CLI_H */
