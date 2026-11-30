#pragma once
// LoRa transport for the M5Stack Cap LoRa-1262 (SKU U214) on a Cardputer-Adv.
//
// Hardware, from the M5Stack documentation for the cap:
//   SX1262  NSS=G5  RST=G3  BUSY=G6  DIO1/IRQ=G4  SCK=G40  MOSI=G14  MISO=G39
//   The SPI pins are the same ones the microSD slot uses; only the chip selects
//   differ (LoRa G5, SD G12), so both devices share one bus.
//   The RF antenna switch (SX_ANT_SW) hangs off P0 of a PI4IOE5V6408 I2C
//   expander at address 0x43 on the internal bus, and must be driven HIGH or
//   the radio receives nothing.
//
// The GNSS receiver on the cap (UART, G13/G15) is not used by PocketChat.
//
// Regulatory: this is a duty-cycle-limited band. Every transmission reserves
// its own airtime against a 1% budget per hour, and a message that does not fit
// the budget waits in the queue instead of going out. The limits below are the
// EU868 ones; other regions are selectable at runtime and use their own.

#include <Arduino.h>
#include <SPI.h>

namespace lora {

// --- regions ---------------------------------------------------------------
// Only EU868 is the default. The others exist because the hardware covers
// 868-923 MHz and someone outside Europe may legitimately need them; selecting
// one is the user's responsibility and is recorded in the UI.
enum Region : uint8_t {
  REGION_EU868 = 0, // 868.1 MHz, 14 dBm, 1% duty cycle  (default, EU/PL)
  REGION_US915 = 1, // 902.3 MHz, 20 dBm, dwell-time limited (US)
  REGION_COUNT = 2
};

struct RegionProfile {
  const char *name;
  float frequencyMhz;
  int8_t powerDbm;
  // Fraction of wall-clock time the radio may transmit, in percent.
  float dutyCyclePercent;
  // Regulatory note shown in the UI so the choice is never implicit.
  const char *note;
};

const RegionProfile &profile(Region r);

// --- radio settings --------------------------------------------------------
// SF9 / BW125 / CR4-5 is the compromise: long enough range for a handheld link,
// short enough airtime that a 115-byte chat frame fits the 1% budget.
struct RadioSettings {
  uint8_t spreadingFactor; // 7..12
  float bandwidthKhz;      // 125, 250, 500
  uint8_t codingRate;      // 5..8 (4/5 .. 4/8)
  uint16_t preambleSymbols;
  uint8_t syncWord;
};

extern const RadioSettings kChatSettings;

// --- state -----------------------------------------------------------------
struct Status {
  bool present;      // the SX1262 answered on SPI
  bool transmitting; // a frame is on the air right now
  int16_t lastRssi;  // dBm, of the last received frame (0 if none)
  int8_t lastSnr;    // dB
  uint32_t sent;     // frames transmitted since boot
  uint32_t received; // frames received since boot
  uint32_t dropped;  // transmit failures (CRC/timeout)
  // Duty-cycle accounting, in microseconds of airtime.
  uint32_t airtimeUsedUs;  // inside the current window
  uint32_t airtimeLimitUs; // budget for the window
  uint32_t windowStartMs;
};

// Bring up the shared SPI bus, the antenna switch and the radio. Returns false
// when the cap is absent or does not respond; the caller must treat that as
// "no LoRa hardware" and say so, not as a fatal error.
bool begin(Region region);

// Share of the current window's airtime budget already spent, in permille
// (1000 = the budget is exhausted). The network screen draws this as a bar, so
// a tester can see why a message is waiting instead of guessing.
uint16_t airtimeUsedPermille();

// Re-tune to another region without a reboot. Returns false if the radio is
// absent. Clears the duty-cycle accounting because the budget is per band.
bool setRegion(Region region);
Region region();

// Poll the radio: pulls a frame if one arrived and calls the callback with the
// raw bytes. Call from the main loop; never blocks longer than one SPI burst.
// Frames from this device are filtered out by the caller (WIRE self-check).
void poll(void (*onFrame)(const uint8_t *data, size_t len));

// Airtime of one frame at the current settings, in microseconds.
uint32_t airtimeFor(size_t bytes);

// True when a frame of this size fits the remaining budget right now.
bool canSend(size_t bytes);

// Milliseconds until a frame of this size would fit. Zero when it fits now.
uint32_t msUntilSendable(size_t bytes);

// Queue a frame. Returns false when the radio is absent or the frame cannot
// ever fit the budget (too large for the region's airtime cap).
bool enqueue(const uint8_t *data, size_t len);

// The queue drains in poll(). Depth is bounded so a chatty user cannot grow it
// without limit while the budget is exhausted.
uint8_t queued();
uint8_t queueCapacity();

Status status();

} // namespace lora
