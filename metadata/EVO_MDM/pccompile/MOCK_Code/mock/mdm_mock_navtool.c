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
*  File Name            : mdm_mock_navtool.c
*  Author               : Mahind PG
*  Originated           : 25/12/11
*
*  Description          : This file has Mock for Navtool related queries.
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

#ifndef MW_SERVICES_LOG_BUFFER_LENGTH
#define MW_SERVICES_LOG_BUFFER_LENGTH   (256)
#endif

SYSTEMSTRING_Handle     g_sysstr_handle;


static NAVT_STATUS MDM_MOCK_NAVTOOL_GetMockData(
                    NAVT_REQ_PROPERTY_TYPE          navt_req_prop_type,
                    NAVT_REQUESTED_DATA_TYPES *     p_data);

static void MDM_MOCK_Nav_GetChannelIDSysLocator(
                    NAVT_REQUESTED_DATA_TYPES *     p_data);

static void MDM_MOCK_Nav_GeProgramIDSysLocator(
                    NAVT_REQUESTED_DATA_TYPES *     p_data);



/******************************************************************************
*
*  Function Name : NAVTOOLS_API_GetParameter_Index
*
******************************************************************************/
/*!
 *  \brief Gets the requested property of particualar object whose index is given.
 *
 *        This API is used to get a property value of particular object requested.
 *
 *
 *
 *  \param[in]resp_handle - handle which identifies inside xml
 *  \param[in]index - index of the object.
 *  \param[in]num_of_data - number of data values(res property may be more than 1).
 *  \param[in]property -  property requested
 *  \param[in]resp_data_type - data type of the property
 *  \param[out]data - value of the property requested
 *
 *  \return #NAV_STATUS_OK on successful execution.
 *  \return Other #NAV_STATUS_NOK value if an error occured in retrieving.
 *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters(property not present)
 *
 ******************************************************************************/

NAVT_STATUS NAVTOOLS_API_GetParameter_AtIndex
                        (NAVT_IN         NAVT_ULONG  resp_handle,
                         NAVT_IN         NAVT_ULONG  index,
                         NAVT_IN         NAVT_UINT32 num_of_data,
                         NAVT_IN         NAVT_REQ_PROPERTY_TYPE property,
                         NAVT_IN         NAVT_REQ_PROPERTY_DATA_TYPE  resp_data_type,
                         NAVT_OUT        NAVT_REQUESTED_DATA_TYPES *data)
 {
     NAVT_STATUS status = NAVT_STATUS_OK;

     MDM_DECLARE_FUNCTION("NAVTOOLS_API_GetParameter_AtIndex");
     MDM_LOG_FN_ENTRY();

     CU_ASSERT_EQUAL(resp_handle, MDM_TEST_NAV_RESPONSE_HANDLE);

     MDM_LOG_INFO1(("resp_handle: 0x%X index:0x%X num_of_data: 0x%X "
                    "property: %d resp_data_type:0x%X",
                     resp_handle, index, num_of_data, property, resp_data_type));

     MDM_MOCK_NAVTOOL_GetMockData(
                             property,
                             data);


     MDM_LOG_FN_EXIT(status);
     return status;
 }

  /******************************************************************************
  *
  *  Function Name : NAVIGATOR_API_DestroyBrowse
  *
  ******************************************************************************/
  /*!
   *  \brief Destroys Browse with user_context and browse_session_handle provided.
   *
   *         This API is allows caller to destroy ongoing browse.  This indicates Navigator,
              that client is no more interested in response for browse.
   *
   *  \param[in] browse_session_handle - Handle to the browse session.
   *  \param[in] user_ctx  -  Client User Context which is returned as-is
   *                                  in the call-back function NAV_BrowseCallBackFn
   *
   *   SYNCHRONOUS: Yes
   *
   *  \return #NAV_STATUS_OK on successful execution.
   *  \return Other #NAV_STATUS_NOK value if an error occured.
   *
   ******************************************************************************/
 NAV_API_STATUS NAVIGATOR_API_DestroyBrowse
                         (NAV_IN  NAV_OPERATION_HANDLE browse_session_handle,
                          NAV_IN  NAV_USER_COOKIE user_ctx)
 {
     NAV_API_STATUS status = NAV_STATUS_OK;

     MDM_DECLARE_FUNCTION("NAVIGATOR_API_DestroyBrowse");
     MDM_LOG_FN_ENTRY();

     MDM_LOG_INFO1(("user_ctx: 0x%X ", user_ctx));

     MDM_LOG_FN_EXIT(status);
     return status ;
 }

 /******************************************************************************
 *
 *  Function Name : NAVTOOLS_API_DestroyRespHandle
 *
 ******************************************************************************/
 /*!
  *  \brief Destroys the xml associated with handle(frees memory).
  *
  *         This API has to be called by the browse/search appolcation after filling
  *         its structure
  *
  *  \param[in] resp_handle - handle which identifies inside xml
  *
  *  \return #NAV_STATUS_OK on successful execution.
  *  \return Other #NAV_STATUS_NOK value if an error occured.
  *  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters
  *
  ******************************************************************************/

