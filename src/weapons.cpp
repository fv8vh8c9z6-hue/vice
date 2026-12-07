// weapons.cpp - weapon wheel, ammo readout, weapon catalogue and icon lookup
// (port of WeaponWheelModule, AmmoModule, WeaponCatalog, NativeWeaponIcons, WeaponBounds).
#include "modules.h"
#include "nat.h"

namespace vi {
namespace {

// ------------------------------------------------------------------ catalogue
struct WeaponDef { const char* key; const char* display; uint32_t hash; };
// key = game name without the WEAPON_ prefix. hash = joaat("WEAPON_" + key), computed once at startup.
WeaponDef kWeapons[] = {
 {"DAGGER","Antique Cavalry Dagger",0},{"BAT","Baseball Bat",0},{"BOTTLE","Broken Bottle",0},{"CROWBAR","Crowbar",0},
 {"FLASHLIGHT","Flashlight",0},{"GOLFCLUB","Golf Club",0},{"HAMMER","Hammer",0},{"HATCHET","Hatchet",0},
 {"KNUCKLE","Knuckle Duster",0},{"KNIFE","Knife",0},{"MACHETE","Machete",0},{"SWITCHBLADE","Switchblade",0},
 {"NIGHTSTICK","Nightstick",0},{"WRENCH","Pipe Wrench",0},{"BATTLEAXE","Battle Axe",0},{"POOLCUE","Pool Cue",0},
 {"STONE_HATCHET","Stone Hatchet",0},
 {"PISTOL","Pistol",0},{"PISTOL_MK2","Pistol Mk II",0},{"COMBATPISTOL","Combat Pistol",0},{"APPISTOL","AP Pistol",0},
 {"STUNGUN","Stun Gun",0},{"PISTOL50","Pistol .50",0},{"SNSPISTOL","SNS Pistol",0},{"SNSPISTOL_MK2","SNS Pistol Mk II",0},
 {"HEAVYPISTOL","Heavy Pistol",0},{"VINTAGEPISTOL","Vintage Pistol",0},{"FLAREGUN","Flare Gun",0},
 {"MARKSMANPISTOL","Marksman Pistol",0},{"REVOLVER","Heavy Revolver",0},{"REVOLVER_MK2","Heavy Revolver Mk II",0},
 {"DOUBLEACTION","Double Action Revolver",0},{"RAYPISTOL","Up-n-Atomizer",0},{"CERAMICPISTOL","Ceramic Pistol",0},
 {"NAVYREVOLVER","Navy Revolver",0},{"GADGETPISTOL","Perico Pistol",0},
 {"MICROSMG","Micro SMG",0},{"SMG","SMG",0},{"SMG_MK2","SMG Mk II",0},{"ASSAULTSMG","Assault SMG",0},
 {"COMBATPDW","Combat PDW",0},{"MACHINEPISTOL","Machine Pistol",0},{"MINISMG","Mini SMG",0},{"RAYCARBINE","Unholy Hellbringer",0},
 {"PUMPSHOTGUN","Pump Shotgun",0},{"PUMPSHOTGUN_MK2","Pump Shotgun Mk II",0},{"SAWNOFFSHOTGUN","Sawed-Off Shotgun",0},
 {"ASSAULTSHOTGUN","Assault Shotgun",0},{"BULLPUPSHOTGUN","Bullpup Shotgun",0},{"MUSKET","Musket",0},
 {"HEAVYSHOTGUN","Heavy Shotgun",0},{"DBSHOTGUN","Double Barrel Shotgun",0},{"AUTOSHOTGUN","Sweeper Shotgun",0},
 {"COMBATSHOTGUN","Combat Shotgun",0},
 {"ASSAULTRIFLE","Assault Rifle",0},{"ASSAULTRIFLE_MK2","Assault Rifle Mk II",0},{"CARBINERIFLE","Carbine Rifle",0},
 {"CARBINERIFLE_MK2","Carbine Rifle Mk II",0},{"ADVANCEDRIFLE","Advanced Rifle",0},{"SPECIALCARBINE","Special Carbine",0},
 {"SPECIALCARBINE_MK2","Special Carbine Mk II",0},{"BULLPUPRIFLE","Bullpup Rifle",0},{"BULLPUPRIFLE_MK2","Bullpup Rifle Mk II",0},
 {"COMPACTRIFLE","Compact Rifle",0},{"MILITARYRIFLE","Military Rifle",0},{"HEAVYRIFLE","Heavy Rifle",0},
 {"TACTICALRIFLE","Service Carbine",0},{"MG","MG",0},{"COMBATMG","Combat MG",0},{"COMBATMG_MK2","Combat MG Mk II",0},
 {"GUSENBERG","Gusenberg Sweeper",0},
 {"SNIPERRIFLE","Sniper Rifle",0},{"HEAVYSNIPER","Heavy Sniper",0},{"HEAVYSNIPER_MK2","Heavy Sniper Mk II",0},
 {"MARKSMANRIFLE","Marksman Rifle",0},{"MARKSMANRIFLE_MK2","Marksman Rifle Mk II",0},{"PRECISIONRIFLE","Precision Rifle",0},
 {"RPG","RPG",0},{"GRENADELAUNCHER","Grenade Launcher",0},{"GRENADELAUNCHER_SMOKE","Smoke Grenade Launcher",0},
 {"MINIGUN","Minigun",0},{"FIREWORK","Firework Launcher",0},{"RAILGUN","Railgun",0},{"HOMINGLAUNCHER","Homing Launcher",0},
 {"COMPACTLAUNCHER","Compact Grenade Launcher",0},{"RAYMINIGUN","Widowmaker",0},{"EMPLAUNCHER","Compact EMP Launcher",0},
 {"GRENADE","Grenade",0},{"BZGAS","BZ Gas",0},{"MOLOTOV","Molotov",0},{"STICKYBOMB","Sticky Bomb",0},
 {"PROXMINE","Proximity Mine",0},{"SNOWBALL","Snowball",0},{"PIPEBOMB","Pipe Bomb",0},{"BALL","Ball",0},
 {"SMOKEGRENADE","Tear Gas",0},{"FLARE","Flare",0},{"PETROLCAN","Jerry Can",0},{"FIREEXTINGUISHER","Fire Extinguisher",0},
 {"HAZARDCAN","Hazardous Jerry Can",0},{"FERTILIZERCAN","Fertilizer Can",0},{"PARACHUTE","Parachute",0},
};
constexpr int kNumWeapons = (int)(sizeof(kWeapons) / sizeof(kWeapons[0]));
bool g_hashed = false;
void hashWeapons() {
    if (g_hashed) return;
    for (WeaponDef& w : kWeapons) { char n[48]; snprintf(n, sizeof n, "WEAPON_%s", w.key); w.hash = joaat(n); }
    g_hashed = true;
}
const WeaponDef* defOf(uint32_t h) { for (const WeaponDef& w : kWeapons) if (w.hash == h) return &w; return nullptr; }

// Category (1 melee, 2 handgun, 3 SMG, 4 rifle/MG, 5 shotgun, 6 sniper, 7 heavy, 8 thrown) from the weapon group
int categoryOf(uint32_t hash) {
    static struct { uint32_t h; int cat; } cache[128]; static int used = 0;
    for (int i = 0; i < used; ++i) if (cache[i].h == hash) return cache[i].cat;
    if (hash == kWeaponUnarmed) return 0;
    const uint32_t grp = nat::weaponGroup(hash);
    int cat;
    switch ((int32_t)grp) {
    case -728555052: cat = 1; break;
    case 416676503: case 690389602: cat = 2; break;
    case -957766203: cat = 3; break;
    case 970310034: case 1159398588: cat = 4; break;
    case 860033945: cat = 5; break;
    case -1212426201: cat = 6; break;
    case -1569042529: cat = 7; break;
    default: cat = 8; break;
    }
    if (used < 128) { cache[used].h = hash; cache[used].cat = cat; ++used; }
    return cat;
}
int slotOf(uint32_t hash) {
    if (hash == kWeaponUnarmed) return 6;
    switch (categoryOf(hash)) {
    case 1: return 6; case 2: return 0; case 3: return 1; case 4: return 2;
    case 5: return 7; case 6: return 3; case 7: return 4; case 8: return 5; default: return 4;
    }
}

// ------------------------------------------------------------------ icon lookup
struct Box { const char* name; float b[4]; };
const Box kBounds[] = {
{"rocket", {0.063f, 0.211f, 0.969f, 0.828f}},
{"w_am_digiscanner", {0.059f, 0.102f, 0.961f, 0.891f}},
{"w_am_fire_exting", {0.184f, 0.125f, 0.852f, 0.906f}},
{"w_am_jerrycan", {0.313f, 0.016f, 0.656f, 0.961f}},
{"w_am_loudhailer", {0.191f, 0.016f, 0.781f, 0.977f}},
{"w_am_parachute", {0.305f, 0.008f, 0.664f, 0.977f}},
{"w_ar_advancedrifle", {0.012f, 0.211f, 0.758f, 0.695f}},
{"w_ar_advancedrifle_flash", {0.570f, 0.305f, 0.715f, 0.391f}},
{"w_ar_advancedrifle_mag1", {0.199f, 0.516f, 0.289f, 0.758f}},
{"w_ar_advancedrifle_mag2", {0.199f, 0.516f, 0.301f, 0.891f}},
{"w_ar_advancedrifle_scopemedium", {0.367f, 0.117f, 0.500f, 0.281f}},
{"w_ar_advancedrifle_silhouette_overlay", {0.012f, 0.211f, 0.758f, 0.695f}},
{"w_ar_advancedrifle_supp", {0.715f, 0.336f, 0.988f, 0.453f}},
{"w_ar_assaultrifle", {0.012f, 0.273f, 0.813f, 0.602f}},
{"w_ar_assaultrifle_flash", {0.531f, 0.344f, 0.637f, 0.406f}},
{"w_ar_assaultrifle_grip", {0.469f, 0.422f, 0.590f, 0.523f}},
{"w_ar_assaultrifle_mag1", {0.359f, 0.422f, 0.484f, 0.734f}},
{"w_ar_assaultrifle_mag2", {0.359f, 0.422f, 0.531f, 0.797f}},
{"w_ar_assaultrifle_scope", {0.516f, 0.219f, 0.570f, 0.320f}},
{"w_ar_assaultrifle_silhouette_overlay", {0.012f, 0.273f, 0.813f, 0.602f}},
{"w_ar_assaultrifle_supp", {0.801f, 0.336f, 0.988f, 0.422f}},
{"w_ar_carbinerifle", {0.012f, 0.156f, 0.895f, 0.688f}},
{"w_ar_carbinerifle_flash", {0.680f, 0.305f, 0.824f, 0.391f}},
{"w_ar_carbinerifle_grip", {0.531f, 0.398f, 0.688f, 0.531f}},
{"w_ar_carbinerifle_mag1", {0.426f, 0.508f, 0.520f, 0.758f}},
{"w_ar_carbinerifle_mag2", {0.426f, 0.508f, 0.527f, 0.891f}},
{"w_ar_carbinerifle_railcover", {0.695f, 0.305f, 0.797f, 0.391f}},
{"w_ar_carbinerifle_scope", {0.410f, 0.102f, 0.570f, 0.313f}},
{"w_ar_carbinerifle_silhouette_overlay", {0.012f, 0.156f, 0.895f, 0.688f}},
{"w_ar_carbinerifle_supp", {0.809f, 0.289f, 0.984f, 0.406f}},
{"w_ex_grenadefrag", {0.336f, 0.031f, 0.625f, 0.945f}},
{"w_ex_grenadesmoke", {0.180f, 0.180f, 0.828f, 0.742f}},
{"w_ex_molotov", {0.020f, 0.289f, 0.984f, 0.773f}},
{"w_ex_pe", {0.098f, 0.211f, 0.887f, 0.805f}},
{"w_lr_rpg", {0.016f, 0.352f, 0.984f, 0.688f}},
{"w_me_bat", {0.016f, 0.406f, 0.965f, 0.563f}},
{"w_me_crowbar", {0.012f, 0.297f, 0.984f, 0.758f}},
{"w_me_fireaxe", {0.016f, 0.148f, 0.988f, 0.813f}},
{"w_me_fist", {0.223f, 0.039f, 0.691f, 0.953f}},
{"w_me_gclub", {0.098f, 0.336f, 0.918f, 0.523f}},
{"w_me_hammer", {0.008f, 0.125f, 0.988f, 0.867f}},
{"w_me_knife_01", {0.008f, 0.352f, 0.988f, 0.680f}},
{"w_me_nightstick", {0.020f, 0.289f, 0.965f, 0.773f}},
{"w_me_shovel", {0.023f, 0.289f, 0.980f, 0.703f}},
{"w_me_wrench", {0.027f, 0.281f, 0.992f, 0.648f}},
{"w_meleelasso_01", {0.211f, 0.211f, 0.703f, 0.742f}},
{"w_mg_assaultmg", {0.012f, 0.234f, 0.992f, 0.766f}},
{"w_mg_combatmg", {0.012f, 0.266f, 0.984f, 0.758f}},
{"w_mg_combatmg_grip", {0.555f, 0.500f, 0.695f, 0.609f}},
{"w_mg_combatmg_mag1", {0.438f, 0.484f, 0.516f, 0.703f}},
{"w_mg_combatmg_mag2", {0.434f, 0.484f, 0.520f, 0.820f}},
{"w_mg_combatmg_scope", {0.340f, 0.172f, 0.484f, 0.320f}},
{"w_mg_combatmg_silhouette_overlay", {0.012f, 0.266f, 0.984f, 0.758f}},
{"w_mg_mg", {0.012f, 0.219f, 0.988f, 0.625f}},
{"w_mg_mg_mag1", {0.426f, 0.422f, 0.500f, 0.820f}},
{"w_mg_mg_mag2", {0.430f, 0.430f, 0.504f, 0.734f}},
{"w_mg_mg_scope", {0.316f, 0.164f, 0.430f, 0.305f}},
{"w_mg_mg_silhouette_final", {0.012f, 0.164f, 0.988f, 0.734f}},
{"w_mg_mg_silhouette_overlay", {0.012f, 0.219f, 0.988f, 0.625f}},
{"w_mg_minigun", {0.012f, 0.188f, 0.984f, 0.789f}},
{"w_pi_apppistol", {0.156f, 0.016f, 0.660f, 0.500f}},
{"w_pi_apppistol_flsh", {0.457f, 0.180f, 0.621f, 0.328f}},
{"w_pi_apppistol_mag1", {0.148f, 0.492f, 0.250f, 0.641f}},
{"w_pi_apppistol_mag2", {0.066f, 0.492f, 0.246f, 0.969f}},
{"w_pi_apppistol_silhouette_final", {0.066f, 0.016f, 0.934f, 0.969f}},
{"w_pi_apppistol_silhouette_overlay", {0.156f, 0.016f, 0.660f, 0.500f}},
{"w_pi_apppistol_supp", {0.641f, 0.039f, 0.934f, 0.164f}},
{"w_pi_combatpistol", {0.129f, 0.016f, 0.570f, 0.664f}},
{"w_pi_combatpistol_flash", {0.402f, 0.203f, 0.590f, 0.375f}},
{"w_pi_combatpistol_mag1", {0.160f, 0.648f, 0.254f, 0.703f}},
{"w_pi_combatpistol_mag2", {0.121f, 0.648f, 0.242f, 0.969f}},
{"w_pi_combatpistol_silhouette_final", {0.121f, 0.016f, 0.883f, 0.969f}},
{"w_pi_combatpistol_silhouette_overlay", {0.129f, 0.016f, 0.570f, 0.664f}},
{"w_pi_combatpistol_supp", {0.559f, 0.031f, 0.883f, 0.188f}},
{"w_pi_pistol", {0.105f, 0.023f, 0.609f, 0.625f}},
{"w_pi_pistol_flash", {0.418f, 0.211f, 0.602f, 0.383f}},
{"w_pi_pistol_mag1", {0.137f, 0.617f, 0.246f, 0.664f}},
{"w_pi_pistol_mag2", {0.098f, 0.617f, 0.215f, 0.984f}},
{"w_pi_pistol_silhouette_final", {0.098f, 0.016f, 0.914f, 0.984f}},
{"w_pi_pistol_silhouette_overlay", {0.105f, 0.023f, 0.609f, 0.625f}},
{"w_pi_pistol_supp", {0.594f, 0.016f, 0.914f, 0.180f}},
{"w_pi_stungun", {0.125f, 0.055f, 0.844f, 0.930f}},
{"w_r_grenadelauncher", {0.016f, 0.289f, 0.945f, 0.852f}},
{"w_r_grenadelauncher_grip", {0.695f, 0.555f, 0.871f, 0.703f}},
{"w_r_grenadelauncher_laser", {0.813f, 0.422f, 0.953f, 0.508f}},
{"w_r_grenadelauncher_scope", {0.422f, 0.148f, 0.574f, 0.375f}},
{"w_r_grenadelauncher_silhouette_overlay", {0.016f, 0.289f, 0.945f, 0.852f}},
{"w_sb_assaultsmg", {0.008f, 0.055f, 0.992f, 0.953f}},
{"w_sb_microsmg", {0.020f, 0.109f, 0.766f, 0.609f}},
{"w_sb_microsmg_flash", {0.539f, 0.359f, 0.648f, 0.453f}},
{"w_sb_microsmg_mag1", {0.418f, 0.594f, 0.469f, 0.656f}},
{"w_sb_microsmg_mag2", {0.418f, 0.594f, 0.469f, 0.922f}},
{"w_sb_microsmg_scope", {0.352f, 0.063f, 0.434f, 0.180f}},
{"w_sb_microsmg_silhouette_overlay", {0.020f, 0.109f, 0.766f, 0.609f}},
{"w_sb_microsmg_supp", {0.707f, 0.219f, 0.984f, 0.328f}},
{"w_sb_rubber", {0.102f, 0.000f, 0.914f, 0.984f}},
{"w_sb_smg", {0.020f, 0.188f, 0.832f, 0.680f}},
{"w_sb_smg_flash", {0.660f, 0.266f, 0.797f, 0.352f}},
{"w_sb_smg_mag1", {0.500f, 0.477f, 0.578f, 0.711f}},
{"w_sb_smg_mag2", {0.500f, 0.477f, 0.613f, 0.867f}},
{"w_sb_smg_scope", {0.395f, 0.117f, 0.469f, 0.258f}},
{"w_sb_smg_silhouette_overlay", {0.020f, 0.188f, 0.832f, 0.680f}},
{"w_sb_smg_supp", {0.813f, 0.273f, 0.980f, 0.344f}},
{"w_sg_assaultshotgun", {0.020f, 0.195f, 0.813f, 0.633f}},
{"w_sg_assaultshotgun_flsh", {0.602f, 0.297f, 0.727f, 0.367f}},
{"w_sg_assaultshotgun_grip", {0.551f, 0.430f, 0.688f, 0.539f}},
{"w_sg_assaultshotgun_mag1", {0.402f, 0.438f, 0.480f, 0.641f}},
{"w_sg_assaultshotgun_mag2", {0.402f, 0.438f, 0.480f, 0.789f}},
{"w_sg_assaultshotgun_silhouette _overlay", {0.020f, 0.195f, 0.813f, 0.633f}},
{"w_sg_assaultshotgun_silhouette_final", {0.020f, 0.195f, 0.984f, 0.789f}},
{"w_sg_assaultshotgun_supp", {0.750f, 0.258f, 0.996f, 0.359f}},
{"w_sg_pumpshotgun", {0.016f, 0.383f, 0.715f, 0.664f}},
{"w_sg_pumpshotgun_flash", {0.559f, 0.414f, 0.656f, 0.484f}},
{"w_sg_pumpshotgun_silhouette _overlay", {0.016f, 0.383f, 0.715f, 0.664f}},
{"w_sg_pumpshotgun_supp", {0.711f, 0.359f, 0.980f, 0.469f}},
{"w_sg_sawnoff", {0.094f, 0.266f, 0.879f, 0.828f}},
{"w_sr_heavysniper", {0.012f, 0.367f, 0.980f, 0.719f}},
{"w_sr_heavysniper_scope", {0.230f, 0.266f, 0.512f, 0.383f}},
{"w_sr_heavysniper_scope_small", {0.270f, 0.289f, 0.461f, 0.383f}},
{"w_sr_heavysniper_silhouette_final", {0.012f, 0.266f, 0.980f, 0.719f}},
{"w_sr_heavysniper_silhouette_overlay", {0.012f, 0.367f, 0.980f, 0.719f}},
{"w_sr_sniperrifle", {0.016f, 0.391f, 0.953f, 0.680f}},
{"w_sr_sniperrifle_scope", {0.266f, 0.313f, 0.457f, 0.422f}},
{"w_sr_sniperrifle_scope_large", {0.227f, 0.297f, 0.508f, 0.422f}},
{"w_sr_sniperrifle_silhouette_final", {0.016f, 0.297f, 0.984f, 0.680f}},
{"w_sr_sniperrifle_silhouette_overlay", {0.016f, 0.391f, 0.953f, 0.680f}},
{"w_sr_sniperrifle_supp", {0.809f, 0.398f, 0.984f, 0.469f}},
};
const float* boundsOf(const char* name) { for (const Box& b : kBounds) if (!strcmp(b.name, name)) return b.b; return nullptr; }

struct Special { const char* key; const char* c0; const char* c1; };
const Special kSpecial[] = {
 {"APPISTOL","w_pi_apppistol",nullptr},{"HATCHET","w_me_fireaxe",nullptr},{"BATTLEAXE","w_me_fireaxe",nullptr},
 {"KNIFE","w_me_knife_01","w_me_knife"},{"NIGHTSTICK","w_me_nightstick",nullptr},{"HAMMER","w_me_hammer",nullptr},
 {"BAT","w_me_bat",nullptr},{"CROWBAR","w_me_crowbar",nullptr},{"GOLFCLUB","w_me_gclub","w_me_golfclub"},
 {"WRENCH","w_me_wrench",nullptr},{"GRENADE","w_ex_grenadefrag","w_ex_grenade"},{"STICKYBOMB","w_ex_pe","w_ex_stickybomb"},
 {"SMOKEGRENADE","w_ex_grenadesmoke",nullptr},{"BZGAS","w_ex_grenadesmoke",nullptr},{"MOLOTOV","w_ex_molotov",nullptr},
 {"SAWNOFFSHOTGUN","w_sg_sawnoff",nullptr},{"PETROLCAN","w_am_jerrycan",nullptr},{"FIREEXTINGUISHER","w_am_fire_exting",nullptr},
 {"PARACHUTE","w_am_parachute",nullptr},{"FLARE","w_am_flare",nullptr},{"GRENADELAUNCHER","w_r_grenadelauncher","w_lr_grenadelauncher"},
 {"RPG","w_lr_rpg",nullptr},{"MINIGUN","w_mg_minigun",nullptr},{"MG","w_mg_mg",nullptr},{"COMBATMG","w_mg_combatmg",nullptr},
 {"COMBATPDW","w_sb_pdw",nullptr},{"DBSHOTGUN","w_sg_doublebarrel",nullptr},{"HOMINGLAUNCHER","w_lr_homing",nullptr},
 {"KNUCKLE","w_me_knuckle",nullptr},{"PROXMINE","w_ex_apmine",nullptr},{"MACHETE","w_me_machette_lr","w_me_machete"},
 {"MACHINEPISTOL","w_sb_compactsmg",nullptr},{"COMPACTRIFLE","w_ar_assaultrifle_smg",nullptr},{"MINISMG","w_sb_minismg",nullptr},
 {"COMPACTLAUNCHER","w_lr_compactgl",nullptr},
};
const char* const kDicts[7] = { "mpweaponscommon", "mpweaponsgang0", "mpweaponsgang1", "mpweaponsunusedfornow",
                                "mpweaponscommon_small", "mpweaponsgang0_small", "mpweaponsgang1_small" };
const char* const kPrefix[10] = { "w_pi_", "w_sb_", "w_mg_", "w_ar_", "w_sg_", "w_sr_", "w_lr_", "w_ex_", "w_me_", "w_am_" };

struct IconRef { bool found = false, tried = false; char dict[32] = ""; char name[56] = ""; float aspect = 1.f; uint32_t hash = 0; };
IconRef g_icons[160]; int g_nIcons = 0;
bool g_dictsRequested = false;

bool dictsReady() {
    if (!g_dictsRequested) { for (const char* d : kDicts) nat::requestTextureDict(d); g_dictsRequested = true; }
    for (const char* d : kDicts) if (!nat::hasTextureDictLoaded(d)) return false;
    return true;
}

bool probe(const char* dict, const char* tex, IconRef& out) {
    float x = 0, y = 0; nat::getTextureResolution(dict, tex, x, y);
    if (x <= 4.f || y <= 4.f) return false;
    copyz(out.dict, dict); copyz(out.name, tex); out.aspect = x / y; out.found = true; return true;
}

void findIcon(uint32_t hash, IconRef& out) {
    char cands[24][56]; int nc = 0;
    auto add = [&](const char* s) { if (nc < 24 && s) { copyz(cands[nc], s); ++nc; } };
    const WeaponDef* d = defOf(hash);
    char low[48] = "", flat[48] = "";
    if (hash == kWeaponUnarmed) add("w_me_fist");
    if (d) {
        for (const Special& s : kSpecial) if (!strcmp(s.key, d->key)) { add(s.c0); add(s.c1); }
        size_t j = 0, k = 0;
        for (const char* p = d->key; *p && j < 46; ++p) {
            char ch = (*p >= 'A' && *p <= 'Z') ? (char)(*p + 32) : *p;
            low[j++] = ch; if (ch != '_') flat[k++] = ch;
        }
        low[j] = 0; flat[k] = 0;
        char t[56];
        const int cat = categoryOf(hash);
        static const int catPrefix[9] = { -1, 8, 0, 1, 3, 4, 5, 6, 7 };
        if (cat >= 1 && cat <= 8 && catPrefix[cat] >= 0) {
            snprintf(t, sizeof t, "%s%s", kPrefix[catPrefix[cat]], flat); add(t);
            snprintf(t, sizeof t, "%s%s", kPrefix[catPrefix[cat]], low); add(t);
        }
        for (const char* pf : kPrefix) { snprintf(t, sizeof t, "%s%s", pf, flat); add(t); }
    }
    // the pack's pre-cropped icons first, then the game's own dictionaries
    for (int i = 0; i < nc; ++i) { char wp[64]; snprintf(wp, sizeof wp, "wp_%s", cands[i]); if (probe(Gfx::kDict, wp, out)) return; }
    for (int i = 0; i < nc; ++i) for (const char* dict : kDicts) if (probe(dict, cands[i], out)) return;
    out.found = false;
}

IconRef* tryGet(uint32_t hash) {
    if (!dictsReady()) return nullptr;
    for (int i = 0; i < g_nIcons; ++i) if (g_icons[i].hash == hash) return g_icons[i].found ? &g_icons[i] : nullptr;
    if (g_nIcons >= 160) return nullptr;
    IconRef& r = g_icons[g_nIcons++];
    r = IconRef(); r.hash = hash; r.tried = true;
    findIcon(hash, r);
    return r.found ? &r : nullptr;
}

bool iconDraw(Gfx& g, uint32_t hash, int anchor, float x, float y, float w, float h, int r, int gg, int b, int a, bool shadow, bool flag) {
    IconRef* ic = tryGet(hash);
    if (!ic) return false;
    const float* bb = (anchor == A_C && strncmp(ic->name, "wp_", 3) != 0) ? boundsOf(ic->name) : nullptr;
    if (bb) {
        const float cw = (bb[2] - bb[0]) * ic->aspect, ch = bb[3] - bb[1];
        const float fit = fminf(w, (h * cw) / ch);
        const float sh = (fit * ch) / cw;
        const float fw = fit / (bb[2] - bb[0]), fh = sh / (bb[3] - bb[1]);
        const float px = x - (((bb[0] + bb[2]) * 0.5f) - 0.5f) * fw, py = y - (((bb[1] + bb[3]) * 0.5f) - 0.5f) * fh;
        if (shadow) g.spriteIn(ic->dict, ic->name, anchor, px + 2.f, py + 3.f, fw, fh, 0, 0, 0, (int)(a * 0.55f));
        return g.spriteIn(ic->dict, ic->name, anchor, px, py, fw, fh, r, gg, b, a);
    }
    const float sw = fminf(w, h * ic->aspect), sh = sw / ic->aspect;
    float px = !flag ? x + (w - sw) * 0.5f : x, py = y + (h - sh) * 0.5f;
    if (anchor == A_C) { px = x; py = y; }
    if (shadow) g.spriteIn(ic->dict, ic->name, anchor, px - (anchor != A_TR ? -2.f : 2.f), py + 3.f, sw, sh, 0, 0, 0, (int)(a * 0.55f));
    return g.spriteIn(ic->dict, ic->name, anchor, px, py, sw, sh, r, gg, b, a);
}

// ------------------------------------------------------------------ ammo module
class AmmoModule final : public IModule {
public:
    const char* name() const override { return "Ammunition"; }
    void update(Ctx& c) override {
        hideHud(2); hideHud(20);
        const GameState& s = *c.s;
        if (s.weapon != lastWeapon_) { lastWeapon_ = s.weapon; vis_.set(0.f); }
        const bool on = s.weapon != kWeaponUnarmed && !c.wheelOpen && !s.inVehicle && !c.phoneOut;
        vis_.go(on ? 1.f : 0.f, on ? 0.2f : 0.3f, Ease::OutCubic);
        vis_.update(c.dt);
    }
    void draw(Ctx& c) override {
        const float a = c.alpha(vis_.value);
        if (!c.fade(a)) return;
        Gfx& g = *c.g; const GameState& s = *c.s;
        float y = c.clusterBottom + c.moneyH;
        if (s.hasRanged) {
            const int reserve = s.ammoTotal - s.ammoInClip > 0 ? s.ammoTotal - s.ammoInClip : 0;
            char buf[40]; fmt(buf, "%d ~c~%d", s.ammoInClip, reserve);
            const bool empty = !(s.ammoInClip > 0);
            g.text(buf, A_TR, T_RIGHT, 33.5f, y, 44.f, 4, empty ? 178 : 244, empty ? 16 : 245, empty ? 40 : 247, (int)(255.f * a), true, true);
            y += 42.f;
        }
        if (!iconDraw(g, s.weapon, A_TR, 33.5f, y + 6.f, 112.f, 50.f, 255, 255, 255, (int)(255.f * a), true, true)) {
            const WeaponDef* d = defOf(s.weapon);
            if (d) g.text(d->display, A_TR, T_RIGHT, 33.5f, y + 10.f, 22.f, 4, 244, 245, 247, (int)(255.f * a), true, true);
        }
    }
    void dispose(Ctx& c) override { c.g->release(); }   // releases all non-pack dictionaries too
private:
    Tween vis_{0.f}; uint32_t lastWeapon_ = 0;
};
AmmoModule g_ammo;

// ------------------------------------------------------------------ weapon wheel
const float kOffsets[8][2] = { {0,-274},{233,-170},{295,5},{233,180},{0,277},{-233,180},{-295,5},{-233,-170} };
const char* const kSlotNames[8] = { "SIDEARM", "SMG", "RIFLE", "SNIPER", "HEAVY", "THROWABLE", "MELEE", "SHOTGUN" };

class WheelModule final : public IModule {
public:
    const char* name() const override { return "WeaponWheel"; }

