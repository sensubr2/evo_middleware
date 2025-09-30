/*
   Copyright (c) NDS Limited Now part of Cisco: 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726*/
#include "aggregator_upnp_device_browselist.h"
#include "aggregator_memory_helper.h"
#include "aggregator_pbag_helper.h"
#include "aggregator_debug.h"

#include "navitypes.h"
#include "naviapi.h"
#include "pcdbif.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/


#define NUM_OF_SEARCH_PARAMS     (15)
#define NAV_DEFAULT_PVR_CONTAINER_OBJ_ID   "1"
#define NAV_DEFAULT_SEARCH_CRITERIA_COUNT  7
#define NAV_DEFAULT_SORT_COUNT  1
/* whenever in f_video_table_def coloumns are added/deleted this list must be revisited and updated accordingly */
#define NAV_CFG_MRDVR_FILTERS {NAV_FILTER_OBJECT_ID,NAV_FILTER_TITLE,NAV_FILTER_PROGRAM_ID,NAV_FILTER_SERIES_ID,\
                               NAV_FILTER_REC_STATUS,NAV_FILTER_BOOKING_TYPE,NAV_FILTER_BOOKING_SOURCE,NAV_FILTER_BOOKING_SOURCE,\
                               NAV_FILTER_BASE_TYPE,NAV_FILTER_CONTENT_STATUS}

static NAV_PARAM_FILTER_TYPE g_nav_mrdvr_filters[] = NAV_CFG_MRDVR_FILTERS;
static PARAMBAG_PARAMETER_BAG f_search_session_param_bag;
#define NUM_OF_BROWSE_PARAMS     (5)
#define ACCEPT_LANG_ENG_STR      ("en")


static PARAMBAG_PARAMETER_BAG f_browse_session_param_bag;

static PARAMBAG_API_STATUS SetDeviceTypeToParambag(PARAMBAG_PARAMETER_BAG param_bag)
{
    PARAMBAG_BAG_PARAMETER  browsing_params;
    PARAMBAG_ULONG          no_browse_param = 1;

    browsing_params.type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
    browsing_params.data_type = PARAMBAG_PARAM_DATATYPE_INT;
    browsing_params.data.int_value = (PARAMBAG_ULONG)DLNA_DMP;

    return PARAMBAG_API_SetParameter(param_bag, &browsing_params, no_browse_param);
}

MAG_STATUS createBrowseSessionPBAG(void)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    PARAMBAG_API_STATUS parambag_status = PARAMBAG_STATUS_NOT_OK;

    MAG_DECLARE_FN();

    parambag_status =  PARAMBAG_API_Create(&f_browse_session_param_bag);
    if (PARAMBAG_STATUS_OK == parambag_status)
    {
        parambag_status = SetDeviceTypeToParambag(f_browse_session_param_bag);
    }

    ret_status = (PARAMBAG_STATUS_OK == parambag_status)?MAG_STATUS_OK:MAG_STATUS_ERR;

    MAG_FN_EXIT(ret_status);

    return ret_status;
}

MAG_STATUS getBrowseSessionPBAG(PARAMBAG_PARAMETER_BAG *param_bag)
{
    MAG_STATUS ret_status = MAG_STATUS_OK;
    *param_bag = f_browse_session_param_bag;
    return ret_status;
}

PARAMBAG_PARAMETER_BAG getBrowsePbagAsRet(void)
{
    return f_browse_session_param_bag;
}


