/* LICENSE_CODE JGPL */
/* SYNC: rg/pkg/util/rg_error.h <-> project/tools/util/rg_error.h */

#ifndef _RG_ERROR_H_
#define _RG_ERROR_H_

#define OS_INCLUDE_STDARG
#include <os_includes.h>
#include <cc_config.h>

#if !defined(__KERNEL__)
#include <stdio.h>
#endif

/* XXX - temporary, until we will have a glue layer for rg_error in mgt, which
 * will combine OpenRG's log entities with rg_error raw layer */
#include <log_entity_id.h>

#define RG_ERROR_MAX_SIZE 1024

#define LLEVEL_MASK 0xf

#define LNONE 0u /* Must be 0 */
#define LEMERG 1u
#define LALERT 2u
#define LCRIT 3u
#define LERR 4u
#define LWARNING 5u
#define LNOTICE 6u
#define LINFO 7u
#define LDEBUG 8u

/* From here on it acts as a bit field. */
#define LFLAGS_MASK 0xf00u
#define LCONSOLE 0x100u
#define LDOEXIT 0x200u
#define LDOREBOOT 0x400u

#define LDONT_FILTER 0x1000u /* Don't filter the event (ignore its priority) */
#define LNO_PREFIX 0x2000u /* Don't add level prefix to messages */

/* 16 most significant bits are user defined */
#define LUSER_MASK 0xffff0000u

typedef unsigned int rg_error_level_t;

#define LEXIT (LCRIT | LDOEXIT | LCONSOLE)
#define LPANIC (LEMERG | LDOEXIT | LCONSOLE)
#define LWARN LWARNING

/* implementation */
#include "mw_log.h"

#ifdef __KERNEL__
extern int (*rg_error_logdev_hook)(char *msg, int exact_len);
#else
/* Sets output fd for rg_error, returns old output */
FILE *rg_error_default_output_set(FILE *fp);
#endif

#endif

