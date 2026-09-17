/******************************************************************************
*           Copyright (c) 2019       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  channel Segmentation acquire and store    main      *
*  File Name           :  acquisition.c                                       *
*  Author              :  Revathi                                             *
*  Originated          :                                                      *
*                                                                             *
*  Description         : Profile and Campaign file Acquire Interfaces         *
*                                                                             *
*******************************************************************************
 *
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 */

/* Common Includes */
#include<stdio.h> 
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include "type.h"

#include "xtv1_037.h"
#include "x37_common.h"

#include "device.h"
#include "apitype.h"
#include "apicagen.h"
#include "appevent.h"
#include "apigui.h"
#include "locator.h"
#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "apidld.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

#include "lpsapi_common.h"

/* APPEngine includes */
#include "lpsapi_remotebook.h"
#include "simonitoring.h"
#include "dlna.h"
#include "epgads.h"
#include "appbase.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "housekeeping.h"
#include "parental.h"
#include "videoguard.h"
#include "sdbm.h"
#include "onsim.h"
#include "dvbsim.h"
#include "clientdef.h"
#include "mhcclient.h"
#include "caservicemapping.h"
#include "channelsegmentation.h"
#include "csacquisition.h"
#include "csprofile.h"
#include "cscampaign.h"
#include "csutil.h"

/* For Logger */
#include "appenglog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_CHANNELSEGMENTATION_DBG(params)
#else
    #define EPGE_DBG(params) //printf params; printf("\n")
#endif

#define CS_FILE_SYSTEM_PATH_LENGTH (255)
#define CS_NUM_MHC_APPS (2)

/**********************Static Functions********************************************************/

static STATUS CSMHCClientEventHandler(_in_ ULONG event,  _in_          void *payload);
static STATUS AquisitionStartProfile(void);
static STATUS AquisitionStartCompaign(void);
static STATUS AcquireCSProfile(void);
static STATUS AcquireCSCampaign(void);
static STATUS CSHandleAcquisitionInit(_in_ ULONG  event, _in_ void *payload);
static STATUS CSHandleVersionChanged(_in_ ULONG event, _in_ void *payload);
static STATUS CSHandleMHCModuleAcquire(_in_ ULONG event, _in_ void *payload);
static STATUS CopyFileToFFS(_in_ UBYTE * file_name);
static STATUS DeleteAcquiredFile(_in_ UBYTE *file_name, _in_ STORAGE_FILE_SYSTEM_TYPE storage_type);
static void GetVersion(_in_ UBYTE *data, _out_ USHORT *version);

/* *********************Global Variables **************************************************************/

static AQUISITION_INFO f_aquisition_info[CS_NUM_MHC_APPS] = {{{0, 0, 0, {0}, {0}}}};
static APPENG_MHC_MODULE_INFO f_mhc_module_info = {0};

/*******************************Function Definitions *****************************/

void CSACQUISITION_AcquisitionStart(void)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("CSACQUISITION_AcquisitionStart"));

    status = AquisitionStartProfile();
    status |= AquisitionStartCompaign();
    /*TODO: BDH: Call destroy client if other create client request fails??. It is unncessary to keep one client active */
    EPGE_DBG(("CSACQUISITION_AcquisitionStart status = [%d]",status));
    EPGE_EXIT_DBG(("CSACQUISITION_AcquisitionStart status"));
}


/*****************Static function definations **********************************/
static STATUS CSMHCClientEventHandler(_in_ ULONG event,  _in_          void *payload)
{
    STATUS status = ERROR;

    EPGE_DBG(("CSMHCClientEventHandler called with event = 0x%x", event));
    switch(event)
    {
        case AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED:
         status = CSHandleAcquisitionInit(event,payload);
         break;

        case AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED:
         status = CSHandleVersionChanged(event,payload);
         break;

        case AP_EV_MHC_CLIENT_MODULE_ACQUIRE:
         status = CSHandleMHCModuleAcquire(event,payload);
         break;

        default:
        {
            EPGE_DBG(("CSMHCClientEventHandler: unhandled event = 0x%x",event));
            break;
        }
    }

    return status;
}

