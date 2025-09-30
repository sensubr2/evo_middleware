/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/


#include "diag_log.h"
#include "mock_defs.h"

#define ACTION_SUCCEED          0U
#define ACTION_FAIL             1U
#define ACTION_PASS_THROUGH     2U

static uint32_t f_call_to_fail = MOCK_PASS_THROUGH;

void SO_MOCK_DIAG_SetCallToFail(uint32_t call_to_fail)
{
    f_call_to_fail = call_to_fail;
}

static uint32_t SO_MOCK_DIAG_action(void)
{
    uint32_t action = ACTION_PASS_THROUGH;

    if (f_call_to_fail != MOCK_PASS_THROUGH)
    {
        if (f_call_to_fail == 1U)
        {
            action = ACTION_FAIL;
        }
        else
        {
            action = ACTION_SUCCEED;
        }
        if (f_call_to_fail > 0U)
        {
            f_call_to_fail--;
        }
    }
    return action;
}

SYSTEM_STATUS SO_DIAG_LOG_Init(void)
{
    SYSTEM_STATUS status = DIAG_LOG_STATUS_PARAM_FAILURE;
    switch(SO_MOCK_DIAG_action())
    {
    case ACTION_SUCCEED:
        status = DIAG_LOG_STATUS_SUCCESS;
        break;
    case ACTION_FAIL:
        status = DIAG_LOG_STATUS_PARAM_FAILURE;
        break;
    case ACTION_PASS_THROUGH:
        status = DIAG_LOG_Init();
        break;
    default:
        break;
    }
    return status;
}

SYSTEM_STATUS SO_DIAG_LOG_Term(void)
{
    SYSTEM_STATUS status = DIAG_LOG_STATUS_PARAM_FAILURE;
    switch(SO_MOCK_DIAG_action())
    {
    case ACTION_SUCCEED:
        status = DIAG_LOG_STATUS_SUCCESS;
        break;
    case ACTION_FAIL:
        status = DIAG_LOG_STATUS_PARAM_FAILURE;
        break;
    case ACTION_PASS_THROUGH:
        status = DIAG_LOG_Term();
        break;
    default:
        break;
    }
    return status;
}

SYSTEM_STATUS SO_DIAG_LOG_RegisterTraceSegment(const char * pSegmentName, uint32_t uiSegmentLength, DIAG_CMN_tRPCTable_t * ptRPCTable, DIAG_LOG_uiSegmentId_t * puiSegmentId)
{
    SYSTEM_STATUS status = DIAG_LOG_STATUS_PARAM_FAILURE;
    switch(SO_MOCK_DIAG_action())
    {
    case ACTION_SUCCEED:
        status = DIAG_LOG_STATUS_SUCCESS;
        break;
    case ACTION_FAIL:
        status = DIAG_LOG_STATUS_PARAM_FAILURE;
        break;
    case ACTION_PASS_THROUGH:
        status = DIAG_LOG_RegisterTraceSegment(pSegmentName, uiSegmentLength, ptRPCTable, puiSegmentId);
        break;
    default:
        break;
    }
    return status;
}

SYSTEM_STATUS SO_DIAG_LOG_UnregisterTraceSegment(DIAG_LOG_uiSegmentId_t uiSegmentId)
{
    SYSTEM_STATUS status = DIAG_LOG_STATUS_PARAM_FAILURE;
    switch(SO_MOCK_DIAG_action())
    {
    case ACTION_SUCCEED:
        status = DIAG_LOG_STATUS_SUCCESS;
        break;
    case ACTION_FAIL:
        status = DIAG_LOG_STATUS_PARAM_FAILURE;
        break;
    case ACTION_PASS_THROUGH:
        status = DIAG_LOG_UnregisterTraceSegment(uiSegmentId);
        break;
    default:
        break;
    }
    return status;
}

SYSTEM_STATUS SO_DIAG_LOG_SetTraceSettings(DIAG_LOG_uiSegmentId_t uiSegmentId, uint32_t uiTraceBitPattern)
{
    SYSTEM_STATUS status = DIAG_LOG_STATUS_PARAM_FAILURE;
    switch(SO_MOCK_DIAG_action())
    {
    case ACTION_SUCCEED:
        status = DIAG_LOG_STATUS_SUCCESS;
        break;
    case ACTION_FAIL:
        status = DIAG_LOG_STATUS_PARAM_FAILURE;
        break;
    case ACTION_PASS_THROUGH:
        status = DIAG_LOG_SetTraceSettings(uiSegmentId, uiTraceBitPattern);
        break;
    default:
        break;
    }
    return status;
}

