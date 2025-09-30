/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :    Generic DRM Interface
*  Task/Module Name    :    SAC Initialisation and Configuration using VGDRM
*  File Name                  :    vg_drm.c
*  Author                      :    Ramesh Arsam
*  Originated                 :
*
*  Description                :    This file contains the VGDRM Support (VGDS) functions
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:    $$Author:     $$Date:     $
*
******************************************************************************/

/* General includes */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"

/* API includes */
#include "apicagen.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"
#include "_n3t008.h"
#include "netutils.h"
#include "vgc_drm.h"
#ifdef ENABLE_IP_CLIENT_ONEWAY
#include "vgc_cfg.h"
#endif /*ENABLE_IP_CLIENT_ONEWAY*/
#if (!(defined VG_SESSION_SUPPORT) && (defined ENABLE_DRMSAC_SUPPORT))
#include "vgdrm.h"
#endif /* (!(defined VG_SESSION_SUPPORT) && (defined ENABLE_DRMSAC_SUPPORT)) */

#include "vgc_drm_status.h"
#include "xt_t048.h"

#ifdef ENABLE_MS_SMOOTH_STREAMING
#include "pal_common.h"
#include "pal_fs.h"
#endif /* ENABLE_MS_SMOOTH_STREAMING*/


/* Intramodule includes */
#include "ca_core.h"
#include "vg_common.h"
#include "sac_support.h"
#include "vg_util.h"
#include "vg_drm.h"
#include "casm_ev.h"
#include "cautil.h"

#ifdef POWER_MGR_SUPPORT
#include "power_mgr_interface.h"
#include "power_mgr_internal.h"
#endif /* POWER_MGR_SUPPORT */
/* Generic */
#define NIBBLES_IN_BYTE                             (2)

#ifdef ENABLE_MS_SMOOTH_STREAMING
#define PLAYREADY_FLASH_PARTITION_PATH "/mnt/flash/"
#endif  /* ENABLE_MS_SMOOTH_STREAMING*/


/* Global variable declarations */
#ifdef ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT
OS_EVENT *g_sac2_session_sync_sem = NULL;
#endif /* ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT */

/*static variables*/
static VGDS_OBJECT           f_vgds_object_info[VGDS_OBJECT_TYPE_MAX];
static VGDRM_DRMA_STATUS     f_drma_app_status;

/*Function declarations */
static STATUS VGDRM_Support_CreateMaintenanceObject(VGC_DRM_HANDLE *obj_handle);
static VGC_DRM_STATUS VGDRM_Support_MaintenanceObjectCB(VGC_DRM_HANDLE obj_handle);
static STATUS VGDRM_Support_DestroyMaintenanceObject(VGC_DRM_HANDLE obj_handle);
static void VGDRM_Support_GetObjectHandle(VGDS_OBJECT_TYPE obj_type, VGC_DRM_HANDLE *handle);
static void VGDRM_Support_CacheObjectHandle(VGDS_OBJECT_TYPE obj_type, VGC_DRM_HANDLE handle);
static VGDRM_DRMA_STATUS VGDRM_Support_ConvertDRMMaintenanceStatusToAPPStatus(ULONG status_flags);
static VGC_DRM_STATUS VGDRM_Support_SessionObjectCB(VGC_DRM_HANDLE obj_handle);
static STATUS VGDRM_Support_CreateSessionObject(VGC_DRM_HANDLE *obj_handle);
static STATUS VGDRM_Support_DestroySessionObject(VGC_DRM_HANDLE obj_handle);
static STATUS VGDRM_Support_CreateStatusObject(VGC_DRM_HANDLE *obj_handle);
static VGC_DRM_DEVICE_CATEGORY VGDRM_Support_ConvertAppDeviceTypeToDRMDeviceCategory(
    CA_VGDRM_DEVICE_TYPE device_type);
#ifdef ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT
static STATUS VGDRM_Support_SetConnectionProperties(VGC_DRM_HANDLE obj_handle);
static STATUS VGDRM_Support_CreateSession(VGC_DRM_HANDLE *obj_handle);
#endif /* ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT */

#if (!(defined VG_SESSION_SUPPORT) && (defined ENABLE_DRMSAC_SUPPORT))
static VGDRM_STATUS VGDRM_Support_TermCallback(uint32_t handle, VGDRM_STATE newRunLevel,
    uint32_t status);
static VGDRM_STATUS VGDRM_Support_InitCallback(uint32_t handle, VGDRM_STATE newRunLevel,
    uint32_t status);
static void VGDRM_Support_Shutdown(void);
static void VGDRM_Support_Activate(void);

#ifdef POWER_MGR_SUPPORT
static void VGDRM_Support_RegisterCbWithPowerMgr(void);
static STATUS VGDRM_Support_PowerMgrCB(OPERATING_MODES op_mode);
#endif /* POWER_MGR_SUPPORT */
#endif /* (!(defined VG_SESSION_SUPPORT) && (defined ENABLE_DRMSAC_SUPPORT)) */



/*******************************************************************************
*                            Static Functions                                  *
*******************************************************************************/

#if (!(defined VG_SESSION_SUPPORT) && (defined ENABLE_DRMSAC_SUPPORT))
/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_Activate
 *  Description   : Moves the VG DRM to Active Stage
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : void
 *
 ******************************************************************************/
static void VGDRM_Support_Activate(void)
{
    VGDRM_STATUS ret_status = VGDRM_STATUS_NOT_OK;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_Activate", "Entry"));

    ret_status = VGDRM_RunLevelRequest(VG_ACTIVE_STAGE, 0 /* Nothing to specify as handle*/,
        VGDRM_Support_InitCallback);

    if (ret_status != VGDRM_STATUS_OK)
    {
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_Activate",
                    "VGDRM_Support_Activate Request Failed"));
    }
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_Activate",
                    "<--Exit"));
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_Shutdown
 *  Description   : Moves the VG DRM to Shutdown Stage
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : void
 *
 ******************************************************************************/
static void VGDRM_Support_Shutdown(void)
{
    VGDRM_STATUS ret_status = VGDRM_STATUS_NOT_OK;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_Shutdown", "Entry"));

    ret_status = VGDRM_RunLevelRequest(VG_SHUTDOWN_STAGE, 0 /* Nothing to specify as handle*/,
        VGDRM_Support_TermCallback);

    if (ret_status != VGDRM_STATUS_OK)
    {
        VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_Shutdown",
                    "VGDRM_Support_Shutdown Request Failed"));
    }
}

#ifdef POWER_MGR_SUPPORT
/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_PowerMgrCB
 *  Description   : Callback registered with power manager for notifying system standby
 *
 *  Parameters    : op_mode -NORMAL, STANDBY, SHUTDOWN or PASSIVE_STANDBY mode
 *
 *  Changes       : None
 *  Returns       : OK on successful closure, else NOT_OK
 *
 ******************************************************************************/
static STATUS VGDRM_Support_PowerMgrCB(OPERATING_MODES op_mode)
{
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_PowerMgrCB", "Entry"));
    if (SHUTDOWN_MODE == op_mode)
    {
        VGDRM_Support_Terminate();
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGDRM_Support_PowerMgrCB", "Exit"));
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_RegisterCbWithPowerMgr
 *  Description   : This fuction registers VG DRM callback with power manager for
 *                  shutdown notification
 *
 *  Input Params  : None
 *  Output Params : None
 *  Returns       : void
 *
 ******************************************************************************/
static void VGDRM_Support_RegisterCbWithPowerMgr(void)
{
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_RegisterCbWithPowerMgr","Entry"));

    /* Register with Power manger for standby notification */
    if (OK != PowerManager_CoreInternalRegisterCallback(POWER_MGR_INTERNAL_VGDRM,
            VGDRM_Support_PowerMgrCB))
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VGDRM_Support_RegisterCbWithPowerMgr",
                "PowerManager_CoreInternalRegisterCallback registration failed !!! "));
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_RegisterCbWithPowerMgr","Exit"));
}
#endif /* POWER_MGR_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_InitCallback
 *  Description   : This is callback that is called by VGC DRM to CASM when
                 there is change is VGC DRM state
 *
 *  Parameters    : uint32_t handle
 *                  VGDRM_STATE newRunLevel
 *                  uint32_t status
 *  Changes       : none
 *  Returns       : VGDRM_STATUS
 *
 ******************************************************************************/
static VGDRM_STATUS VGDRM_Support_InitCallback(uint32_t handle, VGDRM_STATE newRunLevel,
    uint32_t status)
{
    CA_PL_VG_DRM_STATUS vg_drm_status = {0,};
    STATUS post_status = NOT_OK;
    VGDRM_STATUS ret_status = VGDRM_STATUS_OK;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_InitCallback",
                "Init newRunLevel %d, Returned Status %d handle %d",
                newRunLevel, status, handle));

    vg_drm_status.vgdrm_runlevel = newRunLevel;
    vg_drm_status.vgdrm_status = status;
    vg_drm_status.vgdrm_handle = handle;

    /* Post an event to switch from VG DRM to CASM context */
    post_status = (STATUS)SendCasmEvent(CA_EV_VG_DRM_INIT_STATUS,
                                &vg_drm_status, sizeof(CA_PL_VG_DRM_STATUS));

    if (post_status != OK)
    {
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_InitCallback",
                    "Error in posting CA_EV_VG_DRM_INIT_STATUS"));
        ret_status = VGDRM_STATUS_NOT_OK;
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_TermCallback
 *  Description   : This is callback that is called by VGC DRM to CASM when
                 there is change is VGC DRM state
 *
 *  Parameters    : uint32_t handle
 *                  VGDRM_STATE newRunLevel
 *                  uint32_t status
 *  Changes       : none
 *  Returns       : VG_STATUS
 *
 ******************************************************************************/
