
// Qt
#include <QDir>

// AzeLib
#include "CError.h"
#include "CRepository.h"
#include "CUtils.h"
#include "commands/CDiffCommand.h"

// Application
#include "../common/CConstants.h"
#include "CTestDiffPatch.h"
#include "CTestMacros.h"

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Constructor.
* \param sArgument0 Binary path, forwarded to the fixture.
*/
/***************************************************************************/
CTestDiffPatch::CTestDiffPatch(const QString& sArgument0)
    : CTestFixture(sArgument0)
{
}

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Tests patch functionality.
*/
/***************************************************************************/
void CTestDiffPatch::testPatch()
{
    QString sFile1Path = "Files/PatchTest1.txt";
    QString sFile2Path = "Files/PatchTest2.txt";
    QString sPatchPath = "Files/Patch.txt";
    QString sFileContent;
    QString sDiffPath = "Files/Diff.txt";
    QString sDiffContent;
    QString sResult;

    QString sC1("L1\nL2\nL3\nL4\n--");
    QString sC2("L2\nL3\nL4\nL5\n--");
    QString sC3("L6\nL7\nL8\nL9\nL3\nL4\n--");

    INIT();

    // C1
    QVERIFY(createFile(sFile1Path, sC1));
    QVERIFY(createFile(sFile2Path, sC1));
    STAGE(sFile1Path);
    STAGE(sFile2Path);
    STATUS(sResult); OUT_INFO(sResult);
    COMMIT("C1");

    // C2
    QVERIFY(createFile(sFile1Path, sC2));
    QVERIFY(createFile(sFile2Path, sC2));
    STAGE(sFile1Path);
    STAGE(sFile2Path);
    STATUS(sResult); OUT_INFO(sResult);
    COMMIT("C2");

    DIFF_LAST(sDiffContent);
    QVERIFY(createFile(sPatchPath, sDiffContent));

    QVERIFY(createFile(sFile1Path, sC1));
    QVERIFY(createFile(sFile2Path, sC1));
    PATCH(sResult, sPatchPath);
    QVERIFY(sResult == expectedCode(Aze::CError::eNone));

    QVERIFY(readFile(sFile1Path, sFileContent));
    QVERIFY(sFileContent == sC2);
    QVERIFY(readFile(sFile2Path, sFileContent));
    QVERIFY(sFileContent == sC2);

    QVERIFY(createFile(sFile1Path, sC3));
    PATCH(sResult, sPatchPath);
    QVERIFY(sResult != expectedCode(Aze::CError::eNone));
}

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Tests diff variants (no argument, one id, file name).
*/
/***************************************************************************/
void CTestDiffPatch::testDiff()
{
    QString sFile1Path = "Files/DiffTest1.txt";
    QString sFile2Path = "Files/DiffTest2.txt";
    QString sDiffNoArg;
    QString sDiffTip;
    QString sDiffTipPrev;
    QString sDiffFile1;
    QString sDiffFile2;

    QString sL1("L1\n--");
    QString sL2("L2\n--");
    QString sL3("L3\n--");
    QString sM1("M1\n--");
    QString sM2("M2\n--");

    QString sExpFile1 = Aze::CUtils::fileDiffHeader(sFile1Path, sFile1Path) + "@@ -1,2 +1,2 @@\n-L2\n+L3\n --\n";
    QString sExpFile2 = Aze::CUtils::fileDiffHeader(sFile2Path, sFile2Path) + "@@ -1,2 +1,2 @@\n-M1\n+M2\n --\n";
    QString sExpNoArg = sExpFile1 + sExpFile2;
    QString sExpTipPrevFile1 = Aze::CUtils::fileDiffHeader(sFile1Path, sFile1Path) + "@@ -1,2 +1,2 @@\n-L1\n+L3\n --\n";
    QString sExpTipPrev = sExpTipPrevFile1 + sExpFile2;

    INIT();

    // C1
    QVERIFY(createFile(sFile1Path, sL1));
    QVERIFY(createFile(sFile2Path, sM1));
    STAGE(sFile1Path);
    STAGE(sFile2Path);
    COMMIT("D1");

    // C2 : only first file changes
    QVERIFY(createFile(sFile1Path, sL2));
    STAGE(sFile1Path);
    COMMIT("D2");

    // Clean working folder : every diff variant is empty
    QVERIFY(exec({ CConstants::s_sSwitchDiff }) == expectedCode(Aze::CError::eNone));
    QVERIFY(exec({ CConstants::s_sSwitchDiff, "tip" }) == expectedCode(Aze::CError::eNone));
    QVERIFY(exec({ CConstants::s_sSwitchDiff, sFile1Path }) == expectedCode(Aze::CError::eNone));

    // Dirty working folder, without staging
    QVERIFY(createFile(sFile1Path, sL3));
    QVERIFY(createFile(sFile2Path, sM2));

    // No argument : tip against working folder
    sDiffNoArg = exec({ CConstants::s_sSwitchDiff });
    QVERIFY(sDiffNoArg == sExpNoArg);

    // One commit id : that commit against working folder
    sDiffTip = exec({ CConstants::s_sSwitchDiff, "tip" });
    QVERIFY(sDiffTip == sExpNoArg);

    sDiffTipPrev = exec({ CConstants::s_sSwitchDiff, "tip~1" });
    QVERIFY(sDiffTipPrev == sExpTipPrev);

    // One file name : tip version against working folder version of that file
    sDiffFile1 = exec({ CConstants::s_sSwitchDiff, sFile1Path });
    QVERIFY(sDiffFile1 == sExpFile1);

    sDiffFile2 = exec({ CConstants::s_sSwitchDiff, sFile2Path });
    QVERIFY(sDiffFile2 == sExpFile2);
}

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Tests staged, unstaged and worktree revision notation.
*/
/***************************************************************************/
void CTestDiffPatch::testWorkingRevisions()
{
    QString sFileA = "Files/RevA.txt";
    QString sFileB = "Files/RevB.txt";
    QString sFileC = "Files/RevC.txt";
    QString sFileD = "Files/RevD.txt";
    QString sFileE = "Files/RevE.txt";

    QString sA1("A1\n--");
    QString sA2("A2\n--");
    QString sB1("B1\n--");
    QString sB2("B2\n--");
    QString sC1("C1\n--");
    QString sD1("D1\n--");
    QString sE1("E1\n--");

    QString sExpA = Aze::CUtils::fileDiffHeader(sFileA, sFileA) + "@@ -1,2 +1,2 @@\n-A1\n+A2\n --\n";
    QString sExpAReverse = Aze::CUtils::fileDiffHeader(sFileA, sFileA) + "@@ -1,2 +1,2 @@\n-A2\n+A1\n --\n";
    QString sExpB = Aze::CUtils::fileDiffHeader(sFileB, sFileB) + "@@ -1,2 +1,2 @@\n-B1\n+B2\n --\n";
    QString sExpCDeleted = Aze::CUtils::fileDiffHeader(sFileC, sFileC) + "@@ -1,2 +1,1 @@\n-C1\n---\n+\n";
    QString sExpCAdded = Aze::CUtils::fileDiffHeader(sFileC, sFileC) + "@@ -1,1 +1,2 @@\n-\n+C1\n+--\n";
    QString sExpDAdded = Aze::CUtils::fileDiffHeader(sFileD, sFileD) + "@@ -1,1 +1,2 @@\n-\n+D1\n+--\n";
    QString sExpDRemoved = Aze::CUtils::fileDiffHeader(sFileD, sFileD) + "@@ -1,2 +1,1 @@\n-D1\n---\n+\n";
    QString sExpEAdded = Aze::CUtils::fileDiffHeader(sFileE, sFileE) + "@@ -1,1 +1,2 @@\n-\n+E1\n+--\n";

    QString sStagedOnly = sExpA + sExpDAdded + sExpCDeleted;
    QString sUnstagedOnly = sExpB + sExpEAdded;
    QString sFullTree = sExpA + sExpB + sExpDAdded + sExpEAdded + sExpCDeleted;
    QString sStagedAgainstUnstaged = sExpAReverse + sExpB + sExpCAdded + sExpEAdded + sExpDRemoved;

    INIT();

    QVERIFY(createFile(sFileA, sA1));
    QVERIFY(createFile(sFileB, sB1));
    QVERIFY(createFile(sFileC, sC1));
    STAGE(sFileA, sFileB, sFileC);
    COMMIT("R1");

    // Clean working folder: all three targets match the tip
    QVERIFY(exec({ CConstants::s_sSwitchDiff, "tip staged" }) == expectedCode(Aze::CError::eNone));
    QVERIFY(exec({ CConstants::s_sSwitchDiff, "tip unstaged" }) == expectedCode(Aze::CError::eNone));
    QVERIFY(exec({ CConstants::s_sSwitchDiff, "tip worktree" }) == expectedCode(Aze::CError::eNone));

    // Staged: modification, addition and deletion
    QVERIFY(createFile(sFileA, sA2));
    STAGE(sFileA);
    QVERIFY(createFile(sFileD, sD1));
    STAGE(sFileD);
    QVERIFY(deleteFile(sFileC));
    STAGE(sFileC);

    // Non-staged: modification and addition
    QVERIFY(createFile(sFileB, sB2));
    QVERIFY(createFile(sFileE, sE1));

    QVERIFY(exec({ CConstants::s_sSwitchDiff, "tip staged" }) == sStagedOnly);
    QVERIFY(exec({ CConstants::s_sSwitchDiff, "tip unstaged" }) == sUnstagedOnly);
    QVERIFY(exec({ CConstants::s_sSwitchDiff, "tip worktree" }) == sFullTree);
    QVERIFY(exec({ CConstants::s_sSwitchDiff }) == sFullTree);
    QVERIFY(exec({ CConstants::s_sSwitchDiff, "tip" }) == sFullTree);
    QVERIFY(exec({ CConstants::s_sSwitchDiff, "staged worktree" }) == sUnstagedOnly);
    QVERIFY(exec({ CConstants::s_sSwitchDiff, "staged unstaged" }) == sStagedAgainstUnstaged);
    QVERIFY(exec({ CConstants::s_sSwitchDiff, "unstaged" }) == sStagedOnly);
    QVERIFY(exec({ CConstants::s_sSwitchDiff, "worktree" }) == expectedCode(Aze::CError::eNone));

    // AzeLib resolves every revision through the same notation
    Aze::CRepository oRepository(m_sRootPath, nullptr, true);
    QString sResult;
    QCOMPARE(Aze::CDiffCommand(&oRepository, "staged", "tip", &sResult).execute(), Aze::CError::eNone);
    QVERIFY(sResult == sExpAReverse + sExpCAdded + sExpDRemoved);

    const QStringList lInvalidRevisions = { "staged~1", "unstaged~1", "worktree~1", "tip~abc", "tip~1~2", "~1" };

    for (const QString& sRevision : lInvalidRevisions)
    {
        QCOMPARE(Aze::CDiffCommand(&oRepository, sRevision, "tip", &sResult).execute(), Aze::CError::eInvalidRevision);
    }

    QCOMPARE(Aze::CDiffCommand(&oRepository, "tip", "no-such-revision", &sResult).execute(), Aze::CError::eUnknownCommit);
}

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Tests show variants (commit id, file object id, unknown id).
*/
/***************************************************************************/
void CTestDiffPatch::testShow()
{
    QString sFilePath = "Files/ShowTest.txt";
    QString sContent("S1\n--");
    QString sMessage("ShowMessage");

    INIT();

    QVERIFY(createFile(sFilePath, sContent));
    QVERIFY(STAGE(sFilePath) == expectedCode(Aze::CError::eNone));
    COMMIT(sMessage);

    QString sTipId;
    QString sObjectId;

    {
        Aze::CRepository oRepository(m_sRootPath);
        QVERIFY(oRepository.ok());
        sTipId = oRepository.tipCommit()->id();
        QVERIFY(not sTipId.isEmpty());
        QVERIFY(oRepository.tipCommit()->files().contains(sFilePath));
        sObjectId = oRepository.tipCommit()->files()[sFilePath].id();
        QVERIFY(not sObjectId.isEmpty());
    }

    // Commit identifier dumps the stored commit document
    QString sCommitDump = exec({ CConstants::s_sSwitchDump, sTipId });
    QVERIFY(sCommitDump.contains(sMessage));
    QVERIFY(sCommitDump.contains(m_sAuthor));
    QVERIFY(sCommitDump.contains(sFilePath));
    QVERIFY(sCommitDump.contains(sObjectId));

    // File object identifier dumps the stored file content
    QString sObjectDump = exec({ CConstants::s_sSwitchDump, sObjectId });
    QVERIFY(sObjectDump == sContent);

    // Several identifiers are concatenated in order
    QString sBothDump = exec({ CConstants::s_sSwitchDump, sTipId, sObjectId });
    QVERIFY(sBothDump == sCommitDump + sObjectDump);

    // Unknown identifier yields empty output
    QVERIFY(exec({ CConstants::s_sSwitchDump, "no-such-id" }) == expectedCode(Aze::CError::eNone));
}

//-------------------------------------------------------------------------------------------------
