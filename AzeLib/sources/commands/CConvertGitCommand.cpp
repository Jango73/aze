// Qt
#include <QDebug>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>

// Application
#include "CConvertGitCommand.h"
#include "CCreateBranchCommand.h"
#include "../CGlobalConfiguration.h"
#include "../CRepository.h"
#include "../CUtils.h"
#include "../git/CGitBlob.h"
#include "../git/CGitCommit.h"
#include "../git/CGitTag.h"
#include "../git/CGitTree.h"
#include "../objects/CTag.h"
#include "../zip/CZipArchiveWriter.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

/*!
    Returns the cleaned absolute representation of \a sPath. \br
*/
QString CConvertGitCommand::resolvePath(const QString& sPath) const
{
    return QDir::cleanPath(QFileInfo(sPath).absoluteFilePath());
}

//-------------------------------------------------------------------------------------------------

/*!
    Removes the Aze repository created by a failed conversion. \br
    \a bAzeExisted tells whether the Aze data folder existed before conversion. \br
*/
void CConvertGitCommand::rollback(bool bAzeExisted)
{
    if (not bAzeExisted)
    {
        QDir(m_pRepository->database()->dataPath()).removeRecursively();

        if (m_sFromPath != m_sToPath)
        {
            QDir tTargetDirectory(m_sToPath);
            if (tTargetDirectory.exists() and tTargetDirectory.isEmpty())
                QDir().rmdir(m_sToPath);
        }
    }
}

/************************************************************************/

/*!
    Constructs a CConvertGitCommand. \br\br
    \a pRepository is the repository to fill. \a sFromPath is the source Git
    repository path and \a sToPath is the target Aze repository path. \br
*/
CConvertGitCommand::CConvertGitCommand(CRepository* pRepository, const QString& sFromPath, const QString& sToPath)
    : CBaseCommand(pRepository)
    , m_sFromPath(resolvePath(sFromPath.isEmpty() ? m_pRepository->database()->rootPath() : sFromPath))
    , m_sToPath(resolvePath(sToPath.isEmpty() ? m_pRepository->database()->rootPath() : sToPath))
    , m_bDeleteGit(sToPath.isEmpty() or m_sFromPath == m_sToPath)
{
}

//-------------------------------------------------------------------------------------------------

/*!
    Converts the Git repository to an Aze repository. \br\br
    The Git folder is archived to `.aze/git-backup.zip` and deleted only after the
    full conversion succeeds and only when no distinct target path was given. When a
    distinct target path is given, the Git folder is left untouched and no backup
    archive is written. \br
*/
CError::EErrorCode CConvertGitCommand::execute()
{
    CGitRepository tGitRepository(m_sFromPath);

    if (not tGitRepository.isValid())
        return CError::eNotAGitRepository;

    QString sBackupFileName = QDir(m_pRepository->database()->dataPath()).filePath(CStrings::s_sGitBackupFileName);
    if (m_bDeleteGit and QFileInfo::exists(sBackupFileName))
        return CError::eGitBackupAlreadyExists;

    QDir tAzeDirectory(m_pRepository->database()->dataPath());
    bool bAzeExisted = tAzeDirectory.exists();

    if (not QDir().mkpath(m_sToPath))
        return CError::eCouldNotConvertFromGit;

    if (not m_pRepository->database()->init())
    {
        rollback(bAzeExisted);
        return CError::eCouldNotConvertFromGit;
    }

    QMap<QString, QString> mCommitMap;
    QSet<QString> sWarnings;

    CError::EErrorCode eCode = convertCommits(tGitRepository, mCommitMap, sWarnings);
    if (eCode != CError::eNone)
    {
        rollback(bAzeExisted);
        return eCode;
    }

    eCode = createReferences(tGitRepository, mCommitMap, sWarnings);
    if (eCode != CError::eNone)
    {
        rollback(bAzeExisted);
        return eCode;
    }

    eCode = m_pRepository->writeGeneralInformation();
    if (eCode != CError::eNone)
    {
        rollback(bAzeExisted);
        return eCode;
    }

    m_pRepository->setOk(true);

    if (m_bDeleteGit)
    {
        QDir().mkpath(m_pRepository->database()->dataPath());
        CZipArchiveWriter tZipWriter;
        if (not tZipWriter.compressDirectory(tGitRepository.gitFolder(), sBackupFileName))
        {
            QFile::remove(sBackupFileName);
            rollback(bAzeExisted);
            return CError::eCouldNotConvertFromGit;
        }

        if (not QDir(tGitRepository.gitFolder()).removeRecursively())
        {
            rollback(bAzeExisted);
            return CError::eCouldNotConvertFromGit;
        }
    }

    for (const QString& sWarning : sWarnings)
        qWarning() << sWarning;

    return CError::eNone;
}

