/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  AppEngine
 *  Task/Module Name    :  Engine interface for software update Module
 *  File Name           :  swupdate.c
 *  Author              :  Uvaraja Pandian
 *  Originated          :
 *
 *************************************************************************************/
/* General Includes */
#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"
#include "xt_t048.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apicagen.h"
#include "apisvm.h"
#include "appevent.h"
#include "api_cmm.h"
#include "apiinit.h"
#include "apisienq.h"
#include "apigui.h"
#include "locator.h"
#include "api_dev_swupgrade.h"
#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#endif

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#endif

#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#endif

/* Internal includes */
#include "appbase.h"
#include "parental.h"
#include "videoguard.h"
#include "appenglog.h"
#include "swupdate.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_SWUPDATE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

STATUS ENGAPISWUpdateCreateSession(_in_ SW_UPGRADE_DEVICE *device,
                                               _out_ ULONG *session_id)
{
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPISWUpdateCreateSession"));

    if ((device == NULL) || (session_id == NULL))
    {
        EPGE_ERROR_DBG(("ENGAPISWUpdateCreateSession: NULL input passed"));
        status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
    }
    else
    {
        status = APICreateSWUpgradeSession(device, session_id);
        EPGE_DBG(("ENGAPISWUpdateCreateSession: deviceType[0x%X] session_id[%d]", device->device, *session_id));
    }
    if (status == SW_UPGRADE_STATUS_TIMED_OUT || status == SW_UPGRADE_STATUS_INVALID_PARAMETER)
    {
        status = SW_UPGRADE_STATUS_NOT_OK;
    }
    EPGE_DBG(("ENGAPISWUpdateCreateSession: status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPISWUpdateCreateSession"));

    return status;
}

STATUS ENGAPISWUpdateDestroySession(_in_ ULONG session_id)
{
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPISWUpdateDestroySession"));

    if (session_id == SW_UPGRADE_INVALID_SESSION_ID)
    {
        EPGE_ERROR_DBG(("ENGAPISWUpdateDestroySession: INVALID input passed"));
        status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
    }
    else
    {
        status = APIDestroySWUpgradeSession(session_id);
        EPGE_DBG(("ENGAPISWUpdateDestroySession: session_id[%d]", session_id));
    }
    if (status == SW_UPGRADE_STATUS_TIMED_OUT || status == SW_UPGRADE_STATUS_INVALID_PARAMETER)
    {
        status = SW_UPGRADE_STATUS_NOT_OK;
    }
    EPGE_DBG(("ENGAPISWUpdateDestroySession: status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPISWUpdateDestroySession"));

    return status;
}

STATUS ENGAPISWUpdateSetParams(_in_ ULONG session_id, _in_ SW_UPGRADE_PARAMS *params)
{
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPISWUpdateSetParams"));

    if ((session_id == SW_UPGRADE_INVALID_SESSION_ID) || (params == NULL))
    {
        EPGE_ERROR_DBG(("ENGAPISWUpdateSetParams: INVALID input passed"));
        status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
    }
    else
    {
        status = APISetSWUpgradeParams(session_id, params);
        EPGE_DBG(("ENGAPISWUpdateSetParams: session_id[%d] mode[%d] src_type[%d]",
                        session_id, params->mode, params->src_info.src_type));
    }
    if (status == SW_UPGRADE_STATUS_TIMED_OUT || status == SW_UPGRADE_STATUS_INVALID_PARAMETER)
    {
        status = SW_UPGRADE_STATUS_NOT_OK;
    }
    EPGE_DBG(("ENGAPISWUpdateSetParams: status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPISWUpdateSetParams"));

    return status;
}

STATUS ENGAPISWUpdateStart(_in_ ULONG session_id)
{
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPISWUpdateStart"));

    if (session_id == SW_UPGRADE_INVALID_SESSION_ID)
    {
        EPGE_ERROR_DBG(("ENGAPISWUpdateStart: INVALID input passed"));
        status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
    }
    else
    {
        status = APIUpgradeDeviceSW(session_id);
        EPGE_DBG(("ENGAPISWUpdateStart: session_id[%d]", session_id));
    }
    if (status == SW_UPGRADE_STATUS_TIMED_OUT || status == SW_UPGRADE_STATUS_INVALID_PARAMETER)
    {
        status = SW_UPGRADE_STATUS_NOT_OK;
    }
    EPGE_DBG(("ENGAPISWUpdateStart: status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPISWUpdateStart"));

    return status;
}

