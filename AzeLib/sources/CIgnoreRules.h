
#pragma once

// Global
#include "Aze_global.h"

// Qt
#include <QObject>
#include <QRegularExpression>
#include <QStringList>

//-------------------------------------------------------------------------------------------------

namespace Aze {

struct IGNORE_RULE
{
    QString sPattern;
    QRegularExpression tExpression;
    bool bNegated;
};

class AZE_SHARED_EXPORT CIgnoreRules : public QObject
{
    Q_OBJECT

public:

    //-------------------------------------------------------------------------------------------------
    // Properties
    //-------------------------------------------------------------------------------------------------

    static const QString s_sFileName;

    //-------------------------------------------------------------------------------------------------
    // Constructor
    //-------------------------------------------------------------------------------------------------

    //! Loads the ignore rules from \a sRootPath.
    CIgnoreRules(const QString& sRootPath = QString(), QObject* parent = nullptr);

    //-------------------------------------------------------------------------------------------------
    // Control methods
    //-------------------------------------------------------------------------------------------------

    //! Sets \a sRootPath and reloads the ignore rules.
    void setRootPath(const QString& sRootPath);

    //! Returns the working folder root path.
    QString rootPath() const;

    //! Returns true when \a sRelativeFileName matches the last applicable ignore rule.
    bool isIgnored(const QString& sRelativeFileName) const;

    //! Returns the sorted relative names of ignored working folder files.
    QStringList ignoredFiles() const;

    //! Returns the sorted relative names of working folder files under \a sRootPath, excluding the repository data folder.
    static QStringList folderFiles(const QString& sRootPath);

    //! Returns the identifier of the ignore file content under \a sRootPath, empty when absent.
    static QString signature(const QString& sRootPath);

private:

    //-------------------------------------------------------------------------------------------------
    // Control methods
    //-------------------------------------------------------------------------------------------------

    //! Reads the ignore file and compiles its patterns.
    void loadRules();

    //! Converts \a sPattern into a regular expression matching the whole relative file name.
    static QRegularExpression patternToRegularExpression(const QString& sPattern, bool bAnchored, bool bDirectoryOnly);

    //! Collects relative file names under \a sCurrentPath, skipping the repository data folder.
    static void listFolderFilesRecursive(const QString& sRootPath, const QString& sCurrentPath, QStringList& lResult);

    //-------------------------------------------------------------------------------------------------
    // Properties
    //-------------------------------------------------------------------------------------------------

    QString m_sRootPath;
    QList<IGNORE_RULE> m_lRules;
};

} // namespace Aze
