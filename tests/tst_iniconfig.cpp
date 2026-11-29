// Tests of the paths in an ini file (IniConfig::getPath, IniConfig::hasPathRoot, and IniConfig::standardisePath, iniconfig.cpp).
//
// The ini file is written by the test, in its own temporary folder, so nothing is read from the user's settings.  The cases that
// depend on the system are compiled in for that system only: the backslash rules and the ... shortcut are for Windows, and the
// Linux case rules for a UNC path are for Linux.
#include <QtTest/QtTest>
#include <QTemporaryDir>
#include <QFile>
#include <QDir>
#include <QTextStream>

#include "iniconfig.h"

class TestIniConfigPaths : public QObject
{
    Q_OBJECT

    QTemporaryDir dir ;
    IniConfig ini ;

private slots:
    void initTestCase() ;
    void cleanupTestCase() ;

    // standardisePath, directly
    void standardisePathDirectly_data() ;                // SP-001
    void standardisePathDirectly() ;

    // getPath, through the ini file
    void resolvesDotAndDotDot() ;                        // IC-001
    void removesDoubleAndTrailingSeparators_data() ;     // IC-002
    void removesDoubleAndTrailingSeparators() ;
    void rootIsKept() ;                                  // IC-003
    void missingOrBlankGivesBlank() ;                    // IC-004
    void variablesAreExpanded() ;                        // IC-005
    void spacesAtTheEndAreKept() ;                       // IC-006
    void relativePathStaysRelative() ;                   // IC-007
    void backslashIsANameCharacterOnLinux() ;            // IC-008
    void uncPathIsKept() ;                               // IC-009
    void urlPathIsKept() ;                               // IC-010
    void driveRootIsKept() ;                             // IC-011
    void backslashUncIsASeparatedPathOnWindows() ;       // IC-012
    void dotDotDotIsNotSupportedOnWindows() ;            // IC-013

    // hasPathRoot
    void insideTheFolder_data() ;                        // HR-001
    void insideTheFolder() ;
    void notInsideASiblingWithAMatchingPrefix() ;        // HR-002
    void caseIsSensitiveForAnOrdinaryPath() ;            // HR-003
    void dotPartsAreResolvedBeforeTheTest() ;            // HR-004
    void rootVariableMatchesEveryAbsolutePath() ;        // HR-005
    void blankPathOrMissingVariableIsFalse() ;           // HR-006
    void missingKeyIsFalse() ;                           // HR-013
    void folderGivenAsAPath() ;                          // HR-014
    void driveRootIsCaseInsensitive() ;                  // HR-007
    void backslashAndSlashOnWindows() ;                  // HR-008
    void linuxUncHasOnlyTheServerInLowerCase() ;         // HR-009
    void urlHasProtoAndServerInLowerCase() ;             // HR-010
    void windowsUncIsCaseInsensitive() ;                 // HR-011
    void dotDotDotNeverMatchesOnWindows() ;              // HR-012
} ;

void TestIniConfigPaths::initTestCase()
{
    QVERIFY(dir.isValid()) ;
    QString file = dir.path() + "/test.ini" ;
    QFile f(file) ;
    QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text)) ;
    QTextStream out(&f) ;
    out << "[var]\n"
           "DB=\"/home/steve/AccessibleApps\"\n"
           "ROOT=\"/\"\n"
           "[database]\n"
           "path=\"$(DB)/EasyNotepad\"\n"
           "dotted=\"/home/../home/./steve/AccessibleApps/EasyNotepad/\"\n"
           "doubled=\"/home//steve/AccessibleApps/EasyNotepad//\"\n"
           "trailing=\"/home/steve/AccessibleApps/EasyNotepad/\"\n"
           "root=\"$(ROOT)\"\n"
           "blank=\"\"\n"
           "spaced=\"/home/steve/with space/ \"\n"
           "relative=\"AccessibleApps/../AccessibleApps/EasyNotepad\"\n"
           "backslash=/home/steve/a\\\\b/\n"
           "unc=\"//Server/Share/EasyNotepad/\"\n"
           "uncback=\"\\\\\\\\server\\\\share\\\\EasyNotepad\"\n"
           "url=\"smb://Server/Share/EasyNotepad/\"\n"
           "drive=\"C:/Users/steve/AccessibleApps/EasyNotepad/\"\n"
           "winpath=\"c:\\\\program files\\\\\"\n"
           "dots=\"a/.../b\"\n" ;
    f.close() ;
    QVERIFY(ini.init(file)) ;
}

