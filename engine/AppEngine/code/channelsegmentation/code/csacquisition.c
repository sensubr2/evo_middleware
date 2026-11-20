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

typedef struct _CS_ACQUISITION_MODULE
{
    ULONG module_handle;
    APPENG_MHC_MODULE_INFO module_info;
}CS_ACQUISITION_MODULE;

typedef enum _CS_PROFILE_ACQUISITION_STATE
{
    CS_PROFILE_ACQUISITION_IDLE,
    CS_PROFILE_ACQUISITION_IN_PROGRESS,
    CS_PROFILE_ACQUISITION_READY,
    CS_PROFILE_ACQUISITION_PROCESSING,
    CS_PROFILE_ACQUISITION_CLEANUP
}CS_PROFILE_ACQUISITION_STATE;

typedef struct _CS_ACQUISITION_CONTEXT
{
    CS_ACQUISITION_MODULE modules[CS_NUM_MHC_APPS];
    CS_PROFILE_ACQUISITION_STATE profile_state;
    BOOLEAN profile_update_pending;
}CS_ACQUISITION_CONTEXT;

/**********************Static Functions********************************************************/

static STATUS CSMHCClientEventHandler(_in_ ULONG event,  _in_          void *payload);
static STATUS AquisitionStartProfile(void);
static STATUS AquisitionStartCompaign(void);
static STATUS AcquireCSProfile(void);
static STATUS ReleaseCSProfile(void);
static STATUS AcquireCSCampaign(void);
static STATUS CSHandleAcquisitionInit(_in_ ULONG  event, _in_ void *payload);
static STATUS CSHandleVersionChanged(_in_ ULONG event, _in_ void *payload);
static STATUS CSHandleMHCModuleAcquire(_in_ ULONG event, _in_ void *payload);
static STATUS DeleteAcquiredFile(_in_ UBYTE *file_name, _in_ STORAGE_FILE_SYSTEM_TYPE storage_type);

/* *********************Global Variables **************************************************************/

static CS_ACQUISITION_CONTEXT f_acquisition_context = {0};
#define CSACQUISITION_GET_CONTEXT() (&f_acquisition_context)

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