NAVT_STATUS NAVTOOLS_API_DestroyRespHandle
                     (NAVT_IN         NAVT_ULONG  resp_handle)
 {
     NAVT_STATUS status = NAVT_STATUS_OK;

     MDM_DECLARE_FUNCTION("NAVTOOLS_API_DestroyRespHandle");
     MDM_LOG_FN_ENTRY();

     MDM_LOG_INFO1(("resp_handle: 0x%X ", resp_handle));

     CU_ASSERT_EQUAL(resp_handle, MDM_TEST_NAV_RESPONSE_HANDLE);

     MDM_LOG_FN_EXIT(status);
     return status;
 }



/******************************************************************************
*
*  Function Name : NAVTOOLS_API_GetProperty_count
*
******************************************************************************/
/*!
*  \brief Gets the Free slot from NAVTOOLS to put xml doc.
*
*         This API has to be called by xml receiver(in MRDVR case Navigator)
*
*  \param[in_out] resp_handle - handle which identifies inside xml
*  \param[in] SYSTEMUTIL_XML_Document_t - systemutil_xml document.
*
*  \return #NAV_STATUS_OK on successful execution.
*  \return Other #NAV_STATUS_NOK value if an error occured.
*  \return #NAV_STATUS_INVALID_PARAMS, invalid parameters(sys_xml/resp_handle NULL)
*
******************************************************************************/
NAVT_STATUS NAVTOOLS_API_GetProperty_count (NAVT_IN         NAVT_ULONG  resp_handle,
                                             NAVT_IN         NAVT_ULONG  index,
                                             NAVT_IN         NAVT_REQ_PROPERTY_TYPE property,
                                             NAVT_OUT        NAVT_ULONG  *count)
{

    NAVT_STATUS status = NAVT_STATUS_OK;

    CU_ASSERT_EQUAL(resp_handle, MDM_TEST_NAV_RESPONSE_HANDLE);

    if(PARAM_TYPE_RES == property)
    {
        *count = MDM_TEST_NAV_NO_CONTENT_INSTANCE_DELIEVERY;
    }
    else
    {
        *count = 1;
    }

     return status;
}


