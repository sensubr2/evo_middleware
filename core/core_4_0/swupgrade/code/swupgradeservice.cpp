/*****************************************************************************
*  Copyright (c) 2015  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  core
*  Task/Module Name    :  swupgrade
*  File Name           :  swupgradeservice.cpp
*  Author              :  apradiph
*  Originated          :
*
*  Description         :  Interfaces to talk to RF4CE APP implemented
*
/******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.74  $$Author:   Anto Pradiph  $$Date:  April 26 2018 13:30:56  $
*
******************************************************************************/

#include <cstring>
#include "system_common.h"
#include "systemutil_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"

/* Gerneral includes */
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "type.h"
#include "device.h"
#include "hditype.h"
#include "hdievent.h"
#include "hdiether.h"
#include "hdicore.h"
#include "hdidrive.h"

/* CiscoSafeC includes */
#include <safe_lib.h>

#ifdef CDI
#include "hdishim_common.h"
#include "hdishim_rf4ce.h"
#include "hdishim_genericrw.h"
#include "shim_vendor_data.h"
#endif

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "api_dev_swupgrade.h"


/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"

/* Intermodule includes */
#include "SWupgrade_common.h"

/* Module specific includes */
#include "SWUpgradeService.hpp"
#include "SWUpgrade_Proxy.hpp"
#include "SWUpgradeSession.hpp"
#include "dbus_utils.h"

static DBus::BusDispatcher SWUpgradeServiceProxyDispatcher;

static SWUpgradeServiceProxy * f_SWUpgradeServiceProxy = NULL;
static const char *SWUPGRADE_SERVER_NAME = "cisco.RF4CE.SWUpgrade";
static const char *SWUPGRADE_SERVER_PATH = "/cisco/RF4CE/SWUpgrade";

static STATUS ConvertMwUpgradeModeToRf4ceUpgradeMode(SW_UPGRADE_MODE upgrade_mode, SWUPGRADE_MODE* rfapp_upgrade_mode);
static STATUS ConvertMwSrcTypeToRf4ceSrcType(SW_UPGRADE_SRC_TYPE src_type, SWUPGRADE_SOURCE_TYPE* rfapp_upgrade_src_type);


/*******************************************************************************
 *  Function Name     : MapRf4ceAppStatusToSwupgradeStatus
 *  Description       : converts the RF4CE_APP_STATUS to SWUPGRD API status
 *
 *  Parameters        : [IN] rf4ce_status  status returned by rf4ce APP
 *
 *  Returns           : status  -  refer SW_UPGRADE_API_STATUS enum
 ******************************************************************************/
uint32_t MapRf4ceAppStatusToSwupgradeStatus(ULONG rf4ce_status)
{
    uint32_t status = SW_UPGRADE_STATUS_NOT_OK;
    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "MapRf4ceAppStatusToSwupgradeStatus", "ENTRY!!!"));
    switch (rf4ce_status)
    {
        case RF4CEAPP_STATUS_SUCCESS:
             status = SW_UPGRADE_STATUS_OK;
             break;

        case RF4CEAPP_STATUS_INVALID_PARAMETER:
             status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
             break;

        case RF4CEAPP_STATUS_DEVICE_NOT_FOUND:
             status = SW_UPGRADE_STATUS_DEVICE_NOT_FOUND;
             break;

        case RF4CEAPP_STATUS_SOURCE_ERROR:
             status = SW_UPGRADE_STATUS_DOWNLOAD_NOT_REACHABLE;
             break;

        case RF4CEAPP_STATUS_UPGRADE_PARAMS_NOT_SET:
             status = SW_UPGRADE_STATUS_DOWNLOAD_INFO_UNAVAILABLE;
             break;

        case DBUS_ERROR_ID_NO_REPLY:
            status =SW_UPGRADE_STATUS_DBUS_ERROR_NO_REPLY;
            break;

        case DBUS_ERROR_ID_SERVICE_UNKNOWN:
            status =SW_UPGRADE_STATUS_DBUS_ERROR_SERVICE_UNKNOWN;
            break;

        case DBUS_ERROR_ID_UNKNOWN:
            status =SW_UPGRADE_STATUS_DBUS_ERROR_UNKNOWN;
            break;

        case RF4CEAPP_STATUS_INTERNAL_ERROR:
        case RF4CEAPP_STATUS_MEMORY_FAILED:
        default:
            status = SW_UPGRADE_STATUS_NOT_OK;
            break;
    }
    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "MapRf4ceAppStatusToSwupgradeStatus:","rf4ce_status[0x%X] status[%x]", rf4ce_status, status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "MapRf4ceAppStatusToSwupgradeStatus","EXIT!!!"));
    return status;
}

