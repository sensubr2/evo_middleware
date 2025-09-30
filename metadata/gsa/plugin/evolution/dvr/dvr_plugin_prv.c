/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : GSA
*  Task/Module Name     : GSA DVR Plug-In
*  File Name            : dvr_plugin_prv.c
*  Author               : Sairam G
*  Originated           : 13 - 06 - 2013 11:41 AM
*
*  Description          : This File exposes the interfaces to be called by GSA
*
*
******************************************************************************/
/* private include files */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/
#include "dvr_plugin_prv.h"
/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/
/*lint -e717 */ /* This is to supress do while(0) */
/*lint -e801 */ /* This is for goto */
/*lint -e611 */ /* This is for susp cast. it comes for only func ptrs present here */
/*lint -e64 */ /* This is for type mismatch with gsa and pcdb which is nto needed to be resolved */
/*lint -e641 */ /* This is type coversion between pcdb & gsa enums */

/***************************************************************************\
\ Plugin Private Functions
\***************************************************************************/

PRVFUNC XSTATUS DVR_PLUGIN_Prv_AddParamBag(PCDB_PARAMETER_BAG_PARAMETER* param_bag_l,
                                            PCDB_PARAM_TYPE param_type,
                                            PCDB_PARAMETER_MATH_OPERATOR  math_operator,
                                            PCDB_PARAMETER_LOGIC_OPERATOR logical_operator,
                                            XULONG param_value);

PRVFUNC XSTATUS DVR_PLUGIN_Prv_ConvertParamBagType(
                                            GSA_PARAMETER_BAG_PARAMETER* gsaParamType,
                                            PCDB_PARAM_TYPE *pcdb_param_type,
                                            PCDB_PARAMETER_MATH_OPERATOR *pcdb_operation);

PRVFUNC XSTATUS DVR_PLUGIN_Prv_ParseGsaSearchConfig(
                                            GSA_SEARCH_CONFIGURATIONS*  search_config,
                                            PCDB_SEARCH_PARAM*          pcdb_search_param,
                                            XUCHAR**                    search_string);

PRVFUNC void DVR_PLUGIN_Prv_GetContentIdListParamBagCount(
                        GSA_CONTENT_IDENTIFIER_LIST*    content_identifier_list,
                        XULONG*                         num_of_params);

PRVFUNC XSTATUS DVR_PLUGIN_Prv_AddContentIdListParamBag(
                         GSA_CONTENT_IDENTIFIER_LIST*    content_identifier_list,
                         XULONG                          num_params,
                         PCDB_PARAMETER_BAG_PARAMETER**  param_bag,bool is_group_enabled,
                         GSA_GROUP_TYPE_FLAG             group_type);

PRVFUNC void DVR_PLUGIN_Prv_GetBookingInfoParamBagCount(
                        GSA_DVR_BOOKING_INFO_LIST*    booking_info_list,
                        XULONG*                       num_of_params);


PRVFUNC XSTATUS DVR_PLUGIN_Prv_AddBookingInfoParamBag(
                        GSA_DVR_BOOKING_INFO_LIST*     booking_info_list,
                        XULONG                         num_params,
                        PCDB_PARAMETER_BAG_PARAMETER** param_bag);

PRVFUNC void DVR_PLUGIN_Prv_GetContentClassificationParamBagCount(
                        GSA_CONTENT_CLASSIFICATION_TYPE_LIST*    content_classification_list,
                        XULONG*                       num_of_params);


PRVFUNC XSTATUS DVR_PLUGIN_Prv_AddContentClassificationParamBag(
                        GSA_CONTENT_CLASSIFICATION_TYPE_LIST*     content_classification_list,
                        XULONG                         num_params,
                        PCDB_PARAMETER_BAG_PARAMETER** param_bag);

PRVFUNC XSTATUS DVR_PLUGIN_Prv_RetrieveSearchResultInfo(
                                            PCDB_SESSION_HANDLE search_handle,
                                            GSA_RESULT_ELEM**   gsa_result_element,
                                            XPROGRAM_ID        program_id);

PRVFUNC XSTATUS DVR_PLUGIN_Prv_RetrieveAutoCompResultInfo(
                                            PCDB_SESSION_HANDLE search_handle,
                                            GSA_AUTOCOMPLETE_RESULT_ELEMENT**   auto_comp_res_element,
                                            XPROGRAM_ID                        program_id,
                                            GSA_AUTOCOMPLETE_CTX_DATA*         ctx_data);

PRVFUNC XSTATUS DVR_PLUGIN_RetrieveExtendedInfo(
                                            PCDB_SESSION_HANDLE search_handle,
                                            GSA_RESULT_ELEMENT_TYPE   result_type,
                                            XPROGRAM_ID               program_id,
                                            GSA_RESULT_EXT_FIELD_PARAMETER_BAG* extended_info);

#define  NUM_ELEMS(a)         (sizeof(a)/sizeof(*(a)))
#define GROUP_SERIES_AND_SIGNUP (GSA_GROUP_TYPE_SIGNUP | GSA_GROUP_TYPE_SERIES)

#define IS_SERIES_AND_SIGNUP(gType) \
    ((GROUP_SERIES_AND_SIGNUP & gType) == GROUP_SERIES_AND_SIGNUP)
#define IS_SERIES_OR_SIGNUP(gType)  \
    ((GROUP_SERIES_AND_SIGNUP & gType) != 0)
#define IS_SERIES(gType) \
        ((GSA_GROUP_TYPE_SERIES & gType) == GSA_GROUP_TYPE_SERIES)
#define IS_SIGNUP(gType) \
        ((GSA_GROUP_TYPE_SIGNUP & gType) == GSA_GROUP_TYPE_SIGNUP)
#define IS_SHOW(gType) \
        ((GSA_GROUP_TYPE_SHOW & gType) == GSA_GROUP_TYPE_SHOW)
#define IS_PRESENTATION(gType) \
            ((GSA_GROUP_TYPE_PRESENTATION & gType) == GSA_GROUP_TYPE_PRESENTATION)
#define IS_SERIES_NAME(gType) \
            ((GSA_GROUP_TYPE_SERIES_NAME & gType) == GSA_GROUP_TYPE_SERIES_NAME)
#define IS_SEASON_GROUP(gType) \
                ((GSA_GROUP_TYPE_SEASON & gType) == GSA_GROUP_TYPE_SEASON)

#define GROUP_ID_PREFIX               "dvrgrp://"
#define INVALID_GROUP_ID    0

/***************************************************************************\
\ Plugin Utility Variables
\***************************************************************************/

typedef enum PCDB_GSA_PLUGIN_DATA_TYPE_    {
    PCDB_GSA_PLUGIN_DATA_TYPE_INVALID,
    PCDB_GSA_PLUGIN_DATA_TYPE_CHAR,
    PCDB_GSA_PLUGIN_DATA_TYPE_USHORT,
    PCDB_GSA_PLUGIN_DATA_TYPE_ULONG,
    PCDB_GSA_PLUGIN_DATA_TYPE_BOOL,
    PCDB_GSA_PLUGIN_DATA_TYPE_STRING,
    PCDB_GSA_PLUGIN_DATA_TYPE_DATA,
    PCDB_GSA_PLUGIN_DATA_TYPE_LAST
}PCDB_GSA_PLUGIN_DATA_TYPE;

typedef struct GSA_EXTENDED_RESULT_STRUCT_  {
    GSA_PARAM_TYPE gsa_param;
    PCDB_PARAM_TYPE pcdb_param;
    PCDB_GSA_PLUGIN_DATA_TYPE dType;
}GSA_EXTENDED_RESULT_STRUCT;

static XSTATUS GenerateParentGroupID(PCDB_SESSION_HANDLE search_handle, XPROGRAM_ID program_id,
    GSA_RESULT_EXT_FIELD_PARAMETER_BAG *extended_info);

/***************************************************************************\
\ Plugin Utility functions
\***************************************************************************/

PUBFUNC XSTATUS DVR_PLUGIN_Prv_ConvertToGsaStat (PCDB_SEARCH_STATUS pcdb_status, GSA_PLUGIN_SEARCH_STATUS* gsaStat)
{
    XSTATUS return_status = X_OK;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_Prv_ConvertToGsaStat");

    DVR_PLUGIN_INFO(("pcdb_status %u gsaStat 0x%X", pcdb_status, gsaStat));

    switch(pcdb_status)
    {
        case PCDB_SEARCH_STATUS_UNDEF:                /*!< @brief Undefined Search Status. */
            *gsaStat = GSA_PLUGIN_SEARCH_STATUS_UNDEF;
            break;
        case PCDB_SEARCH_STATUS_INITIATED:            /*!< @brief Search Initiated.*/
            *gsaStat = GSA_PLUGIN_SEARCH_STATUS_INITIATED;
            break;
        case PCDB_SEARCH_STATUS_PARTIAL:              /*!< @brief Search in progress but partial
                                                                        results are available.*/
            *gsaStat = GSA_PLUGIN_SEARCH_STATUS_PARTIAL;
            break;
        case PCDB_SEARCH_STATUS_COMPLETED:            /*!< @brief Search completed.*/
            *gsaStat = GSA_PLUGIN_SEARCH_STATUS_COMPLETED;
            break;
        case PCDB_SEARCH_STATUS_INTERRUPTED:          /*!< @brief Search Interrupted.*/
            *gsaStat = GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED;
            break;
        case PCDB_SEARCH_STATUS_FAILED:               /*!< @brief Search Failed.*/
            *gsaStat = GSA_PLUGIN_SEARCH_STATUS_FAILED;
            break;
        case PCDB_SEARCH_STATUS_CLOSED:               /*!< @brief Session has been closed. */
            *gsaStat = GSA_PLUGIN_SEARCH_STATUS_CLOSED;
            break;
        case PCDB_SEARCH_STATUS_LAST_VALUE:            /*!< @brief Last value of Search Status. */
            *gsaStat = GSA_PLUGIN_SEARCH_STATUS_LAST_VALUE;
            break;
        default:
            return_status = XSTATUS_ERROR;
            break;
    }

    DVR_PLUGIN_EXIT(return_status);
    return return_status;
}

