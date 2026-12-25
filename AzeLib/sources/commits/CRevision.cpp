
// Qt
#include <QFile>

// Application
#include "CRevision.h"
#include "../CRepository.h"
#include "../CStrings.h"
#include "../objects/CDatabase.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

/*!
    Returns true when sText is one of the working tree revision keywords. \br\br
    The keywords name three explicit targets: staged content, non-staged content,
    and their union (the full working tree). \br
    \a sText is the revision text to test
*/
bool CRevision::isWorkingKeyword(const QString& sText)
{
    return sText == CStrings::s_sParamStaged
            || sText == CStrings::s_sParamUnstaged
            || sText == CStrings::s_sParamWorktree;
}

//-------------------------------------------------------------------------------------------------

/*!
    Splits sText into its base revision and first-parent ancestor delta. \br\br
    Only a single non-negative integer delta is accepted. \br
    \a sText is the revision text to parse \br
    \a sBase receives the revision before the delta separator \br
    \a iDelta receives the number of first-parent steps
*/
CError::EErrorCode CRevision::parse(const QString& sText, QString& sBase, int& iDelta)
{
    sBase = sText;
    iDelta = 0;

    if (not sText.contains("~"))
        return CError::eNone;

    QStringList lParts = sText.split("~");

    if (lParts.count() != 2 || lParts[0].isEmpty() || lParts[1].isEmpty())
        return CError::eInvalidRevision;

    bool bOk = false;
    int iParsedDelta = lParts[1].toInt(&bOk);

    if (not bOk || iParsedDelta < 0)
        return CError::eInvalidRevision;

    sBase = lParts[0];
    iDelta = iParsedDelta;

    return CError::eNone;
}

//-------------------------------------------------------------------------------------------------

/*!
    Resolves sRevision to a commit owned by pOwner and its ancestor delta. \br\br
    Commit keywords (tip, root), commit identifiers and working tree keywords
    are resolved here so every operation taking revisions shares one notation.
    An unrecognized text produces a null commit and no error, leaving the caller
    free to interpret it as a file name. \br
    \a pRepository is the repository holding the revision \br
    \a sRevision is the revision text to resolve \br
    \a pOwner is the owner of the returned commit \br
    \a pCommit receives the resolved commit, or nullptr \br
    \a iDelta receives the first-parent ancestor delta
*/
CError::EErrorCode CRevision::resolve(CRepository* pRepository, const QString& sRevision, QObject* pOwner, CCommit*& pCommit, int& iDelta)
{
    pCommit = nullptr;
    iDelta = 0;

    if (IS_NULL(pRepository))
        return CError::eGeneric;

    QString sBase;
    CError::EErrorCode eCode = parse(sRevision, sBase, iDelta);

    if (eCode != CError::eNone)
    {
        pRepository->tellError(eCode, sRevision);
        return eCode;
    }

    if (sBase.isEmpty())
        return CError::eNone;

    if (isWorkingKeyword(sBase))
    {
        if (iDelta != 0)
        {
            pRepository->tellError(CError::eInvalidRevision, sRevision);
            return CError::eInvalidRevision;
        }

        return buildWorkingCommit(pRepository, sBase, pOwner, pCommit);
    }

    sBase = pRepository->processKeywords(sBase);

    if (sBase.isEmpty())
        return CError::eNone;

    if (not QFile::exists(pRepository->database()->composeCommitFileName(sBase)))
        return CError::eNone;

    pCommit = pRepository->commitFunctions()->loadCommit(sBase, pOwner);

    if (IS_NULL(pCommit))
    {
        pRepository->tellError(CError::eUnknownCommit, sRevision);
        return CError::eUnknownCommit;
    }

    return CError::eNone;
}

//-------------------------------------------------------------------------------------------------

/*!
    Builds the commit-like tree for one working tree keyword. \br\br
    The staged tree is the tip overlaid with the staged paths taken from the
    working folder. The unstaged tree is the tip overlaid with the non-staged
    paths taken from the working folder. The worktree is the union of both,
    equal to the full working folder content. \br
    \a pRepository is the repository holding the working state \br
    \a sKeyword is one of the working tree revision keywords \br
    \a pOwner is the owner of the returned commit \br
    \a pCommit receives the built commit
*/
CError::EErrorCode CRevision::buildWorkingCommit(CRepository* pRepository, const QString& sKeyword, QObject* pOwner, CCommit*& pCommit)
{
    pCommit = nullptr;

    if (IS_NULL(pRepository))
        return CError::eGeneric;

    if (pRepository->currentBranch().isNull())
    {
        pRepository->tellError(CError::eNoCurrentBranch);
        return CError::eNoCurrentBranch;
    }

    if (pRepository->tipCommit().isNull())
    {
        pRepository->tellError(CError::eNoTipCommit);
        return CError::eNoTipCommit;
    }

    if (pRepository->stagingCommit().isNull())
    {
        pRepository->tellError(CError::eNoStagingCommit);
        return CError::eNoStagingCommit;
    }

    CDatabase* pDatabase = pRepository->database();
    CCommit* pWork = pRepository->commitFunctions()->folderAsCommit(pOwner);
    pWork->setLocalContentFallback(false);

    if (sKeyword == CStrings::s_sParamWorktree)
    {
        pCommit = pWork;
        return CError::eNone;
    }

    if (not isWorkingKeyword(sKeyword))
    {
        delete pWork;
        pRepository->tellError(CError::eInvalidRevision, sKeyword);
        return CError::eInvalidRevision;
    }

    CCommit* pResult = new CCommit(pOwner);
    pResult->setLocalContentFallback(false);
    pResult->setFiles(pRepository->tipCommit()->files());

    const QFileEntryMap mStage = pRepository->stagingCommit()->files();
    bool bIncludeStaged = (sKeyword == CStrings::s_sParamStaged);

    QStringList lNames = pWork->files().keys() + pRepository->tipCommit()->files().keys() + mStage.keys();
    lNames.removeDuplicates();

    for (const QString& sName : lNames)
    {
        if (mStage.contains(sName) != bIncludeStaged)
            continue;

        if (pWork->files().contains(sName))
            pResult->addFile(pDatabase, pWork->files().value(sName), true);
        else
            pResult->removeFile(sName);
    }

    delete pWork;
    pCommit = pResult;

    return CError::eNone;
}

//-------------------------------------------------------------------------------------------------

}