static void GetVersion(_in_ UBYTE *data, _out_ USHORT *version)
{
    USHORT bytes_processed = 0;

    if(data != NULL)
    {
        /*skip first byte*/
        bytes_processed++;
        APPBASE_GetShortFromByteArray((UBYTE*)&data[bytes_processed],version);
        EPGE_DBG(("GetVersion profile version = 0x%02x",*version));
    }
}

static STATUS CopyFileToFFS(_in_ UBYTE *file_name)
{
    STATUS            status = OK;
    UBYTE             ram_file_path[CS_MAX_FILE_PATH_SIZE] = {0};
    UBYTE             ffs_file_path[CS_MAX_FILE_PATH_SIZE] = {0};
    UBYTE             *ram_data_buffer = NULL;
    UBYTE             *ffs_data_buffer = NULL;
    ULONG             objtag = 0;
    USHORT            new_version = 0, old_version = 0;
    BOOLEAN           new_data = FALSE;
    ULONG             ram_data_size = 0;
    ULONG             ffs_data_size = 0;

    if (NULL == file_name)
    {
        EPGE_ERROR_DBG(("CopyFileToFFS: file_name is NULL"));
        return FALSE;
    }

    EPGE_DBG(("CopyFileToFFS file_name = %s",file_name));

    /*Form the file path for newly acquired file*/
    CSUTIL_CreateFileStoragePath(STORAGE_FILE_SYSTEM_RAM, file_name, ram_file_path);
    EPGE_DBG(("CopyFileToFFS:  ram_file_path = %s",ram_file_path));
    /*Read new Profile data*/
    status = CSUTIL_GetFileData(ram_file_path, &ram_data_buffer, &ram_data_size);
    if (OK == status)
    {
         /*Form the file path for existing file*/
        CSUTIL_CreateFileStoragePath(STORAGE_FILE_SYSTEM_FFS, file_name, ffs_file_path);
        EPGE_DBG(("CopyFileToFFS: ffs_file_path = %s",ffs_file_path));
        /*Read existing Profile data*/
        status = CSUTIL_GetFileData(ffs_file_path, &ffs_data_buffer, &ffs_data_size);

        if(OK == status)
        {
            /*Read the version details*/
            GetVersion(ram_data_buffer, &new_version);
            GetVersion(ffs_data_buffer, &old_version);
            EPGE_DBG(("CopyFileToFFS:  new_version = 0x%x, old_version = 0x%x",new_version,old_version));
            if(old_version != new_version)
            {
                new_data = TRUE;
                /*delete exiting file from FFS*/
                status = APPBASE_OFSDelete(ffs_file_path);
                 EPGE_DBG(("CopyFileToFFS: APPBASE_OFSDelete status = %d",status));
            }
        }
        else if (ERR_OFS_OBJECT_NOT_FOUND == status) /*No previous version of file in FFS*/
        {
            EPGE_DBG(("CopyFileToFFS: file not preset in FFS, first time"));
            new_data = TRUE;
            status = OK;
        }
        /* Copy data from ram to ffs */
        if ((OK == status) && (TRUE == new_data))
        {
            status = APPBASE_OFSOpen(ffs_file_path, &objtag, &ram_data_size, (UBYTE*)"w");
            if (OK == status)
            {
                status = APPBASE_OFSWrite(objtag, ram_data_buffer, ram_data_size);
            	status |= APPBASE_OFSClose(objtag);
            }
            EPGE_DBG(("CopyFileToFFS :filename %s Copied to FFS, status = %d",ffs_file_path,status));
        }
        else
        {
            EPGE_DBG(("CopyFileToFFS : Same version file present in FFS"));
        }
    }

    if (NULL != ram_data_buffer)
    {
        APPBASE_Free((void **)&ram_data_buffer);
    }
    if (NULL != ffs_data_buffer)
    {
        APPBASE_Free((void **)&ffs_data_buffer);
    }
    EPGE_DBG(("CopyFileToFFS : status = %d",status));
    return status;
}