PUBFUNC XSTATUS DVR_PLUGIN_Util_CreateSearchParamBags(
                                        GSA_SEARCH_CONFIGURATIONS*   search_config,
                                        GSA_PARAMETER_BAG_PARAMETER* param_bag,
                                        XULONG                       param_count,
                                        GSA_SEARCH_SOURCE_MASK       sources,
                                        PCDB_SEARCH_PARAM*           pcdb_search_param)
{
    XUCHAR group_id_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    XSTATUS                         return_status = X_OK;
    XULONG                          temp_count = param_count;
    XLONG                           bit_param_bags_count = 0;
    XULONG                          temp_criteria_bits = 0;
    PCDB_PLAIN_STRING               plain_str;
    PCDB_PARAM_TYPE                 pcdb_param_type = PCDB_PARAM_TYPE_UNDEF;
    PCDB_PARAMETER_MATH_OPERATOR    pcdb_operation = PCDB_PARAMETER_MATH_OPERATOR_UNDEF;
    PCDB_PARAMETER_BAG_PARAMETER*   param_bag_l;
    GSA_PARAMETER_BAG_PARAMETER*    temp_gsa_parambag;
    PCDB_PARAMETER_BAG_PARAMETER*   last_param_bag = NULL;
    PCDB_SEARCH_STRING_FIELD        pcdb_string_field   = ePCDB_SEARCH_NO_STRING_FIELD;
    GSA_SEARCH_STRING_FIELDS        string_fields = GSA_SEARCH_STRING_FIELD_RESULT_NAME |
                                                    GSA_SEARCH_STRING_FIELD_SYNOPSIS;
    XULONG                          dvr_infolist_pbag_count = 0;
    XULONG                          content_classification_count = 0;
    XULONG                          signup_id = 0;
    XULONG                          series_id = 0;
    XULONG                          group_id = 0;
    STATUS                          cu_stat = ERROR;
    GSA_GROUP_TYPE_FLAG             group_type = GSA_GROUP_TYPE_UNDEF;
    XULONG                          content_instance_flag = 0U;
    GSA_DVR_BOOKING_INFO_LIST*              booking_info_list = NULL;
    GSA_CONTENT_CLASSIFICATION_TYPE_LIST*   content_classification_list = NULL;
    GSA_CONTENT_IDENTIFIER_LIST*            content_identifier_list = NULL;
    GSA_CONTENT_EPG_INFO*                   epg_info = NULL;
    GSA_SERVICE_FILTER_INFO*                service_filter_info = NULL;
    XULONG                                  content_id_list_pbag_count = 0;
    bool                            is_group_enabled = false;
    bool                            is_group_expansion = false;
    bool                            is_content_group_id_set = false;
    bool                            is_multi_level_group_enabled = false;
    CU_CONTENT_SOURCE               source = CU_CONTENT_SOURCE_INVALID;
    CU_CONTENT_TYPE                 type = CU_CONTENT_TYPE_INVALID;
    PCDB_PLAIN_STRING               group_id_plain_str;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_Util_CreateSearchParamBags");

    plain_str.pString = NULL;
    group_id_plain_str.pString = NULL;
    sources = sources;
    DVR_PLUGIN_INFO(("No Of PCDB param bags = %lu", param_count));

    if((0 != param_count) && (NULL != param_bag))
    {
        temp_count = param_count;
        temp_gsa_parambag = param_bag;
        /*look for criteria flag parameter*/
        while(0!= temp_count)
        {
            if(GSA_PARAM_TYPE_CRITERIA_FLAG == temp_gsa_parambag->type)
            {
                if((GSA_SEARCH_CRITERIA_FLAG_SD_EVENT |
                    GSA_SEARCH_CRITERIA_FLAG_HD_EVENT |
                    GSA_SEARCH_CRITERIA_FLAG_3D_EVENT |
                    GSA_SEARCH_CRITERIA_FLAG_UHD_4K_EVENT )
                                & temp_gsa_parambag->data.int_value)
                {
                    /*STREAM_DEFINITION_FLAGS filter to be added*/
                    bit_param_bags_count++;
                }
                if( (GSA_SEARCH_CRITERIA_FLAG_PUSH |GSA_SEARCH_CRITERIA_FLAG_PDL|
                    GSA_SEARCH_CRITERIA_FLAG_RECORDED |GSA_SEARCH_CRITERIA_FLAG_SERIES_EVENT) & temp_gsa_parambag->data.int_value)
                {
                    /*EVENT_TYPE_FLAGS filter to be added*/
                    bit_param_bags_count++;
                }
                param_count += (bit_param_bags_count - 1U);
            }
            else if(GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST == temp_gsa_parambag->type)
            {
                booking_info_list = temp_gsa_parambag->data.aggr_data.pData;
            }
            else if(GSA_PARAM_TYPE_CONTENT_CLASSIFICATION_TYPE_LIST== temp_gsa_parambag->type)
            {
                content_classification_list = temp_gsa_parambag->data.aggr_data.pData;
            }else if(GSA_PARAM_TYPE_CONTENT_IDENTIFIER_LIST == temp_gsa_parambag->type )
            {
                content_identifier_list  = temp_gsa_parambag->data.aggr_data.pData;
            }
            else if(GSA_PARAM_TYPE_CONTENT_GROUP_ID == temp_gsa_parambag->type)
            {
                cu_stat = CU_GetContentSource(
                    temp_gsa_parambag->data.string_data.string.plain_string.pString,&source);

                cu_stat = CU_GetContentType(
                    temp_gsa_parambag->data.string_data.string.plain_string.pString,&type);
                if((CU_CONTENT_SOURCE_CMDC == source) && (CU_CONTENT_TYPE_GROUP == type))
                {
                    cu_stat = CU_GetContentReference(
                        temp_gsa_parambag->data.string_data.string.plain_string.pString,
                        CU_GET_REF_TYPE_CONTENT_ID,
                        (void*)group_id_str,
                        MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                }
                else
                {
                    cu_stat = CU_GetContentReference(
                            temp_gsa_parambag->data.string_data.string.plain_string.pString,
                            CU_GET_REF_TYPE_SIGNUP_ID,
                            (void*)&signup_id,
                            sizeof(XULONG));
                    DVR_PLUGIN_INFO(("After signup Id get : Content_ID recieved = %s\n signup_id = %lu cu_stat 0x%X",
                        temp_gsa_parambag->data.string_data.string.plain_string.pString,
                        signup_id,
                        cu_stat));

                    cu_stat = CU_GetContentReference(
                        temp_gsa_parambag->data.string_data.string.plain_string.pString,
                        CU_GET_REF_TYPE_SERIES_ID,
                        (void*)&series_id,
                        sizeof(XULONG));
                    DVR_PLUGIN_INFO(("after series_id Id get : Content_ID recieved = %s\n series_id = %lu cu_stat 0x%X",
                        temp_gsa_parambag->data.string_data.string.plain_string.pString,
                        series_id,
                        cu_stat));

                    cu_stat = CU_GetContentReference(
                        temp_gsa_parambag->data.string_data.string.plain_string.pString,
                        CU_GET_REF_TYPE_GROUP_ID,
                        (void*)group_id_str,
                        MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

                     /* Extract GroupID integer from string*/
                     if (cu_stat == OK)
                     {
                         sscanf(group_id_str,GROUP_ID_PREFIX"%lu", &group_id);
                     }
                 }
                DVR_PLUGIN_INFO(("after group_id Id get : Content_ID recieved = %s\n group_id = %lu cu_stat 0x%X",
                temp_gsa_parambag->data.string_data.string.plain_string.pString,
                group_id,
                cu_stat));
                is_content_group_id_set = true;
            }
            else if(GSA_PARAM_TYPE_CONTENT_INSTANCE_FLAG == temp_gsa_parambag->type)
            {
                DVR_PLUGIN_INFO(("GSA_PARAM_TYPE_CONTENT_INSTANCE_FLAG is set %u",
                    temp_gsa_parambag->data.int_value));
                content_instance_flag = temp_gsa_parambag->data.int_value;
                param_count--;/* Reduce it as this param type will not be assigned to PCDB */
            }
            else if(GSA_PARAM_TYPE_GROUP_TYPE_FLAG == temp_gsa_parambag->type)
            {
                DVR_PLUGIN_INFO(("GSA_PARAM_TYPE_GROUP_TYPE_FLAG is set %u",
                    temp_gsa_parambag->data.int_value));
                group_type = (GSA_GROUP_TYPE_FLAG)temp_gsa_parambag->data.int_value;
                if(0 != group_type)
                {
                    is_group_enabled = true;
                    if (IS_SEASON_GROUP(group_type))
                    {
                        is_multi_level_group_enabled = true;
                    }
                }
                param_count--;
            }
            else if(GSA_PARAM_TYPE_EPG_INFO_MASK == temp_gsa_parambag->type )
            {
                epg_info = temp_gsa_parambag->data.aggr_data.pData;
            }
            else if(GSA_PARAM_TYPE_SERVICE_TYPE_MASK == temp_gsa_parambag->type )
            {
                service_filter_info = temp_gsa_parambag->data.aggr_data.pData;
            }
            temp_gsa_parambag++;
            temp_count--;
        }
    }

    /*
     * Reset the content instance flag if expand query if requested:
     * Becoz Group type also will be set now and to be used only for
     * expanding not for grouping in single level
     */
    /*
     * Group expansion shouldnt be considered in multi level group
     */
    if((true == is_content_group_id_set) && (false == is_multi_level_group_enabled))
    {
        /* Grouping is avoided now */
        DVR_PLUGIN_INFO(("content group id is set: so make instance as zero: group_type 0x%X", group_type));
        content_instance_flag = 0U;
        if(is_group_enabled)
        {
            is_group_enabled = false;
            is_group_expansion = true;
        }
    }

    DVR_PLUGIN_INFO(("GSA search source mask = %lu", sources));
    if(NULL != booking_info_list)
    {
        DVR_PLUGIN_Prv_GetBookingInfoParamBagCount(booking_info_list,
                                                    &dvr_infolist_pbag_count);
        param_count += (dvr_infolist_pbag_count - 1U);
    }
    else
    {
         param_count++;      /* for default "PCDB_PARAM_TYPE_EVENT_STATE" param bag for GSA*/
    }

    if( NULL != content_identifier_list )
    {
         DVR_PLUGIN_Prv_GetContentIdListParamBagCount(content_identifier_list,
                                                    &content_id_list_pbag_count);
         param_count += (content_id_list_pbag_count-1U);
    }
    if(NULL != content_classification_list)
    {
        DVR_PLUGIN_Prv_GetContentClassificationParamBagCount(
                                                content_classification_list,
                                                &content_classification_count);
        param_count += (content_classification_count - 1);
    }

    if(X_OK == DVR_PLUGIN_Prv_ParseGsaSearchConfig(search_config, pcdb_search_param, &(plain_str.pString)))
    {
        if(NULL != plain_str.pString)
        {
            plain_str.string_len = strlen((char*)plain_str.pString);
            if(string_fields  == (string_fields & (search_config->search_string_info.string_fields)))
            {
                param_count += OUTER_PARANTHESIS_PBAGCOUNT +
                                  1 +   /*for event name match param bag*/
                                  1 ;   /*for synopsis match param bag*/
                pcdb_string_field = ePCDB_SEARCH_TITLE_SYNOPSIS;
                DVR_PLUGIN_INFO(( "Event Name and Synopsis"));
            }
            else if(GSA_SEARCH_STRING_FIELD_RESULT_NAME == (GSA_SEARCH_STRING_FIELD_RESULT_NAME &
                                                   (search_config->search_string_info.string_fields)))
            {
                param_count ++;   /*for event name match param bag*/
                pcdb_string_field = ePCDB_SEARCH_TITLE;
                DVR_PLUGIN_INFO(( "Event Name Only"));
            }
            else
            {   /*this else case should means that it has a synosis search parama bag*/
                param_count ++;   /*for synopsis match param bag*/
                pcdb_string_field = ePCDB_SEARCH_SYNOPSIS;
                DVR_PLUGIN_INFO(( "Synopsis only"));
            }
            DVR_PLUGIN_INFO(("SEARCH_String is \"%s\", Pbag Count = %lu",
                              plain_str.pString,
                              param_count));
        }
    }

    if(((GSA_CONTENT_INSTANCE_TYPE_MASK_NON_GROUP | GSA_CONTENT_INSTANCE_TYPE_MASK_GROUP) == content_instance_flag)
    || (GSA_CONTENT_INSTANCE_TYPE_MASK_NON_GROUP == content_instance_flag)
    || (GSA_CONTENT_INSTANCE_TYPE_MASK_GROUP == content_instance_flag))
    {
        if(is_group_enabled)
        {
            param_count += 1; /* Pass  Group type  with "EQUAL_TO" oerator*/
        }
    }
    else
    {
        /* Do not set any */
    }

    if(0 < param_count)   /*pcdb param bag framing begins*/
    {
        pcdb_search_param->num_of_params = param_count;
        pcdb_search_param->pParam_bag = DVR_PLUGIN_Malloc(param_count*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
        DVR_PLUGIN_CHECK_ERROR((NULL != pcdb_search_param->pParam_bag), return_status, XSTATUS_PCDB_OUT_OF_MEMORY);
        param_bag_l = pcdb_search_param->pParam_bag;

        switch(pcdb_string_field)
        {
            case ePCDB_SEARCH_TITLE:
                DVR_PLUGIN_Prv_AddParamBag(param_bag_l, PCDB_PARAM_TYPE_EVENT_NAME,
                                       PCDB_PARAMETER_MATH_OPERATOR_CONTAINS,
                                       PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                       (XULONG)(&plain_str));
                last_param_bag = param_bag_l;
                param_bag_l++;
                param_count--;/*for event name match param bag*/
                break;
            case ePCDB_SEARCH_SYNOPSIS:
                DVR_PLUGIN_Prv_AddParamBag(param_bag_l, PCDB_PARAM_TYPE_EVENT_SYNOPSIS,
                                                       PCDB_PARAMETER_MATH_OPERATOR_CONTAINS,
                                                       PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                                       (XULONG)(&plain_str));
                last_param_bag  = param_bag_l;
                param_bag_l++;
                param_count--;   /*for synopsis match param bag*/;
                break;
            case ePCDB_SEARCH_TITLE_SYNOPSIS:
                DVR_PLUGIN_Prv_AddParamBag(param_bag_l, PCDB_PARAM_TYPE_OPEN_PARANTHESIS,
                                                       PCDB_PARAMETER_MATH_OPERATOR_NONE,
                                                       PCDB_PARAMETER_LOGIC_OPERATOR_NONE,0);
                param_bag_l++;
                DVR_PLUGIN_Prv_AddParamBag(param_bag_l, PCDB_PARAM_TYPE_EVENT_NAME,
                                                       PCDB_PARAMETER_MATH_OPERATOR_CONTAINS,
                                                       PCDB_PARAMETER_LOGIC_OPERATOR_OR,
                                                       (XULONG)(&plain_str));
                param_bag_l++;
                DVR_PLUGIN_Prv_AddParamBag(param_bag_l, PCDB_PARAM_TYPE_EVENT_SYNOPSIS,
                                                       PCDB_PARAMETER_MATH_OPERATOR_CONTAINS,
                                                       PCDB_PARAMETER_LOGIC_OPERATOR_NONE,
                                                       (XULONG)(&plain_str));
                param_bag_l++;
                DVR_PLUGIN_Prv_AddParamBag(param_bag_l, PCDB_PARAM_TYPE_CLOSE_PARANTHESIS,
                                                       PCDB_PARAMETER_MATH_OPERATOR_NONE,
                                                       PCDB_PARAMETER_LOGIC_OPERATOR_AND,0);
                last_param_bag  = param_bag_l;
                param_bag_l++;
                param_count -= OUTER_PARANTHESIS_PBAGCOUNT +
                                  1 +   /*for event name match param bag*/
                                  1 ;   /*for synopsis match param bag*/;
                break;
            default:
                break;
        }
        if((NULL != booking_info_list) && (0 != dvr_infolist_pbag_count))
        {
            if(XSTATUS_OK == DVR_PLUGIN_Prv_AddBookingInfoParamBag(
                                booking_info_list,dvr_infolist_pbag_count,
                                &param_bag_l))
            {
                param_count -= dvr_infolist_pbag_count;
            }
            last_param_bag = param_bag_l;
            param_bag_l++;  /*pcdb param bag*/
        }
        else
        {
            /* default "PCDB_PARAM_TYPE_EVENT_STATE" param bag for GSA*/

            temp_criteria_bits  = PCDB_SEARCH_PROP_STATE_RECORDED|
                                  PCDB_SEARCH_PROP_STATE_DOWNLOADED|
                                  PCDB_SEARCH_PROP_STATE_PARTIAL;
            DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                  PCDB_PARAM_TYPE_EVENT_STATE,
                                  PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                  PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                  temp_criteria_bits);
            param_count--;
            last_param_bag = param_bag_l;
            param_bag_l++;  /*pcdb param bag*/
        }

        if( NULL != epg_info)
        {
            if ((epg_info->epg_info_mask > 0) && (epg_info->negate == true))
            {
                DVR_PLUGIN_Prv_AddParamBag(param_bag_l, PCDB_PARAM_TYPE_EPG_INFO,
                                           PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO,
                                           PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                           epg_info->epg_info_mask);
            }
            else if((epg_info->epg_info_mask > 0) && (epg_info->negate == false))
            {
                DVR_PLUGIN_Prv_AddParamBag(param_bag_l, PCDB_PARAM_TYPE_EPG_INFO,
                                           PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                           PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                           epg_info->epg_info_mask);
            }
            last_param_bag = param_bag_l;

            param_bag_l++;   /*pcdb param bag*/
            param_count--;
        }

        if( NULL != service_filter_info)
        {

            if ((service_filter_info->service_type_mask > 0) && (service_filter_info->negate == true))
            {
				DVR_PLUGIN_Prv_AddParamBag(param_bag_l, PCDB_PARAM_TYPE_SERVICE_TYPE_MASK,
				                           PCDB_PARAMETER_MATH_OPERATOR_NOT_CONTAIN,
										   PCDB_PARAMETER_LOGIC_OPERATOR_AND,
										   service_filter_info->service_type_mask);
			}
			else if((service_filter_info->service_type_mask > 0) && (service_filter_info->negate == false))
            {
                DVR_PLUGIN_Prv_AddParamBag(param_bag_l, PCDB_PARAM_TYPE_SERVICE_TYPE_MASK,
                                           PCDB_PARAMETER_MATH_OPERATOR_CONTAINS,
                                           PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                           service_filter_info->service_type_mask);
            }
            last_param_bag = param_bag_l;
            param_bag_l++;   /*pcdb param bag*/
            param_count--;
        }
        if( NULL != content_identifier_list && (0 != content_id_list_pbag_count))
        {

            if(XSTATUS_OK == DVR_PLUGIN_Prv_AddContentIdListParamBag(
                                content_identifier_list,content_id_list_pbag_count,
                                &param_bag_l,is_group_enabled, group_type) )
            {
                param_count -= content_id_list_pbag_count;
                last_param_bag = param_bag_l;
                param_bag_l++;  /*pcdb param bag*/
                DVR_PLUGIN_INFO(("Content identifier list is added to param bag, count : %d, is grp enabled : %d ",content_id_list_pbag_count,is_group_enabled));
            }
        }
        if(NULL != content_classification_list)
        {
            if(XSTATUS_OK == DVR_PLUGIN_Prv_AddContentClassificationParamBag(
                                content_classification_list,content_classification_count,
                                &param_bag_l))
            {
                param_count -= content_classification_count;
                last_param_bag = param_bag_l;
                param_bag_l++;  /*pcdb param bag*/
            }
        }

        if(GSA_CONTENT_INSTANCE_TYPE_MASK_GROUP == content_instance_flag)
        {
            DVR_PLUGIN_INFO(("Going for Group By group_type %u is_group_enabled %u", group_type, is_group_enabled));
            if(is_group_enabled)
            {
                DVR_PLUGIN_Prv_AddParamBag(param_bag_l, PCDB_PARAM_TYPE_GROUP_TYPE,
                                           PCDB_PARAMETER_MATH_OPERATOR_CONTAINS,
                                           PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                           group_type);
                last_param_bag = param_bag_l;
                param_bag_l++;   /*pcdb param bag*/
                param_count--;
            }
            else
            {
                /* Do not set any */
            }
        }
        else if(GSA_CONTENT_INSTANCE_TYPE_MASK_NON_GROUP == content_instance_flag)
        {
            DVR_PLUGIN_INFO(("Going for Non Group By group_type %u is_group_enabled %u", group_type, is_group_enabled));
            /*
            we need the group type for fetching only the NON-group type also
            because for knowing if an item is part of the group,
            PCDB needs to know what is meant by group;*/
            if(is_group_enabled) {
                DVR_PLUGIN_Prv_AddParamBag(param_bag_l, PCDB_PARAM_TYPE_GROUP_TYPE,
                                   PCDB_PARAMETER_MATH_OPERATOR_NOT_CONTAIN,
                                   PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                   group_type);
                last_param_bag = param_bag_l;
                param_bag_l++;   /*pcdb param bag*/
                param_count--;
            }

            else
            {
                /* Do not set any */
            }
        }
        else if((GSA_CONTENT_INSTANCE_TYPE_MASK_NON_GROUP | GSA_CONTENT_INSTANCE_TYPE_MASK_GROUP) == content_instance_flag)
        {
            DVR_PLUGIN_INFO(("Going for Group/NonGroup By group_type %u is_group_enabled %u", group_type, is_group_enabled));
              if(is_group_enabled)
                {
                    DVR_PLUGIN_Prv_AddParamBag(param_bag_l, PCDB_PARAM_TYPE_GROUP_TYPE,
                                                   PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                                   PCDB_PARAMETER_LOGIC_OPERATOR_NONE,
                                                   group_type);
                    last_param_bag = param_bag_l;
        			param_bag_l++;   /*pcdb param bag*/
                    param_count--;
                }
                else
                {
                    /* Do not set any */
                }
        }
        else
        {
            DVR_PLUGIN_INFO(("Not Going for Any group_type %u is_group_enabled %u", group_type, is_group_enabled));
            /* Do not set any */
        }

        while((NULL != param_bag) && (0U != param_count))
        {
            if(GSA_PARAM_TYPE_CRITERIA_FLAG == param_bag->type)
            {
                if((GSA_SEARCH_CRITERIA_FLAG_SD_EVENT |
                    GSA_SEARCH_CRITERIA_FLAG_HD_EVENT |
                    GSA_SEARCH_CRITERIA_FLAG_3D_EVENT |
                    GSA_SEARCH_CRITERIA_FLAG_UHD_4K_EVENT )&
                                param_bag->data.int_value)
                {
                    /*STREAM_DEFINITION_FLAGS filter to be added*/
                    temp_criteria_bits = 0U;
                    temp_criteria_bits =
                       (((param_bag->data.int_value & GSA_SEARCH_CRITERIA_FLAG_SD_EVENT)?
                        PCDB_SEARCH_PROP_FLAG_SD_EVENT : 0U) |
                       ((param_bag->data.int_value & GSA_SEARCH_CRITERIA_FLAG_HD_EVENT)?
                        PCDB_SEARCH_PROP_FLAG_HD_EVENT : 0U) |
                       ((param_bag->data.int_value & GSA_SEARCH_CRITERIA_FLAG_3D_EVENT)?
                        PCDB_SEARCH_PROP_FLAG_3D_EVENT : 0U) |
                        ((param_bag->data.int_value & GSA_SEARCH_CRITERIA_FLAG_UHD_4K_EVENT)?
                        PCDB_SEARCH_PROP_FLAG_UHD_4K_EVENT : 0U));
                    DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                                PCDB_PARAM_TYPE_STREAM_DEFINITION,
                                                PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                                PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                                temp_criteria_bits);

                    last_param_bag = param_bag_l;
                    param_bag_l++;  /*pcdb param bag*/
                    param_count--;
                    bit_param_bags_count--;
                }
                if( (GSA_SEARCH_CRITERIA_FLAG_PUSH |GSA_SEARCH_CRITERIA_FLAG_PDL|
                    GSA_SEARCH_CRITERIA_FLAG_RECORDED | GSA_SEARCH_CRITERIA_FLAG_SERIES_EVENT) & param_bag->data.int_value)
                {
                    /*EVENT_TYPE_FLAGS filter to be added*/
                    temp_criteria_bits = 0;
                    temp_criteria_bits =
                        (((param_bag->data.int_value & GSA_SEARCH_CRITERIA_FLAG_PUSH)?
                          PCDB_SEARCH_PROP_FLAG_PUSH : 0U) |
                         ((param_bag->data.int_value & GSA_SEARCH_CRITERIA_FLAG_PDL)?
                          PCDB_SEARCH_PROP_FLAG_PDL : 0U) |
                         ((param_bag->data.int_value & GSA_SEARCH_CRITERIA_FLAG_RECORDED)?
                          PCDB_SEARCH_PROP_FLAG_MAN_RECORD | PCDB_SEARCH_PROP_FLAG_EPG_RECORD: 0U)|
                         ((param_bag->data.int_value & GSA_SEARCH_CRITERIA_FLAG_SERIES_EVENT)?
                          PCDB_SEARCH_PROP_FLAG_SER_RECORD : 0U));

                    DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                                PCDB_PARAM_TYPE_EVENT_TYPE,
                                                PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                                PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                                temp_criteria_bits);
                    last_param_bag = param_bag_l;
                    param_bag_l++;  /*pcdb param bag*/
                    param_count--;
                    bit_param_bags_count--;
                }
                DVR_PLUGIN_CHECK_ERROR((0U == (XULONG)bit_param_bags_count), return_status, XSTATUS_PLUGIN_ERROR);
            }
            else
            {
                if(X_OK == DVR_PLUGIN_Prv_ConvertParamBagType(param_bag, &pcdb_param_type, &pcdb_operation))
                {
                    DVR_PLUGIN_Prv_AddParamBag(param_bag_l, pcdb_param_type, pcdb_operation,
                                            PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                            (XULONG)(param_bag->data.int_value));
                    last_param_bag  = param_bag_l;
                    param_bag_l++;    /*pcdb param bag*/
                    param_count--;   /*loop count*/
                }
                else if(param_bag->type == GSA_PARAM_TYPE_CONTENT_GROUP_ID)
                {
                    DVR_PLUGIN_INFO(("Content Id Set, is_group_enabled %u", is_group_enabled));
                    if(is_group_expansion)
                    {
                        DVR_PLUGIN_INFO(("Content Id Set,< group_type %u> <signup_id %u> <series_id %u><grp Id %u>",
                                        group_type, signup_id, series_id, group_id));
                        if((CU_CONTENT_SOURCE_CMDC == source) && (CU_CONTENT_TYPE_GROUP == type))
                        {
                            group_id_plain_str.pString = group_id_str;
                            group_id_plain_str.string_len = strlen(group_id_str);
                            DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                                        PCDB_PARAM_TYPE_GROUP_SET_ID_STR,
                                                        PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                                        PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                                        (XULONG)(&group_id_plain_str));
                                last_param_bag  = param_bag_l;
                                param_bag_l++;    /*pcdb param bag*/
                                param_count--;   /*loop count*/
                        }
                        else
                        {
                            if(IS_SIGNUP(group_type) && (signup_id != 0))
                            {
                                DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                                        PCDB_PARAM_TYPE_SIGNUP_ID,
                                                        PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                                        PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                                        signup_id);
                                last_param_bag  = param_bag_l;
                                param_bag_l++;    /*pcdb param bag*/
                                param_count--;   /*loop count*/
                            }
                            else if(IS_SERIES(group_type) && (series_id != 0))
                            {
                                DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                                    PCDB_PARAM_TYPE_SERIES_ID,
                                                    PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                                    PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                                    series_id);
                                last_param_bag  = param_bag_l;
                                param_bag_l++;    /*pcdb param bag*/
                                param_count--;   /*loop count*/
                            }
                            /* This condition is for VOD Series events:
                                we will not be having series_id for VOD events so we are checking for group_id*/
                            else if ((IS_SERIES(group_type) && (group_id != 0)) ||
                                (IS_SHOW(group_type) && (group_id != 0)) ||
                                (IS_SERIES_NAME(group_type) && (group_id != 0)) ||
                                (IS_PRESENTATION(group_type) && (group_id != 0)))
                            { /*IS_SHOW would have a hack to have only "SHOW" group type*/
                                                    DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                                    PCDB_PARAM_TYPE_GROUP_SET_ID,
                                                    PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                                    PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                                    group_id);
                                last_param_bag  = param_bag_l;
                                param_bag_l++;    /*pcdb param bag*/
                                param_count--;   /*loop count*/
                             }
                         }
                    }
                    else
                    {
                        DVR_PLUGIN_INFO(("Content Id Not Set, group_type %u signup_id %u series_id %u", group_type, signup_id, series_id));
                        if(signup_id != 0)
                        {
                            DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                                    PCDB_PARAM_TYPE_SIGNUP_ID,
                                                    PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                                    PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                                    signup_id);
                            last_param_bag  = param_bag_l;
                            param_bag_l++;    /*pcdb param bag*/
                            param_count--;   /*loop count*/
                        }
                        else if(series_id != 0)
                        {
                            DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                                PCDB_PARAM_TYPE_SERIES_ID,
                                                PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                                PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                                series_id);
                            last_param_bag  = param_bag_l;
                            param_bag_l++;    /*pcdb param bag*/
                            param_count--;   /*loop count*/
                        }
                        else if(group_id != 0) /* VOD content need to filtered for non-grouping and multi level collapsing */

                        {
                            DVR_PLUGIN_INFO(("Content Id Not Set, group_type %u signup_id %u series_id %u", group_type, signup_id, series_id));
                            DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                                PCDB_PARAM_TYPE_GROUP_SET_ID,
                                                PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                                PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                                group_id);
                            last_param_bag  = param_bag_l;
                            param_bag_l++;    /*pcdb param bag*/
                            param_count--;   /*loop count*/
                        }
                      }
                }
                /*TODO: Sudhank. when hard coding is removed for Global search,
                        move the below 2 param bags ahandling here*/
                else if((GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST == param_bag->type) ||
                    (GSA_PARAM_TYPE_CONTENT_CLASSIFICATION_TYPE_LIST == param_bag->type) ||
                    (GSA_PARAM_TYPE_CONTENT_IDENTIFIER_LIST== param_bag->type ) ) {
                    /*Do nothing*/
                }
                else /* an invalid param from GSA*/
                {
                    /*GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST if present
                    in the main param bg list, can be  handled here*/
                    pcdb_search_param->num_of_params--;/* reduce the number of param bags*/
                    param_count--;   /*loop count*/
                }
            }
            param_bag++;  /*GSA Param Bag*/
        }
        if(NULL != last_param_bag)
        {
            last_param_bag->lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
        }
    }

    XDEBUG_EXIT_POINT;
    if(plain_str.pString != NULL)
    {
        DVR_PLUGIN_Free(plain_str.pString);
    }

    DVR_PLUGIN_EXIT(return_status);
    return return_status;
}


