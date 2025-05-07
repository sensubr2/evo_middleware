/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    CORE
*  Task/Module Name    :    SWUPGRADE
*  File Name           :    swupgrade_rfremote.c
*  Author              :    Anto Pradiph
*  Originated          :    25/04/2018 17:35:00
*
*  Description         :    Handles the invokation RF remote app APIs
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   apradiph  $$Date:   apr 24 2018 15:39:58  $
*
******************************************************************************/

/* General includes */
#include <string.h>
#include "type.h"

/* Intermodule includes */
#include "coredbg.h"

/*API Include*/
#include "apitype.h"
#include "apixdbg.h"
#include "api_dev_swupgrade.h"

/* Intermodule includes */
#include "SWupgrade_common.h"

/* Intramodule includes */
#include "swupgrade_session.h"
#include "swupgrade_rfremote.h"
#include "SWUpgradeService.hpp"

static void GetDefaultUpgradeSourceInfo(SW_UPGRADE_SRC_INFO* upgrade_src_info);

/*******************************************************************************
 *  Function Name     : GetDefaultUpgradeSourceInfo
 *  Description       : Extracts the file path string from client configuration
 *  Parameters        : [OUT] upgrade_src_info
 *
 *  Returns           : NONE
 ******************************************************************************/
static void GetDefaultUpgradeSourceInfo(SW_UPGRADE_SRC_INFO* upgrade_src_info)
{
    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GetDefaultUpgradeSourceInfo","ENTRY!!!"));
    STATUS status = NOT_OK;

    status = CLIENT_GetSwUpgradeSourceInfo(upgrade_src_info);

    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetDefaultUpgradeSourceInfo","Status %x",status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetDefaultUpgradeSourceInfo","EXIT!!!"));
}

/*******************************************************************************
 *  Function Name     : SwupgradeRFRemoteSetParams
 *  Description       : Fetches the appropriate upgrade params and set
 *
 *  Parameters        : [IN]  device_id         - Device indentification
 *                    : [IN]  dev_id_length     - length of the device ID
 *                      [OUT] upgrade_params - required Upgrade params
 *
 *  Returns           : returns the sw upgrade status SW_UPGRADE_API_STATUS
 ******************************************************************************/
SW_UPGRADE_API_STATUS SwupgradeRFRemoteSetParams(UBYTE *device_id, USHORT dev_id_length, SW_UPGRADE_PARAMS *upgrade_params)
{
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_NOT_OK;
    UBYTE file_path[SW_UPGRADE_SRC_FILE_PATH_MAX_LEN] = {0};

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SwupgradeRFRemoteSetParams","ENTRY!!!"));
    if (upgrade_params != NULL)
    {
        switch (upgrade_params->src_info.src_type)
        {
            case SW_UPGRADE_SRC_TYPE_DEFAULT:
            {
                GetDefaultUpgradeSourceInfo(&(upgrade_params->src_info));
                status = SW_UPGRADE_STATUS_OK;
            }
            break;

            case SW_UPGRADE_SRC_TYPE_FILE:
            {
                status = SW_UPGRADE_STATUS_OK;
            }
            break;

            default:
            {
                status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
            }
            break;
        }
        if (status == SW_UPGRADE_STATUS_OK)
        {
            status = SWUpgradeServiceRFRemoteSetParams(device_id, dev_id_length, upgrade_params);
        }
    }
    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SwupgradeRFRemoteSetParams","Status %x",status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SwupgradeRFRemoteSetParams","EXIT!!!"));
    return status;
}

/*******************************************************************************
 *  Function Name     : SwupgradeRFRemoteUpgrade
 *  Description       : Wrapper for invoking the next layer Upgrade API
 *  Parameters        : [IN]  device_id       - Device identification
 *                    : [IN]  dev_id_length   - length of the device ID
 *
 *  Returns           : returns the sw upgrade status SW_UPGRADE_API_STATUS
 ******************************************************************************/
SW_UPGRADE_API_STATUS SwupgradeRFRemoteUpgrade(UBYTE *device_id, USHORT dev_id_length)
{
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_NOT_OK;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SwupgradeRFRemoteUpgrade","ENTRY!!!"));

    status = SWUpgradeServiceRFRemoteTriggerUpgrade(device_id, dev_id_length);
    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SwupgradeRFRemoteUpgrade","Status %x",status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SwupgradeRFRemoteUpgrade","EXIT!!!"));
    return status;
}

/*******************************************************************************
 *  Function Name     : SwupgradeRFRemoteGetDevSWVersion
 *  Description       : Wrapper for invoking the next layer Get version API
 *  Parameters        : [IN]  device_id       - Device identification
 *                    : [IN]  dev_id_length   - length of the device ID
 *                      [OUT] sw_version
 *
 *  Returns           : returns the sw upgrade status SW_UPGRADE_API_STATUS
 ******************************************************************************/
