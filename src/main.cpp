// main.cpp - Script Hook V entry points (.asi). No .NET, no WinForms, no GDI+, no WMI, no LemonUI.
#include <windows.h>
#include "main.h"          // Script Hook V SDK
#include "script.h"

static void keyHandler(DWORD key, WORD /*repeats*/, BYTE /*scanCode*/, BOOL /*isExtended*/, BOOL /*isWithAlt*/,
                       BOOL wasDownBefore, BOOL isUpNow) {
    if (!isUpNow && !wasDownBefore) vi::scriptKey(key, true);
}

static void scriptMain() {
    for (;;) {
        vi::scriptTick();
        scriptWait(0);
    }
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID /*reserved*/) {
    switch (reason) {
    case DLL_PROCESS_ATTACH:
        DisableThreadLibraryCalls(hModule);
        vi::scriptInit(hModule);
        scriptRegister(hModule, scriptMain);
        keyboardHandlerRegister(keyHandler);
        break;
    case DLL_PROCESS_DETACH:
        keyboardHandlerUnregister(keyHandler);
        scriptUnregister(hModule);
        break;
    }
    return TRUE;
}
