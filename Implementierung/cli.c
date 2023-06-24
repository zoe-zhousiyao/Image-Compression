#include "cli.h"
#include "versions.h"

#include <assert.h>
#include <getopt.h>
#include <stdint.h>
#include <stdlib.h>

void
fprintUsage(FILE *f, const char *progName)
{
	assert(f == stdout || f == stderr);
	assert(progName != NULL);
	// clang-format off
	// Format string, takes the program name. Max chars per line: 80.
	const char *msg =
"Convert rle8 bmp into uncompressed bmp\n\n"
"Usage: %s [OPTIONS] <path>\n\n"
"Argument:\n"
"  <path>  File to decode (rle8 bitmap)\n\n"
"Options:\n"
"  -h, --help                   Print this message.\n"
"  -V, --version <?uint64_t>    Choose algorithm, default 0; see available: `-l`.\n"
"  -B, --benchmark <?uint64_t>  Measure execution time of algorithm, argument\n"
"                               describes number of repetitions, default 1.\n"
"  -o, --output <path>          Create uncompressed bmp file at `path`. Fails if\n"
"                               file already exists.\n"
"  -t, --test                   Test algorithms for correctness.\n"
"  -l, --list                   List available implementations.\n\n"
"Other:\n"
"  <type>  describes a required argument of `type`\n"
"  <?type> describes an optional argument of `type`\n"
"  Argument can / needs to be applied to both short and long flag.\n"
;
	// clang-format on
	fprintf(f, msg, progName);
}

struct Settings
parseArgs(int argc, char **argv)
{
	assert(argc >= 1);
	assert(argv[0] != NULL);

	// Set default values.
	struct Settings settings = {0};
	settings.repetitions = 1;

	char *progName = argv[0];

	// getopt style from here: https://stackoverflow.com/a/7489237/12446997
	// or here: man getopt_long -> EXAMPLES
	static struct option longOpts[] = {
		// Required: --help & -h, -V, -B, -o
		{"help", no_argument, NULL, 'h'},
		{"version", required_argument, NULL, 'V'},
		{"benchmark", optional_argument, NULL, 'B'},
		{"output", required_argument, NULL, 'o'},

		// Additional: --test & -t, --list & -l
		// We use this to test our algorithms for correctness.
		{"test", no_argument, NULL, 't'},
		// List all available versions (and descriptions), see versions.h
		{"list", no_argument, NULL, 'l'},
		// todo: if time allows: estimate remaining time (when benchmarking)
		// average time per run * remaining runs (write after first few runs)

		// 0 terminate array.
		{NULL, 0, NULL, 0}};

	int opt = 0;
	// todo: check for list/l in getopt_long and switch statement
	while ((opt = getopt_long(argc, argv, "hV:B:o:tl", longOpts, NULL)) != -1)
	{
		// todo: meint aufgabenbeschreibung <Zahl> = int oder uint?
		switch (opt)
		{
		case 'h': {
			// todo: test
			fprintUsage(stdout, progName);
			settings.exit = true;
			settings.exitCode = EXIT_SUCCESS;
			return settings;
		}
		case 'V': {
			// todo: test
			uint64_t v = strtoull(optarg, NULL, 10);
			if (v >= __E_VERSION_length)
			{
				assert(0 <= (uint64_t)__E_VERSION_length - 1);
				fprintf(stderr, "Bad value. Use 0 <= <num> <= %llu.",
						(uint64_t)__E_VERSION_length - 1);
				settings.exit = true;
				settings.exitCode = EXIT_FAILURE;
				return settings;
			}
			settings.version = (enum AvailableVersions)v;
		}
		break;
		case 'B': {
			// todo: test
			settings.benchmark = true;
			if (optarg != NULL)
			{
				settings.repetitions = strtoull(optarg, NULL, 10);
			}
			// todo: check benchmarks where warning should be
			if (settings.repetitions > 100)
			{
				printf("Warning: high number of repititions might take a long "
					   "time to execute.\n");
			}
		}
		break;
		case 'o': {
			// todo: test
			// todo: fail if exists or just overwrite? currently: fail if exists
			settings.fileOut = fopen(optarg, "wbx");
			if (!settings.fileOut)
			{
				assert(optarg != NULL);
				fprintf(stderr, "Could not create file %s\n", optarg);
				settings.exit = true;
				settings.exitCode = EXIT_FAILURE;
				return settings;
			}
		}
		break;
		case 't': {
			// todo: test
			settings.test = true;
		}
		break;
		case 'l': {
			// todo: test
			const struct VersionDescription *versions = getVersions();
			for (uint64_t i = 0; i < __E_VERSION_length; i++)
			{
				printf("%s\t%s\n", versions[i].name, versions[i].description);
			}
			settings.exit = true;
			settings.exitCode = EXIT_SUCCESS;
			return settings;
		}
		default: {
			// todo: test
			fprintUsage(stderr, progName);
			settings.exit = true;
			settings.exitCode = EXIT_FAILURE;
			return settings;
		}
		}
	}
	opt = optind;

	// todo: test positional argument
	if (opt >= argc)
	{
		fprintf(stderr, "Couldn't find input file (final argument <path>).\n");
		settings.exit = true;
		settings.exitCode = EXIT_FAILURE;
		return settings;
	}

	settings.fileIn = fopen(argv[opt], "rb");
	if (!settings.fileIn)
	{
		fprintf(stderr, "Couldn't open input file %s\n", argv[opt]);
		settings.exit = true;
		settings.exitCode = EXIT_FAILURE;
		return settings;
	}
	opt++;

	if (opt >= argc)
	{
		// todo: should this go to stderr?
		printf("Ignoring surplus arguments:\n");
		while (opt < argc)
		{
			printf("%s", argv[opt]);
			opt++;
			if (opt < argc)
			{
				printf(" ");
			}
		}
	}

	return settings;
}
