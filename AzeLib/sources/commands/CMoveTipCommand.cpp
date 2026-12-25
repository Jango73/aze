// Qt
#include <QFile>

// Application
#include "CMoveTipCommand.h"
#include "../CRepository.h"
#include "../objects/CWorkingFolderWriter.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

/*!
    Constructs a CMoveTipCommand. \br\br
    \a pRepository is the repository whose current branch tip moves \br
    \a sCommitId is the destination commit identifier \br
    \a bAllowFileDelete allows deletion of files missing from the destination commit \br
*/
CMoveTipCommand::CMoveTipCommand(CRepository* pRepository, const QString& sCommitId, bool bAllowFileDelete)
    : CBaseCommand(pRepository)
    , m_sCommitId(sCommitId)
    , m_bAllowFileDelete(bAllowFileDelete)
{
}

//-------------------------------------------------------------------------------------------------

/*!
    Moves the current branch tip to \a m_sCommitId and updates the working folder. \br\br
    Refuses when the current branch is missing, when the stage is not empty, or when
    the destination commit is unknown. The working folder is updated to the destination
    commit content and the current branch tip is rewritten to the destination commit. \br
*/
CError::EErrorCode CMoveTipCommand::execute()
{
    if (m_sCommitId.isEmpty())
    {
        m_pRepository->tellError(CError::eNoCommitIdGiven);
        return CError::eNoCommitIdGiven;
    }

    if (m_pRepository->currentBranch().isNull())
    {
        m_pRepository->tellError(CError::eNoCurrentBranch);
        return CError::eNoCurrentBranch;
    }

    if (m_pRepository->stagingCommit().isNull())
    {
        m_pRepository->tellError(CError::eNoStagingCommit);
        return CError::eNoStagingCommit;
    }

    if (m_pRepository->stagingCommit()->files().count() > 0)
    {
        m_pRepository->tellError(CError::eStageNotEmpty);
        return CError::eStageNotEmpty;
    }

    CCommit* pTargetCommit = m_pRepository->commitFunctions()->loadCommit(m_sCommitId, this);

    if (IS_NULL(pTargetCommit))
    {
        m_pRepository->tellError(CError::eUnknownCommit, m_sCommitId);
        return CError::eUnknownCommit;
    }

    CCommit* pWorkingDirectory = m_pRepository->commitFunctions()->folderAsCommit(this);

    CWorkingFolderWriter tWriter(m_pRepository->database(), this);

    for (const CFileEntry& tFile : pTargetCommit->files())
    {
        QByteArray baData = m_pRepository->database()->getObject(tFile.id());

        if (baData.isEmpty() && not tFile.id().isEmpty())
        {
            if (IS_NOT_NULL(pWorkingDirectory))
                delete pWorkingDirectory;
            m_pRepository->tellError(CError::eCouldNotMoveTip);
            return CError::eCouldNotMoveTip;
        }

        if (not tWriter.writeFile(tFile, baData))
        {
            if (IS_NOT_NULL(pWorkingDirectory))
                delete pWorkingDirectory;
            m_pRepository->tellError(CError::eCouldNotMoveTip);
            return CError::eCouldNotMoveTip;
        }
    }

    if (IS_NOT_NULL(pWorkingDirectory))
    {
        for (const QString& sRelativeFileName : pWorkingDirectory->files().keys())
        {
            if (not pTargetCommit->files().contains(sRelativeFileName) && m_bAllowFileDelete)
            {
                QFile::remove(m_pRepository->database()->composeLocalFileName(sRelativeFileName));
            }
        }

        delete pWorkingDirectory;
    }

    m_pRepository->currentBranch()->setTipCommitId(m_sCommitId);
    m_pRepository->invalidateCaches();

    return CError::eNone;
}

//-------------------------------------------------------------------------------------------------

} // namespace Aze
