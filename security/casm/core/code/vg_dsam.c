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
*  Task/Module Name    :    SAC Initialisation and Configuration using DSAM
*  File Name                  :    vg_dsam.c
*  Author                      :    Raviraj Bhat
*  Originated                 :
*
*  Description                :    This file contains the VGDRM Support (VGDS) functions using DSAM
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
#include <unistd.h>
#include "type.h"

/* API includes */
#include "apicagen.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"
#include "_n3t008.h"
#include "netutils.h"
#include "vgc_drm.h"
#include "vgc_dsam.h"

/* Intramodule includes */
#include "ca_core.h"
#include "vg_common.h"
#include "sac_support.h"
#include "vg_dsam.h"
#include "casm_ev.h"
#include "vg_util.h"
#include "vg_drm.h"
#ifdef ENABLE_PROXIMITY_SUPPORT
#include "capxm.h"
#endif
/*VWS NWM Includes*/
#ifdef ALIGN_WITH_OVP
#include "nwm.h"
#endif /*ALIGN_WITH_OVP*/
#ifdef ENABLE_SUPPORT_CDM_v15
#include "vg_drm_hardening.h"
#endif

static DRM_SERVICE_STATUS_INFO f_drm_service_status;
static DRM_SERVICE_STATUS_CLIENT_INFO f_drm_service_client[MAX_DRM_SERVICE_STATUS_CLIENT_LIMIT];

/*static variables*/
static ACTIVATION_SAC_STATUS  f_activation_sac_status;
static DSAM_OBJECT            f_dsam_object_info;

extern void VGDRM_Support_CacheSACErrorCode(VGDRM_SAC_STATUS sac_error);
extern SAC_STATUS VGDRM_Support_ConvertSACStatusToCoreStatus(VGDRM_SAC_STATUS sac_status);
extern VGDRM_SAC_STATUS VGDRM_Support_ConvertDRMSessionStatusToAPPStatus(ULONG status_flags);
extern STATUS VGDRM_Support_DSAM_SetConnectionProperties(void);

/*Function definitions*/
void VGDRM_Support_GetActivationObjectHandle(uint32_t *handle);
static void VGDRM_Support_CacheActivationObjectHandle(uint32_t handle);
static void VGDRM_Support_GetActivationSACStatus(uint32_t *sac_error);
static void VGDRM_Support_CacheActivationSACStatus(uint32_t sac_status, uint32_t sac_error, uint32_t sac_extended_error);
static STATUS VGDRM_Support_RegisterActivationObjectCB(uint32_t obj_handle);
static void VGDRM_Support_ActivationObjectCB(uint32_t obj_handle, uint32_t notify_type, ULONG cookie);
static STATUS VGDRM_Support_CreateActivationObject(uint32_t *obj_handle);
static STATUS VGDRM_Support_HandleActivationStatusUpdate(uint32_t object_handle);
static void VGDRM_Support_ProcessSACStatus(void);
static void VGDRM_UpdateLastKnownTime (void);
static STATUS VGDRM_Support_HandleSACStatusUpdate(uint32_t object_handle);
static STATUS VGDRM_Support_HandleServicesStatusUpdate(uint32_t object_handle);
static void VGDRM_Support_PerformActivation(void);
static void VGDRM_Support_PerformDeactivation(void);
static void VGDRM_Support_PerformDSAMOperation(CA_DSAM_OPERATION_TYPE dsam_operation);
static void VGDRM_Support_UpdateDSAMOperationState(CA_DSAM_OPERATION_TYPE operation_state);
static void VGDRM_Support_GetDSAMOperationState(CA_DSAM_OPERATION_TYPE *p_operation_state);
static VGDRM_DRMA_STATUS VGDRM_Support_ConvertDSAMActivationStatusToAppStatus(uint32_t activation_status);

/*ULive01929774*/
static void VGDRM_Support_DRMServiceStatusNotifyHdlr(uint32_t drm_update);
static void VGDRM_Support_UpdateDRMServicesStatus(uint32_t active_services);
static void VGDRM_Support_UpdateDRMActivationStatus(uint32_t drma_status, uint32_t activation_type);
static void VGDRM_Support_DRMServiceStatusClientUpdateHdlr(DRM_SERVICE_STATUS_CLIENT_INFO * p_client_info,uint32_t drm_update);
static BOOLEAN VGDRM_Support_IsDRMServicesStatusUpdateReqd(DRM_SERVICE_NOTIFY_TYPE * p_clnt_request, uint32_t drm_update);
static BOOLEAN VGDRM_Support_IsDRMSacStatusUpdateReqd(DRM_SERVICE_NOTIFY_TYPE * p_clnt_request, uint32_t drm_update);
static BOOLEAN VGDRM_Support_IsDRMActivationStausUpdateReqd(DRM_SERVICE_NOTIFY_TYPE * p_clnt_request, uint32_t drm_update);
static DRM_SERVICE_STATUS_CLIENT_INFO * VGDRM_Support_GetFreeDRMServiceStatusClientSlot(void);
static SAC_STATUS VGDRM_Support_GetSACErrorCodeFromDRMStatusFlag(uint32_t sac_error_flag);

#ifdef FEATURE_NETFLIX_PLAYREADY_DRM
static void VGDRM_Support_ProvisionNetflixDRMHardeningService(void);
#endif

#ifdef FEATURE_DASH_WIDEVINE_DRM
#define WIDEWINE_PROVISION_CERT "/mnt/flash/cert.bin"
/* On factory reset the service certificate file is deleted.
   Same path is configure in  avcu.cfg
   Incase there is change in path same needs to be
   changed in avcu.cfg
*/
#define SERVICE_CERTIFICATE_FILE_PATH   "/mnt/flash/ivp/service_cert.bin"

static void VGDRM_Support_ProvisionWidevineDRMHardeningService(void);
#endif
#define SECONDS_SINCE_1970_TO_1997 (0x32C9A900)

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_ResetActivationObjectInfo
 *  Description      : Initialises Activation object data structure to default values
 *
 *  Parameters     : none
 *  Changes         : f_dsam_object_info
 *  Returns          : none
 *
 ******************************************************************************/
void VGDRM_Support_ResetActivationObjectInfo()
{
    f_dsam_object_info.handle = VGC_DSAM_INVALID_OBJECT_HANDLE;

    VGDRM_Support_UpdateDSAMOperationState(CA_DSAM_OPERATION_TYPE_UNKNOWN);
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_GetActivationObjectHandle
 *  Description      : Gets the DSAM object handle
 *
 *  Parameters     : handle
 *  Changes         : handle
 *  Returns          : none
 *
 ******************************************************************************/
void VGDRM_Support_GetActivationObjectHandle(uint32_t *handle)
{
    *handle = f_dsam_object_info.handle;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_CheckActivationStatusUpdate
 *  Description      : Check the DSAM Activation status and Notify DRMA status to APP if it is missed
 *
 *  Parameters       : none
 *  Changes           :none
 *  Returns          : STATUS
 *
 ******************************************************************************/
VGDRM_DRMA_STATUS VGDRM_CheckActivationStatusUpdate(void)
{
    VGC_DSAM_STATUS dsam_status = VGC_DSAM_STATUS_FAIL;
    uint32_t activation_status = VGDRM_DRMA_STATUS_ERROR;
    PL_VGDRM_DRMA_STATUS pl_drma_activationstatus = {0};
    uint32_t reception_type = 0;
    SYSTEMTIME_TIMEDATE reception_timedate;
    uint32_t object_handle = VGC_DSAM_INVALID_OBJECT_HANDLE;
    VGDRM_DRMA_STATUS app_status = VGDRM_DRMA_STATUS_ERROR;

    /*Check the current activation status, if the status is already ACTIVE then ignore*/
    if(f_drm_service_status.activation.drma_status != VGC_DSAM_ACTIVATION_STATUS_ACTIVE)
    {
        VGDRM_Support_GetActivationObjectHandle(&object_handle);
        if(object_handle != VGC_DSAM_INVALID_OBJECT_HANDLE )
        {
            dsam_status = VGC_DSAM_Activation_GetStatus(object_handle, &activation_status);
            if(dsam_status != VGC_DSAM_STATUS_OK)
            {
                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_CheckActivationStatusUpdate",
                         "Getting Activation Status Failed, status = 0x%x", dsam_status));
            }
            else
            {
                if(activation_status == (uint32_t)VGC_DSAM_ACTIVATION_STATUS_ACTIVE)
                {
                    CASM_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "VGDRM_CheckActivationStatusUpdate",
                            "VGDRM Supports all functionalities specified in DSAM config file"));

                    /* Since Activation status is active, query the activation time and activation type info from DSAM */

                    dsam_status = VGC_DSAM_Activation_GetLastReceptionData(object_handle, &reception_timedate, &reception_type);

                    if(dsam_status != VGC_DSAM_STATUS_OK)
                    {
                        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_CheckActivationStatusUpdate",
                                "Fetching Activation Reception Info failed, status = 0x%x", dsam_status));
                    }

                    if(reception_type == (uint32_t)VGC_DSAM_ACTIVATION_TYPE_TWO_WAY)
                    {
                        CASM_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "VGDRM_CheckActivationStatusUpdate",
                                "VGDRM Library is activated via SAC with HeadEnd"));
                    }
                    else
                    {
                        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_CheckActivationStatusUpdate",
                                "VGDRM Library is not activated via SAC with HeadEnd, activation_type = 0x%x", reception_type));
                    }
                    app_status = VGDRM_DRMA_STATUS_ACTIVATED;
                }
                else
                {
                    app_status = VGDRM_DRMA_STATUS_NOT_ACTIVE;
                    CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_CheckActivationStatusUpdate",
                            "VGDRM is unable to support all the functionalities specified in the DSAM config file"));
                }
            }
        }
        else
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_CheckActivationStatusUpdate",
                    "Activation Object is VGC_DSAM_INVALID_OBJECT_HANDLE!!!"));
        }

        if(app_status == VGDRM_DRMA_STATUS_ACTIVATED)
        {
#ifdef ENABLE_PROXIMITY_SUPPORT
            CAPXM_ProcessActivationStatusUpdate();
#endif
            /* Form the notification payload */
            pl_drma_activationstatus.drma_status = app_status;

            /*Notify DRMA status to APP*/
            (void)CORE_PostApplicationEvent(EV_CA_CADRM_DRMA_STATUS_UPDATED,
                                                  &pl_drma_activationstatus,
                                                  sizeof(PL_VGDRM_DRMA_STATUS));
             VGDRM_Support_UpdateDRMActivationStatus(activation_status, reception_type);/*ULive01929774*/
        }
    }
    else
    {
        /*Already Activation notification is received */
        app_status = VGDRM_DRMA_STATUS_ACTIVATED;
        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_CheckActivationStatusUpdate",
                "VGDRM’s activation status is already active f_drm_service_status.activation.drma_status =0x%x",f_drm_service_status.activation.drma_status));
    }
    return app_status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_CacheActivationObjectHandle
 *  Description      : Caches the Activation object handle for further use
 *
 *  Parameters     : handle
 *  Changes         : f_dsam_object_info
 *  Returns          : none
 *
 ******************************************************************************/
