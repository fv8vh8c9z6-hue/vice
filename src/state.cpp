#include "state.h"
#include "nat.h"
#include "main.h"      // SHV: worldGetAllPeds

namespace vi {

static float len2(float x, float y) { return sqrtf(x * x + y * y); }

void GameState::update(float dt, float now) {
    (void)now;
    const int player = nat::playerId();
    ped = nat::playerPed();
    if (!ped || !nat::entityExists(ped)) return;

    money = nat::getPlayerCash(ped);
    const int maxHp = nat::entityMaxHealth(ped) - 100;
    healthRaw = nat::entityHealth(ped);
    health01 = clamp01((float)(healthRaw - 100) / (float)(maxHp < 1 ? 1 : maxHp));
    int maxArmor = nat::playerMaxArmour(player); if (maxArmor < 1) maxArmor = 1;
    armor01 = clamp01((float)nat::pedArmour(ped) / (float)maxArmor);

    wanted = nat::playerWantedLevel(player);
    wantedEvading = wanted > 0 && nat::arePlayerStarsGreyedOut(player);
    dead = nat::entityIsDead(ped) || nat::playerIsDead(player);
    arrested = nat::playerBeingArrested(player, true);
    inVehicle = nat::pedInAnyVehicle(ped, false);

    if (!inVehicle && nat::pedIsSprinting(ped)) {
        sinceSprint_ = 0.f;
        energy = energy - dt / 12.f; if (energy < 0.f) energy = 0.f;
    } else {
        sinceSprint_ += dt;
        if (sinceSprint_ > 1.f) { energy = energy + dt / 6.f; if (energy > 1.f) energy = 1.f; }
    }

    vehicle = inVehicle ? nat::pedVehicle(ped) : 0;
    if (vehicle && !nat::entityExists(vehicle)) vehicle = 0;
    if (vehicle) speedMs = nat::entitySpeed(vehicle);
    else { float vx, vy, vz; nat::entityVelocity(ped, vx, vy, vz); speedMs = sqrtf(vx * vx + vy * vy + vz * vz); }

    aiming = nat::playerFreeAiming(player);
    shooting = nat::pedShooting(ped);
    reloading = nat::pedReloading(ped);

    cutscene = nat::cutscenePlaying();
    paused = nat::pauseMenuActive();
    faded = nat::screenFadedOut();
    switching = nat::playerSwitchInProgress();
    gamepad = !nat::inputIsKeyboardMouse();

    uint32_t w = kWeaponUnarmed;
    nat::currentPedWeapon(ped, w);
    weapon = w;
    int clip = 0;
    nat::ammoInClip(ped, w, clip);
    maxClip = nat::maxAmmoInClip(ped, w);
    ammoTotal = nat::ammoInPedWeapon(ped, w);
    ammoInClip = clip;
    hasRanged = (w != kWeaponUnarmed) && ammoInClip >= 0 && maxClip > 0;

    camYaw = nat::gameplayCamYaw();
    clockHour = nat::clockHours();
    clockMinute = nat::clockMinutes();

    float px, py, pz;
    nat::entityCoords(ped, px, py, pz);
    pos.x = px; pos.y = py; pos.z = pz;

    slowTimer_ -= dt;
    if (slowTimer_ <= 0.f) { slowTimer_ = 0.5f; updateSlow(); }
}

void GameState::updateSlow() {
    const Vec3 p = pos;
    uint32_t streetHash = 0, crossing = 0;
    nat::streetNameAtCoord(p.x, p.y, p.z, streetHash, crossing);
    if (streetHash != lastStreet_) {
        lastStreet_ = streetHash;
        copyz(street, nat::streetNameFromHash(streetHash));
    }
    copyz(zone, nat::labelText(nat::nameOfZone(p.x, p.y, p.z)));

    hasWaypoint = nat::waypointActive();
    if (hasWaypoint) {
        float wx, wy;
        nat::waypointCoord(wx, wy);
        waypoint.x = wx; waypoint.y = wy; waypoint.z = 0.f;
        const float straight = len2(wx - p.x, wy - p.y);
        waypointDistance = straight;
        float step = len2(p.x - lastP_.x, p.y - lastP_.y);
        lastP_ = p;
        if (step > 50.f) step = 0.f;
        gpsTravelled_ += step;
        const int gps = nat::firstBlipInfoId(8);
        if (gps && nat::gpsRouteFound()) {
            const float route = nat::gpsBlipRouteLength(gps);
            if (route > 1.f) {
                if (absf(route - gpsLen_) > 0.5f) { gpsLen_ = route; gpsTravelled_ = 0.f; }
                const float rem = gpsLen_ - gpsTravelled_;
                waypointDistance = straight > rem ? straight : rem;
            }
        } else {
            const int ms = nat::gameTimeMs();
            if (ms - lastCalcMs_ > 200) {
                lastCalcMs_ = ms;
                const float d = nat::travelDistance(p.x, p.y, p.z, wx, wy, 0.f);
                if (d > 1.f && d < 400000.f) { gpsLen_ = d; gpsTravelled_ = 0.f; }
            }
            if (gpsLen_ > 1.f) {
                const float rem = gpsLen_ - gpsTravelled_;
                waypointDistance = straight > rem ? straight : rem;
            }
        }
    } else {
        waypointDistance = -1.f; gpsLen_ = 0.f; gpsTravelled_ = 0.f; lastP_ = p;
    }

    copsNearby = false;
    if (wanted > 0) {
        static int peds[128];                        // static: no stack/heap churn
        const int n = worldGetAllPeds(peds, 128);
        for (int i = 0; i < n; ++i) {
            const int e = peds[i];
            if (e == ped || !nat::entityExists(e)) continue;
            const int t = nat::pedType(e);
            if ((t == 6 || t == 27 || t == 29) && !nat::entityIsDead(e)) {
                float x, y, z; nat::entityCoords(e, x, y, z);
                if (len2(x - p.x, y - p.y) < 70.f) { copsNearby = true; break; }
            }
        }
    }
}

} // namespace vi