PARAMBAG_PARAMETER_BAG createPbagForBrowse(MAG_UBYTE *device_udn)
{
    PARAMBAG_PARAMETER_BAG ret_parambag = PARAMBAG_INVALID_HANDLE;
    PARAMBAG_API_STATUS     parambag_status    = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER  browsing_params[NUM_OF_BROWSE_PARAMS] = {{0}};
    NAV_PARAM_SORT_CRITERIA sort_criteria      = {NAV_SORT_NONE,NAV_SORT_ORDER_NONE};
    MAG_USHORT  indx = 0;

    MAG_DECLARE_FN();

    parambag_status =  PARAMBAG_API_Create(&ret_parambag);

    if(parambag_status == PARAMBAG_STATUS_OK)
    {
        sort_criteria.sort_order   = NAV_SORT_ASCENDING;
        sort_criteria.type_of_sort = NAV_SORT_NONE;

        MAG_LOG_INFO(("browsable_item->device_udn = %s",device_udn));

        browsing_params[indx].type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_DEVICE_ID;
        browsing_params[indx].data_type = PARAMBAG_PARAM_DATATYPE_STRING;
        browsing_params[indx].data.string_data.string = device_udn;
        browsing_params[indx].data.string_data.string_len = (strlen((char *)device_udn) + 1);
        indx++;


        browsing_params[indx].type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_ACTION_RESULT_FORMAT;
        browsing_params[indx].data_type = PARAMBAG_PARAM_DATATYPE_INT;
        browsing_params[indx].data.int_value = (PARAMBAG_ULONG)NAV_ACTION_RESULT_FORMAT_OBJECT_HANDLE;
        indx++;

        /* Update Accept Language */
        browsing_params[indx].type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        browsing_params[indx].data_type = PARAMBAG_PARAM_DATATYPE_STRING;
        browsing_params[indx].data.string_data.string     = (PARAMBAG_UBYTE *)ACCEPT_LANG_ENG_STR;
        browsing_params[indx].data.string_data.string_len = sizeof(ACCEPT_LANG_ENG_STR);
        indx++;

        /* Update Device Type */
        browsing_params[indx].type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        browsing_params[indx].data_type = PARAMBAG_PARAM_DATATYPE_INT;
        browsing_params[indx].data.int_value = (PARAMBAG_ULONG)DLNA_DMP;
        indx++;

        /* Set sort criteria */
        browsing_params[indx].type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
        browsing_params[indx].data_type = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        browsing_params[indx].data.aggr_data.data = (void *) &sort_criteria;
        browsing_params[indx].data.aggr_data.data_len = sizeof(NAV_PARAM_SORT_CRITERIA);
        indx++;

        parambag_status = PARAMBAG_API_SetParameter(
                                        ret_parambag,
                                        browsing_params,
                                        indx);

        if(parambag_status != PARAMBAG_STATUS_OK)
        {
            MAG_LOG_ERROR(("PARAMBAG_API_SetParameter failed status = %lu",parambag_status));
            PARAMBAG_API_ParameterBagDestroy(ret_parambag);
            ret_parambag = PARAMBAG_INVALID_HANDLE;
        }
    }
    else
    {
        MAG_LOG_ERROR(("PARAMBAG_API_Create failed status = %u",parambag_status));
    }

    return ret_parambag;
}


MAG_STATUS createSearchSessionPBAG(void)
{
    MAG_STATUS ret_status = MAG_STATUS_ERR;
    PARAMBAG_API_STATUS parambag_status = PARAMBAG_STATUS_NOT_OK;

    MAG_DECLARE_FN();
    MAG_FN_ENTRY();

    parambag_status =  PARAMBAG_API_Create(&f_search_session_param_bag);
    if (PARAMBAG_STATUS_OK == parambag_status)
    {
        parambag_status = SetDeviceTypeToParambag(f_search_session_param_bag);
        MAG_LOG_INFO(("SetDeviceTypeToParambag success parambag_status = %x \n", parambag_status));
    }
    else
    {
        MAG_LOG_ERROR(("SetDeviceTypeToParambag failed parambag_status = %x \n", parambag_status));
    }

    ret_status = (PARAMBAG_STATUS_OK == parambag_status)?MAG_STATUS_OK:MAG_STATUS_ERR;

    MAG_FN_EXIT(ret_status);
    return ret_status;
}

PARAMBAG_PARAMETER_BAG getSearchPbagAsRet(void)
{
    return f_search_session_param_bag;
}

