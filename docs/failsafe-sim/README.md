# Fail-safe simulation

1. On https://wokwi.com create a new ESP32 project.
2. Replace `sketch.ino` and `diagram.json` with the two files of this folder. Press play.
3. Do each test, take a screenshot with the serial monitor visible, and write the result.

| # | Action | Expected | Result |
|---|---|---|---|
| 1 | Start the simulation | LED off | OK: LED off at start |
| 2 | Green button (60 s) | LED off after 15 s, "was on for 15.0 s" | OK: was on for 15.0 s |
| 3 | Type `5` | LED off after 5 s | OK: was on for 5.0 s |
| 4 | Green, then red | LED off at once | OK: off when red pressed (1.4 s) |
| 5 | Type `b` | LED off at 15 s although `loop()` is stuck (the message prints at 30 s) | |

The simulation checks the timer logic only. It does not prove the real relay, the pump or the radio.
