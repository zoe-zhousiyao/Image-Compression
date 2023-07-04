#include "bitmap.h"

#include <assert.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdlib.h>

/* Values are undefined should `null = true`.
 */
struct Nullable {
	bool null;
	union {
		uint8_t unsigned8;
		int8_t signed8;
		uint16_t unsigned16;
		int16_t signed16;
		uint32_t unsigned32;
		int32_t signed32;
		uint64_t unsigned64;
		int64_t signed64;
	};
};

/* Reads n bytes in little endian from fp and writes into nullable value. If an
 * error occurs, null is set to true, otherwise it's set to false.
 */
void
readLittleEndian(FILE *fp, struct Nullable *nullable, uint8_t n)
{
	assert(fp != NULL);
	assert(nullable != NULL);

	assert(n > 0);
	assert(n <= 8);

	nullable->null = false;

	// Our target platform is little endian, so this is a bit overkill.
	unsigned char buf[8] = {0};
	// Used to read 1 member of size n.
	const size_t NMEMB = 1;
	size_t read = fread(buf, n, NMEMB, fp);
	if (read != NMEMB)
	{
		nullable->null = true;
		return;
	}

	// Use unsigned 64 to prevent sign extension from buf[] value.
	nullable->unsigned64 = 0;
	for (uint8_t i = 0; i < n; i++)
	{
		nullable->unsigned64 += ((uint64_t)buf[i] << (8 * i));
	}
}

/* Use field names as in microsoft struct documentation in pascalCase, without
 * version prefix (bfType -> type)
 */
void
printErrorFileHeader(char *value)
{
	fprintf(stderr, "Could not read FileHeader: %s\n", value);
}

/* Use field names as in microsoft struct documentation in pascalCase, without
 * version prefix (biClrUsed, bV4ClrUsed, bV5ClrUsed -> clrUsed)
 */
void
printErrorInfoHeader(char *value)
{
	fprintf(stderr, "Could not read InfoHeader: %s\n", value);
}

/* Loads the color table into a malloc'd array and returns that array. Returns
 * NULL if an error occurs and prints a message to stderr.
 * fp can be at any position.
 * fileHeaderSize should always be the same (see macro from bitmap.h).
 * infoHeaderSize can depend on version and needs to be read from header.
 */
struct RGBQuad *
loadColorTable(FILE *fp, uint32_t numColors, uint32_t fileHeaderSize,
			   uint32_t infoHeaderSize)
{
	assert(fp != NULL);
	assert(numColors <= 256);

	struct RGBQuad *colors = malloc(sizeof(struct RGBQuad) * numColors);
	if (colors == NULL)
	{
		fprintf(stderr, "Could not malloc array for color table.\n");
		return NULL;
	}

	// fseek (fp, offset, whence) with `whence` == SEEK_SET
	// -> move fp to offset from the beginning of the file
	if (fseek(fp, fileHeaderSize + infoHeaderSize, SEEK_SET))
	{
		fprintf(stderr, "Error using `fseek` to move fp to the color table.\n");
		free(colors);
		return NULL;
	}

	for (uint32_t i = 0; i < numColors; i++)
	{
		// Color in memory BGR0; reading into seperate buffer makes order of
		// fields in struct RGBQuad irrelevant.
		uint8_t buf[4] = {0};
		if (fread(buf, 1, 4, fp) != 4)
		{
			fprintf(stderr,
					"Couldn't read color table entry `%" PRId32
					"` (count starts at 0)\n",
					i);
			free(colors);
			return NULL;
		}
		if (buf[3] != 0)
		{
			fprintf(stderr,
					"Reserved value in color table entry %" PRId32
					" was not 0.\n",
					i);
			free(colors);
			return NULL;
		}
		colors[i].blue = buf[0];
		colors[i].green = buf[1];
		colors[i].red = buf[2];
		colors[i].reserved = buf[3];
	}

	return colors;
}

/* Loads the bitmap data into a malloc'd array and returns that array. Returns
 * NULL if an error occurs and prints a message to stderr.
 * fp can be at any position.
 * offset is the position of the image data from the beginning of the file
 * imageBytes is the number of bytes that need to be read
 */
uint8_t *
loadBitmapData(FILE *fp, uint32_t offset, uint32_t imageBytes)
{
	assert(fp != NULL);

	// aligned_alloc fails when allocating less than the alignment size (at
	// least on macOS).
	uint32_t alignedAllocSize = imageBytes < 16 ? 16 : imageBytes;
	uint8_t *data = aligned_alloc(16, alignedAllocSize);
	if (data == NULL || posix_memalign((void **)&data, 16, alignedAllocSize))
	{
		fprintf(stderr, "Couldn't aligned_alloc or posix_memalign memory.\n");
		return NULL;
	}

	if (fseek(fp, offset, SEEK_SET))
	{
		fprintf(stderr, "Error using `fseek` to move fp to the bitmap data.\n");
		free(data);
		return NULL;
	}

	if (fread(data, 1, imageBytes, fp) != imageBytes)
	{
		fprintf(stderr, "Couldn't read the expected number of bytes that make "
						"up the bitmap data.\n");
		free(data);
		return NULL;
	}

	return data;
}

