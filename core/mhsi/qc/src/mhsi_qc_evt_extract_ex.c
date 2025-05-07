/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name                : MHSI
*  Task/Module Name            : Complete Event Extractor / Query Controller
*  File Name                   : mhsi_qc_evt_extract_ex.c
*  Author                      : SridharB.
*  Originated                  : 10/02/2011
*
*  Description                 : This source file implements the functinality
*                                to extract requisite event information based
*                                on the generic API interface design.
*
******************************************************************************/
/* ANSI Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemutil_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemconfig.h"
#include "systemstring.h"

/* API Includes  */
#include "binxml_api.h"
#include "apimhsi.h"
#include "dbengine_api.h"

/* MHSI Includes */
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_memman.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_qc_internal.h"
#include "mhsi_qc_iftocc.h"
#include "mhsi_log.h"
#include "mhsi_qc_binxml_hlpr.h"
#include "mhsi_qc_tools.h"

/*!
 *  @brief  Macro to get the state of the given element.
 */
#define MHSI_QC_GET_DB_PREP_STATE(state, element)  \
            (((state) & (uint32_t)((uint32_t)0x00000001 << (uint32_t)(element)))?true:false)

/*!
 *  @brief  Macro to set the state of the given element.
 */
#define MHSI_QC_SET_DB_PREP_STATE(state, element)  \
            ((state) |= (uint32_t)((uint32_t)0x00000001 << (uint32_t)(element)))

/*!
 *  @brief  Macro to reset the state of the given element.
 */
#define MHSI_QC_RESET_DB_PREP_STATE(state, element) \
            ((state) ^= (uint32_t)((uint32_t)0x00000001 << (uint32_t)(element)))


/*!
 *  @brief  Macro for maximum ehandles available per service and per segment.
 */
#define MHSI_MAX_HANDLE_REQUEST_PER_QUERY           (1000U)


static char f_mhsi_qc_query_by_ehandle[] =  "SELECT "
                                            "E.e_handle, "
                                            "E.event_id, "
                                            "E.duration, "
                                            "E.genre_rating, "
                                            "E.flags,"
                                            "E.event_ref, "
                                            "E.binxml_fragment, "
                                            "C.content_ref, "
                                            "C.binxml_fragment, "
                                            "E.c_handle "
                                            "FROM Event AS E, Content AS C "
                                            "WHERE E.e_handle=:A AND E.c_handle=C.c_handle;";

static char f_mhsi_qc_query_by_event_id_time[]= "SELECT "
                                                "E.e_handle"
                                                ",E.c_handle"
                                                ",E.duration"
                                                ",E.event_id"
                                                " FROM Event AS E"
                                                " WHERE ((E.e_handle > :ST_KEY AND E.e_handle < :END_KEY)"
                                                " AND E.event_id= :EV_ID);";

static char f_mhsi_qc_query_by_time[] = "SELECT "
                                        "E.e_handle"
                                        ",E.c_handle"
                                        ",E.duration"
                                        ",E.event_id"
                                        " FROM Event AS E"
                                        " WHERE (E.e_handle > :ST_KEY AND E.e_handle < :END_KEY);";

static char f_mhsi_qc_basic_query_by_e_handle[] = "SELECT "
                                                  "E.e_handle"
                                                  ",E.duration"
                                                  ",E.event_id"
                                                  " FROM Event AS E"
                                                  " WHERE E.e_handle=:A ;";

static char f_mhsi_qc_query_get_e_handle_using_c_handle[] ="SELECT "
                                                           "E.e_handle, "
                                                           "E.duration "
                                                           "FROM Event AS E "
                                                           "WHERE E.c_handle=:A;";

static char f_mhsi_qc_query_by_event_ref[] =  "SELECT "
                                            "E.e_handle"
                                            ",E.c_handle"
                                            ",E.duration"
                                            ",E.event_id"
                                            " FROM Event AS E"
                                            " WHERE (E.event_ref = :EVENT_REF);";

static char f_mhsi_qc_query_by_content_ref[] = "SELECT "
                                            "E.e_handle"
                                            ",E.c_handle"
                                            ",E.duration"
                                            ",E.event_id"
                                            " FROM Event AS E, Content AS C "
                                            "WHERE (E.c_handle=C.c_handle AND C.content_ref = :CONTENT_REF);";

static char f_mhsi_qc_query_get_content_info_by_evt_ref[] = "SELECT "
                                                            "E.event_id"
                                                            ",E.e_handle"
                                                            ",E.c_handle"
                                                            ",C.binxml_fragment"
                                                            ",C.content_ref"
                                                            " FROM Event AS E, Content AS C "
                                                            " WHERE (E.c_handle=C.c_handle AND E.event_ref = :EVENT_REF);";

static char f_mhsi_qc_query_get_content_binxml_by_c_handle[] = "SELECT"
                                                            " binxml_fragment"
                                                            " FROM"
                                                            " Content"
                                                            " WHERE c_handle = :A ;";

static MHSI_QC_QUERY g_mhsi_qc_query_ex[] = {
    {
        (uint32_t)MHSI_QC_QUERY_TYPE_EX_UNDEF,
        NULL
    },

    {
        (uint32_t)MHSI_QC_QUERY_TYPE_EX_BY_EHANDLE,
        f_mhsi_qc_query_by_ehandle
    },

    {
        (uint32_t)MHSI_QC_QUERY_TYPE_EX_BY_EVENTID_TIME,
        f_mhsi_qc_query_by_event_id_time
    },

    {
        (uint32_t)MHSI_QC_QUERY_TYPE_EX_BY_TIME_WINDOW,
        f_mhsi_qc_query_by_time
    },

    {
        (uint32_t)MHSI_QC_QUERY_TYPE_EX_GET_EHANDLE_BY_CHANDLE,
        f_mhsi_qc_query_get_e_handle_using_c_handle
    },

    {
        (uint32_t)MHSI_QC_QUERY_TYPE_EX_GET_EHANDLE_BY_EVENT_REF,
        f_mhsi_qc_query_by_event_ref
    },

    {
        (uint32_t)MHSI_QC_QUERY_TYPE_EX_GET_EHANDLE_BY_CONTENT_REF,
        f_mhsi_qc_query_by_content_ref
    },

    {
        (uint32_t)MHSI_QC_QUERY_TYPE_EX_GET_CONTENT_INFO_BY_EVENT_REF,
        f_mhsi_qc_query_get_content_info_by_evt_ref
    },

    {
        (uint32_t)MHSI_QC_QUERY_TYPE_EX_GET_CONTENT_BINXML_BY_CHANDLE,
        f_mhsi_qc_query_get_content_binxml_by_c_handle
    },

    {
        MHSI_QC_QUERY_TYPE_EX_GET_BASIC_EVENT_BY_E_HANDLE,
        f_mhsi_qc_basic_query_by_e_handle
    },

    {
        (uint32_t)MHSI_QC_QUERY_TYPE_EX_LASTVALUE,
        NULL
    }
};


extern bool g_mhsi_initialized;

int tolower(int c);

static MHSI_INT_STATUS MHSI_QC_RetrieveRequisiteEventInfoCB(
                                            void* p_arg,
                                            int32_t argc,
                                            const char** str_val,
                                            const int32_t* str_len,
                                            const int32_t* int_val,
                                            void* result);


static MHSI_INT_STATUS MHSI_QC_ExtractByEventIDEx(
                                    MHSI_QC_QUERY_INFO *query_info,
                                    MHSI_INT_EVENT_CRITERIA *int_event_criteria );
static MHSI_INT_STATUS MHSI_QC_ExtractTimeWindowEx(
                                    MHSI_QC_QUERY_INFO *query_info,
                                    MHSI_INT_EVENT_CRITERIA *int_event_criteria );

static MHSI_INT_STATUS MHSI_QC_TimeBasedCB(
                                            void* p_arg,
                                            int32_t argc,
                                            const char** str_val,
                                            const int32_t* str_len,
                                            const int32_t* int_val,
                                            void* results);

#ifdef DIAG_DEBUG
uint32_t MHSI_DEBUG_OutParamBagEachEvent(
                                    MHSI_API_EVENT_RESULT *event_results );

MHSI_INT_STATUS MHSI_DEBUG_EventInfo(
                                const MHSI_INT_EVT_CONT_INFO *evt_cont_info,
                                MHSI_INT_STATUS status );

MHSI_INT_STATUS MHSI_DEBUG_InputParamBag(
                                const MHSI_QC_IN_PARAM_INFO *in_param,
                                MHSI_INT_STATUS status );
#else
#define MHSI_DEBUG_OutParamBagEachEvent(event_results)      (0U)

#define MHSI_DEBUG_EventInfo(evt_cont_info, status)         (MHSI_INT_STATUS_OK)

#define MHSI_DEBUG_InputParamBag(in_param, status)          (MHSI_INT_STATUS_OK)
#endif

void MHSI_QC_Event_CleanUpParamBags(const MHSI_API_EVENT_RESULT *event_results);

static void MHSI_QC_GetEvtSchemaRequiredFields(MHSI_API_EVENT_REQUEST_FIELDS request_fields,
                                               MHSI_QC_EVT_SCHEMA_FIELD *required_fields);

static void MHSI_QC_GetContentSchemaRequiredFields(MHSI_API_EVENT_REQUEST_FIELDS request_fields,
                                                   MHSI_QC_CONT_SCHEMA_FIELD *required_fields);

static MHSI_API_STATUS MHSI_QC_GetEventResultsCount(bool extract_last_event,
                            const MHSI_API_INPUT_EVENT_EX *event_criteria,
                            MHSI_API_EVENT_BASIC_INFO *basic_evt_info,
                            uint16_t *result_count);