PARAMBAG_PARAMETER_BAG createPbagForSearch(UPNP_DEVICE_BROWSE_ENTITY *browse_item)
{
    PARAMBAG_PARAMETER_BAG ret_parambag = PARAMBAG_INVALID_HANDLE;
    PARAMBAG_API_STATUS     parambag_status    = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER  search_params[NUM_OF_SEARCH_PARAMS] = {{0}};
    NAV_PARTIAL_DEVICE_INFO* p_partial_dev_info = NULL ;
    NAV_API_STATUS device_info_status = 0;
    NAV_SEARCH_CONFIGURATION search_configuration ={{0}};
    MAG_USHORT filter_count = (sizeof(g_nav_mrdvr_filters)/sizeof(g_nav_mrdvr_filters[0]));
    MAG_USHORT indx = 0;
    MAG_USHORT loop_count = 0;

    MAG_DECLARE_FN();

    MAG_FN_ENTRY();

    parambag_status =  PARAMBAG_API_Create(&ret_parambag);

    if(parambag_status == PARAMBAG_STATUS_OK)
    {
        MAG_LOG_INFO(("browsable_item->device_udn = %s",browse_item->device_udn));

        p_partial_dev_info = (NAV_PARTIAL_DEVICE_INFO*)AggregatorMgrAllocMemory(sizeof(NAV_PARTIAL_DEVICE_INFO));
        if(p_partial_dev_info!= NULL)
        {
           device_info_status = GetDeviceInfo(p_partial_dev_info, browse_item->device_udn);
           MAG_LOG_INFO(( "p_partial_dev_info.friendly_name %s device_info_status = %d \n", p_partial_dev_info->friendly_name , device_info_status));
           MAG_LOG_INFO(( "p_partial_dev_info.manufacturer name %s \n",  p_partial_dev_info->manufacturer_name));
           MAG_LOG_INFO(( "p_partial_dev_info.metadata_service_url %s \n",  p_partial_dev_info->metadata_service_url));
           MAG_LOG_INFO(( "p_partial_dev_info.control_url %s \n",  p_partial_dev_info->control_url));

           search_params[indx].type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO;
           search_params[indx].data_type = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
           search_params[indx].data.aggr_data.data =   (void *) p_partial_dev_info;
           search_params[indx].data.aggr_data.data_len = sizeof(NAV_PARTIAL_DEVICE_INFO);
           indx++;

            /* Update Device Type */
            search_params[indx].type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
            search_params[indx].data_type = PARAMBAG_PARAM_DATATYPE_INT;
            search_params[indx].data.int_value = (PARAMBAG_ULONG)DLNA_DMP;
            indx++;

            strcpy((char *)search_configuration.object_id, NAV_DEFAULT_PVR_CONTAINER_OBJ_ID);
            search_configuration.search_lang = NAV_LANGUAGE_ENGLISH;
            search_configuration.max_results_req = 100;
            search_configuration.time_out_limit = 0;

            search_params[indx].type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SEARCH_CONFIGURATION;
            search_params[indx].data_type = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
            search_params[indx].data.aggr_data.data =   (void *) &search_configuration;
            search_params[indx].data.aggr_data.data_len = sizeof(NAV_SEARCH_CONFIGURATION);
            search_params[indx].validity = PARAMBAG_PARAMETER_VALID;
            indx++;

            browse_item->search_sort_criteria = AggregatorMgrAllocMemory(sizeof(NAV_SEARCH_SORT_CRITERIA));
            browse_item->search_sort_criteria->no_of_values = NAV_DEFAULT_SORT_COUNT;
            browse_item->search_sort_criteria->sort_by = AggregatorMgrAllocMemory(NAV_DEFAULT_SORT_COUNT*sizeof(NAV_PARAM_SORT_TYPE));
            browse_item->search_sort_criteria->sort_by[0] = NAV_SORT_TITLE;
            browse_item->search_sort_criteria->sort_order = AggregatorMgrAllocMemory(NAV_DEFAULT_SORT_COUNT*sizeof(NAV_PARAM_SORT_ORDER));
            browse_item->search_sort_criteria->sort_order[0] = NAV_SORT_ASCENDING;

            /* Set sort criteria */
            search_params[indx].type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SEARCH_SORT_CRITERIA;
            search_params[indx].data_type = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
            search_params[indx].data.aggr_data.data =  (void *) browse_item->search_sort_criteria;
            search_params[indx].data.aggr_data.data_len = sizeof(NAV_SEARCH_SORT_CRITERIA);
            indx++;

            /* Filter criteria */
            browse_item->filter_criteria = AggregatorMgrAllocMemory(sizeof(NAV_SEARCH_REQD_FILTERS));
            browse_item->filter_criteria->no_of_values = filter_count;
            browse_item->filter_criteria->filter_type = AggregatorMgrAllocMemory(filter_count*sizeof(NAV_PARAM_FILTER_TYPE));
            for(loop_count = 0; loop_count < filter_count; loop_count++)
            {
                 browse_item->filter_criteria->filter_type[loop_count] = (NAV_PARAM_FILTER_TYPE)g_nav_mrdvr_filters[loop_count];
            }
            search_params[indx].type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SEARCH_FILTERS;
            search_params[indx].data_type = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
            search_params[indx].data.aggr_data.data =   (void *) browse_item->filter_criteria;
            search_params[indx].data.aggr_data.data_len = sizeof(NAV_SEARCH_REQD_FILTERS);
            indx++;

            search_params[indx].type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SEARCH_SEARCH_CRITERIA;
            search_params[indx].data_type = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
            search_params[indx].data.aggr_data.data =   (void *) browse_item->search_criteria;
            search_params[indx].data.aggr_data.data_len = sizeof(NAV_SEARCH_SEARCH_CRITERIA);
            indx++;

            parambag_status = PARAMBAG_API_SetParameter(
                                            ret_parambag,
                                            search_params,
                                            indx);

            if(parambag_status != PARAMBAG_STATUS_OK)
            {
                MAG_LOG_ERROR(("PARAMBAG_API_SetParameter failed status = %lu",parambag_status));
                PARAMBAG_API_ParameterBagDestroy(ret_parambag);
                ret_parambag = PARAMBAG_INVALID_HANDLE;
            }
            else
            {
                MAG_LOG_INFO(( " search parambag created successfully"));
            }
            AggregatorMgrFreeMemory(p_partial_dev_info);
        }
        else
        {
            MAG_LOG_ERROR(("Not able to allocate memory for device info"));
            PARAMBAG_API_ParameterBagDestroy(ret_parambag);
            ret_parambag = PARAMBAG_INVALID_HANDLE;
        }
    }
    else
    {
        MAG_LOG_ERROR(("PARAMBAG_API_Create failed status = %u",parambag_status));
    }
    return ret_parambag;
}

