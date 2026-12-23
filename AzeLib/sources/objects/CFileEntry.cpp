
// Application
#include "CFileEntry.h"
#include "../CStrings.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

/*!
    Constructs a CFileEntry with \a sRelativeFileName, object identifier \a sId
    and attributes \a tAttributes. \br
*/
CFileEntry::CFileEntry(const QString& sRelativeFileName, const QString& sId, const CFileAttributes& tAttributes)
    : m_sRelativeFileName(sRelativeFileName)
    , m_sId(sId)
    , m_tAttributes(tAttributes)
{
}

/************************************************************************/

/*!
    Returns true when name, identifier and attributes match \a tOther. \br
*/
bool CFileEntry::operator == (const CFileEntry& tOther) const
{
    return m_sRelativeFileName == tOther.m_sRelativeFileName
            && m_sId == tOther.m_sId
            && m_tAttributes == tOther.m_tAttributes;
}

//-------------------------------------------------------------------------------------------------

/*!
    Serializes this file entry as \c path@id with \c @HEX appended when
    attributes are present. \br
*/
QString CFileEntry::toString() const
{
    QString sText = QStringLiteral("%1%2%3")
            .arg(m_sRelativeFileName)
            .arg(CStrings::s_sPathIdSeparator)
            .arg(m_sId);

    if (not m_tAttributes.isEmpty())
        sText += QStringLiteral("%1%2").arg(CStrings::s_sPathIdSeparator).arg(m_tAttributes.toString());

    return sText;
}

//-------------------------------------------------------------------------------------------------

/*!
    Parses \a sText produced by CFileEntry::toString(). Plain \c path@id
    entries carry no attributes. \br
*/
CFileEntry CFileEntry::fromString(const QString& sText)
{
    int iLastSeparator = sText.lastIndexOf(CStrings::s_sPathIdSeparator);
    if (iLastSeparator < 0)
        return CFileEntry();

    QString sHead = sText;
    CFileAttributes tAttributes;

    bool bOk = false;
    QString sTail = sText.mid(iLastSeparator + 1);
    int iFlags = sTail.toInt(&bOk, 16);
    const int iKnownMask = CEnums::eExecutable | CEnums::eArchive
            | CEnums::eReadOnly | CEnums::eHidden | CEnums::eSymbolicLink;

    if (bOk && sTail.length() <= 2 && iFlags > 0 && (iFlags & ~iKnownMask) == 0)
    {
        tAttributes = CFileAttributes(static_cast<CEnums::FileAttributes>(iFlags));
        sHead = sText.left(iLastSeparator);
        iLastSeparator = sHead.lastIndexOf(CStrings::s_sPathIdSeparator);
        if (iLastSeparator < 0)
            return CFileEntry();
    }

    QString sRelativeFileName = sHead.left(iLastSeparator);
    QString sId = sHead.mid(iLastSeparator + 1);

    if (sRelativeFileName.isEmpty())
        return CFileEntry();

    return CFileEntry(sRelativeFileName, sId, tAttributes);
}

//-------------------------------------------------------------------------------------------------

}
