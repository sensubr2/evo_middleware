/*****************************************************************************
*  Copyright (c) 2023  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : IRIS-IMPL
*  Task/Module Name : test
*  File Name        : core-rtc-mock.c
*  Author           : Pravin Chenthilkumar
*  Originated       :
*
*  Description      : Mock Implementation of CORE RTC functions used by
*                     IRIS-IMPL
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
/* standard C library includes */
#include <time.h>                   /* For 'struct tm' */
#include <unistd.h>                 /* For usleep */

/* HDI includes */
#include "type.h"                   /* For 'TAG' */

/* API includes */
#include "apitype.h"
#include "apirtc.h"

#include "core-rtc-mock.h"

#include "iris-impl-test-log.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
static ULONG f_timer_counter = 0u;

static ULONG f_timer_delay_ms;
static API_TIMER_CALLBACK f_timer_cb = NULL;
static TAG f_timer_user_data;
static ULONG f_timer_id;

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */


/* ========================================================================= */
/*                   IRIS-IMPL GLOBAL API FUNCTIONS                          */
/* ========================================================================= */

STATUS APISetTimerCallback(ULONG delay, TAG user_data,
                           API_TIMER_CALLBACK timer_callback,
                           ULONG *timer_id)
{
    if (f_timer_cb)
    {
        TEST_LOG_FATAL("only one timer supported in MOCK !!");
        return NOT_OK;
    }
    else
    {
        f_timer_counter++;

        f_timer_delay_ms = delay;
        f_timer_cb = timer_callback;
        f_timer_user_data = user_data;
        f_timer_id = f_timer_counter;

        *timer_id = f_timer_id;

        TEST_LOG_MIL("Set Timer with id %u", *timer_id);

        return OK;
    }
}

STATUS APIClearTimerCallback(ULONG timer_id)
{
    TEST_LOG_MIL("Cancel Timer with id %u", timer_id);

    if (timer_id == f_timer_id)
    {
        f_timer_cb = NULL;
        return OK;
    }
    else
    {
        TEST_LOG_ERROR("TIMER not set !!");
        return NOT_OK;
    }
}


/* ========================================================================= */
/*                         MOCK CONTROL FUNCTIONS                            */
/* ========================================================================= */

void CORE_RTC_MOCK_WaitAndTriggerTimer(void)
{
    if (f_timer_cb)
    {
        API_TIMER_CALLBACK timer_cb = f_timer_cb;

        TEST_LOG_MIL("Sleeping for %u ms !", f_timer_delay_ms);
        usleep(f_timer_delay_ms * 1000);
        f_timer_cb = NULL;
        timer_cb(f_timer_id, f_timer_user_data);
    }
}


/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

