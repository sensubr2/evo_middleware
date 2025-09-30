/*******************************************************************************
 *  Copyright (c) NDS Limited 2011-2012
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  CISCO and may not be used except in accordance with the terms
 *  of the license that you have entered into with NDS Limited.
 *  Use of this material without an express license from NDS Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 ********************************************************************************
 *
*  Project Name                 : MDM
*  Task/Module Name             : Application Programming Interface (API)
*  File Name                    : dp_mdm.h
*  Author                       :
*  Originated                   :
 *
 *******************************************************************************/

#ifndef __DP_RMD_INTERNAL_H__
#define _DP_RMD_INTERNAL_H_

/* 4K IPMC added */
#include "cmdc_api_pb.h"

/* Component Name for Diag Logs */
#define DP_RMD_COMPONENT_NAME          ("RMD")
/*! ======================================================*/
/*  =============ENUMERATIONS ----RICHUI==================*/
/*  ======================================================*/

/*!
  *   Service Type
 */
typedef enum _DP_RMD_SERVICE_TYPE_
{
    DP_RMD_SERVICE_TYPE_UNDEF                              = 0x00U,

    DP_RMD_SERVICE_TYPE_DIGITAL_TV                         = 0x01U,
    DP_RMD_SERVICE_TYPE_DIGITAL_RADIO                      = 0x02U,
    DP_RMD_SERVICE_TYPE_TELETEXT                           = 0x03U,
    DP_RMD_SERVICE_TYPE_NVOD_REF                           = 0x04U,
    DP_RMD_SERVICE_TYPE_NVOD_TIME_SHIFTED                  = 0x05U,
    DP_RMD_SERVICE_TYPE_MOSAIC                             = 0x06U,
    DP_RMD_SERVICE_TYPE_PAL_CODED                          = 0x07U,
    DP_RMD_SERVICE_TYPE_SECAM_CODED                        = 0x08U,
    DP_RMD_SERVICE_TYPE_D2_MAC                             = 0x09U,
    DP_RMD_SERVICE_TYPE_FM_RADIO                           = 0x0AU,
    DP_RMD_SERVICE_TYPE_NTSC_CODED                         = 0x0BU,
    DP_RMD_SERVICE_TYPE_DATA_BROADCAST                     = 0x0CU,

    DP_RMD_SERVICE_TYPE_RCS_MAP                            = 0x0EU,
    DP_RMD_SERVICE_TYPE_RCS_FLS                            = 0x0FU,
    DP_RMD_SERVICE_TYPE_DVB_MHP                            = 0x10U,
    DP_RMD_SERVICE_TYPE_MPEG2_HD_DIGITAL_TV                = 0x11U,

    DP_RMD_SERVICE_TYPE_AVC_SD_DIGITAL_TV                  = 0x16U,
    DP_RMD_SERVICE_TYPE_AVC_SD_NVOD_TIME_SHIFT             = 0x17U,
    DP_RMD_SERVICE_TYPE_AVC_SD_NVOD_REFERENCE              = 0x18U,

    DP_RMD_SERVICE_TYPE_AVC_HD_DIGITAL_TV                  = 0x19U,
    DP_RMD_SERVICE_TYPE_AVC_HD_NVOD_TIME_SHIFTED           = 0x1AU,
    DP_RMD_SERVICE_TYPE_AVC_HD_NVOD_REFERENCE              = 0x1BU,
    DP_RMD_SERVICE_TYPE_3D_DIGITAL_TV                      = 0x1CU,
    DP_RMD_SERVICE_TYPE_3D_NVOD_TIME_SHIFT                 = 0x1DU,
    DP_RMD_SERVICE_TYPE_3D_NVOD_REFERENCE                  = 0x1EU,

    DP_RMD_SERVICE_TYPE_PURE_INTERACTIVE                   = 0x82U,

    DP_RMD_SERVICE_TYPE_RECORDABLE_INTERACTIVE             = 0x92U,

    DP_RMD_SERVICE_TYPE_BROADCASTER_DOWNLOAD               = 0xC6U,

    DP_RMD_SERVICE_TYPE_MULTIFEED_TYPE_1                   = 0xD3U,

    DP_RMD_SERVICE_TYPE_MULTIFEED_TYPE_2                   = 0xD4U,

    DP_RMD_SERVICE_TYPE_LAST                               = 0xFFFFFFFFU
} DP_RMD_SERVICE_TYPE;

