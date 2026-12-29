#include "song_state.h"
#include "cover_art.h"
#include "now_playing.h"
#include <Arduino.h>
#include <cstring>

constexpr uint32_t POLL_MS = 10000;
static uint8_t download_buf[COVER * COVER]; // cover buf for fetch worker

struct SharedState {
  SongState data;
  SemaphoreHandle_t lock;
};
static SharedState shared;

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
            memcpy(shared.data.gray, download_buf, sizeof(download_buf));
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

void startFetchTask() {
  shared.lock = xSemaphoreCreateMutex();
  xTaskCreate(fetchTask, "fetch", 12288, nullptr, 1, nullptr);
}

// Copies the shared state if it changed. Returns true if there's something new.
bool copyIfNew(SongState &mine) {
  xSemaphoreTake(shared.lock, portMAX_DELAY);
  bool isNew = shared.data.updateCount != mine.updateCount;
  if (isNew)
    mine = shared.data;
  xSemaphoreGive(shared.lock);
  return isNew;
}
