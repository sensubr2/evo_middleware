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
*  File Name            : mdm_mock_cmdc.c
*  Author               : Mahind PG
*  Originated           : 25/12/11
*
*  Description          : This file has stubs & Mock data for CMDC Queries.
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

/*API Include*/
#include "apitype.h"
#include "apixdbg.h"

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_xml.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "memman_api.h"
#include "diag_log.h"


/* MDM API Includes */
#include "apimdm.h"
#include "apitype.h"
#include "apiofs.h"
#include "sqlite3.h"
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"

/* MDM External Includes */
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "cmdc_property.h"
#include "cmdc_filter_sort.h"

/* MDM External Includes */
#include "content_util.h"
#include "xtvtypes.h"
#include "x37_ctlg.h"
#include "x37_common.h"
#include "pcdb.h"
#include "pcdbif.h"
#include "sam.h"


/* MDM Internal Includes */
#include "mdm_internal.h"
#include "mdm_log.h"
#include "apiofs.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_utils.h"
#include "mdm_interface.h"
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

#include "mdm_mock_cmdc.h"
#include "mdm_test_internal.h"

static uint32_t f_request_handle    = 0xE000;

static uint32_t f_response_handle   = 0xEC000;

static uint32_t property_coll_id    = 0xC00;

static uint32_t property_id         = 0xD00;

uint32_t    g_image_count = 1;

uint16_t    g_service_id = 1;

uint32_t    g_dynamic_change_case;

uint8_t     is_chl_test_case_enalbed = false;

typedef struct _MDM_TEST_CMDC_CALLBACK_INFO_
{
    CMDC_API_Request_Handle      p_request_handle;
    CMDC_API_UserTag             user_tag;
    CMDC_API_ResponseListenerCb  mdm_calback;
}MDM_TEST_CMDC_CALLBACK_INFO;

typedef struct _MDM_TEST_CMDC_PROPERTY_MAPPING_
{
    uint32_t    property_id;
    uint32_t    num_elements;
    uint8_t     cmdc_prop_string[50];
} MDM_TEST_CMDC_PROPERTY_MAPPING;

MDM_TEST_CMDC_CALLBACK_INFO cmdc_calback_info[MDM_TEST_CMDC_MAX_REQUEST_AT_A_TIME];

MDM_TEST_CMDC_PROPERTY_MAPPING  mdm_cmdc_mapping[] =
{
    {API_MDM_METADATA_BASE_CONTENT_DATA,                1,  "BASE_CONTENT_DATA"},
    {API_MDM_METADATA_SYNOPSIS,                         1, "SYNOPSIS"},
    {API_MDM_METADATA_SHORT_SYNOPSIS,                   1, "SHORT_SYNOPSIS"},
    {API_MDM_METADATA_LONG_SYNOPSIS,                    1, "LONG_SYNOPSIS"},
    {API_MDM_METADATA_MARKETING_MSG,                    1, "MARKETING_MSG"},
    {API_MDM_METADATA_BROADCASTER,                      1, "BROADCASTER"},
    {API_MDM_METADATA_SUBTITLE_LANG_LIST,               1, "SUBTITLE_LANG_LIST"},
    {API_MDM_METADATA_KEYWORDS_LIST,                    1, "KEYWORDS_LIST"},
    {API_MDM_METADATA_AWARDS_LIST,                      1, "AWARDS_LIST"},
    {API_MDM_METADATA_CRITICS_REVIEW_LIST,              1, "CRITICS_REVIEW_LIST"},
    {API_MDM_METADATA_COPY_PROTECTION,                  1, "COPY_PROTECTION"},
    {API_MDM_METADATA_HDCP,                             1, "HDCP"},
    {API_MDM_METADATA_MACROVISION,                      1, "MACROVISION"},
    {API_MDM_METADATA_AUDIO_LANG_LIST,                  1, "AUDIO_LANG_LIST"},
    {API_MDM_METADATA_DRM_FLAGS,                        1, "DRM_FLAGS"},
    {API_MDM_METADATA_AUDIO_DECRIPTION,                 1, "AUDIO_DECRIPTION"},
    {API_MDM_METADATA_CREDIT_MEDIALIST,                 1, "CREDIT_MEDIALIST"},
    {API_MDM_METADATA_SCORE,                            1, "SCORE"},
    {API_MDM_METADATA_LOCATOR,                          1, "LOCATOR"},
    {API_MDM_METADATA_CONTENT_ID_EXPIRY,                1, "CONTENT_ID_EXPIRY"},
    {API_MDM_METADATA_SERIES_ID_EXPIRY,                 1, "SERIES_ID_EXPIRY"},
    {API_MDM_METADATA_MIXSOURCE,                        1, "MIXSOURCE"},
    {API_MDM_METADATA_MIXCONTENTID,                     1, "MIXCONTENTID"},
    {API_MDM_METADATA_CREDITLIST,                       1, "CREDITLIST"},
    {API_MDM_METADATA_WEBKEY_INFO_LIST,                 1, "WEBKEY_INFO_LIST"},
    {API_MDM_METADATA_MEDIA_INFO_LIST,                  1, "MEDIA_INFO_LIST"},
    {API_MDM_METADATA_COLLAPSING_LOCATOR,               1, "COLLAPSING_LOCATOR"},
    {API_MDM_METADATA_GENRE_LIST,                       1, "GENRE_LIST"},
    {API_MDM_METADATA_RELATED_MATERIAL_LIST,            1, "RELATED_MATERIAL_LIST"},
    {API_MDM_METADATA_ORDERNUM,                         1, "ORDERNUM"},
    {API_MDM_METADATA_SUBTITLE_HOH,                     1, "SUBTITLE_HOH"},
    {API_MDM_METADATA_CONTENT_USAGE,                    1, "CONTENT_USAGE"},
    {API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY,        1, "CONTENT_INSTANCE_DELIVERY"},
    {API_MDM_METADATA_BASE_OFFER,                       1, "BASE_OFFER"},
    {API_MDM_METADATA_OFFER_FECM,                       1, "OFFER_FECM"},
    {API_MDM_METADATA_BASE_CLASSIFICATION,              1, "BASE_CLASSIFICATION"},
    {API_MDM_METADATA_CLASSIFICATION_DESCRIPTION,       1, "CLASSIFICATION_DESCRIPTION"},
    {API_MDM_METADATA_CLASSIFICATION_SOFT_KEY_NAME,     1, "CLASSIFICATION_SOFT_KEY_NAME"},
    {API_MDM_METADATA_CLASSIFICATION_FILTERS,           1, "CLASSIFICATION_FILTERS"},
    {API_MDM_METADATA_CLASSIFICATION_MEDIALIST,         1, "CLASSIFICATION_MEDIALIST"},
    {API_MDM_METADATA_OFFER_DRM_FLAGS,                  1, "OFFER_DRM_FLAGS"},
    {API_MDM_METADATA_OFFER_FECM_LENGTH,                1, "OFFER_FECM_LENGTH"},
    {API_MDM_METADATA_CONTENT_URI,                      1, "CONTENT_URI"},
    {API_MDM_METADATA_CLASSIFICATION_ID,                1, "CLASSIFICATION_ID"},
    {API_MDM_METADATA_CLASSIFICATION_NUM_OF_CONTENTS,   1, "CLASSIFICATION_NUM_OF_CONTENTS"},
    {API_MDM_METADATA_CLASSIFICATION_LEAF_INFORMATION,  1, "CLASSIFICATION_LEAF_INFORMATION"},
    {API_MDM_METADATA_CATALOGUE_ID,                     1, "CATALOGUE_ID"},
    {API_MDM_METADATA_CLASSIFICATION_ROOT_TYPE,         1, "CLASSIFICATION_ROOT_TYPE"},
    {API_MDM_METADATA_EXTENDED_DESCRIPTION,             1, "EXTENDED_DESCRIPTION"},
    {API_MDM_METADATA_OFFER_NAME,                       1, "OFFER_NAME"},
    {API_MDM_METADATA_OFFER_PRIORITY,                   1, "OFFER_PRIORITY"},
    {API_MDM_METADATA_CONTENT_CLASSIFICATION_KEYS,      1, "CONTENT_CLASSIFICATION_KEYS"}
};


