
// Application
#include "CGitObjectSource.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

CGitObjectSource::~CGitObjectSource()
{
}

/************************************************************************/

/*!
    Returns the lowercase hexadecimal representation of \a baRawId. \br
*/
QString CGitObjectSource::hexId(const QByteArray& baRawId)
{
    return QString::fromLatin1(baRawId.toHex());
}

//-------------------------------------------------------------------------------------------------

/*!
    Returns the 20-byte raw identifier for \a sHexId. \br
*/
QByteArray CGitObjectSource::rawId(const QString& sHexId)
{
    return QByteArray::fromHex(sHexId.toLatin1());
}

//-------------------------------------------------------------------------------------------------

}
