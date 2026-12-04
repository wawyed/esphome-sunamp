# sunamp component

Reads the serial output of a Sunamp heat battery controller from a UART (9600 baud).

```yaml
sensor:
  - platform: sunamp
    uart_id: my_uart   # optional
    sensors:
      - sunamp_id: temp1
        name: Temp 1
```

`sunamp_id` is `temp1`, `temp2`, `temp3`, `tempAvg`, or the name of any `name: value` field the
controller sends after the temperatures. A value that is not in the line, or is not a number, is not
published.

`raw` (optional) is a text sensor with every received line, for looking at other controller versions.
It changes often, so it adds many rows to the Home Assistant database.

See [the main README](../../README.md) for wiring and a complete configuration.
