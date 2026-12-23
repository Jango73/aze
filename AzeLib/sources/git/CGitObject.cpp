
// Qt
#include <QList>

// Application
#include "CGitObject.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

CGitObject::CGitObject(const QString& sId, const QByteArray& baRaw)
    : m_sId(sId)
    , m_baRaw(baRaw)
{
    EType eType = eBlob;
    qint64 iSize = 0;
    int iPayloadOffset = 0;
    if (parseHeader(baRaw, eType, iSize, iPayloadOffset))
        m_baPayload = baRaw.mid(iPayloadOffset);
}

//-------------------------------------------------------------------------------------------------

CGitObject::~CGitObject()
{
}

/************************************************************************/

/*!
    Returns the Git type name matching \a eType. \br
*/
QString CGitObject::typeName(EType eType)
{
    switch (eType)
    {
    case eBlob: return QStringLiteral("blob");
    case eTree: return QStringLiteral("tree");
    case eCommit: return QStringLiteral("commit");
    case eTag: return QStringLiteral("tag");
    }

    return QString();
}

//-------------------------------------------------------------------------------------------------

/*!
    Parses the Git object header of \a baRaw into \a eType, \a iSize and
    \a iPayloadOffset. \br
*/
bool CGitObject::parseHeader(const QByteArray& baRaw, EType& eType, qint64& iSize, int& iPayloadOffset)
{
    int iSeparator = baRaw.indexOf('\0');
    if (iSeparator < 0)
        return false;

    QList<QByteArray> lParts = baRaw.left(iSeparator).split(' ');
    if (lParts.size() != 2)
        return false;

    QString sTypeName = QString::fromLatin1(lParts[0]);
    bool bOk = false;
    iSize = lParts[1].toLongLong(&bOk);
    if (not bOk || iSize < 0)
        return false;

    if (sTypeName == QStringLiteral("blob")) eType = eBlob;
    else if (sTypeName == QStringLiteral("tree")) eType = eTree;
    else if (sTypeName == QStringLiteral("commit")) eType = eCommit;
    else if (sTypeName == QStringLiteral("tag")) eType = eTag;
    else return false;

    iPayloadOffset = iSeparator + 1;
    return (baRaw.size() - iPayloadOffset) == iSize;
}

//-------------------------------------------------------------------------------------------------

}
