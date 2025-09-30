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
*  Task/Module Name     : MDM interface with Media Aggregator
*  File Name            : mdm_mda_cache.c
*  Author               : Mahind PG
*  Originated           : 21/03/13
*
*  Description          : This file will have all the interface MDM implementation
*                         for Media Aggregator.
*
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e607*/

/* ANSI Includes */
#include <string.h>
#include <stdbool.h>
#include <nds/xstd.h>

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

/* MDM API Includes  */
#include "apiofs.h"
#include "apimdm.h"

/* MDM External Includes */
#include "content_util.h"
#include "ma_db_api.h"
#include "ma_db_common.h"

/* MDM Internal Includes */
#include "mdm_internal.h"
#include "mdm_log.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_utils.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_mda_interface.h"
#include "mdm_utils.h"
#include "mdm_mda_internal.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e607*/


/*=======================================================================*/
/*===============Static Global Defines & Structures =====================*/
/*=======================================================================*/
#define PROG_ID_PREFIX                  "XPRG:"

/*=======================================================================*/
/*===================Static Function Prototypes =========================*/
/*=======================================================================*/

static MA_DB_PROPERTY_ID  MDM_Mda_Cache_GetAggregatorPropType(
                            API_MDM_METADATA_PROPERTIES     mdm_metadata_prop);

static MDM_MDA_DATATYPE MDM_Mda_Cache_GetAggregatorDataType(
                            API_MDM_METADATA_PROPERTIES     mdm_metadata_prop);

static void MDM_Mda_Cache_GetContentIdentifier(
                            API_MDM_CACHE_REQUEST_INFO  *cache_request_info,
                            uint8_t                     **content_identifier);

static MDM_INT_STATUS MDM_Mda_Cache_CreateDVBEventSystemString(
                            uint8_t *                  content_identifier,
                            SYSTEMSTRING_Handle *       sys_string);

static MDM_INT_STATUS MDM_Mda_Cache_CreateSystemString(
                            uint8_t *                content_identifier,
                            SYSTEMSTRING_Handle *    sys_string);

static MDM_INT_STATUS MDM_Mda_Cache_RetrieveMetaData(
                            uint32_t *              obj_handle_ptr,
                            uint32_t                start_index,
                            uint32_t *              p_num_elements,
                            API_MDM_DATA *          p_data);

static MDM_INT_STATUS MDM_Mda_Cache_GetBookingStatus(
                            uint32_t *              obj_handle_ptr,
                            uint32_t                start_index,
                            uint32_t *              p_num_elements,
                            API_MDM_DATA *          p_data);

static MDM_INT_STATUS MDM_Mda_Cache_GetRecordingStatus(
                            uint32_t *              obj_handle_ptr,
                            uint32_t                start_index,
                            uint32_t *              p_num_elements,
                            API_MDM_DATA *          p_data);

static MDM_INT_STATUS MDM_Mda_Cache_GetExtentedContentProperties(
                            uint32_t *              obj_handle_ptr,
                            uint32_t                start_index,
                            uint32_t *              p_num_elements,
                            API_MDM_DATA *          p_data);

static MDM_INT_STATUS MDM_Mda_Cache_GetSeriesDetails(
                            uint32_t *              obj_handle_ptr,
                            uint32_t                start_index,
                            uint32_t *              p_num_elements,
                            API_MDM_DATA *          p_data);

static MDM_INT_STATUS MDM_Mda_Cache_CreatePVREventSystemString(
                            uint8_t *                  content_identifier,
                            SYSTEMSTRING_Handle *      sys_string);
/*=======================================================================*/
/*============================= Function Definitions ====================*/
/*=======================================================================*/


