// cover_art.cpp
#include "cover_art.h"
#include "net.h" // fetchBody
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <TJpg_Decoder.h>
#include <WiFiClientSecure.h>
#include <vector>

// Where onJpegBlock writes. The decoder can't pass it extra arguments.
static uint8_t *target = nullptr;

// The decoder calls this with small blocks of RGB565 pixels
static bool onJpegBlock(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t *px) {
  for (int row = 0; row < h; row++) {
    for (int col = 0; col < w; col++) {
      if (y + row >= COVER || x + col >= COVER)
        continue;
      uint16_t c = px[row * w + col];
      int r = (c >> 11) * 255 / 31;
      int g = ((c >> 5) & 0x3F) * 255 / 63;
      int b = (c & 0x1F) * 255 / 31;
      target[(y + row) * COVER + (x + col)] = (r * 77 + g * 150 + b * 29) >> 8;
    }
  }
  return true;
}

static String urlEncode(const String &s) {
  String out;
  char hex[4];
  for (size_t i = 0; i < s.length(); i++) {
    uint8_t c = s[i];
    if (isalnum(c)) {
      out += (char)c;
    } else {
      snprintf(hex, sizeof(hex), "%%%02X", c);
      out += hex;
    }
  }
  return out;
}

// Finds the cover on iTunes and decodes it into gray
bool fetchCover(const Track &track, uint8_t *gray) {
  String body = fetchBody(
      String("https://itunes.apple.com/search?entity=song&limit=1&term=") +
      urlEncode(track.artist + " " + track.title));
  if (body.isEmpty())
    return false;

  JsonDocument doc;
  if (deserializeJson(doc, body))
    return false; // true means error
  String url = doc["results"][0]["artworkUrl100"] | "";
  if (url.isEmpty())
    return false;
  url.replace("100x100bb", "64x64bb");

  WiFiClientSecure client;
  client.setInsecure(); // TEMPORARY
  HTTPClient http;
  http.begin(client, url);
  bool ok = false;
  if (http.GET() == 200) {
    int len = http.getSize();
    if (len > 0 && len < 20000) {
      std::vector<uint8_t> jpg(len);
      size_t got = http.getStreamPtr()->readBytes(jpg.data(), len);
      if (got == jpg.size()) {
        memset(gray, 0, COVER * COVER);
        target = gray;
        TJpgDec.setCallback(onJpegBlock);
        ok = TJpgDec.drawJpg(0, 0, jpg.data(), jpg.size()) == JDR_OK;
      }
    }
  }
  http.end();
  return ok;
}
