
#pragma once

// Global
#include "../Aze_global.h"

// Application
#include "CZipArchive.h"

//-------------------------------------------------------------------------------------------------

namespace Aze {

class AZE_SHARED_EXPORT CZipArchiveWriter : public CZipArchive
{
public:

    //-------------------------------------------------------------------------------------------------
    // Constructor & destructor
    //-------------------------------------------------------------------------------------------------

    CZipArchiveWriter();

    virtual ~CZipArchiveWriter() override;

    //-------------------------------------------------------------------------------------------------
    // Control methods
    //-------------------------------------------------------------------------------------------------

    //! Creates \a sFileName for writing and returns true on success
    bool open(const QString& sFileName);

    //! Appends \a baData under \a sArchivePath with \a iExternalAttributes and \a tModified
    bool addFile(const QString& sArchivePath, const QByteArray& baData,
                 quint32 iExternalAttributes = 0,
                 const QDateTime& tModified = QDateTime::currentDateTimeUtc());

    //! Appends a folder entry for \a sArchivePath with \a tModified
    bool addFolder(const QString& sArchivePath, const QDateTime& tModified = QDateTime::currentDateTimeUtc());

    //! Writes the central directory and closes the archive
    bool close();

    //! Closes and removes a partially written archive
    void abort();

    //-------------------------------------------------------------------------------------------------
    // Static control methods
    //-------------------------------------------------------------------------------------------------

    //! Compresses the contents of \a sSourceFolder into \a sArchiveFileName
    static bool compressDirectory(const QString& sSourceFolder, const QString& sArchiveFileName);

    //-------------------------------------------------------------------------------------------------
    // Properties
    //-------------------------------------------------------------------------------------------------

private:

    QFile m_file;
    bool m_bOpen;
};

}