/******************************************************************************
 *  Function Name : MHSI_API_ComputeMemorySize
 *****************************************************************************/
 /*!
 *  @brief              This interface will provide the information regarding
 *                      memory required to store one result based on the given
 *                      request fields.
 *
 *  @param[in]          request_fields - various request fields particular to
 *                                       an event that a client is interested in.
 *
 *  @param[in]          in_param_bag   - optional input params to specify if
 *                                       memory is to be optimized if client is
 *                                       interested in extracting elements
 *                                       pertaining to specific CountryCode,
 *                                       LangCode,CurrencyCode, i.e., doesn't
 *                                       want all occurrences. if the
 *                                       in_param_bag is specified then MHSI
 *                                       shall try to allocate considering the
 *                                       size for only one occurrence of an
 *                                       element property.
 *                                       Ex: EventName, Parental Rating, etc
 *
 *  @param[in]          num_of_params - the number of params in in_param_bag.
 *                                      Must be 0 if in_param_bag is NULL.
 *
 *  @param[out]         memory_size - size calculated by MHSI based on the
 *                                    request fields, by this client shall know
 *                                    and allocate a chunk of memory per result,
 *                                    if 'n' results are required, client has to
 *                                    allocate 'n' times. Memory chunk shall be
 *                                    used by MHSI to store the results so that
 *                                    client can retreive later.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_API_STATUS_INFO_NOT_FOUND - Information not found.
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_ComputeMemorySize(
                            const MHSI_API_EVENT_REQUEST_FIELDS request_fields,
                            const MHSI_API_IN_PARAM_BAG_PARAMETER *in_param_bag,
                            uint8_t num_of_params,
                            uint32_t *memory_size)

{
    MHSI_API_STATUS        status   = MHSI_API_STATUS_OK;
    MHSI_QC_IN_PARAM_INFO  in_param = {0u};
    MHSI_QC_IN_PARAM_INFO *p_in_param;
    uint32_t               total_size;
    uint16_t               op_param_count;

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_ComputeMemorySize");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        if(g_mhsi_initialized != true)
        {
            MHSI_QC_LOG_ERROR(("MHSI is not Initialized"));
            status = MHSI_API_STATUS_UNINTIALIZED;
            break;
        }

        if (( memory_size == NULL )||
            ( request_fields == 0U ))
        {
            MHSI_QC_LOG_ERROR(("Invalid Parameter"));
            status = MHSI_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if ( in_param_bag != NULL )
        {
            if ( MHSI_INT_STATUS_OK != MHSI_QC_ParseInputParamBag(
                                                &in_param,
                                                (MHSI_API_IN_PARAM_BAG_PARAMETER *)in_param_bag,
                                                num_of_params ) )
            {
                MHSI_QC_LOG_ERROR(("Error in Parsing Param Bag"));
                status = MHSI_API_STATUS_NOT_OK;
                break;
            }

            p_in_param = &in_param;
        }
        else
        {
            p_in_param = NULL;
        }

        total_size = 0U;
        op_param_count = 0U;

        if ( MHSI_INT_STATUS_OK != MHSI_QC_ComputeSingleResultSize(
                                                    p_in_param,
                                                    request_fields,
                                                    &total_size,
                                                    &op_param_count ))
        {
            MHSI_QC_LOG_ERROR(("Error in Size Calculation"));
            status = MHSI_API_STATUS_NOT_OK;
            break;
        }

        total_size += sizeof(MHSI_API_EVENT_RESULT);

        *memory_size = total_size;

        MHSI_QC_LOG_INFO1(("\nActSize:%u ",*memory_size));

    }while(false);

    MHSI_QC_CleanupInputParams(&in_param);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/******************************************************************************
 *  Function Name : MHSI_API_GetEventResultsCount
 *****************************************************************************/
 /*!
 *  @brief              This interface will get the count of events from the database
 *                      based on the given type of request.
 *
 *  @param[in]          event_criteria - various input conditions to
 *                                       request for events
 *  @param[out]         result_count  - output holding the number of events
 *                                      for the respective request type.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_API_STATUS_INFO_NOT_FOUND - Information not found.
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_GetEventResultsCount(
                            const MHSI_API_INPUT_EVENT_EX *event_criteria,
                            uint16_t *result_count)
{
    MHSI_API_STATUS          status;
    MHSI_API_EVENT_BASIC_INFO basic_evt_info;

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_GetEventResultsCount");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_LockApiMutex();

    status = MHSI_QC_GetEventResultsCount(false,event_criteria,&basic_evt_info,result_count);

    MHSI_UnlockApiMutex();

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/******************************************************************************
 *  Function Name : MHSI_API_GetEventInformationEx
 *****************************************************************************/
 /*!
 *  @brief              This interface will fetch the events from the database
 *                      based on the given type of request.
 *
 *  @param[in]          event_criteria - various input conditions to
 *                                       request for events
 *  @param[out]         output_events - output holding the event/s information
 *                                      for the respective request type.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_API_STATUS_INFO_NOT_FOUND - Information not found.
 *                          MHSI_API_STATUS_NOT_ENOUGH_MEMORY - memory_chunk that
 *                                      is intialised is not big enough due to
 *                                      new update to BinXML/Database schema.
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_GetEventInformationEx(
                            const MHSI_API_INPUT_EVENT_EX *event_criteria,
                            MHSI_API_OUTPUT_EVENT_EX *output_events)
{
    MHSI_API_STATUS         status;
    MHSI_INT_STATUS         int_status;
    MHSI_INT_EVENT_CRITERIA int_event_criteria;
    MHSI_QC_IN_PARAM_INFO   in_param = {0u};
    uint32_t                size_of_each_result;
    uint32_t                total_size;
    uint16_t                op_param_count;
    uint32_t                param_bit_info;

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_GetEventInformationEx");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_LockApiMutex();

    status          = MHSI_API_STATUS_OK;
    int_status      = MHSI_INT_STATUS_OK;

    do
    {
        if(g_mhsi_initialized != true)
        {
            MHSI_QC_LOG_ERROR(("MHSI is not Initialized"));
            status = MHSI_API_STATUS_UNINTIALIZED;
            break;
        }

        if ( ( event_criteria == NULL ) ||
             ( output_events == NULL ) ||
             ( event_criteria->memory_chunk == NULL )||
             ( event_criteria->request_fields == 0U ) )
        {
            MHSI_QC_LOG_ERROR(("Invalid Parameter"));
            status = MHSI_API_STATUS_INVALID_PARAMETER;
            break;
        }

        int_event_criteria.event_criteria   = (MHSI_API_INPUT_EVENT_EX *)event_criteria;
        int_event_criteria.output_events    = output_events;
        int_event_criteria.in_param         = &in_param;
        int_event_criteria.extract_events   = true;
        int_event_criteria.extract_last_event = false;

        size_of_each_result                 = 0U;
        op_param_count                      = 0U;
        output_events->num_of_results       = 0U;
        output_events->event_results        = NULL;

        if( MHSI_INT_STATUS_OK != MHSI_QC_ParseInputParamBag( &in_param,
                                            event_criteria->in_param_bag,
                                            event_criteria->num_of_params ))
        {
            MHSI_QC_LOG_ERROR(("Error in Parsing Param Bag"));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        if ( MHSI_INT_STATUS_OK != MHSI_QC_ComputeSingleResultSize( &in_param,
                                        event_criteria->request_fields,
                                        &size_of_each_result,
                                        &op_param_count ))
        {
            MHSI_QC_LOG_ERROR(("Error in Size Calculation"));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        /* Add the event result size to calculate memory */
        total_size = size_of_each_result;

        total_size += sizeof(MHSI_API_EVENT_RESULT);

        /* Calculate for n number of results */
        total_size *= event_criteria->num_of_results;

        if ( total_size > event_criteria->memory_size )
        {
            MHSI_QC_LOG_ERROR(("Memory is not enough Exp:%u Act:%u",
                                            total_size,
                                            event_criteria->memory_size ));
            status = MHSI_API_STATUS_NOT_ENOUGH_MEMORY;
            break;
        }

        param_bit_info = in_param.param_bit_info;

        param_bit_info &= ~( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_I_CURRENCY_ID );
        param_bit_info &= ~( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_S_ISO_CURRENCY_CODE );
        param_bit_info &= ~( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_S_ISO_COUNTRY_CODE );
        param_bit_info &= ~( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_S_ISO_LANGUAGE_CODE );
        param_bit_info &= ~( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_A_SERVICE_FLAGS );
        param_bit_info &= ~( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_A_GENRE );

        if( param_bit_info &
                ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_I_EVENT_ID ))
        {
            int_status = MHSI_QC_ExtractBasedOnTimeEventID(&int_event_criteria);
        }
        else if ( param_bit_info &
                ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_I_GROUP_ID ))
        {
            int_status = MHSI_QC_ExtractBasedOnGroupID(&int_event_criteria);
        }
        else if ( param_bit_info &
                ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_S_EVENT_EVENT_REF))
        {
            int_status = MHSI_QC_ExtractBasedOnEventRef(&int_event_criteria);
        }
        else if ( param_bit_info &
                ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_S_EVENT_CONTENT_REF))
        {
            int_status = MHSI_QC_ExtractBasedOnContentRef(&int_event_criteria);
        }
        else if(( param_bit_info &
                ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_I_SHOW_ID)))
        {
            int_status = MHSI_QC_ExtractBasedOnShowID(&int_event_criteria);
        }
        else if ( param_bit_info &
                (( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_I_START_TIME )|
                ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_A_START_TIME )|
                ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_I_END_TIME)|
                ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_A_END_TIME)))
        {
            int_status = MHSI_QC_ExtractBasedOnTimeEventID(&int_event_criteria);
        }
        else
        {
            /* nop */
        }

        switch ( int_status )
        {
            case MHSI_INT_STATUS_OK:
            case MHSI_INT_STATUS_PARTIAL:
            {
                status = MHSI_API_STATUS_OK;
            }
            break;

            case MHSI_INT_STATUS_INFO_NOT_FOUND:
            {
                status = MHSI_API_STATUS_INFO_NOT_FOUND;
            }
            break;

            default:
            {
                status = MHSI_API_STATUS_NOT_OK;

            }
            break;
        }

    }while(false);

    MHSI_QC_CleanupInputParams(&in_param);

    MHSI_UnlockApiMutex();

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
 *  Function Name : MHSI_QC_PrepEventStmtEx
 ******************************************************************************/
 /*!
 *  @brief          Function to prepare SQL queries related to event db.
 *
 *  @param[in]      slot - pointer to the Event database.
 *
 *  @param[in]      query_type - type of the query.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_PrepEventStmtEx(MHSI_QC_DB_SLOT* slot,
                                        MHSI_QC_QUERY_TYPE_EX query_type)

{
    MHSI_INT_STATUS status;
    SYSTEM_STATUS db_status;
    DBENGINE_API_Stmt **prep_stmt_ex;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_PrepEventStmtEx");
    MHSI_QC_LOG_FN_ENTRY();

    status = MHSI_INT_STATUS_OK;
    db_status = DBENGINE_API_STATUS_ERROR;
    prep_stmt_ex = NULL;

    do
    {
        if((MHSI_QC_GET_DB_PREP_STATE(
                                    slot->prep_state_ex,
                                    query_type)) == false)
        {
            switch (query_type)
            {
                case MHSI_QC_QUERY_TYPE_EX_BY_EHANDLE:
                    prep_stmt_ex = &(slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_by_e_handle);
                    break;
                case MHSI_QC_QUERY_TYPE_EX_BY_EVENTID_TIME:
                    prep_stmt_ex = &(slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_by_event_id);
                    break;
                case MHSI_QC_QUERY_TYPE_EX_BY_TIME_WINDOW:
                    prep_stmt_ex = &(slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_by_time);
                    break;
                case MHSI_QC_QUERY_TYPE_EX_GET_EHANDLE_BY_CHANDLE:
                    prep_stmt_ex = &(slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_e_handle_by_c_handle);
                    break;
                case MHSI_QC_QUERY_TYPE_EX_GET_EHANDLE_BY_EVENT_REF:
                    prep_stmt_ex = &(slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_by_event_ref);
                    break;
                case MHSI_QC_QUERY_TYPE_EX_GET_EHANDLE_BY_CONTENT_REF:
                    prep_stmt_ex = &(slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_by_content_ref);
                    break;
                case MHSI_QC_QUERY_TYPE_EX_GET_CONTENT_INFO_BY_EVENT_REF:
                    prep_stmt_ex = &(slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_content_info_by_evt_ref);
                    break;
                case MHSI_QC_QUERY_TYPE_EX_GET_CONTENT_BINXML_BY_CHANDLE:
                    prep_stmt_ex = &(slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_content_binxml_by_c_handle);
                    break;
                case MHSI_QC_QUERY_TYPE_EX_GET_BASIC_EVENT_BY_E_HANDLE:
                    prep_stmt_ex = &(slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_basic_event_by_e_handle);
                    break;
                default:
                    prep_stmt_ex = NULL;
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
            }

            if ( MHSI_INT_STATUS_OK == status )
            {
                db_status = DBENGINE_API_Prepare(
                                slot->db_handle,
                                g_mhsi_qc_query_ex[query_type].query_string,
                                -1,
                                prep_stmt_ex,
                                NULL);

                if(DBENGINE_API_STATUS_OK != db_status)
                {
                    MHSI_QC_LOG_ERROR(("status = %d error message = %s",
                                       db_status,
                                       MHSI_QC_DBErrorMsg(slot->db_handle)));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                MHSI_QC_SET_DB_PREP_STATE(
                                        slot->prep_state_ex,
                                        query_type);
            }
        }

    }while(false);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_FinaliseEventStmtEx
 ******************************************************************************/
 /*!
 *  @brief          Function to finalise SQL queries related to event db.
 *
 *  @param[in]      slot - pointer to the Event database.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_FinaliseEventStmtEx(MHSI_QC_DB_SLOT* slot)

{
    MHSI_INT_STATUS status;
    SYSTEM_STATUS db_status;
    DBENGINE_API_Stmt *finalize_stmt_ex;
    MHSI_QC_QUERY_TYPE_EX query_type;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_FinaliseEventStmtEx");
    MHSI_QC_LOG_FN_ENTRY();

    status = MHSI_INT_STATUS_OK;
    db_status = DBENGINE_API_STATUS_ERROR;
    finalize_stmt_ex = NULL;

    do
    {
        for (query_type = MHSI_QC_QUERY_TYPE_EX_UNDEF;
             query_type < MHSI_QC_QUERY_TYPE_EX_LASTVALUE;
             query_type++)
        {
            if((MHSI_QC_GET_DB_PREP_STATE(
                                    slot->prep_state_ex,
                                    query_type)) == true)
            {
                switch (query_type)
                {
                    case MHSI_QC_QUERY_TYPE_EX_BY_EHANDLE:
                        finalize_stmt_ex = (slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_by_e_handle);
                        break;
                    case MHSI_QC_QUERY_TYPE_EX_BY_EVENTID_TIME:
                        finalize_stmt_ex = (slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_by_event_id);
                        break;
                    case MHSI_QC_QUERY_TYPE_EX_BY_TIME_WINDOW:
                        finalize_stmt_ex = (slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_by_time);
                        break;
                    case MHSI_QC_QUERY_TYPE_EX_GET_EHANDLE_BY_CHANDLE:
                        finalize_stmt_ex = (slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_e_handle_by_c_handle);
                        break;
                    case MHSI_QC_QUERY_TYPE_EX_GET_EHANDLE_BY_EVENT_REF:
                        finalize_stmt_ex = (slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_by_event_ref);
                        break;
                    case MHSI_QC_QUERY_TYPE_EX_GET_EHANDLE_BY_CONTENT_REF:
                        finalize_stmt_ex = (slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_by_content_ref);
                        break;
                    case MHSI_QC_QUERY_TYPE_EX_GET_CONTENT_INFO_BY_EVENT_REF:
                        finalize_stmt_ex = (slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_content_info_by_evt_ref);
                        break;
                    case MHSI_QC_QUERY_TYPE_EX_GET_CONTENT_BINXML_BY_CHANDLE:
                        finalize_stmt_ex = (slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_content_binxml_by_c_handle);
                        break;
                    case MHSI_QC_QUERY_TYPE_EX_GET_BASIC_EVENT_BY_E_HANDLE:
                        finalize_stmt_ex = (slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_basic_event_by_e_handle);
                        break;
                    default:
                        finalize_stmt_ex = NULL;
                        MHSI_QC_LOG_ERROR(("Invalid QueryType"));
                        break;
                }

                db_status = DBENGINE_API_Finalize(finalize_stmt_ex);
                if(DBENGINE_API_STATUS_OK != db_status)
                {
                    MHSI_QC_LOG_ERROR(("status = %d error message = %s",
                                       db_status,
                                       MHSI_QC_DBErrorMsg(slot->db_handle)));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                MHSI_QC_RESET_DB_PREP_STATE(
                                        slot->prep_state_ex,
                                        query_type);
            }
        }
    }while(false);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
* Function Name: MHSI_QC_Content_GetDescriptionIndexByPrefLang
*******************************************************************************/
/*!
* @brief Find the description that matches the language, from the various
*        descriptions available
*
* @param[in] descriptions           The array of descriptions
* @param[in] num_desc               Number of descriotions in the array
* @param[out] matching_desc_indx    The matching desxription index
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static void MHSI_QC_Content_GetDescriptionIndexByPrefLang(
                                                const MHSI_QC_CONTENT_DESCRIPTION_TYPE *descriptions,
                                                int32_t num_desc,
                                                int32_t *matching_desc_indx)
{
    char     *pref_lang_ptr = NULL;
    char     preferred_language[MHSI_API_ISO_LANGUAGE_CODE_NUMBER_CHARS] = {0};

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_Content_GetDescriptionIndexByPrefLang");
    MHSI_LOG_FN_ENTRY();

    MHSI_CC_IFToQC_GetCurrentPrefLanguage(preferred_language);

    pref_lang_ptr = preferred_language;

    while(pref_lang_ptr[0] != 0)
    {
        for(*matching_desc_indx = 0; *matching_desc_indx < num_desc; (*matching_desc_indx)++)
        {
             if(0 == memcmp(pref_lang_ptr,
                           descriptions[(*matching_desc_indx)].lang,
                           sizeof(descriptions[(*matching_desc_indx)].lang)))
            {
                MHSI_QC_LOG_INFO1(("Matching lang code = %c%c%c, at indx %d",
                                   pref_lang_ptr[0],
                                   pref_lang_ptr[1],
                                   pref_lang_ptr[2],
                                   (*matching_desc_indx)));
                break;
            }
        }

        if((*matching_desc_indx) != num_desc)
        {
            break;
        }
        else
        {
            pref_lang_ptr += MHSI_API_ISO_LANG_CODE_LENGTH;
        }
    }

    if((*matching_desc_indx) == num_desc)
    {
        *matching_desc_indx = -1;
        MHSI_QC_LOG_INFO1(("Not found matching lang code = %s",preferred_language));
    }

    MHSI_QC_LOG_FN_EXIT(0);
    return;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_EvtByDateTimeCallback
 ******************************************************************************/
 /*!
 *  @brief          This function is the SQL callback invoked on executing
 *                  the query f_mhsi_qc_query_by_date_time.
 *
 *
 *  @param[in]      pArg - parameter passed to the callback at the onset of
 *                         execution of the SQL statement.
 *  @param[in]      argc - is the number of columns retrieved per record.
 *  @param[in]      str_val - an array of character pointers to string values
 *                            retrieved from the record.
 *  @param[in]      str_len - an array of integer pointers to lengths of the
 *                            string values in str_val.
 *  @param[in]      int_val - an array of integer pointers to integral values
 *                            retrieved from the record.
 *  @param[out]     results - a count of the number of records retrieved.
 *
 *
 *  @return         Returns status '0' as sought by SQLite.
 *
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_RetrieveRequisiteEventInfoCB(
                                            void* p_arg,
                                            int32_t argc,
                                            const char** str_val,
                                            const int32_t* str_len,
                                            const int32_t* int_val,
                                            void* result)
{
    MHSI_INT_STATUS  status;
    MHSI_INT_STATUS  *cb_status;
    MHSI_INT_EVT_CONT_INFO *evt_cont_info;
    MHSI_INT_EVT_CONT_QUERY_INFO *evt_cont_query_info;
    uint32_t mem_offset;
    char *evt_dump;
    void *alloc_mem;
    uint32_t start_date_time;
    uint32_t e_handle;
    uint32_t duration;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_RetrieveRequisiteEventInfoCB");
    MHSI_QC_LOG_FN_ENTRY();

    /*
        "SELECT "
        "E.e_handle,            - element 0
        "E.event_id,            - element 1
        "E.duration,            - element 2
        "E.genre_rating,        - element 3
        "E.flags,               - element 4
        "E.event_ref,             - element 5
        "E.binxml_fragment,     - element 6
        "C.content_ref,            - element 7
        "C.binxml_fragment      - element 8
        "FROM Event AS E, Content AS C "
        "WHERE E.e_handle=:A AND E.c_handle=C.c_handle;";

    */

    status          = MHSI_INT_STATUS_OK;
    evt_cont_query_info = (MHSI_INT_EVT_CONT_QUERY_INFO *)p_arg;
    str_val         = str_val;
    argc            = argc;
    cb_status       = result;
    mem_offset      = 0U;

    e_handle =(uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_0];
    duration =(uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_2];

    MHSI_QC_COMPUTE_START_TIME(
                    start_date_time,
                    e_handle,
                    evt_cont_query_info->seg_start_time,
                    duration)

    MHSI_QC_LOG_INFO1(("(*event_info_param) ->seg_start_time %u,start_date_time %u, start_date_time+duration %u,(*event_info_param)->seg_end_time) %u ",
                    evt_cont_query_info->seg_start_time,
                    start_date_time,
                    start_date_time+duration,
                    evt_cont_query_info->seg_end_time));

    if(((evt_cont_query_info->seg_start_time > start_date_time)&&(!evt_cont_query_info->inclusive_start_time))||
         (((start_date_time+duration) > evt_cont_query_info->seg_end_time)&&(!evt_cont_query_info->inclusive_end_time)))
    {
        MHSI_QC_LOG_INFO1(("flag is false so this result should not be included"));
        *cb_status = (MHSI_INT_STATUS)MHSI_INT_STATUS_OK;
    }
    else
    {

        alloc_mem = (char *)MHSI_QC_MALLOC(
                                sizeof(MHSI_INT_EVT_CONT_INFO)
                                +(uint32_t)str_len[MHSI_QC_RESULT_ELEMENT_5]
                                +(uint32_t)str_len[MHSI_QC_RESULT_ELEMENT_6]
                                +(uint32_t)str_len[MHSI_QC_RESULT_ELEMENT_7]
                                +(uint32_t)str_len[MHSI_QC_RESULT_ELEMENT_8]);

        evt_dump = alloc_mem;
        if( evt_dump == NULL )
        {
            status = MHSI_INT_STATUS_NOT_OK;
            *cb_status = (MHSI_INT_STATUS)MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE;
            evt_cont_info = NULL;
        }
        else
        {
           *cb_status = (MHSI_INT_STATUS)MHSI_INT_STATUS_OK;

            evt_cont_info = (MHSI_INT_EVT_CONT_INFO *)alloc_mem;

            /* ========Storing Event ID======== */
            evt_cont_info->event_id =(uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_1];

            /* ========Storing Duration======== */
            evt_cont_info->duration =(uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_2];

            /* ========Storing Genre Rating======== */
            evt_cont_info->genre_rating =(uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_3];

            /* ========Storing Flag======== */
            evt_cont_info->flags =(uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_4];

            mem_offset += sizeof(MHSI_INT_EVT_CONT_INFO);

            /* ========Storing EVENT REF======== */
            evt_cont_info->event_ref = (evt_dump + mem_offset);

            evt_cont_info->event_ref_len = (uint16_t)str_len[MHSI_QC_RESULT_ELEMENT_5];

            if ( evt_cont_info->event_ref_len != 0U )
            {
                memcpy(evt_cont_info->event_ref,
                       str_val[MHSI_QC_RESULT_ELEMENT_5],
                       (size_t)evt_cont_info->event_ref_len);
            }
            else
            {
                evt_cont_info->event_ref = NULL;
            }

            /* Move the pointer to next location */
            mem_offset += evt_cont_info->event_ref_len;

            /* ========Storing Event BinXML Fragment======== */
            evt_cont_info->ent_binxml_frag = (evt_dump + mem_offset);

            evt_cont_info->ent_binxml_frag_len = (uint16_t)str_len[MHSI_QC_RESULT_ELEMENT_6];

            if ( evt_cont_info->ent_binxml_frag_len != 0U )
            {
                memcpy(evt_cont_info->ent_binxml_frag,
                       str_val[MHSI_QC_RESULT_ELEMENT_6],
                       (size_t)evt_cont_info->ent_binxml_frag_len);
            }
            else
            {
                evt_cont_info->ent_binxml_frag = NULL;
            }

            /* Move the pointer to next location */
            mem_offset += evt_cont_info->ent_binxml_frag_len;

            /* ========Storing CONTENT REF======== */
            evt_cont_info->content_ref = (evt_dump + mem_offset);

            evt_cont_info->content_ref_len = (uint16_t)str_len[MHSI_QC_RESULT_ELEMENT_7];

            if ( evt_cont_info->content_ref_len != 0U )
            {
                memcpy(evt_cont_info->content_ref,
                       str_val[MHSI_QC_RESULT_ELEMENT_7],
                       (size_t)evt_cont_info->content_ref_len);
            }
            else
            {
                evt_cont_info->content_ref = NULL;
            }

            /* Move the pointer to next location */
            mem_offset += evt_cont_info->content_ref_len;

            /* ========Storing Event BinXML Fragment======== */
            evt_cont_info->cnt_binxml_frag = (evt_dump + mem_offset);

            evt_cont_info->cnt_binxml_frag_len = (uint16_t)str_len[MHSI_QC_RESULT_ELEMENT_8];

            if ( evt_cont_info->cnt_binxml_frag_len != 0U )
            {
                memcpy(evt_cont_info->cnt_binxml_frag,
                       str_val[MHSI_QC_RESULT_ELEMENT_8],
                       (size_t)evt_cont_info->cnt_binxml_frag_len);
            }
            else
            {
                evt_cont_info->cnt_binxml_frag = NULL;
            }

            /* ========Storing content handle ======== */
            evt_cont_info->c_handle =(uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_9];

            MHSI_QC_LOG_INFO1(("\nStatus: %X",MHSI_DEBUG_EventInfo(evt_cont_info,status)));
        }

        evt_cont_query_info->evt_cont_info = evt_cont_info;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
* Function Name : MHSI_QC_RetrieveRequisiteEventInfo
*******************************************************************************/
/*!
*  @brief              This function tries to retrieve the event related
*                      information based on the request_fields specified in
*                      MHSI_API_INPUT_EVENT_EX, the output information shall be
*                      written into memory_chunk (i.e., memory allocated by
*                      the caller)
*
*  @param[in]          request - input condition to retrieve the event.
*
*  @param[in]          event_criteria - input param_bag with various request
*                                       fields.
*
*  @param[in]          result_offset  - An offset into the output memory, into which
*                                   the event data is populated ( offset is not in bytes
*                                   but in number of result populated so far)
*
*  @param[in]          evt_db_state - state of db is defined by caller.
*
*  @param[in]          allocated_evt_slot - slot allocated by caller.
*
*  @return             Returns the status of the request as MHSI_INT_STATUS.
*                      possible values are
*                      MHSI_INT_STATUS_OK - Request executed successfully.
*                      MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
*                      MHSI_INT_STATUS_INFO_NOT_FOUND - Information not found.
*
*******************************************************************************/
MHSI_INT_STATUS MHSI_QC_RetrieveRequisiteEventInfo(
                            const MHSI_QC_COMPLETE_EVENT_REQUEST *request,
                            const MHSI_API_INPUT_EVENT_EX *event_criteria,
                            uint32_t result_offset,
                            RETRIEVE_EVENT_DB_STATE evt_db_state,
                            MHSI_QC_DB_SLOT* allocated_evt_slot )
{
    MHSI_QC_DB_SLOT*                  evt_slot;
    MHSI_QC_SLOT_CRITERION            slot_criteria;
    MHSI_INT_EVT_CONT_QUERY_INFO      evt_cont_query_info;
    SYSTEM_STATUS                     db_status;
    MHSI_INT_STATUS                   status;
    MHSI_INT_STATUS                   cb_status;
    MHSI_API_OUT_PARAM_BAG_PARAMETER *output_param_bag;
    MHSI_API_OUT_PARAM_BAG_PARAMETER *result_param_bag;
    uint8_t                          *mem_index;
    MHSI_QC_BINXML_PARAM              binxml_param;
    MHSI_API_EVENT_RESULT            *event_results = NULL;
    MHSI_QC_CONTENT_SCHEMA_FIELDS     content_fields;
    MHSI_QC_EVENT_SCHEMA_FIELDS       event_fields;
    uint32_t                          size_of_each_result;
    uint32_t                          total_size;
    uint32_t                          param_count;
    int32_t                           loop_index;
    uint16_t                          op_param_count;
    MHSI_QC_IN_PARAM_INFO             in_param = {0u};
    bool                              mutex_locked;
    MHSI_CFG_MAX_OCCURRENCE_INFO      max_occ_info;
    uint8_t                           adult_flag;
    MHSI_QC_SEARCH_RELATIVE_DATA     *rel_search_session = NULL;
    uint8_t                           num_of_alternatives = 0U;
    bool                              alternative_match_found = false;
    int32_t                           matching_desc_indx = -1;
    uint32_t                          serv_hdl = 0U;
    MHSI_API_SERVICE_REF              service_ref = {0};
    uint16_t                          service_key = 0u;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_RetrieveRequisiteEventInfo");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_QC_LOG_INFO1(("Offset=%u EHand:%u SegStart:%u SegEnd:%u",
                                                        result_offset,
                                                        request->e_handle,
                                                        request->seg_start_time,
                                                        request->seg_end_time));


    MHSI_CFG_RetrieveOccurrenceInfo(&max_occ_info);

    db_status       = DBENGINE_API_STATUS_ERROR;
    status          = MHSI_INT_STATUS_NOT_OK;
    evt_slot        = NULL;
    mutex_locked    = (bool)false;
    op_param_count  = 0U;
    evt_cont_query_info.evt_cont_info = NULL;
    evt_cont_query_info.seg_end_time = request->seg_end_time;
    evt_cont_query_info.seg_start_time = request->seg_start_time;
    cb_status       = MHSI_INT_STATUS_INFO_NOT_FOUND;
    content_fields.media_list = NULL;

    do
    {
        /* first check if event belongs to the available services */
        serv_hdl = ((request->e_handle & (uint32_t)SERVICE_HDL_INDEX_MASK)>>SERVICE_HDL_INDEX_SHIFT);

        if (true == MHSI_CFG_UsingServiceKeyReference())
        {
            status = MHSI_QC_GetServiceKeyByHdl(serv_hdl, &service_key);
            MHSI_QC_LOG_INFO2(("Retrieved service key from handle: svc_key %u",
                               service_key));
        }
        else
        {
            status = MHSI_QC_GetServiceRefByHdl(serv_hdl, &service_ref);
            MHSI_QC_LOG_INFO2(("Retrieved service reference from handle: svc_id %u : td_id %u : nw_id %u ",
                               service_ref.service_id,
                               service_ref.ts_id,
                               service_ref.network_id));
        }

        if (status != MHSI_INT_STATUS_OK)
        {
            MHSI_QC_LOG_INFO1(("Service Info not found for e_handle %d",request->e_handle));
            status = MHSI_INT_STATUS_INFO_NOT_FOUND;
            break;
        }

        if ( MHSI_INT_STATUS_OK != MHSI_QC_ParseInputParamBag( &in_param,
                                            event_criteria->in_param_bag,
                                            event_criteria->num_of_params ) )
        {
            MHSI_QC_LOG_ERROR(("Error in Parsing Param Bag"));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }
        MHSI_QC_LOG_INFO1(("in_param.inclusive_start_time %d, in_param.inclusive_end_time %d",
                             in_param.inclusive_start_time,
                             in_param.inclusive_end_time));

        evt_cont_query_info.inclusive_start_time = in_param.inclusive_start_time;
        evt_cont_query_info.inclusive_end_time = in_param.inclusive_end_time;

        if ( MHSI_INT_STATUS_OK != MHSI_QC_ComputeSingleResultSize( &in_param,
                                        event_criteria->request_fields,
                                        &size_of_each_result,
                                        &op_param_count ))
        {
            MHSI_QC_LOG_ERROR(("Error in Size Calculation"));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        if ( evt_db_state == RETRIEVE_EVENT_DB_FETCH_STATE )
        {
            slot_criteria.scour_crit        = MHSI_QC_SCOUR_CRITERION_DATE_TIME;
            slot_criteria.db_crit.date_time = request->seg_start_time;
            slot_criteria.lang_crit = MHSI_QC_LANG_CRITERION_PREF_LANG;

            if(MHSI_INT_STATUS_OK != MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_EVENT,
                                                        &evt_slot,
                                                        &slot_criteria,
                                                        NULL))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_FetchDB failed."));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
        }
        else if ((( evt_db_state == RETRIEVE_EVENT_DB_LOCK_STATE ) ||
                  ( evt_db_state == RETRIEVE_EVENT_DB_READ_STATE ) ) &&
                  ( allocated_evt_slot != NULL ))
        {
            evt_slot = allocated_evt_slot;
        }
        else
        {
            status = MHSI_INT_STATUS_NOT_OK;
            MHSI_QC_LOG_ERROR(("Invalid Slot"));
            break;
        }

        if ( ( evt_db_state == RETRIEVE_EVENT_DB_FETCH_STATE )||
             ( evt_db_state == RETRIEVE_EVENT_DB_LOCK_STATE ))
        {
            status = MHSI_QC_LockDBMutex(
                                    &(evt_slot->db_mutex));
            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
                break;
            }
            else
            {
                mutex_locked = (bool)true;
            }
        }
        else if ( evt_db_state != RETRIEVE_EVENT_DB_READ_STATE )
        {
            status = MHSI_INT_STATUS_NOT_OK;
            MHSI_QC_LOG_ERROR(("Invalid request"));
            break;
        }
        else
        {
            /* nop */
        }

        if(MHSI_INT_STATUS_OK != MHSI_QC_PrepEventStmtEx(
                                        evt_slot,
                                        MHSI_QC_QUERY_TYPE_EX_BY_EHANDLE))
        {
            MHSI_QC_LOG_ERROR(("Query Preparation failed."));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        db_status = DBENGINE_API_BindInt(
                       evt_slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_by_e_handle,
                       (int)MHSI_QC_BIND_ELEMENT_1,
                       (int)request->e_handle);

        if(DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_BIND_ELEMENT_1 failed."
                               "status: %d\n err_msg:%s",
                               db_status,
                               MHSI_QC_DBErrorMsg(evt_slot->db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        status = MHSI_QC_DB_ExecPrepStmt(
                    evt_slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_by_e_handle,
                    &evt_cont_query_info,
                    &cb_status,
                    (MHSI_QC_DB_PrepStmtCallBack)
                     MHSI_QC_RetrieveRequisiteEventInfoCB);
        if ( status != MHSI_INT_STATUS_OK )
        {
            MHSI_QC_LOG_ERROR(("Error in Event Fetching"));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }
        else if ( cb_status == MHSI_INT_STATUS_INFO_NOT_FOUND  )
        {
            MHSI_QC_LOG_ERROR(("Event Not Found"));
            status = MHSI_INT_STATUS_INFO_NOT_FOUND;
            break;
        }
        else if ( cb_status == MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE )
        {
            MHSI_QC_LOG_ERROR(("No Memory to Proceed"));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }
        else if ( cb_status != MHSI_INT_STATUS_OK )
        {
            MHSI_QC_LOG_ERROR(("Internal Error Occurred"));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }
        else if ( evt_cont_query_info.evt_cont_info == NULL )
        {
            MHSI_QC_LOG_ERROR(("No Data available"));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }
        else
        {
            /* nop */
        }

        if ( ( evt_db_state == RETRIEVE_EVENT_DB_FETCH_STATE )||
             ( evt_db_state == RETRIEVE_EVENT_DB_LOCK_STATE ))
        {
            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                &(evt_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            else
            {
                mutex_locked = (bool)false;
            }
        }

        if ( evt_db_state == RETRIEVE_EVENT_DB_FETCH_STATE )
        {
            if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(
                                                MHSI_INT_FILE_TYPE_EVENT,
                                                evt_slot))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            else
            {
                evt_slot = NULL;
            }
        }


        memset(
            &(content_fields),
            0xFF,
            sizeof(MHSI_QC_CONTENT_SCHEMA_FIELDS));

        memset(
            &(event_fields),
            0xFF,
            sizeof(MHSI_QC_EVENT_SCHEMA_FIELDS));

        event_fields.nasp[0] = NULL_TERMINATOR;
        event_fields.ippv_code[0] = NULL_TERMINATOR;
        content_fields.media_list = NULL;

        MHSI_QC_GetEvtSchemaRequiredFields(event_criteria->request_fields,
                                           &(event_fields.required_fields));
        if(event_fields.required_fields)
        {
            binxml_param.schema_type = MHSI_QC_XML_SCHEMA_TYPE_EVENT;
            binxml_param.tag = NULL;
            binxml_param.binxml_output.evt_schema_output = &event_fields;

            if(evt_cont_query_info.evt_cont_info->ent_binxml_frag)
            {
                status = MHSI_QC_DecodeBinXML(
                                            evt_cont_query_info.evt_cont_info->ent_binxml_frag,
                                            &binxml_param);

                if(MHSI_INT_STATUS_OK != status)
                {
                    MHSI_QC_LOG_ERROR(("Decoding of Event BinXML failed."));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
            }
        }

        MHSI_QC_GetContentSchemaRequiredFields(event_criteria->request_fields,
                                               &(content_fields.required_fields));
        if(content_fields.required_fields)
        {
            status = MHSI_QC_BinXMLDecodeResourceManagement(MHSI_QC_XML_SCHEMA_TYPE_CONTENT,
                                                            (void *)&content_fields,
                                                            true);

            if (MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("Resource allocation failed for Content BinXML decoding."));
                break;
            }

            binxml_param.schema_type    = MHSI_QC_XML_SCHEMA_TYPE_CONTENT;
            binxml_param.tag            = NULL;
            binxml_param.binxml_output.content_schema_output = &content_fields;

            if(evt_cont_query_info.evt_cont_info->cnt_binxml_frag)
            {
                status = MHSI_QC_DecodeBinXML(
                                            evt_cont_query_info.evt_cont_info->cnt_binxml_frag,
                                            &binxml_param);

                if(MHSI_INT_STATUS_OK != status)
                {
                    MHSI_QC_LOG_ERROR(("Decoding of Content BinXML failed."));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
            }
        }

        total_size  = 0U;
        param_count = 0U;

        event_results =(MHSI_API_EVENT_RESULT *)event_criteria->memory_chunk
                        + result_offset;

        mem_index = (uint8_t *)event_criteria->memory_chunk
                    +(event_criteria->num_of_results * sizeof(MHSI_API_EVENT_RESULT))
                    +(result_offset*size_of_each_result);

        MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_OUT_PARAM_BAG_PARAMETER*,result_param_bag);
        total_size += ( sizeof(MHSI_API_OUT_PARAM_BAG_PARAMETER) * (uint32_t)op_param_count );

        event_results->result_param_bag = result_param_bag;
        event_results->num_of_result_params = 0U;

        /* ===== Basic Information ==== */
        if ( event_criteria->request_fields & MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO )
        {
            MHSI_API_OUT_PARAM_EVENT_BASIC_INFO *op_basic_info;
            uint32_t seg_start_time;
            uint32_t    duration;

            output_param_bag = (result_param_bag+param_count);
            ++param_count;

            output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_EVENT_BASIC_INFO;
            output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
            output_param_bag->element.aggr_data.pdata = NULL;
            output_param_bag->element.aggr_data.data_len = 0U;

            MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_OUT_PARAM_EVENT_BASIC_INFO*,op_basic_info);
            total_size += sizeof(MHSI_API_OUT_PARAM_EVENT_BASIC_INFO);

            op_basic_info->duration = evt_cont_query_info.evt_cont_info->duration;
            op_basic_info->event_id = (uint16_t)evt_cont_query_info.evt_cont_info->event_id;
            op_basic_info->flags    = evt_cont_query_info.evt_cont_info->flags;
            seg_start_time          = request->seg_start_time;
            duration                = evt_cont_query_info.evt_cont_info->duration;

            MHSI_QC_COMPUTE_START_TIME(
                                op_basic_info->start_date_time,
                                request->e_handle,
                                seg_start_time,
                                duration)

            op_basic_info->sub_genre    = (uint8_t)((uint8_t)( evt_cont_query_info.evt_cont_info->genre_rating >> 8U ) & 0x0FU);
            op_basic_info->genre        = (uint8_t)((uint8_t)( evt_cont_query_info.evt_cont_info->genre_rating >> 12U ) & 0x0FU);

            if (true == MHSI_CFG_UsingServiceKeyReference())
            {
                MHSI_QC_LOG_INFO2(("Setting output information for service: service_key %u", service_key));
                op_basic_info->skey = service_key;
            }
            else
            {
                MHSI_QC_LOG_INFO2(("Setting output information for service: svc_id %u : td_id %u : nw_id %u",
                                   service_ref.service_id,
                                   service_ref.ts_id,
                                   service_ref.network_id));
                memcpy(&(op_basic_info->sref), &service_ref, sizeof(MHSI_API_SERVICE_REF));
            }

            output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_EVENT_BASIC_INFO;
            output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
            output_param_bag->element.aggr_data.pdata = (void *)op_basic_info;
            output_param_bag->element.aggr_data.data_len = sizeof(MHSI_API_OUT_PARAM_EVENT_BASIC_INFO);
        }


        if ( ( event_criteria->request_fields & MHSI_API_EVENT_REQUEST_FIELDS_EVENT_TITLE ) ||
            ( event_criteria->request_fields & MHSI_API_EVENT_REQUEST_FIELDS_EVENT_SYNOPSIS ) )
        {
            int32_t gs_handle[2];

            if(MHSI_QC_GetStringHandle( request->seg_start_time,
                                        request->e_handle,
                                        gs_handle )!= MHSI_INT_STATUS_OK )
            {
                MHSI_QC_LOG_INFO1(("String handles were not found for e_handle %d, ",request->e_handle));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            else
            {
                /* ===== Event Title Information ==== */
                if ( event_criteria->request_fields & MHSI_API_EVENT_REQUEST_FIELDS_EVENT_TITLE )
                {
                    SYSTEMSTRING_Handle system_string = SYSTEMSTRING_NULL_HANDLE;
                    uint16_t str_len;

                    output_param_bag = (result_param_bag+param_count);
                    ++param_count;

                    output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_EVENT_TITLE;
                    output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;

                    /* max_occ_info.max_title_occurrence - to be used in case different
                       language download simultaneously support by MHSI along with this
                       we have to check for MHSI_API_IN_PARAM_TYPE_S_ISO_LANGUAGE_CODE */

                    if (MHSI_INVALID_GS_HANDLE != gs_handle[0])
                    {
                        if(MHSI_QC_GetString( MHSI_QC_STRING_TYPE_EVENT_NAME,
                                        gs_handle[0],
                                        NULL,
                                        &system_string,
                                        &str_len) != MHSI_INT_STATUS_OK )
                        {
                            MHSI_QC_LOG_WARN(("Event Name not found for e_handle %d", request->e_handle));
                            status = MHSI_INT_STATUS_INFO_NOT_FOUND;

                        }
                        else if(SYSTEMSTRING_NULL_HANDLE != system_string)
                        {
                            output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                            output_param_bag->element.string_data.string_type = MHSI_API_STRING_TYPE_SYSTEMSTRING;
                            output_param_bag->element.string_data.string_element.system_string = system_string;
                        }
                        else
                        {
                            MHSI_QC_LOG_WARN(("Invalid SYSTEMSTRING handle"));
                            status = MHSI_INT_STATUS_INFO_NOT_FOUND;
                        }
                    }
                    else
                    {
                        MHSI_QC_LOG_WARN(("Invalid event title gs_handle for e_handle: %u",request->e_handle));
                    }
                }

                /* ===== Synopsis Information ==== */
                if ( event_criteria->request_fields & MHSI_API_EVENT_REQUEST_FIELDS_EVENT_SYNOPSIS )
                {
                    SYSTEMSTRING_Handle system_string = SYSTEMSTRING_NULL_HANDLE;
                    uint16_t str_len;

                    output_param_bag = (result_param_bag+param_count);
                    ++param_count;

                    output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_EVENT_SYNOPSIS;
                    output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;

                     /*
                     * max_occ_info.max_synopsis_occurrence - to be used in case different
                     * language download simultaneously support by MHSI along with this
                     * we have to check for MHSI_API_IN_PARAM_TYPE_S_ISO_LANGUAGE_CODE
                     */

                    if (MHSI_INVALID_GS_HANDLE != gs_handle[1])
                    {
                        if(MHSI_QC_GetString( MHSI_QC_STRING_TYPE_EVENT_SYNOPSIS,
                                        gs_handle[1],
                                        NULL,
                                        &system_string,
                                        &str_len) != MHSI_INT_STATUS_OK )
                        {
                            MHSI_QC_LOG_WARN(("Event Synopsis not found for e_handle %d",request->e_handle));
                            status = MHSI_INT_STATUS_INFO_NOT_FOUND;
                        }
                        else if(SYSTEMSTRING_NULL_HANDLE != system_string)
                        {
                            output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                            output_param_bag->element.string_data.string_type = MHSI_API_STRING_TYPE_SYSTEMSTRING;
                            output_param_bag->element.string_data.string_element.system_string = system_string;
                        }
                        else
                        {
                            MHSI_QC_LOG_WARN(("Invalid SYSTEMSTRING handle for synopsis"));
                            status = MHSI_INT_STATUS_INFO_NOT_FOUND;
                        }
                    }
                    else
                    {
                        MHSI_QC_LOG_INFO1(("Invalid synopsis gs_handle for e_handle: %u",request->e_handle));
                    }
                }
            }

            if((MHSI_INT_STATUS_OK != status) &&
               (0 == (event_criteria->request_fields & MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO)))
            {
                MHSI_QC_LOG_ERROR(("Requested string data not found"));
                break;
            }
            else
            {
                /* Basic event info is available but string data is not.
                 * This is not an error condition.
                 * Just that the user won't be able to see event name/synopsis.
                 */
                status = MHSI_INT_STATUS_OK;
            }
        }

        /* ===== EVENT REF Information ==== */
        if ( event_criteria->request_fields & MHSI_API_EVENT_REQUEST_FIELDS_EVENT_REF )
        {
            MHSI_API_OUT_PARAM_EVENT_REF *op_event_ref;

            output_param_bag = (result_param_bag+param_count);
            ++param_count;

            output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_EVENT_REF;
            output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
            output_param_bag->element.aggr_data.pdata = NULL;
            output_param_bag->element.aggr_data.data_len = 0U;

            if( evt_cont_query_info.evt_cont_info->event_ref != NULL )
            {
                if ( evt_cont_query_info.evt_cont_info->event_ref_len > MHSI_API_MAX_CONT_BLOB_LENGTH )
                {
                    MHSI_QC_LOG_WARN(("EVENT REF Blob Size is bigger Exp:%u Act:%u",
                                                                MHSI_API_MAX_CONT_BLOB_LENGTH,
                                                                evt_cont_query_info.evt_cont_info->event_ref_len));
                }
                else
                {
                    MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_OUT_PARAM_EVENT_REF*,op_event_ref);
                    total_size += sizeof(MHSI_API_OUT_PARAM_EVENT_REF);

                    op_event_ref->event_ref_length = evt_cont_query_info.evt_cont_info->event_ref_len;



                    memcpy(op_event_ref->event_ref,
                            (const void *)evt_cont_query_info.evt_cont_info->event_ref,
                            (size_t)op_event_ref->event_ref_length);

                    output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_EVENT_REF;
                    output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                    output_param_bag->element.aggr_data.pdata = (void *)op_event_ref;
                    output_param_bag->element.aggr_data.data_len = sizeof(MHSI_API_OUT_PARAM_EVENT_REF);
                }
            }
        }

        /* ===== CONTENT REF Information ==== */
        if ( event_criteria->request_fields & MHSI_API_EVENT_REQUEST_FIELDS_CONTENT_REF )
        {
            MHSI_API_OUT_PARAM_CONTENT_REF *op_content_ref;

            output_param_bag = (result_param_bag+param_count);
            ++param_count;

            output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_CONTENT_REF;
            output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
            output_param_bag->element.aggr_data.pdata = NULL;
            output_param_bag->element.aggr_data.data_len = 0U;

            if ( evt_cont_query_info.evt_cont_info->content_ref != NULL )
            {
                if ( evt_cont_query_info.evt_cont_info->content_ref_len > MHSI_API_MAX_CONT_BLOB_LENGTH )
                {
                    MHSI_QC_LOG_WARN(("content REF Blob Size is bigger Exp:%u Act:%u",
                                                                MHSI_API_MAX_CONT_BLOB_LENGTH,
                                                                evt_cont_query_info.evt_cont_info->content_ref_len));
                }
                else
                {
                    MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_OUT_PARAM_CONTENT_REF*,op_content_ref);
                    total_size += sizeof(MHSI_API_OUT_PARAM_CONTENT_REF);

                    op_content_ref->content_ref_length = evt_cont_query_info.evt_cont_info->content_ref_len;


                    memcpy(op_content_ref->content_ref,
                            (const void *)evt_cont_query_info.evt_cont_info->content_ref,
                            (size_t)op_content_ref->content_ref_length);

                    output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_CONTENT_REF;
                    output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                    output_param_bag->element.aggr_data.pdata = (void *)op_content_ref;
                    output_param_bag->element.aggr_data.data_len = sizeof(MHSI_API_OUT_PARAM_CONTENT_REF);
                }
            }
        }

        /* ===== Parental Rating Information ==== */
        if (  event_criteria->request_fields & MHSI_API_EVENT_REQUEST_FIELDS_PARENTAL_RATING )
        {
            MHSI_API_OUT_PARAM_PARENTAL_RATING *op_parental_rating;
            MHSI_API_PARENTAL_RATING  *par_rating;
            uint8_t parental_rating = 0U;

            output_param_bag = (result_param_bag+param_count);
            ++param_count;

            output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_PARENTAL_RATING;
            output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
            output_param_bag->element.aggr_data.pdata = NULL;
            output_param_bag->element.aggr_data.data_len = 0U;

            /*If multi country flag is not set then
            we have to copy existing information irrespective of requestion */
            if ( !(evt_cont_query_info.evt_cont_info->flags & MHSI_API_EVENT_FLAGS_MULTI_COUNTRY_PARENTAL_RATING) )
            {
                parental_rating = (uint8_t)( evt_cont_query_info.evt_cont_info->genre_rating & 0xFFU );

                /* There are two possibilites if multi country flag is NOT set and PR part of genre_rating is 0
                   - There is one parRating element in the content binXML,
                     and the PR part of genre_rating is zero.
                   - There are no parRating elements in the content binXML,
                     and the PR part of genre_rating is zero
                   therefore if PR part of genre_rating is zero, to distinguish between valid "0" and PR not available
                   case we need to just check the presence of PR in content BinXML. if it is a valid "0" PR then there
                   must be ONE valid entry in content BinXML (definitely with same value i.e. "0") otherwise consider
                   it as PR not available.
                */
                if (((parental_rating == 0U) &&
                    (content_fields.rating_index == 0)) ||
                    (parental_rating != 0U))
                {

                    MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_OUT_PARAM_PARENTAL_RATING*,op_parental_rating);
                    total_size += sizeof(MHSI_API_OUT_PARAM_PARENTAL_RATING);

                    MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_PARENTAL_RATING*,op_parental_rating->par_rating);
                    par_rating = op_parental_rating->par_rating;
                    total_size += sizeof(MHSI_API_PARENTAL_RATING);

                    par_rating->parental_rating = parental_rating;
                    op_parental_rating->num_of_parental_ratings = 1U;
                    memcpy(par_rating->country_code,
                            (const void *)content_fields.par_rating[0].country,
                            MHSI_API_ISO_COUNTRY_CODE_LENGTH);

                    adult_flag = content_fields.par_rating[0].adult;

                    if ((0xFFU != adult_flag) && (0U != adult_flag))
                    {
                        par_rating->is_adult = true;
                    }
                    else
                    {
                        par_rating->is_adult = false;
                    }

                    output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_PARENTAL_RATING;
                    output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                    output_param_bag->element.aggr_data.pdata = (void *)op_parental_rating;
                    output_param_bag->element.aggr_data.data_len =
                                                sizeof(MHSI_API_OUT_PARAM_PARENTAL_RATING)+
                                                ((uint32_t)op_parental_rating->num_of_parental_ratings*
                                                sizeof(MHSI_API_PARENTAL_RATING));
                 }
            }/* If multi country flag is set then do the further processing */
            else if ( content_fields.rating_index != -1 )
            {
                MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_OUT_PARAM_PARENTAL_RATING*,op_parental_rating);
                total_size += sizeof(MHSI_API_OUT_PARAM_PARENTAL_RATING);

                MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_PARENTAL_RATING*,op_parental_rating->par_rating);
                op_parental_rating->num_of_parental_ratings = 0U;

                if ( in_param.param_bit_info & ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_S_ISO_COUNTRY_CODE ) )
                {
                    MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_PARENTAL_RATING*,par_rating);
                    total_size += sizeof(MHSI_API_PARENTAL_RATING);

                    for ( loop_index = 0;
                            ( loop_index <= content_fields.rating_index ) &&
                            ( loop_index < MHSI_QC_MAX_IMPRINTED_COUNTRIES );
                            ++loop_index )
                    {
                        if(MHSI_QC_StringNICompare( in_param.iso_country,
                                    content_fields.par_rating[loop_index].country,
                                    MHSI_API_ISO_COUNTRY_CODE_LENGTH))
                        {

                            memcpy(par_rating->country_code,
                                    (const void *)content_fields.par_rating[loop_index].country,
                                    MHSI_API_ISO_COUNTRY_CODE_LENGTH);

                            par_rating->parental_rating = content_fields.par_rating[loop_index].rating;

                            adult_flag = content_fields.par_rating[loop_index].adult;

                            if ((0xFFU != adult_flag) && (0U != adult_flag))
                            {
                                par_rating->is_adult = true;
                            }
                            else
                            {
                                par_rating->is_adult = false;
                            }

                            op_parental_rating->num_of_parental_ratings = 1U;
                            break;
                        }
                    }

                    if( op_parental_rating->num_of_parental_ratings == 0U )
                    {
                        MHSI_QC_LOG_INFO1(("Parental Rating Not Found"));
                    }
                }
                else
                {
                    for ( loop_index = 0;
                                ( loop_index <= content_fields.rating_index )&&
                                ( loop_index < MHSI_QC_MAX_IMPRINTED_COUNTRIES );
                                ++loop_index )
                    {
                        if(0xFFU != content_fields.par_rating[loop_index].rating)
                        {
                            MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_PARENTAL_RATING*,par_rating);
                            total_size += sizeof(MHSI_API_PARENTAL_RATING);

                            memcpy(par_rating->country_code,
                                    content_fields.par_rating[loop_index].country,
                                    MHSI_API_ISO_COUNTRY_CODE_LENGTH);

                            par_rating->parental_rating = content_fields.par_rating[loop_index].rating;

                            adult_flag = content_fields.par_rating[loop_index].adult;

                            if ((0xFFU != adult_flag) && (0U != adult_flag))
                            {
                                par_rating->is_adult = true;
                            }
                            else
                            {
                                par_rating->is_adult = false;
                            }

                            op_parental_rating->num_of_parental_ratings++;
                        }
                    }
                }

                output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_PARENTAL_RATING;
                output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                output_param_bag->element.aggr_data.pdata = (void *)op_parental_rating;
                output_param_bag->element.aggr_data.data_len =
                                            sizeof(MHSI_API_OUT_PARAM_PARENTAL_RATING)+
                                            ((uint32_t)op_parental_rating->num_of_parental_ratings*
                                            sizeof(MHSI_API_PARENTAL_RATING));
            }
            else
            {
                status = status; /* KW */
            }
        }

        if ((event_criteria->request_fields & MHSI_API_EVENT_REQUEST_FIELDS_GROUP_INFO) ||
            (event_criteria->request_fields & MHSI_API_EVENT_REQUEST_FIELDS_SERIES_INFO))
        {
            MHSI_QC_GROUP_OUTPUT_INFO output_group_info[MHSI_QC_MAX_GROUP_ASSOCIATIONS_PERMISSIBLE];
            bool group_info_retrieved = false;
            MHSI_QC_GRP_SCHEMA_FIELD grp_schema_fields = 0U;
            uint32_t group_id;

            /* ===== Series number and Episode number Information ==== */
            if (  event_criteria->request_fields & MHSI_API_EVENT_REQUEST_FIELDS_SERIES_INFO)
            {
                MHSI_API_OUT_PARAM_SERIES_INFO *op_series_info;
                MHSI_API_GROUP_TYPE   grp_type = MHSI_API_GROUP_TYPE_UNDEF;
                MHSI_INT_STATUS tmp_status = MHSI_INT_STATUS_OK;
                uint32_t program_id;
                bool series_info_retrieved = false;

                output_param_bag = (result_param_bag+param_count);
                ++param_count;

                output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERIES_INFO;
                output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
                output_param_bag->element.aggr_data.pdata = NULL;
                output_param_bag->element.aggr_data.data_len = 0U;

                if ( content_fields.group_index != -1 )
                {
                    MHSI_PTR_ASSIGN(mem_index + total_size,MHSI_API_OUT_PARAM_SERIES_INFO*,op_series_info);
                    total_size += sizeof(MHSI_API_OUT_PARAM_SERIES_INFO);

                    if (request->cache.is_valid)
                    {
                        op_series_info->season_num = request->cache.season_num;
                        op_series_info->episode_num = request->cache.episode_num;

                        series_info_retrieved = true;
                    }
                    else
                    {
                        if(event_criteria->request_fields & MHSI_API_EVENT_REQUEST_FIELDS_GROUP_INFO)
                        {
                            grp_schema_fields = MHSI_QC_GRP_SCHEMA_FIELD_MEMBER | MHSI_QC_GRP_SCHEMA_FIELD_GROUP_IDENTIFIER;
                        }
                        else
                        {
                            grp_schema_fields = MHSI_QC_GRP_SCHEMA_FIELD_MEMBER;
                        }

                        for ( loop_index = 0;
                                ( loop_index <= content_fields.group_index )&&
                                        ( loop_index < MHSI_QC_MAX_GROUP_ASSOCIATIONS_PERMISSIBLE );
                                ++loop_index )
                        {
                            grp_type = (MHSI_API_GROUP_TYPE)content_fields.group[loop_index].group_type;
                            output_group_info[loop_index].group_identifier[0] = '\0';

                            if((MHSI_API_GROUP_TYPE_SERIES == grp_type) ||
                               (MHSI_API_GROUP_TYPE_SHOW == grp_type) ||
                               (MHSI_API_GROUP_TYPE_SPLITEVENT == grp_type))
                            {
                                group_id = content_fields.group[loop_index].handle_ref;
                                program_id = content_fields.program_id.program_id;

                                tmp_status = MHSI_QC_GetGrpInfoByGrpId(program_id,
                                                                       group_id,
                                                                       grp_schema_fields,
                                                                       &output_group_info[loop_index]);
                                if( tmp_status == MHSI_INT_STATUS_OK )
                                {
                                    MHSI_QC_LOG_INFO1(("Season-num: %u Episode-num: %u",
                                            op_series_info->season_num,
                                            op_series_info->episode_num));

                                    series_info_retrieved = true;
                                    group_info_retrieved = true;

                                    /* don't update if the loop is running ONLY for identifier */
                                    if (grp_schema_fields != MHSI_QC_GRP_SCHEMA_FIELD_GROUP_IDENTIFIER)
                                    {
                                        op_series_info->episode_num = output_group_info[loop_index].episode_num;
                                        op_series_info->season_num  = output_group_info[loop_index].season_num;
                                    }

                                    if(MHSI_API_GROUP_TYPE_SERIES == grp_type)
                                    {
                                        /* if group identifier is asked then continue the loop ONLY
                                            for group identifier else break */
                                        if (grp_schema_fields & MHSI_QC_GRP_SCHEMA_FIELD_GROUP_IDENTIFIER)
                                        {
                                            grp_schema_fields = MHSI_QC_GRP_SCHEMA_FIELD_GROUP_IDENTIFIER;
                                        }
                                        else
                                        {
                                            break;    /* Break if the event is actual event and not a Series master */
                                        }
                                    }
                                }
                            }
                        }
                    }
                    if(series_info_retrieved)
                    {
                        output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERIES_INFO;
                        output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                        output_param_bag->element.aggr_data.pdata = (void *)op_series_info;
                        output_param_bag->element.aggr_data.data_len = sizeof(MHSI_API_OUT_PARAM_SERIES_INFO);
                    }
                    else
                    {
                        MHSI_QC_LOG_INFO1(("Series Info not found"));
                    }
                }
                else
                {
                    MHSI_QC_LOG_INFO1(("No Series Info retrieved"));
                }
            }

            /* ===== Group Information ==== */
            if (  event_criteria->request_fields & MHSI_API_EVENT_REQUEST_FIELDS_GROUP_INFO )
            {
                MHSI_API_OUT_PARAM_GROUP_INFO *op_group_info;
                MHSI_API_GROUP_INFO_EX *group_info;
                MHSI_INT_STATUS tmp_status = MHSI_INT_STATUS_OK;

                output_param_bag = (result_param_bag+param_count);
                ++param_count;

                output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_GROUP_INFO;
                output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
                output_param_bag->element.aggr_data.pdata = NULL;
                output_param_bag->element.aggr_data.data_len = 0U;

                if ( content_fields.group_index != -1 )
                {
                    MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_OUT_PARAM_GROUP_INFO*,op_group_info);
                    total_size += sizeof(MHSI_API_OUT_PARAM_GROUP_INFO);

                    op_group_info->upid = content_fields.program_id.program_id;
                    op_group_info->upid_expiration_time = content_fields.program_id.expiry;

                    op_group_info->n_groups = 0U;
                    MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_GROUP_INFO_EX *,op_group_info->group_info);

                    for ( loop_index = 0;
                                    ( loop_index <= content_fields.group_index )&&
                                    ( loop_index < MHSI_QC_MAX_GROUP_ASSOCIATIONS_PERMISSIBLE );
                                    ++loop_index )
                    {
                        MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_GROUP_INFO_EX *,group_info);
                        total_size += sizeof(MHSI_API_GROUP_INFO_EX);

                        group_info->group_id = content_fields.group[loop_index].handle_ref;

                        if( MHSI_QC_GetExpirationTime(content_fields.group[loop_index].handle_ref,
                                        &(group_info->group_expiration_time)) != MHSI_INT_STATUS_OK )
                        {
                            MHSI_QC_LOG_ERROR(("Error in Expiration Time"));
                            tmp_status = MHSI_INT_STATUS_INFO_NOT_FOUND;
                            break;
                        }

                        group_info->group_type = (MHSI_API_GROUP_TYPE)content_fields.group[loop_index].group_type;

                        /* check if we have already parsed group binxml during series info retrieval
                           if yes then use that otherwise parse it here*/
                        if (false == group_info_retrieved)
                        {
                            group_id = content_fields.group[loop_index].handle_ref;

                            tmp_status = MHSI_QC_GetGrpInfoByGrpId(0U,
                                                                   group_id,
                                                                   MHSI_QC_GRP_SCHEMA_FIELD_GROUP_IDENTIFIER,
                                                                   &output_group_info[loop_index]);
                        }

                        if( tmp_status == MHSI_INT_STATUS_OK )
                        {
                             strncpy(group_info->group_identifier,
                                     output_group_info[loop_index].group_identifier,
                                     sizeof(group_info->group_identifier));
                        }

                    }

                    if( tmp_status != MHSI_INT_STATUS_OK )
                    {
                        status = MHSI_INT_STATUS_INFO_NOT_FOUND;
                        break;
                    }

                    op_group_info->n_groups = (uint8_t)loop_index;

                    output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_GROUP_INFO;
                    output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                    output_param_bag->element.aggr_data.pdata = (void *)op_group_info;
                    output_param_bag->element.aggr_data.data_len = sizeof(MHSI_API_OUT_PARAM_GROUP_INFO)+
                                                ((uint32_t)op_group_info->n_groups *
                                                    sizeof(MHSI_API_GROUP_INFO_EX));
                }
            }
        }

        /* ===== Content Flags Information ==== */
        if (  event_criteria->request_fields & MHSI_API_EVENT_REQUEST_FIELDS_CONTENT_FLAGS )
        {
            MHSI_API_OUT_PARAM_CONTENT_FLAGS *op_content_flag;

            output_param_bag = (result_param_bag+param_count);
            ++param_count;

            output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_CONTENT_FLAGS;
            output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
            output_param_bag->element.aggr_data.pdata = NULL;
            output_param_bag->element.aggr_data.data_len = 0U;

            if ( content_fields.content_flags != 0xFFFFFFFFU )
            {
                MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_OUT_PARAM_CONTENT_FLAGS*,op_content_flag);
                total_size += sizeof(MHSI_API_OUT_PARAM_CONTENT_FLAGS);

                op_content_flag->content_flags = (MHSI_API_CONTENT_FLAGS)content_fields.content_flags;

                output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_CONTENT_FLAGS;
                output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                output_param_bag->element.aggr_data.pdata = (void *)op_content_flag;
                output_param_bag->element.aggr_data.data_len = sizeof(MHSI_API_OUT_PARAM_CONTENT_FLAGS);
            }
        }

        /* ===== Record Replay Information ==== */
        if ( event_criteria->request_fields & MHSI_API_EVENT_REQUEST_FIELDS_RECORD_REPLAY )
        {
            MHSI_API_OUT_PARAM_RECORD_REPLAY *op_record_info;

            output_param_bag = (result_param_bag+param_count);
            ++param_count;

            output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_RECORD_REPLAY;
            output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
            output_param_bag->element.aggr_data.pdata = NULL;
            output_param_bag->element.aggr_data.data_len = 0U;

            if ( ( event_fields.xtv_record_replay.record != 0xFFFFFFFFU ) &&
                 ( event_fields.xtv_record_replay.replay != 0xFFFFFFFFU ) )
            {
                MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_OUT_PARAM_RECORD_REPLAY*,op_record_info);
                total_size += sizeof(MHSI_API_OUT_PARAM_RECORD_REPLAY);

                op_record_info->record = event_fields.xtv_record_replay.record;
                op_record_info->replay = event_fields.xtv_record_replay.replay;

                output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_RECORD_REPLAY;
                output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                output_param_bag->element.aggr_data.pdata = (void *)op_record_info;
                output_param_bag->element.aggr_data.data_len = sizeof(MHSI_API_OUT_PARAM_RECORD_REPLAY);
            }
        }

        /* ===== Purchase Information ==== */
        if (  event_criteria->request_fields & MHSI_API_EVENT_REQUEST_FIELDS_PURCHASE_INFO )
        {
            MHSI_API_OUT_PARAM_PURCHASE_INFO *op_purchase_info;
            MHSI_API_PRICE_INFO *price_info = NULL;

            output_param_bag = (result_param_bag+param_count);
            ++param_count;

            output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_PURCHASE_INFO;
            output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
            output_param_bag->element.aggr_data.pdata = NULL;
            output_param_bag->element.aggr_data.data_len = 0U;

            if ( event_fields.price_index != -1 )
            {
                MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_OUT_PARAM_PURCHASE_INFO*,op_purchase_info);
                total_size += sizeof(MHSI_API_OUT_PARAM_PURCHASE_INFO);

                MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_PRICE_INFO*,op_purchase_info->price_information);
                op_purchase_info->num_of_price_info = 0U;

                if ( in_param.param_bit_info & ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_I_CURRENCY_ID ) )
                {
                    MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_PRICE_INFO*,price_info);
                    total_size += sizeof(MHSI_API_PRICE_INFO);

                    for ( loop_index = 0;
                                    (loop_index <= event_fields.price_index)&&
                                    (loop_index < (int32_t)max_occ_info.max_price_occurrence );
                                    ++loop_index )
                    {
                        if(event_fields.price[loop_index].currency_id == in_param.currency_id)
                        {
                            price_info->currency_id = event_fields.price[loop_index].currency_id;
                            price_info->price_mantissa = event_fields.price[loop_index].price;
                            op_purchase_info->num_of_price_info = 1U;
                            break;
                        }
                    }

                    if( op_purchase_info->num_of_price_info == 0U )
                    {
                        MHSI_QC_LOG_ERROR(("Event Not Found"));
                        status = MHSI_INT_STATUS_INFO_NOT_FOUND;
                        break;
                    }
                }
                else
                {
                    for ( loop_index = 0;
                                    (loop_index <= event_fields.price_index)&&
                                    (loop_index < (int32_t)MHSI_QC_MAX_PRICE_OCCURRENCES);
                                    ++loop_index )
                    {
                        MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_PRICE_INFO*,price_info);
                        total_size += sizeof(MHSI_API_PRICE_INFO);

                        price_info->currency_id = event_fields.price[loop_index].currency_id;

                        price_info->currency_code[0] = event_fields.price[loop_index].currency_code[0];
                        price_info->currency_code[1] = event_fields.price[loop_index].currency_code[1];
                        price_info->currency_code[2] = event_fields.price[loop_index].currency_code[2];

                        price_info->price_mantissa = event_fields.price[loop_index].price;
                        price_info->price_exponent_delta = (event_fields.price[loop_index].exponent_delta == -1)?
                                                                        0U:
                                                                        event_fields.price[loop_index].exponent_delta;
                    }

                    op_purchase_info->num_of_price_info = (uint8_t)loop_index;
                }

                output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_PURCHASE_INFO;
                output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                output_param_bag->element.aggr_data.pdata = (void *)op_purchase_info;
                output_param_bag->element.aggr_data.data_len = sizeof(MHSI_API_OUT_PARAM_PURCHASE_INFO)+
                                            ((uint32_t)op_purchase_info->num_of_price_info *
                                            sizeof(MHSI_API_PRICE_INFO));
            }
        }

        /* ===== Audio Type Information ==== */
        if ( event_criteria->request_fields & MHSI_API_EVENT_REQUEST_FIELDS_AUDIO_TYPE )
        {
            MHSI_API_OUT_PARAM_AUDIO_TYPE *op_audio_info;
            MHSI_API_AUDIO_INFO *audio_info;

            output_param_bag = (result_param_bag+param_count);
            ++param_count;

            output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_AUDIO_TYPE;
            output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
            output_param_bag->element.aggr_data.pdata = NULL;
            output_param_bag->element.aggr_data.data_len = 0U;

            if ( event_fields.audio_index != -1 )
            {
                MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_OUT_PARAM_AUDIO_TYPE*,op_audio_info);
                total_size += sizeof(MHSI_API_OUT_PARAM_AUDIO_TYPE);

                MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_AUDIO_INFO*,op_audio_info->audio_type);
                op_audio_info->num_of_audio_types = 0U;

                for ( loop_index = 0;
                                    (loop_index <= event_fields.audio_index)&&
                                    (loop_index < (int32_t)max_occ_info.max_audio_occurrence);
                                    ++loop_index )
                {
                    MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_AUDIO_INFO*,audio_info);
                    total_size += sizeof(MHSI_API_AUDIO_INFO);

                    memcpy(audio_info->language,
                            event_fields.audio_info[loop_index].lang,
                            MHSI_API_ISO_LANG_CODE_LENGTH);

                    audio_info->audio_value = event_fields.audio_info[loop_index].audio_value;
                }
                op_audio_info->num_of_audio_types = (uint8_t)loop_index;

                output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_AUDIO_TYPE;
                output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                output_param_bag->element.aggr_data.pdata = (void *)op_audio_info;
                output_param_bag->element.aggr_data.data_len =
                                            sizeof(MHSI_API_OUT_PARAM_AUDIO_TYPE)+
                                            ((uint32_t)op_audio_info->num_of_audio_types*
                                            sizeof(MHSI_API_AUDIO_INFO));
            }
        }

        /* ===== Subtitle Type Information ==== */
        if ( event_criteria->request_fields & MHSI_API_EVENT_REQUEST_FIELDS_SUBTITLE_TYPE )
        {
            MHSI_API_OUT_PARAM_SUBTITLE_TYPE *op_subtitle_info;
            MHSI_API_SUBTITLE_INFO *subtitle_info;

            output_param_bag = (result_param_bag+param_count);
            ++param_count;

            output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SUBTITLE_TYPE;
            output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
            output_param_bag->element.aggr_data.pdata = NULL;
            output_param_bag->element.aggr_data.data_len = 0U;

            if ( event_fields.subtitle_index != -1 )
            {
                MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_OUT_PARAM_SUBTITLE_TYPE*,op_subtitle_info);
                total_size += sizeof(MHSI_API_SUBTITLE_INFO);

                MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_SUBTITLE_INFO*,op_subtitle_info->subtitle_type);

                op_subtitle_info->num_of_subtitle_types = 0U;

                for ( loop_index = 0;
                                    (loop_index <= event_fields.subtitle_index)&&
                                    (loop_index < (int32_t)max_occ_info.max_subtitle_occurrence);
                                    ++loop_index )
                {
                    MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_SUBTITLE_INFO*,subtitle_info);
                    total_size += sizeof(MHSI_API_SUBTITLE_INFO);

                    memcpy(subtitle_info->language,
                            event_fields.subtitle_info[loop_index].lang,
                            MHSI_API_ISO_LANG_CODE_LENGTH);

                    subtitle_info->subtitle_value = event_fields.subtitle_info[loop_index].subtitle_value;
                }

                op_subtitle_info->num_of_subtitle_types = (uint8_t)loop_index;

                output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SUBTITLE_TYPE;
                output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                output_param_bag->element.aggr_data.pdata = (void *)op_subtitle_info;
                output_param_bag->element.aggr_data.data_len =
                                            sizeof(MHSI_API_OUT_PARAM_SUBTITLE_TYPE)+
                                            ((uint32_t)op_subtitle_info->num_of_subtitle_types*
                                            sizeof(MHSI_API_SUBTITLE_INFO));
            }
        }

        /* ===== Copy Control Type Information ==== */
        if ( event_criteria->request_fields & MHSI_API_EVENT_REQUEST_FIELDS_COPY_CONTROL_TYPE )
        {
            MHSI_API_OUT_PARAM_COPY_CONTROL_TYPE *op_copy_info;

            output_param_bag = (result_param_bag+param_count);
            ++param_count;

            output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_COPY_CONTROL_TYPE;
            output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
            output_param_bag->element.aggr_data.pdata = NULL;
            output_param_bag->element.aggr_data.data_len = 0U;

            if ( event_fields.copy_ctrl_info != 0xFFFFFFFFU )
            {
                MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_OUT_PARAM_COPY_CONTROL_TYPE*,op_copy_info);
                total_size += sizeof(MHSI_API_OUT_PARAM_COPY_CONTROL_TYPE);

                op_copy_info->copy_control_type = (MHSI_API_COPY_CONTROL_TYPE)event_fields.copy_ctrl_info;

                output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_COPY_CONTROL_TYPE;
                output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                output_param_bag->element.aggr_data.pdata = (void *)op_copy_info;
                output_param_bag->element.aggr_data.data_len = sizeof(MHSI_API_OUT_PARAM_COPY_CONTROL_TYPE);
            }
        }

        /* ===== CA or NASP Information ==== */
        if ( event_criteria->request_fields & MHSI_API_EVENT_REQUEST_FIELDS_CA_INFO )
        {
            MHSI_API_OUT_PARAM_CA_INFO *op_ca_info;

            output_param_bag = (result_param_bag+param_count);
            ++param_count;

            output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_CA_INFO;
            output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
            output_param_bag->element.aggr_data.pdata = NULL;
            output_param_bag->element.aggr_data.data_len = 0U;

            if ( event_fields.nasp[0] != NULL_TERMINATOR )
            {
                MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_OUT_PARAM_CA_INFO*,op_ca_info);
                total_size += sizeof(MHSI_API_OUT_PARAM_CA_INFO);

                op_ca_info->ca_info_length = (uint16_t)(strlen( event_fields.nasp )+ 1U);

                if ( op_ca_info->ca_info_length > MHSI_API_MAX_CA_INFO_LENGTH )
                {
                    MHSI_QC_LOG_ERROR(("CA Size is bigger Exp:%u Act:%u",
                                                                    MHSI_API_MAX_CA_INFO_LENGTH,
                                                                    op_ca_info->ca_info_length));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                memcpy(op_ca_info->ca_info,
                        (const void *)event_fields.nasp,
                        (size_t)op_ca_info->ca_info_length);

                output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_CA_INFO;
                output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                output_param_bag->element.aggr_data.pdata = (void *)op_ca_info;
                output_param_bag->element.aggr_data.data_len = sizeof(MHSI_API_OUT_PARAM_CA_INFO);
            }
        }

        /* ===== IPPV Product ID Information ==== */
        if ( event_criteria->request_fields & MHSI_API_EVENT_REQUEST_FIELDS_IPPV_PRODUCT_ID )
        {
            MHSI_API_OUT_PARAM_IPPV_PRODUCT_ID *op_ippv_pid;

            output_param_bag = (result_param_bag+param_count);
            ++param_count;

            output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_IPPV_PRODUCT_ID;
            output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
            output_param_bag->element.aggr_data.pdata = NULL;
            output_param_bag->element.aggr_data.data_len = 0U;

            if ( event_fields.ippv_code[0] != NULL_TERMINATOR )
            {
                MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_OUT_PARAM_IPPV_PRODUCT_ID*,op_ippv_pid);
                total_size += sizeof(MHSI_API_OUT_PARAM_IPPV_PRODUCT_ID);

                op_ippv_pid->ippv_pid_length =(uint16_t)(strlen( event_fields.ippv_code )+ 1U);

                if ( op_ippv_pid->ippv_pid_length > MHSI_API_MAX_IPPV_PRODUCT_ID_LENGTH )
                {
                    MHSI_QC_LOG_ERROR(("IPPV Size is bigger Exp:%u Act:%u",
                                                                MHSI_API_MAX_IPPV_PRODUCT_ID_LENGTH,
                                                                op_ippv_pid->ippv_pid_length));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                op_ippv_pid->pre_buy_window = (uint32_t)event_fields.pre_buy_window;

                op_ippv_pid->post_buy_window = (uint32_t)event_fields.post_buy_window;

                memcpy(op_ippv_pid->ippv_product_id,
                        (const void *)event_fields.ippv_code,
                        (size_t)op_ippv_pid->ippv_pid_length);

                output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_IPPV_PRODUCT_ID;
                output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                output_param_bag->element.aggr_data.pdata = (void *)op_ippv_pid;
                output_param_bag->element.aggr_data.data_len = sizeof(MHSI_API_OUT_PARAM_IPPV_PRODUCT_ID);
            }
        }

        /* ===== Type of Alternative ==== */
        if ((event_criteria->request_fields & MHSI_API_EVENT_REQUEST_FIELDS_ALTERNATIVE_TYPE) &&
            (request->search_session != NULL))
        {
            rel_search_session = &(request->search_session->search_data.relative);


            if (true == rel_search_session->is_alternative_search)
            {
                num_of_alternatives = rel_search_session->alternatives_info.num_of_alternatives;

                /* Check if the event is shared */
                if ((rel_search_session->alternatives_info.alternative_mask & MHSI_API_ALTERNATIVE_EVENT_TYPES_SHARED) &&
                    (rel_search_session->alternatives_info.shared_content_ref_len == evt_cont_query_info.evt_cont_info->content_ref_len))
                {
                    if(strncmp((const char*)evt_cont_query_info.evt_cont_info->content_ref,
                               (const char*)rel_search_session->alternatives_info.shared_content_ref,
                               (size_t)evt_cont_query_info.evt_cont_info->content_ref_len) == 0)
                    {
                        output_param_bag = (result_param_bag+param_count);
                        ++param_count;

                        output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_ALTERNATIVE_TYPE;
                        output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                        output_param_bag->element.int_value = MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_SHARED;
                        alternative_match_found = true;
                    }

                    num_of_alternatives--;
                }

                for (loop_index = 0;
                     ((loop_index < num_of_alternatives) && (false == alternative_match_found));
                     ++loop_index)
                {
                    if (evt_cont_query_info.evt_cont_info->c_handle == rel_search_session->alternatives_info.alternatives[loop_index].c_handle)
                    {
                        output_param_bag = (result_param_bag+param_count);
                        ++param_count;

                        output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_ALTERNATIVE_TYPE;
                        output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                        output_param_bag->element.int_value = rel_search_session->alternatives_info.alternatives[loop_index].alternative_type;
                        alternative_match_found = true;
                    }
                }

                if (false == alternative_match_found)
                {
                        MHSI_QC_LOG_WARN(("Could not find alternative for event_id: %u, total num of alternative contents: %u",
                                                                        evt_cont_query_info.evt_cont_info->event_id,
                                                                        rel_search_session->alternatives_info.num_of_alternatives));
                        output_param_bag = (result_param_bag+param_count);
                        ++param_count;
                        output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_ALTERNATIVE_TYPE;
                        output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;

                }
            }
        }

        /* ===== Event Image URI ==== */
        if ( event_criteria->request_fields & MHSI_API_EVENT_REQUEST_FIELDS_IMAGE_URI)
        {
            uint8_t *uri;
            uint32_t length = 0U;
            int32_t pref_lang_index = MHSI_QC_INVALID_MEDIA_LIST_INDEX;

            MHSI_PTR_ASSIGN((result_param_bag + param_count), MHSI_API_OUT_PARAM_BAG_PARAMETER*, output_param_bag);
            output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_EVENT_IMAGE_URI;
            output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
            param_count++;

            if (content_fields.media_list_index != MHSI_QC_INVALID_MEDIA_LIST_INDEX)
            {
                MHSI_QC_TOOLS_GetPreferredLangMediaListIndex(content_fields.media_list, content_fields.media_list_index, &pref_lang_index);

                if (pref_lang_index != MHSI_QC_INVALID_MEDIA_LIST_INDEX)
                {
                    length = (strlen((char *)content_fields.media_list[pref_lang_index].uri) + 1);

                    if(length != 1U )
                    {
                        MHSI_QC_LOG_INFO1(("Event Image URI length: %u",length));

                        MHSI_PTR_ASSIGN((mem_index + total_size), uint8_t*, uri);
                        total_size += sizeof(uint8_t) * length;
                        total_size = MHSI_ALIGN4(total_size);

                        memcpy(uri,content_fields.media_list[pref_lang_index].uri,length);

                        output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_EVENT_IMAGE_URI;
                        output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                        output_param_bag->element.string_data.string_type = MHSI_API_STRING_TYPE_PLAINSTRING;
                        output_param_bag->element.string_data.string_element.plain_string.string = (void *)uri;
                        output_param_bag->element.string_data.string_element.plain_string.string_length = length;
                    }
                }
                else
                {
                    MHSI_QC_LOG_INFO1(("No language match found for media list"));
                }
            }
            else
            {
                MHSI_QC_LOG_INFO1(("No media list object found, need not be problematic"));
            }
        }

        /* ===== Event Image Dimension ==== */
        if ( event_criteria->request_fields & MHSI_API_EVENT_REQUEST_FIELDS_IMAGE_DIMENSION)
        {
            int32_t pref_lang_index = MHSI_QC_INVALID_MEDIA_LIST_INDEX;
            MHSI_API_OUT_PARAM_EVENT_IMG_DIMENSION *img_dimension;

            output_param_bag = (result_param_bag+param_count);
            ++param_count;

            output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_EVENT_IMAGE_DIMENSION;
            output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
            output_param_bag->element.aggr_data.pdata = NULL;
            output_param_bag->element.aggr_data.data_len = 0U;

            if (content_fields.media_list_index != MHSI_QC_INVALID_MEDIA_LIST_INDEX)
            {
                MHSI_QC_TOOLS_GetPreferredLangMediaListIndex(content_fields.media_list, content_fields.media_list_index, &pref_lang_index);

                if ((pref_lang_index != MHSI_QC_INVALID_MEDIA_LIST_INDEX) &&
                    ((content_fields.media_list[pref_lang_index].height != 0U) ||
                    (content_fields.media_list[pref_lang_index].width != 0U)))
                {
                    MHSI_PTR_ASSIGN(mem_index+total_size,MHSI_API_OUT_PARAM_EVENT_IMG_DIMENSION*,img_dimension);
                    total_size += sizeof(MHSI_API_OUT_PARAM_EVENT_IMG_DIMENSION);

                    img_dimension->height = content_fields.media_list[pref_lang_index].height;
                    img_dimension->width  = content_fields.media_list[pref_lang_index].width;

                    output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_EVENT_IMAGE_DIMENSION;
                    output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                    output_param_bag->element.aggr_data.pdata = (void *)img_dimension;
                    output_param_bag->element.aggr_data.data_len = sizeof(MHSI_API_OUT_PARAM_EVENT_IMG_DIMENSION);
                }
                else
                {
                    MHSI_QC_LOG_INFO1(("Either no lang match for media uri or invalid image dimensions: pref_lang_index: %d",
                                        pref_lang_index));
                }
            }
            else
            {
                MHSI_QC_LOG_INFO1(("Event Image dimensions NOT found No media list object found"));
            }
        }


        if( event_criteria->request_fields & MHSI_API_EVENT_REQUEST_FIELDS_MARKETING_MESSAGE )
        {
            SYSTEMSTRING_Handle system_string = SYSTEMSTRING_NULL_HANDLE;
            uint16_t str_len;

            MHSI_QC_Content_GetDescriptionIndexByPrefLang(content_fields.description,
                                                content_fields.description_index + 1,
                                                &matching_desc_indx);

            output_param_bag = (result_param_bag+param_count);
            ++param_count;

            output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_EVENT_MARKETING_MSG;
            output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;

            if((-1) != matching_desc_indx)
            {
                if (MHSI_INVALID_GS_HANDLE != (int32_t)content_fields.description[matching_desc_indx].marketing_message)
                {
                    /* marketing message can be any type of string */
                    if(MHSI_QC_GetString(MHSI_QC_STRING_TYPE_ANY,
                                         content_fields.description[matching_desc_indx].marketing_message,
                                         NULL,
                                         &system_string,
                                         &str_len) != MHSI_INT_STATUS_OK )
                    {
                        MHSI_QC_LOG_INFO1(("Marketing message not found for gs_handle %d",
                                           content_fields.description[matching_desc_indx].marketing_message));
                    }
                    else if(SYSTEMSTRING_NULL_HANDLE != system_string)
                    {
                        output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                        output_param_bag->element.string_data.string_type = MHSI_API_STRING_TYPE_SYSTEMSTRING;
                        output_param_bag->element.string_data.string_element.system_string = system_string;
                    }
                    else
                    {
                        MHSI_QC_LOG_WARN(("Invalid SYSTEMSTRING handle for marketing message [gs_handle: %u]",
                                           content_fields.description[matching_desc_indx].marketing_message));
                        status = MHSI_INT_STATUS_INFO_NOT_FOUND;
                    }
                }
                else
                {
                    MHSI_QC_LOG_INFO1(("Invalid marketing message gs_handle for e_handle: %u",request->e_handle));
                }
            }
        }

        /**************************************************************************
         *                 insert all param bag population above this line        *
         **************************************************************************/

        /* Number of output param stored in the param bag */
        event_results->num_of_result_params = (uint16_t)param_count;

        /* commenting below Info as there is a crash observed while running in binary diag mode.
         * shall be investigated and modified accordingly */

        /* MHSI_QC_LOG_INFO1(("\nTotal Param Count:%u ",MHSI_DEBUG_OutParamBagEachEvent( event_results ))); */

    }while(false);

    /* Free the resources allocated for BinXML decoding */
    (void)MHSI_QC_BinXMLDecodeResourceManagement(MHSI_QC_XML_SCHEMA_TYPE_CONTENT,
                                                (void *)&content_fields,
                                                false);

    if ( evt_cont_query_info.evt_cont_info != NULL )
    {
        MHSI_QC_LOG_INFO1(("Free the allocated memory"));
        MHSI_QC_FREE(evt_cont_query_info.evt_cont_info);
        evt_cont_query_info.evt_cont_info = NULL;
    }

    if ( ( evt_db_state == RETRIEVE_EVENT_DB_FETCH_STATE )||
         ( evt_db_state == RETRIEVE_EVENT_DB_LOCK_STATE ))
    {
        if((evt_slot != NULL)&&
           ((bool)true == mutex_locked))
        {
            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                &(evt_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            else
            {
                mutex_locked = (bool)false;
            }
        }
    }

    if ( evt_db_state == RETRIEVE_EVENT_DB_FETCH_STATE )
    {
        if ( evt_slot != NULL )
        {
            if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_EVENT,
                                                        evt_slot))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            else
            {
                evt_slot = NULL;
            }
        }
    }

    MHSI_QC_CleanupInputParams(&in_param);

    if((MHSI_INT_STATUS_OK != status) && (NULL != event_results))
    {
        MHSI_QC_Event_CleanUpParamBags(event_results);
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_CleanupInputParams
 *****************************************************************************/
/*!
 *  @brief              This function performs clean-up by freeing any memory
 *                      which might be allocated by the MHSI_QC_ParseInputParamBag() function.
 *
 *  @param[in]          in_param - Parsed information to clean-up
 *
 *  @return             none
 *
 *****************************************************************************/
void MHSI_QC_CleanupInputParams(MHSI_QC_IN_PARAM_INFO *in_param)
{
    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_CleanupInputParams");
    MHSI_QC_LOG_FN_ENTRY();

    if (NULL != in_param)
    {
        if ((MHSI_IS_STATUS_SET(in_param->private_flags, MHSI_QC_FLAGS_NEED_TO_CLEAN_TITLE)) &&
            (NULL != in_param->event_name))
        {
            MHSI_QC_FREE(in_param->event_name);
            in_param->event_name = NULL;
            MHSI_RESET_STATUS(in_param->private_flags, MHSI_QC_FLAGS_NEED_TO_CLEAN_TITLE);
        }

        if ((MHSI_IS_STATUS_SET(in_param->private_flags, MHSI_QC_FLAGS_NEED_TO_CLEAN_EVENT_REF)) &&
            (NULL != in_param->event_ref))
        {
            MHSI_QC_FREE(in_param->event_ref);
            in_param->event_ref     = NULL;
            in_param->event_ref_len = 0u;
            MHSI_RESET_STATUS(in_param->private_flags, MHSI_QC_FLAGS_NEED_TO_CLEAN_EVENT_REF);
        }

        if ((MHSI_IS_STATUS_SET(in_param->private_flags, MHSI_QC_FLAGS_NEED_TO_CLEAN_CONTENT_REF)) &&
            (NULL != in_param->content_ref))
        {
            MHSI_QC_FREE(in_param->content_ref);
            in_param->content_ref     = NULL;
            in_param->content_ref_len = 0u;
            MHSI_RESET_STATUS(in_param->private_flags, MHSI_QC_FLAGS_NEED_TO_CLEAN_CONTENT_REF);
        }
    }

    MHSI_QC_LOG_FN_EXIT(0u);
}

/******************************************************************************
 *  Function Name : MHSI_QC_ParseInputParamBag
 *****************************************************************************/
 /*!
 *  @brief              This interface will fetch the events from the database
 *                      based on the given type of request.
 *
 *  @param[in]          in_param - contains parsed information of param bag.
 *
 *  @param[out]         in_param_bag - points to param bag
 *
 *  @param[in]          num_of_params - total number of param bag parameter
 *
 *  @return             Returns the status of the request as MHSI_INT_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_INT_STATUS_INVALID_PARAMETER - Invalid Parameter Error
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_ParseInputParamBag(
                            MHSI_QC_IN_PARAM_INFO *in_param,
                            MHSI_API_IN_PARAM_BAG_PARAMETER *in_param_bag,
                            uint8_t num_of_params)
{
    MHSI_INT_STATUS                  status = MHSI_INT_STATUS_OK;
    uint8_t                          params_count;
    MHSI_API_IN_PARAM_BAG_PARAMETER *param_bag_index;
    MHSI_API_STRING_DATA            *string_data = NULL;
#ifdef MHSI_ENABLE_SYSTEMSTRING
    uint32_t                        string_length = 0u;
#endif

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ParseInputParamBag");
    MHSI_QC_LOG_FN_ENTRY();

    memset( in_param, 0x00, sizeof(MHSI_QC_IN_PARAM_INFO));

    MHSI_QC_LOG_INFO1(("num_of_params[%u] ", num_of_params));

    in_param->inclusive_start_time = true;
    in_param->inclusive_end_time = true;

    param_bag_index = in_param_bag;

    for (   params_count = 0U;
            ( params_count < num_of_params )&&
            ( status == MHSI_INT_STATUS_OK );
            ++params_count )
    {
        MHSI_QC_LOG_INFO1(("InputParam[%u] Type:%u ", params_count, param_bag_index->param_type ));

        switch ( param_bag_index->param_type )
        {
            case MHSI_API_IN_PARAM_TYPE_S_ISO_CURRENCY_CODE:
            {
                status = MHSI_QC_TOOLS_CopyBytesFromStringData(&(param_bag_index->element.string_data),
                                                               in_param->iso_currency,
                                                               MHSI_API_ISO_CURRENCY_CODE_LENGTH,
                                                               NULL);
            }
            break;

            case MHSI_API_IN_PARAM_TYPE_S_ISO_COUNTRY_CODE:
            {
                status = MHSI_QC_TOOLS_CopyBytesFromStringData(&(param_bag_index->element.string_data),
                                                               in_param->iso_country,
                                                               MHSI_API_ISO_COUNTRY_CODE_LENGTH,
                                                               NULL);
            }
            break;

            case MHSI_API_IN_PARAM_TYPE_S_ISO_LANGUAGE_CODE:
            {
                status = MHSI_QC_TOOLS_CopyBytesFromStringData(&(param_bag_index->element.string_data),
                                                               in_param->iso_lang,
                                                               MHSI_API_ISO_LANG_CODE_LENGTH,
                                                               NULL);
            }
            break;

            case MHSI_API_IN_PARAM_TYPE_I_EVENT_ID:
            {
                in_param->event_id = param_bag_index->element.int_value;
            }
            break;

            case MHSI_API_IN_PARAM_TYPE_I_START_TIME:
            {
                in_param->start_time = param_bag_index->element.int_value;
            }
            break;

            case MHSI_API_IN_PARAM_TYPE_A_START_TIME:
            {

                MHSI_API_AGGREGATE_DATA *aggr_data = &(param_bag_index->element.aggr_data);
                MHSI_API_IN_PARAM_START_TIME* start_time_info;
                start_time_info = (MHSI_API_IN_PARAM_START_TIME *)aggr_data->pdata;

                in_param->start_time = start_time_info->start_time;
                in_param->inclusive_start_time = start_time_info->inclusive_start_time;
            }
            break;

            case MHSI_API_IN_PARAM_TYPE_I_END_TIME:
            {
                in_param->end_time = param_bag_index->element.int_value;
            }
            break;

            case MHSI_API_IN_PARAM_TYPE_A_END_TIME:
            {

                MHSI_API_AGGREGATE_DATA *aggr_data = &(param_bag_index->element.aggr_data);
                MHSI_API_IN_PARAM_END_TIME* end_time_info;
                end_time_info = (MHSI_API_IN_PARAM_END_TIME *)aggr_data->pdata;

                in_param->end_time= end_time_info->end_time;
                in_param->inclusive_end_time = end_time_info->inclusive_end_time;
            }
            break;

            case MHSI_API_IN_PARAM_TYPE_S_EVENT_EVENT_REF:
            {
                string_data   = &(param_bag_index->element.string_data);

                switch (string_data->string_type)
                {
                    case MHSI_API_STRING_TYPE_PLAINSTRING:
                        in_param->event_ref = (uint8_t *)string_data->string_element.plain_string.string;
                        in_param->event_ref_len = (uint16_t)string_data->string_element.plain_string.string_length;
                        break;

#ifdef MHSI_ENABLE_SYSTEMSTRING

                    case MHSI_API_STRING_TYPE_SYSTEMSTRING:
                        status = MHSI_QC_TOOLS_GetBytesFromSystemString(string_data->string_element.system_string,
                                                                        (char**)&in_param->event_ref,
                                                                        &string_length);
                        if (MHSI_INT_STATUS_OK == status)
                        {
                            in_param->event_ref_len  = (uint16_t)string_length;
                            MHSI_SET_STATUS(in_param->private_flags, MHSI_QC_FLAGS_NEED_TO_CLEAN_EVENT_REF);
                        }
                        break;

#endif /* MHSI_ENABLE_SYSTEMSTRING */

                    default:
                        status = MHSI_INT_STATUS_INVALID_PARAMETER;
                        break;
                }
            }
            break;

            case MHSI_API_IN_PARAM_TYPE_S_EVENT_CONTENT_REF:
            {
                string_data = &(param_bag_index->element.string_data);

                switch (string_data->string_type)
                {
                    case MHSI_API_STRING_TYPE_PLAINSTRING:
                        in_param->content_ref = (uint8_t *)string_data->string_element.plain_string.string;
                        in_param->content_ref_len = (uint16_t)string_data->string_element.plain_string.string_length;
                        break;

#ifdef MHSI_ENABLE_SYSTEMSTRING

                    case MHSI_API_STRING_TYPE_SYSTEMSTRING:
                        status = MHSI_QC_TOOLS_GetBytesFromSystemString(string_data->string_element.system_string,
                                                                        (char**)&in_param->content_ref,
                                                                        &string_length);
                        if (MHSI_INT_STATUS_OK == status)
                        {
                            in_param->content_ref_len = (uint16_t)string_length;
                            MHSI_SET_STATUS(in_param->private_flags, MHSI_QC_FLAGS_NEED_TO_CLEAN_CONTENT_REF);
                        }
                        break;

#endif /* MHSI_ENABLE_SYSTEMSTRING */

                    default:
                        status = MHSI_INT_STATUS_INVALID_PARAMETER;
                        break;
                }
            }
            break;

            case MHSI_API_IN_PARAM_TYPE_S_EVENT_TITLE:
            {
                string_data = &(param_bag_index->element.string_data);

                switch (string_data->string_type)
                {
                    case MHSI_API_STRING_TYPE_PLAINSTRING:
                        in_param->event_name = (char *)string_data->string_element.plain_string.string;
                        break;

                    #ifdef MHSI_ENABLE_SYSTEMSTRING

                    case MHSI_API_STRING_TYPE_SYSTEMSTRING:
                        status = MHSI_QC_TOOLS_GetBytesFromSystemString(string_data->string_element.system_string,
                                                                        &in_param->event_name,
                                                                        NULL);
                        if (MHSI_INT_STATUS_OK == status)
                        {
                            MHSI_SET_STATUS(in_param->private_flags, MHSI_QC_FLAGS_NEED_TO_CLEAN_TITLE);
                        }
                        break;

                    #endif /* MHSI_ENABLE_SYSTEMSTRING */

                    default:
                        status = MHSI_INT_STATUS_INVALID_PARAMETER;
                        break;
                }
            }
            break;

            case MHSI_API_IN_PARAM_TYPE_I_CURRENCY_ID:
            {
                in_param->currency_id = param_bag_index->element.int_value;
            }
            break;

            case MHSI_API_IN_PARAM_TYPE_I_GROUP_ID:
            {
                in_param->group_id = param_bag_index->element.int_value;
            }
            break;

            case MHSI_API_IN_PARAM_TYPE_I_UNIQUE_PROGRAM_ID:
            {
                in_param->upid = param_bag_index->element.int_value;
            }
            break;

            case MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST:
            {
                MHSI_API_AGGREGATE_DATA *aggr_data = &(param_bag_index->element.aggr_data);
                MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST *service_ref_info;

                if (true == MHSI_CFG_UsingServiceKeyReference())
                {
                    MHSI_QC_LOG_ERROR(("Attempting to use service ref list when MHSI_USE_SERVICE_KEY_AS_REF configured true."));
                    status = MHSI_INT_STATUS_INVALID_PARAMETER;
                }
                else
                {
                    service_ref_info = (MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST *)aggr_data->pdata;

                    in_param->service_references  = service_ref_info->service_reference;
                    in_param->num_of_service_refs = service_ref_info->num_of_service_refs;
                }
            }
            break;

            case MHSI_API_IN_PARAM_TYPE_A_SERVICE_KEY_LIST:
            {
                MHSI_API_AGGREGATE_DATA            *p_aggr_data = &(param_bag_index->element.aggr_data);
                MHSI_API_IN_PARAM_SERVICE_KEY_LIST *p_service_key_info;

                if (false == MHSI_CFG_UsingServiceKeyReference())
                {
                    MHSI_QC_LOG_ERROR(("Attempting to use service key list when MHSI_USE_SERVICE_KEY_AS_REF configured false."));
                    status = MHSI_INT_STATUS_INVALID_PARAMETER;
                }
                else
                {
                    p_service_key_info = (MHSI_API_IN_PARAM_SERVICE_KEY_LIST*)p_aggr_data->pdata;
                    in_param->service_keys        = p_service_key_info->service_keys;
                    in_param->num_of_service_refs = p_service_key_info->num_of_service_keys;

                    MHSI_QC_LOG_INFO1(("Using service keys %u %p",
                                       p_service_key_info->num_of_service_keys,
                                       p_service_key_info->service_keys));
                }
            }
            break;

            case MHSI_API_IN_PARAM_TYPE_A_SERVICE_FLAGS:
            {
                MHSI_API_AGGREGATE_DATA *aggr_data = &(param_bag_index->element.aggr_data);

                in_param->service_flags_info = (MHSI_API_IN_PARAM_SERVICE_FLAGS *)aggr_data->pdata;
            }
            break;

            case MHSI_API_IN_PARAM_TYPE_A_GENRE:
            {
                MHSI_API_AGGREGATE_DATA *aggr_data = &(param_bag_index->element.aggr_data);

                in_param->genre_info = (MHSI_API_IN_PARAM_GENRE *)aggr_data->pdata;
            }
            break;

            case MHSI_API_IN_PARAM_TYPE_I_SHOW_ID:
            {
                in_param->show_id = param_bag_index->element.int_value;
            }
            break;

            case MHSI_API_IN_PARAM_TYPE_I_SERVICE_GROUP_ID:
            {
                in_param->service_group_id = param_bag_index->element.int_value;
            }
            break;

            case MHSI_API_IN_PARAM_TYPE_A_SERVICE_GROUP_IDS:
            {
                MHSI_API_IN_PARAM_SERVICE_GROUP_IDS *svc_group_ids;
                MHSI_API_AGGREGATE_DATA *aggr_data = &(param_bag_index->element.aggr_data);

                svc_group_ids = (MHSI_API_IN_PARAM_SERVICE_GROUP_IDS *)aggr_data->pdata;
                in_param->service_group_ids = svc_group_ids->service_group_ids;
                in_param->num_of_service_group_ids = svc_group_ids->num_service_group_ids;
            }
            break;

            case MHSI_API_IN_PARAM_TYPE_I_SERVICE_GROUP_RETRIEVAL_TYPE:
            {
                in_param->service_group_retreival_type = param_bag_index->element.int_value;
            }
            break;

            case MHSI_API_IN_PARAM_TYPE_A_ALTERNATIVE:
            {
                /* Nothing to do here */
                status = MHSI_INT_STATUS_OK;
            }
            break;

            case MHSI_API_IN_PARAM_TYPE_I_EVENT_IS_ADULT:
            {
                /* Nothing to do here */
                if((MHSI_API_PARAMETER_OPERATOR_EQUAL_TO !=  param_bag_index->operator) &&
                   (MHSI_API_PARAMETER_OPERATOR_NOT_EQUAL_TO !=  param_bag_index->operator))
                {
                    status = MHSI_INT_STATUS_INVALID_PARAMETER;
                }
            }
            break;

            default:
            {
                status = MHSI_INT_STATUS_INVALID_PARAMETER;
            }
            break;
        }

        in_param->param_bit_info |= ( (uint32_t)1U << (uint32_t)param_bag_index->param_type );

        ++param_bag_index;

    }

    if((in_param->param_bit_info & (( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_I_START_TIME )|
                                    ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_A_START_TIME )))== 0U)
    {
        in_param->start_time = 0U;
    }

    if((in_param->param_bit_info & (( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_I_END_TIME )|
                                    ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_A_END_TIME )))== 0U)
    {
        in_param->end_time = 0xFFFFFFFFU;
    }

    if (MHSI_QC_InParamNotSet(in_param->param_bit_info, MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST) &&
        MHSI_QC_InParamNotSet(in_param->param_bit_info, MHSI_API_IN_PARAM_TYPE_A_SERVICE_KEY_LIST))
    {
        MHSI_QC_LOG_INFO1(("No service reference."));
        in_param->num_of_service_refs = 0U;
    }
    else
    {
        if (((in_param->param_bit_info & (( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_I_START_TIME )|
                                          ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_A_START_TIME )))== 0U)&&
            ((in_param->param_bit_info & (( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_I_END_TIME )|
                                          ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_A_END_TIME )))== 0U))
        {
            MHSI_QC_LOG_INFO1(("No Start time - End time set. Using default values."));

            in_param->param_bit_info |= ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_A_START_TIME );
            in_param->param_bit_info |= ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_A_END_TIME );
        }
    }

    if (MHSI_INT_STATUS_OK != status)
    {
        MHSI_QC_CleanupInputParams(in_param);
    }

    MHSI_QC_LOG_INFO1(("\nStatus: %X", MHSI_DEBUG_InputParamBag( in_param, status)));

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}

