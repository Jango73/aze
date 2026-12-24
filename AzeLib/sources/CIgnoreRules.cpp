
// Qt
#include <QDir>
#include <QFileInfo>

// Application
#include "CIgnoreRules.h"
#include "CStrings.h"
#include "CUtils.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

const QString CIgnoreRules::s_sFileName = QStringLiteral(".aze-ignore");

//-------------------------------------------------------------------------------------------------

/*!
    Loads the ignore rules from \a sRootPath.
*/
CIgnoreRules::CIgnoreRules(const QString& sRootPath, QObject* parent)
    : QObject(parent)
    , m_sRootPath(sRootPath)
{
    loadRules();
}

//-------------------------------------------------------------------------------------------------

/*!
    Sets \a sRootPath and reloads the ignore rules.
*/
void CIgnoreRules::setRootPath(const QString& sRootPath)
{
    m_sRootPath = sRootPath;
    loadRules();
}

//-------------------------------------------------------------------------------------------------

/*!
    Returns the working folder root path.
*/
QString CIgnoreRules::rootPath() const
{
    return m_sRootPath;
}

//-------------------------------------------------------------------------------------------------

/*!
    Returns true when \a sRelativeFileName matches the last applicable ignore rule.
*/
bool CIgnoreRules::isIgnored(const QString& sRelativeFileName) const
{
    QString sNormalized = sRelativeFileName;
    sNormalized.replace('\\', '/');

    while (sNormalized.startsWith("./"))
        sNormalized.remove(0, 2);

    while (sNormalized.startsWith('/'))
        sNormalized.remove(0, 1);

    if (sNormalized.isEmpty())
        return false;

    bool bIgnored = false;

    for (const IGNORE_RULE& tRule : m_lRules)
    {
        if (tRule.tExpression.match(sNormalized).hasMatch())
            bIgnored = not tRule.bNegated;
    }

    return bIgnored;
}

//-------------------------------------------------------------------------------------------------

/*!
    Returns the sorted relative names of ignored working folder files.
*/
QStringList CIgnoreRules::ignoredFiles() const
{
    QStringList lResult;

    for (const QString& sRelativeName : folderFiles(m_sRootPath))
    {
        if (isIgnored(sRelativeName))
            lResult << sRelativeName;
    }

    return lResult;
}

//-------------------------------------------------------------------------------------------------

/*!
    Returns the sorted relative names of working folder files under \a sRootPath, excluding the repository data folder.
*/
QStringList CIgnoreRules::folderFiles(const QString& sRootPath)
{
    QStringList lResult;

    listFolderFilesRecursive(sRootPath, sRootPath, lResult);
    lResult.sort();

    return lResult;
}

//-------------------------------------------------------------------------------------------------

/*!
    Returns the identifier of the ignore file content under \a sRootPath, empty when absent.
*/
QString CIgnoreRules::signature(const QString& sRootPath)
{
    if (sRootPath.isEmpty())
        return QString();

    return CUtils::idFromFileContent(QString("%1/%2").arg(sRootPath).arg(s_sFileName));
}

//-------------------------------------------------------------------------------------------------

/*!
    Reads the ignore file and compiles its patterns.
*/
void CIgnoreRules::loadRules()
{
    m_lRules.clear();

    if (m_sRootPath.isEmpty())
        return;

    QString sFilePath = QString("%1/%2").arg(m_sRootPath).arg(s_sFileName);
    QString sContent = CUtils::getTextFileContent(sFilePath);

    for (QString sLine : sContent.split('\n'))
    {
        sLine = sLine.trimmed();

        if (sLine.isEmpty() || sLine.startsWith('#'))
            continue;

        bool bNegated = false;
        if (sLine.startsWith('!'))
        {
            bNegated = true;
            sLine.remove(0, 1);
        }

        bool bDirectoryOnly = false;
        if (sLine.endsWith('/'))
        {
            bDirectoryOnly = true;
            sLine.chop(1);
        }

        bool bAnchored = false;
        if (sLine.startsWith('/'))
        {
            bAnchored = true;
            sLine.remove(0, 1);
        }

        if (sLine.contains('/'))
            bAnchored = true;

        if (sLine.isEmpty())
            continue;

        IGNORE_RULE tRule;
        tRule.sPattern = sLine;
        tRule.bNegated = bNegated;
        tRule.tExpression = patternToRegularExpression(sLine, bAnchored, bDirectoryOnly);
        m_lRules << tRule;
    }
}

//-------------------------------------------------------------------------------------------------

/*!
    Converts \a sPattern into a regular expression matching the whole relative file name.
*/
QRegularExpression CIgnoreRules::patternToRegularExpression(const QString& sPattern, bool bAnchored, bool bDirectoryOnly)
{
    QString sTranslatedPattern;

    for (int iIndex = 0; iIndex < sPattern.count(); ++iIndex)
    {
        QChar cCharacter = sPattern.at(iIndex);

        if (cCharacter == '*')
        {
            if (iIndex + 1 < sPattern.count() && sPattern.at(iIndex + 1) == '*')
            {
                sTranslatedPattern += ".*";
                ++iIndex;
            }
            else
            {
                sTranslatedPattern += "[^/]*";
            }
        }
        else if (cCharacter == '?')
        {
            sTranslatedPattern += "[^/]";
        }
        else
        {
            sTranslatedPattern += QRegularExpression::escape(QString(cCharacter));
        }
    }

    QString sExpression;

    if (not bAnchored)
        sExpression += "(.*/)?";

    sExpression += sTranslatedPattern;

    if (bDirectoryOnly)
        sExpression += "/.*";
    else
        sExpression += "(/.*)?";

    return QRegularExpression(QString("^%1$").arg(sExpression));
}

//-------------------------------------------------------------------------------------------------

/*!
    Collects relative file names under \a sCurrentPath, skipping the repository data folder.
*/
void CIgnoreRules::listFolderFilesRecursive(const QString& sRootPath, const QString& sCurrentPath, QStringList& lResult)
{
    QDir tDirectory(sCurrentPath);

    if (not tDirectory.exists())
        return;

    QDir::Filters tFileFilters = QDir::Files | QDir::Hidden | QDir::NoSymLinks;
    for (const QFileInfo& tEntry : tDirectory.entryInfoList(tFileFilters))
        lResult << CUtils::relativeFileName(sRootPath, tEntry.absoluteFilePath());

    QDir::Filters tFolderFilters = QDir::Dirs | QDir::Hidden | QDir::NoDotAndDotDot | QDir::NoSymLinks;
    for (const QFileInfo& tEntry : tDirectory.entryInfoList(tFolderFilters))
    {
        if (tEntry.fileName() != CStrings::s_sPathAzeDataRootPath)
            listFolderFilesRecursive(sRootPath, tEntry.absoluteFilePath(), lResult);
    }
}

//-------------------------------------------------------------------------------------------------

} // namespace Aze
