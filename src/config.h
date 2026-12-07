// config.h - read-only INI configuration (plain C stdio parser, no writes, no renames).
#pragma once
#include <cstdint>

namespace vi {

enum ModuleId {
    M_HUD, M_MONEY, M_WHEEL, M_MINIMAP, M_WANTED, M_AMMO, M_NOTIFY, M_INTERACT,
    M_VEHICLE, M_NAVI, M_FUEL, M_RADIO, M_COUNT
};

struct Config {
    // [General]
    bool  enabled = true;
    char  language[8] = "en";
    float uiScale = 1.0f;
    bool  metric = true;
    bool  speedometer = false;
    int   wantedSlots = 5;
    // [Modules]
    bool  module[M_COUNT];
    // [Money]
    int   walletCap = 20000;
    int   bankRingMax = 100000;
    int   walletStart = 1000;
    int   bankDepositFrom = 2500;
    bool  persistMoney = true;
    // [Minimap]
    bool  radarFilter = true;
    bool  radarFilterOver = true;
    int   radarFilterR = 214, radarFilterG = 196, radarFilterB = 224, radarFilterA = 64;
    float radarWarmup = 0.0f;
    float radarOffsetX = 0.0f, radarOffsetY = 0.0f;
    float radarWidth = 0.0f, radarHeight = 0.0f;
    // [Rendering]
    bool  animations = true;
    bool  respectSafeZone = true;
    int   rectBudget = 450;
    float textPxPerScale = 64.0f;
    // [Navigation]
    float naviDistance = 150.0f;
    // [Input]
    float wheelTimeScale = 0.2f;
    bool  moneyAlwaysVisible = false;
    char  gamepadIcons[16] = "Auto";   // Xbox | PlayStation | Auto
    int   menuKey = 0x75;              // VK_F6
    int   phoneKey = 0x26;             // VK_UP
    // [Developer]
    bool  debug = false;
    bool  showBoxes = false;
    bool  showCoords = false;

    Config();
};

// Loads <asi dir>/ViceInterface.ini. Missing file -> defaults. Never writes.
// Returns true when a file was found and parsed.
bool configLoad(Config& out, const char* iniPath);
// Directory of the loaded module, with trailing backslash. Filled by main.cpp.
const char* configDir();
void configSetDir(const char* dir);
int  configParseKey(const char* name, int fallback);   // "F6" / "Home" / "Up" / "A" -> VK code

} // namespace vi
