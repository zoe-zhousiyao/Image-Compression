#include <getopt.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// eine BMP-Datei einlesen und einen Pointer auf die Bilddaten uebergeben
// koennen ein neue BMP-Datei erstellen und die berechneten Wert hineinschreiben
#define MAGIC_VALUE 0x4D42
#define NUM_PLANE 1
#define COMPRESSION 0
#define NUM_COLORS 0
#define IMPORTANT_COLORS 0
#define BITS_PER_PIXEL 8
#define BITS_PER_BYTE 8
#define BMP_HEADER_SIZE 16
#define DIB_HEADER_SIZE 40

struct BITMAP_header {
	uint16_t type;
	uint16_t platzhalter;
	uint32_t size;
	uint16_t reserved1;
	uint16_t reserved2;
	uint32_t offset;
};

struct DIB_header {
	uint32_t dib_header_size;
	int32_t width_px;
	int32_t height_px;
	uint16_t num_planes;
	uint16_t bits_per_pixel;
	uint32_t compression;
	uint32_t image_size_bytes;

	int32_t x_pixels_per_meter;
	int32_t y_pixels_per_meter;
	uint32_t num_colors;
	uint32_t colors_important;
};

struct Image {
	struct BITMAP_header bitmap_header;
	struct DIB_header dib_header;
	uint8_t *data;
};

struct Image *
readImage(FILE *fp, int height, int width);

struct Image *
create_bmp(struct Image *image, int x, int y, int w, int h);

bool
check_header(struct BITMAP_header *bmp_header, struct DIB_header *dib_header,
			 FILE *fp);

void
freeImage(struct Image *image);

long
_get_file_size(FILE *fp);

int
_get_image_size_bytes(struct DIB_header *dib_header);

int
_get_image_row_size_bytes(struct DIB_header *dib_header);

int
_get_bytes_per_pixel(struct DIB_header *dib_header);

int
_get_padding(struct DIB_header *dib_header);

int
_get_position_x_row(int x, struct DIB_header *dib_header);

// Read a BMP image from an already open file.
//-Postcondition: it is the caller's responsibility to free the memory
//  for the error message and the returned image
//-Return: the image as a BMPImage on the heap
struct Image *
readImage(FILE *fp, int height, int width)
{
	struct Image *image = malloc(sizeof(*image));
	if (image == NULL)
	{
		printf("Not enough memory!\n");
		return NULL;
	}
	// read Header
	rewind(fp);
	int num_read_bitmap =
		fread(&image->bitmap_header, sizeof(image->bitmap_header), 1, fp);
	if (num_read_bitmap == 1)
	{
		printf("Cannot read bitmap header!\n");
		return NULL;
	}
	int num_read_dib =
		fread(&image->dib_header, sizeof(image->dib_header), 1, fp);
	if (num_read_dib == 1)
	{
		printf("Cannot read header!\n");
		return NULL;
	}
	// check header
	bool is_valid_header =
		check_header(&image->bitmap_header, &image->dib_header, fp);
	if (is_valid_header == 1)
	{
		printf("Invalid BMP file!\n");
		return NULL;
	}
	// allocate memory for image data
	image->data =
		malloc(sizeof(*image->data) * image->dib_header.image_size_bytes);
	if (image->data == NULL)
	{
		printf("Not enough Memory!\n");
		return NULL;
	}
	// Read image data
	int num_read_data =
		fread(image->data, image->dib_header.image_size_bytes, 1, fp);
	if (num_read_data == 1)
	{
		printf("Cannot read image!\n");
		return NULL;
	}
	return image;
	//    struct Image pic;
	//    pic.rgb = (struct RGB**) malloc(height * sizeof(void*));
	//    pic.height = height;
	//    pic.width = width;
	//    int bytestoread = ((24*width + 1)/32)*4;
	//    int numoOfrgb = bytestoread/sizeof(struct RGB)+1;
	//    for(size_t i=height-1;i>=0;i--)
	//    {                                        //width
	//        pic.rgb[i] = (struct RGB*)malloc(numoOfrgb * sizeof(struct RGB));
	//        fread(pic.rgb[i],1,bytestoread,fp);
	//                           //width
	//    }
	//    return pic;
}

