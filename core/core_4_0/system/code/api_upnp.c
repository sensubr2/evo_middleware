/*****************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  Core
*  Task/Module Name    :  System
*  File Name           :  api_upnp.c
*  Author              :  Madhusudhan Nagaraju
*  Originated          :  20/02/2012
*
*  Description         :  This file has the implementation for the UPNP related interfaces
*
******************************************************************************/
#include <stdint.h>
#include "type.h"
#include "apitype.h"
#include "api_upnp.h"
#if defined(ENABLE_REMOTE_UI_SERVICE) || defined(ENABLE_VWS_SUPPORT) || defined (ENABLE_UPNP_MEDIASERVER) || defined(ENABLE_UPNP_MEDIARENDERER) || defined(ENABLE_BG_UPNP_OPERATION) || defined(ENABLE_MEDIA_GATEWAY)
#include "upnp_mgr.h"
#endif
#ifdef ENABLE_UPNP_MEDIASERVER
#include "ums_dm_mw_if.h"
#endif

#if (defined(ENABLE_MEDIA_EXTENDER) || defined(ENABLE_MR_DVR_CLIENT) || defined(ENABLE_MR_DVR_CLIENT_PH2) || defined(ENABLE_MEDIA_GATEWAY_CLIENT) || defined(ENABLE_BG_UPNP_OPERATION))
#define ENABLE_NAVIGATOR_SERVICES   1
#else
#define ENABLE_NAVIGATOR_SERVICES   0
#endif

#ifdef MRDVR_SRS_CLIENT

#include "parambagtypes.h"
#include "parambagapi.h"
#include "navitypes.h"
#include "naviapi.h"

#endif /* MRDVR_SRS_CLIENT */

/******************************************************************************
 * Function: APIUpnpFreePayloadBuffer
 ******************************************************************************/
 /*!
 *
 * \brief      API which frees the buffer allocated for the payload by UPNP Mgr
 *
 * \param[in]  payload_buffer - Pointer to the payload buffer
 *
 *
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Invalid Parameter passed
 *             NOT_OK - Failure
 ******************************************************************************/
