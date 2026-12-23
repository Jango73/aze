
// Application
#include "CZipArchive.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

CZipArchive::CZipArchive()
{
}

//-------------------------------------------------------------------------------------------------

CZipArchive::~CZipArchive()
{
}

/************************************************************************/

/*!
    Returns the standard ZIP CRC-32 of \a baData. \br
*/
quint32 CZipArchive::crc32(const QByteArray& baData)
{
    quint32 lTable[256];
    for (quint32 iIndex = 0; iIndex < 256; ++iIndex)
    {
        quint32 iCrc = iIndex;
        for (int iBit = 0; iBit < 8; ++iBit)
            iCrc = (iCrc & 1) ? (0xEDB88320u ^ (iCrc >> 1)) : (iCrc >> 1);
        lTable[iIndex] = iCrc;
    }

    quint32 iCrc = 0xFFFFFFFFu;
    for (char cByte : baData)
        iCrc = lTable[(iCrc ^ static_cast<unsigned char>(cByte)) & 0xFF] ^ (iCrc >> 8);

    return iCrc ^ 0xFFFFFFFFu;
}

//-------------------------------------------------------------------------------------------------

/*!
    Converts \a tDateTime into MS-DOS date and time fields. \br
*/
void CZipArchive::dosDateTime(const QDateTime& tDateTime, quint16& iDosDate, quint16& iDosTime)
{
    QDateTime tUtc = tDateTime.toUTC();
    QDate tDate = tUtc.date();
    QTime tTime = tUtc.time();
    int iYear = qBound(1980, tDate.year(), 2107);

    iDosDate = static_cast<quint16>(((iYear - 1980) << 9) | (tDate.month() << 5) | tDate.day());
    iDosTime = static_cast<quint16>((tTime.hour() << 11) | (tTime.minute() << 5) | (tTime.second() / 2));
}

//-------------------------------------------------------------------------------------------------

/*!
    Compresses \a baData using qCompress and strips the Qt length prefix, the
    zlib header and the Adler-32 trailer to obtain raw deflate data for ZIP
    compression method 8. Method 0 is used when compression yields no payload. \br
*/
QByteArray CZipArchive::compressData(const QByteArray& baData, quint16& iCompressionMethod)
{
    QByteArray baCompressed = qCompress(baData, 9);

    if (baCompressed.size() > 10)
    {
        iCompressionMethod = 8;
        return baCompressed.mid(6, baCompressed.size() - 10);
    }

    iCompressionMethod = 0;
    return baData;
}

//-------------------------------------------------------------------------------------------------

/*!
    Appends \a iValue in little-endian order to \a baTarget. \br
*/
void CZipArchive::appendUInt16(QByteArray& baTarget, quint16 iValue)
{
    baTarget.append(static_cast<char>(iValue & 0xFF));
    baTarget.append(static_cast<char>((iValue >> 8) & 0xFF));
}

//-------------------------------------------------------------------------------------------------

/*!
    Appends \a iValue in little-endian order to \a baTarget. \br
*/
void CZipArchive::appendUInt32(QByteArray& baTarget, quint32 iValue)
{
    appendUInt16(baTarget, static_cast<quint16>(iValue & 0xFFFF));
    appendUInt16(baTarget, static_cast<quint16>((iValue >> 16) & 0xFFFF));
}

//-------------------------------------------------------------------------------------------------

/*!
    Writes the local file header for \a tEntry to \a pFile. \br
*/
bool CZipArchive::writeLocalFileHeader(QFile* pFile, const ZIP_CENTRAL_DIRECTORY_ENTRY& tEntry)
{
    QByteArray baName = tEntry.fileName.toUtf8();
    QByteArray baHeader;

    appendUInt32(baHeader, 0x04034B50u);
    appendUInt16(baHeader, 20);
    appendUInt16(baHeader, 0x0800);
    appendUInt16(baHeader, tEntry.compressionMethod);
    appendUInt16(baHeader, tEntry.dosTime);
    appendUInt16(baHeader, tEntry.dosDate);
    appendUInt32(baHeader, tEntry.crc32);
    appendUInt32(baHeader, tEntry.compressedSize);
    appendUInt32(baHeader, tEntry.uncompressedSize);
    appendUInt16(baHeader, static_cast<quint16>(baName.size()));
    appendUInt16(baHeader, 0);
    baHeader.append(baName);

    return pFile->write(baHeader) == baHeader.size();
}

//-------------------------------------------------------------------------------------------------

/*!
    Writes the central directory and end of central directory record for
    \a lEntries at \a iDirectoryOffset in \a pFile. \br
*/
bool CZipArchive::writeCentralDirectory(QFile* pFile, const QVector<ZIP_CENTRAL_DIRECTORY_ENTRY>& lEntries, quint64 iDirectoryOffset)
{
    if (lEntries.size() > 0xFFFF || iDirectoryOffset > 0xFFFFFFFFull)
        return false;

    QByteArray baDirectory;

    for (const ZIP_CENTRAL_DIRECTORY_ENTRY& tEntry : lEntries)
    {
        QByteArray baName = tEntry.fileName.toUtf8();

        appendUInt32(baDirectory, 0x02014B50u);
        appendUInt16(baDirectory, 0x031E);
        appendUInt16(baDirectory, 20);
        appendUInt16(baDirectory, 0x0800);
        appendUInt16(baDirectory, tEntry.compressionMethod);
        appendUInt16(baDirectory, tEntry.dosTime);
        appendUInt16(baDirectory, tEntry.dosDate);
        appendUInt32(baDirectory, tEntry.crc32);
        appendUInt32(baDirectory, tEntry.compressedSize);
        appendUInt32(baDirectory, tEntry.uncompressedSize);
        appendUInt16(baDirectory, static_cast<quint16>(baName.size()));
        appendUInt16(baDirectory, 0);
        appendUInt16(baDirectory, 0);
        appendUInt16(baDirectory, 0);
        appendUInt16(baDirectory, 0);
        appendUInt32(baDirectory, tEntry.externalAttributes);
        appendUInt32(baDirectory, static_cast<quint32>(tEntry.localHeaderOffset));
        baDirectory.append(baName);
    }

    qint64 iDirectorySize = baDirectory.size();
    if (iDirectorySize > 0xFFFFFFFFll)
        return false;

    appendUInt32(baDirectory, 0x06054B50u);
    appendUInt16(baDirectory, 0);
    appendUInt16(baDirectory, 0);
    appendUInt16(baDirectory, static_cast<quint16>(lEntries.size()));
    appendUInt16(baDirectory, static_cast<quint16>(lEntries.size()));
    appendUInt32(baDirectory, static_cast<quint32>(iDirectorySize));
    appendUInt32(baDirectory, static_cast<quint32>(iDirectoryOffset));
    appendUInt16(baDirectory, 0);

    return pFile->write(baDirectory) == baDirectory.size();
}

//-------------------------------------------------------------------------------------------------

}