static VGDRM_STATUS VGDRM_Support_TermCallback(uint32_t handle, VGDRM_STATE newRunLevel,
    uint32_t status)
{
    CA_PL_VG_DRM_STATUS vg_drm_status = {0,};
    STATUS post_status = NOT_OK;
    VGDRM_STATUS ret_status = VGDRM_STATUS_OK;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_TermCallback",
                "Init newRunLevel %d, Returned Status %d handle %d",
                newRunLevel, status, handle));

    vg_drm_status.vgdrm_runlevel = newRunLevel;
    vg_drm_status.vgdrm_status = status;
    vg_drm_status.vgdrm_handle = handle;

    /* Post an event to switch from VG DRM to CASM context */
    post_status = (STATUS)SendCasmEvent(CA_EV_VG_DRM_TERM_STATUS,
                                &vg_drm_status, sizeof(CA_PL_VG_DRM_STATUS));

    if (post_status != OK)
    {
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_TermCallback",
                    "Error in posting CA_EV_VG_DRM_TERM_STATUS"));
        ret_status = VGDRM_STATUS_NOT_OK;
    }

    return ret_status;
}
#endif /* (!(defined VG_SESSION_SUPPORT) && (defined ENABLE_DRMSAC_SUPPORT)) */

STATUS VGDRM_Support_ProcessMaintenanceObject(VGC_DRM_HANDLE obj_handle)
{
#if !defined (ENABLE_DRMSAC_SUPPORT) && defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
    GCA_STATUS status = GCA_ACTION_FAILED;
    PL_VGDRM_DRMA_STATUS pl_drma_status = {0};

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_ProcessMaintenanceObject",
        "obj_handle = 0x%X", obj_handle));

    status = VGDRM_Support_GetDRMAStatus(&pl_drma_status.drma_status);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_ProcessMaintenanceObject",
        "VGDRM_Support_GetDRMAStatus: drma_status = 0x%X", pl_drma_status.drma_status));

    if (GCA_OK == status)
    {
        /*Notify DRMA status to APP*/
        (void)CORE_PostApplicationEvent(EV_CA_CADRM_DRMA_STATUS_UPDATED,
                                        &pl_drma_status,
                                        sizeof(PL_VGDRM_DRMA_STATUS));
    }
#endif
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_MaintenanceObjectCB
 *  Description      : This callback is called by VGDRM when there are updates to the DRM mainenance object
 *
 *  Parameters     : obj_handle
 *  Changes         : none
 *  Returns          : VGC_DRM_STATUS
 *
 ******************************************************************************/
static VGC_DRM_STATUS VGDRM_Support_MaintenanceObjectCB(VGC_DRM_HANDLE obj_handle)
{
    STATUS post_status = NOT_OK;
    CA_PL_VGDS_INFO pl_vgds_object;

    pl_vgds_object.object_type = VGDS_OBJECT_TYPE_MAINTENANCE;
    pl_vgds_object.object_handle = obj_handle;

    CASM_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "VGDRM_Support_MaintenanceObjectCB",
             "CALLBACK called by VGDRM"));

    post_status = (STATUS)SendCasmEvent(CA_EV_VG_NOTIFY_DRM_OBJECT, &pl_vgds_object, sizeof(CA_PL_VGDS_INFO));
    if(post_status != OK)
    {
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_MaintenanceObjectCB",
                 "post_status=0x%x", post_status));
    }
    return post_status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_GetObjectHandle
 *  Description      : Gets the DRM object handle based on object type
 *
 *  Parameters     : obj_type, handle
 *  Changes         : handle
 *  Returns          : none
 *
 ******************************************************************************/
static void VGDRM_Support_GetObjectHandle(VGDS_OBJECT_TYPE obj_type, VGC_DRM_HANDLE *handle)
{
    *handle = f_vgds_object_info[obj_type].handle;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_CacheObjectHandle
 *  Description      : Caches the DRM object handle for further use
 *
 *  Parameters     : obj_type, handle
 *  Changes         : f_vgds_object_info
 *  Returns          : none
 *
 ******************************************************************************/
static void VGDRM_Support_CacheObjectHandle(VGDS_OBJECT_TYPE obj_type, VGC_DRM_HANDLE handle)
{
    f_vgds_object_info[obj_type].handle = handle;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_SessionObjectCB
 *  Description      : This callback is called by VGDRM when there are updates to the DRM session object
 *
 *  Parameters     : obj_handle
 *  Changes         : none
 *  Returns          : VGC_DRM_STATUS
 *
 ******************************************************************************/
static VGC_DRM_STATUS VGDRM_Support_SessionObjectCB(VGC_DRM_HANDLE obj_handle)
{
    STATUS ret_status                   = OK;
#ifdef ENABLE_SECURE_HOME_NETWORK_SUPPORT
    CA_PL_VGDS_INFO pl_vgds_object      = {0};
#endif /* ENABLE_SECURE_HOME_NETWORK_SUPPORT */
#ifdef ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT
    VGC_DRM_HANDLE sac2_object_handle   = {0};
#endif /* ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT */

    CASM_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "VGDRM_Support_SessionObjectCB",
             "CALLBACK called by VGDRM"));

#ifdef ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT
    /* Check if it is SAC2 object we need to process */
    VGDRM_Support_GetObjectHandle(VGDS_OBJECT_TYPE_SESSION, &sac2_object_handle);

    if(sac2_object_handle == obj_handle)
    {
        /* Releasing the semaphore to make the creation of SAC2 session as sync behaviour.
           This has to be released if the callback is for cached SAC2 handle  */
        OSSemPost(g_sac2_session_sync_sem);
    }
    else
#endif /* ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT */
    {
#ifdef ENABLE_SECURE_HOME_NETWORK_SUPPORT
        pl_vgds_object.object_type = VGDS_OBJECT_TYPE_SESSION;
        pl_vgds_object.object_handle = obj_handle;

        ret_status = (STATUS)SendCasmEvent(CA_EV_VG_NOTIFY_DRM_OBJECT, &pl_vgds_object, sizeof(CA_PL_VGDS_INFO));
        if(ret_status != OK)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_SessionObjectCB",
                     "ret_status=0x%x", ret_status));
        }
#else
        ret_status = OK;        /* Warning removal */
#endif /* ENABLE_SECURE_HOME_NETWORK_SUPPORT */
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_CreateSessionObject
 *  Description      : Creates the DRM session object and returns handle to the object
 *
 *  Parameters     : obj_handle
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
static STATUS VGDRM_Support_CreateSessionObject(VGC_DRM_HANDLE *obj_handle)
{
    VGC_DRM_STATUS drm_status = VGC_DRM_STATUS_FAIL;
    STATUS status = OK;

    drm_status = VGC_DRM_Session_CreateObject(obj_handle);
    if(drm_status != VGC_DRM_STATUS_OK)
    {
        status = NOT_OK;
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_CreateSessionObject",
                  "status = 0x%x", drm_status));
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_DestroySessionObject
 *  Description      : Destroys the DRM Session object
 *
 *  Parameters     : obj_handle
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
static STATUS VGDRM_Support_DestroySessionObject(VGC_DRM_HANDLE obj_handle)
{
    VGC_DRM_STATUS drm_status = VGC_DRM_STATUS_FAIL;
    STATUS status = OK;

    drm_status = VGC_DRM_Session_DestroyObject(obj_handle);
    if(drm_status != VGC_DRM_STATUS_OK)
    {
        status = NOT_OK;
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_DestroySessionObject",
                "Activation Object Destroy Failed, status = 0x%x", drm_status));
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_CreateStatusObject
 *  Description      : Creates the DRM status object and returns handle to the object
 *
 *  Parameters     : obj_handle
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
static STATUS VGDRM_Support_CreateStatusObject(VGC_DRM_HANDLE *obj_handle)
{
    STATUS status = OK;

#if (defined ENABLE_DRM_CRYPTO_HANDLING  && defined VG_SESSION_SUPPORT)
    VGC_DRM_STATUS drm_status = VGC_DRM_STATUS_FAIL;

    drm_status = VGC_DRM_Status_CreateObject(obj_handle);

    if(drm_status != VGC_DRM_STATUS_OK)
    {
        status = NOT_OK;
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_CreateStatusObject",
                  "Creating Status Object failed, status = 0x%x", drm_status));
    }
#endif /* (defined ENABLE_DRM_CRYPTO_HANDLING  && defined VG_SESSION_SUPPORT) */
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_ConvertDRMMaintenanceStatusToAPPStatus
 *  Description      : Converts DRMA status to Application status
 *
 *  Parameters     : [IN] status_flags
 *  Changes         : none
 *  Returns          : VGDRM_DRMA_STATUS
 *
 ******************************************************************************/
