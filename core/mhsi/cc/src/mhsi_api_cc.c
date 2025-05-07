/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :MHSI
*  Task/Module Name    :MHSI API Implementation
*  File Name           :mhsi_api_cc.c
*  Author              :Pooja S
*  Originated          :19/04/2010
*
*  Description         :This file will have all the APi's exposed
*                       to middleware
*
******************************************************************************/

/* ANSI Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <string.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <sys/types.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "diag_log.h"
#ifndef ENABLE_IBSI_SUPPORT
#include "binxml_api.h"
#endif
#include "systemstring.h"
#include "systemalarm.h"

/* MHSI API Includes  */
#include "apimhsi.h"

/* Inter Module */
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_cc_internal.h"

#include "mhsi_qc_iftocc.h"
#include "mhsi_cc_utility.h"
#include "mhsi_cc_collection.h"
#include "mhsi_log.h"

#include "mhsi_cc_partition.h"
#include "mhsi_cc_directory_db.h"

/*!
 * \brief Variable to maintain the current run level
 */
MHSI_API_RUN_LEVEL f_mhsi_current_runlevel = MHSI_API_RUN_LEVEL_START;

/*!
 * \brief Variable to maintain the current MHSI initialization state
 */
bool               g_mhsi_initialized = false;

/**
 *  \brief          Check validity of run level transition.
 *
 *  \param[in]      run_level   New run level.
 *
 *  \return         Returns the status of the request as MHSI_API_STATUS.
 *                  Possible values are
 *                  #MHSI_API_STATUS_OK - Request executed successfully.
 *                  #MHSI_API_STATUS_INVALID_STATE - If the run level transition is not valid.
 *                  #MHSI_API_STATUS_INVALID_RUN_LEVEL - If the run level value is invalid.
 */
