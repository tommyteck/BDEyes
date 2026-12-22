// =====================================================================
//  BD Eyes
//  Two Waveshare RGB-Matrix HUB75 panels (model picked on the web page:
//  96x48, 64x64, 64x32 or 80x40), each on its own Waveshare
//  ESP32-S3-RGB-Matrix board: Left and Right.
//
//  Modes
//    Images    slideshow of uploaded JPG / PNG / GIF / WebP (Left/Right pairs)
//    Eyes      built-in eyes that blink and look around, in sync
//    Spectrum  audio spectrum from an AES67 (Dante / Q-SYS) stream
//    Game      team logos + live score pushed in by Q-SYS
//
//  Network: Ethernet when a cable is linked (ESP32-S3-ETH), else WiFi,
//  else a setup access point.
//
//  Same firmware on both boards. Pick Left or Right on the web page.
//  Left leads: its web page controls both panels and it streams the
//  show state to Right over UDP.
//
//  BOOT button: short press = next mode, hold 3 s = network back to DHCP.
//
//  By TomTek Designs
// =====================================================================
#include <Arduino.h>
#include <LittleFS.h>
#include "Config.h"
#include "SharedState.h"
#include "Settings.h"
#include "Panel.h"
#include "ImagePlayer.h"
#include "EyesMode.h"
#include "SpectrumMode.h"
#include "GameMode.h"
#include "SyncLink.h"
#include "WebPortal.h"
#include "NetLink.h"
#include "Aes67Receiver.h"
#include "App.h"
#include "TeamInfo.h"
#include "EyeTimeline.h"
#include "FlagMode.h"
#include "PeopleTracker.h"

static FrameSettings frameSettings;
static ImagePlayer   imagePlayer;
static EyesMode      eyesMode;
static SpectrumMode  spectrumMode;
static GameMode      gameMode;
static FlagMode      flagMode;
static PeopleTracker peopleTracker;   // HLK-LD2450 radar: Follow people
static GameState     receivedGame;        // from Q-SYS (Left board)

static uint8_t  currentMode = 255;        // nothing entered yet
static uint8_t  appliedBrightness = 255;
static uint32_t overlayUntilMs = 0;       // boot info / test pattern on screen
static String   panelAddress;

static EyeState latestEyePose = { 0, 0, 255, 128, DEFAULT_EYE_COLOR, 0, 0, 255, 0 };
static uint32_t lastEyeFrameMs = 0;
static EyeTimeline ownEyes;                // Left: the poses it sent, drawn with the same delay as Right
static EyeState  shownEyePose = { 0, 0, 255, 128, DEFAULT_EYE_COLOR, 0, 0, 255, 0, 0 };   // last drawn (live preview)
static uint32_t lastSyncSendMs = 0;
static uint16_t followedImageCounter = 0xFFFF;
static String   runningAudioKey;          // restart the receiver when this changes
static bool     audioListening = false;   // AES67 receiver joined
static bool     audioLost = false;        // RTA on screen, but no stream arriving
// Content priority list (see Settings.h): what it picks, and a look picked by hand
static uint8_t  automaticMode = MODE_EYES;    // first active look in the priority list
static uint8_t  automaticSlot = 0;            // its slot, 1-3 (0 = none active, last look shown)
static uint8_t  manualMode = LOOK_NONE;       // picked by hand (Q-SYS Look, BOOT button, image upload)
static uint8_t  manualBaseline = LOOK_NONE;   // automatic choice when it was picked: a change ends it
static uint32_t finalSinceMs = 0;             // when the game went Final (0 = not Final)
// Both panels switch looks together: Left announces a change SWITCH_LEAD_MS ahead
// (with a countdown in every sync packet), then both switch when it runs out
static const uint32_t SWITCH_LEAD_MS = 300;
static uint8_t  committedMode = LOOK_NONE;    // the look Left shows now (LOOK_NONE until the first loop)
static uint8_t  pendingMode = LOOK_NONE;      // announced next look
static uint32_t pendingSwitchAtMs = 0;
static uint16_t knownNetworkGeneration = 0;

static bool     buttonWasDown = false;
static uint32_t buttonChangedMs = 0;

static const uint32_t EYE_FRAME_INTERVAL_MS = 20;    // 50 fps

