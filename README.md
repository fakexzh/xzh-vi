# XZH VI

A community multiplayer/co-op experiment for Grand Theft Auto VI running through VODKA and compatible Xbox-compatibility layers.

> **Status: early transport prototype.** The v0.4.0 branch adds a Tailscale-routed UDP host/client handshake. It is not yet a playable shared-world multiplayer mod.

## Project goals

- Let a small group of friends share a session in the same game world.
- Start with a controlled host/join proof of concept, then investigate player-state synchronization.
- Keep the integration modular so supported runtime differences can be handled through capability detection and adapters.
- Avoid modifying the game installation or replacing the user's existing mods during early testing.

## Reality check

A loader accepting a DLL does not make that DLL a multiplayer mod. Networking is only one part of the problem: the project must also safely integrate with the game runtime, represent remote players, synchronize state, handle ownership and conflicts, and recover from disconnects.

“Universal VODKA compatibility” is a goal, not a guarantee. Different builds can change loader behavior, game memory layouts, native availability, and hook compatibility. XZH VI will detect capabilities at runtime and report unsupported combinations rather than pretending every build works.

## Current integration research

- VODKA's native mod loader loads `.dll` files from its configured mods folders.
- When `ViceHook.dll` is present, VODKA leaves adjacent `.asi` files to ViceHook; ViceHook loads those plugins.
- ViceHook provides a documented C++ plugin SDK with script fibers, keyboard handlers, game-native calls, and overlay drawing.
- ViceHook currently documents support for the Xbox Series game build 1.0.2.1. Its own compatibility notes include VODKA, but that is not proof that every VODKA version or game build is supported.

See [Architecture](docs/ARCHITECTURE.md) and [Compatibility](docs/COMPATIBILITY.md).

## Development milestones

1. **Loader proof:** build a harmless plugin that logs initialization and clean shutdown.
2. **Runtime capability report:** report VODKA/layer identity, ViceHook presence/version, game build, and required SDK exports.
3. **Transport prototype:** establish a Tailscale-routed UDP host/client handshake without touching game state. (Implemented as an initial, unauthenticated proof in v0.4.0.)
4. **Session lifecycle:** host, join, leave, timeout, and reconnect behavior.
5. **Game-state experiment:** only after the previous milestones pass, investigate safe remote-player representation and synchronization.
6. **Co-op expansion:** evaluate vehicles, interactions, mission state, persistence, and conflict handling separately.

## Safety and testing

- Keep backups of existing mods and saves.
- Do not remove ViceHook, VIMP, ReVIvedMP, VI:MP, or other existing files as part of the prototype.
- Test on copied saves and a separate VODKA installation where possible.
- Do not distribute game files, proprietary assets, or third-party binaries.
- Do not assume a successful DLL load means the game integration is stable.

## Repository layout

- `docs/`: architecture, compatibility policy, and development notes.
- `src/`: project source (to be added after the loader proof and build pipeline are verified).
- `.github/workflows/`: automated build and validation (to be added with the first compilable source).

## License

No project license has been selected yet. Until one is added, all rights are reserved by the respective authors. Third-party SDKs and dependencies retain their own licenses and notices.