STATUS APIUpnpFreePayloadBuffer(UBYTE *payload_buffer)
{
    STATUS status = NOT_OK;

/* Has to be enabled for UMR as well when it comes */
#if defined(ENABLE_UPNP_MEDIASERVER) || defined(ENABLE_UPNP_MEDIARENDERER)
    if (NULL != payload_buffer)
    {
        status = UPNP_MGR_MemoryFree(payload_buffer);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

/******************************************************************************
 * Function: APISetUpnpDeviceProperties
 ******************************************************************************/
 /*!
 *
 * \brief      API which is used to set the Device properties such as Device Name.
 *             Friendly name, Model Name etc
 *             These device properties shall be common for all the UPNP devices in the box
 * \param[in]  UPNP_SET_PROPERTY property - Structure having the property name and value to be set
 *
 *
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Invalid Parameter passed
 *             NOT_OK - Failure
 *             ILLEGAL_FEATURE - If the feature is not supported.
 ******************************************************************************/
STATUS APISetUpnpDeviceProperties(UPNP_SET_PROPERTY property)
{
    STATUS status = NOT_OK;

    /* It has to be enabled for UMR as well when it comes */
#if defined (ENABLE_UPNP_MEDIASERVER) || defined (ENABLE_REMOTE_UI_SERVICE) || defined(ENABLE_VWS_SUPPORT) || defined(ENABLE_UPNP_MEDIARENDERER) || defined(ENABLE_MEDIA_GATEWAY)
    status = UPNP_MGR_SetDeviceProperties(property);
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

/******************************************************************************
 * Function: APIControlUPnPServices
 ******************************************************************************/
 /*!
 *
 * \brief     This API is used to control the UPNP services that are currently running in the box.
 *            A serice can be either enabled or disabled when required.
 * \param[in]  UPNP_SERVICES enUPnPService - The UPNP service that has to be enabled/disabled
 *                                           This parameter can be OR'ed with multiple bits to perform the
 *                                           requested action on multiple services
 *             BOOLEAN enable_disable_flag - TRUE to enable the services requested in enUPnPService
 *                                           FALSE to disable the services requested in enUPnPService
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Invalid Parameter passed
 *             NOT_OK - Failure
 *             ILLEGAL_FEATURE - If the feature is not supported.
 ******************************************************************************/
STATUS APIControlUPnPServices (UPNP_SERVICES enUPnPService, BOOLEAN enable_disable_flag)
{
    STATUS status = NOT_OK;

    /* It has to be enabled for UMR as well when it comes */
#if defined (ENABLE_UPNP_MEDIASERVER) || defined (ENABLE_REMOTE_UI_SERVICE)|| defined(ENABLE_VWS_SUPPORT) || defined(ENABLE_UPNP_MEDIARENDERER) || defined(ENABLE_MEDIA_GATEWAY)
    status = UPNP_MGR_ControlUpnpServices(enUPnPService, enable_disable_flag);
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : APIUmsCdsSendActionReply
 *  Description   : Handles the response of a updateobject/destroyobject request from APP
 *  Parameters    : [In]response_desc - The pointer holding the response descriptor
 *
 *  Changes       : None
 *  Returns       : OK - On success
 *                  NOT_OK - On failure
 *                  ILLEGAL_PARAMETER - If invalid parameter is passed
 *                  ILLEGAL_FEATURE - If the feature is not supported
 ******************************************************************************/
STATUS APIUmsCdsSendActionReply(UBYTE *response_desc)
{
    STATUS status = NOT_OK;

#if defined (ENABLE_UPNP_MEDIASERVER) && defined (ENABLE_PVR_PLUGIN)
    if (NULL != response_desc)
    {
        status = UMS_DM_PLANNER_PLUGIN_HandleCDSResp(response_desc);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
#else
        status = ILLEGAL_FEATURE;
#endif

    return status;
}

/*******************************************************************************
*
*  Function Name : APIUmsCdsUpdatePVRMode
*  Description   : Updates the current STB pvr mode(UMS_PVR_MODE) to UMS
*  Parameters    : [In]*ums_pvr_mode - The pointer holding the STB pvr mode
*
*  Changes       : None
*  Returns       : OK - On success
*                  NOT_OK - On failure
*                  ILLEGAL_PARAMETER - If invalid parameter is passed
*                  ILLEGAL_FEATURE - If the feature is not supported
******************************************************************************/
STATUS APIUmsCdsUpdatePVRMode(UMS_PVR_MODE *ums_pvr_mode)
{
    STATUS status = NOT_OK;

#if defined (ENABLE_UPNP_MEDIASERVER) && defined (ENABLE_PVR_PLUGIN)
    
    if (NULL != ums_pvr_mode)
    {
        status = UMS_DM_PLANNER_PLUGIN_HandleCDSUpdate(UMS_CDS_UPDATE_PVR_MODE, (ULONG *)ums_pvr_mode);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
#else
        status = ILLEGAL_FEATURE;
#endif

    return status;
}


/******************************************************************************
 * Function: APIControlUpnpCPOperation
 ******************************************************************************/
 /*!
 *
 * \brief      This API interface allows caller to control UPNP Control Point
 *             operations through the command passed through given API interface.
 *             In the current use-case API supports following UPnP CP operations:
 *                      -	Device Discovery Start
 *                      -	Device Discovery Stop
 *
 * \param[in]  UPNP_CP_OPERATION*: Pointer to UPnP Client operation params
 *
 *
 * \return     OK       - API argument validation is completed and successfully
 *                        posted event to UPNP Manager Task to handle the given
 *                        UPnP CP Operation command.
 *             NOT_OK   - API Operation failed. Errors can be one of below:
 *                          - Failed to post event to UPNP Manager Task
 *                            (catastrophic scenario should not occur)
 *
 *             INVALID_PARAMETER - Passed invalid arguments in the API
 *
 *             ILLEGAL_FEATURE - If the feature is not supported
 ******************************************************************************/
STATUS APIControlUpnpCPOperation(UPNP_CP_OPERATION * upnp_cp_opr)
{/*CQ01461482*/
    STATUS status = ILLEGAL_PARAMETER;
#ifdef ENABLE_BG_UPNP_OPERATION
    status = UPNP_MGR_ControlUpnpCPOperation(upnp_cp_opr);
#else
    status = ILLEGAL_FEATURE;
#endif
    return status;
}

/******************************************************************************
 * Function: APIGetUpnpManagerStatus
 ******************************************************************************/
 /*!
 *
 * \brief     This API interface allows caller to get the UPNP readiness status
 *             This API will give upnp readiness status
 *
 *
 * \return     OK       - API argument validation is completed 
 *             NOT_OK  - API Operation failed. 
 *
 *             INVALID_PARAMETER - Passed invalid arguments in the API
 *
 *             ILLEGAL_FEATURE - If the feature is not supported
 ******************************************************************************/

STATUS APIGetUpnpManagerStatus(UPNP_STATUS *upnp_readiness_status)
{
    STATUS status = ILLEGAL_PARAMETER;

#if ENABLE_NAVIGATOR_SERVICES
    if(upnp_readiness_status != NULL)
    {
        status = UPNP_MGR_GetUpnpMgrStatus(upnp_readiness_status);        
    }   
#else
    status = ILLEGAL_FEATURE;
#endif

    return status;
}

/******************************************************************************
 * Function: APIRegisterForUpnpManagerStatus
 ******************************************************************************/
 /*!
 *
 * \brief     This API interface allows caller to get the UPNP readiness status
 *             This API will give UPNP readiness status in the callback
 *             
 *             callback will be given to client with UPNP_STATUS.
 *
 *
 * \return     OK        - API argument validation is completed and callback is ergistered successfully
 *               NOT_OK - API Operation failed. 
 *
 *             INVALID_PARAMETER - Passed invalid arguments in the API
 *
 *             ILLEGAL_FEATURE - If the feature is not supported
 ******************************************************************************/

STATUS APIRegisterForUpnpManagerStatus(UpnpMgrStatusCallBackFn callback_fn)
{
    STATUS status = ILLEGAL_PARAMETER;
    
#if ENABLE_NAVIGATOR_SERVICES
    if(callback_fn != NULL)
    {
        status = UPNP_MGR_RegisterForUpnpMGRStatus(callback_fn);
    }
#else
    status = ILLEGAL_FEATURE;
#endif
    return status;
}

