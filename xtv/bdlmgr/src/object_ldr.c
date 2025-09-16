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
    
    Brief:
            This file implement an object downloading module using the MHC API
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <stdio.h>
#include <string.h>

#include "xtvtypes.h"
#include "bdlmgr_common.h"
#include "apimhc.h"
#include "xdebug_ng.h"
#include "object_ldr.h"
#include "ce_loader.h"
#include "xtvfsapi.h"

#ifdef SAM_API_SUPPORT
#include "sam.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, BDLM)


typedef enum _OBJECT_LDR_EVENT
{
    E_OBJECT_LDR_EVENT_UNDEF,

    E_OBJECT_LDR_EVENT_MODULE_LOADED,
    E_OBJECT_LDR_EVENT_MODULE_TIMED_OUT,
    E_OBJECT_LDR_EVENT_MODULE_CLOSE_REQUEST,
    E_OBJECT_LDR_EVENT_MODULE_ACQUISITION_FAILED,
    E_OBJECT_LDR_EVENT_MODULE_DELETE_REQUEST,

    E_OBJECT_LDR_EVENT_LAST
}OBJECT_LDR_EVENT;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
#ifdef SAM_API_SUPPORT
#define SAM_BDLMGR_CLIENT  1
#endif


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Local Functions prototypes
\*****************************************************************************/
PRVFUNC XBOOL OBJECT_LDR_ProcessMessage( _in_ BDLM_XMSG  *msg, _in_ void* prv_data);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/*Constructor*/
XSTATUS OBJECT_LDR_Construct(_in_out_ OBJECT_LDR *this, 
                            _in_ BDLMTASK *bdlmtask,
                            _in_ OBJECT_LDR_CLIENT_CB client_cb,
                            _in_ void *prv_data)
{
    XDEBUG_DEFINE_FUNC(OBJECT_LDR_Construct)
    XSTATUS status = XSTATUS_OK;
    
    this->client_cb = client_cb;
    this->prv_data = prv_data;
    this->mhc_module_handle = 0;/*TODO: change to MHC define*/
    this->buff_length = 0;
    this->buff = XNULL;
    this->bdlmtask = bdlmtask;
    this->task_handle = BDLMTASK_AddClient( bdlmtask,
                                          OBJECT_LDR_ProcessMessage,
                                          (void*)this);

    XDEBUG_LOW_REPORT_0(0u ,"Created :-)");
    
/*XDEBUG_EXIT_POINT;*/
    
    return status;
}


/*===========================================================================*/
/*Destructor*/
PKGFUNC XSTATUS OBJECT_LDR_Destruct(OBJECT_LDR *this)
{
    XDEBUG_DEFINE_FUNC(OBJECT_LDR_Destruct)
    XSTATUS status = XSTATUS_OK;

    /*We use the destroy session function, so no need to close the module from here,
      in the future if we will need to close a module we will need to implent a new 
      function let say OBJECT_LDR_Stop() and call to:
      MHC_API_MODULE_CloseModule(this->mhc_module_handle);*/

    /*Release the task handle*/
    BDLMTASK_RemoveClient(this->bdlmtask,this->task_handle);
    
    XDEBUG_LOW_REPORT_0(0u ,"Destroyed...");
    
    return status;
}


