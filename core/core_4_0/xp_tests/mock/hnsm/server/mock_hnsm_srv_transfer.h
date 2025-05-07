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
#ifndef __MOCK_HNSM_SRV_TRANSFER_H__
#define __MOCK_HNSM_SRV_TRANSFER_H__

#include <stdint.h>

#if (defined ENABLE_SYNC_AND_GO) && defined(ENABLE_MEDIA_GATEWAY)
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

/* System common headers */
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"
#ifdef FEATURE_MR_DVR_SERVER
#include "ara_server.h"
#endif

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apisienq.h"
#include "api_ffs.h"
#include "locator.h"
#include "apicontext.h"
#include "apidld.h"
#include "api_upnp.h"
#include "apicommon.h"
#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
#include "apippm.h"
#endif


/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"

/* Intermodule includes*/
#include "xt_t048.h"
//#include "coredbg.h"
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
#include "hnsm_log.h"

#include "sac_support.h"
#include "api_upnp.h"
#ifndef ENABLE_VWS_SUPPORT
#include "ums_dm_mw_if.h"
#endif

#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
#include "ppm_session.h"
#endif

#ifdef FEATURE_AMS
#include "amsdata.h"
#endif

#include "hnsm_srv_transfer.h"

/* Transfer session config parameteres */
typedef struct _HNSMS_TRANSFER_CONFIG
{
    CONTEXT_ID  context_id;
    UBYTE       content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
    ULONG       offset;
}HNSMS_TRANSFER_CONFIG;

typedef enum MEDIA_SESSION_TYPE_ {

    E_CDL_MEDIA_SESSION,            /*indicates download session */
    E_TRANSCODE_MEDIA_SESSION,      /* indicates the transcoding session*/
    E_TRANSFER_MEDIA_SESSION,       /* indicates transfer of transcoded content */
    /* NOTE: More sesssion types will be added as need arises
       When a new session type is added MAX_MEDIA_SESSION_TYPES has to be updated*/
    E_UNDEFINED_MEDIA_SESSION = 0xFFFFFFFF

} MEDIA_SESSION_TYPE;


/* Session config, used for session creation */
typedef struct _HNSMS_MEDIA_SESSION_CONFIG
{
    MEDIA_SESSION_TYPE session_type;

    union SESSION_CONFIG_UNION
    {
        HNSMS_TRANSFER_CONFIG transfer;
    }type;
}HNSMS_MEDIA_SESSION_CONFIG;

typedef ULONG   MEDIA_SESSION_HANDLE;


/**************************************************************************************
									GLOBALS
 **************************************************************************************/


/**************************************************************************************
								STATIC FUNCTIONS DECLARATION
 **************************************************************************************/


/**************************************************************************************
								EXTERNAL FUNCTIONS
 **************************************************************************************/

static HNSM_INT_STATUS mock_HNSMS_Transfer_CreateSession( 
									HNSMS_MEDIA_SESSION_CONFIG*  session_config, 
									MEDIA_SESSION_HANDLE* session_handle)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    HNSM_INT_STATUS return_value = HNSM_INT_STATUS_NOT_OK;

    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue("HNSMS_Transfer_CreateSession",
                                                                    &return_value, sizeof(return_value))))
    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
                npf_status));
    }

    return return_value;
}

#endif /* ENABLE_SYNC_AND_GO */
#endif /* __MOCK_HNSM_SRV_TRANSFER_H__ */