int
loadImage(FILE *fp, struct Image *img)
{
	assert(fp != NULL);

	// This may be an assert.
	if (img->colorTable != NULL || img->data != NULL)
	{
		fprintf(stderr, "Badly formatted arguments.\n");
		return 1;
	}

	struct Nullable nullable;

	// Start of file.
	assert(ftell(fp) == 0);

	// Magic number. In memory as 0x42 0x4d (BM), but read as little endian.
	const uint16_t MAGIC_NUMBER = 0x4d42; // 'M', 'B'
	readLittleEndian(fp, &nullable, 2);
	if (nullable.null)
	{
		printErrorFileHeader("type");
		return 1;
	}
	if (nullable.unsigned16 != MAGIC_NUMBER)
	{
		fprintf(stderr, "Didn't find the expected magic number, might not be a "
						"bmp file?\n");
		return 1;
	}
	img->fileHeader.type = MAGIC_NUMBER;

	// File header: size
	readLittleEndian(fp, &nullable, 4);
	if (nullable.null)
	{
		printErrorFileHeader("size");
		return 1;
	}
	img->fileHeader.size = nullable.unsigned32;

	// File header: reserved1,2; by standard they have to be 0.
	readLittleEndian(fp, &nullable, 4); // 2 * uint16_t
	if (nullable.null)
	{
		printErrorFileHeader("reserved1 or reserved2");
		return 1;
	}
	if (nullable.unsigned32 != 0)
	{
		fprintf(stderr, "Reserved values in file header were not 0.\n");
		return 1;
	}
	img->fileHeader.reserved1 = 0;
	img->fileHeader.reserved2 = 0;

	// File header: offset
	readLittleEndian(fp, &nullable, 4);
	if (nullable.null)
	{
		printErrorFileHeader("offBits");
		return 1;
	}
	img->fileHeader.offset = nullable.unsigned32;

	// Total file header read.
	assert(ftell(fp) == BMP_FILE_HEADER_PACKED_SIZE);

	// Info header: size
	readLittleEndian(fp, &nullable, 4);
	if (nullable.null)
	{
		printErrorInfoHeader("size");
		return 1;
	}
	if (nullable.unsigned32 <= BMP_INFO_HEADER_PACKED_SIZE)
	{
		fprintf(stderr, "`size` of info header is too small.\n");
		return 1;
	}
	img->infoHeader.size = nullable.unsigned32;

	// Info header: widthPx
	readLittleEndian(fp, &nullable, 4);
	if (nullable.null)
	{
		printErrorInfoHeader("width");
		return 1;
	}
	if (nullable.unsigned32 == 0)
	{
		fprintf(stderr, "`width` in info header is 0.\n");
		return 1;
	}
	img->infoHeader.widthPx = nullable.signed32;

	// Info header: heightPx
	readLittleEndian(fp, &nullable, 4);
	if (nullable.null)
	{
		printErrorInfoHeader("height");
		return 1;
	}
	if (nullable.unsigned32 == 0)
	{
		fprintf(stderr, "`height` in info header is 0.\n");
		return 1;
	}
	img->infoHeader.heightPx = nullable.signed32;

	// Info header: planes
	readLittleEndian(fp, &nullable, 2);
	if (nullable.null)
	{
		printErrorInfoHeader("planes");
		return 1;
	}
	if (nullable.unsigned16 != 1)
	{
		fprintf(stderr, "`Planes` in info header is not set to 1.\n");
		return 1;
	}
	img->infoHeader.planes = nullable.unsigned16;

	// Info header: bitsPerPixel
	readLittleEndian(fp, &nullable, 2);
	if (nullable.null)
	{
		printErrorInfoHeader("bitCount");
		return 1;
	}
	if (nullable.unsigned16 != 8)
	{
		fprintf(stderr, "Info header `bitCount` is not set to 8. This program "
						"only works on rle8.\n");
		return 1;
	}
	img->infoHeader.bitsPerPixel = nullable.unsigned16;

	// Info header: compression
	readLittleEndian(fp, &nullable, 4);
	if (nullable.null)
	{
		printErrorInfoHeader("compression");
		return 1;
	}
	if (nullable.unsigned32 != (uint32_t)BI_RLE8)
	{
		fprintf(stderr, "Info header `compression` is not set to BI_RLE8 "
						"(0x1). This program only works on rle8.\n");
		return 1;
	}
	img->infoHeader.compression = nullable.unsigned32;

	// Info header: imageSizeBytes
	readLittleEndian(fp, &nullable, 4);
	if (nullable.null)
	{
		printErrorInfoHeader("sizeImage");
		return 1;
	}
	img->infoHeader.imageSizeBytes = nullable.unsigned32;

	// Info header: xPixelsPerMeter
	readLittleEndian(fp, &nullable, 4);
	if (nullable.null)
	{
		printErrorInfoHeader("xPelsPerMeter");
		return 1;
	}
	img->infoHeader.xPixelsPerMeter = nullable.signed32;

	// Info header: yPixelsPerMeter
	readLittleEndian(fp, &nullable, 4);
	if (nullable.null)
	{
		printErrorInfoHeader("yPelsPerMeter");
		return 1;
	}
	img->infoHeader.yPixelsPerMeter = nullable.signed32;

	// Info header: numColors
	readLittleEndian(fp, &nullable, 4);
	if (nullable.null)
	{
		printErrorInfoHeader("clrUsed");
		return 1;
	}
	if (nullable.unsigned32 > 256)
	{
		fprintf(stderr,
				"Info header `clrUsed` has to be within 0 <= .. <= 2^8. Is: "
				"%" PRIu32 "\n",
				nullable.unsigned32);
		return 1;
	}
	img->infoHeader.numColors =
		nullable.unsigned32 == 0 ? 256 : nullable.unsigned32;

	// Info header: numColorsImportant
	readLittleEndian(fp, &nullable, 4);
	if (nullable.null)
	{
		printErrorInfoHeader("clrImportant");
		return 1;
	}
	if (nullable.unsigned32 > 256)
	{
		fprintf(stderr,
				"Info header `clrImportant` has to be within 0 <= .. <= 2^8. "
				"Is %" PRIu32 "\n",
				nullable.unsigned32);
	}
	img->infoHeader.numColorsImportant =
		nullable.unsigned32 == 0 ? 256 : nullable.unsigned32;

	// Read file and info header.
	assert(ftell(fp) ==
		   BMP_FILE_HEADER_PACKED_SIZE + BMP_INFO_HEADER_PACKED_SIZE);

	// Read color data.
	img->colorTable =
		loadColorTable(fp, img->infoHeader.numColors,
					   BMP_FILE_HEADER_PACKED_SIZE, img->infoHeader.size);
	if (img->colorTable == NULL)
	{
		return 1;
	}

	// Read the bitmap data.
	img->data = loadBitmapData(fp, img->fileHeader.offset,
							   img->infoHeader.imageSizeBytes);
	if (img->data == NULL)
	{
		return 1;
	}

	// Load color table (Only used to build new file, doesn't get changed).
	// Color table position =
	return 0;
}

