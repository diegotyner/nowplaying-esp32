#include "dither.h"
#include <cstdio>

int main() {
  const uint8_t gray[6] = {10, 10, 20, 20, 20, 200};
  uint8_t out[6];
  dither_otsu(gray, out, 6, 1);
  for (int v : out)
    printf("%d ", v);
  printf("\n"); // expect: 0 0 0 0 0 1
}
