// =====================================================================
//  BD Eyes - Settings.h
//  Persistent settings stored in NVS (Preferences).
// =====================================================================
#pragma once
#include <Arduino.h>
#include "SharedState.h"

static const uint8_t PRIORITY_SLOTS = 3;
static const uint8_t LOOK_NONE = MODE_COUNT;   // an empty priority slot

struct FrameSettings {
  // Panel hardware (applied at start-up)
  uint8_t  panelModel;      // index into PANEL_MODELS
  uint8_t  panelScan;       // 0 = model default, else 1/N (16, 20, 24, 32)
  uint8_t  panelDriver;     // index into PANEL_DRIVER_NAMES
  uint8_t  panelDecoder;    // index into PANEL_DECODER_NAMES (row decoder)
  bool     clockPhaseInvert;
  // Role / mode
  uint8_t  side;            // PanelSide
  // Content: a priority list of looks. The first one that is active is shown:
  //   Scoreboard   from Pregame until finalHoldMinutes after Final
  //   RTA Spectrum while network audio is arriving and not silent
  //   Eyes, Images always
  // If none is active, the last look in the list shows. LOOK_NONE = empty slot.
  uint8_t  priorityLook[PRIORITY_SLOTS];
  uint16_t finalHoldMinutes;// Scoreboard stays this long after Final
  int8_t   silenceDb;       // audio below this level (dBFS) counts as silent
  uint16_t silenceSeconds;  // RTA hands over after this long silent
  uint16_t audioTimeoutMs;  // no packets for this long = stream lost
  // Runtime (not saved as a choice): the look shown now, set every loop
  uint8_t  mode;            // DisplayMode
  bool     inputAudio;      // mode == MODE_SPECTRUM (the RTA is on screen)
  // Older settings, read once to build the priority list (v1.8.1 and earlier)
  uint8_t  builtInMode;
  bool     audioLossBuiltIn;
  uint8_t  brightness;
  uint16_t supplyMa;        // this board's panel supply, mA at 5 V (power meter full scale)
  // Images
  uint16_t slideSeconds;
  bool     slideshowOn;
  // Eyes
  uint16_t eyeColor;        // RGB565
  uint8_t  eyeStyle;        // EyeStyle: 0 Classic, 1 Bette Davis, 2 Cleopatra, 3 Sexy, 4 Cartoon
  bool     flagWave;        // the US flag waves (false = still)
  // Follow people (HLK-LD2450 radar on the Left board)
  bool     followPeople;    // the eyes look at the person the radar sees
  bool     radarMirror;     // swap the radar's left and right (mounted the other way up)
  uint16_t panelSpacingMm;  // centre of the Left panel to centre of the Right panel
  // Spectrum (AES67)
  String   aesGroup;
  uint16_t aesPort;
  uint8_t  aesChannels;     // channels in the stream, 0 = detect from the stream
  uint8_t  spectrumGain;    // 0-100
  bool     spectrumMirror;  // bass meets in the middle
  // Game
  uint8_t  gameStyle;       // GameStyle
  uint8_t  eventSeconds;
  // Network
  String   hostname;        // empty = bdeyes-left / bdeyes-right
  // WiFi
  String   wifiSsid;
  String   wifiPassword;
  // Addressing (used on Ethernet and WiFi alike)
  bool     staticIp;
  String   ipAddress;
  String   subnetMask;
  String   gatewayAddress;
  String   dnsAddress;
};

namespace Settings {
  void tidyPriorities(FrameSettings& settings); // valid looks, no repeats, at least one
  void load(FrameSettings& settings);
  void save(const FrameSettings& settings);     // everything except WiFi
  void saveWifi(const String& ssid, const String& password);
  void saveAddressing(const FrameSettings& settings);
  void saveAll(const FrameSettings& settings);  // everything, WiFi and addressing included
  void factoryReset();                          // erase every setting
  uint32_t revision();                          // changes whenever settings are saved
}
