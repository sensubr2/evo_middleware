/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:  General OS translations
 * Filename:     trdefs.h
 * Author:       Leonard
 * Date Created: 12/04/01
 *
 * Modification History
 * Date:     $Date:   Sep 19 2002 16:01:18  $
 * Version:  $Revision:   1.0  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 *
 */ 
/*************************************************************************
*  File Description:  
	This is the first #include file in every .c module.
	Define your system here by uncommenting a corresponding
	#define and commenting out all others.
**************************************************************************/

#ifndef _TRDEFS_H_
#define _TRDEFS_H_

#ifdef __cplusplus
extern "C" {
#endif

/*****/
#define TM_TRECK_OS
/*****/
#define TM_LOG_MSG_SIZE        256

#ifdef TM_TRECK_OS
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trglobal.h"
#include "trproto.h"

/* verify that the user has at least version 2.3 of the Treck stack */
#ifndef TM_VERSION
#error "You must have at least version 2.3 of the Treck TCP/IP stack!"
#endif /* ! TM_VERSION */

#ifndef TM_SNMP_VERSION
#error "You must #define TM_SNMP_VERSION in your trsystem.h file!"
#endif /* ! TM_VERSION */

#if (TM_SNMP_VERSION != 1) && (TM_SNMP_VERSION != 2) && (TM_SNMP_VERSION != 3)
#error "Unsupported value for TM_SNMP_VERSION! Refer to your trsystem.h file."
#endif
    
#ifndef TM_SNMP_MIB
#error "You must #define TM_SNMP_MIB in your trsystem.h file!"
#endif /* ! TM_SNMP_MIB */

#define tm_snmp_log_msg0 tm_debug_log0
#define tm_snmp_log_msg1 tm_debug_log1
#define tm_snmp_log_msg2 tm_debug_log2
#define tm_snmp_log_msg3 tm_debug_log3
#define tm_snmp_log_msg4 tm_debug_log4

#ifdef TM_DEBUG_LOGGING
#define TM_SNMP_LOGGING
#endif /* TM_DEBUG_LOGGING */

#ifndef TM_LITTLE_ENDIAN
#define WORDS_BIGENDIAN
#endif /* !TM_LITTLE_ENDIAN */

#else /* !TM_TRECK_OS */
#define tm_snmp_log_msg0 tfSnmpLogMsg0
#define tm_snmp_log_msg1 tfSnmpLogMsg1
#define tm_snmp_log_msg2 tfSnmpLogMsg2
#define tm_snmp_log_msg3 tfSnmpLogMsg3
#define tm_snmp_log_msg4 tfSnmpLogMsg4
extern int tfSnmpLogMsg0(char * );
extern int tfSnmpLogMsg1(char * , unsigned long * );
extern int tfSnmpLogMsg2(char * , unsigned long * , unsigned long * );
extern int tfSnmpLogMsg3(char * , unsigned long * , unsigned long * , 
                         unsigned long * );
extern int tfSnmpLogMsg4(char * , unsigned long * , unsigned long * , 
                         unsigned long * , unsigned long * );
#endif /* !TM_TRECK_OS */

#ifdef TM_TRECK_OS

#define TM_SNMP_UP              1 /* interface ready to pass up packets */
#define TM_SNMP_DOWN            2 /* interface down */
#define TM_SNMP_TESTING         3 /* interface in test mode */
#define TM_SNMP_UNKNOWN         4 /* interface status can not be determined */
#define TM_SNMP_DORMANT         5 /* interface status dormant */
#define tm_snmp_bcpy(d,s,n)		tm_memcpy((d),(s),(n))
#define tm_snmp_memset(s,c,n)	tm_memset((s),(c),(n))
#define tm_snmp_memcmp(s,c,n)	tm_memcmp((s),(c),(n))
#define tm_snmp_memcpy(s,c,n)	tm_memcpy((s),(c),(n))
#define tm_snmp_strcpy(d,s)		tm_strcpy((d),(s))
#define tm_snmp_strncpy(d,s,n)	tm_strncpy((d),(s),(n))
#define tm_snmp_sendto			sal_sendto
#define tm_snmp_recvfrom		sal_recvfrom
#define tm_snmp_strlen			tm_strlen
#define tm_snmp_malloc			tm_malloc
#define tm_snmp_free			tm_free
#define tm_snmp_so_close		sal_closesocket
#define tm_snmp_bzero			tm_bzero
#define tm_snmp_strcmp			tm_strcmp
#define tm_snmp_isprint			tm_isprint
#define tm_snmp_sprintf			tm_sprintf
#define tm_snmp_strchr			tm_strchr
#define tm_snmp_log
#define TM_SNMP_MAIN			main
#ifndef tm_context
#define tm_context(x)           x
#endif /* tm_context */
#endif /* TRECK_OS */

#ifdef __cplusplus
}
#endif

#endif /* #ifndef _TRDEFS_H_ */
