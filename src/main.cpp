#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <TJpg_Decoder.h>
#include <vector>
#include "secrets.h"

constexpr uint8_t OLED_ADDR = 0x3C;
constexpr uint32_t POLL_MS = 10000;
constexpr int COVER = 64;     // cover width and height
constexpr int TEXT_X = 66;    // text starts right of the cover
constexpr int TEXT_COLS = 10; // characters that fit beside it

Adafruit_SSD1306 display(128, 64, &Wire, -1);
uint8_t gray[COVER][COVER]; // cover brightness, 0-255

struct Track
{
  bool playing = false;
  String title;
  String artist;
};

// ---------- Screen ----------

void drawMessage(const char *msg)
{
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextWrap(true);
  display.setCursor(0, 0);
  display.println(msg);
  display.display();
}

// Simple version: each pixel is fully on or off
void drawCover()
{
  for (int y = 0; y < COVER; y++)
    for (int x = 0; x < COVER; x++)
      if (gray[y][x] > 127)
        display.drawPixel(x, y, SSD1306_WHITE);
}

// Prints text beside the cover, breaking at spaces. Returns the next free y.
int drawColumn(const String &text, int y, int maxLines)
{
  const int len = text.length();
  int start = 0;
  for (int line = 0; line < maxLines && start < len; line++)
  {
    int end = min(start + TEXT_COLS, len);
    if (end < len)
    {
      int space = text.lastIndexOf(' ', end);
      if (space > start)
        end = space;
    }
    display.setCursor(TEXT_X, y);
    display.print(text.substring(start, end));
    y += 9;
    start = end;
    while (start < len && text[start] == ' ')
      start++;
  }
  return y;
}

void drawTrack(const Track &track, bool hasCover)
{
  if (!track.playing)
  {
    drawMessage("Nothing playing");
    return;
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextWrap(false);

  if (hasCover)
  {
    drawCover();
    int y = drawColumn(track.artist, 0, 2);
    drawColumn(track.title, y + 4, 4);
  }
  else
  {
    display.setCursor(0, 0);
    display.print(track.artist);
    display.setTextSize(2);
    display.setTextWrap(true);
    display.setCursor(0, 16);
    display.print(track.title);
  }
  display.display();
}

// ---------- Network ----------

void connectWifi()
{
  drawMessage("Connecting to Wi-Fi");
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected: " + WiFi.localIP().toString());
}

// Returns the response body, or "" on failure
String fetchBody(const String &url)
{
  WiFiClientSecure client;
  client.setInsecure(); // TEMPORARY: doesn't verify the server
  HTTPClient http;
  http.begin(client, url);
  int status = http.GET();
  String body;
  if (status == 200)
    body = http.getString();
  else
    Serial.printf("HTTP status: %d\n", status);
  http.end();
  return body;
}

// Returns false if the request or parsing failed
bool getNowPlaying(Track &out)
{
  String body = fetchBody(String("https://api.listenbrainz.org/1/user/") + LB_USER + "/playing-now");
  if (body.isEmpty())
    return false;

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, body);
  if (err)
  {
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

// ---------- Cover art ----------

// The decoder calls this with small blocks of RGB565 pixels
bool onJpegBlock(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t *px)
{
  for (int row = 0; row < h; row++)
  {
    for (int col = 0; col < w; col++)
    {
      if (y + row >= COVER || x + col >= COVER)
        continue;
      uint16_t c = px[row * w + col];
      int r = (c >> 11) * 255 / 31;
      int g = ((c >> 5) & 0x3F) * 255 / 63;
      int b = (c & 0x1F) * 255 / 31;
      gray[y + row][x + col] = (r * 77 + g * 150 + b * 29) >> 8;
    }
  }
  return true;
}

String urlEncode(const String &s)
{
  String out;
  char hex[4];
  for (size_t i = 0; i < s.length(); i++)
  {
    uint8_t c = s[i];
    if (isalnum(c))
    {
      out += (char)c;
    }
    else
    {
      snprintf(hex, sizeof(hex), "%%%02X", c);
      out += hex;
    }
  }
  return out;
}

// Finds the cover on iTunes and decodes it into gray[][]
bool fetchCover(const Track &track)
{
  String body = fetchBody(String("https://itunes.apple.com/search?entity=song&limit=1&term=") +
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
  if (http.GET() == 200)
  {
    int len = http.getSize();
    if (len > 0 && len < 20000)
    {
      std::vector<uint8_t> jpg(len);
      size_t got = http.getStreamPtr()->readBytes(jpg.data(), len);
      if (got == jpg.size())
      {
        memset(gray, 0, sizeof(gray));
        ok = TJpgDec.drawJpg(0, 0, jpg.data(), jpg.size()) == JDR_OK;
      }
    }
  }
  http.end();
  return ok;
}

// ---------- Main ----------

void setup()
{
  Serial.begin(115200);
  Wire.begin(21, 22); // SDA, SCL
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR))
  {
    Serial.println("Couldn't allocate screen buffer");
    while (true)
      delay(1000);
  }
  display.setTextColor(SSD1306_WHITE);
  TJpgDec.setCallback(onJpegBlock);
  connectWifi();
}

void loop()
{
  static uint32_t lastPoll = 0;
  static bool first = true;
  static String lastSong;

  if (!first && millis() - lastPoll < POLL_MS)
    return;
  lastPoll = millis();

  Track track;
  if (!getNowPlaying(track))
  {
    Serial.println("Fetch failed, keeping last screen");
    return;
  }

  String song = track.artist + "|" + track.title;
  if (!first && song == lastSong)
    return; // same song, nothing to redraw
  first = false;
  lastSong = song;

  bool hasCover = track.playing && fetchCover(track);
  Serial.printf("%s (cover: %s)\n", song.c_str(), hasCover ? "yes" : "no");
  drawTrack(track, hasCover);
}