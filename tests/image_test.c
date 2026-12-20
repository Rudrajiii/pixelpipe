#include <stdio.h>
#include <stdlib.h>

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

    unsigned char *encoded_data_of_processed_image = NULL;
    size_t processed_image_size = 0;

    int res = convert_to_grayscale(
        buffer , bytes_read , &encoded_data_of_processed_image , &processed_image_size
    );

    free(buffer);

    if(res != 0){
        printf("image processing failed...\n");
        return 1;
    }

    // save the returned png buffer
    FILE *output = fopen("output/grayscale_prod_test_img.jpg" , "wb");

    if(output == NULL){
        perror("failed to create output image...");
        free(encoded_data_of_processed_image);
        return 1;
    }

    size_t bytes_written = fwrite(
        encoded_data_of_processed_image , 1 , processed_image_size , output
    );

    fclose(output);
    free(encoded_data_of_processed_image);

    if (bytes_written != processed_image_size){
        printf("failed to write complete output image...\n");
        return 1;
    }

    printf("grayscale image saved...\n");

    return 0;


    // compilation command : gcc -I. image.c tests/image_test.c -o tests/image_test -lm
    // ./tests/image_test ./test_samples/reze.jpg

}