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
 * AppEngineRPCTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 20-01-2025
 *
 * @brief This file contains the Test case implementation for 
 *        AppEngine/appengrpc/client/dvbsimclient.c file. It has UNIT test 
 *        cases for ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID.
 */

#include "AppEngineRPCMock.h"

namespace {

class AppEngineRPCMocks
    : public ::testing::NiceMock<AppEngine_dvbsimclientMock>
{
public:
    AppEngineRPCMocks() {}
    ~AppEngineRPCMocks() {}
};

class AppEngineRPCTest : public EvoBaseFixture<AppEngineRPCMocks>
{
protected:
    void SetUp() override {}

    void TearDown() override {}
};

} /* namespace */

/*****************************************************************************
* Unit Test functions for ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID
*
* ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID:
*       This function retrieves the VOD Service Group ID from VOD Barker 
*       Transport Stream ID by sending an IPC message to the server.
******************************************************************************/

/**
* @Test Case Number: 1
* @brief: Test ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID with 
*         NULL srv_group_id
* @details: Verify that when srv_group_id is NULL, the function returns 
*          ERROR without attempting any IPC operations.
* @param[in]    :  GROUP_ID_REF group_id_ref - Group ID reference structure
* @param[out]   :  ULONG *srv_group_id - NULL pointer
* @return       :  STATUS - Returns ERROR
**/
TEST_F(AppEngineRPCTest, 
       ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_NullPointerTestNegative)
{
    STATUS result;
    GROUP_ID_REF group_id_ref;
    group_id_ref.group_id = 12345;

    /* No IPC operations should be called when pointer is NULL */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_AllocateMessage(testing::_, testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_SerializeData(testing::_, testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                APPENGRPCCLIENT_SendMsgToServer(testing::_, testing::_))
        .Times(0);

    /* The function under test is invoked with NULL srv_group_id */
    result = 
        ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID(group_id_ref, 
                                                          NULL);

    /* Verify error is returned */
    EXPECT_EQ(ERROR, result);
}

/**
* @Test Case Number: 2
* @brief: Test ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID with 
*         serialization failure
* @details: Verify that when IPCUtil_SerializeData fails, the function 
*          returns ERROR and cleans up allocated message properly.
* @param[in]    :  GROUP_ID_REF group_id_ref - Group ID reference structure
* @param[out]   :  ULONG *srv_group_id - Pointer to service group ID
* @return       :  STATUS - Returns ERROR on serialization failure
**/
TEST_F(AppEngineRPCTest, 
       ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_SerializeFailureTestNegative)
{
    STATUS result;
    GROUP_ID_REF group_id_ref;
    group_id_ref.group_id = 12345;
    ULONG srv_group_id = 0;
    IPCUtil_Message mock_msg = {0};
    uint32_t mock_msg_id = 0;
    mock_msg.msg_id = &mock_msg_id;

    /* Mock message allocation */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_AllocateMessage(testing::_, 
                                       sizeof(GROUP_ID_REF), 
                                       sizeof(ULONG)))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(mock_msg),
            testing::Return(OK)));

    /* Mock serialization to fail */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_SerializeData(testing::_, 
                                     testing::_, 
                                     sizeof(GROUP_ID_REF)))
        .Times(1)
        .WillOnce(testing::Return(SERIALIZE_FAILURE));

    /* SendMsgToServer should not be called on serialization failure */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                APPENGRPCCLIENT_SendMsgToServer(testing::_, testing::_))
        .Times(0);

    /* GetOutBuffer and DeSerializeData should not be called on error */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_GetOutBuffer(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_DeSerializeData(testing::_, testing::_, testing::_))
        .Times(0);

    /* Mock message cleanup */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_FreeMessage(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* The function under test is invoked */
    result = 
        ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID(group_id_ref, 
                                                          &srv_group_id);

    /* Verify error is returned */
    EXPECT_EQ(ERROR, result);
}

