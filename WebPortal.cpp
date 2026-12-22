// =====================================================================
//  BD Eyes - WebPortal.cpp
// =====================================================================
#include "WebPortal.h"
#include "Config.h"
#include "ImageFormat.h"
#include "SharedState.h"
#include "SyncLink.h"
#include "Aes67Receiver.h"
#include "App.h"
#include "Panel.h"
#include "PanelModels.h"
#include "WebPage.h"
#include "NetLink.h"
#include "TeamInfo.h"
#include "GameMode.h"
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <esp_mac.h>
#include <Update.h>
#include <esp_ota_ops.h>

static WebServer webServer(80);
static FrameSettings* activeSettings = nullptr;

static const char* UPLOAD_TEMP_PATH = "/upload.tmp";
static File   uploadFile;
static String uploadTargetName;
static bool   uploadIsLogo = false;
static String uploadError;
static uint32_t restartAtMs = 0;

static const char* hostnameForSide() {
  if (activeSettings->hostname.length()) return activeSettings->hostname.c_str();
  return activeSettings->side == SIDE_LEFT ? HOSTNAME_LEFT : HOSTNAME_RIGHT;
}
// "BDEyes-Setup-" + the last 3 bytes of the WiFi MAC address (the MAC shown on the web page)
static String setupNetworkName() {
  uint8_t macBytes[6] = { 0 };
  esp_read_mac(macBytes, ESP_MAC_WIFI_STA);
  char suffixText[7];
  snprintf(suffixText, sizeof(suffixText), "%02X%02X%02X", macBytes[3], macBytes[4], macBytes[5]);
  return String(SETUP_AP_PREFIX) + suffixText;
}

// ---------------------------------------------------------------------
//  Helpers
// ---------------------------------------------------------------------

// Letters, digits, '-' and '_' only; max 24 chars; no extension
static String cleanName(const String& rawName) {
  String baseName = rawName;
  if (baseName.endsWith(".tti")) baseName.remove(baseName.length() - 4);
  String cleanedName;
  for (size_t charIndex = 0; charIndex < baseName.length() && cleanedName.length() < 24; charIndex++) {
    char nameChar = baseName[charIndex];
    if (isalnum((unsigned char)nameChar) || nameChar == '-' || nameChar == '_') cleanedName += nameChar;
    else if (nameChar == ' ') cleanedName += '_';
  }
  return cleanedName;
}

static String cleanTeam(const String& rawTeam) {
  String teamCode;
  for (size_t charIndex = 0; charIndex < rawTeam.length() && teamCode.length() < 5; charIndex++) {
    char teamChar = rawTeam[charIndex];
    if (isalnum((unsigned char)teamChar)) teamCode += (char)toupper((unsigned char)teamChar);
  }
  return teamCode;
}

static String jsonEscape(const String& text) {
  String escaped;
  for (size_t charIndex = 0; charIndex < text.length(); charIndex++) {
    char textChar = text[charIndex];
    if (textChar == '"' || textChar == '\\') escaped += '\\';
    if ((unsigned char)textChar >= 0x20) escaped += textChar;
  }
  return escaped;
}

static String fixedText(const char* text, size_t maxLength) {
  String result;
  for (size_t charIndex = 0; charIndex < maxLength && text[charIndex]; charIndex++) result += text[charIndex];
  return result;
}

static void copyText(char* destination, size_t destinationSize, const String& text) {
  memset(destination, 0, destinationSize);
  strncpy(destination, text.c_str(), destinationSize - 1);
}

// The Left page also talks to the Right board directly (uploads), so allow it
static void addCorsHeader() { webServer.sendHeader("Access-Control-Allow-Origin", "*"); }

static void sendJsonOk() {
  addCorsHeader();
  webServer.send(200, "application/json", "{\"ok\":true}");
}

static void sendJsonError(int statusCode, const String& message) {
  addCorsHeader();
  webServer.send(statusCode, "application/json", "{\"ok\":false,\"error\":\"" + jsonEscape(message) + "\"}");
}

static String folderListJson(const char* folderPath) {
  String json = "[";
  bool firstEntry = true;
  File folder = LittleFS.open(folderPath);
  if (folder && folder.isDirectory()) {
    File entry = folder.openNextFile();
    while (entry) {
      String entryName = entry.name();
      int slashPos = entryName.lastIndexOf('/');
      if (slashPos >= 0) entryName = entryName.substring(slashPos + 1);
      if (!entry.isDirectory() && entryName.endsWith(".tti")) {
        TtiFileHeader fileHeader;
        uint16_t frameTotal = 0, imageWidth = 0, imageHeight = 0;
        if (entry.read((uint8_t*)&fileHeader, sizeof(fileHeader)) == sizeof(fileHeader)) {
          frameTotal = fileHeader.frameCount;
          imageWidth = fileHeader.width;
          imageHeight = fileHeader.height;
        }
        if (!firstEntry) json += ",";
        firstEntry = false;
        json += "{\"name\":\"" + jsonEscape(entryName) + "\",\"bytes\":" + String((uint32_t)entry.size()) +
                ",\"frames\":" + String(frameTotal) +
                ",\"width\":" + String(imageWidth) + ",\"height\":" + String(imageHeight) + "}";
      }
      entry.close();
      entry = folder.openNextFile();
    }
    folder.close();
  }
  return json + "]";
}

static String rgb565ToHex(uint16_t color565) {
  char hexText[8];
  uint8_t redValue = ((color565 >> 11) & 0x1F) * 255 / 31;
  uint8_t greenValue = ((color565 >> 5) & 0x3F) * 255 / 63;
  uint8_t blueValue = (color565 & 0x1F) * 255 / 31;
  snprintf(hexText, sizeof(hexText), "#%02x%02x%02x", redValue, greenValue, blueValue);
  return String(hexText);
}

static uint16_t hexToRgb565(const String& hexText) {
  String digits = hexText.startsWith("#") ? hexText.substring(1) : hexText;
  long colorValue = strtol(digits.c_str(), nullptr, 16);
  uint8_t redValue = (colorValue >> 16) & 0xFF, greenValue = (colorValue >> 8) & 0xFF, blueValue = colorValue & 0xFF;
  return ((redValue & 0xF8) << 8) | ((greenValue & 0xFC) << 3) | (blueValue >> 3);
}

// ---------------------------------------------------------------------
//  Route handlers
// ---------------------------------------------------------------------
static void handleRoot() {
  webServer.send_P(200, "text/html", WEB_PAGE_HTML);
}

// The Scoreboard data, shared by /api/status and /api/live
static String gameJson(const GameState& gameState) {
  String json = "{\"away\":\"" + jsonEscape(fixedText(gameState.awayTeam, 6)) + "\"";
  json += ",\"home\":\"" + jsonEscape(fixedText(gameState.homeTeam, 6)) + "\"";
  json += ",\"awayScore\":" + String(gameState.awayScore);
  json += ",\"homeScore\":" + String(gameState.homeScore);
  json += ",\"period\":\"" + jsonEscape(fixedText(gameState.period, 6)) + "\"";
  json += ",\"clock\":\"" + jsonEscape(fixedText(gameState.clock, 8)) + "\"";
  json += ",\"possession\":" + String(gameState.possession);
  json += ",\"phase\":" + String(gameState.phase);
  json += ",\"event\":\"" + jsonEscape(fixedText(gameState.eventName, 12)) + "\"";
  json += ",\"homeName\":\"" + jsonEscape(fixedText(gameState.homeName, sizeof(gameState.homeName))) + "\"";
  json += ",\"awayName\":\"" + jsonEscape(fixedText(gameState.awayName, sizeof(gameState.awayName))) + "\"";
  json += ",\"homeRecord\":\"" + jsonEscape(fixedText(gameState.homeRecord, sizeof(gameState.homeRecord))) + "\"";
  json += ",\"awayRecord\":\"" + jsonEscape(fixedText(gameState.awayRecord, sizeof(gameState.awayRecord))) + "\"";
  json += ",\"statusText\":\"" + jsonEscape(fixedText(gameState.statusText, sizeof(gameState.statusText))) + "\"";
  json += ",\"homeColor\":" + String(gameState.homeColor);
  json += ",\"awayColor\":" + String(gameState.awayColor) + "}";
  return json;
}