void MHSI_QC_Event_CleanUpParamBags(const MHSI_API_EVENT_RESULT *event_results)
{
    MHSI_API_OUT_PARAM_BAG_PARAMETER *output_param_bag;
    uint32_t param_count;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_Event_CleanUpParamBags");
    MHSI_QC_LOG_FN_ENTRY();

    for ( param_count = 0U; param_count< event_results->num_of_result_params; ++param_count )
    {
        output_param_bag = &(event_results->result_param_bag[param_count]);

        if(output_param_bag->validity == MHSI_API_PARAMETER_VALIDITY_VALID)
        {
#ifdef MHSI_ENABLE_SYSTEMSTRING
              /* ===== Event Title Information ==== */
            if (( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_EVENT_TITLE ) ||
                ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_EVENT_SYNOPSIS ) ||
                ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_EVENT_MARKETING_MSG ))
            {
                SYSTEMSTRING_Handle string = output_param_bag->element.string_data.string_element.system_string;

                if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Destroy(string))
                {
                    MHSI_QC_LOG_ERROR(("SYSTEMSTRING_Destroy failed for param type %d",
                                        output_param_bag->result_params));
                }
            }
#endif
        }
    }

    MHSI_QC_LOG_FN_EXIT(0);
}


/******************************************************************************
 *  Function Name : MHSI_QC_ComputeSingleResultSize
 *****************************************************************************/
 /*!
 *  @brief              This interface will provide the information regarding
 *                      memory required to store one result based on the given
 *                      request fields.
 *
 *  @param[in]          in_param - contains the parsed information about the param
 *                                  bag.
 *
 *  @param[in]          request_fields - various request fields particular to
 *                                       an event that a client is interested in.
 *
 *
 *  @param[out]         memory_size - size calculated by MHSI based on the
 *                                    request fields, by this client shall know
 *                                    and allocate a chunk of memory per result,
 *                                    if 'n' results are required, client has to
 *                                    allocate 'n' times. Memory chunk shall be
 *                                    used by MHSI to store the results so that
 *                                    client can retreive later.
 *
 * @param[out]          op_param_count  - Store the number maximu parameter can
 *                                          be stored inside the param bag
 *
 *  @return             Returns the status of the request as MHSI_INT_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_ComputeSingleResultSize(
                            const MHSI_QC_IN_PARAM_INFO *in_param,
                            const MHSI_API_EVENT_REQUEST_FIELDS request_fields,
                            uint32_t *memory_size,
                            uint16_t *op_param_count)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    uint32_t count;
    uint16_t max_out_param;
    uint32_t total_size;
    MHSI_CFG_MAX_OCCURRENCE_INFO  max_occ_info;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ComputeSingleResultSize");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {

        MHSI_CFG_RetrieveOccurrenceInfo(&max_occ_info);

        total_size = 0U;
        max_out_param = 0U;

        if ( request_fields & MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO )
        {
            total_size += sizeof(MHSI_API_OUT_PARAM_EVENT_BASIC_INFO);
            max_out_param++;
        }


        if ( request_fields & MHSI_API_EVENT_REQUEST_FIELDS_EVENT_TITLE )
        {
            /* max_occ_info.max_title_occurrence - to be used in case different
               language download simultaneously support by MHSI along with this
               we have to check for MHSI_API_IN_PARAM_TYPE_S_ISO_LANGUAGE_CODE */
            count = 1U;
            max_out_param += count;
        }


        if ( request_fields & MHSI_API_EVENT_REQUEST_FIELDS_EVENT_SYNOPSIS )
        {
            /* max_occ_info.max_synopsis_occurrence - to be used in case different
               language download simultaneously support by MHSI along with this
               we have to check for MHSI_API_IN_PARAM_TYPE_S_ISO_LANGUAGE_CODE */
            count = 1U;

            total_size += (sizeof(MHSI_API_OUT_PARAM_EVENT_SYNOPSIS)  +
                            ( sizeof(MHSI_API_EVENT_SYNOPSIS) * count ));
            max_out_param++;
        }

        if ( request_fields & MHSI_API_EVENT_REQUEST_FIELDS_PARENTAL_RATING )
        {
            if (( in_param != NULL ) &&
               ( in_param->param_bit_info &
               ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_S_ISO_COUNTRY_CODE ) ) )
            {
                count = 1U;
            }
            else
            {
                count = max_occ_info.max_par_rating_occurrence;
            }

            total_size += (sizeof(MHSI_API_OUT_PARAM_PARENTAL_RATING) +
                            ( sizeof(MHSI_API_PARENTAL_RATING) * count ));
            max_out_param++;
        }


        if ( request_fields & MHSI_API_EVENT_REQUEST_FIELDS_RECORD_REPLAY )
        {
            total_size += sizeof(MHSI_API_OUT_PARAM_RECORD_REPLAY);
            max_out_param++;
        }

        if ( request_fields & MHSI_API_EVENT_REQUEST_FIELDS_PURCHASE_INFO )
        {
            if (( in_param != NULL ) &&
               ( in_param->param_bit_info &
               ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_I_CURRENCY_ID ) ) )
            {
                count = 1U;
            }
            else
            {
                count = max_occ_info.max_price_occurrence;
            }

            total_size += (sizeof(MHSI_API_OUT_PARAM_PURCHASE_INFO) +
                            ( sizeof(MHSI_API_PRICE_INFO) * count ));
            max_out_param++;
        }


        if ( request_fields & MHSI_API_EVENT_REQUEST_FIELDS_GROUP_INFO )
        {
            count = max_occ_info.max_group_occurrence;

            total_size += (sizeof(MHSI_API_OUT_PARAM_GROUP_INFO) +
                            ( sizeof(MHSI_API_GROUP_INFO_EX) * count ));
            max_out_param++;
        }


        if ( request_fields & MHSI_API_EVENT_REQUEST_FIELDS_AUDIO_TYPE )
        {
            count = max_occ_info.max_audio_occurrence;

            total_size += (sizeof(MHSI_API_OUT_PARAM_AUDIO_TYPE) +
                            ( sizeof(MHSI_API_AUDIO_INFO) * count ));
            max_out_param++;
        }


        if ( request_fields & MHSI_API_EVENT_REQUEST_FIELDS_SUBTITLE_TYPE )
        {
            count = max_occ_info.max_subtitle_occurrence;

            total_size += (sizeof(MHSI_API_OUT_PARAM_SUBTITLE_TYPE) +
                            ( sizeof(MHSI_API_SUBTITLE_TYPE) * count ));
            max_out_param++;
        }


        if ( request_fields & MHSI_API_EVENT_REQUEST_FIELDS_CONTENT_FLAGS )
        {
            total_size += sizeof(MHSI_API_OUT_PARAM_CONTENT_FLAGS);
            max_out_param++;
        }


        if ( request_fields & MHSI_API_EVENT_REQUEST_FIELDS_COPY_CONTROL_TYPE )
        {
            total_size += sizeof(MHSI_API_OUT_PARAM_COPY_CONTROL_TYPE);
            max_out_param++;
        }


        if ( request_fields & MHSI_API_EVENT_REQUEST_FIELDS_EVENT_REF )
        {
            total_size += sizeof(MHSI_API_OUT_PARAM_EVENT_REF);
            max_out_param++;
        }


        if ( request_fields & MHSI_API_EVENT_REQUEST_FIELDS_CONTENT_REF )
        {
            total_size += sizeof(MHSI_API_OUT_PARAM_CONTENT_REF);
            max_out_param++;
        }

        if ( request_fields & MHSI_API_EVENT_REQUEST_FIELDS_CA_INFO )
        {
            total_size += sizeof(MHSI_API_OUT_PARAM_CA_INFO);
            max_out_param++;
        }


        if ( request_fields & MHSI_API_EVENT_REQUEST_FIELDS_IPPV_PRODUCT_ID )
        {
            total_size += sizeof(MHSI_API_OUT_PARAM_IPPV_PRODUCT_ID);
            max_out_param++;
        }

        if ( request_fields & MHSI_API_EVENT_REQUEST_FIELDS_SERIES_INFO)
        {
            total_size += sizeof(MHSI_API_OUT_PARAM_SERIES_INFO);
            max_out_param++;
        }

        if (request_fields & MHSI_API_EVENT_REQUEST_FIELDS_ALTERNATIVE_TYPE)
        {
            /* No additional structure, it uses int_value */
            max_out_param++;
        }

        if(request_fields & MHSI_API_EVENT_REQUEST_FIELDS_IMAGE_URI)
        {
            total_size += sizeof(MHSI_API_PLAIN_STRING);
            total_size += (MHSI_QC_SERVICE_MEDIA_LIST * sizeof(uint8_t));
            max_out_param++;
        }

        if(request_fields & MHSI_API_EVENT_REQUEST_FIELDS_IMAGE_DIMENSION)
        {
            total_size += sizeof(MHSI_API_OUT_PARAM_EVENT_IMG_DIMENSION);
            max_out_param++;
        }

        if(request_fields & MHSI_API_EVENT_REQUEST_FIELDS_MARKETING_MESSAGE)
        {
            max_out_param++;
        }

        *memory_size = total_size;
        *memory_size += ( (uint32_t)max_out_param * sizeof(MHSI_API_OUT_PARAM_BAG_PARAMETER));

        *op_param_count = max_out_param;

        MHSI_QC_LOG_INFO1(("\nSize:%u Param:%u ",*memory_size,*op_param_count));

    }while(false);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/******************************************************************************
 *  Function Name : MHSI_QC_ExtractBasedOnTimeEventID
 *****************************************************************************/
 /*!
 *  @brief          This function fetches event information based on event id
 *                  and time based windows or event id alone
 *
 *
 *  @param[in]         int_event_criteria - parameter which contains input
 *                                          criteria and expected output.
 *
 *
 *  @return             Returns the status of the request as MHSI_INT_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_INT_STATUS_INFO_NOT_FOUND - Service not found.
 *                          MHSI_INT_STATUS_INVALID_PARAMETER - Invalid Parameter Error
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_ExtractBasedOnTimeEventID(
                                    MHSI_INT_EVENT_CRITERIA *int_event_criteria )
{
    MHSI_QC_IN_PARAM_INFO *in_param;
    MHSI_QC_QUERY_INFO     query_info;
    uint32_t               service_count;
    MHSI_INT_STATUS        status = MHSI_INT_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ExtractBasedOnTimeEventID");
    MHSI_QC_LOG_FN_ENTRY();

    in_param             = int_event_criteria->in_param;
    query_info.p_evtinfo = NULL;
    query_info.serv_hdl  = 0U;

    if (MHSI_QC_InParamSet(in_param->param_bit_info, MHSI_API_IN_PARAM_TYPE_I_EVENT_ID))
    {
        query_info.max_event_count = 1U;
    }
    else
    {
        query_info.max_event_count = MHSI_MAX_HANDLE_REQUEST_PER_QUERY;
    }

    if ((true == int_event_criteria->extract_events) || (true == int_event_criteria->extract_last_event))
    {
        /* Memory to store the e_handles from each segment and from each service  */
        query_info.p_evtinfo = (MHSI_QC_EVENT_INFO *)MHSI_QC_MALLOC(
                                                        query_info.max_event_count *
                                                        sizeof(MHSI_QC_EVENT_INFO));
        if (query_info.p_evtinfo == NULL)
        {
            MHSI_QC_LOG_ERROR(("No Memory to proceed"));
            status = MHSI_API_STATUS_NOT_OK;
        }
    }

    if (MHSI_INT_STATUS_OK == status)
    {
        /* Loop to fetch events across all service */
        for (service_count = 0u; service_count < in_param->num_of_service_refs; service_count++)
        {
            if (MHSI_QC_InParamSet(in_param->param_bit_info, MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST))
            {
                if (MHSI_INT_STATUS_OK != MHSI_QC_GetServiceHdlBySvcRef(
                                &(in_param->service_references[service_count]),
                                &(query_info.serv_hdl)))
                {
                    MHSI_QC_LOG_WARN(("Expected service ref index was not found : svc_id %u : ts_id %u : nw_id %u",
                                      in_param->service_references[service_count].service_id,
                                      in_param->service_references[service_count].ts_id,
                                      in_param->service_references[service_count].network_id));
                    status = MHSI_INT_STATUS_INFO_NOT_FOUND;
                    break;
                }
            }
            if (MHSI_QC_InParamSet(in_param->param_bit_info, MHSI_API_IN_PARAM_TYPE_A_SERVICE_KEY_LIST))
            {
                if (MHSI_INT_STATUS_OK != MHSI_QC_GetServiceHdlBySvcKey(
                                in_param->service_keys[service_count],
                                &(query_info.serv_hdl)))
                {
                    MHSI_QC_LOG_WARN(("Expected service key index was not found : svc_key %u",
                                      in_param->service_keys[service_count]));
                    status = MHSI_INT_STATUS_INFO_NOT_FOUND;
                    break;
                }
            }

            if (MHSI_QC_InParamSet(in_param->param_bit_info, MHSI_API_IN_PARAM_TYPE_I_EVENT_ID))
            {
                status = MHSI_QC_ExtractByEventIDEx( &query_info, int_event_criteria );
            }
            else
            {
                status = MHSI_QC_ExtractTimeWindowEx( &query_info, int_event_criteria );
            }

            /* Failure due to the internal error. So abort don't proceed */
            if ((status != MHSI_INT_STATUS_OK) &&
                (status != MHSI_INT_STATUS_INFO_NOT_FOUND) &&
                (status != MHSI_INT_STATUS_PARTIAL))
            {
                MHSI_QC_LOG_ERROR(("MHSI Get Event Failed 0x%X",status));
                break;
            }
            else if( ((true == int_event_criteria->extract_events) ||
                      (true == int_event_criteria->extract_last_event)) &&
                        (int_event_criteria->output_events->num_of_results >=
                         int_event_criteria->event_criteria->num_of_results ))
            {
                MHSI_QC_LOG_INFO1(("Expected number of Event Collected"));
                status = MHSI_INT_STATUS_OK;
                break;
            }
            else
            {
                /*nop*/
            }
        }

        MHSI_QC_LOG_INFO1(("Service Search Completed"));

        if (int_event_criteria->output_events->num_of_results != 0U)
        {
            if (int_event_criteria->output_events->num_of_results <
                int_event_criteria->event_criteria->num_of_results)
            {
                MHSI_LOG_WARN(("Requested %d events, available %d events",
                               int_event_criteria->event_criteria->num_of_results,
                               int_event_criteria->output_events->num_of_results));
                status = MHSI_INT_STATUS_PARTIAL;
            }
            else
            {
                status = MHSI_INT_STATUS_OK;
            }
            int_event_criteria->output_events->event_results =
                (MHSI_API_EVENT_RESULT*)int_event_criteria->event_criteria->memory_chunk;
        }
        else
        {
            status = MHSI_INT_STATUS_INFO_NOT_FOUND;
        }
    }

    if (query_info.p_evtinfo != NULL)
    {
        MHSI_QC_FREE(query_info.p_evtinfo);
        query_info.p_evtinfo = NULL;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/******************************************************************************
 *  Function Name : MHSI_QC_ExtractByEventIDEx
 *****************************************************************************/
 /*!
 *  @brief          This function fetches event information based on event id
 *                  and time based windows or event id alone
 *
 *
 *  @param[in]         int_event_criteria - parameter which contains input
 *                                          criteria and expected output.
 *
 *  @param[in]         query_info - parameter which has information needed for
 *                                   a query and memory to store the handles
 *
 *  @return             Returns the status of the request as MHSI_INT_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_INT_STATUS_INVALID_PARAMETER - Invalid Parameter Error
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ExtractByEventIDEx(
                                    MHSI_QC_QUERY_INFO *query_info,
                                    MHSI_INT_EVENT_CRITERIA *int_event_criteria )
{
    SYSTEM_STATUS db_status;
    MHSI_INT_STATUS status;
    MHSI_INT_STATUS int_status;
    MHSI_INT_STATUS event_found_status;
    MHSI_QC_SLOT_CRITERION slot_crit;
    MHSI_QC_DB_SLOT* db_slot;
    bool mutex_locked;
    bool flag;
    uint32_t event_count;
    uint32_t start_hdl = 0u;
    uint32_t end_hdl;
    uint32_t start_offset;
    MHSI_QC_COMPLETE_EVENT_REQUEST request_event_info = {0};

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ExtractByEventIDEx");
    MHSI_QC_LOG_FN_ENTRY();

    status              = MHSI_INT_STATUS_OK;
    db_status           = DBENGINE_API_STATUS_ERROR;
    mutex_locked        = (bool)false;
    flag                = true;

    query_info->win_start_time = int_event_criteria->in_param->start_time;
    query_info->win_end_time   = int_event_criteria->in_param->end_time;
    query_info->last_event_id  = 0xFFFFFFFFU;
    query_info->inclusive_start_time      = int_event_criteria->in_param->inclusive_start_time;
    query_info->inclusive_end_time = int_event_criteria->in_param->inclusive_end_time;
    db_slot = NULL;

    if(true == int_event_criteria->extract_last_event)
    {
        int_event_criteria->basic_evt_info.duration = 0U;
        int_event_criteria->basic_evt_info.event_id = 0U;
        int_event_criteria->basic_evt_info.start_date_time = 0U;
    }

    /* Try to fetch the first DB using date_time criteria. */
    if(query_info->win_start_time != 0U)
    {
        slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_DATE_TIME;
        slot_crit.db_crit.date_time = query_info->win_start_time;
        slot_crit.lang_crit = MHSI_QC_LANG_CRITERION_PREF_LANG;
    }
    else
    {
        slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_INDEX;
        slot_crit.db_crit.file_index = 1U;
    }

    do
    {
        /* Fetch slot based on the selected database */
        db_slot = NULL;

            /*
            * since the function MHSI_CC_IFToQC_GetFile is moved in
            * MHSI_QC_FetchDB so related code is removed from here.
            * MHSI_CC_IFToQC_GetFile is now called from MHSI_QC_CreateSlot
            * which is called from function MHSI_QC_FetchDB.
            */

        if(MHSI_INT_STATUS_OK != MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_EVENT,
                                 &db_slot,
                                 &slot_crit,
                                 (MHSI_CC_FILE_INFO*)NULL))
        {
            status = MHSI_INT_STATUS_INFO_NOT_FOUND;
            break;
        }

        /* For successive iterations increment index */
        slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_INDEX;
        slot_crit.db_crit.file_index = db_slot->db_mgmt.file_index;
        slot_crit.db_crit.file_index++;

        /* Segement Time exceeds the window timing, so break */
        if(query_info->win_end_time < db_slot->db_mgmt.start_date_time)
        {
            MHSI_QC_LOG_INFO1(("Search Completed across all segment WIN:%u SEG:%u",
                                                    query_info->win_end_time,
                                                    db_slot->db_mgmt.start_date_time));
            status = MHSI_INT_STATUS_OK;
            break;
        }
        /* The duration over which the file spans is checked against
            the bounds of the given time window. */
        else if((query_info->win_end_time >= db_slot->db_mgmt.start_date_time) &&
                (query_info->win_start_time <= db_slot->db_mgmt.end_date_time))
        {
            /* Reset the search for each segment */
            query_info->seg_start_time  = db_slot->db_mgmt.start_date_time;
            query_info->seg_end_time    = db_slot->db_mgmt.end_date_time;
            query_info->num_handles     = 0U;
            event_found_status          = MHSI_INT_STATUS_INFO_NOT_FOUND;

            if(query_info->win_end_time <= db_slot->db_mgmt.end_date_time)
            {
                MHSI_QC_LOG_INFO2(("This is the final iteration"));
                flag = false;
            }

            /* Change the start time of the search window based
                on the window start and segment start time */
            if ( query_info->seg_start_time <= query_info->win_start_time )
            {
                start_offset = ( query_info->win_start_time - query_info->seg_start_time);
            }
            else
            {
                start_offset = 0U;
            }

            start_hdl = (query_info->serv_hdl << SERVICE_HDL_INDEX_SHIFT)|start_offset;
            end_hdl = (query_info->serv_hdl << SERVICE_HDL_INDEX_SHIFT) | END_TIME_MASK;
            MHSI_QC_LOG_INFO1(("start_hdl:%u start_offset:%u end_hdl:%u", start_hdl, start_offset, end_hdl));

            /* Lock the database */
            if(MHSI_INT_STATUS_OK != MHSI_QC_LockDBMutex( &(db_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
            else
            {
                mutex_locked = (bool)true;
            }


            /* Prepare the query statement if it is not prepared */
            if(MHSI_INT_STATUS_OK != MHSI_QC_PrepEventStmtEx(
                                        db_slot,
                                        MHSI_QC_QUERY_TYPE_EX_BY_EVENTID_TIME))
            {
                MHSI_QC_LOG_ERROR(("Query Preparation failed."));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }


            /* Bind the elements to the query  */
            db_status = DBENGINE_API_BindInt(
                            db_slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_by_event_id,
                            (int)MHSI_QC_BIND_ELEMENT_1,
                            (int)start_hdl);

            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_1 failed."
                                  "status: %d\n err_msg:%s",db_status,
                                 MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            db_status = DBENGINE_API_BindInt(
                            db_slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_by_event_id,
                            (int)MHSI_QC_BIND_ELEMENT_2,
                            (int)end_hdl);

            if(DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_2 failed."
                                  "status: %d\n err_msg:%s",db_status,
                                 MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            db_status = DBENGINE_API_BindInt(
                            db_slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_by_event_id,
                            (int)MHSI_QC_BIND_ELEMENT_3,
                            (int)int_event_criteria->in_param->event_id);

            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_3 failed."
                                  "status: %d\n err_msg:%s",db_status,
                                 MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            /* Execute the prepared SQL statement */
            if(MHSI_INT_STATUS_OK != MHSI_QC_DB_ExecPrepStmt(
                                        db_slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_by_event_id,
                                        (void*) query_info,
                                        &event_found_status,
                                        (MHSI_QC_DB_PrepStmtCallBack)MHSI_QC_TimeBasedCB))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed. \n"
                                "err_msg:%s",
                                MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }


            /* Unlock the database */
            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                        &(db_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
            else
            {
                mutex_locked = (bool)false;
            }

            if(true == int_event_criteria->extract_last_event)
    	    {
        		for( event_count = 0U;
        		     event_count < query_info->num_handles;
        		     ++event_count )
        		{
        			int_event_criteria->output_events->num_of_results += 1U;
        			if( int_event_criteria->output_events->num_of_results >=
        			   int_event_criteria->event_criteria->num_of_results )
        			{
        			    int_event_criteria->basic_evt_info.start_date_time = query_info->p_evtinfo[event_count].start_time;
        			    int_event_criteria->basic_evt_info.duration = query_info->p_evtinfo[event_count].duration;
        			    int_event_criteria->basic_evt_info.event_id = query_info->p_evtinfo[event_count].event_id;

        			    MHSI_QC_LOG_INFO1(("last event's start time %u, duration %u, event_id: %u",
        			                                int_event_criteria->basic_evt_info.start_date_time,
        			                                int_event_criteria->basic_evt_info.duration,
        			                                int_event_criteria->basic_evt_info.event_id));
        			    status = MHSI_INT_STATUS_OK;
        			    break;
        			}
        		}
    		}
            else if(true == int_event_criteria->extract_events)
            {
                memset(&request_event_info,
                       0,
                       sizeof(request_event_info));

                request_event_info.seg_start_time   = query_info->seg_start_time;
                request_event_info.seg_end_time     = query_info->seg_end_time;

                /* Looping is to be done based on the number of the events and memory available */
                for( event_count = 0U;
                     event_count < query_info->num_handles;
                     ++event_count )
                {

                    /* Only one event */
                    request_event_info.e_handle = query_info->p_evtinfo[event_count].e_handle;

                    int_status = MHSI_QC_RetrieveRequisiteEventInfo( &request_event_info,
                                                    int_event_criteria->event_criteria,
                                                    int_event_criteria->output_events->num_of_results,
                                                    RETRIEVE_EVENT_DB_LOCK_STATE,
                                                    db_slot );
                    if( int_status == MHSI_INT_STATUS_OK )
                    {
                        int_event_criteria->output_events->num_of_results += 1U;

                        if( int_event_criteria->output_events->num_of_results >=
                           int_event_criteria->event_criteria->num_of_results )
                        {
                            MHSI_QC_LOG_INFO1(("Expected Result Collected"));
                            status = MHSI_INT_STATUS_OK;
                            break;
                        }
                    }
                    else if( int_status == MHSI_INT_STATUS_INFO_NOT_FOUND )
                    {
                        MHSI_QC_LOG_INFO1(("Event Not Found"));
                        /* Continue with next events */
                    }
                    else
                    {
                        MHSI_QC_LOG_ERROR(("MHSI_QC_RetrieveRequisiteEventInfo failed."));
                        status = MHSI_INT_STATUS_NOT_OK;
                        break;
                    }
                }
            }
            else
            {
                /* Nothing to do.
                   KW */
            }
           /* UpdateDB will be blocked until result of particular service and
            particular segment is fetched */
            if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(
                                            MHSI_INT_FILE_TYPE_EVENT,
                                            db_slot))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
            else
            {
                db_slot = NULL;
            }

            if(true == int_event_criteria->extract_events || true == int_event_criteria->extract_last_event)
            {
                /* Check the status of MHSI_QC_RetrieveRequisiteEventInfo after sheding DB */
                if ( status != MHSI_INT_STATUS_OK )
                {
                    MHSI_QC_LOG_ERROR(("Failure Occured"));
                    break;
                }
                else if ( int_event_criteria->output_events->num_of_results >=
                           int_event_criteria->event_criteria->num_of_results )
                {
                    /* Search Completed and Expected number of events collected */
                    break;
                }
                else
                {
                    /*nop*/
                }
            }
            else
            {
                if ( MHSI_INT_STATUS_OK == status)
                {
                    int_event_criteria->output_events->num_of_results +=  query_info->num_handles;
                    MHSI_QC_LOG_INFO2(("Total results till now = %d\n",int_event_criteria->output_events->num_of_results));
                }
            }
        }
        else
        {
            if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(
                                            MHSI_INT_FILE_TYPE_EVENT,
                                            db_slot))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
            else
            {
                db_slot = NULL;
            }
        }
    }while(flag);

    if(MHSI_INT_STATUS_OK != status)
    {
        if(int_event_criteria->output_events->num_of_results != 0U )
        {
            status = MHSI_INT_STATUS_PARTIAL;
        }
    }

    if(db_slot)
    {
        if((bool)true == mutex_locked)
        {
            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                &(db_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }

        if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_EVENT, db_slot))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

   MHSI_QC_LOG_FN_EXIT(status);
   return status;
}


/******************************************************************************
 *  Function Name : MHSI_QC_ExtractTimeWindowEx
 *****************************************************************************/
 /*!
 *  @brief          This function fetches event information based on
 *                  time based windows alone
 *
 *
 *  @param[in]         int_event_criteria - parameter which contains input
 *                                          criteria and expected output.
 *
 *  @param[in]          query_info - parameter which has information needed for
 *                                   a query and memory to store the handles
 *
 *  @return             Returns the status of the request as MHSI_INT_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_INT_STATUS_INVALID_PARAMETER - Invalid Parameter Error
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ExtractTimeWindowEx(
                                    MHSI_QC_QUERY_INFO *query_info,
                                    MHSI_INT_EVENT_CRITERIA *int_event_criteria )
{
    SYSTEM_STATUS db_status;
    MHSI_INT_STATUS status;
    MHSI_INT_STATUS int_status;
    MHSI_INT_STATUS event_found_status;
    MHSI_QC_SLOT_CRITERION slot_crit;
    MHSI_QC_DB_SLOT* db_slot;
    bool mutex_locked;
    bool flag;
    uint32_t event_count;
    uint32_t start_hdl;
    uint32_t end_hdl;
    uint32_t start_offset;
    MHSI_QC_COMPLETE_EVENT_REQUEST request_event_info = {0};

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ExtractTimeWindowEx");
    MHSI_QC_LOG_FN_ENTRY();

    status              = MHSI_INT_STATUS_OK;
    db_status           = DBENGINE_API_STATUS_ERROR;
    mutex_locked        = (bool)false;
    flag = true;

    query_info->win_start_time = int_event_criteria->in_param->start_time;
    query_info->win_end_time   = int_event_criteria->in_param->end_time;
    query_info->last_event_id  = 0xFFFFFFFFU;
    query_info->inclusive_start_time = int_event_criteria->in_param->inclusive_start_time;
    query_info->inclusive_end_time = int_event_criteria->in_param->inclusive_end_time;
    db_slot = NULL;

    /* Try to fetch the first DB using date_time criteria. */
    if(query_info->win_start_time != 0U)
    {
        slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_DATE_TIME;
        slot_crit.db_crit.date_time = query_info->win_start_time;
        slot_crit.lang_crit = MHSI_QC_LANG_CRITERION_PREF_LANG;
    }
    else
    {
        slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_INDEX;
        slot_crit.db_crit.file_index = 1U;
    }

    do
    {

        /* Fetch slot based on the selected database */
        db_slot = NULL;

            /*
            * since the function MHSI_CC_IFToQC_GetFile is moved in
            * MHSI_QC_FetchDB so related code is removed from here.
            * MHSI_CC_IFToQC_GetFile is now called from MHSI_QC_CreateSlot
            * which is called from function MHSI_QC_FetchDB.
            */

        if(MHSI_INT_STATUS_OK != (status = MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_EVENT,
                                 &db_slot,
                                 &slot_crit,
                                 (MHSI_CC_FILE_INFO*)NULL)))
        {
            status = MHSI_INT_STATUS_INFO_NOT_FOUND;
            break;
        }

        /* For successive iterations increment index */
        slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_INDEX;
        slot_crit.db_crit.file_index = db_slot->db_mgmt.file_index;
        slot_crit.db_crit.file_index++;

        /* Segement Time exceeds the window timing, so break */
        if(query_info->win_end_time < db_slot->db_mgmt.start_date_time)
        {
            MHSI_QC_LOG_INFO1(("Search Completed across all segment WIN:%u SEG:%u",
                                                    query_info->win_end_time,
                                                    db_slot->db_mgmt.start_date_time));
            status = MHSI_INT_STATUS_OK;
            break;
        }
        /* The duration over which the file spans is checked against
            the bounds of the given time window. */
        else if((query_info->win_end_time >= db_slot->db_mgmt.start_date_time) &&
                (query_info->win_start_time <= db_slot->db_mgmt.end_date_time))
        {

            /* Reset the search for each segment */
            query_info->seg_start_time  = db_slot->db_mgmt.start_date_time;
            query_info->seg_end_time    = db_slot->db_mgmt.end_date_time;
            query_info->num_handles     = 0U;
            event_found_status          = MHSI_INT_STATUS_INFO_NOT_FOUND;

            if(query_info->win_end_time <= db_slot->db_mgmt.end_date_time)
            {
                MHSI_QC_LOG_INFO2(("This is the final iteration"));
                flag = false;
            }

            /* Change the start time of the search window based
                on the window start and segment start time */
            if ( query_info->seg_start_time <= query_info->win_start_time )
            {
                start_offset = ( query_info->win_start_time - query_info->seg_start_time);
            }
            else
            {
                start_offset = 0U;
            }

            start_hdl = (query_info->serv_hdl << SERVICE_HDL_INDEX_SHIFT)|start_offset;
            end_hdl = (query_info->serv_hdl << SERVICE_HDL_INDEX_SHIFT) | END_TIME_MASK;
            MHSI_QC_LOG_INFO1(("start_hdl:%u start_offset:%u end_hdl:%u", start_hdl, start_offset, end_hdl));

            /* Lock the database */
            if(MHSI_INT_STATUS_OK != MHSI_QC_LockDBMutex( &(db_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
            else
            {
                mutex_locked = (bool)true;
            }


            /* Prepare the query statement if it is not prepared */
            if(MHSI_INT_STATUS_OK != MHSI_QC_PrepEventStmtEx(
                                        db_slot,
                                        MHSI_QC_QUERY_TYPE_EX_BY_TIME_WINDOW))
            {
                MHSI_QC_LOG_ERROR(("Query Preparation failed."));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }


            /* Bind the elements to the query */
            db_status = DBENGINE_API_BindInt(
                            db_slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_by_time,
                            (int)MHSI_QC_BIND_ELEMENT_1,
                            (int)start_hdl);

            if (DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_1 failed."
                                  "status: %d\n err_msg:%s",db_status,
                                 MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            db_status = DBENGINE_API_BindInt(
                            db_slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_by_time,
                            (int)MHSI_QC_BIND_ELEMENT_2,
                            (int)end_hdl);

            if(DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_2 failed."
                                  "status: %d\n err_msg:%s",db_status,
                                 MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            /* Execute the prepared SQL statement */
            if(MHSI_INT_STATUS_OK != MHSI_QC_DB_ExecPrepStmt(
                                        db_slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_by_time,
                                        (void*) query_info,
                                        &event_found_status,
                                        (MHSI_QC_DB_PrepStmtCallBack)MHSI_QC_TimeBasedCB))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed. \n"
                                "err_msg:%s",
                                MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }


            /* Unlock the database */
            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                        &(db_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
            else
            {
                mutex_locked = (bool)false;
            }

            if(true == int_event_criteria->extract_last_event)
    	    {
        		for( event_count = 0U;
        		     event_count < query_info->num_handles;
        		     ++event_count )
        		{
        			int_event_criteria->output_events->num_of_results += 1U;
        			if( int_event_criteria->output_events->num_of_results >=
        			   int_event_criteria->event_criteria->num_of_results )
        			{
        			    int_event_criteria->basic_evt_info.start_date_time = query_info->p_evtinfo[event_count].start_time;
        			    int_event_criteria->basic_evt_info.duration = query_info->p_evtinfo[event_count].duration;
        			    int_event_criteria->basic_evt_info.event_id = query_info->p_evtinfo[event_count].event_id;

        			    MHSI_QC_LOG_INFO1(("last event's start time %u, duration %u, event_id: %u",
        			                                int_event_criteria->basic_evt_info.start_date_time,
        			                                int_event_criteria->basic_evt_info.duration,
        			                                int_event_criteria->basic_evt_info.event_id));
        			    status = MHSI_INT_STATUS_OK;
        			    break;
        			}
        		}
    		}
            else if(true == int_event_criteria->extract_events)
            {
                memset(&request_event_info,
                       0,
                       sizeof(request_event_info));

                request_event_info.seg_start_time   = query_info->seg_start_time;
                request_event_info.seg_end_time     = query_info->seg_end_time;

                /* Looping is to be done based on the number of the events and memory available */
                for( event_count = 0U;
                     event_count < query_info->num_handles;
                     ++event_count )
                {

                    /* Only one event */
                    request_event_info.e_handle = query_info->p_evtinfo[event_count].e_handle;


                    int_status = MHSI_QC_RetrieveRequisiteEventInfo( &request_event_info,
                                                    int_event_criteria->event_criteria,
                                                    int_event_criteria->output_events->num_of_results,
                                                    RETRIEVE_EVENT_DB_LOCK_STATE,
                                                    db_slot );
                    if( int_status == MHSI_INT_STATUS_OK )
                    {
                        int_event_criteria->output_events->num_of_results += 1U;

                        if( int_event_criteria->output_events->num_of_results >=
                           int_event_criteria->event_criteria->num_of_results )
                        {
                            MHSI_QC_LOG_INFO1(("Expected Result Collected"));
                            status = MHSI_INT_STATUS_OK;
                            break;
                        }

                    }
                    else if( int_status == MHSI_INT_STATUS_INFO_NOT_FOUND )
                    {
                        MHSI_QC_LOG_INFO1(("Event Not Found"));
                        /* Continue with next events */
                    }
                    else
                    {
                        MHSI_QC_LOG_ERROR(("MHSI_QC_RetrieveRequisiteEventInfo failed."));
                        status = MHSI_INT_STATUS_NOT_OK;
                        break;
                    }
                }
            }
            else
            {
                /* Nothing to do.
                   KW */
            }

           /* UpdateDB will be blocked until result of particular service and
            particular segment is fetched */
            if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(
                                            MHSI_INT_FILE_TYPE_EVENT,
                                            db_slot))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
            else
            {
                db_slot = NULL;
            }

            if ((true == int_event_criteria->extract_events) || (true == int_event_criteria->extract_last_event))
            {
                /* Check the status of MHSI_QC_RetrieveRequisiteEventInfo after sheding DB */
                if ( status != MHSI_INT_STATUS_OK )
                {
                    MHSI_QC_LOG_ERROR(("Failure Occured"));
                    break;
                }
                else if ( int_event_criteria->output_events->num_of_results >=
                           int_event_criteria->event_criteria->num_of_results )
                {
                    /* Search Completed and Expected number of events collected */
                    break;
                }
                else
                {
                    /*nop*/
                }
            }
            else
            {
                if ( MHSI_INT_STATUS_OK == status)
                {
                    int_event_criteria->output_events->num_of_results +=  query_info->num_handles;
                    MHSI_QC_LOG_INFO2(("Total results till now = %d\n",int_event_criteria->output_events->num_of_results));
                }
            }
        }
        else
        {
            if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(
                                            MHSI_INT_FILE_TYPE_EVENT,
                                            db_slot))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
            else
            {
                db_slot = NULL;
            }
        }

    }while(flag);

    if(MHSI_INT_STATUS_OK != status)
    {
        if(int_event_criteria->output_events->num_of_results != 0U )
        {
            status = MHSI_INT_STATUS_PARTIAL;
        }
    }

    if(db_slot)
    {
        if((bool)true == mutex_locked)
        {
            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                &(db_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }

        if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_EVENT, db_slot))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_ExtractBasedOnEventRef
 *****************************************************************************/
 /*!
 *  @brief          This function fetches event information based on EventRef
 *
 *
 *  @param[in]         int_event_criteria - parameter which contains input
 *                                          criteria and expected output.
 *
 *  @return             Returns the status of the request as MHSI_INT_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_INT_STATUS_INVALID_PARAMETER - Invalid Parameter Error
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_ExtractBasedOnEventRef(
                                    const MHSI_INT_EVENT_CRITERIA *int_event_criteria)
{
    SYSTEM_STATUS db_status;
    MHSI_INT_STATUS status;
    MHSI_INT_STATUS int_status;
    MHSI_INT_STATUS event_found_status;
    MHSI_QC_SLOT_CRITERION slot_crit;
    MHSI_QC_DB_SLOT* db_slot;
    bool mutex_locked;
    bool flag;
    uint32_t event_count;
    MHSI_QC_COMPLETE_EVENT_REQUEST request_event_info;
    MHSI_QC_QUERY_INFO query_info;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ExtractBasedOnEventRef");
    MHSI_QC_LOG_FN_ENTRY();

    status              = MHSI_INT_STATUS_OK;
    db_status           = DBENGINE_API_STATUS_ERROR;
    mutex_locked        = (bool)false;
    db_slot             = NULL;
    flag                = true;

    query_info.p_evtinfo        = NULL;
    query_info.win_start_time   = int_event_criteria->in_param->start_time;
    query_info.win_end_time     = int_event_criteria->in_param->end_time;
    query_info.inclusive_start_time = int_event_criteria->in_param->inclusive_start_time;
    query_info.inclusive_end_time = int_event_criteria->in_param->inclusive_end_time;
    query_info.last_event_id    = 0xFFFFFFFFU;
    query_info.max_event_count  = MHSI_MAX_HANDLE_REQUEST_PER_QUERY;

    do
    {
        if(true == int_event_criteria->extract_events)
        {
            /* Memory to store the e_handles from each segment and from each service  */
            query_info.p_evtinfo = (MHSI_QC_EVENT_INFO *)MHSI_QC_MALLOC(
                                                             query_info.max_event_count *
                                                            sizeof(MHSI_QC_EVENT_INFO));
            if ( query_info.p_evtinfo == NULL )
            {
                MHSI_QC_LOG_ERROR(("No Memory to proceed"));
                status = MHSI_API_STATUS_NOT_OK;
                break;
            }
        }

        /* Try to fetch the first DB using date_time criteria. */
        if(query_info.win_start_time != 0U)
        {
            slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_DATE_TIME;
            slot_crit.db_crit.date_time = query_info.win_start_time;
            slot_crit.lang_crit = MHSI_QC_LANG_CRITERION_PREF_LANG;
        }
        else
        {
            slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_INDEX;
            slot_crit.db_crit.file_index = 1U;
        }


        do
        {
            /* Fetch slot based on the selected database */
            db_slot = NULL;

            /*
                * since the function MHSI_CC_IFToQC_GetFile is moved in
                * MHSI_QC_FetchDB so related code is removed from here.
                * MHSI_CC_IFToQC_GetFile is now called from MHSI_QC_CreateSlot
                * which is called from function MHSI_QC_FetchDB.
                */

            if(MHSI_INT_STATUS_OK != MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_EVENT,
                                     &db_slot,
                                     &slot_crit,
                                     (MHSI_CC_FILE_INFO*)NULL))
            {
                status = MHSI_INT_STATUS_INFO_NOT_FOUND;
                break;
            }

            /* For successive iterations increment index */
            slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_INDEX;
            slot_crit.db_crit.file_index = db_slot->db_mgmt.file_index;
            slot_crit.db_crit.file_index++;

            /* Segement Time exceeds the window timing, so break */
            if(query_info.win_end_time < db_slot->db_mgmt.start_date_time)
            {
                MHSI_QC_LOG_INFO1(("Search Completed across Window"));
                status = MHSI_INT_STATUS_OK;
                break;
            }
            /* The duration over which the file spans is checked against
                the bounds of the given time window. */
            else if((query_info.win_end_time >= db_slot->db_mgmt.start_date_time) &&
                    (query_info.win_start_time <= db_slot->db_mgmt.end_date_time))
            {

                /* Reset the search for each segment */
                query_info.seg_start_time   = db_slot->db_mgmt.start_date_time;
                query_info.seg_end_time     = db_slot->db_mgmt.end_date_time;
                query_info.num_handles      = 0U;
                event_found_status          = MHSI_INT_STATUS_INFO_NOT_FOUND;

                if(query_info.win_end_time <= db_slot->db_mgmt.end_date_time)
                {
                    MHSI_QC_LOG_INFO2(("This is the final iteration"));
                    flag = false;
                }

                /* Lock the database */
                if(MHSI_INT_STATUS_OK != MHSI_QC_LockDBMutex( &(db_slot->db_mutex)))
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
                else
                {
                    mutex_locked = (bool)true;
                }


                /* Prepare the query statement if it is not prepared */
                if(MHSI_INT_STATUS_OK != MHSI_QC_PrepEventStmtEx(
                                            db_slot,
                                            MHSI_QC_QUERY_TYPE_EX_GET_EHANDLE_BY_EVENT_REF))
                {
                    MHSI_QC_LOG_ERROR(("Query Preparation failed."));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                /* Bind the elements to the query */
                db_status = DBENGINE_API_BindText(
                                db_slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_by_event_ref,
                                (int)MHSI_QC_BIND_ELEMENT_1,
                                (char*)int_event_criteria->in_param->event_ref,
                                (int)int_event_criteria->in_param->event_ref_len);

                if (DBENGINE_API_STATUS_OK != db_status)
                {
                    MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_1 failed."
                                      "status: %d\n err_msg:%s",db_status,
                                     MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                /* Execute the prepared SQL statement */
                if(MHSI_INT_STATUS_OK != MHSI_QC_DB_ExecPrepStmt(
                                            db_slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_by_event_ref,
                                            (void*) &query_info,
                                            &event_found_status,
                                            (MHSI_QC_DB_PrepStmtCallBack)MHSI_QC_TimeBasedCB))
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed. \n"
                                    "err_msg:%s",
                                    MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }


                /* Unlock the database */
                if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                            &(db_slot->db_mutex)))
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
                else
                {
                    mutex_locked = (bool)false;
                }

                if(true == int_event_criteria->extract_events)
                {
                    memset(&request_event_info,
                           0,
                           sizeof(request_event_info));

                    request_event_info.seg_start_time   = query_info.seg_start_time;
                    request_event_info.seg_end_time     = query_info.seg_end_time;

                    /* Looping is to be done based on the number of the events and memory available */
                    for( event_count = 0U;
                         event_count < query_info.num_handles;
                         ++event_count )
                    {

                        /* Only one event */
                        request_event_info.e_handle = query_info.p_evtinfo[event_count].e_handle;

                        int_status = MHSI_QC_RetrieveRequisiteEventInfo( &request_event_info,
                                                        int_event_criteria->event_criteria,
                                                        int_event_criteria->output_events->num_of_results,
                                                        RETRIEVE_EVENT_DB_LOCK_STATE,
                                                        db_slot );
                        if( int_status == MHSI_INT_STATUS_OK )
                        {
                            int_event_criteria->output_events->num_of_results += 1U;

                            if( int_event_criteria->output_events->num_of_results >=
                               int_event_criteria->event_criteria->num_of_results )
                            {
                                MHSI_QC_LOG_INFO1(("Expected Result Collected"));
                                status = MHSI_INT_STATUS_OK;
                                break;
                            }

                        }
                        else if( int_status == MHSI_INT_STATUS_INFO_NOT_FOUND )
                        {
                            MHSI_QC_LOG_WARN(("Event info not found for e_handle %d. Skip to next event.",request_event_info.e_handle));
                            /* Continue with next events */
                        }
                        else
                        {
                            MHSI_QC_LOG_ERROR(("MHSI_QC_RetrieveRequisiteEventInfo failed."));
                            status = MHSI_INT_STATUS_NOT_OK;
                            break;
                        }
                    }
                }

                /* UpdateDB will be blocked until result of particular service and
                particular segment is fetched */
                if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(
                                                MHSI_INT_FILE_TYPE_EVENT,
                                                db_slot))
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
                else
                {
                    db_slot = NULL;
                }

                if(true == int_event_criteria->extract_events)
                {
                    /* Check the status of MHSI_QC_RetrieveRequisiteEventInfo after sheding DB */
                    if ( status != MHSI_INT_STATUS_OK )
                    {
                        MHSI_QC_LOG_ERROR(("Failure Occured"));
                        break;
                    }
                    else if ( int_event_criteria->output_events->num_of_results >=
                               int_event_criteria->event_criteria->num_of_results )
                    {
                        /* Search Completed and Expected number of events collected */
                        break;
                    }
                    else
                    {
                        /*nop*/
                    }
                }
                else
                {
                    if ( MHSI_INT_STATUS_OK == status)
                    {
                        int_event_criteria->output_events->num_of_results +=  query_info.num_handles;
                        MHSI_QC_LOG_INFO2(("Total results till now = %d\n",int_event_criteria->output_events->num_of_results));
                    }
                }
            }
            else
            {
                if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(
                                                MHSI_INT_FILE_TYPE_EVENT,
                                                db_slot))
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
                else
                {
                    db_slot = NULL;
                }
            }

        }while(flag);

    }while(false);

    if(db_slot)
    {
        if((bool)true == mutex_locked)
        {
            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                &(db_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }

        if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_EVENT, db_slot))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    if ( int_event_criteria->output_events->num_of_results != 0U )
    {
        if(int_event_criteria->output_events->num_of_results <
                     int_event_criteria->event_criteria->num_of_results )
        {
            MHSI_LOG_WARN(("Requested %d events, available %d events",
                           int_event_criteria->event_criteria->num_of_results,
                           int_event_criteria->output_events->num_of_results));
            status = MHSI_INT_STATUS_PARTIAL;
        }
        else
        {
            status = MHSI_INT_STATUS_OK;
        }
        int_event_criteria->output_events->event_results =
        (MHSI_API_EVENT_RESULT *)int_event_criteria->event_criteria->memory_chunk;
    }
    else
    {
        status = MHSI_INT_STATUS_INFO_NOT_FOUND;
    }


    if ( query_info.p_evtinfo != NULL )
    {
        MHSI_QC_FREE(query_info.p_evtinfo);
        query_info.p_evtinfo = NULL;
    }

   MHSI_QC_LOG_FN_EXIT(status);
   return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_ExtractBasedOnTVACRID
 *****************************************************************************/
 /*!
 *  @brief          This function fetches event information based on CONTENT REF
 *
 *
 *  @param[in]         int_event_criteria - parameter which contains input
 *                                          criteria and expected output.
 *
 *  @return             Returns the status of the request as MHSI_INT_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_INT_STATUS_INVALID_PARAMETER - Invalid Parameter Error
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_ExtractBasedOnContentRef(
                                    const MHSI_INT_EVENT_CRITERIA *int_event_criteria)
{
    SYSTEM_STATUS db_status;
    MHSI_INT_STATUS status;
    MHSI_INT_STATUS int_status;
    MHSI_INT_STATUS event_found_status;
    MHSI_QC_SLOT_CRITERION slot_crit;
    MHSI_QC_DB_SLOT* db_slot;
    bool mutex_locked;
    bool flag;
    uint32_t event_count;
    MHSI_QC_COMPLETE_EVENT_REQUEST request_event_info;
    MHSI_QC_QUERY_INFO query_info;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ExtractBasedOnContentRef");
    MHSI_QC_LOG_FN_ENTRY();

    status              = MHSI_INT_STATUS_OK;
    db_status           = DBENGINE_API_STATUS_ERROR;
    mutex_locked        = (bool)false;
    flag                = true;

    query_info.win_start_time   = int_event_criteria->in_param->start_time;
    query_info.win_end_time     = int_event_criteria->in_param->end_time;
    query_info.inclusive_start_time = int_event_criteria->in_param->inclusive_start_time;
    query_info.inclusive_end_time = int_event_criteria->in_param->inclusive_end_time;
    query_info.last_event_id    = 0xFFFFFFFFU;
    query_info.max_event_count  = MHSI_MAX_HANDLE_REQUEST_PER_QUERY;
    query_info.p_evtinfo        = NULL;
    db_slot = NULL;

    do
    {
        if(true == int_event_criteria->extract_events)
        {
            /* Memory to store the e_handles from each segment and from each service  */
            query_info.p_evtinfo = (MHSI_QC_EVENT_INFO *)MHSI_QC_MALLOC(
                                                             query_info.max_event_count *
                                                            sizeof(MHSI_QC_EVENT_INFO));
            if ( query_info.p_evtinfo == NULL )
            {
                MHSI_QC_LOG_ERROR(("No Memory to proceed"));
                status = MHSI_API_STATUS_NOT_OK;
                break;
            }
        }

        /* Try to fetch the first DB using date_time criteria. */
        if(query_info.win_start_time != 0U)
        {
            slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_DATE_TIME;
            slot_crit.db_crit.date_time = query_info.win_start_time;
            slot_crit.lang_crit = MHSI_QC_LANG_CRITERION_PREF_LANG;
        }
        else
        {
            slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_INDEX;
            slot_crit.db_crit.file_index = 1U;
        }

        do
        {

            /* Fetch slot based on the selected database */
            db_slot = NULL;

            /*
            * since the function MHSI_CC_IFToQC_GetFile is moved in
            * MHSI_QC_FetchDB so related code is removed from here.
            * MHSI_CC_IFToQC_GetFile is now called from MHSI_QC_CreateSlot
            * which is called from function MHSI_QC_FetchDB.
            */

            if(MHSI_INT_STATUS_OK != (status = MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_EVENT,
                                     &db_slot,
                                     &slot_crit,
                                     (MHSI_CC_FILE_INFO*)NULL)))
            {
                status = MHSI_INT_STATUS_INFO_NOT_FOUND;
                break;
            }

            /* For successive iterations increment index */
            slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_INDEX;
            slot_crit.db_crit.file_index = db_slot->db_mgmt.file_index;
            slot_crit.db_crit.file_index++;


            /* Segement Time exceeds the window timing, so break */
            if(query_info.win_end_time < db_slot->db_mgmt.start_date_time)
            {
                MHSI_QC_LOG_INFO1(("Search Completed across Window"));
                status = MHSI_INT_STATUS_OK;
                break;
            }
            /* The duration over which the file spans is checked against
                the bounds of the given time window. */
            else if((query_info.win_end_time >= db_slot->db_mgmt.start_date_time) &&
                    (query_info.win_start_time <= db_slot->db_mgmt.end_date_time))
            {

                /* Reset the search for each segment */
                query_info.seg_start_time   = db_slot->db_mgmt.start_date_time;
                query_info.seg_end_time     = db_slot->db_mgmt.end_date_time;
                query_info.num_handles      = 0U;
                event_found_status          = MHSI_INT_STATUS_INFO_NOT_FOUND;

                if(query_info.win_end_time <= db_slot->db_mgmt.end_date_time)
                {
                    MHSI_QC_LOG_INFO2(("This is the final iteration"));
                    flag = false;
                }

                /* Lock the database */
                if(MHSI_INT_STATUS_OK != MHSI_QC_LockDBMutex( &(db_slot->db_mutex)))
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
                else
                {
                    mutex_locked = (bool)true;
                }


                /* Prepare the query statement if it is not prepared */
                if(MHSI_INT_STATUS_OK != MHSI_QC_PrepEventStmtEx(
                                            db_slot,
                                            MHSI_QC_QUERY_TYPE_EX_GET_EHANDLE_BY_CONTENT_REF))
                {
                    MHSI_QC_LOG_ERROR(("Query Preparation failed."));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                /* Bind the elements to the query */
                db_status = DBENGINE_API_BindText(
                                db_slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_by_content_ref,
                                (int)MHSI_QC_BIND_ELEMENT_1,
                                (char*)int_event_criteria->in_param->content_ref,
                                (int)int_event_criteria->in_param->content_ref_len);

                if (DBENGINE_API_STATUS_OK != db_status)
                {
                    MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_1 failed."
                                      "status: %d\n err_msg:%s",db_status,
                                     MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                /* Execute the prepared SQL statement */
                if(MHSI_INT_STATUS_OK != MHSI_QC_DB_ExecPrepStmt(
                                            db_slot->prep_stmt.evt_prep_stmt.prep_stmt_ex_get_by_content_ref,
                                            (void*) &query_info,
                                            &event_found_status,
                                            (MHSI_QC_DB_PrepStmtCallBack)MHSI_QC_TimeBasedCB))
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed. \n"
                                    "err_msg:%s",
                                    MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                /* Unlock the database */
                if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                            &(db_slot->db_mutex)))
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
                else
                {
                    mutex_locked = (bool)false;
                }

                if(true == int_event_criteria->extract_events)
                {
                    memset(&request_event_info,
                           0,
                           sizeof(request_event_info));

                    request_event_info.seg_start_time   = query_info.seg_start_time;
                    request_event_info.seg_end_time     = query_info.seg_end_time;

                    /* Looping is to be done based on the number of the events and memory available */
                    for( event_count = 0U;
                         event_count < query_info.num_handles;
                         ++event_count )
                    {
                        /* Only one event */
                        request_event_info.e_handle = query_info.p_evtinfo[event_count].e_handle;

                        int_status = MHSI_QC_RetrieveRequisiteEventInfo( &request_event_info,
                                                        int_event_criteria->event_criteria,
                                                        int_event_criteria->output_events->num_of_results,
                                                        RETRIEVE_EVENT_DB_LOCK_STATE,
                                                        db_slot );
                        if( int_status == MHSI_INT_STATUS_OK )
                        {
                            int_event_criteria->output_events->num_of_results += 1U;

                            if( int_event_criteria->output_events->num_of_results >=
                               int_event_criteria->event_criteria->num_of_results )
                            {
                                MHSI_QC_LOG_INFO1(("Expected Result Collected"));
                                status = MHSI_INT_STATUS_OK;
                                break;
                            }

                        }
                        else if( int_status == MHSI_INT_STATUS_INFO_NOT_FOUND )
                        {
                            MHSI_QC_LOG_INFO1(("Event Not Found"));
                            /* Continue with next events */
                        }
                        else
                        {
                            MHSI_QC_LOG_ERROR(("MHSI_QC_RetrieveRequisiteEventInfo failed."));
                            status = MHSI_INT_STATUS_NOT_OK;
                            break;
                        }
                    }
                }

               /* UpdateDB will be blocked until result of particular service and
                particular segment is fetched */
                if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(
                                                MHSI_INT_FILE_TYPE_EVENT,
                                                db_slot))
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
                else
                {
                    db_slot = NULL;
                }

            if(true == int_event_criteria->extract_events)
            {
               /* Check the status of MHSI_QC_RetrieveRequisiteEventInfo after sheding DB */
                if ( status != MHSI_INT_STATUS_OK )
                {
                    MHSI_QC_LOG_ERROR(("Failure Occured"));
                    break;
                }
                else if ( int_event_criteria->output_events->num_of_results >=
                           int_event_criteria->event_criteria->num_of_results )
                {
                    /* Search Completed and Expected number of events collected */
                    break;
                }
                else
                {
                    /*nop*/
                }
            }
            else
            {
                if ( MHSI_INT_STATUS_OK == status)
                {
                    int_event_criteria->output_events->num_of_results +=  query_info.num_handles;
                    MHSI_QC_LOG_INFO2(("Total results till now = %d\n",int_event_criteria->output_events->num_of_results));
                }
            }

            }
            else
            {
                if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(
                                                MHSI_INT_FILE_TYPE_EVENT,
                                                db_slot))
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
                else
                {
                    db_slot = NULL;
                }
            }

        }while(flag);

    }while(false);

    if(db_slot)
    {
        if((bool)true == mutex_locked)
        {
            if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                &(db_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }

        if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_EVENT, db_slot))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    if ( int_event_criteria->output_events->num_of_results != 0U )
    {
        if(int_event_criteria->output_events->num_of_results <
                     int_event_criteria->event_criteria->num_of_results )
        {
            MHSI_LOG_WARN(("Requested %d events, available %d events",
                           int_event_criteria->event_criteria->num_of_results,
                           int_event_criteria->output_events->num_of_results));
            status = MHSI_INT_STATUS_PARTIAL;
        }
        else
        {
            status = MHSI_INT_STATUS_OK;
        }
        int_event_criteria->output_events->event_results =
        (MHSI_API_EVENT_RESULT *)int_event_criteria->event_criteria->memory_chunk;
    }
    else
    {
        status = MHSI_INT_STATUS_INFO_NOT_FOUND;
    }


    if ( query_info.p_evtinfo != NULL )
    {
        MHSI_QC_FREE(query_info.p_evtinfo);
        query_info.p_evtinfo = NULL;
    }

   MHSI_QC_LOG_FN_EXIT(status);
   return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_TimeBasedCB
 *****************************************************************************/
 /*!
 *  @brief          This function is the SQL callback invoked on executing
 *                  the given query.
 *
 *
 *  @param[in]      pArg - parameter passed to the callback at the onset of
 *                         execution of the SQL statement.
 *  @param[in]      argc - is the number of columns retrieved per record.
 *  @param[in]      str_val - an array of character pointers to string values
 *                            retrieved from the record.
 *  @param[in]      str_len - an array of integer pointers to lengths of the
 *                            string values in str_val.
 *  @param[in]      int_val - an array of integer pointers to integral values
 *                            retrieved from the record.
 *  @param[out]     results - a count of the number of records retrieved.
 *
 *
 *  @return             Returns status '0' as sought by SQLite.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_TimeBasedCB(
                                            void* p_arg,
                                            int32_t argc,
                                            const char** str_val,
                                            const int32_t* str_len,
                                            const int32_t* int_val,
                                            void* results)
{
    uint32_t duration;
    uint32_t event_id;
    uint32_t start_time;
    uint32_t c_handle;
    uint32_t e_handle;
    uint32_t num_handles;

    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_EVENT_INFO *p_evtinfo;
    MHSI_QC_QUERY_INFO *query_info;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_TimeBasedCB");
    MHSI_QC_LOG_FN_ENTRY();

    /*
     * SELECT E.e_handle,E.c_handle,E.duration,E.event_id FROM Event AS E
     * WHERE ( for any condition );
     */

    str_val = str_val;
    str_len = str_len;

    if((p_arg != NULL) && (argc == (int32_t)MHSI_QC_RESULT_ELEMENT_4) )
    {
        query_info = (MHSI_QC_QUERY_INFO *)p_arg;
        num_handles = (query_info->num_handles);
        p_evtinfo = query_info->p_evtinfo;

        e_handle = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_0];
        c_handle = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_1];
        duration = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_2];
        event_id = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_3];

        MHSI_QC_COMPUTE_START_TIME(
                            start_time,
                            e_handle,
                            query_info->seg_start_time,
                            duration)

        if (event_id != query_info->last_event_id)
        {
            query_info->last_event_id = event_id;
            MHSI_QC_LOG_INFO1(("query_info->win_end_time %u,query_info->win_start_time%u start_time %u,(start_time+duration) %u ",
                                query_info->win_end_time,query_info->win_start_time,
                                start_time,(start_time+duration)));

            /* borderline events should be included (win_end_time = start_time of event) */
             if((query_info->win_end_time > start_time)&&
               (query_info->win_start_time <= (start_time+duration)))
            {
                /* Only for the first & last element in search */
                if(((query_info->win_start_time > start_time)&&(!query_info->inclusive_start_time))||
                (((start_time+duration) > query_info->win_end_time)&&(!query_info->inclusive_end_time)))
                {
                    MHSI_QC_LOG_INFO1(("flag is false so this result should not be included"));
                }
                else
                {
                    if(NULL != p_evtinfo)
                    {
                        p_evtinfo[num_handles].e_handle = e_handle;
                        p_evtinfo[num_handles].c_handle = c_handle;
                        p_evtinfo[num_handles].event_id = event_id;
                        p_evtinfo[num_handles].start_time = start_time;
		    	        p_evtinfo[num_handles].duration = duration;
                    }
                    query_info->num_handles += 1U;

                    *(MHSI_INT_STATUS *)results = MHSI_INT_STATUS_OK;

                    MHSI_QC_LOG_INFO1(("EHand: %u CHand: %u Dur: %u EvID: %u Start:%u",
                                                                    e_handle,
                                                                    c_handle,
                                                                    duration,
                                                                    event_id,
                                                                    start_time));
                }

            }
            /* Start time is great than window end time */
            else if (start_time > query_info->win_end_time )
            {
                *(MHSI_INT_STATUS *)results = MHSI_INT_STATUS_NOT_OK;
                status = MHSI_INT_STATUS_NOT_OK;
            }
            else
            {
                /*nop*/
            }

        }
        else
        {
            MHSI_QC_LOG_INFO1(("OverLapping Event: EHand: %u CHand: %u Dur: %u EvID: %u Start:%u",
                                                            e_handle,
                                                            c_handle,
                                                            duration,
                                                            event_id,
                                                            start_time));
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_ExtractBasedOnGroupID
 *****************************************************************************/
 /*!
 *  @brief          This function fetches event information based on
 *                  given GroupID, UPID, TimeWindow Combination.
 *
 *  @param[in]         int_event_criteria - parameter which contains input
 *                                          criteria and expected output.
 *
 *  @return             Returns the status of the request as MHSI_INT_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_INT_STATUS_INVALID_PARAMETER - Invalid Parameter Error
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_ExtractBasedOnGroupID(
                                    const MHSI_INT_EVENT_CRITERIA *int_event_criteria)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_EX_GROUP_REQUEST group_request;
    MHSI_QC_IN_PARAM_INFO *in_param = NULL;
    MHSI_QC_COMPLETE_EVENT_REQUEST *temp_e_handles = NULL;
    uint32_t num_of_results = 0U;
    uint32_t loop_index = 0U;
    MHSI_QC_DB_MGMT *db_info = NULL;
    uint32_t num_db_info = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ExtractBasedOnGroupID");
    MHSI_QC_LOG_FN_ENTRY();

    memset(&group_request,0x00,sizeof(MHSI_QC_EX_GROUP_REQUEST));
    int_event_criteria->output_events->num_of_results = 0U;
    int_event_criteria->output_events->event_results = NULL;
    in_param = int_event_criteria->in_param;

    if ( in_param->param_bit_info &
                ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_I_UNIQUE_PROGRAM_ID) )
    {
        /*
         * It is assumed that only UPID search is invalid. So UPID search is
         * valid within a given GroupID, or GroupID & TimeWindow.
         */
        if ( in_param->param_bit_info &
                (( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_A_START_TIME)|
                ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_I_START_TIME)))
        {
            group_request.request_type = MHSI_QC_EX_GROUP_REQUEST_TYPE_GID_UPID_TIME_WINDOW;
        }
        else
        {
            group_request.request_type = MHSI_QC_EX_GROUP_REQUEST_TYPE_GID_UPID;
        }
    }
    /* GroupID and TimeWindow Combination */
    else if ( in_param->param_bit_info &
                (( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_I_START_TIME)|
                ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_A_START_TIME)))
    {
        group_request.request_type = MHSI_QC_EX_GROUP_REQUEST_TYPE_GID_TIME_WINDOW;
    }
    else /* Only GroupID */
    {
        group_request.request_type = MHSI_QC_EX_GROUP_REQUEST_TYPE_GID;
    }

    group_request.group_id = in_param->group_id;
    group_request.num_of_e_handles = int_event_criteria->event_criteria->num_of_results;
    group_request.start_offset = int_event_criteria->event_criteria->start_offset;
    group_request.window_start_time = in_param->start_time;
    group_request.window_end_time = in_param->end_time;
    group_request.upid = in_param->upid;
    group_request.evt_db_info = NULL;
    group_request.num_db_info = 0U;

    if(false == int_event_criteria->extract_events)
    {
        group_request.num_of_e_handles = MHSI_MAX_HANDLE_REQUEST_PER_QUERY;
    }

     /* Fetch slots based upon given time window to check their availability before proceeding further */
    if (MHSI_QC_EX_GROUP_REQUEST_TYPE_GID_TIME_WINDOW == group_request.request_type)
    {
        status = MHSI_QC_FetchEventDBInfo(in_param->start_time,
                                         in_param->end_time,
                                         &num_db_info,
                                         &db_info);

        if (MHSI_INT_STATUS_OK == status)
        {
            group_request.evt_db_info = db_info;
            group_request.num_db_info = num_db_info;
        }
    }

    if (MHSI_INT_STATUS_OK == status)
    {
        /* have to allocate memory temporarily for storing e_handles */
        temp_e_handles = MHSI_QC_MALLOC(group_request.num_of_e_handles *
                                        sizeof(MHSI_QC_COMPLETE_EVENT_REQUEST));

        if (temp_e_handles != NULL)
        {
            memset(temp_e_handles, 0, (group_request.num_of_e_handles *
                                        sizeof(MHSI_QC_COMPLETE_EVENT_REQUEST)));

            int_event_criteria->output_events->num_of_results = 0U;

            status = MHSI_QC_GetEHandleForGivenGIDUPID(&group_request,
                                                       temp_e_handles,
                                                       (uint8_t *)&num_of_results);

            if(false == int_event_criteria->extract_events)
            {
                int_event_criteria->output_events->num_of_results = num_of_results;
                status = MHSI_INT_STATUS_OK;
            }
            else
            {
                for ( loop_index = 0U; loop_index < num_of_results; loop_index++ )
                {

                    status = MHSI_QC_RetrieveRequisiteEventInfo(
                                                (temp_e_handles + loop_index),
                                                int_event_criteria->event_criteria,
                                                loop_index,
                                                RETRIEVE_EVENT_DB_FETCH_STATE,
                                                NULL );

                    if (status == MHSI_INT_STATUS_INFO_NOT_FOUND)
                    {
                        MHSI_QC_LOG_INFO1(("Event Not Found"));
                        /* Continue with next events */
                    }
                    else if (status == MHSI_INT_STATUS_OK)
                    {
                        int_event_criteria->output_events->num_of_results += 1U;
                    }
                    else
                    {
                        MHSI_QC_LOG_ERROR(("Extract Event Failed, %u", status));
                        break;
                    }
                }
            }

            if ( int_event_criteria->output_events->num_of_results != 0U )
            {
                if(int_event_criteria->output_events->num_of_results <
                             int_event_criteria->event_criteria->num_of_results )
                {
                    MHSI_LOG_WARN(("Requested %d events, available %d events",
                                   int_event_criteria->event_criteria->num_of_results,
                                   int_event_criteria->output_events->num_of_results));
                    status = MHSI_INT_STATUS_PARTIAL;
                }
                else
                {
                    status = MHSI_INT_STATUS_OK;
                }
                int_event_criteria->output_events->event_results =
                (MHSI_API_EVENT_RESULT *)int_event_criteria->event_criteria->memory_chunk;
            }
            else
            {
                status = MHSI_INT_STATUS_INFO_NOT_FOUND;
            }
            MHSI_QC_FREE(temp_e_handles);
        }
        else
        {
            MHSI_QC_LOG_ERROR(("Malloc for %d bytes failed",(group_request.num_of_e_handles *
                                        sizeof(MHSI_QC_COMPLETE_EVENT_REQUEST))));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    if (NULL != db_info)
    {
        MHSI_QC_FREE(db_info);
        db_info = NULL;
    }

    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_GetEventsForGivenSeriesIDList
 *****************************************************************************/
 /*!
 *  @brief          This function fetches event handles for the given Series ID
 *                  list.
 *
 *  @param[in]      group_request - necessary group related information.
 *  @param[in]      series_list - list of Series IDs for which events are extracted.
 *  @param[in]      num_series - number of series_ids in series_list
 *  @param[out]     num_events - number of events retrieved
 *  @param[out]     res_e_handle - e_handle list retrieved.
 *
 *  @return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_GetEventsForGivenSeriesIDList(
                                        MHSI_QC_EX_GROUP_REQUEST *group_request,
                                        MHSI_QC_COMPLETE_EVENT_REQUEST *res_e_handle,
                                        uint32_t *series_list,
                                        uint32_t num_series,
                                        uint32_t *num_events)
{
    uint32_t loop_var;
    uint32_t total_events = 0U;
    uint32_t temp_event_count = 0U;
    uint32_t req_events;
    bool terminate_loop = false;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetEventsForGivenSeriesIDList");
    MHSI_QC_LOG_FN_ENTRY();

    *num_events = 0U;
    series_list = series_list;

    req_events = group_request->num_of_e_handles;

    for(loop_var = 0U; loop_var < num_series ; loop_var++)
    {
        MHSI_QC_LOG_INFO1(("Get events for series ID: %u", series_list[loop_var]));

        /* Continue if number of events retrieved are less than expected */
        if(total_events < req_events)
        {
            group_request->group_id = series_list[loop_var];

            /* Get event handles for given Series */
            status = MHSI_QC_GetEHandleForGivenGIDUPID(group_request,
                                                       &res_e_handle[total_events],
                                                       (uint8_t *)&temp_event_count);
            if(MHSI_INT_STATUS_OK == status)
            {
                total_events += temp_event_count;
                group_request->num_of_e_handles -= temp_event_count;
                temp_event_count = 0U;
            }
            else
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_GetEHandleForGivenGIDUPID failed for series ID: %u", series_list[loop_var]));
                status = MHSI_INT_STATUS_NOT_OK;
                terminate_loop = true;
            }
        }
        else
        {
            MHSI_QC_LOG_INFO1(("Got all events. Total : %u", total_events));
            terminate_loop = true;
        }

        if(terminate_loop)
        {
            break;
        }
    }

    MHSI_QC_LOG_INFO1(("Total events: %u", total_events));
    *num_events = total_events;

    return status;
}


