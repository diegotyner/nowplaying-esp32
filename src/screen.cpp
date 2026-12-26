#include "screen.h"
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>

constexpr uint8_t OLED_ADDR = 0x3C;
constexpr int TEXT_X = 66;    // text starts right of the cover
constexpr int TEXT_COLS = 10; // characters that fit beside it

static Adafruit_SSD1306 display(128, 64, &Wire, -1);

bool screenBegin() {
  Wire.begin(21, 22); // SDA, SCL
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR))
    return false;
  display.setTextColor(SSD1306_WHITE);
  return true;
}

// ---------- Screen ----------
void drawMessage(const char *msg) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextWrap(true);
  display.setCursor(0, 0);
  display.println(msg);
  display.display();
}

// Simple version: each pixel is fully on or off
static void drawCover(const uint8_t *cover) {
  for (int y = 0; y < COVER; y++)
    for (int x = 0; x < COVER; x++)
      if (cover[y * COVER + x] > 127)
        display.drawPixel(x, y, SSD1306_WHITE);
}

// Prints text beside the cover, breaking at spaces. Returns the next free y.
static int drawColumn(const String &text, int y, int maxLines) {
  const int len = text.length();
  int start = 0;
  for (int line = 0; line < maxLines && start < len; line++) {
    int end = min(start + TEXT_COLS, len);
    if (end < len) {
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

void drawTrack(const Track &track, const uint8_t *cover) {
  if (!track.playing) {
    drawMessage("Nothing playing");
    return;
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextWrap(false);

  if (cover) {
    drawCover(cover);
    int y = drawColumn(track.artist, 0, 2);
    drawColumn(track.title, y + 4, 4);
  } else {
    display.setCursor(0, 0);
    display.print(track.artist);
    display.setTextSize(2);
    display.setTextWrap(true);
    display.setCursor(0, 16);
    display.print(track.title);
  }
  display.display();
}
