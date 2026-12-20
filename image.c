#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <limits.h>
#include <string.h>

#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb/stb_image_write.h>

#include "image.h"

#define MAX_IMAGE_PIXELS 20000000


// for storing dynamically growing png buffer
typedef struct {
    unsigned char *data;
    size_t current_buffer_size; // current buffer size
    int failed;
} MemoryBuffer;

static void write_to_memory(
    void *context,
    void *data_chunk,
    int chunk_size // incoming chunk size
){
    MemoryBuffer *output = (MemoryBuffer *)context;

    if(chunk_size <= 0 || output->failed){

        return;
    }

    // make sure size doesn't overflow
    if((size_t)chunk_size > SIZE_MAX - output->current_buffer_size) {
        output-> failed = 1;
        return;
    }

    size_t new_size = output->current_buffer_size + (size_t)chunk_size;
    unsigned char *new_data = realloc(output->data, new_size);


    if(new_data == NULL){
        output->failed = 1;
        return;
    }

    output->data = new_data;
    memcpy(output->data + output->current_buffer_size, data_chunk, (size_t)chunk_size);

    output->current_buffer_size = new_size;


}

int convert_to_grayscale(
    const unsigned char *image_data,
    size_t image_size,
    unsigned char **output_data,
    size_t *output_size
){

    // stb_image accepts input size as int so check...
    if(image_data == NULL || output_data == NULL ||
       output_size == NULL || image_size == 0 ||
       image_size > INT_MAX){
            fprintf(stderr , "invalid image...\n");
            return -1;
       }


    *output_data = NULL;
    *output_size = 0;

    int w , h , original_channels;

    // decode the image bytes into rgb pixels
    // always free this from mem in error / at prog end
    unsigned char *pixels = stbi_load_from_memory(
        image_data,
        (int)image_size,
        &w,
        &h,
        &original_channels,
        3
    );

    if (pixels == NULL){
        fprintf(stderr , "image decoding failed=%s...\n" ,
        stbi_failure_reason());
        return -1;
    }

    printf("image decoded...\n");
    printf("w=%d | h=%d | oc=%d\n" , w , h , original_channels);




    // validate dimensions & prevent excessive memory usage
    if  (w <= 0 || h <= 0 || w > INT_MAX / 3 || (size_t)w > SIZE_MAX / (size_t)h || (size_t)w * (size_t)h > MAX_IMAGE_PIXELS){
        fprintf(stderr , "image is too large...\n");
        stbi_image_free(pixels);
        return -1;
    }

    size_t total_pixels = (size_t)w * (size_t)h;

    // process each rgb pixels
    for(size_t i = 0 ; i < total_pixels ; i++){
        size_t index = i * 3;

        unsigned char r = pixels[index];
        unsigned char g = pixels[index + 1];
        unsigned char b = pixels[index + 2];

        // gray -> 0.299R + 0.587G + 0.114B
        // + 500 for getting the ceil value
        unsigned char gray = (unsigned char)(
            (299 * r + 587 * g + 114 * b + 500) / 1000 
        );

        pixels[index] = gray;
        pixels[index + 1] = gray;
        pixels[index + 2] = gray;


    }

    printf("grayscale processing done...\n");


    // initialize the output buffer
    // will be passing this as context
    // and our caller function will receive 
    // this context as func parameter
    MemoryBuffer output = {
        .data = NULL,
        .current_buffer_size = 0,
        .failed = 0
    };



    // now encode the rgb pixels into a png data in memory...
    int result = stbi_write_jpg_to_func(
        write_to_memory,
        &output,
        w,
        h,
        3,
        pixels,
        w * 3
    );


    stbi_image_free(pixels);

    if(result == 0 || output.failed || output.current_buffer_size == 0){
        fprintf(stderr , "failed to write image\n");
        free(output.data);
        return -1;
    }


    *output_data = output.data;
    *output_size = output.current_buffer_size;

    printf("png ecoded done...%zu bytes\n" , *output_size);
    return 0;




};