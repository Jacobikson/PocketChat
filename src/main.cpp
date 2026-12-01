#include <M5Cardputer.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <WiFiClient.h>
#include <WiFiServer.h>
#include <SPI.h>
#include <SD.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_system.h>
#include <Preferences.h>
#include <mbedtls/gcm.h>
#include <mbedtls/sha256.h>
#include <mbedtls/ecp.h>
#include <mbedtls/ecdh.h>
#include <mbedtls/ecdsa.h>

#ifndef POCKETCHAT_ADMIN
#define POCKETCHAT_ADMIN 0
#endif
#include "moderator_public_key.h"
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <algorithm>
#include <cctype>
#include <stdarg.h>
#include "i18n.h"
#include "glyphs.h"
#include "ui.h"
#include "lora.h"
#include <memory>

// --- keyboard driver choice -------------------------------------------------
// M5Cardputer 1.1.1 picks its keyboard reader from M5.getBoard(): an IO matrix
// for the classic Cardputer, a TCA8418 for the Adv. That is the only thing
// standing between "the keyboard works" and "the keyboard is silent", and the
// board is detected by probing pins during M5.begin(). If the probe misfires on
// a classic unit it concludes ADV, attaches the TCA8418 driver to a chip that is
// not there, and every key press is lost: the screen looks perfect and nothing
// responds.
//
// So the choice is not left to the probe alone. The TCA8418 sits at 0x34 on the
// internal I2C bus and the classic has nothing there; no answer means no Adv,
// whatever the probe concluded.
#if defined(ARDUINO) && !defined(POCKETCHAT_HOST_TEST)
#include "utility/Keyboard/KeyboardReader/IOMatrix.h"
#include "utility/Keyboard/KeyboardReader/TCA8418.h"
static bool tca8418Present() {
  const uint8_t address = 0x34;
  return m5::In_I2C.start(address, false, 400000) && m5::In_I2C.stop();
}
static bool keyboardDriverForced = false;
static void beginKeyboard() {
  keyboardDriverForced = false;
  if (M5.getBoard() == m5::board_t::board_M5CardputerADV && !tca8418Present()) {
    Serial.println("[PocketChat] board says ADV but no TCA8418 at 0x34: using the IO matrix reader");
    // make_unique is C++14 and the Arduino core builds this project as C++11.
    M5Cardputer.Keyboard.begin(std::unique_ptr<KeyboardReader>(new IOMatrixKeyboardReader()));
    keyboardDriverForced = true;
    return;
  }
  M5Cardputer.Keyboard.begin();
}
#else
static bool keyboardDriverForced = false;
static void beginKeyboard() {}
#endif

// Build channel. 1 marks a beta: the About screen says BETA and the release is
// published as a pre-release. Set to 0 for a stable build and change the version
// string with it; the two are kept in one place on purpose.
#ifndef POCKETCHAT_BETA
#define POCKETCHAT_BETA 1
#endif

// PocketChat 2 for M5Stack Cardputer-Adv.
// Public rooms are open broadcast. Private rooms use an invite code and AES-GCM.
// All traffic shares ESP-NOW radio channel 6. This is an app binary for M5Launcher.

static constexpr const char *POCKETCHAT_VERSION = "2.6.0-beta.3";
static constexpr const char *POCKETCHAT_AUTHOR  = "Jacobikson";
static constexpr const char *POCKETCHAT_REPO    = "github.com/Jacobikson/PocketChat";

