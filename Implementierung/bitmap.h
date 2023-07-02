/* Contains bitmap data structures and functions to read / write bmp files.
 */

#ifndef BITMAP_H
#define BITMAP_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

// These are used instead of sizeof(struct ...) since structs in c might be
// bigger due to alignment.
#define BMP_FILE_HEADER_PACKED_SIZE 14
#define BMP_INFO_HEADER_PACKED_SIZE 40

/* In memory as BGR0
 * https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-bitmapinfoheader#remarks
 * -> RGBQUAD:
 * https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-rgbquad
 */
struct RGBQuad {
	uint8_t blue;
	uint8_t green;
	uint8_t red;
	uint8_t reserved; // has to be 0
};

/* Copied from (BI_RGB and BI_RLE8 are the only relevant ones for us):
 * https://learn.microsoft.com/en-us/openspecs/windows_protocols/ms-wmf/4e588f70-bd92-4a6f-b77f-35d0feaf7a57
 */
enum Compression {
	BI_RGB = 0x0000,
	BI_RLE8 = 0x0001,
	BI_RLE4 = 0x0002,
	BI_BITFIELDS = 0x0003,
	BI_JPEG = 0x0004,
	BI_PNG = 0x0005,
	BI_CMYK = 0x000B,
	BI_CMYKRLE8 = 0x000C,
	BI_CMYKRLE4 = 0x000D
};

// https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-bitmapfileheader
struct BmpFileHeader {
	uint16_t type;
	uint32_t size;
	uint16_t reserved1;
	uint16_t reserved2;
	uint32_t offset;
};

/* todo?: Extended Headers contain information about color space. We only have
 * to do something if BmpInfoHeader is V5 and bV5CSType = Embedded:
 * 1. embed profile data, from doc: "Should follow the color table"
 * https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-bitmapv5header#remarks
 * 2. Update bV5ProfileData
 */
/* Unless specified, comments in this struct reference information from url:
 * https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-bitmapinfoheader
 * Depending on `size` (first member) the version can be inferred. We currently
 * ignore data from extended headers (v4, v5).
 */
struct BmpInfoHeader {
	uint32_t size;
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

/* Skipped:
	V4
	uint32_t bV5RedMask; // Invalid for rle8 and uncompressed
	uint32_t bV5GreenMask; // Invalid for rle8 and uncompressed
	uint32_t bV5BlueMask; // Invalid for rle8 and uncompressed
	uint32_t bV5AlphaMask;
	uint32_t bV5CSType;	// If v5 and type = embedded we need to do something.
	CIEXYZTRIPLE bV5Endpoints;
	uint32_t bV5GammaRed;
	uint32_t bV5GammaGreen;
	uint32_t bV5GammaBlue;
	V5
	uint32_t bV5Intent;
	uint32_t bV5ProfileData;
	uint32_t bV5ProfileSize;
	uint32_t bV5Reserved;
*/

/* Collection of parsed file data.
 */
struct Image {
	struct BmpFileHeader fileHeader;
	struct BmpInfoHeader infoHeader;
	struct RGBQuad *colorTable;
	uint8_t *data;
};

/* Non zero exit code indicates something went wrong.
 * fp has to have read permission.
 * colorTable and data will get malloc'ed. Have to be NULL when this method gets
 * called.
 * If an error occurs, it prints a message to stderr.
 */
int
loadImage(FILE *fp, struct Image *image);

/* Non zero exit code indicates something went wrong.
 * If an error occurs, it prints a message to stderr.
 * image contains the original headers but also the new uncompressed image data.
 * Either like this or another method to rewrite header(s), since handling the
 * bmp headers only makes sense in functions of bitmap.c/h
 * stride is given for convenience (?).
 */
// todo? remove stride
int
writeImage(FILE *fp, struct Image *image, size_t stride);

/* Generate rle8 encoded data that fits into the given image dimensions.
 * Returns malloc'd array. Returns NULL on error. Terminated with `0 1` eof
 * sequence. Data will be skewed since run length blocks will probably be longer
 * than they would be in actual images.
 *
 * Writes len of resulting array in resultLen.
 * All colors are within 0 <= .. <=
 * colorTableSize. seed can be given to call srand(seed) before data is
 * generated but only if `reseed == true`.
 */
uint8_t *
genRleData(uint64_t *resultLen, uint32_t width, uint32_t height, uint8_t colorTableSize, bool reseed,
		   unsigned int seed);

#endif /* BITMAP_H */
