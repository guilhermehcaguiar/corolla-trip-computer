# pinout/

Bench pinout, from `hardware/kicad/Corolla_Trip_Computer_PROTO_V1`. The firmwares
mirror it in `src/config/BoardPins.h`. It does not authorize any vehicle connection.

| Signal | ESP32-C3 (output) | Series resistor | ESP32-S3 (input) |
|---|---|---|---|
| SPD | GPIO0 | R2, 1 k | GPIO6 |
| RPM | GPIO1 | R3, 1 k | GPIO7 |
| INJ | GPIO3 | R4, 1 k | GPIO15 |
| ILL | GPIO10 | R5, 1 k | GPIO16 |

| ESP32-S3 only | GPIO |
|---|---|
| OLED SCK / MOSI / CS / DC / RST | 10 / 11 / 12 / 13 / 14 |
| Left / right button (active low, internal pull-up) | 4 / 5 |
| FUEL (RV1 10 k, R1 1 k, C1 100 nF) | 1 (ADC1_CH0) |

Both boards share GND. Their 3V3 rails are never joined.
