# Lib
Accessible Library for Qt Applications

## Paths in an ini file

`IniConfig::getPath(section, key)` returns the path in a variable, fully normalised: the variables are expanded, `\\` becomes
`/` on Windows, `.` and `..` parts are resolved, and doubled and trailing separators are removed. Spaces at the end of a value
(kept when the value is quoted) are kept, and the separator before them is removed.

- **Linux:** the names are case sensitive, `/` is the only separator, and a `\` is an ordinary character in a name.
- **Windows:** `\` and `/` are both separators, and the drive and the folders are compared without case.
- **Windows UNC paths** (`\\server\share`) are not supported. `getPath` gives `""` for them on Windows.
- A relative path stays relative. Nothing is resolved against the current folder, and nothing is checked to exist.

`IniConfig::hasPathRoot(path, section, key)` returns true when `path`, normalised the same way, is the folder named by the
variable or a file or folder inside it. It is case-insensitive on Windows and case-sensitive on Linux.

`IniConfig::standardisePath(path)` is the standard form of a path on its own (the rules above, without a variable). Any program that
compares or reads paths can use it.

The tests are in `tests/`, run with `tests/run-iniconfig-tests.sh`.

