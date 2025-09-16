/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: component common definitions

 
\*****************************************************************************/

#ifndef _OBJECT_LDR_H_
#define _OBJECT_LDR_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvtypes.h"
/* project include files */
#include "apimhc.h"
#include "bdlmgr_common.h"
#include "bdlm_task.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*The download type*/
typedef XUCHAR OBJECT_LDR_MODULE_TYPE;

#define OBJECT_LDR_MODULE_UNDEF   (0xff)

typedef enum _OBJECT_LDR_TYPE
{
    E_OBJECT_LDR_TYPE_UNDEF,

    E_OBJECT_LDR_TYPE_RAM,     /*Download to RAM*/
    E_OBJECT_LDR_TYPE_DISK,    /*Download to disk*/
  
    E_OBJECT_LDR_TYPE_LAST
}OBJECT_LDR_TYPE;

/*Notifications*/
typedef enum _OBJECT_LDR_EVENT_NFY
{
    E_OBJECT_LDR_EVENT_NFY_UNDEF,

    E_OBJECT_LDR_EVENT_NFY_FAILED,    /*The object failed to load = this will */
    E_OBJECT_LDR_EVENT_NFY_LOADED,    /*The object was loaded = the CE can be partial, suspended, completed */
  
    E_OBJECT_LDR_EVENT_NFY_LAST
}OBJECT_LDR_EVENT_NFY;


typedef void (*OBJECT_LDR_CLIENT_CB)(LDR_STATUS event,void* tag);

typedef struct _OBJECT_LDR
{
    BDLMTASK *bdlmtask;
    BDLMTASK_CLIENT_HANDLE task_handle;
    CE_INFO *ce_info;
    OBJECT_LDR_CLIENT_CB client_cb;
    void *prv_data;
    MHC_API_HANDLE mhc_module_handle;
    OBJECT_LDR_TYPE type;
    XUCHAR *buff;
    XULONG buff_length;
}OBJECT_LDR;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PKGFUNC XSTATUS OBJECT_LDR_Construct(_in_out_ OBJECT_LDR *this, 
                            _in_ BDLMTASK *bdlmtask,
                            _in_ OBJECT_LDR_CLIENT_CB client_cb,
                            _in_ void *prv_data);
                            
PKGFUNC XSTATUS OBJECT_LDR_Destruct(OBJECT_LDR *this);

PKGFUNC XSTATUS OBJECT_LDR_Start(_in_out_ OBJECT_LDR *this,
                            _in_ MHC_API_HANDLE mhc_session_handle,
                            _in_ CE_INFO *ce_info,
                            _in_ OBJECT_LDR_TYPE type,
                            _in_ XUCHAR *object_name);

PKGFUNC XSTATUS OBJECT_LDR_GetObject(_in_out_ OBJECT_LDR *this,_out_ XUCHAR **object,_out_ XULONG *length);

/*Handle MHC notifications*/
PKGFUNC XBOOL OBJECT_LDR_MHCNotifyHandle(_in_out_ OBJECT_LDR *this,
                            _in_ MHC_API_HANDLE      handle,
                            _in_ MHC_API_EVENT       event,
                            _in_ MHC_API_TAG         payload );

#endif /* _OBJECT_LDR_H_ */
