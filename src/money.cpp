// money.cpp - wallet / bank rows (port of Modules.Money.MoneyModule).
// GTA V has one balance; the mod tracks a wallet share and puts the rest into the bank.
#include "modules.h"
#include "nat.h"

namespace vi {
namespace {

constexpr int kPurple[3] = { 170, 112, 245 };
constexpr int kGreen[3]  = { 92, 214, 124 };
constexpr int kNone = (int)0x80000000;

struct Row {
    Tween disp{0.f}, pulse{0.f}, deltaVis{0.f};
    int   delta = 0;
    float deltaTimer = 0.f;
    void change(int d, int newValue) {
        if (d == 0) return;
        disp.go((float)newValue, 0.9f, Ease::OutCubic);
        pulse.set(1.f); pulse.go(0.f, 0.9f, Ease::OutCubic);
        const int sd = (delta > 0) - (delta < 0), sn = (d > 0) - (d < 0);
        delta = (sd != sn) ? d : delta + d;
        deltaTimer = 3.2f;
        deltaVis.set(0.f); deltaVis.go(1.f, 0.25f, Ease::OutCubic);
    }
};

bool g_ping = false;

// "$1,234,567" / "-$1,234"
void formatMoney(char* out, size_t n, int v) {
    char digits[16];
    const long long a = v < 0 ? -(long long)v : (long long)v;
    snprintf(digits, sizeof digits, "%lld", a);
    char tmp[32]; int t = 0;
    const int len = (int)strlen(digits);
    for (int i = 0; i < len; ++i) {
        if (i && ((len - i) % 3) == 0) tmp[t++] = ',';
        tmp[t++] = digits[i];
    }
    tmp[t] = 0;
    snprintf(out, n, "%s%s", v >= 0 ? "$" : "-$", tmp);
}

class MoneyModule final : public IModule {
public:
    const char* name() const override { return "Money"; }

    void init(Ctx&) override {
        char path[300]; fmt(path, "%sViceInterface.state", configDir());
        copyz(statePath_, path);
        if (FILE* f = fopen(statePath_, "rb")) {
            char line[64];
            while (fgets(line, sizeof line, f)) {
                char* eq = strchr(line, '=');
                if (!eq) continue;
                *eq = 0;
                setSaved((int)strtoll(line, nullptr, 10), (int)strtol(eq + 1, nullptr, 10));
            }
            fclose(f);
        }
    }

    void update(Ctx& c) override {
        hideHud(3); hideHud(4); hideHud(13);
        const GameState& s = *c.s;
        const int model = (int)nat::entityModel(s.ped);
        const int total = s.money;
        if (lastTotal_ == kNone || model != lastModel_) { reinit(c, model, total); settle_ = 0.6f; }
        else if (settle_ > 0.f) { settle_ -= c.dt; reinit(c, model, total); }
        else if (total != lastTotal_) apply(c, total - lastTotal_, total);

        c.phoneOut = nat::pedPhoneTask(s.ped) || nat::scriptThreadCount(phoneScript()) > 0;
        if (g_ping) { g_ping = false; if (!c.phoneOut) timer_ = 6.f; }
        const bool zHeld = !c.phoneOut && s.gamepad && nat::controlPressed(0, 20);
        if (c.phoneOut && timer_ > 0.3f) timer_ = 0.3f;
        if (c.wheelOpen || radioShowing()) {
            nat::disableControl(0, 19); nat::disableControl(0, 166); nat::disableControl(0, 167);
            nat::disableControl(0, 168); nat::disableControl(0, 169);
        }
        timer_ -= c.dt;
        const bool a = (timer_ > 0.f) || zHeld || c.cfg->moneyAlwaysVisible;
        bool show;
        if (a && s.wanted == 0) show = true;
        else show = c.wheelOpen ? true : fuelAtStation();
        vis_.go(show ? 1.f : 0.f, show ? 0.2f : 0.4f, Ease::OutCubic);
        vis_.update(c.dt);
        c.moneyH = 96.f * vis_.value;

        Row* rows[2] = { &bank_, &wallet_ };
        for (Row* r : rows) {
            r->disp.update(c.dt); r->pulse.update(c.dt); r->deltaVis.update(c.dt);
            r->deltaTimer -= c.dt;
            if (r->deltaTimer <= 0.f && r->deltaVis.to > 0.f) r->deltaVis.go(0.f, 0.4f, Ease::InCubic);
        }
        if (dirty_) { saveTimer_ -= c.dt; if (saveTimer_ <= 0.f) save(c); }
    }

    void draw(Ctx& c) override {
        const float a = c.alpha(vis_.value);
        if (!c.fade(a)) return;
        const float y = c.clusterBottom;
        drawRow(c, bank_, y, a, true);
        drawRow(c, wallet_, y + 44.f, a, false);
    }

    void dispose(Ctx& c) override { if (lastTotal_ != kNone) { dirty_ = true; save(c); } }

private:
    Row bank_, wallet_;
    Tween vis_{0.f};
    int   wallet = 0, bank = 0, lastTotal_ = kNone, lastModel_ = 0;
    float settle_ = 0.f, timer_ = 0.f, saveTimer_ = 0.f;
    bool  dirty_ = false;
    char  statePath_[300] = "";
    int   savedModel_[8]; int savedVal_[8]; int nSaved_ = 0;

