// Screen layouts for the offline preview. Only the *arrangement* lives here —
// the drawing primitives all come from src/ui.h, which is what ships.

static ui::Palette midnight() {
  return {rgb(8,12,20), rgb(19,25,38), rgb(31,40,58), rgb(238,242,250),
          rgb(138,150,172), rgb(86,196,255), rgb(74,214,140), rgb(255,176,64),
          rgb(255,105,120)};
}
static ui::Palette daylight() {
  return {rgb(250,248,242), rgb(255,255,255), rgb(230,228,220), rgb(18,22,30),
          rgb(110,116,132), rgb(0,112,190), rgb(20,128,84), rgb(190,110,0),
          rgb(190,40,60)};
}

static void chatBody(FakeCanvas &d, const ui::Palette &p) {
  // Three visible messages. A card is 22 px: 8 px of name, 8 px of text, 3 px
  // of padding each side. Own messages carry the accent, a signed notice is
  // marked by a bar on the left rather than a whole coloured card, so it reads
  // as an annotation instead of a message from a person.
  struct M { const char *nick; const char *text; int kind; };
  const M msgs[] = {
      {"ANNA", "Czesc, widzisz mnie?", 0},
      {"JAN", "Widze. Lacze LoRa, 868 MHz.", 1},
      {"ADMIN", "Spotkanie o 18:00", 2},
  };
  int y = ui::BODY_TOP;
  for (const M &m : msgs) {
    const int h = 22;
    d.fillRoundRect(8, y, ui::W - 16, h, 4, m.kind == 1 ? p.panel2 : p.panel);
    if (m.kind == 2) d.fillRect(8, y, 2, h, p.warn);
    ui::text(d, 15, y + 2, m.nick, m.kind == 2 ? p.warn : (m.kind == 1 ? p.accent : p.muted));
    ui::textEllipsis(d, 15, y + 11, m.text, 32, m.kind == 2 ? p.warn : p.ink);
    y += h + 2;
  }
  // The LoRa airtime line sits on its own row, above the composer.
  int qx = ui::text(d, 10, 100, "QUEUE 2/6", p.warn);
  qx = ui::text(d, qx + 4, 100, "\u00b7", p.muted);
  ui::text(d, qx + 4, 100, "NEXT IN ~34S", p.muted);
}

static void composer(FakeCanvas &d, const ui::Palette &p, const char *who, const char *typed, bool caret) {
  d.fillRoundRect(6, 112, ui::W - 12, 15, 5, p.panel2);
  d.fillRect(6, 113, 2, 13, p.accent);                 // live-input marker
  int x = ui::text(d, 13, 116, who, p.accent);
  x = ui::text(d, x + 3, 116, ">", p.muted);
  x = ui::text(d, x + 4, 116, typed, p.ink);
  if (caret) ui::text(d, x, 116, "_", p.accent);
}

static FakeCanvas renderChat(const ui::Palette &p, bool light) {
  FakeCanvas d(ui::W, ui::H);
  d.font = FONT5X7;
  d.fillScreen(p.bg);
  // Header: line 1 is identity (brand then room), line 2 is the link. The
  // status occupies the right of line 1 only, so no two pieces of text can
  // collide however long the language makes them.
  ui::header(d, p, nullptr, nullptr, p.muted);
  int hx = ui::text(d, 10, 3, "POCKETCHAT", p.muted);
  hx = ui::text(d, hx + 6, 3, "#", p.accent);
  ui::textEllipsis(d, hx, 3, "OGOLNY 1", 12, p.ink);
  int lx = ui::text(d, 10, 12, light ? "WI-FI LAN" : "LORA EU868", p.muted);
  lx = ui::text(d, lx + 5, 12, "\u00b7", p.muted);
  ui::textEllipsis(d, lx + 5, 12, "@JAN", 10, p.accent);
  ui::textRight(d, 216, 3, "ONLINE", p.ok);
  d.fillRect(220, 4, 5, 5, p.ok);
  d.fillRect(0, ui::HAIRLINE_Y, ui::W, 1, p.panel2);
  chatBody(d, p);
  composer(d, p, "@JAN", "zaraz wracam", true);
  return d;
}

static FakeCanvas renderSettings(const ui::Palette &p) {
  FakeCanvas d(ui::W, ui::H);
  d.font = FONT5X7;
  d.fillScreen(p.bg);
  ui::header(d, p, "SETTINGS", nullptr, p.muted);
  // Seven rows at 12 px pitch fill 27..111 and leave the footer clear. Language,
  // keyboard and about keep their keys but live in the hint line: ten rows in
  // 86 px would be unreadable at 8 px of text.
  int y = 27;
  ui::row(d, p, y, '1', "PUBLIC ROOM", "OGOLNY 1", true); y += 12;
  ui::row(d, p, y, '2', "CREATE PRIVATE ROOM", nullptr, false); y += 12;
  ui::row(d, p, y, '3', "JOIN WITH CODE", nullptr, false); y += 12;
  ui::row(d, p, y, '4', "THEME", "MIDNIGHT", false); y += 12;
  ui::row(d, p, y, '5', "NICKNAME", "@JAN", false); y += 12;
  ui::row(d, p, y, '6', "SOUND", "OFF", false); y += 12;
  ui::row(d, p, y, '7', "NETWORK", "LORA EU868", false, false, p.ok);
  ui::footer(d, p, "8 LANG   9 KEYS   0 ABOUT");
  return d;
}