void MDM_TEST_CMDC_Callback(void);


/******************************************************************************/
/** @cond PUBLIC_API */
/*!
 * @brief
 *  Initialize CMDC Client library
 *  This should be called before any call the CMDC client is made.
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_API_Init() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_API_Init() failed
 */
/******************************************************************************/
SYSTEM_STATUS CMDC_API_Init(void)
{
   return CMDC_API_STATUS_OK;
}

/******************************************************************************/
/******************************************************************************/
SYSTEM_STATUS CMDC_API_PB_Init(void)
{
    uint32_t    cmdc_idx;

    for(cmdc_idx = 0; cmdc_idx < MDM_TEST_CMDC_MAX_REQUEST_AT_A_TIME; cmdc_idx++)
    {
        cmdc_calback_info[cmdc_idx].p_request_handle    = CMDC_API_INVALID_HANDLE;
        cmdc_calback_info[cmdc_idx].mdm_calback         = NULL;
        cmdc_calback_info[cmdc_idx].user_tag            = CMDC_API_INVALID_HANDLE;
    }

    return CMDC_API_STATUS_OK;
}


/******************************************************************************/
/******************************************************************************/
SYSTEM_STATUS CMDC_API_SetClientInfo(SYSTEMSTRING_Handle stb_id, SYSTEMSTRING_Handle household_id)
{
   return CMDC_API_STATUS_OK;
}

/******************************************************************************/
/******************************************************************************/
SYSTEM_STATUS CMDC_API_PB_SetClientInfo(SYSTEMSTRING_Handle stb_id, SYSTEMSTRING_Handle household_id)
{
    return CMDC_API_STATUS_OK;
}

/******************************************************************************/
/******************************************************************************/
SYSTEM_STATUS CMDC_API_Register_Client(char *component_name,
                                       CMDC_API_Client_Handle *client_handle)
{
   *client_handle = 0x100;
   return CMDC_API_STATUS_OK;
}

/******************************************************************************/
/******************************************************************************/
SYSTEM_STATUS CMDC_API_Create_PropertyId(const uint8_t *object_name,
                                         const uint8_t *property_name,
                                         uint32_t *prop_id)
{
   *prop_id = property_id;
   property_id++;
   return CMDC_API_STATUS_OK;
}
/******************************************************************************/
/******************************************************************************/

SYSTEM_STATUS CMDC_API_Create_PropertyCollection(       CMDC_API_Client_Handle client_handle,
                                                      uint32_t numpropIDs,
                                                      uint32_t * propIDList,
                                                      CMDC_API_PropertyCollection_Handle *propCollectionHandle )
{
     MDM_DECLARE_FUNCTION("CMDC_API_Create_PropertyCollection");
     MDM_LOG_FN_ENTRY();

    *propCollectionHandle = property_coll_id;
    property_coll_id++;

    MDM_LOG_INFO1(("MetaData Handle: 0x%X", *propCollectionHandle));

    MDM_LOG_FN_EXIT(CMDC_API_STATUS_OK);
    return CMDC_API_STATUS_OK;
}

/******************************************************************************/
/******************************************************************************/
SYSTEM_STATUS CMDC_API_Create_RequestHandle( CMDC_API_Client_Handle client_handle, CMDC_API_Request_Handle *request_handle)
{
    MDM_DECLARE_FUNCTION("CMDC_API_Create_RequestHandle");
    MDM_LOG_FN_ENTRY();

   *request_handle = f_request_handle;
   f_request_handle++;

   MDM_LOG_INFO1(("request_handle: 0x%X", *request_handle));

   MDM_LOG_FN_EXIT(CMDC_API_STATUS_OK);
   return CMDC_API_STATUS_OK;
}



/******************************************************************************/
/** @cond PUBLIC_API */
/*!
 * @brief
 * Configure the request by providing PropCollectionHandle and/or Property Set ID.
 * and Other Params eg., RetrievalType, Callback.
 *
 * 1) This API can be called multiple times for a single request - if caller wants to reuse the same request_handle.
 * 2) To update the config params, caller can query the params set for this request_handle using CMDC_API_Retrieve_Request_Params()
 *   and update only the params whatever caller wanted using this same API.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 * @param[in]
 * configPropName - currently possible value is CMDC_API_REQUEST_CONFIG_PARAMS.
 * @param[in]
 * configPropValue - Reference to the structure of CMDC_API_Request_Config_Params_t
 *
 *
 * @retval CMDC_API_STATUS_OK -    if configuring the request for the request_handle is successful.
 * @retval CMDC_API_STATUS_FAILED - if configuring is failed due to invalid/NULL values for request_handle or configPropName or configPropValue. */