// write an image to an already open file
//-Postcondition: it is the caller's responsibility to free the memory
//  for the error message
//-Return: true if and only if the operation succeeded
bool
write_bmp(FILE *fp, struct Image *image)
{
	// write header
	rewind(fp);
	int num_read_bitmap =
		fread(&image->bitmap_header, sizeof(image->bitmap_header), 1, fp);
	if (num_read_bitmap == 1)
	{
		printf("Cannot read bitmap header!\n");
		return NULL;
	}
	int num_read_dib =
		fread(&image->dib_header, sizeof(image->dib_header), 1, fp);
	if (num_read_dib == 1)
	{
		printf("Cannot read header!\n");
		return NULL;
	}
	// write image data
	int num_read =
		fwrite(image->data, image->dib_header.image_size_bytes, 1, fp);
	if (num_read == 1)
	{
		printf("Cannot write image!\n");
		return false;
	}
	return true;
}

// create a new image containing the cropped portion of the given image
//  -Params:
//        x - the start index,from the left edge of the input image
//        y - the start index,from the top edge of the input image
//        w - the width of the new image
//        h - the height of the new image
//-Postcondition: it is the caller's responsibility to free the memory
//     for the error message and the returned image
//-Return: the cropped image as a BMPImage on the heap
struct Image *
create_bmp(struct Image *image, int x, int y, int w, int h)
{
	struct Image *new_image = malloc(sizeof(*new_image));
	// check size of cropped image is less or equal than the size of original
	// image
	if (x + y <= image->dib_header.width_px &&
		y + h <= image->dib_header.height_px)
	{
		printf("The size of the new image should be equal "
			   "or less than the size of the original!\n");
		return NULL;
	}
	// update new_image header
	new_image->bitmap_header = image->bitmap_header;
	new_image->dib_header.width_px = w;
	new_image->dib_header.height_px = h;
	new_image->dib_header.image_size_bytes =
		_get_image_size_bytes(&new_image->dib_header);
	new_image->bitmap_header.size =
		BMP_HEADER_SIZE + new_image->dib_header.image_size_bytes;
	// Allocate memory for image data
	new_image->data = malloc(sizeof(*new_image->data) *
							 new_image->dib_header.image_size_bytes);
	if (new_image->data == NULL)
	{
		printf("Not enough memory!\n");
		return NULL;
	}
	int position_y = y * _get_image_row_size_bytes(&image->dib_header);
	int position_x_row = _get_position_x_row(x, &image->dib_header);
	int new_index = 0;
	// Iterate image's columns
	for (int i = 0; i < h; i++)
	{
		// iterate image's pixels
		for (int j = 0; j < w; j++)
		{
			// iterate image's pixels
			for (int k = 0; k < 3; k++)
			{
				new_image->data[new_index] =
					image->data[position_y + position_x_row];
				new_index++;
				position_x_row++;
			}
		}
		// Add padding to new_image
		int padding = _get_padding(&new_image->dib_header);
		for (int l = 0; l < padding; l++)
		{
			new_image->data[new_index] = 0x00;
			new_index++;
		}
		position_y += _get_image_row_size_bytes(&image->dib_header);
		position_x_row = _get_position_x_row(x, &image->dib_header);
	}
	return new_image;
}

void
freeImage(struct Image *image)
{
	free(image->data);
	free(image);
}

// test if the BMPHeader is consistent with itself and the already open image
// file return: true if and only if the given BMPHeader is valid
bool
check_header(struct BITMAP_header *bipmap_header, struct DIB_header *dib_header,
			 FILE *fp)
{
	// A header is valid if:
	// 1.its magic number is 0x4d42
	// 2.image data begins immediately after header data(header->offset == BMP
	// HEADER SIZE) 3.the DIB header is the correct size
	// (DIB_HEADER_SIZE) 4.there is only one image plane 5.there is no
	// compression(header->compression==0) 6.num_colors and important_colors are
	// both 0 7.the image has 24 bits per pixel 8.the size and image_size_bytes
	// fields are correct in relation to the bits,
	//   width,and height fields and in relation to the file size
	return bipmap_header->type == MAGIC_VALUE &&
		   bipmap_header->size == _get_file_size(fp) &&
		   dib_header->image_size_bytes == _get_image_size_bytes(dib_header) &&
		   bipmap_header->offset == BMP_HEADER_SIZE &&
		   dib_header->dib_header_size == DIB_HEADER_SIZE &&
		   dib_header->num_planes == NUM_PLANE &&
		   dib_header->compression == COMPRESSION &&
		   dib_header->num_colors == NUM_COLORS &&
		   dib_header->colors_important == IMPORTANT_COLORS &&
		   dib_header->bits_per_pixel == BITS_PER_PIXEL;
}

// return the size of the file
long
_get_file_size(FILE *fp)
{
	// get current file position
	long current_position = ftell(fp);
	if (current_position == -1)
	{
		return -1;
	}
	// set file position to the end
	if (fseek(fp, 0, SEEK_END) != 0)
	{
		return -2;
	}
	// get current file position(now at the end)
	long file_size = ftell(fp);
	if (file_size == -1)
	{
		return -3;
	}
	// restore previous file position
	if (fseek(fp, current_position, SEEK_SET) != 0)
	{
		return -4;
	}
	return file_size;
}

