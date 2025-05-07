/*****************************************************************************
*  Copyright (c) 2012  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  Core
*  Task/Module Name    :  System
*  File Name           :  api_upnp.h
*  Author              :  Madhusudhan Nagaraju
*  Originated          :  20/02/2012
*
*  Description         :  Header file for the UPNP interfaces
*
******************************************************************************/

#ifndef API_UPNP_HEADER
#define API_UPNP_HEADER

#include "systemstring.h"

/**************
 *  Defines   *
 **************/
/*! \ingroup apiupnp_defines
 * @{
 */
/*! \brief Request Action ID's for Destroy and Update Object */
#define CDS_ACTION_DESTROY_CATALOG_OBJECT       (0x0001u)
#define CDS_ACTION_UPDATE_CATALOG_OBJECT        (0x0002u)
#define CDS_ACTION_SK_DESTROY_CATALOG_OBJECT    (0x0003u)
#define CDS_ACTION_SK_UPDATE_CATALOG_OBJECT		(0x0004u)
#define CDS_ACTION_TFM_TRANSCODE_OBJECT         (0x0005u)
#define CDS_ACTION_TFM_CANCEL_TRANSCODE_OBJECT  (0x0006u)
#define CDS_ACTION_TFM_GET_TRANSCODE_POSITION   (0x0007u)
#define CDS_ACTION_TFM_SET_TRANSCODE_POSITION   (0x0008u)
#define CDS_ACTION_DELETE_RESOURCE              (0x0009u)
#define CDS_ACTION_UPDATE_FRIENDLY_NAME         (0x000Au)
#define CDS_ACTION_SET_PLAYBACK_PIN             (0x000Bu)
#define CDS_ACTION_GET_OFFER_DETAILS            (0x000Cu)
#define CDS_ACTION_GET_DEVICE_INFORMATION       (0x000Du)

/*! \brief Response Action ID for Destroy and Update Object */
#define CDS_ACTION_REPLY   (0x0001u)

/*! \brief Property Id's used in the update object property descriptors */
#define CDS_UPDATE_PROP_EVENT_NAME                  (0x01u)
#define CDS_UPDATE_PROP_BOOKING_TYPE                (0x02u)
#define CDS_UPDATE_PROP_LAST_PLAYBACK_POSITION      (0x03u)
#define CDS_UPDATE_PROP_PLAYBACK_STATUS             (0x04u)
#define CDS_UPDATE_PROP_BOOKING_KEEP_STATUS         (0x05u)
#define CDS_UPDATE_PROP_VIEWED_STATUS               (0x06u)
#define CDS_UPDATE_PROP_FULLY_VIEWED_STATUS         (0x07u)
#define CDS_UPDATE_PROP_SIGNUP_BOOKING_SAVE         (0x08u) /* CQ: 01724301 */
#define CDS_UPDATE_PROP_VIEWED_REPORTED             (0x09u)


/*! \brief Booking type values that can be used in the Booking type descriptor */
#define BOOKING_TYPE_EXPLICIT       (0x00000001)
#define BOOKING_TYPE_RECURRING      (0x00000002)
#define BOOKING_TYPE_PUSH           (0x00000004)
#define BOOKING_TYPE_PULL           (0x00000008)
#define BOOKING_TYPE_REMBOOK        (0x00000080)
#define BOOKING_TYPE_SERIES         (0x00000100)
#define BOOKING_TYPE_FIND           (0x00000200)
#define BOOKING_TYPE_OPTIONAL       (0x00000400)
#define BOOKING_TYPE_PROMO          (0x00000800)

/*! \brief Playback Status values that can be used in the Playback status descriptor */
#define PLAYBACK_IN_PROGRESS (0)
#define PLAYBACK_NOT_IN_PROGRESS (1)

/*! \brief Booking Keep values that can be used in the Booking Keep descriptor */
#define BOOKING_KEEP_INACTIVE  (0)
#define BOOKING_KEEP_ACTIVE    (1)

