#pragma once
#include "track.h"

bool screenBegin();
void drawMessage(const char *msg);
void drawTrack(const Track &track, const uint8_t *cover); // nullptr = no cover
