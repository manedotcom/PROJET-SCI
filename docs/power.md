# Power budget of the node (M4, task 2)

## Node supply (5 V, USB), worst case: transmitting while the relay is on

|Part|Current used|Basis|Source|
|-|-|-|-|
|ESP32, 240 MHz, Wi-Fi off|68 mA|maximum in modem-sleep|https://documentation.espressif.com/esp32\_datasheet\_en.pdf|
|SX1278 transmitting|87 mA|typical at +17 dBm; we send at 10 dBm, so this is an upper bound|[https://cdn.sparkfun.com/assets/7/7/3/2/2/SX1276\_Datasheet.pdf](https://cdn.sparkfun.com/assets/7/7/3/2/2/SX1276_Datasheet.pdf)|
|Relay coil (SRD-05VDC)|71.4 mA|360 mW at 5 V|[https://lcsc.com/product-detail/Power-Relays\_Ningbo-Songle-Relay-SRD-05VDC-SL-C\_C35449.html](https://lcsc.com/product-detail/Power-Relays_Ningbo-Songle-Relay-SRD-05VDC-SL-C_C35449.html)|
|Soil sensor|5.7 mA|figure for a v2.0 board; ours is v1.2 type, to be measured|[https://core-electronics.com.au/capacitive-soil-moisture-sensor-v20.html.plain.md](https://core-electronics.com.au/capacitive-soil-moisture-sensor-v20.html.plain.md)|
|**Total**|**232 mA**|||
|**Minimum rating (+50%)**|**348 mA**|||

The relay module's LEDs, the DevKit's power LED and its USB chip are not counted. The ESP32-WROOM-32 datasheet asks
for a supply able to give [0.5 A](https://documentation.espressif.com/esp32-wroom-32_datasheet_en.html).
**Choose a 5 V, 1 A (or more) USB supply or power bank.**

## Pump supply (separate)

|Part|Current|Source|
|-|-|-|
|Mini submersible pump, 3 to 6 V|150 to 370 mA|[https://www.farnell.com/datasheets/4558745.pdf](https://www.farnell.com/datasheets/4558745.pdf)|
|**Minimum rating (370 + 50%)**|**555 mA**||

**Choose a separate 5 V, 1 A supply.** The start-up current is not given: measure the real pump (bench test, part C).
For a 12 V pump or valve, redo this table with its datasheet.

## Power bank run time (estimate, for the range test)

Class C keeps the receiver on: 68 + 11.5 (LoRa receive, 125 kHz) + 5.7 = about **85 mA** with the relay off.
A 10000 mAh (3.7 V) bank gives about 10000 x 3.7 / 5 x 0.85 = 6290 mAh at 5 V (0.85 = assumed converter
efficiency), so about **74 hours**.