//-------------------------------------------------------------------------------------------------

/*!
    Imports reachable Git commits into Aze commits. \br
*/
CError::EErrorCode CConvertGitCommand::convertCommits(CGitRepository& tGitRepository, QMap<QString, QString>& mCommitMap, QSet<QString>& sWarnings)
{
    QStringList lRoots;
    QList<CGitRef> lBranches = tGitRepository.refs().branches();
    QList<CGitRef> lTags = tGitRepository.refs().tags();

    for (const CGitRef& tRef : lBranches)
    {
        if (not tRef.m_sId.isEmpty())
            lRoots << tRef.m_sId;
    }

    for (const CGitRef& tRef : lTags)
    {
        if (tRef.m_sId.isEmpty())
            continue;

        CGitObject* pObject = tGitRepository.database().loadObject(tRef.m_sId);
        CGitTag* pTag = dynamic_cast<CGitTag*>(pObject);
        if (IS_NOT_NULL(pTag))
        {
            QString sTarget = pTag->objectId();
            if (pTag->objectType() == QStringLiteral("commit"))
                lRoots << sTarget;
            else
                warnOnce(sWarnings, QStringLiteral("Tag target type without Aze equivalent was ignored."));
            delete pObject;
            continue;
        }
        delete pObject;
        lRoots << tRef.m_sId;
    }

    CGitRef tHead = tGitRepository.refs().head();
    if (not tHead.m_sId.isEmpty())
        lRoots << tHead.m_sId;

    QStringList lCommitIds;
    QSet<QString> sVisited;
    for (const QString& sRoot : lRoots)
    {
        CError::EErrorCode eCode = collectCommitIds(tGitRepository, sRoot, lCommitIds, sVisited);
        if (eCode != CError::eNone)
            return eCode;
    }

    // Create commits in reverse topological-ish order (parents first)
    // collectCommitIds walks parents first? no; we'll do post-order
    for (const QString& sGitId : lCommitIds)
    {
        if (mCommitMap.contains(sGitId))
            continue;

        CGitObject* pObject = tGitRepository.database().loadObject(sGitId);
        CGitCommit* pGitCommit = dynamic_cast<CGitCommit*>(pObject);
        if (IS_NULL(pGitCommit))
        {
            delete pObject;
            return CError::eGitObjectMissing;
        }

        CCommit* pCommit = new CCommit(this);
        pCommit->setAuthor(pGitCommit->authorName());
        pCommit->setDate(pGitCommit->authorDate().toUTC().toString(Qt::ISODate));
        pCommit->setMessage(pGitCommit->message());

        for (const QString& sParentId : pGitCommit->parentIds())
        {
            if (mCommitMap.contains(sParentId))
                pCommit->parents() << mCommitMap.value(sParentId);
        }

        if (pGitCommit->parentIds().size() > 2)
            warnOnce(sWarnings, QStringLiteral("Octopus merge parents beyond Aze support were partially imported."));

        CError::EErrorCode eCode = importTree(tGitRepository, pGitCommit->treeId(), QString(), pCommit, sWarnings);
        if (eCode != CError::eNone)
        {
            delete pCommit;
            delete pObject;
            return eCode;
        }

        QString sAzeId = m_pRepository->database()->storeCommit(pCommit);
        mCommitMap[sGitId] = sAzeId;
        delete pCommit;
        delete pObject;
    }

    return CError::eNone;
}

//-------------------------------------------------------------------------------------------------

/*!
    Collects reachable commit identifiers in parent-first order. \br
*/
CError::EErrorCode CConvertGitCommand::collectCommitIds(CGitRepository& tGitRepository, const QString& sGitId, QStringList& lCommitIds, QSet<QString>& sVisited)
{
    if (sGitId.isEmpty() || sVisited.contains(sGitId))
        return CError::eNone;

    CGitObject* pObject = tGitRepository.database().loadObject(sGitId);
    CGitCommit* pGitCommit = dynamic_cast<CGitCommit*>(pObject);
    if (IS_NULL(pGitCommit))
    {
        delete pObject;
        return CError::eGitObjectMissing;
    }

    sVisited.insert(sGitId);

    for (const QString& sParentId : pGitCommit->parentIds())
    {
        CError::EErrorCode eCode = collectCommitIds(tGitRepository, sParentId, lCommitIds, sVisited);
        if (eCode != CError::eNone)
        {
            delete pObject;
            return eCode;
        }
    }

    lCommitIds << sGitId;
    delete pObject;
    return CError::eNone;
}

