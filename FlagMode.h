// =====================================================================
//  BD Eyes - FlagMode.h
//  The US flag: one full flag on each panel at the real 1.9 : 1 proportions
//  (13 stripes, blue canton 2/5 of the length and 7 stripes deep, 50 stars
//  in rows of 6 and 5), centred on the panel. It can wave gently, more
//  towards the fly end than at the pole. Both panels wave in step: the time
//  comes from Left's clock. The web page preview draws the same flag (drawFlag).
//
//  By TomTek Designs
// =====================================================================
#pragma once
#include <Arduino.h>

class FlagMode {
public:
  void invalidate() { lastDrawMs = 0; drawnOnce = false; }
  // clockMs: Left's clock (so both panels wave together); wave off = a still flag
  void render(uint32_t clockMs, bool wave);

private:
  uint32_t lastDrawMs = 0;
  bool     drawnOnce = false;
};
