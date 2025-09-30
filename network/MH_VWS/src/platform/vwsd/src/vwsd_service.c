/*****************************************************************************
*  Copyright (c) 2015  : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : Evolution
*  Task/Module Name         : VSOAPI device
*  File Name                : vwsd_service.c
*  Author                       : Senthil Nathan D
*  Originated               : 02/04/2015
*
*  Description              : Calls related to service start / stop and service actions
*
*
******************************************************************************/
#include "system_common.h"
#include "systemconfig.h"
#include "systemconfig_common.h"
#include "systemutil_xml.h"
#include "systemitc_api.h"

#include <stdio.h>
#include <string.h>
#include "systemutil_common.h"
#include "vwsd_common.h"
#include "vwsd_service.h"
#include "vwsd.h"
#include "vwsd_task.h"

#include "upnp_mgr.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e553 */

#define VIDEOSCAPE_URL_SIZE  (200U)

#define IPV4_ADDRESS_STRING_LENGTH         (20)

VWSD_DATA  g_vwsd_data;

/*--------------------------------------------
             VWSD_HandleCreateService
--------------------------------------------*/
/*!
    \brief
         Call to create the VWSD service.
        Creates the Device
        Creates the service
        Enables the device

    \param[in] void
    \return VWSD_SERVICE_STATUS_OK / VWSD_SERVICE_STATUS_NOT_OK
*/

VWSD_STATUS VWSD_HandleCreateService(void)
{
    VWSD_STATUS               status  = VWSD_SERVICE_STATUS_NOT_OK;
    VWSD_DIAG_LOG_FN_ENTRY(("VWSD_HandleStartService"));

    if(SSM_STATUS_OK != SSM_UPNP_Device_CreateEx(SSM_UPNP_DeviceType_Videoscape, &g_vwsd_data.server_device_handle))
    {
        VWSD_DIAG_LOG_ERROR(("Failed to create media device server"));
    }
    else if(SSM_STATUS_OK != SSM_UPNP_Device_CreateServiceEx(g_vwsd_data.server_device_handle,
                                                           VWS_DEVICE_SERVICE_DESC_FILE,
                                                           VWS_SERVICE_DOMAIN,
                                                           VWS_SERVICE_NAME,
                                                           (uint8_t)VWS_DEVICE_VERSION,
                                                           &g_vwsd_data.server_service_handle))
    {
        VWSD_DIAG_LOG_ERROR(("Failed to create remote UI service."));
    }
    else
    {
        VWSD_DIAG_LOG_INFO(("UPnP remote UI service configured"));
        status = VWSD_SERVICE_STATUS_OK;
    }

    VWSD_DIAG_LOG_FN_EXIT((status));
    return status;
}


/*--------------------------------------------
             VWSD_HandleDestroyService
--------------------------------------------*/
/*!
    \brief
         Call to Destroy the VWSD service.
        Disable the Device
        Destroy the service
    \param[in] void
    \return VWSD_SERVICE_STATUS_OK / VWSD_SERVICE_STATUS_NOT_OK
*/

VWSD_STATUS VWSD_HandleDestroyService(void)
{
    VWSD_STATUS ret_status = VWSD_API_STATUS_NOT_IMPLEMENTED;

    VWSD_DIAG_LOG_FN_ENTRY(("VWSD_HandleStopService"));

	/*TO DO*/

    VWSD_DIAG_LOG_FN_EXIT((ret_status));
    return ret_status;
}

/*--------------------------------------------
             VWSD_StartService
--------------------------------------------*/
/*! CQ 1257882
    \brief
         VWSD_StartService starts the VWSD service by enabling the device

    \param None
    \return VWSD_SERVICE_STATUS_OK / VWSD_SERVICE_STATUS_NOT_OK
*/
VWSD_STATUS VWSD_StartService(void)
{
    VWSD_STATUS ret_status = VWSD_SERVICE_STATUS_OK;

    VWSD_DIAG_LOG_FN_ENTRY(("VWSD_StartService"));

    if (g_vwsd_data.device_enabled == false)
    {
        if (SSM_STATUS_OK != SSM_UPNP_Device_Enable(
                             g_vwsd_data.server_device_handle,
                             SSM_UPNP_DEFAULT_EXPIRY_TIME ))
        {
            VWSD_DIAG_LOG_ERROR(("SSM_UPNP_Device_Enable failed !!!"));

            ret_status = VWSD_SERVICE_STATUS_NOT_OK;
        }
        else
        {
            g_vwsd_data.device_enabled = true;
        }
    }
    VWSD_DIAG_LOG_FN_EXIT((ret_status));

    return ret_status;
}

