
#pragma once

// Global
#include "../Aze_global.h"

// Qt
#include <QString>

// Application
#include "../objects/CFileAttributes.h"

//-------------------------------------------------------------------------------------------------

namespace Aze {

class AZE_SHARED_EXPORT CGitTreeEntry
{
public:

    CGitTreeEntry() = default;

    CGitTreeEntry(const QString& sMode, const QString& sName, const QString& sId);

    QString mode() const { return m_sMode; }

    QString name() const { return m_sName; }

    QString id() const { return m_sId; }

    bool isFolder() const { return m_sMode == QStringLiteral("040000"); }

    bool isSubmodule() const { return m_sMode == QStringLiteral("160000"); }

    CFileAttributes fileAttributes() const { return CFileAttributes::fromGitMode(m_sMode); }

private:

    QString m_sMode;
    QString m_sName;
    QString m_sId;
};

}
