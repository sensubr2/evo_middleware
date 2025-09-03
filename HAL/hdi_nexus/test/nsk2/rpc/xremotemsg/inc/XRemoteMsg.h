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
 *  Author              : Dany K., Jan 2002
 *  Originated          :
 *
 *  Description         :  Send/receive messages to remote box API
 *
 *
 * Revision History:
 *
 * $brcm_Log: $
 *
 *
 ***************************************************************************/
#ifndef XREMOTE_MSG_H_
#define XREMOTE_MSG_H_

#include "XtvTypes.h"

#define XREMOTE_MSG_DATA_LEN  (256 - sizeof(XUSHORT) - sizeof(XUCHAR))
typedef struct _XREMOTE_MSG
{
	XUSHORT		len;
	XUCHAR		isLast;
	XUCHAR		data[XREMOTE_MSG_DATA_LEN];
} XREMOTE_MSG;

#ifndef _XREMOTEMSG_H_
#define _XREMOTEMSG_H_

/**********************************************************/
/*        INCLUDE FILES        */
/**********************************************************/

/* system include files */
/*#include <stdio.h>*/

/* application include files */


#ifdef __cplusplus
extern "C" {
#endif

/**********************************************************/
/*        GLOBAL DEFINITIONS        */
/**********************************************************/

typedef unsigned int XRMSG_STATUS; /* XRMSG functions return status */

typedef enum
{
	XRMSG_STATUS_OK = 0,
	XRMSG_STATUS_ERROR,	/* general error */
	XRMSG_STATUS_BAD_PARAM, /* illegal parameter */
	XRMSG_STATUS_COMM_ERROR,	/* communication error */
	XRMSG_STATUS_COMM_OV,	/* communication buffers overflow */
	XRMSG_STATUS_COMM_TIMEOUT	/* communication timeout */
} XRMSG_STATUS_VALUES;


/**********************************************************/
/* byte order (big/little endian) - platform dependant */

#define XRMSG_LITTLE_ENDIAN		0
#define XRMSG_BIG_ENDIAN		1

#if defined(_MSC_VER) /* Windows */
#define XRMSG_HOST_ENDIAN		XRMSG_LITTLE_ENDIAN

#elif defined(__ghs) /* Green Hills Multi */
#ifdef __LittleEndian
#define XRMSG_HOST_ENDIAN		XRMSG_LITTLE_ENDIAN
#else /* __BigEndian */
#define XRMSG_HOST_ENDIAN		XRMSG_BIG_ENDIAN
#endif /* __LittleEndian */

#elif defined(_ICC) /* ST20 toolset */
#define XRMSG_HOST_ENDIAN		XRMSG_LITTLE_ENDIAN

#else /* other compiler */
#define XRMSG_HOST_ENDIAN		XRMSG_LITTLE_ENDIAN	
#if 0
#error Unknown compiler byte order (big/little endian) /* do not assume any endian by default */
#endif


#endif

/* byte order conversion from this host byte order to big or little */
#if (XRMSG_HOST_ENDIAN == XRMSG_LITTLE_ENDIAN)
#define XRMSG_BYTES_TO_LITTLE_ENDIAN(startPtr, elSize, numEls)		/* null */
#define XRMSG_BYTES_TO_BIG_ENDIAN(startPtr, elSize, numEls)		XRemoteMsg_TransposeBytes(startPtr, elSize, numEls)
#else /* big endian */
#define XRMSG_BYTES_TO_LITTLE_ENDIAN(startPtr, elSize, numEls)		XRemoteMsg_TransposeBytes(startPtr, elSize, numEls)
#define XRMSG_BYTES_TO_BIG_ENDIAN(startPtr, elSize, numEls)		/* null */
#endif /* big endian */


/* chosen endian for network communications - for optimization on Pace/NEC boxes we choose to communicate in big endian */
#define XRMSG_NET_ENDIAN		XRMSG_BIG_ENDIAN

/* byte order conversion from this host byte order to the chosen network byte order -
 * if host endian differs from communication endian - transpose bytes when sending and receiving
 */
#if (XRMSG_HOST_ENDIAN != XRMSG_NET_ENDIAN)
#define	XRMSG_BYTES_TO_NET_ENDIAN(startPtr, elSize, numEls)		XRemoteMsg_TransposeBytes(startPtr, elSize, numEls)
#define	XRMSG_BYTES_FROM_NET_ENDIAN(startPtr, elSize, numEls)	XRemoteMsg_TransposeBytes(startPtr, elSize, numEls)
#else /* same endians */
#define	XRMSG_BYTES_TO_NET_ENDIAN(startPtr, elSize, numEls)		/* null */
#define	XRMSG_BYTES_FROM_NET_ENDIAN(startPtr, elSize, numEls)	/* null */
#endif /* same endians */


/**********************************************************/
/*        FUNCTIONS        */
/**********************************************************/

/**********************************************************/
#ifdef SOCKET_GLUE_CLIENT	
XRMSG_STATUS XRemoteMsg_Init(int port, char* server_ip);
#else
XRMSG_STATUS XRemoteMsg_Init(int port);
#endif
XRMSG_STATUS XRemoteMsg_Shut(void);
/*
 * DESCRIPTION: init/shut the remote msgs connection
 *
 * RETURNS: XRMSG_STATUS values
 *
 * PARAMETERS:
 *	port - the communication port (platform dependant)
 */


/**********************************************************/
XRMSG_STATUS XRemoteMsg_Send(int msgLen, char * msg);
/*
 * DESCRIPTION: send a remote msg (synchronous call)
 *
 * RETURNS: XRMSG_STATUS values
 *
 * PARAMETERS:
 */


/**********************************************************/
XRMSG_STATUS XRemoteMsg_Recv(int bufSize, char * buf, int * msgLen);
/*
 * DESCRIPTION: receive a remote msg (synchronous call)
 *
 * RETURNS: XRMSG_STATUS values
 *
 * PARAMETERS:
 */

/**********************************************************/
void XRemoteMsg_TransposeBytes(char * startPtr, int elSize, int numEls);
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

#ifdef __cplusplus
}
#endif

#endif /*_XREMOTEMSG_H_*/




#endif
