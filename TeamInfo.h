// =====================================================================
//  BD Eyes - TeamInfo.h
//  NFL team list from ESPN: team code, full name and team colours.
//  The board downloads it (a web page can't: ESPN's API sends no CORS
//  header) and keeps a small copy in /teams.json on LittleFS.
//    https://site.api.espn.com/apis/site/v2/sports/football/nfl/teams
//  The web page then fetches each logo from ESPN's image server, which
//  does allow it, and saves them as team logos on both panels.
// =====================================================================
#pragma once
#include <Arduino.h>

struct TeamEntry {
  char     code[6];             // "KC"
  char     name[24];            // "Kansas City Chiefs"
  char     colorHex[7];         // "e31837"
  char     alternateHex[7];     // "ffb612"
};

namespace TeamInfo {
  void begin();                              // loads /teams.json
  bool refreshFromEspn(String& message);     // download, save, reload
  const TeamEntry* find(const String& teamCode);
  uint16_t teamCount();
  String listJson();                         // {"count":32,"teams":[...]}

  // A colour that shows up on black LEDs: the team's main colour, or the
  // alternate when the main one is too dark, brightened if both are dark.
  uint16_t displayColor565(const TeamEntry& team);
  uint16_t hexToColor565(const String& hexText, bool& valid);
}
