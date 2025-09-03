/***************************************************************************
 *     Copyright (c) 2005, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: $
 * $brcm_Revision: $
 * $brcm_Date:$
 *
 * Module Description: This file was obtained from NDS.
 * 
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  XTV
 *  Task/Module Name    :
 *  File Name           :
 *  Author              :
 *  Originated          :
 *
 *  Description         : XRPC definitions for XRPC server and client
 *
 * 
 * Revision History:
 *
 * $brcm_Log: $
 *
 *
 ***************************************************************************/
#ifndef XRPC_H_
#define XRPC_H_

/**********************************************************/
/*        INCLUDE FILES        */
/**********************************************************/

/* system include files */
/*#include <stdio.h>*/
/* #include "XTVSer_common.h" */
/* application include files */

#define XRPC_BASE_ERROR_VALUE 256

#ifdef __cplusplus
extern "C" {
#endif

/**********************************************************/
/*        GLOBAL DEFINITIONS        */
/**********************************************************/

typedef unsigned int XRPC_STATUS; /* XRPC functions return status */

typedef enum
{
	XRPC_STATUS_OK = 0,
	XRPC_STATUS_ERROR = XRPC_BASE_ERROR_VALUE,	/* general error */
	XRPC_STATUS_BAD_PARAM, /* illegal parameter */
	XRPC_TOO_MANY_IF, /* too many interfaces already registered */
	XRPC_STATUS_IF_UNDEFINED,	/* interface undefined */
	XRPC_STATUS_IF_EXISTS,	/* interface already defined */
	XRPC_STATUS_FUNC_UNDEFINED, /* function undefined */
	XRPC_STATUS_ARGLIST_OV, /* call argument list is too long */
	XRPC_STATUS_COMM_ERROR,	/* communication error */
	XRPC_STATUS_COMM_OV,	/* communication buffers overflow */
	XRPC_STATUS_COMM_TIMEOUT	/* communication timeout */
} XRPC_STATUS_VALUES;


/**********************************************************/
/* logging - platform dependant */

#if defined(__ghs) /* Green Hills Multi */
#define XRPC_LOG(msg)		printf msg

#elif defined(_MSC_VER) /* Windows */
#define XRPC_LOG(msg)		/* null */

#else /* other compiler */
#define XRPC_LOG(msg)		printf msg

#endif

/*#define XRPC_SERVER_LOG(X)  Xlog_Print##X;*/
/*#define XRPC_CLIENT_LOG(X)  printf##X;*/
#define XRPC_SERVER_LOG(X)  printf X /* null */
#define XRPC_CLIENT_LOG(X)  /* null */

/**********************************************************/

/* XRPC function type */
typedef XRPC_STATUS (XRPC_FUNC_TYPE) (int paramsLen_, void *params_,int *replyParamsLen_, void *replyParams_);

#define XRPC_MAX_ARG_LIST_SIZE		(4096) /* max call argument list size */

#define XRPC_SERVER_ID_ANY	0 /* destination server for remote calls can be any server */

/* XRPC remote function call flags */
#define XRPC_CALL_ASYNC		0x01 /* asynchronous call - do not wait for reply */


/**********************************************************/
/* memory buffers copy functions - platform dependant */

#if defined(__ghs) /* Green Hills Multi */
#define	XRPC_CLIENT_MEMCPY		memcpy
#define XRPC_SERVER_MEMCPY		memcpy

#elif defined(_MSC_VER) /* Windows */
#define	XRPC_CLIENT_MEMCPY		memcpy
#define XRPC_SERVER_MEMCPY		memcpy

#else /* other compiler */
#define	XRPC_CLIENT_MEMCPY		memcpy
#define XRPC_SERVER_MEMCPY		memcpy

#endif


/**********************************************************/
/* byte order (big/little endian) - platform dependant */

#define XRPC_LITTLE_ENDIAN		0
#define XRPC_BIG_ENDIAN		1
/*

#if defined(XTVSER_CONFIG_CPU_LITTLE_ENDIAN) && defined(XTVSER_CONFIG_CPU_BIG_ENDIAN)
#error Defined both little and big endian in XTVSER_COMMON.H
#endif

#if !defined(XTVSER_CONFIG_CPU_LITTLE_ENDIAN) && !defined(XTVSER_CONFIG_CPU_BIG_ENDIAN)
#error Defined neither little nor big endian in XTVSER_COMMON.H
#endif
*/

/*#ifdef XTVSER_CONFIG_CPU_LITTLE_ENDIAN*/
/*#define XRPC_HOST_ENDIAN XRPC_LITTLE_ENDIAN*/
/*#else*/
#define XRPC_HOST_ENDIAN XRPC_BIG_ENDIAN
/*#endif*/      /*XTVSER_CONFIG_CPU_LITTLE_ENDIAN */



/* byte order conversion from this host byte order to big or little */
#if (XRPC_HOST_ENDIAN == XRPC_LITTLE_ENDIAN)
#define XRPC_BYTES_TO_LITTLE_ENDIAN(startPtr, elSize, numEls)		/* null */
#define XRPC_BYTES_TO_BIG_ENDIAN(startPtr, elSize, numEls)		XRemoteMsg_TransposeBytes(startPtr, elSize, numEls)
#else /* big endian */
#define XRPC_BYTES_TO_LITTLE_ENDIAN(startPtr, elSize, numEls)		XRemoteMsg_TransposeBytes(startPtr, elSize, numEls)
#define XRPC_BYTES_TO_BIG_ENDIAN(startPtr, elSize, numEls)		/* null */
#endif /* big endian */

/* for optimization on Pace boxes we choose to communicate in big endian */
#define XRPC_COMM_ENDIAN		XRPC_BIG_ENDIAN

/* byte order conversion from this host byte order to decided communication byte order -
 * if host endian differs frrom communication endian - transpose bytes when sending and receiving
 */
#if (XRPC_HOST_ENDIAN != XRPC_COMM_ENDIAN)
#define	XRPC_BYTES_TO_NET_ENDIAN(startPtr, elSize, numEls)		XRemoteMsg_TransposeBytes(startPtr, elSize, numEls)
#define	XRPC_BYTES_FROM_NET_ENDIAN(startPtr, elSize, numEls)	XRemoteMsg_TransposeBytes(startPtr, elSize, numEls)
#else /* same endians */
#define	XRPC_BYTES_TO_NET_ENDIAN(startPtr, elSize, numEls)		/* null */
#define	XRPC_BYTES_FROM_NET_ENDIAN(startPtr, elSize, numEls)	/* null */
#endif /* same endians */


/**********************************************************/
/*        FUNCTIONS        */
/**********************************************************/

/**********************************************************/
XRPC_STATUS XRPC_Init(void);
XRPC_STATUS XRPC_Shut(void);
/*
 * DESCRIPTION: init/shut XRPC module
 *
 * RETURNS: XRPC_STATUS values
 *
 * PARAMETERS:
 *	port - the communication port
 */


/**********************************************************/
XRPC_STATUS XRPC_SetCallerID(int callerID);
XRPC_STATUS XRPC_GetCallerID(int * callerID);
/*
 * DESCRIPTION: set/get my caller ID for remote calls
 *
 * RETURNS: XRPC_STATUS values
 *
 * PARAMETERS:
 */


/**********************************************************/
XRPC_STATUS XRPC_SetServerID(int serverID);
XRPC_STATUS XRPC_GetServerID(int * serverID);
/*
 * DESCRIPTION: set/get destination server ID for remote calls, or XRPC_SERVER_ID_ANY for any server
 *
 * RETURNS: XRPC_STATUS values
 *
 * PARAMETERS:
 */


/**********************************************************/
XRPC_STATUS XRPC_SetCallTimeout(int timeout);
XRPC_STATUS XRPC_GetCallTimeout(int * timeout);
/*
 * DESCRIPTION: set/get remote calls waiting for reply timeout (millisecs)
 *
 * RETURNS: XRPC_STATUS values
 *
 * PARAMETERS:
 */


/**********************************************************/
XRPC_STATUS XRPC_RegisterInterfaceFunctions(int interfaceID, int numFunctions, XRPC_FUNC_TYPE *funcTable[]);
XRPC_STATUS XRPC_UnregisterInterfaceFunctions(int interfaceID);
/*
 * DESCRIPTION: register/unregister an interface function table to receive XRPC calls
 *
 * RETURNS: XRPC_STATUS values
 *
 * PARAMETERS:
 *	interfaceID - interface ID - any int >= 1
 *	numFunctions - number of function pointers in function table
 *	funcTable - pointer to function table
 */


/**********************************************************/
XRPC_STATUS XRPC_SetEventNotifyFunction(int interfaceID, XRPC_FUNC_TYPE * func);
XRPC_STATUS XRPC_UnsetEventNotifyFunction(int interfaceID);
/*
 * DESCRIPTION: set/unset XRPC event handling function for asynchronous events from a remote server
 *
 * RETURNS: XRPC_STATUS values
 *
 * PARAMETERS:
 *	interfaceID - interface ID - any int >= 1
 *	func - pointer to event handling function
 */


/**********************************************************/
XRPC_STATUS XRPC_CallRemoteFunction(int interfaceID, int funcID, int argListLen, char *argList,  int *replyArgListLen, char *replyArgList);
/*
 * DESCRIPTION: call a remote server function
 *
 * RETURNS: XRPC_STATUS values
 *
 * PARAMETERS:
 *	interfaceID - interface ID - any int >= 1
 *	funcID - number of the function in the interface function table
 *	argListLen - function arguments list len
 *	argList - arg list data
 *	flags - call flags (as defined above)
 */


/**********************************************************/
XRPC_STATUS XRPC_SendRemoteEvent(int interfaceID, int eventDataLen, char *eventData);
/*
 * DESCRIPTION: send an event to a remote client - the client event handling function will be called
 *
 * RETURNS: XRPC_STATUS values
 *
 * PARAMETERS:
 *	interfaceID - interface ID - any int >= 1
 *	eventDataLen - event arguments list len
 *	eventData - event data
 */


/**********************************************************/
void XRPC_TransposeBytes(char * startPtr, int elSize, int numEls);
/*
 * DESCRIPTION: Transpose bytes in place in a variable (or each variable in array)
 * Useful for little/big endian byte order conversions.
 *
 * RETURNS: void
 *
 * PARAMETERS:
 *	startPtr - variable or array of variables start address
 *	elSize - element size (usually sizeof())
 *	numEls - number of elements in the array (1 for single variable)
 */


void Xlog_Print( const char *format, ...);


#ifdef __cplusplus
}
#endif

#endif /*XRPC_H_*/
