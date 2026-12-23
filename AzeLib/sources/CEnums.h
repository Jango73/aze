
#pragma once

// Global
#include "Aze_global.h"

// Qt
#include <QObject>
#include <QMetaEnum>
#include <QString>
#include <QtGlobal>

//-------------------------------------------------------------------------------------------------

namespace Aze {

class AZE_SHARED_EXPORT CEnums : public QObject
{
    Q_OBJECT

public:

    // Branch types
    enum EBranchType
    {
        eBranch,
        eTag
    };

    // File status
    enum EFileStatus
    {
        eUnknown,
        eLoose,
        eClean,
        eModified,
        eAdded,
        eDeleted,
        eMissing,
        eIgnored,
        eAll
    };

    // File attributes
    enum EFileAttribute
    {
        eNoAttribute  = 0x00,
        eExecutable   = 0x01,
        eArchive      = 0x02,
        eReadOnly     = 0x04,
        eHidden       = 0x08,
        eSymbolicLink = 0x10
    };
    Q_DECLARE_FLAGS(FileAttributes, EFileAttribute)

    Q_ENUM(EBranchType)
    Q_ENUM(EFileStatus)
    Q_ENUM(EFileAttribute)

    //-------------------------------------------------------------------------------------------------
    // Translators
    //-------------------------------------------------------------------------------------------------

    static QString FileStatusSymbol(EFileStatus eStatus);
};

//-------------------------------------------------------------------------------------------------
// Some typedefs

typedef QMap<QString, QString> QDictionary;

}

Q_DECLARE_OPERATORS_FOR_FLAGS(Aze::CEnums::FileAttributes)
