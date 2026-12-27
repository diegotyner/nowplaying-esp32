#include "cover_art.h"
#include "dither.h"
#include "net.h"
#include "now_playing.h"
#include "screen.h"
#include <Arduino.h>

constexpr uint32_t POLL_MS = 10000;
static uint8_t gray[COVER * COVER];   // cover brightness, 0-255
static uint8_t pixels[COVER * COVER]; // dithered cover, 1 = on, 0 = off

void setup() {
  Serial.begin(115200);
  if (!screenBegin()) {
    Serial.println("Couldn't allocate screen buffer");
    while (true)
      delay(1000);
  }
  drawMessage("Connecting to Wi-Fi");
  connectWifi();
}

void loop() {
  static uint32_t lastPoll = 0;
  static bool first = true;
  static String lastSong;

  if (!first && millis() - lastPoll < POLL_MS)
    return;
  lastPoll = millis();

  Track track;
  if (!getNowPlaying(track)) {
    Serial.println("Fetch failed, keeping last screen");
    return;
  }

  String song = track.artist + "|" + track.title;
  if (!first && song == lastSong)
    return; // same song, nothing to redraw
  first = false;
  lastSong = song;

  bool hasCover = track.playing && fetchCover(track, gray);
  Serial.printf("%s (cover: %s)\n", song.c_str(), hasCover ? "yes" : "no");
  if (hasCover)
    // dithering algorithm. dither.h has additional options.
    dither_floyd(gray, pixels, COVER, COVER);
  drawTrack(track, hasCover ? pixels : nullptr);
}