static void VGDRM_Support_CacheActivationObjectHandle(uint32_t handle)
{
    f_dsam_object_info.handle = handle;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_GetActivationSACStatus
 *  Description      : Get the Activation Object SAC status
 *
 *  Parameters     : sac_error
 *  Changes         : sac_error
 *  Returns          : none
 *
 ******************************************************************************/
static void VGDRM_Support_GetActivationSACStatus(uint32_t *sac_error)
{
    *sac_error = f_activation_sac_status.sac_error;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_CacheActivationSACStatus
 *  Description      : caches the Activation Object SAC status
 *
 *  Parameters     : sac_status, sac_error, sac_extended_error
 *  Changes         : f_activation_sac_status
 *  Returns          : none
 *
 ******************************************************************************/
static void VGDRM_Support_CacheActivationSACStatus(uint32_t sac_status, uint32_t sac_error, uint32_t sac_extended_error)
{
    f_activation_sac_status.sac_status = sac_status;
    f_activation_sac_status.sac_error = sac_error;
    f_activation_sac_status.sac_extended_error = sac_extended_error;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_GetLastReceptionData
 *  Description      : If Activation status is active, return the activation time and activation type info from DSAM
 *
 *  Parameters     : type, timedate
 *  Changes         : none
 *  Returns          : none
 *
 ******************************************************************************/
STATUS VGDRM_Support_GetLastReceptionData(uint32_t *type, uint32_t *timedate)
{
    STATUS status = NOT_OK;
    VGC_DSAM_STATUS dsam_status = VGC_DSAM_STATUS_FAIL;
    uint32_t activation_status = VGDRM_DRMA_STATUS_ERROR;
    uint32_t reception_type = 0;
    SYSTEMTIME_TIMEDATE reception_timedate;
    uint32_t object_handle = VGC_DSAM_INVALID_OBJECT_HANDLE;

    VGDRM_Support_GetActivationObjectHandle(&object_handle);
    if(object_handle != VGC_DSAM_INVALID_OBJECT_HANDLE )
    {
        dsam_status = VGC_DSAM_Activation_GetStatus(object_handle, &activation_status);
        if(dsam_status != VGC_DSAM_STATUS_OK)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetLastReceptionData",
                     "Getting Activation Status Failed, status = 0x%x", dsam_status));
        }
        else
        {
            if(activation_status == (uint32_t)VGC_DSAM_ACTIVATION_STATUS_ACTIVE)
            {
                CASM_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "VGDRM_Support_VGDRM_Support_GetLastReceptionDataGetActivationStatus",
                        "VGDRM status is ACTIVE"));

                /* Since Activation status is active, query the activation time and activation type info from DSAM */

                dsam_status = VGC_DSAM_Activation_GetLastReceptionData(object_handle, &reception_timedate, &reception_type);

                if(dsam_status != VGC_DSAM_STATUS_OK)
                {
                    CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetLastReceptionData",
                            "Fetching Activation Reception Info failed, status = 0x%x", dsam_status));
                }
                else
                {
                    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_GetLastReceptionData",
                            "activation_type = 0x%x, reception_timedate = 0x%x", reception_type, reception_timedate));
                    *type = reception_type;
                    *timedate = (uint32_t)reception_timedate;
                    status = OK;
                }
            }
            else
            {
                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetLastReceptionData",
                        "VGDRM is not in ACTIVE state"));
            }
        }
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetActivationStatus",
                "Activation Object is VGC_DSAM_INVALID_OBJECT_HANDLE!!!"));
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_InitActivationObject
 *  Description      : Creates the DSAM Activation object and registers calback
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
void VGDRM_Support_InitActivationObject(void)
{
    STATUS status = OK;
    uint32_t object_handle = VGC_DSAM_INVALID_OBJECT_HANDLE;
    uint32_t activation_status = VGC_DSAM_ACTIVATION_STATUS_NOT_AVAILABLE;
#ifdef ENABLE_MEDIA_GATEWAY
    uint32_t cookie = 0;
#endif /* ENABLE_MEDIA_GATEWAY */

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_InitActivationObject","Entry"));

    do
    {
        status = VGDRM_Support_CreateActivationObject(&object_handle);

        if(status != OK)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_InitActivationObject",
                            "VGDRM_Support_CreateActivationObject failed"));

            /* Notify SAC status as DOWN to CORE */
            CORE_NotifySACStatus(SAC_STATUS_DOWN);
            break;
        }

        CASM_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "VGDRM_Support_InitActivationObject",
                        "Activation Object Created, handle = %#X", object_handle));

        VGDRM_Support_CacheActivationObjectHandle(object_handle);

        /* Set to Unknown operatin */
        VGDRM_Support_UpdateDSAMOperationState(CA_DSAM_OPERATION_TYPE_UNKNOWN);

        status = VGDRM_Support_RegisterActivationObjectCB(object_handle);

        if(status != OK)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_InitActivationObject",
                            "VGDRM_Support_RegisterActivationObjectCB failed"));
        }
#ifdef ENABLE_MEDIA_GATEWAY
        else
        {
            /* Get the DRM status */
            VGC_DSAM_Activation_GetStatus(object_handle,&activation_status);
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_InitActivationObject",
                                "VGC_DSAM_Activation_GetStatus returned 0x%X", activation_status));
            /* If the DRM is already active, Notify that it's already active */
            if(activation_status == VGC_DSAM_ACTIVATION_STATUS_ACTIVE)
            {
                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_InitActivationObject",
                                "Notify DRM is in Active state "));
                VGDRM_Support_ActivationObjectCB(object_handle, VGC_DSAM_ACTIVATION_NOTIFY_TYPE_ACTIVATION, cookie);
            }
        }
#endif /* ENABLE_MEDIA_GATEWAY */

#ifdef FEATURE_NETFLIX_PLAYREADY_DRM
    else
    {
        VGC_DSAM_Activation_GetStatus(object_handle,&activation_status);
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_InitActivationObject",
                            "VGC_DSAM_Activation_GetStatus returned 0x%X", activation_status));
        if(activation_status == VGC_DSAM_ACTIVATION_STATUS_ACTIVE)
        {
            VGDRM_Support_ProvisionNetflixDRMHardeningService();
        }
    }
#endif
#ifdef FEATURE_DASH_WIDEVINE_DRM
    else
    {
        VGC_DSAM_Activation_GetStatus(object_handle,&activation_status);
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_InitActivationObject",
                            "VGC_DSAM_Activation_GetStatus returned 0x%X", activation_status));
        if(activation_status == VGC_DSAM_ACTIVATION_STATUS_ACTIVE)
        {
            VGDRM_Support_ProvisionWidevineDRMHardeningService();
        }
    }
#endif
    }while(0);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_InitActivationObject","Exit"));

}


/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_UpdateDSAMOperationState
 *  Description      : Update the last DSAM operation executed.
 *
 *  Parameters     : [IN] operation_state: Last DSAM operation that was successfully executed
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
static void VGDRM_Support_UpdateDSAMOperationState(CA_DSAM_OPERATION_TYPE operation_state)
{
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_UpdateDSAMOperationState",
            "old DSAM state = %#X", f_dsam_object_info.current_operation_state));

    f_dsam_object_info.current_operation_state = operation_state;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_UpdateDSAMOperationState",
            "new DSAM state = %#X", f_dsam_object_info.current_operation_state));
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_GetDSAMOperationState
 *  Description      : Get the last DSAM operation executed.
 *
 *  Parameters     : [IN] operation_state: Last DSAM operation that was successfully executed
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
static void VGDRM_Support_GetDSAMOperationState(CA_DSAM_OPERATION_TYPE *p_operation_state)
{
    *p_operation_state = f_dsam_object_info.current_operation_state;
}


