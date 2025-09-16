/*
    Copyright (c) NDS Limited 2007
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <string.h>
#include "xtvtypes.h"
#include "xdebug_ng.h" 
#include "ce_loader.h"
#include "xinfo.h"
#include "x37_ctlg.h"
#include "ctlg.h"
#include "object_ldr.h"
#include "import_md.h"
#include "pvr.h"
#include "x37_rcm.h"
#include "apimhc.h"
#include "chunk_stat.h"
#include "post_process.h"
#include "offer_mod_parse.h"
#include "ctlg_obj.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, BDLM)


typedef enum _CELOADER_EVENT
{
    E_CELOADER_EVENT_UNDEF,

    E_CELOADER_EVENT_START_SESSION,
    E_CELOADER_EVENT_APPLICATION_FOUND,
    E_CELOADER_EVENT_SESSION_ACQUIRED,
    E_CELOADER_EVENT_SESSION_TIMEOUT,
    E_CELOADER_EVENT_SESSION_SUSPENDED,
    E_CELOADER_EVENT_SESSION_DESTROYED,
    E_CELOADER_EVENT_START_LOADING,     
    E_CELOADER_EVENT_STOP_LOADING,      
    E_CELOADER_EVENT_LOADING_ENDED,    
    E_CELOADER_EVENT_MERGE_ASSET,
    E_CELOADER_EVENT_PAD_ASSET,
    E_CELOADER_EVENT_IMPORT_START,  
    E_CELOADER_EVENT_IMPORT_ENDED,
    E_CELOADER_EVENT_CLOSE_CE,
    E_CELOADER_EVENT_DESTRUCT,

    E_CELOADER_EVENT_LAST
}CELOADER_EVENT;

typedef enum _CELOADER_INTERNAL_EVENT_NFY
{
    E_CELOADER_INTERNAL_EVENT_NFY_UNDEF,

    E_CELOADER_INTERNAL_EVENT_NFY_JOB_SESSION_ACQUIRED,    /*The CE failed to load = this will */
    E_CELOADER_INTERNAL_EVENT_NFY_JOB_SESSION_TIMEOUT,
    E_CELOADER_INTERNAL_EVENT_NFY_JOB_SESSION_SUSPENDED,
    E_CELOADER_INTERNAL_EVENT_NFY_JOB_SESSION_DESTROYED,
    E_CELOADER_INTERNAL_EVENT_NFY_MERGE_ASSETS_SUCCEED,
    E_CELOADER_INTERNAL_EVENT_NFY_MERGE_ASSETS_FAILED,
    E_CELOADER_INTERNAL_EVENT_NFY_PAD_ASSET_SUCCEED,
    E_CELOADER_INTERNAL_EVENT_NFY_PAD_ASSET_FAILED,

    E_CELOADER_INTERNAL_EVENT_NFY_LAST
}CELOADER_INTERNAL_EVENT_NFY;
/*****************************************************************************\
  \Constants
\*****************************************************************************/
#ifdef BDLM_CONFIG_DEBUG_ON
static char *state_names[] = 
{
    "E_CELOADER_STATE_UNDEF",
    
	"E_CELOADER_STATE_IDLE",              /*CE is created but not started*/
	"E_CELOADER_STATE_WAIT_FOR_APPLICATION",  /*waiting for the application to be found in the root container*/
    "E_CELOADER_STATE_PENDING_SESSION",   /*session for application is requested*/
    "E_CELOADER_STATE_LOADING_START",     /*loading is started*/
    "E_CELOADER_STATE_SESSION_SUSPENDED",
    "E_CELOADER_STATE_LOADING_ENDED",     /*loading is ended*/
    "E_CELOADER_STATE_MERGE_ASSETS",     /*merge asset by cpmon*/
    "E_CELOADER_STATE_PAD_ASSET",  /*pad asset by cpmon*/
    "E_CELOADER_STATE_IMPORT_START",      /*import was requested*/
    "E_CELOADER_STATE_IMPORT_ENDED", /*everything is completed*/
    "E_CELOADER_STATE_CLOSE",

    "E_CELOADER_STATE_LAST"
};




static char *event_names[] = 
{
	"E_CELOADER_EVENT_UNDEF",

    "E_CELOADER_EVENT_START_SESSION",
    "E_CELOADER_EVENT_APPLICATION_FOUND",
    "E_CELOADER_EVENT_SESSION_ACQUIRED",
    "E_CELOADER_EVENT_SESSION_TIMEOUT",
    "E_CELOADER_EVENT_SESSION_SUSPENDED",
    "E_CELOADER_EVENT_SESSION_DESTROYED",
    "E_CELOADER_EVENT_START_LOADING",     
    "E_CELOADER_EVENT_STOP_LOADING",      
    "E_CELOADER_EVENT_LOADING_ENDED",    
    "E_CELOADER_EVENT_MERGE_ASSET",
    "E_CELOADER_EVENT_PAD_ASSET",  
    "E_CELOADER_EVENT_IMPORT_START",  
    "E_CELOADER_EVENT_IMPORT_ENDED",
    "E_CELOADER_EVENT_CLOSE_CE",
    "E_CELOADER_EVENT_DESTRUCT",

    "E_CELOADER_EVENT_LAST"
};


#endif /* BDLM_CONFIG_DEBUG_ON */

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Local Functions prototypes
\*****************************************************************************/
PRVFUNC XSTATUS CELOADER_FSM(CELOADER *this,CELOADER_EVENT event);
PRVFUNC XBOOL CELOADER_ProcessMessage( _in_ BDLM_XMSG  *msg, _in_ void* prv_data);
/*PRVFUNC XSTATUS CELOADER_SetDefaultValues(CELOADER *this);*/
PRVFUNC void CELOADER_ModuleLoadingStopped(CELOADER *this);
PRVFUNC void CELOADER_EndOfLoadingNfy(CELOADER *this);
PRVFUNC XBOOL CELOADER_IsLoadingEnded(CELOADER *this);
PRVFUNC void CELOADER_EndOfImportNfy(CELOADER *this);
PRVFUNC XSTATUS CELOADER_SuspendMHCSession(CELOADER *this);
PRVFUNC XSTATUS CELOADER_CloseMHCSession(CELOADER *this);
PRVFUNC XSTATUS CELOADER_ReleaseModuleLoaders(CELOADER *this);
PRVFUNC XBOOL CELOADER_MHCNfySession(CELOADER *this,MHC_API_HANDLE handle,MHC_API_EVENT event);
PRVFUNC XSTATUS CELOADER_StartMHCSession(_in_out_ CELOADER *this, _out_ XBOOL *is_app_found);
PRVFUNC XSTATUS CELOADER_StartLoadingIfRequired(_in_out_ CELOADER *this,_out_ XBOOL *is_load);
PRVFUNC XSTATUS CELOADER_StartModuleLoadingByName(_in_out_ CELOADER *this,_out_ XUCHAR *module_name,_out_ XBOOL *is_loading_requested);
PRVFUNC XSTATUS CELOADER_StartImport(_in_out_ CELOADER *this);
PRVFUNC XSTATUS CELOADER_SetFECMInCatalogue(_in_out_ CELOADER *this,_in_  XCDATA *fecm_data);
PRVFUNC XSTATUS CELOADER_SearchSuspended(_in_out_ CELOADER *this,_out_ char* previous_file,_out_ XBOOL *is_found);
PRVFUNC XSTATUS CELOADER_DeleteAsset(_in_out_ CELOADER *this,_in_ XPROGRAM_ID prog_id);
PRVFUNC XSTATUS CELOADER_MergeAssets(_in_out_ CELOADER *this);
PRVFUNC XSTATUS CELOADER_PadAsset(_in_out_ CELOADER *this);
PRVFUNC XSTATUS CELOADER_PPOpenSession(_in_out_ CELOADER *this);
PRVFUNC XSTATUS CELOADER_PPCloseSession(_in_out_ CELOADER *this);
PRVFUNC XSTATUS CELOADER_SetEventStatus(_in_out_ CELOADER *this,_in_ XULONG val);

/*Notifications*/

PRVFUNC void CELOADER_INDEX_LDR_Notify(LDR_STATUS event,void* tag);
PRVFUNC void CELOADER_CA_LDR_Notify(LDR_STATUS event,void* tag);
PRVFUNC void CELOADER_CATALOG_LDR_Notify(LDR_STATUS event,void* tag);
PRVFUNC void CELOADER_IMPORT_MD_Notify(LDR_STATUS event,void* tag);
PRVFUNC void CELOADER_PostProcess_Notify(POST_PROCESS_HANDLE handle,
										         POST_PROCESS_OPERATION operation,
									             POST_PROCESS_OPERATION_STATUS opStat,
												 void *userData);

#ifdef XTVSER_DAI_BDL_DELIVERY
PRVFUNC XSTATUS CELOADER_ProcessADObject(_in_ XCATHANDLE cat_handle,_in_ XPROGRAM_ID prog_id,
                                          _in_ XUCHAR * catalog_obj_buf,
                                          _in_ XUSHORT length);
#endif
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/*Constructor*/
PKGFUNC XSTATUS CELOADER_Construct(_in_out_ CELOADER *this, 
                            _in_ BDLMTASK *bdlmtask,
                            _in_ XCATHANDLE ctlg_handle,
                            _in_ MHC_API_HANDLE *mhc_client_handle,
                            _in_ XPROGRAM_ID prog_id,
                            _in_ CELOADER_StatusNfy ce_status_cb,
                            _in_ void* client_data)
{
    XDEBUG_DEFINE_FUNC(CELOADER_Construct)
    XSTATUS status = XSTATUS_OK;
    
    XDEBUG_LOW_REPORT_1(0u ,"(%d)Construct CE\n", prog_id);
    
    /*********** Initialize the CE *********/
    
    /*Task / Message queue related*/
    this->bdlmtask = bdlmtask;
    this->task_handle = BDLMTASK_AddClient( bdlmtask,
                                          CELOADER_ProcessMessage,
                                          (void*)this);
                                         
    /*General related*/
    this->state = E_CELOADER_STATE_IDLE;
    this->loading_failed = XFALSE;
    /*this->ce_status = CE_STATUS_NOT_READY;*/
    this->current_status = BDLMGR_CE_STATUS_NOT_READY;
    memset(this->secondary_filepath,0,sizeof(this->secondary_filepath));
    this->secondary_prog_id = XPROGRAM_ID_ILLEGAL;
    this->post_process_handle = POST_PROCESS_NULL_HANDLE;
    /*MHC and XCATALOG related*/
    this->mhc_client_handle = mhc_client_handle;
    this->mhc_session_handle = 0; /*TODO: change to MHC define*/
    this->module_list = 0;
	this->xconn = 0;
	this->prog_id = prog_id;
    this->ctlg_handle = ctlg_handle;
    /*Clean flags that are store in RAM*/
    XDEBUG_CHECK1(XSTATUS_OK == CELOADER_StatusUpdate(this,BDLMGR_CE_NOT_PERSISTENT_FLAGS,XFALSE));
    status = BDM_GetStatus(this->ctlg_handle,this->prog_id,&this->current_status);
    XERR_AB(status == XSTATUS_OK);
	status = BDM_RetrieveCEInfo(this->ctlg_handle,this->prog_id,&this->ce_info);
    XERR_GO(status == XSTATUS_OK);
	/*Sub components*/
    /*Initialized the sub components*/
    /*status = CONTENT_LDR_Construct(&(this->content_ldr));
    XERR_GO(status == XSTATUS_OK);*/
    status = OBJECT_LDR_Construct(&(this->index_ldr),this->bdlmtask,CELOADER_INDEX_LDR_Notify,(void*)this);
    XERR_GO(status == XSTATUS_OK);
    
    status = OBJECT_LDR_Construct(&(this->ca_ldr),this->bdlmtask,CELOADER_CA_LDR_Notify,(void*)this);
    XERR_GO(status == XSTATUS_OK);
    
    status = OBJECT_LDR_Construct(&(this->catalog_ldr),this->bdlmtask,CELOADER_CATALOG_LDR_Notify,(void*)this);
    XERR_GO(status == XSTATUS_OK);
    
    IMPORT_MD_Construct(&(this->import_md),this->bdlmtask,CELOADER_IMPORT_MD_Notify,(void*)this);
    XERR_GO(status == XSTATUS_OK);
    
    /*Owner data*/
    this->ce_status_cb = ce_status_cb;
    this->client_data = client_data;
    
    XDEBUG_LOW_REPORT_1(0u ,"(%d)Construct CE Succeed\n",this->prog_id);
    
XDEBUG_EXIT_POINT;
    
    return status;
}


/*===========================================================================*/
/*Destructor*/
PKGFUNC XSTATUS CELOADER_Destruct(CELOADER *this)
{
    XDEBUG_DEFINE_FUNC(CELOADER_Destruct)
    XSTATUS status = XSTATUS_OK;
    
    status = CELOADER_ReleaseModuleLoaders(this);
    if(!XDEBUG_CHECK_P( status,XSTATUS_OK ))
       status = XSTATUS_OK;/*nothing we can do if an error occur*/
                        
    BDLMTASK_RemoveClient(this->bdlmtask,this->task_handle);
    XDEBUG_LOW_REPORT_1(0u ,"(%d)Destruct CE\n",this->prog_id);
    
    CELOADER_FSM(this,E_CELOADER_EVENT_DESTRUCT);
    
    return status;
}

/*===========================================================================*/
PKGFUNC void CELOADER_Close(_in_out_ CELOADER *this)
{
    XDEBUG_DEFINE_FUNC(CELOADER_Close)
    
    /*nothing to do with the return value function must return callback*/
    XDEBUG_LOW_REPORT_1(0u ,"(%d)Closing...\n",this->prog_id);
    CELOADER_FSM(this,E_CELOADER_EVENT_CLOSE_CE); 
}

