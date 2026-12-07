#include "script.h"
#include "modules.h"
#include "nat.h"
#include <chrono>

namespace vi {
namespace {

Config        g_cfg;
Gfx           g_gfx;
GameState     g_state;
NotificationQueue g_notify;
Ctx           g_ctx;
char          g_iniPath[300] = "";
bool          g_loaded = false, g_ready = false, g_packChecked = false;
bool          g_overlay = false, g_reloadRequested = false;
bool          g_dead[M_COUNT + 1] = {};
int           g_failures[M_COUNT + 1] = {};
float         g_last = 0.f;
std::chrono::steady_clock::time_point g_t0;

struct Entry { IModule* mod; int id; };      // id == M_COUNT: always on (notifications host)
Entry g_mods[16]; int g_nMods = 0;

void add(IModule* m, int id) { if (g_nMods < 16) g_mods[g_nMods++] = { m, id }; }

bool enabled(const Entry& e) { return e.id >= M_COUNT || g_cfg.module[e.id]; }

void guard(Entry& e, bool doUpdate) {
    if (g_dead[e.id]) return;
    // SEH is not available in portable C++17; modules are written not to throw. The counter protects
    // against modules that report failure through the hooks below.
    if (doUpdate) e.mod->update(g_ctx); else e.mod->draw(g_ctx);
}

void hideOriginalHud() {
    const bool* m = g_cfg.module;
    if (m[M_WANTED]) hideHud(1);
    if (m[M_AMMO]) { hideHud(2); hideHud(20); }
    if (m[M_MONEY]) { hideHud(3); hideHud(4); hideHud(13); }
    if (m[M_HUD]) { hideHud(6); hideHud(7); hideHud(9); hideHud(8); }
    if (m[M_WHEEL]) { hideHud(19); hideHud(20); }
    if (m[M_MINIMAP]) {
        if (m[M_HUD] && minimapBarsGate()) minimapKeepBarsHidden();
    }
}

void applyConfig() {
    g_gfx.init(g_cfg.rectBudget, g_cfg.textPxPerScale);
    g_gfx.debugBoxes = g_cfg.showBoxes;
    g_notify.enabled = g_cfg.module[M_NOTIFY];
}

void drawOverlay() {
    Gfx& g = g_gfx;
    const char* names[M_COUNT] = { "HUD","Money","WeaponWheel","Minimap","WantedLevel","Ammunition","Notifications",
                                   "Interaction","Vehicle","Navigation","Fuel","Radio" };
    g.rect(A_C, 0.f, 0.f, 520.f, 470.f, 10, 10, 14, 215);
    g.text("VICE INTERFACE  (read-only overlay)", A_C, T_CENTER, 0.f, -220.f, 26.f, 4, 244, 245, 247, 255, true, false);
    float y = -180.f;
    for (int i = 0; i < M_COUNT; ++i) {
        char b[64]; fmt(b, "%s : %s", names[i], g_cfg.module[i] ? "ON" : "off");
        g.text(b, A_C, T_LEFT, -230.f, y, 20.f, 4, g_cfg.module[i] ? 130 : 163, g_cfg.module[i] ? 226 : 168, g_cfg.module[i] ? 150 : 178, 255, false, false);
        y += 24.f;
    }
    char s[96];
    fmt(s, "draw commands: %d / %d (peak %d, dropped %d)", g.rectCount, g.maxRects, g.peakRects, g.dropped);
    g.text(s, A_C, T_LEFT, -230.f, y + 8.f, 18.f, 4, 244, 245, 247, 255, false, false);
    fmt(s, "pack: %s  |  %dx%d", g.packReady() ? "vivisionhud loaded" : "NOT loaded", g.L.width, g.L.height);
    g.text(s, A_C, T_LEFT, -230.f, y + 32.f, 18.f, 4, 244, 245, 247, 255, false, false);
    g.text("Edit ViceInterface.ini, then press ENTER here to reload it.", A_C, T_LEFT, -230.f, y + 64.f, 18.f, 4, 163, 168, 178, 255, false, false);
}

} // namespace

void scriptInit(HMODULE self) {
    char path[300] = "";
    GetModuleFileNameA(self, path, (DWORD)sizeof path);
    char* slash = strrchr(path, '\\'); if (!slash) slash = strrchr(path, '/');
    if (slash) *(slash + 1) = 0; else path[0] = 0;
    configSetDir(path);
    fmt(g_iniPath, "%sViceInterface.ini", path);
    configLoad(g_cfg, g_iniPath);
    g_loaded = true;
    srand((unsigned)GetTickCount());
}

void scriptTick() {
    static bool started = false;
    if (!g_loaded || !g_cfg.enabled) return;
    if (!started) {
        started = true;
        g_t0 = std::chrono::steady_clock::now();
        g_gfx.init(g_cfg.rectBudget, g_cfg.textPxPerScale);
        applyConfig();
        g_ctx.cfg = &g_cfg; g_ctx.g = &g_gfx; g_ctx.s = &g_state; g_ctx.notify = &g_notify;
        // update order == original ModScript order
        add(modMinimap(), M_MINIMAP); add(modRadio(), M_RADIO); add(modWheel(), M_WHEEL); add(modWanted(), M_WANTED);
        add(modNavigation(), M_NAVI); add(modVehicle(), M_VEHICLE); add(modFuel(), M_FUEL); add(modHud(), M_HUD);
        add(modMoney(), M_MONEY); add(modInteraction(), M_INTERACT); add(modAmmo(), M_AMMO);
        struct NotifyMod : IModule {
            const char* name() const override { return "Notifications"; }
            void update(Ctx& c) override { c.notify->update(c.dt); }
            void draw(Ctx& c) override { c.notify->draw(*c.g, c); }
        };
        static NotifyMod nm;
        add(&nm, M_COUNT);
        for (int i = 0; i < g_nMods; ++i) g_mods[i].mod->init(g_ctx);
    }
    if (g_reloadRequested) {
        g_reloadRequested = false;
        configLoad(g_cfg, g_iniPath);
        applyConfig();
    }

    const float now = std::chrono::duration<float>(std::chrono::steady_clock::now() - g_t0).count();
    g_ctx.dt = fminf(0.1f, now - g_last); if (g_ctx.dt < 0.f) g_ctx.dt = 0.f;
    g_last = now; g_ctx.time = now;

    hideOriginalHud();
    if (!g_ready) { g_ready = nat::hudReady() || now > 5.f; if (!g_ready) return; }

    g_gfx.beginFrame(g_cfg.uiScale, g_cfg.respectSafeZone);
    if (!g_packChecked && g_gfx.packReady()) {
        g_packChecked = true;
        // without the pack the fallbacks need many more rect strips
        if (!(g_gfx.packHas("fl_radar_frame") && g_gfx.packHas("fl_tile") && g_gfx.packHas("fl_radar_filter") && g_gfx.packHas("fl_icon_cash")))
            if (g_gfx.maxRects < 820) g_gfx.maxRects = 820;
    }
    g_state.update(g_ctx.dt, now);
    if (!g_state.ped || !nat::entityExists(g_state.ped)) return;

    for (int i = 0; i < g_nMods; ++i) if (enabled(g_mods[i])) guard(g_mods[i], true);

    if (g_state.hudAllowed() && !g_state.faded) {
        const bool wheel = g_ctx.wheelOpen;
        for (int i = 0; i < g_nMods; ++i) {
            Entry& e = g_mods[i];
            if (!enabled(e)) continue;
            if (wheel && (e.id == M_MINIMAP || e.id == M_HUD || e.id == M_AMMO || e.id == M_INTERACT || e.id == M_NAVI || e.id == M_VEHICLE)) continue;
            guard(e, false);
        }
        if (wheel && g_cfg.module[M_MINIMAP]) nat::displayRadar(false);
    }
    if (g_overlay) drawOverlay();
    if (g_cfg.showCoords) {
        char b[160];
        fmt(b, "X %.1f  Y %.1f  Z %.1f  |  %dx%d  safe %.2f", g_state.pos.x, g_state.pos.y, g_state.pos.z, g_gfx.L.width, g_gfx.L.height, g_gfx.L.safeZone);
        g_gfx.text(b, A_TL, T_LEFT, 12.f, 10.f, 18.f, 4, 255, 255, 255, 255, true, false);
    }
}

void scriptKey(unsigned long vk, bool down) {
    if (!g_loaded || !down) return;
    if ((int)vk == g_cfg.menuKey) g_overlay = !g_overlay;
    else if (g_overlay && vk == 0x0D) g_reloadRequested = true;     // Enter = reload ini
    else if (vk == 89) moneyPing();                                  // Y
    else if (vk == 120 && g_cfg.debug) g_gfx.debugBoxes = !g_gfx.debugBoxes;   // F9
}

void scriptShutdown() {
    for (int i = g_nMods - 1; i >= 0; --i) g_mods[i].mod->dispose(g_ctx);
    nat::setTimeScale(1.f);
    g_gfx.release();
}

} // namespace vi
