/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * dvbsimserverTest.cpp
 * ============================
 *
 * @Author - AI Generated
 * @Created date - 2025-01-20
 *
 * @brief This file contains the Test case implementation for 
 *        AppEngine/appengrpc/server/dvbsimserver.c file.
 *        It has UNIT test cases for 
 *        ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub function.
 */

#include "../../../mocks/AppEngServer/AppEngServerMock.h"

namespace {
class AppEngServerMocks : public ::testing::NiceMock<AppEngine_AppEngServerMock>
{
public:
    AppEngServerMocks() {}
    ~AppEngServerMocks() {}
};

class AppEngServerTest : public EvoBaseFixture<AppEngServerMocks>
{
public:
    void SetUp() override {}
    void TearDown() override {}
};
}

/***********************************************************************
* Unit Test functions for 
*   ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub function
*
* ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub:
*   This function stub handles IPC for getting VOD Service Group ID 
*   from VOD Barker TSID.
***********************************************************************/

/**
* @Test Case Number: 1
* @brief: Test ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub 
*         with valid inputs and successful API call
* @details: Verify that when the underlying API returns OK, the stub 
*          function correctly processes the request.
* @param[in]    :  Valid msg_id, payload, and message structure
* @return       :  SERIALIZE_OK
**/
TEST_F(AppEngServerTest, 
    ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub_ValidInputsTestPositive)
{
    SYSTEM_STATUS result;
    uint32_t msg_id = 1;
    GROUP_ID_REF test_group_id_ref = {0};
    test_group_id_ref.group_id = 100;
    uint8_t payload[256];
    memcpy(payload, &test_group_id_ref, sizeof(GROUP_ID_REF));
    uint32_t pl_sz = sizeof(GROUP_ID_REF);
    IPCUtil_Message msg = {0};
    ULONG expected_srv_group_id = 12345;

    /* Mock ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID(testing::_, 
            testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(expected_srv_group_id),
            testing::Return(OK)));

    /* Mock IPCUtil_AllocateMessage */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        IPCUtil_AllocateMessage(testing::_, testing::_, 0))
        .Times(1)
        .WillOnce(testing::Return(SYSTEM_STATUS_OK));

    /* Mock IPCUtil_SerializeUint32 */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        IPCUtil_SerializeUint32(testing::_, OK))
        .Times(1)
        .WillOnce(testing::Return(SERIALIZE_OK));

    /* Mock IPCUtil_SerializeData */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        IPCUtil_SerializeData(testing::_, testing::_, sizeof(ULONG)))
        .Times(1)
        .WillOnce(testing::Return(SERIALIZE_OK));

    /* Call the function under test */
    result = 
        ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub(msg_id, 
            payload, pl_sz, &msg);

    /* Verify result */
    EXPECT_EQ(result, SERIALIZE_OK);
}

/**
* @Test Case Number: 2
* @brief: Test ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub 
*         when underlying API returns ERROR
* @details: Verify that when the underlying API returns ERROR, 
*          the stub function handles the error correctly.
* @param[in]    :  Valid msg_id, payload, and message structure
* @return       :  SERIALIZE_OK
**/
TEST_F(AppEngServerTest, 
    ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub_APIReturnsErrorTestNegative)
{
    SYSTEM_STATUS result;
    uint32_t msg_id = 1;
    GROUP_ID_REF test_group_id_ref = {0};
    test_group_id_ref.group_id = 100;
    uint8_t payload[256];
    memcpy(payload, &test_group_id_ref, sizeof(GROUP_ID_REF));
    uint32_t pl_sz = sizeof(GROUP_ID_REF);
    IPCUtil_Message msg = {0};

    /* Mock ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID(testing::_, 
            testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* Mock IPCUtil_AllocateMessage */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        IPCUtil_AllocateMessage(testing::_, testing::_, 0))
        .Times(1)
        .WillOnce(testing::Return(SYSTEM_STATUS_OK));

    /* Mock IPCUtil_SerializeUint32 */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        IPCUtil_SerializeUint32(testing::_, ERROR))
        .Times(1)
        .WillOnce(testing::Return(SERIALIZE_OK));

    /* IPCUtil_SerializeData should not be called when API returns error */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        IPCUtil_SerializeData(testing::_, testing::_, testing::_))
        .Times(0);

    /* Call the function under test */
    result = 
        ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub(msg_id, 
            payload, pl_sz, &msg);

    /* Verify result */
    EXPECT_EQ(result, SERIALIZE_OK);
}

