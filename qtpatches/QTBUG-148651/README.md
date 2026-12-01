# QTBUG-148651: Qt patch for blank lines in a screen reader

Qt's Windows UI Automation code gives the line at a blank line the wrong range, so NVDA (through a braille display) shows
the line before it. The report is at https://qt-project.atlassian.net/browse/QTBUG-148651 .

## What is wrong

`QWindowsUiaTextRangeProvider::ExpandToEnclosingUnit()` in
`qtbase/src/plugins/platforms/windows/uiautomation/qwindowsuiatextrangeprovider.cpp` works out the line for a caret from the
document text:

- searching backwards for the start, it skips the caret's own line break when the caret is on a blank line, and so finds the
  start of the line before;
- searching forwards for the end, it treats two line breaks in a row as one, so a blank line is merged into the line before it.

With the caret on a blank line, the range is the line before plus the blank line, so the screen reader reads the line before.

## The patch

`QTBUG148651-qt-6.12.0.patch` is made against Qt 6.12.0 (`qtbase`). It adds one branch for `TextUnit_Line`. The branch is
used only when the object has the property `QTBUG148651Fix` set to true, so every other accessibility object keeps Qt's
original code. `ATextEdit` (under `#ifdef QTBUG148651FIX` in `atextedit.cpp`) sets that property.

## Applying and building (not yet built or tested on Windows)

1. Get the Qt 6.12.0 source (`qt-everywhere-src-6.12.0.tar.xz`) and apply the patch from its root:

   ```bash
   patch -p1 < QTBUG148651-qt-6.12.0.patch
   ```

2. Build the Windows platform plugin (`qwindows.dll`, debug `qwindowsd.dll`) from the patched tree, against Qt 6.12.0.
   Both the debug and the release build are needed if both are used.

3. Copy the patched `qwindowsd.dll` (or `qwindows.dll`) into the `platforms` folder next to the application, for example
   `bin-debug\platforms\`. This is a test copy: it changes the plugin for that application only.

4. Test with NVDA on a file with blank lines: the braille display should show a blank line on each blank line, and the
   cursor should stay at the start of the line.

The patch was checked to apply cleanly to the Qt 6.12.0 file. Its line logic was checked with a copy of the same loops
on test text, at every caret position, for runs of 0 to 80 blank lines, for text that ends with a line break, and for
empty text. Every caret gives the line it is on: a blank line gives that blank line, a caret after a final line break gives
the empty line after it (an empty range), and empty text gives an empty range at 0. The Windows build and the NVDA behaviour
are not yet tested.
