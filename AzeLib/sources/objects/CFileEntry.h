
#pragma once

// Global
#include "../Aze_global.h"

// Qt
#include <QMap>
#include <QString>

// Application
#include "CFileAttributes.h"

//-------------------------------------------------------------------------------------------------

namespace Aze {

class AZE_SHARED_EXPORT CFileEntry
{
public:

    //-------------------------------------------------------------------------------------------------
    // Constructor
    //-------------------------------------------------------------------------------------------------

    CFileEntry() = default;

    CFileEntry(const QString& sRelativeFileName, const QString& sId = "", const CFileAttributes& tAttributes = CFileAttributes());

    //-------------------------------------------------------------------------------------------------
    // Getters
    //-------------------------------------------------------------------------------------------------

    QString relativeFileName() const { return m_sRelativeFileName; }

    QString id() const { return m_sId; }

    CFileAttributes attributes() const { return m_tAttributes; }

    //-------------------------------------------------------------------------------------------------
    // Control methods
    //-------------------------------------------------------------------------------------------------

    void setRelativeFileName(const QString& sRelativeFileName) { m_sRelativeFileName = sRelativeFileName; }

    void setId(const QString& sId) { m_sId = sId; }

    void setAttributes(const CFileAttributes& tAttributes) { m_tAttributes = tAttributes; }

    bool operator == (const CFileEntry& tOther) const;

    bool operator != (const CFileEntry& tOther) const { return not (*this == tOther); }

    QString toString() const;

    //-------------------------------------------------------------------------------------------------
    // Static control methods
    //-------------------------------------------------------------------------------------------------

    static CFileEntry fromString(const QString& sText);

    //-------------------------------------------------------------------------------------------------
    // Properties
    //-------------------------------------------------------------------------------------------------

private:

    QString m_sRelativeFileName;
    QString m_sId;
    CFileAttributes m_tAttributes;
};

typedef QMap<QString, CFileEntry> QFileEntryMap;

}
