
// Qt
#include <QRegularExpression>

// Application
#include "CGitTag.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

CGitTag::CGitTag(const QString& sId, const QByteArray& baRaw)
    : CGitObject(sId, baRaw)
{
    parsePayload();
}

//-------------------------------------------------------------------------------------------------

/*!
    Parses the header lines and message of the tag payload. \br
*/
bool CGitTag::parsePayload()
{
    QByteArray baPayload = payload();
    int iHeaderEnd = baPayload.indexOf("\n\n");
    QByteArray baHeader = (iHeaderEnd < 0) ? baPayload : baPayload.left(iHeaderEnd);
    m_sMessage = (iHeaderEnd < 0) ? QString() : QString::fromUtf8(baPayload.mid(iHeaderEnd + 2)).trimmed();

    QRegularExpression tIdentity(QStringLiteral("^(.*) <([^>]*)> (\\d+) ([+-]\\d{4})$"));

    for (const QByteArray& baLine : baHeader.split('\n'))
    {
        QString sLine = QString::fromUtf8(baLine);

        if (sLine.startsWith(QStringLiteral("object ")))
            m_sObjectId = sLine.mid(7).trimmed();
        else if (sLine.startsWith(QStringLiteral("type ")))
            m_sObjectType = sLine.mid(5).trimmed();
        else if (sLine.startsWith(QStringLiteral("tag ")))
            m_sName = sLine.mid(4).trimmed();
        else if (sLine.startsWith(QStringLiteral("tagger ")))
        {
            QRegularExpressionMatch tMatch = tIdentity.match(sLine);
            if (not tMatch.hasMatch())
                continue;
            m_sTaggerName = tMatch.captured(1);
            m_sTaggerEmail = tMatch.captured(2);
            m_tTaggerDate = QDateTime::fromSecsSinceEpoch(tMatch.captured(3).toLongLong(), Qt::UTC);
        }
    }

    return m_sObjectId.length() == 40 && not m_sName.isEmpty();
}

//-------------------------------------------------------------------------------------------------

}
