/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Author : Nitzachon Azani
  \Created : 10/10/2005 10:09:04 AM
  \Purpose: The header file for CRID Browser module.
            The module gather all CRID information through bDom according to the client request

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/
#ifndef _CRDBRWS_H_
#define _CRDBRWS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvtypes.h"
#include "xtvser_common.h"
#include "bgtask.h"

/* project include files */
#include "crdrmgr.h"
#include "crddata.h"


#include "alarm.h"

/*This Crid Resolver is working with bDom under OpenTV in native*/
#define OPENTV	1
#define NATIVE	1
#include "bdomapi.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define CRDBRWS_DOCUMENT_ALLOCATED_MEMORY_SIZE 30000
#define CRDBRWS_BDOM_MAX_DOCUMENT_NAME_LENGTH 12 /*need to change bDom for this!*/

typedef enum _CRDBRWS_STATE
{
	E_CRDBRWS_STATE_INITIAL, 
	E_CRDBRWS_STATE_PENDING_DOCUMENT,
	E_CRDBRWS_STATE_PENDING_MODULE,
	E_CRDBRWS_STATE_PENDING_CLOSE,
    E_CRDBRWS_STATE_PENDING_CLOSE_EXTERNAL
} CRDBRWS_STATE;

typedef XBOOL (*CRDBRWS_CridQuery) ( _in_ void *prv_data,
									_in_ XPUSH_CRID *crid,
                                     _out_ XCRID_HANDLE *handle);
typedef void (*CRDBRWS_CridResolution) ( _in_ void *prv_data,
										_in_ XRESOLVE_INFO *info);

typedef struct _CRDBRWS
{
    XUCHAR memory_chunk[CRDBRWS_DOCUMENT_ALLOCATED_MEMORY_SIZE];
    bdom_memory_handle mem_handle;
    DOMContext *bdom_ctx; /*bdom document reference*/
    char document_name[CRDBRWS_BDOM_MAX_DOCUMENT_NAME_LENGTH];
    int		num_of_modules;		/*number of modules in doc*/
    DOMNode current_module_node;
    int module_counter;

    CRDBRWS_CridQuery crid_query_cb; /*Query callback function*/
    CRDBRWS_CridResolution crid_resolved_cb;/*CRID resolution callback*/
    CRDBRWS_STATE state;
	void *client_data;
    CRDDATA crddata;
    ALARM_REL recovery_timer;
    XBOOL is_recovery_timer_set;
}CRDBRWS;

typedef enum _E_CRDBRWS_STATUS
{
    CRDBRWS_BDOM_ERROR = 2,
    CRDBRWS_MODULE_NOT_AVAILABLE
}E_CRDBRWS_STATUS;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PKGFUNC XSTATUS CRDBRWS_Construct(_in_out_ CRDBRWS *this,
                                  _in_ XUCHAR *document_name,
                                  _in_ CRDBRWS_CridQuery query_cb,
                                  _in_ CRDBRWS_CridResolution crid_resolution_cb,
								  _in_ void *prv_data);
/*!<
  \Description: Constructor for the CRID Browser module
  \Parameters: 
      \- this : Reference to the CRDBRWS object
      \- query_cb : callback function for quering if the CRID exist in the Signup database
      \- crid_resolution_cb : callback function for sending back a resooved CRID information
  \Returns: 
        XSTATUS_OK in success
        XSTATUS_ERROR in failure
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC void CRDBRWS_HandleNotify (_in_out_ CRDBRWS *this,
                                   _in_ XMSG *msg);
/*!<
  \Description: 
  \Parameters: 
      \- this : Reference to the CRDBRWS object
      \- msg : contained message for the CRDBRWS object (from bDom)
  \Returns: 
\*===========================================================================*/
#endif /* _CRDBRWS_H_ */

