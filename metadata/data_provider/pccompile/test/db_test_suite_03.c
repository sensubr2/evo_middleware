/* Std includes */
#include "type.h"
#include "stdint.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"
#include "xtvtypes.h"

/* API includes */
#include "apitype.h"
#include "apidbm.h"

/* General includes */
#include "systemstring.h"
#include "systemutil_dlist.h"
#include "system_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemitc_common.h"
#include "systemconfig.h"
#include "systemlocator.h"
#include "diag_log.h"

/* API includes */
#include "cmdc_api_pb.h"
#include "cmdc_api_util.h"
#include "pcdbif.h"

#include "system_common.h"
#include "dp_api.h"
#include "apitype.h"
#include "memcfg.h"
#include "locator.h"
#include "gsa_common.h"
#include "gs_common.h"

#include "dbo_pvr_log.h"
#include "dbo_plugin_if.h"
#include "dbo_pvr_db.h"
#include "dbo_pvr_events.h"
#include "dbo_pvr_internal.h"
#include "dbo_pvr_pcdb.h"
#include "emd_dp_events.h"
#include "dbo_pvr_search.h"
#include "db_test_internal.h"
#include "dbo_search.h"

/*Macro to find the Mask value of Global Search filter. */
#define TEST_SEARCH_FILTER_MASK(hi, lo)  ((((unsigned long long int)hi) << 32) | lo)

/*Macro to find the Mask value of Global Search filter. */
#define TEST_SEARCH_SET_FILTER_MASK(lo, mask)  (lo |= mask)



SYSTEM_STATUS Test_DB_OD_Search_Notify_Callback (
                    DBO_SEARCH_PLUGIN_ASYNC_EVENT event,
                    void *                  plugin_info);


void Test_03_01_DBS_BasicPopulation()
{
    SYSTEM_STATUS               return_status = DP_API_STATUS_NOT_OK;
    PL_NEW_BAT_SUB_TABLE        bat_sub_table = {0};
    uint16_t                    bouquet_id = TEST_BOQUET_ID;
    bool                        bool_true = TRUE;
    PL_SERVICE_LIST_ACQUIRED    service_list_acquired = {0};

    DP_API_SetConfigParams(DP_API_CONFIG_PARAMS_BOUQUET_ID, (void *)&bouquet_id);
    DP_API_SetConfigParams(DP_API_CONFIG_PARAMS_PROCESS_NEW_TABLE, (void *)&bool_true);
    DP_API_SetConfigParams(DP_API_CONFIG_PARAMS_NW_SCAN, (void *)&bool_true);

    service_list_acquired.bouquet_id = TEST_BOQUET_ID;
    service_list_acquired.serv_list_acq_status = SERVICE_LIST_ACQ_STATUS_ACQUIRED;
    service_list_acquired.frontend_delivery_tag = 0x44;
    service_list_acquired.ip_delivery_stream_type = 0x33;
    if (!SYSTEM_STATUS_IS_OK(return_status = DBS_PostEvent(
                                                EV_SERVICE_LIST_ACQUISITION_STATUS,
                                                (const void *)&service_list_acquired,
                                                sizeof(PL_SERVICE_LIST_ACQUIRED))))
    {
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        return_status = DP_API_STATUS_OK;
    }
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);

    return_status = DP_API_Term();
}

static DBO_SEARCH_REQ_SESSION session;

