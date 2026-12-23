
#pragma once

// Global
#include "../Aze_global.h"

// Qt
#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QVector>

// Application
#include "CGitObjectSource.h"
#include "CGitObject.h"

//-------------------------------------------------------------------------------------------------

namespace Aze {

class AZE_SHARED_EXPORT CGitObjectDatabase : public CGitObjectSource
{
public:

    CGitObjectDatabase(const QString& sGitFolder);

    virtual ~CGitObjectDatabase() override;

    virtual bool loadRaw(const QString& sId, QByteArray& baRaw) override;

    //! Loads and parses the Git object \a sId; caller owns the returned object
    CGitObject* loadObject(const QString& sId);

    //! Resolves an abbreviated hexadecimal object prefix to a full identifier
    QString resolveAbbreviated(const QString& sPrefix) const;

    //! Returns the identifiers listed in pack indexes
    QStringList allObjectIds() const;

private:

    QString m_sGitFolder;
    QVector<CGitObjectSource*> m_lSources;
};

}
