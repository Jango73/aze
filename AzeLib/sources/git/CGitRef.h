#pragma once

// Global
#include "../Aze_global.h"

// Qt
#include <QString>

namespace Aze {

class AZE_SHARED_EXPORT CGitRef
{
public:

    CGitRef();

    CGitRef(const QString& sName, const QString& sId, bool bSymbolic = false);

    QString m_sName;
    QString m_sId;
    bool    m_bSymbolic;
};

}
