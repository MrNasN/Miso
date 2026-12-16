# Miso Desktop (3D Edition)

A lightweight, pure-C11 Win32 interactive 3D desktop companion for **Windows 10 and Windows 11** (**64-bit x64** and **32-bit x86**). Miso sits in a transparent, always-on-top desktop overlay with a 60% mechanical keyboard and mouse, animates in real time as you type and move your mouse, and runs completely locally with zero external runtime dependencies.

---

## Download & Quick Start

1. Go to the [**GitHub Releases**](https://github.com/MrNasN/Miso/releases) page and download **`Miso.zip`** from the latest release.
2. Extract **`Miso.zip`** to any folder.
3. Run:
   - **`Miso.exe`** on 64-bit Windows (`x64`)
   - **`Miso-x86.exe`** on 32-bit Windows (`x86`)
4. Miso appears in the bottom-right corner of your desktop without stealing window focus.
   - **Move:** Left-click and drag Miso anywhere on the screen.
   - **Pet:** Click Miso or rub the cursor back and forth over Miso's head.
   - **Customize & Control:** **Right-click** Miso to access coats, eye colors, glasses, festive outfits (presets + mix-and-match hats, scarves, and red reindeer nose), privacy settings, typing sounds, key popups, layout options, startup toggle, sleep timer, size, custom cat name, and more.

---

## Antivirus Notice (Windows Defender / Smadav) & Source Verification

Some antivirus tools—especially **Smadav**, **Windows Defender**, or **Windows SmartScreen**—may block, warn about, or automatically close `Miso.exe` / `Miso-x86.exe`.

### Why this happens (False Positive)
1. **Unsigned Executable:** Miso is a free, open-source indie project compiled without a paid commercial Authenticode code-signing certificate. Windows SmartScreen and heuristic scanners treat unsigned `.exe` files with extra caution.
2. **Background Raw Keyboard Input (`RIDEV_INPUTSINK`):** To animate Miso's paws and mini keyboard while you type in *other* applications (like your editor or browser), Miso registers for passive Win32 Raw Input (`RegisterRawInputDevices` with `RIDEV_INPUTSINK`) and checks whether a focused field is a password box so it can hide key popups. Behavioral antivirus engines (such as Smadav and Windows Defender heuristics) often classify any unsigned app that monitors keyboard events outside its own window as suspicious—even when it is harmless.

### How to verify it is safe
- **100% Open Source:** Every line of code is right here in [`source/src/`](source/src/). You can inspect the code yourself or compile it directly from source using the build scripts below.
- **Fully Offline & Local:** Miso imports no networking libraries (`WinINet`, `WinHTTP`, `Winsock`), never connects to the internet, and never logs or saves keystrokes to disk.
- **Built-in Password Privacy:** When a password field is focused (or Privacy Mode is toggled manually), Miso stops displaying floating key chips, stops lighting up keys, moves paws to neutral positions, and puts on sunglasses or closes its eyes.
- **Minimal Storage:** Only your UI preferences (window coordinates, size, coat, eye color, glasses, festive hat/scarf/nose selection, cat name, and toggles) are stored locally under `HKEY_CURRENT_USER\Software\MisoDesktop\WindowSettings` (plus an optional `Run` entry if you explicitly enable **Start with Windows**).

### How to whitelist Miso if your antivirus closes or blocks it

#### Windows Defender (Windows Security)
1. Open **Windows Security** → **Virus & threat protection**.
2. Under **Virus & threat protection settings**, click **Manage settings**.
3. Scroll down to **Exclusions** and click **Add or remove exclusions**.
4. Click **Add an exclusion** → **Folder** (or **File**) and select the folder where you extracted `Miso.exe`.

*(If Windows SmartScreen shows **"Windows protected your PC"**, click **More info** → **Run anyway** after verifying the download from this repository.)*

#### Smadav
1. Open **Smadav** (or click the blocked/quarantined notification if Smadav closed Miso).
2. Open the **Quarantine / History** or **Settings → Exceptions (Whitelist)** tab.
3. Add `Miso.exe` (or `Miso-x86.exe`) / its folder to the **Exception / Whitelist** so Smadav stops terminating it.

---

## Features

- **Pure C11 Win32 Binary:** Zero third-party frameworks, OpenGL/DirectX drivers, or WebView runtimes—links only standard Windows system DLLs (`user32`, `gdi32`, `advapi32`, `winmm`, plus dynamically loaded `ole32` / `oleaut32` for UI Automation password checks and `shell32` only if you click the author link).
- **2x Supersampled Software 3D Renderer:** Banded `2x2` SSAA software rasterizer (`render.c`) with 16-bit depth buffering, procedural fur textures, Catmull-Rom limbs/tail, and a crisp sticker outline pass.
- **Continuous Proportional Typing Gaze:** Maps every physical key to 3D world coordinates `(kx, kz)` and computes smooth head yaw (`atan2f`) and pupil tracking across the entire 60% ANSI keyboard.
- **Multi-Language & Arabic Layout Support:** Tracks the active foreground thread's keyboard layout (`HKL`), including Windows 11 UWP/`CoreWindow` apps and Notepad, updating 3D keycap legends and floating key popups (with shaped Unicode/Arabic rendering).
- **Mechanical Switch Audio Synthesizer:** Background `waveOut` polyphonic mixer (`sound.c`) generating low-latency tactile switch clicks (`down_alpha`, `down_wide`, `up_key`, `mouse_click`), plus optional custom `sounds\*.wav` overrides.
- **Automatic & Manual Password Privacy:** Detects Win32 `ES_PASSWORD` / `EM_GETPASSWORDCHAR`, `Credential Dialog Xaml Host`, and UI Automation `CurrentIsPassword` / bilingual keywords, putting on 3D sunglasses or closing Miso's eyes.
- **Deep Customization:** **26 coat presets**, **14 eye colors** (including heterochromia), **8 glasses styles** in **13 frame colors**, **4 festive holiday outfits** (**Classic Santa**, **Christmas Elf**, **Cute Reindeer**, and **Frosty Winter**) with independent mix-and-match **hats**, **knitted scarves**, and toggleable **Red reindeer nose**, plus **custom Unicode cat name**, **random cat sayings**, **left/right mouse placement**, **cursor tracking**, **sleep timers**, **window sizes**, and **optional Start with Windows**.

---

## Repository Structure

```text
├── LICENSE
├── README.md
└── source/
    ├── build-gcc.cmd        # Windows MSYS2/MinGW-w64 build script (x64 + x86)
    ├── build-msvc.cmd       # Visual Studio MSVC x64/x86 build script
    ├── build_windows.py     # Python build driver (Windows MSYS2 or Linux MinGW cross-compile)
    ├── art/
    │   └── draw.py          # Legacy 2D sprite/icon generator helper
    ├── build/
    │   └── Miso.ico         # Multi-resolution application icon
    └── src/
        ├── miso.h           # Shared constants, enums, options/state structs, and module APIs
        ├── main.c           # Win32 host window, Raw Input, HKL translation, UIA password monitor, menus & Registry
        ├── reactions.c      # 60-key layout mapping, paw kinematics, proportional gaze, idle/sleep/speech logic
        ├── render.c         # 2x SSAA 3D software rasterizer, procedural coats, eyewear, GDI Unicode overlays
        ├── sound.c          # Thread-safe WinMM waveOut audio synthesizer & custom WAV loader
        ├── win32.h          # Self-contained Win32 declarations for freestanding builds
        ├── Miso.rc          # Resource script (icon, manifest, VERSIONINFO)
        └── Miso.manifest    # Architecture-neutral ("*") asInvoker + PerMonitorV2 DPI manifest
```

---

## Code & Architecture Walkthrough

```mermaid
flowchart LR
    OS["Windows Desktop"] -->|"WM_INPUT (RIDEV_INPUTSINK)"| Main["main.c (Win32 Shell & UI)"]
    FG["Focused App"] -->|"GetGUIThreadInfo + CoreWindow HKL + ToUnicodeEx"| Main
    UIA["password_thread_proc (STA UIA + EM_GETPASSWORDCHAR)"] -->|"pw_detected"| Main
    Main -->|"miso_key / miso_mouse / miso_pointer"| React["reactions.c (Kinematics & Behavior)"]
    React -->|"miso_sound_key / miso_sound_mouse"| Sound["sound.c (waveOut Audio Thread)"]
    Main -->|"WM_TIMER -> miso_step"| React
    React -->|"MisoState"| Render["render.c (2x SSAA 3D + GDI Overlay)"]
    Render -->|"Premultiplied BGRA DIB"| Main
    Main -->|"UpdateLayeredWindow (ULW_ALPHA)"| Overlay["Transparent Always-on-Top Overlay"]
    Main <-->|"HKCU\\Software\\MisoDesktop"| Reg["Windows Registry Settings V6"]
```

### 1. Shared Contracts (`source/src/miso.h`)
Defines all shared state and configuration interfaces between the Win32 shell, simulation engine, 3D renderer, and audio mixer:
- **Logical Canvas & Limits:** `MISO_WIDTH = 320`, `MISO_HEIGHT = 272`, `MISO_KEY_COUNT = 60`, `MISO_MAX_CHIPS = 16`, `MISO_MAX_HELD = 16`, `MISO_NAME_MAX = 32`, `MISO_SPEECH_MAX = 64`.
- **Enums:** `COAT_COUNT = 26`, `EYE_COUNT = 14`, `GLASSES_STYLE_COUNT = 8`, `GCOL_COUNT = 13`, `HAT_COUNT = 5` (`HAT_NONE`, `HAT_SANTA`, `HAT_ELF`, `HAT_REINDEER`, `HAT_BEANIE`), `SCARF_COUNT = 5` (`SCARF_NONE`, `SCARF_SANTA`, `SCARF_ELF`, `SCARF_REINDEER`, `SCARF_FROSTY`), idle actions (`ACT_LOOK_L` through `ACT_TAIL`), and privacy styles (`PRIVACY_GLASSES`, `PRIVACY_CLOSE_EYES`).
- **`MisoOptions` & `MisoState`:** Holds user toggles, coat/eye/glasses/hat/scarf/reindeer-nose selections, paw positions (`MisoPawState`), key glow states (`MisoKeyState`), floating key popups (`MisoChip`), held-key tracking (`MisoHeldKey`), head/gaze angles (`turn`, `nod`, `tilt`, `gaze_x`, `gaze_y`), speech bubble buffers, and timers.

### 2. Win32 Host, Input & Privacy Monitor (`source/src/main.c`)
- **Single Instance & DPI:** Acquires `Local\MisoDesktop.MainInstance` mutex and enables `PerMonitorV2` DPI awareness dynamically (`SetProcessDpiAwarenessContext`, falling back to `SetProcessDPIAware`).
- **Non-Stealing Transparent Window:** Created with `WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE` and returns `MA_NOACTIVATE` on `WM_MOUSEACTIVATE` so clicking or dragging Miso never steals focus from your active app. Renders via a 32-bit DIB section and `UpdateLayeredWindow(..., ULW_ALPHA)`.
- **Passive Global Raw Input (`use_reactions`, `read_input`):** Registers mouse (`{1, 2}`) and keyboard (`{1, 6}`) with `RIDEV_INPUTSINK` to capture scan codes, mouse deltas, button presses, and scroll wheel events across the desktop.
- **Multi-Language `HKL` Detection (`foreground_hkl`, `translate_key_to_label`):**
  - Uses `GetGUIThreadInfo` to find the focused child thread and enumerates child `Windows.UI.Core.CoreWindow` / `InputSiteWindowClass` controls for Windows 11 UWP apps and Notepad.
  - Calls `ToUnicodeEx(..., 0x04, hkl)` (flag `0x04` preserves dead-key composition state) and `CharUpperBuffW` so Arabic characters/ligatures and accented letters render properly without disrupting typing.
- **Background Password Detection (`password_thread_proc`):**
  - Runs on a dedicated STA COM thread (`COINIT_APARTMENTTHREADED`), deferred until actual key/click activity arrives (`app.pw_armed`) and cooldown-gated.
  - Performs fast Win32 checks (`Credential Dialog Xaml Host`, `ES_PASSWORD`, `EM_GETPASSWORDCHAR` via `SendMessageTimeoutW`), then falls back to `IUIAutomation_GetFocusedElement` (`CurrentIsPassword` and English/Arabic `UIA_EditControlTypeId` label checks).
- **Owner-Drawn Menu, Festive Outfits & Settings Persistence:**
  - Builds custom color swatches (`OMENU_SWATCH`, including coat, eye, glasses, hat, and scarf swatches via `miso_hat_swatch` / `miso_scarf_swatch`) and glasses preview icons directly in DIB memory (`draw_menu_glyph_dib`, `draw_glasses_menu_icon`).
  - Organizes **Festive outfits** with one-click full presets (`Classic Santa`, `Christmas Elf`, `Cute Reindeer`, `Frosty Winter`, `None`) plus independent `Hat (Mix & Match)`, `Scarf (Mix & Match)`, and `Red reindeer nose` controls.
  - `open_rename_dialog()` constructs an in-memory Win32 `DLGTEMPLATE` with `DialogBoxIndirectParamW`.
  - Saves binary preferences under `HKCU\Software\MisoDesktop\WindowSettings` (`Settings` V6 `0x4D495336u`), automatically migrating Legacy, V2, V3, V4, and `SettingsV5` structs cleanly, and saves on `WM_ENDSESSION` / `WM_DESTROY`.
  - Optional **Start with Windows** manages `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` and `StartupApproved\Run` with `--startup`.

### 3. Kinematics, Gaze & Idle Behavior (`source/src/reactions.c`)
- **60% ANSI Layout (`KEY_DEFS[60]`):** Maps Set 1 scan codes (plus extended arrows, `F1`–`F12`, modifiers, and navigation keys) to physical 3D world coordinates and splits left/right paws ergonomically.
- **Continuous Proportional Gaze:** Computes `atan2f(s->last_key_x, key_dz)` from the exact pressed key coordinates so head turn and eye pupils track smoothly across every row and column.
- **Privacy Masking (`miso_privacy_active`):** Blocks `spawn_chip()` and key glows, moves paws to neutral hover positions instead of actual keys, and animates either `glasses_t` (sunglasses) or `lid` (eyes shut + head averted).
- **Idle & Interactive Animations:** Schedules blinks, random ear twitches, glances, head tilts, paw licking (`ACT_LICK`), stretches (`ACT_STRETCH`), yawns (`ACT_YAWN`), tail wags (`ACT_TAIL`), happy petting bounces (`miso_pet_pulse`), spin (`miso_trigger_spin`), sleeping (`20s` / `1m` / `2m` / `5m` / `Never`), and cat speech pools (`SPEECH_IDLE`, `SPEECH_PET`, `SPEECH_WAKE`).
- **Adaptive Timer (`miso_recommended_interval_ms`):** Runs at `16 ms` (~60 FPS) during active typing/mouse/animations, relaxes to `28 ms` / `45 ms` when lightly active/idle, and drops to `100 ms` (10 FPS) once asleep.

### 4. 3D Software Rasterizer & 2D Overlays (`source/src/render.c`)
- **Banded 2x SSAA Pipeline (`miso_render_scene`):** Renders triangles into `BAND_OUT_H = 32` (`64` supersampled rows per band) with `MAX_VERTICES = 1536`, `MAX_INDICES = 8192`, and a 16-bit depth buffer, then `2x2` box-filters down to premultiplied BGRA and frees/trims caches cleanly (`miso_render_trim`) when idle/asleep. Adjusts vertical camera headroom (`setup_camera`) when headwear is active so hats and antlers frame without clipping.
- **Procedural Coats & Geometry:** Synthesizes `128 x 128` body and head fur textures (`PAT_TABBY`, `PAT_CALICO`, `PAT_POINTS`, `PAT_BICOLOR`, `PAT_SPOTTED`), torso surface lathe (`eval_body_slice` / `build_body_mesh`), Catmull-Rom tail, quadratic front arms, animated 60-key desk + mouse, 3D eyewear (`draw_eyewear`), and an 8-neighbor sticker rim outline pass.
- **3D Festive Headwear & Scarves:**
  - `draw_scarf` conforms a U-draped ribbed knit collar directly around the torso's neck surface (`eval_body_slice`), paired with a striped hanging chest tail clearing the right upper arm and 7 matching tassels.
  - `draw_headwear` builds brow- and temple-arching hats (`eval_hat_arch`)—plush-brimmed Santa cap with drooping pom-pom, pointed Elf hat with 10-tooth crimson zigzag trim and gold jingle bell, frosted pastel-blue seam-ribbed knit beanie, and a temple-to-temple crimson/gold Reindeer headband with branched rounded antlers. Full hats (`HAT_SANTA`, `HAT_ELF`, `HAT_BEANIE`) hide ears and tabby forehead marks cleanly, while antlers leave ears visible; `draw_reindeer_nose` adds an independent glossy red Rudolph nose below the glasses bridge.
- **GDI Unicode Glyph Cache (`GLYPH_CACHE_MAX = 96`):** Rasterizes `Segoe UI Bold` Unicode strings (floating key chips, custom nameplate pill, sleeping `Zzz`, speech bubbles, and 3D keycap legends) with padding for RTL Arabic ligatures.

### 5. Mechanical Audio Engine (`source/src/sound.c`)
- **Pre-Warmed `waveOut` Thread:** Mixes up to `16` concurrent voices (`MAX_VOICES`) at `44100 Hz`, 16-bit mono PCM across a 4-block (`4 x 192` samples) ring buffer, staying ready when sound is enabled to avoid cold-open latency.
- **DSP Click Synthesis & Custom `.wav` Overrides:** Synthesizes tactile key down/up and mouse click clips with DC blocking and cosine envelopes. On startup, checks next to the executable for optional PCM WAV replacements (`8/16/24-bit`, 1–2 channels, `8000–192000 Hz`):
  - `sounds\key.wav`
  - `sounds\space.wav`
  - `sounds\up.wav`
  - `sounds\mouse.wav`

---

## Building from Source

### Option 1: Windows (MSYS2 / MinGW-w64)
From the repository root:
```cmd
source\build-gcc.cmd
```
Builds `Miso.exe` (`x64`) and `Miso-x86.exe` (`x86`, if 32-bit MinGW is installed) with `-std=c11 -O2 -Wall -Wextra -Werror`.

### Option 2: Python Build Driver (Windows MSYS2 or Linux MinGW)
```bash
python source/build_windows.py
```
Outputs compiled binaries under `source/build/`.

### Option 3: Visual Studio (MSVC)
Open an **x64** or **x86 Native Tools Command Prompt for Visual Studio** and run:
```cmd
source\build-msvc.cmd
```

---

## Resetting Settings

To reset Miso's position, size, coat, name, and toggles back to defaults, delete the `WindowSettings` value under:
```text
HKEY_CURRENT_USER\Software\MisoDesktop
```

---

## License

Licensed under the [MIT License](LICENSE).
