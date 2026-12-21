// =====================================================================
//  BD Eyes - App.h
//  What the web portal can ask the main sketch to do.
// =====================================================================
#pragma once
#include <Arduino.h>
#include "Settings.h"
#include "SharedState.h"
#include "ImagePlayer.h"

namespace App {
  FrameSettings& settings();
  ImagePlayer&   images();
  GameState&     game();               // game data received from Q-SYS (Left)
  void           setFinalAge(uint32_t seconds);   // Q-SYS: the game went Final this long ago
  uint8_t        activeMode();
  EyeState       eyePose();            // pose on this panel now (for the live preview)
  String         radarStatusJson();    // ,"radarConnected":..,"radarPeople":.. for /api/status
  String         radarLiveJson();
  String         radarJson();          // /api/radar: {"connected":..,"people":[[x,y,speed],..],"follow":[x,y]}      // ,"people":[[x,y],..],"follow":[x,y] for /api/live ("" if no radar)
  String         eyeTimelineJson();    // ,"eyeClockMs":..,"eyeSamples":[..] for the preview ("" if none)
  FrameSettings  liveSettings();       // settings in force (Right follows Left)
  bool           followingLeader();    // Right board under Left's control
  String         addressText();

  // A look by hand (0 Images, 1 Eyes, 2 RTA Spectrum, 3 Scoreboard) until the
  // priority list changes its mind; LOOK_NONE = back to the priority list
  void setMode(uint8_t mode);
  uint8_t manualLook();                 // LOOK_NONE when the priority list is in charge
  uint8_t prioritySlot();               // slot shown now, 1-3 (0 = by hand, or nothing ready)
  String priorityStatusJson();          // each slot: look, ready, why
  bool audioSignalLost();               // RTA on screen but no stream arriving
  bool audioReceiverRunning();          // the AES67 receiver is running (RTA in the list, or on screen)
  void settingsChanged();              // apply brightness / audio changes now
  void showTestPattern();
  void showImage(const String& baseName);
  void nextImage();
}