/*!
 *  Reminder State of an event
 */
typedef enum _DP_RMD_REMINDER_STATE_
{
    DP_RMD_REMINDER_STATE_UNDEF,                   /*!< @brief Undefined reminder state */

    DP_RMD_REMINDER_STATE_SCHEDULED_FOR_REMINDER,  /*!< @brief Booked for reminder */
    DP_RMD_REMINDER_STATE_REMINDER_TRIGGERED,      /*!< @brief Reminder has been initiated */
    DP_RMD_REMINDER_STATE_REMINDER_ENDED,          /*!< @brief Reminder Ended */

    DP_RMD_REMINDER_STATE_LAST                     /*!< @brief Last reminder state*/
} DP_RMD_REMINDER_STATE;


/*!
 *  PDL Download Status
 */
typedef enum _DP_RMD_DOWNLOAD_STATUS_
{
    DP_RMD_DOWNLOAD_STATUS_UNDEF,                  /*!< @brief Undefined download status */

    DP_RMD_DOWNLOAD_STATUS_SCHEDULED,              /*!< @brief booked for download */
    DP_RMD_DOWNLOAD_STATUS_STARTING,               /*!< @brief download started */
    DP_RMD_DOWNLOAD_STATUS_DOWNLOADING,            /*!< @brief download in progress */
    DP_RMD_DOWNLOAD_STATUS_STOPPING,               /*!< @brief Download is Ending */
    DP_RMD_DOWNLOAD_STATUS_ENDED,                  /*!< @brief Download has ended */
    DP_RMD_DOWNLOAD_STATUS_SUSPENDED,              /*!< @brief Temporarily Suspended */
    DP_RMD_DOWNLOAD_STATUS_FAILED,                 /*!< @brief Download Failed */

    DP_RMD_DOWNLOAD_STATUS_LAST                    /*!< @brief Last download status */
} DP_RMD_DOWNLOAD_STATUS;

/*
 * Configuration type of the request
*/
typedef enum _DP_RMD_REQUEST_CONFIG_TYPE_
{
   DP_RMD_REQUEST_CONFIG_TYPE_UNDEF         = -1,    /*!<  Undefined value */
   DP_RMD_REQUEST_CONFIG_TYPE_PARAM_DETAILS = 0U,    /*!< Parameter type of struct DP_RMD_REQUEST_CONFIG_PARAMS */
   DP_RMD_REQUEST_CONFIG_TYPE_LAST          = 8U     /*!<  Last value */
} DP_RMD_REQUEST_CONFIG_TYPE;


/*!======================================================*/
/*    ENUMERATIONS --END [RICHUI]                        */
/* ======================================================*/

/*!
  *  loactor type -
  */
typedef enum  _DP_RMD_LOCATOR_TYPE_
{
    DP_RMD_LOC_TYPE_START              = 0U, /*!< Undefined Value */
    DP_RMD_LOC_TYPE_CONTENT_IDENTIFIER = 1U,
    DP_RMD_LOC_TYPE_LAST               = 32U /*!< Last value */
} DP_RMD_LOCATOR_TYPE;


/*********************************************************************************/
/*                                  ENUMERATIONS --END [THUMBNAIL/CHANNEL LOGO]  */
/*********************************************************************************/

/*!===========================================================*/
/* ====================STRUCTURES -- [RICHUI==================*/
/* ===========================================================*/

typedef struct _DP_METADATA_EXTENDED_INT_
{
    ULONG                               program_id;
    DP_RMD_AWARDS_LIST                  awards_info;
    DP_RMD_CRITIC_REVIEWS               critics_review;
    DP_RMD_KEYWORD_LIST                 keywords;
    DP_RMD_AUDIO_LANG_LIST              audio_lang;
    DP_RMD_SUBTITLE_LANG_LIST           subtitle_lang;
    DVB_EVENT_REF                       dvb_event_ref;
    EXTENDED_CONTENT_DATA               extended_content_data;
    DP_RMD_BASE_CONTENT_DATA            base_content_data;
    DP_RMD_CREDIT_LIST                  credit_list;
    DP_RMD_MEDIA_LIST                   credit_media_list;
    DP_RMD_CONTENT_GENRE_DETAILS        content_genre;
    DP_RMD_CONTENT_INSTANCE_DELIVERY    content_instance;
    DP_RMD_64BIT_UINT                   id_expiry; /* Series id & content id Expiry */
    DP_RMD_RELATED_MATERIAL_DETAILS     material;
    DP_RMD_CONTENT_DRM_FLAGS            content_drm_flags;
    DP_RMD_OFFER_DRM_FLAGS              offer_drm_flags;
    DP_RMD_EXTENDED_DESCRIPTION         extended_desc_data;
    DP_RMD_BOOKING_DETAILS              booking_details;
    DP_RMD_RECORD_DETAILS               record_details;
    DP_RMD_PURCHASE_INFO_DETAILS        purchase_info;
    BOOLEAN                             is_subtHOH_avail;
} DP_METADATA_EXTENDED_INT;