// return the size of the image in bytes
int
_get_image_size_bytes(struct DIB_header *dib_header)
{
	return _get_image_row_size_bytes(dib_header) * dib_header->height_px;
}

// return the size of an image row in bytes
//-precondition: the header must have the width of the image in pixels
int
_get_image_row_size_bytes(struct DIB_header *dib_header)
{
	int bytes_per_row_without_padding =
		dib_header->width_px * _get_bytes_per_pixel(dib_header);
	return bytes_per_row_without_padding + _get_padding(dib_header);
}

// return size of padding in bytes
int
_get_padding(struct DIB_header *dib_header)
{
	return (4 - (dib_header->width_px * _get_bytes_per_pixel(dib_header)) % 4) %
		   4;
}

// return the number of bytes per pixel
//-precondition: the header must have the width of bits per pixel
int
_get_bytes_per_pixel(struct DIB_header *dib_header)
{
	return dib_header->bits_per_pixel / BITS_PER_BYTE;
}

// return the position of the pixel x from the beginning of a row
int
_get_position_x_row(int x, struct DIB_header *dib_header)
{
	return x * _get_bytes_per_pixel(dib_header);
}

int
openbmpfile()
{
	// FILE* fp = fopen("lena_8bpp_uncompressed.bmp","rb");
	FILE *fp = fopen("lena_8bpp_rle_compressed.bmp", "rb");
	if (fp == NULL)
		return 1;
	struct BITMAP_header bitmap_header;
	struct DIB_header dib_header;

	printf("%ld\n", sizeof(struct BITMAP_header));
	fread(&bitmap_header, sizeof(struct BITMAP_header), 1, fp);
	// fread(bitmap_header.name,2,1,fp);
	// fread(&bitmap_header.type,sizeof(short),1,fp);
	// fread(&bitmap_header.size, 3*sizeof(int),1,fp);
	// fread(&bitmap_header.offset, sizeof(int), 1, fp);
	// printf("First two characters:
	// %c%c\n",bitmap_header.name[0],bitmap_header.name[1]);

	printf("First two characters: %x\n", bitmap_header.type);
	printf("Size:%d\n", bitmap_header.size);
	printf("Offset:%d\n", bitmap_header.offset);

	fseek(fp, 14, SEEK_SET);
	printf("%ld\n", sizeof(struct DIB_header));
	fread(&dib_header, sizeof(struct DIB_header), 1, fp);
	printf("Header size:%d\nWidth:%d\nHeight:%d\n"
		   "planes:%d\nbits per pixels:%d\n"
		   "compression:%d\nimage_size:%d\n",
		   dib_header.dib_header_size, dib_header.width_px,
		   dib_header.height_px, dib_header.num_planes,
		   dib_header.bits_per_pixel, dib_header.compression,
		   dib_header.image_size_bytes);
	//    if((dib_header.dib_header_size != 40) || (dib_header.compression != 0)
	//    || (dib_header.bits_per_pixel != 8))
	//    {
	//        fclose(fp);
	//        return 1;
	//    }
	// move the file pointer to this position in the image
	//    fseek(fp,bitmap_header.offset,SEEK_SET);
	//    struct Image *image =
	//    readImage(fp,dib_header.height_px,dib_header.width_px);

	fclose(fp);
	//    freeImage(image);
}

const char *usage_msg =
	"Usage: %s [options] fn   Dekomprimieren von BMP-Grafiken\n"
	"   or: %s -t             Run tests and exit\n"
	"   or: %s -h(or --help)  Show help message and exit\n";

const char *help_msg =
	"Positional arguments:\n"
	"Optional arguments:\n"
	"  -V <num>     die Implementierung, die verwendet werden soll.V 0 Ihre "
	"Hauptimplementierung verwendet werden.\n"
	"  -B <num>     die Laufzeit der angegebenen Implementierung gemessen und "
	"ausgegeben.\n"
	"  <file>       positional Argument: Eingabedatei.\n"
	"  -o <file>    Ausgabedatei\n"
	"  -h(--help)   Show help message (this text) and exit\n";

void
print_usage(const char *progname)
{
	fprintf(stderr, usage_msg, progname, progname, progname);
}

void
print_help(const char *progname)
{
	print_usage(progname);
	fprintf(stderr, "\n%s", help_msg);
}

