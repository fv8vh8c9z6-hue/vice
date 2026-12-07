// wanted.cpp - wanted stars + "recognition delay" police logic (port of Modules.WantedLevel.*).
#include "modules.h"
#include "nat.h"
#include "main.h"     // worldGetAllPeds

namespace vi {
namespace {

constexpr int kRed[3]   = { 178, 16, 40 };
constexpr int kWhite[3] = { 255, 255, 255 };
constexpr float kZoneRadius = 300.f, kZoneLifetime = 240.f, kZoneDiscover = 25.f;

// ------------------------------------------------------------------ search zone
class SearchZone {
public:
    bool isOpen() const { return open_; }
    void begin(const Vec3& p, float now) {
        close();
        center_ = p; openedAt_ = now; lastTick_ = now; inside_ = 0.f; open_ = true;
        blip_ = nat::blipAddRadius(p.x, p.y, p.z, kZoneRadius);
        nat::blipSetColour(blip_, 1);
        nat::blipSetAlpha(blip_, 110);
    }
    // returns true when the player has stayed long enough inside the zone to be "found"
    bool tick(float now, const Vec3& p, bool searching) {
        if (!open_) return false;
        if (now - openedAt_ > kZoneLifetime) { close(); return false; }
        float dt = now - lastTick_; lastTick_ = now; if (dt > 1.f) dt = 1.f;
        const float dx = p.x - center_.x, dy = p.y - center_.y;
        const bool in = sqrtf(dx * dx + dy * dy) <= kZoneRadius;
        if (in && searching) inside_ += dt;
        return searching ? inside_ >= kZoneDiscover : false;
    }
    void close() {
        if (blip_) { nat::blipRemove(blip_); blip_ = 0; }
        open_ = false; inside_ = 0.f;
    }
private:
    Vec3 center_; float openedAt_ = 0.f, lastTick_ = 0.f, inside_ = 0.f;
    int blip_ = 0; bool open_ = false;
};

// ------------------------------------------------------------------ recognition delay
class RecognitionDelay {
public:
    bool holding() const { return holding_ && !carMode_; }
    bool searching() const { return holding_ && carMode_; }
    int  level() const { return saved_; }

    void update(Ctx& c) {
        const GameState& s = *c.s;
        if (!s.ped) return;
        const int player = nat::playerId();
        if (!inited_) { inited_ = true; restoreNative(); }
        if (!holding_ && s.wanted > 0 && c.time - lastBlips_ >= 1.f) { lastBlips_ = c.time; nat::setPoliceRadarBlips(true); }
        if (s.dead || s.arrested) {
            if (holding_) stop(player, false);
            zone_.close(); lastW_ = 0; policeVeh_ = 0;
            return;
        }
        if (s.cutscene || s.switching) return;

        const float now = c.time;
        const int veh = s.vehicle;
        const int w = s.wanted;
        const bool found = zone_.tick(now, s.pos, holding_ && carMode_);
        if (zone_.isOpen() && !holding_ && w == 0 && now >= grace_) zone_.close();

        if (holding_ && carMode_) {
            if (w > 0) { if (w > saved_) saved_ = w; zero(player); }
            if (veh && veh != policeVeh_) { policeVeh_ = veh; seenSince_ = 0.f; }
            nat::setPoliceIgnorePlayer(player, true);
            if (now - lastDrop_ >= 3.f) { lastDrop_ = now; nDropped_ = 0; }
            dropPursuers(c, now);
            sightTick(c, now);
            if (found || (seenSince_ > 0.f && now - seenSince_ >= 15.f)) {
                if (found) zone_.close();
                stop(player, true);
                policeVeh_ = veh; grace_ = now + 3.f;
                return;
            }
            if (now - searchStart_ > 150.f && seenSince_ == 0.f) { stop(player, false); lastW_ = 0; zone_.close(); }
            return;
        }
        if (holding_) {
            if (w > 0) { if (w > saved_) saved_ = w; zero(player); }
            if (veh && veh != policeVeh_) { policeVeh_ = veh; if (now + 15.f > until_) until_ = now + 15.f; }
            dropPursuers(c, now);
            if (now >= until_) { stop(player, true); policeVeh_ = veh; grace_ = now + 3.f; }
            return;
        }
        if (now < grace_) { if (w > 0) lastW_ = w; return; }
        if (w == 0) { if (veh) policeVeh_ = veh; lastW_ = 0; return; }
        if (lastW_ == 0) { saved_ = w; policeVeh_ = veh; start(c, player, now, 15.f, true); return; }
        sightTick(c, now);
        if (veh && veh != policeVeh_) {
            policeVeh_ = veh;
            if ((now - lastSeen_) <= 2.f && lastSeen_ > 0.f) return;   // an officer saw the new car
            saved_ = w;
            start(c, player, now, 15.f, false);
            return;
        }
        lastW_ = w;
    }