/******************************************************************************/
SYSTEM_STATUS CMDC_API_Configure_Request(CMDC_API_Request_Handle request_handle,
                                                   CMDC_API_Config_Parameter_Name_t configPropName,
                                                   void * configPropValue)
{
    CMDC_API_Request_Config_Params_t *  config = (CMDC_API_Request_Config_Params_t*)configPropValue;
    uint8_t                             cmdc_idx;
    bool                                b_req_already_done = false;

    MDM_DECLARE_FUNCTION("CMDC_API_Configure_Request");
    MDM_LOG_FN_ENTRY();

    CU_ASSERT_EQUAL((config->prop_collection_handle) >> 8, (property_coll_id) >> 8);

    for(cmdc_idx = 0; cmdc_idx < MDM_TEST_CMDC_MAX_REQUEST_AT_A_TIME; cmdc_idx++)
    {

        if(cmdc_calback_info[cmdc_idx].p_request_handle == request_handle)
        {
            cmdc_calback_info[cmdc_idx].p_request_handle    = request_handle;
            cmdc_calback_info[cmdc_idx].user_tag            = config->user_tag;
            cmdc_calback_info[cmdc_idx].mdm_calback         = config->callback;

            b_req_already_done = true;
            break;
        }
    }

    if(!b_req_already_done)
    {
        MDM_LOG_INFO1(("CMDC Handle 0x%X request_handle 0x%X user_tag 0x%X prop_collection_handle: 0x%X",
                            cmdc_calback_info[cmdc_idx].p_request_handle,
                            request_handle,
                            config->user_tag,
                            config->prop_collection_handle));

       for(cmdc_idx = 0; cmdc_idx < MDM_TEST_CMDC_MAX_REQUEST_AT_A_TIME; cmdc_idx++)
       {

           if(cmdc_calback_info[cmdc_idx].p_request_handle == CMDC_API_INVALID_HANDLE)
           {
               cmdc_calback_info[cmdc_idx].p_request_handle    = request_handle;
               cmdc_calback_info[cmdc_idx].user_tag            = config->user_tag;
               cmdc_calback_info[cmdc_idx].mdm_calback         = config->callback;
               break;
           }
        }
    }

   MDM_LOG_FN_EXIT(CMDC_API_STATUS_OK);
   return CMDC_API_STATUS_OK;
}


/******************************************************************************/
/******************************************************************************/
SYSTEM_STATUS CMDC_API_Set_FilterParams(CMDC_API_Request_Handle request_handle,
                                              uint32_t num_filters,
                                              CMDC_API_Filter_Info_t *filter_info )
{
    MDM_DECLARE_FUNCTION("CMDC_API_Set_FilterParams");
    MDM_LOG_FN_ENTRY();

   MDM_LOG_FN_EXIT(CMDC_API_STATUS_OK);
   return CMDC_API_STATUS_OK;
}



/******************************************************************************/
/******************************************************************************/
SYSTEM_STATUS CMDC_API_Clear_Filter(CMDC_API_Request_Handle request_handle,
                                        uint32_t num_filters,
                                        CMDC_API_Filter_Params_t *filter_params)
{
   return CMDC_API_STATUS_OK;
}

/******************************************************************************/
/** @cond PUBLIC_API */
/*!
 * @brief
 * Causes tha actual request to be performed.
 * 1) CMDC-C takes all the properties associated in the CMDC_API_Request_Configure()
 * 2) CMDC-C gets filter and sort params associated to the request handle.
 * 3) Validate all the above parameters at each API level and here as well - if required
 * 4) Build the request string for CMDC Server using the above (1) to (3)
 * 5) Perform the request - which is: Send the request to CMDC Server.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 *
 *
 * @retval CMDC_API_STATUS_OK - if request is performed successfully.
 * @retval CMDC_API_STATUS_FAILED - if request is failed, because if parameters are not good or if CMDC is sleeping
 *                                or if a request is already going on for the same request_handle.
 * @retval CMDC_API_STATUS_REQUEST_IN_PROGRESS - if the same request_handle is already requested to 'Perform' and in progress for send / receive.
 */
/******************************************************************************/
SYSTEM_STATUS CMDC_API_Perform_Request(CMDC_API_Request_Handle request_handle)
{
    API_MDM_NOTIFY_RESPONSE response ={0};
    API_MDM_ERROR_RESPONSE  *error_response;
    uint8_t index_l;

   MDM_DECLARE_FUNCTION("CMDC_API_Perform_Request");
   MDM_LOG_FN_ENTRY();

    if(is_chl_test_case_enalbed)
    {
       for(index_l = 0; index_l < 5; index_l++)
       {
           if(cmdc_calback_info[index_l].p_request_handle == request_handle)
           {
                if(g_dynamic_change_case & MDM_TEST_DYNAMIC_TOC_ERROR_MSG)
                {
                    error_response = malloc(sizeof(error_response));

                    response.status  = CMDC_API_STATUS_FAILED;
                    error_response->error_id = API_MDM_ERROR_ID_GENERAL;
                    response.error_response = error_response;
                }
                else
                {
                    response.status  = CMDC_API_STATUS_OK;
                    response.error_response = NULL;
                }

                response.user_tag = cmdc_calback_info[index_l].user_tag;
                response.request_handle = cmdc_calback_info[index_l].p_request_handle;
                response.response_handle = index_l + 1;


                if(g_dynamic_change_case & MDM_TEST_DYNAMIC_SERVICE_ADDITION)
                {
                    response.total = 60;
                }
                else if(g_dynamic_change_case & MDM_TEST_DYNAMIC_SERVICE_DELETION)
                {
                    response.total = 40;
                }
                else if(g_dynamic_change_case & MDM_TEST_DYNAMIC_TOC_ERROR_MSG)
                {
                    /* nop */
                    MDM_LOG_INFO1(("Error toc msg posted"));
                }
                else if(g_dynamic_change_case & MDM_TEST_DYNAMIC_TOC_ZERO_SERVICES)
                {
                    response.total = 0U;
                    g_dynamic_change_case &= ~MDM_TEST_DYNAMIC_TOC_ZERO_SERVICES;
                }
                else
                {
                    response.total = 50;
                }

                cmdc_calback_info[index_l].mdm_calback((CMDC_API_Notify_Response_t*)&response);
                break;
           }
       }
    }

   MDM_LOG_FN_EXIT(CMDC_API_STATUS_OK);
   return CMDC_API_STATUS_OK;
}

/******************************************************************************/
/******************************************************************************/
SYSTEM_STATUS CMDC_API_Get_PropertyCount(CMDC_API_Object_Handle object_handle, uint32_t propID, uint32_t* numElmts)
{
     MDM_DECLARE_FUNCTION("CMDC_API_Get_PropertyCount");
     MDM_LOG_FN_ENTRY();

     MDM_LOG_INFO1(("numElmts: 0x%X", *numElmts));

     if( NULL != numElmts)
     {
         if(propID == CMDC_API_PROPERTY_SERVICE_OBJECT)
         {
             *numElmts = 5;
         }
         else
         {
             *numElmts = 1; //TBD
         }
     }

    MDM_LOG_FN_EXIT(CMDC_API_STATUS_OK);
   return CMDC_API_STATUS_OK;
}


/******************************************************************************/
/******************************************************************************/
SYSTEM_STATUS CMDC_API_Get_PropertyObject (CMDC_API_Object_Handle object_handle,
                                                    uint32_t property_id,
                                                    uint32_t index,
                                                    uint32_t *numElmts,
                                                    CMDC_API_Object_Handle* values)
{
    uint32_t loop_index = 0U;

        MDM_DECLARE_FUNCTION("CMDC_API_Get_PropertyObject");
        MDM_LOG_FN_ENTRY();

        if(CMDC_API_PROPERTY_SERVICE_OBJECT == property_id)
        {
            for(loop_index = 0U; loop_index < *numElmts; ++loop_index)
            {
                values[loop_index] = loop_index + 1;
            }
        }
        else
        {
            *values = object_handle;
        }

     MDM_LOG_INFO1(("PropertyObject: 0x%X", *values));

    MDM_LOG_FN_EXIT(CMDC_API_STATUS_OK);
    return CMDC_API_STATUS_OK;
}


