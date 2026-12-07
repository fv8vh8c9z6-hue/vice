// nat.h - thin typed wrappers over Script Hook V's invoke<>() keyed by native HASH.
// Hashes are used directly (not natives.h namespaces) so the code survives SDK
// header differences. scripts/check_natives.py cross-checks every hash below.
#pragma once
#include <stdint.h>
#include "main.h"
#include "types.h"
#include "nativeCaller.h"
#include "util.h"

namespace nat {
using u32 = uint32_t;

// ---------- player / ped / entity ----------
inline int  playerId()               { return invoke<int>(0x4F8644AF03D0E0D6ULL); }
inline int  playerPed()              { return invoke<int>(0xD80958FC74E988A6ULL); }
inline bool entityExists(int e)      { return e && invoke<BOOL>(0x7239B21A38F536BAULL, e) != 0; }
inline bool entityIsDead(int e)      { return invoke<BOOL>(0x5F9532F3B5CC2551ULL, e) != 0; }
inline bool entityOnFire(int e)      { return invoke<BOOL>(0x28D3FED7190D3A0BULL, e) != 0; }
inline int  entityHealth(int e)      { return invoke<int>(0xEEF059FAD016D209ULL, e); }
inline int  entityMaxHealth(int e)   { return invoke<int>(0x15D757606D170C3CULL, e); }
inline u32  entityModel(int e)       { return invoke<u32>(0x9F47B058362C84B5ULL, e); }
inline float entitySpeed(int e)      { return invoke<float>(0xD5037BA82E12416FULL, e); }
inline void entityCoords(int e, float& x, float& y, float& z) {
    const Vector3 v = invoke<Vector3>(0x3FEF770D40960D5AULL, e, 1); x = v.x; y = v.y; z = v.z; }
inline void entityForward(int e, float& x, float& y, float& z) {
    const Vector3 v = invoke<Vector3>(0x0A794A5A57F8DF91ULL, e); x = v.x; y = v.y; z = v.z; }
inline void entityVelocity(int e, float& x, float& y, float& z) {
    const Vector3 v = invoke<Vector3>(0x4805D2B1D8CF94A9ULL, e); x = v.x; y = v.y; z = v.z; }
inline int  boneIndex(int e, const char* name) { return invoke<int>(0xFB71170B7E76ACBAULL, e, name); }
inline void bonePosition(int e, int bone, float& x, float& y, float& z) {
    const Vector3 v = invoke<Vector3>(0x44A8FCB8ED227738ULL, e, bone); x = v.x; y = v.y; z = v.z; }
inline bool hasEntityClearLosToEntity(int a, int b, int flags) { return invoke<BOOL>(0xFCDFF7B72D23A1ACULL, a, b, flags) != 0; }
inline int  closestObjectOfType(float x, float y, float z, float r, u32 model) {
    return invoke<int>(0xE143FA2249364369ULL, x, y, z, r, model, 0, 0, 0); }
inline float gameplayCamYaw() { const Vector3 v = invoke<Vector3>(0x837765A25378F0BBULL, 2); return v.z; }

inline int  pedArmour(int p)         { return invoke<int>(0x9483AF821605B1D8ULL, p); }
inline int  playerMaxArmour(int pl)  { return invoke<int>(0x92659B4CE1863CB3ULL, pl); }
inline int  pedType(int p)           { return invoke<int>(0xFF059E1E4C01E63CULL, p); }
inline bool pedInAnyVehicle(int p, bool atGetIn) { return invoke<BOOL>(0x997ABD671D25CA0BULL, p, (int)atGetIn) != 0; }
inline int  pedVehicle(int p)        { return invoke<int>(0x9A9112A0FE9A4713ULL, p, 0); }
inline bool pedIsSprinting(int p)    { return invoke<BOOL>(0x57E457CD2C0FC168ULL, p) != 0; }
inline bool pedRagdoll(int p)        { return invoke<BOOL>(0x47E4E977581C5B55ULL, p) != 0; }
inline bool pedFalling(int p)        { return invoke<BOOL>(0xFB92A102F1C4DFA3ULL, p) != 0; }
inline bool pedClimbing(int p)       { return invoke<BOOL>(0x53E8CB4F48BFE623ULL, p) != 0; }
inline bool pedJumping(int p)        { return invoke<BOOL>(0xCEDABC5900A0BF97ULL, p) != 0; }
inline bool pedSwimming(int p)       { return invoke<BOOL>(0x9DE327631295B4C2ULL, p) != 0; }
inline bool pedInCombat(int p, int target) { return invoke<BOOL>(0x4859F1FC66A6278EULL, p, target) != 0; }
inline bool pedShooting(int p)       { return invoke<BOOL>(0x34616828CD07F1A1ULL, p) != 0; }
inline bool pedReloading(int p)      { return invoke<BOOL>(0x24B100C68C645951ULL, p) != 0; }
inline bool pedPhoneTask(int p)      { return invoke<BOOL>(0x2AFE52F782F25775ULL, p) != 0; }
inline int  pedDrawable(int p, int c){ return invoke<int>(0x67F3780DD425D4FCULL, p, c); }
inline int  pedTexture(int p, int c) { return invoke<int>(0x04A355E041E004E6ULL, p, c); }
inline int  pedPropIndex(int p, int c){ return invoke<int>(0x898CC20EA75BACD8ULL, p, c); }
inline void clearPedTasks(int p)     { invoke<Void>(0xE1EF3C1216AFF2CDULL, p); }
inline void taskVehicleDriveWander(int ped, int veh, float spd, int style) { invoke<Void>(0x480142959D337D00ULL, ped, veh, spd, style); }
inline void taskWanderStandard(int ped, float a, int b) { invoke<Void>(0xBB9CE077274F6A1BULL, ped, a, b); }

inline bool playerIsDead(int pl)     { return invoke<BOOL>(0x424D4687FA1E5652ULL, pl) != 0; }
inline bool playerBeingArrested(int pl, bool b) { return invoke<BOOL>(0x388A47C51ABDAC8EULL, pl, (int)b) != 0; }
inline bool playerFreeAiming(int pl) { return invoke<BOOL>(0x2E397FD2ECD37C87ULL, pl) != 0; }
inline int  playerWantedLevel(int pl){ return invoke<int>(0xE28E54788CE8F12DULL, pl); }
inline bool arePlayerStarsGreyedOut(int pl) { return invoke<BOOL>(0x0A6EB355EE14A2DBULL, pl) != 0; }
inline void setPlayerWantedLevel(int pl, int lvl) { invoke<Void>(0x39FF19C64EF7DA5BULL, pl, lvl, 0); }
inline void setPlayerWantedLevelNow(int pl)       { invoke<Void>(0xE0A7D1E497FFCD6FULL, pl, 0); }
inline void setMaxWantedLevel(int n)              { invoke<Void>(0xAA5F02DB48D704B9ULL, n); }
inline void setPoliceIgnorePlayer(int pl, bool b) { invoke<Void>(0x32C62AA929C2DA6AULL, pl, (int)b); }
inline void setPoliceRadarBlips(bool b)           { invoke<Void>(0x43286D561B72B8BFULL, (int)b); }
inline void enableDispatchService(int svc, bool b){ invoke<Void>(0xDC0F817884CDD856ULL, svc, (int)b); }

// cash: SPn_TOTAL_CASH, character picked by player model
inline u32 cashStat(int ped) {
    const u32 m = entityModel(ped);
    const char* n = (m == 0x9B22DBAFu) ? "SP1_TOTAL_CASH" : (m == 0x9B810FA2u) ? "SP2_TOTAL_CASH" : "SP0_TOTAL_CASH";
    return vi::joaat(n);
}
inline int getPlayerCash(int ped) { int v = 0; invoke<BOOL>(0x767FBC2AC802EF3DULL, cashStat(ped), &v, -1); return v; }
inline void setPlayerCash(int ped, int v) { invoke<BOOL>(0xB3271D7AB655B441ULL, cashStat(ped), v, 1); }

// ---------- weapons ----------
inline bool currentPedWeapon(int ped, u32& w) { u32 v = 0; const bool ok = invoke<BOOL>(0x3A87E44BB9A01D54ULL, ped, &v, 1) != 0; if (ok) w = v; return ok; }
inline bool ammoInClip(int ped, u32 w, int& clip) { int v = 0; const bool ok = invoke<BOOL>(0x2E1202248937775CULL, ped, w, &v) != 0; clip = v; return ok; }
inline int  ammoInPedWeapon(int ped, u32 w) { return invoke<int>(0x015A522136D7F951ULL, ped, w); }
inline int  maxAmmoInClip(int ped, u32 w)   { return invoke<int>(0xA38DCFFCEA8962FAULL, ped, w, 1); }
inline bool maxAmmo(int ped, u32 w, int& mx){ int v = 0; const bool ok = invoke<BOOL>(0xDC16122C7A20C933ULL, ped, w, &v) != 0; mx = v; return ok; }
inline bool pedHasWeapon(int ped, u32 w)    { return invoke<BOOL>(0x8DECB02F88F428BCULL, ped, w, 0) != 0; }
inline void selectWeapon(int ped, u32 w)    { invoke<Void>(0xADF692B254977C0CULL, ped, w, 1); }
inline int  weaponGroup(u32 w)              { return invoke<int>(0xC3287EE3050FB74CULL, w); }
inline void setTimeScale(float s)           { invoke<Void>(0x1D408577D440E81EULL, s); }

// ---------- vehicle ----------
inline int  vehicleClass(int v)             { return invoke<int>(0x29439776AAA00A62ULL, v); }
inline bool vehicleTyreBurst(int v, int i)  { return invoke<BOOL>(0xBA291848A0815CA9ULL, v, i, 0) != 0; }
inline bool vehicleWindowIntact(int v, int i){ return invoke<BOOL>(0x46E571A0E20D01F1ULL, v, i) != 0; }
inline bool vehicleDoorDamaged(int v, int i){ return invoke<BOOL>(0xB8E181E559464527ULL, v, i) != 0; }
inline bool vehicleFlagA(int v)             { return invoke<BOOL>(0xBCDC5017D3CE1E9EULL, v) != 0; } // _IS_VEHICLE_DAMAGED
inline bool vehicleFlagB(int v)             { return invoke<BOOL>(0x5EF77C9ADD3B11A3ULL, v) != 0; } // _IS_HEADLIGHT_L_BROKEN
inline bool vehicleFlagC(int v)             { return invoke<BOOL>(0xA7ECB73355EB2F20ULL, v) != 0; } // _IS_HEADLIGHT_R_BROKEN
inline void vehicleFixed(int v)             { invoke<Void>(0x115722B1B9C14C1CULL, v); }
inline void vehicleDeformationFixed(int v)  { invoke<Void>(0x953DA1E1B12C0491ULL, v); }
inline float vehicleEngineHealth(int v)     { return invoke<float>(0xC45D23BAF168AAB8ULL, v); }
inline float vehicleBodyHealth(int v)       { return invoke<float>(0xF271147EB7B40F12ULL, v); }
inline void setVehicleEngineHealth(int v, float h) { invoke<Void>(0x45F6D8EEF34ABEF1ULL, v, h); }
inline void setVehicleBodyHealth(int v, float h)   { invoke<Void>(0xB77D05AC8C78AADBULL, v, h); }
inline void setVehicleEngineOn(int v, bool on, bool instant, bool unk) { invoke<Void>(0x2497C4717C8B881EULL, v, (int)on, (int)instant, (int)unk); }
inline void setVehicleUndriveable(int v, bool b) { invoke<Void>(0x8ABA6AF54B942B95ULL, v, (int)b); }
inline bool vehicleUndriveable(int v, bool b) { setVehicleUndriveable(v, b); return b; }
inline bool vehicleEngineRunning(int v)     { return invoke<BOOL>(0xAE31E7DF9B5B132EULL, v) != 0; }
inline void setVehicleSiren(int v, bool b)  { invoke<Void>(0xF4924635A19EB37DULL, v, (int)b); }
inline bool vehicleSeatFree(int v, int s)   { return invoke<BOOL>(0x22AC59A870E6A669ULL, v, s, 0) != 0; }
inline int  vehicleSeatPed(int v, int s)    { return invoke<int>(0xBB40DD2270B65366ULL, v, s, 0); }
inline const char* makeNameOfModel(u32 m)   { return invoke<const char*>(0xF7AF4F159FF99F97ULL, m); }
inline const char* displayNameOfModel(u32 m){ return invoke<const char*>(0xB215AAC32D25D019ULL, m); }

// ---------- text / labels ----------
inline const char* labelText(const char* k) { return invoke<const char*>(0x7B5280EBA9840C72ULL, k); }
inline void beginText(const char* e)        { invoke<Void>(0x25FBB336DF1804CBULL, e); }
inline void addTextSubstring(const char* s) { invoke<Void>(0x6C188BE134E074AAULL, s); }
inline void endText(float x, float y)       { invoke<Void>(0xCD015E5BB0D96A57ULL, x, y, 0); }
inline void beginTextWidth(const char* e)   { invoke<Void>(0x54CE8AC98E120CABULL, e); }
inline float endTextWidth(bool b)           { return invoke<float>(0x85F061DA64ED2F67ULL, (int)b); }
inline void setTextFont(int f)              { invoke<Void>(0x66E0276CC5F6B9DAULL, f); }
inline void setTextScale(float a, float b)  { invoke<Void>(0x07C837F9A01C34C9ULL, a, b); }
inline void setTextColour(int r, int g, int b, int a) { invoke<Void>(0xBE6B23FFA53FB442ULL, r, g, b, a); }
inline void setTextDropShadow()             { invoke<Void>(0x1CA3E9EAC9D93E5EULL); }
inline void setTextOutline()                { invoke<Void>(0x2513DFB0FB8400FEULL); }
inline void setTextJustification(int j)     { invoke<Void>(0x4E096588B13FFECAULL, j); }
inline void setTextWrap(float a, float b)   { invoke<Void>(0x63145D9C883A1A70ULL, a, b); }
inline void setTextCentre(bool b)           { invoke<Void>(0xC02F4DBFB51D988BULL, (int)b); }
inline const char* streetNameFromHash(u32 h){ return invoke<const char*>(0xD0EF8A959B8A4CB9ULL, h); }
inline const char* nameOfZone(float x, float y, float z) { return invoke<const char*>(0xCD90657D4C30E1CAULL, x, y, z); }
inline void streetNameAtCoord(float x, float y, float z, u32& street, u32& cross) {
    u32 a = 0, b = 0; invoke<Void>(0x2EB41072B4C1E4C0ULL, x, y, z, &a, &b); street = a; cross = b; }

// ---------- drawing / textures ----------
inline void drawRect(float x, float y, float w, float h, int r, int g, int b, int a) { invoke<Void>(0x3A618A217E5154F0ULL, x, y, w, h, r, g, b, a); }
inline void drawSprite(const char* d, const char* t, float x, float y, float w, float h, float rot, int r, int g, int b, int a) {
    invoke<Void>(0xE7FFAE5EBF23D890ULL, d, t, x, y, w, h, rot, r, g, b, a); }
inline void requestTextureDict(const char* d)  { invoke<Void>(0xDFA2EF8E04127DD5ULL, d, 0); }
inline bool hasTextureDictLoaded(const char* d){ return invoke<BOOL>(0x0145F696AAAAD2E4ULL, d) != 0; }
inline void releaseTextureDict(const char* d)  { invoke<Void>(0xBE2CACCF5A8AA805ULL, d); }
inline void getTextureResolution(const char* d, const char* t, float& x, float& y) {
    const Vector3 v = invoke<Vector3>(0x35736EE65BD00C11ULL, d, t); x = v.x; y = v.y; }
inline void getActualScreenResolution(int* w, int* h) { invoke<Void>(0x873C9F3104101DD3ULL, w, h); }
inline float getSafeZoneSize()                 { return invoke<float>(0xBAF107B6BB2C97F0ULL); }
inline void setScriptGfxAlign(int h, int v)    { invoke<Void>(0xB8A850F20A067EB6ULL, h, v); }
inline void setScriptGfxAlignParams(float a, float b, float c, float d) { invoke<Void>(0xF5A2C681787E579DULL, a, b, c, d); }
inline void getScriptGfxPosition(float x, float y, float& ox, float& oy) { float a = 0, b = 0; invoke<Void>(0x6DD8F5AA635EB4B2ULL, x, y, &a, &b); ox = a; oy = b; }
inline void resetScriptGfxAlign()              { invoke<Void>(0xE3A3DB414A373DABULL); }
inline void setScriptGfxDrawOrder(int o)       { invoke<Void>(0x61BB1D9B3A95D802ULL, o); }
inline bool worldToScreen(float x, float y, float z, float& sx, float& sy) {
    float a = 0, b = 0; const bool ok = invoke<BOOL>(0x34E82F05DF2974F5ULL, x, y, z, &a, &b) != 0; sx = a; sy = b; return ok; }
inline void getHudColour(int slot, int& r, int& g, int& b, int& a) { int R = 0, G = 0, B = 0, A = 0; invoke<Void>(0x7C9C91AB74A0360FULL, slot, &R, &G, &B, &A); r = R; g = G; b = B; a = A; }
inline void setHudColour(int slot, int r, int g, int b, int a) { invoke<Void>(0xF314CF4F0211894EULL, slot, r, g, b, a); }

// ---------- HUD / radar / minimap ----------
inline void hideHudComponent(int c)            { invoke<Void>(0x6806C51AD12B83B8ULL, c); }
inline void displayRadar(bool b)               { invoke<Void>(0xA0EBB943C300E693ULL, (int)b); }
inline void setBigmapActive(bool on, bool full){ invoke<Void>(0x231C8F89D0539D8FULL, (int)on, (int)full); }
inline bool bigmapActive()                     { return invoke<BOOL>(0xFFF65C63AB8F4C47ULL) != 0; }
inline void radarFlagA(bool b)                 { invoke<Void>(0xF8DEE0A5600CBB93ULL, (int)b); }
inline bool radarFlagB()                       { return invoke<BOOL>(0x5A859503B0C08678ULL) != 0; } // IS_SCREEN_FADED_IN
inline bool radarFlagC()                       { return invoke<BOOL>(0x10D0A8F259E93EC9ULL) != 0; } // GET_IS_LOADING_SCREEN_ACTIVE
inline void radarFlagD(bool)                   { invoke<Void>(0x096EF57A0C999BBAULL, 0); }          // SET_RADAR_ZOOM(0)
inline void radarRefresh()                     { invoke<Void>(0xDE81239437E8C5A8ULL); }
inline bool hudReady()                         { return invoke<BOOL>(0x5A859503B0C08678ULL) != 0; }
inline void screenBlurFadeIn(float ms)         { invoke<Void>(0xA328A24AAA6B7FDCULL, ms); }
inline void screenBlurFadeOut(float ms)        { invoke<Void>(0xEFACC8AEF94430D5ULL, ms); }
inline void disableScreenBlurFade()            { invoke<Void>(0xDE81239437E8C5A8ULL); }

inline int  requestScaleform(const char* n)    { return invoke<int>(0x11FE353CF9733E6FULL, n); }
inline bool scaleformLoaded(int h)             { return h && invoke<BOOL>(0x85F01B8D5B90570EULL, h) != 0; }
inline bool scaleformBegin(int h, const char* m){ return invoke<BOOL>(0xF6E48914C7A8694EULL, h, m) != 0; }
inline void scaleformParamInt(int v)           { invoke<Void>(0xC3D0841A0CC546A6ULL, v); }
inline void scaleformEnd()                     { invoke<Void>(0xC6796A8FFA375E53ULL); }

// ---------- blips ----------
inline int  blipAddCoord(float x, float y, float z) { return invoke<int>(0x5A039BB0BCA604B6ULL, x, y, z); }
inline int  blipAddRadius(float x, float y, float z, float r) { return invoke<int>(0x46818D79B1F7499AULL, x, y, z, r); }
inline void blipRemove(int b)                  { int v = b; invoke<Void>(0x86A652570E5F25DDULL, &v); }
inline void blipSetSprite(int b, int s)        { invoke<Void>(0xDF735600A4696DAFULL, b, s); }
inline void blipSetScale(int b, float s)       { invoke<Void>(0xD38744167B2FA257ULL, b, s); }
inline void blipSetShortRange(int b, bool v)   { invoke<Void>(0xBE8BE4FE60E27B72ULL, b, (int)v); }
inline void blipSetColour(int b, int c)        { invoke<Void>(0x03D7FB09E75D6B7EULL, b, c); }
inline void blipSetAlpha(int b, int a)         { invoke<Void>(0x45FF974EEE1C8734ULL, b, a); }
inline void blipSetName(int b, const char* n)  {
    invoke<Void>(0xF9113A30DE5C6670ULL, "STRING"); invoke<Void>(0x6C188BE134E074AAULL, n); invoke<Void>(0xBC38B49BCB83BC9BULL, b); }
inline int  firstBlipInfoId(int sprite)        { return invoke<int>(0x1BEDE233E6CD2A1FULL, sprite); }
inline bool waypointActive()                   { return invoke<BOOL>(0x1DD1F58F493F1DA5ULL) != 0; }
inline void waypointCoord(float& x, float& y)  {
    const int b = firstBlipInfoId(8); x = y = 0.f; if (!b) return;
    const Vector3 v = invoke<Vector3>(0xFA7C7F0AADF25D09ULL, b); x = v.x; y = v.y; }
inline bool gpsRouteFound()                    { return invoke<BOOL>(0x869DAACBBE9FA006ULL) != 0; }
inline float gpsBlipRouteLength(int b)         { return invoke<float>(0xBBB45C3CF5C8AA85ULL, b); }
inline float travelDistance(float x1, float y1, float z1, float x2, float y2, float z2) { return invoke<float>(0xADD95C7005C4A197ULL, x1, y1, z1, x2, y2, z2); }
inline void generateDirections(float x, float y, float z, int& dir, float& p5, float& dist) {
    int d = -1; float a = 0.f, b = 0.f; invoke<int>(0xF90125F1F79ECDF8ULL, x, y, z, 1, &d, &a, &b); dir = d; p5 = a; dist = b; }

// ---------- world / misc ----------
inline int  clockHours()    { return invoke<int>(0x25223CA6B4D20B7FULL); }
inline int  clockMinutes()  { return invoke<int>(0x13D2B8ADD79640F2ULL); }
inline int  gameTimeMs()    { return invoke<int>(0x9CD27B0045628463ULL); }
inline bool cutscenePlaying()   { return invoke<BOOL>(0xD3C2E180A40F031EULL) != 0; }
inline bool pauseMenuActive()   { return invoke<BOOL>(0xB0034A223497FFCBULL) != 0; }
inline bool screenFadedOut()    { return invoke<BOOL>(0xB16FCE9DDC7BA182ULL) != 0; }
inline bool playerSwitchInProgress() { return invoke<BOOL>(0xD9D2CFFF49FAB35FULL) != 0; }
inline void startPlayerSwitch(int a, int b, int c, int d) { invoke<Void>(0xFAA23F2CBA159D67ULL, a, b, c, d); }
inline void stopPlayerSwitch()  { invoke<Void>(0xAD5FDF34B81BFE79ULL); }   // as called by the original DLL
inline void switchPrep()        { invoke<Void>(0xD4793DFF3AF2ABCDULL); }
inline bool switchReadyToDescend() { return invoke<BOOL>(0xDFA80CB25D0A19B3ULL) != 0; }
inline int  scriptThreadCount(u32 hash) { return invoke<int>(0x2C83A9DA6BFFC4F9ULL, hash); }
inline void playSoundFrontend(const char* n, const char* set) { invoke<Void>(0x67C540AA08E4A6F5ULL, -1, n, set, 1); }
inline void playSoundFrontendSet(const char* n, const char* set) { playSoundFrontend(n, set); }

// ---------- radio ----------
inline int  numUnlockedStations()  { return invoke<int>(0xF1620ECB50E01DE7ULL); }
inline int  playerRadioStationIndex(){ return invoke<int>(0xE8AF77C4C06ADC93ULL); }
inline const char* radioStationName(int i) { return invoke<const char*>(0xB28ECA15046CA8B9ULL, i); }
inline void setVehRadioStation(int v, const char* n) { invoke<Void>(0x1B9C0099CB942AC6ULL, v, n); }
inline void setRadioToStationName(const char* n)     { invoke<Void>(0xC69EDA28699D5107ULL, n); }
inline bool vehicleRadioEnabled()  { return invoke<BOOL>(0x5F43D83FD6738741ULL) != 0; }
inline int  audibleMusicTrackTextId() { return invoke<int>(0x50B196FC9ED6545BULL); }

// ---------- input ----------
inline bool controlPressed(int g, int c)            { return invoke<BOOL>(0xF3A21BCD95725A4AULL, g, c) != 0; }
inline bool controlPressedDisabled(int g, int c)    { return invoke<BOOL>(0xE2587F8CBBD87B1DULL, g, c) != 0; }
inline bool controlJustPressedDisabled(int g, int c){ return invoke<BOOL>(0x91AEF906BCA88877ULL, g, c) != 0; }
inline float controlNormalDisabled(int g, int c)    { return invoke<float>(0x11E65974A982637CULL, g, c); }
inline void disableControl(int g, int c)            { invoke<Void>(0xFE99B66D079CF6BCULL, g, c, 1); }
inline bool inputIsKeyboardMouse()                  { return invoke<BOOL>(0xA571D46727E2B718ULL, 0) != 0; }
inline const char* controlInstructionalButton(int g, int c) { return invoke<const char*>(0x0499D7B09FC9B407ULL, g, c, 1); }
} // namespace nat
