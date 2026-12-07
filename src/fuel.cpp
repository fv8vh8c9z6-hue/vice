// fuel.cpp - own fuel model + gas station / repair prompt (port of FuelSystem + FuelStationModule).
// SHVDN read Vehicle.FuelLevel straight from game memory (PC-only offsets). Here every vehicle gets an
// entry in a fixed table (handle -> litres), so no memory offsets and no heap are needed.
#include "modules.h"
#include "nat.h"

namespace vi {
namespace {

constexpr float kCapacity = 65.f, kPricePerLitre = 1.8f;

const float kStations[27][3] = {
    {49.42f, 2778.79f, 58.04f},
    {263.89f, 2606.46f, 44.98f},
    {1039.96f, 2671.13f, 39.55f},
    {1207.26f, 2660.18f, 37.90f},
    {2539.69f, 2594.19f, 37.94f},
    {2679.86f, 3263.95f, 55.24f},
    {2005.06f, 3773.89f, 32.40f},
    {1687.16f, 4929.39f, 42.08f},
    {1701.31f, 6416.03f, 32.76f},
    {179.86f, 6602.84f, 31.87f},
    {-94.46f, 6419.59f, 31.49f},
    {-2554.99f, 2334.40f, 33.08f},
    {-1800.38f, 803.66f, 138.65f},
    {-1437.62f, -276.75f, 46.21f},
    {-2096.24f, -320.29f, 13.17f},
    {-724.62f, -935.16f, 19.21f},
    {-526.02f, -1211.00f, 18.18f},
    {-70.21f, -1761.79f, 29.53f},
    {265.65f, -1261.31f, 29.29f},
    {819.65f, -1028.85f, 26.40f},
    {1208.95f, -1402.57f, 35.22f},
    {1181.38f, -330.85f, 69.32f},
    {620.84f, 269.10f, 103.09f},
    {2581.32f, 362.04f, 108.47f},
    {176.63f, -1562.03f, 29.26f},
    {-319.29f, -1471.72f, 30.55f},
    {1784.32f, 3330.55f, 41.25f},
};

const char* const kPumpModels[7] = { "prop_gas_pump_1a", "prop_gas_pump_1b", "prop_gas_pump_1c", "prop_gas_pump_1d",
                                     "prop_gas_pump_old2", "prop_gas_pump_old3", "prop_vintage_pump" };

// ---------------------------------------------------------------- fuel table
struct FuelSlot { int handle = 0; float litres = 0.f; };
FuelSlot g_slots[96];
int      g_slotNext = 0;

FuelSlot& slotFor(int veh) {
    for (FuelSlot& s : g_slots) if (s.handle == veh) return s;
    FuelSlot* use = nullptr;
    for (FuelSlot& s : g_slots) if (s.handle && !nat::entityExists(s.handle)) { use = &s; break; }   // free dead handles first
    if (!use) for (FuelSlot& s : g_slots) if (!s.handle) { use = &s; break; }
    if (!use) { use = &g_slots[g_slotNext]; g_slotNext = (g_slotNext + 1) % 96; }
    use->handle = veh;
    use->litres = kCapacity * (0.45f + 0.55f * (float)(rand() % 1000) / 999.f);   // random first-seen level
    return *use;
}

bool usesFuel(int veh) {
    if (!veh || !nat::entityExists(veh)) return false;
    const int cls = nat::vehicleClass(veh);
    return !((cls >= 13 && cls <= 16) || cls == 21);     // cycles, boats, helis, planes, trains
}

int damagePartsPrice(int veh, bool& flag) {
    int sum = 0;
    for (int i = 0; i < 8; ++i) if (nat::vehicleTyreBurst(veh, i)) sum += 25;
    for (int i = 0; i < 8; ++i) if (!nat::vehicleWindowIntact(veh, i)) sum += 15;
    for (int i = 0; i < 6; ++i) if (nat::vehicleDoorDamaged(veh, i)) sum += 30;
    flag = nat::vehicleFlagA(veh) || nat::vehicleFlagB(veh) || nat::vehicleFlagC(veh);
    return sum;
}
float damageFraction(int veh) {
    const float e = clamp01(nat::vehicleEngineHealth(veh) / 1000.f);
    const float b = clamp01(nat::vehicleBodyHealth(veh) / 1000.f);
    return 1.f - (e + b) / 2.f;
}
int repairPrice(int veh) {
    const float d = damageFraction(veh);
    bool flag = false;
    const int parts = damagePartsPrice(veh, flag);
    if (d < 0.005f && !parts && !flag) return 0;
    const int t = ((int)floorf((d * 1500.f) / 8.f + 0.5f)) * 8 + parts;
    return t < 10 ? 10 : t;
}
int refuelPrice(int veh) {
    const float l = kCapacity - slotFor(veh).litres;
    return l >= 0.3f ? (int)fmaxf(1.f, ceilf(l * kPricePerLitre)) : 0;
}
void repairVehicle(int veh) {
    nat::vehicleFixed(veh);
    nat::vehicleDeformationFixed(veh);
    nat::setVehicleEngineHealth(veh, 1000.f);
    nat::setVehicleBodyHealth(veh, 1000.f);
}

// ---------------------------------------------------------------- system state
class FuelSystem {
public:
    bool empty = false, refuelling = false, atPump = false;
    float pumpX = 0, pumpY = 0, pumpZ = 0;

