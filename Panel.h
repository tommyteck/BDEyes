// =====================================================================
//  BD Eyes - Panel.h
//  HUB75 panel hardware + an RGB565 frame buffer that modes draw into.
//  The panel model, scan rate, driver chip and clock phase are chosen on
//  the web page (saved in settings, applied at start-up).
//
//  Typical frame:  draw into frameBuffer() / drawText()  ->  show()
// =====================================================================
#pragma once
#include <Arduino.h>

namespace Panel {
  static const uint16_t MAX_WIDTH  = 96;
  static const uint16_t MAX_HEIGHT = 64;

  // scanChoice: 0 = model default, otherwise the 1/N divider (16, 20, 24, 32)
  bool begin(uint8_t modelIndex, uint8_t scanChoice, uint8_t driverChoice,
             bool invertClockPhase, uint8_t brightness);
  void setBrightness(uint8_t brightness);

  uint16_t width();
  uint16_t height();
  uint16_t logoSize();          // square team-logo size: min(height - 16, width / 2)
  uint8_t  scanDivider();       // scan actually in use (1/N)
  bool     fourScan();          // 1/(height/4) panel remapped in software
  const char* modelName();

  // Is this scan rate possible for this model? (height/2 or height/4)
  bool scanSupported(uint8_t modelIndex, uint8_t scanDivider);

  uint16_t* frameBuffer();      // width() * height() pixels, row by row
  void fill(uint16_t color);
  void show();                  // frame buffer -> panel

  // Text drawn into the frame buffer (shown on the next show())
  void drawText(const String& text, int16_t leftX, int16_t topY, uint8_t size, uint16_t color);
  void drawCenteredText(const String& text, int16_t centerX, int16_t topY, uint8_t size, uint16_t color);
  int16_t textWidth(const String& text, uint8_t size);       // 5x7 font, 6 px per character x size
  // Small 3x5 TomThumb font (about 4 px per character, 5 px tall)
  void drawSmallText(const String& text, int16_t leftX, int16_t topY, uint16_t color);
  int16_t smallTextWidth(const String& text);

  // Full-screen three-line text card (shown immediately)
  void showMessage(const String& lineOne, const String& lineTwo, const String& lineThree);
  void showTestPattern();

  // Copy a block of RGB565 pixels into the frame buffer (clipped)
  void blit(const uint16_t* sourcePixels, uint16_t sourceWidth, uint16_t sourceHeight,
            int16_t destLeft, int16_t destTop);

  inline uint16_t color565(uint8_t red, uint8_t green, uint8_t blue) {
    return ((red & 0xF8) << 8) | ((green & 0xFC) << 3) | (blue >> 3);
  }
}
