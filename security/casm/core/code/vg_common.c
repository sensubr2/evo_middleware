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
*  Task/Module Name    :    SAC Initialisation and Configuration
*  File Name                  :    vg_common.c
*  Author                      :    Raviraj Bhat
*  Originated                 :
*
*  Description                :    This file contains the common routunes used by DRM and DSAM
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

/* API includes */
#include "apicagen.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "caoshndl.h"
#include "coredbg.h"
#include "_n3t008.h"
#include "netutils.h"
#include "sac_support.h"
#include "vgc_drm.h"
#include "vgc_drm_status.h"
#include "vgc_dsam.h"

/* Intramodule includes */
#include "ca_core.h"
#include "vg_common.h"
#include "vg_util.h"
#include "vg_drm.h"
#include "vg_dsam.h"
#include "casm_ev.h"
#if (defined ENABLE_DRM_CRYPTO_HANDLING  && defined VG_SESSION_SUPPORT)
#include "vg_cadrm_api.h"
#include "vg_session.h"
#include "vg_freelist.h"
#endif /*(defined ENABLE_DRM_CRYPTO_HANDLING  && defined VG_SESSION_SUPPORT)*/
#ifdef ENABLE_PROXIMITY_SUPPORT
#include "capxm.h"
#endif

/*static variables*/
static SECURE_AUTHENTICATED_CHANNEL_INFO f_sac_info;
static BOOLEAN f_drm_support_initialised = FALSE;
#ifdef ENABLE_PROXIMITY_SUPPORT
static BOOLEAN f_upnp_framework_initialised = FALSE;
#endif /* ENABLE_PROXIMITY_SUPPORT */


/* Function declaration */
static void VGDRM_Support_SendDSAMInitStatusToApp(VGDRM_DSAM_INIT_STATUS dsam_init_status);

/*Function definitions*/
/*******************************************************************************
 *
 *  Function Name : VGDRM_InitDrmSupport
 *  Description      : Initialises Drm Support module
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : none
 *
 ******************************************************************************/
void VGDRM_InitDrmSupport(void)
{
    VGC_DSAM_STATUS dsam_status = VGC_DSAM_STATUS_FAIL;
    VGDRM_DSAM_INIT_STATUS dsam_init_status = VGDRM_DSAM_INIT_FAIL;

    STATUS status = NOT_OK;
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_InitDrmSupport", "Entry"));

    if(f_drm_support_initialised == FALSE)
    {
        f_drm_support_initialised = TRUE;
        /* To begin with, set sac status to down */
        f_sac_info.sac_status = VGDRM_SAC_STATUS_DOWN;
        /* If VGDRM has DSAM support, then CASM only creates the activation object with DSAM */

        dsam_status = VGC_DSAM_Init();

        if(dsam_status == VGC_DSAM_STATUS_OK)
        {
            VGDRM_Support_ResetActivationObjectInfo();

            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_InitDrmSupport",
                     "ONLY VGDRM_Support_InitActivationObject is called"));

            /* Create Activation object, cache it and register callback with DSAM */
            VGDRM_Support_InitActivationObject();

            /* assign the DSAM init status as ok */
            dsam_init_status = VGDRM_DSAM_INIT_OK;
        }
        else
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_InitDrmSupport",
                     "VGC_DSAM_Init Failed, status=0x%x", dsam_status));
        }

        VGDRM_Support_InitMaintenanceObject();

        VGDRM_Support_InitDRMServiceStatusInfo();/*ULive01929774*/

#ifdef ENABLE_SECURE_HOME_NETWORK_SUPPORT
        /* Initialise SAC4 */
        VGDRM_Support_InitSAC4();
#endif
#ifdef ENABLE_PROXIMITY_SUPPORT
        if (f_upnp_framework_initialised == TRUE)
        {
            CAPXM_Init(); /* CASM-PXM Initialization */
        }
#endif /* ENABLE_PROXIMITY_SUPPORT */

#ifdef ENABLE_FACTORY_CARD_STREAMING_SUPPORT
        VGDRM_Support_InitFactoryTestSupportForStreaming();