/*===========================================================================*/
PKGFUNC XCONNECTION CELOADER_GetXconn(_in_out_ CELOADER *this)
{
    XDEBUG_DEFINE_FUNC(CELOADER_GetXconn)
    
    return this->xconn;
}

/*===========================================================================*/
PKGFUNC XSTATUS CELOADER_SetXconn(_in_out_ CELOADER *this, _in_ XCONNECTION xconn)
{
    XDEBUG_DEFINE_FUNC(CELOADER_SetXconn)
    
    this->xconn = xconn;
    
    return XSTATUS_OK;
}

/*===========================================================================*/
PKGFUNC XSTATUS CELOADER_ApplicationFound(_in_out_ CELOADER *this)
{
    XDEBUG_DEFINE_FUNC(CELOADER_ApplicationFound)
    XSTATUS status = XSTATUS_OK;
    
    status = CELOADER_FSM(this,E_CELOADER_EVENT_APPLICATION_FOUND);
    
    return XSTATUS_OK;
}

/*===========================================================================*/
PKGFUNC XSTATUS CELOADER_Start(_in_out_ CELOADER *this)
{
    XDEBUG_DEFINE_FUNC(CELOADER_Start)
    XSTATUS status = XSTATUS_OK;
    

    status = CELOADER_FSM(this,E_CELOADER_EVENT_START_SESSION); 
    
/*XDEBUG_EXIT_POINT;*/

    return status;
}
/*===========================================================================*/
PKGFUNC XSTATUS CELOADER_Suspend(_in_out_ CELOADER *this)
{
    XDEBUG_DEFINE_FUNC(CELOADER_Suspend)
    XSTATUS status = XSTATUS_OK;
    /*TODO: need to add a new stat to the state machine for suspend*/
    status = CELOADER_FSM(this,E_CELOADER_EVENT_SESSION_SUSPENDED); 
    
/*XDEBUG_EXIT_POINT;*/

    return status;
}
/*===========================================================================*/
PKGFUNC XSTATUS CELOADER_Resume(_in_out_ CELOADER *this)
{
    XDEBUG_DEFINE_FUNC(CELOADER_Resume)
    MHC_API_STATUS mhc_status = MHC_API_STATUS_OK;
    XSTATUS status = XSTATUS_OK;
    
    mhc_status = MHC_API_SESSION_ResumeSession(this->mhc_session_handle);
    XERR_GO_P(mhc_status , MHC_API_STATUS_OK);

XDEBUG_EXIT_POINT;
    
    if(mhc_status !=MHC_API_STATUS_OK)
        status=XSTATUS_ERROR;

    return status;
}
/*===========================================================================*/
PKGFUNC XSTATUS CELOADER_Abort(_in_out_ CELOADER *this)
{
    XDEBUG_DEFINE_FUNC(CELOADER_Abort)
    XSTATUS status = XSTATUS_OK;
    
    status = CELOADER_FSM(this,E_CELOADER_EVENT_STOP_LOADING); 
    
/*XDEBUG_EXIT_POINT;*/

    return status;
}

/*===========================================================================*/
/*return true if in content in suspended state*/
PKGFUNC XBOOL CELOADER_IsPPNeeded(_in_out_ CELOADER *this)
{
    XDEBUG_DEFINE_FUNC(CELOADER_IsPPNeeded)
    
    if(this->current_status & BDLMGR_CE_STATUS_CONTENT_SUSPENDED)
        return XTRUE;

    return XFALSE;
}

/*===========================================================================*/
/*Start post processing (through CNP Monitor)*/
PKGFUNC XSTATUS CELOADER_StartPP(_in_out_ CELOADER *this)
{
    XDEBUG_DEFINE_FUNC(CELOADER_StartPP)
    XSTATUS status = XSTATUS_OK;
    XBOOL is_suspended_found = XFALSE;

    status = CELOADER_FSM(this,E_CELOADER_EVENT_MERGE_ASSET); 
    XERR_AB(status == XSTATUS_OK);

    status = CELOADER_SearchSuspended(this,(char *)this->secondary_filepath,&is_suspended_found);
    XERR_AB(status == XSTATUS_OK);
    if(is_suspended_found == XTRUE)
    {
        status = CELOADER_PPOpenSession(this);
        XERR_AB(status == XSTATUS_OK);
        status = CELOADER_MergeAssets(this);
        if(status != XSTATUS_OK)
        {
            XDEBUG_ERROR_1(0u ,"(%d)Merge asset failed!",this->prog_id);
            status = CELOADER_PPCloseSession(this);
            XERR_GO(status == XSTATUS_OK);
        }
    } 
    
XDEBUG_EXIT_POINT;
    if( (status != XSTATUS_OK)||(is_suspended_found == XFALSE) )
    {
        this->ce_status_cb(E_CELOADER_EVENT_NFY_PP_FAILED,this->client_data);
    }
    return status;
}

/*===========================================================================*/
PKGFUNC XSTATUS CELOADER_ClearAssetCopies(_in_out_ CELOADER *this)
{
    XDEBUG_DEFINE_FUNC(CELOADER_ClearAssetCopies)
    XSTATUS status = XSTATUS_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    XPROGHANDLE previous_prog_handle = XPROGHANDLE_ILLEGAL;
    XULONG ucrid = 0;
    XULONG temp_ucrid = 0;
    XULONG num_items = 0;
    XULONG index = 0;
	XBOOL is_deleted   = XFALSE;
    
    /*lock catalog*/
    cat_lock_stat = XCATALOG_Lock (this->ctlg_handle);
    status = cat_lock_stat;
    XERR_GO(status == XSTATUS_OK);
    
    status = XCATALOG_FindById (this->ctlg_handle,&prog_handle,this->prog_id);
	XERR_GO(status == XSTATUS_OK);

    status = XCATALOG_GetPropNumber (this->ctlg_handle,prog_handle,E_XCATALOG_PROP_UCRID,(XULONG *)&ucrid);
    XERR_GO(status == XSTATUS_OK);

    /*loop to find all related entries*/
	status = XCATALOG_GetNumItems (this->ctlg_handle,&num_items);
	XERR_GO(status == XSTATUS_OK);

	index = num_items;
	while(index > 0)
	{
	    index--;
        status = XCATALOG_GetItem (this->ctlg_handle,&previous_prog_handle,index);
        XERR_GO(status == XSTATUS_OK);
        if(previous_prog_handle == prog_handle)
            continue;
        status = XCATALOG_GetPropNumber (this->ctlg_handle,previous_prog_handle,E_XCATALOG_PROP_UCRID,(XULONG *)&temp_ucrid);
        XERR_GO(status == XSTATUS_OK);

        if(temp_ucrid == ucrid)
        {
            status = XCATALOG_GetPropBool (this->ctlg_handle,previous_prog_handle,E_XCATALOG_PROP_IS_DELETED,(XBOOL *)&is_deleted);
            XERR_GO(status == XSTATUS_OK);
            
            if(is_deleted == XFALSE) 
	        {
		        status = XCATALOG_CommitDeleteItem (this->ctlg_handle,previous_prog_handle);
                XERR_GO(status == XSTATUS_OK);
	        }
	        else
	        {
                XDEBUG_LOW_REPORT_1(0u ,"(%d)Not deleting as program is marked to delete!",this->prog_id);
	        }
        }
	}
    
XDEBUG_EXIT_POINT;    
    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
    {
        cat_lock_stat = XCATALOG_Unlock (this->ctlg_handle);
        if ((cat_lock_stat != XSTATUS_OK) && (status == XSTATUS_OK))
            status = cat_lock_stat;
    }
    XDEBUG_LOW_REPORT_3(0u ,"(%d)cat_lock_stat:%d status:%d \n",this->prog_id, cat_lock_stat, status);		
    return status;
}
/*===========================================================================*/
PKGFUNC XSTATUS CELOADER_Import(_in_out_ CELOADER *this)
{
    XDEBUG_DEFINE_FUNC(CELOADER_Import)
    XSTATUS status = XSTATUS_OK;
  
    status = CELOADER_StartImport(this);
    XERR_AB(status == XSTATUS_OK);
    
XDEBUG_EXIT_POINT;
    if(status != XSTATUS_OK)
    {
        status = CELOADER_CloseMHCSession(this);
        if(status != XSTATUS_OK)
        {
            XDEBUG_ASSERT("We can't do import and we couldn't destroy the MHC session!\n");
            CELOADER_FSM(this,E_CELOADER_EVENT_SESSION_DESTROYED); /*try to recover in release version*/
        }
    }

    return status;
}

/*===========================================================================*/

PKGFUNC XSTATUS CELOADER_SetFECM(_in_out_ CELOADER *this)
{
     XDEBUG_DEFINE_FUNC(CELOADER_StartImport)
    XSTATUS status = XSTATUS_OK;
    XUCHAR *ca_buff = XNULL;
    XULONG ca_buff_length = 0;
    OFFER_MOD_PARSE offer_mod_parse;
    XULONG fecm_offset = 0;
    XULONG fecm_length = 0;
    XUSHORT system_id = 0;
    XCDATA fecm_data = {NULL,0};
    
    /*Do we need CA object?*/
    if(this->module_list&CELOADER_MODULE_LIST_CA)
    {
        /*If CA needed we can't do the postprocessing without it*/
        XERR_GO(this->current_status & BDLMGR_CE_STATUS_CA_ACQUIRED);
        {
			
            status = OBJECT_LDR_GetObject(&(this->ca_ldr),&ca_buff,&ca_buff_length);
            XERR_AB(status == XSTATUS_OK);
            /*parse the offer_mod and get the FECM*/
            status = OFFER_MOD_PARSE_Construct(&offer_mod_parse,ca_buff,ca_buff_length);
            XERR_AB(status == XSTATUS_OK);
	     status = XCA_GetCASystemID(&system_id);
	     XERR_AB(status == XSTATUS_OK); 
	     XDEBUG_LOW_REPORT_1(0u,"CA system id used for FEC parsing  = %d .",system_id);
            status = OFFER_MOD_PARSE_GetFECM(&offer_mod_parse,&fecm_offset,&fecm_length,true,system_id );
            XERR_AB(status == XSTATUS_OK);
            /*Update the ca buff and length*/
            //ca_buff = ca_buff + fecm_offset;
            //ca_buff_length = fecm_length;
	     fecm_data.data = (ca_buff + fecm_offset);
            fecm_data.length = fecm_length;

             status = 	CELOADER_SetFECMInCatalogue(this, &fecm_data);
	      XERR_AB(status == XSTATUS_OK);
            status = OFFER_MOD_PARSE_Destruct(&offer_mod_parse);
            XERR_AB(status == XSTATUS_OK);

			
        }
    }
    
XDEBUG_EXIT_POINT;



    return status;
}


/*===========================================================================*/
PRVFUNC XSTATUS CELOADER_SetFECMInCatalogue(_in_out_ CELOADER *this,_in_  XCDATA *fecm_data)
{
    XDEBUG_DEFINE_FUNC(CELOADER_setFECMinCatalogue)
    XSTATUS status = XSTATUS_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/
    XPROGHANDLE prog_handle=XPROGHANDLE_ILLEGAL;
    
    /*lock catalog*/
    cat_lock_stat = XCATALOG_Lock (this->ctlg_handle);
    status = cat_lock_stat;
    XERR_GO(status == XSTATUS_OK);
    
    status = XCATALOG_FindById (this->ctlg_handle,&prog_handle,this->prog_id);
    XERR_GO(status == XSTATUS_OK);

    status = XCATALOG_SetPropData (this->ctlg_handle, prog_handle,E_XCATALOG_PROP_PURCHASE_PACKETS , (XCDATA *)fecm_data );
    XERR_GO(status == XSTATUS_OK);
    status = XCATALOG_SetPropBool (this->ctlg_handle, prog_handle,E_XCATALOG_PROP_PURCHASE_PACKET_VALID , XTRUE );
    XERR_GO(status == XSTATUS_OK);

    XDEBUG_LOW_REPORT_2(0u ,"(%d)The E_XCATALOG_PROP_BDL_MGR_STATUS was updated:0x%x",this->prog_id,this->current_status);
    
XDEBUG_EXIT_POINT;    
    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
    {
        cat_lock_stat = XCATALOG_Unlock (this->ctlg_handle);
        if ((cat_lock_stat != XSTATUS_OK) && (status == XSTATUS_OK))
            status = cat_lock_stat;
    }
    XDEBUG_LOW_REPORT_3(0u ,"(%d)cat_lock_stat:%d status:%d \n", this->prog_id,cat_lock_stat, status);		
    return status;
}



/*===========================================================================*/
PRVFUNC XSTATUS CELOADER_StartImport(_in_out_ CELOADER *this)
{
    XDEBUG_DEFINE_FUNC(CELOADER_StartImport)
    XSTATUS status = XSTATUS_OK;
    XUCHAR *ca_buff = XNULL;
    XULONG ca_buff_length = 0;
    OFFER_MOD_PARSE offer_mod_parse;
    XULONG oecm_bundle_offset = 0;
    XULONG oecm_bundle_length = 0;
    
    /*Do we need CA object?*/
    if(this->module_list&CELOADER_MODULE_LIST_CA)
    {
        /*If CA needed we can't do the postprocessing without it*/
        XERR_GO(this->current_status & BDLMGR_CE_STATUS_CA_ACQUIRED);
        {
            status = OBJECT_LDR_GetObject(&(this->ca_ldr),&ca_buff,&ca_buff_length);
            XERR_AB(status == XSTATUS_OK);
            /*parse the offer_mod and extract the OECM Bundle*/
            status = OFFER_MOD_PARSE_Construct(&offer_mod_parse,ca_buff,ca_buff_length);
            XERR_AB(status == XSTATUS_OK);
            status = OFFER_MOD_PARSE_GetOECMBundle(&offer_mod_parse,&oecm_bundle_offset,&oecm_bundle_length);
            XERR_AB(status == XSTATUS_OK);
            /*Update the ca buff and length*/
            ca_buff = ca_buff + oecm_bundle_offset;
            ca_buff_length = oecm_bundle_length;
            status = OFFER_MOD_PARSE_Destruct(&offer_mod_parse);
            XERR_GO(status == XSTATUS_OK);
        }
    }
    status = IMPORT_MD_Import(&(this->import_md),&(this->ce_info),ca_buff,ca_buff_length);
    XERR_AB(status == XSTATUS_OK);
    status = CELOADER_StatusUpdate(this,BDLMGR_CE_STATUS_IMPORT_REQUESTED,XTRUE);
    XERR_AB(status == XSTATUS_OK);
    status = CELOADER_FSM(this,E_CELOADER_EVENT_IMPORT_START); 
    XERR_AB(status == XSTATUS_OK);
    
XDEBUG_EXIT_POINT;

    return status;
}


