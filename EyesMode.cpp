// =====================================================================
//  BD Eyes - EyesMode.cpp
// =====================================================================
#include "EyesMode.h"
#include "EyeStyles.h"
#include "Panel.h"
#include <math.h>
#include <string.h>

// The looks and their timing are in EyeStyles.*; this file moves the eyes.

// Wink: close, hold, open
static const uint32_t WINK_CLOSE_MS = 120, WINK_HOLD_MS = 260, WINK_OPEN_MS = 200;
// Cartoon's startled stare
static const uint32_t SURPRISE_MS = 900;

static inline bool timeReached(uint32_t nowMs, uint32_t targetMs) {
  return (int32_t)(nowMs - targetMs) >= 0;
}

// Lid openness (1 open .. 0 closed) for a close / hold / open motion started at startMs
static float lidCurve(uint32_t sinceMs, uint32_t closeMs, uint32_t holdMs, uint32_t openMs) {
  if (sinceMs < closeMs) return 1.0f - (float)sinceMs / closeMs;
  if (sinceMs < closeMs + holdMs) return 0.0f;
  if (sinceMs < closeMs + holdMs + openMs) return (float)(sinceMs - closeMs - holdMs) / openMs;
  return 1.0f;
}

void EyesMode::pickNextGlance(uint32_t nowMs) {
  // Mostly small moves near the centre, sometimes a big look to the side
  const EyeLook& eyeLook = EyeStyles::look(lastStyle);
  bool bigLook = random(100) < eyeLook.bigLookPercent;
  float spread = bigLook ? 1.0f : 0.45f;
  targetGazeX = (random(-100, 101) / 100.0f) * spread;
  targetGazeY = (random(-100, 101) / 100.0f) * spread * 0.8f;
  if (random(100) < 20) { targetGazeX = 0; targetGazeY = 0; }   // back to straight ahead
  nextGlanceMs = nowMs + random(eyeLook.glanceMinMs, eyeLook.glanceMaxMs);
}

