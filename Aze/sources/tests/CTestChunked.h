
#pragma once

// Application
#include "CTestFixture.h"

//-------------------------------------------------------------------------------------------------

class CTestChunked : public CTestFixture
{
    Q_OBJECT

public:

    explicit CTestChunked(const QString& sArgument0);

private slots:

    void testPushPullCloneLargeObject();
    void testChunkRejection();

private:

    QByteArray largeContent(int iBytes) const;
};

//-------------------------------------------------------------------------------------------------
