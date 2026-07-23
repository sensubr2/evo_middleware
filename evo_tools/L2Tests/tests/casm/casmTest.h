/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * Component Under Test: security/casm/core/code/init.c
 * Functions Under Test: CA_Initialise, CASM_TimeAvailable
 *
 * L2 Framework:
 *   All mandatory casm core/code and app/code source files are compiled
 *   directly. External dependencies are provided through the GMock framework:
 *     - Core_4_0CommonMock : OSQEasyPost, OSGetTaskID
 *     - ucos_wrapCommonMock: OSSemCreate, OSSemPend, OSSemPost, OSAddTask
 *   Non-mockable linker dependencies (verifier API callbacks, NVRAM HDI)
 *   are provided as minimal C stubs in casmTest.cpp.
 *   The casmCommonMock is NOT used — casm is the component under test.
 */

#ifndef CASM_TEST_H
#define CASM_TEST_H

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include "core_4_0CommonMock.h"
#include "ucos_wrapCommonMock.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"
#include "ucos.h"
#include "apicagen.h"
#include "_n3t008.h"
#include "ca_core.h"
#include "gca_int.h"
#include "n3t044.h"
#include "n3t009.h"
#include "dverkcm.h"

/* Functions under test — declared in security/casm/core/code/init.c */
int CA_Initialise(ULONG core_version, ULONG *ca_version);
void CASM_TimeAvailable(const NDS_TIME *nds_time);

#ifdef __cplusplus
}
#endif

/*
 * MultiMock — inherits all required external-dependency mocks.
 * Follows the StorageUtilMultiMock / MHC_ACMMultiMock pattern.
 * casmCommonMock is NOT included — casm source files are compiled directly.
 */
class CasmMultiMock : public Core_4_0CommonMock,
                      public ucos_wrapCommonMock
{
public:
    CasmMultiMock();
    virtual ~CasmMultiMock();
};

/* ============================================================ */
/* Test fixture for casm component.
 * All mandatory casm source files are compiled as real code.
 * External CORE_ API and OS functions are mocked via MultiMock.
 * SetUp installs WillRepeatedly defaults so semaphore-guarded code works.
 */
class CasmComponentTest : public EvoBaseFixture<CasmMultiMock>
{
public:
    void SetUp() override;
    void TearDown() override;

protected:
    /*
     * Get the Core API mock for setting up expectations.
     */
    Core_4_0CommonMock& GetCoreMock();

    /*
     * Get the OS mock for setting up expectations.
     */
    ucos_wrapCommonMock& GetOSMock();
};

#endif /* CASM_TEST_H */
