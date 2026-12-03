# CRYZEN CITY 2.0 (`com.newlab.cryzen`)

Android SAMP Mobile client & launcher built on **GTA: San Andreas Mobile 2.11 (`arm64-v8a`)** with native C++ hooks, ImGui UI overlays, voice chat, and automated GitHub Actions release builds.

- **Package ID:** `com.newlab.cryzen`
- **Version:** `v2.0.2-cryzen` (`versionCode: 4234802`)
- **Default Server:** `gta-irz.com:7777`
- **Target ABI / SDK:** `arm64-v8a` · `minSdk 28` · `compileSdk / targetSdk 36` · `NDK 26.2.11394342`

---

## สถานะระบบล่าสุด (System Progress Status)

> **กติกาการอัปเดต:** ทุกครั้งที่มีการอัปเดตโปรเจกต์ จะต้องอัปเดตตาราง **สถานะระบบล่าสุด** และเพิ่มรายการใน **ประวัติการอัปเดต (Update Log)** ด้านล่างเสมอ เพื่อระบุว่าระบบแต่ละส่วนพัฒนาไปถึงขั้นไหนแล้ว

| ระบบ / โมดูล | สถานะ | รายละเอียดความคืบหน้า |
| --- | :---: | --- |
| **Filesystem & Cloud Phone Compatibility** | ✅ เสร็จสมบูรณ์ | เพิ่ม `CUtil::ResolveCaseInsensitivePath` และ `OpenFileCaseInsensitive` พร้อม PLT hook `fopen`/`stat` ของ `libGame.so` (`0x8483E0`, `0x84F590`) + `NvFOpen` แก้ปัญหาค้าง/แครช `SIGSEGV` บนเครื่องคลาวด์ที่ `Android/data` แยกตัวพิมพ์เล็ก-ใหญ่ (Case-Sensitive) |
| **FPS & Frame Pacing (`CFPSFix`)** | ✅ เสร็จสมบูรณ์ | รองรับตัวเลือก `30 / 60 / 90 / 120 FPS`, รองรับ Refresh Rate จอ `60Hz / 90Hz / 120Hz`, ใช้ `SLEEP_GUARD` + `yield` ลด jitter, ลด `FLog` I/O stall, และ throttle far-LOD streaming |
| **In-Game Settings UI (`SettingsUI`)** | ✅ Build ผ่าน (รอทดสอบในเครื่อง) | สร้างหน้า **CRYZEN SETTINGS** แบบโมดูลาร์ (ImGui โปร่งแสงสไตล์ Cryzen) แบ่ง 4 แท็บ (`กราฟิก & FPS`, `HUD & การเล่น`, `เสียง & ไมค์`, `Custom / อื่นๆ`), เปิดได้จากปุ่ม `SET`, คำสั่ง `/settings`, และแทนหน้า Pause/Settings เดิมของ GTA SA (พร้อมปุ่มเปิดแผนที่เดิม) และบันทึกลง `SAMP/settings.ini` (CI Run `#114` ✅) |
| **Inventory & Hotbar UI (`InventoryUI`)** | ✅ ใช้งานได้ | ระบบกระเป๋า ImGui, Hotbar, Snapshot 3D โมเดล/TXD และซิงค์เซิร์ฟเวอร์ `$MS|INV` |
| **Touch / TextDraw Input Routing** | ✅ ใช้งานได้ | ป้องกัน touch ทะลุเมื่อเปิด Dialog/Keyboard/Inventory/Settings และรองรับการกด HUD ระหว่าง `SelectTextDraw` |
| **Voice Chat (`SAMPVOICE`)** | ✅ ใช้งานได้ | เชื่อมต่อ Voice Chat v3.1 พร้อมปุ่มไมค์และตัวปรับระดับเสียงในเกม |
| **Particle / Smoke Effects (`FxEmitterBP_c`)** | ⏳ รอต่อยอด | คงระบบควันและ Particle เดิมไว้ครบ พร้อม toggle `bEnableParticles` สำหรับต่อยอดธีม/เอฟเฟกต์แนวอนิเมะในอนาคต |
| **CI/CD Auto Build (`.github/workflows/build.yml`)** | ✅ ใช้งานได้ | Build Release APK + Native Debug Symbols อัตโนมัติทุกครั้งที่ push เข้า `main` |

