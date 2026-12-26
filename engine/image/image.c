#include "stk_image.h"

#include <stdlib.h>
#include <string.h>
#include <SDL_error.h>
#include <SDL_surface.h>

/* Copies the pixels out of SDL's own image type, so users of StkImage do not need SDL. */
static bool copy_pixels(StkImage *image, const SDL_Surface *surface)
{
    size_t row_size = (size_t)surface->w * 4;

    image->pixels = malloc(row_size * (size_t)surface->h);
    if (image->pixels == NULL) {
        return false;
    }
    image->width = surface->w;
    image->height = surface->h;

    /* SDL may leave unused bytes at the end of each row, so rows are copied one at a time. */
    for (int row = 0; row < surface->h; row++) {
        const unsigned char *source = (const unsigned char *)surface->pixels + (size_t)row * (size_t)surface->pitch;
        memcpy(image->pixels + (size_t)row * row_size, source, row_size);
    }
    return true;
}

bool stk_image_load_bmp(StkImage *image, const char *path, StkError *error)
{
    *image = (StkImage){ 0 };

    /* Opened separately from reading, so a missing file gives a clear message. */
    SDL_RWops *file = SDL_RWFromFile(path, "rb");
    if (file == NULL) {
        stk_error_set(error, "Could not open the image %s", path);
        return false;
    }
    SDL_Surface *file_surface = SDL_LoadBMP_RW(file, 1); /* 1 means it also closes the file. */
    if (file_surface == NULL) {
        stk_error_set(error, "Could not load the image %s: %s", path, SDL_GetError());
        return false;
    }

    /* Whatever the file uses, convert it to four bytes per pixel. */
    SDL_Surface *surface = SDL_ConvertSurfaceFormat(file_surface, SDL_PIXELFORMAT_RGBA32, 0);
    SDL_FreeSurface(file_surface);
    if (surface == NULL) {
        stk_error_set(error, "Could not convert the image %s: %s", path, SDL_GetError());
        return false;
    }

    bool copied = copy_pixels(image, surface);
    SDL_FreeSurface(surface);
    if (!copied) {
        stk_error_set(error, "Not enough memory for the image %s", path);
    }
    return copied;
}

void stk_image_free(StkImage *image)
{
    free(image->pixels);
    *image = (StkImage){ 0 };
}
