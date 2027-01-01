# 5. Node firmware

## Role of the node
The node is an ESP32 with an SX1278 radio (433 MHz), a capacitive soil moisture sensor and a relay that drives the pump. Its program is in `firmware/src/main.cpp`. At startup (`setup`) it switches the relay off and configures the radio. It then repeats (`loop`): check for a command, and every 30 s measure the soil and send the result.

## LoRaWAN configuration
We use the RadioLib library with ABP activation: the device address and keys are written in `config.h`, which is not committed to Git, and must match ChirpStack. Our gateway listens on one channel only, so the node uses a single frequency (433.175 MHz) at data rate DR5 (SF7, 125 kHz). Adaptive data rate is off, the 1% duty-cycle limit is on and the transmit power is set to 10 dBm.

## Payload
The uplink is 6 bytes on port 1:

| Byte | Content |
|---|---|
| 0 | Moisture (0 to 100 %) |
| 1 | Relay state (0 off, 1 on) |
| 2–3 | Raw sensor reading, high byte first |
| 4–5 | Temperature, `7F FF` as no sensor is fitted |



## Commands and safety
A command is 2 bytes on port 10: on or off, and a duration. The node limits any "on" command to 15 s using its own timer, so the pump stops even if the radio link is lost.

## After a reset
The relay is set to off before anything else. The ESP32 keeps the LoRaWAN session and counters in its flash memory. At startup the program reloads them, so the message counter can continue instead of returning to 0. This matters because the server rejects messages with an old counter. The server does not send the counter back to the node. If the flash is erased or the keys change, the counter restarts at 0.

## Class C and Class A
We use Class C: the node listens almost continuously, so a pump command can arrive without waiting for the next uplink. Its cost is higher power consumption. If Class C cannot be enabled, the node falls back to Class A, where it listens only briefly after sending. It then sends every 20 s so that a command does not wait too long.

## Tests and limits
- `pio run` compiles the firmware successfully with no code fix (RAM 8.5 %, Flash 27.4 %, first build).
- Native tests of `payload.h`: **[write your `pio test -e native` result here]**.
- Not yet tested, for lack of hardware: radio transmission, downlink reception, Class C, sensor, relay, and counter recovery after a reset.
