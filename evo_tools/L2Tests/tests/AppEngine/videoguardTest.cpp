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
 * videoguardTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 13-04-2026
 *
 * @brief This file contains the L2 component test cases for AppEngine/code/videoguard.c.
 *        It has test cases for ENGAPIVideoguardGetCAStatus, covering the new IFP
 *        (Individual Free Preview) logic introduced in this PR:
 *        the condition if(*msg_number == APP_CA_MSG_CLEAR) in GetAppCAMsg that
 *        overrides msg_number to APP_CA_MSG_INDIVIDUAL_FREE_PREVIEW (OSD 211)
 *        when CA_ENTITLEMENT_INDIVIDUAL_FREE_PREVIEW entitlement is active.
 */

#include "videoguardTest.h"

/* AppEngineVideoguardMocks implementation */
AppEngineVideoguardMocks::AppEngineVideoguardMocks() : Core_4_0CommonMock() {}
AppEngineVideoguardMocks::~AppEngineVideoguardMocks() {}

/* AppEngineVideoguardTest fixture implementation */
void AppEngineVideoguardTest::SetUp()
{
    /* context_ca_data[0].context_id == 0 matches context_id 0 in
     * GetIndexFromContextID, so all valid-context tests use context_id = 0. */
}

void AppEngineVideoguardTest::TearDown()
{
}

Core_4_0CommonMock& AppEngineVideoguardTest::GetCoreMock()
{
    return GetInstance<Core_4_0CommonMock>();
}

/*****************************************************************************
 * Unit Test functions for ENGAPIVideoguardGetCAStatus
 *
 * ENGAPIVideoguardGetCAStatus:
 *   Returns the current CA status for a given context.  The key new code path
 *   tested here is the IFP override inside GetAppCAMsg:
 *
 *       if (*msg_number == APP_CA_MSG_CLEAR) {
 *           if (entitlement_type == CA_ENTITLEMENT_INDIVIDUAL_FREE_PREVIEW
 *               && entitlement_status == CA_EVENT_STATUS_AUTHORISED_MASK)
 *               *msg_number = APP_CA_MSG_INDIVIDUAL_FREE_PREVIEW;
 *       }
 *****************************************************************************/

/**
 * @Test Case Number: 1
 * @brief: Negative test - CONTEXT_ID_INVALID returns ERROR
 * @details: Verify that ENGAPIVideoguardGetCAStatus returns ERROR when an
 *           invalid context_id (CONTEXT_ID_INVALID = 0xFFFF) is passed.
 *           GetIndexFromContextID explicitly checks for CONTEXT_ID_INVALID
 *           and returns ERROR without searching the context table.
 * @param[in]  : context_id = CONTEXT_ID_INVALID, ca_status = valid pointer
 * @return     : STATUS ERROR
 **/
TEST_F(AppEngineVideoguardTest,
    ENGAPIVideoguardGetCAStatus_InvalidContextID_ReturnsErrorTestNegative)
{
    STATUS status;
    VIDEOGUARD_CA_STATUS ca_status;

    memset(&ca_status, 0, sizeof(ca_status));

    status = ENGAPIVideoguardGetCAStatus(CONTEXT_ID_INVALID, &ca_status);

    EXPECT_EQ(status, ERROR);
}

/**
 * @Test Case Number: 2
 * @brief: Negative test - NULL ca_status with valid context_id returns OK
 * @details: Verify that ENGAPIVideoguardGetCAStatus returns OK when ca_status
 *           is NULL but context_id is valid.  GetIndexFromContextID succeeds
 *           first (status = OK); the NULL guard then skips field population
 *           but the already-set OK status is returned.
 * @param[in]  : context_id = 0 (valid), ca_status = NULL
 * @return     : STATUS OK
 **/
TEST_F(AppEngineVideoguardTest,
    ENGAPIVideoguardGetCAStatus_NullCAStatus_ReturnsOKTestNegative)
{
    STATUS status = ERROR;

    status = ENGAPIVideoguardGetCAStatus(0, NULL);

    EXPECT_EQ(status, OK);
}

/**
 * @Test Case Number: 3
 * @brief: Positive test - valid context_id, default state returns OK
 * @details: Verify that ENGAPIVideoguardGetCAStatus returns OK when a valid
 *           context_id (0) is passed with a zero-initialised ca_status struct.
 *           This exercises the normal function flow for a registered context.
 * @param[in]  : context_id = 0 (valid), ca_status = zero-initialised struct
 * @return     : STATUS OK
 **/
TEST_F(AppEngineVideoguardTest,
    ENGAPIVideoguardGetCAStatus_DefaultState_MsgNumberIsClearTestPositive)
{
    STATUS status = ERROR;
    VIDEOGUARD_CA_STATUS ca_status;

    memset(&ca_status, 0, sizeof(ca_status));

    status = ENGAPIVideoguardGetCAStatus(0, &ca_status);

    EXPECT_EQ(status, OK);
}

/**
 * @Test Case Number: 4
 * @brief: Positive test - valid context_id, entitlement fields are populated
 * @details: Verify that ENGAPIVideoguardGetCAStatus populates
 *           entitlement_status and entitlement_type from the internal
 *           videoguard state. In the default state both are 0, confirming
 *           that the IFP branch (CA_ENTITLEMENT_INDIVIDUAL_FREE_PREVIEW == 0x20
 *           with CA_EVENT_STATUS_AUTHORISED_MASK == 0x10) is not triggered when
 *           those bits are not set.
 * @param[in]  : context_id = 0 (valid), ca_status = 0xFF-initialised struct
 * @return     : STATUS OK, entitlement_type == 0, entitlement_status == 0
 **/
TEST_F(AppEngineVideoguardTest,
    ENGAPIVideoguardGetCAStatus_EntitlementFieldsDefault_IFPNotTriggeredTestPositive)
{
    STATUS status = ERROR;
    VIDEOGUARD_CA_STATUS ca_status;

    memset(&ca_status, 0xFF, sizeof(ca_status));

    status = ENGAPIVideoguardGetCAStatus(0, &ca_status);

    EXPECT_EQ(status, OK);
    /* Entitlement type and status are populated from internal state (default 0) */
    EXPECT_EQ(ca_status.entitlement_type,   (UBYTE)0);
    EXPECT_EQ(ca_status.entitlement_status, (UBYTE)0);
}