static STATUS DeleteAcquiredFile(_in_ UBYTE *file_name, _in_ STORAGE_FILE_SYSTEM_TYPE storage_type)
{
    STATUS    status = ERROR;
    UBYTE     cs_file[CS_MAX_FILE_PATH_SIZE] = {0};

    if (NULL == file_name)
    {
        EPGE_ERROR_DBG(("DeleteAcquiredFile: file_name is NULL"));
        return ERROR;
    }

    CSUTIL_CreateFileStoragePath(storage_type, file_name, cs_file);
    status = APPBASE_OFSDelete(cs_file);

   EPGE_DBG(("DeleteAcquiredFile: status is %d ",status));
   return status;
}

static STATUS AquisitionStartProfile(void)
{
    STATUS status = ERROR;
    APPENG_MHC_APP_INFO mhc_info = {{0}, 0, 0, 0};

    status = CLIENT_GetCSProfileMHCAppInfo((void *)&mhc_info);

    if (status == OK)
    {
        mhc_info.listener = (APPENG_MHC_CLIENT_LISTENER)CSMHCClientEventHandler;
        status = MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_PROFILE,&mhc_info);
        
        if (status == OK)
        {
            status = MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_PROFILE);
        }
    }

    EPGE_DBG(("AquisitionStartProfile status = %d",status));
    return status;
}


static STATUS AquisitionStartCompaign(void)
{
    STATUS status = ERROR;
    APPENG_MHC_APP_INFO mhc_info = {{0}, 0, 0, 0};

    status = CLIENT_GetCSCampaignMHCAppInfo((void *)&mhc_info);

    if (status == OK)
    {
        mhc_info.listener = (APPENG_MHC_CLIENT_LISTENER)CSMHCClientEventHandler;
        status = MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_CS_CAMPAIGN,&mhc_info);
        
        if (status == OK)
        {
            status = MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_CS_CAMPAIGN);
        }
    }
    EPGE_DBG(("AquisitionStartCompaign status = %d",status));
    return status;
}

static STATUS AcquireCSProfile(void)
{
    STATUS status = ERROR;
    USHORT total_module_info_count = 0;

    EPGE_DBG(("AcquireCSProfile"));

    /* Get the module info all the modules */
    memset_s(&f_mhc_module_info, sizeof(APPENG_MHC_MODULE_INFO), 0,
        sizeof(APPENG_MHC_MODULE_INFO));
    status = MHCCLIENT_GetModuleInfo(APPENG_MHC_CLIENT_CS_PROFILE, 0, 1,
                                       &total_module_info_count, &f_mhc_module_info);

    if (status == OK)
    {
        memset_s(&f_aquisition_info[CS_MHC_CLIENT_PROFILE].current_module, sizeof(AQUISITION_MODULE), 0, sizeof(AQUISITION_MODULE));
        EPGE_DBG(("AcquireCSProfile module_name = %s",f_mhc_module_info.module_name));
        strcpy_s((char*)f_aquisition_info[CS_MHC_CLIENT_PROFILE].current_module.module_name,
            sizeof(f_aquisition_info[CS_MHC_CLIENT_PROFILE].current_module.module_name),
            (char*)f_mhc_module_info.module_name);
        f_aquisition_info[CS_MHC_CLIENT_PROFILE].current_module.version = f_mhc_module_info.version;
        EPGE_DBG(("AcquireCSProfile version = %d",f_mhc_module_info.version));
        status = MHCCLIENT_AcquireModule(APPENG_MHC_CLIENT_CS_PROFILE,
                                          f_aquisition_info[CS_MHC_CLIENT_PROFILE].current_module.module_name,
                                          &f_aquisition_info[CS_MHC_CLIENT_PROFILE].current_module.module_handle);
    }

    EPGE_DBG(("AcquireCSProfile status is %d",status));
    return status;
}