#endif /* ENABLE_FACTORY_CARD_STREAMING_SUPPORT */

        VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_InitDrmSupport",
                 "Sending DSAM Init status to App"));

        /* Send DSAM Initialization status to App */
        VGDRM_Support_SendDSAMInitStatusToApp(dsam_init_status);

#ifdef ENABLE_PROXIMITY_SUPPORT
        /*Retrive the ACTIVATION status if activation notification is missed*/
        status = VGDRM_CheckActivationStatusUpdate();
        if(status == VGDRM_DRMA_STATUS_ACTIVATED)
        {
            VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_InitDrmSupport",
                     "VGDRM_CheckActivationStatusUpdate status is ACTIVE"));
            status = OK;
        }
        else
        {
            VGSS_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_InitDrmSupport",
                     "VGDRM_CheckActivationStatusUpdate Activation status is NOT ACTIVE or ERROR in Fetching"));
            status = NOT_OK;
        }
#endif
    }
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_SendDSAMInitStatusToApp
 *  Description      : Sends DSAM initl status to App
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : none
 *
 ******************************************************************************/
static void VGDRM_Support_SendDSAMInitStatusToApp(VGDRM_DSAM_INIT_STATUS dsam_init_status)
{
    PL_VGDRM_DSAM_INIT_STATUS payload = {0};

    payload.dsam_init_status = dsam_init_status;

    /* Notify DSAM init status to APP */
    (void)CORE_PostApplicationEvent(EV_CADRM_DSAM_INIT_STATUS, &payload, sizeof(PL_VGDRM_DSAM_INIT_STATUS));
}


#ifdef ENABLE_PROXIMITY_SUPPORT
void VGDRM_Support_ActionUPnPFrameworkInit(void)
{
    f_upnp_framework_initialised = TRUE;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_ActionUPnPFrameworkInit", "Entry"));
    if (f_drm_support_initialised == TRUE)
    {
        CAPXM_Init(); /* CASM-PXM Initialization */
    }
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_ActionUPnPFrameworkInit", "Exit"));
}
#endif /* ENABLE_PROXIMITY_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_IsStbIPAddressAvailable
 *  Description      : Checks if IP Address is acquired by the STB
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : none
 *
 ******************************************************************************/
 BOOLEAN VGDRM_Support_IsStbIPAddressAvailable(void)
{
    return(f_sac_info.stb_ip_available);
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_DestroyAllObjects
 *  Description      : Destroys Activation and session objects
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : none
 *
 ******************************************************************************/
void VGDRM_Support_DestroyAllObjects(void)
{
    VGC_DSAM_STATUS dsam_status = VGC_DSAM_STATUS_FAIL;

    /* Destroy the DSAM Activation Object */
    VGDRM_Support_DestroyActivationObj();

    dsam_status = VGC_DSAM_Term();
    if(dsam_status != VGC_DSAM_STATUS_OK)
    {
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_DestroyAllObjects",
                 "VGC_DSAM_Term failed, status=0x%x", dsam_status));
    }
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_IsSecureGatewayURIAvailable
 *  Description      : Checks whether secure gateway address and portnumber is available with CASM
 *
 *  Parameters     : none
 *  Changes         : f_sac_info
 *  Returns          : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN VGDRM_Support_IsSecureGatewayURIAvailable(void)
{
    return(f_sac_info.sgw_uri_available);
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_CacheSACErrorCode
 *  Description      : Gets the SAC status
 *
 *  Parameters     : sac_error
 *  Changes         : f_sac_info
 *  Returns          : None
 *
 ******************************************************************************/
void VGDRM_Support_CacheSACErrorCode(VGDRM_SAC_STATUS sac_error)
{
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_CacheSACErrorCode",
              "sac_error = 0x%x", sac_error));
    f_sac_info.sac_status = sac_error;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_GetSACErrorCode
 *  Description      : Gets the SAC status
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : VGDRM_SAC_STATUS
 *
 ******************************************************************************/
VGDRM_SAC_STATUS VGDRM_Support_GetSACErrorCode(void)
{
    return(f_sac_info.sac_status);
}

