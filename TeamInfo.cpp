// =====================================================================
//  BD Eyes - TeamInfo.cpp
// =====================================================================
#include "TeamInfo.h"
#include "Config.h"
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>

static const char* TEAMS_URL  = "https://site.api.espn.com/apis/site/v2/sports/football/nfl/teams";
static const char* TEAMS_FILE = "/teams.json";
static const char* DOWNLOAD_FILE = "/espn_teams.tmp";   // ESPN's full answer, while it is read
static const uint32_t DOWNLOAD_STALL_MS = 10000;        // give up when no data comes for this long
static const uint8_t MAX_TEAMS = 40;

static TeamEntry teamTable[MAX_TEAMS];
static uint8_t   teamTotal = 0;

static void copyField(char* destination, size_t destinationSize, const char* text) {
  memset(destination, 0, destinationSize);
  if (text) strncpy(destination, text, destinationSize - 1);
}

// Reads the small saved file: {"teams":[{"code":"KC","name":"...","color":"e31837","alt":"ffb612"},...]}
static void loadSavedTeams() {
  teamTotal = 0;
  File teamsFile = LittleFS.open(TEAMS_FILE, "r");
  if (!teamsFile) return;
  JsonDocument savedDocument;
  DeserializationError parseError = deserializeJson(savedDocument, teamsFile);
  teamsFile.close();
  if (parseError) {
    Serial.printf("[Teams] %s unreadable: %s\n", TEAMS_FILE, parseError.c_str());
    return;
  }
  for (JsonObject savedTeam : savedDocument["teams"].as<JsonArray>()) {
    if (teamTotal >= MAX_TEAMS) break;
    TeamEntry& team = teamTable[teamTotal++];
    copyField(team.code, sizeof(team.code), savedTeam["code"]);
    copyField(team.name, sizeof(team.name), savedTeam["name"]);
    copyField(team.colorHex, sizeof(team.colorHex), savedTeam["color"]);
    copyField(team.alternateHex, sizeof(team.alternateHex), savedTeam["alt"]);
  }
  Serial.printf("[Teams] %u teams loaded\n", teamTotal);
}

void TeamInfo::begin() {
  loadSavedTeams();
}

bool TeamInfo::refreshFromEspn(String& message) {
  NetworkClientSecure secureClient;
  secureClient.setInsecure();          // public, read-only data: no certificate bundle needed
  HTTPClient httpClient;
  httpClient.setTimeout(15000);
  httpClient.useHTTP10(true);          // plain (not chunked) body with a Content-Length
  if (!httpClient.begin(secureClient, TEAMS_URL)) {
    message = "could not start the ESPN request";
    return false;
  }
  int httpStatus = httpClient.GET();
  if (httpStatus != HTTP_CODE_OK) {
    message = "ESPN answered " + String(httpStatus) + (httpStatus < 0 ? " (" + httpClient.errorToString(httpStatus) + ")" : "");
    httpClient.end();
    return false;
  }

  // Download the whole answer (~150 KB) to a file first. Parsing straight off
  // the TLS connection gives up at the first 1 s gap in the data, which a
  // download this size can have ("IncompleteInput").
  int expectedBytes = httpClient.getSize();            // -1 when ESPN doesn't say
  File downloadFile = LittleFS.open(DOWNLOAD_FILE, "w");
  if (!downloadFile) {
    httpClient.end();
    message = "could not open " + String(DOWNLOAD_FILE);
    return false;
  }
  NetworkClient* responseStream = httpClient.getStreamPtr();
  static uint8_t chunkBuffer[1460];
  size_t receivedBytes = 0;
  uint32_t lastDataMs = millis();
  while (expectedBytes < 0 || (int)receivedBytes < expectedBytes) {
    size_t waitingBytes = responseStream->available();
    if (waitingBytes) {
      int readCount = responseStream->read(chunkBuffer, waitingBytes < sizeof(chunkBuffer) ? waitingBytes : sizeof(chunkBuffer));
      if (readCount > 0) {
        downloadFile.write(chunkBuffer, readCount);
        receivedBytes += readCount;
        lastDataMs = millis();
      }
    } else {
      if (!responseStream->connected()) break;          // ESPN closed the connection: done
      if (millis() - lastDataMs > DOWNLOAD_STALL_MS) break;
      delay(2);
    }
  }
  downloadFile.close();
  httpClient.end();
  Serial.printf("[Teams] Downloaded %u bytes (ESPN said %d)\n", (unsigned)receivedBytes, expectedBytes);
  if (receivedBytes == 0 || (expectedBytes > 0 && (int)receivedBytes < expectedBytes)) {
    LittleFS.remove(DOWNLOAD_FILE);
    message = "download from ESPN cut short at " + String(receivedBytes) + " of " +
              (expectedBytes > 0 ? String(expectedBytes) : String("?")) + " bytes";
    return false;
  }

  // Keep only the four fields per team; the rest (links, logo lists) is skipped while parsing
  JsonDocument fieldFilter;
  JsonObject teamFilter = fieldFilter["sports"][0]["leagues"][0]["teams"][0]["team"].to<JsonObject>();
  teamFilter["abbreviation"] = true;
  teamFilter["displayName"] = true;
  teamFilter["color"] = true;
  teamFilter["alternateColor"] = true;

  JsonDocument espnDocument;
  File savedDownload = LittleFS.open(DOWNLOAD_FILE, "r");
  // ESPN's answer nests deeper than ArduinoJson's default limit of 10 (each
  // team's links -> rel lists); the filter skips those parts, but the parser
  // still counts their depth, so allow more
  DeserializationError parseError = deserializeJson(espnDocument, savedDownload,
                                                    DeserializationOption::Filter(fieldFilter),
                                                    DeserializationOption::NestingLimit(24));
  savedDownload.close();
  LittleFS.remove(DOWNLOAD_FILE);
  if (parseError) {
    message = String("could not read ESPN's answer (") + String(receivedBytes) + " bytes): " + parseError.c_str();
    return false;
  }

  JsonDocument savedDocument;
  JsonArray savedTeams = savedDocument["teams"].to<JsonArray>();
  for (JsonObject teamWrapper : espnDocument["sports"][0]["leagues"][0]["teams"].as<JsonArray>()) {
    JsonObject espnTeam = teamWrapper["team"];
    const char* teamCode = espnTeam["abbreviation"];
    if (!teamCode || !*teamCode) continue;
    JsonObject savedTeam = savedTeams.add<JsonObject>();
    savedTeam["code"]  = teamCode;
    savedTeam["name"]  = espnTeam["displayName"] | "";
    savedTeam["color"] = espnTeam["color"] | "";
    savedTeam["alt"]   = espnTeam["alternateColor"] | "";
  }
  if (savedTeams.size() == 0) {
    message = "ESPN's answer had no teams";
    return false;
  }

  File teamsFile = LittleFS.open(TEAMS_FILE, "w");
  if (!teamsFile) {
    message = "could not save " + String(TEAMS_FILE);
    return false;
  }
  serializeJson(savedDocument, teamsFile);
  teamsFile.close();
  loadSavedTeams();
  message = String(teamTotal) + " teams from ESPN";
  return true;
}

