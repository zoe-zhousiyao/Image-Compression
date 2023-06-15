#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>
#include "Bilddekompression.h"


//eine BMP-Datei einlesen und einen Pointer auf die Bilddaten uebergeben koennen
//ein neue BMP-Datei erstellen und die berechneten Wert hineinschreiben
const char* usage_msg =
        "Usage: %s [options] fn   Dekomprimieren von BMP-Grafiken\n"
        "   or: %s -t             Run tests and exit\n"
        "   or: %s -h             Show help message and exit\n";

const char* help_msg =
        "Positional arguments:\n"
        "Optional arguments:\n"
        "  -V X   die Implementierung, die verwendet werden soll.V 0 Ihre Hauptimplementierung verwendet werden.\n"
        "  -B X   die Laufzeit der angegebenen Implementierung gemessen und ausgegeben.\n"
        "  -a <file> die umkompressed Datei"
        "  <file> positional Argument: Eingabedatei.\n"
        "  -o <file> Ausgabedatei\n"
        "  -h(-help)     Show help message (this text) and exit\n";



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
//    uint8_t counter = 0;
//    uint8_t color = 0;
//    size_t img_length = 0;
//    for(size_t i = 0; i < len-1; i+=2) {
//       counter = rle_data[i];
//       color = rle_data[i+1];
//       for(size_t j = 0; j < counter; j++){
//           img[img_length] = color;
//           img_length++;
//       }
//   }
}

//Vergleichsimplementierung
void bmp_rld_v1(const uint8_t* rle_data, size_t len,size_t width, size_t height,uint8_t* img)
{
//    size_t currentPos = 0;
//    size_t rlePos = 0;
//    while(currentPos < width * height) {
//        uint8_t count = rle_data[rlePos++];
//        if(count != 0){
//            uint8_t pixel = rle_data[rlePos++];
//            for(size_t i = 0; i < count;i++){
//                img[currentPos++]=pixel;
//            }
//        }else{
//            count = rle_data[rlePos++];
//            for(size_t i = 0; i < count;i++){
//                img[currentPos++] = rle_data[rlePos++];
//            }
//        }
//    }
}

void run_test(){

}

int performance(){

}

int run_performance_tests(){

}


int is_regular_file(FILE* stream, char* name){
    return 1;
}

int main(int argc,char** argv) {
    //BMP-Datei einlesen
    //Rahmenprogramm muss etwaige Randfaelle korrekt abfangen
    //und im Falle eines Fehlers mit einer aussagekraftigen Fehlermeldung auf stderr
    //und einer kurzen Erlaeuterung zur Benutzung terminieren sollte
    const char* inputFIlename = "lena_8bpp_rle_compressed.bmp";
    const char* outputFilename = "output.bmp";



    int opt;
    char* progname = argv[0];
    int should_measure_time = 0;
    long implementation = 0;
    long iteration = 1;
    char* output = NULL;
    struct option help = {.name = "help",.has_arg=NULL,.val = 'h'};
    struct option long_options[1] = {help};
    while((opt = getopt_long(argc,argv,"V:B:o:htp",long_options,NULL)) != -1){
        switch (opt) {

            case 'B':
                should_measure_time = 1;
                if(optarg){
                    long arg = strtol(optarg,NULL,10);
                    if(arg > 1 && arg <= 1000){
                        iteration = arg;
                    } else {
                        fprintf(stderr,"Erroe:Invalid Iteration number");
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
            case 'V':
                ;
                long imp = strtol(optarg,NULL,10);
                if(imp < 0 || imp > 1){
                    fprintf(stderr,"Error: invalid implementation\n");
                    print_usage(progname);
                    return EXIT_FAILURE;
                }
                implementation = imp;
                break;
            default:
                print_usage(progname);
                return EXIT_FAILURE;
        }
    }
//    if(should_measure_time){
//
//    }else{
//
//    }
//    if(output){
//        FILE* output_file = fopen(output,"w");
//        if(!output_file){
//
//        }
//    }
//    uint8_t* img;
//    //black 0; red 32; green 64;blue 128; white 255;
//    const uint8_t* rle_data0 = {1,0,1,32,2,64,
//                                2, 128,1,255,1,0,
//                                1,0,2,255,1,128,
//                                2,32,1,128,1,32};
//    bmp_rld(rle_data0,24,4,4,img);
//    printf("%d",img);
    return 0;
}
