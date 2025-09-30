/*
    Copyright (c) NDS Limited 2009

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:
    This module has the AV Transport service implementation prototypes.

*************************************************************************/

#ifndef UMR_AVT_SERVICE_H
#define UMR_AVT_SERVICE_H

/*****************************************************************************/
/* Interface specific types                                                  */
/*****************************************************************************/

#define AVT_ERR_NONE                                        (0)
#define AVT_ERR_INVALID_ACTION                              (401)
#define AVT_ERR_ACTION_FAILED                               (501)
#define AVT_ERR_TRANSITION_NOT_AVAILABLE                    (701)
#define AVT_ERR_TRANSPORT_LOCKED                            (705)
#define AVT_ERR_SEEK_MODE_NOT_SUPPORTED                     (710) /* ULive01287782 */
#define AVT_ERR_ILLEGAL_SEEK_TARGET                         (711)
#define AVT_ERR_CONTENT_NOT_FOUND                           (716)
#define AVT_ERR_PLAY_SPEED_NOT_SUPPORTED                    (717)
#define AVT_ERR_INVALID_INSTANCE_ID                         (718)
#define AVT_ERR_CONTENT_EXPIRED                             (720)
#define AVT_ERR_NON_ALLOWED_USE                             (721)
#define AVT_ERR_CA_FAILURE                                  (731)
#define AVT_ERR_INFO_NOT_AVAILABLE                          (732) /* NDS defined error code. */
#define AVT_ERR_CARD_NOT_CONFIGURED                         (817) /* NDS defined error code. */
#define AVT_ERR_SYSTEM_BUSY                                 (819) /* NDS defined error code. */
#define AVT_ERR_SERVER_NOT_AVAILABLE                        (821) /* NDS defined error code. */
#define AVT_ERR_SERVER_NOT_REACHABLE                        (822) /* NDS defined error code. */

#define AVT_STATUS_INVALID_ARGS                  (3) /*!< Status to indicate that the expected input value is not received. */
#define AVT_STATUS_NOT_ALLOWED_SPEED             (4) /*!< Status to indicate that the not allowed speed.*/

#define AVT_SPEED_PARAM_MAX_LEN                  (4)

#define AVT_SESSION_SPEED_REWx32             (- 32000L)  /*!< @brief Session Speed fast rewind x32 */
#define AVT_SESSION_SPEED_REWx30             (- 30000L)  /*!< @brief Session Speed fast rewind x30 */
#define AVT_SESSION_SPEED_REWx16             (- 16000L)  /*!< @brief Session Speed fast rewind x13 */
#define AVT_SESSION_SPEED_REWx8              (- 8000L)   /*!< @brief Session Speed fast rewind x8 */
#define AVT_SESSION_SPEED_REWx4              (- 4000L)   /*!< @brief Session Speed fast rewind x4 */
#define AVT_SESSION_SPEED_REWx2              (- 2000L)   /*!< @brief Session Speed fast rewind x2 */
#define AVT_SESSION_SPEED_PAUSE              (0L)        /*!< @brief Session Speed PAUSE */
#define AVT_SESSION_SPEED_FFxBY10            (100L)     /*!< @brief Session Speed slow PLAY x1/10 */
#define AVT_SESSION_SPEED_FFxBY4             (250L)     /*!< @brief Session Speed slow PLAY x1/4 */
#define AVT_SESSION_SPEED_FFxBY2             (500L)     /*!< @brief Session Speed slow PLAY x1/2 */
#define AVT_SESSION_SPEED_PLAY               (1000L)     /*!< @brief Session Speed PLAY */
#define AVT_SESSION_SPEED_FFx2               (2000L)     /*!< @brief Session Speed fast forward x2 */
#define AVT_SESSION_SPEED_FFx4               (4000L)     /*!< @brief Session Speed fast forward x4 */
#define AVT_SESSION_SPEED_FFx8               (8000L)     /*!< @brief Session Speed fast forward x8 */
#define AVT_SESSION_SPEED_FFx16              (16000L)     /*!< @brief Session Speed fast forward x16 */
#define AVT_SESSION_SPEED_FFx30              (30000L)    /*!< @brief Session Speed fast forward x30 */
#define AVT_SESSION_SPEED_FFx32              (32000L)    /*!< @brief Session Speed fast forward x32 */


