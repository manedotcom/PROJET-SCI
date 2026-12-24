#!/usr/bin/env python3
"""Run on the isolated laptop stack with paho-mqtt >= 2 and M6_HA_TOKEN set."""
import json
import os
from pathlib import Path
from queue import Empty, Queue
from threading import Event
from time import monotonic, sleep
from datetime import datetime, timezone
from urllib.request import Request, urlopen

import paho.mqtt.client as mqtt

APP = os.getenv("M6_APP_ID", "11111111-2222-4333-8444-555555555555")
DEVICE = os.getenv("M6_DEV_EUI", "0000000000000006")
UP = f"application/{APP}/device/{DEVICE}/event/up"
DOWN = f"application/{APP}/device/{DEVICE}/command/down"
COMMAND = {"devEui": DEVICE, "confirmed": False, "fPort": 10,
           "object": {"relay": "on", "seconds": 10}}
MOISTURE = "sensor.soil_moisture"
RELAY = "binary_sensor.irrigation_relay"
TEST = "automation.m6_irrigation_test"
received = Queue()
ready = Event()


def log(*args):
    print(datetime.now(timezone.utc).isoformat(timespec="milliseconds"), *args, flush=True)


def state(entity):
    request = Request("http://localhost:8123/api/states/" + entity,
                      headers={"Authorization": "Bearer " + os.environ["M6_HA_TOKEN"]})
    with urlopen(request, timeout=5) as response:
        return json.load(response)


def wait_for(predicate, message, timeout=8):
    end = monotonic() + timeout
    while monotonic() < end:
        if predicate():
            return
        sleep(0.15)
    raise RuntimeError(message)


def idle():
    return state(TEST)["attributes"]["current"] == 0


def connect():
    values = dict(line.split("=", 1) for line in Path(".env").read_text().splitlines()
                  if "=" in line and not line.startswith("#"))
    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
    client.username_pw_set(values["MQTT_CHIRPSTACK_USER"], values["MQTT_CHIRPSTACK_PASSWORD"])

    def subscribed(client, userdata, mid, reasons, properties):
        if reasons and not reasons[0].is_failure:
            ready.set()

    def capture(client, userdata, message):
        log("DOWN", message.topic, message.payload.decode(), "retain", message.retain)
        received.put(message)

    client.on_subscribe = subscribed
    client.on_message = capture
    client.connect("127.0.0.1", 1883, 30)
    client.loop_start()
    client.subscribe(DOWN, qos=1)
    return client


def publish(client, moisture, relay="off", *, topic=UP, raw=2400, data=None):
    if data is None:
        data = {"object": {"moisture": moisture, "relay": relay, "raw": raw},
                "rxInfo": [{"rssi": -70, "snr": 8.5}]}
    payload = data if isinstance(data, str) else json.dumps(data)
    log("UP", topic, payload)
    client.publish(topic, payload, qos=1).wait_for_publish(timeout=5)
    if topic == UP and moisture is not None:
        wait_for(lambda: state(MOISTURE)["state"] == str(moisture)
                 and state(RELAY)["state"] == relay, "Home Assistant did not update")
        log("HA", moisture, relay)


def check(case, count=0):
    messages = []
    try:
        while True:
            messages.append(received.get(timeout=1.5))
    except Empty:
        pass
    if len(messages) != count:
        raise RuntimeError(f"{case}: expected {count} command(s), got {len(messages)}")
    for msg in messages:
        payload = json.loads(msg.payload)
        if (msg.topic != DOWN or msg.retain or payload != COMMAND
                or payload.get("confirmed") is not False):
            raise RuntimeError(f"{case}: incorrect command")
    log("PASS", case, "commands", count)


def run(client):
    if not ready.wait(8):
        raise RuntimeError("No subscription acknowledgement")
    active = [row["entity_id"] for row in all_states()
              if row["entity_id"].startswith("automation.") and row["state"] == "on"]
    if active != [TEST] or not idle():
        raise RuntimeError("Use an isolated stack with only the idle M6 test automation enabled")
    publish(client, 45)
    check("M6-A01")
    started = monotonic()
    publish(client, 25)
    check("M6-A02", 1)
    publish(client, 45)
    publish(client, 25)
    elapsed = monotonic() - started
    if elapsed >= 60 or idle():
        raise RuntimeError("Second crossing missed the cooldown")
    log("Second crossing after", round(elapsed, 2), "seconds")
    check("M6-A03")
    wait_for(idle, "Cooldown did not expire", 70)
    publish(client, 45, "on")
    publish(client, 20, "on", raw=2500)
    check("M6-A04")
    publish(client, 45)
    publish(client, 30)
    check("M6-A05")
    publish(client, 45)
    publish(client, 29)
    check("M6-A06", 1)
    wait_for(idle, "Cooldown did not expire", 70)
    for moisture in (25, 24, 23, 20):
        publish(client, moisture)
    check("M6-A07")
    publish(client, 45)
    publish(client, 25)
    check("M6-A08", 1)
    wait_for(idle, "Cooldown did not expire", 70)
    for relay in ("off", "on", "off"):
        publish(client, 45, relay)
    check("M6-A09")
    publish(client, 20, topic=UP.replace(DEVICE, "ffffffffffffffff"))
    if state(MOISTURE)["state"] != "45":
        raise RuntimeError("Unrelated telemetry changed the configured device")
    check("M6-A10")
    for data in ({"object": {"relay": "off"}}, {"object": {"moisture": "bad", "relay": "off"}},
                 {"object": {"moisture": 20}}, {"object": {"moisture": 45, "relay": "off"}, "rxInfo": []},
                 "{bad json"):
        publish(client, 45)
        publish(client, None, data=data)
        sleep(0.8)
        if state(MOISTURE)["state"] == "0":
            raise RuntimeError("Invalid measurement became zero")
    check("M6-A11")
    for _ in range(3):
        publish(client, 45)
        publish(client, 20, "on")
        wait_for(idle, "An ON relay started a watering cycle")
    check("M6-A12")


def all_states():
    request = Request("http://localhost:8123/api/states",
                      headers={"Authorization": "Bearer " + os.environ["M6_HA_TOKEN"]})
    with urlopen(request, timeout=8) as response:
        return json.load(response)


if __name__ == "__main__":
    client = connect()
    try:
        run(client)
    except (OSError, RuntimeError, ValueError, KeyError) as error:
        log("FAIL", error)
        raise SystemExit(1)
    finally:
        client.disconnect()
        client.loop_stop()
