
#pragma once

// Global
#include "../Aze_global.h"

// Qt
#include <QByteArray>
#include <QString>

//-------------------------------------------------------------------------------------------------

namespace Aze {

class AZE_SHARED_EXPORT CGitObjectSource
{
public:

    virtual ~CGitObjectSource();

    //! Loads the raw Git object \a sId ("type size\0payload") into \a baRaw
    virtual bool loadRaw(const QString& sId, QByteArray& baRaw) = 0;

    //-------------------------------------------------------------------------------------------------
    // Static control methods
    //-------------------------------------------------------------------------------------------------

    //! Returns the lowercase hexadecimal representation of \a baRawId
    static QString hexId(const QByteArray& baRawId);

    //! Returns the 20-byte raw identifier for \a sHexId
    static QByteArray rawId(const QString& sHexId);

protected:

    CGitObjectSource() = default;
};

}