/** Namespace URI for UPNP AVTransport V2 service
 *
 * This is used in the action responses.
 */
#define NSURI_UPNP_AVT_V2 (const DOMString)("urn:schemas-upnp-org:service:AVTransport:2")

#define NUMBER_OF_LIVE_STATE_VARS       (7)
#define NUMBER_OF_PLAYBACK_STATE_VARS   (7)
#define NUMBER_OF_STOP_STATE_VARS       (4)
#define NUMBER_OF_SPEED_STATE_VARS      (2)
#define NUMBER_OF_EOF_STATE_VARS        (3)
#define NUMBER_OF_TS_STATE_VARS         (1)

#define UMR_AVT_COMM_ACCP_DELAY         (5000) /*!< Relative timeout value in msecs (for relative alarm) */
#define UMR_AVT_ACTION_RESP_DELAY       (5000) /*!< Relative timeout value in msecs (for relative alarm) */

#define UMR_AVT_SPEED_PAUSE             (0)

#define UMR_AVT_IP_ADDRESS_LEN         (20)

#define UMR_AVT_MAX_FOLDER_NAME_SIZE   (32)
#define UMR_AVT_MAX_POSITION_STR_LEN   (32)
#define UMR_AVT_MAX_SPEED_STR_LEN      (32)
#define UMR_AVT_MAX_UDN_SIZE           (42)
#define UMR_AVT_MAX_UDN_STR_LEN        (41)

/*CQ 1469727  - Max length of the external URI supported */
#define UMR_AVT_MAX_EXTERNAL_URL_LEN    (1024)

#define UMR_AVT_MAX_PROGRAM_ID_LEN      (30)

/* Max length of the metadata for the external URI supported */
#define UMR_AVT_MAX_URI_METADATA_LEN    (512)

/* CQ: 01504902, NO_TS: TransportStatus state variable not included,
means either no update needed or no change for the same */
#define MAX_PLAY_STARTED_UPDATE_STATE_VARS              (6)
#define MAX_PLAY_STARTED_NO_TS_UPDATE_STATE_VARS        (5) /* TransportStatus update not needed */

#define MAX_PLAY_STOPPED_UPDATE_STATE_VARS              (3)
#define MAX_SPEED_CHANGED_UPDATE_STATE_VARS             (3)

#define MAX_SIGNAL_STATE_UPDATE_STATE_VARS              (3)
#define MAX_SIGNAL_STATE_NO_TS_UPDATE_STATE_VARS        (2) /* TransportStatus update not needed */

#define MAX_EOF_REACHED_OTT_UPDATE_STATE_VARS           (5)
#define MAX_EOF_REACHED_NON_OTT_UPDATE_STATE_VARS       (4)
#define MAX_BOF_REACHED_OTT_UPDATE_STATE_VARS           (5)
#define MAX_BOF_REACHED_NON_OTT_UPDATE_STATE_VARS       (4)
#define MAX_POS_CHANGED_OTT_UPDATE_STATE_VARS           (5)
#define MAX_POS_CHANGED_NON_OTT_UPDATE_STATE_VARS       (3)

#define MAX_CONTENT_EXPIRED_UPDATE_STATE_VARS           (5)
#define MAX_CONTENT_EXPIRED_NO_TS_UPDATE_STATE_VARS     (4) /* TransportStatus update not needed */

#define MAX_SYSTEM_ERR_OCCURED_UPDATE_STATE_VARS        (5)
#define MAX_SYSTEM_ERR_OCCURED_NO_TS_UPDATE_STATE_VARS  (4) /* TransportStatus update not needed */

#define MAX_PIN_REQ_UPDATE_STATE_VARS                   (2)
#define MAX_PIN_REQ_NO_TS_UPDATE_STATE_VARS             (1) /* TransportStatus update not needed */

#define MAX_PIN_STATUS_UPDATE_STATE_VARS                (1)
#define MAX_PIN_CORRECT_CLEAR_UPDATE_STATE_VARS         (2)

