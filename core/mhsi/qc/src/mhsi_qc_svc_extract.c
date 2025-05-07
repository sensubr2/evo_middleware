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
*  Task/Module Name            : Complete Service Extractor / Query Controller
*  File Name                   : mhsi_qc_svc_extract.c
*  Author                      : Harsha Kumar S.
*  Originated                  : 12/04/2011
*
*  Description                 : This source file implements the functinality
*                                to extract service information based
*                                on the generic API interface design.
*
******************************************************************************/
/* ANSI Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <stdio.h>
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

/**
 * Macro for safely concatenating two strings into buffer.
 * The buffer must be at least #MHSI_QC_BIG_QUERY_BUFFER_SIZE bytes in size!
 */
#define MHSI_QC_REL_STRNCAT(to_str, from_str)  \
                MHSI_QC_REL_Strncat((to_str), (from_str), __LINE__)


extern bool g_mhsi_initialized;
extern MHSI_QC_SVC_FILTER_LIST_PROP g_mhsi_svcfilter_prop;

typedef uint32_t MHSI_API_ServiceIterator_Handle;

static MHSI_QC_SERVICE_LIST_SESSION
    f_mhsi_qc_service_list_session[MHSI_QC_MAX_NUM_SERVICE_LIST_SESSIONS];

static MHSI_INT_STATUS MHSI_QC_PopulateSvcListResults(
                                    const MHSI_API_INPUT_SERVICE_LIST_RETRIEVE *retrieval_criteria,
                                    MHSI_API_OUTPUT_SERVICE_INFO *service_info,
                                    DBENGINE_API_Stmt *prep_stmt,
                                    MHSI_QC_SVC_LIST_QUERY_TYPE query_type,
                                    MHSI_API_SERVICE_REQUEST_FIELDS request_fields);

MHSI_API_STATUS MHSI_QC_ServiceListCreateSession(MHSI_API_LIST_HANDLE *list_handle);

MHSI_API_STATUS MHSI_QC_ServiceListDestroySession(MHSI_API_LIST_HANDLE list_handle);

MHSI_INT_STATUS MHSI_QC_ValidateServiceListHandle(MHSI_API_LIST_HANDLE list_handle);

static void MHSI_QC_GetRequiredInputFields(
                                     MHSI_API_SERVICE_REQUEST_FIELDS requested_fields,
                                     uint32_t *expected_input_fields);

/*******************************************************************************
 *  Function Name : MHSI_QC_ComputeSingleResultMemory
 ******************************************************************************/
 /*!
 *  @brief          To compute memory required for single result.
 *
 *  @param[in]      service_params - bitmask to signify the parameters client is
 *                                   interested in.
 *
 *  @param[out]     param_count - total number of parameters.
 *
 *  @return         Returns the size per request.
 ******************************************************************************/
static uint32_t MHSI_QC_ComputeSingleSvcResultMemory(MHSI_API_SERVICE_REQUEST_FIELDS service_params,
                                            uint32_t *param_count)
{
     uint32_t total_size = 0U;
     uint32_t num_params = 1U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_ComputeMemorySize");
    MHSI_QC_LOG_FN_ENTRY();

    /* Size of Service triplet */
    total_size += sizeof(MHSI_API_SERVICE_REF);
    total_size += sizeof(MHSI_API_OUT_PARAM_BAG_PARAMETER);

    if(service_params & MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_FLAGS)
    {
        total_size += sizeof(MHSI_API_OUT_PARAM_BAG_PARAMETER);
        num_params++;
    }
    if(service_params & MHSI_API_SERVICE_REQUEST_FIELDS_STREAMING_POLICY)
    {
        total_size += sizeof(MHSI_API_OUT_PARAM_BAG_PARAMETER);
        num_params++;
    }

    if(service_params & MHSI_API_SERVICE_REQUEST_FIELDS_OFFER_ID)
    {
        total_size += sizeof(MHSI_API_OUT_PARAM_BAG_PARAMETER);
        total_size += sizeof(MHSI_API_OUT_PARAM_SERVICE_OFFER_IDS);
        total_size += (MHSI_QC_MAX_OFFER_IDS * sizeof(uint32_t));
        num_params++;
    }

    if(service_params & MHSI_API_SERVICE_REQUEST_FIELDS_URI)
    {
        total_size += sizeof(MHSI_API_OUT_PARAM_BAG_PARAMETER);
        total_size += sizeof(MHSI_API_PLAIN_STRING);
        total_size += (MHSI_QC_SERVICE_MEDIA_LIST * sizeof(uint8_t));
        num_params++;
    }

    if(service_params & MHSI_API_SERVICE_REQUEST_FIELDS_LCN)
    {
        total_size += sizeof(MHSI_API_OUT_PARAM_BAG_PARAMETER);
        num_params++;
    }

    if(service_params & MHSI_API_SERVICE_REQUEST_FIELDS_KEY)
    {
        total_size += sizeof(MHSI_API_OUT_PARAM_BAG_PARAMETER);
        total_size += sizeof(MHSI_API_PLAIN_STRING);
        total_size += (MHSI_QC_MAX_SERVICE_KEY_LENGTH * sizeof(uint8_t));
        num_params++;
    }

    if(service_params & MHSI_API_SERVICE_REQUEST_FIELDS_QUERY_RESULT)
    {
        total_size += sizeof(MHSI_API_OUT_PARAM_BAG_PARAMETER);
        num_params++;
    }

    total_size += sizeof(MHSI_API_OUTPUT_PARAM_SERVICE_INFO);

    *param_count = num_params;

    MHSI_QC_LOG_INFO1((" Total Size :%u ",total_size));

    MHSI_QC_LOG_FN_EXIT(0);
    return total_size;
}

