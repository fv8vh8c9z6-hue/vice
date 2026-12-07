// vehicle.cpp - vehicle banner above the radar: make, model, engine + fuel gauges (port of VehicleModule).
#include "modules.h"
#include "nat.h"

namespace vi {
namespace {

// "NULL"/empty label -> returns raw key
void localized(char* out, size_t n, const char* key) {
    if (!key || !*key) { out[0] = 0; return; }
    const char* t = nat::labelText(key);
    bool blank = !t || !*t;
    if (!blank) { blank = true; for (const char* p = t; *p; ++p) if (*p != ' ') { blank = false; break; } }
    if (blank || !strcmp(t, "NULL")) snprintf(out, n, "%s", key);
    else snprintf(out, n, "%s", t);
}

// "adder zr" -> "Adder Zr"
template <size_t N> void titleCase(char (&out)[N], const char* in) {
    bool first = true; size_t i = 0;
    for (; in[i] && i < N - 1; ++i) {
        char ch = in[i];
        if (ch >= 'A' && ch <= 'Z') ch = (char)(ch + 32);
        if (first && ch >= 'a' && ch <= 'z') { ch = (char)(ch - 32); first = false; }
        else if (ch == ' ') first = true;
        out[i] = ch;
    }
    out[i] = 0;
}

class VehicleModule final : public IModule {
public:
    const char* name() const override { return "Vehicle"; }

    void update(Ctx& c) override {
        time_ = c.time;
        const int v = c.wheelOpen ? 0 : c.s->vehicle;
        const bool on = v && nat::entityExists(v);
        alpha_.go(on ? 1.f : 0.f, 0.25f, Ease::OutCubic);
        alpha_.update(c.dt);
        if (!on) { if (alpha_.value <= 0.001f) handle_ = 0; return; }
        if (v != handle_) { handle_ = v; names(v); }
        engine_ = clamp01(nat::vehicleEngineHealth(v) / 1000.f);
        hasFuel_ = fuelUses(v);
        fuel_ = hasFuel_ ? fuelLevelOf(v) : 0.f;
    }

    void draw(Ctx& c) override {
        const float a = c.alpha(alpha_.value);
        const RadarGeom& R = radarGeom();
        if (!c.fade(a) || !R.shown) return;
        Gfx& g = *c.g;
        const float k = R.w / 301.f, st = R.stroke;
        const float w = R.w + 2.f * st, h = R.w * 0.371f + 2.f * st;
        const float top = R.y - st - 6.f * k - R.naviLift - h + (1.f - a) * 6.f * k;
        const float x0 = floorf(R.x - st + 0.5f), y0 = floorf(top + 0.5f);
        const float ww = floorf((R.x - st) + w + 0.5f) - x0, hh = floorf(top + h + 0.5f) - y0;
        const float split = y0 + floorf(hh * 0.648f + 0.5f);
        g.rect(A_PX, x0, y0, ww, split - y0, 33, 32, 42, (int)(238.f * a));
        g.rect(A_PX, x0, split, ww, (y0 + hh) - split, 63, 61, 65, (int)(232.f * a));

        const float conv = (1080.f / (float)g.L.height) / g.L.uiScale;
        const float cx = (R.x - st) + w / 2.f;
        const int ml = (int)strlen(make_);
        if (ml > 0) {
            char t[40]; titleCase(t, make_);
            g.text(t, A_PX, T_CENTER, cx, (top + h * 0.33f) - (40.f * k) * 0.62f, (40.f * k) * conv * fminf(1.f, 7.f / (float)ml),
                   1, 255, 255, 255, (int)(46.f * a), false, false);
            g.text(make_, A_PX, T_CENTER, cx, (top + h * 0.214f) - (21.f * k) * 0.6f, (21.f * k) * conv,
                   4, 176, 176, 180, (int)(255.f * a), false, false);
        }
        const int mdl = (int)strlen(model_);
        const float sh = fminf(1.f, 15.f / (float)(mdl < 1 ? 1 : mdl));
        const float my = (top + h * 0.47f) - ((25.f * k) * sh) * 0.62f;
        g.text(model_, A_PX, T_CENTER, cx,        my, ((25.f * k) * conv) * sh, 4, 244, 245, 247, (int)(255.f * a), false, false);
        g.text(model_, A_PX, T_CENTER, cx + 0.8f, my, ((25.f * k) * conv) * sh, 4, 244, 245, 247, (int)(255.f * a), false, false);

        const float gy = top + h * 0.834f, gd = w * 0.111f, gx = w * 0.062f;
        gauge(g, hasFuel_ ? cx - gx : cx, gy, gd, engine_, "fl_g_engine", a);
        if (hasFuel_) gauge(g, cx + gx, gy, gd, fuel_, "fl_g_fuel", a);
    }

private:
    Tween alpha_{0.f};
    int handle_ = 0; char make_[40] = "", model_[40] = "";
    float engine_ = 1.f, fuel_ = 1.f, time_ = 0.f; bool hasFuel_ = false;

    void names(int veh) {
        const uint32_t mh = nat::entityModel(veh);
        char raw[40];
        localized(make_, sizeof make_, nat::makeNameOfModel(mh));
        const char* disp = nat::displayNameOfModel(mh);
        localized(model_, sizeof model_, disp);
        if (!model_[0] || !strcmp(model_, "CARNOTFOUND")) { snprintf(raw, sizeof raw, "%s", disp ? disp : ""); snprintf(model_, sizeof model_, "%s", raw); }
        upperz(make_, make_); upperz(model_, model_);
    }

    void gauge(Gfx& g, float cx, float cy, float d, float v, const char* icon, float a) {
        int r, gg, b;
        if (v < 0.25f) { r = 255; gg = 95; b = 87; a *= 0.72f + 0.28f * ((sinf(time_ * 7.f) + 1.f) / 2.f); }
        else if (v < 0.5f) { r = 255; gg = 181; b = 71; }
        else { r = 62; gg = 214; b = 88; }
        const int step = (int)floorf(v * 36.f + 0.5f);
        const float dd = fmaxf(2.f, floorf(d + 0.5f));
        const float x = floorf(cx - dd / 2.f + 0.5f), y = floorf(cy - dd / 2.f + 0.5f);
        if (g.packHas("fl_g_disc") && g.packHas("fl_g_ring_36") && g.packHas(icon)) {
            g.sprite("fl_g_disc", A_PX, x, y, dd, dd, 24, 26, 40, (int)(250.f * a));
            g.sprite("fl_g_ring_36", A_PX, x, y, dd, dd, r, gg, b, (int)(255.f * a * 0.18f));
            if (step > 0) { char n[24]; fmt(n, "fl_g_ring_%02d", step); g.sprite(n, A_PX, x, y, dd, dd, r, gg, b, (int)(255.f * a)); }
            const float is = floorf(dd * 0.58f + 0.5f), off = (dd - is) / 2.f;
            g.sprite(icon, A_PX, x + off, y + off, is, is, r, gg, b, (int)(255.f * a));
            return;
        }
        g.disc(A_PX, x, y, dd, 10, 10, 16, (int)(120.f * a));
    }
};

VehicleModule g_vehicle;

} // namespace

IModule* modVehicle() { return &g_vehicle; }

} // namespace vi
