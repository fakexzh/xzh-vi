# XZH VI architecture

## Design principle

Separate the networking protocol from game-specific integration. The network layer must be testable without launching GTA VI, and the game adapter must be able to report exactly which capabilities are available.

## Proposed components

### 1. Runtime adapter

Responsibilities:
- Identify the hosting layer and relevant runtime capabilities.
- Detect whether ViceHook is present and which exported SDK functions are available.
- Read the game build identity from supported APIs where available.
- Refuse unsupported operations cleanly and write diagnostic logs.

Do not assume a fixed memory address, a fixed VODKA version, or that every ViceHook export exists.

### 2. Session and transport

Responsibilities:
- Host/client lifecycle.
- Peer identity and session membership.
- Message framing, version negotiation, timeouts, and reconnect behavior.
- Authentication and input validation.
- Bounded queues and rate limits.

The transport protocol should not depend on game memory structures.

### 3. Synchronization model

The first experiment should be deliberately narrow. Define explicit message types and ownership rules before synchronizing anything. Remote state must never be treated as trusted local game state.

Potential later domains (each requiring separate feasibility work):
- player presence and transform;
- animation and movement state;
- vehicles and passengers;
- interaction events;
- mission and world-state coordination.

### 4. Game integration

Responsibilities:
- Run game-native operations only from the supported game/script thread.
- Keep networking callbacks away from game-native calls.
- Convert validated network messages into queued game-thread work.
- Handle missing natives and unsupported builds without crashing.

### 5. Diagnostics

Every prototype build should report:
- XZH VI version and protocol version;
- runtime/layer identity when detectable;
- game build identity when detectable;
- ViceHook presence and SDK capability checks;
- connection/session state;
- unsupported features and errors.

## Threading rule

Network I/O and game-native operations must be separated. Network callbacks enqueue validated messages; a game-thread loop consumes them. Never call game natives directly from a socket callback or loader initialization callback.

## Security baseline

- Treat all peer-provided data as untrusted.
- Bound packet sizes, queues, and update rates.
- Validate numeric values and entity references.
- Do not accept arbitrary file paths or executable payloads from peers.
- Do not expose a listening service to the public internet by default.
- Make host/join behavior explicit and provide a clear disconnect path.

## First proof of concept

The first deliverable is not multiplayer gameplay. It is a harmless plugin that:
1. loads through the documented plugin path;
2. logs a unique XZH VI initialization message;
3. checks the minimum required SDK exports;
4. reports the detected game/layer information when available;
5. shuts down without destabilizing the game.

Only after this is repeatable should the project add networking.