static inline bool timeReached(uint32_t nowMs, uint32_t targetMs) {
  return (int32_t)(nowMs - targetMs) >= 0;
}

static void copyText(char* destination, size_t destinationSize, const String& text) {
  memset(destination, 0, destinationSize);
  strncpy(destination, text.c_str(), destinationSize - 1);
}

static String fixedText(const char* text, size_t maxLength) {
  String result;
  for (size_t charIndex = 0; charIndex < maxLength && text[charIndex]; charIndex++) result += text[charIndex];
  return result;
}

// ---------------------------------------------------------------------
//  Content priority list: the first active look is shown
//    Scoreboard    from Pregame until finalHoldMinutes after Final
//    RTA Spectrum  network audio arriving and not silent for silenceSeconds
//    Eyes, Images  always
// ---------------------------------------------------------------------
static const char* LOOK_NAMES[] = { "Images", "Eyes", "RTA Spectrum", "Scoreboard", "Flag" };

static bool gameNeedsScoreboard(const FrameSettings& settings, uint32_t nowMs) {
  switch (receivedGame.phase) {
    case GAME_PRE: case GAME_LIVE: case GAME_RED_ZONE: case GAME_TOUCHDOWN: case GAME_SCORE:
      return true;
    case GAME_FINAL:
      return finalSinceMs != 0 && nowMs - finalSinceMs < (uint32_t)settings.finalHoldMinutes * 60000UL;
    default:
      return false;
  }
}

static bool audioPlaying(const FrameSettings& settings) {
  // levels from a Q-SYS RTA, or this board's own network audio stream
  bool levelsArriving = Aes67Receiver::externalBandsActive() ||
                        (audioListening && Aes67Receiver::millisSinceLastPacket() <= settings.audioTimeoutMs);
  return levelsArriving && Aes67Receiver::millisSinceSound() < (uint32_t)settings.silenceSeconds * 1000UL;
}

static bool lookActive(uint8_t look, const FrameSettings& settings, uint32_t nowMs) {
  if (look == MODE_GAME) return gameNeedsScoreboard(settings, nowMs);
  if (look == MODE_SPECTRUM) return audioPlaying(settings);
  return look < MODE_COUNT;   // Eyes, Images and the Flag are always ready
}

// Why a look is (or isn't) ready, for the web page and Q-SYS
static String lookDetail(uint8_t look, const FrameSettings& settings, uint32_t nowMs) {
  if (look == MODE_GAME) {
    switch (receivedGame.phase) {
      case GAME_PRE:  return "Pregame";
      case GAME_FINAL: {
        uint32_t holdMs = (uint32_t)settings.finalHoldMinutes * 60000UL;
        uint32_t finalForMs = finalSinceMs ? nowMs - finalSinceMs : holdMs;
        if (finalForMs >= holdMs) return "Final, hold over";
        return "Final, off in " + String((holdMs - finalForMs + 59999UL) / 60000UL) + " min";
      }
      case GAME_NONE: return "no game";
      default:        return "Game live";
    }
  }
  if (look == MODE_SPECTRUM) {
    bool fromQsys = Aes67Receiver::externalBandsActive();
    if (!fromQsys && (!audioListening || Aes67Receiver::millisSinceLastPacket() > settings.audioTimeoutMs)) return "no audio stream";
    uint32_t quietMs = Aes67Receiver::millisSinceSound();
    if (quietMs < (uint32_t)settings.silenceSeconds * 1000UL) return fromQsys ? "Q-SYS RTA playing" : "audio playing";
    return quietMs == UINT32_MAX ? "silent" : "silent for " + String(quietMs / 1000UL) + " s";
  }
  return look < MODE_COUNT ? "always ready" : "";
}

