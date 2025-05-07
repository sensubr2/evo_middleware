/*****************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************/
/******************************************************************************
*
*  Project Name        :  core
*  Task/Module Name    :  swupgrade
*  File Name           :  api_dev_swupgrade.c
*  Author              :  Vasundhara Kamat
*
*  Description         :  Core interface to handle device SW upgrade
*                      :
*
******************************************************************************/
/******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.74  $$Author:   vasundhara kamat  $$Date:  apr 23 2018 15:16:56  $
*
******************************************************************************/
/* ANSI includes */

/* Gerneral includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "api_voice_recog.h"
#include "api_dev_swupgrade.h"
#include "apixdbg.h"

/* Intramodule includes */
#include "coretask.h"
#include "apievent.h"
#include "coredbg.h"
#include "voicerecogtask.h"
#include "swupgradeevent.h"

/******************************************************************************
 * Function: APIGetDeviceSWVersion
 ******************************************************************************/
/*!
 *
 * \brief      This API is to get the device software version
 *
 * \param[in]  SW_UPGRADE_DEVICE_INFO *device_info - SW upgrade device info like type of device
 *                                                    and device address
 *
 * \param[out] UBYTE *version - SW version string of SW_UPGRADE_VERSION_MAX_LEN
 *
 * \Return     returns the sw upgrade status SW_UPGRADE_API_STATUS
 ******************************************************************************/
 SW_UPGRADE_API_STATUS APIGetDeviceSWVersion(SW_UPGRADE_DEVICE *device_info,
                                             UBYTE *sw_version)
{
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
    STATUS post_status = NOT_OK;
    RDA_PL_SYNC_RETURN returned_payload = {0};
    SW_UPGRADE_PL_DEV_SW_VERSION payload = {NULL};
    ULONG ret_ev = 0;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetDeviceSWVersion", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ((device_info != NULL) && (sw_version != NULL) && (device_info->device_id != NULL))
    {
        payload.device_info = device_info;
        payload.sw_version = sw_version;

        post_status = OSQEasyPostSyncTimeout(&payload, sizeof(SW_UPGRADE_PL_DEV_SW_VERSION), VOICE_EV_QUEUE, APP_TASK, RDA_TASK,
                                SW_UPGRADE_EV_GET_DEV_SW_VERSION, &ret_ev, &returned_payload, sizeof(returned_payload),OS_NO_TIMEOUT);
        if (post_status == OK)
        {
            status = returned_payload.status;
        }
        else
        {
            status = SW_UPGRADE_STATUS_NOT_OK;
        }
    }
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetDeviceSWVersion", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    return (status);
}


/******************************************************************************
 * Function: APICreateSWUpgradeSession
 ******************************************************************************/
/*!
 *
 * \brief      This API is to create SW upgrade session
 * \param[in]  SW_UPGRADE_DEVICE_INFO *device_info - SW upgrade device info like
 *                        type of device and device address
 * \param[out] ULONG *session_id - SW upgrade session id
 *
 * \Return     returns the sw upgrade status SW_UPGRADE_API_STATUS
 ******************************************************************************/
 SW_UPGRADE_API_STATUS APICreateSWUpgradeSession(SW_UPGRADE_DEVICE *device_info,
                                                 ULONG *session_id)
{
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
    STATUS post_status = NOT_OK;
    RDA_PL_SYNC_RETURN returned_payload = {0};
    SW_UPGRADE_PL_CREATE_SESSION payload = {NULL};
    ULONG ret_ev = 0;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APICreateSWUpgradeSession", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ((device_info != NULL) && (session_id != NULL))
    {
        payload.device_info = device_info;
        payload.session_id = session_id;

        post_status = OSQEasyPostSyncTimeout(&payload, sizeof(SW_UPGRADE_PL_CREATE_SESSION), VOICE_EV_QUEUE, APP_TASK, RDA_TASK,
                                SW_UPGRADE_EV_CREATE_SESSION, &ret_ev, &returned_payload, sizeof(returned_payload),OS_NO_TIMEOUT);
        if (post_status == OK)
        {
            status = returned_payload.status;
        }
        else
        {
            status = SW_UPGRADE_STATUS_NOT_OK;
        }
    }

    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APICreateSWUpgradeSession", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    return (status);
}

/******************************************************************************
 * Function: APIDestroySWUpgradeSession
 ******************************************************************************/