/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_RegisterActivationObjectCB
 *  Description      : Register callback for activation Object
 *
 *  Parameters     : obj_handle
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
static STATUS VGDRM_Support_RegisterActivationObjectCB(uint32_t obj_handle)
{
    VGC_DSAM_STATUS dsam_status = VGC_DSAM_STATUS_FAIL;
    STATUS status = OK;
    VGC_DSAM_Activation_NotifyStatus *pNotify = VGDRM_Support_ActivationObjectCB;
    uint32_t cookie = 0;

    dsam_status = VGC_DSAM_Activation_SetNotify(obj_handle, pNotify, cookie);
    if(dsam_status != VGC_DSAM_STATUS_OK)
    {
        status = NOT_OK;
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_RegisterActivationObjectCB",
                  "Activation Object CB Registration Failed, status = 0x%x", dsam_status));
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_ActivationObjectCB
 *  Description      : This callback is called by DSAM when there are updates to the Activation object
 *
 *  Parameters     : obj_handle, notify_type, cookie
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
static void VGDRM_Support_ActivationObjectCB(uint32_t obj_handle, uint32_t notify_type, ULONG cookie)
{
    CA_PL_DSAM_INFO pl_dsam_object;
    STATUS post_status = NOT_OK;

    pl_dsam_object.object_handle = obj_handle;
    pl_dsam_object.notify_type = notify_type;
    pl_dsam_object.cookie = cookie;

    CASM_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "VGDRM_Support_ActivationObjectCB",
              "CALLBACK called by DSAM"));

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_ActivationObjectCB",
            "obj_handle=0x%x notify_type=0x%x", obj_handle, notify_type));

    post_status = (STATUS)SendCasmEvent(CA_EV_VG_NOTIFY_DSAM_OBJECT, &pl_dsam_object, sizeof(CA_PL_DSAM_INFO));
    if(post_status != OK)
    {
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ActivationObjectCB",
                  "Activation Object Self Event Posting to CASM Failed, post_status=0x%x", post_status));
    }
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_CreateActivationObject
 *  Description      : Creates the DSAM Activation object and returns handle
 *
 *  Parameters     : obj_handle
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
static STATUS VGDRM_Support_CreateActivationObject(uint32_t *obj_handle)
{
    VGC_DSAM_STATUS dsam_status = VGC_DSAM_STATUS_FAIL;
    STATUS status = OK;

    dsam_status = VGC_DSAM_Activation_CreateObject(obj_handle);
    if(dsam_status != VGC_DSAM_STATUS_OK)
    {
        status = NOT_OK;
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_CreateActivationObject",
                 "Activation Object Creation Failed, status = 0x%x", dsam_status));
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_ProcessActivationObj
 *  Description      : Processes the Activation object
 *
 *  Parameters     : payload
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
void VGDRM_Support_ProcessActivationObj(void *payload)
{
    STATUS status = OK;
    CA_PL_DSAM_INFO *pld = (CA_PL_DSAM_INFO *)payload;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_ProcessActivationObj",
            "object_handle = 0x%x notify_type = 0x%x", pld->object_handle, pld->notify_type));

    /* Notification is for Activation object status */
    if (pld->notify_type & (uint32_t)VGC_DSAM_ACTIVATION_NOTIFY_TYPE_ACTIVATION)
    {
        status = VGDRM_Support_HandleActivationStatusUpdate(pld->object_handle);
    }

    /* Notification is for SAC status */
    if (pld->notify_type & (uint32_t)VGC_DSAM_ACTIVATION_NOTIFY_TYPE_SAC)
    {
        status = VGDRM_Support_HandleSACStatusUpdate(pld->object_handle);
    }

    /* Notification if for Activation Services update */
    if (pld->notify_type & (uint32_t)VGC_DSAM_ACTIVATION_NOTIFY_TYPE_SERVICES)
    {
        status = VGDRM_Support_HandleServicesStatusUpdate(pld->object_handle);
    }

    VGDRM_Support_DRMServiceStatusNotifyHdlr(pld->notify_type); /*ULive01929774*/

    status = status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_ActionDsamPerformOperation
 *  Description      : Processes the DSAM opearation request
 *
 *  Parameters     : payload
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
void VGDRM_Support_ActionDsamPerformOperation(void *payload)
{
    CA_PL_DSAM_OPERATION *pld = (CA_PL_DSAM_OPERATION *)payload;
    CA_DSAM_OPERATION_TYPE dsam_operation = CA_DSAM_OPERATION_TYPE_UNKNOWN;
    VGDRM_SAC_STATUS sac_error = VGDRM_SAC_STATUS_UNKNOWN_ERROR;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_ActionDsamPerformOperation",
            "Entry"));

    if(NULL != pld)
    {
        VGDRM_Support_GetDSAMOperationState(&dsam_operation);
        if (pld->dsam_operation != dsam_operation)
        {
            if (pld->dsam_operation == CA_DSAM_OPERATION_TYPE_ACTIVATE)
            {
                sac_error = VGDRM_SAC_STATUS_DOWN;
            }
            else if (pld->dsam_operation == CA_DSAM_OPERATION_TYPE_FULL_DEACTIVATE_AND_SUSPEND)
            {
                sac_error = VGDRM_SAC_STATUS_CHECK_ACTIVATION;
            }
            VGDRM_Support_CacheSACErrorCode(sac_error);
            VGDRM_Support_PerformDSAMOperation(pld->dsam_operation);
        }
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_ActionDsamPerformOperation",
            "Exit"));
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_PerformDSAMOperation
 *  Description      : Performs DSAM opearation
 *
 *  Parameters     : dsam_operation
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
static void VGDRM_Support_PerformDSAMOperation(CA_DSAM_OPERATION_TYPE dsam_operation)
{
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_PerformDSAMOperation",
            "dsam_operation_type = %#X", dsam_operation));

    switch(dsam_operation)
    {
        case CA_DSAM_OPERATION_TYPE_ACTIVATE:
        {
            VGDRM_Support_PerformActivation();
            break;
        }

        case CA_DSAM_OPERATION_TYPE_FULL_DEACTIVATE_AND_SUSPEND:
        {
            VGDRM_Support_PerformDeactivation();
            break;
        }

        default:
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_PerformDSAMOperation",
                      "Unknown operation or not supported!!!"));
            break;
        }
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_PerformDSAMOperation",
            "Exit"));
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_PerformOperation
 *  Description      : Does DSAM activation or deactivation
 *
 *  Parameters     : [IN]: dsam_operation
 *  Changes         : none
 *  Returns          : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS VGDRM_Support_PerformOperation(CA_DSAM_OPERATION_TYPE dsam_operation)
{
    GCA_STATUS gca_status = GCA_ACTION_FAILED;
    STATUS status = NOT_OK;
    CA_PL_DSAM_OPERATION payload = {0};

    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_PerformOperation",
            "dsam_operation = %#X", dsam_operation));

    if((dsam_operation > CA_DSAM_OPERATION_TYPE_UNKNOWN) &&
        (dsam_operation < CA_DSAM_OPERATION_TYPE_MAX))
    {
        payload.dsam_operation = dsam_operation;

        /* Post an event to perform dsam operation */
        status = (STATUS)SendCasmEvent(CA_EV_DSAM_PERFORM_OPERATION,
                                       &payload,
                                       sizeof(CA_PL_DSAM_OPERATION));
        if(OK == status)
        {
            gca_status = GCA_OK;
        }
    }
    SAC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_PerformOperation",
            "gca_status = %d", gca_status));

    return gca_status;
}


/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_PerformActivation
 *  Description      : Perform DSAM activation
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
static void VGDRM_Support_PerformActivation(void)
{
    VGC_DRM_HANDLE activation_obj = VGC_DSAM_INVALID_OBJECT_HANDLE;
    VGC_DSAM_STATUS vgc_dsam_status = VGC_DSAM_STATUS_FAIL;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_PerformActivation","Entry"));

    VGDRM_Support_GetActivationObjectHandle(&activation_obj);

    if(VGC_DSAM_INVALID_OBJECT_HANDLE == activation_obj)
    {
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_PerformActivation",
                  "activation_obj is NOT CREATED!!!"));

        /* Create Activation object, cache it and register callback with DSAM */
        VGDRM_Support_InitActivationObject();

        /* Get activation object from the cache */
        VGDRM_Support_GetActivationObjectHandle(&activation_obj);
    }

    if(VGC_DSAM_INVALID_OBJECT_HANDLE != activation_obj)
    {
        /* If activation_obj is VALID, Perform ACTIVATE operation*/
        vgc_dsam_status = VGC_DSAM_Activation_PerformOperation(activation_obj,
                                                    VGC_DSAM_OPERATION_TYPE_ACTIVATE);
        if(VGC_DSAM_STATUS_OK != vgc_dsam_status)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_PerformActivation",
                      "VGC_DSAM_Activation_PerformOperation failed!!! vgc_dsam_status=%#X!!!",
                      vgc_dsam_status));
        }
        else
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_PerformActivation",
                    "VGC_DSAM_Activation_PerformOperation SUCCESS"));

            /* Update DSAM operation state */
            VGDRM_Support_UpdateDSAMOperationState(CA_DSAM_OPERATION_TYPE_ACTIVATE);

            /* Set the connection properties if SGW details are already available in CASM's cache */
            if(VGDRM_Support_IsSecureGatewayURIAvailable())
            {
                VGDRM_Support_DSAM_SetConnectionProperties();
            }
        }
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_PerformActivation",
                  "activation_obj is invalid!!!"));
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_PerformActivation","Exit"));
}