static void choosePriorityLook(const FrameSettings& settings, uint32_t nowMs) {
  if (receivedGame.phase == GAME_FINAL) { if (!finalSinceMs) finalSinceMs = nowMs ? nowMs : 1; }
  else finalSinceMs = 0;

  uint8_t chosenLook = LOOK_NONE, chosenSlot = 0, lastListedLook = MODE_EYES;
  for (uint8_t slotIndex = 0; slotIndex < PRIORITY_SLOTS; slotIndex++) {
    uint8_t look = settings.priorityLook[slotIndex];
    if (look >= MODE_COUNT) continue;
    lastListedLook = look;
    if (chosenLook == LOOK_NONE && lookActive(look, settings, nowMs)) { chosenLook = look; chosenSlot = slotIndex + 1; }
  }
  if (chosenLook == LOOK_NONE) chosenLook = lastListedLook;   // nothing ready: the last look in the list

  if (chosenLook != automaticMode || chosenSlot != automaticSlot) {
    Serial.printf("[Look] %s (%s%s)\n", LOOK_NAMES[chosenLook],
                  chosenSlot ? "priority " : "nothing ready, last in list",
                  chosenSlot ? String(chosenSlot).c_str() : "");
  }
  automaticMode = chosenLook;
  automaticSlot = chosenSlot;

  // A look picked by hand lasts until the priority list changes its mind
  if (manualMode != LOOK_NONE && automaticMode != manualBaseline) {
    Serial.printf("[Look] Hand-picked %s ended: priority list moved to %s\n", LOOK_NAMES[manualMode], LOOK_NAMES[automaticMode]);
    manualMode = LOOK_NONE;
  }
}

// The look the list (or a pick by hand) wants becomes the shown look SWITCH_LEAD_MS
// after it's announced to Right, so both panels change in the same frame. The first
// look after start-up is shown at once.
static void scheduleLookSwitch(uint32_t nowMs) {
  uint8_t wantedMode = manualMode != LOOK_NONE ? manualMode : automaticMode;
  if (committedMode == LOOK_NONE) { committedMode = wantedMode; pendingMode = LOOK_NONE; return; }
  if (wantedMode == committedMode) { pendingMode = LOOK_NONE; return; }        // nothing to do (or a change undone)
  if (wantedMode != pendingMode) { pendingMode = wantedMode; pendingSwitchAtMs = nowMs + SWITCH_LEAD_MS; }
  if ((int32_t)(nowMs - pendingSwitchAtMs) >= 0) { committedMode = pendingMode; pendingMode = LOOK_NONE; }
}

// ---------------------------------------------------------------------
//  Settings in force right now: Right follows Left's values when synced
// ---------------------------------------------------------------------
static FrameSettings runtimeSettings() {
  FrameSettings effective = frameSettings;
  if (!App::followingLeader()) {
    effective.mode = committedMode != LOOK_NONE ? committedMode : (manualMode != LOOK_NONE ? manualMode : automaticMode);
    effective.inputAudio = effective.mode == MODE_SPECTRUM;
    return effective;
  }
  const SyncPacket& leaderPacket = SyncLink::leaderState();
  uint8_t leaderMode       = SyncLink::leaderShownMode();   // switches with Left at the announced moment
  effective.mode           = leaderMode < MODE_COUNT ? leaderMode : frameSettings.mode;
  effective.inputAudio     = effective.mode == MODE_SPECTRUM;
  effective.flagWave       = leaderPacket.flagWave != 0;
  effective.audioTimeoutMs = leaderPacket.audioTimeoutMs ? leaderPacket.audioTimeoutMs : frameSettings.audioTimeoutMs;
  effective.brightness     = leaderPacket.brightness;
  effective.spectrumGain   = leaderPacket.spectrumGain;
  effective.spectrumMirror = leaderPacket.spectrumMirror;
  effective.gameStyle      = leaderPacket.gameStyle;
  effective.eventSeconds   = leaderPacket.eventSeconds;
  effective.slideshowOn    = leaderPacket.slideshowOn;
  effective.eyeColor       = leaderPacket.eye.irisColor;
  effective.aesGroup       = fixedText(leaderPacket.aesGroup, sizeof(leaderPacket.aesGroup));
  effective.aesPort        = leaderPacket.aesPort;
  effective.aesChannels    = leaderPacket.aesChannels;
  return effective;
}

// Includes the network generation so the receiver re-joins after an
// Ethernet <-> WiFi switch
static String audioKey(const FrameSettings& settings) {
  return settings.aesGroup + ":" + String(settings.aesPort) + "/" + String(settings.aesChannels) +
         "#" + String(NetLink::generation());
}