/*!
 *
 * \brief      This API is to destroy SW upgrade session
 * \param[in]  ULONG session_id - SW upgrade session id
 *
 * \Return     returns the sw upgrade status SW_UPGRADE_API_STATUS
 ******************************************************************************/
 SW_UPGRADE_API_STATUS APIDestroySWUpgradeSession(ULONG session_id)
{
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
    STATUS post_status = NOT_OK;
    RDA_PL_SYNC_RETURN returned_payload = {0};
    ULONG payload = 0;
    ULONG ret_ev = 0;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIDestroySWUpgradeSession", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (session_id != SW_UPGRADE_INVALID_SESSION_ID)
    {
        payload = session_id;

        post_status = OSQEasyPostSyncTimeout(&payload, sizeof(ULONG), VOICE_EV_QUEUE, APP_TASK, RDA_TASK,
                                SW_UPGRADE_EV_DESTROY_SESSION, &ret_ev, &returned_payload, sizeof(returned_payload),OS_NO_TIMEOUT);
        if (post_status == OK)
        {
            status = returned_payload.status;
        }
        else
        {
            status = SW_UPGRADE_STATUS_NOT_OK;
        }
    }
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIDestroySWUpgradeSession", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    return (status);
}

/******************************************************************************
 * Function: APISetSWUpgradeParams
 ******************************************************************************/
/*!
 *
 * \brief      This API is to set paramaters to upgrade device software
 *
 * \param[in]  ULONG session_id - SW upgrade session id
 * \param[in]  SW_UPGRADE_PARAMS *upgrade_params - SW upgrade params like type and path of source
 *
 * \Return     returns the sw upgrade status SW_UPGRADE_API_STATUS
 ******************************************************************************/
 SW_UPGRADE_API_STATUS APISetSWUpgradeParams(ULONG session_id,
                                             SW_UPGRADE_PARAMS *upgrade_params)
{
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
    STATUS post_status = NOT_OK;
    RDA_PL_SYNC_RETURN returned_payload = {0};
    SW_UPGRADE_PL_SET_PARAMS payload = {NULL};
    ULONG ret_ev = 0;
    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APISetSWUpgradeParams", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ((session_id != SW_UPGRADE_INVALID_SESSION_ID) && (upgrade_params != NULL))
    {
        payload.session_id = session_id;
        payload.upgrade_params = upgrade_params;

        post_status = OSQEasyPostSyncTimeout(&payload, sizeof(SW_UPGRADE_PL_SET_PARAMS), VOICE_EV_QUEUE, APP_TASK, RDA_TASK,
                                SW_UPGRADE_EV_SET_UPGRADE_PARAMS, &ret_ev, &returned_payload, sizeof(returned_payload),OS_NO_TIMEOUT);
        if (post_status == OK)
        {
            status = returned_payload.status;
        }
        else
        {
            status = SW_UPGRADE_STATUS_NOT_OK;
        }
    }
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APISetSWUpgradeParams", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    return (status);
}

/******************************************************************************
 * Function: APIUpgradeDeviceSW
 ******************************************************************************/
/*!
 *
 * \brief      This API is to start upgrade device software
 *
 * \param[in]  ULONG session_id - SW upgrade session id
 *
 * \Return     returns the sw upgrade status SW_UPGRADE_API_STATUS
 ******************************************************************************/
 SW_UPGRADE_API_STATUS APIUpgradeDeviceSW(ULONG session_id)
{
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
    STATUS post_status = NOT_OK;
    RDA_PL_SYNC_RETURN returned_payload = {0};
    ULONG payload = 0;
    ULONG ret_ev = 0;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIUpgradeDeviceSW", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (session_id != SW_UPGRADE_INVALID_SESSION_ID)
    {
        payload = session_id;

        post_status = OSQEasyPostSyncTimeout(&payload, sizeof(ULONG), VOICE_EV_QUEUE, APP_TASK, RDA_TASK,
                                SW_UPGRADE_EV_UPGRADE_DEV_SW, &ret_ev, &returned_payload, sizeof(returned_payload),OS_NO_TIMEOUT);
        if (post_status == OK)
        {
            status = returned_payload.status;
        }
        else
        {
            status = SW_UPGRADE_STATUS_NOT_OK;
        }
    }
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIUpgradeDeviceSW", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    return (status);
}

/******************************************************************************
 * Function: APICheckSWUpgrade
 ******************************************************************************/
