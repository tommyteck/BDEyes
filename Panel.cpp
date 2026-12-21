// =====================================================================
//  BD Eyes - Panel.cpp
// =====================================================================
#include "Panel.h"
#include "Config.h"
#include "PanelModels.h"
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
#include <Adafruit_GFX.h>
#include <Fonts/TomThumb.h>
#include <algorithm>

static MatrixPanel_I2S_DMA* matrixPanel = nullptr;
static GFXcanvas16* frameCanvas = nullptr;     // our frame buffer, with GFX text
static uint8_t  activeModel = 0;
static uint16_t panelWidth = 96;
static uint16_t panelHeight = 48;
static uint8_t  activeScan = 24;
static bool     fourScanLayout = false;

static HUB75_I2S_CFG::shift_driver driverFromChoice(uint8_t driverChoice) {
  switch (driverChoice) {
    case 1:  return HUB75_I2S_CFG::FM6126A;
    case 2:  return HUB75_I2S_CFG::FM6124;
    case 3:  return HUB75_I2S_CFG::ICN2038S;
    case 4:  return HUB75_I2S_CFG::MBI5124;
    case 5:  return HUB75_I2S_CFG::DP3246;
    default: return HUB75_I2S_CFG::SHIFTREG;
  }
}

bool Panel::scanSupported(uint8_t modelIndex, uint8_t scanDivider) {
  if (modelIndex >= PANEL_MODEL_COUNT) return false;
  if (scanDivider == 0) return true;   // model default
  uint16_t modelHeight = PANEL_MODELS[modelIndex].height;
  return scanDivider == modelHeight / 2 || scanDivider == modelHeight / 4;
}

bool Panel::begin(uint8_t modelIndex, uint8_t scanChoice, uint8_t driverChoice,
                  bool invertClockPhase, uint8_t brightness) {
  if (modelIndex >= PANEL_MODEL_COUNT) modelIndex = 0;
  activeModel = modelIndex;
  const PanelModel& model = PANEL_MODELS[modelIndex];
  panelWidth  = model.width;
  panelHeight = model.height;
  activeScan  = (scanChoice && scanSupported(modelIndex, scanChoice)) ? scanChoice : model.scanDivider;

  // Standard panels: scan = height / 2. Four-scan panels (scan = height / 4)
  // are driven as a panel twice as wide and half as tall, then remapped.
  fourScanLayout = activeScan == panelHeight / 4;
  uint16_t dmaWidth  = fourScanLayout ? panelWidth * 2 : panelWidth;
  uint16_t dmaHeight = fourScanLayout ? panelHeight / 2 : panelHeight;

  HUB75_I2S_CFG::i2s_pins hubPins = {
    PIN_R1, PIN_G1, PIN_B1, PIN_R2, PIN_G2, PIN_B2,
    PIN_A, PIN_B, PIN_C, PIN_D, PIN_E,
    PIN_LAT, PIN_OE, PIN_CLK
  };
  HUB75_I2S_CFG matrixConfig(dmaWidth, dmaHeight, 1, hubPins);
  // Waveshare's examples use clkphase = false; the web page can invert it
  matrixConfig.clkphase    = invertClockPhase;
  matrixConfig.driver      = driverFromChoice(driverChoice);
  matrixConfig.i2sspeed    = PANEL_CLOCK_SPEED;
  matrixConfig.double_buff = true;   // draw off-screen, then flip = no tearing

  frameCanvas = new GFXcanvas16(panelWidth, panelHeight);
  matrixPanel = new MatrixPanel_I2S_DMA(matrixConfig);
  if (!frameCanvas || !frameCanvas->getBuffer() || !matrixPanel->begin()) {
    Serial.println("[Panel] HUB75 / frame buffer allocation failed");
    return false;
  }
  frameCanvas->setTextWrap(false);
  matrixPanel->setBrightness8(brightness);
  Serial.printf("[Panel] %s  %ux%u  1/%u scan%s  driver %u  clkphase %s\n", model.name, panelWidth, panelHeight,
                activeScan, fourScanLayout ? " (four-scan remap)" : "", driverChoice, invertClockPhase ? "inverted" : "normal");
  fill(0);
  show();
  return true;
}

void Panel::setBrightness(uint8_t brightness) {
  if (matrixPanel) matrixPanel->setBrightness8(brightness);
}

uint16_t Panel::width()  { return panelWidth; }
uint16_t Panel::height() { return panelHeight; }
// Scoreboard: an 8-row line at the top (HOME / AWAY) and bottom (status
// text) leave height - 16 for the logo, at most half the panel wide.
uint16_t Panel::logoSize() { return std::min<uint16_t>(panelHeight - 16, panelWidth / 2); }
uint8_t  Panel::scanDivider() { return activeScan; }
bool     Panel::fourScan() { return fourScanLayout; }
const char* Panel::modelName() { return PANEL_MODELS[activeModel].name; }

uint16_t* Panel::frameBuffer() { return frameCanvas ? frameCanvas->getBuffer() : nullptr; }

void Panel::fill(uint16_t color) {
  uint16_t* framePixels = frameBuffer();
  if (framePixels) std::fill(framePixels, framePixels + (size_t)panelWidth * panelHeight, color);
}

