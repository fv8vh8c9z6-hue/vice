// interaction.cpp - "enter vehicle" prompt next to the nearest vehicle (port of InteractionModule).
#include "modules.h"
#include "nat.h"
#include "main.h"     // worldGetAllVehicles

namespace vi {
namespace {

class InteractionModule final : public IModule {
public:
    const char* name() const override { return "Interaction"; }

    void update(Ctx& c) override {
        const GameState& s = *c.s;
        const int ped = s.ped;
        const float dt = fminf(0.1f, c.dt);
        visible_ = false;
        if (!ped || !nat::entityExists(ped)) return;
        const bool busy = s.inVehicle || nat::entityIsDead(ped) || nat::pedRagdoll(ped) || nat::pedFalling(ped) ||
                          nat::pedClimbing(ped) || nat::pedJumping(ped) || nat::pedSwimming(ped) || nat::pedInCombat(ped, 0) || c.wheelOpen;
        const bool allowed = s.hudAllowed() && !busy;
        if (c.time >= nextScan_) { nextScan_ = c.time + 0.2f; target_ = allowed ? nearest(s) : 0; }
        const bool on = allowed && target_ && nat::entityExists(target_);
        if (on) alpha_ = fminf(1.f, alpha_ + (c.cfg->animations ? dt / 0.16f : 1.f));
        else    alpha_ = fmaxf(0.f, alpha_ - (c.cfg->animations ? dt / 0.12f : 1.f));
        if (alpha_ <= 0.f) { shown_ = 0; return; }
        if (!on) return;
        if (target_ != shown_) {
            shown_ = target_;
            const char* lab = nat::labelText(nat::displayNameOfModel(nat::entityModel(target_)));
            if (lab && *lab && strcmp(lab, "NULL")) upperz(name_, lab); else name_[0] = 0;
        }
        if (nat::controlJustPressedDisabled(0, 23)) press_ = 1.f;
        press_ = fmaxf(0.f, press_ - dt * 6.f);
        float x, y, z; nat::entityCoords(target_, x, y, z); z += 1.f;
        const int bone = nat::boneIndex(target_, "door_dside_f");
        if (bone != -1) { nat::bonePosition(target_, bone, x, y, z); z += 0.95f; }
        float sx, sy;
        if (nat::worldToScreen(x, y, z, sx, sy)) {
            const float k = fminf(1.f, dt * 18.f);
            lastX_ += (sx - lastX_) * k; lastY_ += (sy - lastY_) * k;
            visible_ = true;
        }
    }

    void draw(Ctx& c) override {
        const float a = c.alpha(alpha_);
        if (!visible_ || !c.fade(a)) return;
        Gfx& g = *c.g; const Layout& L = g.L;
        const float u = L.unit(), W = (float)L.width, H = (float)L.height, mx = L.marginX(), my = L.marginY();
        const float x = fmaxf(mx + 40.f * u, fminf((W - mx) - 300.f * u, lastX_ * W));
        const float slide = (1.f - a) * 14.f * u, k = 0.94f + 0.06f * a;
        const float y = fmaxf(my + 40.f * u, fminf((H - my) - 110.f * u, lastY_ * H)) + slide;
        const float inv = 1.f / L.uiScale;
        const bool pad = c.s->gamepad;
        char key[8] = "F";
        if (!pad) {
            const char* kl = nat::controlInstructionalButton(0, 23);
            if (kl && (kl[0] == 't' || kl[0] == 'T') && kl[1] == '_' && kl[2]) upperz(key, kl + 2);
        }
        const float d = ((36.f * u) * (1.f - 0.12f * press_)) * k;
        if (c.cfg->animations && g.packHas("fl_g_ring_36")) {
            const float p = fmodf(c.time * 0.6f, 1.f), sz = d * (1.f + 0.55f * p);
            g.sprite("fl_g_ring_36", A_PX, x - sz / 2.f, y - sz / 2.f, sz, sz, 244, 245, 247, (int)(((255.f * a) * (1.f - p)) * 0.55f));
        }
        if (!(pad && drawPadButton(c, 2, x, y, d * 1.12f, (int)(255.f * a)))) {
            g.disc(A_PX, floorf(x - d / 2.f + 0.5f), floorf(y - d / 2.f + 0.5f), floorf(d + 0.5f), 244, 245, 247, (int)(255.f * a));
            char tex[24]; snprintf(tex, sizeof tex, "fl_g_key_%c", (key[0] >= 'A' && key[0] <= 'Z') ? key[0] + 32 : key[0]);
            if (!(key[1] == 0 && g.sprite(tex, A_PX, x - d / 2.f, y - d / 2.f, d, d, 24, 24, 28, (int)(255.f * a))))
                g.text(pad ? "Y" : key, A_PX, T_CENTER, x, y - d * 0.36f, 22.f * inv, 4, 24, 24, 28, (int)(255.f * a), false, false);
        }
        const float dot = fmaxf(2.f, floorf(3.f * u + 0.5f));
        for (int i = 0; i < 3; ++i) g.rect(A_PX, x + 33.f * u, (y + ((float)(i - 1) * 8.f) * u) - dot / 2.f, dot, dot, 244, 245, 247, (int)(242.f * a));
        g.text("ENTER", A_PX, T_LEFT, x + 50.f * u, y - 20.88f * u, (36.f * k) * inv, 4, 244, 245, 247, (int)(255.f * a), false, true);
        if (name_[0]) g.text(name_, A_PX, T_LEFT, x + 50.f * u, y + 13.f * u, (24.f * k) * inv, 4, 214, 218, 228, (int)(235.f * a), false, true);
    }

private:
    int target_ = 0, shown_ = 0; float nextScan_ = 0.f, alpha_ = 0.f, press_ = 0.f, lastX_ = 0.5f, lastY_ = 0.5f;
    bool visible_ = false; char name_[40] = "";

    static int nearest(const GameState& s) {
        static int vehs[96];
        const int n = worldGetAllVehicles(vehs, 96);
        int best = 0; float bestD = 3.6f;
        for (int i = 0; i < n; ++i) {
            const int v = vehs[i];
            if (!nat::entityExists(v) || nat::entityIsDead(v) || nat::entityOnFire(v)) continue;
            if (nat::entitySpeed(v) > 6.f) continue;
            if (!nat::vehicleSeatFree(v, -1) && !nat::vehicleSeatFree(v, 0)) continue;
            float x, y, z; nat::entityCoords(v, x, y, z);
            const float dx = x - s.pos.x, dy = y - s.pos.y, dz = z - s.pos.z;
            const float d = sqrtf(dx * dx + dy * dy + dz * dz);
            if (d < bestD) { bestD = d; best = v; }
        }
        return best;
    }
};

InteractionModule g_interaction;

} // namespace

IModule* modInteraction() { return &g_interaction; }

} // namespace vi
