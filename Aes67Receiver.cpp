// =====================================================================
//  BD Eyes - Aes67Receiver.cpp
// =====================================================================
#include "Aes67Receiver.h"
#include <math.h>
#include <lwip/sockets.h>
#include <lwip/inet.h>
#include <fcntl.h>
#include <errno.h>

// AES67: 48 kHz, 24-bit big-endian (L24). 16-bit (L16) streams are
// recognised from the packet size when the sizes can't be L24.
static float          streamSampleRate  = 48000.0f;   // measured from the stream (44.1 / 48 / 96 kHz ...)
static const int      RECEIVE_BUFFER_BYTES = 32768;   // socket buffer: ~30 ms of a 64-channel stream
static const int      FFT_SIZE          = 1024;     // ~47 Hz per bin
static const int      FFT_HOP           = 512;      // ~94 analyses per second
static const float    LOWEST_BAND_HZ    = 45.0f;
static const float    HIGHEST_BAND_HZ   = 16000.0f;
static const float    FLOOR_DB          = -72.0f;

static TaskHandle_t receiverTask = nullptr;
static volatile bool keepRunning = false;
static portMUX_TYPE bandLock = portMUX_INITIALIZER_UNLOCKED;

static IPAddress multicastGroup;
static uint16_t  multicastPort = 5004;
static uint8_t   wantedChannel = 0;        // channel this panel shows (0-based)
static uint8_t   configuredChannels = 0;   // 0 = detect from the stream
static volatile uint8_t  activeChannels = 0;     // channels in use (configured or detected)
static volatile uint32_t lockedSsrc = 0;         // stream followed (others on the group ignored)
static volatile bool     streamLocked = false;   // separate flag: 0 is a valid SSRC (Q-SYS AES67 transmitters use it)
static volatile uint32_t ignoredPackets = 0;     // packets from other streams

static float     bandDb[Aes67Receiver::BAND_COUNT];     // latest analysis, dBFS
static volatile uint32_t lastPacketMs = 0;
static volatile uint32_t packetRate = 0;
static volatile uint32_t wrongSizeCounter = 0;
static volatile float    recentPeakDb = -120.0f;
static volatile float    soundThresholdDb = -50.0f;   // a block peak at or above this counts as sound
static volatile uint32_t lastSoundMs = 0;              // 0 = no sound since the receiver started
static volatile uint32_t externalBandsMs = 0;          // last band levels from Q-SYS (0 = none yet)
static const uint32_t    EXTERNAL_FRESH_MS = 1000;     // Q-SYS levels count while newer than this
static volatile uint8_t  bytesPerSample = 3;            // 3 = L24, 2 = L16
static volatile uint16_t framesPerPacketSeen = 0;       // samples per channel in a packet
static volatile uint32_t lostPacketTotal = 0;           // by RTP sequence number
static volatile uint32_t lostPacketRate = 0;            // lost in the last second
static volatile uint32_t contiguityResets = 0;

// FFT work buffers (allocated when started)
static float* sampleRing = nullptr;      // FFT_SIZE
static float* realPart = nullptr;
static float* imagPart = nullptr;
static float* hannWindow = nullptr;
static float* cosineTable = nullptr;     // FFT_SIZE / 2
static float* sineTable = nullptr;
static int    bandFirstBin[Aes67Receiver::BAND_COUNT];
static int    bandLastBin[Aes67Receiver::BAND_COUNT];

static void prepareTables() {
  for (int sampleIndex = 0; sampleIndex < FFT_SIZE; sampleIndex++) {
    hannWindow[sampleIndex] = 0.5f - 0.5f * cosf(2.0f * PI * sampleIndex / (FFT_SIZE - 1));
  }
  for (int tableIndex = 0; tableIndex < FFT_SIZE / 2; tableIndex++) {
    cosineTable[tableIndex] = cosf(2.0f * PI * tableIndex / FFT_SIZE);
    sineTable[tableIndex]   = -sinf(2.0f * PI * tableIndex / FFT_SIZE);
  }
}