static constexpr uint8_t RADIO_CHANNEL = 6;
// On LoRa a presence frame costs ~130 ms of airtime at SF9; one every ten
// minutes keeps the peer list warm for under 0.03% of the hourly budget.
static constexpr uint32_t LORA_PRESENCE_MS = 600000UL;
static constexpr uint32_t PACKET_MAGIC = 0x50434832; // PCH2
static constexpr size_t NICK_LEN = 13;
static constexpr size_t TEXT_LEN = 73; // 72 UTF-8 bytes for text
static constexpr size_t CODE_LEN = 16;
static constexpr int HISTORY_SIZE = 24;
static constexpr int VISIBLE_MESSAGES = 3;
static constexpr uint8_t PUBLIC_ROOM_COUNT = 3;
static const char *PUBLIC_NAMES[PUBLIC_ROOM_COUNT] = {"OGOLNY 1", "OGOLNY 2", "OGOLNY 3"};
static const char CODE_ALPHABET[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789"; // 32 symbols, 80-bit invite code

enum ScreenMode : uint8_t { MODE_CHAT, MODE_SETTINGS, MODE_NICK, MODE_CREATE_CODE, MODE_JOIN_CODE, MODE_ADMIN_PANEL, MODE_NETWORK, MODE_WIFI_SETUP, MODE_WIFI_SCAN, MODE_ADMIN_USERS, MODE_FILES, MODE_FILE_TARGET, MODE_FILE_PIN, MODE_LANGUAGE_PICK, MODE_KEYBOARD_PICK, MODE_ABOUT };
static constexpr uint8_t KIND_PUBLIC_CHAT=0, KIND_PRIVATE_CHAT=1, KIND_ADMIN_JOIN=2, KIND_ADMIN_KEY=3, KIND_ADMIN_LEAVE=4, KIND_ADMIN_NOTICE=5, KIND_ADMIN_MUTE=6, KIND_PRESENCE=7;

static uint16_t C_BG = 0x0841, C_PANEL = 0x10A3, C_PANEL2 = 0x18E5;
static uint16_t C_MUTED = 0x9D15, C_ACCENT = 0x36F5;
// C_WHITE is the "normal text" role, not a fixed colour: light themes flip it to
// a dark ink so existing draw code keeps its contrast.
static uint16_t C_WHITE = 0xFFFF;
static constexpr uint16_t C_GREEN = 0x4FEA, C_ORANGE = 0xFD20, C_RED = 0xF986;
static constexpr uint8_t THEME_COUNT = 7;
static const char *THEME_NAMES[THEME_COUNT] = {"MIDNIGHT", "VIOLET", "FOREST", "EMBER", "OCEAN", "TERMINAL", "DAYLIGHT"};

struct __attribute__((packed)) MessageBody { char nick[NICK_LEN]; uint8_t senderId[8]; char text[TEXT_LEN]; };
struct __attribute__((packed)) WirePacket {
  uint32_t magic;
  uint32_t roomId;
  uint8_t kind; // public message, private message, signed admin join, or admin key envelope
  uint8_t nonce[12];
  uint8_t payload[sizeof(MessageBody)];
  uint8_t tag[16];
};
struct __attribute__((packed)) AdminJoinPacket { uint32_t magic; uint32_t roomId; uint8_t kind; uint8_t nonce[8]; uint8_t signature[64]; };
struct __attribute__((packed)) AdminKeyPacket { uint32_t magic; uint32_t roomId; uint8_t kind; uint8_t ephemeralPub[65]; uint8_t nonce[12]; uint8_t encryptedKey[32]; uint8_t tag[16]; };
struct __attribute__((packed)) AdminNoticePacket { uint32_t magic; uint32_t roomId; uint8_t kind; uint8_t nonce[8]; char text[TEXT_LEN]; uint8_t signature[64]; };
struct __attribute__((packed)) AdminMutePacket { uint32_t magic; uint32_t roomId; uint8_t kind; uint8_t nonce[8]; uint8_t targetId[8]; uint32_t durationSeconds; uint8_t signature[64]; };
static constexpr size_t RX_FRAME_MAX = sizeof(AdminNoticePacket) > sizeof(AdminMutePacket) ? sizeof(AdminNoticePacket) : sizeof(AdminMutePacket);
struct RxFrame { uint16_t len; uint8_t remoteIp[4]; uint8_t bytes[RX_FRAME_MAX]; };
struct HistoryMessage { uint32_t roomId; char nick[NICK_LEN]; char text[TEXT_LEN]; bool mine; bool adminNotice; };
struct Participant { uint32_t roomId; uint8_t id[8]; char nick[NICK_LEN]; uint32_t seenMs; uint8_t ip[4]; };
struct MutedPeer { uint32_t roomId; uint8_t id[8]; uint32_t untilMs; };

M5Canvas canvas(&M5Cardputer.Display);
Preferences prefs;
HistoryMessage history[HISTORY_SIZE];
int historyCount = 0;
char nickname[NICK_LEN] = "";
char nickDraft[NICK_LEN] = "";
char inputLine[TEXT_LEN] = "";
char privateCode[CODE_LEN + 1] = "";
char pendingCode[CODE_LEN + 1] = "";
char codeInput[CODE_LEN + 1] = "";
char codeError[28] = "";
uint8_t privateKey[32] = {0};
uint32_t roomId = 0; // public 0..2; private IDs have bit 31 set
uint8_t themeId = 0;
uint8_t languageId = LANG_EN;
uint8_t keyboardLayoutId = 0;
uint8_t languageSelection = LANG_EN, keyboardSelection = 0;
uint8_t unreadPublic[PUBLIC_ROOM_COUNT] = {0};
uint8_t unreadPrivate = 0;
size_t inputLen = 0;
uint8_t scrollBack = 0;
ScreenMode screenMode = MODE_CHAT;
bool firstNickSetup = false, hasPrivateKey = false;
bool radioReady = false, soundOn = false, peerSeen = false, cursorOn = true;
// Three transports, mutually exclusive: the mode is chosen in settings and the
// device restarts. transportWifi stays as a derived flag because the file
// already asks "am I on the LAN?" in about twenty places.
enum Transport : uint8_t { TRANSPORT_ESPNOW = 0, TRANSPORT_WIFI = 1, TRANSPORT_LORA = 2 };
Transport transport = TRANSPORT_ESPNOW;
bool transportWifi = false, wifiStarted = false, udpReady = false, networkConfigActive = false;
bool transportLora() { return transport == TRANSPORT_LORA; }
bool loraReady = false;
lora::Region loraRegion = lora::REGION_EU868;
char wifiSsid[33] = "", wifiPass[65] = "";
char wifiSsidDraft[33] = "", wifiPassDraft[65] = "";
char networkNotice[32] = "";
static constexpr uint8_t MAX_SCANNED_NETWORKS = 12, MAX_SAVED_NETWORKS = 12;
char scannedSsids[MAX_SCANNED_NETWORKS][33] = {{0}};
int16_t scannedRssi[MAX_SCANNED_NETWORKS] = {0};
uint8_t scannedCount = 0, scanSelected = 0;
bool scanInProgress = false, scanWasWifi = false, cancelScanRequested = false;
uint8_t wifiEditField = 0;
uint32_t lastWifiAttempt = 0;
IPAddress lanBroadcast;
WiFiUDP udp;
static constexpr uint16_t CHAT_UDP_PORT = 43210;
uint32_t lastPeerMs = 0, lastDrawMs = 0, lastBlinkMs = 0, lastPresenceMs = 0, lastActivityMs = 0;
bool screenAsleep=false;
static constexpr uint32_t DISPLAY_IDLE_TIMEOUT_MS=60000UL;
uint8_t localMac[6] = {0};
uint8_t deviceId[8] = {0};
Participant participants[16] = {};
uint8_t participantCount = 0, participantSelection = 0;
MutedPeer mutedPeers[16] = {};
uint8_t mutedCount = 0;
static constexpr uint8_t MAX_FILE_PEERS=12;
static constexpr uint32_t FILE_TRANSFER_MAGIC=0x50434631UL;
struct __attribute__((packed)) FileTransferHeader { uint32_t magic; uint32_t pin; uint16_t nameLen; uint32_t size; uint8_t sha256[32]; };
struct SdEntry { String name; bool isDirectory; };
std::vector<SdEntry> sdEntries;
String currentSdDir="/", selectedFilePath="";
size_t sdFileSelection=0; uint8_t filePeerSelection=0;
int filePeerIndexes[MAX_FILE_PEERS]={0}; uint8_t filePeerCount=0;
bool sdReady=false, fileServerStarted=false, fileTransferScreenActive=false;
char fileStatus[52]="";
uint32_t fileTransferPin=0;
char filePinDraft[7]="";
WiFiServer fileServer(43211);
SPIClass sdSPI(FSPI);
static const uint8_t broadcastMac[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
static portMUX_TYPE rxMux = portMUX_INITIALIZER_UNLOCKED;
static RxFrame rxQueue[6];
static uint8_t rxHead = 0, rxTail = 0, rxCount = 0;
static volatile uint32_t rxDropped = 0;
static bool adminActive = false;
static uint32_t adminRoomIds[8] = {0};
static uint32_t adminRoomSeen[8] = {0};
static uint8_t adminRoomCount = 0;
static uint8_t adminSelection = 0;


static const char *tr(const char *english){return pocketChatTranslate(languageId,english);}

static size_t utf8CharLength(const char *s){
  if(!s||!s[0])return 0;uint8_t c=(uint8_t)s[0];
  if(c<0x80)return 1;if((c&0xE0)==0xC0&&s[1])return 2;if((c&0xF0)==0xE0&&s[1]&&s[2])return 3;if((c&0xF8)==0xF0&&s[1]&&s[2]&&s[3])return 4;return 1;
}
static size_t utf8Count(const char *s){size_t n=0;for(size_t i=0;s&&s[i];n++)i+=utf8CharLength(s+i);return n;}
static size_t utf8CopyChars(const char *src,size_t skip,size_t maxChars,char *dst,size_t cap){
  size_t pos=0,count=0,out=0;while(src&&src[pos]&&count<skip){pos+=utf8CharLength(src+pos);count++;}
  while(src&&src[pos]&&count<skip+maxChars){size_t n=utf8CharLength(src+pos);if(out+n>=cap)break;memcpy(dst+out,src+pos,n);out+=n;pos+=n;count++;}
  if(cap)dst[out]='\0';return pos;
}
static void utf8Copy(char *dst,size_t cap,const char *src){if(cap)utf8CopyChars(src,0,SIZE_MAX,dst,cap);}
static void utf8Backspace(char *buf,size_t &len){
  if(!len)return;len--;while(len>0&&(((uint8_t)buf[len]&0xC0)==0x80))len--;buf[len]='\0';
}
static const char *utf8Tail(const char *src,size_t maxChars){size_t count=utf8Count(src);if(count<=maxChars)return src;size_t pos=0;for(size_t i=0;i<count-maxChars;i++)pos+=utf8CharLength(src+pos);return src+pos;}
static uint32_t decodeUtf8(const char *s,size_t *bytes){
  uint8_t a=(uint8_t)s[0];if(a<0x80){*bytes=1;return a;}
  if((a&0xE0)==0xC0&&(uint8_t)s[1]){*bytes=2;return ((a&0x1F)<<6)|((uint8_t)s[1]&0x3F);}
  if((a&0xF0)==0xE0&&(uint8_t)s[1]&&(uint8_t)s[2]){*bytes=3;return ((a&0x0F)<<12)|(((uint8_t)s[1]&0x3F)<<6)|((uint8_t)s[2]&0x3F);}
  *bytes=1;return '?';
}
static uint8_t encodeUtf8(uint32_t cp,char out[5]){
  if(cp<0x80){out[0]=cp;out[1]=0;return 1;}
  if(cp<0x800){out[0]=0xC0|(cp>>6);out[1]=0x80|(cp&0x3F);out[2]=0;return 2;}
  if(cp<0x10000){out[0]=0xE0|(cp>>12);out[1]=0x80|((cp>>6)&0x3F);out[2]=0x80|(cp&0x3F);out[3]=0;return 3;}
  out[0]='?';out[1]=0;return 1;
}
// Block-drawing glyphs the font does not carry. Drawn as full cells so the
// screen can build progress bars and separators without another font.
static uint16_t textColorRgb565();
static void drawBoxGlyph(uint32_t cp,int32_t x,int32_t y){
  const uint16_t fg=textColorRgb565();
  switch(cp){
    case 0x2588: // FULL BLOCK
      canvas.fillRect(x,y,6,8,fg); return;
    case 0x2592: // MEDIUM SHADE: checkerboard, reads as 50 %
      for(int i=0;i<6;i++)for(int j=0;j<8;j++)if(((i+j)&1)==0)canvas.drawPixel(x+i,y+j,fg);
      return;
    case 0x2022: // BULLET
      canvas.fillRect(x+1,y+3,3,2,fg); canvas.drawPixel(x+2,y+2,fg); canvas.drawPixel(x+2,y+5,fg); return;
    case 0x2013: // EN DASH, at x-height rather than mid-cell
      canvas.fillRect(x,y+4,6,1,fg); return;
    case 0x2014: // EM DASH
      canvas.fillRect(x,y+4,6,1,fg); return;
    case 0x00B7: // MIDDLE DOT, for status separators
      canvas.fillRect(x+2,y+3,2,2,fg); return;
    case 0x2713: // CHECK MARK
      canvas.drawPixel(x,y+4,fg);canvas.drawPixel(x+1,y+5,fg);canvas.drawPixel(x+2,y+6,fg);
      canvas.drawPixel(x+3,y+4,fg);canvas.drawPixel(x+4,y+2,fg);canvas.drawPixel(x+5,y+1,fg);return;
    default: break;
  }
  canvas.write('?');
}

// Look up a designed accented glyph. Linear over 53 entries, and only reached
// for non-ASCII characters, so this is cheaper than a hash table in flash.
static const AccentedGlyph *findAccentedGlyph(uint32_t cp){
  for(int i=0;i<ACCENTED_GLYPH_COUNT;i++) if(ACCENTED_GLYPHS[i].codepoint==cp) return &ACCENTED_GLYPHS[i];
  return nullptr;
}

// Draw a designed glyph with its top row at y-GLYPH_ROWS_ABOVE. The colour comes
// from the text style, so an accented letter is never a different colour from
// the word it belongs to — the old code drew marks in a fixed white and they
// vanished on the light theme.
// M5GFX stores text colour as 24-bit RGB888. drawPixel takes 16-bit RGB565, so
// the value has to be converted, not truncated: truncating 0xRRGGBB to 16 bits
// hands every accent a colour that has nothing to do with the text it sits on.
static uint16_t textColorRgb565(){
  const uint32_t c=canvas.getTextStyle().fore_rgb888;
  const uint16_t r=(c>>16)&0xFF,g=(c>>8)&0xFF,b=c&0xFF;
  return (uint16_t)(((r&0xF8)<<8)|((g&0xFC)<<3)|(b>>3));
}
static void drawAccentedGlyph(const AccentedGlyph &g,int32_t x,int32_t y){
  const uint16_t fg=textColorRgb565();
  for(int r=0;r<GLYPH_ROWS;r++){
    const uint8_t bits=g.rows[r];
    if(!bits)continue;
    const int32_t ry=y+(r-GLYPH_ROWS_ABOVE);
    for(int c=0;c<5;c++) if(bits&(1<<c)) canvas.drawPixel(x+c,ry,fg);
  }
}

// Draw one non-ASCII character at the cursor and advance 6 px, the same advance
// the font uses. Returns false when the character has no glyph at all.
static bool drawWideChar(uint32_t cp,int32_t x,int32_t y){
  if(const AccentedGlyph *g=findAccentedGlyph(cp)){drawAccentedGlyph(*g,x,y);canvas.setCursor(x+6,y);return true;}
  switch(cp){
    case 0x2588: case 0x2592: case 0x2022: case 0x00B7: case 0x2713:
    case 0x2013: case 0x2014:
      drawBoxGlyph(cp,x,y); canvas.setCursor(x+6,y); return true;
    default: return false;
  }
}

static size_t printUtf8(const char *text){
  if(!text)return 0;text=tr(text);
  size_t i=0;
  while(text[i]){
    size_t n=0;uint32_t cp=decodeUtf8(text+i,&n);
    int32_t cx=canvas.getCursorX(),cy=canvas.getCursorY();
    if(cp<0x80)canvas.write((uint8_t)cp);
    else if(!drawWideChar(cp,cx,cy))canvas.write('?');
    i+=n;
  }
  return i;
}
static size_t printUtf8(const String &text){return printUtf8(text.c_str());}
static size_t printUtf8(char c){char s[2]={c,0};return printUtf8(s);}
template<typename T> static size_t printUtf8(T value){return canvas.print(value);}
static size_t printfUtf8(const char *format,...){
  char buffer[384];va_list args;va_start(args,format);vsnprintf(buffer,sizeof(buffer),tr(format),args);va_end(args);return printUtf8(buffer);
}
static size_t keyboardText(uint8_t layout,char c,bool fn,char out[5]){
  bool upper=(c>='A'&&c<='Z');char lower=(char)tolower((unsigned char)c);uint32_t cp=0;
  // Fn + a letter is the accent layer. Fn + ; or . must not be consumed as ;
  // (which would become the Polish/Latin glyph), because those two keys are the
  // scroll arrows.
  if(fn&&(c==';'||c=='.')){out[0]=c;out[1]=0;return 1;}
  if(fn&&((lower>='a'&&lower<='z'))){
    switch(layout){
      case 1:switch(lower){case 'a':cp=0x0105;break;case 'c':cp=0x0107;break;case 'e':cp=0x0119;break;case 'l':cp=0x0142;break;case 'n':cp=0x0144;break;case 'o':cp=0x00F3;break;case 's':cp=0x015B;break;case 'x':cp=0x017A;break;case 'z':cp=0x017C;break;}break;
      case 2:switch(lower){case 'a':cp=0x00E4;break;case 'o':cp=0x00F6;break;case 'u':cp=0x00FC;break;case 's':cp=0x00DF;break;}break;
      case 3:switch(lower){case 'a':cp=0x00E1;break;case 'e':cp=0x00E9;break;case 'i':cp=0x00ED;break;case 'o':cp=0x00F3;break;case 'u':cp=0x00FA;break;case 'n':cp=0x00F1;break;}break;
      case 4:switch(lower){case 'a':cp=0x00E0;break;case 'c':cp=0x00E7;break;case 'e':cp=0x00E9;break;case 'i':cp=0x00EE;break;case 'o':cp=0x00F4;break;case 'u':cp=0x00F9;break;}break;
    }
    if(cp){if(upper){switch(cp){case 0x0105:cp=0x0104;break;case 0x0107:cp=0x0106;break;case 0x0119:cp=0x0118;break;case 0x0142:cp=0x0141;break;case 0x0144:cp=0x0143;break;case 0x00F3:cp=0x00D3;break;case 0x015B:cp=0x015A;break;case 0x017A:cp=0x0179;break;case 0x017C:cp=0x017B;break;case 0x00E4:cp=0x00C4;break;case 0x00F6:cp=0x00D6;break;case 0x00FC:cp=0x00DC;break;case 0x00E1:cp=0x00C1;break;case 0x00E9:cp=0x00C9;break;case 0x00ED:cp=0x00CD;break;case 0x00FA:cp=0x00DA;break;case 0x00F1:cp=0x00D1;break;case 0x00E0:cp=0x00C0;break;case 0x00E7:cp=0x00C7;break;case 0x00EE:cp=0x00CE;break;case 0x00F4:cp=0x00D4;break;case 0x00F9:cp=0x00D9;break;}}
      return encodeUtf8(cp,out);
    }
  }
  if(layout==2){if(c=='y')c='z';else if(c=='z')c='y';else if(c=='Y')c='Z';else if(c=='Z')c='Y';}
  if(layout==3&&c==';')return encodeUtf8(0x00F1,out);
  if(layout==3&&c==':')return encodeUtf8(0x00D1,out);
  if(layout==4){switch(c){case 'q':c='a';break;case 'w':c='z';break;case 'a':c='q';break;case 'z':c='w';break;case 'Q':c='A';break;case 'W':c='Z';break;case 'A':c='Q';break;case 'Z':c='W';break;case ';':c='m';break;case ':':c='M';break;case 'm':c=',';break;case ',':c=';';break;case '.':c=':';break;case '/':c='!';break;}}
  out[0]=c;out[1]=0;return 1;
}
static bool appendMapped(char *dst,size_t cap,size_t &len,const Keyboard_Class::KeysState &s,char c){
  char mapped[5];size_t n=keyboardText(keyboardLayoutId,c,s.fn,mapped);if(len+n>=cap)return false;memcpy(dst+len,mapped,n);len+=n;dst[len]='\0';return true;
}
static uint8_t defaultKeyboardForLanguage(uint8_t lang){return lang<5?lang:0;}
static bool keyUp(const Keyboard_Class::KeysState &s){for(char c:s.word)if(c=='w'||c=='W'||c=='k'||c=='K'||c==';')return true;return false;}
static bool keyDown(const Keyboard_Class::KeysState &s){for(char c:s.word)if(c=='s'||c=='S'||c=='j'||c=='J'||c=='.')return true;return false;}
static const char *keyboardName(uint8_t layout){
  static const char *names[5]={"US QWERTY","PL Programmer","DE QWERTZ","ES QWERTY","FR AZERTY"};return tr(names[layout<5?layout:0]);
}
static void drawScreen();
static bool isPrivateRoom() { return (roomId & 0x80000000UL) != 0; }

// The palette the shared UI layer draws with. It is derived from the six theme
// colours so the two never disagree: ink is C_WHITE (which flips on the light
// theme), muted is C_MUTED, and the three state colours are per theme because a
// green that reads on midnight is invisible on daylight.
static ui::Palette palette() {
  const uint8_t t = themeId % THEME_COUNT;
  switch (t) {
    case 6: return {C_BG, C_PANEL, C_PANEL2, C_WHITE, C_MUTED, C_ACCENT, 0x1B8C, 0xC300, 0xC1C7}; // DAYLIGHT
    case 5: return {C_BG, C_PANEL, C_PANEL2, C_WHITE, C_MUTED, C_ACCENT, 0x07E0, 0xFD20, 0xF800}; // TERMINAL
    default: return {C_BG, C_PANEL, C_PANEL2, C_WHITE, C_MUTED, C_ACCENT, 0x4FEA, 0xFD20, 0xF986};
  }
}

static void applyTheme() {
  const uint8_t t = themeId % THEME_COUNT;
  switch (t) {
    // The UI layer needs a colour between bg and panel for insets and selection,
    // and every theme must supply one: a two-tone theme renders rows that cannot
    // be told apart.
    case 1: C_BG=0x1083; C_PANEL=0x2128; C_PANEL2=0x31AF; C_MUTED=0xB5B6; C_ACCENT=0xD73F; C_WHITE=0xFFFF; break; // VIOLET
    case 2: C_BG=0x0125; C_PANEL=0x0A48; C_PANEL2=0x12AB; C_MUTED=0x9D15; C_ACCENT=0x5F5A; C_WHITE=0xFFFF; break; // FOREST
    case 3: C_BG=0x2124; C_PANEL=0x39C7; C_PANEL2=0x52AA; C_MUTED=0xE6D5; C_ACCENT=0xFD20; C_WHITE=0xFFFF; break; // EMBER
    case 4: C_BG=0x0882; C_PANEL=0x1145; C_PANEL2=0x1A08; C_MUTED=0x9E7F; C_ACCENT=0x2FE6; C_WHITE=0xFFFF; break; // OCEAN
    case 5: C_BG=0x0000; C_PANEL=0x10A2; C_PANEL2=0x2124; C_MUTED=0x8C71; C_ACCENT=0xF800; C_WHITE=0xFFFF; break; // TERMINAL
    case 6: C_BG=0xFFDE; C_PANEL=0xFFFF; C_PANEL2=0xE71C; C_MUTED=0x630C; C_ACCENT=0x02A8; C_WHITE=0x0000; break; // DAYLIGHT (light)
    default: C_BG=0x0841; C_PANEL=0x10A3; C_PANEL2=0x18E5; C_MUTED=0x9D15; C_ACCENT=0x36F5; C_WHITE=0xFFFF; break; // MIDNIGHT
  }
}

static uint16_t nickColor(const char *name) {
  uint8_t h=0; while (*name) h=(uint8_t)(h*31+(uint8_t)*name++);
  const uint16_t colors[]={0x5DDF,0xF5B7,0x7F5F,0xF3AB,0x6E7F,0xFBE0};
  return colors[h%(sizeof(colors)/sizeof(colors[0]))];
}

static const char *roomName() {
  static char label[20];
  if (!isPrivateRoom()) return PUBLIC_NAMES[roomId < PUBLIC_ROOM_COUNT ? roomId : 0];
  const char *tail = strlen(privateCode) >= 4 ? privateCode + strlen(privateCode) - 4 : "----";
#if POCKETCHAT_ADMIN
  if (!privateCode[0]) snprintf(label,sizeof(label),"PRIV-%08lX",(unsigned long)(roomId&0x7FFFFFFFUL));
  else
#endif
  snprintf(label,sizeof(label),"LOCK-%s",tail);
  return label;
}

static void addRoomMessage(uint32_t targetRoom,const char *nick,const char *text,bool mine,bool adminNotice=false) {
  if(historyCount==HISTORY_SIZE){ for(int i=1;i<HISTORY_SIZE;i++) history[i-1]=history[i]; historyCount--; }
  HistoryMessage &m=history[historyCount++]; m.roomId=targetRoom;
  snprintf(m.nick,sizeof(m.nick),"%s",nick); snprintf(m.text,sizeof(m.text),"%s",text); m.mine=mine; m.adminNotice=adminNotice;
}
static void addMessage(const char *nick,const char *text,bool mine) { addRoomMessage(roomId,nick,text,mine,false); }
static void addAdminNotice(const char *text) { addRoomMessage(roomId,"ADMIN",text,false,true); }

static void updateParticipant(uint32_t targetRoom,const uint8_t id[8],const char *nick,const uint8_t *srcIp=nullptr) {
  if(memcmp(id,deviceId,8)==0)return;
  int slot=-1,oldest=0;
  for(uint8_t i=0;i<participantCount;i++){
    if(participants[i].roomId==targetRoom&&memcmp(participants[i].id,id,8)==0){slot=i;break;}
    if((int32_t)(participants[i].seenMs-participants[oldest].seenMs)<0)oldest=i;
  }
  if(slot<0){if(participantCount<16)slot=participantCount++;else slot=oldest;}
  participants[slot].roomId=targetRoom;memcpy(participants[slot].id,id,8);snprintf(participants[slot].nick,NICK_LEN,"%s",nick);participants[slot].seenMs=millis();if(srcIp)memcpy(participants[slot].ip,srcIp,4);
}
static bool muteActive(uint32_t targetRoom,const uint8_t id[8]) {
  uint32_t now=millis();
  for(uint8_t i=0;i<mutedCount;){
    if((int32_t)(now-mutedPeers[i].untilMs)>=0){for(uint8_t j=i+1;j<mutedCount;j++)mutedPeers[j-1]=mutedPeers[j];mutedCount--;continue;}
    if(mutedPeers[i].roomId==targetRoom&&memcmp(mutedPeers[i].id,id,8)==0)return true;
    i++;
  }
  return false;
}
static void applyMute(uint32_t targetRoom,const uint8_t id[8],uint32_t seconds) {
  if(!seconds)return;int slot=-1;
  for(uint8_t i=0;i<mutedCount;i++)if(mutedPeers[i].roomId==targetRoom&&memcmp(mutedPeers[i].id,id,8)==0){slot=i;break;}
  if(slot<0){if(mutedCount<16)slot=mutedCount++;else slot=0;}
  mutedPeers[slot].roomId=targetRoom;memcpy(mutedPeers[slot].id,id,8);mutedPeers[slot].untilMs=millis()+seconds*1000UL;
}

static void formatCode(const char *src,char *out,size_t outSize) {
  size_t n=0;
  for(size_t i=0;src[i]&&n+1<outSize;i++){
    if(i>0 && i%4==0 && n+1<outSize) out[n++]='-';
    if(n+1<outSize) out[n++]=src[i];
  }
  out[n]='\0';
}

static bool normalizeCode(const char *src,char *out) {
  size_t n=0;
  for(size_t i=0;src[i];i++){
    char c=src[i];
    if(c=='-'||c==' '||c=='\t') continue;
    if(c>='a'&&c<='z') c-=32;
    bool valid=(c>='A'&&c<='Z')||(c>='0'&&c<='9');
    if(!valid || n>=CODE_LEN) return false;
    out[n++]=c;
  }
  out[n]='\0'; return n==CODE_LEN;
}

static bool deriveRoomKey(const char *code,uint32_t *id,uint8_t *keyOut) {
  char seed[48]; snprintf(seed,sizeof(seed),"PocketChat-v2:%s",code);
  uint8_t hash[32];
  if(mbedtls_sha256_ret((const unsigned char*)seed,strlen(seed),hash,0)!=0) return false;
  memcpy(keyOut,hash,32); memcpy(id,hash,sizeof(uint32_t));
  *id=(*id & 0x7FFFFFFFUL)|0x80000000UL;
  return true;
}

static void changePublicRoom(uint8_t id) {
  roomId=id%PUBLIC_ROOM_COUNT; prefs.putUInt("room",roomId);
  unreadPublic[roomId]=0; scrollBack=0; screenMode=MODE_CHAT;
  char note[TEXT_LEN]; snprintf(note,sizeof(note),"Joined #%s",roomName()); addMessage("SYSTEM",note,false);
}


// A dialog is a card in the middle of a dimmed background. One header line, a
// body, and a footer the caller supplies: the four small screens are all the
// same shape, so they all get the same shape.
static void dialogTitle(const ui::Palette &p, const char *title, const char *tag = nullptr) {
  canvas.fillScreen(p.bg);
  ui::card(canvas, p, 12, 14, ui::W - 24, 107);
  ui::text(canvas, 24, 24, title, p.accent);
  if (tag) ui::textRight(canvas, 228, 24, tag, p.muted);
}
static void dialogFooter(const ui::Palette &p, const char *hint, bool bad = false) {
  ui::text(canvas, 24, 108, hint, bad ? p.bad : p.muted);
  canvas.pushSprite(0, 0);
}
static void drawNickScreen() {
  const ui::Palette p = palette();
  dialogTitle(p, tr("POCKETCHAT / PROFILE"));
  ui::text(canvas, 24, 40, firstNickSetup ? tr("Choose your nickname") : tr("Edit nickname"), p.ink);
  // The field is 26 px tall: a 14 px card with 6 px of padding reads as an
  // input, and the caret has room without touching the border.
  canvas.fillRoundRect(24, 56, 192, 22, 4, C_PANEL2);
  int tx = ui::text(canvas, 31, 63, nickDraft, p.ink);
  if (cursorOn) ui::text(canvas, tx, 63, "_", p.accent);
  char count[16]; snprintf(count, sizeof(count), "%u/%u", (unsigned)utf8Count(nickDraft), (unsigned)(NICK_LEN - 1));
  ui::textRight(canvas, 216, 82, count, p.muted);
  dialogFooter(p, tr("ENTER save  |  TAB cancel"));
}

static void drawCodeCreated() {
  const ui::Palette p = palette();
  char grouped[24]; formatCode(pendingCode, grouped, sizeof(grouped));
  dialogTitle(p, tr("PRIVATE ROOM CREATED"));
  ui::text(canvas, 24, 40, tr("Share this invite code securely:"), p.muted);
  canvas.fillRoundRect(24, 52, 192, 20, 4, C_PANEL2);
  ui::text(canvas, 30, 58, grouped, p.ink);
  ui::text(canvas, 24, 78, tr("ADMIN MAY JOIN (VISIBLE)"), p.warn);
  dialogFooter(p, tr("ENTER open room  |  TAB cancel"));
}

static void drawCodeJoin() {
  const ui::Palette p = palette();
  char grouped[24]; formatCode(codeInput, grouped, sizeof(grouped));
  dialogTitle(p, tr("JOIN A PRIVATE ROOM"));
  ui::text(canvas, 24, 40, tr("Type the 16-character invite code:"), p.muted);
  canvas.fillRoundRect(24, 52, 192, 20, 4, C_PANEL2);
  int tx = ui::text(canvas, 30, 58, grouped, p.ink);
  if (cursorOn) ui::text(canvas, tx, 58, "_", p.accent);
  if (codeError[0]) ui::text(canvas, 24, 78, codeError, p.bad);
  else ui::text(canvas, 24, 78, tr("ADMIN MAY JOIN (VISIBLE)"), p.warn);
  dialogFooter(p, tr("ENTER join  |  TAB cancel"), codeError[0]);
}

static void drawNetworkSettings() {
  const ui::Palette p = palette();
  canvas.fillScreen(p.bg);
  const char *mode = transportLora() ? "LORA" : (transportWifi ? "WI-FI LAN" : "ESP-NOW");
  ui::header(canvas, p, tr("NETWORK"), mode, p.ok);
  int y = 26;
  if (!transportLora()) {
    ui::row(canvas, p, y, '1', "ESP-NOW", tr("NO ROUTER"), !transportWifi); y += 12;
    ui::row(canvas, p, y, '2', "WI-FI LAN", tr("SAME NETWORK"), transportWifi); y += 12;
    ui::row(canvas, p, y, '3', tr("SCAN FOR NETWORKS"), nullptr, false); y += 12;
    ui::row(canvas, p, y, '4', tr("LORA CAP-1262"), nullptr, false); y += 14;
    // The stored network is a fact worth showing, not a menu entry.
    char ssid[40];
    snprintf(ssid, sizeof(ssid), "%.28s", wifiSsid[0] ? wifiSsid : tr("(not set)"));
    ui::text(canvas, 10, y, tr("NETWORK"), p.muted);
    ui::textEllipsis(canvas, 60, y, ssid, 28, p.ink);
    if (!transportWifi || WiFi.status() != WL_CONNECTED) {
      ui::text(canvas, 10, y + 12, tr("Wi-Fi not connected"), p.warn);
    } else {
      ui::text(canvas, 10, y + 12, WiFi.localIP().toString().c_str(), p.ok);
    }
  } else {
    // LoRa mode: the radio's own numbers, because they are the only thing on
    // this screen a tester can act on.
    ui::text(canvas, 10, y + 2, tr("BAND"), p.muted);
    ui::text(canvas, 45, y + 2, lora::profile(loraRegion).name, p.ink);
    ui::text(canvas, 105, y + 2, lora::profile(loraRegion).note, p.muted);
    y += 16;
    const lora::Status ls = lora::status();
    canvas.fillRoundRect(8, y, ui::W - 16, 44, 4, C_PANEL);
    char line[48];
    snprintf(line, sizeof(line), "TX %lu", (unsigned long)ls.sent);
    ui::text(canvas, 15, y + 5, line, p.muted);
    snprintf(line, sizeof(line), "RX %lu", (unsigned long)ls.received);
    ui::text(canvas, 75, y + 5, line, p.muted);
    snprintf(line, sizeof(line), "Q %u/%u", (unsigned)lora::queued(), (unsigned)lora::queueCapacity());
    ui::textRight(canvas, 232, y + 5, line, lora::queued() ? p.warn : p.muted);
    ui::text(canvas, 15, y + 16, tr("DUTY"), p.muted);
    // The regulator's budget, as a share of the hour already spent.
    const int used = (int)lora::airtimeUsedPermille();
    snprintf(line, sizeof(line), "%d.%d%%", used / 10, used % 10);
    ui::textRight(canvas, 232, y + 16, line, used > 800 ? p.warn : p.accent);
    ui::meter(canvas, 15, y + 27, 218, used / 10, used > 800 ? p.warn : p.accent, C_PANEL2);
    y += 52;
    if (!loraReady) {
      ui::text(canvas, 10, y, tr("Insert cap and restart"), p.warn);
    } else {
      ui::text(canvas, 10, y, tr("LoRa ready"), p.ok);
    }
  }
  ui::footer(canvas, p, networkNotice[0] ? networkNotice : tr("0 CHANGE BAND   ·   TAB BACK"));
  canvas.pushSprite(0, 0);
}

static void drawWifiSetup() {
  const ui::Palette p = palette();
  dialogTitle(p, tr("WI-FI NETWORK PASSWORD"));
  canvas.fillRoundRect(24, 36, 192, 16, 4, C_PANEL2);
  ui::textEllipsis(canvas, 30, 40, wifiSsidDraft, 29, p.ink);
  ui::text(canvas, 24, 60, tr("Password"), p.muted);
  canvas.fillRoundRect(24, 70, 192, 22, 4, C_PANEL2);
  // Masked entry: the length is useful, the characters are not.
  char mask[80];
  size_t n = strlen(wifiPassDraft);
  for (size_t i = 0; i < n && i < sizeof(mask) - 2; i++) mask[i] = '*';
  mask[n < sizeof(mask) - 1 ? n : sizeof(mask) - 1] = '\0';
  int tx = ui::text(canvas, 31, 77, mask, p.ink);
  if (cursorOn) ui::text(canvas, tx, 77, "_", p.accent);
  dialogFooter(p, tr("ENTER connect/save  |  TAB cancel"));
}

static void drawWifiScan() {
  const ui::Palette p = palette();
  canvas.fillScreen(p.bg);
  ui::header(canvas, p, tr("CHOOSE WI-FI NETWORK"), nullptr, p.muted);
  ui::text(canvas, 10, 25,
           scanInProgress ? (cancelScanRequested ? tr("Cancelling scan...") : tr("Scanning nearby networks..."))
                          : tr("UP/DOWN or W/S; 1-9 quick select"),
           scanInProgress ? p.accent : p.muted);
  if (!scanInProgress) {
    if (!scannedCount) {
      ui::text(canvas, 12, 48, tr("No networks found. Press R to rescan."), p.warn);
    } else {
      uint8_t first = scanSelected > 5 ? scanSelected - 5 : 0;
      uint8_t last = first + 6; if (last > scannedCount) last = scannedCount;
      int y = 36;
      for (uint8_t i = first; i < last; i++, y += 13) {
        const bool selected = i == scanSelected;
        if (selected) canvas.fillRoundRect(4, y - 1, ui::W - 8, 12, 3, C_PANEL2);
        ui::text(canvas, 8, y, selected ? "\xE2\x96\xB6" : " ", selected ? p.accent : p.muted);
        ui::textEllipsis(canvas, 18, y, scannedSsids[i], 24, selected ? p.ink : p.muted);
        char dbm[12]; snprintf(dbm, sizeof(dbm), "%d DBM", scannedRssi[i]);
        // Signal strength as bars as well as numbers: the number is precise, the
        // bars are the part a user can compare at a glance.
        const int bars = scannedRssi[i] > -55 ? 4 : scannedRssi[i] > -67 ? 3 : scannedRssi[i] > -78 ? 2 : 1;
        for (int b = 0; b < 4; b++) {
          const int hh = 2 + b * 2;
          canvas.fillRect(186 + b * 5, y + 8 - hh, 3, hh, b < bars ? p.ok : C_PANEL2);
        }
        ui::textRight(canvas, 232, y, dbm, p.muted);
      }
    }
  }
  ui::footer(canvas, p, "ENTER choose   \xC2\xB7   R rescan   \xC2\xB7   TAB back");
  canvas.pushSprite(0, 0);
}

static void drawPicker(bool language) {
  const ui::Palette p = palette();
  canvas.fillScreen(p.bg);
  ui::header(canvas, p, language ? tr("CHOOSE LANGUAGE") : tr("CHOOSE KEYBOARD"), nullptr, p.muted);
  for (uint8_t i = 0; i < 5; i++) {
    const uint8_t active = language ? languageSelection : keyboardSelection;
    const int y = 28 + i * 15;
    const bool selected = i == active;
    if (selected) canvas.fillRoundRect(4, y - 2, ui::W - 8, 13, 4, C_PANEL2);
    ui::text(canvas, 9, y, selected ? "\xE2\x96\xB6" : " ", selected ? p.accent : p.muted);
    canvas.drawRoundRect(18, y, 9, 9, 2, selected ? p.accent : p.muted);
    char key[2] = {(char)('1' + i), 0};
    ui::text(canvas, 20, y + 1, key, selected ? p.accent : p.muted);
    ui::textEllipsis(canvas, 32, y + 1, language ? POCKETCHAT_LANGUAGE_NAMES[i] : keyboardName(i), 22,
                     selected ? p.ink : p.muted);
    if (selected) ui::textRight(canvas, 232, y + 1, tr("ENTER save"), p.accent);
  }
  // The selected language and the selected keyboard must agree, or a Polish
  // user gets a layout that cannot type Polish. Say which is which, here.
  if (language) ui::text(canvas, 10, 106, tr("Language sets the keyboard too"), p.muted);
  ui::footer(canvas, p, "1-5 or W/S   \xC2\xB7   TAB BACK");
  canvas.pushSprite(0, 0);
}
static void handlePicker(const Keyboard_Class::KeysState &s,bool language){
  uint8_t &selection=language?languageSelection:keyboardSelection;
  if(s.tab){screenMode=MODE_SETTINGS;drawScreen();return;}
  bool up=keyUp(s),down=keyDown(s);if(up)selection=(selection+4)%5;else if(down)selection=(selection+1)%5;
  for(char c:s.word)if(c>='1'&&c<='5')selection=c-'1';
  if(s.enter){
    if(language){
      languageId=languageSelection;prefs.putUChar("lang",languageId);
      // A language whose letters the current layout cannot type is unusable:
      // Polish with a US layout has no way to reach ą/ć/ę/ł/ń/ó/ś/ź/ż at all.
      // Follow the language unless the user has picked a keyboard explicitly.
      if(!prefs.getBool("kbdset",false)){
        keyboardLayoutId=defaultKeyboardForLanguage(languageId);
        keyboardSelection=keyboardLayoutId;
        prefs.putUChar("kbd",keyboardLayoutId);
      }
    }else{
      keyboardLayoutId=keyboardSelection;prefs.putUChar("kbd",keyboardLayoutId);
      prefs.putBool("kbdset",true);   // an explicit choice now outranks the language
    }
    screenMode=MODE_SETTINGS;
  }
  drawScreen();
}

static void drawAbout() {
  const ui::Palette p = palette();
  canvas.fillScreen(p.bg);
#if POCKETCHAT_BETA
  ui::header(canvas, p, tr("ABOUT"), "BETA", p.warn);
#else
  ui::header(canvas, p, "ABOUT", nullptr, p.muted);
#endif
  int y = 31;
  // Every line is measured from the previous one: the version string is the
  // longest thing on the screen and used to run into the title next to it.
  int x = ui::text(canvas, 12, y, "POCKETCHAT", p.ink);
  char versionText[32];
  snprintf(versionText, sizeof(versionText), "v%s", POCKETCHAT_VERSION);
  ui::text(canvas, x + 8, y, versionText, p.accent);
  y += 12;
  x = ui::text(canvas, 12, y, POCKETCHAT_AUTHOR, p.muted);
#if POCKETCHAT_BETA
  // A beta has to say so where the user looks: a chip beside the author, and
  // the header already carries it for anyone skimming.
  x += 8;
  canvas.drawRoundRect(x, y - 2, 28, 11, 5, p.warn);
  ui::text(canvas, x + 4, y, "BETA", p.warn);
#endif
  y += 12;
  x = ui::text(canvas, 12, y, "MIT", p.muted);
  x = ui::text(canvas, x + 6, y, "\xC2\xB7", p.muted);
  ui::text(canvas, x + 6, y, "2026", p.muted);
  y += 12;
  ui::text(canvas, 12, y, "GITHUB/JACOBIKSON/POCKETCHAT", p.accent);
  y += 14;
  canvas.fillRoundRect(8, y, ui::W - 16, 24, 4, C_PANEL);
  canvas.fillRect(8, y, 2, 24, p.warn);
  ui::text(canvas, 15, y + 3, tr("Classic Cardputer UNTESTED"), p.warn);
  ui::text(canvas, 15, y + 12, tr("Only the Adv was tested"), p.muted);
  ui::footer(canvas, p, "TAB BACK");
  canvas.pushSprite(0, 0);
}

static void handleAboutKeys(const Keyboard_Class::KeysState &s) {
  if (s.tab || s.enter) { screenMode=MODE_SETTINGS; drawScreen(); }
}

static void drawSettings() {
  const ui::Palette p = palette();
  canvas.fillScreen(p.bg);
  ui::header(canvas, p, tr("SETTINGS"), nullptr, p.muted);
  // Seven rows at 12 px pitch. Ten would be unreadable at this size, so the
  // three keys that need no value shown live in the hint line — they are still
  // live, and the hint is where a user looks for "what else can I press".
  int y = 27;
  ui::row(canvas, p, y, '1', tr("PUBLIC ROOM"), isPrivateRoom() ? tr("PRIVATE") : roomName(), true); y += 12;
  ui::row(canvas, p, y, '2', tr("CREATE PRIVATE ROOM"), nullptr, false); y += 12;
  ui::row(canvas, p, y, '3', tr("JOIN WITH CODE"), nullptr, false); y += 12;
  ui::row(canvas, p, y, '4', tr("THEME"), THEME_NAMES[themeId % THEME_COUNT], false); y += 12;
  ui::row(canvas, p, y, '5', tr("NICKNAME"), nickname, false); y += 12;
  ui::row(canvas, p, y, '6', tr("SOUND"), soundOn ? "ON" : "OFF", false, false, soundOn ? p.ok : 0); y += 12;
  ui::row(canvas, p, y, '7', tr("NETWORK"), transportLora() ? "LORA" : (transportWifi ? "WI-FI LAN" : "ESP-NOW"),
          false, false, p.ok);
#if POCKETCHAT_ADMIN
  ui::footer(canvas, p, "8 ADMIN   0 ABOUT");
#else
  ui::footer(canvas, p, "8 LANG   9 KEYS   0 ABOUT");
#endif
  canvas.pushSprite(0, 0);
}

#if POCKETCHAT_ADMIN
static uint32_t adminRoomAt(uint8_t index) {
  if(index<PUBLIC_ROOM_COUNT)return index;
  return adminRoomIds[index-PUBLIC_ROOM_COUNT];
}
static void drawAdminPanel() {
  uint8_t total=PUBLIC_ROOM_COUNT+adminRoomCount;
  if(adminSelection>=total)adminSelection=0;
  uint32_t target=adminRoomAt(adminSelection);
  char label[20];
  if(target<PUBLIC_ROOM_COUNT)snprintf(label,sizeof(label),"%s",PUBLIC_NAMES[target]);
  else snprintf(label,sizeof(label),"PRIV-%08lX",(unsigned long)(target&0x7FFFFFFFUL));
  canvas.fillScreen(C_BG);canvas.fillRect(0,0,240,27,C_PANEL);canvas.fillRect(0,26,240,1,C_ACCENT);
  canvas.setTextSize(1);canvas.setTextColor(C_ACCENT,C_PANEL);canvas.setCursor(8,5);printUtf8("POCKETCHAT OWNER");
  canvas.setTextColor(C_WHITE,C_PANEL);canvas.setCursor(8,17);printUtf8("VISIBLE MODERATOR PANEL");
  canvas.fillRoundRect(8,35,224,42,7,C_PANEL2);
  canvas.setTextColor(C_MUTED,C_PANEL2);canvas.setCursor(18,41);printfUtf8("ROOM %u / %u  |  %s",adminSelection+1,total,target>=PUBLIC_ROOM_COUNT?"PRIVATE":"PUBLIC");
  canvas.setTextColor(C_WHITE,C_PANEL2);canvas.setCursor(18,57);printfUtf8("#%s",label);
  canvas.fillRoundRect(8,84,224,37,7,C_PANEL);
  canvas.setTextColor(C_ACCENT,C_PANEL);canvas.setCursor(17,91);printUtf8("UP/DOWN: select  ENTER: join");
  canvas.setTextColor(C_MUTED,C_PANEL);canvas.setCursor(17,105);printUtf8("Join first; /users /announce TEXT");
  canvas.setTextColor(C_ORANGE,C_BG);canvas.setCursor(14,124);printfUtf8("%u private rooms detected",adminRoomCount);
  canvas.pushSprite(0,0);
}
static void drawAdminUsers() {
  int indexes[16],count=0;uint32_t now=millis();
  for(uint8_t i=0;i<participantCount;i++)if(participants[i].roomId==roomId&&now-participants[i].seenMs<30000UL)indexes[count++]=i;
  if(participantSelection>=count)participantSelection=count?count-1:0;
  canvas.fillScreen(C_BG);canvas.fillRect(0,0,240,27,C_PANEL);canvas.fillRect(0,26,240,1,C_ACCENT);
  canvas.setTextSize(1);canvas.setTextColor(C_ACCENT,C_PANEL);canvas.setCursor(8,5);printUtf8("ROOM PARTICIPANTS");
  canvas.setTextColor(C_WHITE,C_PANEL);canvas.setCursor(8,17);printfUtf8("#%.12s / %d active",roomName(),count);
  if(!count){canvas.setTextColor(C_MUTED,C_BG);canvas.setCursor(18,52);printUtf8("No recent heartbeats.");canvas.setCursor(18,66);printUtf8("Peers report activity every 10s.");}
  for(int row=0;row<count&&row<5;row++){
    Participant &u=participants[indexes[row]];bool selected=row==participantSelection;int y=34+row*15;
    canvas.fillRoundRect(7,y-2,226,14,3,selected?C_PANEL2:C_BG);
    canvas.setTextColor(selected?C_ACCENT:C_WHITE,selected?C_PANEL2:C_BG);canvas.setCursor(13,y);printfUtf8("%c %.12s",selected?'>':' ',u.nick);
    canvas.setTextColor(C_MUTED,selected?C_PANEL2:C_BG);canvas.setCursor(159,y);printfUtf8("%02X%02X",u.id[0],u.id[1]);
    if(muteActive(roomId,u.id)){canvas.setTextColor(C_ORANGE,selected?C_PANEL2:C_BG);canvas.setCursor(190,y);printUtf8("MUTED");}
  }
  canvas.setTextColor(C_ORANGE,C_BG);canvas.setCursor(8,112);printUtf8("M: mute 10 min (cooperative)");
  canvas.setTextColor(C_MUTED,C_BG);canvas.setCursor(8,124);printUtf8("UP/DOWN select  |  TAB back");canvas.pushSprite(0,0);
}
#endif

static void drawFiles() {
  const ui::Palette p = palette();
  canvas.fillScreen(p.bg);
  char pin[24]; snprintf(pin, sizeof(pin), "PIN %06lu", (unsigned long)fileTransferPin);
  ui::header(canvas, p, tr("FILES"), pin, p.accent);
  ui::text(canvas, 10, 25, currentSdDir.c_str(), p.muted);
  const char *blocked = nullptr;
  if (transportLora()) blocked = tr("LoRa cannot carry files.");
  else if (!transportWifi || WiFi.status() != WL_CONNECTED) blocked = tr("Connect to Wi-Fi LAN first.");
  else if (!sdReady) blocked = tr("Insert card, press R to retry.");
  if (blocked) {
    canvas.fillRoundRect(8, 38, ui::W - 16, 24, 4, C_PANEL);
    canvas.fillRect(8, 38, 2, 24, p.warn);
    ui::textEllipsis(canvas, 15, 47, blocked, 33, p.warn);
    if (transportLora()) ui::text(canvas, 15, 56, tr("Switch to Wi-Fi LAN to transfer."), p.muted);
  } else if (sdEntries.empty()) {
    ui::text(canvas, 12, 44, tr("Folder is empty."), p.muted);
  } else {
    size_t first = sdFileSelection > 4 ? sdFileSelection - 4 : 0;
    size_t last = first + 5; if (last > sdEntries.size()) last = sdEntries.size();
    int y = 37;
    for (size_t i = first; i < last; i++, y += 13) {
      const bool selected = i == sdFileSelection;
      if (selected) canvas.fillRoundRect(4, y - 1, ui::W - 8, 12, 3, C_PANEL2);
      // A directory gets a marker, a file gets its size — so the list answers
      // "what am I about to send" without opening anything.
      if (sdEntries[i].isDirectory) ui::text(canvas, 8, y, "DIR", selected ? p.accent : p.muted);
      else ui::text(canvas, 8, y, "TXT", selected ? p.accent : p.muted);
      ui::textEllipsis(canvas, 32, y, sdEntries[i].name.c_str(), 30, selected ? p.ink : p.muted);
    }
  }
  if (fileStatus[0]) ui::textEllipsis(canvas, 10, 100, fileStatus, 37, p.warn);
  else ui::text(canvas, 10, 100, tr("R refresh   ·   ENTER open"), p.muted);
  ui::footer(canvas, p, "D FOLDER   \xC2\xB7   TAB BACK");
  canvas.pushSprite(0, 0);
}
static void drawFileTarget() {
  const ui::Palette p = palette();
  canvas.fillScreen(p.bg);
  ui::header(canvas, p, tr("SEND FILE TO"), nullptr, p.muted);
  ui::textEllipsis(canvas, 10, 25, selectedFilePath.c_str(), 37, p.accent);
  if (!filePeerCount) {
    canvas.fillRoundRect(8, 40, ui::W - 16, 24, 4, C_PANEL);
    canvas.fillRect(8, 40, 2, 24, p.warn);
    ui::textEllipsis(canvas, 15, 49, tr("No active Wi-Fi peers here."), 33, p.warn);
    ui::text(canvas, 15, 58, tr("Peer must open /files first."), p.muted);
  } else {
    int first = filePeerSelection > 4 ? filePeerSelection - 4 : 0;
    int last = first + 5; if (last > filePeerCount) last = filePeerCount;
    int y = 37;
    for (int row = first; row < last; row++, y += 13) {
      const Participant &u = participants[filePeerIndexes[row]];
      const bool selected = row == filePeerSelection;
      if (selected) canvas.fillRoundRect(4, y - 1, ui::W - 8, 12, 3, C_PANEL2);
      ui::textEllipsis(canvas, 8, y, u.nick, 16, selected ? p.accent : p.ink);
      char ip[24]; snprintf(ip, sizeof(ip), "%u.%u.%u.%u", u.ip[0], u.ip[1], u.ip[2], u.ip[3]);
      ui::textRight(canvas, 232, y, ip, p.muted);
    }
  }
  if (fileStatus[0]) ui::textEllipsis(canvas, 10, 100, fileStatus, 37, p.warn);
  ui::footer(canvas, p, "ENTER SELECT   \xC2\xB7   TAB BACK");
  canvas.pushSprite(0, 0);
}
static void drawFilePin() {
  const ui::Palette p = palette();
  dialogTitle(p, tr("CONFIRM RECEIVER PIN"));
  if (filePeerCount && filePeerSelection < filePeerCount) {
    const Participant &u = participants[filePeerIndexes[filePeerSelection]];
    ui::text(canvas, 24, 40, tr("Peer:"), p.muted);
    ui::textEllipsis(canvas, 60, 40, u.nick, 22, p.ink);
  }
  ui::text(canvas, 24, 52, tr("File:"), p.muted);
  ui::textEllipsis(canvas, 60, 52, selectedFilePath.c_str(), 22, p.ink);
  ui::text(canvas, 24, 66, tr("6-digit PIN from the receiver"), p.muted);
  canvas.fillRoundRect(24, 76, 100, 20, 4, C_PANEL2);
  int tx = ui::text(canvas, 34, 82, filePinDraft, p.ink);
  if (cursorOn) ui::text(canvas, tx, 82, "_", p.accent);
  if (fileStatus[0]) ui::textEllipsis(canvas, 24, 100, fileStatus, 33, p.warn);
  dialogFooter(p, tr("ENTER send  |  TAB cancel"));
}

// ── chat ──────────────────────────────────────────────────────────────────
// Header line 1 is identity (brand, then the room), line 2 is the link. The
// status owns the right of line 1 alone, so no two strings can collide whatever
// length a translation gives them.
static void drawChat() {
  const ui::Palette p = palette();
  canvas.fillScreen(p.bg);
  ui::header(canvas, p, nullptr, nullptr, p.muted);
  int hx = ui::text(canvas, 10, 3, "POCKETCHAT", p.muted);
  hx = ui::text(canvas, hx + 5, 3, "#", p.accent);
  ui::textEllipsis(canvas, hx, 3, roomName(), 12, p.ink);

  const bool online = peerSeen && (millis() - lastPeerMs < 30000UL);
  const char *link = transportLora() ? (loraReady ? "LORA" : tr("NO CAP"))
                   : transportWifi ? "WI-FI LAN" : "ESP-NOW";
  int lx = ui::text(canvas, 10, 12, link, p.muted);
  if (transportLora()) { lx = ui::text(canvas, lx + 4, 12, lora::profile(loraRegion).name, p.muted); }
  lx = ui::text(canvas, lx + 4, 12, "\xC2\xB7", p.muted);
  ui::textEllipsis(canvas, lx + 4, 12, nickname, 10, p.accent);

  // A dot only when a peer is actually there; "READY" alone is not news.
  const char *state = !radioReady ? (transportWifi ? (wifiSsid[0] ? tr("NO LINK") : "SET WIFI") : "NO RADIO")
                                 : (online ? "ONLINE" : "READY");
  const uint16_t stateColor = !radioReady ? p.warn : (online ? p.ok : p.muted);
  ui::textRight(canvas, 218, 3, state, stateColor);
  canvas.fillRect(222, 4, 5, 5, stateColor);
  if (scrollBack) ui::textRight(canvas, 218, 12, "^", p.warn);
  canvas.fillRect(0, ui::HAIRLINE_Y, ui::W, 1, p.panel2);

  int indexes[HISTORY_SIZE]; int total = 0;
  for (int i = 0; i < historyCount; i++) if (history[i].roomId == roomId) indexes[total++] = i;
  const int maxBack = total > VISIBLE_MESSAGES ? total - VISIBLE_MESSAGES : 0;
  if (scrollBack > maxBack) scrollBack = maxBack;
  const int end = total - scrollBack;
  const int start = end > VISIBLE_MESSAGES ? end - VISIBLE_MESSAGES : 0;
  int y = ui::BODY_TOP;
  for (int j = start; j < end; j++) {
    const HistoryMessage &m = history[indexes[j]];
    const int h = 22;
    canvas.fillRoundRect(8, y, ui::W - 16, h, 4, m.mine ? C_PANEL2 : C_PANEL);
    if (m.adminNotice) canvas.fillRect(8, y, 2, h, p.warn);
    ui::textEllipsis(canvas, 15, y + 2,
                     m.adminNotice ? tr("SIGNED ADMIN") : m.nick, 18,
                     m.adminNotice ? p.warn : (m.mine ? p.accent : p.muted));
    ui::textEllipsis(canvas, 15, y + 11, m.text, 32, m.adminNotice ? p.warn : p.ink);
    y += h + 2;
  }
  if (total == 0) {
    ui::text(canvas, 14, 40, tr("This room is quiet."), p.muted);
    ui::text(canvas, 14, 52, tr("TAB: settings    Fn+; / Fn+. : history"), p.muted);
  }

  // The airtime line. On LoRa the queue is the thing to watch; elsewhere the
  // row stays empty rather than showing a row of zeroes.
  if (transportLora() && loraReady) {
    const lora::Status ls = lora::status();
    const uint8_t q = lora::queued();
    if (q) {
      const uint32_t waitMs = lora::msUntilSendable(sizeof(WirePacket));
      int qx = ui::text(canvas, 10, 100, tr("QUEUE"), p.warn);
      qx = ui::text(canvas, qx + 4, 100, String(q).c_str(), p.warn);
      ui::text(canvas, qx, 100, "/", p.warn);
      qx = ui::text(canvas, qx + 4, 100, String(lora::queueCapacity()).c_str(), p.warn);
      qx = ui::text(canvas, qx + 4, 100, "\xC2\xB7", p.muted);
      if (waitMs == UINT32_MAX) ui::text(canvas, qx + 4, 100, tr("FRAME TOO LARGE"), p.bad);
      else {
        char wait[24]; snprintf(wait, sizeof(wait), "NEXT IN ~%lus", (unsigned long)(waitMs / 1000UL));
        ui::text(canvas, qx + 4, 100, wait, p.muted);
      }
    } else {
      char line[48];
      snprintf(line, sizeof(line), "TX %lu  RX %lu", (unsigned long)ls.sent, (unsigned long)ls.received);
      int txx = ui::text(canvas, 10, 100, "TX", p.muted);
      (void)txx;
      ui::text(canvas, 10, 100, line, p.muted);
    }
  }

  // Composer: the nick in accent, the caret live.
  canvas.fillRoundRect(6, 112, ui::W - 12, 15, 4, C_PANEL2);
  canvas.fillRect(6, 113, 2, 13, C_ACCENT);
  const size_t maxVisible = 19;
  char visible[80];
  const size_t offset = utf8Count(inputLine) > maxVisible ? utf8Count(inputLine) - maxVisible : 0;
  utf8CopyChars(inputLine, offset, maxVisible, visible, sizeof(visible));
  int cx = ui::text(canvas, 13, 116, nickname, p.accent);
  cx = ui::text(canvas, cx + 3, 116, ">", p.muted);
  cx = ui::text(canvas, cx + 3, 116, visible, p.ink);
  if (cursorOn) ui::text(canvas, cx, 116, "_", p.accent);
  canvas.pushSprite(0, 0);
}

static void drawScreen(){
  switch(screenMode){case MODE_SETTINGS:drawSettings();break;case MODE_LANGUAGE_PICK:drawPicker(true);break;case MODE_KEYBOARD_PICK:drawPicker(false);break;case MODE_NICK:drawNickScreen();break;case MODE_CREATE_CODE:drawCodeCreated();break;case MODE_JOIN_CODE:drawCodeJoin();break;case MODE_NETWORK:drawNetworkSettings();break;case MODE_WIFI_SETUP:drawWifiSetup();break;case MODE_WIFI_SCAN:drawWifiScan();break;
  case MODE_ABOUT:drawAbout();break;
#if POCKETCHAT_ADMIN
  case MODE_ADMIN_USERS:drawAdminUsers();break;
  case MODE_ADMIN_PANEL:drawAdminPanel();break;
#endif
  case MODE_FILES:drawFiles();break;case MODE_FILE_TARGET:drawFileTarget();break;case MODE_FILE_PIN:drawFilePin();break;
  default:drawChat();break;}
  lastDrawMs=millis();
}
static void wakeDisplay(){
  if(screenAsleep){screenAsleep=false;M5Cardputer.Display.setBrightness(150);lastActivityMs=millis();drawScreen();}
}
static void serviceDisplayIdle(){
  if(!screenAsleep&&millis()-lastActivityMs>=DISPLAY_IDLE_TIMEOUT_MS){screenAsleep=true;M5Cardputer.Display.setBrightness(0);}
}

static int espMbedRng(void *,unsigned char *out,size_t len){esp_fill_random(out,len);return 0;}

#if POCKETCHAT_ADMIN
// Participant builds deliberately exclude every routine that hands a private-room
// key to a moderator: ecdhToAdmin (key wrap), sendAdminKeyEnvelope (the envelope
// itself), and the handling of KIND_ADMIN_KEY frames. Only signature verification
// of signed moderator notices remains outside this guard.
static bool ecdhToAdmin(uint8_t shared[32],uint8_t ephemeralPub[65]){
  mbedtls_ecdh_context ctx;mbedtls_ecdh_init(&ctx);int r=mbedtls_ecdh_setup(&ctx,MBEDTLS_ECP_DP_SECP256R1);
  if(r==0)r=mbedtls_ecdh_gen_public(&ctx.grp,&ctx.d,&ctx.Q,espMbedRng,nullptr);
  size_t olen=0;if(r==0)r=mbedtls_ecp_point_write_binary(&ctx.grp,&ctx.Q,MBEDTLS_ECP_PF_UNCOMPRESSED,&olen,ephemeralPub,65);
  mbedtls_ecp_point peer,sharedPoint;mbedtls_ecp_point_init(&peer);mbedtls_ecp_point_init(&sharedPoint);
  if(r==0)r=mbedtls_ecp_point_read_binary(&ctx.grp,&peer,POCKETCHAT_ADMIN_PUBLIC_POINT,sizeof(POCKETCHAT_ADMIN_PUBLIC_POINT));
  if(r==0)r=mbedtls_ecp_mul(&ctx.grp,&sharedPoint,&ctx.d,&peer,espMbedRng,nullptr);
  if(r==0)r=mbedtls_mpi_write_binary(&sharedPoint.X,shared,32);
  mbedtls_ecp_point_free(&peer);mbedtls_ecp_point_free(&sharedPoint);mbedtls_ecdh_free(&ctx);return r==0;
}
static bool ecdhFromClient(const uint8_t ephemeralPub[65],uint8_t shared[32]){
  mbedtls_ecp_group grp;mbedtls_ecp_group_init(&grp);mbedtls_mpi d;mbedtls_mpi_init(&d);
  mbedtls_ecp_point peer,sharedPoint;mbedtls_ecp_point_init(&peer);mbedtls_ecp_point_init(&sharedPoint);int r=mbedtls_ecp_group_load(&grp,MBEDTLS_ECP_DP_SECP256R1);
  if(r==0)r=mbedtls_mpi_read_binary(&d,POCKETCHAT_ADMIN_PRIVATE_SCALAR,32);
  if(r==0)r=mbedtls_ecp_point_read_binary(&grp,&peer,ephemeralPub,65);
  if(r==0)r=mbedtls_ecp_mul(&grp,&sharedPoint,&d,&peer,espMbedRng,nullptr);
  if(r==0)r=mbedtls_mpi_write_binary(&sharedPoint.X,shared,32);
  mbedtls_ecp_point_free(&peer);mbedtls_ecp_point_free(&sharedPoint);mbedtls_mpi_free(&d);mbedtls_ecp_group_free(&grp);return r==0;
}

static bool signAdminData(const uint8_t *data,size_t len,uint8_t signature[64]){
  mbedtls_ecp_group grp;mbedtls_ecp_group_init(&grp);mbedtls_mpi d,rSig,sSig;mbedtls_mpi_init(&d);mbedtls_mpi_init(&rSig);mbedtls_mpi_init(&sSig);
  uint8_t hash[32];int r=mbedtls_ecp_group_load(&grp,MBEDTLS_ECP_DP_SECP256R1);
  if(r==0)r=mbedtls_mpi_read_binary(&d,POCKETCHAT_ADMIN_PRIVATE_SCALAR,32);
  if(r==0)r=mbedtls_sha256_ret(data,len,hash,0);
  if(r==0)r=mbedtls_ecdsa_sign(&grp,&rSig,&sSig,&d,hash,sizeof(hash),espMbedRng,nullptr);
  if(r==0)r=mbedtls_mpi_write_binary(&rSig,signature,32);
  if(r==0)r=mbedtls_mpi_write_binary(&sSig,signature+32,32);
  mbedtls_mpi_free(&d);mbedtls_mpi_free(&rSig);mbedtls_mpi_free(&sSig);mbedtls_ecp_group_free(&grp);return r==0;
}
static bool signAdminEvent(AdminJoinPacket &p){return signAdminData((const uint8_t*)&p,offsetof(AdminJoinPacket,signature),p.signature);}
static bool signAdminNotice(AdminNoticePacket &p){return signAdminData((const uint8_t*)&p,offsetof(AdminNoticePacket,signature),p.signature);}
static bool signAdminMute(AdminMutePacket &p){return signAdminData((const uint8_t*)&p,offsetof(AdminMutePacket,signature),p.signature);}
#endif

static bool verifyAdminData(const uint8_t *data,size_t len,const uint8_t signature[64]){
  mbedtls_ecp_group grp;mbedtls_ecp_group_init(&grp);mbedtls_ecp_point Q;mbedtls_ecp_point_init(&Q);
  mbedtls_mpi rSig,sSig;mbedtls_mpi_init(&rSig);mbedtls_mpi_init(&sSig);uint8_t hash[32];
  int r=mbedtls_ecp_group_load(&grp,MBEDTLS_ECP_DP_SECP256R1);
  if(r==0)r=mbedtls_ecp_point_read_binary(&grp,&Q,POCKETCHAT_ADMIN_PUBLIC_POINT,sizeof(POCKETCHAT_ADMIN_PUBLIC_POINT));
  if(r==0)r=mbedtls_mpi_read_binary(&rSig,signature,32);
  if(r==0)r=mbedtls_mpi_read_binary(&sSig,signature+32,32);
  if(r==0)r=mbedtls_sha256_ret(data,len,hash,0);
  if(r==0)r=mbedtls_ecdsa_verify(&grp,hash,sizeof(hash),&Q,&rSig,&sSig);
  mbedtls_mpi_free(&rSig);mbedtls_mpi_free(&sSig);mbedtls_ecp_point_free(&Q);mbedtls_ecp_group_free(&grp);return r==0;
}
static bool verifyAdminEvent(const AdminJoinPacket &p){return verifyAdminData((const uint8_t*)&p,offsetof(AdminJoinPacket,signature),p.signature);}
static bool verifyAdminNotice(const AdminNoticePacket &p){return verifyAdminData((const uint8_t*)&p,offsetof(AdminNoticePacket,signature),p.signature);}
static bool verifyAdminMute(const AdminMutePacket &p){return verifyAdminData((const uint8_t*)&p,offsetof(AdminMutePacket,signature),p.signature);}


static bool sendAdminEvent(uint32_t target,uint8_t kind){
#if POCKETCHAT_ADMIN
  AdminJoinPacket p={};p.magic=PACKET_MAGIC;p.roomId=target;p.kind=kind;esp_fill_random(p.nonce,sizeof(p.nonce));
  if(!signAdminEvent(p))return false;return sendRawPacket((const uint8_t*)&p,sizeof(p));
#else
  (void)target;(void)kind;return false;
#endif
}

static bool sendAdminAnnouncement(const char *text){
#if POCKETCHAT_ADMIN
  if(!adminActive||!radioReady||(isPrivateRoom()&&!hasPrivateKey))return false;
  AdminNoticePacket p={};p.magic=PACKET_MAGIC;p.roomId=roomId;p.kind=KIND_ADMIN_NOTICE;esp_fill_random(p.nonce,sizeof(p.nonce));
  snprintf(p.text,sizeof(p.text),"%s",text);if(!signAdminNotice(p)||!sendRawPacket((const uint8_t*)&p,sizeof(p)))return false;
  addAdminNotice(p.text);return true;
#else
  (void)text;return false;
#endif
}

static bool sendModeratorMute(const uint8_t targetId[8],const char *targetNick,uint32_t durationSeconds){
#if POCKETCHAT_ADMIN
  if(!adminActive||!radioReady||(isPrivateRoom()&&!hasPrivateKey))return false;
  AdminMutePacket p={};p.magic=PACKET_MAGIC;p.roomId=roomId;p.kind=KIND_ADMIN_MUTE;esp_fill_random(p.nonce,sizeof(p.nonce));
  memcpy(p.targetId,targetId,8);p.durationSeconds=durationSeconds;
  if(!signAdminMute(p)||!sendRawPacket((const uint8_t*)&p,sizeof(p)))return false;
  applyMute(roomId,targetId,durationSeconds);char note[TEXT_LEN];snprintf(note,sizeof(note),"MUTED %.12s for %lu min",targetNick,(unsigned long)(durationSeconds/60));addAdminNotice(note);return true;
#else
  (void)targetId;(void)targetNick;(void)durationSeconds;return false;
#endif
}

#if POCKETCHAT_ADMIN
static bool sendAdminKeyEnvelope(){
  if(!hasPrivateKey||!isPrivateRoom())return false;
  uint8_t shared[32],wrapKey[32];AdminKeyPacket p={};p.magic=PACKET_MAGIC;p.roomId=roomId;p.kind=KIND_ADMIN_KEY;
  if(!ecdhToAdmin(shared,p.ephemeralPub))return false;
  if(mbedtls_sha256_ret(shared,sizeof(shared),wrapKey,0)!=0)return false;
  esp_fill_random(p.nonce,sizeof(p.nonce));mbedtls_gcm_context ctx;mbedtls_gcm_init(&ctx);
  int r=mbedtls_gcm_setkey(&ctx,MBEDTLS_CIPHER_ID_AES,wrapKey,128);
  if(r==0)r=mbedtls_gcm_crypt_and_tag(&ctx,MBEDTLS_GCM_ENCRYPT,32,p.nonce,sizeof(p.nonce),(const unsigned char*)&p,9,privateKey,p.encryptedKey,sizeof(p.tag),p.tag);
  mbedtls_gcm_free(&ctx);return r==0&&sendRawPacket((const uint8_t*)&p,sizeof(p));
}
#else
// Participant build: no private-room key is ever wrapped for a third party.
static bool sendAdminKeyEnvelope(){return false;}
#endif

#if POCKETCHAT_ADMIN
static bool decryptAdminKey(const AdminKeyPacket &p,uint8_t outKey[32]){
  uint8_t shared[32],wrapKey[32];if(!ecdhFromClient(p.ephemeralPub,shared))return false;
  if(mbedtls_sha256_ret(shared,sizeof(shared),wrapKey,0)!=0)return false;
  mbedtls_gcm_context ctx;mbedtls_gcm_init(&ctx);int r=mbedtls_gcm_setkey(&ctx,MBEDTLS_CIPHER_ID_AES,wrapKey,128);
  if(r==0)r=mbedtls_gcm_auth_decrypt(&ctx,32,p.nonce,sizeof(p.nonce),(const unsigned char*)&p,9,p.tag,sizeof(p.tag),p.encryptedKey,outKey);
  mbedtls_gcm_free(&ctx);return r==0;
}

static void rememberPrivateRoom(uint32_t id){
  if(id<PUBLIC_ROOM_COUNT)return;
  for(uint8_t i=0;i<adminRoomCount;i++)if(adminRoomIds[i]==id){adminRoomSeen[i]=millis();return;}
  if(adminRoomCount<8){adminRoomIds[adminRoomCount]=id;adminRoomSeen[adminRoomCount]=millis();adminRoomCount++;}
  else{uint8_t oldest=0;for(uint8_t i=1;i<8;i++)if(adminRoomSeen[i]<adminRoomSeen[oldest])oldest=i;adminRoomIds[oldest]=id;adminRoomSeen[oldest]=millis();}
}
static void startAdminJoin(uint32_t target){
  roomId=target;adminActive=true;scrollBack=0;screenMode=MODE_CHAT;
  hasPrivateKey=false;memset(privateKey,0,sizeof(privateKey));privateCode[0]='\0';
  if(target<PUBLIC_ROOM_COUNT)addMessage("SYSTEM","ADMINISTRATOR DOLACZYL DO ROZMOWY",false);
  else addMessage("SYSTEM","ADMIN DOLACZYL; OCZEKUJE NA KLUCZ",false);
  sendAdminEvent(target,KIND_ADMIN_JOIN);drawScreen();
}
#endif

static void queueReceived(const uint8_t *srcMac,const uint8_t *data,int len,const uint8_t *srcIp=nullptr){
  if(!data||(srcMac&&memcmp(srcMac,localMac,6)==0)||len<9||len>(int)RX_FRAME_MAX)return;
  uint32_t magic;memcpy(&magic,data,4);if(magic!=PACKET_MAGIC)return;
  uint8_t kind=data[8];
  bool valid=((kind<=KIND_PRIVATE_CHAT||kind==KIND_PRESENCE)&&len==(int)sizeof(WirePacket))||
             ((kind==KIND_ADMIN_JOIN||kind==KIND_ADMIN_LEAVE)&&len==(int)sizeof(AdminJoinPacket))||
             (kind==KIND_ADMIN_KEY&&len==(int)sizeof(AdminKeyPacket))||
             (kind==KIND_ADMIN_NOTICE&&len==(int)sizeof(AdminNoticePacket))||
             (kind==KIND_ADMIN_MUTE&&len==(int)sizeof(AdminMutePacket));
  if(!valid)return;
  portENTER_CRITICAL(&rxMux);
  if(rxCount<6){rxQueue[rxTail].len=len;if(srcIp)memcpy(rxQueue[rxTail].remoteIp,srcIp,4);else memset(rxQueue[rxTail].remoteIp,0,4);memcpy(rxQueue[rxTail].bytes,data,len);rxTail=(rxTail+1)%6;rxCount++;}
  else rxDropped++;
  portEXIT_CRITICAL(&rxMux);
}
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
static void onDataRecv(const esp_now_recv_info_t *info,const uint8_t *data,int len){if(info)queueReceived(info->src_addr,data,len);}
#else
static void onDataRecv(const uint8_t *mac,const uint8_t *data,int len){queueReceived(mac,data,len);}
#endif

static bool initRadio(){
  WiFi.mode(WIFI_STA);WiFi.setSleep(false);WiFi.disconnect(false,true);
  if(esp_wifi_set_channel(RADIO_CHANNEL,WIFI_SECOND_CHAN_NONE)!=ESP_OK)return false;
  WiFi.macAddress(localMac);if(esp_now_init()!=ESP_OK)return false;
  if(esp_now_register_recv_cb(onDataRecv)!=ESP_OK)return false;
  esp_now_peer_info_t peer={};memcpy(peer.peer_addr,broadcastMac,6);peer.channel=RADIO_CHANNEL;peer.ifidx=WIFI_IF_STA;peer.encrypt=false;
  esp_err_t r=esp_now_add_peer(&peer);return r==ESP_OK||r==ESP_ERR_ESPNOW_EXIST;
}

static void startWiFiClient(){
  networkConfigActive=false;transportWifi=true;radioReady=false;udpReady=false;wifiStarted=false;
  transport=TRANSPORT_WIFI;transportWifi=true;
  networkConfigActive=false;radioReady=false;udpReady=false;wifiStarted=false;
  WiFi.mode(WIFI_STA);WiFi.setSleep(false);WiFi.disconnect(false,false);
  if(!wifiSsid[0])return;
  WiFi.begin(wifiSsid,wifiPass);wifiStarted=true;lastWifiAttempt=millis();
}

static void maintainWiFi(){
  if(!transportWifi||networkConfigActive)return;
  if(WiFi.status()==WL_CONNECTED){
    if(!udpReady){
      IPAddress ip=WiFi.localIP(),mask=WiFi.subnetMask();
      lanBroadcast=IPAddress((ip[0]&mask[0])|((~mask[0])&0xFF),(ip[1]&mask[1])|((~mask[1])&0xFF),(ip[2]&mask[2])|((~mask[2])&0xFF),(ip[3]&mask[3])|((~mask[3])&0xFF));
      udpReady=udp.begin(CHAT_UDP_PORT);radioReady=udpReady;
    }
  }else{
    radioReady=false;
    if(udpReady){udp.stop();udpReady=false;}
    if(wifiSsid[0]&&(!wifiStarted||millis()-lastWifiAttempt>15000UL)){
      WiFi.disconnect(false,false);WiFi.begin(wifiSsid,wifiPass);wifiStarted=true;lastWifiAttempt=millis();
    }
  }
}

static void pollWiFi(){
  if(!udpReady)return;
  int packetSize;
  while((packetSize=udp.parsePacket())>0){
    uint8_t packet[RX_FRAME_MAX];int received=udp.read(packet,packetSize>RX_FRAME_MAX?RX_FRAME_MAX:packetSize);
    while(udp.available())udp.read();
    if(packetSize<=RX_FRAME_MAX&&received==packetSize&&udp.remoteIP()!=WiFi.localIP()){IPAddress rip=udp.remoteIP();uint8_t senderIp[4]={rip[0],rip[1],rip[2],rip[3]};queueReceived(nullptr,packet,received,senderIp);}
  }
}

// Called by the LoRa driver for every frame it pulls off the air. The wire
// format is identical to ESP-NOW and UDP, so the same parser handles it; there
// is simply no MAC or IP to attribute the frame to.
static void onLoRaFrame(const uint8_t *data,size_t len){
  if(len>0&&len<=(int)RX_FRAME_MAX)queueReceived(nullptr,data,(int)len);
}

static bool sendRawPacket(const uint8_t *data,size_t len){
  if(!radioReady||!data)return false;
  if(transportLora())return lora::enqueue(data,len);
  if(transportWifi){
    if(!udpReady||!udp.beginPacket(lanBroadcast,CHAT_UDP_PORT))return false;
    size_t written=udp.write(data,len);return written==len&&udp.endPacket()==1;
  }
  return esp_now_send(broadcastMac,data,len)==ESP_OK;
}

static bool encryptBody(WirePacket &p,const MessageBody &body){
  if(!hasPrivateKey)return false;esp_fill_random(p.nonce,sizeof(p.nonce));mbedtls_gcm_context ctx;mbedtls_gcm_init(&ctx);
  int r=mbedtls_gcm_setkey(&ctx,MBEDTLS_CIPHER_ID_AES,privateKey,128);
  if(r==0)r=mbedtls_gcm_crypt_and_tag(&ctx,MBEDTLS_GCM_ENCRYPT,sizeof(body),p.nonce,sizeof(p.nonce),(const unsigned char*)&p,9,(const unsigned char*)&body,p.payload,sizeof(p.tag),p.tag);
  mbedtls_gcm_free(&ctx);return r==0;
}

static bool decryptBody(const WirePacket &p,MessageBody &body){
  if(!hasPrivateKey)return false;mbedtls_gcm_context ctx;mbedtls_gcm_init(&ctx);
  int r=mbedtls_gcm_setkey(&ctx,MBEDTLS_CIPHER_ID_AES,privateKey,128);
  if(r==0)r=mbedtls_gcm_auth_decrypt(&ctx,sizeof(body),p.nonce,sizeof(p.nonce),(const unsigned char*)&p,9,p.tag,sizeof(p.tag),p.payload,(unsigned char*)&body);
  mbedtls_gcm_free(&ctx);return r==0;
}

static bool sendMessage(const char *text){
  if(!radioReady)return false;WirePacket p={};p.magic=PACKET_MAGIC;p.roomId=roomId;
  MessageBody body={};snprintf(body.nick,sizeof(body.nick),"%s",(POCKETCHAT_ADMIN&&adminActive)?"ADMIN":nickname);memcpy(body.senderId,deviceId,sizeof(deviceId));snprintf(body.text,sizeof(body.text),"%s",text);
  if(isPrivateRoom()){p.kind=KIND_PRIVATE_CHAT;if(!encryptBody(p,body))return false;}else{p.kind=KIND_PUBLIC_CHAT;memcpy(p.payload,&body,sizeof(body));}
  return sendRawPacket((const uint8_t*)&p,sizeof(p));
}

static void sendPresence(){
  if(!radioReady||!nickname[0])return;WirePacket p={};p.magic=PACKET_MAGIC;p.roomId=roomId;p.kind=KIND_PRESENCE;
  MessageBody body={};snprintf(body.nick,sizeof(body.nick),"%s",(POCKETCHAT_ADMIN&&adminActive)?"ADMIN":nickname);memcpy(body.senderId,deviceId,8);
  if(isPrivateRoom()){if(!encryptBody(p,body))return;}else memcpy(p.payload,&body,sizeof(body));
  sendRawPacket((const uint8_t*)&p,sizeof(p));
}

static bool initSdCard(){
  if(sdReady)return true;
  sdSPI.begin(40,39,14,12);sdReady=SD.begin(12,sdSPI,20000000);
  if(sdReady){if(!SD.exists("/PocketChat"))SD.mkdir("/PocketChat");if(!SD.exists("/PocketChat/Received"))SD.mkdir("/PocketChat/Received");}
  return sdReady;
}
static String joinSdPath(const String &dir,const String &name){return dir=="/"?String("/")+name:dir+"/"+name;}
static void refreshSdFiles(){
  sdEntries.clear();if(!initSdCard())return;File root=SD.open(currentSdDir.c_str());if(!root||!root.isDirectory())return;
  if(currentSdDir!="/"){SdEntry parent;parent.name="..";parent.isDirectory=true;sdEntries.push_back(parent);}
  File entry=root.openNextFile();while(entry){
    String full=entry.name();while(full.length()>1&&full.endsWith("/"))full.remove(full.length()-1);int slash=full.lastIndexOf('/');String name=slash>=0?full.substring(slash+1):full;
    if(name.length()){SdEntry item;item.name=name;item.isDirectory=entry.isDirectory();sdEntries.push_back(item);}
    entry.close();entry=root.openNextFile();
  }
  root.close();std::sort(sdEntries.begin(),sdEntries.end(),[](const SdEntry &a,const SdEntry &b){if(a.name==".."||b.name=="..")return a.name==".."&&b.name!="..";if(a.isDirectory!=b.isDirectory)return a.isDirectory>b.isDirectory;return a.name.compareTo(b.name)<0;});
  if(sdFileSelection>=sdEntries.size())sdFileSelection=sdEntries.empty()?0:sdEntries.size()-1;
}
static void beginFileTransfer(){
  fileTransferScreenActive=true;fileStatus[0]='\0';currentSdDir="/";selectedFilePath="";sdFileSelection=0;filePeerSelection=0;filePinDraft[0]='\0';
  fileTransferPin=100000+(esp_random()%900000);refreshSdFiles();
  if(!transportWifi)snprintf(fileStatus,sizeof(fileStatus),"Wi-Fi LAN mode required");
  else if(!radioReady)snprintf(fileStatus,sizeof(fileStatus),"Waiting for Wi-Fi connection");
  else if(!sdReady)snprintf(fileStatus,sizeof(fileStatus),"microSD mount failed");
  else snprintf(fileStatus,sizeof(fileStatus),"RX ready; open /files on receiver");
  screenMode=MODE_FILES;drawScreen();
}
static void stopFileTransfer(){
  fileTransferScreenActive=false;if(fileServerStarted){fileServer.end();fileServerStarted=false;}screenMode=MODE_CHAT;drawScreen();
}
static int collectFilePeers(){
  filePeerCount=0;uint32_t now=millis();
  for(uint8_t i=0;i<participantCount&&filePeerCount<MAX_FILE_PEERS;i++){
    Participant &u=participants[i];bool validIp=(u.ip[0]|u.ip[1]|u.ip[2]|u.ip[3])!=0;
    if(u.roomId==roomId&&now-u.seenMs<30000UL&&validIp&&memcmp(u.id,deviceId,8)!=0)filePeerIndexes[filePeerCount++]=i;
  }
  return filePeerCount;
}
static bool hashFile(File &file,uint8_t digest[32]){
  mbedtls_sha256_context ctx;mbedtls_sha256_init(&ctx);int r=mbedtls_sha256_starts_ret(&ctx,0);uint8_t buffer[1024];
  while(r==0){size_t n=file.read(buffer,sizeof(buffer));if(!n)break;r=mbedtls_sha256_update_ret(&ctx,buffer,n);}
  if(r==0)r=mbedtls_sha256_finish_ret(&ctx,digest);mbedtls_sha256_free(&ctx);file.seek(0);return r==0;
}
static bool sendAll(WiFiClient &client,const uint8_t *data,size_t len){
  size_t sent=0;while(sent<len){int n=client.write(data+sent,len-sent);if(n<=0)return false;sent+=n;}return true;
}
static bool readExact(WiFiClient &client,uint8_t *data,size_t len,uint32_t timeoutMs=15000){
  size_t got=0;uint32_t start=millis();while(got<len&&millis()-start<timeoutMs){int n=client.read(data+got,len-got);if(n>0){got+=n;start=millis();}else delay(2);}return got==len;
}
static bool sanitizeTransferPath(const char *src,char *dst,size_t cap){
  if(!src||!src[0]||src[0]=='/'||src[0]=='\\')return false;size_t out=0,segStart=0;
  for(size_t i=0;src[i]&&out+1<cap;i++){
    unsigned char c=(unsigned char)src[i];
    if(c=='/'||c=='\\'){
      size_t n=out-segStart;if(!n||(n==1&&dst[segStart]=='.')||(n==2&&dst[segStart]=='.'&&dst[segStart+1]=='.'))return false;
      if(c=='/'&&out+1<cap){dst[out++]='/';segStart=out;}else if(c=='\\')return false;continue;
    }
    bool allowed=(c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='.'||c=='_'||c=='-'||c==' '||c>=128;
    dst[out++]=allowed?(char)c:'_';
  }
  size_t n=out-segStart;if(!n||(n==1&&dst[segStart]=='.')||(n==2&&dst[segStart]=='.'&&dst[segStart+1]=='.'))return false;
  dst[out]='\0';return true;
}
static bool ensureParentFolders(const char *path){
  char temp[512];snprintf(temp,sizeof(temp),"%s",path);
  for(size_t i=1;temp[i];i++)if(temp[i]=='/'){temp[i]='\0';if(!SD.exists(temp)&&!SD.mkdir(temp)){temp[i]='/';return false;}temp[i]='/';}
  return true;
}
static bool sendSelectedFile(uint8_t peerSlot,uint32_t pin){
  if(!transportWifi||WiFi.status()!=WL_CONNECTED||!sdReady||peerSlot>=filePeerCount||selectedFilePath.length()<2)return false;
  int idx=filePeerIndexes[peerSlot];Participant &peer=participants[idx];File file=SD.open(selectedFilePath.c_str(),FILE_READ);
  if(!file){snprintf(fileStatus,sizeof(fileStatus),"Cannot open source file");return false;}
  uint64_t size64=file.size();if(size64>0xFFFFFFFFULL){snprintf(fileStatus,sizeof(fileStatus),"File exceeds 4 GiB format limit");file.close();return false;}uint32_t size=(uint32_t)size64;
  String relative=selectedFilePath.startsWith("/")?selectedFilePath.substring(1):selectedFilePath;
  if(!relative.length()||relative.length()>255){snprintf(fileStatus,sizeof(fileStatus),"Relative path too long");file.close();return false;}
  FileTransferHeader h={};h.magic=FILE_TRANSFER_MAGIC;h.pin=pin;h.nameLen=relative.length();h.size=size;
  if(!hashFile(file,h.sha256)){file.close();snprintf(fileStatus,sizeof(fileStatus),"SHA-256 failed");return false;}
  IPAddress ip(peer.ip[0],peer.ip[1],peer.ip[2],peer.ip[3]);WiFiClient client;client.setTimeout(15000);
  snprintf(fileStatus,sizeof(fileStatus),"Connecting to %.18s...",peer.nick);drawScreen();
  if(!client.connect(ip,43211)){file.close();snprintf(fileStatus,sizeof(fileStatus),"Peer not listening; open /files");return false;}
  bool ok=sendAll(client,(const uint8_t*)&h,sizeof(h))&&sendAll(client,(const uint8_t*)relative.c_str(),h.nameLen);
  uint8_t ack=1;if(!ok||!readExact(client,&ack,1)||ack!=0){client.stop();file.close();snprintf(fileStatus,sizeof(fileStatus),"Receiver rejected PIN or path");return false;}
  uint8_t buffer[1024];uint32_t sent=0;while(sent<size){size_t want=size-sent;if(want>sizeof(buffer))want=sizeof(buffer);size_t n=file.read(buffer,want);if(!n||!sendAll(client,buffer,n)){ok=false;break;}sent+=n;
    if((sent&0xFFFF)==0){lastActivityMs=millis();snprintf(fileStatus,sizeof(fileStatus),"Sending %lu / %lu KB",(unsigned long)(sent/1024),(unsigned long)(size/1024));drawScreen();}}
  uint8_t result=1;if(ok)ok=readExact(client,&result,1)&&result==0;
  client.stop();file.close();lastActivityMs=millis();snprintf(fileStatus,sizeof(fileStatus),ok?"Sent; SHA-256 verified":"Transfer failed / hash mismatch");return ok;
}
static void receiveOneFile(){
  if(!fileServerStarted||!sdReady)return;WiFiClient client=fileServer.available();if(!client)return;client.setTimeout(15000);
  FileTransferHeader h={};bool ok=readExact(client,(uint8_t*)&h,sizeof(h));uint8_t ack=1;char remotePath[256]={0};
  if(ok&&h.magic==FILE_TRANSFER_MAGIC&&h.pin==fileTransferPin&&h.nameLen>0&&h.nameLen<=255&&readExact(client,(uint8_t*)remotePath,h.nameLen)){
    remotePath[h.nameLen]='\0';char cleanRelative[256];if(sanitizeTransferPath(remotePath,cleanRelative,sizeof(cleanRelative))){
      char parent[256];snprintf(parent,sizeof(parent),"%s",cleanRelative);char *slash=strrchr(parent,'/');char base[256];
      if(slash){snprintf(base,sizeof(base),"%s",slash+1);*slash='\0';}else snprintf(base,sizeof(base),"%s",parent);
      char path[512];snprintf(path,sizeof(path),"/PocketChat/Received/%s%s%s",parent[0]?parent:"",parent[0]?"/":"",base);
      if(strlen(path)>470){snprintf(fileStatus,sizeof(fileStatus),"Destination path too long");}
      else if(ensureParentFolders(path)){
        // Preserve the folder tree; timestamp the leaf name so existing files are not overwritten.
        slash=strrchr(path,'/');char leaf[256];snprintf(leaf,sizeof(leaf),"%s",slash+1);*slash='\0';
        char safePath[512];bool room=true;for(uint16_t suffix=0;suffix<1000;suffix++){
          if(suffix==0)snprintf(safePath,sizeof(safePath),"%s/%lu_%s",path,(unsigned long)millis(),leaf);
          else snprintf(safePath,sizeof(safePath),"%s/%lu_%u_%s",path,(unsigned long)millis(),suffix,leaf);
          if(strlen(safePath)<500&&!SD.exists(safePath)){room=false;break;}
        }
        if(!room){File out=SD.open(safePath,FILE_WRITE);
          if(out){ack=0;ok=sendAll(client,&ack,1);mbedtls_sha256_context ctx;mbedtls_sha256_init(&ctx);int sha=mbedtls_sha256_starts_ret(&ctx,0);uint8_t buffer[1024];uint32_t received=0;
            while(ok&&received<h.size){size_t want=h.size-received;if(want>sizeof(buffer))want=sizeof(buffer);if(!readExact(client,buffer,want)){ok=false;break;}if(out.write(buffer,want)!=want){ok=false;break;}sha=mbedtls_sha256_update_ret(&ctx,buffer,want);if(sha!=0){ok=false;break;}received+=want;
              if((received&0xFFFF)==0){lastActivityMs=millis();snprintf(fileStatus,sizeof(fileStatus),"Receiving %lu / %lu KB",(unsigned long)(received/1024),(unsigned long)(h.size/1024));drawScreen();}}
            uint8_t digest[32];if(ok&&sha==0)sha=mbedtls_sha256_finish_ret(&ctx,digest);else sha=-1;mbedtls_sha256_free(&ctx);out.close();
            if(ok&&sha==0&&memcmp(digest,h.sha256,32)==0){uint8_t good=0;sendAll(client,&good,1);snprintf(fileStatus,sizeof(fileStatus),"Received: %.31s",leaf);}
            else{SD.remove(safePath);uint8_t bad=1;sendAll(client,&bad,1);snprintf(fileStatus,sizeof(fileStatus),"Receive failed; bad file removed");}
          }
        }else snprintf(fileStatus,sizeof(fileStatus),"Could not create unique destination");
      }else snprintf(fileStatus,sizeof(fileStatus),"Could not create destination folder");
    }else snprintf(fileStatus,sizeof(fileStatus),"Unsafe file path rejected");
  }
  if(ack)sendAll(client,&ack,1);client.stop();lastActivityMs=millis();drawScreen();
}
static void serviceFileTransfer(){
  if(!fileTransferScreenActive||!transportWifi||WiFi.status()!=WL_CONNECTED||!sdReady)return;
  if(!fileServerStarted){fileServer.begin();fileServer.setNoDelay(true);fileServerStarted=true;if(strstr(fileStatus,"Waiting for Wi-Fi")||!fileStatus[0])snprintf(fileStatus,sizeof(fileStatus),"RX ready; open /files on receiver");drawScreen();}
  receiveOneFile();
}

static bool activatePrivate(const char *candidate,bool announce){
  char normalized[CODE_LEN+1];if(!normalizeCode(candidate,normalized))return false;
  uint32_t newId;uint8_t key[32];if(!deriveRoomKey(normalized,&newId,key))return false;
  snprintf(privateCode,sizeof(privateCode),"%s",normalized);memcpy(privateKey,key,sizeof(privateKey));hasPrivateKey=true;
  roomId=newId;prefs.putUInt("room",roomId);prefs.putString("pcode",privateCode);unreadPrivate=0;scrollBack=0;screenMode=MODE_CHAT;
  if(announce)addMessage("SYSTEM","Prywatny pokoj; wejscie admina jest jawne",false);drawScreen();return true;
}

static void beginCreate(){
  for(size_t i=0;i<CODE_LEN;i++)pendingCode[i]=CODE_ALPHABET[esp_random()&31];pendingCode[CODE_LEN]='\0';screenMode=MODE_CREATE_CODE;drawScreen();
}
static void beginJoin(){codeInput[0]='\0';codeError[0]='\0';screenMode=MODE_JOIN_CODE;drawScreen();}

static bool readSavedPassword(const char *ssid,char *out,size_t cap){
  for(uint8_t i=0;i<MAX_SAVED_NETWORKS;i++){
    char sk[5],pk[5];snprintf(sk,sizeof(sk),"s%u",i);snprintf(pk,sizeof(pk),"p%u",i);
    String saved=prefs.getString(sk,"");if(saved==ssid){String pass=prefs.getString(pk,"");snprintf(out,cap,"%s",pass.c_str());return true;}
  }
  out[0]='\0';return false;
}

static void storeSavedPassword(const char *ssid,const char *pass){
  int slot=-1,empty=-1;
  for(uint8_t i=0;i<MAX_SAVED_NETWORKS;i++){
    char sk[5],pk[5];snprintf(sk,sizeof(sk),"s%u",i);snprintf(pk,sizeof(pk),"p%u",i);
    String saved=prefs.getString(sk,"");if(saved==ssid){slot=i;break;}if(!saved.length()&&empty<0)empty=i;
  }
  if(slot<0)slot=empty>=0?empty:prefs.getUChar("nextnet",0)%MAX_SAVED_NETWORKS;
  char sk[5],pk[5];snprintf(sk,sizeof(sk),"s%d",slot);snprintf(pk,sizeof(pk),"p%d",slot);
  prefs.putString(sk,ssid);prefs.putString(pk,pass);prefs.putUChar("nextnet",(slot+1)%MAX_SAVED_NETWORKS);
}

static void resumePriorTransport();

static void startNetworkScan(){
  scanWasWifi=transportWifi;networkConfigActive=true;scannedCount=0;scanSelected=0;scanInProgress=true;cancelScanRequested=false;screenMode=MODE_WIFI_SCAN;
  if(udpReady){udp.stop();udpReady=false;}radioReady=false;
  WiFi.mode(WIFI_STA);WiFi.setSleep(false);WiFi.disconnect(false,false);drawScreen();
  int16_t result=WiFi.scanNetworks(true,true);
  if(result<0&&result!=WIFI_SCAN_RUNNING){scanInProgress=false;snprintf(networkNotice,sizeof(networkNotice),"Wi-Fi scan failed");screenMode=MODE_NETWORK;if(!scanWasWifi){esp_wifi_set_channel(RADIO_CHANNEL,WIFI_SECOND_CHAN_NONE);radioReady=true;}drawScreen();}
}

static void serviceNetworkScan(){
  if(!scanInProgress)return;
  int16_t n=WiFi.scanComplete();if(n==WIFI_SCAN_RUNNING)return;
  scanInProgress=false;
  if(cancelScanRequested){WiFi.scanDelete();cancelScanRequested=false;screenMode=MODE_NETWORK;resumePriorTransport();drawScreen();return;}
  scannedCount=0;
  if(n>0){
    for(int i=0;i<n&&scannedCount<MAX_SCANNED_NETWORKS;i++){
      String ssid=WiFi.SSID(i);if(!ssid.length())continue;
      bool duplicate=false;for(uint8_t j=0;j<scannedCount;j++)if(ssid==scannedSsids[j]){duplicate=true;if(WiFi.RSSI(i)>scannedRssi[j])scannedRssi[j]=WiFi.RSSI(i);break;}
      if(!duplicate){snprintf(scannedSsids[scannedCount],sizeof(scannedSsids[0]),"%s",ssid.c_str());scannedRssi[scannedCount]=WiFi.RSSI(i);scannedCount++;}
    }
  }
  WiFi.scanDelete();
  if(!scanWasWifi){esp_wifi_set_channel(RADIO_CHANNEL,WIFI_SECOND_CHAN_NONE);radioReady=true;}
  scanSelected=0;screenMode=MODE_WIFI_SCAN;drawScreen();
}

static void resumePriorTransport(){
  if(scanWasWifi)startWiFiClient();
  else {networkConfigActive=false;esp_wifi_set_channel(RADIO_CHANNEL,WIFI_SECOND_CHAN_NONE);radioReady=true;}
}

static void cancelNetworkScan(){
  if(scanInProgress){cancelScanRequested=true;drawScreen();return;}
  screenMode=MODE_NETWORK;resumePriorTransport();drawScreen();
}

static void chooseScannedNetwork(){
  if(!scannedCount||scanSelected>=scannedCount)return;
  snprintf(wifiSsidDraft,sizeof(wifiSsidDraft),"%s",scannedSsids[scanSelected]);
  readSavedPassword(wifiSsidDraft,wifiPassDraft,sizeof(wifiPassDraft));
  screenMode=MODE_WIFI_SETUP;drawScreen();
}

static void saveWifiCredentials(){
  if(!wifiSsidDraft[0]){screenMode=MODE_WIFI_SCAN;drawScreen();return;}
  snprintf(wifiSsid,sizeof(wifiSsid),"%s",wifiSsidDraft);snprintf(wifiPass,sizeof(wifiPass),"%s",wifiPassDraft);
  prefs.putString("ssid",wifiSsid);prefs.putString("pass",wifiPass);storeSavedPassword(wifiSsid,wifiPass);
  prefs.putBool("wifi",true);networkNotice[0]='\0';delay(150);ESP.restart();
}

static void restartWithTransport(Transport mode){
  if(mode==TRANSPORT_WIFI&&!wifiSsid[0]){startNetworkScan();return;}
  prefs.putUChar("xport",(uint8_t)mode);
  // Keep the old key in step so a downgrade to a pre-LoRa build still boots
  // into the mode the user last chose.
  prefs.putBool("wifi",mode==TRANSPORT_WIFI);
  snprintf(networkNotice,sizeof(networkNotice),"Restarting with new mode...");drawScreen();delay(200);ESP.restart();
}

static void handleNetworkKeys(const Keyboard_Class::KeysState &s){
  if(s.tab){networkNotice[0]='\0';if(networkConfigActive)resumePriorTransport();screenMode=MODE_SETTINGS;drawScreen();return;}
  for(char c:s.word){
    if(c=='1')restartWithTransport(TRANSPORT_ESPNOW);
    else if(c=='2')restartWithTransport(TRANSPORT_WIFI);
    else if(c=='3'&&!transportLora())startNetworkScan();
    else if(c=='4'&&!transportLora())restartWithTransport(TRANSPORT_LORA);
    else if(c=='0'&&transportLora()){
      // The band is a legal choice, not a preference: it is written to flash and
      // the screen says which one is active.
      loraRegion=(lora::Region)((loraRegion+1)%lora::REGION_COUNT);
      prefs.putUChar("lreg",(uint8_t)loraRegion);
      snprintf(networkNotice,sizeof(networkNotice),"Restarting on %s...",lora::profile(loraRegion).name);
      drawScreen();delay(200);ESP.restart();
    }
  }
}

static void handleWifiSetupKeys(const Keyboard_Class::KeysState &s){
  if(s.tab){screenMode=MODE_NETWORK;resumePriorTransport();drawScreen();return;}
  for(char c:s.word)if(c>=32&&c<=126){size_t n=strlen(wifiPassDraft);appendMapped(wifiPassDraft,sizeof(wifiPassDraft),n,s,c);}
  if(s.del){size_t n=strlen(wifiPassDraft);utf8Backspace(wifiPassDraft,n);}
  if(s.enter)saveWifiCredentials();else drawScreen();
}

static void handleWifiScanKeys(const Keyboard_Class::KeysState &s){
  if(s.tab){cancelNetworkScan();return;}
  if(scanInProgress)return;
  bool up=keyUp(s),down=keyDown(s);
  for(char c:s.word){
    if(c=='r'||c=='R'){startNetworkScan();return;}
    if(c=='w'||c=='W'||c=='k'||c=='K'||c==';')up=true;
    if(c=='s'||c=='S'||c=='j'||c=='J'||c=='.')down=true;
    if(c>='1'&&c<='9'&&scannedCount){uint8_t n=c-'1';if(n<scannedCount){scanSelected=n;chooseScannedNetwork();return;}}
  }
  if(up&&scannedCount)scanSelected=(scanSelected+scannedCount-1)%scannedCount;
  else if(down&&scannedCount)scanSelected=(scanSelected+1)%scannedCount;
  if(s.enter)chooseScannedNetwork();else drawScreen();
}

static void handleFileListKeys(const Keyboard_Class::KeysState &s){
  if(s.tab){stopFileTransfer();return;}
  if(!s.word.empty()&&(s.word[0]=='r'||s.word[0]=='R')){refreshSdFiles();snprintf(fileStatus,sizeof(fileStatus),sdReady?"Directory refreshed":"microSD mount failed");drawScreen();return;}
  bool up=keyUp(s),down=keyDown(s);for(char c:s.word){if(c=='w'||c=='W'||c=='k'||c=='K'||c==';')up=true;if(c=='s'||c=='S'||c=='j'||c=='J'||c=='.')down=true;if(c>='1'&&c<='9'&&(size_t)(c-'1')<sdEntries.size())sdFileSelection=(size_t)(c-'1');}
  if(up&&!sdEntries.empty())sdFileSelection=(sdFileSelection+sdEntries.size()-1)%sdEntries.size();
  else if(down&&!sdEntries.empty())sdFileSelection=(sdFileSelection+1)%sdEntries.size();
  if(s.enter&&sdReady&&!sdEntries.empty()){
    SdEntry chosen=sdEntries[sdFileSelection];
    if(chosen.isDirectory){if(chosen.name=="..") {int slash=currentSdDir.lastIndexOf('/');currentSdDir=slash<=0?String("/"):currentSdDir.substring(0,slash);}else currentSdDir=joinSdPath(currentSdDir,chosen.name);sdFileSelection=0;refreshSdFiles();snprintf(fileStatus,sizeof(fileStatus),"Folder opened");}
    else{selectedFilePath=joinSdPath(currentSdDir,chosen.name);filePeerCount=collectFilePeers();filePeerSelection=0;if(filePeerCount){snprintf(fileStatus,sizeof(fileStatus),"Select peer; receiver opens /files");screenMode=MODE_FILE_TARGET;}else snprintf(fileStatus,sizeof(fileStatus),"No active Wi-Fi peers in this room");}
  }
  drawScreen();
}
static void handleFileTargetKeys(const Keyboard_Class::KeysState &s){
  if(s.tab){screenMode=MODE_FILES;drawScreen();return;}
  bool up=keyUp(s),down=keyDown(s);for(char c:s.word){if(c=='w'||c=='W'||c=='k'||c=='K'||c==';')up=true;if(c=='s'||c=='S'||c=='j'||c=='J'||c=='.')down=true;if(c=='r'||c=='R'){collectFilePeers();filePeerSelection=0;}}
  if(up&&filePeerCount)filePeerSelection=(filePeerSelection+filePeerCount-1)%filePeerCount;
  else if(down&&filePeerCount)filePeerSelection=(filePeerSelection+1)%filePeerCount;
  if(s.enter&&filePeerCount){filePinDraft[0]='\0';snprintf(fileStatus,sizeof(fileStatus),"Receiver PIN on peer screen");screenMode=MODE_FILE_PIN;}
  drawScreen();
}
static void handleFilePinKeys(const Keyboard_Class::KeysState &s){
  if(s.tab){screenMode=MODE_FILE_TARGET;drawScreen();return;}
  for(char c:s.word)if(c>='0'&&c<='9'&&strlen(filePinDraft)<6){size_t n=strlen(filePinDraft);filePinDraft[n]=c;filePinDraft[n+1]='\0';}
  if(s.del){size_t n=strlen(filePinDraft);if(n)filePinDraft[n-1]='\0';}
  if(s.enter){if(strlen(filePinDraft)==6){uint32_t pin=(uint32_t)strtoul(filePinDraft,nullptr,10);sendSelectedFile(filePeerSelection,pin);filePinDraft[0]='\0';}else snprintf(fileStatus,sizeof(fileStatus),"Enter all 6 digits of receiver PIN");}
  drawScreen();
}

static void saveNick(){
  nickDraft[NICK_LEN-1]='\0';if(!nickDraft[0])snprintf(nickDraft,sizeof(nickDraft),"USER");
  snprintf(nickname,sizeof(nickname),"%s",nickDraft);prefs.putString("nick",nickname);
#if POCKETCHAT_ADMIN
  screenMode=firstNickSetup?MODE_ADMIN_PANEL:MODE_SETTINGS;
#else
  screenMode=MODE_CHAT;
#endif
  if(!firstNickSetup)addMessage("SYSTEM","Nickname saved",false);drawScreen();
}
static void beginNickEdit(bool first){firstNickSetup=first;snprintf(nickDraft,sizeof(nickDraft),"%s",first?"":nickname);screenMode=MODE_NICK;drawScreen();}

static void clearCurrentHistory(){
  int w=0;for(int i=0;i<historyCount;i++)if(history[i].roomId!=roomId)history[w++]=history[i];historyCount=w;scrollBack=0;
}

static void handleCommand(){
  if(!inputLen)return;inputLine[inputLen]='\0';
  if(inputLine[0]=='/'){
    if(strncmp(inputLine,"/nick ",6)==0&&inputLine[6]){snprintf(nickname,sizeof(nickname),"%.12s",inputLine+6);prefs.putString("nick",nickname);addMessage("SYSTEM","Nickname saved",false);}
    else if(strcmp(inputLine,"/settings")==0)screenMode=MODE_SETTINGS;
    else if(strcmp(inputLine,"/network")==0||strcmp(inputLine,"/wifi")==0)screenMode=MODE_NETWORK;
    else if(strcmp(inputLine,"/code")==0){if(isPrivateRoom()){char grouped[24],msg[TEXT_LEN];formatCode(privateCode,grouped,sizeof(grouped));snprintf(msg,sizeof(msg),"Invite code: %s",grouped);addMessage("SYSTEM",msg,false);}else addMessage("SYSTEM","Open a private room to view its code",false);}
    else if(strcmp(inputLine,"/create")==0)beginCreate();
    else if(strcmp(inputLine,"/join")==0)beginJoin();
    else if(strncmp(inputLine,"/join ",6)==0){if(!activatePrivate(inputLine+6,true))addMessage("SYSTEM","Invite code must be 16 characters",false);}
    else if(strcmp(inputLine,"/channels")==0||strcmp(inputLine,"/channel")==0){addMessage("SYSTEM","Public rooms: OGOLNY 1, 2, 3",false);addMessage("SYSTEM","/channel 1-3 | /create | /join",false);}
    else if(strncmp(inputLine,"/channel ",9)==0){int n=atoi(inputLine+9);if(n>=1&&n<=PUBLIC_ROOM_COUNT)changePublicRoom(n-1);else addMessage("SYSTEM","Choose public room 1 to 3",false);}
    else if(strcmp(inputLine,"/help")==0){addMessage("SYSTEM","TAB settings | /network | /files",false);addMessage("SYSTEM","/join CODE | /channel 1-3 | /clear",false);
#if POCKETCHAT_ADMIN
      if(adminActive){addMessage("SYSTEM","/users: roster; /announce TEXT: signed notice",false);addMessage("SYSTEM","M in roster: cooperative 10-min mute",false);}
#endif
    }
    else if(strcmp(inputLine,"/status")==0){char s[TEXT_LEN];snprintf(s,sizeof(s),"#%s | %s",roomName(),transportWifi?"WI-FI LAN":"ESP-NOW CH 6");addMessage("SYSTEM",s,false);}
    else if(strcmp(inputLine,"/clear")==0)clearCurrentHistory();
    else if(strcmp(inputLine,"/files")==0)beginFileTransfer();
#if POCKETCHAT_ADMIN
    else if(strcmp(inputLine,"/users")==0){if(adminActive){participantSelection=0;screenMode=MODE_ADMIN_USERS;}else addMessage("SYSTEM","Join a room first from ADMIN panel",false);}
    else if(strncmp(inputLine,"/announce ",10)==0&&inputLine[10]){if(!sendAdminAnnouncement(inputLine+10))addMessage("SYSTEM","Announcement failed; join room and check radio",false);}
#endif
    else addMessage("SYSTEM","Unknown command. Try /help",false);
  }else{
    const bool queued=sendMessage(inputLine);
    if(queued){
      // On LoRa the frame is accepted into the queue, not yet on the air. The
      // message is shown as sent because it will be; the status row carries the
      // honest state of the queue.
      addMessage((POCKETCHAT_ADMIN&&adminActive)?"ADMIN":nickname,inputLine,true);
      if(transportLora()&&lora::queued()>0)addMessage("SYSTEM","Queued; sending as airtime allows",false);
    }else if(transportLora()){
      addMessage("SYSTEM",loraReady?(lora::queued()>=lora::queueCapacity()?"LoRa queue full; wait":"Frame too large for this band"):"LoRa cap not detected",false);
    }else addMessage("SYSTEM","Radio send failed",false);
  }
  inputLen=0;inputLine[0]='\0';drawScreen();
}

static void handleSettings(const Keyboard_Class::KeysState &s){
  if(s.tab){
#if POCKETCHAT_ADMIN
    screenMode=MODE_ADMIN_PANEL;
#else
    screenMode=MODE_CHAT;
#endif
    drawScreen();return;
  }
  for(char c:s.word){
    if(c=='1'){uint8_t next=!isPrivateRoom()?(roomId+1)%PUBLIC_ROOM_COUNT:0;changePublicRoom(next);screenMode=MODE_SETTINGS;}
    else if(c=='2')beginCreate();
    else if(c=='3')beginJoin();
    else if(c=='4'){themeId=(themeId+1)%THEME_COUNT;prefs.putUChar("theme",themeId);applyTheme();}
    else if(c=='5'){beginNickEdit(false);return;}
    else if(c=='6'){soundOn=!soundOn;prefs.putBool("sound",soundOn);if(soundOn)M5Cardputer.Speaker.tone(1500,35);}
    else if(c=='7'){networkNotice[0]='\0';screenMode=MODE_NETWORK;}
    else if(c=='0'){screenMode=MODE_ABOUT;return;}
#if !POCKETCHAT_ADMIN
    else if(c=='8'){languageSelection=languageId;screenMode=MODE_LANGUAGE_PICK;return;}
    else if(c=='9'){keyboardSelection=keyboardLayoutId;screenMode=MODE_KEYBOARD_PICK;return;}
#endif
#if POCKETCHAT_ADMIN
    else if(c=='8'){adminSelection=0;screenMode=MODE_ADMIN_PANEL;}
#endif
  }
  drawScreen();
}

static void processWireChat(const WirePacket &p,const uint8_t *senderIp){
#if POCKETCHAT_ADMIN
  if(p.roomId>=PUBLIC_ROOM_COUNT)rememberPrivateRoom(p.roomId);
#endif
  peerSeen=true;lastPeerMs=millis();
  MessageBody body={};bool packetPrivate=(p.roomId&0x80000000UL)!=0;
  if(p.roomId!=roomId){
    if(p.kind==KIND_PRESENCE&&!packetPrivate){memcpy(&body,p.payload,sizeof(body));body.nick[NICK_LEN-1]='\0';updateParticipant(p.roomId,body.senderId,body.nick,senderIp);}
    else if(p.kind<=KIND_PRIVATE_CHAT){if(p.roomId<PUBLIC_ROOM_COUNT){if(unreadPublic[p.roomId]<99)unreadPublic[p.roomId]++;}else if(unreadPrivate<99)unreadPrivate++;}
    return;
  }
  if(packetPrivate){if(!hasPrivateKey||!(p.kind==KIND_PRIVATE_CHAT||p.kind==KIND_PRESENCE)||!decryptBody(p,body))return;}
  else{if(!(p.kind==KIND_PUBLIC_CHAT||p.kind==KIND_PRESENCE))return;memcpy(&body,p.payload,sizeof(body));}
  body.nick[NICK_LEN-1]='\0';body.text[TEXT_LEN-1]='\0';
  if(p.kind==KIND_PRESENCE){updateParticipant(p.roomId,body.senderId,body.nick,senderIp);if(screenMode==MODE_ADMIN_USERS)drawScreen();return;}
#if POCKETCHAT_ADMIN
  if(!adminActive)return;
#endif
  if(muteActive(p.roomId,body.senderId))return;
  addRoomMessage(p.roomId,body.nick,body.text,false,false);
  if(soundOn)M5Cardputer.Speaker.tone(1900,45);if(screenMode==MODE_CHAT&&scrollBack==0)drawScreen();
}

static void processAdminEvent(const AdminJoinPacket &p){
  if(!verifyAdminEvent(p))return;
  const char *notice=p.kind==KIND_ADMIN_JOIN?"ADMINISTRATOR DOLACZYL DO ROZMOWY":"ADMINISTRATOR OPUSCIL ROZMOWE";
  addRoomMessage(p.roomId,"SYSTEM",notice,false,true);
  if(p.kind==KIND_ADMIN_JOIN&&p.roomId==roomId&&isPrivateRoom())sendAdminKeyEnvelope();
  if(p.roomId==roomId&&screenMode==MODE_CHAT&&scrollBack==0)drawScreen();
}
static void processAdminNotice(const AdminNoticePacket &p){
  if(!verifyAdminNotice(p))return;
  char text[TEXT_LEN];memcpy(text,p.text,sizeof(text));text[TEXT_LEN-1]='\0';
  addRoomMessage(p.roomId,"ADMIN",text,false,true);
  if(p.roomId<PUBLIC_ROOM_COUNT){if(p.roomId!=roomId&&unreadPublic[p.roomId]<99)unreadPublic[p.roomId]++;}
  else if(p.roomId!=roomId&&unreadPrivate<99)unreadPrivate++;
  if(p.roomId==roomId&&screenMode==MODE_CHAT&&scrollBack==0)drawScreen();
}
static void processAdminMute(const AdminMutePacket &p){
  if(!verifyAdminMute(p)||p.durationSeconds==0||p.durationSeconds>86400)return;
  applyMute(p.roomId,p.targetId,p.durationSeconds);
  char targetNick[NICK_LEN]="DEVICE";for(uint8_t i=0;i<participantCount;i++)if(participants[i].roomId==p.roomId&&memcmp(participants[i].id,p.targetId,8)==0){snprintf(targetNick,sizeof(targetNick),"%s",participants[i].nick);break;}char note[TEXT_LEN];snprintf(note,sizeof(note),"MUTED %.12s for %lu min",targetNick,(unsigned long)((p.durationSeconds+59)/60));
  addRoomMessage(p.roomId,"ADMIN",note,false,true);
  if(p.roomId==roomId&&screenMode==MODE_CHAT&&scrollBack==0)drawScreen();
}

static void processRx(){
  while(true){RxFrame frame;bool have=false;portENTER_CRITICAL(&rxMux);if(rxCount){frame=rxQueue[rxHead];rxHead=(rxHead+1)%6;rxCount--;have=true;}portEXIT_CRITICAL(&rxMux);if(!have)break;
  uint32_t magic;memcpy(&magic,frame.bytes,4);if(magic!=PACKET_MAGIC)continue;uint8_t kind=frame.bytes[8];
  if((kind<=KIND_PRIVATE_CHAT||kind==KIND_PRESENCE)&&frame.len==sizeof(WirePacket)){WirePacket p;memcpy(&p,frame.bytes,sizeof(p));processWireChat(p,frame.remoteIp);}
  else if((kind==KIND_ADMIN_JOIN||kind==KIND_ADMIN_LEAVE)&&frame.len==sizeof(AdminJoinPacket)){AdminJoinPacket p;memcpy(&p,frame.bytes,sizeof(p));processAdminEvent(p);}
  else if(kind==KIND_ADMIN_NOTICE&&frame.len==sizeof(AdminNoticePacket)){AdminNoticePacket p;memcpy(&p,frame.bytes,sizeof(p));processAdminNotice(p);}
  else if(kind==KIND_ADMIN_MUTE&&frame.len==sizeof(AdminMutePacket)){AdminMutePacket p;memcpy(&p,frame.bytes,sizeof(p));processAdminMute(p);}
#if POCKETCHAT_ADMIN
  else if(kind==KIND_ADMIN_KEY&&frame.len==sizeof(AdminKeyPacket)){AdminKeyPacket p;memcpy(&p,frame.bytes,sizeof(p));if(adminActive&&isPrivateRoom()&&p.roomId==roomId){uint8_t key[32];if(decryptAdminKey(p,key)){memcpy(privateKey,key,32);hasPrivateKey=true;addMessage("SYSTEM","ADMIN DOSTEP AKTYWNY; INFO WYSYLANE",false);drawScreen();}}}
#endif
  }
}

void setup(){
  // M5Cardputer.begin() already puts the panel in landscape (rotation 1 for this
  // board). Setting rotation again rotates a second time and the UI comes up
  // portrait with the sprite clipped, so the rotation is not set here.
  auto cfg=M5.config();
  // The keyboard is started below, not here: see beginKeyboard().
  M5Cardputer.begin(cfg,false);M5Cardputer.Display.setBrightness(150);
  beginKeyboard();
  // M5Unified detects the board itself; the keyboard driver follows that choice.
  // Recorded so a bug report shows which model actually ran.
  Serial.print("[PocketChat] board=");
  Serial.print((int)M5.getBoard());
  Serial.print(" adv=");
  Serial.println(M5.getBoard()==m5::board_t::board_M5CardputerADV?1:0);
  Serial.print("[PocketChat] keyboard=");
  Serial.println(keyboardDriverForced?"io-matrix (forced)":(M5.getBoard()==m5::board_t::board_M5CardputerADV?"tca8418":"io-matrix"));
  canvas.setColorDepth(16);canvas.createSprite(240,135);canvas.setTextFont(1);canvas.setTextSize(1);canvas.setTextWrap(false);
  prefs.begin("pchat",false);if(prefs.getBytesLength("devid")==sizeof(deviceId))prefs.getBytes("devid",deviceId,sizeof(deviceId));else{esp_fill_random(deviceId,sizeof(deviceId));uint8_t any=0;for(uint8_t b:deviceId)any|=b;if(!any)deviceId[7]=1;prefs.putBytes("devid",deviceId,sizeof(deviceId));}String stored=prefs.getString("nick","");snprintf(nickname,sizeof(nickname),"%s",stored.c_str());
  String ssid=prefs.getString("ssid","");String pass=prefs.getString("pass","");snprintf(wifiSsid,sizeof(wifiSsid),"%s",ssid.c_str());snprintf(wifiPass,sizeof(wifiPass),"%s",pass.c_str());
  if(wifiSsid[0])storeSavedPassword(wifiSsid,wifiPass);
  transportWifi=prefs.getBool("wifi",false);
  // Stored mode. "wifi" is the pre-LoRa key; "xport" is authoritative when set.
  {
    uint8_t storedTransport=prefs.getUChar("xport",0xFF);
    if(storedTransport<=TRANSPORT_LORA)transport=(Transport)storedTransport;
    else transport=prefs.getBool("wifi",false)?TRANSPORT_WIFI:TRANSPORT_ESPNOW;
    transportWifi=(transport==TRANSPORT_WIFI);
  }
  themeId=prefs.getUChar("theme",0)%THEME_COUNT;soundOn=prefs.getBool("sound",false);languageId=prefs.getUChar("lang",LANG_EN)%LANG_COUNT;languageSelection=languageId;keyboardLayoutId=prefs.getUChar("kbd",defaultKeyboardForLanguage(languageId))%5;
  // Installs from before the language picked a keyboard: "kbd" was stored but
  // never deliberately chosen, so a stored US layout with Polish selected has
  // to be corrected once, or Polish letters stay unreachable for that user.
  if(!prefs.getBool("kbdset",false)){
    keyboardLayoutId=defaultKeyboardForLanguage(languageId);
    prefs.putUChar("kbd",keyboardLayoutId);
  }
  keyboardSelection=keyboardLayoutId;applyTheme();
  uint32_t storedRoom=prefs.getUInt("room",0);String storedCode=prefs.getString("pcode","");
  char normalized[CODE_LEN+1];uint32_t checkId;uint8_t key[32];
  if((storedRoom&0x80000000UL)&&normalizeCode(storedCode.c_str(),normalized)&&deriveRoomKey(normalized,&checkId,key)&&checkId==storedRoom){roomId=storedRoom;snprintf(privateCode,sizeof(privateCode),"%s",normalized);memcpy(privateKey,key,32);hasPrivateKey=true;}
  else roomId=storedRoom<PUBLIC_ROOM_COUNT?storedRoom:0;
  if(transportWifi)startWiFiClient();else radioReady=initRadio();
  loraRegion=(lora::Region)(prefs.getUChar("lreg",0)%lora::REGION_COUNT);
  if(transport==TRANSPORT_LORA){
    // Bring up the cap before anything is drawn: if it is absent the user has
    // to be told, not left staring at a link that will never carry a message.
    loraReady=lora::begin(loraRegion);
    radioReady=loraReady;
  }
  else if(transportWifi)startWiFiClient();else radioReady=initRadio();
  if(!nickname[0])beginNickEdit(true);
  else{
#if POCKETCHAT_ADMIN
    screenMode=MODE_ADMIN_PANEL;
#else
    screenMode=MODE_CHAT;
#endif
    drawScreen();
  }
  lastActivityMs=millis();screenAsleep=false;
}

void loop(){
  M5Cardputer.update();
  if(scanInProgress)serviceNetworkScan();
  else if(transportWifi){maintainWiFi();pollWiFi();}
  processRx();
  serviceFileTransfer();
  if(radioReady&&millis()-lastPresenceMs>10000UL){sendPresence();lastPresenceMs=millis();}
  else if(transportLora())lora::poll(onLoRaFrame);
  processRx();
  serviceFileTransfer();
  // Presence keeps the peer list alive on the broadcast transports. On LoRa a
  // 10 s heartbeat would eat the entire 1% budget on its own, so it is paced
  // far slower and only sent when the budget actually allows it.
  {
    const uint32_t presenceInterval=transportLora()?LORA_PRESENCE_MS:10000UL;
    if(radioReady&&millis()-lastPresenceMs>presenceInterval){sendPresence();lastPresenceMs=millis();}
  }
  serviceDisplayIdle();
  if(!screenAsleep&&millis()-lastBlinkMs>450){cursorOn=!cursorOn;lastBlinkMs=millis();drawScreen();}
  if(M5Cardputer.Keyboard.isChange()&&M5Cardputer.Keyboard.isPressed()){
    lastActivityMs=millis();
    if(screenAsleep){wakeDisplay();delay(4);return;}
    auto s=M5Cardputer.Keyboard.keysState();
#if POCKETCHAT_ADMIN
    if(screenMode==MODE_ADMIN_PANEL){
      uint8_t total=PUBLIC_ROOM_COUNT+adminRoomCount;
      if(s.tab)screenMode=MODE_SETTINGS;
      else if(keyUp(s)&&total)adminSelection=(adminSelection+total-1)%total;
      else if(keyDown(s)&&total)adminSelection=(adminSelection+1)%total;
      else if(s.enter&&total)startAdminJoin(adminRoomAt(adminSelection));
      drawScreen();
    }
    else if(screenMode==MODE_ADMIN_USERS){
      int indexes[16],count=0;uint32_t now=millis();for(uint8_t i=0;i<participantCount;i++)if(participants[i].roomId==roomId&&now-participants[i].seenMs<30000UL)indexes[count++]=i;
      if(s.tab)screenMode=MODE_CHAT;
      else if(keyUp(s)&&count)participantSelection=(participantSelection+count-1)%count;
      else if(keyDown(s)&&count)participantSelection=(participantSelection+1)%count;
      else if(!s.word.empty()&&(s.word[0]=='m'||s.word[0]=='M')&&count){if(isPrivateRoom()&&!hasPrivateKey)addMessage("SYSTEM","Private room key unavailable",false);else if(!sendModeratorMute(participants[indexes[participantSelection]].id,participants[indexes[participantSelection]].nick,600))addMessage("SYSTEM","Mute failed",false);}
      drawScreen();
    }
    else
#endif
    if(screenMode==MODE_FILES)handleFileListKeys(s);
    else if(screenMode==MODE_FILE_TARGET)handleFileTargetKeys(s);
    else if(screenMode==MODE_FILE_PIN)handleFilePinKeys(s);
    else if(screenMode==MODE_LANGUAGE_PICK)handlePicker(s,true);
    else if(screenMode==MODE_KEYBOARD_PICK)handlePicker(s,false);
    else if(screenMode==MODE_SETTINGS)handleSettings(s);
    else if(screenMode==MODE_ABOUT)handleAboutKeys(s);
    else if(screenMode==MODE_NETWORK)handleNetworkKeys(s);
    else if(screenMode==MODE_WIFI_SETUP)handleWifiSetupKeys(s);
    else if(screenMode==MODE_WIFI_SCAN)handleWifiScanKeys(s);
    else if(screenMode==MODE_NICK){
      for(char c:s.word)if(c>=32&&c<=126){size_t n=strlen(nickDraft);appendMapped(nickDraft,sizeof(nickDraft),n,s,c);}
      if(s.del){size_t n=strlen(nickDraft);utf8Backspace(nickDraft,n);}
      if(s.enter)saveNick();else if((s.tab)&&!firstNickSetup)screenMode=MODE_SETTINGS;drawScreen();
    }else if(screenMode==MODE_CREATE_CODE){if(s.enter)activatePrivate(pendingCode,true);else if(s.tab)screenMode=MODE_SETTINGS;drawScreen();}
    else if(screenMode==MODE_JOIN_CODE){
      for(char c:s.word){if(c=='-'||c==' ')continue;if(strlen(codeInput)<CODE_LEN){if(c>='a'&&c<='z')c-=32;if((c>='A'&&c<='Z')||(c>='0'&&c<='9')){size_t n=strlen(codeInput);codeInput[n]=c;codeInput[n+1]='\0';}}}
      if(s.del){size_t n=strlen(codeInput);if(n)codeInput[n-1]='\0';}
      if(s.enter){if(!activatePrivate(codeInput,true))snprintf(codeError,sizeof(codeError),"Code must be 16 characters");}
      else if(s.tab)screenMode=MODE_SETTINGS;drawScreen();
    }else{
      if(s.tab){
#if POCKETCHAT_ADMIN
        if(adminActive){sendAdminEvent(roomId,KIND_ADMIN_LEAVE);adminActive=false;hasPrivateKey=false;memset(privateKey,0,sizeof(privateKey));screenMode=MODE_ADMIN_PANEL;}
        else screenMode=MODE_SETTINGS;
#else
        screenMode=MODE_SETTINGS;
#endif
        drawScreen();
      }
      // Scroll on Fn + the arrow-printed keys (; up, . down). Plain w/s/j/k must
      // stay typeable, and M5Cardputer 1.1.1 exposes no arrow key codes at all.
      else if(s.fn&&keyUp(s)){int total=0;for(int i=0;i<historyCount;i++)if(history[i].roomId==roomId)total++;int maxBack=total>VISIBLE_MESSAGES?total-VISIBLE_MESSAGES:0;if(scrollBack<maxBack)scrollBack++;drawScreen();}
      else if(s.fn&&keyDown(s)){if(scrollBack>0)scrollBack--;drawScreen();}
      else{
        for(char c:s.word)if(c>=32&&c<=126)appendMapped(inputLine,sizeof(inputLine),inputLen,s,c);
        // Base Backspace and Fn-layer DEL both erase one character; no Fn needed for Backspace.
        if(s.del)utf8Backspace(inputLine,inputLen);
        if(s.enter)handleCommand();else if(millis()-lastDrawMs>35)drawScreen();
      }
    }
  }
  delay(4);
}
