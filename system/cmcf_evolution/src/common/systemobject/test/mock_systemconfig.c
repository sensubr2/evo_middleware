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


#include "systemconfig.h"
#include "mock_defs.h"

#define ACTION_SUCCEED          0U
#define ACTION_FAIL             1U
#define ACTION_PASS_THROUGH     2U

static uint32_t f_call_to_fail = MOCK_PASS_THROUGH;

void SO_MOCK_SYSTEMCONFIG_SetCallToFail(uint32_t call_to_fail)
{
    f_call_to_fail = call_to_fail;
}

static uint32_t SO_MOCK_SYSTEMCONFIG_action(void)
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

SYSTEM_STATUS SO_SYSTEMCONFIG_OpenFile( const char *filename,
                                        SYSTEMCONFIG_HANDLE *handle)
{
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_NOT_OK;
    switch(SO_MOCK_SYSTEMCONFIG_action())
    {
    case ACTION_SUCCEED:
        status = SYSTEMCONFIG_STATUS_OK;
        break;
    case ACTION_FAIL:
        status = SYSTEMCONFIG_STATUS_NOT_OK;
        break;
    case ACTION_PASS_THROUGH:
        status = SYSTEMCONFIG_OpenFile(filename, handle);
        break;
    default:
        break;
    }
    return status;
}


SYSTEM_STATUS SO_SYSTEMCONFIG_CloseFile(SYSTEMCONFIG_HANDLE handle)
{
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_NOT_OK;
    switch(SO_MOCK_SYSTEMCONFIG_action())
    {
    case ACTION_SUCCEED:
        status = SYSTEMCONFIG_STATUS_OK;
        break;
    case ACTION_FAIL:
        status = SYSTEMCONFIG_STATUS_NOT_OK;
        break;
    case ACTION_PASS_THROUGH:
        status = SYSTEMCONFIG_CloseFile(handle);
        break;
    default:
        break;
    }
    return status;
}

SYSTEM_STATUS SO_SYSTEMCONFIG_GetIntegerValue(  SYSTEMCONFIG_HANDLE handle,
                                                const char *section,
                                                const char *keyword,
                                                uint32_t *value)
{
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_NOT_OK;
    switch(SO_MOCK_SYSTEMCONFIG_action())
    {
    case ACTION_SUCCEED:
        *value = 12345U;
        status = SYSTEMCONFIG_STATUS_OK;
        break;
    case ACTION_FAIL:
        status = SYSTEMCONFIG_STATUS_NOT_OK;
        break;
    case ACTION_PASS_THROUGH:
        status = SYSTEMCONFIG_GetIntegerValue(handle, section, keyword, value);
        break;
    default:
        break;
    }
    return status;
}

SYSTEM_STATUS SO_SYSTEMCONFIG_GetStringValue(   SYSTEMCONFIG_HANDLE handle,
                                                const char *section,
                                                const char *keyword,
                                                uint32_t *buffer_len,
                                                char *buffer)
{
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_NOT_OK;
    switch(SO_MOCK_SYSTEMCONFIG_action())
    {
    case ACTION_SUCCEED:
        *buffer_len = 0U;
        status = SYSTEMCONFIG_STATUS_OK;
        break;
    case ACTION_FAIL:
        status = SYSTEMCONFIG_STATUS_NOT_OK;
        break;
    case ACTION_PASS_THROUGH:
        status = SYSTEMCONFIG_GetStringValue(handle, section, keyword, buffer_len, buffer);
        break;
    default:
        break;
    }
    return status;
}


