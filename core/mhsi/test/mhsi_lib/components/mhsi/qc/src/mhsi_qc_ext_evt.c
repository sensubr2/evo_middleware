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
*  Task/Module Name            : Event Extractor / Query Controller
*  File Name                   : mhsi_qc_ext_evt.c
*  Author                      : KANNAN VELLAIAH
*  Originated                  : 07Apr2014
*
*  Description                 : This source file implements the functinality
*                                to extract event information.
*
******************************************************************************/
/* ANSI Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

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
#include "systemconfig.h"
#include "systemstring.h"

/* API Includes  */
#include "binxml_api.h"
#include "apimhsi.h"
#include "dbengine_api.h"

/* MHSI Includes */
#include "mhsi_internal.h"
#include "mhsi_memman.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_qc_internal.h"
#include "mhsi_log.h"
#include "mhsi_qc_binxml_hlpr.h"
#include "apimhsi_ext_evnt.h"
#include "mhsi_qc_ext_evt.h"

/* Event DB Queries */

static char gs_mhsi_qc_ext_event_query_by_time[] =
                    "SELECT "
                    "E.e_handle, "
                    "E.event_id, "
                    "E.duration, "
                    "E.genre_rating, "
                    "E.flags,"
                    "E.binxml_fragment, "
                    "C.binxml_fragment, "
                    "E.c_handle "
                    "FROM Event AS E, Content AS C "
                    "WHERE (E.e_handle > :ST_KEY AND E.e_handle < :END_KEY) AND E.c_handle = C.c_handle;";


static char gs_mhsi_qc_ext_event_query_by_ehandle[] =
                            "SELECT "
                            "E.e_handle, "
                            "E.event_id, "
                            "E.duration, "
                            "E.genre_rating, "
                            "E.flags,"
                            "E.binxml_fragment, "
                            "C.binxml_fragment, "
                            "E.c_handle "
                            "FROM Event AS E, Content AS C "
                            "WHERE E.e_handle=:A AND E.c_handle=C.c_handle;";

static char gs_mhsi_qc_ext_event_query_by_time_ex[] =
                            "SELECT "
                            "E.e_handle, "
                            "E.event_id, "
                            "E.duration, "
                            "E.genre_rating, "
                            "E.flags,"
                            "E.binxml_fragment, "
                            "C.binxml_fragment, "
                            "E.c_handle "
                            "FROM Event AS E, Content AS C "
                            "WHERE (E.e_handle > :ST_KEY AND E.e_handle < :END_KEY) AND E.c_handle = C.c_handle;";


static MHSI_QC_QUERY gs_mhsi_qc_ext_event_query[]=
{
    {
        (uint32_t)MHSI_QC_QUERY_TYPE_EVENT_EXT_UNDEF,
        NULL
    },
    {
        (uint32_t)MHSI_QC_QUERY_TYPE_EVENT_EXT_BY_EHANDLE,
        gs_mhsi_qc_ext_event_query_by_ehandle
    },
    {
        (uint32_t)MHSI_QC_QUERY_TYPE_EVENT_EXT_BY_TIME_HANDLE,
        gs_mhsi_qc_ext_event_query_by_time
    },
    {
        (uint32_t)MHSI_QC_QUERY_TYPE_EVENT_EXT_BY_TIME_HANDLE_EX,
        gs_mhsi_qc_ext_event_query_by_time_ex
    }
};

/*!
 *  @brief  Macro for maximum ehandles available per service and per segment.
 */
#define MHSI_MAX_HANDLE_REQUEST_PER_QUERY           (1000U)

extern bool	g_mhsi_initialized;

static MHSI_INT_STATUS MHSI_QC_ValidateMemoryRequirements (
                            MHSI_QC_INT_PARAM_INFO_EXT      *qc_in_param,
                            const MHSI_API_INPUT_EVENT_EXT  *intput_ext_event );

static MHSI_INT_STATUS MHSI_QC_ValidateInputParameter(
                            const MHSI_API_INPUT_EVENT_EXT *intput_ext_event, 
                            MHSI_API_OUTPUT_EVENT_EXT      *output_events );


static MHSI_INT_STATUS MHSI_QC_ExtendEventInfoCB(
                                            void* p_arg,
                                            int32_t argc,
                                            const char** str_val,
                                            const int32_t* str_len,
                                            const int32_t* int_val,
                                            void* results);

static MHSI_INT_STATUS MHSI_QC_ExtendEventTimeWindowCB(
                                            void* p_arg,
                                            int32_t argc,
                                            const char** str_val,
                                            const int32_t* str_len,
                                            const int32_t* int_val,
                                            void* results);

static MHSI_INT_STATUS MHSI_QC_ExtractEventInfo(MHSI_QC_INT_QUERY_EVENT_INFO_EXT *query_info);

static MHSI_INT_STATUS MHSI_QC_ExtractEventInfoBasedOnTimeWindow(
                        MHSI_QC_INT_QUERY_INFO_EXT *query_info,
                        MHSI_QC_INT_EVENT_CRITERIA_EXT *int_event_criteria );


static MHSI_INT_STATUS MHSI_QC_ExtractEventInfoBasedOnTime(
                            MHSI_QC_INT_EVENT_CRITERIA_EXT *int_event_criteria );

static MHSI_INT_STATUS MHSI_QC_ExtractEventBasedOn_eHandle(
                            const MHSI_QC_INT_EVENT_REQUEST_EXT *request,
                            MHSI_INT_EVT_CONT_INFO_EXT *evt_cont_info,
                            MHSI_QC_INT_EVENT_CRITERIA_EXT  *int_event_criteria );

static MHSI_INT_STATUS MHSI_QC_ParseInputParamBagExt(
                            MHSI_QC_INT_PARAM_INFO_EXT *in_param,
                            MHSI_API_IN_PARAM *in_param_bag,
                            uint8_t num_of_params);

static MHSI_INT_STATUS MHSI_QC_ComputeSingleOutputParamSize(
                            const MHSI_QC_INT_PARAM_INFO_EXT *in_param,
                            const MHSI_API_RESULT_PARAM_TYPE_EXT request_fields,
                            uint32_t *memory_size,
                            uint16_t *op_param_count);

static MHSI_INT_STATUS MHSI_QC_ExtractRequisiteEventInfoCB(
                                            void* p_arg,
                                            int32_t argc,
                                            const char** str_val,
                                            const int32_t* str_len,
                                            const int32_t* int_val,
                                            void* result);

static void MHSI_QC_GetContentSchemaFields(
                    MHSI_API_EVENT_REQUEST_FIELDS_EXT request_fields,
                    MHSI_QC_CONT_SCHEMA_FIELD *required_fields);

static void MHSI_QC_GetEvtSchemaFields(
                    MHSI_API_EVENT_REQUEST_FIELDS_EXT request_fields,
                    MHSI_QC_EVT_SCHEMA_FIELD *required_fields);

static MHSI_INT_STATUS MHSI_QC_ExtendEventPrepEventStmt(
                    MHSI_QC_DB_SLOT* slot,
                    uint32_t query_type );

MHSI_INT_STATUS MHSI_QC_ExtenedEventFinaliseEventStmt(MHSI_QC_DB_SLOT* slot);

 /*!
 *  @brief              This interface will fetch the events from the database
 *                      based on the given type of request.
 *
 *  @param[in]          intput_ext_event - various input conditions to
 *                                       request for events
 *  @param[out]         output_events - output holding the event/s information
 *                                      for the respective request type.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                        possible values are
 *                        MHSI_API_STATUS_OK - Request executed successfully.
 *                        MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                        MHSI_API_STATUS_INFO_NOT_FOUND - Information not found.
 *                        MHSI_API_STATUS_NOT_ENOUGH_MEMORY - memory_chunk that
 *                        is intialised is not big enough due to
 *                        new update to BinXML/Database schema.
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_GetEventInfoBasedOnReqFields (
                            const MHSI_API_INPUT_EVENT_EXT *intput_ext_event,
                            MHSI_API_OUTPUT_EVENT_EXT      *output_events)
{
    MHSI_QC_INT_EVENT_CRITERIA_EXT  int_event_criteria;
    MHSI_QC_INT_PARAM_INFO_EXT      qc_in_param;
    MHSI_API_STATUS                 status;
    MHSI_API_STATUS                 int_status;
    uint32_t                        serv_result_size;
    uint32_t                        param_bit_info;
    uint32_t                        total_size;
    uint16_t                        op_param_count;

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_GetEventInfoBasedOnReqFields");
    MHSI_QC_LOG_FN_ENTRY();

    status          = MHSI_API_STATUS_OK;
    int_status      = MHSI_INT_STATUS_OK;

    printf("\n amitka:MHSI_API_GetEventInfoBasedOnReqFields :tid[0x%X]::Entry", SYSTEMUTIL_THR_GetTid());
    
    do
    {
        /* Check MHSI Initialization Stat */
        if(g_mhsi_initialized != true)
        {
            MHSI_QC_LOG_ERROR(("MHSI is not Initialized"));
            status = MHSI_API_STATUS_UNINTIALIZED;
            break;
        }
        
        /* Validate Input Parameters */
        if (MHSI_INT_STATUS_OK != MHSI_QC_ValidateInputParameter(intput_ext_event, output_events))
        {
            MHSI_QC_LOG_ERROR(("Invalid Parameter"));
            status = MHSI_API_STATUS_INVALID_PARAMETER;
            break;
        }

        /* Parse Input Parameters */
        if ( MHSI_INT_STATUS_OK != MHSI_QC_ParseInputParamBagExt( &qc_in_param,
                                        intput_ext_event->in_param_bag,
                                        intput_ext_event->num_of_params ) )
        {
            MHSI_QC_LOG_ERROR(("Error in Parsing Param Bag Ext"));
            status = MHSI_API_STATUS_NOT_OK;
            break;
        }
        
        /* Validate Memory Requirements */
        if (MHSI_INT_STATUS_OK != MHSI_QC_ValidateMemoryRequirements(&qc_in_param, intput_ext_event))
        {
            MHSI_QC_LOG_ERROR(("Not Enough Memory"));
            status = MHSI_API_STATUS_NOT_ENOUGH_MEMORY;
            break;
        }
        
        /* Initialize the output params */
        output_events->event_info               = NULL;
        output_events->num_of_results           = 0U;
        
        int_event_criteria.event_results_counts = 0U;
        int_event_criteria.in_param             = &qc_in_param;
        int_event_criteria.event_criteria       = intput_ext_event;
        int_event_criteria.output_events        = output_events;

        /* Extract event and purchase information for all the services */
        int_status = MHSI_QC_ExtractEventInfoBasedOnTime(&int_event_criteria);
        
        if(MHSI_INT_STATUS_OK == int_status)
        {
            status = MHSI_API_STATUS_OK;
        }
        else if(MHSI_INT_STATUS_INFO_NOT_FOUND == int_status)
        {
            status = MHSI_API_STATUS_INFO_NOT_FOUND;
        }
        else
        {
            status = MHSI_API_STATUS_NOT_OK;
        }
    }while( false );
    printf("\n amitka:MHSI_API_GetEventInfoBasedOnReqFields :tid[0x%X]::Exit\n", SYSTEMUTIL_THR_GetTid());
    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

