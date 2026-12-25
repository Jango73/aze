
// Application
#include "CCommit.h"
#include "CDatabase.h"
#include "../CUtils.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

CCommit::CCommit(QObject* parent)
    : CObject(parent)
    , m_bIsMerge(false)
    , m_bLocalContentFallback(true)
{
}

//-------------------------------------------------------------------------------------------------

CCommit::~CCommit()
{
}

//-------------------------------------------------------------------------------------------------

CCommit* CCommit::clone(QObject* parent) const
{
    CCommit* pResult = new CCommit(parent);

    pResult->setId(m_sId);
    pResult->setIsMerge(m_bIsMerge);
    pResult->setLocalContentFallback(m_bLocalContentFallback);
    pResult->setAuthor(m_sAuthor);
    pResult->setDate(m_sDate);
    pResult->setMessage(m_sMessage);
    pResult->setParents(m_lParents);
    pResult->setUser(m_mUser);
    pResult->setFiles(m_mFiles);

    return pResult;
}

//-------------------------------------------------------------------------------------------------

CXMLNode CCommit::toNode() const
{
    CXMLNode xNode(CStrings::s_sParamCommit);

    CXMLNode xInfo(CStrings::s_sParamInfo);
    xInfo.attributes()[CStrings::s_sParamIsMerge] = QString("%1").arg(int(m_bIsMerge));
    xInfo.attributes()[CStrings::s_sParamAuthor] = m_sAuthor;
    xInfo.attributes()[CStrings::s_sParamDate] = m_sDate;
    xInfo.attributes()[CStrings::s_sParamParents] = m_lParents.join(",");
    xNode << xInfo;

    CXMLNode xMessage(CStrings::s_sParamMessage);
    xMessage.setValue(m_sMessage);
    xNode << xMessage;

    CXMLNode xUser = CUtils::nodeFromDictionary(m_mUser);
    xUser.setTag(CStrings::s_sParamUser);
    xNode << xUser;

    CXMLNode xFiles(CStrings::s_sParamFiles);
    QStringList lFiles;
    for (const CFileEntry& tFile : m_mFiles)
        lFiles << tFile.toString();
    xFiles.setValue(lFiles.join(CStrings::s_sNewLine));
    xNode << xFiles;

    return xNode;
}

//-------------------------------------------------------------------------------------------------

bool CCommit::toFile(const QString& sFileName) const
{
    toNode().save(sFileName);
    return true;
}

//-------------------------------------------------------------------------------------------------

void CCommit::clearParents()
{
    m_lParents.clear();
}

//-------------------------------------------------------------------------------------------------

void CCommit::addParent(const QString& sParentId)
{
    m_lParents << sParentId;
}

//-------------------------------------------------------------------------------------------------

bool CCommit::addFile(CDatabase* pDatabase, const CFileEntry& tFile, bool bForce)
{
    QString sRelativeFileName = tFile.relativeFileName();

    if (not m_mFiles.contains(sRelativeFileName) || bForce)
    {
        CFileEntry tStoredFile(tFile);

        if (tStoredFile.id().isEmpty())
            tStoredFile.setId(CUtils::idFromFileContent(pDatabase->absoluteFileName(sRelativeFileName)));

        m_mFiles[sRelativeFileName] = tStoredFile;
    }

    return true;
}

//-------------------------------------------------------------------------------------------------

bool CCommit::removeFile(const QString& sRelativeFileName)
{
    m_mFiles.remove(sRelativeFileName);
    return true;
}

//-------------------------------------------------------------------------------------------------

