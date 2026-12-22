
// Application
#include "CMergeAbortCommand.h"
#include "CCleanUpCommand.h"
#include "../CRepository.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

CMergeAbortCommand::CMergeAbortCommand(CRepository* pRepository)
    : CBaseCommand(pRepository)
{
}

//-------------------------------------------------------------------------------------------------

/*!
    Aborts the merge recorded in the staging commit. \br\br
    Refuses with eNoMergeInProgress when the stage carries no merge parents. \br
    Clears the stage and reverts every working folder and tip file to the
    current tip commit state. The caller writes the stage file. \br
*/
CError::EErrorCode CMergeAbortCommand::execute()
{
    if (not m_pRepository->isMergeInProgress())
    {
        m_pRepository->tellError(CError::eNoMergeInProgress);
        return CError::eNoMergeInProgress;
    }

    CError::EErrorCode eCode = CCleanUpCommand(
                m_pRepository,
                m_pRepository->workingFolderAndTipFiles(),
                true
                ).execute();

    if (eCode != CError::eNone)
        return eCode;

    m_pRepository->invalidateCaches();

    return CError::eNone;
}

//-------------------------------------------------------------------------------------------------

}