/*******************************************************************************
 *  Function Name     : ConvertMwUpgradeModeToRf4ceUpgradeMode
 *  Description       : Converts the Native upgrade source mode to RF4CEAP upgrade source mode
 *
 *  Parameters        : [IN]  upgrade_mode       -  Native Upgrade Mode
 *                      [OUT] rfapp_upgrade_mode -  RF4CEAPP upgrade mode
 *
 *  Returns           : returns status  - STATUS
 ******************************************************************************/
static STATUS ConvertMwUpgradeModeToRf4ceUpgradeMode(SW_UPGRADE_MODE upgrade_mode, SWUPGRADE_MODE* rfapp_upgrade_mode)
{
    STATUS status = ILLEGAL_PARAMETER;
    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ConvertMwUpgradeModeToRf4ceUpgradeMode", "ENTRY!!!"));

    if(rfapp_upgrade_mode != NULL)
    {
        switch (upgrade_mode)
        {
            case SW_UPGRADE_MODE_FORCED:
            {
                *rfapp_upgrade_mode = SWUPGRADE_MODE_FORCED;
                status = OK;
                break;
            }
            case SW_UPGRADE_MODE_NORMAL:
            {
                *rfapp_upgrade_mode = SWUPGRADE_MODE_NORMAL;
                status = OK;
                break;
            }
            default:
                break;
        }
    }

    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ConvertMwUpgradeModeToRf4ceUpgradeMode", " status : %x",status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ConvertMwUpgradeModeToRf4ceUpgradeMode","EXIT!!!"));
    return status;
}

/*******************************************************************************
 *  Function Name     : ConvertMwSrcTypeToRf4ceSrcType
 *  Description       : Converts the Native upgrade source type to RF4CEAP upgrade source Type
 *
 *  Parameters        : [IN]  src_type               -  Native source type
 *                      [OUT] rfapp_upgrade_src_type - RF4CEAPP upgrade source type
 *
 *  Returns           : returns status  - STATUS
 ******************************************************************************/
static STATUS ConvertMwSrcTypeToRf4ceSrcType(SW_UPGRADE_SRC_TYPE src_type, SWUPGRADE_SOURCE_TYPE* rfapp_upgrade_src_type)
{
    STATUS status = ILLEGAL_PARAMETER;
    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ConvertMwSrcTypeToRf4ceSrcType", "ENTRY!!!"));

    if(rfapp_upgrade_src_type != NULL)
    {
        switch (src_type)
        {
            case SW_UPGRADE_SRC_TYPE_FILE:
            {
                *rfapp_upgrade_src_type = SWUPGRADE_SOURCE_TYPE_FILE;
                status = OK;
                break;
            }
            default:
                break;
        }
    }

    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ConvertMwSrcTypeToRf4ceSrcType"," status : %x",status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ConvertMwSrcTypeToRf4ceSrcType","EXIT!!!"));
    return status;
}