// Log-spaced bands, each at least one bin wide (depends on the sample rate)
static void prepareBands() {
  float binWidthHz = streamSampleRate / FFT_SIZE;
  int previousLastBin = 0;
  for (int bandIndex = 0; bandIndex < Aes67Receiver::BAND_COUNT; bandIndex++) {
    float upperHz = LOWEST_BAND_HZ * powf(HIGHEST_BAND_HZ / LOWEST_BAND_HZ,
                                         (float)(bandIndex + 1) / Aes67Receiver::BAND_COUNT);
    int firstBin = previousLastBin + 1;
    int lastBin = (int)(upperHz / binWidthHz);
    if (lastBin < firstBin) lastBin = firstBin;
    if (lastBin > FFT_SIZE / 2 - 1) lastBin = FFT_SIZE / 2 - 1;
    bandFirstBin[bandIndex] = firstBin;
    bandLastBin[bandIndex] = lastBin;
    previousLastBin = lastBin;
  }
}

static void runFft() {
  // bit-reversal permutation
  int reversedIndex = 0;
  for (int sampleIndex = 0; sampleIndex < FFT_SIZE - 1; sampleIndex++) {
    if (sampleIndex < reversedIndex) {
      float swapReal = realPart[sampleIndex]; realPart[sampleIndex] = realPart[reversedIndex]; realPart[reversedIndex] = swapReal;
      float swapImag = imagPart[sampleIndex]; imagPart[sampleIndex] = imagPart[reversedIndex]; imagPart[reversedIndex] = swapImag;
    }
    int bitMask = FFT_SIZE >> 1;
    while (bitMask <= reversedIndex) { reversedIndex -= bitMask; bitMask >>= 1; }
    reversedIndex += bitMask;
  }
  // butterflies
  for (int spanSize = 2; spanSize <= FFT_SIZE; spanSize <<= 1) {
    int halfSpan = spanSize >> 1;
    int tableStep = FFT_SIZE / spanSize;
    for (int groupStart = 0; groupStart < FFT_SIZE; groupStart += spanSize) {
      for (int pairIndex = 0; pairIndex < halfSpan; pairIndex++) {
        float twiddleReal = cosineTable[pairIndex * tableStep];
        float twiddleImag = sineTable[pairIndex * tableStep];
        int topIndex = groupStart + pairIndex;
        int bottomIndex = topIndex + halfSpan;
        float productReal = realPart[bottomIndex] * twiddleReal - imagPart[bottomIndex] * twiddleImag;
        float productImag = realPart[bottomIndex] * twiddleImag + imagPart[bottomIndex] * twiddleReal;
        realPart[bottomIndex] = realPart[topIndex] - productReal;
        imagPart[bottomIndex] = imagPart[topIndex] - productImag;
        realPart[topIndex] += productReal;
        imagPart[topIndex] += productImag;
      }
    }
  }
}

static void analyse(int ringWritePos) {
  // Oldest sample first, windowed
  float blockPeak = 0;
  for (int sampleIndex = 0; sampleIndex < FFT_SIZE; sampleIndex++) {
    float sampleValue = sampleRing[(ringWritePos + sampleIndex) % FFT_SIZE];
    blockPeak = fmaxf(blockPeak, fabsf(sampleValue));
    realPart[sampleIndex] = sampleValue * hannWindow[sampleIndex];
    imagPart[sampleIndex] = 0;
  }
  runFft();

  // Full-scale sine with a Hann window peaks at FFT_SIZE / 4
  const float fullScale = FFT_SIZE / 4.0f;
  float newBandDb[Aes67Receiver::BAND_COUNT];
  for (int bandIndex = 0; bandIndex < Aes67Receiver::BAND_COUNT; bandIndex++) {
    float strongest = 0;
    for (int binIndex = bandFirstBin[bandIndex]; binIndex <= bandLastBin[bandIndex]; binIndex++) {
      float binMagnitude = sqrtf(realPart[binIndex] * realPart[binIndex] + imagPart[binIndex] * imagPart[binIndex]);
      strongest = fmaxf(strongest, binMagnitude);
    }
    newBandDb[bandIndex] = 20.0f * log10f(strongest / fullScale + 1e-7f);
  }
  if (!Aes67Receiver::externalBandsActive()) {    // levels from Q-SYS take precedence while they arrive
    portENTER_CRITICAL(&bandLock);
    memcpy(bandDb, newBandDb, sizeof(bandDb));
    portEXIT_CRITICAL(&bandLock);
  }

  float blockPeakDb = 20.0f * log10f(blockPeak + 1e-7f);
  recentPeakDb = fmaxf(blockPeakDb, recentPeakDb - 0.5f);
  if (blockPeakDb >= soundThresholdDb) lastSoundMs = millis();
}

