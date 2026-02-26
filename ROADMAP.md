# Control Center — Roadmap

A native C++20 / Qt6 QML application for Windows secondary touch displays.
Displays system stats, media controls, volume mixer, an app launcher, and
Stream Deck‑style macros — all on a dedicated touch screen.

---

## Architecture Overview

```
Qt App Process (user-level)
├── QML Engine → SwipeView pages on secondary display (fullscreen, frameless)
├── QSystemTrayIcon + QMenu → config/settings on primary display
├── AppModel (QML singleton)  ← aggregates all backend data as Q_PROPERTYs
├── SensorPoller  (QThread + QTimer) → PDH counters + LHM REST
├── MediaController (QThread)        → C++/WinRT GSMTCS
└── VolumeController (QThread)       → Core Audio COM

LHM Service Process (SYSTEM, elevated)
└── LibreHardwareMonitor as Windows Service → HTTP REST on localhost:8085
    (ships as companion binary, registered by the installer)
```

**Key architectural decisions:**
- LHM runs as a Windows Service (SYSTEM account); Qt app stays user‑level — no UAC prompt on launch
- QML uses `Material.Dark` style with a palette singleton for runtime theming
- All Windows API calls happen on dedicated `QThread` workers; only Qt signals cross thread boundaries into QML
- `IPlugin` / `QPluginLoader` interface is defined from Stage 0 so Macro / Launcher modules slot in cleanly later

### Tech Stack

| Layer | Technology |
|---|---|
| Language | C++20 (MSVC 2022) |
| UI framework | Qt 6.7 / QML + QtQuick.Controls 2 (Material Dark) |
| Build | CMake 3.21+, `qt_add_qml_module` |
| Sensor data | PDH (CPU / RAM), LibreHardwareMonitor REST service (temps / fans) |
| Media control | C++/WinRT `GlobalSystemMediaTransportControlsSessionManager` |
| Audio control | Core Audio COM: `IAudioEndpointVolume`, `IAudioSessionManager2` |
| Macros / input | Win32 `SendInput`, `QProcess` |
| Deployment | `windeployqt6`, Inno Setup installer, LHM as Windows Service |
| Settings storage | `QSettings` (INI in AppData) |
| Min Windows version | Windows 10 1809 (build 17763) |

---

## Stage 0 — Scaffold & Toolchain
**Target:** Week 1  
**Status:** 🔵 In Progress

**Goal:** Repo compiles, second screen shows a QML window, tray icon appears.

### Tasks
- [x] CMake project with `qt_add_executable` + `qt_add_qml_module`, C++20, `/bigobj`, `/await`, `CMAKE_SYSTEM_VERSION 10.0.17763.0`
- [x] Link targets: `Qt6::Core/Gui/Quick/QuickControls2/Network/Widgets`, `pdh.lib`, `ole32.lib`, `uuid.lib`, `windowsapp.lib`
- [x] `main.cpp`: `QApplication` init → detect screens → place touch window on `screens[1]` with `showFullScreen()` + `Qt::FramelessWindowHint`
- [x] `QSystemTrayIcon` + right‑click `QMenu` (Show Config / Quit)
- [x] Connect `QGuiApplication::screenAdded/Removed` → gracefully migrate window when display is unplugged / reconnected
- [x] Define `IPlugin` pure‑virtual base and `PluginManager` stubs
- [ ] GitHub Actions CI: `windows-latest` + MSVC 2022 + Qt 6.7 (`jurplel/install-qt-action`)

### Acceptance Criteria
- App launches without UAC prompt
- Second monitor shows dark QML background; primary shows tray icon
- Right‑click tray → Quit closes the app cleanly

---

## Stage 1 — MVP: Stats + Media + Master Volume
**Target:** Weeks 2–4  
**Status:** ⬜ Not Started

**Goal:** Fully functional touch dashboard with 3 swipeable pages.

### 1A — Sensor Backend
- [ ] LHM service helper: app detects if LHM service is running (`http://localhost:8085/data.json`); shows warning banner in QML if not
- [ ] `SensorPoller`: `moveToThread()` + `QTimer` (1 000 ms) → parse JSON → emit `sensorDataUpdated(SensorSnapshot)`
- [ ] PDH counters for CPU utilisation and `GlobalMemoryStatusEx` for RAM as lightweight fallback
- [ ] `AppModel` QML singleton: `Q_PROPERTY` floats — `cpuLoad`, `cpuTemp`, `gpuLoad`, `gpuTemp`, `ramUsedGb`, `ramTotalGb`

### 1B — Media Controller
- [ ] `MediaController` on dedicated thread: `winrt::init_apartment(multi_threaded)`, get `GlobalSystemMediaTransportControlsSessionManager`
- [ ] Subscribe to `CurrentSessionChanged` + `SessionsChanged` events
- [ ] `AppModel` properties: `mediaTitle`, `mediaArtist`, `mediaAlbumArt (QUrl)`, `isPlaying`, `mediaDurationMs`, `mediaPositionMs`
- [ ] Invokable slots: `mediaPlay()`, `mediaPause()`, `mediaNext()`, `mediaPrev()`, `mediaSeek(qint64)`

### 1C — Volume Controller
- [ ] `VolumeController` on dedicated thread: COM init, `IMMDeviceEnumerator` → `IAudioEndpointVolume`
- [ ] Register `IAudioEndpointVolumeCallback` → marshal to main thread via `QMetaObject::invokeMethod(Qt::QueuedConnection)`
- [ ] `AppModel` properties: `masterVolume (float 0–1)`, `masterMuted (bool)`
- [ ] Invokable: `setMasterVolume(float)`, `toggleMasterMute()`