// ---------------------------------------------------------------------
//  Mode switching
// ---------------------------------------------------------------------
// What is drawn. The AES67 receiver is managed separately in loop(), so it
// keeps listening while Built In covers for a lost stream.
static void enterMode(uint8_t newMode, const FrameSettings& settings) {
  currentMode = newMode;
  switch (newMode) {
    case MODE_IMAGES:   imagePlayer.restart(); break;
    case MODE_EYES:     eyesMode.invalidate(); break;
    case MODE_SPECTRUM: break;
    case MODE_GAME:     gameMode.enter(); break;
    case MODE_FLAG:     flagMode.invalidate(); break;
  }
  static const char* modeNames[] = { "Images", "Eyes", "Spectrum", "Game" };
  Serial.printf("[Mode] %s\n", modeNames[newMode]);
}

static void redrawCurrentMode(const FrameSettings& settings) {
  enterMode(currentMode, settings);
}

// ---------------------------------------------------------------------
//  App interface (used by the web portal)
// ---------------------------------------------------------------------
FrameSettings& App::settings() { return frameSettings; }
ImagePlayer&   App::images()   { return imagePlayer; }
GameState&     App::game()     { return receivedGame; }

// Q-SYS says how long ago the game went Final, so a restarted board doesn't start the
// "Scoreboard after Final" time again from zero
void App::setFinalAge(uint32_t seconds) {
  if (receivedGame.phase != GAME_FINAL) return;
  uint32_t nowMs = millis();
  uint64_t ageMs = (uint64_t)seconds * 1000ULL;
  // past the longest hold (600 min): any time that old will do
  if (ageMs > 601ULL * 60000ULL) ageMs = 601ULL * 60000ULL;
  finalSinceMs = nowMs - (uint32_t)ageMs;
  if (!finalSinceMs) finalSinceMs = 1;
}

EyeState App::eyePose() {
  if (currentMode == MODE_EYES) return shownEyePose;   // what the panel shows right now
  if (App::followingLeader()) return SyncLink::leaderEyePose();
  EyeState pose = latestEyePose;
  pose.irisColor = frameSettings.eyeColor;
  return pose;
}
// For the web page preview: the clock the poses are stamped with (Left's) and the
// newest 0.6 s of stamped poses, so both boards' pages can play the same moment
// ---------------------------------------------------------------------
//  Follow people: where the eyes look for the person the radar follows.
//  Room coordinates as seen facing the panels: X mm to the right of the radar
//  (mounted midway between the panels), Y mm out into the room. Each eye turns
//  from its own panel, so for someone close they turn in toward each other.
// ---------------------------------------------------------------------
static const float FOLLOW_FULL_TURN_RADIANS = 50.0f * (float)M_PI / 180.0f;   // gaze 1.0 = 50 degrees
static const float FOLLOW_CLOSEST_MM = 300.0f;

static float roomXMm(const FrameSettings& settings, float radarXMm) {
  return settings.radarMirror ? -radarXMm : radarXMm;
}

static FollowGaze followGazeFor(const FrameSettings& settings, uint32_t nowMs) {
  FollowGaze gaze = { false, 0, 0, 0 };
  if (!settings.followPeople || !peopleTracker.following(nowMs)) return gaze;
  float personXMm = roomXMm(settings, peopleTracker.followXMm());
  float distanceMm = fmaxf(peopleTracker.followYMm(), FOLLOW_CLOSEST_MM);
  float halfSpacingMm = settings.panelSpacingMm / 2.0f;
  float leftEyeTurn  = constrain(atan2f(personXMm + halfSpacingMm, distanceMm) / FOLLOW_FULL_TURN_RADIANS, -1.0f, 1.0f);
  float rightEyeTurn = constrain(atan2f(personXMm - halfSpacingMm, distanceMm) / FOLLOW_FULL_TURN_RADIANS, -1.0f, 1.0f);
  gaze.active = true;
  gaze.gazeX = (leftEyeTurn + rightEyeTurn) / 2.0f;
  // true to the room, but held to 0.4 so someone right up close doesn't make the eyes cross too far
  gaze.vergence = fminf((leftEyeTurn - rightEyeTurn) / 2.0f, 0.4f);
  gaze.gazeY = 0;
  return gaze;
}

