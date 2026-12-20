// Soil node: ESP32 + SX1278 (433 MHz), LoRaWAN ABP on a single channel, Class C downlink,
// relay with a 15 s fail-safe that does not depend on the radio.
//
// Uplink   fPort 1, 6 bytes: [moisture %][relay 0/1][raw hi][raw lo][temp hi][temp lo]
//          temperature = int16 in 0.01 degC, 0x7FFF = no sensor fitted
// Downlink fPort 10, 2 bytes: [command][seconds]   command 1 = ON, 0 = OFF
#include <Arduino.h>
#include <Preferences.h>
#include <esp_timer.h>
#include <RadioLib.h>
#include "config.h"

// ------------------------------------------------------------------ radio objects
SX1278 radio = new Module(PIN_NSS, PIN_DIO0, PIN_RST, PIN_DIO1);

// Our own copy of the EU433 band plan. setup() cuts it down to one channel.
// The node keeps a pointer to Band, so edits made before beginABP() take effect.
LoRaWANBand_t Band;
LoRaWANNode node(&radio, &Band);

bool classC = false;

void halt(const char* what, int16_t state) {
  Serial.printf("[fatal] %s failed, code %d\n", what, state);
  while (true) { delay(1000); }   // the relay stays off
}

// ------------------------------------------------------------------ persistence
// RadioLib gives us two buffers to keep (counters and session). We store them in
// the ESP32's flash so a reboot does not send the frame counter back to 0.
Preferences prefs;

void storeBuffer(const char* key, uint8_t* buf, size_t len) {
  prefs.begin("lorawan", false);
  prefs.putBytes(key, buf, len);
  prefs.end();
}

void restoreBuffer(const char* key, uint8_t* buf, size_t len) {
  memset(buf, 0, len);   // first boot: nothing stored yet, RadioLib starts a new session
  prefs.begin("lorawan", false);
  prefs.getBytes(key, buf, len);
  prefs.end();
}

void storePersistence(uint8_t* buf, size_t len)   { storeBuffer("persist", buf, len); }
void restorePersistence(uint8_t* buf, size_t len) { restoreBuffer("persist", buf, len); }
void storeSession(uint8_t* buf, size_t len)       { storeBuffer("session", buf, len); }
void restoreSession(uint8_t* buf, size_t len)     { restoreBuffer("session", buf, len); }

// ------------------------------------------------------------------ relay and fail-safe
volatile bool relayIsOn = false;
esp_timer_handle_t failsafeTimer;

void relayOff() {
  digitalWrite(PIN_RELAY, RELAY_OFF_LEVEL);
  relayIsOn = false;
}

// Runs in the ESP32's timer task, so it fires even if loop() is busy or the radio is dead.
void onFailsafe(void*) { relayOff(); }

void relayInit() {
  digitalWrite(PIN_RELAY, RELAY_OFF_LEVEL);   // latch the OFF level first ...
  pinMode(PIN_RELAY, OUTPUT);                 // ... then drive the pin, so the pump never twitches at boot
  esp_timer_create_args_t args = {};
  args.callback = &onFailsafe;
  args.name = "relay-failsafe";
  esp_timer_create(&args, &failsafeTimer);
}

void relayOn(uint8_t seconds) {
  if (seconds < 1) seconds = 1;
  if (seconds > FAILSAFE_MAX_S) seconds = FAILSAFE_MAX_S;   // hard cap, whatever the command says
  esp_timer_stop(failsafeTimer);                            // restart the countdown (an error here just means it was not running)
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

// ------------------------------------------------------------------ sensor
uint16_t readMoistureRaw() {
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) {   // average 16 samples to smooth ADC noise
    sum += analogRead(PIN_SOIL);
    delay(2);
  }
  return sum / 16;
}

uint8_t readMoisturePercent(uint16_t raw) {
  long pct = map((long)raw, SOIL_DRY_RAW, SOIL_WET_RAW, 0, 100);   // dry reads high, wet reads low
  return (uint8_t)constrain(pct, 0, 100);
}

// ------------------------------------------------------------------ downlink
void handleDownlink(uint8_t port, const uint8_t* data, size_t len) {
  Serial.printf("[down] port %u, %u byte(s)\n", port, (unsigned)len);
  if (port != DOWNLINK_PORT || len < 2) return;
  if (data[0] == 1) {
    relayOn(data[1]);
  } else if (data[0] == 0) {
    relayStop();
  }
}

// Class C: RadioLib receives in the background; this only checks a flag, no SPI traffic.
void pollClassC() {
  static uint8_t buf[RADIOLIB_LORAWAN_MAX_PAYLOAD_SIZE];
  size_t len = 0;
  LoRaWANEvent_t evt;
  int16_t state = node.getDownlinkClassC(buf, &len, &evt);
  if (state > 0 && len > 0) handleDownlink(evt.fPort, buf, len);
}