    void dispose() {
        if (holding_) stop(nat::playerId(), true);
        zone_.close();
        restoreNative();
    }

private:
    SearchZone zone_;
    bool inited_ = false, holding_ = false, carMode_ = false;
    int  saved_ = 0, lastW_ = 0, policeVeh_ = 0;
    float until_ = 0.f, grace_ = 0.f, dropAt_ = 0.f, searchStart_ = 0.f, seenSince_ = 0.f, lastSeen_ = 0.f,
          lastDrop_ = 0.f, lastBlips_ = 0.f, sightAt_ = 0.f;
    int  dropped_[64]; int nDropped_ = 0;

    bool wasDropped(int h) const { for (int i = 0; i < nDropped_; ++i) if (dropped_[i] == h) return true; return false; }

    void restoreNative() {
        const int p = nat::playerId();
        nat::setPoliceRadarBlips(true);
        nat::setMaxWantedLevel(5);
        nat::setPoliceIgnorePlayer(p, false);
        static const int kSvc[6] = { 1, 2, 4, 6, 7, 8 };
        for (int svc : kSvc) nat::enableDispatchService(svc, true);
    }
    void zero(int player) { nat::setPlayerWantedLevel(player, 0); nat::setPlayerWantedLevelNow(player); }

    void start(Ctx& c, int player, float now, float dur, bool delayMode) {
        holding_ = true; carMode_ = !delayMode;
        searchStart_ = now; until_ = now + dur; nDropped_ = 0; lastW_ = 0; seenSince_ = 0.f; lastSeen_ = 0.f;
        nat::setPoliceIgnorePlayer(player, true);
        nat::setMaxWantedLevel(0);
        zero(player);
        zone_.begin(c.s->pos, now);
    }
    void stop(int player, bool applySaved) {
        holding_ = false; carMode_ = false; nDropped_ = 0;
        nat::setMaxWantedLevel(5);
        nat::setPoliceIgnorePlayer(player, false);
        if (applySaved && saved_ > 0) {
            nat::setPlayerWantedLevel(player, saved_);
            nat::setPlayerWantedLevelNow(player);
            lastW_ = saved_;
        }
        saved_ = 0;
    }

    // Police ped types: 6 = cop, 27 = swat, 29 = army(fib/swat variants share the check in the original)
    static bool isPolice(int t) { return t == 6 || t == 27; }

    void sightTick(Ctx& c, float now) {
        if (now - sightAt_ < 0.25f) return;
        sightAt_ = now;
        const GameState& s = *c.s;
        static int peds[160];
        const int n = worldGetAllPeds(peds, 160);
        bool seen = false;
        for (int i = 0; i < n && !seen; ++i) {
            const int e = peds[i];
            if (e == s.ped || !nat::entityExists(e) || nat::entityIsDead(e)) continue;
            if (!isPolice(nat::pedType(e))) continue;
            float x, y, z; nat::entityCoords(e, x, y, z);
            float dx = s.pos.x - x, dy = s.pos.y - y;
            if (dx * dx + dy * dy > 100.f * 100.f) continue;
            if (!nat::hasEntityClearLosToEntity(e, s.ped, 17)) continue;
            const bool inVeh = nat::pedInAnyVehicle(e, false);
            float fx = dx, fy = dy;
            if (!inVeh) { float ax, ay, az; nat::entityForward(e, ax, ay, az); fx = ax; fy = ay; }
            float l1 = dx * dx + dy * dy, l2 = fx * fx + fy * fy;
            if (l1 < 0.01f || l2 < 0.01f) { seen = true; break; }
            l1 = sqrtf(l1); l2 = sqrtf(l2);
            const float dot = (fx / l2) * (dx / l1) + (fy / l2) * (dy / l1);
            seen = dot > (inVeh ? -0.35f : 0.2f);
        }
        if (seen) { if (seenSince_ == 0.f) seenSince_ = now; lastSeen_ = now; }
        else if (now - lastSeen_ > 1.5f) seenSince_ = 0.f;
    }

