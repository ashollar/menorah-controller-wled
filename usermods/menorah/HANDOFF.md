# Beams of Light color menorah: where things stand (Dec 30, 2026)

## Links
- Homepage preview: https://claude.ai/artifact/C64BpJJBHrL1ffzNMG7iKt
- Features list, every decision so far: https://claude.ai/artifact/XmixZUe6B1m5N5p4BSgTqD (sheet "Features", header row 6). Update it with every decision.
- Effects sheet, every effect with its number, kept or cut, colors and so on: https://claude.ai/artifact/TBoeuBQRHhDN2zCy9ZV2Xh. This is the list to follow, not memory.

## How we work
- Only the color menorah for now, 10 ft and 6 ft.
- Design work changes only the homepage and the features list. Firmware is flashed in one go, when testing or when asked.
- Compiling happens on this computer. The board can be erased.
- Short answers. Whole files, not snippets.

## Hardware
- Arduino Nano ESP32 (ESP32-S3), COM9, LED data on D2 (GPIO 5). Wi-Fi Menorah-d3bd08, no password, page at 4.3.2.1. WLED's own page for testing: 4.3.2.1/?wled
- Remote: GLEDOPTO 12-button, ESP-NOW, no pairing. Codes: ON 1, OFF 2, moon 3, small sun 8, large sun 9, S1-S7 16-22. The S5-S7 codes are not confirmed on the real remote. 4.3.2.1/remote lists what each press sent.

## Files (Downloads/WLED, branch menorah, WLED 16.1.0)
- usermods/menorah/menorah.cpp: all our firmware code. Effect id = its number on the homepage, never reused.
- usermods/menorah/homepage.html: the homepage source, same as the preview link.
- usermods/menorah/make_page.py: packs homepage.html into menorah_page.h. Run it before every build: python make_page.py homepage.html
- nano-flash/menorah-tests: wled.h is a stand-in for WLED, t.cpp tests the firmware code, sim.cpp + dev.py run the real page against it, ts.py tests the preview. Paths inside point to /home/claude and /tmp, so fix them first.
- wled00/FX.cpp: one edit, WLED_DISABLE_BUILTIN_FX leaves out WLED's own effects.
- nano-flash/AUTO BUILD AND FLASH.bat: builds, erases and flashes without a key press. Result in nano-flash/build-log.txt (BUILD OK, FLASH OK).

## On the board now (flashed Dec 29, 4:26 PM: BUILD OK, FLASH OK)
- Our homepage, 18 effects, remote (S5 faster, S7 slower, S6 intensity), My effects, live colors, themes, Rainbow, Log.
- New effects 109 Colors fading and 110 Colors one by one: the whole menorah moves through the theme. Not in My effects by default (startsInMine).
- Every section has its own data line (layLines in menorah.cpp). Factory pins: nights 1-8 on D2-D9, stem D10, top D11. A single test strip on D2 = night 1, bulb first, data at the flame end. The first 4 lines use WLED's normal outputs (RMT), the other 6 the parallel method (LCD), never tried on hardware yet.
- Current limit: 5000 mA for each line by WLED's estimate, instead of WLED's 850 mA for everything (with 10 lines that left the lights almost dark). Can be changed at 4.3.2.1/?wled and is kept.
- Advanced page works: self-test, Count LEDs, line up the lights, strip type, strip color order, menorah size, pins, hard reset. Saved counts and calibration are stored on the menorah and the effects use them. Still hidden (class "pre"): update firmware, and on Settings the timer, saving power and Wi-Fi password.
- Tools go through POST /tool, settings through POST /menorah (ft, cal, pins, co, st, reset). See the comments in menorah.cpp.
- Pins of the sensor, buttons, button lights and clock chip are only saved, nothing uses them yet.
- If the lines are changed by hand in WLED's LED settings, the menorah goes back to its own lines at the next start. The strip type, color order and current limit of the first line are kept.
- Aharon tested the 1:52 PM version Dec 29 with a real strip: mostly works, some colors off. Color order or strip type is the likely reason, not confirmed.
- Tested on the computer: t.cpp, dev.py. NOT tested yet: this version on the board, with a strip or with the remote.

## In the preview and homepage.html since then, NOT in menorah.cpp yet (Dec 30)
**Do not run make_page.py or flash until menorah.cpp has these too.** homepage.html is ahead of the firmware. menorah_page.h still matches what is on the board.
- 75 effects: 53 kept + 22 new, numbers 111-132 (133 and 134 were cut). Cut numbers are in GONE in homepage.html, and stay unused. On the board now but cut: 3, 31, 40, 62, 97, 102.
- New patterns (Stripes, Circles, Arrows, solid and smooth) are one formula: pat() with a shape, a direction and an edge. Diamonds, Aurora and Painter use the whole theme now.
- Remote layout: S1 intensity, S2 faster, S6 slower, S5 color A, S7 color B. S3, S4, moon, suns, ON and OFF as before. S5 and S7 drop the extra colors of a theme.
- Speed and intensity in 10 steps of 10%. Speed from a tenth of normal to 4 times (1.85 times for the effects in FLASHY). See rate() and inten().
- Rainbow is a normal theme of 6 colors, blended. Two-color effects move slowly through blended themes with 3 or more colors, except STEADY.
- Charge up has a midnight blue background, and Twin travelers is A over B like Traveling light.
- Bulbs (pixel 0): only Count the nights may change them. It lights the shamash, then nights 1 to 8, right to left. On the board no effect touches the bulbs yet, not even Count the nights.
- Remote pairing (Settings > Remote), optional. No paired remotes = every remote works. Otherwise only the ones in S.pair, up to 4, by the last 6 characters of the address. Pair = press "Pair a remote", then ON on that remote within 30 seconds. While waiting, that ON does nothing else. In the preview a button stands in for the remote. The firmware needs: keep the list after a power loss, ignore other remotes, clear it with a hard reset, and take part in GET and POST /menorah. Until then the pairing part is hidden on the board (class "pre").
- My effects starts with 13: START in homepage.html. Old saved lists are changed over by MOVED.
- Languages: English, Hebrew, Chinese. WORDS in homepage.html, the English text is the key. New text on the page needs a line there, or it shows in English.
- Tested in a browser on the computer: ts.py, every effect, every page and pop-up in 3 languages. t.cpp and dev.py were not run again, since the firmware didn't change. dev.py has to be changed for the new remote layout.

## Next in the firmware
1. Fix what the strip test shows. Then everything in the section above. Raise MAX_NUMBER to 132.
2. Speed and intensity kept after a power loss. Settings: timer, delay, saving power, Wi-Fi password. Box buttons with green + blue 10 s reset. Update from the page.
3. The other 63 kept effects.

## Waiting on Aharon
- Remote test results. Real LED counts, strip type, voltage, LEDs per meter.
- Which end of each strip gets data (assumed: flame end for branches and top, bottom for the 10 ft main stem).
- What happens after night 8. QR names. Hebrew and Chinese wording checked by native speakers.