/******************************************************************************
 *  Function Name : MHSI_QC_ExtractBasedOnShowID
 *****************************************************************************/
 /*!
 *  @brief          This function fetches event information based on
 *                  given ShowID and TimeWindow Combination.
 *
 *  @param[in]         int_event_criteria - parameter which contains input
 *                                          criteria and expected output.
 *
 *  @return             Returns the status of the request as MHSI_INT_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_INT_STATUS_INVALID_PARAMETER - Invalid Parameter Error
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_ExtractBasedOnShowID(
                                    const MHSI_INT_EVENT_CRITERIA *int_event_criteria)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_IN_PARAM_INFO *in_param = NULL;
    uint32_t loop_index = 0U;
    uint32_t series_list[MHSI_QC_MAX_GROUP_ASSOCIATIONS_PERMISSIBLE + 1U] = {0U}; /* Total number of child groups possible + Show group */
    uint32_t num_series = 0U;
    uint32_t num_events = 0U;
    MHSI_QC_COMPLETE_EVENT_REQUEST *temp_e_handles = NULL;
    MHSI_QC_EX_GROUP_REQUEST group_request;
    MHSI_QC_DB_MGMT *db_info = NULL;
    uint32_t num_db_info = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ExtractBasedOnShowID");
    MHSI_QC_LOG_FN_ENTRY();

    memset(&group_request,0x00,sizeof(MHSI_QC_EX_GROUP_REQUEST));
    int_event_criteria->output_events->num_of_results = 0U;
    int_event_criteria->output_events->event_results = NULL;
    in_param = int_event_criteria->in_param;

    /* GroupID and TimeWindow Combination */
    if ( in_param->param_bit_info &
                (( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_I_START_TIME)|
                ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_A_START_TIME)))
    {
        group_request.request_type = MHSI_QC_EX_GROUP_REQUEST_TYPE_GID_TIME_WINDOW;
    }
    else /* Only GroupID */
    {
        group_request.request_type = MHSI_QC_EX_GROUP_REQUEST_TYPE_GID;
    }

    group_request.group_id = in_param->group_id;
    group_request.num_of_e_handles = int_event_criteria->event_criteria->num_of_results;
    group_request.start_offset = int_event_criteria->event_criteria->start_offset;
    group_request.window_start_time = in_param->start_time;
    group_request.window_end_time = in_param->end_time;
    group_request.upid = in_param->upid;
    group_request.evt_db_info = NULL;

    if(false == int_event_criteria->extract_events)
    {
        group_request.num_of_e_handles = MHSI_MAX_HANDLE_REQUEST_PER_QUERY;
    }

    /* Fetch slots based upon given time window to check their availability before proceeding further */
    if (MHSI_QC_EX_GROUP_REQUEST_TYPE_GID_TIME_WINDOW == group_request.request_type)
    {
        status = MHSI_QC_FetchEventDBInfo(in_param->start_time,
                                         in_param->end_time,
                                         &num_db_info,
                                         &db_info);

        if (MHSI_INT_STATUS_OK == status)
        {
            group_request.evt_db_info = db_info;
            group_request.num_db_info = num_db_info;
        }
    }

    if(status == MHSI_INT_STATUS_OK)
    {
        /* Get all series IDs of a perticular show */
        status = MHSI_QC_GetSeriesIDListForGivenShow(in_param->show_id,
                                                     series_list,
                                                     &num_series);

        series_list[num_series] = in_param->show_id;
        num_series++;

        /* have to allocate memory temporarily for storing e_handles */
        temp_e_handles = MHSI_QC_MALLOC(group_request.num_of_e_handles *
                                        sizeof(MHSI_QC_COMPLETE_EVENT_REQUEST));

        if(temp_e_handles != NULL )
        {
            memset(temp_e_handles,
                   0,
                   (group_request.num_of_e_handles *
                                        sizeof(MHSI_QC_COMPLETE_EVENT_REQUEST)));

            /* Get all event handles of a perticular show (in given time window) */
            status = MHSI_QC_GetEventsForGivenSeriesIDList(&group_request,
                                                      temp_e_handles,
                                                      series_list,
                                                      num_series,
                                                      &num_events);
            if(status == MHSI_INT_STATUS_OK)
            {
                if(false == int_event_criteria->extract_events)
                {
                    int_event_criteria->output_events->num_of_results = num_events;
                    status = MHSI_INT_STATUS_OK;
                }
                else
                {
                    for ( loop_index = 0U; loop_index < num_events; loop_index++ )
                    {
                        /* Get requested event info of event handles retrieved */
                        status = MHSI_QC_RetrieveRequisiteEventInfo(
                                                    (temp_e_handles + loop_index),
                                                    int_event_criteria->event_criteria,
                                                    loop_index,
                                                    RETRIEVE_EVENT_DB_FETCH_STATE,
                                                    NULL );

                        if (status == MHSI_INT_STATUS_INFO_NOT_FOUND)
                        {
                            MHSI_QC_LOG_WARN(("Event %u not Found",temp_e_handles[loop_index].e_handle));
                            /* Continue with next events */
                        }
                        else if (status == MHSI_INT_STATUS_OK)
                        {
                            int_event_criteria->output_events->num_of_results += 1U;
                        }
                        else
                        {
                            MHSI_QC_LOG_ERROR(("Extract Event %u Failed with status %u",temp_e_handles[loop_index].e_handle, status));
                            break;
                        }
                    }
                }

                if ( status == MHSI_INT_STATUS_OK )
                {
                    if ( int_event_criteria->output_events->num_of_results != 0U )
                    {
                        if(true == int_event_criteria->extract_events)
                        {
                            int_event_criteria->output_events->event_results =
                            (MHSI_API_EVENT_RESULT *)int_event_criteria->event_criteria->memory_chunk;
                        }
                    }
                    else
                    {
                        status = MHSI_INT_STATUS_INFO_NOT_FOUND;
                    }
                }
            }
            else
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_GetEventsForGivenSeriesIDList Failed."));
            }

            MHSI_QC_FREE(temp_e_handles);
        }
        else
        {
            MHSI_QC_LOG_ERROR(("Malloc for %d bytes failed",((group_request.num_of_e_handles + group_request.start_offset) *
                                        sizeof(MHSI_QC_COMPLETE_EVENT_REQUEST))));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }
    else if (status == MHSI_INT_STATUS_INFO_NOT_FOUND)
    {
        MHSI_QC_LOG_INFO1(("Info not found for show id %u",in_param->show_id));
    }
    else
    {
        MHSI_QC_LOG_WARN(("MHSI_QC_GetSeriesIDListForGivenShow Failed for show id %u",in_param->show_id));
    }

    if (NULL != db_info)
    {
        MHSI_QC_FREE(db_info);
        db_info = NULL;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}





