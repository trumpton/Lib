#include "iniconfig.h"
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QApplication>
#include <QRegularExpression>

// The built-in variable names.  They are parsed first, and a [var] entry with one of these names is ignored.
static const QStringList builtinNames = { "HOME", "INI", "APPDIR" } ;

// The folder of the LibreOffice install, the one with program\python.exe in it, with forward slashes and no slash at the
// end (for example C:/Program Files (x86)/LibreOffice 5).  On Windows it comes from the UNO InstallPath registry key, which
// the 32-bit install writes under WOW6432Node, so both places are looked at.  On Linux it is /usr/lib/libreoffice when that
// is installed.  Empty when none is found.  A [var] entry called LIBREOFFICE overrides it.
static QString libreOfficeFolder()
{
    QString folder ;
#ifdef Q_OS_WIN
    const QStringList keys = { "HKEY_LOCAL_MACHINE\\SOFTWARE\\LibreOffice\\UNO\\InstallPath",
                               "HKEY_LOCAL_MACHINE\\SOFTWARE\\WOW6432Node\\LibreOffice\\UNO\\InstallPath" } ;
    for (const QString &key : keys) {
        QSettings reg(key, QSettings::NativeFormat) ;
        folder = reg.value(".").toString() ;
        if (!folder.isEmpty()) break ;
    }
    folder = folder.replace("\\", "/") ;
    while (folder.endsWith("/")) folder.chop(1) ;
    if (folder.endsWith("/program", Qt::CaseInsensitive)) folder.chop(QString("/program").length()) ;
#else
    if (QDir("/usr/lib/libreoffice/program").exists()) folder = "/usr/lib/libreoffice" ;
#endif
    return folder ;
}

// Replaces each $(NAME) in the text with its value, for every name in the map, once
static QString replaceVariables(QString text, const QMap<QString,QString> &vars)
{
    for (auto it = vars.constBegin(); it != vars.constEnd(); ++it)
        text.replace("$(" + it.key() + ")", it.value()) ;
    return text ;
}

// Replaces variables for at most IniConfig::PASSES passes, stopping early when a pass changes nothing
static QString expandPasses(QString text, const QMap<QString,QString> &vars)
{
    for (int pass=0 ; pass<IniConfig::PASSES ; pass++) {
        QString next = replaceVariables(text, vars) ;
        if (next==text) break ;
        text = next ;
    }
    return text ;
}

IniConfig::IniConfig()
{
    settings = NULL ;
    selectedSection = "" ;
    path = "" ;
}

IniConfig::~IniConfig()
{
    if (settings) delete settings ;
}

bool IniConfig::init(QString inifile)
{
    settings = new QSettings(inifile, QSettings::IniFormat);
    if (!settings) return false ;
    if (numSections()!=0) {
        path = QFileInfo(inifile).canonicalPath() ;
        parseOnLoad() ;
        return true ;
    } else {
        delete settings ;
        settings=NULL ;
        path="" ;
        return false ;
    }
}

// Expands every variable once, in this order: the built-in names, then the [var] entries (up to PASSES passes), then every
// other value (up to PASSES passes, with the expanded [var] entries).
void IniConfig::parseOnLoad()
{
    values.clear() ;
    variables.clear() ;
    problems.clear() ;
    if (!settings) return ;

    QMap<QString,QString> builtin ;
    builtin["HOME"] = QStandardPaths::writableLocation(QStandardPaths::HomeLocation) ;
    builtin["INI"] = path ;
    builtin["APPDIR"] = QApplication::applicationDirPath() ;
    // Automatic, but a [var] entry with this name overrides it (see below, where [var] entries replace these)
    builtin["LIBREOFFICE"] = libreOfficeFolder() ;

    // The [var] entries, without the built-in names
    QMap<QString,QString> raw ;
    settings->beginGroup("var") ;
    for (const QString &key : settings->childKeys()) {
        if (builtinNames.contains(key)) {
            problems << QString("[var] %1 is a built-in variable and is not overridden").arg(key) ;
            continue ;
        }
        raw[key] = settings->value(key).toString() ;
    }
    settings->endGroup() ;

    // Expand the [var] entries, with the built-in names, up to PASSES passes
    QMap<QString,QString> resolved = raw ;
    for (int pass=0 ; pass<PASSES ; pass++) {
        bool changed = false ;
        QMap<QString,QString> now = builtin ;
        for (auto it = resolved.constBegin() ; it != resolved.constEnd() ; ++it) now[it.key()] = it.value() ;
        for (auto it = resolved.begin() ; it != resolved.end() ; ++it) {
            QString next = replaceVariables(it.value(), now) ;
            if (next != it.value()) { it.value() = next ; changed = true ; }
        }
        if (!changed) break ;
    }

    // The variables the other values and the templates can use
    variables = builtin ;
    for (auto it = resolved.constBegin() ; it != resolved.constEnd() ; ++it) variables[it.key()] = it.value() ;

    // Every value: the groups in the file, then its keys
    for (const QString &group : settings->childGroups()) {
        settings->beginGroup(group) ;
        for (const QString &key : settings->childKeys()) {
            QString raw_value = settings->value(key).toString() ;
            values[group + "/" + key] = expandPasses(raw_value, variables) ;
        }
        settings->endGroup() ;
    }
}

