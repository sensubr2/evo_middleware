/*****************************************************************************
* Copyright (c) NDS Limited 2005
*
* P R O P R I E T A R Y  & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
* Project Name     : MH Core
* Task/Module Name : Common Middleware Components Framework.
* File Name        : cmcf_systemtime.c
* Author           : SriLakshmiKanthi.S
* Originated       :
*
* Description      : Interface related to STB time.
*
******************************************************************************/
/* ANSI includes */
#include <stdint.h>
#include <stdio.h>
#include <time.h>

/* General includes */
#include "type.h"
#include "stdbool.h"

/* Intramodule includes */
#include "apitype.h"
#include "apixdbg.h"
#include "coredbg.h"
#include "apirtc.h"

/* Intermodule includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemtime.h"

/* Component id for debug logs */
static uint8_t f_time_logging_id ;
/* timeinitialization should happen only once */
static bool    f_time_init_flag = false;

/*******************************STATIC FUNCTIONS*******************************/
static SYSTEM_STATUS SYSTEMTIME_InitDiag(void);

/******************************************************************************/

/*===========================================================================*/
/**
 * \brief SYSTEMTIME_InitDiag
 *
 * \param[in] void.
 *
 * \return #DIAG_LOG_STATUS_SUCCESS - Diag registered successfully.
 * \return #DIAG_LOG_STATUS_FAILURE - Failed to register.
 *
 */
/*===========================================================================*/
static SYSTEM_STATUS SYSTEMTIME_InitDiag(void)
{
    SYSTEM_STATUS status = DIAG_LOG_STATUS_SUCCESS;
    /* flag to check diag initialization status */
    static bool   time_diag_initialized = false ;
    uint32_t      time_logging_id = SYSTEMTIME_COMP_ID;

    if( !time_diag_initialized )
    {
        status = DIAG_LOG_RegisterTraceSegment(
                                        (const char*)"CMCF_SystemTime",
                                        0U,
                                        NULL,
                                        &time_logging_id );
        if( status == DIAG_LOG_STATUS_SUCCESS )
        {
            time_diag_initialized = true;
            f_time_logging_id = (uint8_t)time_logging_id;
        }
    }
    return (status);
}

/*===========================================================================*/
/**
 * \brief Gets the current system time.
 *
 * Use this function to get the current system date/time. The returned value
 * does not have any local time zone or daylight saving offsets applied.\n
 * If the system time has not yet been set, then
 * #SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE will be returned. It is the
 * responsibility of the caller to handle this and retry if necessary.
 *
 * \param[out] systemtime - The current date/time without time zone or
 *                          daylight saving offsets.
 *
 * \retval #SYSTEMTIME_STATUS_OK on success.
 * \retval #SYSTEMTIME_STATUS_INVALID_PARAM if the input parameter is invalid.
 * \retval #SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE if the time has not been set yet.
 * \retval #SYSTEMTIME_STATUS_IO_ERROR if there was an internal IO error.
 * \retval #SYSTEMTIME_STATUS_INTERNAL_ERROR if there was
 *                                           an unspecified internal error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_GetTime (
                        SYSTEMTIME_TIMEDATE * systemtime )
{
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_OK;
    NDS_TIME      nds_time;
    /*
     * This was used to avoid compilation error in ARM.
     * Dont do any optionmization to this varriable (ansi_time).
     */
    ULONG         ansi_time = 0;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_GetTime");
    do
    {
        DIAG_LOG_FN_ENTRY(f_time_logging_id);

        if(!f_time_init_flag)
        {
            status = SYSTEMTIME_STATUS_FAILED;
            DIAG_LOG_INFO(f_time_logging_id, ("time module not initialized"));
            break;
        }

        if (systemtime == NULL)
        {
            status = SYSTEMTIME_STATUS_INVALID_PARAM;
            DIAG_LOG_ERROR(f_time_logging_id, ("Invalid input"));
            break;
        }

        status = APIGetUtcNdsCurrentTime(&nds_time);
        if(status != OK)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("Get NDS time status = %x", status));
            status = SYSTEMTIME_STATUS_INTERNAL_ERROR;
            break;
        }

        status = APINdsTimeToAnsiTimeType(&nds_time, &ansi_time);
        if(NULL != systemtime)
        {
            *systemtime = (SYSTEMTIME_TIMEDATE)ansi_time;
        }

        if(status != OK)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("convert to ANSI time status = %x", status));
            status = SYSTEMTIME_STATUS_INTERNAL_ERROR;
            break;
        }

        status = SYSTEMTIME_STATUS_OK;

        DIAG_LOG_FN_EXIT(f_time_logging_id, status);

    }while(false);

    return (status);
}