/*===========================================================================*/
PKGFUNC XSTATUS CELOADER_UpdateContentStatus(_in_out_ CELOADER *this,_in_ LDR_STATUS event)
{
    XDEBUG_DEFINE_FUNC(CELOADER_UpdateContentStatus)
    XSTATUS status = XSTATUS_OK; 
	
	if(this->state != E_CELOADER_STATE_MERGE_ASSETS)
	    return status;
	    
    switch(event)
    {
        case LDR_STATUS_LOADING_ABORTED:
            XDEBUG_LOW_REPORT_1(0u ,"(%d)LDR_STATUS_LOADING_ABORTED\n",this->prog_id);
            CELOADER_ModuleLoadingStopped(this);
            break;
        case LDR_STATUS_LOADED:
            XDEBUG_LOW_REPORT_1(0u ,"(%d)LDR_STATUS_LOADED\n",this->prog_id);
            CELOADER_ModuleLoadingStopped(this);
            break;
        default:
            status = XSTATUS_ERROR;
            XDEBUG_ASSERT_ZERO("ILLEGAL EVENT!!!");
            break;
    }
    
/*XDEBUG_EXIT_POINT;*/
        
    return status;
    
}


/*===========================================================================*/
PRVFUNC XSTATUS CELOADER_StartMHCSession(_in_out_ CELOADER *this, _out_ XBOOL *is_app_found)
{
    XDEBUG_DEFINE_FUNC(CELOADER_StartMHCSession)

#ifdef XTVSER_DAI_BDL_DELIVERY
    DIAG_DECLARE_FUNCTION("CELOADER_StartMHCSession");
#endif
    XSTATUS status = XSTATUS_OK;
    MHC_API_STATUS mhc_status = MHC_API_STATUS_OK;
    MHC_API_SESSION_INFO    session_info;
    MHC_API_APPLICATION_INFO app_info[4];/*TODO see if we can allocate only one slot and move over the application instances*/
    XUCHAR number_of_instances = 0;
    MHC_API_SESSION_EXTRA_DATA extra_data;
    int i;
    
    *is_app_found = XFALSE;
    /*Retrieve the some information*/
    mhc_status = MHC_API_CLIENT_GetApplicationInformation(*this->mhc_client_handle,0,4,app_info,&number_of_instances);
    XERR_GO_P(mhc_status , MHC_API_STATUS_OK);
    XDEBUG_LOW_REPORT_3(0u ,"(%d)Search for the xconnection:0x%x, number of instances:%d\n",this->prog_id,this->xconn,number_of_instances);
    for(i=0;i<number_of_instances;i++)
    {
        XDEBUG_LOW_REPORT_3(0u ,"(%d)Instance:%d, xconnection:0x%x \n",this->prog_id,i,app_info[i].media_connection);
        if(app_info[i].media_connection == this->xconn)
        {
            session_info.app_id = app_info[i].app_id;
            session_info.app_pid = app_info[i].app_pid;
            *is_app_found = XTRUE;
            break;
        }
    }
    
    /*if application is not found we can't open the session therefore we will wait till the next try*/
    if(*is_app_found == XTRUE)
    {
        /*Create session for the CE*/
        extra_data.data_type = MHC_API_SESSION_DATA_TYPE_AC_TIMEOUT;
        extra_data.data = XNULL;
        session_info.extra_data_count = 1;
        session_info.extra_data = &extra_data;
        session_info.media_connection = this->xconn;
        session_info.max_open_files = 3; /*Index,CA,Catalog*/
        session_info.flags = MHC_API_SESSION_FLAG_ACQUIRE_AC;
        XDEBUG_LOW_REPORT_5(0u ,"(%d)Open session app_id:%d, pid:0x%X, XCONNECTION:0x%X, max_open_files:%d\n",this->prog_id,
                                session_info.app_id,session_info.app_pid,session_info.media_connection,session_info.max_open_files);
        mhc_status = MHC_API_SESSION_CreateSession (*this->mhc_client_handle,&this->mhc_session_handle,&session_info );
        XERR_GO_P(mhc_status , MHC_API_STATUS_OK);
#ifdef XTVSER_DAI_BDL_DELIVERY
        DIAG_PMON_CE_LOADER_STATE(BDLM_diag_segment_id,this->prog_id,"mhc-session-created");
#endif
    }          
               
 XDEBUG_EXIT_POINT;
    if(mhc_status !=MHC_API_STATUS_OK)
        status=XSTATUS_ERROR;
        
    return status;
    
}

/*===========================================================================*/
PRVFUNC XSTATUS CELOADER_StartLoadingIfRequired(_in_out_ CELOADER *this,_out_ XBOOL *is_load)
{
    XDEBUG_DEFINE_FUNC(CELOADER_StartLoadingIfRequired)
    XSTATUS status = XSTATUS_OK;
    MHC_API_STATUS mhc_status = MHC_API_STATUS_OK;
    XUSHORT module_count = 0;
    MHC_API_NM_MODULE_INFO   module_info;
    XUSHORT retrieve_module_count = 1; /*we want to load only one each time*/
    int module_index;
    XBOOL is_loading_requested = XFALSE;
    
    *is_load = XFALSE;
    
    mhc_status = MHC_API_ACNM_GetModuleCount (this->mhc_session_handle,&module_count);
    XDEBUG_LOW_REPORT_4(0u ,"(%d)MHC_API_ACNM_GetModuleCount() [in]session_handle:0x%x, [out]module_count:%d, status:0x%x\n",this->prog_id,this->mhc_session_handle,module_count,mhc_status);
    XERR_GO_P(mhc_status , MHC_API_STATUS_OK);
    
    if(module_count > 0)
    {
        for(module_index=0;module_index<module_count;module_index++)
        {
            mhc_status = MHC_API_ACNM_GetModuleInfoByIndex (this->mhc_session_handle,module_index,1,&module_info,&retrieve_module_count);
            XERR_GO_P(mhc_status , MHC_API_STATUS_OK);
            XERR_GO_P(retrieve_module_count , 1);
            XDEBUG_LOW_REPORT_3(0u ,"(%d)Try to load module name:%s, module_index:%d\n",this->prog_id,module_info.name,module_index);
            status = CELOADER_StartModuleLoadingByName(this,module_info.name,&is_loading_requested);
            *is_load = *is_load || is_loading_requested;
            if(status != XSTATUS_OK)
            {
                XDEBUG_ERROR_3(0u ,"(%d)Failed to start loading, module_name:%s, module_index:%d\n",this->prog_id,module_info.name,module_index);
                this->loading_failed = XTRUE;
            }
            if(!XDEBUG_CHECK_P( status,XSTATUS_OK ))
                status = XSTATUS_OK;/*nothing we can do if an error occur*/
        }
    }
               
XDEBUG_EXIT_POINT;
    if(mhc_status !=MHC_API_STATUS_OK)
        status=XSTATUS_ERROR;
        
    return status;
}

/*===========================================================================*/
PRVFUNC XSTATUS CELOADER_StartModuleLoadingByName(_in_out_ CELOADER *this,_out_ XUCHAR *module_name,_out_ XBOOL *is_loading_requested)
{
    XDEBUG_DEFINE_FUNC(CELOADER_StartModuleLoadingByName)
    XSTATUS status = XSTATUS_OK;
    
    *is_loading_requested = XFALSE;
    
    /*Load the module according to the name*/
    if( (strcmp((char*)module_name,(char*)CELOADER_INDEX_MODULE_NAME) == 0) )
    {
        this->module_list = this->module_list|CELOADER_MODULE_LIST_INDEX;
        if((~this->current_status) & BDLMGR_CE_STATUS_INDEX_ACQUIRED)
        {
            XDEBUG_CHECK1(XSTATUS_OK == CELOADER_StatusUpdate(this,BDLMGR_CE_STATUS_INDEX_REQUESTED|BDLMGR_CE_STATUS_INDEX_STOPPED|BDLMGR_CE_STATUS_INDEX_ACQUIRED,XFALSE));
            status = OBJECT_LDR_Start(&(this->index_ldr),this->mhc_session_handle,&(this->ce_info),E_OBJECT_LDR_TYPE_DISK,(XUCHAR*)CELOADER_INDEX_MODULE_NAME);
            if(status == XSTATUS_OK)
                *is_loading_requested = XTRUE;
            XERR_GO(status == XSTATUS_OK);
            status = CELOADER_StatusUpdate(this,BDLMGR_CE_STATUS_INDEX_REQUESTED,XTRUE);
            XERR_GO(status == XSTATUS_OK);
        }
    }
    else if( strcmp((char*)module_name,(char*)CELOADER_CA_MODULE_NAME) == 0 )
    {
        this->module_list = this->module_list|CELOADER_MODULE_LIST_CA;
        if((~this->current_status) & BDLMGR_CE_STATUS_CA_ACQUIRED)
        {
            XDEBUG_CHECK1(XSTATUS_OK == CELOADER_StatusUpdate(this,BDLMGR_CE_STATUS_CA_REQUESTED|BDLMGR_CE_STATUS_CA_STOPPED|BDLMGR_CE_STATUS_CA_ACQUIRED,XFALSE));
            status = OBJECT_LDR_Start(&(this->ca_ldr),this->mhc_session_handle,&(this->ce_info),E_OBJECT_LDR_TYPE_RAM,(XUCHAR*)CELOADER_CA_MODULE_NAME);
           if(status == XSTATUS_OK)
               *is_loading_requested = XTRUE;
           XERR_GO(status == XSTATUS_OK);
           status = CELOADER_StatusUpdate(this,BDLMGR_CE_STATUS_CA_REQUESTED,XTRUE);
           XERR_GO(status == XSTATUS_OK);
        }
    }
    else if( strcmp((char*)module_name,(char*)CELOADER_CATALOG_MODULE_NAME) == 0 )
    {
        this->module_list = this->module_list|CELOADER_MODULE_LIST_CATALOG;
        if((~this->current_status) & BDLMGR_CE_STATUS_CATALOG_ACQUIRED)
        {
            XDEBUG_CHECK1(XSTATUS_OK == CELOADER_StatusUpdate(this,BDLMGR_CE_STATUS_CATALOG_REQUESTED|BDLMGR_CE_STATUS_CATALOG_STOPPED|BDLMGR_CE_STATUS_CATALOG_ACQUIRED,XFALSE));
            status = OBJECT_LDR_Start(&(this->catalog_ldr),this->mhc_session_handle,&(this->ce_info),E_OBJECT_LDR_TYPE_RAM,(XUCHAR*)CELOADER_CATALOG_MODULE_NAME);
           if(status == XSTATUS_OK)
               *is_loading_requested = XTRUE;
           XERR_GO(status == XSTATUS_OK);
           status = CELOADER_StatusUpdate(this,BDLMGR_CE_STATUS_CATALOG_REQUESTED,XTRUE);
           XERR_GO(status == XSTATUS_OK);
       }
    }
    else
    {
        XDEBUG_ERROR_1(0u ,"Unfamiliar module, module_name:%s\n",module_name);
    }
    
XDEBUG_EXIT_POINT;
        
    return status;
}
/*===========================================================================*/
PRVFUNC XBOOL CELOADER_ProcessMessage( _in_ BDLM_XMSG  *msg, _in_ void* prv_data)
{
    XDEBUG_DEFINE_FUNC(CELOADER_ProcessMessage)
    CELOADER *this=(CELOADER*)prv_data;
    XSTATUS status = XSTATUS_OK;
       
    switch(msg->XTYPE)
    {
        case E_CELOADER_INTERNAL_EVENT_NFY_JOB_SESSION_ACQUIRED:
            CELOADER_FSM(this,E_CELOADER_EVENT_SESSION_ACQUIRED);
            break;
            
        case E_CELOADER_INTERNAL_EVENT_NFY_JOB_SESSION_TIMEOUT:
        /*TODO: what to do here?*/
            break;
            
        case E_CELOADER_INTERNAL_EVENT_NFY_JOB_SESSION_DESTROYED:
            CELOADER_FSM(this,E_CELOADER_EVENT_SESSION_DESTROYED);
            break;
            
        case E_CELOADER_INTERNAL_EVENT_NFY_JOB_SESSION_SUSPENDED:
            CELOADER_FSM(this,E_CELOADER_EVENT_SESSION_SUSPENDED);
            break;
            
        case E_CELOADER_INTERNAL_EVENT_NFY_MERGE_ASSETS_SUCCEED:
            /*copy the index file if is not acquired in the new instance but in the old copy it is acquired*/
            
            /*Delete the old asset*/
            status = CELOADER_DeleteAsset(this,this->secondary_prog_id);
            XERR_GO(status == XSTATUS_OK);

            /*Put anyway suspended status until it will update by XPVR*/
            status = CELOADER_SetEventStatus(this,E_XEVENT_STAT_SUSPENDED_RECORDING);
            XERR_GO(status == XSTATUS_OK);
            
            /*Clear the content flag*/
            status = CELOADER_StatusUpdate(this,BDLMGR_CE_STATUS_CONTENT_SUSPENDED,XFALSE);
            XERR_GO(status == XSTATUS_OK);
            
            /*Update the status of the new asset*/
            this->ce_status_cb(E_CELOADER_EVENT_NFY_CONTENT_STATUS_UPDATED,this->client_data);
            
            if(this->current_status & BDLMGR_CE_STATUS_CONTENT_ACQUIRED)
            {
            CELOADER_FSM(this,E_CELOADER_EVENT_PAD_ASSET);
            status = CELOADER_PadAsset(this);
            XERR_GO(status == XSTATUS_OK);
            if (status != XSTATUS_OK)
            {
                XDEBUG_ASSERT("Start padding failed !\n");
                this->ce_status_cb(E_CELOADER_EVENT_NFY_PP_FAILED,this->client_data);
            }
            }
            else
            {
                this->ce_status_cb(E_CELOADER_EVENT_NFY_PP_FAILED,this->client_data);
            }
            break;

        case E_CELOADER_INTERNAL_EVENT_NFY_MERGE_ASSETS_FAILED:
            /*Delete the old asset*/
            status = CELOADER_DeleteAsset(this,this->secondary_prog_id);
            /*XERR_GO(status == XSTATUS_OK);*/
            /*Delete the old asset*/
            status = CELOADER_DeleteAsset(this,this->prog_id);
            /*XERR_GO(status == XSTATUS_OK);*/
            this->ce_status_cb(E_CELOADER_EVENT_NFY_PP_FAILED,this->client_data);
            break;

        case E_CELOADER_INTERNAL_EVENT_NFY_PAD_ASSET_SUCCEED:
            status = CELOADER_PPCloseSession(this);
            XERR_AB(status == XSTATUS_OK);

            if( CELOADER_IsLoadingEnded(this) )
            {
                this->ce_status_cb(E_CELOADER_EVENT_NFY_PP_SUCCEED,this->client_data);
            }
            else
            {
                this->ce_status_cb(E_CELOADER_EVENT_NFY_PP_FAILED,this->client_data);
            }
            break;

        case E_CELOADER_INTERNAL_EVENT_NFY_PAD_ASSET_FAILED:
            status = CELOADER_DeleteAsset(this,this->prog_id);
            /*XERR_GO(status == XSTATUS_OK);*/
            this->ce_status_cb(E_CELOADER_EVENT_NFY_PP_FAILED,this->client_data);
            break;
            
        default:
            break;
    }
    
XDEBUG_EXIT_POINT;

    return XTRUE;
}

