/*****************************************************************************
*  Copyright (c) 2022  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IRIS-IMPL
*  Task/Module Name    : IRIS-IMPL-API
*  File Name           : iris-impl-api.c
*  Author              : Pravin Chenthilkumar
*  Originated          :
*
*  Description         : Implementation of IRIS-IMPL APIs Init/Term
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
/* standard C library and POSIX includes */
#include <stdlib.h>

/* External dependencies */
#include "systemutil_thread.h"  /* For SYSTEMUTIL_THR_Mutex_t */
#include "systemconfig.h"       /* For SYSTEMCONFIG_* */

/* Interfaces being implemented by this file */
#include "iris-impl-api.h"

/* Internal dependencies */
#include "iris-impl-util-log.h"
#include "iris-impl-util-mem.h"
#include "iris-impl-util-thread.h"

/* Interfaces to Init/Term modules implementing MPL interfaces */
#include "iris-mpl-infra-time-impl.h"
#include "iris-mpl-live-impl.h"
#include "iris-mpl-data-impl.h"
#include "iris-mpl-event.h"
#include "iris-impl-data-section.h"
#include "iris-mpl-data-serv-api.h"
#include "iris-mpl-infra-storage-impl.h"
#include "iris-mpl-infra-sysinfo-impl.h"

#ifdef IRIS_CLIENT_PLUGIN_ARCH
#include "iris-client-api.h"
#include "iris-plugin-api.h"
#include "iris-sdk-api.h"
#endif

#include "iris-impl-common.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define IRIS_IMPL_LOG_ACTIVE_SEGID  g_IRIS_IMPL_logging_id

#define DIAG_SEGMENT_NAME           "COMMON"

#define IRIS_IMPL_TEMP_PATH_LEN     (128)

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
IRIS_IMPL_LOG_uiSegmentId_t g_IRIS_IMPL_logging_id;
static SYSTEMUTIL_THR_Mutex_t g_init_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
#ifdef IRIS_CLIENT_PLUGIN_ARCH
static E_IRIS_PLUGIN_API_DIAGNOSTICS_TYPE IrisImplDiagTypeToPluginDiagType(
                                E_IRIS_IMPL_API_DIAGNOSTICS_TYPE impl_diag_type);
static E_IRIS_CLIENT_API_DIAGNOSTICS_TYPE IrisImplDiagTypeToClientDiagType(
                                E_IRIS_IMPL_API_DIAGNOSTICS_TYPE impl_diag_type);
#endif

/* ========================================================================= */
/*                   IRIS-IMPL GLOBAL API FUNCTIONS                          */
/* ========================================================================= */

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_IMPL_API_InitSDK(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;

    /*Initialize Log module*/
    if(!IRIS_SYSTEM_STATUS_IS_OK(IRIS_IMPL_UTIL_LOG_Init()))
    {
        return IRIS_IMPL_STATUS_FAILED;
    }

    (void)SYSTEMUTIL_THR_MutexLock(&g_init_mutex);

    /*Register Test component*/
    ret_stat = IRIS_IMPL_UTIL_LOG_RegisterTraceSegment( DIAG_SEGMENT_NAME,
                                                 (uint32_t)strlen(DIAG_SEGMENT_NAME),
                                                 &g_IRIS_IMPL_logging_id);
    if(!IRIS_SYSTEM_STATUS_IS_OK(ret_stat))
    {
        IRIS_LOG_FATAL(("IRIS_IMPL_UTIL_LOG_RegisterTraceSegment(Comp name: '%s') " \
                              "failed with 0x%08X", DIAG_SEGMENT_NAME, ret_stat));
    }
    else if(!IRIS_SYSTEM_STATUS_IS_OK(IRIS_IMPL_UTIL_CreateMainThread()))
    {
        IRIS_LOG_FATAL(("IRIS_IMPL_UTIL_CreateMainThread failed with 0x%08X",ret_stat));
    }
    else if (!IRIS_SYSTEM_STATUS_IS_OK(IRIS_MPL_DATA_SCDDiscovery_Init()))
    {
        IRIS_LOG_ERROR(("IRIS_IMPL_SCDDiscovery_Init() FAILED"));
    }
#ifndef IRIS_MPL_LITE
    else if(!IRIS_SYSTEM_STATUS_IS_OK(IRIS_MPL_TIME_Init()))
    {
        IRIS_LOG_FATAL(("IRIS_MPL_TIME_Init failed "));
    }
#endif /* !IRIS_MPL_LITE */
    else if (!IRIS_SYSTEM_STATUS_IS_OK(IRIS_MPL_DATA_SECTION_Init()))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_DATA_SECTION_Init() FAILED"));
    }
    else if (!IRIS_SYSTEM_STATUS_IS_OK(IRIS_MPL_LIVE_IMPL_Init()))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_LIVE_IMPL_Init() FAILED"));
    }
    else if (!IRIS_SYSTEM_STATUS_IS_OK(IRIS_MPL_DATA_PES_Init()))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_DATA_MPEG_Init() FAILED"));
    }
    else if (!IRIS_SYSTEM_STATUS_IS_OK(IrisMplEvent_InitXconnEventCB()))
    {
        IRIS_LOG_ERROR(("IrisMplEvent_InitXconnEventCB() FAILED"));
    }
    else if(!IRIS_SYSTEM_STATUS_IS_OK(IRIS_MPL_STORAGE_Init()))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_STORAGE_Init() failed"));
    }
    else if(!IRIS_SYSTEM_STATUS_IS_OK(IRIS_MPL_SYSINFO_Init()))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_SYSINFO_Init() failed"));
    }
    else
    {
#ifdef IRIS_CLIENT_PLUGIN_ARCH
        if (!IRIS_SYSTEM_STATUS_IS_OK(IRIS_API_InitialiseSDK()))
        {
            IRIS_LOG_FATAL(("IRIS_SDK_Init failed "));
        }
#endif
        else
        {
            /* success */
            ret_stat = IRIS_IMPL_STATUS_OK;
        }
    }

    (void)SYSTEMUTIL_THR_MutexUnlock(&g_init_mutex);

    return ret_stat;
}