//-------------------------------------------------------------------------------------------------

/*!
    Imports a Git tree into \a pCommit file entries. \br
*/
CError::EErrorCode CConvertGitCommand::importTree(CGitRepository& tGitRepository, const QString& sTreeId, const QString& sPrefix, CCommit* pCommit, QSet<QString>& sWarnings)
{
    CGitObject* pObject = tGitRepository.database().loadObject(sTreeId);
    CGitTree* pTree = dynamic_cast<CGitTree*>(pObject);
    if (IS_NULL(pTree))
    {
        delete pObject;
        return CError::eGitObjectMissing;
    }

    for (const CGitTreeEntry& tEntry : pTree->entries())
    {
        QString sRelativeName = sPrefix.isEmpty() ? tEntry.name() : (sPrefix + CStrings::s_sPathSep + tEntry.name());

        if (tEntry.isFolder())
        {
            CError::EErrorCode eCode = importTree(tGitRepository, tEntry.id(), sRelativeName, pCommit, sWarnings);
            if (eCode != CError::eNone)
            {
                delete pObject;
                return eCode;
            }
            continue;
        }

        if (tEntry.isSubmodule())
        {
            warnOnce(sWarnings, QStringLiteral("Git submodules were ignored."));
            continue;
        }

        CGitObject* pBlobObject = tGitRepository.database().loadObject(tEntry.id());
        CGitBlob* pBlob = dynamic_cast<CGitBlob*>(pBlobObject);
        if (IS_NULL(pBlob))
        {
            delete pBlobObject;
            delete pObject;
            return CError::eGitObjectMissing;
        }

        QString sObjectId = CUtils::idFromByteArray(pBlob->payload());
        if (not m_pRepository->database()->storeObject(sObjectId, pBlob->payload()))
        {
            delete pBlobObject;
            delete pObject;
            return CError::eObjectStoreFailed;
        }

        CFileEntry tFileEntry;
        tFileEntry.setRelativeFileName(sRelativeName);
        tFileEntry.setId(sObjectId);
        tFileEntry.setAttributes(CFileAttributes::fromGitMode(tEntry.mode()));
        pCommit->files()[sRelativeName] = tFileEntry;

        delete pBlobObject;
    }

    delete pObject;
    return CError::eNone;
}

//-------------------------------------------------------------------------------------------------

