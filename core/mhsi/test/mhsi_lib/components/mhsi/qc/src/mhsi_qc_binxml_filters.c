/*****************************************************************************
*  Copyright (c) 2013  : CISCO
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
*  Task/Module Name            : Binxml Filters.
*  File Name                   : mhsi_qc_binxml_filters.c
*  Author                      : Shreyas R
*  Originated                  : 1/07/2013
*
*  Description                 : This source file contains the implementation
*                                to perform filtering on binxml fields.
*
******************************************************************************/

/* ANSI Includes */
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

/* CMCF Includes */
#include "system_common.h"
#include "systemutil_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "diag_log.h"

/* API Includes  */
#include "binxml_api.h"
#include "apimhsi.h"
#include "dbengine_api.h"

/* MHSI Includes */
#include "mhsi_internal.h"
#include "mhsi_memman.h"
#include "mhsi_cfg.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_qc_internal.h"
#include "mhsi_qc_iftocc.h"
#include "mhsi_log.h"
#include "mhsi_qc_binxml_hlpr.h"
#include "mhsi_qc_binxml_filters.h"

/******************************************************************************
#############################################################
#                              Typedefs & Data Structures.                     #
#############################################################
******************************************************************************/

typedef bool (*MHSI_QC_BXFL_OBJECT_CHECK_FILTERS)(const MHSI_QC_IN_PARAM_BAG_LIST *param_list);

typedef MHSI_INT_STATUS (*MHSI_QC_BXFL_OBJECT_APPLY_FILTERS) (const void                *decoded_fields,
                                                              MHSI_QC_IN_PARAM_BAG_LIST *param_list,
                                                              bool                      *is_match);

typedef bool (*MHSI_QC_BXFL_CONTENT_PROPERTY_MATCH)(const MHSI_QC_CONTENT_SCHEMA_FIELDS   *content_fields,
                                                    const MHSI_QC_IN_PARAM_INFO           *parsed_params,
                                                    const MHSI_API_IN_PARAM_BAG_PARAMETER *filter_param);

typedef struct MHSI_QC_BXFL_CHECK_FILTER_NODE_TAG
{
    MHSI_QC_BINXML_FILTER_OBJECT_TYPE type;
    MHSI_QC_BXFL_OBJECT_CHECK_FILTERS is_filter_set;
}MHSI_QC_BXFL_CHECK_FILTER_NODE;

typedef struct MHSI_QC_BXFL_OBJECT_FILTER_NODE_TAG
{
    MHSI_QC_BINXML_FILTER_OBJECT_TYPE type;
    MHSI_QC_BXFL_OBJECT_APPLY_FILTERS  apply;
}MHSI_QC_BXFL_OBJECT_FILTER_NODE;


typedef struct MHSI_QC_BXFL_CONTENT_PROPERTY_FILTER_NODE_TAG
{
    MHSI_API_IN_PARAM_TYPE type;
    MHSI_QC_BXFL_CONTENT_PROPERTY_MATCH match;
}MHSI_QC_BXFL_CONTENT_PROPERTY_FILTER_NODE;

/******************************************************************************
##############################################################
#                         Local Function prototypes.                          #
##############################################################
******************************************************************************/
static bool MHSI_QC_BXFL_Content_CheckFilters(const MHSI_QC_IN_PARAM_BAG_LIST *param_list);

static MHSI_INT_STATUS MHSI_QC_BXFL_Content_ApplyFilters(const void                  *decoded_fields,
                                                         MHSI_QC_IN_PARAM_BAG_LIST   *param_list,
                                                         bool                        *is_match);

static bool MHSI_QC_BXFL_Content_MatchAdultFilter(const MHSI_QC_CONTENT_SCHEMA_FIELDS   *content_fields,
                                                  const MHSI_QC_IN_PARAM_INFO           *parsed_params,
                                                  const MHSI_API_IN_PARAM_BAG_PARAMETER *filter_param);

