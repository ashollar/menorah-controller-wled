# Beams of Light color menorah: where things stand (Dec 30, 2026)

Read this first. The two sheets hold the decisions, this file holds how the code is laid out and what is where.

## Links
- Homepage preview: https://claude.ai/artifact/C64BpJJBHrL1ffzNMG7iKt
- Features sheet, every decision: https://claude.ai/artifact/XmixZUe6B1m5N5p4BSgTqD (sheet "Features", header row 6). Update it with every decision.
- Effects sheet, every effect: number, kept or cut, colors: https://claude.ai/artifact/TBoeuBQRHhDN2zCy9ZV2Xh. This is the list to follow, not memory.
- Code: https://github.com/ashollar/menorah-controller-wled (private). The same folder on Aharon's laptop: Downloads/WLED

## How we work
- Color menorah only, 10 ft and 6 ft. Short, plain answers. Say what was and wasn't tested.
- Never flash until Aharon says so in the chat.
- Don't guess when he cuts or renames something. Ask.
- Change one part at a time, and only that part. One commit for each change, saying what and why. Never write a whole file again to change a few lines.
- Before replacing the preview, check that nobody changed it in the meantime. It has been edited from the page before.
- Customers should not get too many options. Simple names that regular people understand.

## Git
- main = what is on the board. next = what we are working on. After a flash that works: merge next into main and add a tag, like flashed-dec-29.
- WLED's own GitHub jobs (.github/workflows) are deleted, delete them again after an update from WLED. main and next are on GitHub since Dec 30. The tag flashed-dec-29 is only on the laptop: its commit still has those jobs, and uploading it would start one.
- origin is Aharon's GitHub. upstream is WLED itself, only for getting updates. This is WLED 16.1.0 (tag v16.1.0) plus our commits.
- Our files: usermods/menorah, nano-flash, platformio_override.ini, a block in .gitignore, and one switch in wled00/FX.cpp (WLED_DISABLE_BUILTIN_FX leaves out WLED's own effects).

## Where things are, in usermods/menorah
page/ is the homepage in parts. Edit these, never homepage.html.
- page.html lists the parts in order. css/ and html/ are the looks and the text.
- effects.json: one line for each effect. Number, names in 3 languages, style, color type, speed and intensity yes or no, "start" (the speed and intensity it starts at every time it is turned on, in percent) and "top" (how many times faster than normal it is at 100%). The order is the order on the page. Numbers are never used again. New effects get the next free number, from 135 (133 and 134 were used and cut).
- js/effects/: how each effect is drawn, grouped by how it works, not by its style on the page. patterns = a formula over the whole menorah in the theme's colors, moving = things that move in the theme's colors, own_colors = the theme doesn't change it (color "fixed" in effects.json). _shared.js explains what an effect gets. The style in effects.json is only the filter on the page.
- js/shape.js, bulbs.js, sizes.js: the menorah. js/remote.js, pairing.js, colors.js, theme_list.js, theme_editor.js, wheel.js, speed.js, demo.js, timer.js, wifi.js and so on: one topic each. The first line of every file says what it does.
- lang/words.json: every text in English, Hebrew, Chinese. New text on the page needs a line here, or it shows in English.
make_page.py joins the parts:
- python make_page.py: writes homepage.html, the preview.
- python make_page.py board: also writes menorah_page.h, which goes on the board, and firmware/effect_starts.h (start and top of every effect). Needed before every build. It refuses while the firmware has effects that the page doesn't.
- python make_page.py check: says whether all three files are up to date.
The firmware is one add-on in parts, in firmware/. How they work together (Aharon's rule, features sheet row 83):
- Parts don't call each other to ask for something. shared.h holds everything they share: night, brightness, theme, My effects, sizes, pins and so on.
- Inputs only leave a request, in requests.h: leave(NEXT_NIGHT) for one step like a button press, or a Change with values. Inputs now: remote.h, web.h (the page). Next: box buttons, sensor, timer, one new file each, plus its #include and a line in menorah.cpp.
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
- sim.cpp + dev.py: the real page against the firmware. g++ -std=gnu++17 -O1 -I. sim.cpp -o /tmp/host/sim, then python dev.py. Run it alone, it depends on timing.
- match.cpp + match.js: every firmware effect against the page's own drawing code, LED by LED. g++ -std=gnu++17 -O1 -I. match.cpp -o /tmp/match && /tmp/match | node match.js. It gives the page's code the board's random numbers, so random effects match too.
- ts.py: the preview. compare.py old.html new.html: proves two versions of the page look and act the same, for when code is only moved.
- wled.h is a stand-in for WLED, so passing here doesn't prove that it builds for the board.

## Hardware
- Arduino Nano ESP32 (ESP32-S3), COM9. Wi-Fi Menorah-d3bd08, no password, page at 4.3.2.1. WLED's own page for testing: 4.3.2.1/?wled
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
1. DONE in the firmware on next, not on the board: all 75 effects, each one matching the page LED by LED (match.js). They build. Not seen on a strip, and nobody measured yet how many pictures a second the board makes: look at Fireworks first, about 5 times the work of Bonfire, then Growing tree, 3 times. The 6 cut ones (3, 31, 40, 62, 97, 102) are out. My effects on a new menorah is START_MINE in effect_table.h, the same list as START in js/state.js.
2. DONE in the firmware on next, not on the board: remote S1 intensity, S2 faster, S6 slower, S5 color A, S7 color B. S5 and S7 drop the extra colors of a theme.
3. DONE in the firmware on next, not on the board: speed and intensity in 10 steps of 10%. Speed from a tenth of normal to 4 times, 5 to 8 times for slow effects, 1.85 times for effects that flash (2, 21, 60, 71, 72, 77: keep it, for people who can't take flashing). Intensity: strength(least, normal, most) in effects/_shared.js and _shared.h says what an effect does at 10%, 50% and 100%.
4. DONE in the firmware on next, not on the board: Rainbow is a normal theme of 6 colors, the firmware has no rainbow setting anymore. Two-color effects move slowly through blended themes of 3 colors or more, see pair() in js/colors.js, colorA() and colorB() in effects/_shared.h.
5. DONE in the firmware on next, not on the board: only Count the nights changes the bulbs. Shamash, then nights 1 to 8, right to left, during its first round.
6. DONE in the firmware on next, not on the board: optional remote pairing, see js/pairing.js and firmware/remote.h. The list survives a power loss, other remotes are ignored but still show in the log, a hard reset clears it.
7. Rows 69, 82 and 83 of the features sheet: DONE in the firmware on next, not on the board. Pins without the two button lights that don't exist, all technical settings on the Advanced page, and the new structure.
8. DONE in the firmware on next, not on the board: every effect starts at its own speed and intensity each time it is turned on, changes are not remembered (Aharon, Dec 30: always go back). All start at 50% now, Aharon can set others. Still to do: timer, delay, saving power, Wi-Fi password, box buttons, update from the page. These parts of the page are hidden on the board (class "pre").
Another name for something can already be taken by Arduino: wled.h knows some of those names, the rest only shows in the real build.

## Waiting on Aharon
- Can customers change the risky settings (strip type, power limit, pins), or do those need a code? Now everything is open on the Advanced page.
- Effects as files (row 81): the recipe format. Version number (row 84): only suggested so far.
- Real LED counts, strip type and voltage, and the color order that worked. Does the remote send anything while a button is held (hold the moon for 5 seconds and look in the log)?
- Which end of each strip gets data (assumed: flame end for branches and top, bottom for the 10 ft main stem). What happens after night 8. QR names.
- Hebrew and Chinese wording checked by native speakers.
- Before selling: WLED's license (EUPL 1.2) and sharing the source, with a lawyer.
