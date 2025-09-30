#ifndef _LIGHTTPD_SYSTEMTIME_H_
#define _LIGHTTPD_SYSTEMTIME_H_

/*
Copyright (c) NDS Limited 2010

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*
 * Functions for lighttpd use.
 */


#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include <system_common.h>
#include <memman_api.h>
#include <log.h>
#include <systemtime.h>

#ifdef USE_SYSTEMTIME

void Lighttpd_SYSTEMTIME_strftime(SYSTEMTIME_CLOCK_CALENDAR input_st_cc,
                                  const char * format,
                                  char * output_buffer,
                                  size_t output_buffer_length,
                                  size_t * output_buffer_length_used);

int Lighttpd_SYSTEMTIME_strptime(const char * input_buffer,
                                 const char * format,
                                 SYSTEMTIME_CLOCK_CALENDAR * output_st_cc);

void Lighttpd_SYSTEMTIME_gmtime(SYSTEMTIME_TIMEDATE input_st_td,
                                SYSTEMTIME_CLOCK_CALENDAR * output_st_cc);

void Lighttpd_SYSTEMTIME_mktime(SYSTEMTIME_CLOCK_CALENDAR input_st_cc,
                                SYSTEMTIME_TIMEDATE * output_st_td);

void Lighttpd_SYSTEMTIME_localtime(SYSTEMTIME_TIMEDATE input_st_td,
                                   SYSTEMTIME_CLOCK_CALENDAR * output_st_cc);

#if 0 /*commented as no longer used*/
void Lighttpd_SYSTEMTIME_time(SYSTEMTIME_TIMEDATE * output_st_td);

void Lighttpd_SYSTEMTIME_Fix_Posix_Time_Diff(SYSTEMTIME_TIMEDATE * timetochange);
#endif /*0*/

#endif
#endif
