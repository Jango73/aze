
// Qt
#include <QFileInfo>

// Application
#include "CGitPackObjectSource.h"
#include "CGitObjectDatabase.h"
#include "../CUtils.h"
#include "../zip/CInflateStream.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

CGitPackObjectSource::CGitPackObjectSource(const QString& sPackFileName)
    : m_sPackFileName(sPackFileName)
    , m_pDatabase(nullptr)
    , m_bValid(false)
{
    loadIndex();
}

//-------------------------------------------------------------------------------------------------

/*!
    Reads the version 2 pack index and the associated pack file. \br
*/
bool CGitPackObjectSource::loadIndex()
{
    QString sIdxFileName = m_sPackFileName;
    if (sIdxFileName.endsWith(QStringLiteral(".pack")))
        sIdxFileName.chop(5);
    sIdxFileName += QStringLiteral(".idx");

    QByteArray baIdx = CUtils::getBinaryFileContent(sIdxFileName);
    m_baPack = CUtils::getBinaryFileContent(m_sPackFileName);
    if (baIdx.size() < 1032 || m_baPack.size() < 12)
        return false;

    if (static_cast<unsigned char>(baIdx[0]) != 0xFF
            || baIdx[1] != 't' || baIdx[2] != 'O' || baIdx[3] != 'c'
            || baIdx[4] != 0 || baIdx[5] != 0 || baIdx[6] != 0 || baIdx[7] != 2)
        return false;

    if (m_baPack.left(4) != QByteArray("PACK")
            || static_cast<unsigned char>(m_baPack[4]) != 0
            || static_cast<unsigned char>(m_baPack[5]) != 0
            || static_cast<unsigned char>(m_baPack[6]) != 0
            || static_cast<unsigned char>(m_baPack[7]) != 2)
        return false;

    quint32 iCount = 0;
    for (int i = 0; i < 4; ++i)
        iCount = (iCount << 8) | static_cast<unsigned char>(baIdx[8 + 255 * 4 + i]);

    int iIdTableOffset = 1032;
    int iCrcTableOffset = iIdTableOffset + static_cast<int>(iCount) * 20;
    int iOffsetTableOffset = iCrcTableOffset + static_cast<int>(iCount) * 4;
    int iLargeOffsetTableOffset = iOffsetTableOffset + static_cast<int>(iCount) * 4;

    if (iOffsetTableOffset + static_cast<int>(iCount) * 4 > baIdx.size())
        return false;

    for (quint32 i = 0; i < iCount; ++i)
    {
        QString sId = hexId(baIdx.mid(iIdTableOffset + static_cast<int>(i) * 20, 20));
        quint32 iOffset = 0;
        int iEntryOffset = iOffsetTableOffset + static_cast<int>(i) * 4;
        for (int iByte = 0; iByte < 4; ++iByte)
            iOffset = (iOffset << 8) | static_cast<unsigned char>(baIdx[iEntryOffset + iByte]);

        quint64 iResolvedOffset = iOffset;
        if (iOffset & 0x80000000u)
        {
            quint64 iLargeIndex = iOffset & 0x7FFFFFFFu;
            if (iLargeIndex >= iCount)
                return false;
            int iLargeEntryOffset = iLargeOffsetTableOffset + static_cast<int>(iLargeIndex) * 8;
            iResolvedOffset = 0;
            for (int iByte = 0; iByte < 8; ++iByte)
                iResolvedOffset = (iResolvedOffset << 8) | static_cast<unsigned char>(baIdx[iLargeEntryOffset + iByte]);
        }

        m_mOffsets[sId] = iResolvedOffset;
    }

    m_bValid = true;
    return true;
}

/************************************************************************/

/*!
    Loads the raw object \a sId from the pack. \br
*/
bool CGitPackObjectSource::loadRaw(const QString& sId, QByteArray& baRaw)
{
    if (not m_bValid || not m_mOffsets.contains(sId))
        return false;

    return loadAtOffset(m_mOffsets.value(sId), baRaw, 0);
}