#define AVT_SCHEMA_LIVE_SEARCH_STR                 "dvb://"
#define AVT_SCHEMA_RECORD_SEARCH_STR               "file://"
#define AVT_SCHEMA_RECORD_HOME_NETWORK_SEARCH_STR  "cds://"

#define AVT_SCHEMA_FOLDER_NAME_SEARCH_STR          "pvr/"
#define AVT_SCHEMA_POSITION_SEARCH_STR             "position="
#define AVT_SCHEMA_SPEED_SEARCH_STR                "speed="
#define AVT_MAX_URL_LEN_SIZE                       (256)
#define AVT_MAX_POSITION_STR_LEN                   (10) /*Format=> "<->dd:dd:dd*/
/* CQ 1736281 Length of string "&speed=" */
#define AVT_SCHEMA_SPEED_PREFIX_LEN                (7u)

#define AVT_SCHEMA_FORMAT_DVB_TRIPLET_STR      "%04hX.%04hX.%04hX"

/* CQ: 01504902, TransportStatus Error priority Types */
#define UPDATE_TYPE_LOCKED            (1u)    /* Signal Locked update */
#define UPDATE_TYPE_PIN_CORRECT       (2u)    /* user PIN Correct update from engine */
#define UPDATE_TYPE_PIN_CLEAR         (3u)    /* Clear user PIN */
#define UPDATE_TYPE_PLAY_STARTED      (4u)    /* Content Playing Started */
#define UPDATE_TYPE_PIN_REQUIRED      (5u)    /* PIN Required update */
#define UPDATE_TYPE_CONTENT_EXPIRED   (6u)    /* Content expired update */
#define UPDATE_TYPE_CA_CONDITION      (7u)    /* CA error update */
#define UPDATE_TYPE_NOT_LOCKED        (8u)    /* Signal Loss update */

/* CQ: 01504902 */
typedef enum  _TUNING_STATUS_
{
    eTUNING_STATUS_NOT_LOCKED = 0,
    eTUNING_STATUS_LOCKED = 1
}TUNING_STATUS;

typedef struct _UMR_AVT_SERVICE_REF_
{
    USHORT  service_id;
    USHORT  transport_stream_id;
    USHORT  original_network_id;
} UMR_AVT_SERVICE_REF;

typedef struct _UMR_AVT_TRANSPORT_LIVE_
{
    UMR_AVT_SERVICE_REF    service;
} UMR_AVT_TRANSPORT_LIVE;

typedef struct _UMR_AVT_TRANSPORT_RECORD_
{
    UBYTE folder_name[UMR_AVT_MAX_FOLDER_NAME_SIZE];
} UMR_AVT_TRANSPORT_RECORD;

typedef struct _UMR_AVT_TRANSPORT_RECORD_HOME_NETWORK_
{
    UBYTE udn[UMR_AVT_MAX_UDN_SIZE];
    UMR_AVT_TRANSPORT_RECORD file;
} UMR_AVT_TRANSPORT_RECORD_HOME_NETWORK;

typedef struct _UMR_AVT_TRANSPORT_RB_
{
    UMR_AVT_SERVICE_REF    service;
} UMR_AVT_TRANSPORT_RB;

/* CQ 1469727  */
typedef struct _UMR_AVT_TRANSPORT_EXTERNAL_
{
    UBYTE src_uri[UMR_AVT_MAX_EXTERNAL_URL_LEN];
} UMR_AVT_TRANSPORT_EXTERNAL;

typedef union _UMR_AVT_TRANSPORT_
{
    UMR_AVT_TRANSPORT_LIVE      live;
    UMR_AVT_TRANSPORT_RECORD    file;
    UMR_AVT_TRANSPORT_RECORD_HOME_NETWORK  cds;
    UMR_AVT_TRANSPORT_RB        reviewbuf;
    UMR_AVT_TRANSPORT_EXTERNAL  uri;  /* CQ 1469727 */
} UMR_AVT_TRANSPORT;

