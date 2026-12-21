// =====================================================================
//  BD Eyes - SpectrumMode.h
//  Audio spectrum bars from the AES67 stream.
//  Left board shows channel 1, Right board channel 2. With "mirror" on,
//  the bass bands meet in the middle between the two panels.
// =====================================================================
#pragma once
#include <Arduino.h>
#include "Aes67Receiver.h"
#include "Settings.h"

class SpectrumMode {
public:
  void enter(const FrameSettings& settings);   // joins the stream
  void leave();                                // leaves it (saves WiFi airtime)
  void update(const FrameSettings& settings, const String& idleText);

private:
  float    barLevels[Aes67Receiver::BAND_COUNT] = { 0 };
  float    peakLevels[Aes67Receiver::BAND_COUNT] = { 0 };
  uint32_t peakHeldUntil[Aes67Receiver::BAND_COUNT] = { 0 };
  uint32_t lastFrameMs = 0;
  bool     noSignalShown = false;
  bool     active = false;
};