/*******************************************************************************
 *  Function Name     : ConvertRf4ceToMwUpgradabilityStatus
 *  Description       : Converts the rf4ce to MW upgradability status
 *
 *  Parameters        : [IN]  upgrade_status     -  rf4ce upgrade status
 *
 *  Returns           : upgradability_status
 *
 ******************************************************************************/
static SW_UPGRADABILITY_STATUS ConvertRf4ceToMwUpgradabilityStatus(SW_UPGRADE_STATUS upgrade_status)
{
    SW_UPGRADABILITY_STATUS upgradability_status = SW_UPGRADABILTY_STATUS_NONE;
    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ConvertRf4ceToMwUpgradabilityStatus", "ENTRY!!!"));

        switch (upgrade_status)
        {
            case SW_UPGRADE_STATUS_REQUIRED:
            {
                upgradability_status = SW_UPGRADABILTY_STATUS_REQUIRED;
                break;
            }
            case SW_UPGRADE_STATUS_NOT_REQUIRED:
            {
                upgradability_status = SW_UPGRADABILTY_STATUS_NOT_REQUIRED;
                break;
            }
            case SW_UPGRADE_STATUS_ERROR:
            {
                upgradability_status = SW_UPGRADABILTY_STATUS_ERROR;
                break;
            }
            default:
                break;
        }

    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ConvertRf4ceToMwUpgradabilityStatus"," %x", upgradability_status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ConvertRf4ceToMwUpgradabilityStatus","EXIT!!!"));
    return upgradability_status;
}

/*******************************************************************************
 *  Function Name     : ConvertRf4ceToMwUpgradabilityErrorReason
 *  Description       : Converts the rf4ce to MW upgradability error reason
 *
 *  Parameters        : [IN]  reason     -  rf4ce upgrade error reson
 *
 *  Returns           : upgradability error reason
 *
 ******************************************************************************/
static SW_UPGRADABILITY_ERROR_REASON ConvertRf4ceToMwUpgradabilityErrorReason(SW_UPGRADE_ERROR_REASON reason)
{
    SW_UPGRADABILITY_ERROR_REASON error_reason = SW_UPGRADABILITY_ERROR_REASON_NONE;
    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ConvertRf4ceToMwUpgradabilityErrorReason", "ENTRY!!!"));

        switch (reason)
        {
            case SW_UPGRADE_ERROR_REASON_DEVICE_NOT_FOUND:
            {
                error_reason = SW_UPGRADABILTY_ERROR_REASON_DEVICE_NOT_FOUND;
                break;
            }
            case SW_UPGRADE_ERROR_REASON_INVALID_SOURCE:
            {
                error_reason = SW_UPGRADABILTY_ERROR_REASON_INVALID_SOURCE;
                break;
            }
            case SW_UPGRADE_ERROR_REASON_DEV_SW_VERSION_UNAVAILABLE:
            {
                error_reason = SW_UPGRADABILTY_ERROR_REASON_DEV_SW_VERSION_UNAVAILABLE;
                break;
            }
            default:
                break;
        }

    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ConvertRf4ceToMwUpgradabilityErrorReason"," %x", error_reason));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ConvertRf4ceToMwUpgradabilityErrorReason","EXIT!!!"));
    return error_reason;
}

/*******************************************************************************
 *  Function Name     : ConvertRf4ceToMwUpgradeState
 *  Description       : Converts the rf4ce to MW upgrade state
 *
 *  Parameters        : [IN]  state     -  rf4ce upgrade state
 *
 *  Returns           : upgrade state
 *
 ******************************************************************************/
