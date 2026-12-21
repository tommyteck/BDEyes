// =====================================================================
//  BD Eyes - WebPortal.h
//  WiFi (station with setup-AP fallback), mDNS and the web UI / API.
// =====================================================================
#pragma once
#include <Arduino.h>
#include "Settings.h"

namespace WebPortal {
  // Connects to WiFi (or starts the setup access point) and starts the
  // web server. Returns the address text to show on the panel.
  String begin(FrameSettings& settings);
  void handle();          // call every loop()
  bool inSetupMode();
  String hostLabel();     // "bdeyes-left" or the setup AP name (fits the panel)
}