/******************************************************************************
 *  Function Name : MHSI_QC_StringNICompare
 *****************************************************************************/
 /*!
 *  @brief          This function compares two string irrespective of case.
 *
 *  @param[in]         str1 - Input string to be compared
 *
 *  @param[in]         str2 - Input string to be compared
 *
 *  @param[in]         length - Maximum length to be compared other than string
 *                                 length
 *
 *  @return            Returns the status as bool.
 *                          possible values are
 *                          true - string matches.
 *                          false - string doesnt match.
 *
 *  @pre               MHSI was initialized and ready.
 *
 *  @post              MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
bool MHSI_QC_StringNICompare( const char *str1, const char *str2, uint32_t length )
{
    uint32_t loop_index = 0U;
    bool break_flag = true;

    while(length > loop_index)
    {
        if ( tolower((int)str1[loop_index]) != tolower((int)str2[loop_index]) )
        {
            break_flag = false;
            break;
        }
        /* Not equal would have been checked previous condition,
           Any null termination would do the rest */
        if( str1[loop_index] == NULL_TERMINATOR )
        {
            break_flag = true;
            break;
        }

        ++loop_index;
    }

    return break_flag;
}

/******************************************************************************
 *  Function Name : MHSI_QC_GetEvtSchemaRequiredFields
 *****************************************************************************/
 /*!
 *  @brief          This function retrieves the required fields to be decoded from
 *                  Event BinXML as requested by client (through request parameters).
 *
 *  @param[in]      request_fields - Fields requested (MHSI_API_EVENT_REQUEST_FIELDS)
 *
 *  @param[out]     required_fields - Fields to be decoded from event BinXML
 *
 *
 *****************************************************************************/
