#!/usr/bin/env bash
# Render the firmware's own screens.
#
# Compiles src/main.cpp — the real file, with its real draw functions — against
# stub Arduino/M5 APIs, then dumps the canvas after calling each screen. This is
# the closest thing to a screenshot that exists without the hardware: the glyph
# table, the layout constants and every coordinate are the ones that ship.
#
#   tools/render_firmware.sh [/tmp/fw]
#
# Requires g++ and the stubs in tools/stubs.
set -euo pipefail
cd "$(dirname "$0")/.."

OUT=${1:-/tmp/fw}
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT

python3 - "$WORK/font.inc" <<'PY'
import sys
data = open("tools/font5x7.bin", "rb").read()
rows = ["  " + ", ".join("0x%02X" % b for b in data[i:i+16]) + "," for i in range(0, len(data), 16)]
open(sys.argv[1], "w").write("static const uint8_t FONT5X7_DATA[] = {\n" + "\n".join(rows) + "\n};\n")
PY

cat > "$WORK/harness.cpp" <<'CPP'
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <algorithm>
#include <string>
#include <vector>
CPP
cat "$WORK/font.inc" >> "$WORK/harness.cpp"
cat >> "$WORK/harness.cpp" <<'CPP'

const uint8_t *M5Canvas_font_ptr = FONT5X7_DATA;

// The firmware translation unit, included so its statics are reachable.
#include "../../src/main.cpp"

