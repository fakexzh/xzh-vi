#include "net.hpp"

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>

namespace xzh::net {
namespace {
constexpr std::uint32_t kMagic = 0x585A4856;
constexpr std::uint8_t kVersion = 1;
constexpr std::uint8_t kHello = 1, kWelcome = 2, kPing = 3, kPong = 4;
constexpr unsigned long kTimeoutMs = 6000, kSendIntervalMs = 1000;
#pragma pack(push, 1)
struct Packet { std::uint32_t magic; std::uint8_t version; std::uint8_t type; std::uint32_t peerId; };
#pragma pack(pop)
std::atomic<State> g_state{State::Offline};
std::atomic<int> g_peers{0};
SOCKET g_socket = INVALID_SOCKET;
sockaddr_in g_remote{};
bool g_hasRemote = false, g_isHost = false, g_wsaStarted = false;
unsigned long long g_lastSend = 0, g_lastPacket = 0;
std::mutex g_addressMutex;
char g_peerAddress[64] = "None";
std::uint32_t g_peerId = 1;

void setPeer(const sockaddr_in& from) {
    char ip[INET_ADDRSTRLEN]{};
    inet_ntop(AF_INET, &from.sin_addr, ip, sizeof(ip));
    std::lock_guard<std::mutex> lock(g_addressMutex);
    std::snprintf(g_peerAddress, sizeof(g_peerAddress), "%s:%u", ip, ntohs(from.sin_port));
}
void sendPacket(const sockaddr_in& to, std::uint8_t type) {
    const Packet packet{kMagic, kVersion, type, g_peerId};
    sendto(g_socket, reinterpret_cast<const char*>(&packet), sizeof(packet), 0,
           reinterpret_cast<const sockaddr*>(&to), sizeof(to));
}
bool openSocket() {
    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return false;
    g_wsaStarted = true;
    g_socket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (g_socket == INVALID_SOCKET) return false;
    u_long nonBlocking = 1;
    return ioctlsocket(g_socket, FIONBIO, &nonBlocking) == 0;
}
void resetPeer() {
    g_peers.store(0);
    std::lock_guard<std::mutex> lock(g_addressMutex);
    std::snprintf(g_peerAddress, sizeof(g_peerAddress), "None");
}
}

bool startHost(unsigned short port) {
    stop();
    if (!openSocket()) { stop(); g_state.store(State::Error); return false; }
    sockaddr_in local{};
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    local.sin_port = htons(port);
    if (bind(g_socket, reinterpret_cast<sockaddr*>(&local), sizeof(local)) == SOCKET_ERROR) {
        stop(); g_state.store(State::Error); return false;
    }
    g_isHost = true; g_hasRemote = false; g_lastSend = GetTickCount64();
    g_state.store(State::Hosting);
    return true;
}

bool startClient(const char* hostAddress, unsigned short port) {
    if (!hostAddress || !*hostAddress) return false;
    stop();
    if (!openSocket()) { stop(); g_state.store(State::Error); return false; }
    std::memset(&g_remote, 0, sizeof(g_remote));
    g_remote.sin_family = AF_INET;
    g_remote.sin_port = htons(port);
    if (InetPtonA(AF_INET, hostAddress, &g_remote.sin_addr) != 1) {
        stop(); g_state.store(State::Error); return false;
    }
    g_isHost = false; g_hasRemote = true; g_lastSend = 0;
    g_state.store(State::Connecting);
    return true;
}

void poll() {
    if (g_socket == INVALID_SOCKET) return;
    const auto now = GetTickCount64();
    for (;;) {
        Packet packet{};
        sockaddr_in from{};
        int fromLength = sizeof(from);
        const int received = recvfrom(g_socket, reinterpret_cast<char*>(&packet), sizeof(packet), 0,
            reinterpret_cast<sockaddr*>(&from), &fromLength);
        if (received == SOCKET_ERROR) {
            if (WSAGetLastError() == WSAEWOULDBLOCK) break;
            g_state.store(State::Error); break;
        }
        if (received != sizeof(Packet) || packet.magic != kMagic || packet.version != kVersion) continue;
        if (g_isHost) {
            if (packet.type == kHello || packet.type == kPong) {
                g_remote = from; g_hasRemote = true; g_lastPacket = now;
                g_peers.store(1); setPeer(from); sendPacket(from, kWelcome);
            }
        } else if (packet.type == kWelcome || packet.type == kPing) {
            g_lastPacket = now; g_peers.store(1); setPeer(from);
            g_state.store(State::Connected);
            if (packet.type == kPing) sendPacket(from, kPong);
        } else if (packet.type == kPong) {
            g_lastPacket = now; g_peers.store(1); g_state.store(State::Connected);
        }
    }

    if (!g_isHost && g_hasRemote && now - g_lastSend >= kSendIntervalMs) {
        sendPacket(g_remote, kHello); g_lastSend = now;
    } else if (g_isHost && g_hasRemote && now - g_lastSend >= kSendIntervalMs) {
        sendPacket(g_remote, kPing); g_lastSend = now;
    }
    if (g_peers.load() && now - g_lastPacket > kTimeoutMs) {
        g_hasRemote = false; resetPeer();
        g_state.store(g_isHost ? State::Hosting : State::Connecting);
    }
}

void stop() {
    if (g_socket != INVALID_SOCKET) { closesocket(g_socket); g_socket = INVALID_SOCKET; }
    if (g_wsaStarted) { WSACleanup(); g_wsaStarted = false; }
    g_hasRemote = false; g_isHost = false; resetPeer();
    g_state.store(State::Offline);
}
State state() { return g_state.load(); }
int peerCount() { return g_peers.load(); }
const char* stateText() {
    switch (state()) {
    case State::Offline: return "OFFLINE";
    case State::Hosting: return "HOSTING";
    case State::Connecting: return "CONNECTING";
    case State::Connected: return "CONNECTED";
    case State::Error: return "NETWORK ERROR";
    }
    return "UNKNOWN";
}
const char* peerAddress() { return g_peerAddress; }
}