/*! \brief Error codes used in action reply descriptor */
#define ACTION_SUCCESS          (0u)
#define ACTION_FAILED           (1u)
#define NO_SUCH_RESOURCE        (2u)
#define RESOURCE_ACCESS_DENIED  (3u)
#define RESTRICTED_OBJECT       (4u) /* CQ 1262685 */
#define PIN_VALIDATION_FAILED   (5u) /* security key validation failed */

/* CDS Error Codes for Transcoding */
#define INVALID_PARAM                 (6u)
#define INVALID_REQUEST               (7u)
#define QUEUE_FULL                    (8u)
#define BUSY_ERROR                    (9u)
#define MAX_BOOKING_LIMIT_REACHED     (10u)
#define CANNOT_PROCESS_THE_REQUEST    (11u)
#define TIME_NOT_AVAILABLE            (12u)
#define AWAITING_SOURCE_COMPLETION    (13u)

/*! \brief  RCS commands and updates */
#define RCS_COMMAND_SET_MUTE                (1)
#define RCS_COMMAND_SET_VOLUMEDB            (2)
#define RCS_STATUS_SET_RESPONSE             (1)
#define RCS_STATUS_MUTE_UPDATE              (2)
#define RCS_STATUS_VOLUMEDB_UPDATE          (3)
#define RCS_STATUS_VOLUMEDBRANGE_UPDATE     (4)

#define RCS_MASTER_AUDIO_CHANNEL 0
/*! \brief Error codes for RCS*/
#define RCS_ACTION_NOT_ALLOWED 201
#define RCS_ACTION_FAILED 202

/* \brief Avt Command descriptor tags. */
#define UMR_AVT_COMMAND_START_PLAY                (1)
#define UMR_AVT_COMMAND_PLAY_SPEED                (2)
#define UMR_AVT_COMMAND_PLAY_JUMP                 (3)
#define UMR_AVT_COMMAND_STOP                      (4)
#define UMR_AVT_COMMAND_GET_MEDIA_INFO            (5)/* CQ 1279319 */

/* \brief Response Status Update descritor tags. */
#define UMR_AVT_RESP_COMMAND_ACCEPTANCE             (1)
#define UMR_AVT_RESP_PLAY_STOPPED                   (2)
#define UMR_AVT_RESP_PLAY_STARTED                   (3)
#define UMR_AVT_RESP_PLAY_SPEED                     (4)
#define UMR_AVT_RESP_SIGNAL_STATE                   (5)
#define UMR_AVT_RESP_END_OF_FILE_REACHED            (6)
#define UMR_AVT_RESP_BEGINNING_OF_FILE_REACHED      (7)
#define UMR_AVT_RESP_POSITION_CHANGED               (8)
#define UMR_AVT_RESP_GET_MEDIA_INFO                 (9)/* CQ 1279319 */
#define UMR_AVT_RESP_USER_PIN_STATUS                (10)/* CQ:01475908 */
#define UMR_AVT_RESP_AVT_CONTENT_EXPIRED            (65)
#define UMR_AVT_RESP_SYSTEM_ERROR                   (66)
/*! @} */

/*CQ2220836: Adding the bitmask for denoting the flags of vx:X_flags property*/
#define UMR_AVT_EVENT_X_FLAG_AUDIO_DD           (0x01)
#define UMR_AVT_EVENT_X_FLAG_AUDIO_DD_PLUS      (0x02)
#define UMR_AVT_EVENT_X_FLAG_ASPECT_RATIO_4BY3  (0x04)
#define UMR_AVT_EVENT_X_FLAG_ASPECT_RATIO_16BY9 (0x08)

