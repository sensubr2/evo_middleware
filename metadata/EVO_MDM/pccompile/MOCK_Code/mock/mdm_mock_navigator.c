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
*  File Name            : mdm_mock_navigator.c
*  Author               : Mahind PG
*  Originated           : 25/12/11
*
*  Description          : This file has stubs & Mock data for Navigator.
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
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "memman_api.h"
#include "diag_log.h"


/*API Include*/
#include "parambagtypes.h"
#include "parambagapi.h"

/*Intermodule Include*/
#include "navitypes.h"
#include "naviapi.h"
#include "navt_port.h"
#include "navtools.h"

/* MDM API Includes */
#include "apimdm.h"
#include "apitype.h"
#include "apiofs.h"
#include "sqlite3.h"

/* MDM External Includes */
#include "content_util.h"
#include "xtvtypes.h"
#include "x37_client.h"
#include "deviceman.h"
#include "x37_deviceman.h"
#include "sam.h"


/* MDM Internal Includes */
#include "mdm_internal.h"
#include "mdm_log.h"
#include "apiofs.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_utils.h"
#include "dbengine_api.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_client_interface.h"
#include "mdm_mda_interface.h"
#include "mdm_mda_cmdc.h"
#include "mdm_rmd_client.h"
#include "mdm_mda_mrdvr.h"
#include "mdm_mda_pcdb.h"
#include "mdm_mda_http.h"
#include "mdm_storage.h"
#include "mdm_chl_cm_client.h"
#include "mdm_tnl_cm_client.h"
#include "mdm_mock_download.h"
#include "mdm_test_internal.h"
#include "mdm_mock_navigator.h"


