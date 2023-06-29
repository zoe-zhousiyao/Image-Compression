#include "versions.h"

const struct VersionDescription versions[__E_VERSION_length] = {
	{E_VERSION_0, "-V 0", "Main implementation; used by default"},
};

const struct VersionDescription *
getVersions(void)
{
	return versions;
}
