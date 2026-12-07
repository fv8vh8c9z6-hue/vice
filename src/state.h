// state.h - per-frame snapshot of the game (port of GameBridge.GameState).
#pragma once
#include "util.h"

namespace vi {

constexpr uint32_t kWeaponUnarmed = 0xA2719263u;   // -1569615261

struct Vec3 { float x = 0, y = 0, z = 0; };

struct GameState {
    int   ped = 0;
    int   money = 0;
    float health01 = 1.f, armor01 = 0.f, energy = 1.f;
    int   healthRaw = 0;
    int   wanted = 0;
    bool  wantedEvading = false;
    bool  inVehicle = false, aiming = false, shooting = false, reloading = false;
    bool  dead = false, arrested = false, cutscene = false, paused = false, faded = false, switching = false;
    int   vehicle = 0;
    float speedMs = 0.f;
    uint32_t weapon = kWeaponUnarmed;
    bool  hasRanged = false;
    int   ammoInClip = 0, maxClip = 0, ammoTotal = 0;
    bool  gamepad = false;
    char  street[40] = "";
    char  zone[40] = "";
    float waypointDistance = -1.f;
    int   clockHour = 12, clockMinute = 0;
    float camYaw = 0.f;
    bool  copsNearby = false;
    Vec3  pos, waypoint;
    bool  hasWaypoint = false;

    bool isNight() const { return clockHour >= 20 || clockHour < 6; }
    bool hudAllowed() const { return !cutscene && !paused && !switching && !dead && !arrested; }

    void update(float dt, float now);

private:
    float slowTimer_ = 0.f, sinceSprint_ = 0.f;
    uint32_t lastStreet_ = 0;
    float gpsLen_ = 0.f, gpsTravelled_ = 0.f;
    Vec3  lastP_;
    int   lastCalcMs_ = 0;
    void  updateSlow();
};

} // namespace vi
