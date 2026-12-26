#pragma once
#include <Arduino.h>

constexpr int COVER = 64; // cover width and height

struct Track {
  bool playing = false;
  String title;
  String artist;
};
