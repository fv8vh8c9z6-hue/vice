// radio.cpp - radio station carousel (hold radio key, scroll, release). Port of Modules.Driving.RadioModule.
#include "modules.h"
#include "nat.h"

namespace vi {
namespace {

struct Brand { const char* id; int r, g, b; };
const Brand kBrands[] = {
    {"RADIO_01_CLASS_ROCK",178,34,40},{"RADIO_02_POP",226,66,140},{"RADIO_03_HIPHOP_NEW",196,150,40},{"RADIO_04_PUNK",60,60,64},
    {"RADIO_05_TALK_01",40,90,150},{"RADIO_06_COUNTRY",150,90,40},{"RADIO_07_DANCE_01",30,30,34},{"RADIO_08_MEXICAN",200,60,40},
    {"RADIO_09_HIPHOP_OLD",40,120,170},{"RADIO_11_TALK_02",150,40,50},{"RADIO_12_REGGAE",30,130,80},{"RADIO_13_JAZZ",220,120,30},
    {"RADIO_14_DANCE_02",90,50,150},{"RADIO_15_MOTOWN",170,110,40},{"RADIO_16_SILVERLAKE",70,170,190},{"RADIO_17_FUNK",130,50,160},
    {"RADIO_18_90S_ROCK",110,80,60},{"RADIO_19_USER",60,140,200},{"RADIO_20_THELAB",40,160,120},{"RADIO_21_DLC_XM17",230,120,30},
    {"RADIO_22_DLC_BATTLE_MIX1_RADIO",25,25,30},{"RADIO_23_DLC_XM19_RADIO",210,60,70},{"RADIO_27_DLC_PRHEI4",210,170,40},
    {"RADIO_34_DLC_HEI4_KULT",120,40,50},{"RADIO_35_DLC_HEI4_MLR",40,40,110},{"RADIO_36_AUDIOPLAYER",70,70,80},
    {"RADIO_37_MOTOMAMI",200,30,50},{"OFF",52,52,58},
};

void stationColour(const char* id, int& R, int& G, int& B) {
    for (const Brand& b : kBrands) if (!_stricmp(b.id, id)) { R = b.r; G = b.g; B = b.b; return; }
    uint32_t h = 2166136261u;
    for (const char* p = id; *p; ++p) h = (h ^ (uint8_t)*p) * 16777619u;
    const float s = 0.62f, v = 0.72f;
    const float hh = ((float)(h % 360u) / 360.f) * 6.f;
    const int i = (int)hh; const float f = hh - (float)i;
    const float p0 = v * (1.f - s), q = v * (1.f - f * s), t = v * (1.f - (1.f - f) * s);
    float r, g, b;
    switch (i % 6) {
    case 0: r = v; g = t; b = p0; break;
    case 1: r = q; g = v; b = p0; break;
    case 2: r = p0; g = v; b = t; break;
    case 3: r = p0; g = q; b = v; break;
    case 4: r = t; g = p0; b = v; break;
    default: r = v; g = p0; b = q; break;
    }
    R = (int)(r * 255.f); G = (int)(g * 255.f); B = (int)(b * 255.f);
}

bool g_showing = false;

class RadioModule final : public IModule {
public:
    const char* name() const override { return "Radio"; }

