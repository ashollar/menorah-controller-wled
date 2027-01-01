# Safety and function logic

How the color menorah protects itself: the parts in the box and at each branch, what the firmware checks at every start, and what it watches with every frame. One page, so the layers can be reviewed together.

- **Numbers:** every firmware number here is taken from the code on `next` (firmware 0.6.0). The file is named with it. Most are `Tune`s that can be changed on the Advanced page. **All of them are guesses, to be reviewed on the prototype** (Aharon, Jan 1).
- **Hardware:** from the wiring diagram of Jan 1. What was only discussed and isn't decided is drawn dashed and marked *proposed*.
- **Not tried:** none of the current and voltage logic has run with a real INA226, MOSFET or strip yet. It has only run against the made-up menorah in `nano-flash/menorah-tests`.

## The layers

| Layer | Works without the firmware? | Works without the power meter? | What it stops |
| --- | --- | --- | --- |
| Main fuse | yes | yes | a dead short on the input, a wiring fault in the box |
| Input TVS | yes | yes | spikes on the 12 V input |
| INA226 ALERT cuts the MOSFET | yes, once armed | no | a short while lit, over 16 A, in 9 to 18 ms |
| 5 A polyfuse per port | yes | yes | a short in one branch or its cable |
| Branch TVS, 220 µF, zener, 470 Ω, pixel 0 | yes | yes | hot-plug surges, data-line spikes |
| Firmware start checks | no | no, skipped | wrong voltage, MOSFET stuck on, too much at turn-on |
| Firmware frame checks | no | no, skipped | voltage drift, missing or damaged branch, dead bulb, leak |

No meter never keeps the lights off. Without it the firmware layers stand still, E301 shows, and the hardware layers still protect.

## 1. The hardware path

```mermaid
flowchart LR
  IN["XT60<br>12 V in"] --> F["Main fuse<br>slow, derates in the cold"]
  F --> TVS["Input TVS<br>across 12 V and GND"]
  TVS --> SH["INA226 shunt<br>in 12 V+, R002 assumed"]
  SH --> BUCK["Step-down 12 to 5 V<br>to the ESP32"]
  SH --> FET["High-side P-MOSFET<br>15 V gate zener<br>driven by a transistor"]
  FET --> BUS["Switched 12 V bus"]
  BUS --> PORT["Each of 9 ports:<br>5 A polyfuse on 12 V<br>100 Ω on data<br>keyed, ground-first connector"]
  PORT --> BR["Each branch, at the strip:<br>18 V 600 W TVS + 220 µF 25 V<br>470 Ω + 5.1 V zener on data"]
  BR --> PX["NeoRGB pixel 0<br>takes a data hit first"] --> STRIP["LED strip, 12 V"]
  ESP["ESP32 GPIO"] -->|"power pin, high = on"| DRV["Driver transistor input<br>resistor to GND: off until the firmware runs"]
  DRV --> FET
  INA["INA226"] -->|"ALERT, latched over 16 A<br>pulls the driver input low"| DRV
  ESP -->|"I2C: readings, limit"| INA
  INA -.->|"proposed: ALERT also cuts at 15.5 V"| DRV
  OVP["proposed: input overvoltage-cut chip<br>for shipping units"] -.-> TVS
  T26["proposed: input TVS with 26 V standoff<br>and a 40 V step-down"] -.-> TVS
  classDef prop stroke-dasharray: 5 5
  class OVP,T26 prop
```

- **The meter sees the box too.** The step-down is fed after the shunt, so the idle current includes what the controller takes (`boxTakes`, 100 mA).
- **The MOSFET switches 12 V, never ground,** so a strip can't power itself through its data wire. The firmware never sends data without power, see 2.
- **ALERT goes to the driver's input, never the gate.** On a P-channel gate, low turns it on. The ALERT wire isn't on the Jan 1 diagram yet, so this still needs checking on the board (HANDOFF, Facts we need).
- **Open:** the INA226 has one ALERT pin, and it can only watch one thing at a time: over-current on the shunt, or over-voltage on the bus. Using it for a 15.5 V cut means giving up the 16 A cut, or adding a second part (a comparator, or the overvoltage-cut chip). That has to be decided before the proposed line is built.

