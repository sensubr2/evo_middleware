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
 * File :        timeutils.h
 * Description :
 */

#ifndef TIMEUTILS_H_
#define TIMEUTILS_H_

#include <sys/types.h>
#include <stdint.h>
#include <time.h>

#define MSEC    (1000000L)

/** Add an interval to an existing timespec
 *
 * @param[in,out] abstime - An absolute time
 *
 * @param[in] sec - interval to add (seconds)
 *
 * @param[in] nsec - interval to add (nanoseconds)
 */
void increment_timespec(struct timespec *abstime, time_t sec, long nsec);

/** Get a time relative to the current time.
 *
 * @param[out] t - timespec to populate
 *
 * @param[in] sec - seconds to add
 *
 * @param[in] nsec - nanoseconds to add
 *
 * @return 0 on success, otherwise an error as for clock_gettime
 */
int timespec_getrel(struct timespec *t, time_t sec, long nsec);

/** Calculates the difference in milliseconds between two timespec values
 *
 * @param[in] start - start time
 *
 * @param[in] end - end time
 *
 * @param[out] diff_in_msec - (end - start) in milliseconds
 *
 * @return 0 = success, 1 = error (end < start or diff_in_msec is NULL)
 */
int diffTimespec(struct timespec start, struct timespec end, uint32_t *diff_in_msec);

/* This function waits for the amount of time specified
 *
 * @param[in] nsec - the amount of time to wait
 */
void nanodelay(uint32_t nsec);

/** Creates /tmp/time_offset file with zero time offsets needed by Systemtime.
 *
 * @return 0 = success, 1 = error
 */
int CreateTimeOffsetFile(void);

#endif /* TIMEUTILS_H_ */