static MHSI_API_STATUS MHSI_int_cc_ValidateRunLevelTransition(MHSI_API_RUN_LEVEL run_level)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_INVALID_STATE;

    MHSI_DECLARE_FUNCTION("MHSI_int_cc_ValidateRunLevelTransition");
    MHSI_LOG_FN_ENTRY();

    switch (run_level)
    {
        case MHSI_API_RUN_LEVEL_INITIALISE:
            if ((MHSI_API_RUN_LEVEL_SHUTDOWN == f_mhsi_current_runlevel) ||
                (MHSI_API_RUN_LEVEL_START == f_mhsi_current_runlevel))
            {
                status = MHSI_API_STATUS_OK;
            }
            break;

        case MHSI_API_RUN_LEVEL_PREPARE:
            if ((MHSI_API_RUN_LEVEL_INITIALISE == f_mhsi_current_runlevel) ||
                (MHSI_API_RUN_LEVEL_ACTIVE     == f_mhsi_current_runlevel))
            {
                status = MHSI_API_STATUS_OK;
            }
            break;

        case MHSI_API_RUN_LEVEL_ACTIVE:
            if ((MHSI_API_RUN_LEVEL_PREPARE == f_mhsi_current_runlevel) ||
                (MHSI_API_RUN_LEVEL_PVR == f_mhsi_current_runlevel))
            {
                status = MHSI_API_STATUS_OK;
            }
            break;

        case MHSI_API_RUN_LEVEL_PVR:
            if (MHSI_API_RUN_LEVEL_ACTIVE == f_mhsi_current_runlevel)
            {
                status = MHSI_API_STATUS_OK;
            }
            break;

        case MHSI_API_RUN_LEVEL_STANDBY:
            MHSI_LOG_WARN(("MHSI_API_RUN_LEVEL_STANDBY not supported currently"));
            break;

        case MHSI_API_RUN_LEVEL_SHUTDOWN:
            if (MHSI_API_RUN_LEVEL_SHUTDOWN != f_mhsi_current_runlevel)
            {
                status = MHSI_API_STATUS_OK;
            }
            break;

        default:
            MHSI_LOG_ERROR(("Invalid run level [%u]", run_level));
            status = MHSI_API_STATUS_INVALID_RUN_LEVEL;
            break;
    }

    MHSI_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_API_RunLevelRequest
 *****************************************************************************/
 /*!
 *  \brief            Request the component to enter the specified run level.
 *                    The MHSI takes action based on the run level.
 *                    MHSI_API_RUN_LEVEL_STANDBY - is not supported currently.
 *
 *  \param[in]        run_level - New run level in which component should
 *                                          enter.
 *  \param[in]        component_handle - Unique component handle.
 *
 *  \return           Returns the status of the request as MHSI_API_STATUS.
 *                    Possible values are
 *                    MHSI_API_STATUS_OK - Request executed successfully.
 *                    MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                    MHSI_API_STATUS_INVALID_STATE - Invalid state.
 *                    MHSI_API_STATUS_RESOURCE_CREATION_FAILED - One of the
 *                    resource (semaphore or queue or task) creations
 *                    failed.
 *                    MHSI_API_STATUS_INVALID_STATE - If the run level is not in
 *                    order.
 *                    MHSI_API_STATUS_INVALID_RUN_LEVEL - If the run level value
 *                    is invalid.
 *
 *  \pre              MHSI can move the requested run level from
 *                    current run level.
 *
 *  \post             MHSI will enter into a new run level.
 *
 *****************************************************************************
 * CQ766025: MHSI_API_RunLevelRequest returns MHSI_API_STATUS_INVALID_STATE
 *              during initialization
 *****************************************************************************/
 MHSI_API_STATUS MHSI_API_RunLevelRequest(
                                        MHSI_API_RUN_LEVEL   new_run_level,
                                        uint32_t             component_handle )
{
    MHSI_API_STATUS   status = MHSI_API_STATUS_NOT_OK;
    bool              flag = false;
    SYSTEM_STATUS     system_status = SYSTEMUTIL_STATUS_OK;
#ifndef ENABLE_IBSI_SUPPORT
    BINXML_API_STATUS binxml_api_status = BINXML_API_STATUS_OK;
#endif

    MHSI_DECLARE_FUNCTION("MHSI_API_RunLevelRequest");
    MHSI_LOG_FN_ENTRY();

    component_handle = component_handle;
#ifndef ENABLE_IBSI_SUPPORT
    binxml_api_status = binxml_api_status;
#endif
    system_status = system_status;

    do
    {
        /* Check if new run level transition is valid */
        status = MHSI_int_cc_ValidateRunLevelTransition(new_run_level);
        if (status != MHSI_API_STATUS_OK)
        {
            MHSI_LOG_FATAL(("Invalid run level transition. Current run level [%u], New run level [%u]",
                            f_mhsi_current_runlevel,
                            new_run_level));
        }
        else
        {
            /* Take action based on new run level */
            switch (new_run_level)
            {
                case MHSI_API_RUN_LEVEL_INITIALISE:
                {
                    /* This run level initializes the internal data structures
                                of the MHSI component.*/
                    if(DIAG_LOG_STATUS_SUCCESS != (system_status = DIAG_LOG_Init()))
                    {
                        MHSI_LOG_ERROR(("Diag Init failed system_status 0x%X", system_status));
                    }
                    else if(DIAG_LOG_STATUS_SUCCESS != (system_status = DIAG_LOG_RegisterTraceSegment(
                                                            (const char*)MHSI_COMPONENT_NAME_CC,
                                                            (uint32_t)strlen((const char*)MHSI_COMPONENT_NAME_CC),
                                                            NULL,
                                                            &g_mhsi_cc_logging_id)))
                    {
                        MHSI_LOG_ERROR(("Diag Registration for CC failed system_status 0x%X", system_status));
                    }
                    else if(DIAG_LOG_STATUS_SUCCESS != (system_status = DIAG_LOG_RegisterTraceSegment(
                                                            (const char*)MHSI_COMPONENT_NAME_QC,
                                                            (uint32_t)strlen((const char*)MHSI_COMPONENT_NAME_QC),
                                                            NULL,
                                                            &g_mhsi_qc_logging_id)))
                    {
                        MHSI_LOG_ERROR(("Diag Registration for QC failed system_status 0x%X", system_status));
                    }
                    else if (SYSTEMITC_OK != (system_status = SYSTEMITC_API_Init()))
                    {
                        MHSI_LOG_ERROR(("SYSTEMITC_API_Init Failed system_status 0x%X", system_status));
                    }
                    else if (SYSTEMTIME_STATUS_OK != (system_status = SYSTEMTIME_Init()))
                    {
                        MHSI_LOG_ERROR(("SYSTEMTIME_Init Failed system_status 0x%X", system_status));
                    }
#ifndef ENABLE_IBSI_SUPPORT
                    else if (BINXML_API_STATUS_OK != (binxml_api_status = BINXML_API_Initialise()))
                    {
                        MHSI_LOG_ERROR(("BINXML_API_Initialise Failed binxml_api_status 0x%X", binxml_api_status));
                    }
#endif
#ifdef MHSI_ENABLE_SYSTEMSTRING
                    else if(SYSTEMSTRING_STATUS_OK != (system_status = SYSTEMSTRING_Init()))
                    {
                        MHSI_LOG_ERROR(("SYSTEMSTRING_Init Failed system_status 0x%X", system_status));
                    }
#endif

#ifdef MHSI_ENABLE_SYSTEMALARM
                    else if(SYSTEMALARM_STATUS_OK != (system_status = SYSTEMALARM_Init()))
                    {
                        MHSI_LOG_ERROR(("SYSTEMALARM_Init Failed system_status 0x%X", system_status));
                    }
#endif
                    else if(MHSI_INT_STATUS_OK != MHSI_CFG_ReadConfigValues())
                    {
                        MHSI_LOG_ERROR(("MHSI_CFG_ReadConfigValues Failed"));
                    }
                    else if (MHSI_INT_STATUS_OK != MHSI_CC_HandleRunLevel(new_run_level))
                    {
                        MHSI_LOG_ERROR(("MHSI_CC_HandleRunLevel Failed for run level: 0x%x", new_run_level));
                    }
                    else if (MHSI_INT_STATUS_OK != MHSI_QC_HandleRunLevel(new_run_level))
                    {
                        MHSI_LOG_ERROR(("MHSI_QC_HandleRunLevel Failed for run level: 0x%x",new_run_level));
                    }
                    else
                    {
                        f_mhsi_current_runlevel = new_run_level;
                        status = MHSI_API_STATUS_OK;
                    }
                }
                break;

                case MHSI_API_RUN_LEVEL_PREPARE:
                case MHSI_API_RUN_LEVEL_ACTIVE:
                case MHSI_API_RUN_LEVEL_PVR:
                {
                    if (MHSI_INT_STATUS_OK != MHSI_CC_HandleRunLevel(new_run_level))
                    {
                        MHSI_LOG_ERROR(("MHSI_CC_HandleRunLevel Failed for run level: 0x%X", new_run_level));
                    }
                    else if (MHSI_INT_STATUS_OK != MHSI_QC_HandleRunLevel(new_run_level))
                    {
                        MHSI_LOG_ERROR(("MHSI_QC_HandleRunLevel Failed for run level: 0x%X", new_run_level));
                    }
                    else
                    {
                        f_mhsi_current_runlevel = new_run_level;
                        status = MHSI_API_STATUS_OK;
                    }
                }
                break;

                case MHSI_API_RUN_LEVEL_SHUTDOWN:
                {
                    status = MHSI_API_STATUS_OK;

                    if (MHSI_INT_STATUS_OK != MHSI_QC_HandleRunLevel(new_run_level))
                    {
                        MHSI_LOG_ERROR(("MHSI_QC_HandleRunLevel Failed 0x%X", new_run_level));
                        status = MHSI_API_STATUS_NOT_OK;
                        /* continue the termination */
                    }
#ifdef MHSI_ENABLE_SYSTEMSTRING
                    if(SYSTEMSTRING_STATUS_OK != (system_status = SYSTEMSTRING_Term()))
                    {
                        MHSI_LOG_ERROR(("SYSTEMSTRING_Term Failed system_status 0x%X", system_status));
                    }
#endif

                    /* Will be enabled once BinXML termination is supported */
#if 0
                    if (BINXML_API_STATUS_OK  != (binxml_api_status = BINXML_API_Terminate( )))
                    {
                        MHSI_LOG_ERROR(("BINXML_API_Terminate Failed 0x%X", binxml_api_status));
                        status = MHSI_API_STATUS_NOT_OK;
                        /* continue the termination */
                    }
#endif
                    if (MHSI_INT_STATUS_OK != MHSI_CC_HandleRunLevel(new_run_level))
                    {
                        MHSI_LOG_ERROR(("MHSI_CC_HandleRunLevel Failed 0x%X", new_run_level));
                        status = MHSI_API_STATUS_NOT_OK;
                        /* continue the termination */
                    }

                    if (SYSTEMTIME_STATUS_OK != SYSTEMTIME_Term())
                    {
                        MHSI_LOG_ERROR(("SYSTEMTIME_Term Failed"));
                        status = MHSI_API_STATUS_NOT_OK;
                        /* continue the termination */
                    }

                    if (SYSTEMITC_OK != SYSTEMITC_API_Term())
                    {
                        MHSI_LOG_ERROR(("SYSTEMITC_API_Term Failed"));
                        status = MHSI_API_STATUS_NOT_OK;
                        /* continue the termination */
                    }

                    /* This check will be removed once CMCF implements this function */
                    if(DIAG_LOG_STATUS_SUCCESS != (system_status = DIAG_LOG_UnregisterTraceSegment(
                                                        g_mhsi_cc_logging_id)))
                    {
                        MHSI_LOG_ERROR(("Diag Unregistered failed status 0x%X",system_status));
                        status = MHSI_API_STATUS_NOT_OK;
                        /* continue the termination */
                    }

                    if(DIAG_LOG_STATUS_SUCCESS != (system_status = DIAG_LOG_Term()))
                    {
                        MHSI_LOG_ERROR(("Diag term failed status 0x%X",system_status));
                        status = MHSI_API_STATUS_NOT_OK;
                        /* continue the termination */
                    }

#ifdef MHSI_ENABLE_SYSTEMSTRING
                    if(SYSTEMSTRING_STATUS_OK != (system_status = SYSTEMSTRING_Term()))
                    {
                        MHSI_LOG_ERROR(("SYSTEMSTRING_Term Failed system_status 0x%X", system_status));
                    }
#endif

#ifdef MHSI_ENABLE_SYSTEMALARM
                    if(SYSTEMALARM_STATUS_OK != (system_status = SYSTEMALARM_Term()))
                    {
                        MHSI_LOG_ERROR(("SYSTEMALARM_Term Failed system_status 0x%X", system_status));
                    }
#endif

                    f_mhsi_current_runlevel = new_run_level;
                }
                break;

                default:
                {
                    status = MHSI_API_STATUS_INVALID_RUN_LEVEL;
                    MHSI_LOG_FATAL(("Invalid Run level %u Present Run level %u",
                                     new_run_level, f_mhsi_current_runlevel));
                }
                break;
            }
        }
    }while(flag);

    return(status);
}

