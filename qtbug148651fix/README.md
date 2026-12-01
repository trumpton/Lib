# Patched Qt Windows platform plugin (QTBUG-148651)

This folder builds Qt 6.12.0's Windows platform plugin, `qwindows.dll` (debug: `qwindowsd.dll`), on its own. It
includes the fix for QTBUG-148651, so that a blank line in a text box is read correctly by NVDA through a braille display.
It does not build Qt.

The bug and the patch are explained in issue #6 of EasyNotepad, and in `..\qtpatches\QTBUG-148651`.

## What is in this folder

| Path | What it is |
|---|---|
| `src\` | Qt 6.12.0's `qtbase/src/plugins/platforms/windows` sources, unchanged except for `src\uiautomation\qwindowsuiatextrangeprovider.cpp`, which has the fix. |
| `3rdparty\wintab.h`, `pktdef.h` | Qt 6.12.0's wintab headers, needed by the tablet code. |
| `3rdparty\vulkan\` | The Khronos Vulkan 1.3.275 headers (Apache-2.0), needed by the Vulkan code in the plugin. Qt's archive does not include them. |
| `qwindows.pro` | The qmake project for the plugin. |
| `openglblacklists.qrc` | The OpenGL blacklist resource, named `openglblacklists` as in Qt's own build (the code calls `Q_INIT_RESOURCE(openglblacklists)`). |
| `cursors.qrc` | The cursor images, named `cursors` as in Qt's own build (the code calls `Q_INIT_RESOURCE(cursors)`). |
| `build_qwindows.bat` | Builds the plugin from the command line. |

The only difference from Qt's own source is the fix. It is compared against the original file in the patch file in
`..\qtpatches\QTBUG-148651`.

## What the fix changes

The fix is used only for an object that has the property `QTBUG148651Fix` set to true. `ATextEdit` sets that property when
`QTBUG148651FIX` is defined in `atextedit.h`. Every other accessibility object (buttons, menus, labels, other text boxes)
gets Qt 6.12.0's own code, exactly as before.

## What you need

- Qt 6.12.0 for MSVC 2022, 64-bit, installed with the **private headers** (the standard installer includes them). The
  build uses them, and it will not build with a Qt that lacks them.
- Visual Studio 2022 with the C++ tools, and the Windows SDK.
- No Vulkan SDK is needed: the Vulkan headers are in `3rdparty\vulkan`.
- `winshell.bat`, which is in the AccessibleApps folder. It finds Qt and sets up MSVC.

## Building

1. Open a command prompt in the AccessibleApps folder and run `winshell.bat`.
2. In the same window, go to `Lib\qtbug148651fix` and run:

   ```bash
   build_qwindows.bat debug
   ```

   For a release build use `build_qwindows.bat release` (or just `build_qwindows.bat`).

3. The plugin is copied to `out\debug\qwindowsd.dll` (or `out\release\qwindows.dll`), and to the overlay folder
   `AccessibleApps\overlay\debug\platforms` (or `...\release\platforms`).

## Testing it with an application

`dodebugbuild.bat`, `dobuild.bat` and `deploy.bat` each run `windeployqt`, which copies Qt's own plugin into the program
folder. After that, each of them copies everything in the overlay folder over it. So the patched plugin is kept, and Qt's
plugin is not put back:

```bash
dodebugbuild.bat EasyNotepad
```

Then run `bin-debug\EasyNotepad.exe`. For a release build, `dobuild.bat EasyNotepad` and then `run.bat easynotepad`.
`deploy.bat` deploys the release build with the release overlay.

`dodebugbuild.bat` and `dobuild.bat` call `Lib\extras.bat` first. It builds the plugin with `build_qwindows.bat` only
if the plugin is missing from the overlay folder, so an existing plugin is not rebuilt or copied. Pass `--clean` to
rebuild it, for example `dodebugbuild.bat --clean EasyNotepad`. `deploy.bat` calls it for the release build.

To go back to Qt's plugin, delete the overlay folder (`AccessibleApps\overlay`) and run the build script again.

Then test with NVDA and a braille display, on a file with blank lines. On the blank line, the cursor should now be shown
at the start of the blank line, and the braille display should show that line, not the one before it.

## Status

- The plugin's sources are Qt 6.12.0's, and the project file parses (checked with qmake). The resource file compiles
  (checked with rcc).
- **It has not been compiled or run on Windows.** Nothing in this folder has been built, and NVDA has not been tested with
  it. The first build may show errors that need fixing on the Windows side, for example a missing library or a Qt header
  path. Please send the output of `build_qwindows.bat` if it fails.
- The plugin uses Qt's private APIs. A build is tied to one Qt version: use Qt 6.12.0 for this folder, and rebuild
  it for any other version.

## Licence

The sources in `src\` and `3rdparty\` (except `3rdparty\vulkan\`) are from Qt 6.12.0, under the licences in their headers
(LGPL-3.0-only, GPL-2.0-only or GPL-3.0-only, or the Qt commercial licence). The patch is the only change to them.

`3rdparty\vulkan\` is the Khronos Vulkan headers, under the Apache License 2.0 (see `3rdparty\vulkan\LICENSE-Apache-2.0.txt`).
