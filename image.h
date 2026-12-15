#ifndef IMAGE_H
#define IMAGE_H
#include <stddef.h>

int convert_to_grayscale(
    const unsigned char *image_data,
    size_t image_size,
    const char *output_path
);

#endif

