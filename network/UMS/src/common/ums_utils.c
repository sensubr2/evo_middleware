/*
 * Copyright (c) NDS Limited 2012
 *
 * P R O P R I E T A R Y   &   C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#include <time.h>
#include <stdint.h>
#include <unistd.h>

#include "ums_utils.h"

/**********************/
/* Exported Functions */
/**********************/

int UMS_milliSecSleep(uint32_t mS)
{
    uint32_t seconds, nseconds;
    struct timespec ts;

    /* Calculate number of seconds. */
    seconds = mS / 1000u;

    /* Calculate number of nanoseconds. The value will be
       in the range 0 to 999000000.
     */
    nseconds = (mS % 1000u) * 1000000u;

    ts.tv_sec = (time_t) seconds;
    ts.tv_nsec = (long) nseconds;

    return nanosleep(&ts, NULL);
}
