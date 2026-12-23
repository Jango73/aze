
// Qt
#include <QFile>
#include <QFileInfo>

// Application
#include "CFileAttributes.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

/*!
    Constructs file attributes with \a eFlags.
*/
CFileAttributes::CFileAttributes(CEnums::FileAttributes eFlags)
    : m_eFlags(eFlags)
{
}

/************************************************************************/

/*!
    Sets the attributes to \a eFlags.
*/
void CFileAttributes::setFlags(CEnums::FileAttributes eFlags)
{
    m_eFlags = eFlags;
}

//-------------------------------------------------------------------------------------------------

/*!
    Returns the attributes as an uppercase hexadecimal bit mask.
*/
QString CFileAttributes::toString() const
{
    return QString::number(static_cast<int>(m_eFlags), 16).toUpper();
}

//-------------------------------------------------------------------------------------------------

/*!
    Applies the attributes carried by these flags to the file \a sFileName.
    Returns true when permissions are successfully applied. Symbolic links
    carry their target as content and have no permission bits to apply.
*/
bool CFileAttributes::applyToLocalFile(const QString& sFileName) const
{
    if (hasFlag(CEnums::eSymbolicLink))
        return true;

    QFileDevice::Permissions tPermissions =
            QFileDevice::ReadOwner | QFileDevice::WriteOwner
            | QFileDevice::ReadGroup | QFileDevice::ReadOther;

    if (hasFlag(CEnums::eExecutable))
        tPermissions |= QFileDevice::ExeOwner | QFileDevice::ExeGroup | QFileDevice::ExeOther;

    if (hasFlag(CEnums::eReadOnly))
        tPermissions &= ~(QFileDevice::WriteOwner | QFileDevice::WriteGroup | QFileDevice::WriteOther);

    return QFile::setPermissions(sFileName, tPermissions);
}

//-------------------------------------------------------------------------------------------------

/*!
    Returns the Git tree mode matching these attributes.
*/
QString CFileAttributes::toGitMode() const
{
    if (hasFlag(CEnums::eSymbolicLink))
        return QStringLiteral("120000");

    if (hasFlag(CEnums::eExecutable))
        return QStringLiteral("100755");

    return QStringLiteral("100644");
}

/************************************************************************/

/*!
    Parses \a sText as an uppercase hexadecimal bit mask. Unknown or malformed
    text yields no attributes.
*/
CFileAttributes CFileAttributes::fromString(const QString& sText)
{
    bool bOk = false;
    int iFlags = sText.toInt(&bOk, 16);

    if (not bOk || iFlags < 0)
        return CFileAttributes();

    const int iKnownMask = CEnums::eExecutable | CEnums::eArchive
            | CEnums::eReadOnly | CEnums::eHidden | CEnums::eSymbolicLink;

    return CFileAttributes(static_cast<CEnums::FileAttributes>(iFlags & iKnownMask));
}

//-------------------------------------------------------------------------------------------------

/*!
    Reads file attributes from \a sFileName on the local file system.
*/
CFileAttributes CFileAttributes::fromLocalFile(const QString& sFileName)
{
    QFileInfo tInfo(sFileName);
    CEnums::FileAttributes eFlags = CEnums::eNoAttribute;

    if (tInfo.isSymLink())
    {
        eFlags |= CEnums::eSymbolicLink;
    }
    else
    {
        if (tInfo.permission(QFileDevice::ExeOwner)
                || tInfo.permission(QFileDevice::ExeGroup)
                || tInfo.permission(QFileDevice::ExeOther))
        {
            eFlags |= CEnums::eExecutable;
        }

        if (not tInfo.isWritable())
            eFlags |= CEnums::eReadOnly;

        if (tInfo.isHidden())
            eFlags |= CEnums::eHidden;
    }

    return CFileAttributes(eFlags);
}

//-------------------------------------------------------------------------------------------------

/*!
    Maps the Git tree mode \a sMode to file attributes. The mode 100755 maps
    to eExecutable and the mode 120000 maps to eSymbolicLink.
*/
CFileAttributes CFileAttributes::fromGitMode(const QString& sMode)
{
    if (sMode == QStringLiteral("100755"))
        return CFileAttributes(CEnums::eExecutable);

    if (sMode == QStringLiteral("120000"))
        return CFileAttributes(CEnums::eSymbolicLink);

    return CFileAttributes();
}

//-------------------------------------------------------------------------------------------------

}