static VGDRM_DRMA_STATUS VGDRM_Support_ConvertDRMMaintenanceStatusToAPPStatus(ULONG status_flags)
{
    VGDRM_DRMA_STATUS app_status = VGDRM_DRMA_STATUS_ERROR;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_ConvertDRMMaintenanceStatusToAPPStatus",
            "DRM Maintenance status_flags = 0x%X", status_flags));

    if(IS_STATUS_SET(status_flags, VGC_DRM_MAINTENANCE_STATUS_FLAGS_OK))
    {
        app_status = SET_STATUS_BIT(app_status, VGDRM_DRMA_STATUS_OK);
    }

    if(IS_STATUS_SET(status_flags, VGC_DRM_MAINTENANCE_STATUS_FLAGS_ERROR))
    {
        app_status = SET_STATUS_BIT(app_status, VGDRM_DRMA_STATUS_ERROR);
    }

    if(IS_STATUS_SET(status_flags, VGC_DRM_MAINTENANCE_STATUS_FLAGS_ACTIVATED))
    {
        app_status = SET_STATUS_BIT(app_status, VGDRM_DRMA_STATUS_ACTIVATED);
    }

    if(IS_STATUS_SET(status_flags, VGC_DRM_MAINTENANCE_STATUS_FLAGS_ONLINE_REQUIRED))
    {
        app_status = SET_STATUS_BIT(app_status, VGDRM_DRMA_STATUS_ONLINE_REQUIRED);
    }

    if(IS_STATUS_SET(status_flags, VGC_DRM_MAINTENANCE_STATUS_FLAGS_SERVER_ERROR))
    {
        app_status = SET_STATUS_BIT(app_status, VGDRM_DRMA_STATUS_SERVER_ERROR);
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_ConvertDRMMaintenanceStatusToAPPStatus",
            "APP status = 0x%X", app_status));
    return app_status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_CreateMaintenanceObject
 *  Description      : Creates the DRM maintenance object and returns handle to the object
 *
 *  Parameters     : obj_handle
 *  Changes         : none
 *  Returns          : VGC_DRM_STATUS
 *
 ******************************************************************************/
static STATUS VGDRM_Support_CreateMaintenanceObject(VGC_DRM_HANDLE *obj_handle)
{
    VGC_DRM_STATUS drm_status = VGC_DRM_STATUS_FAIL;
    STATUS status = OK;

    drm_status = VGC_DRM_Maintenance_CreateObject(obj_handle);
    if(drm_status != VGC_DRM_STATUS_OK)
    {
        status = NOT_OK;
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_CreateMaintenanceObject",
                  "status = 0x%x", status));
    }
    return status;
}

#ifdef ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT
/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_SetConnectionProperties
 *  Description      : Sets the SAC connection properties like SGW server URI, Port num and target server
 *
 *  Parameters     : obj_handle
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
static STATUS VGDRM_Support_SetConnectionProperties(VGC_DRM_HANDLE obj_handle)
{
    VGC_DRM_STATUS drm_status = VGC_DRM_STATUS_FAIL;
    STATUS status = OK;
    SGW_SERVER_DETAILS sgw_uri;
    USHORT port_number = 0;

    do
    {
        if(VGDRM_Support_IsSecureGatewayURIAvailable() != TRUE)
        {
            status = NOT_OK;
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_SetConnectionProperties",
                      "SGW is not available"));
            break;
        }

        VGDRM_Support_GetSGWURI(&sgw_uri);
        port_number = (USHORT)atoi((const char *)sgw_uri.port);

        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_SetConnectionProperties",
                 "SGW URI=%s port_num=%d target_server=%s",
                  sgw_uri.server, port_number, VG_TARGET_SERVER));

        drm_status = VGC_DRM_Session_SetConnectionProperties(obj_handle,
                                                   VGC_DEFAULT_AUTHENTICATION_URL_TYPE,sgw_uri.server,
                                                   port_number,(uint8_t *)VG_TARGET_SERVER);

        if(drm_status != VGC_DRM_STATUS_OK)
        {
            status = NOT_OK;
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_SetConnectionProperties",
                     "SetConnectionProperties failed, status=0x%x", drm_status));
            break;
        }
    }while(FALSE);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_CreateSession
 *  Description      : Creates the DRM Session object, registers object with VGDRM, sets connection
 *                          properties and connects to the Secure gateway server
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
static STATUS VGDRM_Support_CreateSession(VGC_DRM_HANDLE *obj_handle)
{
    STATUS status = OK;

    do
    {
        /*Create a new DRM default session object*/
        status = VGDRM_Support_CreateObject(VGDS_OBJECT_TYPE_SESSION, obj_handle);
        if(status == NOT_OK)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_CreateSession",
                     "VGDRM_Support_CreateObject failed"));
            break;
        }

        VGDRM_Support_CacheObjectHandle(VGDS_OBJECT_TYPE_SESSION, *obj_handle);

        /* Register a callback with VGDRM, to receive notifications on session object created above */
        status = VGDRM_Support_RegisterObjectCB(VGDS_OBJECT_TYPE_SESSION, *obj_handle);
        if(status == NOT_OK)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_CreateSession",
                     "VGDRM_Support_RegisterObjectCB failed"));
            break;
        }

        /* Set the SGW Server URL, Port and DRM and target server app with VGDRM */
        status = VGDRM_Support_SetConnectionProperties(*obj_handle);
        if(status == NOT_OK)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_CreateSession",
                     "VGDRM_Support_SetConnectionProperties failed"));
            break;
        }

        /* Connect to DRM server through SGW */
        status = VGDRM_Support_ConnectToServer(*obj_handle);
        if(status == NOT_OK)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_CreateSession",
                    "VGDRM_Support_ConnectToServer failed"));
            break;
        }
    }while(FALSE);

    CASM_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "VGDRM_Support_CreateSession",
             "status=%d", status));
    return status;
}
#endif /* ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT */

/*******************************************************************************
*                          Non Static Functions                                *
*******************************************************************************/

#ifdef ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT
/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_CreateSAC2SessionHandle
 *  Description      : Creates SAC2 session handle.
 *
 *  Parameters     : [OUT]: p_session_handle
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS VGDRM_Support_CreateSAC2Session(SAC_SESSION_HANDLE *p_session_handle)
{
    CA_VGDRM_STATUS vg_status       = CA_VGDRM_STATUS_FAIL;
    ULONG status_flags              = 0;
    ULONG reserved                  = 0;
    STATUS vgc_status               = NOT_OK;
    UBYTE err                       = 0;
    VGC_DRM_HANDLE object_handle    = VGC_DRM_INVALID_OBJECT_HANDLE;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_CreateSAC2Session",
            "Entry"));

    vgc_status = VGDRM_Support_CreateSession(&object_handle);

    if(OK == vgc_status)
    {
        /* Pend on semaphore here to make SAC2 creation as sync behaviour */
        OSSemPend(g_sac2_session_sync_sem, OS_NO_TIMEOUT, &err);

        if ( (OS_NO_ERR == err) &&
             (VGC_DRM_STATUS_OK == VGC_DRM_Session_GetStatus( object_handle, (uint32_t *)&status_flags, (uint32_t *)&reserved)))
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_CreateSAC2Session",
                     "status_flags = 0x%x", status_flags));
            if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_FLAGS_OK))
            {
                *p_session_handle= object_handle;
                vg_status = CA_VGDRM_STATUS_OK;
            }
        }
    }

    if((CA_VGDRM_STATUS_OK != vg_status) && (VGC_DRM_INVALID_OBJECT_HANDLE != object_handle))
    {
        /* Destroy the SAC handle as setting of connection properties or connect server as failed */
        if(NOT_OK == VGDRM_Support_DestroyObject(VGDS_OBJECT_TYPE_SESSION, object_handle))
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_CreateSAC2Session",
                    "VGDRM_Support_DestroyObject failed for session handle: %d ", object_handle));
        }
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_CreateSAC2Session",
            "Exit"));

    return vg_status;
}


/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_DestroySAC2SessionHandle
 *  Description      : Destroys SAC2 session handle.
 *
 *  Parameters     : [IN]: session_handle
 *  Changes         : none
 *  Returns          : CA_VGDRM_STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS VGDRM_Support_DestroySAC2SessionHandle(SAC_SESSION_HANDLE session_handle)
{
    CA_VGDRM_STATUS vg_status   = CA_VGDRM_STATUS_FAIL;
    STATUS vgc_status           = NOT_OK;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_DestroySAC2SessionHandle",
            "Entry"));

    if(VGC_DRM_INVALID_OBJECT_HANDLE != session_handle )
    {
        vgc_status  = VGDRM_Support_DestroyObject(VGDS_OBJECT_TYPE_SESSION, session_handle);

        if(OK == vgc_status)
        {
            vg_status = CA_VGDRM_STATUS_OK;
        }
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_DestroySAC2SessionHandle",
            "Exit"));

    return vg_status;
}

