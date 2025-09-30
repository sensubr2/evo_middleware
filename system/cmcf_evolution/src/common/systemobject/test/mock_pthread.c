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


#include <pthread.h>
#include <stdint.h>
#include "mock_defs.h"

#define ACTION_SUCCEED          0U
#define ACTION_FAIL             1U
#define ACTION_PASS_THROUGH     2U

static uint32_t f_call_to_fail = MOCK_PASS_THROUGH;

void SO_MOCK_pthread_SetCallToFail(uint32_t call_to_fail)
{
    f_call_to_fail = call_to_fail;
}

static uint32_t SO_MOCK_pthread_action(void)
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

int SO_pthread_mutex_lock(pthread_mutex_t *mutex)
{
    int rtn = -1;
    switch(SO_MOCK_pthread_action())
    {
    case ACTION_SUCCEED:
        rtn = 0;
        break;
    case ACTION_FAIL:
        rtn = -1;
        break;
    case ACTION_PASS_THROUGH:
        rtn = pthread_mutex_lock(mutex);
        break;
    default:
        break;
    }
    return rtn;
}

int SO_pthread_mutex_unlock(pthread_mutex_t *mutex)
{
    int rtn = -1;
    switch(SO_MOCK_pthread_action())
    {
    case ACTION_SUCCEED:
        rtn = 0;
        break;
    case ACTION_FAIL:
        rtn = -1;
        break;
    case ACTION_PASS_THROUGH:
        rtn = pthread_mutex_unlock(mutex);
        break;
    default:
        break;
    }
    return rtn;
}
