#include "cover_art.h"
#include "dither.h"
#include "net.h"
#include "now_playing.h"
#include "screen.h"
#include "track.h"
#include <Arduino.h>
#include <cstdint>
#include <cstring>

constexpr int BUTTON_PIN = 4; // GPIO4 pin
constexpr uint32_t POLL_MS = 10000;
static uint8_t download_buf[COVER * COVER]; // cover buf for fetch worker
static uint8_t pixels[COVER * COVER];       // dithered cover, 1 = on, 0 = off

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

enum class CoverState { None, Loading, Ready };
struct SongState {
  uint32_t updateCount = 0; // update once on song fetch, again on cover fetch
  Track track;
  CoverState cover = CoverState::None;
  uint8_t gray[COVER * COVER];
};
struct SharedState {
  SongState data;
  SemaphoreHandle_t lock;
};
static SharedState shared;

static int algo = 0;
static SongState stateCopy;
static bool hasCover = false;

static void fetchTask(void *) {
  String lastSongHash;

  for (;;) {
    Track fresh;
    // fresh gets passed by reference
    if (getNowPlaying(fresh)) { // Blocking
      String songHash = fresh.artist + "|" + fresh.title;
      // exec on song change
      if (songHash != lastSongHash) {
        // need lock to mutate data (string read nonatomic)
        xSemaphoreTake(shared.lock, portMAX_DELAY);
        shared.data.track = fresh;
        shared.data.updateCount++;
        shared.data.cover =
            (fresh.playing) ? CoverState::Loading : CoverState::None;
        xSemaphoreGive(shared.lock);
        lastSongHash = songHash;

        if (fresh.playing) { // if we could potentially find a cover
          uint32_t coverFetchStart = millis();
          bool gotCover = fetchCover(fresh, download_buf); // blocking
          Serial.printf("[fetch] cover %s in %lu ms\n",
                        gotCover ? "ok" : "failed",
                        (unsigned long)(millis() - coverFetchStart));
          xSemaphoreTake(shared.lock, portMAX_DELAY);
          if (gotCover) {
            memcpy(shared.data.gray, download_buf,
                   COVER * COVER * sizeof(uint8_t));
          }
          shared.data.cover = (gotCover) ? CoverState::Ready : CoverState::None;
          shared.data.updateCount++;
          xSemaphoreGive(shared.lock);
        }
      }
    } else {
      Serial.println("[fetch] Fetch failed, waiting for next poll");
      // Add a failure graphic?
    }

    // this version will end up taking poll+fetch ms though. next ver should
    // account for fetch lag
    Serial.printf("[fetch] stack left: %u bytes, heap: %u\n",
                  (unsigned)uxTaskGetStackHighWaterMark(nullptr),
                  (unsigned)ESP.getFreeHeap());
    vTaskDelay(pdMS_TO_TICKS(POLL_MS));
  }
}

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
  shared.lock = xSemaphoreCreateMutex();
  xTaskCreate(fetchTask, "fetch", 12288, nullptr, 1, nullptr);
}

static void drawCoverAndTrack() {
  // Declared globally
  if (hasCover)
    DITHERS[algo].run(stateCopy.gray, pixels, COVER, COVER);
  drawTrack(stateCopy.track, hasCover ? pixels : nullptr);
}

static bool buttonPressed() {
  static bool wasDown = false;
  static uint32_t lastChange = 0;
  bool down = digitalRead(BUTTON_PIN) == LOW;
  if (down == wasDown || millis() - lastChange < 50)
    return false;
  lastChange = millis();
  wasDown = down;
  if (down)
    Serial.println("[loop] button pressed");
  return down;
}

// Copies the shared state if it changed. Returns true if there's something new.
static bool copyIfNew(SongState &mine) {
  xSemaphoreTake(shared.lock, portMAX_DELAY);
  bool isNew = shared.data.updateCount != mine.updateCount;
  if (isNew)
    mine = shared.data;
  xSemaphoreGive(shared.lock);
  return isNew;
}

void loop() {
  if (buttonPressed() && hasCover) {
    algo = (algo + 1) % DITHER_COUNT;
    Serial.println(DITHERS[algo].name);
    drawCoverAndTrack();
  }

  // State copy gets read with lock, and copied if new
  if (copyIfNew(stateCopy)) {
    String song = stateCopy.track.artist + "|" + stateCopy.track.title;
    hasCover = stateCopy.cover == CoverState::Ready;
    Serial.printf("[loop] %s (cover: %s)\n", song.c_str(),
                  hasCover ? "yes" : "no");

    drawCoverAndTrack();
  }
  delay(10);
}