/******************************************************************************
 *  Function Name : MDM_MDA_CACHE_Initialize
 *****************************************************************************/
 /*!
 *  \brief          This function Initialize Media Aggregator DataBase.
 *
 *  \param          None.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CACHE_Initialize(void)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_OK;
    MA_DB_STATUS            ma_db_status = MA_DB_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_CACHE_Initialize");
    MDM_LOG_FN_ENTRY();

    /* Initialize Media Aggregator DataBase */
    ma_db_status = MA_DB_Init();
    if(MA_DB_STATUS_OK != ma_db_status)
    {
        MDM_LOG_ERROR(("Failed to Init Media Aggregator DB. Status : 0x%X",
                        ma_db_status));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_Mda_Cache_GetAggregatorPropType
 *****************************************************************************/
 /*!
 *  \brief            Mapping the MDM properties with MetaData
 *                    Aggregator Properties.
 *
 *  \param[in]        mdm_metadata_prop - mdm_metadata_prop
 *
 *  \return           MA_DB_PROPERTY_ID
 *
 *****************************************************************************/
static MA_DB_PROPERTY_ID  MDM_Mda_Cache_GetAggregatorPropType(
                            API_MDM_METADATA_PROPERTIES     mdm_metadata_prop)
{
    MA_DB_PROPERTY_ID    ma_db_prop_id = MA_DB_PROPERTY_UNDEF;

    MDM_DECLARE_FUNCTION("MDM_Mda_Cache_GetAggregatorPropType");
    MDM_LOG_FN_ENTRY();

    switch(mdm_metadata_prop)
    {
        case API_MDM_METADATA_VIEWED_FLAG:
            ma_db_prop_id = MA_DB_PROPERTY_VIEWED_FLAG;
        break;

        case API_MDM_METADATA_PROGRAM_ID:
            ma_db_prop_id = MA_DB_PROPERTY_EVENT_REF;
        break;

        case API_MDM_METADATA_FRIENDLY_NAME:
            ma_db_prop_id = MA_DB_PROPERTY_FRIENDLY_NAME;
        break;

        default:
            MDM_LOG_ERROR(("MDM Property [0x%X] not Supported",
                    mdm_metadata_prop));
        break;
    }

   MDM_LOG_FN_EXIT(ma_db_prop_id);
   return ma_db_prop_id;
}


/******************************************************************************
 *  Function Name : MDM_Mda_Cache_GetAggregatorDataType
 *****************************************************************************/
 /*!
 *  \brief            This function get the Data Type of the particular
 *                    MDM Property.
 *
 *  \param[in]        mdm_metadata_prop - mdm_metadata_prop
 *
 *  \return           MDM_MDA_DATATYPE
 *
 *****************************************************************************/
static MDM_MDA_DATATYPE MDM_Mda_Cache_GetAggregatorDataType(
                            API_MDM_METADATA_PROPERTIES     mdm_metadata_prop)
{
    MDM_MDA_DATATYPE   mdm_req_data_type = MDM_MDA_DATATYPE_NONE;

    MDM_DECLARE_FUNCTION("MDM_Mda_Cache_GetAggregatorDataType");
    MDM_LOG_FN_ENTRY();

    switch(mdm_metadata_prop)
    {
        /* BOOL Data Type */
        case API_MDM_METADATA_VIEWED_FLAG:
            mdm_req_data_type = MDM_MDA_DATATYPE_BOOL;
        break;

        /* SYSTEM STRING Data Type */
        case API_MDM_METADATA_PROGRAM_ID:
        case API_MDM_METADATA_FRIENDLY_NAME:
            mdm_req_data_type = MDM_MDA_DATATYPE_SYSTEM_STRING;
        break;

        default:
            MDM_LOG_ERROR(("MDM Property [0x%X] not Supported",
                    mdm_metadata_prop));
        break;
    }

   MDM_LOG_FN_EXIT(mdm_req_data_type);
   return mdm_req_data_type;
}

/******************************************************************************
 *  Function Name : MDM_MDA_CACHE_RequestResponseHandle
 *****************************************************************************/
 /*!
 * @Brief   This function is used for getting the response handle for
 *          retrieving the Cache MetaData.
 *
 *          MDM client shall use this function to retrieve the MetaData for
 *          given Filter Params. MDM will request to the Source of Cache MetaData
 *          to get the response_handle for requested Filter Params.
 *
 * @Params:
 *             [IN] :  cache_request_info   Pointer to the  Cache Request Info
 *                                          i.e., API_MDM_CACHE_REQUEST_INFO.
 *
 *             [OUT]:  response_handle      Response Handle which will be used for
 *                                          retrieving the Cache MetaData.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CACHE_RequestResponseHandle(
                    API_MDM_CACHE_REQUEST_INFO *    cache_request_info,
                    API_MDM_Response_Handle *       response_handle)
{
    MDM_INT_STATUS                  mdm_status = MDM_INT_STATUS_NOT_OK;
    MA_DB_STATUS                    ma_db_status = MA_DB_STATUS_OK;
    MA_DB_FILTER_PARAMS             db_filter_param;
    MA_DB_OBJ_LIST_REQUEST_INFO     ma_db_request_info;
    SYSTEMSTRING_Handle             sys_string = SYSTEMSTRING_NULL_HANDLE;
    uint8_t                         *content_identifier = NULL;
    uint32_t                        actual_count = 0;
    uint32_t                        total_count = 0;
    CU_CONTENT_TYPE                 type = CU_CONTENT_TYPE_INVALID;

    MDM_DECLARE_FUNCTION("MDM_MDA_CACHE_RequestResponseHandle");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Get the Content Identifier from the Filter Params */
        MDM_Mda_Cache_GetContentIdentifier(
                            cache_request_info,
                            &content_identifier);
        if(NULL == content_identifier)
        {
            MDM_LOG_ERROR(("Failed to get content_identifier"));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* Create a System String for Given Content Identifier */
        mdm_status = MDM_Mda_Cache_CreateSystemString(
                            content_identifier,
                            &sys_string);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Create System Locator for content_identifier %s",
                        content_identifier));
            break;
        }

        if(OK != CU_GetContentType(content_identifier, &type))
        {
            MDM_LOG_ERROR(("Failed to retrieve the content type"));
            break;
        }

        if(type == CU_CONTENT_TYPE_PVR)
        {
            db_filter_param.property  = MA_DB_PROPERTY_OBJ_ID;
        }
        else
        {
            db_filter_param.property  = MA_DB_PROPERTY_EVENT_REF;
        }
        /* Fill the Filter param */

        db_filter_param.request_value.string.string_type                = MA_DB_STRING_TYPE_SYSTEM_STRING;
        db_filter_param.request_value.string.string_data.system_string  = sys_string;

        /* Memset the ma_db_request_info Structure */
        memset(&ma_db_request_info, 0, sizeof(MA_DB_OBJ_LIST_REQUEST_INFO));

        /* Fill the Request Info for Media Aggregator to get Response Handle */
        ma_db_request_info.object_type             = MA_DB_CDS_VIDEO_ITEM;
        ma_db_request_info.num_of_filter_params    = 1U;
        ma_db_request_info.filter_params           = &db_filter_param;
        ma_db_request_info.req_indx                = cache_request_info->request_index;
        ma_db_request_info.request_count           = cache_request_info->request_count;

        /*
         * Request for Media Aggregator to request Reponse Handle for
         * given content Identifer
         */
        ma_db_status = MA_DB_Get_ObjectList(&ma_db_request_info);
        if(MA_DB_STATUS_OK != ma_db_status)
        {
            MDM_LOG_ERROR(("Failed to get Response Handle for content_identifier %s",
                            content_identifier));

            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        MDM_LOG_INFO1(("DB Response Handle  0x%X", ma_db_request_info.resp_handle));

        /*
         * Get the count value for given Response_handle from Media Aggregator
         */
        ma_db_status = MA_DB_Get_ObjectCount(
                                    ma_db_request_info.resp_handle,
                                    (MA_DB_ULONG *)&actual_count,
                                    (MA_DB_ULONG *)&total_count);
        if(MA_DB_STATUS_OK != ma_db_status)
        {
            MDM_LOG_ERROR(("Failed to get Obj Count for response_handle : 0x%X",
                            response_handle));

            /* Destroy the Reponse Handle */
            (void)MA_DB_Destroy_Response(ma_db_request_info.resp_handle);

            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* Return the Response Handle back to the Engine */
        *response_handle                    = ma_db_request_info.resp_handle;

        /* Fill the Actula & Total Count available in the Aggregator */
        cache_request_info->actual_count    = actual_count;
        cache_request_info->total_count     = total_count;

        MDM_LOG_INFO1(("actual_count: 0x%X total_count: 0x%X",
            actual_count, total_count));

    } while(false);

    /* Destroy the System String Handle */
    if(SYSTEMSTRING_NULL_HANDLE != sys_string)
    {
        if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Destroy(sys_string))
        {
            MDM_LOG_ERROR(("SYSTEMSTRING_Destroy failed"));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_CACHE_RetrieveCacheInfo
 *****************************************************************************/
 /*!
 * @Brief   This function is useful to retrieve the Cache MetaData for
 *          given response handle.
 *
 * @Params:
 *             [IN]     :  response_handle     Response Handle.
 *             [IN]     :  start_index         starting index from which handle
 *                                                  is required
 *             [IN/OUT] :  p_num_elements      Total number of elements.
 *             [IN/OUT] :  p_data              Data pointer in which Data has
 *                                             to be filled.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CACHE_RetrieveCacheInfo(
                    API_MDM_Response_Handle         response_handle,
                    uint32_t                        start_index,
                    uint32_t *                      p_num_elements,
                    API_MDM_DATA *                  p_data)
{
    MDM_INT_STATUS          mdm_status  = MDM_INT_STATUS_NOT_OK;
    MA_DB_STATUS            ma_db_status = MA_DB_STATUS_OK;
    uint32_t *              obj_handle_ptr = NULL;

    MDM_DECLARE_FUNCTION("MDM_MDA_CACHE_RetrieveCacheInfo");
    MDM_LOG_FN_ENTRY();

    do
    {
        MDM_LOG_INFO1(("Total start_index : 0x%X p_num_elements : 0x%X",
                        start_index, *p_num_elements));

        /*
         * Allocate a Memory to store Object Handles given by the Metadata
         * Aggregator. So that, we can request the Property per Object
         */
        mdm_status = MDM_CTRL_AllocateMemory(
                            ((*p_num_elements) * sizeof(MA_DB_OBJECT_HANDLE)),
                            (void **)&obj_handle_ptr);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to allocate Memory for obj_handle_ptr"));
            break;
        }

        /*
         * Get Object Handle List from Media Aggregator
         */
        ma_db_status = MA_DB_Get_ObjectHandles(
                                    response_handle,
                                    start_index,
                                    *p_num_elements,
                                    (MA_DB_OBJECT_HANDLE *)obj_handle_ptr);
        if(MA_DB_STATUS_OK != ma_db_status)
        {
            MDM_LOG_ERROR(("Failed to get Obj Handles for response_handle : 0x%X",
                            response_handle));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* Retrieve the Cached MetaData by using Object Handles */
        mdm_status = MDM_Mda_Cache_RetrieveMetaData(
                                        obj_handle_ptr,
                                        start_index,
                                        p_num_elements,
                                        p_data);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Retrieve Cache MetaData"));
            break;
        }

    } while(false);

    /* Free the memory allocated for obj_handle_ptr */
    if(NULL != obj_handle_ptr)
    {
        (void)MDM_CTRL_FreeMemory((void *)obj_handle_ptr);
        obj_handle_ptr = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_CACHE_DestroyCacheResponse
 *****************************************************************************/
 /*!
 * @Brief   The functionality of this fuction is clear the response data
 *          associated with the request done to retrieve the Cache Info.
 *          This must be called after every data retrieval and the
 *          data is no more needed by MDM Caller.
 *
 * @Params:
 *             [IN]:  response_handle     Handle to the response which has
 *                                        to be cleared
 *
 *@return:
 *          API_MDM_STATUS_OK                 - All is Well
 *          API_MDM_STATUS_NOT_OK             - Failed to Clear the Response.
 *          API_MDM_STATUS_INVALID_PARAMETER  - Invalid Input Parameters
 *          API_MDM_STATUS_NOT_INITIALISED    - MDM not Initialized.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CACHE_DestroyCacheResponse(
                    API_MDM_Response_Handle         response_handle)
{
    MDM_INT_STATUS          mdm_status  = MDM_INT_STATUS_OK;
    MA_DB_STATUS            ma_db_status = MA_DB_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_CACHE_DestroyCacheResponse");
    MDM_LOG_FN_ENTRY();

    ma_db_status = MA_DB_Destroy_Response(response_handle);
    if(MA_DB_STATUS_OK != ma_db_status)
    {
       MDM_LOG_ERROR(("Failed to Destroy response_handle : 0x%X",
                        response_handle));
       mdm_status = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_CACHE_RetrieveCacheInfo
 *****************************************************************************/
 /*!
 * @Brief   This function is useful to retrieve the Cache MetaData for
 *          given Object Handles & the metadata_property_type.
 *
 * @Params:
 *             [IN]     :  obj_handle_ptr      Pointer to Object Handles.
 *             [IN]     :  start_index         starting index from which handle
 *                                                  is required
 *             [IN/OUT] :  p_num_elements      Total number of elements.
 *             [IN/OUT] :  p_data              Data pointer in which Data has
 *                                             to be filled.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_Mda_Cache_RetrieveMetaData(
                        uint32_t *              obj_handle_ptr,
                        uint32_t                start_index,
                        uint32_t *              p_num_elements,
                        API_MDM_DATA *          p_data)
{
    MDM_INT_STATUS          mdm_status  = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_Mda_Cache_RetrieveMetaData");
    MDM_LOG_FN_ENTRY();

    switch(p_data->metadata_property_type)
    {
        /* Retrieve BOOKING_TYPE */
        case API_MDM_METADATA_BOOKING_TYPE:
        {
            mdm_status = MDM_Mda_Cache_GetBookingStatus(
                                        obj_handle_ptr,
                                        start_index,
                                        p_num_elements,
                                        p_data);
        }
        break;

        /* Retrieve RECORD_STATUS */
        case API_MDM_METADATA_RECORD_STATUS:
        {
            mdm_status = MDM_Mda_Cache_GetRecordingStatus(
                                        obj_handle_ptr,
                                        start_index,
                                        p_num_elements,
                                        p_data);
        }
        break;

        /* Retrieve Other Properties */
        case API_MDM_METADATA_PROGRAM_ID:
        case API_MDM_METADATA_VIEWED_FLAG:
        case API_MDM_METADATA_FRIENDLY_NAME:
        {
            mdm_status = MDM_Mda_Cache_GetExtentedContentProperties(
                                        obj_handle_ptr,
                                        start_index,
                                        p_num_elements,
                                        p_data);
        }
        break;

        case API_MDM_METADATA_SERIES_ID:
        {
            mdm_status = MDM_Mda_Cache_GetSeriesDetails(
                                        obj_handle_ptr,
                                        start_index,
                                        p_num_elements,
                                        p_data);
        }
        break;

        default:
        {
            MDM_LOG_ERROR(("Invalid Cache MDM Property. mdm_property : 0x%X",
                            p_data->metadata_property_type));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
        break;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_Mda_Cache_GetBookingStatus
 *****************************************************************************/
 /*!
 *  \brief          This function retrieve the Booking Status Cache Metadata
 *                  from Media Aggregator Database for given Object Handles.
 *
 * @Params:
 *             [IN]     :  obj_handle_ptr      Pointer to Object Handles.
 *             [IN]     :  start_index         starting index from which handle
 *                                                  is required
 *             [IN/OUT] :  p_num_elements      Total number of elements.
 *             [IN/OUT] :  p_data              Data pointer in which Data has
 *                                             to be filled.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_Mda_Cache_GetBookingStatus(
                        uint32_t *              obj_handle_ptr,
                        uint32_t                start_index,
                        uint32_t *              p_num_elements,
                        API_MDM_DATA *          p_data)
{
    MDM_INT_STATUS          mdm_status  = MDM_INT_STATUS_NOT_OK;
    MDM_INT_STATUS          temp_mdm_status  = MDM_INT_STATUS_NOT_OK;
    MA_DB_STATUS            ma_db_status = MA_DB_STATUS_OK;
    MA_DB_REQUESTED_DATA    ma_db_data = {0};
    uint32_t                num_of_data = 1U;
    uint32_t                mdm_index = 0;
    uint32_t                mdm_store_index = 0;

    MDM_DECLARE_FUNCTION("MDM_Mda_Cache_GetBookingStatus");
    MDM_LOG_FN_ENTRY();

    /* To Avoid PCLINT Warning */
    start_index = start_index;

    for(mdm_index = 0; mdm_index < *p_num_elements; mdm_index++)
    {
        /* Make default status as NOT_OK */
        temp_mdm_status  = MDM_INT_STATUS_NOT_OK;

        /* Retrieve BOOKING_TYPE Property */
        ma_db_status = MA_DB_Get_Property(
                            obj_handle_ptr[mdm_index],
                            mdm_index,
                            num_of_data,      /* Always this value will be 1 */
                            MA_DB_PROPERTY_BOOKING_TYPE,
                            &ma_db_data);
        if(MA_DB_STATUS_OK != ma_db_status)
        {
            MDM_LOG_ERROR(("Failed to get BOOKING_TYPE Cache Property"));
        }
        else
        {
            p_data[mdm_store_index].request_data_ptr.p_booking_details->booking_type =
                                        (API_MDM_BOOKING_TYPE)ma_db_data.ulong_value;
            temp_mdm_status = MDM_INT_STATUS_OK;
        }

        /* Retrieve BASE_TYPE Property */
        ma_db_status = MA_DB_Get_Property(
                            obj_handle_ptr[mdm_index],
                            mdm_index,
                            num_of_data,      /* Always this value will be 1 */
                            MA_DB_PROPERTY_BASE_TYPE,
                            &ma_db_data);
        if(MA_DB_STATUS_OK != ma_db_status)
        {
            MDM_LOG_ERROR(("Failed to get BASE_TYPE Cache Property"));
        }
        else
        {
            p_data[mdm_store_index].request_data_ptr.p_booking_details->base_type =
                                        (API_MDM_BASE_TYPE)ma_db_data.ulong_value;
            temp_mdm_status = MDM_INT_STATUS_OK;
        }

        /* Retrieve BOOKING_SOURCE Property */
        ma_db_status = MA_DB_Get_Property(
                            obj_handle_ptr[mdm_index],
                            mdm_index,
                            num_of_data,      /* Always this value will be 1 */
                            MA_DB_PROPERTY_BOOKING_SOURCE,
                            &ma_db_data);
        if(MA_DB_STATUS_OK != ma_db_status)
        {
            MDM_LOG_ERROR(("Failed to get BOOKING_SOURCE Cache Property"));
            temp_mdm_status = MDM_INT_STATUS_NOT_OK;
        }
        else
        {
            p_data[mdm_store_index].request_data_ptr.p_booking_details->booking_source =
                                        (API_MDM_BOOKING_SOURCE)ma_db_data.ulong_value;
            temp_mdm_status = MDM_INT_STATUS_OK;
        }

        /* Increment the mdm_store_index to for storing
         * the data into next p_data index */
        if(MDM_INT_STATUS_OK == temp_mdm_status)
        {
            mdm_store_index++;

            /* If atleast one value acquired then,
             * MDM should return status as one */
            mdm_status = MDM_INT_STATUS_OK;
        }
    }

    /* Returns the filled count to the MDM Client */
    if(MDM_INT_STATUS_OK == mdm_status)
        *p_num_elements = mdm_store_index;

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_Mda_Cache_GetRecordingStatus
 *****************************************************************************/
 /*!
 *  \brief          This function retrieve the Recording Status Cache Metadata
 *                  from Media Aggregator Database for given Object Handles.
 *
 * @Params:
 *             [IN]     :  obj_handle_ptr      Pointer to Object Handles.
 *             [IN]     :  start_index         starting index from which handle
 *                                                  is required
 *             [IN/OUT] :  p_num_elements      Total number of elements.
 *             [IN/OUT] :  p_data              Data pointer in which Data has
 *                                             to be filled.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_Mda_Cache_GetRecordingStatus(
                        uint32_t *              obj_handle_ptr,
                        uint32_t                start_index,
                        uint32_t *              p_num_elements,
                        API_MDM_DATA *          p_data)
{
    MDM_INT_STATUS          mdm_status  = MDM_INT_STATUS_OK;
    MDM_INT_STATUS          temp_mdm_status  = MDM_INT_STATUS_NOT_OK;
    MA_DB_STATUS            ma_db_status = MA_DB_STATUS_OK;
    MA_DB_REQUESTED_DATA    ma_db_data = {0};
    uint32_t                num_of_data = 1U;
    uint32_t                mdm_index = 0;
    uint32_t                mdm_store_index = 0;

    MDM_DECLARE_FUNCTION("MDM_Mda_Cache_GetRecordingStatus");
    MDM_LOG_FN_ENTRY();

    /* To Avoid PCLINT Warning */
    start_index = start_index;

    for(mdm_index = 0; mdm_index < *p_num_elements; mdm_index++)
    {
        /* Make default status as NOT_OK */
        temp_mdm_status  = MDM_INT_STATUS_NOT_OK;

        /* Retrieve RECORD_STATUS Property */
        ma_db_status = MA_DB_Get_Property(
                            obj_handle_ptr[mdm_index],
                            mdm_index,
                            num_of_data,      /* Always this value will be 1 */
                            MA_DB_PROPERTY_RECORD_STATUS,
                            &ma_db_data);
        if(MA_DB_STATUS_OK != ma_db_status)
        {
            MDM_LOG_ERROR(("Failed to get RECORD_STATUS Cache Property"));
        }
        else
        {
            p_data[mdm_store_index].request_data_ptr.p_record_details->record_status =
                                        (API_MDM_RECORD_STATUS)ma_db_data.ulong_value;
            temp_mdm_status = MDM_INT_STATUS_OK;
        }

        /* Retrieve CONTENT_STATUS Property */
        ma_db_status = MA_DB_Get_Property(
                            obj_handle_ptr[mdm_index],
                            mdm_index,
                            num_of_data,      /* Always this value will be 1 */
                            MA_DB_PROPERTY_CONTENT_STATUS,
                            &ma_db_data);
        if(MA_DB_STATUS_OK != ma_db_status)
        {
            MDM_LOG_ERROR(("Failed to get CONTENT_STATUS Cache Property"));
        }
        else
        {
            p_data[mdm_store_index].request_data_ptr.p_record_details->content_status =
                                        (API_MDM_CONTENT_STATUS)ma_db_data.ulong_value;
            temp_mdm_status = MDM_INT_STATUS_OK;
        }

        /* Increment the mdm_store_index to for storing
         * the data into next p_data index */
        if(MDM_INT_STATUS_OK == temp_mdm_status)
        {
            mdm_store_index++;

            /* If atleast one value acquired then,
             * MDM should return status as one */
            mdm_status = MDM_INT_STATUS_OK;
        }
    }

    /* Returns the filled count to the MDM Client */
    if(MDM_INT_STATUS_OK == mdm_status)
        *p_num_elements = mdm_store_index;

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_Mda_Cache_GetExtentedContentProperties
 *****************************************************************************/
 /*!
 *  \brief          This function retrieve Extented Content Properties like,
 *                  Viwed Flag, Friendly Name etc.
 *                  from Media Aggregator Database for given Object Handles.
 *
 * @Params:
 *             [IN]     :  obj_handle_ptr      Pointer to Object Handles.
 *             [IN]     :  start_index         starting index from which handle
 *                                                  is required
 *             [IN/OUT] :  p_num_elements      Total number of elements.
 *             [IN/OUT] :  p_data              Data pointer in which Data has
 *                                             to be filled.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_Mda_Cache_GetExtentedContentProperties(
                        uint32_t *              obj_handle_ptr,
                        uint32_t                start_index,
                        uint32_t *              p_num_elements,
                        API_MDM_DATA *          p_data)
{
    MDM_INT_STATUS          mdm_status  = MDM_INT_STATUS_NOT_OK;
    MA_DB_STATUS            ma_db_status = MA_DB_STATUS_OK;
    MA_DB_PROPERTY_ID       ma_db_prop_id = MA_DB_PROPERTY_UNDEF;
    MDM_MDA_DATATYPE        mdm_req_data_type = MDM_MDA_DATATYPE_NONE;
    MA_DB_REQUESTED_DATA    ma_db_data = {0};
    uint32_t                num_of_data = 1U;
    uint32_t                mdm_index = 0;
    uint32_t                mdm_store_index = 0;

    MDM_DECLARE_FUNCTION("MDM_Mda_Cache_GetExtentedContentProperties");
    MDM_LOG_FN_ENTRY();

    /* To Avoid PCLINT Warning */
    start_index = start_index;

    do
    {
        /*
         * Get Aggregator Property Type for given MDM Property
         */
        ma_db_prop_id = MDM_Mda_Cache_GetAggregatorPropType(
                                    p_data->metadata_property_type);
        if(MA_DB_PROPERTY_UNDEF == ma_db_prop_id)
        {
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /*
         * Get Aggregator Property Data Type for given MDM Property
         */
        mdm_req_data_type =
            MDM_Mda_Cache_GetAggregatorDataType(
                        p_data->metadata_property_type);
        if(MDM_MDA_DATATYPE_NONE == mdm_req_data_type)
        {
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* Retrive AGGREGATOR Property in the Loop */
        for(mdm_index = 0; mdm_index < *p_num_elements; mdm_index++)
        {
            if (mdm_req_data_type == MDM_MDA_DATATYPE_SYSTEM_STRING)
            {
                ma_db_data.string.string_type = MA_DB_STRING_TYPE_SYSTEM_STRING;
            }

            /* Retrieve AGGREGATOR Property */
            ma_db_status = MA_DB_Get_Property(
                                obj_handle_ptr[mdm_index],
                                mdm_index,
                                num_of_data,      /* Always this value will be 1 */
                                ma_db_prop_id,
                                &ma_db_data);
            if(MA_DB_STATUS_OK != ma_db_status)
            {
                MDM_LOG_ERROR(("Failed to get Cache Property for MDM Property: 0x%X "
                             "Aggregator prop: 0x%X",
                             p_data->metadata_property_type, ma_db_prop_id));
            }
            else
            {
                /* Store the data into p_data */
                switch (mdm_req_data_type)
                {
                    case MDM_MDA_DATATYPE_BOOL:
                    {
                        *(MA_DB_BOOL *)p_data[mdm_store_index].request_data_ptr.p_extended_content_data =
                                                ma_db_data.bool_value;
                        mdm_store_index++;
                    }
                    break;

                    case MDM_MDA_DATATYPE_SYSTEM_STRING:
                    {
                        *(SYSTEMSTRING_Handle *)p_data[mdm_store_index].request_data_ptr.p_extended_content_data =
                                                ma_db_data.string.string_data.system_string;
                        mdm_store_index++;
                    }
                    break;

                    /* To Avoid PCLint Warning */
                    default:
                    break;
                }
            }
        }
    } while(false);

    /* If atleast one value acquired then,MDM should return status as one */
    if(mdm_store_index)
    {
        mdm_status = MDM_INT_STATUS_OK;
    }

    /* Returns the filled count to the MDM Client */
    *p_num_elements = mdm_store_index;

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_INT_STATUS MDM_Mda_Cache_GetSeriesDetails
 *****************************************************************************/
 /*!
 *  \brief          This function retrieve Series Properties
 *                  from Media Aggregator Database for given Object Handles.
 *
 * @Params:
 *             [IN]     :  obj_handle_ptr      Pointer to Object Handles.
 *             [IN]     :  start_index         starting index from which handle
 *                                             is required (not used in function).
 *             [IN/OUT] :  p_num_elements      Total number of elements.
 *             [IN/OUT] :  p_data              Data pointer in which Data has
 *                                             to be filled.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_Mda_Cache_GetSeriesDetails(
                                    uint32_t *              obj_handle_ptr,
                                    uint32_t                start_index,
                                    uint32_t *              p_num_elements,
                                    API_MDM_DATA *          p_data)

{
    MDM_INT_STATUS          mdm_status  = MDM_INT_STATUS_NOT_OK;
    MA_DB_STATUS            ma_db_status = MA_DB_STATUS_OK;
    MA_DB_REQUESTED_DATA    ma_db_data = {0};
    uint32_t                num_of_data = 1U;
    uint32_t                mdm_index = 0;
    uint32_t                mdm_store_index = 0;

    MDM_DECLARE_FUNCTION("MDM_Mda_Cache_GetSeriesDetails");
    MDM_LOG_FN_ENTRY();

    /* To Avoid PCLINT Warning */
    start_index = start_index;

    for(mdm_index = 0; mdm_index < *p_num_elements; mdm_index++)
    {
        /* Retrieve SERIES_ID Property */
        ma_db_status = MA_DB_Get_Property(
                            obj_handle_ptr[mdm_index],
                            mdm_index,
                            num_of_data,      /* Always this value will be 1 */
                            MA_DB_PROPERTY_SERIES_ID,
                            &ma_db_data);
        if(MA_DB_STATUS_OK != ma_db_status)
        {
            MDM_LOG_ERROR(("Failed to get SERIES_ID Cache Property"));
        }
        else
        {
            p_data[mdm_store_index].request_data_ptr.p_series_id->series_id =
                                        ma_db_data.ulong_value;
            /* Increment the mdm_store_index to for storing
             * the data into next p_data index */
            mdm_store_index++;

            /* If atleast one value acquired then,
             * MDM should return status as one */
            mdm_status = MDM_INT_STATUS_OK;
        }
    }

    /* Returns the filled count to the MDM Client */
    if(MDM_INT_STATUS_OK == mdm_status)
        *p_num_elements = mdm_store_index;

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_Mda_Cache_GetContentIdentifier
 *****************************************************************************/
 /*!
 *  \brief          This function gets the Content Identifier from Filter Params.
 *
 * @Params:
 *             [IN] :  cache_request_info   Pointer to the  Cache Request Info
 *                                          i.e., API_MDM_CACHE_REQUEST_INFO.
 *
 *             [OUT]:  content_identifier  Pointer to Content Identifier.
 *
 *  \return           void
 *
 *****************************************************************************/
static void MDM_Mda_Cache_GetContentIdentifier(
                            API_MDM_CACHE_REQUEST_INFO  *cache_request_info,
                            uint8_t                     **content_identifier)
{
    uint32_t                filter_index = 0;

    MDM_DECLARE_FUNCTION("MDM_Mda_Cache_GetContentIdentifier");
    MDM_LOG_FN_ENTRY();

    /* Get Content Identifier from given Filter Params */
    for(filter_index = 0;
        filter_index < cache_request_info->num_filters;
        filter_index++)
    {
        /* Check for Content ID Filter type */
        if(API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER ==
                cache_request_info->p_filter_params[filter_index].filter_type)
        {
            *content_identifier =
                    (uint8_t *)cache_request_info->p_filter_params[filter_index].config_info.p_config_value;

            break;
        }
    }

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MDM_Mda_Cache_CreateSystemString
 *****************************************************************************/
 /*!
 *  \brief      This function creates System String for given Content Identifier.
 *              As per the Content Source & Type System String will be
 *              created.
 *
 * @Params:
 *             [IN] :  content_identifier   Pointer to the content_identifier.
 *
 *             [OUT]:  sys_string           Pointer to System String.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_Mda_Cache_CreateSystemString(
                            uint8_t *                content_identifier,
                            SYSTEMSTRING_Handle *    sys_string)
{
    MDM_INT_STATUS          mdm_status  = MDM_INT_STATUS_NOT_OK;
    CU_CONTENT_TYPE         type        = CU_CONTENT_TYPE_INVALID;
    CU_CONTENT_SOURCE       source      = CU_CONTENT_SOURCE_INVALID;

    MDM_DECLARE_FUNCTION("MDM_Mda_Cache_CreateSystemString");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Retrieve the content type */
        if(OK != CU_GetContentType(content_identifier, &type))
        {
            MDM_LOG_ERROR(("Failed to retrieve the content type"));
            break;
        }

        MDM_LOG_INFO1(("Type of the content %u",type));

        /* Retrieve the content source */
        if(OK != CU_GetContentSource(content_identifier, &source))
        {
            MDM_LOG_ERROR(("Failed to retrieve the content source"));
            break;
        }

        MDM_LOG_INFO1(("Source of the content %u",source));

        switch(source)
        {
            case CU_CONTENT_SOURCE_LOCAL:
            {
                /* For DVB Event (SI) */
                if(CU_CONTENT_TYPE_LINEAR == type)
                {
                    mdm_status = MDM_Mda_Cache_CreateDVBEventSystemString(
                                                    content_identifier,
                                                    sys_string);
                }
                else
                {
                    MDM_LOG_ERROR(("Invalid Content Type : 0x%X", type));
                }
            }
            break;

            case CU_CONTENT_SOURCE_MRDVR:
            {
                if(CU_CONTENT_TYPE_PVR == type)
                {
                    mdm_status = MDM_Mda_Cache_CreatePVREventSystemString(
                                                    content_identifier,
                                                    sys_string);
                }
                else
                {
                    MDM_LOG_ERROR(("Invalid Content Type : 0x%X", type));
                }
            }
            break;

            default:
            {
                MDM_LOG_ERROR(("Invalid Content Source : 0x%X", source));
            }
            break;
        }

    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_Mda_Cache_CreateDVBEventSystemString
 *****************************************************************************/
 /*!
 *  \brief          This function Creates the DVB Event System String
 *                  for given Content Identifier.
 *
 * @Params:
 *             [IN] :  content_identifier   Pointer to the content_identifier.
 *
 *             [OUT]:  sys_string           Pointer to System String.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_Mda_Cache_CreateDVBEventSystemString(
                            uint8_t *                  content_identifier,
                            SYSTEMSTRING_Handle *      sys_string)
{
    MDM_INT_STATUS          mdm_status  = MDM_INT_STATUS_NOT_OK;
    DVB_EVENT_REF           event_ref = {0};
    uint8_t                 dvb_event_string[MDM_MAX_IDENTIFIER_LENGTH] = {0};

    MDM_DECLARE_FUNCTION("MDM_Mda_Cache_CreateDVBEventSystemString");
    MDM_LOG_FN_ENTRY();

    /* Get Event Reference from the Content Identifier */
    if(OK != CU_GetContentReference(
                    content_identifier,
                    CU_GET_REF_TYPE_EVENT_REF,
                    (uint8_t *)&event_ref,
                    MDM_MAX_IDENTIFIER_LENGTH))
    {
        MDM_LOG_ERROR(("Failed to retrieve DVB Content Reference"));
    }
    else
    {
        /* Create DVB Event String as : AA,BB,CC,DD */
        sprintf((char *)dvb_event_string,"%lu,%lu,%lu,%lu",
                                      event_ref.original_network_id,
                                      event_ref.transport_stream_id,
                                      event_ref.service_id,
                                      event_ref.event_id);

        MDM_LOG_INFO1(("dvb_event_string: %s",dvb_event_string));

        /* Create DVB Event System String */
        mdm_status = MDM_Utils_CreateString(
                                (uint8_t *)"eng",
                                (uint8_t *)dvb_event_string,
                                 sys_string);
        if (MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("Failed to create DVBEvent system string"));
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_Mda_Cache_CreatePVREventSystemString
 *****************************************************************************/
 /*!
 *  \brief          This function Creates the PVR Event System String
 *                  for given Content Identifier.
 *
 * @Params:
 *             [IN] :  content_identifier   Pointer to the content_identifier.
 *
 *             [OUT]:  sys_string           Pointer to System String.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_Mda_Cache_CreatePVREventSystemString(
                            uint8_t *                  content_identifier,
                            SYSTEMSTRING_Handle *      sys_string)
{
    MDM_INT_STATUS          mdm_status  = MDM_INT_STATUS_NOT_OK;
    uint8_t                 dvb_event_string[MDM_MAX_IDENTIFIER_LENGTH] = {0};
    ULONG                   xtv_prog_id = 0;

    MDM_DECLARE_FUNCTION("MDM_Mda_Cache_CreatePVREventSystemString");
    MDM_LOG_FN_ENTRY();

    /* Get Event Reference from the Content Identifier */
    if(OK != CU_GetContentReference(
                    content_identifier,
                    CU_GET_REF_TYPE_PROGRAM_ID,
                    (void *)&xtv_prog_id,
                    sizeof(xtv_prog_id)))
    {
        MDM_LOG_ERROR(("Failed to retrieve DVB Content Reference"));
    }
    else
    {
        /* Create DVB Event String as : AA,BB,CC,DD */
        sprintf((char *)dvb_event_string, PROG_ID_PREFIX"%lu", xtv_prog_id);

        MDM_LOG_INFO1(("dvb_event_string: %s",dvb_event_string));

        /* Create DVB Event System String */
        mdm_status = MDM_Utils_CreateString(
                                (uint8_t *)"eng",
                                (uint8_t *)dvb_event_string,
                                 sys_string);
        if (MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("Failed to create DVBEvent system string"));
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