/*****************************************************************************
 *  Function Name : MHSI_API_Init
 ****************************************************************************/
 /*!
 *  \brief          Once the MHSI enters active state (run level active) it is
 *                  ready for usage. At this point caller has to
 *                  initialize the interface using this interface.
 *
 *  \param[in]      mhsi_state_callbk_func_ptr - callback registered by middleware
 *                  to inform MW about the change in MHSI state
 *
 *  \return         Returns the status of the request as MHSI_API_STATUS.
 *                  Possible values are
 *                  MHSI_API_STATUS_OK - Request executed successfully.
 *                  MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                  MHSI_API_STATUS_INVALID_STATE - If the Run level is not active
 *                  MHSI_API_STATUS_ALREADY_INTIALIZED - MHSI already intialized
 *
 *  \pre            MHSI was at active run level.
 *
 *  \post           MHSI interface ready for use.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_Init(
                        MHSI_API_STATE_CHANGE_CALLBACK  mhsi_state_callbk_func_ptr)
{
    MHSI_API_STATUS  return_status = MHSI_API_STATUS_NOT_OK;
    MHSI_INT_STATUS  status = MHSI_INT_STATUS_NOT_OK;
    bool             flag = false;

    MHSI_DECLARE_FUNCTION("MHSI_API_Init");
    MHSI_LOG_FN_ENTRY();

    do
    {
        if(g_mhsi_initialized)
        {
            return_status = MHSI_API_STATUS_ALREADY_INTIALIZED;
            MHSI_LOG_INFO1(("MHSI is Already Initialized"));
            break;
        }
        if(f_mhsi_current_runlevel != MHSI_API_RUN_LEVEL_ACTIVE)
        {
            return_status = MHSI_API_STATUS_INVALID_STATE;
            MHSI_LOG_ERROR(("Invalid Run level %d",f_mhsi_current_runlevel));
            break;
        }

        if(NULL == mhsi_state_callbk_func_ptr)
        {
            return_status = MHSI_API_STATUS_INVALID_PARAMETER;
            MHSI_LOG_ERROR(("Invalid Params"));
            break;
        }

        /* Assign the Middleware callback */
        MHSI_CC_UpdateMhsi_MiddlewareCb(mhsi_state_callbk_func_ptr);

        /* Initialise the MHSI Internal state */
        MHSI_CC_UpdateInternalState(MHSI_CC_INT_STATE_IDLE);

        /* Configure the SDAL and QC */
        status = MHSI_CC_Init();

        if(status == MHSI_INT_STATUS_OK)
        {
            g_mhsi_initialized = true;
            return_status = MHSI_API_STATUS_OK;
        }

#ifdef ENABLE_IBSI_RMD
        IBSI_RMD_API_Init();
#endif
    }while(flag);

    MHSI_LOG_FN_EXIT(return_status);

    return(return_status);
}

/******************************************************************************
 *  Function Name : MHSI_API_Term
 *****************************************************************************/
 /*!
 *  \brief          This interface will terminate the MHSI interface.
 *
 *  \return         Returns the status of the request as MHSI_API_STATUS.
 *                  Possible values are
 *                  MHSI_API_STATUS_OK - Request executed successfully.
 *                  MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                  MHSI_API_STATUS_UNINTIALIZED - MHSI is not initialized.
 *
 *  \pre            MHSI was initialized and ready.
 *
 *  \post           MHSI interface will be terminated.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_Term(void)
{
    MHSI_API_STATUS return_status = MHSI_API_STATUS_NOT_OK;
    MHSI_INT_STATUS status        = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_API_Term");
    MHSI_LOG_FN_ENTRY();

    if(g_mhsi_initialized)
    {
        status = MHSI_CC_Term();

        if(status == MHSI_INT_STATUS_OK)
        {
            g_mhsi_initialized = false;
            return_status = MHSI_API_STATUS_OK;
        }
    }
    else
    {
        return_status = MHSI_API_STATUS_UNINTIALIZED;
        MHSI_LOG_ERROR(("MHSI is not Initialized"));
    }

    MHSI_LOG_FN_EXIT(return_status);

    return(return_status);
}

/******************************************************************************
 *  Function Name : MHSI_API_Start
 *****************************************************************************/
 /*!
 *  \brief         This interface will start the MHSI component
 *                 The Source will be initiated to start the data collection
 *                 based on the language and xconnection specific
 *                 Once the data collection is initiated, Middleware will be
 *                 notified of the status through the callback registered during
 *                 the MHSI_API_Init()
 *
 *  \param[in]     preferred_si_languages - List of DVB ISO 639 langauage codes
 *                 This will be a NULL terminated list of preferred languages
 *                 Each preferred language will be of 3 bytes in the order of
 *                 prefernce
 *  \param[in]     connection - media connection
 *
 *  \return        Returns the status of the request as MHSI_API_STATUS.
 *                 possible values are
 *                 MHSI_API_STATUS_OK - Request executed successfully.
 *                 MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                 MHSI_API_STATUS_UNINTIALIZED - MHSI is not initialized.
 *                 MHSI_API_STATUS_INVALID_PARAMETER - invalid parameter
 *
 *  \pre           MHSI was initialized and ready.
 *
 *  \post          MHSI component is ready to start the collection
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_Start (
                                const char* preferred_si_languages,
                                uint32_t    connection)
{
    MHSI_API_STATUS   return_status = MHSI_API_STATUS_NOT_OK;
    MHSI_CC_INT_STATE mhsi_current_int_state;
    MHSI_INT_STATUS   status = MHSI_INT_STATUS_NOT_OK;
    bool              flag = false;

    MHSI_DECLARE_FUNCTION("MHSI_API_Start");
    MHSI_LOG_FN_ENTRY();

    do
    {
        if(!g_mhsi_initialized)
        {
            return_status = MHSI_API_STATUS_UNINTIALIZED;
            MHSI_LOG_FATAL(("MHSI is not Initialized"));
            break;
        }
        /* check for invalid param */
        if(NULL == preferred_si_languages)
        {
            return_status = MHSI_API_STATUS_INVALID_PARAMETER;
            break;
        }
        if(strlen(preferred_si_languages) > MHSI_MAX_LANG_BYTES)
        {
            return_status = MHSI_API_STATUS_INVALID_PARAMETER;
            break;
        }

        MHSI_CC_GetInternalState(&mhsi_current_int_state);

        /*
         * MHSI Start can be initiated only if it is the first time call
         * or if MHSI was successfully stopped before
         */
        if((MHSI_CC_INT_STATE_IDLE != mhsi_current_int_state) &&
           (MHSI_CC_INT_STATE_STOPPED != mhsi_current_int_state))
        {
            return_status = MHSI_API_STATUS_INVALID_STATE;
            break;
        }

        MHSI_LOG_INFO1(("preferred_si_language %s hMC=0x%x",
                          preferred_si_languages,
                          connection));

        /* Update the internal MHSI state to STARTING SOURCE*/
        MHSI_CC_UpdateInternalState(MHSI_CC_INT_STATE_STARTING_SOURCE);

        /* Updates the Preferrence language */
        MHSI_CC_SetSiPreferenceLang(preferred_si_languages);

        /* Updates the connection */
        MHSI_CC_UpdateConnection(connection);

        MHSI_LOG_EVENT(("Posting event MHSI_CC_EV_REQUEST_START"));

        /* Post the Start event to MHSI Task */
        status = MHSI_PostEventToMhsiTask(
                                    MHSI_CC_EV_REQUEST_START,
                                    NULL,
                                    0U);

        if(status == MHSI_INT_STATUS_OK)
        {
            return_status = MHSI_API_STATUS_OK;
        }
    }while(flag);

    MHSI_LOG_FN_EXIT(return_status);

    return(return_status);
}