/******************************************************************************/
/******************************************************************************/
SYSTEM_STATUS CMDC_API_Get_PropertyBool (CMDC_API_Object_Handle object_handle,
                                                      uint32_t property_id,
                                                      uint32_t index,
                                                      uint32_t *numElmts,
                                                      CMDC_API_Boolean_Type_t* values)
{
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_OK;

    MDM_DECLARE_FUNCTION("CMDC_API_Get_PropertyBool");
    MDM_LOG_FN_ENTRY();

    switch(property_id)
    {
        case CMDC_API_PROPERTY_CONTENT_B_CATCH_UP:
        {
            *values = CMDC_API_BOOLEAN_TRUE;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_B_ADULT:
        {
            *values = CMDC_API_BOOLEAN_TRUE;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_B_HDCP:
        {
            *values = CMDC_API_BOOLEAN_TRUE;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_B_MACRO_VISION:
        {
            *values = CMDC_API_BOOLEAN_TRUE;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_IPPV:
        {
            *values = CMDC_API_BOOLEAN_TRUE;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_OPPV:
        {
            *values = CMDC_API_BOOLEAN_TRUE;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION:
        {
            *values = CMDC_API_BOOLEAN_TRUE;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_DRM_FREE:
        {
            *values = CMDC_API_BOOLEAN_TRUE;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_ISU:
        {
            *values = CMDC_API_BOOLEAN_TRUE;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_B_AUDIO_DESCRIPTION:
        {
            *values = CMDC_API_BOOLEAN_TRUE;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_B_MIX_SOURCE:
        {
            *values = CMDC_API_BOOLEAN_TRUE;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_B_MIX_CONTENT_ID:
        {
            *values = CMDC_API_BOOLEAN_TRUE;
        }
        break;

        case CMDC_API_PROPERTY_CLASSIFICATION_B_ADULT:
        {
            *values = CMDC_API_BOOLEAN_TRUE;
        }
        break;

        case CMDC_API_PROPERTY_CLASSIFICATION_B_HIDDEN:
        {
            *values = CMDC_API_BOOLEAN_TRUE;
        }
        break;

        case CMDC_API_PROPERTY_CLASSIFICATION_B_DEFAULT:
        {
            *values = CMDC_API_BOOLEAN_TRUE;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_B_HOH_SUBTITLE:
        {
            *values = CMDC_API_BOOLEAN_TRUE;
        }
        break;

        case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_IPPV:
        {
            *values = CMDC_API_BOOLEAN_TRUE;
        }
        break;

        case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_OPPV:
        {
            *values = CMDC_API_BOOLEAN_TRUE;
        }
        break;

        case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION:
        {
            *values = CMDC_API_BOOLEAN_TRUE;
        }
        break;

        case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_ISU:
        {
            *values = CMDC_API_BOOLEAN_TRUE;
        }
        break;

        case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_DRM_FREE:
        {
            *values = CMDC_API_BOOLEAN_TRUE;
        }
        break;

        case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_HAS_FECM:
        {
            *values = CMDC_API_BOOLEAN_TRUE;
        }
        break;

        case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_BUNDLE:
        {
            *values = CMDC_API_BOOLEAN_TRUE;
        }
        break;

        case CMDC_API_PROPERTY_CLASSIFICATION_B_LEAF:
        {
            *values = CMDC_API_BOOLEAN_TRUE;
        }
        break;

        default:
            MDM_LOG_ERROR(("property_id: 0x%X NOT Handled", property_id));
            cmdc_status = CMDC_API_STATUS_FAILED;
        break;
    }

     MDM_LOG_FN_EXIT(cmdc_status);
     return cmdc_status;
}

/******************************************************************************/
/******************************************************************************/
SYSTEM_STATUS CMDC_API_Create_PropertyString (CMDC_API_Object_Handle object_handle,
                                                       uint32_t property_id,
                                                       uint32_t index,
                                                       uint32_t *numElmts,
                                                       SYSTEMSTRING_Handle* values)
{
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_OK,sys_status=SYSTEMSTRING_STATUS_OK;
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_OK;
    SYSTEMSTRING_Handle     sysstr_handle;
    char                    sys_string[100] = {0};
    SYSTEMSTRING_Handle     handle;
    SYSTEMLANG_ISO639       language;
    char                    *system_string;
    uint8_t                 image_url[255] = {0};

    MDM_DECLARE_FUNCTION("CMDC_API_Create_PropertyString");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1((" property_id: 0x%X",property_id));

    switch(property_id)
    {
        case CMDC_API_PROPERTY_CONTENT_S_PRODUCTION_LOCATION:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_PRODUCTION_LOCATION);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create PRODUCTION_LOCATION system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_S_TITLE:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_TITLE);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create TITLE system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_S_EPISODE_TITLE:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_EPISODE_TITLE);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create EPISODE_TITLE system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_S_SYNOPSIS:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_SYNOPSIS);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create SYNOPSIS system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_S_SHORT_SYNOPSIS:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_SHORT_SYNOPSIS);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create SHORT_SYNOPSIS system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_S_LONG_SYNOPSIS:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_LONG_SYNOPSIS);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create LONG_SYNOPSIS system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_S_MARKETING_MSG:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_MARKETING_MSG);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create MARKETING_MSG system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_S_BROADCASTER:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_BROADCASTER);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create BROADCASTER system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_S_SUBTITLE_LANGS:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_SUBTITLE_LANGS);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create SUBTITLE_LANGS system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_S_KEYWORDS:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_KEYWORDS);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create KEYWORDS system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_S_AWARDS_INFO:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_AWARDS_INFO);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create AWARDS_INFO system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_S_CRITICS_REVIEW:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_CRITICS_REVIEW);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create CRITICS_REVIEW system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_S_AUDIO_LANGS:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_AUDIO_LANG_LIST);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create AUDIO_LANG_LIST system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_DRM_CURRENCY_SYMBOL);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create CURRENCY_SYMBOL system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_MEDIA_S_URI:
        {
            if(!is_chl_test_case_enalbed) /* TBD: Need to Handle Channel Logo properly */
            {
                sprintf((char *)sys_string, MDM_TEST_CMDC_CREDIT_MEDIA_URL);
            }
            else
            {
                /* url will be changed for 6 services which are
                 * from service id 44 - 50
                 */

                if( (g_dynamic_change_case & MDM_TEST_DYNAMIC_URL_CHANGES)
                    && (g_service_id == 45))
                {
                    /* assign some value other than 1 to 50 range. Because
                     * already 1 to 50 services are there. so url will be
                     * assigned from 51 for the services from 44
                     */
                   g_image_count = 51;

                   g_dynamic_change_case &= ~MDM_TEST_DYNAMIC_URL_CHANGES;
                }

                if(g_dynamic_change_case & MDM_TEST_DYNAMIC_MIME_TYPE_CHANGES)
                {
                    sprintf((char *)&sys_string,"http://127.0.0.1/%d.png",g_image_count);

                    /* apply changes only for first 10 services */
                    if(g_image_count >= 10)
                    {
                        /* reset mask */
                        g_dynamic_change_case &= ~ MDM_TEST_DYNAMIC_MIME_TYPE_CHANGES;
                    }
                }
                else
                {
                    sprintf((char *)&sys_string,"http://127.0.0.1/%d.jpg",g_image_count);
                }

                if(100 == g_image_count)
                {
                    g_image_count = 0;
                }

                ++g_image_count;
            }

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create CREDIT_MEDIA_URL system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_S_LOCATOR:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_LOCATOR_STRING);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create CREDIT_MEDIA_URL system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CREDIT_S_PERSON_TITLE:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_CREDIT_PERSONAL_TITLE);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create PERSONAL_TITLE system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CREDIT_S_PERSON_GIVEN_NAME:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_CREDIT_PERSONAL_GIVEN_NAME);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create PERSONAL_GIVEN_NAME system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CREDIT_S_PERSON_FAMILY_NAME:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_CREDIT_PERSONAL_FAMILY_NAME);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create PERSONAL_FAMILY_NAME system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CREDIT_S_ORGANISATION:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_CREDIT_ORGANISATION);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create ORGANISATION system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_S_COLLAPSING_LOCATOR:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_COLLAPSING_LOCATOR);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create COLLAPSING_LOCATOR system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_S_GENRE:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_GENRE_STRING);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create GENRE system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_URI:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_DELIVERY_URL);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create DELIVERY_URL system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_PHYSICAL_CONTENT_ID:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_DELIVERY_PHYSICAL_CONTENT_ID);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create PHYSICAL_CONTENT_ID system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_KEY_FILE_URL:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_DELIVERY_KEY_FILE_URL);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create KEY_FILE_URL system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_DRM_TOKEN:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_DELIVERY_DRM_TOKEN);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create DRM_TOKEN system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_OFFER_S_DESCRIPTION:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_OFFER_DESCRIPTION);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create OFFER_DESCRIPTION system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_OFFER_S_OFFER_PAYLOAD:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_OFFER_S_OFFER_PAYLOAD);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create OFFER_S_OFFER_PAYLOAD system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CLASSIFICATION_S_NAME:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_CLASSIFICATION_NAME);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create CLASSIFICATION_NAME system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CLASSIFICATION_S_KEY:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_CLASSIFICATION_KEY);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create CLASSIFICATION_KEY system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CLASSIFICATION_S_SHORT_NAME:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_SHORT_NAME);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create SHORT_NAME system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CLASSIFICATION_S_RENG_ATTRIBUTES:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_RECOMMENDATION_ATTRI);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create RECOMMENDATION_ATTRI system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CLASSIFICATION_S_DESCRIPTION:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_CLASSIFICATION_DESCRIPTION);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create CLASSIFICATION_DESCRIPTION system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CLASSIFICATION_S_SOFT_KEY_NAME:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_CLASSIFICATION_S_SOFT_KEY_NAME);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create CLASSIFICATION_S_SOFT_KEY_NAME system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_OFFER_NDS_DRM_ATTRI_CURRENCY_SYMBOL);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create OFFER_NDS_DRM_ATTRI_CURRENCY_SYMBOL system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_S_URI:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_CONTENT_S_URI);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create CONTENT_S_URI system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CLASSIFICATION_S_ROOT_TYPE:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_CLASSIFICATION_S_ROOT_TYPE);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create CLASSIFICATION_S_ROOT_TYPE system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_OFFER_S_NAME:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_OFFER_S_NAME);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create OFFER_S_NAME system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_MEDIA_S_MIME_TYPE:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_CHL_MIME_TYPE);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create MEDIA_S_MIME_TYPE system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_S_CLASSIFICATION_KEY:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_CONTENT_CLASSIFICATION_KEY);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create CONTENT_CLASSIFICATION_KEY system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_S_PROVIDER:
        {
            sprintf((char *)sys_string, MDM_TEST_CMDC_CONTENT_S_PROVIDER);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create CONTENT_S_PROVIDER system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;


        case CMDC_API_PROPERTY_SERVICE_S_LOCATOR:
        {
            /* Nothing to do*/
        }
         break;

         case CMDC_API_PROPERTY_CATALOGUE_S_ID:
        {
            uint8_t *                       catalogue_id_str = "7";
            SYSTEMSTRING_Handle*            catalogue_id;

            strcpy((char *)sys_string, catalogue_id_str);

            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)sys_string,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create CONTENT_CLASSIFICATION_KEY system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
            #if 0
            sys_status = SYSTEMSTRING_Create(catalogue_id_str,
                                          (uint8_t)strlen((const int8_t *)catalogue_id_str),
                                          SYSTEMSTRING_ENCODING_UTF8,
                                          language,
                                          true,
                                          catalogue_id);

            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
                MDM_LOG_ERROR(("SYSTEMSTRING_Create failed"));
            }
            #endif
        }
        break;
        case CMDC_API_PROPERTY_ON_DEMAND_SERVER_S_URI:
        {
            uint8_t                image_url[255];
            SYSTEMSTRING_Handle            url_str_handle;

            memset(&image_url,0,255);
            sprintf((char *)&image_url,"http://127.0.0.1:8080");


            mdm_status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)image_url,
                                    &sysstr_handle);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to create CONTENT_CLASSIFICATION_KEY system string"));
                cmdc_status = CMDC_API_STATUS_FAILED;
            }
            else
            {
                *values = sysstr_handle;
            }
        }
        break;
        default:
            MDM_LOG_ERROR(("property_id: 0x%X NOT Handled", property_id));
            cmdc_status = CMDC_API_STATUS_FAILED;
        break;
    }

     MDM_LOG_FN_EXIT(cmdc_status);
     return cmdc_status;
}

