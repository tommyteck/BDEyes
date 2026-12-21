// =====================================================================
//  BD Eyes - GameMode.cpp
// =====================================================================
#include "GameMode.h"
#include "Config.h"
#include "Panel.h"
#include <LittleFS.h>

static const uint32_t REDRAW_INTERVAL_MS = 40;

static inline bool timeReached(uint32_t nowMs, uint32_t targetMs) {
  return (int32_t)(nowMs - targetMs) >= 0;
}

static String fixedText(const char* text, size_t maxLength) {
  char safeCopy[40];
  size_t copyLength = strnlen(text, maxLength);
  if (copyLength > sizeof(safeCopy) - 1) copyLength = sizeof(safeCopy) - 1;
  memcpy(safeCopy, text, copyLength);
  safeCopy[copyLength] = 0;
  return String(safeCopy);
}

static uint32_t hashBytes(const void* data, size_t length) {
  const uint8_t* bytePointer = (const uint8_t*)data;
  uint32_t hashValue = 2166136261u;
  for (size_t byteIndex = 0; byteIndex < length; byteIndex++) {
    hashValue = (hashValue ^ bytePointer[byteIndex]) * 16777619u;
  }
  return hashValue;
}

// Set by the web server when a logo file changes; read by the drawing loop
static volatile bool logoFilesChanged = false;

void GameMode::logosChanged() { logoFilesChanged = true; }

bool GameMode::logoExists(const String& teamCode) {
  return LittleFS.exists(String(LOGO_FOLDER) + "/" + teamCode + ".tti");
}

void GameMode::enter() {
  loadedTeam = "";
  lastStateHash = 0;
  eventActive = false;
  eventCounterKnown = false;   // don't replay an old event on mode entry
  if (logoClip.isOpen()) logoClip.restart();
}

void GameMode::loadTeamLogo(const String& teamCode) {
  // Same team as before: nothing to do, unless a logo was uploaded since
  // (e.g. ESPN Refresh while the Scoreboard shows the team code in place of a missing logo)
  if (teamCode == loadedTeam && !logoFilesChanged) return;
  logoFilesChanged = false;
  loadedTeam = teamCode;
  lastStateHash = 0;   // redraw with the new logo
  logoClip.close();
  logoMissing = teamCode.isEmpty() ||
      !logoClip.open(String(LOGO_FOLDER) + "/" + teamCode + ".tti", Panel::logoSize(), Panel::logoSize());
  if (!logoMissing) logoClip.advance(millis());
}

void GameMode::startEvent(const GameState& gameState, uint32_t nowMs) {
  String eventName = fixedText(gameState.eventName, sizeof(gameState.eventName));
  eventName.toLowerCase();
  eventTeam = fixedText(gameState.eventTeam, sizeof(gameState.eventTeam));
  eventActive = true;
  eventIsFlash = true;

  String teamSpecific = String(IMAGE_FOLDER) + "/" + eventName + "_" + eventTeam + ".tti";
  String generic      = String(IMAGE_FOLDER) + "/" + eventName + ".tti";
  if (eventClip.open(teamSpecific, Panel::width(), Panel::height()) ||
      eventClip.open(generic, Panel::width(), Panel::height())) {
    eventIsFlash = false;
  }
  Serial.printf("[Game] Event %s by %s (%s)\n", eventName.c_str(), eventTeam.c_str(),
                eventIsFlash ? "logo flash" : eventClip.path().c_str());
}

void GameMode::update(const GameState& gameState, const FrameSettings& settings, uint8_t side) {
  uint32_t nowMs = millis();

  // New scoring event?
  if (!eventCounterKnown) {
    lastEventCounter = gameState.eventCounter;
    eventCounterKnown = true;
  } else if (gameState.eventCounter != lastEventCounter) {
    lastEventCounter = gameState.eventCounter;
    startEvent(gameState, nowMs);
    eventEndsMs = nowMs + (uint32_t)settings.eventSeconds * 1000UL;
  }

  if (eventActive && timeReached(nowMs, eventEndsMs)) {
    eventActive = false;
    eventClip.close();
    lastStateHash = 0;            // force a redraw of the scoreboard
    if (logoClip.isOpen()) logoClip.restart();
  }

  if (eventActive && !eventIsFlash) {
    if (eventClip.advance(nowMs)) {
      Panel::blit(eventClip.pixels(), eventClip.width(), eventClip.height(), 0, 0);
      Panel::show();
    }
    return;
  }

  if (nowMs - lastDrawMs < REDRAW_INTERVAL_MS) return;
  lastDrawMs = nowMs;
  drawScoreboard(gameState, settings.gameStyle, side, nowMs);
}

