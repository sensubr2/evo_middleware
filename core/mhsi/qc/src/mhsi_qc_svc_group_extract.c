/*****************************************************************************
*  Copyright (c) 2012  : NDS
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
*  Task/Module Name            : Complete Service Group Extractor / Query Controller
*  File Name                   : mhsi_qc_svc_group_extract.c
*  Originated                  : 12/11/2012
*
*  Description                 : This source file implements the functinality
*                                to extract service group information based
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


#define MHSI_QC_SERVICE_GROUP_INVALID_GROUP_ID  (0xFFFFFFFFU)

/*!
 *  @brief  Enumeration values identifying service list sessions states
 */
typedef enum MHSI_QC_SERVICE_GROUP_LIST_SESSION_STATE_TAG
{
    MHSI_QC_SERVICE_GROUP_LIST_SESSION_STATE_FREE           = 0,
    MHSI_QC_SERVICE_GROUP_LIST_SESSION_STATE_ALLOCATED      = 1
}MHSI_QC_SERVICE_GROUP_LIST_SESSION_STATE;

/*!
 *  @brief Service group query types.
 */
typedef enum MHSI_QC_SERVICE_GROUP_LIST_QUERY_TYPE_TAG
{
    MHSI_QC_SERVICE_GROUP_LIST_QUERY_TYPE_ALL_GROUPS = 0,
    MHSI_QC_SERVICE_GROUP_LIST_QUERY_TYPE_BY_GROUP_ID = 1,
    MHSI_QC_SERVICE_GROUP_LIST_QUERY_TYPE_BY_GROUP_HDL = 2
}MHSI_QC_SERVICE_GROUP_LIST_QUERY_TYPE;

/*!
 *  @brief Structure containing information regarding a service group object.
 */
typedef struct MHSI_QC_SERVICE_GROUP_OBJECT_TAG
{
    int32_t                             sg_handle;
    uint32_t                            group_id;
    MHSI_QC_SERVICE_GROUP_SCHEMA_FIELDS schema_fields;
}MHSI_QC_SERVICE_GROUP_OBJECT;

/*!
 *  @brief Structure containing information required to retrieve results for
 *         a service group session.
 */
typedef struct MHSI_QC_SERVICE_GROUP_LIST_GROUP_HANDLES_INFO_TAG
{
    int32_t curr_root_grp_hdl;
    uint32_t root_group_id;
    MHSI_QC_SERVICE_GROUP_CHILD_GROUPS *child_groups;
    uint32_t num_handles;
    uint32_t curr_indx;
}MHSI_QC_SERVICE_GROUP_LIST_SESSION_GROUP_HANDLES_INFO;

/*!
 *  @brief Structure containing information regarding service group queriess.
 */
typedef struct MHSI_QC_SERVICE_GROUP_QUERIES_TAG
{
    char *query_string;
    MHSI_QC_DB_PrepStmtCallBack xCallBack;
}MHSI_QC_SERVICE_GROUP_QUERIES;


/*!
 *  @brief Structure containing information regarding a service list session.
 */
typedef struct MHSI_QC_SERVICE_GROUP_LIST_SESSION_TAG
{
    MHSI_QC_SERVICE_GROUP_LIST_SESSION_STATE    state;
    MHSI_QC_DB_SLOT*                      db_slot;
    MHSI_API_SERVICE_GROUP_REQUEST_FIELDS request_fields;
    MHSI_QC_SERVICE_GROUP_LIST_QUERY_TYPE query_type;
    MHSI_QC_SERVICE_GROUP_LIST_SESSION_GROUP_HANDLES_INFO group_handles;
}MHSI_QC_SERVICE_GROUP_LIST_SESSION;

extern bool g_mhsi_initialized;
static MHSI_QC_SERVICE_GROUP_LIST_SESSION f_mhsi_qc_service_group_list_session[MHSI_QC_MAX_NUM_SERVICE_LIST_SESSIONS];

static MHSI_INT_STATUS MHSI_QC_ServiceGroup_GetRootServiceGroupCB(
                                                            void* p_arg,
                                                            int32_t argc,
                                                            const char** str_val,
                                                            const int32_t* str_len,
                                                            const int32_t* int_val,
                                                            void* results);

static MHSI_INT_STATUS MHSI_QC_ServiceGroup_GetChildServiceGroupCB(
                                                            void* p_arg,
                                                            int32_t argc,
                                                            const char** str_val,
                                                            const int32_t* str_len,
                                                            const int32_t* int_val,
                                                            void* results);


/* Service group queries and callbacks */
static MHSI_QC_SERVICE_GROUP_QUERIES f_mhsi_qc_service_group_list_queries[] =
{
    {/* MHSI_QC_SERVICE_GROUP_LIST_QUERY_TYPE_ALL_GROUPS */
        "SELECT "
            "sg_handle, service_group_id, binxml_fragment "
        "FROM "
            "ServiceGroup "
        "WHERE "
            "sg_handle > :PREV_SG_HDL "
        "ORDER BY "
            "sg_handle ASC;",
        MHSI_QC_ServiceGroup_GetRootServiceGroupCB,
    },
    {/* MHSI_QC_SERVICE_GROUP_LIST_QUERY_TYPE_BY_GROUP_ID */
        "SELECT "
            "sg_handle, service_group_id, binxml_fragment "
        "FROM "
            "ServiceGroup "
        "WHERE "
            "service_group_id = :SVG_GRP_ID;",
        MHSI_QC_ServiceGroup_GetRootServiceGroupCB,
    },
    {/* MHSI_QC_SERVICE_GROUP_LIST_QUERY_TYPE_BY_GROUP_HDL */
        "SELECT "
            "sg_handle, service_group_id, binxml_fragment "
        "FROM "
            "ServiceGroup "
        "WHERE "
            "sg_handle = :SVG_GRP_HDL;",
        MHSI_QC_ServiceGroup_GetChildServiceGroupCB,
    }
};

#ifdef DIAG_DEBUG

static void MHSI_DEBUG_OutParamBagEachEvent(MHSI_API_OUTPUT_SERVICE_GROUP_INFO *service_group_info )
{
    MHSI_API_OUT_PARAM_BAG_PARAMETER *output_param_bag;
    uint32_t event_count;
    uint32_t param_count;
    uint32_t value;
    uint8_t *string;

    MHSI_QC_DECLARE_FUNCTION("MHSI_DEBUG_OutParamBagEachEvent");
    MHSI_LOG_FN_ENTRY();

    for ( event_count = 0U; event_count< service_group_info->num_results; ++event_count)
    {
        MHSI_QC_LOG_INFO1(("Service Group Count: %d",event_count));

        for ( param_count = 0U;
              param_count< service_group_info->info_param_bag->num_of_result_params;
              ++param_count )
        {
            output_param_bag = &(service_group_info->info_param_bag[event_count].result_param_bag[param_count]);

            switch (output_param_bag->result_params)
            {
                case MHSI_API_RESULT_PARAM_TYPE_SERVICE_GROUP_TYPE:
                    value = output_param_bag->element.int_value;
                    MHSI_QC_LOG_INFO1(("    Group type       = %d", value));
                    break;

                case MHSI_API_RESULT_PARAM_TYPE_SERVICE_GROUP_ID:
                    value = output_param_bag->element.int_value;
                    MHSI_QC_LOG_INFO1(("    Group ID         = %d", value));
                    break;

                case MHSI_API_RESULT_PARAM_TYPE_SERVICE_GROUP_COUNTRY_CODE:
                    string = output_param_bag->element.string_data.string_element.plain_string.string;
                    MHSI_QC_LOG_INFO1(("    Group Country    = %.3s", string));
                    break;

                case MHSI_API_RESULT_PARAM_TYPE_SERVICE_GROUP_NAME:
                    string = output_param_bag->element.string_data.string_element.plain_string.string;
                    MHSI_QC_LOG_INFO1(("    Group Name       = %.20s", string));
                    break;

                case MHSI_API_RESULT_PARAM_TYPE_SERVICE_GROUP_DESC:
                    string = output_param_bag->element.string_data.string_element.plain_string.string;
                    MHSI_QC_LOG_INFO1(("    Group Description = %.100s", string));
                    break;

                default: MHSI_QC_LOG_ERROR(("Invalid parameter type %d", output_param_bag->result_params));
                    break;
            }
        }
    }
    MHSI_QC_LOG_FN_EXIT(0);
    return;
}

