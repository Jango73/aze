
#pragma once

// Global
#include "../Aze_global.h"

// Qt
#include <QByteArray>
#include <QString>

//-------------------------------------------------------------------------------------------------

namespace Aze {

class AZE_SHARED_EXPORT CGitObject
{
public:

    enum EType
    {
        eBlob,
        eTree,
        eCommit,
        eTag
    };

    virtual ~CGitObject();

    QString id() const { return m_sId; }

    QByteArray rawContent() const { return m_baRaw; }

    QByteArray payload() const { return m_baPayload; }

    virtual EType type() const = 0;

    //-------------------------------------------------------------------------------------------------
    // Static control methods
    //-------------------------------------------------------------------------------------------------

    //! Returns the Git type name matching \a eType
    static QString typeName(EType eType);

    //! Parses the Git object header of \a baRaw into \a eType, \a iSize and \a iPayloadOffset
    static bool parseHeader(const QByteArray& baRaw, EType& eType, qint64& iSize, int& iPayloadOffset);

protected:

    CGitObject(const QString& sId, const QByteArray& baRaw);

    //-------------------------------------------------------------------------------------------------
    // Properties
    //-------------------------------------------------------------------------------------------------

private:

    QString m_sId;
    QByteArray m_baRaw;
    QByteArray m_baPayload;
};

}