/* GLOBAL VARIABLE DECLERATIONS */
TEST_NAV_PROPERTIES g_test_Nav_Properties[]=
{
    {NAV_FILTER_ALL,                            "ALL"},
    {NAV_FILTER_TITLE,                          "TITLE"},
    {NAV_FILTER_DATE,                           "DATE"},
    {NAV_FILTER_OBJECT_ID,                      "OBJECT_ID"},
    {NAV_FILTER_PARENT_ID,                      "PARENT_ID"},
    {NAV_FILTER_CHANNEL_ID,                     "CHANNEL_ID"},
    {NAV_FILTER_SERIES_ID,                      "SERIES_ID"},
    {NAV_FILTER_RATING,                         "RATING"},
    {NAV_FILTER_RECORD_START_DATETIME,          "RECORD_START_DATETIME"},
    {NAV_FILTER_DURATION,                       "DURATION"},
    {NAV_FILTER_RECORD_DURATION,                "RECORD_DURATION"},
    {NAV_FILTER_THUMBNAIL_URL,                  "THUMBNAIL_URL"},
    {NAV_FILTER_PDL_ASSET_ID,                   "PDL_ASSET_ID"},
    {NAV_FILTER_PDL_CATALOG_ID,                 "PDL_CATALOG_ID"},
    {NAV_FILTER_PDL_GROUP_ID,                   "PDL_GROUP_ID"},
    {NAV_FILTER_PDL_CONTENT_TYPE,               "PDL_CONTENT_TYPE"},
    {NAV_FILTER_RES,                            "RES"},
    {NAV_FILTER_GENRE,                          "GENRE"},
    {NAV_FILTER_SUB_GENRE,                      "SUB_GENRE"},
    {NAV_FILTER_HD_FLAG,                        "HD_FLAG"},
    {NAV_FILTER_SD_FLAG,                        "SD_FLAG"},
    {NAV_FILTER_3D_FLAG,                        "3D_FLAG"},
    {NAV_FILTER_LINKED_FLAG,                    "LINKED_FLAG"},
    {NAV_FILTER_IPPV_FLAG,                      "IPPV_FLAG"},
    {NAV_FILTER_OPPV_FLAG,                      "OPPV_FLAG"},
    {NAV_FILTER_REC_STATUS,                     "REC_STATUS"},
    {NAV_FILTER_CONTENT_STATUS,                 "CURRENT_STATUS"},
    {NAV_FILTER_IS_FAILED,                      "IS_FAILED"},
    {NAV_FILTER_RESTRICTED,                     "RESTRICTED"},
    {NAV_FILTER_CLASS,                          "CLASS"},
    {NAV_FILTER_CHILD_COUNT,                    "CHILD_COUNT"},
    {NAV_FILTER_SEARCHABLE,                     "SEARCHABLE"},
    {NAV_FILTER_DESCRIPTION,                    "DESCRIPTION"},
    {NAV_FILTER_LONG_DESCRIPTION,               "LONG_DESCRIPTION"},
    {NAV_FILTER_PROGRAM_ID,                     "PROGRAM_ID"},
    {NAV_FILTER_CHANNEL_NR,                     "CHANNEL_NR"},
    {NAV_FILTER_CHANNEL_NAME,                   "CHANNEL_NAME"},
    {NAV_FILTER_SCHD_START_TIME,                "SCHD_START_TIME"},
    {NAV_FILTER_SCHD_END_TIME,                  "SCHD_END_TIME"},
    {NAV_FILTER_SCHD_DURATION,                  "SCHD_DURATION"},
    {NAV_FILTER_SRS_REC_SCHD_ID,                "SRS_REC_SCHD_ID"},
    {NAV_FILTER_SRS_REC_TASK_ID,                "SRS_REC_TASK_ID"},
    {NAV_FILTER_LAST_PLAYBACK_POS,              "LAST_PLAYBACK_POS"},
    {NAV_FILTER_SERVICE_TYPE,                   "SERVICE_TYPE"},
    {NAV_FILTER_PARENT_SERV_LOCATOR,            "PARENT_SERV_LOCATOR"},
    {NAV_FILTER_BASE_TYPE,                      "BASE_TYPE"},
    {NAV_FILTER_BOOKING_TIME,                   "BOOKING_TIME"},
    {NAV_FILTER_BOOKING_TYPE,                   "BOOKING_TYPE"},
    {NAV_FILTER_BOOKING_DISK_QUOTA_NAME,        "BOOKING_DISK_QUOTA_NAME"},
    {NAV_FILTER_BOOKING_ACTIVE,                 "BOOKING_ACTIVE"},
    {NAV_FILTER_BOOKING_KEEP,                   "BOOKING_KEEP"},
    {NAV_FILTER_BOOKING_LOCK,                   "BOOKING_LOCK"},
    {NAV_FILTER_EXTENSION_START_DURATION,       "EXTENSION_START_DURATION"},
    {NAV_FILTER_REC_EXCEPTION,                  "REC_EXCEPTION"},
    {NAV_FILTER_REC_STATE,                      "REC_STATE"},
    {NAV_FILTER_REMINDER_STATUS,                "REMINDER_STATUS"},
    {NAV_FILTER_BOOKING_SOURCE,                 "BOOKING_SOURCE"},
    {NAV_FILTER_CANONICAL_NAME,                 "CANONICAL_NAME"},
    {NAV_FILTER_IS_SERIES_LINKED,               "IS_SERIES_LINKED"},
    {NAV_FILTER_IS_VIEWED,                      "IS_VIEWED"},
    {NAV_FILTER_PDL_DOWNLOAD_STATUS,            "PDL_DOWNLOAD_STATUS"},
    {NAV_FILTER_PDL_PLAYBACK_AVAILABLE,         "PDL_PLAYBACK_AVAILABLE"},
    {NAV_FILTER_PUSH_LOCATOR,                   "PUSH_LOCATOR"},
    {NAV_FILTER_REC_SHAREABLE,                  "REC_SHAREABLE"},
    {NAV_FILTER_CONTENT_FLAGS,                  "CONTENT_FLAGS"},
    {NAV_FILTER_FINAL_EXPIRY_DATE,              "FINAL_EXPIRY_DATE"},
    {NAV_FILTER_FECM_ID,                        "FECM_ID"},
    {NAV_FILTER_PURCHASE_PACKET,                "PURCHASE_PACKET"},
    {NAV_FILTER_PURCHASE_PACKET_VALID,          "PURCHASE_PACKET_VALID"},
    {NAV_FILTER_BOOKING_TIME_OFFSET,            "BOOKING_TIME_OFFSET"},
    {NAV_FILTER_IS_PLAYING,                     "IS_PLAYING"},
    {NAV_FILTER_RES_SIZE,                       "RES_SIZE"},
    {NAV_FILTER_AUDIO_TYPE,                     "AUDIO_TYPE"},
    {NAV_FILTER_DISK_ESTIMATED_SIZE,            "DISK_ESTIMATED_SIZE"},
    {NAV_FILTER_PAY_PERVIEW,                    "PAY_PERVIEW"},
    {NAV_FILTER_CONTENT_URI,                    "CONTENT_URI"},
    {NAV_FILTER_IS_FULLY_VIEWED,                "IS_FULLY_VIEWED"},
    {NAV_FILTER_SIGNUP_CRID_INFO,               "SIGNUP_CRID_INFO"},
    {NAV_FILTER_OPPV_OPCODE,                    "OPPV_OPCODE"},
    {NAV_FILTER_OPCODEDOWNLOAD_EXCEPTION_CODE,  "OPCODEDOWNLOAD_EXCEPTION_CODE"},
    {NAV_FILTER_IPVOD_EXPIRY_TIME,              "IPVOD_EXPIRY_TIME"},
    {NAV_FILTER_MED,                            "MED"},
    {NAV_FILTER_SERIES_TITLE,                   "SERIES_TITLE"},
    {NAV_FILTER_EPG_INFO_BITS,                  "EPG_INFO_BITS"},
    {NAV_FILTER_SIGNUP_ID,                      "SIGNUP_ID"},
};

