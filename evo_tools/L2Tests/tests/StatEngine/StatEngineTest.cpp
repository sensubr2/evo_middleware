/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * StatEngine L2 component test implementation.
 * MultiMock, fixture, and test cases for the StatEngine
 * component. Functions under test: SEINIT_AddClient, SEINIT_RemoveClient,
 * SEINIT_NotifyClient (seinit.c).
 */

#include "StatEngineTest.h"
#include <cstring>

using namespace testing;

/* ============================================================ */
/* MultiMock implementation                                      */
/* ============================================================ */

StatEngineMultiMock::StatEngineMultiMock()
    : Core_4_0CommonMock(), ucos_wrapCommonMock() {}

StatEngineMultiMock::~StatEngineMultiMock() {}

/* ============================================================ */
/* Fixture implementation                                        */
/* ============================================================ */

Core_4_0CommonMock& StatEngineComponentTest::GetCoreMock()
{
    return GetInstance<StatEngineMultiMock>();
}

ucos_wrapCommonMock& StatEngineComponentTest::GetOSMock()
{
    return GetInstance<StatEngineMultiMock>();
}

void StatEngineComponentTest::SetUp()
{
    /*
     * SEINIT_InitSe resets internal state (client list, config, timer).
     * It may call APIRequestNVRAM via SENVRAMOpen and APIFFS_Open via
     * IsFileAvailableOnFFS (FFS path).  Allow any number of such calls
     * so that NVRAM initialisation fails gracefully and the module
     * initialises cleanly for each test.
     */
    EXPECT_CALL(GetCoreMock(), APIRequestNVRAM(_, _))
        .Times(AnyNumber())
        .WillRepeatedly(Return(ERROR));
    EXPECT_CALL(GetCoreMock(), APIFFS_Open(_, _, _, _, _, _))
        .Times(AnyNumber())
        .WillRepeatedly(Return(FFS_ERR_PARAMETER));

    SEINIT_InitSe();
}

void StatEngineComponentTest::TearDown()
{
}

/* ============================================================ */
/* Test cases                                                    */
/* ============================================================ */

/**
 * @Test Case Number: 1
 * @brief SEINIT_AddClient with NULL client_params returns SESTATUS_ERROR.
 * @details The function performs a NULL-guard check on client_params before
 *          accessing any list slot.  No client is registered.
 * @param[in]  client_params = NULL, handle = valid pointer
 * @return SESTATUS_ERROR
 */
TEST_F(StatEngineComponentTest,
       SEINIT_AddClient_NullClientParamsTestNegative)
{
    SE_CLIENT_HANDLE handle = NULL;

    SESTATUS ret = SEINIT_AddClient(NULL, &handle);

    EXPECT_EQ(ret, SESTATUS_ERROR);
}

/**
 * @Test Case Number: 2
 * @brief SEINIT_AddClient with NULL handle returns SESTATUS_ERROR.
 * @details The function performs a NULL-guard check on handle before
 *          accessing any list slot.  No client is registered.
 * @param[in]  client_params = valid params, handle = NULL
 * @return SESTATUS_ERROR
 */
TEST_F(StatEngineComponentTest,
       SEINIT_AddClient_NullHandleTestNegative)
{
    SE_CLIENT_PARAMS params;
    memset(&params, 0, sizeof(params));
    params.callback = [](SE_CLIENT_HANDLE, SEULONG, void *) {};

    SESTATUS ret = SEINIT_AddClient(&params, NULL);

    EXPECT_EQ(ret, SESTATUS_ERROR);
}

/**
 * @Test Case Number: 3
 * @brief SEINIT_AddClient with valid params registers the client and
 *        returns SESTATUS_OK.
 * @details A non-NULL callback and name are provided.  The function finds
 *          the first free slot (index 1), stores the callback, and writes
 *          the slot index into *handle.
 * @param[in]  client_params = {name="TestClient", callback=non-NULL}
 * @return SESTATUS_OK; *handle set to a valid client index
 */
