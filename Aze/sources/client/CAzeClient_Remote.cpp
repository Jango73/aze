
// Qt
#include <QDebug>
#include <QDir>
#include <QEventLoop>
#include <QFile>

// qt-plus
#include "File/CChunkAssembler.h"
#include "CXMLNode.h"

// Aze
#include "CChunkedObjectTransfer.h"
#include "CRemoteRepository.h"

// Application
#include "CAzeClient.h"

//-------------------------------------------------------------------------------------------------

Aze::CError::EErrorCode CAzeClient::pull()
{
    RETURN_WHEN_FALSE(isASainRepository(), Aze::CError::eNotARepository);

    CXMLNode xRequest = Aze::CRemoteRepository(m_pRepository).getPullRequest();

    postNetworkRequest(xRequest);

    if (m_eLastError == Aze::CError::eNetworkError)
        return m_eLastError;

    // A pull payload carries no result attribute, anything else is a server error
    Aze::CError::EErrorCode eResponseCode = Aze::CError::fromResultNode(m_xLastResponse);

    if (eResponseCode != Aze::CError::eInvalidResponse)
        return eResponseCode;

    CXMLNode xPullResponse = m_xLastResponse;
    Aze::CError::EErrorCode eChunkCode = downloadChunkedObjects(xPullResponse, m_pRepository->database());

    if (eChunkCode != Aze::CError::eNone)
        return eChunkCode;

    QString sDetail;
    Aze::CError::EErrorCode ePullCode = Aze::CRemoteRepository(m_pRepository).applyPullResponse(xPullResponse, sDetail);

    if (ePullCode != Aze::CError::eNone && ePullCode != Aze::CError::eMergeHasConflicts)
    {
        reportError(ePullCode, sDetail);
    }

    return ePullCode;
}

//-------------------------------------------------------------------------------------------------

Aze::CError::EErrorCode CAzeClient::push()
{
    RETURN_WHEN_FALSE(isASainRepository(), Aze::CError::eNotARepository);

    Aze::CRemoteRepository oRemoteRepository(m_pRepository);

    // Phase 1: announce the branch tip so the server answers its own tip
    CXMLNode xAnnounce = oRemoteRepository.getPushAnnounce();

    postNetworkRequest(xAnnounce);

    if (m_eLastError == Aze::CError::eNetworkError)
        return m_eLastError;

    Aze::CError::EErrorCode eAnnounceCode = Aze::CError::fromResultNode(m_xLastResponse);

    // Old servers know push only, fall back to the full history request
    if (eAnnounceCode == Aze::CError::eUnknownAction)
    {
        CXMLNode xFallback = oRemoteRepository.getPushRequest();

        return postNetworkRequest(xFallback);
    }

    // Phase 2: send missing commits only, refused early without sending
    // when the known server tip is not an ancestor of the local tip
    CXMLNode xData;
    QString sDetail;
    Aze::CError::EErrorCode eBuildCode = oRemoteRepository.buildPushDataRequestFromAnnounceResponse(m_xLastResponse, xData, sDetail);

    if (eBuildCode != Aze::CError::eNone)
    {
        reportError(eBuildCode, sDetail);

        return eBuildCode;
    }

    // Branches already converge, nothing travels
    if (xData.getNodesByTagName(Aze::CStrings::s_sParamCommit).isEmpty())
        return Aze::CError::eNone;

    Aze::CError::EErrorCode eChunkCode = uploadPushChunks(xData);

    if (eChunkCode != Aze::CError::eNone)
        return eChunkCode;

    return postNetworkRequest(xData);
}

//-------------------------------------------------------------------------------------------------

