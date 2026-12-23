
#pragma once

// Global
#include "../Aze_global.h"

// Qt
#include <QByteArray>
#include <QObject>
#include <QString>

// Application
#include "CFileEntry.h"
#include "CCommit.h"

//-------------------------------------------------------------------------------------------------

namespace Aze {

class CDatabase;

class AZE_SHARED_EXPORT CWorkingFolderWriter : public QObject
{
    Q_OBJECT

public:

    //-------------------------------------------------------------------------------------------------
    // Constructor
    //-------------------------------------------------------------------------------------------------

    CWorkingFolderWriter(CDatabase* pDatabase, QObject* parent = nullptr);

    //-------------------------------------------------------------------------------------------------
    // Control methods
    //-------------------------------------------------------------------------------------------------

    //! Writes \a baData at the path of \a tFile and applies its attributes
    bool writeFile(const CFileEntry& tFile, const QByteArray& baData);

    //! Applies the attributes of \a tFile to an existing file
    bool applyAttributes(const CFileEntry& tFile);

    //-------------------------------------------------------------------------------------------------
    // Static control methods
    //-------------------------------------------------------------------------------------------------

    //! Returns the file stored at \a sRelativeFileName in \a pCommit
    static CFileEntry fileForPath(const CCommit* pCommit, const QString& sRelativeFileName);

    //-------------------------------------------------------------------------------------------------
    // Properties
    //-------------------------------------------------------------------------------------------------

private:

    CDatabase* m_pDatabase;
};

}
