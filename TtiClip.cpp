// =====================================================================
//  BD Eyes - TtiClip.cpp
// =====================================================================
#include "TtiClip.h"
#include "ImageFormat.h"
#include <LittleFS.h>
#include <algorithm>

static const uint16_t MIN_FRAME_DELAY_MS = 20;

static inline bool timeReached(uint32_t nowMs, uint32_t targetMs) {
  return (int32_t)(nowMs - targetMs) >= 0;
}

TtiClip::~TtiClip() {
  close();
  free(framePixels);
}

bool TtiClip::open(const String& path, uint16_t expectedWidth, uint16_t expectedHeight) {
  close();
  clipFile = LittleFS.open(path, "r");
  if (!clipFile) return false;

  TtiFileHeader fileHeader;
  bool headerValid =
      clipFile.read((uint8_t*)&fileHeader, sizeof(fileHeader)) == sizeof(fileHeader) &&
      memcmp(fileHeader.magic, TTI_MAGIC, 4) == 0 &&
      fileHeader.width > 0 && fileHeader.height > 0 && fileHeader.frameCount > 0 &&
      (expectedWidth == 0 || fileHeader.width == expectedWidth) &&
      (expectedHeight == 0 || fileHeader.height == expectedHeight);
  if (headerValid) {
    uint32_t expectedSize = sizeof(TtiFileHeader) +
        (uint32_t)fileHeader.frameCount * ttiFrameStride(fileHeader.width, fileHeader.height);
    headerValid = clipFile.size() >= expectedSize;
  }
  if (!headerValid) {
    Serial.printf("[Clip] Invalid image: %s\n", path.c_str());
    clipFile.close();
    return false;
  }

  size_t neededPixels = (size_t)fileHeader.width * fileHeader.height;
  if (neededPixels > bufferPixels) {
    free(framePixels);
    framePixels = (uint16_t*)malloc(neededPixels * 2);
    bufferPixels = framePixels ? neededPixels : 0;
    if (!framePixels) {
      clipFile.close();
      return false;
    }
  }

  clipPath = path;
  clipWidth = fileHeader.width;
  clipHeight = fileHeader.height;
  clipFrameCount = fileHeader.frameCount;
  restart();
  return true;
}

void TtiClip::close() {
  if (clipFile) clipFile.close();
  clipFrameCount = 0;
  clipPath = "";
}

void TtiClip::restart() {
  nextFrameIndex = 0;
  nextFrameMs = millis();
  stillShown = false;
}

bool TtiClip::loadFrame(uint16_t frameNumber, uint16_t& delayMsOut) {
  uint32_t pixelBytes = (uint32_t)clipWidth * clipHeight * 2;
  uint32_t framePos = sizeof(TtiFileHeader) + (uint32_t)frameNumber * ttiFrameStride(clipWidth, clipHeight);
  if (!clipFile.seek(framePos)) return false;
  TtiFrameHeader frameHeader;
  if (clipFile.read((uint8_t*)&frameHeader, sizeof(frameHeader)) != sizeof(frameHeader)) return false;
  if (clipFile.read((uint8_t*)framePixels, pixelBytes) != pixelBytes) return false;
  delayMsOut = std::max<uint16_t>(frameHeader.delayMs, MIN_FRAME_DELAY_MS);
  return true;
}

bool TtiClip::advance(uint32_t nowMs) {
  if (!clipFile) return false;
  if (clipFrameCount == 1) {
    if (stillShown) return false;
    uint16_t unusedDelayMs = 0;
    stillShown = loadFrame(0, unusedDelayMs);
    return stillShown;
  }
  if (!timeReached(nowMs, nextFrameMs)) return false;
  uint16_t frameDelayMs = 0;
  if (!loadFrame(nextFrameIndex, frameDelayMs)) return false;
  nextFrameMs = nowMs + frameDelayMs;
  nextFrameIndex = (nextFrameIndex + 1) % clipFrameCount;
  return true;
}
