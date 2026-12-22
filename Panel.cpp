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

// ---- Power estimate --------------------------------------------------
static uint8_t  currentBrightness = 0;
static float    lightFraction = 0;               // share of full white in the frame, after CIE correction
static float    lightLevel5[32];                 // CIE 1931 luminance for 5-bit red / blue
static float    lightLevel6[64];                 // and 6-bit green
static bool     lightLevelsReady = false;
static uint32_t lastPowerSampleMs = 0;
static float    estimateWatts = POWER_IDLE_WATTS;
static float    peakEstimateWatts = POWER_IDLE_WATTS;
static uint32_t peakSetMs = 0;
static const uint32_t POWER_SAMPLE_MS = 200;
static const uint32_t POWER_PEAK_HOLD_MS = 2000;

static float cieLuminance(float lightness) {   // lightness 0-100 -> luminance 0-1
  return lightness <= 8.0f ? lightness / 902.3f : powf((lightness + 16.0f) / 116.0f, 3.0f);
}

static void buildLightLevels() {
  for (uint8_t levelIndex = 0; levelIndex < 32; levelIndex++) lightLevel5[levelIndex] = cieLuminance(levelIndex * 100.0f / 31.0f);
  for (uint8_t levelIndex = 0; levelIndex < 64; levelIndex++) lightLevel6[levelIndex] = cieLuminance(levelIndex * 100.0f / 63.0f);
  lightLevelsReady = true;
}

static void updatePowerEstimate(const uint16_t* framePixels) {
  uint32_t nowMs = millis();
  if (nowMs - lastPowerSampleMs < POWER_SAMPLE_MS && lastPowerSampleMs != 0) return;
  lastPowerSampleMs = nowMs;
  if (!lightLevelsReady) buildLightLevels();
  size_t pixelCount = (size_t)panelWidth * panelHeight;
  float lightSum = 0;
  for (size_t pixelIndex = 0; pixelIndex < pixelCount; pixelIndex++) {
    uint16_t pixelColor = framePixels[pixelIndex];
    if (!pixelColor) continue;
    lightSum += lightLevel5[pixelColor >> 11] + lightLevel6[(pixelColor >> 5) & 0x3F] + lightLevel5[pixelColor & 0x1F];
  }
  lightFraction = pixelCount ? lightSum / (pixelCount * 3.0f) : 0;
  // Each colour's LEDs get the same constant current from the panel's drivers, so
  // the draw follows the light sent: the model's rating covers full white at full brightness
  float ledWatts = PANEL_MODELS[activeModel].ratedWatts - POWER_IDLE_WATTS;
  if (ledWatts < 0) ledWatts = 0;
  estimateWatts = POWER_IDLE_WATTS + ledWatts * lightFraction * (currentBrightness / 255.0f);
  if (estimateWatts >= peakEstimateWatts || nowMs - peakSetMs > POWER_PEAK_HOLD_MS) {
    peakEstimateWatts = estimateWatts;
    peakSetMs = nowMs;
  }
}

float Panel::estimatedWatts() { return estimateWatts; }
float Panel::peakWatts() { return (millis() - peakSetMs > POWER_PEAK_HOLD_MS) ? estimateWatts : peakEstimateWatts; }
float Panel::ratedWatts() {
  float rated = PANEL_MODELS[activeModel].ratedWatts;
  return rated > POWER_IDLE_WATTS ? rated : POWER_IDLE_WATTS;
}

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

static HUB75_I2S_CFG::line_driver decoderFromChoice(uint8_t decoderChoice) {
  switch (decoderChoice) {
    case 1:  return HUB75_I2S_CFG::SM5368;    // shift-register row decoder (TYPE595)
    case 2:  return HUB75_I2S_CFG::SM5266P;
    default: return HUB75_I2S_CFG::TYPE138;
  }
}

bool Panel::begin(uint8_t modelIndex, uint8_t scanChoice, uint8_t driverChoice, uint8_t decoderChoice,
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
  matrixConfig.line_decoder = decoderFromChoice(decoderChoice);
  // Waveshare drives its SM5368 (96x48 V2) panels at 16 MHz
  matrixConfig.i2sspeed    = decoderChoice == 1 ? HUB75_I2S_CFG::HZ_16M : PANEL_CLOCK_SPEED;
  matrixConfig.double_buff = true;   // draw off-screen, then flip = no tearing

  frameCanvas = new GFXcanvas16(panelWidth, panelHeight);
  matrixPanel = new MatrixPanel_I2S_DMA(matrixConfig);
  if (!frameCanvas || !frameCanvas->getBuffer() || !matrixPanel->begin()) {
    Serial.println("[Panel] HUB75 / frame buffer allocation failed");
    return false;
  }
  frameCanvas->setTextWrap(false);
  matrixPanel->setBrightness8(brightness);
  currentBrightness = brightness;
  Serial.printf("[Panel] %s  %ux%u  1/%u scan%s  driver %u  row decoder %s  clkphase %s\n", model.name, panelWidth, panelHeight,
                activeScan, fourScanLayout ? " (four-scan remap)" : "", driverChoice,
                PANEL_DECODER_NAMES[decoderChoice < PANEL_DECODER_COUNT ? decoderChoice : 0], invertClockPhase ? "inverted" : "normal");
  fill(0);
  show();
  return true;
}

void Panel::setBrightness(uint8_t brightness) {
  if (matrixPanel) matrixPanel->setBrightness8(brightness);
  currentBrightness = brightness;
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
  updatePowerEstimate(framePixels);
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