void TestIniConfigPaths::cleanupTestCase()
{
}

void TestIniConfigPaths::standardisePathDirectly_data()
{
    // The expected values for a blank or relative path depend on the user's home folder, so they are worked out here
    const QString home = QDir::homePath() ;
    QTest::addColumn<QString>("path") ;
    QTest::addColumn<QString>("expected") ;
    QTest::newRow("blank is the home folder") << "" << home ;
    QTest::newRow("only dot is the home folder") << "./" << home ;
    QTest::newRow("relative is taken from the home folder") << "AccessibleApps/../Notes" << home + "/Notes" ;
    QTest::newRow("relative with dot-dot goes up from the home folder") << "../a" << QDir::cleanPath(home + "/../a") ;
    QTest::newRow("dot and dot-dot") << "/home/steve/../steve/./AccessibleApps/" << "/home/steve/AccessibleApps" ;
    QTest::newRow("doubled") << "/home//steve///AccessibleApps" << "/home/steve/AccessibleApps" ;
    QTest::newRow("root") << "/" << "/" ;
    QTest::newRow("dot-dot above the root stops at the root") << "/home/../../.." << "/" ;
    QTest::newRow("spaces at the end") << "/home/steve/with space/ " << "/home/steve/with space " ;
    QTest::newRow("drive root") << "C:/" << "C:/" ;
    QTest::newRow("drive dot-dot stops at the drive root") << "C:/a/../../../b" << "C:/b" ;
    QTest::newRow("UNC root") << "//server/path" << "//server/path" ;
    QTest::newRow("UNC dot-dot stops at the UNC root") << "//server/path/a/../../../x" << "//server/path/x" ;
    QTest::newRow("URL root") << "smb://server/share/a/../../.." << "smb://server/share" ;
    QTest::newRow("URL trailing separator") << "smb://server/share/x/" << "smb://server/share/x" ;
#ifdef Q_OS_WIN
    QTest::newRow("backslash is a separator") << "C:\\Users\\steve\\..\\steve" << "C:/Users/steve" ;
    QTest::newRow("backslash UNC") << "\\\\server\\path\\x" << "//server/path/x" ;
    QTest::newRow("dot-dot-dot is not supported") << "a/.../b" << "" ;
#else
    QTest::newRow("backslash is a name character") << "/home/a\\b/" << "/home/a\\b" ;
    QTest::newRow("dot-dot-dot is a name") << "a/.../b" << home + "/a/.../b" ;
#endif
}

void TestIniConfigPaths::standardisePathDirectly()
{
    QFETCH(QString, path) ;
    QFETCH(QString, expected) ;
    QCOMPARE(IniConfig::standardisePath(path), expected) ;
}

void TestIniConfigPaths::resolvesDotAndDotDot()
{
    QCOMPARE(ini.getPath("database", "dotted"), QString("/home/steve/AccessibleApps/EasyNotepad")) ;
}

void TestIniConfigPaths::removesDoubleAndTrailingSeparators_data()
{
    QTest::addColumn<QString>("key") ;
    QTest::addColumn<QString>("expected") ;
    QTest::newRow("trailing") << "trailing" << "/home/steve/AccessibleApps/EasyNotepad" ;
    QTest::newRow("doubled and trailing") << "doubled" << "/home/steve/AccessibleApps/EasyNotepad" ;
}

void TestIniConfigPaths::removesDoubleAndTrailingSeparators()
{
    QFETCH(QString, key) ;
    QFETCH(QString, expected) ;
    QCOMPARE(ini.getPath("database", key), expected) ;
}

void TestIniConfigPaths::rootIsKept()
{
    QCOMPARE(ini.getPath("database", "root"), QString("/")) ;
}

void TestIniConfigPaths::missingOrBlankGivesBlank()
{
    // A blank value is the home folder; a key that is not in the file has no path
    QCOMPARE(ini.getPath("database", "blank"), QDir::homePath()) ;
    QCOMPARE(ini.getPath("database", "nothere"), QString()) ;
}

void TestIniConfigPaths::variablesAreExpanded()
{
    QCOMPARE(ini.getPath("database", "path"), QString("/home/steve/AccessibleApps/EasyNotepad")) ;
}

void TestIniConfigPaths::spacesAtTheEndAreKept()
{
    QCOMPARE(ini.getPath("database", "spaced"), QString("/home/steve/with space ")) ;
}