SW_UPGRADE_API_STATUS SwupgradeRFRemoteGetDevSWVersion(UBYTE *device_id, USHORT dev_id_length, UBYTE * sw_version)
{
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_NOT_OK;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SwupgradeRFRemoteGetDevSWVersion","ENTRY!!!"));

    status = SWUpgradeServiceGetRFRemoteSwVersion(device_id, dev_id_length, sw_version);
    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SwupgradeRFRemoteGetDevSWVersion","Status %x",status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SwupgradeRFRemoteGetDevSWVersion","EXIT!!!"));
    return status;
}

/*****************************************************************************************
 *  Function Name     : SwupgradeRFRemoteCheckUpgrade
 *  Description       : Extracts the details from the source info
 *  Parameters        : [IN] device_id - Device address
 *                    : [IN] dev_id_length - length of the device address
 *                      [IN] sw_upgrade_params - upgrade params
 *                      [OUT] upradability_info - info for sw upgrade required or not
 *  Returns           : returns the sw upgrade status SW_UPGRADE_API_STATUS
 ****************************************************************************************/
SW_UPGRADE_API_STATUS SwupgradeRFRemoteCheckUpgrade(UBYTE *device_id, USHORT dev_id_length,
                                                    SW_UPGRADE_PARAMS *sw_upgrade_params,
                                                    SW_UPGRADABILTY_INFO *upradability_info)
{
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_INVALID_PARAMETER;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SwupgradeRFRemoteCheckUpgrade","ENTRY!!!"));

    if ((device_id != NULL) && (sw_upgrade_params != NULL) && (upradability_info != NULL))
    {
        switch (sw_upgrade_params->src_info.src_type)
        {
            case SW_UPGRADE_SRC_TYPE_DEFAULT:
            {
                /* If src type is default, path will be taken from client cfg */
                GetDefaultUpgradeSourceInfo(&(sw_upgrade_params->src_info));
                status = SW_UPGRADE_STATUS_OK;
            }
            break;
            case SW_UPGRADE_SRC_TYPE_FILE:
            {
                /* If src type is file, path will be passed by application */
                status = SW_UPGRADE_STATUS_OK;
            }
            break;
            default:
            {
                status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
            }
            break;
        }
        if (status == SW_UPGRADE_STATUS_OK)
        {
            status = SWUpgradeServiceRFRemoteCheckUpgrade(device_id, dev_id_length, sw_upgrade_params, upradability_info);
        }
    }
    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SwupgradeRFRemoteCheckUpgrade","Status %x",status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SwupgradeRFRemoteCheckUpgrade","EXIT!!!"));
    return status;
}

/*******************************************************************************
 *  Function Name     : SwupgradeRFRemoteGetStatus
 *  Description       : Gets the status of SW download
 *  Parameters        : [IN] device_id - Device address
 *                    : [IN] dev_id_length - length of the device address
 *                      [OUT] status_info - status information
 *  Returns           : returns the sw upgrade status SW_UPGRADE_API_STATUS
 ******************************************************************************/
SW_UPGRADE_API_STATUS SwupgradeRFRemoteGetStatus(UBYTE *device_id, USHORT dev_id_length,
                                                 SW_UPGRADE_STATUS_INFO *status_info)
{
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_NOT_OK;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SwupgradeRFRemoteGetStatus","ENTRY!!!"));

    status = SWUpgradeServiceRFRemoteGetStatus(device_id, dev_id_length, status_info);

    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SwupgradeRFRemoteGetStatus","Status %x",status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SwupgradeRFRemoteGetStatus","EXIT!!!"));
    return status;
}

/*******************************************************************************
 *  Function Name     : SwupgradeRFRemoteUpgradeCancel
 *  Description       : Wrapper for SW download cancel
 *  Parameters        : [IN]  device_id       - Device identification
 *                    : [IN]  dev_id_length   - length of the device ID
 *
 *  Returns           : returns the sw upgrade status SW_UPGRADE_API_STATUS
 ******************************************************************************/
SW_UPGRADE_API_STATUS SwupgradeRFRemoteUpgradeCancel(UBYTE *device_id, USHORT dev_id_length)
{
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_NOT_OK;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SwupgradeRFRemoteUpgradeCancel","ENTRY!!!"));

    status = SWUpgradeServiceRFRemoteCancelUpgrade(device_id, dev_id_length);
    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SwupgradeRFRemoteUpgradeCancel","Status %x",status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SwupgradeRFRemoteUpgradeCancel","EXIT!!!"));
    return status;
}