static STATUS AcquireCSCampaign(void)
{
    STATUS status = ERROR;
    USHORT total_module_info_count = 0;

    EPGE_DBG(("AcquireCSCampaign"));

    /* Get the module info all the modules */
    memset_s(&f_mhc_module_info, sizeof(APPENG_MHC_MODULE_INFO), 0,
        sizeof(APPENG_MHC_MODULE_INFO));
    status = MHCCLIENT_GetModuleInfo(APPENG_MHC_CLIENT_CS_CAMPAIGN, 0, 1,
                        &total_module_info_count, &f_mhc_module_info);
    if (status == OK)
    {
        memset_s(&f_aquisition_info[CS_MHC_CLIENT_CAMPAIGN].current_module, sizeof(AQUISITION_MODULE), 0, sizeof(AQUISITION_MODULE));
        EPGE_DBG(("AcquireCSCampaign module_name =%s\t",f_mhc_module_info.module_name));
        strcpy_s((char*)f_aquisition_info[CS_MHC_CLIENT_CAMPAIGN].current_module.module_name,
            sizeof(f_aquisition_info[CS_MHC_CLIENT_CAMPAIGN].current_module.module_name),
            (char*)f_mhc_module_info.module_name);
        f_aquisition_info[CS_MHC_CLIENT_CAMPAIGN].current_module.version = f_mhc_module_info.version;
        EPGE_DBG(("AcquireCSCampaign version =%d\t",f_mhc_module_info.version));
        status = MHCCLIENT_AcquireModule(APPENG_MHC_CLIENT_CS_CAMPAIGN,
                                            f_aquisition_info[CS_MHC_CLIENT_CAMPAIGN].current_module.module_name,
                                             &f_aquisition_info[CS_MHC_CLIENT_CAMPAIGN].current_module.module_handle);
    }
    EPGE_DBG(("AcquireCSCampaign status is %d",status));
    return status;
}
static STATUS CSHandleAcquisitionInit(_in_ ULONG  event, _in_ void *payload)
{
    STATUS status = ERROR;
    APPENG_MHC_SESSION_PAYLOAD *session_payload = (APPENG_MHC_SESSION_PAYLOAD*)payload;
    PRINT_START_TIMESTAMP(__func__);
    EPGE_DBG(("CSHandleAcquisitionInit, event = [0x%x]",event));
    if((session_payload != NULL) && (session_payload->request_status == TRUE))
    {
        EPGE_DBG(("CSHandleAcquisitionInit : request_status [%d] client_id = [%d]",
                                session_payload->request_status,session_payload->client_id));

        if(session_payload->client_id == APPENG_MHC_CLIENT_CS_PROFILE)
        {
            status = AcquireCSProfile();
        }
        else if(session_payload->client_id == APPENG_MHC_CLIENT_CS_CAMPAIGN)
        {
            status = AcquireCSCampaign();
        }
        else
        {
            EPGE_DBG(("CSHandleAcquisitionInit, invalid session_payload->client_id = [0x%x]",session_payload->client_id));
        }
        EPGE_DBG(("CSHandleAcquisitionInit AcquireCSData status is %d ",status));
    }
    else
    {
        status = ERROR;
    }
    PRINT_END_TIMESTAMP(__func__);
    EPGE_DBG(("CSHandleAcquisitionInit, status = [%d]",status));
    EPGE_DBG(("CSHandleAcquisitionInit"));

    return status;
}