// ------------------------------------------------------------------ uplink
void sendUplink() {
  uint16_t raw = readMoistureRaw();
  uint8_t pct = readMoisturePercent(raw);
  uint8_t up[6] = { pct, (uint8_t)(relayIsOn ? 1 : 0), (uint8_t)(raw >> 8), (uint8_t)(raw & 0xFF), 0x7F, 0xFF };

  static uint8_t down[RADIOLIB_LORAWAN_MAX_PAYLOAD_SIZE];
  size_t downLen = 0;
  LoRaWANEvent_t evtDown;

  Serial.printf("[up] moisture %u %%, raw %u, relay %s\n", pct, raw, relayIsOn ? "on" : "off");
  int16_t state = node.sendReceive(up, sizeof(up), UPLINK_PORT, down, &downLen, false, NULL, &evtDown);
  if (state < RADIOLIB_ERR_NONE) {
    Serial.printf("[up] sendReceive error %d\n", state);
  } else if (state > 0 && downLen > 0) {
    handleDownlink(evtDown.fPort, down, downLen);   // Class A fallback: the reply came in RX1 or RX2
  }
}

// ------------------------------------------------------------------ setup and loop
void setup() {
  relayInit();   // first thing: make sure the pump is off
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n[boot] soil node");
  analogSetPinAttenuation(PIN_SOIL, ADC_11db);   // full 0 to about 3.1 V range

  ConfigLoRa_t cfg;
  cfg.frequency = RADIOLIB_UNIT_MEGA(433);       // the LoRaWAN layer sets the real frequency
  int16_t state = radio.begin(cfg);
  if (state != RADIOLIB_ERR_NONE) halt("radio.begin", state);

  // One channel only: 433.175 MHz, and RX2 moved from 434.665 MHz / SF12 to 433.175 MHz / SF7 (DR5).
  Band = EU433;
  Band.txFreqs[1].freq = 0;
  Band.txFreqs[2].freq = 0;
  Band.rx2.freq = 433175000;
  Band.rx2.dr = 5;

  node.setCallbackStorePersistence(storePersistence);
  node.setCallbackRestorePersistence(restorePersistence);
  node.setCallbackStoreSession(storeSession);
  node.setCallbackRestoreSession(restoreSession);

  // NULL, NULL = LoRaWAN 1.0.x: one network session key.
  state = node.beginABP(DEV_ADDR, NULL, NULL, NWK_S_KEY, APP_S_KEY);
  if (state != RADIOLIB_ERR_NONE) halt("beginABP", state);

  state = node.loadBuffers();   // an error on the very first boot is normal: nothing saved yet
  Serial.printf("[lw] loadBuffers: %d\n", state);

  state = node.activateABP();
  if (state == RADIOLIB_LORAWAN_SESSION_RESTORED) {
    Serial.println("[lw] session restored, frame counters continue");
  } else if (state == RADIOLIB_LORAWAN_NEW_SESSION) {
    Serial.println("[lw] new session, frame counters start at 0");
  } else {
    halt("activateABP", state);
  }

  node.setDutyCycle(true); node.setADR(false);   // 1% duty-cycle limit on (RadioLib's default is off); fixed data rate
  state = node.setDatarate(5);   // DR5 = SF7 / 125 kHz
  if (state != RADIOLIB_ERR_NONE) halt("setDatarate", state);

  // The 433 MHz band has strict power limits (roughly 10 mW). Keep the transmit power low.
  state = node.setTxPower(10);   // dBm
  if (state != RADIOLIB_ERR_NONE) Serial.printf("[lw] setTxPower failed: %d\n", state);

  // Class C. In the RadioLib version we pinned, the continuous-receive window only learns
  // its frequency and data rate from a multicast call or from a network MAC command.
  // Stopping a (non-existent) multicast group copies the RX2 settings into it.
  node.stopMulticastSession(0, false);
  state = node.setClass(RADIOLIB_LORAWAN_CLASS_C);
  classC = (state == RADIOLIB_ERR_NONE);
  Serial.printf("[lw] Class C %s (code %d)\n", classC ? "on" : "NOT available, using Class A", state);
}

uint32_t lastUplink = 0;
bool firstUplink = true;

void loop() {
  pollClassC();

  uint32_t interval = (classC ? UPLINK_INTERVAL_S : UPLINK_INTERVAL_CLASS_A_S) * 1000UL;
  if (firstUplink || millis() - lastUplink >= interval) {
    firstUplink = false;
    sendUplink();
    lastUplink = millis();
  }
  delay(20);
}
