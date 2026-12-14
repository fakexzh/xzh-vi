#pragma once

namespace xzh::net {
enum class State { Offline, Hosting, Connecting, Connected, Error };
bool startHost(unsigned short port);
bool startClient(const char* hostAddress, unsigned short port);
void poll();
void stop();
State state();
int peerCount();
const char* stateText();
const char* peerAddress();
}
