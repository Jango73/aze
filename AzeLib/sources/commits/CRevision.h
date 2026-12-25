
#pragma once

// Global
#include "../Aze_global.h"

// Qt
#include <QObject>

// Application
#include "../CError.h"
#include "../objects/CCommit.h"

//-------------------------------------------------------------------------------------------------

namespace Aze {

class CRepository;

class AZE_SHARED_EXPORT CRevision : public QObject
{
    Q_OBJECT

public:

    //! Returns true when sText names a working tree revision
    static bool isWorkingKeyword(const QString& sText);

    //! Parses sText into its base revision and ancestor delta
    static CError::EErrorCode parse(const QString& sText, QString& sBase, int& iDelta);

    //! Resolves sRevision into a commit owned by pOwner and its ancestor delta
    //! Leaves pCommit null when sRevision is neither a known keyword nor an existing commit
    static CError::EErrorCode resolve(CRepository* pRepository, const QString& sRevision, QObject* pOwner, CCommit*& pCommit, int& iDelta);

    //! Builds the commit-like tree for a working tree keyword
    static CError::EErrorCode buildWorkingCommit(CRepository* pRepository, const QString& sKeyword, QObject* pOwner, CCommit*& pCommit);
};

}
