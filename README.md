<p align="center"><img src="shared/art/veil_mark.png" width="90" alt="Aether Veil"></p>
<h1 align="center">Aether Veil</h1>
<p align="center">Live wallpapers for macOS, Windows, and Android</p>
<p align="center">
  <a href="https://github.com/J-x-Z/AetherVeil/releases/latest">Download the latest release</a> ·
  <a href="https://github.com/J-x-Z/AetherVeil/releases/download/v0.6.0/Aether-Veil-Chime.mp4">Watch the hourly effects</a> ·
  <a href="plyra/README.md">Plyra Mobile integration</a>
</p>

Aether Veil renders **13 3D particle scenes and 9 2D wallpapers** in real time. [AetherLang](https://github.com/J-x-Z/AetherLang) simulates the quantum circuits on your device. The wallpapers run offline.

![Hourly effects in Taiji and Diffraction above Harmonics and Chladni](docs/hour.png)

In **Taiji** (两仪), two fish circle each other as ripples spread from their eyes and the eight trigrams rise in sequence. **Diffraction** (分光) splits a beam of white light into a fan of colors. In 2D, **Proteus** (星枢) bends the same set of lines into a star wheel, a pair of wings, and a lotus.

## Install

The gallery uses Simplified Chinese. The labels in parentheses match the controls in the app.

| Platform | Download | First launch |
| --- | --- | --- |
| macOS 13+ · Apple silicon | [macOS ZIP](https://github.com/J-x-Z/AetherVeil/releases/download/v0.6.0/Aether-Veil-0.6.0-macOS-arm64.zip) | Unzip the app, move it to Applications, and open it. Use the **V** in the menu bar to reopen the gallery. |
| Windows x64 · OpenGL 3.3 | [Portable EXE](https://github.com/J-x-Z/AetherVeil/releases/download/v0.6.0/Aether-Veil-0.6.0-Windows-x64.exe) | Save the EXE where you plan to keep it. Open it, choose a scene, and click **Apply to desktop** (应用到桌面). |
| Android 10+ · ARM64 · OpenGL ES 3 | [Android APK](https://github.com/J-x-Z/AetherVeil/releases/download/v0.6.0/Aether-Veil-0.6.0-Android-arm64.apk) | Install the APK, choose a scene, and tap **Apply wallpaper** (应用壁纸). Confirm in the system wallpaper picker on first use. |

The macOS app has an ad hoc signature and has not been notarized by Apple. The Windows EXE has no Authenticode signature. Either system may display a publisher warning. The Android APK uses a dedicated signing key. You can verify your download against [SHA256SUMS.txt](https://github.com/J-x-Z/AetherVeil/releases/download/v0.6.0/SHA256SUMS.txt).

## Explore the gallery

![The Windows gallery showing a live preview of Taiji](docs/desktop.jpg)

Drag a 3D preview to rotate it. Scroll or pinch to zoom. Double-click or double-tap to reset the view.

### Hourly effects

All 13 3D scenes follow your device's local clock. A wave travels through the scene for **16 seconds on the hour**. A gentler wave travels in reverse for **10 seconds on the half hour**. Pausing the animation also pauses the effects. Playback resumes at the current local time.

You can preview either effect while the animation is playing. These controls affect only the gallery preview.

| Effect | macOS and Windows | Android | Windows shortcut |
| --- | --- | --- | --- |
| On the hour | Click the clock | Tap the clock | `T` |
| On the half hour | Shift-click the clock | Touch and hold the clock | `Shift + T` |

### Windows startup and taskbar

The v0.6.0 download is portable. Open the gear menu or right-click the tray icon and select **Start at sign-in** (登录后自动启动). This option is off by default in the portable build.

- With a wallpaper applied, Veil restores the scene, camera view, brightness, and frame rate at your next sign-in.
- **Restore original desktop** (恢复原桌面) stops wallpaper restoration. The glass taskbar has its own switch.
- Turn off **Start at sign-in** before moving or deleting a portable EXE. If Windows has disabled the shortcut, open **Windows startup settings** (Windows 启动应用设置) from the menu to review it.

The Windows installer built from this branch installs for the current user under `%LOCALAPPDATA%\Programs\Aether Veil`. It offers startup and taskbar options during setup and adds a Start menu shortcut and an entry in **Settings → Apps → Installed apps**. The startup option migrates Veil's old portable shortcut. Exit Veil from its tray menu before upgrading or uninstalling.

On Windows 11, select **Liquid glass taskbar** (液态玻璃任务栏) to frame native controls in rounded sections. Veil leaves the buttons and tray in place. Nearby groups merge on crowded displays. AetherLang field samples drive three soft waves of color inside the glass, with a stationary highlight around the rim. Veil blurs its own wallpaper pixels when a live wallpaper is active. The effect depends on the Explorer layout and system transparency settings. It pauses for auto-hide, high contrast, or an unrecognized layout. Turn it off or quit Veil to restore the standard taskbar.

### Android home and lock screens

Veil saves the gallery preview separately from your home and lock screen settings. On Android 14 or later, if the system identifies the two screens separately, you can update **Home screen only** (仅主屏幕) or **Lock screen only** (仅锁屏). If both already use Veil, you can also choose **Apply to both** (主屏幕和锁屏同时应用). Available destinations depend on the Android version and the device manufacturer's wallpaper picker.

## How it works

The 13 3D scenes and Proteus use an eight-qubit state, a 256-point quantum Fourier transform (QFT), and transverse coherence. The eight classic 2D wallpapers use path graph circuits with 4 to 14 qubits. The gallery uses [AetherGlass](https://github.com/J-x-Z/AetherGlass). The renderers use Metal on macOS, OpenGL on Windows, and OpenGL ES on Android.

- Edit [field/chime.aeth](field/chime.aeth) to change the timing and pulse curve. Each scene's response is defined in [gpu/chime.glsl](gpu/chime.glsl).
- [scenes.json](scenes.json) defines scene names, framing, brightness, and particle counts. [tools/join.py](tools/join.py) assembles the materials and scene selection logic for the native renderers.
- The [Plyra Mobile extension](plyra/README.md) exposes field samples for all 22 scenes through Godot and C.

## Build from source

Install AetherLang 0.3.2 and Python 3. Make sure `aethc` is on your `PATH` and run the commands from the repository root.

### macOS

Use an Apple silicon Mac with the Xcode Command Line Tools installed.

```sh
bash build.sh build/mac
bash tests/gallery.sh build/mac
bash tests/chime.sh build/mac
```

The gallery test briefly opens a window with separate preferences. The timing test compares offscreen Metal frames.

### Windows

Run these commands in the x64 Native Tools Command Prompt for Visual Studio with the Windows SDK installed.

```bat
windows\build.cmd
"build\Aether Veil.exe" --self-check
```

The self-check needs an interactive desktop session. It tests shortcut migration in a temporary folder and region clipping on an isolated window, then writes `veil-check.log` to the current directory.

To build the per-user installer, put NSIS 3.13 on your `PATH` and run `windows\build.cmd --setup`. The installer and x64 application are written to `build`.

### Android

Install JDK 17, Android SDK 36, Build Tools 36.0.0, and NDK r28 or later. Set `JAVA_HOME`, `ANDROID_HOME`, and `ANDROID_NDK_HOME`. The build uses your local Android debug key by default. To sign with your own key, set `VEIL_KEYSTORE`, `VEIL_KEY_ALIAS`, and `VEIL_KEY_PASS`.

```sh
bash android/build.sh build/phone
bash android/build.sh build/phone-qa --test
```

The second command builds a separate test APK with a `.qa` application ID suffix. Install that APK on the device, then run the instrumentation test.

```sh
adb shell am instrument -w studio.fallenstar.aetherveil.qa/studio.fallenstar.aetherveil.Check
```

## License

Aether Veil is available under the [MIT License](LICENSE). J-x-Z also licenses the field, material, and integration code adapted from Plyra Mobile under MIT for this project. The bundled [AetherLang](AetherLang-LICENSE) and [AetherGlass](glass/LICENSE) components retain their Apache-2.0 licenses. See the [AetherGlass source and changes](glass/SOURCE.txt) and [NOTICE](glass/NOTICE). The Godot interface header retains Godot's MIT license notice.