/******************************************************************************
 *  Function Name : MDM_MOCK_NAVTOOL_GetMockData
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 *****************************************************************************/
static NAVT_STATUS MDM_MOCK_NAVTOOL_GetMockData(
                    NAVT_REQ_PROPERTY_TYPE          navt_req_prop_type,
                    NAVT_REQUESTED_DATA_TYPES *     p_data)
{
    NAVT_STATUS             status = NAVT_STATUS_OK;
    char                    sys_string[100] = {0};
    uint32_t                loop_index = 0;

    MDM_DECLARE_FUNCTION("MDM_MOCK_NAVTOOL_GetMockData");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("Input Param: Nav Tool Requested Property: 0x%X",navt_req_prop_type));


    switch(navt_req_prop_type)
    {
        case PARAM_TYPE_CHANNEL_ID:
        {
             MDM_MOCK_Nav_GetChannelIDSysLocator(p_data);
        }
        break;

        case PARAM_TYPE_SERIES_ID:
        {
            p_data->ulong_value    = 0x5E41A1; /* SERIAL */
        }
        break;

        case PARAM_TYPE_PROGRAM_ID:
        {
            MDM_MOCK_Nav_GeProgramIDSysLocator(p_data);
        }
        break;

        case PARAM_TYPE_RATING:
        {
            p_data->ulong_value    = 0x4A1174; /* RATING */
        }
        break;

        case PARAM_TYPE_TITLE:
        {
            sprintf((char *)sys_string,MDM_TEST_NAV_TITLE);

            status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &g_sysstr_handle);
            if (MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("Failed to create TITLE system string"));
                break;
            }
            else
            {
                p_data->sys_string = g_sysstr_handle;
            }
        }
        break;

        case PARAM_TYPE_SCHD_START_TIME:
        {
            p_data->sys_datetime = 0x5111E; /* START_TIME */
        }
        break;

        case PARAM_TYPE_SCHD_DURATION:
        {
            p_data->ulong_value = 0xD74A1107; /* DURATION */
        }
        break;

        case PARAM_TYPE_HD_FLAG:
        {
            p_data->bool_value= true; /* HD_FLAG */
        }
        break;

        case PARAM_TYPE_SD_FLAG:
        {
            p_data->bool_value= false; /* HD_FLAG */
        }
        break;

        case PARAM_TYPE_3D_FLAG:
        {
            p_data->bool_value= false; /* HD_FLAG */
        }
        break;

        case PARAM_TYPE_FINAL_EXPIRY_DATE:
        {
            p_data->sys_datetime    = 0xE411DA1E; /* EXPIRY_DATE in milisec */
        }
        break;

        case PARAM_TYPE_EPG_INFO_BITS:
        {
            sprintf((char *)sys_string,MDM_TEST_NAV_EPG_INFO_BITS);

            status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &g_sysstr_handle);
            if (MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("Failed to create EPG_INFO_BITS system string"));
                break;
            }
            else
            {
                p_data->sys_string = g_sysstr_handle;
            }
        }
        break;

        case PARAM_TYPE_RES:
        {
            for(loop_index = 1;
                loop_index< MDM_TEST_NAV_NO_CONTENT_INSTANCE_DELIEVERY;
                loop_index++)
            {
                sprintf((char *)sys_string,"file://playbackURL%d",loop_index);

                status  = MDM_Utils_CreateString(
                                        (uint8_t *)"eng",
                                        (uint8_t *)sys_string,
                                        &g_sysstr_handle);
                if (MDM_INT_STATUS_OK != status)
                {
                    MDM_LOG_FATAL(("Failed to create PLAYBACK_URL system string"));
                    break;
                }
                else
                {
                    p_data[loop_index].sys_string = g_sysstr_handle;
                }
            }

            sprintf((char *)sys_string,"%s",MDM_TEST_NAV_PLAYBACK_URL);

            status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &g_sysstr_handle);
            if (MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("Failed to create PLAYBACK_URL system string"));
                break;
            }
            else
            {
                p_data[0].sys_string = g_sysstr_handle;
            }

        }
        break;

        case PARAM_TYPE_GENRE:
        {
            p_data->ulong_value    = 0x6E74E; /* GENRE */
        }
        break;

        case PARAM_TYPE_OFFER_ID:
        {
            p_data->ulong_value    = MDM_TEST_NAV_OFFER_ID; /* OFFER ID */
        }
        break;

        case PARAM_TYPE_SUB_GENRE:
        {
            p_data->ulong_value    = 0x57B6E74E; /* SUB_GENRE */
        }
        break;

        case PARAM_TYPE_PURCHASE_PACKET:
        {
            sprintf((char *)sys_string,"PURCHASE_PACKET");

            status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &g_sysstr_handle);
            if (MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("Failed to create TITLE system string"));
                break;
            }
            else
            {
                p_data->sys_string = g_sysstr_handle;
            }
        }
        break;

        case PARAM_TYPE_PURCHASE_PACKET_VALID:
        {
            p_data->bool_value  = true; /* PURCHASE_PACKET_VALID */
        }
        break;

        case PARAM_TYPE_BOOKING_TYPE:
        {
            p_data->ulong_value = API_MDM_BOOKING_TYPE_RECORD; /* BOOKING_TYPE */
        }
        break;

        case PARAM_TYPE_BASE_TYPE:
        {
            p_data->ulong_value = API_MDM_BASE_TYPE_DOWNLOAD; /* BASE_TYPE */
        }
        break;

        case PARAM_TYPE_BOOKING_SOURCE:
        {
            p_data->ulong_value = API_MDM_BOOKING_SOURCE_SERIES_SIGNUP; /* BOOKING_SOURCE */
        }
        break;

        case PARAM_TYPE_REC_STATUS:
        {
            p_data->ulong_value = API_MDM_RECORD_STATUS_BOOKED; /* REC_STATUS */
        }
        break;

        case PARAM_TYPE_CONTENT_STATUS:
        {
            p_data->ulong_value = API_MDM_CONTENT_STATUS_NO_CONTENT; /* CURRENT_STATUS */
        }
        break;

        case PARAM_TYPE_DESCRIPTION:
        {
            sprintf((char *)sys_string,"SHORT_DESCRIPTION");

            status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &g_sysstr_handle);
            if (MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("Failed to create SHORT_DESCRIPTION system string"));
                break;
            }
            else
            {
                p_data->sys_string = g_sysstr_handle;
            }
        }
        break;

        case PARAM_TYPE_LONG_DESCRIPTION:
        {
            sprintf((char *)sys_string,"LONG_DESCRIPTION");

            status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &g_sysstr_handle);
            if (MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("Failed to create LONG_DESCRIPTION system string"));
                break;
            }
            else
            {
                p_data->sys_string = g_sysstr_handle;
            }
        }
        break;

        case PARAM_TYPE_OBJECT_ID:
        {
            sprintf((char *)sys_string,"OBJECT_ID");

            status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &g_sysstr_handle);
            if (MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("Failed to create OBJECT_ID system string"));
                break;
            }
            else
            {
                p_data->sys_string = g_sysstr_handle;
            }
        }
        break;

        case PARAM_TYPE_PDL_ASSET_ID:
        {
        }
        break;

        case PARAM_TYPE_PDL_CATALOG_ID:
        {
        }
        break;

        case PARAM_TYPE_PDL_GROUP_ID:
        {
        }
        break;

        case PARAM_TYPE_CHANNEL_NR:
        {
            p_data->ulong_value = 0xCA44E140;
        }
        break;

        case PARAM_TYPE_CHANNEL_NAME:
        {
            sprintf((char *)sys_string,"CHANNEL_NAME");

            status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &g_sysstr_handle);
            if (MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("Failed to create CHANNEL_NAME system string"));
                break;
            }
            else
            {
                p_data->sys_string = g_sysstr_handle;
            }
        }
        break;

        case PARAM_TYPE_RECORD_START_DATETIME:
        {
            p_data->sys_datetime = MDM_TEST_RECORD_START_DATETIME;
        }
        break;

        case PARAM_TYPE_BOOKING_TIME:
        {
            p_data->sys_datetime = MDM_TEST_BOOKING_TIME;
        }
        break;

        case PARAM_TYPE_RES_SIZE:
        {
            p_data->ulong_value = MDM_TEST_RES_SIZE;
        }
        break;

        case PARAM_TYPE_RECORD_DURATION:
        {
            p_data->ulong_value = MDM_TEST_RECORD_DURATION;
        }
        break;

        case PARAM_TYPE_LAST_PLAYBACK_POS:
        {
            p_data->ulong_value = MDM_TEST_LAST_PLAYBACK_POS;
        }
        break;

        case PARAM_TYPE_REC_EXCEPTION:
        {
            p_data->ulong_value = MDM_TEST_REC_EXCEPTION;
        }
        break;

        case PARAM_TYPE_REMINDER_STATUS:
        {
            p_data->ulong_value = API_MDM_REMINDER_STATE_REMINDER_TRIGGERED;
        }
        break;

        case PARAM_TYPE_BOOKING_DISK_QUOTA_NAME:
        {
            sprintf((char *)sys_string, MDM_TEST_BOOKING_DISK_QUOTA_NAME);

            status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &g_sysstr_handle);
            if (MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("Failed to create BOOKING_DISK_QUOTA_NAME system string"));
                break;
            }
            else
            {
                p_data->sys_string = g_sysstr_handle;
            }
        }
        break;

        case PARAM_TYPE_CONTENT_URI:
        {
            sprintf((char *)sys_string, MDM_TEST_CONTENT_URI);

            status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &g_sysstr_handle);
            if (MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("Failed to create CONTENT_URI system string"));
                break;
            }
            else
            {
                p_data->sys_string = g_sysstr_handle;
            }
        }
        break;

        case PARAM_TYPE_REPORTED_VIEWED:
        {
            sprintf((char *)sys_string, MDM_TEST_REPORTED_VIEWED);

            status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &g_sysstr_handle);
            if (MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("Failed to create CONTENT_URI system string"));
                break;
            }
            else
            {
                p_data->sys_string = g_sysstr_handle;
            }
        }
        break;

        case PARAM_TYPE_RESTRICTED:
        {
            p_data->bool_value  = true;
        }
        break;

        case PARAM_TYPE_IS_PLAYING:
        {
            p_data->bool_value  = true;
        }
        break;

        case PARAM_TYPE_BOOKING_KEEP:
        {
            p_data->bool_value  = true;
        }
        break;

        case PARAM_TYPE_BOOKING_LOCK:
        {
            p_data->bool_value  = true;
        }
        break;

        case PARAM_TYPE_IS_VIEWED:
        {
            p_data->bool_value  = true;
        }
        break;

        case PARAM_TYPE_PDL_DOWNLOAD_STATUS:
        {
            p_data->ulong_value = API_MDM_DOWNLOAD_STATUS_DOWNLOADING;
        }
        break;

        case PARAM_TYPE_PDL_PLAYBACK_AVAILABLE:
        {
            p_data->bool_value  = true;
        }
        break;

        case PARAM_TYPE_OPCODEDOWNLOAD_EXCEPTION_CODE:
        {
            p_data->ulong_value = MDM_TEST_DOWNLOAD_EXCEPTION_CODE;
        }
        break;

        case PARAM_TYPE_DISK_ESTIMATED_SIZE:
        {
            p_data->ulong_value = MDM_TEST_DISK_ESTIMATED_SIZE;
        }
        break;

        case PARAM_TYPE_IS_FULLY_VIEWED:
        {
            p_data->bool_value = true;
        }
        break;

        case PARAM_TYPE_HEP_PURCHASED:
        {
            p_data->bool_value = true;
        }
        break;

        case PARAM_TYPE_SIGNUP_CRID_INFO:
        {
            sprintf((char *)sys_string, MDM_TEST_SIGNUP_CRID_INFO);

            status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &g_sysstr_handle);
            if (MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("Failed to create CONTENT_URI system string"));
                break;
            }
            else
            {
                p_data->sys_string = g_sysstr_handle;
            }
        }
        break;

        case PARAM_TYPE_OPPV_OPCODE:
        {
            sprintf((char *)sys_string, MDM_TEST_OPPV_OPCODE);

            status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &g_sysstr_handle);
            if (MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("Failed to create CONTENT_URI system string"));
                break;
            }
            else
            {
                p_data->sys_string = g_sysstr_handle;
            }
        }
        break;

        case PARAM_TYPE_IPPV_FLAG:
        {
            p_data->bool_value = true;
        }
        break;

        case PARAM_TYPE_OPPV_FLAG:
        {
            p_data->bool_value = true;
        }
        break;

        case PARAM_TYPE_SERVICE_TYPE:
        {
            p_data->ulong_value = API_MDM_SERVICE_TYPE_DATA_BROADCAST;
        }
        break;

        case PARAM_TYPE_PDL_CONTENT_TYPE:
        {
            p_data->ulong_value = API_MDM_PDL_CONTENT_TYPE_MARKETING_VIDEO;
        }
        break;

    }

    MDM_LOG_FN_EXIT(status);
    return status;
}