    void init(Ctx&) override { hashWeapons(); }

    void update(Ctx& c) override {
        hideHud(19); hideHud(20);
        // warm 4 icons per frame (avoids hitches when the wheel first opens)
        for (int i = 0; i < 4 && warm_ < kNumWeapons; ++i, ++warm_) tryGet(kWeapons[warm_].hash);
        nat::disableControl(0, 37);
        if (blurOffAt_ > 0.f && c.time >= blurOffAt_) { nat::disableScreenBlurFade(); blurOffAt_ = 0.f; }
        const GameState& s = *c.s;
        if (!open_ && s.weapon != kWeaponUnarmed) lastArmed_ = s.weapon;
        const bool allowed = s.hudAllowed() && !s.faded && !s.inVehicle;
        const bool held = nat::controlPressedDisabled(0, 37);
        if (!open_ && held && allowed) openWheel(c);
        else if (open_ && (!held || !allowed)) closeWheel(c, allowed);
        c.wheelOpen = open_;
        if (open_) {
            if (!blurOn_ && (c.time - openedAt_) > 0.15f) { nat::screenBlurFadeIn(200.f); blurOn_ = true; blurStart_ = c.time; blurOffAt_ = 0.f; }
            static const int kOff[17] = { 1,2,24,257,25,140,141,172,173,14,15,16,17,69,70,68,44 };
            for (int k : kOff) nat::disableControl(0, k);
            float lx = nat::controlNormalDisabled(0, 1), ly = nat::controlNormalDisabled(0, 2);
            if (s.gamepad) { mx_ = lx; my_ = ly; }
            else {
                mx_ += lx * 0.25f; my_ += ly * 0.25f;
                const float m = sqrtf(mx_ * mx_ + my_ * my_);
                if (m > 1.f) { mx_ /= m; my_ /= m; }
                lx = mx_; ly = my_;
            }
            if (lx * lx + ly * ly > 0.045f) {
                const float ang = atan2f(lx / 250.f, -ly / 162.f);
                hover_ = ((int)floorf(ang * 8.f / 6.28319f + 0.5f) + 8) % 8;
                if (hover_ < 0) hover_ += 8;
            }
            if (nOwned_[hover_] > 1) {
                const int n = nOwned_[hover_];
                const bool next = jp(14) || jp(16) || jp(172) || jp(24);
                const bool prev = (jp(15) || jp(17) || jp(173)) && !next;
                if (next) pick_[hover_] = (pick_[hover_] + 1) % n;
                if (prev) pick_[hover_] = (pick_[hover_] + n - 1) % n;
            }
            refresh_ -= c.dt;
            if (refresh_ <= 0.f) { refresh_ = 1.f; refresh(c); }
        }
        vis_.go(open_ ? 1.f : 0.f, open_ ? 0.07f : 0.1f, Ease::OutCubic);
        vis_.update(c.dt);
    }

