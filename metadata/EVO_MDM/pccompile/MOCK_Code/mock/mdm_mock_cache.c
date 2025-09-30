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
*  Task/Module Name     : Media Aggregator API Implementation
*  File Name            : mdm_mock_cache.c
*  Author               : Mahind PG
*  Originated           : 19/04/13
*
*  Description          : This file will have stubs for Media Aggregator APIs.
*
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/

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
#include "ma_db_api.h"
#include "ma_db_common.h"

/*===========================================================================*/

SYSTEMSTRING_Handle     g_pcdb_sysstr_handle;

uint32_t                mdm_db_reponse_handle = 0x4E000;

uint32_t                mdm_db_object_handles = 0xB000;


/*===========================================================================*/
/* Summary: Initilize DB Helper
 * Precondition: XTV should be up so that db actions can be performed
 * Postcondition: DB Initialized, semaphore, individual tables created, internal data
   structures initialized
 * Arguments
 *  dbName: Name of the DB to create(An existing db will be opened)
 * Return values:
 *  MA_DB_STATUS_OK: success;
 *  MA_DB_STATUS_DB_OPEN_FAILED: DB Open FAILURE
 *  MA_DB_STATUS_CONFIG_FAILURE: DB Configuration options could not be set
 */
    /*===========================================================================*/
MA_DB_STATUS MA_DB_Init(void)
{
    return MA_DB_STATUS_OK;
}

/*===========================================================================*/
/* Summary: Query the DB with the list of filter and Get the response handle
   Precondition: MA DB Manager has been initialized.
   Postcondition: Response handle is created and available for further queries.
   Arguments: Pointer to the structure MA_DB_OBJ_LIST_REQUEST_INFO with below parameters
        object_type : IN : Type of object required only MA_DB_CDS_AUDIO_ITEM or MA_DB_CDS_VIDEO_ITEM is supported
        num_of_filter_params: IN : No of filter parameters present in the request. "AND" operator is assumed if between multiple filters
        filter_params: IN : Pointer to the list of filter parameters of size num_of_filter_params
        request_count : IN : Request count specifying no. of objects expected , could be set to MAX value of ULONG if there is no limit
        req_indx : IN : Request index with from which the objects is to be retrevied, can be set to 0 always first time
                        If there are more results than requested or max supported then the total count corresponding
                        to the response should be queried and further results can be retreived by setting the proper index
                        Eg. If request count in first query is 100 and req_indx = 0
                            total results count = 50 and actual returned is 30
                            Then next request will have requeset_count can be 70 and req_indx will be 30
        resp_handle: OUT : handle to notify the response for the request
   Return Value:
    MA_DB_STATUS_OK - if success
    Others - if failed
*/
/*===========================================================================*/
MA_DB_STATUS MA_DB_Get_ObjectList(
                    MA_DB_OBJ_LIST_REQUEST_INFO *request_info)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_OK;
    MA_DB_STATUS        ma_db_status = MA_DB_STATUS_OK;
    char *              temp_sys_string = NULL;

    MDM_DECLARE_FUNCTION("MA_DB_Get_ObjectList");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("object_type: 0x%X, num_of_filter_params: 0x%X, request_count: 0x%X "
                    "req_indx: 0x%X, property: 0x%X, request_value: 0x%X",
                    request_info->object_type, request_info->num_of_filter_params,
                    request_info->request_count, request_info->req_indx,
                    request_info->filter_params->property,
                    request_info->filter_params->request_value));

    request_info->resp_handle = ++mdm_db_reponse_handle;

    /* Parse SHORT_DESCRIPTION System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                request_info->filter_params->request_value.string.string_data.system_string,
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    MDM_LOG_INFO1(("System String:[%s]\n", temp_sys_string));

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    MDM_LOG_INFO1(("mdm_db_reponse_handle: 0x%X", mdm_db_reponse_handle));

    MDM_LOG_FN_EXIT(MA_DB_STATUS_OK);
    return MA_DB_STATUS_OK;
}



/*===========================================================================*/
/* Summary: Query the Object Count for the response handle
   Precondition: MA_DB_Get_ObjectList() has been called for the valid resp_handle.
   Postcondition: Actual and Total no. of Objects for the response handle
   Arguments:
        resp_handle: IN : Response Handle
        actual_count: OUT : Actual No of Objects available in the response
        total_count: OUT : Total No of objects matching the req in the database
   Return Value:
    MA_DB_STATUS_OK - if success
    Others - if failed
*/
/*===========================================================================*/
MA_DB_STATUS MA_DB_Get_ObjectCount(/* IN */ MA_DB_RESPONSE_HANDLE resp_handle,
                                   /* OUT */ MA_DB_ULONG *actual_count,
                                   /* OUT */ MA_DB_ULONG *total_count)
{
    MA_DB_STATUS        ma_db_status = MA_DB_STATUS_OK;

    MDM_DECLARE_FUNCTION("MA_DB_Get_ObjectCount");
    MDM_LOG_FN_ENTRY();

    CU_ASSERT_EQUAL(resp_handle, mdm_db_reponse_handle);

    *actual_count       = 1;
    *total_count        = 1;

    MDM_LOG_FN_EXIT(MA_DB_STATUS_OK);
    return MA_DB_STATUS_OK;
}



