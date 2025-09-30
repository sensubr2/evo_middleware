/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MDM
*  Task/Module Name     :
*  File Name            : mdm_test_cache.c
*  Author               : Mahind PG
*  Originated           : 19/04/13
*
*  Description          : This file has actual Test Implementations for PCDB.
*
*******************************************************************************/

/* ANSI Includes */
#include <string.h>
#include <stdio.h>
#include <nds/xstd.h>
#include <stdlib.h>

/*General  Include */
#include "ucos.h"
#include "type.h"
#include "xtvtypes.h"
#include "systemutil_xml.h"

/*API Include*/
#include "apitype.h"
#include "apixdbg.h"
#include "parambagtypes.h"
#include "parambagapi.h"

/* CMCF Inc */
#include "diag_log.h"
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemutil_xml.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "memman_api.h"
#include "systemalarm.h"
#include "dbengine_api.h"

/* MDM API Includes */
#include "apimdm.h"
#include "apitype.h"
#include "apiofs.h"
#include "sqlite3.h"

/* MDM External Includes */
#include "content_util.h"

/* MDM Internal Includes */
#include "mdm_internal.h"
#include "mdm_log.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_utils.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_client_interface.h"
#include "mdm_mda_interface.h"
#include "mdm_log.h"
#include "mdm_mock_download.h"
#include "mdm_test_internal.h"
#include "mdm_utils.h"
#include "mdm_mock_cache.h"


char *      g_cache_content_id_str = MDM_TEST_CACHE_CONTENT_IDENTIFIER; /* Format: "LEL: DVB://AA.BB.CC.DE" */

extern uint32_t                mdm_db_reponse_handle;

static void MDM_MOCK_CACHE_GetFilterParams(
                    API_MDM_FILTER_CONFIG_PARAMS *      filter_params);