/* CQ 1279319 */
/* \brief Property type values to be used in GetMediaInfo response descriptor */
#define UMR_AVT_PROP_CURR_POSITION         (1u) /* Property type used to identify Current playback position */
#define UMR_AVT_PROP_CURR_TRACK_DURATION   (2u) /* Property type used to identify Current duration of the asset */
#define UMR_AVT_PROP_CURR_EVENT_NAME       (3u) /* Property type used to identify the current event name */
#define UMR_AVT_PROP_CURR_CHANNEL_NAME     (4u) /* Property type used to identify the channel name */
#define UMR_AVT_PROP_CURR_EVENT_DESCR      (5u) /* Property type used to identify the event description */
#define UMR_AVT_PROP_CURR_SERV_GENRE       (6u) /* Property type used to identify the service genre */
#define UMR_AVT_PROP_CURR_SERV_TYPE        (7u) /* Property type used to identify the service type */
/*ULive01740557*/
#define UMR_AVT_PROP_CURR_EVENT_ID         (8u) /* Property type used to identify the event id */
#define UMR_AVT_PROP_CURR_PDL_ASSET_ID     (9u) /* Property type used to identify the PDL asset ID  */
#define UMR_AVT_PROP_CURR_PDL_CATALOG_ID   (10u) /* Property type used to identify the PDL catalog ID  */
#define UMR_AVT_PROP_CURR_PDL_GROUP_ID     (11u) /* Property type used to identify the PDL group ID  */
#define UMR_AVT_PROP_CURR_EVENT_X_FLAGS    (12u) /* Property type used to identify the event x_flags  */


/* Ulive01469727 */
/* \brief Property type used in Start Play descriptor for external URI type */
#define UMR_AVT_PROP_DC_TITLE               (1u)  /* Will have the dc:title CDS property */
#define UMR_AVT_PROP_UPNP_CLASS             (2u)  /* Will have the upnp:class CDS property */
#define UMR_AVT_PROP_RES_PROTOCOL_INFO      (3u)  /* Will have the res@protocolInfo CDS property */


/* CQ 1280034 The below macro values are taken from UPnP Device Architecture 1.1 */
/*! \brief Maximum size of the Friendle Name property value that can be used with
           UPNP_DEVICE_PROPERTY_FRIENDLY_NAME */
#define MAX_UPNP_DEVICE_FRIENDLY_NAME_SIZE (63u)

/*! \brief Maximum buffer size for the property value that can be used when setting
           the device property UPNP_DEVICE_PROPERTY_FRIENDLY_NAME */
#define MAX_UPNP_DEVICE_FRIENDLY_NAME_BUF_SIZE (MAX_UPNP_DEVICE_FRIENDLY_NAME_SIZE + 1)

/*! \brief Maximum size for the device type */
#define MAX_UPNP_GET_DEVICE_INFORMATION_TYPE_SIZE (64u)

/*! \brief Maximum size of the manufacturer property value that can be used with
           UPNP_DEVICE_PROPERTY_MANUFACTURER */
#define MAX_UPNP_DEVICE_MANUFACTURER_SIZE (63u)

/*! \brief Maximum buffer size for the property value that can be used when setting
           the device property UPNP_DEVICE_PROPERTY_MANUFACTURER */
#define MAX_UPNP_DEVICE_MANUFACTURER_BUF_SIZE (MAX_UPNP_DEVICE_MANUFACTURER_SIZE + 1)

/*! \brief Maximum size of the modelDescription property value that can be used with
           UPNP_DEVICE_PROPERTY_MANUFACTURER */
#define MAX_UPNP_DEVICE_MODEL_DESC_SIZE (127u)

/*! \brief Maximum buffer size for the property value that can be used when setting
           the device property UPNP_DEVICE_PROPERTY_MANUFACTURER */
#define MAX_UPNP_DEVICE_MODEL_DESC_BUF_SIZE (MAX_UPNP_DEVICE_MODEL_DESC_SIZE + 1)

/*! \brief Maximum size of the modelName property value that can be used with
           UPNP_DEVICE_PROPERTY_MODELNAME */
#define MAX_UPNP_DEVICE_MODEL_NAME_SIZE (31u)

/*! \brief Maximum buffer size for the property value that can be used when setting
           the device property UPNP_DEVICE_PROPERTY_MODELNAME */
#define MAX_UPNP_DEVICE_MODEL_NAME_BUF_SIZE (MAX_UPNP_DEVICE_MODEL_NAME_SIZE + 1)

/*! \brief Maximum size of the modelNumber property value that can be used with
           UPNP_DEVICE_PROPERTY_MODEL_NUMBER */
#define MAX_UPNP_DEVICE_MODEL_NUMBER_SIZE (31u)

/*! \brief Maximum buffer size for the property value that can be used when setting
           the device property UPNP_DEVICE_PROPERTY_MODEL_NUMBER */
