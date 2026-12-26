#include "now_playing.h"
#include "net.h"
#include "secrets.h"
#include <ArduinoJson.h>

// Returns false if the request or parsing failed
bool getNowPlaying(Track &out) {
  String body = fetchBody(String("https://api.listenbrainz.org/1/user/") +
                          LB_USER + "/playing-now");
  if (body.isEmpty())
    return false;

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, body);
  if (err) {
    Serial.printf("JSON error: %s\n", err.c_str());
    return false;
  }

  out = Track{};
  JsonArray listens = doc["payload"]["listens"];
  if (listens.size() == 0)
    return true; // worked, nothing playing

  JsonObject meta = listens[0]["track_metadata"];
  out.playing = true;
  out.title = meta["track_name"] | "Unknown title";
  out.artist = meta["artist_name"] | "Unknown artist";
  return true;
}
