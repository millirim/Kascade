<p align="center"><img src="app-icon.svg" width="76" alt=""></p>
<h1 align="center">Kascade</h1>
<p align="center"><strong>Shake the mouse to find your pointer on Windows.</strong><br>
Inspired by KDE Plasma. The wider and faster you shake, the larger the pointer grows.</p>
<p align="center"><strong>English</strong> · <a href="README.ru.md">Русский</a></p>
<p align="center">
  <a href="https://github.com/millirim/Kascade/releases/latest/download/Kascade-Windows-x64.zip"><img alt="Download for Windows x64" src="https://img.shields.io/badge/Download-Windows_x64-242424?style=for-the-badge"></a>
  <a href="https://github.com/millirim/Kascade/releases/latest"><img alt="Latest release" src="https://img.shields.io/github/v/release/millirim/Kascade?style=for-the-badge&amp;color=555555"></a>
</p>

<p align="center"><img width="880" src="docs/kascade.gif" alt="The Breeze pointer grows as the shake gets wider, then returns to normal."></p>

## Get started

1. [Download the Windows x64 ZIP](https://github.com/millirim/Kascade/releases/latest/download/Kascade-Windows-x64.zip) for Windows 10 or 11. Extract the **whole folder** so the Qt libraries stay beside `Kascade.exe`.
2. Run **Kascade.exe**. Look for three pointers in the system tray. Click once to open settings. If the interface is in Russian, choose **Язык → English → Save**.
3. Shake left and right or up and down. Try a short shake, then a wider one. The pointer follows your movement up to **6×** and returns to normal when you stop.

Right-click the tray icon to **preview**, **pause** or **exit**. Running the EXE again opens settings. Exiting restores the original pointer.

## Make it yours

| Setting | What to try |
| --- | --- |
| Standard pointer | Keep your Windows pointer or choose a different arrow. |
| Magnified pointer | Match the standard theme or choose a high-contrast alternative. Each frame is drawn from SVG. |
| Maximum scale | Pick a limit from 2× to 6×. A small shake still gives a smaller result. |
| Delay before shrinking | The default is 250 ms. Choose 200 ms for a quick return or up to 2 seconds to keep the pointer in sight. |
| Appearance | Follow Windows or pick Light or Dark. Try System, Windows 11 or Fusion. The tray icon follows the taskbar separately. |

<p align="center"><img src="docs/settings-en.png" width="524" alt="English settings in dark Fusion with Breeze and Adwaita selected"></p>

### Use your own cursor

The `Templates` folder includes eight pairs from KDE Breeze, Breeze Light, GNOME Adwaita, two macOS styles and three Windows styles. Pick **Windows · Custom color** to tint the Windows arrow.

Copy a pair to a permanent folder. Use **Choose CUR…** for the standard pointer and **Choose SVG…** for the enlarged one. Line up the arrow tips in both files, use a square SVG up to 4 MB, then click **Save**. Keep the files at those paths.

Kascade recognizes common Windows cursor roles such as text selection, links and resizing. Applications with their own custom cursors may show a Breeze arrow during magnification.

## Build and test

[![Windows build](https://github.com/millirim/Kascade/actions/workflows/windows.yml/badge.svg)](https://github.com/millirim/Kascade/actions/workflows/windows.yml)

Kascade uses **C++17**, Win32 Raw Input, Qt Widgets and LunaSVG. Install Visual Studio with Desktop development with C++, the Windows SDK, CMake, Python 3.10+ and Qt 6.10.2 for MSVC x64. Adjust the Qt and runtime paths for your machine.

```powershell
$qt = "C:/Qt/6.10.2/msvc2022_64"
cmake -S . -B build -A x64 "-DCMAKE_PREFIX_PATH=$qt" -DBREEZE_CHECK_MOTION=ON
cmake --build build --config Release --parallel
./build/Release/check_motion.exe art/default/default.svg
python deploy.py $qt build/Release "PATH_TO_X64_CRT"
python -X utf8 package_release.py dist
```

The [workflow](.github/workflows/windows.yml) locates the MSVC runtime automatically. It tests simulated gestures and offscreen SVG rendering at 160 and 1000 Hz. Actual frame rates depend on your display and hardware. A matching version tag such as `v1.1.1` publishes the archives and SHA-256 checksums.

## License and credits

Kascade's original code and icons are available under [GPL-3.0-only](LICENSE). Third-party assets and libraries retain their licenses. See [cursor credits](themes/ATTRIBUTION.txt), [Qt](Qt-LGPL.txt), [LunaSVG](lunasvg/LICENSE) and [PlutoVG](lunasvg/plutovg/LICENSE).

The gesture detector takes inspiration from [KWin’s Shake Cursor effect](https://github.com/KDE/kwin/tree/v6.5.0/src/plugins/shakecursor). Kascade is an independent Windows project.

