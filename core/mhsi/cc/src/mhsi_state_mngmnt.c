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
*  Task/Module Name    :Content Controller
*  File Name           :mhsi_state_mngmnt.c
*  Author              :Pooja S
*  Originated          :19/04/2010
*
*  Description         :MHSI Internal state Management
*                       State Change Notification to Middleware
*
******************************************************************************/
/* ANSI Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <string.h>
#include <stdbool.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Inc */
#include "system_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "diag_log.h"
#include "systemstring.h"

/* MHSI API Includes  */
#include "apimhsi.h"

/* Inter Module */
#include "mhsi_internal.h"
#include "mhsi_log.h"
#include "mhsi_cfg.h"
#include "apimhsi.h"

/* Intra Module */
#include "mhsi_cc_iftoqc.h"
#include "mhsi_cc_internal.h"
#include "mhsi_cc_utility.h"
#include "mhsi_cc_collection.h"
#include "mhsi_cc_directory_db.h"

/* Global variable for the MHSI State Params */
static MHSI_INT_INFO_PARAMS f_mhsi_int_info_params;

char f_preferred_language[MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS];
char f_default_language[MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS];

/* Global variable for the Source state */
static MHSI_CC_SOURCE_STATE f_mhsi_source_state;

static MHSI_INT_STATUS MHSI_CC_ConvertInternalStateToAPIState(
                                    MHSI_CC_INT_STATE mhsi_cc_int_state,
                                    MHSI_API_STATE*       mhsi_state);

/******************************************************************************
 *  Function Name : MHSI_CC_HandleInternalState
 *****************************************************************************/
 /*!
 *  \brief          This will handle the Status change events from SDAL
 *
 *  \param[in]      event_payload
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_HandleInternalState(void* event_payload)
{
    MHSI_INT_STATUS          status = MHSI_INT_STATUS_NOT_OK;
    MHSI_CC_INT_STATE        current_int_state;
    MHSI_CC_STATE_CHANGE_PL* state_payload =
                                      (MHSI_CC_STATE_CHANGE_PL*)event_payload;

    MHSI_DECLARE_FUNCTION("MHSI_CC_HandleInternalState");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO3(("CC source_state 0x%X reason 0x%X",
                   state_payload->source_state,
                   state_payload->state_chng_reason));

    switch(state_payload->source_state)
    {
         case MHSI_CC_SOURCE_STATE_RUNNING:
         {
            /* Get the current source state and check if the
             * MHSI state needs to be updated to Middleware
             */
            MHSI_CC_GetInternalState(&current_int_state);

            MHSI_LOG_INFO3(("prev_state 0x%X source_state 0x%X",
                           current_int_state,
                           state_payload->source_state));

            if((MHSI_CC_INT_STATE_STARTING_SOURCE == current_int_state)  ||
               (MHSI_CC_INT_STATE_RESUMING_SOURCE == current_int_state))
            {
                /* Update the internal Source state to RUNNING */
                MHSI_CC_UpdateInternalState(MHSI_CC_INT_STATE_RUNNING);

                MHSI_CC_UpdateMWState();
            }

            MHSI_CC_UpdateSourceState(
                                    state_payload->source_state,
                                    state_payload->state_chng_reason);

            MHSI_LOG_INFO1(("MHSI state_chng_reason 0x%X", state_payload->state_chng_reason));

            /* Check the reason type for the state RUNNING */
            if(state_payload->state_chng_reason ==
                            MHSI_CC_SOURCE_STATUS_REASON_DATA_COLLECTION_POSSIBLE )
            {
                MHSI_LOG_WARN(("Is update necessary? %d", MHSI_CC_IsUpdateReq()));

                /* cehck if an update is pending */
                if(MHSI_CC_IsUpdateReq())
                {
                    MHSI_LOG_EVENT(("Posting event MHSI_CC_EV_SI_CHECK_PENDING_TASKS"));

                    /* Post the Start event to MHSI Task */
                    status = MHSI_PostEventToMhsiTask(
                                            MHSI_CC_EV_SI_CHECK_PENDING_TASKS,
                                            NULL,
                                            0U);
                    if(status != MHSI_INT_STATUS_OK)
                    {
                        MHSI_LOG_WARN(("MHSI_PostEventToMhsiTask failed"));
                    }
                }
                else
                {
                    MHSI_LOG_INFO1(("Starting file acquisition"));

                    /* Acquire the directory.db file */
                    status = MHSI_CC_Collection_StartCollection();
                }
            }
            else if (state_payload->state_chng_reason ==
                            MHSI_CC_SOURCE_STATUS_REASON_DATA_COLLECTION_NOT_POSSIBLE)
            {
                MHSI_LOG_INFO1(("Data Collection Not Possible"));
            }
            else
            {
                    /* Misra */
            }
         }
         break;

         case MHSI_CC_SOURCE_STATE_STOPPED:
         {
            MHSI_LOG_INFO3(("Stop the MHSI Collection"));

            status = MHSI_CC_Collection_StopCollection();
         }
         break;

         case MHSI_CC_SOURCE_STATE_SUSPENDED:
         {
            /* Get the current source state and check if the
             * MHSI state needs to be updated to Middleware
             */
            MHSI_CC_GetInternalState(&current_int_state);

            MHSI_LOG_INFO3(("MHSI_CC_HandleInternalState prev_state 0x%X source_state 0x%X",
                           current_int_state,
                           state_payload->source_state));

            if(MHSI_CC_INT_STATE_SUSPENDING_SOURCE == current_int_state)
            {
            /* Update the internal Source state */
               MHSI_CC_UpdateInternalState(MHSI_CC_INT_STATE_SUSPENDED);

                MHSI_CC_UpdateMWState();
            }

            MHSI_CC_UpdateSourceState(
                                    state_payload->source_state,
                                    state_payload->state_chng_reason);

            status = MHSI_INT_STATUS_OK;
         }
         break;

        default:
        break;
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}

