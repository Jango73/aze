
// Qt
#include <QDebug>
#include <QDir>
#include <QDirIterator>

// qt-plus
#include <CXMLNode.h>
#include <File/CFileUtilities.h>

// Aze
#include "CUtils.h"

// Application
#include "CAzeClient.h"

/*!
    \class CAzeClient
    \inmodule Aze
    \section1 General
*/

//-------------------------------------------------------------------------------------------------

CAzeClient::CAzeClient(int argc, char *argv[], QTextStream* pOutStream)
    : QCoreApplication(argc, argv)
    , m_tArguments(*this)
    , m_pOutStream(pOutStream)
    , m_pRepository(new Aze::CRepository(
                        QDir::currentPath(), this,
                        m_tArguments.m_tParser.isSet(m_tArguments.m_oSilent),
                        m_tArguments.m_tParser.isSet(m_tArguments.m_oDebug),
                        m_tArguments.m_tParser.isSet(m_tArguments.m_oTextCache)
                        ))
    , m_pNetworkAccessManager(new QNetworkAccessManager(this))
    , m_eLastError(Aze::CError::eNone)
    , m_bOutputStreamIsMine(false)
    , m_bErrorReported(false)
{
    if (IS_NULL(m_pOutStream))
    {
        m_bOutputStreamIsMine = true;
        m_pOutStream = new QTextStream(stdout);
    }

    // Setup network request
    setupRemoteHost("127.0.0.1:8080");

    // Listen to network manager responses
    connect(m_pNetworkAccessManager, &QNetworkAccessManager::finished, this, &CAzeClient::onNetworkAccessFinished);
}

//-------------------------------------------------------------------------------------------------

CAzeClient::~CAzeClient()
{
    if (m_bOutputStreamIsMine)
        delete m_pOutStream;
}

//-------------------------------------------------------------------------------------------------

Aze::CError::EErrorCode CAzeClient::run()
{
    if (m_tArguments.m_bAliasLoop)
    {
        reportError(Aze::CError::eAliasLoop, m_tArguments.m_sAliasLoopName);
        return Aze::CError::eAliasLoop;
    }

    switch (m_tArguments.m_eCommand)
    {
    case CConstants::eCommandNone:
    case CConstants::eCommandHelp:
    {
        m_tArguments.showHelp(m_pOutStream);
        return Aze::CError::eNone;
    }

    case CConstants::eCommandUnknown:
    {
        reportError(Aze::CError::eUnknownCommand);
        return Aze::CError::eUnknownCommand;
    }

    // Local commands
    case CConstants::eCommandAmend:               return amend();
    case CConstants::eCommandCleanUp:           return cleanUp();
    case CConstants::eCommandCommit:            return commit();
    case CConstants::eCommandConfig:            return config();
    case CConstants::eCommandCreateBranch:      return createBranch();
    case CConstants::eCommandCreateTag:         return createTag();
    case CConstants::eCommandDeleteBranch:      return deleteBranch();
    case CConstants::eCommandDeleteTag:         return deleteTag();
    case CConstants::eCommandDiff:              return diff();
    case CConstants::eCommandDump:              return dump();
    case CConstants::eCommandInitRepository:    return init();
    case CConstants::eCommandConvertGit:        return convertGit();
    case CConstants::eCommandLog:               return log();
    case CConstants::eCommandMerge:             return merge();
    case CConstants::eCommandMove:              return move();
    case CConstants::eCommandMoveTip:           return moveTip();
    case CConstants::eCommandPatch:             return patch();
    case CConstants::eCommandPopStash:          return popStash();
    case CConstants::eCommandPrune:             return prune();
    case CConstants::eCommandRemove:            return remove();
    case CConstants::eCommandRevert:            return revert();
    case CConstants::eCommandSaveStash:         return saveStash();
    case CConstants::eCommandSetRemoteHost:     return setRemoteHost();
    case CConstants::eCommandShowStatus:        return status();
    case CConstants::eCommandStage:             return stage();
    case CConstants::eCommandSwitchToBranch:    return switchToBranch();
    case CConstants::eCommandListBranches:       return listBranches();
    case CConstants::eCommandListTags:          return listTags();
    case CConstants::eCommandRenameBranch:      return renameBranch();
    case CConstants::eCommandUnstage:           return unstage();

    // Remote commands
    case CConstants::eCommandClone:          return clone();
    case CConstants::eCommandPull:           return pull();
    case CConstants::eCommandPullTag:        return pullTag();
    case CConstants::eCommandPush:           return push();
    case CConstants::eCommandPushTag:        return pushTag();
    }

    reportError(Aze::CError::eUnknownCommand);

    return Aze::CError::eUnknownCommand;
}

//-------------------------------------------------------------------------------------------------

bool CAzeClient::isASainRepository()
{
    if (not m_pRepository->ok())
    {
        reportError(Aze::CError::eNotARepository);

        return false;
    }

    return true;
}

//-------------------------------------------------------------------------------------------------

bool CAzeClient::errorReported() const
{
    return m_bErrorReported || m_pRepository->errorReported();
}

//-------------------------------------------------------------------------------------------------

void CAzeClient::reportError(Aze::CError::EErrorCode eCode, const QString& sDetail)
{
    m_bErrorReported = true;
    OUT_ERROR(Aze::CError::message(eCode, sDetail));
}

//-------------------------------------------------------------------------------------------------

void CAzeClient::processWildCards()
{
    m_tArguments.m_lFilesAndIds = CFileUtilities::getInstance()->concernedFiles(
                m_pRepository->database()->startPath(),
                m_tArguments.m_lFilesAndIds
                );
}

//-------------------------------------------------------------------------------------------------

void CAzeClient::setupRemoteHost(const QString& sHostName)
{
    QString sUrl = QString("http://%1").arg(sHostName);
    m_tNetworkRequest.setUrl(QUrl(sUrl));
    m_tNetworkRequest.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
}

//-------------------------------------------------------------------------------------------------
