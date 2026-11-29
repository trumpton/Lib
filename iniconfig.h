#ifndef INICONFIG_H
#define INICONFIG_H

#include <QString>
#include <QSettings>
#include <QMap>
#include <QStringList>

#define DISABLED QString("DISABLED")

// Reads an ini file.  Every value is expanded once, when the file is loaded.
//
// Variables are written $(NAME).  The built-in names HOME, INI and APPDIR are parsed first, and cannot be overridden in
// the [var] section.  LIBREOFFICE is also set automatically (the LibreOffice install folder, found on Windows from the
// registry), but a [var] entry called LIBREOFFICE overrides it.  The [var] entries are then expanded, and every other
// value is expanded.  Each expansion goes through
// at most four passes (IniConfig::PASSES), or until nothing changes.  Anything still unresolved after the fourth pass is
// kept as it was at that point.
class IniConfig
{
public:
    static const int PASSES = 4 ;

private:
    QSettings *settings ;
    QString selectedSection ;
    QString path ;
    QMap<QString,QString> values ;      // every ini value, expanded, keyed "section/key"
    QMap<QString,QString> variables ;   // the built-in names and the [var] entries, expanded
    QStringList problems ;              // [var] entries that were ignored, for the log

    void parseOnLoad() ;

public:
    IniConfig() ;
    ~IniConfig() ;


private:
    // Unused copy construct
    IniConfig(const IniConfig &other) ;

public:
    bool init(QString inifile);

    // The standard form of a path, for any program: an absolute path, with the rules in the notes at IniConfig::standardisePath
    // in iniconfig.cpp.  A blank path is the user's home folder, and a relative path is taken from it.  getPath and hasPathRoot
    // use it.  Nothing is checked to exist.
    static QString standardisePath(QString path) ;
    QString& canonicalPath() ;
    QString get(QString key) ;
    bool isset(QString key) ;
    QString get(QString section, QString key) ;
    bool isset(QString section, QString key) ;

    bool selectSection(QString section) ;
    int numSections() ;
    QString getSection(int num) ;

    // The expanded value of a variable (a built-in name or a [var] entry), or "" if there is none
    QString variable(QString name) const ;

    // The text with its variables replaced: the built-in names and the [var] entries, up to PASSES passes
    QString expandVariables(QString text) const ;

    // [var] entries that were not used (for example, a built-in name)
    QStringList ignoredVariables() const { return problems ; }

    // The path in a variable, in its standard form (standardisePath), which is always absolute.  The variables are expanded first.  A blank value
    // is the user's home folder, and a relative path is taken from it.  On Windows \\ is made into /, and the ... shortcut (for
    // ..\..) is not supported: a path with a ... part gives "".  The . and .. parts are resolved, and a .. never goes above the
    // root (/, X:/, //server/share, or proto://server/share).  Doubled and trailing separators are removed, and spaces at the end
    // of a quoted value are kept.  "" when the key is not in the file.  Nothing is checked to exist.
    QString getPath(QString section, QString key) ;

    // True when path is the folder named by section/key, or a file or folder inside it.  Both paths are in their standard form
    // (see getPath).  A blank path gives false.  The case rule comes from path: normally the comparison is case-sensitive, on Windows and on Linux.  A
    // drive path (X:/) or a Windows UNC path (//server/share) is compared in lower case throughout; a Linux UNC path has only
    // its server in lower case; and a URL (proto://server/share) has its proto and server in lower case.  The path part of a
    // URL or UNC path is case-sensitive.
    bool hasPathRoot(QString path, QString section, QString key) ;

    // The same test, for a folder given as a path (for example from the program, rather than the ini file).  A blank root, or
    // a blank path, gives false.
    static bool hasPathRoot(QString path, QString root) ;

signals:

public slots:
};

#endif // INICONFIG_H