void TestIniConfigPaths::relativePathStaysRelative()
{
    // A relative path is taken from the home folder, so it is absolute
    QCOMPARE(ini.getPath("database", "relative"), QDir::homePath() + "/AccessibleApps/EasyNotepad") ;
}

void TestIniConfigPaths::backslashIsANameCharacterOnLinux()
{
#ifndef Q_OS_WIN
    QCOMPARE(ini.getPath("database", "backslash"), QString("/home/steve/a\\b")) ;
#endif
}

void TestIniConfigPaths::uncPathIsKept()
{
    QCOMPARE(ini.getPath("database", "unc"), QString("//Server/Share/EasyNotepad")) ;
}

void TestIniConfigPaths::urlPathIsKept()
{
    QCOMPARE(ini.getPath("database", "url"), QString("smb://Server/Share/EasyNotepad")) ;
}

void TestIniConfigPaths::driveRootIsKept()
{
    QCOMPARE(ini.getPath("database", "drive"), QString("C:/Users/steve/AccessibleApps/EasyNotepad")) ;
}

void TestIniConfigPaths::backslashUncIsASeparatedPathOnWindows()
{
#ifdef Q_OS_WIN
    QCOMPARE(ini.getPath("database", "uncback"), QString("//server/share/EasyNotepad")) ;
    QCOMPARE(ini.getPath("database", "winpath"), QString("c:/program files")) ;
#else
    // On Linux the backslashes are name characters, and the path is relative, so it is taken from the home folder
    QCOMPARE(ini.getPath("database", "uncback"), QDir::homePath() + "/\\\\server\\share\\EasyNotepad") ;
    QCOMPARE(ini.getPath("database", "winpath"), QDir::homePath() + "/c:\\program files\\") ;
#endif
}

void TestIniConfigPaths::dotDotDotIsNotSupportedOnWindows()
{
#ifdef Q_OS_WIN
    QCOMPARE(ini.getPath("database", "dots"), QString()) ;
#else
    QCOMPARE(ini.getPath("database", "dots"), QDir::homePath() + "/a/.../b") ;
#endif
}

void TestIniConfigPaths::insideTheFolder_data()
{
    QTest::addColumn<QString>("path") ;
    QTest::addColumn<bool>("expected") ;
    QTest::newRow("the folder itself") << "/home/steve/AccessibleApps/EasyNotepad" << true ;
    QTest::newRow("a file in it") << "/home/steve/AccessibleApps/EasyNotepad/Folder/note.enctxt" << true ;
    QTest::newRow("a file in a folder that does not exist yet") << "/home/steve/AccessibleApps/EasyNotepad/New/new.enctxt" << true ;
    QTest::newRow("the parent folder") << "/home/steve/AccessibleApps" << false ;
    QTest::newRow("an unrelated folder") << "/home/other/note.enctxt" << false ;
}

void TestIniConfigPaths::insideTheFolder()
{
    QFETCH(QString, path) ;
    QFETCH(bool, expected) ;
    QCOMPARE(ini.hasPathRoot(path, "database", "path"), expected) ;
}

void TestIniConfigPaths::notInsideASiblingWithAMatchingPrefix()
{
    QVERIFY(!ini.hasPathRoot("/home/steve/AccessibleApps/EasyNotepadOld/note.enctxt", "database", "path")) ;
}

void TestIniConfigPaths::caseIsSensitiveForAnOrdinaryPath()
{
    QVERIFY(!ini.hasPathRoot("/home/steve/accessibleapps/EasyNotepad/note.enctxt", "database", "path")) ;
}

void TestIniConfigPaths::dotPartsAreResolvedBeforeTheTest()
{
    QVERIFY(ini.hasPathRoot("/home/steve/AccessibleApps/../AccessibleApps/./EasyNotepad/Folder/note.enctxt", "database", "path")) ;
}

void TestIniConfigPaths::rootVariableMatchesEveryAbsolutePath()
{
    QVERIFY(ini.hasPathRoot("/any/where/file.txt", "database", "root")) ;
    // A relative path is taken from the home folder, which is below the root
    QVERIFY(ini.hasPathRoot("relative/file.txt", "database", "root")) ;
}

