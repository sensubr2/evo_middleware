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
*  Task/Module Name     : MDM interface with PCDB
*  File Name            : mdm_mda_pcdb_internal.c
*  Author               : Mahind PG
*  Originated           : 21/11/12
*
*  Description          : This file will have all the interface MDM implementation
*                         for MDM Agent.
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
#include "xtvtypes.h"
/*lint -save -e773 -e602 -e726 */
#include "pcdbif.h"
#include "pcdbif_ext.h"
#include "pcdbif_rmd.h"
/*lint -restore */

/* MDM Internal Includes */
#include "mdm_internal.h"
#include "mdm_log.h"
#include "mdm_interface.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_client_interface.h"
#include "mdm_mda_interface.h"
#include "mdm_mda_cmdc.h"
#include "mdm_rmd_client.h"
#include "mdm_mda_pcdb.h"
#include "mdm_mda_internal.h"


/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e607*/

/*=======================================================================*/
/*===============Static Global Defines & Structures =====================*/
/*=======================================================================*/


/*=======================================================================*/
/*===================Static Function Prototypes =========================*/
/*=======================================================================*/

static uint32_t MDM_MDA_PCDB_GetPCDBPropType(
                              API_MDM_METADATA_PROPERTIES     mdm_metadata_prop);

static MDM_MDA_DATATYPE MDM_MDA_PCDB_GetPropDataType(
                              API_MDM_METADATA_PROPERTIES     mdm_metadata_prop);

static MDM_INT_STATUS MDM_MDA_PCDB_RetrieveMetadataFromPCDB(
                              API_MDM_Object_Handle         p_object_handle,
                              PCDB_REQUEST_INFO *           pcdb_req_info,
                              uint32_t                      start_index,
                              uint32_t *                    p_num_elements,
                              API_MDM_DATA *                p_data);

static MDM_INT_STATUS MDM_MDA_PCDB_GetPcdbMetaData(
                              uint32_t                      program_id,
                              uint32_t                      start_index,
                              uint32_t                      pcdb_prop_type,
                              MDM_MDA_DATATYPE              mdm_req_data_type,
                              API_MDM_DATA *                p_data);

static MDM_INT_STATUS MDM_MDA_PCDB_GetPropertyCount(
                              uint32_t                    program_id,
                              API_MDM_METADATA_PROPERTIES metadata_prop_type,
                              uint32_t                   *p_num_objects);


