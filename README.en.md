# MikuDesk 2.5.1

[Русский](README.md) · English

Portable x64 desktop studio for Windows 10 and 11. MikuDesk is based on [TetoDesk](https://github.com/Whitelord11111/TetoDesk) and includes six silent Hatsune Miku live wallpapers, turquoise accents, and a new Windows icon.

Run `MikuDesk.exe` after building. `MikuDesk.exe --safe` starts the Studio without taking over the desktop or Windows taskbar. The app reads the existing `%LOCALAPPDATA%\TetoDesk` profile.

The Applications button in the dock opens the MikuDesk launcher with pinned shortcuts and installed-app search. Windows Settings, Account, and Power are in the footer. Use the arrow keys to select, Enter to open, Tab to focus the footer, or Esc to close. The Windows key opens the standard Start menu.

## Features

- **6 Built-in Live 1080p Scenes + Unlimited "My Wallpapers" Library** — 6 built-in 1080p MP4 live scenes (*Protocol 01*, *Glass Horizon*, *Night Signal*, *Aqua Pulse*, *Digital Rain*, *Mint Tide*) plus 7 customizable overlay effects with an independent animation toggle.
  - **Unlimited Personal Library (`wallpapers.v1.txt`):** multi-file import via the native Windows file picker (`IFileOpenDialog`) and multi-file drag-and-drop (`.mp4`, `.mov`, `.wmv`, `.m4v`, `.gif`, `.png`, `.jpg`, `.webp`, `.bmp`, plus `.mkv`, `.webm`, `.avi`, `.flv`, `.ts`, `.ogv` via optional background `ffmpeg` transcoding cache), paginated 8-card gallery with background thumbnail generation, independent Studio preview without overwriting your live desktop wallpaper, filename search in `Ctrl + K`, and safe removal from the library without ever deleting original files from disk.
  - **Wallpaper Engine / External Wallpaper Pass-Through:** disables MikuDesk's wallpaper layer while keeping all widgets, Dynamic Island, Dock, and System Tray floating cleanly on top of Wallpaper Engine's live 3D/web scenes (with a quick Steam Workshop folder picker).
- **Light & Dark Themes, Full Russian / English UI & Multi-Monitor Picker** — instant switching between Light and Dark studio/panel themes, complete Russian and English localization, and display pinning with mixed-DPI scaling and automatic fallback when a monitor disconnects.
- **60fps Animated Volume Mixer & Network Quick Panels (`QuickPanel`)** — smooth slide/fade/morph animations anchored directly above the Dock (or below the top bar):
  - **Per-App Volume Mixer:** master and per-application WASAPI volume control (sessions grouped by process), per-channel mute (plus middle-click on the Dock speaker icon for instant master mute), and **per-app volume memory** (`mixer.ini`) with one-click level recall.
  - **Network Panel:** live connectivity status via Windows Network List Manager, active network list, and quick shortcuts to **Wi-Fi** and **Network settings**.
- **Command & Wallpaper Palette (`Ctrl + K`), Safe Mode (`--safe`) & Restore Dock** — keyboard-first search across all settings, actions, and files in your personal wallpaper library (in both English and Russian). **Restore Dock** in Studio and the tray brings the Dock back without resetting shortcuts; **Safe Mode (`--safe`)** (manual flag or automatic trigger after two interrupted startups via `boot-health.ini`) opens Studio safely without taking over the taskbar or starting video decoders.
- **Adaptive Smart Dock, Hover Window Switcher, Layout Switcher & Custom System Tray** — shows pinned shortcuts alongside all open Windows apps, hides the native taskbar with guaranteed restoration on exit, and morphs into a full-width **bottom bar** whenever a window is maximized.
  - **Clickable Keyboard Layout Switcher (`EN` / `RU`)** in the bottom Dock bar and top-right bar — switches the active window's input layout in one click with a Dynamic Island OSD indicator.
  - **Hover Window Switcher HUD (`WinPeek`):** multi-window indicator dots under icons with `2+` windows; hovering opens a compact HUD with window count, window list (supporting groups of `20+` windows), click-to-focus, reliable close (`×`), launch new instance (`+`), and quick pin/unpin.
  - **Smooth 60fps Drag-to-Reorder:** drag pinned or open apps horizontally to reorder with spring physics, drag an open app into the pinned zone to pin it at the exact slot, and adjust per-app volume with `Alt + Mouse Wheel`.
  - **Custom Smoked-Obsidian System Tray & Right-Click HUD:** **Left-click `^`** opens MikuDesk's custom System Tray flyout; **Right-click any tray icon** opens a dedicated context menu strictly above the flyout (*Open app*, *App menu (Win)*, *Close app*, *End task* with confirmation and protection for critical Windows system processes); **Right-click `^`** opens the native Windows overflow menu.
- **Dynamic Island 2.0 (Notch & Floating Styles) + Universal Audio Capture** — switch between the top-bezel **Notch** and **Floating** pill styles; controls any Windows SMTC media player plus automatic **WASAPI audio fallback** (captures AIMP even minimized to tray, foobar2000, VLC, Winamp, mpv, custom players, and any audio-emitting app), synced **Live Lyrics** (`lrclib.net`), favorites & track timeline bookmarks, system OSD popups (volume, keyboard layout, clipboard, focus), and a RAM-only **clipboard history** tab (last 8 snippets).
- **Magnetic 12 px Widget Grid, Calendar Notes & Daily Tasks** — 10 desktop widgets (Clock, Now Playing, cleaned 6-tab Audio Visualizer & Tape Deck, System Telemetry, Weather, World Clocks, Calendar, Snow Globe with independent timer, Focus Timer with lock/idle auto-pause, and Tasks).
  - **Magnetic Widget Grid (12 px):** snaps real card edges and centers to neighboring widgets, preserves alignment while resizing with `Ctrl + Wheel`, temporarily bypasses snapping with `Alt`, and includes a one-click **Align** action in Studio.
  - **Calendar & Tasks:** month navigation, per-date notes (`agenda.ini`) with day indicators, one-off and **daily recurring tasks** (auto-resetting each local day), individual row deletion, and a crisp DPI-aware input dialog.
- **Built-in GitHub Auto-Updater, 11 WASAPI Audio Visualizers, Login/Restart Screens & Zen Mode (`Win + Alt + Z`)** — silent GitHub Release check when a MikuDesk release feed is configured with 1-click download & restart (or permanent "Do Not Disturb"), 11 procedural audio visualizers (including 3D Saturn in fullscreen `F11`), and customizable welcome/restart screens with `Esc` cancel.
- **Windows 10/11 Compatibility, Efficiency & NVIDIA Instant Replay Safe** — universal x86-64 binary (`-mcpu=x86_64`, dynamic `MFPlat.DLL` loading for Windows N/LTSC editions), Media Foundation low-latency mode (`MF_LOW_LATENCY`), automatic memory release when Studio is minimized, fullscreen game auto-pause, and full **NVIDIA Instant Replay / ShadowPlay** & OBS compatibility (`WDA_NONE` on every window). Single portable `.exe` ( including all 6 embedded 1080p MP4 scenes).

## Building from source

~~~powershell
.\Build.ps1
.\Build.ps1 -TestBuild
Start-Process .\MikuDesk.test.exe --offline -Wait
Start-Process .\MikuDesk.test.exe --probe-panels -Wait
~~~

Build with Zig 0.17.0. To enable the release updater, use `-ReleaseRepo owner/repo` with a GitHub repository that publishes `MikuDesk.exe`.

## Credits

Original TetoDesk author: [Whitelord11111](https://github.com/Whitelord11111). The original MIT copyright notice is in [LICENSE](LICENSE).