/*===========================================================================*/
/*The state machine*/
PRVFUNC XSTATUS CELOADER_FSM(CELOADER *this,CELOADER_EVENT event)
{
    XDEBUG_DEFINE_FUNC(CELOADER_FSM)
    XSTATUS status = XSTATUS_OK;
    XBOOL is_load = XFALSE;
    XBOOL is_app_found = XFALSE;
    
    XDEBUG_LOW_REPORT_5(0u ,"(%d)BDLM_FSM Enter: state:[%d]%s, event:[%d]%s!",this->prog_id,this->state,state_names[this->state],event,event_names[event]);
    /*Initialize the CE*/
    switch(this->state)
    {
        case E_CELOADER_STATE_IDLE:  
            switch(event)
            {
                case E_CELOADER_EVENT_START_SESSION:
                    if(this->current_status & BDLMGR_CE_STATUS_IMPORT_SUCCEED)
                    {/*if we already import successfully */
                        XDEBUG_LOW_REPORT_1(0u ,"Import is already done! prog_id:%d\n",this->prog_id);
                        this->state = E_CELOADER_STATE_IMPORT_START;
                        CELOADER_FSM(this,E_CELOADER_EVENT_IMPORT_ENDED);
                    }
                    else
                    {/*in case we need to load/import*/
                        status = CELOADER_StartMHCSession(this,&is_app_found);
                        XERR_AB(status == XSTATUS_OK);
                        if(is_app_found == XTRUE)
                        {
                            this->state = E_CELOADER_STATE_PENDING_SESSION;
                        }
                        else
                        {
                            this->state = E_CELOADER_STATE_WAIT_FOR_APPLICATION;
                        }
                    }
                    break;
                
                case E_CELOADER_EVENT_APPLICATION_FOUND:
                    /*ignored*/
                    break;
                  
                case E_CELOADER_EVENT_STOP_LOADING: 
                    CELOADER_EndOfLoadingNfy(this);
                    break;
                    
                case E_CELOADER_EVENT_SESSION_SUSPENDED:
                    /*ignored*/
                    break;
                    
                case E_CELOADER_EVENT_CLOSE_CE:
                    this->state = E_CELOADER_STATE_CLOSE;
                    this->ce_status_cb(E_CELOADER_EVENT_NFY_CLOSED,this->client_data);
                    break;
                    
                case E_CELOADER_EVENT_SESSION_ACQUIRED:
                case E_CELOADER_EVENT_SESSION_TIMEOUT:
                case E_CELOADER_EVENT_SESSION_DESTROYED:
                case E_CELOADER_EVENT_START_LOADING:     
                case E_CELOADER_EVENT_LOADING_ENDED:    
                case E_CELOADER_EVENT_IMPORT_START: 
                case E_CELOADER_EVENT_IMPORT_ENDED:
                case E_CELOADER_EVENT_DESTRUCT:
                case E_CELOADER_EVENT_MERGE_ASSET:
                case E_CELOADER_EVENT_PAD_ASSET:
                    XDEBUG_ASSERT_ZERO("ILLEGAL EVENT in this state!!!");
                    break;
                    
                default:
                    XDEBUG_ASSERT_ZERO("ILLEGAL EVENT!!!");
                    break;
            }
            break;
                    
        case E_CELOADER_STATE_WAIT_FOR_APPLICATION:
            switch(event)
            {
                case E_CELOADER_EVENT_APPLICATION_FOUND:
                     status = CELOADER_StartMHCSession(this,&is_app_found);
                     XERR_AB(status == XSTATUS_OK);
                     if(is_app_found == XTRUE)
                     {
                        this->state = E_CELOADER_STATE_PENDING_SESSION;
                     }
                    break;
                    
                case E_CELOADER_EVENT_STOP_LOADING:
                    CELOADER_EndOfLoadingNfy(this);
                    break;

                case E_CELOADER_EVENT_SESSION_SUSPENDED:
                case E_CELOADER_EVENT_START_SESSION:
                    /*ignored*/
                    break;
                    
                case E_CELOADER_EVENT_CLOSE_CE:
                    this->state = E_CELOADER_STATE_CLOSE;
                    this->ce_status_cb(E_CELOADER_EVENT_NFY_CLOSED,this->client_data);
                    break;
                    
                case E_CELOADER_EVENT_SESSION_ACQUIRED:
                case E_CELOADER_EVENT_SESSION_TIMEOUT:
                case E_CELOADER_EVENT_SESSION_DESTROYED:
                case E_CELOADER_EVENT_START_LOADING:     
                case E_CELOADER_EVENT_LOADING_ENDED:    
                case E_CELOADER_EVENT_MERGE_ASSET:
                case E_CELOADER_EVENT_PAD_ASSET:   
                case E_CELOADER_EVENT_IMPORT_START: 
                case E_CELOADER_EVENT_IMPORT_ENDED:
                case E_CELOADER_EVENT_DESTRUCT:
                    XDEBUG_ASSERT_ZERO("ILLEGAL EVENT in this state!!!");
                    break;
                    
                default:
                    XDEBUG_ASSERT_ZERO("ILLEGAL EVENT!!!");
                    break;
            }
            break;

        case E_CELOADER_STATE_PENDING_SESSION:
            switch(event)
            {
                case E_CELOADER_EVENT_SESSION_ACQUIRED:
                    status = CELOADER_StartLoadingIfRequired(this,&is_load);
                    if(status == XSTATUS_OK)
                    {
                        this->state = E_CELOADER_STATE_LOADING_START;
                        if(is_load == XFALSE)
                        {/*we need just need to import*/
                            CELOADER_ModuleLoadingStopped(this);
                        }
                    }
                    else /*an error occur we have to yell on it*/
                    {
                        XDEBUG_ERROR_1(0u ,"Failed to get the objects for the current CE! prog_id:%d",this->prog_id);
                        /*TODO: what else to do here???*/
                    }
                    break;
                    
                case E_CELOADER_EVENT_SESSION_TIMEOUT:
                /*nothing to do here for now*/
                    break;
                
                case E_CELOADER_EVENT_STOP_LOADING: 
                    CELOADER_EndOfLoadingNfy(this);
                    break;
                         
                case E_CELOADER_EVENT_APPLICATION_FOUND:
                case E_CELOADER_EVENT_SESSION_SUSPENDED:
                case E_CELOADER_EVENT_START_SESSION:
                    /*ignored*/
                    break;
                    
                case E_CELOADER_EVENT_SESSION_DESTROYED:
                    this->ce_status_cb(E_CELOADER_EVENT_NFY_CLOSED,this->client_data);
                    break;
                    
                case E_CELOADER_EVENT_CLOSE_CE:
                    this->state = E_CELOADER_STATE_CLOSE;
                    status = CELOADER_CloseMHCSession(this);
                    if(status != XSTATUS_OK)
                    {
                        XDEBUG_ASSERT("We couldn't destroy the MHC session!\n");
                        CELOADER_FSM(this,E_CELOADER_EVENT_SESSION_DESTROYED); /*try to recover in release version*/
                    }
                    break;
                    
                case E_CELOADER_EVENT_START_LOADING:    
                case E_CELOADER_EVENT_LOADING_ENDED:    
                case E_CELOADER_EVENT_MERGE_ASSET:
                case E_CELOADER_EVENT_PAD_ASSET: 
                case E_CELOADER_EVENT_IMPORT_START: 
                case E_CELOADER_EVENT_IMPORT_ENDED:
                case E_CELOADER_EVENT_DESTRUCT:
                    XDEBUG_ASSERT_ZERO("ILLEGAL EVENT in this state!!!");
                    break;
                    
                default:
                    XDEBUG_ASSERT_ZERO("ILLEGAL EVENT!!!");
                    break;
            }
            break;
        case E_CELOADER_STATE_LOADING_START:
            switch(event)
            {     
                case E_CELOADER_EVENT_LOADING_ENDED:
                case E_CELOADER_EVENT_STOP_LOADING:
                    this->state = E_CELOADER_STATE_LOADING_ENDED;
                    CELOADER_EndOfLoadingNfy(this);
                    break;
                
                case E_CELOADER_EVENT_SESSION_TIMEOUT:
                /*nothing to do here for now*/
                    break;
                    
                case E_CELOADER_EVENT_APPLICATION_FOUND:
                case E_CELOADER_EVENT_START_SESSION:
                    /*ignored*/
                    break;
                    
                case E_CELOADER_EVENT_SESSION_SUSPENDED:
                    this->state = E_CELOADER_STATE_SESSION_SUSPENDED;
                    break;
                    
                case E_CELOADER_EVENT_CLOSE_CE:
                case E_CELOADER_EVENT_SESSION_DESTROYED:
                case E_CELOADER_EVENT_SESSION_ACQUIRED:
                case E_CELOADER_EVENT_START_LOADING:   
                case E_CELOADER_EVENT_MERGE_ASSET:
                case E_CELOADER_EVENT_PAD_ASSET: 
                case E_CELOADER_EVENT_IMPORT_START: 
                case E_CELOADER_EVENT_IMPORT_ENDED:
                case E_CELOADER_EVENT_DESTRUCT:
                    XDEBUG_ASSERT_ZERO("ILLEGAL EVENT in this state!!!");
                    break;
                  
                default:
                    XDEBUG_ASSERT_ZERO("ILLEGAL EVENT!!!");
                    break;
            }
            break;
        case E_CELOADER_STATE_SESSION_SUSPENDED:
            switch(event)
            {    
                case E_CELOADER_EVENT_LOADING_ENDED:
                    this->state = E_CELOADER_STATE_LOADING_ENDED;
                    CELOADER_EndOfLoadingNfy(this);
                    break;
                    
                case E_CELOADER_EVENT_SESSION_ACQUIRED:
                    this->state = E_CELOADER_STATE_PENDING_SESSION;
                    CELOADER_FSM(this,E_CELOADER_EVENT_SESSION_ACQUIRED);
                    break;
                    
                case E_CELOADER_EVENT_APPLICATION_FOUND:
                this->state = E_CELOADER_STATE_LOADING_START;
                    CELOADER_Resume(this);
                    break;
                
                case E_CELOADER_EVENT_STOP_LOADING:
                    CELOADER_EndOfLoadingNfy(this);
                    break;

                case E_CELOADER_EVENT_SESSION_SUSPENDED:
                case E_CELOADER_EVENT_START_SESSION:
                    /*ignor*/
                    break;
                    
                case E_CELOADER_EVENT_SESSION_DESTROYED:
                    this->ce_status_cb(E_CELOADER_EVENT_NFY_CLOSED,this->client_data);
                    break;
                    
                case E_CELOADER_EVENT_CLOSE_CE:
                    this->state = E_CELOADER_STATE_CLOSE;
                    status = CELOADER_CloseMHCSession(this);
                    if(status != XSTATUS_OK)
                    {
                        XDEBUG_ASSERT("We couldn't destroy the MHC session!\n");
                        CELOADER_FSM(this,E_CELOADER_EVENT_SESSION_DESTROYED); /*try to recover in release version*/
                    }
                    break;
                    
                case E_CELOADER_EVENT_SESSION_TIMEOUT:
                case E_CELOADER_EVENT_START_LOADING: 
                case E_CELOADER_EVENT_MERGE_ASSET:
                case E_CELOADER_EVENT_PAD_ASSET:
                case E_CELOADER_EVENT_IMPORT_START: 
                case E_CELOADER_EVENT_IMPORT_ENDED:
                case E_CELOADER_EVENT_DESTRUCT:
                    XDEBUG_ASSERT_ZERO("ILLEGAL EVENT in this state!!!");
                    break;
                    
                default:
                    XDEBUG_ASSERT_ZERO("ILLEGAL EVENT!!!");
                    break;
            }
            break;
        case E_CELOADER_STATE_LOADING_ENDED:
            switch(event)
            {    
                case E_CELOADER_EVENT_IMPORT_START: 
                    this->state = E_CELOADER_STATE_IMPORT_START;
                    break;
                
                case E_CELOADER_EVENT_SESSION_DESTROYED: 
                    this->ce_status_cb(E_CELOADER_EVENT_NFY_CLOSED,this->client_data);
                    break;
                    
                case E_CELOADER_EVENT_MERGE_ASSET:
                    this->state = E_CELOADER_STATE_MERGE_ASSETS;
                    break;

                case E_CELOADER_EVENT_PAD_ASSET:
                    break;
                       
                case E_CELOADER_EVENT_APPLICATION_FOUND:
                    /*ignored*/
                    break;
                    
                case E_CELOADER_EVENT_SESSION_SUSPENDED:
                case E_CELOADER_EVENT_START_SESSION:
                    /*ignor*/
                    break;
                    
                case E_CELOADER_EVENT_CLOSE_CE:
                    this->state = E_CELOADER_STATE_CLOSE;
                    status = CELOADER_CloseMHCSession(this);
                    if(status != XSTATUS_OK)
                    {
                        XDEBUG_ASSERT("We couldn't destroy the MHC session!\n");
                        CELOADER_FSM(this,E_CELOADER_EVENT_SESSION_DESTROYED); /*try to recover in release version*/
                    }
                    break;
                    
                case E_CELOADER_EVENT_SESSION_ACQUIRED:
                case E_CELOADER_EVENT_SESSION_TIMEOUT:
                case E_CELOADER_EVENT_START_LOADING:  
                case E_CELOADER_EVENT_STOP_LOADING:     
                case E_CELOADER_EVENT_LOADING_ENDED:
                case E_CELOADER_EVENT_IMPORT_ENDED:
                case E_CELOADER_EVENT_DESTRUCT:
                    XDEBUG_ASSERT_ZERO("ILLEGAL EVENT in this state!!!");
                    break;
                    
                default:
                    XDEBUG_ASSERT_ZERO("ILLEGAL EVENT!!!");
                    break;
            }
            break;
        case E_CELOADER_STATE_IMPORT_START:
            switch(event)
            { 
                case E_CELOADER_EVENT_IMPORT_ENDED:
                    this->state = E_CELOADER_STATE_IMPORT_ENDED;
                    CELOADER_EndOfImportNfy(this);
                    break;
                
                case E_CELOADER_EVENT_APPLICATION_FOUND:
                    /*ignored*/
                    break;
                      
                case E_CELOADER_EVENT_SESSION_SUSPENDED:
                case E_CELOADER_EVENT_START_SESSION:
                    /*ignor*/
                    break;
                    
                
                case E_CELOADER_EVENT_CLOSE_CE:
                case E_CELOADER_EVENT_SESSION_DESTROYED:
                case E_CELOADER_EVENT_SESSION_ACQUIRED:
                case E_CELOADER_EVENT_SESSION_TIMEOUT:
                case E_CELOADER_EVENT_START_LOADING:  
                case E_CELOADER_EVENT_MERGE_ASSET:
                case E_CELOADER_EVENT_PAD_ASSET: 
                case E_CELOADER_EVENT_STOP_LOADING:     
                case E_CELOADER_EVENT_LOADING_ENDED:    
                case E_CELOADER_EVENT_IMPORT_START:
                case E_CELOADER_EVENT_DESTRUCT:
                    XDEBUG_ASSERT_ZERO("ILLEGAL EVENT in this state!!!");
                    break;
                    
                default:
                    XDEBUG_ASSERT_ZERO("ILLEGAL EVENT!!!");
                    break;
            }
            break;
        case E_CELOADER_STATE_IMPORT_ENDED:
            switch(event)
            {
                case E_CELOADER_EVENT_SESSION_DESTROYED:
                    this->ce_status_cb(E_CELOADER_EVENT_NFY_CLOSED,this->client_data);
                    break;
                    
                case E_CELOADER_EVENT_APPLICATION_FOUND:
                    /*ignored*/
                    break;
                    
                case E_CELOADER_EVENT_SESSION_SUSPENDED:
                case E_CELOADER_EVENT_START_SESSION:
                    /*ignor*/
                    break;
                    
                case E_CELOADER_EVENT_CLOSE_CE:
                    this->state = E_CELOADER_STATE_CLOSE;
                    status = CELOADER_CloseMHCSession(this);
                    if(status != XSTATUS_OK)
                    {
                        XDEBUG_ASSERT("We couldn't destroy the MHC session!\n");
                        CELOADER_FSM(this,E_CELOADER_EVENT_SESSION_DESTROYED); /*try to recover in release version*/
                    }
                    break;
                    
                case E_CELOADER_EVENT_SESSION_ACQUIRED:
                case E_CELOADER_EVENT_SESSION_TIMEOUT:
                case E_CELOADER_EVENT_START_LOADING:
                case E_CELOADER_EVENT_MERGE_ASSET:
                case E_CELOADER_EVENT_PAD_ASSET:  
                case E_CELOADER_EVENT_STOP_LOADING:     
                case E_CELOADER_EVENT_LOADING_ENDED:    
                case E_CELOADER_EVENT_IMPORT_START: 
                case E_CELOADER_EVENT_IMPORT_ENDED:
                case E_CELOADER_EVENT_DESTRUCT:
                    XDEBUG_ASSERT_ZERO("ILLEGAL EVENT in this state!!!");
                    break;
                    
                default:
                    XDEBUG_ASSERT_ZERO("ILLEGAL EVENT!!!");
                    break;
            }
            break;
        case E_CELOADER_STATE_MERGE_ASSETS:
            switch(event)
            {
                case E_CELOADER_EVENT_SESSION_DESTROYED:
                    this->ce_status_cb(E_CELOADER_EVENT_NFY_CLOSED,this->client_data);
                    break;
                    
                case E_CELOADER_EVENT_APPLICATION_FOUND:
                    /*ignored*/
                    break;
                    
                case E_CELOADER_EVENT_SESSION_SUSPENDED:
                case E_CELOADER_EVENT_START_SESSION:
                    /*ignor*/
                    break;
                    
                case E_CELOADER_EVENT_MERGE_ASSET:
                    /*TODO: */
                    break;

                case E_CELOADER_EVENT_CLOSE_CE:
                    this->state = E_CELOADER_STATE_CLOSE;
                    status = CELOADER_CloseMHCSession(this);
                    if(status != XSTATUS_OK)
                    {
                        XDEBUG_ASSERT("We couldn't destroy the MHC session!\n");
                        CELOADER_FSM(this,E_CELOADER_EVENT_SESSION_DESTROYED); /*try to recover in release version*/
                    }
                    break;
                    
                case E_CELOADER_EVENT_PAD_ASSET:
                    this->state = E_CELOADER_STATE_PAD_ASSET;
                    break;
                    
                case E_CELOADER_EVENT_SESSION_ACQUIRED:
                case E_CELOADER_EVENT_SESSION_TIMEOUT:
                case E_CELOADER_EVENT_START_LOADING:  
                case E_CELOADER_EVENT_STOP_LOADING:     
                case E_CELOADER_EVENT_LOADING_ENDED:    
                case E_CELOADER_EVENT_IMPORT_START: 
                case E_CELOADER_EVENT_IMPORT_ENDED:
                case E_CELOADER_EVENT_DESTRUCT:
                    XDEBUG_ASSERT_ZERO("ILLEGAL EVENT in this state!!!");
                    break;
                    
                default:
                    XDEBUG_ASSERT_ZERO("ILLEGAL EVENT!!!");
                    break;
            }
            break;
        case E_CELOADER_STATE_PAD_ASSET:
            switch(event)
            {
                case E_CELOADER_EVENT_IMPORT_START: 
                    this->state = E_CELOADER_STATE_IMPORT_START;
                    break;
                    
                case E_CELOADER_EVENT_SESSION_DESTROYED:
                    this->ce_status_cb(E_CELOADER_EVENT_NFY_CLOSED,this->client_data);
                    break;
                    
                case E_CELOADER_EVENT_APPLICATION_FOUND:
                    /*ignored*/
                    break;
                    
                case E_CELOADER_EVENT_SESSION_SUSPENDED:
                case E_CELOADER_EVENT_START_SESSION:
                    /*ignor*/
                    break;
                    
                case E_CELOADER_EVENT_CLOSE_CE:
                    this->state = E_CELOADER_STATE_CLOSE;
                    status = CELOADER_CloseMHCSession(this);
                    if(status != XSTATUS_OK)
                    {
                        XDEBUG_ASSERT("We couldn't destroy the MHC session!\n");
                        CELOADER_FSM(this,E_CELOADER_EVENT_SESSION_DESTROYED); /*try to recover in release version*/
                    }
                    break;
                    
                case E_CELOADER_EVENT_PAD_ASSET:
                case E_CELOADER_EVENT_MERGE_ASSET:
                case E_CELOADER_EVENT_SESSION_ACQUIRED:
                case E_CELOADER_EVENT_SESSION_TIMEOUT:
                case E_CELOADER_EVENT_START_LOADING:  
                case E_CELOADER_EVENT_STOP_LOADING:     
                case E_CELOADER_EVENT_LOADING_ENDED:    
                case E_CELOADER_EVENT_IMPORT_ENDED:
                case E_CELOADER_EVENT_DESTRUCT:
                    XDEBUG_ASSERT_ZERO("ILLEGAL EVENT in this state!!!");
                    break;
                    
                default:
                    XDEBUG_ASSERT_ZERO("ILLEGAL EVENT!!!");
                    break;
            }
            break;

        case E_CELOADER_STATE_CLOSE:
            switch(event)
            { 
                case E_CELOADER_EVENT_SESSION_DESTROYED:
                    this->ce_status_cb(E_CELOADER_EVENT_NFY_CLOSED,this->client_data);
                    break;
                    
                case E_CELOADER_EVENT_DESTRUCT:
                    memset(this,0,sizeof(CELOADER));
                    this->state = E_CELOADER_STATE_IDLE;
                    break;
                    
                case E_CELOADER_EVENT_SESSION_SUSPENDED:
                case E_CELOADER_EVENT_SESSION_TIMEOUT:
                case E_CELOADER_EVENT_SESSION_ACQUIRED:
                    /*ignor*/
                    break;
                    
                case E_CELOADER_EVENT_CLOSE_CE:
                case E_CELOADER_EVENT_START_SESSION:
                case E_CELOADER_EVENT_PAD_ASSET:
                case E_CELOADER_EVENT_MERGE_ASSET:
                case E_CELOADER_EVENT_START_LOADING:  
                case E_CELOADER_EVENT_STOP_LOADING:     
                case E_CELOADER_EVENT_LOADING_ENDED:    
                case E_CELOADER_EVENT_IMPORT_START: 
                case E_CELOADER_EVENT_IMPORT_ENDED:
                    XDEBUG_ASSERT_ZERO("ILLEGAL EVENT in this state!!!");
                    break;
                    
                default:
                    XDEBUG_ASSERT_ZERO("ILLEGAL EVENT!!!");
                    break;
            }
            break;
            
        default:
            XDEBUG_ASSERT_ZERO("ILLEGAL SATE!!!");
            break;
    }
    
    
XDEBUG_EXIT_POINT;
     
    XDEBUG_LOW_REPORT_3(0u ,"(%d)BDLM_FSM Exit: state:[%d]%s!",this->prog_id,this->state,state_names[this->state]);
     
    return status;
}

