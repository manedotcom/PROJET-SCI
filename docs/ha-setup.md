# Home Assistant setup for smart irrigation

The laptop run used Windows, Docker Desktop 4.103.0 with its WSL 2 backend, Git Bash, Home Assistant 2026.12.2 and the repository Compose stack. The Docker CLI ran on Windows because the Ubuntu distribution lacked a Docker socket. On Linux or Ubuntu with Docker Desktop integration, use Bash from the repository root. Allow about 8 GB of memory for the stack.

## 1. Start the services

Use an isolated checkout for synthetic tests. Check that ports 8123, 1883, 8080 and 8086 are free. Inspect the scripts before running them. The initialization script preserves an existing `.env`. The MQTT user script replaces the password file, so run it only on a fresh installation. Keep the separate Home Assistant MQTT password in a secure local store.

```bash
bash scripts/init.sh
# Only if configuration/mosquitto/config/passwd is absent
bash scripts/mqtt_users.sh
docker compose config --quiet
docker compose up -d
docker compose ps
```

The Windows checkout needs LF shell scripts. In Git Bash, set `MSYS_NO_PATHCONV=1` for Docker commands to preserve container paths. The broker needs readable ACL and password files. On a Linux filesystem verify owner 1883 and permissions 640 if the broker reports an error. Windows bind mounts use Docker Desktop file sharing. The seven services are Home Assistant, Mosquitto, ChirpStack, Gateway Bridge, PostgreSQL, Redis and InfluxDB.

## 2. Configure MQTT and the five entities

Open [Home Assistant](http://localhost:8123) and create a local account. In **Settings → Devices & services → Add integration → MQTT**, enter `mosquitto`, port `1883`, user `homeassistant` and its local password. The container resolves the broker by service name. The broker exposes port 1883 on the host loopback interface for local tools.

![MQTT connected to mosquitto with five entities](screenshots/m6/01-mqtt.png)

Copy [the MQTT snippet](../homeassistant/snippets/mqtt-entities.yaml) into `homeassistant/configuration.yaml`, merging any existing `mqtt:` section. Replace the two placeholders with the same identifiers throughout. The laptop test uses these invented values.

```bash
APP_ID=11111111-2222-4333-8444-555555555555
DEV_EUI=0000000000000006
docker compose exec -T homeassistant python -m homeassistant --script check_config --config /config
docker compose restart homeassistant
bash scripts/fake_uplink.sh "$APP_ID" "$DEV_EUI" 22
```

Keep the automation disabled during dashboard setup. The script uses the authorized `chirpstack` publisher and defaults to raw 2400, relay off, RSSI −70 dBm and SNR 8.5 dB. The Home Assistant account reads uplinks and writes downlinks. The `chirpstack` account can also observe downlinks. See the [topic contract](contracts.md).

| Entity | Source | Observed state |
|---|---|---|
| `sensor.soil_moisture` | `object.moisture` | 22% |
| `sensor.soil_raw_reading` | `object.raw` | 2400 |
| `sensor.lora_rssi` | `rxInfo[0].rssi` | −70 dBm |
| `sensor.lora_snr` | `rxInfo[0].snr` | 8.5 dB |
| `binary_sensor.irrigation_relay` | `object.relay` | off |

![Five MQTT entities in the integration](screenshots/m6/02-states.png)

![Developer Tools showing moisture 22 and raw reading 2400](screenshots/m6/03-moisture-22.png)

## 3. Add the dashboard

In the dashboard raw configuration editor, append [the irrigation view](../homeassistant/snippets/dashboard.yaml) under `views:` as one list entry. The laptop used a dedicated YAML dashboard with the following configuration and a local file containing that same view.

```yaml
lovelace:
  dashboards:
    smart-irrigation:
      mode: yaml
      title: Smart Irrigation
      show_in_sidebar: true
      icon: mdi:sprout
      filename: m6-local/dashboard.yaml
```

Open [Smart Irrigation](http://localhost:8123/smart-irrigation/irrigation). Send the three samples and check each gauge reading. Use the history card arrow for a closer look at changes within a few minutes.

```bash
for moisture in 15 45 60; do
  bash scripts/fake_uplink.sh "$APP_ID" "$DEV_EUI" "$moisture"
  sleep 5
done
```

[15% dry](screenshots/m6/05-dashboard-dry.png) · [45% moderate](screenshots/m6/06-dashboard-moderate.png) · [60% wet](screenshots/m6/07-dashboard-wet.png) · [History](screenshots/m6/08-dashboard-history.png) · [Detailed history](screenshots/m6/13-history-detail.png)

## 4. Configure the automation

Use **Settings → Automations & scenes → Create automation → Edit in YAML**. Substitute identifiers in [the production snippet](../homeassistant/snippets/automation.yaml). Resolve both notification targets with M7 using `docs/notify-entities.md` when available. Verify the entities and delivery with M7 before enabling the production rule.

The rule checks the relay twice. MQTT updates moisture and relay separately. The second check waits up to one second for a fresh relay report and requires the original moisture reading to remain current. The relay uses `force_update` so unchanged off reports still reach Home Assistant. A missing or stale report blocks publication. The timing check assumes the moisture entity updates first, as observed on this stack.

For the isolated test, create a copy named **M6 irrigation test** with entity ID `automation.m6_irrigation_test`. Remove both notification actions and change only the final delay to `00:01:00`. Enable that copy alone. Keep the production delay at `00:10:00`. Follow the [test procedure](ha-automation-tests.md), then disable the test copy. The production snippet retains the playbook’s alert sequence. A delivery exception can stop the sequence before its delay. Propose `continue_on_error: true` on both notification actions for Abdou’s review and test the change with M7 before adoption.

## 5. Troubleshooting

- **Broker unavailable.** Check `docker compose ps` and `docker compose logs --tail=100 mosquitto homeassistant`. Verify the host, credentials and file permissions. Keep anonymous access disabled.
- **Unknown readings.** Send a fresh uplink after restart. The test publisher uses non-retained messages. Verify both identifiers, the JSON fields and the five entity IDs in Developer Tools. Missing moisture or relay values should remain unknown.
- **Duplicate IDs.** Check the MQTT entity registry for suffixes. Resolve duplicate definitions before editing dashboard references.
- **No graph.** Confirm Recorder is active and check the History panel. The laptop used Home Assistant’s local Recorder. The optional InfluxDB integration uses version 2, host `influxdb`, port 8086 and the organization, bucket and token in `.env`.
- **No downlink.** Check the automation trace, the starting reading, relay state, report timestamps, cooldown and subscriber permissions. A manual action run lacks the numeric trigger context. Use a fresh crossing.
- **Repeated commands.** Check for duplicate enabled automations and notification errors. A restart interrupts a running delay.
- **Credentials.** Keep local passwords, tokens, storage and databases out of Git. Review screenshots and logs before sharing.

[MQTT configuration](https://www.home-assistant.io/integrations/mqtt/) · [Binary sensor](https://www.home-assistant.io/integrations/binary_sensor.mqtt/) · [Automation modes](https://www.home-assistant.io/docs/automation/modes/) · [Action failures](https://www.home-assistant.io/docs/automation/building-blocks/#continuing-when-a-step-fails)
