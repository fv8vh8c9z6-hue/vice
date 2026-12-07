#include "notify.h"
#include "ctx.h"

namespace vi {

void NotificationQueue::push(const char* title, const char* text, int kind, float life) {
    if (!enabled) return;
    for (int i = 0; i < aCount_; ++i)
        if (streq(active_[i].text, text) && streq(active_[i].title, title)) { active_[i].age = 0.f; return; }
    for (int i = 0; i < pCount_; ++i)
        if (streq(pending_[(pHead_ + i) % kPending].text, text) && streq(pending_[(pHead_ + i) % kPending].title, title)) return;
    if (pCount_ >= 12) { pHead_ = (pHead_ + 1) % kPending; --pCount_; }   // drop the oldest
    Note& n = pending_[(pHead_ + pCount_) % kPending];
    n = Note();
    copyz(n.title, title); copyz(n.text, text);
    n.kind = kind; n.life = life;
    ++pCount_;
}

void NotificationQueue::update(float dt) {
    while (aCount_ < kActive && pCount_ > 0) {
        Note& n = active_[aCount_++];
        n = pending_[pHead_];
        pHead_ = (pHead_ + 1) % kPending; --pCount_;
        n.alpha.go(1.f, 0.25f, Ease::OutCubic);
        n.slide.go(1.f, 0.3f, Ease::OutCubic);
    }
    for (int i = aCount_ - 1; i >= 0; --i) {
        Note& n = active_[i];
        n.age += dt;
        if (n.age > n.life) n.alpha.go(0.f, 0.3f, Ease::InCubic);
        n.alpha.update(dt); n.slide.update(dt);
        if (n.age > n.life && n.alpha.value <= 0.01f && !n.alpha.running) {
            for (int j = i; j + 1 < aCount_; ++j) active_[j] = active_[j + 1];
            --aCount_;
        }
    }
}

void NotificationQueue::draw(Gfx& g, const Ctx& c) {
    float y = 150.f;
    for (int i = 0; i < aCount_; ++i) {
        const Note& n = active_[i];
        const float a = c.alpha(n.alpha.value);
        const float off = (1.f - n.slide.value) * -40.f;
        const bool warn = n.kind == NK_WARNING;
        const int ar = warn ? 226 : 255, ag = warn ? 70 : 255, ab = warn ? 70 : 255;
        const bool hasTitle = n.title[0] != 0;
        const float h = hasTitle ? 78.f : 52.f;
        g.rect(A_TL, 48.f + off, y, 440.f, h, 8, 8, 10, (int)(150.f * a));
        g.rect(A_TL, 48.f + off, y, 4.f, h, ar, ag, ab, (int)(230.f * a));
        float ty = y + 8.f;
        if (hasTitle) {
            char up[32]; upperz(up, n.title);
            g.text(up, A_TL, T_LEFT, 68.f + off, ty, 20.f, 0, 255, 255, 255, (int)(235.f * a), true, false);
            ty += 26.f;
        }
        g.text(n.text, A_TL, T_LEFT, 68.f + off, ty + (hasTitle ? 0.f : 4.f), 24.f, 0, 255, 255, 255, (int)(210.f * a), true, false);
        y += h + 8.f;
    }
}

void NotificationQueue::clear() { pHead_ = pCount_ = aCount_ = 0; }

} // namespace vi