/*!
 *  PCDB properties
 */
typedef struct _DP_RMD_PVR_REQUEST_INFO_
{
    UBYTE   content_identifier[DP_RMD_MAX_IDENTIFIER_LENGTH];
    ULONG   program_id;
}DP_RMD_PVR_REQUEST_INFO;


/***********************************************************************
                               STRUCTURES --END [RICHUI]
************************************************************************/

/************************************************************************/
/******************* STRUCTURES -- [THUMBNAIL/CHANNEL LOGO] *************/
/************************************************************************/

/*!
  *  contentidentifier holding the type,source,id and inst id.
  *
  */

typedef struct _DP_RMD_CONTENT_IDENTIFIER_
{
    UBYTE   content_id[DP_RMD_MAX_IDENTIFIER_LENGTH];
} DP_RMD_CONTENT_IDENTIFIER;


/*!
  *  locator type.
  *
  */
typedef struct _DP_RMD_LOCATOR_
{
    DP_RMD_LOCATOR_TYPE locator_type;
    union
    {
        DP_RMD_CONTENT_IDENTIFIER content;
    } type;
} DP_RMD_LOCATOR;

/*!
  *  size and Data for the locator type
  *
  */
typedef struct _DP_RMD_DATA_INFO_
{
    DP_RMD_LOCATOR         locator_details;
    ULONG                  size;
    UBYTE                 *data;
} DP_RMD_DATA_INFO;

/*!
  *  Payload to passed for the event MDM_API_EVENT_DATA _ACQUIRED
  *
  */
typedef struct _DP_RMD_PL_DATA_ACQUIRED_
{
    DP_RMD_DATA_INFO *  data_info;
    USHORT              num_locators;
} DP_RMD_PL_DATA_ACQUIRED;

/*!
  *  Typedef has done because we want to use the same elements
  *  which are present in DP_RMD_PL_DATA_ACQUIRED. But name of
  *  this structure denoting that this will be used for ASYNC
  *  data retrieval. So we are doing typedef of same structure
  *  with different name which can be used for SYNC. so if there
  *  is any change in DP_RMD_PL_DATA_ACQUIRED, then the
  *  DP_RMD_METADATA_INFO has to be revisited
  */
typedef DP_RMD_PL_DATA_ACQUIRED DP_RMD_METADATA_INFO;

/*!
 *   Responce info Node with result
 */
typedef struct _DP_RMD_RESULT_INFO_NODE_
{
    struct _DP_RMD_RESULT_INFO_NODE_    *next;                  /* Pointer to the Next result data Node */
    DP_RMD_Response_Handle              mdm_response_handle; /* Response session handle */
    DP_RMD_Request_Handle               request_handle; /* Request handle to get request info*/
    DP_RMD_Object_Handle                agent_response_handle; /* CMDC/PVR object handle */
    DP_RMD_RETRIEVAL_SOURCE             retrieval_source;
    ULONG                               num_of_rows;
    void *                              data;
}DP_RMD_RESULT_INFO_NODE;


/*!
 *    This is callback which tells the application that response is received from Server
 * @param - response A pointer to the response structure
 *    @warning - DONOT CALL ANY MDM API's IN THE CALLBACK CONTEXT
 *    @note - MINIMAL OPERATIONS IN CALLBACK CONTEXT
 */
typedef void(*DP_MdmResponseListenerClbk)(_in_ void *request,_in_ DP_RMD_RESULT_INFO_NODE *response, _in_ STATUS status);

#define DP_RMD_MRDVR_OFFSET                     1000U

#define DP_RMD_MAX_METADATA_ARRAY_INDEX         4U

#define DP_RMD_MRDVR_ARRAY_INDEX_OFFSET         2U

#define DP_RMD_MRDVR_MAP_OFFSET                 64U

#define DP_RMD_BITS_IN_UINT                     32U