/*===========================================================================*/
PKGFUNC XSTATUS CELOADER_StatusUpdate(_in_out_ CELOADER *this,_in_ BDLMGR_CE_STATUS status_flag, _in_ XBOOL make_active)
{
    XDEBUG_DEFINE_FUNC(CELOADER_StatusUpdate)
    XSTATUS status = XSTATUS_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/
    XPROGHANDLE prog_handle=XPROGHANDLE_ILLEGAL;
    
    /*lock catalog*/
    cat_lock_stat = XCATALOG_Lock (this->ctlg_handle);
    status = cat_lock_stat;
    XERR_GO(status == XSTATUS_OK);
    
    status = XCATALOG_FindById (this->ctlg_handle,&prog_handle,this->prog_id);
	XERR_GO(status == XSTATUS_OK);
    
    status = XCATALOG_GetPropLong(this->ctlg_handle, prog_handle, E_XCATALOG_PROP_BDL_MGR_STATUS, 
									&this->current_status);
	XERR_GO_P(status, XSTATUS_OK);

    if(make_active == XTRUE)
        this->current_status = this->current_status|status_flag;
    else
        this->current_status = this->current_status&(~status_flag);
	status = XCATALOG_SetPropLong(this->ctlg_handle, prog_handle, E_XCATALOG_PROP_BDL_MGR_STATUS, 
									this->current_status);	
	XERR_GO_P(status, XSTATUS_OK);

    XDEBUG_LOW_REPORT_2(0u ,"(%d)The E_XCATALOG_PROP_BDL_MGR_STATUS was updated:0x%x",this->prog_id,this->current_status);
    
XDEBUG_EXIT_POINT;    
    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
    {
        cat_lock_stat = XCATALOG_Unlock (this->ctlg_handle);
        if ((cat_lock_stat != XSTATUS_OK) && (status == XSTATUS_OK))
            status = cat_lock_stat;
    }
    XDEBUG_LOW_REPORT_3(0u ,"(%d)cat_lock_stat:%d status:%d \n", this->prog_id,cat_lock_stat, status);		
    return status;
}

/*===========================================================================*/
PKGFUNC BDLMGR_CE_STATUS CELOADER_GetCurrentStatus(_in_out_ CELOADER *this)
{
    XDEBUG_DEFINE_FUNC(CELOADER_GetCurrentStatus)
    
    return this->current_status;
}

