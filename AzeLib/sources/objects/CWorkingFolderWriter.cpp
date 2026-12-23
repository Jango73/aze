
// Qt
#include <QDir>
#include <QFile>
#include <QFileInfo>

// Application
#include "CWorkingFolderWriter.h"
#include "CDatabase.h"
#include "../CUtils.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

/*!
    Constructs a CWorkingFolderWriter for \a pDatabase. \br\br
    \a parent is the owner of this writer. \br
*/
CWorkingFolderWriter::CWorkingFolderWriter(CDatabase* pDatabase, QObject* parent)
    : QObject(parent)
    , m_pDatabase(pDatabase)
{
}

/************************************************************************/

/*!
    Writes \a baData at the path of \a tFile in the working folder and applies
    the attributes of \a tFile. A symbolic link is created with \a baData as
    its target. Returns true on success. \br
*/
bool CWorkingFolderWriter::writeFile(const CFileEntry& tFile, const QByteArray& baData)
{
    QString sAbsoluteFileName = m_pDatabase->composeLocalFileName(tFile.relativeFileName());
    CUtils::ensureFilePathExists(sAbsoluteFileName);

    if (tFile.attributes().hasFlag(CEnums::eSymbolicLink))
    {
        QFile tExistingFile(sAbsoluteFileName);
        if (tExistingFile.exists() || QFileInfo(sAbsoluteFileName).isSymLink())
            tExistingFile.remove();

        return QFile::link(QString::fromUtf8(baData), sAbsoluteFileName);
    }

    if (not CUtils::putBinaryFileContent(sAbsoluteFileName, baData))
        return false;

    return tFile.attributes().applyToLocalFile(sAbsoluteFileName);
}

//-------------------------------------------------------------------------------------------------

/*!
    Applies the attributes of \a tFile to the existing file without replacing
    its content. \br
*/
bool CWorkingFolderWriter::applyAttributes(const CFileEntry& tFile)
{
    return tFile.attributes().applyToLocalFile(m_pDatabase->composeLocalFileName(tFile.relativeFileName()));
}

//-------------------------------------------------------------------------------------------------

/*!
    Returns the file stored at \a sRelativeFileName in \a pCommit, or an empty
    CFileEntry when the commit does not contain it. \br
*/
CFileEntry CWorkingFolderWriter::fileForPath(const CCommit* pCommit, const QString& sRelativeFileName)
{
    if (IS_NULL(pCommit))
        return CFileEntry();

    return pCommit->files().value(sRelativeFileName);
}

//-------------------------------------------------------------------------------------------------

}
