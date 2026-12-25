# Bench test: soil sensor, relay, pump (M4, task 1)

Do the parts in order. Tick each line. Do not go on if a check fails. Diagram: `wiring-node.svg`.

**Safety.** Low voltage only (5 V or 12 V DC), never mains. Unplug USB and the pump supply before moving any wire.
No radio is needed for this test.

You need: ESP32 DevKit, USB data cable, breadboard, capacitive sensor, 1-channel relay module, one LED, one 330 ohm
resistor, pump, 1N4007 diode, separate pump supply, multimeter, glass of water.

## Part A: soil sensor

| Sensor wire | Goes to |
|---|---|
| VCC | ESP32 3V3 |
| GND | ESP32 GND |
| AOUT | ESP32 GPIO34 |

Upload, then open the serial monitor at 115200:

```cpp
void setup() { Serial.begin(115200); analogSetPinAttenuation(34, ADC_11db); }
void loop() {
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) { sum += analogRead(34); delay(2); }
  Serial.println(sum / 16);
  delay(1000);
}
```

- [ ] Sensor dry, in air. Wait 30 s. `SOIL_DRY_RAW` = ______
- [ ] Probe in water **up to the marked line only** (the electronics stay dry). Wait 30 s. `SOIL_WET_RAW` = ______
- [ ] Dry is higher than wet, and both are steady.

If the number hardly changes: check AOUT is on GPIO34, then read the timer chip on the sensor. Some boards with an
NE555 do not work properly at 3.3 V (TLC555 boards do). Do not feed 5 V into GPIO34; tell the leader.

## Part B: relay with an LED (pump not connected)

| From | To |
|---|---|
| Relay VCC | ESP32 5V (VIN) |
| Relay GND | ESP32 GND |
| Relay IN | ESP32 GPIO27 |
| 5 V (VIN) | relay COM |
| relay NO | 330 ohm resistor, then LED long leg |
| LED short leg | GND |

```cpp
const int RELAY = 27;
void setup() {
  pinMode(RELAY, OUTPUT);
  digitalWrite(RELAY, HIGH);   // off (active-low module)
  delay(5000);
}
void loop() {
  digitalWrite(RELAY, LOW);  delay(2000);   // on
  digitalWrite(RELAY, HIGH); delay(4000);   // off
}
```

- [ ] During the first 5 s: no click, LED off.
- [ ] Then: click and LED on for 2 s, click and LED off for 4 s.

**If the relay clicks or stays on at power-up**

1. Unplug. Make sure the pump is not connected.
2. The LED logic is inverted (on for 4 s, off for 2 s): the module is active-high. Swap `RELAY_ON_LEVEL` and
   `RELAY_OFF_LEVEL` in `config.h`, and HIGH and LOW in this sketch.
3. The relay never releases, even with IN at HIGH: a 5 V module may not see 3.3 V as "off". Measure IN to GND with
   the multimeter and tell the leader before going on. Do not connect 5 V to GPIO27.
4. A single short click only when USB is plugged in: note it and test again with the LED before adding the pump.

## Part C: pump

Unplug everything. Remove the LED and resistor, and the wire from ESP32 5V to COM.

| From | To |
|---|---|
| Pump supply + | relay COM |
| relay NO | pump + |
| pump - | pump supply - |
| 1N4007 | across the pump wires, **band (stripe) to pump +** |

The pump supply is **not** connected to the ESP32, not even its GND.

- [ ] A second person checked the diode direction (backwards = short circuit).
- [ ] Pump under water (do not run it dry).
- [ ] Power the ESP32 first, then the pump supply. Run the Part B sketch.
- [ ] Pump off for the first 5 s, then 2 s on, 4 s off. The ESP32 does not reset (serial monitor).
- [ ] With the multimeter in series in the pump supply +, running current = ______ mA (use the mA/10 A range that
      can take 500 mA).

## Report back

`SOIL_DRY_RAW`, `SOIL_WET_RAW`, pump current, relay type (active-low or high), sensor chip, one photo.
