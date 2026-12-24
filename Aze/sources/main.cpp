
// Qt
#include <QtTest/QtTest>
#include <QDebug>

// AzeLib
#include "CError.h"

// Application
#include "client/CAzeClient.h"
#include "server/CAzeServer.h"
#include "tests/CTestAze.h"

#if defined(__has_include)
#  if __has_include("BuildInfo.h")
#    include "BuildInfo.h"
#  endif
#endif

#ifndef BUILD_TIMESTAMP
#define BUILD_TIMESTAMP "unknown"
#endif

int main(int argc, char *argv[])
{
    qInfo() << QString("Aze %1 built %2").arg(AZE_VERSION_STRING).arg(BUILD_TIMESTAMP);
    if (argc > 1 && QString(argv[1]) == "run-tests")
    {
        CTestAze test(argv[0]);
        QTEST_SET_MAIN_SOURCE_PATH
        return test.runAllTests();
    }

    if (argc > 1 && QString(argv[1]) == "serve")
    {
        CAzeServer oServer(argc, argv);
        return oServer.run();
    }

    CAzeClient oClient(argc, argv);
    Aze::CError::EErrorCode eCode = oClient.run();
    if (eCode != Aze::CError::eNone && !oClient.errorReported())
    {
        QString sMessage = Aze::CError::message(eCode);
        sMessage.replace(QStringLiteral(": %1."), QStringLiteral("."));
        sMessage.replace(QStringLiteral(": %1"), QString());
        sMessage.replace(QStringLiteral("%1"), QString());
        qCritical() << QStringLiteral("Error %1: %2").arg(eCode).arg(sMessage);
    }

    return Aze::CError::toExitCode(eCode);
}
