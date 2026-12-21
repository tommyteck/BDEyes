// =====================================================================
//  BD Eyes - SyncLink.cpp
// =====================================================================
#include "SyncLink.h"
#include "Config.h"
#include <WiFi.h>
#include <WiFiUdp.h>
#include "NetLink.h"
#include "EyeTimeline.h"
#include "Aes67Receiver.h"

static const char SYNC_MAGIC[4] = { 'B', 'D', 'E', '1' };
static const uint32_t HELLO_INTERVAL_MS = 1000;
static const uint32_t FOLLOWER_TIMEOUT_MS = 5000;

static WiFiUDP syncSocket;
static WiFiUDP rtaSocket;                     // band levels from the Q-SYS plugin
static bool       rtaSocketOpen = false;
static uint32_t   rtaLevelsMs = 0;            // last levels for this panel (0 = none)
static bool       rtaLevelsStereo = false;
static int8_t     rightRtaDb[Aes67Receiver::BAND_COUNT];   // Left: what the Right panel shows
static uint32_t   rightRtaMs = 0;
static uint8_t ownSide = SIDE_LEFT;
static bool    socketOpen = false;

static SyncPacket latestLeaderState;
static uint32_t   leaderLastSeenMs = 0;
static bool       leaderEverSeen = false;
static IPAddress  leaderIp;
static EyeTimeline leaderEyes;                // Left's stamped eye poses
static LeaderClock leaderClock;               // Left's clock, worked out from the stamps
static uint32_t   leaderNewestStampMs = 0;
static uint8_t    trackedPendingMode = 255;   // the switch Left announced (255 = none)
static uint32_t   leaderSwitchAtMs = 0;       // when it happens here, by this board's clock

static uint32_t   followerLastSeenMs = 0;
static bool       followerEverSeen = false;
static IPAddress  followerIp;
static uint32_t   lastHelloMs = 0;

// A second board set to Left on the same network: its state is ignored (the
// Right panel sticks with the Left it already follows) and both pages warn
static const uint32_t OTHER_LEFT_MEMORY_MS = 10000;
static IPAddress  otherLeftIp;
static uint32_t   otherLeftSeenMs = 0;
static bool       otherLeftEverSeen = false;
static uint32_t   otherLeftLoggedMs = 0;

static void noteOtherLeft(const IPAddress& senderIp) {
  otherLeftIp = senderIp;
  otherLeftSeenMs = millis();
  otherLeftEverSeen = true;
  if (millis() - otherLeftLoggedMs >= OTHER_LEFT_MEMORY_MS) {
    otherLeftLoggedMs = millis();
    Serial.printf("[Sync] Another board set to Left is on the network at %s - ignored\n", senderIp.toString().c_str());
  }
}

void SyncLink::begin(uint8_t side) {
  ownSide = side;
  socketOpen = syncSocket.begin(SYNC_UDP_PORT);
  rtaSocketOpen = rtaSocket.begin(RTA_UDP_PORT);
  memset(&latestLeaderState, 0, sizeof(latestLeaderState));
  Serial.printf("[Sync] %s on UDP %u\n", side == SIDE_LEFT ? "Left (leader)" : "Right (follower)", SYNC_UDP_PORT);
}

// "v,v,v,..." -> BAND_COUNT dBFS values; false if the count is wrong
static bool parseBandList(const char* listText, float* bandLevelsDb) {
  int bandIndex = 0;
  const char* readPointer = listText;
  while (bandIndex < Aes67Receiver::BAND_COUNT) {
    char* endPointer;
    float levelDb = strtof(readPointer, &endPointer);
    if (endPointer == readPointer) break;
    bandLevelsDb[bandIndex++] = constrain(levelDb, -120.0f, 20.0f);
    readPointer = endPointer;
    while (*readPointer == ',') readPointer++;
    if (*readPointer == ' ' || *readPointer == 0) break;
  }
  return bandIndex == Aes67Receiver::BAND_COUNT;
}