static void MHSI_QC_ServiceGroup_PrintServiceGroupObj(MHSI_QC_SERVICE_GROUP_OBJECT *svg_grp_obj,
                                                      int line)
{
    int ii;
    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ServiceGroup_PrintServiceGroupObj");

    MHSI_QC_LOG_INFO1(("Service object details at line %d", line));

    MHSI_QC_LOG_INFO1(("sg handle = %d",svg_grp_obj->sg_handle));
    MHSI_QC_LOG_INFO1(("group id  = %d",svg_grp_obj->group_id));
    MHSI_QC_LOG_INFO1(("type      = %d",svg_grp_obj->schema_fields.type));
    MHSI_QC_LOG_INFO1(("country   = %c%c%c",
                        svg_grp_obj->schema_fields.country[0],
                        svg_grp_obj->schema_fields.country[1],
                        svg_grp_obj->schema_fields.country[2]));

    MHSI_QC_LOG_INFO1(("  Descriptions:"));
    for(ii = 0U; ii <= svg_grp_obj->schema_fields.description_indx; ii++)
    {
        MHSI_QC_LOG_INFO1(("    lang        = %c%c%c",
                            svg_grp_obj->schema_fields.description[ii].lang[0],
                            svg_grp_obj->schema_fields.description[ii].lang[1],
                            svg_grp_obj->schema_fields.description[ii].lang[2]));
        MHSI_QC_LOG_INFO1(("    name        = %.20s",svg_grp_obj->schema_fields.description[ii].name));
        MHSI_QC_LOG_INFO1(("    short desc  = %.100s",svg_grp_obj->schema_fields.description[ii].short_desc));
    }

    MHSI_QC_LOG_INFO1(("  Child Groups:"));
    for(ii = 0U; ii <= svg_grp_obj->schema_fields.child_group_indx; ii++)
    {
        MHSI_QC_LOG_INFO1(("    handle ref  = %d",svg_grp_obj->schema_fields.child_groups[ii].handle_ref));
        MHSI_QC_LOG_INFO1(("    order num   = %d",svg_grp_obj->schema_fields.child_groups[ii].order_num));
    }

    return;
}

#else

#define MHSI_DEBUG_OutParamBagEachEvent(a)
#define MHSI_QC_ServiceGroup_PrintServiceGroupObj(a,b)

#endif