/******************************************************************************
 *  Function Name : MDM_Test_CACHE_BookingStatus
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void MDM_Test_CACHE_BookingStatus(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_CACHE_REQUEST_INFO          cache_request_info;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[1];
    API_MDM_Response_Handle             response_handle = 0;
    API_MDM_DATA *                      p_data = NULL;
    uint32_t                            mdm_index = 0;

    MDM_DECLARE_FUNCTION("MDM_Test_CACHE_BookingStatus");
    MDM_LOG_FN_ENTRY();


    /* Get Filter Params */
    MDM_MOCK_CACHE_GetFilterParams(&filter_params[0]);

    cache_request_info.p_filter_params      = (API_MDM_FILTER_CONFIG_PARAMS *)&filter_params;
    cache_request_info.request_index        = 0;
    cache_request_info.request_count        = 100U;
    cache_request_info.num_filters          = 1;

    /* Request Response Handle */
    mdm_status  =  APIMdmRequestCacheInfo(
                            &cache_request_info,
                            &response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_PARAMS(("actual_count: 0x%X total_count: 0x%X, response_handle: 0x%X",
                    cache_request_info.actual_count,
                    cache_request_info.total_count,
                    response_handle));

    CU_ASSERT_EQUAL(response_handle, mdm_db_reponse_handle);

    /* Allocate Memory for API_MDM_DATA */
    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA) * cache_request_info.actual_count,
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /* Allocate Memory for API_MDM_BOOKING_DETAILS */
    for(mdm_index = 0; mdm_index < cache_request_info.actual_count; mdm_index++)
    {
        mdm_status = MDM_CTRL_AllocateMemory(
                        sizeof(API_MDM_BOOKING_DETAILS),
                        (void **) &p_data[mdm_index].request_data_ptr.p_booking_details);
        CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

        p_data[mdm_index].metadata_property_type = API_MDM_METADATA_BOOKING_TYPE;
    }

    /* Retrieve Cache Booking Details */
    mdm_status  =  APIMdmRetrieveCacheInfo(
                            response_handle,
                            0, /* start_index */
                            &cache_request_info.actual_count,
                            p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    for(mdm_index = 0; mdm_index < cache_request_info.actual_count; mdm_index++)
    {
        MDM_LOG_INFO1(("\nRETRIEVED CACHE DATA\nBOOKING_TYPE:[0x%X]\n"
                      "BASE_TYPE:[0x%X]\nBOOKING_SOURCE:[0x%X]\n",
                    p_data[mdm_index].request_data_ptr.p_booking_details->booking_type,
                    p_data[mdm_index].request_data_ptr.p_booking_details->base_type,
                    p_data[mdm_index].request_data_ptr.p_booking_details->booking_source));

        CU_ASSERT_EQUAL(p_data[mdm_index].request_data_ptr.p_booking_details->booking_type, API_MDM_BOOKING_TYPE_REMINDER);

        CU_ASSERT_EQUAL(p_data[mdm_index].request_data_ptr.p_booking_details->base_type, API_MDM_BASE_TYPE_EPG);

        CU_ASSERT_EQUAL(p_data[mdm_index].request_data_ptr.p_booking_details->booking_source, API_MDM_BOOKING_SOURCE_USER);
    }

    /* Free the Allocated Memory */
    for(mdm_index = 0; mdm_index < cache_request_info.actual_count; mdm_index++)
    {
        if(NULL != p_data[mdm_index].request_data_ptr.p_booking_details)
        {
            MDM_CTRL_FreeMemory((void *)p_data[mdm_index].request_data_ptr.p_booking_details);
            p_data[mdm_index].request_data_ptr.p_booking_details = NULL;
        }
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_Test_CACHE_FriendlyName
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void MDM_Test_CACHE_FriendlyName(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_CACHE_REQUEST_INFO          cache_request_info;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[1];
    API_MDM_Response_Handle             response_handle = 0;
    API_MDM_DATA *                      p_data = NULL;
    uint32_t                            mdm_index = 0;
    char *                              temp_sys_string = NULL;

    MDM_DECLARE_FUNCTION("MDM_Test_CACHE_FriendlyName");
    MDM_LOG_FN_ENTRY();


    /* Get Filter Params */
    MDM_MOCK_CACHE_GetFilterParams(&filter_params[0]);

    cache_request_info.p_filter_params      = (API_MDM_FILTER_CONFIG_PARAMS *)&filter_params;
    cache_request_info.request_index        = 0;
    cache_request_info.request_count        = 100U;
    cache_request_info.num_filters          = 1;

    /* Request Response Handle */
    mdm_status  =  APIMdmRequestCacheInfo(
                            &cache_request_info,
                            &response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_PARAMS(("actual_count: 0x%X total_count: 0x%X, response_handle: 0x%X",
                    cache_request_info.actual_count,
                    cache_request_info.total_count,
                    response_handle));

    CU_ASSERT_EQUAL(response_handle, mdm_db_reponse_handle);

    /* Allocate Memory for API_MDM_DATA */
    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA) * cache_request_info.actual_count,
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /* Allocate Memory for API_MDM_BOOKING_DETAILS */
    for(mdm_index = 0; mdm_index < cache_request_info.actual_count; mdm_index++)
    {
        mdm_status = MDM_CTRL_AllocateMemory(
                    sizeof(SYSTEMSTRING_Handle),
                    (void **) &p_data[mdm_index].request_data_ptr.p_extended_content_data);
        CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

        p_data[mdm_index].metadata_property_type = API_MDM_METADATA_FRIENDLY_NAME;
    }

    /* Retrieve Cache Booking Details */
    mdm_status  =  APIMdmRetrieveCacheInfo(
                            response_handle,
                            0, /* start_index */
                            &cache_request_info.actual_count,
                            p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    for(mdm_index = 0; mdm_index < cache_request_info.actual_count; mdm_index++)
    {
        /* Parse DRM_PRICE System String */
        mdm_status = MDM_Utils_DecodeSystemString(
            *((SYSTEMSTRING_Handle *)p_data[mdm_index].request_data_ptr.p_extended_content_data + mdm_index),
                    (uint8_t **)&temp_sys_string);
        CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

        MDM_LOG_INFO1(("\nRETRIEVED CACHE DATA\nFRIENDLY_NAME:[%s]\n", temp_sys_string));

        /* Varify Retrieved Values */
        CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_FRIENDLY_NAME)), 0);

        /* Free the memory allocated for System String */
        (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
        temp_sys_string = NULL;
    }

    /* Free the Allocated Memory */
    for(mdm_index = 0; mdm_index < cache_request_info.actual_count; mdm_index++)
    {
        if(NULL != p_data[mdm_index].request_data_ptr.p_extended_content_data)
        {
            MDM_CTRL_FreeMemory((void *)p_data[mdm_index].request_data_ptr.p_extended_content_data);
            p_data[mdm_index].request_data_ptr.p_extended_content_data = NULL;
        }
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}



/******************************************************************************
 *  Function Name : MDM_MOCK_PCDB_GetFilterParam
 *****************************************************************************/
 /*!
 *  \brief     Format: LEL: DVB://AA.BB.CC.DE
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
static void MDM_MOCK_CACHE_GetFilterParams(
                    API_MDM_FILTER_CONFIG_PARAMS *      filter_params)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    API_MDM_DATA  *                     p_data = NULL;

    filter_params[0].filter_type                        = API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER;
    filter_params[0].config_info.type                   = API_MDM_SET_TYPE_SET;
    filter_params[0].config_info.num_of_values          = 1;
    filter_params[0].config_info.p_config_value         = (void *)g_cache_content_id_str;
}


