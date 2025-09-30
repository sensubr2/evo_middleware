/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider Context and Control Services
*  Task/Module Name    : SP CCS
*  File Name           : vwss_ctx_cache.c
*  Author              : Senthil Nathan D
*  Originated          : 07 mar 2106
*
*  Description         : This file provides the interfaces to cache the CCS context for async response

*
******************************************************************************/
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_json.h"

/* General Includes */
#include "type.h"
#include "xtv1_037.h"
#include "device.h"
#include "apitype.h"
#include "apisvm.h"

/* CMCF Includes */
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

/* VWSS includes */
#include "vwss_common.h"
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_req_types.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_sp_common.h"
#include "vwss_sp_ccs.h"
#include "vwss_sp_ccs_async_resp.h"
#include "vwss_ctx_cache.h"


SYSTEM_STATUS VWSS_SP_InitCtxCache(void)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;

    return status;
}