typedef struct _UMR_AVT_SYSTEM_STATE_
{
    UMR_AVT_TRANSPORT_TYPE     transport_type;
    UMR_AVT_TRANSPORT          transport;
    UMR_AVT_TRANSPORT_ERROR    transport_error;
    LONG                       position;
    LONG                       speed;
    UBYTE                      signal_state;
    UBYTE                      delivery_type;
    UBYTE                      delivery_sub_type;
    ULONG                      current_track_duration;
    ULONG                      pin_status; /* CQ:01475908 */
    ULONG                      ca_condition;
    DOMString                  current_track_metadata;  /* CQ 1469727  Will be used to cache the TrackMetadata if
                                                        received in SetAVTransportUri Action */
} UMR_AVT_SYSTEM_STATE;

typedef struct _UMR_AVT_PL_STATUS_UPDATE_
{
    UBYTE    *desc;
} UMR_AVT_PL_STATUS_UPDATE;

typedef enum _UMR_AVT_PENDING_REQ_STATE
{
    UMR_AVT_REQ_STATE_INVALID = 0,      /* Invalid req state */
    UMR_AVT_REQ_STATE_AWAITING_ACCP = 1,/* Req has been posted to engine and awaiting acceptance */
    UMR_AVT_REQ_STATE_AWAITING_RESP = 2,     /* Req has been accpted and awaiting response */
}UMR_AVT_PENDING_REQ_STATE;

typedef struct _UMR_AVT_PENDING_REQUEST_
{
    SYSTEMUTIL_XML_Node_t action_request;
    SYSTEMUTIL_XML_Node_t action_result;
    UBYTE action_name[64];
    void                  *cookie;
    UMR_EVENT             event;
    UMR_AVT_SYSTEM_STATE  state_requested;
    UMR_AVT_PENDING_REQ_STATE req_state;
} UMR_AVT_PENDING_REQUEST;

typedef UMR_PL_ACTION_REQUEST UMR_AVT_PL_ACTION_REQUEST;

typedef struct
{
    ULONG service_genre[BYTES_SERVICE_GENRE_LEN];
    UBYTE actual_num_genre;
}UMR_AVT_SERV_GENRE_INFO;

typedef struct
{
    ULONG current_track_position;
    ULONG current_track_duration;
    ULONG pdl_asset_id;
    ULONG pdl_group_id;
    USHORT pdl_catalog_id;
    USHORT event_id;
    UBYTE *event_name;
    UBYTE *channel_name;
    UBYTE *event_desc;
    UMR_AVT_SERV_GENRE_INFO service_genre_info;
    UBYTE service_type;
    UBYTE event_flags;
}UMR_AVT_MEDIA_INFO_PROPS;

typedef void (*UMR_AVT_PARSE_MEDIA_INFO_PROP_CB)(UBYTE* desc, USHORT* bytes_parsed, USHORT property_len,
                                                 UMR_AVT_MEDIA_INFO_PROPS *media_info_props);

typedef struct
{
    UBYTE property_type;
    UMR_AVT_PARSE_MEDIA_INFO_PROP_CB property_cb;
}UMR_AVT_MEDIA_INFO_PROP_CB_MAP;

SYSTEM_STATUS UMR_AVT_Initialise(void);
SYSTEM_STATUS UMR_AVT_Terminate(void);

/* Enable/Disable Service */
SYSTEM_STATUS AVT_StartService(void);
SYSTEM_STATUS AVT_StopService(void);

void UMR_AVT_ActionCB(SSM_UPNP_ServiceHdl service_handle,
                        const char *action_name,
                        SYSTEMUTIL_XML_Node_t action_request,
                        SYSTEMUTIL_XML_Node_t action_result,
                        void *cookie);