/******************************************************************************
##############################################################
#                         File scope variables                                 #
##############################################################
******************************************************************************/

static MHSI_QC_BXFL_CHECK_FILTER_NODE f_mhsi_qc_bxfl_check_filter_nodes[] =
{
    {
        MHSI_QC_BINXML_FILTER_OBJECT_TYPE_START,
        NULL
    },
    {
        MHSI_QC_BINXML_FILTER_OBJECT_TYPE_SERVICE,
        NULL
    },
    {
        MHSI_QC_BINXML_FILTER_OBJECT_TYPE_EVENT,
        NULL
    },
    {
        MHSI_QC_BINXML_FILTER_OBJECT_TYPE_CONTENT,
        MHSI_QC_BXFL_Content_CheckFilters
    },
    {
        MHSI_QC_BINXML_FILTER_OBJECT_TYPE_END,
        NULL
    }
};

static MHSI_QC_BXFL_OBJECT_FILTER_NODE f_mhsi_qc_bxfl_object_filter_nodes[] =
{
    {
        MHSI_QC_BINXML_FILTER_OBJECT_TYPE_START,
        NULL
    },
    {
        MHSI_QC_BINXML_FILTER_OBJECT_TYPE_SERVICE,
        NULL
    },
    {
        MHSI_QC_BINXML_FILTER_OBJECT_TYPE_EVENT,
        NULL
    },
    {
        MHSI_QC_BINXML_FILTER_OBJECT_TYPE_CONTENT,
        MHSI_QC_BXFL_Content_ApplyFilters
    },
    {
        MHSI_QC_BINXML_FILTER_OBJECT_TYPE_END,
        NULL
    }
};


/******************************************************************************
##############################################################
#                               Content Binxml Object                         #
##############################################################
******************************************************************************/

static MHSI_QC_BXFL_CONTENT_PROPERTY_FILTER_NODE f_mhsi_qc_bxfl_content_prop_filt_nodes[] =
{
    {
        MHSI_API_IN_PARAM_TYPE_I_EVENT_IS_ADULT,
        MHSI_QC_BXFL_Content_MatchAdultFilter
    }
};

static bool MHSI_QC_BXFL_Content_MatchAdultFilter(const MHSI_QC_CONTENT_SCHEMA_FIELDS   *content_fields,
                                                  const MHSI_QC_IN_PARAM_INFO           *parsed_params,
                                                  const MHSI_API_IN_PARAM_BAG_PARAMETER *filter_param)
{
    bool is_match = false;
    bool is_event_adult = true;
    int32_t loop_index = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_BXFL_Content_MatchAdultFilter");
    MHSI_LOG_FN_ENTRY();

    if(MHSI_QC_INVALID_INDEX == content_fields->rating_index)
    {
        /* if no parental rating, consider event as non-adult */
        is_event_adult = false;
    }
    else
    {
        for (loop_index = 0;
             ( loop_index <= content_fields->rating_index ) &&
             ( loop_index < MHSI_QC_MAX_IMPRINTED_COUNTRIES );
             ++loop_index )
        {
            if(MHSI_QC_StringNICompare( parsed_params->iso_country,
                        content_fields->par_rating[loop_index].country,
                        MHSI_API_ISO_COUNTRY_CODE_LENGTH))
            {
                /* if country code matches, get adult from parental rating structure */
                is_event_adult = false;
                if(true == MHSI_QC_IS_CONTENT_ADULT(content_fields->par_rating[loop_index].adult))
                {
                    is_event_adult = true;
                }

                MHSI_QC_LOG_INFO1(("Adult prop at indx %d = %d",
                                   loop_index,
                                   is_event_adult));

                break;
            }
        }

        /* if country doesn't match, consider event as non-adult */
        if((loop_index == MHSI_QC_MAX_IMPRINTED_COUNTRIES) ||
           (loop_index > content_fields->rating_index))
        {
            is_event_adult = false;
        }
    }

    MHSI_QC_LOG_INFO1(("event is adult = %s", (is_event_adult)?"TRUE":"FALSE"));
    MHSI_QC_LOG_INFO1(("OPERATOR = %d",filter_param->operator));
    is_match = (is_event_adult == (filter_param->operator == MHSI_API_PARAMETER_OPERATOR_EQUAL_TO));

    MHSI_QC_LOG_FN_EXIT(is_match);
    return is_match;
}