static SW_UPGRADE_SESSION_STATE ConvertRf4ceToMwUpgradeState(UPGRADE_STATE upgrade_state)
{
    SW_UPGRADE_SESSION_STATE session_state = SW_UPGRADE_SESSION_STATE_NONE;
    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ConvertRf4ceToMwUpgradeState", "ENTRY!!!"));

        switch (upgrade_state)
        {
            case UPGRADE_STATE_CONFIGURED:
            {
                session_state = SW_UPGRADE_SESSION_STATE_CONFIGURED;
                break;
            }
            case UPGRADE_STATE_STARTED:
            {
                session_state = SW_UPGRADE_SESSION_STATE_STARTED;
                break;
            }
            case UPGRADE_STATE_IN_PROGRESS:
            {
                session_state = SW_UPGRADE_SESSION_STATE_IN_PROGRESS;
                break;
            }
            case UPGRADE_STATE_CANCEL_REQUESTED:
            {
                session_state = SW_UPGRADE_SESSION_STATE_CANCEL_REQUESTED;
                break;
            }
            case UPGRADE_STATE_COMPLETED:
            {
                session_state = SW_UPGRADE_SESSION_STATE_COMPLETED;
                break;
            }
            default:
                break;
        }

    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ConvertRf4ceToMwUpgradeState"," %x", session_state));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ConvertRf4ceToMwUpgradeState","EXIT!!!"));
    return session_state;
}


/*******************************************************************************
 *  Function Name     : ConvertRf4ceToMwUpgradeStatus
 *  Description       : Converts the rf4ce to MW upgrade status
 *
 *  Parameters        : [IN]  state     -  rf4ce upgrade status
 *
 *  Returns           : upgrade status
 *
 ******************************************************************************/
static SW_UPGRADE_COMPLETION_STATUS ConvertRf4ceToMwUpgradeStatus(UPGRADE_STATUS upgrade_status)
{
    SW_UPGRADE_COMPLETION_STATUS status = SW_UPGRADE_COMPLETION_STATUS_INVALID;
    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ConvertRf4ceToMwUpgradeState", "ENTRY!!!"));

        switch (upgrade_status)
        {
            case UPGRADE_STATUS_SUCESS:
            {
                status = SW_UPGRADE_COMPLETION_STATUS_SUCCESS;
                break;
            }
            case UPGRADE_STATUS_FAILED:
            {
                status = SW_UPGRADE_COMPLETION_STATUS_FAILED;
                break;
            }
            case UPGRADE_STATUS_CANCELLED:
            {
                status = SW_UPGRADE_COMPLETION_STATUS_CANCELLED;
                break;
            }
            default:
                break;
        }

    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ConvertRf4ceToMwUpgradeState"," %x", status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ConvertRf4ceToMwUpgradeState","EXIT!!!"));
    return status;
}

/*******************************************************************************
 *  Function Name     : ConvertRf4ceToMwUpgradeStatusError
 *  Description       : Converts the rf4ce to MW upgrade status error
 *
 *  Parameters        : [IN]  state     -  rf4ce upgrade status error
 *
 *  Returns           : upgrade status error
 *
 ******************************************************************************/
static SW_UPGRADE_COMPLETION_ERROR_REASON ConvertRf4ceToMwUpgradeStatusError(UPGRADE_ERROR_REASON error_reason)
{
    SW_UPGRADE_COMPLETION_ERROR_REASON reason = SW_UPGRADE_COMPLETION_ERROR_REASON_INVALID;
    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ConvertRf4ceToMwUpgradeStatusError", "ENTRY!!!"));

        switch (error_reason)
        {
            case UPGRADE_ERROR_REASON_TIMEOUT:
            {
                reason = SW_UPGRADE_COMPLETION_ERROR_REASON_TIMEOUT;
                break;
            }
            case UPGRADE_ERROR_REASON_INTERNAL:
            {
                reason = SW_UPGRADE_COMPLETION_ERROR_REASON_INTERNAL;
                break;
            }
            default:
                break;
        }

    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "ConvertRf4ceToMwUpgradeStatusError"," %x", error_reason));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "ConvertRf4ceToMwUpgradeStatusError","EXIT!!!"));
    return reason;
}

