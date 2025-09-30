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
*  Project Name     : IRIS-IMPL-EVO
*  Task/Module Name : IRIS-IMPL utils
*  File Name        : iris-impl-util-time-utils.c
*  Author           : Pravin Chenthilkumar
*  Originated       :
*  Description      : This file implements some time related util functions
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
#include <time.h>

#include "iris-impl-types.h"
#include "iris-impl-util-time-utils.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */


/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */


/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
static void GetMonotonicTimeSpec(struct timespec *p_timespec);

/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */

/*============================================================================*/
uint32_t IRIS_IMPL_UTIL_GetMonotonicTimeInMs(void)
{
    uint32_t os_time_in_milli = 0u;
    struct timespec ts;

    GetMonotonicTimeSpec(&ts);

    os_time_in_milli = ts.tv_sec * 1000u;
    os_time_in_milli += ts.tv_nsec / 1000000u;

    return os_time_in_milli;
}


/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

/*---------------------------------------------------------------------------*/
static void GetMonotonicTimeSpec(struct timespec *p_timespec)
{
    /* If monotonic clock is not supported use CLOCK_REALTIME */
#ifdef SET_TIME_IN_KERNEL
    (void) clock_gettime(CLOCK_MONOTONIC, p_timespec);
#else
    (void) clock_gettime(CLOCK_REALTIME, p_timespec);
#endif
}

