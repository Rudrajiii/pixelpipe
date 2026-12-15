#include <stdio.h>
#include <stdint.h>
#include <limits.h>

#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb/stb_image_write.h>

#include "image.h"

#define MAX_IMAGE_PIXELS 20000000

int convert_to_grayscale(
    const unsigned char *image_data,
    size_t image_size,
    const char *output_path
){

    // stb_image accepts input size as int so check...
    if(image_data == NULL || output_path == NULL ||
       image_size == 0 || image_size > INT_MAX){
            fprintf(stderr , "invalid image...\n");
            return -1;
       }

    int w , h , original_channels;

    // decode the image bytes into rgb pixels
    // always free this from mem in error / at end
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
        unsigned char gray = (unsigned char)(
            (299 * r + 587 * g + 114 * b + 500) / 1000 
        );

        pixels[index] = gray;
        pixels[index + 1] = gray;
        pixels[index + 2] = gray;


    }

    printf("grayscale processing done...\n");

    // now encode the rgb pixels into a png image...
    int result = stbi_write_png(
        output_path,
        w,
        h,
        3,
        pixels,
        w * 3
    );

    stbi_image_free(pixels);

    if(result == 0){
        fprintf(stderr , "failed to write image\n");
        return -1;
    }

    printf("image processing completed...\n");
    return 0;




};