NAV_BrowseCallBackFn  NAV_Browse_callback   = NULL;

NAV_OPERATION_HANDLE  g_browse_session_handle = 1;

NAV_USER_COOKIE g_user_ctx;



/****************************BROWSE API Interface******************************/

/******************************************************************************
*
*  Function Name : NAVIGATOR_API_BrowseCreateSession
*
******************************************************************************/
/*!
 * \brief This API is used for creating a new browse session
 *
 *  \param[in]  PARAMBAG_PARAMETER_BAG - Param Bag ID
 *  \param[in]  NAV_BrowseCallBackFn - Pointer to calback function for handling
 *                  browse operation results
 *  \param[out]  NAV_OPERATION_HANDLE * - Pointer to hold new browse session's ID
 *
 *  return  NAV_API_STATUS - Return status
 *            NAV_STATUS_OK - Successfully created new browser session
 *            NAV_STATUS_NOT_OK - Failed to create new browser session
 *
******************************************************************************/
NAV_API_STATUS NAVIGATOR_API_BrowseCreateSession
                            (NAV_IN_OUT NAV_OPERATION_HANDLE *browse_session_handle,
                             NAV_IN     PARAMBAG_PARAMETER_BAG param_bag,
                             NAV_IN     NAV_BrowseCallBackFn browse_CallBackFn)
{
    NAV_API_STATUS status = NAV_STATUS_OK;

    NAV_Browse_callback = browse_CallBackFn;

    *browse_session_handle = g_browse_session_handle;

    return status ;
}


/******************************************************************************
*
*  Function Name : NAVIGATOR_API_Browse
*
******************************************************************************/
/*!
* \brief This API is used for initiating Browse operations
*
*
*  \param[in]  NAV_OPERATION_HANDLE - Instance of Browse session handle
*  \param[in]  NAV_OPERATION_HANDLE - Instance of Param Bag handle
*  \param[in]  NAV_BROWSE_REQUEST * - Pointer holding browse request params
*  \param[in]  NAV_USER_COOKIE      - Instance of User Context
*
*
*  return  NAV_API_STATUS - Return status
*            NAV_STATUS_ASYNC - Successfully initiated browse request
*            NAV_STATUS_NOT_OK - Failed to send browse request
******************************************************************************/
NAV_API_STATUS NAVIGATOR_API_Browse
                               (NAV_IN  NAV_OPERATION_HANDLE browse_session_handle,
                                NAV_IN  PARAMBAG_PARAMETER_BAG param_bag,
                                NAV_IN  NAV_BROWSE_REQUEST *browse_request,
                                NAV_IN  NAV_USER_COOKIE user_ctx)
{
    NAV_API_STATUS  status = NAV_STATUS_OK;
    uint32_t        prop_index = 0;

    MDM_DECLARE_FUNCTION("NAVIGATOR_API_Browse");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("browse_session_handle: 0x%X object_id:%s no of Filter Values: 0x%X",
                    browse_session_handle,
                    browse_request->object_id,
                    browse_request->property_filters.no_of_values));


    for(prop_index = 0;
        prop_index < browse_request->property_filters.no_of_values;
        prop_index++)
    {
        MDM_LOG_INFO1(("filter_type: %s",
                    g_test_Nav_Properties[browse_request->property_filters.filter_type[prop_index]].prop_string));
    }
    printf("\n");

    g_user_ctx = user_ctx;


    MDM_LOG_FN_EXIT(status);
    return status;
}


/******************************************************************************
 *  Function Name : MDM_Test_Nav_Callback
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void MDM_Test_Nav_Callback(NAV_BROWSE_NOTIFY_TYPE nav_notify_type)
{
    NAV_BROWSE_RESPONSE nav_browse_resonse;
    NAV_INT32           upnp_error_code = 0;

    if(NAV_Browse_callback)
    {

        if(NAV_BROWSE_OK == nav_notify_type)
        {
            nav_browse_resonse.mrdvr_resp_handle    = MDM_TEST_NAV_RESPONSE_HANDLE;
            nav_browse_resonse.type                 = NAV_MRDVR_RESPONSE;
        }
        else if(NAV_BROWSE_NOT_OK == nav_notify_type)
        {
            upnp_error_code = 402;
        }
        else if(NAV_BROWSE_EMPTY== nav_notify_type)
        {
            nav_browse_resonse.type                 = NAV_MRDVR_RESPONSE;
        }

        NAV_Browse_callback(g_browse_session_handle,
                            (void *)&nav_browse_resonse,
                            nav_notify_type,
                            NAV_API_TYPE_BROWSE,
                            upnp_error_code,
                            g_user_ctx);
    }
    else
    {
        printf("\n\n###### NAV BROWSE CALLBACK IS NULL #####\n\n");
    }
}