/******************************************************************************
 *  Function Name : MHSI_API_ComputeSingleResultMemorySize
 *****************************************************************************/
 /*!
 *  @brief              This interface will provide the information regarding
 *                      memory required to store one result based on the given
 *                      request fields.
 *
 *  @param[in]          request_fields - fields to be included in result
 *
 *
 *  @param[out]         memory_size - size calculated by MHSI based on the
 *                                    request fields, by this client shall know
 *                                    and allocate a chunk of memory per result,
 *                                    if 'n' results are required, client has to
 *                                    allocate 'n' times the size.
 *                                    When making a query, the client provides a
 *                                    pointer to this memory.
 *                                    This chunk shall be used by MHSI to store
 *                                    the results so that client can
 *                                    retrieve them later.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Some error occurred.
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               No change in MHSI state
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_ComputeSingleResultMemorySize(
                            const MHSI_API_MEMORY_COMPUTATION_INPUTS *request_fields,
                            uint32_t *memory_size)

{
    MHSI_API_STATUS status = MHSI_API_STATUS_OK;
    uint32_t total_size;
    uint32_t num_params;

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

        total_size = 0U;

        if (MHSI_API_COMPUTE_MEMORY_REQUEST_TYPE_SERVICE == request_fields->request_type)
        {
            total_size += MHSI_QC_ComputeSingleSvcResultMemory(request_fields->request.service,&num_params);
        }
        else if (MHSI_API_COMPUTE_MEMORY_REQUEST_TYPE_SERVICE_GROUP == request_fields->request_type)
        {
            total_size += MHSI_QC_ServiceGroupList_ComputeSingleResultMemory(request_fields->request.service,&num_params);
        }
        else
        {
            MHSI_QC_LOG_ERROR(("Invalid request type 0x%X",request_fields->request_type));
            status = MHSI_API_STATUS_INVALID_PARAMETER;
        }
        *memory_size = total_size ;

        MHSI_QC_LOG_INFO1(("ActSize:%u ",*memory_size));

    }while(false);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
 *  Function Name : MHSI_QC_DynamicServiceDBCallback
 ******************************************************************************/
 /*!
 *  @brief          This function is the SQL callback invoked on executing
 *                  the dynamic query.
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
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_DynamicServiceDBCallback(
                                                void           *p_arg,
                                                int32_t         argc,
                                                const char    **pp_str_vals,
                                                const int32_t  *p_str_lens,
                                                const int32_t  *p_int_vals,
                                                void*           results)
{
    MHSI_INT_SVC_QUERY_INFO *query_info = (MHSI_INT_SVC_QUERY_INFO *)p_arg;
    MHSI_INT_STATUS          status     = MHSI_INT_STATUS_OK;
    uint32_t                 string_len;
    uint32_t                 ii;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_DynamicServiceDBCallback");

    pp_str_vals = pp_str_vals;

    MHSI_QC_LOG_INFO2(("Returned service info:"));
    for (ii = 0u; ii < argc; ii++)
    {
        MHSI_QC_LOG_INFO2(("%u: [ %u %u '%s']",
                           ii,
                           p_int_vals[ii],
                           p_str_lens[ii],
                           pp_str_vals[ii]));
    }

    if ((query_info)->request_fields & MHSI_API_SERVICE_REQUEST_FIELDS_QUERY_RESULT)
    {
        if (p_int_vals[MHSI_QC_RESULT_ELEMENT_0] > 0)
        {
            (query_info)->query_result = MHSI_API_SVC_QUERY_RESULT_SVC_PRESENT_IN_SVC_GROUPS;
        }
        else
        {
            (query_info)->query_result = MHSI_API_SVC_QUERY_RESULT_SVC_NOT_PRESENT_IN_SVC_GROUPS;
        }
    }
    else
    {
        if ((argc > MHSI_QC_RESULT_ELEMENT_4) &&
            (pp_str_vals[MHSI_QC_RESULT_ELEMENT_4]))
        {
            (query_info)->svc_binxml_frag = (uint8_t *)MHSI_QC_MALLOC(
                                    (uint32_t)p_str_lens[MHSI_QC_RESULT_ELEMENT_4] + 1U);

            memcpy((query_info)->svc_binxml_frag,
                   pp_str_vals[MHSI_QC_RESULT_ELEMENT_4],
                   (size_t)p_str_lens[MHSI_QC_RESULT_ELEMENT_4]);

            ((query_info)->svc_binxml_frag)[p_str_lens[MHSI_QC_RESULT_ELEMENT_4]] = NULL_TERMINATOR;
        }

        if ((argc > MHSI_QC_RESULT_ELEMENT_5) &&
            (pp_str_vals[MHSI_QC_RESULT_ELEMENT_5]))
        {
            string_len = (MHSI_QC_MAX_SERVICE_KEY_LENGTH - 1U);

            if (((p_str_lens[MHSI_QC_RESULT_ELEMENT_5] + (size_t)1U)) <= (size_t)(MHSI_QC_MAX_SERVICE_KEY_LENGTH))
            {
                string_len = p_str_lens[MHSI_QC_RESULT_ELEMENT_5];
            }

            memcpy((query_info)->svc_key,
                   pp_str_vals[MHSI_QC_RESULT_ELEMENT_5],
                   (size_t)string_len);

            if (true == MHSI_CFG_UsingServiceKeyReference())
            {
                query_info->service_key = ((uint16_t)(atoi((char*)query_info->svc_key)));
                MHSI_QC_LOG_INFO2(("Set service key: %u", query_info->service_key));
            }
        }
    }

    return status;
}


/*******************************************************************************
 *  Function Name : MHSI_QC_PopulateByServiceReference
 ******************************************************************************/
 /*!
 *  @brief          To populate the param bag in the given memory chunk.
 *
 *  @param[in/out]  query_info - info to be/will be filled in output param bag
 *
 *  @param[in/out]  int_service_criteria - input service criteria.
 *
 *  @return         Returns the size per request.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_PopulateByServiceReference(
                                    MHSI_INT_SVC_QUERY_INFO *query_info,
                                    const MHSI_INT_SERVICE_CRITERIA *int_service_criteria )
{

    uint32_t total_size;
    uint32_t param_count;
    uint32_t result_offset;
    uint32_t size_of_each_result;
    uint32_t op_param_count;
    uint8_t *mem_index;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    bool decode_necessary = false;
    bool data_not_present = false;
    MHSI_QC_SERVICE_SCHEMA_FIELDS service_schema_fields;
    MHSI_QC_BINXML_PARAM binxml_param;
    MHSI_API_OUT_PARAM_BAG_PARAMETER *result_param_bag;
    MHSI_API_OUT_PARAM_BAG_PARAMETER *output_param_bag;
    MHSI_API_OUTPUT_PARAM_SERVICE_INFO *svc_results;
    MHSI_API_INPUT_SERVICE_INFO *svc_criteria;
    MHSI_API_SERVICE_REF *svc_ref;
    MHSI_API_SERVICE_FLAGS service_flags;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_PopulateByServiceReference");
    MHSI_QC_LOG_FN_ENTRY();

    svc_criteria = int_service_criteria->service_criteria;
    result_offset = int_service_criteria->output_info->numResults;

    size_of_each_result = MHSI_QC_ComputeSingleSvcResultMemory(svc_criteria->request_fields,
                                                            &op_param_count);

    memset(
        &(service_schema_fields),
        0xFF,
        sizeof(MHSI_QC_SERVICE_SCHEMA_FIELDS));

    service_schema_fields.media_list = NULL;

    do
    {
        if(svc_criteria->request_fields & MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_FLAGS)
        {
            MHSI_QC_LOG_INFO1(("Service Flags expected"));
            service_schema_fields.required_fields |= MHSI_QC_SVC_SCHEMA_FIELD_SERVICE_FLAGS;
            decode_necessary = true;
        }

        if(svc_criteria->request_fields & MHSI_API_SERVICE_REQUEST_FIELDS_STREAMING_POLICY)
        {
            MHSI_QC_LOG_INFO1(("Streaming policy expected"));
            service_schema_fields.required_fields |= MHSI_QC_SVC_SCHEMA_FIELD_STREAMING_POLICY;
            decode_necessary = true;
        }

        if(svc_criteria->request_fields & MHSI_API_SERVICE_REQUEST_FIELDS_OFFER_ID)
        {
            MHSI_QC_LOG_INFO1(("Offer IDs expected"));
            service_schema_fields.required_fields |= MHSI_QC_SVC_SCHEMA_FIELD_OFFER_ID;
            decode_necessary = true;
        }

        if(svc_criteria->request_fields & MHSI_API_SERVICE_REQUEST_FIELDS_URI)
        {
            MHSI_QC_LOG_INFO1(("Logo URI expected"));
            service_schema_fields.required_fields |= MHSI_QC_SVC_SCHEMA_FIELD_URI;
            decode_necessary = true;
        }

        binxml_param.schema_type = MHSI_QC_XML_SCHEMA_TYPE_SERVICE;
        binxml_param.tag = NULL;
        binxml_param.binxml_output.svc_schema_output = &service_schema_fields;

        if (NULL != query_info->svc_binxml_frag)
        {
            if(decode_necessary)
            {
                status = MHSI_QC_BinXMLDecodeResourceManagement(MHSI_QC_XML_SCHEMA_TYPE_SERVICE,
                                                        (void *)&service_schema_fields,
                                                        true);
                if (MHSI_INT_STATUS_OK != status)
                {
                    MHSI_QC_LOG_ERROR(("Resource allocation failed for BinXML decoding."));
                    break;
                }

                MHSI_QC_LOG_INFO1(("Decoding BinXML"));
                status = MHSI_QC_DecodeBinXML(
                                            (char *)query_info->svc_binxml_frag,
                                            &binxml_param);

                if(MHSI_INT_STATUS_OK != status)
                {
                    MHSI_QC_LOG_ERROR(("Decoding of Service BinXML failed."));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
            }
            else
            {
                MHSI_QC_LOG_WARN(("BinXML not decoded since none of the binXML data is requested"));
            }
        }
        else
        {
            MHSI_QC_LOG_INFO1(("BinXML fragment is not found"));
            data_not_present = true;
            status = MHSI_INT_STATUS_OK;
        }

        /*==================================================================================================
        memchunk:
        |+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++|
        |_______________________MHSI_API_OUTPUT_PARAM_SERVICE_INFO 1__________________________|-->PB1(for Service 1)
        |_______________________MHSI_API_OUTPUT_PARAM_SERVICE_INFO 2__________________________|-->PB2(for Service 2)
        |_____________________________________________________________________________________|
        |_____________________________________________________________________________________|
        |PB for param 1| PB for param 2|.........||memory for pointers of param 1|memory for  |--> size of
        |pointers of param 2||.............                        (for PB1(Service 1))       |each result
        |-------------------------------------------------------------------------------------|
        |PB for param 1| PB for param 2|.........||memory for pointers of param 1|memory for  |
        |pointers of param 2||.............                        (for PB2(Service 2))       |
        |-------------------------------------------------------------------------------------|                                                                                     |
        |                                                                                     |
        |-------------------------------------------------------------------------------------|
        |                                                                                     |
        |+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++|
        =================================================================================================*/

        total_size  = 0U;
        param_count = 0U;


        svc_results =(MHSI_API_OUTPUT_PARAM_SERVICE_INFO *)svc_criteria->memory_chunk
                        + result_offset;

        mem_index = (uint8_t *)svc_criteria->memory_chunk
                    +(svc_criteria->num_of_results * sizeof(MHSI_API_OUTPUT_PARAM_SERVICE_INFO))
                    +(result_offset*size_of_each_result);

        MHSI_PTR_ASSIGN((mem_index + total_size), MHSI_API_OUT_PARAM_BAG_PARAMETER*, result_param_bag);
        total_size += ((uint32_t)sizeof(MHSI_API_OUT_PARAM_BAG_PARAMETER) * (uint32_t)op_param_count );

        svc_results->result_param_bag = result_param_bag;
        svc_results->num_of_result_params = 0U;

        /* ===== Service Ref Information ==== */
        if (true == MHSI_CFG_UsingServiceKeyReference())
        {
            MHSI_PTR_ASSIGN((result_param_bag + param_count), MHSI_API_OUT_PARAM_BAG_PARAMETER*, output_param_bag);

            MHSI_QC_LOG_INFO1(("Populated service key: %u", query_info->service_key));

            output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_SERVICE_KEY;
            output_param_bag->validity      = MHSI_API_PARAMETER_VALIDITY_VALID;
            output_param_bag->element.int_value = query_info->service_key;
            ++param_count;
        }
        else
        {
            MHSI_PTR_ASSIGN((result_param_bag + param_count), MHSI_API_OUT_PARAM_BAG_PARAMETER*, output_param_bag);
            MHSI_PTR_ASSIGN((mem_index + total_size), MHSI_API_SERVICE_REF*, svc_ref);
            total_size += (uint32_t)sizeof(MHSI_API_SERVICE_REF);

            svc_ref->service_id = query_info->service_ref.service_id;
            svc_ref->ts_id      = query_info->service_ref.ts_id;
            svc_ref->network_id = query_info->service_ref.network_id;

            MHSI_QC_LOG_INFO1(("Populated service triplet: SVC ID %u : TS ID %u : NW ID %u",
                               query_info->service_ref.service_id,
                               query_info->service_ref.ts_id,
                               query_info->service_ref.network_id));

            output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_TRIPLET;
            output_param_bag->validity      = MHSI_API_PARAMETER_VALIDITY_VALID;
            output_param_bag->element.aggr_data.pdata    = (void *)svc_ref;
            output_param_bag->element.aggr_data.data_len = sizeof(MHSI_API_SERVICE_REF);
            ++param_count;
        }

        if(false == data_not_present)
        {
            /* ===== Service Flags Information ==== */
            if(MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_FLAGS & svc_criteria->request_fields)
            {
                MHSI_PTR_ASSIGN((result_param_bag + param_count), MHSI_API_OUT_PARAM_BAG_PARAMETER*, output_param_bag);

                /* Retrieve flags from decoded binXML and merge it with the one in cache */
                if(service_schema_fields.service_flags != MHSI_INT_INVALID_NUMBER)
                {
                    service_flags = (MHSI_API_SERVICE_FLAGS)service_schema_fields.service_flags;

                    /* Merge binXML and cache flags */
                    if (true == MHSI_CFG_UsingServiceKeyReference())
                    {
                        MHSI_QC_UpdateServiceFlagsFromCacheByKey(query_info->service_key, &service_flags);
                    }
                    else
                    {
                        MHSI_QC_UpdateServiceFlagsFromCacheByRef(&query_info->service_ref, &service_flags);
                    }
                    MHSI_QC_LOG_INFO1(("Service flags: %u", service_flags));

                    output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_FLAGS;
                    output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                    output_param_bag->element.int_value = (uint32_t)service_flags;

                }
                else
                {
                    MHSI_QC_LOG_WARN(("Service flags not found"));
                    output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_FLAGS;
                    output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
                    output_param_bag->element.int_value = 0U;
                }
                param_count++;
            }

            /* ===== streaming policy info ==== */
            if(MHSI_API_SERVICE_REQUEST_FIELDS_STREAMING_POLICY  & svc_criteria->request_fields){
                uint32_t policy;

                MHSI_PTR_ASSIGN((result_param_bag + param_count), MHSI_API_OUT_PARAM_BAG_PARAMETER*, output_param_bag);
                if(MHSI_INT_INVALID_NUMBER != service_schema_fields.streaming_policy){
                    policy = service_schema_fields.streaming_policy;

                    MHSI_QC_LOG_INFO1(("Streaming policy: %u", policy));

                    output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_STREAMING_POLICY;
                    output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                    output_param_bag->element.int_value = policy;
                    }
                 else
                    {
                    MHSI_QC_LOG_WARN(("Streaming policy not found"));
                    output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_STREAMING_POLICY;
                    output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
                    output_param_bag->element.int_value = 0U;
                    }
                 param_count++;

             }

            /* ===== Service key info ==== */
            if(MHSI_API_SERVICE_REQUEST_FIELDS_KEY & svc_criteria->request_fields)
            {
                uint8_t *key;
                uint32_t length = 0U;

                MHSI_PTR_ASSIGN((result_param_bag + param_count), MHSI_API_OUT_PARAM_BAG_PARAMETER*, output_param_bag);

                length = (strlen((char *)query_info->svc_key) + 1);

                if(length > 1U )
                {
                    MHSI_QC_LOG_INFO1(("Service key length: %u",length));

                    MHSI_PTR_ASSIGN((mem_index + total_size), uint8_t*, key);
                    total_size += sizeof(uint8_t) * length;

                    memcpy(key,query_info->svc_key,length);

                    output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_KEY;
                    output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                    output_param_bag->element.string_data.string_type = MHSI_API_STRING_TYPE_PLAINSTRING;
                    output_param_bag->element.string_data.string_element.plain_string.string = (void *)key;
                    output_param_bag->element.string_data.string_element.plain_string.string_length = length;
                }
                else
                {
                    MHSI_QC_LOG_WARN(("Service Key not found"));
                    output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_KEY;
                    output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
                }
                param_count++;
            }
            /* ===== Offer ID Information ==== */
            if(MHSI_API_SERVICE_REQUEST_FIELDS_OFFER_ID & svc_criteria->request_fields)
            {
                MHSI_API_OUT_PARAM_SERVICE_OFFER_IDS *offerIds;
                uint32_t *offerIdList;
                uint32_t count;

                MHSI_PTR_ASSIGN((result_param_bag + param_count), MHSI_API_OUT_PARAM_BAG_PARAMETER*, output_param_bag);

                if(service_schema_fields.offer_id_index != 0xFFFFFFFFU )
                {
                    MHSI_PTR_ASSIGN((mem_index + total_size), MHSI_API_OUT_PARAM_SERVICE_OFFER_IDS*, offerIds);

                    total_size += sizeof(MHSI_API_OUT_PARAM_SERVICE_OFFER_IDS);

                    /* Index starts from 0, so total number of Ids = last index + 1 */
                    offerIds->numOfferIds = service_schema_fields.offer_id_index + 1U;

                    MHSI_QC_LOG_INFO1(("Num Offer IDs: %u",offerIds->numOfferIds));

                    MHSI_PTR_ASSIGN((mem_index + total_size), uint32_t*, offerIdList);
                    total_size += (uint32_t)(sizeof(uint32_t) * offerIds->numOfferIds);

                    for(count=0; count < offerIds->numOfferIds; count++)
                    {
                        offerIdList[count] = service_schema_fields.offer_id[count];
                    }

                    offerIds->offerIds = offerIdList;

                    output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_OFFER_ID;
                    output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                    output_param_bag->element.aggr_data.pdata = (void *)offerIds;
                    output_param_bag->element.aggr_data.data_len = sizeof(offerIds) +
                                                                   (sizeof(uint32_t) * offerIds->numOfferIds);
                }
                else
                {
                    MHSI_QC_LOG_WARN(("Offer ID list not found"));
                    output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_OFFER_ID;
                    output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
                }
                param_count++;
            }

            /* ===== Logo URI Information ==== */
            if(MHSI_API_SERVICE_REQUEST_FIELDS_URI & svc_criteria->request_fields)
            {
                uint8_t *uri;
                uint32_t length = 0U;
                int32_t pref_lang_index = MHSI_QC_INVALID_MEDIA_LIST_INDEX;

                MHSI_PTR_ASSIGN((result_param_bag + param_count), MHSI_API_OUT_PARAM_BAG_PARAMETER*, output_param_bag);
                output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_LOGO_URI;
                output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
                param_count++;

                if (service_schema_fields.media_list_index != MHSI_QC_INVALID_MEDIA_LIST_INDEX)
                {
                    MHSI_QC_TOOLS_GetPreferredLangMediaListIndex(service_schema_fields.media_list, service_schema_fields.media_list_index, &pref_lang_index);

                    /* setting to the first available uri if none match, behavior To be confirmed whether to fall back to
                       first available or return nothing, as of now keeping the behavior as it was previously */
                    if (pref_lang_index == MHSI_QC_INVALID_MEDIA_LIST_INDEX)
                    {
                        pref_lang_index = 0;
                    }

                    length = (strlen((char *)service_schema_fields.media_list[pref_lang_index].uri) + 1);

                    if(length != 1U )
                    {
                        MHSI_QC_LOG_INFO1(("Logo URI length: %u",length));

                        MHSI_PTR_ASSIGN((mem_index + total_size), uint8_t*, uri);
                        total_size += sizeof(uint8_t) * length;
                        total_size = MHSI_ALIGN4(total_size);

                        memcpy(uri,service_schema_fields.media_list[pref_lang_index].uri,length);

                        output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_LOGO_URI;
                        output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                        output_param_bag->element.string_data.string_type = MHSI_API_STRING_TYPE_PLAINSTRING;
                        output_param_bag->element.string_data.string_element.plain_string.string = (void *)uri;
                        output_param_bag->element.string_data.string_element.plain_string.string_length = length;
                    }
                }
                else
                {
                    MHSI_QC_LOG_WARN(("Service Logo URI not found - No media list object in service.BinXML"));
                }
            }
        }
        else if(MHSI_API_SERVICE_REQUEST_FIELDS_QUERY_RESULT & svc_criteria->request_fields)
        {
            MHSI_PTR_ASSIGN((result_param_bag + param_count), MHSI_API_OUT_PARAM_BAG_PARAMETER*, output_param_bag);

            output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SVC_QUERY_RESULT;

            if (query_info->query_result != MHSI_API_SVC_QUERY_RESULT_UNDEF)
            {
                MHSI_QC_LOG_INFO1(("Query result: 0x%x", query_info->query_result));
                output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                output_param_bag->element.int_value = (uint32_t)query_info->query_result;
                status = MHSI_INT_STATUS_OK;
            }
            else
            {
                MHSI_QC_LOG_INFO1(("Query result NOT found"));
                output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
            }

            param_count++;
        }
        else
        {
            MHSI_QC_LOG_INFO1(("Data not present for this service"));
            status = MHSI_INT_STATUS_PARTIAL;
        }

        svc_results->num_of_result_params = param_count;
        int_service_criteria->output_info->numResults += 1U;

        MHSI_QC_LOG_INFO1(("Total number of results populated(numResults): %u",int_service_criteria->output_info->numResults));

        /* free up any resources used for BinXML decoding */
        (void)MHSI_QC_BinXMLDecodeResourceManagement(MHSI_QC_XML_SCHEMA_TYPE_SERVICE,
                                                     (void *)&service_schema_fields,
                                                     false);

    }while(false);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_BuildDynQueryResult
 ******************************************************************************/
