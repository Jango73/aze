// Qt
#include <QDir>

// Application
#include "CGitRepository.h"
#include "../CStrings.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

CGitRepository::CGitRepository(const QString& sRootPath)
    : m_sRootPath(sRootPath)
    , m_sGitFolder(QDir(sRootPath).filePath(CStrings::s_sGitFolderName))
    , m_tDatabase(m_sGitFolder)
    , m_tRefs(m_sGitFolder)
{
}

//-------------------------------------------------------------------------------------------------

bool CGitRepository::isValid() const
{
    return QDir(m_sGitFolder).exists() && QDir(QDir(m_sGitFolder).filePath(QStringLiteral("objects"))).exists();
}

//-------------------------------------------------------------------------------------------------

QString CGitRepository::rootPath() const
{
    return m_sRootPath;
}

//-------------------------------------------------------------------------------------------------

QString CGitRepository::gitFolder() const
{
    return m_sGitFolder;
}

//-------------------------------------------------------------------------------------------------

CGitObjectDatabase& CGitRepository::database()
{
    return m_tDatabase;
}

//-------------------------------------------------------------------------------------------------

const CGitObjectDatabase& CGitRepository::database() const
{
    return m_tDatabase;
}

//-------------------------------------------------------------------------------------------------

CGitRefStore& CGitRepository::refs()
{
    return m_tRefs;
}

//-------------------------------------------------------------------------------------------------

const CGitRefStore& CGitRepository::refs() const
{
    return m_tRefs;
}

//-------------------------------------------------------------------------------------------------

}
