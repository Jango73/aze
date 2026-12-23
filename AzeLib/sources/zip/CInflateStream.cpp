
// Qt
#include <QByteArray>

// Application
#include "CInflateStream.h"

namespace Aze {

//-------------------------------------------------------------------------------------------------

CInflateStream::CBitReader::CBitReader(const char* pData, int iSize)
    : m_pData(pData)
    , m_iSize(iSize)
    , m_iBytePos(0)
    , m_iBitBuffer(0)
    , m_iBitCount(0)
    , m_bError(false)
{
}

//-------------------------------------------------------------------------------------------------

quint32 CInflateStream::CBitReader::readBits(int iCount)
{
    if (iCount == 0)
        return 0;

    while (m_iBitCount < iCount)
    {
        if (m_iBytePos >= m_iSize)
        {
            m_bError = true;
            return 0;
        }

        m_iBitBuffer |= static_cast<quint32>(static_cast<unsigned char>(m_pData[m_iBytePos])) << m_iBitCount;
        ++m_iBytePos;
        m_iBitCount += 8;
    }

    quint32 iValue = m_iBitBuffer & ((1u << iCount) - 1u);
    m_iBitBuffer >>= iCount;
    m_iBitCount -= iCount;
    return iValue;
}

//-------------------------------------------------------------------------------------------------

void CInflateStream::CBitReader::alignToByte()
{
    int iRemainder = m_iBitCount % 8;
    if (iRemainder > 0)
    {
        m_iBitBuffer >>= iRemainder;
        m_iBitCount -= iRemainder;
    }
}

/************************************************************************/

/*!
    Returns the Adler-32 checksum of \a baData. \br
*/
quint32 CInflateStream::adler32(const QByteArray& baData)
{
    quint32 iA = 1;
    quint32 iB = 0;

    for (char cByte : baData)
    {
        iA = (iA + static_cast<unsigned char>(cByte)) % 65521u;
        iB = (iB + iA) % 65521u;
    }

    return (iB << 16) | iA;
}

//-------------------------------------------------------------------------------------------------

/*!
    Builds a canonical Huffman decoding table from \a lLengths. \br
*/
bool CInflateStream::buildHuffmanTable(const QVector<int>& lLengths, int iMaxBits, DEFLATE_HUFFMAN_TABLE& tTable)
{
    tTable.counts.fill(0, iMaxBits + 1);
    tTable.offsets.fill(0, iMaxBits + 1);
    tTable.symbols.clear();
    tTable.canonicalCodes.fill(0, iMaxBits + 1);

    for (int iSymbol = 0; iSymbol < lLengths.size(); ++iSymbol)
    {
        int iLength = lLengths[iSymbol];
        if (iLength < 0 || iLength > iMaxBits)
            return false;
        if (iLength > 0)
            ++tTable.counts[iLength];
    }

    int iOffset = 0;
    for (int iBits = 1; iBits <= iMaxBits; ++iBits)
    {
        tTable.offsets[iBits] = static_cast<quint16>(iOffset);
        iOffset += tTable.counts[iBits];
    }

    tTable.symbols.fill(0, iOffset);
    QVector<quint16> tNextOffsets = tTable.offsets;

    for (int iSymbol = 0; iSymbol < lLengths.size(); ++iSymbol)
    {
        int iLength = lLengths[iSymbol];
        if (iLength > 0)
            tTable.symbols[tNextOffsets[iLength]++] = static_cast<quint16>(iSymbol);
    }

    quint32 iCode = 0;
    for (int iBits = 1; iBits <= iMaxBits; ++iBits)
    {
        iCode = (iCode + tTable.counts[iBits - 1]) << 1;
        tTable.canonicalCodes[iBits] = static_cast<quint16>(iCode);
    }

    return true;
}

//-------------------------------------------------------------------------------------------------

/*!
    Decodes the next symbol from \a tReader using \a tTable. \br
*/
int CInflateStream::decodeSymbol(CBitReader& tReader, const DEFLATE_HUFFMAN_TABLE& tTable)
{
    int iCode = 0;
    int iMaxBits = tTable.counts.size() - 1;

    for (int iBits = 1; iBits <= iMaxBits; ++iBits)
    {
        iCode = (iCode << 1) | static_cast<int>(tReader.readBits(1));
        if (tReader.hasError())
            return -1;

        int iIndex = iCode - tTable.canonicalCodes[iBits];
        if (iIndex >= 0 && iIndex < tTable.counts[iBits])
            return tTable.symbols[tTable.offsets[iBits] + iIndex];
    }

    return -1;
}

//-------------------------------------------------------------------------------------------------

/*!
    Builds the fixed Huffman tables defined by RFC 1951. \br
*/
bool CInflateStream::buildFixedTables(DEFLATE_HUFFMAN_TABLE& tLiterals, DEFLATE_HUFFMAN_TABLE& tDistances)
{
    QVector<int> lLiteralLengths(288);
    for (int i = 0; i < 288; ++i)
    {
        if (i < 144) lLiteralLengths[i] = 8;
        else if (i < 256) lLiteralLengths[i] = 9;
        else if (i < 280) lLiteralLengths[i] = 7;
        else lLiteralLengths[i] = 8;
    }

    QVector<int> lDistanceLengths(32, 5);

    return buildHuffmanTable(lLiteralLengths, 15, tLiterals)
            && buildHuffmanTable(lDistanceLengths, 15, tDistances);
}

//-------------------------------------------------------------------------------------------------

/*!
    Reads dynamic Huffman code lengths from \a tReader and builds both tables. \br
*/
bool CInflateStream::buildDynamicTables(CBitReader& tReader, DEFLATE_HUFFMAN_TABLE& tLiterals, DEFLATE_HUFFMAN_TABLE& tDistances)
{
    static const int lCodeLengthOrder[19] = {
        16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15
    };
    int iLiteralCount = static_cast<int>(tReader.readBits(5)) + 257;
    int iDistanceCount = static_cast<int>(tReader.readBits(5)) + 1;
    int iCodeLengthCount = static_cast<int>(tReader.readBits(4)) + 4;

    if (tReader.hasError() || iLiteralCount > 286 || iDistanceCount > 30)
        return false;

    QVector<int> lCodeLengths(19, 0);
    for (int i = 0; i < iCodeLengthCount; ++i)
        lCodeLengths[lCodeLengthOrder[i]] = static_cast<int>(tReader.readBits(3));

    DEFLATE_HUFFMAN_TABLE tCodeLengths;
    if (tReader.hasError() || not buildHuffmanTable(lCodeLengths, 7, tCodeLengths))
        return false;

    QVector<int> lCombinedLengths;
    lCombinedLengths.reserve(iLiteralCount + iDistanceCount);

    while (lCombinedLengths.size() < iLiteralCount + iDistanceCount)
    {
        int iSymbol = decodeSymbol(tReader, tCodeLengths);
        if (iSymbol < 0)
            return false;

        if (iSymbol < 16)
        {
            lCombinedLengths << iSymbol;
        }
        else if (iSymbol == 16)
        {
            if (lCombinedLengths.isEmpty())
                return false;
            int iRepeat = 3 + static_cast<int>(tReader.readBits(2));
            int iPrevious = lCombinedLengths.last();
            for (int i = 0; i < iRepeat; ++i)
                lCombinedLengths << iPrevious;
        }
        else if (iSymbol == 17)
        {
            int iRepeat = 3 + static_cast<int>(tReader.readBits(3));
            for (int i = 0; i < iRepeat; ++i)
                lCombinedLengths << 0;
        }
        else if (iSymbol == 18)
        {
            int iRepeat = 11 + static_cast<int>(tReader.readBits(7));
            for (int i = 0; i < iRepeat; ++i)
                lCombinedLengths << 0;
        }
        else
        {
            return false;
        }

        if (tReader.hasError() || lCombinedLengths.size() > iLiteralCount + iDistanceCount)
            return false;
    }

    QVector<int> lLiteralLengths = lCombinedLengths.mid(0, iLiteralCount);
    QVector<int> lDistanceLengths = lCombinedLengths.mid(iLiteralCount, iDistanceCount);

    return buildHuffmanTable(lLiteralLengths, 15, tLiterals)
            && buildHuffmanTable(lDistanceLengths, 15, tDistances);
}

//-------------------------------------------------------------------------------------------------

/*!
    Decodes a raw DEFLATE stream from \a tReader into \a baOutput. \br
*/
bool CInflateStream::inflateRaw(CBitReader& tReader, QByteArray& baOutput)
{
    static const int lLengthBase[29] = {
        3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31,
        35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258
    };
    static const int lLengthExtra[29] = {
        0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2,
        3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0
    };
    static const int lDistanceBase[30] = {
        1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193,
        257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145,
        8193, 12289, 16385, 24577
    };
    static const int lDistanceExtra[30] = {
        0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6,
        7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13
    };

    bool bFinal = false;

    while (not bFinal)
    {
        bFinal = (tReader.readBits(1) != 0);
        int iBlockType = static_cast<int>(tReader.readBits(2));
        if (tReader.hasError())
            return false;

        if (iBlockType == 0)
        {
            tReader.alignToByte();
            quint32 iLength = tReader.readBits(16);
            quint32 iComplement = tReader.readBits(16);
            if (tReader.hasError() || ((iLength ^ 0xFFFFu) != iComplement))
                return false;

            for (quint32 i = 0; i < iLength; ++i)
            {
                quint32 iByte = tReader.readBits(8);
                if (tReader.hasError())
                    return false;
                baOutput.append(static_cast<char>(iByte));
            }
            continue;
        }

        DEFLATE_HUFFMAN_TABLE tLiterals;
        DEFLATE_HUFFMAN_TABLE tDistances;

        if (iBlockType == 1)
        {
            if (not buildFixedTables(tLiterals, tDistances))
                return false;
        }
        else if (iBlockType == 2)
        {
            if (not buildDynamicTables(tReader, tLiterals, tDistances))
                return false;
        }
        else
        {
            return false;
        }

        bool bBlockDone = false;
        while (not bBlockDone)
        {
            int iSymbol = decodeSymbol(tReader, tLiterals);
            if (iSymbol < 0)
                return false;

            if (iSymbol < 256)
            {
                baOutput.append(static_cast<char>(iSymbol));
            }
            else if (iSymbol == 256)
            {
                bBlockDone = true;
            }
            else
            {
                int iLengthIndex = iSymbol - 257;
                if (iLengthIndex < 0 || iLengthIndex >= 29)
                    return false;

                int iLength = lLengthBase[iLengthIndex] + static_cast<int>(tReader.readBits(lLengthExtra[iLengthIndex]));
                int iDistanceSymbol = decodeSymbol(tReader, tDistances);
                if (iDistanceSymbol < 0 || iDistanceSymbol >= 30)
                    return false;

                int iDistance = lDistanceBase[iDistanceSymbol] + static_cast<int>(tReader.readBits(lDistanceExtra[iDistanceSymbol]));
                if (tReader.hasError() || iDistance <= 0 || iDistance > baOutput.size())
                    return false;

                for (int i = 0; i < iLength; ++i)
                    baOutput.append(baOutput.at(baOutput.size() - iDistance));
            }
        }
    }

    return true;
}

//-------------------------------------------------------------------------------------------------

/*!
    Inflates \a baInput into \a baOutput. \br
*/
bool CInflateStream::inflate(const QByteArray& baInput, QByteArray& baOutput, bool bZlibWrapper)
{
    return inflate(baInput.constData(), baInput.size(), baOutput, bZlibWrapper);
}

//-------------------------------------------------------------------------------------------------

/*!
    Inflates \a iSize bytes at \a pData into \a baOutput. \br
*/
bool CInflateStream::inflate(const char* pData, int iSize, QByteArray& baOutput, bool bZlibWrapper)
{
    baOutput.clear();
    const QByteArray baInput = QByteArray::fromRawData(pData, iSize);
    int iStartByte = 0;

    if (bZlibWrapper)
    {
        if (baInput.size() < 6)
            return false;

        quint8 iCmf = static_cast<unsigned char>(baInput[0]);
        quint8 iFlg = static_cast<unsigned char>(baInput[1]);
        if ((iCmf & 0x0Fu) != 8 || (((iCmf << 8) | iFlg) % 31) != 0 || (iFlg & 0x20) != 0)
            return false;
        iStartByte = 2;
    }

    CBitReader tReader(pData + iStartByte, iSize - iStartByte);
    if (not inflateRaw(tReader, baOutput) || tReader.hasError())
        return false;

    if (bZlibWrapper)
    {
        if ((tReader.position() + iStartByte + 4) > iSize)
            return false;

        quint32 iExpectedAdler = 0;
        for (int i = 0; i < 4; ++i)
            iExpectedAdler = (iExpectedAdler << 8) | static_cast<unsigned char>(pData[tReader.position() + iStartByte + i]);

        if (iExpectedAdler != adler32(baOutput))
            return false;
    }

    return true;
}

//-------------------------------------------------------------------------------------------------

}