TEST_F(StatEngineComponentTest,
       SEINIT_AddClient_ValidParamsTestPositive)
{
    SE_CLIENT_PARAMS params;
    SE_CLIENT_HANDLE handle = NULL;
    memset(&params, 0, sizeof(params));
    strncpy((char *)params.name, "TestClient", MAX_CLIENT_NAME_LENGTH - 1);
    params.callback = [](SE_CLIENT_HANDLE, SEULONG, void *) {};

    SESTATUS ret = SEINIT_AddClient(&params, &handle);

    EXPECT_EQ(ret, SESTATUS_OK);
    EXPECT_NE(handle, (SE_CLIENT_HANDLE)NULL);
    EXPECT_EQ((uintptr_t)handle, (uintptr_t)1U);
}

/**
 * @Test Case Number: 4
 * @brief SEINIT_RemoveClient with a valid handle (obtained after
 *        AddClient) returns SESTATUS_OK and clears the slot.
 * @details First registers a client to obtain a valid handle, then removes
 *          it.  Both operations must succeed.
 * @param[in]  handle obtained from a successful SEINIT_AddClient
 * @return SESTATUS_OK
 */
TEST_F(StatEngineComponentTest,
       SEINIT_RemoveClient_ValidHandleTestPositive)
{
    SE_CLIENT_PARAMS params;
    SE_CLIENT_HANDLE handle = NULL;
    memset(&params, 0, sizeof(params));
    strncpy((char *)params.name, "RemoveClient", MAX_CLIENT_NAME_LENGTH - 1);
    params.callback = [](SE_CLIENT_HANDLE, SEULONG, void *) {};

    SESTATUS add_ret = SEINIT_AddClient(&params, &handle);
    EXPECT_EQ(add_ret, SESTATUS_OK);

    SESTATUS ret = SEINIT_RemoveClient(handle);

    EXPECT_EQ(ret, SESTATUS_OK);
}

/**
 * @Test Case Number: 5
 * @brief SEINIT_RemoveClient with a handle index >= SE_MAX_NUM_CLIENT
 *        returns SESTATUS_ERROR.
 * @details The function casts the handle to SEUSHORT and checks that it
 *          is less than SE_MAX_NUM_CLIENT (5).  An out-of-range value must
 *          be rejected.
 * @param[in]  handle = (SE_CLIENT_HANDLE)(uintptr_t)SE_MAX_NUM_CLIENT
 * @return SESTATUS_ERROR
 */
TEST_F(StatEngineComponentTest,
       SEINIT_RemoveClient_InvalidHandleTestNegative)
{
    SE_CLIENT_HANDLE invalid_handle = (SE_CLIENT_HANDLE)(uintptr_t)SE_MAX_NUM_CLIENT;

    SESTATUS ret = SEINIT_RemoveClient(invalid_handle);

    EXPECT_EQ(ret, SESTATUS_ERROR);
}

/**
 * @Test Case Number: 6
 * @brief SEINIT_NotifyClient with event == 0 returns SESTATUS_ERROR.
 * @details Zero is treated as an invalid event value; the function must
 *          reject it immediately without iterating the client list.
 * @param[in]  handle = NULL, event = 0, payload = NULL
 * @return SESTATUS_ERROR
 */
TEST_F(StatEngineComponentTest,
       SEINIT_NotifyClient_ZeroEventTestNegative)
{
    SESTATUS ret = SEINIT_NotifyClient(NULL, 0, NULL);

    EXPECT_EQ(ret, SESTATUS_ERROR);
}

/**
 * @Test Case Number: 7
 * @brief SEINIT_NotifyClient with a non-zero event and no registered
 *        callbacks returns SESTATUS_OK.
 * @details After SEINIT_InitSe the client list is empty (all callbacks
 *          NULL).  Notifying with a valid event iterates the list, finds
 *          no non-NULL callbacks, and returns SESTATUS_OK.
 * @param[in]  handle = NULL, event = 1, payload = NULL
 * @return SESTATUS_OK
 */
TEST_F(StatEngineComponentTest,
       SEINIT_NotifyClient_ValidEventNoCallbacksTestPositive)
{
    SESTATUS ret = SEINIT_NotifyClient(NULL, 1U, NULL);

    EXPECT_EQ(ret, SESTATUS_OK);
}
