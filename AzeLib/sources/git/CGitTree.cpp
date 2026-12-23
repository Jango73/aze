
// Qt
#include <QByteArray>

// Application
#include "CGitTree.h"
#include "../CUtils.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

CGitTree::CGitTree(const QString& sId, const QByteArray& baRaw)
    : CGitObject(sId, baRaw)
{
    parseEntries();
}

//-------------------------------------------------------------------------------------------------

/*!
    Parses the binary tree payload into entries. \br
*/
bool CGitTree::parseEntries()
{
    QByteArray baData = payload();
    int iOffset = 0;

    while (iOffset < baData.size())
    {
        int iSpace = baData.indexOf(' ', iOffset);
        if (iSpace < 0)
            return false;

        int iNull = baData.indexOf('\0', iSpace + 1);
        if (iNull < 0 || iNull + 21 > baData.size())
            return false;

        QString sMode = QString::fromLatin1(baData.mid(iOffset, iSpace - iOffset));
        QString sName = QString::fromUtf8(baData.mid(iSpace + 1, iNull - iSpace - 1));
        QString sId = QString::fromLatin1(baData.mid(iNull + 1, 20).toHex());
        m_lEntries << CGitTreeEntry(sMode, sName, sId);
        iOffset = iNull + 21;
    }

    return true;
}

//-------------------------------------------------------------------------------------------------

}