// Text that is wider than its area scrolls; everything else is centred.
static const uint32_t SCROLL_STEP_MS = 60;     // one pixel per step
static const int      SCROLL_GAP     = 16;     // blank pixels between repeats

static int scrollOffset(int textWidth, int areaWidth, uint32_t nowMs) {
  if (textWidth <= areaWidth) return 0;
  return (int)((nowMs / SCROLL_STEP_MS) % (uint32_t)(textWidth + SCROLL_GAP));
}

// Draw text across [areaLeft, areaLeft + areaWidth): centred if it fits,
// otherwise scrolling. Callers draw anything beside the area afterwards,
// which covers text that scrolls past the area's edges.
static void drawFittedText(const String& text, int areaLeft, int areaWidth, int topY,
                           bool smallFont, uint8_t size, uint16_t color, uint32_t nowMs) {
  if (text.isEmpty()) return;
  int textWidth = smallFont ? Panel::smallTextWidth(text) : Panel::textWidth(text, size);
  int offset = scrollOffset(textWidth, areaWidth, nowMs);
  if (offset == 0 && textWidth <= areaWidth) {
    int leftX = areaLeft + (areaWidth - textWidth) / 2;
    if (smallFont) Panel::drawSmallText(text, leftX, topY, color);
    else Panel::drawText(text, leftX, topY, size, color);
    return;
  }
  for (int repeatLeft = areaLeft - offset; repeatLeft < areaLeft + areaWidth; repeatLeft += textWidth + SCROLL_GAP) {
    if (smallFont) Panel::drawSmallText(text, repeatLeft, topY, color);
    else Panel::drawText(text, repeatLeft, topY, size, color);
  }
}

static bool textScrolls(const String& text, int areaWidth, bool smallFont, uint8_t size) {
  int textWidth = smallFont ? Panel::smallTextWidth(text) : Panel::textWidth(text, size);
  return textWidth > areaWidth;
}

// One line of the info block beside the logo
struct InfoLine {
  String  text;
  String  secondText;          // drawn after text in another colour (record)
  bool    smallFont = false;
  uint8_t size = 1;
  uint8_t colorIndex = 0;      // 0 white, 1 gold, 2 dim
  uint8_t secondColorIndex = 1;
};

static int infoLineHeight(const InfoLine& infoLine) {
  return infoLine.smallFont ? 5 : 7 * infoLine.size;
}

static int infoBlockHeight(const InfoLine* infoLines, uint8_t lineCount) {
  int blockHeight = 0;
  for (uint8_t lineIndex = 0; lineIndex < lineCount; lineIndex++) {
    blockHeight += infoLineHeight(infoLines[lineIndex]) + (lineIndex ? 2 : 0);
  }
  return blockHeight;
}

static InfoLine makeLine(const String& text, uint8_t size, uint8_t colorIndex, bool smallFont = false) {
  InfoLine infoLine;
  infoLine.text = text;
  infoLine.size = size;
  infoLine.colorIndex = colorIndex;
  infoLine.smallFont = smallFont;
  return infoLine;
}

// Pick the biggest layout that fits the space beside the logo.
//   With a score:  [score big] [code record] [name]  (code and record split
//                  onto two lines when they don't fit side by side)
//   Pregame:       [code big]  [record]      [name]
//   Smaller:       [code score] [record] [name], dropping record, then name, to fit
// Team name for the space beside the logo: the full name when it fits, else
// the nickname (last word: "Cincinnati Bengals" -> "Bengals"), so it rarely scrolls
static String fittedTeamName(const String& teamName, int areaWidth) {
  if (Panel::smallTextWidth(teamName) <= areaWidth) return teamName;
  int lastSpace = teamName.lastIndexOf(' ');
  return lastSpace < 0 ? teamName : teamName.substring(lastSpace + 1);
}

