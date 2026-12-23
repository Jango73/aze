
#pragma once

// Global
#include "../Aze_global.h"

// Application
#include "CGitObject.h"

//-------------------------------------------------------------------------------------------------

namespace Aze {

class AZE_SHARED_EXPORT CGitBlob : public CGitObject
{
public:

    CGitBlob(const QString& sId, const QByteArray& baRaw);

    virtual EType type() const override { return eBlob; }

    QByteArray content() const { return payload(); }
};

}