/*===========================================================================*/
PRVFUNC XSTATUS CELOADER_SearchSuspended(_in_out_ CELOADER *this,_out_ char* previous_file,_out_ XBOOL *is_found)
{
    XDEBUG_DEFINE_FUNC(CELOADER_SearchSuspended)
    XSTATUS status = XSTATUS_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    XPROGHANDLE previous_prog_handle = XPROGHANDLE_ILLEGAL;
    XEVENT_STATUS event_status;							/*event status of program*/
    XULONG ucrid = 0;
    XULONG temp_ucrid = 0;
    XULONG num_items = 0;
    XULONG index = 0;

    *is_found = XFALSE;
    
    /*lock catalog*/
    cat_lock_stat = XCATALOG_Lock (this->ctlg_handle);
    status = cat_lock_stat;
    XERR_GO(status == XSTATUS_OK);
    
    status = XCATALOG_FindById (this->ctlg_handle,&prog_handle,this->prog_id);
	XERR_GO(status == XSTATUS_OK);

    status = XCATALOG_GetPropNumber (this->ctlg_handle,prog_handle,E_XCATALOG_PROP_UCRID,(XULONG *)&ucrid);
    XERR_GO(status == XSTATUS_OK);

    /*loop to find all related entries*/
	status = XCATALOG_GetNumItems (this->ctlg_handle,&num_items);
	XERR_GO(status == XSTATUS_OK);

	index = num_items;
	while(index > 0)
	{
	    index--;
        status = XCATALOG_GetItem (this->ctlg_handle,&previous_prog_handle,index);
        XERR_GO(status == XSTATUS_OK);
        if(previous_prog_handle == prog_handle)
            continue;
        status = XCATALOG_GetPropNumber (this->ctlg_handle,previous_prog_handle,E_XCATALOG_PROP_UCRID,(XULONG *)&temp_ucrid);
        XERR_GO(status == XSTATUS_OK);

        if(temp_ucrid == ucrid)
        {
            status = XCATALOG_GetPropNumber (this->ctlg_handle,previous_prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&event_status);
            XERR_GO(status == XSTATUS_OK);
            
            if (event_status == E_XEVENT_STAT_SUSPENDED_RECORDING)
            {
                status = CATALOG_GetProgramFileName(this->ctlg_handle,previous_prog_handle,(XUCHAR *)previous_file);
                XERR_GO(status == XSTATUS_OK);
                *is_found = XTRUE;

                status = XCATALOG_GetPropNumber (this->ctlg_handle,previous_prog_handle,E_XCATALOG_PROP_PROGRAM_ID,(XULONG *)&this->secondary_prog_id);
                XERR_GO(status == XSTATUS_OK);
                
                XDEBUG_LOW_REPORT_3(0u ,"(%d)A suspended program was found! prog_handle:%d directory_name:%s",this->prog_id,previous_prog_handle,previous_file);
            }
        }
	}
    
XDEBUG_EXIT_POINT;    
    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
    {
        cat_lock_stat = XCATALOG_Unlock (this->ctlg_handle);
        if ((cat_lock_stat != XSTATUS_OK) && (status == XSTATUS_OK))
            status = cat_lock_stat;
    }
    XDEBUG_LOW_REPORT_3(0u ,"(%d)cat_lock_stat:%d status:%d \n",this->prog_id, cat_lock_stat, status);		
    return status;
}

/*===========================================================================*/
PRVFUNC XSTATUS CELOADER_SetEventStatus(_in_out_ CELOADER *this,_in_ XULONG val)
{
    XDEBUG_DEFINE_FUNC(CELOADER_SetEventStatus)
    XSTATUS status = XSTATUS_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;

    /*lock catalog*/
    cat_lock_stat = XCATALOG_Lock (this->ctlg_handle);
    status = cat_lock_stat;
    XERR_GO(status == XSTATUS_OK);
    
    status = XCATALOG_FindById (this->ctlg_handle,&prog_handle,this->prog_id);
	XERR_GO(status == XSTATUS_OK);

    status = XCATALOG_SetPropNumber (this->ctlg_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,val);
    XERR_GO(status == XSTATUS_OK);
    
XDEBUG_EXIT_POINT;    
    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
    {
        cat_lock_stat = XCATALOG_Unlock (this->ctlg_handle);
        if ((cat_lock_stat != XSTATUS_OK) && (status == XSTATUS_OK))
            status = cat_lock_stat;
    }
    XDEBUG_LOW_REPORT_3(0u ,"(%d)cat_lock_stat:%d status:%d \n", this->prog_id,cat_lock_stat, status);

    return status;
}

/*===========================================================================*/
PKGFUNC XSTATUS CELOADER_GetChunkStatus(_in_out_ CELOADER *this,_out_ CHUNKSTAT_CHUNK_STATE *chunk_status)
{
    XDEBUG_DEFINE_FUNC(CELOADER_GetChunkStatus)
    XSTATUS status = XSTATUS_ERROR;
    CHUNKSTAT_HANDLE handle = CHUNKSTAT_NULL_HANDLE;
    CHUNKSTAT_STATUS cnpmon_status = CHUNKSTAT_STATUS_ERROR;
    XBOOL is_session_open = XFALSE;
    
    *chunk_status = CHUNKSTAT_STATUS_ERROR;
    
    cnpmon_status = CHUNKSTAT_OpenSession((char *)this->ce_info.filepath,&handle,XFALSE);
    XERR_GO(cnpmon_status == CHUNKSTAT_STATUS_OK);
    is_session_open = XTRUE;
    cnpmon_status = CHUNKSTAT_GetEventStatus(handle,chunk_status);
    XERR_GO(cnpmon_status == CHUNKSTAT_STATUS_OK);
    status = XSTATUS_OK;
    
XDEBUG_EXIT_POINT;   
    if(cnpmon_status != CHUNKSTAT_STATUS_OK)
        status = XSTATUS_ERROR;
    if(is_session_open)
    {
        cnpmon_status = CHUNKSTAT_CloseSession(handle);
        if(cnpmon_status != CHUNKSTAT_STATUS_OK)
        {
            XDEBUG_ERROR_2(0u ,"(%d)CHUNKSTAT_CloseSession failed! status:%d",this->prog_id,cnpmon_status);
        }
    }
    return status;
}


/*===========================================================================*/
PRVFUNC XSTATUS CELOADER_DeleteAsset(_in_out_ CELOADER *this,_in_ XPROGRAM_ID prog_id)
{
    XDEBUG_DEFINE_FUNC(CELOADER_DeleteAsset)
    XSTATUS status = XSTATUS_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XBOOL is_deleted   = XFALSE;
    
    /*lock catalog*/
    cat_lock_stat = XCATALOG_Lock (this->ctlg_handle);
    status = cat_lock_stat;
    XERR_GO(status == XSTATUS_OK);
    
    status = XCATALOG_FindById (this->ctlg_handle,&prog_handle,prog_id);
	XERR_GO(status == XSTATUS_OK);

    status = XCATALOG_GetPropBool (this->ctlg_handle,prog_handle,E_XCATALOG_PROP_IS_DELETED,(XBOOL *)&is_deleted);
    XERR_GO(status == XSTATUS_OK);
    
    if(is_deleted == XFALSE) 
	{
		status = XCATALOG_CommitDeleteItem (this->ctlg_handle,prog_handle);
        XERR_GO(status == XSTATUS_OK);
	}
	else
	{
        XDEBUG_LOW_REPORT_1(0u ,"(%d)Not deleting as program is marked to delete!",this->prog_id);
	}
    
XDEBUG_EXIT_POINT;    
    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
    {
        cat_lock_stat = XCATALOG_Unlock (this->ctlg_handle);
        if ((cat_lock_stat != XSTATUS_OK) && (status == XSTATUS_OK))
            status = cat_lock_stat;
    }
    XDEBUG_LOW_REPORT_3(0u ,"(%d)cat_lock_stat:%d status:%d \n", this->prog_id,cat_lock_stat, status);		
    return status;
}

/*===========================================================================*/
PRVFUNC XSTATUS CELOADER_MergeAssets(_in_out_ CELOADER *this)
{
    XDEBUG_DEFINE_FUNC(CELOADER_MergeAssets)
    XSTATUS status = XSTATUS_ERROR;
    CHUNKSTAT_STATUS cnpmon_status = CHUNKSTAT_STATUS_ERROR;
    
    if(this->post_process_handle != POST_PROCESS_NULL_HANDLE)
    {
        cnpmon_status = POST_PROCESS_MergeAssets(this->post_process_handle,(char *)this->ce_info.filepath,(char *)this->secondary_filepath);
        XDEBUG_LOW_REPORT_5(0u ,"(%d)Merge asset: Cnpmon handle:%d, current_file_path:%s, secondary_file_path:%s, status:%d\n", this->prog_id,this->post_process_handle,(char *)this->ce_info.filepath,(char *)this->secondary_filepath,cnpmon_status);
        XERR_GO(cnpmon_status == CHUNKSTAT_STATUS_OK);
        status = XSTATUS_OK;
    }

XDEBUG_EXIT_POINT;    
    		
    return status;
}

/*===========================================================================*/
PRVFUNC XSTATUS CELOADER_PadAsset(_in_out_ CELOADER *this)
{
    XDEBUG_DEFINE_FUNC(CELOADER_PadAsset)
    XSTATUS status = XSTATUS_ERROR;
    CHUNKSTAT_STATUS cnpmon_status = CHUNKSTAT_STATUS_ERROR;
    
    if(this->post_process_handle != POST_PROCESS_NULL_HANDLE)
    {
        cnpmon_status = POST_PROCESS_PadAsset(this->post_process_handle,(char *)this->ce_info.filepath);
        XERR_GO(cnpmon_status == CHUNKSTAT_STATUS_OK);
        status = XSTATUS_OK;
    }

XDEBUG_EXIT_POINT;    
    		
    return status;
}

/*===========================================================================*/
PRVFUNC XSTATUS CELOADER_PPOpenSession(_in_out_ CELOADER *this)
{
    XDEBUG_DEFINE_FUNC(CELOADER_PPOpenSession)
    XSTATUS status = XSTATUS_ERROR;
    CHUNKSTAT_STATUS cnpmon_status = CHUNKSTAT_STATUS_ERROR;
    
    cnpmon_status = POST_PROCESS_OpenSession(&(this->post_process_handle),CELOADER_PostProcess_Notify,(void*)this);
    XERR_GO(cnpmon_status == CHUNKSTAT_STATUS_OK);
    status = XSTATUS_OK;
    
XDEBUG_EXIT_POINT;    
    		
    return status;
}

/*===========================================================================*/
PRVFUNC XSTATUS CELOADER_PPCloseSession(_in_out_ CELOADER *this)
{
    XDEBUG_DEFINE_FUNC(CELOADER_PPCloseSession)
    XSTATUS status = XSTATUS_ERROR;
    CHUNKSTAT_STATUS cnpmon_status = CHUNKSTAT_STATUS_ERROR;
    
    if(this->post_process_handle != POST_PROCESS_NULL_HANDLE)
    {
        cnpmon_status = POST_PROCESS_CloseSession(this->post_process_handle);
        XERR_GO(cnpmon_status == CHUNKSTAT_STATUS_OK);
        status = XSTATUS_OK;
    }
    
XDEBUG_EXIT_POINT;    
    		
    return status;
}
/*===========================================================================*/
PKGFUNC XSTATUS CELOADER_GetProgramId(_in_ CELOADER *this,_out_ XPROGRAM_ID *prog_id)
{
    XDEBUG_DEFINE_FUNC(CELOADER_GetProgramId)
    
    /*XDEBUG_ASSERT( (this->state > E_CELOADER_STATE_UNDEF)&&(this->state < E_CELOADER_STATE_LAST) );*/
    if( (this->state > E_CELOADER_STATE_UNDEF)&&(this->state < E_CELOADER_STATE_LAST) )
    {   
        *prog_id = this->prog_id;
        return XSTATUS_OK;
    }
    
    *prog_id = XPROGRAM_ID_ILLEGAL;
    
    return XSTATUS_ERROR; 
}

/*===========================================================================*/
PRVFUNC void CELOADER_ModuleLoadingStopped(CELOADER *this)
{
    XDEBUG_DEFINE_FUNC(CELOADER_ModuleLoadingStopped)

    /*Check if there is any module that was requested but not acquired*/
    if( ( (this->current_status & BDLMGR_CE_STATUS_CONTENT_REQUESTED)&&(~this->current_status & BDLMGR_CE_STATUS_CONTENT_ACQUIRED)/*&&(~this->current_status & BDLMGR_CE_STATUS_CONTENT_PARTIAL)&&(~this->current_status & BDLMGR_CE_STATUS_CONTENT_SUSPENDED)&&(~this->current_status & BDLMGR_CE_STATUS_CONTENT_FAILED)*/ )||
        ( (this->current_status & BDLMGR_CE_STATUS_INDEX_REQUESTED)&&(~this->current_status & BDLMGR_CE_STATUS_INDEX_ACQUIRED)&&(~this->current_status & BDLMGR_CE_STATUS_INDEX_STOPPED) )||
        ( (this->current_status & BDLMGR_CE_STATUS_CA_REQUESTED)&&(~this->current_status & BDLMGR_CE_STATUS_CA_ACQUIRED)&&(~this->current_status & BDLMGR_CE_STATUS_CA_STOPPED) )||
        ( (this->current_status & BDLMGR_CE_STATUS_CATALOG_REQUESTED)&&(~this->current_status & BDLMGR_CE_STATUS_CATALOG_ACQUIRED)&&(~this->current_status & BDLMGR_CE_STATUS_CATALOG_STOPPED) )||
        (~this->current_status & BDLMGR_CE_STATUS_INDEX_REQUESTED) )/*the index must be requested*/
    {/*TODO: consider handling here partial and failed cases*/
        XDEBUG_LOW_REPORT_2(0u ,"(%d)We still waiting for other modules! current_status:0x%x",this->prog_id,this->current_status);
        return ;
    }
    else /*otherwise the loading was ended*/
    {
        CELOADER_FSM(this,E_CELOADER_EVENT_LOADING_ENDED);
    }
}

