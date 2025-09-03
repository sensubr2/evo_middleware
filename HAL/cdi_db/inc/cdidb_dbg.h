/*****************************************************************************
*  Copyright (c) 2010  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EVO
*  Task/Module Name    :  CDI DB Debug file
*  File Name           :  cdidb_dbg.h
*  Author              :  Karthik S
*  Originated          :  19/11/2010
*
*  Description         :  Configuration file for enabling the debug logs of 
*                         CDI Device Broker
******************************************************************************/
#ifndef __CDIDB_DBG_H__
#define __CDIDB_DBG_H__


#ifndef RELEASE_BUILD_TO_CUSTOMER
#include <assert.h>
void cdidb_log(int loglevel,const char *function, int line, char *msg,...);
#endif

typedef enum 
{
	CDIDB_LOG_FUNCTION_ENTRY = 0x01,
	CDIDB_LOG_FUNCTION_EXIT  = 0x02,
	CDIDB_LOG_DEBUG_MSG      = 0x04,
	CDIDB_LOG_WARNING        = 0x08,
	CDIDB_LOG_ERROR          = 0x10,
	CDIDB_LOG_FATAL          = 0x20
}CDIDB_LOG_LEVEL;

#define CDIDB_LOG_BUFFER_LENGTH  256

#ifndef RELEASE_BUILD_TO_CUSTOMER
#define CDIDB_DEBUG_ENABLED

#define CDIDB_FATAL_LOGS
#define CDIDB_ERROR_LOGS
#define CDIDB_TRACE_LOGS
#define CDIDB_DEBUG_LOGS
#endif

/* Fatal logs */
#ifdef CDIDB_FATAL_LOGS
#define CDIDB_FATAL(msg...) cdidb_log (CDIDB_LOG_FATAL,__FUNCTION__,__LINE__,msg)
#define CDIDB_ASSERT() assert(0)
#else
#define CDIDB_FATAL(msg...)  
#define CDIDB_ASSERT()  
#endif


/* Error Logs */
#ifdef CDIDB_ERROR_LOGS
#define CDIDB_ERROR(msg...) cdidb_log (CDIDB_LOG_ERROR,__FUNCTION__,__LINE__,msg)
#else
#define CDIDB_ERROR(msg...) 
#endif

/* Debug logs */
#ifdef CDIDB_DEBUG_LOGS
#define CDIDB_DBG(msg...) cdidb_log (CDIDB_LOG_DEBUG_MSG,__FUNCTION__,__LINE__,msg)
#else
#define CDIDB_DBG(msg...) 
#endif

/* Trace logs */
#ifdef CDIDB_TRACE_LOGS
#define CDIDB_ENTRY(msg...) cdidb_log (CDIDB_LOG_FUNCTION_ENTRY,__FUNCTION__,__LINE__,msg)
#define CDIDB_EXIT(msg...)  cdidb_log (CDIDB_LOG_FUNCTION_EXIT,__FUNCTION__,__LINE__,msg)
#else
#define CDIDB_ENTRY(msg...)
#define CDIDB_EXIT(msg...) 
#endif


#define CDIDB_MALLOC malloc
#define CDIDB_FREE   free
#define CDIDB_OPEN   open
#define CDIDB_CLOSE  close

#endif