/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_PerformDeactivation
 *  Description      : Perform DSAM deactivation
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
static void VGDRM_Support_PerformDeactivation(void)
{
    VGC_DRM_HANDLE activation_obj = VGC_INVALID_OBJECT_HANDLE;
    VGC_DSAM_STATUS vgc_dsam_status = VGC_DSAM_STATUS_FAIL;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_PerformDeactivation","Entry"));

    VGDRM_Support_GetActivationObjectHandle(&activation_obj);

    if(VGC_DSAM_INVALID_OBJECT_HANDLE != activation_obj)
    {
        /* if activation_obj is VALID, perform DEACTIVATE_AND_SUSPEND operation */
        vgc_dsam_status = VGC_DSAM_Activation_PerformOperation(activation_obj,
                                                VGC_DSAM_OPERATION_TYPE_FULL_DEACTIVATE_AND_SUSPEND);

        /* After successful DEACTIVATION, the activation object need not be destroyed.
                 Reason, the same activation object can be reused, for subsequent ACTIVATION operation */
        if(VGC_DSAM_STATUS_OK != vgc_dsam_status)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_PerformDeactivation",
                      "VGC_DSAM_Activation_PerformOperation failed!!! vgc_dsam_status=%#X",
                      vgc_dsam_status));
        }
        else
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_PerformDeactivation",
                    "VGC_DSAM_Activation_PerformOperation SUCCESS"));

            /* Update DSAM operation state */
            VGDRM_Support_UpdateDSAMOperationState(CA_DSAM_OPERATION_TYPE_FULL_DEACTIVATE_AND_SUSPEND);
        }
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_PerformDeactivation",
                  "activation_obj is invalid!!!"));
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_PerformDeactivation","Exit"));
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_HandleActivationStatusUpdate
 *  Description      : Gets the DSAM Activation object status update
 *
 *  Parameters     : object_handle
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
static STATUS VGDRM_Support_HandleActivationStatusUpdate(uint32_t object_handle)
{
    VGC_DSAM_STATUS dsam_status = VGC_DSAM_STATUS_FAIL;
    STATUS status = OK;
    uint32_t activation_status = 0;
    uint32_t reception_type = 0;
    SYSTEMTIME_TIMEDATE reception_timedate;
    VGDRM_DRMA_STATUS app_status = VGDRM_DRMA_STATUS_ERROR;
    PL_VGDRM_DRMA_STATUS pl_drma_status = {0};

    dsam_status = VGC_DSAM_Activation_GetStatus(object_handle, &activation_status);

    if(dsam_status != VGC_DSAM_STATUS_OK)
    {
        status = NOT_OK;
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_HandleActivationStatusUpdate",
                 "Getting Activation Status Failed, status = 0x%x", dsam_status));
    }
    else
    {
        if(activation_status == (uint32_t)VGC_DSAM_ACTIVATION_STATUS_NOT_ACTIVE)
        {
            status = NOT_OK;
            app_status = VGDRM_DRMA_STATUS_NOT_ACTIVE;
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_HandleActivationStatusUpdate",
                      "VGDRM is unable to support all the functionalities specified in the DSAM config file"));
        }
        else
        {
            CASM_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "VGDRM_Support_HandleActivationStatusUpdate",
                  "VGDRM Supports all functionalities specified in DSAM config file"));

            /* Since Activation status is active, query the activation time and activation type info from DSAM */

            dsam_status = VGC_DSAM_Activation_GetLastReceptionData(object_handle, &reception_timedate, &reception_type);

            if(dsam_status != VGC_DSAM_STATUS_OK)
            {
                status = NOT_OK;
                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_HandleActivationStatusUpdate",
                         "Fetching Activation Reception Info failed, status = 0x%x", dsam_status));
            }

            if(reception_type == (uint32_t)VGC_DSAM_ACTIVATION_TYPE_TWO_WAY)
            {
                CASM_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "VGDRM_Support_HandleActivationStatusUpdate",
                          "VGDRM Library is activated via SAC with HeadEnd"));
            }
            else
            {
                CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_HandleActivationStatusUpdate",
                    "VGDRM Library is not activated via SAC with HeadEnd, activation_type = 0x%x", reception_type));
            }
#ifdef FEATURE_NETFLIX_PLAYREADY_DRM

            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_HandleActivationStatusUpdate",
                      "VGC_DSAM_ACTIVATION_STATUS_ACTIVE"));
            VGDRM_Support_ProvisionNetflixDRMHardeningService(); /*Provision should be done after SAC status is OK*/
#endif /*FEATURE_NETFLIX_PLAYREADY_DRM*/
#ifdef FEATURE_DASH_WIDEVINE_DRM
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_HandleActivationStatusUpdate",
                      "VGC_DSAM_ACTIVATION_STATUS_ACTIVE"));
            VGDRM_Support_ProvisionWidevineDRMHardeningService();
#endif

#ifdef ENABLE_PROXIMITY_SUPPORT
            CAPXM_ProcessActivationStatusUpdate();
#endif


            app_status = VGDRM_DRMA_STATUS_ACTIVATED;

      }

        /* Form the notification payload */
        pl_drma_status.drma_status = app_status;

        /*Notify DRMA status to APP*/
        (void)CORE_PostApplicationEvent(EV_CA_CADRM_DRMA_STATUS_UPDATED,
                                        &pl_drma_status,
                                        sizeof(PL_VGDRM_DRMA_STATUS));

    }

    VGDRM_Support_UpdateDRMActivationStatus(activation_status, reception_type);/*ULive01929774*/

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_ProcessSACStatus
 *  Description      : Process the SAC status received and notify APP and core
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
static void VGDRM_Support_ProcessSACStatus()
{
    SAC_STATUS core_sac_status = SAC_STATUS_OK;
    VGDRM_SAC_STATUS app_sac_status = VGDRM_SAC_STATUS_UNKNOWN_ERROR;
    PL_VGDRM_SAC_STATUS pl_vgdrm_sac_status;
    uint32_t sac_error = 0;

    VGDRM_Support_GetActivationSACStatus(&sac_error);

    app_sac_status = VGDRM_Support_ConvertDRMSessionStatusToAPPStatus(sac_error);

    VGDRM_Support_CacheSACErrorCode(app_sac_status);

    /* Form the notification payload */
    pl_vgdrm_sac_status.sac_status.sac_error_type = app_sac_status;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_ProcessSACStatus",
              "sac_error_type = 0x%x", pl_vgdrm_sac_status.sac_status.sac_error_type));

    core_sac_status = VGDRM_Support_ConvertSACStatusToCoreStatus(app_sac_status);

    /* Notify SAC status to CORE */
    CORE_NotifySACStatus(core_sac_status);

    /* Notify SAC status to APP */
    (void)CORE_PostApplicationEvent(EV_CA_CADRM_SAC_STATUS, &pl_vgdrm_sac_status.sac_status, sizeof(PL_VGDRM_SAC_STATUS));

    if(core_sac_status == SAC_STATUS_OK)
    {
        VGDRM_UpdateLastKnownTime();
    }
#ifdef ALIGN_WITH_OVP
    PostEventToVWSNWMThread(VWS_NWM_EVENT_SAC_STATUS, &pl_vgdrm_sac_status.sac_status,sizeof(PL_VGDRM_SAC_STATUS));
