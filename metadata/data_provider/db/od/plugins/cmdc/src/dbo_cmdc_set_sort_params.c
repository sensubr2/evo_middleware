/*****************************************************************************
*  Copyright (c) 2014  : CISCO Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Evolution Metadata Program
*  Task/Module Name    : Data provider
*  File Name           : dbo_cmdc_set_sort_params.c
*  Author              : Dilip Kumar
*  Creation Date       :
*
*  Description         : Implementation of CMDC Sort Param setting functions.
*
******************************************************************************/
/**
 * include files
 */
#include "type.h"
#include "system_common.h"
#include "sqlite3.h"
#include "xtvtypes.h"

/* API40 Includes */
#include "apitype.h"
#include "memcfg.h"
#include "locator.h"
#include "gsa.h"
#include "gs_common.h"
#include "diag_log.h"
#include "cmdc_api_pb.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"

#include "dp_api.h"
#include "dbo_cmdc_log.h"
#include "dp_db_planner.h"
#include "dbo_plugin_if.h"
#include "dbo_search.h"
#include "dbo_cmdc_task.h"
#include "dbo_cmdc_search.h"


/*************************************** TODO **********************************
1) Following sorts needs to be realized.
 GSA_RESULT_SORT_FIELD_RESULT_SOURCE - no source ordering needed in evolution as of today.
 GSA_RESULT_SORT_FIELD_RELEVANCY - relevancy sorting not needed in evolution as of today.

2) GSA_RESULT_SORT_FIELD_RESULT_NAME sort field realization.
   Type of CMDC sort to be used should be made cfg configurable.
   Currently CMDC sort type is hard-coded to ALPHA.

3) Some non-combinable sorts can be set by application during multi-level sorting.
 I'm not sure of any evolution use-case as such. But this handling is done in old
 code, I feel this is not necessary to handle in code. These kind of issues should
 surface during initial integration phase itself, so no need to handle in code.

*******************************************************************************/

/**
 * function prototypes
 */