/******************************************************************************
 *  Function Name : MHSI_API_ConfigureAcquisitionInfo
 *****************************************************************************/
 /*!
 *  @brief          This API will be used by the client to configure the
 *                  Acquisition parameters.
 *                  This API should be called once the MHSI Run level
 *                  MHSI_API_RUN_LEVEL_ACTIVE/MHSI_API_RUN_LEVEL_PVR is set and
 *                  before MHSI_API_Start() is called.
 *                  It is the clients responsibilty for freeing up the memory
 *                  allocated for passing acquisition parameters.
 *
 *  @param[in]     acquisition_config_info - a pointer to the acquisition info
 *                      refer MHSI_API_ACQUISITION_CONFIG
 *
 *  @return        Returns the status of the request as MHSI_API_STATUS.
 *                 possible values are
 *                 MHSI_API_STATUS_OK - Request executed successfully.
 *                 MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                 MHSI_API_STATUS_INVALID_PARAMETER - invalid parameter
 *                 MHSI_API_STATUS_INVALID_STATE - if MHSI is started already or
 *                          thsi is called before ACTIVE/PVR run level
 *
 *  @pre           MHSI was in Active Run Level Level
 *
 *  @post          MHSI should be started after this function call
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_ConfigureAcquisitionInfo(
                          MHSI_API_ACQUISITION_CONFIG* acquisition_config_info)
{

    MHSI_API_STATUS   return_status = MHSI_API_STATUS_NOT_OK;
    MHSI_INT_STATUS   int_status;
    MHSI_CC_INT_STATE state;
    uint32_t          ii;

    MHSI_DECLARE_FUNCTION("MHSI_API_ConfigureAcquisitionInfo");
    MHSI_LOG_FN_ENTRY();

    acquisition_config_info = acquisition_config_info;

    MHSI_CC_GetInternalState(&state);

    if(!g_mhsi_initialized)
    {
        return_status = MHSI_API_STATUS_UNINTIALIZED;
        MHSI_LOG_ERROR(("MHSI is not Initialized"));
    }
    else if ((MHSI_API_RUN_LEVEL_ACTIVE != f_mhsi_current_runlevel) &&
             (MHSI_API_RUN_LEVEL_PVR != f_mhsi_current_runlevel))
    {
        MHSI_LOG_ERROR(("MHSI can not be configured - not in ACTIVE/PVR run level [%u]", f_mhsi_current_runlevel));
        return_status = MHSI_API_STATUS_INVALID_STATE;
    }
    else if((MHSI_CC_INT_STATE_IDLE != state) &&
            (MHSI_CC_INT_STATE_STOPPED != state) &&
            (MHSI_CC_INT_STATE_SUSPENDED != state))
    {
        return_status = MHSI_API_STATUS_INVALID_STATE;
        MHSI_LOG_ERROR(("MHSI can not be configured - not in the right state = %d", state));
    }
    else if(NULL == acquisition_config_info)
    {
        MHSI_LOG_ERROR(("Null parameter passed"));
        return_status = MHSI_API_STATUS_INVALID_PARAMETER;
    }
    else if(MHSI_INT_STATUS_OK !=(int_status =  MHSI_CFG_OverrideConfigInfo(acquisition_config_info)))
    {
        MHSI_LOG_ERROR(("Falied to override existing configuration parameters"));
        if(MHSI_INT_STATUS_INVALID_PARAMETER == int_status)
        {
            return_status = MHSI_API_STATUS_INVALID_PARAMETER;
        }
    }
    else
    {
        return_status = MHSI_API_STATUS_OK;
        if((MHSI_CC_INT_STATE_SUSPENDED != state))
        {
            if(MHSI_API_CONFIG_PARAM_TYPE_STORAGE_INFO == acquisition_config_info->config_param_type)
            {
                for(ii = 0U;
                ii < acquisition_config_info->config_param_info.schedule_acquisition_info->num_of_schedule_config;
                ii++)
                {
                    MHSI_CC_PARTITION_SetClearOnAvailable(ii);
                }
            }
        }
    }

    MHSI_LOG_FN_EXIT(return_status);

    return(return_status);
}


/******************************************************************************
 *  Function Name : MHSI_API_Stop
 *****************************************************************************/
 /*!
 *  \brief          This interface will stop the MHSI
 *                  During stop MHSI should cancel all the requests given to
 *                  collect the files if any and flush out all the collected data.
 *                  Client should wait until it gets a callback from MHSI
 *                  Once the data collection is stopped, Middleware will be
 *                  notified of the status through the callback registered during
 *                  the MHSI_API_Init()
 *
 *  \return         Returns the status of the request as MHSI_API_STATUS.
 *                  possible values are
 *                  MHSI_API_STATUS_OK - Request executed successfully.
 *                  MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                  MHSI_API_STATUS_UNINTIALIZED - MHSI is not initialized.
 *
 *  \pre            MHSI was initialized and ready.
 *
 *  \post           MHSI data collection is stopped
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_Stop(void)
{
    MHSI_API_STATUS   return_status = MHSI_API_STATUS_NOT_OK;
    MHSI_INT_STATUS   status;
    MHSI_CC_INT_STATE mhsi_current_int_state;
    bool              flag = false;

    MHSI_DECLARE_FUNCTION("MHSI_API_Stop");
    MHSI_LOG_FN_ENTRY();

    do
    {
        if(!g_mhsi_initialized)
        {
            return_status = MHSI_API_STATUS_UNINTIALIZED;
            MHSI_LOG_FATAL(("MHSI is not Initialized"));
            break;
        }

        MHSI_CC_GetInternalState(&mhsi_current_int_state);

        MHSI_LOG_INFO3(("MHSI Internal state 0x%X",
                        mhsi_current_int_state));

        if((MHSI_CC_INT_STATE_RUNNING != mhsi_current_int_state) &&
           (MHSI_CC_INT_STATE_SUSPENDING_SOURCE != mhsi_current_int_state) &&
           (MHSI_CC_INT_STATE_SUSPENDED != mhsi_current_int_state) &&
           (MHSI_CC_INT_STATE_RESUMING_SOURCE != mhsi_current_int_state))

        {
            return_status = MHSI_API_STATUS_INVALID_STATE;
            break;
        }

        MHSI_LOG_EVENT(("Posting event MHSI_CC_EV_REQUEST_STOP"));

        /* Post the event to MHSI Task */
        status = MHSI_PostEventToMhsiTask(
                                    MHSI_CC_EV_REQUEST_STOP,
                                    NULL,
                                    0U);
        if(status == MHSI_INT_STATUS_OK)
        {
            return_status = MHSI_API_STATUS_OK;
        }
    }while(flag);

    MHSI_LOG_FN_EXIT(return_status);

    return(return_status);
}

/******************************************************************************
 *  Function Name : MHSI_API_Suspend
 *****************************************************************************/
 /*!
 *  \brief         This interface will pause the MHSI collection. Client should
 *                 wait until it gets state change callback from MHSI. Because
 *                 Client should not go and proceed in resuming until it gets to
 *                 know that suspend is successfull.
 *
 *  \return        Returns the status of the request as MHSI_API_STATUS.
 *                 possible values are
 *                 MHSI_API_STATUS_OK - Request executed successfully.
 *                 MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                 MHSI_API_STATUS_UNINTIALIZED - MHSI is not initialized.
 *
 *  \pre           MHSI was in Running state.
 *
 *  \post          MHSI is suspended
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_Suspend(void)
{
    MHSI_API_STATUS   return_status = MHSI_API_STATUS_NOT_OK;
    MHSI_INT_STATUS   status;
    MHSI_CC_INT_STATE current_cc_int_state;

    MHSI_DECLARE_FUNCTION("MHSI_API_Suspend");
    MHSI_LOG_FN_ENTRY();

    if(g_mhsi_initialized)
    {
        MHSI_CC_GetInternalState(&current_cc_int_state);

        MHSI_LOG_INFO3(("MHSI Internal state 0x%X",
                        current_cc_int_state));

        if((MHSI_CC_INT_STATE_RUNNING == current_cc_int_state) ||
           (MHSI_CC_INT_STATE_STARTING_SOURCE == current_cc_int_state) ||
           (MHSI_CC_INT_STATE_RESUMING_SOURCE == current_cc_int_state))
        {
            MHSI_LOG_EVENT(("Posting event MHSI_CC_EV_SUSPEND_MHSI"));

            MHSI_CC_UpdateInternalState(MHSI_CC_INT_STATE_SUSPENDING_SOURCE);

            /* Post the Start event to MHSI Task */
            status = MHSI_PostEventToMhsiTask(
                                    MHSI_CC_EV_SUSPEND_MHSI,
                                    NULL,
                                    0U);
            if(status == MHSI_INT_STATUS_OK)
            {
                return_status = MHSI_API_STATUS_OK;
            }
        }
        else
        {
            return_status = MHSI_API_STATUS_INVALID_STATE;
        }
    }
    else
    {
        return_status = MHSI_API_STATUS_UNINTIALIZED;
        MHSI_LOG_FATAL(("MHSI is not Initialized"));
    }

    MHSI_LOG_FN_EXIT(return_status);

    return(return_status);
}

