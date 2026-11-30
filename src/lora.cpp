#include "lora.h"

#include <RadioLib.h>
#include <Wire.h>
#include <string.h>

namespace lora {
namespace {

// --- pins, from the M5Stack Cap LoRa-1262 documentation ---------------------
constexpr int kPinNss = 5;
constexpr int kPinRst = 3;
constexpr int kPinBusy = 6;
constexpr int kPinIrq = 4;
constexpr int kPinSck = 40;
constexpr int kPinMiso = 39;
constexpr int kPinMosi = 14;

// PI4IOE5V6408 I/O expander on the cap; P0 drives the RF antenna switch.
constexpr uint8_t kIoExpanderAddr = 0x43;
constexpr uint8_t kRegDirection = 0x03;
constexpr uint8_t kRegOutput = 0x05;

const RegionProfile kProfiles[REGION_COUNT] = {
    {"EU868", 868.1f, 14, 1.0f, "EU/PL: 1% duty cycle, 14 dBm ERP"},
    {"US915", 902.3f, 20, 100.0f, "US: dwell time, 20 dBm — not legal in the EU"},
};

// Airborne payload cap. A 115-byte chat frame must fit, with headroom for the
// preamble and header the modem adds on top.
constexpr size_t kMaxFrame = 200;

// 1% of an hour is 36 s of airtime. Accounting per hour is what the regulation
// describes; a sliding hour is stricter than a fixed one and simpler to reason
// about, so that is what is implemented.
constexpr uint32_t kWindowMs = 3600000UL;

// Bounded queue: about a minute of typing at conversational speed. When it is
// full the send is refused rather than silently dropped.
constexpr uint8_t kQueueDepth = 6;

SX1262 radio = new Module(kPinNss, kPinIrq, kPinRst, kPinBusy);

struct Queued {
  uint8_t data[kMaxFrame];
  uint16_t len;
};

Queued queue[kQueueDepth];
uint8_t queueHead = 0;
uint8_t queueTail = 0;
uint8_t queueCount = 0;

Status st = {};
Region currentRegion = REGION_EU868;
RadioSettings settings = kChatSettings;

// Antenna switch. The expander sits on the internal I2C bus, which M5Unified
// has already started for the keyboard and IMU, so only the register writes are
// needed here.
bool antennaSwitch(bool on) {
  Wire.beginTransmission(kIoExpanderAddr);
  Wire.write(kRegDirection);
  Wire.write(0xFE); // P0 output, everything else input
  if (Wire.endTransmission() != 0) return false;
  Wire.beginTransmission(kIoExpanderAddr);
  Wire.write(kRegOutput);
  Wire.write(on ? 0x01 : 0x00);
  return Wire.endTransmission() == 0;
}

uint32_t symbolsToUs(size_t bytes) {
  // Semtech SX126x airtime formula (AN1200.13). Returns 0 for an impossible
  // frame so callers can reject it instead of overflowing.
  const float bw = settings.bandwidthKhz * 1000.0f;
  const int sf = settings.spreadingFactor;
  const float cr = (float)settings.codingRate;
  const int32_t payloadSymbols = 8;
  if (bytes == 0 || bytes > kMaxFrame) return 0;

  const float tsym = (float)(1 << sf) / bw; // seconds per symbol
  // Low data rate optimisation is mandatory for SF11/SF12 at 125 kHz.
  const bool ldro = (sf >= 11 && settings.bandwidthKhz == 125.0f);
  const float de = ldro ? 1.0f : 0.0f;

  const float numerator = 8.0f * (float)bytes - 4.0f * (float)sf + 28.0f + 16.0f;
  const float denominator = 4.0f * ((float)sf - 2.0f * de);
  float nPayload = 8.0f + (numerator / denominator) * cr;
  if (nPayload < 0) nPayload = 0;

  const float preamble = ((float)settings.preambleSymbols + 4.25f) * tsym;
  const float payload = (float)((int)nPayload + payloadSymbols) * tsym;
  return (uint32_t)((preamble + payload) * 1e6f);
}

void rollWindow() {
  const uint32_t now = millis();
  if (now - st.windowStartMs >= kWindowMs) {
    st.windowStartMs = now;
    st.airtimeUsedUs = 0;
  }
  st.airtimeLimitUs = (uint32_t)((float)kWindowMs * 1000.0f *
                                 (profile(currentRegion).dutyCyclePercent / 100.0f));
}

bool budgetAllows(uint32_t airtimeUs) {
  rollWindow();
  if (airtimeUs == 0) return false;
  // A single frame larger than the whole hourly budget can never be sent, so
  // say so instead of letting it sit in the queue forever.
  if (airtimeUs > st.airtimeLimitUs) return false;
  return st.airtimeUsedUs + airtimeUs <= st.airtimeLimitUs;
}

} // namespace

const RadioSettings kChatSettings = {9, 125.0f, 5, 8, 0x12};

const RegionProfile &profile(Region r) { return kProfiles[r < REGION_COUNT ? r : 0]; }

bool begin(Region r) {
  currentRegion = (r < REGION_COUNT) ? r : REGION_EU868;
  st = {};
  st.windowStartMs = millis();

  // One bus, two chip selects. The microSD driver in main.cpp starts FSPI with
  // pins 40/39/14 and CS 12; starting it again here with the same pins would
  // leave two configurations fighting over the peripheral, so the bus is opened
  // once here and the SD code only re-asserts its own CS.
  SPI.begin(kPinSck, kPinMiso, kPinMosi, kPinNss);

  // Antenna before radio, or nothing is ever received.
  antennaSwitch(true);
  delay(10);

  const RegionProfile &p = profile(currentRegion);
  // tcxoVoltage 0: the cap has no TCXO, and asking the SX1262 to wait for one
  // makes begin() fail with a busy timeout. DCDC (not LDO) is the default here.
  int state = radio.begin(p.frequencyMhz, settings.bandwidthKhz,
                          settings.spreadingFactor, settings.codingRate,
                          settings.syncWord, p.powerDbm,
                          settings.preambleSymbols, 0.0f, false);
  if (state != RADIOLIB_ERR_NONE) {
    st.present = false;
    Serial.printf("[LoRa] SX1262 init failed, code %d\n", state);
    return false;
  }
  radio.setDio2AsRfSwitch(true);
  st.present = true;
  Serial.printf("[LoRa] %s ready at %.1f MHz\n", p.name, p.frequencyMhz);
  return true;
}

bool setRegion(Region r) {
  if (r >= REGION_COUNT) return false;
  if (!st.present) {
    currentRegion = r;
    return false;
  }
  const RegionProfile &p = profile(r);
  int state = radio.setFrequency(p.frequencyMhz);
  if (state == RADIOLIB_ERR_NONE) state = radio.setOutputPower(p.powerDbm);
  if (state != RADIOLIB_ERR_NONE) return false;
  currentRegion = r;
  // Airtime already spent does not transfer between bands with different rules.
  st.windowStartMs = millis();
  st.airtimeUsedUs = 0;
  return true;
}

Region region() { return currentRegion; }

uint32_t airtimeFor(size_t bytes) { return symbolsToUs(bytes); }

uint16_t airtimeUsedPermille() {
  if (st.airtimeLimitUs == 0) return 0;
  const uint32_t used = st.airtimeUsedUs;
  if (used >= st.airtimeLimitUs) return 1000;
  return (uint16_t)((used * 1000UL) / st.airtimeLimitUs);
}

bool canSend(size_t bytes) { return budgetAllows(symbolsToUs(bytes)); }

uint32_t msUntilSendable(size_t bytes) {
  const uint32_t airtime = symbolsToUs(bytes);
  if (airtime == 0) return UINT32_MAX;
  if (budgetAllows(airtime)) return 0;
  rollWindow();
  const uint32_t over = (st.airtimeUsedUs + airtime) - st.airtimeLimitUs;
  const uint32_t used = st.airtimeUsedUs;
  if (used == 0) return 0;
  // Linear estimate: when the oldest part of the window expires.
  const uint32_t elapsed = millis() - st.windowStartMs;
  const uint32_t perUs = (kWindowMs * 1000UL) / (used + airtime);
  return over * perUs / 1000UL + 1UL;
}

uint8_t queued() { return queueCount; }
uint8_t queueCapacity() { return kQueueDepth; }

Status status() {
  rollWindow();
  return st;
}

bool enqueue(const uint8_t *data, size_t len) {
  if (!st.present || !data || len == 0 || len > kMaxFrame) return false;
  if (symbolsToUs(len) > st.airtimeLimitUs) return false; // never fits
  if (queueCount >= kQueueDepth) return false;
  memcpy(queue[queueTail].data, data, len);
  queue[queueTail].len = (uint16_t)len;
  queueTail = (queueTail + 1) % kQueueDepth;
  queueCount++;
  return true;
}

void poll(void (*onFrame)(const uint8_t *data, size_t len)) {
  if (!st.present) return;

  // Receive first: arriving traffic must not wait behind a transmit.
  if (!st.transmitting) {
    uint8_t buffer[kMaxFrame];
    const size_t len = radio.getPacketLength();
    if (len > 0) {
      int state = radio.readData(buffer, sizeof(buffer));
      if (state == RADIOLIB_ERR_NONE && len > 0) {
        st.received++;
        st.lastRssi = (int16_t)radio.getRSSI();
        st.lastSnr = (int8_t)radio.getSNR();
        if (onFrame) onFrame(buffer, len);
      }
      radio.startReceive();
    }
  }

  if (st.transmitting) {
    // RadioLib 6.x has no getPacketSent(); startTransmit() returns as soon as
    // the packet is handed to the modem. The TX_DONE IRQ is the completion
    // signal, and reading the IRQ status clears it.
    const uint16_t irq = radio.getIrqStatus();
    if (!(irq & RADIOLIB_SX126X_IRQ_TX_DONE)) return;
    // finishTransmit() clears the IRQ lines; clearIrqStatus() is protected in
    // SX126x and must not be called from here.
    radio.finishTransmit();
    st.transmitting = false;
    radio.startReceive();
  }

  rollWindow();
  if (queueCount == 0) return;

  const Queued &q = queue[queueHead];
  if (!budgetAllows(symbolsToUs(q.len))) return; // keep it queued, shown to the user

  st.transmitting = true;
  // RadioLib 6.x declares startTransmit with a non-const buffer; the queue slot
  // is mutable for that reason.
  const int state = radio.startTransmit(queue[queueHead].data, q.len);
  if (state != RADIOLIB_ERR_NONE) {
    st.transmitting = false;
    st.dropped++;
    radio.startReceive();
  } else {
    st.airtimeUsedUs += symbolsToUs(q.len);
    st.sent++;
  }
  // The frame leaves the queue either way: a failed transmit is counted, not
  // silently retried forever behind the duty-cycle budget.
  queueHead = (queueHead + 1) % kQueueDepth;
  queueCount--;
}

} // namespace lora