static MHSI_INT_STATUS MHSI_QC_ValidateMemoryRequirements(
                                MHSI_QC_INT_PARAM_INFO_EXT      *qc_in_param,
                                const MHSI_API_INPUT_EVENT_EXT  *intput_ext_event)
{
    MHSI_INT_STATUS status               = MHSI_INT_STATUS_OK;
    uint32_t        required_memory_size = 0U;
    uint32_t        serv_result_size     = 0U;
    uint32_t        op_param_count       = 0U;

    do
    {
        if(MHSI_INT_STATUS_OK != MHSI_QC_ComputeSingleOutputParamSize(
                                       &qc_in_param,
                                       intput_ext_event->request_fields,
                                       &required_memory_size,
                                       &op_param_count))
        {
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }
        
        required_memory_size += sizeof(MHSI_API_EVENT_RESULT_EXT);

        /* Calculate total result for all service */
        required_memory_size  = required_memory_size * ( qc_in_param->num_of_service_refs *
                                            intput_ext_event->num_of_results );
    
        serv_result_size  = sizeof(MHSI_API_EVENT_INFO_EX);
        serv_result_size *= qc_in_param->num_of_service_refs;
    
        /* Total memory */
        required_memory_size += serv_result_size;

        if(required_memory_size > intput_ext_event->memory_size)
        {
            status = MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE;
        }
        
    }while(false);
    
    return (status);
}

static MHSI_INT_STATUS MHSI_QC_ValidateInputParameter(
                            const MHSI_API_INPUT_EVENT_EXT *intput_ext_event, 
                            MHSI_API_OUTPUT_EVENT_EXT      *output_events )
{
    MHSI_INT_STATUS             status            = MHSI_INT_STATUS_OK;
    MHSI_API_IN_PARAM          *param_bag         = intput_ext_event->in_param_bag;
    uint32_t                    num_of_params     = intput_ext_event->num_of_params;
    uint32_t                    params_count      = 0U;
    uint32_t                    param_bit_info    = 0U;
    
    do
    {
        if ( (intput_ext_event == NULL) ||
             (output_events    == NULL) ||
             (intput_ext_event->memory_chunk   == NULL) ||
             (intput_ext_event->in_param_bag   == NULL) ||
             (intput_ext_event->num_of_params  == 0U )  ||
             (intput_ext_event->request_fields == 0U ) )
        {
            status = MHSI_INT_STATUS_INVALID_PARAMETER;
            break;
        }

        for (params_count = 0U; params_count < num_of_params; ++params_count)
        {
            switch(param_bag->param_type)
            {
                case MHSI_API_IN_PARAM_TYPE_I_EXT_START_TIME:
                case MHSI_API_IN_PARAM_TYPE_I_EXT_END_TIME:
                case MHSI_API_IN_PARAM_TYPE_I_EXT_SERVICE_TRIPLET_LIST:
                case MHSI_API_IN_PARAM_TYPE_I_EXT_CURRENCY_ID:
                {
                    param_bit_info |= ((uint32_t)1U << (uint32_t) param_bag->param_type);
                }
                break;
                default:
                {
                    status = MHSI_INT_STATUS_INVALID_PARAMETER;
                }
                break;
            }
            ++param_bag;
       }
       
    }
    while(false);

    if (MHSI_INT_STATUS_INVALID_PARAMETER != status)
    {
        if ( ((param_bit_info & ((uint32_t)1U << (uint32_t)
                        MHSI_API_IN_PARAM_TYPE_I_EXT_START_TIME )) == 0) || 
              ((param_bit_info & ((uint32_t)1U << (uint32_t)
                        MHSI_API_IN_PARAM_TYPE_I_EXT_END_TIME   )) == 0) || 
              ((param_bit_info & ((uint32_t)1U << (uint32_t)
                        MHSI_API_IN_PARAM_TYPE_I_EXT_SERVICE_TRIPLET_LIST ))  == 0) )
        {
            status = MHSI_INT_STATUS_INVALID_PARAMETER;
        }
    }

    return (status);
}


