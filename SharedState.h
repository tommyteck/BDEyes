// =====================================================================
//  BD Eyes - SharedState.h
//  Data shared between modes, the web API and the Left/Right sync link.
// =====================================================================
#pragma once
#include <stdint.h>

enum DisplayMode : uint8_t {
  MODE_IMAGES   = 0,
  MODE_EYES     = 1,
  MODE_SPECTRUM = 2,
  MODE_GAME     = 3,
  MODE_FLAG     = 4,   // the US flag (FlagMode)
  MODE_COUNT    = 5
};

enum PanelSide : uint8_t {
  SIDE_LEFT  = 0,   // leader: its web page controls both panels
  SIDE_RIGHT = 1    // follower
};

// One eye pose. Both eyes share it; vergence turns them toward each other for
// someone close (Left eye looks gazeX + vergence, Right eye gazeX - vergence).
struct __attribute__((packed)) EyeState {
  int8_t   gazeX;       // -100 (left) .. 100 (right)
  int8_t   gazeY;       // -100 (up)   .. 100 (down)
  uint8_t  lidOpen;     // 0 closed .. 255 open
  uint8_t  pupilSize;   // 0 small .. 255 large
  uint16_t irisColor;   // RGB565
  uint8_t  style;       // EyeStyle (EyeStyles.h)
  uint8_t  winkSide;    // 0 none, 1 Left panel, 2 Right panel
  uint8_t  winkLid;     // the winking eye's lid: 0 closed .. 255 open
  uint8_t  surprise;    // 0 .. 255, Cartoon's startled stare
  int8_t   vergence;    // -100 .. 100, + = eyes turn in (following someone close)
};

// Real-time game status from the Q-SYS plugin. It changes the look of the
// Scoreboard (values 0-3 match the older "phase" field).
enum GameStatus : uint8_t {
  GAME_NONE      = 0,
  GAME_PRE       = 1,   // Pregame
  GAME_LIVE      = 2,   // Game Live
  GAME_FINAL     = 3,   // Final
  GAME_RED_ZONE  = 4,   // Red Zone (team with possession)
  GAME_TOUCHDOWN = 5,   // Touchdown (plays the touchdown animation)
  GAME_SCORE     = 6    // Score: field goal, safety, extra point (plays the score animation)
};

enum GameStyle : uint8_t {
  GAME_STYLE_FULL  = 0,   // HOME/AWAY, logo, team, name, record, possession
  GAME_STYLE_LOGOS = 1    // logos only
};

// Game data pushed in by Q-SYS (NFL Game Day Controller) to the Left board.
// Home team shows on the Left panel, away team on the Right.
struct __attribute__((packed)) GameState {
  char     awayTeam[6];     // team code, also the logo name, e.g. "LAR"
  char     homeTeam[6];     // e.g. "KC"
  uint8_t  awayScore;
  uint8_t  homeScore;
  char     period[6];       // "Q1".."Q4", "OT", "HALF"
  char     clock[8];        // "12:34" or kickoff time "7:20PM"
  uint8_t  possession;      // 0 none, 1 away, 2 home
  uint8_t  phase;           // GameStatus
  uint8_t  style;           // GameStyle
  uint16_t eventCounter;    // bumps on every new event
  char     eventName[12];   // "touchdown", "score", "fieldgoal", ...
  char     eventTeam[6];    // team that scored
  char     awayName[24];    // "Los Angeles Rams"
  char     homeName[24];    // "Kansas City Chiefs"
  char     awayRecord[8];   // "7-5"
  char     homeRecord[8];   // "9-3"
  char     statusText[32];  // bottom line on both panels (game status text)
  uint16_t awayColor;       // team colour (RGB565) for the AWAY line, 0 = none
  uint16_t homeColor;       // from the ESPN team list, or sent by Q-SYS
};