Aze::CError::EErrorCode CAzeClient::pullTag()
{
    RETURN_WHEN_FALSE(isASainRepository(), Aze::CError::eNotARepository);

    if (m_tArguments.m_lFilesAndIds.count() == 0)
    {
        reportError(Aze::CError::eNoTagNameGiven);
        return Aze::CError::eNoTagNameGiven;
    }

    QString sTagName = m_tArguments.m_lFilesAndIds[0];

    CXMLNode xRequest = Aze::CRemoteRepository(m_pRepository).getPullTagRequest(sTagName);

    postNetworkRequest(xRequest);

    if (m_eLastError == Aze::CError::eNetworkError)
        return m_eLastError;

    // A pull payload carries no result attribute, anything else is a server error
    Aze::CError::EErrorCode eResponseCode = Aze::CError::fromResultNode(m_xLastResponse);

    if (eResponseCode != Aze::CError::eInvalidResponse)
        return eResponseCode;

    CXMLNode xPullResponse = m_xLastResponse;
    Aze::CError::EErrorCode eChunkCode = downloadChunkedObjects(xPullResponse, m_pRepository->database());

    if (eChunkCode != Aze::CError::eNone)
        return eChunkCode;

    QString sDetail;
    Aze::CError::EErrorCode ePullCode = Aze::CRemoteRepository(m_pRepository).applyPullResponse(xPullResponse, sDetail);

    if (ePullCode != Aze::CError::eNone && ePullCode != Aze::CError::eMergeHasConflicts)
    {
        reportError(ePullCode, sDetail);
    }

    return ePullCode;
}

//-------------------------------------------------------------------------------------------------

Aze::CError::EErrorCode CAzeClient::pushTag()
{
    RETURN_WHEN_FALSE(isASainRepository(), Aze::CError::eNotARepository);

    if (m_tArguments.m_lFilesAndIds.count() == 0)
    {
        reportError(Aze::CError::eNoTagNameGiven);
        return Aze::CError::eNoTagNameGiven;
    }

    QString sTagName = m_tArguments.m_lFilesAndIds[0];

    Aze::CRemoteRepository oRemoteRepository(m_pRepository);

    // Phase 1: announce the tag tip so the server answers its own tip
    CXMLNode xAnnounce;
    QString sDetail;
    Aze::CError::EErrorCode eAnnounceBuildCode = oRemoteRepository.getPushTagAnnounce(sTagName, xAnnounce, sDetail);

    if (eAnnounceBuildCode != Aze::CError::eNone)
    {
        reportError(eAnnounceBuildCode, sDetail);

        return eAnnounceBuildCode;
    }

    postNetworkRequest(xAnnounce);

    if (m_eLastError == Aze::CError::eNetworkError)
        return m_eLastError;

    Aze::CError::EErrorCode eAnnounceCode = Aze::CError::fromResultNode(m_xLastResponse);

    // Old servers know push only, fall back to the full history request
    if (eAnnounceCode == Aze::CError::eUnknownAction)
    {
        CXMLNode xFallback;
        Aze::CError::EErrorCode eFallbackBuildCode = oRemoteRepository.getPushTagRequest(sTagName, xFallback, sDetail);

        if (eFallbackBuildCode != Aze::CError::eNone)
        {
            reportError(eFallbackBuildCode, sDetail);

            return eFallbackBuildCode;
        }

        return postNetworkRequest(xFallback);
    }

    // Phase 2: send missing commits only
    CXMLNode xData;
    Aze::CError::EErrorCode eBuildCode = oRemoteRepository.buildPushTagDataRequestFromAnnounceResponse(
                sTagName, m_xLastResponse, xData, sDetail);

    if (eBuildCode != Aze::CError::eNone)
    {
        reportError(eBuildCode, sDetail);

        return eBuildCode;
    }

    // Tags already converge, nothing travels
    if (xData.getNodesByTagName(Aze::CStrings::s_sParamCommit).isEmpty())
        return Aze::CError::eNone;

    return postNetworkRequest(xData);
}

//-------------------------------------------------------------------------------------------------

