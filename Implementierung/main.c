#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>

//eine BMP-Datei einlesen und einen Pointer auf die Bilddaten uebergeben koennen
//ein neue BMP-Datei erstellen und die berechneten Wert hineinschreiben
#pragma pack(push,1) //struckturdaten sollen 1-byte-alignment haben

typedef struct {
    uint16_t type;
    uint32_t size;
    uint16_t reserved1;
    uint16_t reserved2;
    uint32_t offset;
}BMPFileHeader;

typedef struct {
    uint32_t size;
    int32_t width;
    int32_t height;
    uint16_t planes;
    uint16_t bit_count;
    uint32_t compression;
    uint32_t image_size;
    int32_t x_pixels_per_meter;
    int32_t y_pixels_per_meter;
    uint32_t colors_used;
    uint32_t colors_important;
} BMPInfoHeader;

#pragma pack(pop)

void bmp_rld(const uint8_t* rle_data, size_t len,size_t width, size_t height,uint8_t* img);

void read_bmp_file(const char* filename) {
    FILE* file = fopen(filename,"rb");
    if(!file){
        printf("Opening file failed.\n");
        return;
    }
    //Dateikopf lesen
    BMPFileHeader  file_header;
    fread(&file_header, sizeof(BMPFileHeader),1,file);
    //pruefen, ob es sich um ein gueltiges BMP-Format handelt
    if(file_header.type != 0x4D42){
        printf("Invalid BMP-Format.\n");
        fclose(file);
        return;
    }
    //Bitmap-Header lesen
    BMPInfoHeader info_header;
    fread(&info_header,sizeof(BMPInfoHeader),1,file);
    //pruefen, ob es sich um ein 8bpp-Format handelt
    if(info_header.bit_count != 8){
        printf("This program only support 8bpp-BMP-Formate.\n");
        fclose(file);
        return;
    }
    //Bilddaten lesen
    size_t img_size = info_header.width * info_header.height;
    uint8_t* img_data = malloc(img_size * sizeof(uint8_t));
    fread(img_data,sizeof(uint8_t),img_size,file);

    fclose(file);
    //Aufruf der bmp_rld-Funktion mit den gelesenen Daten
    bmp_rld(img_data,img_size,info_header.width,info_header.height,img_data);
    //neue BMP-Datei erstellen und die berechneten Werte schreiben
    FILE* new_file = fopen("decompressed.bmp","wb");
    if(!new_file){
        printf("create new BMP-Datei failed.\n");
        free(img_data);
        return;
    }

    //Dateikopf schreiben
    fwrite(&file_header,sizeof(BMPFileHeader),1,new_file);
    //Bitmap-Header schreiben
    fwrite(&info_header,sizeof(BMPInfoHeader),1,new_file);
    //Bilddaten schreiben
    fwrite(img_data,sizeof(uint8_t),img_size,new_file);
    fclose(new_file);
    free(img_data);

    printf("The BMP-Data is successfully decompressed and saved in decompressed.bmp.\n");
}


const char* usage_msg =
        "Usage: %s [options] fn   Dekomprimieren von BMP-Grafiken\n"
        "   or: %s -t             Run tests and exit\n"
        "   or: %s -h(or --help)  Show help message and exit\n";

const char* help_msg =
        "Positional arguments:\n"
        "Optional arguments:\n"
        "  -V <num>     die Implementierung, die verwendet werden soll.V 0 Ihre Hauptimplementierung verwendet werden.\n"
        "  -B <num>     die Laufzeit der angegebenen Implementierung gemessen und ausgegeben.\n"
        "  <file>       positional Argument: Eingabedatei.\n"
        "  -o <file>    Ausgabedatei\n"
        "  -h(--help)   Show help message (this text) and exit\n";

void print_usage(const char* progname)
{
    fprintf(stderr, usage_msg, progname, progname, progname);
}

void print_help(const char* progname)
{
    print_usage(progname);
    fprintf(stderr, "\n%s", help_msg);
}


void bmp_rld(const uint8_t* rle_data, size_t len,size_t width, size_t height,uint8_t* img)
{

}