static void MHSI_QC_GetEvtSchemaRequiredFields(MHSI_API_EVENT_REQUEST_FIELDS request_fields,
                                               MHSI_QC_EVT_SCHEMA_FIELD *required_fields)
{
    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetEvtSchemaRequiredFields");
    MHSI_QC_LOG_FN_ENTRY();

    *required_fields = 0U;

    if (request_fields & MHSI_API_EVENT_REQUEST_FIELDS_RECORD_REPLAY)
    {
        *required_fields |= MHSI_QC_EVT_SCHEMA_FIELD_REC_REPLAY;
    }
    if (request_fields & MHSI_API_EVENT_REQUEST_FIELDS_PURCHASE_INFO)
    {
        *required_fields |= MHSI_QC_EVT_SCHEMA_FIELD_PURCHASE;
    }
    if (request_fields & MHSI_API_EVENT_REQUEST_FIELDS_AUDIO_TYPE)
    {
        *required_fields |= MHSI_QC_EVT_SCHEMA_FIELD_AUDIO;
    }
    if (request_fields & MHSI_API_EVENT_REQUEST_FIELDS_SUBTITLE_TYPE)
    {
        *required_fields |= MHSI_QC_EVT_SCHEMA_FIELD_SUBTITLE;
    }
    if (request_fields & MHSI_API_EVENT_REQUEST_FIELDS_COPY_CONTROL_TYPE)
    {
        *required_fields |= MHSI_QC_EVT_SCHEMA_FIELD_COPY_CTRL;
    }
    if (request_fields & MHSI_API_EVENT_REQUEST_FIELDS_CA_INFO)
    {
        *required_fields |= MHSI_QC_EVT_SCHEMA_FIELD_CA_INFO;
    }
    if (request_fields & MHSI_API_EVENT_REQUEST_FIELDS_IPPV_PRODUCT_ID)
    {
        *required_fields |= MHSI_QC_EVT_SCHEMA_FIELD_IPPV;
    }

    MHSI_QC_LOG_INFO1(("Required fields from Event BinXML: 0x%X", *required_fields));
    MHSI_QC_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MHSI_QC_GetContentSchemaRequiredFields
 *****************************************************************************/
 /*!
 *  @brief          This function retrieves the required fields to be decoded from
 *                  Content BinXML as requested by client (through request parameters).
 *
 *  @param[in]      request_fields - Fields requested (MHSI_API_EVENT_REQUEST_FIELDS)
 *
 *  @param[out]     required_fields - Fields to be decoded from content BinXML
 *
 *
 *****************************************************************************/
static void MHSI_QC_GetContentSchemaRequiredFields(MHSI_API_EVENT_REQUEST_FIELDS request_fields,
                                                   MHSI_QC_CONT_SCHEMA_FIELD *required_fields)
{
    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetContentSchemaRequiredFields");
    MHSI_QC_LOG_FN_ENTRY();

    *required_fields = 0U;

    if (request_fields & MHSI_API_EVENT_REQUEST_FIELDS_PARENTAL_RATING)
    {
        *required_fields |= MHSI_QC_CONT_SCHEMA_FIELD_GENRE_RATING;
    }
    if ((request_fields & MHSI_API_EVENT_REQUEST_FIELDS_GROUP_INFO) ||
        (request_fields & MHSI_API_EVENT_REQUEST_FIELDS_SERIES_INFO))
    {
        *required_fields |= MHSI_QC_CONT_SCHEMA_FIELD_GROUP;
    }
    if (request_fields & MHSI_API_EVENT_REQUEST_FIELDS_CONTENT_FLAGS)
    {
        *required_fields |= MHSI_QC_CONT_SCHEMA_FIELD_FLAGS;
    }
    if ((request_fields & MHSI_API_EVENT_REQUEST_FIELDS_IMAGE_DIMENSION) ||
        (request_fields & MHSI_API_EVENT_REQUEST_FIELDS_IMAGE_URI))
    {
        *required_fields |= MHSI_QC_CONT_SCHEMA_FIELD_MEDIA_LIST;
    }
    if(request_fields & MHSI_API_EVENT_REQUEST_FIELDS_MARKETING_MESSAGE)
    {
        *required_fields |= MHSI_QC_CONT_SCHEMA_FIELD_DESCR;
    }

    MHSI_QC_LOG_INFO1(("Required fields from Content BinXML: 0x%X", *required_fields));
    MHSI_QC_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/******************************************************************************
*  Function Name : MHSI_API_GetLastEventResultWithOffset
*****************************************************************************/
/*!
*  @brief              This interface will fetch the last event among the search results.
*                      Search shall be based upon "input criteria" and "number of events expected" provided by caller.
*                      If there are no sufficient result as expected (i.e. not as "number of expected result") then the
*                      last event from the result set shall be returned else the Nth event based upon "number of event
*                      expected" shall be returned ignoring all further results.
*                      MHSI shall not perform any explicit ordering on the result set, the results shall be same as returned by
*                      SQL Query therefore finding last event shall be just through iterating over results.
*                      This is NOT supported for search based upon group id, event ref, content ref or show id.
*
*  @param[in]          event_criteria - various input filters to request
*                                       for result count.
*  @param[out]         basic_evt_info - basic event information for the last event in
*                                       the search result.
*  @param[out]         offset         - offset of the event in the result set.
*
*
*  @return             Returns the status of the request as MHSI_API_STATUS.
*                          possible values are
*                          MHSI_API_STATUS_OK - Request executed successfully.
*                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
*                          MHSI_API_STATUS_INFO_NOT_FOUND - Information not found.
*                          MHSI_API_STATUS_FEATURE_NOT_SUPPORTED - if input parameters is one among below
*                                 MHSI_API_IN_PARAM_TYPE_I_GROUP_ID,
*                                 MHSI_API_IN_PARAM_TYPE_S_EVENT_EVENT_REF,
*                                 MHSI_API_IN_PARAM_TYPE_S_EVENT_CONTENT_REF,
*                                 MHSI_API_IN_PARAM_TYPE_I_SHOW_ID.
*
*  @pre                MHSI was initialized and ready.
*                      MHSI_API_SCHEDULE_INFO_NOTIFICATION_EXTENDED_INFO_AVAILABLE
*                      has been received for group queries to be made.
*
*****************************************************************************/
MHSI_API_STATUS MHSI_API_GetLastEventResultWithOffset (
                            const MHSI_API_INPUT_EVENT_EX *event_criteria,
                            MHSI_API_EVENT_BASIC_INFO *basic_evt_info,
                            uint16_t *offset)
{
    MHSI_API_STATUS          status;

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_GetLastEventResultWithOffset");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_LockApiMutex();

    status = MHSI_QC_GetEventResultsCount(true,event_criteria,basic_evt_info,offset);

    MHSI_UnlockApiMutex();

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/******************************************************************************
 *  Function Name : MHSI_QC_GetEventResultsCount
 *****************************************************************************/
 /*!
 *  @brief              This is an internal API which will fetch the number of actual
 *                      results available for a given set of input filters and the basic event properties
 *                      for the last event in that search results (if requested so)
 *
 *  @param[in]         extract_last_event - True if last event basic properties to be retrieved
 *
 *  @param[in]         event_criteria - Input criteria for retrieving result count.
 *
 *  @param[out]        basic_evt_info - basic properties of last event (if extract_last_event = true)
 *
 *  @param[out]        result_count - result count.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_API_STATUS_INFO_NOT_FOUND - Information not found.
 *
 *  @pre                MHSI was initialized and ready.
 *                      MHSI_API_SCHEDULE_INFO_NOTIFICATION_EXTENDED_INFO_AVAILABLE
 *                      has been received for group queries to be made.
 *
 *****************************************************************************/
static MHSI_API_STATUS MHSI_QC_GetEventResultsCount(bool extract_last_event,
                            const MHSI_API_INPUT_EVENT_EX *event_criteria,
                            MHSI_API_EVENT_BASIC_INFO *basic_evt_info,
                            uint16_t *result_count)
{
    MHSI_API_STATUS status;
    MHSI_INT_STATUS int_status;
    MHSI_INT_EVENT_CRITERIA int_event_criteria = {0};
    MHSI_API_OUTPUT_EVENT_EX output_events;    /*!< Output param bag information */
    MHSI_QC_IN_PARAM_INFO in_param;
    uint32_t param_bit_info;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetEventResultsCount");
    MHSI_QC_LOG_FN_ENTRY();

    status          = MHSI_API_STATUS_OK;
    int_status      = MHSI_INT_STATUS_OK;

    output_events.num_of_results       = 0U;
    output_events.event_results        = NULL;

    do
    {
        if(g_mhsi_initialized != true)
        {
            MHSI_QC_LOG_ERROR(("MHSI is not Initialized"));
            status = MHSI_API_STATUS_UNINTIALIZED;
            break;
        }

        if( event_criteria == NULL )
        {
            MHSI_QC_LOG_ERROR(("Invalid Parameter"));
            status = MHSI_API_STATUS_INVALID_PARAMETER;
            break;
        }

        int_event_criteria.event_criteria   = (MHSI_API_INPUT_EVENT_EX *)event_criteria;
        int_event_criteria.output_events    = &output_events;
        int_event_criteria.in_param         = &in_param;
        int_event_criteria.extract_events   = false;
        int_event_criteria.extract_last_event = extract_last_event;

        if( MHSI_INT_STATUS_OK != MHSI_QC_ParseInputParamBag( &in_param,
                                            event_criteria->in_param_bag,
                                            event_criteria->num_of_params ))
        {
            MHSI_QC_LOG_ERROR(("Error in Parsing Param Bag"));
            int_status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        param_bit_info = in_param.param_bit_info;

        /* Filters for group id, event ref, content ref and show Id are not supported for API
           MHSI_API_GetLastEventResultWithOffset */
        if ((true == extract_last_event) &&
            (( param_bit_info & ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_I_GROUP_ID )) ||
             ( param_bit_info & ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_S_EVENT_EVENT_REF )) ||
             ( param_bit_info & ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_S_EVENT_CONTENT_REF )) ||
             ( param_bit_info & ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_I_SHOW_ID ))
            ))
        {
            MHSI_QC_LOG_WARN(("Input parameter not support for this API"));
            int_status = MHSI_INT_STATUS_FEATURE_NOT_SUPPORTED;
            break;
        }

        param_bit_info &= ~( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_I_CURRENCY_ID );
        param_bit_info &= ~( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_S_ISO_CURRENCY_CODE );
        param_bit_info &= ~( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_S_ISO_COUNTRY_CODE );
        param_bit_info &= ~( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_S_ISO_LANGUAGE_CODE );
        param_bit_info &= ~( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_A_SERVICE_FLAGS );
        param_bit_info &= ~( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_A_GENRE );

        if( param_bit_info &
                ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_I_EVENT_ID ))
        {
            int_status = MHSI_QC_ExtractBasedOnTimeEventID(&int_event_criteria);
        }
        else if ( param_bit_info &
                ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_I_GROUP_ID ))
        {
            int_status = MHSI_QC_ExtractBasedOnGroupID(&int_event_criteria);
        }
        else if ( param_bit_info &
                ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_S_EVENT_EVENT_REF))
        {
            int_status = MHSI_QC_ExtractBasedOnEventRef(&int_event_criteria);
        }
        else if ( param_bit_info &
                ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_S_EVENT_CONTENT_REF))
        {
            int_status = MHSI_QC_ExtractBasedOnContentRef(&int_event_criteria);
        }
        else if(( param_bit_info &
                ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_I_SHOW_ID)))
        {
            int_status = MHSI_QC_ExtractBasedOnShowID(&int_event_criteria);
        }
        else if ( param_bit_info &
                (( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_I_START_TIME )|
                ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_A_START_TIME )|
                ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_I_END_TIME)|
                ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_A_END_TIME)))
        {
            int_status = MHSI_QC_ExtractBasedOnTimeEventID(&int_event_criteria);
        }
        else
        {
            /* nop. */
        }
    }while(false);

    switch ( int_status )
    {
        case MHSI_INT_STATUS_OK:
        case MHSI_INT_STATUS_PARTIAL:
        {
            status = MHSI_API_STATUS_OK;
            *result_count = (uint16_t)output_events.num_of_results;
            if (true == extract_last_event)
            {
                basic_evt_info->duration = int_event_criteria.basic_evt_info.duration;
                basic_evt_info->start_date_time = int_event_criteria.basic_evt_info.start_date_time;
                basic_evt_info->event_id = int_event_criteria.basic_evt_info.event_id;

                MHSI_QC_LOG_INFO2(("Total results  = %d, last event's start time = %u, duration = %u",output_events.num_of_results, basic_evt_info->start_date_time, basic_evt_info->duration));
            }
        }
        break;

        case MHSI_INT_STATUS_INFO_NOT_FOUND:
        {
            status = MHSI_API_STATUS_INFO_NOT_FOUND;
        }
        break;

        case MHSI_INT_STATUS_FEATURE_NOT_SUPPORTED:
        {
            status = MHSI_API_STATUS_FEATURE_NOT_SUPPORTED;
        }
        break;

        default:
        {
            status = MHSI_API_STATUS_NOT_OK;

        }
        break;
    }

    MHSI_QC_CleanupInputParams(&in_param);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

