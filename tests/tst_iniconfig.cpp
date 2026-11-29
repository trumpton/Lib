// Tests of the paths in an ini file (IniConfig::getPath and IniConfig::hasPathRoot, iniconfig.cpp).
//
// The ini file is written by the test, in its own temporary folder, so nothing is read from the user's settings.  The Windows
// cases are compiled in on Windows only, and are not run on Linux.
#include <QtTest/QtTest>
#include <QTemporaryDir>
#include <QFile>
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

    // getPath
    void resolvesDotAndDotDot() ;                        // IC-001
    void removesDoubleAndTrailingSeparators_data() ;     // IC-002
    void removesDoubleAndTrailingSeparators() ;
    void rootIsKept() ;                                  // IC-003
    void missingOrBlankGivesBlank() ;                    // IC-004
    void variablesAreExpanded() ;                        // IC-005
    void spacesAtTheEndAreKept() ;                       // IC-006
    void relativePathStaysRelative() ;                   // IC-007
    void backslashIsANameCharacterOnLinux() ;            // IC-008
#ifdef Q_OS_WIN
    void windowsBackslashIsASeparator() ;                // IC-009 (Windows only)
    void windowsUncIsNotSupported() ;                    // IC-010 (Windows only)
#endif

    // hasPathRoot
    void standardisePathDirectly_data() ;                // SP-001
    void standardisePathDirectly() ;
    void insideTheFolder_data() ;                        // HR-001
    void insideTheFolder() ;
    void notInsideASiblingWithAMatchingPrefix() ;        // HR-002
    void caseIsSensitiveOnLinux() ;                      // HR-003
    void dotPartsAreResolvedBeforeTheTest() ;            // HR-004
    void rootVariableMatchesEveryAbsolutePath() ;        // HR-005
    void blankPathOrMissingVariableIsFalse() ;           // HR-006
#ifdef Q_OS_WIN
    void windowsCaseIsNotSensitive() ;                   // HR-007 (Windows only)
    void windowsBackslashAndSlashMatch() ;               // HR-008 (Windows only)
#endif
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
           "uncsite=\"\\\\\\\\server\\\\share\\\\EasyNotepad\"\n"
           "winpath=\"c:\\\\program files\\\\\"\n" ;
    f.close() ;
    QVERIFY(ini.init(file)) ;
}

void TestIniConfigPaths::cleanupTestCase()
{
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
    QCOMPARE(ini.getPath("database", "blank"), QString()) ;
    QCOMPARE(ini.getPath("database", "nothere"), QString()) ;
}

void TestIniConfigPaths::variablesAreExpanded()
{
    QCOMPARE(ini.getPath("database", "path"), QString("/home/steve/AccessibleApps/EasyNotepad")) ;
}

void TestIniConfigPaths::spacesAtTheEndAreKept()
{
    // A quoted value keeps its spaces; the separator before them is removed (the rule for a path with a trailing space)
    QCOMPARE(ini.getPath("database", "spaced"), QString("/home/steve/with space ")) ;
}

void TestIniConfigPaths::relativePathStaysRelative()
{
    QCOMPARE(ini.getPath("database", "relative"), QString("AccessibleApps/EasyNotepad")) ;
}

void TestIniConfigPaths::backslashIsANameCharacterOnLinux()
{
#ifndef Q_OS_WIN
    // The unquoted \\ is read as one backslash, and on Linux that backslash is a character in a name
    QCOMPARE(ini.getPath("database", "backslash"), QString("/home/steve/a\\b")) ;
#endif
}

#ifdef Q_OS_WIN
void TestIniConfigPaths::windowsBackslashIsASeparator()
{
    QCOMPARE(ini.getPath("database", "winpath"), QString("c:/program files")) ;
}

void TestIniConfigPaths::windowsUncIsNotSupported()
{
    QCOMPARE(ini.getPath("database", "uncsite"), QString()) ;
}
#endif

void TestIniConfigPaths::standardisePathDirectly_data()
{
    QTest::addColumn<QString>("path") ;
    QTest::addColumn<QString>("expected") ;
    QTest::newRow("dot and dot-dot") << "/home/steve/../steve/./AccessibleApps/" << "/home/steve/AccessibleApps" ;
    QTest::newRow("doubled") << "/home//steve///AccessibleApps" << "/home/steve/AccessibleApps" ;
    QTest::newRow("root") << "/" << "/" ;
    QTest::newRow("spaces at the end") << "/home/steve/with space/ " << "/home/steve/with space " ;
    QTest::newRow("blank") << "" << "" ;
    QTest::newRow("only dot") << "./" << "" ;
    QTest::newRow("relative") << "AccessibleApps/../Notes" << "Notes" ;
}

void TestIniConfigPaths::standardisePathDirectly()
{
    QFETCH(QString, path) ;
    QFETCH(QString, expected) ;
    QCOMPARE(IniConfig::standardisePath(path), expected) ;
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

void TestIniConfigPaths::caseIsSensitiveOnLinux()
{
#ifndef Q_OS_WIN
    QVERIFY(!ini.hasPathRoot("/home/steve/accessibleapps/EasyNotepad/note.enctxt", "database", "path")) ;
#endif
}

void TestIniConfigPaths::dotPartsAreResolvedBeforeTheTest()
{
    QVERIFY(ini.hasPathRoot("/home/steve/AccessibleApps/../AccessibleApps/./EasyNotepad/Folder/note.enctxt", "database", "path")) ;
}

void TestIniConfigPaths::rootVariableMatchesEveryAbsolutePath()
{
    QVERIFY(ini.hasPathRoot("/any/where/file.txt", "database", "root")) ;
    QVERIFY(!ini.hasPathRoot("relative/file.txt", "database", "root")) ;
}

void TestIniConfigPaths::blankPathOrMissingVariableIsFalse()
{
    QVERIFY(!ini.hasPathRoot("", "database", "path")) ;
    QVERIFY(!ini.hasPathRoot("/home/steve/AccessibleApps/EasyNotepad/note.enctxt", "database", "nothere")) ;
    QVERIFY(!ini.hasPathRoot("/home/steve/AccessibleApps/EasyNotepad/note.enctxt", "database", "blank")) ;
}

#ifdef Q_OS_WIN
void TestIniConfigPaths::windowsCaseIsNotSensitive()
{
    QVERIFY(ini.hasPathRoot("C:/Home/Steve/accessibleapps/easynotepad/note.enctxt", "database", "path")) ;
}

void TestIniConfigPaths::windowsBackslashAndSlashMatch()
{
    QVERIFY(ini.hasPathRoot("C:\\Users\\steve\\AccessibleApps\\EasyNotepad\\note.enctxt", "database", "path")) ;
}
#endif

QTEST_MAIN(TestIniConfigPaths)
#include "tst_iniconfig.moc"