//Vergleichsimplementierung
void bmp_rld_v1(const uint8_t* rle_data, size_t len,size_t width, size_t height,uint8_t* img)
{

}

void bmp_rld_siyao(const uint8_t* rle_data, size_t len,size_t width, size_t height,uint8_t* img)
{
    uint8_t counter = 0;
    uint8_t color = 0;
    size_t img_length = 0;
    for(size_t i = 0; i < len-1; i+=2) {
        if(rle_data[i] == 0 && rle_data[i+1] == 0) {
            // 00 00 End of line

        } else if(rle_data[i] == 0 && rle_data[i+1] == 1){
            //00 01 End of bitmap

        }else if(rle_data[i] == 0 && rle_data[i+1] == 2){
            //Delta: the 2 bytes following the escape contain unsigned values
            //indicating the offset to the right and up of the next pixel from the current position

        } else {
            counter = rle_data[i];
            color = rle_data[i+1];
            for(size_t j = 0; j < counter; j++){
                img[img_length] = color;
                img_length++;
            }
        }
   }
}

void run_test()
{
    //black 64, red 65,green 66,blue 67, white 68
    uint8_t rle_data[] = {1,64,1,65,2,66,0,0,
                          2,67,1,68,1,64,0,0,
                          1,64,2,68,1,67,0,0,
                          2,65,1,67,1,65,0,1};
    size_t width = 4;
    size_t height = 4;
    size_t image_size = width * height;
    uint8_t* img = (uint8_t*) malloc(image_size);

    bmp_rld_siyao(rle_data,sizeof(rle_data),width,height,img);
    //expected img
    // 64,65,66,66
    // 67,67,68,64
    // 64,68,68,64
    // 65,65,67,65
    for(size_t i = 0; i < image_size; i++){
        printf("%d",img[i]);
    }
    printf("\n");
    free(img);
}

int performance()
{

}

int run_performance_tests()
{

}

int main(int argc,char** argv)
{
    //Rahmenprogramm muss etwaige Randfaelle korrekt abfangen
    //und im Falle eines Fehlers mit einer aussagekraftigen Fehlermeldung auf stderr
    //und einer kurzen Erlaeuterung zur Benutzung terminieren sollte
    const char* inputFilename = NULL;
    const char* outputFilename = NULL;

    int opt;
    long implementation = 0;
    int benchmark = 0;
    int repetitions = 1;

    char* progname = argv[0];
    char* output = NULL;
    struct option help = {.name = "help",.has_arg=0, .flag = NULL,.val = 'h'};
    struct option long_options[1] = {help};
    while((opt = getopt_long(argc,argv,"V:B:o:ht",long_options,NULL)) != -1){
        switch (opt) {
            case 'V':
                ;
                long imp = strtol(optarg,NULL,10);
                if(imp < 0 || imp > 4){
                    fprintf(stderr,"Invalid Option!\n");
                    print_usage(progname);
                    return EXIT_FAILURE;
                }
                implementation = imp;
                break;
            case 'B':
                benchmark = 1;
                if(optarg){
                    long arg = strtol(optarg,NULL,10);
                    if(arg > 1 && arg <= 1000){
                        repetitions = arg;
                    } else {
                        fprintf(stderr,"Invalid repetitions!\n");
                        print_usage(progname);
                        return EXIT_FAILURE;
                    }
                }
                break;
            case 'o':
                output = optarg;
                break;
            case 'h':
                print_help(progname);
                return 0;
            case 't':
                run_test();
                break;
            default:
                print_usage(progname);
                return EXIT_FAILURE;
        }
    }

    if(optind < argc){
        inputFilename = argv[optind];

    } else {
        printf("Input file name is missing.\n");
        print_usage(progname);
        return EXIT_FAILURE;
    }

    if(output) {
        FILE* output_file = fopen(output,"w");
        if(!output_file){
            fprintf(stderr,"Opening output file failed!\n");
            print_usage(progname);
            return EXIT_FAILURE;
        }
        fclose(output_file);
    }

    return 0;
}
