
#pragma once

// Global
#include "Aze_global.h"

// Qt
#include <QStringList>

// qt-plus
#include "File/CChunkedTransfer.h"
#include "CXMLNode.h"

// Application
#include "CError.h"

//-------------------------------------------------------------------------------------------------

namespace Aze {

class CDatabase;

//! Bridges the generic qt-plus chunking module with the Aze object protocol
class AZE_SHARED_EXPORT CChunkedObjectTransfer
{
public:

    static const int s_iLargeObjectThreshold = 8 * 1024 * 1024;
    static const qint64 s_iDefaultMaxChunkedObjectBytes = 1024LL * 1024 * 1024;

    //-------------------------------------------------------------------------------------------------
    // Control methods
    //-------------------------------------------------------------------------------------------------

    //! Returns true when \a sObjectId is a 64 character hexadecimal SHA-256 identifier
    static bool isValidObjectId(const QString& sObjectId);

    //! Returns true when an object of \a iObjectBytes is transferred out of band in chunks
    static bool shouldChunk(qint64 iObjectBytes);

    //! Builds the chunked object node describing \a sObjectId of \a iTotalBytes
    static CXMLNode buildChunkedObjectNode(const QString& sObjectId, qint64 iTotalBytes);

    //! Returns true when \a xObject carries the chunked transfer marker
    static bool isChunkedObjectNode(const CXMLNode& xObject);

    //! Returns the distinct chunked object identifiers declared in \a xPayload
    static QStringList chunkedObjectIds(const CXMLNode& xPayload);

    //! Reads the declared chunk count and total byte count from \a xObject
    static bool parseChunkedObjectNode(const CXMLNode& xObject, int& iCount, qint64& iTotalBytes);

    //! Splits the stored object \a sObjectId from \a pDatabase into bounded chunks
    static QVector<CChunkDescriptor> splitObject(CDatabase* pDatabase, const QString& sObjectId, QString& sError);

    //! Builds a put-chunk request for \a tChunk
    static CXMLNode buildPutChunkRequest(const CChunkDescriptor& tChunk);

    //! Builds a get-chunk request for chunk \a iIndex of \a sObjectId
    static CXMLNode buildGetChunkRequest(const QString& sObjectId, int iIndex);

    //! Builds the get-chunk response carrying \a tChunk
    static CXMLNode buildGetChunkResponse(const CChunkDescriptor& tChunk);

    //! Parses a chunk node into \a tChunk, checking base64 content and descriptor geometry
    static bool parseChunkNode(const CXMLNode& xNode, CChunkDescriptor& tChunk, QString& sError);

    //! Stages a put-chunk request into \a pDatabase and commits the object when all chunks arrive
    static CError::EErrorCode applyPutChunkRequest(const CXMLNode& xRequest, CDatabase* pDatabase, qint64 iMaxObjectBytes, QString& sDetail);

    //! Builds the get-chunk response for \a xRequest from \a pDatabase
    static CError::EErrorCode buildGetChunkResponseFromRequest(const CXMLNode& xRequest, CDatabase* pDatabase, CXMLNode& xResponse, QString& sDetail);

    //! Commits the assembled raw file at \a sAssembledPath into \a pDatabase as \a sObjectId
    static bool commitAssembledObject(CDatabase* pDatabase, const QString& sObjectId, const QString& sAssembledPath, QString& sError);
};

//-------------------------------------------------------------------------------------------------

} // namespace Aze