/* UMR transition state prototypes */
SYSTEM_STATUS UMR_AVT_Play_Start_Update_State(UMR_AVT_SYSTEM_STATE  *sys_state, const char **var_names, ULONG num_vals);
SYSTEM_STATUS UMR_AVT_Stop_Update_State(UMR_AVT_SYSTEM_STATE  *sys_state, const char **var_names);
SYSTEM_STATUS UMR_AVT_Speed_Update_State(UMR_AVT_SYSTEM_STATE  *sys_state, const char **var_names);
SYSTEM_STATUS UMR_AVT_Signal_Update_State(UMR_AVT_SYSTEM_STATE  *sys_state, const char **var_names, ULONG num_vals);
SYSTEM_STATUS UMR_AVT_EOF_Update_State(UMR_AVT_SYSTEM_STATE  *sys_state, const char **var_names);
SYSTEM_STATUS UMR_AVT_BOF_Update_State(UMR_AVT_SYSTEM_STATE  *sys_state, const char **var_names);
SYSTEM_STATUS UMR_AVT_Pos_Changed_Update_State(UMR_AVT_SYSTEM_STATE  *sys_state, const char **var_names);
SYSTEM_STATUS UMR_AVT_Content_Expiry_Update_State(UMR_AVT_SYSTEM_STATE  *sys_state, const char **var_names, ULONG num_vals);
SYSTEM_STATUS UMR_AVT_System_Error_Update_State(UMR_AVT_SYSTEM_STATE  *sys_state, const char **var_names, ULONG num_vals);

/* CQ: 01504902 */
SYSTEM_STATUS UMR_AVT_PIN_Correct_Clear_Update_State(UMR_AVT_SYSTEM_STATE  *sys_state,
                                                    const char **var_names, ULONG num_vals);
SYSTEM_STATUS UMR_AVT_StVarsUpdateTransportStatusOnPriority(UMR_AVT_SYSTEM_STATE *system_stat,
                                                                    UBYTE response_id);
SYSTEM_STATUS UMR_AVT_Send_LastChange_Update(ULONG num_values, const char **var_names, SSM_UPNP_ServiceHdl service_handle);
bool IsTransportStatusChangeRequired(ULONG UpdateType, ULONG *prio);
void SetTransportStatusErrorPriority(ULONG prio);

SYSTEM_STATUS UMR_AVT_GetInfo(SYSTEMUTIL_XML_Node_t action_request,
                                    SYSTEMUTIL_XML_Node_t action_result,
                                    void* cookie,
                                    char *action_name);

/* CQ:01475908, AVT state transition routines for pin handling */
SYSTEM_STATUS UMR_AVT_Pin_Required_Update_State(UMR_AVT_SYSTEM_STATE  *sys_state, const char **var_names, ULONG num_vals);
SYSTEM_STATUS UMR_AVT_Pin_Status_Update_State(UMR_AVT_SYSTEM_STATE  *sys_state, const char **var_names);

/* manipulating routines for PIN status and CA Condition values */
const char* GetPinStatusString(ULONG pin_status);
SYSTEM_STATUS GetCAConditionValue(ULONG ca_cond_val, char **var_value);

/* CQ: 01481955, check whether the system is in paused state */
BOOL IsSystemInPauseState(LONG *speed);

/* CQ:01475908, common routine for setting state variable values from strings to SSM_UPNP */
SYSTEM_STATUS UMR_AVT_SetStateVariablesFromStrings(ULONG num_variables, const char **variables, const char **values);

SYSTEM_STATUS AVT_Create_ResponseXMLDoc(SYSTEMUTIL_XML_Node_t action_req,
                        SYSTEMUTIL_XML_Element_t *new_element, char *get_action_name);
ULONG UMR_AVT_CheckValidInstanceID(void *payload);
char *UMR_AVT_GetErrorFromCode(const ULONG error_code);
void AVT_GenerateURIFromSystemState(UMR_AVT_SYSTEM_STATE *sys_state, char *uri);


/* UMR avt service prototypes */
void UMR_AVT_COMM_ACCP_UpdateTimerExpiryHandler(UMR_EVENT event, void *payload);
void UMR_AVT_RESP_STATUS_UpdateTimerExpiryHandler(UMR_EVENT event, void *payload);
SYSTEM_STATUS UMR_AVT_SetResponseToSsm(SYSTEMUTIL_XML_Node_t action_request,
                                    SYSTEMUTIL_XML_Node_t action_result,
                                    void* cookie,
                                    const char *action_name,
                                    ULONG err_code);

BOOL UMR_AVT_IsOTTService(UMR_AVT_SYSTEM_STATE *sys_state);

#endif /* UMR_AVT_SERVICE_H */

