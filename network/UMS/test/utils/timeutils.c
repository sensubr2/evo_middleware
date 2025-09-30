/*
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 *
 * File :        timeutils.c
 * Description :
 */

#include <sys/types.h>
#include <time.h>
#include <stddef.h>
#include <stdint.h>
#include <semaphore.h>
#include <errno.h>
#include <stdio.h>
#include <sys/stat.h>
#include <string.h>

#include "timeutils.h"

#define NSEC_IN_SEC   (1000000000)
#define MSECS_IN_SEC  (1000u)
#define NSECS_IN_MSEC (1000000UL)

/* Decimal equivalent for the octal value 0777 */
#define DIR_CREATE_MODE_0777 (511u)

/* This function exists to support a safe increment on an absolute time without
 * wrapping the nano second (tv_nsec) field. It does assume that the addition
 * doesn't cause a wrap in tv_sec.
 */
void increment_timespec(struct timespec *abstime, time_t sec, long nsec)
{
    int  num_sec;

    abstime->tv_nsec += nsec;

    if (abstime->tv_nsec >= NSEC_IN_SEC)
    {
        num_sec = (int)(abstime->tv_nsec / NSEC_IN_SEC);
        abstime->tv_nsec = abstime->tv_nsec % NSEC_IN_SEC;
        abstime->tv_sec = abstime->tv_sec + num_sec;
    }

    abstime->tv_sec += sec;
}

int timespec_getrel(struct timespec *t, time_t sec, long nsec)
{
    int err;

    err = clock_gettime(CLOCK_REALTIME, t);

    if (!err)
    {
        increment_timespec(t, sec, nsec);
    }

    return err;
}

/* This function works out the difference between two timespec values
 * and returns the value in milliseconds.
 */
int diffTimespec(struct timespec start, struct timespec end, uint32_t *diff_in_msec)
{
    int ret_status = 0;
    struct timespec temp;

    /* check end >= start */
    if ((diff_in_msec == NULL) ||
        (end.tv_sec < start.tv_sec) ||
        ((end.tv_sec == start.tv_sec) && (end.tv_nsec < start.tv_nsec)))
    {
        ret_status = 1;
    }
    else
    {
        if ((end.tv_nsec - start.tv_nsec) < 0)
        {
            temp.tv_sec = (end.tv_sec - start.tv_sec) - 1;
            temp.tv_nsec =  NSEC_IN_SEC + (end.tv_nsec - start.tv_nsec);
        }
        else
        {
            temp.tv_sec = end.tv_sec - start.tv_sec;
            temp.tv_nsec = end.tv_nsec - start.tv_nsec;
        }

        *diff_in_msec = ((uint32_t)temp.tv_sec * MSECS_IN_SEC) +
                        ((uint32_t)temp.tv_nsec / NSECS_IN_MSEC);
    }

    return ret_status;
}

void nanodelay(uint32_t nsec)
{
    struct timespec t;
    sem_t wait_sem;

    (void)sem_init(&wait_sem, 0, 0U);
    (void)timespec_getrel(&t, 0, (long)nsec);
    (void)sem_timedwait(&wait_sem, &t);
    (void)sem_destroy(&wait_sem);
}

int CreateTimeOffsetFile(void)
{
    /* We need to create a time_offset file (usually created by SIM) in
     * /tmp for Systemtime to access.
     *
     * From systemtime_internal.h
     *

       The time_offset file implements double buffering on the values stored.
       The value of "Buffer flag" determines which Buffer is available for reading
       and writing:

       Buffer Flag          Write Buffer        Read Buffer
            0                   1                   2
            1                   2                   1

       SYSTEMTIME time_offset file format
       ============================================================================
       FIELD                                       SIZE     OFFSET

       --- UTC and Local time offsets ---

       Buffer flag                                  1

       [Buffer 1]
       Offset from POSIX to UTC time                4       [SYSTEMTIME_FIRST_ENTRY_OFFSET]
       Local time offset relative to UTC time       4

       [Buffer 2]
       Offset from POSIX to UTC time                4       [SYSTEMTIME_SECOND_ENTRY_OFFSET]
       Local time offset relative to UTC time       4

       --- Future changes to local offset ---

       Buffer flag                                  1       [SYSTEMTIME_FUTURE_FLAG_OFFSET]

       [Buffer 1]
       SYSTEMTIME_TIMEDATE when local time changes  4       [SYSTEMTIME_FUTURE_FIRST_ENTRY_OFFSET]
       Local time offset relative to UTC time       4

       [Buffer 2]
       SYSTEMTIME_TIMEDATE when local time changes  4       [SYSTEMTIME_FUTURE_SECOND_ENTRY_OFFSET]
       Local time offset relative to UTC time       4
       ============================================================================
     *
     * For the tests we just set all of the above to 0.
     */
    FILE *fp;
    int err = 0;

    /* We ignore the return value as e.g. when running on the STB this
     * will fail as /tmp already exists but it will succeed under FLIP.
     * We can detect any problems by checking the return value of fopen.
     */
    (void)mkdir("/tmp", DIR_CREATE_MODE_0777);

    fp = fopen("/tmp/time_offset", "wb");

    if (fp == NULL)
    {
        err = 1;
    }
    else
    {
        uint8_t timeoffset[34];
        size_t size;

        (void)memset(timeoffset, 0, sizeof(timeoffset));

        size = fwrite(timeoffset, 1u, sizeof(timeoffset), fp);
        if (size != sizeof(timeoffset))
        {
            err = 1;
        }

        fclose(fp);
    }

    return err;
}
