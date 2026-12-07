// notify.h - toast queue (port of Modules.Notifications.NotificationQueue). Fixed-size, no heap.
#pragma once
#include "anim.h"

namespace vi {

class Gfx;
struct Ctx;

enum NoteKind { NK_INFO = 0, NK_ITEM, NK_MONEY, NK_WARNING, NK_MISSION };

struct Note {
    char  title[32] = "";
    char  text[72] = "";
    int   kind = 0;
    float age = 0.f, life = 4.f;
    Tween alpha{0.f}, slide{0.f};
};

class NotificationQueue {
public:
    bool enabled = true;
    void push(const char* title, const char* text, int kind = NK_INFO, float life = 4.f);
    void update(float dt);
    void draw(Gfx& g, const Ctx& c);
    void clear();
private:
    static constexpr int kPending = 13, kActive = 3;
    Note pending_[kPending]; int pHead_ = 0, pCount_ = 0;
    Note active_[kActive];   int aCount_ = 0;
};

} // namespace vi
