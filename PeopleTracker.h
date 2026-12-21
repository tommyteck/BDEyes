// =====================================================================
//  BD Eyes - PeopleTracker.h
//  Reads a Hi-Link HLK-LD2450 24 GHz radar (up to 3 people, X/Y in mm)
//  on a UART and picks the person the eyes should look at.
//  By TomTek Designs
//
//  LD2450 report frame (about 10 a second, 30 bytes, 256000 baud 8N1):
//    AA FF 03 00 | target 1 (8 bytes) | target 2 | target 3 | 55 CC
//  Each target: X, Y, speed (int16, little endian, top bit set = positive,
//  clear = negative, low 15 bits = size) and distance resolution (uint16).
//  X is mm sideways, Y mm away from the radar, speed cm/s. All zero = no one.
// =====================================================================
#pragma once
#include <Arduino.h>

struct RadarPerson {
  int16_t xMm;       // sideways from the radar, as the radar reports it
  int16_t yMm;       // distance out from the radar
  int16_t speedCms;
};

class PeopleTracker {
public:
  static const uint8_t MAX_PEOPLE = 3;

  void begin(int rxPin, int txPin);
  // Read what has arrived; call every loop
  void update(uint32_t nowMs);
  // Feed raw bytes (used by update(), and by the tests)
  void feed(uint8_t incomingByte, uint32_t nowMs);

  bool     connected(uint32_t nowMs) const { return framesSeen && nowMs - lastFrameMs < 2000; }
  uint8_t  peopleCount(uint32_t nowMs) const { return connected(nowMs) ? currentCount : 0; }
  const RadarPerson& person(uint8_t index) const { return people[index]; }
  uint32_t framesReceived() const { return frameCount; }

  // The person being followed (smoothed). Held holdMs after they vanish, so someone
  // standing still for a moment isn't dropped at once.
  bool  following(uint32_t nowMs) const { return followActive && nowMs - followSeenMs <= holdMs; }
  float followXMm() const { return smoothXMm; }
  float followYMm() const { return smoothYMm; }
  void  setHoldMs(uint32_t newHoldMs) { holdMs = newHoldMs; }

private:
  void handleFrame(uint32_t nowMs);
  static int16_t decodeSigned(uint8_t lowByte, uint8_t highByte);

  uint8_t  frameBytes[30];
  uint8_t  frameLength = 0;
  bool     framesSeen = false;
  uint32_t lastFrameMs = 0;
  uint32_t frameCount = 0;

  RadarPerson people[MAX_PEOPLE] = {};
  uint8_t  currentCount = 0;

  bool     followActive = false;
  uint32_t followSeenMs = 0;
  float    smoothXMm = 0, smoothYMm = 0;
  uint32_t holdMs = 3000;
};
