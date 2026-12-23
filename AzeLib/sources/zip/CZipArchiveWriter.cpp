
// Qt
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>

// Application
#include "CZipArchiveWriter.h"
#include "../CUtils.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

CZipArchiveWriter::CZipArchiveWriter()
    : m_bOpen(false)
{
}

//-------------------------------------------------------------------------------------------------

CZipArchiveWriter::~CZipArchiveWriter()
{
    if (m_bOpen)
        abort();
}

/************************************************************************/

/*!
    Creates \a sFileName for writing and returns true on success. \br
*/
bool CZipArchiveWriter::open(const QString& sFileName)
{
    m_lEntries.clear();
    m_file.setFileName(sFileName);
    m_bOpen = m_file.open(QIODevice::WriteOnly | QIODevice::Truncate);
    return m_bOpen;
}

//-------------------------------------------------------------------------------------------------

/*!
    Appends \a baData under \a sArchivePath with \a iExternalAttributes and
    \a tModified. Returns true on success. \br
*/
bool CZipArchiveWriter::addFile(const QString& sArchivePath, const QByteArray& baData, quint32 iExternalAttributes, const QDateTime& tModified)
{
    if (not m_bOpen)
        return false;

    ZIP_CENTRAL_DIRECTORY_ENTRY tEntry;
    tEntry.fileName = sArchivePath;
    tEntry.uncompressedSize = static_cast<quint32>(baData.size());
    tEntry.crc32 = crc32(baData);
    tEntry.externalAttributes = iExternalAttributes;
    dosDateTime(tModified, tEntry.dosDate, tEntry.dosTime);
    QByteArray baPayload = compressData(baData, tEntry.compressionMethod);
    tEntry.compressedSize = static_cast<quint32>(baPayload.size());
    tEntry.localHeaderOffset = static_cast<quint64>(m_file.pos());

    if (tEntry.uncompressedSize != static_cast<quint32>(baData.size())
            || tEntry.compressedSize != static_cast<quint32>(baPayload.size()))
        return false;

    if (not writeLocalFileHeader(&m_file, tEntry))
        return false;

    if (m_file.write(baPayload) != baPayload.size())
        return false;

    m_lEntries << tEntry;
    return true;
}

//-------------------------------------------------------------------------------------------------

/*!
    Appends a folder entry for \a sArchivePath with \a tModified. \br
*/
bool CZipArchiveWriter::addFolder(const QString& sArchivePath, const QDateTime& tModified)
{
    QString sFolderPath = sArchivePath.endsWith('/') ? sArchivePath : (sArchivePath + '/');
    return addFile(sFolderPath, QByteArray(), 0x41ED0010u, tModified);
}

//-------------------------------------------------------------------------------------------------

/*!
    Writes the central directory and closes the archive. \br
*/
bool CZipArchiveWriter::close()
{
    if (not m_bOpen)
        return false;

    quint64 iDirectoryOffset = static_cast<quint64>(m_file.pos());
    bool bOk = writeCentralDirectory(&m_file, m_lEntries, iDirectoryOffset);
    m_file.flush();
    bOk = bOk && m_file.error() == QFileDevice::NoError;
    m_file.close();
    m_bOpen = false;
    return bOk;
}

//-------------------------------------------------------------------------------------------------

/*!
    Closes and removes a partially written archive. \br
*/
void CZipArchiveWriter::abort()
{
    if (m_bOpen)
    {
        QString sFileName = m_file.fileName();
        m_file.close();
        m_bOpen = false;
        QFile::remove(sFileName);
    }
}

//-------------------------------------------------------------------------------------------------

/*!
    Compresses the contents of \a sSourceFolder into \a sArchiveFileName. \br
*/
bool CZipArchiveWriter::compressDirectory(const QString& sSourceFolder, const QString& sArchiveFileName)
{
    QDir tSourceDirectory(sSourceFolder);
    if (not tSourceDirectory.exists())
        return false;

    CZipArchiveWriter tWriter;
    if (not tWriter.open(sArchiveFileName))
        return false;

    QDirIterator tIterator(sSourceFolder,
                           QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot
                           | QDir::Hidden | QDir::System | QDir::Readable,
                           QDirIterator::Subdirectories);

    while (tIterator.hasNext())
    {
        QString sAbsolutePath = tIterator.next();
        QFileInfo tInfo(tIterator.fileInfo());
        QString sArchivePath = tSourceDirectory.relativeFilePath(sAbsolutePath).replace('\\', '/');

        if (tInfo.isDir())
        {
            if (not tWriter.addFolder(sArchivePath, tInfo.lastModified()))
            {
                tWriter.abort();
                return false;
            }
            continue;
        }

        QByteArray baData;
        quint32 iExternalAttributes = 0;
        mode_t iMode = static_cast<mode_t>(tInfo.permissions()) & 07777;

        if (tInfo.isSymLink())
        {
            baData = tInfo.symLinkTarget().toUtf8();
            iMode |= 0120000;
        }
        else
        {
            baData = CUtils::getBinaryFileContent(sAbsolutePath);
            if (tInfo.isFile())
                iMode |= 0100000;
        }

        iExternalAttributes = (static_cast<quint32>(iMode) << 16) | 0x10u;

        if (not tWriter.addFile(sArchivePath, baData, iExternalAttributes, tInfo.lastModified()))
        {
            tWriter.abort();
            return false;
        }
    }

    return tWriter.close();
}

//-------------------------------------------------------------------------------------------------

}
