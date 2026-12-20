#!/usr/bin/env bash
# Creates the Mosquitto password file for the three users in configuration/mosquitto/config/acl.
# Run once after scripts/init.sh and BEFORE `docker compose up -d`.
# chirpstack and bridge take their passwords from .env; homeassistant's is typed here.
set -euo pipefail
cd "$(dirname "$0")/.."
[ -f .env ] || { echo "Run scripts/init.sh first"; exit 1; }
set -a; . ./.env; set +a
dir="$PWD/configuration/mosquitto/config"
: > "$dir/passwd"
mp() { docker run --rm -v "$dir:/mosquitto/config" eclipse-mosquitto:2 \
         mosquitto_passwd -b /mosquitto/config/passwd "$1" "$2"; }
mp "$MQTT_CHIRPSTACK_USER" "$MQTT_CHIRPSTACK_PASSWORD"
mp "$MQTT_BRIDGE_USER" "$MQTT_BRIDGE_PASSWORD"
read -r -s -p "Choose a password for the Home Assistant MQTT user: " hapw; echo
mp homeassistant "$hapw"
# the broker runs as user 1883 in the official image and refuses files it does not own
sudo chown 1883:1883 "$dir/passwd" "$dir/acl" || echo "chown failed: run it by hand if the broker complains"
sudo chmod 640 "$dir/passwd" "$dir/acl" || true
echo "Password file written. Now: docker compose up -d"