/*******************************************************************************
 *
 *  Function Name   : VGDRM_Support_EncryptSAC2Packet
 *  Description     : Get the header length from DRM and allocates memory for the
 *                    requested length and request DRM to encrypt the data and provide
 *                    the encrypted data in allocated memory.
 *
 *  Parameters      : [IN]: session_handle
 *                    [IN-OUT]: p_sac2_encrypt_info
 *  Changes         : none
 *  Returns         : VGDRM_STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS VGDRM_Support_EncryptSAC2Packet(SAC_SESSION_HANDLE session_handle, SAC2_ENCRYPTION_INFO *p_sac2_encrypt_info)
{
    CA_VGDRM_STATUS vg_status   = CA_VGDRM_STATUS_FAIL;
    VGC_DRM_STATUS vgc_status   = VGC_DRM_STATUS_FAIL;
    ULONG target_url_length     = 0;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_EncryptSAC2Packet",
            "Entry"));

    target_url_length = strlen(p_sac2_encrypt_info->p_sac2_session_config->target_url);

    vgc_status = VGC_DRM_Session_GetHttpForwardRequestHeaderLen((VGC_DRM_HANDLE)session_handle,
                                                                p_sac2_encrypt_info->p_sac2_packet_info->http_body_len,
                                                                target_url_length,
                                                                (uint32_t *)&p_sac2_encrypt_info->p_sac2_packet_info->http_header_len);

    if(VGC_DRM_STATUS_OK == vgc_status)
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_EncryptSAC2Packet",
                "VGC_DRM_Session_ProtectHttpForwardRequest returned length: %d", p_sac2_encrypt_info->p_sac2_packet_info->http_header_len));

        p_sac2_encrypt_info->p_sac2_packet_info->http_headers_info =
                                        (UBYTE *)p_sac2_encrypt_info->malloc_cb(p_sac2_encrypt_info->p_sac2_packet_info->http_header_len);

        if(NULL != p_sac2_encrypt_info->p_sac2_packet_info->http_headers_info)
        {
            vgc_status = VGC_DRM_Session_ProtectHttpForwardRequest((VGC_DRM_HANDLE)session_handle,
                                                                    p_sac2_encrypt_info->p_sac2_packet_info->num_data_items,
                                                                    p_sac2_encrypt_info->p_sac2_packet_info->data_items,
                                                                    (uint32_t *)p_sac2_encrypt_info->p_sac2_packet_info->data_item_len,
                                                                    p_sac2_encrypt_info->p_sac2_session_config->target_url,
                                                                    (UBYTE *)p_sac2_encrypt_info->p_sac2_packet_info->http_headers_info);

            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_EncryptSAC2Packet",
                    "VGC_DRM_Session_ProtectHttpForwardRequest returned with status: %d", vgc_status));

            if(VGC_DRM_STATUS_OK == vgc_status)
            {
                vg_status = CA_VGDRM_STATUS_OK;
            }
            else
            {
                p_sac2_encrypt_info->free_cb(p_sac2_encrypt_info->p_sac2_packet_info->http_headers_info);
                p_sac2_encrypt_info->p_sac2_packet_info->http_headers_info = NULL;
            }
        }
        else
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_EncryptSAC2Packet",
                    "Memory allcoation for headers is FAILED"));
        }
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_EncryptSAC2Packet",
                "VGC_DRM_Session_GetHttpForwardRequestHeaderLen failed with status %d", vgc_status));
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_EncryptSAC2Packet",
            "Exit"));

    return vg_status;
}

/*******************************************************************************
 *
 *  Function Name   : VGDRM_Support_DecryptSAC2Packet
 *  Description     : Get the header length from DRM and allocates memory for the
 *                    requested length and request DRM to encrypt the data and provide
 *                    the encrypted data in allocated memory.
 *
 *  Parameters      : [IN]: session_handle
 *                    [IN-OUT]: p_sac2_decrypt_info
 *  Changes         : none
 *  Returns         : VGDRM_STATUS
 *
 ******************************************************************************/
CA_VGDRM_STATUS VGDRM_Support_DecryptSAC2Packet(SAC_SESSION_HANDLE session_handle, SAC2_DECRYPTION_INFO *p_sac2_decrypt_info)
{
    CA_VGDRM_STATUS vg_status   = CA_VGDRM_STATUS_FAIL;
    VGC_DRM_STATUS vgc_status   = VGC_DRM_STATUS_FAIL;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_DecryptSAC2Packet",
            "Entry"));

    vgc_status = VGC_DRM_Session_RecoverHttpForwardRequest((VGC_DRM_HANDLE)session_handle,
                                                            p_sac2_decrypt_info->sac2_packet_info.num_data_items,
                                                            p_sac2_decrypt_info->sac2_packet_info.data_items,
                                                            (uint32_t *)p_sac2_decrypt_info->sac2_packet_info.data_item_len,
                                                            p_sac2_decrypt_info->sac2_packet_info.http_headers_info,
                                                            p_sac2_decrypt_info->sac2_packet_info.http_status);

    if(VGC_DRM_STATUS_OK == vgc_status)
    {
        vg_status = CA_VGDRM_STATUS_OK;
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_DecryptSAC2Packet",
                "VGC_DRM_Session_RecoverHttpForwardRequest failed with status %d", vgc_status));
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_DecryptSAC2Packet",
            "Exit"));

    return vg_status;
}
#endif /* ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_InitMaintenanceObject
 *  Description      : Creates the DRM Maintenance obejct and registers with VG-DRM
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
void VGDRM_Support_InitMaintenanceObject(void)
{
    STATUS status = OK;
    VGC_DRM_HANDLE object_handle = VGC_DRM_INVALID_OBJECT_HANDLE;

    do
    {
       /* Create a Maintenance object with VGDRM, to monitor overall status of DRM library */
        status = VGDRM_Support_CreateObject(VGDS_OBJECT_TYPE_MAINTENANCE, &object_handle);
        if(status != OK)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_InitMaintenanceObject",
                            "Maintenance Object Creation failed, status=0x%x", status));
            break;
        }

        VGDRM_Support_CacheObjectHandle(VGDS_OBJECT_TYPE_MAINTENANCE, object_handle);

        status = VGDRM_Support_RegisterObjectCB(VGDS_OBJECT_TYPE_MAINTENANCE, object_handle);
        if(status != OK)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_InitMaintenanceObject",
                            "VGDRM_Support_RegisterObjectCB failed, status=0x%x", status));
            break;
        }
    }while(FALSE);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_InitMaintenanceObject",
                    "status = 0x%x", status));
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_DestroyMaintenanceObj
 *  Description      : Destroys the DRM maintenance object
 *
 *  Parameters     : obj_handle
 *  Changes         : none
 *  Returns          : VGC_DRM_STATUS
 *
 ******************************************************************************/
void VGDRM_Support_DestroyMaintenanceObj(void)
{
    VGC_DRM_HANDLE obj_handle = 0x0;
    STATUS status = OK;

    VGDRM_Support_GetObjectHandle(VGDS_OBJECT_TYPE_MAINTENANCE, &obj_handle);

    status = VGDRM_Support_DestroyMaintenanceObject(obj_handle);

    if(status != OK)
    {
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_DestroyMaintenanceObj",
                 "Maintenance Object Destroy Failed"));
    }
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_DestroyMaintenanceObject
 *  Description      : Destroys the DRM maintenance object
 *
 *  Parameters     : obj_handle
 *  Changes         : none
 *  Returns          : VGC_DRM_STATUS
 *
 ******************************************************************************/