void ApplyDefaultSearchCriteria(UPNP_DEVICE_BROWSE_ENTITY *browse_item)
{
    MAG_USHORT loop_count = 0;
    MAG_USHORT search_count = 0;

    /* search criteria */
    if (NULL != browse_item->search_criteria)
    {
        MAG_LOG_INFO(("Search Criteria already applied"));
        return;
    }

    /* search criteria */
    browse_item->search_criteria = AggregatorMgrAllocMemory(sizeof(NAV_SEARCH_SEARCH_CRITERIA));
    if (NULL == browse_item->search_criteria)
    {
        MAG_LOG_INFO(("Failed to allocate memory for search_criteria"));
        return;
    }

    memset(browse_item->search_criteria , 0x00, sizeof(NAV_SEARCH_SEARCH_CRITERIA));
    browse_item->search_criteria->no_of_values = NAV_DEFAULT_SEARCH_CRITERIA_COUNT;
    browse_item->search_criteria->group_count = (NAV_UBYTE*)AggregatorMgrAllocMemory(NAV_DEFAULT_SEARCH_CRITERIA_COUNT * sizeof(NAV_UBYTE));
    browse_item->search_criteria->group_start = (NAV_UBYTE*)AggregatorMgrAllocMemory(NAV_DEFAULT_SEARCH_CRITERIA_COUNT * sizeof(NAV_UBYTE));
    browse_item->search_criteria->group_end = (NAV_UBYTE*)AggregatorMgrAllocMemory(NAV_DEFAULT_SEARCH_CRITERIA_COUNT * sizeof(NAV_UBYTE));
    for ( loop_count = 0 ; loop_count < NAV_DEFAULT_SEARCH_CRITERIA_COUNT ; loop_count++)
    {
        browse_item->search_criteria->group_count[loop_count] = 1;
        browse_item->search_criteria->group_start[loop_count] = 0;
        browse_item->search_criteria->group_end[loop_count]= 0;
    }
    browse_item->search_criteria->search_by = AggregatorMgrAllocMemory(NAV_DEFAULT_SEARCH_CRITERIA_COUNT*sizeof(NAV_PARAM_SEARCH_CRITERIA));
    browse_item->search_criteria->operator = AggregatorMgrAllocMemory(NAV_DEFAULT_SEARCH_CRITERIA_COUNT*sizeof(NAV_OPERATOR));
    browse_item->search_criteria->logical_operator = AggregatorMgrAllocMemory(NAV_DEFAULT_SEARCH_CRITERIA_COUNT*sizeof(NAV_LOGICAL_OPERATOR));

    browse_item->search_criteria->value = (UBYTE**)AggregatorMgrAllocMemory(NAV_DEFAULT_SEARCH_CRITERIA_COUNT * sizeof(UBYTE*));

    for(loop_count = 0; loop_count < NAV_DEFAULT_SEARCH_CRITERIA_COUNT; loop_count++)
    {
        browse_item->search_criteria->value[loop_count] = (UBYTE*)AggregatorMgrAllocMemory(NAV_MAX_STR_LEN * sizeof(UBYTE));
        memset(browse_item->search_criteria->value[loop_count], 0x00, NAV_MAX_STR_LEN );
    }

    search_count =0;
    browse_item->search_criteria->search_by[search_count] = NAV_SEARCH_RECSTATUS;
    browse_item->search_criteria->operator[search_count] = NAV_OPERATOR_EQUAL_TO;
    sprintf((char *)browse_item->search_criteria->value[search_count], "%d",E_PCDB_RECORD_STATUS_TO_RECORD);
    browse_item->search_criteria->logical_operator[search_count++] = NAV_LOGICAL_OP_OR;

    browse_item->search_criteria->search_by[search_count] = NAV_SEARCH_RECSTATUS;
    browse_item->search_criteria->operator[search_count] = NAV_OPERATOR_EQUAL_TO;
    sprintf((char *)browse_item->search_criteria->value[search_count], "%d",E_PCDB_RECORD_STATUS_STARTING_RECORD);
    browse_item->search_criteria->logical_operator[search_count++] = NAV_LOGICAL_OP_OR;

    browse_item->search_criteria->search_by[search_count] = NAV_SEARCH_RECSTATUS;
    browse_item->search_criteria->operator[search_count] = NAV_OPERATOR_EQUAL_TO;
    sprintf((char *)browse_item->search_criteria->value[search_count], "%d",E_PCDB_RECORD_STATUS_RECORDING);
    browse_item->search_criteria->logical_operator[search_count++] = NAV_LOGICAL_OP_OR;

    browse_item->search_criteria->search_by[search_count] = NAV_SEARCH_RECSTATUS;
    browse_item->search_criteria->operator[search_count] = NAV_OPERATOR_EQUAL_TO;
    sprintf((char *)browse_item->search_criteria->value[search_count], "%d",E_PCDB_RECORD_STATUS_ENDING_RECORD);
    browse_item->search_criteria->logical_operator[search_count++] = NAV_LOGICAL_OP_AND;

    browse_item->search_criteria->search_by[search_count] = NAV_SEARCH_BOOKINGTYPE;
    browse_item->search_criteria->operator[search_count] = NAV_OPERATOR_EQUAL_TO;
    sprintf((char *)browse_item->search_criteria->value[search_count], "%d",PCDB_BOOK_TYPE_RECORDING);
    browse_item->search_criteria->logical_operator[search_count++] = NAV_LOGICAL_OP_AND;

    browse_item->search_criteria->search_by[search_count] = NAV_SEARCH_BOOKING_SOURCE;
    browse_item->search_criteria->operator[search_count] = NAV_OPERATOR_NOT_EQUAL_TO;
    sprintf((char *)browse_item->search_criteria->value[search_count], "%d",PCDB_BOOKING_SOURCE_PUSH_SIGNUP);
    browse_item->search_criteria->logical_operator[search_count++] = NAV_LOGICAL_OP_AND;

    browse_item->search_criteria->search_by[search_count] = NAV_SEARCH_BASE_TYPE;
    browse_item->search_criteria->operator[search_count] = NAV_OPERATOR_EQUAL_TO;
    sprintf((char *)browse_item->search_criteria->value[search_count], "%d",PCDB_BASE_BOOKING_TYPE_EPG);
    browse_item->search_criteria->logical_operator[search_count++] = NAV_LOGICAL_OP_NONE;
}