/*******************************************************************************
 *
 *  Function Name : CA_SetSGWURI
 *  Description      : Sets the Secure gateway URI to the casm and posts event to casm to check whether SAC can be
 *                          established
 *
 *  Parameters     : ca_sgw_info
 *  Changes         : f_sac_info
 *  Returns          : none
 *
 ******************************************************************************/
void CA_SetSGWURI(CA_SGW_SERVER_INFORMATION_EX *ca_sgw_info)
{
    STATUS status = OK;

    if(ca_sgw_info != NULL)
    {
        status = (STATUS)SendCasmEvent(CA_EV_VG_SET_SGW_ADDRESS, ca_sgw_info, sizeof(CA_SGW_SERVER_INFORMATION_EX));
        if(status != OK)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_SetSGWURI",
                    "Sending CA_EV_VG_SET_SGW_ADDRESS failed"));
        }
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_SetSGWURI", "SGW URI Info is not available"));
    }
}

#ifdef ENABLE_PROXIMITY_SUPPORT
/*******************************************************************************
 *
 *  Function Name : CA_UPNPFrameworkInitialized
 *  Description      : This API will be called once UPNP module is initialized.
 *                          This will post event to CASM indicating the same.
 *
 *  Parameters     : none
 *  Returns          : none
 *
 ******************************************************************************/
void CA_UPNPFrameworkInitialized(void)
{
    STATUS status = OK;

    status = (STATUS)SendCasmEvent(CA_EV_NAV_INIT_STATUS, NULL, 0);
    if(status != OK)
    {
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CA_UPNPFrameworkInitialized",
                     "Sending CA_EV_NAV_INIT_STATUS failed"));
    }
}
#endif /* ENABLE_PROXIMITY_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_DSAM_SetConnectionProperties
 *  Description      : Sets the SGW Server URL and Port with DSAM
 *
 *  Parameters     : none
 *  Changes         : none
 *  Returns          : void
 *
 ******************************************************************************/
STATUS VGDRM_Support_DSAM_SetConnectionProperties(void)
{
    uint32_t obj_handle = VGC_DSAM_INVALID_OBJECT_HANDLE;
    USHORT server_port = 0;
    VGC_DSAM_STATUS dsam_status = VGC_DSAM_STATUS_FAIL;
    STATUS status = OK;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "-> VGDRM_Support_DSAM_SetConnectionProperties",
             "Entry"));

    server_port = (USHORT)atoi((const char *)f_sac_info.sgw_uri.port);

    VGDRM_Support_GetActivationObjectHandle(&obj_handle);

    if(obj_handle != VGC_DSAM_INVALID_OBJECT_HANDLE )
    {
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_DSAM_SetConnectionProperties",
                 "f_sac_info.sgw_uri.server = %s, server_port = %d", f_sac_info.sgw_uri.server, server_port));

        dsam_status = VGC_DSAM_Activation_SetConnectionProperties(obj_handle,
                                                                VGC_DEFAULT_AUTHENTICATION_URL_TYPE,
                                                                f_sac_info.sgw_uri.server,
                                                                server_port,
                                                                (const uint8_t *)VG_TARGET_SERVER);
        if(dsam_status != VGC_DSAM_STATUS_OK)
        {
            status = NOT_OK;
            CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_DSAM_SetConnectionProperties",
                      "VGC_DSAM_Activation_SetConnectionProperties failed, dsam_status = %#X", dsam_status));
        }
    }
    else
    {
        /* Invalid activation object handle */
        status = NOT_OK;
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "VGDRM_Support_DSAM_SetConnectionProperties",
                  "activation_obj_handle is invalid!!! obj_handle = %#X", obj_handle));
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "<- VGDRM_Support_DSAM_SetConnectionProperties",
             "status = %d", status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_GetSGWURI
 *  Description      : get the Secure gateway URI from the cached SAC data strucures
 *
 *  Parameters     : sgw_uri
 *  Changes         : sgw_uri
 *  Returns          : none
 *
 ******************************************************************************/