/*******************************************************************************
 *  Function Name     : SWUpgradeServiceRFRemoteSetParams
 *  Description       : Invokes the dbus interface which will set the swupgrade parameters
 *
 *  Parameters        : [IN] device_id         -  device identification
 *                    : [IN] dev_id_length     -  length of the device ID
 *                      [IN] upgrade_params -  params required bu the RF4CEAPP for download
 *
 *  Returns           : returns the sw upgrade status SW_UPGRADE_API_STATUS
 ******************************************************************************/
SW_UPGRADE_API_STATUS SWUpgradeServiceRFRemoteSetParams(UBYTE * device_id, USHORT dev_id_length, SW_UPGRADE_PARAMS *upgrade_params)
{
    UBYTE i = 0;
    std::vector< uint8_t > dev_id;
    SW_UPGRADE_API_STATUS ret_status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
    UBYTE *source_file_path = NULL;
    STATUS stat = NOT_OK;
    SWUPGRADE_MODE upgrade_mode;
    SWUPGRADE_SOURCE_TYPE upgrade_src_type;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SWUpgradeServiceRFRemoteSetParams", "ENTRY!!!"));
    if (upgrade_params != NULL)
    {
        source_file_path = upgrade_params->src_info.data.file_path;
        stat = ConvertMwUpgradeModeToRf4ceUpgradeMode(upgrade_params->mode, &upgrade_mode);
        if (stat == OK)
        {
            stat = ConvertMwSrcTypeToRf4ceSrcType(upgrade_params->src_info.src_type, &upgrade_src_type);
            if (stat == OK)
            {
                if ((source_file_path != NULL) && (device_id != NULL))
                {
                    /* Populate upgradeSrc vector with source_file_path */
                    std::vector< uint8_t > upgrade_src ((const char *)source_file_path, (const char *)(source_file_path+strlen((const char *)source_file_path)));

                    /* Populate device id vector with input device ID */
                    for (i=0; i < dev_id_length; i++)
                    {
                        dev_id.push_back(device_id[i]);
                    }
                    /*Invoke DBUS service for Set Upgrade params*/
                    ret_status = (SW_UPGRADE_API_STATUS)SWUpgradeServiceProxy::getSWUpgradeProxyInstance()->setSWUpgradeParams(dev_id, upgrade_src_type, upgrade_src, upgrade_mode);
                }
            }
        }
    }
    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SWUpgradeServiceRFRemoteSetParams", "ret_status : %x",ret_status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SWUpgradeServiceRFRemoteSetParams","EXIT!!!"));
    return ret_status;
}


/*******************************************************************************
 *  Function Name     : SWUpgradeServiceRFRemoteTriggerUpgrade
 *  Description       : Invokes the dbus interface which will set the swupgrade parameters
 *
 *  Parameters        : [IN] device_id        - device identification
 *                    : [IN] dev_id_length    - length of the device ID
 *
 *  Returns           : returns the sw upgrade status SW_UPGRADE_API_STATUS
 ******************************************************************************/
SW_UPGRADE_API_STATUS SWUpgradeServiceRFRemoteTriggerUpgrade(UBYTE * device_id, USHORT dev_id_length)
{
    UBYTE i = 0;
    std::vector< uint8_t > dev_id;
    SW_UPGRADE_API_STATUS ret_status = SW_UPGRADE_STATUS_NOT_OK;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SWUpgradeServiceRFRemoteTriggerUpgrade", "ENTRY!!!"));

    if (device_id != NULL)
    {
        /* Populate device id vector with input device ID */
        for (i=0; i<dev_id_length; i++)
        {
            dev_id.push_back(device_id[i]);
        }

        /*Invoke DBUS service for SW Upgrade */
        ret_status = (SW_UPGRADE_API_STATUS)SWUpgradeServiceProxy::getSWUpgradeProxyInstance()->upgradeDeviceSW(dev_id);
    }
    else
    {
        ret_status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
    }

    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SWUpgradeServiceRFRemoteTriggerUpgrade", " return status : %x",ret_status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SWUpgradeServiceRFRemoteTriggerUpgrade","EXIT!!!"));
    return ret_status;
}