/******************************************************************************
 *  Function Name : MHSI_API_AssignConnection
 *****************************************************************************/
 /*!
 *  \brief          This interface will assign the connection to be used
 *                  for MHSI data collection.
 *
 *  \param[in]      connection - media connection
 *
 *  \return         Returns the status of the request as MHSI_API_STATUS.
 *                  possible values are
 *                  MHSI_API_STATUS_OK - Request executed successfully.
 *                  MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                  MHSI_API_STATUS_UNINTIALIZED - MHSI is not
 *                  initialized.
 *                  MHSI_API_STATUS_INVALID_STATE - Invalid state
 *
 *  \pre            MHSI is in Suspended State.
 *
 *  \post           New connection is Assigned
 *                  On resume call, the the MHSI collection will be started
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_AssignConnection(uint32_t connection)
{
    MHSI_API_STATUS  return_status = MHSI_API_STATUS_NOT_OK;
    MHSI_INT_STATUS  status;
    MHSI_CC_INT_STATE   current_cc_int_state;

    MHSI_DECLARE_FUNCTION("MHSI_API_AssignConnection");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_PARAMS(("hMC=0x%x",connection));

    if(g_mhsi_initialized)
    {
        MHSI_CC_GetInternalState(&current_cc_int_state);

        MHSI_LOG_INFO3(("MHSI Internal state 0x%X",
                        current_cc_int_state));

        if(MHSI_CC_INT_STATE_SUSPENDED == current_cc_int_state)
        {
            MHSI_CC_UpdateConnection(connection);

            MHSI_LOG_EVENT(("Posting event MHSI_CC_EV_ASSIGN_CONNECTION"));

            /* Post the Start event to MHSI Task */
            status = MHSI_PostEventToMhsiTask(
                                     MHSI_CC_EV_ASSIGN_CONNECTION,
                                     NULL,
                                     0U);

            if(status == MHSI_INT_STATUS_OK)
            {
                return_status = MHSI_API_STATUS_OK;
            }
        }
        else
        {
            return_status = MHSI_API_STATUS_INVALID_STATE;
        }
    }
    else
    {
        return_status = MHSI_API_STATUS_UNINTIALIZED;
        MHSI_LOG_FATAL(("MHSI is not Initialized"));
    }

    MHSI_LOG_FN_EXIT(return_status);

    return(return_status);
}


/******************************************************************************
 *  Function Name : MHSI_API_Resume
 *****************************************************************************/
 /*!
 *  \brief          This interface will resume the MHSI for data collection.
 *                  This should be called only if the the session is
 *                  successfully suspended.
 *
 *  \return         Returns the status of the request as MHSI_API_STATUS.
 *                  possible values are
 *                  MHSI_API_STATUS_OK - Request executed successfully.
 *                  MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                  MHSI_API_STATUS_UNINTIALIZED - MHSI is not initialized
 *                  MHSI_API_STATUS_MHSI_NOT_INITIALIZED - MHSI is not
 *                          initialized.
 *
 *  \pre            MHSI was suspended and the New connection has been assigned
 *
 *  \post           MHSI resumes the collection
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_Resume(void)
{
    MHSI_API_STATUS   return_status = MHSI_API_STATUS_NOT_OK;
    MHSI_INT_STATUS   status  = MHSI_INT_STATUS_NOT_OK;
    MHSI_CC_INT_STATE current_cc_int_state;

    MHSI_DECLARE_FUNCTION("MHSI_API_Resume");
    MHSI_LOG_FN_ENTRY();

    if(g_mhsi_initialized)
    {
        MHSI_CC_GetInternalState(&current_cc_int_state);

        MHSI_LOG_INFO3(("MHSI Internal state 0x%X",
                        current_cc_int_state));

        if(MHSI_CC_INT_STATE_SUSPENDED == current_cc_int_state)
        {
            MHSI_LOG_EVENT(("Posting event MHSI_CC_EV_RESUME_MHSI"));

            MHSI_CC_UpdateInternalState(MHSI_CC_INT_STATE_RESUMING_SOURCE);
            /* Post the Start event to MHSI Task */
            status = MHSI_PostEventToMhsiTask(
                                    MHSI_CC_EV_RESUME_MHSI,
                                    NULL,
                                    0U);
            if(status == MHSI_INT_STATUS_OK)
            {
                return_status = MHSI_API_STATUS_OK;
            }
        }
        else
        {
            return_status = MHSI_API_STATUS_INVALID_STATE;
        }
    }
    else
    {
        return_status = MHSI_API_STATUS_UNINTIALIZED;
        MHSI_LOG_FATAL(("MHSI is not Initialized"));
    }

    MHSI_LOG_FN_EXIT(return_status);

    return(return_status);
}

/*******************************************************************************************
 *  Function Name : MHSI_API_SetPreferredSILang
 *******************************************************************************************/
 /*!
 *  \brief      This interface will be used to set the preferred SI language
 *              on box language change after FTI is done and multi lang db files are already collected
 *              in MGW box on bootup Also this interface serves for usecase when booking future or current
 *              event in MGW or IPC box enables CC and QC to query for lang db files list as per current UI language set
 *              in MGW box.Also Caller needs to check for Null string is not passed.
 *
 *  \param      preferred_si_languages - Null terminated List of DVB ISO 639
 *                                       langauage codes
.*
 *  \return     Returns the status of the request as MHSI_API_STATUS.
 *              possible values are
 *              MHSI_API_STATUS_OK - Request executed successfully.
 *              MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *              MHSI_API_STATUS_UNINTIALIZED - MHSI is not initialized
 *              MHSI_API_STATUS_FEATURE_NOT_SUPPORTED - MHSI is not supporting
 *              this feature
 *
 *  \pre        MHSI was initialized and ready.
  *
  *  \post      Preferred SI Language has been Set and serves CC and QC to query for lang db files
                list as per current UI language set in MGW box 
 *******************************************************************************************/
MHSI_API_STATUS MHSI_API_SetPreferredSILang(const char* preferred_si_language)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_OK;
    MHSI_DECLARE_FUNCTION("MHSI_API_SetPreferredSILang");
    MHSI_LOG_FN_ENTRY();

    if(g_mhsi_initialized)
    {
        MHSI_CC_SetSiPreferenceLang(preferred_si_language);
        MHSI_CC_SetPrefLanguage(preferred_si_language);
        MHSI_LOG_INFO1(("selected preferred SI language is %s",preferred_si_language));
    }
    else
    {
        status = MHSI_API_STATUS_UNINTIALIZED;
        MHSI_LOG_FATAL(("MHSI is not Initialized"));
    }
    MHSI_LOG_FN_EXIT(status);
    return(status);
}


