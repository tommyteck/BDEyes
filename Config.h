// =====================================================================
//  BD Eyes - Config.h
//  All hardware and behaviour settings live here.
//  By TomTek Designs
// =====================================================================
#pragma once

#define FIRMWARE_VERSION  "2.3.1"

// ---------------------------------------------------------------------
//  Panel: model, scan rate, driver chip and clock phase are picked on the
//  web page (Panel card). See PanelModels.h for the model list.
// ---------------------------------------------------------------------
#define DEFAULT_PANEL_MODEL  0      // RGB-Matrix-P2.5-96x48-F

// HUB75 output clock. Drop to HZ_8M if you see flicker or noise.
#define PANEL_CLOCK_SPEED  HUB75_I2S_CFG::HZ_10M

// Four-scan panels only (e.g. a 64x64 panel at 1/16): pixels per
// shift-register group. 16 suits most; try 8 or 32 if the image is
// broken into stripes.
#define FOUR_SCAN_PIXEL_BASE  16

// ---------------------------------------------------------------------
//  Controller board: pick the one the panel is wired to
// ---------------------------------------------------------------------
#define BOARD_ESP32_S3_ETH         1   // Waveshare ESP32-S3-ETH (16 MB flash, 8 MB PSRAM, W5500)
#define BOARD_ESP32_S3_RGB_MATRIX  2   // Waveshare ESP32-S3-RGB-Matrix driver board (WiFi only)
//   Arduino IDE > Tools for the RGB-Matrix board:
//     Board: ESP32S3 Dev Module   Flash Size: 16MB (128Mb)   Flash Mode: DIO 80MHz
//     PSRAM: OPI PSRAM            Partition Scheme: 16M Flash (3MB APP/9.9MB FATFS)
//   Its 32 MB flash reads as 16 MB in the Arduino ESP32 core; a 32MB build boot-loops
//   with "Detected size(16384k) smaller than the size in the binary image header(32768k)".
//   BD Eyes only needs the first 16 MB (see partitions.csv).

#define CONTROLLER_BOARD  BOARD_ESP32_S3_RGB_MATRIX

#if CONTROLLER_BOARD == BOARD_ESP32_S3_ETH
  // Jumper-wired to the 40-pin header. Avoids the W5500 Ethernet
  // (GPIO 9-14), TF card (GPIO 4-7), strapping pins (0, 3, 45, 46) and
  // the UART (43, 44). Leave the camera unplugged (it shares 15-18 etc).
  #define BOARD_NAME "ESP32-S3-ETH"
  #define BOARD_IDE_NAME "ESP32S3 Dev Module"
  #define PIN_R1    15
  #define PIN_G1    16
  #define PIN_B1    17
  #define PIN_R2    18
  #define PIN_G2    21
  #define PIN_B2    38
  #define PIN_A     39
  #define PIN_B     40
  #define PIN_C     41
  #define PIN_D     42
  #define PIN_E     47    // used by 1/24, 1/32 (and 1/20) scan panels
  #define PIN_LAT   48
  #define PIN_OE    2
  #define PIN_CLK   1
  // Onboard W5500 Ethernet (SPI)
  #define CONTROLLER_HAS_ETHERNET  1
  #define DEFAULT_PANEL_DRIVER  0   // Shift register (standard)
  // HLK-LD2450 radar (Follow people): its TX to this pin. Its RX isn't needed.
  #define RADAR_RX_PIN  46
  #define RADAR_TX_PIN  -1
  #define ETH_SPI_SCK   13
  #define ETH_SPI_MISO  12
  #define ETH_SPI_MOSI  11
  #define ETH_SPI_CS    14
  #define ETH_INT_PIN   10
  #define ETH_RST_PIN   9
