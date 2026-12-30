# Beams of Light color menorah: where things stand (Dec 30, 2026)

Read this first. The two sheets hold the decisions. readme.md at the top of the repo is the short tour: architecture, where to change what, how to add an effect or a setting. Keep it right when the structure changes. This file has the details and what is still open.

## Links
- Homepage preview: https://claude.ai/artifact/C64BpJJBHrL1ffzNMG7iKt
- Features sheet, every decision: https://claude.ai/artifact/XmixZUe6B1m5N5p4BSgTqD (sheet "Features", header row 6). Update it with every decision.
- Effects sheet, every effect: number, kept or cut, colors: https://claude.ai/artifact/TBoeuBQRHhDN2zCy9ZV2Xh. This is the list to follow, not memory.
- Code: https://github.com/ashollar/menorah-controller-wled. The same folder on Aharon's laptop: Downloads/WLED

## How we work
- Color menorah only, 10 ft and 6 ft. Short, plain answers. Say what was and wasn't tested.
- Never flash until Aharon says so in the chat.
- Don't guess when he cuts or renames something. Ask.
- Change one part at a time, and only that part. One commit for each change, saying what and why. Never write a whole file again to change a few lines.
- Before replacing the preview, check that nobody changed it in the meantime. It has been edited from the page before.
- Customers should not get too many options. Simple names that regular people understand.

## WLED's phone apps (WLED Native, iPhone and Android)
- They find a menorah by _wled._tcp on the network. WLED calls that out on a home Wi-Fi, callOut() in portal.h does it on the menorah's own Wi-Fi. They open our homepage.
- Their update button looks for WLED_<version>_<release name>.bin at WLED. Our release name is Menorah_Nano and our brand is Beams of Light, platformio_override.ini, so they find nothing, and the board refuses WLED's own files. Never use a WLED release name again.
- Their brightness slider changes WLED's own brightness, which also dims the bulbs. Not solved.

## Git
- main = what is on the board. next = what we are working on. After a flash that works: merge next into main and add a tag, like flashed-dec-29.
- Build bot: Actions > Build menorah firmware > Run workflow, .github/workflows/menorah-build.yml. Only by hand. It builds next. Every version makes a release in this repo: under 1.0.0, like 0.5.0, a pre-release for us, from 1.0.0 on the latest release for customers. The newest customer file is always at github.com/ashollar/menorah-controller-wled/releases/latest/download/menorah-update.bin, menorah-update.json next to it has its version. GitHub adds the source to every release. The file has to be on main too, or the button doesn't show: change it on both. Claude can see its runs with gh api (repos/ashollar/menorah-controller-wled/actions/runs), but not start one.
- Homepage bot: .github/workflows/menorah-page.yml. Every change of homepage.html on next puts it on the branch gh-pages, which GitHub Pages shows once the repo is public and Aharon turns Pages on. ashollar.github.io/menorah-controller-wled/ is the preview, with ?demo at the end it is the one for customers: no Review tool, no Advanced page, no firmware update. GitHub Pages is not meant for running a store, so the store should carry its own copy of homepage.html.
- The repo is going public (Aharon, Dec 30). Never put passwords, keys or anything about customers in it, the history shows too.
- WLED's licence, EUPL 1.2: NOTICE.md at the top says what we changed and since when, whose code is in it, and the names. NOTICE.md and LICENSE also go on the board: make_page.py makes firmware/license_text.h from them, shown at 4.3.2.1/license and linked from Settings. A new library in the build: add it to NOTICE.md. Don't use WLED's logo or name for the product.
- WLED's own GitHub jobs (.github/workflows) are deleted, delete them again after an update from WLED. main and next are on GitHub since Dec 30. The tag flashed-dec-29 is only on the laptop: its commit still has those jobs, and uploading it would start one.
- origin is Aharon's GitHub. upstream is WLED itself, only for getting updates. This is WLED 16.1.0 (tag v16.1.0) plus our commits.
- WLED's other add-ons, docs and samples are out since Dec 30. tools/remove_wled_extras.sh does it again after an update. We stay on WLED 16.1.0, and only take single fixes from newer versions when there is a reason (suggested to Aharon Dec 30).
- Our files: readme.md, images, tools/remove_wled_extras.sh, usermods/menorah, nano-flash, platformio_override.ini, a block in .gitignore. wled00 is exactly WLED's since Dec 30 (Aharon: leave the core alone). WLED's own effects are in the firmware too, takeOverEffects() in effect_table.h takes them off the list at start: both together don't fit in WLED's 255 numbers, and ours need fixed ones.

