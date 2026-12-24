
#pragma once

// Global
#include "../Aze_global.h"

// Qt
#include <QObject>
#include <QString>

// Application
#include "../CError.h"
#include "../CGlobalConfiguration.h"

//-------------------------------------------------------------------------------------------------

namespace Aze {

class AZE_SHARED_EXPORT CConfigCommand : public QObject
{
    Q_OBJECT

public:

    //-------------------------------------------------------------------------------------------------
    // Properties
    //-------------------------------------------------------------------------------------------------

    enum EAction
    {
        eActionList,
        eActionGet,
        eActionSet,
        eActionUnset
    };

    //-------------------------------------------------------------------------------------------------
    // Constructor
    //-------------------------------------------------------------------------------------------------

    //! Constructs a configuration command operating on \a pConfiguration
    CConfigCommand(CGlobalConfiguration* pConfiguration, EAction eAction, const QString& sKey = QString(), const QString& sValue = QString(), QString* pOutput = nullptr);

    //-------------------------------------------------------------------------------------------------
    // Control methods
    //-------------------------------------------------------------------------------------------------

    //! Executes the requested configuration action
    CError::EErrorCode execute();

    //-------------------------------------------------------------------------------------------------
    // Properties
    //-------------------------------------------------------------------------------------------------

private:

    CGlobalConfiguration* m_pConfiguration;
    EAction               m_eAction;
    QString               m_sKey;
    QString               m_sValue;
    QString*              m_pOutput;
};

} // namespace Aze

//-------------------------------------------------------------------------------------------------