static void handleStatus() {
  FrameSettings& settings = *activeSettings;
  bool following = App::followingLeader();
  const GameState& gameState = following ? SyncLink::leaderState().game : App::game();
  bool isLeft = settings.side == SIDE_LEFT;
  IPAddress peerIp = isLeft ? SyncLink::followerAddress() : SyncLink::leaderAddress();
  bool peerOnline = isLeft ? SyncLink::followerSeen() : SyncLink::leaderActive();

  String json = "{";
  json += "\"version\":\"" FIRMWARE_VERSION "\"";
  json += ",\"side\":" + String(settings.side);
  json += ",\"otherLeftIp\":\"" + String(SyncLink::otherLeftSeen() ? SyncLink::otherLeftAddress().toString() : "") + "\"";
  json += ",\"hostname\":\"" + String(hostnameForSide()) + "\"";
  json += ",\"ip\":\"" + NetLink::localIp().toString() + "\"";
  json += ",\"network\":\"" + NetLink::interfaceName() + "\"";
  json += ",\"linkSpeed\":" + String(NetLink::linkSpeedMbps());
  json += ",\"hasEthernet\":" + String(NetLink::hasEthernetHardware() ? "true" : "false");
  json += ",\"ethernetLinked\":" + String(NetLink::ethernetLinked() ? "true" : "false");
  json += ",\"mac\":\"" + NetLink::macText() + "\"";
  json += ",\"board\":\"" BOARD_NAME "\"";
  json += ",\"staticIp\":" + String(settings.staticIp ? "true" : "false");
  json += ",\"staticInUse\":" + String(NetLink::staticAddressing() ? "true" : "false");
  json += ",\"ipSetting\":\"" + jsonEscape(settings.ipAddress) + "\"";
  json += ",\"subnetSetting\":\"" + jsonEscape(settings.subnetMask) + "\"";
  json += ",\"gatewaySetting\":\"" + jsonEscape(settings.gatewayAddress) + "\"";
  json += ",\"dnsSetting\":\"" + jsonEscape(settings.dnsAddress) + "\"";
  json += ",\"subnet\":\"" + NetLink::subnetMask().toString() + "\"";
  json += ",\"gateway\":\"" + NetLink::gatewayIp().toString() + "\"";
  json += ",\"peerOnline\":" + String(peerOnline ? "true" : "false");
  json += ",\"peerIp\":\"" + (peerOnline ? peerIp.toString() : String("")) + "\"";
  json += ",\"following\":" + String(following ? "true" : "false");
  json += ",\"width\":" + String(Panel::width());
  json += ",\"height\":" + String(Panel::height());
  // Power estimate (no current sensor): this board and its panel, against its own supply
  json += ",\"watts\":" + String(Panel::estimatedWatts(), 2);
  json += ",\"peakWatts\":" + String(Panel::peakWatts(), 2);
  json += ",\"ratedWatts\":" + String(Panel::ratedWatts(), 1);
  json += ",\"supplyWatts\":" + String(settings.supplyMa * 5 / 1000.0f, 1);
  json += ",\"logoSize\":" + String(Panel::logoSize());
  json += ",\"panelModel\":" + String(settings.panelModel);
  json += ",\"panelModelName\":\"" + String(Panel::modelName()) + "\"";
  json += ",\"panelScan\":" + String(settings.panelScan);
  json += ",\"activeScan\":" + String(Panel::scanDivider());
  json += ",\"fourScan\":" + String(Panel::fourScan() ? "true" : "false");
  json += ",\"panelDriver\":" + String(settings.panelDriver);
  json += ",\"panelDecoder\":" + String(settings.panelDecoder);
  json += ",\"clockPhaseInvert\":" + String(settings.clockPhaseInvert ? "true" : "false");
  json += ",\"panelModels\":[";
  for (uint8_t modelIndex = 0; modelIndex < PANEL_MODEL_COUNT; modelIndex++) {
    if (modelIndex) json += ",";
    json += "{\"name\":\"" + String(PANEL_MODELS[modelIndex].name) + "\",\"width\":" + String(PANEL_MODELS[modelIndex].width) +
            ",\"height\":" + String(PANEL_MODELS[modelIndex].height) + ",\"scan\":" + String(PANEL_MODELS[modelIndex].scanDivider) +
            ",\"watts\":" + String(PANEL_MODELS[modelIndex].ratedWatts, 1) + "}";
  }
  json += "],\"panelDrivers\":[";
  for (uint8_t driverIndex = 0; driverIndex < PANEL_DRIVER_COUNT; driverIndex++) {
    if (driverIndex) json += ",";
    json += "\"" + String(PANEL_DRIVER_NAMES[driverIndex]) + "\"";
  }
  json += "],\"panelDecoders\":[";
  for (uint8_t decoderIndex = 0; decoderIndex < PANEL_DECODER_COUNT; decoderIndex++) {
    if (decoderIndex) json += ",";
    json += "\"" + String(PANEL_DECODER_NAMES[decoderIndex]) + "\"";
  }
  json += "]";
  json += ",\"maxFrames\":" + String(MAX_FRAMES_PER_IMAGE);
  json += ",\"mode\":" + String(App::liveSettings().mode);
  json += ",\"settingsRevision\":" + String(Settings::revision());
  json += ",\"inputAudio\":" + String(App::liveSettings().inputAudio ? "true" : "false");
  json += ",\"audioLost\":" + String(App::audioSignalLost() ? "true" : "false");
  // Content priority list: slot shown (0 = by hand or nothing ready), each slot's state
  json += ",\"prioritySlot\":" + String(App::prioritySlot());
  json += ",\"manualLook\":" + String(App::manualLook() < MODE_COUNT ? (int)App::manualLook() : -1);
  json += ",\"priorityStatus\":" + App::priorityStatusJson();
  json += ",\"finalHoldMinutes\":" + String(settings.finalHoldMinutes);
  json += ",\"audioLevelDb\":" + String((int)Aes67Receiver::peakDbfs());
  json += ",\"activeMode\":" + String(App::activeMode());
  json += ",\"brightness\":" + String(settings.brightness);
  json += ",\"slideSeconds\":" + String(settings.slideSeconds);
  json += ",\"slideshowOn\":" + String(settings.slideshowOn ? "true" : "false");
  json += ",\"currentImage\":\"" + jsonEscape(App::images().currentBase()) + "\"";
  json += ",\"eyeColor\":\"" + rgb565ToHex(settings.eyeColor) + "\"";
  json += ",\"eyeStyle\":" + String(settings.eyeStyle);
  json += ",\"flagWave\":" + String(App::liveSettings().flagWave ? "true" : "false");
  json += ",\"followPeople\":" + String(App::liveSettings().followPeople ? "true" : "false");
  json += ",\"radarMirror\":" + String(App::liveSettings().radarMirror ? "true" : "false");
  json += ",\"panelSpacingMm\":" + String(App::liveSettings().panelSpacingMm);
  json += App::radarStatusJson();
  json += ",\"aesGroup\":\"" + jsonEscape(settings.aesGroup) + "\"";
  json += ",\"aesPort\":" + String(settings.aesPort);
  json += ",\"aesChannels\":" + String(settings.aesChannels);
  json += ",\"spectrumGain\":" + String(settings.spectrumGain);
  json += ",\"spectrumMirror\":" + String(settings.spectrumMirror ? "true" : "false");
  json += ",\"audioPackets\":" + String(Aes67Receiver::packetsPerSecond());
  json += ",\"audioPeakDb\":" + String((int)Aes67Receiver::peakDbfs());
  json += ",\"audioBadPackets\":" + String(Aes67Receiver::badPackets());
  json += ",\"audioChannels\":" + String(Aes67Receiver::channelsInUse());
  json += ",\"audioOtherPackets\":" + String(Aes67Receiver::otherStreamPackets());
  // stream ID in hex (0 is a valid ID: Q-SYS AES67 transmitters use it)
  json += ",\"audioStream\":\"" + (Aes67Receiver::packetsPerSecond() ? String(Aes67Receiver::streamId(), HEX) : String("")) + "\"";
  json += ",\"audioLostPerSecond\":" + String(Aes67Receiver::lostPacketsPerSecond());
  json += ",\"audioLostTotal\":" + String(Aes67Receiver::lostPackets());
  json += ",\"audioSamplesPerPacket\":" + String(Aes67Receiver::samplesPerPacket());
  json += ",\"audioBits\":" + String(Aes67Receiver::bitsPerSample());
  json += ",\"audioSampleRate\":" + String(Aes67Receiver::sampleRate());
  json += ",\"audioDatagrams\":" + String(Aes67Receiver::datagramsPerSecond());
  json += ",\"audioFormatKnown\":" + String(Aes67Receiver::formatDetected() ? "true" : "false");
  json += ",\"audioSocket\":\"" + jsonEscape(Aes67Receiver::socketStatus()) + "\"";
  json += ",\"audioListening\":" + String(App::audioReceiverRunning() ? "true" : "false");
  json += ",\"rtaFromQsys\":" + String(SyncLink::rtaLevelsArriving() ? "true" : "false");
  json += ",\"rtaStereo\":" + String(SyncLink::rtaStereo() ? "true" : "false");
  json += ",\"audioPayloadType\":" + String(Aes67Receiver::payloadType());
  json += ",\"audioTimestampStep\":" + String(Aes67Receiver::timestampStep());
  json += ",\"audioSequenceStep\":" + String(Aes67Receiver::sequenceStep());
  json += ",\"audioLatePackets\":" + String(Aes67Receiver::droppedLatePackets());
  json += ",\"audioPayloadBytes\":" + String(Aes67Receiver::payloadBytes());
  json += ",\"gameStyle\":" + String(App::liveSettings().gameStyle);   // the Left panel's style while following
  json += ",\"eventSeconds\":" + String(settings.eventSeconds);
  json += ",\"game\":" + gameJson(gameState);
  json += ",\"teamCount\":" + String(TeamInfo::teamCount());
  json += ",\"totalBytes\":" + String((uint32_t)LittleFS.totalBytes());
  json += ",\"usedBytes\":" + String((uint32_t)LittleFS.usedBytes());
  json += ",\"setupMode\":" + String(NetLink::setupAp() ? "true" : "false");
  json += ",\"wifiJoining\":" + String(NetLink::joining() ? "true" : "false");
  json += ",\"wifiProblem\":\"" + jsonEscape(NetLink::wifiProblem()) + "\"";
  json += ",\"apName\":\"" + setupNetworkName() + "\"";
  json += ",\"ssid\":\"" + jsonEscape(settings.wifiSsid) + "\"";
  json += ",\"rssi\":" + String(NetLink::interfaceName() == "WiFi" ? WiFi.RSSI() : 0);
  json += ",\"uptimeSeconds\":" + String((uint32_t)(millis() / 1000));
  json += ",\"freeHeap\":" + String((uint32_t)ESP.getFreeHeap());
  json += ",\"images\":" + folderListJson(IMAGE_FOLDER);
  json += ",\"logos\":" + folderListJson(LOGO_FOLDER);
  json += "}";
  addCorsHeader();
  webServer.send(200, "application/json", json);
}

