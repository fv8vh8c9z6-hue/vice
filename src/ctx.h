// ctx.h - shared per-frame context (port of Core.Ctx).
#pragma once
#include "config.h"
#include "gfx.h"
#include "state.h"
#include "notify.h"

namespace vi {

struct Ctx {
    Config*            cfg = nullptr;
    Gfx*               g = nullptr;
    GameState*         s = nullptr;
    NotificationQueue* notify = nullptr;
    float dt = 0.f;
    float time = 0.f;                 // seconds since script start
    float clusterBottom = 30.f;       // bottom edge of the top-right cluster (design px)
    float moneyH = 0.f;
    float moneyPing = 0.f;
    bool  wheelOpen = false;
    bool  phoneOut = false;

    bool  fade(float a) const { return a > 0.003f; }
    float alpha(float a) const { if (cfg->animations) return a; return a > 0.5f ? 1.f : 0.f; }
};

} // namespace vi
