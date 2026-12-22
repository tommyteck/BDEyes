// =====================================================================
//  BD Eyes - Settings.cpp
// =====================================================================
#include "Settings.h"
#include "Config.h"
#include "SharedState.h"
#include "PanelModels.h"
#include <Preferences.h>

static const char* PREFS_NAMESPACE = "bdeyes";
static uint32_t settingsRevision = 1;   // bumps on every save; the web page reloads when it changes

uint32_t Settings::revision() { return settingsRevision; }

// Valid looks only, each at most once, empty slots moved to the end, never all empty
void Settings::tidyPriorities(FrameSettings& settings) {
  uint8_t tidyList[PRIORITY_SLOTS];
  uint8_t tidyCount = 0;
  for (uint8_t slotIndex = 0; slotIndex < PRIORITY_SLOTS; slotIndex++) {
    uint8_t look = settings.priorityLook[slotIndex];
    if (look >= MODE_COUNT) continue;
    bool alreadyListed = false;
    for (uint8_t listedIndex = 0; listedIndex < tidyCount; listedIndex++) alreadyListed |= tidyList[listedIndex] == look;
    if (!alreadyListed) tidyList[tidyCount++] = look;
  }
  if (tidyCount == 0) tidyList[tidyCount++] = MODE_EYES;
  for (uint8_t slotIndex = 0; slotIndex < PRIORITY_SLOTS; slotIndex++) {
    settings.priorityLook[slotIndex] = slotIndex < tidyCount ? tidyList[slotIndex] : LOOK_NONE;
  }
}