/*=======================================================================*/
/*============================= Function Definitions ====================*/
/*=======================================================================*/


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_Initialize
 *****************************************************************************/
 /*!
 *  \brief            Initialising the PCDB:
 *                    This Function creates the Client with the PCDB.
 *
 *  \param[in]        None
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
                               MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_PCDB_Initialize(void)
{
    MDM_INT_STATUS          mdm_status      = MDM_INT_STATUS_OK;
    XBOOL                   db_ready        = XFALSE;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_Initialize");
    MDM_LOG_FN_ENTRY();

    /* Create Client with PCDB */
    if(MDM_INT_STATUS_OK != MDM_MDA_PCDB_CreateClient())
    {
        MDM_LOG_FATAL(("Failed to Register Client with PCDB."));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }
    /* Check for PCDB Database is ready, if so create a PCDB Session/
     * ULive01732213 - We should check the db_ready value as well. Because
     * that is the one which will really tell, whether PCDB is READY or NOT */
    else if( (XSTATUS_OK == PCDB_IsDBReady(&db_ready)) &&
             (XTRUE == db_ready))
    {
        /* Create PCDB Session */
        mdm_status = MDM_MDA_PCDB_CreateSession();
        if (MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("Failed to Register Client with PCDB."));
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_AggregateBaseContentProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the PCDB Base content properties
 *
 *  \param[out]       mdm_metatdata_property  -
 *                                      PCDB_PROP property
 *
 *  \return           None
 *
 *****************************************************************************/
void MDM_MDA_PCDB_AggregateBaseContentProp(
                                uint32_t *  pcdb_prop_type)
{
    uint16_t         count = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_AggregateBaseContentProp");
    MDM_LOG_FN_ENTRY();

    pcdb_prop_type[count++] = (uint32_t)E_PCDB_PROP_LOCATOR_EVENT;
    pcdb_prop_type[count++] = (uint32_t)E_PCDB_PROP_SERIES_ID;
    pcdb_prop_type[count++] = (uint32_t)E_PCDB_PROP_EVENT_NAME;
    pcdb_prop_type[count++] = (uint32_t)E_PCDB_PROP_PROP_FLAGS;
    pcdb_prop_type[count++] = (uint32_t)E_PCDB_PROP_RATING;
    pcdb_prop_type[count++] = (uint32_t)E_PCDB_PROP_STREAM_DEFINITION_TYPE;
    pcdb_prop_type[count++] = (uint32_t)E_PCDB_PROP_START_TIME;
    pcdb_prop_type[count++] = (uint32_t)E_PCDB_PROP_EXPIRATION_TIME;
    pcdb_prop_type[count++] = (uint32_t)E_PCDB_PROP_DURATION;
    pcdb_prop_type[count++] = (uint32_t)E_PCDB_PROP_RMD_COUNTRY_OF_RELEASE;
    pcdb_prop_type[count++] = (uint32_t)E_PCDB_PROP_RMD_AUDIO_FORMAT;
    pcdb_prop_type[count++] = (uint32_t)E_PCDB_PROP_RMD_ASPECT_RATIO;
    pcdb_prop_type[count++] = (uint32_t)E_PCDB_PROP_RMD_SEASON_NUMBER;
    pcdb_prop_type[count++] = (uint32_t)E_PCDB_PROP_RMD_EPISODE_NUMBER;
    pcdb_prop_type[count++] = (uint32_t)E_PCDB_PROP_RMD_YEAR_OF_RELEASE;
    pcdb_prop_type[count++] = (uint32_t)E_PCDB_PROP_RMD_STAR_RATING;

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_AggregateCreditProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the PCDB Credit List properties
 *
 *  \param[out]       mdm_metatdata_property  -
 *                                      PCDB_PROP property
 *
 *  \return           None
 *
 *****************************************************************************/
void MDM_MDA_PCDB_AggregateCreditProp(
                            uint32_t *  pcdb_prop_type)
{
    uint16_t         count = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_AggregateCreditProp");
    MDM_LOG_FN_ENTRY();

    pcdb_prop_type[count++] = (uint32_t)E_PCDB_PROP_RMD_CREDIT_TYPE;
    pcdb_prop_type[count++] = (uint32_t)E_PCDB_PROP_RMD_PERSON_TITLE;
    pcdb_prop_type[count++] = (uint32_t)E_PCDB_PROP_RMD_PERSON_GIVEN_NAME;
    pcdb_prop_type[count++] = (uint32_t)E_PCDB_PROP_RMD_PERSON_FAMILY_NAME;
    pcdb_prop_type[count++] = (uint32_t)E_PCDB_PROP_RMD_PERSON_ORGANIZATION;

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetPCDBPropType
 *****************************************************************************/
 /*!
 *  \brief            Mapping the MDM properties with PCDB.
 *
 *  \param[in]        mdm_metadata_prop - mdm_metadata_prop
 *
 *  \return           PCDB_PROP
 *
 *****************************************************************************/
static uint32_t  MDM_MDA_PCDB_GetPCDBPropType(
                    API_MDM_METADATA_PROPERTIES     mdm_metadata_prop)
{
    uint32_t    pcdb_prop_type = (uint32_t)E_PCDB_PROP_UNDEF;

    switch(mdm_metadata_prop)
    {
        case API_MDM_METADATA_SYNOPSIS:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_EXT_EVENT_DESCR;
        break;

        case API_MDM_METADATA_LONG_SYNOPSIS:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_EXT_EVENT_INFO;
        break;

        case API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_FOLDER_NAME;
        break;

        case API_MDM_METADATA_GENRE_LIST:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_GENRE;
        break;

        case API_MDM_METADATA_PDL_ASSET_ID:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_ASSET_ID;
        break;

        case API_MDM_METADATA_PDL_CATALOGUE_ID:
//            pcdb_prop_type =  PCDB has to provide the Property
        break;

        case API_MDM_METADATA_PDL_GROUP_ID:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_GROUP_PROGRAM_ID;
        break;

        case API_MDM_METADATA_PROGRAM_ID:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_LOCATOR_EVENT;
        break;

        case API_MDM_METADATA_CHANNEL_NUMBER:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_LOGICAL_CHANNEL;
        break;

        case API_MDM_METADATA_CHANNEL_NAME:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_CHANNEL_NAME;
        break;

        case API_MDM_METADATA_RECORDED_START_DATE_TIME:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_RECORDED_START_TIME;
        break;

        case API_MDM_METADATA_BOOKING_TIME:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_BOOKING_TIME;
        break;

        case API_MDM_METADATA_RECORD_SIZE:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_PROGRAM_SIZE_KB;
        break;

        case API_MDM_METADATA_RECORDED_DURATION:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_DURATION_REAL;
        break;

        case API_MDM_METADATA_LAST_PLAYBACK_POSITION:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_LAST_POSITION;
        break;

        case API_MDM_METADATA_RECORD_EXCEPTION_CODE:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_RECORD_REASON;
        break;

        case API_MDM_METADATA_CONTENT_STATUS:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_CONTENT_STATUS;
        break;

        case API_MDM_METADATA_REMINDER_STATUS:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_REMINDER_STATUS;
        break;

        case API_MDM_METADATA_DISK_QUOTA_NAME:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_DISK_QUOTA_ID;
        break;

        case API_MDM_METADATA_PLAYING_FLAG:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_IS_PLAYING;
        break;

        case API_MDM_METADATA_KEEP_FLAG:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_KEEP;
        break;

        case API_MDM_METADATA_LOCKED_FLAG:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_LOCK_STATUS;
        break;

        case API_MDM_METADATA_VIEWED_FLAG:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_VIEWED;
        break;

        case API_MDM_METADATA_DOWNLOAD_STATUS:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_PDL_DOWNLOAD_STATUS;
        break;

        case API_MDM_METADATA_PLAYBACK_AVAILABLE_STATUS:
//            pcdb_prop_type =  PCDB has to provide the Property
        break;

        case API_MDM_METADATA_DOWNLOAD_EXCEPTION_CODE:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_RECORD_REASON;
        break;

        case API_MDM_METADATA_CONTENT_URI:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_CONTENT_SRC_URL;
        break;

        case API_MDM_METADATA_DISK_ESTIMATED_SIZE:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_DISK_ESTIMATED_SIZE;
        break;

        case API_MDM_METADATA_IS_FULLY_VIEWED:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_FULLY_VIEWED;
        break;

        case API_MDM_METADATA_SIGNUP_CRID_INFO:
//            pcdb_prop_type =  PCDB has to provide the Property
        break;

        case API_MDM_METADATA_OPPV_OPCODE:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_OPPV_CODE;
        break;

        case API_MDM_METADATA_SERVICE_TYPE:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_SERVICE_TYPE;
        break;

        case API_MDM_METADATA_PDL_CONTENT_TYPE:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_PDL_CONTENT_TYPE;
        break;

        case API_MDM_METADATA_CREDITLIST:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_RMD_CREDIT_TYPE;
        break;

        case API_MDM_METADATA_AUDIO_LANG_LIST:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_RMD_AUDIO_LANGUAGE;
        break;

        case API_MDM_METADATA_SUBTITLE_LANG_LIST:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_RMD_SUBTITLE_LANGUAGE;
        break;

        case API_MDM_METADATA_CRITICS_REVIEW_LIST:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_RMD_CRITIC_REVIEW;
        break;

        case API_MDM_METADATA_AWARDS_LIST:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_RMD_AWARD_INFO;
        break;

        case API_MDM_METADATA_MARKETING_MSG:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_RMD_MARKET_MESSAGE;
        break;

        case API_MDM_METADATA_KEYWORDS_LIST:
            pcdb_prop_type = (uint32_t)E_PCDB_PROP_RMD_KEYWORD_TAG;
        break;

        default:
        break;
    }

   return pcdb_prop_type;
}

/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetPropDataType
 *****************************************************************************/
 /*!
 *  \brief            This function get the mdm_req_data_type
 *
 *  \param[in]        mdm_metadata_prop - mdm_metadata_prop
 *
 *  \return           MDM_MDA_DATATYPE
 *
 *****************************************************************************/
static MDM_MDA_DATATYPE MDM_MDA_PCDB_GetPropDataType(
                            API_MDM_METADATA_PROPERTIES     mdm_metadata_prop)
{
    MDM_MDA_DATATYPE   mdm_req_data_type = MDM_MDA_DATATYPE_NONE;

    switch(mdm_metadata_prop)
    {
        /* ULONG Data Type */
        case API_MDM_METADATA_RECORD_SIZE:
        case API_MDM_METADATA_LAST_PLAYBACK_POSITION:
        case API_MDM_METADATA_RECORD_EXCEPTION_CODE:
        case API_MDM_METADATA_REMINDER_STATUS:
        case API_MDM_METADATA_DOWNLOAD_STATUS:
        case API_MDM_METADATA_DOWNLOAD_EXCEPTION_CODE:
        case API_MDM_METADATA_CONTENT_STATUS:
        case API_MDM_METADATA_DISK_ESTIMATED_SIZE:
        case API_MDM_METADATA_SERVICE_TYPE:
        case API_MDM_METADATA_PDL_CONTENT_TYPE:
        case API_MDM_METADATA_PDL_GROUP_ID:
        case API_MDM_METADATA_RECORDED_START_DATE_TIME:
        case API_MDM_METADATA_BOOKING_TIME:
        case API_MDM_METADATA_DISK_QUOTA_NAME:
        case API_MDM_METADATA_SIGNUP_CRID_INFO:
        case API_MDM_METADATA_RECORDED_DURATION:

            mdm_req_data_type = MDM_MDA_DATATYPE_ULONG;
        break;

        /* USHORT Data Type */
        case API_MDM_METADATA_CHANNEL_NUMBER:

            mdm_req_data_type = MDM_MDA_DATATYPE_USHORT;
        break;

        /* BOOL Data Type */
        case API_MDM_METADATA_RESTRICTED_FLAG:
        case API_MDM_METADATA_PLAYING_FLAG:
        case API_MDM_METADATA_KEEP_FLAG:
        case API_MDM_METADATA_LOCKED_FLAG:
        case API_MDM_METADATA_VIEWED_FLAG:
        case API_MDM_METADATA_PLAYBACK_AVAILABLE_STATUS:
        case API_MDM_METADATA_IS_FULLY_VIEWED:

            mdm_req_data_type = MDM_MDA_DATATYPE_BOOL;
        break;

        /* SYSTEM STRING Data Type */
        case API_MDM_METADATA_SYNOPSIS:
        case API_MDM_METADATA_LONG_SYNOPSIS:
        case API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY:
        case API_MDM_METADATA_OBJECT_ID:
        case API_MDM_METADATA_CHANNEL_NAME:
        case API_MDM_METADATA_CONTENT_URI:

            mdm_req_data_type = MDM_MDA_DATATYPE_SYSTEM_STRING;
        break;

        /* RAW_DATA With SYS STRING Data Type */
        case API_MDM_METADATA_OPPV_OPCODE:

            mdm_req_data_type = MDM_MDA_DATATYPE_DATA_SYS_STRING;
        break;

        default:
        break;
    }

   return mdm_req_data_type;
}


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_PerformRequest
 *****************************************************************************/
 /*!
 *  \brief            This function gives the callback to the CM with proper
 *                    values.
 *
 *  \param[in]        cm_session_handle - CM session handle
 *
 *  \param[in]        cm_callback_ptr   - CM callback that needs to be invoked.
 *
 *  \param[in]        client_src_data   - Contains the Pointer to the request_info
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_PCDB_PerformRequest(
                    uint32_t                     cm_session_handle,
                    MDM_CM_METADATA_CALLBACK     cm_callback_ptr,
                    void*                        client_src_data)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;
    MDM_RMD_REQUEST_INFO*       request_info = NULL;
    API_MDM_NOTIFY_RESPONSE     api_response =
        {API_MDM_INVALID_HANDLE, API_MDM_INVALID_HANDLE,
         API_MDM_RETRIEVAL_TYPE_UNDEF, API_MDM_INVALID_TAG,API_MDM_STATUS_OK,0,NULL};
    static uint32_t             pcdb_unique_response_handle =
                                    MDM_RMD_UNIQUE_HANDLE_COUNT_MIN_VALUE;
    MDM_MDA_RESPONSE_TYPE       mdm_response_type = MDM_MDA_RESPONSE_TYPE_UNDEF;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_PerformRequest");
    MDM_LOG_FN_ENTRY();

    do
    {

        if(NULL == cm_callback_ptr)
        {
            MDM_LOG_FATAL(("SUSPECIOUS: cm_callback_ptr is NULL"));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        request_info = (MDM_RMD_REQUEST_INFO *)client_src_data;

        /* Request PCDB to start Retrieve Result for given Program ID */
        mdm_status = MDM_MDA_PCDB_RetrieveResultForProgID(
                                request_info->req_info.pcdb_req_info->program_id,
                                MDM_PCDB_START_RETRIEVE_TYPE);
        if(MDM_INT_STATUS_OK == mdm_status)
        {
            api_response.retrieval_type     = request_info->mdm_ret_type;
            api_response.status             = API_MDM_STATUS_OK;
            api_response.error_response     = NULL;

            /*
             * For PCDB there is no Reponse handle concept,
             * so, create Unique Response Handle
             */
            api_response.response_handle =
                            MDM_RMD_CREATE_REQ_HANDLE(
                                        0, /* Default Value */
                                        pcdb_unique_response_handle);

            /* Increment unique number to next level */
            MDM_RMD_GET_NEXT_UNIQUE_REQ_HANDLE (pcdb_unique_response_handle);

            mdm_response_type = MDM_MDA_RESPONSE_TYPE_OK;

            /* Request PCDB to Stop Retrieve Result for given Program ID */
            if(MDM_INT_STATUS_OK != MDM_MDA_PCDB_RetrieveResultForProgID(
                                    request_info->req_info.pcdb_req_info->program_id,
                                    MDM_PCDB_STOP_RETRIEVE_TYPE))
            {
                MDM_LOG_ERROR(("Failed to Stop Retrieve Result with PCDB"));
            }
        }
        else
        {
            MDM_LOG_ERROR(("Program ID 0x%X is not available in Catalouge",
                                request_info->req_info.pcdb_req_info->program_id));

            api_response.status             = API_MDM_STATUS_NOT_OK;
            api_response.response_handle    = API_MDM_INVALID_HANDLE;

            mdm_response_type               = MDM_MDA_RESPONSE_TYPE_NOT_OK;

        }

        api_response.request_handle     = request_info->mdm_rmd_request_handle;
        api_response.user_tag           = request_info->user_tag; /* Give back Appl user tag */
        api_response.total              = 1;

        cm_callback_ptr(
                    cm_session_handle,
                    0, /* Nothing to pass in Client Source Handle */
                    (uint32_t)mdm_response_type,
                    &api_response,
                    sizeof(API_MDM_NOTIFY_RESPONSE));

    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/*lint -save -e717 */
/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetNumberOfPropertyObjects
 *****************************************************************************/
 /*!
 *  \brief            Based on the response handle from the response callback,
 *                    the appropriate number of object count of the required property
 *                    can be retrieved.
 *
 *  \param[in]        object_in_params - Pointer to the MDM_MDA_METADATA_OBJECT_INFO
 *
 *  \param[out]       num_of_objects  - Number of Object Handles.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_PCDB_GetNumberOfPropertyObjects(
                                void *                 object_in_params,
                                uint32_t *             p_num_objects)
{
    MDM_INT_STATUS                      mdm_status  = MDM_INT_STATUS_OK;
    PCDB_REQUEST_INFO *                 pcdb_req_info   = NULL;
    MDM_MDA_METADATA_OBJECT_INFO *      mdm_mrdvr_obj_info = NULL;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetNumberOfPropertyObjects");
    MDM_LOG_FN_ENTRY();

    mdm_mrdvr_obj_info = (MDM_MDA_METADATA_OBJECT_INFO *)object_in_params;
    pcdb_req_info      = (PCDB_REQUEST_INFO *)mdm_mrdvr_obj_info->client_info;

    do
    {
        /* If its Multip Count Property, need to ask PCDB to get actual Count */
        /* TBD: PCDB has to provide proper mapping for all properties to get count */
        if(MDM_IS_MULTI_COUNT_PCDB_PROPERTY(mdm_mrdvr_obj_info->metadata_prop_type))
        {
            /* Request PCDB to start Retrieve Result for given Program ID */
            mdm_status = MDM_MDA_PCDB_RetrieveResultForProgID(
                                    pcdb_req_info->program_id,
                                    MDM_PCDB_START_RETRIEVE_TYPE);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("Failed to Start Retrieve Result with PCDB"));
                break;
            }

            /* Request PCDB to get the count value for given property */
            mdm_status = MDM_MDA_PCDB_GetPropertyCount(
                                             pcdb_req_info->program_id,
                                             mdm_mrdvr_obj_info->metadata_prop_type,
                                             p_num_objects);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("Failed to GetPropertyCount for metadata_prop_type: 0x%X",
                            mdm_mrdvr_obj_info->metadata_prop_type));
                /*
                 * Should not break from the Loop, need to STOP PCDB RetriveResult
                 */
            }

            /* Request PCDB to Stop Retrieve Result for given Program ID */
            if(MDM_INT_STATUS_OK != MDM_MDA_PCDB_RetrieveResultForProgID(
                                    pcdb_req_info->program_id,
                                    MDM_PCDB_STOP_RETRIEVE_TYPE))
            {
                mdm_status = MDM_INT_STATUS_NOT_OK;
                MDM_LOG_ERROR(("Failed to Stop Retrieve Result with PCDB"));
            }
        }
        else
        {
            /* Default value always 1 */
            /* TBD: PCDB-Plugin need to handle */
            *p_num_objects = 1;
        }

    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}