void VGDRM_Support_GetSGWURI(SGW_SERVER_DETAILS *sgw_uri)
{
    strncpy((char *)sgw_uri->server, (const char *)f_sac_info.sgw_uri.server, sizeof(sgw_uri->server));
    strncpy((char *)sgw_uri->port, (const char *)f_sac_info.sgw_uri.port, sizeof(sgw_uri->port));

    CASM_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "VGDRM_Support_GetSGWURI", "Server=%s Port=%s",
                                                                        sgw_uri->server,
                                                                        sgw_uri->port));
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_SetSGWURI
 *  Description      : set the Secure gateway URI from the OCT.
 *
 *  Parameters     : payload
 *  Changes         : sgw_uri
 *  Returns          : none
 *
 ******************************************************************************/
void VGDRM_Support_SetSGWURI(void * payload)
{
    CA_SGW_SERVER_INFORMATION_EX *ca_sgw_info = (CA_SGW_SERVER_INFORMATION_EX *)payload;

    strncpy((char *)f_sac_info.sgw_uri.server, (const char *)ca_sgw_info->server, sizeof(ca_sgw_info->server));
    strncpy((char *)f_sac_info.sgw_uri.port, (const char *)ca_sgw_info->port, sizeof(ca_sgw_info->port));
    f_sac_info.sgw_uri_available = TRUE;
    CASM_DBG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "CA_SetSGWURI", "Server=%s Port=%s",
                                                                f_sac_info.sgw_uri.server,
                                                                f_sac_info.sgw_uri.port));
}
/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_ConvertSACStatusToCoreStatus
 *  Description      : Gets the DRM object status and converts it to the status to be sent to CORE
 *
 *  Parameters     : sac_status
 *  Changes         : none
 *  Returns          : SAC_STATUS
 *
 ******************************************************************************/
SAC_STATUS VGDRM_Support_ConvertSACStatusToCoreStatus(VGDRM_SAC_STATUS sac_status)
{
    SAC_STATUS ret_status = SAC_STATUS_OK;

    switch(sac_status)
    {
        case VGDRM_SAC_STATUS_OK:
            ret_status = SAC_STATUS_OK;
            break;
        case VGDRM_SAC_STATUS_USER_CREDENTIALS_ERROR:
            ret_status = SAC_STATUS_USER_CREDENTIALS_ERROR;
            break;
        case VGDRM_SAC_STATUS_COMMUNICATION_ERROR:
            ret_status = SAC_STATUS_COMMUNICATION_ERROR;
            break;
        case VGDRM_SAC_STATUS_INVALID_CREDENTIALS_ERROR:
            ret_status = SAC_STATUS_INVALID_CREDENTIALS_ERROR;
            break;
        case VGDRM_SAC_STATUS_SECURITY_ERROR:
            ret_status = SAC_STATUS_SECURITY_ERROR;
            break;
        case VGDRM_SAC_STATUS_DEVICE_PROBLEM_ERROR:
            ret_status = SAC_STATUS_DEVICE_PROBLEM_ERROR;
            break;
        case VGDRM_SAC_STATUS_NUM_OF_DEVICES_EXCEED_ERROR:
            ret_status = SAC_STATUS_NUM_OF_DEVICES_EXCEED_ERROR;
            break;
        case VGDRM_SAC_STATUS_SERVER_ERROR:
            ret_status = SAC_STATUS_SERVER_ERROR;
            break;
        case VGDRM_SAC_STATUS_SEC_DEVICE_ERROR:
            ret_status = SAC_STATUS_SECURITY_DEVICE_ERROR;
            break;
        case VGDRM_SAC_STATUS_TIMEOUT_ERROR:
            ret_status = SAC_STATUS_SERVER_TIMEOUT_ERROR;
            break;
        /* ULive01952785 */
        case VGDRM_SAC_STATUS_OUT_OF_RESOURCES:
            ret_status = SAC_STATUS_OUT_OF_RESOURCES;
            break;
        case VGDRM_SAC_STATUS_SERVER_BUSY:
            ret_status = SAC_STATUS_SERVER_BUSY;
            break;
        case VGDRM_SAC_STATUS_CHECK_ACTIVATION:
            ret_status = SAC_STATUS_CHECK_ACTIVATION;
            break;
        case VGDRM_SAC_STATUS_DOWN:
            ret_status = SAC_STATUS_DOWN;
            break;
        case VGDRM_SAC_STATUS_UNKNOWN_ERROR:
        default:
            ret_status = SAC_STATUS_UNKNOWN_ERROR;
            break;
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_ConvertSACStatusToCoreStatus",
             "SAC status returned to CORE = 0x%x", ret_status));

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_ConvertDRMSessionStatusToAPPStatus
 *  Description      : Converts VG DRM error status to Application error status
                            1. If below flags are set then VG_SAC_UNKNOWN_ERROR is informed to Application
                                VGC_DRM_SESSION_STATUS_FLAGS_SEC_DEVICE_ERROR
                                VGC_DRM_SESSION_STATUS_FLAGS_TIMEOUT_ERROR

                            2. If below flag is set then actual error is checked at informed to app.
                                VGC_DRM_SESSION_STATUS_FLAGS_ERROR
 *  Parameters     : status_flags
 *  Changes         : none
 *  Returns          : VG_SAC_ERROR_TYPE
 *
 ******************************************************************************/
