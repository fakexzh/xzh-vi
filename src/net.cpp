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
#include <thread>

namespace xzh::net {
namespace {
constexpr std::uint32_t kMagic = 0x585A4856; // XZHV
constexpr std::uint8_t kVersion = 1;
constexpr std::uint8_t kHello = 1;
constexpr std::uint8_t kWelcome = 2;
constexpr std::uint8_t kPing = 3;
constexpr std::uint8_t kPong = 4;
#pragma pack(push, 1)
struct Packet { std::uint32_t magic; std::uint8_t version; std::uint8_t type; std::uint32_t peerId; };
#pragma pack(pop)
std::atomic<State> g_state{State::Offline};
std::atomic<bool> g_running{false};
std::atomic<int> g_peers{0};
std::thread g_worker;
SOCKET g_socket = INVALID_SOCKET;
sockaddr_in g_remote{};
bool g_hasRemote = false;
std::mutex g_addressMutex;
char g_peerAddress[64] = "None";
std::chrono::steady_clock::time_point g_lastPacket{};
std::uint32_t g_peerId = 0;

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
void workerMain(bool host) {
    auto lastSend = std::chrono::steady_clock::now() - std::chrono::seconds(2);
    while (g_running.load()) {
        fd_set readSet;
        FD_ZERO(&readSet);
        FD_SET(g_socket, &readSet);
        timeval timeout{0, 100000};
        const int ready = select(0, &readSet, nullptr, nullptr, &timeout);
        if (ready > 0 && FD_ISSET(g_socket, &readSet)) {
            Packet packet{};
            sockaddr_in from{};
            int fromLength = sizeof(from);
            const int received = recvfrom(g_socket, reinterpret_cast<char*>(&packet), sizeof(packet), 0,
                reinterpret_cast<sockaddr*>(&from), &fromLength);
            if (received == sizeof(Packet) && packet.magic == kMagic && packet.version == kVersion) {
                if (host) {
                    if (packet.type == kHello || packet.type == kPing) {
                        g_remote = from;
                        g_hasRemote = true;
                        g_lastPacket = std::chrono::steady_clock::now();
                        g_peers.store(1);
                        setPeer(from);
                        sendPacket(from, kWelcome);
                        g_state.store(State::Connected);
                    }
                } else if (packet.type == kWelcome || packet.type == kPong) {
                    g_lastPacket = std::chrono::steady_clock::now();
                    g_peers.store(1);
                    setPeer(from);
                    g_state.store(State::Connected);
                }
            }
        }
        const auto now = std::chrono::steady_clock::now();
        if (now - lastSend >= std::chrono::seconds(1)) {
            if (host && g_hasRemote) sendPacket(g_remote, kPing);
            if (!host) sendPacket(g_remote, kHello);
            lastSend = now;
        }
        if (g_peers.load() && now - g_lastPacket > std::chrono::seconds(6)) {
            g_peers.store(0);
            g_hasRemote = false;
            {
                std::lock_guard<std::mutex> lock(g_addressMutex);
                std::snprintf(g_peerAddress, sizeof(g_peerAddress), "None");
            }
            g_state.store(host ? State::Hosting : State::Connecting);
        }
    }
}
}

bool startHost(unsigned short port) {
    stop();
    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) { g_state.store(State::Error); return false; }
    g_socket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (g_socket == INVALID_SOCKET) { WSACleanup(); g_state.store(State::Error); return false; }
    sockaddr_in local{};
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    local.sin_port = htons(port);
    if (bind(g_socket, reinterpret_cast<sockaddr*>(&local), sizeof(local)) == SOCKET_ERROR) {
        closesocket(g_socket); g_socket = INVALID_SOCKET; WSACleanup(); g_state.store(State::Error); return false;
    }
    g_hasRemote = false; g_peers.store(0); g_running.store(true); g_state.store(State::Hosting);
    g_worker = std::thread(workerMain, true);
    return true;
}

bool startClient(const char* hostAddress, unsigned short port) {
    if (!hostAddress || !*hostAddress) return false;
    stop();
    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) { g_state.store(State::Error); return false; }
    g_socket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (g_socket == INVALID_SOCKET) { WSACleanup(); g_state.store(State::Error); return false; }
    std::memset(&g_remote, 0, sizeof(g_remote));
    g_remote.sin_family = AF_INET;
    g_remote.sin_port = htons(port);
    if (InetPtonA(AF_INET, hostAddress, &g_remote.sin_addr) != 1) {
        closesocket(g_socket); g_socket = INVALID_SOCKET; WSACleanup(); g_state.store(State::Error); return false;
    }
    g_hasRemote = true; g_peers.store(0); g_running.store(true); g_state.store(State::Connecting);
    g_worker = std::thread(workerMain, false);
    return true;
}

void stop() {
    g_running.store(false);
    if (g_worker.joinable()) g_worker.join();
    if (g_socket != INVALID_SOCKET) { closesocket(g_socket); g_socket = INVALID_SOCKET; WSACleanup(); }
    g_hasRemote = false; g_peers.store(0); g_state.store(State::Offline);
    std::lock_guard<std::mutex> lock(g_addressMutex);
    std::snprintf(g_peerAddress, sizeof(g_peerAddress), "None");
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