    void update(Ctx& c) override {
        drawNow_ = false;
        const GameState& s = *c.s;
        if (!s.ped || !nat::entityExists(s.ped)) return;
        const float dt = fminf(0.1f, c.dt), t = c.time;
        clock_ = t;
        if (blurOffAt_ > 0.f && t >= blurOffAt_) { nat::disableScreenBlurFade(); blurOffAt_ = 0.f; }

        const int veh = s.inVehicle ? s.vehicle : 0;
        nat::hideHudComponent(16);
        if (!(veh && nat::entityExists(veh) && nat::vehicleRadioEnabled())) {
            if (open_ || blur_) reset();
            lastStation_ = -2;
            g_showing = false;
            return;
        }
        int n = nat::numUnlockedStations(); if (n < 1) n = 1;
        int cur = nat::playerRadioStationIndex();
        bool off = (cur < 0) || (cur >= n);
        const int slots = n + 1;                 // + "radio off"
        nat::disableControl(0, 85); nat::disableControl(0, 81); nat::disableControl(0, 82);
        const bool held = nat::controlPressedDisabled(0, 85);

        if (cur != seen_) {
            if (seen_ != -2) { prev_ = seen_; changedAt_ = t; }
            seen_ = cur;
        }
        if (held && !open_) {
            open_ = true; closing_ = false; openedAt_ = t;
            base_ = ((t - changedAt_) < 0.35f && prev_ != -2) ? prev_ : cur;
            selected_ = (base_ >= 0 && base_ < n) ? base_ : n;
            if (base_ != cur) { restore(veh, base_, n); cur = base_; off = (cur < 0) || (cur >= n); seen_ = cur; }
        }
        if (open_ && !held && (t - openedAt_) < 0.4f && cur != base_ && (t - changedAt_) < 0.4f) {
            restore(veh, base_, n); cur = base_; off = (cur < 0) || (cur >= n); seen_ = cur;
        }
        if (open_) {
            if (cur != base_ && selected_ == ((base_ >= 0 && base_ < n) ? base_ : n)) {
                restore(veh, base_, n); cur = base_; off = (cur < 0) || (cur >= n); seen_ = cur;
            }
            static const int kOff[14] = { 14,15,205,206,99,100,16,17,262,261,174,175,1,2 };
            for (int k : kOff) nat::disableControl(0, k);
            if (!blur_ && (t - openedAt_) > 0.15f) { nat::screenBlurFadeIn(220.f); blur_ = true; blurStart_ = t; blurOffAt_ = 0.f; }

            const bool pad = s.gamepad;
            const float sx = pad ? nat::controlNormalDisabled(0, 1) : 0.f;
            const int dir = sx > 0.6f ? 1 : (sx < -0.6f ? -1 : 0);
            const bool right = dir == 1 && latch_ != 1, left = dir == -1 && latch_ != -1;
            latch_ = dir;
            const bool next = !pad ? (jp(14) || jp(99) || jp(16)) : (jp(206) || jp(175) || right);
            const bool prev = !pad ? (jp(15) || jp(100) || jp(17)) : (jp(205) || jp(174) || left);
            if (next) selected_ = (selected_ + 1) % slots;
            if (prev) selected_ = (selected_ + slots - 1) % slots;

            if (!held) {
                if (selected_ == n) { if (!off) nat::setVehRadioStation(veh, "OFF"); }
                else if (off || selected_ != cur) tune(veh, selected_);
                open_ = false; closing_ = true; blurOff(t); showUntil_ = 0.f; quietUntil_ = t + 1.f;
            }
        }
        if (cur != lastStation_) {
            if (lastStation_ != -2 && t >= quietUntil_) showUntil_ = fmaxf(showUntil_, t + 2.5f);
            lastStation_ = cur;
        }
        const bool visible = open_ || t < showUntil_;
        if (c.cfg->animations) alpha_ = visible ? fminf(1.f, alpha_ + dt / 0.22f) : fmaxf(0.f, alpha_ - dt / 0.2f);
        else alpha_ = visible ? 1.f : 0.f;
        g_showing = alpha_ > 0.f;
        if (alpha_ <= 0.f) { closing_ = false; return; }
        dCount_ = n; dCurrent_ = cur; dOff_ = off;
        dShown_ = (open_ || closing_) ? selected_ : (off ? n : cur);
        drawNow_ = s.hudAllowed() && !s.faded;
    }

