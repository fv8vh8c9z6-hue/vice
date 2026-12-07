// hud.cpp - health / energy / armour bars + optional speedometer (port of Modules.HUD.HudModule).
#include "modules.h"
#include "nat.h"

namespace vi {

void hideHud(int component) { nat::hideHudComponent(component); }

void formatDistance(char* out, size_t n, float m, bool metric) {
    if (metric) {
        if (m < 1000.f) snprintf(out, n, "%d M", (int)m);
        else            snprintf(out, n, "%.1f KM", m / 1000.f);
    } else {
        const float ft = m * 3.28084f;
        if (ft < 1000.f) snprintf(out, n, "%d FT", (int)ft);
        else             snprintf(out, n, "%.1f MI", m / 1609.34f);
    }
}

namespace {

constexpr int kHealth[3] = { 244, 166, 192 };
constexpr int kEnergy[3] = { 109, 206, 186 };
constexpr int kArmor[3]  = { 164, 134, 255 };

class HudModule final : public IModule {
public:
    const char* name() const override { return "HUD"; }

    void update(Ctx& c) override {
        const GameState& s = *c.s;
        if (c.cfg->module[M_HUD]) { hideHud(6); hideHud(7); hideHud(9); hideHud(8); }
        if (lastHealth_ < 0.f) { lastHealth_ = s.health01; lastArmor_ = s.armor01; }
        if (absf(s.health01 - lastHealth_) > 0.001f || absf(s.armor01 - lastArmor_) > 0.001f) showTimer_ = 3.5f;
        lastHealth_ = s.health01; lastArmor_ = s.armor01;
        if (s.energy < 0.995f || s.health01 < 0.25f) showTimer_ = showTimer_ > 0.5f ? showTimer_ : 0.5f;
        showTimer_ -= c.dt;
        const bool show = showTimer_ > 0.f && !c.wheelOpen;
        vis_.go(show ? 1.f : 0.f, show ? 0.22f : 0.6f, Ease::OutCubic);
        vis_.update(c.dt);

        // location banner trigger (street|zone changed). Kept for parity; drawn by the vehicle/nav banner.
        char key[96]; fmt(key, "%s|%s", s.street, s.zone);
        if (strcmp(key, lastLocKey_) != 0) { copyz(lastLocKey_, key); locTimer_ = 5.f; }
        locTimer_ -= c.dt;
        loc_.go(locTimer_ <= 0.f ? 0.f : 1.f, 0.35f, Ease::OutCubic); loc_.update(c.dt);
        veh_.go(s.inVehicle ? 1.f : 0.f, 0.25f, Ease::OutCubic); veh_.update(c.dt);
    }

    void draw(Ctx& c) override {
        Gfx& g = *c.g; const GameState& s = *c.s;
        const float a = c.alpha(vis_.value);
        if (c.fade(a)) {
            const float pulse = s.health01 >= 0.25f ? 1.f : 0.55f + 0.45f * (0.5f + 0.5f * cosf(c.time * 6.f));
            row(g, 0, "heart", kHealth, s.health01, 190.f, true,  a * pulse);
            row(g, 1, "bolt",  kEnergy, s.energy,   152.f, false, a);
            row(g, 2, "shield", kArmor, s.armor01,  152.f, false, a);
        }
        const float va = c.alpha(veh_.value);
        if (c.cfg->speedometer && c.fade(va) && s.vehicle) {
            const float v = c.cfg->metric ? s.speedMs * 3.6f : s.speedMs * 2.23694f;
            char buf[24]; fmt(buf, "%d%s", (int)floorf(v + 0.5f), c.cfg->metric ? " KM/H" : " MPH");
            g.text(buf, A_BL, T_LEFT, 350.f, 60.f, 30.f, 4, 255, 255, 255, (int)(245.f * va), true, false);
        }
    }

private:
    Tween vis_{0.f}, loc_{0.f}, veh_{0.f};
    float showTimer_ = 0.f, lastHealth_ = -1.f, lastArmor_ = -1.f, locTimer_ = 0.f;
    char  lastLocKey_[96] = "";

    static void row(Gfx& g, int idx, const char* icon, const int* col, float value, float width, bool tick, float a) {
        const float y = 35.f + (float)idx * 40.f;
        g.disc(A_TL, 27.f, y - 17.f, 34.f, 28, 28, 36, (int)(240.f * a));
        if (!g.icon(icon, A_TL, 35.f, y - 9.f, 18.f, 18.f, col[0], col[1], col[2], (int)(255.f * a))) {
            // pack missing: small coloured square so the row still reads
            g.rect(A_TL, 38.f, y - 6.f, 12.f, 12.f, col[0], col[1], col[2], (int)(255.f * a));
        }
        const float by = y - 8.f;
        g.rect(A_TL, 70.f, by, width, 16.f, 0, 0, 0, (int)(245.f * a));
        g.rect(A_TL, 72.f, by + 2.f, width - 4.f, 12.f, 31, 32, 42, (int)(235.f * a));
        const float fill = floorf((width - 4.f) * clamp01(value) + 0.5f);
        if (fill > 0.f) g.rect(A_TL, 72.f, by + 2.f, fill, 12.f, col[0], col[1], col[2], (int)(255.f * a));
        if (tick) g.rect(A_TL, 70.f + width * 0.5f - 1.5f, by - 1.f, 3.f, 18.f, 255, 255, 255, (int)(255.f * a));
    }
};

HudModule g_hud;

} // namespace

IModule* modHud() { return &g_hud; }

} // namespace vi
