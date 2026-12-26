
Project generated with vscode's PlatformIO IDE extension.
Open folder as project, then:
- To upload code to ESP32, plug it in and click the `->` button on the bottom left ribbon ("PlatformIO: Upload") to compile and flash the code to the microcontroller
- To check logs: click the 'plug' on the bottom left ribbon (PlatformIO: Serial Monitor)

Circuit is described here: 
| OLED 0.96 Pin | ESP32   | 
|----------|---------|
| Vin      | 3.3V    | 
| GND      | GND     | 
| SCL      | GPIO 22 | 
| SDA      | GPIO 21 | 

> Be careful about plugging into the OLED display while powered, risks damaging display. Unplug power (ESP32) before making connections.


Files:
- track.h : Small struct for defining data in current playing track
- net : Setting up wifi and making simple fetches
- now_playing : Fetching current playing song off ListenBrainz
- cover_art : fetch cover art off itunes and grayscale
- screen : controlling the OLED
