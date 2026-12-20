# The three contracts

Nobody changes these without telling the whole group. Details and reasons are in the playbook.

## Uplink: LoRaWAN port 1, 6 bytes

| Byte | Meaning |
|---|---|
| 0 | moisture, percent (0 to 100) |
| 1 | relay state (0 = off, 1 = on) |
| 2-3 | raw sensor reading, big-endian |
| 4-5 | temperature in hundredths of a degree C, signed, big-endian. `0x7FFF` = no sensor |

Example: `1B 00 08 34 7F FF` is moisture 27, relay off, raw 2100, no temperature.

## Downlink: LoRaWAN port 10, 2 bytes

`[cmd][seconds]`: cmd 1 = pump on, 0 = pump off. The node limits "on" to 15 s on its own timer.
Through ChirpStack: `{"relay": "on", "seconds": 10}` encodes to `01 0A`.

## MQTT

| Topic | Who writes | Who reads |
|---|---|---|
| `eu433/gateway/#` | bridge, chirpstack | bridge, chirpstack |
| `application/<APP_ID>/device/<DEV_EUI>/event/up` | chirpstack | chirpstack, homeassistant |
| `application/<APP_ID>/device/<DEV_EUI>/command/down` | homeassistant | chirpstack |

Users: `chirpstack`, `bridge`, `homeassistant`. The rules are in `configuration/mosquitto/config/acl`.

## Ports

Open to the network: 8080 (ChirpStack), 8086 (InfluxDB), 8123 (Home Assistant).
Pi only (127.0.0.1): 1883 (MQTT) and 1700/udp (the forwarder's link to the Gateway Bridge).