EyeState EyesMode::animate(uint32_t nowMs, uint16_t irisColor, uint8_t style, const FollowGaze* follow) {
  if (style >= EYE_STYLE_COUNT) style = EYE_CLASSIC;
  const EyeLook& eyeLook = EyeStyles::look(style);
  if (style != lastStyle) {
    lastStyle = style;
    nextGlanceMs = nowMs;
    nextWinkMs = eyeLook.winkGapMinS ? nowMs + random(eyeLook.winkGapMinS, eyeLook.winkGapMaxS + 1) * 1000UL : 0;
    nextSurpriseMs = eyeLook.surpriseGapMinS ? nowMs + random(eyeLook.surpriseGapMinS, eyeLook.surpriseGapMaxS + 1) * 1000UL : 0;
    winkSide = 0;
    surpriseActive = false;
  }
  bool followingNow = follow && follow->active;
  float glanceSpeed = eyeLook.glanceSpeed;
  if (followingNow) {
    // Look at the person, with now and then a small look around their face
    if (!wasFollowing || timeReached(nowMs, nextGlanceMs)) {
      bool smallLook = wasFollowing && random(100) < 35;
      glanceOffsetX = smallLook ? random(-12, 13) / 100.0f : 0;
      glanceOffsetY = smallLook ? random(-10, 11) / 100.0f : 0;
      nextGlanceMs = nowMs + random(700, 2200);
    }
    targetGazeX = constrain(follow->gazeX + glanceOffsetX, -1.0f, 1.0f);
    targetGazeY = constrain(follow->gazeY + glanceOffsetY, -1.0f, 1.0f);
    vergence += (follow->vergence - vergence) * 0.2f;
    glanceSpeed = fmaxf(glanceSpeed, 0.2f);   // smooth pursuit, whatever the style
  } else {
    if (wasFollowing) nextGlanceMs = nowMs + random(600, 1500);   // keep looking a moment, then wander
    if (timeReached(nowMs, nextGlanceMs)) pickNextGlance(nowMs);
    vergence += (0 - vergence) * 0.1f;
  }
  wasFollowing = followingNow;

  // Saccade: close part of the gap each frame (slow and languid for some styles)
  gazeX += (targetGazeX - gazeX) * glanceSpeed;
  gazeY += (targetGazeY - gazeY) * glanceSpeed;

  // Blink timing (no blink in the middle of a wink)
  if (timeReached(nowMs, nextBlinkMs) && winkSide == 0) {
    blinkStartMs = nowMs;
    if (doubleBlinkPending) {
      doubleBlinkPending = false;
      nextBlinkMs = nowMs + random(eyeLook.blinkGapMinMs, eyeLook.blinkGapMaxMs);
    } else if (random(100) < 15) {
      doubleBlinkPending = true;
      nextBlinkMs = nowMs + eyeLook.blinkCloseMs + eyeLook.blinkHoldMs + eyeLook.blinkOpenMs + 80;
    } else {
      nextBlinkMs = nowMs + random(eyeLook.blinkGapMinMs, eyeLook.blinkGapMaxMs);
    }
  }
  float lidAmount = lidCurve(nowMs - blinkStartMs, eyeLook.blinkCloseMs, eyeLook.blinkHoldMs, eyeLook.blinkOpenMs);
  // Eyes narrow slightly when looking down
  if (gazeY > 0) lidAmount *= 1.0f - gazeY * 0.25f;

  // Wink: one eye, now and then
  uint8_t winkLid = 255;
  if (nextWinkMs && timeReached(nowMs, nextWinkMs) && winkSide == 0) {
    winkSide = random(1, 3);
    winkStartMs = nowMs;
    nextWinkMs = nowMs + random(eyeLook.winkGapMinS, eyeLook.winkGapMaxS + 1) * 1000UL;
  }
  if (winkSide) {
    uint32_t sinceWinkMs = nowMs - winkStartMs;
    if (sinceWinkMs >= WINK_CLOSE_MS + WINK_HOLD_MS + WINK_OPEN_MS) winkSide = 0;
    else winkLid = (uint8_t)(lidCurve(sinceWinkMs, WINK_CLOSE_MS, WINK_HOLD_MS, WINK_OPEN_MS) * 255.0f);
  }

  // Startled stare: eyes widen, pupils shrink, gaze snaps to the front
  float surpriseAmount = 0;
  if (nextSurpriseMs && timeReached(nowMs, nextSurpriseMs) && !surpriseActive) {
    surpriseActive = true;
    surpriseStartMs = nowMs;
    nextSurpriseMs = nowMs + random(eyeLook.surpriseGapMinS, eyeLook.surpriseGapMaxS + 1) * 1000UL;
    targetGazeX = 0; targetGazeY = 0;
  }
  if (surpriseActive) {
    uint32_t sinceSurpriseMs = nowMs - surpriseStartMs;
    if (sinceSurpriseMs >= SURPRISE_MS) surpriseActive = false;
    else surpriseAmount = sinceSurpriseMs < 120 ? sinceSurpriseMs / 120.0f
                        : (sinceSurpriseMs > SURPRISE_MS - 250 ? (SURPRISE_MS - sinceSurpriseMs) / 250.0f : 1.0f);
  }

  // Pupils breathe slowly
  float pupilWave = 0.5f + 0.5f * sinf(nowMs / 2300.0f);

  EyeState eyeState;
  eyeState.gazeX = (int8_t)constrain(gazeX * 100.0f, -100.0f, 100.0f);
  eyeState.gazeY = (int8_t)constrain(gazeY * 100.0f, -100.0f, 100.0f);
  eyeState.lidOpen = (uint8_t)constrain(lidAmount * 255.0f, 0.0f, 255.0f);
  eyeState.pupilSize = (uint8_t)(pupilWave * 255.0f);
  eyeState.irisColor = irisColor;
  eyeState.style = style;
  eyeState.winkSide = winkSide;
  eyeState.winkLid = winkLid;
  eyeState.surprise = (uint8_t)(surpriseAmount * 255.0f);
  eyeState.vergence = (int8_t)constrain(vergence * 100.0f, -100.0f, 100.0f);
  return eyeState;
}

void EyesMode::render(const EyeState& eyeState, uint8_t side) {
  if (side == lastSide && memcmp(&eyeState, &lastRendered, sizeof(EyeState)) == 0) return;
  lastRendered = eyeState;
  lastSide = side;
  // The wink closes only the eye on the chosen panel
  bool winkingHere = eyeState.winkSide == side + 1;
  // each eye turns in by the vergence for someone close: Left eye to the right, Right eye to the left
  int eyeGazeX = eyeState.gazeX + (side == SIDE_LEFT ? eyeState.vergence : -eyeState.vergence);
  eyeGazeX = constrain(eyeGazeX, -100, 100);
  EyeStyles::drawEye(Panel::frameBuffer(), Panel::width(), Panel::height(), side, eyeState.style,
                     (int8_t)eyeGazeX, eyeState.gazeY, eyeState.lidOpen, eyeState.pupilSize, eyeState.irisColor,
                     winkingHere ? eyeState.winkLid : 255, eyeState.surprise);
  Panel::show();
}