QString& IniConfig::canonicalPath()
{
    return path ;
}

bool IniConfig::selectSection(QString section)
{
    selectedSection=section ;
    return true ;
}

QString IniConfig::getSection(int num)
{
    if (!settings || num<0 || num>=settings->childGroups().length()) {
        return QString("") ;
    } else {
        return settings->childGroups().at(num) ;
    }
}

int IniConfig::numSections()
{
    if (!settings) return 0 ;
    else return settings->childGroups().length() ;
}

QString IniConfig::get(QString key)
{
    return values.value(selectedSection + "/" + key) ;
}

QString IniConfig::get(QString section, QString key)
{
    return values.value(section + "/" + key) ;
}

// The root of a path: the part that ".." never goes above.  prefix is the root ("" for a relative path, and "/" for a path
// from the Linux or Windows top), and rest is what follows it.  Recognised, on both systems: a URL root (proto://server/share),
// a UNC root (//server/share), a drive root (X:/), and the top of the file system (/).
static void splitRoot(const QString &path, QString &prefix, QString &rest)
{
    static const QRegularExpression urlroot("^([A-Za-z][A-Za-z0-9+.\\-]*://[^/]+(?:/[^/]+)?)(?:/(.*))?$") ;
    static const QRegularExpression uncroot("^(//[^/]+(?:/[^/]+)?)(?:/(.*))?$") ;
    static const QRegularExpression driveroot("^([A-Za-z]:)(?:/(.*))?$") ;
    static const QRegularExpression toproot("^/(.*)$") ;
    QRegularExpressionMatch m ;
    if ((m = urlroot.match(path)).hasMatch()) { prefix = m.captured(1) ; rest = m.captured(2) ; }
    else if ((m = uncroot.match(path)).hasMatch()) { prefix = m.captured(1) ; rest = m.captured(2) ; }
    else if ((m = driveroot.match(path)).hasMatch()) { prefix = m.captured(1) + "/" ; rest = m.captured(2) ; }
    else if ((m = toproot.match(path)).hasMatch()) { prefix = "/" ; rest = m.captured(1) ; }
    else { prefix.clear() ; rest = path ; }
}

// The standard form of a path (see IniConfig::getPath).  The result is always an absolute path.  On Windows \\ is made into /,
// and the ... shortcut for ..\\.. is not supported, so a path with a ... part gives "".  On Linux \\ is an ordinary character in a
// name.  A blank path is the user's home folder, and a relative path is taken from the home folder.  The . and .. parts are
// resolved, and a .. never goes above the root.  Doubled and trailing separators are removed.  Spaces at the end (kept when a
// value is quoted) are kept, and the separator before them is removed.
QString IniConfig::standardisePath(QString path)
{
#ifdef Q_OS_WIN
    path.replace("\\", "/") ;
    for (const QString &part : path.split("/")) {
        if (part=="...") return QString() ;
    }
#endif
    int end = path.length() ;
    while (end>0 && path.at(end-1)==' ') end-- ;
    QString trailing = path.mid(end) ;
    QString core = path.left(end) ;

    // A blank path is the home folder
    if (core.isEmpty()) return QDir::homePath() ;

    QString prefix, rest ;
    splitRoot(core, prefix, rest) ;

    // A relative path is taken from the home folder (which is absolute, so this does not repeat)
    if (prefix.isEmpty()) return standardisePath(QDir::homePath() + "/" + core) + trailing ;

    QStringList stack ;
    for (const QString &part : rest.split("/", Qt::SkipEmptyParts)) {
        if (part==".") continue ;
        if (part=="..") {
            if (!stack.isEmpty()) stack.removeLast() ;
            // Otherwise the .. is above the root, and there is nothing to go back to
            continue ;
        }
        stack << part ;
    }

    QString body = stack.join("/") ;
    QString result ;
    if (prefix.endsWith("/")) result = prefix + body ;
    else result = body.isEmpty() ? prefix : prefix + "/" + body ;
    return result + trailing ;
}