static STATUS VGDRM_Support_DestroyMaintenanceObject(VGC_DRM_HANDLE obj_handle)
{
    VGC_DRM_STATUS drm_status = VGC_DRM_STATUS_FAIL;
    STATUS status = OK;

    drm_status = VGC_DRM_Maintenance_DestroyObject(obj_handle);
    if(drm_status != VGC_DRM_STATUS_OK)
    {
        status = NOT_OK;
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_DestroyMaintenanceObject",
                 "status = 0x%x", drm_status));
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_ConnectToServer
 *  Description      : This api shall inform VG DRM to connect to the server bound to specified DRM object
 *
 *  Parameters     : obj_handle
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
STATUS VGDRM_Support_ConnectToServer(VGC_DRM_HANDLE obj_handle)
{
    VGC_DRM_STATUS drm_status = VGC_DRM_STATUS_FAIL;
    STATUS status = OK;

    drm_status = VGC_DRM_Session_ConnectToServer(obj_handle);
    if(drm_status != VGC_DRM_STATUS_OK)
    {
        status = NOT_OK;
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ConnectToServer",
                  "status=0x%x", drm_status));
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_RegisterObjectCB
 *  Description      : Creates the required SAC object
 *
 *  Parameters     : object_type, obj_handle
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
STATUS VGDRM_Support_RegisterObjectCB(VGDS_OBJECT_TYPE object_type, VGC_DRM_HANDLE obj_handle)
{
    STATUS status = OK;
    VGC_DRM_STATUS drm_status = VGC_DRM_STATUS_FAIL;
    VGC_DRM_ClientNotify *pNotify = NULL;

    switch(object_type)
    {
        case VGDS_OBJECT_TYPE_MAINTENANCE:
            pNotify = VGDRM_Support_MaintenanceObjectCB;
            break;

        case VGDS_OBJECT_TYPE_SESSION:
            pNotify = VGDRM_Support_SessionObjectCB;
            break;

        default:
            break;
    }

    if(pNotify != NULL)
    {
        drm_status = VGC_DRM_SetObjectClientNotify(obj_handle, pNotify);
    }

    if(drm_status == VGC_DRM_STATUS_FAIL)
    {
        status = NOT_OK;
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_RegisterObjectCB",
                 "Object CB Registration Failed for object type=0x%x, status=0x%x",object_type, drm_status));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_CreateObject
 *  Description      : Creates the DRM object based on type
 *
 *  Parameters     : object_type, obj_handle
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
STATUS VGDRM_Support_CreateObject(VGDS_OBJECT_TYPE object_type, VGC_DRM_HANDLE *obj_handle)
{
    STATUS status = NOT_OK;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_CreateObject",
            "object_type=0x%x", object_type));

    switch(object_type)
    {
        case VGDS_OBJECT_TYPE_MAINTENANCE:
            status = VGDRM_Support_CreateMaintenanceObject(obj_handle);
            break;

        case VGDS_OBJECT_TYPE_SESSION:
            status = VGDRM_Support_CreateSessionObject(obj_handle);
            break;

        case VGDS_OBJECT_TYPE_STATUS:
            status = VGDRM_Support_CreateStatusObject(obj_handle);
            break;

        default:
            break;
    }
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_CreateObject",
            "status=0x%x", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_DestroyObject
 *  Description      : Destroys the DRM object based on type
 *
 *  Parameters     : object_type, obj_handle
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
STATUS VGDRM_Support_DestroyObject(VGDS_OBJECT_TYPE object_type, VGC_DRM_HANDLE obj_handle)
{
    STATUS status = NOT_OK;

    switch(object_type)
    {
        case VGDS_OBJECT_TYPE_MAINTENANCE:
            status = VGDRM_Support_DestroyMaintenanceObject(obj_handle);
            break;

        case VGDS_OBJECT_TYPE_SESSION:
            status = VGDRM_Support_DestroySessionObject(obj_handle);
            break;

        case VGDS_OBJECT_TYPE_STATUS:
            status = VGDRM_Support_DestroyStatusObject(obj_handle);
            break;

        default:
            break;
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_DestroyObject",
             "object_type=0x%x status=0x%x", object_type, status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_ProcessDRMObject
 *  Description      : Processes the DRM object based on object type
 *
 *  Parameters     : payload
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
void VGDRM_Support_ProcessDRMObject(void *payload)
{
    STATUS status = NOT_OK;
    CA_PL_VGDS_INFO *pld = (CA_PL_VGDS_INFO *)payload;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_ProcessDRMObject",
             "pld->object_type = 0x%x", pld->object_type));
    switch(pld->object_type)
    {
#ifdef ENABLE_SECURE_HOME_NETWORK_SUPPORT
        case VGDS_OBJECT_TYPE_SESSION:
            status = VGDRM_Support_ProcessSessionObject(pld->object_handle);
            break;
#endif /* ENABLE_SECURE_HOME_NETWORK_SUPPORT */

        case VGDS_OBJECT_TYPE_MAINTENANCE:
            status = VGDRM_Support_ProcessMaintenanceObject(pld->object_handle);
            break;

        default:
            break;
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_ProcessDRMObject",
             "status = 0x%x", status));
    status = status;
}

#ifdef ENABLE_DRMSAC_SUPPORT
/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_GetSACStatus
 *  Description      : Gets the SAC status
 *
 *  Parameters     : diagnostic_parameter
 *  Changes         : none
 *  Returns          : None
 *
 ******************************************************************************/
void VGDRM_Support_GetSACStatus(VGDRM_SAC_STATUS_INFO *sgw_sac_info)
{
    if(sgw_sac_info != NULL)
    {
        sgw_sac_info->sac_error_type = VGDRM_Support_GetSACErrorCode();
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_GetSACStatus",
                  "SAC Status = 0x%x",sgw_sac_info->sac_error_type));
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_GetSACStatus",
                  "sgw_sac_info is NULL"));
    }
}
#endif /* ENABLE_DRMSAC_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_DestroyStatusObject
 *  Description      : Destroys the DRM status object
 *
 *  Parameters     : obj_handle
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
STATUS VGDRM_Support_DestroyStatusObject(VGC_DRM_HANDLE obj_handle)
{
    STATUS status = OK;

#if (defined ENABLE_DRM_CRYPTO_HANDLING  && defined VG_SESSION_SUPPORT)
    VGC_DRM_STATUS drm_status = VGC_DRM_STATUS_FAIL;

    drm_status = VGC_DRM_Status_DestroyObject(obj_handle);
    if(drm_status != VGC_DRM_STATUS_OK)
    {
        status = NOT_OK;
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_DestroyStatusObject",
                 "Destroying status object failed, status = 0x%x", drm_status));
    }
#endif /* (defined ENABLE_DRM_CRYPTO_HANDLING  && defined VG_SESSION_SUPPORT) */

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_StatusGetStatus
 *  Description      : Gets the DRM Status object status and processes it
 *
 *  Parameters     : object_handle
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
STATUS VGDRM_Support_StatusGetStatus(VGC_DRM_HANDLE object_handle, ULONG *license_status_flags)
{
    STATUS status = NOT_OK;

#if (defined ENABLE_DRM_CRYPTO_HANDLING  && defined VG_SESSION_SUPPORT)
    VGC_DRM_STATUS drm_status = VGC_DRM_STATUS_FAIL;
    ULONG status_flags = 0;
    ULONG status_info_type = 0;
    ULONG status_info_len = 0;

    drm_status = VGC_DRM_Status_GetStatus( object_handle, (uint32_t *)&status_flags,
                        (uint32_t *)&status_info_type, (uint32_t *)&status_info_len);
    if(drm_status == VGC_DRM_STATUS_OK)
    {
        *license_status_flags = status_flags;
        status = OK;
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_StatusGetStatus",
              "drm_status=0x%x,status_flags=0x%x", drm_status, status_flags));

#endif /* (defined ENABLE_DRM_CRYPTO_HANDLING  && defined VG_SESSION_SUPPORT) */
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_StatusGetStatus", "status=%d", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_OpenStatusObject
 *  Description      : Creates a status object and caches its handle
 *
 *  Parameters     : status_object_handle
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
STATUS VGDRM_Support_OpenStatusObject(VGC_DRM_HANDLE *status_object_handle)
{
    STATUS status = NOT_OK;

    /* Upon Receiving a DRM error blob from VG Session, We proceed to creeate a status object with VGDRM */
    status = VGDRM_Support_CreateObject(VGDS_OBJECT_TYPE_STATUS, status_object_handle);
    if(status == OK)
    {
        /* Cache the Status object handle for subsequent use */
        VGDRM_Support_CacheObjectHandle(VGDS_OBJECT_TYPE_STATUS, *status_object_handle);
    }

    return status;
}
/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_CacheDRMAStatus
 *  Description      : Gets the SAC status
 *
 *  Parameters     : [IN] drma_status
 *  Changes         : none
 *  Returns          : None
 *
 ******************************************************************************/
void VGDRM_CacheDRMAStatus(VGDRM_DRMA_STATUS drma_app_status)
{
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_CacheDRMAStatus",
            "drma_status = 0x%X", drma_app_status));
    f_drma_app_status = drma_app_status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_GetDRMAStatus
 *  Description      : Gets the DRMA status
 *
 *  Parameters     : [OUT] drma_app_status
 *  Changes         : none
 *  Returns          : None
 *
 ******************************************************************************/
void VGDRM_GetDRMAStatus(VGDRM_DRMA_STATUS *drma_app_status)
{
    *drma_app_status = f_drma_app_status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_GetObject
 *  Description      : Gets the required object
 *
 *  Parameters     : obj_type
 *  Changes         : none
 *  Returns          : VGDS_OBJECT*
 *
 ******************************************************************************/
VGDS_OBJECT* VGDRM_GetObject(VGDS_OBJECT_TYPE obj_type)
{
    return &(f_vgds_object_info[obj_type]);
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_GetDRMAStatus
 *  Description      : Gets the DRM status
 *
 *  Parameters     : [OUT]: drma_status
 *  Changes         : none
 *  Returns          : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS VGDRM_Support_GetDRMAStatus(VGDRM_DRMA_STATUS *drma_status)
{
    GCA_STATUS status           = GCA_ACTION_FAILED;
    uint32_t status_flags       = 0;
    uint32_t reserved           = 0;
    VGDS_OBJECT *drmObject     = NULL;
    VGC_DRM_STATUS vgc_status   = VGC_DRM_STATUS_FAIL;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_GetDRMAStatus","Entry"));

    do
    {
        /* Validate input parameter */
        if(NULL == drma_status)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDRMAStatus",
                    "drma_status is NULL!!!"));

            status = GCA_INVALID_PARAMETERS;
            break;
        }
        /* Get the maintenanace object */
        drmObject = VGDRM_GetObject(VGDS_OBJECT_TYPE_MAINTENANCE);
        if(NULL == drmObject)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDRMAStatus",
                    "Maintenance object is NULL!!!"));
            break;
        }
        /* Check if the maintenace object handle is created */
        if(VGC_DRM_INVALID_OBJECT_HANDLE == drmObject->handle)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDRMAStatus",
                    "Maintenance drmObject->handle is VGC_DRM_INVALID_OBJECT_HANDLE!!!"));
            break;
        }
        /* Get the status_flag of the object from DRMA */
        vgc_status = VGC_DRM_Maintenance_GetStatus(drmObject->handle,
                                                    &status_flags,
                                                    &reserved);
        if(VGC_DRM_STATUS_OK != vgc_status)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDRMAStatus",
                    "VGC_DRM_Maintenance_GetStatus failed!!! vgc_status = 0x%X", vgc_status));
            break;
        }
        /* Convert the status_flag to appropriate app status */
        *drma_status = VGDRM_Support_ConvertDRMMaintenanceStatusToAPPStatus(status_flags);
        status = GCA_OK;
    }while(0);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_GetDRMAStatus","Exit"));
    return status;
}