#define MAX_UPNP_DEVICE_MODEL_NUMBER_BUF_SIZE (MAX_UPNP_DEVICE_MODEL_NUMBER_SIZE + 1)

/*! \brief Maximum size for the UDN string */
#define MAX_UPNP_DEVICE_UDN_SIZE        (255u)

/*! \brief Maximum size for the UDN buffer*/
#define MAX_UPNP_DEVICE_UDN_BUF_SIZE    (MAX_UPNP_DEVICE_UDN_SIZE + 1)

/*************
 * Datatypes *
 ************/
/*! \ingroup apiupnp_structs
 * @{
 */
/*! \brief  Transport Types for AVT actions and responses. */
typedef enum _UMR_AVT_TRANSPORT_TYPE_
{
    UMR_AVT_TRANSPORT_TYPE_LIVE = 0,
    UMR_AVT_TRANSPORT_TYPE_RECORDED = 1,
    UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK = 2,
    UMR_AVT_TRANSPORT_TYPE_RB = 3,
    UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI = 4 /* Ulive01469727 */
}UMR_AVT_TRANSPORT_TYPE;

/*! \brief  Transport errors for AVT command actions. */
typedef enum _UMR_AVT_TRANSPORT_ERROR_
{
    AVT_ERROR_NO_ERROR                 = 0, /* No error */
    AVT_ERROR_CONTENT_NOT_FOUND        = 101,/* Content not found */
    AVT_ERROR_TRANSPORT_LOCKED         = 102, /* transport locked */
    AVT_ERROR_ACTION_NOT_ALLOWED       = 103, /* action not allowed */
    AVT_ERROR_INFO_NOT_AVAILABLE       = 104, /* information unavailable */
    AVT_ERROR_CA_FAILURE               = 105, /* Content presentation has been blocked due to insufficient subscriber entitlements */
    AVT_ERROR_SIGNAL                   = 106, /* No broadcast signal */
    AVT_ERROR_STREAM                   = 107, /* No viable media components in broadcast signal */
    AVT_ERROR_STREAMING                = 108, /* Error receiving streamed content */
    AVT_ERROR_SERVERRESOURCE           = 109, /* Insufficient resources on the UPnP server to stream content */
    AVT_ERROR_SERVER                   = 110, /* UPnP server cannot be contacted */
    AVT_ERROR_INVALID_SEEK_TARGET      = 111, /* Invalid seek target */
    AVT_ERROR_SYSTEM_BUSY              = 112, /* System busy */
    AVT_ERROR_SERVER_NOT_AVAILABLE     = 113, /* server not available */
    AVT_ERROR_SERVER_NOT_REACHABLE     = 114, /* server not reachable due to network issue */
    AVT_ERROR_CARD_NOT_CONFIGURED      = 115, /* card not configured */
    AVT_ERROR_UNSPECIFIED              = 199 /* unspecified error, last value */
} UMR_AVT_TRANSPORT_ERROR;

/*! \brief Enum used for CDS property update.*/
typedef enum _ums_pvr_mode
{
    UMS_PVR_MODE_LIVE = 0,
    UMS_PVR_MODE_PDL,
    UMS_PVR_MODE_PVR,
    UMS_PVR_MODE_LAST
}UMS_PVR_MODE;

/*! \brief Enum used for CDS property update.*/
typedef enum _ums_cds_update
{
    UMS_CDS_UPDATE_PVR_MODE = 1, /* PVR mode - LIVE/PDL/PVR */
    UMS_CDS_UPDATE_LAST
}UMS_CDS_UPDATE;


/* CQ:01475908: Companion Device Pin Handling */
/*! \brief  PIN status values. */
#define UMR_AVT_USER_PIN_REQUIRED               (1)
#define UMR_AVT_USER_PIN_CORRECT                (2)
#define UMR_AVT_USER_PIN_INCORRECT              (3)
#define UMR_AVT_USER_PIN_BLOCKED                (4)
#define UMR_AVT_USER_PIN_CLEAR                  (5) /* used for edge cases like removing
                                                    pin entry pop-up from the screen */

