
// Qt
#include <QDir>
#include <QFile>

// AzeLib
#include "CIgnoreRules.h"
#include "CRepository.h"
#include "CUtils.h"

// Application
#include "CTestWorkflow.h"
#include "CTestMacros.h"

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Constructor.
* \param sArgument0 Binary path, forwarded to the fixture.
*/
/***************************************************************************/
CTestWorkflow::CTestWorkflow(const QString& sArgument0)
    : CTestFixture(sArgument0)
{
}

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Test stage and commit functionalities.
*/
/***************************************************************************/
void CTestWorkflow::testCommit()
{
    QString sFile1Path = "Files/CommitTest1.txt";
    QString sFile2Path = "Files/OtherFiles/CommitTest2.txt";
    QString sDiffContent;
    QString sResult;

    QString sC1("C1\n--");
    QString sC2("C2\n--");
    QString sD12 = Aze::CUtils::fileDiffHeader(sFile1Path, sFile1Path) + "@@ -1,2 +1,2 @@\n-C1\n+C2\n --\n";
    QString sD23 = Aze::CUtils::fileDiffHeader(sFile2Path, sFile2Path) + "@@ -1,1 +1,2 @@\n-\n+C1\n+--\n";

    INIT();

    // C1
    QVERIFY(createFile(sFile1Path, sC1));
    STAGE(sFile1Path);
    COMMIT("C1");

    // C2
    QVERIFY(createFile(sFile1Path, sC2));
    STAGE(sFile1Path);
    STATUS(sResult); OUT_INFO(sResult);
    COMMIT("C2");

    DIFF_LAST(sDiffContent);
    QVERIFY(sDiffContent == sD12);

    // C3
    QVERIFY(createFile(sFile2Path, sC1));
    STAGE(sFile2Path);
    STATUS(sResult); OUT_INFO(sResult);
    COMMIT("C3");

    DIFF_LAST(sDiffContent);
    QVERIFY(sDiffContent == sD23);
}

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Test unstage functionality.
*/
/***************************************************************************/
void CTestWorkflow::testUnstage()
{
    QString sFile1Path = "Files/UnstageTest1.txt";
    QString sFile2Path = "Files/UnstageTest2.txt";
    QString sResult, sFileContent;
    QString sC1("U1\n--");
    QVERIFY(Aze::CError::eCouldNotUnstageFiles != Aze::CError::eCouldNotAddFiles);
    INIT();
    QVERIFY(createFile(sFile1Path, sC1));
    QVERIFY(createFile(sFile2Path, sC1));
    QVERIFY(STAGE(sFile1Path, sFile2Path) == expectedCode(Aze::CError::eNone));
    QVERIFY(UNSTAGE(sFile2Path) == expectedCode(Aze::CError::eNone));
    STATUS(sResult);
    QVERIFY(sResult.contains(sFile1Path));
    QVERIFY(not sResult.contains(sFile2Path));
    COMMIT("U1");
    Aze::CRepository oRepository(m_sRootPath);
    QVERIFY(oRepository.ok());
    QVERIFY(oRepository.tipCommit()->files().contains(sFile1Path));
    QVERIFY(not oRepository.tipCommit()->files().contains(sFile2Path));
    QVERIFY(readFile(sFile2Path, sFileContent));
    QVERIFY(sFileContent == sC1);
}

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Test amend functionality.
*/
/***************************************************************************/
void CTestWorkflow::testAmend()
{
    QString sFilePath = "Files/AmendTest.txt";
    QString sResult, sFileContent;
    QString sC1("A1\n--");
    QString sC2("A2\n--");
    QString sC2Amended("A2-amended\n--");
    QString sAmendedMessage("A2-amended");
    QString sFinalMessage("A2-final");
    QString sAmendAuthor("AmendAuthor");

    INIT();

    QVERIFY(createFile(sFilePath, sC1));
    QVERIFY(STAGE(sFilePath) == expectedCode(Aze::CError::eNone));
    COMMIT("A1");

    QVERIFY(createFile(sFilePath, sC2));
    QVERIFY(STAGE(sFilePath) == expectedCode(Aze::CError::eNone));
    COMMIT("A2");

    Aze::CRepository oBeforeRepository(m_sRootPath);
    QVERIFY(oBeforeRepository.ok());
    QString sTipBefore = oBeforeRepository.tipCommit()->id();
    QStringList lParentsBefore = oBeforeRepository.tipCommit()->parents();
    QVERIFY(not sTipBefore.isEmpty());
    QVERIFY(lParentsBefore.count() == 1);

    QVERIFY(createFile(sFilePath, sC2Amended));
    QVERIFY(STAGE(sFilePath) == expectedCode(Aze::CError::eNone));
    QVERIFY(AMEND(sAmendedMessage, sAmendAuthor) == expectedCode(Aze::CError::eNone));

    Aze::CRepository oAmendedRepository(m_sRootPath);
    QVERIFY(oAmendedRepository.ok());
    QString sTipAfter = oAmendedRepository.tipCommit()->id();
    QVERIFY(sTipAfter != sTipBefore);
    QVERIFY(oAmendedRepository.tipCommit()->parents() == lParentsBefore);
    QCOMPARE(oAmendedRepository.tipCommit()->message(), sAmendedMessage);
    QCOMPARE(oAmendedRepository.tipCommit()->author(), sAmendAuthor);
    QVERIFY(readFile(sFilePath, sFileContent));
    QVERIFY(sFileContent == sC2Amended);

    LOG(sResult);
    QVERIFY(sResult.contains(sAmendedMessage));

    QVERIFY(AMEND_MESSAGE_ONLY(sFinalMessage) == expectedCode(Aze::CError::eNone));

    Aze::CRepository oFinalRepository(m_sRootPath);
    QVERIFY(oFinalRepository.ok());
    QVERIFY(oFinalRepository.tipCommit()->id() != sTipAfter);
    QVERIFY(oFinalRepository.tipCommit()->parents() == lParentsBefore);
    QCOMPARE(oFinalRepository.tipCommit()->message(), sFinalMessage);
    QCOMPARE(oFinalRepository.tipCommit()->author(), sAmendAuthor);
}

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Test file deletion functionality.
*/
/***************************************************************************/
void CTestWorkflow::testDelete()
{
    QString sFile1Path = "Files/CommitTest1.txt";
    QString sFile2Path = "Files/CommitTest2.txt";
    QString sDiffContent;
    QString sResult;

    QString sF1("F1\n--");
    QString sF2("F2\n--");
    QString sD12 = Aze::CUtils::fileDiffHeader(sFile2Path, sFile2Path) + "@@ -1,2 +1,1 @@\n-F2\n---\n+\n";
    QString sD23 = Aze::CUtils::fileDiffHeader(sFile1Path, sFile1Path) + "@@ -1,2 +1,1 @@\n-F1\n---\n+\n";

    INIT();

    // C1
    QVERIFY(createFile(sFile1Path, sF1));
    QVERIFY(createFile(sFile2Path, sF2));
    STAGE(sFile1Path);
    STAGE(sFile2Path);
    STATUS(sResult); OUT_INFO(sResult);
    COMMIT("C1");

    // C2
    QVERIFY(deleteFile(sFile2Path));
    STAGE(sFile2Path);
    STATUS(sResult); OUT_INFO(sResult);
    COMMIT("C2");

    DIFF_LAST(sDiffContent);
    QVERIFY(sDiffContent == sD12);

    // C3
    REMOVE(sFile1Path);
    STATUS(sResult); OUT_INFO(sResult);
    COMMIT("C3");

    DIFF_LAST(sDiffContent);
    QVERIFY(sDiffContent == sD23);
}

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Test file move with history preservation.
*/
/***************************************************************************/
void CTestWorkflow::testMove()
{
    QString sSourcePath = "Files/MoveTest.txt";
    QString sTargetPath = "Files/MoveTestRenamed.txt";
    QString sOtherPath = "Files/MoveOther.txt";
    QString sResult, sFileContent;

    QString sContent("M1\n--");

    INIT();

    QVERIFY(createFile(sSourcePath, sContent));
    QVERIFY(STAGE(sSourcePath) == expectedCode(Aze::CError::eNone));
    COMMIT("M1");

    QString sTipBefore;
    QString sObjectBefore;

    {
        Aze::CRepository oBeforeRepository(m_sRootPath);
        QVERIFY(oBeforeRepository.ok());
        sTipBefore = oBeforeRepository.tipCommit()->id();
        QVERIFY(not sTipBefore.isEmpty());
        QVERIFY(oBeforeRepository.tipCommit()->files().contains(sSourcePath));
        sObjectBefore = oBeforeRepository.tipCommit()->files()[sSourcePath].id();
        QVERIFY(not sObjectBefore.isEmpty());
    }

    QVERIFY(MOVE(sSourcePath, sTargetPath) == expectedCode(Aze::CError::eNone));

    QVERIFY(not QFile(sSourcePath).exists());
    QVERIFY(QFile(sTargetPath).exists());
    QVERIFY(readFile(sTargetPath, sFileContent));
    QVERIFY(sFileContent == sContent);

    {
        Aze::CRepository oStagedRepository(m_sRootPath);
        QVERIFY(oStagedRepository.ok());
        QVERIFY(oStagedRepository.stagingCommit()->files().contains(sTargetPath));
        QCOMPARE(oStagedRepository.stagingCommit()->files()[sTargetPath].id(), sObjectBefore);
    }

    COMMIT("M2");

    {
        Aze::CRepository oAfterRepository(m_sRootPath);
        QVERIFY(oAfterRepository.ok());
        QVERIFY(not oAfterRepository.tipCommit()->files().contains(sSourcePath));
        QVERIFY(oAfterRepository.tipCommit()->files().contains(sTargetPath));
        QCOMPARE(oAfterRepository.tipCommit()->files()[sTargetPath].id(), sObjectBefore);
        QVERIFY(oAfterRepository.tipCommit()->fileContent(oAfterRepository.database(), sTargetPath) == sContent.toUtf8());

        QStringList lParents = oAfterRepository.tipCommit()->parents();
        QVERIFY(lParents.count() == 1);
        QCOMPARE(lParents.first(), sTipBefore);

        Aze::CCommit* pParent = Aze::CCommit::fromId(oAfterRepository.database(), sTipBefore, nullptr);
        QVERIFY(pParent != nullptr);
        QVERIFY(pParent->files().contains(sSourcePath));
        QCOMPARE(pParent->files()[sSourcePath].id(), sObjectBefore);
        delete pParent;
    }

    QVERIFY(MOVE("Files/NoSuchFile.txt", sOtherPath) == expectedCode(Aze::CError::eCouldNotMoveFiles));
    QVERIFY(MOVE(sTargetPath, sTargetPath) == expectedCode(Aze::CError::eCouldNotMoveFiles));
    QVERIFY(createFile(sOtherPath, sContent));
    QVERIFY(MOVE(sTargetPath, sOtherPath) == expectedCode(Aze::CError::eCouldNotMoveFiles));
    QVERIFY(readFile(sTargetPath, sFileContent));
    QVERIFY(sFileContent == sContent);
}

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Test revert of working folder files to the tip commit.
*/
/***************************************************************************/
void CTestWorkflow::testRevert()
{
    QString sFilePath = "Files/RevertTest.txt";
    QString sUntrackedPath = "Files/RevertUntracked.txt";
    QString sResult, sFileContent;

    QString sC1("R1\n--");
    QString sC2("R2\n--");
    QString sUntracked("U1\n--");

    INIT();

    QVERIFY(createFile(sFilePath, sC1));
    QVERIFY(STAGE(sFilePath) == expectedCode(Aze::CError::eNone));
    COMMIT("R1");

    QString sTipBefore;

    {
        Aze::CRepository oRepository(m_sRootPath);
        QVERIFY(oRepository.ok());
        sTipBefore = oRepository.tipCommit()->id();
        QVERIFY(not sTipBefore.isEmpty());
    }

    // Reverting without a file name is refused
    QVERIFY(exec({ CConstants::s_sSwitchRevert }) == expectedCode(Aze::CError::eNoFileNameGiven));

    // A modified tracked file goes back to the tip content
    QVERIFY(createFile(sFilePath, sC2));
    QVERIFY(readFile(sFilePath, sFileContent));
    QVERIFY(sFileContent == sC2);
    QVERIFY(REVERT(sFilePath) == expectedCode(Aze::CError::eNone));
    QVERIFY(readFile(sFilePath, sFileContent));
    QVERIFY(sFileContent == sC1);

    // A deleted tracked file is restored from the tip commit
    QVERIFY(deleteFile(sFilePath));
    QVERIFY(not QFile(sFilePath).exists());
    QVERIFY(REVERT(sFilePath) == expectedCode(Aze::CError::eNone));
    QVERIFY(readFile(sFilePath, sFileContent));
    QVERIFY(sFileContent == sC1);

    // An untracked file is kept without --allow-delete
    QVERIFY(createFile(sUntrackedPath, sUntracked));
    QVERIFY(REVERT(sUntrackedPath) == expectedCode(Aze::CError::eNone));
    QVERIFY(readFile(sUntrackedPath, sFileContent));
    QVERIFY(sFileContent == sUntracked);

    // An untracked file is deleted with --allow-delete
    QVERIFY(REVERT_ALLOW_DELETE(sUntrackedPath) == expectedCode(Aze::CError::eNone));
    QVERIFY(not QFile(sUntrackedPath).exists());

    // Revert creates no commit
    {
        Aze::CRepository oRepository(m_sRootPath);
        QVERIFY(oRepository.ok());
        QCOMPARE(oRepository.tipCommit()->id(), sTipBefore);
    }
}

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Test clean-up clearing the stage and reverting all files.
*/
/***************************************************************************/
void CTestWorkflow::testCleanUp()
{
    QString sFilePath = "Files/CleanUpTest.txt";
    QString sLoosePath = "Files/CleanUpLoose.txt";
    QString sResult, sFileContent;

    QString sC1("CU1\n--");
    QString sC2("CU2\n--");
    QString sLoose("LOOSE\n--");

    INIT();

    QVERIFY(createFile(sFilePath, sC1));
    QVERIFY(STAGE(sFilePath) == expectedCode(Aze::CError::eNone));
    COMMIT("CU1");

    QString sTipBefore;

    {
        Aze::CRepository oRepository(m_sRootPath);
        QVERIFY(oRepository.ok());
        sTipBefore = oRepository.tipCommit()->id();
        QVERIFY(not sTipBefore.isEmpty());
    }

    // Dirty working folder with a non-empty stage
    QVERIFY(createFile(sFilePath, sC2));
    QVERIFY(createFile(sLoosePath, sLoose));
    QVERIFY(STAGE(sLoosePath) == expectedCode(Aze::CError::eNone));
    STATUS(sResult);
    QVERIFY(sResult.contains(sFilePath));
    QVERIFY(sResult.contains(sLoosePath));

    QVERIFY(CLEAN_UP() == expectedCode(Aze::CError::eNone));

    // Tracked content is restored, loose files are deleted
    QVERIFY(readFile(sFilePath, sFileContent));
    QVERIFY(sFileContent == sC1);
    QVERIFY(not QFile(sLoosePath).exists());

    // The stage is cleared and the working folder is clean
    {
        Aze::CRepository oRepository(m_sRootPath);
        QVERIFY(oRepository.ok());
        QVERIFY(oRepository.stagingCommit()->files().isEmpty());
        QCOMPARE(oRepository.tipCommit()->id(), sTipBefore);
    }

    STATUS(sResult);
    QVERIFY(not sResult.contains(sFilePath));
    QVERIFY(not sResult.contains(sLoosePath));
}

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Test move-tip moving the current branch tip and updating the working folder.
*/
/***************************************************************************/
void CTestWorkflow::testMoveTip()
{
    QString sFilePath = "Files/MoveTipTest.txt";
    QString sOtherPath = "Files/MoveTipOther.txt";
    QString sResult, sFileContent;

    QString sC1("MT1\n--");
    QString sC2("MT2\n--");
    QString sC3("MT3\n--");

    INIT();

    QVERIFY(createFile(sFilePath, sC1));
    QVERIFY(STAGE(sFilePath) == expectedCode(Aze::CError::eNone));
    COMMIT("MT1");

    QString sId1;
    {
        Aze::CRepository oRepository(m_sRootPath);
        QVERIFY(oRepository.ok());
        sId1 = oRepository.tipCommit()->id();
        QVERIFY(not sId1.isEmpty());
    }

    QVERIFY(createFile(sFilePath, sC2));
    QVERIFY(STAGE(sFilePath) == expectedCode(Aze::CError::eNone));
    COMMIT("MT2");

    QString sId2;
    {
        Aze::CRepository oRepository(m_sRootPath);
        QVERIFY(oRepository.ok());
        sId2 = oRepository.tipCommit()->id();
        QVERIFY(not sId2.isEmpty());
    }

    QVERIFY(createFile(sOtherPath, sC3));
    QVERIFY(STAGE(sOtherPath) == expectedCode(Aze::CError::eNone));
    COMMIT("MT3");

    QString sId3;
    {
        Aze::CRepository oRepository(m_sRootPath);
        QVERIFY(oRepository.ok());
        sId3 = oRepository.tipCommit()->id();
        QVERIFY(not sId3.isEmpty());
    }

    QVERIFY(MOVE_TIP(sId1) == expectedCode(Aze::CError::eNone));

    {
        Aze::CRepository oRepository(m_sRootPath);
        QVERIFY(oRepository.ok());
        QCOMPARE(oRepository.tipCommit()->id(), sId1);
    }

    QVERIFY(readFile(sFilePath, sFileContent));
    QVERIFY(sFileContent == sC1);
    QVERIFY(not QFile(m_sFilesFolderPath + "/MoveTipOther.txt").exists());

    QVERIFY(MOVE_TIP(sId3) == expectedCode(Aze::CError::eNone));

    {
        Aze::CRepository oRepository(m_sRootPath);
        QVERIFY(oRepository.ok());
        QCOMPARE(oRepository.tipCommit()->id(), sId3);
    }

    QVERIFY(readFile(sFilePath, sFileContent));
    QVERIFY(sFileContent == sC2);
    QVERIFY(readFile(sOtherPath, sFileContent));
    QVERIFY(sFileContent == sC3);

    QVERIFY(MOVE_TIP("deadbeef") == expectedCode(Aze::CError::eUnknownCommit));

    QVERIFY(createFile(sFilePath, "dirty\n--"));
    QVERIFY(STAGE(sFilePath) == expectedCode(Aze::CError::eNone));
    QVERIFY(MOVE_TIP(sId2) == expectedCode(Aze::CError::eStageNotEmpty));
}

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Test ignore rules read from the working folder .aze-ignore file.
*/
/***************************************************************************/
void CTestWorkflow::testIgnoreRules()
{
    QString sTracked = "Files/Tracked.txt";
    QString sLoose = "Files/Loose.txt";
    QString sLog = "Files/debug.log";
    QString sNestedLog = "Files/OtherFiles/trace.log";
    QString sKeptLog = "Files/keep.log";
    QString sBuildOutput = "Files/build/output.o";
    QString sTempCache = "Files/Temp/cache.bin";
    QString sTempKept = "Files/Temp/keep.txt";
    QString sHidden = ".env";
    QString sResult;

    QString sRules =
            "# ignore build artifacts and logs\n"
            "*.log\n"
            "build/\n"
            "Files/Temp/\n"
            "!Files/keep.log\n"
            "!Files/Temp/keep.txt\n"
            ".env\n";

    INIT();
    QVERIFY(QDir().mkpath("Files/build"));
    QVERIFY(QDir().mkpath("Files/Temp"));
    QVERIFY(createFile(sTracked, "tracked"));
    STAGE(sTracked);
    COMMIT("IR1");

    QVERIFY(createFile(Aze::CIgnoreRules::s_sFileName, sRules));
    QVERIFY(createFile(sLoose, "loose"));
    QVERIFY(createFile(sLog, "debug"));
    QVERIFY(createFile(sNestedLog, "trace"));
    QVERIFY(createFile(sKeptLog, "kept"));
    QVERIFY(createFile(sBuildOutput, "object"));
    QVERIFY(createFile(sTempCache, "cache"));
    QVERIFY(createFile(sTempKept, "kept"));
    QVERIFY(createFile(sHidden, "secret"));

    STATUS(sResult);
    QVERIFY(sResult.contains("All files are clean"));
    QVERIFY(not sResult.contains("!"));
    QVERIFY(not sResult.contains(sLog));
    QVERIFY(not sResult.contains(sNestedLog));
    QVERIFY(not sResult.contains(sBuildOutput));
    QVERIFY(not sResult.contains(sTempCache));
    QVERIFY(not sResult.contains(sHidden));

    STATUS_WITH_FILTER(sResult, QString("--%1").arg(CConstants::s_sSwitchAll));
    QVERIFY(sResult.contains("~ " + sLoose));
    QVERIFY(sResult.contains("~ " + sKeptLog));
    QVERIFY(sResult.contains("~ " + sTempKept));
    QVERIFY(sResult.contains("  " + sTracked));
    QVERIFY(sResult.contains("! " + sLog));
    QVERIFY(sResult.contains("! " + sNestedLog));
    QVERIFY(sResult.contains("! " + sBuildOutput));
    QVERIFY(sResult.contains("! " + sTempCache));
    QVERIFY(sResult.contains("! " + sHidden));

    STATUS_WITH_FILTER(sResult, QString("--%1").arg(CConstants::s_sSwitchIgnored));
    QVERIFY(sResult.contains("! " + sLog));
    QVERIFY(sResult.contains("! " + sNestedLog));
    QVERIFY(sResult.contains("! " + sBuildOutput));
    QVERIFY(sResult.contains("! " + sTempCache));
    QVERIFY(sResult.contains("! " + sHidden));
    QVERIFY(not sResult.contains(sKeptLog));
    QVERIFY(not sResult.contains(sTempKept));
    QVERIFY(not sResult.contains(sLoose));
    QVERIFY(not sResult.contains(Aze::CIgnoreRules::s_sFileName));

    STATUS_WITH_FILTER(sResult, sLog);
    QCOMPARE(sResult, QString("Status of working directory files, on branch trunk:\n! %1\n").arg(sLog));

    {
        Aze::CRepository oRepository(m_sRootPath);
        QVERIFY(oRepository.ok());
        QVERIFY(not oRepository.diffWorkingDirectory().contains(sLog));
        QVERIFY(not oRepository.diffWorkingDirectory().contains(sBuildOutput));
        QVERIFY(not oRepository.diffWorkingDirectory().contains(sHidden));
    }

    QVERIFY(CLEAN_UP() == expectedCode(Aze::CError::eNone));
    QVERIFY(not QFile(sLoose).exists());
    QVERIFY(QFile(sLog).exists());
    QVERIFY(QFile(sBuildOutput).exists());
    QVERIFY(QFile(sHidden).exists());

    // Explicit staging overrides ignore rules, and tracked files stay visible
    QVERIFY(STAGE(sLog) == expectedCode(Aze::CError::eNone));
    COMMIT("IR2");
    STATUS_WITH_FILTER(sResult, QString("--%1").arg(CConstants::s_sSwitchIgnored));
    QVERIFY(not sResult.contains(sLog));
    STATUS_WITH_FILTER(sResult, QString("--%1").arg(CConstants::s_sSwitchClean));
    QVERIFY(sResult.contains("  " + sLog));

    // Editing .aze-ignore refreshes the cached status on the same repository
    {
        Aze::CRepository oRepository(m_sRootPath);
        QVERIFY(oRepository.ok());
        QCOMPARE(oRepository.checkStatus({}), Aze::CEnums::eClean);
        bool bIgnoredBefore = false;
        for (const Aze::CFile& tFile : oRepository.fileStatus({}))
            if (tFile.relativeName() == sBuildOutput && tFile.status() == Aze::CEnums::eIgnored)
                bIgnoredBefore = true;
        QVERIFY(bIgnoredBefore);

        QVERIFY(createFile(Aze::CIgnoreRules::s_sFileName, "*.log\n"));
        QCOMPARE(oRepository.checkStatus({}), Aze::CEnums::eClean);
        for (const Aze::CFile& tFile : oRepository.fileStatus({}))
            QVERIFY(not (tFile.relativeName() == sBuildOutput && tFile.status() == Aze::CEnums::eIgnored));
    }
}

//-------------------------------------------------------------------------------------------------