/**
 * Function Name : DVR_PLUGIN_Util_CreateAutoCompParambag
 * @brief        : This internal function parses the GSA Autocomplete configuration structure.
 *                 pcdb_search_param should be filled with NULL, in case of validating the string
 *
 **/
PUBFUNC XSTATUS DVR_PLUGIN_Util_CreateAutoCompParambag(
                            GSA_AUTOCOMPLETE_CONFIGURATIONS *auto_comp_config,
                            GSA_PARAMETER_BAG_PARAMETER     *param_bag,
                            XULONG                          param_count,
                            GSA_STRING_DATA                 *auto_comp_string_info,
                            PCDB_SEARCH_PARAM               *pcdb_search_param)
{
    XSTATUS                         pcdb_status = X_OK;
    XSTATUS                         pcdb_return_status = X_ERROR;
    XULONG                          itr =0;
    XULONG                          itr1 = 0;
    XULONG                          temp_criteria_bits = 0;
    XULONG                          temp_count = param_count;
    XULONG                          dvr_infolist_pbag_count = 0;
    XULONG                          content_classification_count = 0;
    PCDB_PARAM_TYPE                 pcdb_param_type = PCDB_PARAM_TYPE_UNDEF;
    PCDB_PARAMETER_MATH_OPERATOR    pcdb_operation = PCDB_PARAMETER_MATH_OPERATOR_UNDEF;
    XUCHAR*                         auto_comp_string = NULL;
    PCDB_STRING_LANGUAGE            result_string_lang;
    PCDB_STRING_ENCODING            result_string_encoding;
    PCDB_PARAMETER_BAG_PARAMETER    *auto_param_bag;
    GSA_PARAMETER_BAG_PARAMETER*    temp_gsa_parambag = param_bag;
    GSA_PARAMETER_BAG_PARAMETER*    temp_parental_parambag = NULL;
    GSA_DVR_BOOKING_INFO_LIST       *booking_info_list = NULL;
    GSA_CONTENT_CLASSIFICATION_TYPE_LIST*   content_classification_list = NULL;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_Util_CreateAutoCompParambag");
    DVR_PLUGIN_CHECK_ERROR((NULL != auto_comp_config), pcdb_return_status, X_ERROR);

    /* only expect systetm string*/
    DVR_PLUGIN_CHECK_ERROR((GSA_STRING_TYPE_SYSTEM_STRING == auto_comp_string_info->string_type),
                                                                    pcdb_return_status, X_ERROR);
    /*get the string from the system string and destroy the system string*/
    /*Get the langauage and Ecoding*/
    pcdb_status= DVR_PLUGIN_UtilsGetSystemString(auto_comp_string_info->string.system_string,
                                &result_string_encoding,
                                &result_string_lang,
                                PCDB_MAX_SEARCH_STRING_LENGTH,
                                &auto_comp_string );
    DVR_PLUGIN_CHECK_EXPRESSION(X_OK == pcdb_status);

    pcdb_search_param->num_of_params = 2U;
    pcdb_search_param->partial_threshold = 0U;
    pcdb_search_param->time_out_limit = auto_comp_config->time_out_limit;
    pcdb_search_param->max_results_req = auto_comp_config->max_results;
    pcdb_search_param->resultEncoding = result_string_encoding;
    pcdb_search_param->resultLang = result_string_lang;
    pcdb_search_param->is_unique_title = XTRUE;
    pcdb_search_param->is_RelSoreCalcEn = XTRUE;
    memset(&(pcdb_search_param->sort_criteria), 0, sizeof(PCDB_SORT_CRITERIA_LIST));

    if(GSA_AUTOCOMPLTE_SEARCH_TYPE_COMPLETE == auto_comp_config->search_type)
    {
        pcdb_search_param->sort_criteria.num_sort_criterion =
            auto_comp_config->sort_criteria.num_sort_criterion;
        for(itr = 0; itr < auto_comp_config->sort_criteria.num_sort_criterion; itr++)
        {

            switch(auto_comp_config->sort_criteria.criteria[itr].field_type)
            {
                case GSA_RESULT_SORT_FIELD_RESULT_NAME:    /*!< @brief Sort on Result Name. */
                    pcdb_search_param->sort_criteria.criteria[itr1].field_type =
                                            PCDB_RESULT_SORT_FIELD_RESULT_NAME;
                    pcdb_search_param->sort_criteria.criteria[itr1].order_type =
                                    auto_comp_config->sort_criteria.criteria[itr].order_type;
                    itr1++;
                    break;
                case GSA_RESULT_SORT_FIELD_START_TIME:    /*!< @brief Sort on Start Time of result. */
                    pcdb_search_param->sort_criteria.criteria[itr1].field_type =
                                                PCDB_RESULT_SORT_FIELD_START_TIME;
                    pcdb_search_param->sort_criteria.criteria[itr1].order_type =
                                    auto_comp_config->sort_criteria.criteria[itr].order_type;
                    itr1++;
                    break;
                case GSA_RESULT_SORT_FIELD_RELEVANCY:     /*!< @brief Sort based on Relevancy. */
                    pcdb_search_param->sort_criteria.criteria[itr1].field_type =
                                                PCDB_RESULT_SORT_FIELD_RELEVANCY;
                    pcdb_search_param->sort_criteria.criteria[itr1].order_type =
                                    auto_comp_config->sort_criteria.criteria[itr].order_type;
                    itr1++;
                    break;
                default:
                    break;
            }
        }
    }

    while ((0 != temp_count) && (NULL != temp_gsa_parambag))
    {
        /* Get the count of DVR booking info passed */
        if ((GSA_PARAM_TYPE_DVR_BOOKING_INFO_LIST == temp_gsa_parambag->type) &&
            (NULL != temp_gsa_parambag->data.aggr_data.pData))
        {
            booking_info_list = temp_gsa_parambag->data.aggr_data.pData;
            DVR_PLUGIN_Prv_GetBookingInfoParamBagCount(booking_info_list,
                                                    &dvr_infolist_pbag_count);

            pcdb_search_param->num_of_params += dvr_infolist_pbag_count;
        }
        else if (GSA_PARAM_TYPE_PARENTAL_RATING_MAX == temp_gsa_parambag->type)
        {
            temp_parental_parambag = temp_gsa_parambag;
            pcdb_search_param->num_of_params ++;
        }
        else if(GSA_PARAM_TYPE_CONTENT_CLASSIFICATION_TYPE_LIST== temp_gsa_parambag->type)
        {
            content_classification_list = temp_gsa_parambag->data.aggr_data.pData;
            if(NULL != content_classification_list)
            {
                DVR_PLUGIN_Prv_GetContentClassificationParamBagCount(
                                                        content_classification_list,
                                                        &content_classification_count);
                pcdb_search_param->num_of_params += content_classification_count;
            }
        }
        else if(GSA_PARAM_TYPE_CRITERIA_FLAG== temp_gsa_parambag->type)
        {
            if((GSA_SEARCH_CRITERIA_FLAG_SD_EVENT |
                    GSA_SEARCH_CRITERIA_FLAG_HD_EVENT |
                    GSA_SEARCH_CRITERIA_FLAG_3D_EVENT |
                    GSA_SEARCH_CRITERIA_FLAG_UHD_4K_EVENT )
                                & temp_gsa_parambag->data.int_value)
                {
                    /*STREAM_DEFINITION_FLAGS filter to be added*/
                    pcdb_search_param->num_of_params ++;
                }
        }
        temp_count--;
        temp_gsa_parambag++;
    }

    if (NULL == booking_info_list)
    {
        pcdb_search_param->num_of_params++; /* for default "PCDB_PARAM_TYPE_EVENT_STATE" param bag for GSA*/
    }

    /* 2 param bags : PCDB_PARAM_TYPE_EVENT_NAME and PCDB_PARAM_TYPE_EVENT_STATE */
    pcdb_search_param->pParam_bag = (PCDB_PARAMETER_BAG_PARAMETER*)DVR_PLUGIN_Malloc(pcdb_search_param->num_of_params * sizeof(PCDB_PARAMETER_BAG_PARAMETER));
    auto_param_bag = pcdb_search_param->pParam_bag;
    auto_param_bag->data.string_data.string.plain_string.pString = auto_comp_string;
    if(auto_comp_string != NULL)
    {
        auto_param_bag->data.string_data.string.plain_string.string_len =
                                                    strlen((char*)auto_comp_string)+1;
    }

    auto_param_bag->type = PCDB_PARAM_TYPE_EVENT_NAME;
    auto_param_bag->mOperator = PCDB_PARAMETER_MATH_OPERATOR_CONTAINS;
    auto_param_bag->lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_AND;
    auto_param_bag->data.string_data.string_type = PCDB_STRING_TYPE_PLAIN_STRING;

    auto_param_bag++;

    DVR_PLUGIN_Prv_AddParamBag(auto_param_bag,
                                PCDB_PARAM_TYPE_EVENT_TYPE,
                                PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO,
                                PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                PCDB_SEARCH_PROP_FLAG_PUSH);

    auto_param_bag++;

    /* Append the DVR booking info into the param bag */
    if ((NULL != booking_info_list) && (0 != dvr_infolist_pbag_count))
    {
        DVR_PLUGIN_Prv_AddBookingInfoParamBag(booking_info_list,
                        dvr_infolist_pbag_count, &auto_param_bag);
    }
    else /* default "PCDB_PARAM_TYPE_EVENT_STATE" param bag for GSA */
    {
        temp_criteria_bits  = PCDB_SEARCH_PROP_STATE_RECORDED|
                              PCDB_SEARCH_PROP_STATE_DOWNLOADED|
                              PCDB_SEARCH_PROP_STATE_PARTIAL;
        DVR_PLUGIN_Prv_AddParamBag(auto_param_bag,
                              PCDB_PARAM_TYPE_EVENT_STATE,
                              PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                              PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                              temp_criteria_bits);
    }
    if ((NULL != temp_parental_parambag) &&
        (X_OK == DVR_PLUGIN_Prv_ConvertParamBagType(temp_parental_parambag, &pcdb_param_type, &pcdb_operation)))
    {
        auto_param_bag++;
        DVR_PLUGIN_Prv_AddParamBag(auto_param_bag, pcdb_param_type, pcdb_operation,
                                PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                (XULONG)(param_bag->data.int_value));
    }
    if(GSA_PARAM_TYPE_CRITERIA_FLAG == param_bag->type)
    {
        if((GSA_SEARCH_CRITERIA_FLAG_SD_EVENT |
            GSA_SEARCH_CRITERIA_FLAG_HD_EVENT |
            GSA_SEARCH_CRITERIA_FLAG_3D_EVENT |
            GSA_SEARCH_CRITERIA_FLAG_UHD_4K_EVENT )&
                        param_bag->data.int_value)
        {
            /*STREAM_DEFINITION_FLAGS filter to be added*/
            temp_criteria_bits = 0U;
            temp_criteria_bits =
               (((param_bag->data.int_value & GSA_SEARCH_CRITERIA_FLAG_SD_EVENT)?
                PCDB_SEARCH_PROP_FLAG_SD_EVENT : 0U) |
               ((param_bag->data.int_value & GSA_SEARCH_CRITERIA_FLAG_HD_EVENT)?
                PCDB_SEARCH_PROP_FLAG_HD_EVENT : 0U) |
               ((param_bag->data.int_value & GSA_SEARCH_CRITERIA_FLAG_3D_EVENT)?
                PCDB_SEARCH_PROP_FLAG_3D_EVENT : 0U) |
                ((param_bag->data.int_value & GSA_SEARCH_CRITERIA_FLAG_UHD_4K_EVENT)?
                PCDB_SEARCH_PROP_FLAG_UHD_4K_EVENT : 0U));
            auto_param_bag++;
            DVR_PLUGIN_Prv_AddParamBag(auto_param_bag,
                                        PCDB_PARAM_TYPE_STREAM_DEFINITION,
                                        PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                        PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                        temp_criteria_bits);
        }
    }
    if(NULL != content_classification_list)
    {
        auto_param_bag++;  /*pcdb param bag*/
        DVR_PLUGIN_Prv_AddContentClassificationParamBag(
                content_classification_list,content_classification_count,
                &auto_param_bag);
    }
    auto_param_bag->lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;

    pcdb_return_status = X_OK;

    XDEBUG_EXIT_POINT;

    DVR_PLUGIN_EXIT(pcdb_return_status);
    return pcdb_return_status;
}