/*!
    Creates Aze branches and tags from Git refs. \br
*/
CError::EErrorCode CConvertGitCommand::createReferences(CGitRepository& tGitRepository, const QMap<QString, QString>& mCommitMap, QSet<QString>& sWarnings)
{
    QSet<QString> sUsedNames;
    QMap<QString, QString> mNameMap;
    bool bCollision = false;

    QList<CGitRef> lBranches = tGitRepository.refs().branches();
    for (const CGitRef& tRef : lBranches)
    {
        QString sAzeName = mapBranchName(tRef.m_sName, sUsedNames, mNameMap, bCollision);
        if (bCollision)
            return CError::eCouldNotConvertFromGit;

        QString sAzeTip = mCommitMap.value(tRef.m_sId);
        if (sAzeTip.isEmpty())
        {
            warnOnce(sWarnings, QStringLiteral("A Git branch points to an unmapped commit and was ignored."));
            continue;
        }

        CBranch* pBranch = new CBranch(this);
        pBranch->setRootCommitId(sAzeTip);
        pBranch->setTipCommitId(sAzeTip);
        pBranch->setType(CEnums::eBranch);
        pBranch->setDate(QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
        pBranch->toNode().save(m_pRepository->database()->composeBranchFileName(sAzeName));
        delete pBranch;
    }

    QList<CGitRef> lTags = tGitRepository.refs().tags();
    for (const CGitRef& tRef : lTags)
    {
        QString sAzeName = mapBranchName(tRef.m_sName, sUsedNames, mNameMap, bCollision);
        if (bCollision)
            return CError::eCouldNotConvertFromGit;

        QString sTargetId = tRef.m_sId;
        CGitObject* pObject = tGitRepository.database().loadObject(sTargetId);
        CGitTag* pTag = dynamic_cast<CGitTag*>(pObject);
        if (IS_NOT_NULL(pTag))
        {
            if (not pTag->message().isEmpty())
                warnOnce(sWarnings, QStringLiteral("Annotated tag messages were ignored."));
            sTargetId = pTag->objectId();
        }
        delete pObject;

        QString sAzeTip = mCommitMap.value(sTargetId);
        if (sAzeTip.isEmpty())
        {
            warnOnce(sWarnings, QStringLiteral("A Git tag points to an unmapped commit and was ignored."));
            continue;
        }

        CTag* pTagBranch = new CTag(this);
        pTagBranch->setRootCommitId(sAzeTip);
        pTagBranch->setTipCommitId(sAzeTip);
        pTagBranch->setDate(QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
        pTagBranch->toNode().save(m_pRepository->database()->composeBranchFileName(sAzeName));
        delete pTagBranch;
    }

    CGitRef tHead = tGitRepository.refs().head();
    QString sDefaultBranch = CGlobalConfiguration().defaultBranch();
    QString sCurrentBranch = sDefaultBranch;
    if (tHead.m_bSymbolic)
    {
        QString sName = tHead.m_sName;
        if (sName.startsWith(QStringLiteral("refs/heads/")))
            sName = sName.mid(QStringLiteral("refs/heads/").length());
        if (mNameMap.contains(sName))
            sCurrentBranch = mNameMap.value(sName);
        else
            sCurrentBranch = QString(sName).replace(QLatin1Char('/'), QLatin1Char('-'));
    }
    else if (not tHead.m_sId.isEmpty())
    {
        QString sAzeTip = mCommitMap.value(tHead.m_sId);
        if (not sAzeTip.isEmpty())
        {
            QString sDetachedName = QStringLiteral("detached-head");
            QString sFinalName = sDetachedName;
            int iIndex = 1;
            while (sUsedNames.contains(sFinalName))
                sFinalName = QStringLiteral("detached-head-%1").arg(iIndex++);
            CBranch* pBranch = new CBranch(this);
            pBranch->setRootCommitId(sAzeTip);
            pBranch->setTipCommitId(sAzeTip);
            pBranch->setType(CEnums::eBranch);
            pBranch->setDate(QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
            pBranch->toNode().save(m_pRepository->database()->composeBranchFileName(sFinalName));
            delete pBranch;
            sCurrentBranch = sFinalName;
            warnOnce(sWarnings, QStringLiteral("Detached HEAD was converted to a branch."));
        }
    }

    if (not QFileInfo::exists(m_pRepository->database()->composeBranchFileName(sCurrentBranch)))
    {
        // Fallback: use first available branch
        QList<QString> lNames = mNameMap.values();
        if (not lNames.isEmpty())
            sCurrentBranch = lNames.first();
        else
        {
            CBranch* pBranch = new CBranch(this);
            pBranch->setType(CEnums::eBranch);
            pBranch->setDate(QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
            pBranch->toNode().save(m_pRepository->database()->composeBranchFileName(sDefaultBranch));
            delete pBranch;
            sCurrentBranch = sDefaultBranch;
        }
    }

    m_pRepository->setCurrentBranchName(sCurrentBranch);

    if (tGitRepository.refs().branches().isEmpty() && tGitRepository.refs().tags().isEmpty() && tHead.m_sId.isEmpty())
        warnOnce(sWarnings, QStringLiteral("No Git refs were found."));

    return CError::eNone;
}

//-------------------------------------------------------------------------------------------------

/*!
    Maps a Git ref name to an Aze name by flattening '/'. \br
*/
QString CConvertGitCommand::mapBranchName(const QString& sGitName, QSet<QString>& sUsedNames, QMap<QString, QString>& mNameMap, bool& bCollision)
{
    QString sAzeName = QString(sGitName).replace(QLatin1Char('/'), QLatin1Char('-'));

    if (sAzeName != sGitName)
        qWarning() << QStringLiteral("Git ref name was flattened: %1 -> %2").arg(sGitName, sAzeName);

    if (sUsedNames.contains(sAzeName) && mNameMap.value(sGitName) != sAzeName)
    {
        qWarning() << QStringLiteral("Git ref name collision after flattening: %1").arg(sAzeName);
        bCollision = true;
        return sAzeName;
    }

    sUsedNames.insert(sAzeName);
    mNameMap[sGitName] = sAzeName;
    return sAzeName;
}

//-------------------------------------------------------------------------------------------------

void CConvertGitCommand::warnOnce(QSet<QString>& sWarnings, const QString& sWarning)
{
    sWarnings.insert(sWarning);
}

//-------------------------------------------------------------------------------------------------

}