// One datagram from the Q-SYS plugin: "BDRTA L v,...,v R v,...,v" (R part optional)
static void handleRtaDatagram(char* datagramText) {
  if (strncmp(datagramText, "BDRTA L ", 8) != 0) return;
  float leftBandsDb[Aes67Receiver::BAND_COUNT], rightBandsDb[Aes67Receiver::BAND_COUNT];
  if (!parseBandList(datagramText + 8, leftBandsDb)) return;
  char* rightPart = strstr(datagramText + 8, " R ");
  bool stereo = rightPart && parseBandList(rightPart + 3, rightBandsDb);
  if (!stereo) memcpy(rightBandsDb, leftBandsDb, sizeof(rightBandsDb));
  // This panel: Left shows the left levels; a Right board sent levels directly shows the right ones
  Aes67Receiver::setExternalBands(ownSide == SIDE_LEFT ? leftBandsDb : rightBandsDb);
  rtaLevelsMs = millis() ? millis() : 1;
  rtaLevelsStereo = stereo;
  if (ownSide == SIDE_LEFT) {
    for (int bandIndex = 0; bandIndex < Aes67Receiver::BAND_COUNT; bandIndex++) {
      rightRtaDb[bandIndex] = (int8_t)lroundf(constrain(rightBandsDb[bandIndex], -120.0f, 20.0f));
    }
    rightRtaMs = rtaLevelsMs;
  }
}

void SyncLink::handle() {
  // RTA levels from Q-SYS: drain them all, the newest wins
  if (rtaSocketOpen) {
    int datagramSize;
    while ((datagramSize = rtaSocket.parsePacket()) > 0) {
      char datagramText[640];
      int bytesRead = rtaSocket.read((uint8_t*)datagramText, sizeof(datagramText) - 1);
      if (bytesRead <= 0) continue;
      datagramText[bytesRead] = 0;
      handleRtaDatagram(datagramText);
    }
  }
  if (!socketOpen) return;

  // Drain everything waiting so a backlog never builds up
  int packetSize;
  while ((packetSize = syncSocket.parsePacket()) > 0) {
    SyncPacket incomingPacket;
    int bytesRead = syncSocket.read((uint8_t*)&incomingPacket, sizeof(incomingPacket));
    if (bytesRead != (int)sizeof(SyncPacket) || memcmp(incomingPacket.magic, SYNC_MAGIC, 4) != 0) continue;
    IPAddress senderIp = syncSocket.remoteIP();
    if (senderIp == NetLink::localIp()) continue;   // our own broadcast
    if (incomingPacket.packetType == 1 && ownSide == SIDE_LEFT) {
      noteOtherLeft(senderIp);                 // two boards both set to Left
    } else if (incomingPacket.packetType == 1 && ownSide == SIDE_RIGHT) {
      // Stick with the Left already followed; another Left only takes over once that one goes quiet
      if (leaderActive() && senderIp != leaderIp) { noteOtherLeft(senderIp); continue; }
      latestLeaderState = incomingPacket;
      // Q-SYS RTA levels Left passed on for this panel (unless Q-SYS sends them here directly)
      if (incomingPacket.rtaRightFresh && !(rtaLevelsMs && millis() - rtaLevelsMs < 1000)) {
        float forwardedBandsDb[Aes67Receiver::BAND_COUNT];
        for (int bandIndex = 0; bandIndex < Aes67Receiver::BAND_COUNT; bandIndex++) forwardedBandsDb[bandIndex] = incomingPacket.rtaRight[bandIndex];
        Aes67Receiver::setExternalBands(forwardedBandsDb);
      }
      // Eye pose into the timeline. A stamp far behind the newest means Left restarted: start over.
      if (!leaderEyes.empty() && (int32_t)(incomingPacket.eyeStampMs - leaderNewestStampMs) < -5000) {
        leaderEyes.clear();
        leaderClock.forget();
        leaderNewestStampMs = incomingPacket.eyeStampMs;
      }
      leaderClock.noteStamp(incomingPacket.eyeStampMs, millis());
      if (incomingPacket.previousEyeStampMs) leaderEyes.add(incomingPacket.previousEyeStampMs, incomingPacket.previousEye);   // ignored if already here
      leaderEyes.add(incomingPacket.eyeStampMs, incomingPacket.eye);
      if (leaderEyes.empty() || (int32_t)(incomingPacket.eyeStampMs - leaderNewestStampMs) > 0) leaderNewestStampMs = incomingPacket.eyeStampMs;
      // Announced switch: received time + the countdown is never early, so the earliest
      // estimate over all packets is the closest to Left's own moment
      if (incomingPacket.pendingMode < 255 && incomingPacket.switchInMs > 0) {
        uint32_t switchEstimateMs = millis() + incomingPacket.switchInMs;
        if (incomingPacket.pendingMode != trackedPendingMode) {
          trackedPendingMode = incomingPacket.pendingMode;
          leaderSwitchAtMs = switchEstimateMs;
        } else if ((int32_t)(switchEstimateMs - leaderSwitchAtMs) < 0) {
          leaderSwitchAtMs = switchEstimateMs;
        }
      } else {
        trackedPendingMode = 255;
      }
      leaderIp = senderIp;
      leaderLastSeenMs = millis();
      leaderEverSeen = true;
    } else if (incomingPacket.packetType == 2 && ownSide == SIDE_LEFT) {
      followerIp = senderIp;
      followerLastSeenMs = millis();
      followerEverSeen = true;
    }
  }

  // Right: say hello to Left once a second
  if (ownSide == SIDE_RIGHT && millis() - lastHelloMs >= HELLO_INTERVAL_MS) {
    lastHelloMs = millis();
    SyncPacket helloPacket;
    memset(&helloPacket, 0, sizeof(helloPacket));
    memcpy(helloPacket.magic, SYNC_MAGIC, 4);
    helloPacket.packetType = 2;
    IPAddress helloTarget = leaderActive() ? leaderIp : IPAddress(255, 255, 255, 255);
    syncSocket.beginPacket(helloTarget, SYNC_UDP_PORT);
    syncSocket.write((const uint8_t*)&helloPacket, sizeof(helloPacket));
    syncSocket.endPacket();
  }
}