/******************************************************************************/
/******************************************************************************/
SYSTEM_STATUS CMDC_API_Create_PropertyLocator (CMDC_API_Object_Handle object_handle,
                                                           uint32_t property_id,
                                                           uint32_t index,
                                                           uint32_t *numElmts,
                                                           SYSTEMLOCATOR_Handle* values)
{
   uint16_t                Org_nwid = 1000;
   uint16_t                transport_stream_id = 1001;
   uint16_t                network_id = 0x1110;
   SYSTEMLOCATOR_Handle    sys_locator_handle;
   SYSTEM_STATUS           status = CMDC_API_STATUS_OK;

   MDM_DECLARE_FUNCTION("CMDC_API_Create_PropertyLocator");
   MDM_LOG_FN_ENTRY();

   if(CMDC_API_PROPERTY_SERVICE_SYSLOC_CHANNEL == property_id)
   {
       if(SYSTEMLOCATOR_STATUS_OK !=
           SYSTEMLOCATOR_CreateEmpty(
                   SYSTEMLOCATOR_PROTOCOL_DVB,
                   SYSTEMLOCATOR_TYPE_SERVICE,
                   &sys_locator_handle))
       {
           MDM_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
           status = CMDC_API_STATUS_FAILED;
       }
       else if (SYSTEMLOCATOR_SetIntegerProperty(sys_locator_handle,
                               SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,
                               (uint32_t)network_id) != SYSTEMLOCATOR_STATUS_OK)
       {
           MDM_LOG_ERROR(("SYSTEMLOCATOR_SetIntegerProperty failed"));
       }

       else if (SYSTEMLOCATOR_STATUS_OK !=
                   SYSTEMLOCATOR_SetIntegerProperty(
                           sys_locator_handle,
                           SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,
                           (uint32_t)Org_nwid))
       {
           MDM_LOG_ERROR(("SYSTEMLOCATOR_SetIntegerProperty failed"));
           status = CMDC_API_STATUS_FAILED;
       }
       else if (SYSTEMLOCATOR_STATUS_OK !=
                   SYSTEMLOCATOR_SetIntegerProperty(
                           sys_locator_handle,
                           SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,
                           (uint32_t)transport_stream_id))
       {
           MDM_LOG_ERROR(("SYSTEMLOCATOR_SetIntegerProperty failed"));
           status = CMDC_API_STATUS_FAILED;
       }
       else if (SYSTEMLOCATOR_STATUS_OK !=
                   SYSTEMLOCATOR_SetIntegerProperty(
                           sys_locator_handle,
                           SYSTEMLOCATOR_PROPID_I_SERVICE_ID,
                           (uint32_t)g_service_id))
       {
           MDM_LOG_ERROR(("SYSTEMLOCATOR_SetIntegerProperty failed"));
           status = CMDC_API_STATUS_FAILED;
       }
       else
       {
           *values = sys_locator_handle;
           ++g_service_id;
       }
   }

     MDM_LOG_FN_EXIT(status);
    return status;
}


