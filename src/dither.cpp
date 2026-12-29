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

// Fantastic introduction to dithering here, speaks on most of the algorithm's
// listed here and more:
// https://tannerhelland.com/2012/12/28/dithering-eleven-algorithms-source-code.html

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

// Bayer uses a matrix of adjacent/relative thresholds to emulate greyscale
// using groups of pixels
void dither_bayer4(const uint8_t *gray, uint8_t *out, int w, int h) {
  static const uint8_t MATRIX_SIZE = 4;
  int BAYER4[MATRIX_SIZE][MATRIX_SIZE] = {{0, 128, 32, 160},
                                          {192, 64, 224, 96},
                                          {48, 176, 16, 144},
                                          {240, 112, 208, 80}};

  for (int r = 0; r < h; r++) {
    for (int c = 0; c < w; c++) {
      bool decision =
          gray[r * w + c] > BAYER4[r % MATRIX_SIZE][c % MATRIX_SIZE];
      out[r * w + c] = decision;
    }
  }
}
void dither_bayer(const uint8_t *gray, uint8_t *out, int w, int h) {
  static const uint8_t MATRIX_SIZE = 8;
  int BAYER8[MATRIX_SIZE][MATRIX_SIZE] = {
      {0, 128, 32, 160, 8, 136, 40, 168},
      {192, 64, 224, 96, 200, 72, 232, 104},
      {48, 176, 16, 144, 56, 184, 24, 152},
      {240, 112, 208, 80, 248, 120, 216, 88},
      {12, 140, 44, 172, 4, 132, 36, 164},
      {204, 76, 236, 108, 196, 68, 228, 100},
      {60, 188, 28, 156, 52, 180, 20, 148},
      {252, 124, 220, 92, 244, 116, 212, 84},
  };
  for (int r = 0; r < h; r++) {
    for (int c = 0; c < w; c++) {
      bool decision =
          gray[r * w + c] > BAYER8[r % MATRIX_SIZE][c % MATRIX_SIZE];
      out[r * w + c] = decision;
    }
  }
}

struct Spread {
  int dr, dc, weight;
};
static const Spread FLOYD[] = {
    {0, 1, 7},
    {1, -1, 3},
    {1, 0, 5},
    {1, 1, 1},
};

// An error propogation algorithm. Propogates errors to neighboring cells, and
// uses neighbors errors to decide whether the current cell should be
// above/below the threshold
void dither_floyd(const uint8_t *gray, uint8_t *out, int w, int h) {
  std::vector<int16_t> cur(w, 0);
  std::vector<int16_t> next(w, 0);

  for (int r = 0; r < h; r++) {
    for (int c = 0; c < w; c++) {
      int curval = gray[r * w + c] + cur[c];
      bool decision = curval > 127;
      // Find err: if it's white, error is val-255. Else, it's val-0
      int err = decision ? curval - 255 : curval;
      for (const Spread &s : FLOYD) {
        int new_c = c + s.dc;
        if (new_c < 0 || new_c >= w)
          continue;

        std::vector<int16_t> &row = (s.dr == 0) ? cur : next;
        row[new_c] += err * s.weight / 16;
      }
      out[r * w + c] = decision;
    }
    std::swap(cur, next);
    std::fill(next.begin(), next.end(), 0);
  }
}

// A less aggressive error propogation algorith. Often results in "washing out"
// blacks and whites instead of dotting them. I think it's my favorite for album
// covers
static const Spread ATKINSON[] = {
    {0, 1, 1}, {0, 2, 1}, {1, -1, 1}, {1, 0, 1}, {1, 1, 1}, {2, 0, 1},
};
void dither_atkinson(const uint8_t *gray, uint8_t *out, int w, int h) {
  std::vector<int16_t> cur(w, 0);
  std::vector<int16_t> next(w, 0);
  std::vector<int16_t> nextnext(w, 0);
  std::vector<int16_t> *rows[] = {&cur, &next, &nextnext};

  for (int r = 0; r < h; r++) {
    for (int c = 0; c < w; c++) {
      int curval = gray[r * w + c] + cur[c];
      bool decision = curval > 127;
      // Find err: if it's white, error is val-255. Else, it's val-0
      int err = decision ? curval - 255 : curval;
      for (const Spread &s : ATKINSON) {
        int new_c = c + s.dc;
        if (new_c < 0 || new_c >= w)
          continue;

        (*(rows[s.dr]))[new_c] += err / 8;
      }
      out[r * w + c] = decision;
    }
    std::swap(cur, next);
    std::swap(next, nextnext);
    std::fill(nextnext.begin(), nextnext.end(), 0);
  }
}
