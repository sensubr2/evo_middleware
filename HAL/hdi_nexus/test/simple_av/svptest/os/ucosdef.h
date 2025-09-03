/***************************************************************************
 *     Copyright (c) 2005-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: ucosdef.h $
 * $brcm_Revision: M3_NDS_HDI4/1 $
 * $brcm_Date: 2/10/09 11:21a $
 *
 * Module Description: This file was obtained from NDS.
 *  Copyright (C) 2004  : NDS Ltd.
 * 
 * P R O P R I E T A R Y        C O N F I D E N T I A L
 * 
 * The copyright of this document is vested in NDS Ltd. without whose prior
 * written permission its contents must not be published,adapted
 * or reproduced in any form or disclosed or issued to any third party.
 * 
 * ===========================================================================
 * Purpose: XTV Porting layer for Linux header file
 *                    			                    
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/test/simple_av/svptest/os/ucosdef.h $
 * 
 * M3_NDS_HDI4/1   2/10/09 11:21a agadre
 * CSP208604: Add SVP Harmonizer within our build system.
 * 
 * yonglu_97454_NDS_HDI4/1   11/15/07 2:57p yonglu
 * CSP142245:
 *
 *
 ***************************************************************************/
#ifndef __UCOSDEF_H__
#define __UCOSDEF_H__

#ifdef __cplusplus
extern "C" {
#endif

/*
#include <pthread.h>
*/
#include <stdio.h>
#include <errno.h>
#include <assert.h>

/* for debugging */
/*
extern pthread_mutex_t __out_mutex;
*/

#define THREE_NOPS asm("nop; nop; nop;")
#ifdef DEBUG
/*
#define DebugOut(format, ...) { pthread_mutex_lock(&__out_mutex); fprintf(stderr, "[%lu/%u]"format , pthread_self() , getpid() , ## __VA_ARGS__); pthread_mutex_unlock(&__out_mutex); }
#define DebugOut2(format, ...) { pthread_mutex_lock(&__out_mutex); fprintf(stderr, format , ## __VA_ARGS__); pthread_mutex_unlock(&__out_mutex); }
#define ErrorOut(strng) { pthread_mutex_lock(&__out_mutex); perror(strng); pthread_mutex_unlock(&__out_mutex); }
*/

#else /* ! DEBUG */
#define DebugOut(format, ...)
#define DebugOut2(format, ...)
#define ErrorOut(strng)

#endif /* DEBUG */

/* Key for semaphores and message queues */
#define IPC_KEY 0x99887766

/* Name task entry point */
#if 1
typedef void NDS_OS_MAIN_FUNCTION (void *);       /* typedef for declaration of task entry point */
#else
#define NDS_OS_MAIN_FUNCTION tTaskMain
#endif
/* Minimal priority level for verifier threads */
#define MIN_PRIORITY 0

/* Defines for ndcport.h */
#define NCHAR   char
#define NUCHAR  unsigned char
#define NUSHORT unsigned short
#define NBOOL   int
#define NHANDLE unsigned long

#ifndef USHORT
#define USHORT  unsigned short
#endif
#ifndef BYTE
#define BYTE    unsigned char
#endif

#ifndef NDS_BYTE
#define NDS_BYTE BYTE
#endif

#ifndef NDS_ULONG
#define NDS_ULONG unsigned long
#endif

#ifndef NDS_USHORT
#define NDS_USHORT unsigned short
#endif

#ifndef NDS_BOOLEAN
#define NDS_BOOLEAN NBOOL
#endif

#define NSTATUS  int
#define NERRFLAG unsigned long
#define NWFAR
#define NWEXPORT

#ifndef NDS_STATUS
#define NDS_STATUS NSTATUS
#endif

#define NDATA    unsigned char*

#ifndef STATUS_OK
#define STATUS_OK 0
#endif /* !STATUS_OK */
#ifndef STATUS_FAIL
#define STATUS_FAIL -1
#endif /* !STATUS_FAIL */

#ifdef __cplusplus
}
#endif

#endif /* __UCOSDEF_H__ */