void Settings::load(FrameSettings& settings) {
  Preferences prefs;
  prefs.begin(PREFS_NAMESPACE, true);
  settings.panelModel     = prefs.getUChar("panelModel", DEFAULT_PANEL_MODEL);
  settings.panelScan      = prefs.getUChar("panelScan", 0);
  settings.panelDriver    = prefs.getUChar("panelDriver", DEFAULT_PANEL_DRIVER);
  // Row decoder: the model's default until one is saved (added in 2.3.2)
  settings.panelDecoder   = prefs.getUChar("panelDecoder",
                              PANEL_MODELS[settings.panelModel < PANEL_MODEL_COUNT ? settings.panelModel : 0].rowDecoder);
  settings.clockPhaseInvert = prefs.getBool("clkInvert", false);
  settings.side           = prefs.getUChar("side", SIDE_LEFT);
  settings.mode           = prefs.getUChar("mode", MODE_EYES);
  if (prefs.isKey("prio1")) {
    settings.priorityLook[0] = prefs.getUChar("prio1", MODE_GAME);
    settings.priorityLook[1] = prefs.getUChar("prio2", MODE_SPECTRUM);
    settings.priorityLook[2] = prefs.getUChar("prio3", MODE_EYES);
    // Saved before the Flag look (v2.0.0 and earlier): an empty slot was 4, now Flag is 4
    if (!prefs.isKey("prioFmt")) {
      for (uint8_t slotIndex = 0; slotIndex < PRIORITY_SLOTS; slotIndex++) {
        if (settings.priorityLook[slotIndex] == 4) settings.priorityLook[slotIndex] = LOOK_NONE;
      }
    }
  } else {
    // Saved before the priority list: build it from Input + Built In (or the v1.4 "mode")
    bool oldInputAudio;
    uint8_t oldBuiltIn;
    if (prefs.isKey("builtIn")) {
      oldInputAudio = prefs.getBool("inputAudio", false);
      oldBuiltIn    = prefs.getUChar("builtIn", MODE_EYES);
    } else if (prefs.isKey("mode")) {
      oldInputAudio = settings.mode == MODE_SPECTRUM;
      oldBuiltIn    = settings.mode == MODE_SPECTRUM ? (uint8_t)MODE_EYES : settings.mode;
    } else {
      oldInputAudio = true;            // new board: Scoreboard, then RTA, then Eyes
      oldBuiltIn    = MODE_EYES;
    }
    if (oldBuiltIn == MODE_GAME || oldBuiltIn == MODE_SPECTRUM || oldBuiltIn >= MODE_COUNT) oldBuiltIn = MODE_EYES;
    settings.priorityLook[0] = MODE_GAME;
    settings.priorityLook[1] = oldInputAudio ? (uint8_t)MODE_SPECTRUM : oldBuiltIn;
    settings.priorityLook[2] = oldInputAudio ? oldBuiltIn : LOOK_NONE;
  }
  settings.finalHoldMinutes = prefs.getUShort("finalHold", 30);
  settings.silenceDb        = prefs.getChar("silenceDb", -50);
  settings.silenceSeconds   = prefs.getUShort("silenceSec", 10);
  settings.builtInMode      = prefs.getUChar("builtIn", MODE_EYES);
  settings.inputAudio       = false;
  settings.audioTimeoutMs   = prefs.getUShort("audioTimeout", 3000);
  settings.audioLossBuiltIn = prefs.getBool("audioLossBI", true);
  settings.brightness     = prefs.getUChar("bright", DEFAULT_BRIGHTNESS);
  settings.supplyMa       = constrain(prefs.getUShort("supplyMa", DEFAULT_SUPPLY_MA), 500, 20000);
  settings.slideSeconds   = prefs.getUShort("slideSec", DEFAULT_SLIDE_SECONDS);
  settings.slideshowOn    = prefs.getBool("slideOn", DEFAULT_SLIDESHOW_ON);
  settings.eyeColor       = prefs.getUShort("eyeColor", DEFAULT_EYE_COLOR);
  settings.eyeStyle       = prefs.getUChar("eyeStyle", 0);
  settings.flagWave       = prefs.getBool("flagWave", true);
  settings.followPeople   = prefs.getBool("followPpl", true);
  settings.radarMirror    = prefs.getBool("radarMirror", false);
  settings.panelSpacingMm = constrain(prefs.getUShort("panelGapMm", 900), 100, 5000);
  settings.aesGroup       = prefs.getString("aesGroup", DEFAULT_AES67_GROUP);
  settings.aesPort        = prefs.getUShort("aesPort", DEFAULT_AES67_PORT);
  settings.aesChannels    = prefs.getUChar("aesChans", DEFAULT_AES67_CHANNELS);
  settings.spectrumGain   = prefs.getUChar("specGain", DEFAULT_SPECTRUM_GAIN);
  settings.spectrumMirror = prefs.getBool("specMirror", true);
  settings.gameStyle      = prefs.getUChar("gameStyle", GAME_STYLE_FULL);
  settings.eventSeconds   = prefs.getUChar("eventSec", DEFAULT_EVENT_SECONDS);
  settings.hostname       = prefs.getString("hostname", "");
  settings.wifiSsid       = prefs.getString("ssid", "");
  settings.wifiPassword   = prefs.getString("pass", "");
  settings.staticIp       = prefs.getBool("staticIp", false);
  settings.ipAddress      = prefs.getString("ipAddr", "");
  settings.subnetMask     = prefs.getString("subnet", "255.255.255.0");
  settings.gatewayAddress = prefs.getString("gateway", "");
  settings.dnsAddress     = prefs.getString("dns", "");
  prefs.end();

  if (settings.panelModel >= PANEL_MODEL_COUNT) settings.panelModel = DEFAULT_PANEL_MODEL;
  if (settings.panelDriver >= PANEL_DRIVER_COUNT) settings.panelDriver = 0;
  if (settings.panelDecoder >= PANEL_DECODER_COUNT) settings.panelDecoder = 0;
  if (settings.side > SIDE_RIGHT) settings.side = SIDE_LEFT;
  if (settings.audioTimeoutMs < 500) settings.audioTimeoutMs = 500;
  tidyPriorities(settings);
  if (settings.silenceSeconds < 1) settings.silenceSeconds = 1;
  if (settings.silenceDb > -10 || settings.silenceDb < -90) settings.silenceDb = -50;
  if (settings.slideSeconds < 1) settings.slideSeconds = 1;
  if (settings.aesChannels > 64) settings.aesChannels = 0;
}