/*===========================================================================*/
/*Process external messages*/
PRVFUNC XBOOL OBJECT_LDR_ProcessMessage( _in_ BDLM_XMSG  *msg, _in_ void* prv_data)
{
    XDEBUG_DEFINE_FUNC(OBJECT_LDR_ProcessMessage)
    OBJECT_LDR *this=(OBJECT_LDR*)prv_data;
    char  file_path[MHC_API_MAX_FILE_PATH_LENGTH];
    XSTATUS status = XSTATUS_OK;

    switch(msg->XTYPE)
    {
        case E_OBJECT_LDR_EVENT_MODULE_LOADED:
            XDEBUG_LOW_REPORT_0(0u ,"******************  The module is available now  !******************\n");
            if(this->type == E_OBJECT_LDR_TYPE_RAM)
            {
                this->buff = (XUCHAR *)(msg->info.l[0]);
                this->buff_length = (XULONG)(msg->info.l[1]);
            }
            this->client_cb(LDR_STATUS_LOADED,this->prv_data);
            break;
            
        case E_OBJECT_LDR_EVENT_MODULE_TIMED_OUT:
        case E_OBJECT_LDR_EVENT_MODULE_ACQUISITION_FAILED:
            
            /*TODO: this file name is special for the index module, 
                need to find a solution in orser that the file name can be configure by the client and not here*/
            if(this->type == E_OBJECT_LDR_TYPE_DISK)
            {
                sprintf((char*)file_path,"%s\\bdl_md.idx", this->ce_info->filepath);
#ifdef SAM_API_SUPPORT
                SAM_Delete(SAM_BDLMGR_CLIENT, (XCHAR *)file_path);
#else
                XTVFS_Delete((char*)file_path);
#endif
                XDEBUG_LOW_REPORT_2(0u ,"Delete the %s file name:%s!",CELOADER_INDEX_MODULE_NAME,file_path);
            }
            this->client_cb(LDR_STATUS_LOADING_ABORTED,this->prv_data);
            break;
            
        case E_OBJECT_LDR_EVENT_MODULE_CLOSE_REQUEST:
        case E_OBJECT_LDR_EVENT_MODULE_DELETE_REQUEST:
            this->client_cb(LDR_STATUS_RELEASED,this->prv_data);
            break;
            
        default:
            break;
    }
    
/*XDEBUG_EXIT_POINT;*/

    return XTRUE;
}

/*===========================================================================*/
/*Start load the requested module*/
PKGFUNC XSTATUS OBJECT_LDR_Start(_in_out_ OBJECT_LDR *this,
                                 _in_ MHC_API_HANDLE mhc_session_handle,
                                 _in_ CE_INFO *ce_info,
                                 _in_ OBJECT_LDR_TYPE type,
                                 _in_ XUCHAR *object_name)
{
    XDEBUG_DEFINE_FUNC(OBJECT_LDR_Start)
    XSTATUS status = XSTATUS_OK;
    MHC_API_STATUS mhc_status = MHC_API_STATUS_OK;
    XUCHAR   file_path[MHC_API_MAX_FILE_PATH_LENGTH];/*API changes*/
    MHC_API_MODULE_STORAGE_TYPE storage_type;
    XTVFSSTATUS xtvfs_status = XTVFS_SUCCEED;
    
    this->type = type;
    this->ce_info = ce_info;
    if(this->type == E_OBJECT_LDR_TYPE_DISK)
    {
        storage_type = MHC_API_MODULE_STORAGE_TYPE_HDD;
        /*TODO: this file name is special for the index module, 
                need to find a solution in orser that the file name can be configure by the client and not here*/
        sprintf((char*)file_path,"%s\\%s", this->ce_info->filepath,INDEX_OBJECT_FILE_NAME);/*Target path*/
#ifdef SAM_API_SUPPORT
        SAM_Delete(SAM_BDLMGR_CLIENT, (XCHAR *)file_path);
#else
        xtvfs_status = XTVFS_Delete((char*)file_path);
#endif
        XDEBUG_LOW_REPORT_3(0u ,"Try to delete the %s because it can be exist from a previous recording! file name:%s! status:%d",CELOADER_INDEX_MODULE_NAME,file_path,xtvfs_status);
    }
    else
        storage_type = MHC_API_MODULE_STORAGE_TYPE_RAM;
    
    XDEBUG_LOW_REPORT_4(0u ,"session_handle:%d, module_name:%s, storage_type:%d, path:%s\n",
        mhc_session_handle,object_name,storage_type,file_path);
    mhc_status = MHC_API_ACNM_OpenModuleByName(mhc_session_handle,&this->mhc_module_handle,object_name,storage_type,(void*)file_path);
    XERR_GO_P(mhc_status , MHC_API_STATUS_OK);
    
XDEBUG_EXIT_POINT;
    if(mhc_status != MHC_API_STATUS_OK)
        status = XSTATUS_ERROR;
    return status;
}