/******************************************************************************
 *  Function Name : MHSI_API_SetSILanguage
 *****************************************************************************/
 /*!
 *  \brief      This interface will be used to set the preferred language.
 *              CC can delete all language dependent files and
 *              collect language dependent  files based on newly set preference
 *              without stopping the MHSI
 *
 *  \param      preferred_si_languages - Null terminated List of DVB ISO 639
                                        langauage codes
 *
 *  \return     Returns the status of the request as MHSI_API_STATUS.
 *              possible values are
 *              MHSI_API_STATUS_OK - Request executed successfully.
 *              MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *              MHSI_API_STATUS_UNINTIALIZED - MHSI is not initialized
 *              MHSI_API_STATUS_FEATURE_NOT_SUPPORTED - MHSI is not supporting
 *              this feature
 *
 *  \pre        MHSI was initialized and ready.
 *
 *  \post       Language has been Set and the MHSI collection can be resumed
 *              for this language
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_SetSILanguage(const char* preferred_si_languages)
{

    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_API_STATUS   return_status = MHSI_API_STATUS_NOT_OK;
    MHSI_CC_INT_STATE current_cc_int_state;

    MHSI_DECLARE_FUNCTION("MHSI_API_SetSILanguage");
    MHSI_LOG_FN_ENTRY();

    if(g_mhsi_initialized)
    {
        if(NULL != preferred_si_languages)
        {
            if(MHSI_CC_IsLangChangeAllowedNow(preferred_si_languages))
            {
                /* if lang change can be done now, post event to mhsi task */
                MHSI_CC_SetSiPreferenceLang(preferred_si_languages);

                MHSI_CC_GetInternalState(&current_cc_int_state);

                if(MHSI_CC_INT_STATE_SUSPENDED != current_cc_int_state)
                {
                    MHSI_LOG_EVENT(("Posting event MHSI_CC_EV_SI_CHECK_PENDING_TASKS"));

                    /* Post the Start event to MHSI Task */
                    status = MHSI_PostEventToMhsiTask(
                                            MHSI_CC_EV_SI_CHECK_PENDING_TASKS,
                                            NULL,
                                            0U);
                }
                else
                {
                    /* if MHSI is suspended currently, perform update on resume */
                    MHSI_CC_SetUpdateRequiredStatus(true);
                    status = MHSI_INT_STATUS_OK;
                }
            }
            else
            {
                MHSI_LOG_WARN(("Update is in progress, will handle Language change shortly"));
                status = MHSI_INT_STATUS_OK;
            }
        }
        else
        {
            MHSI_LOG_ERROR(("Input is a NULL string"));
            return_status = MHSI_API_STATUS_INVALID_PARAMETER;
        }

        if(status == MHSI_INT_STATUS_OK)
        {
            return_status = MHSI_API_STATUS_OK;
        }
    }
    else
    {
        return_status = MHSI_API_STATUS_UNINTIALIZED;
        MHSI_LOG_FATAL(("MHSI is not Initialized"));
    }

    MHSI_LOG_FN_EXIT(return_status);
    return(return_status);
}


/******************************************************************************
 * Function Name : MHSI_API_RegisterScheduleUpdateListener
 *****************************************************************************/
/*!
 * \brief              This interface is used to register the schedule info listener,
 *                     which will be called when the schedule info is getting
 *                     changed. Client can take action based on the type of change.
 *                     As of now maximum 5 listeners are supported.
 *
 * \param[in]          schedule_info_listener - pointer to the schedule info listener
 *                          callback function
 * \param[in]          schedule_info_filter - allows the client to get only
 *                     the required schedule change info. Notification will be sent
 *                     for the events for which the bit field is set e.g. for
 *                     getting notifications for event data changes and for
 *                     group info changes, set schedule_info_filter =
 *                     MHSI_API_SCHEDULE_INFO_TYPE_EVENT | MHSI_API_SCHEDULE_INFO_TYPE_GROUP
 *
 * \return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Error occurred.
 *                          MHSI_API_STATUS_UNINTIALIZED - MHSI is not initialized
 *                          MHSI_API_STATUS_EXCEEDING_MAX_NUMBER_OF_LISTENERS
 *
 * \pre                MHSI was initialized and ready.
 *
 * \post               MHSI interface will register the listener. The specified
 *                          listener function will be called when there is any
 *                          update as specified in the filter.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_RegisterScheduleInfoListener(
                         MHSI_API_SCHEDULE_INFO_LISTENER schedule_info_listener,
                         MHSI_API_SCHEDULE_INFO_TYPE     schedule_info_filter)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_API_RegisterScheduleInfoListener");
    MHSI_LOG_FN_ENTRY();

    if(g_mhsi_initialized)
    {
        if(schedule_info_listener == NULL)
        {
            status = MHSI_API_STATUS_INVALID_PARAMETER;
            MHSI_LOG_ERROR(("Invalid Parameter schedule_info_listener"));
        }
        else if ((schedule_info_filter &
                 (MHSI_API_SCHEDULE_INFO_TYPE_EVENT |
                  MHSI_API_SCHEDULE_INFO_TYPE_GROUP |
                  MHSI_API_SCHEDULE_INFO_TYPE_UPDATE_TYPE)) != schedule_info_filter)
        {
            status = MHSI_API_STATUS_INVALID_PARAMETER;
            MHSI_LOG_ERROR(("Invalid Parameter schedule_info_filter: 0x%X",schedule_info_filter));
        }
        else
        {
            status = MHSI_CC_RegisterScheduleInfoListener(
                                                          schedule_info_listener,
                                                          schedule_info_filter);
        }
    }
    else
    {
        status = MHSI_API_STATUS_UNINTIALIZED;
        MHSI_LOG_FATAL(("MHSI is not Initialized"));
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/******************************************************************************
 * Function Name : MHSI_API_UnRegisterScheduleInfoListener
 *****************************************************************************/
/*!
 * \brief              Interface to unregister the schedule info listener
 *
 * \param[in]          schedule_info_listener - schedule info listener function
 *                     ptr.
 *
 * \return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_API_STATUS_UNINTIALIZED - MHSI is not initialized
 *
 * \pre                MHSI was initialized and ready.
 *
 * \post               MHSI interface unregisters the listener.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_UnRegisterScheduleInfoListener(
                         MHSI_API_SCHEDULE_INFO_LISTENER schedule_info_listener)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_API_UnRegisterScheduleInfoListener");
    MHSI_LOG_FN_ENTRY();

    if(g_mhsi_initialized)
    {
        status = MHSI_CC_UnRegisterScheduleInfoListener(schedule_info_listener);
    }
    else
    {
        status = MHSI_API_STATUS_UNINTIALIZED;
        MHSI_LOG_FATAL(("MHSI is not Initialized"));
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/******************************************************************************
 * Function Name : MHSI_API_GetScheduleDepth
 *****************************************************************************/
/*!
 * \brief              This interface is to get the available schedule depth information
 *
 * \param[in]          schedule_info_type - Schedule info Type
 *                         For this Type the Max schedule Depth Available will
 *                         be returned.
 *
 * \param[out]         schedule_depth_info - schedule depth info. will be updated
 *                     only for schedule info types having start date time and
 *                     end date time. For example, group will not have start
 *                     date time and end date time.
 *                     The schedule_depth_info value will indicate the depth
 *                     upto which is now available for queries. It does not include
 *                     segments or databases which are currently being fetched
 *                     (not yet available) or have been deleted.
 *
 * \return             Possible return values:
 *                          MHSI_API_STATUS_OK - Schedule info is available.
 *                          Where the info type can have a start and end time, the
 *                          schedule_depth_info will be updated with these values.
 *                          Where the specified info type does not have a
 *                          meaningful start/end time (e.g. group info), the
 *                          schedule_depth_info will not be changed.
 *                          MHSI_API_STATUS_NOT_OK - An error occurred.
 *                          MHSI_API_STATUS_UNINTIALIZED - MHSI is not initialized
 *                          MHSI_API_STATUS_NO_SCHEDULE_INFORMATION - No schedule
 *                              information available.
 *                     The schedule info types which are not having start date time
 *                     and end date time, if the return value is MHSI_API_STATUS_OK
 *                     then data is available, if data is not available the return
 *                     status will be MHSI_API_STATUS_NO_SCHEDULE_INFORMATION.
 *
 * \pre                MHSI was initialized and ready.
 *
 * \post               Schedule depth information retreived successfully.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_GetScheduleDepth(
                              MHSI_API_SCHEDULE_INFO_TYPE   schedule_info_type,
                              MHSI_API_SCHEDULE_DEPTH_INFO* schedule_depth_info)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_INT_STATUS int_status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_API_GetScheduleDepth");
    MHSI_LOG_FN_ENTRY();

    if(g_mhsi_initialized)
    {
        if(schedule_depth_info == NULL)
        {
            status = MHSI_API_STATUS_INVALID_PARAMETER;
            MHSI_LOG_ERROR(("schedule_depth_info is NULL"));
        }
        else
        {
            int_status = MHSI_CC_Collection_GetScheduleDepthAvailable(
                                                           schedule_info_type,
                                                           schedule_depth_info);
            if(int_status == MHSI_INT_STATUS_SCHEDULE_INFO_UNAVAILABLE)
            {
                status = MHSI_API_STATUS_NO_SCHEDULE_INFORMATION;
            }
            else if(int_status == MHSI_INT_STATUS_OK)
            {
                status = MHSI_API_STATUS_OK;
            }
            else
            {
                status = MHSI_API_STATUS_NOT_OK;
            }
        }
    }
    else
    {
        status = MHSI_API_STATUS_UNINTIALIZED;
        MHSI_LOG_FATAL(("MHSI is not Initialized"));
    }

    MHSI_LOG_FN_EXIT(status);
    return (status);
}

/******************************************************************************
 * Function Name : MHSI_API_RegisterServiceAcquisitionListener
 *****************************************************************************/