bool CCommit::addCommit(CDatabase* pDatabase, const CCommit* pCommitToAdd)
{
    for (QString sRelativeFileName : pCommitToAdd->m_mFiles.keys())
    {
        QString sAbsoluteFileName = pDatabase->absoluteFileName(sRelativeFileName);

        if (CUtils::fileExists(pDatabase->rootPath(), sRelativeFileName))
        {
            // This file exists in working directory
            QString sExistingId = m_mFiles.value(sRelativeFileName).id();
            QString sNewId = CUtils::idFromFileContent(sAbsoluteFileName);
            CFileAttributes tAttributes = CFileAttributes::fromLocalFile(sAbsoluteFileName);

            if (sExistingId.isEmpty() || sExistingId != sNewId)
            {
                // File object does not exist
                QString sNewObjectId = pDatabase->storeFileAsObject(sAbsoluteFileName);

                if (not sNewObjectId.isEmpty())
                {
                    m_mFiles[sRelativeFileName] = CFileEntry(sRelativeFileName, sNewObjectId, tAttributes);
                }
            }
            else
            {
                m_mFiles[sRelativeFileName] = CFileEntry(sRelativeFileName, sExistingId, tAttributes);
            }
        }
        else
        {
            // If the file does not exist locally, this is a file deletion
            // So we just remove the file from the tree
            m_mFiles.remove(sRelativeFileName);
        }
    }

    for (QString sParent : pCommitToAdd->parents())
    {
        addParent(sParent);
    }

    return true;
}

//-------------------------------------------------------------------------------------------------

QByteArray CCommit::fileContent(CDatabase* pDatabase, QString sFileName)
{
    QString sId = m_mFiles.value(sFileName).id();

    if (pDatabase->fileWithIdExists(sId))
    {
        return pDatabase->getObject(sId);
    }

    // A missing path only falls back to the working folder when allowed
    if (not m_mFiles.contains(sFileName) && not m_bLocalContentFallback)
        return QByteArray();

    // If file not stored in database, return local file content
    QString sFullName = pDatabase->composeLocalFileName(sFileName);

    return CUtils::getBinaryFileContent(sFullName);
}

//-------------------------------------------------------------------------------------------------

CCommit* CCommit::fromNode(const CXMLNode& xNode, QObject* parent, const QString& sCommitId)
{
    QFileEntryMap mFiles;
    CCommit* pCommit = new CCommit(parent);

    // Set the id
    pCommit->setId(sCommitId);

    // Read general information
    CXMLNode xInfo = xNode.getNodeByTagName(CStrings::s_sParamInfo);
    pCommit->setIsMerge(bool(xInfo.attributes()[CStrings::s_sParamIsMerge].toInt()));
    pCommit->setAuthor(xInfo.attributes()[CStrings::s_sParamAuthor]);
    pCommit->setDate(xInfo.attributes()[CStrings::s_sParamDate]);

    // Read parents
    QString sParents = xInfo.attributes()[CStrings::s_sParamParents];

    if (not sParents.isEmpty())
        pCommit->setParents(sParents.split(CStrings::s_sItemSeparator));

    // Read message
    CXMLNode xMessage = xNode.getNodeByTagName(CStrings::s_sParamMessage);
    pCommit->setMessage(xMessage.value());

    // Read user data
    CXMLNode xUser = xNode.getNodeByTagName(CStrings::s_sParamUser);
    pCommit->setUser(CUtils::dictionaryFromNode(xUser));

    // Read files
    CXMLNode xFiles = xNode.getNodeByTagName(CStrings::s_sParamFiles);
    QStringList sLines = xFiles.value().split(CStrings::s_sNewLine);

    for (const QString& sLine : sLines)
    {
        CFileEntry tFile = CFileEntry::fromString(sLine);

        if (not tFile.relativeFileName().isEmpty())
            mFiles[tFile.relativeFileName()] = tFile;
    }
    pCommit->setFiles(mFiles);

    return pCommit;
}

//-------------------------------------------------------------------------------------------------

CCommit* CCommit::fromFile(const QString& sFileName, QObject* parent, const QString& sCommitId)
{
    return fromNode(CXMLNode::load(sFileName), parent, sCommitId);
}

//-------------------------------------------------------------------------------------------------

CCommit* CCommit::fromId(CDatabase* pDatabase, const QString& sCommitId, QObject* parent)
{
    QString sCommitFileName = pDatabase->composeCommitFileName(sCommitId);
    return fromFile(sCommitFileName, parent, sCommitId);
}

//-------------------------------------------------------------------------------------------------

QList<CCommit*> CCommit::fromIdList(CDatabase* pDatabase, const QStringList& sCommitIdList, QObject* parent)
{
    QList<CCommit*> lCommits;

    for (QString sCommitId : sCommitIdList)
    {
        lCommits << fromId(pDatabase, sCommitId, parent);
    }

    return lCommits;
}

//-------------------------------------------------------------------------------------------------

} // namespace Aze