Aze::CError::EErrorCode CAzeClient::clone()
{
    // A target folder is mandatory, it is created when missing
    if (m_tArguments.m_lFilesAndIds.count() == 0 || m_tArguments.m_lFilesAndIds[0].isEmpty())
    {
        reportError(Aze::CError::eNoFileNameGiven);
        return Aze::CError::eNoFileNameGiven;
    }

    QString sTargetPath = QDir::current().absoluteFilePath(m_tArguments.m_lFilesAndIds[0]);

    CXMLNode xRequest = Aze::CRemoteRepository(m_pRepository).getCloneRequest();

    postNetworkRequest(xRequest);

    if (m_eLastError == Aze::CError::eNetworkError)
        return m_eLastError;

    // A clone payload carries no result attribute, anything else is a server error
    Aze::CError::EErrorCode eResponseCode = Aze::CError::fromResultNode(m_xLastResponse);

    if (eResponseCode != Aze::CError::eInvalidResponse)
        return eResponseCode;

    CXMLNode xCloneResponse = m_xLastResponse;
    QMap<QString, QString> mAssembledObjectPaths;
    Aze::CError::EErrorCode eChunkCode = downloadChunkedObjects(xCloneResponse, nullptr, &mAssembledObjectPaths);

    if (eChunkCode != Aze::CError::eNone)
    {
        reportError(eChunkCode);
        return eChunkCode;
    }

    QString sDetail;
    Aze::CError::EErrorCode eCloneCode = Aze::CRepository::clone(sTargetPath, xCloneResponse, sDetail, this, mAssembledObjectPaths);

    if (eCloneCode != Aze::CError::eNone)
    {
        reportError(eCloneCode, sDetail);
    }

    return eCloneCode;
}

//-------------------------------------------------------------------------------------------------

Aze::CError::EErrorCode CAzeClient::postNetworkRequest(CXMLNode xRequest)
{
    m_eLastError = Aze::CError::eNone;

    if (IS_NOT_NULL(m_pRepository))
    {
        QString sRemoteHostName = m_pRepository->remoteHostInfo()->name();

        // Keep the default host when the repository sets none,
        // cloning outside of a repository leaves the name empty
        if (not sRemoteHostName.isEmpty())
            setupRemoteHost(sRemoteHostName);
    }

    // Authentication is delegated to the frontal outside Aze (see server confinement only)

    QNetworkReply* pReply = m_pNetworkAccessManager->post(m_tNetworkRequest, xRequest.toJsonString().simplified().toUtf8());

    // Wait for the matching manager response without busy wait, the quit
    // handler is connected after onNetworkAccessFinished so m_eLastError
    // is stored before the local event loop returns
    QEventLoop oWaitLoop;
    QObject::connect(m_pNetworkAccessManager, &QNetworkAccessManager::finished, &oWaitLoop, [&](QNetworkReply* pFinishedReply) {
        if (pFinishedReply == pReply)
            oWaitLoop.quit();
    });
    oWaitLoop.exec();

    return m_eLastError;
}

//-------------------------------------------------------------------------------------------------

void CAzeClient::onNetworkAccessFinished(QNetworkReply* pReply)
{
    if (pReply->error() == QNetworkReply::NoError)
    {
        m_xLastResponse = CXMLNode::parseJSON(QString(pReply->readAll()));

        m_eLastError = Aze::CError::fromResultNode(m_xLastResponse);
    }
    else
    {
        m_xLastResponse = CXMLNode();
        m_eLastError = Aze::CError::eNetworkError;
    }

    pReply->deleteLater();
}

//-------------------------------------------------------------------------------------------------