// Fast-changing state for the page's live preview (polled ~10x a second)
// The radar's people, small enough for Q-SYS to read several times a second
static void handleRadar() {
  addCorsHeader();
  webServer.send(200, "application/json", App::radarJson());
}

static void handleLive() {
  FrameSettings live = App::liveSettings();
  EyeState pose = App::eyePose();
  uint8_t shownMode = App::activeMode();
  String json = "{\"mode\":" + String(shownMode);
  json += ",\"side\":" + String(live.side);
  json += ",\"gazeX\":" + String(pose.gazeX);
  json += ",\"gazeY\":" + String(pose.gazeY);
  json += ",\"lid\":" + String(pose.lidOpen);
  json += ",\"pupil\":" + String(pose.pupilSize);
  json += ",\"eyeColor\":\"" + rgb565ToHex(pose.irisColor) + "\"";
  json += ",\"style\":" + String(pose.style);
  json += ",\"winkSide\":" + String(pose.winkSide);
  json += ",\"winkLid\":" + String(pose.winkLid);
  json += ",\"surprise\":" + String(pose.surprise);
  json += ",\"vergence\":" + String(pose.vergence);
  json += App::radarLiveJson();
  if (shownMode == MODE_EYES) json += App::eyeTimelineJson();   // lets both pages play the same moment
  json += ",\"mirror\":" + String(live.spectrumMirror ? "true" : "false");
  json += ",\"audio\":" + String(Aes67Receiver::millisSinceLastPacket() < 2000 ? "true" : "false");
  if (shownMode == MODE_GAME) {
    // the page's Scoreboard preview follows changes at this rate, not just with the 2 s status
    // the Right panel shows the Left panel's game while following it, same as /api/status
    json += ",\"gameStyle\":" + String(live.gameStyle);
    json += ",\"game\":" + gameJson(App::followingLeader() ? SyncLink::leaderState().game : App::game());
  }
  json += ",\"bands\":[";
  if (shownMode == MODE_SPECTRUM) {
    float bandLevels[Aes67Receiver::BAND_COUNT];
    Aes67Receiver::readBands(bandLevels, (live.spectrumGain - 50) * 0.6f);
    for (int bandIndex = 0; bandIndex < Aes67Receiver::BAND_COUNT; bandIndex++) {
      if (bandIndex) json += ",";
      json += String((int)(bandLevels[bandIndex] * 100.0f));
    }
  }
  json += "]}";
  addCorsHeader();
  webServer.sendHeader("Cache-Control", "no-store");
  webServer.send(200, "application/json", json);
}

// ---------------------------------------------------------------------
//  Settings API (same contract as DMXinator)
//    GET  /api/settings -> {"settings":{...},"schema":{key:{min,max,reboot}},"meta":{...}}
//    POST /api/settings  form fields, any subset. Bad values ->
//         400 {"ok":false,"error":"Some settings are not valid","fields":{key:message}}
//         else {"ok":true,"rebootRequired":bool,"rebootKeys":["Label",...]}
// ---------------------------------------------------------------------
enum SettingKind : uint8_t { KIND_NUMBER, KIND_SWITCH, KIND_TEXT, KIND_ADDRESS, KIND_COLOR, KIND_SECRET };

struct SettingField {
  const char* key;
  const char* label;
  SettingKind kind;
  int32_t     minimum;
  int32_t     maximum;
  bool        needsReboot;
};