void Test_FillFilterSortparam(DBO_SEARCH_REQ_SESSION * req_info)
{
    GLOBAL_SEARCH_FILTER *      filters         = &req_info->filter.gs_filter;
    GSA_SORT_CRITERIA_LIST *    sort_criteria   = &req_info->sort_criteria;
    uint8_t *                   search_string = "Search String";
    uint8_t *                   content_group_id = "seriesid://123";

    sort_criteria->num_sort_criterion    = PCDB_MAX_SORT_CRITERIA;

    sort_criteria->criteria[0].field_type   = DBO_PVR_RESULT_SORT_FIELD_RESULT_NAME;
    sort_criteria->criteria[0].order_type   = GSA_SORT_ORDER_ASCENDING;
    sort_criteria->criteria[1].field_type   = DBO_PVR_RESULT_SORT_FIELD_START_TIME;
    sort_criteria->criteria[1].order_type   = GSA_SORT_ORDER_ASCENDING;
    sort_criteria->criteria[2].field_type   = DBO_PVR_RESULT_SORT_FIELD_RELEVANCY;
    sort_criteria->criteria[2].order_type   = GSA_SORT_ORDER_ASCENDING;

#if TESTED
    TEST_SEARCH_SET_FILTER_MASK(filters->filter_mask_lo, FILTER_MASK_SEARCH_STRING);
    memcpy(filters->search_string,search_string, strlen(search_string));

    TEST_SEARCH_SET_FILTER_MASK(filters->filter_mask_lo, FILTER_MASK_SEARCH_FIELD);
    filters->search_field           = SEARCH_FIELD_DESCRIPTION;

    TEST_SEARCH_SET_FILTER_MASK(filters->filter_mask_lo, FILTER_MASK_MAIN_CATEGORY);
    filters->genre                  = 0x5;

    TEST_SEARCH_SET_FILTER_MASK(filters->filter_mask_lo, FILTER_MASK_SUB_CATEGORY);
    filters->sub_genre              = 0x6;

    TEST_SEARCH_SET_FILTER_MASK(filters->filter_mask_lo, FILTER_MASK_MAX_PARENTAL_RATING);
    filters->parental_rating_max    = 0x21;

    TEST_SEARCH_SET_FILTER_MASK(filters->filter_mask_lo, FILTER_MASK_MIN_PARENTAL_RATING);
    filters->parental_rating_min    = 0x15;

    TEST_SEARCH_SET_FILTER_MASK(filters->filter_mask_lo, FILTER_MASK_CRITERIA_FLAGS);
    filters->criteria_flag          = DBO_PVR_SEARCH_CRITERIA_FLAG_3D_EVENT | DBO_PVR_SEARCH_CRITERIA_FLAG_HD_EVENT;

    TEST_SEARCH_SET_FILTER_MASK(filters->filter_mask_lo, FILTER_MASK_GROUP_CONTENT_LOCATOR);
    memcpy(filters->content_group_id,content_group_id, strlen(content_group_id));

    TEST_SEARCH_SET_FILTER_MASK(filters->filter_mask_hi, FILTER_MASK_DISK_STORE_TYPE >> 32);
    filters->content_resident_status= true;

    TEST_SEARCH_SET_FILTER_MASK(filters->filter_mask_hi, FILTER_MASK_VIEWED_CONTENT >> 32);
    filters->content_viewed_status  = true;
#endif

    TEST_SEARCH_SET_FILTER_MASK(filters->filter_mask_hi, FILTER_MASK_DVR_FILTERS >> 32);
    filters->dvr_filter_list.num_of_filters  = 2;

    filters->dvr_filter_list.dvr_filters[0].booking_type                = CONTENT_BOOKING_TYPE_EXPLICIT;
    filters->dvr_filter_list.dvr_filters[0].nb_event_status_masks       = 2;
    filters->dvr_filter_list.dvr_filters[0].event_status_mask           = EVENT_STATUS_BOOKED_FOR_RECORDING_MASK | \
                                                                            EVENT_STATUS_RECORDING_IN_PROGRESS_MASK;

    filters->dvr_filter_list.dvr_filters[1].booking_type                = CONTENT_BOOKING_TYPE_DOWNLOAD;
    filters->dvr_filter_list.dvr_filters[1].classification_type_mask    = CLASSIFICATION_TYPE_REGULAR_MASK | CLASSIFICATION_TYPE_MARKETING_VIDEO_MASK;
                                                                            /* No of Bits set is 3 */

    filters->dvr_filter_list.dvr_filters[2].booking_type                = CONTENT_BOOKING_TYPE_EXPLICIT;
    filters->dvr_filter_list.dvr_filters[2].nb_event_status_masks       = 2;



}

void Test_04_01_DBS_BasicPopulation()
{
    SYSTEM_STATUS                           return_status = DP_API_STATUS_NOT_OK;
    uint16_t                                bouquet_id = TEST_BOQUET_ID;
    bool                                    bool_true = TRUE;
    PL_SERVICE_LIST_ACQUIRED                service_list_acquired = {0};
    char *                                  db_name = "pvr.db";
    DBO_SEARCH_PLUGIN_INFO *                plugin_info = &session.plugin_info[0];

    Test_FillFilterSortparam(&session);

    session.search_type = SEARCH_TYPE_GLOBALSEARCH;

    session.plugin_info[0].dbo_plugin_internal.session_info = (DBO_SEARCH_REQ_SESSION *)&session;
    session.filter.gs_filter.timeout             = 10000;   /* 10ms */

    session.plugin_info[0].plugin_type                      = DBO_PLUGIN_TYPE_PVR;
    session.plugin_info[0].content_type                     = DBO_CONTENT_TYPE_PVR_LOCAL;

    session.plugin_info[1].plugin_type                      = DBO_PLUGIN_TYPE_UNDEF;

    strcpy((char *)&session.plugin_info[0].database_name, db_name);

/*    DP_API_SetConfigParams(DP_API_CONFIG_PARAMS_BOUQUET_ID, (void *)&bouquet_id);
    DP_API_SetConfigParams(DP_API_CONFIG_PARAMS_PROCESS_NEW_TABLE, (void *)&bool_true);
    DP_API_SetConfigParams(DP_API_CONFIG_PARAMS_NW_SCAN, (void *)&bool_true);
*/
    DBO_PVR_API_Init();
    sleep(1);

    return_status = DBO_PVR_API_CreateRequest(&session.plugin_info[0]);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);
    sleep(2);

    MDA_MOCK_InvokeSearchCallback();
    sleep(1);

    plugin_info->dbo_plugin_internal.start_index =  0;
    plugin_info->dbo_plugin_internal.nb_elem      = 15;


    return_status = DBO_PVR_API_PerformRequest(&session.plugin_info[0]);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);
    sleep(2);

    return_status = DBO_PVR_API_DestroyRequest(&session.plugin_info[0]);
    CU_ASSERT_EQUAL(return_status, DP_API_STATUS_OK);
    sleep(2);
}

/* Search Notify Calback */
SYSTEM_STATUS Test_DB_OD_Search_Notify_Callback (
                    DBO_SEARCH_PLUGIN_ASYNC_EVENT   event,
                    void *                          plugin_info)
{

    printf("######### event: 0x%X########\n", event);

//    DBO_PLUGIN_SEARCH_RESP_INFO *      search_status = notify_info;
}




