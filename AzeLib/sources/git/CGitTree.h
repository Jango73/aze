
#pragma once

// Global
#include "../Aze_global.h"

// Qt
#include <QVector>

// Application
#include "CGitObject.h"
#include "CGitTreeEntry.h"

//-------------------------------------------------------------------------------------------------

namespace Aze {

class AZE_SHARED_EXPORT CGitTree : public CGitObject
{
public:

    CGitTree(const QString& sId, const QByteArray& baRaw);

    virtual EType type() const override { return eTree; }

    const QVector<CGitTreeEntry>& entries() const { return m_lEntries; }

private:

    bool parseEntries();

    QVector<CGitTreeEntry> m_lEntries;
};

}
