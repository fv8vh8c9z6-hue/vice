// gfx.h - 2D drawing on top of DRAW_RECT / DRAW_SPRITE / text natives.
// Layout units are "1080p design pixels" scaled by Height/1080 * UIScale (port of Rendering.Layout / Gfx).
#pragma once
#include "util.h"

namespace vi {

enum Anchor : int { A_TL = 0, A_TR = 1, A_BL = 2, A_BR = 3, A_C = 4, A_TC = 5, A_BC = 6, A_PX = 7 };
enum TextAlign : int { T_LEFT = 0, T_CENTER = 1, T_RIGHT = 2 };

struct Layout {
    int   width = 1920, height = 1080;
    float safeZone = 1.f;
    bool  respectSafeZone = true;
    float uiScale = 1.f;
    float unit() const { return ((float)height / 1080.f) * uiScale; }
    float marginX() const { return respectSafeZone ? (1.f - safeZone) * 0.5f * (float)width : 0.f; }
    float marginY() const { return respectSafeZone ? (1.f - safeZone) * 0.5f * (float)height : 0.f; }
    // Resolves a box to normalized top-left (x,y) and size (w,h).
    void resolve(int anchor, float x, float y, float w, float h, float& ox, float& oy, float& ow, float& oh) const;
    float normX(float u) const { return (u * unit()) / (float)width; }
    float normY(float u) const { return (u * unit()) / (float)height; }
};

struct Pt { float x, y; };

class Gfx {
public:
    Layout L;
    float  textPxPerScale = 64.f;
    bool   debugBoxes = false;
    int    rectCount = 0, maxRects = 450, dropped = 0, peakRects = 0;

    static constexpr const char* kDict = "vivisionhud";

    void init(int budget, float textPx);
    // Call once per frame before any drawing.
    void beginFrame(float uiScale, bool respectSafeZone);
    void release();                       // un-request the dictionary

    // --- primitives ---
    void rect(int anchor, float x, float y, float w, float h, int r, int g, int b, int a);
    void rectN(float x, float y, float w, float h, int r, int g, int b, int a);   // normalized top-left box
    void frame(int anchor, float x, float y, float w, float h, float thick, int r, int g, int b, int a);
    // font: GTA font id; size in design px; align: TextAlign. shadow/outline flags.
    void text(const char* s, int anchor, int align, float x, float y, float px, int font,
              int r, int g, int b, int a, bool shadow = true, bool outline = false);
    float textWidth(const char* s, float px, int font);                           // design px

    // --- sprites (vivisionhud) ---
    bool packReady() const { return packLoaded_; }
    bool packHas(const char* tex);                                                // exact texture name
    // Draws texture `tex` (exact name) stretched into the box.
    bool sprite(const char* tex, int anchor, float x, float y, float w, float h, int r, int g, int b, int a);
    // Draws icon `name` (without fl_ prefix) choosing _xs/_s/base by the pixel size, like Gfx.PackPick.
    bool icon(const char* name, int anchor, float x, float y, float w, float h, int r, int g, int b, int a);
    // Filled disc (diameter in design px): fl_circle_* sprite or run-length rect fallback.
    void disc(int anchor, float x, float y, float d, int r, int g, int b, int a);
    // Rounded rectangle fill (rect strips, radius in design px).
    void roundFill(int anchor, float x, float y, float w, float h, float radius, int r, int g, int b, int a);
    // Even-odd polygon fill; pts are 0..1 inside the box.
    void polyFill(const Pt* pts, int n, int anchor, float x, float y, float w, float h, int r, int g, int b, int a);
    // Ring (arc progress) built from short rect strips: fraction 0..1 clockwise from 12 o'clock.
    void ringArc(float cxPx, float cyPx, float rOuter, float rInner, float fraction, int r, int g, int b, int a);

    // Sprite from any dictionary (requested on first use, never released until release()).
    bool spriteIn(const char* dict, const char* tex, int anchor, float x, float y, float w, float h, int r, int g, int b, int a);
    // PNG fallback (Script Hook V createTexture/drawTexture): <scripts>/ViceInterface/<name>.png, used when the
    // vivisionhud pack does not have the icon. Textures are created once, ids cached in a fixed table.
    bool png(const char* name, int anchor, float x, float y, float w, float h, int r, int g, int b, int a);
    bool over();   // budget bookkeeping: true == drop this command

private:
    struct SizeEntry { uint32_t hash; float size; bool used; };
    static constexpr int kCache = 1024;
    SizeEntry cache_[kCache];
    bool packRequested_ = false, packLoaded_ = false;
    struct DictSlot { char name[32]; bool loaded; };
    DictSlot dicts_[12]; int nDicts_ = 0;
    struct PngSlot { char name[40]; int id; int used; };
    PngSlot png_[72]; int nPng_ = 0;
    void   updatePack();
    float  texSize(const char* tex);
    void   pixelBox(int anchor, float x, float y, float w, float h, int& px, int& py, int& pw, int& ph);
    bool   drawPx(const char* tex, int px, int py, int pw, int ph, int r, int g, int b, int a);
    void   outlineN(float x, float y, float w, float h);
};

} // namespace vi
