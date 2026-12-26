#pragma once
#include "track.h"

bool screenBegin();
void drawMessage(const char *msg);

// pixels: COVER*COVER values, 1 = on, 0 = off. nullptr = no cover
void drawTrack(const Track &track, const uint8_t *pixels);