/* Writes n sized unsigned value to fp in little endian.
 * Returns != 0 on error.
 */
int
writeLittleEndian(FILE *fp, uint64_t value, uint8_t n)
{
	assert(fp != NULL);
	assert(n == 1 || n == 2 || n == 4 || n == 8);

	for (uint8_t i = 0; i < n; i++)
	{
		uint8_t tmp = (value >> (i * 8)) & 0xFF;
		if (fputc(tmp, fp) != tmp)
		{
			return 1;
		}
	}
	return 0;
}

int
writeImage(FILE *fp, struct Image *img, size_t stride)
{
	assert(fp != NULL);
	assert(img != NULL);

	// Adjust header
	// HeadersSize + color table + data
	uint32_t newFileSize =
		BMP_FILE_HEADER_PACKED_SIZE + BMP_INFO_HEADER_PACKED_SIZE +
		img->infoHeader.numColors * 4 + img->infoHeader.heightPx * stride;
	uint32_t dataOffset = BMP_FILE_HEADER_PACKED_SIZE +
						  BMP_INFO_HEADER_PACKED_SIZE +
						  img->infoHeader.numColors * 4;

	// It's enough to check error occasionally.
	int error = 0;
	// File header.
	error |= writeLittleEndian(fp, img->fileHeader.type, 2);
	error |= writeLittleEndian(fp, newFileSize, 4);
	error |= writeLittleEndian(fp, 0, 4); // reserved1,2 -> 2*2B
	error |= writeLittleEndian(fp, dataOffset, 4);
	if (error != 0)
	{
		fprintf(stderr, "Couldn't write BmpFileHeader.\n");
		return 1;
	}

	// Info header.
	error |= writeLittleEndian(fp, BMP_INFO_HEADER_PACKED_SIZE, 4);
	error |= writeLittleEndian(fp, img->infoHeader.widthPx, 4);
	error |= writeLittleEndian(fp, img->infoHeader.heightPx, 4);
	error |= writeLittleEndian(fp, 1, 2); // Planes 1 by definition.
	error |= writeLittleEndian(fp, 8, 2); // Bbp always 8 for us.
	error |= writeLittleEndian(fp, BI_RGB, 4);
	error |= writeLittleEndian(fp, 0, 4); // 0 allowed for uncompressed images.
	error |= writeLittleEndian(fp, img->infoHeader.xPixelsPerMeter, 4);
	error |= writeLittleEndian(fp, img->infoHeader.yPixelsPerMeter, 4);
	error |= writeLittleEndian(fp, img->infoHeader.numColors, 4);
	error |= writeLittleEndian(fp, img->infoHeader.numColorsImportant, 4);
	if (error != 0)
	{
		fprintf(stderr, "Couldn't write BmpInfoHeader.\n");
		return 1;
	}

	// Color table.
	for (uint32_t i = 0; i < img->infoHeader.numColors; i++)
	{
		// If written value differs from color value, something went wrong with
		// fputc.
		error |= fputc(img->colorTable[i].blue, fp) != img->colorTable[i].blue;
		error |=
			fputc(img->colorTable[i].green, fp) != img->colorTable[i].green;
		error |= fputc(img->colorTable[i].red, fp) != img->colorTable[i].red;
		error |= fputc(img->colorTable[i].reserved, fp) !=
				 img->colorTable[i].reserved;
	}
	if (error != 0)
	{
		fprintf(stderr, "Couldn't write colorTable.\n");
		return 1;
	}

	// Uncompressed bitmap data.
	size_t dataSize = stride * (size_t)img->infoHeader.heightPx;
	if (fwrite(img->data, 1, dataSize, fp) != dataSize)
	{
		fprintf(stderr, "Couldn't write bitmap data.\n");
		return 1;
	}

	return 0;
}

