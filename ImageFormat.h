// =====================================================================
//  BD Eyes - ImageFormat.h
//  ".tti" file layout (TomTek image). The web page converts any
//  JPG / PNG / GIF / WebP to this format in the browser, so the ESP32
//  never has to decode or scale images.
//
//  All values little-endian.
//    0  char[4]  magic "TTI1"
//    4  uint16   width
//    6  uint16   height
//    8  uint16   frameCount
//   10  uint16   reserved
//   12  frames...  each frame:
//         uint16  delayMs
//         uint16  reserved
//         uint16  pixels[width * height]   (RGB565, row by row)
// =====================================================================
#pragma once
#include <stdint.h>

static const char TTI_MAGIC[4] = { 'T', 'T', 'I', '1' };

struct __attribute__((packed)) TtiFileHeader {
  char     magic[4];
  uint16_t width;
  uint16_t height;
  uint16_t frameCount;
  uint16_t reserved;
};

struct __attribute__((packed)) TtiFrameHeader {
  uint16_t delayMs;
  uint16_t reserved;
};

inline uint32_t ttiFrameStride(uint16_t width, uint16_t height) {
  return sizeof(TtiFrameHeader) + (uint32_t)width * height * 2;
}