VGDRM_SAC_STATUS VGDRM_Support_ConvertDRMSessionStatusToAPPStatus(ULONG status_flags)
{
    VGDRM_SAC_STATUS sac_status = VGDRM_SAC_STATUS_UNKNOWN_ERROR;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_ConvertDRMSessionStatusToAPPStatus",
             "SAC Status received from VGDRM = %#X", status_flags));

    do
    {
        /*lint -e655*/
        if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_FLAGS_OK))
        {
            sac_status = VGDRM_SAC_STATUS_OK;
            /* No Need to check further as DRM status is set to success */
            break;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_FLAGS_USR_CRED_ERROR))
        {
            sac_status = VGDRM_SAC_STATUS_USER_CREDENTIALS_ERROR;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_FLAGS_COM_ERROR))
        {
            sac_status = VGDRM_SAC_STATUS_COMMUNICATION_ERROR;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_FLAGS_INVALID_CRED_ERROR))
        {
            sac_status = VGDRM_SAC_STATUS_INVALID_CREDENTIALS_ERROR;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_FLAGS_SECURITY_ERROR))
        {
            sac_status = VGDRM_SAC_STATUS_SECURITY_ERROR;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_FLAGS_DEVICE_PROBLEM))
        {
            sac_status = VGDRM_SAC_STATUS_DEVICE_PROBLEM_ERROR;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_FLAGS_NUM_OF_DEVICES_EXCEED))
        {
            sac_status = VGDRM_SAC_STATUS_NUM_OF_DEVICES_EXCEED_ERROR;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_SERVER_ERROR))
        {
            sac_status = VGDRM_SAC_STATUS_SERVER_ERROR;
        }
        if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_FLAGS_SEC_DEVICE_ERROR))
        {
            sac_status = VGDRM_SAC_STATUS_SEC_DEVICE_ERROR;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_FLAGS_TIMEOUT_ERROR))
        {
            sac_status = VGDRM_SAC_STATUS_TIMEOUT_ERROR;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_OUT_OF_RESOURCES))
        {
            sac_status = VGDRM_SAC_STATUS_OUT_OF_RESOURCES;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_SERVER_BUSY))
        {
            sac_status = VGDRM_SAC_STATUS_SERVER_BUSY;
        }

        /* ULive01952785-[CASM self raised] Adding more SAC statuses */
        if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_CHECK_ACTIVATION))
        {
            sac_status = VGDRM_SAC_STATUS_CHECK_ACTIVATION;
        }

        /*lint +e655*/
    }while(0);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_ConvertDRMSessionStatusToAPPStatus",
		      "SAC Status returned to App = %#X", sac_status));

    return sac_status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_ConvertDRMSessionStatusToClientStatus
 *  Description      : Converts VG DRM error status to Client status
 *
 *  Parameters     : status_flags
 *  Changes         : none
 *  Returns          : VGDRM_CLIENT_SAC_STATUS
 *
 ******************************************************************************/