/******************************************************************************
*  Function Name : MHSI_CC_UpdateInternalState
*****************************************************************************/
/*!
*  \brief          This function updates the internal MHSI source state as and
*                  when SDAL reports
*
*  \param[in]      cc_state - updated source state
*
*  \post           Updates the internal state
*
*****************************************************************************/
void MHSI_CC_UpdateInternalState(MHSI_CC_INT_STATE mhsi_cc_int_state)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_UpdateInternalState");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("MHSI Internal State:prev 0x%X updated 0x%X",
                   f_mhsi_int_info_params.mhsi_cc_int_state,
                   mhsi_cc_int_state));

    f_mhsi_int_info_params.mhsi_cc_int_state = mhsi_cc_int_state;

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/******************************************************************************
*  Function Name : MHSI_CC_GetInternalState
*****************************************************************************/
/*!
*  \brief          This function extracts the current internal MHSI source state
*
*  \param[out]     current_source_state - current source state
*
*  \pre            MHSI initialsed and ready
*
*****************************************************************************/
void MHSI_CC_GetInternalState(MHSI_CC_INT_STATE* mhsi_current_int_state)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_GetInternalState");
    MHSI_LOG_FN_ENTRY();

    *mhsi_current_int_state = f_mhsi_int_info_params.mhsi_cc_int_state;

    MHSI_LOG_INFO3(("Current Internal State: 0x%X ", *mhsi_current_int_state));

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/*****************************************************************************
*  Function Name : MHSI_CC_ConvertInternalStateToAPIState
*****************************************************************************/
/*!
*  \brief          This function converts the internal state to API state so as
*                  be return/update to Middleware
*
*  \param[in]      mhsi_cc_int_state - source state
*  \param[out]     mhsi_state - middleware state mapped to internal source state
*
*
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
*
*****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_ConvertInternalStateToAPIState(
                                        MHSI_CC_INT_STATE mhsi_cc_int_state,
                                        MHSI_API_STATE*   mhsi_state)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_ConvertInternalStateToAPIState");
    MHSI_LOG_FN_ENTRY();

    switch(mhsi_cc_int_state)
    {
        case MHSI_CC_INT_STATE_RUNNING:
        {
            *mhsi_state = MHSI_API_STATE_RUNNING;
        }
        break;

        case MHSI_CC_INT_STATE_STOPPED:
        {
            *mhsi_state = MHSI_API_STATE_STOPPED;
        }
        break;

        case MHSI_CC_INT_STATE_SUSPENDED:
        {
            *mhsi_state = MHSI_API_STATE_SUSPENDED;
        }
        break;

        default:
        {
            status = MHSI_INT_STATUS_NOT_OK;
        }
        break;
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}

/******************************************************************************
*  Function Name : MHSI_CC_UpdateMWState
*****************************************************************************/
/*!
*  \brief          This function updates the MHSI state. The same is notified
*                  to the middleware
*
*****************************************************************************/
void MHSI_CC_UpdateMWState(void)
{
    MHSI_API_STATE  mhsi_state = MHSI_API_STATE_UNDEF;
    MHSI_CC_INT_STATE cc_state;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_UpdateMWState");
    MHSI_LOG_FN_ENTRY();

    MHSI_CC_GetInternalState(&cc_state);

    status = MHSI_CC_ConvertInternalStateToAPIState(cc_state,&mhsi_state);

    if(status == MHSI_INT_STATUS_OK)
    {
        MHSI_LOG_INFO1(("Updating Middleware State: to 0x%X", mhsi_state));

        /* Notify only relevant states to Middleware */
        f_mhsi_int_info_params.mhsi_state_callback_to_middleware(mhsi_state);
    }

    MHSI_LOG_FN_EXIT(status);
}