/*===========================================================================*/
/*Get the buffer*/
PKGFUNC XSTATUS OBJECT_LDR_GetObject(_in_out_ OBJECT_LDR *this,_out_ XUCHAR **object,_out_ XULONG *length)
{
    XSTATUS status = XSTATUS_ERROR;
    
    if(this->type == E_OBJECT_LDR_TYPE_RAM)
    {
        *object = this->buff;
        *length = this->buff_length;
        status = XSTATUS_OK;
    }
    
    return status;
}

/*========================================================================*/
/*Notification handling*/
PKGFUNC XBOOL OBJECT_LDR_MHCNotifyHandle(OBJECT_LDR *this,
                            MHC_API_HANDLE      handle,
                            MHC_API_EVENT       event,
                            MHC_API_TAG         payload )
{
    XDEBUG_DEFINE_FUNC(OBJECT_LDR_MHCNotifyHandle)
    XBOOL is_handled = XFALSE;
    BDLM_XMSG msg;
    MHC_API_MODULE_DATA module_data;
    
    if(handle == this->mhc_module_handle)
    {
        is_handled = XTRUE;
        switch(event)
        {
            case MHC_API_EVENT_MODULE_OPENED:
                XDEBUG_LOW_REPORT_0(0u ,"MHC notification MHC_API_EVENT_MODULE_OPEN\n");
                msg.XTYPE = E_OBJECT_LDR_EVENT_MODULE_LOADED;
                memcpy(&module_data,payload,sizeof(MHC_API_MODULE_DATA));
                msg.info.l[0] = (int)module_data.data;
                msg.info.l[1] = module_data.data_length.lsb;/*No chance to get to the limit on RAM*/
                BDLMTASK_SendMessage(this->bdlmtask,this->task_handle,&msg);
                break;
                
            case MHC_API_EVENT_MODULE_TIMED_OUT:
                XDEBUG_LOW_REPORT_0(0u ,"MHC notification MHC_API_EVENT_MODULE_TIMED_OUT\n");
                msg.XTYPE = E_OBJECT_LDR_EVENT_MODULE_TIMED_OUT;
                BDLMTASK_SendMessage(this->bdlmtask,this->task_handle,&msg);
                break;
                
            case MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS:
                XDEBUG_LOW_REPORT_0(0u ,"MHC notification MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS\n");
                msg.XTYPE = E_OBJECT_LDR_EVENT_MODULE_CLOSE_REQUEST;
                BDLMTASK_SendMessage(this->bdlmtask,this->task_handle,&msg);
                break;
                
            case MHC_API_EVENT_MODULE_ACQUISITION_FAILED:
                XDEBUG_LOW_REPORT_0(0u ,"MHC notification MHC_API_EVENT_MODULE_ACQUISITION_FAILED\n");
                msg.XTYPE = E_OBJECT_LDR_EVENT_MODULE_ACQUISITION_FAILED;
                BDLMTASK_SendMessage(this->bdlmtask,this->task_handle,&msg);
                break;
                
            case MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS:
                XDEBUG_LOW_REPORT_0(0u ,"MHC notification MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS\n");
                msg.XTYPE = E_OBJECT_LDR_EVENT_MODULE_DELETE_REQUEST;
                BDLMTASK_SendMessage(this->bdlmtask,this->task_handle,&msg);
                break;
                
            case MHC_API_EVENT_MODULE_VERSION_CHANGED:
                XDEBUG_LOW_REPORT_0(0u ,"MHC notification MHC_API_EVENT_MODULE_VERSION_CHANGED\n");
                break;
                
            default:
                XDEBUG_WARNING_2(0u ,"MHC unfamiliar notification, event:%d, module_handle:%d\n",event,handle);
                break;
        }
    }
    
    return is_handled;
}

