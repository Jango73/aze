#pragma once

// Global
#include "../Aze_global.h"

// Qt
#include <QMap>
#include <QString>
#include <QStringList>

// Application
#include "CGitRef.h"

namespace Aze {

class AZE_SHARED_EXPORT CGitRefStore
{
public:

    CGitRefStore(const QString& sGitFolder);

    void read();

    QList<CGitRef> branches() const;

    QList<CGitRef> tags() const;

    CGitRef head() const;

    QString resolve(const QString& sName) const;

private:

    QString readRefFile(const QString& sFilePath) const;

    void readLooseRefs(const QString& sRootFolder, const QString& sPrefix);

    void readPackedRefs();

    QString m_sGitFolder;
    QMap<QString, QString> m_mRefs;
    CGitRef m_tHead;
};

}
