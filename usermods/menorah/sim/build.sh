#!/usr/bin/env bash
# Builds the simulated menorah into one folder: the board's own page, glue.js, and the firmware for the browser. The homepage bot runs it, see README.md.
# Needs em++ (Emscripten) and python3. Usage, from the top of the repo: usermods/menorah/sim/build.sh site/sim
set -euo pipefail
out=${1:?the folder to build into}
python3 usermods/menorah/make_page.py sim "$out"
cp usermods/menorah/sim/glue.js "$out/"
em++ -std=gnu++17 -Os -I nano-flash/menorah-tests nano-flash/menorah-tests/browser_sim.cpp -o "$out/menorah-sim.js" \
  -s MODULARIZE=1 -s EXPORT_NAME=MenorahSim -s ENVIRONMENT=web -s ALLOW_MEMORY_GROWTH=1 \
  -s "EXPORTED_FUNCTIONS=['_sim_start','_sim_run','_sim_request','_sim_set','_sim_restart','_sim_state','_sim_branches']" \
  -s "EXPORTED_RUNTIME_METHODS=['ccall']"
ls -la "$out"