static const SettingField SETTING_FIELDS[] = {
  // Network
  { "hostname",         "Hostname",          KIND_TEXT,    0, 31,    true  },
  { "useDhcp",          "Addressing",        KIND_SWITCH,  0, 1,     true  },
  { "staticIp",         "IP address",        KIND_ADDRESS, 0, 0,     true  },
  { "staticSubnet",     "Subnet mask",       KIND_ADDRESS, 0, 0,     true  },
  { "staticGateway",    "Gateway",           KIND_ADDRESS, 0, 0,     true  },
  { "staticDns",        "DNS server",        KIND_ADDRESS, 0, 0,     true  },
  { "wifiSsid",         "WiFi network",      KIND_TEXT,    0, 32,    true  },
  { "wifiPassword",     "WiFi password",     KIND_SECRET,  0, 63,    true  },
  // Content priority list (0 Images, 1 Eyes, 2 RTA Spectrum, 3 Scoreboard, 4 Flag, 5 none)
  { "priority1",        "Priority 1",        KIND_NUMBER,  0, LOOK_NONE, false },
  { "priority2",        "Priority 2",        KIND_NUMBER,  0, LOOK_NONE, false },
  { "priority3",        "Priority 3",        KIND_NUMBER,  0, LOOK_NONE, false },
  { "finalHoldMinutes", "After Final",       KIND_NUMBER,  0, 600,   false },
  { "silenceDb",        "Silence level",     KIND_NUMBER,  -90, -10, false },
  { "silenceSeconds",   "Silent for",        KIND_NUMBER,  1, 3600,  false },
  // Input (network audio stream)
  { "audioTimeoutMs",   "Stream lost after", KIND_NUMBER, 500, 60000, false },
  { "aesGroup",         "Multicast group",   KIND_ADDRESS, 0, 0,     false },
  { "aesPort",          "UDP port",          KIND_NUMBER,  1, 65535, false },
  { "aesChannels",      "Channels",          KIND_NUMBER,  0, 64,    false },
  { "spectrumGain",     "Sensitivity",       KIND_NUMBER,  0, 100,   false },
  { "spectrumMirror",   "Bass in the middle",KIND_SWITCH,  0, 1,     false },
  { "gameStyle",        "Game style",        KIND_NUMBER,  0, 1,     false },
  { "eventSeconds",     "Scoring animation", KIND_NUMBER,  1, 60,    false },
  // Looks
  { "eyeColor",         "Iris color",        KIND_COLOR,   0, 0,     false },
  { "eyeStyle",         "Eye style",         KIND_NUMBER,  0, 4,     false },   // 0 Classic, 1 Bette Davis, 2 Cleopatra, 3 Sexy, 4 Cartoon
  { "flagWave",         "Flag waves",        KIND_SWITCH,  0, 1,     false },
  { "followPeople",     "Follow people",     KIND_SWITCH,  0, 1,     false },
  { "radarMirror",      "Radar mirror",      KIND_SWITCH,  0, 1,     false },
  { "panelSpacingMm",   "Panel spacing (mm)", KIND_NUMBER, 100, 5000, false },
  { "slideshowOn",      "Slideshow",         KIND_SWITCH,  0, 1,     false },
  { "slideSeconds",     "Seconds per image", KIND_NUMBER,  1, 3600,  false },
  // LED panel
  { "panelModel",       "Panel model",       KIND_NUMBER,  0, PANEL_MODEL_COUNT - 1, true },
  { "panelScan",        "Scan rate",         KIND_NUMBER,  0, 32,    true  },
  { "panelDriver",      "Driver chip",       KIND_NUMBER,  0, PANEL_DRIVER_COUNT - 1, true },
  { "panelDecoder",     "Row decoder",       KIND_NUMBER,  0, PANEL_DECODER_COUNT - 1, true },
  { "clockPhaseInvert", "Clock phase",       KIND_SWITCH,  0, 1,     true  },
  { "brightness",       "Brightness",        KIND_NUMBER,  0, 255,   false },
  { "supplyMa",         "Power supply (mA)", KIND_NUMBER, 500, 20000, false },
  { "side",             "Left / Right",      KIND_NUMBER,  0, 1,     true  },
};
static const size_t SETTING_FIELD_COUNT = sizeof(SETTING_FIELDS) / sizeof(SETTING_FIELDS[0]);

// Value of one setting as text (the same text the form sends back)
static String settingText(const FrameSettings& settings, const String& key) {
  if (key == "hostname")         return settings.hostname;
  if (key == "useDhcp")          return settings.staticIp ? "0" : "1";
  if (key == "staticIp")         return settings.ipAddress;
  if (key == "staticSubnet")     return settings.subnetMask;
  if (key == "staticGateway")    return settings.gatewayAddress;
  if (key == "staticDns")        return settings.dnsAddress;
  if (key == "wifiSsid")         return settings.wifiSsid;
  if (key == "wifiPassword")     return settings.wifiPassword;
  if (key == "priority1")        return String(settings.priorityLook[0]);
  if (key == "priority2")        return String(settings.priorityLook[1]);
  if (key == "priority3")        return String(settings.priorityLook[2]);
  if (key == "finalHoldMinutes") return String(settings.finalHoldMinutes);
  if (key == "silenceDb")        return String(settings.silenceDb);
  if (key == "silenceSeconds")   return String(settings.silenceSeconds);
  if (key == "audioTimeoutMs")   return String(settings.audioTimeoutMs);
  if (key == "aesGroup")         return settings.aesGroup;
  if (key == "aesPort")          return String(settings.aesPort);
  if (key == "aesChannels")      return String(settings.aesChannels);
  if (key == "spectrumGain")     return String(settings.spectrumGain);
  if (key == "spectrumMirror")   return settings.spectrumMirror ? "1" : "0";
  if (key == "gameStyle")        return String(settings.gameStyle);
  if (key == "eventSeconds")     return String(settings.eventSeconds);
  if (key == "eyeColor")         return rgb565ToHex(settings.eyeColor);
  if (key == "eyeStyle")         return String(settings.eyeStyle);
  if (key == "flagWave")         return settings.flagWave ? "1" : "0";
  if (key == "followPeople")     return settings.followPeople ? "1" : "0";
  if (key == "radarMirror")      return settings.radarMirror ? "1" : "0";
  if (key == "panelSpacingMm")   return String(settings.panelSpacingMm);
  if (key == "slideshowOn")      return settings.slideshowOn ? "1" : "0";
  if (key == "slideSeconds")     return String(settings.slideSeconds);
  if (key == "panelModel")       return String(settings.panelModel);
  if (key == "panelScan")        return String(settings.panelScan);
  if (key == "panelDriver")      return String(settings.panelDriver);
  if (key == "panelDecoder")     return String(settings.panelDecoder);
  if (key == "clockPhaseInvert") return settings.clockPhaseInvert ? "1" : "0";
  if (key == "brightness")       return String(settings.brightness);
  if (key == "supplyMa")         return String(settings.supplyMa);
  if (key == "side")             return String(settings.side);
  return "";
}

static bool parseSetting(const SettingField& field, FrameSettings& settings, const String& submittedText, String& errorMessage) {
  String key = field.key;
  String valueText = submittedText;
  valueText.trim();
  long numberValue = 0;

  switch (field.kind) {
    case KIND_NUMBER: {
      bool isNumber = valueText.length() > 0;
      for (size_t charIndex = 0; charIndex < valueText.length(); charIndex++) {
        if (!isdigit((unsigned char)valueText[charIndex]) && !(charIndex == 0 && valueText[charIndex] == '-')) isNumber = false;
      }
      numberValue = valueText.toInt();
      if (!isNumber || numberValue < field.minimum || numberValue > field.maximum) {
        errorMessage = "Use a whole number from " + String(field.minimum) + " to " + String(field.maximum);
        return false;
      }
      break;
    }
    case KIND_SWITCH:
      if (valueText != "0" && valueText != "1") { errorMessage = "Use 0 or 1"; return false; }
      numberValue = valueText.toInt();
      break;
    case KIND_ADDRESS: {
      IPAddress checkAddress;
      bool optionalEmpty = valueText.isEmpty() && key != "aesGroup";
      if (!optionalEmpty && !checkAddress.fromString(valueText)) { errorMessage = "Not a valid IP address"; return false; }
      if (key == "aesGroup" && (checkAddress[0] < 224 || checkAddress[0] > 239)) {
        errorMessage = "Use a multicast address (224.0.0.0 to 239.255.255.255)";
        return false;
      }
      break;
    }
    case KIND_COLOR:
      if (valueText.length() != 7 || valueText[0] != '#') { errorMessage = "Use a color like #2c8cff"; return false; }
      break;
    case KIND_TEXT:
    case KIND_SECRET:
      if ((long)valueText.length() > field.maximum) { errorMessage = "At most " + String(field.maximum) + " characters"; return false; }
      break;
  }

  if (key == "hostname") {
    for (size_t charIndex = 0; charIndex < valueText.length(); charIndex++) {
      char nameChar = valueText[charIndex];
      if (!isalnum((unsigned char)nameChar) && nameChar != '-') { errorMessage = "Letters, numbers and - only"; return false; }
    }
    settings.hostname = valueText;
  }
  else if (key == "useDhcp")          settings.staticIp = numberValue == 0;
  else if (key == "staticIp")         settings.ipAddress = valueText;
  else if (key == "staticSubnet")     settings.subnetMask = valueText;
  else if (key == "staticGateway")    settings.gatewayAddress = valueText;
  else if (key == "staticDns")        settings.dnsAddress = valueText;
  else if (key == "wifiSsid")         settings.wifiSsid = valueText;
  else if (key == "wifiPassword") {
    if (valueText.length() > 0 && valueText.length() < 8) { errorMessage = "8 to 63 characters"; return false; }
    settings.wifiPassword = submittedText;   // passwords keep their spaces
  }
  else if (key == "priority1")        settings.priorityLook[0] = numberValue;
  else if (key == "priority2")        settings.priorityLook[1] = numberValue;
  else if (key == "priority3")        settings.priorityLook[2] = numberValue;
  else if (key == "finalHoldMinutes") settings.finalHoldMinutes = numberValue;
  else if (key == "silenceDb")        settings.silenceDb = numberValue;
  else if (key == "silenceSeconds")   settings.silenceSeconds = numberValue;
  else if (key == "audioTimeoutMs")   settings.audioTimeoutMs = numberValue;
  else if (key == "aesGroup")         settings.aesGroup = valueText;
  else if (key == "aesPort")          settings.aesPort = numberValue;
  else if (key == "aesChannels")      settings.aesChannels = numberValue;
  else if (key == "spectrumGain")     settings.spectrumGain = numberValue;
  else if (key == "spectrumMirror")   settings.spectrumMirror = numberValue == 1;
  else if (key == "gameStyle")        settings.gameStyle = numberValue;
  else if (key == "eventSeconds")     settings.eventSeconds = numberValue;
  else if (key == "eyeColor")         settings.eyeColor = hexToRgb565(valueText);
  else if (key == "eyeStyle")         settings.eyeStyle = numberValue;
  else if (key == "flagWave")         settings.flagWave = numberValue == 1;
  else if (key == "followPeople")     settings.followPeople = numberValue == 1;
  else if (key == "radarMirror")      settings.radarMirror = numberValue == 1;
  else if (key == "panelSpacingMm")   settings.panelSpacingMm = numberValue;
  else if (key == "supplyMa")         settings.supplyMa = numberValue;
  else if (key == "slideshowOn")      settings.slideshowOn = numberValue == 1;
  else if (key == "slideSeconds")     settings.slideSeconds = numberValue;
  else if (key == "panelModel")       settings.panelModel = numberValue;
  else if (key == "panelScan")        settings.panelScan = numberValue;
  else if (key == "panelDriver")      settings.panelDriver = numberValue;
  else if (key == "panelDecoder")     settings.panelDecoder = numberValue;
  else if (key == "clockPhaseInvert") settings.clockPhaseInvert = numberValue == 1;
  else if (key == "brightness")       settings.brightness = numberValue;
  else if (key == "side")             settings.side = numberValue;
  return true;
}