/*===========================================================================*/
/**
 * \brief Gets the current system time and the associated milliseconds value.
 *
 * Use this function to get the current system date/time and associated
 * milliseconds value. The returned value does not have any local time zone or
 * daylight saving offsets applied.\n
 * If the system time has not yet been set, then
 * #SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE will be returned. It is the
 * responsibility of the caller to handle this and retry if necessary.
 *
 * \param[out] systemtime - The current date/time without time zone or
 *                          daylight saving offsets.
 * \param[out] milliseconds - The associated milliseconds value.
 *
 * \retval #SYSTEMTIME_STATUS_OK on success.
 * \retval #SYSTEMTIME_STATUS_INVALID_PARAM if one of the i/p params is invalid.
 * \retval #SYSTEMTIME_STATUS_TIME_NOT_AVAILABLE if the time has not been set yet.
 * \retval #SYSTEMTIME_STATUS_IO_ERROR if there was an internal IO error.
 * \retval #SYSTEMTIME_STATUS_INTERNAL_ERROR if there was
 *                                           an unspecified internal error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_GetTimeMillis (
                        SYSTEMTIME_TIMEDATE * systemtime,
                        uint32_t * milliseconds )
{
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_OK;
    NDS_TIME      nds_time;
    /*
     * This was used to avoid compilation error in ARM.
     * Dont do any optionmization to this varriable (ansi_time).
     */
    ULONG         ansi_time = 0;

    DIAG_DECLARE_FUNCTION("SYSTEMTIME_GetTimeMillis");
    do
    {
        DIAG_LOG_FN_ENTRY(f_time_logging_id);

        if(!f_time_init_flag)
        {
            status = SYSTEMTIME_STATUS_FAILED;
            DIAG_LOG_INFO(f_time_logging_id, ("time module not initialized"));
            break;
        }

        if ((NULL == systemtime)|| (NULL == milliseconds))
        {
            status = SYSTEMTIME_STATUS_INVALID_PARAM;
            DIAG_LOG_ERROR(f_time_logging_id, ("Invalid input"));
            break;
        }

        status = APIGetUtcNdsCurrentTime(&nds_time);
        if(status != OK)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("Get NDS time status = %x", status));
            status = SYSTEMTIME_STATUS_INTERNAL_ERROR;
            break;
        }

        status = APINdsTimeToAnsiTimeType(&nds_time, &ansi_time);
        if(NULL != systemtime)
        {
            *systemtime = (SYSTEMTIME_TIMEDATE)ansi_time;
        }

        if(status != OK)
        {
            DIAG_LOG_ERROR(f_time_logging_id, ("convert to ANSI time status = %x", status));
            status = SYSTEMTIME_STATUS_INTERNAL_ERROR;
            break;
        }

        *milliseconds = 0U;    /* Currently, not supported */
        status = SYSTEMTIME_STATUS_OK;

        DIAG_LOG_FN_EXIT(f_time_logging_id, status);

    }while(false);

    return (status);
}

/*===========================================================================*/
/**
 * \brief Function to get the version string of SYSTEMTIME
 *
 * This method returns the version string of the SYSTEMTIME component.
 *
 * \param[out] pStaticVersionString Pointer to buffer to hold the version information,
 *                                  must be of size #COMPONENT_MAX_VERSION_STRING_LENGTH.
 *
 * \return #SYSTEMTIME_VERSION_STATUS_OK When the function completes correctly
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_GetVersionString(char *pStaticVersionString)
{
    CREATE_VERSION_STRING("SYSTEM_TIME",__DATE__, "0.0", pStaticVersionString);
    return (SYSTEMTIME_VERSION_STATUS_OK);
}

/*===========================================================================*/
/**
 * \brief SYSTEMTIME initialisation function.
 *
 * This function should be called by a client once
 * to initialise the SYSTEMTIME component.
 *
 *  \retval #SYSTEMTIME_STATUS_OK upon successful completion.
 *  \retval #SYSTEMTIME_STATUS_FAILED on any error.
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_Init(void)
{
    (void)SYSTEMTIME_InitDiag();
    if(!f_time_init_flag)
    {
        f_time_init_flag = true;
    }
    return (SYSTEMTIME_STATUS_OK);

}

/*===========================================================================*/
/**
 * \brief Terminates the SYSTEMTIME component.
 *
 * All clients should call this after they have finished with the interface.
 *
 *  \retval #SYSTEMTIME_STATUS_OK upon successful completion.
 *  \retval #SYSTEMTIME_STATUS_FAILED on any error.
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMTIME_Term(void)
{
    f_time_init_flag = false;
    return (SYSTEMTIME_STATUS_OK);
}

