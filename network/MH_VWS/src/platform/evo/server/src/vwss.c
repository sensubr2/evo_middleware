/*
 * Copyright (c) NDS Limited 2012
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 *
 * File :        vwss.c
 * Description : VWSS (server) initialisation and shutdown.
 */

#include <stdbool.h>
#include "system_common.h"

#include "systemalarm.h"
#include "systemtime.h"
#include "systemstring.h"
#include "systemlocator.h"

#include "vwss_common.h"
#include "vwss_conv.h"
#include "vwss_private.h"
#include "vwss_diag.h"
#include "vwss_cfg.h"
#include "vws_mem.h"
#include "vwss_thr_server.h"
#include "vwss_itc_types.h"

#include "vws_init_helper.h"
#include "vwss_server.h"
#include "vws_common.h"
#include "vwss_api.h"
#include "vws_evo.h"
#ifdef ALIGN_WITH_OVP
#include "nwm.h"
#endif /*ALIGN_WITH_OVP*/


#include "systemutil_json.h"

static const struct vws_submodule f_thr_submodules[] = {
    {"DIAG",               VWSS_InitialiseDiagnostics, VWSS_UninitialiseDiagnostics,   VWS_SERVER_MODULE_ALL},
    {"SYSTEMSTRING",       SYSTEMSTRING_Init,          SYSTEMSTRING_Term,              VWS_SERVER_MODULE_ALL},
    {"VWS MEMORY",         VWS_InitMemory,             VWS_UninitMemory,               VWS_SERVER_MODULE_ALL},
    {"VWSS SERVER THREAD", VWSS_SV_THR_Init,           VWSS_SV_THR_Term,               VWS_SERVER_MODULE_ALL},
    {"VWSS API" ,          VWSS_API_Init,              VWSS_API_Terminate,             VWS_SERVER_MODULE_ALL},
};

const struct vws_submodule f_submodules[] = {
    {"SYSTEMLOCATOR",    SYSTEMLOCATOR_Init,        SYSTEMLOCATOR_Term,  VWS_SERVER_MODULE_ALL},
    {"SYSTEMALARM",      SYSTEMALARM_Init,          SYSTEMALARM_Term,    VWS_SERVER_MODULE_ALL},
    {"SYSTEMTIME",       SYSTEMTIME_Init,           SYSTEMTIME_Term,     VWS_SERVER_MODULE_ALL},
};


static uint16_t  vwssActivatedModules = VWS_SERVER_MODULE_ALL;

/*******************/
/* Local functions */
/*******************/
/** Initialise the server thread and everything it depends on.
 *
 * @retval VWS_STATUS_OK Thread initialised.
 *
 * @retval VWS_STATUS_FAILED Generic failure.
 */
static SYSTEM_STATUS InitialiseSvrThread(void)
{
    SYSTEM_STATUS status;

    status = VWS_IH_Init(f_thr_submodules, ARRAY_SIZE(f_thr_submodules));

    return status;
}

/** Terminate the server thread and everything it depends on.
 *
 * This function blocks until the thread joins. This only happens
 * after all posted messages have been processed.
 *
 * @retval VWS_STATUS_OK Thread terminated.
 *
 * @retval VWS_STATUS_FAILED Generic failure.
 */
static SYSTEM_STATUS TermSvrThread(void)
{
    SYSTEM_STATUS status;

    status = VWS_IH_Term(f_thr_submodules, ARRAY_SIZE(f_thr_submodules));

    return status;
}

SYSTEM_STATUS VWSS_Init(void)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;

    VWSS_LOG_FN_ENTRY();

    status = VWS_IH_Init(f_submodules, ARRAY_SIZE(f_submodules));

    if (SYSTEM_STATUS_IS_OK(status))
    {
        if(VWS_Init() == VWS_STATUS_OK)
        {
            status = VWSS_SV_GetServerModeConfiguration(&vwssActivatedModules);
            VWSS_LOG_WARN(("Initialise: VWS activated modules are: [0x%x] : [BCCM,MONITOR,MEDIA,PL,MD]", vwssActivatedModules));

            if (vwssActivatedModules == VWS_SERVER_MODULE_NONE)
            {
                VWSS_LOG_ERROR(("VWS mode: proxy only"));
                status = VWS_STATUS_OK;
            }
            else if (InitialiseSvrThread() == VWS_STATUS_OK)
            {
                status = VWS_STATUS_OK;
            }
            /* else status = VWS_STATUS_OK */
            else
            {
                VWSS_LOG_ERROR(("VWSS_Init Error"));
            }
#ifdef ALIGN_WITH_OVP
            if(VWS_STATUS_OK == status)
            {
                status = VWS_NWM_Init();
            }
#endif /*ALIGN_WITH_OVP*/
        }
        else
        {
            VWSS_LOG_ERROR(("VWS_Init failed"));
        }
    }
    else
    {
        VWSS_LOG_ERROR(("VWS Sub module init failed"));
    }

    VWSS_LOG_RETURN(("status=0x%08x", status));
    VWSS_LOG_FN_EXIT(status);

    return status;
}

void VWS_GetServerActivatedModules(uint16_t *pServerBmp)
{
    *pServerBmp = vwssActivatedModules;
}