/*lint -restore */

/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetPropertyCount
 *****************************************************************************/
 /*!
 *  \brief            Based on the response handle from the response callback,
 *                    the appropriate number of object count of the required property.
 *                    can be retrieved
 *
 *  \param[in]       program_id          -  program_id
 *  \param[in]       metadata_prop_type  -  Metadata property
 *  \param[out]      p_num_objects       -  Num of objects for "metadata_prop_type"
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_PCDB_GetPropertyCount(
                                uint32_t                    program_id,
                                API_MDM_METADATA_PROPERTIES metadata_prop_type,
                                uint32_t                   *p_num_objects)
{
    MDM_INT_STATUS      mdm_status          = MDM_INT_STATUS_OK;
    uint32_t            pcdb_prop_type      = (uint32_t)E_PCDB_PROP_UNDEF;
    uint32_t            temp_start_index    = 0; /* This is dummy variable */
    uint16_t            num_elements = 0;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetPropertyCount");
    MDM_LOG_FN_ENTRY();

    num_elements = (uint16_t)*p_num_objects;

    /*
     * Get PCDB Property Type for given MDM Property
     */
    pcdb_prop_type =
        MDM_MDA_PCDB_GetPCDBPropType(metadata_prop_type);

   /* Request PCDB to get the count value for given property */
    mdm_status = MDM_MDA_PCDB_GetUshortValue(
                                     program_id,
                                     temp_start_index,
                                     pcdb_prop_type,
                                     &num_elements,
                                     (bool)true);
    if(MDM_INT_STATUS_OK != mdm_status)
    {
        MDM_LOG_ERROR(("Failed to Count for PCDB Prop: 0x%X",
            pcdb_prop_type));
    }
    else
    {
        /* Fill the num of elements */
        *p_num_objects = num_elements;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetDataSetSubHandles
 *****************************************************************************/
 /*!
 *  \brief            Based on the response handle from the response callback,
 *                    the appropriate number of MetaData Subhandles
 *                    of the required property can be retrieved.
 *
 *  \param[in]        obj_handle_in_params - Pointer to the
 *                                          MDM_MDA_METADATA_OBJECT_HANDLE_INFO
 *  \param[out]        p_num_handle_requested  - Number ot Handles filled by
 *                              the CMDC Source.
 *  \param[out]        p_metadata_sub_handle - Pointer to the List of Metadata
 *                                      Sub-Handles.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_PCDB_GetDataSetSubHandles(
                            void*                       obj_handle_in_params,
                            uint32_t                    *p_num_handle_requested,
                            API_MDM_Object_Handle       *p_metadata_sub_handle)
{
    MDM_INT_STATUS                          mdm_status      = MDM_INT_STATUS_OK;
    MDM_MDA_METADATA_OBJECT_HANDLE_INFO *   object_handle_info = NULL;;
    uint32_t                                mdm_index       = 0;
    uint32_t                                temp_num_handle = 0;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetDataSetSubHandles");
    MDM_LOG_FN_ENTRY();

    object_handle_info = (MDM_MDA_METADATA_OBJECT_HANDLE_INFO *)obj_handle_in_params;


    MDM_LOG_PARAMS(("parent_handle: 0x%X num_handle_requested: 0x%X "
                    "start_index: 0x%X",
                    object_handle_info->object_handle,
                    *p_num_handle_requested,
                    object_handle_info->start_index));

    temp_num_handle = *p_num_handle_requested;

    /*
     * Pass the same parent_handle(Response Handle) back to the Application
     */
    for(mdm_index = 0;
        mdm_index < temp_num_handle;
        mdm_index++)
    {
        p_metadata_sub_handle[mdm_index] = object_handle_info->object_handle;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/*lint -save -e717 */
/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_RetrieveMetadata
 *****************************************************************************/
 /*!
 *  \brief            The data corresponding to the object handle has to be
 *                    retrieved from the PCDB.
 *
 *                    This function START the PCDB RetriveResult & then request
 *                    PCDB for respective PDDB Property. After retreval of
 *                    result, need to STOP the PCDB RetriveResult.
 *
 *  \param[in]        client_src_handle   - Pointer to MDM_RMD_REQUEST_INFO
 *  \param[in]        num_of_assets       - Number of assets for which the data
 *                                          should be retrieved
 *  \param[in]       retrieval_in_params  - Pointer to the
 *                                              MDM_MDA_IN_METADATA_RETRIEVAL
 *  \param[out]       retrieval_in_params - Pointer to the
 *                                             MDM_MDA_OUT_METADATA_RETRIEVAL
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_MDA_PCDB_RetrieveMetadata(
                                uintptr_t    client_src_handle,
                                uint32_t*   num_of_assets,
                                void*       retrieval_in_params,
                                void*       retrieval_out_params)
#else
MDM_INT_STATUS MDM_MDA_PCDB_RetrieveMetadata(
                                uint32_t    client_src_handle,
                                uint32_t*   num_of_assets,
                                void*       retrieval_in_params,
                                void*       retrieval_out_params)
#endif /* ENABLE_LP64_SUPPORT */
{
    MDM_INT_STATUS                      mdm_status  = MDM_INT_STATUS_OK;
    MDM_MDA_IN_METADATA_RETRIEVAL *     metadata_in_params = NULL;
    MDM_MDA_OUT_METADATA_RETRIEVAL *    metadata_out_params = NULL;
    PCDB_REQUEST_INFO *                 pcdb_request_info = NULL;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_RetrieveMetadata");
    MDM_LOG_FN_ENTRY();

    /* To remove PCLINT warning */
    num_of_assets = num_of_assets;

    metadata_in_params  = (MDM_MDA_IN_METADATA_RETRIEVAL *)retrieval_in_params;
    metadata_out_params = (MDM_MDA_OUT_METADATA_RETRIEVAL *)retrieval_out_params;
    pcdb_request_info   = (PCDB_REQUEST_INFO *)client_src_handle;

    do
    {
        /* Request PCDB to start Retrieve Result for given Program ID */
        mdm_status = MDM_MDA_PCDB_RetrieveResultForProgID(
                                pcdb_request_info->program_id,
                                MDM_PCDB_START_RETRIEVE_TYPE);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Start Retrieve Result with PCDB"));
            break;
        }

        /*
         * Request PCDB to Retrieve Result as per property requested
         * in p_data for given Program ID
         */
        mdm_status = MDM_MDA_PCDB_RetrieveMetadataFromPCDB(
                                        *metadata_in_params->p_object_handle,
                                         pcdb_request_info,
                                         metadata_in_params->start_index,
                                         metadata_out_params->num_of_assets,
                                         metadata_out_params->p_data);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to RetrieveMetadataFromPCDB for "
                            "p_object_handle: 0x%X",
                            metadata_in_params->p_object_handle));
            /*
             * Should not break from the Loop, need to STOP PCDB RetriveResult
             */
        }
        /* For Non-MultiCount Properties, set default p_num_elements as 1 */
        else if(!MDM_IS_MULTI_COUNT_PCDB_PROPERTY(metadata_out_params->p_data->metadata_property_type))
        {
            /* Default value always 1 */
            /* TBD: PCDB-Plugin need to handle */
            *metadata_out_params->num_of_assets  = 1;
        }

        /* Request PCDB to Stop Retrieve Result for given Program ID */
        if(MDM_INT_STATUS_OK != MDM_MDA_PCDB_RetrieveResultForProgID(
                                pcdb_request_info->program_id,
                                MDM_PCDB_STOP_RETRIEVE_TYPE))
        {
            /*
             * In failure case, MDM cant return failed because, memory which
             * is allocated in term of System String, Locator & Dynamically for
             * properties EPGE has to free it
             */
            MDM_LOG_ERROR(("Failed to Stop Retrieve Result with PCDB"));
        }

    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}
