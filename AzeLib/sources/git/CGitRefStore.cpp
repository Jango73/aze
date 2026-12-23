// Qt
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>

// Application
#include "CGitRefStore.h"
#include "../CUtils.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

CGitRefStore::CGitRefStore(const QString& sGitFolder)
    : m_sGitFolder(sGitFolder)
{
    read();
}

//-------------------------------------------------------------------------------------------------

/*!
    Reads loose refs, packed refs and HEAD. \br
*/
void CGitRefStore::read()
{
    m_mRefs.clear();
    m_tHead = CGitRef();

    readPackedRefs();
    readLooseRefs(QDir(m_sGitFolder).filePath(QStringLiteral("refs")), QStringLiteral("refs"));

    QString sHeadPath = QDir(m_sGitFolder).filePath(QStringLiteral("HEAD"));
    QString sHead = CUtils::getTextFileContent(sHeadPath).trimmed();
    if (sHead.startsWith(QStringLiteral("ref: ")))
    {
        QString sTarget = sHead.mid(5).trimmed();
        m_tHead = CGitRef(sTarget, resolve(sTarget), true);
    }
    else
    {
        m_tHead = CGitRef(QStringLiteral("HEAD"), sHead, false);
    }
}

//-------------------------------------------------------------------------------------------------

QString CGitRefStore::readRefFile(const QString& sFilePath) const
{
    return CUtils::getTextFileContent(sFilePath).trimmed();
}

//-------------------------------------------------------------------------------------------------

/*!
    Reads loose ref files under \a sRootFolder. \br
*/
void CGitRefStore::readLooseRefs(const QString& sRootFolder, const QString& sPrefix)
{
    QDir tRoot(sRootFolder);
    if (not tRoot.exists())
        return;

    QDirIterator it(sRootFolder, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext())
    {
        QString sFilePath = it.next();
        QString sRelative = tRoot.relativeFilePath(sFilePath);
        QString sName = sPrefix + QStringLiteral("/") + sRelative;
        QString sValue = readRefFile(sFilePath);
        if (not sValue.isEmpty() && not sValue.startsWith(QStringLiteral("ref: ")))
            m_mRefs[sName] = sValue;
    }
}

//-------------------------------------------------------------------------------------------------

/*!
    Reads packed refs. Loose refs override packed refs. \br
*/
void CGitRefStore::readPackedRefs()
{
    QString sPackedPath = QDir(m_sGitFolder).filePath(QStringLiteral("packed-refs"));
    QFile tFile(sPackedPath);
    if (not tFile.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    while (not tFile.atEnd())
    {
        QString sLine = QString::fromUtf8(tFile.readLine()).trimmed();
        if (sLine.isEmpty() || sLine.startsWith(QLatin1Char('#')) || sLine.startsWith(QLatin1Char('^')))
            continue;
        int iSpace = sLine.indexOf(QLatin1Char(' '));
        if (iSpace <= 0)
            continue;
        QString sId = sLine.left(iSpace).trimmed();
        QString sName = sLine.mid(iSpace + 1).trimmed();
        if (sId.length() == 40 && not sName.isEmpty())
            m_mRefs[sName] = sId;
    }
}

//-------------------------------------------------------------------------------------------------

QList<CGitRef> CGitRefStore::branches() const
{
    QList<CGitRef> lRefs;
    for (auto it = m_mRefs.constBegin(); it != m_mRefs.constEnd(); ++it)
    {
        if (it.key().startsWith(QStringLiteral("refs/heads/")))
            lRefs << CGitRef(it.key().mid(QStringLiteral("refs/heads/").length()), it.value());
    }
    return lRefs;
}

//-------------------------------------------------------------------------------------------------

QList<CGitRef> CGitRefStore::tags() const
{
    QList<CGitRef> lRefs;
    for (auto it = m_mRefs.constBegin(); it != m_mRefs.constEnd(); ++it)
    {
        if (it.key().startsWith(QStringLiteral("refs/tags/")))
            lRefs << CGitRef(it.key().mid(QStringLiteral("refs/tags/").length()), it.value());
    }
    return lRefs;
}

//-------------------------------------------------------------------------------------------------

CGitRef CGitRefStore::head() const
{
    return m_tHead;
}

//-------------------------------------------------------------------------------------------------

QString CGitRefStore::resolve(const QString& sName) const
{
    if (m_mRefs.contains(sName))
        return m_mRefs.value(sName);
    if (sName.length() == 40)
        return sName;
    return QString();
}

//-------------------------------------------------------------------------------------------------

}