void Settings::save(const FrameSettings& settings) {
  settingsRevision++;
  Preferences prefs;
  prefs.begin(PREFS_NAMESPACE, false);
  prefs.putUChar("panelModel", settings.panelModel);
  prefs.putUChar("panelScan", settings.panelScan);
  prefs.putUChar("panelDriver", settings.panelDriver);
  prefs.putUChar("panelDecoder", settings.panelDecoder);
  prefs.putBool("clkInvert", settings.clockPhaseInvert);
  prefs.putUChar("side", settings.side);
  prefs.putUChar("prio1", settings.priorityLook[0]);
  prefs.putUChar("prio2", settings.priorityLook[1]);
  prefs.putUChar("prio3", settings.priorityLook[2]);
  prefs.putUChar("prioFmt", 2);   // priority values with the Flag look (none = 5)
  prefs.putUShort("finalHold", settings.finalHoldMinutes);
  prefs.putChar("silenceDb", settings.silenceDb);
  prefs.putUShort("silenceSec", settings.silenceSeconds);
  prefs.putUShort("audioTimeout", settings.audioTimeoutMs);
  prefs.putUChar("bright", settings.brightness);
  prefs.putUShort("slideSec", settings.slideSeconds);
  prefs.putBool("slideOn", settings.slideshowOn);
  prefs.putUShort("eyeColor", settings.eyeColor);
  prefs.putUChar("eyeStyle", settings.eyeStyle);
  prefs.putBool("flagWave", settings.flagWave);
  prefs.putBool("followPpl", settings.followPeople);
  prefs.putBool("radarMirror", settings.radarMirror);
  prefs.putUShort("panelGapMm", settings.panelSpacingMm);
  prefs.putUShort("supplyMa", settings.supplyMa);
  prefs.putString("aesGroup", settings.aesGroup);
  prefs.putUShort("aesPort", settings.aesPort);
  prefs.putUChar("aesChans", settings.aesChannels);
  prefs.putUChar("specGain", settings.spectrumGain);
  prefs.putBool("specMirror", settings.spectrumMirror);
  prefs.putUChar("gameStyle", settings.gameStyle);
  prefs.putUChar("eventSec", settings.eventSeconds);
  prefs.end();
}

void Settings::saveWifi(const String& ssid, const String& password) {
  settingsRevision++;
  Preferences prefs;
  prefs.begin(PREFS_NAMESPACE, false);
  prefs.putString("ssid", ssid);
  prefs.putString("pass", password);
  prefs.end();
}

void Settings::saveAddressing(const FrameSettings& settings) {
  settingsRevision++;
  Preferences prefs;
  prefs.begin(PREFS_NAMESPACE, false);
  prefs.putBool("staticIp", settings.staticIp);
  prefs.putString("ipAddr", settings.ipAddress);
  prefs.putString("subnet", settings.subnetMask);
  prefs.putString("gateway", settings.gatewayAddress);
  prefs.putString("dns", settings.dnsAddress);
  prefs.end();
}

void Settings::saveAll(const FrameSettings& settings) {
  save(settings);
  saveWifi(settings.wifiSsid, settings.wifiPassword);
  saveAddressing(settings);
  Preferences prefs;
  prefs.begin(PREFS_NAMESPACE, false);
  prefs.putString("hostname", settings.hostname);
  prefs.end();
}

void Settings::factoryReset() {
  Preferences prefs;
  prefs.begin(PREFS_NAMESPACE, false);
  prefs.clear();
  prefs.end();
}
