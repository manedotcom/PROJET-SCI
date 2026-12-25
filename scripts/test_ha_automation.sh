#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
: "${M6_HA_TOKEN:?Set a local Home Assistant API token for the isolated stack}"
exec python3 scripts/test_ha_automation.py