/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_GetDomainId
 *  Description      : Fetches domain id
 *
 *  Parameters     : [OUT]: app_domain_id - NULL terminated ASCII string of length app_domain_id_len bytes
 *                        [IN,OUT]: app_domain_id_len
 *  Changes         : none
 *  Returns          : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS VGDRM_Support_GetDomainId(UBYTE *app_domain_id, USHORT *app_domain_id_len)
{
    GCA_STATUS status                   = GCA_ACTION_FAILED;
    VGC_DRM_STATUS vgc_status           = VGC_DRM_STATUS_FAIL;
    VGDS_OBJECT *drmObject             = NULL;
    UBYTE vgc_domain_id[VGC_DRM_ID_LEN] = {0};

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_GetDomainId","Entry"));

    do
    {
        /* Validate inputs */
        if((NULL == app_domain_id) || (NULL == app_domain_id_len))
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDomainId",
                   "Invalid inputs app_domain_id is %s, app_domain_id_len is %s",
                   ((NULL==app_domain_id)?"NULL!!!":"OK"),
                   ((NULL==app_domain_id_len)?"NULL!!!":"OK")));

            status = GCA_INVALID_PARAMETERS;
            break;
        }

        /* Check app_domain_id_len is equal to VGDRM_DOMAIN_ID_LENGTH */
        if((VGDRM_DOMAIN_ID_LENGTH != *app_domain_id_len))
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDomainId",
                   "Invalid input *app_domain_id_len=%d", *app_domain_id_len));

            status = GCA_INVALID_PARAMETERS;
            break;
        }

        /* Converting drma Domain id to Hex-nibble string requires 2(NIBBLES_IN_BYTE) times the memory of
                 VGC_DRM_ID_LEN plus 1 byte for null termination. This is assumed to be of total length VGDRM_DOMAIN_ID_LENGTH.
                 So check for it before proceeding. This check is done because, if in future drma increases the value of
                 VGC_DRM_ID_LEN, system should not crash; instead gracefully handle it by returning error to the caller */

        *app_domain_id_len = VGC_DRM_ID_LEN * NIBBLES_IN_BYTE;

        if(VGDRM_DOMAIN_ID_LENGTH <= (*app_domain_id_len))
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDomainId",
                    "Insufficient memory.VGDRM_DOMAIN_ID_LENGTH=%d <= (VGC_DRM_ID_LEN*NIBBLES_IN_BYTE)=%d!!!",
                    VGDRM_DOMAIN_ID_LENGTH, (VGC_DRM_ID_LEN * NIBBLES_IN_BYTE)));
            break;
        }

        /* Check drma status */
        if(TRUE != VGDRM_Support_IsDRMAStatusActive())
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDomainId",
                    "DRMA status not active!!!"));
            break;
        }

        /* Get the maintenanace object */
        drmObject = VGDRM_GetObject(VGDS_OBJECT_TYPE_MAINTENANCE);
        if(NULL == drmObject)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDomainId",
                    "Maintenance object is NULL!!!"));
            break;
        }

        /* Check if the maintenace object handle is created */
        if(VGC_DRM_INVALID_OBJECT_HANDLE == drmObject->handle)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDomainId",
                    "Maintenance drmObject->handle is VGC_DRM_INVALID_OBJECT_HANDLE!!!"));
            break;
        }

        /* Get domain id */
        vgc_status = VGC_DRM_Maintenance_GetDomainId(drmObject->handle, vgc_domain_id);
        if(VGC_DRM_STATUS_OK != vgc_status)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDomainId",
                    "VGC_DRM_Maintenance_GetDomainId failed!!! vgc_status = 0x%X",
                    vgc_status));
            break;
        }

        /* Convert Hex Bytes to Nibble Characters. app_domain_id shall be NULL terminated string */
        memset((void*)app_domain_id, 0, (size_t)(*app_domain_id_len));

        CA_ConvertHexToAscii(app_domain_id, vgc_domain_id, VGC_DRM_ID_LEN);

        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_GetDomainId",
                "app_domain_id = %s", app_domain_id));

        status = GCA_OK;

    }while(0);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_GetDomainId",
            "Exit status=%d", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_GetDeviceId
 *  Description   : Fetches device id
 *
 *  Parameters    : [OUT]: app_device_id - NULL terminated ASCII string of length app_device_id_len bytes
 *                  [IN,OUT]: app_device_id_len
 *  Changes       : none
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS VGDRM_Support_GetDeviceId(UBYTE *app_device_id, USHORT *app_device_id_len)
{
    GCA_STATUS status                   = GCA_ACTION_FAILED;
    VGC_DRM_STATUS vgc_status           = VGC_DRM_STATUS_FAIL;
    VGDS_OBJECT *drmObject             = NULL;
    UBYTE vgc_device_id[VGC_DRM_ID_LEN] = {0};

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_GetDeviceId","Entry"));

    do
    {
        /* Validate inputs */
        if((NULL == app_device_id) || (NULL == app_device_id_len))
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDeviceId",
                   "Invalid inputs app_device_id is %s, app_device_id_len is %s",
                   ((NULL==app_device_id)?"NULL!!!":"OK"),
                   ((NULL==app_device_id_len)?"NULL!!!":"OK")));

            status = GCA_INVALID_PARAMETERS;
            break;
        }

        /* Check app_device_id_len is equal to VGDRM_DEVICE_ID_LENGTH */
        if((VGDRM_DEVICE_ID_LENGTH != *app_device_id_len))
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDeviceId",
                   "Invalid input *app_device_id_len=%d", *app_device_id_len));

            status = GCA_INVALID_PARAMETERS;
            break;
        }

        /* Converting drma Device id to Hex-nibble string requires 2(NIBBLES_IN_BYTE) times the memory of
           VGC_DRM_ID_LEN plus 1 byte for null termination. This is assumed to be of total length VGDRM_DEVICE_ID_LENGTH.
           So check for it before proceeding. This check is done because, if in future drma increases the value of
           VGC_DRM_ID_LEN, system should not crash; instead gracefully handle it by returning error to the caller */

        *app_device_id_len = VGC_DRM_ID_LEN * NIBBLES_IN_BYTE;

        if(VGDRM_DEVICE_ID_LENGTH <= (*app_device_id_len))
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDeviceId",
                    "Insufficient memory.VGDRM_DEVICE_ID_LENGTH=%d <= (VGC_DRM_ID_LEN*NIBBLES_IN_BYTE)=%d!!!",
                    VGDRM_DEVICE_ID_LENGTH, (VGC_DRM_ID_LEN * NIBBLES_IN_BYTE)));
            break;
        }

        /* Check drma status */
        if(TRUE != VGDRM_Support_IsDRMAStatusActive())
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDeviceId",
                    "DRMA status not active!!!"));
            break;
        }

        /* Get the maintenanace object */
        drmObject = VGDRM_GetObject(VGDS_OBJECT_TYPE_MAINTENANCE);
        if(NULL == drmObject)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDeviceId",
                    "Maintenance object is NULL!!!"));
            break;
        }

        /* Check if the maintenace object handle is created */
        if(VGC_DRM_INVALID_OBJECT_HANDLE == drmObject->handle)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDeviceId",
                    "Maintenance drmObject->handle is VGC_DRM_INVALID_OBJECT_HANDLE!!!"));
            break;
        }

        /* Get device id */
        vgc_status = VGC_DRM_Maintenance_GetDeviceId(drmObject->handle, vgc_device_id);
        if(VGC_DRM_STATUS_OK != vgc_status)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDeviceId",
                    "VGC_DRM_Maintenance_GetDomainId failed!!! vgc_status = 0x%X",
                    vgc_status));
            break;
        }

        /* Convert Hex Bytes to Nibble Characters. app_device_id shall be NULL terminated string */
        memset((void*)app_device_id, 0, (size_t)(*app_device_id_len));

        CA_ConvertHexToAscii(app_device_id, vgc_device_id, VGC_DRM_ID_LEN);

        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_GetDeviceId",
                "app_device_id = %s", app_device_id));

        status = GCA_OK;

    }while(0);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_GetDeviceId",
            "Exit status=%d", status));
    return status;
}

