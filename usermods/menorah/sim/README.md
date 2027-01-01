# The simulated menorah

The online page has a second version at `sim/` on GitHub Pages: the board's own page, talking to the real firmware, built for the browser, on a made-up menorah. It's for trying everything without hardware, with real numbers, like how long a battery lasts (Aharon, Jan 1). `?demo` at the end works the same as on the preview: no Advanced page, no firmware update.

- **The firmware:** `nano-flash/menorah-tests/browser_sim.cpp` is `menorah.cpp` on the made-up menorah of `current.cpp`: the same strips, power meter, MOSFET and faults the tests use. Nothing is written twice. Whatever the firmware decides, it decides here too.
- **The page:** `make_page.py sim DIR` writes the board's page with `glue.js` first. `glue.js` sends everything the page asks the menorah (`/menorah`, `/tool`, `/log` and so on) to the firmware in the browser, runs its time on, and draws the Simulate menu: supply or battery, strips, chips, DIP switches, faults, speed, and pulling the plug.
- **Built by:** the homepage bot, `.github/workflows/menorah-page.yml`, with `build.sh`, on every push to next that changes the firmware or the page. It needs Emscripten (`apt install emscripten`). By hand: `usermods/menorah/sim/build.sh /tmp/site/sim`, then serve `/tmp/site` with any web server.
- **Not simulated:** the firmware update (it says it failed), Wi-Fi, the remote and the box buttons. The Simulate menu is in English only.
- **How right it is:** the made-up strips take 7, 6.3 and 5.5 mA per LED for red, green and blue at full, 1.1 mA dark, and the box 80 mA. The battery is a 12 V lead-acid one: 12.7 V full, 11.8 V empty. All of these can be changed in the menu.
