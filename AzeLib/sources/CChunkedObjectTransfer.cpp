
// Qt
#include <QFile>
#include <QFileInfo>
#include <QStringLiteral>

// qt-plus
#include "File/CChunkAssembler.h"

// Application
#include "CChunkedObjectTransfer.h"
#include "CStrings.h"
#include "objects/CDatabase.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

/*!
    Returns true when \a sObjectId is a 64 character hexadecimal SHA-256 identifier.
*/
bool CChunkedObjectTransfer::isValidObjectId(const QString& sObjectId)
{
    if (sObjectId.length() != 64)
        return false;

    for (const QChar tChar : sObjectId)
    {
        bool bHexDigit = (tChar >= QLatin1Char('0') && tChar <= QLatin1Char('9'))
                         || (tChar >= QLatin1Char('a') && tChar <= QLatin1Char('f'))
                         || (tChar >= QLatin1Char('A') && tChar <= QLatin1Char('F'));

        if (not bHexDigit)
            return false;
    }

    return true;
}

//-------------------------------------------------------------------------------------------------

/*!
    Returns true when an object of \a iObjectBytes is transferred out of band in chunks.
*/
bool CChunkedObjectTransfer::shouldChunk(qint64 iObjectBytes)
{
    return iObjectBytes >= s_iLargeObjectThreshold;
}

//-------------------------------------------------------------------------------------------------

/*!
    Builds the chunked object node describing \a sObjectId of \a iTotalBytes. \br\br
    The node declares the chunk count and total byte count so the receiver can
    fetch every chunk out of band before applying the payload.
*/
CXMLNode CChunkedObjectTransfer::buildChunkedObjectNode(const QString& sObjectId, qint64 iTotalBytes)
{
    CXMLNode xObject(CStrings::s_sParamObject);
    xObject.attributes()[CStrings::s_sParamId] = sObjectId;
    xObject.attributes()[CStrings::s_sParamSize] = QString::number(iTotalBytes);
    xObject.attributes()[CStrings::s_sParamCount] = QString::number(
                (iTotalBytes + CChunkedTransfer::s_iDefaultChunkBytes - 1) / CChunkedTransfer::s_iDefaultChunkBytes);
    xObject.setValue(CStrings::s_sChunkedMarker);
    return xObject;
}

//-------------------------------------------------------------------------------------------------

/*!
    Returns true when \a xObject carries the chunked transfer marker.
*/
bool CChunkedObjectTransfer::isChunkedObjectNode(const CXMLNode& xObject)
{
    return xObject.value() == CStrings::s_sChunkedMarker;
}

//-------------------------------------------------------------------------------------------------

/*!
    Returns the distinct chunked object identifiers declared in \a xPayload.
*/
QStringList CChunkedObjectTransfer::chunkedObjectIds(const CXMLNode& xPayload)
{
    QStringList lIds;

    for (const CXMLNode& xObject : xPayload.getNodesByTagName(CStrings::s_sParamObject))
    {
        QString sObjectId = xObject.attributes().value(CStrings::s_sParamId);

        if (isChunkedObjectNode(xObject) && isValidObjectId(sObjectId) && not lIds.contains(sObjectId))
            lIds << sObjectId;
    }

    return lIds;
}

//-------------------------------------------------------------------------------------------------

/*!
    Reads the declared chunk count and total byte count from \a xObject. \br\br
    Returns false when the node is not a valid chunked object descriptor.
*/
bool CChunkedObjectTransfer::parseChunkedObjectNode(const CXMLNode& xObject, int& iCount, qint64& iTotalBytes)
{
    if (not isChunkedObjectNode(xObject))
        return false;

    if (not isValidObjectId(xObject.attributes().value(CStrings::s_sParamId)))
        return false;

    bool bCountOk = false;
    bool bSizeOk = false;
    iCount = xObject.attributes().value(CStrings::s_sParamCount).toInt(&bCountOk);
    iTotalBytes = xObject.attributes().value(CStrings::s_sParamSize).toLongLong(&bSizeOk);

    if (not bCountOk || not bSizeOk || iCount <= 0 || iTotalBytes < 0)
        return false;

    int iComputedCount = static_cast<int>((iTotalBytes + CChunkedTransfer::s_iDefaultChunkBytes - 1)
                                          / CChunkedTransfer::s_iDefaultChunkBytes);

    if (iComputedCount == 0)
        iComputedCount = 1;

    return iCount == iComputedCount;
}

//-------------------------------------------------------------------------------------------------

/*!
    Splits the stored object \a sObjectId from \a pDatabase into bounded chunks. \br\br
    Verifies the object digest before splitting and sets \a sError on failure.
*/
QVector<CChunkDescriptor> CChunkedObjectTransfer::splitObject(CDatabase* pDatabase, const QString& sObjectId, QString& sError)
{
    QVector<CChunkDescriptor> lChunks;

    if (pDatabase == nullptr || not isValidObjectId(sObjectId))
    {
        sError = QStringLiteral("invalid database or object identifier");
        return lChunks;
    }

    if (not pDatabase->fileWithIdExists(sObjectId))
    {
        sError = QStringLiteral("object %1 is missing").arg(sObjectId);
        return lChunks;
    }

    QByteArray baData = pDatabase->getObject(sObjectId);

    if (CChunkedTransfer::digest(baData) != sObjectId)
    {
        sError = QStringLiteral("object %1 failed digest verification").arg(sObjectId);
        return lChunks;
    }

    lChunks = CChunkedTransfer::split(baData, CChunkedTransfer::s_iDefaultChunkBytes, sObjectId);

    if (lChunks.isEmpty())
        sError = QStringLiteral("could not split object %1").arg(sObjectId);

    return lChunks;
}

