# Contributing to LSPosed-ImGui-Kit

Thank you for helping improve `LSPosed-ImGui-Kit` by Rizaru-Riralabs.

## Scope

This repository targets a single package (`com.kiloo.subwaysurf`) with a modular Kotlin launcher/Xposed layer and a native `arm64-v8a` ImGui overlay (`librizarurira.so`).

## Before submitting a pull request

1. Keep `domain` and `core` modules pure JVM Kotlin without Android or Xposed dependencies.
2. Place `arm64-v8a` offsets and hooks inside `#if defined(__aarch64__)` guards in `app/src/main/cpp/Game/`.
3. Queue gameplay or wallet mutations through `std::atomic` fields in `GameValues.h` and flush them on the Unity main thread inside `Hooks.h`. Do not invoke IL2CPP gameplay methods directly from ImGui render callbacks in `Menu.h`.
4. Run unit tests and verify a clean debug build before opening a PR:

```bash
gradle :domain:test :hook:api:testDebugUnitTest :hook:runtime:testDebugUnitTest :hook:feature:subwaysurf:testDebugUnitTest :app:testDebugUnitTest
gradle :app:assembleDebug
```

## Forks and rebrands

You are welcome to fork, rename, or adapt this repository for your own projects under the MIT License. Please preserve `LICENSE`, `NOTICE`, and attribution to **Rizaru-Riralabs** (`rizarudesu`).