void SyncLink::sendState(const SyncPacket& statePacket) {
  if (!socketOpen) return;
  SyncPacket outgoingPacket = statePacket;
  memcpy(outgoingPacket.magic, SYNC_MAGIC, 4);
  outgoingPacket.packetType = 1;
  // Unicast once the follower is known (more reliable on WiFi), else broadcast
  IPAddress stateTarget = followerSeen() ? followerIp : IPAddress(255, 255, 255, 255);
  syncSocket.beginPacket(stateTarget, SYNC_UDP_PORT);
  syncSocket.write((const uint8_t*)&outgoingPacket, sizeof(outgoingPacket));
  syncSocket.endPacket();
}

bool SyncLink::followerSeen() {
  return followerEverSeen && millis() - followerLastSeenMs < FOLLOWER_TIMEOUT_MS;
}

IPAddress SyncLink::followerAddress() { return followerIp; }

bool SyncLink::leaderActive() {
  return leaderEverSeen && millis() - leaderLastSeenMs < SYNC_LEADER_TIMEOUT_MS;
}

const SyncPacket& SyncLink::leaderState() { return latestLeaderState; }

uint8_t SyncLink::leaderShownMode() {
  if (trackedPendingMode != 255 && (int32_t)(millis() - leaderSwitchAtMs) >= 0) return trackedPendingMode;
  return latestLeaderState.mode;
}

IPAddress SyncLink::leaderAddress() { return leaderIp; }

bool SyncLink::otherLeftSeen() {
  return otherLeftEverSeen && millis() - otherLeftSeenMs < OTHER_LEFT_MEMORY_MS;
}

IPAddress SyncLink::otherLeftAddress() { return otherLeftIp; }

EyeState SyncLink::leaderEyePose() {
  if (leaderEyes.empty() || !leaderClock.isKnown()) return latestLeaderState.eye;
  return leaderEyes.poseAt(leaderClock.leaderNow(millis()) - EYE_PLAYBACK_DELAY_MS);
}

uint32_t SyncLink::leaderClockNow() {
  return leaderClock.isKnown() ? leaderClock.leaderNow(millis()) : millis();
}

String SyncLink::leaderEyeSamplesJson() {
  return eyeSamplesJson(leaderEyes, leaderClockNow() - 600);
}

bool SyncLink::rtaLevelsArriving() {
  return Aes67Receiver::externalBandsActive();
}

bool SyncLink::rtaStereo() {
  if (ownSide == SIDE_RIGHT && !(rtaLevelsMs && millis() - rtaLevelsMs < 1000)) return true;   // forwarded: Right's own side
  return rtaLevelsStereo;
}

bool SyncLink::rightRtaLevels(int8_t* bandLevelsDb) {
  if (!rightRtaMs || millis() - rightRtaMs >= 1000) return false;
  memcpy(bandLevelsDb, rightRtaDb, sizeof(rightRtaDb));
  return true;
}
