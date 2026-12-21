// =====================================================================
//  BD Eyes - EyeTimeline.h
//  Keeps the two panels' eyes in step over a jittery network.
//
//  Left stamps every eye pose it sends with its own clock. Both panels keep
//  the stamped poses here and draw the pose from EYE_PLAYBACK_DELAY_MS ago
//  (on Left's clock), filling in between samples. Right works out Left's
//  clock from the stamps, so a packet that arrives late or bunched up still
//  lands in the timeline before it's needed, and both panels show the same
//  pose at the same moment.
//
//  By TomTek Designs
// =====================================================================
#pragma once
#include <Arduino.h>
#include "SharedState.h"

static const uint32_t EYE_PLAYBACK_DELAY_MS = 120;   // covers network jitter up to about 0.1 s

class EyeTimeline {
public:
  // Add a pose stamped with Left's clock. Older or repeated stamps are ignored.
  void add(uint32_t stampMs, const EyeState& pose) {
    if (sampleCount > 0 && (int32_t)(stampMs - samples[newestIndex].stampMs) <= 0) return;
    newestIndex = (newestIndex + 1) % SAMPLE_CAPACITY;
    samples[newestIndex].stampMs = stampMs;
    samples[newestIndex].pose = pose;
    if (sampleCount < SAMPLE_CAPACITY) sampleCount++;
  }

  bool empty() const { return sampleCount == 0; }

  // Visit the samples stamped after sinceMs, oldest first (for the web page preview)
  template <typename Visitor> void forEachSince(uint32_t sinceMs, Visitor visit) const {
    for (uint8_t sampleNumber = 0; sampleNumber < sampleCount; sampleNumber++) {
      const Sample& sample = samples[(newestIndex + SAMPLE_CAPACITY - sampleCount + 1 + sampleNumber) % SAMPLE_CAPACITY];
      if ((int32_t)(sample.stampMs - sinceMs) > 0) visit(sample.stampMs, sample.pose);
    }
  }
  void clear() { sampleCount = 0; }

  // The pose at a moment on Left's clock: in-between samples are blended;
  // before the oldest or after the newest, the nearest sample is held.
  EyeState poseAt(uint32_t stampMs) const {
    if (sampleCount == 0) return EyeState{ 0, 0, 255, 128, 0, 0, 0, 255, 0, 0 };
    const Sample& newest = samples[newestIndex];
    if ((int32_t)(stampMs - newest.stampMs) >= 0) return newest.pose;
    // Walk back from the newest sample to the pair around stampMs
    for (uint8_t stepsBack = 1; stepsBack < sampleCount; stepsBack++) {
      const Sample& later   = samples[(newestIndex + SAMPLE_CAPACITY - stepsBack + 1) % SAMPLE_CAPACITY];
      const Sample& earlier = samples[(newestIndex + SAMPLE_CAPACITY - stepsBack) % SAMPLE_CAPACITY];
      if ((int32_t)(stampMs - earlier.stampMs) >= 0) {
        uint32_t spanMs = later.stampMs - earlier.stampMs;
        float blend = spanMs ? (float)(stampMs - earlier.stampMs) / (float)spanMs : 0.0f;
        return blendPoses(earlier.pose, later.pose, blend);
      }
    }
    return samples[(newestIndex + SAMPLE_CAPACITY - sampleCount + 1) % SAMPLE_CAPACITY].pose;   // older than all: oldest
  }

private:
  struct Sample { uint32_t stampMs; EyeState pose; };
  static const uint8_t SAMPLE_CAPACITY = 32;   // about 1 s at 30 poses a second
  Sample  samples[SAMPLE_CAPACITY];
  uint8_t newestIndex = 0;
  uint8_t sampleCount = 0;

  static int blendValue(int fromValue, int toValue, float blend) {
    return fromValue + (int)lroundf((toValue - fromValue) * blend);
  }
  static EyeState blendPoses(const EyeState& fromPose, const EyeState& toPose, float blend) {
    EyeState blended = fromPose;                    // colour, style and wink side: from the earlier pose
    blended.gazeX     = (int8_t)blendValue(fromPose.gazeX, toPose.gazeX, blend);
    blended.gazeY     = (int8_t)blendValue(fromPose.gazeY, toPose.gazeY, blend);
    blended.lidOpen   = (uint8_t)blendValue(fromPose.lidOpen, toPose.lidOpen, blend);
    blended.pupilSize = (uint8_t)blendValue(fromPose.pupilSize, toPose.pupilSize, blend);
    blended.winkLid   = (uint8_t)blendValue(fromPose.winkLid, toPose.winkLid, blend);
    blended.surprise  = (uint8_t)blendValue(fromPose.surprise, toPose.surprise, blend);
    blended.vergence  = (int8_t)blendValue(fromPose.vergence, toPose.vergence, blend);
    return blended;
  }
};

// Right: Left's clock from the stamps. A stamp's receive time minus the stamp is
// the clock difference plus that packet's delay, so the smallest value seen is
// the best estimate; it creeps up 1 ms a second so it follows the clocks drifting.
class LeaderClock {
public:
  void noteStamp(uint32_t stampMs, uint32_t receivedMs) {
    int32_t sampleOffset = (int32_t)(receivedMs - stampMs);
    if (!known) { offsetMs = sampleOffset; lastCreepMs = receivedMs; known = true; return; }
    uint32_t creepSteps = (receivedMs - lastCreepMs) / 1000;
    if (creepSteps) { offsetMs += (int32_t)creepSteps; lastCreepMs += creepSteps * 1000; }
    if (sampleOffset < offsetMs) offsetMs = sampleOffset;
  }
  bool isKnown() const { return known; }
  void forget() { known = false; }
  uint32_t leaderNow(uint32_t localMs) const { return localMs - (uint32_t)offsetMs; }

private:
  bool     known = false;
  int32_t  offsetMs = 0;
  uint32_t lastCreepMs = 0;
};

// [[stamp,gazeX,gazeY,lid,pupil,style,winkSide,winkLid,surprise,vergence], ...] after sinceMs, oldest first
inline String eyeSamplesJson(const EyeTimeline& timeline, uint32_t sinceMs) {
  String json = "[";
  bool firstSample = true;
  timeline.forEachSince(sinceMs, [&](uint32_t stampMs, const EyeState& pose) {
    if (!firstSample) json += ",";
    firstSample = false;
    json += "[" + String(stampMs) + "," + String(pose.gazeX) + "," + String(pose.gazeY) + "," + String(pose.lidOpen) + "," +
            String(pose.pupilSize) + "," + String(pose.style) + "," + String(pose.winkSide) + "," + String(pose.winkLid) + "," +
            String(pose.surprise) + "," + String(pose.vergence) + "]";
  });
  return json + "]";
}
