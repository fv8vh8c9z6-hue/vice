// minimap.cpp - native-radar mode: frame, filter overlay, route tint (port of MinimapModule, native mode only).
// The custom road renderer of the original is intentionally not ported (default mode was Native).
#include "modules.h"
#include "nat.h"

namespace vi {
namespace {

RadarGeom g_geom;
bool  g_hideRadar = true;
bool  g_barsGate = false;
int   g_radarMovie = 0;
bool  g_barsHidden = false;

// ---- route tint (HUD colours 142/150/151 = waypoint route) ----
class RouteTint {
public:
    void apply(int r, int g, int b) {
        if (applied_ && r == cr_ && g == cg_ && b == cb_) return;
        if (!applied_) for (int i = 0; i < 3; ++i) nat::getHudColour(kSlots[i], saved_[i][0], saved_[i][1], saved_[i][2], saved_[i][3]);
        nat::setHudColour(kSlots[0], r, g, b, 255);
        nat::setHudColour(kSlots[1], lift(r), lift(g), lift(b), 255);
        nat::setHudColour(kSlots[2], r * 7 / 10, g * 7 / 10, b * 7 / 10, 255);
        cr_ = r; cg_ = g; cb_ = b; applied_ = true;
    }
    void restore() {
        if (!applied_) return;
        for (int i = 0; i < 3; ++i) nat::setHudColour(kSlots[i], saved_[i][0], saved_[i][1], saved_[i][2], saved_[i][3]);
        applied_ = false;
    }
private:
    static constexpr int kSlots[3] = { 142, 150, 151 };
    static int lift(int v) { return v + ((255 - v) * 3) / 10; }
    int saved_[3][4] = {}; int cr_ = 0, cg_ = 0, cb_ = 0; bool applied_ = false;
};
constexpr int RouteTint::kSlots[3];

class MinimapModule final : public IModule {
public:
    const char* name() const override { return "Minimap"; }

    void init(Ctx&) override { g_hideRadar = true; }

    void update(Ctx& c) override {
        const GameState& s = *c.s;
        if (c.wheelOpen || !s.hudAllowed()) { g_geom.shown = false; g_geom.naviLift = 0.f; }
        radarRect(c);

        if (g_hideRadar) shownAt_ = 0.f;
        const bool ok = nat::radarFlagB() && !nat::radarFlagC();
        if (!ok) {
            gate_ = 0.f; fix_ = 0; refreshed_ = false; ready_ = false; shownAt_ = 0.f;
            g_barsGate = false; g_hideRadar = true;
        } else if (gate_ == 0.f) gate_ = c.time + 0.4f;
        ready_ = gate_ != 0.f && c.time >= gate_;
        g_barsGate = ready_;
        if (!ready_) return;

        nat::radarFlagA(true);
        if (fix_ == 0) {
            nat::setBigmapActive(true, false); fix_ = 1; fixAt_ = c.time + 0.1f;
        } else if (fix_ == 1 && c.time >= fixAt_) {
            nat::setBigmapActive(false, false); fix_ = 2; fix2At_ = c.time;
        }
        if (!refreshed_) { nat::setBigmapActive(false, false); nat::radarRefresh(); refreshed_ = true; }
        if (fix_ < 2) return;
        if (c.time < fix2At_ + 0.4f) return;
        g_hideRadar = false;
        if (shownAt_ == 0.f) shownAt_ = c.time;
        nat::displayRadar(s.hudAllowed() && !s.faded);
        nat::disableControl(0, 20);
        tint_.apply(232, 64, 154);
    }

    void draw(Ctx& c) override {
        Gfx& g = *c.g; const GameState& s = *c.s;
        g_geom.shown = false;
        if (c.time < bigMapUntil_ || nat::bigmapActive()) return;
        const float rs = rs_, u = g.L.unit(), ui = g.L.uiScale;
        const float stroke = 3.f * rs;
        g_geom.x = rx_; g_geom.y = ry_; g_geom.w = rw_; g_geom.h = rh_; g_geom.stroke = stroke; g_geom.shown = true;

        nat::setScriptGfxDrawOrder(1);
        if (!g.sprite("fl_radar_frame", A_PX, rx_ - stroke, ry_ - stroke, rw_ + 2.f * stroke, rh_ + 2.f * stroke, 255, 255, 255, 150))
            g.frame(A_PX, rx_ - stroke, ry_ - stroke, rw_ + 2.f * stroke, rh_ + 2.f * stroke, stroke / u, 255, 255, 255, 150);
        nat::setScriptGfxDrawOrder(4);

        const bool warming = !(ready_ && fix_ >= 2) || c.time < fix2At_ + 0.4f;
        if (warming) {
            if (!g.sprite("fl_radar_filter", A_PX, rx_, ry_, rw_, rh_ + 26.f * rs, 26, 28, 32, 255))
                g.roundFill(A_PX, rx_, ry_, rw_, rh_ + 26.f * rs, 12.f * rs / u, 26, 28, 32, 255);
            return;
        }
        if (c.cfg->showBoxes) g.frame(A_PX, rx_, ry_, rw_, rh_, 1.f / u, 255, 0, 255, 255);

        const float warm = c.cfg->radarWarmup;
        if (warm > 0.f && shownAt_ > 0.f) {
            const float e = c.time - shownAt_;
            if (e < warm + 0.6f) {
                const float k = e >= warm ? 1.f - (e - warm) / 0.6f : 1.f;
                if (!g.sprite("fl_radar_filter", A_PX, rx_, ry_, rw_, rh_, 26, 28, 32, (int)(255.f * k)))
                    g.roundFill(A_PX, rx_, ry_, rw_, rh_, 12.f * rs / u, 26, 28, 32, (int)(255.f * k));
            }
        }
        if (c.cfg->radarFilter && c.cfg->radarFilterA > 0) {
            if (!c.cfg->radarFilterOver) nat::setScriptGfxDrawOrder(1);
            if (!g.sprite("fl_radar_filter", A_PX, rx_, ry_, rw_, rh_, c.cfg->radarFilterR, c.cfg->radarFilterG, c.cfg->radarFilterB, c.cfg->radarFilterA))
                g.roundFill(A_PX, rx_, ry_, rw_, rh_, 12.f * rs / u, c.cfg->radarFilterR, c.cfg->radarFilterG, c.cfg->radarFilterB, c.cfg->radarFilterA);
            nat::setScriptGfxDrawOrder(4);
        }
        if (s.inVehicle && s.waypointDistance >= 0.f) {
            char d[24]; dist(d, sizeof d, s.waypointDistance, c.cfg->metric);
            g.text(d, A_PX, T_LEFT, rx_ + 14.f * rs, ry_ + 9.f * rs, (24.f * rs) / ui, 0, 255, 255, 255, 255, false, true);
        }
        if (s.inVehicle && s.street[0]) {
            char up[40]; upperz(up, s.street);
            g.text(up, A_PX, T_RIGHT, rx_ + rw_ - 12.f * rs, ry_ + rh_ - 30.f * rs, (19.f * rs) / ui, 4, 255, 255, 255, 255, false, true);
        }
    }