#ifdef DIAG_DEBUG

MHSI_INT_STATUS MHSI_DEBUG_EventInfo(
                                const MHSI_INT_EVT_CONT_INFO *evt_cont_info,
                                MHSI_INT_STATUS status )
{
    char tmp_dump[200];

    MHSI_QC_DECLARE_FUNCTION("MHSI_DEBUG_EventInfo");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_QC_LOG_INFO1(("EvtID:%u Dur:%u Gen:%X Flag:%X ",
                                    evt_cont_info->event_id,
                                    evt_cont_info->duration,
                                    evt_cont_info->genre_rating,
                                    evt_cont_info->flags ));

    if (evt_cont_info->event_ref_len > 0U )
    {
        strncpy(tmp_dump,
                (const char*)evt_cont_info->event_ref,
                (size_t)evt_cont_info->event_ref_len);
        tmp_dump[evt_cont_info->event_ref_len] = NULL_TERMINATOR;
        MHSI_QC_LOG_INFO1(("EVENT REF=> %s %u",tmp_dump,evt_cont_info->event_ref_len));
    }

    if (evt_cont_info->content_ref_len > 0U )
    {
        strncpy(tmp_dump,
                (const char *)evt_cont_info->content_ref,
                (size_t)evt_cont_info->content_ref_len);
        tmp_dump[evt_cont_info->content_ref_len] = NULL_TERMINATOR;
        MHSI_QC_LOG_INFO1(("CONTENT REF=> %s %u",tmp_dump,evt_cont_info->content_ref_len));
    }

    MHSI_QC_LOG_FN_EXIT(status);

    return status;
}

