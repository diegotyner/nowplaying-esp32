#include "box_art.h"
#include "dither.h"
#include "net.h"
#include "screen.h"
#include "song_state.h"
#include "track.h"
#include <Arduino.h>
#include <cstdint>
#include <cstring>

constexpr int BUTTON_PIN = 4;         // GPIO4 pin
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
static SongState stateCopy;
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
  startFetchTask();
}

static void drawCoverAndTrack() {
  if (hasCover) {
    DITHERS[algo].run(stateCopy.gray, pixels, COVER, COVER);
  } else {
    memset(pixels, 0, sizeof(pixels));
    if (stateCopy.cover == CoverState::Loading) {
      drawSpinner(pixels); // loading spinner
    } else {               // no cover available
      drawNote(pixels);    // fallback, basic musicnote
    }
  }
  drawTrack(stateCopy.track, pixels);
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
  if (buttonPressed() && hasCover) {
    algo = (algo + 1) % DITHER_COUNT;
    Serial.println(DITHERS[algo].name);
    drawCoverAndTrack();
  }

  // State copy gets read with lock, and copied if new
  bool updateAvailable = copyIfNew(stateCopy);
  if (updateAvailable || stateCopy.cover == CoverState::Loading) {
    String song = stateCopy.track.artist + "|" + stateCopy.track.title;
    hasCover = stateCopy.cover == CoverState::Ready;
    if (updateAvailable) {
      Serial.printf("[loop] %s (cover: %s)\n", song.c_str(),
                    hasCover ? "yes" : "no");
    }
    drawCoverAndTrack();
  }
  delay(10);
}
