# Lib test benches

## tst_iniconfig.cpp: the paths in an ini file

Run with `tests/run-iniconfig-tests.sh`. It writes its own ini file in a temporary folder, and prints the release of the Lib
it tested as its first line. Needs Qt 6 (QtCore, QtWidgets, QtTest).

`IniConfig::getPath(section, key)`, `IniConfig::hasPathRoot(path, section, key)` and and the public `IniConfig::standardisePath`
(iniconfig.h).

| ID | Test | What it checks |
|---|---|---|
| SP-001 | standardisePathDirectly | the standard form, on its own, always absolute: a blank path and `./` are the home folder; a relative path is taken from the home folder (including `..` going up from it); `.` and `..`, doubled and trailing separators, the root, a `..` above the root stopping at the root (`/`, `C:/`, `//server/path`, `smb://server/share`), spaces at the end; and on Windows `\` and `...` |
| IC-001 | resolvesDotAndDotDot | `.` and `..` parts are resolved |
| IC-002 | removesDoubleAndTrailingSeparators | doubled and trailing `/` are removed |
| IC-003 | rootIsKept | the root `/` is not removed |
| IC-004 | missingOrBlankGivesBlank | a blank value is the home folder; a key that is not in the file gives `""` |
| IC-005 | variablesAreExpanded | `$(DB)/EasyNotepad` is expanded before the path is standardised |
| IC-006 | spacesAtTheEndAreKept | `"/home/steve/with space/ "` gives `/home/steve/with space ` |
| IC-007 | relativePathStaysRelative | a relative path is taken from the home folder, so it is absolute |
| IC-008 | backslashIsANameCharacterOnLinux | on Linux `\` is a character in a name, not a separator |
| IC-009 | uncPathIsKept | `//Server/Share/EasyNotepad/` gives `//Server/Share/EasyNotepad` on both systems |
| IC-010 | urlPathIsKept | `smb://Server/Share/EasyNotepad/` gives `smb://Server/Share/EasyNotepad` on both systems |
| IC-011 | driveRootIsKept | `C:/Users/...` is kept on both systems |
| IC-012 | backslashUncIsASeparatedPathOnWindows | Windows: `\\server\share\EasyNotepad` gives `//server/share/EasyNotepad`, and `c:\program files\` gives `c:/program files`. Linux: the backslashes stay |
| IC-013 | dotDotDotIsNotSupportedOnWindows | Windows: a `...` part gives `""`. Linux: `a/.../b` is kept |
| HR-001 | insideTheFolder | the folder itself, a file in it, and a file in a folder that does not exist yet are inside; the parent folder and an unrelated folder are not |
| HR-002 | notInsideASiblingWithAMatchingPrefix | `EasyNotepadOld` is not inside `EasyNotepad` |
| HR-003 | caseIsSensitiveForAnOrdinaryPath | an ordinary path is case-sensitive, on Windows and on Linux |
| HR-004 | dotPartsAreResolvedBeforeTheTest | `..` and `.` in the path are resolved before the test |
| HR-005 | rootVariableMatchesEveryAbsolutePath | a variable of `/` matches every absolute path, and a relative path (taken from the home folder) |
| HR-006 | blankPathOrMissingVariableIsFalse | a blank path gives false; a missing variable gives false; a blank variable is the home folder, so a file in it matches |
| HR-007 | driveRootIsCaseInsensitive | a drive path is compared in lower case, on both systems |
| HR-008 | backslashAndSlashOnWindows | Windows: `\` matches; Linux: `\` is a name character, so it does not match |
| HR-009 | linuxUncHasOnlyTheServerInLowerCase | Linux: the server is case-insensitive, the share and the folders are not |
| HR-010 | urlHasProtoAndServerInLowerCase | a URL has its proto and server case-insensitive, and its share case-sensitive |
| HR-011 | windowsUncIsCaseInsensitive | Windows: a UNC path is compared in lower case; Linux: only the server is |
| HR-013 | missingKeyIsFalse | a key that is not in the file gives false, whatever the path |
| HR-014 | folderGivenAsAPath | `hasPathRoot(path, root)`: a folder given as a path; a blank root or path gives false; the root is standardised |
| HR-012 | dotDotDotNeverMatchesOnWindows | Windows: a path with a `...` part does not match |

The Windows-only cases are compiled in on Windows only. They are not run on Linux, and must be run on Windows before the Windows
behaviour is taken as tested.