#endif /*ALIGN_WITH_OVP*/
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_UpdateLastKnownTime
 *  Description      : Get the time from VGDRM and update to in RTC.
 * Faced an issue When RF not available and SNTP also un-responsive time shows in STB as 1970 format.
 * But STB is in online mode. For those cases we are getting time from VGDRM. Also DRM api
 * will give current clock time.
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
static void VGDRM_UpdateLastKnownTime (void)
{
    VGC_DRM_HANDLE object_handle = VGC_DSAM_INVALID_OBJECT_HANDLE;
    uint32_t drm_time_in_mins;
    uint32_t drm_noof_secs;
    uint32_t drm_flags;
    time_t time_in_secs;

    VGDRM_Support_GetActivationObjectHandle(&object_handle);

    if (VGC_DSAM_INVALID_OBJECT_HANDLE != object_handle)
    {
        if(VGC_DRM_STATUS_OK == VGC_DRM_Maintenance_GetLastKnownTime(object_handle, &drm_time_in_mins, &drm_noof_secs, &drm_flags))
        {
            time_in_secs = ((drm_time_in_mins*60)+SECONDS_SINCE_1970_TO_1997);
            CORE_SetVGDRMTimeToRTC(time_in_secs);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_HandleSACStatusUpdate
 *  Description      : Gets the SAC object status update through activation object
 *
 *  Parameters     : object_handle
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
static STATUS VGDRM_Support_HandleSACStatusUpdate(uint32_t object_handle)
{
    VGC_DSAM_STATUS dsam_status = VGC_DSAM_STATUS_FAIL;
    STATUS status = OK;
    uint32_t sac_status = 0;
    uint32_t sac_error = 0;
    uint32_t sac_extended_error = 0;

    dsam_status = VGC_DSAM_Activation_GetSacStatus(object_handle, &sac_status, &sac_error, &sac_extended_error);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_HandleSACStatusUpdate",
              "sac_status = 0x%x sac_error = 0x%x sac_extended_error = 0x%x",
              sac_status, sac_error, sac_extended_error));

    if(dsam_status != VGC_DSAM_STATUS_OK)
    {
        status = NOT_OK;
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_HandleSACStatusUpdate",
                 "Getting Activation SAC Status failed, status = 0x%x", dsam_status));
    }

    else
    {
        if (sac_status == VGC_DSAM_SAC_STATUS_NOT_ESTABLISHED)
        {
            sac_error = VGC_DRM_SESSION_STATUS_CHECK_ACTIVATION;
        }
        /* Cache the current SAC status for later retreival */
        VGDRM_Support_CacheActivationSACStatus(sac_status, sac_error, sac_extended_error);
        switch(sac_status)
        {
            /* We need to notify CORE and APP in case SAC setup is success/failure */
            case VGC_DSAM_SAC_STATUS_OK:
            case VGC_DSAM_SAC_STATUS_FAILED:
            case VGC_DSAM_SAC_STATUS_NOT_ESTABLISHED:
                VGDRM_Support_ProcessSACStatus();
                break;

            /* SAC setup is still in progress */
            case VGC_DSAM_SAC_STATUS_IN_PROGRESS:
                CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_HandleSACStatusUpdate",
                        "SAC Setup is in progress"));
                /* VGC_DRM_SESSION_STATUS_FLAGS_ERROR is an intermediate error. Should not propagate it to upper layers */
                if (sac_error != VGC_DRM_SESSION_STATUS_FLAGS_ERROR)
                {
                    VGDRM_Support_ProcessSACStatus();
                }
                break;

            /* SAC setup failed, DSAM is trying again */
            case VGC_DSAM_SAC_STATUS_FAILED_IN_PROGRESS:
                CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_HandleSACStatusUpdate",
                        "SAC Setup Failed, DSAM is trying again"));
                break;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_HandleServicesStatusUpdate
 *  Description      : Gets the DRM Service Supported object status update
 *
 *  Parameters     : object_handle
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
static STATUS VGDRM_Support_HandleServicesStatusUpdate(uint32_t object_handle)
{
    VGC_DSAM_STATUS dsam_status = VGC_DSAM_STATUS_FAIL;
    STATUS status = OK;
    uint32_t active_services = VGC_DSAM_ACTIVE_SERVICE_NONE;

    dsam_status = VGC_DSAM_Activation_GetServices(object_handle, &active_services);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_HandleServicesStatusUpdate",
            "active_services = 0x%x", active_services));

    if(dsam_status == VGC_DSAM_STATUS_OK)
    {
        if(active_services & VGC_DSAM_ACTIVE_SERVICE_OTT)
        {
            CASM_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "VGDRM_Support_HandleServicesStatusUpdate",
                     "VGDRM Supports OTT Functionality"));
        }
#ifdef FEATURE_NETFLIX_PLAYREADY_DRM

        if(active_services & VGC_DSAM_ACTIVE_SERVICE_PLAYREADY_HARDENING)
        {
            CASM_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "VGDRM_Support_HandleServicesStatusUpdate",
                     "VGDRM Supports PLAYREADY HARDENING Functionality"));
        }
        if(active_services & VGC_DSAM_ACTIVE_SERVICE_NETFLIX_HARDENING)
        {
            CASM_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "VGDRM_Support_HandleServicesStatusUpdate",
                     "VGDRM Supports NETFLIX HARDENING Functionality"));
        }
#endif
#ifdef FEATURE_DASH_WIDEVINE_DRM
        if(active_services & VGC_DSAM_ACTIVE_SERVICE_WIDEVINE_HARDENING)
        {
            CASM_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "VGDRM_Support_HandleServicesStatusUpdate",
                     "VGDRM Supports WIDEVINE HARDENING Functionality"));
#ifdef ENABLE_SUPPORT_CDM_v15
            /* WV hardening service is up. Now create a CDM15 viewing restriction object */
            VGDRM_Support_Hardening_CreateWVViewingRestrictionObject();
#endif
        }
        else
        {
            /* Delete the cert.bin whenever we don't get the WIDEVINE Service update  */
           CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_HandleServicesStatusUpdate",
                     "VGDRM NOT Supports VGC_DSAM_ACTIVE_SERVICE_WIDEVINE_HARDENING Functionality"));
           VGDRM_RemoveWVProvisonCertificate();
        }
#endif
    }
    else
    {
        status = NOT_OK;
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_HandleServicesStatusUpdate",
                 "Activation Object GetServices Failed, No Services are Active, status = 0x%x", dsam_status));
    }

    VGDRM_Support_UpdateDRMServicesStatus(active_services);/*ULive01929774*/
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_DestroyActivationObj
 *  Description      : Destroys the DSAM Activation object
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : STATUS
 *
 ******************************************************************************/
STATUS VGDRM_Support_DestroyActivationObj(void)
{
    uint32_t obj_handle = VGC_DSAM_INVALID_OBJECT_HANDLE;
    VGC_DSAM_STATUS dsam_status = VGC_DSAM_STATUS_FAIL;
    STATUS status = NOT_OK;

    VGDRM_Support_GetActivationObjectHandle(&obj_handle);

    dsam_status = VGC_DSAM_Activation_DestroyObject(obj_handle);
    if(dsam_status == VGC_DSAM_STATUS_OK)
    {
        status = OK;
        VGDRM_Support_ResetActivationObjectInfo();
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_DestroyActivationObj",
                 "Activation Object Destroy Failed, status = 0x%x", dsam_status));
    }
    return status;
}


/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_DsamSetSGWAddress
 *  Description      : Sets SGW address with Dsam component
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : none
 *
 ******************************************************************************/
void VGDRM_Support_ActionDsamSetSGWAddress(void)
{
    CA_DSAM_OPERATION_TYPE dsam_operation = CA_DSAM_OPERATION_TYPE_UNKNOWN;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_ActionDsamSetSGWAddress", "Entry"));

    VGDRM_Support_GetDSAMOperationState(&dsam_operation);

    VGDRM_Support_PerformDSAMOperation(dsam_operation);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_ActionDsamSetSGWAddress", "Exit"));
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_GetActivationStatus
 *  Description   : Converts the DSAM Activation status
 *
 *  Parameters    : activation_status
 *  Changes       : none
 *  Returns       :STATUS
 *
 ******************************************************************************/
STATUS VGDRM_Support_GetActivationStatus(VGDRM_DRMA_STATUS *p_app_status)
{
    STATUS status = NOT_OK;
    VGC_DSAM_STATUS dsam_status = VGC_DSAM_STATUS_FAIL;
    VGC_DRM_HANDLE object_handle = VGC_DSAM_INVALID_OBJECT_HANDLE;
    uint32_t activation_status = 0;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_GetActivationStatus",
            "Entry"));

    if (NULL != p_app_status)
    {
        VGDRM_Support_GetActivationObjectHandle(&object_handle);

        if (VGC_DSAM_INVALID_OBJECT_HANDLE != object_handle)
        {
            dsam_status = VGC_DSAM_Activation_GetStatus(object_handle, &activation_status);

            if (dsam_status != VGC_DSAM_STATUS_OK)
            {
                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetActivationStatus",
                         "VGC_DSAM_Activation_GetStatus failed!!! dsam_status = #%X", dsam_status));
            }
            else
            {
                *p_app_status = VGDRM_Support_ConvertDSAMActivationStatusToAppStatus(activation_status);

                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetActivationStatus",
                          "Activation status: [0x%x] app_status: [0x%x]", activation_status, *p_app_status));

                status = OK;
            }
        }
        else
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetActivationStatus",
                     "Activation Object is VGC_DSAM_INVALID_OBJECT_HANDLE!!!"));
        }
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_ProcessActivationObj",
            "Exit status = %#X", status));

    return status;
}


/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_ConvertDSAMActivationStatusToAppStatus
 *  Description   : Converts the DSAM Activation status to CASM DRMA Status (bit mask)
 *
 *  Parameters    : [IN] - activation_status
 *  Changes       : none
 *
 *  Returns       : app_status - VGDRM_DRMA_STATUS
 *
 ******************************************************************************/
static VGDRM_DRMA_STATUS VGDRM_Support_ConvertDSAMActivationStatusToAppStatus(uint32_t activation_status)
{
    VGDRM_DRMA_STATUS app_status = VGDRM_DRMA_STATUS_ERROR;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_ConvertDSAMActivationStatusToAppStatus",
            "activation_status = %#X", activation_status));

    switch(activation_status)
    {
        case VGC_DSAM_ACTIVATION_STATUS_ACTIVE:
        {
            app_status = SET_STATUS_BIT(app_status, VGDRM_DRMA_STATUS_ACTIVATED);
            break;
        }

        case VGC_DSAM_ACTIVATION_STATUS_NOT_ACTIVE:
        {
            app_status = SET_STATUS_BIT(app_status, VGDRM_DRMA_STATUS_NOT_ACTIVE);
            break;
        }

        default:
        {
            CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_ConvertDSAMActivationStatusToAppStatus",
                    "Unknown activation status!!!"));
            break;
        }
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_ConvertDSAMActivationStatusToAppStatus",
            "app_status = %#X", app_status));

    return app_status;

}


