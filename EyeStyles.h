// =====================================================================
//  BD Eyes - EyeStyles.h
//  The eye looks: shape, lids, lashes, liner, eyeshadow and how each one
//  moves. Plain data plus one drawing function with no Arduino
//  dependencies, so the same code can be checked off the board. The web
//  page's live preview (drawEyes in WebPage.h) is a port: keep in step.
// =====================================================================
#pragma once
#include <stdint.h>

enum EyeStyle : uint8_t {
  EYE_CLASSIC    = 0,
  EYE_BETTE      = 1,   // Bette Davis: big round eyes, heavy lids, long lashes
  EYE_CLEOPATRA  = 2,   // almond eyes, thick lapis liner with a winged flick, gold line
  EYE_SEXY       = 3,   // sultry half-closed lids, smoky shadow, slow blinks, winks
  EYE_CARTOON    = 4,   // big round eyes, huge pupils, squash blink, surprised looks
  EYE_STYLE_COUNT = 5
};

struct EyeLook {
  const char* name;
  // shape (fractions of the panel; tuned on 96 x 48)
  float radiusX, radiusY;     // white of the eye
  float shapePower;           // 2 = almond / ellipse, higher = rounder
  float outerLift;            // outer corner lift (negative lifts the inner corner)
  float irisScale;            // iris size relative to Classic
  float pupilMin, pupilMax;   // fraction of the iris
  float restLid;              // upper lid resting openness, 1 = wide open
  float lowerLid;             // lower lid raised this much at rest
  bool  cartoon;              // squash-and-stretch blink, big pupil, two sparkles
  // makeup
  uint8_t lashCount; float lashLength;           // length as a fraction of the height
  float   linerWidth;                            // px at 48 rows; 0 = none
  float   lowerLinerWidth;
  uint8_t linerRed, linerGreen, linerBlue;
  float   wingLength, wingRise;                  // fractions of width / height
  float   shadowHeight;                          // eyeshadow above the lash line, fraction of height
  uint8_t shadowRed, shadowGreen, shadowBlue;
  float   accentWidth;                           // a second, thin line above the liner (Cleopatra's gold)
  uint8_t accentRed, accentGreen, accentBlue;
  uint8_t lashRed, lashGreen, lashBlue;
  // motion
  uint16_t blinkCloseMs, blinkHoldMs, blinkOpenMs;
  uint16_t blinkGapMinMs, blinkGapMaxMs;
  uint16_t glanceMinMs, glanceMaxMs;
  float    glanceSpeed;                          // fraction of the gap closed per frame
  uint8_t  bigLookPercent;
  uint16_t winkGapMinS, winkGapMaxS;             // 0 = never winks
  uint16_t surpriseGapMinS, surpriseGapMaxS;     // 0 = never
};

namespace EyeStyles {
  const EyeLook& look(uint8_t style);
  const char* name(uint8_t style);

  // Draw one eye into an RGB565 frame. side 0 = Left panel, 1 = Right.
  // Left and Right are mirror images (outer corners at the far edges).
  void drawEye(uint16_t* framePixels, int panelWidth, int panelHeight, uint8_t side,
               uint8_t style, int8_t gazeX, int8_t gazeY, uint8_t lidOpen, uint8_t pupilSize,
               uint16_t irisColor, uint8_t winkLid, uint8_t surprise);
}
