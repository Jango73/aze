
#pragma once

// Global
#include "../Aze_global.h"

// Qt
#include <QString>

// Application
#include "../CEnums.h"

//-------------------------------------------------------------------------------------------------

namespace Aze {

class AZE_SHARED_EXPORT CFileAttributes
{
public:

    //-------------------------------------------------------------------------------------------------
    // Constructor
    //-------------------------------------------------------------------------------------------------

    CFileAttributes() = default;

    explicit CFileAttributes(CEnums::FileAttributes eFlags);

    //-------------------------------------------------------------------------------------------------
    // Getters
    //-------------------------------------------------------------------------------------------------

    CEnums::FileAttributes flags() const { return m_eFlags; }

    bool hasFlag(CEnums::EFileAttribute eFlag) const { return m_eFlags.testFlag(eFlag); }

    bool isEmpty() const { return m_eFlags == CEnums::eNoAttribute; }

    //-------------------------------------------------------------------------------------------------
    // Control methods
    //-------------------------------------------------------------------------------------------------

    void setFlags(CEnums::FileAttributes eFlags);

    bool operator == (const CFileAttributes& tOther) const { return m_eFlags == tOther.m_eFlags; }

    bool operator != (const CFileAttributes& tOther) const { return m_eFlags != tOther.m_eFlags; }

    QString toString() const;

    bool applyToLocalFile(const QString& sFileName) const;

    QString toGitMode() const;

    //-------------------------------------------------------------------------------------------------
    // Static control methods
    //-------------------------------------------------------------------------------------------------

    static CFileAttributes fromString(const QString& sText);

    static CFileAttributes fromLocalFile(const QString& sFileName);

    static CFileAttributes fromGitMode(const QString& sMode);

    //-------------------------------------------------------------------------------------------------
    // Properties
    //-------------------------------------------------------------------------------------------------

private:

    CEnums::FileAttributes m_eFlags = CEnums::eNoAttribute;
};

}
