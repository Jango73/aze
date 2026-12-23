
#pragma once

// Global
#include "../Aze_global.h"

// Application
#include "CGitObjectSource.h"

//-------------------------------------------------------------------------------------------------

namespace Aze {

class AZE_SHARED_EXPORT CGitLooseObjectSource : public CGitObjectSource
{
public:

    CGitLooseObjectSource(const QString& sGitFolder);

    virtual bool loadRaw(const QString& sId, QByteArray& baRaw) override;

private:

    QString m_sObjectsFolder;
};

}