void ApplySearchCriteriaForLocatorEvent(
                        UPNP_DEVICE_BROWSE_ENTITY   *browse_item,
                        MAG_STRING_DATA             locator_event)
{
    MAG_USHORT loop_count = 0;
    MAG_USHORT search_count = 0;

    MAG_DECLARE_FN();

    /* search criteria */
    if (NULL != browse_item->search_criteria)
    {
        MAG_LOG_INFO(("Search Criteria already applied"));
        return;
    }

    browse_item->search_criteria = AggregatorMgrAllocMemory(sizeof(NAV_SEARCH_SEARCH_CRITERIA));
    if (NULL == browse_item->search_criteria)
    {
        MAG_LOG_INFO(("Failed to allocate memory for search_criteria"));
        return;
    }

    memset(browse_item->search_criteria , 0x00, sizeof(NAV_SEARCH_SEARCH_CRITERIA));

    browse_item->search_criteria->no_of_values = 1;
    browse_item->search_criteria->group_count = (NAV_UBYTE*)AggregatorMgrAllocMemory(1 * sizeof(NAV_UBYTE));
    browse_item->search_criteria->group_start = (NAV_UBYTE*)AggregatorMgrAllocMemory(1 * sizeof(NAV_UBYTE));
    browse_item->search_criteria->group_end = (NAV_UBYTE*)AggregatorMgrAllocMemory(1 * sizeof(NAV_UBYTE));
    for (loop_count = 0; loop_count < 1; loop_count++)
    {
        browse_item->search_criteria->group_count[loop_count] = 1;
        browse_item->search_criteria->group_start[loop_count] = 0;
        browse_item->search_criteria->group_end[loop_count]= 0;
    }
    browse_item->search_criteria->search_by = AggregatorMgrAllocMemory(1*sizeof(NAV_PARAM_SEARCH_CRITERIA));
    browse_item->search_criteria->operator = AggregatorMgrAllocMemory(1*sizeof(NAV_OPERATOR));
    browse_item->search_criteria->logical_operator = AggregatorMgrAllocMemory(1*sizeof(NAV_LOGICAL_OPERATOR));

    browse_item->search_criteria->value = (UBYTE**)AggregatorMgrAllocMemory(1 * sizeof(UBYTE*));

    for(loop_count = 0; loop_count < 1; loop_count++)
    {
        browse_item->search_criteria->value[loop_count] = (UBYTE*)AggregatorMgrAllocMemory(NAV_MAX_STR_LEN * sizeof(UBYTE));
        memset(browse_item->search_criteria->value[loop_count], 0x00, NAV_MAX_STR_LEN );
    }

    search_count = 0;
    browse_item->search_criteria->search_by[search_count] = NAV_SEARCH_PROGRAM_ID;
    browse_item->search_criteria->operator[search_count] = NAV_OPERATOR_EQUAL_TO;

    if (MAG_STRING_TYPE_PLAIN_STRING == locator_event.string_type)
    {
        strcpy((char *)browse_item->search_criteria->value[search_count],
            locator_event.string_data.plain_string.pString);
    }
    MAG_LOG_INFO(("query updated %s", (char *)browse_item->search_criteria->value[search_count]));
    browse_item->search_criteria->logical_operator[search_count++] = NAV_LOGICAL_OP_NONE;
}

