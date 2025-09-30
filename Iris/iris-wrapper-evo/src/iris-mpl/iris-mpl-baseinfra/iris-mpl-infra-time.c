/*****************************************************************************
*  Copyright (c) 2020  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  dai-sdk
*  Task/Module Name    :  dai-mpl-time
*  File Name           :  dai-mpl-time-impl.c
*  Author              :  Mareeswaran Jeyarathinam
*  Originated          :
*  Description         :
*
******************************************************************************/
#include <sys/time.h>
#include <string.h>

#include "ucos.h"

#include "type.h"
#include "hditype.h"
#include "apitype.h"
#include "ca_core.h"        /* For 'CORE_RegisterNotifyTimeAvailable' */
#include "system_common.h"
#include "systemtime.h"

#include "iris-mpl-time.h"

#include "iris-impl-api.h"
#include "iris-mpl-infra-time-impl.h"
#include "iris-impl-util-log.h"
#include "iris-impl-types.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define IRIS_IMPL_LOG_ACTIVE_SEGID              g_IRIS_MPL_TIME_logging_id

#define DIAG_SEGMENT_NAME                   "MPL_TIME"

#define MILLI_SEC_TO_NANO_SEC(milliseconds) (milliseconds*(1000 * 1000))

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */

static bool f_is_initialized = FALSE;

static IRIS_MPL_TIME_AVAILABLE_LISTENER f_mpl_time_listener;

IRIS_IMPL_LOG_uiSegmentId_t  g_IRIS_MPL_TIME_logging_id; /*IRIS MPL TIME diag id for logs*/

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */

static IRIS_IMPL_STATUS Iris_Mpl_Infra_Time_RegisterDiag(void);

static IRIS_IMPL_STATUS Iris_Mpl_Infra_Time_UnregisterDiag(void);

static void Iris_Mpl_Infra_Time_TimeAvailableListener(const NDS_TIME *nds_time);

/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */

/******************************************************************************
 *  Function Name : IRIS_MPL_TIME_Init                                         *
 ******************************************************************************/
 /*!
 *  \brief          IRIS MPL Time initializer
 *
 *  \param[in]      void
 *
 *  \return         IRIS_IMPL_STATUS_OK if init successful
 *                  IRIS_IMPL_STATUS_FAILURE if any error occurs
 *
 ******************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_TIME_Init(void)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;
    uint16_t api_stat = OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_TIME_Init");
    if(FALSE == f_is_initialized)
    {
        /* Diag registration for IRIS_MPL_TIME */
        status = Iris_Mpl_Infra_Time_RegisterDiag();
        if(!IRIS_SYSTEM_STATUS_IS_OK(status))
        {
            IRIS_LOG_ERROR(("DaiMplTime_RegisterDiag failed with 0x%08X", status));
        }
        else
        {
            f_mpl_time_listener = NULL;


            /* Using CORE Api since SYSTEMTIME is not working (listener registered with Systemtime
             * is not getting called) */
            api_stat = CORE_RegisterNotifyTimeAvailable(Iris_Mpl_Infra_Time_TimeAvailableListener);
            if(OK != api_stat)
            {
                IRIS_LOG_ERROR(("CORE_RegisterNotifyTimeAvailable failed"));
                status = IRIS_IMPL_STATUS_FAILED;
            }
        }

        f_is_initialized = TRUE;
    }

    return status;
}


/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_TIME_Term(void)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_TIME_Term");
    if(TRUE == f_is_initialized)
    {
        status = Iris_Mpl_Infra_Time_UnregisterDiag();
        if(!IRIS_SYSTEM_STATUS_IS_OK(status))
        {
            IRIS_LOG_ERROR(("IrisMplTime_UnregisterDiag failed with 0x%08X", status));
            status = IRIS_IMPL_STATUS_FAILED;
        }
        else
        {
            f_mpl_time_listener = NULL;

            status = IRIS_IMPL_STATUS_OK;
        }

        f_is_initialized = FALSE;
    }

    return status;
}