    void dropPursuers(Ctx& c, float now) {
        if (now - dropAt_ < 1.f) return;
        dropAt_ = now;
        const GameState& s = *c.s;
        static int peds[160];
        const int n = worldGetAllPeds(peds, 160);
        for (int i = 0; i < n; ++i) {
            const int e = peds[i];
            if (e == s.ped || !nat::entityExists(e) || nat::entityIsDead(e) || wasDropped(e)) continue;
            if (!isPolice(nat::pedType(e))) continue;
            float x, y, z; nat::entityCoords(e, x, y, z);
            const float dx = s.pos.x - x, dy = s.pos.y - y;
            if (dx * dx + dy * dy > 150.f * 150.f) continue;
            const bool inVeh = nat::pedInAnyVehicle(e, false);
            const int pv = inVeh ? nat::pedVehicle(e) : 0;
            const bool driver = inVeh && pv && nat::vehicleSeatPed(pv, -1) == e;
            if (!nat::pedInCombat(e, s.ped)) continue;
            if (nDropped_ < 64) dropped_[nDropped_++] = e;
            nat::clearPedTasks(e);
            if (driver) { nat::taskVehicleDriveWander(e, pv, 16.f, 786603); nat::setVehicleSiren(pv, false); }
            else if (!inVeh) nat::taskWanderStandard(e, 10.f, 10);
        }
    }
};

// ------------------------------------------------------------------ module
class WantedModule final : public IModule {
public:
    const char* name() const override { return "WantedLevel"; }

    void update(Ctx& c) override {
        hideHud(1);
        trackPlayer(c);
        delay_.update(c);
        const int lvl = delay_.holding() ? 0 : (delay_.searching() ? delay_.level() : c.s->wanted);
        if (delay_.holding()) lastLevel_ = 0;
        if (lvl != lastLevel_) {
            if (lvl > lastLevel_) { char b[24]; fmt(b, "Wanted level %d", lvl); c.notify->push("Wanted", b, NK_WARNING, 3.f); }
            else if (lvl == 0)    c.notify->push("Wanted", "You lost the cops", NK_INFO, 3.f);
            for (int i = 0; i < 6; ++i) if (i < lvl && i >= lastLevel_) { pop_[i].set(0.f); pop_[i].go(1.f, 0.22f, Ease::OutCubic); }
            lastLevel_ = lvl;
        }
        const bool evade = c.s->wantedEvading || delay_.searching();
        if (evade != lastEvading_) {
            lastEvading_ = evade;
            if (evade) c.notify->push("Wanted", "Searching for you - stay hidden", NK_WARNING, 3.f);
        }
        const bool on = lvl > 0;
        vis_.go(on ? 1.f : 0.f, on ? 0.2f : 0.5f, Ease::OutCubic);
        vis_.update(c.dt);
        for (Tween& t : pop_) t.update(c.dt);
        c.clusterBottom = 30.f + 71.5f * vis_.value;
    }

