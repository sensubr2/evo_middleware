/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider REF DEVICES API
*  Task/Module Name    : SP REF DEVICES
*  File Name           : vwss_sp_ref_devices_resp.c
*  Author              : Devendra Rao, Anil Chatty
*  Originated          : 28-June-2016
*
*  Description         : This file provides the interfaces to interact
*                        with the REF DEVICES API module
*
******************************************************************************/

    /* CMCF Includes */
#include <stdio.h>
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "dbengine_api.h"
#include "systemutil_json.h"
#include "threadpool_api.h"

#include "device.h"
#include "xtv1_037.h"
#include "suppress.h"

#include "apitype.h"
#include "apisienq.h"
#include "apirtc.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apidev.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"
#include "apidld.h"
#include "content_util.h"

#include "dvb.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "service_common.h"
#include "apidlddg.h"
/* APP ENGINE INCLUDES */
#include "appbase.h"
#include "streamstate.h"
#include "parental.h"
#include "remoteaction.h"
#include "transportstream.h"
#include "videoguard.h"
#include "dvbsim.h"
#include "storage.h"
#include "vws_mem.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtveim.h"
#include "storage.h"
#include "storage_api.h"
#include "context.h"
#include "diagnostics.h"
#include "stream.h"
#include "system.h"
#include "xtvcontrol.h"
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
#include "pluggabledevice.h"
#include "wifi.h"
#endif

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

#ifdef FEATURE_BLUETOOTH
#include "bluetooth.h"
#endif

    /* VWSS includes */
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_req_types.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_util.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_sp_common.h"

#include "vws_platform.h"
#include "vwss_sp_ref_platform.h"

#ifdef ENABLE_NOTIFICATION_SERVER_SUPPORT
#include "vwss_sp_ref_devices.h"
#endif /* ENABLE_NOTIFICATION_SERVER_SUPPORT */

#if defined(ENABLE_REF_API_SUPPORT) && defined(ENABLE_CMAF_2_0)
#include "cmaf_ref_plugin.h"
#endif

#include "vws_cmn_cfg.h"
#include "lpsapi_common.h"
#include "dpp_pvr_api.h"
#include "vwss_ctx_cache.h"




static SYSTEM_STATUS  ProcessFormatRequest(SP_REF_PLATFORM_CONTEXT *ctx);

static SYSTEM_STATUS  ProcessFactoryResetRequest(SP_REF_PLATFORM_CONTEXT *ctx);
#ifdef ENABLE_NOTIFICATION_SERVER_SUPPORT
void APPENGINE_TMS_SendMGWSystemState(const char *prop_name, const char *str);
#endif /* ENABLE_NOTIFICATION_SERVER_SUPPORT */

/******************************************************************************
 *  Function Name : VWSS_SP_Ref_Platform_ExecReqAndFrameJSONResp
 *****************************************************************************/
 /*!
 *  \brief          An interface to process request.
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_Ref_Platform_ExecReqAndFrameJSONResp(SP_REF_PLATFORM_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();
    if (!ctx)
    {
        VWSS_LOG_ERROR(("VWSS_SP_Ref_Platform_ExecReqAndFrameJSONResp Invalid parameters failed.."));
        return status;
    }
    if (ctx->ref_platform_req_type == REF_PLATFORM_REQ_TYPE_STORAGE_FORMAT)
    {
        if(!SYSTEM_STATUS_IS_OK(status = ProcessFormatRequest(ctx)))
        {
            VWSS_LOG_ERROR(("FramePlayoutMainJSONResponse failed.."));
        }
    }
    else if (ctx->ref_platform_req_type == REF_PLATFORM_REQ_TYPE_FACTORYRESET)
    {
        if(!SYSTEM_STATUS_IS_OK(status = ProcessFactoryResetRequest(ctx)))
        {
            VWSS_LOG_ERROR(("FramePlayoutObjectsJSONResponse failed.."));
        }
    }
    else
    {
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    VWSS_LOG_INFO(("VWSS_SP_Ref_Platform_ExecReqAndFrameJSONResp -- Exit  STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS  ProcessFormatRequest(SP_REF_PLATFORM_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    XTV_DISK_PARTITION_TYPE partition_type = MASTER_PARTITION;

    VWSS_LOG_FN_ENTRY();

#ifdef ENABLE_NOTIFICATION_SERVER_SUPPORT
    APPENGINE_TMS_SendMGWSystemState(REF_DEVICES_HDD_FORMAT_STATUS, REF_DEVICES_HDD_FORMAT_INPROGRESS);
#endif/* ENABLE_NOTIFICATION_SERVER_SUPPORT */

    if(XSTATUS_OK != ENGAPIXtvControlFormatDiskAsync(partition_type))
    {
        status = VWSS_API_STATUS_FORMAT_FAILED;
        VWSS_LOG_INFO(("ENGAPIXtvControlFormatDiskAsync -- Exit  STATUS[0x%x]", status));
    }
    else
    {
        VWSS_API_Enable_RequestsBlock();
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS  ProcessFactoryResetRequest(SP_REF_PLATFORM_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPISystemProcessFactoryReset())
    {
        status = VWSS_API_STATUS_RESET_FACTORY_FAILED;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

