// =====================================================================
//  BD Eyes - FlagMode.cpp   (see FlagMode.h)
//  By TomTek Designs
// =====================================================================
#include "FlagMode.h"
#include "Panel.h"
#include <math.h>

static const uint32_t FLAG_FRAME_MS = 33;        // about 30 frames a second while waving
static const float    WAVE_PERIOD_MS = 1600.0f;  // one ripple passes in 1.6 s
static const float    WAVES_ACROSS = 1.3f;       // ripples across the flag's length

// Colours chosen to read well on LED panels (Old Glory red and blue, a softer white)
static const uint8_t FLAG_RED[3]   = { 200, 16, 46 };
static const uint8_t FLAG_WHITE[3] = { 230, 230, 230 };
static const uint8_t FLAG_BLUE[3]  = { 10, 40, 160 };

void FlagMode::render(uint32_t clockMs, bool wave) {
  if (drawnOnce && !wave) return;                                     // a still flag is drawn once
  if (drawnOnce && clockMs - lastDrawMs < FLAG_FRAME_MS) return;
  lastDrawMs = clockMs;
  drawnOnce = true;

  const int panelWidth = Panel::width(), panelHeight = Panel::height();
  // Fit 1.9 : 1 inside the panel, centred
  int flagWidth  = (int)lroundf(panelHeight * 1.9f);
  if (flagWidth > panelWidth) flagWidth = panelWidth;
  int flagHeight = (int)lroundf(flagWidth / 1.9f);
  if (flagHeight > panelHeight) flagHeight = panelHeight;
  int flagLeft = (panelWidth - flagWidth) / 2, flagTop = (panelHeight - flagHeight) / 2;
  int cantonWidth  = (int)lroundf(flagWidth * 0.4f);
  int cantonHeight = (int)lroundf(flagHeight * 7.0f / 13.0f);

  uint16_t* frame = Panel::frameBuffer();
  Panel::fill(0);
  float waveAmplitude = flagHeight / 34.0f;                           // about 1.4 px on a 48-row panel
  float timePhase = (clockMs % (uint32_t)WAVE_PERIOD_MS) / WAVE_PERIOD_MS;

  for (int flagColumn = 0; flagColumn < flagWidth; flagColumn++) {
    float flyFraction = (float)flagColumn / flagWidth;               // 0 at the pole, 1 at the fly end
    float phase = 2.0f * (float)M_PI * (flyFraction * WAVES_ACROSS - timePhase);
    int rowOffset = 0;
    float shade = 1.0f;
    if (wave) {
      rowOffset = (int)lroundf(waveAmplitude * flyFraction * sinf(phase));
      shade = 0.91f + 0.09f * flyFraction * cosf(phase);
    }
    for (int flagRow = 0; flagRow < flagHeight; flagRow++) {
      int sourceRow = flagRow - rowOffset;
      if (sourceRow < 0 || sourceRow >= flagHeight) continue;
      const uint8_t* colour;
      if (flagColumn < cantonWidth && sourceRow < cantonHeight) {
        colour = FLAG_BLUE;
        // 50 stars: 9 rows, 6 and 5 stars alternately, on a 12 x 10 grid of the canton
        for (int starRow = 0; starRow < 9 && colour == FLAG_BLUE; starRow++) {
          int starY = cantonHeight * (starRow + 1) / 10;
          if (starY != sourceRow) continue;
          int starCount = starRow % 2 == 0 ? 6 : 5;
          for (int starIndex = 0; starIndex < starCount; starIndex++) {
            int starX = cantonWidth * (starRow % 2 == 0 ? 2 * starIndex + 1 : 2 * starIndex + 2) / 12;
            if (starX == flagColumn) { colour = FLAG_WHITE; break; }
          }
        }
      } else {
        colour = (sourceRow * 13 / flagHeight) % 2 == 0 ? FLAG_RED : FLAG_WHITE;   // red stripes top and bottom
      }
      frame[(flagTop + flagRow) * panelWidth + flagLeft + flagColumn] =
          Panel::color565((uint8_t)(colour[0] * shade), (uint8_t)(colour[1] * shade), (uint8_t)(colour[2] * shade));
    }
  }
  Panel::show();
}