/******************************************************************************
 *  Function Name : MHSI_QC_ExtractEventInfoBasedOnTime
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
 *                   possible values are
 *                   MHSI_INT_STATUS_OK - Request executed successfully.
 *                   MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *                   MHSI_INT_STATUS_INFO_NOT_FOUND -  not found.
 *                   MHSI_INT_STATUS_INVALID_PARAMETER - Invalid Parameter Error
 *
 *  @pre                MHSI was initialized and ready.
 *Service
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
    static MHSI_INT_STATUS MHSI_QC_ExtractEventInfoBasedOnTime(MHSI_QC_INT_EVENT_CRITERIA_EXT *int_event_criteria)
    {
        uint32_t                           service_count             = 0;
        MHSI_QC_INT_PARAM_INFO_EXT        *in_param                 = NULL;
        MHSI_API_EVENT_INFO_EX            *serv_event_info_results  = NULL;
        MHSI_API_EVENT_RESULT_EXT         *event_results            = NULL;
        MHSI_INT_STATUS                    status                   = MHSI_INT_STATUS_OK;
        MHSI_QC_INT_QUERY_EVENT_INFO_EXT   query_info;
        
        MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ExtractEventBasedOnTimeEventID");
        MHSI_QC_LOG_FN_ENTRY();

        printf("\n amitka:MHSI_QC_ExtractEventInfoBasedOnTime :tid[0x%X]::Entry", SYSTEMUTIL_THR_GetTid());
    
        in_param                    = int_event_criteria->in_param;
        query_info.p_input_criteria = int_event_criteria;
        query_info.p_evtinfo        = NULL;
        query_info.serv_hdl         = 0U;
        query_info.max_event_count  = MHSI_MAX_HANDLE_REQUEST_PER_QUERY;

        do
        {
            query_info.win_start_time       = int_event_criteria->in_param->start_time;
            query_info.win_end_time         = int_event_criteria->in_param->end_time;
            query_info.inclusive_start_time = int_event_criteria->in_param->inclusive_start_time;
            query_info.inclusive_end_time   = int_event_criteria->in_param->inclusive_end_time;
            query_info.last_event_id        = 0xFFFFFFFFU;
        
            /* Memory to store the event information from each segment and from each service
                       */
            query_info.p_evtinfo = (MHSI_INT_EVT_CONT_INFO_EXT *) MHSI_QC_MALLOC(sizeof(MHSI_INT_EVT_CONT_INFO_EXT));
            if(NULL == query_info.p_evtinfo)
            {
                MHSI_QC_LOG_ERROR(("No Memory to proceed"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            
            MHSI_QC_LOG_TRACE(("Query Window Start:%u End:%u",
                                    int_event_criteria->in_param->start_time,
                                    int_event_criteria->in_param->end_time ));

            /* Start of the service results */
            serv_event_info_results = (MHSI_API_EVENT_INFO_EX *)int_event_criteria->event_criteria->memory_chunk;

            /* Start of the event info */
            event_results = (MHSI_API_EVENT_RESULT_EXT *)serv_event_info_results + in_param->num_of_service_refs;
            
            /* Query Event Information for each service */
            for (; service_count < in_param->num_of_service_refs; ++service_count)
            {
                /* Service key found in service db */
                if(MHSI_INT_STATUS_OK != MHSI_QC_GetServiceHdlIndex(&(in_param->service_reference[service_count]), &(query_info.serv_hdl)))
                {
                    MHSI_QC_LOG_ERROR(("Expected Service key index was not found."));
                }
                else
                {
                    status = MHSI_QC_ExtractEventInfo(&query_info);
                    
                    /* Failure due to the internal error. Abort the query */
                    if((status != MHSI_INT_STATUS_OK) &&
                       (status != MHSI_INT_STATUS_INFO_NOT_FOUND))
                    {
                        MHSI_QC_LOG_ERROR(("MHSI Get Event Failed 0x%X", status));
                        break;
                    }
                    else
                    {
                        /* Event Information Query Successful */
                        if (0 == int_event_criteria->output_events->num_of_results)
                        {
                            /* For first service, event info is stored @ end of service info */
                            serv_event_info_results[int_event_criteria->output_events->num_of_results].event_results = event_results;
                        }
                        else
                        {
                            /* For subsequent services, event info is stored @ end of previous service event info */
                            event_results += serv_event_info_results[int_event_criteria->output_events->num_of_results - 1].num_events;
                            serv_event_info_results[int_event_criteria->output_events->num_of_results].event_results = event_results;
                        }
                        /* Increment the service count */
                        int_event_criteria->output_events->num_of_results += 1U;
                    }
                }       
            }

            int_event_criteria->output_events->event_info = (int_event_criteria->output_events->num_of_results != 0) ?
                                    (MHSI_API_EVENT_INFO_EX *)int_event_criteria->event_criteria->memory_chunk : NULL;

            status = (int_event_criteria->output_events->num_of_results != 0) ? MHSI_INT_STATUS_OK : MHSI_INT_STATUS_INFO_NOT_FOUND;
            
        } while( false );
    
        if(query_info.p_evtinfo != NULL)
        {
            MHSI_QC_FREE(query_info.p_evtinfo);
            query_info.p_evtinfo = NULL;
        }
        printf("\n amitka:MHSI_QC_ExtractEventInfoBasedOnTime :tid[0x%X]::Exit", SYSTEMUTIL_THR_GetTid());
        MHSI_QC_LOG_FN_EXIT(status);
        return status;
    }


/******************************************************************************
 *  Function Name : MHSI_QC_ExtractEventInfo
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
 *                          MHSI_INT_STATUS_INVALID_PARAMETER -
 *                                                      Invalid Parameter Error
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ExtractEventInfo( MHSI_QC_INT_QUERY_EVENT_INFO_EXT *query_info )
{
    bool                            mutex_locked           = false;
    bool                            flag                   = true;
    SYSTEM_STATUS                   db_status              = DBENGINE_API_STATUS_ERROR;
    MHSI_INT_STATUS                 status                 = MHSI_INT_STATUS_OK;
    MHSI_QC_DB_SLOT                 *db_slot               = NULL;
    MHSI_API_EVENT_INFO_EX          *event_info_ex_results = NULL;
    MHSI_QC_INT_EVENT_CRITERIA_EXT  *int_event_criteria    = NULL;
    MHSI_QC_SLOT_CRITERION          slot_crit;
    MHSI_INT_STATUS                 event_found_status;
    uint32_t                        start_hdl;
    uint32_t                        end_hdl;
    uint32_t                        start_offset;
    
    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ExtractEventInfoBasedOnTimeWindow");
    MHSI_QC_LOG_FN_ENTRY();


    int_event_criteria = query_info->p_input_criteria;
    
    /* Try to fetch the first DB using date_time criteria. */
    if( query_info->win_start_time != 0U )
    {
        slot_crit.scour_crit        = MHSI_QC_SCOUR_CRITERION_DATE_TIME;
        slot_crit.db_crit.date_time = query_info->win_start_time;
    }
    else
    {
        slot_crit.scour_crit         = MHSI_QC_SCOUR_CRITERION_INDEX;
        slot_crit.db_crit.file_index = 1U;
    }
    
    printf("\n amitka:MHSI_QC_ExtractEventInfo :tid[0x%X]::start_time[0x%X] ::Entry", SYSTEMUTIL_THR_GetTid(), slot_crit.db_crit.date_time);

    /* Start of the event info for the specified service */
    event_info_ex_results = (MHSI_API_EVENT_INFO_EX *)
                  int_event_criteria->event_criteria->memory_chunk
                + int_event_criteria->output_events->num_of_results;

    event_info_ex_results->event_results = NULL;
    event_info_ex_results->num_events    = 0U;
    
    MHSI_QC_LOG_INFO1(("Query Window Start:%u End:%u",
                                  query_info->win_start_time,
                                  query_info->win_end_time ));
    
    do
    {
        /* Fetch slot based on the selected database */
        db_slot = NULL;
        if(MHSI_INT_STATUS_OK != (status = MHSI_QC_FetchDB(
                                           MHSI_INT_FILE_TYPE_EVENT,
                                           &db_slot,
                                           &slot_crit,
                                           (MHSI_CC_FILE_INFO*)NULL)))
        {
            status = MHSI_INT_STATUS_INFO_NOT_FOUND;
            MHSI_QC_LOG_ERROR((
                        "{ERR}File Not Fount Slot File Index:%d Slot date_time:%u",
                        db_slot->db_mgmt.file_index,
                        slot_crit.db_crit.date_time));
            break;
        }

        printf("\n amitka:MHSI_QC_ExtractEventInfo :tid[0x%X]::db_handle[0x%X]", SYSTEMUTIL_THR_GetTid(), db_slot->db_handle);

            /* For successive iterations increment index */
            slot_crit.scour_crit         = MHSI_QC_SCOUR_CRITERION_INDEX;
            slot_crit.db_crit.file_index = db_slot->db_mgmt.file_index;
            slot_crit.db_crit.file_index++;
    
            /* Segement Time exceeds the window timing, so break */
            if(query_info->win_end_time < db_slot->db_mgmt.start_date_time)
            {
                MHSI_QC_LOG_INFO1((
                    "Search Completed across all segment WIN:%u SEG:%u",
                    query_info->win_end_time,
                    db_slot->db_mgmt.start_date_time));
                
                status = MHSI_INT_STATUS_OK;
                break;
            }
            /* The duration over which the file spans is checked against
                          the bounds of the given time window. */
            else if((query_info->win_end_time   >= db_slot->db_mgmt.start_date_time)&&
                    (query_info->win_start_time <= db_slot->db_mgmt.end_date_time))
            {
                /* Reset the search for each segment */
                query_info->seg_start_time  = db_slot->db_mgmt.start_date_time;
                query_info->seg_end_time    = db_slot->db_mgmt.end_date_time;
                event_found_status          = MHSI_INT_STATUS_INFO_NOT_FOUND;
    
                if(query_info->win_end_time <= db_slot->db_mgmt.end_date_time)
                {
                    MHSI_QC_LOG_INFO2(("This is the final iteration"));
                    flag = false;
                }
                else
                {
                    MHSI_QC_LOG_INFO2(("Next Search StartTime:%u EndTime:%u",
                                        query_info->seg_start_time,
                                        query_info->seg_end_time ));
                }
    
                /* Change the start time of the search window based
                                 on the window start and segment start time */
                if ( query_info->seg_start_time <= query_info->win_start_time )
                {
                    start_offset = (query_info->win_start_time - query_info->seg_start_time);
                }
                else
                {
                    start_offset = 0U;
                }

                start_hdl = (query_info->serv_hdl << SERVICE_HDL_INDEX_SHIFT) | start_offset;
                end_hdl   = (query_info->serv_hdl << SERVICE_HDL_INDEX_SHIFT) | END_TIME_MASK;
    
                MHSI_QC_LOG_INFO1(("start_hdl:%u start_offset:%u end_hdl:%u",
                                    start_hdl, start_offset, end_hdl));

                //printf("\n amitka:MHSI_QC_ExtractEventInfo :tid[0x%X]::mutex_tid [0x%x] mutex_os_evet [0x%x]Lock the database", 
                        //SYSTEMUTIL_THR_GetTid(),db_slot->db_mutex.task_id, db_slot->db_mutex.os_event);
                        
                /* Lock the database */
                if(MHSI_INT_STATUS_OK != MHSI_QC_LockDBMutex( &(db_slot->db_mutex)))
                {
                    printf("\n amitka:MHSI_QC_ExtractEventInfo :tid[0x%X]::Mutex Locked Failed", SYSTEMUTIL_THR_GetTid());
                    MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
                else
                {
                    //printf("\n amitka:MHSI_QC_ExtractEventInfo :tid[0x%X]::Database Locked", SYSTEMUTIL_THR_GetTid());
                    mutex_locked = (bool)true;
                }

                //printf("\n amitka:MHSI_QC_ExtractEventInfo :tid[0x%X]::Prepare the statement", SYSTEMUTIL_THR_GetTid());

                status = MHSI_QC_ExtendEventPrepEventStmt(db_slot, QUERY_GET_EHANDLE_USING_TIME_PREPARED_EX);

                if(MHSI_INT_STATUS_OK != status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_ExtendEventPrepEventStmt failed Stat[0x%x].",status ));
                    //printf("\n amitka:MHSI_QC_ExtractEventInfo :tid[0x%X]::Prepare statement Failed", SYSTEMUTIL_THR_GetTid());
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                //printf("\n amitka:MHSI_QC_ExtractEventInfo :tid[0x%X]::Bind the element 1 to the query", SYSTEMUTIL_THR_GetTid());
                /* Bind the elements to the query */
                db_status = DBENGINE_API_BindInt(
                     db_slot->prep_stmt.evt_prep_stmt
                     .prep_stmt_get_info_using_time_handle_ex,
                    (int)MHSI_QC_BIND_ELEMENT_1,
                    (int)start_hdl);
    
                if (DBENGINE_API_STATUS_OK != db_status)
                {
                    MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_1 failed."
                            "status: %d\n err_msg:%s",db_status,
                            MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                    status = MHSI_INT_STATUS_NOT_OK;
                    //printf("\n amitka:MHSI_QC_ExtractEventInfo :tid[0x%X]::Bind 1 Failed", SYSTEMUTIL_THR_GetTid());
                    break;
                }

                //printf("\n amitka:MHSI_QC_ExtractEventInfo :tid[0x%X]::Bind the element 2 to the query", SYSTEMUTIL_THR_GetTid());
                db_status = DBENGINE_API_BindInt(
                    db_slot->prep_stmt.evt_prep_stmt
                        .prep_stmt_get_info_using_time_handle_ex,
                    (int)MHSI_QC_BIND_ELEMENT_2,
                    (int)end_hdl);
    
                if(DBENGINE_API_STATUS_OK != db_status)
                {
                    MHSI_QC_LOG_ERROR(("Binding MHSI_QC_BIND_ELEMENT_2 failed."
                            "status: %d\n err_msg:%s",db_status,
                             MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                    printf("\n amitka:MHSI_QC_ExtractEventInfo :tid[0x%X]::Bind 2 Failed", SYSTEMUTIL_THR_GetTid());
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
                
                //printf("\n amitka:MHSI_QC_ExtractEventInfo :tid[0x%X]::Execute the prepared SQL statement", SYSTEMUTIL_THR_GetTid());
                /* Execute the prepared SQL statement */
                if(MHSI_INT_STATUS_OK != MHSI_QC_DB_ExecPrepStmt(
                    db_slot->prep_stmt.evt_prep_stmt
                    .prep_stmt_get_info_using_time_handle_ex,
                    (void*) query_info,
                    &event_found_status,
                    (MHSI_QC_DB_PrepStmtCallBack)MHSI_QC_ExtendEventInfoCB))
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt failed. \n"
                                "err_msg:%s",
                                MHSI_QC_DBErrorMsg(db_slot->db_handle)));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
                  //printf("\n amitka:MHSI_QC_ExtractEventInfo :tid[0x%X]::mutex_tid [0x%x] mutex_os_evet [0x%x] UnLock the database", 
                        //SYSTEMUTIL_THR_GetTid(),db_slot->db_mutex.task_id, db_slot->db_mutex.os_event);

                /* Unlock the database */
                if( MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                    &(db_slot->db_mutex)))
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                    printf("\n amitka:MHSI_QC_ExtractEventInfo :tid[0x%X]::Unlock DB Failed", SYSTEMUTIL_THR_GetTid());
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
                else
                {
                    //printf("\n amitka:MHSI_QC_ExtractEventInfo :tid[0x%X]::Unlock DB Done", SYSTEMUTIL_THR_GetTid());
                    mutex_locked = (bool)false;
                }
    
                if (event_found_status == MHSI_INT_STATUS_NOT_OK)
                {
                    status = MHSI_INT_STATUS_NOT_OK;
                    flag   = false;
                }
                else if (event_found_status == MHSI_INT_STATUS_OK)
                {
                    if( event_info_ex_results->num_events >=
                        query_info->p_input_criteria->event_criteria->num_of_results )
                    {
                        MHSI_QC_LOG_INFO1(("Expected Result Collected"));
                        status = MHSI_INT_STATUS_OK;
                        flag   = false;
                    }
                }

                //printf("\n amitka:MHSI_QC_ExtractEventInfo :tid[0x%X]::MHSI_QC_ShedDB", SYSTEMUTIL_THR_GetTid());
                /* UpdateDB will be blocked until result of particular service and
                                particular segment is fetched */
                if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(
                                                MHSI_INT_FILE_TYPE_EVENT,
                                                db_slot))
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
                    printf("\n amitka:MHSI_QC_ExtractEventInfo :tid[0x%X]::MHSI_QC_ShedDB Failed", SYSTEMUTIL_THR_GetTid());
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
                else
                {
                    db_slot = NULL;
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
        } while( flag );
    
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
        
        printf("\n amitka:MHSI_QC_ExtractEventInfo :tid[0x%X]::Exit", SYSTEMUTIL_THR_GetTid());
        MHSI_QC_LOG_FN_EXIT(status);
        return status;
    }



/*******************************************************************************
* Function Name : MHSI_QC_ExtractEventBasedOn_eHandle
*******************************************************************************/
/*!
*  @brief              This function tries to retrieve the event related
*                      information based on the request_fields specified in
*                      MHSI_API_INPUT_EVENT_EXT, the output information shall be
*                      written into memory_chunk (i.e., memory allocated by
*                      the caller)
*
*  @param[in]          request - input condition to retrieve the event.
*
*  @param[in]          event_criteria - input param_bag with various request
*                                       fields.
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
static MHSI_INT_STATUS MHSI_QC_ExtractEventBasedOn_eHandle (
                            const MHSI_QC_INT_EVENT_REQUEST_EXT *request,
                            MHSI_INT_EVT_CONT_INFO_EXT          *evt_cont_info,
                            MHSI_QC_INT_EVENT_CRITERIA_EXT      *int_event_criteria )
{
    MHSI_QC_INT_PARAM_INFO_EXT       in_param       = {0u};
    MHSI_INT_STATUS                  status         = MHSI_INT_STATUS_NOT_OK;
    MHSI_API_EVENT_RESULT_EXT       *event_results  = NULL;
    MHSI_API_EVENT_INFO_EX          *event_service_results_end = NULL;
    MHSI_API_OUT_PARAM              *output_param_bag;
    MHSI_API_OUT_PARAM              *result_param_bag;
    MHSI_API_INPUT_EVENT_EXT        *event_criteria;
    MHSI_INT_EVT_QUERY_INFO_EXT      evt_cont_query_info;
    MHSI_QC_BINXML_PARAM             binxml_param;
    MHSI_QC_CONTENT_SCHEMA_FIELDS    content_fields;
    MHSI_QC_EVENT_SCHEMA_FIELDS      event_fields;
    uint16_t                         op_param_count = 0;
    uint32_t                         size_of_each_result;
    uint32_t                         total_size;
    uint32_t                         param_count;
    int32_t                          loop_index;
    uint32_t                         result_event_offset;
    uint8_t                         *mem_index;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ExtractEventBasedOn_eHandle");
    MHSI_QC_LOG_FN_ENTRY();

    evt_cont_query_info.evt_cont_info   = evt_cont_info;
    evt_cont_query_info.seg_end_time    = request->seg_end_time;
    evt_cont_query_info.seg_start_time  = request->seg_start_time;
    

    do
    {
        if ( ( NULL == int_event_criteria ) || \
             ( NULL == int_event_criteria->event_criteria ) || \
             ( NULL == int_event_criteria->output_events  ) \
            )
        {
            status = MHSI_INT_STATUS_NOT_OK;
            MHSI_QC_LOG_ERROR(("Error Invalid param"));
            break;
        }

        event_criteria      = int_event_criteria->event_criteria;
        result_event_offset = int_event_criteria->event_results_counts;

        MHSI_QC_LOG_INFO1(("Offset=%u EHand:%u SegStart:%u SegEnd:%u",
                                                result_event_offset,
                                                request->e_handle,
                                                request->seg_start_time,
                                                request->seg_end_time));

        if ( MHSI_INT_STATUS_OK != MHSI_QC_ParseInputParamBagExt( &in_param,
                                            event_criteria->in_param_bag,
                                            event_criteria->num_of_params ) )
        {
            MHSI_QC_LOG_ERROR(("Error in Parsing Param Bag"));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        MHSI_QC_LOG_INFO1((
            "in_param.inclusive_start_time %d, in_param.inclusive_end_time %d",
            in_param.inclusive_start_time,
            in_param.inclusive_end_time));

            evt_cont_query_info.inclusive_start_time =
                                    in_param.inclusive_start_time;

            evt_cont_query_info.inclusive_end_time =
                                    in_param.inclusive_end_time;

        if ( MHSI_INT_STATUS_OK != MHSI_QC_ComputeSingleOutputParamSize(
                                                &in_param,
                                                event_criteria->request_fields,
                                                &size_of_each_result,
                                                &op_param_count ))
        {
            MHSI_QC_LOG_ERROR(("Error in Size Calculation"));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        memset(
            &(content_fields),
            0xFF,
            sizeof(MHSI_QC_CONTENT_SCHEMA_FIELDS));

        memset(
            &(event_fields),
            0xFF,
            sizeof(MHSI_QC_EVENT_SCHEMA_FIELDS));

        event_fields.nasp[0]      = NULL_TERMINATOR;
        event_fields.ippv_code[0] = NULL_TERMINATOR;
        content_fields.media_list = NULL;

        MHSI_QC_GetEvtSchemaFields(event_criteria->request_fields,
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

        MHSI_QC_GetContentSchemaFields(event_criteria->request_fields,
                                           &(content_fields.required_fields));
        if(content_fields.required_fields)
        {
            status = MHSI_QC_BinXMLDecodeResourceManagement(
                                    MHSI_QC_XML_SCHEMA_TYPE_CONTENT,
                                    (void *)&content_fields,
                                    true);

            if (MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR((
                    "Resource allocation failed for Content BinXML decoding."));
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

        /* Find the service array end */
        event_service_results_end =
                        (MHSI_API_EVENT_INFO_EX *) event_criteria->memory_chunk
                        + in_param.num_of_service_refs;

        /* Find the new location for event */
        event_results =(MHSI_API_EVENT_RESULT_EXT *)event_service_results_end
                        + result_event_offset;

        /* Find the output param location. */

        mem_index = (uint8_t *)event_service_results_end +
          ( ( event_criteria->num_of_results * in_param.num_of_service_refs ) *
          sizeof(MHSI_API_EVENT_RESULT_EXT)) +
          (result_event_offset * size_of_each_result);

        MHSI_PTR_ASSIGN(mem_index+total_size
                        ,MHSI_API_OUT_PARAM*
                        ,result_param_bag);

        total_size += ( sizeof(MHSI_API_OUT_PARAM) * (uint32_t)op_param_count );

        event_results->result_param_bag     = result_param_bag;
        event_results->num_of_result_params = 0U;

        /* ===== Basic Information ==== */
        if ( event_criteria->request_fields &
                MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO_EXT )
        {
            MHSI_API_EVENT_INFO *event_info;
            int32_t gs_handle[2];
            uint32_t serv_hdl;
            uint32_t seg_start_time;
            uint32_t    duration;

            output_param_bag = (result_param_bag + param_count);
            ++param_count;

            output_param_bag->result_params =
                        MHSI_API_RESULT_PARAM_TYPE_EXT_EVENT_BASIC_INFO;

            output_param_bag->validity = MHSI_API_PARAM_VALIDITY_INVALID;
            output_param_bag->element.aggr_data.pdata = NULL;
            output_param_bag->element.aggr_data.data_len = 0U;

            MHSI_PTR_ASSIGN(mem_index+total_size
                        ,MHSI_API_EVENT_INFO*
                        ,event_info);
            total_size += sizeof(MHSI_API_EVENT_INFO);

            event_info->duration  = evt_cont_query_info.evt_cont_info->duration;

            event_info->event_id  =
                        (uint16_t)evt_cont_query_info.evt_cont_info->event_id;

            seg_start_time = request->seg_start_time;
            duration       = evt_cont_query_info.evt_cont_info->duration;

            MHSI_QC_COMPUTE_START_TIME(
                                event_info->start_date_time,
                                request->e_handle,
                                seg_start_time,
                                duration)

            /* Extract Event Rating*/
            event_info->event_rating = (uint8_t)((uint32_t)
                               evt_cont_query_info.evt_cont_info->genre_rating &
                               (uint8_t)0xFF);

            /* Extract content nibbles */

            event_info->content_nibbles = (uint8_t)(((uint32_t)
                        evt_cont_query_info.evt_cont_info->genre_rating >>
                        CONTENT_NIBBLES_SHIFT)
                        & (uint8_t)0xFF);

            /* Extract user nibbles */

            event_info->user_nibbles  = (uint8_t)((uint32_t)
                                evt_cont_query_info.evt_cont_info->flags &
                                USER_NIBBLES_MASK);

            serv_hdl = ((request->e_handle &
                    (uint32_t)SERVICE_HDL_INDEX_MASK)>>SERVICE_HDL_INDEX_SHIFT);

            if (MHSI_QC_GetServiceReference(&(event_info->sref), serv_hdl)
                                                    != MHSI_INT_STATUS_OK )
            {
                MHSI_QC_LOG_ERROR(("Error in Fetching Service Info"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            /* Getting the string handle */
            if(MHSI_QC_GetStringHandle( request->seg_start_time,
                                        request->e_handle,
                                        gs_handle )!= MHSI_INT_STATUS_OK )
            {
                MHSI_QC_LOG_ERROR((
                               "Error in Fetching String Handle for e_handle %d",
                               request->e_handle));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            /* Resetting the value for safe */
            event_info->event_name[0] = NULL_TERMINATOR;
            event_info->event_name[1] = NULL_TERMINATOR;
            event_info->event_name_length = (uint16_t)0;

            event_info->event_description[0] = NULL_TERMINATOR;
            event_info->event_description[1] = NULL_TERMINATOR;
            event_info->event_description_length = (uint16_t)0;

            /* Get event_name from String DB.*/
            status = MHSI_QC_GetString(
                                    MHSI_QC_STRING_TYPE_EVENT_NAME,
                                    gs_handle[0],
                                    event_info->event_name,
                                    NULL,
                                    &(event_info->event_name_length));

            if( status != MHSI_INT_STATUS_OK )
            {
                MHSI_QC_LOG_ERROR((
                        "Event Name Failed e_handle:%u",request->e_handle));
            }

            /* Get event_description from String DB.*/
            status = MHSI_QC_GetString(
                                MHSI_QC_STRING_TYPE_EVENT_SYNOPSIS,
                                gs_handle[1],
                                event_info->event_description,
                                NULL,
                                &(event_info->event_description_length));

            if( status != MHSI_INT_STATUS_OK )
            {
                MHSI_QC_LOG_ERROR((
                          "Event Synopsis Failed e_handle:%u",
                          request->e_handle));
            }

            output_param_bag->validity = MHSI_API_PARAM_VALIDITY_VALID;
            output_param_bag->element.aggr_data.pdata = (void *)event_info;

            output_param_bag->element.aggr_data.data_len =
                                                sizeof(MHSI_API_EVENT_INFO);
        }

        /* ===== Purchase Information ==== */
        if (event_criteria->request_fields &
                MHSI_API_EVENT_REQUEST_FIELDS_PURCHASE_INFO_EXT)
        {
            MHSI_API_PURCHASE_INFO *price_info = NULL;

            output_param_bag = (result_param_bag + param_count);
            ++param_count;

            output_param_bag->result_params =
                            MHSI_API_RESULT_PARAM_TYPE_EXT_PURCHASE_INFO;

            output_param_bag->validity = MHSI_API_PARAM_VALIDITY_INVALID;
            output_param_bag->element.aggr_data.pdata = NULL;
            output_param_bag->element.aggr_data.data_len = 0U;

            MHSI_QC_LOG_INFO1(("Price Index:%d",event_fields.price_index ));

            loop_index = 0;

            if ( event_fields.price_index != -1 )
            {
                if ( in_param.param_bit_info & ( (uint32_t)1U <<
                         (uint32_t)MHSI_API_IN_PARAM_TYPE_I_EXT_CURRENCY_ID ) )
                {
                    for ( loop_index = 0;
                                loop_index <= event_fields.price_index;
                                ++loop_index )
                    {
                        MHSI_QC_LOG_INFO1(("Curr Code = %c%c%c",
                            event_fields.price[ loop_index ].currency_code[0],
                            event_fields.price[ loop_index ].currency_code[1],
                            event_fields.price[ loop_index ].currency_code[2]));

                        MHSI_QC_LOG_INFO1(("Price = %d",
                                        event_fields.price[ loop_index ].price));

                        if ( in_param.currency_id ==
                                event_fields.price[ loop_index ].currency_id )
                        {
                            MHSI_PTR_ASSIGN(mem_index+total_size,
                                        MHSI_API_PURCHASE_INFO*,price_info);

                            total_size += sizeof(MHSI_API_PURCHASE_INFO);

                            price_info->price =
                                    event_fields.price[ loop_index ].price;

                            if ( MHSI_API_EVENT_FLAGS_IS_PPV &
                                    evt_cont_query_info.evt_cont_info->flags )
                            {
                                price_info->purchase_model =
                                        MHSI_API_PURCHASE_MODEL_TYPE_IPPV;
                            }
                            else
                            {
                                price_info->purchase_model =
                                        MHSI_API_PURCHASE_MODEL_TYPE_OPPV;
                            }

                            MHSI_QC_LOG_INFO1(("Type = %d: 0-oppv 1-ippv",
                                            price_info->purchase_model ));

                            price_info->currency_code[ 0 ] =
                              event_fields.price[ loop_index ].currency_code[0];

                            price_info->currency_code[ 1 ] =
                              event_fields.price[ loop_index ].currency_code[1];

                            price_info->currency_code[ 2 ] =
                              event_fields.price[ loop_index ].currency_code[2];

                            output_param_bag->validity =
                                                  MHSI_API_PARAM_VALIDITY_VALID;

                            output_param_bag->element.aggr_data.pdata =
                                                            (void *)price_info;

                            output_param_bag->element.aggr_data.data_len =
                                                sizeof(MHSI_API_PURCHASE_INFO);
                            break;
                        }
                    }
                }
            }
        }

    /**************************************************************************
        *                 insert all param bag population above this line        *
        **************************************************************************/

        /* Number of output param stored in the param bag */
        event_results->num_of_result_params = (uint16_t)param_count;

        /* Free the resources allocated for BinXML decoding */
        (void)MHSI_QC_BinXMLDecodeResourceManagement(
                                                MHSI_QC_XML_SCHEMA_TYPE_CONTENT,
                                                (void *)&content_fields,
                                                false);
    }while(false);
    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
 *  Function Name : MHSI_QC_ExtractRequisiteEventInfoCB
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
static MHSI_INT_STATUS MHSI_QC_ExtractRequisiteEventInfoCB(
                                            void* p_arg,
                                            int32_t argc,
                                            const char** str_val,
                                            const int32_t* str_len,
                                            const int32_t* int_val,
                                            void* result)
{
    MHSI_INT_EVT_CONT_INFO_EXT  *evt_cont_info;
    MHSI_INT_EVT_QUERY_INFO_EXT *evt_cont_query_info;
    MHSI_INT_STATUS             status;
    MHSI_INT_STATUS             *cb_status;
    char                        *evt_dump;
    void                        *alloc_mem;
    uint32_t                    mem_offset;
    uint32_t                    start_date_time;
    uint32_t                    e_handle;
    uint32_t                    duration;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ExtractRequisiteEventInfoCB");
    MHSI_QC_LOG_FN_ENTRY();

    /*
        "SELECT "
        "E.e_handle,            - element 0
        "E.event_id,            - element 1
        "E.duration,            - element 2
        "E.genre_rating,        - element 3
        "E.flags,               - element 4
        "E.binxml_fragment,     - element 5
        "C.binxml_fragment      - element 6
        "E.c_handle "           - element 7
        "FROM Event AS E, Content AS C "
        "WHERE E.e_handle=:A AND E.c_handle=C.c_handle;";
    */

    status          = MHSI_INT_STATUS_OK;
    evt_cont_query_info = (MHSI_INT_EVT_QUERY_INFO_EXT *)p_arg;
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
                    duration);

    MHSI_QC_LOG_INFO1(("(*event_info_param) ->seg_start_time %u,"
                    "start_date_time %u, start_date_time+duration %u,"
                    "(*event_info_param)->seg_end_time) %u ",
                    evt_cont_query_info->seg_start_time,
                    start_date_time,
                    start_date_time+duration,
                    evt_cont_query_info->seg_end_time));

    if(((evt_cont_query_info->seg_start_time > start_date_time)
        &&(!evt_cont_query_info->inclusive_start_time))||
         (((start_date_time+duration) > evt_cont_query_info->seg_end_time)
         &&(!evt_cont_query_info->inclusive_end_time)))
    {
        MHSI_QC_LOG_INFO1((
            "flag is false so this result should not be included"));
        *cb_status = (MHSI_INT_STATUS)MHSI_INT_STATUS_OK;
    }
    else
    {

        alloc_mem = (char *)MHSI_QC_MALLOC(
                                sizeof(MHSI_INT_EVT_CONT_INFO_EXT)
                                +(uint32_t)str_len[MHSI_QC_RESULT_ELEMENT_5]
                                +(uint32_t)str_len[MHSI_QC_RESULT_ELEMENT_6]);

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

            evt_cont_info = (MHSI_INT_EVT_CONT_INFO_EXT *)alloc_mem;

            /* ========Storing Event ID======== */
            evt_cont_info->event_id =
                        (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_1];

            /* ========Storing Duration======== */
            evt_cont_info->duration =
                        (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_2];

            /* ========Storing Genre Rating======== */
            evt_cont_info->genre_rating =
                        (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_3];

            /* ========Storing Flag======== */
            evt_cont_info->flags =(uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_4];

            mem_offset += sizeof(MHSI_INT_EVT_CONT_INFO_EXT);

             /* ========Storing Event BinXML Fragment======== */
            evt_cont_info->ent_binxml_frag = (evt_dump + mem_offset);

            evt_cont_info->ent_binxml_frag_len =
                        (uint16_t)str_len[MHSI_QC_RESULT_ELEMENT_5];

            if ( evt_cont_info->ent_binxml_frag_len != 0U )
            {
                memcpy(evt_cont_info->ent_binxml_frag,
                       str_val[MHSI_QC_RESULT_ELEMENT_5],
                       (size_t)evt_cont_info->ent_binxml_frag_len);
            }
            else
            {
                evt_cont_info->ent_binxml_frag = NULL;
            }

            /* Move the pointer to next location */
            mem_offset += evt_cont_info->ent_binxml_frag_len;

            /* ========Storing Event BinXML Fragment======== */
            evt_cont_info->cnt_binxml_frag = (evt_dump + mem_offset);

            evt_cont_info->cnt_binxml_frag_len =
                        (uint16_t)str_len[MHSI_QC_RESULT_ELEMENT_6];

            if ( evt_cont_info->cnt_binxml_frag_len != 0U )
            {
                memcpy(evt_cont_info->cnt_binxml_frag,
                       str_val[MHSI_QC_RESULT_ELEMENT_6],
                       (size_t)evt_cont_info->cnt_binxml_frag_len);
            }
            else
            {
                evt_cont_info->cnt_binxml_frag = NULL;
            }

            MHSI_QC_LOG_INFO1((
                        "content binxml:0x%0x ent_binxml_fragbinxml:0x%0x",
                        evt_cont_info->cnt_binxml_frag,
                        evt_cont_info->ent_binxml_frag));

            evt_cont_info->c_handle =
                        (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_7];
        }

        evt_cont_query_info->evt_cont_info = evt_cont_info;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_ParseInputParamBagExt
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
 *                          MHSI_INT_STATUS_INVALID_PARAMETER -
 *                                                  Invalid Parameter Error
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ParseInputParamBagExt(
                            MHSI_QC_INT_PARAM_INFO_EXT *in_param,
                            MHSI_API_IN_PARAM *in_param_bag,
                            uint8_t num_of_params)
{
    MHSI_API_IN_PARAM   *param_bag_index;
    MHSI_INT_STATUS     status = MHSI_INT_STATUS_OK;
    uint8_t             params_count;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ParseInputParamBagExt");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        if ( (NULL == in_param) || (0 == num_of_params))
        {
            status = MHSI_INT_STATUS_INVALID_PARAMETER;
            MHSI_QC_LOG_INFO1(("Invalid param:[%u] ", num_of_params));
            break;
        }

        memset( in_param, 0x00, sizeof(MHSI_QC_INT_PARAM_INFO_EXT));

        MHSI_QC_LOG_INFO1(("num_of_params[%u] ", num_of_params));

        in_param->inclusive_start_time = true;
        in_param->inclusive_end_time = true;

        param_bag_index = in_param_bag;

        for (   params_count = 0U;
                params_count < num_of_params;
                ++params_count )
        {
            MHSI_QC_LOG_INFO1(("InputParam[%u] Type:%u ",
                                  params_count, param_bag_index->param_type ));

            switch ( param_bag_index->param_type )
            {
                case MHSI_API_IN_PARAM_TYPE_I_EXT_EVENT_ID:
                {
                    in_param->event_id = param_bag_index->element.int_value;
                }
                break; /* MHSI_API_IN_PARAM_TYPE_I_EXT_EVENT_ID */

                case MHSI_API_IN_PARAM_TYPE_I_EXT_START_TIME:
                {
                    in_param->start_time = param_bag_index->element.int_value;
                }
                    break;	/* MHSI_API_IN_PARAM_TYPE_I_EXT_START_TIME */

                case MHSI_API_IN_PARAM_TYPE_I_EXT_END_TIME:
                {
                    in_param->end_time = param_bag_index->element.int_value;
                }
                break; /* MHSI_API_IN_PARAM_TYPE_I_EXT_END_TIME */

                case MHSI_API_IN_PARAM_TYPE_I_EXT_SERVICE_TRIPLET_LIST:
                {
                    MHSI_API_AGGREGATE_DATA_EXT *aggr_data;
                    MHSI_API_IN_PARAM_SERVICE_TRIPLET_EXT *service_ref_info;

                    aggr_data = &(param_bag_index->element.aggr_data);

                    service_ref_info = (MHSI_API_IN_PARAM_SERVICE_TRIPLET_EXT *)
                                                        aggr_data->pdata;

                    in_param->service_reference =
                                service_ref_info->service_reference;

                    in_param->num_of_service_refs =
                                service_ref_info->num_of_service_refs;
                }
                break;/* MHSI_API_IN_PARAM_TYPE_I_EXT_SERVICE_TRIPLET_LIST */

                case MHSI_API_IN_PARAM_TYPE_I_EXT_CURRENCY_ID:
                {
                    in_param->currency_id = param_bag_index->element.int_value;
                }
                break; /* MHSI_API_IN_PARAM_TYPE_I_EXT_CURRENCY_ID */

                default:
                {
                    status = MHSI_INT_STATUS_INVALID_PARAMETER;
                }
                    break;
            }

            in_param->param_bit_info |= ( (uint32_t)1U << (uint32_t)
                    param_bag_index->param_type );

            ++param_bag_index;
        }

        if((in_param->param_bit_info & ((uint32_t)1U << (uint32_t)
                        MHSI_API_IN_PARAM_TYPE_I_EXT_START_TIME ))== 0U)
        {
            in_param->start_time = 0U;
        }

        if((in_param->param_bit_info & ((uint32_t)1U << (uint32_t)
                        MHSI_API_IN_PARAM_TYPE_I_EXT_END_TIME ))== 0U)
        {
            in_param->end_time = 0xFFFFFFFFU;
        }

        if((in_param->param_bit_info & ( (uint32_t)1U << (uint32_t)
                    MHSI_API_IN_PARAM_TYPE_I_EXT_SERVICE_TRIPLET_LIST ))== 0U)
        {
            in_param->num_of_service_refs = 0U;
        }

    }while(false);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_ComputeSingleOutputParamSize
 *****************************************************************************/
 /*!
 *  @brief              This interface will provide the information regarding
 *                      memory required to store one result based on the given
 *                      request fields.
 *
 *  @param[in]          in_param - contains the parsed information
 *                      about the param bag.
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
static MHSI_INT_STATUS MHSI_QC_ComputeSingleOutputParamSize(
                            const MHSI_QC_INT_PARAM_INFO_EXT *in_param,
                            const MHSI_API_RESULT_PARAM_TYPE_EXT request_fields,
                            uint32_t *memory_size,
                            uint16_t *op_param_count)
{
    MHSI_INT_STATUS status        = MHSI_INT_STATUS_OK;
    uint16_t        max_out_param = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ComputeSingleOutputParamSize");
    MHSI_QC_LOG_FN_ENTRY();

    *memory_size = 0U;

    if ( request_fields & MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO_EXT )
    {
        *memory_size += sizeof(MHSI_API_EVENT_INFO);
         max_out_param++;
    }

    if ( request_fields & MHSI_API_EVENT_REQUEST_FIELDS_PURCHASE_INFO_EXT )
    {
       *memory_size += sizeof(MHSI_API_PURCHASE_INFO);
        max_out_param++;
    }

    *op_param_count = max_out_param;
    
    *memory_size += ( (uint32_t)max_out_param * sizeof(MHSI_API_OUT_PARAM));


    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_ExtendEventInfoCB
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
static MHSI_INT_STATUS MHSI_QC_ExtendEventInfoCB(
                                            void* p_arg,
                                            int32_t argc,
                                            const char** str_val,
                                            const int32_t* str_len,
                                            const int32_t* int_val,
                                            void* results)
{
    MHSI_API_EVENT_INFO_EX           *event_info_ex_results = NULL;
    MHSI_INT_EVT_CONT_INFO_EXT       *p_evtinfo;
    MHSI_QC_INT_QUERY_EVENT_INFO_EXT *query_info;
    MHSI_INT_STATUS                   status = MHSI_INT_STATUS_OK;
    MHSI_API_SERVICE_REF              service_reference = { 0 };
    MHSI_QC_INT_EVENT_REQUEST_EXT     request_info;
    uint32_t                          start_time;
    uint32_t                          e_handle;
    uint32_t                          event_id;
    uint32_t                          duration;
    uint32_t                          c_handle;
    uint32_t                          genre_rating;
    uint32_t                          flags;
    uint16_t                          cnt_binxml_frag_len;
    uint16_t                          ent_binxml_frag_len;
    char                             *cnt_binxml_frag;
    char                             *ent_binxml_frag;
    char                             *alloc_mem = NULL;
    
    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ExtendEventTimeWindowCB");
    MHSI_QC_LOG_FN_ENTRY();

  /*
     * SELECT E.e_handle,E.c_handle,E.duration,E.event_id FROM Event AS E
     * WHERE ( for any condition );
     */

    str_val = str_val;
    str_len = str_len;

    //printf("\n amitka:MHSI_QC_ExtendEventInfoCB :tid[0x%X]::Entry", SYSTEMUTIL_THR_GetTid());

    if((p_arg != NULL) && (argc == (int32_t)MHSI_QC_RESULT_ELEMENT_8) )
    {
        query_info          = (MHSI_INT_EVT_CONT_INFO_EXT*)p_arg;
        p_evtinfo           = query_info->p_evtinfo;
        e_handle            = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_0];
        event_id            = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_1];
        duration            = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_2];
        genre_rating        = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_3];
        flags               = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_4];
        c_handle            = (uint32_t)int_val[MHSI_QC_RESULT_ELEMENT_7];
        ent_binxml_frag_len = (uint32_t)str_len[MHSI_QC_RESULT_ELEMENT_5];
        cnt_binxml_frag_len = (uint32_t)str_len[MHSI_QC_RESULT_ELEMENT_6];

        /* Jump to service index. */
        event_info_ex_results = (MHSI_API_EVENT_INFO_EX *)
                     query_info->p_input_criteria->event_criteria->memory_chunk
                    +query_info->p_input_criteria->output_events->num_of_results;

        if ( (ent_binxml_frag_len != 0) || (cnt_binxml_frag_len != 0) )
        {
            alloc_mem = (char *)MHSI_QC_MALLOC(ent_binxml_frag_len + cnt_binxml_frag_len);
        }

        if ((alloc_mem == NULL) && ((ent_binxml_frag_len != 0) || (cnt_binxml_frag_len != 0)))
        {
             MHSI_QC_LOG_INFO1(("MHSI_QC_ExtendEventInfoCB::Memory Allocation Failed\n" ));
             /* Reset event count = 0 and return error status to the client */
             query_info->p_input_criteria->event_results_counts -=
                                   event_info_ex_results->num_events;
             event_info_ex_results->num_events    = 0U;
             event_info_ex_results->event_results = NULL;
            *(MHSI_INT_STATUS *)results = MHSI_INT_STATUS_NOT_OK;
             status                     = MHSI_INT_STATUS_NOT_OK;
        }
        else
        {
            MHSI_QC_COMPUTE_START_TIME(
                                start_time,
                                e_handle,
                                query_info->seg_start_time,
                                duration)
                                
            if (event_id != query_info->last_event_id)
            {
                MHSI_QC_GetServiceReference(&service_reference,query_info->serv_hdl);
                query_info->last_event_id = event_id;
                MHSI_QC_LOG_INFO1(("query_info->win_end_time %u,"
                                "query_info->win_start_time%u "
                                "start_time %u,(start_time+duration) %u ",
                                query_info->win_end_time,query_info->win_start_time,
                                start_time,(start_time+duration)));


                MHSI_QC_LOG_TRACE(("ts_id:0x%0x s_id:0x%0x wst %u,wet %u "
                                    "e_st %u,e_et %u edur:%u",
                                    service_reference.ts_id,
                                    service_reference.service_id,
                                    query_info->win_start_time,
                                    query_info->win_end_time,
                                    start_time,(start_time+duration),duration));
                /* borderline events should be included (win_end_time = start_time of event) */
                if((query_info->win_end_time   > start_time)&&
                   (query_info->win_start_time <= (start_time + duration)))
                {
                    /* Only for the first & last element in search */
                    if(((query_info->win_start_time > start_time)
                        &&(!query_info->inclusive_start_time))
                        || (((start_time+duration) > query_info->win_end_time)
                        &&(!query_info->inclusive_end_time)))
                    {
                        MHSI_QC_LOG_INFO1((
                           "flag is false so this result should not be included"));
                    }
                    else
                    {
                        if(NULL != p_evtinfo)
                        {
                            p_evtinfo->c_handle       = c_handle;
                            p_evtinfo->event_id       = event_id;
                            p_evtinfo->duration       = duration;
                            p_evtinfo->genre_rating   = genre_rating;
                            p_evtinfo->flags          = flags;
                            
                            /* ========Storing Event BinXML Fragment======== */
                            p_evtinfo->ent_binxml_frag_len = ent_binxml_frag_len;

                            if ( p_evtinfo->ent_binxml_frag_len != 0U )
                            {
                                p_evtinfo->ent_binxml_frag = alloc_mem;
                                memcpy(p_evtinfo->ent_binxml_frag,
                                                  str_val[MHSI_QC_RESULT_ELEMENT_5],
                                                  (size_t)(p_evtinfo->ent_binxml_frag_len));
                            }
                            else
                            {
                                p_evtinfo->ent_binxml_frag = NULL;
                            }
                            
                            /* ========Storing Event BinXML Fragment======== */
                            p_evtinfo->cnt_binxml_frag_len = cnt_binxml_frag_len;

                            if ( p_evtinfo->cnt_binxml_frag_len != 0U )
                            {
                                p_evtinfo->cnt_binxml_frag = (alloc_mem + p_evtinfo->ent_binxml_frag_len);
                                memcpy(p_evtinfo->cnt_binxml_frag,
                                       str_val[MHSI_QC_RESULT_ELEMENT_6],
                                       (size_t)p_evtinfo->cnt_binxml_frag_len);
                            }
                            else
                            {
                                p_evtinfo->cnt_binxml_frag = NULL;
                            }
                            
                            MHSI_QC_LOG_INFO1((
                                               "content binxml:0x%0x ent_binxml_fragbinxml:0x%0x",
                                               p_evtinfo->cnt_binxml_frag,
                                               p_evtinfo->ent_binxml_frag));
                        }

                        *(MHSI_INT_STATUS *)results = MHSI_INT_STATUS_OK;

                        MHSI_QC_LOG_INFO1((
                                "EHand: %u CHand: %u Dur: %u EvID: %u Start:%u",
                                e_handle,
                                c_handle,
                                duration,
                                event_id,
                                start_time));

                        request_info.e_handle       = e_handle;
                        request_info.seg_start_time = query_info->seg_start_time;
                        request_info.seg_end_time   = query_info->seg_end_time;

                        status = MHSI_QC_ExtractEventBasedOn_eHandle(&request_info, p_evtinfo, query_info->p_input_criteria);

                        if( status == MHSI_INT_STATUS_OK )
                        {
                            query_info->p_input_criteria->event_results_counts += 1U;
                            /* number of events in the service. */
                            event_info_ex_results->num_events += 1U;
                            /*check if the number of events requested has been already collected.*/
                            if( event_info_ex_results->num_events >=
                                query_info->p_input_criteria->event_criteria->num_of_results )
                            {
                                MHSI_QC_LOG_INFO1(("Expected Result Collected"));
                                /* return not_ok so that execute statement can stop statement execution and can return.*/
                                status = MHSI_INT_STATUS_NOT_OK;
                            }
                        }
                        else if(status == MHSI_INT_STATUS_INFO_NOT_FOUND)
                        {
                            MHSI_QC_LOG_INFO1(("Event Not Found"));
                            /* Continue with next events */
                        }
                        else
                        {
                            /* status is not ok. Reset all the result  */
                            query_info->p_input_criteria->event_results_counts -=
                                                  event_info_ex_results->num_events;
                            /* Reset the number of events for the corresponding service */
                            event_info_ex_results->num_events    = 0U;
                            event_info_ex_results->event_results = NULL;
                            MHSI_QC_LOG_ERROR((
                                        "MHSI_QC_RetrieveRequisiteEventInfo failed."));
                           *(MHSI_INT_STATUS *)results = MHSI_INT_STATUS_NOT_OK;
                            status                     = MHSI_INT_STATUS_NOT_OK;
                            
                        }
                    }
                }
                /* Start time is great than window end time */
                else if (start_time > query_info->win_end_time )
                {
                     /* Event result status is set to OK */
                    *(MHSI_INT_STATUS *)results = MHSI_INT_STATUS_OK;
                     status                     = MHSI_INT_STATUS_NOT_OK;
                }
                else
                {
                    /*nop*/
                }
            }
            else
            {
                MHSI_QC_LOG_INFO1(("OverLapping Event: EHand: %u CHand: %u Dur: %u "
                                    "EvID: %u Start:%u",
                                                e_handle,
                                                c_handle,
                                                duration,
                                                event_id,
                                                start_time));
            }
        }
        
        if (alloc_mem != NULL)
        {
            MHSI_QC_FREE(alloc_mem);
            alloc_mem = NULL;
        }
    }
    MHSI_QC_LOG_FN_EXIT(status);
    //printf("\n amitka:MHSI_QC_ExtendEventInfoCB :tid[0x%X]::status [0x%x]::Exit", SYSTEMUTIL_THR_GetTid(), status);
    return status;
}