/*******************************************************************************
 *
 *  Function Name : CA_RegisterForDRMServiceStatus
 *  Description   : This function registers a client with CASM for DRM status notifications.
 *                  i.e. CASM shall notify the registered clients on any updates in
 *                  DRM status params(i.e. Activation/SAC/Services)
 *
 *  Parameters    :service_request, service_cb_func
 *  Changes       :none
 *
 *  Returns       : USHORT - STATUS
 *                              - OK :Successfully posted register event
 *                              - NOT_OK :Failed to post event to CASM task
 ******************************************************************************/
USHORT CA_RegisterForDRMServiceStatus(DRM_SERVICE_NOTIFY_TYPE service_request, DRM_SERVICE_STATUS_NOTIFY_CB service_cb_func)
{/*ULive01929774*/
    DRM_SERVICE_STATUS_CLIENT_INFO pl_info;
    USHORT ret_status = NOT_OK;

    if((NULL != service_cb_func) && (0 != service_request.type))
    {
        pl_info.service_cb_func = service_cb_func;
        pl_info.service_request.type = service_request.type;
        pl_info.service_request.activation_type = service_request.activation_type;

        CASM_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "CA_RegisterForDRMServiceStatus",
                  "Client Registration for DRM Service Status [NotifyType:0x%x - ActivationType:0x%x]",
                  service_request.type,service_request.activation_type));

        ret_status = (STATUS)SendCasmEvent(CASM_EV_REGISTER_DRM_STATUS, &pl_info, sizeof(DRM_SERVICE_STATUS_CLIENT_INFO));
        if(ret_status != OK)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_RegisterForDRMServiceStatus",
                     "Failed to post CASM Event, ret_status=0x%x", ret_status));
        }
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_DRMServiceStatusClientRegistrationHdlr
 *  Description   : This function handles client's DRM Status registration event
 *                  in CASM task context.
 *
 *  Parameters    : payload
 *  Changes       : f_drm_service_client
 *
 *  Returns       : none
 *
 ******************************************************************************/
void VGDRM_Support_DRMServiceStatusClientRegistrationHdlr(void *payload)
{/*ULive01929774*/
    uint32_t drm_update = 0;
    DRM_SERVICE_STATUS_CLIENT_INFO * pl_info = (DRM_SERVICE_STATUS_CLIENT_INFO*)payload;
    DRM_SERVICE_STATUS_CLIENT_INFO * p_client_info = NULL;

    if(NULL != pl_info)
    {
        p_client_info = VGDRM_Support_GetFreeDRMServiceStatusClientSlot();
        if(NULL != p_client_info)
        {
            memcpy(p_client_info, pl_info, sizeof(DRM_SERVICE_STATUS_CLIENT_INFO));

            /*Update all current DRM status parameters to registered client*/
            drm_update |= ((uint32_t)VGC_DSAM_ACTIVATION_NOTIFY_TYPE_ACTIVATION |
                           (uint32_t)VGC_DSAM_ACTIVATION_NOTIFY_TYPE_SAC |
                           (uint32_t)VGC_DSAM_ACTIVATION_NOTIFY_TYPE_SERVICES);

            VGDRM_Support_DRMServiceStatusClientUpdateHdlr(p_client_info, drm_update);
        }
        else
        {
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                      "VGDRM_Support_DRMServiceStatusClientRegistrationHdlr",
                      "Failed to get Free Slot to store DRM Status Client inf"));
        }
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                  "VGDRM_Support_DRMServiceStatusClientRegistrationHdlr",
                  "Received Payload argument is NULL"));
    }
}

/*******************************************************************************
 *
 *  Function Name :VGDRM_Support_InitDRMServiceStatusInfo
 *  Description   :This function initializes the global DRM Status Information.
 *
 *  Parameters    :none
 *  Changes       :f_drm_service_status
 *
 *  Returns       :none
 *
 ******************************************************************************/
void VGDRM_Support_InitDRMServiceStatusInfo(void)
{/*ULive01929774*/
    /*Initialize default DRM activation type information*/
    f_drm_service_status.activation.drma_activation_type = (CA_DSAM_ACTIVATION_TYPE_ONE_WAY | CA_DSAM_ACTIVATION_TYPE_TWO_WAY);
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_GetActivationState
 *  Description   : Gets the DSAM Activation state
 *
 *  Parameters    : activation_state
 *  Changes       : none
 *  Returns       :STATUS
 *
 ******************************************************************************/
USHORT VGDRM_Support_GetActivationState(UBYTE *activation_state)
{
    USHORT status = NOT_OK;
    VGC_DSAM_STATUS dsam_status = VGC_DSAM_STATUS_FAIL;
    VGC_DRM_HANDLE object_handle = VGC_DSAM_INVALID_OBJECT_HANDLE;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_GetActivationState",
        "Entry"));

    if (NULL != activation_state)
    {
        VGDRM_Support_GetActivationObjectHandle(&object_handle);

        if (VGC_DSAM_INVALID_OBJECT_HANDLE != object_handle)
        {
            dsam_status = VGC_DSAM_Activation_GetStatus(object_handle, (uint32_t *)activation_state);

            if (dsam_status != VGC_DSAM_STATUS_OK)
            {
                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetActivationState",
                         "VGC_DSAM_Activation_GetStatus failed!!! dsam_status = #%X", dsam_status));
            }
            else
            {
                status = OK;
            }
        }
        else
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetActivationState",
                     "Activation Object is VGC_DSAM_INVALID_OBJECT_HANDLE!!!"));
        }
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_GetActivationState",
        "Exit status = %#X", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_GetActiveServices
 *  Description   : Gets the currently active services from DSAM
 *
 *  Parameters    : active_services
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
USHORT VGDRM_Support_GetActiveServices(ULONG *active_services)
{
    USHORT status = NOT_OK;
    VGC_DSAM_STATUS dsam_status = VGC_DSAM_STATUS_FAIL;
    VGC_DRM_HANDLE object_handle = VGC_DSAM_INVALID_OBJECT_HANDLE;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_GetActiveServices",
        "Entry"));

    if (NULL != active_services)
    {
        VGDRM_Support_GetActivationObjectHandle(&object_handle);

        if (VGC_DSAM_INVALID_OBJECT_HANDLE != object_handle)
        {
            dsam_status = VGC_DSAM_Activation_GetServices(object_handle, (uint32_t *)active_services);

            if (dsam_status != VGC_DSAM_STATUS_OK)
            {
                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetActiveServices",
                         "VGC_DSAM_Activation_GetServices failed!!! dsam_status = #%X", dsam_status));
            }
            else
            {
                status = OK;
            }
        }
        else
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_GetActiveServices",
                     "Activation Object is VGC_DSAM_INVALID_OBJECT_HANDLE!!!"));
        }
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_GetActiveServices",
        "Exit status = %#X", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name :VGDRM_Support_GetFreeDRMServiceStatusClientSlot
 *  Description   :This function fetches the next free slot of global DRM Client Info
 *                 data-structure used to store registered client information.
 *
 *  Parameters    :none
 *  Changes       :none
 *
 *  Returns       :DRM_SERVICE_STATUS_CLIENT_INFO * - Pointer to client info slot
 *
 ******************************************************************************/
static DRM_SERVICE_STATUS_CLIENT_INFO * VGDRM_Support_GetFreeDRMServiceStatusClientSlot(void)
{/*ULive01929774*/
    uint32_t loop_index = 0;
    DRM_SERVICE_STATUS_CLIENT_INFO * p_clnt_info = NULL;

    for(loop_index = 0; loop_index < MAX_DRM_SERVICE_STATUS_CLIENT_LIMIT; loop_index++)
    {
        if(NULL == f_drm_service_client[loop_index].service_cb_func)
        {
            p_clnt_info = &(f_drm_service_client[loop_index]);
            break;
        }
    }
    return p_clnt_info;
}

/*******************************************************************************
 *
 *  Function Name :VGDRM_Support_IsDRMActivationStausUpdateReqd
 *  Description   :This function verifies whether client requested DRM-Activation
 *                 status is updated in the current system DRM status or not.
 *
 *  Parameters    :p_clnt_request, drm_update
 *  Changes       :none
 *
 *  Returns       :BOOLEAN
 *
 ******************************************************************************/