String App::radarStatusJson() {
  uint32_t nowMs = millis();
  bool connected = peopleTracker.connected(nowMs);
  bool followingNow = connected && frameSettings.followPeople && peopleTracker.following(nowMs);
  String json = ",\"radarConnected\":" + String(connected ? "true" : "false");
  json += ",\"radarPeople\":" + String(peopleTracker.peopleCount(nowMs));
  json += ",\"radarFollowing\":" + String(followingNow ? "true" : "false");
  json += ",\"radarFollowX\":" + String((int)roomXMm(frameSettings, peopleTracker.followXMm()));
  json += ",\"radarFollowY\":" + String((int)peopleTracker.followYMm());
  json += ",\"radarFrames\":" + String(peopleTracker.framesReceived());
  return json;
}

String App::radarLiveJson() {
  uint32_t nowMs = millis();
  if (!peopleTracker.connected(nowMs)) return "";
  String json = ",\"people\":[";
  uint8_t count = peopleTracker.peopleCount(nowMs);
  for (uint8_t personIndex = 0; personIndex < count; personIndex++) {
    const RadarPerson& person = peopleTracker.person(personIndex);
    if (personIndex) json += ",";
    json += "[" + String((int)roomXMm(frameSettings, person.xMm)) + "," + String(person.yMm) + "," + String(person.speedCms) + "]";
  }
  json += "]";
  if (frameSettings.followPeople && peopleTracker.following(nowMs)) {
    json += ",\"follow\":[" + String((int)roomXMm(frameSettings, peopleTracker.followXMm())) + "," +
            String((int)peopleTracker.followYMm()) + "]";
  }
  return json;
}

String App::radarJson() {
  uint32_t nowMs = millis();
  bool connected = peopleTracker.connected(nowMs);
  String json = "{\"connected\":" + String(connected ? "true" : "false");
  json += ",\"followPeople\":" + String(frameSettings.followPeople ? "true" : "false");
  json += ",\"frames\":" + String(peopleTracker.framesReceived());
  String peopleJson = radarLiveJson();
  json += peopleJson.isEmpty() ? String(",\"people\":[]") : peopleJson;
  return json + "}";
}

String App::eyeTimelineJson() {
  uint32_t clockNowMs;
  String samplesJson;
  if (App::followingLeader()) {
    clockNowMs = SyncLink::leaderClockNow();
    samplesJson = SyncLink::leaderEyeSamplesJson();
  } else if (frameSettings.side == SIDE_LEFT && !ownEyes.empty()) {
    clockNowMs = millis();
    samplesJson = eyeSamplesJson(ownEyes, clockNowMs - 600);
  } else {
    return "";   // Right on its own: the page shows the plain pose
  }
  return ",\"eyeClockMs\":" + String(clockNowMs) + ",\"eyeSamples\":" + samplesJson;
}

uint8_t        App::activeMode() { return currentMode; }
String         App::addressText() { return panelAddress; }

FrameSettings App::liveSettings() { return runtimeSettings(); }

bool App::followingLeader() {
  return frameSettings.side == SIDE_RIGHT && SyncLink::leaderActive();
}

// Q-SYS (/api/mode), the BOOT button and image uploads: show a look by hand.
// It lasts until the priority list changes its mind (e.g. the next Pregame,
// or audio starting or stopping). LOOK_NONE (or any value past the looks)
// hands control back to the priority list now. Not saved.
void App::setMode(uint8_t mode) {
  if (mode >= MODE_COUNT || mode == automaticMode) {
    if (manualMode != LOOK_NONE) Serial.println("[Look] Back to the priority list");
    manualMode = LOOK_NONE;
    return;
  }
  manualMode = mode;
  manualBaseline = automaticMode;
  Serial.printf("[Look] %s picked by hand\n", LOOK_NAMES[mode]);
}

uint8_t App::manualLook() { return manualMode; }
uint8_t App::prioritySlot() { return manualMode != LOOK_NONE ? 0 : automaticSlot; }

