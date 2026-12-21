// =====================================================================
//  BD Eyes - EyeStyles.cpp
// =====================================================================
#include "EyeStyles.h"
#include <math.h>

static const EyeLook EYE_LOOKS[EYE_STYLE_COUNT] = {
  // Classic: the original eyes, unchanged
  { "Classic",
    0.47f, 0.46f, 2.0f, -0.06f, 1.00f, 0.33f, 0.57f, 1.00f, 0.00f, false,
    0, 0.00f, 0.0f, 0.0f, 0, 0, 0, 0.00f, 0.00f, 0.00f, 0, 0, 0, 0.0f, 0, 0, 0, 0, 0, 0,
    70, 30, 110, 2200, 6000, 700, 3200, 0.35f, 30, 0, 0, 0, 0 },
  // Bette Davis: big rounder eyes under heavy lids, long lashes, mauve shadow,
  // slow knowing glances that linger
  { "Bette Davis",
    0.42f, 0.47f, 2.6f, 0.03f, 1.12f, 0.36f, 0.55f, 0.64f, 0.04f, false,
    9, 0.24f, 1.6f, 0.0f, 95, 70, 120, 0.00f, 0.00f, 0.24f, 120, 60, 140, 0.0f, 0, 0, 0, 170, 150, 190,
    110, 60, 180, 3000, 7000, 1800, 5200, 0.12f, 45, 0, 0, 0, 0 },
  // Cleopatra: almond eyes lifted at the outer corner, thick lapis liner with a
  // winged flick, a gold line above it and blue shadow up to the brow
  { "Cleopatra",
    0.39f, 0.40f, 2.0f, 0.13f, 1.00f, 0.35f, 0.55f, 0.92f, 0.00f, false,
    5, 0.11f, 2.8f, 1.4f, 30, 70, 210, 0.11f, 0.19f, 0.30f, 20, 95, 190, 1.2f, 230, 175, 40, 60, 110, 230,
    80, 40, 130, 2500, 6000, 1000, 3500, 0.25f, 35, 0, 0, 0, 0 },
  // Sexy: half-closed sultry lids, smoky magenta shadow, long lashes, dilated
  // pupils, slow blinks, long side glances and the odd wink
  { "Sexy",
    0.43f, 0.43f, 2.0f, 0.07f, 1.05f, 0.46f, 0.66f, 0.52f, 0.14f, false,
    10, 0.25f, 1.6f, 0.8f, 80, 30, 90, 0.06f, 0.08f, 0.26f, 175, 40, 125, 0.0f, 0, 0, 0, 200, 140, 200,
    180, 120, 280, 3500, 8000, 2500, 6000, 0.08f, 50, 12, 30, 0, 0 },
  // Cartoon: big round eyes, huge pupils, two sparkles, a squash-and-stretch
  // blink, quick darting looks and now and then a startled wide-eyed stare
  { "Cartoon",
    0.40f, 0.47f, 2.0f, 0.00f, 1.25f, 0.62f, 0.80f, 1.00f, 0.00f, true,
    0, 0.00f, 0.0f, 0.0f, 0, 0, 0, 0.00f, 0.00f, 0.00f, 0, 0, 0, 0.0f, 0, 0, 0, 0, 0, 0,
    60, 40, 90, 1800, 4500, 500, 2000, 0.50f, 40, 0, 0, 8, 20 },
};

const EyeLook& EyeStyles::look(uint8_t style) { return EYE_LOOKS[style < EYE_STYLE_COUNT ? style : 0]; }
const char* EyeStyles::name(uint8_t style) { return look(style).name; }

static inline uint16_t pack565(float red, float green, float blue) {
  int redValue = red < 0 ? 0 : (red > 255 ? 255 : (int)red);
  int greenValue = green < 0 ? 0 : (green > 255 ? 255 : (int)green);
  int blueValue = blue < 0 ? 0 : (blue > 255 ? 255 : (int)blue);
  return ((redValue & 0xF8) << 8) | ((greenValue & 0xFC) << 3) | (blueValue >> 3);
}

static inline uint16_t scale565(uint16_t color565, float factor) {
  if (factor < 0) factor = 0;
  if (factor > 1) factor = 1;
  uint8_t redPart   = ((color565 >> 11) & 0x1F) * factor;
  uint8_t greenPart = ((color565 >> 5) & 0x3F) * factor;
  uint8_t bluePart  = (color565 & 0x1F) * factor;
  return (redPart << 11) | (greenPart << 5) | bluePart;
}

