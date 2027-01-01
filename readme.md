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
| [usermods/menorah/sim](../../tree/next/usermods/menorah/sim) | The simulated menorah online: the real firmware in the browser, with a Simulate menu |
| [docs/features.md](../../blob/next/docs/features.md) | Every feature: what was decided, how it works, when it is right |
| [docs/effects.md](../../blob/next/docs/effects.md) | Every effect, in use and cut |
| [docs/chanukah-dates.csv](../../blob/next/docs/chanukah-dates.csv) | The dates of Chanukah, 2026 to 2125 |
| [docs/safety-logic.md](../../blob/next/docs/safety-logic.md) | The protections in one place: the parts in the box and at each branch, the checks at every start and with every frame |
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
  H[Power save] --> R
  J[Demo] --> R
  F[DIP switches<br>size and spare] --> R
  T[clock.h<br>the phone or internet sets the clock chip and the board clock<br>the chip corrects the board clock every hour] -.-> E & G & H
  R[requests.h<br>what the inputs ask for] --> P[apply.h<br>carries it out]
  P --> S[(shared.h<br>how everything is set)]
  S --> L1[Effects]
  S --> L2[Bulbs]
  S --> L3[Button lights]
  S --> L4[Phone page]
  S --> ER[errors.h<br>what is wrong, and how bad] --> L3 & L4
  L1 & L2 -- data --> X[The strips]
  S --> PS[power_switch.h<br>the MOSFET, on the output side:<br>12 V to the strips only after the checks] -- 12 V --> X
  W -.-> PS
  S <--> M[settings.h<br>kept for a power loss]
  P -.-> K[logbook.h<br>the log on the chip]
  S -.-> K
  W[Power sensing module<br>power_meter.h, power_checks.h, overcurrent.h,<br>current_monitor.h, branch_probe.h, branch_watch.h<br>at the start, every frame and every loop, see The current below] -- readings, faults --> R
```

1. **An input only asks.** A press on the remote leaves a note like "next night". It changes nothing by itself.
2. **One place decides.** `apply.h` carries out the notes, so two inputs never fight over a value.
3. **Everything else looks.** The effects, bulbs, button lights and phone page read `shared.h` all the time and show what it says. Nobody has to tell them.

So the box can change the timer, and the phone and the button light follow without knowing about the box.

**Is it live?** The power meter, the clock and the UV sensor each have one status in `chips.h`: `meterLive`, `clockLive` and `uvLive`. Only the part's own file sets it, and everything that needs the part asks it. When it is false, they do without: no meter never stops the lights.

**The current.** The power meter (INA226) is a second layer of protection, for three separate jobs. Without it all three stand still, and the lights work as always.

**1. Is it safe to turn the strips on?** Every time the lights go on, also at the start:

```mermaid
flowchart TB
  A([The lights should go on]) --> M{chips.h<br>is the meter live?}
  M -- yes --> V{power_checks.h<br>is the voltage right?}
  V -- no --> W[No power for the strips<br>E101, and it keeps looking]
  W --> V
  V -- yes --> SW[power_switch.h<br>MOSFET on, wait for the rush of current]
  M -- no --> SW
  SW --> R{power_checks.h<br>is the current low again?}
  R -- yes, or no meter --> D([power_switch.h<br>starts the data])
  R -- no, too much --> O([overcurrent.h, see 2])
```

**2. What happens after a short?** The hardware is first, the firmware decides what comes after it:

```mermaid
flowchart TB
  I[Too much current while the lights are on<br>the ALERT pin of the INA226 cuts the MOSFET, without the firmware] --> G{overcurrent.h<br>the current is gone<br>was that the ALERT?}
  G -- no --> N[Nothing takes any current<br>E105, the power stays on]
  G -- yes --> T
  S[Too much right after turning on, see 1] --> T[overcurrent.h<br>keeps the power off, E103<br>waits, and gives it back once]
  T --> Q{Too much again?}
  Q -- yes --> X([Hard short, E102<br>no power until a restart])
  Q -- no --> OK([The lights go on<br>a branch that is gone now counts as damaged, E201])