/*lint -restore */


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_RetrieveMetadataFromPCDB
 *****************************************************************************/
 /*!
 *  \brief            The data corresponding to the object handle has to be
 *                    retrieved from the PCDB.
 *
 *  \param[in]       p_object_handle   -  object handle/Response Handle
 *  \param[in]       program_id        -  program_id
 *  \param[in]       start_index       -  start index
 *  \param[in/out]   p_num_elements    -  num of elemebts to be retrieved
 *  \param[out]      p_data            -  Data Pointer
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_PCDB_RetrieveMetadataFromPCDB(
                                          API_MDM_Object_Handle   p_object_handle,
                                          PCDB_REQUEST_INFO *     pcdb_req_info,
                                          uint32_t                start_index,
                                          uint32_t *              p_num_elements,
                                          API_MDM_DATA *          p_data)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_MDA_DATATYPE            mdm_req_data_type = MDM_MDA_DATATYPE_NONE;
    uint32_t                    pcdb_prop_type = (uint32_t)E_PCDB_PROP_UNDEF;
    uint32_t                    program_id;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_RetrieveMetadataFromPCDB");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("Requested MDM Property: 0x%X", p_data->metadata_property_type));

    /* For Better Code Optimization & Readability */
    program_id = pcdb_req_info->program_id;

    switch(p_data->metadata_property_type)
    {
        case API_MDM_METADATA_BASE_CONTENT_DATA:
        {
            mdm_status = MDM_MDA_PCDB_GetBaseContentData(
                                                p_object_handle,
                                                pcdb_req_info,
                                                start_index,
                                                p_data);
        }
        break;

        case API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY:
        {
            mdm_status = MDM_MDA_PCDB_GetContentDelieveryProperty(
                                                p_object_handle,
                                                program_id,
                                                start_index,
                                                p_data);
        }
        break;

        case API_MDM_METADATA_GENRE_LIST:
        {
            mdm_status = MDM_MDA_PCDB_GetGenreList(
                                                program_id,
                                                start_index,
                                                p_data);
        }
        break;

        case API_MDM_METADATA_DRM_FLAGS:
        {
            mdm_status = MDM_MDA_PCDB_GetContentDRMFlags(
                                                p_object_handle,
                                                program_id,
                                                start_index,
                                                p_data);
        }
        break;

        case API_MDM_METADATA_PURCHASE_INFO:
        {
            mdm_status = MDM_MDA_PCDB_GetPurchaseInfo(
                                                program_id,
                                                start_index,
                                                p_data);
        }
        break;

        case API_MDM_METADATA_BOOKING_TYPE:
        {
            mdm_status = MDM_MDA_PCDB_GetBookingType(
                                                program_id,
                                                start_index,
                                                p_data);
        }
        break;

        case API_MDM_METADATA_RECORD_STATUS:
        {
            mdm_status = MDM_MDA_PCDB_GetRecordStatus(
                                                program_id,
                                                start_index,
                                                p_data);
        }
        break;

        case API_MDM_METADATA_RECORD_SIZE:
        {
            mdm_status = MDM_MDA_PCDB_GetRecordSize(
                                                program_id,
                                                start_index,
                                                p_data);
        }
        break;

        case API_MDM_METADATA_LAST_PLAYBACK_POSITION:
        {
            mdm_status = MDM_MDA_PCDB_GetLastPlaybackPosition(
                                                program_id,
                                                start_index,
                                                p_data);
        }
        break;

        case API_MDM_METADATA_DISK_QUOTA_NAME:
        {
            mdm_status = MDM_MDA_PCDB_GetDiskQuotaName(
                                                program_id,
                                                start_index,
                                                p_data);
        }
        break;

        case API_MDM_METADATA_PROGRAM_ID:
        {
            mdm_status = MDM_MDA_PCDB_GetProgramID(
                                                program_id,
                                                start_index,
                                                p_data);
        }
        break;

        case API_MDM_METADATA_OBJECT_ID:
        {
            mdm_status = MDM_MDA_PCDB_GetObjectID(
                                                program_id,
                                                p_data);
        }
        break;

        case API_MDM_METADATA_PDL_ASSET_ID:
        {
            mdm_status = MDM_MDA_PCDB_GetPDLAssetID(
                                                program_id,
                                                start_index,
                                                p_data);
        }
        break;

        case API_MDM_METADATA_PDL_GROUP_ID:
        {
            mdm_status = MDM_MDA_PCDB_GetPDLGroupID(
                                                program_id,
                                                start_index,
                                                p_data);
        }
        break;

        case API_MDM_METADATA_CREDITLIST:
        {
            mdm_status = MDM_MDA_PCDB_GetCreditMetadataList(
                                                p_object_handle,
                                                program_id,
                                                start_index,
                                                p_num_elements,
                                                p_data);
        }
        break;

        case API_MDM_METADATA_MEDIA_INFO_LIST:
        {
            mdm_status = MDM_MDA_PCDB_GetMediaInfo(
                                                p_object_handle,
                                                program_id,
                                                start_index,
                                                p_data);
        }
        break;

        case API_MDM_METADATA_AUDIO_LANG_LIST:
        case API_MDM_METADATA_SUBTITLE_LANG_LIST:
        case API_MDM_METADATA_CRITICS_REVIEW_LIST:
        case API_MDM_METADATA_AWARDS_LIST:
        case API_MDM_METADATA_MARKETING_MSG:
        case API_MDM_METADATA_KEYWORDS_LIST:
        {
            /*
             * Get PCDB Property Type for given MDM Property
             */
            pcdb_prop_type =
                MDM_MDA_PCDB_GetPCDBPropType(
                        p_data->metadata_property_type);

            /* Retrieve System String List Properties */
            mdm_status = MDM_MDA_PCDB_GetSysStringMetadatList(
                                                program_id,
                                                start_index,
                                                p_num_elements,
                                                pcdb_prop_type,
                                                p_data);
        }
        break;

        case API_MDM_METADATA_SYNOPSIS:
        case API_MDM_METADATA_LONG_SYNOPSIS:
        case API_MDM_METADATA_PDL_CATALOGUE_ID:
        case API_MDM_METADATA_CHANNEL_NUMBER:
        case API_MDM_METADATA_CHANNEL_NAME:
        case API_MDM_METADATA_RECORDED_START_DATE_TIME:
        case API_MDM_METADATA_BOOKING_TIME:
        case API_MDM_METADATA_DISK_ESTIMATED_SIZE:
        case API_MDM_METADATA_RECORDED_DURATION:
        case API_MDM_METADATA_RECORD_EXCEPTION_CODE:
        case API_MDM_METADATA_CONTENT_STATUS:
        case API_MDM_METADATA_REMINDER_STATUS:
        case API_MDM_METADATA_RESTRICTED_FLAG:
        case API_MDM_METADATA_PLAYING_FLAG:
        case API_MDM_METADATA_KEEP_FLAG:
        case API_MDM_METADATA_LOCKED_FLAG:
        case API_MDM_METADATA_VIEWED_FLAG:
        case API_MDM_METADATA_DOWNLOAD_STATUS:
        case API_MDM_METADATA_PLAYBACK_AVAILABLE_STATUS:
        case API_MDM_METADATA_DOWNLOAD_EXCEPTION_CODE:
        case API_MDM_METADATA_CONTENT_URI:
        case API_MDM_METADATA_IS_FULLY_VIEWED:
        case API_MDM_METADATA_SIGNUP_CRID_INFO:
        case API_MDM_METADATA_OPPV_OPCODE:
        case API_MDM_METADATA_SERVICE_TYPE:
        case API_MDM_METADATA_PDL_CONTENT_TYPE:
        {
            /*
             * Get PCDB Property Type for given MDM Property
             */
            pcdb_prop_type =
                MDM_MDA_PCDB_GetPCDBPropType(
                        p_data->metadata_property_type);

            /*
             * Get PCDB Property Data Type for given MDM Property
             */
            mdm_req_data_type =
                MDM_MDA_PCDB_GetPropDataType(
                            p_data->metadata_property_type);

            /* Request PCDB property */
            mdm_status = MDM_MDA_PCDB_GetPcdbMetaData(
                                            program_id,
                                            start_index,
                                            pcdb_prop_type,
                                            mdm_req_data_type,
                                            p_data);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("Failed to Get PCDB Meta Data for Property: 0x%X",
                    p_data->metadata_property_type));
            }
        }
        break;

        default:
        {
            MDM_LOG_ERROR(("Invalid MetaData Property"));
        }
        break;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetPcdbMetaData
 *****************************************************************************/
 /*!
 *  \brief          This function Retrieves PCDB for MetaData for Common
 *                  properties.
 *
 *  \param[in]       program_id             - program_id
 *  \param[in]       start_index            - start_index
 *  \param[in]       pcdb_prop_type         -  PCDB_PROP
 *  \param[in]       mdm_req_data_type      -  MDM_MDA_DATATYPE
 *  \param[out]      p_data                 -  Data Pointer
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_PCDB_GetPcdbMetaData(
                              uint32_t                      program_id,
                              uint32_t                      start_index,
                              uint32_t                      pcdb_prop_type,
                              MDM_MDA_DATATYPE              mdm_req_data_type,
                              API_MDM_DATA *                p_data)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_PCDB_GetPcdbMetaData");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("PCDB Property: 0x%X", pcdb_prop_type));

    switch(mdm_req_data_type)
    {
        case MDM_MDA_DATATYPE_ULONG:
        {
            mdm_status = MDM_MDA_PCDB_GetUlongValue(
                                        program_id,
                                        start_index,
                                        pcdb_prop_type,
                                        (uint32_t *)p_data->request_data_ptr.p_extended_content_data);
        }
        break;

        case MDM_MDA_DATATYPE_USHORT:
        {
            mdm_status = MDM_MDA_PCDB_GetUshortValue(
                                        program_id,
                                        start_index,
                                        pcdb_prop_type,
                                        (uint16_t *)p_data->request_data_ptr.p_extended_content_data,
                                        (bool)false);
        }
        break;

        case MDM_MDA_DATATYPE_BOOL:
        {
            mdm_status = MDM_MDA_PCDB_GetBoolValue(
                                        program_id,
                                        start_index,
                                        pcdb_prop_type,
                                        (bool *)p_data->request_data_ptr.p_extended_content_data);
        }
        break;

        case MDM_MDA_DATATYPE_SYSTEM_STRING:
        {
            mdm_status = MDM_MDA_PCDB_GetSysStringValue(
                                        program_id,
                                        start_index,
                                        pcdb_prop_type,
                                        (SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data);
        }
        break;

        case MDM_MDA_DATATYPE_DATA_SYS_STRING:
        {
            mdm_status = MDM_MDA_PCDB_GetDataSysStringValue(
                                        program_id,
                                        start_index,
                                        pcdb_prop_type,
                                        (SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data,
                                        (bool)false);
        }
        break;

        default:
        break;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