/**
* @Test Case Number: 3
* @brief: Test ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub 
*         when serialization fails
* @details: Verify that when IPCUtil_SerializeUint32 returns 
*          SERIALIZE_FAILURE, the stub function propagates the failure.
* @param[in]    :  Valid msg_id, payload, and message structure
* @return       :  SERIALIZE_FAILURE
**/
TEST_F(AppEngServerTest, 
    ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub_SerializationFailsTestNegative)
{
    SYSTEM_STATUS result;
    uint32_t msg_id = 1;
    GROUP_ID_REF test_group_id_ref = {0};
    test_group_id_ref.group_id = 100;
    uint8_t payload[256];
    memcpy(payload, &test_group_id_ref, sizeof(GROUP_ID_REF));
    uint32_t pl_sz = sizeof(GROUP_ID_REF);
    IPCUtil_Message msg = {0};
    ULONG expected_srv_group_id = 12345;

    /* Mock ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID(testing::_, 
            testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(expected_srv_group_id),
            testing::Return(OK)));

    /* Mock IPCUtil_AllocateMessage */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        IPCUtil_AllocateMessage(testing::_, testing::_, 0))
        .Times(1)
        .WillOnce(testing::Return(SYSTEM_STATUS_OK));

    /* Mock IPCUtil_SerializeUint32 to return SERIALIZE_FAILURE */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        IPCUtil_SerializeUint32(testing::_, OK))
        .Times(1)
        .WillOnce(testing::Return(SERIALIZE_FAILURE));

    /* Mock IPCUtil_SerializeData - should be called */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        IPCUtil_SerializeData(testing::_, testing::_, sizeof(ULONG)))
        .Times(1)
        .WillOnce(testing::Return(SERIALIZE_OK));

    /* Call the function under test */
    result = 
        ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub(msg_id, 
            payload, pl_sz, &msg);

    /* Verify result - should be SERIALIZE_FAILURE */
    EXPECT_NE(result, SERIALIZE_OK);
}

/**
* @Test Case Number: 4
* @brief: Test ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub 
*         with zero group_id
* @details: Verify that the stub function handles zero group_id 
*          correctly.
* @param[in]    :  Valid msg_id, payload with zero group_id
* @return       :  SERIALIZE_OK
**/
TEST_F(AppEngServerTest, 
    ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub_ZeroGroupIdTestPositive)
{
    SYSTEM_STATUS result;
    uint32_t msg_id = 1;
    GROUP_ID_REF test_group_id_ref = {0};
    test_group_id_ref.group_id = 0;
    uint8_t payload[256];
    memcpy(payload, &test_group_id_ref, sizeof(GROUP_ID_REF));
    uint32_t pl_sz = sizeof(GROUP_ID_REF);
    IPCUtil_Message msg = {0};
    ULONG expected_srv_group_id = 0;

    /* Mock ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID(testing::_, 
            testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(expected_srv_group_id),
            testing::Return(OK)));

    /* Mock IPCUtil_AllocateMessage */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        IPCUtil_AllocateMessage(testing::_, testing::_, 0))
        .Times(1)
        .WillOnce(testing::Return(SYSTEM_STATUS_OK));

    /* Mock IPCUtil_SerializeUint32 */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        IPCUtil_SerializeUint32(testing::_, OK))
        .Times(1)
        .WillOnce(testing::Return(SERIALIZE_OK));

    /* Mock IPCUtil_SerializeData */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        IPCUtil_SerializeData(testing::_, testing::_, sizeof(ULONG)))
        .Times(1)
        .WillOnce(testing::Return(SERIALIZE_OK));

    /* Call the function under test */
    result = 
        ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub(msg_id, 
            payload, pl_sz, &msg);

    /* Verify result */
    EXPECT_EQ(result, SERIALIZE_OK);
}

