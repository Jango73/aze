
// Qt
#include <QDir>
#include <QFileInfo>

// Application
#include "CGlobalConfiguration.h"
#include "CStrings.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

const char* CGlobalConfiguration::s_sEnvironmentFilePath       = "AZE_CONFIG_FILE";
const QString CGlobalConfiguration::s_sKeyUserAuthor            = QStringLiteral("user.author");
const QString CGlobalConfiguration::s_sKeyInitDefaultBranch     = QStringLiteral("init.defaultBranch");
const QString CGlobalConfiguration::s_sAliasPrefix              = QStringLiteral("alias.");

//-------------------------------------------------------------------------------------------------

/*!
    Loads the user global configuration from the standard application configuration
    location, or from the file designated by \a sFilePath / AZE_CONFIG_FILE when provided.
*/
CGlobalConfiguration::CGlobalConfiguration(QObject* parent, const QString& sFilePath)
    : QObject(parent)
    , m_pSettings(nullptr)
{
    QString sResolvedPath = sFilePath;

    if (sResolvedPath.isEmpty())
        sResolvedPath = qEnvironmentVariable(s_sEnvironmentFilePath);

    if (not sResolvedPath.isEmpty())
    {
        QString sFolderPath = QFileInfo(sResolvedPath).absolutePath();
        QDir().mkpath(sFolderPath);
        m_pSettings = new QSettings(sResolvedPath, QSettings::IniFormat, this);
    }
    else
    {
        m_pSettings = new QSettings(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("Aze"), QStringLiteral("Aze"), this);
    }
}

//-------------------------------------------------------------------------------------------------

/*!
    Returns the stored value for \a sKey, or an empty string when the key is absent or invalid.
*/
QString CGlobalConfiguration::value(const QString& sKey) const
{
    if (not isValidKey(sKey))
        return QString();

    return m_pSettings->value(toSettingsKey(sKey)).toString();
}

//-------------------------------------------------------------------------------------------------

/*!
    Returns true when \a sKey is valid and has a stored value.
*/
bool CGlobalConfiguration::contains(const QString& sKey) const
{
    return isValidKey(sKey) && m_pSettings->contains(toSettingsKey(sKey));
}

//-------------------------------------------------------------------------------------------------

/*!
    Stores \a sValue for \a sKey and synchronizes the file immediately.
*/
bool CGlobalConfiguration::setValue(const QString& sKey, const QString& sValue)
{
    if (not isValidKey(sKey) || not isValidValue(sKey, sValue))
        return false;

    m_pSettings->setValue(toSettingsKey(sKey), sValue);
    m_pSettings->sync();

    return m_pSettings->status() == QSettings::NoError;
}

//-------------------------------------------------------------------------------------------------

/*!
    Removes \a sKey and synchronizes the file immediately.
*/
bool CGlobalConfiguration::remove(const QString& sKey)
{
    if (not isValidKey(sKey))
        return false;

    m_pSettings->remove(toSettingsKey(sKey));
    m_pSettings->sync();

    return m_pSettings->status() == QSettings::NoError;
}

//-------------------------------------------------------------------------------------------------

/*!
    Returns the sorted list of stored keys in dot notation, excluding invalid keys.
*/
QStringList CGlobalConfiguration::keys() const
{
    QStringList lKeys;

    for (const QString& sSettingsKey : m_pSettings->allKeys())
    {
        QString sKey = fromSettingsKey(sSettingsKey);

        if (isValidKey(sKey) && not lKeys.contains(sKey))
            lKeys << sKey;
    }

    lKeys.sort(Qt::CaseInsensitive);

    return lKeys;
}

//-------------------------------------------------------------------------------------------------

/*!
    Returns the configured default commit author, empty when absent.
*/
QString CGlobalConfiguration::defaultAuthor() const
{
    return value(s_sKeyUserAuthor);
}

//-------------------------------------------------------------------------------------------------

/*!
    Returns the configured default branch name, falling back to the built-in default.
*/
QString CGlobalConfiguration::defaultBranch() const
{
    QString sBranch = value(s_sKeyInitDefaultBranch);

    if (sBranch.isEmpty())
        return CStrings::s_sDefaultBranchName;

    return sBranch;
}

//-------------------------------------------------------------------------------------------------

/*!
    Returns the sorted list of defined alias names.
*/
QStringList CGlobalConfiguration::aliasNames() const
{
    QStringList lNames;

    for (const QString& sKey : keys())
    {
        if (sKey.startsWith(s_sAliasPrefix))
            lNames << sKey.mid(s_sAliasPrefix.length());
    }

    return lNames;
}

//-------------------------------------------------------------------------------------------------

/*!
    Returns the command line defined for the alias \a sName.
*/
QString CGlobalConfiguration::aliasValue(const QString& sName) const
{
    return value(s_sAliasPrefix + sName);
}

//-------------------------------------------------------------------------------------------------

/*!
    Tells whether \a sKey is one of the supported global configuration keys.
*/
bool CGlobalConfiguration::isValidKey(const QString& sKey)
{
    if (sKey == s_sKeyUserAuthor || sKey == s_sKeyInitDefaultBranch)
        return true;

    if (sKey.startsWith(s_sAliasPrefix))
        return isValidAliasName(sKey.mid(s_sAliasPrefix.length()));

    return false;
}

//-------------------------------------------------------------------------------------------------

/*!
    Tells whether \a sValue is acceptable for \a sKey.
*/
bool CGlobalConfiguration::isValidValue(const QString& sKey, const QString& sValue)
{
    if (sValue.trimmed().isEmpty())
        return false;

    if (sKey == s_sKeyInitDefaultBranch)
        return isValidBranchName(sValue);

    return true;
}

//-------------------------------------------------------------------------------------------------

/*!
    Converts dot notation into the group syntax used by QSettings.
*/
QString CGlobalConfiguration::toSettingsKey(const QString& sKey)
{
    return QString(sKey).replace(QLatin1Char('.'), QLatin1Char('/'));
}

//-------------------------------------------------------------------------------------------------

/*!
    Converts the group syntax used by QSettings into dot notation.
*/
QString CGlobalConfiguration::fromSettingsKey(const QString& sSettingsKey)
{
    return QString(sSettingsKey).replace(QLatin1Char('/'), QLatin1Char('.'));
}

//-------------------------------------------------------------------------------------------------

/*!
    Tells whether \a sName is a valid branch name for a new repository.
*/
bool CGlobalConfiguration::isValidBranchName(const QString& sName)
{
    if (sName.isEmpty() || sName.startsWith(QLatin1Char('-')) || sName.startsWith(QLatin1Char('.')) || sName.endsWith(QLatin1Char('.')))
        return false;

    if (sName.contains(QStringLiteral("..")))
        return false;

    for (QChar cCharacter : sName)
    {
        if (cCharacter.isLetterOrNumber() || cCharacter == QLatin1Char('-') || cCharacter == QLatin1Char('_') || cCharacter == QLatin1Char('.'))
            continue;

        return false;
    }

    return true;
}

//-------------------------------------------------------------------------------------------------

/*!
    Tells whether \a sName is a valid alias name.
*/
bool CGlobalConfiguration::isValidAliasName(const QString& sName)
{
    if (sName.isEmpty())
        return false;

    for (QChar cCharacter : sName)
    {
        if (cCharacter.isLetterOrNumber() || cCharacter == QLatin1Char('-') || cCharacter == QLatin1Char('_'))
            continue;

        return false;
    }

    return true;
}

//-------------------------------------------------------------------------------------------------

} // namespace Aze
