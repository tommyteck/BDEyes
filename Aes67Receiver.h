// =====================================================================
//  BD Eyes - Aes67Receiver.h
//  Joins an AES67 multicast stream (RTP, L24 or L16, 48 kHz or other rates - e.g. a Q-SYS
//  AES67 transmitter or a Dante device in AES67 mode), takes one
//  channel and turns it into spectrum band levels with an FFT.
//  Runs in its own task on core 0 so the panel never stalls.
// =====================================================================
#pragma once
#include <Arduino.h>

namespace Aes67Receiver {
  static const int BAND_COUNT = 24;

  // channelIndex: 0-based channel to analyse (falls back to channel 1 if the
  // stream has fewer); channelCount: channels in the stream, 0 = detect it
  // from the RTP timestamps. Only one stream (SSRC) on the group is followed.
  bool start(const String& groupAddress, uint16_t udpPort, uint8_t channelIndex, uint8_t channelCount);
  void stop();
  bool running();

  // Band levels 0..1 (gain applied), low to high frequency
  void readBands(float* bandLevels, float gainDb);

  uint32_t packetsPerSecond();
  uint32_t millisSinceLastPacket();
  float    peakDbfs();          // recent peak level of the channel
  // Silence: audio quieter than the level (dBFS) is silent; millisSinceSound
  // is how long that has lasted (UINT32_MAX = no sound since the receiver started)
  void     setSilenceLevel(float thresholdDb);
  // Band levels from a Q-SYS RTA (BAND_COUNT values, dBFS): shown instead of the
  // board's own analysis while they keep arriving (newer than 1 s)
  void     setExternalBands(const float* bandLevelsDb);
  bool     externalBandsActive();
  uint32_t millisSinceSound();
  uint32_t badPackets();        // wrong size for the channel setup
  uint8_t  channelsInUse();     // configured, or detected (0 = not yet known)
  uint32_t otherStreamPackets();// packets from other streams on the group (ignored)
  uint32_t streamId();          // SSRC of the stream followed (0 = none)
  uint32_t lostPacketsPerSecond(); // gaps in the RTP sequence, last second
  uint32_t lostPackets();       // since start
  uint16_t samplesPerPacket();  // per channel (48 = 1 ms packets)
  uint8_t  bitsPerSample();     // 24 (L24) or 16 (L16)
  uint8_t  payloadType();       // RTP payload type of the last packet
  uint32_t timestampStep();     // RTP timestamp change between the last two packets
  uint16_t sequenceStep();      // sequence number change between them (1 = next packet)
  uint32_t droppedLatePackets();// duplicate / out-of-order packets dropped since start
  uint16_t payloadBytes();      // audio bytes in the last packet
  uint32_t sampleRate();        // measured from the stream: 44100, 48000, ...
  uint32_t datagramsPerSecond();// everything arriving on the port, before any checks
  bool     formatDetected();    // channels and sample size worked out
  const char* socketStatus();   // socket / multicast join result
}