```

**While the lights are on**, three more watches (Aharon, Dec 31):

```mermaid
flowchart TB
  ON([The lights are on]) --> V{power_checks.h<br>voltage outside 9 to 15.5 V<br>for 3 seconds?}
  V -- yes --> OFF[power_switch.h<br>MOSFET off, E101]
  OFF --> BK{power_checks.h<br>right again for 30 seconds?}
  BK -- no --> BK
  BK -- yes --> AGAIN([On again, through the checks of 1])
  ON --> L{branch_watch.h<br>about 3 A too much for a minute,<br>and flashing found no branch?}
  L -- yes --> LK([E208, severe, the lights stay on<br>unplug the branches one at a time])
  ON --> A{power_meter.h, overcurrent.h<br>every few seconds: does the INA226<br>still have its setup and the 16 A limit?}
  A -- no, it started over --> AW([Written again])
```

- **The voltage** keeps the range of the start, so a 12 V car at 13.5 to 14.8 V stays on, and the 3 seconds let a starter pass. The 30 seconds stop a weak battery from going on and off.
- **The leak** is a short across the wires that dark LEDs don't stop, like water in a plug. When the flashing does find the branch, it is E201.
- **The limit** lives in the INA226 itself. Reading it back never touches the alert, reading the alert register would let go of it.

**3. Is a branch or a bulb missing?** The firmware compares what the strips take with what they should take. The thick arrows go through `requests.h`:

```mermaid
flowchart TB
  C[current_calibration.h<br>measures every bulb and branch, at the start or from the button] --> T[(The table<br>mA of every bulb, branch and color)]
  L[The picture, right before it goes out] --> PR[branch_probe.h<br>makes one branch or bulb dark for a test]
  PR --> N[current_monitor.h<br>what should it take, what does it take?]
  T --> N
  PM[power_meter.h<br>reads the INA226 in its own task] --> N
  N == every frame, only the newest is kept ==> W[branch_watch.h<br>decides]
  C == which ones were missing ==> W
  W == test this one ==> PR
  W --> B[(shared.branches<br>gone, damaged, dead bulbs)]
  B --> E[errors.h, alarm.h, the log, the phone page]
