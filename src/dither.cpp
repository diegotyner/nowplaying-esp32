// Standard C++ only (no Arduino.h): this also builds on the PC for tools/.
#include "dither.h"
#include <cstring>
#include <vector>

int GRAYSCALE_VALS = 256;

// Simple version: each pixel is fully on or off. Naive threshold.
void dither_threshold(const uint8_t *gray, uint8_t *out, int w, int h) {
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++)
      out[y * w + x] = gray[y * w + x] > 127;
}

// Like dither_threshold, but picks the cutoff from the image's histogram
// Fantastic guide here:
// http://www.labbookpages.co.uk/software/imgProc/otsuThreshold.html
void dither_otsu(const uint8_t *gray, uint8_t *out, int w, int h) {
  std::vector<int> histogram(GRAYSCALE_VALS, 0);

  // neighbors irrelevant, so we just iterate thru entire thing
  int TOTAL_PIX = w * h;
  for (int i = 0; i < TOTAL_PIX; i++)
    histogram[gray[i]]++;

  // since our image is so small we can safely use int
  int totsum = 0;
  for (int v = 0; v < GRAYSCALE_VALS; v++)
    totsum += v * histogram[v];

  int sumb = 0;
  int wb = 0;              // weight fore/back ground
  float best_btwn_var = 0; // we want to maximize between class variance
  int best_t = 0;

  for (int t = 0; t < GRAYSCALE_VALS; t++) { // all possible thresholds
    wb += histogram[t];
    if (wb == 0)
      continue;

    int wf = TOTAL_PIX - wb; // mutually exclusive
    if (wf == 0)
      break;

    sumb += (float)(t * histogram[t]);
    // Mean fore/back ground
    float mb = (float)sumb / wb;
    float mf = (float)(totsum - sumb) / wf;
    float varbtwn = (float)wb * (float)wf * (mb - mf) * (mb - mf);
    if (varbtwn > best_btwn_var) {
      best_btwn_var = varbtwn;
      best_t = t;
    }
  }

  for (int i = 0; i < TOTAL_PIX; i++)
    out[i] = (gray[i] > best_t) ? 1 : 0;
}

void dither_bayer(const uint8_t *gray, uint8_t *out, int w, int h) {
  // TODO
  (void)gray;
  memset(out, 0, w * h);
}

void dither_floyd(const uint8_t *gray, uint8_t *out, int w, int h) {
  // TODO
  (void)gray;
  memset(out, 0, w * h);
}

void dither_atkinson(const uint8_t *gray, uint8_t *out, int w, int h) {
  // TODO
  (void)gray;
  memset(out, 0, w * h);
}