/*===========================================================================*/
/* Summary: Query the Object Handles attached to the response handle
   Precondition: MA_DB_Get_ObjectList() has been called for the valid resp_handle.
   Postcondition: Object handles are returned.
   Arguments:
        resp_handle: IN : Response Handle
        start_index: IN : Index to begin with in the response
        num_of_objects: IN : Number of object handles required
        object_handle_list: OUT : List of object handles ,memory has to be allocated by the caller
   Return Value:
    MA_DB_STATUS_OK - if success
    Others - if failed
*/
/*===========================================================================*/
MA_DB_STATUS MA_DB_Get_ObjectHandles(/* IN */ MA_DB_RESPONSE_HANDLE resp_handle,
                                     /* IN */ MA_DB_ULONG start_index,
                                     /* IN */ MA_DB_ULONG num_of_object_handles,
                                     /* IN_OUT */MA_DB_OBJECT_HANDLE *object_handle_list)
{
    MDM_INT_STATUS          mdm_status  = MDM_INT_STATUS_NOT_OK;
    MA_DB_STATUS        ma_db_status = MA_DB_STATUS_OK;
    uint32_t            mdm_index = 0;

    MDM_DECLARE_FUNCTION("MA_DB_Get_ObjectHandles");
    MDM_LOG_FN_ENTRY();

    CU_ASSERT_EQUAL(resp_handle, mdm_db_reponse_handle);

    MDM_LOG_PARAMS(("resp_handle: 0x%X start_index: 0x%X, num_of_object_handles: 0x%X",
                    resp_handle, start_index, num_of_object_handles));

    for(mdm_index = 0; mdm_index < num_of_object_handles; mdm_index++)
    {
        MDM_LOG_INFO1(("mdm_db_object_handles: 0x%X", mdm_db_object_handles));

        object_handle_list[mdm_index] = mdm_db_object_handles++;
    }

    MDM_LOG_FN_EXIT(MA_DB_STATUS_OK);
    return MA_DB_STATUS_OK;
}



/*===========================================================================*/
/* Summary: Retrieve the property data for the given response handle
   Arguments:
    resp_handle: IN Object Handle
    index: IN : Index to begin with
    num_of_data : IN : Number of property data required
    property : IN : Property required
    *data : IN/OUT : Data to be filled in this buffer
    MA_DB_RESPONSE: OUT:response handle created for the requested Item or Container
*/
/*===========================================================================*/
MA_DB_STATUS MA_DB_Get_Property(MA_DB_OBJECT_HANDLE obj_handle,
                                MA_DB_ULONG index,
                                MA_DB_ULONG num_of_data,
                                MA_DB_PROPERTY_ID property,
                                MA_DB_REQUESTED_DATA *data)
{
    MA_DB_STATUS            ma_db_status = MA_DB_STATUS_OK;
    uint32_t                mdm_index = 0;
    uint8_t                 sys_string[100] = {0};
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MA_DB_Get_ObjectHandles");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("obj_handle: 0x%X index: 0x%X, num_of_data: 0x%X property: 0x%X",
                    obj_handle, index, num_of_data, property));

    switch(property)
    {
        case MA_DB_PROPERTY_BOOKING_TYPE:
            data->ulong_value   = API_MDM_BOOKING_TYPE_REMINDER;
        break;

        case MA_DB_PROPERTY_BASE_TYPE:
            data->ulong_value   = API_MDM_BASE_TYPE_EPG;
        break;

        case MA_DB_PROPERTY_BOOKING_SOURCE:
            data->ulong_value   = API_MDM_BOOKING_SOURCE_USER;
        break;

        case MA_DB_PROPERTY_FRIENDLY_NAME:
        {
            sprintf((char *)sys_string,MDM_TEST_FRIENDLY_NAME);

            mdm_status = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                     &data->string.string_data.system_string);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create FRIENDLY_NAME system string"));
                ma_db_status = MA_DB_STATUS_FAILED;
                break;
            }
        }
        break;

        default:
            ma_db_status = MA_DB_STATUS_INVALID_ARGUMENTS;
        break;
    }


    MDM_LOG_FN_EXIT(ma_db_status);
    return ma_db_status;
}


/*===========================================================================*/
/* Summary: Retrieve the metadata for the given container or Item.
   Arguments:
    MA_DB_ULONG resp_handle: IN : Response Handle
*/
/*===========================================================================*/
MA_DB_STATUS MA_DB_Destroy_Response(MA_DB_RESPONSE_HANDLE resp_handle)
{
    MA_DB_STATUS            ma_db_status = MA_DB_STATUS_OK;
    uint32_t                mdm_index = 0;

    MDM_DECLARE_FUNCTION("MA_DB_Destroy_Response");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("resp_handle: 0x%X", resp_handle));

    CU_ASSERT_EQUAL(resp_handle, mdm_db_reponse_handle);

    MDM_LOG_FN_EXIT(ma_db_status);
    return ma_db_status;
}

/*===========================================================================*/


