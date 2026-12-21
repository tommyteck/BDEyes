// =====================================================================
//  BD Eyes - SyncLink.h
//  Left (leader) -> Right (follower) over UDP broadcast, port 5605.
//  Left sends the full show state ~30 times a second; Right sends a
//  hello once a second so Left knows its address (the web page uses it
//  to upload images to both boards).
// =====================================================================
#pragma once
#include <Arduino.h>
#include <IPAddress.h>
#include "SharedState.h"

struct __attribute__((packed)) SyncPacket {
  char      magic[4];        // "BDE1"
  uint8_t   packetType;      // 1 = state (Left), 2 = hello (Right)
  uint8_t   mode;
  uint8_t   brightness;
  uint8_t   spectrumGain;
  uint8_t   spectrumMirror;
  uint8_t   gameStyle;
  uint8_t   eventSeconds;
  uint8_t   listenAudio;     // Left's receiver is running (RTA in its list): Right listens too, so its RTA is ready
  uint16_t  imageCounter;    // bumps when Left changes image
  char      imageBase[28];
  char      aesGroup[16];    // so Right joins the same AES67 stream
  uint16_t  aesPort;
  uint8_t   aesChannels;
  uint8_t   slideshowOn;
  uint8_t   pendingMode;     // a look both panels switch to in switchInMs (LOOK_NONE / 255 = none)
  uint16_t  switchInMs;      // time left until that switch, counted down by Left in every packet
  uint16_t  audioTimeoutMs;
  uint8_t   flagWave;        // Flag look waves
  uint8_t   rtaRightFresh;   // 1 = rtaRight holds Q-SYS levels for Right's panel
  int8_t    rtaRight[24];    // Right's RTA band levels from Q-SYS, dBFS (same as Left's when mono)
  uint32_t  previousEyeStampMs; // the pose sent in the packet before, again: one lost packet costs nothing
  EyeState  previousEye;
  uint32_t  eyeStampMs;      // Left's clock when the eye pose was taken (see EyeTimeline.h)
  EyeState  eye;
  GameState game;
};

namespace SyncLink {
  void begin(uint8_t side);
  void handle();                                 // call every loop()

  // Left
  void sendState(const SyncPacket& statePacket);
  bool followerSeen();
  IPAddress followerAddress();

  // Right
  bool leaderActive();
  const SyncPacket& leaderState();
  // The look to show now: Left's look, or the one it announced once the countdown
  // (measured from the earliest packet that carried it) has run out
  uint8_t leaderShownMode();
  // Eye pose to draw now: Left's pose from EYE_PLAYBACK_DELAY_MS ago on Left's
  // clock, so both panels show the same moment however the packets arrive
  EyeState leaderEyePose();
  // RTA levels from the Q-SYS plugin (UDP RTA_UDP_PORT, "BDRTA L v,v,... [R v,v,...]",
  // 24 dBFS values each): this panel's go straight to the spectrum; on Left, the
  // Right panel's are kept for the sync packet. No R part = the same levels on both.
  bool rtaLevelsArriving();      // Q-SYS levels in the last second
  bool rtaStereo();              // they came with separate Right levels
  bool rightRtaLevels(int8_t* bandLevelsDb);   // Left: Right's levels to send (false = none fresh)
  // For the web page preview: Left's clock now (by this board's estimate), and the
  // stamped poses from Left (JSON array, newest 0.6 s)
  uint32_t leaderClockNow();
  String leaderEyeSamplesJson();
  IPAddress leaderAddress();

  // Both: another board set to Left heard in the last 10 s (its state is ignored)
  bool otherLeftSeen();
  IPAddress otherLeftAddress();
}
