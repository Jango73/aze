
#pragma once

// Global
#include "Aze_global.h"

// Qt
#include <QObject>
#include <QSettings>
#include <QStringList>

//-------------------------------------------------------------------------------------------------

namespace Aze {

class AZE_SHARED_EXPORT CGlobalConfiguration : public QObject
{
    Q_OBJECT

public:

    //-------------------------------------------------------------------------------------------------
    // Properties
    //-------------------------------------------------------------------------------------------------

    static const char* s_sEnvironmentFilePath;
    static const QString s_sKeyUserAuthor;
    static const QString s_sKeyInitDefaultBranch;
    static const QString s_sAliasPrefix;

    //-------------------------------------------------------------------------------------------------
    // Constructor
    //-------------------------------------------------------------------------------------------------

    //! Loads the user global configuration, or the file designated by AZE_CONFIG_FILE when set
    CGlobalConfiguration(QObject* parent = nullptr, const QString& sFilePath = QString());

    //-------------------------------------------------------------------------------------------------
    // Control methods
    //-------------------------------------------------------------------------------------------------

    //! Returns the stored value for \a sKey, or an empty string when absent
    QString value(const QString& sKey) const;

    //! Tells whether \a sKey has a stored value
    bool contains(const QString& sKey) const;

    //! Stores \a sValue for \a sKey, returning false when the key, value or file write fails
    bool setValue(const QString& sKey, const QString& sValue);

    //! Removes \a sKey, returning false when the key or file write fails
    bool remove(const QString& sKey);

    //! Returns the sorted list of stored keys in dot notation
    QStringList keys() const;

    //! Returns the default commit author, empty when not configured
    QString defaultAuthor() const;

    //! Returns the default branch name for new repositories
    QString defaultBranch() const;

    //! Returns the sorted list of defined alias names
    QStringList aliasNames() const;

    //! Returns the command line defined for the alias \a sName, empty when absent
    QString aliasValue(const QString& sName) const;

    //! Tells whether \a sKey is a supported configuration key
    static bool isValidKey(const QString& sKey);

    //! Tells whether \a sValue is acceptable for \a sKey
    static bool isValidValue(const QString& sKey, const QString& sValue);

private:

    //! Converts dot notation into the group syntax used by QSettings
    static QString toSettingsKey(const QString& sKey);

    //! Converts the group syntax used by QSettings into dot notation
    static QString fromSettingsKey(const QString& sSettingsKey);

    //! Tells whether \a sName is a valid branch name
    static bool isValidBranchName(const QString& sName);

    //! Tells whether \a sName is a valid alias name
    static bool isValidAliasName(const QString& sName);

    //-------------------------------------------------------------------------------------------------
    // Properties
    //-------------------------------------------------------------------------------------------------

    QSettings* m_pSettings;
};

} // namespace Aze

//-------------------------------------------------------------------------------------------------