/******************************************************************************
 *  Function Name : MDM_MOCK_NAVTOOL_GetMockData
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 *****************************************************************************/
static void MDM_MOCK_Nav_GetChannelIDSysLocator(
                    NAVT_REQUESTED_DATA_TYPES *     p_data)
{
    NAVT_STATUS             status = NAVT_STATUS_INVALID_PARAMS;
    SYSTEMLOCATOR_Handle    sys_locator_handle;
    NAVT_ULONG              id[3] = {222,11,5}; /* Network ID, Transport Stream ID, Service ID */

    MDM_DECLARE_FUNCTION("MDM_MOCK_Nav_GetChannelIDSysLocator");
    MDM_LOG_FN_ENTRY();

    if(SYSTEMLOCATOR_STATUS_OK !=
        SYSTEMLOCATOR_CreateEmpty(
                SYSTEMLOCATOR_PROTOCOL_DVB,
                SYSTEMLOCATOR_TYPE_SERVICE,
                &sys_locator_handle))
    {
        MDM_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
        status = NAVT_STATUS_NOT_OK;
    }
    else if (SYSTEMLOCATOR_STATUS_OK !=
                SYSTEMLOCATOR_SetIntegerProperty(
                        sys_locator_handle,
                        SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,
                        id[0]))
    {
        MDM_LOG_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
        status = NAVT_STATUS_NOT_OK;
    }
    else if (SYSTEMLOCATOR_STATUS_OK !=
                SYSTEMLOCATOR_SetIntegerProperty(
                        sys_locator_handle,
                        SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,
                        id[1]))
    {
        MDM_LOG_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
        status = NAVT_STATUS_NOT_OK;
    }
    else if (SYSTEMLOCATOR_STATUS_OK !=
                SYSTEMLOCATOR_SetIntegerProperty(
                        sys_locator_handle,
                        SYSTEMLOCATOR_PROPID_I_SERVICE_ID,
                        id[2]))
    {
        MDM_LOG_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
        status = NAVT_STATUS_NOT_OK;
    }
    else
    {
        p_data->sys_locator = sys_locator_handle;
        status = NAVT_STATUS_OK;
    }

    MDM_LOG_FN_EXIT(status);
}