void Panel::show() {
  uint16_t* framePixels = frameBuffer();
  if (!matrixPanel || !framePixels) return;
  uint32_t pixelPos = 0;
  for (uint16_t rowIndex = 0; rowIndex < panelHeight; rowIndex++) {
    for (uint16_t columnIndex = 0; columnIndex < panelWidth; columnIndex++) {
      uint16_t pixelColor = framePixels[pixelPos++];
      if (!fourScanLayout) {
        matrixPanel->drawPixel(columnIndex, rowIndex, pixelColor);
        continue;
      }
      // Four-scan remap (same scheme as the library's FOUR_SCAN mapping):
      // rows come in blocks of 8; alternate blocks sit one shift-register
      // group further along the chain.
      uint16_t pixelBase = FOUR_SCAN_PIXEL_BASE;
      int16_t mappedColumn = ((rowIndex & 8) == 0)
          ? columnIndex + ((columnIndex / pixelBase) + 1) * pixelBase
          : columnIndex + (columnIndex / pixelBase) * pixelBase;
      int16_t mappedRow = (rowIndex >> 4) * 8 + (rowIndex & 0x07);
      matrixPanel->drawPixel(mappedColumn, mappedRow, pixelColor);
    }
  }
  matrixPanel->flipDMABuffer();
}

void Panel::drawText(const String& text, int16_t leftX, int16_t topY, uint8_t size, uint16_t color) {
  if (!frameCanvas) return;
  frameCanvas->setTextSize(size);
  frameCanvas->setTextColor(color);
  frameCanvas->setCursor(leftX, topY);
  frameCanvas->print(text);
}

void Panel::drawSmallText(const String& text, int16_t leftX, int16_t topY, uint16_t color) {
  if (!frameCanvas) return;
  frameCanvas->setFont(&TomThumb);
  frameCanvas->setTextSize(1);
  frameCanvas->setTextColor(color);
  frameCanvas->setCursor(leftX, topY + 5);   // custom fonts draw from the baseline
  frameCanvas->print(text);
  frameCanvas->setFont(nullptr);
}

int16_t Panel::textWidth(const String& text, uint8_t size) {
  return text.isEmpty() ? 0 : text.length() * 6 * size - size;
}

int16_t Panel::smallTextWidth(const String& text) {
  int16_t totalWidth = 0;
  for (size_t charIndex = 0; charIndex < text.length(); charIndex++) {
    uint8_t character = (uint8_t)text[charIndex];
    if (character < TomThumb.first || character > TomThumb.last) continue;
    GFXglyph* glyph = &(((GFXglyph*)pgm_read_ptr(&TomThumb.glyph))[character - TomThumb.first]);
    totalWidth += (uint8_t)pgm_read_byte(&glyph->xAdvance);
  }
  return totalWidth;
}

void Panel::drawCenteredText(const String& text, int16_t centerX, int16_t topY, uint8_t size, uint16_t color) {
  int16_t textWidth = text.length() * 6 * size - size;   // 5x7 font + 1 px spacing
  drawText(text, centerX - textWidth / 2, topY, size, color);
}

void Panel::showMessage(const String& lineOne, const String& lineTwo, const String& lineThree) {
  fill(0);
  int16_t lineSpacing = panelHeight / 3;
  int16_t firstLineTop = (lineSpacing - 8) / 2;
  // A line too wide for the 5x7 font (e.g. a setup network name) uses the small font
  auto drawMessageLine = [](const String& lineText, int16_t topY, uint16_t color) {
    if (textWidth(lineText, 1) <= panelWidth) {
      drawCenteredText(lineText, panelWidth / 2, topY, 1, color);
    } else {
      int16_t lineWidth = smallTextWidth(lineText);
      drawSmallText(lineText, lineWidth <= panelWidth ? (panelWidth - lineWidth) / 2 : 0, topY + 1, color);
    }
  };
  drawMessageLine(lineOne,   firstLineTop,                   color565(255, 176, 32));
  drawMessageLine(lineTwo,   firstLineTop + lineSpacing,     color565(255, 255, 255));
  drawMessageLine(lineThree, firstLineTop + lineSpacing * 2, color565(0, 180, 255));
  show();
}

void Panel::showTestPattern() {
  // Colour bars + white border + diagonal: quick wiring / scan check
  uint16_t* framePixels = frameBuffer();
  if (!framePixels) return;
  const uint16_t barColors[6] = {
    color565(255, 0, 0),   color565(0, 255, 0),   color565(0, 0, 255),
    color565(255, 255, 0), color565(0, 255, 255), color565(255, 0, 255)
  };
  uint16_t barWidth = std::max<uint16_t>(1, panelWidth / 6);
  uint16_t white = color565(255, 255, 255);
  for (uint16_t rowIndex = 0; rowIndex < panelHeight; rowIndex++) {
    for (uint16_t columnIndex = 0; columnIndex < panelWidth; columnIndex++) {
      uint16_t barNumber = std::min<uint16_t>(columnIndex / barWidth, 5);
      bool onBorder = rowIndex == 0 || rowIndex == panelHeight - 1 || columnIndex == 0 || columnIndex == panelWidth - 1;
      bool onDiagonal = columnIndex == rowIndex;
      framePixels[rowIndex * panelWidth + columnIndex] = (onBorder || onDiagonal) ? white : barColors[barNumber];
    }
  }
  show();
}

void Panel::blit(const uint16_t* sourcePixels, uint16_t sourceWidth, uint16_t sourceHeight,
                 int16_t destLeft, int16_t destTop) {
  uint16_t* framePixels = frameBuffer();
  if (!framePixels || !sourcePixels) return;
  for (uint16_t sourceRow = 0; sourceRow < sourceHeight; sourceRow++) {
    int16_t destRow = destTop + sourceRow;
    if (destRow < 0 || destRow >= panelHeight) continue;
    for (uint16_t sourceColumn = 0; sourceColumn < sourceWidth; sourceColumn++) {
      int16_t destColumn = destLeft + sourceColumn;
      if (destColumn < 0 || destColumn >= panelWidth) continue;
      framePixels[destRow * panelWidth + destColumn] = sourcePixels[sourceRow * sourceWidth + sourceColumn];
    }
  }
}
