// navigation.cpp - turn-by-turn banner to the waypoint (port of NavigationModule).
#include "modules.h"
#include "nat.h"

namespace vi {
namespace {

const char* instruction(int d) {
    switch (d) {
    case 1: return "Make a U-turn";
    case 3: return "Turn left";
    case 4: return "Turn right";
    case 5: return "Go straight";
    case 6: return "Keep left";
    case 7: return "Keep right";
    default: return nullptr;
    }
}
const char* iconOf(int d) {
    switch (d) {
    case 1: return "fl_nav_uturn";
    case 3: return "fl_nav_left";
    case 4: return "fl_nav_right";
    case 5: return "fl_nav_straight";
    case 6: return "fl_nav_keepleft";
    case 7: return "fl_nav_keepright";
    default: return nullptr;
    }
}
void distText(char* out, size_t n, float m, bool metric) {
    if (metric) {
        if (m >= 1000.f) snprintf(out, n, "%.1f km", m / 1000.f);
        else snprintf(out, n, "%d m", (int)(floorf(m / 5.f + 0.5f) * 5.f));
    } else {
        const float ft = m * 3.28084f;
        if (ft >= 1000.f) snprintf(out, n, "%.1f mi", m / 1609.34f);
        else snprintf(out, n, "%d ft", (int)(floorf(ft / 10.f + 0.5f) * 10.f));
    }
}

class NavigationModule final : public IModule {
public:
    const char* name() const override { return "Navigation"; }

    void update(Ctx& c) override {
        const bool wp = nat::waypointActive();
        if (wp && c.time >= nextQuery_) { nextQuery_ = c.time + 0.2f; query(c); }
        else if (!wp) direction_ = -1;
        const bool show = wp && instruction(direction_) && distance_ > 0.f && distance_ <= c.cfg->naviDistance && !c.wheelOpen;
        if (show) { shownDir_ = direction_; shownDist_ = distance_; }
        alpha_.go(show ? 1.f : 0.f, 0.3f, Ease::OutCubic);
        alpha_.update(c.dt);
    }

    void draw(Ctx& c) override {
        RadarGeom& R = radarGeom();
        R.naviLift = 0.f;
        const float a = c.alpha(alpha_.value);
        if (!c.fade(a) || shownDir_ < 0 || !R.shown) return;
        Gfx& g = *c.g;
        const float k = R.w / 301.f, st = R.stroke;
        const float h = 60.f * k, sq = 65.f * k, w = R.w + 2.f * st, x0 = R.x - st;
        const float y0 = ((R.y - st) - 8.f * k) - h + (1.f - a) * 6.f * k;
        R.naviLift = (68.f * k) * a;
        const float px = floorf(x0 + 0.5f), py = floorf(y0 + 0.5f);
        const float ph = floorf(y0 + h + 0.5f) - py;
        const float split = floorf((x0 + w) - sq + 0.5f), right = floorf(x0 + w + 0.5f);
        const int ad = (int)(222.f * a), am = (int)(255.f * a);
        const bool sprites = g.packHas("fl_banner_dark") && g.packHas("fl_banner_mint");
        if (!(sprites && g.sprite("fl_banner_dark", A_PX, px, py, split - px, ph, 16, 17, 20, ad)
                      && g.sprite("fl_banner_mint", A_PX, split, py, right - split, ph, 50, 252, 202, am))) {
            const float rad = (8.f * k) / g.L.unit();
            g.roundFill(A_PX, px, py, split - px, ph, rad, 16, 17, 20, ad);
            g.roundFill(A_PX, split - rad * g.L.unit(), py, (right - split) + rad * g.L.unit(), ph, rad, 50, 252, 202, am);
        }
        const float conv = (1080.f / (float)g.L.height) / g.L.uiScale;
        const float tx = x0 + 18.7f * k;
        const char* ins = instruction(shownDir_);
        g.text(ins, A_PX, T_LEFT, tx,        y0 + 0.5f * k, (29.f * k) * conv, 0, 244, 245, 247, am, false, false);
        g.text(ins, A_PX, T_LEFT, tx + 0.8f, y0 + 0.5f * k, (29.f * k) * conv, 0, 244, 245, 247, am, false, false);
        char d[24]; distText(d, sizeof d, shownDist_, c.cfg->metric);
        g.text(d, A_PX, T_LEFT, tx, y0 + 27.5f * k, (27.f * k) * conv, 0, 244, 245, 247, am, false, false);
        if (const char* ic = iconOf(shownDir_)) {
            if (g.packHas(ic)) {
                const float s = 54.f * k;
                g.sprite(ic, A_PX, ((x0 + w) - sq / 2.f) - s / 2.f, (y0 + h / 2.f) - s / 2.f, s, s, 18, 18, 22, am);
            }
        }
    }

    void dispose(Ctx&) override { radarGeom().naviLift = 0.f; }

private:
    float nextQuery_ = 0.f, distance_ = 0.f, shownDist_ = 0.f;
    int direction_ = -1, shownDir_ = -1;
    Tween alpha_{0.f};

    void query(Ctx& c) {
        const GameState& s = *c.s;
        int dir = 0; float p5 = 0.f, dist = 0.f;
        nat::generateDirections(s.waypoint.x, s.waypoint.y, s.waypoint.z, dir, p5, dist);
        const bool ok = dir >= 0 && dir <= 8 && dist == dist && dist >= 0.f && dist < 20000.f;
        direction_ = ok ? dir : -1;
        distance_ = ok ? dist : 0.f;
    }
};

NavigationModule g_navi;

} // namespace

IModule* modNavigation() { return &g_navi; }

} // namespace vi
