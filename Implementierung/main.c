#include "bitmap.h"
#include "cli.h"
#include "otherAsserts.h"

// todo: permissive flag where bad values (ex. reserved != 0) give a warning but
// don't halt execution?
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
	struct Image image = {0};
	if (loadImage(settings.fileIn, &image))
	{
		return 1;
	}

	// 3. Run

	// 4. Write file
	return 0;
}
