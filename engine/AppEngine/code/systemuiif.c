/*
* Copyright (c) Synamedia Limited 2021
*
* P R O P R I E T A R Y & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* Synamedia Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with Synamedia Limited.
* Use of this material without an express license from Synamedia Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*/

/**
  * ============================
  * systemuiif.c
  * ============================
  */
/* Std includes */
#include "type.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_dvci.h"
#include "davinciapi.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apihdtv.h"
#include "apidld.h"
#include "apievent.h"
#include "apiusrio.h"
#include "apirtc.h"
#include "apioig.h"
#include "apierror.h"
#include "apimodem.h"
#include "apinvram.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"
#include "content_util.h"
#include "ucos.h"

#include "systemutil_common.h"
#include "system_common.h"
#include "systemconfig.h"



/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/*msp header*/
#include "msptypes.h"
#include "mspif.h"
#include "api_upnp.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

/* Girgit */
#include "gimtypes.h"

/*appmgr header files*/
#include "appmgr.h"
#include "appmgrevent.h"

/* AppEngine */
#include "appbase.h"
#include "states.h"
#include "parental.h"
#include "transportstream.h"
#include "istorage.h"
#include "data2ird.h"
#include "dvbsim.h"
#include "blocked.h"
#include "videoguard.h"
#include "context.h"
#include "system.h"

#include "systemui_configurations.h"
#include "systemui_render.h"
#include "systemui_logger.h"
#include "systemui_native.h"
#include "systemui_if.h"
#include "systemui_app.h"

STATUS ENGAPISystemUIStart(void)
{
    STATUS status = OK;
    EPGE_ENTRY_DBG(("ENGAPISystemUIStart"));

    status = SYSTEMUIAPP_Init();
    EPGE_DBG(("ENGAPISystemUIStart: status[0x%X]", status));

    EPGE_EXIT_DBG(("ENGAPISystemUIStart"));
    return status;
}

STATUS ENGAPISystemUIStop(void)
{
    STATUS status = OK;
    EPGE_ENTRY_DBG(("ENGAPISystemUIStop"));

    status = SYSTEMUIAPP_DeInit();
    EPGE_DBG(("ENGAPISystemUIStop: status[0x%X]", status));

    EPGE_EXIT_DBG(("ENGAPISystemUIStop"));
    return status;
}

STATUS ENGAPISystemUISetVisible(BOOLEAN visibility)
{
    STATUS status = OK;
    EPGE_ENTRY_DBG(("ENGAPISystemUISetVisible"));

    status = SYSTEMUIAPP_SetVisible(visibility);
    EPGE_DBG(("ENGAPISystemUISetVisible: status[0x%X] visibility[%d]", status, visibility));

    EPGE_EXIT_DBG(("ENGAPISystemUISetVisible"));
    return status;
}

STATUS ENGAPISystemUIAnimCreate(void)
{
    STATUS status = OK;
    EPGE_ENTRY_DBG(("ENGAPISystemUIAnimCreate"));

    status = SYSTEMUIANIM_Create();
    EPGE_DBG(("ENGAPISystemUIAnimCreate: status[0x%X]", status));

    EPGE_EXIT_DBG(("ENGAPISystemUIAnimCreate"));
    return status;
}

STATUS ENGAPISystemUIAnimDestroy(void)
{
    STATUS status = OK;
    EPGE_ENTRY_DBG(("ENGAPISystemUIAnimDestroy"));

    status = SYSTEMUIANIM_Destroy();
    EPGE_DBG(("ENGAPISystemUIAnimDestroy: status[0x%X]", status));

    EPGE_EXIT_DBG(("ENGAPISystemUIAnimDestroy"));
    return status;
}

STATUS ENGAPISystemUIAnimSetVisible(BOOLEAN visibility)
{
    STATUS status = OK;
    EPGE_ENTRY_DBG(("ENGAPISystemUIAnimSetVisible"));

    status = SYSTEMUIANIM_SetVisible(visibility);
    EPGE_DBG(("ENGAPISystemUIAnimSetVisible: status[0x%X] visibility[%d]", status, visibility));

    EPGE_EXIT_DBG(("ENGAPISystemUIAnimSetVisible"));
    return status;
}

