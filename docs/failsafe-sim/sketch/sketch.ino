// Fail-safe simulation (M4, task 3). LED on GPIO27 = relay (active-low: LOW = lit).
// Green button: ON for 60 s (must stop at 15 s). Red button: OFF.
// Serial monitor: 5 = ON 5 s, 6 = ON 60 s, 0 = OFF, b = block loop() for 30 s after an ON 60 s.
#include <Arduino.h>
#include <esp_timer.h>

const uint8_t PIN_RELAY = 27, PIN_BTN_ON = 14, PIN_BTN_OFF = 13;
const uint8_t RELAY_ON_LEVEL = LOW, RELAY_OFF_LEVEL = HIGH;
const uint8_t FAILSAFE_MAX_S = 15;

volatile bool relayIsOn = false;
volatile uint32_t offAtMs = 0;       // added for the simulation: when the relay went off
uint32_t onAtMs = 0;                 // added for the simulation
bool wasOn = false;
esp_timer_handle_t failsafeTimer;

// ---- copied from firmware/src/main.cpp ----
void relayOff() {
  digitalWrite(PIN_RELAY, RELAY_OFF_LEVEL);
  relayIsOn = false;
  offAtMs = millis();
}

void onFailsafe(void*) { relayOff(); }

void relayInit() {
  digitalWrite(PIN_RELAY, RELAY_OFF_LEVEL);
  pinMode(PIN_RELAY, OUTPUT);
  digitalWrite(PIN_RELAY, RELAY_OFF_LEVEL);
  esp_timer_create_args_t args = {};
  args.callback = &onFailsafe;
  args.name = "relay-failsafe";
  esp_timer_create(&args, &failsafeTimer);
}

void relayOn(uint8_t seconds) {
  if (seconds < 1) seconds = 1;
  if (seconds > FAILSAFE_MAX_S) seconds = FAILSAFE_MAX_S;
  esp_timer_stop(failsafeTimer);
  esp_timer_start_once(failsafeTimer, (uint64_t)seconds * 1000000ULL);
  digitalWrite(PIN_RELAY, RELAY_ON_LEVEL);
  relayIsOn = true;
  Serial.printf("[relay] ON for %u s\n", seconds);
}

void relayStop() {
  esp_timer_stop(failsafeTimer);
  relayOff();
  Serial.println("[relay] OFF");
}
// ---- end of copy ----

void command(uint8_t seconds) {
  Serial.printf("[cmd] ON for %u s\n", seconds);
  relayOn(seconds);
  onAtMs = millis();
  wasOn = true;
}

bool pressed(uint8_t pin, bool &last) {
  bool now = digitalRead(pin) == LOW;
  bool edge = now && !last;
  last = now;
  return edge;
}

void setup() {
  relayInit();
  pinMode(PIN_BTN_ON, INPUT_PULLUP);
  pinMode(PIN_BTN_OFF, INPUT_PULLUP);
  Serial.begin(115200);
  Serial.println("[boot] relay off");
}

void loop() {
  static bool lastOn = false, lastOff = false;
  if (pressed(PIN_BTN_ON, lastOn)) command(60);
  if (pressed(PIN_BTN_OFF, lastOff)) relayStop();
  if (Serial.available()) {
    char c = Serial.read();
    if (c == '5') command(5);
    if (c == '6') command(60);
    if (c == '0') relayStop();
    if (c == 'b') { command(60); delay(30000); }   // loop is stuck; the timer must still fire
  }
  if (wasOn && !relayIsOn) {
    Serial.printf("[relay] was on for %.1f s\n", (offAtMs - onAtMs) / 1000.0);
    wasOn = false;
  }
  delay(30);   // also debounces the buttons
}