VGDRM_CLIENT_SAC_STATUS VGDRM_Support_ConvertDRMSessionStatusToClientStatus(ULONG status_flags)
{
    VGDRM_CLIENT_SAC_STATUS sac_status = VGDRM_CLIENT_SAC_STATUS_ERROR;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_ConvertDRMSessionStatusToClientStatus",
		     "SAC Status received from VGDRM = 0x%x", status_flags));

    do
    {
        /*lint -e655*/
        if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_FLAGS_OK))
        {
            sac_status = VGDRM_CLIENT_SAC_STATUS_OK;
            /* No Need to check further as DRM status is set to success */
            break;
        }

        if(VGC_DRM_SESSION_STATUS_FLAGS_ERROR == status_flags)
        {
            sac_status = VGDRM_CLIENT_SAC_STATUS_ERROR;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_FLAGS_USR_CRED_ERROR))
        {
            sac_status = VGDRM_CLIENT_SAC_STATUS_USER_CREDENTIALS_ERROR;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_FLAGS_COM_ERROR))
        {
            sac_status = VGDRM_CLIENT_SAC_STATUS_COMMUNICATION_ERROR;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_FLAGS_INVALID_CRED_ERROR))
        {
            sac_status = VGDRM_CLIENT_SAC_STATUS_INVALID_CREDENTIALS_ERROR;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_FLAGS_DEVICE_PROBLEM))
        {
            sac_status = VGDRM_CLIENT_SAC_STATUS_DEVICE_PROBLEM_ERROR;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_FLAGS_NUM_OF_DEVICES_EXCEED))
        {
            sac_status = VGDRM_CLIENT_SAC_STATUS_NUM_OF_DEVICES_EXCEED_ERROR;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_FLAGS_SECURITY_ERROR))
        {
            sac_status = VGDRM_CLIENT_SAC_STATUS_SECURITY_ERROR;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_SERVER_ERROR))
        {
            sac_status = VGDRM_CLIENT_SAC_STATUS_SERVER_ERROR;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_FLAGS_SEC_DEVICE_ERROR))
        {
            sac_status = VGDRM_CLIENT_SAC_STATUS_SEC_DEVICE_ERROR;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_FLAGS_TIMEOUT_ERROR))
        {
            sac_status = VGDRM_CLIENT_SAC_STATUS_TIMEOUT_ERROR;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_OUT_OF_RESOURCES))
        {
            sac_status = VGDRM_CLIENT_SAC_STATUS_OUT_OF_RESOURCE;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_SERVER_BUSY))
        {
            sac_status = VGDRM_CLIENT_SAC_STATUS_SERVER_BUSY;
        }

#if (defined ENABLE_MEDIA_GATEWAY_CLIENT || defined ENABLE_MEDIA_GATEWAY)
        if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_FLAGS_HOME_NETWORK_ERROR))
        {
            sac_status = VGDRM_CLIENT_SAC_STATUS_ERROR;
        }
#endif
        /*lint +e655*/
    }while(FALSE);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_ConvertDRMSessionStatusToClientStatus",
               "SAC Status returned to Client = 0x%x", sac_status));
    return sac_status;
}

#if (defined ENABLE_DRM_CRYPTO_HANDLING  && defined VG_SESSION_SUPPORT)
/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_ConvertVGSessionViewingStatusToAppStatus
 *  Description      : Gets the VGSession License status and converts into status to be sent to APP
 *
 *  Parameters     : status_flags
 *  Changes         : none
 *  Returns          : ULONG
 *
 ******************************************************************************/
