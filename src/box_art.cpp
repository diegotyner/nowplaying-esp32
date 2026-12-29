#include "box_art.h"
#include "track.h"
#include <Arduino.h>
#include <cstdlib>

static const uint16_t NOTE[16] = {
    0x0000, 0x0FFE, 0x0FFE, 0x0FFE, 0x0C06, 0x0C06, 0x0C06, 0x0C06,
    0x0C06, 0x0C06, 0x0C06, 0x3C1E, 0x7C3E, 0x7C3E, 0x381C, 0x0000,
};

void drawSpinner(uint8_t *pixels) {
  float cycle =
      (millis() % 1000) / 1000.0f * TWO_PI; // fraction of progress. 0-2pi
  // circle centered on 31-32 ?
  for (int r = 0; r < COVER; r++) {
    for (int c = 0; c < COVER; c++) {
      int radiusSquared = ((r - 32) * (r - 32) + (c - 32) * (c - 32));
      bool on_radius = (11 * 11 < radiusSquared) && (radiusSquared < 15 * 15);
      if (!on_radius)
        continue; // already colored black by memset

      // purposely rounded UP. gives range of 0-2pi
      float angle = atan2f(r - 32, c - 32) + 3.1416f;
      float diff = std::abs(angle - cycle);
      if (diff > PI)
        diff = TWO_PI - diff; // take the short way around the circle
      pixels[r * COVER + c] = diff <= 0.3; // 0.3 of a pi half is lit. ~10%
    }
  }
}

void drawNote(uint8_t *pixels) {
  constexpr int SCALE = 2;
  constexpr int SIZE = 16 * SCALE;
  constexpr int OFFSET = (COVER - SIZE) / 2;
  for (int y = 0; y < SIZE; y++)
    for (int x = 0; x < SIZE; x++)
      pixels[(y + OFFSET) * COVER + (x + OFFSET)] =
          (NOTE[y / SCALE] >> (15 - x / SCALE)) & 1;
}
