
// Application
#include "CMergeContinueCommand.h"
#include "CCommitCommand.h"
#include "CStageCommand.h"
#include "../CRepository.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

CMergeContinueCommand::CMergeContinueCommand(CRepository* pRepository, const QString& sAuthor, const QString& sMessage)
    : CBaseCommand(pRepository)
    , m_sAuthor(sAuthor)
    , m_sMessage(sMessage)
{
}

//-------------------------------------------------------------------------------------------------

/*!
    Finishes the merge recorded in the staging commit. \br\br
    Refuses with eNoMergeInProgress when the stage carries no merge parents,
    and with eMergeConflictsUnresolved when conflict markers remain in the
    working folder. Otherwise stages the working folder and tip files and
    commits them with the merge parents and the staged merge message unless
    \a m_sMessage overrides it. \br
*/
CError::EErrorCode CMergeContinueCommand::execute()
{
    if (not m_pRepository->isMergeInProgress())
    {
        m_pRepository->tellError(CError::eNoMergeInProgress);
        return CError::eNoMergeInProgress;
    }

    QStringList lConflictedFiles = m_pRepository->conflictedFiles();

    if (not lConflictedFiles.isEmpty())
    {
        m_pRepository->tellError(CError::eMergeConflictsUnresolved, lConflictedFiles.join(", "));
        return CError::eMergeConflictsUnresolved;
    }

    CError::EErrorCode eStageCode = CStageCommand(
                m_pRepository,
                m_pRepository->workingFolderAndTipFiles()
                ).execute();

    if (eStageCode != CError::eNone)
        return eStageCode;

    return CCommitCommand(m_pRepository, m_sAuthor, m_sMessage).execute();
}

//-------------------------------------------------------------------------------------------------

}
