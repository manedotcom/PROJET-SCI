# Node pin map (ESP32 DevKit to SX1278)

| Module pad / part | ESP32 GPIO | Constant |
|---|---|---|
| SCK | 18 | board default (VSPI) |
| MISO | 19 | board default (VSPI) |
| MOSI | 23 | board default (VSPI) |
| NSS | 5 | PIN_NSS |
| DIO0 | 26 | PIN_DIO0 |
| DIO1 | 33 | PIN_DIO1 |
| RESET | 32 | PIN_RST |
| Soil sensor AOUT | 34 | PIN_SOIL |
| Relay IN | 27 | PIN_RELAY |

Checked against playbook Code tab section 7: no mismatch, no GPIO used twice.