uint32_t MHSI_DEBUG_OutParamBagEachEvent(
                                    MHSI_API_EVENT_RESULT *event_results )

{
    MHSI_API_OUT_PARAM_BAG_PARAMETER *output_param_bag;
    uint32_t param_count;
    uint32_t length,event_count;
    uint32_t count;
    uint32_t num_of_results = 1U;
    char tmp_dump[360];

    MHSI_QC_DECLARE_FUNCTION("MHSI_DEBUG_OutParamBagEachEvent");
    MHSI_QC_LOG_FN_ENTRY();


    for ( event_count = 0U; event_count< num_of_results; ++event_count)
    {
        event_results =&(event_results[event_count]);
        MHSI_QC_LOG_INFO1(("\nEvent Count: %u",event_count));

        for ( param_count = 0U; param_count< event_results->num_of_result_params; ++param_count )
        {
            MHSI_QC_LOG_INFO1(("Param Count: %u",param_count));
            output_param_bag = &(event_results->result_param_bag[param_count]);

            if(output_param_bag->validity == MHSI_API_PARAMETER_VALIDITY_VALID)
            {
                /* ===== Basic Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_EVENT_BASIC_INFO )
                {
                    MHSI_API_OUT_PARAM_EVENT_BASIC_INFO *op_basic_info;

                    op_basic_info = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;

                    MHSI_QC_LOG_INFO1(("EvtID:%u StartTime: %u Dur:%u Flag:%X Genre:%X SubGenre:%X NID:%u TS:%u ServID:%u",
                                op_basic_info->event_id,
                                op_basic_info->start_date_time,
                                op_basic_info->duration,
                                op_basic_info->flags,
                                op_basic_info->genre,
                                op_basic_info->sub_genre,
                                op_basic_info->sref.network_id,
                                op_basic_info->sref.ts_id,
                                op_basic_info->sref.service_id));
                }

                  /* ===== Event Title Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_EVENT_TITLE )
                {
                    SYSTEMSTRING_Handle string = output_param_bag->element.string_data.string_element.system_string;
                    uint8_t title[MHSI_MAX_EVT_DESCR_LEN] = {0};
                    uint32_t byteLength = 0U;
                    uint32_t actualLength = 0U;

                    if(SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_GetByteLength(string, SYSTEMSTRING_ENCODING_UNCHANGED, &byteLength))
                    {
                        if(0U != byteLength)
                        {
                            if(SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_GetBytes(string, SYSTEMSTRING_ENCODING_UNCHANGED, byteLength, &actualLength, title))
                            {
                                MHSI_QC_LOG_INFO1(("Event Title => %.65s",title));
                            }
                            else
                            {
                                MHSI_QC_LOG_ERROR(("SYSTEMSTRING_GetBytes failed"));
                            }
                        }
                    }
                    else
                    {
                        MHSI_QC_LOG_ERROR(("SYSTEMSTRING_GetByteLength failed"));
                    }
                }

                /* ===== Synopsis Information ==== */
                if (( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_EVENT_SYNOPSIS ) ||
                    ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_EVENT_MARKETING_MSG ))
                {
                    SYSTEMSTRING_Handle string = output_param_bag->element.string_data.string_element.system_string;
                    uint8_t synopsis[MHSI_MAX_EVT_DESCR_LEN] = {0};
                    uint32_t byteLength = 0U;
                    uint32_t actualLength = 0U;

                    if(SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_GetByteLength(string, SYSTEMSTRING_ENCODING_UNCHANGED, &byteLength))
                    {
                        if(0U != byteLength)
                        {
                            if((SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_GetBytes(string, SYSTEMSTRING_ENCODING_UNCHANGED, byteLength, &actualLength, synopsis))
                                && NULL != synopsis)
                            {
                                if( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_EVENT_SYNOPSIS )
                                {
                                    MHSI_QC_LOG_INFO1(("Synopsis => %.255s",synopsis));
                                }
                                else
                                {
                                    MHSI_QC_LOG_INFO1(("Marketing Message => %.255s",synopsis));
                                }
                            }
                            else
                            {
                                MHSI_QC_LOG_ERROR(("SYSTEMSTRING_GetBytes failed"));
                            }
                        }
                    }
                    else
                    {
                        MHSI_QC_LOG_ERROR(("SYSTEMSTRING_GetByteLength failed"));
                    }
                }
                                 /* ===== Parental Rating Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_PARENTAL_RATING )
                {
                    MHSI_API_OUT_PARAM_PARENTAL_RATING *op_parental_rating;
                    MHSI_API_PARENTAL_RATING  *par_rating;

                    op_parental_rating = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;

                    MHSI_QC_LOG_INFO1(("Parental Count %u \n",op_parental_rating->num_of_parental_ratings));
                    for ( count=0U; count< op_parental_rating->num_of_parental_ratings; ++count)
                    {
                        par_rating = &(op_parental_rating->par_rating[count]);
                        MHSI_QC_LOG_INFO1(("Parental Value=>%X",par_rating->parental_rating));
                        MHSI_QC_LOG_INFO1(("Country:%c%c%c ",
                                           par_rating->country_code[0],
                                           par_rating->country_code[1],
                                           par_rating->country_code[2]));
                        MHSI_QC_LOG_INFO1(("Adult Flag=>%u",par_rating->is_adult));
                    }
                }

                /* ===== Record Replay Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_RECORD_REPLAY )
                {
                    MHSI_API_OUT_PARAM_RECORD_REPLAY *op_record_info;

                    op_record_info = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;

                    MHSI_QC_LOG_INFO1(("Record=>%X Replay:%X",op_record_info->record,op_record_info->replay));
                }

                /* ===== Purchase Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_PURCHASE_INFO )
                {
                    MHSI_API_OUT_PARAM_PURCHASE_INFO *op_purchase_info;
                    MHSI_API_PRICE_INFO  *purchase_info;

                    op_purchase_info = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;

                     MHSI_QC_LOG_INFO1(("Price Count = %u \n",op_purchase_info->num_of_price_info));
                    for ( count=0U; count< op_purchase_info->num_of_price_info; ++count)
                    {
                        purchase_info = &(op_purchase_info->price_information[count]);
                        MHSI_QC_LOG_INFO1(("Curr Id = %d",purchase_info->currency_id));

                        MHSI_QC_LOG_INFO1(("Curr Code = %c%c%c",purchase_info->currency_code[0],
                                                                purchase_info->currency_code[1],
                                                                purchase_info->currency_code[2]));

                        MHSI_QC_LOG_INFO1(("Price = %d",purchase_info->price_mantissa));
                        MHSI_QC_LOG_INFO1(("Exp Delta = %d",purchase_info->price_exponent_delta));
                    }
                }

                /* ===== Group Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_GROUP_INFO )
                {
                    MHSI_API_OUT_PARAM_GROUP_INFO *op_group_info;
                    MHSI_API_GROUP_INFO_EX *group_info;

                    op_group_info = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;

                    MHSI_QC_LOG_INFO1(("PID=>%u Exp:%u",op_group_info->upid,
                                                          op_group_info->upid_expiration_time));

                    for ( count=0U; count< op_group_info->n_groups; ++count)
                    {
                        group_info = &(op_group_info->group_info[count]);
                        MHSI_QC_LOG_INFO1(("Time=>%u ID:%u Type:%u",group_info->group_expiration_time,
                                                              group_info->group_id,
                                                              group_info->group_type));
                    }
                }

                /* ===== Audio Type Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_AUDIO_TYPE )
                {
                    MHSI_API_OUT_PARAM_AUDIO_TYPE *op_audio_info;
                    MHSI_API_AUDIO_INFO *audio_info;

                    op_audio_info = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;

                    MHSI_QC_LOG_INFO1(("Audio Count %u \n",op_audio_info->num_of_audio_types));
                    for ( count=0U; count< op_audio_info->num_of_audio_types; ++count)
                    {
                        audio_info = &(op_audio_info->audio_type[count]);
                        MHSI_QC_LOG_INFO1(("Audio Value=>%u",audio_info->audio_value));
                        MHSI_QC_LOG_INFO1(("Language:%c%c%c ",
                                           audio_info->language[0],
                                           audio_info->language[1],
                                           audio_info->language[2]));

                    }
                }

                /* ===== Subtitle Type Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_SUBTITLE_TYPE )
                {
                    MHSI_API_OUT_PARAM_SUBTITLE_TYPE *op_subtitle_info;
                    MHSI_API_SUBTITLE_INFO *subtitle_info;

                    op_subtitle_info = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;

                    MHSI_QC_LOG_INFO1(("SubTitle Count %u \n",op_subtitle_info->num_of_subtitle_types));
                    for ( count=0U; count< op_subtitle_info->num_of_subtitle_types; ++count)
                    {
                        subtitle_info = &(op_subtitle_info->subtitle_type[count]);
                        MHSI_QC_LOG_INFO1(("Subtitle Value=>%u",subtitle_info->subtitle_value));
                        MHSI_QC_LOG_INFO1(("Language:%c%c%c ",
                                           subtitle_info->language[0],
                                           subtitle_info->language[1],
                                           subtitle_info->language[2]));
                    }
                }

                /* ===== Content Flags Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_CONTENT_FLAGS )
                {
                    MHSI_API_OUT_PARAM_CONTENT_FLAGS *op_content_flag;

                    op_content_flag = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;

                    MHSI_QC_LOG_INFO1(("ContentFlag=>%X",op_content_flag->content_flags));
                }

                /* ===== Copy Control Type Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_COPY_CONTROL_TYPE )
                {
                    MHSI_API_OUT_PARAM_COPY_CONTROL_TYPE *op_copy_info;

                    op_copy_info = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;

                    MHSI_QC_LOG_INFO1(("CopyContent=>%X",op_copy_info->copy_control_type));
                }


                /* ===== EVENT REF Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_EVENT_REF )
                {
                    MHSI_API_OUT_PARAM_EVENT_REF *op_event_ref;

                    op_event_ref = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;

                    if ( length )
                    {
                        strncpy(tmp_dump,
                                (const char *)op_event_ref->event_ref,
                                (size_t)op_event_ref->event_ref_length);
                        tmp_dump[op_event_ref->event_ref_length] = 0;
                        MHSI_QC_LOG_INFO1(("EVENT REF=> %.71s Len=>%u",tmp_dump,op_event_ref->event_ref_length));
                    }
                }


                /* ===== CONTENT REF Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_CONTENT_REF )
                {
                    MHSI_API_OUT_PARAM_CONTENT_REF *op_content_ref;

                    op_content_ref = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;

                    if ( length )
                    {
                        strncpy(tmp_dump,
                                (const char *)op_content_ref->content_ref,
                                (size_t)op_content_ref->content_ref_length);
                        tmp_dump[op_content_ref->content_ref_length] = 0;
                        MHSI_QC_LOG_INFO1(("CONTENT REF=>%.71s Len=>%u",tmp_dump,op_content_ref->content_ref_length));
                    }

                }


                /* ===== CA or NASP Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_CA_INFO )
                {
                    MHSI_API_OUT_PARAM_CA_INFO *op_ca_info;

                    op_ca_info = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;

                    if ( length )
                    {
                        MHSI_QC_LOG_INFO1(("CA=>%s Len=>%u",op_ca_info->ca_info,op_ca_info->ca_info_length));
                    }
                }


                /* ===== IPPV Product ID Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_IPPV_PRODUCT_ID )
                {
                    MHSI_API_OUT_PARAM_IPPV_PRODUCT_ID *op_ippv_pid;

                    op_ippv_pid = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;
                    if ( length  )
                    {
                        MHSI_QC_LOG_INFO1(("IPPV=>%.100s Len=>%u",op_ippv_pid->ippv_product_id,op_ippv_pid->ippv_pid_length));
                    }
                }

                /* ===== Series Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_SERIES_INFO)
                {
                    MHSI_API_OUT_PARAM_SERIES_INFO *op_series_info;

                    op_series_info = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;
                    if ( length  )
                    {
                        MHSI_QC_LOG_INFO1(("Season-number: %u Episode-number: %u",
                                            op_series_info->season_num,
                                            op_series_info->episode_num));
                    }
                }

                if (output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_ALTERNATIVE_TYPE)
                {
                    switch( (MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE)output_param_bag->element.int_value)
                    {
                        case MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_SHARED:
                            MHSI_QC_LOG_INFO1(("Alternative Type: Shared"));
                            break;
                        case MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_EQUIVALENT:
                            MHSI_QC_LOG_INFO1(("Alternative Type: Equivalent"));
                            break;
                        case MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_SD:
                            MHSI_QC_LOG_INFO1(("Alternative Type: Alternate-SD"));
                            break;
                        case MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_HD:
                            MHSI_QC_LOG_INFO1(("Alternative Type: Alternate-HD"));
                            break;
                        case MHSI_API_OUT_PARAM_ALTERNATIVE_TYPE_ALTERNATE_3D:
                            MHSI_QC_LOG_INFO1(("Alternative Type: Alternate-3D"));
                            break;
                        default:
                            MHSI_QC_LOG_INFO1(("Alternative Type: Undefined (%u)",output_param_bag->element.int_value));
                            break;
                    }
                }
            }
        }
    }

    MHSI_QC_LOG_FN_EXIT(0);
    return (uint32_t)event_results->num_of_result_params;
}

MHSI_INT_STATUS MHSI_DEBUG_InputParamBag(
                                const MHSI_QC_IN_PARAM_INFO *in_param,
                                MHSI_INT_STATUS status )
{
    uint8_t count;

    MHSI_QC_DECLARE_FUNCTION("MHSI_DEBUG_InputParamBag");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_QC_LOG_INFO1(("Time Start:%u Time End:%u ",
                       in_param->start_time,
                       in_param->end_time ));

    if ( in_param->event_id != 0U )
    {
        MHSI_QC_LOG_INFO1(("EventID:%u ",
                           in_param->event_id ));
    }

    if ( in_param->iso_country[0] != NULL_TERMINATOR )
    {
        MHSI_QC_LOG_INFO1(("Country:%c%c%c ",
                           in_param->iso_country[0],
                           in_param->iso_country[1],
                           in_param->iso_country[2]));
    }

    if ( in_param->iso_lang[0] != NULL_TERMINATOR )
    {
        MHSI_QC_LOG_INFO1(("Language:%c%c%c ",
                           in_param->iso_lang[0],
                           in_param->iso_lang[1],
                           in_param->iso_lang[2]));
    }

    if ( in_param->iso_currency[0] != NULL_TERMINATOR )
    {
        MHSI_QC_LOG_INFO1(("Currency:%c%c%c ",
                           in_param->iso_currency[0],
                           in_param->iso_currency[1],
                           in_param->iso_currency[2]));
    }

    if ( in_param->event_ref != NULL )
    {
        MHSI_QC_LOG_INFO1(("EVENT REF:%.71s ",
                           in_param->event_ref));
    }

    if ( in_param->content_ref != NULL )
    {
        MHSI_QC_LOG_INFO1(("CONTENT REF:%.71s ",
                           in_param->content_ref));
    }

    MHSI_QC_LOG_INFO1(("Currency ID:%u", in_param->currency_id));

    MHSI_QC_LOG_INFO1(("Group ID:%u", in_param->group_id));

    MHSI_QC_LOG_INFO1(("UPID ID:%u", in_param->upid));

    MHSI_QC_LOG_INFO1(("Service Count:%u", in_param->num_of_service_refs));

    MHSI_QC_LOG_INFO1(("Service Group ID :%u", in_param->service_group_id));

    if (in_param->service_references != NULL)
    {
        for ( count=0U; count < in_param->num_of_service_refs; ++count )
        {
            MHSI_QC_LOG_INFO1(("Service ID: %u TS ID: %u NW ID: %u",
                               in_param->service_references[count].service_id,
                               in_param->service_references[count].ts_id,
                               in_param->service_references[count].network_id));
        }
    }

    if ( in_param->service_keys != NULL )
    {
        for ( count=0U; count < in_param->num_of_service_refs; ++count )
        {
            MHSI_QC_LOG_INFO1(("Service Key:%u", in_param->service_keys[count]));
        }
    }

    if ( in_param->show_id != 0U )
    {
        MHSI_QC_LOG_INFO1(("ShowID: %u ", in_param->show_id ));
    }


    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

#endif /* #ifdef DIAG_DEBUG */