void
bmp_rld(const uint8_t *rle_data, size_t len, size_t width, size_t height,
		uint8_t *img)
{}

// Vergleichsimplementierung
void
bmp_rld_v1(const uint8_t *rle_data, size_t len, size_t width, size_t height,
		   uint8_t *img)
{}

void
bmp_rld_siyao(const uint8_t *rle_data, size_t len, size_t width, size_t height,
			  uint8_t *img)
{
	uint8_t counter = 0;
	uint8_t color = 0;
	size_t img_length = 0;
	for (size_t i = 0; i < len - 1; i += 2)
	{
		if (rle_data[i] == 0 && rle_data[i + 1] == 0)
		{
			// 00 00 End of line
		}
		else if (rle_data[i] == 0 && rle_data[i + 1] == 1)
		{
			// 00 01 End of bitmap
		}
		else if (rle_data[i] == 0 && rle_data[i + 1] == 2)
		{
			// Delta: the 2 bytes following the escape contain unsigned values
			// indicating the offset to the right and up of the next pixel from
			// the current position
		}
		else
		{
			counter = rle_data[i];
			color = rle_data[i + 1];
			for (size_t j = 0; j < counter; j++)
			{
				img[img_length] = color;
				img_length++;
			}
		}
	}
}

void
run_test()
{
	// black 64, red 65,green 66,blue 67, white 68
	uint8_t rle_data[] = {1, 64, 1, 65, 2, 66, 0, 0, 2, 67, 1, 68, 1, 64, 0, 0,
						  1, 64, 2, 68, 1, 67, 0, 0, 2, 65, 1, 67, 1, 65, 0, 1};
	size_t width = 4;
	size_t height = 4;
	size_t image_size = width * height;
	uint8_t *img = (uint8_t *)malloc(image_size);

	bmp_rld_siyao(rle_data, sizeof(rle_data), width, height, img);
	// expected img
	//  64,65,66,66
	//  67,67,68,64
	//  64,68,68,64
	//  65,65,67,65
	for (size_t i = 0; i < image_size; i++)
	{
		printf("%d", img[i]);
	}
	printf("\n");
	free(img);
}

int
performance()
{}

int
run_performance_tests()
{}

int
main()
{
	openbmpfile();
	return 0;
}

// int
// main(int argc, char **argv)
//{
//	// Rahmenprogramm muss etwaige Randfaelle korrekt abfangen
//	// und im Falle eines Fehlers mit einer aussagekraftigen Fehlermeldung auf
//	// stderr und einer kurzen Erlaeuterung zur Benutzung terminieren sollte
//	const char *inputFilename = NULL;
//	const char *outputFilename = NULL;
//
//	int opt;
//	long implementation = 0;
//	int benchmark = 0;
//	int repetitions = 1;
//
//	char *progname = argv[0];
//	char *output = NULL;
//	struct option help = {
//		.name = "help", .has_arg = 0, .flag = NULL, .val = 'h'};
//	struct option long_options[1] = {help};
//	while ((opt = getopt_long(argc, argv, "V:B:o:ht", long_options, NULL)) !=
//		   -1)
//	{
//		switch (opt)
//		{
//		case 'V':;
//			long imp = strtol(optarg, NULL, 10);
//			if (imp < 0 || imp > 4)
//			{
//				fprintf(stderr, "Invalid Option!\n");
//				print_usage(progname);
//				return EXIT_FAILURE;
//			}
//			implementation = imp;
//			break;
//		case 'B':
//			benchmark = 1;
//			if (optarg)
//			{
//				long arg = strtol(optarg, NULL, 10);
//				if (arg > 1 && arg <= 1000)
//				{
//					repetitions = arg;
//				}
//				else
//				{
//					fprintf(stderr, "Invalid repetitions!\n");
//					print_usage(progname);
//					return EXIT_FAILURE;
//				}
//			}
//			break;
//		case 'o':
//			output = optarg;
//			break;
//		case 'h':
//			print_help(progname);
//			return 0;
//		case 't':
//			run_test();
//			break;
//		default:
//			print_usage(progname);
//			return EXIT_FAILURE;
//		}
//	}
//
//	if (optind < argc)
//	{
//		inputFilename = argv[optind];
//	}
//	else
//	{
//		printf("Input file name is missing.\n");
//		print_usage(progname);
//		return EXIT_FAILURE;
//	}
//
//	if (output)
//	{
//		FILE *output_file = fopen(output, "w");
//		if (!output_file)
//		{
//			fprintf(stderr, "Opening output file failed!\n");
//			print_usage(progname);
//			return EXIT_FAILURE;
//		}
//		fclose(output_file);
//	}
//
//	return 0;
// }