    void draw(Ctx& c) override {
        if (!drawNow_) return;
        const float a = c.alpha(easeApply(Ease::OutCubic, clamp01(alpha_)));
        if (!c.fade(a)) return;
        Gfx& g = *c.g;
        const float u = g.L.unit(), inv = 1.f / g.L.uiScale;
        if (open_ || closing_) g.rectN(0.f, 0.f, 1.f, 1.f, 6, 8, 12, (int)(110.f * a));
        const float cx = (float)g.L.width / 2.f, cy = g.L.marginY() + 90.f * u;
        const int n = dCount_, slots = n + 1, shown = dShown_;
        for (int k = -2; k <= 2; ++k) {
            const int idx = (((shown + k) % slots) + slots) % slots;
            const bool sel = k == 0;
            char id[40]; stationId(idx, n, id, sizeof id);
            tile(g, id, cx + ((float)k * 124.f) * u, cy, (sel ? 116.f : 108.f) * u, sel, a * (sel ? 1.f : 0.78f), u);
        }
        const float by = cy + 90.f * u, bw = 200.f * u, th = fmaxf(1.f, 3.f * u), kw = 12.f * u;
        g.rect(A_PX, cx - bw / 2.f, by - 2.f * u, bw, th, 200, 200, 205, (int)(120.f * a));
        const float frac = slots > 1 ? (float)shown / (float)(slots - 1) : 0.f;
        g.rect(A_PX, (cx - bw / 2.f) + (bw - kw) * frac, by - 3.f * u, kw, fmaxf(2.f, 5.f * u), 244, 245, 247, (int)(240.f * a));
        char nm[64];
        if (shown != n) { char id[40]; stationId(shown, n, id, sizeof id); stationName(id, nm, sizeof nm); }
        else snprintf(nm, sizeof nm, "RADIO OFF");
        upperz(nm, nm);
        label(g, nm, cx, by + 18.f * u, 40.f * inv, 244, 245, 247, 240.f * a);
        if (!dOff_ && shown == dCurrent_) {
            const int tid = nat::audibleMusicTrackTextId();
            if (tid > 0) {
                char k1[24], k2[24], t1[64], t2[64];
                snprintf(k1, sizeof k1, "%dS", tid); snprintf(k2, sizeof k2, "%dA", tid);
                const char* s1 = nat::labelText(k1); const char* s2 = nat::labelText(k2);
                if (s1 && *s1 && strcmp(s1, "NULL")) { upperz(t1, s1); label(g, t1, cx, by + 60.f * u, 30.f * inv, 244, 245, 247, 240.f * a); }
                if (s2 && *s2 && strcmp(s2, "NULL")) { upperz(t2, s2); label(g, t2, cx, by + 92.f * u, 30.f * inv, 163, 168, 178, 220.f * a); }
            }
        }
    }

    void dispose(Ctx&) override {
        reset();
        if (blurOffAt_ > 0.f) { nat::disableScreenBlurFade(); blurOffAt_ = 0.f; }
        g_showing = false;
    }

private:
    bool open_ = false, blur_ = false, closing_ = false, drawNow_ = false, dOff_ = false;
    float showUntil_ = 0.f, quietUntil_ = 0.f, alpha_ = 0.f, clock_ = 0.f, openedAt_ = 0.f, blurStart_ = 0.f, blurOffAt_ = 0.f, changedAt_ = -10.f;
    int selected_ = -1, lastStation_ = -2, seen_ = -2, prev_ = -2, base_ = -2, latch_ = 0, dCount_ = 0, dShown_ = 0, dCurrent_ = 0;

    static bool jp(int ctrl) { return nat::controlJustPressedDisabled(0, ctrl); }

