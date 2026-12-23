
#pragma once

// Global
#include "../Aze_global.h"

// Qt
#include <QByteArray>
#include <QHash>
#include <QString>
#include <QStringList>

// Application
#include "CGitObjectSource.h"

//-------------------------------------------------------------------------------------------------

namespace Aze {

class CGitObjectDatabase;

class AZE_SHARED_EXPORT CGitPackObjectSource : public CGitObjectSource
{
public:

    CGitPackObjectSource(const QString& sPackFileName);

    virtual bool loadRaw(const QString& sId, QByteArray& baRaw) override;

    bool isValid() const { return m_bValid; }

    QStringList objectIds() const { return m_mOffsets.keys(); }

    void setObjectDatabase(CGitObjectDatabase* pDatabase) { m_pDatabase = pDatabase; }

private:

    bool loadIndex();

    bool loadAtOffset(quint64 iOffset, QByteArray& baRaw, int iDepth);

    static bool readVarint(const QByteArray& baData, int& iOffset, quint64& iValue);

    static bool readOfsDeltaOffset(const QByteArray& baData, int& iOffset, qint64& iNegativeOffset);

    static bool applyDelta(const QByteArray& baBase, const QByteArray& baDelta, QByteArray& baResult);

    QString m_sPackFileName;
    QByteArray m_baPack;
    QHash<QString, quint64> m_mOffsets;
    CGitObjectDatabase* m_pDatabase;
    bool m_bValid;
};

}
