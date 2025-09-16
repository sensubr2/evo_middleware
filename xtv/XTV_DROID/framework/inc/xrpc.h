/*****************************************************************************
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
******************************************************************************/

#ifndef XRPC_H_
#define XRPC_H_

/**********************************************************/
/*        INCLUDE FILES        */
/**********************************************************/

/* system include files */
/*#include <stdio.h>*/
#include "xtvser_common.h"
/* application include files */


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
	XRPC_STATUS_ERROR,	/* general error */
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
/* logging - use XDEBUG */

/* Define a group ID for all XRPC (and XOBJECT) files */
#define XRPC_XDEBUG_GROUP_ID XDEBUG_G_XRPC 

typedef enum _XRPC_XDEBUG_FILE_ID {
	
	XRPC_XDEBUG_FILE_ID_XRPC = 1,		/* XRPC.c */
	XRPC_XDEBUG_FILE_ID_XRPGEN,			/* For generated XRPC wrappers */
	XRPC_XDEBUG_FILE_ID_XRPC_MODULES,	/* XRPC_modules_main.c*/
	XRPC_XDEBUG_FILE_ID_XOBJECT		/* For XOBJECT module */

} XRPC_XDEBUG_FILE_ID;



/**********************************************************/

/* XRPC function type */
typedef XRPC_STATUS (XRPC_FUNC_TYPE) (int paramsLen_, void *params_,int *replyParamsLen_, void *replyParams_);

#define XRPC_MAX_ARG_LIST_SIZE		(5120) /* max call argument list size */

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


#if defined(XTVSER_CONFIG_CPU_LITTLE_ENDIAN) && defined(XTVSER_CONFIG_CPU_BIG_ENDIAN)
#error Defined both little and big endian in XTVSER_COMMON.H
#endif

#if !defined(XTVSER_CONFIG_CPU_LITTLE_ENDIAN) && !defined(XTVSER_CONFIG_CPU_BIG_ENDIAN)
#error Defined neither little nor big endian in XTVSER_COMMON.H
#endif


#ifdef XTVSER_CONFIG_CPU_LITTLE_ENDIAN
#define XRPC_HOST_ENDIAN XRPC_LITTLE_ENDIAN
#else
#define XRPC_HOST_ENDIAN XRPC_BIG_ENDIAN
#endif      /*XTVSER_CONFIG_CPU_LITTLE_ENDIAN */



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

/* SnigdhaD :The  changes have been done to support Xapp on XTV versions that have been merged with DVRLite  branch now*/
XRPC_STATUS XRPC_Init(void);
/*
 * DESCRIPTION: init  XRPC module.Currently It is doing nothing and returns just OK.
 *
 * RETURNS: XRPC_STATUS values
  */
  /*===========================================================================*/
XRPC_STATUS XRPC_Shut(void);
/*
 * DESCRIPTION: shut XRPC module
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
/***************************************************************************************************************/
/* SnigdhaD :The below changes have been done to support Xapp on XTV versions that have been merged with DVRLite  branch now*/
XRPC_STATUS XRPC_MODULES_Init(void);
/*
 * DESCRIPTION: Init  XRPC module.Currently It is doing nothing and returns just OK.
 *
 * RETURNS: XRPC_STATUS values
 *
 * PARAMETERS:
 */
/*===========================================================================*/
XRPC_STATUS XRPC_GetMessageBuffer
(
 char **msgBuffer /* out parameter -- the buffer returned by this function. Must be a valid address! */
 );
/*!<
  \Description: Acquire a buffer on which to serialize argument lists of
  \		an XRPC function call.  This function is called only by XRPC generated code.
  \Returns: XRPC_STATUS_OK.  This function does not fail, but if there
  \		is no available buffer it will wait until one is released.
\*===========================================================================*/


/*===========================================================================*/
XRPC_STATUS XRPC_ReleaseMessageBuffer
(
 char *msgBuffer /* An XRPC message buffer previously acquired by XRPC_GetMessageBuffer() */
 );
