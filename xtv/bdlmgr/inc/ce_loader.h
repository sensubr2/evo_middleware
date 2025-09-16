/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: component common definitions

 
\*****************************************************************************/

#ifndef _CE_LOADER_H_
#define _CE_LOADER_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvtypes.h"
/* project include files */
#include "bdlmgr_common.h"
#include "x37_ctlg.h"
#include "bdlm_task.h"
#include "xpvr_bdlmgr_bdl.h"
#include "import_md.h"
#include "object_ldr.h"
#include "apimhc.h"
#include "index_converter.h"
#include "post_process.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
 
#define CELOADER_INDEX_MODULE_NAME "index_object"
#define CELOADER_CA_MODULE_NAME "offers_object"
#define CELOADER_CATALOG_MODULE_NAME "catalog_object"

/*The list of modules found in the stream*/
#define CELOADER_MODULE_LIST_INDEX      0x00000001
#define CELOADER_MODULE_LIST_CA         0x00000002
#define CELOADER_MODULE_LIST_CATALOG    0x00000004
typedef XULONG CELOADER_MODULE_LIST ;  

typedef enum _CELOADER_EVENT_NFY
{
    E_CELOADER_EVENT_NFY_UNDEF,

    E_CELOADER_EVENT_NFY_LOADING_ENDED,
    E_CELOADER_EVENT_NFY_LOADING_STOPPED,    
    E_CELOADER_EVENT_NFY_LOADING_SUSPENDED,
    E_CELOADER_EVENT_NFY_PP_SUCCEED,
    E_CELOADER_EVENT_NFY_PP_FAILED,
    E_CELOADER_EVENT_NFY_CONTENT_STATUS_UPDATED,
    E_CELOADER_EVENT_NFY_IMPORT_FAIL,
    E_CELOADER_EVENT_NFY_IMPORT_DONE,
    E_CELOADER_EVENT_NFY_CLOSED,

    E_CELOADER_EVENT_NFY_LAST
}CELOADER_EVENT_NFY;

typedef XULONG CE_STATUS;
typedef void (*CELOADER_StatusNfy)(_in_ CELOADER_EVENT_NFY ce_event_nfy, void* prv_data);

/*BDLM states*/
typedef enum _CELOADER_STATE
{
    E_CELOADER_STATE_UNDEF,

    E_CELOADER_STATE_IDLE,                  /*CE is created but not started*/
    E_CELOADER_STATE_WAIT_FOR_APPLICATION,  /*waiting for the application to be found in the root container*/
    E_CELOADER_STATE_PENDING_SESSION,   /*session for application is requested*/
    E_CELOADER_STATE_LOADING_START,     /*loading is started (application container is acqired)*/
    E_CELOADER_STATE_SESSION_SUSPENDED,
    E_CELOADER_STATE_LOADING_ENDED,     /*loading is ended*/
    E_CELOADER_STATE_MERGE_ASSETS,     /*merge asset by cpmon*/
    E_CELOADER_STATE_PAD_ASSET,     /*pad asset by cpmon*/
    E_CELOADER_STATE_IMPORT_START,      /*import was requested*/
    E_CELOADER_STATE_IMPORT_ENDED,      /*import was ended*/
    E_CELOADER_STATE_CLOSE,      /*import was ended*/


    E_CELOADER_STATE_LAST
}CELOADER_STATE;


typedef struct _CELOADER
{
    /*Task / Message queue related*/
    BDLMTASK *bdlmtask;
    BDLMTASK_CLIENT_HANDLE task_handle;
    /*General related*/
    CELOADER_STATE state;
    XBOOL loading_failed;
    CE_INFO ce_info;
    BDLMGR_CE_STATUS current_status;
    XUCHAR secondary_filepath[INDEX_CONVERTER_MAX_FILE_PATH];
    XPROGRAM_ID secondary_prog_id;
    POST_PROCESS_HANDLE post_process_handle;
    /*MHC related*/
    MHC_API_HANDLE *mhc_client_handle;
    MHC_API_HANDLE mhc_session_handle;
    XCONNECTION xconn;
    XPROGRAM_ID prog_id;
    CELOADER_MODULE_LIST module_list;
    /*Sub components*/
    OBJECT_LDR ca_ldr;
    OBJECT_LDR index_ldr;
    OBJECT_LDR catalog_ldr;
    IMPORT_MD import_md;
    /*Owner data*/
    CELOADER_StatusNfy ce_status_cb;
    void* client_data;
    /*Other*/
    XCATHANDLE ctlg_handle;
}CELOADER;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*Constructor*/
PKGFUNC XSTATUS CELOADER_Construct(_in_out_ CELOADER *this, 
                            _in_ BDLMTASK *bdlmtask,
                            _in_ XCATHANDLE ctlg_handle,
                            _in_ MHC_API_HANDLE *mhc_client_handle,
                            _in_ XPROGRAM_ID prog_id,
                            _in_ CELOADER_StatusNfy ce_status_cb,
                            _in_ void* client_data);