/*******************************************************************************
* Function Name: MHSI_QC_ServiceGroup_InitServiceGroupObj
*******************************************************************************/
/*!
* @brief    Initialise a service group object.
*
* @param[] service_group_obj
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static void MHSI_QC_ServiceGroup_InitServiceGroupObj(MHSI_QC_SERVICE_GROUP_OBJECT *service_group_obj)
{
    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ServiceGroup_InitServiceGroupObj");
    MHSI_LOG_FN_ENTRY();

    (void)memset(service_group_obj, 0 , sizeof(*service_group_obj));

    MHSI_QC_LOG_FN_EXIT(0);
    return;
}


/*******************************************************************************
* Function Name: MHSI_QC_ServiceGroupList_ComputeSingleResultMemory
*******************************************************************************/
/*!
* @brief
*
* @param[in] service_params
* @param[] param_count
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
uint32_t MHSI_QC_ServiceGroupList_ComputeSingleResultMemory(
                                            MHSI_API_SERVICE_GROUP_REQUEST_FIELDS service_params,
                                            uint32_t *param_count)
{
     uint32_t total_size = 0U;
     uint32_t num_params = 1U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ServiceGroupList_ComputeSingleResultMemory");
    MHSI_QC_LOG_FN_ENTRY();

    if(service_params & MHSI_API_SERVICE_GROUP_REQUEST_FIELDS_GROUP_TYPE)
    {
        total_size += sizeof(MHSI_API_OUT_PARAM_BAG_PARAMETER);
        num_params++;
    }

    if(service_params & MHSI_API_SERVICE_GROUP_REQUEST_FIELDS_GROUP_ID)
    {
        total_size += sizeof(MHSI_API_OUT_PARAM_BAG_PARAMETER);
        num_params++;
    }

    if(service_params & MHSI_API_SERVICE_GROUP_REQUEST_FIELDS_COUNTRY_CODE)
    {
        total_size += sizeof(MHSI_API_OUT_PARAM_BAG_PARAMETER);
        total_size += (MHSI_QC_ISO_COUNTRY_CODE_LENGTH * sizeof(uint8_t));
        num_params++;
    }

    if(service_params & MHSI_API_SERVICE_GROUP_REQUEST_FIELDS_NAME)
    {
        total_size += sizeof(MHSI_API_OUT_PARAM_BAG_PARAMETER);
        total_size += (MHSI_QC_SERVICE_GROUP_NAME_MAX_LENGTH * sizeof(uint8_t));
        num_params++;
    }


    if(service_params & MHSI_API_SERVICE_GROUP_REQUEST_FIELDS_DESCRIPTION)
    {
        total_size += sizeof(MHSI_API_OUT_PARAM_BAG_PARAMETER);
        total_size += (MHSI_QC_SERVICE_GROUP_SHORT_DESC_MAX_LENGTH* sizeof(uint8_t));
        num_params++;
    }

    total_size += sizeof(MHSI_API_OUTPUT_PARAM_SERVICE_GROUP_INFO);

    *param_count = num_params;

    MHSI_QC_LOG_INFO1((" Total Size :%u ",total_size));

    MHSI_QC_LOG_FN_EXIT(0);
    return total_size;
}


/*******************************************************************************
* Function Name: MHSI_QC_ServiceGroup_ExtractSvcGroupInfo
*******************************************************************************/
/*!
* @brief    Extract service group from sqlite and binxml
*
* @param[] p_arg
* @param[] str_val
* @param[] str_len
* @param[] int_val
* @param[] svg_group_obj
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ServiceGroup_ExtractSvcGroupInfo(
                                                            const char** str_val,
                                                            const int32_t* str_len,
                                                            const int32_t* int_val,
                                                            MHSI_QC_SERVICE_GROUP_OBJECT *svc_group_obj)
{
    char *binxml_fragment;
    MHSI_QC_BINXML_PARAM binxml_param;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ServiceGroup_ExtractSvcGroupInfo");
    MHSI_LOG_FN_ENTRY();

    str_val = str_val;

    svc_group_obj->sg_handle = int_val[MHSI_QC_RESULT_ELEMENT_0];
    svc_group_obj->group_id = int_val[MHSI_QC_RESULT_ELEMENT_1];

    MHSI_QC_LOG_INFO1(("Found service group with sg_handle = %d, group_id = %d",
                        svc_group_obj->sg_handle,
                        svc_group_obj->group_id));

    if(str_val[MHSI_QC_RESULT_ELEMENT_2])
    {
        binxml_fragment = (char*)MHSI_QC_MALLOC(
                                (uint32_t)str_len[MHSI_QC_RESULT_ELEMENT_2] + 1U);

        if(NULL == binxml_fragment)
        {
            MHSI_QC_LOG_ERROR(("Failed to allocate %d bytes", str_len[MHSI_QC_RESULT_ELEMENT_2] + 1U));
        }
        else
        {
            memcpy(binxml_fragment,
                   str_val[MHSI_QC_RESULT_ELEMENT_2],
                   (size_t)str_len[MHSI_QC_RESULT_ELEMENT_2]);

            binxml_fragment[str_len[MHSI_QC_RESULT_ELEMENT_2]] = NULL_TERMINATOR;

            MHSI_QC_LOG_INFO1(("Decode binxml to get details"));

            binxml_param.schema_type = MHSI_QC_XML_SCHEMA_TYPE_SERVICE_GROUP;
            binxml_param.tag = NULL;
            binxml_param.binxml_output.svc_group_schema_output = &(svc_group_obj->schema_fields);

            status = MHSI_QC_DecodeBinXML((char*)binxml_fragment,
                                          &binxml_param);

            if(MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("Decoding of Service Group BinXML failed for sg_handle %d",
                                   svc_group_obj->sg_handle));
            }
            else
            {
                status = MHSI_INT_STATUS_OK;
            }
            MHSI_QC_FREE(binxml_fragment);


            MHSI_QC_LOG_INFO1(("(svc_group_obj->schema_fields.type) = %d",(svc_group_obj->schema_fields.type)));
        }
    }
    else
    {
        MHSI_QC_LOG_WARN(("Binxml fragment not found"));
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
* Function Name: MHSI_QC_ServiceGroup_GetRootServiceGroupCB
*******************************************************************************/
/*!
* @brief    SQlite callback to process root service groups
*
* @param[] p_arg
* @param[in] argc
* @param[] str_val
* @param[] str_len
* @param[] int_val
* @param[] results
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ServiceGroup_GetRootServiceGroupCB(
                                                            void* p_arg,
                                                            int32_t argc,
                                                            const char** str_val,
                                                            const int32_t* str_len,
                                                            const int32_t* int_val,
                                                            void* results)
{
    MHSI_QC_SERVICE_GROUP_OBJECT *svc_group_obj;
    bool *root_group_found;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ServiceGroup_GetRootServiceGroupCB");
    MHSI_LOG_FN_ENTRY();

   /*   "SELECT "
            "sg_handle, service_group_id, binxml_fragment "
        "FROM "
            "ServiceGroup "
        "WHERE "
            "sg_handle > :PREV_SG_HDL "
        "ORDER BY sg_handle ASC;"
   */

    str_val = str_val;
    str_len = str_len;
    int_val = int_val;
    argc    = argc;

    root_group_found = (bool*)results;

    svc_group_obj = (MHSI_QC_SERVICE_GROUP_OBJECT*)p_arg;

    if(MHSI_INT_STATUS_OK != MHSI_QC_ServiceGroup_ExtractSvcGroupInfo(str_val,
                                                                      str_len,
                                                                      int_val,
                                                                      svc_group_obj))
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_ServiceGroup_ExtractSvcGroupInfo FAILED"));
    }
    else
    {
        if(MHSI_QC_SERVICE_GROUP_TYPE_BOUQUET == svc_group_obj->schema_fields.type)
        {
            *root_group_found = true;
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
* Function Name: MHSI_QC_ServiceGroup_GetChildServiceGroupCB
*******************************************************************************/
/*!
* @brief    SQlite callback to process child service groups
*
* @param[] p_arg
* @param[in] argc
* @param[] str_val
* @param[] str_len
* @param[] int_val
* @param[] results
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ServiceGroup_GetChildServiceGroupCB(
                                                            void* p_arg,
                                                            int32_t argc,
                                                            const char** str_val,
                                                            const int32_t* str_len,
                                                            const int32_t* int_val,
                                                            void* results)
{
    MHSI_QC_SERVICE_GROUP_OBJECT *svc_group_obj;
    bool *child_group_found;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ServiceGroup_GetRootServiceGroupCB");
    MHSI_LOG_FN_ENTRY();

/*      "SELECT "
            "sg_handle, service_group_id, binxml_fragment "
        "FROM "
            "ServiceGroup "
        "WHERE "
            "sg_handle = :SVG_GRP_HDL;"
*/
    str_val = str_val;
    str_len = str_len;
    int_val = int_val;
    argc    = argc;

    child_group_found = (bool*)results;

    svc_group_obj = (MHSI_QC_SERVICE_GROUP_OBJECT*)p_arg;

    if(MHSI_INT_STATUS_OK != MHSI_QC_ServiceGroup_ExtractSvcGroupInfo(str_val,
                                                                      str_len,
                                                                      int_val,
                                                                      svc_group_obj))
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_ServiceGroup_ExtractSvcGroupInfo FAILED"));
    }
    else
    {
        if(MHSI_QC_SERVICE_GROUP_TYPE_SUB_BOUQUET == svc_group_obj->schema_fields.type)
        {
            *child_group_found = true;
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
* Function Name: MHSI_QC_ServiceGroupList_PrepareQuery
*******************************************************************************/
/*!
* @brief    Prepare queries based on session type.
*
* @param[] in_param
* @param[] session
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ServiceGroupList_PrepareQuery(
                                     MHSI_QC_IN_PARAM_INFO *in_param,
                                     MHSI_QC_SERVICE_GROUP_LIST_SESSION  *session)
{
    SYSTEM_STATUS db_status;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_DB_SLOT* db_slot;
    MHSI_QC_SLOT_CRITERION slot_crit;
    MHSI_QC_SERVICE_GROUP_LIST_QUERY_TYPE query_type;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ServiceGroupList_PrepareQuery");
    MHSI_QC_LOG_FN_ENTRY();

    status              = MHSI_INT_STATUS_OK;
    db_status           = DBENGINE_API_STATUS_ERROR;

    in_param = in_param; /* MISRA */

    db_slot = NULL;

    if (in_param->service_group_retreival_type == MHSI_API_SERVICE_GROUP_TYPE_CHILD)
    {
        if(in_param->param_bit_info & ( (uint32_t)1U << (uint32_t)MHSI_API_IN_PARAM_TYPE_I_SERVICE_GROUP_ID))
        {
            MHSI_QC_LOG_INFO1(("Service Group ID given"));
            query_type = MHSI_QC_SERVICE_GROUP_LIST_QUERY_TYPE_BY_GROUP_HDL;
            session->group_handles.root_group_id = in_param->service_group_id;
        }
        else
        {
            MHSI_QC_LOG_ERROR(("Retreival of child groups without root group id not supported"));
            status = MHSI_INT_STATUS_INVALID_PARAMETER;
        }
    }
    else if(in_param->service_group_retreival_type == MHSI_API_SERVICE_GROUP_TYPE_ROOT)
    {
        MHSI_QC_LOG_INFO1(("Service group ID not included in the input. Get all service groups"));
        query_type = MHSI_QC_SERVICE_GROUP_LIST_QUERY_TYPE_ALL_GROUPS;
    }
    else
    {
        status = MHSI_INT_STATUS_INVALID_PARAMETER;
    }

    if (MHSI_INT_STATUS_OK == status)
    {
        /* Fetch the database */
        MHSI_QC_LOG_INFO1(("Fetching DB"));

        slot_crit.scour_crit = MHSI_QC_SCOUR_CRITERION_INDEX;
        slot_crit.db_crit.file_index = 1U;

        /* Fetch the db to get a db slot */
        if(MHSI_INT_STATUS_OK != (status = MHSI_QC_FetchDB(MHSI_INT_FILE_TYPE_SERVICE,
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
            session->db_slot = db_slot;
            session->query_type = query_type;

            /* Lock the database */
            if(MHSI_INT_STATUS_OK != MHSI_QC_LockDBMutex( &(db_slot->db_mutex)))
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_LockDBMutex failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            else
            {
                MHSI_QC_LOG_INFO1(("Preparing query: %s",
                                   f_mhsi_qc_service_group_list_queries[query_type].query_string));

                /* Prepare the query to be executed. Bind can be done during retreive */
                db_status = DBENGINE_API_Prepare(
                                db_slot->db_handle,
                                f_mhsi_qc_service_group_list_queries[query_type].query_string,
                                -1,
                                &(db_slot->prep_stmt.svc_group_prep_stmt.prep_stmt_get_svc_group),
                                NULL);

                if (DBENGINE_API_STATUS_OK != db_status)
                {
                    MHSI_QC_LOG_ERROR(("DBENGINE_API_Prepare 0x%08X, %s, \"%s\"",
                                        db_status,
                                        MHSI_QC_DBErrorMsg(db_slot->db_handle),
                                        f_mhsi_qc_service_group_list_queries[query_type].query_string));
                    status = MHSI_INT_STATUS_NOT_OK;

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


/*******************************************************************************
* Function Name: MHSI_QC_ServiceGroup_GetDescriptionIndex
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
static void MHSI_QC_ServiceGroup_GetDescriptionIndex(const MHSI_QC_SERVICE_GROUP_DESCRIPTION *descriptions,
                                                     int32_t num_desc,
                                                     int32_t *matching_desc_indx)
{
    char     preferred_language[100] = {0};
    char *pref_lang_ptr = NULL;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ServiceGroup_GetDescriptionIndex");
    MHSI_LOG_FN_ENTRY();

    MHSI_CC_IFToQC_GetPreferredLanguages(preferred_language);

    pref_lang_ptr = preferred_language;

    while(pref_lang_ptr[0] != 0)
    {
        MHSI_QC_LOG_INFO1(("Finding match for %c%c%c",
                            pref_lang_ptr[0],
                            pref_lang_ptr[1],
                            pref_lang_ptr[2]));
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
        *matching_desc_indx = 0;
        MHSI_QC_LOG_ERROR(("Not found matching lang code = %s, choosing 1st lang", preferred_language));
    }

    MHSI_QC_LOG_FN_EXIT(0);
    return;
}

/*******************************************************************************
* Function Name: MHSI_QC_PopulateSvcGroupListResults
*******************************************************************************/
/*!
* @brief    Populate service group object properties into the outpurt param bag
*
* @param[] retrieval_criteria
* @param[] service_group_object
* @param[in] request_fields
* @param[in] result_offset
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_PopulateSvcGroupListResults(
                                    const MHSI_API_INPUT_SERVICE_GROUP_LIST_RETRIEVE *retrieval_criteria,
                                    const MHSI_QC_SERVICE_GROUP_OBJECT               *service_group_object,
                                    MHSI_API_SERVICE_GROUP_REQUEST_FIELDS             request_fields,
                                    uint32_t                                          result_offset)
{

    uint32_t total_size;
    uint32_t param_count;
    uint32_t size_of_each_result;
    uint32_t op_param_count;
    uint8_t *mem_index;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_API_OUT_PARAM_BAG_PARAMETER *result_param_bag;
    MHSI_API_OUT_PARAM_BAG_PARAMETER *output_param_bag;
    MHSI_API_OUTPUT_PARAM_SERVICE_GROUP_INFO *svc_group_results;
    uint8_t *country;
    uint8_t *name;
    uint8_t *short_desc;
    int32_t matching_desc_indx = -1;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_PopulateSvcGroupListResults");
    MHSI_QC_LOG_FN_ENTRY();

    size_of_each_result = MHSI_QC_ServiceGroupList_ComputeSingleResultMemory(request_fields,
                                                            &op_param_count);


    /*==================================================================================================
    memchunk:
    |+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++|
    |_______________________MHSI_API_OUTPUT_PARAM_SERVICE_GROUP_INFO 1__________________________|-->PB1(for Svc Grp 1)
    |_______________________MHSI_API_OUTPUT_PARAM_SERVICE_GROUP_INFO 2__________________________|-->PB2(for Svc Grp 2)
    |_____________________________________________________________________________________|
    |_____________________________________________________________________________________|
    |PB for param 1| PB for param 2|.........||memory for pointers of param 1|memory for  |--> size of
    |pointers of param 2||.............                        (for PB1(Svc Grp 1))       |each result
    |-------------------------------------------------------------------------------------|
    |PB for param 1| PB for param 2|.........||memory for pointers of param 1|memory for  |
    |pointers of param 2||.............                        (for PB2(Svc Grp 2))       |
    |-------------------------------------------------------------------------------------|                                                                                     |
    |                                                                                     |
    |-------------------------------------------------------------------------------------|
    |                                                                                     |
    |+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++|
    =================================================================================================*/

    total_size  = 0U;
    param_count = 0U;


    svc_group_results =(MHSI_API_OUTPUT_PARAM_SERVICE_GROUP_INFO *)retrieval_criteria->memory_chunk
                    + result_offset;

    mem_index = (uint8_t *)retrieval_criteria->memory_chunk
                +(retrieval_criteria->num_of_results * sizeof(MHSI_API_OUTPUT_PARAM_SERVICE_GROUP_INFO))
                +(result_offset*size_of_each_result);

    MHSI_PTR_ASSIGN((mem_index + total_size), MHSI_API_OUT_PARAM_BAG_PARAMETER*, result_param_bag);

    total_size += ((uint32_t)sizeof(MHSI_API_OUT_PARAM_BAG_PARAMETER) * (uint32_t)op_param_count );

    svc_group_results->result_param_bag = result_param_bag;
    svc_group_results->num_of_result_params = 0U;


    /* Find the index of the description to be used.
     * The language set in MHSI should be the same as that in the description.
     */
    if((request_fields & MHSI_API_SERVICE_GROUP_REQUEST_FIELDS_NAME) ||
       (request_fields & MHSI_API_SERVICE_GROUP_REQUEST_FIELDS_DESCRIPTION))
    {
        MHSI_QC_ServiceGroup_GetDescriptionIndex(service_group_object->schema_fields.description,
                                                 service_group_object->schema_fields.description_indx + 1,
                                                 &matching_desc_indx);
    }


    /* Retrieve Group Type */
    if (request_fields & MHSI_API_SERVICE_GROUP_REQUEST_FIELDS_GROUP_TYPE)
    {
        MHSI_PTR_ASSIGN((result_param_bag + param_count), MHSI_API_OUT_PARAM_BAG_PARAMETER*, output_param_bag);

        output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_GROUP_TYPE;
        output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
        output_param_bag->element.int_value = ((uint32_t)service_group_object->schema_fields.type ==
                                                    MHSI_QC_SERVICE_GROUP_TYPE_BOUQUET) ?
                                                MHSI_API_SERVICE_GROUP_TYPE_ROOT:
                                                MHSI_API_SERVICE_GROUP_TYPE_CHILD;
        param_count++;
    }

    if (request_fields & MHSI_API_SERVICE_GROUP_REQUEST_FIELDS_GROUP_ID)
    {
        MHSI_PTR_ASSIGN((result_param_bag + param_count), MHSI_API_OUT_PARAM_BAG_PARAMETER*, output_param_bag);

        output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_GROUP_ID;
        output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
        output_param_bag->element.int_value = (uint32_t)service_group_object->group_id;
        param_count++;
    }

    if (request_fields & MHSI_API_SERVICE_GROUP_REQUEST_FIELDS_COUNTRY_CODE)
    {
        MHSI_PTR_ASSIGN((result_param_bag + param_count), MHSI_API_OUT_PARAM_BAG_PARAMETER*, output_param_bag);

        MHSI_PTR_ASSIGN((mem_index + total_size), uint8_t*, country);

        total_size += (uint32_t)sizeof(sizeof(service_group_object->schema_fields.country));

        (void)memcpy(country,
                     service_group_object->schema_fields.country,
                     sizeof(service_group_object->schema_fields.country));
        country[sizeof(service_group_object->schema_fields.country)] = 0U;

        output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_GROUP_COUNTRY_CODE;
        output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
        output_param_bag->element.string_data.string_type = MHSI_API_STRING_TYPE_PLAINSTRING;
        output_param_bag->element.string_data.string_element.plain_string.string_length =
                                                                    sizeof(service_group_object->schema_fields.country) + 1U;
        output_param_bag->element.string_data.string_element.plain_string.string = country;
        param_count++;
    }

    if(matching_desc_indx != -1)
    {
        if (request_fields & MHSI_API_SERVICE_GROUP_REQUEST_FIELDS_NAME)
        {
            MHSI_PTR_ASSIGN((result_param_bag + param_count), MHSI_API_OUT_PARAM_BAG_PARAMETER*, output_param_bag);

            MHSI_PTR_ASSIGN((mem_index + total_size), uint8_t*, name);

            total_size += (uint32_t)strlen((char *)service_group_object->schema_fields.description[matching_desc_indx].name) + 1U;

            (void)memcpy(name,
                         service_group_object->schema_fields.description[matching_desc_indx].name,
                         strlen((char *)service_group_object->schema_fields.description[matching_desc_indx].name) + 1U);

            output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_GROUP_NAME;
            output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
            output_param_bag->element.string_data.string_type = MHSI_API_STRING_TYPE_PLAINSTRING;
            output_param_bag->element.string_data.string_element.plain_string.string_length =
                                                                    strlen((char *)name) + 1U;
            output_param_bag->element.string_data.string_element.plain_string.string = name;
            param_count++;
        }

        if (request_fields & MHSI_API_SERVICE_GROUP_REQUEST_FIELDS_DESCRIPTION)
        {
            MHSI_PTR_ASSIGN((result_param_bag + param_count), MHSI_API_OUT_PARAM_BAG_PARAMETER*, output_param_bag);

            MHSI_PTR_ASSIGN((mem_index + total_size), uint8_t*, short_desc);

            total_size += (uint32_t)strlen((char *)service_group_object->schema_fields.description[matching_desc_indx].short_desc) + 1U;

            (void)memcpy(short_desc,
                         service_group_object->schema_fields.description[matching_desc_indx].short_desc,
                         strlen((char *)service_group_object->schema_fields.description[matching_desc_indx].short_desc) + 1U);

            output_param_bag->result_params = MHSI_API_RESULT_PARAM_TYPE_SERVICE_GROUP_DESC;
            output_param_bag->validity = MHSI_API_PARAMETER_VALIDITY_VALID;
            output_param_bag->element.string_data.string_type = MHSI_API_STRING_TYPE_PLAINSTRING;
            output_param_bag->element.string_data.string_element.plain_string.string_length =
                                                                  strlen((char *)short_desc) + 1U;
            output_param_bag->element.string_data.string_element.plain_string.string = short_desc;
            param_count++;
        }
    }

    svc_group_results->num_of_result_params = param_count;

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
* Function Name: MHSI_QC_ServiceGroupList_GetNextRootGroups
*******************************************************************************/
/*!
* @brief    Retreive the next N root groups for the list and populate
*
* @param[] db_handle
* @param[] prep_stmt_get_svc_group
* @param[] group_handles
* @param[] retrieval_criteria
* @param[in] request_fields
* @param[] num_results
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ServiceGroupList_GetNextRootGroups(
                                                              DBENGINE_API_DbContext* db_handle,
                                                              DBENGINE_API_Stmt* prep_stmt_get_svc_group,
                                                              MHSI_QC_SERVICE_GROUP_LIST_SESSION_GROUP_HANDLES_INFO *group_handles,
                                                              const MHSI_API_INPUT_SERVICE_GROUP_LIST_RETRIEVE *retrieval_criteria,
                                                              uint32_t request_fields,
                                                              uint32_t *num_results)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_BIND binds[1];
    bool root_group_found = false;
    MHSI_QC_SERVICE_GROUP_OBJECT service_group_obj;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ServiceGroupList_GetNextRootGroups");
    MHSI_LOG_FN_ENTRY();


    MHSI_QC_LOG_INFO1(("Getting %d root groups",retrieval_criteria->num_of_results));

    for(*num_results = 0U; *num_results <  retrieval_criteria->num_of_results;)
    {
        MHSI_QC_LOG_INFO1(("Retreive root group at index %d", *num_results));

        root_group_found = false;

        MHSI_QC_ServiceGroup_InitServiceGroupObj(&service_group_obj);

        service_group_obj.schema_fields.required_fields = MHSI_QC_SERVICE_GROUP_SCHEMA_FIELD_GROUP_TYPE |
                                                           MHSI_QC_SERVICE_GROUP_SCHEMA_FIELD_COUNTRY |
                                                           MHSI_QC_SERVICE_GROUP_SCHEMA_FIELD_DESCRIPTION;

        binds[0].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[0].value.integer = group_handles->curr_root_grp_hdl;

        if (MHSI_QC_BindValues(db_handle,
                               prep_stmt_get_svc_group,
                               1U,
                               binds) != MHSI_INT_STATUS_OK)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_BindValues failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
        else
        {
            MHSI_QC_LOG_INFO1(("Query Bind successful"));

            /* Get next service group object. */
            status = MHSI_QC_DB_ExecPrepStmt(prep_stmt_get_svc_group,
                                             (void *)&service_group_obj,
                                             &root_group_found,
                                             f_mhsi_qc_service_group_list_queries[MHSI_QC_SERVICE_GROUP_LIST_QUERY_TYPE_ALL_GROUPS].xCallBack);

            if (MHSI_INT_STATUS_OK != status)
            {
                MHSI_QC_LOG_ERROR(("Failed status: %d, %s",
                                    status,
                                    MHSI_QC_DBErrorMsg(db_handle)));
            }
            else
            {
                MHSI_QC_ServiceGroup_PrintServiceGroupObj(&service_group_obj, __LINE__);

                if(true == root_group_found)
                {
                    /* update last queried sg_handle */
                    group_handles->curr_root_grp_hdl = service_group_obj.sg_handle;

                    /* if service object is a root group */
                    MHSI_QC_LOG_INFO1(("Found root group %d. Populate", service_group_obj.sg_handle));

                    status = MHSI_QC_PopulateSvcGroupListResults(retrieval_criteria,
                                                                 &service_group_obj,
                                                                 request_fields,
                                                                 *num_results);
                    if(MHSI_INT_STATUS_OK != status)
                    {
                        MHSI_QC_LOG_ERROR(("MHSI_QC_PopulateSvcListResults FAILED. status 0x%x",status));
                    }
                    else
                    {
                        MHSI_QC_LOG_INFO1(("Populated service group info for sg_handle %d",
                                            service_group_obj.sg_handle));
                        (*num_results)++;
                    }
                }
                else
                {
                    MHSI_QC_LOG_WARN(("Unable to find any more root groups"));
                    status = MHSI_INT_STATUS_INFO_NOT_FOUND;
                    break;
                }
            }
        }
    }

    MHSI_QC_LOG_INFO1(("Populated a total of %d root groups", *num_results));
    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
* Function Name: MHSI_QC_ServiceGroupList_GetChildGroupHandles
*******************************************************************************/
/*!
* @brief    For a given group_id, find all child handles.
*
* @param[] db_handle
* @param[] group_handles
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ServiceGroupList_GetChildGroupHandles(
                                      DBENGINE_API_DbContext* db_handle,
                                      MHSI_QC_SERVICE_GROUP_LIST_SESSION_GROUP_HANDLES_INFO *group_handles)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_BIND binds[1];
    bool root_group_found = false;
    uint32_t indx = 0U;
    DBENGINE_API_Stmt* prep_stmt_get_svc_group_by_id;
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    MHSI_QC_SERVICE_GROUP_OBJECT service_group_obj;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ServiceGroupList_GetChildGroupHandles");
    MHSI_LOG_FN_ENTRY();

    MHSI_QC_LOG_INFO1(("Retreive child groups for root_group_id %d", group_handles->root_group_id));

    group_handles->num_handles = 0U;

    MHSI_QC_ServiceGroup_InitServiceGroupObj(&service_group_obj);

    service_group_obj.schema_fields.required_fields = MHSI_QC_SERVICE_GROUP_SCHEMA_FIELD_GROUP_TYPE |
                                                       MHSI_QC_SERVICE_GROUP_SCHEMA_FIELD_CHILD_GROUPS;

    /* Prepare the query to be executed. Bind can be done during retreive */
    db_status = DBENGINE_API_Prepare(
                    db_handle,
                    f_mhsi_qc_service_group_list_queries[MHSI_QC_SERVICE_GROUP_LIST_QUERY_TYPE_BY_GROUP_ID].query_string,
                    -1,
                    &prep_stmt_get_svc_group_by_id,
                    NULL);

    if(DBENGINE_API_STATUS_OK != db_status)
    {
        MHSI_QC_LOG_ERROR(("DBENGINE_API_Prepare 0x%08X, %s, \"%s\"",
                            db_status,
                            MHSI_QC_DBErrorMsg(db_handle),
                            f_mhsi_qc_service_group_list_queries[MHSI_QC_SERVICE_GROUP_LIST_QUERY_TYPE_BY_GROUP_ID].query_string));
    }
    else
    {
        binds[0].type = MHSI_QC_BIND_TYPE_INTEGER;
        binds[0].value.integer = group_handles->root_group_id;

        if (MHSI_QC_BindValues(db_handle,
                               prep_stmt_get_svc_group_by_id,
                               1U,
                               binds) != MHSI_INT_STATUS_OK)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_BindValues failed."));
        }
        else
        {
            MHSI_QC_LOG_INFO1(("Query Bind successful"));

            if (MHSI_INT_STATUS_OK != MHSI_QC_DB_ExecPrepStmt(
                                 prep_stmt_get_svc_group_by_id,
                                 (void *)&service_group_obj,
                                 &root_group_found,
                                 f_mhsi_qc_service_group_list_queries[MHSI_QC_SERVICE_GROUP_LIST_QUERY_TYPE_BY_GROUP_ID].xCallBack))
            {
                MHSI_QC_LOG_FATAL(("MHSI_QC_DB_ExecPrepStmt Failed status: %s",
                                   MHSI_QC_DBErrorMsg(db_handle)));
            }
            else
            {
                /* reset values */
                if(false == root_group_found)
                {
                    MHSI_QC_LOG_WARN(("Group ID %d is not a root group", group_handles->root_group_id));
                    status = MHSI_INT_STATUS_OK;
                }
                else if((-1) != service_group_obj.schema_fields.child_group_indx)
                {
                    MHSI_QC_ServiceGroup_PrintServiceGroupObj(&service_group_obj, __LINE__);

                    group_handles->child_groups = MHSI_QC_MALLOC(sizeof(MHSI_QC_SERVICE_GROUP_CHILD_GROUPS) *
                                                    (service_group_obj.schema_fields.child_group_indx + 1));

                    if(NULL == group_handles->child_groups)
                    {
                        MHSI_QC_LOG_ERROR(("Malloc failed for %d bytes",
                                           (sizeof(MHSI_QC_SERVICE_GROUP_CHILD_GROUPS) *
                                                    (service_group_obj.schema_fields.child_group_indx + 1))));
                        status = MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE;
                    }
                    else
                    {
                        group_handles->num_handles = (uint32_t)service_group_obj.schema_fields.child_group_indx + 1;
                        (void)memcpy(group_handles->child_groups,
                                     service_group_obj.schema_fields.child_groups,
                                     (sizeof(MHSI_QC_SERVICE_GROUP_CHILD_GROUPS) *
                                                    (service_group_obj.schema_fields.child_group_indx + 1)));

                        group_handles->root_group_id = MHSI_QC_SERVICE_GROUP_INVALID_GROUP_ID;
                        group_handles->curr_indx = 0U;

                        MHSI_QC_LOG_INFO1(("%d child group handles:", group_handles->num_handles));
                        for(indx = 0U; indx < group_handles->num_handles; indx++)
                        {
                            MHSI_QC_LOG_INFO1(("child handle[%d] = %d", indx,group_handles->child_groups[indx]));
                        }

                        status = MHSI_INT_STATUS_OK;
                    }
                }
                else
                {
                    MHSI_QC_LOG_WARN(("No child groups found for service group id %d", group_handles->root_group_id));
                    status = MHSI_INT_STATUS_OK;
                }

                /**
                 * Finalise the prepared statement
                 */
                if(prep_stmt_get_svc_group_by_id)
                {
                    db_status = DBENGINE_API_Finalize(prep_stmt_get_svc_group_by_id);

                    if (DBENGINE_API_STATUS_OK != db_status)
                    {
                        MHSI_QC_LOG_ERROR(("Failed status: %d, %s",
                                            db_status,
                                            MHSI_QC_DBErrorMsg(db_handle)));
                    }
                }
            }
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
* Function Name: MHSI_QC_ServiceGroupList_GetNextChildGroups
*******************************************************************************/
/*!
* @brief    Retreive the next N child groups for the list and populate
*
* @param[] db_handle
* @param[] prep_stmt_get_svc_group
* @param[] group_handles
* @param[] retrieval_criteria
* @param[in] request_fields
* @param[] num_results
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ServiceGroupList_GetNextChildGroups(
                                                              DBENGINE_API_DbContext* db_handle,
                                                              DBENGINE_API_Stmt* prep_stmt_get_svc_group,
                                                              MHSI_QC_SERVICE_GROUP_LIST_SESSION_GROUP_HANDLES_INFO *group_handles,
                                                              const MHSI_API_INPUT_SERVICE_GROUP_LIST_RETRIEVE *retrieval_criteria,
                                                              uint32_t request_fields,
                                                              uint32_t *num_results)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_BIND binds[1];
    bool child_group_found = false;
    MHSI_QC_SERVICE_GROUP_OBJECT service_group_obj;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ServiceGroupList_GetNextChildGroups");
    MHSI_LOG_FN_ENTRY();

    MHSI_QC_LOG_INFO1(("Getting %d child groups",retrieval_criteria->num_of_results));

    for(*num_results = 0U; *num_results <  retrieval_criteria->num_of_results;)
    {
        if(group_handles->curr_indx < group_handles->num_handles)
        {
            MHSI_LOG_INFO1(("Retreive child groups for sg_handle %d", group_handles->child_groups[group_handles->curr_indx]));

            MHSI_QC_ServiceGroup_InitServiceGroupObj(&service_group_obj);

            service_group_obj.schema_fields.required_fields = MHSI_QC_SERVICE_GROUP_SCHEMA_FIELD_GROUP_TYPE |
                                                              MHSI_QC_SERVICE_GROUP_SCHEMA_FIELD_COUNTRY |
                                                              MHSI_QC_SERVICE_GROUP_SCHEMA_FIELD_DESCRIPTION;

            binds[0].type = MHSI_QC_BIND_TYPE_INTEGER;
            binds[0].value.integer = group_handles->child_groups[group_handles->curr_indx].handle_ref;

            if (MHSI_QC_BindValues(db_handle,
                                   prep_stmt_get_svc_group,
                                   1U,
                                   binds) != MHSI_INT_STATUS_OK)
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_BindValues failed."));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            else
            {
                MHSI_QC_LOG_INFO1(("Query Bind successful"));

                status = MHSI_QC_DB_ExecPrepStmt(prep_stmt_get_svc_group,
                                                 (void *)&service_group_obj,
                                                 &child_group_found,
                                                 f_mhsi_qc_service_group_list_queries[MHSI_QC_SERVICE_GROUP_LIST_QUERY_TYPE_BY_GROUP_HDL].xCallBack);

                if (MHSI_INT_STATUS_OK != status)
                {
                    MHSI_QC_LOG_ERROR(("Failed status: %d, %s",
                                       status,
                                       MHSI_QC_DBErrorMsg(db_handle)));
                }
                else
                {
                    if(true == child_group_found)
                    {
                        MHSI_QC_ServiceGroup_PrintServiceGroupObj(&service_group_obj, __LINE__);

                        MHSI_QC_LOG_INFO1(("Found child group sg_handle %d. Populate", service_group_obj.sg_handle));

                        status = MHSI_QC_PopulateSvcGroupListResults(retrieval_criteria,
                                                                     &service_group_obj,
                                                                     request_fields,
                                                                     *num_results);
                        if(MHSI_INT_STATUS_OK != status)
                        {
                            MHSI_QC_LOG_ERROR(("MHSI_QC_PopulateSvcListResults FAILED. status 0x%x",status));
                        }
                        else
                        {
                            MHSI_QC_LOG_INFO1(("Populated service group info for sg_handle %d",
                                                group_handles->child_groups[group_handles->curr_indx]));
                            group_handles->curr_indx++;
                            (*num_results)++;
                        }
                    }
                    else
                    {
                        MHSI_QC_LOG_WARN(("sg_handle %d is not a child group", service_group_obj.sg_handle));
                    }
                }
            }
        }
        else
        {
            MHSI_QC_LOG_WARN(("No more child groups"));
            break;
        }
    }

    MHSI_QC_LOG_INFO1(("Populated a total of %d child groups", *num_results));
    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
* Function Name: MHSI_QC_ServiceGroupList_CreateSession
*******************************************************************************/
/*!
* @brief    Create a session for service group list retrievals.
*
* @param[] list_handle
* @param[]
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ServiceGroupList_CreateSession(MHSI_API_LIST_HANDLE *list_handle)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    uint32_t l_index = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ServiceGroupList_CreateSession");
    MHSI_QC_LOG_FN_ENTRY();

    for (l_index = 0U; l_index < MHSI_QC_MAX_NUM_SERVICE_LIST_SESSIONS; l_index++)
    {
        MHSI_QC_LOG_INFO1(("index %d, state %d",l_index, f_mhsi_qc_service_group_list_session[l_index].state));
        if (f_mhsi_qc_service_group_list_session[l_index].state ==
                MHSI_QC_SERVICE_GROUP_LIST_SESSION_STATE_FREE)
        {
            f_mhsi_qc_service_group_list_session[l_index].state =
                MHSI_QC_SERVICE_GROUP_LIST_SESSION_STATE_ALLOCATED;
            f_mhsi_qc_service_group_list_session[l_index].group_handles.child_groups = NULL;
            f_mhsi_qc_service_group_list_session[l_index].group_handles.num_handles = 0U;
            f_mhsi_qc_service_group_list_session[l_index].group_handles.curr_root_grp_hdl = -1;


            /**
             * Update the list handle
             */
            *list_handle = l_index;

            status = MHSI_INT_STATUS_OK;
            break;
        }
    }


    return (status);
}

/*******************************************************************************
* Function Name: MHSI_QC_ServiceGroupList_DestroySession
*******************************************************************************/
/*!
* @brief    Destroy service group list session.
*
* @param[in] list_handle
* @param[]
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ServiceGroupList_DestroySession(MHSI_API_LIST_HANDLE list_handle)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_SERVICE_GROUP_LIST_SESSION *svc_list_session;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ServiceGroupList_DestroySession");
    MHSI_QC_LOG_FN_ENTRY();

    if (list_handle < MHSI_QC_MAX_NUM_SERVICE_LIST_SESSIONS)
    {
        svc_list_session = &f_mhsi_qc_service_group_list_session[list_handle];

        if(NULL != svc_list_session->group_handles.child_groups)
        {
            MHSI_QC_FREE(svc_list_session->group_handles.child_groups);
            svc_list_session->group_handles.num_handles = 0U;
        }

        (void)memset(svc_list_session,
                     0,
                     sizeof(MHSI_QC_SERVICE_GROUP_LIST_SESSION));
        f_mhsi_qc_service_group_list_session[list_handle].state = MHSI_QC_SERVICE_GROUP_LIST_SESSION_STATE_FREE;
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
 *  Function Name : MHSI_QC_ServiceGroupList_ValidateHandle
 ******************************************************************************/
 /*!
 *  @brief          Function to validate the service group list handle.
 *
 *  @param[in]      list_handle - service group list handle.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - list handle is valid.
 *                  MHSI_INT_STATUS_NOT_OK - handle is not valid.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_ServiceGroupList_ValidateHandle(MHSI_API_LIST_HANDLE list_handle)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    if ((list_handle < MHSI_QC_MAX_NUM_SERVICE_LIST_SESSIONS) &&
        (f_mhsi_qc_service_group_list_session[list_handle].state == MHSI_QC_SERVICE_GROUP_LIST_SESSION_STATE_ALLOCATED))
    {
        status = MHSI_INT_STATUS_OK;
    }

    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_InitSvcGroupListSession
 ******************************************************************************/
 /*!
 *  @brief          Function that initialises service group list session.
 *
 *  @return         void
 ******************************************************************************/
void MHSI_QC_InitSvcGroupListSession(void)
/******************************************************************************/
{
    uint32_t l_index = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_InitSvcGroupListSession");

    for (l_index = 0U; l_index < MHSI_QC_MAX_NUM_SERVICE_LIST_SESSIONS; l_index++)
    {
        f_mhsi_qc_service_group_list_session[l_index].state =
            MHSI_QC_SERVICE_GROUP_LIST_SESSION_STATE_FREE;
    }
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
MHSI_API_STATUS MHSI_API_ServiceGroupListCreate(const MHSI_API_INPUT_SERVICE_GROUP_LIST *service_group_criteria,
                                                MHSI_API_LIST_HANDLE                    *list_handle)
{
    MHSI_API_STATUS         status;
    MHSI_INT_STATUS         int_status;
    MHSI_QC_IN_PARAM_INFO   in_param = {0u};

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_ServiceGroupListCreate");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_LockApiMutex();

    status          = MHSI_API_STATUS_OK;
    int_status      = MHSI_INT_STATUS_OK;


    if (g_mhsi_initialized == false)
    {
        int_status = MHSI_INT_STATUS_NOT_OK;
        MHSI_QC_LOG_ERROR(("MHSI is not Initialized"));
    }
    else if (( service_group_criteria == NULL ) ||
             ( service_group_criteria->request_fields == 0U ) ||
             (list_handle == NULL)) /* Input Validation*/
    {
        MHSI_QC_LOG_ERROR(("Invalid Parameter"));
        int_status = MHSI_INT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if( MHSI_INT_STATUS_OK != MHSI_QC_ParseInputParamBag( &in_param,
                                            service_group_criteria->in_param_bag,
                                            service_group_criteria->num_of_params ))
        {
            MHSI_QC_LOG_ERROR(("Error in Parsing Param Bag"));
            int_status = MHSI_INT_STATUS_NOT_OK;
        }

        if (int_status == MHSI_INT_STATUS_OK)
        {
            /* Prepare query to extract Service info from db */
            if (MHSI_INT_STATUS_OK != MHSI_QC_ServiceGroupList_CreateSession(list_handle))
            {
                MHSI_QC_LOG_ERROR(("Error in Creating list session"));
                int_status = MHSI_INT_STATUS_NOT_OK;
            }
            else
            {
                f_mhsi_qc_service_group_list_session[(*list_handle)].request_fields = service_group_criteria->request_fields;

                int_status = MHSI_QC_ServiceGroupList_PrepareQuery(
                                                      &in_param,
                                                      &f_mhsi_qc_service_group_list_session[(*list_handle)]);
                /* Destroy the session in case of failure */
                if (MHSI_INT_STATUS_OK != int_status)
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_ServiceGroupList_PrepareQuery FAILED. status = 0x%X",int_status));
                }
                else if(MHSI_QC_SERVICE_GROUP_LIST_QUERY_TYPE_BY_GROUP_HDL ==
                        f_mhsi_qc_service_group_list_session[(*list_handle)].query_type)
                {
                    int_status = MHSI_QC_ServiceGroupList_GetChildGroupHandles(
                                     f_mhsi_qc_service_group_list_session[(*list_handle)].db_slot->db_handle,
                                     &f_mhsi_qc_service_group_list_session[(*list_handle)].group_handles);
                    if(MHSI_INT_STATUS_OK != int_status)
                    {
                        MHSI_QC_LOG_ERROR(("Failed to get child group handles. status = 0x%X", int_status));
                    }
                }
                else
                {
                    int_status = MHSI_INT_STATUS_OK;
                }

                if(MHSI_INT_STATUS_OK != int_status)
                {
                    if(MHSI_INT_STATUS_INVALID_PARAMETER == int_status)
                    {
                        (void)MHSI_QC_ServiceGroupList_DestroySession(*list_handle);
                    }
                    else
                    {
                        if (MHSI_API_STATUS_OK != MHSI_API_ServiceGroupListDestroy(*list_handle))
                        {
                            MHSI_QC_LOG_ERROR(("MHSI_QC_ServiceGroupList_DestroySession Failed."));
                        }
                    }
                }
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
MHSI_API_STATUS MHSI_API_ServiceGroupListRetrieve(MHSI_API_LIST_HANDLE list_handle,
                                                  MHSI_API_LIST_RETRIEVAL_DIRECTION direction,
                                                  MHSI_API_INPUT_SERVICE_GROUP_LIST_RETRIEVE *retrieval_criteria,
                                                  MHSI_API_OUTPUT_SERVICE_GROUP_INFO *service_group_info)
{
    uint32_t size_of_single_result;
    uint32_t out_param_count;
    uint32_t total_size;
    MHSI_API_STATUS status;
    MHSI_INT_STATUS int_status = MHSI_INT_STATUS_OK;
    MHSI_QC_DB_SLOT* db_slot;
    MHSI_QC_SERVICE_GROUP_LIST_SESSION *service_group_session = NULL;
    uint32_t num_results = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_ServiceListRetrieveNext");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_LockApiMutex();

    retrieval_criteria = retrieval_criteria;

    if(MHSI_API_LIST_RETRIEVAL_DIRECTION_FORWARD != direction)
    {
        MHSI_QC_LOG_ERROR(("Direction %d not supported"));
        int_status = MHSI_INT_STATUS_FEATURE_NOT_SUPPORTED;
    }
    else if((NULL == retrieval_criteria) ||
            (NULL == service_group_info))
    {
        int_status = MHSI_INT_STATUS_INVALID_PARAMETER;
    }
    else if (MHSI_INT_STATUS_OK == MHSI_QC_ServiceGroupList_ValidateHandle(list_handle))
    {
        db_slot = f_mhsi_qc_service_group_list_session[list_handle].db_slot;
        service_group_session = &f_mhsi_qc_service_group_list_session[list_handle];

        /* retrieve request fields (stored in service list session structure) */
        size_of_single_result = MHSI_QC_ServiceGroupList_ComputeSingleResultMemory(
                                                                    service_group_session->request_fields,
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
            service_group_info->num_results            = 0U;
            service_group_info->info_param_bag        = NULL;

            if(service_group_session->query_type == MHSI_QC_SERVICE_GROUP_LIST_QUERY_TYPE_ALL_GROUPS)
            {
                int_status = MHSI_QC_ServiceGroupList_GetNextRootGroups(
                                                     db_slot->db_handle,
                                                     db_slot->prep_stmt.svc_group_prep_stmt.prep_stmt_get_svc_group,
                                                     &service_group_session->group_handles,
                                                     retrieval_criteria,
                                                     service_group_session->request_fields,
                                                     &num_results);
            }
            else
            {
                int_status = MHSI_QC_ServiceGroupList_GetNextChildGroups(
                                                     db_slot->db_handle,
                                                     db_slot->prep_stmt.svc_group_prep_stmt.prep_stmt_get_svc_group,
                                                     &service_group_session->group_handles,
                                                     retrieval_criteria,
                                                     service_group_session->request_fields,
                                                     &num_results);

            }

            if (num_results == 0U)
            {
                int_status = MHSI_INT_STATUS_INFO_NOT_FOUND;
                MHSI_QC_LOG_WARN(("Failed to get next root/child group. status = 0x%x", int_status));
            }
            else
            {
                int_status = MHSI_INT_STATUS_OK;
                /* Point the client memory to the param bag of the output */
                service_group_info->num_results = num_results;
                service_group_info->info_param_bag =
                                    (MHSI_API_OUTPUT_PARAM_SERVICE_GROUP_INFO *)retrieval_criteria->memory_chunk;
#ifdef DIAG_DEBUG
                MHSI_DEBUG_OutParamBagEachEvent(service_group_info);
#endif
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
 * Function Name : MHSI_API_ServiceGroupListDestroy
 *****************************************************************************/
/*!
 * @brief               This API releases all the resources required to obtain the
 *                      results using MHSI_API_ServiceGroupListCreate i.e. reset/finalize DB.
 *
 * @param[in]           list_handle - input - handle to identify the service list.
 *
 * @return              Returns the status of the request as MHSI_API_STATUS.
 *                      Possible values are:
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 * @pre                 MHSI was initialized and ready. Service database should be acquired.
 *                      MHSI_API_ServiceGroupListCreate has been successful for the given list.
 *
 * @post                DB is finalized and all the resources are freed up.
*****************************************************************************/
MHSI_API_STATUS MHSI_API_ServiceGroupListDestroy(MHSI_API_LIST_HANDLE list_handle)
{
    MHSI_INT_STATUS int_status = MHSI_INT_STATUS_NOT_OK;
    DBENGINE_API_Stmt *prep_stmt;
    MHSI_API_STATUS status;

    MHSI_QC_DECLARE_FUNCTION("MHSI_API_ServiceGroupListDestroy");
    MHSI_QC_LOG_FN_ENTRY();

    MHSI_LockApiMutex();

    MHSI_QC_LOG_INFO1(("Destroying Session %d", list_handle));

    if ((MHSI_QC_ServiceGroupList_ValidateHandle(list_handle)) == MHSI_INT_STATUS_OK)
    {
        prep_stmt =
            f_mhsi_qc_service_group_list_session[list_handle].db_slot->prep_stmt.svc_group_prep_stmt.prep_stmt_get_svc_group;
        if (DBENGINE_API_Finalize(prep_stmt) != DBENGINE_API_STATUS_OK)
        {
            MHSI_QC_LOG_ERROR(("DBENGINE_API_Finalize Falied"));
        }
        else if (MHSI_INT_STATUS_OK != MHSI_QC_UnlockDBMutex(
                                            &(f_mhsi_qc_service_group_list_session[list_handle].db_slot->db_mutex)))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockDBMutex failed."));
        }
        else if (MHSI_INT_STATUS_OK != MHSI_QC_ShedDB(MHSI_INT_FILE_TYPE_SERVICE,
                                                      f_mhsi_qc_service_group_list_session[list_handle].db_slot))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ShedDB Failed."));
        }
        else if (MHSI_INT_STATUS_OK != MHSI_QC_ServiceGroupList_DestroySession(list_handle))
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ServiceGroupList_DestroySession Failed."));
        }
        else
        {
            int_status = MHSI_INT_STATUS_OK;
        }
    }
    else
    {
        MHSI_QC_LOG_ERROR(("Invalid Handle"));
        int_status = MHSI_INT_STATUS_INVALID_PARAMETER;
    }

    status = MHSI_ErrorConvertIntToAPI(int_status);

    MHSI_UnlockApiMutex();

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