/*
 * MetaData Set Info Structure
 */
typedef struct _DP_RMD_METADATA_INFO_NODE_
{
    struct _DP_RMD_METADATA_INFO_NODE_ * next;                  /* Pointer to the Next MetaData Info Node */
    DP_RMD_RETRIEVAL_SOURCE              mdm_ret_src;            /* Input source Configuration */
    DP_RMD_MetadataSet_Handle            metadata_handle;        /* Handle To the Metadata Set Created */
    DP_RMD_PropertyCollection_Handle     property_collection_handle; /* Handle To hold the property collection */
    ULONG                                metadata_property_list[DP_RMD_MAX_METADATA_ARRAY_INDEX]; /* MetaData Properties Given by the Client/App */
    ULONG                                num_of_metadata_properties; /* No. MetaData of Properties */
} DP_RMD_METADATA_INFO_NODE;


/*!
  *   Configuration params for setting up the data request
  */
typedef struct _DP_RMD_REQUEST_CONFIG_PARAMS_
{
    DP_RMD_RETRIEVAL_TYPE       retrieval_type;      /*! what sort of request: maps to the field set in the outgoing request  */
    DP_RMD_RETRIEVAL_SOURCE     retrieval_source;    /*! Input source Configuration */
    DP_RMD_METADATA_INFO_NODE * metadata_node;      /*! Handle To the Metadata Set Created */
    uint8_t *                   p_dataset_id;       /*! Null-terminated string: In case Client already knows the property set ID - NULL for invalid */
    DP_RMD_UserTag              user_tag;            /*! Client user tag */
    DP_MdmResponseListenerClbk  res_callback;        /*! callback to invoke when the request is complete OR response is received */
    /* 4K IPMC added below callback */
    CMDC_API_ResponseListenerCb my_cmdc_callback;
} DP_RMD_REQUEST_CONFIG_PARAMS;

/*!
  *   Configuration params info
  */
typedef struct _DP_RMD_REQUEST_CONFIG_PARAMS_INFO_
{
   DP_RMD_REQUEST_CONFIG_TYPE config_type;
   union
   {
      DP_RMD_REQUEST_CONFIG_PARAMS request_params;    /* of type DP_RMD_REQUEST_CONFIG_TYPE_PARAM_DETAILS */
   } config_details;
} DP_RMD_REQUEST_CONFIG_PARAMS_INFO;


/*!
 *   Request info Node with data request properties
 */
typedef struct _DP_RMD_REQUEST_INFO_NODE_
{
    struct _DP_RMD_REQUEST_INFO_NODE_   *next;                  /* Pointer to the Next request data Node */
    DP_RMD_Request_Handle               request_handle;
    DP_RMD_Response_Handle              response_handle;
    DP_RMD_Response_Handle              agent_request_handle;    /* request handle of cmdc/pvr.. */
    DP_RMD_REQUEST_CONFIG_PARAMS_INFO   config_params;
    USHORT                              num_of_filters;
    USHORT                              request_state; /* DP_RMD_REQUEST_STATUS */
    DP_RMD_FILTER_CONFIG_PARAMS         *filter_params;
    DP_RMD_RETRIEVAL_SOURCE             retrieval_source;
    union {
        DP_RMD_PVR_REQUEST_INFO         pvr_req_params;
    }agent_req_info;
}DP_RMD_REQUEST_INFO_NODE;


/*!
 *   MDM session management
 */
typedef struct _DP_RMD_SESSION_INFO_
{
    DP_RMD_METADATA_INFO_NODE *     metadata_head;
    DP_RMD_REQUEST_INFO_NODE *      request_head;
    DP_RMD_RESULT_INFO_NODE *       result_head;
} DP_RMD_SESSION_INFO;

/********************************************************************************/
/*                                  STRUCTURES --END [THUMBNAIL/CHANNEL LOGO]   */
/********************************************************************************/


/*****************************************************************************
*
* Function Name :   MDM_PKR_Handler
* Description   :   Handler to process query from PKR task.
*
* Parameters    :   ULONG event - Notification event to be handled
*                   void *payload - DP_PKR_PAYLOAD to process the query
*                   payload_length - payload length
*
* Returns       :   STATUS
*
*****************************************************************************/
void MDM_PKR_Handler(
                _in_ uint32_t       event,
                _in_ const void *   payload,
                _in_ uint32_t       payload_length);


#endif /* __DP_RMD_INTERNAL_H__ */