#ifdef IRIS_CLIENT_PLUGIN_ARCH
/*============================================================================*/
IRIS_IMPL_STATUS IRIS_IMPL_API_GetDiagnosticsInfo(
                        _in_ E_IRIS_IMPL_API_DIAGNOSTICS_TYPE diag_info_type,
                        _in_ uint32_t diag_buffer_len,
                        _out_ char *p_diag_buffer)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;
    E_IRIS_PLUGIN_API_DIAGNOSTICS_TYPE plugin_diag_type;
    E_IRIS_CLIENT_API_DIAGNOSTICS_TYPE client_diag_type;

    plugin_diag_type = IrisImplDiagTypeToPluginDiagType(diag_info_type);
    if (E_IRIS_PLUGIN_API_DIAGNOSTICS_TYPE_UNDEF != plugin_diag_type)
    {
        IRIS_LOG_MIL(("Routing impl_diag_type %d to plugin_diag_type %d",
                        diag_info_type, plugin_diag_type));

        if (!IRIS_PLUGIN_STATUS_IS_OK(IRIS_PLUGIN_API_GetDiagnosticsInfo(
                                                            plugin_diag_type,
                                                            diag_buffer_len,
                                                            p_diag_buffer)))
        {
            IRIS_LOG_ERROR(("IRIS_PLUGIN_API_GetDiagnosticsInfo(%d) FAILED",
                            plugin_diag_type));
            ret_stat = IRIS_IMPL_STATUS_FAILED;
        }
    }
    else
    {
        client_diag_type = IrisImplDiagTypeToClientDiagType(diag_info_type);
        if (E_IRIS_CLIENT_API_DIAGNOSTICS_TYPE_MAX_VALUE != client_diag_type)
        {
            IRIS_LOG_MIL(("Routing impl_diag_type %d to client_diag_type %d",
                            diag_info_type, client_diag_type));

            if (!IRIS_CLIENT_SYSTEM_STATUS_IS_OK(IRIS_CLIENT_API_GetDiagnosticsInfo(
                                                                client_diag_type,
                                                                diag_buffer_len,
                                                                p_diag_buffer)))
            {
                IRIS_LOG_ERROR(("IRIS_CLIENT_API_GetDiagnosticsInfo(%d) FAILED",
                                client_diag_type));
                ret_stat = IRIS_IMPL_STATUS_FAILED;
            }
        }
        else
        {
            IRIS_LOG_WARN(("Unsupported diagnostic screen type %d !!", diag_info_type));
            snprintf(p_diag_buffer, diag_buffer_len, "Requested Screen not supported !!");
        }
    }

    return ret_stat;
}
#endif

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_IMPL_API_TermSDK(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;

    (void)SYSTEMUTIL_THR_MutexLock(&g_init_mutex);

#ifdef IRIS_CLIENT_PLUGIN_ARCH
    if(!IRIS_SYSTEM_STATUS_IS_OK(IRIS_API_ShutdownSDK()))
    {
        IRIS_LOG_FATAL(("IRIS_SDK_Shutdown failed "));
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }
#endif

    if (!IRIS_SYSTEM_STATUS_IS_OK(IRIS_MPL_LIVE_IMPL_Term()))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_LIVE_IMPL_Term() FAILED"));
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    if (!IRIS_SYSTEM_STATUS_IS_OK(IRIS_MPL_DATA_PES_Term()))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_DATA_PES_Term() FAILED"));
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    if(!IRIS_SYSTEM_STATUS_IS_OK(IRIS_MPL_SYSINFO_Term()))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_SYSINFO_Term() failed"));
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    if(!IRIS_SYSTEM_STATUS_IS_OK(IRIS_MPL_STORAGE_Term()))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_STORAGE_Term() failed"));
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    if (!IRIS_SYSTEM_STATUS_IS_OK(IrisMplEvent_FreeXconnEventCB()))
    {
        IRIS_LOG_ERROR(("IrisMplEvent_FreeXconnEventCB() FAILED"));
    }

    if (!IRIS_SYSTEM_STATUS_IS_OK(IRIS_MPL_DATA_SECTION_Term()))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_DATA_SECTION_Term() FAILED"));
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

#ifndef IRIS_MPL_LITE
    if(!IRIS_SYSTEM_STATUS_IS_OK(IRIS_MPL_TIME_Term()))
    {
        IRIS_LOG_FATAL(("IRIS_MPLTIME_Term failed "));
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }
#endif /* !IRIS_MPL_LITE */

    if (!IRIS_SYSTEM_STATUS_IS_OK(IRIS_MPL_DATA_SCDDiscovery_Term()))
    {
        IRIS_LOG_ERROR(("IRIS_IMPL_SCDDiscovery_Term() FAILED"));
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    if(!IRIS_SYSTEM_STATUS_IS_OK(IRIS_IMPL_UTIL_DestroyMainThread()))
    {
        IRIS_LOG_FATAL(("IRIS_IMPL_UTIL_DestroyMainThread failed "));
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    ret_stat = IRIS_IMPL_UTIL_LOG_UnregisterTraceSegment(g_IRIS_IMPL_logging_id);
    if(!IRIS_SYSTEM_STATUS_IS_OK(ret_stat))
    {
        IRIS_LOG_FATAL(("IRIS_IMPL_UTIL_LOG_UnregisterTraceSegment(Comp name: '%s') " \
                              "failed with 0x%08X", DIAG_SEGMENT_NAME, ret_stat));
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    if(!IRIS_SYSTEM_STATUS_IS_OK(IRIS_IMPL_UTIL_LOG_Term()))
    {
        ret_stat = IRIS_IMPL_STATUS_FAILED;
    }

    (void)SYSTEMUTIL_THR_MutexUnlock(&g_init_mutex);

    return ret_stat;
}


/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

#ifdef IRIS_CLIENT_PLUGIN_ARCH
/*---------------------------------------------------------------------------*/
static E_IRIS_PLUGIN_API_DIAGNOSTICS_TYPE IrisImplDiagTypeToPluginDiagType(
                                E_IRIS_IMPL_API_DIAGNOSTICS_TYPE impl_diag_type)
{
    switch (impl_diag_type)
    {
        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_ASSET_STATUS:
            return E_IRIS_PLUGIN_API_DIAGNOSTICS_TYPE_ASSET_STATUS;

        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_SPLICE:
            return E_IRIS_PLUGIN_API_DIAGNOSTICS_TYPE_SPLICE;

        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_THREADS:
            return E_IRIS_PLUGIN_API_DIAGNOSTICS_TYPE_THREADS;

        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_MPL_PROFILE:
            return E_IRIS_PLUGIN_API_DIAGNOSTICS_TYPE_MPL_PROFILE;

        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_THREADS_STACK_INFO:
            return E_IRIS_PLUGIN_API_DIAGNOSTICS_TYPE_THREADS_STACK_INFO;

        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_MEMPOOL_INFO:
            return E_IRIS_PLUGIN_API_DIAGNOSTICS_TYPE_MEMPOOL_INFO;

        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_PROCFS:
            return E_IRIS_PLUGIN_API_DIAGNOSTICS_TYPE_PROCFS;

        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_THREAD_EVENTS:
            return E_IRIS_PLUGIN_API_DIAGNOSTICS_TYPE_THREAD_EVENTS;

        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_SESSION_STATES:
            return E_IRIS_PLUGIN_API_DIAGNOSTICS_TYPE_SESSION_STATES;

        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_D1_INFO:
            return E_IRIS_PLUGIN_API_DIAGNOSTICS_TYPE_D1_INFO;

        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_D2_INFO:
            return E_IRIS_PLUGIN_API_DIAGNOSTICS_TYPE_D2_INFO;

        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_SCD_STATS:
            return E_IRIS_PLUGIN_API_DIAGNOSTICS_TYPE_SCD_STATS;

        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_PARTIAL_ASSET_STATS:
            return E_IRIS_PLUGIN_API_DIAGNOSTICS_TYPE_PARTIAL_ASSET_STATS;

        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_FAILED_ASSET_STATS:
            return E_IRIS_PLUGIN_API_DIAGNOSTICS_TYPE_FAILED_ASSET_STATS;

        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_PROCESS_INFO:
            return E_IRIS_PLUGIN_API_DIAGNOSTICS_TYPE_PROCESS_INFO;

        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_ATTRIBUTE:
        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_EXPRESSION:
        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_CAMPAIGN:
        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_TARGET_STATS:
        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_RULE:
        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_SA_SELECTION:
        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_REPORTING:
        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_CWT_CHANNEL_LIST:
        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_CWT_WHITELIST:
        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_MAX_VALUE:
            /* For all other screens not supported by plugin, we return UNDEF
               as default to signal not supported status to caller */
            break;
    }

    return E_IRIS_PLUGIN_API_DIAGNOSTICS_TYPE_UNDEF;
}

/*---------------------------------------------------------------------------*/
static E_IRIS_CLIENT_API_DIAGNOSTICS_TYPE IrisImplDiagTypeToClientDiagType(
                                E_IRIS_IMPL_API_DIAGNOSTICS_TYPE impl_diag_type)
{
    switch (impl_diag_type)
    {
        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_ATTRIBUTE:
            return E_IRIS_CLIENT_API_DIAGNOSTICS_TYPE_ATTRIBUTE;

        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_EXPRESSION:
            return E_IRIS_CLIENT_API_DIAGNOSTICS_TYPE_EXPRESSION;

        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_CAMPAIGN:
            return E_IRIS_CLIENT_API_DIAGNOSTICS_TYPE_CAMPAIGN;

        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_TARGET_STATS:
            return E_IRIS_CLIENT_API_DIAGNOSTICS_TYPE_TARGET_STATS;

        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_RULE:
            return E_IRIS_CLIENT_API_DIAGNOSTICS_TYPE_RULE;

        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_SA_SELECTION:
            return E_IRIS_CLIENT_API_DIAGNOSTICS_TYPE_SA_SELECTION;

        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_REPORTING:
            return E_IRIS_CLIENT_API_DIAGNOSTICS_TYPE_REPORTING;

        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_CWT_CHANNEL_LIST:
            return E_IRIS_CLIENT_API_DIAGNOSTICS_TYPE_CWT_CHANNEL_LIST;

        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_CWT_WHITELIST:
            return E_IRIS_CLIENT_API_DIAGNOSTICS_TYPE_CWT_WHITELIST;

        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_ASSET_STATUS:
        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_SPLICE:
        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_THREADS:
        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_MPL_PROFILE:
        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_THREADS_STACK_INFO:
        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_MEMPOOL_INFO:
        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_PROCFS:
        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_THREAD_EVENTS:
        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_SESSION_STATES:
        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_D1_INFO:
        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_D2_INFO:
        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_SCD_STATS:
        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_PARTIAL_ASSET_STATS:
        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_FAILED_ASSET_STATS:
        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_PROCESS_INFO:
        case E_IRIS_IMPL_API_DIAGNOSTICS_TYPE_MAX_VALUE:
            /* For all other screens not supported by iris-client-sdk, we return
               UNDEF as default to signal not supported status to caller */
            break;
    }

    return E_IRIS_CLIENT_API_DIAGNOSTICS_TYPE_MAX_VALUE;
}
#endif
