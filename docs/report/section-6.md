# 6. Node hardware

*The real parts were not yet available when this section was written.*

## Parts and wiring

The node is an ESP32 DevKit with an SX1278 radio, a capacitive soil moisture sensor, a one-channel relay module and a
small DC pump (diagram: `docs/wiring-node.svg`). The sensor is powered at 3.3 V so that its output stays inside the
ADC range, and is read on GPIO34, an input-only ADC1 pin. The relay is driven by GPIO27. A capacitive probe was chosen
because it has no bare metal to corrode.

## Calibration

The firmware averages 16 ADC samples and maps the result to 0-100 % between a dry-air reading and an in-water
reading (`SOIL_DRY_RAW` and `SOIL_WET_RAW`). The values in `config.example.h` are placeholders (3000 and 1300); they
will be replaced by measurements on the real sensor. The percentage is relative to these two points;
it is not the water content of the soil by volume.

## Pump circuit and power

The pump has its own supply and meets the ESP32 only through the relay contacts. A 1N4007 diode across the pump, band
towards the positive side, absorbs the voltage spike when the current stops. The worst-case node current is estimated
at 232 mA (348 mA with a 50 % margin), so a 5 V, 1 A supply is planned; the pump (up to 370 mA running in the datasheet
used) gets a second 5 V, 1 A supply. Details: `docs/power.md`.

## Why the relay stays off at boot

The module is assumed to be active-low (to be checked on the real one). The firmware sets the pin to the OFF level as
the first action of `setup()`, before the serial port and the radio. A review of the code showed that on
Arduino-ESP32 core 3.x a `digitalWrite` made before `pinMode` is ignored, which would have left the pin LOW and the
pump on. A second write after `pinMode` fixes it on both 2.x and 3.x. This line is in the
simulation sketch; it still has to be added to `firmware/src/main.cpp`.

## Why the 15 s timer does not depend on the radio

Every ON command starts a one-shot `esp_timer`, limited to 15 s whatever the command asks. Its callback runs in the
ESP32 timer task and only drives the relay pin. It needs no downlink, no server and no progress in `loop()`, so a lost
OFF command or a disconnected antenna cannot keep the pump on. It does not protect against a relay contact that
sticks or an ESP32 that loses control of the pin.

## What was tested

The relay and timer code was run in the Wokwi simulator, with an LED in place of the relay (sketch and screenshots in
`docs/failsafe-sim/`).

| Test | Result |
|---|---|
| Start-up | LED off |
| ON for 60 s | off after 15.0 s |
| ON for 5 s | off after 5.0 s |
| OFF while on | off at once (after 1.4 s) |

The simulation checks the timer logic only. A blocked `loop()`, the real relay, the pump and the test with the antenna
unplugged are still to be checked.
