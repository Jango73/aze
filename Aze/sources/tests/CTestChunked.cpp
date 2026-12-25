
// Qt
#include <QCoreApplication>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QHostAddress>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QTcpServer>
#include <QTimer>
#include <QUrl>

// qt-plus
#include "File/CChunkAssembler.h"
#include <CXMLNode.h>

// AzeLib
#include "CChunkedObjectTransfer.h"
#include "CError.h"
#include "CRepository.h"
#include "CStrings.h"

// Application
#include "../common/CConstants.h"
#include "../server/CAzeServerProcessor.h"
#include "CTestChunked.h"
#include "CTestMacros.h"

//-------------------------------------------------------------------------------------------------

#define CHUNKED_RUN(FOLDER, ...) \
    do { \
        QString sRunOutput; \
        QVERIFY2(chunkedRun(m_sArgument0, FOLDER, { __VA_ARGS__ }, sRunOutput), \
                 qPrintable(sRunOutput)); \
    } while (false)

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Returns a free local TCP port, 0 when none is available.
*/
/***************************************************************************/
static quint16 chunkedFreePort()
{
    QTcpServer tServer;

    if (not tServer.listen(QHostAddress::LocalHost, 0))
        return 0;

    quint16 uiPort = tServer.serverPort();
    tServer.close();

    return uiPort;
}

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Runs the client binary in \a sWorkingFolder with \a lArguments.
*/
/***************************************************************************/
static bool chunkedRun(const QString& sBinaryPath, const QString& sWorkingFolder, const QStringList& lArguments, QString& sOutput)
{
    QProcess tProcess;
    tProcess.setWorkingDirectory(sWorkingFolder);
    tProcess.setProcessChannelMode(QProcess::MergedChannels);
    QEventLoop tLoop;
    QTimer tTimer;
    tTimer.setSingleShot(true);
    QObject::connect(&tTimer, &QTimer::timeout, &tLoop, &QEventLoop::quit);
    QObject::connect(&tProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), &tLoop, &QEventLoop::quit);
    tProcess.start(sBinaryPath, lArguments);
    tTimer.start(30000);
    tLoop.exec();

    sOutput = QString::fromUtf8(tProcess.readAll());

    if (not tTimer.isActive())
    {
        tProcess.kill();
        tProcess.waitForFinished(1000);
        sOutput.prepend(QStringLiteral("Command timed out: "));
        return false;
    }

    tTimer.stop();

    return tProcess.exitCode() == 0;
}

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Posts a JSON node to \a sUrl and parses the returned JSON node.
*/
/***************************************************************************/
static CXMLNode chunkedPost(const QString& sUrl, const CXMLNode& xRequest)
{
    QNetworkAccessManager tManager;
    QNetworkRequest tRequest{QUrl(sUrl)};
    tRequest.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    QNetworkReply* pReply = tManager.post(tRequest, xRequest.toJsonString().simplified().toUtf8());
    QEventLoop tLoop;
    QTimer tTimer;
    tTimer.setSingleShot(true);
    QObject::connect(&tTimer, &QTimer::timeout, &tLoop, &QEventLoop::quit);
    QObject::connect(pReply, &QNetworkReply::finished, &tLoop, &QEventLoop::quit);
    tTimer.start(10000);
    tLoop.exec();
    CXMLNode xResponse = CXMLNode::parseJSON(QString::fromUtf8(pReply->readAll()));
    pReply->deleteLater();
    return xResponse;
}

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Constructor.
* \param sArgument0 Binary path, forwarded to the fixture.
*/
/***************************************************************************/
CTestChunked::CTestChunked(const QString& sArgument0)
    : CTestFixture(sArgument0)
{
}

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Returns deterministic binary content of \a iBytes bytes.
*/
/***************************************************************************/
QByteArray CTestChunked::largeContent(int iBytes) const
{
    QByteArray baContent;
    baContent.reserve(iBytes);

    for (int iIndex = 0; iIndex < iBytes; iIndex++)
        baContent.append(char((iIndex * 31 + (iIndex >> 8)) & 0xFF));

    return baContent;
}

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Pushes, clones and pulls an object above the large object threshold.
*/
/***************************************************************************/
void CTestChunked::testPushPullCloneLargeObject()
{
    int iArgc = 1;
    QByteArray baBinaryPath = m_sArgument0.toLocal8Bit();
    char* sBinaryPath = baBinaryPath.data();
    char* lArgv[1] = { sBinaryPath };
    QCoreApplication tApplication(iArgc, lArgv);

    clearRepository();
    QDir rootDir(m_sRootPath);
    QVERIFY(rootDir.mkdir(m_sFilesFolderName));
    QDir filesDir(m_sFilesFolderPath);
    QVERIFY(filesDir.mkdir(m_sFilesSubFolderName));
    CHUNKED_RUN(m_sRootPath, { CConstants::s_sSwitchInitRepository });

    const int iBytes = Aze::CChunkedObjectTransfer::s_iLargeObjectThreshold + 1024 * 1024;
    QByteArray baLarge = largeContent(iBytes);
    QString sObjectId = CChunkedTransfer::digest(baLarge);

    QFile fLarge(QStringLiteral("%1/Files/Large.bin").arg(m_sRootPath));
    QVERIFY(fLarge.open(QIODevice::WriteOnly));
    QCOMPARE(fLarge.write(baLarge), qint64(baLarge.size()));
    fLarge.close();

    CHUNKED_RUN(m_sRootPath, { CConstants::s_sSwitchStage,
                               QStringLiteral("--%1").arg(SILENT_OR_DEBUG),
                               QStringLiteral("Files/Large.bin") });
    CHUNKED_RUN(m_sRootPath, { CConstants::s_sSwitchCommit,
                               QStringLiteral("--%1").arg(SILENT_OR_DEBUG),
                               QStringLiteral("--%1").arg(CConstants::s_sSwitchMessage),
                               QStringLiteral("Large object"),
                               QStringLiteral("--%1").arg(CConstants::s_sSwitchAuthor),
                               m_sAuthor });

    QDir oParent(m_sRootPath);
    QVERIFY(oParent.cdUp());
    QString sServerBasePath = oParent.absoluteFilePath("aze-tests-server");
    QString sServerRepoPath = QStringLiteral("%1/remote").arg(sServerBasePath);
    QDir(sServerBasePath).removeRecursively();
    QVERIFY(QDir().mkpath(sServerRepoPath));

    Aze::CRepository oServerRepository(sServerRepoPath);
    QVERIFY(oServerRepository.init() == Aze::CError::eNone);

    quint16 uiPort = chunkedFreePort();
    QVERIFY(uiPort != 0);
    CAzeServerProcessor tServer(uiPort, QHostAddress::LocalHost);
    tServer.setRepositoriesBasePath(sServerBasePath);
    QVERIFY(tServer.isListening());

    QString sRemoteHost = QStringLiteral("127.0.0.1:%1/remote").arg(uiPort);
    CHUNKED_RUN(m_sRootPath, { CConstants::s_sSwitchSetRemoteHost, sRemoteHost });
    CHUNKED_RUN(m_sRootPath, { CConstants::s_sSwitchPush });

    Aze::CRepository oServerFresh(sServerRepoPath);
    QVERIFY(oServerFresh.ok());
    QVERIFY(oServerFresh.database()->fileWithIdExists(sObjectId));

    QString sClonePath = oParent.absoluteFilePath("aze-tests-clone");
    QDir(sClonePath).removeRecursively();
    CHUNKED_RUN(m_sRootPath, { CConstants::s_sSwitchClone, sClonePath });

    QFile fCloned(QStringLiteral("%1/Files/Large.bin").arg(sClonePath));
    QVERIFY(fCloned.open(QIODevice::ReadOnly));
    QCOMPARE(fCloned.readAll(), baLarge);
    fCloned.close();

    QByteArray baUpdated = baLarge;
    baUpdated[0] = char(baUpdated[0] ^ 0xFF);
    QString sUpdatedId = CChunkedTransfer::digest(baUpdated);
    QVERIFY(fLarge.open(QIODevice::WriteOnly));
    QCOMPARE(fLarge.write(baUpdated), qint64(baUpdated.size()));
    fLarge.close();

    CHUNKED_RUN(m_sRootPath, { CConstants::s_sSwitchStage,
                               QStringLiteral("--%1").arg(SILENT_OR_DEBUG),
                               QStringLiteral("Files/Large.bin") });
    CHUNKED_RUN(m_sRootPath, { CConstants::s_sSwitchCommit,
                               QStringLiteral("--%1").arg(SILENT_OR_DEBUG),
                               QStringLiteral("--%1").arg(CConstants::s_sSwitchMessage),
                               QStringLiteral("Updated large object"),
                               QStringLiteral("--%1").arg(CConstants::s_sSwitchAuthor),
                               m_sAuthor });
    CHUNKED_RUN(m_sRootPath, { CConstants::s_sSwitchPush });
    CHUNKED_RUN(sClonePath, { CConstants::s_sSwitchSetRemoteHost, sRemoteHost });
    CHUNKED_RUN(sClonePath, { CConstants::s_sSwitchPull });

    Aze::CRepository oCloneRepository(sClonePath);
    QVERIFY(oCloneRepository.ok());
    QVERIFY(oCloneRepository.database()->fileWithIdExists(sUpdatedId));
    QVERIFY(fCloned.open(QIODevice::ReadOnly));
    QCOMPARE(fCloned.readAll(), baUpdated);
    fCloned.close();

    tServer.close();
    QVERIFY(QDir(sServerBasePath).removeRecursively());
    QVERIFY(QDir(sClonePath).removeRecursively());
    clearRepository();
}

