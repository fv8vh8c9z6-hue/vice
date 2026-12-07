#include "gfx.h"
#include "nat.h"
#include "config.h"

namespace vi {

static inline int clampA(int a) { return a < 0 ? 0 : (a > 255 ? 255 : a); }

void Layout::resolve(int anchor, float x, float y, float w, float h, float& ox, float& oy, float& ow, float& oh) const {
    if (anchor == A_PX) {
        ox = x / (float)width; oy = y / (float)height; ow = w / (float)width; oh = h / (float)height; return;
    }
    const float u = unit();
    const float pw = w * u, ph = h * u;
    float px, py;
    const float W = (float)width, H = (float)height;
    switch (anchor) {
    case A_TR: px = W - marginX() - x * u - pw; py = marginY() + y * u; break;
    case A_BL: px = marginX() + x * u;          py = H - marginY() - y * u - ph; break;
    case A_BR: px = W - marginX() - x * u - pw; py = H - marginY() - y * u - ph; break;
    case A_C:  px = W * 0.5f + x * u - pw * 0.5f; py = H * 0.5f + y * u - ph * 0.5f; break;
    case A_TC: px = W * 0.5f + x * u - pw * 0.5f; py = marginY() + y * u; break;
    case A_BC: px = W * 0.5f + x * u - pw * 0.5f; py = H - marginY() - y * u - ph; break;
    default:   px = marginX() + x * u;          py = marginY() + y * u; break;
    }
    ox = px / W; oy = py / H; ow = pw / W; oh = ph / H;
}

void Gfx::init(int budget, float textPx) {
    maxRects = budget; textPxPerScale = textPx;
    for (auto& e : cache_) e.used = false;
}

void Gfx::beginFrame(float uiScale, bool respectSafeZone) {
    rectCount = 0;
    for (int i = 0; i < nPng_; ++i) png_[i].used = 0;
    int w = 0, h = 0;
    nat::getActualScreenResolution(&w, &h);
    if (w > 0 && h > 0) { L.width = w; L.height = h; }
    L.safeZone = nat::getSafeZoneSize();
    L.uiScale = uiScale;
    L.respectSafeZone = respectSafeZone;
    updatePack();
}

void Gfx::updatePack() {
    if (!packRequested_) { nat::requestTextureDict(kDict); packRequested_ = true; }
    bool l = nat::hasTextureDictLoaded(kDict);
    if (l != packLoaded_) { packLoaded_ = l; for (auto& e : cache_) e.used = false; }
}

bool Gfx::spriteIn(const char* dict, const char* tex, int anchor, float x, float y, float w, float h, int r, int g, int b, int a) {
    if (a <= 0) return true;
    DictSlot* d = nullptr;
    for (int i = 0; i < nDicts_; ++i) if (!strcmp(dicts_[i].name, dict)) { d = &dicts_[i]; break; }
    if (!d) {
        if (nDicts_ >= 12) return false;
        d = &dicts_[nDicts_++]; copyz(d->name, dict); d->loaded = false;
        nat::requestTextureDict(dict);
    }
    if (!d->loaded) { d->loaded = nat::hasTextureDictLoaded(dict); if (!d->loaded) return false; }
    float nx, ny, nw, nh;
    L.resolve(anchor, x, y, w, h, nx, ny, nw, nh);
    if (over()) return true;
    nat::drawSprite(dict, tex, nx + nw * 0.5f, ny + nh * 0.5f, nw, nh, 0.f, r, g, b, clampA(a));
    return true;
}

void Gfx::release() {
    for (int i = 0; i < nDicts_; ++i) nat::releaseTextureDict(dicts_[i].name);
    nDicts_ = 0;
    if (packRequested_) nat::releaseTextureDict(kDict);
    packRequested_ = false; packLoaded_ = false;
}

bool Gfx::over() {
    if (rectCount >= maxRects) { ++dropped; return true; }
    ++rectCount;
    if (rectCount > peakRects) peakRects = rectCount;
    return false;
}

void Gfx::outlineN(float x, float y, float w, float h) {
    const float ix = 1.f / (float)L.width, iy = 1.f / (float)L.height;
    nat::drawRect(x + w * 0.5f, y, w, iy, 255, 0, 255, 200);
    nat::drawRect(x + w * 0.5f, y + h, w, iy, 255, 0, 255, 200);
    nat::drawRect(x, y + h * 0.5f, ix, h, 255, 0, 255, 200);
    nat::drawRect(x + w, y + h * 0.5f, ix, h, 255, 0, 255, 200);
}

void Gfx::rect(int anchor, float x, float y, float w, float h, int r, int g, int b, int a) {
    if (a <= 0) return;
    float nx, ny, nw, nh;
    L.resolve(anchor, x, y, w, h, nx, ny, nw, nh);
    if (over()) return;
    nat::drawRect(nx + nw * 0.5f, ny + nh * 0.5f, nw, nh, r, g, b, clampA(a));
    if (debugBoxes) outlineN(nx, ny, nw, nh);
}

void Gfx::rectN(float x, float y, float w, float h, int r, int g, int b, int a) {
    if (a <= 0 || over()) return;
    nat::drawRect(x + w * 0.5f, y + h * 0.5f, w, h, r, g, b, clampA(a));
}

void Gfx::frame(int anchor, float x, float y, float w, float h, float t, int r, int g, int b, int a) {
    float nx, ny, nw, nh;
    L.resolve(anchor, x, y, w, h, nx, ny, nw, nh);
    const float tx = L.normX(t), ty = L.normY(t);
    rectN(nx, ny, nw, ty, r, g, b, a);
    rectN(nx, ny + nh - ty, nw, ty, r, g, b, a);
    rectN(nx, ny + ty, tx, nh - 2.f * ty, r, g, b, a);
    rectN(nx + nw - tx, ny + ty, tx, nh - 2.f * ty, r, g, b, a);
}

void Gfx::text(const char* s, int anchor, int align, float x, float y, float px, int font,
               int r, int g, int b, int a, bool shadow, bool outline) {
    if (!s || !*s || a <= 0) return;
    const float sc = (px / textPxPerScale) * L.uiScale;
    float nx, ny, nw, nh;
    L.resolve(anchor, x, y, 0.f, 0.f, nx, ny, nw, nh);
    nat::setTextFont(font);
    nat::setTextScale(sc, sc);
    nat::setTextColour(r, g, b, clampA(a));
    if (shadow) nat::setTextDropShadow();
    if (outline) nat::setTextOutline();
    if (align == T_RIGHT)       { nat::setTextJustification(2); nat::setTextWrap(0.f, nx); }
    else if (align == T_CENTER) { nat::setTextJustification(0); nat::setTextCentre(true); }
    else                        { nat::setTextJustification(1); }
    nat::beginText("STRING");
    nat::addTextSubstring(s);
    nat::endText(nx, ny);
}

float Gfx::textWidth(const char* s, float px, int font) {
    if (!s || !*s) return 0.f;
    const float sc = (px / textPxPerScale) * L.uiScale;
    nat::setTextFont(font);
    nat::setTextScale(sc, sc);
    nat::beginTextWidth("STRING");
    nat::addTextSubstring(s);
    return (nat::endTextWidth(true) * (float)L.width) / L.unit();
}

// ---------------------------------------------------------------- sprites
float Gfx::texSize(const char* tex) {
    if (!packLoaded_) return 0.f;
    const uint32_t h = hashStr(tex) | 1u;
    uint32_t i = h & (kCache - 1);
    for (int probe = 0; probe < kCache; ++probe, i = (i + 1) & (kCache - 1)) {
        SizeEntry& e = cache_[i];
        if (!e.used) {
            float x = 0.f, y = 0.f;
            nat::getTextureResolution(kDict, tex, x, y);
            e.used = true; e.hash = h;
            e.size = (x <= 4.f || y <= 4.f) ? 0.f : (x > y ? x : y);
            return e.size;
        }
        if (e.hash == h) return e.size;
    }
    return 0.f;   // cache full (cannot happen: ~280 textures in a 1024 table)
}

bool Gfx::packHas(const char* tex) { return texSize(tex) > 0.f; }

void Gfx::pixelBox(int anchor, float x, float y, float w, float h, int& px, int& py, int& pw, int& ph) {
    float nx, ny, nw, nh;
    L.resolve(anchor, x, y, w, h, nx, ny, nw, nh);
    px = (int)floorf(nx * L.width + 0.5f);
    py = (int)floorf(ny * L.height + 0.5f);
    pw = (int)floorf(nw * L.width + 0.5f);  if (pw < 1) pw = 1;
    ph = (int)floorf(nh * L.height + 0.5f); if (ph < 1) ph = 1;
}

bool Gfx::drawPx(const char* tex, int px, int py, int pw, int ph, int r, int g, int b, int a) {
    if (over()) return true;
    nat::drawSprite(kDict, tex,
        ((float)px + (float)pw * 0.5f) / (float)L.width, ((float)py + (float)ph * 0.5f) / (float)L.height,
        (float)pw / (float)L.width, (float)ph / (float)L.height, 0.f, r, g, b, clampA(a));
    return true;
}

bool Gfx::sprite(const char* tex, int anchor, float x, float y, float w, float h, int r, int g, int b, int a) {
    if (a <= 0) return true;
    if (!packHas(tex)) return false;
    int px, py, pw, ph;
    pixelBox(anchor, x, y, w, h, px, py, pw, ph);
    return drawPx(tex, px, py, pw, ph, r, g, b, a);
}

bool Gfx::png(const char* name, int anchor, float x, float y, float w, float h, int r, int g, int b, int a) {
    if (a <= 0) return true;
    PngSlot* s = nullptr;
    for (int i = 0; i < nPng_; ++i) if (!strcmp(png_[i].name, name)) { s = &png_[i]; break; }
    if (!s) {
        if (nPng_ >= 72) return false;
        s = &png_[nPng_++]; copyz(s->name, name); s->used = 0;
        char path[300]; fmt(path, "%sViceInterface/%s.png", configDir(), name);
        s->id = createTexture(path);
    }
    if (s->id < 0 || s->used >= 60) return false;
    int px, py, pw, ph;
    pixelBox(anchor, x, y, w, h, px, py, pw, ph);
    if (over()) return true;
    const float H = (float)L.height;
    drawTexture(s->id, s->used++, 1000, 50,
        (float)pw / H, (float)ph / H, 0.5f, 0.5f,
        ((float)px + (float)pw * 0.5f) / (float)L.width, ((float)py + (float)ph * 0.5f) / H,
        0.f, (float)L.width / H,
        (float)r / 255.f, (float)g / 255.f, (float)b / 255.f, (float)clampA(a) / 255.f);
    return true;
}

bool Gfx::icon(const char* name, int anchor, float x, float y, float w, float h, int r, int g, int b, int a) {
    if (a <= 0) return true;
    if (!packLoaded_) return png(name, anchor, x, y, w, h, r, g, b, a);
    int px, py, pw, ph;
    pixelBox(anchor, x, y, w, h, px, py, pw, ph);
    const int need = pw > ph ? pw : ph;
    char tex[64];
    static const char* suffix[3] = { "_xs", "_s", "" };
    for (int i = 0; i < 3; ++i) {
        fmt(tex, "fl_%s%s", name, suffix[i]);
        const float sz = texSize(tex);
        if (sz <= 0.f) continue;
        const float ratio = sz / (float)need;
        if (ratio >= 0.9f && ratio <= 2.2f) return drawPx(tex, px, py, pw, ph, r, g, b, a);
    }
    return png(name, anchor, x, y, w, h, r, g, b, a);
}

void Gfx::disc(int anchor, float x, float y, float d, int r, int g, int b, int a) {
    if (a <= 0) return;
    int px, py, pw, ph;
    pixelBox(anchor, x, y, d, d, px, py, pw, ph);
    if (pw < 5) { rectN((float)px / L.width, (float)py / L.height, (float)pw / L.width, (float)ph / L.height, r, g, b, a); return; }
    if (packLoaded_) {
        static const char* names[5] = { "fl_circle_xxs", "fl_circle_xs", "fl_circle_s", "fl_g_disc", "fl_circle" };
        const int need = pw > ph ? pw : ph;
        for (const char* n : names) {
            const float sz = texSize(n);
            if (sz <= 0.f) continue;
            const float ratio = sz / (float)need;
            if (ratio >= 0.9f && ratio <= 2.2f) { drawPx(n, px, py, pw, ph, r, g, b, a); return; }
        }
    }
    roundFill(anchor, x, y, d, d, anchor == A_PX ? d * 0.5f / L.unit() : d * 0.5f, r, g, b, a);
}

void Gfx::roundFill(int anchor, float x, float y, float w, float h, float radius, int r, int g, int b, int a) {
    if (a <= 0) return;
    int px, py, pw, ph;
    pixelBox(anchor, x, y, w, h, px, py, pw, ph);
    float rad = radius * L.unit();
    const float maxr = 0.5f * (float)(pw < ph ? pw : ph);
    if (rad > maxr) rad = maxr;
    // rows of ~2 px, capped to 48 strips per shape to protect the draw budget
    int step = 2;
    if (ph / step > 48) step = (ph + 47) / 48;
    const float iw = 1.f / (float)L.width, ih = 1.f / (float)L.height;
    for (int row = 0; row < ph; row += step) {
        const int rh = (row + step <= ph) ? step : ph - row;
        const float cy = (float)row + 0.5f * (float)rh;
        float inset = 0.f;
        if (cy < rad)               { const float dy = rad - cy;              inset = rad - sqrtf(fmaxf(0.f, rad * rad - dy * dy)); }
        else if (cy > (float)ph - rad) { const float dy = cy - ((float)ph - rad); inset = rad - sqrtf(fmaxf(0.f, rad * rad - dy * dy)); }
        const float x0 = (float)px + inset, x1 = (float)(px + pw) - inset;
        if (x1 - x0 < 1.f) continue;
        rectN(x0 * iw, (float)(py + row) * ih, (x1 - x0) * iw, (float)rh * ih, r, g, b, a);
    }
}

void Gfx::polyFill(const Pt* pts, int n, int anchor, float x, float y, float w, float h, int r, int g, int b, int a) {
    if (a <= 0 || n < 3 || n > 16) return;
    int px, py, pw, ph;
    pixelBox(anchor, x, y, w, h, px, py, pw, ph);
    int step = 1;
    if (ph / step > 40) step = (ph + 39) / 40;
    const float iw = 1.f / (float)L.width, ih = 1.f / (float)L.height;
    for (int row = 0; row < ph; row += step) {
        const float yy = ((float)row + 0.5f * (float)step) / (float)ph;
        float xs[16]; int cnt = 0;
        for (int i = 0; i < n; ++i) {
            const Pt& p0 = pts[i]; const Pt& p1 = pts[(i + 1) % n];
            if ((p0.y <= yy && p1.y > yy) || (p1.y <= yy && p0.y > yy)) {
                const float t = (yy - p0.y) / (p1.y - p0.y);
                if (cnt < 16) xs[cnt++] = p0.x + t * (p1.x - p0.x);
            }
        }
        for (int i = 1; i < cnt; ++i) { float v = xs[i]; int j = i - 1; while (j >= 0 && xs[j] > v) { xs[j + 1] = xs[j]; --j; } xs[j + 1] = v; }
        for (int i = 0; i + 1 < cnt; i += 2) {
            const float x0 = (float)px + xs[i] * (float)pw, x1 = (float)px + xs[i + 1] * (float)pw;
            if (x1 - x0 < 0.5f) continue;
            const int rh = (row + step <= ph) ? step : ph - row;
            rectN(x0 * iw, (float)(py + row) * ih, (x1 - x0) * iw, (float)rh * ih, r, g, b, a);
        }
    }
}

void Gfx::ringArc(float cx, float cy, float ro, float ri, float frac, int r, int g, int b, int a) {
    // Fallback progress ring: radial dashes in pixels (center/radii in design px, TL anchored).
    if (frac <= 0.f || a <= 0) return;
    frac = clamp01(frac);
    const int segs = 40;
    const int lit = (int)ceilf(frac * (float)segs);
    const float u = L.unit();
    const float rm = (ro + ri) * 0.5f * u, th = (ro - ri) * u;
    float cxp = L.marginX() + cx * u, cyp = L.marginY() + cy * u;
    for (int i = 0; i < lit; ++i) {
        const float ang = ((float)i + 0.5f) / (float)segs * 6.2831853f - 1.5707963f;
        const float sx = cxp + cosf(ang) * rm, sy = cyp + sinf(ang) * rm;
        rectN((sx - th * 0.5f) / (float)L.width, (sy - th * 0.5f) / (float)L.height, th / (float)L.width, th / (float)L.height, r, g, b, a);
    }
}

} // namespace vi
