# Beams of Light color menorah

The controller for the Beams of Light color menorah, 10 ft and 6 ft. 79 effects made for the shape of a menorah, nights that move on by themselves, and a page of its own for the phone. No internet and no app needed.

![Eight of the effects](images/menorah.png)

**[Firmware releases](https://github.com/ashollar/menorah-controller-wled/releases)**: the update files. Download `menorah-update.bin` from the newest one, then choose it in the menorah's Settings, under Update firmware.

It is built on [WLED](https://github.com/wled/WLED) 16.1.0. WLED drives the LEDs, the Wi-Fi and the settings file. Everything that makes it a menorah is one add-on in [usermods/menorah](../../tree/next/usermods/menorah).

> **Branches:** [next](../../tree/next) is where the work happens. `main` is what is on the board now, and its code is older. All links here open `next`.

## What is where

| Folder | What it is |
| --- | --- |
| [usermods/menorah/firmware](../../tree/next/usermods/menorah/firmware) | Our firmware, one file for each topic |
| [usermods/menorah/page](../../tree/next/usermods/menorah/page) | The homepage for the phone, in parts |
| [docs/features.md](../../blob/next/docs/features.md) | Every feature: what was decided, how it works, when it is right |
| [docs/effects.md](../../blob/next/docs/effects.md) | Every effect, in use and cut |
| [docs/chanukah-dates.csv](../../blob/next/docs/chanukah-dates.csv) | The dates of Chanukah, 2026 to 2125 |
| [usermods/menorah/HANDOFF.md](../../blob/next/usermods/menorah/HANDOFF.md) | How we work, the details, and what is still open. Read it before starting work, people and AI |
| [nano-flash](../../tree/next/nano-flash) | Building and flashing on Windows |
| [nano-flash/menorah-tests](../../tree/next/nano-flash/menorah-tests) | Our tests |
| [platformio_override.ini](../../blob/next/platformio_override.ini) | Our build settings: board and names |
| wled00, lib, pio-scripts, tools, platformio.ini | WLED itself. Leave it alone |

Never edit `homepage.html`, `menorah_page.h`, `effect_starts.h` or `license_text.h`. They are made from other files by `make_page.py`.

## How the firmware works

```mermaid
flowchart TB
  A[Remote] --> R
  B[Phone page] --> R
  C[Box buttons] --> R
  D[Sunset sensor] --> R
  E[24-hour timer] --> R
  G[By date] --> R
  H[Power save, demo] --> R
  F[Size switch] --> R
  R[requests.h<br>what the inputs ask for] --> P[apply.h<br>carries it out]
  P --> S[(shared.h<br>how everything is set)]
  S --> L1[Effects]
  S --> L2[Bulbs]
  S --> L3[Button lights]
  S --> L4[Phone page]
  S <--> M[settings.h<br>kept for a power loss]
  P -.-> K[logbook.h<br>the log on the chip]
  S -.-> K
  W[The current, below] -- what is wrong --> R
```

1. **An input only asks.** A press on the remote leaves a note like "next night". It changes nothing by itself.
2. **One place decides.** `apply.h` carries out the notes, so two inputs never fight over a value.
3. **Everything else looks.** The effects, bulbs, button lights and phone page read `shared.h` all the time and show what it says. Nobody has to tell them.

So the box can change the timer, and the phone and the button light follow without knowing about the box.

**The current**, for noticing a branch or a bulb that is gone, and a short. Every arrow with words on it goes through `requests.h` too:

```mermaid
flowchart TB
  L[The picture, right before it goes out<br>effect, bulbs] --> PR[branch_probe.h<br>makes one branch or bulb dark for a test]
  PR --> N[current_monitor.h<br>what should it take, what does it take?]
  N --> OUT[The strips]
  I[INA226] --> PM[power_meter.h<br>reads it in its own task] --> N
  PM --> C[current_calibration.h<br>at the start, or from the button]
  C --> T[(The table<br>mA of every bulb, branch and color)]
  T --> N
  T --> W[branch_watch.h<br>decides]
  N -- every frame, only the newest is kept --> W
  C -- which branches and bulbs are missing --> W
  W -- test this one --> PR
  W -- the anomaly, only when it changes --> P[apply.h] --> S[(shared.h<br>anomaly, anomalyKind, anomalyCount, flags)]
  PM --> O[overcurrent.h<br>the hardware cut the power: what now?]
  O -- there was a trip --> W
  O -- hold the power, give it back once --> SW[power_switch.h<br>MOSFET, then data]
  PM --> CH[power_checks.h<br>voltage, rush of current, battery?]
  CH -- may it go on? --> SW
  CH -- too much at the start --> O
  CH -- flags --> P
  N --> D[effect_draw.h<br>average of the effect] --> A
  S --> A[Phone page, log]
```

- **Measuring decides nothing, deciding measures nothing.** `branch_watch.h` has no pins and lights nothing. It only sees readings.
- **No frame ever waits.** The meter has a task of its own on the other core. If the loop is late, it gets the newest reading and the older ones are gone.
- **No meter, no table, or the lights are off:** all of this stands still, and the lights don't notice.
- **It only tells, except for a short.** The hardware cuts the power by itself. `overcurrent.h` gives it back once, and leaves it off if it trips again. `power_checks.h` doesn't let it on with the wrong voltage. Nothing else in here can turn the lights off, and none of it changes what the owner set. A test is two frames long, and is painted over the picture, not into the settings.

**The shape.** There is no grid. From the real measures (height, width, arm angle, LED counts) the firmware works out where every LED is: how high, how far to the side, on which arm, and how far light travels to reach it. An effect is a formula that gets this place and the time, and answers with a color. Places are fractions, so the same effect fits both sizes.

## Where do I change...

Paths start in `usermods/menorah`.

| To change | Go to |
| --- | --- |
| How an effect looks | `page/js/effects/` and the same effect in `firmware/effects/` |
| An effect's name, style, starting speed and intensity | `page/effects.json` |
| Built-in color themes | `page/js/theme_list.js` |
| Any text, in English, Hebrew or Chinese | `page/lang/words.json` |
| How a screen is laid out, and its look | `page/html/`, `page/css/` |
| What a button on the remote does | `firmware/remote.h`, and `page/js/remote.js` for the one on the page |
| The box: presses, holds, button lights | `firmware/buttons.h` |
| Night bulbs | `firmware/bulbs.h` |
| Timer, sunset | `firmware/timer.h`, `sensor.h` |
| Power save and the battery | `firmware/saving.h`, `effect_draw.h`, `page/js/battery.js` |
| Pop-ups and error codes | `page/js/popups.js`, `docs/error-codes.md` |
| Full self-check, dead LEDs, strip lengths, and the alarm | `firmware/self_check.h`, `firmware/alarm.h`, `page/js/self_check.js` |
| Troubleshooting page and support file | `page/js/help.js` |
| What counts as an error, and how bad it is | `firmware/errors.h` |
| What happens after a short | `firmware/overcurrent.h` |
| Measuring the current, and noticing a missing branch or bulb | `firmware/current_calibration.h`, `current_monitor.h`, `branch_probe.h`, `branch_watch.h`, and `page/js/current.js` |
| The log on the chip | `firmware/logbook.h` |
| Clock chip, UV sensor, power meter | `firmware/chips.h`, `clock.h`, `sensor.h`, `power_meter.h` |
| Cutting the strips' power, and the checks before it goes on | `firmware/power_switch.h`, `power_checks.h` |
| Sizes and measures | `PRESETS` in `firmware/shape.h` and `SPEC` in `page/js/shape.js`, always both |
| Factory pins, strip types | `firmware/wiring.h`, and `page/js/pins.js`, `strip.js` |
| The Wi-Fi pop-up | `firmware/portal.h` |
| Joining the customer's Wi-Fi | `firmware/home_wifi.h`, `page/js/home_wifi.js` |

The effects are in three files, grouped by how they work:

- **patterns**: a formula over the whole menorah, in the theme's colors. Stripes, circles, arrows.
- **moving**: things that bounce, fall or travel, in the theme's colors. Caterpillar, falling blocks, dreidel.
- **own_colors**: the theme doesn't change them. Fire, water, sky.

## How to add things

**An effect**

1. Draw it in one of the files in `page/js/effects/`. `_shared.js` explains what an effect gets.
2. Add its line to `page/effects.json`, with the next free number. `cycle` = after how many seconds at normal speed the picture starts over, or `random` if it never does. Numbers are never used twice.
3. Run `python make_page.py` and open `homepage.html`. Change it until it looks right. No board needed.
4. Write the same effect in `firmware/effects/`, and add it to `firmware/effect_table.h`. Raise `MAX_NUMBER` there.
5. Run `python make_page.py board`, then the `match` test. It compares both versions, LED by LED.
6. Give it a row in `docs/effects.md`.

Nothing may flash more than 3 times a second, for people who can't take flashing. An effect that flashes gets `"top": 1.85` in `effects.json`.

**A setting**

1. `shared.h`: the value. `requests.h`: a place in `Change` to ask for it. And a line in `Change::add()`.
2. `apply.h`: carry it out, and put it back in `resetAll()`.
3. `settings.h`: save it and load it. `web.h`: send it to the page and take it from there.
4. On the page: `state.js` for its first value, `connection.js` to send and receive it, then the button in `html/` and its text in `words.json`.

What a customer needs goes on Settings. Factory and technical things go on Advanced.

**An input**, like another sensor: one new file in `firmware/` that leaves requests, its `#include`, and one line in `menorah.cpp`.

## Build, test, flash

**On Windows**, in `nano-flash`:

- `AUTO BUILD AND FLASH.bat` builds, then flashes the plugged-in board. It erases the settings on the board.
- `UPDATE OVER WIFI.bat` builds and sends it to a menorah on the same Wi-Fi. No cable, and its settings stay.
- `REMOTE FLASH.bat` waits for a request, by cable or over Wi-Fi, so it can be done while nobody is there.

**On GitHub:** Actions, *Build menorah firmware*, *Run workflow*. With no version it makes a test build. With a version it makes a release: under `1.0.0`, like `0.5.0`, a pre-release for testing, from `1.0.0` on one for customers.

**The homepage online:** every change on `next` goes to https://ashollar.github.io/menorah-controller-wled/ by itself. Add `?demo` for the one customers can play with, without our own tools.

**Tests**, on Linux, in `nano-flash/menorah-tests`:

```bash
g++ -std=gnu++17 -I. t.cpp -o /tmp/t && /tmp/t                               # the firmware
g++ -std=gnu++17 -I. inputs.cpp -o /tmp/inputs && /tmp/inputs                # timer, sensor, box buttons, locks
g++ -std=gnu++17 -O1 -I. current.cpp -o /tmp/current && /tmp/current 0       # the current check, on a made-up menorah that loses branches
python3 power_order.py                                                       # MOSFET and data in the right order
g++ -std=gnu++17 -O1 -I. match.cpp -o /tmp/match && /tmp/match | node match.js   # every effect, page against firmware
mkdir -p /tmp/host && g++ -std=gnu++17 -O1 -I. sim.cpp -o /tmp/host/sim && python dev.py   # the real page on the firmware
```

They use a stand-in for WLED, so passing them doesn't prove that it builds for the board. Build it too.

## The board

Arduino Nano ESP32. Join its Wi-Fi, `Menorah-` and a number, and open `4.3.2.1`. WLED's own page is at `4.3.2.1/?wled`, only for testing.

| Part | Pins |
| --- | --- |
| Nights 1 to 8 | D2 to D9 |
| Main stem, removable top | D10, D11 |
| Power switch for the strips (MOSFET) | A0 |
| Blue, green, brightness and night buttons | A1, A2, A3, A6 |
| Blue and green button lights | D12, D13 |
| Clock chip, UV sensor, power meter (I²C: data, clock) | A4, A5 |
| Size switch: open 10 ft, closed 6 ft | A7 |

The first LED of each branch is its flame bulb. The main stem of the 10 ft has none, its bulb is on the removable top. Every pin can be changed on the Advanced page.

## WLED versions

We stay on 16.1.0 and don't follow WLED's updates. Good reasons to take something from a newer version: a security problem, a bug that we have too, or a new LED chip or board. Then take that one fix if possible, not the whole version.

WLED itself is not changed. Our add-on only takes WLED's own effects off the list when the menorah starts, in `firmware/effect_table.h`. After a whole update, run `bash tools/remove_wled_extras.sh` to take out the parts we don't use, and check that our effects still come up.

## License

This is a changed version of [WLED](https://github.com/wled/WLED) 16.1.0, by Christian Schwinne and the WLED contributors, changed by Beams of Light since December 2026. Both are open source under the [EUPL 1.2](LICENSE) or later, with no warranty. [NOTICE.md](NOTICE.md) has what was changed, the other software in it, and the names.

The firmware carries the license too: Settings, *About the software*, or `4.3.2.1/license`.
