# XZH VI transport prototype (v0.4.0)

## What this milestone implements
- Host-authoritative UDP session endpoint running inside the host's game process.
- A client can send a versioned HELLO packet to the host.
- The host responds with WELCOME and maintains a heartbeat.
- Both sides expose connection state and a remote endpoint for diagnostics.
- Designed for two PCs connected to the same private Tailscale network.

This is a transport/handshake proof, **not yet game-state synchronization**. It does not spawn remote peds, synchronize transforms, vehicles, traffic, animations, races, or save-world state. Do not interpret CONNECTED as proof that the game world is shared.

## Setup
1. Install and sign in to Tailscale on both PCs; make sure both devices appear online in the same tailnet.
2. On the host PC, launch the game and XZH VI, open F4 > Host Session > Create Session.
3. Find the host PC's Tailscale IPv4 address in the Tailscale app (usually in the 100.x.y.z range).
4. On the joining PC, create `XZHVI.ini` in the game's current working directory (normally the VODKA/game folder) with:

```ini
[Network]
HostAddress=100.x.y.z
```

Replace the example with the host's actual Tailscale IPv4 address.
5. On the joining PC, open F4 > Join Session > Join Session.
6. Both menus should show HOSTING / CONNECTED and a peer endpoint when the UDP handshake succeeds.

## Network details
- UDP port: 47821
- Protocol magic: XZHV
- Protocol version: 1
- Packet types: HELLO, WELCOME, PING, PONG
- Host binds to all local interfaces; Tailscale routes the private address.
- No public server, account backend, relay, or port forwarding is used.
- Windows Firewall may ask permission for GTA VI/VODKA. Allow private-network communication for the game executable if Windows blocks inbound traffic. Do not disable the firewall globally.

## Current limitations
- One remote peer only; player limit UI is not enforced by this first transport.
- No encryption or application-level peer authentication yet. Use only with a trusted friend on your private tailnet.
- No invite codes; joining uses the host's Tailscale IPv4 address in XZHVI.ini.
- No remote entity/game-state replication.
- This build requires both PCs to use a compatible XZH VI/ViceHook runtime.
- Leaving the game closes the socket. A dedicated in-menu disconnect control and robust shutdown handling remain future work.
