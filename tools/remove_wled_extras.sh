#!/bin/bash
# Takes out the parts of WLED that the menorah doesn't use. They come back with every update from WLED, so run this again after one:
#   bash tools/remove_wled_extras.sh      then build, and commit if it works
# Nothing here goes into the firmware. What has to stay: wled00, pio-scripts, lib/NeoESP32RmtHI, tools/cdata.js, tools/WLED_ESP32*.csv, platformio.ini, package*.json, requirements*, .nvmrc, LICENSE.
set -e
cd "$(dirname "$0")/.."
out=(
  # WLED's add-ons, all but ours
  $(git ls-files usermods | cut -d/ -f2 | sort -u | grep -vx menorah | sed 's|^|usermods/|' | tr ' ' '?')
  # how to help with WLED, and its own robots
  AGENTS.md CHANGELOG.md CODE_OF_CONDUCT.md CONTRIBUTING.md test include boards .coderabbit.yaml
  $(git ls-files docs | grep -vxE 'docs/(features|effects)\.md' || true) # those two are ours
  .github/FUNDING.yml .github/ISSUE_TEMPLATE .github/PULL_REQUEST_TEMPLATE.md .github/agent-build.instructions.md .github/copilot-instructions.md .github/platformio_release.ini.template
  $(git ls-files .github/workflows | grep -v '/menorah-' || true)
  # settings for other editors, and samples
  .devcontainer .envrc .gitpod.yml .gitpod.Dockerfile .vscode platformio_override.sample.ini
  images/Readme.md images/macbook-pro-space-gray-on-the-wooden-table.jpg images/walking-with-iphone-x.jpg images/wled_logo_akemi.png images/wled_logo_old.png
  # for the older ESP8266, and tools for other things
  lib/ESP8266PWM lib/README
  tools/AutoCubeMap.xlsx tools/all_xml.sh tools/cdata-test.js tools/fps_test.htm tools/json_test.htm tools/multi-update.cmd tools/multi-update.sh
  tools/partitions-16MB_spiffs-tinyuf2.csv tools/partitions-4MB_spiffs-tinyuf2.csv tools/partitions-8MB_spiffs-tinyuf2.csv
  tools/stress_test.sh tools/udp_test.py tools/wbf-to-header-bidirectional-fontconverter.html tools/wled-tools
)
git rm -rq --ignore-unmatch -- "${out[@]}"
echo "Files left: $(git ls-files | wc -l)"
