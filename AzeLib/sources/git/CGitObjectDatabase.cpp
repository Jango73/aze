
// qt-plus
#include "Macros.h"

// Qt
#include <QDir>
#include <QFileInfo>
#include <QList>

// Application
#include "CGitObjectDatabase.h"
#include "CGitBlob.h"
#include "CGitCommit.h"
#include "CGitLooseObjectSource.h"
#include "CGitPackObjectSource.h"
#include "CGitTag.h"
#include "CGitTree.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

CGitObjectDatabase::CGitObjectDatabase(const QString& sGitFolder)
    : m_sGitFolder(sGitFolder)
{
    m_lSources << new CGitLooseObjectSource(sGitFolder);

    QDir tPackDirectory(QDir(sGitFolder).filePath(QStringLiteral("objects/pack")));
    QList<QFileInfo> lPackFiles = tPackDirectory.entryInfoList(QStringList() << QStringLiteral("*.pack"),
                                                         QDir::Files, QDir::Name);
    for (const QFileInfo& tPackInfo : lPackFiles)
    {
        CGitPackObjectSource* pPack = new CGitPackObjectSource(tPackInfo.absoluteFilePath());
        if (pPack->isValid())
        {
            pPack->setObjectDatabase(this);
            m_lSources << pPack;
        }
        else
        {
            delete pPack;
        }
    }
}

//-------------------------------------------------------------------------------------------------

CGitObjectDatabase::~CGitObjectDatabase()
{
    qDeleteAll(m_lSources);
}

/************************************************************************/

/*!
    Loads the raw object \a sId from the loose store or any pack. \br
*/
bool CGitObjectDatabase::loadRaw(const QString& sId, QByteArray& baRaw)
{
    QString sFullId = (sId.length() == 40) ? sId : resolveAbbreviated(sId);

    if (sFullId.isEmpty())
        return false;

    for (CGitObjectSource* pSource : m_lSources)
    {
        if (pSource->loadRaw(sFullId, baRaw))
            return true;
    }

    return false;
}

//-------------------------------------------------------------------------------------------------

/*!
    Loads and parses the Git object \a sId. \br
*/
CGitObject* CGitObjectDatabase::loadObject(const QString& sId)
{
    QByteArray baRaw;
    if (not loadRaw(sId, baRaw))
        return nullptr;

    CGitObject::EType eType = CGitObject::eBlob;
    qint64 iSize = 0;
    int iPayloadOffset = 0;
    if (not CGitObject::parseHeader(baRaw, eType, iSize, iPayloadOffset))
        return nullptr;

    QString sFullId = (sId.length() == 40) ? sId : resolveAbbreviated(sId);

    switch (eType)
    {
    case CGitObject::eBlob: return new CGitBlob(sFullId, baRaw);
    case CGitObject::eTree: return new CGitTree(sFullId, baRaw);
    case CGitObject::eCommit: return new CGitCommit(sFullId, baRaw);
    case CGitObject::eTag: return new CGitTag(sFullId, baRaw);
    }

    return nullptr;
}

//-------------------------------------------------------------------------------------------------

/*!
    Resolves an abbreviated hexadecimal object prefix to a full identifier. \br
*/
QString CGitObjectDatabase::resolveAbbreviated(const QString& sPrefix) const
{
    if (sPrefix.length() < 4 || sPrefix.length() > 40)
        return QString();

    QStringList lMatches;
    for (CGitObjectSource* pSource : m_lSources)
    {
        CGitPackObjectSource* pPack = dynamic_cast<CGitPackObjectSource*>(pSource);
        if (IS_NOT_NULL(pPack))
        {
            for (const QString& sId : pPack->objectIds())
            {
                if (sId.startsWith(sPrefix) && not lMatches.contains(sId))
                    lMatches << sId;
            }
        }
    }

    QDir tObjectsDirectory(QDir(m_sGitFolder).filePath(QStringLiteral("objects")));
    QStringList lFanout = tObjectsDirectory.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString& sFanout : lFanout)
    {
        if (sFanout.length() != 2 || not sPrefix.startsWith(sFanout))
            continue;
        QStringList lNames = QDir(tObjectsDirectory.filePath(sFanout)).entryList(QDir::Files);
        for (const QString& sName : lNames)
        {
            QString sId = sFanout + sName;
            if (sId.startsWith(sPrefix) && not lMatches.contains(sId))
                lMatches << sId;
        }
    }

    return (lMatches.size() == 1) ? lMatches.first() : QString();
}

//-------------------------------------------------------------------------------------------------

/*!
    Returns the identifiers listed in pack indexes. \br
*/
QStringList CGitObjectDatabase::allObjectIds() const
{
    QStringList lIds;
    for (CGitObjectSource* pSource : m_lSources)
    {
        CGitPackObjectSource* pPack = dynamic_cast<CGitPackObjectSource*>(pSource);
        if (IS_NOT_NULL(pPack))
            lIds << pPack->objectIds();
    }
    return lIds;
}

//-------------------------------------------------------------------------------------------------

}
