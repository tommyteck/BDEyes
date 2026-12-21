// =====================================================================
//  BD Eyes - GameMode.h
//  Scoreboard: home team on the Left panel, away team on the Right.
//    Top line:     HOME / AWAY in the team colour, possession arrow at the inner end
//    Middle:       [logo | score, team code + record, team name]   (mirrored on Right)
//                  Pregame shows the team code big in place of the score
//    Bottom line:  game status text (same on both panels)
//    Logos style:  logo centred, top and bottom lines kept
//  Status (from the Q-SYS plugin) changes the look: Pregame and Final hide
//  the possession arrow, Red Zone pulses a red frame on the team with the
//  ball, Touchdown / Score play /img/<event>_<TEAM>.tti or /img/<event>.tti
//  full-screen (e.g. touchdown_KC.tti, score.tti), otherwise the scoring
//  team's logo flashes.
//  Logos are square .tti files in /logo named by team, e.g. /logo/KC.tti
//  (size = Panel::logoSize(): 32 on 96x48 / 64x64, 24 on 80x40, 16 on 64x32)
// =====================================================================
#pragma once
#include <Arduino.h>
#include "SharedState.h"
#include "Settings.h"
#include "TtiClip.h"

class GameMode {
public:
  void enter();
  void update(const GameState& gameState, const FrameSettings& settings, uint8_t side);
  static bool logoExists(const String& teamCode);
  // A team logo was uploaded or deleted: the Scoreboard looks for its logos again
  static void logosChanged();

private:
  void drawScoreboard(const GameState& gameState, uint8_t gameStyle, uint8_t side, uint32_t nowMs);
  void startEvent(const GameState& gameState, uint32_t nowMs);
  void loadTeamLogo(const String& teamCode);

  TtiClip  logoClip;
  String   loadedTeam;
  bool     logoMissing = false;
  TtiClip  eventClip;
  uint16_t lastEventCounter = 0;
  bool     eventCounterKnown = false;
  bool     eventActive = false;
  bool     eventIsFlash = false;
  String   eventTeam;
  uint32_t eventEndsMs = 0;
  uint32_t lastDrawMs = 0;
  uint32_t lastStateHash = 0;
};
