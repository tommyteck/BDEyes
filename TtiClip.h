// =====================================================================
//  BD Eyes - TtiClip.h
//  Plays one .tti file (still or animation) frame by frame from LittleFS.
// =====================================================================
#pragma once
#include <Arduino.h>
#include <FS.h>

class TtiClip {
public:
  ~TtiClip();
  // expectedWidth / expectedHeight = 0 accepts any size
  bool open(const String& path, uint16_t expectedWidth = 0, uint16_t expectedHeight = 0);
  void close();
  bool isOpen() const { return clipFile; }
  void restart();

  // Loads the next frame when it is due. Returns true when a new frame
  // is in pixels(). A still image returns true once after open/restart.
  bool advance(uint32_t nowMs);

  const uint16_t* pixels() const { return framePixels; }
  uint16_t width() const { return clipWidth; }
  uint16_t height() const { return clipHeight; }
  uint16_t frameCount() const { return clipFrameCount; }
  bool atLoopStart() const { return nextFrameIndex == 0; }   // a full loop has played
  const String& path() const { return clipPath; }

private:
  bool loadFrame(uint16_t frameNumber, uint16_t& delayMsOut);

  File     clipFile;
  String   clipPath;
  uint16_t clipWidth = 0;
  uint16_t clipHeight = 0;
  uint16_t clipFrameCount = 0;
  uint16_t nextFrameIndex = 0;
  uint32_t nextFrameMs = 0;
  bool     stillShown = false;
  uint16_t* framePixels = nullptr;
  size_t   bufferPixels = 0;
};