/*--------------------------------------------
             VWSD_SopService
--------------------------------------------*/
/*! CQ 1257882
    \brief
         VWSD_StartService stops the VWSD service by disabling the device

    \param None
    \return VWSD_SERVICE_STATUS_OK / VWSD_SERVICE_STATUS_NOT_OK
*/

VWSD_STATUS VWSD_StopService(void)
{
    VWSD_STATUS ret_status = VWSD_SERVICE_STATUS_OK;

    VWSD_DIAG_LOG_FN_ENTRY(("VWSD_StopService"));

    if (g_vwsd_data.device_enabled == true)
    {
        if (SSM_STATUS_OK != SSM_UPNP_Device_Disable(
                             g_vwsd_data.server_device_handle))
        {
            VWSD_DIAG_LOG_ERROR(("SSM_UPNP_Device_Disable failed !!!"));

            ret_status = VWSD_SERVICE_STATUS_NOT_OK;
        }
        else
        {
            g_vwsd_data.device_enabled = false;
        }
    }

    VWSD_DIAG_LOG_FN_EXIT((ret_status));

    return ret_status;
}

SYSTEM_STATUS VWSD_API_SetVideoScapeURL(void)
{
    char ip_address_string[IPV4_ADDRESS_STRING_LENGTH] = {0}; /* IPv4 address only supported */
    SYSTEM_STATUS status = VWSD_API_STATUS_OK;
    char control_URL[VIDEOSCAPE_URL_SIZE]={0};
    SYSTEMSTRING_Handle sys_string_hdl = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639 lang = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
    ULONG vws_Port_Num = 0;
    char uri_prefix[VWSD_MAX_CONFIG_LENGTH] = {0};

    VWSD_DIAG_LOG_FN_ENTRY(("VWSD_API_SetVideoScapeURL"));

    status = UPNP_MGR_GetIPv4AddressAsString(ip_address_string);
    if(status == OK)
    {
        status =  VWSD_GetPortNum(&vws_Port_Num);
    }

#ifdef ENABLE_REF_API_SUPPORT
    if(status == OK)
    {
        status =  VWSD_GetRefUriPrefix(uri_prefix);
    }
#else
    if(status == OK)
    {
        status = VWSD_GetUpmUriPrefix(uri_prefix);
    }
#endif
    if(status == OK)
    {
        (void)snprintf(control_URL,VIDEOSCAPE_URL_SIZE, "http://%s:%d%s",ip_address_string,vws_Port_Num,uri_prefix);

        if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create((const uint8_t *)control_URL,
            strlen(control_URL),
            SYSTEMSTRING_ENCODING_UTF8,
            lang,
            true,
            &sys_string_hdl))
        {
            VWSD_DIAG_LOG_ERROR(("Failed to create SYSTEMSTRING %s",control_URL));
            status = VWSD_API_STATUS_NOT_OK;
        }
        else
        {
            SSM_UPNP_SetDeviceProperty(SSM_UPNP_DevicePropertyType_VideoscapeURL, sys_string_hdl);
            (void)SYSTEMSTRING_Destroy(sys_string_hdl);
            status = VWSD_API_STATUS_OK;
        }

    }
    else
    {
        VWSD_DIAG_LOG_ERROR(("VWSD_API_SetVideoScapeURL  failed !!!"));
        status = VWSD_API_STATUS_NOT_OK;
    }

    VWSD_DIAG_LOG_FN_EXIT((status));
    return status;
}