    void update(const GameState& s, float now) {
        ensureBlips();
        const float dt = lastTick_ != 0.f ? fminf(0.1f, now - lastTick_) : 0.f;
        lastTick_ = now;
        const int veh = s.inVehicle ? s.vehicle : 0;
        if (!usesFuel(veh) || nat::vehicleSeatPed(veh, -1) != s.ped) { empty = false; atPump = false; handle_ = 0; return; }
        FuelSlot& f = slotFor(veh);
        handle_ = veh;
        if (!refuelling && nat::vehicleEngineRunning(veh) && dt > 0.f) {
            const float rate = 0.01f + 0.0016f * fmaxf(0.f, nat::entitySpeed(veh));
            f.litres = fmaxf(0.f, f.litres - rate * dt);
        }
        empty = !(f.litres > 0.02f);
        if (empty) {
            f.litres = 0.f;
            nat::setVehicleEngineOn(veh, false, true, true);
            nat::vehicleUndriveable(veh, false);
        }
        if (now >= nextPumpScan_) {
            nextPumpScan_ = now + 0.25f;
            float x = 0, y = 0, z = 0;
            atPump = nat::entitySpeed(veh) < 2.5f && findPump(s.pos, x, y, z);
            if (atPump) { pumpX = x; pumpY = y; pumpZ = z; }
        }
    }
    void beginFill(int veh) { refuelling = true; owed_ = 0.f; nat::setVehicleEngineOn(veh, false, true, true); }
    // returns true while still filling
    bool fill(int veh, float dt, int ped) {
        FuelSlot& f = slotFor(veh);
        const float l = fminf(18.f * dt, kCapacity - f.litres);
        if (l <= 0.0001f) return false;
        owed_ += l * kPricePerLitre;
        while (owed_ >= 1.f) {
            const int m = nat::getPlayerCash(ped);
            if (m < 1) { owed_ = 0.f; return false; }
            nat::setPlayerCash(ped, m - 1);
            owed_ -= 1.f;
        }
        f.litres = fminf(kCapacity, f.litres + l);
        return f.litres < 64.95f;
    }
    void endFill(int veh) {
        if (!refuelling) return;
        refuelling = false;
        if (veh && nat::entityExists(veh)) nat::setVehicleEngineOn(veh, true, true, false);
    }
    void removeBlips() {
        for (int i = 0; i < nBlips_; ++i) nat::blipRemove(blips_[i]);
        nBlips_ = 0; refuelling = false;
    }
private:
    int blips_[27]; int nBlips_ = 0;
    float lastTick_ = 0.f, nextPumpScan_ = 0.f, owed_ = 0.f; int handle_ = 0;
    uint32_t pumpHash_[7]; bool hashed_ = false;