/**
* @Test Case Number: 3
* @brief: Test ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID with 
*         server send failure
* @details: Verify that when APPENGRPCCLIENT_SendMsgToServer fails, 
*          the function returns ERROR and cleans up properly.
* @param[in]    :  GROUP_ID_REF group_id_ref - Group ID reference structure
* @param[out]   :  ULONG *srv_group_id - Pointer to service group ID
* @return       :  STATUS - Returns ERROR on server send failure
**/
TEST_F(AppEngineRPCTest, 
       ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_SendFailureTestNegative)
{
    STATUS result;
    GROUP_ID_REF group_id_ref;
    group_id_ref.group_id = 12345;
    ULONG srv_group_id = 0;
    IPCUtil_Message mock_msg = {0};
    uint32_t mock_msg_id = 0;
    mock_msg.msg_id = &mock_msg_id;

    /* Mock message allocation */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_AllocateMessage(testing::_, 
                                       sizeof(GROUP_ID_REF), 
                                       sizeof(ULONG)))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(mock_msg),
            testing::Return(OK)));

    /* Mock successful serialization */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_SerializeData(testing::_, 
                                     testing::_, 
                                     sizeof(GROUP_ID_REF)))
        .Times(1)
        .WillOnce(testing::Return(SERIALIZE_OK));

    /* Mock server send to fail */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, 
                                               testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* GetOutBuffer and DeSerializeData should not be called on error */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_GetOutBuffer(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_DeSerializeData(testing::_, testing::_, testing::_))
        .Times(0);

    /* Mock message cleanup */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_FreeMessage(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* The function under test is invoked */
    result = 
        ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID(group_id_ref, 
                                                          &srv_group_id);

    /* Verify error is returned */
    EXPECT_EQ(ERROR, result);
}

/**
* @Test Case Number: 4
* @brief: Test ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID with 
*         successful operation
* @details: Verify that when all operations succeed, the function returns 
*          OK and properly deserializes the service group ID.
* @param[in]    :  GROUP_ID_REF group_id_ref - Group ID reference structure
* @param[out]   :  ULONG *srv_group_id - Pointer to service group ID
* @return       :  STATUS - Returns OK on success
**/
TEST_F(AppEngineRPCTest, 
       ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_SuccessTestPositive)
{
    STATUS result;
    GROUP_ID_REF group_id_ref;
    group_id_ref.group_id = 12345;
    ULONG srv_group_id = 0;
    ULONG expected_srv_group_id = 67890;
    uint8_t mock_out_buffer[sizeof(ULONG)];
    IPCUtil_Message mock_msg = {0};
    uint32_t mock_msg_id = 0;
    mock_msg.msg_id = &mock_msg_id;
    
    /* Prepare mock output buffer with expected value */
    memcpy(mock_out_buffer, &expected_srv_group_id, sizeof(ULONG));

    /* Mock message allocation */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_AllocateMessage(testing::_, 
                                       sizeof(GROUP_ID_REF), 
                                       sizeof(ULONG)))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(mock_msg),
            testing::Return(OK)));

    /* Mock successful serialization */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_SerializeData(testing::_, 
                                     testing::_, 
                                     sizeof(GROUP_ID_REF)))
        .Times(1)
        .WillOnce(testing::Return(SERIALIZE_OK));

    /* Mock successful server send */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, 
                                               testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* Mock get output buffer */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_GetOutBuffer(testing::_))
        .Times(1)
        .WillOnce(testing::Return(mock_out_buffer));

    /* Mock deserialization */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_DeSerializeData(testing::_, 
                                       testing::_, 
                                       sizeof(ULONG)))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&expected_srv_group_id](const uint8_t *buf, uint8_t *data, 
                                    uint16_t len) -> const uint8_t * {
                memcpy(data, &expected_srv_group_id, len);
                return buf + len;
            }));

    /* Mock message cleanup */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_FreeMessage(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* The function under test is invoked */
    result = 
        ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID(group_id_ref, 
                                                          &srv_group_id);

    /* Verify success is returned */
    EXPECT_EQ(OK, result);
    
    /* Verify the service group ID was properly set */
    EXPECT_EQ(expected_srv_group_id, srv_group_id);
}

