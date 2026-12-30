# Notices

**Beams of Light color menorah controller.** Copyright (c) 2026 Beams of Light Menorah. Licensed under the EUPL, version 1.2 or later. The full text is in [LICENSE](LICENSE).

## This is a changed version of WLED

It is based on [WLED](https://github.com/wled/WLED) 16.1.0, Copyright (c) 2016-present Christian Schwinne and individual WLED contributors, licensed under the EUPL, version 1.2 or later.

**Changed by Beams of Light since December 2026:**

- Added the menorah add-on, `usermods/menorah`: effects, night counting, remote, box buttons, timer and a homepage of its own. When the menorah starts, it takes WLED's own effects off the list.
- Added our build settings, `platformio_override.ini`, and our tests and flashing tools, `nano-flash`.
- Took out WLED's other add-ons, documents and samples.
- WLED's own code, in `wled00`, is not changed. The first version, from December 29, 2026, had one switch added in `wled00/FX.cpp`.

The history of this repository has the date of every change.

## Source code

The source of every version we give out is in this repository, https://github.com/ashollar/menorah-controller-wled. Each release has the exact source it was made from.

## No warranty

The software is provided "as is", without warranties of any kind, as sections 7 and 8 of the licence say. This is about the software. It does not change the warranty on the menorah itself.

## Names

WLED is the name of the original project. We use it only to say where this comes from. Beams of Light is not part of WLED, and WLED has not checked or approved this product. "Beams of Light" is our own name, and the licence does not give the right to use it for other products. Names of organizations in the color themes belong to those organizations.

## Other software in the firmware

The build downloads these from their own pages, in the versions that `platformio.ini` names. Their licences are in their packages.

| Library | By | Licence |
| --- | --- | --- |
| [Arduino core for ESP32](https://github.com/espressif/arduino-esp32) | Espressif and contributors | LGPL 2.1 or later, with parts of ESP-IDF under Apache 2.0 |
| [NeoPixelBus](https://github.com/Makuna/NeoPixelBus) | Michael C. Miller | LGPL 3.0 |
| [ESPAsyncWebServer](https://github.com/Aircoookie/ESPAsyncWebServer) | Hristo Gochkov and contributors | LGPL 2.1 or later. Its package says LGPL 3.0 |
| [AsyncTCP](https://github.com/ESP32Async/AsyncTCP) | Hristo Gochkov and contributors | LGPL 3.0 |
| [IRremoteESP8266](https://github.com/crankyoldgit/IRremoteESP8266) | David Conran and others | LGPL 2.1 |
| [QuickEspNow](https://github.com/blazoncek/QuickEspNow) | gmag11 and Blaz Kristan | MIT licence file. Its package says GPL 3.0 or later |
| [AsyncMqttClient](https://github.com/marvinroger/async-mqtt-client) | Marvin Roger | MIT |
| [esp_dmx](https://github.com/someweisguy/esp_dmx) | Mitch Weisbrod | MIT |
| [GifDecoder](https://github.com/pixelmatix/GifDecoder) | Craig A. Lindley, Louis Beaudoin | MIT |
| [AnimatedGIF](https://github.com/bitbank2/AnimatedGIF) | BitBank Software | Apache 2.0 |
| esp-mdns-fix, from ESP-IDF | Espressif, changed by WLED | Apache 2.0 |

WLED also carries code by others in `wled00/src/dependencies`, among them ArduinoJson (Benoit Blanchon), WS2812FX (Harm Aldick), FastLED, Espalexa, E1.31 (Shelby Merrick), Time (Michael Margolis) and Timezone (Jack Christensen). Their notices are in those folders and files.

## Tools in `nano-flash`

These programs are here for convenience and are not part of the firmware.

- `esptool.exe` and `boot_app0.bin`, by Espressif. esptool is GPL 2.0 or later, its source is at https://github.com/espressif/esptool
- `uv.exe`, by Astral, MIT or Apache 2.0, https://github.com/astral-sh/uv
