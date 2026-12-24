# M6 automation verification

**24 December 2026 · m6-homeassistant · Home Assistant 2026.12.2 · Docker Desktop 4.103.0**

The final run passed all 14 checks. A01–A12 used live MQTT exchanges with synthetic uplinks. A13 checked persistence in the running stack. A14 inspected the production YAML. The [timestamped run](screenshots/m6/automation-run.txt) records the inputs, Home Assistant states, downlinks and assertions in UTC. The browser displays local times.

## Reproduce the run

Follow the [setup guide](ha-setup.md). Use a dedicated laptop stack with only the idle `automation.m6_irrigation_test` enabled, alerts removed and the final delay set to one minute. The test publishes messages and can trigger real commands. Use the synthetic IDs and keep real devices disconnected.

Install Python 3 and `paho-mqtt` version 2 in the test environment. Generate a local long-lived access token under **Profile → Security**. Use a private shell to supply it without putting it in command history. The script reads the broker credentials from the existing ignored `.env`. It subscribes to the specific command topic before publishing, checks Home Assistant through its REST API and disconnects on exit.

```bash
python3 -m pip install 'paho-mqtt>=2,<3'
read -rs -p 'Local Home Assistant token: ' M6_HA_TOKEN
export M6_HA_TOKEN
bash scripts/test_ha_automation.sh
unset M6_HA_TOKEN
```

On Windows the equivalent entry point is `python scripts/test_ha_automation.py` with the same environment variable. The run takes about four minutes. Disable the test automation afterwards and revoke the temporary token. The identifiers default to the synthetic values in the setup guide. Override them only for another isolated test device using `M6_APP_ID` and `M6_DEV_EUI`.

## Results

| Case | Expected behavior | Observed result |
|---|---|---|
| M6-A01 | 45% emits nothing | PASS · 0 commands |
| M6-A02 | 45% to 25%, relay off, emits one command | PASS · 1 matching command at 21:47:36.736 UTC. Relay stayed off. |
| M6-A03 | Repeat 45% to 25% during cooldown | PASS · 0 additional commands after 1.74 seconds. [Single execution trace](screenshots/m6/09-cooldown-trace.png) |
| M6-A04 | After expiry, 45% to 20% with relay already on | PASS · 0 commands. [Relay condition failed](screenshots/m6/10-relay-trace.png). |
| M6-A05 | 30% is outside the trigger range | PASS · 0 commands |
| M6-A06 | 45% to 29%, relay off | PASS · 1 matching command |
| M6-A07 | 25%, 24%, 23%, 20% after expiry | PASS · 0 commands without a new crossing |
| M6-A08 | New crossing after expiry | PASS · 1 matching command |
| M6-A09 | Report off, on, off | PASS · all three states observed, 0 commands |
| M6-A10 | Different device reports 20% | PASS · configured moisture stayed at 45%, 0 commands |
| M6-A11 | Missing or nonnumeric moisture, missing relay, empty radio data and malformed JSON | PASS · 0 commands, no false zero or template errors in the checked log |
| M6-A12 | 45% off to 20% on in one uplink | PASS · 0 commands in three consecutive trials. [Final guard](screenshots/m6/14-guarded-relay.png) |
| M6-A13 | Restart Home Assistant and send fresh telemetry | PASS · configuration and history persisted, all five states updated after reconnect. [Dashboard](screenshots/m6/12-after-restart.png) · [History detail](screenshots/m6/13-history-detail.png) |
| M6-A14 | Check production rule and payload | PASS · strict 30% threshold, relay off, single mode, 10 seconds, 10-minute delay and both notification actions. Static audit only. |

The three recorded commands used `application/11111111-2222-4333-8444-555555555555/device/0000000000000006/command/down`. Each matched the following JSON and used a non-retained publish.

```json
{"devEui":"0000000000000006","confirmed":false,"fPort":10,"object":{"relay":"on","seconds":10}}
```

## Failure and correction

The initial A12 trial at 21:45:23 UTC emitted one unexpected command. The [initial trace](screenshots/m6/11-stale-relay.png) shows that the moisture trigger evaluated the previous off state while the same uplink reported on. A first attempt to require a fresh report then blocked A02 because unchanged off reports did not update the relay timestamp.

The revised binary sensor uses `force_update: true`. The automation waits up to one second for a relay report at or after the moisture transition. It checks the relay again and requires the triggering moisture reading to remain current before publication. The rerun passed A02 and all three A12 trials. This timing guard relies on the observed message processing order. Recheck it after Home Assistant upgrades.

An independent check with `scripts/fake_uplink.sh` and `mosquitto_sub` observed the same command after a fresh 45% to 25% crossing. The test automation was then disabled and a final 22% sample updated all five states.

The Home Assistant configuration checker passed for the local stack and a disabled production copy with synthetic notification entity names. Duplicate-key YAML checks, Jinja sample checks, Python compilation, Bash syntax check, Compose validation and the existing codec test also passed. The expected single-mode warning appeared during the cooldown test. The production alert sequence still has the failure risk described in the setup guide. M7 owns alert delivery and the team history checklist. Physical transmission, the pump and the firmware cutoff await hardware.
