# Beams of Light color menorah: where things stand (Dec 31, 2026)

Read this first, then what you need of the others:
- [readme.md](../../readme.md): the short tour. Architecture, where to change what, how to add an effect or a setting.
- [docs/features.md](../../docs/features.md): every feature, what was decided, how it works, when it is right.
- [docs/effects.md](../../docs/effects.md) and page/effects.json: every effect, in use and cut.
- [docs/chanukah-dates.csv](../../docs/chanukah-dates.csv): the evening of the first candle, the first day and the end of Chanukah, 2026 to 2125. Worked out from the molad and compared with two Hebrew calendar libraries (pyluach, hebcal), all the same. calendar.h uses it, for the mode By date.
- This file: how we work, the details, and what is still open.

These files are the only copy since Dec 30. The old sheets in Claude are not kept up. A decision goes into features.md in the same commit as its code. A new open question goes to the end of this file, and comes out when it is answered. Keep the readme right when the structure changes.

Ideas that aren't decided don't go in here, because this repo is public. They are in the tab "Ideas" of Aharon's private sheet: https://claude.ai/artifact/XmixZUe6B1m5N5p4BSgTqD

The homepage online: https://ashollar.github.io/menorah-controller-wled/ The old preview in Claude is no longer used. The same code is on Aharon's laptop in Downloads/WLED.

## How we work
- Color menorah only, 10 ft and 6 ft. Short, plain answers. Say what was and wasn't tested.
- Never flash until Aharon says so in the chat.
- Don't guess when he cuts or renames something. Ask.
- Change one part at a time, and only that part. One commit for each change, saying what and why. Never write a whole file again to change a few lines.
- Before replacing the preview, check that nobody changed it in the meantime. It has been edited from the page before.
- The Settings page is for customers. The Advanced page is only for factory settings and technical things.
- Customers should not get too many options. Simple names that regular people understand.

## Git
- main = what is on the board. next = what we are working on. After a flash that works: merge next into main and add a tag, like flashed-dec-29.
- Build bot: Actions > Build menorah firmware > Run workflow, .github/workflows/menorah-build.yml. Only by hand. It builds next. Every version makes a release in this repo: under 1.0.0, like 0.5.0, a pre-release for us, from 1.0.0 on the latest release for customers. The newest customer file is always at github.com/ashollar/menorah-controller-wled/releases/latest/download/menorah-update.bin, menorah-update.json next to it has its version. GitHub adds the source to every release. The file has to be on main too, or the button doesn't show: change it on both. Its first run, Dec 30, stopped at make_page.py check, because GitHub packs the page a little differently. Fixed since. Claude can see its runs with gh api (repos/ashollar/menorah-controller-wled/actions/runs), but not start one.
- Homepage bot: .github/workflows/menorah-page.yml. Every change of homepage.html on next puts it on the branch gh-pages, which GitHub Pages shows once Aharon turns Pages on. ashollar.github.io/menorah-controller-wled/ is the preview, with ?demo at the end it is the one for customers: no Review tool, no Advanced page, no firmware update. GitHub Pages is not meant for running a store, so the store should carry its own copy of homepage.html.
- The repo is public since Dec 30. Never put passwords, keys or anything about customers in it, the history shows too.
- WLED's licence, EUPL 1.2: NOTICE.md at the top says what we changed and since when, whose code is in it, and the names. NOTICE.md and LICENSE also go on the board: make_page.py makes firmware/license_text.h from them, shown at 4.3.2.1/license and linked from Settings. A new library in the build: add it to NOTICE.md. Don't use WLED's logo or name for the product.
- WLED's own GitHub jobs (.github/workflows) are deleted, delete them again after an update from WLED. main and next are on GitHub since Dec 30. The tag flashed-dec-29 is only on the laptop: its commit still has those jobs, and uploading it would start one.
- origin is Aharon's GitHub. upstream is WLED itself, only for getting updates. This is WLED 16.1.0 (tag v16.1.0) plus our commits.
- WLED's other add-ons, docs and samples are out since Dec 30. tools/remove_wled_extras.sh does it again after an update. We stay on WLED 16.1.0, and only take single fixes from newer versions when there is a reason (suggested to Aharon Dec 30).
- Our files: readme.md, NOTICE.md, docs/features.md, docs/effects.md, images, tools/remove_wled_extras.sh, usermods/menorah, nano-flash, platformio_override.ini, a block in .gitignore. wled00 is exactly WLED's since Dec 30 (Aharon: leave the core alone). WLED's own effects are in the firmware too, takeOverEffects() in effect_table.h takes them off the list at start: both together don't fit in WLED's 255 numbers, and ours need fixed ones.

