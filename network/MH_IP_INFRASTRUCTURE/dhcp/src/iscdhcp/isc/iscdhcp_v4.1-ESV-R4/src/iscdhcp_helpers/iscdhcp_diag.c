/*
Copyright (c) {company} Limited 2012

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
{company} Limited and may not be used except in accordance with the terms
of the licence that you have entered into with {company} Limited.
Use of this material without an express licence from {company} Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
 */
/*
 * iscdhcp_diag.c contains the traces functions that overrides the opensource traces functions.
 */

#include "dhcpd.h"
#include <iscdhcp_diag.h>

#define ISC_CVT_BUF_MAX 1023

static char isc_mbuf [ISC_CVT_BUF_MAX + 1];
static char isc_fbuf [ISC_CVT_BUF_MAX + 1];

void log_fatal_ext(char * file, int line, const char * fmt, ... )
{
    va_list list;

    DIAG_DECLARE_FUNCTION(("log_fatal_ext"));

    do_percentm (isc_fbuf, fmt);

    /* %Audit% This is log output. %2004.06.17,Safe%
     * If we truncate we hope the user can get a hint from the log.
     */
    va_start (list, fmt);
    vsnprintf (isc_mbuf, sizeof isc_mbuf, isc_fbuf, list);
    va_end (list);

    ISCDHCP_DIAG_LOG_FATAL(("(F: %s, L: %d) %s",file, line, isc_mbuf));
}

int log_error_ext(char * file, int line, const char * fmt, ...)
{
  va_list list;

  DIAG_DECLARE_FUNCTION(("log_error_ext"));

  do_percentm (isc_fbuf, fmt);

  /* %Audit% This is log output. %2004.06.17,Safe%
   * If we truncate we hope the user can get a hint from the log.
   */
  va_start (list, fmt);
  vsnprintf (isc_mbuf, sizeof isc_mbuf, isc_fbuf, list);
  va_end (list);

  ISCDHCP_DIAG_LOG_ERROR(("(F: %s, L: %d) %s",file, line, isc_mbuf));

  return 0;
}

int log_info_ext(char * file, int line, const char *fmt, ...)
{
  va_list list;

  DIAG_DECLARE_FUNCTION(("log_info_ext"));

  do_percentm (isc_fbuf, fmt);

  /* %Audit% This is log output. %2004.06.17,Safe%
   * If we truncate we hope the user can get a hint from the log.
   */
  va_start (list, fmt);
  vsnprintf (isc_mbuf, sizeof isc_mbuf, isc_fbuf, list);
  va_end (list);

  ISCDHCP_DIAG_LOG_INFO(("(F: %s, L: %d) %s",file, line, isc_mbuf));

  return 0;
}

int log_debug_ext(char * file, int line, const char *fmt, ...)
{
  va_list list;

  DIAG_DECLARE_FUNCTION(("log_debug_ext"));

  do_percentm (isc_fbuf, fmt);

  /* %Audit% This is log output. %2004.06.17,Safe%
   * If we truncate we hope the user can get a hint from the log.
   */
  va_start (list, fmt);
  vsnprintf (isc_mbuf, sizeof isc_mbuf, isc_fbuf, list);
  va_end (list);

  ISCDHCP_DIAG_LOG_INFO(("(F: %s, L: %d) %s",file, line, isc_mbuf));

  return 0;
}
