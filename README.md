
# nowplaying-esp32

A desk display that shows the song I'm listening to, with its album cover on an ESP32 and a 0.96" OLED. Covers are reduced to 1-bit black and white for the display.

### Visualization of different algorithms

![Dithering comparison](assets/comparison.png)

---

### General Project Details 

Project generated with vscode's PlatformIO IDE extension.
Open folder as project, then:
- To upload code to ESP32, plug it in and click the `->` button on the bottom left ribbon ("PlatformIO: Upload") to compile and flash the code to the microcontroller
- To check logs: click the 'plug' on the bottom left ribbon (PlatformIO: Serial Monitor)
- Copy `include/secrets_public.h` to `include/secrets.h` and fill in your Wi-Fi details (2.4 GHz only) and ListenBrainz username

Circuit is described here: 
| From           | To                      |
| -------------- | ----------------------- |
| ESP32 GND      | Breadboard `-` rail     |
| OLED GND       | Breadboard `-` rail     |
| OLED VCC       | ESP32 3V3               |
| OLED SDA       | ESP32 GPIO 21 (D21)     |
| OLED SCL       | ESP32 GPIO 22 (D22)     |
| Button, leg A  | ESP32 GPIO 4 (D4)       |
| Button, leg B  | Breadboard `-` rail     |

> Be careful about plugging into the OLED display while powered, risks damaging display. Unplug power (ESP32) before making connections.


Files:
- dither : The files implementing different algorithms for turning a grayscale image to binary
- track.h : Small struct for defining data in current playing track
- net : Setting up wifi and making simple fetches
- now_playing : Fetching current playing song off ListenBrainz
- cover_art : fetch cover art off itunes and grayscale
- screen : controlling the OLED
