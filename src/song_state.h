#pragma once
#include "track.h"
#include <cstdint>

enum class CoverState { None, Loading, Ready };
struct SongState {
  uint32_t updateCount = 0; // update once on song fetch, again on cover fetch
  Track track;
  CoverState cover = CoverState::None;
  uint8_t gray[COVER * COVER];
};

void startFetchTask();
bool copyIfNew(SongState &mine);