/*! \brief  CA condition values. */
#define UMR_AVT_NO_CA_CONDITION                 (0)
#define UMR_AVT_SERVICE_BLOCKED                 (1)
#define UMR_AVT_EXCEEDED_EVENT_RATING           (2)
#define UMR_AVT_EVENT_IS_LOCKED                 (3)/* reserved */

/*! \brief Structure used as the payload for the event  EV_UMS_CDS_ACTION_REQUEST */
typedef struct pl_cds_action_request
{
    UBYTE *desc_buffer;
}PL_CDS_ACTION_REQUEST;

/*! \brief Structure used as the payload for the event  EV_RCS_COMMAND */
typedef struct _pl_rcs_command

{
    UBYTE *desc;
} PL_RCS_COMMAND;

/*! \brief Structure used as the payload for the event  EV_AVT_COMMAND */
typedef struct _pl_umr_avt_command
{
    UBYTE *desc;
} PL_UMR_AVT_COMMAND;
/*! @} */


typedef enum tagUPnPServices
{
     UPNP_SERVICES_MEDIASERVER_CDS = 0x0001, /* Content Directory Service*/
     UPNP_SERVICES_MEDIASERVER_SRS = 0x0002, /* Scheduled Record Service*/
     UPNP_SERVICES_MEDIASERVER_AVT = 0x0004, /* AV Transport*/
     UPNP_SERVICES_MEDIASERVER_CM   = 0x0008, /* Connection Manager*/
     UPNP_SERVICES_MEDIARENDERER_RCS = 0x0010, /*Rendering control service*/
     UPNP_SERVICES_MEDIARENDERER_AVT = 0x0020, /* AV Transport*/
     UPNP_SERVICES_MEDIARENDERER_CM  = 0x0040,/* Connection Manager*/
     UPNP_SERVICES_REMOTE_UI_MANAGER_RUI = 0x0080,/* Remote UI service*/
     UPNP_SERVICES_VSOAPI_DEVICE = 0x0100,/* VSOAPI DEVICE*/
     UPNP_SERVICES_DIAL_DEVICE  = 0x0200,/* DIAL protocol is to discover and launch app from companion devices */
     UPNP_SERVICES_ALL_SERVICES = 0x0FFF /* all of the above*/
}UPNP_SERVICES;
/*! \brief enum used as the UPNP_DEVICE_PROPERTY  in #UPNP_SET_PROPERTY */
typedef enum _upnp_device_property
{
    UPNP_DEVICE_PROPERTY_INT_INVALID_LOW,
    UPNP_DEVICE_PROPERTY_INT_INVALID_HIGH,

    UPNP_DEVICE_PROPERTY_STRING_INVALID_LOW,
    UPNP_DEVICE_PROPERTY_STRING_INVALID_HIGH,

    UPNP_DEVICE_PROPERTY_SYSTEM_STRING_INVALID_LOW,
    UPNP_DEVICE_PROPERTY_CISCO_DEVICE_ID,  
    UPNP_DEVICE_PROPERTY_VIDEOSCAPE_URL, 
    UPNP_DEVICE_PROPERTY_FRIENDLY_NAME,  /* Friendly Name for Device */
    UPNP_DEVICE_PROPERTY_MODELDESC,      /* Model Description for Device */
    UPNP_DEVICE_PROPERTY_MODELNAME,      /* Model name for Device */
    UPNP_DEVICE_PROPERTY_MANUFACTURER,   /* Manufacturer of Device */
    UPNP_DEVICE_PROPERTY_MODEL_NUMBER,   /* CQ 1280034 : Model Number of Device */
    UPNP_DEVICE_PROPERTY_PORT_NUMBER,    /* CQ 1742285 : Port number for establishing SAC4 communication. */
    UPNP_DEVICE_PROPERTY_DRM_IDENTITY,   /* CQ 1742285 : DRM Device ID of Device */
    UPNP_DEVICE_PROPERTY_MODEL_IDENTITY, /* CQ 2069644 : Cisco specific Model number */
    UPNP_DEVICE_PROPERTY_HOUSEHOLD_TOKEN,/* CQ 2069644 : DRM domain household ID */
    UPNP_DEVICE_PROPERTY_STB_FEATURE_LIST,
    UPNP_DEVICE_PROPERTY_SC_ID,
    UPNP_DEVICE_PROPERTY_HOUSEHOLD_ID,
    UPNP_DEVICE_PROPERTY_SYSTEM_STRING_INVALID_HIGH,

    UPNP_DEVICE_PROPERTY_AGGREGATE_INVALID_LOW,
    UPNP_DEVICE_PROPERTY_SERVER_HEADER,
    UPNP_DEVICE_PROPERTY_CLIENT_FILTERS,
    UPNP_DEVICE_PROPERTY_AGGREGATE_INVALID_HIGH
}UPNP_DEVICE_PROPERTY;

