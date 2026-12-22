
// Qt
#include <QDir>
#include <QFile>
#include <QRegularExpression>

// AzeLib
#include "CRepository.h"
#include "CUtils.h"

// Application
#include "CTestMerge.h"
#include "CTestMacros.h"

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Constructor.
* \param sArgument0 Binary path, forwarded to the fixture.
*/
/***************************************************************************/
CTestMerge::CTestMerge(const QString& sArgument0)
    : CTestFixture(sArgument0)
{
}

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Tests merge functionality.
*/
/***************************************************************************/
void CTestMerge::testMerge()
{
    QString sFile1Path = "Files/MergeTest.txt";
    QString sFile1Content;
    QString sDiffPath = "Files/Diff.txt";
    QString sDiffContent;
    QString sResult;

    QString sCA1("CA1\n--");
    QString sCA2("CA1\nCA2\n--");
    QString sCA3("CA1\nCA2\nCA3\n--");

    QString sCA1Stash("CA1\nzz\n--");

    QString sCB1("CA1\nCA2\n--\nCB1\n--");
    QString sCB2("CA1\nCA2\n--\nCB1\nCB2\n--");
    QString sCB3("CA1\nCA2\n--\nCB1\nCB2\nCB3\n--");
    QString sCB4("CA1\nCA2\n--\nCB1\nCB2\nCB3\nCB4\n--");
    QString sCB5("CA1\nCA2\n--\nCB1\nCB2\nCB3\nCB4\nCB5\n--");
    QString sCB6("CA1\nCA2\n--\nCB1\nCB2\nCB3\nCB4\nCB5\nCB6\n--");
    QString sCB8("CA1\nCA2\nCA3\n--\nCX1\nCX2\nCB3\nCB4\nCB5\nCB6\n--\nCY1\nCY2\nCC3\nCC4");

    QString sCC1("CA1\nCA2\n--\nCB1\nCB2\nCB3\n--\nCC1");
    QString sCC2("CA1\nCA2\n--\nCB1\nCB2\nCB3\n--\nCC1\nCC2");
    QString sCC3("CA1\nCA2\n--\nCB1\nCB2\nCB3\n--\nCC1\nCC2\nCC3");
    QString sCC5("CA1\nCA2\nCA3\n--\nCB1\nCB2\nCB3\nCB4\nCB5\n--\nCC1\nCC2\nCC3\nCC4");
    QString sCC6("CA1\nCA2\nCA3\n--\nCZ1\nCZ2\nCB3\nCB4\nCB5\n--\nCZ1\nCZ2\nCC3\nCC4");

    QString sMA4("CA1\nCA2\nCA3\n--\nCB1\nCB2\nCB3\n--");
    QString sMA5("CA1\nCA2\nCA3\n--\nCB1\nCB2\nCB3\n--\nCC1\nCC2");
    QString sMA6("CA1\nCA2\nCA3\n--\nCB1\nCB2\nCB3\nCB4\nCB5\n--\nCC1\nCC2");
    QString sMA7("CA1\nCA2\nCA3\n--\nCB1\nCB2\nCB3\nCB4\nCB5\nCB6\n--\nCC1\nCC2");
    QString sMA8("CA1\nCA2\nCA3\n--\nCB1\nCB2\nCB3\nCB4\nCB5\nCB6\n--\nCC1\nCC2\nCC3\nCC4");

    QString sMB7("CA1\nCA2\nCA3\n--\nCB1\nCB2\nCB3\nCB4\nCB5\nCB6\n--\nCC1\nCC2\nCC3\nCC4");
    QString sMB9("CA1\nCA2\nCA3\n--\n<<<<<<< [0-9a-f]+ CC6\nCZ1\nCZ2\n|||||||\nCX1\nCX2\n>>>>>>> [0-9a-f]+ CB8\nCB3\nCB4\nCB5\nCB6\n--\n<<<<<<< [0-9a-f]+ CC6\nCZ1\nCZ2\n|||||||\nCY1\nCY2\n>>>>>>> [0-9a-f]+ CB8\nCC3\nCC4");

    QString sMC4("CA1\nCA2\nCA3\n--\nCB1\nCB2\nCB3\nCB4\nCB5\n--\nCC1\nCC2\nCC3");

    QString sDA2 = Aze::CUtils::fileDiffHeader(sFile1Path, sFile1Path) + "@@ -1,2 +1,3 @@\n CA1\n+CA2\n --\n";

    INIT();

    // Branch A
    CREATE_BRANCH("A");
    SWITCH_TO_BRANCH("A");

    // CA1
    QVERIFY(createFile(sFile1Path, sCA1));
    STAGE(sFile1Path);
    STATUS(sResult); OUT_INFO(sResult);
    COMMIT("CA1");

    // Stash
    QVERIFY(createFile(sFile1Path, sCA1Stash));

    SAVE_STASH();
    QVERIFY(readFile(sFile1Path, sFile1Content));
    QVERIFY(sFile1Content == sCA1);

    POP_STASH();
    QVERIFY(readFile(sFile1Path, sFile1Content));
    QVERIFY(sFile1Content == sCA1Stash);

    QVERIFY(createFile(sFile1Path, sCA1));

    // CA2
    QVERIFY(createFile(sFile1Path, sCA2));
    STAGE(sFile1Path);
    STATUS(sResult); OUT_INFO(sResult);
    COMMIT("CA2");

    DIFF_LAST(sDiffContent);
    QVERIFY(sDiffContent == sDA2);

    // Create branch B
    CREATE_BRANCH("B");

    // CA3
    QVERIFY(createFile(sFile1Path, sCA3));
    STAGE(sFile1Path);
    STATUS(sResult); OUT_INFO(sResult);
    COMMIT("CA3");

    // Switch to branch B
    SWITCH_TO_BRANCH("B");

    // CB1
    QVERIFY(createFile(sFile1Path, sCB1));
    STAGE(sFile1Path);
    STATUS(sResult); OUT_INFO(sResult);
    COMMIT("CB1");

    // CB2
    QVERIFY(createFile(sFile1Path, sCB2));
    STAGE(sFile1Path);
    STATUS(sResult); OUT_INFO(sResult);
    COMMIT("CB2");

    // CB3
    QVERIFY(createFile(sFile1Path, sCB3));
    STAGE(sFile1Path);
    STATUS(sResult); OUT_INFO(sResult);
    COMMIT("CB3");

    // Create branch C
    CREATE_BRANCH("C");

    // Switch to branch C
    SWITCH_TO_BRANCH("C");

    // CC1
    QVERIFY(createFile(sFile1Path, sCC1));
    STAGE(sFile1Path);
    STATUS(sResult); OUT_INFO(sResult);
    COMMIT("CC1");

    // CC2
    QVERIFY(createFile(sFile1Path, sCC2));
    STAGE(sFile1Path);
    STATUS(sResult); OUT_INFO(sResult);
    COMMIT("CC2");

    // Switch to branch A
    SWITCH_TO_BRANCH("A");

    // Merge B on A
    MERGE_BRANCH(sResult, "B");
    QVERIFY(sResult == expectedCode(Aze::CError::eNone));
    COMMIT("MA4");

    // Check merged file contents
    QVERIFY(readFile(sFile1Path, sFile1Content));
    QVERIFY(sFile1Content == sMA4);

    // Merge C on A
    MERGE_BRANCH(sResult, "C");
    QVERIFY(sResult == expectedCode(Aze::CError::eNone));
    COMMIT("MA5");

    // Check merged file contents
    QVERIFY(readFile(sFile1Path, sFile1Content));
    QVERIFY(sFile1Content == sMA5);

    // Switch to branch B
    SWITCH_TO_BRANCH("B");

    // CB4
    QVERIFY(createFile(sFile1Path, sCB4));
    STAGE(sFile1Path);
    STATUS(sResult); OUT_INFO(sResult);
    COMMIT("CB4");

    // CB5
    QVERIFY(createFile(sFile1Path, sCB5));
    STAGE(sFile1Path);
    STATUS(sResult); OUT_INFO(sResult);
    COMMIT("CB5");

    // Switch to branch C
    SWITCH_TO_BRANCH("C");

    // CC3
    QVERIFY(createFile(sFile1Path, sCC3));
    STAGE(sFile1Path);
    STATUS(sResult); OUT_INFO(sResult);
    COMMIT("CC3");

    // Switch to branch A
    SWITCH_TO_BRANCH("A");

    // Merge B on A
    MERGE_BRANCH(sResult, "B");
    QVERIFY(sResult == expectedCode(Aze::CError::eNone));
    COMMIT("MA6");

    // Check merged file contents
    QVERIFY(readFile(sFile1Path, sFile1Content));
    QVERIFY(sFile1Content == sMA6);

    // Switch to branch C
    SWITCH_TO_BRANCH("C");

    // Merge A on C
    MERGE_BRANCH(sResult, "A");
    QVERIFY(sResult == expectedCode(Aze::CError::eNone));
    COMMIT("MC4");

    // Check merged file contents
    QVERIFY(readFile(sFile1Path, sFile1Content));
    QVERIFY(sFile1Content == sMC4);

    // CC5
    QVERIFY(createFile(sFile1Path, sCC5));
    STAGE(sFile1Path);
    STATUS(sResult); OUT_INFO(sResult);
    COMMIT("CC5");

    // Switch to branch B
    SWITCH_TO_BRANCH("B");

    // CB6
    QVERIFY(createFile(sFile1Path, sCB6));
    STAGE(sFile1Path);
    STATUS(sResult); OUT_INFO(sResult);
    COMMIT("CB6");

    // Switch to branch A
    SWITCH_TO_BRANCH("A");

    // Merge B on A
    MERGE_BRANCH(sResult, "B");
    QVERIFY(sResult == expectedCode(Aze::CError::eNone));
    COMMIT("MA7");

    // Check merged file contents
    QVERIFY(readFile(sFile1Path, sFile1Content));
    QVERIFY(sFile1Content == sMA7);

    // Merge C on A
    MERGE_BRANCH(sResult, "C");
    QVERIFY(sResult == expectedCode(Aze::CError::eNone));
    COMMIT("MA8");

    // Check merged file contents
    QVERIFY(readFile(sFile1Path, sFile1Content));
    QVERIFY(sFile1Content == sMA8);

    // Switch to branch B
    SWITCH_TO_BRANCH("B");

    // Merge A on B
    MERGE_BRANCH(sResult, "A");
    QVERIFY(sResult == expectedCode(Aze::CError::eNone));
    COMMIT("MB7");

    // Check merged file contents
    QVERIFY(readFile(sFile1Path, sFile1Content));
    QVERIFY(sFile1Content == sMB7);

    // CB8
    QVERIFY(createFile(sFile1Path, sCB8));
    STAGE(sFile1Path);
    STATUS(sResult); OUT_INFO(sResult);
    COMMIT("CB8");

    // Switch to branch C
    SWITCH_TO_BRANCH("C");

    // CC6
    QVERIFY(createFile(sFile1Path, sCC6));
    STAGE(sFile1Path);
    STATUS(sResult); OUT_INFO(sResult);
    COMMIT("CC6");

    // Switch to branch B
    SWITCH_TO_BRANCH("B");

    // Merge C on B : conflict
    MERGE_BRANCH(sResult, "C");
    QVERIFY(sResult == expectedCode(Aze::CError::eMergeHasConflicts));

    // Check merged file contents
    QVERIFY(readFile(sFile1Path, sFile1Content));
    QVERIFY(QRegularExpression(sMB9).match(sFile1Content).hasMatch());

    // Log
    LOG(sResult);
    OUT_INFO(sResult);
}

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Tests merge error paths and conflict resolution.
*/
/***************************************************************************/
void CTestMerge::testMergeErrorsAndResolution()
{
    QString sFile1Path = "Files/MergeExt1.txt";
    QString sFile2Path = "Files/MergeExt2.txt";
    QString sFileContent;
    QString sResult;
    QString sTrunkTipId;
    QString sSideTipId;

    QString sBase1("base1\n");
    QString sBase2("base2\n");
    QString sTrunk1("base1\ntrunk1\n");
    QString sSide1("base2\nside1\n");
    QString sTrunk2("base2\nside1\ntrunk2\n");
    QString sSide2("base2\nside1\nside2\n");
    QString sResolved("base2\nside1\nresolved\n");

    INIT();

    // C1
    QVERIFY(createFile(sFile1Path, sBase1));
    QVERIFY(createFile(sFile2Path, sBase2));
    STAGE(sFile1Path);
    STAGE(sFile2Path);
    COMMIT("C1");

    // Merge branch with self is refused with a distinct code
    MERGE_BRANCH(sResult, "trunk");
    QVERIFY(sResult == expectedCode(Aze::CError::eCannotMergeSelf));
    QVERIFY(Aze::CError::eCannotMergeSelf != Aze::CError::eCouldNotMerge);

    // Merge unknown branch is refused with a distinct code
    MERGE_BRANCH(sResult, "no-such-branch");
    QVERIFY(sResult == expectedCode(Aze::CError::eUnknownBranch));
    QVERIFY(Aze::CError::eUnknownBranch != Aze::CError::eCouldNotMerge);

    // Merge with a non empty stage is refused without touching merge parents
    QVERIFY(createFile(sFile1Path, sTrunk1));
    STAGE(sFile1Path);
    MERGE_BRANCH(sResult, "no-such-branch");
    QVERIFY(sResult == expectedCode(Aze::CError::eStageNotEmpty));
    QVERIFY(Aze::CError::eStageNotEmpty != Aze::CError::eCouldNotMerge);
    UNSTAGE(sFile1Path);
    QVERIFY(createFile(sFile1Path, sBase1));

    // S1 : side branch changes second file only
    CREATE_BRANCH("side");
    SWITCH_TO_BRANCH("side");
    QVERIFY(createFile(sFile2Path, sSide1));
    STAGE(sFile2Path);
    COMMIT("S1");

    // Merge with dirty working directory is refused with a distinct code
    SWITCH_TO_BRANCH("trunk");
    QVERIFY(createFile(sFile1Path, sTrunk1));
    MERGE_BRANCH(sResult, "side");
    QVERIFY(sResult == expectedCode(Aze::CError::eDirtyWorkingFolder));
    QVERIFY(Aze::CError::eDirtyWorkingFolder != Aze::CError::eCouldNotMerge);
    QVERIFY(createFile(sFile1Path, sBase1));

    // T1 : trunk changes first file only, merge stays clean on both files
    QVERIFY(createFile(sFile1Path, sTrunk1));
    STAGE(sFile1Path);
    COMMIT("T1");

    MERGE_BRANCH(sResult, "side");
    QVERIFY(sResult == expectedCode(Aze::CError::eNone));
    COMMIT("M2");

    QVERIFY(readFile(sFile1Path, sFileContent));
    QVERIFY(sFileContent == sTrunk1);
    QVERIFY(readFile(sFile2Path, sFileContent));
    QVERIFY(sFileContent == sSide1);

    // Graph shows a fork below the merge commit, proving two parents
    LOG_GRAPH(sResult);
    QVERIFY(sResult.contains("\\  "));

    // T2 and S2 change the second file in diverging ways
    QVERIFY(createFile(sFile2Path, sTrunk2));
    STAGE(sFile2Path);
    COMMIT("T2");

    {
        Aze::CRepository oTrunkRepository(m_sRootPath);
        QVERIFY(oTrunkRepository.ok());
        sTrunkTipId = oTrunkRepository.tipCommit()->id();
        QVERIFY(not sTrunkTipId.isEmpty());
    }

    SWITCH_TO_BRANCH("side");
    QVERIFY(createFile(sFile2Path, sSide2));
    STAGE(sFile2Path);
    COMMIT("S2");

    {
        Aze::CRepository oSideRepository(m_sRootPath);
        QVERIFY(oSideRepository.ok());
        sSideTipId = oSideRepository.tipCommit()->id();
        QVERIFY(not sSideTipId.isEmpty());
        QVERIFY(sSideTipId != sTrunkTipId);
    }

    // Merge reports conflicts, clean file is merged, conflicting file is marked
    SWITCH_TO_BRANCH("trunk");
    MERGE_BRANCH(sResult, "side");
    QVERIFY(sResult == expectedCode(Aze::CError::eMergeHasConflicts));

    QVERIFY(readFile(sFile1Path, sFileContent));
    QVERIFY(sFileContent == sTrunk1);

    QVERIFY(readFile(sFile2Path, sFileContent));
    QVERIFY(sFileContent.contains("<<<<<<<"));
    QVERIFY(sFileContent.contains("|||||||"));
    QVERIFY(sFileContent.contains(">>>>>>>"));
    QVERIFY(sFileContent.contains("trunk2"));
    QVERIFY(sFileContent.contains("side2"));

    // Resolve conflict then commit
    QVERIFY(createFile(sFile2Path, sResolved));
    STAGE(sFile2Path);
    COMMIT("R1");

    QVERIFY(readFile(sFile2Path, sFileContent));
    QVERIFY(sFileContent == sResolved);

    // Resolution commit keeps both parents, proving a true merge
    {
        Aze::CRepository oResolvedRepository(m_sRootPath);
        QVERIFY(oResolvedRepository.ok());
        QVERIFY(oResolvedRepository.tipCommit()->isMerge());
        QCOMPARE(oResolvedRepository.tipCommit()->message(), QString("R1"));
        QStringList lParents = oResolvedRepository.tipCommit()->parents();
        QVERIFY(lParents.count() == 2);
        QVERIFY(lParents.contains(sTrunkTipId));
        QVERIFY(lParents.contains(sSideTipId));
    }

    // Graph still shows a fork below the resolution commit
    LOG_GRAPH(sResult);
    QVERIFY(sResult.contains("\\  "));

    // Nothing left to merge is refused with a distinct code
    MERGE_BRANCH(sResult, "side");
    QVERIFY(sResult == expectedCode(Aze::CError::eNothingToMerge));
    QVERIFY(Aze::CError::eNothingToMerge != Aze::CError::eCouldNotMerge);

    // Successful deletion removes the branch file, trunk history stays readable
    DELETE_BRANCH(sResult, "side");
    QVERIFY(sResult == expectedCode(Aze::CError::eNone));

    {
        Aze::CRepository oCheckRepository(m_sRootPath);
        QVERIFY(oCheckRepository.ok());
        QVERIFY(not QFile(oCheckRepository.database()->composeBranchFileName("side")).exists());
    }

    LOG(sResult);
    QVERIFY(sResult.contains("R1"));

    // Delete current branch is refused with a distinct code
    DELETE_BRANCH(sResult, "trunk");
    QVERIFY(sResult == expectedCode(Aze::CError::eCannotDeleteCurrentBranch));
    QVERIFY(Aze::CError::eCannotDeleteCurrentBranch != Aze::CError::eCouldNotDeleteBranch);

    // Delete unknown branch is refused with a distinct code
    DELETE_BRANCH(sResult, "no-such-branch");
    QVERIFY(sResult == expectedCode(Aze::CError::eBranchDoesNotExist));
    QVERIFY(Aze::CError::eBranchDoesNotExist != Aze::CError::eCouldNotDeleteBranch);

    // Delete unmerged branch is refused with a distinct code
    CREATE_BRANCH("doomed");
    SWITCH_TO_BRANCH("doomed");
    QVERIFY(createFile(sFile1Path, sTrunk1));
    STAGE(sFile1Path);
    COMMIT("D1");
    SWITCH_TO_BRANCH("trunk");
    DELETE_BRANCH(sResult, "doomed");
    QVERIFY(sResult == expectedCode(Aze::CError::eCannotDeleteUnmergedBranch));
    QVERIFY(Aze::CError::eCannotDeleteUnmergedBranch != Aze::CError::eBranchDoesNotExist);
    QVERIFY(Aze::CError::eCannotDeleteUnmergedBranch != Aze::CError::eCouldNotDeleteBranch);

    // Force deletion removes the unmerged branch and its branch file
    DELETE_BRANCH_FORCE(sResult, "doomed");
    QVERIFY(sResult == expectedCode(Aze::CError::eNone));

    {
        Aze::CRepository oCheckRepository(m_sRootPath);
        QVERIFY(oCheckRepository.ok());
        QVERIFY(not QFile(oCheckRepository.database()->composeBranchFileName("doomed")).exists());
    }
}

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Tests merge --abort and merge --continue around conflict markers.
*/
/***************************************************************************/
void CTestMerge::testMergeAbortAndContinue()
{
    QString sFile1Path = "Files/MergeControl1.txt";
    QString sFile2Path = "Files/MergeControl2.txt";
    QString sFile3Path = "Files/MergeControl3.txt";
    QString sFileContent;
    QString sResult;
    QString sTrunkTipId;
    QString sSideTipId;
    QString sSecondTrunkTipId;

    QString sBase1("base1\n");
    QString sBase2("base2\n");
    QString sBase3("base3\n");
    QString sTrunk2("base2\nside1\ntrunk2\n");
    QString sSide2("base2\nside1\nside2\n");
    QString sSide3("base2\nside1\nside3\n");
    QString sSideOnly("side-only\n");
    QString sResolved("base2\nside1\nresolved\n");
    QString sResolvedAgain("base2\nside1\nresolved-again\n");

    INIT();

    // C1
    QVERIFY(createFile(sFile1Path, sBase1));
    QVERIFY(createFile(sFile2Path, sBase2));
    QVERIFY(createFile(sFile3Path, sBase3));
    STAGE(sFile1Path);
    STAGE(sFile2Path);
    STAGE(sFile3Path);
    COMMIT("C1");

    // Abort and continue refuse when no merge is in progress
    MERGE_ABORT(sResult);
    QVERIFY(sResult == expectedCode(Aze::CError::eNoMergeInProgress));
    MERGE_CONTINUE(sResult);
    QVERIFY(sResult == expectedCode(Aze::CError::eNoMergeInProgress));

    // Both switches cannot be combined
    sResult = exec({
        CConstants::s_sSwitchMerge,
        QString("--%1").arg(SILENT_OR_DEBUG),
        QString("--%1").arg(CConstants::s_sSwitchAbort),
        QString("--%1").arg(CConstants::s_sSwitchContinue)
        });
    QVERIFY(sResult == expectedCode(Aze::CError::eUnknownSwitch));

    // S1 : side branch modifies the second file and replaces the third
    CREATE_BRANCH("side");
    SWITCH_TO_BRANCH("side");
    QVERIFY(createFile(sFile2Path, sSide2));
    QVERIFY(createFile(sFile3Path, sSideOnly));
    STAGE(sFile2Path);
    STAGE(sFile3Path);
    COMMIT("S1");

    {
        Aze::CRepository oSideRepository(m_sRootPath);
        QVERIFY(oSideRepository.ok());
        sSideTipId = oSideRepository.tipCommit()->id();
        QVERIFY(not sSideTipId.isEmpty());
    }

    // T1 : trunk modifies the second file in a diverging way
    SWITCH_TO_BRANCH("trunk");
    QVERIFY(createFile(sFile2Path, sTrunk2));
    STAGE(sFile2Path);
    COMMIT("T1");

    {
        Aze::CRepository oTrunkRepository(m_sRootPath);
        QVERIFY(oTrunkRepository.ok());
        sTrunkTipId = oTrunkRepository.tipCommit()->id();
        QVERIFY(not sTrunkTipId.isEmpty());
    }

    // Conflicted merge leaves clean files merged and markers in the conflicting file
    MERGE_BRANCH(sResult, "side");
    QVERIFY(sResult == expectedCode(Aze::CError::eMergeHasConflicts));

    QVERIFY(readFile(sFile1Path, sFileContent));
    QVERIFY(sFileContent == sBase1);
    QVERIFY(readFile(sFile3Path, sFileContent));
    QVERIFY(sFileContent == sSideOnly);
    QVERIFY(readFile(sFile2Path, sFileContent));
    QVERIFY(sFileContent.contains("<<<<<<<"));
    QVERIFY(sFileContent.contains("|||||||"));
    QVERIFY(sFileContent.contains(">>>>>>>"));
    QVERIFY(sFileContent.contains("trunk2"));
    QVERIFY(sFileContent.contains("side2"));

    // Neither plain commit nor merge --continue accepts conflict markers
    COMMIT_RESULT(sResult, "BAD");
    QVERIFY(sResult == expectedCode(Aze::CError::eMergeConflictsUnresolved));
    MERGE_CONTINUE(sResult);
    QVERIFY(sResult == expectedCode(Aze::CError::eMergeConflictsUnresolved));

    {
        Aze::CRepository oConflictRepository(m_sRootPath);
        QVERIFY(oConflictRepository.ok());
        QVERIFY(oConflictRepository.isMergeInProgress());
        QVERIFY(oConflictRepository.tipCommit()->id() == sTrunkTipId);
        QVERIFY(oConflictRepository.conflictedFiles().contains(sFile2Path));
    }

    // Resolve markers then continue without a separate stage or commit
    QVERIFY(createFile(sFile2Path, sResolved));
    MERGE_CONTINUE(sResult);
    QVERIFY(sResult == expectedCode(Aze::CError::eNone));

    QVERIFY(readFile(sFile2Path, sFileContent));
    QVERIFY(sFileContent == sResolved);
    QVERIFY(readFile(sFile3Path, sFileContent));
    QVERIFY(sFileContent == sSideOnly);

    {
        Aze::CRepository oMergeRepository(m_sRootPath);
        QVERIFY(oMergeRepository.ok());
        QVERIFY(not oMergeRepository.isMergeInProgress());
        QVERIFY(oMergeRepository.conflictedFiles().isEmpty());
        QVERIFY(oMergeRepository.checkStatus(QStringList()) == Aze::CEnums::eClean);
        QVERIFY(oMergeRepository.tipCommit()->isMerge());
        QVERIFY(oMergeRepository.tipCommit()->message() == "Merge branch side into trunk");
        QStringList lParents = oMergeRepository.tipCommit()->parents();
        QVERIFY(lParents.count() == 2);
        QVERIFY(lParents.contains(sTrunkTipId));
        QVERIFY(lParents.contains(sSideTipId));
    }

    // Once finished, both switches refuse again
    MERGE_CONTINUE(sResult);
    QVERIFY(sResult == expectedCode(Aze::CError::eNoMergeInProgress));
    MERGE_ABORT(sResult);
    QVERIFY(sResult == expectedCode(Aze::CError::eNoMergeInProgress));

    // S2 : side advances past the first merge with a new change in the second file
    SWITCH_TO_BRANCH("side");
    QVERIFY(createFile(sFile2Path, sSide3));
    STAGE(sFile2Path);
    COMMIT("S2");

    {
        Aze::CRepository oSideRepository(m_sRootPath);
        QVERIFY(oSideRepository.ok());
        sSideTipId = oSideRepository.tipCommit()->id();
        QVERIFY(not sSideTipId.isEmpty());
    }

    SWITCH_TO_BRANCH("trunk");

    // T2 creates a second diverging conflict with side
    QVERIFY(createFile(sFile2Path, sResolvedAgain));
    STAGE(sFile2Path);
    COMMIT("T2");

    {
        Aze::CRepository oTrunkRepository(m_sRootPath);
        QVERIFY(oTrunkRepository.ok());
        sSecondTrunkTipId = oTrunkRepository.tipCommit()->id();
        QVERIFY(not sSecondTrunkTipId.isEmpty());
    }

    MERGE_BRANCH(sResult, "side");
    QVERIFY(sResult == expectedCode(Aze::CError::eMergeHasConflicts));

    // Abort restores the working folder and stage to the pre-merge tip
    MERGE_ABORT(sResult);
    QVERIFY(sResult == expectedCode(Aze::CError::eNone));

    QVERIFY(readFile(sFile2Path, sFileContent));
    QVERIFY(sFileContent == sResolvedAgain);
    QVERIFY(readFile(sFile3Path, sFileContent));
    QVERIFY(sFileContent == sSideOnly);

    {
        Aze::CRepository oAbortRepository(m_sRootPath);
        QVERIFY(oAbortRepository.ok());
        QVERIFY(not oAbortRepository.isMergeInProgress());
        QVERIFY(oAbortRepository.tipCommit()->id() == sSecondTrunkTipId);
        QVERIFY(oAbortRepository.checkStatus(QStringList()) == Aze::CEnums::eClean);
    }

    // The aborted merge can be retried and finished with a custom message and author
    MERGE_BRANCH(sResult, "side");
    QVERIFY(sResult == expectedCode(Aze::CError::eMergeHasConflicts));
    QVERIFY(createFile(sFile2Path, sResolved));

    sResult = exec({
        CConstants::s_sSwitchMerge,
        QString("--%1").arg(SILENT_OR_DEBUG),
        QString("--%1").arg(CConstants::s_sSwitchContinue),
        QString("--%1").arg(CConstants::s_sSwitchMessage),
        "R2",
        QString("--%1").arg(CConstants::s_sSwitchAuthor),
        "Resolver"
        });
    QVERIFY(sResult == expectedCode(Aze::CError::eNone));

    QVERIFY(readFile(sFile2Path, sFileContent));
    QVERIFY(sFileContent == sResolved);
    QVERIFY(readFile(sFile3Path, sFileContent));
    QVERIFY(sFileContent == sSideOnly);

    {
        Aze::CRepository oFinalRepository(m_sRootPath);
        QVERIFY(oFinalRepository.ok());
        QVERIFY(not oFinalRepository.isMergeInProgress());
        QVERIFY(oFinalRepository.checkStatus(QStringList()) == Aze::CEnums::eClean);
        QVERIFY(oFinalRepository.tipCommit()->isMerge());
        QVERIFY(oFinalRepository.tipCommit()->message() == "R2");
        QVERIFY(oFinalRepository.tipCommit()->author() == "Resolver");
        QStringList lParents = oFinalRepository.tipCommit()->parents();
        QVERIFY(lParents.count() == 2);
        QVERIFY(lParents.contains(sSecondTrunkTipId));
        QVERIFY(lParents.contains(sSideTipId));
    }
}

//-------------------------------------------------------------------------------------------------
