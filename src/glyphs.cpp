// glyphs.cpp - gamepad button sprites (port of Rendering.ButtonGlyphs). The WMI DualShock/DualSense
// probe is gone: GamepadIcons = PlayStation|PS selects PS glyphs, everything else (Xbox, Auto) selects Xbox.
#include "modules.h"

namespace vi {

bool drawPadButton(Ctx& c, int button, float cx, float cy, float size, int alpha255) {
    const char* pref = c.cfg->gamepadIcons;
    const bool ps = !_stricmp(pref, "PlayStation") || !_stricmp(pref, "PS");
    const char* base;
    switch (button) {
    case 1:  base = ps ? "fl_btn_ps_circle"   : "fl_btn_xb_b"; break;
    case 2:  base = ps ? "fl_btn_ps_triangle" : "fl_btn_xb_y"; break;
    default: base = ps ? "fl_btn_ps_cross"    : "fl_btn_xb_a"; break;
    }
    char small[40]; fmt(small, "%s_s", base);
    Gfx& g = *c.g;
    const char* use = g.packHas(small) ? small : (g.packHas(base) ? base : nullptr);
    if (!use) return false;
    const float s = floorf(size + 0.5f);
    return g.sprite(use, A_PX, floorf(cx - size / 2.f + 0.5f), floorf(cy - size / 2.f + 0.5f), s, s, 255, 255, 255, alpha255);
}

} // namespace vi