/*! \brief  structure will be used to set the values to property which have multiple values  */
typedef struct _upnp_multivalued_property
{
    USHORT    number_of_values;  /* number of values set fo property */
    SYSTEMSTRING_Handle *str_handles;      /* string handles array to be set with SSM_UPNP */
}UPNP_MULTIVALUED_PROPERTY;

/*! \brief  structure type of string data  */
typedef struct _upnp_string_data
{
    ULONG    string_len;  /* length of the string to be sent, NULL character also should be included in count */
    UBYTE   *string;      /* string to be sent */
}UPNP_STRING_DATA;

/*! \brief  structure type of data  */
typedef struct _upnp_aggregate_data
{
    ULONG data_len;  /* length of above data */
    void  *data;        /* can be any type of data */
}UPNP_AGGREGATE_DATA;

/*! \brief  structure for upnp_set_property */
typedef struct _upnp_set_property
{
    UPNP_DEVICE_PROPERTY type;     /* type of device property */
    union
    {
        ULONG int_value;           /* if integer value to be set */
        SYSTEMSTRING_Handle str_handle; /* system string handle */
        UPNP_STRING_DATA string_data;   /* if string value to be set */
        UPNP_AGGREGATE_DATA aggr_data;  /* if void * value to be set */
    }data;
}UPNP_SET_PROPERTY;


/*CQ01461482*/
/*! \brief  enum for UPNP CP Operation command */
typedef enum _upnp_control_point_operation_command
{
    UPNP_CP_CMD_BG_DISCOVERY_START,  /*Start Discovery*/
    UPNP_CP_CMD_BG_DISCOVERY_STOP,   /*Stop Discovery*/
    UPNP_CP_CMD_SET_BOOKING_SERVER,  /*Set SRS booking server*/
    UPNP_CP_CMD_MAX               /*Threshold Option*/
} UPNP_CP_OPERATION_CMD;

/*! \brief  enum for UPNP CP Operation data type*/
typedef enum _upnp_control_point_operation_datatype
{
    UPNP_CP_OPR_DATA_DEVICE_TYPE,       /*int value*/
    UPNP_CP_OPR_DATA_DISCOVERY_TYPE,  /*int value*/
    UPNP_CP_OPR_DATA_TIMEOUT,           /*int value*/
    UPNP_CP_OPR_DATA_DEVICE_FILTER, /*aggregate data*/
    UPNP_CP_OPR_DATA_SET_BOOKING_SERVER, /*aggregate data*/
    UPNP_CP_OPR_DATA_MAX
} UPNP_CP_OPERATION_DATATYPE;

/*! \brief  Structure for UPNP CP Operation data*/
typedef struct _upnp_control_point_operation_data
{
    UPNP_CP_OPERATION_DATATYPE datatype;

    union
    {
        ULONG int_value;              /* if integer value to be set */
        UPNP_STRING_DATA string_data; /* if string value to be set */
        UPNP_AGGREGATE_DATA aggr_data;/* if void * value to be set */
    }data;

} UPNP_CP_OPERATION_DATA;

/*! \brief  Structure for UPNP CP Operation */
typedef struct _upnp_control_point_operation
{
    UPNP_CP_OPERATION_CMD     operation_cmd;
    UPNP_CP_OPERATION_DATA *  operation_data;
    ULONG                     dataparam_count; /*Data params count*/
} UPNP_CP_OPERATION;