//-------------------------------------------------------------------------------------------------

/***************************************************************************/
/*!
* \brief Rejects corrupted chunk payloads, missing objects and oversized objects.
*/
/***************************************************************************/
void CTestChunked::testChunkRejection()
{
    int iArgc = 1;
    QByteArray baBinaryPath = m_sArgument0.toLocal8Bit();
    char* sBinaryPath = baBinaryPath.data();
    char* lArgv[1] = { sBinaryPath };
    QCoreApplication tApplication(iArgc, lArgv);

    clearRepository();

    QDir oParent(m_sRootPath);
    QVERIFY(oParent.cdUp());
    QString sServerBasePath = oParent.absoluteFilePath("aze-tests-server");
    QString sServerRepoPath = QStringLiteral("%1/remote").arg(sServerBasePath);
    QDir(sServerBasePath).removeRecursively();
    QVERIFY(QDir().mkpath(sServerRepoPath));

    Aze::CRepository oServerRepository(sServerRepoPath);
    QVERIFY(oServerRepository.init() == Aze::CError::eNone);

    quint16 uiPort = chunkedFreePort();
    QVERIFY(uiPort != 0);
    CAzeServerProcessor tServer(uiPort, QHostAddress::LocalHost);
    tServer.setRepositoriesBasePath(sServerBasePath);
    QVERIFY(tServer.isListening());

    QString sUrl = QStringLiteral("http://127.0.0.1:%1/remote").arg(uiPort);

    QByteArray baData = largeContent(256 * 1024);
    QString sObjectId = CChunkedTransfer::digest(baData);
    QVector<CChunkDescriptor> lChunks = CChunkedTransfer::split(baData, 128 * 1024, sObjectId);
    QCOMPARE(lChunks.count(), 2);
    lChunks[0].m_baData[0] = char(lChunks[0].m_baData[0] ^ 0xFF);

    for (const CChunkDescriptor& tChunk : lChunks)
    {
        CXMLNode xCorrupt = Aze::CChunkedObjectTransfer::buildPutChunkRequest(tChunk);
        Aze::CError::EErrorCode eCode = Aze::CError::fromResultNode(chunkedPost(sUrl, xCorrupt));
        if (tChunk.m_iIndex == lChunks.count() - 1)
            QCOMPARE(eCode, Aze::CError::eObjectStoreFailed);
        else
            QCOMPARE(eCode, Aze::CError::eNone);
    }

    CXMLNode xMissing = Aze::CChunkedObjectTransfer::buildGetChunkRequest(
                QStringLiteral("0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"), 0);
    QCOMPARE(Aze::CError::fromResultNode(chunkedPost(sUrl, xMissing)), Aze::CError::eNoSuchFile);

    CChunkDescriptor tOversized;
    tOversized.m_sTransferId = QStringLiteral("0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef");
    tOversized.m_iChunkBytes = CChunkedTransfer::s_iDefaultChunkBytes;
    tOversized.m_iCount = Aze::CChunkedObjectTransfer::s_iDefaultMaxChunkedObjectBytes / tOversized.m_iChunkBytes + 1;
    tOversized.m_iTotalBytes = Aze::CChunkedObjectTransfer::s_iDefaultMaxChunkedObjectBytes + 1;
    tOversized.m_iIndex = 0;
    tOversized.m_baData = QByteArray(tOversized.m_iChunkBytes, 'x');
    CXMLNode xOversized = Aze::CChunkedObjectTransfer::buildPutChunkRequest(tOversized);
    QCOMPARE(Aze::CError::fromResultNode(chunkedPost(sUrl, xOversized)), Aze::CError::eRequestTooLarge);

    tServer.close();
    QVERIFY(QDir(sServerBasePath).removeRecursively());
    clearRepository();
}

//-------------------------------------------------------------------------------------------------