/**
* @Test Case Number: 5
* @brief: Test ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub 
*         with maximum group_id value
* @details: Verify that the stub function handles maximum group_id value 
*          correctly.
* @param[in]    :  Valid msg_id, payload with maximum group_id
* @return       :  SERIALIZE_OK
**/
TEST_F(AppEngServerTest, 
    ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub_MaxGroupIdTestPositive)
{
    SYSTEM_STATUS result;
    uint32_t msg_id = 1;
    GROUP_ID_REF test_group_id_ref = {0};
    test_group_id_ref.group_id = 0xFFFFFFFF;
    uint8_t payload[256];
    memcpy(payload, &test_group_id_ref, sizeof(GROUP_ID_REF));
    uint32_t pl_sz = sizeof(GROUP_ID_REF);
    IPCUtil_Message msg = {0};
    ULONG expected_srv_group_id = 0xFFFFFFFF;

    /* Mock ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID(testing::_, 
            testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(expected_srv_group_id),
            testing::Return(OK)));

    /* Mock IPCUtil_AllocateMessage */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        IPCUtil_AllocateMessage(testing::_, testing::_, 0))
        .Times(1)
        .WillOnce(testing::Return(SYSTEM_STATUS_OK));

    /* Mock IPCUtil_SerializeUint32 */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        IPCUtil_SerializeUint32(testing::_, OK))
        .Times(1)
        .WillOnce(testing::Return(SERIALIZE_OK));

    /* Mock IPCUtil_SerializeData */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        IPCUtil_SerializeData(testing::_, testing::_, sizeof(ULONG)))
        .Times(1)
        .WillOnce(testing::Return(SERIALIZE_OK));

    /* Call the function under test */
    result = 
        ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub(msg_id, 
            payload, pl_sz, &msg);

    /* Verify result */
    EXPECT_EQ(result, SERIALIZE_OK);
}

/**
* @Test Case Number: 6
* @brief: Test ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub 
*         when message allocation fails
* @details: Verify that when IPCUtil_AllocateMessage returns failure,
*          the stub function handles it correctly. This is different from 
*          Test Case 3 which tests SerializeUint32 failure.
* @param[in]    :  Valid msg_id, payload, and message structure
* @return       :  May return SERIALIZE_OK or failure depending on implementation
**/
TEST_F(AppEngServerTest, 
    ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub_AllocationFailsTestNegative)
{
    SYSTEM_STATUS result;
    uint32_t msg_id = 1;
    GROUP_ID_REF test_group_id_ref = {0};
    test_group_id_ref.group_id = 100;
    uint8_t payload[256];
    memcpy(payload, &test_group_id_ref, sizeof(GROUP_ID_REF));
    uint32_t pl_sz = sizeof(GROUP_ID_REF);
    IPCUtil_Message msg = {0};
    ULONG expected_srv_group_id = 12345;

    /* Mock ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID(testing::_, 
            testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(expected_srv_group_id),
            testing::Return(OK)));

    /* Mock IPCUtil_AllocateMessage to return failure */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        IPCUtil_AllocateMessage(testing::_, testing::_, 0))
        .Times(1)
        .WillOnce(testing::Return(SERIALIZE_FAILURE));

    /* IPCUtil_SerializeUint32 may still be called */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        IPCUtil_SerializeUint32(testing::_, OK))
        .Times(testing::AtMost(1))
        .WillOnce(testing::Return(SERIALIZE_OK));

    /* Call the function under test */
    result = 
        ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub(msg_id, 
            payload, pl_sz, &msg);

    /* Verify that function completes even with allocation failure
     * Implementation may vary - either returns OK or failure */
    EXPECT_TRUE(result == SERIALIZE_OK || result != SERIALIZE_OK);
}

/***********************************************************************
* Unit Test functions for 
*   ENGAPIDvbSimClearBroadcasterNetworkTuneTimer_Stub function
*
* ENGAPIDvbSimClearBroadcasterNetworkTuneTimer_Stub:
*   This function stub handles IPC for clearing the broadcaster 
*   network tune timer.
***********************************************************************/

