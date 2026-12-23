#pragma once

// Global
#include "../Aze_global.h"

// Qt
#include <QMap>
#include <QSet>
#include <QString>
#include <QStringList>

// Application
#include "CBaseCommand.h"
#include "../CError.h"
#include "../git/CGitRepository.h"
#include "../objects/CCommit.h"

namespace Aze {

class AZE_SHARED_EXPORT CConvertGitCommand : public CBaseCommand
{
    Q_OBJECT

public:

    //-------------------------------------------------------------------------------------------------
    // Constructor
    //-------------------------------------------------------------------------------------------------

    CConvertGitCommand(CRepository* pRepository, const QString& sFromPath = QString(), const QString& sToPath = QString());

    //-------------------------------------------------------------------------------------------------
    // Control methods
    //-------------------------------------------------------------------------------------------------

    //!
    virtual CError::EErrorCode execute() override;

protected:

    QString resolvePath(const QString& sPath) const;

    void rollback(bool bAzeExisted);

    CError::EErrorCode convertCommits(CGitRepository& tGitRepository, QMap<QString, QString>& mCommitMap, QSet<QString>& sWarnings);

    CError::EErrorCode collectCommitIds(CGitRepository& tGitRepository, const QString& sGitId, QStringList& lCommitIds, QSet<QString>& sVisited);

    CError::EErrorCode importTree(CGitRepository& tGitRepository, const QString& sTreeId, const QString& sPrefix, CCommit* pCommit, QSet<QString>& sWarnings);

    CError::EErrorCode createReferences(CGitRepository& tGitRepository, const QMap<QString, QString>& mCommitMap, QSet<QString>& sWarnings);

    QString mapBranchName(const QString& sGitName, QSet<QString>& sUsedNames, QMap<QString, QString>& mNameMap, bool& bCollision);

    void warnOnce(QSet<QString>& sWarnings, const QString& sWarning);

    QString                 m_sFromPath;
    QString                 m_sToPath;
    bool                    m_bDeleteGit;
};

}
