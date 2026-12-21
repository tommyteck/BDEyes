// =====================================================================
//  BD Eyes - SpectrumMode.cpp
// =====================================================================
#include "SpectrumMode.h"
#include "Panel.h"
#include "SharedState.h"
#include <algorithm>

static const uint32_t FRAME_INTERVAL_MS = 20;    // 50 fps
static const float    BAR_FALL_PER_FRAME = 0.035f;
static const uint32_t PEAK_HOLD_MS = 450;
static const float    PEAK_FALL_PER_FRAME = 0.012f;
static const int      BAR_PITCH = 4;      // 3 px bar + 1 px gap
static const int      BAR_WIDTH = BAR_PITCH - 1;

void SpectrumMode::enter(const FrameSettings& settings) {
  // Left = channel 1, Right = channel 2 (when the stream has two or more)
  // Right shows channel 2 when the stream has one (receiver falls back to 1)
  uint8_t channelIndex = settings.side == SIDE_RIGHT ? 1 : 0;
  Aes67Receiver::start(settings.aesGroup, settings.aesPort, channelIndex, settings.aesChannels);
  noSignalShown = false;
  active = true;
}

void SpectrumMode::leave() {
  if (!active) return;
  Aes67Receiver::stop();
  active = false;
}

void SpectrumMode::update(const FrameSettings& settings, const String& idleText) {
  uint32_t nowMs = millis();
  if (nowMs - lastFrameMs < FRAME_INTERVAL_MS) return;
  lastFrameMs = nowMs;

  // No stream: readBands() gives zeros, so the bars fall away
  float bandLevels[Aes67Receiver::BAND_COUNT];
  float gainDb = (settings.spectrumGain - 50) * 0.6f;    // +/- 30 dB
  Aes67Receiver::readBands(bandLevels, gainDb);

  // As many 4 px bars as fit (24 on 96 px, 20 on 80 px, 16 on 64 px);
  // each bar takes the loudest of the bands it covers.
  const int panelWidth  = Panel::width();
  const int panelHeight = Panel::height();
  const int barCount = std::min<int>(Aes67Receiver::BAND_COUNT, panelWidth / BAR_PITCH);
  const int firstBarLeft = (panelWidth - barCount * BAR_PITCH) / 2;

  uint16_t* framePixels = Panel::frameBuffer();
  Panel::fill(0);
  bool drawMirrored = settings.spectrumMirror && settings.side == SIDE_LEFT;

  for (int barIndex = 0; barIndex < barCount; barIndex++) {
    int firstBand = barIndex * Aes67Receiver::BAND_COUNT / barCount;
    int lastBand = (barIndex + 1) * Aes67Receiver::BAND_COUNT / barCount - 1;
    float newLevel = 0;
    for (int bandIndex = firstBand; bandIndex <= lastBand; bandIndex++) newLevel = fmaxf(newLevel, bandLevels[bandIndex]);

    // bars jump up instantly and fall smoothly
    barLevels[barIndex] = fmaxf(newLevel, barLevels[barIndex] - BAR_FALL_PER_FRAME);
    if (barLevels[barIndex] >= peakLevels[barIndex]) {
      peakLevels[barIndex] = barLevels[barIndex];
      peakHeldUntil[barIndex] = nowMs + PEAK_HOLD_MS;
    } else if ((int32_t)(nowMs - peakHeldUntil[barIndex]) >= 0) {
      peakLevels[barIndex] = fmaxf(0.0f, peakLevels[barIndex] - PEAK_FALL_PER_FRAME);
    }

    int slotIndex = drawMirrored ? (barCount - 1 - barIndex) : barIndex;
    int barLeft = firstBarLeft + slotIndex * BAR_PITCH + (drawMirrored ? 1 : 0);
    int barHeight = (int)(barLevels[barIndex] * panelHeight + 0.5f);
    int peakRow = panelHeight - 1 - (int)(peakLevels[barIndex] * (panelHeight - 1) + 0.5f);

    for (int heightIndex = 0; heightIndex < barHeight; heightIndex++) {
      int rowIndex = panelHeight - 1 - heightIndex;
      float heightFraction = (float)heightIndex / panelHeight;
      uint16_t barColor = heightFraction < 0.55f ? Panel::color565(47, 191, 91)
                        : heightFraction < 0.80f ? Panel::color565(255, 154, 60)
                                                 : Panel::color565(229, 72, 77);
      for (int columnOffset = 0; columnOffset < BAR_WIDTH; columnOffset++) {
        framePixels[rowIndex * panelWidth + barLeft + columnOffset] = barColor;
      }
    }
    if (peakLevels[barIndex] > 0.02f) {
      for (int columnOffset = 0; columnOffset < BAR_WIDTH; columnOffset++) {
        framePixels[peakRow * panelWidth + barLeft + columnOffset] = Panel::color565(230, 230, 230);
      }
    }
  }
  Panel::show();
}
