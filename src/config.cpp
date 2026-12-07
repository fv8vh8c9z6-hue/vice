#include "config.h"
#include "util.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cctype>

namespace vi {

namespace {
constexpr int kMaxEntries = 160;
constexpr int kMaxFile    = 32 * 1024;     // ini is ~3 KB; hard cap, stack-free static storage
struct Entry { char sec[16]; char key[32]; char val[48]; };
Entry g_ent[kMaxEntries];
int   g_n = 0;
char  g_buf[kMaxFile + 1];
char  g_dir[260] = "";

const char* find(const char* sec, const char* key) {
    for (int i = 0; i < g_n; ++i)
        if (!_stricmp(g_ent[i].sec, sec) && !_stricmp(g_ent[i].key, key)) return g_ent[i].val;
    return nullptr;
}
bool  getBool(const char* s, const char* k, bool d) {
    const char* v = find(s, k); if (!v) return d;
    return !_stricmp(v, "true") || !strcmp(v, "1") || !_stricmp(v, "yes") || !_stricmp(v, "on");
}
int   getInt(const char* s, const char* k, int d) {
    const char* v = find(s, k); if (!v || !*v) return d; return (int)strtol(v, nullptr, 10);
}
float getFloat(const char* s, const char* k, float d) {
    const char* v = find(s, k); if (!v || !*v) return d; return (float)strtod(v, nullptr);   // C locale: '.' decimal
}
const char* getStr(const char* s, const char* k, const char* d) { const char* v = find(s, k); return v ? v : d; }
template <class T> T clampv(T v, T lo, T hi) { return v < lo ? lo : (v > hi ? hi : v); }
void copyStr(char* dst, size_t n, const char* src) { strncpy(dst, src, n - 1); dst[n - 1] = 0; }

void parse(char* p) {
    g_n = 0;
    char sec[16] = "";
    // skip UTF-8 BOM
    if ((unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF) p += 3;
    while (*p) {
        char* line = p;
        while (*p && *p != '\n') ++p;
        if (*p) *p++ = 0;
        while (*line == ' ' || *line == '\t' || *line == '\r') ++line;
        size_t len = strlen(line);
        while (len && (line[len - 1] == '\r' || line[len - 1] == ' ' || line[len - 1] == '\t')) line[--len] = 0;
        if (!len || line[0] == ';' || line[0] == '#') continue;
        if (line[0] == '[') {
            char* e = strchr(line, ']');
            if (e) { *e = 0; copyStr(sec, sizeof sec, line + 1); }
            continue;
        }
        char* eq = strchr(line, '=');
        if (!eq || g_n >= kMaxEntries) continue;
        *eq = 0;
        char* k = line; size_t kl = strlen(k);
        while (kl && (k[kl - 1] == ' ' || k[kl - 1] == '\t')) k[--kl] = 0;
        char* v = eq + 1; while (*v == ' ' || *v == '\t') ++v;
        Entry& e = g_ent[g_n++];
        copyStr(e.sec, sizeof e.sec, sec); copyStr(e.key, sizeof e.key, k); copyStr(e.val, sizeof e.val, v);
    }
}

struct KeyName { const char* n; int vk; };
const KeyName kKeys[] = {
    {"Up",0x26},{"Down",0x28},{"Left",0x25},{"Right",0x27},{"Home",0x24},{"End",0x23},{"PageUp",0x21},{"PageDown",0x22},
    {"Insert",0x2D},{"Delete",0x2E},{"Tab",0x09},{"Space",0x20},{"Enter",0x0D},{"Back",0x08},{"Escape",0x1B},
    {"Multiply",0x6A},{"Add",0x6B},{"Subtract",0x6D},{"Divide",0x6F},
};
} // namespace

Config::Config() { for (bool& b : module) b = true; }

const char* configDir() { return g_dir; }
void configSetDir(const char* d) { copyStr(g_dir, sizeof g_dir, d); }

int configParseKey(const char* name, int fallback) {
    if (!name || !*name) return fallback;
    for (const KeyName& k : kKeys) if (!_stricmp(k.n, name)) return k.vk;
    if ((name[0] == 'F' || name[0] == 'f') && isdigit((unsigned char)name[1])) {
        int n = atoi(name + 1); if (n >= 1 && n <= 24) return 0x70 + n - 1;
    }
    if (name[1] == 0 && isalnum((unsigned char)name[0])) return toupper((unsigned char)name[0]);   // A-Z, 0-9 == VK
    if (!strncmp(name, "D", 1) && name[1] && !name[2] && isdigit((unsigned char)name[1])) return name[1];
    return fallback;
}

bool configLoad(Config& c, const char* path) {
    c = Config();
    g_n = 0;
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    size_t n = fread(g_buf, 1, kMaxFile, f);
    fclose(f);
    g_buf[n] = 0;
    parse(g_buf);

    c.enabled   = getBool("General", "Enabled", true);
    copyStr(c.language, sizeof c.language, getStr("General", "Language", "en"));
    c.uiScale   = clampv(getFloat("General", "UIScale", 1.0f), 0.5f, 2.0f);
    c.metric    = _stricmp(getStr("General", "Units", "metric"), "imperial") != 0;
    c.speedometer = getBool("General", "Speedometer", false);
    c.wantedSlots = clampv(getInt("General", "WantedStars", 5), 5, 6);

    static const char* names[M_COUNT] = { "HUD","Money","WeaponWheel","Minimap","WantedLevel","Ammunition",
        "Notifications","Interaction","Vehicle","Navigation","Fuel","Radio" };
    for (int i = 0; i < M_COUNT; ++i) c.module[i] = getBool("Modules", names[i], true);

    c.walletCap        = clampv(getInt("Money", "WalletCap", 20000), 100, 100000000);
    c.bankRingMax      = clampv(getInt("Money", "BankRingMax", 100000), 1000, 1000000000);
    c.walletStart      = clampv(getInt("Money", "WalletStart", 1000), 0, 100000000);
    c.bankDepositFrom  = clampv(getInt("Money", "BankDepositFrom", 2500), 1, 100000000);
    c.persistMoney     = getBool("Money", "PersistState", true);

    c.radarFilter      = getBool("Minimap", "RadarFilter", true);
    c.radarFilterOver  = getBool("Minimap", "RadarFilterOver", true);
    c.radarFilterR     = clampv(getInt("Minimap", "RadarFilterR", 214), 0, 255);
    c.radarFilterG     = clampv(getInt("Minimap", "RadarFilterG", 196), 0, 255);
    c.radarFilterB     = clampv(getInt("Minimap", "RadarFilterB", 224), 0, 255);
    c.radarFilterA     = clampv(getInt("Minimap", "RadarFilterAlpha", 64), 0, 255);
    c.radarWarmup      = clampv(getFloat("Minimap", "RadarWarmup", 0.0f), 0.0f, 15.0f);
    c.radarOffsetX     = getFloat("Minimap", "RadarOffsetX", 0.0f);
    c.radarOffsetY     = getFloat("Minimap", "RadarOffsetY", 0.0f);
    c.radarWidth       = getFloat("Minimap", "RadarWidth", 0.0f);
    c.radarHeight      = getFloat("Minimap", "RadarHeight", 0.0f);

    c.animations       = getBool("Rendering", "Animations", true);
    c.respectSafeZone  = getBool("Rendering", "RespectSafeZone", true);
    c.rectBudget       = clampv(getInt("Rendering", "RectBudget", 450), 300, 450);
    c.textPxPerScale   = getFloat("Rendering", "TextPxPerScale", 64.0f); if (c.textPxPerScale < 20.0f) c.textPxPerScale = 20.0f;

    c.naviDistance     = clampv(getFloat("Navigation", "ShowWithin", 150.0f), 30.0f, 1000.0f);

    c.wheelTimeScale   = clampv(getFloat("Input", "WheelTimeScale", 0.2f), 0.05f, 1.0f);
    c.moneyAlwaysVisible = getBool("Input", "MoneyAlwaysVisible", false);
    copyStr(c.gamepadIcons, sizeof c.gamepadIcons, getStr("Input", "GamepadIcons", "Auto"));
    c.menuKey          = configParseKey(getStr("Input", "MenuKey", "F6"), 0x75);
    c.phoneKey         = configParseKey(getStr("Input", "PhoneKey", "Up"), 0x26);

    c.debug            = getBool("Developer", "DebugMode", false);
    c.showBoxes        = getBool("Developer", "ShowBoundingBoxes", false);
    c.showCoords       = getBool("Developer", "ShowCoordinates", false);
    return true;
}

} // namespace vi