/******************************************************************************
*  Function Name : MHSI_CC_UpdateMhsi_MiddlewareCb
*****************************************************************************/
/*!
*  \brief          This function sets the callback registered by the Middleware
*                  to inform the MW when the MHSI state changes
*
*  \param[in]      func_ptr - callback function
*
*****************************************************************************/
void MHSI_CC_UpdateMhsi_MiddlewareCb(MHSI_API_STATE_CHANGE_CALLBACK func_ptr)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_UpdateMhsi_MiddlewareCb");
    MHSI_LOG_FN_ENTRY();

    f_mhsi_int_info_params.mhsi_state_callback_to_middleware = func_ptr;

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/******************************************************************************
*  Function Name : MHSI_CC_UpdateMhsi_QCCb
*****************************************************************************/
/*!
*  \brief          This function sets the callback registered by the QC
*                  to inform the QC about the file status
*
*  \param[in]      func_ptr - callback function
*
*****************************************************************************/
void MHSI_CC_UpdateMhsi_QCCb(MHSI_CC_FILE_UPDATION_CALLBACK func_ptr)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_UpdateMhsi_QCCb");
    MHSI_LOG_FN_ENTRY();

    f_mhsi_int_info_params.mhsi_cc_qc_file_update_callbk = func_ptr;

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/******************************************************************************
*  Function Name : MHSI_CC_UpdateSourceState
*****************************************************************************/
/*!
*  \brief          This function updates the internal source state
*                  This is not used as of now. Implemented for future use
*
*  \param[in]      cc_state - updated source state
*  \param[in]      mhsi_state_change_reason - reason for the update in the state
*
*
*****************************************************************************/
void MHSI_CC_UpdateSourceState(
                       MHSI_CC_SOURCE_STATE         cc_state,
                       MHSI_CC_SOURCE_STATUS_REASON mhsi_state_change_reason)
{
/*lint -e(715)*/
    MHSI_DECLARE_FUNCTION("MHSI_CC_UpdateSourceState");
    MHSI_LOG_FN_ENTRY();

    mhsi_state_change_reason = mhsi_state_change_reason;
    f_mhsi_source_state = cc_state;
    f_mhsi_source_state = f_mhsi_source_state;

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
/*lint -save -e(715)*/
}