    void draw(Ctx& c) override {
        const float a = c.alpha(vis_.value);
        if (!c.fade(a)) return;
        Gfx& g = *c.g;
        const float u = g.L.unit();
        const float rw = 395.8f * u, rh = 344.2f * u;
        const float sc = fmaxf(0.2f, fminf(1.f, fminf(((float)g.L.width / 2.f - 24.f) / rw, ((float)g.L.height / 2.f - 24.f) / rh)));
        const float cx = 4.f, cy = -22.f;
        for (int pass = 0; pass < 2; ++pass)
            for (int i = 0; i < 8; ++i) if ((i == hover_) == (pass == 1)) tile(c, g, i, i == hover_, sc, cx, cy, a);
        const int n = nOwned_[hover_];
        char title[64];
        if (n) {
            const uint32_t h = owned_[hover_][pick_[hover_] % n];
            const WeaponDef* d = defOf(h);
            snprintf(title, sizeof title, "%s", h == kWeaponUnarmed ? "UNARMED" : (d ? d->display : "WEAPON"));
            upperz(title, title);
        } else snprintf(title, sizeof title, "EMPTY");
        label(g, title, cx, cy - 40.f * sc, 31.f * sc, 244, 245, 247, (int)(255.f * a));
        label(g, kSlotNames[hover_], cx, cy + 4.f * sc, 24.f * sc, 226, 226, 230, (int)(230.f * a));
        if (n > 1) { char b[24]; fmt(b, "%d / %d", (pick_[hover_] % n) + 1, n); label(g, b, cx, cy + 36.f * sc, 20.f * sc, 226, 226, 230, (int)(184.f * a)); }
    }