    void reset() { blurOff(clock_); open_ = false; closing_ = false; alpha_ = 0.f; }
    void blurOff(float t) {
        if (!blur_) return;
        nat::screenBlurFadeOut(150.f);
        if (t - blurStart_ < 0.6f) nat::disableScreenBlurFade(); else blurOffAt_ = t + 0.35f;
        blur_ = false;
    }
    static void tune(int veh, int idx) {
        const char* nm = nat::radioStationName(idx);
        if (!nm || !*nm) return;
        nat::setVehRadioStation(veh, nm);
        nat::setRadioToStationName(nm);
    }
    static void restore(int veh, int idx, int n) {
        if (idx < 0 || idx >= n) { nat::setVehRadioStation(veh, "OFF"); return; }
        tune(veh, idx);
    }
    static void stationId(int idx, int n, char* out, size_t sz) {
        const char* nm = idx < n ? nat::radioStationName(idx) : "OFF";
        snprintf(out, sz, "%s", (nm && *nm) ? nm : (idx < n ? "" : "OFF"));
    }
    static void stationName(const char* id, char* out, size_t sz) {
        if (!id || !*id) { out[0] = 0; return; }
        const char* t = nat::labelText(id);
        if (!t || !*t || !strcmp(t, "NULL")) snprintf(out, sz, "%s", id); else snprintf(out, sz, "%s", t);
    }
    static void label(Gfx& g, const char* s, float x, float y, float sz, int r, int gg, int b, float a) {
        g.text(s, A_PX, T_CENTER, x, y, sz, 4, r, gg, b, (int)a, false, true);
    }
    void tile(Gfx& g, const char* id, float cxp, float cyp, float size, bool sel, float a, float u) {
        const float x0 = floorf(cxp - size / 2.f + 0.5f), y0 = floorf(cyp - size / 2.f + 0.5f);
        size = floorf(size + 0.5f);
        int R, G, B; stationColour(id, R, G, B);
        char low[48], tex[64]; snprintf(low, sizeof low, "%s", id);
        for (char* p = low; *p; ++p) if (*p >= 'A' && *p <= 'Z') *p = (char)(*p + 32);
        snprintf(tex, sizeof tex, "fl_radio_%s", low);
        const float bd = fmaxf(2.f, floorf(3.f * u + 0.5f));
        if (g.packHas(tex)) {
            const bool hasTile = g.packHas("fl_tile");
            if (sel) {
                if (hasTile) g.sprite("fl_tile", A_PX, x0 - bd, y0 - bd, size + 2.f * bd, size + 2.f * bd, 255, 255, 255, (int)(255.f * a));
                else g.roundFill(A_PX, x0 - bd, y0 - bd, size + 2.f * bd, size + 2.f * bd, 10.f + bd / u, 255, 255, 255, (int)(255.f * a));
            }
            if (hasTile) g.sprite("fl_tile", A_PX, x0, y0, size, size, R, G, B, (int)(255.f * a));
            else g.roundFill(A_PX, x0, y0, size, size, 10.f, R, G, B, (int)(255.f * a));
            const float ic = size * 0.9f;
            g.sprite(tex, A_PX, floorf(cxp - ic / 2.f + 0.5f), floorf(cyp - ic / 2.f + 0.5f), ic, ic, 255, 255, 255, (int)(255.f * a));
            return;
        }
        g.rect(A_PX, x0, y0, size, size, R, G, B, (int)(255.f * a));
        char nm[64]; stationName(id, nm, sizeof nm); upperz(nm, nm);
        char l1[64], l2[64] = ""; snprintf(l1, sizeof l1, "%s", nm);
        char* sp = strchr(nm + strlen(nm) / 2, ' ');
        if (sp) { *sp = 0; snprintf(l1, sizeof l1, "%s", nm); snprintf(l2, sizeof l2, "%s", sp + 1); }
        const float ts = ((size / u) * 0.22f) / g.L.uiScale;
        label(g, l1, cxp, cyp - ((l2[0] ? ts * 1.05f : ts * 0.55f) * u) * g.L.uiScale, ts, 255, 255, 255, 255.f * a);
        if (l2[0]) label(g, l2, cxp, cyp - ((ts * 0.05f) * u) * g.L.uiScale, ts, 255, 255, 255, 255.f * a);
        if (sel) {
            g.rect(A_PX, x0 - bd, y0 - bd, size + 2.f * bd, bd, 255, 255, 255, (int)(255.f * a));
            g.rect(A_PX, x0 - bd, y0 + size, size + 2.f * bd, bd, 255, 255, 255, (int)(255.f * a));
            g.rect(A_PX, x0 - bd, y0, bd, size, 255, 255, 255, (int)(255.f * a));
            g.rect(A_PX, x0 + size, y0, bd, size, 255, 255, 255, (int)(255.f * a));
        }
    }
};

RadioModule g_radio;

} // namespace

IModule* modRadio() { return &g_radio; }
bool radioShowing() { return g_showing; }

} // namespace vi
