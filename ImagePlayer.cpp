// =====================================================================
//  BD Eyes - ImagePlayer.cpp
// =====================================================================
#include "ImagePlayer.h"
#include "Config.h"
#include "Panel.h"
#include "SharedState.h"
#include "ImageFormat.h"
#include <LittleFS.h>
#include <algorithm>

static inline bool timeReached(uint32_t nowMs, uint32_t targetMs) {
  return (int32_t)(nowMs - targetMs) >= 0;
}

String ImagePlayer::baseOf(const String& fileName) {
  String baseName = fileName;
  if (baseName.endsWith(".tti")) baseName.remove(baseName.length() - 4);
  if (baseName.endsWith("_L") || baseName.endsWith("_R")) baseName.remove(baseName.length() - 2);
  return baseName;
}

void ImagePlayer::rescan() {
  String previousBase = currentBase();
  clip.close();
  allFiles.clear();
  slideNames.clear();

  File folder = LittleFS.open(IMAGE_FOLDER);
  if (folder && folder.isDirectory()) {
    File entry = folder.openNextFile();
    while (entry) {
      String entryName = entry.name();
      int slashPos = entryName.lastIndexOf('/');
      if (slashPos >= 0) entryName = entryName.substring(slashPos + 1);
      if (!entry.isDirectory() && entryName.endsWith(".tti")) {
        // Only images made for this panel size (others stay stored, unused)
        TtiFileHeader fileHeader;
        bool sizeMatches = entry.read((uint8_t*)&fileHeader, sizeof(fileHeader)) == sizeof(fileHeader) &&
                           fileHeader.width == Panel::width() && fileHeader.height == Panel::height();
        if (sizeMatches) allFiles.push_back(entryName);
      }
      entry.close();
      entry = folder.openNextFile();
    }
    folder.close();
  }
  std::sort(allFiles.begin(), allFiles.end());

  for (const String& fileName : allFiles) {
    String baseName = baseOf(fileName);
    if (std::find(slideNames.begin(), slideNames.end(), baseName) == slideNames.end()) {
      slideNames.push_back(baseName);
    }
  }

  currentIndex = 0;
  for (size_t listIndex = 0; listIndex < slideNames.size(); listIndex++) {
    if (slideNames[listIndex] == previousBase) currentIndex = listIndex;
  }
  emptyShown = false;
  openFailures = 0;
  Serial.printf("[Images] %u file(s), %u slide(s)\n", (unsigned)allFiles.size(), (unsigned)slideNames.size());
}

String ImagePlayer::currentBase() const {
  if (slideNames.empty() || currentIndex >= slideNames.size()) return "";
  return slideNames[currentIndex];
}

bool ImagePlayer::fileExists(const String& fileName) const {
  return std::find(allFiles.begin(), allFiles.end(), fileName) != allFiles.end();
}

String ImagePlayer::fileForBase(const String& baseName) const {
  String ownSide   = baseName + (panelSide == SIDE_LEFT ? "_L.tti" : "_R.tti");
  String plainFile = baseName + ".tti";
  String otherSide = baseName + (panelSide == SIDE_LEFT ? "_R.tti" : "_L.tti");
  if (fileExists(ownSide)) return ownSide;
  if (fileExists(plainFile)) return plainFile;
  if (fileExists(otherSide)) return otherSide;   // only one half uploaded: show it anyway
  return "";
}

bool ImagePlayer::openCurrent() {
  String fileName = fileForBase(currentBase());
  if (fileName.isEmpty()) return false;
  if (!clip.open(String(IMAGE_FOLDER) + "/" + fileName, Panel::width(), Panel::height())) return false;
  imageStartedMs = millis();
  openFailures = 0;
  Serial.printf("[Images] Showing %s (%u frames)\n", fileName.c_str(), clip.frameCount());
  return true;
}

bool ImagePlayer::showBase(const String& requestedName) {
  String baseName = baseOf(requestedName);
  for (size_t listIndex = 0; listIndex < slideNames.size(); listIndex++) {
    if (slideNames[listIndex] == baseName) {
      clip.close();
      currentIndex = listIndex;
      showCounter++;
      return openCurrent();
    }
  }
  return false;
}

void ImagePlayer::next() {
  if (slideNames.empty()) return;
  clip.close();
  currentIndex = (currentIndex + 1) % slideNames.size();
  showCounter++;
  openCurrent();
}

void ImagePlayer::restart() {
  emptyShown = false;
  if (clip.isOpen()) {
    clip.restart();
    imageStartedMs = millis();
  }
}

void ImagePlayer::update(const FrameSettings& settings, bool leaderControlsSlides, const String& idleText) {
  uint32_t nowMs = millis();

  if (slideNames.empty()) {
    if (!emptyShown) {
      Panel::showMessage("No images", "Upload at", idleText);
      emptyShown = true;
    }
    return;
  }
  emptyShown = false;

  if (!clip.isOpen() && !openCurrent()) {
    openFailures++;
    if (openFailures >= slideNames.size()) {
      Panel::showMessage("Bad image", "files", idleText);
      openFailures = 0;
      return;
    }
    currentIndex = (currentIndex + 1) % slideNames.size();
    return;
  }

  // Slideshow: advance after the hold time, at the end of an animation loop
  bool holdTimeOver = !leaderControlsSlides && settings.slideshowOn && slideNames.size() > 1 &&
      timeReached(nowMs, imageStartedMs + (uint32_t)settings.slideSeconds * 1000UL);
  if (holdTimeOver && clip.atLoopStart()) {
    next();
    return;
  }

  if (clip.advance(nowMs)) {
    Panel::blit(clip.pixels(), clip.width(), clip.height(), 0, 0);
    Panel::show();
  }
}
