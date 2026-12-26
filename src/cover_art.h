// cover_art.h
#pragma once
#include "track.h"
#include <cstdint>

// gray must hold COVER * COVER bytes
bool fetchCover(const Track &track, uint8_t *gray);
