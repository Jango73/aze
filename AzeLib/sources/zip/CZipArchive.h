
#pragma once

// Global
#include "../Aze_global.h"

// Qt
#include <QByteArray>
#include <QDateTime>
#include <QFile>
#include <QString>
#include <QVector>

//-------------------------------------------------------------------------------------------------

namespace Aze {

struct ZIP_CENTRAL_DIRECTORY_ENTRY
{
    QString fileName;
    quint32 crc32;
    quint32 compressedSize;
    quint32 uncompressedSize;
    quint16 compressionMethod;
    quint16 dosTime;
    quint16 dosDate;
    quint32 externalAttributes;
    quint64 localHeaderOffset;
};

class AZE_SHARED_EXPORT CZipArchive
{
public:

    virtual ~CZipArchive();

    //-------------------------------------------------------------------------------------------------
    // Static control methods
    //-------------------------------------------------------------------------------------------------

    //! Returns the standard ZIP CRC-32 of \a baData
    static quint32 crc32(const QByteArray& baData);

    //! Returns the DOS date and time for \a tDateTime
    static void dosDateTime(const QDateTime& tDateTime, quint16& iDosDate, quint16& iDosTime);

    //! Returns \a baData compressed as raw deflate with method 8, or method 0 on failure
    static QByteArray compressData(const QByteArray& baData, quint16& iCompressionMethod);

    //! Appends \a iValue in little-endian order to \a baTarget
    static void appendUInt16(QByteArray& baTarget, quint16 iValue);

    //! Appends \a iValue in little-endian order to \a baTarget
    static void appendUInt32(QByteArray& baTarget, quint32 iValue);

protected:

    //-------------------------------------------------------------------------------------------------
    // Constructor
    //-------------------------------------------------------------------------------------------------

    CZipArchive();

    //-------------------------------------------------------------------------------------------------
    // Control methods
    //-------------------------------------------------------------------------------------------------

    //! Writes a ZIP local file header at the current position of \a pFile
    bool writeLocalFileHeader(QFile* pFile, const ZIP_CENTRAL_DIRECTORY_ENTRY& tEntry);

    //! Writes the central directory and the end of central directory record to \a pFile
    bool writeCentralDirectory(QFile* pFile, const QVector<ZIP_CENTRAL_DIRECTORY_ENTRY>& lEntries, quint64 iDirectoryOffset);

    //-------------------------------------------------------------------------------------------------
    // Properties
    //-------------------------------------------------------------------------------------------------

    QVector<ZIP_CENTRAL_DIRECTORY_ENTRY> m_lEntries;
};

}