/*!<
  \Description: Release an XRPC buffer previously acquired by XRPC_GetMessageBuffer()
  \		This function is called only by XRPC generated code, when it is done using
  \		the buffer.
  \Returns: XRPC_STATUS_OK.  This function does not fail.
\*===========================================================================*/

/* SnigdhaD :The below functions have been written to support Xapp on XTV versions that have been merged with DVRLite  branch now*/
/******************************************************************************************************************/
XRPC_STATUS XRPC_Init_PVR(void);
/*
 * DESCRIPTION: Does the actual initialization of XRPC module.Actually the code from XRPC_Init has been to this function now.
 *
 * RETURNS: XRPC_STATUS values
  */
/*===========================================================================*/
XRPC_STATUS XRPC_MODULES_Init_PVR(void);
/*
 * DESCRIPTION: Registers the modules in the table and calls the 
 * init function per each module generated in the RPC.
* Actually the code of  XRPC_MODULES_Init have been moved to this function.
 *
 * RETURNS: XRPC_STATUS values
 *
 * PARAMETERS:
 */
 /*===========================================================================*/
XRPC_STATUS XRPC_StopDeviceActivity(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,XSTOP_DEVICE_REASON reason,XINIT_STOP_DEVICE_CALLBACK  cb_func,XULONG compTag);
/**
  @brief Stop activity on a specific device.Currently it does nothing .

  @param[in] hDevice	The stopped device
  @param[in] reason		The reason for stopping the device
  @param[in] cb			A callback function to call at completetion, in case this StopDeviceActivity function is asynchronous.
  @param[in] tag		Should be sent as a parameter to the above cb. For the caller-use.

  @return  XSTATUS_OK  Upon successful completion.
  @return  Other XSTATUS value if an error occurred.
*/
/*===========================================================================*/


XRPC_STATUS XRPC_MODULES_StopDeviceActivity(XDEVMAN_LOGICAL_DEVICE_HANDLE	hDevice,XSTOP_DEVICE_REASON	reason,XINIT_STOP_DEVICE_CALLBACK cb_func,XULONG compTag);

/**
  @brief Stop activity on a specific device.Currently it does nothing .

  @param[in] hDevice	The stopped device
  @param[in] reason		The reason for stopping the device
  @param[in] cb			A callback function to call at completetion, in case this StopDeviceActivity function is asynchronous.
  @param[in] tag		Should be sent as a parameter to the above cb. For the caller-use.

  @return  XSTATUS_OK  Upon successful completion.
  @return  Other XSTATUS value if an error occurred.
*/
/*===========================================================================*/


XRPC_STATUS XRPC_MODULES_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode, 
								   _in_ XSYSTEM_MODE_ACTION action, 
								   _in_ XINIT_CHANGE_MODE_CALLBACK cb, 
								   _in_ XULONG tag);

/*!<
  \Description: Start specific mode in XRPC_Modules.Currently this function just calls XRPC_Init_PVR if mode is SYSTEM_MODE_FULL_PVR and action is E_XMODE_ACTION_RUN.
  \Parameters:
      \- mode : The required mode to start
      \- action : The required action
      \- cb : A callback function to call at completetion, in case this EnterMode function is asynchronous.
      \- tag : Should be sent as a parameter to the above cb. For the caller-use.
\Returns: X_OK if everything is OK, X_ERROR in another case
\*===========================================================================*/

XRPC_STATUS XRPC_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode, 
								   _in_ XSYSTEM_MODE_ACTION action, 
								   _in_ XINIT_CHANGE_MODE_CALLBACK cb, 
								   _in_ XULONG tag);

/*!<
  \Description: Start specific mode in XRPC.Currently this function just calls XRPC_Init_PVR if mode is SYSTEM_MODE_FULL_PVR and action is E_XMODE_ACTION_RUN.
  \Parameters:
      \- mode : The required mode to start
      \- action : The required action
      \- cb : A callback function to call at completetion, in case this EnterMode function is asynchronous.
      \- tag : Should be sent as a parameter to the above cb. For the caller-use.
\Returns: X_OK if everything is OK, X_ERROR in another case
\*===========================================================================*/


#ifdef __cplusplus
}
#endif

#endif /*XRPC_H_*/