void TestIniConfigPaths::blankPathOrMissingVariableIsFalse()
{
    // A blank path is never inside anything; a missing variable has no folder; a blank variable is the home folder
    QVERIFY(!ini.hasPathRoot("", "database", "path")) ;
    QVERIFY(!ini.hasPathRoot("   ", "database", "path")) ;
    QVERIFY(!ini.hasPathRoot("/home/steve/AccessibleApps/EasyNotepad/note.enctxt", "database", "nothere")) ;
    QVERIFY(ini.hasPathRoot(QDir::homePath() + "/note.txt", "database", "blank")) ;
    QVERIFY(!ini.hasPathRoot("/home/steve/AccessibleApps/EasyNotepad/note.enctxt", "database", "blank")) ;
}

void TestIniConfigPaths::missingKeyIsFalse()
{
    // A key that is not in the file, even for a path that would otherwise be inside the home folder
    QVERIFY(!ini.hasPathRoot(QDir::homePath() + "/note.txt", "database", "nothere")) ;
    QVERIFY(!ini.hasPathRoot("/", "nosection", "path")) ;
}

void TestIniConfigPaths::folderGivenAsAPath()
{
    QVERIFY(IniConfig::hasPathRoot("/home/steve/AccessibleApps/EasyNotepad/n.enctxt", "/home/steve/AccessibleApps/EasyNotepad")) ;
    QVERIFY(IniConfig::hasPathRoot("/home/steve/AccessibleApps/EasyNotepad", "/home/steve/AccessibleApps/EasyNotepad/")) ;
    QVERIFY(!IniConfig::hasPathRoot("/home/steve/AccessibleApps/EasyNotepadOld/n", "/home/steve/AccessibleApps/EasyNotepad")) ;
    QVERIFY(!IniConfig::hasPathRoot("/home/steve/AccessibleApps/EasyNotepad/n", "")) ;
    QVERIFY(!IniConfig::hasPathRoot("", "/home/steve")) ;
    // The root is standardised too: a .. in it is resolved
    QVERIFY(IniConfig::hasPathRoot("/home/steve/x", "/home/other/../steve")) ;
}

void TestIniConfigPaths::driveRootIsCaseInsensitive()
{
    QVERIFY(ini.hasPathRoot("c:/USERS/Steve/accessibleapps/easynotepad/note.enctxt", "database", "drive")) ;
    QVERIFY(ini.hasPathRoot("C:/Users/steve/AccessibleApps/EasyNotepad", "database", "drive")) ;
}

void TestIniConfigPaths::backslashAndSlashOnWindows()
{
#ifdef Q_OS_WIN
    QVERIFY(ini.hasPathRoot("C:\\Users\\steve\\AccessibleApps\\EasyNotepad\\note.enctxt", "database", "drive")) ;
#else
    QVERIFY(!ini.hasPathRoot("C:\\Users\\steve\\AccessibleApps\\EasyNotepad\\note.enctxt", "database", "drive")) ;
#endif
}

void TestIniConfigPaths::linuxUncHasOnlyTheServerInLowerCase()
{
    // The server is lower case in the comparison, and the share and the folders are case-sensitive
#ifdef Q_OS_WIN
    QVERIFY(ini.hasPathRoot("//server/share/easynotepad/x", "database", "unc")) ;
#else
    QVERIFY(ini.hasPathRoot("//SERVER/Share/EasyNotepad/x", "database", "unc")) ;
    QVERIFY(!ini.hasPathRoot("//server/share/EasyNotepad/x", "database", "unc")) ;
#endif
}

void TestIniConfigPaths::urlHasProtoAndServerInLowerCase()
{
    QVERIFY(ini.hasPathRoot("SMB://server/Share/EasyNotepad/note", "database", "url")) ;
    QVERIFY(!ini.hasPathRoot("smb://server/share/EasyNotepad/note", "database", "url")) ;
}

void TestIniConfigPaths::windowsUncIsCaseInsensitive()
{
#ifdef Q_OS_WIN
    QVERIFY(ini.hasPathRoot("//SERVER/share/easynotepad/x", "database", "unc")) ;
#else
    QVERIFY(!ini.hasPathRoot("//SERVER/share/easynotepad/x", "database", "unc")) ;
#endif
}

void TestIniConfigPaths::dotDotDotNeverMatchesOnWindows()
{
    QVERIFY(!ini.hasPathRoot("C:/Users/steve/AccessibleApps/.../note.enctxt", "database", "drive")) ;
}

QTEST_MAIN(TestIniConfigPaths)
#include "tst_iniconfig.moc"
