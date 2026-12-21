// =====================================================================
//  BD Eyes - PeopleTracker.cpp
//  By TomTek Designs
// =====================================================================
#include "PeopleTracker.h"
#include <math.h>

static const uint8_t FRAME_HEADER[4] = { 0xAA, 0xFF, 0x03, 0x00 };
static const uint8_t FRAME_LENGTH = 30;
// Someone within this of the followed spot is the same person (radar frames are ~0.1 s apart)
static const float SAME_PERSON_MM = 700.0f;
// Smoothing per radar frame: the LD2450's positions jitter by a few cm
static const float SMOOTHING = 0.35f;

void PeopleTracker::begin(int rxPin, int txPin) {
  Serial1.setRxBufferSize(512);
  Serial1.begin(256000, SERIAL_8N1, rxPin, txPin);
}

void PeopleTracker::update(uint32_t nowMs) {
  // a frame is 30 bytes 10 times a second; reading everything waiting is cheap
  int available = Serial1.available();
  while (available-- > 0) feed((uint8_t)Serial1.read(), nowMs);
}

void PeopleTracker::feed(uint8_t incomingByte, uint32_t nowMs) {
  if (frameLength < sizeof(FRAME_HEADER)) {
    // look for the header, starting again on a wrong byte (it may be the start of a header)
    if (incomingByte == FRAME_HEADER[frameLength]) {
      frameBytes[frameLength++] = incomingByte;
    } else if (incomingByte == FRAME_HEADER[0]) {
      frameBytes[0] = incomingByte;
      frameLength = 1;
    } else {
      frameLength = 0;
    }
    return;
  }
  frameBytes[frameLength++] = incomingByte;
  if (frameLength < FRAME_LENGTH) return;
  frameLength = 0;
  if (frameBytes[28] != 0x55 || frameBytes[29] != 0xCC) return;   // broken frame
  handleFrame(nowMs);
}

int16_t PeopleTracker::decodeSigned(uint8_t lowByte, uint8_t highByte) {
  uint16_t raw = (uint16_t)lowByte | ((uint16_t)highByte << 8);
  int16_t size = (int16_t)(raw & 0x7FFF);
  return (raw & 0x8000) ? size : (int16_t)-size;
}

void PeopleTracker::handleFrame(uint32_t nowMs) {
  framesSeen = true;
  lastFrameMs = nowMs;
  frameCount++;
  currentCount = 0;
  for (uint8_t targetIndex = 0; targetIndex < MAX_PEOPLE; targetIndex++) {
    const uint8_t* target = frameBytes + 4 + targetIndex * 8;
    bool empty = true;
    for (uint8_t byteIndex = 0; byteIndex < 8; byteIndex++) if (target[byteIndex]) { empty = false; break; }
    if (empty) continue;
    RadarPerson found;
    found.xMm = decodeSigned(target[0], target[1]);
    found.yMm = decodeSigned(target[2], target[3]);
    found.speedCms = decodeSigned(target[4], target[5]);
    if (found.yMm <= 0) continue;   // behind the radar: not a real person
    people[currentCount++] = found;
  }

  if (currentCount == 0) return;   // keep the last spot; following() lets it go after holdMs

  // Keep following the same person: whoever is nearest the followed spot, if close enough.
  // Otherwise (no one followed, or they left) the person nearest the radar.
  int chosenIndex = -1;
  if (following(nowMs)) {
    float bestGapMm = SAME_PERSON_MM;
    for (uint8_t personIndex = 0; personIndex < currentCount; personIndex++) {
      float gapMm = hypotf(people[personIndex].xMm - smoothXMm, people[personIndex].yMm - smoothYMm);
      if (gapMm < bestGapMm) { bestGapMm = gapMm; chosenIndex = personIndex; }
    }
  }
  bool newPerson = chosenIndex < 0;
  if (newPerson) {
    float nearestMm = 1e9f;
    for (uint8_t personIndex = 0; personIndex < currentCount; personIndex++) {
      float distanceMm = hypotf(people[personIndex].xMm, people[personIndex].yMm);
      if (distanceMm < nearestMm) { nearestMm = distanceMm; chosenIndex = personIndex; }
    }
  }
  const RadarPerson& chosen = people[chosenIndex];
  if (newPerson) {
    smoothXMm = chosen.xMm;   // a new person: look straight at them
    smoothYMm = chosen.yMm;
  } else {
    smoothXMm += (chosen.xMm - smoothXMm) * SMOOTHING;
    smoothYMm += (chosen.yMm - smoothYMm) * SMOOTHING;
  }
  followActive = true;
  followSeenMs = nowMs;
}