#if 0
/*===========================================================================*/
/*TODO: for next phase this function should be called in the moment the CE's is been scheduled */
PRVFUNC XSTATUS CELOADER_SetDefaultValues(CELOADER *this)
{
    XDEBUG_DEFINE_FUNC(CELOADER_SetDefaultValues)
    XSTATUS status = XSTATUS_OK;
    /*TODO: load default values from the disk if needed*/
#if 0
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock status*/
    XPROGHANDLE prog_handle=XPROGHANDLE_ILLEGAL;
    
    XDEBUG_LOW_REPORT_0(0u ,"Update the XCATALOG...");
    /*lock catalog*/
    cat_lock_stat = XCATALOG_Lock (this->ctlg_handle);
    status = cat_lock_stat;
    XERR_GO(status == XSTATUS_OK);
    
    status = XCATALOG_FindById (this->ctlg_handle,&prog_handle,this->prog_id);
	XERR_GO(status == XSTATUS_OK);
    
    /*TODO: for next phase this should be changed to XFALSE*/
    status = XCATALOG_SetPropBool (this->ctlg_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_CIMP,XTRUE/*XFALSE*/);
    XERR_GO(status == XSTATUS_OK);
    XDEBUG_LOW_REPORT_0(0u ,"E_XCATALOG_PROP_STRATEGY_CIMP set to XFALSE");
    XDEBUG_LOW_REPORT_0(0u ,"XCATALOG is updated!");
    
XDEBUG_EXIT_POINT;    
    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
    {
        cat_lock_stat = XCATALOG_Unlock (this->ctlg_handle);
        if ((cat_lock_stat != XSTATUS_OK) && (status == XSTATUS_OK))
            status = cat_lock_stat;
    }
#endif/*0*/
    return status;
}
#endif/*0*/

/*===========================================================================*/
PRVFUNC void CELOADER_EndOfLoadingNfy(CELOADER *this)
{
    XDEBUG_DEFINE_FUNC(CELOADER_EndOfLoadingNfy)
    
    if( CELOADER_IsLoadingEnded(this) )
    {
        this->ce_status_cb(E_CELOADER_EVENT_NFY_LOADING_ENDED,this->client_data);
    }
    else
    {    
#ifdef BDLM_HDI_SYS 
        if(this->current_status & BDLMGR_CE_STATUS_CONTENT_SUSPENDED)
            this->ce_status_cb(E_CELOADER_EVENT_NFY_LOADING_SUSPENDED,this->client_data);
        else
            this->ce_status_cb(E_CELOADER_EVENT_NFY_LOADING_STOPPED,this->client_data);
#else
        this->ce_status_cb(E_CELOADER_EVENT_NFY_LOADING_STOPPED,this->client_data);
#endif/*BDLM_HDI_SYS*/            
    }
}

/*===========================================================================*/
PRVFUNC XBOOL CELOADER_IsLoadingEnded(CELOADER *this)
{
    XDEBUG_DEFINE_FUNC(CELOADER_IsLoadingEnded)
    
    if( (this->loading_failed == XTRUE)||
        ( (this->current_status & BDLMGR_CE_STATUS_INDEX_REQUESTED)&&(~(this->current_status)  & BDLMGR_CE_STATUS_INDEX_ACQUIRED) )||
        ( (this->current_status & BDLMGR_CE_STATUS_CONTENT_REQUESTED)&&(this->current_status & BDLMGR_CE_STATUS_CONTENT_PARTIAL) )||
        ( (this->current_status & BDLMGR_CE_STATUS_CONTENT_REQUESTED)&&(this->current_status & BDLMGR_CE_STATUS_CONTENT_SUSPENDED) )||
        ( (this->current_status & BDLMGR_CE_STATUS_CONTENT_REQUESTED)&&(this->current_status & BDLMGR_CE_STATUS_CONTENT_FAILED) )||
        (~(this->current_status) & BDLMGR_CE_STATUS_INDEX_REQUESTED)||/*index is not requested = assuming download is not started*/
        ( (this->current_status & BDLMGR_CE_STATUS_CA_REQUESTED)&&(this->current_status & BDLMGR_CE_STATUS_CA_STOPPED) )||
        ( (this->current_status & BDLMGR_CE_STATUS_CATALOG_REQUESTED)&&(this->current_status & BDLMGR_CE_STATUS_CATALOG_STOPPED) ) )
    {
        return XFALSE;
    }
    
    return XTRUE;
}


/*===========================================================================*/
PRVFUNC void CELOADER_EndOfImportNfy(CELOADER *this)
{
    XDEBUG_DEFINE_FUNC(CELOADER_EndOfImportNfy)
    
    if(this->current_status & BDLMGR_CE_STATUS_IMPORT_SUCCEED) 
    {
        this->ce_status_cb(E_CELOADER_EVENT_NFY_IMPORT_DONE,this->client_data);
    }
    else if (this->current_status & BDLMGR_CE_STATUS_IMPORT_REQUESTED)
    {
        this->ce_status_cb(E_CELOADER_EVENT_NFY_IMPORT_FAIL,this->client_data);
    }
    else
    {    
        this->ce_status_cb(E_CELOADER_EVENT_NFY_IMPORT_FAIL,this->client_data);
        XDEBUG_LOW_REPORT_1(0u ,"(%d)Import was not requested!!!",this->prog_id);
    }
}
/*===========================================================================*/
PRVFUNC XSTATUS CELOADER_SuspendMHCSession(CELOADER *this)
{
    XDEBUG_DEFINE_FUNC(CELOADER_SuspendMHCSession)
    XSTATUS status = XSTATUS_OK;
    MHC_API_STATUS mhc_status = MHC_API_STATUS_OK;
    
    /*Suspend the session*/
    XDEBUG_LOW_REPORT_1(0u ,"(%d)Session suspend was requested!!!",this->prog_id);
    mhc_status = MHC_API_SESSION_SuspendSession(this->mhc_session_handle);
    XDEBUG_CHECK_P( mhc_status,MHC_API_STATUS_OK );
    
/*XDEBUG_EXIT_POINT;*/
    if(mhc_status !=MHC_API_STATUS_OK)
        status=XSTATUS_ERROR;

    return status;
}
/*===========================================================================*/
PRVFUNC XSTATUS CELOADER_CloseMHCSession(CELOADER *this)
{
    XDEBUG_DEFINE_FUNC(CELOADER_CloseMHCSession)
    XSTATUS status = XSTATUS_OK;
    MHC_API_STATUS mhc_status = MHC_API_STATUS_OK;
    
    /*free the session*/
    if(this->mhc_session_handle != 0)
    {
        mhc_status = MHC_API_SESSION_DestroySession(this->mhc_session_handle);
        /*
        Fix:IPDAI-785
        mhc_session_handle should be cleared only after destroy notification from mhc is processed.
        The reason is sometimes the MHC destroy notification gets delayed and when it arrives late
        at BDL mgr mhc_session_handle gets cleared, causing the BDL mgr to not to process the MHC
        notification at CELOADER_MHCNotifyHandle(). This results not freeing the slot for entire
        running time. This concludes to the solution that handle clear should happen after mhc destroy
        notification is processed.
        this->mhc_session_handle = 0;
        */
        XDEBUG_CHECK_P( mhc_status,MHC_API_STATUS_OK );
    }
    
/*XDEBUG_EXIT_POINT;*/
    if(mhc_status !=MHC_API_STATUS_OK)
        status=XSTATUS_ERROR;
        
    return status;
}

/*===========================================================================*/
PRVFUNC XSTATUS CELOADER_ReleaseModuleLoaders(CELOADER *this)
{
    XDEBUG_DEFINE_FUNC(CELOADER_ReleaseModuleLoaders)
    XSTATUS status = XSTATUS_OK;
    
    /*Destruct the CE*/
    status = OBJECT_LDR_Destruct(&(this->index_ldr));
    if(!XDEBUG_CHECK_P( status,XSTATUS_OK ))
        status = XSTATUS_OK;/*nothing we can do if an error occur*/
    
    status = OBJECT_LDR_Destruct(&(this->ca_ldr));
    if(!XDEBUG_CHECK_P( status,XSTATUS_OK ))
        status = XSTATUS_OK;/*nothing we can do if an error occur*/
    
    status = OBJECT_LDR_Destruct(&(this->catalog_ldr));
    if(!XDEBUG_CHECK_P( status,XSTATUS_OK ))
        status = XSTATUS_OK;/*nothing we can do if an error occur*/
    
    status = IMPORT_MD_Destruct(&(this->import_md));
    if(!XDEBUG_CHECK_P( status,XSTATUS_OK ))
        status = XSTATUS_OK;/*nothing we can do if an error occur*/
    
/*XDEBUG_EXIT_POINT;*/
        
    return status;
}

/*===========================================================================*/
PRVFUNC XBOOL CELOADER_MHCNfySession(CELOADER *this,MHC_API_HANDLE handle,MHC_API_EVENT event)
{
    XDEBUG_DEFINE_FUNC(CELOADER_MHCNfySession)
    XBOOL is_handled = XFALSE;
    BDLM_XMSG msg;
    
    switch(event)
    {
        case MHC_API_EVENT_SESSION_AC_ACQUIRED:
            XDEBUG_LOW_REPORT_1(0u ,"(%d)MHC notification MHC_API_EVENT_SESSION_AC_ACQUIRED\n",this->prog_id);
            msg.XTYPE = E_CELOADER_INTERNAL_EVENT_NFY_JOB_SESSION_ACQUIRED;
            BDLMTASK_SendMessage(this->bdlmtask,this->task_handle,&msg);
            is_handled = XTRUE;
            break;
           
        case MHC_API_EVENT_SESSION_AC_TIMED_OUT:
            XDEBUG_LOW_REPORT_1(0u ,"(%d)MHC notification MHC_API_EVENT_MODULE_TIMED_OUT\n",this->prog_id);
            msg.XTYPE = E_CELOADER_INTERNAL_EVENT_NFY_JOB_SESSION_TIMEOUT;
            BDLMTASK_SendMessage(this->bdlmtask,this->task_handle,&msg);
            is_handled = XTRUE;
            break;
        
        case MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS:
            XDEBUG_LOW_REPORT_1(0u ,"(%d)MHC notification MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS\n",this->prog_id);
            msg.XTYPE = E_CELOADER_INTERNAL_EVENT_NFY_JOB_SESSION_SUSPENDED;
            BDLMTASK_SendMessage(this->bdlmtask,this->task_handle,&msg);
            is_handled = XTRUE;
            break;
        
        case MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS:
            XDEBUG_LOW_REPORT_1(0u ,"(%d)MHC notification MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS\n",this->prog_id);
            msg.XTYPE = E_CELOADER_INTERNAL_EVENT_NFY_JOB_SESSION_DESTROYED;
            BDLMTASK_SendMessage(this->bdlmtask,this->task_handle,&msg);
            /* Fix:IPDAI-785 Now the MHC destroy notification handled we can clear the
            mhc_seesion_handle.This was earlier done in CELOADER_CloseMHCSession() */
            this->mhc_session_handle = 0;
            is_handled = XTRUE;
            break;
            
        case MHC_API_EVENT_SESSION_SUSPENDED:
            XDEBUG_LOW_REPORT_1(0u ,"(%d)MHC notification MHC_API_EVENT_SESSION_SUSPENDED\n",this->prog_id);
            msg.XTYPE = E_CELOADER_INTERNAL_EVENT_NFY_JOB_SESSION_SUSPENDED;
            BDLMTASK_SendMessage(this->bdlmtask,this->task_handle,&msg);
            is_handled = XTRUE;
            break;
            
        default:
            XDEBUG_WARNING_3(0u ,"(%d)MHC unfamiliar notification, event:%d, session_handle:%d\n",this->prog_id,event,handle);
            break;
    }
    
    return is_handled;
}

/*===========================================================================*/
/*Notification handling*/
PRVFUNC void CELOADER_IMPORT_MD_Notify(LDR_STATUS event,void* tag)
{
    XDEBUG_DEFINE_FUNC(CELOADER_IMPORT_MD_Notify)
#ifdef XTVSER_DAI_BDL_DELIVERY
    DIAG_DECLARE_FUNCTION("CELOADER_IMPORT_MD_Notify");
#endif
    XSTATUS status = XSTATUS_OK;
    CELOADER *this = (CELOADER*)tag;
    
    switch(event)
    {
        case LDR_STATUS_IMPORT_FAILED:
            XDEBUG_LOW_REPORT_1(0u ,"(%d)IMPORT_MD notify: LDR_STATUS_IMPORT_FAILED",this->prog_id);

#ifdef XTVSER_DAI_BDL_DELIVERY
            DIAG_PMON_CE_LOADER_STATE(BDLM_diag_segment_id,this->prog_id,"import-mdi-failed");
#endif
            status = CELOADER_StatusUpdate(this,BDLMGR_CE_STATUS_IMPORT_STOPPED,XTRUE);
            CELOADER_FSM(this,E_CELOADER_EVENT_IMPORT_ENDED);
            break;
        case LDR_STATUS_IMPORT_COMPLETED:
            XDEBUG_LOW_REPORT_1(0u ,"(%d)IMPORT_MD notify: LDR_STATUS_IMPORT_COMPLETED",this->prog_id);
#ifdef XTVSER_DAI_BDL_DELIVERY
            DIAG_PMON_CE_LOADER_STATE(BDLM_diag_segment_id,this->prog_id,"import-mdi-completed");
#endif
            status = CELOADER_StatusUpdate(this,BDLMGR_CE_STATUS_IMPORT_SUCCEED,XTRUE);
            CELOADER_FSM(this,E_CELOADER_EVENT_IMPORT_ENDED);
            break;
        default:
            break;
    }
}

