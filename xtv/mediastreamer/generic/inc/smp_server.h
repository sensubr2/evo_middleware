/*****************************************************************************	\
  Copyright (C) 2004  : NDS Ltd.
 
  P R O P R I E T A R Y        C O N F I D E N T I A L
 
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
 
  ===========================================================================
  \Purpose: Provides asynchrnous work with CDI devices. Handles requests
            sequentially - must work with only one thread.
 
  ===========================================================================
  VSS file:    $Workfile: srcdisk.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $
 
\*****************************************************************************/

#ifndef SMPSERVER_H
#define SMPSERVER_H

/*****************************************************************************	\
  	\Include files
\*****************************************************************************/

/* system include files */


/* project include files */
#include "ms_types.h"


/*****************************************************************************	\
  \Definitions
\*****************************************************************************/

typedef enum
{
    E_SMPSERVER_DEVICE_TYPE_INVALID,
    E_SMPSERVER_DEVICE_TYPE_DEMUX_INPUT,
    E_SMPSERVER_DEVICE_TYPE_DEMUX_OUTPUT,
    E_SMPSERVER_DEVICE_TYPE_DEMUX_CHUNK_INPUT,
    E_SMPSERVER_DEVICE_TYPE_LAST
}
SMPSERVER_DEVICE_TYPE;

typedef struct _OWNERSHIP_STATUS_INFO
{
    uint8_t			 demux_id;
    uint8_t			 device_id;
    XBOOL			 is_ownership_granted;
    SMPSERVER_DEVICE_TYPE	 device_type;
    void                    	*p_user;
}
OWNERSHIP_STATUS_INFO;

typedef void (*SMPSERVER_NOTIFY_OWNERSHIP_STATUS)
    (MS_STATUS 			 ms_status,
     OWNERSHIP_STATUS_INFO 	*p_info);

/*****************************************************************************	\
  \Functions prototypes
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC MS_STATUS 	SMPSERVER_Init(void);
/*!<
  \Description: Initialize the SMP Server.
  \Temporal Properties : synchronous, long
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR 
  \ *=========================================================================== */

/*===========================================================================*/
PUBFUNC void SMPSERVER_RequestOwnership(
    SMPSERVER_DEVICE_TYPE 		device_type,
    XCONNECTION 			xconnection,
    void* 				p_user,	
    SMPSERVER_NOTIFY_OWNERSHIP_STATUS 	p_func);
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC MS_STATUS SMPSERVER_ReleaseOwnership(
    void * 	p_user,
    uint8_t 	device_id);
/*===========================================================================*/
	

#endif 				/* SMPSERVER_H */
