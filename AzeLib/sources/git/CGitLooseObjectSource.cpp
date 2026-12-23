
// Qt
#include <QDir>

// Application
#include "CGitLooseObjectSource.h"
#include "../CUtils.h"
#include "../zip/CInflateStream.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

CGitLooseObjectSource::CGitLooseObjectSource(const QString& sGitFolder)
    : m_sObjectsFolder(QDir(sGitFolder).filePath(QStringLiteral("objects")))
{
}

//-------------------------------------------------------------------------------------------------

/*!
    Reads and inflates the loose object \a sId. \br
*/
bool CGitLooseObjectSource::loadRaw(const QString& sId, QByteArray& baRaw)
{
    if (sId.length() != 40)
        return false;

    QString sFileName = m_sObjectsFolder + QLatin1Char('/') + sId.left(2)
            + QLatin1Char('/') + sId.mid(2);

    QByteArray baCompressed = CUtils::getBinaryFileContent(sFileName);
    if (baCompressed.isEmpty())
        return false;

    return CInflateStream::inflate(baCompressed, baRaw, true);
}

//-------------------------------------------------------------------------------------------------

}
