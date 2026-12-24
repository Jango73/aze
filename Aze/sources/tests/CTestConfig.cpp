
// Qt
#include <QDir>
#include <QFileInfo>

// AzeLib
#include "CError.h"
#include "CRepository.h"

// Application
#include "CTestConfig.h"
#include "CTestMacros.h"

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Constructor.
* \param sArgument0 Binary path, forwarded to the fixture.
*/
/***************************************************************************/
CTestConfig::CTestConfig(const QString& sArgument0)
    : CTestFixture(sArgument0)
{
}

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Tests setting, reading, listing, unsetting and validating global keys.
*/
/***************************************************************************/
void CTestConfig::testConfigValues()
{
    clearGlobalConfiguration();

    QCOMPARE(exec({ CConstants::s_sSwitchConfig }), expectedCode(Aze::CError::eNone));
    QVERIFY(QFileInfo::exists(m_sGlobalConfigFilePath) == false);

    QCOMPARE(exec({ CConstants::s_sSwitchConfig, "user.author", "Jane Doe" }), expectedCode(Aze::CError::eNone));
    QCOMPARE(exec({ CConstants::s_sSwitchConfig, "init.defaultBranch", "main" }), expectedCode(Aze::CError::eNone));
    QCOMPARE(exec({ CConstants::s_sSwitchConfig, "alias.st", "status --all" }), expectedCode(Aze::CError::eNone));

    QCOMPARE(exec({ CConstants::s_sSwitchConfig, "user.author" }), QString("Jane Doe\n"));
    QCOMPARE(exec({ CConstants::s_sSwitchConfig, "init.defaultBranch" }), QString("main\n"));
    QCOMPARE(exec({ CConstants::s_sSwitchConfig, "alias.st" }), QString("status --all\n"));

    QString sListing = exec({ CConstants::s_sSwitchConfig });
    QVERIFY(sListing.contains("user.author=Jane Doe\n"));
    QVERIFY(sListing.contains("init.defaultBranch=main\n"));
    QVERIFY(sListing.contains("alias.st=status --all\n"));

    QCOMPARE(exec({ CConstants::s_sSwitchConfig, QString("--%1").arg(CConstants::s_sSwitchUnset), "user.author" }), expectedCode(Aze::CError::eNone));
    QCOMPARE(exec({ CConstants::s_sSwitchConfig, "user.author" }), expectedCode(Aze::CError::eConfigKeyNotFound));
    QCOMPARE(exec({ CConstants::s_sSwitchConfig, QString("--%1").arg(CConstants::s_sSwitchUnset), "user.author" }), expectedCode(Aze::CError::eConfigKeyNotFound));
    QCOMPARE(exec({ CConstants::s_sSwitchConfig, "unknown.key", "value" }), expectedCode(Aze::CError::eInvalidConfigKey));
    QCOMPARE(exec({ CConstants::s_sSwitchConfig, "unknown.key" }), expectedCode(Aze::CError::eInvalidConfigKey));
    QCOMPARE(exec({ CConstants::s_sSwitchConfig, "init.defaultBranch", "bad/branch" }), expectedCode(Aze::CError::eInvalidConfigValue));
    QCOMPARE(exec({ CConstants::s_sSwitchConfig, "alias.commit", "status" }), expectedCode(Aze::CError::eInvalidConfigKey));
    QCOMPARE(exec({ CConstants::s_sSwitchConfig, QString("--%1").arg(CConstants::s_sSwitchUnset) }), expectedCode(Aze::CError::eInvalidConfigKey));
    QCOMPARE(exec({ CConstants::s_sSwitchConfig, QString("--%1").arg(CConstants::s_sSwitchUnset), "user.author", "extra" }), expectedCode(Aze::CError::eInvalidConfigKey));
}

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Tests default commit author from configuration and explicit override.
*/
/***************************************************************************/
void CTestConfig::testDefaultAuthor()
{
    INIT();

    QVERIFY(createFile("Files/Author.txt", "Author content."));
    QVERIFY(STAGE("Files/Author.txt") == expectedCode(Aze::CError::eNone));

    QCOMPARE(exec({ CConstants::s_sSwitchConfig, "user.author", "Global Author" }), expectedCode(Aze::CError::eNone));

    QCOMPARE(exec({ CConstants::s_sSwitchCommit, QString("--%1").arg(SILENT_OR_DEBUG), "-m", "C1" }), expectedCode(Aze::CError::eNone));

    {
        Aze::CRepository oRepository(m_sRootPath);
        QVERIFY(oRepository.ok());
        QVERIFY(not oRepository.tipCommit().isNull());
        QCOMPARE(oRepository.tipCommit()->author(), QString("Global Author"));
    }

    QVERIFY(createFile("Files/Author2.txt", "Second content."));
    QVERIFY(STAGE("Files/Author2.txt") == expectedCode(Aze::CError::eNone));

    QCOMPARE(exec({ CConstants::s_sSwitchCommit, QString("--%1").arg(SILENT_OR_DEBUG), "-m", "C2", "-a", "Explicit Author" }), expectedCode(Aze::CError::eNone));

    {
        Aze::CRepository oRepository(m_sRootPath);
        QVERIFY(oRepository.ok());
        QCOMPARE(oRepository.tipCommit()->author(), QString("Explicit Author"));
    }

    QCOMPARE(AMEND_MESSAGE_ONLY("C2 amended"), expectedCode(Aze::CError::eNone));

    {
        Aze::CRepository oRepository(m_sRootPath);
        QVERIFY(oRepository.ok());
        QCOMPARE(oRepository.tipCommit()->author(), QString("Global Author"));
    }

    QCOMPARE(exec({ CConstants::s_sSwitchConfig, QString("--%1").arg(CConstants::s_sSwitchUnset), "user.author" }), expectedCode(Aze::CError::eNone));
    QCOMPARE(AMEND_MESSAGE_ONLY("C2 kept"), expectedCode(Aze::CError::eNone));

    {
        Aze::CRepository oRepository(m_sRootPath);
        QVERIFY(oRepository.ok());
        QCOMPARE(oRepository.tipCommit()->author(), QString("Global Author"));
    }
}

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Tests default branch name when initializing a repository.
*/
/***************************************************************************/
void CTestConfig::testDefaultBranch()
{
    clearRepository();

    QCOMPARE(exec({ CConstants::s_sSwitchConfig, "init.defaultBranch", "main" }), expectedCode(Aze::CError::eNone));
    QCOMPARE(exec({ CConstants::s_sSwitchInitRepository }), expectedCode(Aze::CError::eNone));

    {
        Aze::CRepository oRepository(m_sRootPath);
        QVERIFY(oRepository.ok());
        QCOMPARE(oRepository.currentBranchName(), QString("main"));
        QVERIFY(QFile::exists(oRepository.database()->composeBranchFileName("main")));
        QVERIFY(not QFile::exists(oRepository.database()->composeBranchFileName(Aze::CStrings::s_sDefaultBranchName)));
    }

    QCOMPARE(exec({ CConstants::s_sSwitchConfig, QString("--%1").arg(CConstants::s_sSwitchUnset), "init.defaultBranch" }), expectedCode(Aze::CError::eNone));
    INIT();

    {
        Aze::CRepository oRepository(m_sRootPath);
        QVERIFY(oRepository.ok());
        QCOMPARE(oRepository.currentBranchName(), Aze::CStrings::s_sDefaultBranchName);
    }
}

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Tests alias expansion, chaining and recursion detection.
*/
/***************************************************************************/
void CTestConfig::testAliases()
{
    INIT();

    QVERIFY(createFile("Files/Alias.txt", "Alias content."));
    QCOMPARE(exec({ CConstants::s_sSwitchConfig, "user.author", "Alias Author" }), expectedCode(Aze::CError::eNone));
    QCOMPARE(exec({ CConstants::s_sSwitchConfig, "alias.st", "status --all" }), expectedCode(Aze::CError::eNone));
    QCOMPARE(exec({ CConstants::s_sSwitchConfig, "alias.cm", "commit -m Aliased" }), expectedCode(Aze::CError::eNone));
    QCOMPARE(exec({ CConstants::s_sSwitchConfig, "alias.last", "st" }), expectedCode(Aze::CError::eNone));
    QCOMPARE(exec({ CConstants::s_sSwitchConfig, "alias.cfg", "config" }), expectedCode(Aze::CError::eNone));
    QCOMPARE(exec({ CConstants::s_sSwitchConfig, "alias.loop", "loop" }), expectedCode(Aze::CError::eNone));

    QVERIFY(exec({ "st" }).contains("Files/Alias.txt"));
    QVERIFY(exec({ "last" }).contains("Files/Alias.txt"));
    QVERIFY(exec({ "cfg", "user.author" }) == QString("Alias Author\n"));

    QVERIFY(STAGE("Files/Alias.txt") == expectedCode(Aze::CError::eNone));
    QCOMPARE(exec({ "cm" }), expectedCode(Aze::CError::eNone));

    {
        Aze::CRepository oRepository(m_sRootPath);
        QVERIFY(oRepository.ok());
        QVERIFY(not oRepository.tipCommit().isNull());
        QCOMPARE(oRepository.tipCommit()->message(), QString("Aliased"));
        QCOMPARE(oRepository.tipCommit()->author(), QString("Alias Author"));
    }

    QCOMPARE(exec({ "loop" }), expectedCode(Aze::CError::eAliasLoop));
}

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Tests that configuration is global and never stored inside a repository.
*/
/***************************************************************************/
void CTestConfig::testGlobalScope()
{
    clearRepository();

    QCOMPARE(exec({ CConstants::s_sSwitchConfig, "user.author", "Scope Author" }), expectedCode(Aze::CError::eNone));

    QString sOtherFolder = QString("%1/OtherFolder").arg(m_sRootPath);
    QDir().mkpath(sOtherFolder);
    QVERIFY(QDir::setCurrent(sOtherFolder));

    QCOMPARE(exec({ CConstants::s_sSwitchConfig, "user.author" }), QString("Scope Author\n"));
    QCOMPARE(exec({ CConstants::s_sSwitchInitRepository }), expectedCode(Aze::CError::eNone));
    QVERIFY(QFileInfo::exists(m_sGlobalConfigFilePath));
    QVERIFY(not QFileInfo::exists(QString("%1/.aze/global-config.ini").arg(sOtherFolder)));

    QVERIFY(QDir::setCurrent(m_sRootPath));
    QDir(sOtherFolder).removeRecursively();
}

//-------------------------------------------------------------------------------------------------
