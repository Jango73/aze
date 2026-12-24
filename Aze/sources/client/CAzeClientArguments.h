
#pragma once

// Qt
#include <QObject>
#include <QCoreApplication>
#include <QCommandLineParser>
#include <QCommandLineOption>
#include <QStringList>

// AzeLib
#include "CGlobalConfiguration.h"

// Application
#include "../common/CConstants.h"

//-------------------------------------------------------------------------------------------------

class CAzeClientArguments : public QObject
{
public:

    CAzeClientArguments(QCoreApplication& app);

    void showHelp(QTextStream* pOutStream);

private:

    static constexpr int s_iMaxAliasDepth = 0x8;

    QStringList expandAliasArguments(const QStringList& lArguments, const Aze::CGlobalConfiguration& tConfiguration, bool& bLoopDetected, QString& sLoopName);

    static int commandArgumentIndex(const QStringList& lArguments);

public:

    QCommandLineParser      m_tParser;
    QCommandLineOption      m_oAbort;
    QCommandLineOption      m_oAll;
    QCommandLineOption      m_oLoose;
    QCommandLineOption      m_oClean;
    QCommandLineOption      m_oContinue;
    QCommandLineOption      m_oModified;
    QCommandLineOption      m_oAdded;
    QCommandLineOption      m_oDeleted;
    QCommandLineOption      m_oForce;
    QCommandLineOption      m_oMissing;
    QCommandLineOption      m_oIgnored;
    QCommandLineOption      m_oAuthor;
    QCommandLineOption      m_oMessage;
    QCommandLineOption      m_oStart;
    QCommandLineOption      m_oCount;
    QCommandLineOption      m_oAllowFileDelete;
    QCommandLineOption      m_oGraph;
    QCommandLineOption      m_oNoFastForward;
    QCommandLineOption      m_oDryRun;
    QCommandLineOption      m_oFrom;
    QCommandLineOption      m_oRetention;
    QCommandLineOption      m_oSilent;
    QCommandLineOption      m_oDebug;
    QCommandLineOption      m_oTextCache;
    QCommandLineOption      m_oTo;
    QCommandLineOption      m_oUnset;
    CConstants::ECommand    m_eCommand;
    QStringList             m_lFilesAndIds;
    QStringList             m_lRawArguments;
    bool                    m_bAliasLoop;
    QString                 m_sAliasLoopName;
};

//-------------------------------------------------------------------------------------------------