    void dispose(Ctx&) override {
        g_hideRadar = false;
        tint_.restore();
        if (ready_) nat::radarFlagA(false);
        if (g_barsHidden) setBars(0);
        nat::radarFlagD(false);
        nat::displayRadar(true);
    }

private:
    RouteTint tint_;
    float rs_ = 1.f, rx_ = 0.f, ry_ = 0.f, rw_ = 273.f, rh_ = 175.6f;
    float gate_ = 0.f, fixAt_ = 0.f, fix2At_ = 0.f, shownAt_ = 0.f, bigMapUntil_ = 0.f;
    int   fix_ = 0; bool refreshed_ = false, ready_ = false;

    static void dist(char* out, size_t n, float m, bool metric) {
        if (metric) { if (m < 1000.f) snprintf(out, n, "%d m", (int)m); else snprintf(out, n, "%.2f km", m / 1000.f); }
        else { const float mi = m / 1609.34f; snprintf(out, n, mi >= 10.f ? "%.1f mi" : "%.2f mi", mi); }
    }

    static void setBars(int v) {
        if (!g_radarMovie || !nat::scaleformLoaded(g_radarMovie)) g_radarMovie = nat::requestScaleform("minimap");
        if (!g_radarMovie || !nat::scaleformLoaded(g_radarMovie)) return;
        nat::scaleformBegin(g_radarMovie, "SETUP_HEALTH_ARMOUR");
        nat::scaleformParamInt(v);
        nat::scaleformEnd();
    }

    // Native radar rectangle in screen pixels (port of RadarRect)
    void radarRect(Ctx& c) {
        const Layout& L = c.g->L;
        rs_ = (float)L.height / 1080.f;
        nat::setScriptGfxAlign('L', 'B');
        nat::setScriptGfxAlignParams(0.f, 0.f, 0.f, 0.f);
        float x = 0.f, y = 0.f;
        nat::getScriptGfxPosition(0.f, 0.f, x, y);
        nat::resetScriptGfxAlign();
        if (x != x || y != y || x < 0.f || x > 0.25f || y < 0.75f || y > 1.001f) {
            x = L.marginX() / (float)L.width;
            y = 1.f - L.marginY() / (float)L.height;
        }
        rw_ = (c.cfg->radarWidth  <= 0.f ? 273.f   : c.cfg->radarWidth)  * rs_;
        rh_ = (c.cfg->radarHeight <= 0.f ? 175.6f  : c.cfg->radarHeight) * rs_;
        rx_ = fmaxf(4.f * rs_, x * (float)L.width + (-2.5f + c.cfg->radarOffsetX) * rs_);
        ry_ = y * (float)L.height - (17.2f + c.cfg->radarOffsetY) * rs_ - rh_;
        rx_ = floorf(rx_ + 0.5f); ry_ = floorf(ry_ + 0.5f); rw_ = floorf(rw_ + 0.5f); rh_ = floorf(rh_ + 0.5f);
    }
};

MinimapModule g_minimap;

} // namespace

IModule* modMinimap() { return &g_minimap; }
RadarGeom& radarGeom() { return g_geom; }
bool minimapBarsGate() { return g_barsGate; }

void minimapKeepBarsHidden() {
    static int misses = 0;
    if (!g_radarMovie) g_radarMovie = nat::requestScaleform("minimap");
    if (!nat::scaleformLoaded(g_radarMovie) || !nat::scaleformBegin(g_radarMovie, "SETUP_HEALTH_ARMOUR")) {
        ++misses; g_radarMovie = 0; return;
    }
    nat::scaleformParamInt(3);
    nat::scaleformEnd();
    if (nat::scaleformBegin(g_radarMovie, "HIDE_SATNAV")) nat::scaleformEnd();
    g_barsHidden = true;
    (void)misses;
}

} // namespace vi