static STATUS CSHandleMHCModuleAcquire(_in_ ULONG event, _in_ void *payload)
{
    STATUS    status = ERROR;

    APPENG_MHC_MODULE_PAYLOAD *module_payload = (APPENG_MHC_MODULE_PAYLOAD*)payload;

    EPGE_DBG(("CSHandleMHCModuleAcquire"));
    PRINT_START_TIMESTAMP(__func__);
    if (module_payload != NULL)
    {
        if (module_payload->handle == f_aquisition_info[CS_MHC_CLIENT_PROFILE].current_module.module_handle)
        {
            EPGE_DBG(("CSHandleMHCModuleAcquire request_status = %d",module_payload->request_status));
            if (module_payload->request_status == TRUE)
            {
                /*Don't move profile binary file to FFS. We use RAM copy for further operation*/
                CSPROFILE_GenerateProfileIdList();
                /*Delete the file from RAM after parsing*/
                status = DeleteAcquiredFile(f_aquisition_info[CS_MHC_CLIENT_PROFILE].current_module.module_name,STORAGE_FILE_SYSTEM_RAM);
                memset_s(&f_aquisition_info[CS_MHC_CLIENT_PROFILE].current_module, sizeof(AQUISITION_MODULE), 0, sizeof(AQUISITION_MODULE));
                status = MHCCLIENT_DeleteModule(APPENG_MHC_CLIENT_CS_PROFILE, module_payload->handle);
            }
            else
            {
                EPGE_DBG(("CSHandleMHCModuleAcquire Module Acquisition Failed for module name: %s",
                    f_aquisition_info[CS_MHC_CLIENT_PROFILE].current_module.module_name));
                /* Re-try  data acquasition */
                AcquireCSProfile();
            }
        }
        else if (module_payload->handle == f_aquisition_info[CS_MHC_CLIENT_CAMPAIGN].current_module.module_handle)
        {
            EPGE_DBG(("CSHandleMHCModuleAcquire request_status = %d",module_payload->request_status));
            if (module_payload->request_status == TRUE)
            {
                status = CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_RAM);
                if (status == OK)
                {
                    status = CopyFileToFFS(f_aquisition_info[CS_MHC_CLIENT_CAMPAIGN].current_module.module_name);
                    if (status != OK)
                    {
                        EPGE_DBG(("CSHandleMHCModuleAcquire CopyFileToFFS failed, status = %d", status));
                    }
                }
                else
                {
                    EPGE_DBG(("CSHandleMHCModuleAcquire campaign parse failed, status = %d", status));
                }

                /* Always clean up the RAM copy regardless of parse/copy outcome */
                DeleteAcquiredFile(f_aquisition_info[CS_MHC_CLIENT_CAMPAIGN].current_module.module_name, STORAGE_FILE_SYSTEM_RAM);
                memset_s(&f_aquisition_info[CS_MHC_CLIENT_CAMPAIGN].current_module, sizeof(AQUISITION_MODULE), 0, sizeof(AQUISITION_MODULE));
                status |= MHCCLIENT_DeleteModule(APPENG_MHC_CLIENT_CS_CAMPAIGN, module_payload->handle);
            }
            else
            {
                EPGE_DBG(("CSHandleMHCModuleAcquire Module Acquisition Failed for module name: %s",
                    f_aquisition_info[CS_MHC_CLIENT_CAMPAIGN].current_module.module_name));
                /* Re-try the data acquasition */
                AcquireCSCampaign();
            }
        }
        else
        {
            EPGE_DBG(("CSHandleMHCModuleAcquire invalid module handle"));
        }
    }
    EPGE_DBG(("CSHandleMHCModuleAcquire status = %d",status));
    PRINT_END_TIMESTAMP(__func__);
    return status;
}

static STATUS CSHandleVersionChanged(_in_ ULONG event, _in_ void *payload)
{
    STATUS status = ERROR;
    APPENG_MHC_MODULE_PAYLOAD *module_payload = (APPENG_MHC_MODULE_PAYLOAD*)payload;
    
    EPGE_DBG(("CSHandleVersionChanged"));
    if (module_payload != NULL)
    {
        if(module_payload->client_id == APPENG_MHC_CLIENT_CS_PROFILE)
        {
            status = AcquireCSProfile();
        }
        else if(module_payload->client_id == APPENG_MHC_CLIENT_CS_CAMPAIGN)
        {
            status = AcquireCSCampaign();
        }
    }
    EPGE_DBG(("CSHandleVersionChanged"));
    return status;
}