---

## โครงสร้างโปรเจกต์ (Project Structure)

```text
app/
├── build.gradle                                      # การตั้งค่า Gradle, NDK, Signing, ABI (arm64-v8a)
└── src/main/
    ├── java/com/kurdish/roleplay/
    │   ├── launcher/                                 # Launcher UI, อัปเดตไฟล์, ตั้งค่าเบื้องต้น (MainActivity, HomeFragment, SettingsActivity)
    │   └── game/                                     # Activity เกม, Native bridge (SAMP.java), HUD/Dialog/Inventory/Tab Java UI
    ├── jniLibs/arm64-v8a/                            # Native libs (libGame.so, libGlossHook.so, libbass.so, libflutter.so, ฯลฯ)
    └── cpp/
        ├── opus/                                     # Opus audio codec สำหรับ Voice Chat
        └── multiplayer/
            ├── CMakeLists.txt                        # C++20 build target: libsamp.so
            ├── gta-reversed/                         # โครงสร้าง/Hook ฝั่ง GTA SA (MobileMenu, MobileSettings, CFileMgr, Streaming, Timer)
            └── samp/
                ├── main.cpp / main.h                 # Entrypoint, MainLoop, Signal handler, FLog
                ├── hooks/Hooks.cpp, Patches.cpp      # Native/PLT/Inline hooks และ memory patches สำหรับ GTA 2.11
                ├── performance/CFPSFix.cpp           # Frame pacing & Refresh-rate-aware FPS limiter
                ├── Settings/Settings.cpp, Settings.h # โหลดและบันทึกค่าตั้งค่าลง SAMP/settings.ini
                ├── Utils/CUtil.cpp, CUtil.h          # Case-insensitive VFS, texture lookup cache
                ├── UI/                               # Chat (/settings, /chat, /sms), Dialog, ScoreBoard, PlayerTags, TextDraw
                └── GUI/widgets/                      # ImGui Widgets (SettingsUI, InventoryUI, ButtonPanel, Keyboard, VoiceButton)
```

---

## ประวัติการอัปเดต (Update Log)

### `2026-12-03` — Modular In-Game Settings UI (`main` @ `2b2518b` → `0853c0d`, CI Run `#114` ✅)
- **ความคืบหน้าของระบบ:** Build Release APK ผ่านแล้ว พร้อมติดตั้งทดสอบหน้าตั้งค่าในเกม (`SettingsUI`) และต่อยอดเพิ่มรายการ Custom ได้ในอนาคต
- **รายละเอียด:**
  - สร้าง [`SettingsUI.h`](app/src/main/cpp/multiplayer/samp/GUI/widgets/SettingsUI.h) และ [`SettingsUI.cpp`](app/src/main/cpp/multiplayer/samp/GUI/widgets/SettingsUI.cpp) (4 แท็บ: กราฟิก & FPS, HUD & การเล่น, เสียง & ไมค์, Custom / อื่นๆ)
  - เพิ่ม `CSettings::Save()` / `ResetVisualGameplayDefaults()` และค่าตั้งค่าใหม่ (`DrawDistance`, `CustomFOV`, `SFXVolume`, `MusicVolume`, `EnableParticles`, `ShowMemDebug`) ใน [`Settings.cpp`](app/src/main/cpp/multiplayer/samp/Settings/Settings.cpp)
  - เพิ่มรองรับจอ `90Hz -> 90 FPS` ใน [`CFPSFix.cpp`](app/src/main/cpp/multiplayer/samp/performance/CFPSFix.cpp)
  - เชื่อมช่องทางเปิด 3 ทาง: ปุ่ม `SET` ใน [`ButtonPanel.cpp`](app/src/main/cpp/multiplayer/samp/GUI/widgets/ButtonPanel.cpp), คำสั่ง `/settings` ใน [`Chat.cpp`](app/src/main/cpp/multiplayer/samp/UI/Chat.cpp), และ hook `MobileMenu::InitForPause` / `MainMenuScreen::OnSettings` ใน [`MobileMenu.cpp`](app/src/main/cpp/multiplayer/gta-reversed/game_sa/Mobile/MobileMenu/MobileMenu.cpp) (พร้อมปุ่ม `แผนที่ (Map)` สำหรับเข้าแผนที่เดิม)
  - อัปเดต [`Hooks.cpp`](app/src/main/cpp/multiplayer/samp/hooks/Hooks.cpp) ให้รองรับ touch modal, `DrawDistance`, `CustomFOV`, และ `bEnableParticles`

