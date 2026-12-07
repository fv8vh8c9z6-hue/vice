// modules.h - HUD module interface and the module classes (one file per module).
#pragma once
#include "ctx.h"

namespace vi {

struct IModule {
    virtual ~IModule() = default;
    virtual const char* name() const = 0;
    virtual void init(Ctx&) {}
    virtual void update(Ctx&) {}
    virtual void draw(Ctx&) {}
    virtual void dispose(Ctx&) {}
};

// Hide a native HUD component for this frame (HIDE_HUD_COMPONENT_THIS_FRAME).
void hideHud(int component);

// ---- factories (modules are static objects inside their .cpp files; no heap) ----
IModule* modHud();
IModule* modMoney();
IModule* modWanted();
IModule* modAmmo();
IModule* modMinimap();
IModule* modVehicle();
IModule* modNavigation();
IModule* modFuel();
IModule* modRadio();
IModule* modWheel();
IModule* modInteraction();

// Geometry of the native radar frame, published by the minimap module (design: screen pixels).
struct RadarGeom { bool shown = false; float x = 0, y = 0, w = 0, h = 0, stroke = 0, naviLift = 0; };
RadarGeom& radarGeom();
bool minimapBarsGate();                           // radar is ready: scaleform bars may be touched
void minimapKeepBarsHidden();                     // call every frame while HUD is active

// Gamepad button picture (A=0, B=1, Y=2) from the pack; false when the textures are missing. cx/cy/size in pixels.
bool drawPadButton(Ctx& c, int button, float cx, float cy, float size, int alpha255);

// shared formatting helpers
void formatDistance(char* out, size_t n, float meters, bool metric);

// Cross-module hooks (kept as plain functions: modules never hold pointers to each other).
bool radioShowing();                              // radio carousel currently on screen (radio.cpp)
bool fuelAtStation();                             // player stands at a pump, money row hidden (fuel.cpp)
bool  fuelUses(int vehicle);                      // vehicle burns fuel (not bikes w/o engine, boats, etc. - fuel.cpp)
float fuelLevelOf(int vehicle);                   // 0..1 for the HUD gauge (fuel.cpp)
void moneyPing();                                 // show the money rows for a few seconds

} // namespace vi
