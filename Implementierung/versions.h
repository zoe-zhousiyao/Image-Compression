#ifndef VERSIONS_H
#define VERSIONS_H

#include <stddef.h>
#include <stdint.h>

// enum value is consistent with index in command line interface.
// Real description / changes between versions are in versions.c and can get
// printed with `-l` flag.
enum AvailableVersions {
	E_VERSION_0 = 0, // Main Implementation.
	E_VERSION_1,	 // Naive Implementation.
	E_VERSION_2,	 // Precalc Implementation.
	E_VERSION_3,	 // Reduced Memory Access Implementation.
	E_VERSION_4,	 // Same as V3, but store in local array.
	E_VERSION_5,	 // Same approach as V3, but load to simd.
	E_VERSION_6,	 // Combine reduced mem access with precalc.
	E_VERSION_7,	 // Using memset and memcpy where possible.

	// Has to be last member. Use to iterate over enum values:
	// while(i < __E_VERSION_length) { cast: (enum AvailableVersions) i; }
	__E_VERSION_length
};

struct VersionManager {
	const enum AvailableVersions version;
	const char *name;
	const char *description;
	// All shall have the same signature, for fair comparisons.
	int (*const bmp_rle)(const uint8_t *rle_data, size_t len, size_t width,
						 size_t height, uint8_t *img);
};

/* Array of all available versions, including descriptions and how to call them.
 */
const struct VersionManager *
getVersions(void);

// todo: this was implemented late, search code if this can replace some current
// implementations
/* Returns the version that main maps to.
 */
enum AvailableVersions
getMainVersion(void);

#endif /* VERSIONS_H */
