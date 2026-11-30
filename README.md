# LED Cylinder Lamp 8×32

A 3D-printed desk lamp: a flexible **WS2812B 8×32** LED matrix (256 LEDs) wrapped into a cylinder and driven by an **ESP32-C3 SuperMini**, with a touch button hidden in the top cap and a phone web app (English / Italiano).

🇮🇹 [Versione italiana](README.it.md)

![Effects](docs/img/effects.png)

## Features
- **21 effects** that wrap seamlessly around the cylinder: solid, rainbow, spiral, breathing, fire, plasma, rain, twinkle, lava, ocean, scrolling text, DNA, barber pole, aquarium, Game of Life, snake, candle, aurora, fireworks, timer, drawing.
- **Web app** at `http://lampada.local`: brightness, speed (0.125×–4×), colour (presets + hue / white-to-colour bars), text (with `<3` heart and rainbow option), timer, 32×8 drawing with 4 save slots.
- **Touch on the cap**: tap = on/off · double tap = next effect · triple tap = timer · hold = brightness.
- Settings split into **General** (language, Wi-Fi, front of the lamp) and **Advanced** (current limit, Wi-Fi TX power, orientation test, mirroring, wiring, touch polarity, diagnostics, OTA update).
- Current limit (default 2.5 A); drops automatically to **400 mA** when the board is plugged into a computer.
- Wi-Fi setup portal on first boot, OTA updates from the web page, settings stored in flash.

<img src="docs/img/app.png" width="300" alt="Web app">

## Hardware
| Part | Notes |
|---|---|
| ESP32-C3 SuperMini | |
| WS2812B 8×32 flexible matrix | wrapped with the pads facing inwards |
| TTP223 touch module | pads A and B open (active high, momentary) |
| USB-C panel socket (power only) | 5 V 3 A USB-C charger |
| 330 Ω resistor, 1000 µF ≥ 10 V capacitor | |
| 0.5 mm² (AWG 20) wire for 5 V / GND | |
| optional 74AHCT125 level shifter | only if you see flicker |

## Wiring
![Wiring](docs/img/wiring.png)

| From | To | Notes |
|---|---|---|
| USB-C socket + (red) | +5 V line | 0.5 mm² wire |
| USB-C socket − (black) | GND line | 0.5 mm² wire |
| +5 V / GND | Matrix input connector 5V / GND (DIN side) | follow the pad labels, not wire colours |
| +5 V / GND | Matrix middle 5V / GND wires | extra feed, avoids colour drop |
| 1000 µF capacitor | between +5 V and GND, close to the matrix | stripe "−" to GND |
| +5 V / GND | C3 5V and GND pins | |
| C3 **GPIO4** | 330 Ω → matrix **DIN** | resistor close to the matrix |
| C3 **3V3** | TTP223 VCC | 3.3 V, not 5 V |
| C3 GND | TTP223 GND | |
| C3 **GPIO3** | TTP223 SIG | |
| Matrix DOUT side | not connected | insulate the wires |
| C3 GPIO8 (on-board blue LED) | — | on = not connected to Wi-Fi |

> ⚠️ Don't plug the C3 into a computer while the lamp is powered from its own socket. Flash the board the first time disconnected from the rest.

Detailed Italian guide (diagram, flashing, first boot): [docs/wiring_it.html](docs/wiring_it.html)

## Flashing
**First time (USB cable):**
1. Open <https://espressif.github.io/esptool-js/> in Chrome or Edge.
2. Connect the SuperMini, baud 921600 → *Connect* → pick the *USB JTAG/serial* port. If it doesn't show up: hold BOOT, press and release RST, release BOOT.
3. Flash address `0x0`, file [`bin/LampadaLED_completo.bin`](bin/LampadaLED_completo.bin) → *Program*. Press RST when done.

**Updates (over Wi-Fi):** web app → *Advanced settings → Firmware* → [`bin/LampadaLED_aggiornamento.bin`](bin/LampadaLED_aggiornamento.bin) → *Update*. Settings are kept.

**First boot:** join the Wi-Fi network `Lampada-LED` (password `lampada123`); the setup page opens by itself (or go to `192.168.4.1`). Enter your Wi-Fi in *General settings*; the lamp restarts and is then at `http://lampada.local`. Run *Advanced settings → Orientation test*: the letter R must read correctly and the blue arrow point up.

## Building from source
- Arduino IDE or arduino-cli with the Espressif **esp32 core 3.x** and **FastLED ≥ 3.9**.
- Board **ESP32C3 Dev Module** · USB CDC On Boot: **Enabled** · Flash Mode: **DIO** · Partition Scheme: **Minimal SPIFFS (1.9MB APP with OTA)**.
- Open `firmware/LampadaLED/LampadaLED.ino`.

```
arduino-cli compile -b "esp32:esp32:esp32c3:CDCOnBoot=cdc,FlashMode=dio,PartitionScheme=min_spiffs" firmware/LampadaLED
```

| File | Content |
|---|---|
| `LampadaLED.ino` | settings, cylinder mapping, touch, web server/API, Wi-Fi, OTA |
| `effetti.h` | all effects |
| `webpage.h` | web app (HTML/JS, EN/IT) |
| `font5x7.h` | 5×7 font + heart glyph |

### HTTP API
`GET /api/state` · `GET /api/set?on=&bri=&fx=&spd=&col=RRGGBB&txt=&trb=&lang=en|it&…` · `GET /api/timer?min=N | stop=1` · `POST /api/draw` (`d` = 1536 hex chars) · `GET /api/draw` · `GET /api/drawslot?save=0-3 | load=0-3` · `POST /api/wifi` · `POST /update` · `GET /api/restart`

## Notes on the ESP32-C3 SuperMini
Many SuperMini boards have a poorly matched antenna: the firmware sets Wi-Fi TX power to **8.5 dBm** (adjustable in Advanced settings) and disables Wi-Fi power saving, re-applied after every reconnection.

## License
MIT — see [LICENSE](LICENSE).