// What the last packets looked like, for the web page while the format is unknown
static volatile uint32_t lastTimestampStep = 0;   // RTP timestamp moved this much since the packet before
static volatile uint16_t lastSequenceStep = 0;    // sequence number moved this much (1 = next packet)
static volatile uint32_t latePackets = 0;         // duplicate or out-of-order packets dropped
static uint32_t lockStartedMs = 0;                // when this stream was locked (for the AES67 fallback)
static uint16_t steadyPayloadBytes = 0;           // payload size seen over and over
static uint16_t steadyPayloadCount = 0;
static uint32_t detectionCandidate = 0;
static uint8_t  detectionVotes = 0;
static const uint16_t MAX_FRAMES_PER_PACKET = 2048;
// Sample rates a stream may use: the measured rate snaps to the nearest
static const float KNOWN_RATES[] = { 32000.0f, 44100.0f, 48000.0f, 88200.0f, 96000.0f };
static volatile bool formatKnown = false;         // channels and sample size worked out
static volatile uint8_t  lastPayloadType = 0;
static volatile uint16_t lastPayloadBytes = 0;

// A UDP socket joined to the group, set up the same way as the Arduino
// core's NetworkUDP::beginMulticast (which is known to work on both WiFi and
// Ethernet): wildcard bind, non-blocking, IP_ADD_MEMBERSHIP on any interface.
// Unlike WiFiUDP it reads whole datagrams up to 4 KB.
static char socketSetupNote[64] = "not started";

