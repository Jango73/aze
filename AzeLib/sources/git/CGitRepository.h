#pragma once

// Global
#include "../Aze_global.h"

// Qt
#include <QString>

// Application
#include "CGitObjectDatabase.h"
#include "CGitRefStore.h"

namespace Aze {

class AZE_SHARED_EXPORT CGitRepository
{
public:

    CGitRepository(const QString& sRootPath);

    bool isValid() const;

    QString rootPath() const;

    QString gitFolder() const;

    CGitObjectDatabase& database();

    const CGitObjectDatabase& database() const;

    CGitRefStore& refs();

    const CGitRefStore& refs() const;

private:

    QString m_sRootPath;
    QString m_sGitFolder;
    CGitObjectDatabase m_tDatabase;
    CGitRefStore m_tRefs;
};

}