static String settingsValuesJson(const FrameSettings& settings, bool includeSecrets) {
  String json = "{";
  for (size_t fieldIndex = 0; fieldIndex < SETTING_FIELD_COUNT; fieldIndex++) {
    const SettingField& field = SETTING_FIELDS[fieldIndex];
    if (field.kind == KIND_SECRET && !includeSecrets) continue;
    if (json.length() > 1) json += ",";
    json += "\"" + String(field.key) + "\":";
    String valueText = settingText(settings, field.key);
    if (field.kind == KIND_SWITCH) json += valueText == "1" ? "true" : "false";
    else if (field.kind == KIND_NUMBER) json += valueText;
    else json += "\"" + jsonEscape(valueText) + "\"";
  }
  return json + "}";
}

static void handleGetSettings() {
  const FrameSettings& settings = *activeSettings;
  String json = "{\"settings\":" + settingsValuesJson(settings, false);
  json += ",\"schema\":{";
  for (size_t fieldIndex = 0; fieldIndex < SETTING_FIELD_COUNT; fieldIndex++) {
    const SettingField& field = SETTING_FIELDS[fieldIndex];
    if (fieldIndex) json += ",";
    json += "\"" + String(field.key) + "\":{\"label\":\"" + String(field.label) + "\",\"min\":" + String(field.minimum) +
            ",\"max\":" + String(field.maximum) + ",\"reboot\":" + String(field.needsReboot ? "true" : "false") + "}";
  }
  json += "},\"meta\":{";
  json += "\"version\":\"" FIRMWARE_VERSION "\"";
  json += ",\"board\":\"" BOARD_NAME "\"";
  json += ",\"powerIdleWatts\":" + String(POWER_IDLE_WATTS, 2);
  json += ",\"hasEthernet\":" + String(NetLink::hasEthernetHardware() ? "true" : "false");
  json += ",\"wifiPasswordSet\":" + String(settings.wifiPassword.length() ? "true" : "false");
  json += ",\"defaultHostname\":\"" + String(settings.side == SIDE_LEFT ? HOSTNAME_LEFT : HOSTNAME_RIGHT) + "\"";
  json += ",\"defaultHostnames\":[\"" HOSTNAME_LEFT "\",\"" HOSTNAME_RIGHT "\"]";
  json += ",\"panelModels\":[";
  for (uint8_t modelIndex = 0; modelIndex < PANEL_MODEL_COUNT; modelIndex++) {
    if (modelIndex) json += ",";
    json += "{\"name\":\"" + String(PANEL_MODELS[modelIndex].name) + "\",\"width\":" + String(PANEL_MODELS[modelIndex].width) +
            ",\"height\":" + String(PANEL_MODELS[modelIndex].height) + ",\"scan\":" + String(PANEL_MODELS[modelIndex].scanDivider) +
            ",\"watts\":" + String(PANEL_MODELS[modelIndex].ratedWatts, 1) + "}";
  }
  json += "],\"panelDrivers\":[";
  for (uint8_t driverIndex = 0; driverIndex < PANEL_DRIVER_COUNT; driverIndex++) {
    if (driverIndex) json += ",";
    json += "\"" + String(PANEL_DRIVER_NAMES[driverIndex]) + "\"";
  }
  json += "],\"panelDecoders\":[";
  for (uint8_t decoderIndex = 0; decoderIndex < PANEL_DECODER_COUNT; decoderIndex++) {
    if (decoderIndex) json += ",";
    json += "\"" + String(PANEL_DECODER_NAMES[decoderIndex]) + "\"";
  }
  json += "]}}";
  addCorsHeader();
  webServer.sendHeader("Cache-Control", "no-store");
  webServer.send(200, "application/json", json);
}

static void handleSaveSettings() {
  FrameSettings& settings = *activeSettings;
  FrameSettings candidate = settings;
  String fieldErrors;

  // Older "mode" field (Q-SYS scripts written for v1.2 - v1.4): that look, by hand
  if (webServer.hasArg("mode")) App::setMode(constrain(webServer.arg("mode").toInt(), 0, MODE_COUNT - 1));
  for (size_t fieldIndex = 0; fieldIndex < SETTING_FIELD_COUNT; fieldIndex++) {
    const SettingField& field = SETTING_FIELDS[fieldIndex];
    if (!webServer.hasArg(field.key)) continue;
    String submittedText = webServer.arg(field.key);
    if (field.kind == KIND_SECRET && submittedText.length() == 0) continue;   // blank = keep the saved one
    String errorMessage;
    if (!parseSetting(field, candidate, submittedText, errorMessage)) {
      if (fieldErrors.length()) fieldErrors += ",";
      fieldErrors += "\"" + String(field.key) + "\":\"" + jsonEscape(errorMessage) + "\"";
    }
  }
  // Combinations
  if (candidate.staticIp) {
    IPAddress checkAddress;
    const char* requiredKeys[] = { "staticIp", "staticSubnet", "staticGateway" };
    const String requiredValues[] = { candidate.ipAddress, candidate.subnetMask, candidate.gatewayAddress };
    for (int requiredIndex = 0; requiredIndex < 3; requiredIndex++) {
      if (!checkAddress.fromString(requiredValues[requiredIndex]) && fieldErrors.indexOf(requiredKeys[requiredIndex]) < 0) {
        if (fieldErrors.length()) fieldErrors += ",";
        fieldErrors += "\"" + String(requiredKeys[requiredIndex]) + "\":\"Needed for a static address\"";
      }
    }
  }
  if (candidate.panelScan && !Panel::scanSupported(candidate.panelModel, candidate.panelScan)) {
    const PanelModel& model = PANEL_MODELS[candidate.panelModel];
    if (fieldErrors.length()) fieldErrors += ",";
    fieldErrors += "\"panelScan\":\"" + String(model.name) + " supports 1/" + String(model.height / 2) +
                   " or 1/" + String(model.height / 4) + "\"";
  }
  if (fieldErrors.length()) {
    addCorsHeader();
    webServer.send(400, "application/json", "{\"ok\":false,\"error\":\"Some settings are not valid\",\"fields\":{" + fieldErrors + "}}");
    return;
  }

  // In setup mode new WiFi details are tried at once instead of after a reboot
  bool wifiChanged = settings.wifiSsid != candidate.wifiSsid || settings.wifiPassword != candidate.wifiPassword;
  bool joinWithoutReboot = NetLink::setupAp() && wifiChanged && !candidate.wifiSsid.isEmpty();

  // Which changes only take effect after a reboot?
  String rebootKeys;
  for (size_t fieldIndex = 0; fieldIndex < SETTING_FIELD_COUNT; fieldIndex++) {
    const SettingField& field = SETTING_FIELDS[fieldIndex];
    if (!field.needsReboot) continue;
    if (joinWithoutReboot && (String(field.key) == "wifiSsid" || String(field.key) == "wifiPassword")) continue;
    if (settingText(settings, field.key) == settingText(candidate, field.key)) continue;
    if (rebootKeys.length()) rebootKeys += ",";
    rebootKeys += "\"" + String(field.label) + "\"";
  }

  Settings::tidyPriorities(candidate);
  settings = candidate;
  Settings::saveAll(settings);
  App::settingsChanged();
  bool joining = joinWithoutReboot && NetLink::joinNow(settings.wifiSsid, settings.wifiPassword);
  addCorsHeader();
  webServer.send(200, "application/json", "{\"ok\":true,\"rebootRequired\":" + String(rebootKeys.length() ? "true" : "false") +
                                          ",\"joining\":" + String(joining ? "true" : "false") +
                                          ",\"rebootKeys\":[" + rebootKeys + "]}");
}