static int openMulticastSocket() {
  int socketHandle = socket(AF_INET, SOCK_DGRAM, 0);
  if (socketHandle < 0) { snprintf(socketSetupNote, sizeof(socketSetupNote), "socket() failed (%d)", errno); return -1; }
  int reuse = 1;
  setsockopt(socketHandle, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
  struct sockaddr_in bindAddress;
  memset(&bindAddress, 0, sizeof(bindAddress));
  bindAddress.sin_family = AF_INET;
  bindAddress.sin_port = htons(multicastPort);
  bindAddress.sin_addr.s_addr = htonl(INADDR_ANY);
  if (bind(socketHandle, (struct sockaddr*)&bindAddress, sizeof(bindAddress)) < 0) {
    snprintf(socketSetupNote, sizeof(socketSetupNote), "bind to port %u failed (%d)", multicastPort, errno);
    close(socketHandle);
    return -1;
  }
  fcntl(socketHandle, F_SETFL, O_NONBLOCK);
  struct ip_mreq membership;
  memset(&membership, 0, sizeof(membership));
  membership.imr_multiaddr.s_addr = (in_addr_t)multicastGroup;
  membership.imr_interface.s_addr = htonl(INADDR_ANY);
  if (setsockopt(socketHandle, IPPROTO_IP, IP_ADD_MEMBERSHIP, &membership, sizeof(membership)) < 0) {
    snprintf(socketSetupNote, sizeof(socketSetupNote), "port %u open, multicast join failed (%d)", multicastPort, errno);
  } else {
    snprintf(socketSetupNote, sizeof(socketSetupNote), "port %u open, group joined", multicastPort);
  }
  Serial.printf("[AES67] Socket: %s\n", socketSetupNote);
  return socketHandle;
}

// Receive state (one receiver task)
static int      ringWritePos = 0;
static int      samplesSinceAnalysis = 0;
static int      contiguousSamples = 0;     // samples since the last gap (an FFT needs FFT_SIZE of them)
static bool     haveSequence = false;
static uint16_t expectedSequence = 0;
static uint32_t lastTimestamp = 0;
static int      previousPayloadBytes = 0;
static uint32_t packetsInWindow = 0, lostInWindow = 0, framesInWindow = 0, datagramsInWindow = 0;
static volatile uint32_t datagramRate = 0;          // everything arriving on the port, before any checks

static void resetReceiveState() {
  ringWritePos = samplesSinceAnalysis = contiguousSamples = 0;
  haveSequence = false;
  expectedSequence = 0;
  lastTimestamp = 0;
  previousPayloadBytes = 0;
  packetsInWindow = lostInWindow = framesInWindow = datagramsInWindow = 0;
}

// One RTP packet: header checks, stream lock, loss tracking, format
// detection, then the chosen channel's samples into the FFT ring
static void handlePacket(const uint8_t* packetBuffer, int bytesRead) {
  if (bytesRead < 12 || (packetBuffer[0] >> 6) != 2) return;     // not RTP v2

  // RTP header: 12 bytes + 4 per CSRC + optional extension
  int payloadStart = 12 + 4 * (packetBuffer[0] & 0x0F);
  if (packetBuffer[0] & 0x10) {
    if (bytesRead < payloadStart + 4) return;
    int extensionWords = (packetBuffer[payloadStart + 2] << 8) | packetBuffer[payloadStart + 3];
    payloadStart += 4 + extensionWords * 4;
  }
  int payloadBytes = bytesRead - payloadStart;
  if (payloadBytes <= 0) return;

  uint16_t packetSequence = ((uint16_t)packetBuffer[2] << 8) | packetBuffer[3];
  uint32_t packetTimestamp = ((uint32_t)packetBuffer[4] << 24) | ((uint32_t)packetBuffer[5] << 16) |
                             ((uint32_t)packetBuffer[6] << 8) | packetBuffer[7];
  uint32_t packetSsrc = ((uint32_t)packetBuffer[8] << 24) | ((uint32_t)packetBuffer[9] << 16) |
                        ((uint32_t)packetBuffer[10] << 8) | packetBuffer[11];

  // Follow one stream: lock to the first SSRC heard, drop the lock if it
  // goes quiet for 2 s (another stream on the same group can take over)
  if (streamLocked && packetSsrc != lockedSsrc) {
    if (millis() - lastPacketMs < 2000) { ignoredPackets = ignoredPackets + 1; return; }
    streamLocked = false;
  }
  if (!streamLocked) {
    streamLocked = true;
    lockedSsrc = packetSsrc;
    lockStartedMs = millis();
    steadyPayloadCount = 0;
    haveSequence = false;
    detectionVotes = 0;
    formatKnown = false;
    contiguousSamples = 0;
    if (configuredChannels == 0) activeChannels = 0;
  }
  lastPacketMs = millis();
  packetsInWindow++;

  // Lost or out-of-order packets: count them, and start the audio afresh
  bool hadSequence = haveSequence;
  uint16_t sequenceStep = (uint16_t)(packetSequence - expectedSequence) + 1;   // 1 = next packet, 2 = one lost, ...
  bool consecutive = haveSequence && packetSequence == expectedSequence;
  if (haveSequence && !consecutive) {
    uint16_t missing = (uint16_t)(packetSequence - expectedSequence);
    if (missing < 1000) {                          // ahead: packets lost
      lostPacketTotal = lostPacketTotal + missing;
      lostInWindow += missing;
    } else if ((uint16_t)(expectedSequence - packetSequence) < 1000) {
      latePackets = latePackets + 1;
      return;                                    // late duplicate / reordered: drop it
    }
    contiguousSamples = 0;
    contiguityResets = contiguityResets + 1;
  }
  uint32_t timestampStep = packetTimestamp - lastTimestamp;
  if (hadSequence) { lastTimestampStep = timestampStep; lastSequenceStep = sequenceStep; }
  haveSequence = true;
  expectedSequence = packetSequence + 1;
  lastTimestamp = packetTimestamp;

  // The timestamp step is the sample count of the PREVIOUS packet (senders
  // that split audio into packets of different sizes make this matter)
  int previousPayload = previousPayloadBytes;
  previousPayloadBytes = payloadBytes;
  bool usableStep = consecutive && timestampStep > 0 && timestampStep <= MAX_FRAMES_PER_PACKET;
  if (usableStep) framesPerPacketSeen = timestampStep;
  // Across lost packets (WiFi multicast can lose every other one): AES67 packets
  // are all the same size, so the timestamp moved the same amount per packet
  uint32_t gapFrames = 0;
  if (!consecutive && hadSequence && sequenceStep >= 2 && sequenceStep <= 64 &&
      previousPayload == payloadBytes && timestampStep % sequenceStep == 0) {
    gapFrames = timestampStep / sequenceStep;
    if (gapFrames == 0 || gapFrames > MAX_FRAMES_PER_PACKET) gapFrames = 0;
    else framesPerPacketSeen = gapFrames;
  }
  uint8_t payloadType = packetBuffer[1] & 0x7F;
  lastPayloadType = payloadType;
  lastPayloadBytes = payloadBytes;
  // Same-size packets again and again (AES67 sends them all the same size)
  if (payloadBytes == steadyPayloadBytes) { if (steadyPayloadCount < 60000) steadyPayloadCount++; }
  else { steadyPayloadBytes = payloadBytes; steadyPayloadCount = 1; }
  // Fallback: no usable packet pairs after 2 s of steady packets (heavy loss or
  // reordering on WiFi): take the AES67 default, 1 ms of 24-bit audio at 48 kHz
  // per packet, so the channel count follows from the size (288 bytes = 2 ch)
  if (!formatKnown && millis() - lockStartedMs > 2000 && steadyPayloadCount > 50) {
    uint8_t fallbackChannels = 0, fallbackSampleBytes = 3;
    if (configuredChannels != 0) {
      if (payloadBytes % (3 * configuredChannels) == 0) fallbackChannels = configuredChannels;
      else if (payloadBytes % (2 * configuredChannels) == 0) { fallbackChannels = configuredChannels; fallbackSampleBytes = 2; }
    } else if (payloadBytes % 144 == 0 && payloadBytes / 144 <= 64) {
      fallbackChannels = payloadBytes / 144;    // 48 frames x 3 bytes per channel
    }
    if (fallbackChannels) {
      activeChannels = fallbackChannels;
      bytesPerSample = fallbackSampleBytes;
      formatKnown = true;
      contiguousSamples = 0;
      Serial.printf("[AES67] Stream %08lx: no usable packet pairs, taking the AES67 default: %u channels, L%u (%d bytes per packet)\n",
                    (unsigned long)lockedSsrc, activeChannels, bytesPerSample * 8, payloadBytes);
    }
  }
  if (!formatKnown) {
    uint32_t candidateChannels = 0;
    uint8_t candidateSampleBytes = 0;
    if (payloadType == 10 || payloadType == 11) {
      // Static RTP payload types (RFC 3551): 10 = L16 stereo 44.1 kHz, 11 = L16 mono 44.1 kHz
      candidateChannels = payloadType == 10 ? 2 : 1;
      candidateSampleBytes = 2;
      detectionVotes = 2;                      // no need to wait for agreement
      if (streamSampleRate != 44100.0f) { streamSampleRate = 44100.0f; prepareBands(); }
    } else {
      uint32_t bytesPerFrame;
      if (usableStep && previousPayload > 0 && previousPayload % timestampStep == 0) bytesPerFrame = previousPayload / timestampStep;
      else if (gapFrames && payloadBytes % gapFrames == 0) bytesPerFrame = payloadBytes / gapFrames;
      else return;
      if (configuredChannels != 0) {
        candidateChannels = configuredChannels;
        candidateSampleBytes = (bytesPerFrame == configuredChannels * 2u) ? 2 : 3;
      } else if (bytesPerFrame % 3 == 0) {
        candidateChannels = bytesPerFrame / 3; candidateSampleBytes = 3;   // L24 (AES67 default)
      } else {
        candidateChannels = bytesPerFrame / 2; candidateSampleBytes = 2;   // L16
      }
    }
    if (configuredChannels != 0) candidateChannels = configuredChannels;
    if (candidateChannels < 1 || candidateChannels > 64) return;
    uint32_t candidateKey = candidateChannels * 10 + candidateSampleBytes;
    if (candidateKey == detectionCandidate) detectionVotes++;
    else { detectionCandidate = candidateKey; detectionVotes = detectionVotes >= 2 ? 3 : 1; }
    if (detectionVotes < 3) return;
    activeChannels = candidateChannels;
    bytesPerSample = candidateSampleBytes;
    formatKnown = true;
    contiguousSamples = 0;
    Serial.printf("[AES67] Stream %08lx: %u channels, L%u, payload type %u, %u bytes per packet\n",
                  (unsigned long)lockedSsrc, activeChannels, bytesPerSample * 8, payloadType, payloadBytes);
  }

  int sampleBytes = bytesPerSample;
  int frameBytes = sampleBytes * activeChannels;
  if (frameBytes == 0 || payloadBytes % frameBytes != 0) {
    wrongSizeCounter = wrongSizeCounter + 1;
    contiguousSamples = 0;
    return;
  }
  uint8_t channelToShow = wantedChannel < activeChannels ? wantedChannel : 0;

  int framesInPacket = payloadBytes / frameBytes;
  const uint8_t* samplePointer = packetBuffer + payloadStart + channelToShow * sampleBytes;
  for (int frameIndex = 0; frameIndex < framesInPacket; frameIndex++) {
    int32_t sampleInt;
    if (sampleBytes == 3) {
      sampleInt = ((int32_t)((samplePointer[0] << 24) | (samplePointer[1] << 16) | (samplePointer[2] << 8))) >> 8;
      sampleRing[ringWritePos] = sampleInt / 8388608.0f;
    } else {
      sampleInt = (int16_t)((samplePointer[0] << 8) | samplePointer[1]);
      sampleRing[ringWritePos] = sampleInt / 32768.0f;
    }
    ringWritePos = (ringWritePos + 1) % FFT_SIZE;
    samplePointer += frameBytes;
    if (contiguousSamples < FFT_SIZE) contiguousSamples++;
    // Analyse a full FFT window of unbroken audio. If gaps keep coming
    // (heavy packet loss), analyse anyway rather than freeze the display.
    ++samplesSinceAnalysis;
    bool cleanWindow = contiguousSamples >= FFT_SIZE && samplesSinceAnalysis >= FFT_HOP;
    bool overdue = samplesSinceAnalysis >= FFT_SIZE * 2;
    if (cleanWindow || overdue) {
      samplesSinceAnalysis = 0;
      analyse(ringWritePos);
    }
  }
  framesInWindow += framesInPacket;
}

static void receiverLoop(void* unusedParameter) {
  int socketHandle = openMulticastSocket();
  if (socketHandle < 0) Serial.printf("[AES67] %s\n", socketSetupNote);
  static uint8_t packetBuffer[4096];      // larger than one Ethernet frame: some senders use fragmented ~2 KB packets
  resetReceiveState();
  uint32_t rateWindowStartMs = millis();
  uint32_t lastReportMs = millis();

  while (keepRunning && socketHandle >= 0) {
    uint32_t nowMs = millis();
    if (nowMs - rateWindowStartMs >= 1000) {
      // Sample rate from samples received per second (lost packets added back)
      if (packetsInWindow > 20 && framesPerPacketSeen) {
        float measuredRate = (float)(framesInWindow + lostInWindow * framesPerPacketSeen) * 1000.0f / (nowMs - rateWindowStartMs);
        float nearestRate = KNOWN_RATES[0];
        for (float knownRate : KNOWN_RATES) if (fabsf(knownRate - measuredRate) < fabsf(nearestRate - measuredRate)) nearestRate = knownRate;
        if (fabsf(nearestRate - measuredRate) < nearestRate * 0.04f && nearestRate != streamSampleRate) {
          streamSampleRate = nearestRate;
          prepareBands();
          Serial.printf("[AES67] Sample rate %.1f kHz\n", streamSampleRate / 1000.0f);
        }
      }
      packetRate = packetsInWindow;
      datagramRate = datagramsInWindow;
      datagramsInWindow = 0;
      lostPacketRate = lostInWindow;
      packetsInWindow = 0;
      lostInWindow = 0;
      framesInWindow = 0;
      rateWindowStartMs = nowMs;
    }
    if (nowMs - lastReportMs >= 10000 && packetRate > 0 && !formatKnown) {
      lastReportMs = nowMs;
      Serial.printf("[AES67] Format unknown: %lu pkt/s, payload %d bytes, type %u, timestamp step %lu per %u packet(s), %lu late\n",
                    (unsigned long)packetRate, lastPayloadBytes, lastPayloadType, (unsigned long)lastTimestampStep,
                    lastSequenceStep, (unsigned long)latePackets);
    } else if (nowMs - lastReportMs >= 10000 && packetRate > 0) {
      lastReportMs = nowMs;
      Serial.printf("[AES67] %lu pkt/s, %lu lost/s (%lu total), %u ch L%u %.1f kHz, %u samples/packet, peak %.0f dBFS\n",
                    (unsigned long)packetRate, (unsigned long)lostPacketRate, (unsigned long)lostPacketTotal,
                    activeChannels, bytesPerSample * 8, streamSampleRate / 1000.0f, framesPerPacketSeen, recentPeakDb);
    }

    // Read everything queued, then sleep a tick
    int bytesRead = recvfrom(socketHandle, packetBuffer, sizeof(packetBuffer), MSG_DONTWAIT, nullptr, nullptr);
    if (bytesRead <= 0) { vTaskDelay(1); continue; }
    datagramsInWindow++;
    handlePacket(packetBuffer, bytesRead);
  }

  if (socketHandle >= 0) close(socketHandle);
  receiverTask = nullptr;
  vTaskDelete(nullptr);
}

bool Aes67Receiver::start(const String& groupAddress, uint16_t udpPort, uint8_t channelIndex, uint8_t channelCount) {
  stop();
  if (!multicastGroup.fromString(groupAddress)) {
    Serial.printf("[AES67] Bad multicast address: %s\n", groupAddress.c_str());
    return false;
  }
  multicastPort = udpPort;
  configuredChannels = channelCount > 64 ? 64 : channelCount;
  activeChannels = configuredChannels;
  wantedChannel = channelIndex;
  lockedSsrc = 0;
  streamLocked = false;
  ignoredPackets = 0;
  lastSoundMs = 0;

  if (!sampleRing) {
    sampleRing  = (float*)calloc(FFT_SIZE, sizeof(float));
    realPart    = (float*)calloc(FFT_SIZE, sizeof(float));
    imagPart    = (float*)calloc(FFT_SIZE, sizeof(float));
    hannWindow  = (float*)calloc(FFT_SIZE, sizeof(float));
    cosineTable = (float*)calloc(FFT_SIZE / 2, sizeof(float));
    sineTable   = (float*)calloc(FFT_SIZE / 2, sizeof(float));
    if (!sampleRing || !realPart || !imagPart || !hannWindow || !cosineTable || !sineTable) return false;
    prepareTables();
    prepareBands();
  }
  for (int bandIndex = 0; bandIndex < BAND_COUNT; bandIndex++) bandDb[bandIndex] = -120.0f;
  wrongSizeCounter = 0;
  packetRate = 0;
  lastPacketMs = 0;
  lostPacketTotal = 0;
  lostPacketRate = 0;
  contiguityResets = 0;
  framesPerPacketSeen = 0;
  bytesPerSample = 3;
  detectionCandidate = 0;
  detectionVotes = 0;
  formatKnown = false;
  if (streamSampleRate != 48000.0f && cosineTable) { streamSampleRate = 48000.0f; prepareBands(); }

  keepRunning = true;
  xTaskCreatePinnedToCore(receiverLoop, "aes67", 6144, nullptr, 3, &receiverTask, 0);
  if (configuredChannels) {
    Serial.printf("[AES67] Listening %s:%u, channel %u of %u\n", groupAddress.c_str(), udpPort,
                  wantedChannel + 1, configuredChannels);
  } else {
    Serial.printf("[AES67] Listening %s:%u, channel %u, channel count from the stream\n", groupAddress.c_str(), udpPort,
                  wantedChannel + 1);
  }
  return true;
}

void Aes67Receiver::stop() {
  if (!receiverTask) return;
  keepRunning = false;
  for (int waitCount = 0; waitCount < 50 && receiverTask; waitCount++) delay(10);
}

bool Aes67Receiver::running() { return receiverTask != nullptr; }

void Aes67Receiver::readBands(float* bandLevels, float gainDb) {
  float bandCopy[BAND_COUNT];
  portENTER_CRITICAL(&bandLock);
  memcpy(bandCopy, bandDb, sizeof(bandCopy));
  portEXIT_CRITICAL(&bandLock);
  bool signalStale = millisSinceLastPacket() > 500 && !externalBandsActive();
  for (int bandIndex = 0; bandIndex < BAND_COUNT; bandIndex++) {
    // a little tilt so treble isn't always tiny next to the bass
    float tiltDb = bandIndex * 0.5f;
    float levelDb = bandCopy[bandIndex] + gainDb + tiltDb;
    float levelValue = (levelDb - FLOOR_DB) / -FLOOR_DB;
    bandLevels[bandIndex] = signalStale ? 0.0f : constrain(levelValue, 0.0f, 1.0f);
  }
}

uint32_t Aes67Receiver::packetsPerSecond() { return running() ? packetRate : 0; }

uint32_t Aes67Receiver::millisSinceLastPacket() {
  if (lastPacketMs == 0) return UINT32_MAX;
  return millis() - lastPacketMs;
}

void Aes67Receiver::setSilenceLevel(float thresholdDb) { soundThresholdDb = thresholdDb; }

// Band levels worked out by a Q-SYS RTA (dBFS per band, BAND_COUNT of them): shown
// instead of this board's own analysis while they keep coming, and used for silence
void Aes67Receiver::setExternalBands(const float* bandLevelsDb) {
  float loudestDb = -120.0f;
  portENTER_CRITICAL(&bandLock);
  for (int bandIndex = 0; bandIndex < BAND_COUNT; bandIndex++) {
    bandDb[bandIndex] = bandLevelsDb[bandIndex];
    if (bandLevelsDb[bandIndex] > loudestDb) loudestDb = bandLevelsDb[bandIndex];
  }
  portEXIT_CRITICAL(&bandLock);
  uint32_t nowMs = millis();
  externalBandsMs = nowMs ? nowMs : 1;
  if (loudestDb >= soundThresholdDb) lastSoundMs = externalBandsMs;
}

bool Aes67Receiver::externalBandsActive() {
  uint32_t receivedMs = externalBandsMs;
  return receivedMs != 0 && millis() - receivedMs < EXTERNAL_FRESH_MS;
}

uint32_t Aes67Receiver::millisSinceSound() {
  uint32_t soundMs = lastSoundMs;
  return soundMs == 0 ? UINT32_MAX : millis() - soundMs;
}

float Aes67Receiver::peakDbfs() { return millisSinceLastPacket() > 1000 ? -120.0f : recentPeakDb; }

uint32_t Aes67Receiver::badPackets() { return wrongSizeCounter; }

uint8_t  Aes67Receiver::channelsInUse() { return activeChannels; }
uint32_t Aes67Receiver::otherStreamPackets() { return ignoredPackets; }
uint32_t Aes67Receiver::streamId() { return lockedSsrc; }
uint32_t Aes67Receiver::lostPacketsPerSecond() { return running() ? lostPacketRate : 0; }
uint32_t Aes67Receiver::lostPackets() { return lostPacketTotal; }
uint16_t Aes67Receiver::samplesPerPacket() { return framesPerPacketSeen; }
uint8_t  Aes67Receiver::bitsPerSample() { return bytesPerSample * 8; }
uint8_t  Aes67Receiver::payloadType() { return lastPayloadType; }
uint32_t Aes67Receiver::timestampStep() { return lastTimestampStep; }
uint16_t Aes67Receiver::sequenceStep() { return lastSequenceStep; }
uint32_t Aes67Receiver::droppedLatePackets() { return latePackets; }
uint32_t Aes67Receiver::sampleRate() { return (uint32_t)streamSampleRate; }
uint32_t Aes67Receiver::datagramsPerSecond() { return running() ? datagramRate : 0; }
bool     Aes67Receiver::formatDetected() { return formatKnown; }
const char* Aes67Receiver::socketStatus() { return running() ? socketSetupNote : "not listening"; }
uint16_t Aes67Receiver::payloadBytes() { return lastPayloadBytes; }