ULONG VGDRM_Support_ConvertVGSessionViewingStatusToAppStatus(ULONG status_flags)
{
    ULONG license_status = VGC_DRM_LICENSE_STATUS_FLAGS_ERROR;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_ConvertVGSessionViewingStatusToAppStatus",
                        "License status_flags = 0x%x", status_flags));

    do
    {
        if(IS_STATUS_SET(status_flags, VGC_DRM_LICENSE_STATUS_FLAGS_READY))
        {
            license_status = CADRM_LICENSE_STATUS_FLAGS_READY;
            /* check further as there may be errors as well */
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_LICENSE_STATUS_FLAGS_LOCALIZ_NOT_ALLOWED))
        {
            license_status |= CADRM_LICENSE_STATUS_FLAGS_FLAGS_LOCALIZ_NOT_ALLOWED;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_LICENSE_STATUS_FLAGS_SECDE_OR_CONT_NOT_ENTIL))
        {
            license_status |= CADRM_LICENSE_STATUS_FLAGS_CONTENT_NOT_ENTITLED;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_LICENSE_STATUS_FLAGS_ENTIL_EXPIRED))
        {
            license_status |= CADRM_LICENSE_STATUS_FLAGS_ENTITLEMENT_EXPIRED;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_LICENSE_STATUS_FLAGS_ONLINE_REQUIRED))
        {
            license_status |= CADRM_LICENSE_STATUS_FLAGS_ONLINE_REQUIRED;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_LICENSE_STATUS_FLAGS_COM_ERROR))
        {
            license_status |= CADRM_LICENSE_STATUS_FLAGS_COM_ERROR;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_LICENSE_STATUS_FLAGS_SERVER_ERROR))
        {
            license_status |= CADRM_LICENSE_STATUS_FLAGS_SERVER_ERROR;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_LICENSE_STATUS_FLAGS_CA_ERROR))
        {
            license_status |= CADRM_LICENSE_STATUS_FLAGS_CA_ERROR;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_LICENSE_STATUS_FLAGS_PLAYBACK_NOT_ALLOWED))
        {
            license_status |= CADRM_LICENSE_STATUS_FLAGS_PLAYBACK_NOT_ALLOWED;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_LICENSE_STATUS_FLAGS_DOMAIN_ERROR))
        {
            license_status |= CADRM_LICENSE_STATUS_FLAGS_DOMAIN_ERROR;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_LICENSE_STATUS_FLAGS_INVALID_ENC_SCHEME))
        {
            license_status |= CADRM_LICENSE_STATUS_FLAGS_INVALID_ENCRYPTION_SCHEME;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_LICENSE_STATUS_FLAGS_MISSING_SUBLICENSE))
        {
            license_status |= CADRM_LICENSE_STATUS_FLAGS_MISSING_SUBLICENSE;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_LICENSE_STATUS_FLAGS_INVALID_TEMPLATE))
        {
            license_status |= CADRM_LICENSE_STATUS_FLAGS_INVALID_TEMPLATE;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_LICENSE_STATUS_FLAGS_ACCESS_DENIAL))
        {
            license_status |= CADRM_LICENSE_STATUS_FLAGS_ACCESS_DENIAL;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_LICENSE_STATUS_FLAGS_CDN_ERROR))
        {
            license_status |= CADRM_LICENSE_STATUS_FLAGS_CDN_ERROR;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_LICENSE_STATUS_FLAGS_CONCURRENCY_ALERT))
        {
            license_status |= CADRM_LICENSE_STATUS_FLAGS_CONCURRENCY_ALERT;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_LICENSE_STATUS_FLAGS_TEMPLATE_NOT_AVAILABLE))
        {
            license_status |= CADRM_LICENSE_STATUS_FLAGS_TEMPLATE_NOT_AVAILABLE;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_LICENSE_STATUS_FLAGS_SEC_DEVICE_ERROR))
        {
            license_status |= CADRM_LICENSE_STATUS_FLAGS_SEC_DEVICE_ERROR;
        }

        if(IS_STATUS_SET(status_flags,  VGC_DRM_LICENSE_STATUS_FLAGS_REDISTRIBUTION_NOT_ALLOWED))
        {
            license_status |= CADRM_LICENSE_STATUS_FLAGS_REDISTRIBUTION_NOT_ALLOWED;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_LICENSE_STATUS_FLAGS_LAUNCH_SDLL_FAIL))
        {
            license_status |= CADRM_LICENSE_STATUS_FLAGS_LAUNCH_SDLL_FAIL;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_LICENSE_STATUS_FLAGS_DRMS_REFUSE_CREATE_SDLL))
        {
            license_status |= CADRM_LICENSE_STATUS_FLAGS_DRMS_REFUSE_CREATE_SDLL;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_LICENSE_STATUS_FLAGS_SDLL_SESSION_TIMEOUT))
        {
            license_status |= CADRM_LICENSE_STATUS_FLAGS_SDLL_SESSION_TIMEOUT;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_LICENSE_STATUS_FLAGS_BAD_SESSION_STATUS))
        {
            license_status |= CADRM_LICENSE_STATUS_FLAGS_BAD_SESSION_STATUS;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_LICENSE_STATUS_FLAGS_CONCURRENCY_REFUSED))
        {
            license_status |= CADRM_LICENSE_STATUS_FLAGS_CONCURRENCY_REFUSED;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_LICENSE_STATUS_FLAGS_3RD_PARTY_SERVER_ERROR))
        {
            license_status |= CADRM_LICENSE_STATUS_FLAGS_3RD_PARTY_SERVER_ERROR;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_LICENSE_STATUS_FLAGS_MISSING_ACTIVATION_DATA))
        {
            license_status |= CADRM_LICENSE_STATUS_FLAGS_MISSING_ACTIVATION_DATA;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_LICENSE_STATUS_FLAGS_NO_DEVICE_ERROR))
        {
            license_status |= CADRM_LICENSE_STATUS_FLAGS_NO_DEVICE_ERROR;
        }

        if(IS_STATUS_SET(status_flags, VGC_DRM_SESSION_STATUS_FLAGS_TIMEOUT_ERROR))
        {
            license_status |= CADRM_LICENSE_STATUS_FLAGS_CONTENT_NOT_ENTITLED;
        }

    }while(FALSE);

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_ConvertVGSessionViewingStatusToAppStatus",
                                                                                    "license_status=%x", license_status));
    return license_status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_Support_SendDRMViewingStatusToApp
 *  Description      : Sends DRM Viewing status obtained from VG Session to App
 *
 *  Parameters     : Status Object handle, status flag
 *  Changes         :
 *  Returns          : void
 *
 ******************************************************************************/
