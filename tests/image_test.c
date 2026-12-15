#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "image.h"

int main(int argc , char *argv[]){

    if (argc != 2){
        printf("usage: ./image_test <image_path>\n");
        return 1;
    }

    FILE *input = fopen(argv[1] , "rb");
    
    if (input == NULL){
         perror("failed to open image");
        return 1;
    }

    fseek(input , 0 , SEEK_END);
    long file_size = ftell(input);
    rewind(input);

    if (file_size <= 0){
        printf("invalid file size\n");
        fclose(input);
        return 1;
    }

    unsigned char *buffer = malloc((size_t)file_size);

     if (buffer == NULL) {
        perror("memory allocation failed");
        fclose(input);
        return 1;
    }

    size_t bytes_read = fread(buffer , 1 , (size_t)file_size , input);

    fclose(input);

    if (bytes_read != (size_t)file_size){
        printf("failed to read complete file...\n");
        free(buffer);
        return 1;
    }

    int res = convert_to_grayscale(
        buffer , bytes_read , "output/gray_version.png"
    );

    free(buffer);

    return res == 0 ? 0 : 1;


    // compilation command : gcc -I. image.c tests/image_test.c -o tests/image_test -lm
    // ./tests/image_test ./test_samples/reze.jpg

}