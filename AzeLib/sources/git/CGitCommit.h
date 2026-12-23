
#pragma once

// Global
#include "../Aze_global.h"

// Qt
#include <QDateTime>
#include <QStringList>

// Application
#include "CGitObject.h"

//-------------------------------------------------------------------------------------------------

namespace Aze {

class AZE_SHARED_EXPORT CGitCommit : public CGitObject
{
public:

    CGitCommit(const QString& sId, const QByteArray& baRaw);

    virtual EType type() const override { return eCommit; }

    QString treeId() const { return m_sTreeId; }

    QStringList parentIds() const { return m_lParentIds; }

    QString authorName() const { return m_sAuthorName; }

    QString authorEmail() const { return m_sAuthorEmail; }

    QDateTime authorDate() const { return m_tAuthorDate; }

    QString committerName() const { return m_sCommitterName; }

    QString committerEmail() const { return m_sCommitterEmail; }

    QDateTime committerDate() const { return m_tCommitterDate; }

    QString message() const { return m_sMessage; }

private:

    bool parsePayload();

    QString m_sTreeId;
    QStringList m_lParentIds;
    QString m_sAuthorName;
    QString m_sAuthorEmail;
    QDateTime m_tAuthorDate;
    QString m_sCommitterName;
    QString m_sCommitterEmail;
    QDateTime m_tCommitterDate;
    QString m_sMessage;
};

}
