#include "versions.h"
#include "implementations.h"

const struct VersionManager versions[__E_VERSION_length] = {
	// todo: At the very end: confirm description (same as) is correct!
	{E_VERSION_0, "Default Implementation",
	 "Fastest in most scenarios, same as 1", naive},

	{E_VERSION_1, "Naive Implementation",
	 "Easy to write, no optimization effort", naive},
};

const struct VersionManager *
getVersions(void)
{
	return versions;
}
