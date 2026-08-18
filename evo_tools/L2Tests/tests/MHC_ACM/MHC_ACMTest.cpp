/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * MHC_ACM L2 component test shared fixture implementation.
 *
 * This file provides the MultiMock constructor/destructor and the
 * MHC_ACMComponentTest fixture SetUp/TearDown implementations that are
 * shared across all per-source-file test suites:
 *
 *   downloadmanagerTest.cpp  — tests for downloadmanager.c
 *   appcatalogTest.cpp       — tests for appcatalog.c
 *   parsepaitTest.cpp        — tests for parsepait.c
 *   acmpaitdataTest.cpp      — tests for acmpaitdata.c
 *
 * No TEST_F definitions belong in this file.  Each source file under test
 * has its own dedicated *Test.cpp file
 * (see policy 1.3.4 in l2-writer-agent.md).
 */

#include "MHC_ACMTest.h"
#include <cstring>
#include <cstdlib>

using namespace testing;

/* ============================================================ */
/* MultiMock implementation                                      */
/* ============================================================ */

MHC_ACMMultiMock::MHC_ACMMultiMock()
    : Core_4_0CommonMock(), core_4_0Client_cfgMock(), cmcf_evolutionMock(),
      iEngineCommonMock(), AppEngineCommonMock(), AppManagerCommonMock() {}

MHC_ACMMultiMock::~MHC_ACMMultiMock() {}

/* ============================================================ */
/* Fixture implementation                                        */
/* ============================================================ */

Core_4_0CommonMock& MHC_ACMComponentTest::GetCoreMock()
{
    return GetInstance<MHC_ACMMultiMock>();
}

void MHC_ACMComponentTest::SetUp()
{
    iEngineIxmlMock_Reset();
}

void MHC_ACMComponentTest::TearDown()
{
    iEngineIxmlMock_Reset();
}

