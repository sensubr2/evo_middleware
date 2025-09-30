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
*  Task/Module Name     : MDM MRDVR interface with Navigator
*  File Name            : mdm_mda_mrdvr.c
*  Author               : Mahind PG
*  Originated           : 25/04/12
*
*  Description          : This file will have all the interface MDM implementation
*                         for MRDVR.
*
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/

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
#include "parambagtypes.h"
#include "parambagapi.h"
#include "navitypes.h"
#include "navt_port.h"
#include "naviapi.h"
/*lint -save -e783 */
#include "navtools.h"
/*lint -restore */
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
#include "mdm_mda_cmdc.h"
#include "mdm_rmd_client.h"

#include "mdm_rmd_client_internal.h"
#include "mdm_mda_mrdvr.h"


/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/

/*=======================================================================*/
/*===============Static Global Defines & Structures =====================*/
/*=======================================================================*/

/* Defined Macros */
#define MDM_NAV_MAX_METADATA_PROPERTIES                     (128U)

#define MDM_MRDVR_MAX_BASE_CONTENT_METADATA_PROPERTIES      (13U)

#define MDM_MRDVR_MAX_GENRE_METADATA_PROPERTIES             (2U)

#define MDM_MRDVR_MAX_CONTENT_DRM_METADATA_PROPERTIES       (2U)

#define MDM_MRDVR_MAX_PURCHAGE_METADATA_PROPERTIES          (2U)

#define MDM_MRDVR_MAX_BOOKING_TYPE_METADATA_PROPERTIES      (3U)

#define MDM_MRDVR_MAX_RECORD_STATUS_METADATA_PROPERTIES     (2U)

#define MDM_MRDVR_MAX_VIDEO_FORMAT_METADATA_PROPERTIES      (3U)

#define MDM_MRDVR_MAX_CONTENT_INSTANCE_DELIVERY_PROPERTIES  (2U)

#define MDM_MRDVR_MAX_REQ_BASE_METADATA_PROPERTIES          (MDM_MRDVR_MAX_BASE_CONTENT_METADATA_PROPERTIES - MDM_MRDVR_MAX_VIDEO_FORMAT_METADATA_PROPERTIES)

#define MDM_MRDVR_MAX_BROWSE_PARAM                          (4U)


/* Global Variables */
static NAV_OPERATION_HANDLE     f_browse_session_handle = NAV_INVALID_HANDLE;

uint32_t f_total_individual_nav_prop = 0U;


/* Function Prototypes */
/*=======================================================================*/
/*===================Static Function Prototypes =========================*/
/*=======================================================================*/

static MDM_INT_STATUS MDM_MDA_InitializeMRDVR(void);

/* Function callback need to register with Navigator to get a
 * callback for:
 *        1) to inform browse session creation status
 *        2) to inform browse session destruction status
 *        3) to return browse response(data) */
void MDMX_MRDVR_BrowseCallBackFun(
                                     NAV_OPERATION_HANDLE    browse_session_hdl,
                                     void *                 browse_response,
                                     NAV_BROWSE_NOTIFY_TYPE ntfy_type,
                                     NAV_API_TYPE           api_type,
                                     NAV_INT32              upnp_error_code,
                                     NAV_USER_COOKIE        user_ctx);

static NAV_PARAM_FILTER_TYPE MDM_MDA_MapMDMPropToNavProp(
                                    API_MDM_METADATA_PROPERTIES     mdm_metadata_prop);

static NAVT_REQ_PROPERTY_TYPE MDM_MDA_MRDVR_GetNavRequestPropType(
                                    API_MDM_METADATA_PROPERTIES     mdm_metadata_prop);

static MDM_INT_STATUS MDM_MDA_MRDVR_GetBaseContentData(
                                    API_MDM_Object_Handle     p_object_handle,
                                    MRDVR_REQUEST_INFO *      mrdvr_req_info,
                                    API_MDM_DATA              *p_data);

static NAVT_REQ_PROPERTY_DATA_TYPE MDM_MDA_MRDVR_GetNavReqPropDataType(
                                    API_MDM_METADATA_PROPERTIES     mdm_metadata_prop);

static void MDM_MDA_AggregateNavigatorBaseContentProp(
                                    uint32_t    index_val,
                                    uint32_t *  nav_metatdata_property);

static void MDM_MDA_AggregateNavigatorGenreProp(
                                    uint32_t    index_val,
                                    uint32_t *  nav_metatdata_property);

static void MDM_MDA_AggregateNavigatorContentDRMProp(
                                    uint32_t    index_val,
                                    uint32_t *  nav_metatdata_property);

static void MDM_MDA_AggregateNavigatorPurchaseProp(
                                    uint32_t    index_val,
                                    uint32_t *  nav_metatdata_property);

static void MDM_MDA_AggregateNavigatorBookingTypeProp(
                                    uint32_t    index_val,
                                    uint32_t *  nav_metatdata_property);

static void MDM_MDA_AggregateNavigatorRecordStatusProp(
                                    uint32_t    index_val,
                                    uint32_t *  nav_metatdata_property);

static void MDM_MDA_AggregateNavigatorContentInstanceDeliveryProp(
                                    uint32_t    index_val,
                                    uint32_t *  nav_metatdata_property);


static void MDM_MDA_AggregateNavigatorRetrieveBaseContentProp(
                                    NAVT_REQ_PROPERTY_TYPE *  nav_retrieve_prop);

static MDM_INT_STATUS MDM_MDA_MRDVR_MapMDMMetadataPropToNavProp(
                                    uint32_t                num_of_metadata_prop,
                                    uint32_t *              metadata_property_list,
                                    NAV_PARAM_FILTER_TYPE * nav_metadata_property,
                                    uint32_t *              num_of_metadata_properties);

static MDM_INT_STATUS MDM_MDA_MRDVR_GetNavContentDelieveryProperty(
                                      API_MDM_Object_Handle         p_object_handle,
                                      uint32_t                      start_index,
                                      uint32_t *                    p_num_elements,
                                      API_MDM_DATA *                p_data);

static MDM_INT_STATUS MDM_MDA_MRDVR_GetOtherBaseContentData(
                                      API_MDM_Object_Handle     p_object_handle,
                                      MRDVR_REQUEST_INFO *      mrdvr_req_info,
                                      API_MDM_DATA              *p_data);

static MDM_INT_STATUS MDM_MDA_MRDVR_GetVideoFormatData(
                                      API_MDM_Object_Handle   p_object_handle,
                                      API_MDM_DATA            *p_data);

 static void MDM_MDA_MRDVR_StubOtherBaseContentData(API_MDM_DATA     *p_data);

static MDM_INT_STATUS MDM_MDA_MRDVR_GetNavMetaData(
                                      API_MDM_Object_Handle         p_object_handle,
                                      uint32_t                      start_index,
                                      uint32_t *                    p_num_elements,
                                      API_MDM_DATA *                p_data,
                                      NAVT_REQ_PROPERTY_TYPE        nav_prop_type,
                                      NAVT_REQ_PROPERTY_DATA_TYPE   nav_req_prop_data_type);

static MDM_INT_STATUS MDM_MDA_MRDVR_GetNavGenreList(
                                      API_MDM_Object_Handle         p_object_handle,
                                      uint32_t                      start_index,
                                      uint32_t *                    p_num_elements,
                                      API_MDM_DATA *                p_data);

static MDM_INT_STATUS MDM_MDA_MRDVR_GetNavContentDRMFlags(
                                      API_MDM_Object_Handle         p_object_handle,
                                      uint32_t                      start_index,
                                      uint32_t *                    p_num_elements,
                                      API_MDM_DATA *                p_data);

static MDM_INT_STATUS MDM_MDA_MRDVR_GetNavPurchaseInfo(
                                      API_MDM_Object_Handle         p_object_handle,
                                      uint32_t                      start_index,
                                      uint32_t *                    p_num_elements,
                                      API_MDM_DATA *                p_data);

static MDM_INT_STATUS MDM_MDA_MRDVR_GetNavBookingType(
                                      API_MDM_Object_Handle         p_object_handle,
                                      uint32_t                      start_index,
                                      uint32_t *                    p_num_elements,
                                      API_MDM_DATA *                p_data);

static MDM_INT_STATUS MDM_MDA_MRDVR_GetNavRecordStatus(
                                      API_MDM_Object_Handle         p_object_handle,
                                      uint32_t                      start_index,
                                      uint32_t *                    p_num_elements,
                                      API_MDM_DATA *                p_data);

static MDM_INT_STATUS MDM_MDA_MRDVR_ParseContentIdentifier(
                                      uint8_t *        content_identifier,
                                      uint8_t **       udn_string,
                                      uint8_t **       object_id);

static MDM_INT_STATUS MDM_MDA_MRDVR_CreatePerformParamBag(
                                      MRDVR_REQUEST_INFO *        mrdvr_req_info,
                                      uint8_t *                   udn_string,
                                      PARAMBAG_PARAMETER_BAG *    param_bag);


/*=======================================================================*/
/*============================= Function Definitions ====================*/
/*=======================================================================*/