//-------------------------------------------------------------------------------------------------

/*!
    Reads and resolves the object at pack offset \a iOffset. \br
*/
bool CGitPackObjectSource::loadAtOffset(quint64 iOffset, QByteArray& baRaw, int iDepth)
{
    if (iDepth > 100 || iOffset >= static_cast<quint64>(m_baPack.size()))
        return false;

    int iPos = static_cast<int>(iOffset);
    quint8 iHeader = static_cast<unsigned char>(m_baPack[iPos++]);
    int iGitType = (iHeader >> 4) & 0x07;
    quint64 iExpectedSize = iHeader & 0x0F;
    int iShift = 4;

    while (iHeader & 0x80)
    {
        if (iPos >= m_baPack.size() || iShift > 60)
            return false;
        iHeader = static_cast<unsigned char>(m_baPack[iPos++]);
        iExpectedSize |= static_cast<quint64>(iHeader & 0x7F) << iShift;
        iShift += 7;
    }

    QByteArray baBase;
    QString sBaseId;

    if (iGitType == 6)
    {
        qint64 iNegativeOffset = 0;
        if (not readOfsDeltaOffset(m_baPack, iPos, iNegativeOffset))
            return false;
        qint64 iBaseOffset = static_cast<qint64>(iOffset) - iNegativeOffset;
        if (iBaseOffset < 12 || not loadAtOffset(static_cast<quint64>(iBaseOffset), baBase, iDepth + 1))
            return false;
    }
    else if (iGitType == 7)
    {
        if (iPos + 20 > m_baPack.size() || IS_NULL(m_pDatabase))
            return false;
        sBaseId = hexId(m_baPack.mid(iPos, 20));
        iPos += 20;
        if (not m_pDatabase->loadRaw(sBaseId, baBase))
            return false;
    }

    QByteArray baInflated;
    if (not CInflateStream::inflate(m_baPack.constData() + iPos, m_baPack.size() - iPos, baInflated, true))
        return false;

    if (iGitType == 6 || iGitType == 7)
    {
        int iHeaderEnd = baBase.indexOf('\0');
        if (iHeaderEnd < 0)
            return false;
        QByteArray baBasePayload = baBase.mid(iHeaderEnd + 1);
        QByteArray baResult;
        if (not applyDelta(baBasePayload, baInflated, baResult))
            return false;
        baInflated = baResult;
        int iBaseTypeEnd = baBase.indexOf(' ');
        if (iBaseTypeEnd < 0)
            return false;
        QString sTypeName = QString::fromLatin1(baBase.left(iBaseTypeEnd));
        baRaw = QByteArray(sTypeName.toLatin1() + ' ' + QByteArray::number(baInflated.size())) + '\0' + baInflated;
        return true;
    }

    CGitObject::EType eObjectType = CGitObject::eBlob;
    switch (iGitType)
    {
    case 1: eObjectType = CGitObject::eCommit; break;
    case 2: eObjectType = CGitObject::eTree; break;
    case 3: eObjectType = CGitObject::eBlob; break;
    case 4: eObjectType = CGitObject::eTag; break;
    default: return false;
    }

    QString sTypeName = CGitObject::typeName(eObjectType);
    if (sTypeName.isEmpty() || static_cast<quint64>(baInflated.size()) != iExpectedSize)
        return false;

    baRaw = QByteArray(sTypeName.toLatin1() + ' ' + QByteArray::number(iExpectedSize)) + '\0' + baInflated;
    return true;
}

//-------------------------------------------------------------------------------------------------

/*!
    Reads a variable-length base-128 integer from \a baData at \a iOffset. \br
*/
bool CGitPackObjectSource::readVarint(const QByteArray& baData, int& iOffset, quint64& iValue)
{
    iValue = 0;
    int iShift = 0;

    while (iOffset < baData.size())
    {
        quint8 iByte = static_cast<unsigned char>(baData[iOffset++]);
        iValue |= static_cast<quint64>(iByte & 0x7F) << iShift;
        if ((iByte & 0x80) == 0)
            return true;
        iShift += 7;
        if (iShift > 56)
            return false;
    }

    return false;
}