/**
* @Test Case Number: 5
* @brief: Test ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID with 
*         boundary group ID value (0)
* @details: Verify that the function handles minimum boundary value 
*          correctly for group_id_ref.
* @param[in]    :  GROUP_ID_REF group_id_ref - Group ID reference (value = 0)
* @param[out]   :  ULONG *srv_group_id - Pointer to service group ID
* @return       :  STATUS - Returns OK on success
**/
TEST_F(AppEngineRPCTest, 
       ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_BoundaryMinValueTestPositive)
{
    STATUS result;
    GROUP_ID_REF group_id_ref;
    group_id_ref.group_id = 0;
    ULONG srv_group_id = 0;
    ULONG expected_srv_group_id = 100;
    uint8_t mock_out_buffer[sizeof(ULONG)];
    IPCUtil_Message mock_msg = {0};
    uint32_t mock_msg_id = 0;
    mock_msg.msg_id = &mock_msg_id;
    
    /* Prepare mock output buffer with expected value */
    memcpy(mock_out_buffer, &expected_srv_group_id, sizeof(ULONG));


    /* Mock message allocation */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_AllocateMessage(testing::_, 
                                       sizeof(GROUP_ID_REF), 
                                       sizeof(ULONG)))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(mock_msg),
            testing::Return(OK)));

    /* Mock successful serialization */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_SerializeData(testing::_, 
                                     testing::_, 
                                     sizeof(GROUP_ID_REF)))
        .Times(1)
        .WillOnce(testing::Return(SERIALIZE_OK));

    /* Mock successful server send */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, 
                                               testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* Mock get output buffer */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_GetOutBuffer(testing::_))
        .Times(1)
        .WillOnce(testing::Return(mock_out_buffer));

    /* Mock deserialization */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_DeSerializeData(testing::_, 
                                       testing::_, 
                                       sizeof(ULONG)))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&expected_srv_group_id](const uint8_t *buf, uint8_t *data, 
                                    uint16_t len) -> const uint8_t * {
                memcpy(data, &expected_srv_group_id, len);
                return buf + len;
            }));

    /* Mock message cleanup */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_FreeMessage(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* The function under test is invoked */
    result = 
        ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID(group_id_ref, 
                                                          &srv_group_id);

    /* Verify success is returned */
    EXPECT_EQ(OK, result);
    
    /* Verify the service group ID was properly set */
    EXPECT_EQ(expected_srv_group_id, srv_group_id);
}

/**
* @Test Case Number: 6
* @brief: Test ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID with 
*         maximum boundary group ID value
* @details: Verify that the function handles maximum boundary value 
*          correctly for group_id_ref.
* @param[in]    :  GROUP_ID_REF group_id_ref - Group ID reference (value = UINT32_MAX)
* @param[out]   :  ULONG *srv_group_id - Pointer to service group ID
* @return       :  STATUS - Returns OK on success
**/
TEST_F(AppEngineRPCTest, 
       ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_BoundaryMaxValueTestPositive)
{
    STATUS result;
    GROUP_ID_REF group_id_ref;
    group_id_ref.group_id = UINT32_MAX;
    ULONG srv_group_id = 0;
    ULONG expected_srv_group_id = UINT32_MAX;
    uint8_t mock_out_buffer[sizeof(ULONG)];
    IPCUtil_Message mock_msg = {0};
    uint32_t mock_msg_id = 0;
    mock_msg.msg_id = &mock_msg_id;
    
    /* Prepare mock output buffer with expected value */
    memcpy(mock_out_buffer, &expected_srv_group_id, sizeof(ULONG));


    /* Mock message allocation */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_AllocateMessage(testing::_, 
                                       sizeof(GROUP_ID_REF), 
                                       sizeof(ULONG)))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(mock_msg),
            testing::Return(OK)));

    /* Mock successful serialization */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_SerializeData(testing::_, 
                                     testing::_, 
                                     sizeof(GROUP_ID_REF)))
        .Times(1)
        .WillOnce(testing::Return(SERIALIZE_OK));

    /* Mock successful server send */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, 
                                               testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* Mock get output buffer */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_GetOutBuffer(testing::_))
        .Times(1)
        .WillOnce(testing::Return(mock_out_buffer));

    /* Mock deserialization */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_DeSerializeData(testing::_, 
                                       testing::_, 
                                       sizeof(ULONG)))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&expected_srv_group_id](const uint8_t *buf, uint8_t *data, 
                                    uint16_t len) -> const uint8_t * {
                memcpy(data, &expected_srv_group_id, len);
                return buf + len;
            }));

    /* Mock message cleanup */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_FreeMessage(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* The function under test is invoked */
    result = 
        ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID(group_id_ref, 
                                                          &srv_group_id);

    /* Verify success is returned */
    EXPECT_EQ(OK, result);
    
    /* Verify the service group ID was properly set */
    EXPECT_EQ(expected_srv_group_id, srv_group_id);
}

