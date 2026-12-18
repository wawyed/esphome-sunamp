# ESPHome Sunamp reader

Reads a Sunamp heat battery into Home Assistant with an ESP32 and ESPHome. It only listens to the
Sunamp controller's serial output; it cannot control anything.

You get a **Sunamp** device with the three temperatures inside the store, their average, the
controller's own charge level and whether it is asking for heat.

Not made or endorsed by Sunamp. Tested on one Thermino 210 xPlus with controller `HP58-SG V12.2.0`.
You build and connect this at your own risk, and it may affect your warranty.

## Safety

**Isolate all power to the Sunamp before opening it. It contains mains wiring.** A heat pump or solar
diverter may feed it from a second circuit, so check that every supply is off. If you are not competent
to do this, ask someone who is.

## Parts

- ESP32 DevKit (ESP32-WROOM-32)
- A screw-terminal breakout board and an enclosure (optional, but tidy)
- A USB power supply and cable for the ESP32
- Two wires from the Sunamp's control board to the ESP32

## Flashing

You need ESPHome 2026.9.0 or newer. Wireless updates are encrypted with the same `api_key`.

Do this **before** wiring the ESP32 to the Sunamp, and check that it joins your network and appears in
Home Assistant.

1. In the ESPHome dashboard, create a new device and replace its configuration with
   [`sunamp-reader.yaml`](sunamp-reader.yaml).
2. Add these to your ESPHome `secrets.yaml`:

   ```yaml
   wifi_ssid: "your network"
   wifi_password: "your Wi-Fi password"
   fallback_password: "at least 8 characters"
   api_key: "a 32-byte base64 key"      # the ESPHome documentation for `api` can generate one
   ```

3. Install it on the ESP32 over USB the first time, with nothing connected to the Sunamp.
4. Home Assistant finds the device by itself. Add it and give it the API key.

## Wiring

The Sunamp control board has a pin header marked `J8`, with `GND`, `SCL`, `SDA`, `RX`, `TX` and `+5V`.

| Sunamp `J8` | ESP32    |
| ----------- | -------- |
| `TX`        | `GPIO16` |
| `GND`       | `GND`    |

`+5V` is not used. `GPIO16` is marked `RX2` or `P16` on many boards.

`TX` is a 3.3 V signal, measured on the author's controller, so it connects straight to the ESP32. Only
one controller has been measured.

**Never connect a computer to the ESP32 while it is wired to the Sunamp.** It would join the Sunamp's
ground to your computer's, and it is not known whether that side is isolated from the mains. Power the
ESP32 from a USB power supply and update it over Wi-Fi.

![The J8 header on the Sunamp control board](docs/images/sunamp-j8.jpg)

*The `J8` header. The wires go to `TX` and `GND`; the angle of the photo makes that hard to see.*

![ESP32 on a screw-terminal board](docs/images/esp32-box.jpg)

*The ESP32 in its box, to show the parts. Follow the table, not the wire positions in this photo.*

**No readings?** The ESPHome log should show a `raw:` line about every 10 seconds. If it shows none,
check that the two plugs on `J8` are not swapped and are on `TX`, not `RX`.

## What you get

| Entity           | Meaning                                                         |
| ---------------- | --------------------------------------------------------------- |
| Temp 1           | Temperature near the bottom of the store (cold water end)       |
| Temp 2           | Middle                                                          |
| Temp 3           | Top (hot water end)                                             |
| Temp Avg         | Average of the three                                            |
| SOC              | The controller's own charge level, in steps of 25 %             |
| Charge demand    | 1 while the controller is asking for heat, otherwise 0          |

A reading becomes unknown if nothing arrives from the Sunamp for 60 seconds.

The three sensors sit inside the phase change material, so they do not read like a water tank's: the
temperature stays nearly level for a long time while the material melts or sets. The positions above
are those of the Thermino 210 xPlus.

To show these on a dashboard, see [Sunamp Card](https://github.com/wawyed/sunamp-card): give it Temp 3, Temp 2
and Temp 1 as its `temperatures`, top to bottom.

## The serial data

The controller sends a line about every 10 seconds at 9600 baud. An example, with a field that may
identify the unit replaced:

```
HP58-SG V12.2.0 0/0/0 F:0, TS: 57.50, 62.25, 64.75, err: 0, SOHT: 0, ELCD: 1, extD: 0, SOC: 4, CHG: 0, DC_R1: 0, DC_R2: 0, RLY: 0, RLY1: 0, CL: 0, L3: 0, DSR: 0
```

- `TS`: the three temperatures.
- `SOC`: charge level from 0 to 4.
- `CHG`: 1 when asking for heat.
- The other fields are not known. Any of them can be read by using its name as a `sunamp_id`.

## Another controller version?

Uncomment the `raw:` lines in the configuration, flash, and open an issue with a few lines from the
"Sunamp raw" sensor and your Sunamp model. Check the first part of the line for anything that looks like
a serial number and remove it. Then comment `raw:` out again.

## Development

The line parsing has no ESPHome dependency:

```sh
g++ -std=c++17 -Wall -Wextra -Werror tests/test_parser.cpp -o test_parser && ./test_parser
```

`esphome compile tests/compile.yaml` builds the example against the component in your checkout.

## Licence

See [LICENSE](LICENSE): MIT for the Python code, GPLv3 for the C++ code, as ESPHome itself.
