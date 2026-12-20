# LoRaWAN smart irrigation

Soil sensor and relay on an ESP32, a single-channel 433 MHz LoRa gateway on a Raspberry Pi 4, ChirpStack v4 (EU433),
Mosquitto, InfluxDB and Home Assistant. The step-by-step guide and the explanations are in the
team playbook; this repository holds the files it refers to.

**Status.** The codec has a unit test that passes. The compose file, the YAML, TOML and JSON files and the
shell scripts were checked for syntax only. The firmware was reviewed against the RadioLib source but was
never compiled. Nothing here has been run on real hardware yet, so expect small fixes on the first bring-up.

## Layout

| Folder | What is in it | Playbook section |
|---|---|---|
| `docker-compose.yml`, `.env.example` | the seven containers and their settings | Code tab 3 |
| `configuration/chirpstack` | `chirpstack.toml` and the EU433 region file, edited | 5 |
| `configuration/mosquitto/config` | broker settings and the topic rules (ACL) | 4 |
| `configuration/chirpstack-gateway-bridge`, `postgresql` | copied unchanged from chirpstack-docker | 1 |
| `gateway/` | forwarder `config.json` and its systemd override | 6 |
| `firmware/` | ESP32 PlatformIO project | 8 |
| `codec/` | `codec.js` for ChirpStack and its test | 9 |
| `homeassistant/snippets` | MQTT entities, dashboard, automation | 10 |
| `scripts/` | secrets, MQTT users, fake uplink | |
| `docs/contracts.md` | payloads, topics, ports | |

## Bring-up on the Pi

1. Prepare the Pi and install Docker (Code tab, section 2).
2. `scripts/init.sh` creates `.env` with random secrets.
3. `scripts/mqtt_users.sh` creates the Mosquitto users (it asks for the Home Assistant password).
4. `docker compose up -d`, then `docker compose logs -f chirpstack` and look for errors.
5. Open ChirpStack on port 8080 (login `admin` / `admin`, change it now) and register the gateway,
   device profile and device (Code tab, section 11). Paste `codec/codec.js` into the device profile.
6. Open Home Assistant on port 8123 and follow Code tab, section 10.
7. Build and install the forwarder (Code tab, sections 2 and 6), using `gateway/`.
8. Copy `firmware/src/config.example.h` to `config.h`, fill in the keys, and flash with PlatformIO.

## Test without a radio

`scripts/fake_uplink.sh <APP_ID> <DEV_EUI> 25` publishes a decoded uplink, so the dashboard and the
automation can be tested early. Run the codec test with `cd codec && node test_codec.js .`.

## Radio

Both radio modules are XL1278-SMT (SX1278 chip, 433 MHz only). The whole stack uses ChirpStack's EU433 plan with one
channel, 433.175 MHz, SF7 / 125 kHz (DR5). The gateway forwarder uses `ic_model` SX1278. The firmware uses RadioLib's
`SX1278` class and `EU433` band and limits the transmit power to 10 dBm. In ChirpStack, pick region **EU433** in the
device profile. The 433 MHz band has strict power limits, so do not raise the power.

## Rules

- Nothing secret in Git. `.env`, the Mosquitto `passwd` file, `firmware/src/config.h` and Home Assistant's
  `.storage` folder are in `.gitignore`. Check `git status` before every commit.
- The main branch always works. Work in branches; the leader merges.
- The radio modules are XL1278-SMT (SX1278), which only work on 433 MHz, so the project uses the EU433 plan, channel 433.175 MHz. Tell Dr. Sehad.
