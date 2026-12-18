# ESPHome Sunamp reader

An ESPHome external component (`components/sunamp/`, C++ with Python config) that reads a Sunamp heat battery's controller over its serial port, plus an example device config, `sunamp-reader.yaml`.

## Checks

- Parser test: `g++ -std=c++17 -Wall -Wextra -Werror tests/test_parser.cpp -o test_parser && ./test_parser`
- Compile check: `esphome compile tests/compile.yaml` (`tests/secrets.yaml` holds placeholders only).
- CI runs both on every push and pull request (`.github/workflows/test.yml`).

## Rules

- Tested on one Thermino 210 xPlus (controller `HP58-SG V12.2.0`): say so when describing support, and do not claim other models work without a report.
- Not made or endorsed by Sunamp: keep that line in the README.
- Releases are GitHub releases with plain version tags (`1.0.0`, `1.0.1`; no `v`): create one only when asked.
- Wiring: J8 TX and GND, TX is 3.3 V. Photos and examples must not show a real house.
