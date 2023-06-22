#ifndef VERSIONS_H
#define VERSIONS_H

// enum value is consistent with index in command line interface.
enum AvailableVersions {
	E_VERSION_0 = 0, // Main Implementation.

	// Has to be last member. Use to iterate over enum values:
	// while(i < __E_VERSION_length) { cast: (enum AvailableVersions) i; }
	__E_VERSION_length
};

struct VersionDescription {
	enum AvailableVersions version;
	const char *name;
	const char *description;
};

// Array with specified length might help catch errors.
struct VersionDescription versions[__E_VERSION_length] = {
	{E_VERSION_0, "-V 0", "Main implementation"},
};

#endif /* VERSIONS_H */