## 2. Start-up

Every start, a plug-in or a restart. The firmware keeps the MOSFET off until it has looked.

```mermaid
flowchart TB
  ON(["Plug in or restart"]) --> OFF["MOSFET off<br>the driver's resistor to GND holds it off while WLED starts"]
  OFF --> CH["chips.h: look for the INA226, clock, UV sensor<br>power_meter.h writes the meter's setup"]
  CH --> DIP["size_switch.h: read both DIP switches once<br>size A7: open 10 ft, closed 6 ft<br>spare D0: read, reserved, changes nothing yet"]
  DIP --> LIVE{"Meter live?"}
  LIVE -->|"no"| NOM["E301 minor, no firmware checks<br>if there was a meter before, it looks once more"]
  NOM --> SW
  LIVE -->|"yes"| ARM["overcurrent.h: write the 16 A limit into the INA226<br>ALERT latches over it"]
  ARM --> V{"power_checks.h, MOSFET still off<br>volts between 9 and 15.5 V?"}
  V -->|"under 2 V"| NV["E104: the meter's V+ wire is missing<br>not believed as a wrong voltage"]
  NV --> ST
  V -->|"outside"| WV["E101 severe<br>strips stay without power, keep looking"]
  WV --> V
  V -->|"inside"| ST{"Current with the MOSFET off<br>over the box + 200 mA?"}
  ST -->|"yes, 3 looks of 0.2 s"| STK["E106 severe: MOSFET stuck on"]
  ST -->|"no"| SW["power_switch.h: MOSFET on"]
  SW --> WAIT["wait 60 ms for the capacitors<br>data still off"]
  WAIT --> RISE{"Current over idle + 2.5 A?"}
  RISE -->|"yes"| OC(["Counts as a trip, see 4"])
  RISE -->|"no, or no meter"| DATA["Data on: the lights go on"]
  DATA --> BAD{"Meter live, and this start<br>not from a brownout, crash or watchdog?"}
  BAD -->|"no"| OLD["keep the table from before"]
  BAD -->|"yes"| CAL["current_calibration.h<br>idle 0.5 s, each bulb alone,<br>each branch alone in R, G, B, W<br>0.1 s a step, first 40 ms thrown away"]
  CAL --> FIND["findMissing()"]
  FIND --> MISS["a branch under 30 mA in all colors: gone, E202<br>a bulb under a quarter of the median: dead, E203<br>a spike over 1.5 A in its step: its fuse tripped, E201<br>nothing took anything: E205"]
  FIND -->|"a new branch spiked"| CAL
  MISS --> FIRST{"First start of a new menorah?"}
  FIRST -->|"yes"| SELF["self_check.h: every pixel alone, each color, 70 ms<br>dead under 70% of its neighbours: E206<br>the strip ends after 5 dark ones"]
  FIRST -->|"no"| LOOP(["Main loop, see 3"])
  SELF --> LOOP
  OLD --> LOOP
```

- **Why no calibration after a brownout or crash:** a weak battery would go around forever: measure, drop, restart, measure.
- **A spike restarts the calibration once for each branch that newly spiked.** What was measured before the fuse popped still had that branch's idle current in it.
- **A hard short ends the calibration.** The power isn't coming back.
- **The self-check** runs by itself only once, on a new menorah. After an update or a restart it doesn't. If it is interrupted it tries again at the next start, at most 3 times. The button on the Advanced page starts it by hand.
- **The same checks run every time the lights go on,** not only at the start: off at night, on again, through `mayTurnOn()` and `roseWell()`.
- **Too high a voltage is watched while off too** (Aharon, Jan 1): over 15.5 V for 1 second with the strips' power off (Off, all dark, a cut) is E101 and the box flashes. Too low only counts on the way on and while lit, since without the load it means little.
- **Everything dark counts as off** (Aharon, Jan 1): branches at 0% and no bulb lit (`lightsDark()` in `on_off.h`) for 3 seconds, and `runPower()` stops the data, then turns the MOSFET off 0.1 s later. Any step up goes through the same checks.

