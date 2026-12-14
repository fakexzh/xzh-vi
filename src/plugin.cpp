#include "main.h"

#include <cstdio>

namespace {
constexpr char kPluginVersion[] = "0.2.0";
constexpr char kProtocolVersion[] = "1";

void logRuntimeReport() {
    char line[256]{};
    char layer[160]{};
    char patterns[192]{};
    char logPath[MAX_PATH]{};

    std::snprintf(
        line,
        sizeof(line),
        "XZH VI: initialized; plugin=%s, protocol=%s, ViceHook=0x%06X, game timestamp=%u, natives=%d.",
        kPluginVersion,
        kProtocolVersion,
        static_cast<unsigned int>(getHookVersion()),
        static_cast<unsigned int>(getGameVersion()),
        static_cast<int>(getNativeCount())
    );
    logLine(line);

    if (getLayerName(layer, static_cast<int>(sizeof(layer))) > 0) {
        std::snprintf(line, sizeof(line), "XZH VI: runtime layer: %s.", layer);
        logLine(line);
    } else {
        logLine("XZH VI: runtime layer name unavailable.");
    }

    if (getPatterns(patterns, static_cast<int>(sizeof(patterns))) > 0) {
        std::snprintf(line, sizeof(line), "XZH VI: engine pattern report: %s.", patterns);
        logLine(line);
    } else {
        logLine("XZH VI: engine pattern report unavailable.");
    }

    if (getLogPath(logPath, static_cast<int>(sizeof(logPath))) > 0) {
        std::snprintf(line, sizeof(line), "XZH VI: ViceHook log: %s.", logPath);
        logLine(line);
    }
}

void scriptMain() {
    logLine("XZH VI: runtime diagnostics starting.");
    logRuntimeReport();
    logLine("XZH VI: runtime diagnostics complete.");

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