/******************************************************************************
 *  Function Name : MDM_MOCK_Nav_GeProgramIDSysLocator
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 *****************************************************************************/
static void MDM_MOCK_Nav_GeProgramIDSysLocator(
                    NAVT_REQUESTED_DATA_TYPES *     p_data)
{
    NAVT_STATUS             status = NAVT_STATUS_INVALID_PARAMS;
    SYSTEMLOCATOR_Handle    sys_locator_handle;
    NAVT_ULONG              id[4] = {222,11,5,202}; /* Network ID, Transport Stream ID, Service ID, Event ID */

    MDM_DECLARE_FUNCTION("MDM_MOCK_Nav_GeProgramIDSysLocator");
    MDM_LOG_FN_ENTRY();

    if(SYSTEMLOCATOR_STATUS_OK !=
        SYSTEMLOCATOR_CreateEmpty(
                SYSTEMLOCATOR_PROTOCOL_DVB,
                SYSTEMLOCATOR_TYPE_PROGRAMME,
                &sys_locator_handle))
    {
        MDM_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
        status = NAVT_STATUS_NOT_OK;
    }
    else if (SYSTEMLOCATOR_STATUS_OK !=
                SYSTEMLOCATOR_SetIntegerProperty(
                        sys_locator_handle,
                        SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,
                        id[0]))
    {
        MDM_LOG_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
        status = NAVT_STATUS_NOT_OK;
    }
    else if (SYSTEMLOCATOR_STATUS_OK !=
                SYSTEMLOCATOR_SetIntegerProperty(
                        sys_locator_handle,
                        SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,
                        id[1]))
    {
        MDM_LOG_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
        status = NAVT_STATUS_NOT_OK;
    }
    else if (SYSTEMLOCATOR_STATUS_OK !=
                SYSTEMLOCATOR_SetIntegerProperty(
                        sys_locator_handle,
                        SYSTEMLOCATOR_PROPID_I_SERVICE_ID,
                        id[2]))
    {
        MDM_LOG_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
        status = NAVT_STATUS_NOT_OK;
    }
    else if (SYSTEMLOCATOR_STATUS_OK !=
                SYSTEMLOCATOR_SetIntegerProperty(
                        sys_locator_handle,
                        SYSTEMLOCATOR_PROPID_I_EVENT_ID,
                        id[3]))
    {
        MDM_LOG_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
        status = NAVT_STATUS_NOT_OK;
    }
    else
    {
        p_data->sys_locator = sys_locator_handle;
        status = NAVT_STATUS_OK;
    }

    MDM_LOG_FN_EXIT(status);
}