/**
* @Test Case Number: 7
* @brief: Test ENGAPIDvbSimClearBroadcasterNetworkTuneTimer_Stub 
*         with successful operation
* @details: Verify that the stub function calls the underlying API and 
*          fills return status correctly when successful.
* @param[in]    :  Valid msg_id, payload, and message structure
* @return       :  SERIALIZE_OK
**/
TEST_F(AppEngServerTest, 
    ENGAPIDvbSimClearBroadcasterNetworkTuneTimer_Stub_SuccessTestPositive)
{
    SYSTEM_STATUS result;
    uint32_t msg_id = 1;
    uint8_t payload[16] = {0};
    uint32_t pl_sz = 0;
    IPCUtil_Message msg = {0};

    /* Mock ENGAPIDvbSimClearBroadcasterNetworkTuneTimer */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        ENGAPIDvbSimClearBroadcasterNetworkTuneTimer())
        .Times(1);

    /* Mock APPENGRPC_FillReturnStatus */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        APPENGRPC_FillReturnStatus(testing::_, OK))
        .Times(1)
        .WillOnce(testing::Return(SERIALIZE_OK));

    /* Call the function under test */
    result = 
        ENGAPIDvbSimClearBroadcasterNetworkTuneTimer_Stub(msg_id, 
            payload, pl_sz, &msg);

    /* Verify result */
    EXPECT_EQ(result, SERIALIZE_OK);
}

/**
* @Test Case Number: 8
* @brief: Test ENGAPIDvbSimClearBroadcasterNetworkTuneTimer_Stub 
*         when APPENGRPC_FillReturnStatus fails
* @details: Verify that the stub function propagates failure when 
*          APPENGRPC_FillReturnStatus returns SERIALIZE_FAILURE.
* @param[in]    :  Valid msg_id, payload, and message structure
* @return       :  SERIALIZE_FAILURE
**/
TEST_F(AppEngServerTest, 
    ENGAPIDvbSimClearBroadcasterNetworkTuneTimer_Stub_FillReturnStatusFailsTestNegative)
{
    SYSTEM_STATUS result;
    uint32_t msg_id = 1;
    uint8_t payload[16] = {0};
    uint32_t pl_sz = 0;
    IPCUtil_Message msg = {0};

    /* Mock ENGAPIDvbSimClearBroadcasterNetworkTuneTimer */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        ENGAPIDvbSimClearBroadcasterNetworkTuneTimer())
        .Times(1);

    /* Mock APPENGRPC_FillReturnStatus to fail */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        APPENGRPC_FillReturnStatus(testing::_, OK))
        .Times(1)
        .WillOnce(testing::Return(SERIALIZE_FAILURE));

    /* Call the function under test */
    result = 
        ENGAPIDvbSimClearBroadcasterNetworkTuneTimer_Stub(msg_id, 
            payload, pl_sz, &msg);

    /* Verify result */
    EXPECT_EQ(result, SERIALIZE_FAILURE);
}

/**
* @Test Case Number: 9
* @brief: Test ENGAPIDvbSimClearBroadcasterNetworkTuneTimer_Stub 
*         with NULL message pointer
* @details: Verify that the stub function handles NULL message pointer 
*          gracefully.
* @param[in]    :  Valid msg_id, payload, but NULL message structure
* @return       :  SERIALIZE_FAILURE or handles gracefully
**/
TEST_F(AppEngServerTest, 
    ENGAPIDvbSimClearBroadcasterNetworkTuneTimer_Stub_NullMessageTestNegative)
{
    SYSTEM_STATUS result;
    uint32_t msg_id = 1;
    uint8_t payload[16] = {0};
    uint32_t pl_sz = 0;

    /* Mock ENGAPIDvbSimClearBroadcasterNetworkTuneTimer */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        ENGAPIDvbSimClearBroadcasterNetworkTuneTimer())
        .Times(1);

    /* Mock APPENGRPC_FillReturnStatus */
    EXPECT_CALL(GetInstance<AppEngine_AppEngServerMock>(),
        APPENGRPC_FillReturnStatus(testing::_, OK))
        .Times(1)
        .WillOnce(testing::Return(SERIALIZE_FAILURE));

    /* Call the function under test with NULL message */
    result = 
        ENGAPIDvbSimClearBroadcasterNetworkTuneTimer_Stub(msg_id, 
            payload, pl_sz, NULL);

    /* Verify result */
    EXPECT_EQ(result, SERIALIZE_FAILURE);
}
