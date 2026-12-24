# 8. Dashboards and Automation

## 8.1 Home Assistant integration

Home Assistant subscribes to the ChirpStack uplink topic for one application and device. Mosquitto authenticates the client and limits its access to the topics in the project contract. The MQTT templates read moisture, raw sensor output and relay state from the decoded JSON object. They also extract received signal strength (RSSI) and signal-to-noise ratio (SNR) from the first radio reception entry.

## 8.2 Dashboard

The moisture gauge uses red below 30%, yellow from 30% to 49% and green from 50% to 100%. The adjacent card shows the raw reading, signal measurements and relay state reported by the node. A 24-hour history graph links changes in soil moisture to relay activity.

![Smart Irrigation dashboard showing 60% moisture and relay off](../screenshots/m6/08-dashboard-history.png)

*Figure 8.1. Home Assistant after the 15%, 45% and 60% simulated uplinks. The short test sequence appears at the right edge of the 24-hour graph.*

## 8.3 Irrigation rule

A crossing below 30% triggers the rule. The relay must report off before Home Assistant publishes an unconfirmed port 10 command requesting ten seconds of watering. A second check waits for a fresh relay report because Home Assistant processes moisture and relay updates separately. The production rule sends Telegram and email alerts, then waits ten minutes. Single execution mode suppresses new runs during that interval. Soil that stays below 30% requires a fresh crossing to trigger another request.

## 8.4 Software validation

The laptop test used a one-minute delay with alerts disabled. At 45% the subscriber received no command. The transition to 25% produced one command with the expected device ID and duration. A second crossing during the delay produced no further message. After the delay expired, a transition from 45% to 20% with the relay already on failed the relay condition. The [test record](../ha-automation-tests.md) includes timestamps and Home Assistant traces.

## 8.5 Limitations

These tests establish MQTT publication and dashboard behavior using synthetic data. Radio delivery, pump operation and the independent 15-second firmware cutoff require hardware verification. M7 owns alert delivery tests. A notification failure can interrupt the production sequence before the cooldown, so the team should review error handling before deployment.