PUBFUNC XSTATUS DVR_PLUGIN_Util_ValidateStringField(GSA_SEARCH_CONFIGURATIONS*  search_config)
{
    XSTATUS            pcdb_status = X_OK;
    XUCHAR*            search_string = NULL;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_Util_ValidateStringField");

    if(NULL != search_config)
    {
        pcdb_status = DVR_PLUGIN_Prv_ParseGsaSearchConfig(search_config, NULL, &search_string);
        DVR_PLUGIN_CHECK_EXPRESSION(X_OK == pcdb_status);
     }

    XDEBUG_EXIT_POINT;

    DVR_PLUGIN_EXIT(pcdb_status);
    return pcdb_status;
}

PUBFUNC XSTATUS DVR_PLUGIN_Util_Retrieve_Results(PCDB_SESSION_HANDLE      search_handle,
                                                  XULONG                   retrieval_index,
                                                  XULONG                   *num_of_elements,
                                                  GSA_RESULT_SYSTEM_DLIST* result_list,
                                                  PCDB_GSA_SESSION_TYPE    session_type,
                                                  void*                    ctx_data)
{
    XSTATUS             pcdb_status = X_OK;
    PCDB_CALLBACK_TYPE  cb_type = PCDB_CALLBACK_TYPE_PCDB_CONTEX;
    XPROGRAM_ID*        program_ids = NULL;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_Util_Retrieve_Results");

#ifdef ENABLE_GSA_DVRPLUGIN_MEMORY_STATS
    Print_Memory(__FUNCTION__, __LINE__);
#endif
    program_ids = (XPROGRAM_ID*)DVR_PLUGIN_Malloc((*num_of_elements) * sizeof(XPROGRAM_ID));
    DVR_PLUGIN_CHECK_ERROR((NULL != program_ids), pcdb_status, XSTATUS_PCDB_OUT_OF_MEMORY);

    if(GSA_SESSION_TYPE_SEARCH == session_type)
    {
        cb_type = PCDB_CALLBACK_TYPE_CLIENT_CONTEX;
    }
    pcdb_status = PCDB_GetResultProgramIds(search_handle,
                    retrieval_index, num_of_elements, program_ids, cb_type);
    DVR_PLUGIN_CHECK_ERROR((X_OK == pcdb_status), pcdb_status, XSTATUS_PCDB_OUT_OF_MEMORY);

    if(0 != *num_of_elements)
    {
        pcdb_status = DVR_PLUGIN_ResultListCreate(result_list);
        DVR_PLUGIN_CHECK_ERROR((pcdb_status == X_OK), pcdb_status, XSTATUS_PCDB_OUT_OF_MEMORY);

        pcdb_status = DVR_PLUGIN_Util_Get_Results(search_handle, program_ids, num_of_elements,
                                            *result_list, session_type, ctx_data);
        DVR_PLUGIN_CHECK_ERROR((pcdb_status == X_OK), pcdb_status, X_ERROR);
        pcdb_status = X_OK;
    }

    XDEBUG_EXIT_POINT;
    if(NULL != program_ids)
    {
        DVR_PLUGIN_Free(program_ids);
    }

#ifdef ENABLE_GSA_DVRPLUGIN_MEMORY_STATS
    Print_Memory(__FUNCTION__, __LINE__);
#endif
    DVR_PLUGIN_EXIT(pcdb_status);
    return pcdb_status;
}

PUBFUNC XSTATUS DVR_PLUGIN_Util_Get_Results(PCDB_SESSION_HANDLE       search_handle,
                                             XPROGRAM_ID*             program_ids,
                                             XULONG*                  num_of_elements,
                                             GSA_RESULT_SYSTEM_DLIST  result_list,
                                             PCDB_GSA_SESSION_TYPE    session_type,
                                             void*                    ctx_data)
{
    void*           gsa_result_element = NULL;
    XSTATUS         pcdb_status = X_ERROR;
    XULONG          num_elements = *num_of_elements;
    XULONG          ret_num_of_elements = 0;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_Util_Get_Results");

    DVR_PLUGIN_INFO(("Requesting %u results", num_elements));

    while(num_elements > 0)
    {
        if(NULL == gsa_result_element)
        {
            if(GSA_SESSION_TYPE_SEARCH == session_type)
            {
                pcdb_status = DVR_PLUGIN_Prv_RetrieveSearchResultInfo(search_handle,
                                                    (GSA_RESULT_ELEM**)(&gsa_result_element),
                                                    *program_ids);
                program_ids++;
            }
            else if(GSA_SESSION_TYPE_AUTOCOMP == session_type)
            {
                pcdb_status = DVR_PLUGIN_Prv_RetrieveAutoCompResultInfo(search_handle,
                                     (GSA_AUTOCOMPLETE_RESULT_ELEMENT**)(&gsa_result_element),
                                     *program_ids, (GSA_AUTOCOMPLETE_CTX_DATA*)ctx_data);
                program_ids++;
            }
        }
        if(X_OK == pcdb_status)
        {
            ret_num_of_elements++;
            pcdb_status = DVR_PLUGIN_ResultListAppendNode((void*)gsa_result_element, result_list);
            DVR_PLUGIN_CHECK_ERROR((pcdb_status == X_OK), pcdb_status, XSTATUS_LIST_FULL);
        }
        num_elements--;
        gsa_result_element = NULL;
    }

    DVR_PLUGIN_INFO(("Returning %u results", ret_num_of_elements));
    XDEBUG_EXIT_POINT;
    if(NULL != gsa_result_element)
    {
        if(GSA_SESSION_TYPE_SEARCH == session_type)
        {
            GSA_API_DestroyResultElement((void*)gsa_result_element, GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);
        }
        else if(GSA_SESSION_TYPE_AUTOCOMP == session_type)
        {
            GSA_API_DestroyResultElement((void*)gsa_result_element, GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);
        }
    }

    if(ret_num_of_elements > 0)
    {
        *num_of_elements = ret_num_of_elements;
        pcdb_status = XSTATUS_OK;
    }

    DVR_PLUGIN_EXIT(pcdb_status);
    return pcdb_status;
}


/*********************************************************************************/
/*Private Functions*/
/*********************************************************************************/

PRVFUNC XSTATUS DVR_PLUGIN_Prv_AddParamBag(PCDB_PARAMETER_BAG_PARAMETER* param_bag_l,
                                            PCDB_PARAM_TYPE param_type,
                                            PCDB_PARAMETER_MATH_OPERATOR  math_operator,
                                            PCDB_PARAMETER_LOGIC_OPERATOR logical_operator,
                                            XULONG param_value)
{
    XSTATUS             return_status = X_OK;
    PCDB_PLAIN_STRING*  plain_str = NULL;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_Prv_AddParamBag");

    DVR_PLUGIN_INFO(("Param bag type %u, val(%lu)", param_type, param_value));
    switch(param_type)
    {
        case PCDB_PARAM_TYPE_EVENT_NAME:
        case PCDB_PARAM_TYPE_EVENT_SYNOPSIS:
        case PCDB_PARAM_TYPE_LOCATOR_EVENT:
        case PCDB_PARAM_TYPE_DVB_SERIES_LOCATOR:
        case PCDB_PARAM_TYPE_GROUP_SET_ID_STR:
            param_bag_l->type = param_type;
            param_bag_l->lOperator = logical_operator;
            param_bag_l->mOperator = math_operator;
            param_bag_l->data.string_data.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
            plain_str  = (PCDB_PLAIN_STRING*)param_value;
            if((NULL != plain_str->pString) &&  (0 != plain_str->string_len))
            {
                param_bag_l->data.string_data.string.plain_string.pString =
                        (XUCHAR*)DVR_PLUGIN_Malloc((plain_str->string_len + 1) * sizeof(XUCHAR));
                memcpy(param_bag_l->data.string_data.string.plain_string.pString,
                                            plain_str->pString, plain_str->string_len + 1);
                param_bag_l->data.string_data.string.plain_string.string_len = plain_str->string_len;
                param_bag_l->data.string_data.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
            }
            break;
        case PCDB_PARAM_TYPE_GENRE:
        case PCDB_PARAM_TYPE_SUB_GENRE:
        case PCDB_PARAM_TYPE_START_TIME:
        case PCDB_PARAM_TYPE_PARENTAL_RATING:
        case PCDB_PARAM_TYPE_STREAM_DEFINITION:
/*lint -e408 */
        case PCDB_PARAM_TYPE_EVENT_TYPE:
        case PCDB_PARAM_TYPE_EVENT_STATE:
/*lint +e408 */
        case PCDB_PARAM_TYPE_GROUP_TYPE:
        case PCDB_PARAM_TYPE_RECORD_STATUS:
        case PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS:
        case PCDB_PARAM_TYPE_REMINDER_STATUS:
        case PCDB_PARAM_TYPE_CONTENT_STATUS:
        case PCDB_PARAM_TYPE_BOOKING_TYPE:
        case PCDB_PARAM_TYPE_BASE_BOOKING_TYPE:
        case PCDB_PARAM_TYPE_BOOKING_SOURCE:
        case PCDB_PARAM_TYPE_LOGICAL_CHANNEL:
        case PCDB_PARAM_TYPE_PDL_CONTENT_TYPE:
        case PCDB_PARAM_TYPE_SIGNUP_ID:
        case PCDB_PARAM_TYPE_SERIES_ID:
        case PCDB_PARAM_TYPE_GROUP_SET_ID:
        case PCDB_PARAM_TYPE_STRATEGY_SERIES:
        case PCDB_PARAM_TYPE_IS_PLAYBACK_RECOMMENDED:
        case PCDB_PARAM_TYPE_PROGRAM_ID:
        case PCDB_PARAM_TYPE_IS_BTO:
        case PCDB_PARAM_TYPE_EPG_INFO:
        case PCDB_PARAM_TYPE_SERVICE_TYPE_MASK:
        case PCDB_PARAM_TYPE_SEASON_NUMBER:
            param_bag_l->type = param_type;
            param_bag_l->lOperator = logical_operator;
            param_bag_l->mOperator = math_operator;
            param_bag_l->data.int_value = param_value;
            break;
        case PCDB_PARAM_TYPE_KEEP:
            param_bag_l->type = param_type;
            param_bag_l->lOperator = logical_operator;
            param_bag_l->mOperator = math_operator;
            param_bag_l->data.int_value = PCDB_SEARCH_PROP_FLAG_IS_KEEP;
            break;
        case PCDB_PARAM_TYPE_IS_VIEWED:
            param_bag_l->type = param_type;
            param_bag_l->lOperator = logical_operator;
            param_bag_l->mOperator = math_operator;
            param_bag_l->data.int_value = PCDB_SEARCH_PROP_FLAG_IS_VIEWED;
            break;
        case PCDB_PARAM_TYPE_OPEN_PARANTHESIS:
        case PCDB_PARAM_TYPE_CLOSE_PARANTHESIS:
            param_bag_l->type = param_type;
            param_bag_l->lOperator = logical_operator;
            param_bag_l->mOperator = math_operator;
            param_bag_l->data.int_value = 0;
            break;
        case PCDB_PARAM_TYPE_IS_CIRC_NAV_ENABLED:
            param_bag_l->type = param_type;
            param_bag_l->lOperator = logical_operator;
            param_bag_l->mOperator = math_operator;
            param_bag_l->data.int_value = ((param_value == GSA_CAROUSEL_MODE_ON)? XTRUE: XFALSE);
            break;
        case PCDB_PARAM_TYPE_IS_ARCHIVED_CONTENT:
            param_bag_l->type = param_type;
            param_bag_l->lOperator = logical_operator;
            param_bag_l->mOperator = math_operator;
            param_bag_l->data.int_value = ((XTRUE == param_value) ? PCDB_ARCHIVE_STATE_SAVED : PCDB_ARCHIVE_STATE_UNDEF);
            break;
        default:
            DVR_PLUGIN_INFO(("Unrecognised param type : %u",param_type));
            return_status = X_ERROR;
            break;
    }

    DVR_PLUGIN_EXIT(return_status);
    return return_status;
}

PRVFUNC XSTATUS DVR_PLUGIN_Prv_ConvertParamBagType(GSA_PARAMETER_BAG_PARAMETER* gsa_parameter,
                                                    PCDB_PARAM_TYPE *pcdb_param_type,
                                                    PCDB_PARAMETER_MATH_OPERATOR *pcdb_operation)
{
    XSTATUS return_status = X_OK;
    DVR_PLUGIN_ENTER("DVR_PLUGIN_Prv_ConvertParamBagType");

    switch(gsa_parameter->operator)
    {
        case GSA_PARAMETER_OPERATOR_EQUALS_TO:
            *pcdb_operation = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
            break;
        case GSA_PARAMETER_OPERATOR_GREATER_THAN:
            *pcdb_operation = PCDB_PARAMETER_MATH_OPERATOR_GREATER_THAN;
            break;
        case GSA_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUALS_TO:
            *pcdb_operation = PCDB_PARAMETER_MATH_OPERATOR_GREATER_THAN_OR_EQUALS_TO;
            break;
        case GSA_PARAMETER_OPERATOR_LESS_THAN:
            *pcdb_operation = PCDB_PARAMETER_MATH_OPERATOR_LESS_THAN;
            break;
        case GSA_PARAMETER_OPERATOR_LESS_THAN_OR_EQUALS_TO:
            *pcdb_operation = PCDB_PARAMETER_MATH_OPERATOR_LESS_THAN_OR_EQUALS_TO;
            break;
        default:
            *pcdb_operation = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
            break;
    }
    switch(gsa_parameter->type)
    {
        case GSA_PARAM_TYPE_GENRE:
            *pcdb_param_type = PCDB_PARAM_TYPE_GENRE;
            if(PCDB_MAX_NIBBLE_VAL < gsa_parameter->data.int_value)
            {
                return_status = X_ERROR;
            }
            break;
        case GSA_PARAM_TYPE_SUB_GENRE:
            *pcdb_param_type = PCDB_PARAM_TYPE_SUB_GENRE;
            if(PCDB_MAX_NIBBLE_VAL < gsa_parameter->data.int_value)
            {
                return_status = X_ERROR;
            }
            break;
        case GSA_PARAM_TYPE_PARENTAL_RATING_MAX:
            *pcdb_param_type = PCDB_PARAM_TYPE_PARENTAL_RATING;
            *pcdb_operation = PCDB_PARAMETER_MATH_OPERATOR_LESS_THAN_OR_EQUALS_TO;
            break;
        case GSA_PARAM_TYPE_PARENTAL_RATING_MIN:
            *pcdb_param_type = PCDB_PARAM_TYPE_PARENTAL_RATING;
            *pcdb_operation = PCDB_PARAMETER_MATH_OPERATOR_GREATER_THAN_OR_EQUALS_TO;
            break;
        case GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER:
            *pcdb_param_type = PCDB_PARAM_TYPE_LOGICAL_CHANNEL;
            break;
        case GSA_PARAM_TYPE_DVR_KEEP_FLAG:
            *pcdb_param_type = PCDB_PARAM_TYPE_KEEP;
            if(0 == gsa_parameter->data.int_value)
            {
                *pcdb_operation = PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO;
            }
            break;
        case GSA_PARAM_TYPE_CONTENT_VIEWED_FLAG:
            *pcdb_param_type = PCDB_PARAM_TYPE_IS_VIEWED;
            if(0 == gsa_parameter->data.int_value)
            {
                *pcdb_operation = PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO;
            }
            break;
        case GSA_PARAM_TYPE_CAROUSEL_MODE:
            *pcdb_param_type = PCDB_PARAM_TYPE_IS_CIRC_NAV_ENABLED;
            break;
            /* param for BTO to be added*/
        case GSA_PARAM_TYPE_PURCHASED_OFFER_TYPE:
            if(E_XPURCHASED_OFFER_TYPE_BUYTOOWN == gsa_parameter->data.int_value) {
                *pcdb_param_type = PCDB_PARAM_TYPE_IS_BTO;
                gsa_parameter->data.int_value = PCDB_SEARCH_PROP_FLAG_IS_BTO;
            }
            else {
                return_status = X_ERROR;
            }
            break;
        case GSA_PARAM_TYPE_ARCHIVED_CONTENT_FLAG:
            *pcdb_param_type = PCDB_PARAM_TYPE_IS_ARCHIVED_CONTENT;
            break;
        case GSA_PARAM_TYPE_SEASON_NUMBER:
            *pcdb_param_type = PCDB_PARAM_TYPE_SEASON_NUMBER;
            break;
        default:
            return_status = X_ERROR;
            break;
    }

    DVR_PLUGIN_EXIT(return_status);
    return return_status;
}