/*!
 * @brief              This interface will register the service acquisition listener.
 *                     listener will be called when there is a change in service DB.
 *                     maximum 5 listeners will be supported.
 *
 * @param[in]          schedule_info_listener - pointer to the service acquisition info
 *                     listener callback function.
 *
 *
 * @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Error occurred.
 *                          MHSI_API_STATUS_EXCEEDING_MAX_NUMBER_OF_LISTENERS
 *
 * @pre                MHSI was initialized and ready.
 *


 * @post               MHSI interface will register the listener. The specified
 *          listener function will be called when there is any service DB related
 *          update.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_RegisterServiceAcquisitionListener(
                    MHSI_API_SERVICE_ACQUISITION_LISTENER service_acquisition_listener)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_API_RegisterServiceAcquisitionListener");
    MHSI_LOG_FN_ENTRY();

    if(g_mhsi_initialized)
    {
        if(service_acquisition_listener == NULL)
        {
            status = MHSI_API_STATUS_INVALID_PARAMETER;
            MHSI_LOG_ERROR(("Invalid Parameter service_acquisition_listener"));
        }
        else
        {
            status = MHSI_CC_RegisterServiceAcquisitionListener(service_acquisition_listener);
        }
    }
    else
    {
        status = MHSI_API_STATUS_UNINTIALIZED;
        MHSI_LOG_FATAL(("MHSI is not Initialized"));
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}

/******************************************************************************
 * Function Name : MHSI_API_UnRegisterServiceAcquisitionListener
 *****************************************************************************/
/*!
 * @brief              Interface to unregister the service acquisition listener
 *
 * @param[in]          service_acquisition_listener - service acquisition listener
 *                     function ptr.
 *
 * @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 * @pre                MHSI was initialized and ready.
 *                     The specified service acquisition listener has already
 *                     been registered.
 *
 * @post               MHSI interface unregisters the listener.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_UnRegisterServiceAcquisitionListener(
                    MHSI_API_SERVICE_ACQUISITION_LISTENER service_acquisition_listener)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_API_UnRegisterServiceAcquisitionListener");
    MHSI_LOG_FN_ENTRY();

    if(g_mhsi_initialized)
    {
        status = MHSI_CC_UnRegisterServiceAcquisitionListener(service_acquisition_listener);
    }
    else
    {
        status = MHSI_API_STATUS_UNINTIALIZED;
        MHSI_LOG_FATAL(("MHSI is not Initialized"));
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}

/******************************************************************************
 * Function Name : MHSI_API_RegisterPartitionUsageListener
 *****************************************************************************/
/*!
 * @brief              Register the partition usage listener.
 *                     The Listener will be called whenever partition usage
 *                     requirements change.
 *
 * @param[in]          partition_usage_listener - pointer to the partition usage listener
 *                                           callback function
 *
 * @return             Returns the status of the request as MHSI_API_STATUS.
 *                     Possible values are:
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_INVALID_PARAMETER - Invalid parameter.
 *
 * @pre                MHSI was initialized and ready.
 *
 * @post               MHSI interface will register the listener.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_RegisterPartitionUsageListener(
                    MHSI_API_PARTITION_USAGE_LISTENER disk_usage_listener)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_OK;

    MHSI_DECLARE_FUNCTION("MHSI_API_RegisterPartitionUsageListener");
    MHSI_LOG_FN_ENTRY();

    if(g_mhsi_initialized)
    {
        if(disk_usage_listener == NULL)
        {
            status = MHSI_API_STATUS_INVALID_PARAMETER;
            MHSI_LOG_ERROR(("Invalid Parameter disk_usage_listener"));
        }
        else
        {
            if(MHSI_INT_STATUS_OK != MHSI_CC_PARTITION_AddUsageListener(disk_usage_listener))
            {
                status = MHSI_API_STATUS_NOT_OK;
            }
        }
    }
    else
    {
        status = MHSI_API_STATUS_UNINTIALIZED;
        MHSI_LOG_FATAL(("MHSI is not Initialized"));
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/******************************************************************************
 * Function Name : MHSI_API_UnregisterPartitionUsageListener
 *****************************************************************************/
/*!
 * @brief              Interface to unregister the partition usage listener
 *
 * @param[in]          partition_usage_listener - pointer to the partition usage listener
 *                          callback function
 *
 * @return             Returns the status of the request as MHSI_API_STATUS.
 *                     Possible values are:
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_INVALID_PARAMETER - Invalid parameter.
 *
 * @pre                MHSI was initialized and ready.
 *
 * @post               MHSI interface unregisters the listener.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_UnregisterPartitionUsageListener(
                    MHSI_API_PARTITION_USAGE_LISTENER disk_usage_listener)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_OK;

    MHSI_DECLARE_FUNCTION("MHSI_API_UnregisterPartitionUsageListener");
    MHSI_LOG_FN_ENTRY();

    if(g_mhsi_initialized)
    {
        if(disk_usage_listener == NULL)
        {
            status = MHSI_API_STATUS_INVALID_PARAMETER;
            MHSI_LOG_ERROR(("Invalid Parameter disk_usage_listener"));
        }
        else
        {
            if(MHSI_INT_STATUS_OK != MHSI_CC_PARTITION_RemoveUsageListener(disk_usage_listener))
            {
                status = MHSI_API_STATUS_NOT_OK;
            }
        }
    }
    else
    {
        status = MHSI_API_STATUS_UNINTIALIZED;
        MHSI_LOG_FATAL(("MHSI is not Initialized"));
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}

/******************************************************************************
 * Function Name : MHSI_API_SetPartitionState
 *****************************************************************************/
/*!
 * @brief              Set the partition state.
 *                     The state of the partition is informed to MHSI:
 *                     MHSI_API_PARTITION_STATE_AVAILABLE - MHSI can use the partition.
 *                     MHSI_API_PARTITION_STATE_FORCED_UNAVAILABLE - MHSI will stop using the partition
 *                                                               and report the usage asynchronously.
 *                     MHSI_API_PARTITION_STATE_UNAVAILABLE - The partition has gone down.
 *
 * @param[in]          partition_indx - The zero based partition index for which the state is being set.
 * @param[in]          partition_state - One of the MHSI_API_PARTITION_STATE values.
 *
 * @return             Returns the status of the request as MHSI_API_STATUS.
 *                     Possible values are:
 *                          MHSI_API_STATUS_OK - Request was registered successfully.
 *                          MHSI_API_STATUS_INVALID_PARAMETER - Invalid parameter.
 *                          MHSI_API_INT_STATUS_NOT_OK - Otherwise.
 *
 * @pre                MHSI was initialized and ready.
 *
 * @post               The current partition state is registered with MHSI.
 *
 * @note               The API status is synchronous only for the states
 *                     MHSI_API_PARTITION_STATE_AVAILABLE and
 *                     MHSI_API_PARTITION_STATE_UNAVAILABLE.
 *                     For MHSI_API_PARTITION_STATE_FORCED_UNAVAILABLE although the API returns
 *                     MHSI_API_STATUS_OK, the status of the operation is reported through the
 *                     registered partition listener.
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_SetPartitionState(uint32_t partition_indx,
                                           MHSI_API_PARTITION_STATE partition_state)

{
    MHSI_API_STATUS status = MHSI_API_STATUS_OK;

    MHSI_DECLARE_FUNCTION("MHSI_API_SetPartitionState");
    MHSI_LOG_FN_ENTRY();

    if(g_mhsi_initialized)
    {
        if((partition_state <= MHSI_API_PARTITION_STATE_UNDEF) ||
           (partition_state >= MHSI_API_PARTITION_STATE_LAST_VALUE))
        {
            status = MHSI_API_STATUS_INVALID_PARAMETER;
        }
        else
        {
            if(MHSI_INT_STATUS_OK != MHSI_CC_PARTITION_SetState(partition_indx,
                                                                partition_state))
            {
                status = MHSI_API_STATUS_NOT_OK;
            }
        }
    }
    else
    {
        status = MHSI_API_STATUS_UNINTIALIZED;
        MHSI_LOG_FATAL(("MHSI is not Initialized"));
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}

/******************************************************************************
 * Function Name : MHSI_API_GetActiveDirectoryName
 *****************************************************************************/
