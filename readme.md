# LSPosed-ImGui-Kit

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![Author](https://img.shields.io/badge/Author-Rizaru--Riralabs-0ea5e9.svg)](https://github.com/rizarudesu/LSPosed-ImGui-Kit)
[![Target](https://img.shields.io/badge/Target-com.kiloo.subwaysurf-10b981.svg)](#subway-surfers-features-arm64-v8a)
[![ABI](https://img.shields.io/badge/ABI-arm64--v8a-f59e0b.svg)](#requirements-build-and-tests)

`LSPosed-ImGui-Kit` is an Android LSPosed module (`com.riralab.tmpl.imgui`) built by **Rizaru-Riralabs** for injecting a native Dear ImGui overlay into **Subway Surfers** (`com.kiloo.subwaysurf`) without modifying or repacking the target APK. It combines a 9-module Kotlin clean-architecture launcher, a dedicated package hook runtime, a touch-enabled Dear ImGui v1.93.2 overlay (`librizarurira.so`), and an `arm64-v8a` IL2CPP hook suite.

## Screenshots

| Launcher App (`MainActivity`) | In-Game ImGui Overlay |
| :---: | :---: |
| ![Launcher App](example/Screenshot%20From%202026-12-16%2016-14-21.png) | ![In-Game ImGui Overlay](example/Screenshot%20From%202026-12-16%2016-13-42.png) |

## Highlights

- **Single-target hook routing:** `XposedEntry` filters packages early via `AppHookCatalog`, guards `Instrumentation.callApplicationOnCreate` with companion `AtomicBoolean` flags, skips non-main processes, and routes `com.kiloo.subwaysurf` directly to `SubwaySurfHooker`.
- **Jetpack Compose launcher:** `MainActivity` displays LSPosed activation state, verified hooker status, an activation switch (`FeatureKey.IMGUI_ACTIVATED`), and the detected target app name, icon, and launch shortcut.
- **Safer native `.so` loading:** `NativeImGuiLoader` checks `Process.is64Bit()` to pick `SUPPORTED_64_BIT_ABIS` or `SUPPORTED_32_BIT_ABIS`, stages `librizarurira.so` into `codeCacheDir` with an atomic `renameTo` (cleaning up `.tmp` on failure), and invokes `nativeInit(appContext, gameClassLoader)`.
- **Target `ClassLoader` resolution & hardened JNI input:** `resolveUnityPlayer(env, gameClassLoader)` resolves `UnityPlayer` from the game's `ClassLoader`, caches `MotionEvent` and `KeyEvent` classes as `GlobalRef`s with JNI exception guards, hooks both `nativeInjectEvent` signatures (`(InputEvent)Z` and `(InputEvent, I)Z`), and auto-detaches attached threads on exit.
- **IPC config & caller-checked bridge:** `PrefsFeatureConfigRepository` (`MODE_WORLD_READABLE`) pairs with `ConfigReader` (`XSharedPreferences` with `ContentProvider` fallback via `ConfigBridgeProvider`) and `HookStatusReporter`. `ConfigBridgeProvider` restricts calls to `com.kiloo.subwaysurf`, the module itself, or same-UID callers.
- **Thread-safe ImGui overlay & EGL recovery:** Dear ImGui v1.93.2 (`MenuTheme.h`, `MenuWidgets.h`, `Menu.h`) provides DP-based scaling, a static bottom-left HUD watermark, a draggable minimized pill (`RIZARU MOD [N]`), animated switches, `-`/`+` stepper sliders, toast alerts, `g_imguiMutex` input/render synchronization, `EGLContext` recreation recovery, and `std::atomic` states and queues drained on the Unity main thread (`UnityTimeManager::Update`).
- **Self-contained native dependencies:** Dear ImGui, Dobby, and KittyMemory are vendored as source trees, so a standard `git clone` builds with no submodule setup.

## Subway Surfers features (`arm64-v8a`)

All features are toggled and tuned in-game from the 5-tab overlay (`app/src/main/cpp/Menu.h`, `Game/GameValues.h`, `Game/Hooks.h`, `Game/Pointers.h`).

### Player tab
- `God Mode` blocks death and stumble calls in `StumbleBehaviour`, `CharacterStumble`, `NoLowerCollision`, and `NoCornerCollision`.
- `Ghost Mode (No Clip)` turns off obstacle colliders via `CharacterMotor::set_ColliderEnable(false)` and `CharacterCollision::get_ColliderEnable`.
- `Infinite Air Jump` overrides `get_CanJump`, `get_HasMultiJumpsRemaining`, and `get_JumpLimit` so you can keep jumping mid-air.
- `High Jump` (`1.0x` to `5.0x`) and `Low Gravity` (`0.20x` to `2.00x`) scale jump height and gravity in `CharacterMotorAbilities`.
- `Run Speed Hack` (`1.0x` to `6.0x`), `Fast Lane Switch`, and `Game TimeScale` (`0.25x` to `4.00x`) adjust movement and game speed while keeping `0.0f` intact when the game pauses.

### Powers tab
- `Infinite Powerups` resets `_elapsedTime` while a powerup is active (`Status == 1`), with a separate `Include Jetpack Flight` toggle so you do not get stuck flying unless you want to.
- `Powerup Duration Boost` (`1.0x` to `10.0x`) multiplies base durations in `PowerConfig::GetDuration`.
- `Auto Coin Magnet` keeps the magnet active during runs.
- Instant spawn buttons queue main-thread calls to `CharacterPower::ActivateOrAddPower` for Jetpack, Coin Magnet, Super Sneakers, 2x Score, Hoverboard, Shield, and Headstart Boost.

### Economy tab
- `Unlimited Wallet` returns at least `99,999,999` for main wallet currencies, forces `CanAfford` to return `true`, and skips `RemoveCurrency` deductions.
- `Free Key Revive` prevents key consumption on crash revives in `CoreRunnerManager` and `RunSessionData`.
- `Coin Pickup Multiplier` (`1x` to `100x`) scales in-run coin pickups, and `Custom Score Multiplier` (`30x` to `500x`) overrides base and run score multipliers.
- Persistent currency buttons queue `WalletModel::AddCurrency` on the Unity main thread (`+100K Coins`, `+500 Keys`, `+100 Boards`, `+100 Boosters`).

### Unlocks tab
- `Unlock All Characters` marks all characters and outfits as owned and unlocked across `AvailableCharacter`, `CharactersManager`, `CharactersInventoryModel`, and `ItemSourceManager`.
- `Unlock All Hoverboards` marks all boards and board upgrades as owned across `AvailableBoard`, `BoardsInventoryModel`, and `ItemSourceManager`.
- `No Interstitial & Banners` blocks interstitial triggers in `AdPlacementsManager::ShouldShowInterstitial` and skips banner display in `AdPlacementsBannersController::Show`.
- `Instant Rewarded Ads` keeps ad reward buttons active and resolves `AdsButtonWidget::PlayAd` directly through `NotifySuccess` without waiting for an ad.

### Presets tab
- One-tap presets (`God Runner`, `Coin Farmer`, `Max Chaos`, `Reset All`) update toggles and multipliers together.
- Runtime diagnostics print the author (`Rizaru-Riralabs`), library (`librizarurira.so`), `libil2cpp.so` base address, captured hook status (`Motor`, `Power`, `Wallet`), and the active mod count.

## Module architecture

```text
app ---> hook/feature/subwaysurf ---> hook/runtime & hook/api ---> domain ---> core/common
 \-----> data -----------------------------------------------------┴---------> core/config
```

Dependencies point strictly inward toward `domain` and `core`. The `domain` and `core` modules stay pure JVM Kotlin with no Android or Xposed imports so unit tests run directly on the host.

- `core/common`: `Logger` interface, logging helpers, and `ClassLoader` extensions.
- `core/config`: shared IPC preference and provider constants (`ConfigContract`).
- `core/testing`: test helpers (`FakeLogger`).
- `domain`: pure JVM models (`FeatureConfig`, `FeatureKey`, `ModuleStatus`, `TargetPackage`), repository contracts, and use cases (`IsFeatureEnabled`, `ResolveActiveFeatures`).
- `data`: `PrefsFeatureConfigRepository` (`MODE_WORLD_READABLE` with `MODE_PRIVATE` fallback), `LocalModuleStatusRepository`, and `ConfigBridgeProvider`.
- `hook/api`: `Hooker`, `CompositeHooker`, `FeatureHook`, `HookCatalog`, and `HookContext`.
- `hook/runtime`: `HookDispatcher`, `ConfigReader`, `HookStatusReporter`, `NativeImGuiLoader`, `XposedLogger`, and `XposedCompat`.
- `hook/feature/subwaysurf`: dedicated package hooker (`SubwaySurfHooker`) for `com.kiloo.subwaysurf`.
- `app`: LSPosed entry (`XposedEntry`), Jetpack Compose UI (`MainActivity`, `MainViewModel`), DI wiring (`AppContainer`, `AppHookCatalog`), and C++ native overlay (`app/src/main/cpp/`).
- `build-logic`: Gradle convention plugins (`mymodule.android.application`, `mymodule.android.library`, `mymodule.android.compose`, `mymodule.jvm.library`).

## Requirements, build, and tests

- Android SDK with `compileSdk` 35, `targetSdk` 35, `minSdk` 26 (`ANDROID_HOME` or `local.properties` configured).
- Android NDK `28.2.13676358` and CMake `3.22.1`.
- JDK 17 to 25 (JVM bytecode target is 17; use Gradle 9.2+ when running on JDK 25).

```bash
# Verify Gradle configuration
gradle help

# Run JVM and Android unit tests
gradle :domain:test :hook:api:testDebugUnitTest :hook:runtime:testDebugUnitTest :hook:feature:subwaysurf:testDebugUnitTest :app:testDebugUnitTest

# Build the debug APK and compile librizarurira.so (arm64-v8a)
gradle :app:assembleDebug
```

Replace `gradle` with `./gradlew` if you generate a local Gradle wrapper.

## LSPosed setup

1. Install `app/build/outputs/apk/debug/app-debug.apk` on an `arm64-v8a` Android device (or an Android 11+ `x86_64` emulator with `arm64-v8a` translation) running LSPosed.
2. Open LSPosed Manager, enable this module, and select `com.kiloo.subwaysurf` in Scope. Select the target game itself rather than `System Framework`. If the game does not appear in Scope, open the overflow menu -> `Hide` in LSPosed Manager and uncheck `Games`.
3. Open the module app and turn on `Activated (ImGui Menu)`.
4. Launch Subway Surfers. The overlay opens on top of the game and can be collapsed into a draggable pill.

## Developer guide (beginner to advanced)

If you are adding features or updating offsets for `com.kiloo.subwaysurf`, most changes live inside `app/src/main/cpp/Game/` and `app/src/main/cpp/Menu.h`.

### How execution flows at runtime

```mermaid
flowchart LR
    A["XposedEntry (Instrumentation.callApplicationOnCreate)"] --> B["HookDispatcher + AppHookCatalog"]
    B -->|"com.kiloo.subwaysurf"| C["SubwaySurfHooker"]
    B -->|"Other packages"| X["Ignored (No-op)"]
    C --> E["NativeImGuiLoader.installIfActivated()"]
    E -->|"JNI nativeInit"| F["hack_thread (main.cpp)"]
    F --> G["Pointers() + InitPatches() + Hooks()"]
    G --> H["hook_eglSwapBuffers -> DrawMenu() + Patches()"]
```

1. `XposedEntry` hooks `Instrumentation.callApplicationOnCreate` inside the target app and dispatches a `HookContext` through `HookDispatcher`.
2. `AppHookCatalog` matches `com.kiloo.subwaysurf` to `SubwaySurfHooker`. Any other package returns `null` and is ignored.
3. If `Activated (ImGui Menu)` is enabled in the launcher app, `NativeImGuiLoader` copies `librizarurira.so` into the game's `codeCacheDir`, calls `System.load`, and invokes `nativeInit(appContext, gameClassLoader)`.
4. `hack_thread` waits for `libil2cpp.so` and `libunity.so`, hooks `nativeInjectEvent` for touch input, runs `Pointers()`, `InitPatches()`, and `Hooks()` once, and hooks `eglSwapBuffers` to render `DrawMenu()` and apply `Patches()` every frame.

### File ownership: what to change vs. what to keep

| File or folder | Change when you want to | Leave alone when |
| :--- | :--- | :--- |
| `app/src/main/cpp/Game/GameValues.h` | Add toggle flags, slider values, presets, or `std::atomic` action queues | Only updating RVA offsets |
| `app/src/main/cpp/Game/Pointers.h` | Call an existing IL2CPP method by RVA (`Pointer<R(Args...)>`) | Only using hooks or hex patches |
| `app/src/main/cpp/Game/Hooks.h` | Intercept or override game functions (`HOOK`), or flush queues on Unity's main thread | Only applying static or toggled hex patches |
| `app/src/main/cpp/Game/Patches.h` | Apply static byte patches (`PATCH`) or toggleable byte patches (`PATCH_SWITCH`) | Implementing logic in C++ hooks |
| `app/src/main/cpp/Menu.h` | Add tabs (`kTabLabels`), cards, switches, sliders, or action buttons | Only updating offsets in `Game/` |
| `app/src/main/cpp/MenuTheme.h` and `MenuWidgets.h` | Change theme colors, DP scaling (`GetUiScale`), or reusable ImGui widgets | Adding standard game toggles |
| `domain/src/main/kotlin/com/riralab/tmpl/img/domain/model/TargetPackage.kt` | Swap the single target package ID (`TargetPackage.SUBWAY_SURF` / `ALL`) | Adding features for `com.kiloo.subwaysurf` |
| `app/src/main/kotlin/com/riralab/tmpl/img/di/AppHookCatalog.kt` | Register a replacement `Hooker` implementation for a new single target | Adding features for `com.kiloo.subwaysurf` |
| `app/src/main/res/values/arrays.xml` and `strings.xml` | Change the `xposed_scope` entry or launcher UI text | Keeping `com.kiloo.subwaysurf` |
| `app/src/main/cpp/main.cpp` and `app/src/main/cpp/include/` | Modify OpenGL/input hooking or rename `NativeImGuiLoader` | Doing normal mod or offset updates |
| `hook/api`, `hook/runtime`, `data`, `core/*` | Add launcher-controlled `FeatureKey` switches or custom Java/Kotlin Xposed hooks | Building C++ overlay mods only |

### Level 1 (beginner): add a new in-game function

To add a new mod feature (for example, a toggle or multiplier inside the ImGui overlay), edit three to four files inside `app/src/main/cpp/`.

#### 1. Declare state in `app/src/main/cpp/Game/GameValues.h`

Add your `std::atomic` flag or numeric value inside `namespace GameValues`, then include it in `ActiveFeatureCount()` and `ResetAll()`. `MenuWidgets` provides `std::atomic<bool>*`, `std::atomic<float>*`, and `std::atomic<int>*` overloads so render-thread UI edits and Unity main-thread hook reads remain race-free:

```cpp
// Inside namespace GameValues
inline std::atomic<bool> feature_my_mod{false};
inline std::atomic<float> my_mod_scale{2.0f};
```

```cpp
// Inside ActiveFeatureCount()
if (feature_my_mod.load()) ++count;

// Inside ResetAll()
feature_my_mod.store(false);
my_mod_scale.store(2.0f);
```

If you need a button that triggers a one-shot game call, use `std::atomic` (see `pending_power_spawn` and `pending_add_currency` / `QueueAddCurrency()` in `GameValues.h`).

#### 2. Add pointers, hooks, or patches in `app/src/main/cpp/Game/`

Choose the mechanism that fits the IL2CPP method from your `dump.cs`:

- **Calling an existing game function (`Pointers.h`):** declare a `Pointer<ReturnType(Args...)>` at file scope and bind its RVA inside `Pointers()`:

```cpp
inline Pointer<void(void *, float, const void *)> Player_SetSpeed;

inline void Pointers() {
#if defined(__aarch64__)
    Player_SetSpeed = OFFSET("0x1234560");
#endif
}
```

- **Intercepting or overriding a function (`Hooks.h`):** declare `old_<Name>` and `hook_<Name>`, then install it inside `Hooks()`:

```cpp
inline float (*old_Player_GetSpeed)(void *instance, const void *method) = nullptr;
inline float hook_Player_GetSpeed(void *instance, const void *method) {
    float base = old_Player_GetSpeed(instance, method);
    return GameValues::feature_my_mod ? base * GameValues::my_mod_scale : base;
}

inline void Hooks() {
#if defined(__aarch64__)
    HOOK("0x1234890", hook_Player_GetSpeed, old_Player_GetSpeed);
#endif
}
```

- **Hex patching instructions (`Patches.h`):** use `PATCH` inside `InitPatches()` for permanent patches, or `PATCH_SWITCH` inside `Patches()` for runtime toggles:

```cpp
inline void InitPatches() {
    // Runs once when librizarurira.so initializes
    // PATCH("0x123456", "C0035FD6");
}

inline void Patches() {
    // Runs every frame in hook_eglSwapBuffers
    PATCH_SWITCH("0x1234ABC", "200080D2C0035FD6", GameValues::feature_my_mod);
}
```

Keep `arm64-v8a` offsets inside `#if defined(__aarch64__)` so `armeabi-v7a` builds do not jump to 64-bit addresses.

#### 3. Add the UI control in `app/src/main/cpp/Menu.h`

Place the widget inside one of the `DrawTab*` functions between `MenuWidgets::BeginCard(...)` and `MenuWidgets::EndCard()`:

```cpp
if (MenuWidgets::BeginCard("##card_my_mod", s)) {
    MenuWidgets::DrawSectionHeader("CUSTOM MOD", MenuTheme::ColCyan(), s);
    MenuWidgets::ToggleSwitch(
        "My Mod",
        "Multiplies player speed while active",
        &GameValues::feature_my_mod,
        MenuTheme::ColCyan(),
        s
    );
    MenuWidgets::StepperSliderFloat(
        "Speed Scale",
        &GameValues::my_mod_scale,
        1.0f,
        5.0f,
        0.25f,
        "%.2fx",
        MenuTheme::ColCyan(),
        s
    );
    if (MenuWidgets::ActionButton("Trigger Once", ImVec2(140.0f * s, 30.0f * s), MenuTheme::ColGold(), s)) {
        GameValues::ShowToast("Action queued");
    }
}
MenuWidgets::EndCard();
```

To add a new tab, update `kTabLabels` and the `switch (GameValues::active_tab)` block inside `DrawMenu()` in `app/src/main/cpp/Menu.h`, and pass the updated tab count to `MenuWidgets::DrawPillTabs(...)`.

#### 4. Build and test

```bash
gradle :app:assembleDebug
```

### Level 2 (intermediate): retarget to a different Unity game

This repository is structured around a single dedicated target (`com.kiloo.subwaysurf`). To repurpose it for another Unity IL2CPP game:

1. **Replace the target package:** update `TargetPackage` in `domain/src/main/kotlin/com/riralab/tmpl/img/domain/model/TargetPackage.kt` so `TargetPackage.ALL` contains your target game's package ID.
2. **Update LSPosed scope and app text:** replace `com.kiloo.subwaysurf` in `app/src/main/res/values/arrays.xml` (`xposed_scope`) and update labels in `app/src/main/res/values/strings.xml`.
3. **Update or replace the feature hook module:** rename or replace `hook/feature/subwaysurf/` (`settings.gradle.kts`, `app/build.gradle.kts`, and the `CompositeHooker` implementation that calls `NativeImGuiLoader.installIfActivated(context)`), then register it in `app/src/main/kotlin/com/riralab/tmpl/img/di/AppHookCatalog.kt`.
4. **Update unit tests:** update `AppHookCatalogTest.kt` and `MainViewModelTest.kt` to match the new `TargetPackage` and hooker class.
5. **Replace native hooks and menu:** swap out `app/src/main/cpp/Game/*` (`GameValues.h`, `Pointers.h`, `Patches.h`, `Hooks.h`) and `app/src/main/cpp/Menu.h` for the new game's offsets and UI.

### Level 3 (advanced): thread safety, Kotlin `FeatureHook`s, and rebranding

#### Render thread vs. Unity main thread

`DrawMenu()` and `Patches()` execute inside `hook_eglSwapBuffers` on the render thread. Calling IL2CPP gameplay or wallet methods directly from ImGui button handlers can race with Unity state or crash. Instead:

1. Write a request to a `std::atomic` field in `GameValues.h` when a button is pressed in `Menu.h`.
2. Drain that request inside a Unity main-thread hook such as `hook_UnityTimeManager_Update` or `hook_CharacterMotor_UpdateMovement` in `Hooks.h`.

#### Adding a launcher-controlled Kotlin `FeatureHook`

If you want a feature switch in the Android Jetpack Compose app (`MainActivity`) that runs Java/Kotlin Xposed hooks before or alongside ImGui:

1. **Add a key:** define a constant in `domain/src/main/kotlin/com/riralab/tmpl/img/domain/model/FeatureKey.kt`.
2. **Wire the launcher UI:** read and toggle the key in `app/src/main/kotlin/com/riralab/tmpl/img/ui/MainViewModel.kt` and render a switch in `MainActivity.kt`. `PrefsFeatureConfigRepository` and `ConfigBridgeProvider` expose all `FeatureKey` values to `ConfigReader` inside the target process.
3. **Implement `FeatureHook`:** create a class implementing `FeatureHook` (`override val key` and `override fun install(context: HookContext)`) and add it to `override val features` in your `CompositeHooker` subclass. `CompositeHooker.install()` skips any `FeatureHook` whose key is disabled.

#### Changing `applicationId`, package paths, or ABIs

- **App ID and IPC authority:** update `namespace` and `applicationId` in `app/build.gradle.kts`, and keep `ConfigContract.AUTHORITY` in `core/config/src/main/kotlin/com/riralab/tmpl/img/core/config/ConfigContract.kt` aligned with `${applicationId}.config`.
- **JNI symbol coupling:** `NativeImGuiLoader.nativeInit` maps directly to `Java_com_riralab_tmpl_imgui_hook_runtime_NativeImGuiLoader_nativeInit` in `app/src/main/cpp/main.cpp`. If you move or rename `NativeImGuiLoader`, update that C++ function name to match.
- **LSPosed entry point:** keep `app/src/main/assets/xposed_init` pointing to the exact class name of `XposedEntry`.
- **Native ABIs:** `abiFilters` in `app/build.gradle.kts` builds `arm64-v8a`. Add `"armeabi-v7a"` alongside `#elif defined(__arm__)` branches in `Hooks.h` and `Pointers.h` only if you target 32-bit builds.

#### Native helper macros (`app/src/main/cpp/include/Misc.h`)

- `OFFSET("0x...")` resolves `g_il2cppBaseMap.startAddress + 0x...`.
- `HOOK("0x...", hook_fn, old_fn)` installs a Dobby hook relative to `libil2cpp.so` via `installHook(...)` and logs errors with `LOGE` on failure.
- `HOOKD("0x...", fn)` is shorthand when the hook is named `fn` and the trampoline is `old_fn`.
- `HOOKD_ABS(addr, fn)` hooks an absolute address (used for `nativeInjectEvent` in `main.cpp`).
- `HOOKD_NORIG("0x...", fn)` hooks without saving an original function pointer.
- `PATCH("0x...", "HEX")`, `PATCH_SWITCH("0x...", "HEX", flag)`, and `RESTORE("0x...")` manage KittyMemory patches relative to `libil2cpp.so`.
- `GetField<T>(instance, 0xOFFSET)` reads or writes a raw field pointer on an IL2CPP object instance.

## Third-party libraries

- **Dear ImGui** (MIT License): UI rendering in `app/src/main/cpp/libraries/ImGui/`.
- **Dobby** (Apache License 2.0): inline native hooking in `app/src/main/cpp/libraries/Dobby/`.
- **KittyMemory** (MIT License): ELF mapping and runtime memory patching in `app/src/main/cpp/libraries/KittyMemory/`.
- **LSPosed / XposedBridge API** (`compileOnly`): Java/Kotlin hooking contract.

## License and attribution

This repository is created and maintained by **Rizaru-Riralabs** (`rizarudesu`) and distributed under the [MIT License](LICENSE).

You are free to use, fork, rename, rebrand (including changing app names, package IDs, and UI branding), or redistribute the full repository for personal or commercial projects, provided that you keep [LICENSE](LICENSE), [NOTICE](NOTICE), and clear credit to **Rizaru-Riralabs** (`https://github.com/rizarudesu/LSPosed-ImGui-Kit`).

See [CONTRIBUTING.md](CONTRIBUTING.md) for development guidelines and [SECURITY.md](SECURITY.md) for vulnerability reporting.