### `2026-12-03` — FPS Stability & Stutter Reduction (`main` @ `59ab4f8`, CI Run `#112` ✅)
- **ความคืบหน้าของระบบ:** ลดอาการเฟรมกระตุก (Micro-stutter) จาก I/O และ Streaming บนทั้งเครื่องจริงและเครื่องคลาวด์ (คงระบบควัน/Particle ไว้ครบ)
- **รายละเอียด:**
  - Cache missing texture warnings ใน [`CUtil.cpp`](app/src/main/cpp/multiplayer/samp/Utils/CUtil.cpp) ให้แจ้งเตือนครั้งเดียวต่อชื่อ
  - ลด `fflush` ใน `FLog` ของ [`main.cpp`](app/src/main/cpp/multiplayer/samp/main.cpp) เป็นทุก 32 บรรทัดหรือเมื่อพบ error/crash
  - Throttle `RequestPcLikeFarLodStreamingAroundCamera()` และลบ duplicate hook `_ZN7CObject6RenderEv` ใน [`Hooks.cpp`](app/src/main/cpp/multiplayer/samp/hooks/Hooks.cpp)
  - ปรับ `CFPSFix::ProcessFrame()` ให้ใช้ `SLEEP_GUARD` + `yield` ลดการหลุดจังหวะ VSync

### `2026-12-03` — Cloud Phone / Case-Sensitive Storage Fix (`main` @ `03ab772`, CI Run `#111` ✅)
- **ความคืบหน้าของระบบ:** แก้ปัญหาเกมแครช `SIGSEGV` ตอนเปิดบนเครื่องคลาวด์/ROM ที่ `Android/data` แยกตัวพิมพ์เล็ก-ใหญ่ (จาก `audio/config/bankslot.dat` vs `audio/CONFIG/BankSlot.dat`)
- **รายละเอียด:**
  - เพิ่ม `CUtil::ResolveCaseInsensitivePath` และ `CUtil::OpenFileCaseInsensitive` พร้อม cache
  - ติดตั้ง PLT hook `fopen@LIBC` (`0x8483E0`) และ `stat@LIBC` (`0x84F590`) บน `libGame.so` และอัปเดต `NvFOpen`, `CFileMgr::OpenFile`, `AEVehicleAudioEntity`, `CGPS`
  - ทดสอบติดตั้งจริงบนเครื่องคลาวด์แล้ว: เข้าเซิร์ฟเวอร์ `gta-irz.com:7777` ได้ปกติ

### `2026-12-03` — Baseline Server Configuration (`main` @ `5054c08`, CI Run `#110` ✅)
- **ความคืบหน้าของระบบ:** Base build `v2.0.2-cryzen` ชี้ปลายทางเซิร์ฟเวอร์ไปยัง `gta-irz.com:7777`

---

## การ Build (CI/CD & Local)

- **GitHub Actions (แนะนำ):** ทุกการ push เข้า branch `main` หรือสร้าง tag `v*` จะรัน workflow [`.github/workflows/build.yml`](.github/workflows/build.yml) เพื่อคอมไพล์ `Release APK` (`launcher-v2.0.2-cryzen.apk`) และ `Native Debug Symbols` อัตโนมัติ
- **Build ในเครื่อง:** ต้องใช้ JDK 17, Android SDK Platform 36, NDK `26.2.11394342`, และ CMake `3.22.1`:
  ```bash
  ./gradlew assembleRelease
  ```
