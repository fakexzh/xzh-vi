# XZH VI — Loader Proof

## Purpose

This is the first executable milestone. It verifies that a plugin built for the ViceHook SDK can be loaded by ViceHook in a VODKA-based GTA VI setup.

## What it does

- Builds a Windows x64 plugin named `XZHVI.asi`.
- Registers one ViceHook script fiber.
- Writes an initialization line, ViceHook version, and game executable timestamp to `ViceHook.log`.
- Waits between diagnostic work cycles.
- Unregisters its script when the plugin is detached.

It does not alter player state, spawn entities, access saves, open network sockets, or synchronize gameplay.

## Build

GitHub Actions downloads the official ViceHook 0.9.1 release archive, locates its SDK, and builds with the Visual Studio 2022 x64 toolchain. The resulting `XZHVI.asi` is uploaded as a workflow artifact.

The SDK is not copied into this repository. Its upstream licensing and third-party notices remain with the official ViceHook release.

## Compatibility boundary

This first binary is linked against the ViceHook 0.9.1 SDK. That does not establish compatibility with every older ViceHook or VODKA build. Compatibility must be verified from actual load logs on each target setup.

## Test status

A successful CI build proves compilation only. It does not prove that the plugin loads in GTA VI or that multiplayer works.
