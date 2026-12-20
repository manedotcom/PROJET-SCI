#!/usr/bin/env bash
# Creates .env from .env.example with random secrets. Safe to re-run: it never overwrites.
set -euo pipefail
cd "$(dirname "$0")/.."
if [ -f .env ]; then echo ".env already exists, nothing changed"; exit 0; fi
cp .env.example .env
for k in POSTGRES_PASSWORD MQTT_CHIRPSTACK_PASSWORD MQTT_BRIDGE_PASSWORD INFLUXDB_PASSWORD; do
  sed -i "s|^$k=.*|$k=$(openssl rand -hex 16)|" .env
done
for k in CHIRPSTACK_API_SECRET INFLUXDB_TOKEN; do
  sed -i "s|^$k=.*|$k=$(openssl rand -hex 32)|" .env
done
chmod 600 .env
echo ".env created with random secrets. Keep it out of Git (the .gitignore already does)."
