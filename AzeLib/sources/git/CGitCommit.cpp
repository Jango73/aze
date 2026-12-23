
// Qt
#include <QDateTime>
#include <QRegularExpression>

// Application
#include "CGitCommit.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

CGitCommit::CGitCommit(const QString& sId, const QByteArray& baRaw)
    : CGitObject(sId, baRaw)
{
    parsePayload();
}

//-------------------------------------------------------------------------------------------------

/*!
    Parses the header lines and message of the commit payload. \br
*/
bool CGitCommit::parsePayload()
{
    QByteArray baPayload = payload();
    int iHeaderEnd = baPayload.indexOf("\n\n");
    QByteArray baHeader = (iHeaderEnd < 0) ? baPayload : baPayload.left(iHeaderEnd);
    m_sMessage = (iHeaderEnd < 0) ? QString() : QString::fromUtf8(baPayload.mid(iHeaderEnd + 2)).trimmed();

    QRegularExpression tIdentity(QStringLiteral("^(.*) <([^>]*)> (\\d+) ([+-]\\d{4})$"));

    for (const QByteArray& baLine : baHeader.split('\n'))
    {
        QString sLine = QString::fromUtf8(baLine);

        if (sLine.startsWith(QStringLiteral("tree ")))
        {
            m_sTreeId = sLine.mid(5).trimmed();
        }
        else if (sLine.startsWith(QStringLiteral("parent ")))
        {
            m_lParentIds << sLine.mid(7).trimmed();
        }
        else if (sLine.startsWith(QStringLiteral("author ")) || sLine.startsWith(QStringLiteral("committer ")))
        {
            QRegularExpressionMatch tMatch = tIdentity.match(sLine);
            if (not tMatch.hasMatch())
                continue;

            QDateTime tDate = QDateTime::fromSecsSinceEpoch(tMatch.captured(3).toLongLong(), Qt::UTC);
            bool bAuthor = sLine.startsWith(QStringLiteral("author "));
            if (bAuthor)
            {
                m_sAuthorName = tMatch.captured(1);
                m_sAuthorEmail = tMatch.captured(2);
                m_tAuthorDate = tDate;
            }
            else
            {
                m_sCommitterName = tMatch.captured(1);
                m_sCommitterEmail = tMatch.captured(2);
                m_tCommitterDate = tDate;
            }
        }
    }

    return m_sTreeId.length() == 40;
}

//-------------------------------------------------------------------------------------------------

}