/**
 * Function Name : DVR_PLUGIN_Prv_ParseGsaSearchConfig
 * @brief        : This internal function parses the GSA search configuration structure.
 *                 pcdb_search_param should be filled with NULL, in case of validating the string
 *
 **/

PRVFUNC XSTATUS DVR_PLUGIN_Prv_ParseGsaSearchConfig(GSA_SEARCH_CONFIGURATIONS*  search_config,
                                                     PCDB_SEARCH_PARAM*          pcdb_search_param,
                                                     XUCHAR**                    search_string)
{
    XSTATUS                     pcdb_status = X_OK;
    XSTATUS                     pcdb_return_status = X_OK;
    XULONG                      itr =0;
    XULONG                      itr1 = 0;
    PCDB_STRING_LANGUAGE        result_string_lang = SYSTEMLANG_ANY;
    PCDB_STRING_ENCODING        result_string_encoding = SYSTEMSTRING_ENCODING_UNDEF;
    bool                        is_default_encoding = true;
    XULONG                      tmp_sort_cri_count = 0;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_Prv_ParseGsaSearchConfig");

    DVR_PLUGIN_INFO(("pcdb Param %lu", (XULONG)pcdb_search_param));

    DVR_PLUGIN_CHECK_ERROR((NULL != search_config), pcdb_return_status, X_ERROR);

    *search_string = NULL;
    if(0 != ((GSA_SEARCH_STRING_FIELD_RESULT_NAME | GSA_SEARCH_STRING_FIELD_SYNOPSIS) &
                                                search_config->search_string_info.string_fields))
    {
        /*there is a string field set */
/*lint -e740 */
        pcdb_status = DVR_PLUGIN_UtilsGetString(
                (PCDB_STRING_DATA*)(&(search_config->search_string_info.search_string)),
                search_string,
                &result_string_encoding,
                &result_string_lang,
                &is_default_encoding);
/*lint +e740 */
        DVR_PLUGIN_CHECK_ERROR((X_OK == pcdb_status), pcdb_return_status, X_ERROR);
        if(NULL != search_string)
        {
            DVR_PLUGIN_INFO(("SEARCH_String is %s", *search_string));
        }
    }
    else
    {
        DVR_PLUGIN_INFO(("No supported search fields found"));
        pcdb_return_status = X_ERROR;
    }

    if(NULL == pcdb_search_param) /* only validation, no need of string*/
    {
        if((NULL != search_string) && (NULL != *search_string))
        {
            DVR_PLUGIN_Free(*search_string);
            *search_string = NULL;
            pcdb_return_status = X_OK;
        }
    }
    else    /*Not Just string validation; parsing inolved*/
    {
        if(is_default_encoding)     /*is_default_encoding is by default set to true*/
        {
            /*default language and encoding for result strings*/
            pcdb_search_param->resultEncoding = SYSTEMSTRING_ENCODING_UTF8;
            pcdb_search_param->resultLang     = search_config->lang_handle;
        }
        else
        {
            pcdb_search_param->resultEncoding = result_string_encoding;
            pcdb_search_param->resultLang     = result_string_lang;
        }
        pcdb_search_param->partial_threshold = search_config->partial_threshold;
        pcdb_search_param->time_out_limit = search_config->time_out_limit;
        pcdb_search_param->max_results_req = search_config->max_results_req;
        pcdb_search_param->is_RelSoreCalcEn = true;
        if(search_config->sort_criteria.num_sort_criterion > PCDB_MAX_SORT_CRITERIA)
        {
            DVR_PLUGIN_INFO(("sort criterion exceeded max supported by PCDB: truncting"));
        }
        /*TODO: PASS maximum valid sort criterion,
        here the 1st or third sort might be invalid to PCDB*/
        tmp_sort_cri_count = MIN(search_config->sort_criteria.num_sort_criterion,
                                PCDB_MAX_SORT_CRITERIA);
        pcdb_search_param->sort_criteria.num_sort_criterion = tmp_sort_cri_count;
        for(itr = 0; itr < tmp_sort_cri_count; itr++)
        {
            switch(search_config->sort_criteria.criteria[itr].field_type)
            {
                case GSA_RESULT_SORT_FIELD_RESULT_NAME:    /*!< @brief Sort on Result Name. */
                    pcdb_search_param->sort_criteria.criteria[itr1].field_type =
                                            PCDB_RESULT_SORT_FIELD_RESULT_NAME;
                    pcdb_search_param->sort_criteria.criteria[itr1].order_type =
                                    search_config->sort_criteria.criteria[itr].order_type;
                    itr1++;
                    break;
                case GSA_RESULT_SORT_FIELD_START_TIME:    /*!< @brief Sort on Start Time of result. */
                    pcdb_search_param->sort_criteria.criteria[itr1].field_type =
                                            PCDB_RESULT_SORT_FIELD_START_TIME;
                    pcdb_search_param->sort_criteria.criteria[itr1].order_type =
                                    search_config->sort_criteria.criteria[itr].order_type;
                    itr1++;
                    break;
                case GSA_RESULT_SORT_FIELD_RELEVANCY:     /*!< @brief Sort based on Relevancy. */
                    pcdb_search_param->sort_criteria.criteria[itr1].field_type =
                                                PCDB_RESULT_SORT_FIELD_RELEVANCY;
                    pcdb_search_param->sort_criteria.criteria[itr1].order_type =
                                    search_config->sort_criteria.criteria[itr].order_type;
                    itr1++;
                    break;
                case GSA_RESULT_SORT_FIELD_EXPIRATION_TIME: /*!< @brief Sort based on Expiration Time. */
                    pcdb_search_param->sort_criteria.criteria[itr1].field_type =
                                                PCDB_RESULT_SORT_FIELD_EXPIRATION_TIME;
                    pcdb_search_param->sort_criteria.criteria[itr1].order_type =
                                    search_config->sort_criteria.criteria[itr].order_type;
                    itr1++;
                    break;
                case GSA_RESULT_SORT_FIELD_LOGICAL_CHANNEL_NUMBER:
                    pcdb_search_param->sort_criteria.criteria[itr1].field_type =
                                                PCDB_RESULT_SORT_FIELD_CHANNEL_NUMBER;
                    pcdb_search_param->sort_criteria.criteria[itr1].order_type =
                                    search_config->sort_criteria.criteria[itr].order_type;
                    itr1++;
                    break;

                case GSA_RESULT_SORT_FIELD_RECORDED_DURATION: /*!< @brief Sort based on Event Duration. */
                    pcdb_search_param->sort_criteria.criteria[itr1].field_type =
                                                PCDB_RESULT_SORT_FIELD_DURATION_REAL;
                    pcdb_search_param->sort_criteria.criteria[itr1].order_type =
                                    search_config->sort_criteria.criteria[itr].order_type;
                    itr1++;
                    break;

                case GSA_RESULT_SORT_FIELD_SERIES_FIRST:     /*!< @brief Sort based on Series First. */
                    pcdb_search_param->sort_criteria.criteria[itr1].field_type =
                                                        PCDB_RESULT_SORT_FIELD_EVENT_GROUP;
                    pcdb_search_param->sort_criteria.criteria[itr1].order_type =
                                    search_config->sort_criteria.criteria[itr].order_type;
                    itr1++;
                    break;

                case GSA_RESULT_SORT_FIELD_DOWNLOAD_LIST_ORDER:     /*!< @brief Sort based on download list order. */
                    pcdb_search_param->sort_criteria.criteria[itr1].field_type =
                                                        PCDB_RESULT_SORT_FIELD_LIST_POSITION;
                    pcdb_search_param->sort_criteria.criteria[itr1].order_type =
                                    search_config->sort_criteria.criteria[itr].order_type;
                    itr1++;
                    break;
                case GSA_RESULT_SORT_FIELD_EPISODE_NUMBER:     /*!< @brief Sort based on EPISODE NUMBER as injested. */
                    pcdb_search_param->sort_criteria.criteria[itr1].field_type =
                                                        PCDB_RESULT_SORT_FIELD_EPISODE_NUMBER;
                    pcdb_search_param->sort_criteria.criteria[itr1].order_type =
                                    search_config->sort_criteria.criteria[itr].order_type;
                    itr1++;
                    break;
                case GSA_RESULT_SORT_FIELD_SEASON_NUMBER:     /*!< @brief Sort based on SEASON Number as Injested. */
                    pcdb_search_param->sort_criteria.criteria[itr1].field_type =
                                                        PCDB_RESULT_SORT_FIELD_SEASON_NUMBER;
                    pcdb_search_param->sort_criteria.criteria[itr1].order_type =
                                    search_config->sort_criteria.criteria[itr].order_type;
                    itr1++;
                    break;
                default:
                    break;
            }
        }
    }

    XDEBUG_EXIT_POINT;

    DVR_PLUGIN_EXIT(pcdb_return_status);
    return pcdb_return_status;
}


PRVFUNC void DVR_PLUGIN_Prv_GetContentIdListParamBagCount(
                        GSA_CONTENT_IDENTIFIER_LIST*    content_identifier_list,
                        XULONG*                       num_of_params )

{
    uint32_t                                no_of_content_identifiers = 0U;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_Prv_GetContentIdListParamBagCount");

    *num_of_params = 0U;
    no_of_content_identifiers = content_identifier_list->nb_identifiers;

    if( 0 < no_of_content_identifiers )
    {
        (*num_of_params)= no_of_content_identifiers;

    }
    if( 1 < no_of_content_identifiers )
    {
        *num_of_params += 2U; /* for open and close paranthesis */
    }
    DVR_PLUGIN_INFO(("GetContentIdListParamBagCount param count : %d", *num_of_params));
    DVR_PLUGIN_EXIT(XSTATUS_OK);
}

PRVFUNC XSTATUS DVR_PLUGIN_Prv_AddContentIdListParamBag(
                        GSA_CONTENT_IDENTIFIER_LIST*    content_identifier_list,
                        XULONG                         num_params,
                        PCDB_PARAMETER_BAG_PARAMETER** param_bag,bool is_group_enabled,
                        GSA_GROUP_TYPE_FLAG             group_type)
{
    XSTATUS                         ret_stat = XSTATUS_OK;
    GSA_PLAIN_STRING*               plain_string = NULL;

    PCDB_PARAMETER_BAG_PARAMETER*   param_bag_l = *param_bag;
    PCDB_PLAIN_STRING               pcdb_plain_string;
    PCDB_PARAMETER_LOGIC_OPERATOR   temp_logical_oper = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;

    CU_CONTENT_TYPE                 type = CU_CONTENT_TYPE_INVALID;
    CU_CONTENT_SOURCE               source = CU_CONTENT_SOURCE_INVALID;
    CU_DVB_EVENT_REF                eventRef = {0};
    uint32_t                        l_index = 0;
    uint32_t                        no_of_content_identifiers = 0;
    uint16_t                        event_id = -1, ser_id = -1, ts_id = -1, nw_id = -1;
    uint32_t                        programId = -1;
    PCDB_PARAM_TYPE                 pcdb_param_type = PCDB_PARAM_TYPE_UNDEF;
    XULONG                          id = 0;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_Prv_AddContentIdListParamBag");

    DVR_PLUGIN_CHECK_ERROR((NULL != param_bag_l),ret_stat, XSTATUS_ERROR);
    DVR_PLUGIN_CHECK_ERROR((NULL != content_identifier_list),ret_stat, XSTATUS_ERROR);


    no_of_content_identifiers = content_identifier_list->nb_identifiers;
    if(1 < no_of_content_identifiers)
    {
        /*add open paranthesis param bag*/
        DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                    PCDB_PARAM_TYPE_OPEN_PARANTHESIS,
                                    PCDB_PARAMETER_MATH_OPERATOR_NONE,
                                    PCDB_PARAMETER_LOGIC_OPERATOR_NONE,0);
        param_bag_l++;
        num_params--;
    }
    plain_string = content_identifier_list->content_identifier;

    if( plain_string )
    {
        for( l_index =0; l_index < no_of_content_identifiers ; l_index++ )
        {
            pcdb_plain_string.pString = NULL;
            /* Convert from event locator to PCDB locator format */
            if( plain_string->pString )
            {

                CU_GetContentType(plain_string->pString ,&type);
                CU_GetContentSource(plain_string->pString ,&source);

                if( 1U == no_of_content_identifiers)
                {
                    temp_logical_oper = PCDB_PARAMETER_LOGIC_OPERATOR_AND;
                }
                else if(l_index == (no_of_content_identifiers - 1))
                {
                    temp_logical_oper = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                }
                else
                {
                    temp_logical_oper = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
                }

                if( (CU_CONTENT_SOURCE_LOCAL == source) )
                {
                    if((CU_CONTENT_TYPE_LINEAR == type))
                    {
                        if(is_group_enabled)
                        {
                            DVR_PLUGIN_INFO(("group enabled, pcdb param type PCDB_PARAM_TYPE_DVB_SERIES_LOCATOR " ));
                            pcdb_param_type = PCDB_PARAM_TYPE_DVB_SERIES_LOCATOR;
                        }else
                        {
                            DVR_PLUGIN_INFO(("group not enabled, pcdb param type PCDB_PARAM_TYPE_LOCATOR_EVENT" ));
                            pcdb_param_type = PCDB_PARAM_TYPE_LOCATOR_EVENT;
                        }
                        pcdb_plain_string.pString = DVR_PLUGIN_Malloc(plain_string->string_len + 1);
                        CU_GetContentReference((unsigned char *)plain_string->pString,
                                                      CU_GET_REF_TYPE_EVENT_REF,
                                                      (void*)&eventRef,plain_string->string_len);
                        event_id = eventRef.event_id;
                        ser_id = eventRef.service_id;
                        ts_id = eventRef.transport_stream_id;
                        nw_id = eventRef.original_network_id;

                        sprintf((char *)pcdb_plain_string.pString, "%u,%u,%u,%u",
                                                                nw_id, ts_id, ser_id, event_id);
                        pcdb_plain_string.string_len = strlen((char *)pcdb_plain_string.pString);

                        DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                              pcdb_param_type,
                                              PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                              temp_logical_oper,
                                              (XULONG)&pcdb_plain_string);
                        param_bag_l++;
                        num_params--;
                        if( pcdb_plain_string.pString )
                        {
                            DVR_PLUGIN_INFO(("Add content id list param bag - PCDB String passed is : %s", pcdb_plain_string.pString));
                            DVR_PLUGIN_Free(pcdb_plain_string.pString);
                        }

                    }
                    else if ( (CU_CONTENT_TYPE_PVR == type))
                    {
                        CU_GetContentReference((unsigned char *)plain_string->pString,
                                                      CU_GET_REF_TYPE_PROGRAM_ID,
                                                      (void*)&programId,plain_string->string_len);
                        DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                              PCDB_PARAM_TYPE_PROGRAM_ID,
                                              PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                              temp_logical_oper,
                                              programId);
                        param_bag_l++;
                        num_params--;
                        DVR_PLUGIN_INFO(("Add content id list param bag - PCDB program id passed is : %d", programId));
                    }
                    else if (CU_CONTENT_TYPE_GROUP == type)
                    {
                        if ( GSA_GROUP_TYPE_SIGNUP == group_type)
                        {
                            CU_GetContentReference((unsigned char *)plain_string->pString,
                                CU_GET_REF_TYPE_SIGNUP_ID,
                                (void*)&id, sizeof(XULONG));
                            pcdb_param_type = PCDB_PARAM_TYPE_SIGNUP_ID;
                        }
                        else if (GSA_GROUP_TYPE_SERIES == group_type)
                        {
                            CU_GetContentReference((unsigned char *)plain_string->pString,
                                CU_GET_REF_TYPE_SERIES_ID,
                                (void*)&id, sizeof(XULONG));
                            pcdb_param_type = PCDB_PARAM_TYPE_SERIES_ID;
                        }
                        DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                              pcdb_param_type,
                                              PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                              temp_logical_oper,
                                              id);
                        param_bag_l++;
                        num_params--;
                    }
                }
            }
            plain_string ++;
        }
    }

    if( 1 < no_of_content_identifiers )
    {
        /*add Close paranthesis param bag*/
        DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                    PCDB_PARAM_TYPE_CLOSE_PARANTHESIS,
                                    PCDB_PARAMETER_MATH_OPERATOR_NONE,
                                    PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                    0);
        param_bag_l++;
        num_params--;
    }

    if( no_of_content_identifiers >  0 ){
        param_bag_l--;
        *param_bag = param_bag_l;
    }

    XDEBUG_EXIT_POINT;

    DVR_PLUGIN_EXIT(ret_stat);
    return ret_stat;

}