// [{"look":3,"ready":true,"detail":"Game live"}, ...] for the three slots
String App::priorityStatusJson() {
  FrameSettings& settings = frameSettings;
  uint32_t nowMs = millis();
  String json = "[";
  for (uint8_t slotIndex = 0; slotIndex < PRIORITY_SLOTS; slotIndex++) {
    uint8_t look = settings.priorityLook[slotIndex];
    if (slotIndex) json += ",";
    json += "{\"look\":" + String(look) + ",\"ready\":" + String(lookActive(look, settings, nowMs) ? "true" : "false") +
            ",\"detail\":\"" + lookDetail(look, settings, nowMs) + "\"}";
  }
  return json + "]";
}

bool App::audioSignalLost() { return audioLost; }
bool App::audioReceiverRunning() { return audioListening; }

void App::settingsChanged() {
  // Brightness and audio are picked up by loop(); nothing else to do.
}

void App::showTestPattern() {
  Panel::showTestPattern();
  overlayUntilMs = millis() + 10000;
}

void App::showImage(const String& baseName) {
  imagePlayer.showBase(baseName);
  if (currentMode != MODE_IMAGES) setMode(MODE_IMAGES);
}

void App::nextImage() { imagePlayer.next(); }

// ---------------------------------------------------------------------
//  BOOT button
//    short press        next mode (Left / unsynced Right)
//    hold 3 seconds     network addressing back to DHCP, then restart
//                       (recovery when a static IP makes the board unreachable)
// ---------------------------------------------------------------------
static uint32_t buttonPressedMs = 0;
static bool     longPressHandled = false;
static const uint32_t LONG_PRESS_MS = 3000;

static void handleNextButton() {
  bool buttonIsDown = digitalRead(PIN_NEXT_BUTTON) == LOW;
  uint32_t nowMs = millis();

  if (buttonIsDown != buttonWasDown && nowMs - buttonChangedMs > 40) {   // debounce
    buttonChangedMs = nowMs;
    buttonWasDown = buttonIsDown;
    if (buttonIsDown) {
      buttonPressedMs = nowMs;
      longPressHandled = false;
    } else if (!longPressHandled && !App::followingLeader()) {
      App::setMode((currentMode + 1) % MODE_COUNT);   // short press released: next look by hand
    }
  }

  if (buttonWasDown && !longPressHandled && nowMs - buttonPressedMs >= LONG_PRESS_MS) {
    longPressHandled = true;
    frameSettings.staticIp = false;
    Settings::saveAddressing(frameSettings);
    Serial.println("BOOT held: addressing set to DHCP, restarting");
    Panel::showMessage("Network", "set to DHCP", "restarting");
    delay(1500);
    ESP.restart();
  }
}

// ---------------------------------------------------------------------
//  Left: stream the show state to Right
// ---------------------------------------------------------------------
static void sendSyncState(const FrameSettings& settings) {
  SyncPacket statePacket;
  memset(&statePacket, 0, sizeof(statePacket));
  statePacket.mode           = settings.mode;
  statePacket.pendingMode    = pendingMode != LOOK_NONE ? pendingMode : 255;
  statePacket.switchInMs     = pendingMode != LOOK_NONE && (int32_t)(pendingSwitchAtMs - millis()) > 0
                               ? (uint16_t)(pendingSwitchAtMs - millis()) : 0;
  statePacket.listenAudio    = audioListening ? 1 : 0;
  statePacket.flagWave       = settings.flagWave ? 1 : 0;
  statePacket.rtaRightFresh  = SyncLink::rightRtaLevels(statePacket.rtaRight) ? 1 : 0;
  statePacket.brightness     = settings.brightness;
  statePacket.spectrumGain   = settings.spectrumGain;
  statePacket.spectrumMirror = settings.spectrumMirror;
  statePacket.gameStyle      = settings.gameStyle;
  statePacket.eventSeconds   = settings.eventSeconds;
  statePacket.slideshowOn    = settings.slideshowOn;
  statePacket.audioTimeoutMs = settings.audioTimeoutMs;
  statePacket.imageCounter   = imagePlayer.changeCounter();
  copyText(statePacket.imageBase, sizeof(statePacket.imageBase), imagePlayer.currentBase());
  copyText(statePacket.aesGroup, sizeof(statePacket.aesGroup), settings.aesGroup);
  statePacket.aesPort        = settings.aesPort;
  statePacket.aesChannels    = settings.aesChannels;
  statePacket.eye            = latestEyePose;
  statePacket.eye.irisColor  = settings.eyeColor;
  // Stamp the pose; Left keeps the same samples so both panels draw identical poses.
  // The previous pose rides along too, so one lost packet doesn't leave Right a gap.
  static uint32_t previousStampMs = 0;
  static EyeState previousPose;
  statePacket.eyeStampMs         = millis();
  statePacket.previousEyeStampMs = previousStampMs;
  statePacket.previousEye        = previousPose;
  ownEyes.add(statePacket.eyeStampMs, statePacket.eye);
  previousStampMs = statePacket.eyeStampMs;
  previousPose    = statePacket.eye;
  statePacket.game           = receivedGame;
  SyncLink::sendState(statePacket);
}