void VGDRM_Support_SendDRMViewingStatusToApp(ULONG drm_viewing_status, ULONG ca_viewing_status,
                                             ULONG xconnection, DVB_EVENT_REF event_ref)
{
    PL_CADRM_VIEWING_STATUS pl_cadrm_viewing_status;

    memset(&pl_cadrm_viewing_status, 0x00, sizeof(PL_CADRM_VIEWING_STATUS));

    pl_cadrm_viewing_status.generic_event_ref.type = CADRM_EVENT_REF_TYPE_DVB_EVENT;
    pl_cadrm_viewing_status.xconnection = (void *)xconnection;
    pl_cadrm_viewing_status.entitlement_status = 0x0;
    pl_cadrm_viewing_status.entitlement_type = 0x0;
    pl_cadrm_viewing_status.extra_authorisation= 0x0;
    pl_cadrm_viewing_status.master_slave_status = 0x0;
    pl_cadrm_viewing_status.stream_types = 0x0;
    pl_cadrm_viewing_status.ca_service_id = 0x0;

    pl_cadrm_viewing_status.generic_event_ref.event_ref.dvb_ref.event_id = 0;
    pl_cadrm_viewing_status.generic_event_ref.event_ref.dvb_ref.transport_stream_id = event_ref.transport_stream_id;
    pl_cadrm_viewing_status.generic_event_ref.event_ref.dvb_ref.original_network_id = event_ref.original_network_id;
    pl_cadrm_viewing_status.generic_event_ref.event_ref.dvb_ref.service_id = event_ref.service_id;

    /*To differentiate between CA and DRM viewing status*/
    pl_cadrm_viewing_status.encryption_type = CADRM_ENCRYPTION_TYPE_DRM;

    pl_cadrm_viewing_status.viewing_problem_drm[0] = drm_viewing_status;
    pl_cadrm_viewing_status.viewing_problem_ca[0] = ca_viewing_status;

    VGSS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VGDRM_Support_SendDRMViewingStatusToApp",
            "EV_CADRM_VIEWING_STATUS: xconnection=%d, encryption_type=%d drm viewing_status=%d ca_viewing_status %d",
            xconnection, pl_cadrm_viewing_status.encryption_type, drm_viewing_status, ca_viewing_status));

    /* Notify DRM Viwing status to APP */
    CaOsEventSendToApp(EV_CADRM_VIEWING_STATUS, &pl_cadrm_viewing_status, sizeof(PL_CADRM_VIEWING_STATUS));
}

#endif /*(defined ENABLE_DRM_CRYPTO_HANDLING  && defined VG_SESSION_SUPPORT)*/