/*===========================================================================*/
PRVFUNC void CELOADER_PostProcess_Notify(POST_PROCESS_HANDLE handle,
										         POST_PROCESS_OPERATION operation,
									             POST_PROCESS_OPERATION_STATUS opStat,
												 void *userData)
{
    XDEBUG_DEFINE_FUNC(CELOADER_PostProcess_Notify)
    CELOADER *this = (CELOADER*)userData;
    BDLM_XMSG msg;
    
    switch(operation)
    {
        case E_POST_PROCESS_OPERATION_MERGE_ASSETS:
            XDEBUG_LOW_REPORT_2(0u ,"(%d)E_POST_PROCESS_OPERATION_MERGE_ASSETS, status:%d",this->prog_id,opStat);
            switch(opStat)
            {
                case E_POST_PROCESS_OPERATION_STATUS_SUCCSESSFUL:
                    msg.XTYPE = E_CELOADER_INTERNAL_EVENT_NFY_MERGE_ASSETS_SUCCEED;
                    break;
                case E_POST_PROCESS_OPERATION_STATUS_FAILED:
                    msg.XTYPE = E_CELOADER_INTERNAL_EVENT_NFY_MERGE_ASSETS_FAILED;
                    break;
                default:
                    XDEBUG_ASSERT_ZERO("UNKNOWN STATUS FOR OPERATION_MERGE_ASSETS !!!");
                    break;
            }
            BDLMTASK_SendMessage(this->bdlmtask,this->task_handle,&msg);
            break;
        case E_POST_PROCESS_OPERATION_PADDING_ASSET:
            XDEBUG_LOW_REPORT_2(0u ,"(%d)E_POST_PROCESS_OPERATION_PADDING_ASSET, status:%d",this->prog_id,opStat);
            switch(opStat)
            {
                case E_POST_PROCESS_OPERATION_STATUS_SUCCSESSFUL:
                    msg.XTYPE = E_CELOADER_INTERNAL_EVENT_NFY_PAD_ASSET_SUCCEED;
                    break;
                case E_POST_PROCESS_OPERATION_STATUS_FAILED:
                    msg.XTYPE = E_CELOADER_INTERNAL_EVENT_NFY_PAD_ASSET_FAILED;
                    break;
                default:
                    XDEBUG_ASSERT_ZERO("UNKNOWN STATUS FOR OPERATION_PADDING_ASSET !!!");
                    break;
            }
            BDLMTASK_SendMessage(this->bdlmtask,this->task_handle,&msg);
            break;
        default:
            XDEBUG_ASSERT_ZERO("UNKNOWN POST_PROCESS_OPERATION NOTIFICATION!!!");
            break;
    }
}

/*===========================================================================*/
PRVFUNC void CELOADER_INDEX_LDR_Notify(LDR_STATUS event,void* tag)
{
    XDEBUG_DEFINE_FUNC(CELOADER_INDEX_LDR_Notify)
#ifdef XTVSER_DAI_BDL_DELIVERY
    DIAG_DECLARE_FUNCTION("CELOADER_INDEX_LDR_Notify");
#endif
    XSTATUS status = XSTATUS_OK;
    CELOADER *this = (CELOADER*)tag;
    XBOOL is_loading_requested = XFALSE;
    
    switch(event)
    {
        case LDR_STATUS_LOADING_ABORTED:
            XDEBUG_LOW_REPORT_1(0u ,"(%d)Module notify: LDR_STATUS_LOADING_ABORTED",this->prog_id);
            if(this->state == E_CELOADER_STATE_LOADING_START)
            {
                XDEBUG_LOW_REPORT_1(0u ,"(%d)Retry again the module loading of the INDEX module",this->prog_id);
                status = CELOADER_StartModuleLoadingByName(this,(XUCHAR *)CELOADER_INDEX_MODULE_NAME,&is_loading_requested);
                XERR_GO(status == XSTATUS_OK);
                XERR_AB(is_loading_requested == XFALSE);
                if( (status == XSTATUS_OK)&&(is_loading_requested == XTRUE) ) break;
            }
            status = CELOADER_StatusUpdate(this,BDLMGR_CE_STATUS_INDEX_STOPPED,XTRUE);
            CELOADER_ModuleLoadingStopped(this);
            break;
        case LDR_STATUS_LOADED:
            XDEBUG_LOW_REPORT_1(0u ,"(%d)Module notify: LDR_STATUS_LOADED",this->prog_id);
            status = CELOADER_StatusUpdate(this,BDLMGR_CE_STATUS_INDEX_ACQUIRED,XTRUE);
#ifdef XTVSER_DAI_BDL_DELIVERY
            DIAG_PMON_CE_LOADER_STATE(BDLM_diag_segment_id,this->prog_id,"index-acquired");
#endif
            CELOADER_ModuleLoadingStopped(this);
            break;
        case LDR_STATUS_RELEASED:
            XDEBUG_LOW_REPORT_1(0u ,"(%d)Module notify: LDR_STATUS_RELEASED",this->prog_id);
            break;
        default:
            XDEBUG_ASSERT_ZERO("UNKNOWN MODULE NOTIFICATION!!!");
            break;
    }
XDEBUG_EXIT_POINT;     
}

/*===========================================================================*/
PRVFUNC void CELOADER_CA_LDR_Notify(LDR_STATUS event,void* tag)
{
    XDEBUG_DEFINE_FUNC(CELOADER_CA_LDR_Notify)
    XSTATUS status = XSTATUS_OK;
    CELOADER *this = (CELOADER*)tag;
    XBOOL is_loading_requested = XFALSE;
    
    switch(event)
    {
        case LDR_STATUS_LOADING_ABORTED:
            XDEBUG_LOW_REPORT_1(0u ,"(%d)Module notify: LDR_STATUS_LOADING_ABORTED",this->prog_id);
            if(this->state == E_CELOADER_STATE_LOADING_START)
            {
                XDEBUG_LOW_REPORT_1(0u ,"(%d)Retry again the module loading of the CA module",this->prog_id);
                status = CELOADER_StartModuleLoadingByName(this,(XUCHAR *)CELOADER_CA_MODULE_NAME,&is_loading_requested);
                XERR_GO(status == XSTATUS_OK);
                XERR_AB(is_loading_requested == XFALSE);
                if( (status == XSTATUS_OK)&&(is_loading_requested == XTRUE) ) break;
            }
            status = CELOADER_StatusUpdate(this,BDLMGR_CE_STATUS_CA_STOPPED,XTRUE);
            CELOADER_ModuleLoadingStopped(this);
            break;
        case LDR_STATUS_LOADED:
            XDEBUG_LOW_REPORT_1(0u ,"(%d)Module notify: LDR_STATUS_LOADED",this->prog_id);
            status = CELOADER_StatusUpdate(this,BDLMGR_CE_STATUS_CA_ACQUIRED,XTRUE);
            CELOADER_ModuleLoadingStopped(this);
            break;
        case LDR_STATUS_RELEASED:
            XDEBUG_LOW_REPORT_1(0u ,"(%d)Module notify: LDR_STATUS_RELEASED",this->prog_id);
        default:
            XDEBUG_ASSERT_ZERO("UNKNOWN MODULW NOTIFICATION!!!");
            break;
    }
XDEBUG_EXIT_POINT; 
}

/*===========================================================================*/
PRVFUNC void CELOADER_CATALOG_LDR_Notify(LDR_STATUS event,void* tag)
{
    XDEBUG_DEFINE_FUNC(CELOADER_CATALOG_LDR_Notify)
#ifdef XTVSER_DAI_BDL_DELIVERY
    DIAG_DECLARE_FUNCTION("CELOADER_CATALOG_LDR_Notify");
#endif
    XSTATUS status = XSTATUS_OK;
    CELOADER *this = (CELOADER*)tag;
    XUCHAR *catalog_buff = XNULL;
    XULONG catalog_buff_length = 0;
    XBOOL is_loading_requested = XFALSE;
    
    switch(event)
    {
        case LDR_STATUS_LOADING_ABORTED:
            XDEBUG_LOW_REPORT_1(0u ,"(%d)Module notify: LDR_STATUS_LOADING_ABORTED",this->prog_id);
            if(this->state == E_CELOADER_STATE_LOADING_START)
            {
                XDEBUG_LOW_REPORT_1(0u ,"(%d)Retry again the module loading of the CATALOG module",this->prog_id);
                status = CELOADER_StartModuleLoadingByName(this,(XUCHAR *)CELOADER_CATALOG_MODULE_NAME,&is_loading_requested);
                XERR_GO(status == XSTATUS_OK);
                XERR_AB(is_loading_requested == XFALSE);
                if( (status == XSTATUS_OK)&&(is_loading_requested == XTRUE) ) break;
            }
            status = CELOADER_StatusUpdate(this,BDLMGR_CE_STATUS_CATALOG_STOPPED,XTRUE);
            CELOADER_ModuleLoadingStopped(this);
            break;
        case LDR_STATUS_LOADED:
            XDEBUG_LOW_REPORT_1(0u ,"(%d)Module notify: LDR_STATUS_LOADED",this->prog_id);
			status = OBJECT_LDR_GetObject(&(this->catalog_ldr),&catalog_buff,&catalog_buff_length);
            XERR_AB(status == XSTATUS_OK);

            XDEBUG_LOW_REPORT_3(0u ,"(%d)Get catalog_object length:%d, buff:0x%x",this->prog_id,catalog_buff_length,catalog_buff);
#ifdef XTVSER_DAI_BDL_DELIVERY
            status = CELOADER_ProcessADObject(this->ctlg_handle,this->prog_id,catalog_buff,catalog_buff_length);
#else
			status = CTLG_OBJ_ProcessObject(this->prog_id,catalog_buff,catalog_buff_length);
#endif
            XERR_AB(status == XSTATUS_OK);

            status = CELOADER_StatusUpdate(this,BDLMGR_CE_STATUS_CATALOG_ACQUIRED,XTRUE);
#ifdef XTVSER_DAI_BDL_DELIVERY
            DIAG_PMON_CE_LOADER_STATE(BDLM_diag_segment_id,this->prog_id,"catalog-module-acquired-processed");
#endif
            CELOADER_ModuleLoadingStopped(this);
            break;
        case LDR_STATUS_RELEASED:
            XDEBUG_LOW_REPORT_1(0u ,"(%d)Module notify: LDR_STATUS_RELEASED",this->prog_id);
        default:
            XDEBUG_ASSERT_ZERO("UNKNOWN MODULE NOTIFICATION!!!");
            break;
    }
XDEBUG_EXIT_POINT; 
}


#ifdef XTVSER_DAI_BDL_DELIVERY
PRVFUNC XSTATUS CELOADER_ProcessADObject(_in_ XCATHANDLE cat_handle,_in_ XPROGRAM_ID prog_id,
                                        _in_ XUCHAR * catalog_obj_buf,
                                        _in_ XUSHORT length)
{
	XDEBUG_DEFINE_FUNC(CTLG_OBJ_ProcessObject)
    XSTATUS stat = XSTATUS_OK;


    XI64 in_pts,out_pts,pts_diff;
    XPROGHANDLE prog_handle;
    XI64SetLong(&in_pts,0,0);
    XI64SetLong(&out_pts,0,0);
    XI64SetLong(&pts_diff,0,0);

    stat = XCATALOG_FindById(cat_handle, &prog_handle, prog_id);

    XERR_GO(stat == X_OK);
    stat = OFFER_MOD_GetInpointOutpointPTS( catalog_obj_buf, length, &in_pts, &out_pts);

    XERR_GO(stat == X_OK);

    stat = CATALOG_SetPropXI64Internal(cat_handle,prog_handle,E_XCATALOG_PROP_AD_INPTS,&in_pts,XFALSE);

    XERR_GO(stat == X_OK);
    stat = CATALOG_SetPropXI64Internal(cat_handle, prog_handle, E_XCATALOG_PROP_AD_OUTPTS, &out_pts, XFALSE);

    XERR_GO(stat == X_OK);

    XI64Sub(&pts_diff,  &out_pts,&in_pts); /* *presult = *porigin - *poffset */

    stat = CATALOG_SetPropXI64Internal(cat_handle, prog_handle, E_XCATALOG_PROP_AD_DURATION, &pts_diff, XFALSE);

    XDEBUG_EXIT_POINT;

    return stat;


}
#endif
/*===========================================================================*/
PKGFUNC XBOOL CELOADER_IsRelated(_in_out_ CELOADER *this, _in_ XPROGRAM_ID prog_id)
{
    XDEBUG_DEFINE_FUNC(CELOADER_ConnectionIsClosed)
    
    if(this)
    {
        if(this->prog_id == prog_id)
            return XTRUE;
    }
    
    return XFALSE;
}

/*===========================================================================*/
PKGFUNC XBOOL CELOADER_MHCNotifyHandle(CELOADER *this,
                            MHC_API_HANDLE_TYPE handle_type,
                            MHC_API_HANDLE      handle,
                            MHC_API_EVENT       event,
                            MHC_API_TAG         payload )
{
    XDEBUG_DEFINE_FUNC(CELOADER_MHCNotifyHandle)
    XBOOL is_handled = XFALSE;
    
    if(handle_type == MHC_API_HANDLE_TYPE_SESSION)
    {
        if(handle == this->mhc_session_handle)
            is_handled = CELOADER_MHCNfySession(this,handle,event);
    }
    else
    {
        is_handled = OBJECT_LDR_MHCNotifyHandle(&this->index_ldr,handle,event,payload );
        if (is_handled == XFALSE)
            is_handled = OBJECT_LDR_MHCNotifyHandle(&this->ca_ldr,handle,event,payload );
        if (is_handled == XFALSE)
            is_handled = OBJECT_LDR_MHCNotifyHandle(&this->catalog_ldr,handle,event,payload );
    }
        
    return is_handled;
}