// Settings backup, imported again from Tools (WiFi password left out)
static void handleExportSettings() {
  String fileName = String(hostnameForSide()) + "-settings.json";
  String json = "{\"product\":\"BD Eyes\",\"version\":\"" FIRMWARE_VERSION "\",\"board\":\"" BOARD_NAME "\",\"settings\":" +
                settingsValuesJson(*activeSettings, false) + "}";
  webServer.sendHeader("Content-Disposition", "attachment; filename=\"" + fileName + "\"");
  addCorsHeader();
  webServer.send(200, "application/json", json);
}

static void handleReboot() {
  sendJsonOk();
  restartAtMs = millis() + 600;
}

static void handleFactoryReset() {
  Settings::factoryReset();
  sendJsonOk();
  restartAtMs = millis() + 900;
}

// ---- Firmware upload (Tools): refused unless built for this board ----
const char FIRMWARE_BOARD_MARKER[] = BOARD_FIRMWARE_MARKER;
static size_t firmwareMarkerMatched = 0;
static bool   firmwareMarkerFound = false;
static String firmwareUploadError;

static void scanForBoardMarker(const uint8_t* chunk, size_t chunkLength) {
  const size_t markerLength = sizeof(FIRMWARE_BOARD_MARKER) - 1;
  for (size_t byteIndex = 0; byteIndex < chunkLength && !firmwareMarkerFound; byteIndex++) {
    const char receivedByte = (char)chunk[byteIndex];
    if (receivedByte == FIRMWARE_BOARD_MARKER[firmwareMarkerMatched]) {
      firmwareMarkerMatched++;
      if (firmwareMarkerMatched == markerLength) firmwareMarkerFound = true;
    } else {
      firmwareMarkerMatched = (receivedByte == FIRMWARE_BOARD_MARKER[0]) ? 1 : 0;
    }
  }
}

static void handleFirmwareUploadChunk() {
  HTTPUpload& upload = webServer.upload();
  switch (upload.status) {
    case UPLOAD_FILE_START:
      firmwareUploadError = "";
      firmwareMarkerMatched = 0;
      firmwareMarkerFound = false;
      if (esp_ota_get_next_update_partition(nullptr) == nullptr) {
        firmwareUploadError = "This partition table has no second app slot. Upload once over USB with the sketch's "
                              "partitions.csv (Tools > Partition Scheme: 16M Flash (3MB APP/9.9MB FATFS)).";
        return;
      }
      Serial.printf("[Firmware] Web upload: %s\n", upload.filename.c_str());
      Panel::showMessage("Firmware", "updating", "");
      if (!Update.begin(UPDATE_SIZE_UNKNOWN)) firmwareUploadError = Update.errorString();
      break;
    case UPLOAD_FILE_WRITE:
      if (firmwareUploadError.length()) return;
      scanForBoardMarker(upload.buf, upload.currentSize);
      if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
        firmwareUploadError = Update.errorString();
        Update.abort();
      }
      break;
    case UPLOAD_FILE_END:
      if (firmwareUploadError.length()) return;
      if (!firmwareMarkerFound) {
        // Never activated: the running firmware stays
        Update.abort();
        firmwareUploadError = "This firmware isn't BD Eyes for this board (" BOARD_NAME "). In the Arduino IDE pick "
                              "Tools > Board > " BOARD_IDE_NAME ", set CONTROLLER_BOARD in Config.h, then Sketch > Export Compiled Binary.";
        return;
      }
      if (!Update.end(true)) firmwareUploadError = Update.errorString();
      break;
    case UPLOAD_FILE_ABORTED:
      firmwareUploadError = "Upload aborted";
      Update.abort();
      break;
  }
}

static void handleFirmwareUploadDone() {
  if (firmwareUploadError.length()) {
    Serial.printf("[Firmware] Upload failed: %s\n", firmwareUploadError.c_str());
    Panel::showMessage("Firmware", "update failed", "");
    sendJsonError(500, firmwareUploadError);
    return;
  }
  Serial.println("[Firmware] Upload complete, restarting");
  Panel::showMessage("Firmware", "installed", "restarting");
  sendJsonOk();
  restartAtMs = millis() + 1500;
}

// ---- WiFi scan / forget ----
static bool scanTurnedWifiOn = false;

static void handleWifiScan() {
  addCorsHeader();
  if (webServer.hasArg("start")) {
    if (WiFi.getMode() == WIFI_OFF) { WiFi.mode(WIFI_STA); scanTurnedWifiOn = true; }
    WiFi.scanDelete();
    WiFi.scanNetworks(true);
    webServer.send(200, "application/json", "{\"scanning\":true,\"networks\":[]}");
    return;
  }
  int16_t networkCount = WiFi.scanComplete();
  if (networkCount == WIFI_SCAN_RUNNING) {
    webServer.send(200, "application/json", "{\"scanning\":true,\"networks\":[]}");
    return;
  }
  String json = "{\"scanning\":false,\"networks\":[";
  String listedNames = "\n";
  bool firstNetwork = true;
  for (int16_t networkIndex = 0; networkIndex < networkCount; networkIndex++) {
    String networkName = WiFi.SSID(networkIndex);
    if (networkName.isEmpty() || listedNames.indexOf("\n" + networkName + "\n") >= 0) continue;   // hidden / duplicate
    listedNames += networkName + "\n";
    if (!firstNetwork) json += ",";
    firstNetwork = false;
    json += "{\"ssid\":\"" + jsonEscape(networkName) + "\",\"rssi\":" + String(WiFi.RSSI(networkIndex)) +
            ",\"secure\":" + String(WiFi.encryptionType(networkIndex) == WIFI_AUTH_OPEN ? "false" : "true") + "}";
  }
  json += "]}";
  WiFi.scanDelete();
  if (scanTurnedWifiOn && NetLink::usingEthernet()) WiFi.mode(WIFI_OFF);
  scanTurnedWifiOn = false;
  webServer.send(200, "application/json", json);
}

static void handleWifiForget() {
  activeSettings->wifiSsid = "";
  activeSettings->wifiPassword = "";
  Settings::saveWifi("", "");
  sendJsonOk();
  restartAtMs = millis() + 900;
}

// Q-SYS game data. GET or POST, any subset of fields, e.g.
// /api/game?home=KC&homeName=Kansas City Chiefs&homeRecord=9-3
//           &away=LAR&awayName=Los Angeles Rams&awayRecord=7-5
//           &possession=home&status=live&statusText=Q2 8:42  2nd & 7
// status: pregame, live, redzone, touchdown, score, final (or none).
// Moving into touchdown or score plays that animation for eventTeam, or
// for the team with possession when eventTeam is not given.
// finalAgo=seconds since the game went Final (so a restarted board keeps the right hold time).
// show=1 switches to the Scoreboard, show=0 goes back to the look before it.