static uint8_t chooseInfoLines(InfoLine* infoLines, const String& teamCode, const String& teamRecord,
                               const String& teamName, const String& scoreText, int areaWidth, int areaHeight) {
  // the name may use the 1-pixel margins too (the last letter's spacing keeps it off the logo)
  InfoLine nameLine = makeLine(fittedTeamName(teamName, areaWidth + 2), 1, 2, true);
  bool hasScore = !scoreText.isEmpty();
  String bigText = hasScore ? scoreText : teamCode;
  uint8_t bigColor = hasScore ? 1 : 0;
  InfoLine codeAndRecord = makeLine(teamCode, 1, 0);
  if (!teamRecord.isEmpty()) codeAndRecord.secondText = String(teamCode.isEmpty() ? "" : " ") + teamRecord;
  bool sideBySideFits = Panel::textWidth(codeAndRecord.text + codeAndRecord.secondText, 1) <= areaWidth;

  for (uint8_t bigSize = 3; bigSize >= 2; bigSize--) {
    if (Panel::textWidth(bigText, bigSize) > areaWidth) continue;
    InfoLine candidate[4];
    uint8_t lineCount = 0;
    candidate[lineCount++] = makeLine(bigText, bigSize, bigColor);
    if (hasScore) {
      if (sideBySideFits || teamRecord.isEmpty()) {
        candidate[lineCount++] = codeAndRecord;
      } else {
        candidate[lineCount++] = makeLine(teamCode, 1, 0);
        candidate[lineCount++] = makeLine(teamRecord, 1, 1);
      }
    } else if (!teamRecord.isEmpty()) {
      candidate[lineCount++] = makeLine(teamRecord, 1, 1);
    }
    if (!teamName.isEmpty()) candidate[lineCount++] = nameLine;
    if (infoBlockHeight(candidate, lineCount) <= areaHeight) {
      for (uint8_t lineIndex = 0; lineIndex < lineCount; lineIndex++) infoLines[lineIndex] = candidate[lineIndex];
      return lineCount;
    }
  }
  // Smaller panels: code and score on one line, then record and name
  uint8_t lineCount = 0;
  if (hasScore) {
    InfoLine codeAndScore = makeLine(teamCode, 1, 0);
    codeAndScore.secondText = String(teamCode.isEmpty() ? "" : " ") + scoreText;
    infoLines[lineCount++] = codeAndScore;
    if (!teamRecord.isEmpty() && 7 + 2 + 7 + (teamName.isEmpty() ? 0 : 2 + 5) <= areaHeight) {
      infoLines[lineCount++] = makeLine(teamRecord, 1, 1);
    }
  } else {
    infoLines[lineCount++] = codeAndRecord;
  }
  if (!teamName.isEmpty() && infoLineHeight(infoLines[0]) + 2 + 5 <= areaHeight) infoLines[lineCount++] = nameLine;
  return lineCount;
}

// Possession arrow, 4 px wide and 7 rows tall, pointing out toward this panel's team
static void drawPossessionArrow(int tipX, int topY, bool pointsLeft, uint16_t color) {
  uint16_t* framePixels = Panel::frameBuffer();
  const int panelWidth = Panel::width();
  for (int column = 0; column < 4; column++) {
    int columnX = pointsLeft ? tipX + column : tipX - column;
    if (columnX < 0 || columnX >= panelWidth) continue;
    for (int row = 3 - column; row <= 3 + column; row++) {
      framePixels[(topY + row) * panelWidth + columnX] = color;
    }
  }
}

