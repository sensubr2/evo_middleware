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
#include <stdio.h>
#include <string.h>
#include "xtvtypes.h"
#include "bdlmgr_common.h"
#include "index_converter.h"
#include "xdebug_ng.h" 
#include "apimhc.h"
#include "import_md.h"
#include "ce_loader.h"
#include "xtvfsapi.h"
#include "ndstypes.h"
#include "ibip_api.h"

#ifdef SAM_API_SUPPORT
#include "sam.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, BDLM)


typedef enum _IMPORT_MD_EVENT
{
    E_IMPORT_MD_EVENT_UNDEF,

    E_IMPORT_MD_EVENT_IMPORT_DONE,
    E_IMPORT_MD_EVENT_IMPORT_ABORTED,
    E_IMPORT_MD_EVENT_IMPORT_ERROR,

    E_IMPORT_MD_EVENT_LAST
}IMPORT_MD_EVENT;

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
PRVFUNC XBOOL IMPORT_MD_ProcessMessage( _in_ BDLM_XMSG  *msg, _in_ void* prv_data);
void IMPORT_MD_IndexConverterCb(_in_ void* tag, _in_ INDEX_CONVERTER_CALLBACK_EVENT event, _in_ XSTATUS stat);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/*Constructor*/
XSTATUS IMPORT_MD_Construct(_in_out_ IMPORT_MD *this, 
                            _in_ BDLMTASK *bdlmtask,
                            _in_ IMPORT_MD_CLIENT_CB client_cb,
                            _in_ void *prv_data)
{
    XDEBUG_DEFINE_FUNC(IMPORT_MD_Construct)
    XSTATUS status = XSTATUS_OK;
    
    this->client_cb = client_cb;
    this->prv_data = prv_data;
    this->bdlmtask = bdlmtask;
    this->task_handle = BDLMTASK_AddClient( bdlmtask,
                                          IMPORT_MD_ProcessMessage,
                                          (void*)this);
                                          
    XDEBUG_LOW_REPORT_0(0u ,"Created :-)");
    
/*XDEBUG_EXIT_POINT;*/

    return status;
}


/*===========================================================================*/
/*Destructor*/
PKGFUNC XSTATUS IMPORT_MD_Destruct(IMPORT_MD *this)
{
    XDEBUG_DEFINE_FUNC(IMPORT_MD_Destruct)
    XSTATUS status = XSTATUS_OK;
    
    /*We use the destroy session function, so no need to close the module from here,
      in the future if we will need to close a module we will need to implent a new 
      function let say IMPORT_MD_Stop() and call to:
      MHC_API_MODULE_CloseModule(this->mhc_module_handle);*/

    /*Release the task handle*/
    BDLMTASK_RemoveClient(this->bdlmtask,this->task_handle);
    
    XDEBUG_LOW_REPORT_0(0u ,"Destroyed...");
    
    return status;
}


/*===========================================================================*/
/*Process external messages*/
PRVFUNC XBOOL IMPORT_MD_ProcessMessage( _in_ BDLM_XMSG  *msg, _in_ void* prv_data)
{
    XDEBUG_DEFINE_FUNC(IMPORT_MD_ProcessMessage)
    IMPORT_MD *this=(IMPORT_MD*)prv_data;
    char  file_path[MHC_API_MAX_FILE_PATH_LENGTH];

    switch(msg->XTYPE)
    {            
        case E_IMPORT_MD_EVENT_IMPORT_DONE:
            XDEBUG_LOW_REPORT_0(0u ,"Metadata files should be ready now!");
            sprintf((char*)(file_path),"%s\\%s", this->ce_info->filepath,INDEX_OBJECT_FILE_NAME);
#ifdef SAM_API_SUPPORT
            SAM_Delete(SAM_BDLMGR_CLIENT, (XCHAR *)file_path);
#else
            XTVFS_Delete((char*)file_path);
#endif
            XDEBUG_LOW_REPORT_2(0u ,"Delete the %s file name:%s!",CELOADER_INDEX_MODULE_NAME,file_path);
            this->client_cb(LDR_STATUS_IMPORT_COMPLETED,this->prv_data);
            break;
            
        case E_IMPORT_MD_EVENT_IMPORT_ABORTED:
            XDEBUG_LOW_REPORT_0(0u ,"Metadata files convertion aborted!!!");
            sprintf((char*)file_path,"%s\\%s", this->ce_info->filepath,INDEX_OBJECT_FILE_NAME);
#ifdef SAM_API_SUPPORT
            SAM_Delete(SAM_BDLMGR_CLIENT, (XCHAR *)file_path);
#else
            XTVFS_Delete((char*)file_path);
#endif
            XDEBUG_LOW_REPORT_2(0u ,"Delete the %s file name:%s!",CELOADER_INDEX_MODULE_NAME,file_path);
            this->client_cb(LDR_STATUS_IMPORT_FAILED,this->prv_data);
            break;
            
        case E_IMPORT_MD_EVENT_IMPORT_ERROR:
            XDEBUG_LOW_REPORT_0(0u ,"Metadata files convertion failed!!!");
            sprintf((char*)file_path,"%s\\%s", this->ce_info->filepath,INDEX_OBJECT_FILE_NAME);
#ifdef SAM_API_SUPPORT
            SAM_Delete(SAM_BDLMGR_CLIENT, (XCHAR *)file_path);
#else
            XTVFS_Delete((char*)file_path);
#endif
            XDEBUG_LOW_REPORT_2(0u ,"Delete the %s file name:%s!",CELOADER_INDEX_MODULE_NAME,file_path);
            this->client_cb(LDR_STATUS_IMPORT_FAILED,this->prv_data);
            break;
            
            
        default:
            break;
    }
    
/*XDEBUG_EXIT_POINT;*/

    return XTRUE;
}