static MHSI_QC_BXFL_CONTENT_PROPERTY_FILTER_NODE* MHSI_QC_BXFL_Content_GetPropFilter(MHSI_API_IN_PARAM_TYPE param_type)
{
    uint32_t i;
    MHSI_QC_BXFL_CONTENT_PROPERTY_FILTER_NODE *prop_filter = NULL;

    for(i = 0U; i < MHSI_NUM_ARRAY_ELEM(f_mhsi_qc_bxfl_content_prop_filt_nodes); i++)
    {
        if(f_mhsi_qc_bxfl_content_prop_filt_nodes[i].type == param_type)
        {
            prop_filter = &(f_mhsi_qc_bxfl_content_prop_filt_nodes[i]);
            break;
        }
    }

    return prop_filter;
}

static bool MHSI_QC_BXFL_Content_CheckFilters(const MHSI_QC_IN_PARAM_BAG_LIST *param_list)
{
    uint32_t ii;
    bool is_content_filter_set = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_BXFL_Content_CheckFilters");
    MHSI_LOG_FN_ENTRY();

    for(ii = 0U; ii < param_list->num_params; ii++)
    {
        if(true == MHSI_QC_IS_CONTENT_BINXML_FILTER(param_list->param_bags[ii].param_type))
        {
            is_content_filter_set = true;
            MHSI_QC_LOG_INFO1(("Found Content Binxml filter %d at %d",
                               param_list->param_bags[ii].param_type,
                               ii));
            break;
        }
    }

    MHSI_QC_LOG_FN_EXIT(is_content_filter_set);
    return is_content_filter_set;
}


/*******************************************************************************
* Function Name: MHSI_QC_BXFL_Content_ApplyFilters
*******************************************************************************/
/*!
* @brief
*
* @param[] content_fields
* @param[] param_list
* @param[] is_match
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_BXFL_Content_ApplyFilters(const void                  *decoded_fields,
                                                         MHSI_QC_IN_PARAM_BAG_LIST   *param_list,
                                                         bool                        *is_match)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    uint32_t i = 0;
    MHSI_QC_BXFL_CONTENT_PROPERTY_FILTER_NODE *content_filter_node = NULL;
    const MHSI_QC_CONTENT_SCHEMA_FIELDS *content_fields = (MHSI_QC_CONTENT_SCHEMA_FIELDS*)decoded_fields;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_BXFL_Content_ApplyFilters");
    MHSI_LOG_FN_ENTRY();

    *is_match = false;

    if(0U == param_list->parsed_params->param_bit_info)
    {
        MHSI_QC_LOG_INFO1(("Parse input param bags."));
        status = MHSI_QC_ParseInputParamBag((param_list->parsed_params),
                                            param_list->param_bags,
                                            (uint8_t)param_list->num_params);
        if(MHSI_INT_STATUS_OK != status)
       {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ParseInputParamBag FAILED"));
        }
    }

    if(MHSI_INT_STATUS_OK == status)
    {
        for(i = 0U; i < param_list->num_params; i++)
        {
            if(true == MHSI_QC_IS_CONTENT_BINXML_FILTER(param_list->param_bags[i].param_type))
            {
                MHSI_QC_LOG_INFO1(("Matching content filter of type %d",
                                   param_list->param_bags[i].param_type));

                content_filter_node = MHSI_QC_BXFL_Content_GetPropFilter(param_list->param_bags[i].param_type);

                if(NULL == content_filter_node)
                {
                    MHSI_QC_LOG_ERROR(("Content filtering not supported for filter type %d",
                                       param_list->param_bags[i].param_type));
                }
                else
                {
                    *is_match = content_filter_node->match(content_fields,
                                                           param_list->parsed_params,
                                                           &(param_list->param_bags[i]));
                    if(false == *is_match)
                    {
                        break;
                    }
                }
            }
        }
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/******************************************************************************
##############################################################
#                               Generic object methods                        #
##############################################################
******************************************************************************/