    static uint32_t phoneScript() { static const uint32_t h = joaat("cellphone_flashhand"); return h; }

    bool getSaved(int m, int& v) const { for (int i = 0; i < nSaved_; ++i) if (savedModel_[i] == m) { v = savedVal_[i]; return true; } return false; }
    void setSaved(int m, int v) {
        for (int i = 0; i < nSaved_; ++i) if (savedModel_[i] == m) { savedVal_[i] = v; return; }
        if (nSaved_ < 8) { savedModel_[nSaved_] = m; savedVal_[nSaved_] = v; ++nSaved_; }
    }

    void reinit(Ctx& c, int model, int total) {
        int v;
        if (!getSaved(model, v)) v = c.cfg->walletStart;
        int w = v < total ? v : total; if (w > c.cfg->walletCap) w = c.cfg->walletCap; if (w < 0) w = 0;
        wallet = w; bank = total - wallet;
        wallet_.disp.set((float)wallet); bank_.disp.set((float)bank);
        lastTotal_ = total; lastModel_ = model;
    }

    void apply(Ctx& c, int delta, int total) {
        const int w0 = wallet, b0 = bank;
        if (delta > 0) {
            if (delta < c.cfg->bankDepositFrom) { wallet += delta; if (wallet > c.cfg->walletCap) wallet = c.cfg->walletCap; }
        } else {
            const int spend = -delta; wallet -= (wallet < spend ? wallet : spend);
        }
        if (wallet > total) wallet = total;
        bank = total - wallet;
        wallet_.change(wallet - w0, wallet);
        bank_.change(bank - b0, bank);
        lastTotal_ = total; dirty_ = true; timer_ = 5.f; saveTimer_ = 3.f;
    }

    void save(Ctx& c) {
        if (!dirty_ || !c.cfg->persistMoney || !statePath_[0]) { dirty_ = false; return; }
        setSaved(lastModel_, wallet);
        if (FILE* f = fopen(statePath_, "wb")) {          // plain overwrite, no temp file / rename
            for (int i = 0; i < nSaved_; ++i) fprintf(f, "%d=%d\n", savedModel_[i], savedVal_[i]);
            fclose(f);
        }
        dirty_ = false;
    }

    void drawRow(Ctx& c, Row& r, float y, float a, bool isBank) {
        Gfx& g = *c.g;
        const int* col = isBank ? kPurple : kGreen;
        g.disc(A_TR, 33.5f, y, 39.f, 16, 17, 20, (int)(217.f * a));
        if (r.pulse.value > 0.01f) g.disc(A_TR, 33.5f, y, 39.f, col[0], col[1], col[2], (int)(60.f * r.pulse.value * a));
        const float v = r.disp.value > 0.f ? r.disp.value : 0.f;
        const float frac = fminf(1.f, v / (float)(isBank ? c.cfg->bankRingMax : c.cfg->walletCap));
        const int step = v < 1.f ? 0 : (int)fmaxf(1.f, floorf(frac * 36.f + 0.5f));
        if (step > 0) {
            char nm[16]; fmt(nm, "ring_%02d", step);
            g.icon(nm, A_TR, 33.5f, y, 39.f, 39.f, col[0], col[1], col[2], (int)(255.f * a));
        }
        const int al = (int)(255.f * a);
        const char* ic = isBank ? "fl_icon_buck" : "fl_icon_cash";
        if (!g.sprite(ic, A_TR, 53.f - 10.14f, y + 9.36f, 20.28f, 20.28f, 255, 255, 255, al) &&
            !g.png(isBank ? "BuckMe_Icon" : "Cash_Icon", A_TR, 53.f - 10.14f, y + 9.36f, 20.28f, 20.28f, 255, 255, 255, al))
            g.text(isBank ? "B" : "$", A_TR, T_RIGHT, 53.f - 6.f, y + 7.f, 22.f, 4, 255, 255, 255, al, true, false);
        char money[24]; formatMoney(money, sizeof money, (int)floorf(r.disp.value + 0.5f));
        const float tx = 83.5f;
        g.text(money, A_TR, T_RIGHT, tx, y + 19.5f - 17.152f, 32.f, 7, 244, 245, 247, al, true, true);
        const float da = c.alpha(r.deltaVis.value);
        if (c.fade(da) && r.delta != 0) {
            const bool pos = r.delta > 0;
            char d[24], m2[24];
            formatMoney(m2, sizeof m2, r.delta < 0 ? -r.delta : r.delta);
            fmt(d, "%s%s", pos ? "+" : "-", m2);
            const float tw = g.textWidth(money, 32.f, 7);
            const float slide = (1.f - r.deltaVis.value) * 14.f;
            g.text(d, A_TR, T_RIGHT, tx + tw + 20.f - slide, y + 7.f, 25.f, 4,
                   pos ? 130 : 240, pos ? 226 : 100, pos ? 150 : 100, (int)(240.f * da), true, false);
        }
    }
};

MoneyModule g_money;

} // namespace

IModule* modMoney() { return &g_money; }
void moneyPing() { g_ping = true; }

} // namespace vi