## 3. Every frame and every loop

The meter has its own task on the other core and reads the INA226 every 10 ms, so no frame waits for it. The loop and the frame only take what came in.

```mermaid
flowchart TB
  subgraph TASK["power_meter.h, its own task, every 10 ms"]
    R["read shunt and bus voltage<br>INA226 averages 4 x 1.1 ms"]
  end
  subgraph FRAME["Every frame, right before it goes out"]
    P["current_monitor.h<br>should take = pixels x calibration table<br>with gamma, white LED and WLED's limiter"]
    P --> A["does take = average since the last frame<br>15 ms late, the first 4 frames after a pause skipped"]
    A --> RD[("reading: should, does, volts")]
  end
  subgraph LOOP["Every loop round"]
    OCL["overcurrent.h: is the current gone? see 4"]
    WP["power_checks.h, every 0.5 s<br>volts outside 9 to 15.5 V for 3 s?"]
    WB["branch_watch.h: the newest reading, see 5"]
    STK["power_checks.h, while the MOSFET is off<br>current flowing? E106"]
    KEEP["every 3 s: does the INA226 still have its setup?<br>every 5 s: does it still have its 16 A limit?<br>no: write it again, and log it"]
    DEAD["no new reading for 1 s, or 5 failed reads:<br>meter not live, E301, look again every 60 s"]
  end
  R --> A
  R --> OCL
  R --> WP
  RD --> WB
  WP -->|"yes"| CUT["MOSFET off, E101 severe"]
  CUT --> BACK{"right again for 30 s?"}
  BACK -->|"no"| BACK
  BACK -->|"yes"| AGAIN(["On again, through the start checks of 2"])
  HOLD["shared.powerCut or powerSettles:<br>nobody judges current or voltage"] -.-> WP
  HOLD -.-> WB
```

- **The voltage range while lit is the same as at the start.** The 3 s let a car's starter pass. The 30 s stop a weak battery from going on and off under the load.
- **Under 2 V** is read as the meter's wire missing (E104), not as a wrong voltage.
- **Reading the limit back never touches ALERT.** Reading the ALERT register (6) would clear the latch, so only overcurrent.h does that, after it has pulled its own pin low.
- **Battery hint:** a start voltage that isn't a 12 V supply, and a slow fall of 80 mV or more over 10-minute averages, marks it as likely a battery. Only the page uses that.

## 4. After too much current

The hardware cuts first. The firmware only decides what comes after.

```mermaid
flowchart TB
  HW["Over 16 A while lit<br>INA226 ALERT latches low, the driver turns the MOSFET off<br>no firmware involved, 9 to 18 ms"] --> GONE{"overcurrent.h: current under 60% of idle<br>while the lights are on?"}
  INR["Over idle + 2.5 A right after turn-on, see 2<br>too little for ALERT"] --> CUTI["firmware cuts its own pin"]
  CUTI --> TRIP
  GONE -->|"yes"| PIN["pull the MOSFET's own pin low first,<br>then read register 6, up to 3 tries"]
  PIN --> AL{"ALERT flag set?"}
  AL -->|"no"| NC["not a trip: power back on<br>E105, nothing takes current<br>don't cut again for 60 s"]
  AL -->|"yes"| TRIP["TRIPPED, E103 severe<br>power off, wait 2 s"]
  TRIP --> RET["power on once more"]
  RET --> AGN{"too much again within 1 s?"}
  AGN -->|"yes"| HS(["Hard short, E102 severe<br>no power until a restart"])
  AGN -->|"no"| OK(["Lights on<br>for 15 s a branch that is gone counts as damaged, E201"])
```

