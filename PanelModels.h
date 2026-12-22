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
  uint8_t     rowDecoder;    // default row decoder, index into PANEL_DECODER_NAMES
  float       ratedWatts;    // Waveshare's power rating (full white, full brightness): the power estimate's full scale
};

// Rated watts: Waveshare's "Power" figure where it gives one (96x48 <=20 W, P2-64x64 <=15 W),
// otherwise its recommended supply (5 V x 4 A = 20 W, 5 V x 2.5 A = 12.5 W)
static const PanelModel PANEL_MODELS[] = {
  // The 96x48 panel V2 selects rows with an SM5368 (Waveshare's ESP32 Arduino guide); V1 is standard
  { "RGB-Matrix-P2.5-96x48-F", 96, 48, 24, 1, 20.0f },
  { "RGB-Matrix-P5-64x32",     64, 32, 16, 0, 20.0f },
  { "RGB-Matrix-P3-64x64-F",   64, 64, 32, 0, 20.0f },
  { "RGB-Matrix-P2.5-64x64",   64, 64, 32, 0, 20.0f },
  { "RGB-Matrix-P2.5-64x32",   64, 32, 16, 0, 12.5f },
  { "RGB-Matrix-P2-64x64",     64, 64, 32, 0, 15.0f },
  { "RGB-Matrix-P4-64x32",     64, 32, 16, 0, 20.0f },
  { "RGB-Matrix-P3-64x64",     64, 64, 32, 0, 20.0f },
  { "RGB-Matrix-P3-64x32",     64, 32, 16, 0, 12.5f },
  { "RGB-Matrix-P4-80x40",     80, 40, 20, 0, 20.0f },
};
static const uint8_t PANEL_MODEL_COUNT = sizeof(PANEL_MODELS) / sizeof(PANEL_MODELS[0]);

// Panel driver chip, picked on the web page (0 = standard shift register)
static const char* const PANEL_DRIVER_NAMES[] = {
  "Shift register (standard)", "FM6126A", "FM6124", "ICN2038S", "MBI5124", "DP3246"
};
static const uint8_t PANEL_DRIVER_COUNT = sizeof(PANEL_DRIVER_NAMES) / sizeof(PANEL_DRIVER_NAMES[0]);

// Row (line) decoder on the panel, picked on the web page. SM5368 = shift-register decoder
// (the library's TYPE595), used by Waveshare's 96x48 panel V2; run at 16 MHz as Waveshare does.
static const char* const PANEL_DECODER_NAMES[] = {
  "Standard (74HC138)", "SM5368 (96x48 V2)", "SM5266P"
};
static const uint8_t PANEL_DECODER_COUNT = sizeof(PANEL_DECODER_NAMES) / sizeof(PANEL_DECODER_NAMES[0]);