/*===========================================================================*/
/**/
PKGFUNC XSTATUS IMPORT_MD_Import(_in_out_ IMPORT_MD *this,
                                _in_ CE_INFO *ce_info,
                                _in_ XUCHAR *object,
                                _in_ XULONG length)
{
    XDEBUG_DEFINE_FUNC(IMPORT_MD_ActualImport)
    XSTATUS status = XSTATUS_OK;
    INDEX_CONVERTER_FS_INFO fsInfo;
	INDEX_CONVERTER_VERIFIER_INFO verifierInfo;
	INDEX_CONVERTER_MD_INFO mdInfo;
	XLONG bdl_content_size_msword = 0;
	XULONG bdl_content_size_lsword = 0; 
	XULONG bdl_ic_handle =0;
	
	this->ce_info = ce_info;
		
	bdl_content_size_msword = this->ce_info->expected_size_kb >> 22;
	bdl_content_size_lsword =((this->ce_info->expected_size_kb & 0x3fffff) << 10) + (this->ce_info->expected_size_low & 0x3ff); 
	XDEBUG_LOW_REPORT_2(0u ,"size_msword:%u, size_lsword:%u",bdl_content_size_msword,bdl_content_size_lsword);
	
    sprintf((char *)(fsInfo.indexFilePath),"%s\\%s", this->ce_info->filepath,INDEX_OBJECT_FILE_NAME);/*Source path&file*/
    XDEBUG_LOW_REPORT_1(0u ,"Source:%s",(char*)fsInfo.indexFilePath);
    
    verifierInfo.assetIdLength = 0;
    verifierInfo.fecmLength = 0;
    if(object == XNULL)
    verifierInfo.isFecmValid = XFALSE;
    else
        verifierInfo.isFecmValid = XTRUE;
    verifierInfo.xconnection = XCONNECTION_INVALID;
    verifierInfo.OECMData.data = object;
	verifierInfo.OECMData.length = length; 
    verifierInfo.oecm_type = NDS_IPTV_BDL;
    //verifierInfo.oecm = object;
    //verifierInfo.oecm_length = length;
    //verifierInfo.type = NDS_IPTV_BDL;
    
    strncpy((char*)mdInfo.mdFileDirectory, (char*)(this->ce_info->filepath),XFILE_NAME_MAX_LEN-1);/*Target path*/
    XDEBUG_LOW_REPORT_1(0u ,"Target:%s",(char*)mdInfo.mdFileDirectory);
    XI64SetLong(&mdInfo.streamFileSize,bdl_content_size_msword,bdl_content_size_lsword);   
    XDEBUG_LOW_REPORT_2(0u ,"File size:%u high bytes,%u low bytes ",bdl_content_size_msword,bdl_content_size_lsword);

	/* Clean up incase incomplete MDI files are present */
	IndexConverterDeleteMDFiles((char*)mdInfo.mdFileDirectory);
    status = INDEX_CONVERTER_Convert(fsInfo,
										verifierInfo,
										mdInfo,
										IMPORT_MD_IndexConverterCb,
										(void*) this,
										&bdl_ic_handle);
     XERR_GO(status == XSTATUS_OK);
     XDEBUG_LOW_REPORT_0(0u ,"Metadata files are been processed now...");
     
XDEBUG_EXIT_POINT;

    return status;
}


/*========================================================================*/
/*Notification handling*/
void IMPORT_MD_IndexConverterCb(_in_ void* tag, _in_ INDEX_CONVERTER_CALLBACK_EVENT event, _in_ XSTATUS stat)
{
    XDEBUG_DEFINE_FUNC(IMPORT_MD_IndexConverterCb)
    IMPORT_MD *this = (IMPORT_MD*)tag;
    BDLM_XMSG msg;
    
    switch(event)
    {
        case E_INDEX_CONVERTER_CALLBACK_EVENT_DONE:
            XDEBUG_LOW_REPORT_0(0u ,"IndexConvertor notification E_INDEX_CONVERTER_CALLBACK_EVENT_DONE\n");
            msg.XTYPE = E_IMPORT_MD_EVENT_IMPORT_DONE;
            BDLMTASK_SendMessage(this->bdlmtask,this->task_handle,&msg);
            break;
        case E_INDEX_CONVERTER_CALLBACK_EVENT_ABORTED:
            XDEBUG_LOW_REPORT_0(0u ,"IndexConvertor notification E_INDEX_CONVERTER_CALLBACK_EVENT_ABORTED\n");
            msg.XTYPE = E_IMPORT_MD_EVENT_IMPORT_ABORTED;
            BDLMTASK_SendMessage(this->bdlmtask,this->task_handle,&msg);
            break;
        case E_INDEX_CONVERTER_CALLBACK_EVENT_ERROR:
            XDEBUG_LOW_REPORT_0(0u ,"IndexConvertor notification E_INDEX_CONVERTER_CALLBACK_EVENT_ERROR\n");
            msg.XTYPE = E_IMPORT_MD_EVENT_IMPORT_ERROR;
            BDLMTASK_SendMessage(this->bdlmtask,this->task_handle,&msg);
            break;
        default:
            XDEBUG_ASSERT_ZERO("ILLEGAL EVENT!!!");
            break;
    }
}



