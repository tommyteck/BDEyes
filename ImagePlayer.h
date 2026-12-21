// =====================================================================
//  BD Eyes - ImagePlayer.h
//  Images mode: slideshow of the .tti files in /img.
//
//  Left / Right pairs: "name_L.tti" plays on the Left panel and
//  "name_R.tti" on the Right panel; a plain "name.tti" plays on both.
//  The slideshow steps through the base names ("name").
// =====================================================================
#pragma once
#include <Arduino.h>
#include <vector>
#include "TtiClip.h"
#include "Settings.h"

class ImagePlayer {
public:
  void begin(uint8_t side) { panelSide = side; }

  void rescan();
  const std::vector<String>& fileNames() const { return allFiles; }
  const std::vector<String>& baseNames() const { return slideNames; }

  String currentBase() const;
  uint16_t changeCounter() const { return showCounter; }   // bumps on every image change

  bool showBase(const String& baseName);        // jump to an image (base or file name)
  void next();
  void closeCurrent() { clip.close(); }         // before deleting / replacing files
  void restart();                               // re-draw after another mode used the panel

  // leaderControlsSlides: Right board lets Left pick the image
  void update(const FrameSettings& settings, bool leaderControlsSlides, const String& idleText);

  static String baseOf(const String& fileName);

private:
  bool openCurrent();
  String fileForBase(const String& baseName) const;
  bool fileExists(const String& fileName) const;

  uint8_t  panelSide = 0;
  std::vector<String> allFiles;     // every .tti in /img
  std::vector<String> slideNames;   // unique base names
  size_t   currentIndex = 0;
  uint16_t showCounter = 0;
  TtiClip  clip;
  uint32_t imageStartedMs = 0;
  bool     emptyShown = false;
  uint8_t  openFailures = 0;
};
