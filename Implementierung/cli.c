#include "cli.h"
#include "versions.h"

#include <assert.h>
#include <getopt.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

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
"  -V, --version <uint64_t>     Choose algorithm; see available: `-l`.\n"
"  -a, --all                    Run on all algorithms. Overwrites -V flag.\n"
"  -B, --benchmark <?uint64_t>  Measure execution time of algorithm, argument\n"
"                               describes number of repetitions.\n"
"  -o, --output <path>          Create uncompressed bmp file at `path`. Fails if\n"
"                               file already exists. If the program doesn't\n"
"                               terminate succesfully, the file doesn't persist.\n"
"  -t, --test                   Test algorithms with generated data (no encoded/\n"
"                               absolute mode, only run length encoded). Evenly\n"
"                               distributed between 1 and 255 (inclusive).\n"
"      --testRleLen <uint8_t>   Generated data has runs of length [1, n].\n"
"                               Sets -t flag.\n"
"  -l, --list                   List available implementations.\n\n"
"Notes:\n"
"  <type>  describes a required argument of <type>\n"
"  <?type> describes an optional argument of <type>. If it can't be parsed to\n"
"          <type>, the default value will be used.\n"
"  Argument can / needs to be applied to both short and long flag.\n"
"  When an argument is not matched to an option, begin parsing positional args.\n\n"
"While some data is verified while reading (headers), not all of it is checked\n"
"for correctness. Program checks what it needs to generate an uncompressed bmp\n"
"file.\n"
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

	int index = 1;
	// Required: --help & -h, -V, -B, -o
	// Ours: long versions for all required, --test -t, --list -l
	for (; index < argc; index++)
	{
		if (strcmp(argv[index], "--help") == 0 ||
			strcmp(argv[index], "-h") == 0)
		{
			// no argument
			fprintUsage(stdout, progName);
			settings.exit = true;
			settings.exitCode = EXIT_SUCCESS;
			return settings;
		}
		else if (strcmp(argv[index], "--all") == 0 ||
				 strcmp(argv[index], "-a") == 0)
		{
			settings.version = __E_VERSION_length;
		}
		else if (strcmp(argv[index], "--version") == 0 ||
				 strcmp(argv[index], "-V") == 0)
		{
			// required argument
			index++;
			if (index >= argc)
			{
				fprintf(stderr, "Missing required argument: -V <uint64_t>\n");
				settings.exit = true;
				settings.exitCode = EXIT_FAILURE;
				return settings;
			}

			// Skip if `-a/--all` is already set.
			if (settings.version == __E_VERSION_length)
			{
				printf(
					"INFO\tSkipping evaluation of -V: executing all versions "
					"(`-a`).\n");
				continue;
			}

			char *endptr = NULL;
			uint64_t v = strtoull(argv[index], &endptr, 10);
			if (v == 0 && argv[index] == endptr)
			{
				fprintf(stderr, "Could not parse -V <uint64_t>: `%s`\n",
						argv[index]);
				settings.exit = true;
				settings.exitCode = EXIT_FAILURE;
				return settings;
			}

			if (v >= (uint64_t)__E_VERSION_length)
			{
				fprintf(stderr,
						"Version -V %" PRIu64
						" doesn't exist. Use 0 <= <num> <= %" PRIu64 ".\n",
						v, (uint64_t)__E_VERSION_length - 1);
				settings.exit = true;
				settings.exitCode = EXIT_FAILURE;
				return settings;
			}
			settings.version = (enum AvailableVersions)v;
		}
		else if (strcmp(argv[index], "--benchmark") == 0 ||
				 strcmp(argv[index], "-B") == 0)
		{
			/* optional argument
			 * If next argument can be read as a number by strotoull, it will be
			 * used for -B. If the following argument can be read as a number
			 * but isn't supposed to, user has to specify default value: -B 1
			 */
			settings.benchmark = true;

			if (index + 1 >= argc)
			{
				continue;
			}

			// Assume -B has an argument.
			index++;
			char *endptr = NULL;
			settings.repetitions = strtoull(argv[index], &endptr, 10);
			if (settings.repetitions == 0 && argv[index] == endptr)
			{
				// -B doesn't have an argument.
				index--;
				settings.repetitions = 1;
				continue;
			}

			if (settings.repetitions == 0)
			{
				printf("0 repetitions, stopping execution.\n");
				settings.exit = true;
				settings.exitCode = EXIT_SUCCESS;
				return settings;
			}
		}
		else if (strcmp(argv[index], "--output") == 0 ||
				 strcmp(argv[index], "-o") == 0)
		{
			// required argument
			index++;
			if (index >= argc)
			{
				fprintf(stderr, "Missing required argument: -o <path>\n");
				settings.exit = true;
				settings.exitCode = EXIT_FAILURE;
				return settings;
			}

			// strlen doesn't count the '\0' at the end.
			size_t nameLength = strlen(argv[index]) + 1;
			settings.fileOutName = malloc(nameLength);
			if (settings.fileOutName == NULL)
			{
				fprintf(stderr, "Could not malloc string for output file.\n");
				settings.exit = true;
				settings.exitCode = EXIT_FAILURE;
				return settings;
			}
			strcpy(settings.fileOutName, argv[index]);
			settings.fileOut = fopen(argv[index], "wbx");
			if (!settings.fileOut)
			{
				fprintf(stderr, "Could not create file `%s`\n", argv[index]);
				settings.exit = true;
				settings.exitCode = EXIT_FAILURE;
				return settings;
			}
		}
		else if (strcmp(argv[index], "--test") == 0 ||
				 strcmp(argv[index], "-t") == 0)
		{
			// no argument
			settings.test = true;
		}
		else if (strcmp(argv[index], "--testRleLen") == 0)
		{
			// no argument
			index++;
			if (index >= argc)
			{
				fprintf(stderr,
						"Missing required argument: --genRleData <uint8_t>\n");
				settings.exit = true;
				settings.exitCode = EXIT_FAILURE;
				return settings;
			}

			char *endptr = NULL;
			uint64_t v = strtoull(argv[index], &endptr, 10);
			if (v == 0 && argv[index] == endptr)
			{
				fprintf(stderr,
						"Could not parse --genRleData <uint8_t>: `%s`\n",
						argv[index]);
				settings.exit = true;
				settings.exitCode = EXIT_FAILURE;
				return settings;
			}
			if (v > UINT8_MAX)
			{
				fprintf(stderr, "--genRleData is of bounds, max is 255.\n");
				settings.exit = true;
				settings.exitCode = EXIT_FAILURE;
				return settings;
			}
			if (v == 0)
			{
				fprintf(stderr, "--genRleData needs to be greater than 0.\n");
				settings.exit = true;
				settings.exitCode = EXIT_FAILURE;
				return settings;
			}

			settings.test = true;
			settings.testMaxRleLen = v;
		}
		else if (strcmp(argv[index], "--list") == 0 ||
				 strcmp(argv[index], "-l") == 0)
		{
			// no argument
			const struct VersionManager *versions = getVersions();

			// Compared to following loop: this one loads the map from `-V 0` to
			// `-V _` automatically from array.
			printf("-V %" PRIu32 "\t%s\t%s%" PRIu32 ".\n",
				   (unsigned)versions[0].version, versions[0].name,
				   versions[0].description, (unsigned)getMainVersion());

			// The rest of the array can get iterated as expected.
			for (uint64_t i = 1; i < __E_VERSION_length; i++)
			{
				printf("-V %" PRIu32 "\t%s\t%s\n",
					   (unsigned)versions[i].version, versions[i].name,
					   versions[i].description);
			}
			settings.exit = true;
			settings.exitCode = EXIT_SUCCESS;
			return settings;
		}
		else
		{
			// Unknown option: assume positional argument begins and exit loop.
			break;
		}
	}

	if (index >= argc)
	{
		// We want to be able to run just with generated data.
		if (settings.test == true)
		{
			// Only if -o is not set, then we would need input.
			if (settings.fileOut == NULL && settings.fileOutName == NULL)
			{
				return settings;
			}
			fprintf(stderr,
					"-o requires an actual file, using -t is not enough.\n");
		}
		fprintf(stderr, "Missing positional argument. See `%s -h`\n", progName);
		settings.exit = true;
		settings.exitCode = EXIT_FAILURE;
		return settings;
	}

	settings.fileIn = fopen(argv[index], "rb");
	if (!settings.fileIn)
	{
		fprintf(stderr, "Couldn't open input file `%s`\n", argv[index]);
		settings.exit = true;
		settings.exitCode = EXIT_FAILURE;
		return settings;
	}

	index++;
	if (index < argc)
	{
		printf("Ignoring surplus positional arguments:\n");
		while (index < argc)
		{
			printf("`%s`", argv[index]);
			index++;
			if (index < argc)
			{
				printf(" ");
			}
		}
		printf("\n");
	}

	return settings;
}