/*******************************************************************************
 *  Function Name     : SWUpgradeServiceGetRFRemoteSwVersion
 *  Description       : Invokes the dbus interface which will set the swupgrade parameters
 *
 *  Parameters        : [IN]  device_id          - device identification
 *                    : [IN]  dev_id_length      - length of the device ID
 *                      [OUT] sw_version Version - string to be filled by RFAPP
 *
 *  Returns           : returns the sw upgrade status SW_UPGRADE_API_STATUS
 ******************************************************************************/
SW_UPGRADE_API_STATUS SWUpgradeServiceGetRFRemoteSwVersion(UBYTE * device_id, USHORT dev_id_length, UBYTE * sw_version)
{
    UBYTE i = 0;
    std::vector< uint8_t > dev_id;
    std::string str_ver;
    SW_UPGRADE_API_STATUS ret_status = SW_UPGRADE_STATUS_NOT_OK;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SWUpgradeServiceGetRFRemoteSwVersion", "ENTRY!!!"));

    if ((device_id != NULL)&&(sw_version!= NULL))
    {
        /* Populate device id vector with input device ID */
        for (i=0; i< dev_id_length; i++)
        {
            dev_id.push_back(device_id[i]);
        }

        /*Invoke DBUS service for getting current SW Version of the Device */
        SWUpgradeServiceProxy::getSWUpgradeProxyInstance()->getDeviceSWVersion(dev_id, (const uint32_t&)VERSION_STRING_MAX_LENGTH, str_ver, (uint32_t&)ret_status);
        std::strcpy((char*)sw_version,str_ver.c_str());

    }
    else
    {
        ret_status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
    }

    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SWUpgradeServiceGetRFRemoteSwVersion", "ret_status : %x",ret_status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SWUpgradeServiceGetRFRemoteSwVersion","EXIT!!!"));
    return ret_status;
}

/******************************************************************************************
 * Function: SWUpgradeServiceInit
 ******************************************************************************************/
/*!
 *
 * \brief      This API gets the dbus connection
 *             Instantiates SWUpgradeServiceProxy class
 *
 * \param[in]  None
 * \param[out] None
 *
 *
 *  Returns           : status  -  refer SW_UPGRADE_API_STATUS enum
******************************************************************************************/
STATUS SWUpgradeServiceInit(void)
{
    DBus::default_dispatcher = &SWUpgradeServiceProxyDispatcher;
    STATUS status = NOT_OK;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SWUpgradeServiceInit", "ENTRY!!!"));

    try
    {
        DBus::Connection bus = DBus::Connection::SessionBus();

        f_SWUpgradeServiceProxy = new SWUpgradeServiceProxy(bus,SWUPGRADE_SERVER_PATH,SWUPGRADE_SERVER_NAME);

        if (f_SWUpgradeServiceProxy != NULL)
        {
            SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SWUpgradeServiceInit","SWUpgradeServiceProxy class instantiated"));

            f_SWUpgradeServiceProxy->setSWUpgradeProxyInstance(f_SWUpgradeServiceProxy);

            // May be required if any signal notification enabled in SWUpgrade Adaptor
            //SWUpgradeServiceProxyDispatcher.enter();
            status = OK;
        }

        else
        {
            while(1)
            {
                /* TODO: Thread exit to be analysed and implemented */
                sleep(100);
            }
        }
    }
    catch(DBus::Error e)
    {

        SWUPGRADE_DBG( "Failed to get DBUS - session bus");

        while(1)
            {
                /* TODO: Thread exit to be analysed and implemented */
                sleep(100);
            }
    }
    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SWUpgradeServiceInit:","return status %x",status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SWUpgradeServiceInit","EXIT!!!"));
    return status;
}