QString IniConfig::getPath(QString section, QString key)
{
    // A key that is not in the file gives "" (as get does for a missing key).  A key that is in the file, but blank, is the home folder.
    if (!values.contains(section + "/" + key)) return QString() ;
    return standardisePath(get(section, key)) ;
}

// The case rule for a comparison, from the path it is made for (already standard):
//   Sensitive        an ordinary path: the case must match, on Windows and on Linux
//   AllLower         a drive path (X:/) or a Windows UNC path (//server/share on Windows): everything is compared in lower case
//   ServerLower      a Linux UNC path (//server/share): only the server is compared in lower case
//   ProtoServerLower a URL (proto://server/share), on Windows and Linux: the proto and the server are compared in lower case
enum class CaseRule { Sensitive, AllLower, ServerLower, ProtoServerLower } ;

static CaseRule caseRuleOf(const QString &path)
{
    static const QRegularExpression driveletter("^[A-Za-z]:(?:/|$)") ;
    static const QRegularExpression urlstart("^[A-Za-z][A-Za-z0-9+.\\-]*://") ;
    if (driveletter.match(path).hasMatch()) return CaseRule::AllLower ;
    if (path.startsWith("//")) {
#ifdef Q_OS_WIN
        return CaseRule::AllLower ;
#else
        return CaseRule::ServerLower ;
#endif
    }
    if (urlstart.match(path).hasMatch()) return CaseRule::ProtoServerLower ;
    return CaseRule::Sensitive ;
}

// The path with the parts that the case rule folds in lower case
static QString folded(const QString &path, CaseRule rule)
{
    switch (rule) {
    case CaseRule::AllLower:
        return path.toLower() ;
    case CaseRule::ServerLower: {
        int n = path.indexOf('/', 2) ;
        if (n<0) n = path.length() ;
        return path.left(n).toLower() + path.mid(n) ;
    }
    case CaseRule::ProtoServerLower: {
        int at = path.indexOf("://") ;
        if (at<0) return path ;
        int n = path.indexOf('/', at + 3) ;
        if (n<0) n = path.length() ;
        return path.left(n).toLower() + path.mid(n) ;
    }
    default:
        return path ;
    }
}

bool IniConfig::hasPathRoot(QString path, QString root)
{
    // A blank path, or a blank root, is not inside anything
    if (path.trimmed().isEmpty() || root.trimmed().isEmpty()) return false ;
    QString rootstd = standardisePath(root) ;
    QString candidate = standardisePath(path) ;
    if (rootstd.isEmpty() || candidate.isEmpty()) return false ;

    // The case rule comes from path.  Both paths are folded by it, and then compared: the folder itself, or inside it.
    CaseRule rule = caseRuleOf(candidate) ;
    QString foldedroot = folded(rootstd, rule) ;
    QString foldedcandidate = folded(candidate, rule) ;
    if (foldedcandidate==foldedroot) return true ;
    QString prefix = foldedroot.endsWith("/") ? foldedroot : foldedroot + "/" ;
    return foldedcandidate.startsWith(prefix) ;
}

bool IniConfig::hasPathRoot(QString path, QString section, QString key)
{
    // A key that is not in the file has no folder, so nothing is inside it
    if (!values.contains(section + "/" + key)) return false ;
    return hasPathRoot(path, getPath(section, key)) ;
}


bool IniConfig::isset(QString section, QString key)
{
    if (get(section, key).toLower().contains("true") || get(key).toLower().contains("yes")) return true ;
    else return false ;
}

bool IniConfig::isset(QString key)
{
    if (get(key).toLower().contains("true") || get(key).toLower().contains("yes")) return true ;
    else return false ;
}

QString IniConfig::variable(QString name) const
{
    return variables.value(name) ;
}

QString IniConfig::expandVariables(QString text) const
{
    return expandPasses(text, variables) ;
}

// TODO: GetIcon