/*Destructor*/
PKGFUNC XSTATUS CELOADER_Destruct(_in_out_ CELOADER *this);

/*Close CE*/
PKGFUNC void CELOADER_Close(_in_out_ CELOADER *this);

/*Get XCONNECTION*/
PKGFUNC XCONNECTION CELOADER_GetXconn(_in_out_ CELOADER *this);

/*Set the XCONNECTION*/
PKGFUNC XSTATUS CELOADER_SetXconn(_in_out_ CELOADER *this, _in_ XCONNECTION xconn);

/*Notify the CE that application was found in the root container*/
PKGFUNC XSTATUS CELOADER_ApplicationFound(_in_out_ CELOADER *this);

/*Start loading*/
PKGFUNC XSTATUS CELOADER_Start(_in_out_ CELOADER *this);

/*Suspend loading*/
PKGFUNC XSTATUS CELOADER_Suspend(_in_out_ CELOADER *this);

/*Resume loading - TODO: consider to take it out*/
PKGFUNC XSTATUS CELOADER_Resume(_in_out_ CELOADER *this);

/*Abort loading*/
PKGFUNC XSTATUS CELOADER_Abort(_in_out_ CELOADER *this);

/*return true if in content in suspended state*/
PKGFUNC XBOOL CELOADER_IsPPNeeded(_in_out_ CELOADER *this);

/*Start post processing (through CNP Monitor)*/
PKGFUNC XSTATUS CELOADER_StartPP(_in_out_ CELOADER *this);

/*Delete other copies of this asset (assuming they are in suspended state)*/
PKGFUNC XSTATUS CELOADER_ClearAssetCopies(_in_out_ CELOADER *this);

/*Request index import*/
PKGFUNC XSTATUS CELOADER_Import(_in_out_ CELOADER *this);

/*Request to parse and set the FECM in catalogue*/
PKGFUNC XSTATUS CELOADER_SetFECM(_in_out_ CELOADER *this);

/*Update the status*/
PKGFUNC XSTATUS CELOADER_StatusUpdate(_in_out_ CELOADER *this,_in_ BDLMGR_CE_STATUS status_flag, _in_ XBOOL make_active);

/*Update the BDLM internal status in XCATALOG*/
PKGFUNC BDLMGR_CE_STATUS CELOADER_GetCurrentStatus(_in_out_ CELOADER *this);

/*Get the program id*/
PKGFUNC XSTATUS CELOADER_GetProgramId(_in_ CELOADER *this,_out_ XPROGRAM_ID *prog_id);

/*Get the chunk status - used when content status updated*/
PKGFUNC XSTATUS CELOADER_GetChunkStatus(_in_out_ CELOADER *this,_out_ CHUNKSTAT_CHUNK_STATE *chunk_status);

/*update the content status*/
PKGFUNC XSTATUS CELOADER_UpdateContentStatus(_in_out_ CELOADER *this,_in_ LDR_STATUS event);

/*Notify when XCONNECTION is closed*/
/*PKGFUNC XSTATUS CELOADER_ConnectionIsClosed(_in_out_ CELOADER *this);*/

/*Is program id is related this object*/
PKGFUNC XBOOL CELOADER_IsRelated(_in_out_ CELOADER *this, _in_ XPROGRAM_ID prog_id);

/*Handle MHC notifications*/
PKGFUNC XBOOL CELOADER_MHCNotifyHandle(CELOADER *this,
                            MHC_API_HANDLE_TYPE handle_type,
                            MHC_API_HANDLE      handle,
                            MHC_API_EVENT       event,
                            MHC_API_TAG         payload );
/*===========================================================================*/
/**/


#endif /* _CE_LOADER_H_ */