/******************************************************************************
 *  Function Name : MDM_MDA_InitializeMRDVR
 *****************************************************************************/
 /*!
 *  \brief            Initialising the MRDVR:
 *                    This Function creates the browse session with the
 *                    Navigator. Store the browse session handle globally.
 *
 *                    ParamBag created in this function stays life long
 *                    of MDM.
 *
 *  \param[in]        None
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_InitializeMRDVR(void)
{
    NAV_API_STATUS              navigator_status = NAV_STATUS_NOT_OK;
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    PARAMBAG_API_STATUS         parambag_status = PARAMBAG_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE        browse_session_hdl;
    PARAMBAG_PARAMETER_BAG      param_bag = PARAMBAG_INVALID_HANDLE;
    PARAMBAG_BAG_PARAMETER      browsing_params;
    PARAMBAG_ULONG              no_browse_param = 1;

    MDM_DECLARE_FUNCTION("MDM_MDA_InitializeMRDVR");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(&param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            MDM_LOG_FATAL(("PARAMBAG_API_Create Failed, parambag_status:[%u]",
                parambag_status));
            break;
        }

        MDM_LOG_INFO1(("param_bag Handle:0x%X", param_bag));

        /* Update Device Type */
        browsing_params.type                      = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        browsing_params.data_type                 = PARAMBAG_PARAM_DATATYPE_INT;
        browsing_params.data.int_value            = (PARAMBAG_ULONG)DLNA_DMP;

        /* Set Paramag parameters */
        parambag_status = PARAMBAG_API_SetParameter(
                                        param_bag,
                                        &browsing_params,
                                        no_browse_param /* No. of Browse Params */);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            MDM_LOG_FATAL(("PARAMBAG_API_SetParameter Failed, parambag_status:[%u]",
                parambag_status));
            break;
        }

        /* Create Browse Session with Navigator */
        navigator_status = NAVIGATOR_API_BrowseCreateSession(
                                            &browse_session_hdl,
                                            param_bag,
                                            (NAV_BrowseCallBackFn)MDMX_MRDVR_BrowseCallBackFun);
        if(NAV_STATUS_OK != navigator_status)
        {
            MDM_LOG_FATAL(("NAVIGATOR_API_BrowseCreateSession Failed, navigator_status:[%u]",
                navigator_status));
            break;
        }

        MDM_LOG_INFO1(("browse_session_hdl:0x%X", browse_session_hdl));

        /* Store the Brower Session Handle Globally */
        f_browse_session_handle = browse_session_hdl;

        /* Everything is OK */
        mdm_status = MDM_INT_STATUS_OK;

    } while(false);

    /* Destroy the Param Bag */
    if(PARAMBAG_INVALID_HANDLE != param_bag)
    {
        (void)PARAMBAG_API_ParameterBagDestroy(param_bag);
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_MapMDMPropToNavProp
 *****************************************************************************/
 /*!
 *  \brief            Mapping the MDM properties with Navigator
 *
 *  \param[out]       None
 *
 *  \return           None
 *
 *****************************************************************************/
static NAV_PARAM_FILTER_TYPE MDM_MDA_MapMDMPropToNavProp(
                                API_MDM_METADATA_PROPERTIES     mdm_metadata_prop)
{
    NAV_PARAM_FILTER_TYPE   nav_filter_type = NAV_FILTER_ALL;

    switch(mdm_metadata_prop)
    {
        case API_MDM_METADATA_SYNOPSIS:
            nav_filter_type = NAV_FILTER_DESCRIPTION;
        break;

        case API_MDM_METADATA_LONG_SYNOPSIS:
            nav_filter_type = NAV_FILTER_LONG_DESCRIPTION;
        break;

        case API_MDM_METADATA_OBJECT_ID:
            nav_filter_type = NAV_FILTER_OBJECT_ID;
        break;

        case API_MDM_METADATA_PDL_ASSET_ID:
            nav_filter_type = NAV_FILTER_PDL_ASSET_ID;
        break;

        case API_MDM_METADATA_PDL_CATALOGUE_ID:
            nav_filter_type = NAV_FILTER_PDL_CATALOG_ID;
        break;

        case API_MDM_METADATA_PDL_GROUP_ID:
            nav_filter_type = NAV_FILTER_PDL_GROUP_ID;
        break;

        case API_MDM_METADATA_PROGRAM_ID:
            nav_filter_type = NAV_FILTER_PROGRAM_ID;
        break;

        case API_MDM_METADATA_CHANNEL_NUMBER:
            nav_filter_type = NAV_FILTER_CHANNEL_NR;
        break;

        case API_MDM_METADATA_CHANNEL_NAME:
            nav_filter_type = NAV_FILTER_CHANNEL_NAME;
        break;

        case API_MDM_METADATA_RECORDED_START_DATE_TIME:
            nav_filter_type = NAV_FILTER_RECORD_START_DATETIME;
        break;

        case API_MDM_METADATA_BOOKING_TYPE:
            nav_filter_type = NAV_FILTER_BOOKING_TYPE;
        break;

        case API_MDM_METADATA_BOOKING_TIME:
            nav_filter_type = NAV_FILTER_BOOKING_TIME;
        break;

        case API_MDM_METADATA_RECORD_SIZE:
            nav_filter_type = NAV_FILTER_RES_SIZE;
        break;

        case API_MDM_METADATA_RECORDED_DURATION:
            nav_filter_type = NAV_FILTER_RECORD_DURATION;
        break;

        case API_MDM_METADATA_LAST_PLAYBACK_POSITION:
            nav_filter_type = NAV_FILTER_LAST_PLAYBACK_POS;
        break;

        case API_MDM_METADATA_RECORD_EXCEPTION_CODE:
            nav_filter_type = NAV_FILTER_REC_EXCEPTION;
        break;

        case API_MDM_METADATA_CONTENT_STATUS:
            nav_filter_type = NAV_FILTER_CONTENT_STATUS;
        break;

        case API_MDM_METADATA_REMINDER_STATUS:
            nav_filter_type = NAV_FILTER_REMINDER_STATUS;
        break;

        case API_MDM_METADATA_DISK_QUOTA_NAME:
            nav_filter_type = NAV_FILTER_BOOKING_DISK_QUOTA_NAME;
        break;

        case API_MDM_METADATA_RESTRICTED_FLAG:
            nav_filter_type = NAV_FILTER_RESTRICTED;
        break;

        case API_MDM_METADATA_PLAYING_FLAG:
            nav_filter_type = NAV_FILTER_IS_PLAYING;
        break;

        case API_MDM_METADATA_KEEP_FLAG:
            nav_filter_type = NAV_FILTER_BOOKING_KEEP;
        break;

        case API_MDM_METADATA_LOCKED_FLAG:
            nav_filter_type = NAV_FILTER_BOOKING_LOCK;
        break;

        case API_MDM_METADATA_VIEWED_FLAG:
            nav_filter_type = NAV_FILTER_IS_VIEWED;
        break;

        case API_MDM_METADATA_DOWNLOAD_STATUS:
            nav_filter_type = NAV_FILTER_PDL_DOWNLOAD_STATUS;
        break;

        case API_MDM_METADATA_PLAYBACK_AVAILABLE_STATUS:
            nav_filter_type = NAV_FILTER_PDL_PLAYBACK_AVAILABLE;
        break;

        case API_MDM_METADATA_DOWNLOAD_EXCEPTION_CODE:
            nav_filter_type = NAV_FILTER_OPCODEDOWNLOAD_EXCEPTION_CODE;
        break;

        case API_MDM_METADATA_CONTENT_URI:
            nav_filter_type = NAV_FILTER_CONTENT_URI;
        break;

        case API_MDM_METADATA_DISK_ESTIMATED_SIZE:
            nav_filter_type = NAV_FILTER_DISK_ESTIMATED_SIZE;
        break;

        case API_MDM_METADATA_IS_FULLY_VIEWED:
            nav_filter_type = NAV_FILTER_IS_FULLY_VIEWED;
        break;

        case API_MDM_METADATA_SIGNUP_CRID_INFO:
            nav_filter_type = NAV_FILTER_SIGNUP_CRID_INFO;
        break;

        case API_MDM_METADATA_OPPV_OPCODE:
            nav_filter_type = NAV_FILTER_OPPV_OPCODE;
        break;

        case API_MDM_METADATA_SERVICE_TYPE:
            nav_filter_type = NAV_FILTER_SERVICE_TYPE;
        break;

        case API_MDM_METADATA_PDL_CONTENT_TYPE:
            nav_filter_type = NAV_FILTER_PDL_CONTENT_TYPE;
        break;

        case API_MDM_METADATA_IS_HEP_PURCHASED:
            nav_filter_type = NAV_FILTER_HEP_PURCHASED;
        break;

        case API_MDM_METADATA_OFFER_ID:
            nav_filter_type = NAV_FILTER_OFFER_ID;
        break;

        case API_MDM_METADATA_REPORTED_VIEWED:
            nav_filter_type = NAV_FILTER_REPORTED_VIEWED;
        break;

        default:
        break;
    }

   return nav_filter_type;
}


/******************************************************************************
 *  Function Name : MDM_MDA_AggregateNavigatorBaseContentProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the Base content properties
 *
 *  \param[int]       index_val  - index_val
 *
 *  \param[out]       mdm_metatdata_property  - MDM Base content metadata property
 *
 *  \return           None
 *
 *****************************************************************************/
static void MDM_MDA_AggregateNavigatorBaseContentProp(
                                    uint32_t    index_val,
                                    uint32_t *  nav_metatdata_property)
{
    MDM_DECLARE_FUNCTION("MDM_MDA_AggregateNavigatorBaseContentProp");
    MDM_LOG_FN_ENTRY();

    nav_metatdata_property[index_val++] = (uint32_t)NAV_FILTER_CHANNEL_ID;
    nav_metatdata_property[index_val++] = (uint32_t)NAV_FILTER_SERIES_ID;
    nav_metatdata_property[index_val++] = (uint32_t)NAV_FILTER_PROGRAM_ID;
    nav_metatdata_property[index_val++] = (uint32_t)NAV_FILTER_RATING;
    nav_metatdata_property[index_val++] = (uint32_t)NAV_FILTER_TITLE;
    nav_metatdata_property[index_val++] = (uint32_t)NAV_FILTER_SCHD_START_TIME;
    nav_metatdata_property[index_val++] = (uint32_t)NAV_FILTER_SCHD_DURATION;
    nav_metatdata_property[index_val++] = (uint32_t)NAV_FILTER_HD_FLAG;
    nav_metatdata_property[index_val++] = (uint32_t)NAV_FILTER_SD_FLAG;
    nav_metatdata_property[index_val++] = (uint32_t)NAV_FILTER_3D_FLAG;
    nav_metatdata_property[index_val++] = (uint32_t)NAV_FILTER_FINAL_EXPIRY_DATE;
    nav_metatdata_property[index_val++] = (uint32_t)NAV_FILTER_EPG_INFO_BITS;
    nav_metatdata_property[index_val++] = (uint32_t)NAV_FILTER_SIGNUP_ID;

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MDM_MDA_AggregateNavigatorPurchaseProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the Genre properties
 *
 *  \param[int]       index_val  - index_val
 *
 *  \param[out]       mdm_metatdata_property  - mdm_metatdata_property
 *
 *  \return           None
 *
 *****************************************************************************/
static void MDM_MDA_AggregateNavigatorGenreProp(
                                    uint32_t    index_val,
                                    uint32_t *  nav_metatdata_property)
{
    MDM_DECLARE_FUNCTION("MDM_MDA_AggregateNavigatorGenreProp");
    MDM_LOG_FN_ENTRY();

    nav_metatdata_property[index_val++] = (uint32_t)NAV_FILTER_GENRE;
    nav_metatdata_property[index_val++] = (uint32_t)NAV_FILTER_SUB_GENRE;

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MDM_MDA_AggregateNavigatorContentDRMProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the Content DRM Flags properties
 *
 *  \param[int]       index_val  - index_val
 *
 *  \param[out]       mdm_metatdata_property  - mdm_metatdata_property
 *
 *  \return           None
 *
 *****************************************************************************/
static void MDM_MDA_AggregateNavigatorContentDRMProp(
                                    uint32_t    index_val,
                                    uint32_t *  nav_metatdata_property)
{
    MDM_DECLARE_FUNCTION("MDM_MDA_AggregateNavigatorContentDRMProp");
    MDM_LOG_FN_ENTRY();

    nav_metatdata_property[index_val++] = (uint32_t)NAV_FILTER_IPPV_FLAG;
    nav_metatdata_property[index_val++] = (uint32_t)NAV_FILTER_OPPV_FLAG;

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MDM_MDA_AggregateNavigatorPurchaseProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the Purchase properties
 *
 *  \param[int]       index_val  - index_val
 *
 *  \param[out]       mdm_metatdata_property  - mdm_metatdata_property
 *
 *  \return           None
 *
 *****************************************************************************/
static void MDM_MDA_AggregateNavigatorPurchaseProp(
                                    uint32_t    index_val,
                                    uint32_t *  nav_metatdata_property)
{
    MDM_DECLARE_FUNCTION("MDM_MDA_AggregateNavigatorPurchaseProp");
    MDM_LOG_FN_ENTRY();

    nav_metatdata_property[index_val++] = (uint32_t)NAV_FILTER_PURCHASE_PACKET;
    nav_metatdata_property[index_val++] = (uint32_t)NAV_FILTER_PURCHASE_PACKET_VALID;

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}



/******************************************************************************
 *  Function Name : MDM_MDA_AggregateNavigatorBookingTypeProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the Booking Type properties
 *
 *  \param[int]       index_val  - index_val
 *
 *  \param[out]       mdm_metatdata_property  - mdm_metatdata_property
 *
 *  \return           None
 *
 *****************************************************************************/
static void MDM_MDA_AggregateNavigatorBookingTypeProp(
                                    uint32_t    index_val,
                                    uint32_t *  nav_metatdata_property)
{
    MDM_DECLARE_FUNCTION("MDM_MDA_AggregateNavigatorBookingTypeProp");
    MDM_LOG_FN_ENTRY();

    nav_metatdata_property[index_val++] = (uint32_t)NAV_FILTER_BOOKING_TYPE;
    nav_metatdata_property[index_val++] = (uint32_t)NAV_FILTER_BASE_TYPE;
    nav_metatdata_property[index_val++] = (uint32_t)NAV_FILTER_BOOKING_SOURCE;

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}



/******************************************************************************
 *  Function Name : MDM_MDA_AggregateNavigatorRecordStatusProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the Purchase properties
 *
 *  \param[int]       index_val  - index_val
 *
 *  \param[out]       mdm_metatdata_property  - mdm_metatdata_property
 *
 *  \return           None
 *
 *****************************************************************************/
static void MDM_MDA_AggregateNavigatorRecordStatusProp(
                                    uint32_t    index_val,
                                    uint32_t *  nav_metatdata_property)
{
    MDM_DECLARE_FUNCTION("MDM_MDA_AggregateNavigatorRecordStatusProp");
    MDM_LOG_FN_ENTRY();

    nav_metatdata_property[index_val++] = (uint32_t)NAV_FILTER_REC_STATUS;
    nav_metatdata_property[index_val++] = (uint32_t)NAV_FILTER_CONTENT_STATUS;

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MDM_MDA_AggregateNavigatorContentInstanceDeliveryProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the Content Instance Delivery properties
 *
 *  \param[int]       index_val  - index_val
 *
 *  \param[out]       mdm_metatdata_property  - mdm_metatdata_property
 *
 *  \return           None
 *
 *****************************************************************************/
static void MDM_MDA_AggregateNavigatorContentInstanceDeliveryProp(
                                    uint32_t    index_val,
                                    uint32_t *  nav_metatdata_property)
{
    MDM_DECLARE_FUNCTION("MDM_MDA_AggregateNavigatorContentInstanceDeliveryProp");
    MDM_LOG_FN_ENTRY();

    nav_metatdata_property[index_val++] = (uint32_t)NAV_FILTER_RES;
    nav_metatdata_property[index_val++] = (uint32_t)NAV_FILTER_XTV_PHY_ASSET_ID;

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MDM_MDA_AggregateNavigatorRetrieveBaseContentProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the Navigator Retrieval Base content
 *                    properties
 *
 *  \param[out]       mdm_metatdata_property  -
 *                          MDM Base content metadata property
 *
 *  \return           None
 *
 *****************************************************************************/
static void MDM_MDA_AggregateNavigatorRetrieveBaseContentProp(
                                    NAVT_REQ_PROPERTY_TYPE *  nav_retrieve_prop)
{
    uint16_t         count = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_AggregateNavigatorRetrieveBaseContentProp");
    MDM_LOG_FN_ENTRY();

    nav_retrieve_prop[count++] = PARAM_TYPE_CHANNEL_ID;
    nav_retrieve_prop[count++] = PARAM_TYPE_SERIES_ID;
    nav_retrieve_prop[count++] = PARAM_TYPE_PROGRAM_ID;
    nav_retrieve_prop[count++] = PARAM_TYPE_RATING;
    nav_retrieve_prop[count++] = PARAM_TYPE_TITLE;
    nav_retrieve_prop[count++] = PARAM_TYPE_SCHD_START_TIME;
    nav_retrieve_prop[count++] = PARAM_TYPE_SCHD_DURATION;
    nav_retrieve_prop[count++] = PARAM_TYPE_FINAL_EXPIRY_DATE;
    nav_retrieve_prop[count++] = PARAM_TYPE_EPG_INFO_BITS;
    nav_retrieve_prop[count++] = PARAM_TYPE_SIGNUP_ID;

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}



/******************************************************************************
 *  Function Name : MDM_MDA_MRDVR_MapMDMMetadataPropToNavProp
 *****************************************************************************/
 /*!
 *  \brief            Mapping of MDM Metadata properties with Navigator Properties
 *
 *  \param[in]        num_of_metadata_prop    - number of metadata properties
 *  \param[in]        mdm_metatdata_property  - MDM metadata property
 *  \param[out]       nav_metadata_property  - Navigator metadata property
 *  \param[out]       num_of_metadata_properties  - Number of metadata properties
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_MRDVR_MapMDMMetadataPropToNavProp(
                                    uint32_t                num_of_metadata_prop,
                                    uint32_t *              metadata_property_list,
                                    NAV_PARAM_FILTER_TYPE * nav_metadata_property,
                                    uint32_t *              num_of_metadata_properties)
{
    MDM_INT_STATUS                  mdm_status      = MDM_INT_STATUS_OK;
    uint32_t                        metadata_count  = 0U;
    uint32_t                        property_count  = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_MRDVR_MapMDMMetadataPropToNavProp");
    MDM_LOG_FN_ENTRY();

    while(num_of_metadata_prop != 0)
    {

        if(metadata_count >= MDM_NAV_MAX_METADATA_PROPERTIES)
        {
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        switch(metadata_property_list[property_count])
        {
            case API_MDM_METADATA_BASE_CONTENT_DATA:
            {
                MDM_MDA_AggregateNavigatorBaseContentProp(
                                metadata_count,
                                (uint32_t *)nav_metadata_property);

                metadata_count += MDM_MRDVR_MAX_BASE_CONTENT_METADATA_PROPERTIES;
            }
            break;

            case API_MDM_METADATA_GENRE_LIST:
            {
                MDM_MDA_AggregateNavigatorGenreProp(
                                metadata_count,
                                (uint32_t *)nav_metadata_property);

                metadata_count += MDM_MRDVR_MAX_GENRE_METADATA_PROPERTIES;
            }
            break;

            case API_MDM_METADATA_DRM_FLAGS:
            {
                MDM_MDA_AggregateNavigatorContentDRMProp(
                                metadata_count,
                                (uint32_t *)nav_metadata_property);

                metadata_count += MDM_MRDVR_MAX_CONTENT_DRM_METADATA_PROPERTIES;
            }
            break;

            case API_MDM_METADATA_PURCHASE_INFO:
            {
                MDM_MDA_AggregateNavigatorPurchaseProp(
                                metadata_count,
                                (uint32_t *)nav_metadata_property);

                metadata_count += MDM_MRDVR_MAX_PURCHAGE_METADATA_PROPERTIES;
            }
            break;

            case API_MDM_METADATA_BOOKING_TYPE:
            {
                MDM_MDA_AggregateNavigatorBookingTypeProp(
                                metadata_count,
                                (uint32_t *)nav_metadata_property);

                metadata_count += MDM_MRDVR_MAX_BOOKING_TYPE_METADATA_PROPERTIES;
            }
            break;

            case API_MDM_METADATA_RECORD_STATUS:
            {
                MDM_MDA_AggregateNavigatorRecordStatusProp(
                                metadata_count,
                                (uint32_t *)nav_metadata_property);

                metadata_count += MDM_MRDVR_MAX_RECORD_STATUS_METADATA_PROPERTIES;
            }
            break;

            case API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY:
            {
                MDM_MDA_AggregateNavigatorContentInstanceDeliveryProp(
                                 metadata_count,
                                 (uint32_t *)nav_metadata_property);

                metadata_count += MDM_MRDVR_MAX_CONTENT_INSTANCE_DELIVERY_PROPERTIES;
            }
            break;

            case API_MDM_METADATA_SYNOPSIS:
            case API_MDM_METADATA_LONG_SYNOPSIS:
            case API_MDM_METADATA_OBJECT_ID:
            case API_MDM_METADATA_PDL_ASSET_ID:
            case API_MDM_METADATA_PDL_CATALOGUE_ID:
            case API_MDM_METADATA_PDL_GROUP_ID:
            case API_MDM_METADATA_PROGRAM_ID:
            case API_MDM_METADATA_CHANNEL_NUMBER:
            case API_MDM_METADATA_CHANNEL_NAME:
            case API_MDM_METADATA_RECORDED_START_DATE_TIME:
            case API_MDM_METADATA_BOOKING_TIME:
            case API_MDM_METADATA_RECORD_SIZE:
            case API_MDM_METADATA_RECORDED_DURATION:
            case API_MDM_METADATA_LAST_PLAYBACK_POSITION:
            case API_MDM_METADATA_RECORD_EXCEPTION_CODE:
            case API_MDM_METADATA_CONTENT_STATUS:
            case API_MDM_METADATA_REMINDER_STATUS:
            case API_MDM_METADATA_DISK_QUOTA_NAME:
            case API_MDM_METADATA_RESTRICTED_FLAG:
            case API_MDM_METADATA_PLAYING_FLAG:
            case API_MDM_METADATA_KEEP_FLAG:
            case API_MDM_METADATA_LOCKED_FLAG:
            case API_MDM_METADATA_VIEWED_FLAG:
            case API_MDM_METADATA_DOWNLOAD_STATUS:
            case API_MDM_METADATA_PLAYBACK_AVAILABLE_STATUS:
            case API_MDM_METADATA_DOWNLOAD_EXCEPTION_CODE:
            case API_MDM_METADATA_CONTENT_URI:
            case API_MDM_METADATA_DISK_ESTIMATED_SIZE:
            case API_MDM_METADATA_IS_FULLY_VIEWED:
            case API_MDM_METADATA_SIGNUP_CRID_INFO:
            case API_MDM_METADATA_OPPV_OPCODE:
            case API_MDM_METADATA_SERVICE_TYPE:
            case API_MDM_METADATA_PDL_CONTENT_TYPE:
            case API_MDM_METADATA_IS_HEP_PURCHASED:
            case API_MDM_METADATA_OFFER_ID:
            case API_MDM_METADATA_REPORTED_VIEWED:
            {
                nav_metadata_property[metadata_count] =
                    MDM_MDA_MapMDMPropToNavProp(
                        (API_MDM_METADATA_PROPERTIES)(metadata_property_list[property_count]));

                metadata_count++;
            }
            break;

            default:
            {
                MDM_LOG_ERROR(("Property not handled 0x%X", metadata_property_list));
            }
            break;
        }

        num_of_metadata_prop--;
        property_count++;
    }

    *num_of_metadata_properties = metadata_count;

    MDM_LOG_INFO1(("Number of metadata properties 0x%X", *num_of_metadata_properties));

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/*lint -save -e644*/
/******************************************************************************
 *  Function Name : MDM_MDA_MRDVR_GetNavRequestPropType
 *****************************************************************************/
 /*!
 *  \brief            Mapping the MDM properties with Navigators
 *
 *  \param[in]        mdm_metadata_prop = mdm_metadata_prop
 *
 *  \return           NAVT_REQ_PROPERTY_TYPE
 *
 *****************************************************************************/
static NAVT_REQ_PROPERTY_TYPE MDM_MDA_MRDVR_GetNavRequestPropType(
                                API_MDM_METADATA_PROPERTIES     mdm_metadata_prop)
{
    NAVT_REQ_PROPERTY_TYPE   nav_req_prop_type;

    switch(mdm_metadata_prop)
    {
        case API_MDM_METADATA_SYNOPSIS:
            nav_req_prop_type = PARAM_TYPE_DESCRIPTION;
        break;

        case API_MDM_METADATA_LONG_SYNOPSIS:
            nav_req_prop_type = PARAM_TYPE_LONG_DESCRIPTION;
        break;

        case API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY:
            nav_req_prop_type = PARAM_TYPE_RES;
        break;

        case API_MDM_METADATA_OBJECT_ID:
            nav_req_prop_type = PARAM_TYPE_OBJECT_ID;
        break;

        case API_MDM_METADATA_GENRE_LIST:
            nav_req_prop_type = PARAM_TYPE_GENRE;
        break;

        case API_MDM_METADATA_PDL_ASSET_ID:
            nav_req_prop_type = PARAM_TYPE_PDL_ASSET_ID;
        break;

        case API_MDM_METADATA_PDL_CATALOGUE_ID:
            nav_req_prop_type = PARAM_TYPE_PDL_CATALOG_ID;
        break;

        case API_MDM_METADATA_PDL_GROUP_ID:
            nav_req_prop_type = PARAM_TYPE_PDL_GROUP_ID;
        break;

        case API_MDM_METADATA_PROGRAM_ID:
            nav_req_prop_type = PARAM_TYPE_PROGRAM_ID;
        break;

        case API_MDM_METADATA_CHANNEL_NUMBER:
            nav_req_prop_type = PARAM_TYPE_CHANNEL_NR;
        break;

        case API_MDM_METADATA_CHANNEL_NAME:
            nav_req_prop_type = PARAM_TYPE_CHANNEL_NAME;
        break;

        case API_MDM_METADATA_RECORDED_START_DATE_TIME:
            nav_req_prop_type = PARAM_TYPE_RECORD_START_DATETIME;
        break;

        case API_MDM_METADATA_BOOKING_TIME:
            nav_req_prop_type = PARAM_TYPE_BOOKING_TIME;
        break;

        case API_MDM_METADATA_RECORD_SIZE:
            nav_req_prop_type = PARAM_TYPE_RES_SIZE;
        break;

        case API_MDM_METADATA_RECORDED_DURATION:
            nav_req_prop_type = PARAM_TYPE_RECORD_DURATION;
        break;

        case API_MDM_METADATA_LAST_PLAYBACK_POSITION:
            nav_req_prop_type = PARAM_TYPE_LAST_PLAYBACK_POS;
        break;

        case API_MDM_METADATA_RECORD_EXCEPTION_CODE:
            nav_req_prop_type = PARAM_TYPE_REC_EXCEPTION;
        break;

        case API_MDM_METADATA_CONTENT_STATUS:
            nav_req_prop_type = PARAM_TYPE_CONTENT_STATUS;
        break;

        case API_MDM_METADATA_REMINDER_STATUS:
            nav_req_prop_type = PARAM_TYPE_REMINDER_STATUS;
        break;

        case API_MDM_METADATA_DISK_QUOTA_NAME:
            nav_req_prop_type = PARAM_TYPE_BOOKING_DISK_QUOTA_NAME;
        break;

        case API_MDM_METADATA_RESTRICTED_FLAG:
            nav_req_prop_type = PARAM_TYPE_RESTRICTED;
        break;

        case API_MDM_METADATA_PLAYING_FLAG:
            nav_req_prop_type = PARAM_TYPE_IS_PLAYING;
        break;

        case API_MDM_METADATA_KEEP_FLAG:
            nav_req_prop_type = PARAM_TYPE_BOOKING_KEEP;
        break;

        case API_MDM_METADATA_LOCKED_FLAG:
            nav_req_prop_type = PARAM_TYPE_BOOKING_LOCK;
        break;

        case API_MDM_METADATA_VIEWED_FLAG:
            nav_req_prop_type = PARAM_TYPE_IS_VIEWED;
        break;

        case API_MDM_METADATA_DOWNLOAD_STATUS:
            nav_req_prop_type = PARAM_TYPE_PDL_DOWNLOAD_STATUS;
        break;

        case API_MDM_METADATA_PLAYBACK_AVAILABLE_STATUS:
            nav_req_prop_type = PARAM_TYPE_PDL_PLAYBACK_AVAILABLE;
        break;

        case API_MDM_METADATA_DOWNLOAD_EXCEPTION_CODE:
            nav_req_prop_type = PARAM_TYPE_OPCODEDOWNLOAD_EXCEPTION_CODE;
        break;

        case API_MDM_METADATA_CONTENT_URI:
            nav_req_prop_type = PARAM_TYPE_CONTENT_URI;
        break;

        case API_MDM_METADATA_DISK_ESTIMATED_SIZE:
            nav_req_prop_type = PARAM_TYPE_DISK_ESTIMATED_SIZE;
        break;

        case API_MDM_METADATA_IS_FULLY_VIEWED:
            nav_req_prop_type = PARAM_TYPE_IS_FULLY_VIEWED;
        break;

        case API_MDM_METADATA_SIGNUP_CRID_INFO:
            nav_req_prop_type = PARAM_TYPE_SIGNUP_CRID_INFO;
        break;

        case API_MDM_METADATA_OPPV_OPCODE:
            nav_req_prop_type = PARAM_TYPE_OPPV_OPCODE;
        break;

        case API_MDM_METADATA_SERVICE_TYPE:
            nav_req_prop_type = PARAM_TYPE_SERVICE_TYPE;
        break;

        case API_MDM_METADATA_PDL_CONTENT_TYPE:
            nav_req_prop_type = PARAM_TYPE_PDL_CONTENT_TYPE;
        break;

        case API_MDM_METADATA_IS_HEP_PURCHASED:
            nav_req_prop_type = PARAM_TYPE_HEP_PURCHASED;
        break;

        case API_MDM_METADATA_OFFER_ID:
            nav_req_prop_type = PARAM_TYPE_OFFER_ID;
        break;

        case API_MDM_METADATA_REPORTED_VIEWED:
            nav_req_prop_type = PARAM_TYPE_REPORTED_VIEWED;
        break;

        default:
            nav_req_prop_type = PARAM_TYPE_UNDEFINED;
        break;
    }

   return nav_req_prop_type;
}
/*lint -restore*/


/******************************************************************************
 *  Function Name : MDM_MDA_MRDVR_GetNavReqPropDataType
 *****************************************************************************/
 /*!
 *  \brief            This function get the Navigator Request Property Data Type
 *
 *  \param[in]        mdm_metadata_prop - mdm_metadata_prop
 *
 *  \return           NAVT_REQ_PROPERTY_DATA_TYPE
 *
 *****************************************************************************/
static NAVT_REQ_PROPERTY_DATA_TYPE MDM_MDA_MRDVR_GetNavReqPropDataType(
                                    API_MDM_METADATA_PROPERTIES     mdm_metadata_prop)
{
    NAVT_REQ_PROPERTY_DATA_TYPE   nav_req_prop_data_type = DATATYPE_NONE;

    switch(mdm_metadata_prop)
    {
        /* ULONG Data Type */
        case API_MDM_METADATA_CHANNEL_NUMBER:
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
        case API_MDM_METADATA_OFFER_ID:

            nav_req_prop_data_type = DATATYPE_ULONG;
        break;

        /* BOOL Data Type */
        case API_MDM_METADATA_RESTRICTED_FLAG:
        case API_MDM_METADATA_PLAYING_FLAG:
        case API_MDM_METADATA_KEEP_FLAG:
        case API_MDM_METADATA_LOCKED_FLAG:
        case API_MDM_METADATA_VIEWED_FLAG:
        case API_MDM_METADATA_PLAYBACK_AVAILABLE_STATUS:
        case API_MDM_METADATA_IS_FULLY_VIEWED:
        case API_MDM_METADATA_IS_HEP_PURCHASED:

            nav_req_prop_data_type = DATATYPE_BOOL;
        break;

        /* SYSTEM STRING Data Type */
        case API_MDM_METADATA_SYNOPSIS:
        case API_MDM_METADATA_LONG_SYNOPSIS:
        case API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY:
        case API_MDM_METADATA_OBJECT_ID:
        case API_MDM_METADATA_CHANNEL_NAME:
        case API_MDM_METADATA_DISK_QUOTA_NAME:
        case API_MDM_METADATA_CONTENT_URI:
        case API_MDM_METADATA_SIGNUP_CRID_INFO:
        case API_MDM_METADATA_OPPV_OPCODE:
        case API_MDM_METADATA_REPORTED_VIEWED:

            nav_req_prop_data_type = DATATYPE_SYSTEM_STRING;
        break;

        /* SERVICE SYSTEM LOCATOR Data Type */
        case API_MDM_METADATA_PDL_ASSET_ID:
        case API_MDM_METADATA_PDL_CATALOGUE_ID:
        case API_MDM_METADATA_PDL_GROUP_ID:

            nav_req_prop_data_type = DATATYPE_SYSTEM_LOCATOR_SERVICE;
        break;

        /* PROGRAMME SYSTEM LOCATOR Data Type */
        case API_MDM_METADATA_PROGRAM_ID:

            nav_req_prop_data_type = DATATYPE_SYSTEM_LOCATOR_PROGRAMME;
        break;

        /* SYSTEM TIME DATE Data Type */
        case API_MDM_METADATA_RECORDED_START_DATE_TIME:
        case API_MDM_METADATA_BOOKING_TIME:

            nav_req_prop_data_type = DATATYPE_SYSTEM_TIMEDATE;
        break;

        /* DURATION Data Type */
        case API_MDM_METADATA_RECORDED_DURATION:

            nav_req_prop_data_type = DATATYPE_DURATION_TO_ULONG;
        break;

        default:
        break;
    }

   return nav_req_prop_data_type;
}



/******************************************************************************
 *  Function Name : MDM_MDA_MRDVR_CreatePerformParamBag
 *****************************************************************************/
 /*!
 *  \brief          This function Create the ParamBag & fill the required data
 *                  for performing with the Navigator.
 *
 *  \param[in]      mrdvr_req_info      -  mrdvr_req_info
 *  \param[in]      udn_string          -  udn_string
 *  \param[out]     browsing_params     -  browsing_params
 *  \param[out]     param_bag           -  param_bag value
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_MRDVR_CreatePerformParamBag(
                            MRDVR_REQUEST_INFO *        mrdvr_req_info,
                            uint8_t *                   udn_string,
                            PARAMBAG_PARAMETER_BAG *    param_bag)
{
    MDM_INT_STATUS              mdm_status      = MDM_INT_STATUS_OK;
    PARAMBAG_API_STATUS         parambag_status = PARAMBAG_STATUS_NOT_OK;
    NAV_USHORT                  nav_index       = 0;
    NAV_PARAM_SORT_CRITERIA     sort_criteria;
    PARAMBAG_BAG_PARAMETER      browsing_params[MDM_MRDVR_MAX_BROWSE_PARAM] = {{0}};

    MDM_DECLARE_FUNCTION("MDM_MDA_MRDVR_CreatePerformParamBag");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* API to create a parameter bag */
        parambag_status =  PARAMBAG_API_Create(param_bag);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            MDM_LOG_FATAL(("PARAMBAG_API_Create Failed, parambag_status:[%u]",
                parambag_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* Store the Param Bag into Request info Structure */
        mrdvr_req_info->param_bag_handle = *param_bag;

        /* Update Language */
        browsing_params[nav_index].type                        = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
        browsing_params[nav_index].data_type                   = PARAMBAG_PARAM_DATATYPE_STRING;
        browsing_params[nav_index].data.string_data.string     = (PARAMBAG_UBYTE *)mrdvr_req_info->language;
        browsing_params[nav_index].data.string_data.string_len = sizeof(mrdvr_req_info->language);
        nav_index++;

        /* Update Device Type */
        browsing_params[nav_index].type                        = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_NAVIGATOR_TYPE_OF_DEVICE;
        browsing_params[nav_index].data_type                   = PARAMBAG_PARAM_DATATYPE_INT;
        browsing_params[nav_index].data.int_value              = (PARAMBAG_ULONG)DLNA_DMP;
        nav_index++;

        /* Update UDN String */
        browsing_params[nav_index].type                        = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_DEVICE_ID;
        browsing_params[nav_index].data_type                   = PARAMBAG_PARAM_DATATYPE_STRING;
        browsing_params[nav_index].data.string_data.string     = (PARAMBAG_UBYTE *) udn_string;
        browsing_params[nav_index].data.string_data.string_len = (uint32_t)(strlen((const char *)udn_string) + 1);
        nav_index++;

        /* Update Sort Criteria */
        sort_criteria.sort_order           = NAV_SORT_ASCENDING;
        sort_criteria.type_of_sort         = NAV_SORT_NONE;

        browsing_params[nav_index].type                         = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_BROWSE_SEARCH_SORT_CRITERIA;
        browsing_params[nav_index].data_type                    = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        browsing_params[nav_index].data.aggr_data.data          = (void *) &sort_criteria;
        browsing_params[nav_index].data.aggr_data.data_len      = sizeof(NAV_PARAM_SORT_CRITERIA);
        nav_index++;

        parambag_status = PARAMBAG_API_SetParameter(
                                        *param_bag,
                                        browsing_params,
                                        nav_index /* No. of Browse Params */);
        if(PARAMBAG_STATUS_OK != parambag_status)
        {
            MDM_LOG_FATAL(("PARAMBAG_API_SetParameter Failed, parambag_status:[%u]",
                parambag_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_PerformRequestToMRDVR
 *****************************************************************************/
 /*!
 *  \brief            This function is used to data acquisition for the data set
 *                    created and configured to the server
 *
 *  \param[in]        cm_session_handle  - CM session handle
 *
 *  \param[in]        cm_callback_ptr - CM callback that needs to be invoked
 *                                      once Navigator gives the ResponseCallback.
 *
 *  \param[in]        client_src_data - Contains the Pointer to the request_info
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_PerformRequestToMRDVR(
                    uint32_t                     cm_session_handle,
                    MDM_CM_METADATA_CALLBACK     cm_callback_ptr,
                    void*                        client_src_data)
{
    NAV_API_STATUS              navigator_status        = NAV_STATUS_NOT_OK;
    MDM_INT_STATUS              mdm_status              = MDM_INT_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST          browse_request;
    API_MDM_METADATA_PROPERTIES mdm_prop_list[MDM_NAV_MAX_METADATA_PROPERTIES] = {API_MDM_METADATA_PROPERTIES_START};
    NAV_PARAM_FILTER_TYPE *     nav_prop_list_ptr       = NULL;
    PARAMBAG_PARAMETER_BAG      param_bag               = PARAMBAG_INVALID_HANDLE;
    uint8_t *                   udn_string = NULL;
    uint8_t *                   object_id = NULL;
    MDM_RMD_REQUEST_INFO*       request_info = NULL;
    MDM_MRDVR_CALLBACK_USERTAG *callback_usertag = NULL;
    NAV_USER_COOKIE             nav_usr_tag = 0U;
    uint32_t                    num_of_metadata_properties = 0U;
    uint32_t                    property_index = 0U, arr_index = 0U;
    uint32_t                    metadata_cnt = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_PerformRequestToMRDVR");
    MDM_LOG_FN_ENTRY();

    do
    {
        request_info = (MDM_RMD_REQUEST_INFO *)client_src_data;

        if(NAV_INVALID_HANDLE == f_browse_session_handle)
        {
            mdm_status = MDM_MDA_InitializeMRDVR();
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to Initialize MRDVR"));
                mdm_status = MDM_INT_STATUS_NOT_OK;
                break;
            }
        }

        /* create Metadata list */
        for(arr_index = 0; arr_index < MDM_MAX_METADATA_ARRAY_INDEX; arr_index++)
        {
            property_index = 0U;
            if(arr_index < MDM_MRDVR_ARRAY_INDEX_OFFSET)
            {
                while(property_index != MDM_BITS_IN_UINT)
                {
                    if(((request_info->metadata_set_info->metadata_property_list[arr_index]) &
                        (1 << property_index)))
                    {
                        mdm_prop_list[metadata_cnt] =
                                    (API_MDM_METADATA_PROPERTIES)((arr_index * MDM_BITS_IN_UINT) + property_index);
                        metadata_cnt++;
                    }
                    property_index++;
                }
            }
            else
            {
                while(property_index != MDM_BITS_IN_UINT)
                {
                    if(((request_info->metadata_set_info->metadata_property_list[arr_index]) &
                        (1 << property_index)))
                    {
                        mdm_prop_list[metadata_cnt] =
                            (API_MDM_METADATA_PROPERTIES)((((arr_index - MDM_MRDVR_ARRAY_INDEX_OFFSET) * MDM_BITS_IN_UINT) +
                            property_index) + MDM_MRDVR_OFFSET);

                        metadata_cnt++;
                    }
                    property_index++;
                }
            }
        }

        /* Allocate a memory for Nav property_filters */
        mdm_status = MDM_CTRL_AllocateMemory(
                        MDM_NAV_MAX_METADATA_PROPERTIES,
                        (void **)&nav_prop_list_ptr);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to allocate Memory for nav_prop_list_ptr"));
            break;
        }

        /* Need to retrive the UDN String & the Object ID string */
        mdm_status = MDM_MDA_MRDVR_ParseContentIdentifier(
                                   request_info->req_info.mrdvr_req_info->content_identifier,
                                   &udn_string,
                                   &object_id);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("Failed to retrive the UDN String & the Object ID string"));
            break;
        }

        MDM_LOG_INFO1(("udn_string:[%s], object_id:[%s]", udn_string, object_id));

        /* Map MDM MetaDta Properties with Navigator Properties */
        mdm_status = MDM_MDA_MRDVR_MapMDMMetadataPropToNavProp(
                                           request_info->metadata_set_info->num_of_metadata_properties,
                                           (uint32_t *)mdm_prop_list,
                                           nav_prop_list_ptr,
                                           &num_of_metadata_properties);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("Failed to Map MDM Proper To Navigator Properies"));
            break;
        }

        /* Create Parambag & Fill the Data */
        mdm_status = MDM_MDA_MRDVR_CreatePerformParamBag(
                                   request_info->req_info.mrdvr_req_info,
                                   udn_string,
                                   &param_bag);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("Failed to retrive the UDN String & the Object ID string"));
            break;
        }

        /* Fill Navigator Request Filter struct */
        browse_request.object_id                        = object_id;
        browse_request.starting_index                   = 0;
        browse_request.requested_count                  = 1;
        browse_request.browse_flag                      = NAV_BROWSE_METADATA;

        /* Fill Navigator browse_filter struct */
        browse_request.browse_filter.number_of_filters  = 0;
        browse_request.browse_filter.filter             = NULL;

        /* Fill Navigator Request Filter struct */
        browse_request.property_filters.filter_type     = nav_prop_list_ptr;
        browse_request.property_filters.no_of_values    = (uint8_t)num_of_metadata_properties;
        browse_request.property_filters.param_bag       = PARAMBAG_INVALID_HANDLE;

        browse_request.application_mem.allocated_memory = NULL;
        browse_request.application_mem.allocate_size    = 0;

        browse_request.param_bag                        = PARAMBAG_INVALID_HANDLE;

        /* Allocate a memory for Nav property_filters */
        mdm_status = MDM_CTRL_AllocateMemory(
                        sizeof(MDM_MRDVR_CALLBACK_USERTAG),
                        (void **)&callback_usertag);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to allocate Memory for callback_usertag"));
            break;
        }

        /* Fill MRDVR Callback usertag */
        callback_usertag->request_info          = request_info;
        callback_usertag->mdm_req_handle        = request_info->mdm_rmd_request_handle;
        callback_usertag->cm_callback_ptr       = cm_callback_ptr;
        callback_usertag->cm_session_handle     = cm_session_handle;

        /* Pass mdm_rmd_request_handle as a User Context */
        nav_usr_tag = (NAV_USER_COOKIE)callback_usertag;

        request_info->req_info.mrdvr_req_info->nav_usr_tag = nav_usr_tag;

        /* Call Navigator Browse API function */
        navigator_status = NAVIGATOR_API_Browse(
                                f_browse_session_handle,
                                param_bag,
                                &browse_request,
                                nav_usr_tag /* User Context */);
        if((NAV_STATUS_ASYNC != navigator_status) &&
           (NAV_STATUS_OK != navigator_status))
        {
            MDM_LOG_FATAL(("NAVIGATOR_API_Browse Failed, navigator_status:[%u]",
                navigator_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* Everything is OK */
        mdm_status = MDM_INT_STATUS_OK;

    } while(false);

    /* Destroy the Param Bag in Failure Case*/
    if((MDM_INT_STATUS_OK != mdm_status) &&
      (PARAMBAG_INVALID_HANDLE != param_bag))
    {
        (void)PARAMBAG_API_ParameterBagDestroy(param_bag);
        request_info->req_info.mrdvr_req_info->param_bag_handle = PARAMBAG_INVALID_HANDLE;
    }

    /* Free the memory allocated for Nav Proper List */
    if(NULL != nav_prop_list_ptr)
    {
        (void)MDM_CTRL_FreeMemory(nav_prop_list_ptr);
        nav_prop_list_ptr = NULL;
    }

    /* Free the memory allocated for udn_string */
    if(NULL != udn_string)
    {
        (void)MDM_CTRL_FreeMemory(udn_string);
        udn_string = NULL;
    }

    /* Free the memory allocated for object_id */
    if(NULL != object_id)
    {
        (void)MDM_CTRL_FreeMemory(object_id);
        object_id = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_GetNumberOfPropertyObjectsFromMRDVR
 *****************************************************************************/
 /*!
 *  \brief            Based on the response handle from the response callback,
 *                    the appropriate number of object count of the required property.
 *                    can be retrieved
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
MDM_INT_STATUS MDM_MDA_GetNumberOfPropertyObjectsFromMRDVR(
                        void *                 object_in_params,
                        uint32_t *             p_num_objects)
{
    MDM_INT_STATUS                      mdm_status = MDM_INT_STATUS_OK;
    NAVT_STATUS                         navigator_status = NAVT_STATUS_NOT_OK;
    UBYTE                               indx  = 0;
    NAVT_REQ_PROPERTY_TYPE              nav_prop_type;
    MDM_MDA_METADATA_OBJECT_INFO *    mdm_mrdvr_obj_info = NULL;

    MDM_DECLARE_FUNCTION("MDM_MDA_GetNumberOfPropertyObjectsFromMRDVR");
    MDM_LOG_FN_ENTRY();

    mdm_mrdvr_obj_info = (MDM_MDA_METADATA_OBJECT_INFO *)object_in_params;

    do
    {
        /*
         * For few properties, MDM should returns the the count as 1 */
        if((mdm_mrdvr_obj_info->metadata_prop_type  == API_MDM_METADATA_BASE_CONTENT_DATA) ||
           (mdm_mrdvr_obj_info->metadata_prop_type  == API_MDM_METADATA_DRM_FLAGS) ||
           (mdm_mrdvr_obj_info->metadata_prop_type  == API_MDM_METADATA_PURCHASE_INFO) ||
           (mdm_mrdvr_obj_info->metadata_prop_type  == API_MDM_METADATA_BOOKING_TYPE) ||
           (mdm_mrdvr_obj_info->metadata_prop_type  == API_MDM_METADATA_RECORD_STATUS))
        {
            *p_num_objects = 1;
            break;
        }

        /* Get Navigator Request Property Type for given MDM Property */
        nav_prop_type =
           MDM_MDA_MRDVR_GetNavRequestPropType(
                               mdm_mrdvr_obj_info->metadata_prop_type);

        navigator_status = NAVTOOLS_API_GetProperty_count(
                                           (NAVT_ULONG)mdm_mrdvr_obj_info->object_handle,
                                           (NAVT_ULONG)indx/* Always 0 */,
                                           nav_prop_type,
                                           (NAVT_ULONG *)p_num_objects);
        if(NAVT_STATUS_OK != navigator_status)
        {
            MDM_LOG_FATAL(("NAVIGATOR_API_Browse Failed, navigator_status:[%u]",
               navigator_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /*
         * For API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY property,
         * always provide the count as a 1
         */
        if((mdm_mrdvr_obj_info->metadata_prop_type == API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY) &&
           (*p_num_objects >= 1))
        {
            *p_num_objects = 1;
        }
    } while(false);

   MDM_LOG_FN_EXIT(mdm_status);
   return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_GetDataSetSubHandlesFromMRDVR
 *****************************************************************************/
 /*!
 *  \brief            Based on the response handle from the response callback,
 *                    the appropriate number of MetaData Subhandles
 *                    of the required property can be retrieved.
 *
 *                    For MRDVR always No. of Object count should be ONE. So, need
 *                    to pass same parent_handle(Resonse handle) as a
 *                    p_metadata_sub_handle & p_num_handle_requested as a ONE.
 *
 *                    If Application gives p_num_handle_requested more than ONE,
 *                    still p_num_handle_requested return count will be ONE.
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
MDM_INT_STATUS MDM_MDA_GetDataSetSubHandlesFromMRDVR(
                    void*                       obj_handle_in_params,
                    uint32_t                    *p_num_handle_requested,
                    API_MDM_Object_Handle       *p_metadata_sub_handle)
{
    MDM_INT_STATUS                          mdm_status      = MDM_INT_STATUS_OK;
    MDM_MDA_METADATA_OBJECT_HANDLE_INFO *   object_handle_info = NULL;;
    uint32_t                                num_handle_req  = 0;
    uint32_t                                loop_index      = 0;

    MDM_DECLARE_FUNCTION("MDM_MDA_GetDataSetSubHandlesFromMRDVR");
    MDM_LOG_FN_ENTRY();

    object_handle_info = (MDM_MDA_METADATA_OBJECT_HANDLE_INFO *)obj_handle_in_params;

    MDM_LOG_PARAMS(("parent_handle: 0x%X num_handle_requested: 0x%X "
                    "start_index: 0x%X",
                    object_handle_info->object_handle,
                    *p_num_handle_requested,
                    object_handle_info->start_index));

    /* Copy p_num_handle_requested to the Local variable */
    num_handle_req = *p_num_handle_requested;

    /*
     * Pass the same parent_handle(Response Handle) back to the Application
     * on the first array index
     */
    p_metadata_sub_handle[0] = object_handle_info->object_handle;

    /* Return p_num_handle_requested count as a ONE */
    *p_num_handle_requested = 1;

    /* Fill Other index of Sub Handle with API_MDM_INVALID_HANDLE */
    for(loop_index = 1;
        loop_index < num_handle_req;
        loop_index++)
    {
        p_metadata_sub_handle[loop_index] = API_MDM_INVALID_HANDLE;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_RetrieveMetadataFromMRDVR
 *****************************************************************************/
 /*!
 *  \brief            The data corresponding to the object handle can be retrieved
 *                    for the num_elements specified from the start index.
 *                    can be retrieved
 *
 *  \param[in]        client_src_handle   - Pointer to MDM_RMD_REQUEST_INFO
 *
 *  \param[in]        num_of_assets       - Number of assets for which the data
 *                                          should be retrieved
 *  \param[in]       retrieval_in_params  - Pointer to the
 *                                              MDM_MDA_IN_METADATA_RETRIEVAL
 *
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
MDM_INT_STATUS MDM_MDA_RetrieveMetadataFromMRDVR(
                                uintptr_t    client_src_handle,
                                uint32_t*   num_of_assets,
                                void*       retrieval_in_params,
                                void*       retrieval_out_params)
#else
MDM_INT_STATUS MDM_MDA_RetrieveMetadataFromMRDVR(
                                uint32_t    client_src_handle,
                                uint32_t*   num_of_assets,
                                void*       retrieval_in_params,
                                void*       retrieval_out_params)
#endif /* ENABLE_LP64_SUPPORT */
{
    MDM_INT_STATUS                      mdm_status = MDM_INT_STATUS_OK;
    NAVT_REQ_PROPERTY_TYPE              nav_prop_type;
    NAVT_REQ_PROPERTY_DATA_TYPE         nav_req_prop_data_type;
    MDM_MDA_IN_METADATA_RETRIEVAL *     metadata_in_params = NULL;
    MDM_MDA_OUT_METADATA_RETRIEVAL *    metadata_out_params = NULL;
    MDM_RMD_REQUEST_INFO *              rmd_request_info = NULL;
    API_MDM_Object_Handle               object_handle;

    MDM_DECLARE_FUNCTION("MDM_MDA_RetrieveMetadataFromMRDVR");
    MDM_LOG_FN_ENTRY();

    /* To remove PCLINT warning */
    num_of_assets = num_of_assets;

    metadata_in_params  = (MDM_MDA_IN_METADATA_RETRIEVAL *)retrieval_in_params;
    metadata_out_params = (MDM_MDA_OUT_METADATA_RETRIEVAL *)retrieval_out_params;
    rmd_request_info    = (MDM_RMD_REQUEST_INFO *)client_src_handle;
    object_handle       = *metadata_in_params->p_object_handle;

    switch(metadata_out_params->p_data->metadata_property_type)
    {
        case API_MDM_METADATA_BASE_CONTENT_DATA:
        {
            mdm_status = MDM_MDA_MRDVR_GetBaseContentData(
                                           object_handle,
                                            rmd_request_info->req_info.mrdvr_req_info,
                                            metadata_out_params->p_data);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("Failed to Get MRDVR Base Content"));
            }
        }
        break;

        case API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY:
        {
            mdm_status = MDM_MDA_MRDVR_GetNavContentDelieveryProperty(
                                           object_handle,
                                            metadata_in_params->start_index,
                                            metadata_out_params->num_of_assets,
                                            metadata_out_params->p_data);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Get Nav Content Deleivery Property Failed, "
                    "mdm_status:[%u]", mdm_status));
            }
        }
        break;

        case API_MDM_METADATA_GENRE_LIST:
        {
            mdm_status = MDM_MDA_MRDVR_GetNavGenreList(
                                           object_handle,
                                            metadata_in_params->start_index,
                                            metadata_out_params->num_of_assets,
                                            metadata_out_params->p_data);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Get Nav Genre List Failed, "
                    "mdm_status:[%u]", mdm_status));
            }
        }
        break;

        case API_MDM_METADATA_DRM_FLAGS:
        {
            mdm_status = MDM_MDA_MRDVR_GetNavContentDRMFlags(
                                           object_handle,
                                            metadata_in_params->start_index,
                                            metadata_out_params->num_of_assets,
                                            metadata_out_params->p_data);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Get Nav Content DRM Flags Failed, "
                    "mdm_status:[%u]", mdm_status));
            }
        }
        break;

        case API_MDM_METADATA_PURCHASE_INFO:
        {
            mdm_status = MDM_MDA_MRDVR_GetNavPurchaseInfo(
                                           object_handle,
                                            metadata_in_params->start_index,
                                            metadata_out_params->num_of_assets,
                                            metadata_out_params->p_data);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Get Nav Genre List Failed, "
                    "mdm_status:[%u]", mdm_status));
            }
        }
        break;

        case API_MDM_METADATA_BOOKING_TYPE:
        {
            mdm_status = MDM_MDA_MRDVR_GetNavBookingType(
                                           object_handle,
                                            metadata_in_params->start_index,
                                            metadata_out_params->num_of_assets,
                                            metadata_out_params->p_data);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Get Nav Genre List Failed, "
                    "mdm_status:[%u]", mdm_status));
            }
        }
        break;

        case API_MDM_METADATA_RECORD_STATUS:
        {
            mdm_status = MDM_MDA_MRDVR_GetNavRecordStatus(
                                           object_handle,
                                            metadata_in_params->start_index,
                                            metadata_out_params->num_of_assets,
                                            metadata_out_params->p_data);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Get Nav Genre List Failed, "
                    "mdm_status:[%u]", mdm_status));
            }
        }
        break;

        case API_MDM_METADATA_SYNOPSIS:
        case API_MDM_METADATA_LONG_SYNOPSIS:
        case API_MDM_METADATA_OBJECT_ID:
        case API_MDM_METADATA_PDL_ASSET_ID:
        case API_MDM_METADATA_PDL_CATALOGUE_ID:
        case API_MDM_METADATA_PDL_GROUP_ID:
        case API_MDM_METADATA_PROGRAM_ID:
        case API_MDM_METADATA_CHANNEL_NUMBER:
        case API_MDM_METADATA_CHANNEL_NAME:
        case API_MDM_METADATA_RECORDED_START_DATE_TIME:
        case API_MDM_METADATA_BOOKING_TIME:
        case API_MDM_METADATA_RECORD_SIZE:
        case API_MDM_METADATA_RECORDED_DURATION:
        case API_MDM_METADATA_LAST_PLAYBACK_POSITION:
        case API_MDM_METADATA_RECORD_EXCEPTION_CODE:
        case API_MDM_METADATA_CONTENT_STATUS:
        case API_MDM_METADATA_REMINDER_STATUS:
        case API_MDM_METADATA_DISK_QUOTA_NAME:
        case API_MDM_METADATA_RESTRICTED_FLAG:
        case API_MDM_METADATA_PLAYING_FLAG:
        case API_MDM_METADATA_KEEP_FLAG:
        case API_MDM_METADATA_LOCKED_FLAG:
        case API_MDM_METADATA_VIEWED_FLAG:
        case API_MDM_METADATA_DOWNLOAD_STATUS:
        case API_MDM_METADATA_PLAYBACK_AVAILABLE_STATUS:
        case API_MDM_METADATA_DOWNLOAD_EXCEPTION_CODE:
        case API_MDM_METADATA_CONTENT_URI:
        case API_MDM_METADATA_DISK_ESTIMATED_SIZE:
        case API_MDM_METADATA_IS_FULLY_VIEWED:
        case API_MDM_METADATA_SIGNUP_CRID_INFO:
        case API_MDM_METADATA_OPPV_OPCODE:
        case API_MDM_METADATA_SERVICE_TYPE:
        case API_MDM_METADATA_PDL_CONTENT_TYPE:
        case API_MDM_METADATA_IS_HEP_PURCHASED:
        case API_MDM_METADATA_OFFER_ID:
        case API_MDM_METADATA_REPORTED_VIEWED:
        {
            /*
             * Get Navigator Request Property Type for
             * given MDM Property
             */
            nav_prop_type =
                MDM_MDA_MRDVR_GetNavRequestPropType(
                        metadata_out_params->p_data->metadata_property_type);

            /*
             * Get Navigator Request Property Data Type for
             * given MDM Property
             */
            nav_req_prop_data_type =
                MDM_MDA_MRDVR_GetNavReqPropDataType(
                        metadata_out_params->p_data->metadata_property_type);

            /* Request Navigator property */
            mdm_status = MDM_MDA_MRDVR_GetNavMetaData(
                                           object_handle,
                                            metadata_in_params->start_index,
                                            metadata_out_params->num_of_assets,
                                            metadata_out_params->p_data,
                                            nav_prop_type,
                                            nav_req_prop_data_type);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("Failed to Get MRDVR Base Content"));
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
 *  Function Name : MDM_MDA_MRDVR_GetBaseContentData
 *****************************************************************************/
 /*!
 *  \brief          This functions retrieve Base content properties from the
 *                  navigator.
 *                  If at least one Property acquired, returns status as
 *                  a MDM_INT_STATUS_OK also, given object handle to Client
 *                  else give API_MDM_INVALID_HANDLE.
 *
 *  \param[in]       p_object_handle   -  object handle/Actual MRDVR
 *                                          Response Handle
 *  \param[out]      p_data            -  base content data corresponding to the
 *                                              object handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_MRDVR_GetBaseContentData(
                              API_MDM_Object_Handle     p_object_handle,
                              MRDVR_REQUEST_INFO *      mrdvr_req_info,
                              API_MDM_DATA              *p_data)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    NAVT_STATUS                 navigator_status = NAVT_STATUS_NOT_OK;
    NAVT_REQ_PROPERTY_TYPE      nav_retrieve_base_prop[MDM_MRDVR_MAX_REQ_BASE_METADATA_PROPERTIES];
    NAVT_REQUESTED_DATA_TYPES   nav_data;
    uint32_t                    obj_start_index = 0U, num_of_elements = 1U;
    uint32_t                    temp_event_id;
    uint16_t                    base_content_count = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_MRDVR_GetBaseContentData");
    MDM_LOG_FN_ENTRY();

    MDM_MDA_AggregateNavigatorRetrieveBaseContentProp(nav_retrieve_base_prop);

    MDM_LOG_PARAMS(("Object Handle 0x%X", p_object_handle));

    for(base_content_count = 0;
        base_content_count < MDM_MRDVR_MAX_REQ_BASE_METADATA_PROPERTIES;
        base_content_count++)
    {
        MDM_LOG_INFO1(("base_content_count %u", base_content_count));

        switch(nav_retrieve_base_prop[base_content_count])
        {
            case PARAM_TYPE_CHANNEL_ID:
            {
                navigator_status = NAVTOOLS_API_GetParameter_AtIndex(
                                                p_object_handle,
                                                obj_start_index/* always 0 */,
                                                num_of_elements,
                                                nav_retrieve_base_prop[base_content_count],
                                                DATATYPE_SYSTEM_LOCATOR_SERVICE,
                                                (NAVT_REQUESTED_DATA_TYPES *)&nav_data);
                if(NAVT_STATUS_OK != navigator_status)
                {
                    MDM_LOG_WARN(("NAVTOOLS_API_GetParameter_AtIndex Failed for CHANNEL_ID, "
                        "navigator_status:[%u]",
                        navigator_status));
                }
                else
                {
                    /* Create the System Locator for Channel ID */
                    mdm_status = MDM_MDA_CreateContentIdentifierForChannel(
                                        CU_CONTENT_SOURCE_LOCAL,
                                        nav_data.sys_locator,
                                        p_data->request_data_ptr.p_base_content_data->channel_identifier);
                    if(MDM_INT_STATUS_NOT_OK == mdm_status)
                    {
                        navigator_status = NAVT_STATUS_NOT_OK;
                    }
                }
            }
            break;

            case PARAM_TYPE_SERIES_ID:
            {
                navigator_status = NAVTOOLS_API_GetParameter_AtIndex(
                                                p_object_handle,
                                                obj_start_index/* always 0 */,
                                                num_of_elements,
                                                nav_retrieve_base_prop[base_content_count],
                                                DATATYPE_ULONG,
                                                (NAVT_REQUESTED_DATA_TYPES *)&nav_data);
                if(NAVT_STATUS_OK != navigator_status)
                {
                    MDM_LOG_WARN(("NAVTOOLS_API_GetParameter_AtIndex Failed for SERIES_ID, "
                        "navigator_status:[%u]",
                        navigator_status));
                }
                else
                {
                    /* Fill the property Value by the Navigator */
                    p_data->request_data_ptr.p_base_content_data->series_id =
                                                        nav_data.ulong_value;
                }
            }
            break;

            case PARAM_TYPE_SIGNUP_ID:
            {
                navigator_status = NAVTOOLS_API_GetParameter_AtIndex(
                                                p_object_handle,
                                                obj_start_index/* always 0 */,
                                                num_of_elements,
                                                nav_retrieve_base_prop[base_content_count],
                                                DATATYPE_ULONG,
                                                (NAVT_REQUESTED_DATA_TYPES *)&nav_data);
                if(NAVT_STATUS_OK != navigator_status)
                {
                    MDM_LOG_WARN(("NAVTOOLS_API_GetParameter_AtIndex Failed for SIGNUP_ID, "
                        "navigator_status:[%u]",
                        navigator_status));
                }
                else
                {
                    /* Fill the property Value by the Navigator */
                    p_data->request_data_ptr.p_base_content_data->signup_id=
                                                        nav_data.ulong_value;
                }
            }
            break;

            /* Request Program ID to Navigator & parse the Event ID from it */
            case PARAM_TYPE_PROGRAM_ID:
            {
                navigator_status = NAVTOOLS_API_GetParameter_AtIndex(
                                                p_object_handle,
                                                obj_start_index/* always 0 */,
                                                num_of_elements,
                                                nav_retrieve_base_prop[base_content_count],
                                                DATATYPE_SYSTEM_LOCATOR_PROGRAMME,
                                                (NAVT_REQUESTED_DATA_TYPES *)&nav_data);
                if(NAVT_STATUS_OK != navigator_status)
                {
                    MDM_LOG_WARN(("NAVTOOLS_API_GetParameter_AtIndex Failed for PROGRAM_ID, "
                        "navigator_status:[%u]",
                        navigator_status));
                }
                else if(SYSTEMLOCATOR_STATUS_OK !=
                            SYSTEMLOCATOR_GetIntegerProperty(
                                          nav_data.sys_locator,
                                          SYSTEMLOCATOR_PROPID_I_EVENT_ID,
                                          &temp_event_id))
                {
                    MDM_LOG_ERROR(("SYSTEMLOCATOR_GetIntegerProperty Failed for EVENT_ID"));
                    navigator_status = NAVT_STATUS_NOT_OK;
                }
                else
                {
                    p_data->request_data_ptr.p_base_content_data->event_id =
                                                       temp_event_id;
                }
            }
            break;

            case PARAM_TYPE_RATING:
            {
                navigator_status = NAVTOOLS_API_GetParameter_AtIndex(
                                                p_object_handle,
                                                obj_start_index/* always 0 */,
                                                num_of_elements,
                                                nav_retrieve_base_prop[base_content_count],
                                                DATATYPE_ULONG,
                                                (NAVT_REQUESTED_DATA_TYPES *)&nav_data);
                if(NAVT_STATUS_OK != navigator_status)
                {
                    MDM_LOG_WARN(("NAVTOOLS_API_GetParameter_AtIndex Failed for RATING, "
                        "navigator_status:[%u]",
                        navigator_status));
                }
                else
                {
                    /* Fill the property Value by the Navigator */
                    p_data->request_data_ptr.p_base_content_data->parental_rating_info.parental_rating =
                                                            nav_data.ulong_value;
                }
            }
            break;

            case PARAM_TYPE_TITLE:
            {
                navigator_status = NAVTOOLS_API_GetParameter_AtIndex(
                                                p_object_handle,
                                                obj_start_index/* always 0 */,
                                                num_of_elements,
                                                nav_retrieve_base_prop[base_content_count],
                                                DATATYPE_SYSTEM_STRING,
                                                (NAVT_REQUESTED_DATA_TYPES *)&nav_data);
                if(NAVT_STATUS_OK != navigator_status)
                {
                    MDM_LOG_WARN(("NAVTOOLS_API_GetParameter_AtIndex Failed for TITLE, "
                        "navigator_status:[%u]",
                        navigator_status));
                }
                else
                {
                    /* Fill the property Value by the Navigator */
                    p_data->request_data_ptr.p_base_content_data->title =
                                                            nav_data.sys_string;
                }
            }
            break;

            case PARAM_TYPE_SCHD_START_TIME:
            {
                navigator_status = NAVTOOLS_API_GetParameter_AtIndex(
                                                p_object_handle,
                                                obj_start_index/* always 0 */,
                                                num_of_elements,
                                                nav_retrieve_base_prop[base_content_count],
                                                DATATYPE_SYSTEM_TIMEDATE,
                                                (NAVT_REQUESTED_DATA_TYPES *)&nav_data);
                if(NAVT_STATUS_OK != navigator_status)
                {
                    MDM_LOG_WARN(("NAVTOOLS_API_GetParameter_AtIndex Failed for SCHD_START_TIME, "
                        "navigator_status:[%u]",
                        navigator_status));
                }
                else
                {
                    /* Fill the property Value by the Navigator */
                    p_data->request_data_ptr.p_base_content_data->broadcast_date_time =
                                                            nav_data.sys_datetime;
                }
            }
            break;

            case PARAM_TYPE_SCHD_DURATION:
            {
                navigator_status = NAVTOOLS_API_GetParameter_AtIndex(
                                                p_object_handle,
                                                obj_start_index/* always 0 */,
                                                num_of_elements,
                                                nav_retrieve_base_prop[base_content_count],
                                                DATATYPE_DURATION_TO_ULONG,
                                                (NAVT_REQUESTED_DATA_TYPES *)&nav_data);
                if(NAVT_STATUS_OK != navigator_status)
                {
                    MDM_LOG_WARN(("NAVTOOLS_API_GetParameter_AtIndex Failed for SCHD_DURATION, "
                        "navigator_status:[%u]",
                        navigator_status));
                }
                else
                {
                    /* Fill the property Value by the Navigator */
                    p_data->request_data_ptr.p_base_content_data->duration =
                                                            nav_data.ulong_value;
                }
            }
            break;

            case PARAM_TYPE_FINAL_EXPIRY_DATE:
            {
                navigator_status = NAVTOOLS_API_GetParameter_AtIndex(
                                                p_object_handle,
                                                obj_start_index/* always 0 */,
                                                num_of_elements,
                                                nav_retrieve_base_prop[base_content_count],
                                                DATATYPE_SYSTEM_TIMEDATE,
                                                (NAVT_REQUESTED_DATA_TYPES *)&nav_data);
                if(NAVT_STATUS_OK != navigator_status)
                {
                    MDM_LOG_WARN(("NAVTOOLS_API_GetParameter_AtIndex Failed for FINAL_EXPIRY_DATE, "
                        "navigator_status:[%u]",
                        navigator_status));
                }
                else
                {
                    /* Fill the property Value by the Navigator */
                    p_data->request_data_ptr.p_base_content_data->end_availability =
                                                        nav_data.sys_datetime;
                }
            }
            break;

            case PARAM_TYPE_EPG_INFO_BITS:
            {
                navigator_status = NAVTOOLS_API_GetParameter_AtIndex(
                                                p_object_handle,
                                                obj_start_index/* always 0 */,
                                                num_of_elements,
                                                nav_retrieve_base_prop[base_content_count],
                                                DATATYPE_SYSTEM_STRING,
                                                (NAVT_REQUESTED_DATA_TYPES *)&nav_data);
                if(NAVT_STATUS_OK != navigator_status)
                {
                    MDM_LOG_WARN(("NAVTOOLS_API_GetParameter_AtIndex Failed for EPG_INFO_BITS, "
                        "navigator_status:[%u]",
                        navigator_status));
                }
                else
                {
                    /* Fill the property Value by the Navigator */
                    p_data->request_data_ptr.p_base_content_data->user_nibbles=
                                                        nav_data.sys_string;
                }
            }
            break;

            default:
            {
                MDM_LOG_ERROR(("Invalid Base Content Data 0x%X",
                            nav_retrieve_base_prop[base_content_count]));
                mdm_status = MDM_INT_STATUS_NOT_OK;
            }
            break;
        }

        /* If at least one Property acquired, returns status as a OK */
        if(NAVT_STATUS_OK == navigator_status)
            mdm_status = MDM_INT_STATUS_OK;
    }

    /*
     * Get other Base Content Data:
     *(1). ContentID, (2). Video Format.(3). group_type & (4). Stubs
     */
    if(MDM_INT_STATUS_OK !=  MDM_MDA_MRDVR_GetOtherBaseContentData(
                                                        p_object_handle,
                                                        mrdvr_req_info,
                                                        p_data))
    {
        MDM_LOG_WARN(("Failed to Get MRDVR Other Base Content"));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_MRDVR_GetOtherBaseContentData
 *****************************************************************************/
 /*!
 *  \brief          This functions retrieve Base content properties from the
 *                  navigator.
 *                  If at least one Property acquired, returns status as
 *                  a MDM_INT_STATUS_OK also, given object handle to Client
 *                  else give API_MDM_INVALID_HANDLE.
 *
 *  \param[in]       p_object_handle   -  object handle/Actual MRDVR
 *                                          Response Handle
 *  \param[out]      p_data            -  base content data corresponding to the
 *                                              object handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_MRDVR_GetOtherBaseContentData(
                              API_MDM_Object_Handle     p_object_handle,
                              MRDVR_REQUEST_INFO *      mrdvr_req_info,
                              API_MDM_DATA              *p_data)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_MRDVR_GetOtherBaseContentData");
    MDM_LOG_FN_ENTRY();

    /* (1) Get Content Identifier.
     * Copy the Content Identifier given for the Client into Base Property
     */
    strncpy(
        (char *)p_data->request_data_ptr.p_base_content_data->content_identifier,
        (const char*)mrdvr_req_info->content_identifier,
        MDM_MAX_IDENTIFIER_LENGTH);

    /* (2) Get Video Format */
    mdm_status = MDM_MDA_MRDVR_GetVideoFormatData(
                                            p_object_handle,
                                            p_data);
    if(MDM_INT_STATUS_OK != mdm_status)
    {
        MDM_LOG_WARN(("Failed to Get MRDVR Video Format"));
    }

    /* (3). Check for GROUP_TYPE */
    /* If series_id is not_zero, set group_type asAPI_MDM_CONTENT_GROUP_SERIES */
    if(p_data->request_data_ptr.p_base_content_data->series_id)
    {
        p_data->request_data_ptr.p_base_content_data->group_type =
                                        API_MDM_CONTENT_GROUP_SERIES;
    }

    /* Fill Internal Response Handle */
    p_data->request_data_ptr.p_base_content_data->self_handle =
                                            p_object_handle;

    /* Stub the remaining Base Content Data */
    MDM_MDA_MRDVR_StubOtherBaseContentData(p_data);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_MRDVR_GetVideoFormatData
 *****************************************************************************/
 /*!
 *  \brief          This function returns the Video Format for Specific
 *                  content.
 *                  To check the Video Format, MDM request Navigator
 *                  following properties:
                    1. PARAM_TYPE_HD_FLAG
                    2. PARAM_TYPE_SD_FLAG
                    3. PARAM_TYPE_3D_FLAG

                    If one of the flag is TRUE then MDM returns the related
=                    video format from API_MDM_CONTENT_VIDEO_FORMAT enum.
 *
 *  \param[in]       p_object_handle   -  object handle/Actual MRDVR
 *                                          Response Handle
 *  \param[out]      p_data            -  base content data corresponding to the
 *                                              object handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_MRDVR_GetVideoFormatData(
                              API_MDM_Object_Handle   p_object_handle,
                              API_MDM_DATA            *p_data)
{
    MDM_INT_STATUS              mdm_status       = MDM_INT_STATUS_OK;
    NAVT_STATUS                 navigator_status = NAVT_STATUS_NOT_OK;
    NAVT_REQUESTED_DATA_TYPES   nav_data;
    uint32_t                    obj_start_index = 0U, num_of_elements = 1U;

    MDM_DECLARE_FUNCTION("MDM_MDA_MRDVR_GetVideoFormatData");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* (1). Check for HD_FLAG */
        navigator_status = NAVTOOLS_API_GetParameter_AtIndex(
                                        p_object_handle,
                                        obj_start_index/* always 0 */,
                                        num_of_elements,
                                        PARAM_TYPE_HD_FLAG,
                                        DATATYPE_BOOL,
                                        (NAVT_REQUESTED_DATA_TYPES *)&nav_data);
        if(NAVT_STATUS_OK != navigator_status)
        {
            MDM_LOG_WARN(("NAVTOOLS_API_GetParameter_AtIndex Failed for HD_FLAG, "
                "navigator_status:[%u]",
                navigator_status));
        }
        else if(nav_data.bool_value)
        {
            /* Fill the property Value by the Navigator */
            p_data->request_data_ptr.p_base_content_data->video_format =
                                    API_MDM_CONTENT_VIDEO_FORMAT_HD;
            break;
        }

        /* (2). Check for SD_FLAG */
        navigator_status = NAVTOOLS_API_GetParameter_AtIndex(
                                        p_object_handle,
                                        obj_start_index/* always 0 */,
                                        num_of_elements,
                                        PARAM_TYPE_SD_FLAG,
                                        DATATYPE_BOOL,
                                        (NAVT_REQUESTED_DATA_TYPES *)&nav_data);
        if(NAVT_STATUS_OK != navigator_status)
        {
            MDM_LOG_WARN(("NAVTOOLS_API_GetParameter_AtIndex Failed for SD_FLAG, "
                "navigator_status:[%u]",
                navigator_status));
        }
        else if(nav_data.bool_value)
        {
            /* Fill the property Value by the Navigator */
            p_data->request_data_ptr.p_base_content_data->video_format =
                                    API_MDM_CONTENT_VIDEO_FORMAT_SD;
            break;
        }

        /* (3). Check for 3D_FLAG */
        navigator_status = NAVTOOLS_API_GetParameter_AtIndex(
                                        p_object_handle,
                                        obj_start_index/* always 0 */,
                                        num_of_elements,
                                        PARAM_TYPE_3D_FLAG,
                                        DATATYPE_BOOL,
                                        (NAVT_REQUESTED_DATA_TYPES *)&nav_data);
        if(NAVT_STATUS_OK != navigator_status)
        {
            MDM_LOG_WARN(("NAVTOOLS_API_GetParameter_AtIndex Failed for 3D_FLAG, "
                "navigator_status:[%u]",
                navigator_status));
        }
        else if(nav_data.bool_value)
        {
            /* Fill the property Value by the Navigator */
            p_data->request_data_ptr.p_base_content_data->video_format =
                                    API_MDM_CONTENT_VIDEO_FORMAT_3D;
            break;
        }
    } while(false);

    if(NAVT_STATUS_OK != navigator_status)
    {
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_MRDVR_StubOtherBaseContentData
 *****************************************************************************/
 /*!
 *  \brief          This function stubs the Remaining Base Content Data.
 *
 *  \param[out]      p_data            -  base content data corresponding to the
 *                                              object handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static void MDM_MDA_MRDVR_StubOtherBaseContentData(API_MDM_DATA     *p_data)
{
    MDM_DECLARE_FUNCTION("MDM_MDA_MRDVR_StubOtherBaseContentData");
    MDM_LOG_FN_ENTRY();

    p_data->request_data_ptr.p_base_content_data->content_type   = API_MDM_CONTENT_TYPE_INSTANCE;
    p_data->request_data_ptr.p_base_content_data->content_source = API_MDM_CONTENT_SOURCE_TYPE_PVR;

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MDM_MDA_MRDVR_GetNavContentDelieveryProperty
 *****************************************************************************/
 /*!
 *  \brief          This function get the Content Delievery Properties.
 *
 *  \param[in]       p_object_handle   -  object handle/Actual MRDVR
 *                                          Response Handle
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
static MDM_INT_STATUS MDM_MDA_MRDVR_GetNavContentDelieveryProperty(
                              API_MDM_Object_Handle         p_object_handle,
                              uint32_t                      start_index,
                              uint32_t *                    p_num_elements,
                              API_MDM_DATA *                p_data)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;
    NAVT_STATUS                 navigator_status = NAVT_STATUS_NOT_OK;
    char *                      playback_url = NULL;
    NAVT_REQUESTED_DATA_TYPES * nav_data = NULL;
    NAVT_REQUESTED_DATA_TYPES   navi_data;
    uint32_t                    loop_index;
    uint32_t                    act_num_element = 0;
    uint32_t                    temp_num_element = 0; /* To put the values at Zero index */
    bool                        b_url_found = false;

    MDM_DECLARE_FUNCTION("MDM_MDA_MRDVR_GetNavContentDelieveryProperty");
    MDM_LOG_FN_ENTRY();

    do
    {
        /*
         * For Content Playback URL, p_num_elements values always MDM passes as 1,
         * so, MDM has to get the count as 1 only
         */
        if(1 != *p_num_elements)
        {
            MDM_LOG_FATAL(("Invalid value for p_num_elements, p_num_elements:[0x%X]",
               p_num_elements));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* Get the No of Content Delivery URL Count from the Navigator */
        navigator_status = NAVTOOLS_API_GetProperty_count(
                                           (NAVT_ULONG)p_object_handle,
                                           (NAVT_ULONG)start_index/* Always 0 */,
                                           PARAM_TYPE_RES,
                                           (NAVT_ULONG *)&act_num_element);
        if(NAVT_STATUS_OK != navigator_status)
        {
            MDM_LOG_FATAL(("NAVIGATOR_API_Browse Failed, navigator_status:[%u]",
               navigator_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }
        /* If count is Zero retuns NOT_OK to the Application */
        /* REVIEWER:Is this Check Necessary??,
        bcs any how MDM passed Hardcoded value 1 to Appl */
        else if (0 == act_num_element)
        {
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        mdm_status = MDM_CTRL_AllocateMemory(
            (sizeof(NAVT_REQUESTED_DATA_TYPES) * act_num_element),
            (void **) &nav_data);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("MDM_CTRL_AllocateMemory Failed"));
            break;
        }

        /* Retrieve Playback URLs from the Navigator */
        navigator_status = NAVTOOLS_API_GetParameter_AtIndex(
                                            p_object_handle,
                                            start_index/* always 0 */,
                                            act_num_element,
                                            PARAM_TYPE_RES,
                                            DATATYPE_SYSTEM_STRING,
                                            nav_data);
        if(NAVT_STATUS_OK != navigator_status)
        {
            MDM_LOG_FATAL(("NAVTOOLS_API_GetParameter_AtIndex Failed, "
                "navigator_status:[%u]",
                navigator_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* Initialize the loop_index Valiable */
        loop_index = 0;

        do
        {
            /* Decode the system String to get the Playback URL */
            mdm_status = MDM_Utils_DecodeSystemString(
                                    nav_data[loop_index].sys_string,
                                    (uint8_t **)&playback_url);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                if(NULL!= playback_url)
                {
                    /* Free the memory allocated for Playback URL */
                    (void)MDM_CTRL_FreeMemory((void *)playback_url);
                    playback_url = NULL;
                }
                MDM_LOG_ERROR(("MDM playback_url decoding failed return status: 0x%X",
                mdm_status));
                break;
            }

            MDM_LOG_INFO1(("playback_url: %s", playback_url));

            /*
             * Check the URL starts with "ara://", if yes, then pass
             * the same system_string Handle back to the Application
             */
            if(NULL != strstr((char *)playback_url, "ara://"))
            {
                p_data[temp_num_element].request_data_ptr.p_content_instance->uri          =
                                            nav_data[loop_index].sys_string;
                p_data[temp_num_element].request_data_ptr.p_content_instance->deliverytype =
                                            API_MDM_CONTENT_DELIVERY_TYPE_HOME_NETWORK;
                b_url_found = true;
            }

            /* Free the memory allocated for Playback URL */
            (void)MDM_CTRL_FreeMemory((void *)playback_url);
            playback_url = NULL;

            loop_index++;
        } while((loop_index < act_num_element) && (!b_url_found));

        /* Get Physical Asset Id */
        navigator_status = NAVTOOLS_API_GetParameter_AtIndex(
                                                p_object_handle,
                                                start_index/* always 0 */,
                                                1U,
                                                PARAM_TYPE_XTV_PHY_ASSET_ID,
                                                DATATYPE_SYSTEM_STRING,
                                                (NAVT_REQUESTED_DATA_TYPES *)&navi_data);
        if(NAVT_STATUS_OK != navigator_status)
        {
            MDM_LOG_WARN(("NAVTOOLS_API_GetParameter_AtIndex Failed for PARAM_TYPE_XTV_PHY_ASSET_ID, "
                "navigator_status:[%u]", navigator_status));
        }
        else
        {
            /* Fill the property Value by the Navigator */
            p_data[0].request_data_ptr.p_content_instance->physical_content_id = navi_data.sys_string;
        }

        p_data[temp_num_element].request_data_ptr.p_content_instance->self_handle   =
                                                p_object_handle;

    } while(false);

    if(NULL != nav_data)
    {
        /* Free the memory allocated for nav_data */
        (void)MDM_CTRL_FreeMemory((void *)nav_data);
        nav_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_MRDVR_GetNavGenreList
 *****************************************************************************/
 /*!
 *  \brief          This Function Retrieves Genre & Sub_Genre values from the
 *                  Navigator.
 *
 *  \param[in]       p_object_handle   -  object handle/Actual MRDVR
 *                                          Response Handle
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
static MDM_INT_STATUS MDM_MDA_MRDVR_GetNavGenreList(
                                      API_MDM_Object_Handle         p_object_handle,
                                      uint32_t                      start_index,
                                      uint32_t *                    p_num_elements,
                                      API_MDM_DATA *                p_data)
{
    MDM_INT_STATUS              mdm_status       = MDM_INT_STATUS_OK;
    NAVT_STATUS                 navigator_status = NAVT_STATUS_NOT_OK;
    NAVT_ULONG                  indx             = 0;
    NAVT_REQUESTED_DATA_TYPES   nav_data;

    MDM_DECLARE_FUNCTION("MDM_MDA_MRDVR_GetNavGenreList");
    MDM_LOG_FN_ENTRY();

    /* To remove PCLINT warning */
    start_index = start_index;

    do
    {
        /* Retrieve GENRE from the Navigator */
        navigator_status = NAVTOOLS_API_GetParameter_AtIndex(
                                            p_object_handle,
                                            indx/* always 0 */,
                                            *p_num_elements,
                                            PARAM_TYPE_GENRE,
                                            DATATYPE_ULONG,
                                            (NAVT_REQUESTED_DATA_TYPES *)&nav_data);
        if(NAVT_STATUS_OK != navigator_status)
        {
            mdm_status = MDM_INT_STATUS_NOT_OK;

            MDM_LOG_WARN(("NAVTOOLS_API_GetParameter_AtIndex Failed for Genre, "
                "navigator_status:[%u]",
                navigator_status));
        }
        else
        {
            /* Copy GENRE value into API_MDM_CONTENT_GENRE_DETAILS */
            p_data->request_data_ptr.p_content_genre->genre =
                                            nav_data.ulong_value;
        }

        /* Retrieve SUB_GENRE from the Navigator */
        navigator_status = NAVTOOLS_API_GetParameter_AtIndex(
                                            p_object_handle,
                                            indx/* always 0 */,
                                            *p_num_elements,
                                            PARAM_TYPE_SUB_GENRE,
                                            DATATYPE_ULONG,
                                            (NAVT_REQUESTED_DATA_TYPES *)&nav_data);
        if(NAVT_STATUS_OK != navigator_status)
        {
            MDM_LOG_WARN(("NAVTOOLS_API_GetParameter_AtIndex Failed for SUB_GENRE, "
                "navigator_status:[%u]",
                navigator_status));

            /* Return NOT_OK if both the request Failed with the Navigator */
            if(MDM_INT_STATUS_NOT_OK == mdm_status) break;
        }
        else
        {
            /* Everything is OK */
            mdm_status = MDM_INT_STATUS_OK;

            /* Copy SUB_GENRE value into API_MDM_CONTENT_GENRE_DETAILS */
            p_data->request_data_ptr.p_content_genre->sub_genre =
                                            nav_data.ulong_value;
        }

        p_data->request_data_ptr.p_content_genre->genre_name =
                                        SYSTEMSTRING_NULL_HANDLE;

    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_MRDVR_GetNavContentDRMFlags
 *****************************************************************************/
 /*!
 *  \brief          This Function Retrieves IPPV & OPPV Flag values from the
 *                  Navigator.
 *
 *  \param[in]       p_object_handle   -  object handle/Actual MRDVR
 *                                          Response Handle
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
static MDM_INT_STATUS MDM_MDA_MRDVR_GetNavContentDRMFlags(
                          API_MDM_Object_Handle         p_object_handle,
                          uint32_t                      start_index,
                          uint32_t *                    p_num_elements,
                          API_MDM_DATA *                p_data)
{
    MDM_INT_STATUS              mdm_status       = MDM_INT_STATUS_OK;
    NAVT_STATUS                 navigator_status = NAVT_STATUS_NOT_OK;
    NAVT_ULONG                  indx             = 0;
    NAVT_REQUESTED_DATA_TYPES   nav_data;

    MDM_DECLARE_FUNCTION("MDM_MDA_MRDVR_GetNavContentDRMFlags");
    MDM_LOG_FN_ENTRY();

    /* To remove PCLINT warning */
    start_index = start_index;

    do
    {
        /* Retrieve IPPV_FLAG from the Navigator */
        navigator_status = NAVTOOLS_API_GetParameter_AtIndex(
                                            p_object_handle,
                                            indx/* always 0 */,
                                            *p_num_elements,
                                            PARAM_TYPE_IPPV_FLAG,
                                            DATATYPE_BOOL,
                                            (NAVT_REQUESTED_DATA_TYPES *)&nav_data);
        if(NAVT_STATUS_OK != navigator_status)
        {
            mdm_status = MDM_INT_STATUS_NOT_OK;

            MDM_LOG_WARN(("NAVTOOLS_API_GetParameter_AtIndex Failed for IPPV_FLAG, "
                "navigator_status:[%u]",
                navigator_status));
        }
        else
        {
            /* Copy IPPV_FLAG value into API_MDM_CONTENT_DRM_FLAGS */
            p_data->request_data_ptr.p_content_drm_flags->is_ippv =
                                            (bool)nav_data.bool_value;
        }

        /* Retrieve OPPV_FLAG from the Navigator */
        navigator_status = NAVTOOLS_API_GetParameter_AtIndex(
                                            p_object_handle,
                                            indx/* always 0 */,
                                            *p_num_elements,
                                            PARAM_TYPE_OPPV_FLAG,
                                            DATATYPE_ULONG,
                                            (NAVT_REQUESTED_DATA_TYPES *)&nav_data);
        if(NAVT_STATUS_OK != navigator_status)
        {
            MDM_LOG_WARN(("NAVTOOLS_API_GetParameter_AtIndex Failed for OPPV_FLAG, "
                "navigator_status:[%u]",
                navigator_status));

            /* Return NOT_OK if both the request Failed with the Navigator */
            if(MDM_INT_STATUS_NOT_OK == mdm_status) break;
        }
        else
        {
            /* Everything is OK */
            mdm_status = MDM_INT_STATUS_OK;

            /* Copy OPPV_FLAG value into API_MDM_CONTENT_DRM_FLAGS */
            p_data->request_data_ptr.p_content_drm_flags->is_oppv =
                                            (bool)nav_data.bool_value;
        }

        p_data->request_data_ptr.p_content_drm_flags->self_handle            =
                                                    p_object_handle;

        /*
         *If the ippv and oppv in ContentDrmFlags are both false
         * is_drmFree will be set to true
         */
        if(!(p_data->request_data_ptr.p_content_drm_flags->is_ippv) &&
           !(p_data->request_data_ptr.p_content_drm_flags->is_oppv))
        {
            p_data->request_data_ptr.p_content_drm_flags->is_drmFree  = true;
        }

    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_MRDVR_GetNavPurchaseInfo
 *****************************************************************************/
 /*!
 *  \brief          This Function Retrieves:
 *                       1. purchase_packet             (SYSTEMSTRING_Handle)
 *                       2. is_purchase_packet_valid    (bool)
 *
 *  \param[in]       p_object_handle   -  object handle/Actual MRDVR
 *                                          Response Handle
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
static MDM_INT_STATUS MDM_MDA_MRDVR_GetNavPurchaseInfo(
                                      API_MDM_Object_Handle         p_object_handle,
                                      uint32_t                      start_index,
                                      uint32_t *                    p_num_elements,
                                      API_MDM_DATA *                p_data)
{
    MDM_INT_STATUS              mdm_status       = MDM_INT_STATUS_OK;
    NAVT_STATUS                 navigator_status = NAVT_STATUS_NOT_OK;
    NAVT_ULONG                  indx             = 0;
    NAVT_REQUESTED_DATA_TYPES   nav_data;

    MDM_DECLARE_FUNCTION("MDM_MDA_MRDVR_GetNavPurchaseInfo");
    MDM_LOG_FN_ENTRY();

    /* To remove PCLINT warning */
    start_index = start_index;

    do
    {
        if(NULL == p_data->request_data_ptr.p_purchase_info)
        {
            MDM_LOG_FATAL(("p_purchase_info pointer is NULL"));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* Retrieve PURCHASE_PACKET_VALID from the Navigator */
        navigator_status = NAVTOOLS_API_GetParameter_AtIndex(
                                            p_object_handle,
                                            indx/* always 0 */,
                                            *p_num_elements,
                                            PARAM_TYPE_PURCHASE_PACKET_VALID,
                                            DATATYPE_BOOL,
                                            (NAVT_REQUESTED_DATA_TYPES *)&nav_data);
        if(NAVT_STATUS_OK != navigator_status)
        {
            MDM_LOG_FATAL(("NAVTOOLS_API_GetParameter_AtIndex Failed for purchase_packet_valid, "
                "navigator_status:[%u]",
                navigator_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* Copy PURCHASE_PACKET_VALID value */
        p_data->request_data_ptr.p_purchase_info->is_purchase_packet_valid =
                                        (bool)nav_data.bool_value;

        /*
         * If PURCHASE_PACKET_VALID flag is False, no need to retrieve
         * PURCHASE_PACKET value
         */
        if(NAVT_FALSE == nav_data.bool_value)
        {
            break;
        }

        /* Retrieve PURCHASE_PACKET from the Navigator */
        navigator_status = NAVTOOLS_API_GetParameter_AtIndex(
                                            p_object_handle,
                                            indx/* always 0 */,
                                            *p_num_elements,
                                            PARAM_TYPE_PURCHASE_PACKET,
                                            DATATYPE_SYSTEM_STRING,
                                            (NAVT_REQUESTED_DATA_TYPES *)&nav_data);
        if(NAVT_STATUS_OK != navigator_status)
        {
            MDM_LOG_WARN(("NAVTOOLS_API_GetParameter_AtIndex Failed for purchase_packet, "
                "navigator_status:[%u]",
                navigator_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* Copy PURCHASE_PACKET */
        p_data->request_data_ptr.p_purchase_info->purchase_packet =
                                            nav_data.sys_string;

    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_MRDVR_GetNavBookingType
 *****************************************************************************/
 /*!
 *  \brief          This Function Retrieves:
 *                       1. Booking Type     (API_MDM_BOOKING_TYPE)
 *                       2. Base Type        (API_MDM_BASE_TYPE)
 *                       3. Booking Source   (API_MDM_BOOKING_SOURCE)
 *
 *  \param[in]       p_object_handle   -  object handle/Actual MRDVR
 *                                          Response Handle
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
static MDM_INT_STATUS MDM_MDA_MRDVR_GetNavBookingType(
                                      API_MDM_Object_Handle         p_object_handle,
                                      uint32_t                      start_index,
                                      uint32_t *                    p_num_elements,
                                      API_MDM_DATA *                p_data)
{
    MDM_INT_STATUS              mdm_status       = MDM_INT_STATUS_OK;
    NAVT_STATUS                 navigator_status = NAVT_STATUS_NOT_OK;
    NAVT_ULONG                  indx             = 0;
    NAVT_REQUESTED_DATA_TYPES   nav_data;

    MDM_DECLARE_FUNCTION("MDM_MDA_MRDVR_GetNavBookingType");
    MDM_LOG_FN_ENTRY();

    /* To remove PCLINT warning */
    start_index = start_index;

    do
    {

        if(NULL == p_data->request_data_ptr.p_booking_details)
        {
            MDM_LOG_FATAL(("p_booking_details pointer is NULL"));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* Retrieve BOOKING_TYPE from the Navigator */
        navigator_status = NAVTOOLS_API_GetParameter_AtIndex(
                                            p_object_handle,
                                            indx/* always 0 */,
                                            *p_num_elements,
                                            PARAM_TYPE_BOOKING_TYPE,
                                            DATATYPE_ULONG,
                                            (NAVT_REQUESTED_DATA_TYPES *)&nav_data);
        if(NAVT_STATUS_OK != navigator_status)
        {
            MDM_LOG_FATAL(("NAVTOOLS_API_GetParameter_AtIndex Failed for Booking Type, "
                "navigator_status:[%u]",
                navigator_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* Copy BOOKING_TYPE value into API_MDM_BOOKING_DETAILS */
        p_data->request_data_ptr.p_booking_details->booking_type =
                          (API_MDM_BOOKING_TYPE)nav_data.ulong_value;

        /* Retrieve BASE_TYPE from the Navigator */
        navigator_status = NAVTOOLS_API_GetParameter_AtIndex(
                                            p_object_handle,
                                            indx/* always 0 */,
                                            *p_num_elements,
                                            PARAM_TYPE_BASE_TYPE,
                                            DATATYPE_ULONG,
                                            (NAVT_REQUESTED_DATA_TYPES *)&nav_data);
        if(NAVT_STATUS_OK != navigator_status)
        {
            MDM_LOG_FATAL(("NAVTOOLS_API_GetParameter_AtIndex Failed for Base Type, "
                "navigator_status:[%u]",
                navigator_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* Copy BASE_TYPE value into API_MDM_BOOKING_DETAILS */
        p_data->request_data_ptr.p_booking_details->base_type =
                              (API_MDM_BASE_TYPE)nav_data.ulong_value;

        /* Retrieve BOOKING_SOURCE from the Navigator */
        navigator_status = NAVTOOLS_API_GetParameter_AtIndex(
                                            p_object_handle,
                                            indx/* always 0 */,
                                            *p_num_elements,
                                            PARAM_TYPE_BOOKING_SOURCE,
                                            DATATYPE_ULONG,
                                            (NAVT_REQUESTED_DATA_TYPES *)&nav_data);
        if(NAVT_STATUS_OK != navigator_status)
        {
            MDM_LOG_FATAL(("NAVTOOLS_API_GetParameter_AtIndex Failed for Booking Source, "
                "navigator_status:[%u]",
                navigator_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* Copy BOOKING_SOURCE value into API_MDM_BOOKING_DETAILS */
        p_data->request_data_ptr.p_booking_details->booking_source =
                        (API_MDM_BOOKING_SOURCE)nav_data.ulong_value;

    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_MRDVR_GetNavRecordStatus
 *****************************************************************************/
 /*!
 *  \brief          This Function Retrieves:
 *                       1. record_status     (API_MDM_RECORD_STATUS)
 *                       2. content_status    (API_MDM_CONTENT_STATUS)
 *
 *  \param[in]       p_object_handle   -  object handle/Actual MRDVR
 *                                          Response Handle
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
static MDM_INT_STATUS MDM_MDA_MRDVR_GetNavRecordStatus(
                                      API_MDM_Object_Handle         p_object_handle,
                                      uint32_t                      start_index,
                                      uint32_t *                    p_num_elements,
                                      API_MDM_DATA *                p_data)
{
    MDM_INT_STATUS              mdm_status       = MDM_INT_STATUS_OK;
    NAVT_STATUS                 navigator_status = NAVT_STATUS_NOT_OK;
    NAVT_ULONG                  indx             = 0;
    NAVT_REQUESTED_DATA_TYPES   nav_data;

    MDM_DECLARE_FUNCTION("MDM_MDA_MRDVR_GetNavRecordStatus");
    MDM_LOG_FN_ENTRY();

    /* To remove PCLINT warning */
    start_index = start_index;

    do
    {
        if(NULL == p_data->request_data_ptr.p_record_details)
        {
            MDM_LOG_FATAL(("p_record_details pointer is NULL"));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* Retrieve REC_STATUS from the Navigator */
        navigator_status = NAVTOOLS_API_GetParameter_AtIndex(
                                            p_object_handle,
                                            indx/* always 0 */,
                                            *p_num_elements,
                                            PARAM_TYPE_REC_STATUS,
                                            DATATYPE_ULONG,
                                            (NAVT_REQUESTED_DATA_TYPES *)&nav_data);
        if(NAVT_STATUS_OK != navigator_status)
        {
            MDM_LOG_FATAL(("NAVTOOLS_API_GetParameter_AtIndex Failed for REC_STATUS, "
                "navigator_status:[%u]",
                navigator_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* Copy REC_STATUS value into API_MDM_RECORD_DETAILS */
        p_data->request_data_ptr.p_record_details->record_status =
                         (API_MDM_RECORD_STATUS)nav_data.ulong_value;


        /* Retrieve CONTENT_STATUS from the Navigator */
        navigator_status = NAVTOOLS_API_GetParameter_AtIndex(
                                            p_object_handle,
                                            indx/* always 0 */,
                                            *p_num_elements,
                                            PARAM_TYPE_CONTENT_STATUS,
                                            DATATYPE_ULONG,
                                            (NAVT_REQUESTED_DATA_TYPES *)&nav_data);
        if(NAVT_STATUS_OK != navigator_status)
        {
            MDM_LOG_FATAL(("NAVTOOLS_API_GetParameter_AtIndex Failed for Base Type, "
                "navigator_status:[%u]",
                navigator_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* Copy CONTENT_STATUS value into API_MDM_RECORD_DETAILS */
        p_data->request_data_ptr.p_record_details->content_status =
                      (API_MDM_CONTENT_STATUS)nav_data.ulong_value;

    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_MRDVR_GetNavMetaData
 *****************************************************************************/
 /*!
 *  \brief          This function Retrieves Navigator for MetaData for Common
 *                  properties.
 *
 *  \param[in]       p_object_handle   -  object handle/Actual MRDVR
 *                                          Response Handle
 *  \param[in]       start_index       -  start index
 *  \param[in/out]   p_num_elements    -  num of elemebts to be retrieved
 *  \param[out]      p_data            -  Data Pointer
 *  \param[in]       nav_prop_type       -  NAVT_REQ_PROPERTY_TYPE
 *  \param[in]      nav_req_prop_data_type    -  NAVT_REQ_PROPERTY_DATA_TYPE
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_MRDVR_GetNavMetaData(
                              API_MDM_Object_Handle        p_object_handle,
                              uint32_t                      start_index,
                              uint32_t *                    p_num_elements,
                              API_MDM_DATA *                p_data,
                              NAVT_REQ_PROPERTY_TYPE        nav_prop_type,
                              NAVT_REQ_PROPERTY_DATA_TYPE   nav_req_prop_data_type)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;
    NAVT_STATUS                 navigator_status = NAVT_STATUS_NOT_OK;
    UBYTE                       indx  = 0;
    NAVT_REQUESTED_DATA_TYPES   nav_data;
    xuint64_t                   pvalue64 = {0};

    MDM_DECLARE_FUNCTION("MDM_MDA_MRDVR_GetNavMetaData");
    MDM_LOG_FN_ENTRY();

    /* To remove PCLINT warning */
    start_index = start_index;

    do
    {
        navigator_status = NAVTOOLS_API_GetParameter_AtIndex(
                                            p_object_handle,
                                            indx/* always 0 */,
                                            *p_num_elements,
                                            nav_prop_type,
                                            nav_req_prop_data_type,
                                            (NAVT_REQUESTED_DATA_TYPES *)&nav_data);
        if(NAVT_STATUS_OK != navigator_status)
        {
            MDM_LOG_FATAL(("NAVTOOLS_API_GetParameter_AtIndex Failed, "
                "navigator_status:[%u]",
                navigator_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /*
         * THIS IS TEMPORARY FIX. For Proper Fix Need to Track Navigator CQ: ULive01465429
         * For 64 Bits Properties, MDM need to covert 32 bit values provided by the
         * Navigator to 64 Bits.
         */
        if((PARAM_TYPE_RES_SIZE == nav_prop_type) ||
           (PARAM_TYPE_LAST_PLAYBACK_POS == nav_prop_type))
        {
            pvalue64 = u32_to_xuint64_t(0, nav_data.ulong_value);
            memcpy(p_data->request_data_ptr.p_extended_content_data, &pvalue64, sizeof(xuint64_t));
            break;
        }

        switch(nav_req_prop_data_type)
        {
            case DATATYPE_DURATION_TO_ULONG:
            case DATATYPE_ULONG:
            {
                *(NAVT_UINT32 *)p_data->request_data_ptr.p_extended_content_data =
                                             nav_data.ulong_value;
            }
            break;

            case DATATYPE_BOOL:
            {
                *(NAVT_BOOL *)p_data->request_data_ptr.p_extended_content_data =
                                            nav_data.bool_value;
            }
            break;

            case DATATYPE_SYSTEM_STRING:
            {
                *(SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data =
                                            nav_data.sys_string;
            }
            break;

            case DATATYPE_SYSTEM_LOCATOR_SERVICE:
            case DATATYPE_SYSTEM_LOCATOR_PROGRAMME:
            {
                *(SYSTEMLOCATOR_Handle *)p_data->request_data_ptr.p_extended_content_data =
                                            nav_data.sys_locator;
            }
            break;

            case DATATYPE_SYSTEM_TIMEDATE:
            {
                *(SYSTEMTIME_TIMEDATE *)p_data->request_data_ptr.p_extended_content_data =
                                            nav_data.sys_datetime;
            }
            break;

            default:
            break;
        }
    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_MRDVR_ParseContentIdentifier
 *****************************************************************************/
 /*!
 *  \brief          This function Retrieves UDN string & Object ID from Content
 *                  Utility by passing Content Identifier.
 *
 *  \param[in]      content_identifier  -  content_identifier
 *  \param[out]     udn_string          -  udn_string
 *  \param[out]     object_id           -  object_id
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_MRDVR_ParseContentIdentifier(
                            uint8_t *        content_identifier,
                            uint8_t **       udn_string,
                            uint8_t **       object_id)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_NOT_OK;
    STATUS              status = ERROR;

    MDM_DECLARE_FUNCTION("MDM_MDA_MRDVR_ParseContentIdentifier");
    MDM_LOG_FN_ENTRY();

    do
    {

        /* Allocate a memory for UDN String */
        mdm_status = MDM_CTRL_AllocateMemory(
                        NAV_MAX_UDN_LEN,
                        (void **)udn_string);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to allocate Memory for udn_string"));
            break;
        }

        /* Allocate a memory for Object ID */
        mdm_status = MDM_CTRL_AllocateMemory(
                        NAV_MAX_STR_LEN,
                        (void **)object_id);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to allocate Memory for object_id"));
            break;
        }

        /* Retrieve UDN String from Content Utility */
        status = CU_GetContentReference(
                        content_identifier,
                        CU_GET_REF_TYPE_UDN,
                        (void *) *udn_string,
                        NAV_MAX_UDN_LEN);
        if(OK != status)
        {
            MDM_LOG_FATAL(("Failed to Get UDN String"));
            break;
        }

        /* Retrieve Object ID from Content Utility */
        status = CU_GetContentReference(
                        content_identifier,
                        CU_GET_REF_TYPE_OBJECT_ID,
                        (void *) *object_id,
                        NAV_MAX_STR_LEN);

        if(OK != status)
        {
            MDM_LOG_FATAL(("Failed to Get Object ID"));
            break;
        }

        /* All is well */
        mdm_status = MDM_INT_STATUS_OK;

    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/*lint -save -e545*/
/******************************************************************************
 *  Function Name : MDMX_MRDVR_BrowseCallBackFun
 *****************************************************************************/
 /*!
 *  \brief            This Callback function will be called in following cases
 *                      1) to inform browse session creation status
 *                      2) to inform browse session destruction status
 *                      3) to return browse response(data)
 *
 *   \param[in]     browse_session_hdl - The browse handle
 *                                       corresponding to the browse session.
 *   \param[out]    browse_response    - response to browse related
 *                                       queries(will be NULL for create/destroy)
 *                                       browse session.
 *   \param[in]     ntfy_type          - type of the notification
 *                                       (whether success/failure).
 *   \param[in]     api_type           -
 *   \param[in]     upnp_error_code    -
 *   \param[in]     user_ctx -         - The user context given by the client
 *                                       in the browse related APIs.
 *
 *  \return           None.
 *
 *
 *****************************************************************************/
void MDMX_MRDVR_BrowseCallBackFun(
                     NAV_OPERATION_HANDLE       browse_session_hdl,
                     void *                     browse_response,
                     NAV_BROWSE_NOTIFY_TYPE     ntfy_type,
                     NAV_API_TYPE               api_type,
                     NAV_INT32                  upnp_error_code,
                     NAV_USER_COOKIE            user_ctx)
{
    MDM_RMD_REQUEST_INFO*       request_info = NULL;
    MDM_MRDVR_CALLBACK_USERTAG *callback_usertag = NULL;
    API_MDM_NOTIFY_RESPONSE     api_response =
                                    {API_MDM_INVALID_HANDLE, API_MDM_INVALID_HANDLE, API_MDM_RETRIEVAL_TYPE_UNDEF,
                                     API_MDM_INVALID_TAG, API_MDM_STATUS_NOT_OK, 0, NULL};
    API_MDM_ERROR_RESPONSE      error_response;
    NAV_BROWSE_RESPONSE *       nav_browse_resonse;
    uint32_t                    msg_event = 0u;
    MDM_PL_EV_METADATA_SELF_DESTROY_RESPONE payload;

    MDM_DECLARE_FUNCTION("MDMX_MRDVR_BrowseCallBackFun");
    MDM_LOG_FN_ENTRY();

    do
    {
        nav_browse_resonse = (NAV_BROWSE_RESPONSE *)browse_response;

        callback_usertag = (MDM_MRDVR_CALLBACK_USERTAG *)(user_ctx);

        if((f_browse_session_handle != browse_session_hdl) ||
           (NULL == browse_response) ||
           ((ntfy_type < NAV_BROWSE_OK) || (ntfy_type > NAV_BROWSE_EMPTY)) ||
           (NAV_API_TYPE_BROWSE != api_type) ||
           ((ntfy_type != NAV_BROWSE_NOT_OK) && (NAV_MRDVR_RESPONSE != nav_browse_resonse->type)))
        {
            MDM_LOG_FATAL(("One or More parameters are Invalid, "
                "browse_session_hdl: 0x%X ntfy_type: 0x%X api_type: 0x%X",
                browse_session_hdl, ntfy_type, api_type));
            break;
        }

        MDM_LOG_PARAMS(("user_ctx: 0x%X  ntfy_type 0x%X "
                        "upnp_error_code: 0x%X mrdvr_resp_handle : 0x%X",
                        user_ctx, ntfy_type, upnp_error_code,
                        nav_browse_resonse->mrdvr_resp_handle));

        /*
         * If Request Tag not found in the Request Info Node, then request is already
         * Cancelled by Application, so give callback to appliation with INVALID request handle
         * to destroy the Response Handle given by the Navigator
         */
        if(callback_usertag->mdm_req_handle !=
            callback_usertag->request_info->mdm_rmd_request_handle)
        {
            MDM_LOG_WARN(("mdm_req_handle 0x%X Already Destroyed by the Engine",
                        callback_usertag->mdm_req_handle));
                        
            msg_event = MDM_INT_EV_METADATA_SELF_DESTROY_RESPONSE;
            
            /* set the client type in mda_event */
            MDM_SET_CLIENT_TYPE(
                 msg_event,(uint32_t)MDM_CM_CLIENT_TYPE_METADATA);

            /* set the priority */
            MDM_SET_PRIORITY(msg_event, MDM_EVENT_PRIORITY_TYPE_HIGH);

            payload.response_handle = (API_MDM_Response_Handle)nav_browse_resonse->mrdvr_resp_handle;          
            payload.source = API_MDM_RETRIEVAL_SOURCE_MRDVR;

            MDM_PostEventToMDM( msg_event,
                                 &payload,
                                 sizeof(MDM_PL_EV_METADATA_SELF_DESTROY_RESPONE));
            break;
        }

        /* Better Code optimization & Readability */
        request_info     = callback_usertag->request_info;

        (void)MDM_CTRL_LockRMDRequestInfoMutex();

        /* Destroy the Param Bag created in Perform Request with Navigator */
        if ((NULL != request_info->req_info.mrdvr_req_info) &&
           (PARAMBAG_INVALID_HANDLE != request_info->req_info.mrdvr_req_info->param_bag_handle))
        {
            (void)PARAMBAG_API_ParameterBagDestroy(request_info->req_info.mrdvr_req_info->param_bag_handle);
            request_info->req_info.mrdvr_req_info->param_bag_handle = PARAMBAG_INVALID_HANDLE;
        }

        (void)MDM_CTRL_UnlockRMDRequestInfoMutex();

        /*
         * If Navigator Notification Type is NOT_OK or EMPTY, then pass
         * INVALID_HANLDE to the Client(Appl)
         */
        if((NAV_BROWSE_NOT_OK == ntfy_type) || (NAV_BROWSE_EMPTY == ntfy_type))
        {
            api_response.status             = API_MDM_STATUS_NOT_OK;
            api_response.response_handle    = API_MDM_INVALID_HANDLE;

            /* Copy Error Response */
            /* Pass Error code whatever is given by Navigator. Mapping is done in
               API_MDM_ERROR_ID enum structure */
            error_response.error_id         = (API_MDM_ERROR_ID)upnp_error_code;
            error_response.error_source     = API_MDM_ERROR_SOURCE_HOME_NETWORK;
            error_response.num_descriptions = 0;
            error_response.p_description    = NULL;

            api_response.error_response     = &error_response;
        }
        else if(NAV_BROWSE_OK == ntfy_type)
        {
            api_response.response_handle    = (API_MDM_Response_Handle)nav_browse_resonse->mrdvr_resp_handle;
            api_response.status              = API_MDM_STATUS_OK;
            api_response.error_response      = NULL;
        }

        api_response.request_handle     = request_info->mdm_rmd_request_handle;
        api_response.retrieval_type     = request_info->mdm_ret_type;
        api_response.user_tag           = request_info->user_tag; /* Give back Appl user tag */
        api_response.total              = 1;

        MDM_LOG_INFO1(("Request handle 0x%X Response handle 0x%X User Tag %u "
                        "Status 0x%X retrieval_type 0x%X total_values 0x%X cm_session_handle: 0x%X",
                            api_response.request_handle,
                            api_response.response_handle,
                            api_response.user_tag,
                            api_response.status,
                            api_response.retrieval_type,
                            api_response.total,
                            request_info->cm_session_handle));

        /* Call CacheManager Callback */
        if(callback_usertag->cm_callback_ptr)
        {
            callback_usertag->cm_callback_ptr(
                            callback_usertag->cm_session_handle,
                            0, /* Nothing to pass in Client Source Handle */
                            (uint32_t)MDM_MDA_RESPONSE_TYPE_OK,
                            &api_response,
                            sizeof(API_MDM_NOTIFY_RESPONSE));
        }
        else
        {
            /* Nothing To be Done */
            MDM_LOG_PARAMS(("SUSPECIOUS: cm_callback_ptr is NULL"));
        }
    } while(false);

    /* Free the memory allocated for callback_usertag */
    if(NULL != callback_usertag)
    {
        (void)MDM_CTRL_FreeMemory(callback_usertag);
        callback_usertag = NULL;
    }

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}
/*lint -restore*/

/******************************************************************************
 *  Function Name : MDM_MDA_ClearRequestResponseFromMRDVR
 *****************************************************************************/
 /*!
 *  \brief            This function is used to clear the response data associated
 *                    with a request
 *
 *  \param[in]       client_src_handle   -  Contains response handle
 *
 *  \param[in]        destroy_type       - For Destroy request & Clear the Response
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_MDA_ClearRequestResponseFromMRDVR(
                            uintptr_t                client_src_handle,
                            MDM_MDA_DESTROY_TYPE    destroy_type)

#else
MDM_INT_STATUS MDM_MDA_ClearRequestResponseFromMRDVR(
                            uint32_t                client_src_handle,
                            MDM_MDA_DESTROY_TYPE    destroy_type)
#endif /* ENABLE_LP64_SUPPORT */

{
    MDM_INT_STATUS  mdm_status      = MDM_INT_STATUS_OK;
    NAV_API_STATUS  nav_status      = NAV_STATUS_OK;
    NAVT_STATUS     nav_tool_status =  NAVT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_ClearRequestResponseFromMRDVR");
    MDM_LOG_FN_ENTRY();

    /* Destroy Request Handle */
    if((MDM_MDA_DESTROY_TYPE_REQUEST == destroy_type) ||
       (MDM_MDA_DESTROY_TYPE_BOTH == destroy_type))
    {
        /* Destroy Navigator Browse Session */
        nav_status = NAVIGATOR_API_DestroyBrowse(
                                f_browse_session_handle,
                                (NAV_USER_COOKIE)client_src_handle);
        if(NAV_STATUS_OK != nav_status)
        {
            MDM_LOG_FATAL(("NAVIGATOR_API_DestroyBrowse Failed, navigator_status:[%u]",
                nav_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
    }
    /* Clear Response Handle */
    if((MDM_MDA_DESTROY_TYPE_RESPONSE == destroy_type) ||
       (MDM_MDA_DESTROY_TYPE_BOTH == destroy_type))
    {
        nav_tool_status = NAVTOOLS_API_DestroyRespHandle(
                                (NAVT_ULONG)client_src_handle);
        if(NAVT_STATUS_OK != nav_tool_status)
        {
           MDM_LOG_ERROR(("Failed to Destroy The Response Handle: 0x%X",
                                            client_src_handle));
          mdm_status = MDM_INT_STATUS_NOT_OK;
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_MRDVR_DestroyResponse
 *****************************************************************************/
 /*!
 *  \brief            This function is used to destroy the response data.Required when the 
 *                    user has already destoryed response and response is in midaway.
 *
 *  \param[in]        response_handle   -  Contains response handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_MRDVR_DestroyResponse(uint32_t response_handle)
{
    MDM_INT_STATUS  mdm_status = MDM_INT_STATUS_OK;
    NAV_API_STATUS  nav_status = NAV_STATUS_OK;
   
    MDM_DECLARE_FUNCTION("MDM_MDA_MRDVR_DestroyResponse");
    MDM_LOG_FN_ENTRY();

    nav_status = NAVTOOLS_API_DestroyRespHandle(
                                        (NAVT_ULONG)response_handle);
    if(NAVT_STATUS_OK != nav_status)
    {
        MDM_LOG_ERROR(("Failed to Destroy The Response Handle: 0x%X status:0x%x",
                                            response_handle,nav_status));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }
    
    MDM_LOG_FN_EXIT(mdm_status);
    return mdm_status;
}

