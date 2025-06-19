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
  * systemui_render.c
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
#include "systemui_app.h"
#include "systemui_native.h"
#include "systemui_logger.h"
#include "systemui_if.h"

STATUS SYSTEMUIAPP_Init(void)
{
    STATUS ret_status = OK;
    SYSTEMUI_CONFIGURATION * settings_config = NULL;

    EPGE_ENTRY_DBG(("SYSTEMUIAPP_Init"));

    if (SYSTEMUI_IsInitialized())
    {
        settings_config = SYSTEMUI_GetUXSettings();
        if (settings_config != NULL)
        {
            ret_status = SYSUIUXHDLR_PrepareMutePlane(settings_config);
            if (ret_status == OK)
            {
                ret_status = SYSUIUXHDLR_PrepareVolumePlane(settings_config);
                EPGE_DBG(("SYSTEMUIAPP_Init VolumePlane[0x%X]", ret_status));
                SYSTEM_RegisterSystemUIHandlerVolume(SYSTEMUI_VolumeChangeEventCallback);
                SYSTEM_RegisterSystemUIHandlerMute(SYSTEMUI_MuteChangeEventCallback);
            }
            else
            {
                EPGE_ERROR_DBG(("SYSTEMUIAPP_Init Failed to create mute plane"));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("SYSTEMUIAPP_Init Failed to get the setting UI config"));
        }

    }

    EPGE_EXIT_DBG(("SYSTEMUIAPP_Init"));
    return ret_status;
}

STATUS SYSTEMUIAPP_DeInit(void)
{
    STATUS ret_status = OK;
    EPGE_ENTRY_DBG(("SYSTEMUIAPP_DeInit"));

    if (SYSTEMUI_IsInitialized())
    {
        SYSTEM_RegisterSystemUIHandlerVolume(NULL);
        SYSTEM_RegisterSystemUIHandlerMute(NULL);
        ret_status = SYSUIUXHDLR_DestroyMutePlane();

        if (ret_status == OK)
        {
            ret_status = SYSUIUXHDLR_DestroyVolumePlane();
            EPGE_DBG(("SYSTEMUIAPP_DeInit VolumePlane[0x%X]", ret_status));
        }
        else
        {
            EPGE_ERROR_DBG(("SYSTEMUIAPP_DeInit Failed to destroy mute plane"));
        }
    }
    SYSTEMUI_StopVolumeBarTimer();

    EPGE_EXIT_DBG(("SYSTEMUIAPP_DeInit"));
    return ret_status;
}

STATUS SYSTEMUIAPP_SetVisible(_in_ BOOLEAN visibility)
{
    STATUS ret_status = OK;
    BOOLEAN is_mute = FALSE;

    EPGE_ENTRY_DBG(("SYSTEMUIAPP_SetVisible"));

    EPGE_DBG(("SYSTEMUIAPP_SetVisible visibility[%d]", visibility));

    if (visibility == TRUE)
    {
        ENGAPISystemGetMuteState(&is_mute);
        SYSUIUXHDLR_SetVisibleMutePlane(is_mute);

        EPGE_DBG(("SYSTEMUIAPP_SetVisible is_mute[%d]", is_mute));
    }
    else
    {
        SYSUIUXHDLR_SetVisibleMutePlane(FALSE);
        SYSUIUXHDLR_DisplayVolumePlane(FALSE);
    }
    SYSTEMUI_SetVisibility(visibility);

    EPGE_EXIT_DBG(("SYSTEMUIAPP_SetVisible"));
    return ret_status;
}