// ---------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  // Native USB serial reconnects after every reset: give the Serial
  // Monitor up to 3 s to attach so the start-up messages aren't lost.
  uint32_t serialWaitStartMs = millis();
  while (!Serial && millis() - serialWaitStartMs < 3000) delay(10);
  delay(100);
  Serial.println();
  Serial.println("BD Eyes v" FIRMWARE_VERSION " - By TomTek Designs");
  Serial.println("Controller: " BOARD_NAME);

  pinMode(PIN_NEXT_BUTTON, INPUT_PULLUP);
  Settings::load(frameSettings);

  memset(&receivedGame, 0, sizeof(receivedGame));

  if (!Panel::begin(frameSettings.panelModel, frameSettings.panelScan, frameSettings.panelDriver, frameSettings.panelDecoder,
                    frameSettings.clockPhaseInvert, frameSettings.brightness)) {
    Serial.println("Panel start failed - check the panel settings in Config.h");
  }
  appliedBrightness = frameSettings.brightness;
  String sideName = frameSettings.side == SIDE_LEFT ? "LEFT" : "RIGHT";
  Panel::showMessage("BD Eyes", "v" FIRMWARE_VERSION, sideName);

  if (!LittleFS.begin(true)) {
    Serial.println("LittleFS mount failed - check partitions.csv is in the sketch folder");
    Panel::showMessage("Storage", "error", "");
    delay(2000);
  }
  if (!LittleFS.exists(IMAGE_FOLDER)) LittleFS.mkdir(IMAGE_FOLDER);
  if (!LittleFS.exists(LOGO_FOLDER)) LittleFS.mkdir(LOGO_FOLDER);
  TeamInfo::begin();   // ESPN team names and colours saved by Refresh from ESPN

  panelAddress = WebPortal::begin(frameSettings);
  knownNetworkGeneration = NetLink::generation();
  SyncLink::begin(frameSettings.side);
  peopleTracker.begin(RADAR_RX_PIN, RADAR_TX_PIN);
  imagePlayer.begin(frameSettings.side);
  imagePlayer.rescan();

  // Show how to reach the web page
  if (WebPortal::inSetupMode()) {
    // The setup network's name; on narrow panels without "BDEyes-" so its MAC ending still fits
    String setupName = WebPortal::hostLabel();
    if (Panel::smallTextWidth(setupName) > Panel::width()) setupName = setupName.substring(strlen("BDEyes-"));
    Panel::showMessage("WiFi setup", setupName, panelAddress);
    overlayUntilMs = millis() + 30000;
  } else {
    String firstLine = Panel::width() >= 96 ? sideName + " " + NetLink::interfaceName() : NetLink::interfaceName();
    Panel::showMessage(firstLine, WebPortal::hostLabel(), panelAddress);
    overlayUntilMs = millis() + 6000;
  }
}