/*******************************************************************************
 *  Function Name     : SWUpgradeServiceRFRemoteCheckUpgrade
 *  Description       : Invokes the dbus interface which will check upgrade
 *                      required or not
 *
 *  Parameters        : [IN] device_id          -  device identification
 *                    : [IN] dev_id_length      -  length of the device ID
 *                      [IN] sw_upgrade_params  -  sw upgrade params
 *                      [OUT] upradability_info -  upgradibility information
 *  Returns           : returns the sw upgrade status SW_UPGRADE_API_STATUS
 ******************************************************************************/
SW_UPGRADE_API_STATUS SWUpgradeServiceRFRemoteCheckUpgrade(UBYTE *device_id, USHORT dev_id_length,
                                                           SW_UPGRADE_PARAMS *sw_upgrade_params,
                                                           SW_UPGRADABILTY_INFO *upradability_info)
{
    UBYTE i = 0;
    std::vector< uint8_t > dev_id;
    SW_UPGRADE_API_STATUS ret_status = SW_UPGRADE_STATUS_NOT_OK;
    UBYTE *source_file_path = NULL;
    STATUS status = NOT_OK;
    SWUPGRADE_MODE upgrade_mode;
    SWUPGRADE_SOURCE_TYPE upgrade_src_type;
    DBus::Struct< uint32_t, uint32_t, std::string > info;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SWUpgradeServiceRFRemoteCheckUpgrade", "ENTRY!!!"));

    source_file_path = sw_upgrade_params->src_info.data.file_path;
    status = ConvertMwUpgradeModeToRf4ceUpgradeMode(sw_upgrade_params->mode, &upgrade_mode);
    if (status == OK)
    {
        status = ConvertMwSrcTypeToRf4ceSrcType(sw_upgrade_params->src_info.src_type, &upgrade_src_type);
        if (status == OK)
        {
            /* Populate upgradeSrc vector with source_file_path */
            std::vector< uint8_t > upgrade_src ((const char *)source_file_path,
                                                (const char *)(source_file_path + strlen((const char *)source_file_path)));

            /* Populate device id vector with input device ID */
            for (i=0; i<dev_id_length; i++)
            {
                dev_id.push_back(device_id[i]);
            }
            /* Invoke DBUS service for check device sw upgrade */
            SWUpgradeServiceProxy::getSWUpgradeProxyInstance()->checkDeviceSWUpgradeRequired(dev_id, upgrade_src_type,
                    upgrade_src, upgrade_mode, info, (uint32_t&)ret_status);
            if (ret_status == SW_UPGRADE_STATUS_OK)
            {
                upradability_info->status = ConvertRf4ceToMwUpgradabilityStatus((SW_UPGRADE_STATUS)info._1);

                ret_status = (ERR_IS_OK(strcpy_s((char *)(&upradability_info->sw_version[0]), SW_UPGRADE_VERSION_MAX_LEN,
                                       (const char *)(&info._3[0]))))? SW_UPGRADE_STATUS_OK : SW_UPGRADE_STATUS_NOT_OK;

                if (upradability_info->status == SW_UPGRADABILTY_STATUS_ERROR)
                {
                    upradability_info->err_reason = ConvertRf4ceToMwUpgradabilityErrorReason((SW_UPGRADE_ERROR_REASON)info._2);
                }
            }

        }
    }

    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SWUpgradeServiceRFRemoteCheckUpgrade","return status : %d", ret_status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SWUpgradeServiceRFRemoteCheckUpgrade", "EXIT!!!"));
    return ret_status;
}

/*******************************************************************************
 *  Function Name     : SWUpgradeServiceRFRemoteGetStatus
 *  Description       : Invokes the dbus interface which will set the swupgrade parameters
 *
 *  Parameters        : [IN] device_id        - device identification
 *                    : [IN] dev_id_length    - length of the device ID
 *                      [OUT] status_info     - status information
 *  Returns           : returns the sw upgrade status SW_UPGRADE_API_STATUS
 ******************************************************************************/
