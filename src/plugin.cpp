#include "main.h"
#include "net.hpp"

#include <cstdio>
#include <cstring>

namespace {
constexpr char kPluginVersion[] = "0.4.0";
constexpr char kProtocolVersion[] = "1";

enum class MenuPage {
    Home,
    Multiplayer,
    HostSession,
    JoinSession,
    Players,
    Settings,
    Diagnostics
};

constexpr uint32_t kPanel = 0x101820E8;
constexpr uint32_t kPanelAlt = 0x1B2834E8;
constexpr uint32_t kAccent = 0x36B6A5FF;
constexpr uint32_t kText = 0xF1F5F9FF;
constexpr uint32_t kMuted = 0x9BAAB8FF;
constexpr uint32_t kSelected = 0x36B6A544;

HMODULE g_pluginModule = nullptr;
bool g_menuOpen = false;
bool g_showHints = true;
int g_selected = 0;
int g_maxPlayers = 4;
int g_uiScale = 100;
MenuPage g_page = MenuPage::Home;

const char* const kHomeItems[] = {
    "Multiplayer",
    "Host Session",
    "Join Session",
    "Players",
    "Settings",
    "Diagnostics",
    "Close Menu"
};
const char* const kMultiplayerItems[] = {
    "Host Session",
    "Join Session",
    "Players",
    "Back"
};
const char* const kHostItems[] = {
    "Create Session",
    "Maximum Players",
    "Back"
};
const char* const kJoinItems[] = {
    "Enter Invite Code",
    "Join Session",
    "Back"
};
const char* const kPlayersItems[] = {
    "Refresh Player List",
    "Back"
};
const char* const kSettingsItems[] = {
    "Menu Scale",
    "Control Hints",
    "F4 Menu Key",
    "Back"
};
const char* const kDiagnosticsItems[] = {
    "Runtime Information",
    "Back"
};

int itemCount() {
    switch (g_page) {
    case MenuPage::Home: return static_cast<int>(sizeof(kHomeItems) / sizeof(kHomeItems[0]));
    case MenuPage::Multiplayer: return static_cast<int>(sizeof(kMultiplayerItems) / sizeof(kMultiplayerItems[0]));
    case MenuPage::HostSession: return static_cast<int>(sizeof(kHostItems) / sizeof(kHostItems[0]));
    case MenuPage::JoinSession: return static_cast<int>(sizeof(kJoinItems) / sizeof(kJoinItems[0]));
    case MenuPage::Players: return static_cast<int>(sizeof(kPlayersItems) / sizeof(kPlayersItems[0]));
    case MenuPage::Settings: return static_cast<int>(sizeof(kSettingsItems) / sizeof(kSettingsItems[0]));
    case MenuPage::Diagnostics: return static_cast<int>(sizeof(kDiagnosticsItems) / sizeof(kDiagnosticsItems[0]));
    }
    return 0;
}

const char* itemLabel(int index) {
    switch (g_page) {
    case MenuPage::Home: return kHomeItems[index];
    case MenuPage::Multiplayer: return kMultiplayerItems[index];
    case MenuPage::HostSession: return kHostItems[index];
    case MenuPage::JoinSession: return kJoinItems[index];
    case MenuPage::Players: return kPlayersItems[index];
    case MenuPage::Settings: return kSettingsItems[index];
    case MenuPage::Diagnostics: return kDiagnosticsItems[index];
    }
    return "";
}

const char* pageTitle() {
    switch (g_page) {
    case MenuPage::Home: return "HOME";
    case MenuPage::Multiplayer: return "MULTIPLAYER";
    case MenuPage::HostSession: return "HOST SESSION";
    case MenuPage::JoinSession: return "JOIN SESSION";
    case MenuPage::Players: return "PLAYERS";
    case MenuPage::Settings: return "SETTINGS";
    case MenuPage::Diagnostics: return "DIAGNOSTICS";
    }
    return "XZH VI";
}

void setPage(MenuPage page) {
    g_page = page;
    g_selected = 0;
}

void goBack() {
    switch (g_page) {
    case MenuPage::Home:
        g_menuOpen = false;
        break;
    case MenuPage::Multiplayer:
    case MenuPage::HostSession:
    case MenuPage::JoinSession:
    case MenuPage::Players:
    case MenuPage::Settings:
    case MenuPage::Diagnostics:
        setPage(MenuPage::Home);
        break;
    }
}

constexpr unsigned short kSessionPort = 47821;

void notifyHostStart() {
    if (xzh::net::startHost(kSessionPort)) {
        showNotification("XZH VI: host active. Share your Tailscale IPv4 address with your friend.");
        logLine("XZH VI: UDP host listening on port 47821.");
    } else {
        showNotification("XZH VI: could not start host. Check whether UDP port 47821 is already in use.");
        logLine("XZH VI: failed to start UDP host.");
    }
}

void notifyClientStart() {
    char host[64]{};
    char configPath[MAX_PATH]{};
    if (g_pluginModule && GetModuleFileNameA(g_pluginModule, configPath, MAX_PATH)) {
        char* slash = strrchr(configPath, '\\');
        if (slash) strcpy_s(slash + 1, MAX_PATH - static_cast<size_t>(slash + 1 - configPath), "XZHVI.ini");
    } else {
        strcpy_s(configPath, MAX_PATH, ".\\XZHVI.ini");
    }
    GetPrivateProfileStringA("Network", "HostAddress", "", host, static_cast<DWORD>(sizeof(host)), configPath);
    if (!host[0]) {
        showNotification("XZH VI: set [Network] HostAddress=YOUR_FRIEND_TAILSCALE_IP in XZHVI.ini.");
        return;
    }
    if (xzh::net::startClient(host, kSessionPort)) {
        showNotification("XZH VI: connecting to host over Tailscale.");
        logLine("XZH VI: UDP client connection attempt started.");
    } else {
        showNotification("XZH VI: invalid host address or socket startup failed.");
        logLine("XZH VI: failed to start UDP client.");
    }
}

void activateSelection() {
    switch (g_page) {
    case MenuPage::Home:
        switch (g_selected) {
        case 0: setPage(MenuPage::Multiplayer); break;
        case 1: setPage(MenuPage::HostSession); break;
        case 2: setPage(MenuPage::JoinSession); break;
        case 3: setPage(MenuPage::Players); break;
        case 4: setPage(MenuPage::Settings); break;
        case 5: setPage(MenuPage::Diagnostics); break;
        case 6: g_menuOpen = false; break;
        default: break;
        }
        break;
    case MenuPage::Multiplayer:
        switch (g_selected) {
        case 0: setPage(MenuPage::HostSession); break;
        case 1: setPage(MenuPage::JoinSession); break;
        case 2: setPage(MenuPage::Players); break;
        case 3: goBack(); break;
        default: break;
        }
        break;
    case MenuPage::HostSession:
        if (g_selected == 0) {
            notifyHostStart();
        } else if (g_selected == 1) {
            g_maxPlayers = (g_maxPlayers < 8) ? g_maxPlayers + 1 : 2;
        } else if (g_selected == 2) {
            goBack();
        }
        break;
    case MenuPage::JoinSession:
        if (g_selected == 0) {
            showNotification("XZH VI: configure the host Tailscale IP in XZHVI.ini, then select Join Session.");
        } else if (g_selected == 1) {
            notifyClientStart();
        } else if (g_selected == 2) {
            goBack();
        }
        break;
    case MenuPage::Players:
        if (g_selected == 0) {
            showNotification("XZH VI: player list refreshed; no remote peers are connected.");
        } else {
            goBack();
        }
        break;
    case MenuPage::Settings:
        if (g_selected == 0) {
            g_uiScale = (g_uiScale < 120) ? g_uiScale + 5 : 80;
        } else if (g_selected == 1) {
            g_showHints = !g_showHints;
        } else if (g_selected == 2) {
            showNotification("XZH VI: F4 is the reserved menu toggle key.");
        } else if (g_selected == 3) {
            goBack();
        }
        break;
    case MenuPage::Diagnostics:
        if (g_selected == 0) {
            showNotification("XZH VI: runtime details are written to ViceHook.log.");
        } else {
            goBack();
        }
        break;
    }
}

void onKey(DWORD key, WORD, BYTE, BOOL, BOOL, BOOL wasDownBefore, BOOL isUpNow) {
    if (isUpNow || wasDownBefore) {
        return;
    }

    if (key == VK_F4) {
        blockGameKey(VK_F4);
        g_menuOpen = !g_menuOpen;
        if (g_menuOpen) {
            setPage(MenuPage::Home);
        }
        return;
    }

    if (!g_menuOpen) {
        return;
    }

    if (key == VK_ESCAPE) {
        g_menuOpen = false;
    } else if (key == VK_BACK) {
        goBack();
    } else if (key == VK_UP) {
        const int count = itemCount();
        g_selected = (g_selected > 0) ? g_selected - 1 : count - 1;
    } else if (key == VK_DOWN) {
        const int count = itemCount();
        g_selected = (g_selected + 1) % count;
    } else if (key == VK_RETURN) {
        activateSelection();
    } else if (key == VK_LEFT || key == VK_RIGHT) {
        if (g_page == MenuPage::HostSession && g_selected == 1) {
            g_maxPlayers += (key == VK_RIGHT) ? 1 : -1;
            if (g_maxPlayers > 8) g_maxPlayers = 2;
            if (g_maxPlayers < 2) g_maxPlayers = 8;
        } else if (g_page == MenuPage::Settings && g_selected == 0) {
            g_uiScale += (key == VK_RIGHT) ? 5 : -5;
            if (g_uiScale > 120) g_uiScale = 80;
            if (g_uiScale < 80) g_uiScale = 120;
        }
    }
}

void drawMenu() {
    if (!g_menuOpen) {
        return;
    }

    blockGameKey(VK_F4);
    blockGameKey(VK_UP);
    blockGameKey(VK_DOWN);
    blockGameKey(VK_LEFT);
    blockGameKey(VK_RIGHT);
    blockGameKey(VK_RETURN);
    blockGameKey(VK_BACK);
    blockGameKey(VK_ESCAPE);

    const float scale = static_cast<float>(g_uiScale) / 100.0f;
    const float left = 0.055f;
    const float top = 0.17f;
    const float width = 0.39f * scale;
    const float height = 0.66f * scale;
    const float rowHeight = 0.052f * scale;

    drawRect(left, top, width, height, kPanel);
    drawRect(left, top, width, 0.075f * scale, kAccent);
    drawText("XZH VI", left + 0.018f, top + 0.014f, 0.030f * scale, kText, 0);
    drawText("CO-OP FRAMEWORK", left + width - 0.018f, top + 0.028f, 0.012f * scale, kText, 2);

    drawText(pageTitle(), left + 0.022f, top + 0.105f * scale, 0.018f * scale, kMuted, 0);

    const float listTop = top + 0.155f * scale;
    for (int i = 0; i < itemCount(); ++i) {
        const float y = listTop + static_cast<float>(i) * rowHeight;
        if (i == g_selected) {
            drawRect(left + 0.012f, y - 0.006f, width - 0.024f, rowHeight - 0.004f, kSelected);
            drawRect(left + 0.012f, y - 0.006f, 0.004f, rowHeight - 0.004f, kAccent);
        }
        drawText(itemLabel(i), left + 0.028f, y + 0.004f, 0.018f * scale,
                 (i == g_selected) ? kText : kMuted, 0);

        if (g_page == MenuPage::HostSession && i == 1) {
            char value[24]{};
            std::snprintf(value, sizeof(value), "%d", g_maxPlayers);
            drawText(value, left + width - 0.025f, y + 0.004f, 0.018f * scale, kText, 2);
        } else if (g_page == MenuPage::Settings && i == 0) {
            char value[24]{};
            std::snprintf(value, sizeof(value), "%d%%", g_uiScale);
            drawText(value, left + width - 0.025f, y + 0.004f, 0.018f * scale, kText, 2);
        } else if (g_page == MenuPage::Settings && i == 1) {
            drawText(g_showHints ? "ON" : "OFF", left + width - 0.025f, y + 0.004f,
                     0.018f * scale, kText, 2);
        } else if (g_page == MenuPage::Settings && i == 2) {
            drawText("F4", left + width - 0.025f, y + 0.004f, 0.018f * scale, kText, 2);
        }
    }

    const float right = left + width + 0.018f;
    const float rightWidth = 0.34f;
    drawRect(right, top, rightWidth, height, kPanelAlt);
    drawText("SESSION OVERVIEW", right + 0.022f, top + 0.025f, 0.016f, kAccent, 0);
    drawText("Status", right + 0.022f, top + 0.095f, 0.014f, kMuted, 0);
    drawText(xzh::net::stateText(), right + rightWidth - 0.022f, top + 0.095f, 0.014f, kText, 2);
    drawText("Connected players", right + 0.022f, top + 0.145f, 0.014f, kMuted, 0);
    char peerCountText[24]{};
    std::snprintf(peerCountText, sizeof(peerCountText), "%d / %d", xzh::net::peerCount() + 1, g_maxPlayers);
    drawText(peerCountText, right + rightWidth - 0.022f, top + 0.145f, 0.014f, kText, 2);
    drawRect(right + 0.022f, top + 0.185f, rightWidth - 0.044f, 0.0015f, 0xFFFFFF30);

    switch (g_page) {
    case MenuPage::Home:
        drawText("Welcome to XZH VI.", right + 0.022f, top + 0.225f, 0.016f, kText, 0);
        drawText("Open a section to manage your", right + 0.022f, top + 0.265f, 0.013f, kMuted, 0);
        drawText("co-op session.", right + 0.022f, top + 0.292f, 0.013f, kMuted, 0);
        break;
    case MenuPage::Multiplayer:
        drawText("Multiplayer controls are grouped", right + 0.022f, top + 0.225f, 0.013f, kText, 0);
        drawText("here. Hosting and joining activate", right + 0.022f, top + 0.252f, 0.013f, kMuted, 0);
        drawText("when the transport layer is ready.", right + 0.022f, top + 0.279f, 0.013f, kMuted, 0);
        break;
    case MenuPage::HostSession:
        drawText("Create a private co-op session.", right + 0.022f, top + 0.225f, 0.013f, kText, 0);
        drawText("Player limit: 2-8", right + 0.022f, top + 0.265f, 0.013f, kMuted, 0);
        drawText("Hosting becomes active with the", right + 0.022f, top + 0.305f, 0.013f, kMuted, 0);
        drawText("network transport milestone.", right + 0.022f, top + 0.332f, 0.013f, kMuted, 0);
        break;
    case MenuPage::JoinSession:
        drawText("Join using your friend's invite code.", right + 0.022f, top + 0.225f, 0.013f, kText, 0);
        drawText("Invite-code input will be enabled", right + 0.022f, top + 0.265f, 0.013f, kMuted, 0);
        drawText("when the connection protocol lands.", right + 0.022f, top + 0.292f, 0.013f, kMuted, 0);
        break;
    case MenuPage::Players:
        drawText("LOCAL PLAYER", right + 0.022f, top + 0.225f, 0.013f, kAccent, 0);
        drawText("You", right + 0.022f, top + 0.265f, 0.014f, kText, 0);
        drawText(xzh::net::peerCount() ? xzh::net::peerAddress() : "No remote peers connected.", right + 0.022f, top + 0.315f, 0.013f, kMuted, 0);
        break;
    case MenuPage::Settings:
        drawText("Navigate with arrow keys.", right + 0.022f, top + 0.225f, 0.013f, kText, 0);
        drawText("Left / Right changes adjustable", right + 0.022f, top + 0.265f, 0.013f, kMuted, 0);
        drawText("values. F4 always opens or closes", right + 0.022f, top + 0.292f, 0.013f, kMuted, 0);
        drawText("this menu.", right + 0.022f, top + 0.319f, 0.013f, kMuted, 0);
        break;
    case MenuPage::Diagnostics: {
        char value[96]{};
        drawText("RUNTIME", right + 0.022f, top + 0.225f, 0.013f, kAccent, 0);
        std::snprintf(value, sizeof(value), "ViceHook: 0x%06X",
                      static_cast<unsigned int>(getHookVersion()));
        drawText(value, right + 0.022f, top + 0.265f, 0.012f, kText, 0);
        std::snprintf(value, sizeof(value), "Game build: %u",
                      static_cast<unsigned int>(getGameVersion()));
        drawText(value, right + 0.022f, top + 0.292f, 0.012f, kText, 0);
        std::snprintf(value, sizeof(value), "Natives: %d", getNativeCount());
        drawText(value, right + 0.022f, top + 0.319f, 0.012f, kText, 0);
        break;
    }
    }

    if (g_showHints) {
        drawText("UP/DOWN  SELECT     ENTER  CONFIRM     BACKSPACE  BACK     F4  CLOSE",
                 left, top + height + 0.018f, 0.011f, kMuted, 0);
    }
}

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

    for (;;) {
        xzh::net::poll();
        drawMenu();
        WAIT(0);
    }
}
} // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_pluginModule = module;
        DisableThreadLibraryCalls(module);
        scriptRegister(module, scriptMain);
        keyboardHandlerRegister(onKey);
    } else if (reason == DLL_PROCESS_DETACH) {
        keyboardHandlerUnregister(onKey);
        xzh::net::stop();
        scriptUnregister(module);
    }
    return TRUE;
}