void GameMode::drawScoreboard(const GameState& gameState, uint8_t gameStyle, uint8_t side, uint32_t nowMs) {
  // Home team on the Left panel, away team on the Right.
  bool isLeftPanel = side == SIDE_LEFT;
  bool isHomeTeam = isLeftPanel;
  String teamCode   = fixedText(isHomeTeam ? gameState.homeTeam   : gameState.awayTeam,   sizeof(gameState.homeTeam));
  String teamName   = fixedText(isHomeTeam ? gameState.homeName   : gameState.awayName,   sizeof(gameState.homeName));
  String teamRecord = fixedText(isHomeTeam ? gameState.homeRecord : gameState.awayRecord, sizeof(gameState.homeRecord));
  String statusText = fixedText(gameState.statusText, sizeof(gameState.statusText));
  String headerText = isHomeTeam ? "HOME" : "AWAY";
  loadTeamLogo(teamCode);

  const int panelWidth  = Panel::width();
  const int panelHeight = Panel::height();
  const int logoSize    = Panel::logoSize();
  const int headerTop   = 1;                  // row 0 and the last row stay free for the Red Zone frame
  const int footerTop   = panelHeight - 8;
  const int middleTop   = 8;
  const int middleHeight = panelHeight - 16;
  const int infoWidth   = panelWidth - logoSize;
  const int infoLeft    = isLeftPanel ? logoSize : 0;

  uint8_t status = gameState.phase;
  bool hasPossession = (isHomeTeam && gameState.possession == 2) || (!isHomeTeam && gameState.possession == 1);
  bool showPossession = hasPossession && status != GAME_PRE && status != GAME_FINAL && status != GAME_NONE;
  bool redZoneHere = status == GAME_RED_ZONE && hasPossession;

  // Lines beside the logo (full style), largest layout that fits
  InfoLine infoLines[4];
  uint8_t infoLineCount = 0;
  bool showScore = status != GAME_PRE && status != GAME_NONE;
  uint8_t teamScore = isHomeTeam ? gameState.homeScore : gameState.awayScore;
  if (gameStyle == GAME_STYLE_FULL) {
    infoLineCount = chooseInfoLines(infoLines, teamCode, teamRecord, teamName,
                                    showScore ? String((int)teamScore) : String(),
                                    infoWidth - 2, middleHeight);
  }

  bool anyScrolling = textScrolls(statusText, panelWidth, false, 1);
  for (uint8_t lineIndex = 0; lineIndex < infoLineCount; lineIndex++) {
    const InfoLine& infoLine = infoLines[lineIndex];
    int lineWidth = infoLine.smallFont ? infoWidth : infoWidth - 2;   // the name line has no margins
    anyScrolling = anyScrolling || textScrolls(infoLine.text + infoLine.secondText, lineWidth, infoLine.smallFont, infoLine.size);
  }

  bool logoChanged = !logoMissing && logoClip.advance(nowMs);
  // Logo flash for a scoring event without its own animation
  bool flashing = eventActive && eventIsFlash && eventTeam == teamCode;
  bool flashOn = flashing && ((nowMs / 180) % 2 == 0);
  bool redZoneOn = redZoneHere && ((nowMs / 400) % 2 == 0);

  uint32_t stateHash = hashBytes(&gameState, sizeof(gameState)) ^ (gameStyle * 977u) ^
                       (flashOn ? 0x5A5A5A5Au : 0) ^ (redZoneOn ? 0x13579BDFu : 0) ^
                       (anyScrolling ? (nowMs / SCROLL_STEP_MS) * 2654435761u : 0);
  if (!logoChanged && stateHash == lastStateHash) return;   // nothing new to draw
  lastStateHash = stateHash;

  uint16_t goldColor  = Panel::color565(255, 176, 32);
  uint16_t whiteColor = Panel::color565(235, 235, 235);
  uint16_t dimColor   = Panel::color565(140, 140, 150);
  uint16_t redColor   = Panel::color565(230, 20, 20);
  uint16_t teamColor  = isHomeTeam ? gameState.homeColor : gameState.awayColor;   // from ESPN or Q-SYS
  uint16_t headerColor = status == GAME_FINAL ? whiteColor : (redZoneHere ? redColor : (teamColor ? teamColor : goldColor));
  uint16_t footerColor = status == GAME_RED_ZONE ? redColor : (status == GAME_FINAL ? whiteColor : dimColor);

  Panel::fill(0);
  if (status == GAME_NONE && teamCode.isEmpty()) {
    Panel::drawCenteredText("SCOREBOARD", panelWidth / 2, panelHeight / 2 - 12, 1, goldColor);
    Panel::drawCenteredText("no Q-SYS data", panelWidth / 2, panelHeight / 2 + 4, 1, dimColor);
    Panel::show();
    return;
  }

  // Header: HOME / AWAY. Possession arrow at the inner end, pointing out.
  drawFittedText(headerText, 0, panelWidth, headerTop, false, 1, headerColor, nowMs);
  if (showPossession) {
    int headerHalfWidth = Panel::textWidth(headerText, 1) / 2;
    int arrowTopY = headerTop;
    if (isLeftPanel) drawPossessionArrow(panelWidth / 2 + headerHalfWidth + 3, arrowTopY, true, goldColor);
    else             drawPossessionArrow(panelWidth / 2 - headerHalfWidth - 4, arrowTopY, false, goldColor);
  }

  // Footer: game status text on both panels
  drawFittedText(statusText, 0, panelWidth, footerTop, false, 1, footerColor, nowMs);

  // Logo position: outer edge in full style, centred in logos style
  int logoLeft = gameStyle == GAME_STYLE_LOGOS ? (panelWidth - logoSize) / 2
                                               : (isLeftPanel ? 0 : panelWidth - logoSize);
  int logoTop = middleTop + (middleHeight - logoSize) / 2;

  if (gameStyle == GAME_STYLE_FULL) {
    // Score, team code, record and name stacked beside the logo, centred vertically
    uint16_t lineColors[] = { whiteColor, goldColor, dimColor };
    int lineTop = middleTop + (middleHeight - infoBlockHeight(infoLines, infoLineCount)) / 2;
    for (uint8_t lineIndex = 0; lineIndex < infoLineCount; lineIndex++) {
      const InfoLine& infoLine = infoLines[lineIndex];
      uint16_t firstColor = lineColors[infoLine.colorIndex];
      if (infoLine.secondText.isEmpty() || textScrolls(infoLine.text + infoLine.secondText, infoWidth - 2, false, infoLine.size)) {
        int marginWidth = infoLine.smallFont ? 0 : 1;   // the name line has no margins
        drawFittedText(infoLine.text + infoLine.secondText, infoLeft + marginWidth, infoWidth - 2 * marginWidth, lineTop,
                       infoLine.smallFont, infoLine.size, firstColor, nowMs);
      } else {
        // two colours on one centred line: team code white, record gold
        int fullWidth = Panel::textWidth(infoLine.text + infoLine.secondText, infoLine.size);
        int leftX = infoLeft + 1 + (infoWidth - 2 - fullWidth) / 2;
        Panel::drawText(infoLine.text, leftX, lineTop, infoLine.size, firstColor);
        Panel::drawText(infoLine.secondText, leftX + Panel::textWidth(infoLine.text, infoLine.size) + infoLine.size,
                        lineTop, infoLine.size, lineColors[infoLine.secondColorIndex]);
      }
      lineTop += infoLineHeight(infoLine) + 2;
    }
  }

  // Logo box drawn last so scrolling text never runs over it
  uint16_t* framePixels = Panel::frameBuffer();
  for (int row = middleTop; row < middleTop + middleHeight; row++) {
    for (int column = logoLeft; column < logoLeft + logoSize; column++) framePixels[row * panelWidth + column] = 0;
  }
  if ((!flashing || flashOn) && !logoMissing) {
    Panel::blit(logoClip.pixels(), logoSize, logoSize, logoLeft, logoTop);
  }
  if (logoMissing && !teamCode.isEmpty() && (!flashing || flashOn)) {
    uint8_t teamTextSize = (Panel::textWidth(teamCode, 2) <= logoSize && logoSize >= 24) ? 2 : 1;
    Panel::drawCenteredText(teamCode, logoLeft + logoSize / 2, logoTop + logoSize / 2 - 4 * teamTextSize, teamTextSize, whiteColor);
  }
  if (flashOn) {
    // white ring around the logo while flashing
    for (int ringIndex = 0; ringIndex < logoSize; ringIndex++) {
      framePixels[logoTop * panelWidth + logoLeft + ringIndex] = 0xFFFF;
      framePixels[(logoTop + logoSize - 1) * panelWidth + logoLeft + ringIndex] = 0xFFFF;
      framePixels[(logoTop + ringIndex) * panelWidth + logoLeft] = 0xFFFF;
      framePixels[(logoTop + ringIndex) * panelWidth + logoLeft + logoSize - 1] = 0xFFFF;
    }
  }
  // Red Zone: pulsing red frame around the panel of the team with the ball
  if (redZoneOn) {
    for (int column = 0; column < panelWidth; column++) {
      framePixels[column] = redColor;
      framePixels[(panelHeight - 1) * panelWidth + column] = redColor;
    }
    for (int row = 0; row < panelHeight; row++) {
      framePixels[row * panelWidth] = redColor;
      framePixels[row * panelWidth + panelWidth - 1] = redColor;
    }
  }
  Panel::show();
}