//-------------------------------------------------------------------------------------------------

/*!
    Reads the OFS_DELTA negative offset encoding from \a baData at \a iOffset. \br
*/
bool CGitPackObjectSource::readOfsDeltaOffset(const QByteArray& baData, int& iOffset, qint64& iNegativeOffset)
{
    if (iOffset >= baData.size())
        return false;

    quint8 iByte = static_cast<unsigned char>(baData[iOffset++]);
    iNegativeOffset = iByte & 0x7F;

    while (iByte & 0x80)
    {
        if (iOffset >= baData.size() || iNegativeOffset > (1LL << 50))
            return false;
        iByte = static_cast<unsigned char>(baData[iOffset++]);
        iNegativeOffset = ((iNegativeOffset + 1) << 7) | (iByte & 0x7F);
    }

    return true;
}

//-------------------------------------------------------------------------------------------------

/*!
    Applies a Git delta \a baDelta to \a baBase into \a baResult. \br
*/
bool CGitPackObjectSource::applyDelta(const QByteArray& baBase, const QByteArray& baDelta, QByteArray& baResult)
{
    int iOffset = 0;
    quint64 iBaseSize = 0;
    quint64 iResultSize = 0;

    if (not readVarint(baDelta, iOffset, iBaseSize)
            || not readVarint(baDelta, iOffset, iResultSize)
            || iBaseSize != static_cast<quint64>(baBase.size()))
        return false;

    baResult.clear();
    baResult.reserve(static_cast<int>(iResultSize));

    while (iOffset < baDelta.size())
    {
        quint8 iCommand = static_cast<unsigned char>(baDelta[iOffset++]);

        if (iCommand & 0x80)
        {
            quint64 iCopyOffset = 0;
            quint64 iCopySize = 0;

            if (iCommand & 0x01) { if (iOffset >= baDelta.size()) return false; iCopyOffset |= static_cast<quint64>(static_cast<unsigned char>(baDelta[iOffset++])); }
            if (iCommand & 0x02) { if (iOffset >= baDelta.size()) return false; iCopyOffset |= static_cast<quint64>(static_cast<unsigned char>(baDelta[iOffset++])) << 8; }
            if (iCommand & 0x04) { if (iOffset >= baDelta.size()) return false; iCopyOffset |= static_cast<quint64>(static_cast<unsigned char>(baDelta[iOffset++])) << 16; }
            if (iCommand & 0x08) { if (iOffset >= baDelta.size()) return false; iCopyOffset |= static_cast<quint64>(static_cast<unsigned char>(baDelta[iOffset++])) << 24; }
            if (iCommand & 0x10) { if (iOffset >= baDelta.size()) return false; iCopySize |= static_cast<quint64>(static_cast<unsigned char>(baDelta[iOffset++])); }
            if (iCommand & 0x20) { if (iOffset >= baDelta.size()) return false; iCopySize |= static_cast<quint64>(static_cast<unsigned char>(baDelta[iOffset++])) << 8; }
            if (iCommand & 0x40) { if (iOffset >= baDelta.size()) return false; iCopySize |= static_cast<quint64>(static_cast<unsigned char>(baDelta[iOffset++])) << 16; }
            if (iCopySize == 0)
                iCopySize = 0x10000;

            if (iCopyOffset + iCopySize > iBaseSize)
                return false;

            baResult.append(baBase.constData() + iCopyOffset, static_cast<int>(iCopySize));
        }
        else if (iCommand > 0)
        {
            if (iOffset + iCommand > baDelta.size())
                return false;
            baResult.append(baDelta.constData() + iOffset, iCommand);
            iOffset += iCommand;
        }
        else
        {
            return false;
        }
    }

    return static_cast<quint64>(baResult.size()) == iResultSize;
}

//-------------------------------------------------------------------------------------------------

}