    void ensureBlips() {
        if (nBlips_ > 0) return;
        for (int i = 0; i < 27; ++i) {
            const int b = nat::blipAddCoord(kStations[i][0], kStations[i][1], kStations[i][2]);
            if (!b) continue;
            nat::blipSetSprite(b, 361); nat::blipSetColour(b, 0); nat::blipSetShortRange(b, true); nat::blipSetScale(b, 0.9f);
            nat::blipSetName(b, "Gas station");
            blips_[nBlips_++] = b;
        }
    }
    bool findPump(const Vec3& p, float& ox, float& oy, float& oz) {
        if (!hashed_) { for (int i = 0; i < 7; ++i) pumpHash_[i] = joaat(kPumpModels[i]); hashed_ = true; }
        for (int i = 0; i < 7; ++i) {
            const int o = nat::closestObjectOfType(p.x, p.y, p.z, 5.5f, pumpHash_[i]);
            if (o && nat::entityExists(o)) { nat::entityCoords(o, ox, oy, oz); return true; }
        }
        ox = oy = oz = 0.f; return false;
    }
};

FuelSystem g_fuel;
bool g_atStation = false;

const int kBlock[29] = { 174,175,189,190,30,34,35,59,63,64,13,333,81,82,85,98,14,15,16,17,99,100,262,261,166,167,168,169,176 };

// ---------------------------------------------------------------- UI module
class FuelModule final : public IModule {
public:
    const char* name() const override { return "Fuel"; }