/*! \brief  Structure for UPNP booking server Operation */
typedef struct _upnp_cp_booking_server_data_
{
    UBYTE friendly_name[MAX_UPNP_DEVICE_FRIENDLY_NAME_BUF_SIZE];
    UBYTE device_udn[MAX_UPNP_DEVICE_UDN_BUF_SIZE];
}UPNP_CP_BOOKING_SERVER_DATA;

 /*! \brief  Structure for UPNP status */
typedef enum _UPNP_STATUS_tag_
{
    UPNP_STATUS_UNDEF,
    UPNP_STATUS_RUNNING,
    UPNP_STATUS_STOPPED
} UPNP_STATUS;


/******************************************************************************
*
*  Function Name : UpnpMgrStatusCallBackFn
*
******************************************************************************/
/*!
 *  \brief This Callback function is called in following cases
 *          1)  when UPNP_MGR and IP goes down 
 *          2)  when UPNP_MGR and IP comes up
 *
 *  \param[in] upnp_status - The UPNP_STATUS .
 *
 *  \return #OK on successful execution.
 *  \return Other #NOT_OK value if an error occured.
******************************************************************************/

typedef STATUS (*UpnpMgrStatusCallBackFn)(UPNP_STATUS upnp_readiness_status);


/******************************************************************************
 * Function: APIUpnpFreePayloadBuffer
 ******************************************************************************/
/*!
 *
 * \brief      API which frees the buffer allocated for the payload by UPNP Mgr
 *             This will be called be Application after processing the descriptor
 *             passed as the payload for UPNP events such as CDS , AVT , RCS
 * \param[in]  payload_buffer - Pointer to the payload buffer
 *
 *
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Invalid Parameter passed
 *             NOT_OK - Failure
 ******************************************************************************/
STATUS APIUpnpFreePayloadBuffer(UBYTE* payload_buffer);

/****************************************************************************
 *  Function Name : API_UMR_AVT_UpdateStatus
 ***************************************************************************************/
/*!
 *  \brief        This API is called by application in two scenarios:
 *                1. As soon as the event posted to application is consumed by app:
 *                   to notify the command sent is accepted. Desc passed in to
 *                   realise which command (start play/stop play/speed/jump) is accepted.
 *                2. Once the request is processed, notification is done via this
 *                   api stating the specific response acheived along with the
 *                   descriptor for additional information.
 *
 *  \param[in]     *desc   Specifies info about triplets in case of live or review buffer,
 *                         program id in case of record playback; along with additional
 *                         info such as speed, position.
 *
 *  \return        status OK/ILLEGAL_PARAMETER/ERROR
 *
 **************************************************************************************/
STATUS API_UMR_AVT_UpdateStatus(UBYTE *desc);

/****************************************************************************
 *  Function Name : API_UMR_RCS_UpdateStatus
 ***************************************************************************************/
/*!
 *  \brief        This API is called by application in two scenarios:
 *                1. As soon as the event posted to application is consumed by app:
 *                   to notify the command sent is accepted.
 *                2. Once the request is processed, notification is done via this
 *                   api stating the specific response acheived along with the
 *                   descriptor for additional information.
 *
 *  \param[in]     *desc   information about SET command response / updates for
 *                          mute/ volume
 *  \return        status OK/ILLEGAL_PARAMETER/ERROR
 *
 **************************************************************************************/
STATUS API_UMR_RCS_UpdateStatus(UBYTE *desc);

/******************************************************************************
 * Function: APIUmsCdsSendActionReply
 ******************************************************************************/
/*!
 *
 * \brief      API which handles the response of a Destroy or Update Object Request
 *
 * \param[in]  response_desc - Pointer to the action reply descriptor
 *
 *
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Invalid Parameter passed
 *             NOT_OK - Failure
 ******************************************************************************/
STATUS APIUmsCdsSendActionReply(UBYTE *response_desc);

/******************************************************************************
 * Function: APIUmsCdsUpdatePVRMode
 ******************************************************************************/
 /*!
 *
 * \brief      API updates the PVR mode
 *
 * \param[in]  response_desc - Pointer to the UMS_PVR_MODE
 *
 *
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Invalid Parameter passed
 *             NOT_OK - Failure
 ******************************************************************************/