STATUS ENGAPISWUpdateStop(_in_ ULONG session_id)
{
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPISWUpdateStop"));

    if (session_id == SW_UPGRADE_INVALID_SESSION_ID)
    {
        EPGE_ERROR_DBG(("ENGAPISWUpdateStop: INVALID input passed"));
        status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
    }
    else
    {
        status = APICancelDeviceSWUpgrade(session_id);
        EPGE_DBG(("ENGAPISWUpdateStop: session_id[%d]", session_id));
    }
    if (status == SW_UPGRADE_STATUS_TIMED_OUT || status == SW_UPGRADE_STATUS_INVALID_PARAMETER)
    {
        status = SW_UPGRADE_STATUS_NOT_OK;
    }
    EPGE_DBG(("ENGAPISWUpdateStop: status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPISWUpdateStop"));

    return status;
}

STATUS ENGAPISWUpdateCheck(_in_ ULONG session_id, _in_ SW_UPGRADE_PARAMS *params,
                                    _out_ SW_UPGRADABILTY_INFO *info)
{
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPISWUpdateCheck"));

    if ((session_id == SW_UPGRADE_INVALID_SESSION_ID) 
            || (params == NULL)
            || (info == NULL))
    {
        EPGE_ERROR_DBG(("ENGAPISWUpdateCheck: INVALID input passed"));
        status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
    }
    else
    {
        status = APICheckSWUpgrade(session_id, params, info);
        EPGE_DBG(("ENGAPISWUpdateCheck: session_id[%d] mode[%d] src_type[%d] up_status[%d] err_reason[%d]", 
                        session_id, params->mode, params->src_info.src_type,
                        info->status, info->err_reason));
    }
    if (status == SW_UPGRADE_STATUS_TIMED_OUT || status == SW_UPGRADE_STATUS_INVALID_PARAMETER)
    {
        status = SW_UPGRADE_STATUS_NOT_OK;
    }
    EPGE_DBG(("ENGAPISWUpdateCheck: status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPISWUpdateCheck"));

    return status;
}

STATUS ENGAPISWUpdateGetStatus(_in_ ULONG session_id,
                                    _out_ SW_UPGRADE_STATUS_INFO *status_info)
{
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPISWUpdateGetStatus"));

    if ((session_id == SW_UPGRADE_INVALID_SESSION_ID)
            || (status_info == NULL))
    {
        EPGE_ERROR_DBG(("ENGAPISWUpdateGetStatus: INVALID input passed"));
        status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
    }
    else
    {
        status = APIGetDeviceSWUpgradeStatus(session_id, status_info);
        EPGE_DBG(("ENGAPISWUpdateGetStatus: session_id[%d] State[%d] Status[%d] Percent[%d]",
                        session_id, status_info->upgrade_state,
                        status_info->upgrade_status, status_info->upgrade_percent));
    }
    if (status == SW_UPGRADE_STATUS_TIMED_OUT || status == SW_UPGRADE_STATUS_INVALID_PARAMETER)
    {
        status = SW_UPGRADE_STATUS_NOT_OK;
    }
    EPGE_DBG(("ENGAPISWUpdateGetStatus: status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPISWUpdateGetStatus"));

    return status;
}

STATUS ENGAPIGetSoftwareVersion(_in_ SW_UPGRADE_DEVICE *device,
                                        _out_ UBYTE *sw_version)
{
    SW_UPGRADE_API_STATUS status = SW_UPGRADE_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIGetSoftwareVersion"));

    if ((device == NULL)
            || (sw_version == NULL))
    {
        EPGE_ERROR_DBG(("ENGAPIGetSoftwareVersion: INVALID input passed"));
        status = SW_UPGRADE_STATUS_INVALID_PARAMETER;
    }
    else
    {
        status = APIGetDeviceSWVersion(device, sw_version);
        EPGE_DBG(("ENGAPIGetSoftwareVersion: sw_version[%s]", sw_version));
    }
    if (status == SW_UPGRADE_STATUS_TIMED_OUT || status == SW_UPGRADE_STATUS_INVALID_PARAMETER)
    {
        status = SW_UPGRADE_STATUS_NOT_OK;
    }
    EPGE_DBG(("ENGAPIGetSoftwareVersion: status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIGetSoftwareVersion"));

    return status;
}