static uint8_t parseGameStatus(String statusText) {
  statusText.toLowerCase();
  statusText.replace(" ", "");
  statusText.replace("_", "");
  statusText.replace("-", "");
  if (statusText == "pre" || statusText == "pregame" || statusText == "1") return GAME_PRE;
  if (statusText == "live" || statusText == "gamelive" || statusText == "in" || statusText == "2") return GAME_LIVE;
  if (statusText == "final" || statusText == "post" || statusText == "3") return GAME_FINAL;
  if (statusText == "redzone" || statusText == "4") return GAME_RED_ZONE;
  if (statusText == "touchdown" || statusText == "td" || statusText == "5") return GAME_TOUCHDOWN;
  if (statusText == "score" || statusText == "6") return GAME_SCORE;
  return GAME_NONE;
}

// Colours sent by Q-SYS win over the ESPN list until that team changes
static bool homeColorFromQsys = false;
static bool awayColorFromQsys = false;

// Team name and colour from the ESPN list when Q-SYS doesn't send them
static void fillTeamFromList(GameState& gameState, bool homeSide, bool fillName) {
  String teamCode = fixedText(homeSide ? gameState.homeTeam : gameState.awayTeam, sizeof(gameState.homeTeam));
  const TeamEntry* team = TeamInfo::find(teamCode);
  if (fillName) {
    copyText(homeSide ? gameState.homeName : gameState.awayName, sizeof(gameState.homeName), team ? String(team->name) : String());
  }
  bool colorFromQsys = homeSide ? homeColorFromQsys : awayColorFromQsys;
  if (!colorFromQsys) {
    uint16_t teamColor = team ? TeamInfo::displayColor565(*team) : 0;
    if (homeSide) gameState.homeColor = teamColor; else gameState.awayColor = teamColor;
  }
}

static void handleGame() {
  GameState& gameState = App::game();
  String oldHome = fixedText(gameState.homeTeam, sizeof(gameState.homeTeam));
  String oldAway = fixedText(gameState.awayTeam, sizeof(gameState.awayTeam));
  if (webServer.hasArg("away"))       copyText(gameState.awayTeam, sizeof(gameState.awayTeam), cleanTeam(webServer.arg("away")));
  if (webServer.hasArg("home"))       copyText(gameState.homeTeam, sizeof(gameState.homeTeam), cleanTeam(webServer.arg("home")));
  bool homeChanged = fixedText(gameState.homeTeam, sizeof(gameState.homeTeam)) != oldHome;
  bool awayChanged = fixedText(gameState.awayTeam, sizeof(gameState.awayTeam)) != oldAway;
  if (homeChanged) homeColorFromQsys = false;
  if (awayChanged) awayColorFromQsys = false;
  if (webServer.hasArg("awayName"))   copyText(gameState.awayName, sizeof(gameState.awayName), webServer.arg("awayName"));
  if (webServer.hasArg("homeName"))   copyText(gameState.homeName, sizeof(gameState.homeName), webServer.arg("homeName"));
  if (webServer.hasArg("awayRecord")) copyText(gameState.awayRecord, sizeof(gameState.awayRecord), webServer.arg("awayRecord"));
  if (webServer.hasArg("homeRecord")) copyText(gameState.homeRecord, sizeof(gameState.homeRecord), webServer.arg("homeRecord"));
  if (webServer.hasArg("statusText")) copyText(gameState.statusText, sizeof(gameState.statusText), webServer.arg("statusText"));
  for (uint8_t sideIndex = 0; sideIndex < 2; sideIndex++) {
    bool homeSide = sideIndex == 0;
    const char* colorArgument = homeSide ? "homeColor" : "awayColor";
    if (webServer.hasArg(colorArgument)) {
      bool validColor = false;
      uint16_t sentColor = TeamInfo::hexToColor565(webServer.arg(colorArgument), validColor);
      if (homeSide) { homeColorFromQsys = validColor; if (validColor) gameState.homeColor = sentColor; }
      else          { awayColorFromQsys = validColor; if (validColor) gameState.awayColor = sentColor; }
    }
    bool teamChanged = homeSide ? homeChanged : awayChanged;
    bool nameSent = webServer.hasArg(homeSide ? "homeName" : "awayName");
    if (teamChanged || (homeSide ? !homeColorFromQsys && !gameState.homeColor : !awayColorFromQsys && !gameState.awayColor)) {
      fillTeamFromList(gameState, homeSide, teamChanged && !nameSent);
    }
  }
  if (webServer.hasArg("awayScore"))  gameState.awayScore = constrain(webServer.arg("awayScore").toInt(), 0, 255);
  if (webServer.hasArg("homeScore"))  gameState.homeScore = constrain(webServer.arg("homeScore").toInt(), 0, 255);
  if (webServer.hasArg("period"))     copyText(gameState.period, sizeof(gameState.period), webServer.arg("period"));
  if (webServer.hasArg("clock"))      copyText(gameState.clock, sizeof(gameState.clock), webServer.arg("clock"));
  if (webServer.hasArg("possession")) {
    String possessionText = webServer.arg("possession");
    possessionText.toLowerCase();
    gameState.possession = possessionText == "away" || possessionText == "1" ? 1
                         : possessionText == "home" || possessionText == "2" ? 2 : 0;
  }

  bool eventStarted = false;
  if (webServer.hasArg("event")) {
    copyText(gameState.eventName, sizeof(gameState.eventName), cleanName(webServer.arg("event")));
    copyText(gameState.eventTeam, sizeof(gameState.eventTeam), cleanTeam(webServer.arg("eventTeam")));
    gameState.eventCounter++;
    eventStarted = true;
  }

  String statusArgument = webServer.hasArg("status") ? webServer.arg("status")
                        : webServer.hasArg("phase")  ? webServer.arg("phase") : String();
  if (!statusArgument.isEmpty()) {
    uint8_t newStatus = parseGameStatus(statusArgument);
    bool scoringStatus = newStatus == GAME_TOUCHDOWN || newStatus == GAME_SCORE;
    if (scoringStatus && newStatus != gameState.phase && !eventStarted) {
      String scoringTeam = webServer.hasArg("eventTeam") ? cleanTeam(webServer.arg("eventTeam"))
                         : gameState.possession == 2 ? String(gameState.homeTeam)
                         : gameState.possession == 1 ? String(gameState.awayTeam) : String();
      copyText(gameState.eventName, sizeof(gameState.eventName), newStatus == GAME_TOUCHDOWN ? "touchdown" : "score");
      copyText(gameState.eventTeam, sizeof(gameState.eventTeam), scoringTeam);
      gameState.eventCounter++;
    }
    gameState.phase = newStatus;
  }
  // finalAgo = seconds since the game went Final (Q-SYS plugin 1.5.1 and later)
  if (webServer.hasArg("finalAgo") && gameState.phase == GAME_FINAL) {
    long finalAgoSeconds = webServer.arg("finalAgo").toInt();
    App::setFinalAge(finalAgoSeconds < 0 ? 0 : (uint32_t)finalAgoSeconds);
  }

  // Older Q-SYS scripts: show=1 puts the Scoreboard up by hand, show=0 hands back to the priority list
  if (webServer.hasArg("show")) {
    bool showScoreboard = webServer.arg("show") == "1" || webServer.arg("show") == "on";
    if (showScoreboard) App::setMode(MODE_GAME);
    else if (App::manualLook() == MODE_GAME) App::setMode(LOOK_NONE);
  }
  sendJsonOk();
}

// ESPN team list (codes, names, colours) kept on this board
static void handleTeams() {
  addCorsHeader();
  webServer.send(200, "application/json", TeamInfo::listJson());
}

static void handleTeamsRefresh() {
  addCorsHeader();
  if (!NetLink::connected() || NetLink::setupAp()) {
    webServer.send(200, "application/json", "{\"ok\":false,\"error\":\"no internet connection\"}");
    return;
  }
  String resultMessage;
  bool refreshed = TeamInfo::refreshFromEspn(resultMessage);
  if (refreshed) {
    // new colours / names for the teams on the scoreboard now
    GameState& gameState = App::game();
    fillTeamFromList(gameState, true, gameState.homeName[0] == 0);
    fillTeamFromList(gameState, false, gameState.awayName[0] == 0);
  }
  webServer.send(200, "application/json",
                 String("{\"ok\":") + (refreshed ? "true" : "false") + ",\"" + (refreshed ? "message" : "error") +
                 "\":\"" + jsonEscape(resultMessage) + "\",\"count\":" + String(TeamInfo::teamCount()) + "}");
}