PRVFUNC void DVR_PLUGIN_Prv_GetBookingInfoParamBagCount(
                       GSA_DVR_BOOKING_INFO_LIST*    booking_info_list,
                       XULONG*                       num_of_params)
{
    XUCHAR                  booking_info_indx = 0;
    GSA_DVR_BOOKING_INFO*   booking_info = NULL;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_Prv_GetBookingInfoParamBagCount");

    *num_of_params = 0U;
    booking_info = booking_info_list->booking_info_list;
    if(1 < booking_info_list->nb_values)
    {
        *num_of_params += 2U; /*for open close paranthesis*/
    }
    while(booking_info_indx < booking_info_list->nb_values)
    {
        /*Get booking Type*/
        if(booking_info->booking_type != GSA_DVR_BOOKING_TYPE_UNDEF)
        {
            (*num_of_params)++;
        }

        /*Get booking mode*/
        if(booking_info->booking_mode != GSA_DVR_BOOKING_MODE_UNDEF)
        {
            (*num_of_params)++;
        }

        /*Get booking source*/
        if(booking_info->booking_source != GSA_DVR_BOOKING_SOURCE_UNDEF)
        {
            (*num_of_params)++;
        }

        /*Get content status*/
        if(booking_info->content_status != GSA_DVR_CONTENT_STATUS_UNDEF)
        {
            (*num_of_params)++;
        }
        /*Get playback status*/
        if(booking_info->playback_status != GSA_DVR_CONTENT_PLAYBACK_STATUS_UNDEF)
        {
            (*num_of_params)++;
        }

        /*Get status value*/
        if(booking_info->status.record_status != 0)
        {
            switch(booking_info->booking_type)
            {
                case GSA_DVR_BOOKING_TYPE_REMINDER:
                case GSA_DVR_BOOKING_TYPE_RECORDING:
                case GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD:
                case GSA_DVR_BOOKING_TYPE_PRIME:
                    (*num_of_params)++;
                    break;
                default:
                    break;
            }
        }
        *num_of_params += 2;    /*open close param bags*/
        booking_info_indx++;
        booking_info++;
    }

    DVR_PLUGIN_EXIT(XSTATUS_OK);
}

/*add open paranthesis param bag before and close paranthesis after this */
PRVFUNC XSTATUS DVR_PLUGIN_Prv_AddBookingInfoParamBag(
                        GSA_DVR_BOOKING_INFO_LIST*     booking_info_list,
                        XULONG                         num_params,
                        PCDB_PARAMETER_BAG_PARAMETER** param_bag)
{
    XUCHAR booking_info_indx = 0;
    XSTATUS ret_stat = XSTATUS_OK;
    XULONG event_status = 0;
    GSA_DVR_BOOKING_INFO* booking_info = NULL;
    PCDB_PARAM_TYPE status_param_type = PCDB_PARAM_TYPE_UNDEF;
    PCDB_PARAMETER_LOGIC_OPERATOR temp_logical_oper = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
    PCDB_PARAMETER_BAG_PARAMETER* param_bag_l = *param_bag;
    PCDB_PARAMETER_BAG_PARAMETER* prev_parambag = param_bag_l;
    PCDB_PARAMETER_MATH_OPERATOR pcdb_math_operator = PCDB_PARAMETER_MATH_OPERATOR_UNDEF;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_Prv_AddBookingInfoParamBag");

    DVR_PLUGIN_CHECK_ERROR((NULL != param_bag_l),ret_stat, XSTATUS_ERROR);
    DVR_PLUGIN_CHECK_ERROR((NULL != booking_info_list),ret_stat, XSTATUS_ERROR);

    booking_info = booking_info_list->booking_info_list;
    num_params = num_params;
    if(1 < booking_info_list->nb_values)    {
        /*add open paranthesis param bag*/
        DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                    PCDB_PARAM_TYPE_OPEN_PARANTHESIS,
                                    PCDB_PARAMETER_MATH_OPERATOR_NONE,
                                    PCDB_PARAMETER_LOGIC_OPERATOR_NONE,0);
        param_bag_l++;
        num_params--;
    }
    while(booking_info_indx < booking_info_list->nb_values)
    {
        /*Set Open paranthesis param bag and set logical operator to "NONE"*/
        DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                    PCDB_PARAM_TYPE_OPEN_PARANTHESIS,
                                    PCDB_PARAMETER_MATH_OPERATOR_NONE,
                                    PCDB_PARAMETER_LOGIC_OPERATOR_NONE,0);
        param_bag_l++;
        num_params--;

        /*Get booking Type*/
        if(booking_info->booking_type != GSA_DVR_BOOKING_TYPE_UNDEF)
        {
            DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                        PCDB_PARAM_TYPE_BOOKING_TYPE,
                                        PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                        PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                        booking_info->booking_type);
            prev_parambag = param_bag_l;
            param_bag_l++;
            num_params--;

       		/*event_status has to be explicitly assign with the Zero for every while loop iteration , coz of  if(0 != event_status) condition check below*/
            event_status = 0;
            if(booking_info->status.record_status != 0)
            {
                switch(booking_info->booking_type)
                {
                    case GSA_DVR_BOOKING_TYPE_REMINDER:
                        event_status = (XULONG)booking_info->status.reminder_status;
                        status_param_type = PCDB_PARAM_TYPE_REMINDER_STATUS;
                        break;

                    case GSA_DVR_BOOKING_TYPE_RECORDING:
                    case GSA_DVR_BOOKING_TYPE_PRIME:
                        event_status = (XULONG)booking_info->status.record_status;
                        status_param_type = PCDB_PARAM_TYPE_RECORD_STATUS;
                        break;

                    case GSA_DVR_BOOKING_TYPE_CONTENT_DOWNLOAD:
                        event_status = (XULONG)booking_info->status.download_status;
                        status_param_type = PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS;
                        break;
                    default:
                        break;
                }
            }
            if(0 != event_status)
            {
                DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                            status_param_type,
                                            PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                            PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                            event_status);
                prev_parambag = param_bag_l;
                param_bag_l++;
                num_params--;
            }
        }

        /*Get booking mode*/
        if(booking_info->booking_mode != GSA_DVR_BOOKING_MODE_UNDEF)
        {
            DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                        PCDB_PARAM_TYPE_BASE_BOOKING_TYPE,
                                        PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                        PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                        booking_info->booking_mode);
            prev_parambag = param_bag_l;
            param_bag_l++;
            num_params--;
        }

        /*Get booking source*/
        if(booking_info->booking_source != GSA_DVR_BOOKING_SOURCE_UNDEF)
        {
            DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                        PCDB_PARAM_TYPE_BOOKING_SOURCE,
                                        PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                        PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                        booking_info->booking_source);
            prev_parambag = param_bag_l;
            param_bag_l++;
            num_params--;
        }

        /*Get content status*/
        if(booking_info->content_status != GSA_DVR_CONTENT_STATUS_UNDEF)
        {
            DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                        PCDB_PARAM_TYPE_CONTENT_STATUS,
                                        PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                        PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                        booking_info->content_status);
            prev_parambag = param_bag_l;
            param_bag_l++;
            num_params--;
        }

        /*Get playback status*/
        if(booking_info->playback_status != GSA_DVR_CONTENT_PLAYBACK_STATUS_UNDEF)
        {
            if( GSA_DVR_CONTENT_PLAYBACK_STATUS_PLAYBACK_AVAILABLE == booking_info->playback_status )
            {
                pcdb_math_operator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
            }
            else if( GSA_DVR_CONTENT_PLAYBACK_STATUS_PLAYBACK_NOT_AVAILABLE == booking_info->playback_status )
            {
                pcdb_math_operator = PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO;
            }
            if(PCDB_PARAMETER_MATH_OPERATOR_UNDEF != pcdb_math_operator)
            {
                DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                        PCDB_PARAM_TYPE_IS_PLAYBACK_RECOMMENDED,
                                        pcdb_math_operator,
                                        PCDB_PARAMETER_LOGIC_OPERATOR_NONE,
                                        PCDB_SEARCH_PROP_FLAG_IS_PLAYBACK_RECOMMENDED);
                prev_parambag = param_bag_l;
                param_bag_l++;
                num_params--;
            }
        }

        /*Set previous param bag logical operator to "NONE"*/
        prev_parambag->lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;

        if(1U == booking_info_list->nb_values)
        {
            temp_logical_oper = PCDB_PARAMETER_LOGIC_OPERATOR_AND;
        }
        else if(booking_info_indx == (booking_info_list->nb_values - 1))
        {
            temp_logical_oper = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
        }
        else
        {
            temp_logical_oper = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
            booking_info++;
        }
        booking_info_indx++;
        /*Set close param bag and set logical operator to "OR"*/
        DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                    PCDB_PARAM_TYPE_CLOSE_PARANTHESIS,
                                    PCDB_PARAMETER_MATH_OPERATOR_NONE,
                                    temp_logical_oper,
                                    0);
        param_bag_l++;
        num_params--;
    } /*end of while*/
    if(1 < booking_info_list->nb_values)
    {
        /*add Close paranthesis param bag*/
        DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                    PCDB_PARAM_TYPE_CLOSE_PARANTHESIS,
                                    PCDB_PARAMETER_MATH_OPERATOR_NONE,
                                    PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                    0);
        param_bag_l++;
        num_params--;
    }
    param_bag_l--;
    *param_bag = param_bag_l;

    XDEBUG_EXIT_POINT;

    DVR_PLUGIN_EXIT(ret_stat);
    return ret_stat;
}

void DVR_PLUGIN_Prv_GetContentClassificationParamBagCount(
                    GSA_CONTENT_CLASSIFICATION_TYPE_LIST*    content_classification_list,
                    XULONG*   num_of_params)
{
    XUCHAR content_classification_indx = 0U;
    GSA_CONTENT_CLASSIFICATION_TYPE* classification_type = NULL;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_Prv_GetContentClassificationParamBagCount");

    *num_of_params = 0U;
    classification_type = content_classification_list->content_classfication_list;
    if(1 < content_classification_list->nb_values)
    {
        *num_of_params += 2U; /*for open close paranthesis*/
    }
    while(content_classification_indx < content_classification_list->nb_values)
    {
        /*Get status value*/
        if(NULL != classification_type)
        {
            switch(*classification_type)
            {
                case GSA_CONTENT_CLASSIFICATION_TYPE_REGULAR:
                case GSA_CONTENT_CLASSIFICATION_TYPE_HELP_VIDEO:
                case GSA_CONTENT_CLASSIFICATION_TYPE_MARKETING_VIDEO:
                case GSA_CONTENT_CLASSIFICATION_TYPE_TRAILER:
                    (*num_of_params)++;
                    break;
                default:
                    break;
            }
            classification_type++;
        }

        content_classification_indx++;
    }

    DVR_PLUGIN_EXIT(XSTATUS_OK);
}


PRVFUNC XSTATUS DVR_PLUGIN_Prv_AddContentClassificationParamBag(
                    GSA_CONTENT_CLASSIFICATION_TYPE_LIST* content_classification_list,
                    XULONG   num_params,
                    PCDB_PARAMETER_BAG_PARAMETER** param_bag)

{
    XSTATUS ret_stat = XSTATUS_OK;
    XUCHAR content_classification_indx = 0U;
    PCDB_PARAMETER_LOGIC_OPERATOR temp_logical_oper = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
    GSA_CONTENT_CLASSIFICATION_TYPE* classification_type = NULL;
    PCDB_PARAMETER_BAG_PARAMETER* param_bag_l = *param_bag;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_Prv_AddContentClassificationParamBag");

    DVR_PLUGIN_CHECK_ERROR((NULL != param_bag_l),ret_stat, XSTATUS_ERROR);
    DVR_PLUGIN_CHECK_ERROR((NULL != content_classification_list),ret_stat, XSTATUS_ERROR);

    num_params = num_params;
    classification_type = content_classification_list->content_classfication_list;
    if(1 < content_classification_list->nb_values)
    {
        /*add open paranthesis param bag*/
        DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                    PCDB_PARAM_TYPE_OPEN_PARANTHESIS,
                                    PCDB_PARAMETER_MATH_OPERATOR_NONE,
                                    PCDB_PARAMETER_LOGIC_OPERATOR_NONE,0);
        param_bag_l++;
        num_params--;
    }

    while(content_classification_indx < content_classification_list->nb_values)
    {
        if(1 == content_classification_list->nb_values)
        {
            temp_logical_oper = PCDB_PARAMETER_LOGIC_OPERATOR_AND;
        }
        else if(content_classification_indx == (content_classification_list->nb_values - 1))
        {
            temp_logical_oper = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
        }
        else
        {
            temp_logical_oper = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
        }

        /*Get Content Classification*/
        if(*classification_type != GSA_CONTENT_CLASSIFICATION_TYPE_UNDEF)
        {
            DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                        PCDB_PARAM_TYPE_PDL_CONTENT_TYPE,
                                        PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                        temp_logical_oper,
                                        *classification_type);
            param_bag_l++;
            num_params--;
        }
        content_classification_indx++;
        classification_type++;
    }
    if(1 < content_classification_list->nb_values)
    {
        /*add Close paranthesis param bag*/
        DVR_PLUGIN_Prv_AddParamBag(param_bag_l,
                                    PCDB_PARAM_TYPE_CLOSE_PARANTHESIS,
                                    PCDB_PARAMETER_MATH_OPERATOR_NONE,
                                    PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                    0);
        param_bag_l++;
        num_params--;
    }
    param_bag_l--;
    *param_bag = param_bag_l;

    XDEBUG_EXIT_POINT;

    DVR_PLUGIN_EXIT(ret_stat);
    return ret_stat;
}

/**
 * Function Name : DVR_PLUGIN_Prv_RetrieveResultInfo
 * @brief        : Retrieve each element to fill up GSA search result element
 *
 **/