static inline float clamp01(float value) { return value < 0 ? 0 : (value > 1 ? 1 : value); }

// Distance from a point to a line segment, and how far along it (0..1)
static float segmentDistance(float pointX, float pointY, float startX, float startY, float endX, float endY, float& along) {
  float deltaX = endX - startX, deltaY = endY - startY;
  float lengthSquared = deltaX * deltaX + deltaY * deltaY;
  along = lengthSquared > 0 ? clamp01(((pointX - startX) * deltaX + (pointY - startY) * deltaY) / lengthSquared) : 0;
  float nearestX = startX + deltaX * along, nearestY = startY + deltaY * along;
  return hypotf(pointX - nearestX, pointY - nearestY);
}

static const int MAX_COLUMNS = 128;

void EyeStyles::drawEye(uint16_t* framePixels, int panelWidth, int panelHeight, uint8_t side,
                        uint8_t style, int8_t gazeX, int8_t gazeY, uint8_t lidOpen, uint8_t pupilSize,
                        uint16_t irisColor, uint8_t winkLid, uint8_t surprise) {
  const EyeLook& eyeLook = look(style);
  if (panelWidth > MAX_COLUMNS) panelWidth = MAX_COLUMNS;
  const float surpriseAmount = surprise / 255.0f;
  const float rowScale  = panelHeight / 48.0f;                       // makeup sizes are tuned on 48 rows
  const float tiltScale = (panelHeight / 48.0f) * (96.0f / panelWidth);
  const float centerX = panelWidth / 2.0f, centerY = panelHeight / 2.0f;
  const float radiusX = panelWidth * eyeLook.radiusX * (1.0f + 0.06f * surpriseAmount);
  const float radiusY = panelHeight * eyeLook.radiusY * (1.0f + 0.08f * surpriseAmount);
  // Cartoon's startled stare: small iris and pinpoint pupil
  const float irisRadius = fminf(panelHeight * 0.31f, panelWidth * 0.24f) * eyeLook.irisScale *
                           (eyeLook.cartoon ? 1.0f - 0.4f * surpriseAmount : 1.0f);
  const float pupilMin = irisRadius * eyeLook.pupilMin, pupilMax = irisRadius * eyeLook.pupilMax;
  const float gazeRangeX = fmaxf(0.0f, radiusX - irisRadius * 1.4f);
  const float gazeRangeY = fmaxf(0.0f, radiusY - irisRadius * (eyeLook.cartoon ? 1.05f : 0.85f));
  const float sparkleSize = fmaxf(1.4f, irisRadius * 0.15f) * (eyeLook.cartoon ? 1.7f : 1.0f);
  const float sparkleShift = irisRadius * 0.33f;
  const float outward = side == 0 ? -1.0f : 1.0f;                     // toward this eye's outer corner

  float blinkAmount = lidOpen / 255.0f;
  if (winkLid < 255) blinkAmount = fminf(blinkAmount, winkLid / 255.0f);
  const float irisCenterX = centerX + (gazeX / 100.0f) * gazeRangeX;
  const float irisCenterY = centerY + (gazeY / 100.0f) * gazeRangeY;
  float pupilRadius = pupilMin + (pupilMax - pupilMin) * (pupilSize / 255.0f);
  pupilRadius += (irisRadius * 0.2f - pupilRadius) * surpriseAmount;   // startled: pupils shrink
  const float highlightX = irisCenterX + outward * sparkleShift * 0.8f;
  const float highlightY = irisCenterY - sparkleShift;
  const float secondHighlightX = irisCenterX - outward * sparkleShift * 0.75f;
  const float secondHighlightY = irisCenterY + sparkleShift * 0.6f;

  const uint16_t whiteColor   = pack565(210, 210, 205);
  const uint16_t lidShade     = pack565(110, 110, 120);
  const uint16_t sparkleColor = pack565(255, 255, 255);
  const uint16_t linerColor   = pack565(eyeLook.linerRed, eyeLook.linerGreen, eyeLook.linerBlue);
  const uint16_t accentColor  = pack565(eyeLook.accentRed, eyeLook.accentGreen, eyeLook.accentBlue);
  const uint16_t lashColor    = pack565(eyeLook.lashRed, eyeLook.lashGreen, eyeLook.lashBlue);

  // Lids: Cartoon squashes the whole eye, the others lower the upper lid
  const float lidAmount = eyeLook.cartoon ? 1.0f : eyeLook.restLid * blinkAmount;
  const float squash = eyeLook.cartoon ? fmaxf(blinkAmount, 0.07f) : 1.0f;
  const float upperReach = radiusY * lidAmount;
  const float lowerReach = fminf(radiusY * (1.0f - eyeLook.lowerLid) * (0.35f + 0.65f * blinkAmount), radiusY);
  const float linerPixels = eyeLook.linerWidth * rowScale;
  const float accentPixels = eyeLook.accentWidth * rowScale;
  const float lowerLinerPixels = eyeLook.lowerLinerWidth * rowScale;
  const float shadowPixels = eyeLook.shadowHeight * panelHeight;

  // Per-column shape: the curves only depend on the column
  float columnEdge[MAX_COLUMNS], columnTop[MAX_COLUMNS], columnBottom[MAX_COLUMNS], columnEyeTop[MAX_COLUMNS], columnOuter[MAX_COLUMNS];
  for (int columnIndex = 0; columnIndex < panelWidth; columnIndex++) {
    float pixelX = columnIndex + 0.5f;
    float outerAmount = outward * (pixelX - centerX) / radiusX;       // +1 = outer corner, -1 = inner corner
    float absoluteAmount = fabsf(outerAmount);
    float edgeHalfHeight = 0;
    if (absoluteAmount < 1.0f) {
      edgeHalfHeight = eyeLook.shapePower == 2.0f ? sqrtf(1.0f - absoluteAmount * absoluteAmount)
                                                  : powf(1.0f - powf(absoluteAmount, eyeLook.shapePower), 1.0f / eyeLook.shapePower);
    }
    float lift = outerAmount * radiusX * eyeLook.outerLift * tiltScale;
    columnEdge[columnIndex] = edgeHalfHeight;
    columnOuter[columnIndex] = outerAmount;
    columnEyeTop[columnIndex] = centerY - lift - radiusY * edgeHalfHeight;
    columnTop[columnIndex] = centerY - lift - upperReach * edgeHalfHeight;
    columnBottom[columnIndex] = centerY - lift * 0.3f + lowerReach * edgeHalfHeight;
  }

  // Winged liner: from the outer corner out and up
  const float wingStartX = centerX + outward * radiusX * 0.97f;
  const float wingStartY = centerY - radiusX * eyeLook.outerLift * tiltScale - 0.5f;
  const float wingEndX = wingStartX + outward * eyeLook.wingLength * panelWidth;
  const float wingEndY = wingStartY - eyeLook.wingRise * panelHeight;

  for (int rowIndex = 0; rowIndex < panelHeight; rowIndex++) {
    float pixelY = rowIndex + 0.5f;
    for (int columnIndex = 0; columnIndex < panelWidth; columnIndex++) {
      float pixelX = columnIndex + 0.5f;
      float edgeHalfHeight = columnEdge[columnIndex];
      uint16_t pixelColor = 0;

      if (eyeLook.cartoon) {
        // Squash toward the centre line; iris and pupil squash with the eye
        float sampleY = centerY + (pixelY - centerY) / squash;
        if (edgeHalfHeight > 0.05f && fabsf(sampleY - centerY) <= radiusY * edgeHalfHeight) {
          float irisDistance = hypotf(pixelX - irisCenterX, sampleY - irisCenterY);
          if (hypotf(pixelX - highlightX, sampleY - highlightY) < sparkleSize ||
              hypotf(pixelX - secondHighlightX, sampleY - secondHighlightY) < sparkleSize * 0.5f) pixelColor = sparkleColor;
          else if (irisDistance < pupilRadius) pixelColor = 0;
          else if (irisDistance < irisRadius) pixelColor = scale565(irisColor, 0.9f);
          else pixelColor = whiteColor;
        }
        framePixels[rowIndex * panelWidth + columnIndex] = pixelColor;
        continue;
      }

      float topEdge = columnTop[columnIndex], bottomEdge = columnBottom[columnIndex];
      if (lidAmount > 0.02f && edgeHalfHeight > 0.05f && pixelY >= topEdge && pixelY <= bottomEdge) {
        float irisDistance = hypotf(pixelX - irisCenterX, pixelY - irisCenterY);
        float highlightDistance = hypotf(pixelX - highlightX, pixelY - highlightY);
        if (highlightDistance < sparkleSize) {
          pixelColor = sparkleColor;
        } else if (irisDistance < pupilRadius) {
          pixelColor = 0;
        } else if (irisDistance < irisRadius) {
          // darker rim, brighter toward the pupil, with fine spokes
          float rimShade = 1.0f - 0.55f * ((irisDistance - pupilRadius) / (irisRadius - pupilRadius));
          float spokeShade = 0.85f + 0.15f * sinf(atan2f(pixelY - irisCenterY, pixelX - irisCenterX) * 9.0f);
          pixelColor = scale565(irisColor, rimShade * spokeShade + 0.25f);
        } else {
          pixelColor = (pixelY - topEdge) < 2.5f ? lidShade : whiteColor;   // shaded just under the lid
        }
      } else if (edgeHalfHeight > 0.02f) {
        float outerAmount = columnOuter[columnIndex];
        float heightAboveLid = topEdge - pixelY;                       // > 0 above the lash line
        float linerHere = linerPixels * (0.45f + 0.55f * clamp01((outerAmount + 1.0f) * 0.5f));
        if (heightAboveLid > 0 && heightAboveLid <= linerHere) {
          pixelColor = (lidAmount < 0.2f && eyeLook.lashCount > 0) ? lashColor : linerColor;   // closed: the lash line shows
        } else if (accentPixels > 0 && outerAmount > -0.6f && heightAboveLid > linerHere && heightAboveLid <= linerHere + accentPixels) {
          pixelColor = accentColor;
        } else if (lowerLinerPixels > 0 && outerAmount > -0.7f && pixelY > bottomEdge && pixelY - bottomEdge <= lowerLinerPixels) {
          pixelColor = linerColor;
        } else if (shadowPixels > 0 && heightAboveLid > 0) {
          // eyeshadow: on the lid and up toward the brow, fading upward
          float shadowTop = columnEyeTop[columnIndex] - shadowPixels * (0.6f + 0.4f * edgeHalfHeight);
          if (pixelY >= shadowTop) {
            float fade = clamp01((pixelY - shadowTop) / fmaxf(1.0f, topEdge - shadowTop));
            float strength = 0.25f + 0.75f * fade;
            pixelColor = pack565(eyeLook.shadowRed * strength, eyeLook.shadowGreen * strength, eyeLook.shadowBlue * strength);
          }
        }
      }
      // winged flick
      if (eyeLook.wingLength > 0 && pixelColor == 0) {
        float along;
        float wingDistance = segmentDistance(pixelX, pixelY, wingStartX, wingStartY, wingEndX, wingEndY, along);
        if (wingDistance < linerPixels * 0.55f * (1.15f - 0.9f * along)) pixelColor = linerColor;
      }
      framePixels[rowIndex * panelWidth + columnIndex] = pixelColor;
    }
  }

  // Lashes along the upper lid, longer toward the outer corner, leaning outward.
  // On a closed (or nearly closed) lid they hang down from the lash line.
  if (eyeLook.lashCount > 0) {
    bool lidClosed = lidAmount < 0.2f;
    for (int lashIndex = 0; lashIndex < eyeLook.lashCount; lashIndex++) {
      float spot = (lashIndex + 0.5f) / eyeLook.lashCount;            // 0 inner .. 1 outer
      float outerAmount = -0.3f + 1.22f * spot;
      float baseX = centerX + outward * outerAmount * radiusX;
      int baseColumn = (int)baseX;
      if (baseColumn < 0 || baseColumn >= panelWidth) continue;
      float baseY = columnTop[baseColumn] - linerPixels * (0.45f + 0.55f * clamp01((outerAmount + 1.0f) * 0.5f));
      float lean = 0.2f + 0.75f * spot;                                // radians from vertical
      float lashLength = eyeLook.lashLength * panelHeight * (0.55f + 0.45f * spot) * (lidClosed ? 0.6f : 0.4f + 0.6f * lidAmount);
      float stepX = outward * sinf(lean), stepY = lidClosed ? cosf(lean) : -cosf(lean);
      if (lidClosed) baseY = columnTop[baseColumn] + 0.5f;
      for (float distance = 0.5f; distance <= lashLength; distance += 0.45f) {
        int lashColumn = (int)(baseX + stepX * distance);
        int lashRow = (int)(baseY + stepY * distance);
        if (lashColumn < 0 || lashColumn >= panelWidth || lashRow < 0 || lashRow >= panelHeight) break;
        uint16_t& target = framePixels[lashRow * panelWidth + lashColumn];
        if (target != whiteColor) target = lashColor;
      }
    }
  }
}
