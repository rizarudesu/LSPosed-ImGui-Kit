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

## Developer guide (beginner to advanced)

If you are porting this template to another game or adding features, you do not need to touch all 10 Gradle modules. Most changes live inside `app/src/main/cpp/Game/` and `app/src/main/cpp/Menu.h`.

### How execution flows at runtime

```mermaid
flowchart LR
    A["XposedEntry (Instrumentation.callApplicationOnCreate)"] --> B["HookDispatcher + AppHookCatalog"]
    B -->|"com.kiloo.subwaysurf"| C["SubwaySurfHooker"]
    B -->|"Any other app (*)"| D["UniversalHooker"]
    C --> E["NativeImGuiLoader.installIfActivated()"]
    D --> E
    E -->|"JNI nativeInit"| F["hack_thread (main.cpp)"]
    F --> G["Pointers() + InitPatches() + Hooks()"]
    G --> H["hook_eglSwapBuffers -> DrawMenu() + Patches()"]
```

1. `XposedEntry` hooks `Instrumentation.callApplicationOnCreate` inside the target app and dispatches a `HookContext` through `HookDispatcher`.
2. `AppHookCatalog` looks up a dedicated `Hooker` by package name (`SubwaySurfHooker`) or falls back to `UniversalHooker` (`"*"`).
3. If `Activated (ImGui Menu)` is enabled in the launcher app, `NativeImGuiLoader` copies `libxposedmenu.so` into the game's `codeCacheDir`, calls `System.load`, and invokes `nativeInit(appContext, gameClassLoader)`.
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
| `domain/src/main/kotlin/com/riralab/tmpl/img/domain/model/TargetPackage.kt` | Register a new target package constant in `TargetPackage.ALL` | Testing with `UniversalHooker` (`"*"`) |
| `app/src/main/kotlin/com/riralab/tmpl/img/di/AppHookCatalog.kt` | Route a specific package to its own `Hooker` implementation | Relying on `UniversalHooker` fallback |
| `app/src/main/res/values/arrays.xml` and `strings.xml` | Change recommended `xposed_scope` packages or module app text | Keeping the current target scope |
| `app/src/main/cpp/main.cpp` and `app/src/main/cpp/include/` | Modify OpenGL/input hooking or rename `NativeImGuiLoader` | Doing normal mod or game-port work |
| `hook/api`, `hook/runtime`, `data`, `core/*` | Add launcher-controlled `FeatureKey` switches or custom Java/Kotlin Xposed hooks | Building C++ overlay mods only |

### Level 1 (beginner): add a new in-game function

To add a new mod feature (for example, a toggle or multiplier inside the ImGui overlay), edit three to four files inside `app/src/main/cpp/`.

#### 1. Declare state in `app/src/main/cpp/Game/GameValues.h`

Add your flag or numeric value inside `namespace GameValues`, then include it in `ActiveFeatureCount()` and `ResetAll()`:

```cpp
// Inside namespace GameValues
inline bool feature_my_mod = false;
inline float my_mod_scale = 2.0f;
```

```cpp
// Inside ActiveFeatureCount()
if (feature_my_mod) ++count;

// Inside ResetAll()
feature_my_mod = false;
my_mod_scale = 2.0f;
```

If you need a button that triggers a one-shot game call, use `std::atomic` (see `pending_power_spawn` and `pending_add_currency_type` in `GameValues.h`).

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
    // Runs once when libxposedmenu.so initializes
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

To add a brand-new tab, update `kTabLabels` and the `switch (GameValues::active_tab)` block inside `DrawMenu()` in `app/src/main/cpp/Menu.h`, and pass the new tab count to `MenuWidgets::DrawPillTabs(...)`.

#### 4. Build and test

```bash
gradle :app:assembleDebug
```

### Level 2 (intermediate): port the template to another Unity game

You have two ways to target a different Unity IL2CPP game:

#### Option A: quick prototype with `UniversalHooker` (no Kotlin edits)

`UniversalHooker` registers `targetPackage = "*"` in `AppHookCatalog`, so it injects `libxposedmenu.so` into any app you check inside LSPosed Manager's Scope. Replace the offsets and UI in `app/src/main/cpp/Game/` and `app/src/main/cpp/Menu.h`, build the APK, and launch the target game.

#### Option B: dedicated package module (recommended for clean projects)

1. **Declare the target package:** add your game's package ID to `domain/src/main/kotlin/com/riralab/tmpl/img/domain/model/TargetPackage.kt` and include it in `TargetPackage.ALL` so `MainViewModel` marks it as a dedicated hook in the launcher UI.
2. **Update static LSPosed scope and strings:** replace `com.kiloo.subwaysurf` in `app/src/main/res/values/arrays.xml` (`xposed_scope`) and update labels in `app/src/main/res/values/strings.xml`.
3. **Create a feature module:** copy `hook/feature/subwaysurf/` to `hook/feature/<target>/`, implement `Hooker` or `CompositeHooker` (calling `NativeImGuiLoader.installIfActivated(context)`), include `:hook:feature:<target>` in `settings.gradle.kts`, and add `implementation(projects.hook.feature.<target>)` in `app/build.gradle.kts`.
4. **Register the hooker:** add an instance of your new hooker to `hookers` inside `app/src/main/kotlin/com/riralab/tmpl/img/di/AppHookCatalog.kt`.
5. **Replace native hooks and menu:** swap out `app/src/main/cpp/Game/*` (`GameValues.h`, `Pointers.h`, `Patches.h`, `Hooks.h`) and `app/src/main/cpp/Menu.h` for the new game.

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
- **Native ABIs:** `abiFilters` in `app/build.gradle.kts` builds `arm64-v8a` and `armeabi-v7a`. Remove `armeabi-v7a` if you only ship 64-bit hooks, or add `#elif defined(__arm__)` branches in `Hooks.h` and `Pointers.h` to support 32-bit targets.

#### Native helper macros (`app/src/main/cpp/include/Misc.h`)

- `OFFSET("0x...")` resolves `g_il2cppBaseMap.startAddress + 0x...`.
- `HOOK("0x...", hook_fn, old_fn)` installs a Dobby hook relative to `libil2cpp.so`.
- `HOOKD("0x...", fn)` is shorthand when the hook is named `fn` and the trampoline is `old_fn`.
- `HOOKD_ABS(addr, fn)` hooks an absolute address (used for `nativeInjectEvent` in `main.cpp`).
- `HOOKD_NORIG("0x...", fn)` hooks without saving an original function pointer.
- `PATCH("0x...", "HEX")`, `PATCH_SWITCH("0x...", "HEX", flag)`, and `RESTORE("0x...")` manage KittyMemory patches relative to `libil2cpp.so`.
- `GetField<T>(instance, 0xOFFSET)` reads or writes a raw field pointer on an IL2CPP object instance.