#ifdef ENABLE_PROXIMITY_SUPPORT
/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_GetDomainDeviceListLen
 *  Description   : Fetches domain device list length
 *
 *  Parameters    : [IN]: device_type - type of device i.e. could be CA_VGDRM_DEVICE_TYPE_STB,
 *                                       CA_VGDRM_DEVICE_TYPE_MOBILE_PHONE etc. Refer
 *                                       CA_VGDRM_DEVICE_TYPE enumerations.
 *                  [OUT]: device_list_len - Number of devices of the required type
 *                                           in the domain list.
 *  Changes       : none
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS VGDRM_Support_GetDomainDeviceListLen(CA_VGDRM_DEVICE_TYPE device_type,
    ULONG *device_list_len)
{
    GCA_STATUS status                   = GCA_ACTION_FAILED;
    VGC_DRM_STATUS vgc_status           = VGC_DRM_STATUS_FAIL;
    VGDS_OBJECT *drmObject             = NULL;
    uint32_t device_category = 0;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_GetDomainDeviceListLen","Entry"));

    do
    {
        /* Validate inputs */
        if ((NULL == device_list_len) || (device_type < CA_VGDRM_DEVICE_TYPE_STB) ||
            (device_type > CA_VGDRM_DEVICE_TYPE_ALL))
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDomainDeviceListLen",
                   "Invalid inputs device_list_len is %s device_type is %d",
                   ((NULL==device_list_len)?"NULL!!!":"OK"), device_type));

            status = GCA_INVALID_PARAMETERS;
            break;
        }

        /* Check drma status */
        if(TRUE != VGDRM_Support_IsDRMAStatusActive())
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDomainDeviceListLen",
                    "DRMA status not active!!!"));
            break;
        }

        /* Get the maintenanace object */
        drmObject = VGDRM_GetObject(VGDS_OBJECT_TYPE_MAINTENANCE);
        if(NULL == drmObject)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDomainDeviceListLen",
                    "Maintenance object is NULL!!!"));
            break;
        }

        /* Check if the maintenace object handle is created */
        if(VGC_DRM_INVALID_OBJECT_HANDLE == drmObject->handle)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDomainDeviceListLen",
                    "Maintenance drmObject->handle is VGC_DRM_INVALID_OBJECT_HANDLE!!!"));
            break;
        }

        /* Convert the App Device Type to VGC DRM Device Category. */
        device_category = VGDRM_Support_ConvertAppDeviceTypeToDRMDeviceCategory(device_type);

        /* Get domain device list length. */
        vgc_status = VGC_DRM_Maintenance_GetDomainDeviceListLen(drmObject->handle, device_category,
            (uint32_t *)device_list_len);
        if(VGC_DRM_STATUS_OK != vgc_status)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDomainDeviceListLen",
                    "VGC_DRM_Maintenance_GetDomainDeviceListLen failed!!! vgc_status = 0x%X",
                    vgc_status));
            break;
        }

        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_GetDomainDeviceListLen",
                "device_list_len=%d", *device_list_len));

        status = GCA_OK;
    }while(0);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_GetDomainDeviceListLen",
            "Exit status=%d", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_GetDomainDeviceList
 *  Description   : Fetches domain device list.
 *
 *  Parameters    : [IN]: device_type - type of device i.e. could be CA_VGDRM_DEVICE_TYPE_STB,
 *                                       CA_VGDRM_DEVICE_TYPE_MOBILE_PHONE etc. Refer
 *                                       CA_VGDRM_DEVICE_TYPE enumerations.
 *                  [IN/OUT]: device_list_len - Actual number of devices in the device
 *                                              list array. Must be less or equal to the input.
 *                  [OUT]: device_id_list - Array of device IDs allocated by the caller
 *                                          and contain list of all device of the required type up to
 *                                          'device_list_len'.
 *  Changes       : none
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS VGDRM_Support_GetDomainDeviceList(CA_VGDRM_DEVICE_TYPE device_type,
    ULONG *device_list_len, VGDRM_DEVICE_ID *device_id_list)
{
    GCA_STATUS status                   = GCA_ACTION_FAILED;
    VGC_DRM_STATUS vgc_status           = VGC_DRM_STATUS_FAIL;
    VGDS_OBJECT *drmObject             = NULL;
    VGC_DRM_DEVICE_ID *vgc_device_id_list = NULL;
    USHORT count = 0;
    HANDLE mem_tag_device_list = NULL;
    uint32_t device_category = 0;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_GetDomainDeviceList","Entry"));

    do
    {
        /* Validate inputs */
        if ((NULL == device_list_len) || (NULL == device_id_list) || (device_type < CA_VGDRM_DEVICE_TYPE_STB) ||
            (device_type > CA_VGDRM_DEVICE_TYPE_ALL))
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDomainDeviceList",
                   "Invalid inputs device_list_len is %s device_id_list is %s device_type is %d",
                   ((NULL==device_list_len)?"NULL!!!":"OK"),
                   ((NULL == device_id_list) ? "NULL!!!" : "OK"), device_type));

            status = GCA_INVALID_PARAMETERS;
            break;
        }

        /* validate the input list size. */
        if (0 == *device_list_len)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDomainDeviceList",
                "List length is 0"));
            status = GCA_INVALID_PARAMETERS;
            break;
        }

        /* Check drma status */
        if(TRUE != VGDRM_Support_IsDRMAStatusActive())
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDomainDeviceList",
                    "DRMA status not active!!!"));
            break;
        }

        /* Get the maintenanace object */
        drmObject = VGDRM_GetObject(VGDS_OBJECT_TYPE_MAINTENANCE);
        if(NULL == drmObject)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDomainDeviceList",
                    "Maintenance object is NULL!!!"));
            break;
        }

        /* Check if the maintenace object handle is created */
        if(VGC_DRM_INVALID_OBJECT_HANDLE == drmObject->handle)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDomainDeviceList",
                    "Maintenance drmObject->handle is VGC_DRM_INVALID_OBJECT_HANDLE!!!"));
            break;
        }

        /* Allocate memory. */
        mem_tag_device_list = CORE_MAlloc(sizeof(VGC_DRM_DEVICE_ID) * (*device_list_len));
        if (NULL == mem_tag_device_list)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDomainDeviceList",
                   "CORE_MAlloc failed!!!"));
            break;
        }

        /* Lock the allocated memory. */
        vgc_device_id_list = (VGC_DRM_DEVICE_ID *)CORE_MLock((const HANDLE)mem_tag_device_list);
        if (NULL != vgc_device_id_list)
        {
            /* Convert the App Device Type to VGC DRM Device Category. */
            device_category = VGDRM_Support_ConvertAppDeviceTypeToDRMDeviceCategory(device_type);

            /* Get domain device list. */
            vgc_status = VGC_DRM_Maintenance_GetDomainDeviceList(drmObject->handle, device_category,
                (uint32_t *)device_list_len, vgc_device_id_list);
            if (VGC_DRM_STATUS_OK != vgc_status)
            {
                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDomainDeviceList",
                        "VGC_DRM_Maintenance_GetDomainDeviceList failed!!! vgc_status = 0x%X",
                        vgc_status));
            }
            else
            {
                /* Convert Hex Bytes to Nibble Characters. device_id_list shall be NULL terminated string */
                memset((void*)device_id_list, 0, (size_t)((*device_list_len) * sizeof(VGDRM_DEVICE_ID)));

                for (count = 0; count < *device_list_len; count++)
                {
                    CA_ConvertHexToAscii(device_id_list[count], vgc_device_id_list[count], VGC_DRM_ID_LEN);
                    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_GetDomainDeviceList",
                            "device_id_list[%d] = %s", count, device_id_list[count]));
                }

                status = GCA_OK;
            }

            CORE_MUnlock((const HANDLE)mem_tag_device_list);
            vgc_device_id_list = NULL;
        }
        else
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetDomainDeviceList",
                   "CORE_MLock failed!!!"));
        }

        CORE_MFree((const HANDLE)mem_tag_device_list);
        mem_tag_device_list = NULL;
    }while(0);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_GetDomainDeviceList",
            "Exit status=%d", status));
    return status;
}
#endif /* ENABLE_PROXIMITY_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_IsDRMAStatusActive
 *  Description      : Checks whether drma status is active or not
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN VGDRM_Support_IsDRMAStatusActive(void)
{
    BOOLEAN status              = FALSE;
    VGDS_OBJECT *object        = NULL;
    ULONG reserved              = 0;
    ULONG status_flags          = 0;
    VGC_DRM_STATUS vgc_status   = VGC_DRM_STATUS_FAIL;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_IsDRMAStatusActive","Entry"));

    /* Fetch the maintenance object */
    object = VGDRM_GetObject(VGDS_OBJECT_TYPE_MAINTENANCE);

    if(NULL != object)
    {
        /* Fetch the latest DRMA maintenance object status */
        vgc_status = VGC_DRM_Maintenance_GetStatus(object->handle,
                                            (uint32_t *)&status_flags,
                                            (uint32_t *)&reserved);

        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_IsDRMAStatusActive",
            "vgc_status=%p status_flags=%p", vgc_status, status_flags));

        /* Set status to true, iff status_flags is OK or ACTIVATED */
        if((VGC_DRM_MAINTENANCE_STATUS_FLAGS_OK & status_flags) ||
           (VGC_DRM_MAINTENANCE_STATUS_FLAGS_ACTIVATED & status_flags))
        {
            status = TRUE;
        }
        else
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_IsDRMAStatusActive",
                "status_flags is neither VGC_DRM_MAINTENANCE_STATUS_FLAGS_OK nor VGC_DRM_MAINTENANCE_STATUS_FLAGS_ACTIVATED"));
        }
    }
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_IsDRMAStatusActive","status=%d",status));

    vgc_status = vgc_status;
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_ConvertAppDeviceTypeToDRMDeviceCategory
 *  Description   : Converts App Device Type to VGC DRM Device Category
 *
 *  Parameters    : [IN] device_type
 *  Changes       : none
 *  Returns       : VGC_DRM_DEVICE_CATEGORY
 *
 ******************************************************************************/