#elif CONTROLLER_BOARD == BOARD_ESP32_S3_RGB_MATRIX
  // Built-in HUB75 connector (from Waveshare's ESP32 LED-Matrix tutorial)
  #define BOARD_NAME "ESP32-S3-RGB-Matrix"
  #define BOARD_IDE_NAME "ESP32S3 Dev Module"
  #define PIN_R1    4
  #define PIN_G1    5
  #define PIN_B1    6
  #define PIN_R2    7
  #define PIN_G2    15
  #define PIN_B2    16
  #define PIN_A     18
  #define PIN_B     8
  #define PIN_C     3
  #define PIN_D     42
  #define PIN_E     9
  #define PIN_LAT   40
  #define PIN_OE    2
  #define PIN_CLK   41
  #define CONTROLLER_HAS_ETHERNET  0
  // Waveshare's examples for this board all set the FM6126A driver: its RGB-Matrix panels
  // stay dark without the FM6126A start-up sequence (harmless on plain shift-register panels)
  #define DEFAULT_PANEL_DRIVER  1   // FM6126A
  // HLK-LD2450 radar (Follow people): the radar's TX to IO46 and GND to GND on the
  // 4-pin GPIO header (U8: IO45, IO46, 3V3, GND). The header has no 5 V: power the
  // radar from the 5 V supply that feeds the board and panels (ground shared).
  // The radar's RX isn't needed (leave IO45 free: it's a strapping pin).
  // The LD2450's serial lines are 3.3 V, so TX goes straight to IO46.
  #define RADAR_RX_PIN  46
  #define RADAR_TX_PIN  -1
#else
  #error "Set CONTROLLER_BOARD in Config.h"
#endif

// Built into every firmware: a web upload is refused unless the .bin
// carries the marker for this board (same check as DMXinator)
#define BOARD_FIRMWARE_MARKER  "BDEYES-FIRMWARE-BOARD:" BOARD_NAME ";"

// BOOT button: short press = next mode, hold 3 s = network back to DHCP
#define PIN_NEXT_BUTTON   0

// ---------------------------------------------------------------------
//  Defaults (changeable from the web page, saved in flash)
// ---------------------------------------------------------------------
#define DEFAULT_BRIGHTNESS        80     // 0-255
#define DEFAULT_SLIDE_SECONDS     10
#define DEFAULT_SLIDESHOW_ON      true
#define DEFAULT_EYE_COLOR         0x2C7F // RGB565 teal-blue
#define DEFAULT_AES67_GROUP       "239.69.0.1"
#define DEFAULT_AES67_PORT        5004
#define DEFAULT_AES67_CHANNELS    0      // 0 = detect from the stream
#define DEFAULT_SPECTRUM_GAIN     50     // 0-100
#define DEFAULT_EVENT_SECONDS     8      // touchdown etc. animation time

// ---------------------------------------------------------------------
//  Network
// ---------------------------------------------------------------------
#define HOSTNAME_LEFT          "bdeyes-left"         // http://bdeyes-left.local
#define HOSTNAME_RIGHT         "bdeyes-right"
// Setup access point name: this prefix + the last 6 characters of the board's
// WiFi MAC address (e.g. BDEyes-Setup-A1B2C3), so each board's is different
#define SETUP_AP_PREFIX        "BDEyes-Setup-"
#define SETUP_AP_PASSWORD      "tomtek123"           // 8+ characters
#define WIFI_CONNECT_TIMEOUT_MS  15000
#define ETH_LINK_WAIT_MS         3000     // at start-up: time to wait for a cable link
#define ETH_DHCP_WAIT_MS         8000     // then time to wait for an address
#define ETH_SPI_MHZ              20

// Left <-> Right sync (UDP broadcast on the local network)
#define SYNC_UDP_PORT          5605
#define RTA_UDP_PORT           5606   // band levels from the Q-SYS plugin ("BDRTA L ... R ...")
#define SYNC_SEND_INTERVAL_MS  33       // ~30 updates per second
#define SYNC_LEADER_TIMEOUT_MS 3000     // Right runs on its own after this

// ---------------------------------------------------------------------
//  Storage
// ---------------------------------------------------------------------
#define IMAGE_FOLDER          "/img"
#define LOGO_FOLDER           "/logo"
#define MAX_FRAMES_PER_IMAGE  150       // must match the web page limit
