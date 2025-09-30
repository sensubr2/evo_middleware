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
 * iscdhcp_diag.h contains the declaration of trace functions and macros that overrides the opensource trace functions.
 */

#ifndef _ISCISCDHCP_DIAG_H_
#define _ISCISCDHCP_DIAG_H_

#include <dhcp_common.h>
#include <diag_log.h>

extern DIAG_LOG_uiSegmentId_t g_ISCDHCP_diag_seg;

/* Macros */
#define ISCDHCP_DIAG_LOG_DECLARE(msg)    DIAG_DECLARE_FUNCTION(msg);
#define ISCDHCP_DIAG_LOG_FN_ENTRY(msg)   DIAG_DECLARE_FUNCTION(msg); do{DIAG_LOG_FN_ENTRY(g_ISCDHCP_diag_seg);}while(0)
#define ISCDHCP_DIAG_LOG_FN_EXIT(value)  do{DIAG_LOG_FN_EXIT(g_ISCDHCP_diag_seg, value);}while(0)
#define ISCDHCP_DIAG_LOG_PARAMS(msg)     do{DIAG_LOG_PARAMS(g_ISCDHCP_diag_seg, msg);}while(0)
#define ISCDHCP_DIAG_LOG_RETURN(msg)     do{DIAG_LOG_RETURN(g_ISCDHCP_diag_seg, msg);}while(0)
#define ISCDHCP_DIAG_LOG_INFO(msg)       do{DIAG_LOG_INFO(g_ISCDHCP_diag_seg, msg);}while(0)
#define ISCDHCP_DIAG_LOG_EVENT(msg)      do{DIAG_LOG_EVENT(g_ISCDHCP_diag_seg, msg);}while(0)
#define ISCDHCP_DIAG_LOG_WARN(msg)       do{DIAG_LOG_WARN(g_ISCDHCP_diag_seg, msg);}while(0)
#define ISCDHCP_DIAG_LOG_ERROR(msg)      do{DIAG_LOG_ERROR(g_ISCDHCP_diag_seg, msg);}while(0)
#define ISCDHCP_DIAG_LOG_FATAL(msg)      do{DIAG_LOG_FATAL(g_ISCDHCP_diag_seg, msg);}while(0)
/**/

void iscdhcp_log_fatal (const char * fmt, ... );
int iscdhcp_log_error (const char * fmt, ...);
int iscdhcp_log_info (const char *fmt, ...);
int iscdhcp_log_debug (const char *fmt, ...);

void log_fatal_ext(char * file, int line, const char * fmt, ... );
int log_error_ext(char * file, int line, const char * fmt, ...);
int log_info_ext(char * file, int line, const char *fmt, ...);
int log_debug_ext(char * file, int line, const char *fmt, ...);

#define iscdhcp_log_fatal(x,...)          log_fatal_ext(__FILE__,__LINE__,x,## __VA_ARGS__)
#define iscdhcp_log_error(x,...)          log_error_ext(__FILE__,__LINE__,x,## __VA_ARGS__)
#define iscdhcp_log_info(x,...)           log_info_ext(__FILE__,__LINE__,x,## __VA_ARGS__)
#define iscdhcp_log_debug(x,...)          log_debug_ext(__FILE__,__LINE__,x,## __VA_ARGS__)

#endif