/*============================================================================*/
IRIS_MPL_STATUS IRIS_MPL_TIME_GetRealTimeNs(IRIS_MPL_TIMESPEC *p_time_ns)
{
    SYSTEMTIME_TIMEDATE get_time = 0;
    uint32_t  milliseconds;
    SYSTEM_STATUS status;
    IRIS_MPL_STATUS mpl_status = IRIS_MPL_STATUS_OK;
    IRIS_LOG_FN_ENTRY("IRIS_MPL_TIME_GetRealTimeNs");

    if(p_time_ns == NULL)
    {
        IRIS_LOG_ERROR(("Invalid params"));

        mpl_status = IRIS_MPL_STATUS_INVALID_PARAM;
    }
    else
    {
        status = SYSTEMTIME_GetTimeMillis(&get_time, &milliseconds);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            /* TOT is not arrived yet */
            mpl_status = IRIS_MPL_STATUS_NOT_AVAILABLE;
        }
        else
        {
            p_time_ns->tv_sec = get_time;
            p_time_ns->tv_nsec = MILLI_SEC_TO_NANO_SEC(milliseconds);
        }
    }
    return mpl_status;
}

/*============================================================================*/
IRIS_MPL_STATUS IRIS_MPL_TIME_SetTimeAvailableListener(IRIS_MPL_TIME_AVAILABLE_LISTENER time_available_cb)
{
    IRIS_MPL_STATUS mpl_status = IRIS_MPL_STATUS_OK;

    IRIS_LOG_DECLARE_FUNC("IRIS_MPL_RegisterTimeUpdateListener");

    IRIS_LOG_MIL(("Set IRIS_MPL_TIME_AVAILABLE_LISTENER %p, previous %p",
                    time_available_cb,f_mpl_time_listener));

     f_mpl_time_listener = time_available_cb;

    return mpl_status;
}

/*============================================================================*/
IRIS_MPL_STATUS IRIS_MPL_TIME_GetMonotonicTimeNs(IRIS_MPL_TIMESPEC *p_time_ns)
{
    struct timespec ts;
    /* If monotonic clock is not supported use CLOCK_REALTIME */
#ifdef SET_TIME_IN_KERNEL
    (void)clock_gettime(CLOCK_MONOTONIC, &ts);
#else
    (void)clock_gettime(CLOCK_REALTIME, &ts);
#endif

    p_time_ns->tv_sec= ts.tv_sec;
    p_time_ns->tv_nsec= ts.tv_nsec;
    return IRIS_MPL_STATUS_OK;
}

/* ========================================================================= */
/*                       Local INTERFACE FUNCTIONS                           */
/* ========================================================================= */

/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS Iris_Mpl_Infra_Time_RegisterDiag(void)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_FAILED;

    IRIS_LOG_FN_ENTRY("Iris_Mpl_Infra_Time_RegisterDiag");


    status = IRIS_IMPL_UTIL_LOG_RegisterTraceSegment(DIAG_SEGMENT_NAME,
                                              (uint32_t)strlen(DIAG_SEGMENT_NAME),
                                              &g_IRIS_MPL_TIME_logging_id);
    if(!IRIS_SYSTEM_STATUS_IS_OK(status))
    {
        IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_LOG_RegisterTraceSegment(%s) failed, status:0X%X",
                        DIAG_SEGMENT_NAME, status));
        status = IRIS_IMPL_STATUS_FAILED;
    }
    else
    {
        status = IRIS_IMPL_STATUS_OK;
    }


    IRIS_LOG_FN_EXIT(status);
    return status;
}

/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS Iris_Mpl_Infra_Time_UnregisterDiag(void)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_FAILED;

    IRIS_LOG_FN_ENTRY("Iris_Mpl_Infra_Time_UnregisterDiag");

    status = IRIS_IMPL_UTIL_LOG_UnregisterTraceSegment(g_IRIS_MPL_TIME_logging_id);
    if(!IRIS_SYSTEM_STATUS_IS_OK(status))
    {
        IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_LOG_UnregisterTraceSegment failed for DAI_MPL_TIME. status:0X%X", status));
        status = IRIS_IMPL_STATUS_FAILED;
    }
    else
    {
        status = IRIS_IMPL_STATUS_OK;
    }

    IRIS_LOG_FN_EXIT(status);
    return status;
}

/*---------------------------------------------------------------------------*/
static void Iris_Mpl_Infra_Time_TimeAvailableListener(const NDS_TIME *nds_time)
{
    IRIS_LOG_DECLARE_FUNC("IrisMplTime_TimeAvailableListener");

    IRIS_LOG_MIL(("Notify TimeAvailable listener %p",
                    f_mpl_time_listener));


    if(f_mpl_time_listener != NULL)
    {
        f_mpl_time_listener();
    }
}


