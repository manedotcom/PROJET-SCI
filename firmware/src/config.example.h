// Copy this file to config.h (which is listed in .gitignore) and fill in the real values.
#pragma once
#include <Arduino.h>

// ---- pins (ESP32 DevKit, VSPI: SCK 18, MISO 19, MOSI 23 are the board defaults) ----
const uint8_t PIN_NSS   = 5;    // radio chip select
const uint8_t PIN_DIO0  = 26;   // radio interrupt (RX/TX done)
const uint8_t PIN_DIO1  = 33;   // radio interrupt (timeout)
const uint8_t PIN_RST   = 32;   // radio reset
const uint8_t PIN_SOIL  = 34;   // capacitive sensor output, ADC1, input only
const uint8_t PIN_RELAY = 27;   // relay module input

// ---- relay logic: most opto-isolated modules close when the input is LOW ----
const uint8_t RELAY_ON_LEVEL  = LOW;
const uint8_t RELAY_OFF_LEVEL = HIGH;

// ---- calibration: write down the raw reading in dry air and in a glass of water ----
const long SOIL_DRY_RAW = 3000;   // replace with your own measurement
const long SOIL_WET_RAW = 1300;   // replace with your own measurement

// ---- timing ----
const uint32_t UPLINK_INTERVAL_S         = 30;   // Class C
const uint32_t UPLINK_INTERVAL_CLASS_A_S = 20;   // fallback: a downlink can only arrive after an uplink
const uint8_t  FAILSAFE_MAX_S            = 15;   // the relay never stays on longer than this

// ---- LoRaWAN ABP credentials: must equal what you typed into ChirpStack ----
const uint32_t DEV_ADDR = 0x00000000;                      // REPLACE
const uint8_t NWK_S_KEY[16] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };   // REPLACE
const uint8_t APP_S_KEY[16] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };   // REPLACE

// ---- ports ----
const uint8_t UPLINK_PORT   = 1;
const uint8_t DOWNLINK_PORT = 10;
