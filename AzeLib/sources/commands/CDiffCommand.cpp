
// Qt
#include <QFile>

// Application
#include "CDiffCommand.h"
#include "../commits/CRevision.h"
#include "../CRepository.h"
#include "../CUtils.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

CDiffCommand::CDiffCommand(CRepository* pRepository, const QString& sFirst, const QString& sSecond, QString* pResult)
    : CBaseCommand(pRepository)
    , m_sFirst(sFirst)
    , m_sSecond(sSecond)
    , m_pResult(pResult)
{
}

//-------------------------------------------------------------------------------------------------

CError::EErrorCode CDiffCommand::execute()
{
    if (m_pRepository->currentBranch().isNull())
    {
        m_pRepository->tellError(CError::eNoCurrentBranch);
        return CError::eNoCurrentBranch;
    }

    if (m_pRepository->tipCommit().isNull())
    {
        m_pRepository->tellError(CError::eNoTipCommit);
        return CError::eNoTipCommit;
    }

    int iDelta1 = 0;
    int iDelta2 = 0;
    CCommit* pCommit1 = nullptr;
    CCommit* pCommit2 = nullptr;

    CError::EErrorCode eCode = CRevision::resolve(m_pRepository, m_sFirst, this, pCommit1, iDelta1);

    if (eCode != CError::eNone)
        return eCode;

    eCode = CRevision::resolve(m_pRepository, m_sSecond, this, pCommit2, iDelta2);

    if (eCode != CError::eNone)
        return eCode;

    if (IS_NULL(pCommit1) && IS_NULL(pCommit2))
    {
        if (m_sFirst.isEmpty() && m_sSecond.isEmpty())
        {
            eCode = CRevision::resolve(m_pRepository, CStrings::s_sParamTip, this, pCommit1, iDelta1);

            if (eCode != CError::eNone)
                return eCode;

            eCode = CRevision::resolve(m_pRepository, CStrings::s_sParamWorktree, this, pCommit2, iDelta2);

            if (eCode != CError::eNone)
                return eCode;
        }
        else
        {
            return diffFile();
        }
    }
    else
    {
        if (IS_NULL(pCommit1))
        {
            if (m_sFirst.isEmpty())
            {
                eCode = CRevision::resolve(m_pRepository, CStrings::s_sParamWorktree, this, pCommit1, iDelta1);

                if (eCode != CError::eNone)
                    return eCode;
            }
            else
            {
                m_pRepository->tellError(CError::eUnknownCommit, m_sFirst);
                return CError::eUnknownCommit;
            }
        }

        if (IS_NULL(pCommit2))
        {
            if (m_sSecond.isEmpty())
            {
                eCode = CRevision::resolve(m_pRepository, CStrings::s_sParamWorktree, this, pCommit2, iDelta2);

                if (eCode != CError::eNone)
                    return eCode;
            }
            else
            {
                m_pRepository->tellError(CError::eUnknownCommit, m_sSecond);
                return CError::eUnknownCommit;
            }
        }
    }

    m_pRepository->commitFunctions()->diffCommits(*m_pResult, pCommit1, pCommit2, QStringList(), iDelta1, iDelta2);

    return CError::eNone;
}

//-------------------------------------------------------------------------------------------------

CError::EErrorCode CDiffCommand::diffFile()
{
    QString sFileName = m_sFirst;
    QString sFileName2 = m_pRepository->database()->composeLocalFileName(sFileName);

    if (not QFile(sFileName2).exists())
    {
        m_pRepository->tellError(CError::eNoSuchFile, sFileName);
        return CError::eNoSuchFile;
    }

    QString sId2 = m_pRepository->tipCommit()->files()[sFileName].id();

    if (sId2.isEmpty())
        return CError::eNoSuchFile;

    QString sText1 = m_pRepository->tipCommit()->fileContent(m_pRepository->database(), sFileName);
    QString sText2 = CUtils::getTextFileContent(sFileName2);

    m_pRepository->commitFunctions()->diffText(*m_pResult, sFileName, sText1, sText2);

    return CError::eNone;
}

//-------------------------------------------------------------------------------------------------

}
