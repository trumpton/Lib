# Lib
Accessible Library for Qt Applications

## Paths in an ini file

`IniConfig::getPath(section, key)` returns the path in a variable, in its standard form. The variables are expanded first.

- **Roots.** A `..` never goes above the root: `/` on Linux and Windows, a drive root such as `X:/`, a UNC root such as
  `//server/share`, or a URL root such as `proto://server/share`.
- **Separators.** On Linux `/` is the only separator, and a `\\` is an ordinary character in a name. On Windows `\\` and `/` are both
  separators, and `\\` is made into `/`.
- **The `...` shortcut** (for `..\\..`) is not supported on Windows: a path with a `...` part gives `""`. On Linux `...` is an
  ordinary name.
- **Trailing and doubled separators** are removed. Spaces at the end of a quoted value are kept, and the separator before them is
  removed.
- **The result is absolute.** A blank value is the user's home folder, and a relative path is taken from the home folder. A key
  that is not in the file gives `""`. Nothing is checked to exist.

`IniConfig::hasPathRoot(path, section, key)` is true when `path` is the folder named by the variable, or a file or folder inside it.
Both paths are in their standard form. The case rule comes from `path`:

- an ordinary path: case-sensitive, on Windows and on Linux;
- a drive path (`X:/`), or a Windows UNC path: everything in lower case;
- a Linux UNC path (`//server/share`): only the server in lower case;
- a URL (`proto://server/share`), on Windows and on Linux: the proto and the server in lower case.

The path part of a UNC path or a URL is always case-sensitive, except as above.

The standard form itself (`standardisePath`) is private. Programs use `getPath` and `hasPathRoot`. A blank path given to
`hasPathRoot` is never inside anything.

The tests are in `tests/`, run with `tests/run-iniconfig-tests.sh`.