## Where things are, in usermods/menorah
page/ is the homepage in parts. Edit these, never homepage.html.
- page.html lists the parts in order. css/ and html/ are the looks and the text.
- effects.json: one line for each effect. Number, names in 3 languages, style, color type, speed and intensity yes or no, "start" (the speed and intensity it starts at every time it is turned on, in percent) and "top" (how many times faster than normal it is at 100%). The order is the order on the page. Numbers are never used again. New effects get the next free number, from 136 (133 and 134 were used and cut).
- js/effects/: how each effect is drawn, grouped by how it works, not by its style on the page. patterns = a formula over the whole menorah in the theme's colors, moving = things that move in the theme's colors, own_colors = the theme doesn't change it (color "fixed" in effects.json). _shared.js explains what an effect gets. The style in effects.json is only the filter on the page.
- js/shape.js, bulbs.js, sizes.js: the menorah. js/remote.js, pairing.js, colors.js, theme_list.js, theme_editor.js, wheel.js, speed.js, demo.js, timer.js, wifi.js and so on: one topic each. The first line of every file says what it does.
- lang/words.json: every text in English, Hebrew, Chinese. New text on the page needs a line here, or it shows in English.
make_page.py joins the parts:
- python make_page.py: writes homepage.html, the preview.
- python make_page.py board: also writes menorah_page.h, which goes on the board, and firmware/effect_starts.h (start and top of every effect). Needed before every build. It refuses while the firmware has effects that the page doesn't.
- python make_page.py check: says whether all three files are up to date.
The firmware is one add-on in parts, in firmware/. How they work together (Aharon's rule, features sheet row 83):
- Parts don't call each other to ask for something. shared.h holds everything they share: night, brightness, theme, My effects, sizes, pins and so on.
- Inputs only leave a request, in requests.h: leave(NEXT_NIGHT) for one step like a button press, or a Change with values. Inputs now: remote.h, web.h (the page), buttons.h (the whole box panel, one file, because some presses are two buttons together), timer.h (24 hours), sensor.h (sunset), size_switch.h (one DIP switch: open = 10 ft, closed = 6 ft, read at every start). A new one is one new file, its #include and a line in menorah.cpp.
- Nobody tells the button lights or the bulbs to change. buttons.h and bulbs.h read shared.h every time and show what it says. Something that shows for a moment, like the delay number on the bulbs, is an Until in shared.h that ends by itself. An empty clock battery goes before the normal button light.
- saving.h: eco and dimmer at night. clock.h: what time it is, set by the phone each time the page opens.
- apply.h is the one place that carries requests out and changes what the owner set.
- The lights read shared.h: effects/ (the same three files as the page: patterns, moving, own_colors, _shared.h has what they all use, effect_table.h is the list), bulbs.h (dimming and the 9 bulbs), tools.h (Count LEDs, self-test, line up).
- settings.h: saving and loading. lines.h: the data lines in WLED. shape.h, led_map.h: sizes and where every LED is. wiring.h: strip types and factory pins. portal.h: the Wi-Fi pop-up.
- menorah.cpp only starts the parts and gives each its turn.
Technical numbers are settings, not code (row 82). The page part is js/technical.js.
- The shape (height, width, angle and so on) is saved as "shape". PRESETS in shape.h and SPEC in js/shape.js have the same numbers for 10 ft and 6 ft, and both work out the built-in LED counts from them the same way. match.js checks that they agree, also on a made-up shape.
- Strip type, color order, white, skipped LEDs and power limit live in WLED's own LED settings. lines.h writes them there and reads them back.
- A counted section keeps its number of LEDs when the shape changes.
- Not a setting yet, because nothing uses them: bulb type (dimmable or not) and the sensor threshold.

## Tests, in nano-flash/menorah-tests (Linux, with Playwright)
- t.cpp: the firmware by itself. g++ -std=gnu++17 -fsanitize=address,undefined -I. t.cpp -o /tmp/t && /tmp/t
- inputs.cpp: timer, clock, sensor, power saving and box buttons, with made-up time and pins. Built like t.cpp.
- sim.cpp + dev.py: the real page against the firmware. g++ -std=gnu++17 -O1 -I. sim.cpp -o /tmp/host/sim, then python dev.py. Run it alone, it depends on timing.
- match.cpp + match.js: every firmware effect against the page's own drawing code, LED by LED. g++ -std=gnu++17 -O1 -I. match.cpp -o /tmp/match && /tmp/match | node match.js. It gives the page's code the board's random numbers, so random effects match too.
- ts.py: the preview. compare.py old.html new.html: proves two versions of the page look and act the same, for when code is only moved.
- wled.h is a stand-in for WLED, so passing here doesn't prove that it builds for the board.

## Hardware
- Arduino Nano ESP32 (ESP32-S3), COM9. Wi-Fi Menorah-d3bd08, no password, page at 4.3.2.1. WLED's own page for testing: 4.3.2.1/?wled
- Size switch: factory pin A7 (GPIO 14), to ground. While it has a pin it decides the size and the page's size buttons are off. Not connected = 10 ft. Pin Not used = the page decides, and a hard reset leaves that so. Another size clears the calibration.
- The 10 ft stem is two lines: the lower part has no bulb and starts at pixel 0, data from below. The top part has the shamash as pixel 0. The 6 ft stem is one line, shamash as pixel 0.
- Factory pins: nights 1-8 on D2-D9, stem D10, top D11. A single test strip on D2 = night 1, bulb first, data at the flame end. The first 4 lines use WLED's normal outputs (RMT), the other 6 the parallel method (LCD), never tried on hardware.
- Current limit 5000 mA a line, by WLED's estimate.
- Remote: GLEDOPTO 12-button, ESP-NOW. Codes: ON 1, OFF 2, moon 3, small sun 8, large sun 9, S1-S7 16-22.

## Flashing
- By hand: nano-flash/AUTO BUILD AND FLASH.bat. Result in nano-flash/build-log.txt (BUILD OK, FLASH OK). It erases the settings on the board.
- While Aharon is away: he leaves nano-flash/REMOTE FLASH.bat open. Then write one word to nano-flash/flash-request.txt: build (no flash), keep (flash, settings stay) or flash (settings erased). Write it under another name and rename it, so it's never read half-written. The window takes the file away, and build-log.txt ends with ALL DONE. Only after he said to flash in the chat. build is tested and works (Dec 30, about 35 seconds). keep and flash are NOT tested, try them first while he is there: does the board start by itself afterwards, without pressing RST?

## On the board now: tag flashed-dec-29 (Dec 29, 4:26 PM)
18 effects, the old remote layout (S1 color A, S2 color B, S5 faster, S6 intensity, S7 slower), My effects, themes, log, Advanced page with self-test, Count LEDs, line up the lights, strip type, color order, size, pins and hard reset. The firmware on next is far ahead of it, see below. It builds (Dec 30), nothing of it was flashed yet.
Aharon tested an earlier version with a strip: mostly works, some colors off. Color order or strip type is the likely reason, not confirmed.

## Done and still to do in the firmware
1. DONE in the firmware on next, not on the board: all 76 effects, each one matching the page LED by LED (match.js). They build. Not seen on a strip, and nobody measured yet how many pictures a second the board makes: look at Fireworks first, about 5 times the work of Bonfire, then Growing tree, 3 times. The 6 cut ones (3, 31, 40, 62, 97, 102) are out. My effects on a new menorah is START_MINE in effect_table.h, the same list as START in js/state.js.
2. DONE in the firmware on next, not on the board: remote S1 intensity, S2 faster, S6 slower, S5 color A, S7 color B. S5 and S7 drop the extra colors of a theme.
3. DONE in the firmware on next, not on the board: speed and intensity in 10 steps of 10%. Speed from a tenth of normal to 4 times, 5 to 8 times for slow effects, 1.85 times for effects that flash (2, 21, 60, 71, 72, 77: keep it, for people who can't take flashing). Intensity: strength(least, normal, most) in effects/_shared.js and _shared.h says what an effect does at 10%, 50% and 100%.
4. DONE in the firmware on next, not on the board: Rainbow is a normal theme of 6 colors, the firmware has no rainbow setting anymore. Two-color effects move slowly through blended themes of 3 colors or more, see pair() in js/colors.js, colorA() and colorB() in effects/_shared.h.
5. DONE in the firmware on next, not on the board: only Count the nights changes the bulbs. Shamash, then nights 1 to 8, right to left, during its first round.
6. DONE in the firmware on next, not on the board: optional remote pairing, see js/pairing.js and firmware/remote.h. The list survives a power loss, other remotes are ignored but still show in the log, a hard reset clears it.
7. Rows 69, 82 and 83 of the features sheet: DONE in the firmware on next, not on the board. Pins without the two button lights that don't exist, all technical settings on the Advanced page, and the new structure.
8. DONE in the firmware on next, not on the board: every effect starts at its own speed and intensity each time it is turned on, changes are not remembered (Aharon, Dec 30: always go back). All start at 50% now, Aharon can set others.
9. DONE in the firmware on next, not on the board, never tried with real parts: 24-hour timer with delay, eco, dimmer at night, the 4 box buttons and 2 lights, hard reset from the box. After night 8 it stays on night 8, everything on (Aharon, Dec 30).
   - Sunset sensor: the code is there but off. It needs the threshold from Aharon's logger (sunLevel in shared.h, POST /menorah sl=mV). Without it, "At sunset", eco and dimmer do nothing. The 10 minutes and the 1.2 in sensor.h are guesses.
   - Clock chip: readChip() and writeChip() in clock.h are empty until the chip is known. Until then, after a power loss the 24 hours start again, unless a phone opens the page: then it goes on where it was. Nothing catches up on missed sunsets yet.
   - The buttons connect to ground, the lights are on when the pin is high. That is an assumption.
   - On a regular ESP32 pins 34 and up are skipped for buttons, they would press by themselves without a resistor. The Nano is fine.
10. DONE in the firmware on next, not on the board: Export setup on the Advanced page, js/export.js. "settings" in the file has the names of POST /menorah. To make a file the built-in preset: not written yet, wait for the first real file. The presets are PRESETS in shape.h and SPEC in js/shape.js, and there is no place yet for a built-in calibration, strip type or pins.
11. DONE in the firmware on next, not on the board: locks (shared.lockRemotes, shared.lockBox), set on the Settings page. A locked remote still shows in the log. The hard reset on the box always works and takes both locks off.
12. DONE in the firmware on next, never tried on a board: update firmware on the Settings page, js/update.js. It sends the file to WLED's own /update. The version is MENORAH_VERSION in version.h, the build bot fills it in, everything else says test. The board that is flashed now can't be updated this way: it has WLED's old release name, so it needs one more flash by cable.
The Settings page is for customers. The Advanced page is only for factory settings and technical things (Aharon, Dec 30).
Still to do: Wi-Fi password. That part of the page is hidden on the board (class "pre").
Another name for something can already be taken by Arduino: wled.h knows some of those names, the rest only shows in the real build.

## Waiting on Aharon
- Can customers change the risky settings (strip type, power limit, pins), or do those need a code? Now everything is open on the Advanced page.
- Effects as files (row 81): the recipe format.
- Making the repo public and turning Pages on: only he can. Are the names of the programs in the color themes OK in public? Asked, no permission yet.
- A slider for white, from candle to daylight, under the color wheel: suggested Dec 30, no answer yet.
- Real LED counts, strip type and voltage, and the color order that worked. Does the remote send anything while a button is held (hold the moon for 5 seconds and look in the log)?
- Which end of each strip gets data (assumed: flame end for branches and top, bottom for the 10 ft main stem). QR names.
- Hebrew and Chinese wording checked by native speakers.
- Before selling: have a lawyer look at NOTICE.md and the printed manual. The manual needs a line about WLED, the licence and the address of the source.
