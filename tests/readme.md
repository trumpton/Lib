# Lib test benches

## tst_iniconfig.cpp: the paths in an ini file

Run with `tests/run-iniconfig-tests.sh`. It writes its own ini file in a temporary folder, and prints the release of the Lib
it tested as its first line. Needs Qt 6 (QtCore, QtWidgets, QtTest).

`IniConfig::getPath(section, key)` and `IniConfig::hasPathRoot(path, section, key)` (iniconfig.h).

| ID | Test | What it checks |
|---|---|---|
| SP-001 | standardisePathDirectly | `IniConfig::standardisePath` on its own: `.`, `..`, doubled and trailing separators, the root, spaces at the end, blank, and relative paths |
| IC-001 | resolvesDotAndDotDot | `.` and `..` parts are resolved |
| IC-002 | removesDoubleAndTrailingSeparators | doubled and trailing `/` are removed |
| IC-003 | rootIsKept | the root `/` is not removed |
| IC-004 | missingOrBlankGivesBlank | a missing or blank value gives `""` |
| IC-005 | variablesAreExpanded | `$(DB)/EasyNotepad` is expanded before the path is normalised |
| IC-006 | spacesAtTheEndAreKept | `"/home/steve/with space/ "` gives `/home/steve/with space ` (spaces kept, separator removed) |
| IC-007 | relativePathStaysRelative | a relative path stays relative |
| IC-008 | backslashIsANameCharacterOnLinux | on Linux `\` is a character in a name, not a separator |
| IC-009 | windowsBackslashIsASeparator | Windows only: `c:\program files\` gives `c:/program files` |
| IC-010 | windowsUncIsNotSupported | Windows only: a UNC path (`\\server\share`) gives `""` |
| HR-001 | insideTheFolder | the folder itself, a file in it, and a file in a folder that does not exist yet are inside; the parent folder and an unrelated folder are not |
| HR-002 | notInsideASiblingWithAMatchingPrefix | `EasyNotepadOld` is not inside `EasyNotepad` |
| HR-003 | caseIsSensitiveOnLinux | on Linux the case of the folder names must match |
| HR-004 | dotPartsAreResolvedBeforeTheTest | `..` and `.` in the path are resolved before the test |
| HR-005 | rootVariableMatchesEveryAbsolutePath | a variable of `/` matches every absolute path, and no relative path |
| HR-006 | blankPathOrMissingVariableIsFalse | a blank path, a missing variable, or a blank variable gives false |
| HR-007 | windowsCaseIsNotSensitive | Windows only: the case of the drive and the folders does not matter |
| HR-008 | windowsBackslashAndSlashMatch | Windows only: `\` and `/` are both separators |

The Windows-only tests (IC-009, IC-010, HR-007, HR-008) are compiled in on Windows only. They are not run by the Linux run,
and must be run on Windows before the Windows behaviour is taken as tested.
