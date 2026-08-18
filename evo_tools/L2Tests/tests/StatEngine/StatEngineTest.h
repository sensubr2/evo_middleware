/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * Component Under Test: engine/StatEngine/code/seservices/src/seinit.c,
 *                       engine/StatEngine/code/seservices/src/sedbm.c,
 *                       engine/StatEngine/code/seservices/src/sequery.c
 * Functions Under Test: SEINIT_AddClient, SEINIT_RemoveClient,
 *                       SEINIT_NotifyClient, SEQUERYAPI_GetList,
 *                       SEDBM_GetList (GetListTypeMostWatchedChannels,
 *                       GetListTypeRecentWatchedChannels)
 *
 * L2 Framework:
 *   All StatEngine source files are compiled directly (secore.c,
 *   sepersistentstore.c, sehpquery.c, senvramservices.c, seffsservices.c,
 *   setimer.c, sefeeder.c, seinit.c, sedbm.c, sequery.c, seconfig.c,
 *   seutil.c, feed.c). External dependencies are provided through the
 *   GMock framework:
 *     - Core_4_0CommonMock : APIRequestNVRAM, APIReadNVRAM, APIWriteNVRAM,
 *                            APIFFS_Open, APIFFS_Close, APIFFS_Read,
 *                            APIFFS_Write, APISetTimerCallback,
 *                            APIClearTimerCallback, APIMalloc, APIFree,
 *                            APIGetNVRAMSize, OSQEasyPost, OSGetTaskID
 *     - ucos_wrapCommonMock: OSAddTask, OSSemCreate, OSSemPend, OSSemPost,
 *                            OSTimeGet, OSQCreate, OSQPend, OSSyncResponse,
 *                            OSFreeMsgBuffer, task_sync_sem
 *   The StatEngineCommonMock is NOT used — StatEngine is the component under test.
 */

#ifndef STATENGINE_TEST_H
#define STATENGINE_TEST_H

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include "core_4_0CommonMock.h"
#include "ucos_wrapCommonMock.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"
#include "apitype.h"
#include "setypes.h"
#include "seinit.h"
#include "sequery.h"
#include "sedbm.h"
#include "seconfig.h"
#include "hp.h"
#include "config.h"

#ifdef __cplusplus
}
#endif

/*
 * StatEngineMultiMock — inherits all required external-dependency mocks.
 * StatEngine source files are compiled directly from src.mk.
 * StatEngineCommonMock is NOT included — StatEngine is the component under test.
 */
class StatEngineMultiMock : public Core_4_0CommonMock,
                             public ucos_wrapCommonMock
{
public:
    StatEngineMultiMock();
    virtual ~StatEngineMultiMock();
};

/*
 * Test fixture for StatEngine component.
 * All StatEngine source files are compiled as real code.
 * External API and OS functions are mocked via StatEngineMultiMock.
 * SetUp calls SEINIT_InitSe() to reset module state (client list, config,
 * timer) before every test; NVRAM initialisation failures are expected and
 * handled gracefully.
 */
class StatEngineComponentTest : public EvoBaseFixture<StatEngineMultiMock>
{
public:
    void SetUp() override;
    void TearDown() override;

protected:
    Core_4_0CommonMock& GetCoreMock();
    ucos_wrapCommonMock& GetOSMock();
};

#endif /* STATENGINE_TEST_H */
