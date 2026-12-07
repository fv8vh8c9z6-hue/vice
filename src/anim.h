// anim.h - Tween + easing (port of Animation.Tween / Animation.Easing).
#pragma once
#include "util.h"

namespace vi {

enum class Ease : uint8_t { Linear = 0, OutCubic, InCubic, InOutCubic, OutQuad, InOutQuad, OutBack };

inline float easeApply(Ease e, float t) {
    if (t <= 0.f) return 0.f;
    if (t >= 1.f) return 1.f;
    switch (e) {
    case Ease::OutCubic:   { float u = 1.f - t; return 1.f - u * u * u; }
    case Ease::InCubic:    return t * t * t;
    case Ease::InOutCubic: { if (t < 0.5f) return 4.f * t * t * t; float u = -2.f * t + 2.f; return 1.f - (u * u * u) / 2.f; }
    case Ease::OutQuad:    return 1.f - (1.f - t) * (1.f - t);
    case Ease::InOutQuad:  { if (t < 0.5f) return 2.f * t * t; float u = -2.f * t + 2.f; return 1.f - (u * u) / 2.f; }
    case Ease::OutBack:    { float u = t - 1.f; return 1.f + 2.70158f * u * u * u + 1.70158f * u * u; }
    default:               return t;
    }
}

struct Tween {
    float value = 0.f, from = 0.f, to = 0.f, elapsed = 0.f, duration = 0.f;
    Ease  ease = Ease::Linear;
    bool  running = false;

    Tween() = default;
    explicit Tween(float v) : value(v), from(v), to(v) {}
    void set(float v) { value = from = to = v; running = false; }
    void go(float target, float dur, Ease e = Ease::OutCubic) {
        if (dur <= 0.f) { set(target); return; }
        if (running && absf(target - to) < 1e-6f) return;
        if (!running && absf(target - value) < 1e-6f) { to = target; return; }
        from = value; to = target; duration = dur; elapsed = 0.f; ease = e; running = true;
    }
    void update(float dt) {
        if (!running) return;
        elapsed += dt;
        float t = elapsed / duration;
        if (t >= 1.f) { value = to; running = false; return; }
        value = from + (to - from) * easeApply(ease, t);
    }
};

// ColorMath.Lerp equivalent
inline int lerpi(int a, int b, float t) { return (int)(a + (b - a) * clamp01(t) + 0.5f); }

} // namespace vi