/******************************************************************************
*  Function Name : MHSI_CC_SetSiPreferenceLang
*****************************************************************************/
/*!
*  \brief          This function sets the preferred language for the MHSI
*                  collection provided by MW
*
*  \param[in]      preferred_lang - language details
*
*
*****************************************************************************/
void MHSI_CC_SetSiPreferenceLang(const char *preferred_lang)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_SetSiPreferenceLang");
    MHSI_LOG_FN_ENTRY();

    strncpy(f_mhsi_int_info_params.si_preferred_language,
            preferred_lang,
            (sizeof(f_mhsi_int_info_params.si_preferred_language) - 1U));

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/******************************************************************************
*  Function Name : MHSI_CC_GetSiPreferenceLang
*****************************************************************************/
/*!
*  \brief          This function gets the current preferred language details
*
*  \param[out]      preferred_lang - language details
*
*
*****************************************************************************/
void MHSI_CC_GetSiPreferenceLang(char* current_preferred_lang)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_GetSiPreferenceLang");
    MHSI_LOG_FN_ENTRY();

    strcpy(current_preferred_lang,f_mhsi_int_info_params.si_preferred_language);

    MHSI_LOG_INFO1(("current_preferred_lang %s", current_preferred_lang));

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/*******************************************************************************
* Function Name: MHSI_CC_GetPrefLanguage
*******************************************************************************/
/*!
* @brief    Get the currently chosen preferred language
*
* @param[out] pref_language the preferred language
*
*******************************************************************************/
void MHSI_CC_GetPrefLanguage(char* pref_language)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_GetPrefLanguage");
    MHSI_LOG_FN_ENTRY();

    strncpy(pref_language,f_preferred_language,MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS);

    MHSI_LOG_INFO1(("preferred_lang %s", pref_language));

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/*******************************************************************************
* Function Name: MHSI_CC_SetDefaultLanguage
*******************************************************************************/
/*!
* @brief    Set the currently chosen default language
*
* @param[in] event_payload the default language
*
*******************************************************************************/
void MHSI_CC_SetDefaultLanguage(void *event_payload)
{
    MHSI_CC_DEFAULT_LANG_CHANGE_PL *payload = (MHSI_CC_DEFAULT_LANG_CHANGE_PL *)event_payload;

    MHSI_DECLARE_FUNCTION("MHSI_CC_SetDefaultLanguage");
    MHSI_LOG_FN_ENTRY();

    strncpy(f_default_language, payload->lang, (MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS - 1U));
    f_default_language[MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS - 1U] = '\0';

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/*******************************************************************************
* Function Name: MHSI_CC_GetDefaultLanguage
*******************************************************************************/
/*!
* @brief        Get the currently chosen default language
*
* @param[out]   default_lang the default language
*
*******************************************************************************/
void MHSI_CC_GetDefaultLanguage(char* default_lang)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_GetDefaultLanguage");
    MHSI_LOG_FN_ENTRY();

    strncpy(default_lang, f_default_language, MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS);

    MHSI_LOG_INFO1(("default_language %s", default_lang));

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/*******************************************************************************
* Function Name: MHSI_CC_SetPrefLanguage
*******************************************************************************/
/*!
* @brief    Set the currently chosen preferred language
*
* @param[in] pref_language the preferred language
*
*******************************************************************************/
void MHSI_CC_SetPrefLanguage(const char* pref_language)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_SetPrefLanguage");
    MHSI_LOG_FN_ENTRY();

    strncpy(f_preferred_language, pref_language, (MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS - 1U));
    f_preferred_language[MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS - 1U] = '\0';
    MHSI_LOG_INFO1(("Preferred language set to %s", f_preferred_language));

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/******************************************************************************
*  Function Name : MHSI_CC_UpdateFileStatusToQC
*****************************************************************************/
/*!
*  \brief          Updates QC about the file status
*
*  \param[in]      mhsi_file_type - file type
*  \param[in]      file_start_date_and_time - start date and time
*  \param[in]      file_end_date_and_time - end date and time
*  \param[in]      key_start - key start value
*  \param[in]      key_end - key end value
*
*  \return         None.
*
*****************************************************************************/
void MHSI_CC_UpdateFileStatusToQC(
                             MHSI_INT_FILE_TYPE  mhsi_file_type,
                             uint32_t            file_start_date_and_time,
                             uint32_t            file_end_date_and_time,
                             uint32_t            key_start,
                             uint32_t            key_end,
                             MHSI_CC_FILE_STATUS file_collection_status)
{
    MHSI_CC_UPDATED_FILE_INFO file_info;

    MHSI_DECLARE_FUNCTION("MHSI_CC_UpdateFileStatusToQC");
    MHSI_LOG_FN_ENTRY();

    file_info.mhsi_file_type = mhsi_file_type;
    file_info.file_start_date_and_time = file_start_date_and_time;
    file_info.file_end_date_and_time = file_end_date_and_time;
    file_info.key_start = key_start;
    file_info.key_end = key_end;
    file_info.file_status = file_collection_status;

    MHSI_LOG_INFO3(("Notify QC about the acquired file: type 0x%X", file_info.mhsi_file_type));

    /* Notify QC about the file status */
    if(f_mhsi_int_info_params.mhsi_cc_qc_file_update_callbk)
    {
        f_mhsi_int_info_params.mhsi_cc_qc_file_update_callbk(file_info);
    }
    else
    {
        MHSI_LOG_WARN(("Notifying QC about the file status not possible"));
    }

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

#ifdef MHSI_GLOBAL_DATA_PRINT
extern MHSI_API_RUN_LEVEL f_mhsi_current_runlevel;
void MHSI_Print_State_MGMT_Variables(void)
{
    MHSI_DECLARE_FUNCTION("MHSI_Print_State_MGMT_Variables");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_FATAL(("MHSI: Run Level %u Int State %u Lang %s Source State %u",
                f_mhsi_current_runlevel,
                f_mhsi_int_info_params.mhsi_cc_int_state,
                f_mhsi_int_info_params.si_preferred_language,
                f_mhsi_source_state));
    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}
#endif

