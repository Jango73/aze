// Qt
#include <QDir>
#include <QFile>
#include <QFileInfo>

// Application
#include "CTestConvertGit.h"

#define GIT_IN(folder, cmd) system(QString("cd \"%1/%2\" && git -c user.name=Test -c user.email=test@test.com -c commit.gpgsign=false %3 > /dev/null 2>&1").arg(m_sRootPath).arg(folder).arg(cmd).toUtf8().constData())
#define GIT(cmd) GIT_IN("", cmd)

//-------------------------------------------------------------------------------------------------

CTestConvertGit::CTestConvertGit(const QString& sArgument0)
    : CTestFixture(sArgument0)
{
}

//-------------------------------------------------------------------------------------------------

void CTestConvertGit::createGitRepository(const QString& sFolder)
{
    QDir(sFolder).removeRecursively();
    QDir().mkpath(sFolder);

    QVERIFY(GIT_IN(sFolder, "init") == 0);
    QVERIFY(GIT_IN(sFolder, "config user.email test@test.com") == 0);
    QVERIFY(GIT_IN(sFolder, "config user.name Test") == 0);

    QFile tFile(QString("%1/a.txt").arg(sFolder));
    QVERIFY(tFile.open(QIODevice::WriteOnly));
    tFile.write("hello\n");
    tFile.close();

    QVERIFY(GIT_IN(sFolder, "add a.txt") == 0);
    QVERIFY(GIT_IN(sFolder, "commit -m first") == 0);
    QVERIFY(GIT_IN(sFolder, "branch feature/test") == 0);
    QVERIFY(GIT_IN(sFolder, "tag v1") == 0);
}

//-------------------------------------------------------------------------------------------------

void CTestConvertGit::testConvertBasicRepository()
{
    clearRepository();

    QVERIFY(GIT("init") == 0);
    QVERIFY(GIT("config user.email test@test.com") == 0);
    QVERIFY(GIT("config user.name Test") == 0);

    createFile("a.txt", "hello\n");
    QVERIFY(GIT("add a.txt") == 0);
    QVERIFY(GIT("commit -m first") == 0);
    QVERIFY(GIT("branch feature/test") == 0);
    QVERIFY(GIT("tag v1") == 0);

    QString sResult = exec({ "convert-git" });
    QCOMPARE(sResult, expectedCode(Aze::CError::eNone));

    QVERIFY(QDir(m_sDataPath).exists());
    QVERIFY(not QDir(m_sRootPath + "/.git").exists());
    QVERIFY(QFileInfo::exists(m_sDataPath + "/git-backup.zip"));

    QString sBranches = exec({ "list-branches" });
    QVERIFY(sBranches.contains("feature-test"));
    QVERIFY(sBranches.contains("* master") || sBranches.contains("* main") || sBranches.contains("master") || sBranches.contains("main"));

    QString sTags = exec({ "list-tags" });
    QVERIFY(sTags.contains("v1"));

    QString sStatus = exec({ "status" });
    QVERIFY(sStatus.contains("clean") || sStatus.contains("All files are clean"));
}

//-------------------------------------------------------------------------------------------------

void CTestConvertGit::testConvertPackedRepository()
{
    clearRepository();
    QDir("git-packed").removeRecursively();
    createGitRepository("git-packed");
    QVERIFY(GIT_IN("git-packed", "gc --prune=now") == 0);

    QString sResult = exec({ "convert-git", "--from", "git-packed", "--to", "aze-packed" });
    QCOMPARE(sResult, expectedCode(Aze::CError::eNone));

    QVERIFY(QDir("git-packed/.git").exists());
    QVERIFY(QDir("aze-packed/.aze").exists());
    QVERIFY(not QFileInfo::exists("aze-packed/.aze/git-backup.zip"));

    QDir::setCurrent("aze-packed");
    QString sBranches = exec({ "list-branches" });
    QVERIFY(sBranches.contains("feature-test"));
    QString sTags = exec({ "list-tags" });
    QVERIFY(sTags.contains("v1"));
    QDir::setCurrent(m_sRootPath);

    QDir("aze-packed").removeRecursively();
    QDir("git-packed").removeRecursively();
}

//-------------------------------------------------------------------------------------------------

void CTestConvertGit::testConvertFromToPaths()
{
    clearRepository();
    QDir("aze-out").removeRecursively();
    createGitRepository("git-src");

    QString sResult = exec({ "convert-git", "--from", "git-src", "--to", "aze-out" });
    QCOMPARE(sResult, expectedCode(Aze::CError::eNone));

    QVERIFY(QDir("git-src/.git").exists());
    QVERIFY(not QDir("git-src/.aze").exists());
    QVERIFY(QDir("aze-out/.aze").exists());
    QVERIFY(not QFileInfo::exists("aze-out/.aze/git-backup.zip"));

    QDir::setCurrent("aze-out");
    QString sBranches = exec({ "list-branches" });
    QVERIFY(sBranches.contains("feature-test"));
    QString sTags = exec({ "list-tags" });
    QVERIFY(sTags.contains("v1"));
    QDir::setCurrent(m_sRootPath);

    QDir("aze-out").removeRecursively();
    QDir("git-src").removeRecursively();
}

//-------------------------------------------------------------------------------------------------

void CTestConvertGit::testConvertSameFromAndToDeletesGit()
{
    clearRepository();
    createGitRepository("git-same");

    QString sResult = exec({ "convert-git", "--from", "git-same", "--to", "git-same" });
    QCOMPARE(sResult, expectedCode(Aze::CError::eNone));

    QVERIFY(not QDir("git-same/.git").exists());
    QVERIFY(QDir("git-same/.aze").exists());
    QVERIFY(QFileInfo::exists("git-same/.aze/git-backup.zip"));

    QDir("git-same").removeRecursively();
}

//-------------------------------------------------------------------------------------------------

void CTestConvertGit::testConvertFromOnlyDeletesGit()
{
    clearRepository();
    createGitRepository("git-from");

    QString sResult = exec({ "convert-git", "--from", "git-from" });
    QCOMPARE(sResult, expectedCode(Aze::CError::eNone));

    QVERIFY(not QDir("git-from/.git").exists());
    QVERIFY(QDir("git-from/.aze").exists());
    QVERIFY(QFileInfo::exists("git-from/.aze/git-backup.zip"));

    QDir("git-from").removeRecursively();
}

//-------------------------------------------------------------------------------------------------

void CTestConvertGit::testConvertToOnlyKeepsGit()
{
    clearRepository();
    QDir("aze-only-out").removeRecursively();
    createGitRepository("git-to");

    QDir::setCurrent("git-to");
    QString sResult = exec({ "convert-git", "--to", "../aze-only-out" });
    QDir::setCurrent(m_sRootPath);
    QCOMPARE(sResult, expectedCode(Aze::CError::eNone));

    QVERIFY(QDir("git-to/.git").exists());
    QVERIFY(not QDir("git-to/.aze").exists());
    QVERIFY(QDir("aze-only-out/.aze").exists());
    QVERIFY(not QFileInfo::exists("aze-only-out/.aze/git-backup.zip"));

    QDir("aze-only-out").removeRecursively();
    QDir("git-to").removeRecursively();
}
