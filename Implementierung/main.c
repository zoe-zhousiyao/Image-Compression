#include "cli.h"
#include "otherAsserts.h"

int
main(int argc, char **argv)
{
	runTests(); // Helper; if (NDEBUG): function has emtpy body.

	// 1. Settings
	struct Settings settings = parseArgs(argc, argv);

	if (settings.exit)
	{
		return settings.exitCode;
	}

	// 2. Header / get data
	// 3. Run
	return 0;
}
