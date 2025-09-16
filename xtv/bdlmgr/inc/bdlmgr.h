/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: component common definitions

 
\*****************************************************************************/

#ifndef _BDLMGR_H_
#define _BDLMGR_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xtvtypes.h"
#include "bdlmgrapi.h"
#include "bdlmgr_common.h"
#include "x37_ctlg.h"
#include "bdlm_task.h"
#include "ce_loader.h"

#ifdef XTVSER_DAI_BDL_DELIVERY
#include "diag_log.h"
#include "diag_pmon.h"
#endif


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef enum _BDLMGR_EVENT_NFY
{
    E_BDLMGR_EVENT_NFY_UNDEF,

    E_BDLMGR_EVENT_NFY_JOB_SESSION_PREPARE,    /*The CE failed to load = this will */
    E_BDLMGR_EVENT_NFY_JOB_SESSION_OPEN,
    E_BDLMGR_EVENT_NFY_JOB_SESSION_CLOSE,
    E_BDLMGR_EVENT_NFY_JOB_SESSION_SUSPEND,
    E_BDLMGR_EVENT_NFY_JOB_SESSION_RESUME,
    E_BDLMGR_EVENT_NFY_CONTENT_STARTING,
    E_BDLMGR_EVENT_NFY_CONTENT_STOPPED,
    E_BDLMGR_EVENT_NFY_CONTENT_COMPLETED,
    E_BDLMGR_EVENT_NFY_MHC_APPLICATION_FOUND,
    E_BDLMGR_EVENT_NFY_MHC_APPLICATION_NOT_FOUND,
    E_BDLMGR_EVENT_NFY_LOADED,    /*The CE was loaded = the CE can be partial, suspended, completed */
    E_BDLMGR_EVENT_NFY_ENDED,     /*The CE was released*/

    E_BDLMGR_EVENT_NFY_LAST
}BDLMGR_EVENT_NFY;

/*The following vaues are for the state varible of the BDLM_CE_LIST structure
  The using order should be:
  1) BDLMGR_CE_STATUS_FREE->BDLMGR_CE_STATUS_ACTIVE->BDLMGR_CE_STATUS_FREE
  2) BDLMGR_CE_STATUS_FREE->BDLMGR_CE_STATUS_ACTIVE->3->BDLMGR_CE_STATUS_ACTIVE->BDLMGR_CE_STATUS_FREE
  beyond the BDLMGR_CE_STATUS_ACTIVE the state varible is used as a counter in order to make the slot use (of ce_list) thread safe 
  when using a CE slot (whithin ce_list) the state should increase when entering the slot and should be decreased when exiting
  in fact the state counter can get the values as a stack order as below example:
  0 -> 1 -> 2 -> 3 -> 2 -> 1 -> 2 -> 1 -> 0
  2 and 3 can be when reading from the CE slot (I am not sure that 3 can happen)
  
  Please note that the state must be set from BDLMGR_CE_STATUS_FREE to BDLMGR_CE_STATUS_ACTIVE 
  and from BDLMGR_CE_STATUS_ACTIVE to BDLMGR_CE_STATUS_FREE withing the BDM task only!
  */
#define BDLMGR_CE_STATUS_FREE       0       /*The CE slot is not allocated -> read is not allowed*/
#define BDLMGR_CE_STATUS_ACTIVE     1       /*The CE slot is active -> read is allowed*/

typedef struct _BDLM_CE_LIST
{
    int state;
    XBOOL is_started;/*should be set to XTRUE within the BDM task only and when state is BDLMGR_CE_STATUS_FREE*/
    XPVR_BDL_HANDLE xpvr_bdl_te_handle;
    CELOADER ce;
}BDLM_CE_LIST;

/*typedef struct _BDLM_TE_LIST
{
    XCONNECTION xconn;
    XUCHAR app_id;
    XUSHORT root_pid;
    XUSHORT app_block_size;
}BDLM_TE_LIST;*/

typedef struct _BDLMGR
{
    /*Task / Message queue related*/
    BDLMTASK bdlmtask;
    BDLMTASK_CLIENT_HANDLE task_handle;
    
    void * ce_list_sem; /* semaphore for thread-safe access - added for multiple CEs hadling*/
    /*Sub components*/
    BDLM_CE_LIST ce_list[BDLMGR_MAX_OPEN_CES];
    /*MHC related*/
    MHC_API_HANDLE mhc_client_handle;
    /*Other*/
    XCATHANDLE ctlg_handle;
}BDLMGR;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*Update the BDLM internal status*/
PKGFUNC XSTATUS BDLM_StatusUpdate(BDLMGR_CE_STATUS status_flag);
#endif /* _BDLMGR_H_ */