/******************************************************************************
 *  Function Name : MHSI_QC_ExtendEventTimeWindowCB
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
static MHSI_INT_STATUS MHSI_QC_ExtendEventTimeWindowCB(
                                            void* p_arg,
                                            int32_t argc,
                                            const char** str_val,
                                            const int32_t* str_len,
                                            const int32_t* int_val,
                                            void* results)
{
    MHSI_QC_INT_QUERIED_EVENT_EXT   *p_evtinfo;
    MHSI_QC_INT_QUERY_INFO_EXT      *query_info;
    MHSI_INT_STATUS                 status = MHSI_INT_STATUS_OK;
    MHSI_API_SERVICE_REF            service_reference = { 0 };
    uint32_t                        duration;
    uint32_t                        event_id;
    uint32_t                        start_time;
    uint32_t                        c_handle;
    uint32_t                        e_handle;
    uint32_t                        num_handles;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ExtendEventTimeWindowCB");
    MHSI_QC_LOG_FN_ENTRY();

    /*
     * SELECT E.e_handle,E.c_handle,E.duration,E.event_id FROM Event AS E
     * WHERE ( for any condition );
     */

    str_val = str_val;
    str_len = str_len;

    if((p_arg != NULL) && (argc == (int32_t)MHSI_QC_RESULT_ELEMENT_4) )
    {
        query_info  = (MHSI_QC_INT_QUERY_INFO_EXT *)p_arg;
        num_handles = (query_info->num_handles);
        p_evtinfo   = query_info->p_evtinfo;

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
            MHSI_QC_GetServiceReference(&service_reference,query_info->serv_hdl);

            query_info->last_event_id = event_id;
            MHSI_QC_LOG_INFO1(("query_info->win_end_time %u,"
                            "query_info->win_start_time%u "
                            "start_time %u,(start_time+duration) %u ",
                            query_info->win_end_time,query_info->win_start_time,
                            start_time,(start_time+duration)));


            MHSI_QC_LOG_TRACE(("ts_id:0x%0x s_id:0x%0x wst %u,wet %u "
                                "e_st %u,e_et %u edur:%u",
                                service_reference.ts_id,
                                service_reference.service_id,
                                query_info->win_start_time,
                                query_info->win_end_time,
                                start_time,(start_time+duration),duration));


            /* borderline events should be included
                       * (win_end_time = start_time of event) */
                       
             if((query_info->win_end_time > start_time)&&
                (query_info->win_start_time <= (start_time+duration)))
            {
                /* Only for the first & last element in search */
                if(((query_info->win_start_time > start_time)
                    &&(!query_info->inclusive_start_time))
                    || (((start_time+duration) > query_info->win_end_time)
                    &&(!query_info->inclusive_end_time)))
                {
                    MHSI_QC_LOG_INFO1((
                       "flag is false so this result should not be included"));
                }
                else
                {
                    if(NULL != p_evtinfo)
                    {
                        p_evtinfo->e_handle = e_handle;
                        p_evtinfo->c_handle = c_handle;
                        p_evtinfo->event_id = event_id;
                        p_evtinfo->start_time = start_time;
                        p_evtinfo->duration = duration;
                    }
                    query_info->num_handles += 1U;

                    *(MHSI_INT_STATUS *)results = MHSI_INT_STATUS_OK;

                    MHSI_QC_LOG_INFO1((
                            "EHand: %u CHand: %u Dur: %u EvID: %u Start:%u",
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
            MHSI_QC_LOG_INFO1(("OverLapping Event: EHand: %u CHand: %u Dur: %u "
                                "EvID: %u Start:%u",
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
 *  Function Name : MHSI_API_ComputeSingleEventResult
 *****************************************************************************/
 /*!
 *  @brief              This interface will provide the information regarding
 *                      memory required to store one result based on the given
 *                      request fields.
 *
 *  @param[in]          request_fields - various request fields particular to
 *                                       an event that a client is interested in.
 *
 *  @param[in]          in_param_bag   - Input Param bag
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
 *                          MHSI_API_STATUS_INFO_NOT_FOUND - Information not
 *                          found.
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_ComputeSingleEventResult(
                        const MHSI_API_EVENT_REQUEST_FIELDS_EXT request_fields,
                        const MHSI_API_IN_PARAM *in_param_bag,
                        uint8_t num_of_params,
                        uint32_t *memory_size)
{
    MHSI_QC_INT_PARAM_INFO_EXT  qc_in_param;
    MHSI_API_STATUS             status = MHSI_INT_STATUS_OK;
    uint32_t                    size_of_each_result;
    uint16_t                    op_param_count;

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_ComputeSingleEventResult");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        /* Check the MHSI stat */
        if(g_mhsi_initialized != true)
        {
            MHSI_QC_LOG_ERROR(("MHSI is not Initialized"));
            status = MHSI_API_STATUS_UNINTIALIZED;
            break;
        }
        /* Validate basic information */
        if ( ( in_param_bag == NULL ) ||
             ( memory_size == NULL ) ||
             ( num_of_params == 0U )||
             ( request_fields == 0U ) )
        {
            MHSI_QC_LOG_ERROR(("Invalid Parameter"));
            status = MHSI_API_STATUS_INVALID_PARAMETER;
            break;
        }

        if ( MHSI_INT_STATUS_OK != MHSI_QC_ParseInputParamBagExt( &qc_in_param,
                                            (MHSI_API_IN_PARAM  *)in_param_bag,
                                                                num_of_params ))
        {
            MHSI_QC_LOG_ERROR(("Error in Parsing Param Bag Ext"));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        size_of_each_result = 0U;
        op_param_count      = 0U;

        if ( MHSI_INT_STATUS_OK != MHSI_QC_ComputeSingleOutputParamSize (
                                                &qc_in_param,
                                                request_fields,
                                                &size_of_each_result,
                                                &op_param_count ) )
        {
            MHSI_QC_LOG_ERROR(("Error in Size Calculation"));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        size_of_each_result += sizeof(MHSI_API_EVENT_RESULT_EXT);

        *memory_size = size_of_each_result;

        MHSI_QC_LOG_INFO1(("Single Event Result Size:%u ",*memory_size ));

    }while( false );

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_GetEvtSchemaFields
 *****************************************************************************/
 /*!
 *  @brief          This function retrieves the required fields to be
 *                  decoded from
 *                  Event BinXML as requested by client
 *                  (through request parameters).
 *
 *  @param[in]      request_fields - Fields requested
 *                                  (MHSI_API_EVENT_REQUEST_FIELDS_EXT)
 *
 *  @param[out]     required_fields - Fields to be decoded from event BinXML
 *
 *
 *****************************************************************************/
static void MHSI_QC_GetEvtSchemaFields(
                            MHSI_API_EVENT_REQUEST_FIELDS_EXT request_fields,
                            MHSI_QC_EVT_SCHEMA_FIELD *required_fields)
{
    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetEvtSchemaFields");
    MHSI_QC_LOG_FN_ENTRY();

    *required_fields = 0U;

    if (request_fields & MHSI_API_EVENT_REQUEST_FIELDS_PURCHASE_INFO_EXT)
    {
        *required_fields |= MHSI_QC_EVT_SCHEMA_FIELD_PURCHASE;
    }

    MHSI_QC_LOG_INFO1((
            "Required fields from Event BinXML: 0x%X", *required_fields));
    MHSI_QC_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MHSI_QC_GetContentSchemaFields
 *****************************************************************************/
 /*!
 *  @brief          This function retrieves the required fields
 *                  to be decoded from
 *                  Content BinXML as requested by client
 *                  (through request parameters).
 *
 *  @param[in]      request_fields -
 *                  Fields requested (MHSI_API_EVENT_REQUEST_FIELDS)
 *
 *  @param[out]     required_fields - Fields to be decoded from content BinXML
 *
 *
 *****************************************************************************/
static void MHSI_QC_GetContentSchemaFields(
                        MHSI_API_EVENT_REQUEST_FIELDS_EXT request_fields,
                        MHSI_QC_CONT_SCHEMA_FIELD *required_fields)
{
    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetContentSchemaFields");
    MHSI_QC_LOG_FN_ENTRY();

    *required_fields = 0U;

    MHSI_QC_LOG_INFO1((
            "Required fields from Content BinXML: 0x%X", *required_fields));
    MHSI_QC_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/*******************************************************************************
 *  Function Name : MHSI_QC_ExtendEventPrepEventStmt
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
static MHSI_INT_STATUS MHSI_QC_ExtendEventPrepEventStmt( MHSI_QC_DB_SLOT* slot,
                                                         uint32_t query_type )
{
    MHSI_INT_STATUS                 status;
    SYSTEM_STATUS                   db_status;
    DBENGINE_API_Stmt               **prep_stmt;
    MHSI_QC_QUERY_TYPE_EVENT_EXT    qc_queryType;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ExtendEventPrepEventStmt");
    MHSI_QC_LOG_FN_ENTRY();

    status = MHSI_INT_STATUS_OK;
    db_status = DBENGINE_API_STATUS_ERROR;
    prep_stmt = NULL;

    do
    {
        if((MHSI_QC_GET_DB_ELEMENT_STATE(
                                    slot->prep_state,
                                    query_type)) == false)
        {
            switch (query_type)
            {
                case QUERY_GET_EVENT_USING_C_AND_E_HANDLE_PREPARED:
                    prep_stmt = &(
                    slot->prep_stmt.evt_prep_stmt
                        .prep_stmt_get_info_using_e_handle);

                    qc_queryType = MHSI_QC_QUERY_TYPE_EVENT_EXT_BY_EHANDLE;
                    break;
                case QUERY_GET_EHANDLE_USING_TIME_PREPARED:
                    prep_stmt = &(
                    slot->prep_stmt.evt_prep_stmt
                        .prep_stmt_get_info_using_time_handle);
                    qc_queryType = MHSI_QC_QUERY_TYPE_EVENT_EXT_BY_TIME_HANDLE;
                    break;
                case QUERY_GET_EHANDLE_USING_TIME_PREPARED_EX:
                     prep_stmt = &(
                     slot->prep_stmt.evt_prep_stmt
                          .prep_stmt_get_info_using_time_handle_ex);
                     qc_queryType = MHSI_QC_QUERY_TYPE_EVENT_EXT_BY_TIME_HANDLE_EX;
                     break;
                default:
                    prep_stmt = NULL;
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
            }

            if ( MHSI_INT_STATUS_OK == status )
            {
                db_status = DBENGINE_API_Prepare(
                        slot->db_handle,
                        gs_mhsi_qc_ext_event_query[qc_queryType].query_string,
                        -1,
                        prep_stmt,
                        NULL);

                if(DBENGINE_API_STATUS_OK != db_status)
                {
                    MHSI_QC_LOG_ERROR(("status = %d error message = %s",
                                       db_status,
                                       MHSI_QC_DBErrorMsg(slot->db_handle)));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                MHSI_QC_SET_DB_ELEMENT_STATE(
                                        slot->prep_state,
                                        query_type);
            }
        }

    }while(false);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_ExtenedEventFinaliseEventStmt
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
MHSI_INT_STATUS MHSI_QC_ExtenedEventFinaliseEventStmt(MHSI_QC_DB_SLOT* slot)
{
    MHSI_INT_STATUS     status;
    SYSTEM_STATUS       db_status;
    DBENGINE_API_Stmt   **prep_stmt;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ExtenedEventFinaliseEventStmt");
    MHSI_QC_LOG_FN_ENTRY();

    status = MHSI_INT_STATUS_OK;
    db_status = DBENGINE_API_STATUS_ERROR;
    prep_stmt = NULL;

    do
    {
        if((MHSI_QC_GET_DB_ELEMENT_STATE(
                        slot->prep_state,
                        QUERY_GET_EVENT_USING_C_AND_E_HANDLE_PREPARED)) ==
                            QUERY_GET_EVENT_USING_C_AND_E_HANDLE_PREPARED )
        {
            db_status = DBENGINE_API_Finalize(
              slot->prep_stmt.evt_prep_stmt.prep_stmt_get_info_using_e_handle);

            if(DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL((
                 "Finalisation of QUERY_GET_EVENT_USING_C_AND_E_HANDLE_PREPARED "
                 "failed. status:%d\n error:%s\n", db_status,
                 MHSI_QC_DBErrorMsg(slot->db_handle)));

                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            MHSI_QC_RESET_DB_ELEMENT_STATE(
                                slot->prep_state,
                                QUERY_GET_EVENT_USING_C_AND_E_HANDLE_PREPARED);
        }

        if((MHSI_QC_GET_DB_ELEMENT_STATE(
                    slot->prep_state,
                    QUERY_GET_EHANDLE_USING_TIME_PREPARED)) ==
                            QUERY_GET_EHANDLE_USING_TIME_PREPARED )
        {
            db_status = DBENGINE_API_Finalize(
              slot->prep_stmt.evt_prep_stmt.prep_stmt_get_info_using_time_handle);

            if(DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL((
                    "Finalisation of QUERY_GET_EHANDLE_USING_TIME_PREPARED "
                    "failed. status:%d\n error:%s\n", db_status,
                    MHSI_QC_DBErrorMsg(slot->db_handle)));

                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            MHSI_QC_RESET_DB_ELEMENT_STATE(
                                    slot->prep_state,
                                    QUERY_GET_EHANDLE_USING_TIME_PREPARED);
        }

        if((MHSI_QC_GET_DB_ELEMENT_STATE(
                    slot->prep_state,
                    QUERY_GET_EHANDLE_USING_TIME_PREPARED_EX)) ==
                            QUERY_GET_EHANDLE_USING_TIME_PREPARED_EX )
        {
            db_status = DBENGINE_API_Finalize(
              slot->prep_stmt.evt_prep_stmt.prep_stmt_get_info_using_time_handle_ex);

            if(DBENGINE_API_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_FATAL((
                    "Finalisation of QUERY_GET_EHANDLE_USING_TIME_PREPARED_EX "
                    "failed. status:%d\n error:%s\n", db_status,
                    MHSI_QC_DBErrorMsg(slot->db_handle)));

                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            MHSI_QC_RESET_DB_ELEMENT_STATE(
                                    slot->prep_state,
                                    QUERY_GET_EHANDLE_USING_TIME_PREPARED_EX);
        }

    }while(false);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