```

- **Measuring decides nothing, deciding measures nothing.** `branch_watch.h` has no pins and lights nothing. It only sees readings.
- **Each part keeps its own.** Only `power_switch.h` touches the MOSFET, only `branch_watch.h` writes `shared.branches`. The others read what is in `shared.h`.
- **No frame ever waits.** The meter has a task of its own on the other core. If the loop is late, it gets the newest reading and the older ones are gone.
- **Only 1, 2 and the voltage while lit can keep the lights off.** 3 and the leak only tell, and they never change what the owner set. A test is two frames long, and is painted over the picture, not into the settings.

**Starting.** The very first boot takes the same way as every other one. It only has no saved settings yet, so it starts with the factory ones and has to make the data lines:

```mermaid
flowchart TB
  ON([Plug in, or a restart]) --> FS[WLED opens the files on the chip]
  FS --> Q{Are there<br>saved settings?}
  subgraph FIRST[Only the first boot]
    F1[Factory settings<br>10 ft, night 1, factory pins, the starting colors]
  end
  subgraph LATER[Every later boot]
    L1[settings.h loads them<br>a setting that is new in this version gets its factory value]
    L1 --> L2[power_switch.h<br>keeps the MOSFET off]
  end
  Q -- no --> F1
  Q -- yes --> L1
  F1 --> DARK
  L2 --> DARK[WLED starts the LEDs, all dark]
  DARK --> CHIPS
  subgraph SETUP["Every boot: setup() in menorah.cpp"]
    CHIPS[chips.h<br>looks for the clock, UV sensor and power meter]
    CHIPS --> CLK[clock.h<br>a clock chip that doesn't know the time<br>gets a made-up date, so that it runs]
    CLK --> SC[self_check.h<br>loads the last result]
    SC --> LOG[logbook.h<br>writes down the start and why, also a crash]
    LOG --> MAP[led_map.h<br>where every LED is]
    MAP --> NET[Wi-Fi name, remotes, pop-up, our pages]
    NET --> FX[Our effects take the place of WLED's]
  end
  FX --> WIFI[WLED starts the Wi-Fi]
  WIFI --> LINES
  subgraph ROUNDS["The first rounds of loop()"]
    LINES{lines.h<br>are the data lines<br>as they should be?}
    LINES -- no, always so on the first boot --> MAKE[WLED makes them again<br>and saves the settings]
    MAKE --> BACK
    LINES -- yes --> BACK[Effect, colors and night as they were<br>the lights are always on after a start]
    BACK --> CHECK{power_checks.h<br>is the voltage right?}
    CHECK -- no: the strips stay without power --> CHECK
    CHECK -- yes, or no meter --> POWER[power_switch.h<br>MOSFET on, wait for the rush of current, then data]
    POWER --> M{Is there a power meter,<br>and is this start not from<br>a crash or a voltage drop?}
    M -- yes --> CAL[current_calibration.h<br>lights every bulb and branch by itself, once]
    CAL --> V{Is this the very first start<br>of a new menorah?}
    V -- yes --> SELF[self_check.h<br>lights and measures every pixel<br>uses the lengths that are close to the preset]
  end
  V -- no --> LOOP
  SELF --> LOOP
  M -- no --> LOOP([The main loop])
  LOOP -. after an update, or the restart button .-> ON
```

- **An update is not a first boot.** The settings stay, and there is no self-check. Only a new menorah does the full self-check by itself, once (Aharon, Dec 31). If it is interrupted, it starts over at the next start, at most 3 times. After that it is started from the Advanced page.
- **The clock chip carries the time over a restart.** Once a phone or the internet has set it, the chip's time is read at every start, so the 24-hour timer goes on where it was and By date knows the date, before any phone connects. A chip that never got the real time gets a made-up date from 2001, so that it runs. Only the 24-hour timer uses it, as a stopwatch that goes on through a power loss (Aharon, Jan 1). Nothing else goes by that date. It also shows an empty battery: then the chip has lost it at the next start.
- **The loop doesn't stand still while it starts.** From the first rounds on, the remote, the page and the box are heard. If the voltage is wrong, everything but the strips goes on.
- **The size switch** is read at the end of the first full round. If it says another size than the settings, the data lines are made again for that one.

**The main loop.** One round, over and over. `loop()` in `menorah.cpp` is our part, WLED does the rest:

```mermaid
flowchart TB
  W1[WLED: time, Wi-Fi] --> LOG[logbook.h<br>saves the log]
  LOG --> UP{Is new firmware<br>coming in?}
  UP -- no --> PW[power_switch.h<br>strips' power on or off]
  PW --> RE[Data lines or LED map changed?<br>Then make them again first]
  RE --> TOOL[tools.h, current_calibration.h, self_check.h<br>counting, lining up, measuring]
  TOOL --> IN[The inputs look<br>chips, clock, timer, date, sunset]
  IN --> CUR[The current is judged<br>power_checks.h, overcurrent.h, branch_watch.h]
  CUR --> AL[alarm.h, errors.h<br>was a branch taken? What is wrong, and how bad?]
  AL --> DO[apply.h<br>carries out all requests]
  DO --> BOX[size_switch.h, buttons.h<br>a press waits for the next round]
  BOX --> SAVE[Changed 5 seconds ago?<br>Ask WLED to save it]
  SAVE --> DRAW
  UP -- yes: skip our part --> DRAW
  DRAW[WLED draws the next picture, if it is time<br>effect, bulbs.h, alarm.h, branch_probe.h, current_monitor.h, then the strips]
  DRAW --> W2[WLED: make new data lines, save, restart<br>each only if someone asked for it]
  W2 -- the next round --> W1
  X1[Remote, phone page<br>at any moment] -. leave requests .-> DO
  X2[power_meter.h<br>in a task of its own] -. readings .-> CUR
```

**The shape.** There is no grid. From the real measures (height, width, arm angle, LED counts) the firmware works out where every LED is: how high, how far to the side, on which arm, and how far light travels to reach it. An effect is a formula that gets this place and the time, and answers with a color. Places are fractions, so the same effect fits both sizes.

## Error codes

Every code the menorah can show. The list and the level of each is `ERRORS` in `firmware/errors.h`, the words on the page are `ERR` in `page/js/current.js`, and the log writes each one with its code. A number is never used for something else. More about each one: [docs/error-codes.md](docs/error-codes.md).

- **Severe:** the blue and green buttons on the box flash until it is over. The page shows a pop-up.
- **Minor:** the box flashes for 3 minutes after the plug goes in, every time, until it is over or someone pressed Got it on the page (that counts for every phone). The page shows a pop-up.
- **App only:** the box doesn't flash. Only the page shows it.

| Code | Name | Level | What starts it | Found by | What to do |
| --- | --- | --- | --- | --- | --- |
| E101 | Wrong voltage | Severe | Under 9 V or over 15.5 V when turning on, or for 3 seconds while lit: it cuts, and the voltage must be right for 30 seconds before the lights come back. Over 15.5 V for 1 second counts while the lights are off too | `power_checks.h` | Use a 12 V supply or battery |
| E102 | Short circuit | Severe | Too much current twice in a row. The strips stay without power | `overcurrent.h` | Find the short, then start the menorah again |
| E103 | Too much current | Severe | The power meter's alert cut the power. It tries once more | `overcurrent.h`, `branch_watch.h` | Wait 2 seconds. If it was only a moment, all is well again |
| E106 | The power switch is stuck on | Severe | Current flows while the MOSFET is off | `power_checks.h` | Unplug the menorah, change the MOSFET |
| E201 | A branch is damaged | Severe | That branch takes too much current, or was gone right after a short or spike: its own fuse tripped | `branch_watch.h` | Unplug it. The fuse resets once it cools |
| E208 | A leak | Severe | About 3 A more than it should for a minute, and no branch is it: water in a plug or a damaged cable. The lights stay on | `branch_watch.h` | Unplug the branches one at a time until it stops |
| E301 | Power meter not found | Minor | No power meter, or it stopped answering | `power_meter.h` | Check its wires. Without it, missing branches and shorts can't be noticed |
| E302 | Clock chip not found | Minor | No clock chip | `clock.h` | Check its wires. Without it the date is gone when the plug comes out |
| E303 | The clock's battery is empty | Minor | The clock chip lost the time | `clock.h` | Change the CR2032 in the box |
| E203 | A bulb is dead | Minor | That branch's bulb takes no current | `branch_watch.h`, `current_calibration.h` | Change the bulb |
| E209 | A branch gets no data | Minor | That branch has power but doesn't light: a loose data wire or a dead first LED | `branch_watch.h` | Check its plug and the data wire |
| E206 | Dead LEDs | Minor | The full self-check found dead LEDs or colors. The page lists the branch and the LED | `self_check.h` | Change the strip, or press Got it. A new check that finds none ends it |
| E207 | Plugged in while on | App only | A branch was plugged in while the menorah was on | `branch_watch.h` | Unplug the menorah before putting it together. Got it ends it |
| E305 | A data line could not start | App only | A data line couldn't start on its pin | `lines.h` | Pick another pin, in Advanced |
| E205 | No branch takes any current | App only | Calibration measured, but no branch took any current | `current_calibration.h` | Nothing is plugged in, or the meter is wired wrong |
| E105 | Nothing gets power | App only | The lights are on, but no current flows, and it wasn't the alert | `overcurrent.h` | Check the plugs of the branches, and the MOSFET |
| E202 | A branch is missing | App only | That branch takes no current | `branch_watch.h` | Plug it in |
| E104 | No voltage at the power meter | App only | The meter reads no voltage | `power_checks.h` | Its V+ wire is missing |
| E204 | Something is off | App only | The current is not what it should be, and no test explains it | `branch_watch.h` | Get the log |
| E304 | No UV sensor | App only | No UV sensor. The page shows no message, only that At sunset can't be picked | `sensor.h` | Check its wires |

The table is in the order the page shows them, the most urgent first. Branches are counted from the right, seen from the front. The shamash is 5. `rules.py` checks before every build that each code in `errors.h` is here.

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
