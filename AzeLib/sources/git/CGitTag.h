
#pragma once

// Global
#include "../Aze_global.h"

// Qt
#include <QDateTime>
#include <QString>

// Application
#include "CGitObject.h"

//-------------------------------------------------------------------------------------------------

namespace Aze {

class AZE_SHARED_EXPORT CGitTag : public CGitObject
{
public:

    CGitTag(const QString& sId, const QByteArray& baRaw);

    virtual EType type() const override { return eTag; }

    QString objectId() const { return m_sObjectId; }

    QString objectType() const { return m_sObjectType; }

    QString name() const { return m_sName; }

    QString taggerName() const { return m_sTaggerName; }

    QString taggerEmail() const { return m_sTaggerEmail; }

    QDateTime taggerDate() const { return m_tTaggerDate; }

    QString message() const { return m_sMessage; }

private:

    bool parsePayload();

    QString m_sObjectId;
    QString m_sObjectType;
    QString m_sName;
    QString m_sTaggerName;
    QString m_sTaggerEmail;
    QDateTime m_tTaggerDate;
    QString m_sMessage;
};

}