    void draw(Ctx& c) override {
        const float a = c.alpha(vis_.value);
        if (!c.fade(a)) return;
        Gfx& g = *c.g; const GameState& s = *c.s;
        const bool evade = s.wantedEvading || delay_.searching();
        const int lvl = delay_.holding() ? 0 : (delay_.searching() ? delay_.level() : s.wanted);
        const int slots = c.cfg->wantedSlots;
        hideHud(1);
        const float blink = evade ? (cosf(c.time * 7.f) <= 0.f ? 0.12f : 1.f) : 1.f;
        const int* col = evade ? kWhite : kRed;

        if (!evade && lvl > 0 && g.packHas("fl_glow_soft")) {
            const float p = 0.5f + 0.5f * sinf(c.time * 4.f);
            const int n = lvl < slots ? lvl : slots;
            for (int i = 0; i < n; ++i) {
                const float cx = 33.f + (float)i * 36.5f + 14.f, cy = 44.12f;
                const float sz = 28.f * (2.f + 0.25f * p);
                g.sprite("fl_glow_soft", A_TR, cx - sz * 0.5f, cy - sz * 0.5f, sz, sz, kRed[0], 24, 40, (int)((150.f + 105.f * p) * a));
            }
        }
        static const Pt kStar[10] = {
            {0.50f,0.00f},{0.62f,0.36f},{1.00f,0.38f},{0.70f,0.60f},{0.81f,1.00f},
            {0.50f,0.76f},{0.19f,1.00f},{0.30f,0.60f},{0.00f,0.38f},{0.38f,0.36f} };
        for (int i = 0; i < slots && i < lvl; ++i) {
            const float x = 33.f + (float)i * 36.5f;
            const float k = 0.8f + 0.2f * pop_[i < 5 ? i : 5].value;
            const float sz = 28.f * k, off = (28.f - sz) * 0.5f;
            const int al = (int)(255.f * a * blink);
            if (!g.sprite("fl_star_s", A_TR, x + off, 29.f + off, sz, sz, col[0], col[1], col[2], al) &&
                !g.png("star", A_TR, x + off, 29.f + off, sz, sz, col[0], col[1], col[2], al))
                g.polyFill(kStar, 10, A_TR, x + off, 29.f + off, sz, sz, col[0], col[1], col[2], al);
        }
        const bool flags[4] = { lookSame_ >= 8.f, vehSame_ >= 8.f, outfitSame_ >= 8.f, weaponOut_ };
        static const char* names[4] = { "fl_badge_aussehen", "fl_badge_fahrzeug", "fl_badge_outfit", "fl_badge_waffe" };
        int slot = 0;
        for (int i = 3; i >= 0; --i) {
            if (!flags[i]) continue;
            if (!g.sprite(names[i], A_TR, 33.5f + (float)slot * 34.f, 66.5f, 23.f, 23.f, 255, 255, 255, (int)(255.f * a)))
                g.png(names[i] + 3, A_TR, 33.5f + (float)slot * 34.f, 66.5f, 23.f, 23.f, 255, 255, 255, (int)(255.f * a));
            ++slot;
        }
    }

    void dispose(Ctx&) override { delay_.dispose(); }

private:
    RecognitionDelay delay_;
    Tween vis_{0.f}, pop_[6];
    int lastLevel_ = 0; bool lastEvading_ = false;
    uint32_t lookHash_ = 0, outfitHash_ = 0; int vehHandle_ = 0;
    float lookSame_ = 0.f, outfitSame_ = 0.f, vehSame_ = 0.f; bool weaponOut_ = false;

    // Fingerprints of how the player looks: when they stay unchanged for 8 s the police "recognise" it.
    void trackPlayer(Ctx& c) {
        const GameState& s = *c.s;
        const int p = s.ped;
        if (!p || !nat::entityExists(p)) return;
        uint32_t look = nat::entityModel(p), outfit = 17;
        static const int kHead[2] = { 0, 2 };
        for (int comp : kHead) look = look * 31u + (uint32_t)nat::pedDrawable(p, comp) * 7u + (uint32_t)nat::pedTexture(p, comp);
        static const int kBody[10] = { 1, 3, 4, 5, 6, 7, 8, 9, 10, 11 };
        for (int comp : kBody) outfit = outfit * 31u + (uint32_t)nat::pedDrawable(p, comp) * 7u + (uint32_t)nat::pedTexture(p, comp);
        static const int kProp[3] = { 0, 1, 2 };
        for (int prop : kProp) outfit = outfit * 31u + (uint32_t)nat::pedPropIndex(p, prop);
        if (look == lookHash_) lookSame_ += c.dt; else { lookHash_ = look; lookSame_ = 0.f; }
        if (outfit == outfitHash_) outfitSame_ += c.dt; else { outfitHash_ = outfit; outfitSame_ = 0.f; }
        const int v = s.vehicle;
        if (!v) { vehHandle_ = 0; vehSame_ = 0.f; }
        else if (v != vehHandle_) { vehHandle_ = v; vehSame_ = 0.f; }
        else vehSame_ += c.dt;
        weaponOut_ = !s.inVehicle && s.weapon != kWeaponUnarmed;
    }
};

WantedModule g_wanted;

} // namespace

IModule* modWanted() { return &g_wanted; }

} // namespace vi
