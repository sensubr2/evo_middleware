/*****************************************************************************
*  Copyright (c) 2004-2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EPGServices
*  Task/Module Name    :  EPGServices
*  File Name           :  debuglog.h
*  Author              :  ibriskma
*  Originated          :  2005/04/04 14:22:36 GMT
*
******************************************************************************/

#ifndef _DEBUGLOG_INC
#define _DEBUGLOG_INC
#ifdef ENABLE_LP64_SUPPORT // major :This is function address can never be ignored-warning
#define UNUSED_ARG(a) {if (a) {};}
#else
#define UNUSED_ARG(a) {if (&a) {};}
#endif

#if(defined PSC_ENTRY_EXIT_DBG && defined PSC_SERIAL_DEBUG)
#define PSC_ENTRY_DBG PSC_DEBUGLOGF 
#define PSC_EXIT_DBG PSC_DEBUGLOGF
#else
#define PSC_ENTRY_DBG(s) (void)0
#define PSC_EXIT_DBG(s) (void)0
#endif

#ifdef PSC_SERIAL_DEBUG
#define PSC_DEBUG_DBG PSC_DEBUGLOGF
#define PSC_ERROR_DBG PSC_DEBUGLOGF
#else
#define PSC_DEBUG_DBG(s) (void)0
#define PSC_ERROR_DBG(s) (void)0
#endif

/* When defined, builds serial debug mechanism into the PSC light.   */
/* This is currently used for live tuning debug.                     */
#ifdef PSC_SERIAL_DEBUG

int PSC_debuglogf(const char *, ...);

#define PSC_DEBUGLOGF(s) PSC_debuglogf s

#else /* !PSC_SERIAL_DEBUG */

#define PSC_DEBUGLOGF(s) (void)0

#endif /* !PSC_SERIAL_DEBUG */

#define PSC_DEBUGLOGIF(x, y) { if (x != XSTATUS_OK) PSC_DEBUGLOGF(y); }

#define PSC_DEBUGLOGF_RETURN_ERROR(s, err)\
{\
PSC_DEBUGLOGF(s);\
return err;\
}

#define PSC_DEBUGLOGF_IF_ERROR_RETURN(s, err)\
if (err != XSTATUS_OK)\
{\
PSC_DEBUGLOGF(s);\
return err;\
}

#define PSC_DEBUGLOGF_IF_ERROR(s, err)\
if (err != XSTATUS_OK)\
{\
PSC_DEBUGLOGF(s);\
}

#endif /* DEBUGLOG_INC */