/*!
 *
 * \brief      This API is to check device software is required
 * \param[in]  ULONG session_id - SW upgrade session id
 * \param[in]  SW_UPGRADE_PARAMS *sw_upgrade_params -  SW upgrade params
 * \param[out] SW_UPGRADABILTY_INFO *upradability_info - info on check status
 *
 * \return     returns the sw upgrade status SW_UPGRADE_API_STATUS
 ******************************************************************************/
 SW_UPGRADE_API_STATUS APICheckSWUpgrade(ULONG session_id,
                                         SW_UPGRADE_PARAMS *sw_upgrade_params,
                                         SW_UPGRADABILTY_INFO *upradability_info)
{
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
    STATUS post_status = NOT_OK;
    RDA_PL_SYNC_RETURN returned_payload = {0};
    SW_UPGRADE_PL_CHECK_UPGRADE payload = {NULL};
    ULONG ret_ev = 0;
    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APICheckSWUpgrade", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ((session_id != SW_UPGRADE_INVALID_SESSION_ID) &&
        (sw_upgrade_params != NULL) &&
        (upradability_info != NULL))
    {
        payload.session_id = session_id;
        payload.sw_upgrade_params = sw_upgrade_params;
        payload.upradability_info = upradability_info;

        post_status = OSQEasyPostSyncTimeout(&payload, sizeof(SW_UPGRADE_PL_CHECK_UPGRADE), VOICE_EV_QUEUE, APP_TASK, RDA_TASK,
                                SW_UPGRADE_EV_CHECK_SW_UPGRADE, &ret_ev, &returned_payload, sizeof(returned_payload), OS_NO_TIMEOUT);
        if (post_status == OK)
        {
            status = returned_payload.status;
        }
        else
        {
            status = SW_UPGRADE_STATUS_NOT_OK;
        }
    }
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APICheckSWUpgrade", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    return (status);
}


/******************************************************************************
* Function: APIGetDeviceSWUpgradeStatus
******************************************************************************/
/*!
*
* \brief      This API is to get the device SW updrade status
*
* \param[in]  ULONG session_id - SW upgrade session id
* \param[out] SW_UPGRADE_STATUS *upgrade_status -  SW upgrade status
*
* \return	  returns the sw upgrade status SW_UPGRADE_API_STATUS
******************************************************************************/
SW_UPGRADE_API_STATUS APIGetDeviceSWUpgradeStatus(ULONG session_id,
                                                  SW_UPGRADE_STATUS_INFO *info)
{
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
    STATUS post_status = NOT_OK;
    RDA_PL_SYNC_RETURN returned_payload = {0};
    SW_UPGRADE_PL_GET_STATUS payload = {NULL};
    ULONG ret_ev = 0;
    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APIGetDeviceSWUpgradeStatus", "Called by task=%03lu", CORE_GET_TASK_ID));

    if ((session_id != SW_UPGRADE_INVALID_SESSION_ID) && (info != NULL))
    {
        payload.session_id = session_id;
        payload.status_info = info;

        post_status = OSQEasyPostSyncTimeout(&payload, sizeof(SW_UPGRADE_PL_GET_STATUS), VOICE_EV_QUEUE, APP_TASK, RDA_TASK,
                                SW_UPGRADE_EV_GET_SW_UPGRADE_STATUS, &ret_ev, &returned_payload, sizeof(returned_payload),OS_NO_TIMEOUT);
        if (post_status == OK)
        {
            status = returned_payload.status;
        }
        else
        {
            status = SW_UPGRADE_STATUS_NOT_OK;
        }
    }
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APIGetDeviceSWUpgradeStatus", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    return (status);
}

/******************************************************************************
 * Function: APICancelDeviceSWUpgrade
 ******************************************************************************/
/*!
 *
 * \brief      This API is to cancel the device software upgrade
 *
 * \param[in]  ULONG session_id - SW upgrade session id
 *
 * \return     returns the sw upgrade status SW_UPGRADE_API_STATUS
 ******************************************************************************/
SW_UPGRADE_API_STATUS APICancelDeviceSWUpgrade(ULONG session_id)
{
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
    STATUS post_status = NOT_OK;
    RDA_PL_SYNC_RETURN returned_payload = {0};
    ULONG payload = 0;
    ULONG ret_ev = 0;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "APICancelDeviceSWUpgrade", "Called by task=%03lu", CORE_GET_TASK_ID));

    if (session_id != SW_UPGRADE_INVALID_SESSION_ID)
    {
        payload = session_id;

        post_status = OSQEasyPostSyncTimeout(&payload, sizeof(ULONG), VOICE_EV_QUEUE, APP_TASK, RDA_TASK,
                                    SW_UPGRADE_EV_SW_UPGRADE_CANCEL, &ret_ev, &returned_payload, sizeof(returned_payload), OS_NO_TIMEOUT);
        if(post_status == OK)
        {
            status = returned_payload.status;
        }
        else
        {
            status = SW_UPGRADE_STATUS_NOT_OK;
        }
    }
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "APICancelDeviceSWUpgrade", "Called by task=%03lu Status = 0x%X", CORE_GET_TASK_ID, status));
    return (status);
}