    void update(Ctx& c) override {
        const GameState& s = *c.s;
        if (!s.ped || !nat::entityExists(s.ped)) { visible_ = false; g_atStation = false; return; }
        if (repairPhase_) {
            g_atStation = false; runRepairScene(c); alpha_ = 0.f; open_ = false; visible_ = false; return;
        }
        g_fuel.update(s, c.time);
        const float dt = fminf(0.05f, c.dt);
        const int veh = s.inVehicle ? s.vehicle : 0;
        const bool active = s.hudAllowed() && !s.faded && !c.wheelOpen && usesFuel(veh) &&
                            nat::vehicleSeatPed(veh, -1) == s.ped && g_fuel.atPump;
        g_atStation = active;
        if (!active) {
            if (g_fuel.refuelling) g_fuel.endFill(veh);
            alpha_ = 0.f; open_ = false; selected_ = 0; pos_ = 0.f; velocity_ = 0.f; visible_ = false;
            return;
        }
        alpha_ = fminf(1.f, alpha_ + (c.cfg->animations ? dt / 0.18f : 1.f));
        const int priceFuel = refuelPrice(veh), priceFix = repairPrice(veh);
        refuelPrice_ = (float)priceFuel; repairPrice_ = (float)priceFix;
        refuelling_ = g_fuel.refuelling;
        level_ = clamp01(slotFor(veh).litres / kCapacity);
        nat::disableControl(0, 86); nat::disableControl(0, 51);
        for (int k : kBlock) nat::disableControl(0, k);
        if (open_) {
            static const int extra[14] = { 172,173,177,14,15,27,19,166,167,168,169,176,174,175 };
            for (int k : extra) nat::disableControl(0, k);
        }
        const bool pad = s.gamepad;
        const bool accept = nat::controlJustPressedDisabled(0, 51) || (pad && nat::controlJustPressedDisabled(2, 201));
        const bool cancel = nat::controlJustPressedDisabled(0, 177) || (pad && nat::controlJustPressedDisabled(2, 202));
        if (!open_) {
            if (accept) {
                open_ = true; selected_ = 0; pos_ = 0.f; velocity_ = 0.f; pop_ = 1.f; press_ = 1.f;
                nat::playSoundFrontend("SELECT", "HUD_FRONTEND_DEFAULT_SOUNDSET");
            }
        } else if (g_fuel.refuelling) {
            const float before = slotFor(veh).litres; (void)before;
            fillGlow_ = fminf(1.f, fillGlow_ + dt * 6.f);
            const float l0 = slotFor(veh).litres;
            const bool going = g_fuel.fill(veh, dt, s.ped);
            filled_ += fmaxf(0.f, slotFor(veh).litres - l0);
            if (!going) {
                g_fuel.endFill(veh);
                if (slotFor(veh).litres >= 64.9f) say("Tank full", c.time);
                else if (nat::getPlayerCash(s.ped) < 1) say("Not enough money", c.time);
            }
        } else {
            const bool down = nat::controlJustPressedDisabled(0, 173) || (pad && nat::controlJustPressedDisabled(2, 187));
            const bool up   = nat::controlJustPressedDisabled(0, 172) || (pad && nat::controlJustPressedDisabled(2, 188));
            if ((down || up) && !(down && up)) {
                const int sel = down ? 1 : 0;
                if (sel != selected_) { selected_ = sel; pop_ = 1.f; nat::playSoundFrontend("NAV_UP_DOWN", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
            }
            if (cancel) { open_ = false; nat::playSoundFrontend("BACK", "HUD_FRONTEND_DEFAULT_SOUNDSET"); }
            else if (accept) {
                press_ = 1.f;
                if (selected_ == 0) {
                    if (priceFuel <= 0) say("Tank is full", c.time);
                    else if (nat::getPlayerCash(s.ped) < 1) say("Not enough money", c.time);
                    else { filled_ = 0.f; fillGlow_ = 0.f; g_fuel.beginFill(veh); }
                } else {
                    if (priceFix <= 0) say("No damage", c.time);
                    else if (nat::getPlayerCash(s.ped) < priceFix) say("Not enough money", c.time);
                    else {
                        nat::setPlayerCash(s.ped, nat::getPlayerCash(s.ped) - priceFix);
                        nat::playSoundFrontendSet("PURCHASE", "HUD_LIQUOR_STORE_SOUNDSET");
                        beginRepairScene(s.ped, veh, c.time);
                        open_ = false;
                    }
                }
            }
        }
        if (c.cfg->animations) {
            velocity_ += (((float)selected_ - pos_) * 520.f - velocity_ * 28.f) * dt;
            pos_ += velocity_ * dt;
            pos_ = fmaxf(-0.12f, fminf(1.12f, pos_));
        } else pos_ = (float)selected_;
        pop_ = fmaxf(0.f, pop_ - dt * 4.5f);
        press_ = fmaxf(0.f, press_ - dt * 6.f);
        if (!g_fuel.refuelling) fillGlow_ = fmaxf(0.f, fillGlow_ - dt * 4.f);

        float ax = (g_fuel.pumpX + s.pos.x) / 2.f, ay = (g_fuel.pumpY + s.pos.y) / 2.f, az = (g_fuel.pumpZ + s.pos.z) / 2.f + 1.f;
        float sx, sy;
        if (nat::worldToScreen(ax, ay, az, sx, sy)) { lastX_ = sx; lastY_ = sy; visible_ = true; }
        else visible_ = false;
    }

    void draw(Ctx& c) override {
        const float a = c.alpha(alpha_);
        if (!visible_ || !c.fade(a)) return;
        Gfx& g = *c.g; const Layout& L = g.L;
        const float u = L.unit(), W = (float)L.width, H = (float)L.height, mx = L.marginX(), my = L.marginY();
        const float x = fmaxf(mx + 40.f * u, fminf((W - mx) - 320.f * u, lastX_ * W));
        const float y = fmaxf(my + 40.f * u, fminf((H - my) - 130.f * u, lastY_ * H));
        const bool pad = c.s->gamepad;
        char key[8] = "E";
        if (!pad) keyLabel(key, sizeof key);
        const float slide = (1.f - a) * 16.f * u, scale = 0.94f + 0.06f * a, inv = 1.f / L.uiScale;
        if (!open_) {
            const float cy = (y + 16.f * u) + slide;
            const float d = ((31.f * u) * (1.f - 0.12f * press_)) * scale;
            if (!(pad && drawPadButton(c, 0, x, cy, d * 1.12f, (int)(255.f * a)))) {
                dot(g, x, cy, d, a);
                keyGlyph(g, pad ? "A" : key, x, cy, d, a);
            }
            for (int i = 0; i < 3; ++i) dot(g, x + 30.f * u, cy + ((float)(i - 1) * 7.f) * u, 3.4f * u, a * 0.9f);
            label(g, "SERVICES", x + 46.f * u, cy - ((31.f * scale) * 0.56f) * u, (31.f * scale) * inv, a);
            return;
        }
        char t0[48], t1[48];
        if (refuelling_) snprintf(t0, sizeof t0, "REFUELLING  %.1f L", filled_);
        else if (refuelPrice_ <= 0.f) snprintf(t0, sizeof t0, "REFUEL (FULL)");
        else snprintf(t0, sizeof t0, "REFUEL ($%d)", (int)refuelPrice_);
        if (repairPrice_ <= 0.f) snprintf(t1, sizeof t1, "REPAIR"); else snprintf(t1, sizeof t1, "REPAIR ($%d)", (int)repairPrice_);
        const char* labels[2] = { t0, t1 };
        const bool dim[2] = { !(refuelPrice_ > 0.f), !(repairPrice_ > 0.f) };
        (void)dim;
        const float step = 50.f * u;
        const float y0 = (y + 16.f * u) + slide;
        const float ySel = y0 + (((float)selected_) - pos_) * step;   // pos_ eased toward selected_
        const float sz = (((31.f * u) * (1.f + 0.1f * pop_)) * (1.f - 0.12f * press_)) * scale;
        const float bar = ((a * 0.5f) * (1.f - fminf(1.f, absf(pos_ - (float)selected_)))) * (refuelling_ ? 0.f : 1.f);
        const float lo = fminf(y0, ySel) + (y0 >= ySel ? 6.f * u : (sz / 2.f + 4.f * u));
        const float hi = fmaxf(y0, ySel) - (y0 >= ySel ? (sz / 2.f + 4.f * u) : 6.f * u);
        if (hi > lo) g.rect(A_PX, x - u, lo, 2.f * u, hi - lo, 255, 255, 255, (int)(200.f * bar));
        for (int i = 0; i < 2; ++i) {
            const float near = fmaxf(0.f, 1.f - absf(pos_ - (float)i));
            const float yy = y0 + (((float)i) - pos_) * step;
            const float sel = (i == selected_) ? 1.f : 0.f;
            const float al = ((a * sel) * (refuelling_ ? 1.f : 0.55f)) * (0.3f + 0.7f * near);
            const float ts = (((26.f + 9.f * near) + (1.5f * pop_) * near)) * scale;
            if (near < 1.f) dot(g, x, yy, (9.f + 3.f * near) * u, al * (1.f - near));
            label(g, labels[i], x + (32.f + 4.f * (1.f - near)) * u, yy - ((ts * 0.56f) * u), ts * inv, al);
        }
        if (refuelling_) {
            const float bw = 190.f * u, by = y0 + 24.f * u, bh = fmaxf(2.f, 3.f * u);
            g.rect(A_PX, x + 32.f * u, by, bw, bh, 255, 255, 255, (int)(70.f * a));
            g.rect(A_PX, x + 32.f * u, by, bw * level_, bh, 244, 245, 247, (int)(255.f * a));
        }
        const float ga = a * (refuelling_ ? 1.f : 0.55f);
        if (!(pad && drawPadButton(c, 0, x, y0, sz * 1.12f, (int)(255.f * ga)))) {
            dot(g, x, y0, sz, ga);
            keyGlyph(g, pad ? "A" : key, x, y0, sz, ga);
        }
        if (notice_[0] && c.time < noticeUntil_)
            g.text(notice_, A_PX, T_LEFT, x + 32.f * u, (y0 + step) + 6.f * u, 24.f * inv, 4, 163, 168, 178, (int)(255.f * a), false, true);
    }

    void dispose(Ctx& c) override {
        if (g_fuel.refuelling) g_fuel.endFill(c.s ? c.s->vehicle : 0);
        g_fuel.removeBlips();
    }

private:
    bool open_ = false, visible_ = false, refuelling_ = false;
    int selected_ = 0;
    float alpha_ = 0.f, pos_ = 0.f, velocity_ = 0.f, pop_ = 0.f, press_ = 0.f, fillGlow_ = 0.f;
    float lastX_ = 0.5f, lastY_ = 0.5f, filled_ = 0.f, refuelPrice_ = 0.f, repairPrice_ = 0.f, level_ = 0.f;
    char  notice_[32] = ""; float noticeUntil_ = 0.f;
    int   repairPhase_ = 0, repairVeh_ = 0; float repairStart_ = 0.f; bool repaired_ = false;

    void say(const char* t, float now) {
        copyz(notice_, t); noticeUntil_ = now + 2.f;
        nat::playSoundFrontend("ERROR", "HUD_FRONTEND_DEFAULT_SOUNDSET");
    }
    static void dot(Gfx& g, float cx, float cy, float d, float a) {
        if (a <= 0.f) return;
        g.disc(A_PX, floorf(cx - d / 2.f + 0.5f), floorf(cy - d / 2.f + 0.5f), floorf(d + 0.5f), 244, 245, 247, (int)(255.f * a));
    }
    static void label(Gfx& g, const char* s, float x, float y, float size, float a) {
        g.text(s, A_PX, T_LEFT, x, y, size, 4, 244, 245, 247, (int)(255.f * a), false, true);
    }
    static void keyGlyph(Gfx& g, const char* k, float cx, float cy, float d, float a) {
        if (!strcmp(k, "E") && g.packHas("fl_g_key_e")) {
            g.sprite("fl_g_key_e", A_PX, cx - d / 2.f, cy - d / 2.f, d, d, 24, 24, 28, (int)(255.f * a)); return;
        }
        g.text(k, A_PX, T_CENTER, cx, cy - d * 0.36f, 22.f / g.L.uiScale, 4, 24, 24, 28, (int)(255.f * a), false, false);
    }
    static void keyLabel(char* out, size_t n) {
        const char* k = nat::controlInstructionalButton(0, 51);
        if (k && (k[0] == 't' || k[0] == 'T') && k[1] == '_' && k[2]) { upperz(*reinterpret_cast<char(*)[8]>(out), k + 2); return; }
        snprintf(out, n, "E");
    }

    // Repair "cutscene": character-switch swoosh hides the repair
    void beginRepairScene(int ped, int veh, float now) {
        repairVeh_ = veh; repairStart_ = now; repairPhase_ = 1; repaired_ = false;
        nat::switchPrep();
        nat::startPlayerSwitch(ped, ped, 0, 1);
    }
    void runRepairScene(Ctx& c) {
        const float t = c.time - repairStart_;
        if (repairPhase_ == 1) {
            if (!repaired_ && t > 1.4f) { repaired_ = true; if (repairVeh_ && nat::entityExists(repairVeh_)) repairVehicle(repairVeh_); }
            if (nat::switchReadyToDescend() || t > 8.f) {
                if (repairVeh_ && nat::entityExists(repairVeh_)) repairVehicle(repairVeh_);
                nat::stopPlayerSwitch();
                repairPhase_ = 2; repairStart_ = c.time;
            }
            return;
        }
        if (!nat::playerSwitchInProgress() || t > 12.f) {
            repairPhase_ = 0;
            say("Vehicle repaired", c.time);
        }
    }
};

FuelModule g_fuelModule;

} // namespace

IModule* modFuel() { return &g_fuelModule; }
bool  fuelAtStation() { return g_atStation; }
bool  fuelUses(int v) { return usesFuel(v); }
float fuelLevelOf(int v) { return v ? clamp01(slotFor(v).litres / kCapacity) : 0.f; }

} // namespace vi
