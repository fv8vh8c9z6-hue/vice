// script.h - module host (port of Core.ModScript): per-frame update/draw, failure guard, overlay, key handling.
#pragma once
#include <windows.h>

namespace vi {
void scriptInit(HMODULE self);      // locate ini, load config, create modules
void scriptTick();                  // one frame (called from the SHV script fiber after every WAIT(0))
void scriptKey(unsigned long vk, bool down);
void scriptShutdown();              // dispose modules, restore game state (script thread only)
}
