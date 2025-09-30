/*****************************************************************************
*  Copyright (c) 2010       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution PVR Metadata
*  Task/Module Name     : PVR
*  File Name            : pvr_if.c
*  Author               :
*  Originated           :
*
*  Description          : PVR Interface
*
******************************************************************************/
#ifdef __cplusplus
    extern "C" {
#endif

/* Std includes */
#include "type.h"

/* System common headers */
#include "device.h"
#include "apitype.h"
#include "sqlite3.h"

/* General includes */
#include "system_common.h"
#include "systemitc_api.h"

/* API includes */
#include "pcdbif.h"
#include "apitype.h"
#include "memcfg.h"
#include "locator.h"
#include "gsa.h"
#include "gs_common.h"
#include "system_common.h"
#include "dp_api.h"
#include "dp_db_planner.h"
#include "dbo_plugin_if.h"


/* PVR includes */
#include "dp_api.h"
#include "ppvr_if.h"
#include "pvr_log.h"


SYSTEM_STATUS PPVR_API_Init(void)
{
    SYSTEM_STATUS     ret_status  = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION("PPVR_API_Init");
    PVR_LOG_FN_ENTRY();

    ret_status = PPVR_Init();

    PVR_LOG_FN_EXIT(ret_status);
    return ret_status;
}

#ifdef __cplusplus
}
#endif