static MHSI_QC_BXFL_CHECK_FILTER_NODE* MHSI_QC_BXFL_Filter_GetCheckNode(MHSI_QC_BINXML_FILTER_OBJECT_TYPE type)
{
    return (&f_mhsi_qc_bxfl_check_filter_nodes[type]);
}

static MHSI_QC_BXFL_OBJECT_FILTER_NODE* MHSI_QC_BXFL_Filter_GetObjectNode(MHSI_QC_BINXML_FILTER_OBJECT_TYPE binxml_fields_type)
{
    return (&f_mhsi_qc_bxfl_object_filter_nodes[binxml_fields_type]);
}


/******************************************************************************
##############################################################
#                               PUBLIC FUNCTIONS                              #
##############################################################
******************************************************************************/

/*******************************************************************************
* Function Name: MHSI_QC_BinxmlFilter_MatchFilters
*******************************************************************************/
/*!
* @brief    Match filter values with object properties.
*
* @param[in] object_type     The type of object for which filters have to be matched
* @param[in] decoded_fields  The decoded binxml fields of that object type.
* @param[in,out] param_list  The list of input filters.
* @param[out] is_match       true only if all filters match.
*                            false otherwise.
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*            MHSI_INT_STATUS_NOT_OK - Otherwise.
*******************************************************************************/
MHSI_INT_STATUS MHSI_QC_BinxmlFilter_MatchFilters(MHSI_QC_BINXML_FILTER_OBJECT_TYPE  object_type,
                                                  const void                        *decoded_fields,
                                                  MHSI_QC_IN_PARAM_BAG_LIST         *param_list,
                                                  bool                              *is_match)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_BXFL_OBJECT_FILTER_NODE *filter_node = NULL;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_BinxmlFilter_MatchFilters");
    MHSI_LOG_FN_ENTRY();

    param_list = param_list;
    is_match = is_match;

    filter_node = MHSI_QC_BXFL_Filter_GetObjectNode(object_type);

    MHSI_QC_LOG_INFO1(("Applying binxml filters for type %d", object_type));

    status = filter_node->apply(decoded_fields,
                                param_list,
                                is_match);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
* Function Name: MHSI_QC_BinxmlFilter_IsBinxmlFilterSet
*******************************************************************************/
/*!
* @brief     Check if binxml fields related filters are set.
*
* @param[in] filter_type   The type for which filters are to be checked for.
* @param[in] param_list    The list of input filters.
*
* @retval    true if filters of 'filter_type' are set.
*            false otherwise.
*******************************************************************************/
bool MHSI_QC_BinxmlFilter_IsBinxmlFilterSet(MHSI_QC_BINXML_FILTER_OBJECT_TYPE filter_type,
                                            const MHSI_QC_IN_PARAM_BAG_LIST *param_list)
{
    bool binxml_filter_set = false;
    MHSI_QC_BXFL_CHECK_FILTER_NODE *check_node;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_BinxmlFilter_IsBinxmlFilterSet");
    MHSI_LOG_FN_ENTRY();

    check_node = MHSI_QC_BXFL_Filter_GetCheckNode(filter_type);

    binxml_filter_set = check_node->is_filter_set(param_list);

    MHSI_QC_LOG_FN_EXIT(binxml_filter_set);
    return binxml_filter_set;
}