static BOOLEAN VGDRM_Support_IsDRMActivationStausUpdateReqd(DRM_SERVICE_NOTIFY_TYPE * p_clnt_request, uint32_t drm_update)
{/*ULive01929774*/
    BOOLEAN ret_val = FALSE;

    if((IS_STATUS_SET(p_clnt_request->type, CA_DSAM_ACTIVATION_NOTIFY_TYPE_ACTIVATION)) &&
       (drm_update & (uint32_t)VGC_DSAM_ACTIVATION_NOTIFY_TYPE_ACTIVATION))
    {
        /* Activation type check removed as DRM doesnt give activation type
           in case of inactivation */
        ret_val = TRUE;
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name :VGDRM_Support_IsDRMSacStatusUpdateReqd
 *  Description   :This function verifies whether client requested DRM-SAC
 *                 status is updated in the current system DRM status or not.
 *
 *  Parameters    :p_clnt_request, drm_update
 *  Changes       :none
 *
 *  Returns       :BOOLEAN
 *
 ******************************************************************************/
static BOOLEAN VGDRM_Support_IsDRMSacStatusUpdateReqd(DRM_SERVICE_NOTIFY_TYPE * p_clnt_request, uint32_t drm_update)
{/*ULive01929774*/
    BOOLEAN ret_val = FALSE;

    if((IS_STATUS_SET(p_clnt_request->type, CA_DSAM_ACTIVATION_NOTIFY_TYPE_SAC)) &&
       (drm_update & (uint32_t)VGC_DSAM_ACTIVATION_NOTIFY_TYPE_SAC))
    {
        ret_val = TRUE;
    }
    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name :VGDRM_Support_IsDRMServicesStatusUpdateReqd
 *  Description   :This function verifies whether client requested DRM-service
 *                 status is updated in the current system DRM status or not.
 *
 *  Parameters    :p_clnt_request, drm_update
 *  Changes       :none
 *
 *  Returns       :BOOLEAN
 *
 ******************************************************************************/
static BOOLEAN VGDRM_Support_IsDRMServicesStatusUpdateReqd(DRM_SERVICE_NOTIFY_TYPE * p_clnt_request, uint32_t drm_update)
{/*ULive01929774*/
    BOOLEAN ret_val = FALSE;

    if((IS_STATUS_SET(p_clnt_request->type, CA_DSAM_ACTIVATION_NOTIFY_TYPE_SERVICES)) &&
       (drm_update & (uint32_t)VGC_DSAM_ACTIVATION_NOTIFY_TYPE_SERVICES))
    {
        ret_val = TRUE;
    }
    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name :VGDRM_Support_GetSACErrorCodeFromDRMStatusFlag
 *  Description   :This function converts VG DRM Status error flag params to SAC
 *                 status values and return to the caller.
 *
 *  Parameters    :sac_error_flag
 *  Changes       :none
 *
 *  Returns       :SAC_STATUS
 *
 ******************************************************************************/
static SAC_STATUS VGDRM_Support_GetSACErrorCodeFromDRMStatusFlag(uint32_t sac_error_flag)
{/*ULive01929774*/
    SAC_STATUS sac_error = SAC_STATUS_OK;

    do
    {
        /*lint -e655*/
        if(IS_STATUS_SET(sac_error_flag, VGC_DRM_SESSION_STATUS_FLAGS_OK))
        {
            sac_error = SAC_STATUS_OK;
            break;
        }

        if(IS_STATUS_SET(sac_error_flag, VGC_DRM_SESSION_STATUS_FLAGS_USR_CRED_ERROR))
        {
            sac_error = SAC_STATUS_USER_CREDENTIALS_ERROR;
            break;
        }

        if(IS_STATUS_SET(sac_error_flag, VGC_DRM_SESSION_STATUS_FLAGS_COM_ERROR))
        {
            sac_error = SAC_STATUS_COMMUNICATION_ERROR;
            break;
        }

        if(IS_STATUS_SET(sac_error_flag, VGC_DRM_SESSION_STATUS_FLAGS_INVALID_CRED_ERROR))
        {
            sac_error = SAC_STATUS_INVALID_CREDENTIALS_ERROR;
            break;
        }

        if(IS_STATUS_SET(sac_error_flag, VGC_DRM_SESSION_STATUS_FLAGS_SECURITY_ERROR))
        {
            sac_error = SAC_STATUS_SECURITY_ERROR;
            break;
        }

        if(IS_STATUS_SET(sac_error_flag, VGC_DRM_SESSION_STATUS_FLAGS_DEVICE_PROBLEM))
        {
            sac_error = SAC_STATUS_DEVICE_PROBLEM_ERROR;
            break;
        }

        if(IS_STATUS_SET(sac_error_flag, VGC_DRM_SESSION_STATUS_FLAGS_NUM_OF_DEVICES_EXCEED))
        {
            sac_error = SAC_STATUS_NUM_OF_DEVICES_EXCEED_ERROR;
            break;
        }

        if(IS_STATUS_SET(sac_error_flag, VGC_DRM_SESSION_STATUS_SERVER_ERROR))
        {
            sac_error = SAC_STATUS_SERVER_ERROR;
            break;
        }

        if(IS_STATUS_SET(sac_error_flag, VGC_DRM_SESSION_STATUS_FLAGS_SEC_DEVICE_ERROR))
        {
            sac_error = SAC_STATUS_SECURITY_DEVICE_ERROR;
            break;
        }

        if(IS_STATUS_SET(sac_error_flag, VGC_DRM_SESSION_STATUS_FLAGS_TIMEOUT_ERROR))
        {
            sac_error = SAC_STATUS_SERVER_TIMEOUT_ERROR;
            break;
        }

        if(IS_STATUS_SET(sac_error_flag, VGC_DRM_SESSION_STATUS_OUT_OF_RESOURCES))
        {
            sac_error = SAC_STATUS_UNKNOWN_ERROR;
            break;
        }

        if(IS_STATUS_SET(sac_error_flag, VGC_DRM_SESSION_STATUS_SERVER_BUSY))
        {
            sac_error = SAC_STATUS_UNKNOWN_ERROR;
            break;
        }
        /*lint +e655*/
    }while(FALSE);

    return sac_error;
}

/*******************************************************************************
 *
 *  Function Name :VGDRM_Support_DRMServiceStatusClientUpdateHdlr
 *  Description   :This function updates the current system DRM Status from received
 *                 parameters and correspondingly notifies to registered clients
 *                 if matching request is configured.
 *
 *  Parameters    :p_client_info, drm_update
 *  Changes       :none
 *
 *  Returns       :none
 *
 ******************************************************************************/
static void VGDRM_Support_DRMServiceStatusClientUpdateHdlr(DRM_SERVICE_STATUS_CLIENT_INFO * p_client_info,uint32_t drm_update)
{/*ULive01929774*/
    DRM_SERVICE_NOTIFY_TYPE * p_clnt_request = &(p_client_info->service_request);
    uint32_t result_ntify_bmask = 0;
    DRM_SERVICE_STATUS  result_drm_status;

    /*Init with default values*/
    result_drm_status.activation_status = VGDRM_DRMA_STATUS_NOT_ACTIVE;
    result_drm_status.sac_status = 0;
    result_drm_status.service_status = 0;
    result_drm_status.sac_error = 0;

    if(TRUE == VGDRM_Support_IsDRMActivationStausUpdateReqd(p_clnt_request, drm_update))
    {/*Update DRM Activation Status*/
        result_ntify_bmask |= CA_DSAM_ACTIVATION_NOTIFY_TYPE_ACTIVATION;
        result_drm_status.activation_status = f_drm_service_status.activation.drma_status;
    }

    if(TRUE == VGDRM_Support_IsDRMSacStatusUpdateReqd(p_clnt_request, drm_update))
    {/*Update SAC Status*/
        result_ntify_bmask |= CA_DSAM_ACTIVATION_NOTIFY_TYPE_SAC;
        result_drm_status.sac_status = f_activation_sac_status.sac_status;
        result_drm_status.sac_error = VGDRM_Support_GetSACErrorCodeFromDRMStatusFlag(f_activation_sac_status.sac_error);
    }

    if(TRUE == VGDRM_Support_IsDRMServicesStatusUpdateReqd(p_clnt_request, drm_update))
    {/*Update DRM active services status*/
        result_ntify_bmask |= CA_DSAM_ACTIVATION_NOTIFY_TYPE_SERVICES;
        result_drm_status.service_status = f_drm_service_status.services.active_services;
    }

    if(NULL != p_client_info->service_cb_func)
    {
        CASM_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "VGDRM_Support_DRMServiceStatusClientUpdateHdlr",
                  "DRM Client Callback[0x%x][0x%x - 0x%x, 0x%x, 0x%x]",
                  drm_update, result_ntify_bmask, result_drm_status.activation_status,
                  result_drm_status.sac_status, result_drm_status.service_status));

        p_client_info->service_cb_func(result_ntify_bmask, result_drm_status);
    }
}

/*******************************************************************************
 *
 *  Function Name :VGDRM_Support_UpdateDRMActivationStatus
 *  Description   :This function updates the received DRM Activation status into
 *                 global DRM status data-structures.
 *
 *  Parameters    :drma_status, activation_type
 *  Changes       :f_drm_service_status
 *
 *  Returns       :none
 *
 ******************************************************************************/
static void VGDRM_Support_UpdateDRMActivationStatus(uint32_t drma_status, uint32_t activation_type)
{/*ULive01929774*/
    f_drm_service_status.activation.drma_status = drma_status;
    f_drm_service_status.activation.drma_activation_type = activation_type;
}

/*******************************************************************************
 *
 *  Function Name :VGDRM_Support_UpdateDRMServicesStatus
 *  Description   :This function updates the received DRM active Services status
 *                 into global DRM status data-structures.
 *
 *  Parameters    :active_services
 *  Changes       :f_drm_service_status
 *
 *  Returns       :none
 *
 ******************************************************************************/
static void VGDRM_Support_UpdateDRMServicesStatus(uint32_t active_services)
{/*ULive01929774*/
    f_drm_service_status.services.active_services = active_services;
}

/*******************************************************************************
 *
 *  Function Name :VGDRM_Support_DRMServiceStatusNotifyHdlr
 *  Description   :This function notifies/calls registered client's callback handler
 *                 to provide an update on DRM status.
 *
 *  Parameters    :drm_update
 *  Changes       :none
 *
 *  Returns       :none
 *
 ******************************************************************************/
static void VGDRM_Support_DRMServiceStatusNotifyHdlr(uint32_t drm_update)
{/*ULive01929774*/
    uint32_t loop_index = 0;

    for(loop_index = 0; loop_index < MAX_DRM_SERVICE_STATUS_CLIENT_LIMIT; loop_index++)
    {
        if(NULL != f_drm_service_client[loop_index].service_cb_func)
        {
            VGDRM_Support_DRMServiceStatusClientUpdateHdlr(&(f_drm_service_client[loop_index]), drm_update);
        }
    }
}



#ifdef FEATURE_NETFLIX_PLAYREADY_DRM
/*******************************************************************************
 *
 *  Function Name :VGDRM_Support_ProvisionNetflixDRMHardeningService
 *  Description   :This function enables Netflix and Playready services
 *                 in DRMA
 *
 *  Parameters    :none
 *  Changes       :DRM Services
 *
 *  Returns       :none
 *
 ******************************************************************************/

static void VGDRM_Support_ProvisionNetflixDRMHardeningService(void)
{
    uint32_t activation_obj = VGC_DSAM_INVALID_OBJECT_HANDLE;
    uint32_t active_services;
    VGC_DSAM_STATUS vgc_dsam_status;
    VGDRM_Support_GetActivationObjectHandle(&activation_obj);

    if(VGC_DSAM_INVALID_OBJECT_HANDLE != activation_obj)
    {

        VGC_DSAM_Activation_GetServices(activation_obj, &active_services);
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ProvisionNetflixDRMHardeningService",
                  "active_services 0x%X", active_services));

        if(VGC_DSAM_ACTIVE_SERVICE_PLAYREADY_HARDENING != (active_services & VGC_DSAM_ACTIVE_SERVICE_PLAYREADY_HARDENING))
        {
            /* If activation_obj is VALID, Perform ACTIVATE operation*/
            vgc_dsam_status = VGC_DSAM_Activation_PerformOperation(activation_obj,
                                    VGC_DSAM_OPERATION_TYPE_ADD_PLAYREADY_HARDENING_SERVICE);
            if(VGC_DSAM_STATUS_OK != vgc_dsam_status)
            {
                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ProvisionNetflixDRMHardeningService",
                        "VGC_DSAM Adding Playready failed!!! vgc_dsam_status=%#X!!!", vgc_dsam_status));
            }
            else
            {
                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ProvisionNetflixDRMHardeningService",
                        "PLAYREADY HARDENING requested"));
            }
        }
        else
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ProvisionNetflixDRMHardeningService",
                    "Playready hardening already enabled", vgc_dsam_status));
        }

        if(VGC_DSAM_ACTIVE_SERVICE_NETFLIX_HARDENING != (active_services & VGC_DSAM_ACTIVE_SERVICE_NETFLIX_HARDENING))
        {
            vgc_dsam_status = VGC_DSAM_Activation_PerformOperation(activation_obj, VGC_DSAM_OPERATION_TYPE_ADD_NETFLIX_HARDENING_SERVICE);

            if(VGC_DSAM_STATUS_OK != vgc_dsam_status)
            {
                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ProvisionNetflixDRMHardeningService",
                        "VGC_DSAM Adding Netflix failed!!! vgc_dsam_status=%#X!!!", vgc_dsam_status));
            }
            else
            {
                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ProvisionNetflixDRMHardeningService",
                        "NETFLIX HARDENING requested"));
            }
        }
        else
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ProvisionNetflixDRMHardeningService",
                "Netflix hardening already enabled", vgc_dsam_status));
        }
    }
}
#endif /*FEATURE_NETFLIX_PLAYREADY_DRM*/

