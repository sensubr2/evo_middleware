/*
Copyright (c) NDS Limited 2012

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
 * iscdhcp_systemtime.h contains the declaration of time functions that overrides the opensource time functions.
 */

#ifndef _ISCDHCP_SYSTEMTIME_H_
#define _ISCDHCP_SYSTEMTIME_H_


#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include <system_common.h>
#include <memman_api.h>
#include <systemtime.h>
#include <iscdhcp_diag.h>

#ifdef USE_SYSTEMTIME

void Iscdhcp_SYSTEMTIME_strftime(SYSTEMTIME_CLOCK_CALENDAR input_st_cc,
                                 const char * format,
                                 char * output_buffer,
                                 size_t output_buffer_length,
                                 size_t * output_buffer_length_used);

int Iscdhcp_SYSTEMTIME_strptime(const char * input_buffer,
                                const char * format,
                                SYSTEMTIME_CLOCK_CALENDAR * output_st_cc);

void Iscdhcp_SYSTEMTIME_gmtime(SYSTEMTIME_TIMEDATE input_st_td,
                               SYSTEMTIME_CLOCK_CALENDAR * output_st_cc);

void Iscdhcp_SYSTEMTIME_mktime(SYSTEMTIME_CLOCK_CALENDAR input_st_cc,
                               SYSTEMTIME_TIMEDATE * output_st_td);

void Iscdhcp_SYSTEMTIME_localtime(SYSTEMTIME_TIMEDATE input_st_td,
                                  SYSTEMTIME_CLOCK_CALENDAR * output_st_cc);

void Iscdhcp_SYSTEMTIME_time(SYSTEMTIME_TIMEDATE * output_st_td);

#endif
#endif