uint8_t *
genRleData(uint64_t *resultLen, uint32_t width, uint32_t height,
		   uint8_t colorTableSize, bool reseed, unsigned int seed)
{
	assert(resultLen != NULL);
	assert(width > 0 && height > 0);

	if (reseed)
	{
		srand(seed);
	}

	// Used to count down the remaining pixels to generate.
	uint64_t pixels = (uint64_t)width * (uint64_t)height;
	size_t arrSize = pixels / 10;
	if (arrSize < 100)
	{
		// Prevent arrSize = 0
		arrSize = 100;
	}
	uint8_t *rleData = malloc(arrSize);
	if (rleData == NULL)
	{
		fprintf(stderr, "Couldn't allocate memory for generated rleData.\n");
		return NULL;
	}

	// Value where i points to is the next position to write to.
	size_t i = 0;
	while (pixels != 0)
	{
		// int has to be at least 16 bits.
		int r = rand();
		uint8_t repetitions = r & 0xFF;
		if (repetitions == 0)
		{
			// Prevent switching to encoded mode.
			repetitions = 1;
		}
		if ((uint64_t)repetitions >= pixels)
		{
			repetitions = pixels;
		}

		uint8_t color = (r >> 8) & 0xFF;
		while (color > colorTableSize)
		{
			color /= 2;
		}

		// Grow array size if necessary.
		if (i + 2 >= arrSize)
		{
			arrSize += arrSize / 2;
			uint8_t *tmp = realloc(rleData, arrSize);
			if (tmp == NULL)
			{
				fprintf(stderr,
						"Couldn't allocate memory for generated rleData.\n");
				free(rleData);
				return NULL;
			}
			rleData = tmp;
		}

		pixels -= repetitions;
		rleData[i] = repetitions;
		rleData[i + 1] = color;
		i += 2;
	}

	// Add space for the eof sequence.
	*resultLen = i + 2;

	// aligned_alloc fails when allocating less than the alignment size (at
	// least on macOS).
	size_t alignedAllocSize = *resultLen < 16 ? 16 : *resultLen;
	uint8_t *alignedRleData = aligned_alloc(16, alignedAllocSize);
	// aligned_alloc fails often on macOS
	if (alignedRleData == NULL ||
		posix_memalign((void **)&alignedRleData, 16, alignedAllocSize))
	{
		fprintf(stderr, "Couldn't aligned_alloc or posix_memalign memory.\n");
		free(rleData);
		return NULL;
	}
	assert(((size_t)alignedRleData & 0xF) == 0);

	for (size_t j = 0; j < i; j++)
	{
		alignedRleData[j] = rleData[j];
	}
	alignedRleData[i] = 0;
	alignedRleData[i + 1] = 1;

	free(rleData);
	return alignedRleData;
}