/*!
 * \brief              Interface to get active directory name. Maximum length of
 *                     directory db name is MHSI_MAX_FILE_NAME_LENGTH (128),
 *                     Client should allocate & send the same.
 *
 * \param[out]         active_dir_name - Currently active directory name
 *
 * \return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_API_STATUS_UNINTIALIZED - MHSI is not initialized
 *
 * \pre                active_dir_name is empty.
 *
 * \post               if request executed properly then active_dir_name will
 *                     hold current active directory name.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_GetActiveDirectoryName(char* active_dir_name)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_API_GetActiveDirectoryName");
    MHSI_LOG_FN_ENTRY();

    if(g_mhsi_initialized)
    {
        status = MHSI_CC_GetActiveDirectoryName(active_dir_name);
        if (status == MHSI_INT_STATUS_OK)
        {
            status = MHSI_API_STATUS_OK;
        }
    }
    else
    {
        status = MHSI_API_STATUS_UNINTIALIZED;
        MHSI_LOG_FATAL(("MHSI is not Initialized"));
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}

/******************************************************************************
 * Function Name : MHSI_API_GetCurrentFileListInfo
 *****************************************************************************/
/*!
 * \brief          Interface to get current active DB file list information of requested language. Maximum
 *                 number of file list info is MHSI_MAXIMUM_NUMBER_FILES (128), Client should allocate
 *                 & send the same. If DB file for requested language is not available then
 *                 number_of_db_infos_copied will be zero.
 *
 * \param[in]      pref_language - File list information is requested for this preffered language.
*
 * \param[out]     list_info - Information about the list of files collected and to be collected.
 * \param[out]     number_of_db_infos_copied -Number of DBs info are copied in list_info
 *
 * \return         Returns the status of the request as MHSI_API_STATUS.
 *                     possible values are
 *                     MHSI_API_STATUS_OK - Request executed successfully.
 *                     MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                     MHSI_API_STATUS_UNINTIALIZED - MHSI is not initialized
 *
 * \pre            list_info is empty.
 * \pre            number_of_db_infos_copied is zero.
 *
 * \post           if request executed properly then list_info will hold current active directory DB file list
 *                 information and number_of_db_infos_copied will hold number of files are copied in
 *                 the list_info.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_GetCurrentFileListInfo(MHSI_API_CURRENT_FILE_LIST_INFO *list_info,
                                                        uint32_t *number_of_db_infos_copied, unsigned char* pref_language)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_API_GetCurrentFileListInfo");
    MHSI_LOG_FN_ENTRY();

    if(g_mhsi_initialized)
    {
#ifdef FEATURE_MEDIA_GATEWAY
        status = MHSI_CC_GetCurrentFileListInfo(list_info, number_of_db_infos_copied, pref_language);
        if (status == MHSI_INT_STATUS_OK)
        {
            status = MHSI_API_STATUS_OK;
        }
        else
#endif
        {
            status = MHSI_API_STATUS_INFO_NOT_FOUND;
        }
    }
    else
    {
        status = MHSI_API_STATUS_UNINTIALIZED;
        MHSI_LOG_FATAL(("MHSI is not Initialized"));
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}

/******************************************************************************
 * Function Name : MHSI_API_NotifyDBStatusUpdate
 *****************************************************************************/
/*!
 * \brief          Interface to notifies IBSI/MHSI client about DB status.
 *
 * \param[in]      box_language - Client needs notification about this lang type DBs.
*
 * \param[out]     None
 *
 * \return         Returns the status of the request as MHSI_API_STATUS.
 *                     possible values are
 *                     MHSI_API_STATUS_OK - Request executed successfully.
 *                     MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                     MHSI_API_STATUS_UNINTIALIZED - MHSI is not initialized
 *
 * \pre            Client don't have update of DB status (box_language type files)
 *
 * \post           if request executed properly then IBSI/MHSI clients
 *                 holds db(string db files) status
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_NotifyDBStatusUpdate(char* box_language)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_API_NotifyDBStatusUpdate");
    MHSI_LOG_FN_ENTRY();

    if(g_mhsi_initialized)
    {
#ifdef FEATURE_MEDIA_GATEWAY
        status = MHSI_CC_NotifyDBStatusUpdate(box_language);
        if (status == MHSI_INT_STATUS_OK)
        {
            status = MHSI_API_STATUS_OK;
        }
        else
#endif
        {
            status = MHSI_API_STATUS_INFO_NOT_FOUND;
        }
    }
    else
    {
        status = MHSI_API_STATUS_UNINTIALIZED;
        MHSI_LOG_FATAL(("MHSI is not Initialized"));
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}

#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
/******************************************************************************
 * Function Name : MHSI_API_GetDiagnosticsInfo
 *****************************************************************************/
/*!
 * \brief              Interface to get MHSI DBs info for all three lists i.e 
 *                     current, update and update during update list.
 *
 *                     Note: only current list is supported as of now
 *
 * \param[out]         diaginfo_buffer - Buffer containing diagnostic information
 *
 * \return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_GetDiagnosticsInfo(UBYTE *diaginfo_buffer, USHORT buffer_size)

{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_API_GetDiagnosticsInfo");
    MHSI_LOG_FN_ENTRY();

    if(NULL == diaginfo_buffer)
    {
        status = MHSI_API_STATUS_NOT_OK;
        return status;
    }
    status = MHSI_CC_Get_Diagnostic_info(MHSI_DIAG_LIST_TYPE_CURR,diaginfo_buffer,buffer_size);
    return status;
}

#endif

/******************************************************************************
 *  Function Name : MHSI_API_SetDefaultSiLang
 *****************************************************************************/
 /*!
 *  \brief      This interface will be used to set the default language.
 *  \param      default language - Null terminated DVB ISO 639
 *                                 langauage code
 *
 *  \return     None
 *
 *****************************************************************************/
void MHSI_API_SetDefaultSiLang(char *lang)
{
    MHSI_CC_DEFAULT_LANG_CHANGE_PL pld;
    MHSI_API_STATUS api_status = MHSI_API_STATUS_NOT_OK;
    MHSI_INT_STATUS int_status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_API_SetDefaultSiLang");
    MHSI_LOG_FN_ENTRY();
    if(lang != NULL)
    {
        memcpy(pld.lang, lang, MHSI_MAX_ISO_LANG_CODE);

        int_status = MHSI_PostEventToMhsiTask(MHSI_CC_EV_DEFAULT_LANG_CHANGE, &pld, sizeof(pld));

        if (int_status == MHSI_INT_STATUS_OK)
        {
            api_status = MHSI_API_STATUS_OK;
        }
    }

    MHSI_LOG_FN_EXIT(0);
}