static FakeCanvas renderNetwork(const ui::Palette &p) {
  FakeCanvas d(ui::W, ui::H);
  d.font = FONT5X7;
  d.fillScreen(p.bg);
  ui::header(d, p, "NETWORK", "LORA", p.ok);
  int y = 28;
  ui::row(d, p, y, '1', "ESP-NOW", "NO ROUTER", false); y += 14;
  ui::row(d, p, y, '2', "WI-FI LAN", "SAME NETWORK", false); y += 14;
  ui::row(d, p, y, '4', "LORA CAP-1262", "ACTIVE", true, false, p.ok); y += 16;
  // radio card
  d.fillRoundRect(8, y, ui::W - 16, 42, 5, p.panel);
  ui::text(d, 15, y + 5, "BAND", p.muted);
  ui::text(d, 45, y + 5, "EU868", p.ink);
  ui::text(d, 100, y + 5, "14 DBM", p.muted);
  ui::text(d, 160, y + 5, "TX 128", p.muted);
  ui::textRight(d, 232, y + 5, "RX 96", p.muted);
  ui::text(d, 15, y + 16, "DUTY CYCLE 1%", p.muted);
  ui::textRight(d, 232, y + 16, "18%", p.accent);
  ui::meter(d, 15, y + 27, 218, 18, p.accent, p.panel2);
  ui::footer(d, p, "0 CHANGE BAND   ·   TAB BACK");
  return d;
}

static FakeCanvas renderAbout(const ui::Palette &p) {
  FakeCanvas d(ui::W, ui::H);
  d.font = FONT5X7;
  d.fillScreen(p.bg);
  ui::header(d, p, "ABOUT", "BETA", p.warn);
  int y = 31;
  int x = ui::text(d, 12, y, "POCKETCHAT", p.ink);
  ui::text(d, x + 8, y, "v2.6.0-BETA.2", p.accent);
  y += 12;
  x = ui::text(d, 12, y, "JACOBIKSON", p.muted);
  d.drawRoundRect(x + 8, y - 2, 28, 11, 5, p.warn);
  ui::text(d, x + 12, y, "BETA", p.warn);
  y += 12;
  x = ui::text(d, 12, y, "MIT", p.muted);
  x = ui::text(d, x + 6, y, "\u00b7", p.muted);
  ui::text(d, x + 6, y, "2026", p.muted);
  y += 12;
  ui::text(d, 12, y, "GITHUB/JACOBIKSON/POCKETCHAT", p.accent);
  y += 14;
  d.fillRoundRect(8, y, ui::W - 16, 24, 4, p.panel);
  d.fillRect(8, y, 2, 24, p.warn);
  ui::text(d, 15, y + 3, "LORA HAS NOT RUN ON TWO", p.warn);
  ui::text(d, 15, y + 12, "DEVICES YET", p.warn);
  ui::footer(d, p, "TAB BACK");
  return d;
}

static FakeCanvas renderFiles(const ui::Palette &p) {
  FakeCanvas d(ui::W, ui::H);
  d.font = FONT5X7;
  d.fillScreen(p.bg);
  ui::header(d, p, "FILES   PIN 402 913", "/LOGS", p.muted);
  int y = 28;
  const char *items[] = {"DIR  ..", "DIR  sessions", "TXT  lapwing.log", "TXT  radio.log"};
  for (int i = 0; i < 4; i++) {
    if (i == 2) d.fillRoundRect(4, y - 2, ui::W - 8, 13, 4, p.panel2);
    ui::text(d, 8, y + 1, i == 2 ? ">" : " ", p.accent);
    ui::text(d, 16, y + 1, items[i], i == 2 ? p.ink : p.muted);
    y += 14;
  }
  ui::text(d, 10, 96, "SEND LAPWING.LOG TO:", p.muted);
  ui::text(d, 10, 105, "ANNA   192.168.1.44", p.ink);
  ui::footer(d, p, "ENTER SEND   ·   TAB BACK");
  return d;
}

static FakeCanvas renderDialog(const ui::Palette &p) {
  FakeCanvas d(ui::W, ui::H);
  d.font = FONT5X7;
  d.fillScreen(p.bg);
  ui::header(d, p, "SETTINGS", nullptr, p.muted);
  ui::card(d, p, 12, 30, ui::W - 24, 82);
  ui::text(d, 22, 40, "CREATE PRIVATE ROOM", p.accent);
  ui::text(d, 22, 54, "SHARE THIS CODE SECURELY:", p.muted);
  d.fillRoundRect(22, 66, ui::W - 44, 20, 4, p.bg);
  ui::text(d, 30, 72, "K7QM-2XP9-8RTF-4HWD", p.ink);
  ui::text(d, 22, 92, "ADMIN MAY JOIN (VISIBLE)", p.warn);
  ui::footer(d, p, "ENTER OPEN   ·   TAB CANCEL");
  return d;
}
