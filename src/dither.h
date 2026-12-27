// dither.h
#pragma once
#include <cstdint>

// All of these share one signature, so they can be swapped freely.
// gray: w*h brightness values (0-255)
// out:  w*h results, 1 = pixel on, 0 = off
extern "C" {
void dither_threshold(const uint8_t *gray, uint8_t *out, int w, int h);
void dither_otsu(const uint8_t *gray, uint8_t *out, int w, int h);
void dither_bayer4(const uint8_t *gray, uint8_t *out, int w, int h);
void dither_bayer(const uint8_t *gray, uint8_t *out, int w,
                  int h); // defaults to 8
void dither_floyd(const uint8_t *gray, uint8_t *out, int w, int h);
void dither_atkinson(const uint8_t *gray, uint8_t *out, int w, int h);
}
