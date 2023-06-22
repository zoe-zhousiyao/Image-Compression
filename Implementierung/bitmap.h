/* Contains bitmap data structures and functions to read / write bmp files.
 */

#ifndef BITMAP_H
#define BITMAP_H

#include <stdint.h>

// https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-bitmapfileheader
struct BmpFileHeader {
	uint16_t type;
	uint32_t size;
	uint16_t reserved1;
	uint16_t reserved2;
	uint32_t offset;
};

/* Unless specified, comments in this struct reference information from url:
 * https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-bitmapinfoheader
 */
struct BmpInfoHeader {
	uint32_t dibHeaderSize;
	int32_t widthPx;
	int32_t heightPx;
	uint16_t planes;
	uint16_t bitsPerPixel;
	uint32_t compression;
    uint32_t imageSizeBytes;
	int32_t xPixelsPerMeter;
	int32_t yPixelsPerMeter;
	uint32_t numColors;
	uint32_t numColorsImportant;
};

struct Image {
	struct BmpInfoHeader infoHeader;
	uint8_t *colorTable; // ?
	uint8_t *data;
};

#endif /* BITMAP_H */
