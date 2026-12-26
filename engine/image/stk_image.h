#ifndef STK_IMAGE_H
#define STK_IMAGE_H

#include <stdbool.h>
#include "stk_error.h"

/* A picture in normal memory: red, green, blue and alpha bytes for each pixel, with the top row first. */
typedef struct StkImage {
    unsigned char *pixels; /* Owned here, freed by stk_image_free. */
    int width;
    int height;
} StkImage;

/* Gives the reason and returns false if it fails, leaving nothing to free. */
bool stk_image_load_bmp(StkImage *image, const char *path, StkError *error);

void stk_image_free(StkImage *image);

#endif