// ── PNG writer (stored blocks; no image library) ───────────────────────────
static uint32_t crc32buf(const uint8_t *d, size_t n) {
  static uint32_t t[256]; static bool init = false;
  if (!init) { for (uint32_t i = 0; i < 256; i++) { uint32_t c = i;
      for (int k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1; t[i] = c; } init = true; }
  uint32_t c = 0xFFFFFFFFu;
  for (size_t i = 0; i < n; i++) c = t[(c ^ d[i]) & 0xFF] ^ (c >> 8);
  return c ^ 0xFFFFFFFFu;
}
static void be32(std::vector<uint8_t> &v, uint32_t x) {
  v.push_back((uint8_t)(x >> 24)); v.push_back((uint8_t)(x >> 16));
  v.push_back((uint8_t)(x >> 8)); v.push_back((uint8_t)x);
}
static void chunk(FILE *f, const char *type, const std::vector<uint8_t> &data) {
  std::vector<uint8_t> head; be32(head, (uint32_t)data.size());
  fwrite(head.data(), 1, head.size(), f); fwrite(type, 1, 4, f);
  if (!data.empty()) fwrite(data.data(), 1, data.size(), f);
  std::vector<uint8_t> forCrc(type, type + 4);
  forCrc.insert(forCrc.end(), data.begin(), data.end());
  std::vector<uint8_t> crc; be32(crc, crc32buf(forCrc.data(), forCrc.size()));
  fwrite(crc.data(), 1, 4, f);
}
static void save(const char *path, int scale = 2) {
  const int W = canvas.w * scale, H = canvas.h * scale;
  std::vector<uint8_t> raw;
  for (int y = 0; y < H; y++) {
    raw.push_back(0);
    for (int x = 0; x < W; x++) {
      uint16_t p = canvas.px[(y / scale) * canvas.w + (x / scale)];
      raw.push_back((uint8_t)(((p >> 11) & 0x1F) * 255 / 31));
      raw.push_back((uint8_t)(((p >> 5) & 0x3F) * 255 / 63));
      raw.push_back((uint8_t)((p & 0x1F) * 255 / 31));
    }
  }
  std::vector<uint8_t> z{0x78, 0x01};
  size_t i = 0;
  while (i < raw.size()) {
    size_t n = std::min<size_t>(65535, raw.size() - i);
    z.push_back(i + n >= raw.size() ? 1 : 0);
    z.push_back((uint8_t)(n & 0xFF)); z.push_back((uint8_t)(n >> 8));
    z.push_back((uint8_t)(~n & 0xFF)); z.push_back((uint8_t)((~n >> 8) & 0xFF));
    z.insert(z.end(), raw.begin() + i, raw.begin() + i + n); i += n;
  }
  uint32_t a = 1, b = 0;
  for (uint8_t v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
  be32(z, (b << 16) | a);
  FILE *f = fopen(path, "wb");
  const uint8_t sig[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
  fwrite(sig, 1, 8, f);
  std::vector<uint8_t> ihdr; be32(ihdr, (uint32_t)W); be32(ihdr, (uint32_t)H);
  ihdr.push_back(8); ihdr.push_back(2); ihdr.push_back(0); ihdr.push_back(0); ihdr.push_back(0);
  chunk(f, "IHDR", ihdr); chunk(f, "IDAT", z); chunk(f, "IEND", {});
  fclose(f);
}

static void seedChat() {
  snprintf(nickname, sizeof(nickname), "JAN");
  historyCount = 0;
  addMessage("ANNA", "Czesc, widzisz mnie?", false);
  addMessage("JAN", "Widze. Lacze LoRa, 868 MHz.", true);
  addRoomMessage(roomId, "ADMIN", "Spotkanie o 18:00", false, true);
  snprintf(inputLine, sizeof(inputLine), "zaraz wracam"); inputLen = strlen(inputLine);
}

int main() {
  const char *out = getenv("FW_OUT") ? getenv("FW_OUT") : "/tmp/fw";
  canvas.createSprite(240, 135);
  applyTheme();
  snprintf(wifiSsid, sizeof(wifiSsid), "Dom-5G");
  radioReady = true; loraReady = true; peerSeen = true; lastPeerMs = millis();
  seedChat();

  auto saveAs = [&](const char *name) {
    char path[256]; snprintf(path, sizeof(path), "%s-%s.png", out, name); save(path);
  };
  char path[256];

  drawChat();            snprintf(path, sizeof path, "%s-chat.png", out); save(path);
  themeId = 6; applyTheme(); drawChat();
  snprintf(path, sizeof path, "%s-chat-light.png", out); save(path);
  themeId = 0; applyTheme();

  drawSettings();        snprintf(path, sizeof path, "%s-settings.png", out); save(path);
  drawNetworkSettings(); snprintf(path, sizeof path, "%s-network.png", out); save(path);
  drawAbout();           snprintf(path, sizeof path, "%s-about.png", out); save(path);
  drawFiles();           snprintf(path, sizeof path, "%s-files.png", out); save(path);
  drawNickScreen();      snprintf(path, sizeof path, "%s-nick.png", out); save(path);
  drawPicker(true);      snprintf(path, sizeof path, "%s-language.png", out); save(path);
  drawWifiScan();        snprintf(path, sizeof path, "%s-scan.png", out); save(path);
  drawFilePin();         snprintf(path, sizeof path, "%s-pin.png", out); save(path);
  snprintf(codeInput, sizeof(codeInput), "ABCDEFGHJKLMNP");
  snprintf(pendingCode, sizeof(pendingCode), "ABCDEFGHJKLMNP");
  drawCodeCreated();     snprintf(path, sizeof path, "%s-code.png", out); save(path);
  drawCodeJoin();        snprintf(path, sizeof path, "%s-join.png", out); save(path);
  snprintf(wifiSsidDraft, sizeof(wifiSsidDraft), "Dom-5G");
  snprintf(wifiPassDraft, sizeof(wifiPassDraft), "tajnehaslo");
  drawWifiSetup();       snprintf(path, sizeof path, "%s-wifi.png", out); save(path);
  drawFileTarget();      snprintf(path, sizeof path, "%s-target.png", out); save(path);
  drawPicker(false);     snprintf(path, sizeof path, "%s-keyboard.png", out); save(path);

  // A Polish screen, with Polish letters in the message and the labels.
  languageId = LANG_PL;
  historyCount = 0;
  addMessage("ANNA", "Zażółć gęślą jaźń!", false);
  addMessage("JAN", "Ładnie widać ś, ź, ż, ą, ę.", true);
  snprintf(inputLine, sizeof(inputLine), "Ćma i źrebak"); inputLen = strlen(inputLine);
  auto savePl = [&](const char *name) {
    char p2[256]; snprintf(p2, sizeof(p2), "%s-%s-pl.png", out, name); save(p2);
  };
  drawChat();            savePl("chat");
  drawSettings();        savePl("settings");
  drawNetworkSettings(); savePl("network");
  drawAbout();           savePl("about");
  drawFiles();           savePl("files");
  drawPicker(true);      savePl("language");
  std::puts("rendered");
  return 0;
}
CPP

# src/lora.cpp is compiled for real: only the SPI radio library is stubbed.
cat > "$WORK/radiolib_stub.h" <<'STUB'
#pragma once
#include <Arduino.h>
#include <SPI.h>
#define RADIOLIB_SX126X_IRQ_TX_DONE 0x01
#define RADIOLIB_ERR_NONE 0
struct ModuleBase {
  ModuleBase(int, int, int, int) {}
  template <class... A> int begin(A...) { return -2; }
  int setFrequency(float) { return 0; }
  int setOutputPower(int) { return 0; }
  int setSpreadingFactor(int) { return 0; }
  int setBandwidth(float) { return 0; }
  int setCodingRate(int) { return 0; }
  int setPreambleLength(int) { return 0; }
  int setSyncWord(int) { return 0; }
  int setTCXO(float) { return 0; }
  int startTransmit(const uint8_t *, size_t) { return 0; }
  int finishTransmit() { return 0; }
  int startReceive() { return 0; }
  int readData(uint8_t *, size_t) { return 0; }
  int getPacketLength() { return 0; }
  uint16_t getIrqStatus() { return 0; }
  int clearIrqStatus() { return 0; }
  float getRSSI() { return 0; }
  float getSNR() { return 0; }
  int setCurrentLimit(float) { return 0; }
  int setDio2AsRfSwitch(bool) { return 0; }
  int setDio3AsTcxoCtrl(float, uint32_t) { return 0; }
  int standby() { return 0; }
  int sleep() { return 0; }
  size_t getTimeOnAir(size_t) { return 0; }
};
struct Module : ModuleBase { Module(int a, int b, int c, int d) : ModuleBase(a, b, c, d) {} };
class SX1262 : public Module { public: SX1262(Module *m) : Module(0, 0, 0, 0) { (void)m; } SX1262(int a, int b, int c, int d) : Module(a, b, c, d) {} };

STUB
mkdir -p "$WORK/inc"
cp "$WORK/radiolib_stub.h" "$WORK/inc/RadioLib.h"
g++ -std=c++17 -O1 -DPOCKETCHAT_ADMIN=0 -I "$WORK/inc" -I tools/stubs -I src -o "$WORK/fw" "$WORK/harness.cpp" src/lora.cpp
FW_OUT="$OUT" "$WORK/fw"