- **Order matters:** the pin goes low before register 6 is read. Reading clears the latch, so the other way around the power would come straight back.
- **From the trip to the end of the retry,** `shared.powerSettles` is set and nobody judges current or voltage.
- **The 5 A polyfuse** in a port takes seconds to trip. A hard short in one branch can still reach 16 A first, and then ALERT cuts everything. A smaller overload only trips that polyfuse: not a trip for overcurrent.h, it shows as a branch gone after a spike, see 5.

## 5. Is a branch or a bulb missing?

`branch_watch.h` decides. It has no pins and lights nothing, it only reads what current_monitor.h leaves each frame.

```mermaid
flowchart TB
  RD[("reading: should and does")] --> D{"off by more than 60 mA,<br>or 3% of the total, for 600 ms?"}
  D -->|"no"| N(["normal"])
  D -->|"takes less"| SUS["suspects: the branch whose share is missing,<br>frame after frame, then others that fit"]
  SUS --> PR["branch_probe.h: that branch dark for 2 frames<br>or a flash if it changes under 150 mA"]
  PR --> DROP{"current dropped by its share?"}
  DROP -->|"yes, still there"| NEXT["next suspect<br>none left: E204, look again in 30 s"]
  DROP -->|"no, it is gone"| WHY{"why?"}
  WHY -->|"a spike over 1.5 A within 2 s,<br>or 15 s after a trip"| DMG["damaged: its own fuse tripped<br>E201 severe, the fuse resets once it cools"]
  WHY -->|"its dark LEDs still take current"| ND["power but no data<br>E209 minor: data wire or first LED"]
  WHY -->|"else"| GN["gone, E202<br>alarm stripes on the menorah"]
  GN --> RE["tested again every 2 s<br>back: E207, plugged in while on"]
  D -->|"takes more"| HI["each branch dark in turn, 3 times to be sure"]
  HI -->|"one doesn't go down by its share"| DMG
  HI -->|"all do"| LK{"over 3 A too much for 1 minute?"}
  LK -->|"yes"| E208(["E208 severe: a leak across the wires<br>the lights stay on"])
  D -->|"a small drop, one bulb's worth"| BL["test the bulb that fits best, once<br>gone: E203 minor"]
```

- **Only 1, 2 and the voltage while lit ever keep the lights off.** Everything in 5 only tells. It never changes what the owner set, and a test is two frames painted over the picture.
- **Nothing in 5 runs** without a table, without a meter, while the lights are off, or while the power settles after a trip.
- **The calibration's findings need no test.** A branch it found missing is gone already.

## The clock

Not a safety layer, but the timer, By date and power save depend on it.

```mermaid
flowchart LR
  PH["Phone, each time the page connects"] --> SET["setClock()"]
  NET["Internet time, when on Wi-Fi<br>for 24 h after it the phone only sets the zone"] --> SET
  SET --> BC["Board clock<br>last time + ESP32 millis()"]
  SET --> RTC["RTC chip, DS3231<br>keeps it while the plug is out"]
  RTC -->|"at every start, then once an hour"| BC
  RTC -.->|"made-up date, never synced:<br>a stopwatch for the timer only"| USE
  BC --> USE["timer, By date, power save"]
```

- **No RTC, or it stops answering:** the board clock runs on millis() from the last sync. After a power loss without an RTC the time is unknown until a phone or the internet brings it.
- **After a restart** the RTC's time is used as soon as the board starts, if a phone or the internet set it once: the 24-hour timer goes on where it was and catches up on nights that went by, without waiting for a phone.
- **An RTC that never got the real time** gets a made-up date from 2001 so that it runs. Only the 24-hour timer uses it, as a stopwatch: it still counts through a power loss (Aharon, Jan 1). When the first real time comes, the timer is saved again in real time. A saved time from another count (the battery was empty) is dropped, and the timer counts 24 hours from the start. At the next start, a lost date means the battery is empty (E303).

