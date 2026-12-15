# LSPosed-ImGui-Kit

LSPosed-ImGui-Kit is an Android LSPosed module (`com.riralab.tmpl.imgui`) for injecting a native Dear ImGui overlay into Unity IL2CPP games without modifying or repacking the target APK. It ships with a Jetpack Compose configuration app, a multi-module hook runtime, a touch-friendly Dear ImGui v1.93.2 overlay (`libxposedmenu.so`), and a working `arm64-v8a` hook suite for Subway Surfers (`com.kiloo.subwaysurf`).

## How it differs from [fedes1to/XposedImGuiMenu](https://github.com/fedes1to/XposedImGuiMenu)

This project builds on the runtime injection idea from [fedes1to/XposedImGuiMenu](https://github.com/fedes1to/XposedImGuiMenu), but replaces the single-class template with a modular Kotlin architecture, a working launcher app, safer native loading, and a complete game implementation.

| Area | Reference (`fedes1to/XposedImGuiMenu`) | LSPosed-ImGui-Kit |
| :--- | :--- | :--- |
| Project layout | Single `:app` module with one `Inject.java` class and no tests | 10 Gradle modules (`:core:*`, `:domain`, `:data`, `:hook:*`, `:app`) using `build-logic` convention plugins and JVM/Android unit tests (`JUnit`, `MockK`, `Truth`) |
| Launcher app | None (`TODO: Implement launcher` in the reference README) | Jetpack Compose Material 3 app (`MainActivity`) showing LSPosed activation state, attached hooker status, an activation switch (`FeatureKey.IMGUI_ACTIVATED`), and the detected target app name and icon |
| Xposed entry and routing | `IXposedHookZygoteInit` hooking `LoadedApk.createAppFactory` with a hardcoded `app_name` string | `IXposedHookLoadPackage` hooking `Instrumentation.callApplicationOnCreate` with an `AtomicBoolean` guard, main-process filtering, `AppHookCatalog` per-game routing, and a `UniversalHooker` (`"*"`) fallback |
| Native `.so` loading | Writes raw bytes from `available()` into `/data/user/0/<pkg>/cache` using `Build.SUPPORTED_ABIS[0]` | `NativeImGuiLoader` inspects `Process.is64Bit()` to pick `SUPPORTED_64_BIT_ABIS` or `SUPPORTED_32_BIT_ABIS`, copies to `codeCacheDir` via an atomic `renameTo`, and calls `nativeInit(appContext, gameClassLoader)` |
| `UnityPlayer` and input hooks | Calls `FindClass` inside `JNI_OnLoad` and looks up a single `nativeInjectEvent` signature | Calls `resolveUnityPlayer(env, gameClassLoader)` using the target game's `ClassLoader`, handles both `nativeInjectEvent` signatures (`(InputEvent)Z` and `(InputEvent, I)Z`), and guards `hack_thread` with `std::atomic<bool>` |
| Config and status IPC | None | `PrefsFeatureConfigRepository` (`MODE_WORLD_READABLE`) paired with `ConfigReader` (`XSharedPreferences` with `ContentProvider` fallback via `ConfigBridgeProvider`) and `HookStatusReporter` |
| ImGui overlay and thread safety | Default `400x400` window with `ScaleAllSizes(4.0f)`, one sample checkbox, and no way to reopen after closing | Dear ImGui v1.93.2 (`MenuTheme.h`, `MenuWidgets.h`, `Menu.h`) with DP-based responsive scaling, a draggable minimized pill (`SUBWAY MOD [N]`), animated switches, `-`/`+` stepper sliders, toast alerts, and `std::atomic` queues flushed on the Unity main thread (`UnityTimeManager::Update`) |
| Native dependencies | Uses `.gitmodules` (requires `git clone --recursive`) plus prebuilt curl binaries | Vendors ImGui, Dobby, and KittyMemory as plain source trees, so a standard `git clone` builds right away |
| Game hooks | Empty placeholder `Hooks.h` and `GameValues.h` | Complete 5-tab Subway Surfers (`arm64-v8a`) hook implementation in `Game/` |

## Subway Surfers features (`arm64-v8a`)

You toggle and adjust all features inside the game through the 5-tab overlay (`app/src/main/cpp/Menu.h`, `Game/GameValues.h`, `Game/Hooks.h`, `Game/Pointers.h`).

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
- Runtime diagnostics print the `libil2cpp.so` base address, captured hook status (`Motor`, `Power`, `Wallet`), and the active mod count.

## Module architecture

```text
app ---> hook/feature/subwaysurf ---> hook/runtime & hook/api ---> domain ---> core/common
 |  \--> hook/feature/universal --/          |
 \-----> data -------------------------------┴-------------------> core/config
```

Dependencies point strictly inward toward `domain` and `core`. The `domain` and `core` modules stay pure JVM Kotlin with no Android or Xposed imports so unit tests run directly on the host.

- `core/common`: `Logger` interface, logging helpers, and `ClassLoader` extensions.
- `core/config`: shared IPC preference and provider constants (`ConfigContract`).
- `core/testing`: test helpers (`FakeLogger`).
- `domain`: pure JVM models (`FeatureConfig`, `FeatureKey`, `ModuleStatus`, `TargetPackage`), repository contracts, and use cases (`IsFeatureEnabled`, `ResolveActiveFeatures`).
- `data`: `PrefsFeatureConfigRepository` (`MODE_WORLD_READABLE` with `MODE_PRIVATE` fallback), `LocalModuleStatusRepository`, and `ConfigBridgeProvider`.
- `hook/api`: `Hooker`, `CompositeHooker`, `FeatureHook`, `HookCatalog`, and `HookContext`.
- `hook/runtime`: `HookDispatcher`, `ConfigReader`, `HookStatusReporter`, `NativeImGuiLoader`, `XposedLogger`, and `XposedCompat`.
- `hook/feature/subwaysurf` and `hook/feature/universal`: package-specific hooker for `com.kiloo.subwaysurf` and wildcard fallback hooker (`*`) for other Unity games.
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
gradle :domain:test :hook:api:testDebugUnitTest :hook:runtime:testDebugUnitTest :app:testDebugUnitTest

# Build the debug APK and compile libxposedmenu.so (arm64-v8a and armeabi-v7a)
gradle :app:assembleDebug
```

Replace `gradle` with `./gradlew` if you generate a local Gradle wrapper.

## LSPosed setup

1. Install `app/build/outputs/apk/debug/app-debug.apk` on an `arm64-v8a` Android device (or an Android 11+ `x86_64` emulator with `arm64-v8a` translation) running LSPosed.
2. Open LSPosed Manager, enable this module, and select the target game package (`com.kiloo.subwaysurf`) in Scope. Select the target app itself rather than `System Framework`. If the game does not appear in Scope, open the overflow menu -> `Hide` in LSPosed Manager and uncheck `Games`.
3. Open the module app and turn on `Activated (ImGui Menu)`.
4. Launch the game. The overlay opens on top of the game and can be collapsed into a draggable pill.

## Adding or changing targets

1. Add or update the target package constant in `domain/src/main/kotlin/com/riralab/tmpl/img/domain/model/TargetPackage.kt`.
2. Optionally declare static scope recommendations in `app/src/main/AndroidManifest.xml` (`xposedscope`) and `app/src/main/res/values/arrays.xml`.
3. Add a feature module under `hook/feature/<target>/` implementing `Hooker` or `CompositeHooker` and register it in `app/src/main/kotlin/com/riralab/tmpl/img/di/AppHookCatalog.kt`.
4. Update offsets, hooks, and UI controls in `app/src/main/cpp/Game/` (`GameValues.h`, `Pointers.h`, `Patches.h`, `Hooks.h`) and `app/src/main/cpp/Menu.h`.
