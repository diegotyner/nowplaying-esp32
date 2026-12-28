#include "cover_art.h"
#include "dither.h"
#include "net.h"
#include "now_playing.h"
#include "screen.h"
#include <Arduino.h>

constexpr int BUTTON_PIN = 0; // BOOT button
constexpr uint32_t POLL_MS = 10000;
static uint8_t gray[COVER * COVER];   // cover brightness, 0-255
static uint8_t pixels[COVER * COVER]; // dithered cover, 1 = on, 0 = off

struct Dither {
  const char *name;
  void (*run)(const uint8_t *, uint8_t *, int, int);
};
static const Dither DITHERS[] = {
    {"atkinson", dither_atkinson},
    {"floyd", dither_floyd},
    {"bayer", dither_bayer},
    {"otsu", dither_otsu},
};
constexpr int DITHER_COUNT = sizeof(DITHERS) / sizeof(DITHERS[0]);

static int algo = 0;
static Track shown; // what's on screen now
static bool hasCover = false;

void setup() {
  Serial.begin(115200);
  if (!screenBegin()) {
    Serial.println("Couldn't allocate screen buffer");
    while (true)
      delay(1000);
  }
  drawMessage("Connecting to Wi-Fi");
  connectWifi();
  drawMessage("Connected");
  pinMode(BUTTON_PIN, INPUT_PULLUP);
}

static void drawCoverAndTrack() {
  // Declared globally
  if (hasCover)
    DITHERS[algo].run(gray, pixels, COVER, COVER);
  drawTrack(shown, hasCover ? pixels : nullptr);
}

static bool buttonPressed() {
  static bool wasDown = false;
  static uint32_t lastChange = 0;
  bool down = digitalRead(BUTTON_PIN) == LOW;
  if (down == wasDown || millis() - lastChange < 50)
    return false;
  lastChange = millis();
  wasDown = down;
  return down;
}

void loop() {
  static uint32_t lastPoll = 0;
  static String lastSong;

  if (buttonPressed() && hasCover) {
    algo = (algo + 1) % DITHER_COUNT;
    Serial.println(DITHERS[algo].name);
    drawCoverAndTrack();
  }

  // lastPoll==0 is a proxy for the first run
  if (lastPoll != 0 && millis() - lastPoll < POLL_MS)
    return;
  lastPoll = millis();

  // Shown gets passed by reference
  if (!getNowPlaying(shown)) {
    Serial.println("Fetch failed, keeping last screen");
    return;
  }

  String song = shown.artist + "|" + shown.title;
  if (song == lastSong)
    return; // same song, nothing to redraw
  lastSong = song;

  hasCover = shown.playing && fetchCover(shown, gray);
  Serial.printf("%s (cover: %s)\n", song.c_str(), hasCover ? "yes" : "no");
  drawCoverAndTrack();
}
