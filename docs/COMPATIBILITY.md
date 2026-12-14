# Compatibility strategy

## Supported target under investigation

- Windows x64.
- GTA VI Xbox Series compatibility-layer builds.
- VODKA is the primary target.
- Other Larp/ViceHook-compatible layers may be evaluated later.

## Important distinction

There are multiple independent compatibility surfaces:

1. **Mod loader:** can the runtime load the plugin binary?
2. **Plugin SDK:** are the required ViceHook exports available and ABI-compatible?
3. **Game build:** do the required natives and game behaviors exist on this build?
4. **Network protocol:** can peers with different local runtime builds communicate safely?
5. **Gameplay semantics:** do both peers interpret synchronized state in the same way?

Passing one surface does not imply passing the others.

## Current verified facts from upstream documentation/source

- VODKA's loader loads native `.dll` and `.asi` mods from its mod folders.
- VODKA recognizes `vicehook.dll` as an ASI host and leaves adjacent `.asi` files to ViceHook when that host loads successfully.
- ViceHook documents a C++ plugin SDK and a plugin template.
- ViceHook's compatibility documentation lists VODKA among supported layers for the documented Xbox Series game build 1.0.2.1.
- ViceHook's compatibility notes describe a VODKA test run where the checks that ran passed, but VODKA lost its GPU device before the self-test completed. This is not a clean full-pass result.

Upstream references:
- https://github.com/skuza-oss/vodka
- https://github.com/0x000NULL/vicehook
- https://github.com/0x000NULL/vicehook/tree/main/template

## Compatibility policy

Do not hard-code a single VODKA version as the only supported version. Instead:
- detect SDK exports dynamically where the SDK supports it;
- query game/layer identity through documented APIs;
- isolate version-specific behavior behind adapters;
- maintain a tested compatibility matrix;
- disable a feature when its prerequisites are absent.

This approach improves resilience but cannot guarantee compatibility with unknown future builds.

## Test matrix

| Layer/build | Loader | SDK | Game build | Result |
|---|---|---|---|---|
| VODKA current | Not yet tested by XZH VI | Not yet tested by XZH VI | To detect | Pending |
| Other VODKA builds | Not yet tested | Not yet tested | To detect | Pending |
| Other compatible layers | Not yet tested | Not yet tested | To detect | Pending |

Update this table only from repeatable tests with logs. Do not mark a configuration supported based only on a successful DLL load.
