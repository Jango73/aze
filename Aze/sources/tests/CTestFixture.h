
#pragma once

// Qt
#include <QtTest/QtTest>

// AzeLib
#include "CRepository.h"

//-------------------------------------------------------------------------------------------------

class CTestFixture : public QObject
{
    Q_OBJECT

public:

    explicit CTestFixture(const QString& sArgument0);

protected:

    //-------------------------------------------------------------------------------------------------
    // Control methods
    //-------------------------------------------------------------------------------------------------

    //! Deletes all folders and files in the test repository and the isolated global configuration
    void clearRepository();

    //! Deletes the isolated global configuration file
    void clearGlobalConfiguration();

    //! Returns the isolated test folder (<repository>/tmp/aze-tests), created if needed
    QString testDirectoryPath();

    //!
    bool createFile(const QString& sName, const QString& sContent);

    //!
    bool deleteFile(const QString& sName);

    //!
    bool readFile(const QString& sName, QString& sContent);

    //! Executes a command
    QString exec(const QStringList& lInputArguments);

    //! Converts an error code to the string returned by exec on empty output
    static QString expectedCode(Aze::CError::EErrorCode eCode);

    //-------------------------------------------------------------------------------------------------
    // Properties
    //-------------------------------------------------------------------------------------------------

protected:

    QString m_sArgument0;
    QString m_sRootPath;
    QString m_sGlobalConfigFilePath;
    QString m_sDataPath;
    QString m_sAuthor;
    QString m_sInfoPath;
    QString m_sTrunkPath;
    QString m_sBranch1Path;
    QString m_sFilesFolderName;
    QString m_sFilesFolderPath;
    QString m_sFilesSubFolderName;
    QString m_sFilesSubFolderPath;
    QString m_sBranch1;
    QString m_sBranch2;
};

//-------------------------------------------------------------------------------------------------
