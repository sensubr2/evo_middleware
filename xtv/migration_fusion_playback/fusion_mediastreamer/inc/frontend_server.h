/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
 
  P R O P R I E T A R Y        C O N F I D E N T I A L
 
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
 
  ===========================================================================
  \Purpose: Provides a method to switch thread to Frontend server, 
            In order to call clients on frontend server thread. 
 
  ===========================================================================
  VSS file:    $Workfile: frontend_server.h $    $Revision: 1.1 $
  VSS last change:    $Author: akatz $    $Date: 23/5/2010 07:18:43 $    $Modtime: $
 
\*****************************************************************************/

#ifndef FRONTEND_SERVER_H
#define FRONTEND_SERVER_H


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* project include files */
#include "ms_types.h"
#include "ms_port.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef enum _FRONTEND_NOTIFY_TYPE
{
    E_FRONTEND_NFY_TYPE_EVENT_INVALID,
    E_FRONTEND_NFY_TYPE_NFY_REQUESTED,
    E_FRONTEND_NFY_TYPE_EVENT_LAST
} FRONTEND_NOTIFY_TYPE;


typedef struct _FRONTEND_NFY_REQUESTED_DATA
{
    void *p_user_data;
    void *p_arg;
    int  arg_size;
}FRONTEND_NFY_REQUESTED_DATA;

typedef struct _FRONTEND_NFY_DATA
{
    FRONTEND_NOTIFY_TYPE 	type;
    union
    {
	FRONTEND_NFY_REQUESTED_DATA             nfy_requested_data;
    } data;
}FRONTEND_NFY_DATA;

typedef void (*FRONTEND_NFY_FUNC)(FRONTEND_NFY_DATA data);

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC MS_STATUS FRONTEND_SERVER_Init(void);
/*!<
  \Description: Initialize the frontend server
  \Parameters: 
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR 
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC void FRONTEND_CallNfyFunc(
    _in_  FRONTEND_NFY_FUNC   	 nfy_func,
    _in_  void              	*p_user_data,
    _in_  const void           	*p_arg, 
    _in_  unsigned int           arg_size);
/*!<
  \Description: Requests to call the given notification function on the 
                frontend server thread immediately.
  \Parameters:     
    \-  nfy_func - the notification function that will be
       called immediately.
    \- p_user_data : pointer to the user data (GIGO) that will be returned
    at the notification function.
    \- p_arg : pointer to an extra argument that will be returned at the 
       notification function.
    \- arg_size : size in bytes of the extra argument.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void FRONTEND_SERVER_Term(void);
/*!<
  \Description: Terminates the frontend server and deallocates all resources
  \Temporal Properties: Asynchronous, Immediate
\*===========================================================================*/

#endif /* FRONTEND_SERVER_H */