## Where things are, in usermods/menorah
page/ is the homepage in parts. Edit these, never homepage.html.
- page.html lists the parts in order. css/ and html/ are the looks and the text.
- effects.json: one line for each effect. Number, names in 3 languages, style, color type, speed and intensity yes or no, "start" (the speed and intensity it starts at every time it is turned on, in percent) and "top" (how many times faster than normal it is at 100%). The order is the order on the page. Numbers are never used again. New effects get the next free number, from 141 (133 and 134 were used and cut, 136 is the demo, 139 Favorites).
- js/effects/: how each effect is drawn, grouped by how it works, not by its style on the page. patterns = a formula over the whole menorah in the theme's colors, moving = things that move in the theme's colors, own_colors = the theme doesn't change it (color "fixed" in effects.json). _shared.js explains what an effect gets. The style in effects.json is only the filter on the page.
- js/popups.js: every message that lies over the page goes through popSet(). Error codes: docs/error-codes.md, never use a number twice.
- js/shape.js, bulbs.js, sizes.js: the menorah. js/remote.js, pairing.js, colors.js, theme_list.js, theme_editor.js, wheel.js, speed.js, demo.js, timer.js, wifi.js and so on: one topic each. The first line of every file says what it does.
- lang/words.json: every text in English, Hebrew, Chinese. New text on the page needs a line here, or it shows in English.
make_page.py joins the parts:
- python make_page.py: writes homepage.html, the preview.
- python make_page.py board: also writes menorah_page.h, which goes on the board, and firmware/effect_starts.h (start and top of every effect). Needed before every build. It refuses while the firmware has effects that the page doesn't.
- python make_page.py check: says whether all three files are up to date.
The firmware is one add-on in parts, in firmware/. How they work together (Aharon's rule):
- Parts don't call each other to ask for something. shared.h holds everything they share: night, brightness, theme, My effects, sizes, pins and so on.
- Inputs only leave a request, in requests.h: leave(NEXT_NIGHT) for one step like a button press, or leaveChange(c) with the values that should be different. It adds to a change that still waits, so nobody undoes what another input asked. A new value in Change needs a line in Change::add(). Inputs now: remote.h, web.h (the page), demo.h (the next effect of the demo), buttons.h (the whole box panel, one file, because some presses are two buttons together), timer.h (24 hours), sensor.h (sunset), size_switch.h (one DIP switch: open = 10 ft, closed = 6 ft, read at every start). A new one is one new file, its #include and a line in menorah.cpp.
- Every value has one owner, the only part that changes it. Whoever wants it different leaves a request, or calls a small function of the owner that says what it is for. Nobody uses a part that comes after it in menorah.cpp. rules.py in the tests checks this before every build and says where it is broken. The owners of what is in shared.h are the list at its top: a value that isn't in there belongs to apply.h.
- The page runs on another task. It may read single values, but never a list that the loop can throw away: calibration and self-check leave what the page shows in stepShown and checkPercent. Longer things are copied inside requestLock.
- on_off.h: whether the lights should be on. Never turn them on or off around it, a tool or the calibration may be running.
- To save: saveSoon(), never WLED's configNeedsWrite. It waits while a tool is on, because then a line is longer than its setting.
- What a new Step does while a tool is on is worksWithTool() next to the list of steps. When the queue is full, something that happens by itself (sunset, the timer) pushes out a press. After an update that broke off the presses from meanwhile are dropped.
- Nobody tells the button lights or the bulbs to change. buttons.h and bulbs.h read shared.h every time and show what it says. Something that shows for a moment, like the delay number on the bulbs, is an Until in shared.h that ends by itself. An empty clock battery goes before the normal button light.
- saving.h: power save, the schedule. It leaves a row (leaveRow) only when another part of the day begins, or the part of now was changed. eco on the box = power save by day and night, off by day. effect_draw.h: what the effect that is on takes on average, for how long a battery lasts, worked out in page/js/battery.js. clock.h: what time it is, set by the phone each time the page opens.
- apply.h is the one place that carries requests out and changes what the owner of the menorah set.
- The lights read shared.h: effects/ (the same three files as the page: patterns, moving, own_colors, _shared.h has what they all use, effect_table.h is the list), bulbs.h (dimming and the 9 bulbs), tools.h (Count LEDs, line up).
- settings.h: saving and loading. lines.h: the data lines in WLED. shape.h, led_map.h: sizes and where every LED is. wiring.h: strip types and factory pins. home_wifi.h: joining the customer's Wi-Fi. portal.h: the Wi-Fi pop-up.
- menorah.cpp only starts the parts and gives each its turn.
Technical numbers are settings, not code. The page part is js/technical.js.
- The shape (height, width, angle and so on) is saved as "shape". PRESETS in shape.h and SPEC in js/shape.js have the same numbers for 10 ft and 6 ft, and both work out the built-in LED counts from them the same way. match.js checks that they agree, also on a made-up shape.
- Strip type, color order, white, skipped LEDs and power limit live in WLED's own LED settings. lines.h writes them there and reads them back.
- A counted section keeps its number of LEDs when the shape changes.
- Not a setting yet, because nothing uses it: bulb type (dimmable or not).
- The current (Dec 31), seven files with power_checks.h, see the second flowchart in the readme: power_meter.h reads the chip in a task of its own (the only one we have, so chips.h has a lock for the two wires), current_calibration.h makes the table, current_monitor.h leaves live and predicted current with every frame (leaveReading, only the newest is kept), branch_watch.h decides, asks branch_probe.h for a test of the suspect (leaveProbe), and leaves the anomaly (leaveAnomaly) when it changes. The calibration leaves what was missing (leaveMissing). What branch_watch.h knows is in shared.branches, for everyone to read. overcurrent.h: after the hardware cut the power. It tells nobody: branch_watch.h sees shared.powerSettles and is the only one that says an anomaly, the calibration ends when it sees HARD_SHORT, and shared.freshTrip means that a branch that is gone now is damaged. power_checks.h leaves "too much at the start" as a request (leaveTooMuch). No file here uses one that comes after it in menorah.cpp. overcurrent.h must cut the MOSFET's own pin before it reads register 6 of the meter, because reading clears the alert. While shared.powerCut or powerSettles nobody may judge current or voltage. apply.h puts the anomaly and its kind (AnomalyKind) in shared.anomaly and counts it in shared.anomalyCount: a new part that wants to react, remembers the count. The numbers on the Advanced page are Tunes (tunables.h), each next to the code that uses it, the list and its order are TUNE in settings.h and in js/current.js. New ones only at the end. current.cpp in the tests is a made-up menorah to try thresholds on: numbers after it are size, white LEDs, seed, rounds.
- The log on the chip (logbook.h, Dec 31): 4.3.2.1/logbook, or the button Download the log in Settings. It only watches: the shared values, and what the loop just carried out. leave() takes who asked for it, only for this log. Something new that can happen all day needs a Budget there. A part before logbook.h writes a line with leaveLog("who", "format", ...) in requests.h, with the numbers of that moment. Something that can repeat goes behind detailed() (More detail, 24 hours) or says it once per reason. Something going wrong: leaveFault() (it opens an incident, "#14" on the line), each step of handling it: leaveStep() (the open incident's number, if any). The log ends the incident when all is normal for 5 seconds, or nothing new came for 2 minutes. Only changes go in, never normal readings, except with More detail. Every line also goes to the serial port. The black box (power_meter.h): keepBlackBox("why") after a power fault, the log writes the 5 seconds around it. A crash is one line with numbers. To turn them into lines of code: firmware.elf.gz of the same version (next to every release since 0.5.5, or in the test build's files), unzip it, then xtensa-esp32s3-elf-addr2line -pfiaC -e firmware.elf and the numbers. That tool is in .platformio/packages on a computer that built once.
- Two wires for three chips (chips.h): DS3231, LTR390, INA226. Each chip has its own file and is found by its address. A new chip: one file with a find function, and a call in findChips().
- power_switch.h: the MOSFET. Since Dec 31 the pin is ours: WLED only has it until the loop runs, so that it is off while it starts, and rlyPin is -1 after that. runPower() goes off, check, rise, on. It asks power_checks.h whether it may go on. How it stands is in shared.strips. stripsOn() = they have power and the data runs.

## Tests, in nano-flash/menorah-tests (Linux, with Playwright)
- When (Aharon, Dec 31): after a change only the quick test of the part that changed, a few seconds. All of them, with the long simulations (current.cpp, match, dev.py), once before each build.
- t.cpp: the firmware by itself. g++ -std=gnu++17 -fsanitize=address,undefined -I. t.cpp -o /tmp/t && /tmp/t
- inputs.cpp: timer, clock, sensor, power saving and box buttons, with made-up time, pins and chips. Built like t.cpp.
- rules.py: do the parts keep to their own things, see "How they work together". A second. After every change of the firmware.
- power_order.py: the order of MOSFET and data, with WLED's own code.
- check.cpp: a MOSFET that is stuck on, the meter coming and going, the three protections while lit (voltage, the 16 A limit, a leak), a branch plugged in while on, the alarm and the full self-check, on the made-up menorah of current.cpp. Built the same way, some seconds. The numbers: 6 ft, white LEDs, seed, and a fourth for the start kinds 1 to 5.
- current.cpp: a made-up menorah with a power meter: calibration, every fault, shorts, the checks before the power goes on, the average of every effect. g++ -std=gnu++17 -O1 -I. current.cpp -o /tmp/current && /tmp/current 0 0 7. The numbers: 6 ft, white LEDs, seed. 1 to 3 minutes. Take a few seeds. A wrong branch can come up about once in 700 times, a wrong damaged one about once in 140.
- sim.cpp + dev.py: the real page against the firmware. g++ -std=gnu++17 -O1 -I. sim.cpp -o /tmp/host/sim, then python dev.py. Run it alone, it depends on timing.
- match.cpp + match.js: every firmware effect against the page's own drawing code, LED by LED. g++ -std=gnu++17 -O1 -I. match.cpp -o /tmp/match && /tmp/match | node match.js. It gives the page's code the board's random numbers, so random effects match too.
- ts.py: the preview. compare.py old.html new.html: proves two versions of the page look and act the same, for when code is only moved.
- The board's compiler is C++11. Before a build also check: menorah.cpp with g++ -std=gnu++11 -fsyntax-only, the tests alone use 17 and let too much through.
- wled.h is a stand-in for WLED, so passing here doesn't prove that it builds for the board. Another name for something can already be taken by Arduino: wled.h knows some of those names, the rest only shows in the real build.

## Hardware
- Arduino Nano ESP32 (ESP32-S3), COM9. Wi-Fi Menorah-d3bd08, no password, page at 4.3.2.1. WLED's own page for testing: 4.3.2.1/?wled
- Size switch: factory pin A7 (GPIO 14), to ground. While it has a pin it decides the size and the page's size buttons are off. Not connected = 10 ft. Pin Not used = the page decides, and a hard reset leaves that so. Another size clears the calibration.
- Spare switch (the second DIP switch, Aharon, Jan 1): factory pin D0 (GPIO 44) on the Nano, GPIO 15 on the regular ESP32, to ground. Free because the Nano talks over USB, and no strapping pin. Read at the same moments as the size switch, into shared.spareSwitch, and shown as d2 in GET /menorah. With the size switch it makes four modes: the two with it closed do the same as the two without, until someone decides what they are for.
- The 10 ft stem is two lines: the lower part has no bulb and starts at pixel 0, data from below. The top part has the shamash as pixel 0. The 6 ft stem is one line, shamash as pixel 0.
- Factory pins: nights 1-8 on D2-D9, stem D10, top D11. A single test strip on D2 = night 1, bulb first, data at the flame end. The first 4 lines use WLED's normal outputs (RMT), the other 6 the parallel method (LCD), never tried on hardware.
- Current limit 5000 mA a line, by WLED's estimate.
- Remote: GLEDOPTO 12-button, ESP-NOW. Codes: ON 1, OFF 2, moon 3, small sun 8, large sun 9, S1-S7 16-22.

## Flashing
- By hand: nano-flash/AUTO BUILD AND FLASH.bat. Result in nano-flash/build-log.txt (BUILD OK, FLASH OK). It erases the settings on the board.
- While Aharon is away: he leaves nano-flash/REMOTE FLASH.bat open. Then write one word to nano-flash/flash-request.txt: build (no flash), air (over Wi-Fi, settings stay), keep (by cable, settings stay) or flash (by cable, settings erased). Write it under another name and rename it, so it's never read half-written. The window takes the file away, and build-log.txt ends with ALL DONE. Only after he said to flash in the chat. build is tested and works (Dec 30, about 35 seconds). keep worked on Dec 30, 6:31 PM, about 30 seconds. Not known yet: does the board start by itself afterwards, without pressing RST? flash is not tested.

- Over Wi-Fi (air, or UPDATE OVER WIFI.bat by hand): for the prototype, where the board is not at the computer. The menorah has to be on the same Wi-Fi as the laptop, set at 4.3.2.1/settings/wifi until our page can do it. It looks at the address in nano-flash/menorah-address.txt, then wled-d3bd08.local, then 4.3.2.1, and sends the file to WLED's own /update. The log ends with AIR OK, AIR NOT FOUND or AIR FAILED. Written Dec 30, never tried on Windows or on the board.

## On the board now: release 0.5.1, commit aca80711 (Dec 30, about 9 PM)
Aharon installed it himself through the page, with the file from GitHub: Settings, Choose update file. So the board starts, Connect to Wi-Fi works and updating without a cable works. main has it. Not confirmed yet: everything in the list below.
What changed goes in usermods/menorah/whats_new.json under "next", in plain words for customers, in three languages, as part of every change they can see. The build bot turns it into that version, for the message on the homepage and the text of the release. After a release, rename "next" to its number and start a new one.
Release 0.5.5 (Dec 31, from cd68e781) is the newest release. The next one is 0.5.6: ask Aharon first, `gh workflow run menorah-build.yml --ref next -f version=0.5.6`. Since 0.5.5 only test builds: power checks, shorts, bulb test, power save, battery, pop-ups with error codes. The newest is beta-073a688a. Aharon put a test build of that afternoon on his board on Dec 31 (without all the branches and maybe without the power meter), nothing of the new parts is confirmed by him yet. A test build doesn't need a question: the same command with `-f branch=next`. The artifact preview is no longer kept up to date (Aharon, Dec 30): https://ashollar.github.io/menorah-controller-wled/ follows next by itself.
From now on: build bot from next with a higher version, then the button in Settings. The cable is only for when it doesn't start anymore.
Before that it was the tag flashed-dec-29, with 18 effects and the old remote layout. Aharon tested that kind of version with a strip: mostly works, some colors off. Color order or strip type is the likely reason, not confirmed.

## Still open
### Next (Dec 31)
The Advanced page gets a menu that opens smaller pages, and more options (Aharon asked for it). He has the proposed list and hasn't answered yet: don't start before he does. Two steps suggested: the menu with today's settings first, then the new options page by page.
### Error levels, self-check, alarm, Troubleshooting page, support file (Dec 31): written, only tried on the made-up menorah
See features.md. To try on a real one: the full self-check first, whether one LED can be told from the noise of the meter. pixelTime and deadBelow are in Tune.

Settled with Aharon, Dec 31:
- The level is in GET /menorah (es). Done, see errors.h.
- Some minutes (2.5 was the first guess, it is 4 to 10) for the self-check on the 10 ft is ok. By itself it runs only at the very first start of a new menorah, not after updates, and the button is on the Advanced page (Aharon, Dec 31).
- The end of a strip: it goes on until a few pixels in a row don't light. No limit from the preset.
- The strips of a branch show the same from one data line, and one can be longer than the other. That is not a dead pixel.
- A length matches the preset within 10%.
- A pixel is dead under 70% of its neighbours' current, a Tune to be set on a real strip. Aharon said 40% before the double strips came up: one dead of two is still 50%.
- No power meter: skip both checks, and say so. Interrupted: again on the next start, at most 2 times.
- The alarm: black and yellow stripes that trade places every second. Only for a branch that is gone, not a damaged one. No "Take down" mode: it stops by itself.
- The support file has no Wi-Fi names or passwords in it.
- One pixel in one color is only a few mA, one step of the meter is 1.25 mA with a 2 milliohm resistor. Try early on a real strip whether that can be told from the noise.

### Aharon decides
- Program names in the color themes (Chabad, CTeen, CKids, Friendship Circle, CYP / YJP, Campus). Aharon will come back to it, maybe generic names like Kids instead of CKids. They are public now.
- Themes that someone makes stay on their phone. Should the menorah keep them, so every phone sees them?
- Effects as files: the recipe format.
- The brightness slider in WLED's phone app also dims the bulbs. Fix it or leave it?
- The tag flashed-dec-29: leave it on the laptop only, or clean it up and upload it?
- Two things are in the code without a yes: the first start opens our homepage and not WLED's welcome screen, and every open page follows the menorah.
### Facts we need
Aharon's prototype will tell most of these.
- Real LED counts of every section, both sizes. Now they are estimates from the drawing at 60 LEDs a meter.
- Strip type and voltage, and the color order that worked in the first strip test.
- Which end of each strip gets data. Assumed: the flame end for branches and top, the bottom for the 10 ft main stem.
- What is printed on the resistor of the INA226 board (R002 is assumed), the supply voltage and the most amps.
- Should the protection level turn everything off when it is reached? Now it only counts for how long the battery lasts.
- ALERT of the power meter has to pull the input of the driver transistor low by itself, never the MOSFET's gate: FET 2 is P-channel, a low gate turns it on. The parts spreadsheet has it right (rows 4, 7 and 33).
- The sunset threshold from the logger. Without it, sunset does nothing, and power save by day and night neither, unless the 24-hour timer or By date is on.
- Are the box button lights on when the pin is high? Assumed yes.
- Does the remote send anything while a button is held? Hold the moon for 5 seconds and look in the log.
- The Wi-Fi name for the QR codes. Now every menorah has another name, so every box would need its own code.
### Decided, not written yet
- Wi-Fi password. That part of the page is hidden on the board (class "pre").
- Bulb setting: on/off or dimmable.
- Building an exported setup into the firmware as a preset. Waits for the first real file.
- Effects as files, QR codes, the update page and the homepage on the store.
### Written, never tried on a menorah
- The current check: the calibration at the start, whether prediction and meter agree, and every threshold in branch_watch.h. First thing to look at with a real meter: the two numbers on the Advanced page (takes and should take) during a few effects. If they are always apart by the same part, WLED's power limit or the resistor is wrong. If only in quick effects, change "How late the power meter is".
- Power save, the battery, and the checks before the power goes on (Dec 31): all of it only with made-up chips. First on the board: does it start at all with the meter connected, is the voltage on the Advanced page right, and is the rush of current over after 60 ms.
- Shorts and dead bulbs: overcurrent.h only ran against a made-up chip. Check first that ALERT really turns the MOSFET off and that the pin of the Nano can't win against it, and whether 16 A is right for the supply and the MOSFET.
- Any version on the Advanced page: every run of the build bot on next without a version number replaces the release "beta" and calls itself beta- and the commit. The homepage bot puts it and the 25 newest releases in update/all/, the list is update/all.json. The menorahs look there: don't move it.
- Jan 1, after trying 0.5.6: Advanced is a menu of pages with today's settings (Job 2, first part; the new options are still to come, page by page). Files download from an address, never a blob. Calibration has an alignment check.
- Jan 1, after trying 0.5.7: the alignment check starts with many lines moving together, one line at a time only after Next. New ends check: a red dot on the lowest and highest LED of every arm. Since Jan 1 (later): green on the first and last LED of every line, red one past the end and on the last LED to skip, see tools.h.
- Jan 1, after 0.5.8: one visual check that runs by itself (lines moving, then the ends), the same after the first-start self-check and from Calibration. A hard reset forgets the self-check and reads the size switch again. No builds unless Aharon asks.
- Jan 1: sensor test in Advanced (made-up V, A, UV, time into the same values, 10 minutes). By date greyed out without a clock chip; Settings says when the next night comes.
- Versions (Aharon, Dec 31): a test build gets a regular number, like 0.5.6, and is a GitHub pre-release under Any version. The menorahs only offer the one in usermods/menorah/ready.txt, now 0.6.2 (Aharon, Jan 1). When Aharon says a build is ready, its number goes in that file on next, and the homepage bot puts it in update/. A fixed one is the next number.
- The log on the chip: that it survives a power loss, and what it says after a real crash.
- Everything in the firmware on next. It is on the board, nothing of it is confirmed yet.
- After Connect to Wi-Fi: does the remote still work, since the menorah's own Wi-Fi moves to the router's channel then, and does it connect again by itself after unplugging?
- The automatic update button. It is on the board since 0.5.1, the first release after that will show it. The notice about it on the homepage comes with 0.5.2, so it shows from the release after that.
- Dec 30, 9:40 PM: every effect fell back to Solid on the board, right around the first one-press update to 0.5.2. Cause in the code: when an update breaks off, WLED throws its segment away and does not start again, and our loop stayed stopped until the plug was pulled. Fixed on next, with a test. The update broke off because Aharon left the page: the bar was full at once and the page said it was starting again while it was still sending. The new update screen is on next.
- The three chips and the MOSFET, all of it only with made-up ones so far.
- By date: whether it lights at the right moment.
- The new update screen: does the bar move with what the board writes (GET /updating)?
- Flashing over Wi-Fi (air).
- How many pictures a second the board makes. Fireworks first, then Growing tree.
- More than one data line at a time. 6 of the 10 use the parallel method (LCD).
- Flashing with REMOTE FLASH.bat and erasing (flash), both GitHub bots.
- The Wi-Fi pop-up on iPhone and Android, and WLED's phone apps.
### Before selling
- Hebrew and Chinese wording checked by native speakers.
- A lawyer looks at NOTICE.md and the printed manual. The manual needs a line about WLED, the licence and the address of the source.
