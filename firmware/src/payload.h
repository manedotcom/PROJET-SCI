// Payload logic with no Arduino dependency, so it can be tested on a laptop.
#pragma once
#include <stdint.h>

// Dry reads high, wet reads low. The result is limited to 0..100.
inline uint8_t moistureToPercent(uint16_t raw, long dryRaw, long wetRaw) {
  long pct = ((long)raw - dryRaw) * 100 / (wetRaw - dryRaw);
  if (pct < 0) pct = 0;
  if (pct > 100) pct = 100;
  return (uint8_t)pct;
}

// [moisture %][relay 0/1][raw hi][raw lo][temp hi][temp lo], 0x7FFF = no sensor
inline void packUplink(uint8_t pct, bool relayOn, uint16_t raw, uint8_t out[6]) {
  out[0] = pct;
  out[1] = relayOn ? 1 : 0;
  out[2] = (uint8_t)(raw >> 8);
  out[3] = (uint8_t)(raw & 0xFF);
  out[4] = 0x7F;
  out[5] = 0xFF;
}