//-------------------------------------------------------------------------------------------------

/*!
    Builds a put-chunk request for \a tChunk.
*/
CXMLNode CChunkedObjectTransfer::buildPutChunkRequest(const CChunkDescriptor& tChunk)
{
    CXMLNode xRequest("");
    xRequest.attributes()[CStrings::s_sParamRequest] = CStrings::s_sParamPutChunk;
    xRequest.attributes()[CStrings::s_sParamId] = tChunk.m_sTransferId;
    xRequest.attributes()[CStrings::s_sParamIndex] = QString::number(tChunk.m_iIndex);
    xRequest.attributes()[CStrings::s_sParamCount] = QString::number(tChunk.m_iCount);
    xRequest.attributes()[CStrings::s_sParamChunkBytes] = QString::number(tChunk.m_iChunkBytes);
    xRequest.attributes()[CStrings::s_sParamSize] = QString::number(tChunk.m_iTotalBytes);
    xRequest.setValue(CStrings::s_sBase64Marker + QString(tChunk.m_baData.toBase64()));
    return xRequest;
}

//-------------------------------------------------------------------------------------------------

/*!
    Builds a get-chunk request for chunk \a iIndex of \a sObjectId.
*/
CXMLNode CChunkedObjectTransfer::buildGetChunkRequest(const QString& sObjectId, int iIndex)
{
    CXMLNode xRequest("");
    xRequest.attributes()[CStrings::s_sParamRequest] = CStrings::s_sParamGetChunk;
    xRequest.attributes()[CStrings::s_sParamId] = sObjectId;
    xRequest.attributes()[CStrings::s_sParamIndex] = QString::number(iIndex);
    return xRequest;
}

//-------------------------------------------------------------------------------------------------

/*!
    Builds the get-chunk response carrying \a tChunk.
*/
CXMLNode CChunkedObjectTransfer::buildGetChunkResponse(const CChunkDescriptor& tChunk)
{
    CXMLNode xResponse = buildPutChunkRequest(tChunk);
    xResponse.attributes()[CStrings::s_sParamRequest] = CStrings::s_sParamGetChunk;
    return xResponse;
}

//-------------------------------------------------------------------------------------------------

/*!
    Parses a chunk node into \a tChunk, checking base64 content and descriptor geometry.
*/
bool CChunkedObjectTransfer::parseChunkNode(const CXMLNode& xNode, CChunkDescriptor& tChunk, QString& sError)
{
    tChunk = CChunkDescriptor();
    QString sContent = xNode.value();

    if (not sContent.startsWith(CStrings::s_sBase64Marker))
    {
        sError = QStringLiteral("chunk payload lacks base64 marker");
        return false;
    }

    tChunk.m_sTransferId = xNode.attributes().value(CStrings::s_sParamId);

    bool bIndexOk = false;
    bool bCountOk = false;
    bool bChunkBytesOk = false;
    bool bSizeOk = false;

    tChunk.m_iIndex = xNode.attributes().value(CStrings::s_sParamIndex).toInt(&bIndexOk);
    tChunk.m_iCount = xNode.attributes().value(CStrings::s_sParamCount).toInt(&bCountOk);
    tChunk.m_iChunkBytes = xNode.attributes().value(CStrings::s_sParamChunkBytes).toInt(&bChunkBytesOk);
    tChunk.m_iTotalBytes = xNode.attributes().value(CStrings::s_sParamSize).toLongLong(&bSizeOk);

    if (not bIndexOk || not bCountOk || not bChunkBytesOk || not bSizeOk)
    {
        sError = QStringLiteral("chunk geometry attributes are invalid");
        return false;
    }

    sContent.remove(0, CStrings::s_sBase64Marker.length());
    tChunk.m_baData = QByteArray::fromBase64(sContent.toLatin1());

    if (not isValidObjectId(tChunk.m_sTransferId)
            || tChunk.m_iChunkBytes <= 0
            || tChunk.m_iChunkBytes > CChunkedTransfer::s_iDefaultChunkBytes
            || not CChunkedTransfer::validateDescriptor(tChunk, tChunk.m_iCount, tChunk.m_iTotalBytes, sError))
    {
        return false;
    }

    return true;
}

//-------------------------------------------------------------------------------------------------