void CSACQUISITION_ProfileProcessingComplete(void)
{
    CS_ACQUISITION_CONTEXT *pacq_ctx = CSACQUISITION_GET_CONTEXT();
    STATUS status = OK;

    if (TRUE == CSPROFILE_IsProcessing())
    {
        EPGE_ERROR_DBG(("CSACQUISITION_ProfileProcessingComplete: Profile is still processing"));
        return;
    }
    if (CS_PROFILE_ACQUISITION_READY == pacq_ctx->profile_state)
    {
        pacq_ctx->profile_state = CS_PROFILE_ACQUISITION_PROCESSING;
        CSPROFILE_GenerateProfileIdList();
        return;
    }
    if (CS_PROFILE_ACQUISITION_PROCESSING == pacq_ctx->profile_state)
    {
        pacq_ctx->profile_state = CS_PROFILE_ACQUISITION_CLEANUP;
        status = ReleaseCSProfile();
    }
    if ((OK == status) &&
        (CS_PROFILE_ACQUISITION_IDLE == pacq_ctx->profile_state) &&
        (TRUE == pacq_ctx->profile_update_pending))
    {
        status = AcquireCSProfile();
    }
    if (OK != status)
    {
        EPGE_ERROR_DBG(("CSACQUISITION_ProfileProcessingComplete: status=%d", status));
    }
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
    CS_ACQUISITION_CONTEXT *pacq_ctx = CSACQUISITION_GET_CONTEXT();
    CS_ACQUISITION_MODULE *module = &pacq_ctx->modules[CS_MHC_CLIENT_PROFILE];
    APPENG_MHC_MODULE_INFO module_info = {0};
    STATUS status = ERROR;
    USHORT total_module_info_count = 0;

    EPGE_DBG(("AcquireCSProfile"));

    pacq_ctx->profile_update_pending = TRUE;
    if (TRUE == CSPROFILE_IsProcessing())
    {
        CSPROFILE_RetryCleanup();
        EPGE_DBG(("AcquireCSProfile: deferred while Profile work is active"));
        return OK;
    }
    if (CS_PROFILE_ACQUISITION_CLEANUP == pacq_ctx->profile_state)
    {
        status = ReleaseCSProfile();
        if (OK != status)
        {
            return status;
        }
    }
    if (CS_PROFILE_ACQUISITION_IDLE != pacq_ctx->profile_state)
    {
        EPGE_DBG(("AcquireCSProfile: deferred while Profile work is active"));
        return OK;
    }

    /* Get the module info all the modules */
    status = MHCCLIENT_GetModuleInfo(APPENG_MHC_CLIENT_CS_PROFILE, 0, 1,
                                       &total_module_info_count, &module_info);

    if (status == OK)
    {
        if ((0 == total_module_info_count) || ('\0' == module_info.module_name[0]))
        {
            EPGE_ERROR_DBG(("AcquireCSProfile: no Profile module available"));
            return ERROR;
        }
#ifdef SAFEC_LIB_SUPPORT
        if (EOK != memset_s(module, sizeof(*module), 0, sizeof(*module)))
        {
            pacq_ctx->profile_state = CS_PROFILE_ACQUISITION_CLEANUP;
            EPGE_ERROR_DBG(("AcquireCSProfile: module initialization failed"));
            return ERROR;
        }
#else
        memset_s(module, sizeof(*module), 0, sizeof(*module));
#endif
        module->module_info = module_info;
        EPGE_DBG(("AcquireCSProfile module_name = %s",module->module_info.module_name));
        EPGE_DBG(("AcquireCSProfile version = %d",module->module_info.version));
        status = MHCCLIENT_AcquireModule(APPENG_MHC_CLIENT_CS_PROFILE,
                                          module->module_info.module_name,
                                          &module->module_handle);
        if ((OK == status) && (0 != module->module_handle))
        {
            pacq_ctx->profile_state = CS_PROFILE_ACQUISITION_IN_PROGRESS;
            pacq_ctx->profile_update_pending = FALSE;
        }
        else
        {
            EPGE_ERROR_DBG(("AcquireCSProfile: acquisition failed, status=%d handle=%lu",
                status, module->module_handle));
            if (0 != module->module_handle)
            {
                pacq_ctx->profile_state = CS_PROFILE_ACQUISITION_CLEANUP;
                ReleaseCSProfile();
            }
            status = ERROR;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("AcquireCSProfile: module lookup failed, status=%d", status));
    }

    EPGE_DBG(("AcquireCSProfile status is %d",status));
    return status;
}

static STATUS ReleaseCSProfile(void)
{
    CS_ACQUISITION_CONTEXT *pacq_ctx = CSACQUISITION_GET_CONTEXT();
    CS_ACQUISITION_MODULE *module = &pacq_ctx->modules[CS_MHC_CLIENT_PROFILE];
    STATUS status = OK;
    UBYTE profile_file[CS_MAX_FILE_PATH_SIZE] = {0};

    if (0 != module->module_handle)
    {
        status = MHCCLIENT_DeleteModuleSync(APPENG_MHC_CLIENT_CS_PROFILE, module->module_handle);
        if (OK != status)
        {
            EPGE_ERROR_DBG(("ReleaseCSProfile: module release failed, status=%d", status));
            return status;
        }
        module->module_handle = 0;
    }
    if ('\0' != module->module_info.module_name[0])
    {
        CSUTIL_CreateFileStoragePath(STORAGE_FILE_SYSTEM_RAM,
            module->module_info.module_name, profile_file);
        status = APIOfsObjectRemove(profile_file);
        if ((OK != status) && (ERR_OFS_OBJECT_NOT_FOUND != status))
        {
            EPGE_ERROR_DBG(("ReleaseCSProfile: file deletion failed, status=%d", status));
            return status;
        }
    }
#ifdef SAFEC_LIB_SUPPORT
    if (EOK != memset_s(module, sizeof(*module), 0, sizeof(*module)))
    {
        pacq_ctx->profile_state = CS_PROFILE_ACQUISITION_CLEANUP;
        EPGE_ERROR_DBG(("ReleaseCSProfile: module cleanup initialization failed"));
        return ERROR;
    }
#else
    memset_s(module, sizeof(*module), 0, sizeof(*module));
#endif
    pacq_ctx->profile_state = CS_PROFILE_ACQUISITION_IDLE;
    return OK;
}