static VGC_DRM_DEVICE_CATEGORY VGDRM_Support_ConvertAppDeviceTypeToDRMDeviceCategory(
    CA_VGDRM_DEVICE_TYPE device_type)
{
    VGC_DRM_DEVICE_CATEGORY device_category = 0;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_ConvertAppDeviceTypeToDRMDeviceCategory",
            "App Device type = %d", device_type));

    switch (device_type)
    {
        case CA_VGDRM_DEVICE_TYPE_STB:
            device_category = VGC_DRM_DEVICE_CATEGORY_STB;
            break;
        case CA_VGDRM_DEVICE_TYPE_MOBILE_PHONE:
            device_category = VGC_DRM_DEVICE_CATEGORY_MOBILE_PHONE;
            break;
        case CA_VGDRM_DEVICE_TYPE_MOBILE_TABLET:
            device_category = VGC_DRM_DEVICE_CATEGORY_MOBILE_TABLET;
            break;
        case CA_VGDRM_DEVICE_TYPE_PC:
            device_category = VGC_DRM_DEVICE_CATEGORY_PC;
            break;
        case CA_VGDRM_DEVICE_TYPE_NON_CISCO_DRM:
            device_category = VGC_DRM_DEVICE_CATEGORY_NON_VGDRM_DRM;
            break;
        case CA_VGDRM_DEVICE_TYPE_ALL:
            device_category = VGC_DRM_DEVICE_CATEGORY_ALL;
            break;
        case CA_VGDRM_DEVICE_TYPE_NONE:
        default:
            break;
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_ConvertAppDeviceTypeToDRMDeviceCategory",
            "VGC DRM Devie category = %d", device_category));
    return device_category;
}

#if (!(defined VG_SESSION_SUPPORT) && (defined ENABLE_DRMSAC_SUPPORT))
/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_Initialize
 *  Description   : Initialize the VG DRM Library
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : void
 *
 ******************************************************************************/
void VGDRM_Support_Initialize(void)
{
    VGDRM_STATUS ret_status = VGDRM_STATUS_NOT_OK;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_Initialize",
                    "-->Entry"));

    ret_status = VGDRM_RunLevelRequest(VG_INIT_STAGE, 0 /* Nothing to specify as handle*/,
        VGDRM_Support_InitCallback);

    if (ret_status != VGDRM_STATUS_OK)
    {
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_Initialize",
                        "VGDRM_Support_Initialize Request Failed"));
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_Initialize",
                    "status = 0x%x", ret_status));
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_Terminate
 *  Description   : Shutdown the VG DRM Library
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : void
 *
 ******************************************************************************/
void VGDRM_Support_Terminate(void)
{
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_Terminate", "Entry"));

    VGDRM_Support_DestroyAllObjects();

    /* Shut Down the VG DRM Library */
    VGDRM_Support_Shutdown();

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_Terminate",
                    "<--Exit"));
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_ActionHandleInitState
 *  Description   : This function Handles all the VG DRM Initialization states.
 *
 *  Parameters    : void *payload
 *  Changes       : none
 *  Returns       : void
 *
 ******************************************************************************/
void VGDRM_Support_ActionHandleInitState(void *payload)
{
    CA_PL_VG_DRM_STATUS *pld = (CA_PL_VG_DRM_STATUS *) payload;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_ActionHandleInitState",
                    "-->Entry, payload: [0x%X]", payload));
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_ActionHandleInitState",
                "Init Stage %d, Returned Status %d", pld->vgdrm_runlevel, pld->vgdrm_status));

    switch(pld->vgdrm_runlevel)
    {
        case VG_INIT_STAGE:
            if (pld->vgdrm_status == VG_STAGE_COMPLETED)
            {
                /* INIT_STAGE Succesfully Completed. We can move to ACTIVE_STAGE now */
                VGDRM_Support_Activate();
            }
            break;

        case VG_ACTIVE_STAGE:
            if (pld->vgdrm_status == VG_STAGE_COMPLETED)
            {
                /* ACTIVE_STAGE Succesfully Completed. */
                /* By Now, VG DRM is completely initialized */
#ifdef POWER_MGR_SUPPORT
                VGDRM_Support_RegisterCbWithPowerMgr();
#endif  /* POWER_MGR_SUPPORT */

                /* Now since VGDRM is completly intialised, Initialise the VGDRM
                   Support Module in CASM */
                VGDRM_InitDrmSupport();
            }
            break;

        default:
            break;
    }
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_ActionHandleInitState",
                    "<--Exit"));
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_ActionHandleTermState
 *  Description   : This function Handles all the VG DRM Termination states.
 *
 *  Parameters    : payload
 *  Changes       : none
 *  Returns       : void
 *
 ******************************************************************************/
void VGDRM_Support_ActionHandleTermState(void *payload)
{
    CA_PL_VG_DRM_STATUS *pld = (CA_PL_VG_DRM_STATUS *) payload;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_ActionHandleTermState",
        "Init Stage %d, Returned Status %d", pld->vgdrm_runlevel, pld->vgdrm_status));

    switch(pld->vgdrm_runlevel)
    {
        case VG_SHUTDOWN_STAGE:
            if (pld->vgdrm_status == VG_STAGE_COMPLETED)
            {
                /* SHUTDOWN_STAGE Succesfully Completed. */
                CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_ActionHandleTermState",
                    "VG_SHUTDOWN_STAGE completed successfully"));
            }
            else
            {
                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ActionHandleTermState",
                    "VG_SHUTDOWN_STAGE FAILED!!!!"));
            }
            break;

        default:
            break;
    }
}
#endif /* (!(defined VG_SESSION_SUPPORT) && (defined ENABLE_DRMSAC_SUPPORT)) */

#ifdef ENABLE_MS_SMOOTH_STREAMING
/*******************************************************************************
 *
 *  Function Name : VGDRM_SetCustomData
 *  Description   : Wrapper function of for setting Play Ready Custom Data with DRM
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns           : none
 *
 ******************************************************************************/

  USHORT VGDRM_Support_SetCustomData (const UBYTE *custom_data, ULONG size)
 {
     USHORT status = OK;
 
     if(VGC_DRM_STATUS_OK != VGC_DRM_Maintenance_SetPRBaseCustomData(VGC_DRM_INVALID_OBJECT_HANDLE, custom_data, size))
     {
         CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_SetCustomData","VGC_DRM_Maintenance_SetPRBaseCustomData Failed"));
         status=NOT_OK;
     }
     
    return status;
 
 }

 /*******************************************************************************
  *
  *  Function Name : PAL_FS_GetPartitionPath
  *  Description   : DRM interface gives the partion path for storing the certificate chain
  *
  *  Parameters 	: [IN] Partition Name, - Pointer to an ASCIIZ string that is the name of the partition. For VGDRM, this will be “DRM_DATA” 
  * 				  [OUT] Partition_Path  - Pointer to a buffer for the ASCIIZ string that is the root path for files in the partition
				  [IN ] path_size - The size of the callers buffer for the path output parameter
  *  Changes		 : none
  *  Returns		   : none
  *
  ******************************************************************************/
 
 int PAL_FS_GetPartitionPath(const char *partition_name, char *path, size_t path_size)
 {
    int status = PAL_STATUS_OK;
    USHORT partition_path_length = strlen(PLAYREADY_FLASH_PARTITION_PATH) +1;

    /*The path size should be greater the partition path string length  */
    if((path_size < partition_path_length) || !(partition_name != NULL  && path != NULL )) 
    {
         status = PAL_STATUS_FAIL;
         CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "PAL_FS_GetPartitionPath","PAL_FS_GetPartitionPath Failed"));
    }
       
    if( status == PAL_STATUS_OK )
    {

         strcpy(path, PLAYREADY_FLASH_PARTITION_PATH);       
    }

    return status;
 }
#endif /* ENABLE_MS_SMOOTH_STREAMING  */

#ifdef ENABLE_IP_CLIENT_ONEWAY
void VGDRM_SetServerURLAttributes (unsigned char *gw_ip_address)
{
    VGC_CFG_STATUS status = 0;
    status = VGC_CFG_SetServerURLAttributes(VGC_VGCOMM_URL_TYPE,
                                              gw_ip_address,
                                              49157,
                                              NULL );
     CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_SetServerURLAttributes",
                    "status: %x  ip: %s VGC_VGCOMM_URL_TYPE:0x%x",status,gw_ip_address,VGC_VGCOMM_URL_TYPE));
}
#endif /*ENABLE_IP_CLIENT_ONEWAY*/
