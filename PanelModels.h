// =====================================================================
//  BD Eyes - PanelModels.h
//  Waveshare RGB-Matrix panels that can be picked on the web page.
//  Size and scan from Waveshare's spec tables. Changing the model
//  restarts the board.
// =====================================================================
#pragma once
#include <stdint.h>

struct PanelModel {
  const char* name;
  uint16_t    width;
  uint16_t    height;
  uint8_t     scanDivider;   // 1/N scan (informational: the driver derives rows from height)
};

static const PanelModel PANEL_MODELS[] = {
  { "RGB-Matrix-P2.5-96x48-F", 96, 48, 24 },
  { "RGB-Matrix-P5-64x32",     64, 32, 16 },
  { "RGB-Matrix-P3-64x64-F",   64, 64, 32 },
  { "RGB-Matrix-P2.5-64x64",   64, 64, 32 },
  { "RGB-Matrix-P2.5-64x32",   64, 32, 16 },
  { "RGB-Matrix-P2-64x64",     64, 64, 32 },
  { "RGB-Matrix-P4-64x32",     64, 32, 16 },
  { "RGB-Matrix-P3-64x64",     64, 64, 32 },
  { "RGB-Matrix-P3-64x32",     64, 32, 16 },
  { "RGB-Matrix-P4-80x40",     80, 40, 20 },
};
static const uint8_t PANEL_MODEL_COUNT = sizeof(PANEL_MODELS) / sizeof(PANEL_MODELS[0]);

// Panel driver chip, picked on the web page (0 = standard shift register)
static const char* const PANEL_DRIVER_NAMES[] = {
  "Shift register (standard)", "FM6126A", "FM6124", "ICN2038S", "MBI5124", "DP3246"
};
static const uint8_t PANEL_DRIVER_COUNT = sizeof(PANEL_DRIVER_NAMES) / sizeof(PANEL_DRIVER_NAMES[0]);
