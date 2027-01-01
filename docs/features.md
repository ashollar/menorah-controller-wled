# Features

By the grace of G-d.

Every feature of the color menorah controller: what was decided, how it works, and how to know that it is right. This file is the only copy. Change it in the same commit as the code.

**Decision:** Decided, Suggested (in the code, waiting for Aharon's yes) or Cut.  
**Build:** Not started, In preview (works on the page only), In firmware (written and it builds), Passed (works on a real menorah) or Problem.

To add one, copy a block and put it in its area. "In the code" is only for what someone changing it has to know. Open questions are in [HANDOFF.md](../usermods/menorah/HANDOFF.md).

## Nights

Counting the nights, by sensor, timer or hand.

### Night count 0-8

**Decided** · In firmware · Waits on: 9 branches

Shamash is on whenever any other bulb is on. Night 1 is at the far right, seen from the front.

**Right when:** All 9 states show the right bulbs.

### Night moves on at sunset

**Decided** · In firmware · Waits on: The LTR390 outside, to find the threshold

UV sensor sees day turn to night and adds one night, always, also when someone set the night by hand that day (Aharon, Dec 30). The timer does the same. Blue light on the box is solid in this mode. It stays off until a threshold is set, on the Advanced page under Sensors: type it, or press Use the UV of right now at the moment that should count as sunset. UV because street lights and the menorah itself give almost none.

**Right when:** Right for 7 days outdoors, cloudy days included.

**In the code:** `firmware/sensor.h`. The chip is an LTR390 on the two shared wires, see Sensors on two wires. The threshold is `sunLevel` in `shared.h`, set with POST /menorah `sl`, in the chip's own UV counts. Without it, "At sunset", eco and dimmer do nothing. The 10 minutes and the 1.2 in `sensor.h` are guesses.

### 24-hour timer

**Decided** · In firmware · Waits on: Next flash

Used in place of the sensor. The 24 hours count from the button press. Blue light on the box breathes in this mode. Set on the box or in Setup on the homepage, never on the remote.

After a power loss it goes on where it was, and catches up on nights that went by, as soon as it knows a time. The clock chip's time counts too, also the made-up date of a chip that never got the real time, because it still counts seconds while the plug is out (Aharon, Jan 1). When the first real time comes, the timer is saved again in real time. If what was saved and what the chip says don't belong to the same count (the battery was empty, or the real time came and the plug went out within seconds), it counts 24 hours from the start again. Without a chip it waits for a phone.

**Right when:** Moves on within 5 minutes of 24 hours.

### By date

**Decided** · In firmware · Waits on: A clock chip on the prototype

A fourth choice under When the night moves on (Aharon, Dec 30). The menorah knows by itself which night of Chanukah it is, and lights that candle at the time the owner sets. The lights go on too, if they were off. Friday and Saturday night have their own time, so Friday is before Shabbos and Saturday after it. That part and the starting times (5:30, 4:00 and 6:15 PM) are Claude's suggestion. Without a clock chip the button shows greyed out, with a line that it needs one (Aharon, Jan 1). If it is already on, it stays usable. Before Chanukah it is night 0, after night 8 everything stays on for a month. Changing the night by hand works, and the next candle puts it right again.

Under the four choices the page says when the next night comes (Aharon, Jan 1): by date the night and the time, every 24 hours the time the timer gets there (tn from the menorah, seconds), at sunset which sunset, by hand the moon button.

**Right when:** Lights candle 1 on the right evening after months in a closet, without a phone. Friday before the set time, Saturday after it.

**In the code:** `firmware/calendar.h`, dates from `docs/chanukah-dates.csv` through `make_page.py` (`firmware/chanukah.h`). The phone brings the time zone along with the time, the one of December. `clock.h` finds the chip by its address: DS3231 or DS1307, and PCF8563. Another kind has to be added there. Never tried with a real chip.

### After night 8

**Decided** · In firmware · Waits on: Next flash, 9 branches

Everything stays on. It stays on night 8, all the bulbs and branches lit, until someone sets another night. Decided Dec 30.

**Right when:** Night 8 is still fully lit two days later.

### Daytime

**Decided** · In firmware · Waits on: Next flash

Lights stay on by day, unless power save is on and says off.

**Right when:** Stays lit for 2 days with power save off.

### Remember after power loss

**Decided** · In firmware, but not the clock chip · Waits on: Next flash, clock chip

Night, mode, delay, effect, colors and brightness are saved. Speed and intensity are not: every effect starts at its own default. Keeps the clock chip and coin battery from the regular box, so it knows how long it was off and the night stays right. The clock chip is a DS3231 (Aharon, Dec 31), in the firmware since Dec 30, not tried yet. With one, the 24-hour timer goes on at once after a power loss, even before any phone has set the time, see 24-hour timer. Without one, it goes on where it was once a phone opens the homepage.

**Right when:** Pull the plug 20 times, and once overnight. Right every time.

**In the code:** The chip is in `clock.h`. Nothing catches up on missed sunsets yet.

### Delay setting

**Decided** · In firmware · Waits on: Buttons, 9 branches

Press green within 10 seconds of turning on sunset or 24-hour mode. Each press adds 1, up to 8, then 0. The bulbs flash the number, and the center bulb always flashes. Ends after 10 seconds with no press.

**Right when:** Bulbs show the right number, then go back to tonight's.

### What the delay does

**Decided** · In firmware · Waits on: Next flash, UV sensor

24-hour mode: adds that many hours to the first cycle only. Sunset mode: skips that many sunsets, for setting up days early. Goes back to 0 when the mode is turned off.

**Right when:** Delay 2 moves on after 26 hours, then every 24. In sunset mode, it skips 2 sunsets.

## Lights

Bulbs, strips, shape and brightness.

### Branches lit every night

**Decided** · In firmware · Waits on: 9 branches

Only the bulbs count the nights.

**Right when:** Branches run on night 0 and night 8.

### Branch brightness

**Decided** · In firmware · Waits on: One branch

0-100% in steps of 20%. Bulbs stay on, even at 0%. WLED dims everything together, so this needs our own code.

**Right when:** Bulbs look the same at every step.

### Everything dark cuts the power

**Decided** (Aharon, Jan 1) · In firmware on next · Waits on: The MOSFET on the prototype

When the branches are at 0% and no bulb is lit, from the box, the remote or the app, the strips' power goes off after 3 seconds, as it does for Off. The 3 seconds are for sliding through 0%. Any step up turns it back on through the same checks as Off to On. While it is off, a branch taken off can't be noticed and the alarm can't go, the same as Off. A branch plugged in while the power was off is no "plugged in while on" (E207).

**Right when:** 0% with no bulbs takes only what the box takes, and 20% comes back within a moment.

### Bulb dimming setting

**Decided** · Not started · Waits on: Bulb, WS2811 module

Starts as on/off. Can be switched to dimmable without new code.

**Right when:** On/off: no flicker for 1 hour. Dimmable: smooth fade.

### 4 matched strips per branch

**Decided** · Not started · Waits on: Strip samples, branch board

All 4 strips show the same thing from one data line.

**Right when:** Match with no flicker for 1 hour at full cable length.

### All 10 data lines together

**Decided** · In firmware · Waits on: Next flash, 9 branches

8 branches, the stem, and the removable top, each on its own line. A classic ESP32 has 8 standard LED outputs, so the last 2 use a second method.

**Right when:** 30 frames a second, no glitches.

### Effects follow the real shape

**Decided** · In firmware · Waits on: Measured branch and strip lengths

Every pixel knows its place on the menorah. Sizes come from the simulator.

**Right when:** A left-to-right wipe is a straight line.

### Menorah size presets

**Decided** · In firmware · Waits on: Pixel counts for both

On the Advanced page. Color menorah only for now: 10 ft and 6 ft. Same firmware for both, set at the factory. The 10 ft has a two-section stem (main stem and removable top), so 10 data lines. The 6 ft has a one-piece stem, so 9. Changing size clears calibration.

**Right when:** Effects look right on both sizes. Switching size on one controller works with no new code.

### Power save

**Decided** · Written, not on the board yet · Waits on: UV sensor or clock chip

In Settings, in the Battery section, for a power supply too (Aharon, Dec 31). It takes the place of the old eco, off after 5 hours. A schedule of rows, and each row says: power on or off, brightness, bulbs on or off. Power off cuts the strips' power, so they take 0 A.
- Day / night: Day, Night (so many hours after nightfall, 5 to start with), Late night. What night is comes from "When the night moves on": at sunset or by hand = the UV sensor, every 24 hours = each round of the timer begins at nightfall, by date = when the candles are lit. The last two count a night as 15 hours, on the Advanced page.
- Clock times: up to 6, each lasts until the next.

Eco on the box (green) turns the same thing on: day / night, off by day. The other rows stay as they were set. A change by hand, also on or off, stays until the next row begins. Turned off, the brightness from before comes back. If it can't know the time of day, it does nothing, and the page says why.

**How much it takes.** Every row shows its amps: what the effect that is on takes on average, times the row's brightness, plus tonight's bulbs, plus what the dark LEDs take. The average is collected while the effect plays, from the pictures and the measured table, over exactly one cycle. Every effect says how long its cycle is ("cycle" in effects.json): seconds, "round", "stripes", or "random". Random ones count until the average moves less than 2% in a second, 30 seconds at most. After that it goes on and gets better, because slow ones like Aurora stop moving too early (28% off on the made-up menorah, 2% after a minute). Nothing is calculated without playing it: an effect that never played says so (Aharon, Dec 31). The controller's own current is not counted while the lights are off.

**How long a battery lasts:** what the protection level leaves of the capacity, divided by the average. With the sensor by whole days of 15 hours night and 9 hours day, with a timer or times counted from now.

**In the code:** `firmware/saving.h` (the schedule), `firmware/effect_draw.h` (the average), `page/js/battery.js` (the rest).

**Right when:** Right for 3 nights. A battery lasts as long as it said, give or take a fifth.

### Pop-ups

**Decided** · Written, not on the board yet · Waits on: Next flash

Messages that matter lie over the page (Aharon, Dec 31): a new version, everything that is wrong, and parts that are missing. One at a time, the most urgent first, the next one when it is closed. Closed stays closed until it happens again, and it goes away by itself when the problem is over. Errors have a code, the same one is in the log: [error-codes.md](error-codes.md). A missing clock chip or power meter shows some seconds after the page opens. Nothing shows while something is being measured, updated or calibrated.

**In the code:** `page/js/popups.js`. A new message: `popSet(id, message)`.

**Right when:** Unplug a branch: the message is there within 3 seconds, and gone when it is back.

### Error levels

**Decided** · Written, not on the board yet · Waits on: Next test build

Aharon, Dec 31. Everything that can be wrong is severe, minor or app only. Severe flashes the box until it is over. Minor flashes it for 3 minutes after the plug goes in, until it is over or someone presses Got it. Got it is saved on the menorah, so it counts for every phone, and it comes back when something else is wrong with the same thing. App only never flashes. Which is which: [error-codes.md](error-codes.md).

The meter, the time and the light each have one status that says whether it works right now: `meterLive`, `clockLive` and `uvLive` in `firmware/chips.h`. Only its own module sets it, and everything that depends on it does without when it is false (Aharon, Dec 31). The power checks are only a second layer: when the meter stops, the menorah goes on, also after it has measured a wrong voltage.

A branch that comes back while the menorah is on was plugged in with the power on, and that can damage parts. It only pops up in the app, the box doesn't flash for it (Aharon, Dec 31).

A missing power meter or clock chip is minor. No UV sensor is no error: At sunset can't be picked then, the app says why, and the blue light on the box stays off. A MOSFET that is stuck on is severe: more than 200 mA over what the box takes, for 0.6 seconds, while it should be off. It is also looked at before the lights go on.

**In the code:** `firmware/errors.h`.

**Right when:** Pull the clock chip's wire: the box flashes at the next start, and not anymore after Got it.

### Full self-check, dead LEDs and strip lengths

**Decided** · Written, not on the board yet · Waits on: A try on real strips

Aharon, Dec 31. Started from the Advanced page (it was in Settings until Dec 31). It lights every LED alone, in every color, and measures it. So it finds dead LEDs and colors, and how long each strip really is: it goes on until 5 LEDs in a row don't light. Dead LEDs are a minor error until a check finds none.

A branch has two strips on one data line, and one can be longer. That isn't a dead LED: an LED is only compared with its neighbours on the same stretch. The length is that of the longer one.

One LED takes a few mA, and one short look is lost in the noise of the meter now and then. So what looks dead is looked at up to two more times, 4 and 16 times as long. Dead is less than 70% of what the neighbours take, `deadBelow` in Tune. It was 40% at first, but with two strips an LED that is dead in one of them still takes 50%. Only an LED that was looked at again can be dead: on Dec 31 a good one was called dead because the new looks moved its neighbours. All dark is the average of the last looks of a branch, so one bad look at it doesn't move 16 LEDs. On the made-up menorah no good LED is called dead in 120 tries, but one color that is dead in only one of the two strips is missed about 1 time in 17.

It takes 4 to 10 minutes on the made-up menorah, by size and by whether there is a white LED. Lengths are only used when someone presses Use these lengths.

It runs by itself only once: at the very first start of a new menorah (Aharon, Dec 31), not after updates. A menorah in use that gets this version by update doesn't count as new. A hard reset forgets every self-check, so after one it runs again like on a new menorah (Aharon, Jan 1). After the one that runs by itself comes the visual check. Then a length within 10% of the preset is used, the others are only shown. It is skipped without a power meter, and waits for the next start after a crash or a voltage drop. Interrupted: again at the next start, 3 times at most in all.

**In the code:** `firmware/self_check.h`.

**Right when:** It finds the real lengths, and no dead LED on a menorah where every LED lights.

### Troubleshooting page and support file

**Decided** · Written, not on the board yet · Waits on: Next test build

Aharon, Dec 31. A button in Settings opens it: everything that is wrong now, also what someone pressed Got it for. Then what is set in a way that can look broken, with a button to change it: lights off, low brightness, power save, locks, paired remotes, a night that can't move on. Start again, hard reset, and the files for support.

The support file is one JSON file with the log, the setup, the measurements, the last self-check and the status. No Wi-Fi names or passwords.

**In the code:** `page/js/help.js`.

**Right when:** The file downloads on a phone, and nobody can find a Wi-Fi name in it.

### Alarm when a branch is taken

**Decided** · Written, not on the board yet · Waits on: Next test build

Aharon, Dec 31. Off by default. A branch disappears while the lights are on: the others show black and yellow stripes that trade places every second, until it is back, someone turns the lights off, or 2 minutes are over. Not for a damaged branch, and not for one that was missing at the start.

**In the code:** `firmware/alarm.h`.

**Right when:** Pull a branch: the stripes start within some seconds, and stop when it is back.

### Battery

**Decided** · Written, not on the board yet · Waits on: Power meter

Power supply or Battery, always set by hand. Battery asks for the type and the capacity right away. Only 12 V. Protection level: how much stays in it. Low, medium, high = 10, 20, 30% for LiFePO4 and lithium-ion, 50, 60, 70% for lead-acid (chosen by Claude, Aharon left it open). Custom (Aharon, Jan 1): the owner's own percent, 5 to 95. Choosing it starts at what Low keeps and shows a warning pop-up once: running a battery lower than its maker allows can damage it for good. Setting less than Low keeps for that type warns again, with a button to go back to Low's number. The firmware keeps it as a fifth number in the battery setting ("1,0,1000,3,15"). Whatever is set here, the strips are cut at 9 V, see Error levels. It only counts for how long it lasts: turning everything off at that point is not written yet.

If it looks like a battery, the homepage asks once: at the start the voltage isn't the one of a 12 V supply (over 12.4 or under 11.7 V), and later it goes down by 0.08 V, slowly and only down. It never sets anything by itself.

**In the code:** `lookForBattery()` in `firmware/power_checks.h`, `page/js/battery.js`.

**Right when:** It asks within a few hours on a real battery, and never on the supply.

### Removable top section

**Decided** · Not started · Waits on: Joint connector, exact length of the top section

The shamash and about a foot of the stem come off. Only 3 conductors cross the joint: power, ground and the top's own data line. The top is wired like a short branch: bulb first, then strips. The light should look continuous across the joint. With the top off, everything else keeps working.

**Right when:** A pulse climbs the stem with no visible jump at the joint. Take the top off while running: the rest keeps going. Put it back: it works again, nothing burns.

### Built-in LED count per section

**Decided** · In firmware · Waits on: Real strip counts for both sizes

Each preset holds the number of pixels in every section, not counting pixel 0, the bulb. The main stem of the 10 ft has no bulb, so its strip starts at pixel 0. Calibration adjusts from these numbers. Estimates from the drawing at 60 LEDs a meter: 10 ft: top 18, stem 143, nights 1 and 8 110, 2 and 7 83, 3 and 6 55, 4 and 5 28. 6 ft: stem 92, nights 1 and 8 66, 2 and 7 49, 3 and 6 33, 4 and 5 16.

**Right when:** The last LED of every section lights, and none are left over.

## Effects

What the lights do. The list is in [effects.md](effects.md).

### Effects in the firmware

**Decided** · In firmware · Waits on: Next flash, a strip. Check the speed on the heavy ones: Fireworks and Growing tree

Each kept effect is rewritten in C++ as a normal WLED effect, using WLED's own speed, intensity and colors. All 79 are written. A test compares each one with the preview, LED by LED: they match on both sizes. They build, but aren't flashed yet. The board still has the 18 from Dec 29, and 6 of those are cut. First strip test Dec 29: mostly works, some colors off, being looked into.

**Right when:** Matches the preview, at 30 frames a second.

**In the code:** Heavy ones to look at first: Fireworks, about 5 times the work of Bonfire, then Growing tree, 3 times. Nobody measured yet how many pictures a second the board makes.

### Only Count the nights changes the bulbs

**Decided** · In firmware · Waits on: 9 branches

In every other effect the bulbs simply show tonight's number. Count the nights lights the shamash, then night 1 onward, right to left, and stops at tonight's number. Only in its first round, after that the bulbs stay on. On the board from the next flash.

**Right when:** Stops at tonight's bulb on nights 1, 4 and 8.

### Our effects replace WLED's

**Decided** · In firmware · Waits on: Next flash

Only Solid and our effects are in the list. WLED's own effects are in the firmware again since Dec 30, so its code stays untouched, but our add-on takes them off the list when the menorah starts. Both together don't fit: WLED has room for 255 and brings 219. Each of our effects is its own WLED effect. Its WLED number is its number on the homepage, and numbers are never reused, so saved settings stay right.

**Right when:** Only Solid and our effects are in the list. Every kept effect plays from the homepage and the remote.

### Demo mode

**Decided** · In firmware · Waits on: Next flash, 9 branches

Plays one round of every effect in random order, each in a color theme that suits it. Shuffles again each time through and runs until stopped. The settings from before come back when it stops. 

The menorah runs it by itself, so it goes on when the phone is gone, and starts again after a power loss (Aharon, Dec 30). On the page it is a card named DEMO, in big letters with no picture, first in All effects. It can go in My effects, and then the remote reaches it too. Picking another effect ends it and brings the old theme back. Picking a color or a theme ends it and stays on the effect that shows. Off pauses it. A round takes about 11 minutes.

**Right when:** Runs a full round on the real menorah with no phone near it, then restores the old settings.

**In the code:** `firmware/demo.h` keeps the time and has the themes, `apply.h` does the rest. `page/js/demo.js` plays it in the preview. Its number is 136, but it is not an effect of its own. "demo" in `effects.json` says which themes suit an effect, and the `match` test checks that page and firmware agree.

### Favorites

**Decided** · In firmware on next · Waits on: Next release

A tile next to DEMO with a big star (Aharon, Dec 31). Plays all of My effects over and over, in their own order. In the owner's colors, and another theme doesn't stop it. Each one for at least 30 seconds, and always to the end of a round. Those last two are Claude's choice. The menorah runs it by itself, also after a power loss. Stop brings back the effect from before. S3 and S4 stop it and go on from the effect that shows. It has no star of its own.

**Right when:** Runs through all the favorites without a phone, and changes when the list changes.

**In the code:** The demo's own code with `shared.favorites` on, in `firmware/demo.h` and `apply.h`, number 139. POST /menorah `dm=1&df=1`. In the preview `page/js/demo.js`.

### Background color on dark effects

**Decided** · In firmware · Waits on: Strip samples

Color B at full fills in behind effects that would leave most of the menorah black: Rise, Comets, Lighthouse, Count the nights, Bumper lights, Searchlights and Twin travelers. These draw only in A, so nothing gets lost in the background. Palette rays gets a dim version of its own colors. Charge up has a midnight blue background. Setting B to black gives a black background. Left dark on purpose: Embers, Fireworks, Confetti.

**Right when:** On real strips at night, the effect stands out from the background in every built-in theme.

### Effects as files, no rebuild

**Decided** · Not started · Waits on: Choosing the recipe format

Asked for Dec 30. For trying new effects without building and flashing each time. One JSON file per effect, stored on the controller next to WLED's own files (cfg.json, presets) and uploaded over Wi-Fi at 4.3.2.1/edit. Each file is a recipe, not frames: shapes, colors, paths and timing. A player built into the firmware once reads it and draws it with the same LED position map as our other effects. The exact format isn't chosen yet. A bad file is refused, never a crash. A kind of motion the recipe can't describe still needs a rebuild.

Watch out: a normal flash erases the whole board, these files too. The keep option in REMOTE FLASH.bat should leave them, not tested.

For our own testing for now: customers uploading effects is still cut. Keep the format strict and explained on one page.

**Right when:** A new effect file plays within a minute of uploading, with no rebuild. A broken file is refused and the lights keep running.

## Remote

The 12-button remote.

### Remote works with no pairing

**Decided** · In firmware · Waits on: Remote

Every remote works with every menorah, straight from the box.

**Right when:** New box and new remote work with no setup, with and without Wi-Fi.

### Optional remote pairing

**Decided** · In firmware · Waits on: 2 remotes, 2 controllers, next flash

In Settings, for owners with more than one menorah. Off until used: every remote works. Press Pair a remote, then ON on that remote within 30 seconds. After that only paired remotes work, up to 4. Remove one, or let any remote work again. The page always works. A hard reset clears it.

**Right when:** 2 menorahs side by side, each paired with its own remote: each remote changes only its own menorah, also after a power loss.

**In the code:** `page/js/pairing.js` and `firmware/remote.h`. Other remotes are ignored but still show in the log.

### Remote: on, off, brightness, night

**Decided** · In firmware · Waits on: Remote

ON, OFF, large sun, small sun. Moon steps the night 0-8.

**Right when:** All 5 keys work from 50 ft.

### Remote: S3 and S4

**Decided** · In firmware · Waits on: Remote

Back and next through My effects.

**Right when:** Follows the list order on the homepage.

### Remote: S5 and S7, colors

**Decided** · In firmware · Waits on: Remote

New layout, Dec 30. S5 steps color A and S7 steps color B through 9 basic colors, both on the bottom row. Never the same color on both. On a theme with more than two colors, pressing either one drops the extra colors, so the remote always works with two. The board still has the old layout (S1 and S2) and keeps the extra colors until the next flash.

**Right when:** Homepage shows the new color right away.

### Remote: S1, S2 and S6

**Decided** · In firmware · Waits on: Remote

New layout, Dec 30. S1 (top middle) is intensity: steps of 10%, and after 100% it starts again at 10%. S2 is faster and S6, right under it, is slower: steps of 10%, stopping at 10 and 100%. 10% speed is a tenth of normal, 50% is normal, 100% is 4 times. Slow effects go up to 5 to 8 times. Effects that flash or flicker stop at 1.85 times. Intensity does much more since Dec 30, in 28 effects where it was weak. The board still has the old layout and 5 steps until the next flash.

**Right when:** Each press makes a change you can see.

### Getting a color theme back by remote

**Decided** · In firmware · Waits on: Preview, next flash

Only from the homepage. The remote just drops the extra colors and doesn't bring the theme back.

**Right when:** After S5 or S7 the menorah has two colors, and picking the theme on the page brings it back.

### Remote: S6

**Decided** · In firmware · Waits on: Remote

Slows the effect down. See Remote: S1, S2 and S6. The timer is not on the remote.

**Right when:** Does the chosen job.

## Box

The controller box and its buttons.

### 4 buttons on the box, 2 with lights

**Decided** · In firmware · Waits on: Buttons

Corrected Dec 30: only blue and green have a backlight. Night and brightness are plain buttons. Same look and use as the regular model. Hold blue or green 3 seconds for its second mode, shown by a breathing light. One press turns the mode off.

**Right when:** All press types work with gloves on.

**In the code:** `firmware/buttons.h`. The buttons connect to ground (Aharon, Dec 30). It assumes that the lights are on when the pin is high. On a regular ESP32, pins 34 and up are skipped for buttons: without a resistor they would press by themselves.

### What each box button does

**Decided** · In firmware · Waits on: Buttons

Blue, with light: sunset or 24-hour. Green, with light: eco, which is power save by day and night, off by day, and sets the delay. Something wrong: both lights flash, see Error levels, and the app says what it is (Aharon, Dec 31). Holding green does nothing: dimmer at night is dropped (Aharon, Dec 31). Brightness, no light: steps 100 to 0%. Night, no light: steps the night.

**Right when:** Someone new works it without help.

### Protection from a wrong plug-in

**Decided** · Not started · Waits on: Pogo connectors, fuses

Pogo connector pins can't change, so the electronics must survive reversed or shifted pins. Method not chosen.

**Right when:** Nothing burns, and it works after.

### Reset

**Decided** · In firmware · Waits on: Buttons

Hold green and blue together for 10 seconds. All lights flash 5 times. Does exactly the same as Hard reset on the homepage: everything back to new except the strip type and the log. The size switch decides the size again, and the self-check results are forgotten, so the menorah checks itself again like a new one, then shows the visual check (Aharon, Jan 1).

**Right when:** Box starts fresh, and a phone and remote still connect.

### Dead clock battery warning

**Decided** · Written, not on the board yet · Waits on: Clock chip

A new chip that was never set says the same as one with an empty battery. So at its first start the firmware gives it a made-up date (Aharon, Dec 31), January 1, 2001, and from then on it runs. If it has lost that at a later start, the battery is empty. By date only goes by the real time, which the app or the internet brings.

The blue and green buttons flash for 3 minutes when power is connected (the other two have no light). Timing still works from the processor.

**Right when:** Flashes with the battery out, and the timer still works.

## Homepage

The page on the phone.

### Homepage: menorah and remote on top

**Decided** · In firmware · Waits on: Next flash

The menorah always stays in view, even in pop-ups. Below it: the 12-button remote with small badges for current settings, active theme, color themes, all effects, my effects. Settings opens from the button on top of the menorah, or at the bottom.

**Right when:** Page and real menorah match.

### Homepage works with no internet

**Decided** · In firmware · Waits on: Next flash

Most customers have no Wi-Fi at the menorah. Every part of the page is stored on the controller, and carried inside the usermod so a reset can't lose it.

**Right when:** Loads on the menorah's own Wi-Fi in under 3 seconds.

### My effects

**Decided** · In firmware · Waits on: Next flash

A filter on the effects, not a section of its own, and a star on every card says whether it is in the list (Aharon, Dec 30). Tap the star to put it in or take it out. Up to 20. With the filter on, Edit list changes the order. The remote uses the same list, in that order.

**Right when:** Changes reach the remote and survive a restart.

**In the code:** A new menorah starts with `START_MINE` in `effect_table.h`, the same list as `START` in `page/js/state.js`.

### Effects row and its filters

**Decided** · In firmware · Waits on: Next flash

Sideways row of the 79 kept effects. The full list is effects.json, with notes in effects.md. Two filters that work together, as two menus side by side, in place of rows of buttons (Aharon, Dec 30). Show: all, My effects, Chanukah, Nature and fire, Calm, Playful, Patterns. Colors: two colors (A and B), full theme (every color in the theme), fixed colors (themes don't change them). No search box. No effects named after a color theme or program. New: Stripes in 6 directions, Circles and Arrows in 2, each one solid and smooth, all using the whole theme. Also Confetti and Glitter.

**Right when:** Every kept effect plays from the page.

### Speed and intensity per effect

**Decided** · In firmware · Waits on: Next flash

Set only with S1, S2 and S6, on the page or the real remote. No sliders. Every effect has its own starting speed and intensity, and goes back to them each time it is turned on. Changes are not remembered, decided Dec 30. All start at 50% for now. They are "start" in effects.json.

**Right when:** Change the speed, go to another effect and back: it is at its own speed again.

**In the code:** `strength(least, normal, most)` in `effects/_shared` says what an effect does at 10%, 50% and 100%. These flash, and stay at 1.85 times for people who can't take flashing: 2, 21, 60, 71, 72, 77.

### Live colors A and B

**Decided** · In firmware · Waits on: Next flash

The active theme's colors, all in one row and all the same size. Tap one for a pop-up color wheel, with brightness, a slider for white from candlelight to daylight, 9 basic colors and a color code. Swap A and B button.

**Right when:** Menorah changes while you pick.

### Color themes

**Decided** · In firmware · Waits on: Permission to use program names, they are public now

App only, and separate from effects. One sideways row: Add custom, yours, then 13 built in. The first is Two colors: always the last A and B that were set, on the page or with the remote, so its card changes along. Tapping it brings those two back. It starts as yellow on purple, on purpose no country's or party's colors. Blue and white and Gold and white are out as themes of their own (Aharon, Dec 30). A theme is a list of 2 to 6 colors, blended or solid. Rainbow is a normal theme: red, yellow, green, cyan, blue, magenta, blended. Two-color effects use the first two colors. On a blended theme with three or more colors, the two colors slowly move through the theme instead. Themes with clean colors, like Campus, stay on their first two. Solid, Falling blocks and Glitter never move. The theme that's on is stored on the menorah. Themes you make are stored on the phone that made them, for now. The new Rainbow is in the firmware, the board has the old one until the next flash.

**Right when:** Custom theme survives a restart.

**In the code:** `pair()` in `page/js/colors.js`, `colorA()` and `colorB()` in `firmware/effects/_shared.h`.

### Delay and power saving on the homepage

**Decided** · In firmware · Waits on: Next flash

In Settings: sunset, 24-hour, by date or by hand, delay 0-8, and power save. Same rules as the box.

**Right when:** Box and page always show the same settings.

### Menorah's own Wi-Fi

**Decided** · In firmware · Waits on: Next flash, box prototype

Always on, and the main way to reach the homepage. After joining, a tiny page pops up with one button, Open menorah controls. Then the phone is told all is well, so it stays connected. Joining again brings the pop-up back. If no pop-up shows, open 4.3.2.1. Each menorah has its own network name: Menorah- plus the board's number.

**Right when:** iPhone (iOS 26 too), Android, Windows and Mac all open the page within 10 seconds of joining, from 50 ft, and stay connected for 30 minutes.

### QR code to connect

**Decided** · Not started · Waits on: Network name and password plan

Two codes on the box and in the manual. 1: joins the menorah's Wi-Fi, no typing. 2: opens 4.3.2.1, with the address printed under it, in case the pop-up doesn't show. If the owner sets a password, code 1 stops working.

**Right when:** Works on iPhone and Android with the plain camera.

### Clock sync from the phone

**Decided** · In firmware, but not the clock chip · Waits on: Next flash, clock chip

Every time the homepage connects, it sets the menorah's clock to the phone's date and time. Automatic, nothing to press, no internet needed. On a Wi-Fi with internet the menorah also gets the time from there, twice a day (Aharon, Dec 31). For a day after that the phone only brings its time zone, because the internet is right more often. That part is written Dec 30. The clock chip would keep the time while unplugged.

**Right when:** Set by a phone, unplugged overnight, still within 1 minute. Works on iPhone and Android.

### Page follows the menorah

**Suggested** · In firmware · Waits on: Next flash, remote

Changes from the remote or another phone show on every open page within about half a second. Box buttons and the timer will too, once they are built.

**Right when:** Press a remote button with 2 phones open: both update within half a second.

### Measure the current

**Decided** · Written, not on the board yet · Waits on: Power meter, 9 branches

Asked for Dec 31, in place of the self-test. First of the calibration tools on the Advanced page, and at every start by itself if there is a power meter. All dark for half a second, then each bulb alone, then each branch alone in red, green and blue, and white if the strip has a white LED. From right to left, the shamash in its place in the middle, about 0.1 seconds each, 4.5 seconds together on the 10 ft. Then the lights go on as they were set. The 10 ft top and stem are two steps, because the top can be gone without the stem. The table (idle, every bulb, every branch in every color) is saved on the chip and shows on the Advanced page. Without a power meter the start skips it, and the button only lights everything.

A branch that adds nothing is missing (Aharon, Dec 31). The table marks it, but keeps its numbers from before, and the current check hears about it right away. If none of them adds anything, it's the meter, and the old table stays. After a crash or a voltage drop the start skips the measuring, so a weak battery can't make it go around forever.

**In the code:** `firmware/current_calibration.h`, `page/js/current.js`.

**Right when:** The table hardly changes from one start to the next. Unplug a bulb and a strip: a new person spots both.

### Current check

**Decided** · Written, not on the board yet · Waits on: Power meter, 9 branches

Asked for Dec 31. For every frame the menorah works out what the picture should take, from its pixels and the table, and compares it with what it takes. The meter runs on its own, no frame waits for it. The part that measures decides nothing. Another part decides: 0 = normal, 1 to 9 = that branch is gone, from right to left, the shamash is 5, -1 = something is off but it isn't one branch. It leaves that as a request only when it changes, so a message in the app can come once for each time. Now it only shows on the Advanced page and in the log.

How it knows which branch (Aharon, Dec 31): when something is off for 0.6 seconds, so not from a short flicker of a connector, the size of the drop says which branch it could be. Then it tests that one: dark for two frames. If the current follows, the branch is still there, and it tests the next one that fits, like the same branch on the other side. If the current doesn't follow, it is gone. A branch that is dark in the picture already gets a short flash instead, just bright enough to measure. If no test finds it: -1. A branch that is gone is tested again every 2 seconds, nobody sees that, so it notices by itself when the branch is back.

More than one branch gone is -1 too, because the number has room for one. The app and the log name all of them.

Tried on a made-up menorah with uneven strips, noise and a late meter (`nano-flash/menorah-tests/current.cpp`), all effects, 864 times a branch came off: 848 times the right one, after 1.2 seconds, never a wrong one. The other 16 took too little in that effect to be named within 12 seconds. In one more run it said a wrong branch for 0.3 seconds, and then the right one. With an effect that changes every 5 seconds all of them were found. No false alarm. A real menorah will be worse, so the thresholds can be changed on the Advanced page.

**A bulb** (Aharon, Dec 31): when the current drops by what one bulb takes, and stays there for 2.5 seconds, the bulb that fits best goes dark for two frames, once. If the current doesn't follow, that bulb is dead or missing. If it does, nothing is said and it isn't tested again for this. The weak point: all bulbs take about the same, so the size of the drop hardly says which one it is. On the made-up menorah with bulbs that are nearly equal and normal noise it named none of 9, and no wrong one. With bulbs that differ and a quiet meter 9 of 9. The calibration at the start measures every bulb alone, so there a dead one is found for sure: less than a quarter of what the others take.

**A branch that takes too much** (Aharon, Dec 31): more than the picture should take, for 0.6 seconds. Then every branch goes dark in turn for two frames. The one whose current doesn't go down by what it should, or goes down by much more, is damaged. It has to fail that three times. If all of them do what they should, it is "something is off". On the made-up menorah about three out of four are named, 1 of about 140 was the wrong one, the others say something is off.

**A short** (Aharon, Dec 31): the power meter cuts the strips' power by itself when they take more than 16 A (a guess, on the Advanced page), through its ALERT pin, and keeps it off. The menorah notices that nothing goes through, holds the MOSFET off itself, and only then asks the chip, because asking clears the alert. It says "too much current", waits 2 seconds, and gives the power back once. If it trips again within a second: a hard short, the power stays off until the menorah is restarted, by the plug or the button Start again in the app. If not, and a branch is gone within 15 seconds after that, its own fuse went: "damaged" and not "gone". Until all of that is over nobody judges the current or the voltage. **The board needs ALERT wired so that it pulls the input of the driver transistor low, never the MOSFET's gate:** FET 2 is a P-channel MOSFET, and pulling its gate low turns it ON. The parts spreadsheet has it that way. Without ALERT nothing cuts a short but the fuses. The chip keeps the 16 A in its own memory, so a dip in its 3.3 V can make it forget it while it still measures: the firmware reads it back every 5 seconds and writes it again (Aharon, Dec 31).

**A popped fuse** (Aharon, Jan 1): each branch has its own resettable fuse in the box. When it trips, the current jumps for a moment, then that branch takes nothing. While lit: a jump of more than 1.5 A above the picture, then a branch gone within 2 seconds of it, is damaged (E201), not removed. At the start: a jump while one branch lights alone in the calibration marks that branch, and the calibration starts over, because what was measured before it still had that branch in it. The branch is then missing and counts as damaged. The app says the fuse resets once it cools. The power is never cut on purpose to test again. The 1.5 A and the 2 seconds are guesses, reviewed on the prototype.

**Power but no data** (Aharon, Jan 1): a branch that goes dark but still takes what its dark LEDs take has power and no data, like a loose data wire or a dead first LED. It is E209, minor, and the app says to check the plug and the data wire. A branch that takes nothing at all is gone (E202). Too few LEDs to tell the two apart: it counts as gone.

**A leak** (Aharon, Dec 31): the menorah takes about 3 A more than its picture should, for a minute, and flashing the branches one by one found none that does it. That is something like water in a plug, across the wires, which dark LEDs don't stop. It is the severe error E208, the box flashes and the lights stay on. The app says to unplug the branches one at a time until it stops. It is over when the current is normal again. When the flashing does find the branch, it is E201 as before.

**What it can say:** normal, branch gone, branch damaged, branch with power but no data, bulb dead or missing, too much current, something is off, each with the branch if it is one. Next to that there are flags: nearly no current, nearly no voltage, looks like a battery, hard short, wrong voltage, the power meter doesn't answer, no branch took any current in the last calibration. The log says at every start which of the three chips are there, and why a calibration made no table.

**In the code:** `firmware/power_checks.h` looks at the power, `firmware/overcurrent.h` is what comes after a short, `firmware/current_monitor.h` measures, `firmware/branch_watch.h` decides, `firmware/branch_probe.h` does the test, `firmware/power_meter.h` reads the chip.

**Right when:** Take off each branch once while the demo runs: it names the right one. A whole evening without a false alarm. A short on one branch: the others come back, and that one is named.

### Line up the lights (calibration)

**Decided** · In firmware · Waits on: Next flash, 9 branches

On the Advanced page. For each of the 10 sections (9 on the 6 ft): move the light up or down, number of LEDs, and flip direction. A line moves up and down the whole menorah to line up by eye. Cancel, reset one part, or back to factory setup. A master setup can be copied to every unit of that model. Can't fix strips that don't line up inside one branch, since they share a data line.

**Right when:** Line up a crooked test unit in under 5 minutes. The level line looks straight, and light crosses the stem joint with no jump.

### Visual check

**Decided** · Written, not on the board yet

Aharon, Jan 1. The fourth calibration tool, only to look at, and nothing to press: the same code runs by itself after the self-check of a new menorah's first start (and after a hard reset), and from the Calibration page. 10 seconds of level lines a few rows apart (every sixth of the height), all moving up together, 10 seconds of upright lines, all moving left to right, then 10 seconds of the ends of every data line (Aharon, Jan 1, in place of a red dot on the lowest and highest LED): its first and last LED green, red on the one after the last, and red on the last of the LEDs to skip at the start, the buffer before the bulb or the first LED. Never on the bulb, and no red at the start when nothing is skipped. For that part every line is lit one LED longer, with its skipped LEDs too. Red on a strip means it is longer than set, a missing green means it is shorter, green or red in the wrong place means the LEDs to skip are wrong. A crooked branch shows as a bend, a step or a gap in a moving line: that strip needs Line up the lights. Two strips of different lengths on one line show the ends of the set length. After the first-start self-check it waits until the current is measured again on the new lengths. Stop on the page ends it. POST /menorah visual=1 or 0; the page gets vc, the ms since it started, and draws the same in the preview.

First tried as one line at a time with Next and Hold (0.5.7), then many moving lines with a separate ends check (0.5.8). Aharon wanted it non-interactive, the same at the first start and on the page.

**In the code:** `drawTool()` and `startVisual()` in `firmware/tools.h`, `stepVisual()` in `firmware/self_check.h`, the end of `page/js/line_up.js`.

### Sensor graphs

**Decided** · Written, not on the board yet

Aharon, Jan 1. A card on the Advanced page, Sensors & clock: line graphs of voltage, current and UV for the last 10 minutes, with the newest value and the highest and lowest. The page keeps a point every 2 seconds from what it reads anyway, only while it is open, so the menorah's memory isn't touched. Made-up readings from the sensor test show too. A longer history kept on the menorah is not decided.

**In the code:** `page/js/graphs.js`.

### Sensor test

**Decided** · Written, not on the board yet

Aharon, Jan 1. A card on the Advanced page, Sensors & clock: made-up voltage, current, UV and date and time. They go into the same values that the real chips fill (Aharon: "it feeds the same global variables"), so every check after them works as usual: power_meter.h puts the volts and amps into its totals as if the chip had read them, sensor.h the UV, and clock.h hands out the made-up time from clockNow() while the clock chip keeps the real one. An empty box keeps the real reading. Without a meter, a made-up current comes with 12 V and a made-up voltage with 0 A. It ends by itself after 10 minutes and at a restart, since it is only in memory, and Stop on a bar at the top of every page ends it sooner. The hardware 16 A cut-off in the meter still only reacts to the real current. POST /menorah fake=1 with fv (mV), fi (mA), fu (UV), fz (seconds since 1970), fake=0 to end; fk in the state is the seconds left. Written to the log.

**In the code:** `fakeNow()` in `firmware/requests.h`, `readMeter()`, `readUv()`, `runClock()`, `page/js/sensor_test.js`.

### Advanced page

**Decided** · In firmware · Waits on: Next flash

A page of its own, opened from the bottom of Settings, with a warning on top. Only for factory settings and technical things, decided Dec 30. Since Jan 1 it is a menu (Aharon's Job 2, first part: today's settings, the new options come page by page): Menorah & strips (size, strips, technical settings), Calibration (measure the current, count LEDs, line up the lights, visual check, self-check), Current check, Sensors & clock, Pins, and Firmware & reset (log, any version, export setup, hard reset). Each button opens its page, and ← Advanced or the phone's back button goes back to the menu. The factory code opens all of them, and leaving Advanced locks them again. The menorah stays in view.

**Right when:** Opens and goes back to the same spot on iPhone and Android.

### Code for factory settings

**Decided** · In firmware · Waits on: Next flash

The whole Advanced page only opens with a 9-digit code: 250836044 (25 Kislev, 8 nights, 36 lights, 44 with the shamash). Only to make people think twice, not real security (Aharon, Dec 30). Leaving the page locks it again. The hard reset also works without the code, on the box.

**Right when:** A wrong code opens nothing, the right one opens the page.

**In the code:** `FACTORY_CODE` in `page/js/factory_code.js`. Only the page asks for it, the menorah itself doesn't.

### Lock app (optional Wi-Fi password)

**Decided** · In preview · Waits on: Buttons

No password from the factory. The owner can set, change or remove one in Settings. The page always shows how to get back in when locked out: hold green and blue on the box for 10 seconds, a hard reset that also erases all settings.

**Right when:** Set one: a phone without it can't join, and the remote still works. Forget it: the box buttons get you back in.

**In the code:** Hidden on the board for now, class `pre` in the page.

### Settings page

**Decided** · In firmware · Waits on: Next flash

A page of its own for the owner: when the night moves on, delay, saving power, remote pairing, locks, Wi-Fi password, update firmware. Technical tools are on the Advanced page.

**Right when:** Someone new finds and changes the timer without help.

### Log

**Decided** · In firmware · Waits on: Remote

On the Advanced page. Lists remote presses with button name, code and which remote sent them (the last 6 characters of its address), every setting change, and system messages, with the time. Newest on top, last 200. Show all, remote, changes or system. Pause, copy, clear. The menorah keeps the last 32 presses, so ones from before the page was opened show too. Flashed Dec 29, not checked with a real remote yet.

**Right when:** Every button on the real remote shows up in the log, once per press.

### Any version

**Decided** · Written, not on the board yet

Asked for Dec 31. On the Advanced page: a list of all versions, also older ones, with the newest test build of the branch next on top. Pick one, see what was new in it, install it or download the file. No menorah hears about a test build by itself, it only shows here. It goes the same way as the normal update, so the phone and the menorah have to be on the same Wi-Fi. The phone gets the list from our page on GitHub.

**In the code:** the end of `page/js/update.js`. The two bots in `.github/workflows` make the list.

**Right when:** Going to an older version and back works, and the settings are still there.

### Log on the chip

**Decided** · Written, not on the board yet

Asked for Dec 31, for troubleshooting. The menorah writes down what happens to it, in a file on its own chip: every start and why (plugged in, restarted itself, crash and where, voltage too low), who changed what and from what to what (which remote, page, box, timer, sensor, date), presses that did nothing and why, Wi-Fi, updates, chips that come and go, and once an hour how it is doing (memory, chip temperature, speed, volts and amps, UV). It stays through a power loss, an update and a hard reset, and the hard reset itself is in it. Only a flash by cable that erases everything takes it away. At most 1 MB of the 9.8 MB for files on the Nano (Aharon, Jan 1: so More detail keeps about 8 hours), 128 KB on the regular ESP32, then the oldest half goes. The support file takes only the newest 256 KB of it, because it goes to the menorah and back (at most 400 KB). No Wi-Fi names or passwords. The button Download the log is in Settings, where a customer finds it without the code, and under the log on the Advanced page. Also at 4.3.2.1/logbook. The times are winter time. Files are never saved from a blob any more (Aharon, Jan 1: the phone's pop-up browser for the menorah's Wi-Fi says blob download not supported). The log comes straight from 4.3.2.1/logbook?dl=name, and the setup and support files go to the menorah first (POST /download) and come back from 4.3.2.1/download as a file to save.

For debugging the prototype (Aharon, Jan 1, options 1 to 3 of the logging audit):
- Every step with its numbers of that moment: turning the power on (volts and amps before the MOSFET, the current after the rush and its limit, why it waits), an overcurrent trip (the meter's alert flags, the current before it, back on or hard short), the wrong voltage while lit, the stuck MOSFET, how the branch watch decided (spikes, suspects, which branch answered and how clearly), the calibration (start, restarts, waits, time, idle), who set the clock and how far off it was, the 24-hour timer after a restart, both DIP switches, the UV value at dark and light, box presses that did nothing, "the firmware is new: A > B" after an update, and in the hourly line the longest loop and unanswered chip questions.
- Other parts leave their lines in a queue of 12 (requests.h, leaveLog). A full queue says how many were left out.
- Incidents (Aharon, Jan 1): the part that first notices a problem gives it a number, and every part that handles it puts that number on its line: "#3 ANOMALY: 595 mA missing ... Suspected: branch 4, 6, 5", "#3 test of branch 4: is gone", "#3 CONFIRMED branch 4 is gone ... its own fuse", "#3 E201 BRANCH 4 IS DAMAGED", "#3 over: all normal again". It ends when all is normal for 5 seconds, or nothing new came for 2 minutes. Only changes go in, never normal readings ("there's no reason to log normal readings, only the anomaly"), except with More detail and the hourly health line.
- Every line also goes out on the USB cable (serial, 115200). It never waits for it.
- More detail in the log: a button under the log on the Advanced page, 24 hours, off by itself and at a restart. Adds every probe, every calibration step, every box press, the UV every minute and the power every 10 seconds.
- Black box: the meter's last 512 readings (10 ms each, about 5 seconds) are always kept. After a cut, a hard short, a wrong voltage while lit, a stuck MOSFET or a spike, they are written in with half a second after it, about 2.5 KB each time. 4 KB of memory.

- Sensor recorder (Aharon, Jan 1, for testing): under the graphs on the Advanced page, pick voltage, current, UV and light, chip temperature, and every 1, 5 or 30 seconds. The menorah keeps them in a file of its own (not the log): the average, and for voltage and current the lowest and highest of 50 ms pieces in between, so a spike shows. The graphs can then show 1 or 24 hours back, with that band. Download the table gives it all as CSV. A new recording replaces the last one, it ends after 24 hours and at a restart, and what it recorded stays. 2 x 512 KB on the Nano (voltage and current every second: about 18 hours, every 5 seconds: 4 days), 2 x 64 KB on the regular ESP32. `firmware/recorder.h`, GET /record.

**In the code:** `firmware/logbook.h`, leaveLog and detailed() in `firmware/requests.h`, the black box in `firmware/power_meter.h`, and the end of `page/js/log.js`.

**Right when:** After a week of use someone can read in it what went wrong and when. On the prototype: each fault on the bench can be followed in it step by step, with its numbers.

### Count LEDs

**Decided** · In firmware · Waits on: Strips

On the Advanced page. Pick a section and add LEDs by 1, 10 or 50, or let it keep adding, until the strip is full. The last lit LED is red and every 10th is blue. If the red one disappears, you went past the end. Lights the real strip, up to 600 LEDs. The bulb isn't counted. While counting, the remote only shows in the log. Closing the page ends it after 10 seconds. Saving stores the count on the menorah, the effects use it right away, and it moves to the next section.

**Right when:** The saved number matches a count by hand on one strip.

### Languages

**Decided** · In firmware · Waits on: Native speakers to check the wording

A button next to Settings: ENG, עבר or 中文 (simplified Chinese). Changes the whole page: effect and theme names, Settings, Advanced and the log. Hebrew runs right to left, while the on-screen remote stays laid out like the real one. Each phone remembers its own language. Starts in English.

**Right when:** A Hebrew speaker and a Chinese speaker read every page and find nothing wrong or unclear.

### WLED's phone apps find the menorah

**Decided** · In firmware · Waits on: Next flash, both phones

Asked for Dec 30. WLED Native on iPhone and Android finds it on a home Wi-Fi, and now also on the menorah's own Wi-Fi. It shows as Beams of Light Menorah and opens our homepage. The app can't put WLED's own update on it anymore: our firmware has its own release name, and the board refuses any other.

Open: the app's brightness slider also dims the bulbs.

**Right when:** Found within 30 seconds on both kinds of Wi-Fi, on iPhone and Android. No update is offered.

**In the code:** They look for `_wled._tcp` on the network: WLED calls that out on a home Wi-Fi, `callOut()` in `portal.h` on the menorah's own. Our release name is `Menorah_Nano` and our brand Beams of Light, in `platformio_override.ini`. Never use a WLED release name again.

### Lock the remotes, lock the box

**Decided** · In firmware · Waits on: Remote, buttons, next flash

Asked for Dec 30. Two locks on the Settings page. Remotes locked: no remote changes anything, presses still show in the log. Box locked: the 4 buttons do nothing. Only the hard reset still works, green and blue together for 10 seconds, and it takes both locks off. The page always works. Locks stay on after a power loss.

**Right when:** Lock both: no button changes anything. Hold green and blue for 10 seconds: everything works again.

**In the code:** `shared.lockRemotes` and `shared.lockBox`.

### Try the homepage online, for the store

**Decided** · In preview · Waits on: Pages on, then the store page

Asked for Dec 30. People can play with the control page on bolmenorah.com, with no menorah. Same page as the real one, without the Review tool, the Advanced page and the firmware update. Add ?demo to the address for it. GitHub shows the newest version by itself after every change, once Pages is on. Not on the store yet.

**Right when:** Works inside a store page on iPhone, Android and a computer.

## Firmware

The program on the board, updates and tools.

### WLED with our own add-on

**Decided** · In firmware · Waits on: Computer setup, next flash

WLED 16.1. All menorah code is in one add-on, split into parts since Dec 30, with our homepage carried inside it. WLED's own code is not changed at all, decided Dec 30. We stay on 16.1.0 and only take something newer when there is a reason. Built on Aharon's laptop or by the build bot.

**Right when:** Builds and boots on the bench ESP32.

### Settings to match the parts

**Decided** · In firmware · Waits on: Next flash

LED counts, strip type and strip color order can be changed on the Advanced page without new code. Types: WS2812B 5V, WS2815 12V, WS2811 12V, the older slow WS2811, SK6812 or WS2814 with white, and since Dec 30 also TM1814, WS2805, UCS8903, UCS8904 and GS8608. White LEDs can be off, added to the colors, or replace mixed white. The rest is in All technical settings in one place. Bulb type and sensor threshold come later. Pins have their own row (Editable pinout).

**Right when:** Swap to another strip with no recompile.

### Update firmware

**Decided** · In firmware, works on the board (0.5.1, Dec 30)

On the regular Settings page since Dec 30, no longer under Advanced. It shows the installed version. The customer downloads the file while they have internet, then joins the menorah's Wi-Fi and picks it. A bar shows the progress, the menorah starts again and the page comes back by itself. WLED's own update files are refused.

**Right when:** Our file installs and keeps all settings. A standard WLED file is refused. Pull the plug halfway through: it still starts.

**In the code:** `page/js/update.js` sends the file to WLED's own /update. The version is `MENORAH_VERSION` in `version.h`.

### Connect to Wi-Fi

**Decided** · In firmware, works on the board (Dec 30) · Waits on: Trying the remote with it, and unplugging

A card on the Settings page (Aharon, Dec 30). It lists the Wi-Fi networks nearby, asks for the password and says what happened: connected and at which address, wrong password, not found, or out of reach. The menorah's own Wi-Fi always stays on next to it. Forget this Wi-Fi takes it off, and so does a hard reset (Aharon said yes, Dec 30). Only 2.4 GHz. Company networks that ask for a user name are left out. The menorah doesn't need it for anything except the automatic update and opening the page from the customer's own Wi-Fi.

**Right when:** A phone on the menorah's Wi-Fi connects it in under a minute. A wrong password says so, and the phone stays on the menorah's Wi-Fi. After unplugging it connects again by itself. The remote still works.

**In the code:** `firmware/home_wifi.h` and `page/js/home_wifi.js`. We do the first try ourselves and hand it to WLED only when it worked, because WLED turns the menorah's own Wi-Fi off and on around every try. POST /menorah `wn` and `wp`, GET `wi`, `wn`, `wa`. The list comes from WLED's /json/net. The password goes over the menorah's own Wi-Fi, which is open unless the owner locks it, so somebody nearby with the right tools could read it at that moment. WLED's own Wi-Fi page has the same.

### Automatic update

**Decided** · In firmware, on the board since 0.5.1 · Waits on: The next release, to try the button

A button under Update firmware in Settings that installs the newest release with one press (Aharon, Dec 30). It says Update to version, or that this is the newest one. Without internet it is gray and says Connect to Wi-Fi to update automatically. The phone gets the file and hands it to the menorah, so the phone has to be on the customer's Wi-Fi together with the menorah. If only the menorah is on it, the card says which address to open. When a newer version is out, a notice on the homepage says so, with a list of what changed since the version on this menorah, and Update now and Later (Aharon, Dec 30). The list is `whats_new.json`, written by hand in plain words, not made from the commits. Later keeps it away for a week on that phone, unless an even newer one comes. The page looks when it opens, and every 15 minutes while it is on the screen, so also when someone comes back to it. While it runs, a full screen shows one bar, the three steps and a line that says to stay (Aharon, Dec 30: it wasn't clear, and he left in the middle). The bar is what the menorah really has written, GET /updating, because the phone's own count is at 100% right away. The menorah has to start again for new firmware, so that is the last step on the screen. If someone left, the homepage says next time that it didn't finish, or that it worked. Choosing a file by hand stays, with a link to the update files on GitHub next to it.

Why the phone and not the menorah itself: GitHub changes its security certificates now and then. A menorah would need new ones built in, and one that was in a closet for some years could never update again. A phone keeps its own up to date.

**Right when:** A menorah on home Wi-Fi updates with one press and keeps its settings. Without internet the button is gray. A broken download changes nothing.

**In the code:** `page/js/update.js`. It looks at https://ashollar.github.io/menorah-controller-wled/update/, because a web page may not read GitHub's own release files. The build bot makes the release and starts the page bot, which puts the highest version there. That address is in every menorah that is sold: never rename the repo, the account or the folder.

### Skip WLED's welcome screen

**Suggested** · In firmware · Waits on: Next flash

The first start opens our homepage. WLED's own page is only at 4.3.2.1/?wled, for testing.

**Right when:** A brand new unit goes straight to our page.

### Hard reset

**Decided** · In firmware · Waits on: Next flash

On the Advanced page, with a second screen to confirm. Same as holding green and blue on the box. Erases everything the customer set: themes, My effects, night, timer, power saving, colors, paired remotes, Wi-Fi password, the Wi-Fi it was connected to, calibration and pin changes. Goes back to the factory setup. The menorah size and firmware version stay the same.

**Right when:** Unit starts like new, still lines up, and a phone and remote still connect.

### Sensors on two wires

**Decided** · In firmware on next · Waits on: The chips on the prototype

The clock chip, the UV sensor and the power meter share two pins, A4 (SDA) and A5 (SCL) (Aharon, Dec 31): DS3231, LTR390 and an INA226 board for 20 A. A card on the Advanced page shows which ones answer and what they measure: UV and lux, volts, amps, watts, and the most amps since it was plugged in. The power meter only shows. What it should do when something is wrong isn't decided.

**Right when:** All three show up after connecting them, the volts match a multimeter, and pulling one out doesn't disturb the lights.

**In the code:** `firmware/chips.h` has the two wires, `clock.h`, `sensor.h` and `power_meter.h` have one chip each. A chip that stops answering is looked for again every minute. The power meter has to know the resistor on its board, 2 milliohms unless changed. Check what is printed on it.

### Power switch for the strips

**Decided** · In firmware on next · Waits on: The MOSFET on the prototype

A MOSFET cuts the strips' power while the lights are off (Aharon, Dec 31). Power up, every time the lights go on and at the start (Aharon, Dec 31): does the power meter answer, is the voltage between 9 and 15.5 V, then MOSFET on, 60 ms, is there no more than 2.5 A over the dark current, then the data. The wrong voltage: the strips get no power until it is right, so a 24 V supply can't burn them. While they are on it is watched too (Aharon, Dec 31): wrong for 3 seconds, like 18 V mid-evening, and the MOSFET goes off, with E101, until it was right for 30 seconds. The range stays 9 to 15.5 V, so a 12 V car at 13.5 to 14.8 V stays on, and the 3 seconds let the starter pass. Too much current: the same as a short. A power meter that doesn't answer never keeps the lights off. Power down: the data stops first, 0.1 seconds later the MOSFET goes off. High = on. Pin A0, which was the sunset sensor's. The pin drives a transistor that drives the gate. That transistor's input needs a resistor to ground, so the MOSFET stays off until the menorah has started.

**Right when:** No flash when it goes on or off, and the strips draw nothing while off.

**In the code:** `firmware/power_switch.h`, and the checks in `firmware/power_checks.h`. WLED says whether the lights are on, the switching is ours. `power_order.py` checks the order.

### Editable pinout

**Decided** · In firmware · Waits on: Next flash, final board and wiring

On the Advanced page. Set the pin for each of 21 connections: 10 data lines, the power switch (MOSFET), 4 buttons, 2 button lights (blue and green), the two shared wires of the chips, size switch, spare switch. Fixed Dec 30: the Brightness light and Night light that don't exist are out, so D0 and D1 on the Nano are free. The spare switch, a second DIP switch for later, is on D0 since Jan 1 (Aharon): with the size switch it makes four modes, and the two new ones do what the old ones do until they are decided. A pin list saved before it gets its factory pin, if that is free. Only pins that can do the job are offered. Picking a taken pin swaps the two parts. The lights start again on the new pins by themselves. Factory pins button. Pin list for the Arduino Nano ESP32 and the regular ESP32. Only the 10 data lines are used so far, the other pins are just saved. A data line that can't start is named on the page.

**Right when:** Move one branch to another pin and it works after the restart. Wrong pins never lock you out of the page. Factory pins brings everything back.

### Firmware update page on bolmenorah.com

**Decided** · Not started · Waits on: First finished firmware

Later. Links to the newest update file, which the build bot puts on GitHub, for downloading on a phone. The customer then joins the menorah's Wi-Fi and picks it on the Settings page (see Update firmware). No USB for customers, decided Dec 30.

**Right when:** Someone new downloads the file on iPhone or Android and updates the menorah with no computer or cable.

### Code in parts

**Decided** · In firmware · Waits on: Next flash

The homepage and the firmware are split into small files, one topic each, and one list holds every effect with its names. A change touches only its own part. Effects are grouped by how they work, not by style (Dec 30): patterns = a formula over the whole menorah in the theme's colors (38), moving = things that move in the theme's colors (19), own_colors = the theme doesn't change them, like fire and water (19). The style filter on the page is separate and stayed the same. Moving the code changed nothing: 228 screens and all the effects are the same as before, and the firmware passes its tests. It builds for the board since Dec 30, not flashed yet.

**Right when:** The split firmware builds, and the board works the same as before.

### Code on GitHub

**Decided** · In firmware · Waits on: Aharon's answer about the tag

github.com/ashollar/menorah-controller-wled, public since Dec 30. main is what's on the board, next is what we're working on, and every flash gets a tag. WLED's own GitHub jobs are deleted, only our two bots run there. The tag flashed-dec-29 is still only on the laptop, because uploading it would start one of WLED's old jobs.

**Right when:** It opens without logging in, with both branches and the tag.

### Flashing while you're away

**Decided** · In firmware · Waits on: One test with Aharon there

Leave REMOTE FLASH.bat open on the laptop, with the board plugged in. When Aharon tells Claude in the chat to flash, it builds and flashes and Claude reads the result. It can also only build, or flash and keep the settings. Only building was tested on Dec 30 and works, about 35 seconds. Flashing this way isn't tested yet.

**Right when:** Works with nobody at the laptop, and the board starts by itself afterwards.

### All technical settings in one place

**Decided** · In firmware · Waits on: Next flash

Asked for Dec 30. Rule: any technical number we might change later is a saved setting, not fixed in the code. All of them live together and are edited on the Advanced page, with no rebuild.

Done Dec 30, builds, not flashed yet:.

Shape: height, width, arm angle, where the arms end, where the stem lights start and end, and the length of the top that comes off (0 = one-piece stem). The LED map and the built-in LED counts are worked out from these, on the menorah and on the homepage. Which arms there are: set a pin to Not used.

Strip: type, color order, white LEDs, LEDs in a meter, LEDs that light as one, LEDs to skip at the start, power limit for each line. Bits per color come with the strip type. These live in WLED's own LED settings, our page reads and writes them.

Each section: LED count, shift, direction, bulb or no bulb.

Board: pins.

Impossible values are refused by the page and by the menorah. Back to preset fills in the 10 ft or 6 ft numbers. A counted section keeps its LEDs when the shape changes.

Not in yet, because nothing uses it: bulb type. A strip chip that WLED doesn't support still needs new firmware.

The page needs a 9-digit code, see Code for factory settings.

**Right when:** Change any setting on the page: the lights follow with no rebuild, and it survives a power loss. Back to preset fixes a bad one.

**In the code:** `page/js/technical.js`, `firmware/lines.h`, `firmware/shape.h`.

### Architecture: how the parts work together

**Decided** · In firmware · Waits on: Next flash. The first new input will prove it

What Aharon asked for, Dec 30.

1. Every input is its own part in its own file: remote, box buttons, app page, sensor, timer. It does nothing else.

2. Parts don't call each other. They share data through shared variables, and each part picks up what the others changed.

3. An edit touches only the part it is about, so nothing gets written from scratch each time.

Checked and built Dec 30. It makes sense, and it stays one add-on with several files. shared.h holds everything the parts share. An input only leaves a request in requests.h, and apply.h is the one place that carries requests out, so two inputs never fight over a value. Saving, the data lines, the bulbs and the Advanced tools have their own files. menorah.cpp went from 567 lines to about 100: it only starts the parts and gives each its turn. Nothing works differently, all tests pass, and it builds for the board.

The box buttons, sensor and timer get their own files when they are written.

**Right when:** Adding the box buttons takes one new file and a few lines in the main file, and no other part changes.

### Firmware version number

**Decided** · In firmware · Waits on: First release

Each release gets a number like 1.0.0, typed in when the build bot is started. It goes into the firmware, the GitHub release and the file next to the update. Settings shows it. Anything else says test version. After an update, settings saved by an older version still load, and new ones start at their defaults.

**Right when:** The Settings page, the file and the GitHub release all show the same number. Updating from an older version keeps the settings.

### Build bot on GitHub

**Decided** · In firmware · Waits on: First run

Asked for Dec 30. Only runs when someone presses the button: Actions, Build menorah firmware, Run workflow. It runs our tests first, then builds the branch next. Version left empty: a test build, the file is on the run's page for 30 days. Version under 1.0.0, like 0.5.0: a release marked pre-release, for us. Version 1.0.0 and up: a release for customers, and the store page can always link to the newest one. All in our own repo, no second repo and no key. GitHub adds the source code to every release, which WLED's license asks for. The first run, Dec 30, stopped at a check of ours that is fixed since.

**Right when:** One press gives a release, and the file installs on a menorah.

### How a controller knows its model

**Decided** · In firmware · Waits on: A DIP switch on the real board

One DIP switch in the box, decided Dec 30. Open = 10 ft, closed to ground = 6 ft. It is read at every start, so flipping it while the menorah is on does nothing until the next start. It has its own pin on the Advanced page: A7 from the factory. While the switch has a pin, it decides, and the size buttons on the page are off. With no switch connected the menorah comes up as 10 ft. Pin set to Not used: the page decides, and a hard reset keeps it that way. Changing the size clears the calibration.

More than 2 models would need a second switch or another way.

If boxes get swapped between models, the switch belongs on the menorah's side of the plug.

**Right when:** A new box on each size comes up with the right preset, and nobody sets anything.

### Export setup

**Decided** · In firmware · Waits on: First menorah with real LED counts

Asked for Dec 30. A button on the Advanced page downloads this menorah's setup as one file: size, measures, LED counts, calibration, strips and pins. Then it can be built into the firmware as the preset for that size. Building a file in isn't written yet, it waits for the first real setup. Effects, colors, nights and remotes are not in the file.

**Right when:** Set up a real menorah, export, build it in: a new controller comes up right with nothing to set.

**In the code:** `page/js/export.js`. "settings" in the file has the names of POST /menorah. The presets are `PRESETS` in `shape.h` and `SPEC` in `page/js/shape.js`. There is no place yet for a built-in calibration, strip type or pins.

### Open source and WLED's license

**Decided** · In firmware · Waits on: A line in the printed manual. A lawyer's look before selling

Decided Dec 30: our code is public, so cover WLED's license (EUPL 1.2) first. A NOTICE file says that this is a changed version of WLED, what we changed and since when, whose other code is in it, and where the source is. The menorah carries the license too: About the software, at the bottom of Settings, and 4.3.2.1/license. We don't use WLED's name or logo for the product.

**Right when:** Settings on the menorah opens the full license with no internet.

**In the code:** `make_page.py` makes `firmware/license_text.h` from NOTICE.md and LICENSE. A new library in the build: add it to NOTICE.md.

## Cut

### Dimmer at night

Lowered brightness by 20% after sunset, turned on by holding the green button. Dropped by Aharon, Dec 31. A menorah that had it on goes to off.

Decided against. Don't bring them back without asking.

- **Customer access to WLED's own pages** (Homepage): Left out, it would only confuse people. No link anywhere on the homepage.
- **Lighting ceremony** (Effects): Cut Dec 30.
- **Customers uploading effects** (Effects): Left out. We cover the need with a good built-in set, custom colors, speed and intensity.
