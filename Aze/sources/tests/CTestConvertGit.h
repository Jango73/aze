#pragma once

// Application
#include "CTestFixture.h"

//-------------------------------------------------------------------------------------------------

class CTestConvertGit : public CTestFixture
{
    Q_OBJECT

public:

    CTestConvertGit(const QString& sArgument0);

    //-------------------------------------------------------------------------------------------------
    // Test methods
    //-------------------------------------------------------------------------------------------------

private slots:

    void testConvertBasicRepository();
    void testConvertPackedRepository();
    void testConvertFromToPaths();
    void testConvertSameFromAndToDeletesGit();
    void testConvertFromOnlyDeletesGit();
    void testConvertToOnlyKeepsGit();

private:

    void createGitRepository(const QString& sFolder);
};