Aze::CError::EErrorCode CAzeClient::uploadPushChunks(const CXMLNode& xPushData)
{
    if (IS_NULL(m_pRepository))
        return Aze::CError::eNotARepository;

    QString sError;

    for (const QString& sObjectId : Aze::CChunkedObjectTransfer::chunkedObjectIds(xPushData))
    {
        QVector<CChunkDescriptor> lChunks = Aze::CChunkedObjectTransfer::splitObject(m_pRepository->database(), sObjectId, sError);

        if (lChunks.isEmpty())
        {
            reportError(Aze::CError::eObjectStoreFailed, sError);
            return Aze::CError::eObjectStoreFailed;
        }

        for (const CChunkDescriptor& tChunk : lChunks)
        {
            Aze::CError::EErrorCode eNetworkCode = postNetworkRequest(Aze::CChunkedObjectTransfer::buildPutChunkRequest(tChunk));

            if (eNetworkCode == Aze::CError::eNetworkError)
                return eNetworkCode;

            Aze::CError::EErrorCode eChunkCode = Aze::CError::fromResultNode(m_xLastResponse);

            if (eChunkCode != Aze::CError::eNone)
            {
                reportError(eChunkCode, m_xLastResponse.attributes().value(Aze::CStrings::s_sParamMessage));
                return eChunkCode;
            }
        }
    }

    return Aze::CError::eNone;
}

//-------------------------------------------------------------------------------------------------

Aze::CError::EErrorCode CAzeClient::downloadChunkedObjects(const CXMLNode& xPayload, Aze::CDatabase* pDatabase, QMap<QString, QString>* pAssembledObjectPaths)
{
    QString sStagingParent = pDatabase != nullptr
            ? pDatabase->chunkStagingPath()
            : QStringLiteral("%1/aze-clone-chunks").arg(QDir::tempPath());
    QString sError;

    for (const CXMLNode& xObject : xPayload.getNodesByTagName(Aze::CStrings::s_sParamObject))
    {
        if (not Aze::CChunkedObjectTransfer::isChunkedObjectNode(xObject))
            continue;

        QString sObjectId = xObject.attributes().value(Aze::CStrings::s_sParamId);
        int iCount = 0;
        qint64 iTotalBytes = 0;

        if (not Aze::CChunkedObjectTransfer::parseChunkedObjectNode(xObject, iCount, iTotalBytes))
            return Aze::CError::eInvalidResponse;

        if (pDatabase != nullptr && pDatabase->fileWithIdExists(sObjectId))
            continue;

        CChunkAssembler oAssembler(sStagingParent, sObjectId);

        for (int iIndex = 0; iIndex < iCount; iIndex++)
        {
            Aze::CError::EErrorCode eNetworkCode = postNetworkRequest(Aze::CChunkedObjectTransfer::buildGetChunkRequest(sObjectId, iIndex));

            if (eNetworkCode == Aze::CError::eNetworkError)
                return eNetworkCode;

            if (m_xLastResponse.attributes().value(Aze::CStrings::s_sParamRequest) != Aze::CStrings::s_sParamGetChunk)
                return Aze::CError::fromResultNode(m_xLastResponse);

            CChunkDescriptor tChunk;

            if (not Aze::CChunkedObjectTransfer::parseChunkNode(m_xLastResponse, tChunk, sError)
                    || not oAssembler.addChunk(tChunk, sError))
            {
                oAssembler.discard();
                return Aze::CError::eInvalidResponse;
            }
        }

        QString sAssembledPath = QStringLiteral("%1/%2.assembled").arg(sStagingParent, sObjectId);

        if (not oAssembler.finalize(sObjectId, sAssembledPath, sError))
            return Aze::CError::eObjectStoreFailed;

        if (pAssembledObjectPaths != nullptr)
        {
            (*pAssembledObjectPaths)[sObjectId] = sAssembledPath;
        }
        else if (not Aze::CChunkedObjectTransfer::commitAssembledObject(pDatabase, sObjectId, sAssembledPath, sError))
        {
            QFile::remove(sAssembledPath);
            return Aze::CError::eObjectStoreFailed;
        }
    }

    return Aze::CError::eNone;
}

//-------------------------------------------------------------------------------------------------
