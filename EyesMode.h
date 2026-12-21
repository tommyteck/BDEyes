// =====================================================================
//  BD Eyes - EyesMode.h
//  Built-in eyes: blink, glance around, pupils breathe, in one of the
//  styles in EyeStyles.h (Classic, Bette Davis, Cleopatra, Sexy, Cartoon).
//  The Left board animates the pose and sends it to the Right board, so
//  both eyes always look the same way and blink together.
// =====================================================================
#pragma once
#include <Arduino.h>
#include "SharedState.h"

// Where to look while following someone (from the radar): -1..1 like the gaze, and
// how far each eye turns in for someone close (Left eye gazeX + vergence)
struct FollowGaze {
  bool  active;
  float gazeX, gazeY, vergence;
};

class EyesMode {
public:
  // Leader (or a board with no leader): move the eyes on its own, or follow someone
  EyeState animate(uint32_t nowMs, uint16_t irisColor, uint8_t style, const FollowGaze* follow = nullptr);

  // Draw one eye for this side. Right eye is the mirror image of the left.
  void render(const EyeState& eyeState, uint8_t side);
  void invalidate() { lastSide = 255; }   // force the next render

private:
  void pickNextGlance(uint32_t nowMs);

  // gaze motion
  float    gazeX = 0, gazeY = 0;             // current, -1..1
  float    targetGazeX = 0, targetGazeY = 0;
  float    vergence = 0;                     // -1..1, + = eyes turn in
  bool     wasFollowing = false;
  float    glanceOffsetX = 0, glanceOffsetY = 0;   // small looks around the followed face
  uint32_t nextGlanceMs = 0;
  // blink
  uint32_t blinkStartMs = 0;
  uint32_t nextBlinkMs = 1500;
  bool     doubleBlinkPending = false;
  // wink and startled stare (styles that have them)
  uint32_t nextWinkMs = 0, winkStartMs = 0;
  uint8_t  winkSide = 0;
  uint32_t nextSurpriseMs = 0, surpriseStartMs = 0;
  bool     surpriseActive = false;
  uint8_t  lastStyle = 255;
  // last pose rendered (skip identical frames)
  EyeState lastRendered = { 127, 127, 0, 0, 0, 255, 0, 0, 0, 0 };
  uint8_t  lastSide = 255;
};