## The numbers

All are guesses until the prototype. Tune = it can be changed on the Advanced page.

| What | Value | Where | Tune |
| --- | --- | --- | --- |
| Voltage window, start and lit | 9 to 15.5 V | power_checks.h `voltLeast`, `voltMost` | yes |
| Wrong voltage while lit, before the cut | 3 s | power_checks.h `VOLT_WAIT` | no |
| Right again before the power comes back | 30 s | power_checks.h `VOLT_HOLD` | no |
| Under this it's a missing wire, not a wrong voltage | 2 V | power_checks.h `NEARLY_NONE` | no |
| Capacitors fill, MOSFET on to data on | 60 ms | power_switch.h `inrushWait` | yes |
| Too much after the rush | 2.5 A over idle | power_checks.h `inrushMost` | yes |
| MOSFET stuck on | 200 mA over the box | power_checks.h `stuckMost` | yes |
| What the box takes | 100 mA | current_calibration.h `boxTakes` | yes |
| ALERT limit in the INA226 | 16 A | overcurrent.h `tripAt` | yes |
| Off after a trip | 2 s | overcurrent.h `tripWait` | yes |
| Trip again within, for a hard short | 1 s | overcurrent.h `tripLooks` | yes |
| A branch gone after a trip counts as damaged | 15 s | overcurrent.h `FRESH_BREAK` | no |
| Limit read back / setup read back | 5 s / 3 s | overcurrent.h `ARM_CHECK`, power_meter.h `SETUP_EVERY` | no |
| Meter read every | 10 ms | power_meter.h `readEvery` | yes |
| Meter late by | 15 ms | current_monitor.h `meterLag` | yes |
| Smallest difference / share of the total | 60 mA / 3% | branch_watch.h `watchLeast`, `watchPercent` | yes |
| How long it has to be off | 600 ms | branch_watch.h `watchSteady` | yes |
| Nothing found: look again after | 30 s | branch_watch.h `watchAgain` | yes |
| Test length | 2 frames | branch_probe.h `probeFrames` | yes |
| A test must change at least | 150 mA | branch_probe.h `PROBE_LEAST` | no |
| Spike before a fuse trips / how close | 1.5 A / 2 s | branch_watch.h `SPIKE_MOST`, `SPIKE_NEAR` | no |
| Leak | 3 A too much for 1 min | branch_watch.h `LEAK_MOST`, `LEAK_FOR` | no |
| Spike in a calibration step | 1.5 A over idle | current_calibration.h `FUSE_SPIKE` | no |
| A branch is missing under | 30 mA, all colors | current_calibration.h `leastBranch` | yes |
| A bulb is dead under | a quarter of the median bulb | current_calibration.h `findMissing()` | no |
| Calibration step / settle / idle | 100 / 40 / 500 ms | current_calibration.h | yes |
| Self-check per pixel | 70 ms | self_check.h `pixelTime` | yes |
| A pixel is dead under | 70% of its neighbours | self_check.h `deadBelow` | yes |
| A strip ends after | 5 dark pixels | self_check.h `ENDS_AFTER` | no |

## Still open

- **ALERT as a 15.5 V cut** (proposed): the INA226 can't do that and the 16 A cut at once, see 1.
- **Input TVS with a 26 V standoff and a 40 V step-down** (proposed): today's TVS value isn't written down anywhere in the repo.
- **An input overvoltage-cut chip** for shipping units (proposed).
- **The ALERT wire** isn't on the Jan 1 diagram. That ALERT really turns the MOSFET off, and that the Nano's pin can't win against it, is the first thing to check on the board.
- **16 A** against the main fuse, the supply and the MOSFET, and how it works together with the 5 A polyfuses, which are slower.
- **The shunt:** R002 is assumed. Every current number is wrong by the same factor if it isn't.
