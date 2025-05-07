/*
    Copyright (c) NDS Limited 2014

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include <string.h>

/*xtv include include */
#include "xtvtypes.h"
#include "uplayer.h"

    /* ANSI includes */
#include "type.h"
#include "apitype.h"
#include "apixdbg.h"
#include "apicontext.h"

#include "parambagtypes.h"
#include "parambagapi.h"

#include "navitypes.h"
#include "naviapi.h"

/*cmcf include */
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_xml.h"
#include "systemalarm.h"
#include "systemconfig.h"

/*ssm upnp  include */
#include "system_common.h"
#include "ssm_common.h"
#include "ssm_upnp.h"
#include "ssm_upnp_device.h"

/* Intermodule includes*/
#include "xt_t048.h"
#include "coredbg.h"
#include "ca_core.h"
#include "httpserver_api.h"
#include "content_util.h"
#include "ms.h"
#include "sac_support.h"

/* Component Includes */
#include "coredbg.h"
#include "content_util.h"

#include "svm_remote_device.h"
#include "svm_client.h"
#include "hnsm_api.h"
#include "hnsm_common.h"
#include "hnsm_internal.h"
#include "hnsm_xml.h"
#include "hnsm_mem.h"
#include "hnsm_xml_util.h"
#include "hnsm_srv_list.h"
#include "hnsm_srv.h"
#include "hnsm_srv_util.h"
#include "hnsm_srv_session.h"
#include "hnsm_srv_avt.h"
#include "hnsm_log.h"
#include "hnsm_srv_svm.h"
#include "hnsm_srv_horizontal_dev.h"
#include "hnsm_srv_horizontal_dev_request_validator.h"

#include "sac_support.h"
#include "api_upnp.h"
#ifndef ENABLE_VWS_SUPPORT
#include "ums_dm_mw_if.h"
#else
#include "vwss_api_types.h"
#include "vwss_transcoder.h"
#endif

#ifdef ENABLE_VWS_SUPPORT
HNSM_INT_STATUS HNSMS_PerformPVRTranscodeSourceURLValidation(UBYTE* src_url, ULONG* profile_id)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_OK;
    VWSS_URI_EXTRACT  uri_extract;

    HNSM_DECLARE_FUNCTION(("HNSMS_PerformSourceURLValidation"));

    memset(&uri_extract, 0x00, sizeof(VWSS_URI_EXTRACT));
#ifdef ENABLE_SYNC_AND_GO
    if(VWSS_API_STATUS_OK != VWSS_Transcode_ParseUri(
                        src_url,
                        &uri_extract))

    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,
                                 "[CONTENT STREAMING/ CONTENT TRANSFER] parsing session->src_url %s  failed",
                                 src_url));

        hnsm_status = HNSM_INT_STATUS_NOT_OK;
    }
    else
    {
        *profile_id = uri_extract.extract.content_streaming.profile_id;
    }
#endif /* ENABLE_SYNC_AND_GO */
    return hnsm_status;
}
#else
HNSM_INT_STATUS HNSMS_PerformPVRTranscodeSourceURLValidation(UBYTE* src_url, ULONG* profile_id)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_OK;
    UMS_DM_URI_EXTRACT  uri_extract;

    HNSM_DECLARE_FUNCTION(("HNSMS_PerformSourceURLValidation"));

    memset(&uri_extract, 0x00, sizeof(UMS_DM_URI_EXTRACT));
    if(OK != UMS_DM_MW_IF_ParseUri(
                    src_url,
                    &uri_extract))

    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,
                                 "[CONTENT STREAMING/ CONTENT TRANSFER] parsing session->src_url %s  failed",
                                 src_url));

        hnsm_status = HNSM_INT_STATUS_NOT_OK;
    }
    else
    {
        *profile_id = uri_extract.extract.content_streaming.profile_id;
    }
    return hnsm_status;
}
#endif