STATUS APIUmsCdsUpdatePVRMode(UMS_PVR_MODE *ums_pvr_mode);

/******************************************************************************
 * Function: APISetUpnpDeviceProperties
 ******************************************************************************/
/*!
 *
 * \brief      API which is used to set the Device properties such as Device Name.
 *             Friendly name, Model Name etc
 *             These device properties shall be common for all the UPNP devices in the box
 *             The property value must be of max size #MAX_UPNP_DEVICE_PROP_BUFFER_SIZE including NULL character
 * \param[in]  UPNP_SET_PROPERTY property - Structure having the property name and value to be set
 *
 *
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Invalid Parameter passed
 *             NOT_OK - Failure
 *             ILLEGAL_FEATURE - If the feature is not supported.
 ******************************************************************************/
STATUS  APISetUpnpDeviceProperties(UPNP_SET_PROPERTY property);

/******************************************************************************
 * Function: APIControlUPnPServices
 ******************************************************************************/
/*!
 *
 * \brief     This API is used to control the UPNP services that are currently running in the box.
 *            A serice can be either enabled or disabled when required.
 * \param[in]  UPNP_SERVICES enUPnPService - The UPNP service that has to be enabled/disabled
 *                                           This parameter can be OR'ed with multiple bits to perform the
 *                                           requested action on multiple services
 *             BOOLEAN enable_disable_flag - TRUE to enable the services requested in enUPnPService
 *                                           FALSE to disable the services requested in enUPnPService
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Invalid Parameter passed
 *             NOT_OK - Failure
 *             ILLEGAL_FEATURE - If the feature is not supported.
 ******************************************************************************/
STATUS APIControlUPnPServices (UPNP_SERVICES enUPnPService, BOOLEAN enable_disable_flag);

/******************************************************************************
 * Function: APIControlUpnpCPOperation
 ******************************************************************************/
 /*!
 *
 * \brief      This API interface allows caller to control UPNP Control Point
 *             operations through the command passed through given API interface.
 *             In the current use-case API supports following UPnP CP operations:
 *                      -	Device Discovery Start
 *                      -	Device Discovery Stop
 *
 * \param[in]  UPNP_CP_OPERATION*: Pointer to UPnP Client operation params
 *
 *
 * \return     OK       - API argument validation is completed and successfully
 *                        posted event to UPNP Manager Task to handle the given
 *                        UPnP CP Operation command.
 *             NOT_OK   - API Operation failed. Errors can be one of below:
 *                          - Failed to post event to UPNP Manager Task
 *                            (catastrophic scenario should not occur)
 *
 *             INVALID_PARAMETER - Passed invalid arguments in the API
 *
 ******************************************************************************/
STATUS APIControlUpnpCPOperation(UPNP_CP_OPERATION * upnp_cp_opr);/*CQ01461482*/
     
/******************************************************************************
* Function: APIGetUpnpManagerStatus
******************************************************************************/
/*!
*
* \brief     This API interface allows caller to get the UPNP readiness status
*             This API will give upnp readiness status
*
*
* \return     OK       - API argument validation is completed 
*             NOT_OK  - API Operation failed. 
*
*             INVALID_PARAMETER - Passed invalid arguments in the API
*
*             ILLEGAL_FEATURE - If the feature is not supported
******************************************************************************/
STATUS APIGetUpnpManagerStatus(UPNP_STATUS *upnp_readiness_status);

/******************************************************************************
* Function: APIRegisterForUpnpManagerStatus
******************************************************************************/
/*!
*
* \brief     This API interface allows caller to get the UPNP readiness status
*             This API will give UPNP readiness status in the callback
*             
*             callback will be given to client with UPNP_STATUS.
*
*
* \return     OK        - API argument validation is completed and callback is ergistered successfully
*               NOT_OK - API Operation failed. 
*
*             INVALID_PARAMETER - Passed invalid arguments in the API
*
*             ILLEGAL_FEATURE - If the feature is not supported
******************************************************************************/
STATUS APIRegisterForUpnpManagerStatus(UpnpMgrStatusCallBackFn callback_fn); 

#endif