#ifdef FEATURE_DASH_WIDEVINE_DRM
static void VGDRM_Support_ProvisionWidevineDRMHardeningService(void)
{
    uint32_t activation_obj = VGC_DSAM_INVALID_OBJECT_HANDLE;
    uint32_t active_services;
    VGC_DSAM_STATUS vgc_dsam_status;
    VGDRM_Support_GetActivationObjectHandle(&activation_obj);

    if(VGC_DSAM_INVALID_OBJECT_HANDLE != activation_obj)
    {
        VGC_DSAM_Activation_GetServices(activation_obj, &active_services);
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ProvisionWidevineDRMHardeningService",
                  "active_services 0x%X", active_services));

        if(VGC_DSAM_ACTIVE_SERVICE_WIDEVINE_HARDENING != (active_services & VGC_DSAM_ACTIVE_SERVICE_WIDEVINE_HARDENING))
        {

            /* If activation_obj is VALID, Perform ACTIVATE operation*/
            vgc_dsam_status = VGC_DSAM_Activation_PerformOperation(activation_obj,
                                    VGC_DSAM_OPERATION_TYPE_ADD_WIDEVINE_HARDENING_SERVICE);
            if(VGC_DSAM_STATUS_OK != vgc_dsam_status)
            {
                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ProvisionWidevineDRMHardeningService",
                        "VGC_DSAM Adding Widevine failed!!! vgc_dsam_status=%#X!!!", vgc_dsam_status));
            }
            else
            {
                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ProvisionWidevineDRMHardeningService",
                        "WIDEVINE HARDENING requested"));
            }
        }
        else
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_ProvisionWidevineDRMHardeningService",
                    "Widevine hardening already enabled", vgc_dsam_status));
        }
    }
}
/*******************************************************************************
 *
 *  Function Name :VGDRM_RemoveWVProvisonCertificate
 *  Description   :This functionRemoves the WideWine Provision certificate.
 *
 *  Parameters    :none
 *  Changes       :none
 *
 *  Returns       :none
 *
 ******************************************************************************/
void VGDRM_RemoveWVProvisonCertificate(void)
{
    if (remove(WIDEWINE_PROVISION_CERT) == 0)
    {
         CASM_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "VGDRM_RemoveWVProvisonCertificate",
                     "Deleted Provision successfully"));
    }
    else
    {
         CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_RemoveWVProvisonCertificate",
                     "Unable to delete the Provision file"));
    }
}

/*******************************************************************************
 *
 *  Function Name :VGDRM_RemoveServiceCertificate
 *  Description   :This function removes the service certificate.
 *
 *  Parameters    :none
 *  Changes       :none
 *
 *  Returns       :none
 *
 ******************************************************************************/
void VGDRM_RemoveServiceCertificate(void)
    {
        if (remove(SERVICE_CERTIFICATE_FILE_PATH) == 0)
        {
             sync();
             CASM_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "VGDRM_RemoveServiceCertificate",
                         "Deleted Service certificate successfully"));
        }
        else
        {
             CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_RemoveServiceCertificate",
                         "Unable to delete the service certificate file"));
        }
    }


STATUS VGDRM_Support_CheckWidevineDRMHardeningService(void)
{
    uint32_t activation_obj=VGC_DSAM_INVALID_OBJECT_HANDLE;
    uint32_t activation_status=0;
    uint32_t active_services=0;
    VGC_DSAM_STATUS vgc_dsam_status;
    STATUS status = NOT_OK;

    VGDRM_Support_GetActivationObjectHandle(&activation_obj);
    if(VGC_DSAM_INVALID_OBJECT_HANDLE != activation_obj)
    {
        vgc_dsam_status = VGC_DSAM_Activation_GetStatus(activation_obj, &activation_status);

        if(vgc_dsam_status != VGC_DSAM_STATUS_OK)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_CheckWidevineDRMHardeningService",
                     "Getting Activation Status Failed, status = 0x%x", vgc_dsam_status));
        }
        else
        {
            if(activation_status == (uint32_t)VGC_DSAM_ACTIVATION_STATUS_NOT_ACTIVE)
            {
                CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_CheckWidevineDRMHardeningService",
                          "VGDRM is unable to support all the functionalities specified in the DSAM config file"));
            }
            else
            {
                /* Since Activation status is active, query the services from DSAM */
                VGC_DSAM_Activation_GetServices(activation_obj, &active_services);
                if(VGC_DSAM_ACTIVE_SERVICE_WIDEVINE_HARDENING != (active_services & VGC_DSAM_ACTIVE_SERVICE_WIDEVINE_HARDENING))
                {
                    /* If activation_obj is VALID, Perform ACTIVATE operation*/
                    vgc_dsam_status = VGC_DSAM_Activation_PerformOperation(activation_obj,
                                            VGC_DSAM_OPERATION_TYPE_ADD_WIDEVINE_HARDENING_SERVICE);
                    if(VGC_DSAM_STATUS_OK != vgc_dsam_status)
                    {
                        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_CheckWidevineDRMHardeningService",
                                "VGC_DSAM Adding Widevine failed!!! vgc_dsam_status=%#X!!!", vgc_dsam_status));
                    }
                    else
                    {
                        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_CheckWidevineDRMHardeningService",
                                "WIDEVINE HARDENING requested"));
                    }
                }
                else
                {
                    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_CheckWidevineDRMHardeningService",
                            "Widevine hardening already enabled", vgc_dsam_status));
                    status = OK;
                }
            }
        }
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_CheckWidevineDRMHardeningService",
        "status is  = %#X", status));

    return status;
}

#endif
