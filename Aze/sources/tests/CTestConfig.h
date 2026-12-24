
#pragma once

// Application
#include "CTestFixture.h"

//-------------------------------------------------------------------------------------------------

//! Tests global configuration, default author, default branch and aliases.
class CTestConfig : public CTestFixture
{
    Q_OBJECT

public:

    explicit CTestConfig(const QString& sArgument0);

private slots:

    //! Tests setting, reading, listing, unsetting and validating global keys
    void testConfigValues();

    //! Tests default commit author from configuration and explicit override
    void testDefaultAuthor();

    //! Tests default branch name when initializing a repository
    void testDefaultBranch();

    //! Tests alias expansion, chaining and recursion detection
    void testAliases();

    //! Tests that configuration is global and never stored inside a repository
    void testGlobalScope();
};

//-------------------------------------------------------------------------------------------------