PRVFUNC XSTATUS DVR_PLUGIN_Prv_RetrieveSearchResultInfo(PCDB_SESSION_HANDLE search_handle,
                                                   GSA_RESULT_ELEM**    gsa_result_element,
                                                   XPROGRAM_ID          program_id)
{
    XUCHAR group_id_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    XSTATUS             pcdb_status = X_ERROR;
    STATUS              status = ERROR;
    XUCHAR              stream_definition;
    XULONG              booking_type;
    XULONG              booking_source;
    XULONG              nb_members_in_collapse = 0;
    PCDB_GROUP_TYPE     group_type = PCDB_GROUP_TYPE_UNDEF;
    GSA_RESULT_ELEM*    gsa_search_result = NULL;
    PCDB_STRING_DATA    title_string = {0};
    XUSHORT             temp16 = 0;
    GSA_RESULT_ATTRIB   temp_flags = 0;
    XULONG              series_id = 0;
    XULONG              signup_id = 0;
    XULONG              group_id = 0;
    XULONG              season_num = 0;
    XULONG              episode_num = 0;
    XUCHAR              genre = 0;
    XUCHAR              subgenre = 0;
    XUSHORT             rating = 0;
    XUCHAR              context = 0;
    bool                is_child = false;
    SYSTEMLANG_ISO639   language;
    SYSTEMSTRING_Handle string_handle = SYSTEMSTRING_NULL_HANDLE;
    PCDB_RMD_MEDIA_DATA     MediaPosterData  =  {0};
    XDATA Data  =  {0};

    CU_GROUP_CONTENT_REF content_ref;
    GSA_RESULT_EXT_FIELD_PARAMETER_BAG extended_info;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_Prv_RetrieveSearchResultInfo");

    DVR_PLUGIN_INFO(("Search Handle = 0x%8x", search_handle));

    *gsa_result_element = GSA_API_GetResultElement(GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);
    DVR_PLUGIN_CHECK_ERROR((*gsa_result_element != NULL), pcdb_status, XSTATUS_PCDB_OUT_OF_MEMORY);

    gsa_search_result = *gsa_result_element;

    memset(gsa_search_result, 0, sizeof(GSA_RESULT_ELEM));

    pcdb_status = PCDB_StartRetriveResultForProgId (search_handle,
                                        program_id, PCDB_CALLBACK_TYPE_CLIENT_CONTEX);

    if(X_OK == pcdb_status)
    {
        gsa_search_result->is_collapsed = false;  /*set default */

        pcdb_status = PCDB_GetPropLong(search_handle, program_id,
                        E_PCDB_PROP_BOOKING_TYPE,(XULONG*) &booking_type);
        pcdb_status = PCDB_GetPropLong(search_handle, program_id,
                        E_PCDB_PROP_BOOKING_SOURCE,(XULONG*) &booking_source);

        pcdb_status = PCDB_GetPropChar(search_handle, program_id,
                        E_PCDB_PROP_STREAM_DEFINITION_TYPE, &stream_definition);
        pcdb_status = PCDB_GetPropShort(search_handle, program_id,
                                                    E_PCDB_PROP_RELEVANCY_SCORE, &temp16);
        gsa_search_result->relevancy_score = temp16;
        temp16 = 0;
        pcdb_status = PCDB_GetPropLong(search_handle, program_id, E_PCDB_PROP_GROUP_TYPE, (XULONG*)&group_type);

        if(PCDB_BOOK_TYPE_DOWNLOAD == booking_type)
        {
                temp_flags |= GSA_RESULT_ATTRIB_PDL;
        }
        else if(PCDB_BOOK_TYPE_RECORDING == booking_type)
        {
            if(PCDB_BOOKING_SOURCE_PUSH_SIGNUP == booking_source)
            {
                is_child = TRUE;
                temp_flags |= GSA_RESULT_ATTRIB_PUSH;
            }
            else if(PCDB_BOOKING_SOURCE_SERIES_SIGNUP == booking_source)
            {
                temp_flags |= GSA_RESULT_ATTRIB_SERIES;
                if((PCDB_GROUP_TYPE_SERIES_ID == group_type) ||
                   (PCDB_GROUP_TYPE_SIGNUP_ID == group_type)||
                   (PCDB_GROUP_TYPE_SHOW == group_type) ||
                   (PCDB_GROUP_TYPE_SEASON == group_type) ||
                   (PCDB_GROUP_TYPE_PRESENTATION == group_type))
                {
                    temp_flags |= GSA_RESULT_ATTRIB_GROUP_ASSET;
                }
                else
                {
                    is_child = TRUE;
                }
            }
            else
            {
                temp_flags |= GSA_RESULT_ATTRIB_USER_RECORED;
            }
        }

        temp_flags |=
                  (stream_definition == XSTREAM_DEFINITION_TYPE_VIDEO_3D)? GSA_RESULT_ATTRIB_3D :
                  (stream_definition == XSTREAM_DEFINITION_TYPE_VIDEO_HD)? GSA_RESULT_ATTRIB_HD :
                  (stream_definition == XSTREAM_DEFINITION_TYPE_VIDEO_UHD_4K)? GSA_RESULT_ATTRIB_UHD_4K :
                                                                  GSA_RESULT_ATTRIB_SD;

        pcdb_status = PCDB_GetPropLong(search_handle, program_id, E_PCDB_PROP_SERIES_ID,
                                                                    &series_id);
        pcdb_status = PCDB_GetPropLong(search_handle, program_id, E_PCDB_PROP_GROUP_SET_ID,
                                                                    &group_id);
    /* CQ:CSCuy05047:Currently played back XPUsh event does not highlight
        In case of XPUSH events, Signup id should not be filled, if group id is valid. If signup id is also filled along with groupid, 
        then group content identifier won't be unique, since we always consider signup id of the first child and signup id of the
        child may be different as grouping is done based on Group Name. */
#ifdef FEATURE_SERIES_NAME_GROUP
        if ((INVALID_GROUP_ID != group_id) && (PCDB_BOOKING_SOURCE_PUSH_SIGNUP == booking_source))
        {
            signup_id = 0;
        }
        else
#endif
        {
            pcdb_status = PCDB_GetPropLong(search_handle, program_id, E_PCDB_PROP_SIGNUP_ID, &signup_id);
        }
        pcdb_status = PCDB_GetPropChar(search_handle, program_id, E_PCDB_PROP_GENRE, &genre);
        pcdb_status = PCDB_GetPropChar(search_handle, program_id, E_PCDB_PROP_SUBGENRE,
                                                                    &subgenre);
        pcdb_status = PCDB_GetPropShort(search_handle, program_id, E_PCDB_PROP_RATING, &rating);
        pcdb_status = PCDB_GetPropChar(search_handle, program_id, E_PCDB_PROP_PROP_FLAGS,
                                                    &context);
        pcdb_status = PCDB_GetPropLong(search_handle, program_id, E_PCDB_PROP_SEASON_NUMBER, &season_num);
        title_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        title_string.string.system_string = SYSTEMSTRING_NULL_HANDLE;

        /*To retrieve thumbnail URI*/
        Data.data = (XUCHAR *)&MediaPosterData;
        Data.length = sizeof(MediaPosterData);

        pcdb_status = PCDB_GetPropData (search_handle, program_id,
                                    E_PCDB_PROP_MEDIA_POSTER, &Data);
        if(SYSTEMLANG_MapIso639((const uint8_t *)"eng", &language) != SYSTEMLANG_STATUS_OK)
        {
            DVR_PLUGIN_ERROR(("SYSTEMLANG_MapIso639 failed"));
        }

        /* Create System String */

        if (MediaPosterData.media_uri !=NULL)
        {
            if (SYSTEMSTRING_Create((uint8_t *)MediaPosterData.media_uri,
                                  (uint8_t)strlen((const char *)MediaPosterData.media_uri),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  (bool)true,
                                  &string_handle) != SYSTEMSTRING_STATUS_OK)
            {
                DVR_PLUGIN_ERROR(("SYSTEMSTRING_Create failed"));
            }
        }

        if((PCDB_GROUP_TYPE_SERIES_ID == group_type) ||
            (PCDB_GROUP_TYPE_SIGNUP_ID == group_type)||
            (PCDB_GROUP_TYPE_SHOW == group_type) ||
            (PCDB_GROUP_TYPE_SERIES_NAME == group_type) ||
            (PCDB_GROUP_TYPE_SEASON == group_type) ||
            (PCDB_GROUP_TYPE_PRESENTATION == group_type))
        {
            DVR_PLUGIN_INFO(("result collapsed==> create group ITEM (Ser ID = %lu)", series_id));
            gsa_search_result->type = GSA_RESULT_ELEM_TYPE_GROUP_CONTENT;
            pcdb_status = DVR_PLUGIN_RetrieveExtendedInfo(search_handle,
                                                        GSA_RESULT_ELEM_TYPE_GROUP_CONTENT,
                                                        program_id,
                                                        &extended_info);
            gsa_search_result->elem.group_info.extended_info =  extended_info;
            pcdb_status = PCDB_GetPropString (search_handle, program_id,
                                    E_PCDB_PROP_SERIES_NAME, &title_string);

            pcdb_status = PCDB_GetPropLong(search_handle, program_id,
                                    E_PCDB_PROP_GROUP_CHILD_COUNT, &nb_members_in_collapse);

            /*stop caching PCDB results*/
            pcdb_status = PCDB_StopRetriveResultForProgId (search_handle,
                                            program_id, PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
            /*-----------------*/
            gsa_search_result->elem.group_info.result_name.string_type =
                                                    GSA_STRING_TYPE_SYSTEM_STRING;
            gsa_search_result->elem.group_info.result_name.string.system_string =
                                                    title_string.string.system_string;

            if (SYSTEMSTRING_NULL_HANDLE != string_handle)
            {
                gsa_search_result->elem.group_info.thumbnail_url = string_handle;
            }
            else
            {
                DVR_PLUGIN_ERROR(("System string handle null"));
            }

            gsa_search_result->elem.group_info.locator.type = GSA_LOCATOR_TYPE_PROGRAM_ID;
            gsa_search_result->elem.group_info.locator.locator.int_id = program_id;

            gsa_search_result->elem.group_info.attrib_flags = temp_flags;
            gsa_search_result->elem.group_info.series_id = series_id;
            gsa_search_result->elem.group_info.genre = genre;
            gsa_search_result->elem.group_info.sub_genre = subgenre;
            gsa_search_result->elem.group_info.parental_rating = (XUCHAR)rating;
            gsa_search_result->elem.group_info.content = context;
            /*create content identifier with collapse id string: for Group Content*/
            /* We are directly copying the group_type since the PCDB_GROUP_TYPE and GSA_GROUP_VIDEO_TYPE_FLAG values are same.*/
            gsa_search_result->elem.group_info.group_type = group_type;
            gsa_search_result->elem.group_info.nb_members = nb_members_in_collapse;
            gsa_search_result->elem.group_info.season_num = season_num;

            sprintf(group_id_str, "%s%lu", GROUP_ID_PREFIX, group_id);
            content_ref.series_id  = &series_id;
            content_ref.signup_id  = &signup_id;
            /*
              CQ:02397198
              Any new event getting recorded under series group, will modify the series group content identifier every time
              bu including the new events program id in content identifier.
              Due to this epg was unable to highlight the currently playing back group on reaching EOF & returned to planner.
              Also program id is not a unique identifier for a group, so removing it.
            */
            content_ref.program_id = NULL;
            content_ref.group_id = group_id_str;

            /*TODO: find if group type is sereis id, why do we need to create content identifier
                    with sereisID and signupID(always '0')*/
            status = CU_CreateContentIdentifier(
                            CU_CONTENT_SOURCE_LOCAL,
                            CU_CONTENT_TYPE_GROUP,
                            &content_ref,
                            gsa_search_result->content_identifier,
                            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
            DVR_PLUGIN_INFO(("Content_ID Created = \"%s\", Signup_ID = %lu, series id = %lu, Prg ID = %lu, grpId =%lu ",
                            (XUCHAR*)gsa_search_result->content_identifier,
                            signup_id,series_id,program_id,group_id));
            if(OK != status)
            {
                pcdb_status = X_ERROR;
            }
        }
        else
        {
            gsa_search_result->type = GSA_RESULT_ELEM_TYPE_DVR_EVENT;
            pcdb_status = PCDB_GetPropLong(search_handle, program_id, E_PCDB_PROP_RECORDED_START_TIME,
                                        (XULONG*) &gsa_search_result->elem.dvr_info.recorded_time);
            pcdb_status = PCDB_GetPropLong(search_handle, program_id, E_PCDB_PROP_DURATION_REAL,
                                      (XULONG*)(&(gsa_search_result->elem.dvr_info.duration)));
            pcdb_status = PCDB_GetPropLong(search_handle, program_id, E_PCDB_PROP_EPISODE_NUMBER, &episode_num);
            pcdb_status = DVR_PLUGIN_RetrieveExtendedInfo(search_handle,
                                                        GSA_RESULT_ELEM_TYPE_DVR_EVENT,
                                                        program_id,
                                                        &extended_info);
            if (is_child)
            {
                pcdb_status = GenerateParentGroupID(search_handle, program_id, &extended_info);
            }
            pcdb_status = PCDB_GetPropString (search_handle, program_id,
                                        E_PCDB_PROP_EVENT_NAME, &title_string);

            /*stop caching PCDB results*/
            pcdb_status = PCDB_StopRetriveResultForProgId (search_handle,
                                            program_id, PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
            /*-----------------*/
            gsa_search_result->elem.dvr_info.result_name.string_type =
                                                    GSA_STRING_TYPE_SYSTEM_STRING;
            gsa_search_result->elem.dvr_info.result_name.string.system_string =
                                                    title_string.string.system_string;

            if (SYSTEMSTRING_NULL_HANDLE != string_handle)
            {
                gsa_search_result->elem.dvr_info.thumbnail_url = string_handle;
            }
            else
            {
                DVR_PLUGIN_ERROR(("System string handle null"));
            }
            gsa_search_result->elem.dvr_info.locator.type = GSA_LOCATOR_TYPE_PROGRAM_ID;
            gsa_search_result->elem.dvr_info.locator.locator.int_id = program_id;
            gsa_search_result->elem.dvr_info.dvr_flag = temp_flags;
            gsa_search_result->elem.dvr_info.series_id = series_id;
            gsa_search_result->elem.dvr_info.genre = genre;
            gsa_search_result->elem.dvr_info.sub_genre = subgenre;
            gsa_search_result->elem.dvr_info.parental_rating = (XUCHAR)rating;
            gsa_search_result->elem.dvr_info.content = context;
            gsa_search_result->elem.dvr_info.extended_info = extended_info;
            gsa_search_result->elem.dvr_info.season_num  = season_num;
            gsa_search_result->elem.dvr_info.episode_num = episode_num;
            /*create content identifier with Program ID: good enough for DVR item*/
            pcdb_status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL, CU_CONTENT_TYPE_PVR, &program_id,
                                            gsa_search_result->content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        }
    }

    XDEBUG_EXIT_POINT;
    if(X_OK != pcdb_status)
    {
        GSA_API_DestroyResultElement(*gsa_result_element,
                        GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);
        *gsa_result_element = NULL;
    }

    DVR_PLUGIN_EXIT(pcdb_status);
    return pcdb_status;
}
PRVFUNC XSTATUS GenerateParentGroupID(PCDB_SESSION_HANDLE search_handle, XPROGRAM_ID program_id,
    GSA_RESULT_EXT_FIELD_PARAMETER_BAG * extended_info)
{
    XUCHAR group_id_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
    XSTATUS               status    = X_OK;
    XULONG                series_id = 0;
    XULONG                signup_id = 0;
    XULONG                group_id = 0;
    XULONG                booking_source = 0;
    CU_GROUP_CONTENT_REF  content_ref = {0};
    GSA_PARAMETER_BAG_PARAMETER param = {0};
    uint8_t               parent_group_id_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    GSA_API_STATUS        api_status = GSA_API_STATUS_NOT_OK;

    DVR_PLUGIN_ENTER("GenerateParentGroupID");

    status = PCDB_GetPropLong(search_handle, program_id, E_PCDB_PROP_SERIES_ID,
                                                                &series_id);
    status = PCDB_GetPropLong(search_handle, program_id, E_PCDB_PROP_BOOKING_SOURCE,
                                                            (XULONG*) &booking_source);
    status = PCDB_GetPropLong(search_handle, program_id, E_PCDB_PROP_GROUP_SET_ID,
                                                                &group_id);
    /* CQ:CSCuy05047:Currently played back XPUsh event does not highlight
        In case of XPUSH events, Signup id should not be filled, if group id is valid. If signup id is also filled along with groupid, 
        then group content identifier won't be unique, since we always consider signup id of the first child and signup id of the
        child may be different as grouping is done based on Group Name. */
#ifdef FEATURE_SERIES_NAME_GROUP
    if ((INVALID_GROUP_ID != group_id) && (PCDB_BOOKING_SOURCE_PUSH_SIGNUP == booking_source))
    {
        signup_id = 0;
    }
    else
#endif
    {
        status = PCDB_GetPropLong(search_handle, program_id, E_PCDB_PROP_SIGNUP_ID, &signup_id);
    }

    sprintf(group_id_str, "%s%lu", GROUP_ID_PREFIX, group_id);
    content_ref.series_id   = &series_id;
    content_ref.signup_id   = &signup_id;
    content_ref.program_id  = NULL;
    content_ref.group_id  = group_id_str;

    DVR_PLUGIN_INFO(("group_id %u program_id %u signup_id %u series_id %u", group_id, program_id, signup_id, series_id));


    status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL, CU_CONTENT_TYPE_GROUP,
                &content_ref, parent_group_id_str, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    param.validity = GSA_PARAMETER_VALID;
    param.sources  = GSA_SEARCH_SOURCE_DVR;
    param.data.string_data.string.plain_string.pString = NULL;
    param.data.string_data.string_type = GSA_STRING_TYPE_PLAIN_STRING;
    param.data.string_data.string.plain_string.pString = parent_group_id_str;
    param.data.string_data.string.plain_string.string_len = strlen((char *)parent_group_id_str);
    param.type = GSA_PARAM_TYPE_PARENT_GROUP_ID;
    api_status = GSA_PARAMMGR_API_ParameterBagSetParameter( *extended_info,
                                                            &param,
                                                            1 );
    if(GSA_API_STATUS_OK != api_status)
    {
        status = X_ERROR;
    }

    DVR_PLUGIN_EXIT(status);
    return status;
}
/**
 * Function Name : DVR_PLUGIN_Prv_RetrieveAutoCompResultInfo
 * @brief        : Retrieve each element to fill up GSA search result element
 *
 **/
PRVFUNC XSTATUS DVR_PLUGIN_Prv_RetrieveAutoCompResultInfo(PCDB_SESSION_HANDLE search_handle,
                                                   GSA_AUTOCOMPLETE_RESULT_ELEMENT**  auto_comp_res_element,
                                                   XPROGRAM_ID                        program_id,
                                                   GSA_AUTOCOMPLETE_CTX_DATA*         ctx_data)
{
    XSTATUS                             pcdb_status = X_ERROR;
    XUCHAR                              stream_definition;
    XULONG                              booking_type;
    XULONG                              booking_source;
    GSA_AUTOCOMPLETE_RESULT_ELEMENT*    auto_comp_res = NULL;

    DVR_PLUGIN_ENTER("DVR_PLUGIN_Prv_RetrieveAutoCompResultInfo");

    DVR_PLUGIN_INFO(("Search Handle = 0x%8x", search_handle));
    ctx_data = ctx_data;

    *auto_comp_res_element  = (GSA_AUTOCOMPLETE_RESULT_ELEMENT*)GSA_API_GetResultElement(
                                            GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);
    DVR_PLUGIN_CHECK_ERROR((*auto_comp_res_element != NULL), pcdb_status, XSTATUS_PCDB_OUT_OF_MEMORY);

    auto_comp_res = *auto_comp_res_element;
    memset(auto_comp_res, 0, sizeof(GSA_AUTOCOMPLETE_RESULT_ELEMENT));

    /*Set result source and No Of results*/
    auto_comp_res->result_source = GSA_SEARCH_SOURCE_DVR;
    auto_comp_res->nb_results = 1;

    pcdb_status = PCDB_StartRetriveResultForProgId (search_handle,
                                    program_id, PCDB_CALLBACK_TYPE_PCDB_CONTEX);
    if(X_OK == pcdb_status)
    {
        /*Set result String Type and init to NULL*/
        auto_comp_res->result_name.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        auto_comp_res->result_name.string.system_string = SYSTEMSTRING_NULL_HANDLE;
#ifdef PCDB_PROPERTY_EVENT_NAME
        pcdb_status = PCDB_GetPropString(search_handle,
                                         program_id,
                                         E_PCDB_PROP_EVENT_NAME,
                                         (PCDB_STRING_DATA*)&auto_comp_res->result_name);
#else
        pcdb_status = PCDB_GetPropString(search_handle,
                                         program_id,
                                         E_PCDB_PROP_SUGGESSION_STRING,
                                         (PCDB_STRING_DATA*)&auto_comp_res->result_name);
#endif
        pcdb_status = PCDB_GetPropLong(search_handle, program_id,
                    E_PCDB_PROP_BOOKING_TYPE, &booking_type);
        pcdb_status = PCDB_GetPropChar(search_handle, program_id,
                    E_PCDB_PROP_STREAM_DEFINITION_TYPE, &stream_definition);
        pcdb_status = PCDB_GetPropLong(search_handle, program_id,
                    E_PCDB_PROP_BOOKING_SOURCE, &booking_source);

        auto_comp_res->result_attributes = 0;
        if(PCDB_BOOK_TYPE_DOWNLOAD == booking_type)
        {
            auto_comp_res->result_attributes |= GSA_RESULT_ATTRIB_PDL;
        }
        else if(PCDB_BOOK_TYPE_RECORDING == booking_type)
        {
            if(PCDB_BOOKING_SOURCE_PUSH_SIGNUP == booking_source)
            {
                auto_comp_res->result_attributes |= GSA_RESULT_ATTRIB_PUSH;
            }
            else if(PCDB_BOOKING_SOURCE_SERIES_SIGNUP == booking_source)
            {
                auto_comp_res->result_attributes |= GSA_RESULT_ATTRIB_SERIES;
            }
            else
            {
                auto_comp_res->result_attributes |= GSA_RESULT_ATTRIB_USER_RECORED;
            }
        }

        auto_comp_res->result_attributes |=
              (stream_definition == XSTREAM_DEFINITION_TYPE_VIDEO_3D)? GSA_RESULT_ATTRIB_3D :
              (stream_definition == XSTREAM_DEFINITION_TYPE_VIDEO_HD)? GSA_RESULT_ATTRIB_HD :
	       (stream_definition == XSTREAM_DEFINITION_TYPE_VIDEO_UHD_4K)? GSA_RESULT_ATTRIB_UHD_4K :
                                                              GSA_RESULT_ATTRIB_SD;

        pcdb_status = PCDB_StopRetriveResultForProgId(search_handle,
                                program_id, PCDB_CALLBACK_TYPE_PCDB_CONTEX);
    }

    XDEBUG_EXIT_POINT;
    if(X_OK != pcdb_status)
    {
        GSA_API_DestroyResultElement(*auto_comp_res_element,
                        GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);
        *auto_comp_res_element = NULL;
    }

    DVR_PLUGIN_EXIT(pcdb_status);
    return pcdb_status;
}


PRVFUNC XSTATUS DVR_PLUGIN_RetrieveExtendedInfo(PCDB_SESSION_HANDLE search_handle,
                                                 GSA_RESULT_ELEMENT_TYPE result_type,
                                                 XPROGRAM_ID program_id,
                                                 GSA_RESULT_EXT_FIELD_PARAMETER_BAG * extended_info)
{
    GSA_API_STATUS              api_status;
    XSTATUS                     pcdb_status = X_OK;
    GSA_PARAMETER_BAG_PARAMETER param;
    XULONG                      i = 0;
    GSA_EXTENDED_RESULT_STRUCT* ext_res_info = NULL;
    XULONG                      parm_count = 0;
    GSA_EXTENDED_RESULT_STRUCT  dvr_ext_info_data[] = {
            {GSA_PARAM_TYPE_SCHEDULED_START_TIME,
             E_PCDB_PROP_START_TIME,  PCDB_GSA_PLUGIN_DATA_TYPE_ULONG},
            {GSA_PARAM_TYPE_SCHEDULED_DURATION,
             E_PCDB_PROP_DURATION,  PCDB_GSA_PLUGIN_DATA_TYPE_ULONG},
             /*This will be uncommented when GSA delivers added param "GSA_PARAM_TYPE_EXPIRATION_TIME"*/
            {GSA_PARAM_TYPE_EXPIRATION_TIME,
             E_PCDB_PROP_EXPIRATION_TIME,  PCDB_GSA_PLUGIN_DATA_TYPE_ULONG},
            {GSA_PARAM_TYPE_CHANNEL_NAME,
            E_PCDB_PROP_CHANNEL_NAME,  PCDB_GSA_PLUGIN_DATA_TYPE_STRING},
            {GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER,
            E_PCDB_PROP_LOGICAL_CHANNEL,  PCDB_GSA_PLUGIN_DATA_TYPE_USHORT},
            {GSA_PARAM_TYPE_CONTENT_VIEWED_FLAG,
            E_PCDB_PROP_VIEWED, PCDB_GSA_PLUGIN_DATA_TYPE_BOOL},
            {GSA_PARAM_TYPE_RECORD_STATUS,
            E_PCDB_PROP_RECORD_STATUS, PCDB_GSA_PLUGIN_DATA_TYPE_ULONG},
            {GSA_PARAM_TYPE_PLAYBACK_STATE,
            E_PCDB_PROP_PDL_IS_PLAYBACK_RECOMMENDED, PCDB_GSA_PLUGIN_DATA_TYPE_ULONG},
            {GSA_PARAM_TYPE_PURCHASED_OFFER_TYPE,
            E_PCDB_PROP_OFFER_TYPE, PCDB_GSA_PLUGIN_DATA_TYPE_ULONG}
    };
    GSA_EXTENDED_RESULT_STRUCT  grp_ext_info_data[] = {
            {GSA_PARAM_TYPE_SCHEDULED_START_TIME,
            E_PCDB_PROP_START_TIME,  PCDB_GSA_PLUGIN_DATA_TYPE_ULONG},
            {GSA_PARAM_TYPE_CHANNEL_NAME,
            E_PCDB_PROP_CHANNEL_NAME,  PCDB_GSA_PLUGIN_DATA_TYPE_STRING},
            {GSA_PARAM_TYPE_DVR_BOOKING_TYPE,
            E_PCDB_PROP_BOOKING_TYPE,  PCDB_GSA_PLUGIN_DATA_TYPE_ULONG},
            {GSA_PARAM_TYPE_DVR_BOOKING_MODE,
            E_PCDB_PROP_BASE_BOOKING_TYPE,  PCDB_GSA_PLUGIN_DATA_TYPE_ULONG},
            {GSA_PARAM_TYPE_DVR_BOOKING_SOURCE,
            E_PCDB_PROP_BOOKING_SOURCE,  PCDB_GSA_PLUGIN_DATA_TYPE_ULONG},
            {GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER,
            E_PCDB_PROP_LOGICAL_CHANNEL,  PCDB_GSA_PLUGIN_DATA_TYPE_USHORT},
            /*This will be uncommented when GSA delivers added param "GSA_PARAM_TYPE_EXPIRATION_TIME"*/
            {GSA_PARAM_TYPE_EXPIRATION_TIME,
            E_PCDB_PROP_EXPIRATION_TIME,  PCDB_GSA_PLUGIN_DATA_TYPE_ULONG},
            {GSA_PARAM_TYPE_DVR_KEEP_FLAG,
            E_PCDB_PROP_KEEP, PCDB_GSA_PLUGIN_DATA_TYPE_BOOL},
            {GSA_PARAM_TYPE_CONTENT_VIEWED_FLAG,
            E_PCDB_PROP_VIEWED, PCDB_GSA_PLUGIN_DATA_TYPE_BOOL},
            {GSA_PARAM_TYPE_DISK_ESTIMATED_SIZE,
            E_PCDB_PROP_DISK_ESTIMATED_SIZE, PCDB_GSA_PLUGIN_DATA_TYPE_ULONG},
            /*GSA_PARAM_TYPE_AUDIO_TYPE-- not supported in PCDB*/
            {GSA_PARAM_TYPE_SERVICE_TYPE,/*not set properly by engine*/
            E_PCDB_PROP_SERVICE_TYPE, PCDB_GSA_PLUGIN_DATA_TYPE_ULONG},
            {GSA_PARAM_TYPE_PDL_DOWNLOAD_STATUS,
            E_PCDB_PROP_PDL_DOWNLOAD_STATUS, PCDB_GSA_PLUGIN_DATA_TYPE_ULONG},
            {GSA_PARAM_TYPE_DVR_REMINDER_STATUS,
            E_PCDB_PROP_REMINDER_STATUS, PCDB_GSA_PLUGIN_DATA_TYPE_ULONG},
            {GSA_PARAM_TYPE_CONTENT_CLASSIFICATION_TYPE,
            E_PCDB_PROP_PDL_CONTENT_TYPE, PCDB_GSA_PLUGIN_DATA_TYPE_ULONG},
            {GSA_PARAM_TYPE_DVR_SIGNUP_RETENTION_FLAG,
            E_PCDB_PROP_SIGNUP_BOOKING_SAVE, PCDB_GSA_PLUGIN_DATA_TYPE_BOOL},
            {GSA_PARAM_TYPE_PURCHASED_OFFER_TYPE,
            E_PCDB_PROP_OFFER_TYPE, PCDB_GSA_PLUGIN_DATA_TYPE_ULONG},
            /*This will be uncommented when GSA delivers added param "GSA_PARAM_TYPE_RECORDED_DURATION"*/
#if 0
            {GSA_PARAM_TYPE_RECORDED_DURATION,
            E_PCDB_PROP_DURATION_REAL,  PCDB_GSA_PLUGIN_DATA_TYPE_ULONG}
#endif
    };

    DVR_PLUGIN_ENTER("DVR_PLUGIN_RetrieveExtendedInfo");

    DVR_PLUGIN_INFO(("Search Handle = 0x%8x", search_handle));

    api_status = GSA_PARAMMGR_API_ParameterBagCreateEx(extended_info, GSA_PARAMBAG_TYPE_RESULT_EXT_FIELD);
    if(GSA_API_STATUS_OK != api_status)
    {
        DVR_PLUGIN_INFO(("Creating Extended ParamBag failed"));
        pcdb_status = X_ERROR;
    }
    else
    {
        if(GSA_RESULT_ELEM_TYPE_GROUP_CONTENT == result_type)
        {
            param.validity                   = GSA_PARAMETER_VALID;
            param.sources                    = GSA_SEARCH_SOURCE_GROUP;
            ext_res_info                         = grp_ext_info_data;
            parm_count                       = NUM_ELEMS(grp_ext_info_data);
        }
        else /*if(GSA_RESULT_ELEM_TYPE_DVR_EVENT == result_type)   {*/
        {
            param.validity                   = GSA_PARAMETER_VALID;
            param.sources                    = GSA_SEARCH_SOURCE_DVR;
            ext_res_info                         = dvr_ext_info_data;
            parm_count                       = NUM_ELEMS(dvr_ext_info_data);
        }
        /* GSA_PARAM_TYPE_CHANNEL_NAME*/
        for(i=0; i<parm_count;i++)
        {
            param.type                       = ext_res_info->gsa_param;
            param.data.int_value             = 0U;
            switch(ext_res_info->dType)
            {
/*lint -e740 */
                case PCDB_GSA_PLUGIN_DATA_TYPE_CHAR:
                    pcdb_status = PCDB_GetPropChar(search_handle, program_id, ext_res_info->pcdb_param,
                                                (XUCHAR*)(&(param.data.int_value)));
                    if(XSTATUS_OK == pcdb_status)
                    {
                        api_status = GSA_PARAMMGR_API_ParameterBagSetParameter( *extended_info,
                                                                                &param,
                                                                                1 );
                        if(GSA_API_STATUS_OK != api_status)
                        {
                            DVR_PLUGIN_INFO((
                                "GSA_PARAMMGR_API_ParameterBagSetParameter Set %lu failed", i));
                            pcdb_status = X_ERROR;
                        }
                    }
                    else
                    {
                        DVR_PLUGIN_INFO(("PCDB get failed"));
                    }
                    break;
                case PCDB_GSA_PLUGIN_DATA_TYPE_USHORT:
                    pcdb_status = PCDB_GetPropShort(search_handle, program_id, ext_res_info->pcdb_param,
                                                (XUSHORT*)(&(param.data.int_value)) );
                    if(XSTATUS_OK == pcdb_status)
                    {
                        api_status = GSA_PARAMMGR_API_ParameterBagSetParameter( *extended_info,
                                                                                &param,
                                                                                1 );
                        if(GSA_API_STATUS_OK != api_status)
                        {
                            DVR_PLUGIN_INFO((
                                "GSA_PARAMMGR_API_ParameterBagSetParameter Set %lu failed", i));
                            pcdb_status = X_ERROR;
                        }
                    }
                    else
                    {
                        DVR_PLUGIN_INFO(("PCDB get failed"));
                    }
                    break;
                case PCDB_GSA_PLUGIN_DATA_TYPE_ULONG:
                    pcdb_status = PCDB_GetPropLong(search_handle, program_id, ext_res_info->pcdb_param,
                                                (XULONG*)(&(param.data.int_value)) );
                    if(XSTATUS_OK == pcdb_status)
                    {
                        api_status = GSA_PARAMMGR_API_ParameterBagSetParameter( *extended_info,
                                                                                &param,
                                                                                1 );
                        if(GSA_API_STATUS_OK != api_status)
                        {
                            DVR_PLUGIN_INFO((
                                "GSA_PARAMMGR_API_ParameterBagSetParameter Set %lu failed", i));
                            pcdb_status = X_ERROR;
                        }
                    }
                    else
                    {
                        DVR_PLUGIN_INFO(("PCDB get failed"));
                    }
                    break;
                case PCDB_GSA_PLUGIN_DATA_TYPE_BOOL:
                    pcdb_status = PCDB_GetPropBool(search_handle, program_id, ext_res_info->pcdb_param,
                                                (XBOOL*)(&(param.data.int_value)) );
                    if(XSTATUS_OK == pcdb_status)  {
                        api_status = GSA_PARAMMGR_API_ParameterBagSetParameter( *extended_info,
                                                                                &param,
                                                                                1 );
                        if(GSA_API_STATUS_OK != api_status)
                        {
                            DVR_PLUGIN_INFO((
                                "GSA_PARAMMGR_API_ParameterBagSetParameter Set %lu failed", i));
                            pcdb_status = X_ERROR;
                        }
                    }
                    else {
                        DVR_PLUGIN_INFO(("PCDB get failed"));
                    }
                    break;

                case PCDB_GSA_PLUGIN_DATA_TYPE_STRING:
                    param.data.string_data.string_type = PCDB_STRING_TYPE_SYSTEM_STRING;
                    pcdb_status = PCDB_GetPropString(search_handle, program_id, ext_res_info->pcdb_param,
                                                (PCDB_STRING_DATA*)(&(param.data.string_data)) );
                    if(XSTATUS_OK == pcdb_status)
                    {
                        api_status = GSA_PARAMMGR_API_ParameterBagSetParameter( *extended_info,
                                                                                &param,
                                                                                1U );
                        if(GSA_API_STATUS_OK != api_status)
                        {
                            DVR_PLUGIN_INFO((
                                "GSA_PARAMMGR_API_ParameterBagSetParameter Set %lu failed", i));
                            pcdb_status = X_ERROR;
                        }

                        if((GSA_STRING_TYPE_SYSTEM_STRING == param.data.string_data.string_type) &&
                           (SYSTEMSTRING_NULL_HANDLE != param.data.string_data.string.system_string))
                        {
                            (void)DVR_PLUGIN_UtilsDestroySystemString((PCDB_SYSTEM_STRING *)&(param.data.string_data.string.system_string));
                            param.data.string_data.string.system_string = SYSTEMSTRING_NULL_HANDLE;
                            param.data.string_data.string_type = GSA_STRING_TYPE_UNDEF;
                        }
                        /**
                        * Plain-string free-ing should be handled. PCDB would be giving memory from it's pool
                        * and GSA would have deep-copied it. So there should be some mechanism to free the pointer.
                        * this mechanism is not present at the moment as PCDB allocates from it's own pool and
                        * DVR plugin has no context to free the memory allocated.
                        */
                    }
                    else
                    {
                        DVR_PLUGIN_INFO(( "PCDB get failed"));
                    }
                    break;

                case PCDB_GSA_PLUGIN_DATA_TYPE_DATA:
                case PCDB_GSA_PLUGIN_DATA_TYPE_INVALID:
                case PCDB_GSA_PLUGIN_DATA_TYPE_LAST:
                default:
                    break;
            }
            ext_res_info++;
        }
    }
/*lint +e740 */

    DVR_PLUGIN_EXIT(pcdb_status);
    return pcdb_status;
}
/*lint +e717 */
/*lint +e801 */
/*lint +e611 */
/*lint +e64 */
/*lint +e641 */