static SYSTEM_STATUS DBO_CMDC_GetCMDCSortInfoFromGSASortInfo(
                                        GSA_SORT_CRITERION      *gsa_sort_info,
                                        CMDC_API_Sort_Info_t    *cmdc_sort_info
                                        );


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_GetCMDCSortInfoFromGSASortInfo
 *  Description   : This function will map GSA sort information to CMDC sort
 *                  information.
 *
 *  Parameters    : gsa_sort_info[IN] - Reference to GSA sort criteria info.
 *                  cmdc_sort_info[IN] - Reference to CMDC Sort criteria info.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if successfully mapped to the CMDC sort info.
 *                  DP_API_STATUS_NOT_OK - if failed to map to CMDC sort info.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_GetCMDCSortInfoFromGSASortInfo(
                                        GSA_SORT_CRITERION      *gsa_sort_info,
                                        CMDC_API_Sort_Info_t    *cmdc_sort_info
                                        )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    CMDC_API_PB_Sort_Type_t cmdc_sort_type = CMDC_API_PB_SORT_TYPE_UNDEF;
    CMDC_API_PB_Direction_t cmdc_sort_direction = CMDC_API_PB_DIRECTION_UNDEF;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    switch(gsa_sort_info->field_type)
    {
        case GSA_RESULT_SORT_FIELD_RESULT_NAME:
        {
            cmdc_sort_type = CMDC_API_PB_SORT_TYPE_ALPHA;
            break;
        }

        case GSA_RESULT_SORT_FIELD_START_TIME:
        {
            cmdc_sort_type = CMDC_API_PB_SORT_TYPE_BROADCASTDATETIME;
            break;
        }

        case GSA_RESULT_SORT_FIELD_STAR_RATING:
        {
            cmdc_sort_type = CMDC_API_PB_SORT_TYPE_STAR_RATING;
            break;
        }

        case GSA_RESULT_SORT_FIELD_YEAR_OF_RELEASE:
        {
            cmdc_sort_type = CMDC_API_PB_SORT_TYPE_PRODUCTION_YEAR;
            break;
        }

        case GSA_RESULT_SORT_FIELD_SPECIAL_CHRONOLOGICAL:
        {
            cmdc_sort_type = CMDC_API_PB_SORT_TYPE_SPECIAL_CHRONOLOGICAL;
            break;
        }

        case GSA_RESULT_SORT_FIELD_SEQUENCE:
        {
            cmdc_sort_type = CMDC_API_PB_SORT_TYPE_SEQ;
            break;
        }

        case GSA_RESULT_SORT_FIELD_SEASON_NUMBER:
        {
            cmdc_sort_type = CMDC_API_PB_SORT_TYPE_SEASON_NUMBER;
            break;
        }

        case GSA_RESULT_SORT_FIELD_EPISODE_NUMBER:
        {
            cmdc_sort_type = CMDC_API_PB_SORT_TYPE_EPISODE_NUMBER;
            break;
        }

        case GSA_RESULT_SORT_FIELD_POPULARITY_RATING:
        {
            cmdc_sort_type = CMDC_API_PB_SORT_TYPE_POPULARITY;
            break;
        }

        case GSA_RESULT_SORT_FIELD_EXHIBITION_TIME:
        {
            cmdc_sort_type = CMDC_API_PB_SORT_TYPE_EXHIBITION_DATETIME;
            break;
        }

        case GSA_RESULT_SORT_FIELD_SORT_NAME:
        {
            cmdc_sort_type = CMDC_API_PB_SORT_TYPE_SORT_TITLE;
            break;
        }

        case GSA_RESULT_SORT_FIELD_ADDED_TIME:
        {
            cmdc_sort_type = CMDC_API_PB_SORT_TYPE_DATE_TIME_ADDED;
            break;
        }

        case GSA_RESULT_SORT_FIELD_GROUP_ORDER:
        {
            cmdc_sort_type = CMDC_API_PB_SORT_TYPE_GROUP_ORDER;
            break;
        }

        default:
        {
            cmdc_sort_type = CMDC_API_PB_SORT_TYPE_UNDEF;
            DBO_CMDC_LOG_ERROR(("Invalid / Unhandled sort_type requested, "
                                "sort_type = %d", gsa_sort_info->field_type));
            break;
        }
    }

    DBO_CMDC_LOG_INFO1(("GSA sort_type = %d, CMDC sort_type = %d",
                        gsa_sort_info->field_type, cmdc_sort_type));

    switch(gsa_sort_info->order_type)
    {
        case GSA_SORT_ORDER_ASCENDING:
        {
            cmdc_sort_direction = CMDC_API_PB_DIRECTION_FORWARD;
            break;
        }

        case GSA_SORT_ORDER_DESCENDING:
        {
            cmdc_sort_direction = CMDC_API_PB_DIRECTION_BACKWARD;
            break;
        }

        default:
        {
            cmdc_sort_direction = CMDC_API_PB_DIRECTION_UNDEF;
            DBO_CMDC_LOG_ERROR(("Invalid sort_order specified, "
                                "order_type = %d, sort_type = %d",
                                gsa_sort_info->order_type,
                                gsa_sort_info->field_type));
            break;
        }
    }

    DBO_CMDC_LOG_INFO1(("GSA order_type = %d, CMDC sort_direction = %d",
                        gsa_sort_info->order_type, cmdc_sort_direction));

    if((CMDC_API_PB_SORT_TYPE_UNDEF != cmdc_sort_type) &&
       (CMDC_API_PB_DIRECTION_UNDEF != cmdc_sort_direction))
    {
        cmdc_sort_info->sort_criteria = cmdc_sort_type;
        cmdc_sort_info->sort_direction = cmdc_sort_direction;
        cmdc_sort_info->num_of_values = 0U;
        cmdc_sort_info->value.int_value = NULL;
        ret_status = DP_API_STATUS_OK;
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_SetSortParameters
 *  Description   : This function will set CMDC sort parameters with CMDC Client.
 *
 *  Parameters    : sort_criteria[IN] - Reference to Sort criteria list.
 *                  request_handle[IN] - Handle of CMDC request.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if sort params is set to CMDC successfully.
 *                  DP_API_STATUS_NOT_OK - if failed to set the sort params.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_CMDC_SetSortParameters(
                                        GSA_SORT_CRITERIA_LIST  *sort_criteria,
                                        CMDC_API_Request_Handle request_handle
                                        )
{
    ULONG                   indx = 0U;
    SYSTEM_STATUS           int_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEM_STATUS           ret_status = DP_API_STATUS_OK;
    CMDC_API_Sort_Info_t    sort_info;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    DBO_CMDC_LOG_INFO1(("num_sort_criterion = %d", sort_criteria->num_sort_criterion));

    for(indx = 0U; indx < sort_criteria->num_sort_criterion; indx++)
    {
        memset(&sort_info, 0x0, sizeof(CMDC_API_Sort_Info_t));

        int_status = DBO_CMDC_GetCMDCSortInfoFromGSASortInfo(&(sort_criteria->criteria[indx]),
                                                             &sort_info);
        if(DP_API_STATUS_OK == int_status)
        {
            cmdc_status = CMDC_API_Set_SortParams(request_handle,
                                                  1U,
                                                  &sort_info);
            if(CMDC_API_STATUS_OK == cmdc_status)
            {
                DBO_CMDC_LOG_INFO1(("Sort_type = %d, Sort_direction = %d set with CMDC",
                                    sort_info.sort_criteria,
                                    sort_info.sort_direction));
            }
            else
            {
                ret_status = DP_API_STATUS_NOT_OK;
                DBO_CMDC_LOG_ERROR(("CMDC_API_Set_SortParams failed, "
                                    "Sort_type = %d, Sort_direction = %d",
                                    sort_info.sort_criteria,
                                    sort_info.sort_direction));
                break;
            }
        }
        else
        {
            ret_status = DP_API_STATUS_NOT_OK;
            DBO_CMDC_LOG_ERROR(("DBO_CMDC_GetCMDCSortInfoFromGSASortInfo failed, "
                                "status = 0x%X", int_status));
            break;
        }
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}

