#include "versions.h"
#include "implementations.h"

const struct VersionManager versions[__E_VERSION_length] = {
	{E_VERSION_0, "Default Implementation",
	 "Fastest in most scenarios, same as ", bmp_rld},

	{E_VERSION_1, "Naive Implementation",
	 "Easy to write, no optimization effort.", naive},

	{E_VERSION_2, "Run length bound check",
	 "Improve naive: Boundcheck pixel groups.", runLengthBoundCheck},

	{E_VERSION_3, "Reduced memory access",
	 "Improve naive: Load data from array to local\n"
	 "                                variables.",
	 reducedMemAccess},

	{E_VERSION_4, "As V3, local array", "Load from array to local array.",
	 reducedMemAccLocArr},

	{E_VERSION_5, "Disapprove simd\t",
	 "This behaves same as `-V 3` in almost all cases\n"
	 "                                and was used for a specific test only.",
	 testSimdMemset},

	{E_VERSION_6, "Combined 2, 3\t", "Combining best approaches so far.",
	 combined_2_3},

	{E_VERSION_7, "Main version\t",
	 "Minor improvements to V6:\n"
	 "                                - when `stride == width` skip some bound\n"
	 "                                  checks\n"
	 "                                - change arr[y * width + x] to arr[i++]\n"
	 "                                  where it helps the compiler",
	 bmp_rld},

};

const struct VersionManager *
getVersions(void)
{
	return versions;
}

enum AvailableVersions
getMainVersion(void)
{
	for (uint64_t i = 1; i < (uint64_t)__E_VERSION_length; i++)
	{
		if (versions[0].bmp_rle == versions[i].bmp_rle)
		{
			return versions[i].version;
		}
	}
	return __E_VERSION_length;
}