    void dispose(Ctx& c) override {
        open_ = false; restore(c.time);
        if (blurOffAt_ > 0.f) nat::disableScreenBlurFade();
    }

private:
    uint32_t owned_[8][24]; int nOwned_[8] = {}; int pick_[8] = {};
    Tween vis_{0.f};
    bool open_ = false, blurOn_ = false, slowOn_ = false;
    float mx_ = 0, my_ = 0, refresh_ = 0, prevScale_ = 1.f, openedAt_ = 0, blurOffAt_ = 0, blurStart_ = 0;
    int hover_ = 6, warm_ = 0; uint32_t lastArmed_ = kWeaponUnarmed;

    static bool jp(int ctrl) { return nat::controlJustPressedDisabled(0, ctrl); }

    void refresh(Ctx& c) {
        for (int i = 0; i < 8; ++i) nOwned_[i] = 0;
        const int ped = c.s->ped;
        owned_[6][nOwned_[6]++] = kWeaponUnarmed;
        for (const WeaponDef& w : kWeapons) {
            if (!nat::pedHasWeapon(ped, w.hash)) continue;
            const int sl = slotOf(w.hash);
            if (nOwned_[sl] < 24) owned_[sl][nOwned_[sl]++] = w.hash;
        }
    }
    void openWheel(Ctx& c) {
        open_ = true; openedAt_ = c.time; refresh(c);
        mx_ = my_ = 0.f;
        const uint32_t w = c.s->weapon;
        hover_ = slotOf(w);
        int idx = -1; for (int i = 0; i < nOwned_[hover_]; ++i) if (owned_[hover_][i] == w) { idx = i; break; }
        pick_[hover_] = idx >= 0 ? idx : 0;
        if (!slowOn_) { prevScale_ = 1.f; nat::setTimeScale(c.cfg->wheelTimeScale); slowOn_ = true; }
    }
    void closeWheel(Ctx& c, bool allowed) {
        open_ = false;
        const bool tap = (c.time - openedAt_) < 0.25f && (mx_ * mx_ + my_ * my_) < 0.05f;
        if (allowed && tap) toggle(c);
        else if (allowed) equip(c);
        restore(c.time);
    }
    void toggle(Ctx& c) {
        const int ped = c.s->ped;
        if (c.s->weapon != kWeaponUnarmed) { lastArmed_ = c.s->weapon; nat::selectWeapon(ped, kWeaponUnarmed); }
        else if (lastArmed_ != kWeaponUnarmed && nat::pedHasWeapon(ped, lastArmed_)) nat::selectWeapon(ped, lastArmed_);
    }
    void equip(Ctx& c) {
        if (hover_ < 0 || hover_ >= 8 || !nOwned_[hover_]) return;
        const uint32_t h = owned_[hover_][pick_[hover_] % nOwned_[hover_]];
        if (h == kWeaponUnarmed || nat::pedHasWeapon(c.s->ped, h)) nat::selectWeapon(c.s->ped, h);
    }
    void restore(float now) {
        if (blurOn_) {
            nat::screenBlurFadeOut(150.f);
            if (now - blurStart_ < 0.45f) nat::disableScreenBlurFade(); else blurOffAt_ = now + 0.35f;
            blurOn_ = false;
        }
        if (slowOn_) { nat::setTimeScale(prevScale_ > 0.f ? prevScale_ : 1.f); slowOn_ = false; }
    }
    static void label(Gfx& g, const char* s, float x, float y, float sz, int r, int gg, int b, int a) {
        g.text(s, A_C, T_CENTER, x, y, sz, 4, r, gg, b, a, false, false);
    }
    void tile(Ctx& c, Gfx& g, int slot, bool sel, float sc, float ox, float oy, float a) {
        const int n = nOwned_[slot];
        const bool has = n > 0;
        const uint32_t h = has ? owned_[slot][pick_[slot] % n] : kWeaponUnarmed;
        const float k = sel ? 1.05f : 1.f;
        const float w = 192.f * k * sc, hh = 128.f * k * sc;
        const float x = ox + kOffsets[slot][0] * sc, y = oy + kOffsets[slot][1] * sc;
        const float top = y - hh / 2.f;
        const bool current = has && h == c.s->weapon;
        bool hasAmmo = false; int clip = 0, total = 0;
        if (has && h != kWeaponUnarmed) {
            int mx = 0; nat::maxAmmo(c.s->ped, h, mx);
            hasAmmo = mx > 0;
            nat::ammoInClip(c.s->ped, h, clip); total = nat::ammoInPedWeapon(c.s->ped, h);
        }
        const float barH = hasAmmo ? (31.f * k) * sc : 0.f;
        const float bodyH = hh - barH;
        g.rect(A_C, x, y, w, hh, sel ? 244 : 236, sel ? 244 : 236, sel ? 250 : 244, (int)((has ? 120.f : 48.f) * a));
        if (sel || current) {
            const int gr = sel ? 238 : 44, gg = sel ? 96 : 214, gb = sel ? 172 : 196;
            const float gh = (sel ? 54.f : 40.f) * sc, ga = (sel ? 0.95f : 0.8f) * a;
            const float gy = (top + bodyH) - gh / 2.f;
            if (!(g.packHas("fl_glow") && g.sprite("fl_glow", A_C, x, gy, w * 0.96f, gh, gr, gg, gb, (int)(255.f * ga)))) {
                for (int i = 0; i < 6; ++i) {
                    const float f = (float)i / 6.f, sh = gh / 6.f;
                    g.rect(A_C, x, ((top + bodyH) - sh * ((float)i + 0.5f)), w * (0.96f - 0.35f * f), sh, gr, gg, gb, (int)((255.f * ga) * (0.3f * (1.f - f))));
                }
            }
        }
        if (has) {
            const float cyy = top + bodyH / 2.f;
            drawPicture(g, h, x, cyy, (112.f * k) * sc, (58.f * k) * sc, (int)(255.f * a));
            if (hasAmmo) {
                const float by = top + bodyH;
                g.rect(A_C, x, by + barH / 2.f, w, barH, 22, 22, 30, (int)(150.f * a));
                const int cl = clip > 0 ? clip : 0, rs = total - clip > 0 ? total - clip : 0;
                char b[32]; fmt(b, "%d %d", cl, rs);
                g.text(b, A_C, T_CENTER, x, by + 3.f * sc, (26.f * k) * sc, 4, 244, 245, 247, (int)(255.f * a), false, false);
            }
        } else {
            const float l = 20.f * sc;
            g.rect(A_C, x, y, l, 2.f, 226, 226, 230, (int)(110.f * a));
            g.rect(A_C, x, y, 2.f, l, 226, 226, 230, (int)(110.f * a));
        }
        if (sel) g.frame(A_C, x, y, w, hh, 4.f * sc, 244, 245, 247, (int)(255.f * a));
        else g.frame(A_C, x, y, w, hh, 1.f, 255, 255, 255, (int)(46.f * a));
    }
    static void drawPicture(Gfx& g, uint32_t h, float x, float y, float w, float hh, int a) {
        if (iconDraw(g, h, A_C, x, y, w, hh, 255, 255, 255, a, false, false)) return;
        const WeaponDef* d = defOf(h);
        g.text(h == kWeaponUnarmed ? "Unarmed" : (d ? d->display : "?"), A_C, T_CENTER, x, y - 10.f, 22.f, 4, 226, 228, 233, (int)(a * 0.92f), false, false);
    }
};
WheelModule g_wheel;

} // namespace

IModule* modAmmo() { return &g_ammo; }
IModule* modWheel() { return &g_wheel; }

} // namespace vi