void loop() {
  WebPortal::handle();
  SyncLink::handle();
  handleNextButton();

  // Ethernet plugged in / pulled: show the new address for a few seconds
  if (NetLink::generation() != knownNetworkGeneration) {
    knownNetworkGeneration = NetLink::generation();
    panelAddress = NetLink::localIp().toString();
    if (NetLink::connected() || NetLink::setupAp()) {
      Panel::showMessage(NetLink::interfaceName(), WebPortal::hostLabel(), panelAddress);
      overlayUntilMs = millis() + 5000;
    }
  }

  uint32_t nowMs = millis();
  bool following = App::followingLeader();
  if (!following) {
    choosePriorityLook(frameSettings, nowMs);
    scheduleLookSwitch(nowMs);
  }
  FrameSettings settings = runtimeSettings();

  if (settings.brightness != appliedBrightness) {
    appliedBrightness = settings.brightness;
    Panel::setBrightness(appliedBrightness);
  }

  peopleTracker.update(nowMs);

  // Left keeps the eyes moving even in other modes, so Right always has a pose
  if (!following && nowMs - lastEyeFrameMs >= EYE_FRAME_INTERVAL_MS) {
    lastEyeFrameMs = nowMs;
    FollowGaze follow = followGazeFor(settings, nowMs);
    latestEyePose = eyesMode.animate(nowMs, settings.eyeColor, settings.eyeStyle, &follow);
  }

  if (settings.side == SIDE_LEFT && nowMs - lastSyncSendMs >= SYNC_SEND_INTERVAL_MS) {
    lastSyncSendMs = nowMs;
    sendSyncState(settings);
  }

  // Boot info or test pattern on screen
  if (overlayUntilMs) {
    if (!timeReached(nowMs, overlayUntilMs)) { delay(1); return; }
    overlayUntilMs = 0;
    if (currentMode != 255) redrawCurrentMode(settings);
  }

  // AES67 receiver: listening whenever the RTA is in the priority list (so the
  // board knows when audio starts), or on screen; re-joins when its settings change
  bool rtaListed = false;
  for (uint8_t slotIndex = 0; slotIndex < PRIORITY_SLOTS; slotIndex++) rtaListed |= frameSettings.priorityLook[slotIndex] == MODE_SPECTRUM;
  // Right listens whenever Left does, so its RTA is already running when both switch to it
  bool audioWanted = settings.mode == MODE_SPECTRUM ||
                     (following ? SyncLink::leaderState().listenAudio != 0 : rtaListed);
  Aes67Receiver::setSilenceLevel(frameSettings.silenceDb);
  if (audioWanted && (!audioListening || audioKey(settings) != runningAudioKey)) {
    spectrumMode.leave();
    spectrumMode.enter(settings);
    runningAudioKey = audioKey(settings);
    audioListening = true;
  } else if (!audioWanted && audioListening) {
    spectrumMode.leave();
    audioListening = false;
  }

  // The priority list already moved off the RTA if the stream stopped; this is for the page
  audioLost = settings.inputAudio && Aes67Receiver::millisSinceLastPacket() > settings.audioTimeoutMs;
  uint8_t shownMode = settings.mode;

  if (shownMode != currentMode) enterMode(shownMode, settings);

  switch (currentMode) {
    case MODE_IMAGES:
      if (following) {
        const SyncPacket& leaderPacket = SyncLink::leaderState();
        if (leaderPacket.imageCounter != followedImageCounter) {
          followedImageCounter = leaderPacket.imageCounter;
          imagePlayer.showBase(fixedText(leaderPacket.imageBase, sizeof(leaderPacket.imageBase)));
        }
      }
      imagePlayer.update(settings, following, panelAddress);
      break;

    case MODE_EYES:
      // Both panels draw the pose from EYE_PLAYBACK_DELAY_MS ago on Left's clock (see EyeTimeline.h)
      if (following) {
        shownEyePose = SyncLink::leaderEyePose();
      } else if (settings.side == SIDE_LEFT && !ownEyes.empty()) {
        shownEyePose = ownEyes.poseAt(nowMs - EYE_PLAYBACK_DELAY_MS);
      } else {
        shownEyePose = latestEyePose;                 // Right on its own: no one to keep in step with
        shownEyePose.irisColor = settings.eyeColor;
      }
      eyesMode.render(shownEyePose, settings.side);
      break;

    case MODE_SPECTRUM:
      spectrumMode.update(settings, panelAddress);
      break;

    case MODE_GAME:
      gameMode.update(following ? SyncLink::leaderState().game : receivedGame, settings, settings.side);
      break;

    case MODE_FLAG:
      // Left's clock on both, so the two flags wave together
      flagMode.render(following ? SyncLink::leaderClockNow() : nowMs, settings.flagWave);
      break;
  }
  delay(1);
}
