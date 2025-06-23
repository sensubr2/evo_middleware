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
  * systemui_native.c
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

#include "systemui_native.h"
#include "systemui_configurations.h"
#include "systemui_render.h"
#include "systemui_logger.h"

static STATUS ProcessActionOnTimeExpiry(_in_ TAG user_data);
static ULONG f_volumebar_timer_id = INVALID_TIMER_ID;
static BOOLEAN f_systemui_visibility = FALSE;

void SYSTEMUI_VolumeChangeEventCallback(SHORT volume_level)
{
    EPGE_ENTRY_DBG(("SYSTEMUI_VolumeChangeEventCallback"));
    if (f_systemui_visibility)
    {
        SYSTEMUI_StopVolumeBarTimer();
        SYSTEMUI_StartVolumebarTimer();
        SYSUIUXHDLR_ComputeVolumePlane(volume_level);
        SYSUIUXHDLR_DisplayVolumePlane(TRUE);
    }
    EPGE_DBG(("SYSTEMUI_VolumeChangeEventCallback SYSTEMUI_TYPE_VOLUME_LEVEL volume_level[%d] f_systemui_visibility[%d]", volume_level, f_systemui_visibility));

    EPGE_EXIT_DBG(("SYSTEMUI_VolumeChangeEventCallback"));
}

void SYSTEMUI_MuteChangeEventCallback(BOOLEAN mute_state)
{
    EPGE_ENTRY_DBG(("SYSTEMUI_MuteChangeEventCallback"));

    if (f_systemui_visibility)
    {
        SYSUIUXHDLR_SetVisibleMutePlane(mute_state);
        SYSUIUXHDLR_DisplayVolumePlane(FALSE);
    }
    EPGE_DBG(("SYSTEMUI_MuteChangeEventCallback SYSTEMUI_TYPE_MUTE_STATUS mute_state[%d] f_systemui_visibility[%d]", mute_state, f_systemui_visibility));

    EPGE_EXIT_DBG(("SYSTEMUI_MuteChangeEventCallback"));
}

void SYSTEMUI_SetVisibility(BOOLEAN visibility)
{
    EPGE_ENTRY_DBG(("SYSTEMUI_SetVisibility"));
    f_systemui_visibility = visibility;
    EPGE_DBG(("SYSTEMUI_SetVisibility  f_systemui_visibility[%d]", f_systemui_visibility));
    EPGE_EXIT_DBG(("SYSTEMUI_SetVisibility"));
}

void SYSTEMUI_StopVolumeBarTimer(void)
{
    EPGE_ENTRY_DBG(("SYSTEMUI_StopVolumeBarTimer"));

    EPGE_DBG(("SYSTEMUI_StopVolumeBarTimer(): f_volumebar_timer_id [%u]", f_volumebar_timer_id));
    if (f_volumebar_timer_id != INVALID_TIMER_ID)
    {
        TIMERUTIL_StopTimer(f_volumebar_timer_id);
        f_volumebar_timer_id = INVALID_TIMER_ID;
    }
    EPGE_EXIT_DBG(("SYSTEMUI_StopVolumeBarTimer"));
}

STATUS SYSTEMUI_StartVolumebarTimer(void)
{
    SYSTEMUI_CONFIGURATION* config = SYSTEMUI_GetUXSettings();
    SHORT display_timeout_ms = config->vol_config.timeout * SYSTEMUI_SECS_TO_MS;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("SYSTEMUI_StartVolumeBarTimer"));
    if (display_timeout_ms)
    {
        TIMERUTIL_StartTimer(&f_volumebar_timer_id, display_timeout_ms, ProcessActionOnTimeExpiry, NULL);
        status = OK;
    }
    EPGE_DBG(("SYSTEMUI_StartVolumeBarTimer(): f_volumebar_timer_id [%u] wait_time = %d",
        f_volumebar_timer_id, display_timeout_ms));
    EPGE_EXIT_DBG(("SYSTEMUI_StartVolumeBarTimer"));
    return status;
}

static STATUS ProcessActionOnTimeExpiry(_in_ TAG user_data)
{
    EPGE_ENTRY_DBG(("ProcessActionOnTimeExpiry"));
    SYSUIUXHDLR_DisplayVolumePlane(FALSE);
    EPGE_EXIT_DBG(("ProcessActionOnTimeExpiry"));
    return OK;
}