/******************************************************************************/
/******************************************************************************/
SYSTEM_STATUS CMDC_API_Create_PropertyLang (CMDC_API_Object_Handle object_handle,
                                                           uint32_t property_id,
                                                           uint32_t index,
                                                           uint32_t *numElmts,
                                                           SYSTEMLANG_ISO639 * values )
{
   return CMDC_API_STATUS_OK;
}


/******************************************************************************/
/******************************************************************************/
SYSTEM_STATUS CMDC_API_Create_PropertyTime (CMDC_API_Object_Handle object_handle,
                                                           uint32_t property_id,
                                                           uint32_t index,
                                                           uint32_t *numElmts,
                                                           SYSTEMTIME_TIMEDATE * values )
{
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_OK;

    MDM_DECLARE_FUNCTION("CMDC_API_Create_PropertyTime");
    MDM_LOG_FN_ENTRY();

    switch(property_id)
    {
        case CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_SYSTIME_LAST_OFFER_ENDDATETIME:
        {
            *values = MDM_TEST_CMDC_DRM_LAST_OFFER_ENDDATETIME;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_SYSTIME_RENTAL_DURATION:
        {
            *values = MDM_TEST_CMDC_DRM_RENTAL_DURATION;
        }
        break;

        case CMDC_API_PROPERTY_OFFER_SYSTIME_START_DATETIME:
        {
            *values = MDM_TEST_CMDC_OFFER_SYSTIME_START_DATETIME;
        }
        break;

        case CMDC_API_PROPERTY_OFFER_SYSTIME_EXPIRY_DATETIME:
        {
            *values = MDM_TEST_CMDC_OFFER_SYSTIME_EXPIRY_DATETIME;
        }
        break;

        case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_SYSTIME_RENTAL_DURATION:
        {
            *values = MDM_TEST_CMDC_OFFER_NDS_DRM_ATTRI_RENTAL_DURATION;
        }
        break;

        case CMDC_API_PROPERTY_OFFER_SYSTIME_LASTBUY_DATETIME:
        {
            *values = MDM_TEST_CMDC_OFFER_LASTBUY_DATETIME;
        }
        break;

        default:
            MDM_LOG_ERROR(("property_id: 0x%X NOT Handled", property_id));
            cmdc_status = CMDC_API_STATUS_FAILED;
        break;
    }

    MDM_LOG_FN_EXIT(cmdc_status);
    return cmdc_status;
}


/******************************************************************************/
/******************************************************************************/
SYSTEM_STATUS CMDC_API_Get_PropertyInt (CMDC_API_Object_Handle object_handle,
                                                   uint32_t property_id,
                                                   uint32_t index,
                                                   uint32_t *numElmts,
                                                   uint32_t* values)
{
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_OK;

    MDM_DECLARE_FUNCTION("CMDC_API_Get_PropertyInt");
    MDM_LOG_FN_ENTRY();

    switch(property_id)
    {
        case CMDC_API_PROPERTY_CONTENT_I_TYPE:
        {
            *values = CMDC_API_CONTENT_TYPE_GROUP;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_I_SOURCE:
        {
            *values = CMDC_API_PB_CONTENT_SOURCE_VOD;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_I_GROUP_TYPE:
        {
            *values = CMDC_API_PB_CONTENT_GROUP_TYPE_SERIES;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_I_AUDIO_TYPE:
        {
            *values = CMDC_API_PB_AUDIO_TYPE_STEREO;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_I_ASPECT_RATIO:
        {
            *values = CMDC_API_PB_ASPECT_RATIO_16_9;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT:
        {
            *values = CMDC_API_PB_CONTENT_VIDEO_FORMAT_3D;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID:
        {
            *values = MDM_TEST_CMDC_I_DVB_EVENT_ID;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_I_DURATION:
        {
            *values = MDM_TEST_CMDC_I_DURATION;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_I_SEASON_NUMBER:
        {
            *values = MDM_TEST_CMDC_I_SEASON_NUMBER;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_I_EPISODE_NUMBER:
        {
            *values = MDM_TEST_CMDC_I_EPISODE_NUMBER;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_I_NO_OF_MEMBERS:
        {
            *values = MDM_TEST_CMDC_I_NO_OF_MEMBERS;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_I_PRODUCTION_YEAR:
        {
            *values = MDM_TEST_CMDC_I_PRODUCTION_YEAR;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_I_SERIES_ID:
        {
            *values = MDM_TEST_CMDC_I_SERIES_ID;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_I_STAR_RATING:
        {
            *values = MDM_TEST_CMDC_I_STAR_RATING;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_I_COPY_PROTECTION:
        {
            *values = API_MDM_COPY_PROTECTION_TYPE_COPY_ONCE;
        }
        break;

        case CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE:
        {
            *values = API_MDM_MEDIA_TYPE_CHANNEL_LOGO;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_I_SCORE:
        {
            *values = MDM_TEST_CMDC_SCORE_PROPERTY;
        }
        break;

        case CMDC_API_PROPERTY_CREDIT_I_CLASSIFICATION:
        {
            *values = API_MDM_CREDIT_TYPE_DIRECTOR;
        }
        break;

        case CMDC_API_PROPERTY_MATERIAL_I_CLASSSIFICATION_TYPE:
        {
            *values = API_MDM_MATERIAL_CLASSIFICATION_TYPE_LINKED_PVOD;
        }
        break;

        case CMDC_API_PROPERTY_MATERIAL_I_TYPE:
        {
            *values = API_MDM_MEDIA_CONTENT_TYPE_SUPPORTING;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_I_ORDER_NUM:
        {
            *values = MDM_TEST_CMDC_CONTENT_I_ORDER_NUM;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_I_USAGE_TYPE:
        {
            *values = API_MDM_CONTENT_USAGE_TYPE_TRAILER;
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I_DELIVERY_TYPE:
        {
            *values = API_MDM_CONTENT_DELIVERY_TYPE_VODRTSP;
        }
        break;

        case CMDC_API_PROPERTY_OFFER_I_ID:
        {
            *values = MDM_TEST_CMDC_OFFER_I_ID;
        }
        break;

        case CMDC_API_PROPERTY_OFFER_I_PLANNER_RETENTION_DAYS:
        {
            *values = MDM_TEST_CMDC_OFFER_I_PLANNER_RETENTION_DAYS;
        }
        break;

        case CMDC_API_PROPERTY_CLASSIFICATION_I_TYPE:
        {
            *values = API_MDM_CLASSIFCATION_TYPE_BUTTON;
        }
        break;

        case CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_SCHEME:
        {
            *values = API_MDM_PARENTAL_RATING_SCHEME_MPAA;
        }
        break;

        case CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_RATING:
        {
            *values = MDM_TEST_CMDC_CLASSIFICATION_PARENTAL_RATING;
        }
        break;

        case CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_ADVISORIES:
        {
            *values = MDM_TEST_CMDC_CLASSIFICATION_PARENTAL_RATING_ADD;
        }
        break;

        case CMDC_API_PROPERTY_CLASSIFICATION_I_NUMOFCONTENT:
        {
            *values = MDM_TEST_CMDC_CLASSIFICATION_I_NUMOFCONTENT;
        }
        break;

        case CMDC_API_PROPERTY_OFFER_I_PRIORITY:
        {
            *values = MDM_TEST_CMDC_OFFER_I_PRIORITY;
        }
        break;

        case CMDC_API_PROPERTY_ON_DEMAND_SERVER_I_TYPE:
        {
            *values = 6;
        }
        break;
        case CMDC_API_PROPERTY_ON_DEMAND_SERVER_I_TIMEOUT:
        {
            *values = 5;
        }
        break;
        case CMDC_API_PROPERTY_ON_DEMAND_SERVER_I_RETRIES:
        {
         *values = 3;
        }
        break;
        default:
            MDM_LOG_ERROR(("property_id: 0x%X NOT Handled", property_id));
            cmdc_status = CMDC_API_STATUS_FAILED;
        break;
    }

    MDM_LOG_FN_EXIT(cmdc_status);
    return cmdc_status;
}



/******************************************************************************/
/******************************************************************************/
SYSTEM_STATUS CMDC_API_Get_PropertyInt64 (CMDC_API_Object_Handle object_handle,
                                                   uint32_t property_id,
                                                   uint32_t index,
                                                   uint32_t *numElmts,
                                                   xuint64_t* values)
{
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_OK;
    xuint64_t               pvalue64 = 0;

    MDM_DECLARE_FUNCTION("CMDC_API_Get_PropertyInt64");
    MDM_LOG_FN_ENTRY();

    switch(property_id)
    {
        case CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_I64_PRICE:
        {
            /* Convert the 32-bit value to a 64-bit value with higher word value as 0*/
            pvalue64 = u32_to_xuint64_t(0U , (uint32_t)MDM_TEST_CMDC_DRM_PRICE);

            /* Fill the 64 bit value into API_MDM_DATA */
            memcpy(values, &pvalue64, sizeof(xuint64_t));
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME:
        {
            /* Convert the 32-bit value to a 64-bit value with higher word value as 0*/
            pvalue64 = u32_to_xuint64_t(0U , (uint32_t)MDM_TEST_CMDC_CONTENT_ID_EXPIRY);

            /* Fill the 64 bit value into API_MDM_DATA */
            memcpy(values, &pvalue64, sizeof(xuint64_t));
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_SYSTIME_SERIES_ID_EXPIRY_TIME:
        {
            /* Convert the 32-bit value to a 64-bit value with higher word value as 0*/
            pvalue64 = u32_to_xuint64_t(0U , (uint32_t)MDM_TEST_CMDC_SERIES_ID_EXPIRY);

            /* Fill the 64 bit value into API_MDM_DATA */
            memcpy(values, &pvalue64, sizeof(xuint64_t));
        }
        break;

        case CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I64_FILE_SIZE:
        {
            /* Convert the 32-bit value to a 64-bit value with higher word value as 0*/
            pvalue64 = u32_to_xuint64_t(0U , (uint32_t)MDM_TEST_CMDC_DELIVERY_FILE_SIZE);

            /* Fill the 64 bit value into API_MDM_DATA */
            memcpy(values, &pvalue64, sizeof(xuint64_t));
        }
        break;

        case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_I64_PRICE:
        {
            /* Convert the 32-bit value to a 64-bit value with higher word value as 0*/
            pvalue64 = u32_to_xuint64_t(0U , (uint32_t)MDM_TEST_CMDC_OFFER_NDS_DRM_ATTRIBUTES_I64_PRICE);

            /* Fill the 64 bit value into API_MDM_DATA */
            memcpy(values, &pvalue64, sizeof(xuint64_t));
        }
        break;

        default:
            MDM_LOG_ERROR(("property_id: 0x%X NOT Handled", property_id));
            cmdc_status = CMDC_API_STATUS_FAILED;
        break;
    }

    MDM_LOG_FN_EXIT(cmdc_status);
    return cmdc_status;
}


/******************************************************************************/
/******************************************************************************/
SYSTEM_STATUS CMDC_API_Cancel_Request(CMDC_API_Request_Handle request_handle)
{
    SYSTEM_STATUS   cmdc_status = CMDC_API_STATUS_OK;
    uint8_t         cmdc_idx;

    MDM_DECLARE_FUNCTION("CMDC_API_Cancel_Request");
    MDM_LOG_FN_ENTRY();

    for(cmdc_idx = 0; cmdc_idx < MDM_TEST_CMDC_MAX_REQUEST_AT_A_TIME; cmdc_idx++)
    {
        MDM_LOG_INFO1(("CMDC Handle 0x%X - req 0x%X",
                            cmdc_calback_info[cmdc_idx].p_request_handle,
                            request_handle));
        if(cmdc_calback_info[cmdc_idx].p_request_handle == request_handle)
        {
            cmdc_calback_info[cmdc_idx].p_request_handle = CMDC_API_INVALID_HANDLE;
            cmdc_calback_info[cmdc_idx].user_tag = CMDC_API_INVALID_HANDLE;
            cmdc_calback_info[cmdc_idx].mdm_calback = NULL;
            break;
        }
    }

    if(MDM_TEST_CMDC_MAX_REQUEST_AT_A_TIME == cmdc_idx)
    {
        MDM_LOG_ERROR(("Request handle is not found"));
        cmdc_status = CMDC_API_STATUS_FAILED;
    }

   MDM_LOG_FN_EXIT(cmdc_status);
   return cmdc_status;
}

/******************************************************************************/
/******************************************************************************/
SYSTEM_STATUS CMDC_API_Destroy_Request(CMDC_API_Request_Handle request_handle)
{
     SYSTEM_STATUS   cmdc_status = CMDC_API_STATUS_OK;
     uint8_t         cmdc_idx;

     MDM_DECLARE_FUNCTION("CMDC_API_Destroy_Request");
     MDM_LOG_FN_ENTRY();

     for(cmdc_idx = 0; cmdc_idx < MDM_TEST_CMDC_MAX_REQUEST_AT_A_TIME; cmdc_idx++)
     {
         MDM_LOG_INFO1(("CMDC Handle 0x%X - req 0x%X",
                             cmdc_calback_info[cmdc_idx].p_request_handle,
                             request_handle));
         if(cmdc_calback_info[cmdc_idx].p_request_handle == request_handle)
         {
             cmdc_calback_info[cmdc_idx].p_request_handle = CMDC_API_INVALID_HANDLE;
             cmdc_calback_info[cmdc_idx].user_tag = CMDC_API_INVALID_HANDLE;
             cmdc_calback_info[cmdc_idx].mdm_calback = NULL;
             break;
         }
     }

     if(MDM_TEST_CMDC_MAX_REQUEST_AT_A_TIME == cmdc_idx)
     {
         MDM_LOG_ERROR(("Request handle is not found"));
         cmdc_status = CMDC_API_STATUS_FAILED;
     }

    MDM_LOG_FN_EXIT(cmdc_status);
    return cmdc_status;
}

/******************************************************************************/
/******************************************************************************/
SYSTEM_STATUS CMDC_API_Destroy_Response(CMDC_API_Client_Handle client_handle, CMDC_API_Object_Handle response_handle)
{
     MDM_DECLARE_FUNCTION("CMDC_API_Destroy_Response");
     MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("CMDC_API_Destroy_Response: 0x%X",
                response_handle));

    MDM_LOG_FN_EXIT(CMDC_API_STATUS_OK);
    return CMDC_API_STATUS_OK;
}

/******************************************************************************/
/******************************************************************************/
SYSTEM_STATUS CMDC_API_Destroy_PropertyCollection(CMDC_API_Client_Handle client_handle, CMDC_API_PropertyCollection_Handle propCollectionHandle)
{
     MDM_DECLARE_FUNCTION("CMDC_API_Destroy_PropertyCollection");
     MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("MetaData Handle: 0x%X 0x%X",
                propCollectionHandle, property_coll_id));

    MDM_LOG_FN_EXIT(CMDC_API_STATUS_OK);
    return CMDC_API_STATUS_OK;
}


/******************************************************************************/
/** @cond PUBLIC_API */
/*!
 * @brief
 * Configure the sort parameters for the request handle.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 * num_sort_criteria - Number of sort parms passed in 'sort_params'
 * sort_info - List of sort params of the type 'CMDC_API_Sort_Parameters_t' & corresponding sort values.
 *            - if the request_handle already holds the Sort_Type & value and the same sort type is given again in the next API call:
 *              it'll be overwritten with the given latest value.
 *            - if one of the sort_param is invalid, CMDC Client will ignore and continue with other valid params
 *
 *
 * @param[out]
 *
 *
 * @retval CMDC_API_STATUS_OK -    if Setting the sort parameters is successful.
 * @retval CMDC_API_STATUS_FAILED - if Setting the sort params is failed due to invalid / NULL values for request_handle, sort_params, sort_value, num_sort_criteria. */
/******************************************************************************/
SYSTEM_STATUS CMDC_API_Set_SortParams(CMDC_API_Request_Handle request_handle,
                                      uint32_t num_sort_criteria,
                                      CMDC_API_Sort_Info_t *sort_info )
{
    MDM_DECLARE_FUNCTION("CMDC_API_Set_SortParams");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_FN_EXIT(CMDC_API_STATUS_OK);
    return CMDC_API_STATUS_OK;
}



/******************************************************************************/
/** @cond PUBLIC_API */
/*!
 * @brief
 * Clear the sort parameters (few or All) for the request handle.
 * 1) Retrieves the parambag handle for sort param and clear the requested params in the parambag
 * 2) Ignores the request and returns OK - if no parambag is created yet for sort params
 *
 * Called from CMDC_API_ClearSort
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 * num_sort_criteria - Number of sort parms passed in 'sort_params'
 *               - Deletes all Sort set until now for this request if num_sort = 0
 * sort_params - List of sort params of the type 'CMDC_API_Sort_Parameters_t'
 *
 *
 * @retval CMDC_API_STATUS_OK - if Clearing the sort parameters is successful.
 * @retval CMDC_API_STATUS_FAILED - if Clearing the sort params is failed due to invalid / NULL values for request_handle, sort_params, num_sort_criteria. */
/******************************************************************************/
SYSTEM_STATUS CMDC_API_Clear_Sort(CMDC_API_Request_Handle request_handle,
                                  uint32_t num_sort_criteria,
                                  CMDC_API_PB_Sort_Type_t *sort_params)
{
    MDM_DECLARE_FUNCTION("CMDC_API_Clear_Sort");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_FN_EXIT(CMDC_API_STATUS_OK);
    return CMDC_API_STATUS_OK;
}


/******************************************************************************/
/******************************************************************************/
void MDM_TEST_CMDC_Callback(void)
{
    CMDC_API_Notify_Response_t  cmdc_response;
    uint8_t                     cmdc_idx;

    MDM_DECLARE_FUNCTION("MDM_TEST_CMDC_Callback");
    MDM_LOG_FN_ENTRY();

    for(cmdc_idx = 0; cmdc_idx < MDM_TEST_CMDC_MAX_REQUEST_AT_A_TIME; cmdc_idx++)
    {
        if(cmdc_calback_info[cmdc_idx].p_request_handle != CMDC_API_INVALID_HANDLE)
        {
            cmdc_response.request_handle    = cmdc_calback_info[cmdc_idx].p_request_handle;
            cmdc_response.user_tag          = cmdc_calback_info[cmdc_idx].user_tag;
            cmdc_response.response_handle   = f_response_handle++;
            cmdc_response.error_response    = NULL;
            cmdc_response.status            = CMDC_API_STATUS_OK;

            MDM_LOG_INFO1(("Giving CMDC calback for Req 0x%X user_tag 0x%X Response Handle: 0x%X",
                            cmdc_response.request_handle,
                            cmdc_response.user_tag,
                            cmdc_response.response_handle));

            cmdc_calback_info[cmdc_idx].mdm_calback(&cmdc_response);
        }
    }

    MDM_LOG_FN_EXIT(CMDC_API_STATUS_OK);
}