SW_UPGRADE_API_STATUS SWUpgradeServiceRFRemoteGetStatus(UBYTE *device_id, USHORT dev_id_length,
                                                        SW_UPGRADE_STATUS_INFO *status_info)
{
    UBYTE i = 0;
    std::vector< uint8_t > dev_id;
    SW_UPGRADE_API_STATUS ret_status = SW_UPGRADE_STATUS_NOT_OK;
    DBus::Struct< uint32_t, uint32_t, uint32_t, std::string, ::DBus::Struct< uint32_t, uint32_t, std::string > > info;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SWUpgradeServiceRFRemoteGetStatus", "ENTRY!!!"));

    /* Populate device id vector with input device ID */
    for (i=0; i<dev_id_length; i++)
    {
        dev_id.push_back(device_id[i]);
    }

    /* Invoke DBUS service for SW Upgrade get status */
    SWUpgradeServiceProxy::getSWUpgradeProxyInstance()->getDeviceSWUpgradeStatus(dev_id, info, (uint32_t&)ret_status);

    if (ret_status == SW_UPGRADE_STATUS_OK)
    {
        status_info->upgrade_state = ConvertRf4ceToMwUpgradeState((UPGRADE_STATE)info._1);
        status_info->upgrade_status = ConvertRf4ceToMwUpgradeStatus((UPGRADE_STATUS)info._2);
        status_info->upgrade_percent = (UBYTE)info._3;

        ret_status = (ERR_IS_OK(strcpy_s((char *)(&status_info->sw_version[0]), SW_UPGRADE_VERSION_MAX_LEN,
                                       (const char *)(&info._4[0]))))? SW_UPGRADE_STATUS_OK : SW_UPGRADE_STATUS_NOT_OK;

        status_info->error_info.error_reason = ConvertRf4ceToMwUpgradeStatusError((UPGRADE_ERROR_REASON)info._5._1);
        status_info->error_info.error_id = info._5._2;
    }

    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SWUpgradeServiceRFRemoteGetStatus"," return status :%x",ret_status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SWUpgradeServiceRFRemoteGetStatus", "EXIT!!!"));
    return ret_status;
}

/*******************************************************************************
 *  Function Name     : SWUpgradeServiceRFRemoteCancelUpgrade
 *  Description       : Invokes the dbus interface which will set the swupgrade parameters
 *
 *  Parameters        : [IN] device_id        - device identification
 *                    : [IN] dev_id_length    - length of the device ID
 *
 *  Returns           : returns the sw upgrade status SW_UPGRADE_API_STATUS
 ******************************************************************************/
SW_UPGRADE_API_STATUS SWUpgradeServiceRFRemoteCancelUpgrade(UBYTE * device_id, USHORT dev_id_length)
{
    UBYTE i = 0;
    std::vector< uint8_t > dev_id;
    SW_UPGRADE_API_STATUS ret_status = SW_UPGRADE_STATUS_INVALID_PARAMETER;

    SWUPGRADE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SWUpgradeServiceRFRemoteCancelUpgrade", "ENTRY!!!"));

    if (device_id != NULL)
    {
        /* Populate device id vector with input device ID */
        for (i=0; i<dev_id_length; i++)
        {
            dev_id.push_back(device_id[i]);
        }

        /*Invoke DBUS service for SW Upgrade */
        ret_status = (SW_UPGRADE_API_STATUS)SWUpgradeServiceProxy::getSWUpgradeProxyInstance()->setSWupgradeCancel(dev_id);
    }

    SWUPGRADE_DBG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "SWUpgradeServiceRFRemoteCancelUpgrade", "return status : %x", ret_status));
    SWUPGRADE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SWUpgradeServiceRFRemoteCancelUpgrade","EXIT!!!"));
    return ret_status;
}



