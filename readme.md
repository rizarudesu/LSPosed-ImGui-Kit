# LSPosed-ImGui-Kit

Template sekaligus implementasi modul **LSPosed + Native Dear ImGui Overlay** (`com.riralab.tmpl.imgui`) berbasis **Clean Architecture multi-modul** untuk game Unity IL2CPP di Android, dilengkapi UI launcher **Jetpack Compose Material 3**, engine **Dear ImGui v1.93.2 + Dobby + KittyMemory**, serta implementasi fitur **Subway Surfers** (`com.kiloo.subwaysurf`, `arm64-v8a`) dengan antarmuka sentuh modern bertema *Obsidian Cyber*.

---

## Keunggulan Dibanding Referensi ([fedes1to/XposedImGuiMenu](https://github.com/fedes1to/XposedImGuiMenu))

Proyek ini terinspirasi dari konsep dasar [fedes1to/XposedImGuiMenu](https://github.com/fedes1to/XposedImGuiMenu), namun dibangun ulang dan ditingkatkan secara menyeluruh pada sisi arsitektur Kotlin/Android, keamanan loader native, kualitas UI launcher, dan ergonomi menu ImGui:

| Aspek | Referensi (`fedes1to/XposedImGuiMenu`) | `LSPosed-ImGui-Kit` (Repo Ini) |
| :--- | :--- | :--- |
| **Arsitektur Proyek** | Single-module `:app`, satu kelas `Inject.java`, tanpa layer domain/testing | **Clean Architecture 10 modul** (`:core:*`, `:domain`, `:data`, `:hook:*`, `:app`) dengan `build-logic` convention plugins & unit test (`JUnit`, `MockK`, `Truth`) |
| **Launcher & Konfigurasi UI** | Belum ada launcher (`TODO: Implement launcher` pada README referensi) | **Jetpack Compose + Material 3** (`MainActivity`) menampilkan status aktivasi LSPosed, verifikasi hooker, toggle **Activated (ImGui Menu)**, serta ikon & nama target aktif secara otomatis |
| **Entry Point & Scope LSPosed** | `IXposedHookZygoteInit` (`LoadedApk.createAppFactory`) dengan 1 string `app_name` hardcode | `IXposedHookLoadPackage` + `Instrumentation.callApplicationOnCreate` (`AtomicBoolean` guard, filter proses utama), `AppHookCatalog` per-target + **`UniversalHooker` (`"*"`)** fallback untuk game Unity lain |
| **Loader Native & Deteksi ABI** | Menyalin `.so` ke `/data/user/0/<pkg>/cache` via `available()` & `Build.SUPPORTED_ABIS[0]` | `NativeImGuiLoader` mendeteksi ABI proses aktual (`Process.is64Bit()` → `SUPPORTED_64_BIT_ABIS` / `SUPPORTED_32_BIT_ABIS`), mengekstrak aman ke `codeCacheDir` secara atomik, lalu memanggil `nativeInit(appContext, gameClassLoader)` |
| **Resolusi `UnityPlayer` & Input** | `FindClass` di `JNI_OnLoad`, mencari 1 signature `nativeInjectEvent` | `resolveUnityPlayer(env, gameClassLoader)` menggunakan classloader game yang ter-hook, mendukung 2 signature `nativeInjectEvent` (`(InputEvent)Z` dan `(InputEvent, I)Z`), dan guard `std::atomic<bool>` pada `hack_thread` |
| **IPC & Status Verifikasi** | Tidak tersedia | `PrefsFeatureConfigRepository` (`MODE_WORLD_READABLE`) + `ConfigReader` (`XSharedPreferences` dengan fallback `ContentProvider` melalui `ConfigBridgeProvider`) + `HookStatusReporter` |
| **Tampilan & Arsitektur ImGui** | Window standar `400x400`, `ScaleAllSizes(4.0f)`, 1 checkbox contoh, menu hilang saat tombol Close ditekan | **Dear ImGui v1.93.2** bertema *Obsidian Cyber* (`MenuTheme.h`, `MenuWidgets.h`, `Menu.h`): skala responsif berbasis DP (portrait/landscape), floating pill draggable (`SUBWAY MOD [N]`), animasi `ToggleSwitch`, `StepperSlider` (`-`/`+`), toast feedback, dan antrean `std::atomic` **thread-safe** ke Unity Main Thread (`UnityTimeManager::Update`) |
| **Dependensi Native & Clone** | Mengandalkan `.gitmodules` (harus `git clone --recursive`) + menyertakan binary curl prebuilt | Dependensi `ImGui`, `Dobby`, dan `KittyMemory` terintegrasi rapi tanpa submodule sehingga cukup `git clone` biasa tanpa `--recursive` |
| **Fitur Siap Pakai** | Template kosong (`Hooks.h` / `GameValues.h` placeholder) | **20+ fitur Subway Surfers (`arm64-v8a`)** siap pakai dalam 5 tab (**Player**, **Powers**, **Economy**, **Unlocks**, **Presets**) |

---

## Fitur Bawaan Subway Surfers (`arm64-v8a`)

Seluruh fitur dikendalikan langsung di dalam game melalui overlay ImGui 5-tab (`app/src/main/cpp/Menu.h`, `Game/GameValues.h`, `Game/Hooks.h`, `Game/Pointers.h`):

1. **Tab `Player` (Survivability, Movement & Physics)**
   - **God Mode**: Kebal tabrakan kereta/penghalang dan bebas stumble (`StumbleBehaviour`, `CharacterStumble`, `NoLowerCollision`, `NoCornerCollision`).
   - **Ghost Mode (No Clip)**: Menembus rintangan via `CharacterMotor::set_ColliderEnable(false)` / `CharacterCollision`.
   - **Infinite Air Jump**: Lompat di udara tanpa batas (`get_CanJump`, `get_HasMultiJumpsRemaining`, `get_JumpLimit`).
   - **High Jump** (`1.0x – 5.0x`) & **Low Gravity** (`0.20x – 2.00x`).
   - **Run Speed Hack** (`1.0x – 6.0x`), **Fast Lane Switch**, dan **Game TimeScale** (`0.25x – 4.00x`, tetap menjaga `0.0f` saat game di-pause).
2. **Tab `Powers` (Modifiers & Instant Spawn)**
   - **Infinite Powerups**: Menahan `_elapsedTime` powerup aktif (dengan opsi **Include Jetpack Flight** agar aman saat ingin turun).
   - **Powerup Duration Boost** (`1.0x – 10.0x`) & **Auto Coin Magnet**.
   - **Instant Spawn (Unity Main Thread)**: Tombol cepat untuk **Jetpack**, **Coin Magnet**, **Super Sneakers**, **2x Score**, **Hoverboard**, **Shield**, dan **Headstart Boost**.
3. **Tab `Economy` (Wallet, Revive & Multipliers)**
   - **Unlimited Wallet**: Saldo melimpah + proteksi belanja tanpa mengurangi saldo (`WalletModel::GetCurrency`, `CanAfford`, `RemoveCurrency`).
   - **Free Key Revive**: Revive tanpa mengurangi Keys.
   - **Coin Pickup Multiplier** (`1x – 100x`) & **Custom Score Multiplier** (`30x – 500x`).
   - **Inject Persistent Currency**: Tambah **+100K Coins**, **+500 Keys**, **+100 Boards**, dan **+100 Boosters** langsung ke `WalletModel`.
4. **Tab `Unlocks` (Collection & Ads Bypass)**
   - **Unlock All Characters**: Membuka seluruh karakter dan outfit.
   - **Unlock All Hoverboards**: Membuka seluruh hoverboard dan upgrade board.
   - **No Interstitial & Banners**: Memblokir iklan pop-up interstitial dan banner.
   - **Instant Rewarded Ads**: Klik tombol rewarded ad langsung mengklaim hadiah tanpa menunggu iklan (tetap aktif meski offline/capped).
5. **Tab `Presets` (Quick Presets & Diagnostics)**
   - Preset sekali ketuk: **God Runner**, **Coin Farmer**, **Max Chaos**, dan **Reset All**.
   - Diagnostik runtime: base address `libil2cpp.so`, status pointer `Motor` / `Power` / `Wallet`, serta jumlah mod aktif.

---

## Arsitektur Modul

```text
app ──▶ hook/feature/subwaysurf ──▶ hook/runtime / hook/api ──▶ domain ──▶ core/common
 │  └──▶ hook/feature/universal ──┘        │
 └──▶ data ────────────────────────────────┴──────────────────▶ core/config
```

- `core/common` — antarmuka `Logger`, ekstensi `ClassLoader`, dan helper logging.
- `core/config` — konstanta kontrak IPC konfigurasi (`ConfigContract`).
- `core/testing` — utilitas pengujian (`FakeLogger`).
- `domain` — model, kontrak repository, dan usecase murni JVM (tanpa dependensi Android/Xposed).
- `data` — `PrefsFeatureConfigRepository` (`MODE_WORLD_READABLE` dengan fallback `MODE_PRIVATE`) dan `ConfigBridgeProvider`.
- `hook/api` — kontrak `Hooker`, `CompositeHooker`, `FeatureHook`, `HookCatalog`, dan `HookContext`.
- `hook/runtime` — `HookDispatcher`, `ConfigReader`, `HookStatusReporter`, `NativeImGuiLoader`, `XposedLogger`, dan `XposedCompat`.
- `hook/feature/subwaysurf` & `hook/feature/universal` — hooker khusus target (`com.kiloo.subwaysurf`) serta fallback universal untuk game Unity lain.
- `app` — entry LSPosed (`XposedEntry`), UI Jetpack Compose (`MainActivity`), DI (`AppContainer`, `AppHookCatalog`), dan kode native ImGui C++ (`app/src/main/cpp/`).
- `build-logic` — convention plugins Gradle (`mymodule.android.application`, `mymodule.android.library`, `mymodule.android.compose`, `mymodule.jvm.library`).

---

## Prasyarat, Build & Pengujian

- **Android SDK** (`compileSdk` / `targetSdk` 35, `minSdk` 26) — pastikan `ANDROID_HOME` atau `local.properties` (`sdk.dir=...`) tersedia.
- **NDK** `28.2.13676358` & **CMake** `3.22.1`.
- **JDK**: mendukung JDK 17–25 (bytecode target JVM 17; gunakan Gradle 9.2+ jika menjalankan build dengan JDK 25).

```bash
# Verifikasi konfigurasi Gradle
gradle help

# Jalankan seluruh unit test
gradle :domain:test :hook:api:testDebugUnitTest :hook:runtime:testDebugUnitTest :app:testDebugUnitTest

# Build APK debug (termasuk kompilasi native libxposedmenu.so)
gradle :app:assembleDebug
```

*(Ganti `gradle` dengan `./gradlew` jika wrapper sudah dibuat.)*

---

## Pemasangan di LSPosed

1. Install APK hasil build (`app/build/outputs/apk/debug/app-debug.apk`) pada perangkat/emulator Android **berbasis `arm64-v8a`** (atau Android 11+ `x86_64` dengan ARM64 translation) yang terpasang LSPosed.
2. Buka **LSPosed Manager**, aktifkan modul ini, lalu centang aplikasi target (misalnya **Subway Surfers** `com.kiloo.subwaysurf`) pada **Scope**.
   - Yang dicentang pada Scope adalah **aplikasi target**, bukan `System Framework`.
   - Jika game tidak tampil di daftar Scope, buka menu `⋮` → **Hide** di LSPosed Manager dan hilangkan centang **Games**.
3. Buka aplikasi modul dan pastikan switch **Activated (ImGui Menu)** menyala (`ON`).
4. Jalankan game target; menu overlay ImGui akan muncul dan dapat di-minimize menjadi floating pill.

---

## Menambah / Mengganti Target Game

1. Tambahkan konstanta package di `domain/src/main/kotlin/com/riralab/tmpl/img/domain/model/TargetPackage.kt`.
2. *(Opsional)* Tambahkan `<meta-data android:name="xposedscope" android:resource="@array/xposed_scope" />` di `AndroidManifest.xml` & `app/src/main/res/values/arrays.xml`.
3. Buat modul `hook/feature/<target>/` yang mengimplementasikan `Hooker` / `CompositeHooker`, lalu daftarkan di `app/src/main/kotlin/com/riralab/tmpl/img/di/AppHookCatalog.kt`.
4. Sesuaikan offset & fitur native di `app/src/main/cpp/Game/` (`GameValues.h`, `Pointers.h`, `Patches.h`, `Hooks.h`) serta UI di `app/src/main/cpp/Menu.h`.