### 1D — QML Pages
- [ ] `main.qml`: `ApplicationWindow` → `SwipeView` with 3 pages + `PageIndicator`
- [ ] `SensorPage.qml`: circular gauges (custom `Shape`/`Canvas`) for CPU/GPU temp + load, RAM bar, animated transitions
- [ ] `MediaPage.qml`: album art, title/artist, play/pause/skip `RoundButton`s, seek `Slider`
- [ ] `VolumePage.qml`: large vertical `Slider` for master volume, mute toggle

### Acceptance Criteria
- Swipe between 3 pages with smooth animation
- Sensor values update live (compare to Task Manager / HWiNFO)
- Play/pause button controls active media session (Spotify, Edge, etc.)
- Volume slider changes Windows master volume in real time

---

## Stage 2 — Polish & Per-App Volume
**Target:** Weeks 5–6  
**Status:** ⬜ Not Started

**Goal:** Production‑quality feel; per‑app audio mixer.

### Tasks
- [ ] Per‑app volume: `IAudioSessionManager2` enumeration → `AudioSessionModel` (`QAbstractListModel`) with roles `appName`, `processId`, `iconPath`, `volume`
- [ ] `VolumePage.qml` extended: `ListView` bound to `AudioSessionModel`, per‑app sliders
- [ ] Theming: `ColorPalette` QML singleton (accent colour, background gradient), persisted to `QSettings`
- [ ] Settings page (pushed via `StackView`): accent colour picker, sensor poll interval, screen selector
- [ ] Sensor history ring buffer (60 samples) → sparkline charts via `Canvas` or `Qt6::Charts`
- [ ] Screen selector: pick target display by name / resolution from `QGuiApplication::screens()`; saved to `QSettings`; applied without restart
- [ ] Tray balloon on track change (`QSystemTrayIcon::showMessage()`)

### Acceptance Criteria
- Per‑app sliders move independently without affecting one another
- Changing accent colour updates the entire UI live
- Sparklines animate smoothly at ≥ 30 fps on 1080p touch display
- Selecting a different screen moves the kiosk window without restart

---

## Stage 3 — App & Game Launcher
**Target:** Weeks 7–8  
**Status:** ⬜ Not Started

**Goal:** Configurable grid of launch buttons on the touch display.

### Tasks
- [ ] `LauncherModel` (`QAbstractListModel`): items = `{name, executablePath, iconPath, args}`, persisted as JSON in `QStandardPaths::AppDataLocation`
- [ ] `LauncherPage.qml`: `GridView` with large touch‑friendly icon buttons (≥ 48 dp); long‑press → edit mode (drag to reorder, × to delete)
- [ ] Config dialog (primary screen, `QWidget`‑based): add / edit items via `QFileDialog`; auto‑extract `.exe` icon via `QFileIconProvider`
- [ ] `ProcessLauncher` utility: `QProcess::startDetached()` + optional working dir; detect if already running → `SetForegroundWindow` / `ShowWindow`
- [ ] Optional: parse Steam `libraryfolders.vdf` to auto‑populate a games sub‑list

### Acceptance Criteria
- Tapping a button on the touch display launches the app on the primary display
- Long‑press enters edit mode; reordering persists across restarts
- Already‑running apps are brought to front instead of relaunched

---

## Stage 4 — Macro Engine (Stream Deck‑style)
**Target:** Weeks 9–11  
**Status:** ⬜ Not Started

**Goal:** Configurable grid of macro buttons with multi‑action sequences.

### Tasks
- [ ] `MacroAction` polymorphic hierarchy: `KeystrokeAction` (SendInput), `TextTypeAction`, `DelayAction`, `LaunchAction`, `MediaAction`, `VolumeAction`, `HttpRequestAction`
- [ ] `MacroSequence`: `QList<MacroAction*>`, executed sequentially on a `QThread`; `DelayAction` uses `QThread::msleep`
- [ ] `MacroModel` (`QAbstractListModel`): grid items `{label, iconPath, colour, sequenceId}`, persisted as JSON
- [ ] `MacroPage.qml`: same `GridView` pattern as launcher; tapping fires the macro sequence
- [ ] `SendInput` wrapper: `INPUT` struct + `SendInput()` from `<winuser.h>`; handles modifier combos correctly
- [ ] Visual editor (config window): drag‑and‑drop action builder — add action type, configure params, reorder, test‑run

### Acceptance Criteria
- Tapping a macro button fires keystrokes in the currently active foreground app
- Multi‑step sequence (launch app → wait 500 ms → type text) works end‑to‑end
- Editor allows building, saving, and re‑ordering actions without touching JSON manually

---

## Stage 5 — Plugin Architecture & Ecosystem
**Target:** Future  
**Status:** ⬜ Not Started

**Goal:** Third‑party / community extensions.

### Tasks
- [ ] Formalise `IPlugin` with `initialize(QQmlEngine*)`, `shutdown()`, `pageComponent() → QQmlComponent*`
- [ ] Each plugin is a `QPluginLoader`‑loadable `.dll` with its own `qt_add_qml_module`
- [ ] In‑app plugin manager page (enable / disable / update)
- [ ] Example community plugins: weather widget, RSS ticker, calendar, Home Assistant integration, RGB lighting (OpenRGB REST), Discord status

---

## Deployment Checklist (per release)

- [ ] `cmake --build . --config Release`
- [ ] `windeployqt6 --qmldir ui/ --release --compiler-runtime ControlCenter.exe`
- [ ] Run automated test suite
- [ ] Package with Inno Setup (registers LHM service, creates Start Menu shortcut, adds `HKCU` autostart entry)
- [ ] Tag release on GitHub, attach installer `.exe` as artifact