/*!
 *  @brief          Builds result type dynamic query based on query info.
 *
 *  @param[in]      p_query_info   - Query info to use.
 *  @param[out]     p_query_buffer - Query buffer to add SQL to.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK     - SQL query created successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_BuildDynQueryResult(MHSI_INT_SVC_QUERY_INFO *p_query_info,
                                                   char                    *p_query_buffer)
/******************************************************************************/
{
    uint16_t              string_length     = 0U;
    uint16_t              group_id_count    = 0U;
    MHSI_INT_STATUS       status            = MHSI_INT_STATUS_OK;
    int                   chars_appended    = 0;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_BuildDynQueryResult");
    MHSI_QC_LOG_FN_ENTRY();

    /* The aim of the query is to find whether the given service belongs to any of the given service group IDs.
       In order to perform that we need to link ServiceGroup, Service and GroupServiceLink table. In the following query,
       for the given service triplet, all the service group IDs it belongs to, are verified whether it presents in the provided list of service group IDs. */
    MHSI_QC_REL_STRNCAT(p_query_buffer, "SELECT COUNT(sg.service_group_id) "
                                        "FROM ServiceGroup as sg, Service as svc, GroupServiceLink as gsl "
                                        "WHERE "
                                        "sg.sg_handle = gsl.sg_handle AND "
                                        "gsl.s_handle = svc.s_handle  AND "
                                        "sg.service_group_id IN (");
    string_length = strlen(p_query_buffer);

    /* Embed the service group ID(s) provided as input parameter in the query string (separated by comma) */
    for (group_id_count = 0U; group_id_count < p_query_info->num_of_svc_group_ids; ++group_id_count)
    {
        chars_appended = snprintf((p_query_buffer + string_length),
                                  (MHSI_QC_BIG_QUERY_BUFFER_SIZE - string_length),
                                  "%d%c",
                                  p_query_info->service_group_ids[group_id_count],
                                  (group_id_count == p_query_info->num_of_svc_group_ids -1)?')':',');

        if (chars_appended > 0)
        {
            string_length += (uint16_t)chars_appended;
        }
        else
        {
            MHSI_QC_LOG_ERROR(("Query formation failed"));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }
    }

    if (MHSI_INT_STATUS_OK == status)
    {
        if (true == MHSI_CFG_UsingServiceKeyReference())
        {
            chars_appended = snprintf((p_query_buffer + string_length),
                                      (MHSI_QC_BIG_QUERY_BUFFER_SIZE - string_length),
                                      " AND svc.key = '%u' ;",
                                      p_query_info->service_key);
            if (chars_appended <= 0)
            {
                MHSI_QC_LOG_ERROR(("Query formation failed"));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }
        else
        {
            /* Embed the service triplet in the query string for which the query has to be made */
            chars_appended = snprintf((p_query_buffer + string_length),
                                      (MHSI_QC_BIG_QUERY_BUFFER_SIZE - string_length),
                                      " AND svc.service_id = %d AND"
                                      " svc.ts_id = %d AND"
                                      " svc.network_id = %d ;",
                                      p_query_info->service_ref.service_id,
                                      p_query_info->service_ref.ts_id,
                                      p_query_info->service_ref.network_id);

            if (chars_appended <= 0)
            {
                MHSI_QC_LOG_ERROR(("Query formation failed"));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_BuildDynQuery
 ******************************************************************************/
/*!
 *  @brief          Builds dynamic query based on query info.
 *
 *  @param[in]      p_query_info   - Query info to use.
 *  @param[out]     p_query_buffer - Query buffer to add SQL to.
 *  @param[out]     p_num_binds    - Number of binds used in query.
 *  @param[out]     p_binds        - Data to bind when executing query.
 *  @param[out]     max_binds      - Maximum number of binds avaiable to use.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK     - SQL query created successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_BuildDynQuery(MHSI_INT_SVC_QUERY_INFO *p_query_info,
                                             char                    *query_buffer,
                                             uint32_t                *p_num_binds,
                                             MHSI_QC_BIND            *p_binds,
                                             uint32_t                 max_binds)
{
    MHSI_INT_STATUS       status              = MHSI_INT_STATUS_OK;
    MHSI_API_SERVICE_REF *p_service_reference = NULL;
    MHSI_CFG_ALL_INFO    *p_information;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_BuildDynQuery");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_CFG_RetrieveAllInfo(&p_information);

#ifdef ENABLE_IBSI_SUPPORT
    MHSI_QC_REL_STRNCAT(query_buffer, "SELECT s_handle, s_service_id, s_network_id, s_ts_id");
#else
    MHSI_QC_REL_STRNCAT(query_buffer, "SELECT s_handle, service_id, network_id, ts_id");
#endif

    if (MHSI_IS_STATUS_SET(p_information->service_db_columns, MHSI_CONFIG_SERVICE_DB_FIELD_BINXML_FRAG))
    {
        if(MHSI_QC_IsBinXMLSchemaInit(MHSI_QC_XML_SCHEMA_TYPE_SERVICE))
        {
            MHSI_QC_REL_STRNCAT(query_buffer, ", binxml_fragment");
        }
    }

    if (MHSI_IS_STATUS_SET(p_information->service_db_columns, MHSI_CONFIG_SERVICE_DB_FIELD_KEY))
    {
        MHSI_QC_REL_STRNCAT(query_buffer, ", key");
    }

    /* The new request fields have to be added before this */
    MHSI_QC_REL_STRNCAT(query_buffer, " FROM Service ");

    if (NULL != p_query_info)
    {
        if (true == MHSI_CFG_UsingServiceKeyReference())
        {
            MHSI_QC_REL_STRNCAT(query_buffer, "WHERE ");

            if (MHSI_IS_STATUS_SET(p_information->service_db_columns, MHSI_CONFIG_SERVICE_DB_FIELD_KEY))
            {
                p_binds[0].type = MHSI_QC_BIND_TYPE_INTEGER;
                p_binds[0].value.integer = p_query_info->service_key;
                MHSI_QC_REL_STRNCAT(query_buffer, "key = :A ");
                MHSI_QC_LOG_INFO2(("Querying by service key: %u", p_query_info->service_key));
            }

            *p_num_binds = 1u;
        }
        else
        {
            p_service_reference = &(p_query_info->service_ref);

            MHSI_QC_REL_STRNCAT(query_buffer, "WHERE ");

            if (MHSI_IS_STATUS_SET(p_information->service_db_columns, MHSI_CONFIG_SERVICE_DB_FIELD_SERVICE_ID))
            {
                p_binds[0].type = MHSI_QC_BIND_TYPE_INTEGER;
                p_binds[0].value.integer = p_service_reference->service_id;

                MHSI_QC_REL_STRNCAT(query_buffer, "service_id = :A ");
            }

            if (MHSI_IS_STATUS_SET(p_information->service_db_columns, MHSI_CONFIG_SERVICE_DB_FIELD_TS_ID))
            {
                p_binds[1].type = MHSI_QC_BIND_TYPE_INTEGER;
                p_binds[1].value.integer = p_service_reference->ts_id;

                MHSI_QC_REL_STRNCAT(query_buffer, "AND ts_id = :B ");
            }

            if (MHSI_IS_STATUS_SET(p_information->service_db_columns, MHSI_CONFIG_SERVICE_DB_FIELD_NETWORK_ID))
            {
                p_binds[2].type = MHSI_QC_BIND_TYPE_INTEGER;
                p_binds[2].value.integer = p_service_reference->network_id;

                MHSI_QC_REL_STRNCAT(query_buffer, "AND network_id = :C ");
            }

            *p_num_binds = 3u;
        }
    }
    MHSI_QC_REL_STRNCAT(query_buffer, ";");

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_PrepAndExecDynQuery
 ******************************************************************************/
/*!
 *  @brief          Prepare and executes a query based on query info.
 *
 *  @param[in]      p_db_handle    - Database context.
 *  @param[in]      p_query_info   - Query info to use.
 *  @param[in]      p_query_buffer - Query buffer containing SQL statement.
 *  @param[in]      p_binds        - Bind data.
 *  @param[in]      p_num_binds    - Number of binds used in query.
 *  @param[in]      request_fields - Request fields.
 *  @param[in]      xCallBack      - Query callback.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK     - SQL query created successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_PrepAndExecDynQuery(
                               DBENGINE_API_DbContext          *p_db_handle,
                               MHSI_INT_SVC_QUERY_INFO         *p_query_info,
                               char                            *p_query_buffer,
                               MHSI_QC_BIND                    *p_binds,
                               uint32_t                         num_binds,
                               MHSI_API_SERVICE_REQUEST_FIELDS  request_fields,
                               MHSI_QC_DB_PrepStmtCallBack      xCallBack)
{
    MHSI_INT_STATUS    status = MHSI_INT_STATUS_OK;
    MHSI_INT_STATUS    db_status;
    DBENGINE_API_Stmt *p_query;
    void              *p_user_data = NULL;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_PrepAndExecDynQuery");
    MHSI_QC_LOG_FN_ENTRY();

    p_query_buffer = p_query_buffer; /* to avoid MISRA */

    /* Prepare the query to be executed */
    db_status = DBENGINE_API_Prepare(p_db_handle,
                                     p_query_buffer,
                                     -1,
                                     &p_query,
                                     NULL);

    if (DBENGINE_API_STATUS_OK != db_status)
    {
        MHSI_QC_LOG_ERROR(("DBENGINE_API_Prepare() 0x%08X, %s, \"%s\"",
                            db_status,
                            MHSI_QC_DBErrorMsg(p_db_handle),
                            p_query_buffer));
        status = MHSI_INT_STATUS_NOT_OK;
    }
    else
    {
        MHSI_QC_LOG_INFO1(("Prepared query: %.512s", p_query_buffer));

        /* Bind the values to the query */
        if (0u < num_binds)
        {
            db_status = MHSI_QC_BindValues(p_db_handle,
                                           (DBENGINE_API_Stmt*)p_query,
                                           num_binds,
                                           p_binds);
            if (db_status != MHSI_INT_STATUS_OK)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_BindValues() Failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            else
            {
                MHSI_QC_LOG_INFO3(("Bound values"));
            }
        }

        if (NULL != p_query_info)
        {
            p_query_info->request_fields = request_fields;
            p_user_data = (void*)(p_query_info);
        }

        if (MHSI_INT_STATUS_OK == status)
        {
            /* Execute the prepared query once binding is done*/
            db_status = MHSI_QC_DB_ExecPrepStmt(
                                    p_query,
                                    (void*)p_user_data,
                                    NULL,
                                    xCallBack);

            if (MHSI_INT_STATUS_OK != db_status)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_DB_ExecPrepStmt() Failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            else
            {
                MHSI_QC_LOG_INFO3(("Executed query"));
            }
        }

        db_status = DBENGINE_API_Finalize(p_query);
        if (DBENGINE_API_STATUS_OK != db_status)
        {
            MHSI_QC_LOG_ERROR(("DBENGINE_API_Finalize() status:%d error:%s",
                               db_status,
                               MHSI_QC_DBErrorMsg(p_db_handle)));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_BuildAndExecDynamicSvcQuery
 ******************************************************************************/
 /*!
 *  @brief          Builds and execute dynamic query for service data.
 *
 *  @param[in]      p_db_handle    - Database context.
 *  @param[in]      p_query_info   - Query info to use.
 *  @param[in]      request_fields - Request fields.
 *  @param[in]      xCallBack      - Query callback.
 *
 ******************************************************************************/
void MHSI_QC_BuildAndExecDynamicSvcQuery(DBENGINE_API_DbContext          *p_db_handle,
                                         MHSI_INT_SVC_QUERY_INFO         *p_query_info,
                                         MHSI_API_SERVICE_REQUEST_FIELDS  request_fields,
                                         MHSI_QC_DB_PrepStmtCallBack      xCallBack)
{
    char                 *query_buffer;
    MHSI_INT_STATUS       status = MHSI_INT_STATUS_OK;
    MHSI_QC_BIND          binds[3];
    uint32_t              num_binds = 0u;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_BuildAndExecDynamicSvcQuery");
    MHSI_QC_LOG_FN_ENTRY();

    query_buffer = MHSI_QC_MALLOC(MHSI_QC_BIG_QUERY_BUFFER_SIZE);
    if (query_buffer == NULL)
    {
        MHSI_QC_LOG_ERROR(("Failed to allocate memory for relative search query "));
        status = MHSI_INT_STATUS_NOT_OK;
    }
    else
    {
        *query_buffer = '\0';

        if (request_fields & MHSI_API_SERVICE_REQUEST_FIELDS_QUERY_RESULT)
        {
            if (MHSI_INT_STATUS_OK != MHSI_QC_BuildDynQueryResult(p_query_info,
                                                                  query_buffer))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_BuildQueryResult() Failed"));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }
        else
        {
            if (MHSI_INT_STATUS_OK != MHSI_QC_BuildDynQuery(p_query_info,
                                                            query_buffer,
                                                            &num_binds,
                                                            binds,
                                                            3u))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_BuildQueryResult() Failed"));
                status = MHSI_INT_STATUS_NOT_OK;
            }

        }
        MHSI_QC_LOG_INFO1(("Prepared query: %s", query_buffer));

        if (MHSI_INT_STATUS_OK != MHSI_QC_PrepAndExecDynQuery(p_db_handle,
                                                              p_query_info,
                                                              query_buffer,
                                                              binds,
                                                              num_binds,
                                                              request_fields,
                                                              xCallBack))
        {
             MHSI_QC_LOG_ERROR(("MHSI_QC_PrepAndExecDynQuery() Failed"));
             status = MHSI_INT_STATUS_OK;
        }

        MHSI_QC_FREE(query_buffer);
    }
}

/*******************************************************************************
 *  Function Name : MHSI_QC_ServiceDBFetch
 ******************************************************************************/
 /*!
 *  @brief          Fetches service DB.
 *
 *  @param[out]     p_db_slot - Slot to open the database into.
 *
 *  @return         MHSI_INT_STATUS_OK if successful, else MHSI_INT_STATUS_NOT_OK.
 *
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ServiceDBFetch(MHSI_QC_DB_SLOT **p_db_slot)
/******************************************************************************/
{
    MHSI_INT_STATUS        status;
    MHSI_QC_SLOT_CRITERION slot_crit;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ServiceDBFetch");
    MHSI_QC_LOG_FN_ENTRY();

    slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_INDEX;
    slot_crit.db_crit.file_index = 1U;

    /* Fetch slot based on the selected database */
    *p_db_slot = NULL;

    MHSI_QC_LOG_INFO1(("Fetching DB"));

    /* Fetch the db to get a db slot */
    status = MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_SERVICE,
                             p_db_slot,
                             &slot_crit,
                             (MHSI_CC_FILE_INFO*)NULL);
    if (MHSI_INT_STATUS_OK != status)
    {
        if (MHSI_INT_STATUS_FILE_FAILED != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_FetchDB() Failed."
                               "index: %u",
                               slot_crit.db_crit.file_index));
        }
        status = MHSI_INT_STATUS_INFO_NOT_FOUND;
    }
    else
    {
        status = MHSI_INT_STATUS_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_ServiceDBShed
 ******************************************************************************/
 /*!
 *  @brief          Sheds a service DB.
 *
 *  @param[in]      p_db_slot - Slot to shed database from.
 *  @param[in]      unlock_db - Whether to first unlock the db.
 *
 *  @return         MHSI_INT_STATUS_OK if successful, else MHSI_INT_STATUS_NOT_OK.
 *
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ServiceDBShed(MHSI_QC_DB_SLOT *p_db_slot,
                                             bool             unlock_db)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ServiceDBShed");
    MHSI_QC_LOG_FN_ENTRY();

    if (true == unlock_db)
    {
        if (MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(&(p_db_slot->db_mutex)))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex() Failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_SERVICE,
                                             p_db_slot))
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB() Failed."));
        status = MHSI_INT_STATUS_NOT_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}

/*******************************************************************************
 *  Function Name : MHSI_QC_ExtractByServiceRef
 ******************************************************************************/
 /*!
 *  @brief          Buids query to extract service info based on query info.
 *
 *  @param[out]     p_query_info           - Query info to use to build query.
 *  @param[out]     p_int_service_criteria - Service criteria to use.
 *
 *  @return         MHSI_INT_STATUS_OK if successful, else MHSI_INT_STATUS_NOT_OK.
 *
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ExtractByServiceRef(
                                    MHSI_INT_SVC_QUERY_INFO         *p_query_info,
                                    const MHSI_INT_SERVICE_CRITERIA *p_int_service_criteria )
/******************************************************************************/
{
    MHSI_INT_STATUS  status = MHSI_INT_STATUS_OK;
    MHSI_QC_DB_SLOT *p_db_slot;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ExtractByServiceRef");
    MHSI_QC_LOG_FN_ENTRY();

    if (MHSI_INT_STATUS_OK != MHSI_QC_ServiceDBFetch(&p_db_slot))
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_ServiceDBFetch() Failed."));
        status = MHSI_INT_STATUS_NOT_OK;
    }
    else
    {
        /* Lock the database */
        if (MHSI_INT_STATUS_OK != MHSI_QC_LockDBMutex(&(p_db_slot->db_mutex)))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex() Failed."));
            if (MHSI_INT_STATUS_OK != MHSI_QC_ServiceDBShed(p_db_slot, false))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_ServiceDBShed() Failed."));
            }
            status = MHSI_INT_STATUS_NOT_OK;
        }
        else
        {
            /* Build a dynamic query for service and execute it using the db slot provided */
            MHSI_QC_BuildAndExecDynamicSvcQuery(p_db_slot->db_handle,
                                                p_query_info,
                                                p_int_service_criteria->service_criteria->request_fields,
                                                MHSI_QC_DynamicServiceDBCallback);

            if (MHSI_INT_STATUS_OK != MHSI_QC_ServiceDBShed(p_db_slot, true))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_ServiceDBShed() Failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_ExtractBasedOnServiceReference
 ******************************************************************************/
 /*!
 *  @brief          To fetch and extract  and decodebinXML fragment from DB.
 *
 *  @param[in/out]  int_service_criteria - input service criteria.
 *
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ExtractBasedOnServiceReference(
                                     MHSI_INT_SERVICE_CRITERIA *int_service_criteria)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    bool flag = false;
    bool is_partial = false;
    uint32_t service_count = 0U;
    MHSI_INT_SVC_QUERY_INFO query_info;
    MHSI_QC_IN_PARAM_INFO *in_param;
    uint32_t required_input_fields = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ExtractBasedOnServiceReference");
    MHSI_QC_LOG_FN_ENTRY();

    status              = MHSI_INT_STATUS_OK;
    flag                = true;

    int_service_criteria = int_service_criteria;

    in_param = int_service_criteria->in_param;

    MHSI_QC_GetRequiredInputFields(int_service_criteria->service_criteria->request_fields,
                                   &required_input_fields);

    if ((in_param->param_bit_info & required_input_fields) == required_input_fields)
    {
        if (in_param->param_bit_info & ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_A_SERVICE_GROUP_IDS ))
        {
            query_info.service_group_ids = in_param->service_group_ids;
            query_info.num_of_svc_group_ids = in_param->num_of_service_group_ids;
        }
        else
        {
            query_info.service_group_ids = NULL;
            query_info.num_of_svc_group_ids = 0U;
        }

        for (service_count = 0u; service_count < in_param->num_of_service_refs; service_count++)
        {
            memset(&query_info.svc_key, 0, sizeof(query_info.svc_key));
            query_info.svc_binxml_frag        = NULL;
            query_info.svc_binxml_frag_len    = 0U;
            query_info.query_result           = MHSI_API_SVC_QUERY_RESULT_UNDEF;
            query_info.service_ref.service_id = 0U;
            query_info.service_ref.ts_id      = 0U;
            query_info.service_ref.network_id = 0U;
            query_info.service_key            = 0U;

            if (true == MHSI_CFG_UsingServiceKeyReference())
            {
                query_info.service_key = in_param->service_keys[service_count];
            }
            else
            {
                query_info.service_ref.service_id = in_param->service_references[service_count].service_id;
                query_info.service_ref.ts_id      = in_param->service_references[service_count].ts_id;
                query_info.service_ref.network_id = in_param->service_references[service_count].network_id;
            }

            /* Fetch the database for given service reference and get the binXML fragment */
            status = MHSI_QC_ExtractByServiceRef(&query_info, int_service_criteria);

            /* Failure due to the internal error. So abort don't proceed */
            if ((status != MHSI_INT_STATUS_OK) &&
                (status != MHSI_INT_STATUS_INFO_NOT_FOUND))
            {
                MHSI_QC_LOG_ERROR(("MHSI MHSI_QC_ExtractByServiceRef Failed 0x%X",status));
            }
            else
            {
                /* Decode the binXML fragment given and populate the memory given by the client
                   with param bags of service related information */
                status = MHSI_QC_PopulateByServiceReference(&query_info, int_service_criteria);

                if (NULL != query_info.svc_binxml_frag)
                {
                    MHSI_QC_FREE(query_info.svc_binxml_frag);
                }

                if (status == MHSI_INT_STATUS_PARTIAL)
                {
                    is_partial = true;
                    status = MHSI_INT_STATUS_OK;
                }

                if ((status != MHSI_INT_STATUS_OK) &&
                    (status != MHSI_INT_STATUS_INFO_NOT_FOUND))
                {
                    MHSI_QC_LOG_ERROR(("MHSI MHSI_QC_PopulateByServiceReference() Failed 0x%X",status));
                    break;
                }
                else if ((int_service_criteria->output_info->numResults >=
                          int_service_criteria->service_criteria->num_of_results ))
                {
                    MHSI_QC_LOG_INFO1(("Expected number of Services Collected %u",
                                        int_service_criteria->output_info->numResults));
                    status = MHSI_INT_STATUS_OK;
                    break;
                }
                else
                {
                    /* Continue to search next service ref */
                }
            }
        }

        MHSI_QC_LOG_INFO1(("Service Search Completed"));
    }
    else
    {
        MHSI_QC_LOG_ERROR(("All required input parameters for the query have NOT been set "));
        status = MHSI_INT_STATUS_NOT_OK;
    }

    if ( ( status == MHSI_INT_STATUS_OK ) ||
         ( status == MHSI_INT_STATUS_INFO_NOT_FOUND ) )
    {
        if ( int_service_criteria->output_info->numResults != 0U )
        {
            /* Point the client memory to the param bag of the output */
            int_service_criteria->output_info->info_param_bag =
            (MHSI_API_OUTPUT_PARAM_SERVICE_INFO *)int_service_criteria->service_criteria->memory_chunk;
            status = MHSI_INT_STATUS_OK;
        }
        else
        {
            status = MHSI_INT_STATUS_INFO_NOT_FOUND;
        }
    }

    if(is_partial == true)
    {
        MHSI_QC_LOG_INFO1(("Request was partially fulfilled. Returning _Partial_ status"));
        status = MHSI_INT_STATUS_PARTIAL;
    }

   MHSI_QC_LOG_FN_EXIT(status);
   return status;
}

/******************************************************************************
 * Function Name : MHSI_API_GetServiceInfo
 *****************************************************************************/
/*!
 * @brief               This interface will fetch service related information like
 *                      offer IDs, flags and service logo URI for a list of service Ids.
 *                      Service triplet will be part of output to map it to its info.
 *                      If any of the services is not found in the service
 *                      database, the validity field in the corresponding parameter bag
 *                      would be set to MHSI_API_PARAMETER_VALIDITY_INVALID.
 *
 * @param[in]           service_criteria - service reference (service ID triplet)
 *                                         for the services for which information
 *                                         is requested
 *
 * @param[out]          service_info - output holding the service(s) information. The param bag
 *                                     contains the requested info along with the sevice triplet.
 *
 * @return              Returns the status of the request as MHSI_API_STATUS.
 *                      Possible values are:
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *                          MHSI_API_STATUS_PARTIAL_RESULTS - Information for at least
 *                          one of the requested services could not be provided
 *                          (for example, if the service reference was not found in
 *                          the service database)
 *                          MHSI_API_STATUS_NOT_ENOUGH_MEMORY - size of memory_chunk
 *                                      provided is not enough (typically, this should not
 *                                      happen after using
 *                                      MHSI_API_ComputeSingleResultMemorySize() to
 *                                      know how much memory to allocate. However,
 *                                      in a rare case, this could happen even after
 *                                      calling MHSI_API_ComputeSingleResultMemorySize()
 *                                      e.g. due to new update to BinXML/Database schema.
 *
 * @pre                 MHSI was initialized and ready. Service database should be acquired.
 *                      Clients should have allocate the memory required to store the required
 *                      information (size of memory can be known using
 *                      MHSI_API_ComputeSingleResultMemorySize()).
 *
 * @post                Requested information retrieved successfully.
*****************************************************************************/
MHSI_API_STATUS MHSI_API_GetServiceInfo(
                                const MHSI_API_INPUT_SERVICE_INFO *service_criteria,
                                MHSI_API_OUTPUT_SERVICE_INFO *service_info)
{
    MHSI_API_STATUS             status;
    MHSI_INT_STATUS             int_status;
    MHSI_INT_SERVICE_CRITERIA   int_service_criteria;
    MHSI_QC_IN_PARAM_INFO       in_param = {0u};
    uint32_t                    size_of_each_result;
    uint32_t                    total_size;
    uint32_t                    op_param_count;

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_GetServiceInfo");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_LockApiMutex();

    status          = MHSI_API_STATUS_OK;
    int_status      = MHSI_INT_STATUS_OK;

    do
    {
        if(g_mhsi_initialized != true)
        {
            MHSI_QC_LOG_ERROR(("MHSI is not Initialized"));
            int_status = MHSI_API_STATUS_NOT_OK;
            break;
        }

        /* Input Validation*/
        if ( ( service_criteria == NULL ) ||
             ( service_info == NULL ) ||
             ( service_criteria->memory_chunk == NULL )||
             ( service_criteria->request_fields == 0U ) )
        {
            MHSI_QC_LOG_ERROR(("Invalid Parameter"));
            int_status = MHSI_INT_STATUS_INVALID_PARAMETER;
            break;
        }

        int_service_criteria.service_criteria = (MHSI_API_INPUT_SERVICE_INFO *)service_criteria;
        int_service_criteria.output_info    = service_info;
        int_service_criteria.in_param         = &in_param;

        size_of_each_result                 = 0U;
        service_info->numResults            = 0U;
        service_info->info_param_bag        = NULL;

        if( MHSI_INT_STATUS_OK != MHSI_QC_ParseInputParamBag( &in_param,
                                            service_criteria->in_param_bag,
                                            service_criteria->num_of_params ))
        {
            MHSI_QC_LOG_ERROR(("Error in Parsing Param Bag"));
            int_status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        /* Compute memory required for single result */

        size_of_each_result = MHSI_QC_ComputeSingleSvcResultMemory(service_criteria->request_fields,
                                                                &op_param_count);
        if(0U == size_of_each_result)
        {
            MHSI_QC_LOG_ERROR(("Error in Size Calculation"));
            int_status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        /* Add the service result size to calculate memory */
        total_size = size_of_each_result;

        /* Calculate for n number of results */
        total_size *= in_param.num_of_service_refs;

        if ( total_size > service_criteria->memory_size )
        {
            MHSI_QC_LOG_ERROR(("Memory is not enough Exp:%u Act:%u",
                                            total_size,
                                            service_criteria->memory_size ));
            int_status = MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE;
            break;
        }

        /* Extract Service info from db */
        int_status = MHSI_QC_ExtractBasedOnServiceReference(&int_service_criteria);


    }while(false);

    status = MHSI_ErrorConvertIntToAPI(int_status);

    MHSI_QC_CleanupInputParams(&in_param);

    MHSI_UnlockApiMutex();

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_PrepareQueryBasedOnServiceGroupID
 ******************************************************************************/
 /*!
 *  @brief          To fetch and extract  from service DB.
 *
 *  @param[in/out]  int_service_criteria - input service criteria.
 *
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_PrepareQueryBasedOnServiceGroupID(
                                     MHSI_QC_IN_PARAM_INFO *in_param,
                                     MHSI_API_LIST_HANDLE list_handle)
{
    SYSTEM_STATUS db_status;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_DB_SLOT *db_slot;
    MHSI_QC_SLOT_CRITERION slot_crit;
    char *query_buffer;
    MHSI_QC_BIND binds[1];
    uint32_t num_binds=0U;
    MHSI_CFG_ALL_INFO* information;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_PrepareQueryBasedOnServiceGroupID");
    MHSI_QC_LOG_FN_ENTRY();

    status              = MHSI_INT_STATUS_OK;
    db_status           = DBENGINE_API_STATUS_ERROR;

    in_param = in_param; /* MISRA */

    db_slot = NULL;
    MHSI_CFG_RetrieveAllInfo(&information);

    if (in_param->param_bit_info & ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_I_SERVICE_GROUP_ID))
    {
        MHSI_QC_LOG_INFO1(("Service Group ID"));
    }
    else
    {
        MHSI_QC_LOG_ERROR(("Service group ID not included in the input "));
        status = MHSI_INT_STATUS_NOT_OK;
    }

    if (MHSI_INT_STATUS_OK == status)
    {
        /* Fetch the database */
        MHSI_QC_LOG_INFO1(("Fetching DB"));

        slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_INDEX;
        slot_crit.db_crit.file_index = 1U;

        /* Fetch the db to get a db slot */
        if (MHSI_INT_STATUS_OK != (status = MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_SERVICE,
                                                            &db_slot,
                                                            &slot_crit,
                                                            (MHSI_CC_FILE_INFO*)NULL)))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_FetchDB failed."
                                   "index: %u",
                                   slot_crit.db_crit.file_index));
            status = MHSI_INT_STATUS_INFO_NOT_FOUND;
        }

        if (MHSI_INT_STATUS_OK == status)
        {
            /* store db_slot with session */
            f_mhsi_qc_service_list_session[list_handle].db_slot = db_slot;
            f_mhsi_qc_service_list_session[list_handle].query_type = MHSI_QC_SVC_LIST_QUERY_TYPE_LCN_TRIPLET_BY_SERVICE_GROUP_ID;

            /* Lock the database */
            if(MHSI_INT_STATUS_OK != MHSI_QC_LockDBMutex( &(db_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            else
            {
                if (NULL == (query_buffer = MHSI_QC_MALLOC(MHSI_QC_BIG_QUERY_BUFFER_SIZE)))
                {
                    MHSI_QC_LOG_ERROR(("Failed to allocate memory for Query based on Service Group ID"));
                    status = MHSI_INT_STATUS_NOT_OK;
                }
                else
                {
                    *query_buffer = '\0';
                    MHSI_QC_REL_STRNCAT(query_buffer, "SELECT"
                                                      " gsl.lcn, svc.service_id, svc.ts_id, svc.network_id, svc.key");

                    /* Note, dependency: Have to request binxml last so that the service ref (triplet or key) is
                     * processed first in the query callback. This is as it is needed at the point of handling
                     * the binxml. */
                    if(MHSI_IS_STATUS_SET(information->service_db_columns, MHSI_CONFIG_SERVICE_DB_FIELD_BINXML_FRAG))
                    {
                        if(MHSI_QC_IsBinXMLSchemaInit(MHSI_QC_XML_SCHEMA_TYPE_SERVICE))
                        {
                            MHSI_QC_REL_STRNCAT(query_buffer, ", svc.binxml_fragment");
                        }
                    }

                    MHSI_QC_REL_STRNCAT(query_buffer," FROM Service as svc, GroupServiceLink as gsl"
                                                      " WHERE gsl.s_handle = svc.s_handle"
                                                      " AND"
                                                      " gsl.sg_handle IN"
                                                      " ("
                                                      "  SELECT sg_handle FROM servicegroup WHERE service_group_id = :A"
                                                      " )");

                    MHSI_QC_REL_STRNCAT(query_buffer, ";");

                    MHSI_QC_LOG_INFO1(("Prepared query: %.512s",query_buffer));

                    /* Prepare the query to be executed */
                    db_status = DBENGINE_API_Prepare(
                                    db_slot->db_handle,
                                    query_buffer,
                                    -1,
                                    &(db_slot->prep_stmt.svc_prep_stmt.prep_stmt_get_lcn_triplet_by_groupid),
                                    NULL);

                    if (DBENGINE_API_STATUS_OK != db_status)
                    {
                        MHSI_QC_LOG_ERROR(("DBENGINE_API_Prepare 0x%08X, %s, \"%s\"",
                                            db_status,
                                            MHSI_QC_DBErrorMsg(db_slot->db_handle),
                                            query_buffer));
                        status = MHSI_INT_STATUS_NOT_OK;
                        MHSI_QC_FREE(query_buffer);
                    }
                    else
                    {
                        MHSI_QC_FREE(query_buffer);

                        binds[0].type = MHSI_QC_BIND_TYPE_INTEGER;
                        binds[0].value.integer = in_param->service_group_id;
                        num_binds = 1;

                        if (MHSI_QC_BindValues(db_slot->db_handle,
                                                    db_slot->prep_stmt.svc_prep_stmt.prep_stmt_get_lcn_triplet_by_groupid,
                                                    num_binds,
                                                    binds) != MHSI_INT_STATUS_OK)
                        {
                            MHSI_QC_LOG_ERROR(("MHSI_QC_BindValues failed."));
                            status = MHSI_INT_STATUS_NOT_OK;
                        }
                        else
                        {
                            MHSI_QC_LOG_INFO1(("Query Bind successful"));
                        }
                    }
                }

                if (status != MHSI_INT_STATUS_OK)
                {
                    /* in case of failure, perform clean up, free resources */
                    if (MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                &(db_slot->db_mutex)))
                    {
                        MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                    }

                    if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_SERVICE,
                                                             db_slot))
                    {
                        MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
                    }
                }
            }
        }
    }
    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 * Function Name : MHSI_API_ServiceListCreate
 *****************************************************************************/
/*!
 * @brief               This interface will create a list of services based upon
 *                      certain criteria e.g. certain information about the services
 *                      matching sub_group_id in ServiceGroup table in service DB.
 *                      The aim of the API is to facilitate iterator like functionality
 *                      to its clients, for this purpose a DB query shall be prepared and
 *                      executed and results shall be retrieved by client using another API
 *                      MHSI_API_ServiceListRetrieveNext & DB shall be reset/finalize upon
 *                      client's request.
 *
 * @param[in]           service_criteria - input fields based upon the service to be
 *                                         filtered.
 *
 * @param[out]          list_handle  - output - handle for the service list create request.
 *
 * @return              Returns the status of the request as MHSI_API_STATUS.
 *                      Possible values are:
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 * @pre                 MHSI was initialized and ready. Service database should be acquired.
 *
 * @post                Requested information retrieved successfully.
*****************************************************************************/
MHSI_API_STATUS MHSI_API_ServiceListCreate(const MHSI_API_INPUT_SERVICE_LIST *service_criteria,
                                               MHSI_API_LIST_HANDLE* list_handle)
{
    MHSI_API_STATUS         status;
    MHSI_INT_STATUS         int_status;
    MHSI_QC_IN_PARAM_INFO   in_param = {0u};

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_ServiceListCreate");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_LockApiMutex();

    status          = MHSI_API_STATUS_OK;
    int_status      = MHSI_INT_STATUS_OK;


    if (g_mhsi_initialized == false)
    {
        int_status = MHSI_INT_STATUS_NOT_OK;
        MHSI_QC_LOG_ERROR(("MHSI is not Initialized"));
    }
    else if (( service_criteria == NULL ) ||
             ( service_criteria->request_fields == 0U )) /* Input Validation*/
    {
        MHSI_QC_LOG_ERROR(("Invalid Parameter"));
        int_status = MHSI_INT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if( MHSI_INT_STATUS_OK != MHSI_QC_ParseInputParamBag( &in_param,
                                            service_criteria->in_param_bag,
                                            service_criteria->num_of_params ))
        {
            MHSI_QC_LOG_ERROR(("Error in Parsing Param Bag"));
            int_status = MHSI_INT_STATUS_NOT_OK;
        }

        if (int_status == MHSI_INT_STATUS_OK)
        {
            /* Prepare query to extract Service info from db */
            if (MHSI_QC_ServiceListCreateSession(list_handle) == MHSI_API_STATUS_OK)
            {
                f_mhsi_qc_service_list_session[(*list_handle)].request_fields = service_criteria->request_fields;
                int_status = MHSI_QC_PrepareQueryBasedOnServiceGroupID(&in_param, *list_handle);

				/* Destroy the session in case of failure */
				if (MHSI_INT_STATUS_OK != int_status)
	            {
	            	if (MHSI_INT_STATUS_OK != MHSI_QC_ServiceListDestroySession(*list_handle))
	            	{
	                	MHSI_QC_LOG_ERROR(("MHSI_QC_ServiceListDestroySession Failed."));
	            	}
	            }
            }
            else
            {
                MHSI_QC_LOG_ERROR(("Error in Creating list session"));
                int_status = MHSI_INT_STATUS_NOT_OK;
            }
        }
    }

    status = MHSI_ErrorConvertIntToAPI(int_status);

    MHSI_QC_CleanupInputParams(&in_param);

    MHSI_UnlockApiMutex();

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 * Function Name : MHSI_API_ServiceListRetrieveNext
 *****************************************************************************/
/*!
 * @brief               This interface will fetch the next 'N' results from the list created
 *                      using MHSI_API_ServiceListCreate. Client will retrieve
 *                      the results by providing the list handle.
 *                      Clients should allocate the memory required to store the required
 *                      information (size of memory can be known using
 *                      MHSI_API_ComputeSingleResultMemorySize()).
 *
 *
 * @param[in]           list_handle - input - handle to identify the service list.
 *
 * @param[in]          retrieval_criteria  - input - number of next results desired &
 *                                           the pointer to the memory allocated to acquire
 *                                           those results.
 *
 * @param[out]          service_info - output holding the service(s) information. The param bag
 *                                     contains the requested info along with the sevice triplet.
 *
 * @return              Returns the status of the request as MHSI_API_STATUS.
 *                      Possible values are:
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 * @pre                 MHSI was initialized and ready. Service database should be acquired.
 *                      MHSI_API_ServiceListCreate has been successful for the given list.
 *                      Clients should have allocate the memory required to store the required
 *                      information (size of memory can be known using
 *                      MHSI_API_ComputeSingleResultMemorySize()).
 *
 * @post                Requested information retrieved successfully.
*****************************************************************************/
MHSI_API_STATUS MHSI_API_ServiceListRetrieveNext(MHSI_API_LIST_HANDLE list_handle,
                                                     MHSI_API_INPUT_SERVICE_LIST_RETRIEVE *retrieval_criteria,
                                                     MHSI_API_OUTPUT_SERVICE_INFO *service_info)
{

    uint32_t size_of_single_result;
    uint32_t out_param_count;
    uint32_t total_size;
    uint32_t actual_result = 0U;
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_API_STATUS status;
    MHSI_INT_STATUS int_status = MHSI_INT_STATUS_OK;
    MHSI_QC_DB_SLOT* db_slot;

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_ServiceListRetrieveNext");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_LockApiMutex();

	retrieval_criteria = retrieval_criteria; /* MISRA */
    int_status = MHSI_QC_ValidateServiceListHandle(list_handle);

    if (MHSI_INT_STATUS_OK == int_status)
    {
        db_slot = f_mhsi_qc_service_list_session[list_handle].db_slot;

        /* retrieve request fields (stored in service list session structure) */
        size_of_single_result = MHSI_QC_ComputeSingleSvcResultMemory(f_mhsi_qc_service_list_session[list_handle].request_fields,
                                                                    &out_param_count);

        if (0U != size_of_single_result)
        {
            total_size = size_of_single_result * retrieval_criteria->num_of_results;

            if (total_size > retrieval_criteria->memory_size)
            {
                MHSI_QC_LOG_ERROR(("Memory is not sufficient for desired results, Expected:%u Actual:%u",
                                                total_size,
                                                retrieval_criteria->memory_size ));
                int_status = MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE;
            }
        }
        else
        {
            MHSI_QC_LOG_ERROR(("Error in Size Calculation"));
            int_status = MHSI_INT_STATUS_NOT_OK;
        }

        if (MHSI_INT_STATUS_OK == int_status)
        {
            service_info->numResults            = 0U;
            service_info->info_param_bag        = NULL;

            while (actual_result < retrieval_criteria->num_of_results)
            {
                db_status = DBENGINE_API_Step(db_slot->prep_stmt.svc_prep_stmt.prep_stmt_get_lcn_triplet_by_groupid);

                if(DBENGINE_API_STATUS_ROW == db_status)
                {
                    actual_result += 1;
                    int_status = MHSI_QC_PopulateSvcListResults(retrieval_criteria,
                                                                service_info,
                                                                db_slot->prep_stmt.svc_prep_stmt.prep_stmt_get_lcn_triplet_by_groupid,
                                                                f_mhsi_qc_service_list_session[list_handle].query_type,
                                                                f_mhsi_qc_service_list_session[list_handle].request_fields);
                }
                else
                {
                	if (DBENGINE_API_STATUS_DONE != db_status)
                	{
                    	/* Failure */
                    	MHSI_QC_LOG_ERROR(("DBENGINE_API_Step failed. Status: 0x%x", db_status));
                    	int_status = MHSI_INT_STATUS_NOT_OK;
                	}
                    break;
                }
            }

            if ((MHSI_INT_STATUS_OK == int_status) && (actual_result == 0U))
            {
                int_status = MHSI_INT_STATUS_INFO_NOT_FOUND;
            }

            if (MHSI_INT_STATUS_OK == int_status)
            {
                 /* Point the client memory to the param bag of the output */
                service_info->info_param_bag =
                (MHSI_API_OUTPUT_PARAM_SERVICE_INFO *)retrieval_criteria->memory_chunk;
            }
        }
    }
    else
    {
        /* Failure */
        MHSI_QC_LOG_ERROR(("Invalid list handle, 0x%x", list_handle));
    }
    status = MHSI_ErrorConvertIntToAPI(int_status);

    MHSI_UnlockApiMutex();

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 * Function Name : MHSI_API_ServiceListDestroy
 *****************************************************************************/
/*!
 * @brief               This API releases all the resources required to obtain the
 *                      results using MHSI_API_ServiceListCreate i.e. reset/finalize DB.
 *
 * @param[in]           list_handle - input - handle to identify the service list.
 *
 * @return              Returns the status of the request as MHSI_API_STATUS.
 *                      Possible values are:
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 * @pre                 MHSI was initialized and ready. Service database should be acquired.
 *                      MHSI_API_ServiceListCreate has been successful for the given list.
 *
 * @post                DB is finalized and all the resources are freed up.
*****************************************************************************/
MHSI_API_STATUS MHSI_API_ServiceListDestroy(MHSI_API_LIST_HANDLE list_handle)
{
    MHSI_API_STATUS status;
    MHSI_INT_STATUS int_status = MHSI_INT_STATUS_OK;
    MHSI_QC_SVC_LIST_QUERY_TYPE query_type;
    DBENGINE_API_Stmt *prep_stmt;

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_ServiceListDestroy");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_LockApiMutex();

    if ((MHSI_QC_ValidateServiceListHandle(list_handle)) == MHSI_INT_STATUS_OK)
    {
        query_type = f_mhsi_qc_service_list_session[list_handle].query_type;

        if (query_type == MHSI_QC_SVC_LIST_QUERY_TYPE_LCN_TRIPLET_BY_SERVICE_GROUP_ID)
        {
            prep_stmt = f_mhsi_qc_service_list_session[list_handle].db_slot->prep_stmt.svc_prep_stmt.prep_stmt_get_lcn_triplet_by_groupid;

            if (DBENGINE_API_Finalize(prep_stmt) != DBENGINE_API_STATUS_OK)
            {
                status = MHSI_INT_STATUS_NOT_OK;
                MHSI_QC_LOG_ERROR(("DBENGINE_API_Finalize Falied"));
            }
            else if (MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                                &(f_mhsi_qc_service_list_session[list_handle].db_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            else if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_SERVICE,
                                                          f_mhsi_qc_service_list_session[list_handle].db_slot))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            else if (MHSI_INT_STATUS_OK != MHSI_QC_ServiceListDestroySession(list_handle))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_ServiceListDestroySession Failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }

            else
            {
                status = MHSI_INT_STATUS_OK;
            }
        }
        else
        {
            status = MHSI_INT_STATUS_NOT_OK;
            MHSI_QC_LOG_ERROR(("Query Type not supported"));
        }
    }
    else
    {
        status = MHSI_INT_STATUS_NOT_OK;
        MHSI_QC_LOG_ERROR(("Invalid Handle"));
    }

    status = MHSI_ErrorConvertIntToAPI(int_status);

    MHSI_UnlockApiMutex();

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/***********************************************************************************************
 *  Function Name : MHSI_QC_PopulateSvcListResults
 ***********************************************************************************************/
 /*!
 *  @brief                  To populate the param bag in the given memory chunk for service list.
 *
 *  @param[in/out]          retrieval_criteria - memory allocated by client to be filled with
 *                          desired results.
 *  @service_info[in/out]   numResults (to be used and also updated)
 *
 *  @prep_stmt[in]          DB Prep statement to be used to extract columns.
 *
 *  @query_type[in]         type of query, to identify the columns to be retrieved and their order
 *
 *  @request_fields[in]     Fields requested by client.
 *
 *  @return                 Returns the status of the request as MHSI_API_STATUS.
 *                          Possible values are
 *                              MHSI_API_STATUS_OK - Request executed successfully.
 *                              MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *************************************************************************************************/
static MHSI_INT_STATUS MHSI_QC_PopulateSvcListResults(
                                    const MHSI_API_INPUT_SERVICE_LIST_RETRIEVE *retrieval_criteria,
                                    MHSI_API_OUTPUT_SERVICE_INFO *service_info,
                                    DBENGINE_API_Stmt *prep_stmt,
                                    MHSI_QC_SVC_LIST_QUERY_TYPE query_type,
                                    MHSI_API_SERVICE_REQUEST_FIELDS request_fields)
{

    uint32_t total_size;
    uint32_t param_count;
    uint32_t result_offset;
    uint32_t size_of_each_result;
    uint32_t op_param_count;
    uint8_t *mem_index;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_API_OUT_PARAM_BAG_PARAMETER *result_param_bag;
    MHSI_API_OUT_PARAM_BAG_PARAMETER *output_param_bag;
    MHSI_API_OUTPUT_PARAM_SERVICE_INFO *svc_results;
    MHSI_API_SERVICE_REF *svc_ref = NULL;
    uint16_t              svc_key = 0u;
    int32_t int_value;
    char *  string = NULL;
    char *  binxml_frag = NULL;
    int32_t column = 0;
    MHSI_QC_SERVICE_SCHEMA_FIELDS service_schema_fields;
    MHSI_QC_BINXML_PARAM binxml_param;
    MHSI_CFG_ALL_INFO* information;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_PopulateSvcListResults");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_CFG_RetrieveAllInfo(&information);
    size_of_each_result = MHSI_QC_ComputeSingleSvcResultMemory(request_fields,
                                                            &op_param_count);


    /*==================================================================================================
    memchunk:
    |+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++|
    |_______________________MHSI_API_OUTPUT_PARAM_SERVICE_INFO 1__________________________|-->PB1(for Service 1)
    |_______________________MHSI_API_OUTPUT_PARAM_SERVICE_INFO 2__________________________|-->PB2(for Service 2)
    |_____________________________________________________________________________________|
    |_____________________________________________________________________________________|
    |PB for param 1| PB for param 2|.........||memory for pointers of param 1|memory for  |--> size of
    |pointers of param 2||.............                        (for PB1(Service 1))       |each result
    |-------------------------------------------------------------------------------------|
    |PB for param 1| PB for param 2|.........||memory for pointers of param 1|memory for  |
    |pointers of param 2||.............                        (for PB2(Service 2))       |
    |-------------------------------------------------------------------------------------|                                                                                     |
    |                                                                                     |
    |-------------------------------------------------------------------------------------|
    |                                                                                     |
    |+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++|
    =================================================================================================*/

    total_size  = 0U;
    param_count = 0U;
    result_offset = service_info->numResults;


    svc_results =(MHSI_API_OUTPUT_PARAM_SERVICE_INFO *)retrieval_criteria->memory_chunk
                    + result_offset;

    mem_index = (uint8_t *)retrieval_criteria->memory_chunk
                +(retrieval_criteria->num_of_results * sizeof(MHSI_API_OUTPUT_PARAM_SERVICE_INFO))
                +(result_offset*size_of_each_result);

    MHSI_PTR_ASSIGN((mem_index + total_size), MHSI_API_OUT_PARAM_BAG_PARAMETER*, result_param_bag);

    total_size += ((uint32_t)sizeof(MHSI_API_OUT_PARAM_BAG_PARAMETER) * (uint32_t)op_param_count );

    svc_results->result_param_bag = result_param_bag;
    svc_results->num_of_result_params = 0U;

    MHSI_PTR_ASSIGN((result_param_bag + param_count), MHSI_API_OUT_PARAM_BAG_PARAMETER*, output_param_bag);

    if (query_type == MHSI_QC_SVC_LIST_QUERY_TYPE_LCN_TRIPLET_BY_SERVICE_GROUP_ID)
    {
        /* Retrieve LCN */
        if (request_fields & MHSI_API_SERVICE_REQUEST_FIELDS_LCN)
        {
            if (DBENGINE_API_ColumnInt(prep_stmt,
                                       column,
                                       &int_value) == DBENGINE_API_STATUS_OK)
            {
                output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_LCN;
                output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                output_param_bag->element.int_value = (uint32_t)int_value;
            }
            else
            {
                status = MHSI_INT_STATUS_NOT_OK;
                output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
                MHSI_QC_LOG_ERROR(("Failed to retrieve LCN"));
            }
            param_count++;
        }

        /* Retrieve service triplet (service ref) */
        if (request_fields & MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_TRIPLET)
        {
            MHSI_PTR_ASSIGN((result_param_bag + param_count), MHSI_API_OUT_PARAM_BAG_PARAMETER*, output_param_bag);

            MHSI_PTR_ASSIGN((mem_index + total_size), MHSI_API_SERVICE_REF*, svc_ref);

            total_size += (uint32_t)sizeof(MHSI_API_SERVICE_REF);

            /* Retrieve service id */
            column += 1;
            if (DBENGINE_API_ColumnInt(prep_stmt,
                                       column,
                                       &int_value) == DBENGINE_API_STATUS_OK)
            {
                svc_ref->service_id = (uint32_t)int_value;
            }
            else
            {
                status = MHSI_INT_STATUS_NOT_OK;
                MHSI_QC_LOG_ERROR(("Failed to retrieve Service ID"));
            }


            /* Retrieve ts id */
            column += 1;
            if (DBENGINE_API_ColumnInt(prep_stmt,
                                       column,
                                       &int_value) == DBENGINE_API_STATUS_OK)
            {
                svc_ref->ts_id = (uint32_t)int_value;
            }
            else
            {
                status = MHSI_INT_STATUS_NOT_OK;
                MHSI_QC_LOG_ERROR(("Failed to retrieve TS ID"));
            }

            /* Retrieve network id */
            column += 1;
            if (DBENGINE_API_ColumnInt(prep_stmt,
                                       column,
                                       &int_value) == DBENGINE_API_STATUS_OK)
            {
                svc_ref->network_id = (uint32_t)int_value;
            }
            else
            {
                status = MHSI_INT_STATUS_NOT_OK;
                MHSI_QC_LOG_ERROR(("Failed to retrieve Network ID"));
            }

            output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_TRIPLET;
            output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
            output_param_bag->element.aggr_data.pdata = (void *)svc_ref;
            output_param_bag->element.aggr_data.data_len = sizeof(MHSI_API_SERVICE_REF);

            if (MHSI_INT_STATUS_OK != status)
            {
                output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
            }
            ++param_count;
        }

        /* Retrieve service key or key depending on configuration */
        if ((request_fields & MHSI_API_SERVICE_REQUEST_FIELDS_KEY) ||
            (request_fields & MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_KEY))
        {
            uint8_t *p_key;
            uint32_t length = 0U;
            bool     string_valid = false;

            column += 1;
            if (DBENGINE_API_ColumnText(prep_stmt,
                                        column,
                                        &string) != DBENGINE_API_STATUS_OK)
            {
                status = MHSI_INT_STATUS_NOT_OK;
                MHSI_QC_LOG_ERROR(("Failed to retrieve Key"));
            }
            else
            {
                if (NULL == string)
                {
                    MHSI_QC_LOG_INFO1(("Key not found"));
                }
                else
                {
                    length = (uint32_t)(strlen(string) + 1);
                    if (length <= 1u)
                    {
                        MHSI_QC_LOG_INFO1(("Key empty"));
                    }
                    else
                    {
                        MHSI_QC_LOG_INFO1(("Key found - length %u", length));
                        string_valid = true;
                    }
                }

                /* Create key request field */
                if (request_fields & MHSI_API_SERVICE_REQUEST_FIELDS_KEY)
                {
                    MHSI_PTR_ASSIGN((result_param_bag + param_count), MHSI_API_OUT_PARAM_BAG_PARAMETER*, output_param_bag);
                    output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_KEY;
                    output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;

                    if (string_valid == true)
                    {
                        MHSI_PTR_ASSIGN((mem_index + total_size), uint8_t*, p_key);
                        total_size += sizeof(uint8_t) * length;

                        memcpy(p_key, string, length);

                        output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                        output_param_bag->element.string_data.string_type = MHSI_API_STRING_TYPE_PLAINSTRING;
                        output_param_bag->element.string_data.string_element.plain_string.string = (uint8_t *)p_key;
                        output_param_bag->element.string_data.string_element.plain_string.string_length = length;
                    }
                    param_count++;
                }

                if (true == MHSI_CFG_UsingServiceKeyReference())
                {
                    /* Create service key request field */
                    if (request_fields & MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_KEY)
                    {
                        MHSI_PTR_ASSIGN((result_param_bag + param_count), MHSI_API_OUT_PARAM_BAG_PARAMETER*, output_param_bag);
                        output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_SERVICE_KEY;
                        output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;

                        if (string_valid == true)
                        {
                            svc_key = (uint16_t)atoi(string);
                            output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                            output_param_bag->element.int_value = svc_key;
                        }
                        param_count++;
                    }
                }
                else if (!(request_fields & MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_KEY))
                {
                    MHSI_QC_LOG_WARN(("Attempting to request service key field when MHSI_USE_SERVICE_KEY_AS_REF configured false."));
                }
                else
                {
                    /* nothing to be done */
                }

                /* Tidy up*/
                (void)DBENGINE_API_Free(string);
                string = NULL;
            }
        }

        if (((request_fields & MHSI_API_SERVICE_REQUEST_FIELDS_URI) ||
            (request_fields & MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_FLAGS) ||
            (request_fields & MHSI_API_SERVICE_REQUEST_FIELDS_OFFER_ID)) &&
             MHSI_IS_STATUS_SET(information->service_db_columns, MHSI_CONFIG_SERVICE_DB_FIELD_BINXML_FRAG))

        {
            column += 1;

            if (DBENGINE_API_ColumnBlob(prep_stmt,
                                        column,
                                        (DBENGINE_API_Blob*)&binxml_frag) == DBENGINE_API_STATUS_OK)
            {

                    memset(
                        &(service_schema_fields),
                        0xFF,
                        sizeof(MHSI_QC_SERVICE_SCHEMA_FIELDS));

                    service_schema_fields.media_list = NULL;

                    if(request_fields & MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_FLAGS)
                    {
                        MHSI_QC_LOG_INFO1(("Service Flags expected"));
                        service_schema_fields.required_fields |= MHSI_QC_SVC_SCHEMA_FIELD_SERVICE_FLAGS;
                    }

                    if(request_fields & MHSI_API_SERVICE_REQUEST_FIELDS_OFFER_ID)
                    {
                        MHSI_QC_LOG_INFO1(("Offer IDs expected"));
                        service_schema_fields.required_fields |= MHSI_QC_SVC_SCHEMA_FIELD_OFFER_ID;
                    }

                    if(request_fields & MHSI_API_SERVICE_REQUEST_FIELDS_URI)
                    {
                        MHSI_QC_LOG_INFO1(("Logo URI expected"));
                        service_schema_fields.required_fields |= MHSI_QC_SVC_SCHEMA_FIELD_URI;
                    }

                    binxml_param.schema_type = MHSI_QC_XML_SCHEMA_TYPE_SERVICE;
                    binxml_param.tag = NULL;
                    binxml_param.binxml_output.svc_schema_output = &service_schema_fields;

                    status = MHSI_QC_BinXMLDecodeResourceManagement(MHSI_QC_XML_SCHEMA_TYPE_SERVICE,
                                                                    (void *)&service_schema_fields,
                                                                    true);

                    if (MHSI_INT_STATUS_OK != status)
                    {
                        MHSI_QC_LOG_ERROR(("Resource allocation failed for BinXML decoding."));
                    }

                    if ((NULL != binxml_frag) && (status == MHSI_INT_STATUS_OK))
                    {
                        MHSI_QC_LOG_INFO1(("Decoding BinXML"));
                        status = MHSI_QC_DecodeBinXML(
                                                    binxml_frag,
                                                    &binxml_param);

                        if(MHSI_INT_STATUS_OK != status)
                        {
                            MHSI_QC_LOG_ERROR(("Decoding of Service BinXML failed."));
                            status = MHSI_INT_STATUS_NOT_OK;
                        }
                    }

                    if (MHSI_INT_STATUS_OK == status)
                    {
                        if (request_fields & MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_FLAGS)
                        {
                            MHSI_API_SERVICE_FLAGS service_flags;

                            MHSI_PTR_ASSIGN((result_param_bag + param_count), MHSI_API_OUT_PARAM_BAG_PARAMETER*, output_param_bag);

                            output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_FLAGS;
                            output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
                            output_param_bag->element.int_value = 0U;

                            /* Retrieve flags from decoded binXML and merge it with the one in cache */
                            if (service_schema_fields.service_flags != MHSI_INT_INVALID_NUMBER)
                            {
                                service_flags = (MHSI_API_SERVICE_FLAGS)service_schema_fields.service_flags;

                                /* Merge binXML and cache flags */
                                if (true == MHSI_CFG_UsingServiceKeyReference())
                                {
                                    if (0u != svc_key)
                                    {
                                        MHSI_QC_UpdateServiceFlagsFromCacheByKey(svc_key, &service_flags);
                                    }
                                }
                                else
                                {
                                    if (NULL != svc_ref)
                                    {
                                        MHSI_QC_UpdateServiceFlagsFromCacheByRef(svc_ref, &service_flags);
                                    }
                                }
                                MHSI_QC_LOG_INFO1(("Service flags: %u", service_flags));

                                output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                                output_param_bag->element.int_value = (uint32_t)service_flags;
                            }
                            param_count++;
                        }

                        if(MHSI_API_SERVICE_REQUEST_FIELDS_STREAMING_POLICY & request_fields)
                        {
                            uint32_t policy;

                            MHSI_PTR_ASSIGN((result_param_bag + param_count), MHSI_API_OUT_PARAM_BAG_PARAMETER*, output_param_bag);

                            if (MHSI_INT_INVALID_NUMBER != service_schema_fields.streaming_policy)
                            {
                                policy = service_schema_fields.streaming_policy;
                                MHSI_QC_LOG_INFO1(("Streaming policy: %u", policy));
                                output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_STREAMING_POLICY;
                                output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                                output_param_bag->element.int_value = policy;
                            }
                            else
                            {
                                MHSI_QC_LOG_INFO1(("Streaming policy not found"));
                                output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_FLAGS;
                                output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
                                output_param_bag->element.int_value = 0U;
                            }
                            param_count++;
                        }


                        if(MHSI_API_SERVICE_REQUEST_FIELDS_OFFER_ID & request_fields)
                        {
                            MHSI_API_OUT_PARAM_SERVICE_OFFER_IDS *offerIds;
                            uint32_t *offerIdList;
                            uint32_t count;

                            MHSI_PTR_ASSIGN((result_param_bag + param_count), MHSI_API_OUT_PARAM_BAG_PARAMETER*, output_param_bag);

                            if(service_schema_fields.offer_id_index != 0xFFFFFFFFU )
                            {
                                MHSI_PTR_ASSIGN((mem_index + total_size), MHSI_API_OUT_PARAM_SERVICE_OFFER_IDS*, offerIds);

                                total_size += sizeof(MHSI_API_OUT_PARAM_SERVICE_OFFER_IDS);

                                /* Index starts from 0, so total number of Ids = last index + 1 */
                                offerIds->numOfferIds = service_schema_fields.offer_id_index + 1U;

                                MHSI_QC_LOG_INFO1(("Num Offer IDs: %u",offerIds->numOfferIds));

                                MHSI_PTR_ASSIGN((mem_index + total_size), uint32_t*, offerIdList);
                                total_size += (uint32_t)(sizeof(uint32_t) * offerIds->numOfferIds);

                                for(count=0; count < offerIds->numOfferIds; count++)
                                {
                                    offerIdList[count] = service_schema_fields.offer_id[count];
                                }

                                offerIds->offerIds = offerIdList;

                                output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_OFFER_ID;
                                output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                                output_param_bag->element.aggr_data.pdata = (void *)offerIds;
                                output_param_bag->element.aggr_data.data_len = sizeof(offerIds) +
                                                                               (sizeof(uint32_t) * offerIds->numOfferIds);
                            }
                            else
                            {
                                MHSI_QC_LOG_WARN(("Offer ID list not found"));
                                output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_OFFER_ID;
                                output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
                            }
                            param_count++;
                        }

                        if(MHSI_API_SERVICE_REQUEST_FIELDS_URI & request_fields)
                        {
                            uint8_t *uri;
                            uint32_t length = 0U;
                            int32_t pref_lang_index = MHSI_QC_INVALID_MEDIA_LIST_INDEX;

                            MHSI_PTR_ASSIGN((result_param_bag + param_count), MHSI_API_OUT_PARAM_BAG_PARAMETER*, output_param_bag);
                            output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_LOGO_URI;
                            output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_INVALID;
                            param_count++;

                            if (service_schema_fields.media_list_index != MHSI_QC_INVALID_MEDIA_LIST_INDEX)
                            {
                                MHSI_QC_TOOLS_GetPreferredLangMediaListIndex(service_schema_fields.media_list, service_schema_fields.media_list_index, &pref_lang_index);

                                /* setting to the first available uri if none match, behavior To be confirmed whether to fall back to
                                   first available or return nothing, as of now keeping the behavior as it was previously */
                                if (pref_lang_index == MHSI_QC_INVALID_MEDIA_LIST_INDEX)
                                {
                                    pref_lang_index = 0;
                                }

                                length = (strlen((char *)service_schema_fields.media_list[pref_lang_index].uri) + 1);

                                if(length != 1U )
                                {
                                    MHSI_QC_LOG_INFO1(("Logo URI length: %u",length));

                                    MHSI_PTR_ASSIGN((mem_index + total_size), uint8_t*, uri);
                                    total_size += sizeof(uint8_t) * length;

                                    memcpy(uri,service_schema_fields.media_list[pref_lang_index].uri,length);

                                    output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_LOGO_URI;
                                    output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
                                    output_param_bag->element.string_data.string_type = MHSI_API_STRING_TYPE_PLAINSTRING;
                                    output_param_bag->element.string_data.string_element.plain_string.string = (void *)uri;
                                    output_param_bag->element.string_data.string_element.plain_string.string_length = length;
                                }
                            }
                            else
                            {
                                MHSI_QC_LOG_INFO1(("Service Logo URI not found - no media list object found in service.BinXML"));
                            }

                        }
                    }

                /* free the resources allocated for BinXML */
                (void)MHSI_QC_BinXMLDecodeResourceManagement(MHSI_QC_XML_SCHEMA_TYPE_SERVICE,
                                                            (void *)&service_schema_fields,
                                                            false);
            }
        }

        svc_results->num_of_result_params = param_count;
        service_info->numResults += 1U;
    }
    else
    {
        status = MHSI_INT_STATUS_NOT_OK;
        MHSI_QC_LOG_ERROR(("Query type not supported"));
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/******************************************************************************
 * Function Name : MHSI_QC_ServiceListCreateSession
 *****************************************************************************/
 /*!
 *  @brief              This interface will be used to create the service
 *                      list session.
 *
 *
 *  @param[out]         list_handle - output holding the service list session.
 *
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                MH SI was initialized and ready.
 *
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_QC_ServiceListCreateSession(MHSI_API_LIST_HANDLE *list_handle)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    uint32_t l_index = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ServiceListCreateSession");
    MHSI_QC_LOG_FN_ENTRY();

    for (l_index = 0U; l_index < MHSI_QC_MAX_NUM_SERVICE_LIST_SESSIONS; l_index++)
    {
        if (f_mhsi_qc_service_list_session[l_index].state ==
                MHSI_QC_SERVICE_LIST_SESSION_STATE_FREE)
        {
            f_mhsi_qc_service_list_session[l_index].state =
                MHSI_QC_SERVICE_LIST_SESSION_STATE_ALLOCATED;

            /**
             * Update the list handle
             */
            *list_handle = l_index;

            status = MHSI_INT_STATUS_OK;
            break;
        }
    }


    MHSI_QC_LOG_FN_EXIT(MHSI_ErrorConvertIntToAPI(status));
    return (MHSI_ErrorConvertIntToAPI(status));
}

/******************************************************************************
 * Function Name : MHSI_QC_ServiceListDestroySession
 *****************************************************************************/
 /*!
 *  @brief              This interface will be used to destroy the search
 *                      session before when start search failed currently
 *
 *  @param[in]         list_handle - input param holding the list handle for
 *                     the destroy request has occured.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                Search session is created already & list handle is valid
 *
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_QC_ServiceListDestroySession(MHSI_API_LIST_HANDLE list_handle)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_SERVICE_LIST_SESSION *svc_list_session;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ServiceListDestroySession");
    MHSI_QC_LOG_FN_ENTRY();

    if (list_handle < MHSI_QC_MAX_NUM_SERVICE_LIST_SESSIONS)
    {
        svc_list_session = &f_mhsi_qc_service_list_session[list_handle];
        (void)memset(svc_list_session,
                     0,
                     sizeof(MHSI_QC_SERVICE_LIST_SESSION));
        f_mhsi_qc_service_list_session[list_handle].state = MHSI_QC_SERVICE_LIST_SESSION_STATE_FREE;
    }
    else
    {
        status = MHSI_INT_STATUS_NOT_OK;
        MHSI_QC_LOG_ERROR(("Invalid Handle"));
    }
    MHSI_QC_LOG_FN_EXIT(status);
    return (status);
}

/*******************************************************************************
 *  Function Name : MHSI_QC_ValidateServiceListHandle
 ******************************************************************************/
 /*!
 *  @brief          Function to validate the service list handle.
 *
 *  @param[in]      svc_list_handle - service list handle.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - list handle is valid.
 *                  MHSI_INT_STATUS_NOT_OK - handle is not valid.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_ValidateServiceListHandle(
                        MHSI_API_LIST_HANDLE list_handle)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    if ((list_handle < MHSI_QC_MAX_NUM_SERVICE_LIST_SESSIONS) &&
        (f_mhsi_qc_service_list_session[list_handle].state == MHSI_QC_SERVICE_LIST_SESSION_STATE_ALLOCATED))
    {
        status = MHSI_INT_STATUS_OK;
    }

    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_InitSvcListSession
 ******************************************************************************/
 /*!
 *  @brief          Function that initialises service list session.
 *
 *  @param[in]      void
 *
 *  @return         void
 ******************************************************************************/
void MHSI_QC_InitSvcListSession(void)
/******************************************************************************/
{
    uint32_t l_index = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_InitSvcListSession");

    for (l_index = 0U; l_index < MHSI_QC_MAX_NUM_SERVICE_LIST_SESSIONS; l_index++)
    {
        f_mhsi_qc_service_list_session[l_index].state =
            MHSI_QC_SERVICE_LIST_SESSION_STATE_FREE;

    }
}


/*******************************************************************************
 *  Function Name : MHSI_QC_GetRequiredInputFields
 ******************************************************************************/
 /*!
 *  @brief          Gets the type of all the required input fields needed for the query.
 *
 *  @param[in]  requested_fields - Bitmask of requested fields.
 *  @param[out]  expected_input_fields - Bitmask of expected input fields.
 *
 ******************************************************************************/
static void MHSI_QC_GetRequiredInputFields(
                                     MHSI_API_SERVICE_REQUEST_FIELDS requested_fields,
                                     uint32_t *expected_input_fields)
{
    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GetRequiredInputFields");

    *expected_input_fields = 0U;

    MHSI_QC_LOG_INFO1(("Requested fields: 0x%x",requested_fields));

    if ((requested_fields & MHSI_API_SERVICE_REQUEST_FIELDS_SERVICE_FLAGS)||
        (requested_fields & MHSI_API_SERVICE_REQUEST_FIELDS_URI) ||
        (requested_fields & MHSI_API_SERVICE_REQUEST_FIELDS_OFFER_ID) ||
        (requested_fields & MHSI_API_SERVICE_REQUEST_FIELDS_QUERY_RESULT)||
        (requested_fields & MHSI_API_SERVICE_REQUEST_FIELDS_STREAMING_POLICY))
    {
        if (true == MHSI_CFG_UsingServiceKeyReference())
        {
            *expected_input_fields |= ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_A_SERVICE_KEY_LIST);
            MHSI_QC_LOG_INFO1(("Required field: MHSI_API_IN_PARAM_TYPE_A_SERVICE_KEY_LIST"));
        }
        else
        {
            *expected_input_fields |= ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST );
            MHSI_QC_LOG_INFO1(("Required field: MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST"));
        }
    }

    if (requested_fields & MHSI_API_SERVICE_REQUEST_FIELDS_QUERY_RESULT)
    {
        *expected_input_fields |= ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_A_SERVICE_GROUP_IDS);
        MHSI_QC_LOG_INFO1(("Required field: MHSI_API_IN_PARAM_TYPE_A_SERVICE_GROUP_IDS"));
    }
}