// mode = 0 Images, 1 Eyes, 2 RTA Spectrum, 3 Scoreboard, 4 Flag (by hand), or "auto" / -1 = priority list
static void handleMode() {
  String modeText = webServer.arg("mode");
  long modeNumber = modeText.toInt();
  if (modeText == "auto" || modeNumber < 0 || modeNumber >= MODE_COUNT) App::setMode(LOOK_NONE);
  else App::setMode((uint8_t)modeNumber);
  sendJsonOk();
}

static void handleShow() {
  App::showImage(webServer.arg("name"));
  sendJsonOk();
}

static void handleNext() {
  App::nextImage();
  sendJsonOk();
}

static void handleTestPattern() {
  App::showTestPattern();
  sendJsonOk();
}

static String pathFor(bool isLogo, const String& rawName) {
  String fileName = isLogo ? cleanTeam(rawName) : cleanName(rawName);
  if (fileName.isEmpty()) return "";
  return String(isLogo ? LOGO_FOLDER : IMAGE_FOLDER) + "/" + fileName + ".tti";
}

static void handleFile() {
  String fullPath = pathFor(webServer.arg("kind") == "logo", webServer.arg("name"));
  File imageEntry = fullPath.isEmpty() ? File() : LittleFS.open(fullPath, "r");
  if (!imageEntry) { sendJsonError(404, "Not found"); return; }
  addCorsHeader();
  webServer.sendHeader("Cache-Control", "no-store");
  webServer.streamFile(imageEntry, "application/octet-stream");
  imageEntry.close();
}

static void handleDelete() {
  String fullPath = pathFor(webServer.arg("kind") == "logo", webServer.arg("name"));
  if (fullPath.isEmpty() || !LittleFS.exists(fullPath)) { sendJsonError(404, "Not found"); return; }
  App::images().closeCurrent();
  LittleFS.remove(fullPath);
  App::images().rescan();
  if (webServer.arg("kind") == "logo") GameMode::logosChanged();
  sendJsonOk();
}

// Upload: the browser sends a finished .tti (multipart).
// ?name=... &kind=logo for a 48x48 team logo (name = team code)
static void handleUploadData() {
  HTTPUpload& upload = webServer.upload();
  if (upload.status == UPLOAD_FILE_START) {
    uploadError = "";
    uploadIsLogo = webServer.arg("kind") == "logo";
    uploadTargetName = pathFor(uploadIsLogo, webServer.hasArg("name") ? webServer.arg("name") : upload.filename);
    if (uploadTargetName.isEmpty()) uploadError = "Missing name";
    LittleFS.remove(UPLOAD_TEMP_PATH);
    uploadFile = LittleFS.open(UPLOAD_TEMP_PATH, "w");
    if (!uploadFile) uploadError = "Cannot create file (storage full?)";
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (uploadFile && uploadError.isEmpty() &&
        uploadFile.write(upload.buf, upload.currentSize) != upload.currentSize) {
      uploadError = "Write failed (storage full?)";
    }
  } else if (upload.status == UPLOAD_FILE_END) {
    if (uploadFile) uploadFile.close();
  } else if (upload.status == UPLOAD_FILE_ABORTED) {
    if (uploadFile) uploadFile.close();
    LittleFS.remove(UPLOAD_TEMP_PATH);
    uploadError = "Upload aborted";
  }
}

static void handleUploadDone() {
  if (!uploadError.isEmpty()) {
    LittleFS.remove(UPLOAD_TEMP_PATH);
    sendJsonError(500, uploadError);
    return;
  }
  uint16_t wantedWidth  = uploadIsLogo ? Panel::logoSize() : Panel::width();
  uint16_t wantedHeight = uploadIsLogo ? Panel::logoSize() : Panel::height();

  File checkFile = LittleFS.open(UPLOAD_TEMP_PATH, "r");
  TtiFileHeader fileHeader;
  bool fileValid = checkFile &&
      checkFile.read((uint8_t*)&fileHeader, sizeof(fileHeader)) == sizeof(fileHeader) &&
      memcmp(fileHeader.magic, TTI_MAGIC, 4) == 0 &&
      fileHeader.width == wantedWidth && fileHeader.height == wantedHeight &&
      fileHeader.frameCount >= 1 && fileHeader.frameCount <= MAX_FRAMES_PER_IMAGE &&
      checkFile.size() == sizeof(TtiFileHeader) +
          (uint32_t)fileHeader.frameCount * ttiFrameStride(fileHeader.width, fileHeader.height);
  if (checkFile) checkFile.close();
  if (!fileValid) {
    LittleFS.remove(UPLOAD_TEMP_PATH);
    sendJsonError(400, "Not a valid image for this size");
    return;
  }

  App::images().closeCurrent();
  LittleFS.remove(uploadTargetName);
  LittleFS.rename(UPLOAD_TEMP_PATH, uploadTargetName);
  App::images().rescan();
  if (uploadIsLogo) GameMode::logosChanged();
  String savedName = uploadTargetName.substring(uploadTargetName.lastIndexOf('/') + 1);
  if (!uploadIsLogo && !App::followingLeader()) App::showImage(savedName);
  addCorsHeader();
  webServer.send(200, "application/json", "{\"ok\":true,\"name\":\"" + jsonEscape(savedName) + "\"}");
}

static void handleNotFound() {
  if (NetLink::setupAp()) {
    webServer.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/", true);
    webServer.send(302, "text/plain", "");
    return;
  }
  webServer.send(404, "text/plain", "Not found");
}

// ---------------------------------------------------------------------
//  Public
// ---------------------------------------------------------------------
String WebPortal::begin(FrameSettings& settings) {
  activeSettings = &settings;
  NetLink::begin(settings, hostnameForSide(), setupNetworkName().c_str());

  webServer.on("/", HTTP_GET, handleRoot);
  webServer.on("/api/status", HTTP_GET, handleStatus);
  webServer.on("/api/live", HTTP_GET, handleLive);
  webServer.on("/api/radar", HTTP_GET, handleRadar);
  webServer.on("/api/settings", HTTP_GET, handleGetSettings);
  webServer.on("/api/settings", HTTP_POST, handleSaveSettings);
  webServer.on("/api/export", HTTP_GET, handleExportSettings);
  webServer.on("/api/reboot", HTTP_POST, handleReboot);
  webServer.on("/api/restart", HTTP_POST, handleReboot);          // older name
  webServer.on("/api/factory-reset", HTTP_POST, handleFactoryReset);
  webServer.on("/api/firmware", HTTP_POST, handleFirmwareUploadDone, handleFirmwareUploadChunk);
  webServer.on("/api/wifi/scan", HTTP_GET, handleWifiScan);
  webServer.on("/api/wifi/forget", HTTP_POST, handleWifiForget);
  webServer.on("/api/mode", HTTP_POST, handleMode);
  webServer.on("/api/game", HTTP_GET, handleGame);
  webServer.on("/api/game", HTTP_POST, handleGame);
  webServer.on("/api/teams", HTTP_GET, handleTeams);
  webServer.on("/api/teams/refresh", HTTP_POST, handleTeamsRefresh);
  webServer.on("/api/show", HTTP_POST, handleShow);
  webServer.on("/api/next", HTTP_POST, handleNext);
  webServer.on("/api/test", HTTP_POST, handleTestPattern);
  webServer.on("/api/file", HTTP_GET, handleFile);
  webServer.on("/api/delete", HTTP_POST, handleDelete);
  webServer.on("/api/upload", HTTP_POST, handleUploadDone, handleUploadData);
  webServer.onNotFound(handleNotFound);
  webServer.begin();
  return NetLink::localIp().toString();
}

void WebPortal::handle() {
  NetLink::handle();
  webServer.handleClient();
  if (restartAtMs && (int32_t)(millis() - restartAtMs) >= 0) ESP.restart();
}

bool WebPortal::inSetupMode() { return NetLink::setupAp(); }

String WebPortal::hostLabel() {
  return NetLink::setupAp() ? setupNetworkName() : String(hostnameForSide());
}