const TeamEntry* TeamInfo::find(const String& teamCode) {
  if (teamCode.isEmpty()) return nullptr;
  for (uint8_t teamIndex = 0; teamIndex < teamTotal; teamIndex++) {
    if (teamCode.equalsIgnoreCase(teamTable[teamIndex].code)) return &teamTable[teamIndex];
  }
  return nullptr;
}

uint16_t TeamInfo::teamCount() { return teamTotal; }

String TeamInfo::listJson() {
  JsonDocument listDocument;
  listDocument["count"] = teamTotal;
  JsonArray listTeams = listDocument["teams"].to<JsonArray>();
  for (uint8_t teamIndex = 0; teamIndex < teamTotal; teamIndex++) {
    const TeamEntry& team = teamTable[teamIndex];
    JsonObject listTeam = listTeams.add<JsonObject>();
    listTeam["code"] = team.code;
    listTeam["name"] = team.name;
    listTeam["color"] = team.colorHex;
    listTeam["alternateColor"] = team.alternateHex;
    char displayHex[8];
    uint16_t displayColor = displayColor565(team);
    snprintf(displayHex, sizeof(displayHex), "%02x%02x%02x",
             ((displayColor >> 11) & 0x1F) << 3, ((displayColor >> 5) & 0x3F) << 2, (displayColor & 0x1F) << 3);
    listTeam["displayColor"] = displayHex;
  }
  String jsonText;
  serializeJson(listDocument, jsonText);
  return jsonText;
}

static bool parseHexColor(const char* hexText, uint8_t& red, uint8_t& green, uint8_t& blue) {
  if (!hexText) return false;
  if (*hexText == '#') hexText++;
  if (strlen(hexText) != 6) return false;
  for (int charIndex = 0; charIndex < 6; charIndex++) if (!isxdigit((unsigned char)hexText[charIndex])) return false;
  uint32_t colorValue = strtoul(hexText, nullptr, 16);
  red = (colorValue >> 16) & 0xFF;
  green = (colorValue >> 8) & 0xFF;
  blue = colorValue & 0xFF;
  return true;
}

static uint16_t packColor565(uint8_t red, uint8_t green, uint8_t blue) {
  return ((red & 0xF8) << 8) | ((green & 0xFC) << 3) | (blue >> 3);
}

// Perceived brightness 0..255
static uint8_t brightnessOf(uint8_t red, uint8_t green, uint8_t blue) {
  return (uint8_t)((red * 299u + green * 587u + blue * 114u) / 1000u);
}

uint16_t TeamInfo::displayColor565(const TeamEntry& team) {
  static const uint8_t DARK_LIMIT = 70;
  uint8_t mainRed = 0, mainGreen = 0, mainBlue = 0, altRed = 0, altGreen = 0, altBlue = 0;
  bool hasMain = parseHexColor(team.colorHex, mainRed, mainGreen, mainBlue);
  bool hasAlternate = parseHexColor(team.alternateHex, altRed, altGreen, altBlue);
  if (hasMain && brightnessOf(mainRed, mainGreen, mainBlue) >= DARK_LIMIT) return packColor565(mainRed, mainGreen, mainBlue);
  if (hasAlternate && brightnessOf(altRed, altGreen, altBlue) >= DARK_LIMIT) return packColor565(altRed, altGreen, altBlue);
  if (!hasMain) return packColor565(255, 176, 32);   // gold, like the rest of the scoreboard
  // Both dark: scale the main colour up until it is bright enough
  uint8_t brightest = max(mainRed, max(mainGreen, mainBlue));
  if (brightest == 0) return packColor565(200, 200, 200);
  float scale = 200.0f / brightest;
  return packColor565((uint8_t)min(255.0f, mainRed * scale), (uint8_t)min(255.0f, mainGreen * scale),
                      (uint8_t)min(255.0f, mainBlue * scale));
}

uint16_t TeamInfo::hexToColor565(const String& hexText, bool& valid) {
  uint8_t red = 0, green = 0, blue = 0;
  valid = parseHexColor(hexText.c_str(), red, green, blue);
  return valid ? packColor565(red, green, blue) : 0;
}
