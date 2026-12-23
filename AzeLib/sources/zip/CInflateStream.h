
#pragma once

// Global
#include "../Aze_global.h"

// Qt
#include <QByteArray>
#include <QVector>

//-------------------------------------------------------------------------------------------------

namespace Aze {

class AZE_SHARED_EXPORT CInflateStream
{
public:

    //! Inflates \a baInput into \a baOutput. When \a bZlibWrapper is true,
    //! expects a zlib header and validates the Adler-32 trailer.
    static bool inflate(const QByteArray& baInput, QByteArray& baOutput, bool bZlibWrapper = true);

    //! Inflates \a iSize bytes at \a pData into \a baOutput
    static bool inflate(const char* pData, int iSize, QByteArray& baOutput, bool bZlibWrapper = true);

    //! Returns the Adler-32 checksum of \a baData
    static quint32 adler32(const QByteArray& baData);

private:

    struct DEFLATE_HUFFMAN_TABLE
    {
        QVector<quint16> counts;
        QVector<quint16> offsets;
        QVector<quint16> symbols;
        QVector<quint16> canonicalCodes;
    };

    class CBitReader
    {
    public:
        CBitReader(const char* pData, int iSize);
        quint32 readBits(int iCount);
        bool hasError() const { return m_bError; }
        int position() const { return m_iBytePos; }
        void alignToByte();
    private:
        const char* m_pData;
        int m_iSize;
        int m_iBytePos;
        quint32 m_iBitBuffer;
        int m_iBitCount;
        bool m_bError;
    };

    static bool buildHuffmanTable(const QVector<int>& lLengths, int iMaxBits, DEFLATE_HUFFMAN_TABLE& tTable);
    static int decodeSymbol(CBitReader& tReader, const DEFLATE_HUFFMAN_TABLE& tTable);
    static bool buildFixedTables(DEFLATE_HUFFMAN_TABLE& tLiterals, DEFLATE_HUFFMAN_TABLE& tDistances);
    static bool buildDynamicTables(CBitReader& tReader, DEFLATE_HUFFMAN_TABLE& tLiterals, DEFLATE_HUFFMAN_TABLE& tDistances);
    static bool inflateRaw(CBitReader& tReader, QByteArray& baOutput);
};

}
