
#pragma once

// Qt
#include <QObject>
#include <QCoreApplication>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>

// AzeLib
#include "CRepository.h"

// Application
#include "../common/CConstants.h"
#include "CAzeClientArguments.h"

//-------------------------------------------------------------------------------------------------

class CAzeClient : public QCoreApplication
{
    Q_OBJECT

public:

    //-------------------------------------------------------------------------------------------------
    // Constructor & destructor
    //-------------------------------------------------------------------------------------------------

    //! Constructor
    CAzeClient(int argc, char *argv[], QTextStream* pOutStream = nullptr);

    //! Destructor
    virtual ~CAzeClient();

    //-------------------------------------------------------------------------------------------------
    // Control methods
    //-------------------------------------------------------------------------------------------------

    //!
    Aze::CError::EErrorCode run();

    //!
    bool isASainRepository();

    //!
    void processWildCards();

    //!
    void setupRemoteHost(const QString& sHostName);

    //!
    bool errorReported() const;

    //!
    void reportError(Aze::CError::EErrorCode eCode, const QString& sDetail = QString());

    //-------------------------------------------------------------------------------------------------
    // Local commands
    //-------------------------------------------------------------------------------------------------

    //! Initializes a repository
    Aze::CError::EErrorCode init();

    //! Converts the current Git repository to an Aze repository
    Aze::CError::EErrorCode convertGit();

    //! Creates a branch
    Aze::CError::EErrorCode createBranch();

    //! Creates a tag from the current branch tip
    Aze::CError::EErrorCode createTag();

    //! Deletes a branch
    Aze::CError::EErrorCode deleteBranch();

    //! Deletes a tag
    Aze::CError::EErrorCode deleteTag();

    //! Lists the tags
    Aze::CError::EErrorCode listTags();

    //! Lists the branches, marking the current branch
    Aze::CError::EErrorCode listBranches();

    //! Renames a branch and moves the current branch pointer when needed
    Aze::CError::EErrorCode renameBranch();

    //! Switches to a branch
    Aze::CError::EErrorCode switchToBranch();

    //! Prints repo status
    Aze::CError::EErrorCode status();

    //! Stages files
    Aze::CError::EErrorCode stage();

    //! Unstages files
    Aze::CError::EErrorCode unstage();

    //! Reverts files
    Aze::CError::EErrorCode revert();

    //! Moves some files
    Aze::CError::EErrorCode move();

    //! Moves the current branch tip to an existing commit
    Aze::CError::EErrorCode moveTip();

    //! Removes some files
    Aze::CError::EErrorCode remove();

    //! Commits the staged files
    Aze::CError::EErrorCode commit();

    //! Manages the global user configuration
    Aze::CError::EErrorCode config();

    //! Rewrites the tip commit with the staged files
    Aze::CError::EErrorCode amend();

    //! Reverts all files
    Aze::CError::EErrorCode cleanUp();

    //! Show the log
    Aze::CError::EErrorCode log();

    //! Shows a diff between two commits
    Aze::CError::EErrorCode diff();

    //!
    Aze::CError::EErrorCode merge();

    //!
    Aze::CError::EErrorCode saveStash();

    //!
    Aze::CError::EErrorCode popStash();

    //! Deletes unreachable commits and objects from the local repository
    Aze::CError::EErrorCode prune();

    //!
    Aze::CError::EErrorCode patch();

    //!
    Aze::CError::EErrorCode setRemoteHost();

    //!
    Aze::CError::EErrorCode dump();

    //-------------------------------------------------------------------------------------------------
    // Remote commands
    //-------------------------------------------------------------------------------------------------

    //!
    Aze::CError::EErrorCode pull();

    //!
    Aze::CError::EErrorCode pullTag();

    //!
    Aze::CError::EErrorCode push();

    //!
    Aze::CError::EErrorCode pushTag();

    //! Clones a repository from the server into a new folder
    Aze::CError::EErrorCode clone();

    //!
    Aze::CError::EErrorCode postNetworkRequest(CXMLNode xRequest);

protected:

    //! Uploads large objects declared in \a xPushData as bounded chunks before the push payload
    Aze::CError::EErrorCode uploadPushChunks(const CXMLNode& xPushData);

    //! Fetches large objects declared in \a xPayload as bounded chunks and commits them
    //! When \a pAssembledObjectPaths is set, assembled raw paths are recorded instead of committed
    Aze::CError::EErrorCode downloadChunkedObjects(const CXMLNode& xPayload, Aze::CDatabase* pDatabase, QMap<QString, QString>* pAssembledObjectPaths = nullptr);

protected slots:

    void onNetworkAccessFinished(QNetworkReply* pReply);

    //-------------------------------------------------------------------------------------------------
    // Properties
    //-------------------------------------------------------------------------------------------------

protected:

    CAzeClientArguments     m_tArguments;
    QTextStream*            m_pOutStream;
    Aze::CRepository*       m_pRepository;
    QNetworkAccessManager*  m_pNetworkAccessManager;
    QNetworkRequest         m_tNetworkRequest;
    Aze::CError::EErrorCode m_eLastError;
    CXMLNode                m_xLastResponse;
    bool                    m_bOutputStreamIsMine;
    bool                    m_bErrorReported;
};

//-------------------------------------------------------------------------------------------------
