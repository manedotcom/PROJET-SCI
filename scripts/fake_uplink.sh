#!/usr/bin/env bash
# Publishes a ChirpStack-style decoded uplink to the broker, so the dashboard and the
# automation can be tested with no radio. Usage: scripts/fake_uplink.sh <APP_ID> <DEV_EUI> [moisture%] [raw]
set -euo pipefail
cd "$(dirname "$0")/.."
APP_ID=${1:?application id (from the ChirpStack application URL)}
DEV_EUI=${2:?device EUI (16 hex digits)}
M=${3:-25}; RAW=${4:-2400}
set -a; . ./.env; set +a
MSG="{\"object\":{\"moisture\":$M,\"relay\":\"off\",\"raw\":$RAW},\"rxInfo\":[{\"rssi\":-70,\"snr\":8.5}]}"
docker compose exec -T mosquitto mosquitto_pub -h localhost \
  -u "$MQTT_CHIRPSTACK_USER" -P "$MQTT_CHIRPSTACK_PASSWORD" \
  -t "application/$APP_ID/device/$DEV_EUI/event/up" -m "$MSG"
echo "published moisture=$M raw=$RAW"
