
// Application
#include "CConfigCommand.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

/*!
    Constructs a CConfigCommand. \br\br
    \a pConfiguration holds the global settings, \a eAction selects the operation,
    \a sKey and \a sValue carry the operands and \a pOutput receives printable output.
*/
CConfigCommand::CConfigCommand(CGlobalConfiguration* pConfiguration, EAction eAction, const QString& sKey, const QString& sValue, QString* pOutput)
    : QObject(nullptr)
    , m_pConfiguration(pConfiguration)
    , m_eAction(eAction)
    , m_sKey(sKey)
    , m_sValue(sValue)
    , m_pOutput(pOutput)
{
}

//-------------------------------------------------------------------------------------------------

/*!
    Executes the global configuration action. \br\br
    Rejects unknown keys with eInvalidConfigKey, unacceptable values with
    eInvalidConfigValue, absent keys on get and unset with eConfigKeyNotFound,
    and file write failures with eConfigWriteFailed. \br
*/
CError::EErrorCode CConfigCommand::execute()
{
    if (m_eAction == eActionList)
    {
        if (m_pOutput != nullptr)
        {
            for (const QString& sKey : m_pConfiguration->keys())
                (*m_pOutput) += QStringLiteral("%1=%2\n").arg(sKey, m_pConfiguration->value(sKey));
        }

        return CError::eNone;
    }

    if (not CGlobalConfiguration::isValidKey(m_sKey))
        return CError::eInvalidConfigKey;

    switch (m_eAction)
    {
    case eActionGet:
    {
        if (not m_pConfiguration->contains(m_sKey))
            return CError::eConfigKeyNotFound;

        if (m_pOutput != nullptr)
            (*m_pOutput) += m_pConfiguration->value(m_sKey) + QStringLiteral("\n");

        return CError::eNone;
    }

    case eActionSet:
    {
        if (not CGlobalConfiguration::isValidValue(m_sKey, m_sValue))
            return CError::eInvalidConfigValue;

        return m_pConfiguration->setValue(m_sKey, m_sValue) ? CError::eNone : CError::eConfigWriteFailed;
    }

    case eActionUnset:
    {
        if (not m_pConfiguration->contains(m_sKey))
            return CError::eConfigKeyNotFound;

        return m_pConfiguration->remove(m_sKey) ? CError::eNone : CError::eConfigWriteFailed;
    }

    case eActionList:
        break;
    }

    return CError::eGeneric;
}

//-------------------------------------------------------------------------------------------------

} // namespace Aze
