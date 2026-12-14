#include "main.h"

#include <cstdio>

namespace {
void scriptMain() {
    logLine("XZH VI: loader proof initialized.");

    char details[160]{};
    std::snprintf(
        details,
        sizeof(details),
        "XZH VI: runtime detected; ViceHook=0x%06X, game timestamp=%u.",
        static_cast<unsigned int>(getHookVersion()),
        static_cast<unsigned int>(getGameVersion())
    );
    logLine(details);

    // Keep the script fiber alive without changing game state.
    for (;;) {
        WAIT(1000);
    }
}
} // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        scriptRegister(module, scriptMain);
    } else if (reason == DLL_PROCESS_DETACH) {
        scriptUnregister(module);
    }
    return TRUE;
}