/*****************************************************************************
* Unit Test functions for ENGAPIDvbSimClearBroadcasterNetworkTuneTimer
*
* ENGAPIDvbSimClearBroadcasterNetworkTuneTimer:
*       This function clears the broadcaster network tune timer by sending 
*       an IPC message to the server.
******************************************************************************/

/**
* @Test Case Number: 7
* @brief: Test ENGAPIDvbSimClearBroadcasterNetworkTuneTimer with 
*         successful operation
* @details: Verify that when all operations succeed, the function 
*          completes successfully.
* @param[in]    :  None
* @return       :  void
**/
TEST_F(AppEngineRPCTest, 
       ENGAPIDvbSimClearBroadcasterNetworkTuneTimer_SuccessTestPositive)
{
    IPCUtil_Message mock_msg = {0};
    uint32_t mock_msg_id = 0;
    mock_msg.msg_id = &mock_msg_id;

    /* Mock message allocation */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_AllocateMessage(testing::_, 0, 0))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(mock_msg),
            testing::Return(OK)));

    /* Mock successful server send */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, 
                                               testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* Mock message cleanup */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_FreeMessage(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* The function under test is invoked */
    ENGAPIDvbSimClearBroadcasterNetworkTuneTimer();

    /* Verify that msg_id was set correctly */
    EXPECT_EQ(mock_msg_id, 
              EPGE_RPC_FUNC_ID_CLEAR_BROADCASTER_NETWORK_TUNE_TIMER);
}

/**
* @Test Case Number: 8
* @brief: Test ENGAPIDvbSimClearBroadcasterNetworkTuneTimer with 
*         server send failure
* @details: Verify that when APPENGRPCCLIENT_SendMsgToServer fails, 
*          the function handles the error and cleans up properly.
* @param[in]    :  None
* @return       :  void
**/
TEST_F(AppEngineRPCTest, 
       ENGAPIDvbSimClearBroadcasterNetworkTuneTimer_SendFailureTestNegative)
{
    IPCUtil_Message mock_msg = {0};
    uint32_t mock_msg_id = 0;
    mock_msg.msg_id = &mock_msg_id;

    /* Mock message allocation */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_AllocateMessage(testing::_, 0, 0))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(mock_msg),
            testing::Return(OK)));

    /* Mock server send to fail */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, 
                                               testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    /* Mock message cleanup */
    EXPECT_CALL(GetInstance<AppEngine_dvbsimclientMock>(), 
                IPCUtil_FreeMessage(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* The function under test is invoked */
    ENGAPIDvbSimClearBroadcasterNetworkTuneTimer();

    /* Verify that msg_id was set correctly */
    EXPECT_EQ(mock_msg_id, 
              EPGE_RPC_FUNC_ID_CLEAR_BROADCASTER_NETWORK_TUNE_TIMER);
}