static STATUS AcquireCSCampaign(void)
{
    CS_ACQUISITION_CONTEXT *pacq_ctx = CSACQUISITION_GET_CONTEXT();
    CS_ACQUISITION_MODULE *module = &pacq_ctx->modules[CS_MHC_CLIENT_CAMPAIGN];
    APPENG_MHC_MODULE_INFO module_info = {0};
    STATUS status = ERROR;
    USHORT total_module_info_count = 0;

    EPGE_DBG(("AcquireCSCampaign"));

    /* Get the module info all the modules */
    status = MHCCLIENT_GetModuleInfo(APPENG_MHC_CLIENT_CS_CAMPAIGN, 0, 1,
                        &total_module_info_count, &module_info);
    if (status == OK)
    {
        memset_s(module, sizeof(*module), 0, sizeof(*module));
        module->module_info = module_info;
        EPGE_DBG(("AcquireCSCampaign module_name =%s\t",module->module_info.module_name));
        EPGE_DBG(("AcquireCSCampaign version =%d\t",module->module_info.version));
        status = MHCCLIENT_AcquireModule(APPENG_MHC_CLIENT_CS_CAMPAIGN,
                                            module->module_info.module_name,
                                             &module->module_handle);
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
    CS_ACQUISITION_CONTEXT *pacq_ctx = CSACQUISITION_GET_CONTEXT();
    CS_ACQUISITION_MODULE *profile_module = &pacq_ctx->modules[CS_MHC_CLIENT_PROFILE];
    CS_ACQUISITION_MODULE *campaign_module = &pacq_ctx->modules[CS_MHC_CLIENT_CAMPAIGN];
    STATUS    status = ERROR;
    CS_CAMPAIGN_UPDATE_RESULT result = CS_CAMPAIGN_REJECTED;
    APPENG_MHC_MODULE_PAYLOAD *module_payload = (APPENG_MHC_MODULE_PAYLOAD*)payload;

    EPGE_DBG(("CSHandleMHCModuleAcquire"));
    PRINT_START_TIMESTAMP(__func__);
    if (module_payload != NULL)
    {
        if (module_payload->client_id == APPENG_MHC_CLIENT_CS_PROFILE)
        {
            if ((CS_PROFILE_ACQUISITION_IN_PROGRESS != pacq_ctx->profile_state) ||
                (module_payload->handle != profile_module->module_handle))
            {
                EPGE_ERROR_DBG(("CSHandleMHCModuleAcquire: stale Profile completion, handle=%lu",
                    module_payload->handle));
                return ERROR;
            }
            EPGE_DBG(("CSHandleMHCModuleAcquire request_status = %d",module_payload->request_status));
            if (module_payload->request_status == TRUE)
            {
                pacq_ctx->profile_state = CS_PROFILE_ACQUISITION_READY;
                status = OK;
                if (FALSE == CSPROFILE_IsProcessing())
                {
                    pacq_ctx->profile_state = CS_PROFILE_ACQUISITION_PROCESSING;
                    CSPROFILE_GenerateProfileIdList();
                }
            }
            else
            {
                EPGE_ERROR_DBG(("CSHandleMHCModuleAcquire Module Acquisition Failed for module name: %s",
                    profile_module->module_info.module_name));
                pacq_ctx->profile_state = CS_PROFILE_ACQUISITION_CLEANUP;
                pacq_ctx->profile_update_pending = TRUE;
                status = ReleaseCSProfile();
                if (OK == status)
                {
                    status = AcquireCSProfile();
                }
            }
        }
        else if ((module_payload->client_id == APPENG_MHC_CLIENT_CS_CAMPAIGN) &&
            (module_payload->handle == campaign_module->module_handle))
        {
            EPGE_DBG(("CSHandleMHCModuleAcquire request_status = %d",module_payload->request_status));
            if (module_payload->request_status == TRUE)
            {
                status = CSCAMPAIGN_ProcessAcquiredCampaignData(&result);
                /* Always clean up the RAM copy regardless of read/parse/copy outcome. */
                DeleteAcquiredFile(campaign_module->module_info.module_name, STORAGE_FILE_SYSTEM_RAM);
                memset_s(campaign_module, sizeof(*campaign_module), 0, sizeof(*campaign_module));
                status |= MHCCLIENT_DeleteModule(APPENG_MHC_CLIENT_CS_CAMPAIGN, module_payload->handle);
            }
            else
            {
                EPGE_DBG(("CSHandleMHCModuleAcquire Module Acquisition Failed for module name: %s",
                    campaign_module->module_info.module_name));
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