/*!
    Stages a put-chunk request into \a pDatabase and commits the object when every
    chunk has arrived. \br\br
    Chunks are deduplicated by index and validated against the declared geometry.
    The object is published only when the reassembled content SHA-256 matches
    the declared object identifier. \br
    \a xRequest is the put-chunk payload, \a pDatabase is the target repository
    database, \a iMaxObjectBytes bounds the total decoded object size \br
    \a sDetail receives the error detail on failure \br
*/
CError::EErrorCode CChunkedObjectTransfer::applyPutChunkRequest(const CXMLNode& xRequest, CDatabase* pDatabase, qint64 iMaxObjectBytes, QString& sDetail)
{
    if (pDatabase == nullptr)
        return CError::eNotARepository;

    CChunkDescriptor tChunk;
    QString sError;

    if (not parseChunkNode(xRequest, tChunk, sError))
    {
        sDetail = sError;
        return CError::eInvalidResponse;
    }

    if (tChunk.m_iTotalBytes > iMaxObjectBytes)
    {
        sDetail = QStringLiteral("chunked object exceeds %1 bytes").arg(iMaxObjectBytes);
        return CError::eRequestTooLarge;
    }

    if (pDatabase->fileWithIdExists(tChunk.m_sTransferId))
        return CError::eNone;

    CChunkAssembler oAssembler(pDatabase->chunkStagingPath(), tChunk.m_sTransferId);

    if (not oAssembler.addChunk(tChunk, sError))
    {
        sDetail = sError;
        return CError::eObjectStoreFailed;
    }

    if (not oAssembler.isComplete())
        return CError::eNone;

    QString sAssembledPath = QStringLiteral("%1/%2.assembled")
            .arg(pDatabase->chunkStagingPath(), tChunk.m_sTransferId);

    if (not oAssembler.finalize(tChunk.m_sTransferId, sAssembledPath, sError)
            || not commitAssembledObject(pDatabase, tChunk.m_sTransferId, sAssembledPath, sError))
    {
        QFile::remove(sAssembledPath);
        sDetail = QStringLiteral("%1: %2").arg(tChunk.m_sTransferId, sError);
        return CError::eObjectStoreFailed;
    }

    return CError::eNone;
}

//-------------------------------------------------------------------------------------------------

/*!
    Builds the get-chunk response for \a xRequest from \a pDatabase. \br\br
    Verifies the stored object digest and returns the requested bounded chunk
    with its full geometry. \br
    \a xRequest is the get-chunk request \br
    \a pDatabase is the repository database holding the object \br
    \a xResponse receives the chunk response on success \br
    \a sDetail receives the error detail on failure \br
*/
CError::EErrorCode CChunkedObjectTransfer::buildGetChunkResponseFromRequest(const CXMLNode& xRequest, CDatabase* pDatabase, CXMLNode& xResponse, QString& sDetail)
{
    if (pDatabase == nullptr)
        return CError::eNotARepository;

    QString sObjectId = xRequest.attributes().value(CStrings::s_sParamId);
    bool bIndexOk = false;
    int iIndex = xRequest.attributes().value(CStrings::s_sParamIndex).toInt(&bIndexOk);

    if (not isValidObjectId(sObjectId) || not bIndexOk || iIndex < 0)
    {
        sDetail = QStringLiteral("invalid get-chunk request");
        return CError::eInvalidResponse;
    }

    if (not pDatabase->fileWithIdExists(sObjectId))
    {
        sDetail = sObjectId;
        return CError::eNoSuchFile;
    }

    QByteArray baData = pDatabase->getObject(sObjectId);
    QString sDigest = CChunkedTransfer::digest(baData);

    if (sDigest != sObjectId)
    {
        sDetail = QStringLiteral("object %1 failed digest verification").arg(sObjectId);
        return CError::eObjectStoreFailed;
    }

    QString sError;
    QVector<CChunkDescriptor> lChunks = CChunkedTransfer::split(baData, CChunkedTransfer::s_iDefaultChunkBytes, sObjectId);

    if (iIndex >= lChunks.size())
    {
        sDetail = QStringLiteral("chunk index out of range");
        return CError::eInvalidResponse;
    }

    Q_UNUSED(sError)
    xResponse = buildGetChunkResponse(lChunks[iIndex]);
    return CError::eNone;
}

//-------------------------------------------------------------------------------------------------

/*!
    Commits the assembled raw file at \a sAssembledPath into \a pDatabase as
    \a sObjectId and removes the temporary file. \br
*/
bool CChunkedObjectTransfer::commitAssembledObject(CDatabase* pDatabase, const QString& sObjectId, const QString& sAssembledPath, QString& sError)
{
    if (pDatabase == nullptr || not isValidObjectId(sObjectId))
    {
        sError = QStringLiteral("invalid database or object identifier");
        return false;
    }

    QFile tAssembledFile(sAssembledPath);

    if (not tAssembledFile.open(QIODevice::ReadOnly))
    {
        sError = QStringLiteral("could not read assembled object: %1").arg(tAssembledFile.errorString());
        return false;
    }

    QByteArray baData = tAssembledFile.readAll();
    tAssembledFile.close();

    if (not pDatabase->storeObject(sObjectId, baData))
    {
        sError = QStringLiteral("object %1 failed integrity check").arg(sObjectId);
        return false;
    }

    QFile::remove(sAssembledPath);
    return true;
}

//-------------------------------------------------------------------------------------------------

} // namespace Aze
