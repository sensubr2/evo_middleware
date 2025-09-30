/*
    Copyright (c) NDS Limited 2011

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:    This file contains the functionality necessary to support
                    the AV Transport interface of the UMR (renderer).

 */

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e553 */

/* General includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <semaphore.h>

#include "type.h"
#include "ucos.h"
#include "device.h"
#include "xtvtypes.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apievent.h"
#include "apisienq.h"
#include "api_upnp.h"
#include "locator.h"

/* CMCF Inc */
#include "system_common.h"
#include "systemutil_xml.h"
#include "systemutil_xml_private.h"
#include "systemitc_api.h"
#include "systemitc_common.h"
#include "systemalarm.h"
#include "systemconfig.h"
#include "memman.h"
#include "memman_api.h"

/* Intermodule includes */
#include "coredbg.h"
#include "coretask.h"
#include "descutils.h"
#include "tv_core.h"
#include "ssm_upnp.h"
#include "ssm_upnp_device.h"

/* Intramodule includes */
#include "umr.h"
#include "umr_avt.h"
#include "umr_xml_util.h"
#include "upnp_mgr.h"
#include "upnp_mgr.h"

/* For SafeC Includes */
#include "safe_lib.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e553 */


/* CQ 1469727  Calculation based on the descriptor provided in the interface doc
   and considering the max size of the URI as UMR_AVT_MAX_EXTERNAL_URL_LEN and
   max size of URI metadata added in request descriptor to be UMR_AVT_MAX_URI_METADATA_LEN
   This should be good enough for any descriptor */
#define COMMAND_DESC_MAX_SIZE         (32 + UMR_AVT_MAX_EXTERNAL_URL_LEN + UMR_AVT_MAX_URI_METADATA_LEN)
#define DESC_HEADER_SIZE              (3)
#define AVT_DESC_ID_INDEX             (0)
#define AVT_MAX_ACTION_NAME_LEN       (64)
#define AVT_NUM_OF_STATE_VARS         (9) /* CQ:01475908, 2 vendor defined state variables */
#define AVT_MAX_PEND_ACTIONS_Q_COUNT  (5)
/* CQ 1279319 */
#define AVT_MAX_DURATION_STR_SIZE     (10) /* Max size of string HH:MM:SS (8+1+1 for '-' sign)*/

/* CQ 1460564*/
#define UMR_AVT_CUR_POSITION_LEN           (4u)
#define UMR_AVT_CUR_TRACK_DURATION_LEN     (4u)
#define UMR_AVT_SERVICE_GENRE_LEN          (4u)
#define UMR_AVT_SERVICE_TYPE_LEN           (1u)
#define UMR_AVT_EVENT_ID_LEN               (2u)
#define UMR_AVT_PDL_ASSET_ID_LEN           (4u)
#define UMR_AVT_PDL_CATALOG_ID_LEN         (2u)
#define UMR_AVT_PDL_GROUP_ID_LEN           (4u)
#define UMR_AVT_EVENT_X_FLAGS_LEN          (1u)


#define UMR_AVT_ACTION_NAME_SETAVTRANSPORT_URI      "SetAVTransportURI"
#define UMR_AVT_ACTION_NAME_PLAY                    "Play"
#define UMR_AVT_ACTION_NAME_STOP                    "Stop"
#define UMR_AVT_ACTION_NAME_SEEK                    "Seek"
#define UMR_AVT_ACTION_NAME_PAUSE                   "Pause"
#define UMR_AVT_ACTION_NAME_X_DLNA_PS               "X_DLNA_PS"
#define UMR_AVT_ACTION_NAME_GET_POSITION_INFO       "GetPositionInfo"/* CQ 1279319 */
#define UMR_AVT_ACTION_NAME_GET_MEDIA_INFO          "GetMediaInfo"   /* CQ 1460564*/
#define UMR_AVT_ACTION_NAME_GET_MEDIA_INFO_EXT      "GetMediaInfo_Ext"
#define UMR_AVT_ACTION_NAME_X_NDS_GET_CA_CONDITION  "X_NDS_GetCACondition" /* CQ:01475908 */
#define UMR_AVT_ACTION_NAME_X_NDS_GET_PIN_STATUS    "X_NDS_GetPINStatus"

/* pin status state variables */
#define UMR_AVT_X_NDS_CA_CONDITION_VAR              "X_NDS_CACondition"
#define UMR_AVT_X_NDS_PIN_STATUS_VAR                "X_NDS_PINStatus"

#define UMR_AVT_SEEK_MODE_ABS_TIME_SUPPORTED        (0x1)
#define UMR_AVT_SEEK_MODE_REL_TIME_SUPPORTED        (0x2)

/* CQ:01475908, introduced to send TransportState change to CD */
#define NUM_STATE_VARS_CHANGE_ON_COMM_ACCEPTANCE    (1u)

#define SEC_IN_MINUTE       (60)
#define MIN_IN_HOUR         (60)

#define AVT_MIN(a,b) (((a)<(b))?(a):(b))

#define RESERVED_BYTES (16U)/* CQ 1279319 */

/* CQ 1469727 */
#define UMR_AVT_EXTERNAL_PLAY_NUM_METADATA_PROPS  (3)
#define UMR_AVT_EXTERNAL_PLAY_METADATA_PROP_LEN   (3) /* 1 byte for Property ID + 2 bytes for Property len */
#define UMR_AVT_TEXT_LENGTH_MULTIPLIER   (3)

/* Updating LastChange var done on receiving any update from engine. */
static const char *UMR_AVT_LASTCHANGE_STATE_VAR = "LastChange";

static UMR_AVT_PENDING_REQUEST      *f_pending_req = NULL;
static UMR_AVT_SYSTEM_STATE         f_system_state;
static SYSTEMALARM_ALARM_HANDLE     f_umr_comm_accp_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL; /* CQ 1479510 */
static SYSTEMALARM_ALARM_HANDLE     f_umr_resp_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;

/* Event posting status bool variable and required data structures.  */
static BOOL f_avt_pending_set_action_response = FALSE;
static UMR_EVENT_QUEUE *f_avtqFront =  NULL;
static UMR_EVENT_QUEUE *f_avtqEnd =  NULL;
static int f_avtqCount = 0;

static SSM_UPNP_DeviceHdl f_avt_device_handle = UMR_DEVICE_HDL_INVALID;
SSM_UPNP_ServiceHdl g_avt_service_handle = UMR_AVT_SERVICE_HDL_INVALID;

 /* AVT Service Enabling/Disabling
 A flag holds status of the AVT Service associated Device */
static BOOL f_avt_device_enabled = FALSE;

const char *f_avt_play_stopped_state_vars[]     = { "TransportPlaySpeed",
                                                    "TransportState",
                                                    "CurrentTransportActions" };

const char  *f_avt_speed_changed_state_vars[]   = { "TransportPlaySpeed",
                                                    "TransportState",
                                                    "CurrentTransportActions" };

const char  *f_avt_eof_reached_state_vars[]     = { "TransportPlaySpeed",
                                                    "TransportState",
                                                    "AbsoluteTimePosition",
                                                    "CurrentTransportActions",
                                                    "RelativeTimePosition",};

const char  *f_avt_bof_reached_state_vars[]     = { "TransportPlaySpeed",
                                                    "TransportState",
                                                    "AbsoluteTimePosition",
                                                    "CurrentTransportActions",
                                                    "RelativeTimePosition",};

const char  *f_avt_pos_changed_state_vars[]     = { "TransportPlaySpeed",
                                                    "TransportState",
                                                    "AbsoluteTimePosition",
                                                    "RelativeTimePosition",
                                                    "CurrentTransportActions"};

const char  *f_avt_pin_required_state_vars[]   =   { "X_NDS_CACondition",
                                                     "TransportStatus"}; /* CQ: 01504902 */

const char *f_avt_pin_correct_clear_state_vars[] =  {"X_NDS_PINStatus",
                                                     "TransportStatus"
                                                    }; /* CQ: 01504902 */

const char  *f_avt_pin_status_state_vars[]   =   {"X_NDS_PINStatus"};

const char *f_avt_on_accp_transport_state_var[] = {"TransportState"}; /* CQ:01475908, to send last change
                                                        update on COMMAND ACCEPTANCE */


/* CQ 1460564*/
typedef struct
{
    const char              *action_name;
    UMR_EVENT               event;
    UMR_MESSAGE_HANDLER_CB  handler;
}UMR_AVT_ACTION_MAP_TABLE;


/*CQ 01463963 */
typedef struct
{
    USHORT indx;
    UBYTE  len;
}UMR_AVT_FOLDER_NAME_INFO;

/* CQ 1469727 */
typedef struct
{
    USHORT indx;
    USHORT  len;
}UMR_AVT_EXT_URI_INFO;

typedef struct
{
    UMR_AVT_FOLDER_NAME_INFO folder_info;
    UBYTE udn[UMR_AVT_MAX_UDN_SIZE];
}UMR_AVT_HOME_NETWORK_INFO;

typedef union
{
    UMR_AVT_SERVICE_REF service_ref;
    UMR_AVT_FOLDER_NAME_INFO folder_info;
    UMR_AVT_EXT_URI_INFO uri_info; /* CQ 1469727 */
    UMR_AVT_HOME_NETWORK_INFO hn_info;
}UMR_AVT_U_CONTENT_REF;

/* CQ:01475908, user pin data structure */
typedef struct _UMR_AVT_USER_PIN_STATUS
{
    ULONG pin_status;
    ULONG ca_condition;
}UMR_AVT_USER_PIN_STATUS;

extern OS_EVENT *APP_EV_QUEUE;

 /* @brief SSM UPNP XML context */
extern SYSTEMUTIL_CTX_Context g_umr_xml_ctx;

extern DOMString UMR_AVT_Generate_CDS_XML_Fragment(UMR_AVT_MEDIA_INFO_PROPS *media_info_props,
                                            UMR_AVT_SYSTEM_STATE *curr_state,
                                            BOOL add_pdl_info);

/* CQ 1469727 */

extern STATUS UMR_AVT_ParseCurrentTrackMetadata(SYSTEMUTIL_XML_Node_t action_request,
                                          UMR_AVT_SYSTEM_STATE *uri_params);

static SYSTEM_STATUS UMRAVT_PostEventtoEngine(UBYTE *desc_to_post);

static SYSTEM_STATUS UMRAVT_GenerateStartPlayDesc(UMR_AVT_SYSTEM_STATE *uri, UBYTE **start_play_desc);

static SYSTEM_STATUS UMRAVT_GenerateStopDesc(UMR_AVT_SYSTEM_STATE *p_state, UBYTE **stop_desc);

static SYSTEM_STATUS UMRAVT_GeneratePlaySpeedDesc(UMR_AVT_SYSTEM_STATE *p_state, UBYTE **speed_desc);

static SYSTEM_STATUS UMRAVT_GenerateSeekDesc(UMR_AVT_SYSTEM_STATE *p_state, UBYTE **seek_desc);

static SYSTEM_STATUS AVT_PRV_AVTSpeedToPlayer(char *speed, LONG *value);

static SYSTEM_STATUS UMR_AVT_ParseUri(SYSTEMUTIL_XML_Node_t action_request, UMR_AVT_SYSTEM_STATE *uri);

static SYSTEM_STATUS UMR_AVT_GenerateStopParams(SYSTEMUTIL_XML_Node_t action_request, UMR_AVT_SYSTEM_STATE *p_stop);

static SYSTEM_STATUS UMR_AVT_GenerateSpeedParams(SYSTEMUTIL_XML_Node_t action_request, UMR_AVT_SYSTEM_STATE *p_speed);

static SYSTEM_STATUS UMR_AVT_GenerateSeekParams(SYSTEMUTIL_XML_Node_t action_request, UMR_AVT_SYSTEM_STATE *p_pos);

static SYSTEM_STATUS UMR_AVT_ActionSetTransportUri(UMR_EVENT event, void *payload);

static SYSTEM_STATUS UMR_AVT_ActionPlaySpeed(UMR_EVENT event, void *payload);

static SYSTEM_STATUS UMR_AVT_ActionStop(UMR_EVENT event, void *payload);

static SYSTEM_STATUS UMR_AVT_ActionSeek(UMR_EVENT event, void *payload);

static SYSTEM_STATUS UMR_AVT_ActionPause(UMR_EVENT event, void *payload);

static SYSTEM_STATUS UMR_AVT_ActionGetMediaInfo(UMR_EVENT event, void *payload);

static void UMR_AVT_ActionSetHandler(UMR_EVENT event, void *payload);

static void UMR_AVT_ActionAsyncGetHandler(UMR_EVENT event, void *payload);

static void UMR_AVT_GenericAsyncHandler(UMR_EVENT event, void *payload);

/* CQ:01475908 */
static void UMR_AVT_ActionSyncGetHandler(UMR_EVENT event, void *payload);

static SYSTEM_STATUS UMR_AVT_PIN_GetStateVariableName(const char *action_name, char **name);

static SYSTEM_STATUS UMR_AVT_PIN_GetStateVariableValue(UMR_EVENT event, char **var_value);

/* CQ: 01504902 */
static STATUS GetPINErrorUpdateType(ULONG pin_status, ULONG *UpdateType);

static SYSTEM_STATUS UMR_AVT_AddPayloadToQ(UMR_EVENT event, void *payload);

static SYSTEM_STATUS UMR_AVT_GenerateSetActionResponse(void *payload, ULONG l_action_code);

static void UMR_AVT_PendingActionHandler(UMR_EVENT event, void *payload);

static SYSTEM_STATUS UMR_AVT_ProcessPendingAction(void);

static SYSTEM_STATUS UMR_AVT_SendSetCommandToEngine(UMR_EVENT event, void *payload);

static void UMR_AVT_ActionGetActionHandler(UMR_EVENT event, void *payload);

static void UMR_AVT_HandleTimerExpired(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data);

static void UMR_AVT_UpdateTimerExpiryHandler(UMR_EVENT event, void *payload);

static STATUS AVT_GetSeekTargetVal(const DOMString in_position, LONG *position, BOOL is_abs);

static SYSTEM_STATUS AVT_ParseSeekTargetValues(SYSTEMUTIL_XML_Node_t action_request, UMR_AVT_SYSTEM_STATE *p_pos,
                                                    UBYTE modes_permitted);

static void AVT_PRV_GET_action_name(UBYTE *action_name);

static SYSTEM_STATUS AVT_StateVariablesUpdate(UMR_AVT_SYSTEM_STATE *system_stat, UBYTE response_id);

static SYSTEM_STATUS UMR_AVT_HandleAcceptanceCommand(UBYTE *desc);

static SYSTEM_STATUS UMR_AVT_HandleResponseCommand(UBYTE *desc);

/* CQ 01463963, descriptor parsing routines */
static void RetrieveDescLengthAndType(UBYTE* desc, USHORT* bytes_parsed,
                                                USHORT *desc_length, UBYTE *desc_type);
static void RetrieveDescLengthSpeedAndDescType(UBYTE* desc, USHORT* bytes_parsed, USHORT *desc_length,
                                                 LONG *speed, UBYTE *desc_type);
static void RetrieveDescLengthPositionAndDescType(UBYTE* desc, USHORT* bytes_parsed, USHORT *desc_length,
                                                 LONG *pos, UBYTE *desc_type);

static void RetrieveDescLengthPinStatusCaCondition(UBYTE* desc, USHORT* bytes_parsed,
                                                USHORT *desc_length, ULONG *pin_status,
                                                ULONG *error_code);
/* validate response recieved from engine */
static BOOL ValidateResponse(UBYTE *desc, USHORT *bytes_parsed, UBYTE desc_type,
                                                    UMR_AVT_U_CONTENT_REF *u_response_info);

/* CQ 01463963, descriptor type validity routines */
static BOOL isValidDescType(UBYTE type);
static BOOL isPlaybackContent(UBYTE type);

/* CQ 01463963, function to update AVT system state according to the source type */
static void UpdateUriInAVTSystemState(UBYTE desc_type, UBYTE *desc, UMR_AVT_U_CONTENT_REF *u_response_info);
static void UpdateAVTSystemStateForPinStatus(UMR_AVT_USER_PIN_STATUS *pin_info);

static BOOL AVT_Handle_Resp_UserPinStatusDescriptor(UBYTE* desc, USHORT* bytes_parsed);

static BOOL AVT_Handle_Resp_PlayStoppedDescriptor(UBYTE* desc, USHORT* bytes_parsed);

static BOOL AVT_Handle_Resp_PlayStartedDescriptor(UBYTE* desc, USHORT* bytes_parsed);

static BOOL AVT_Handle_Resp_PlaySpeedDescriptor(UBYTE* desc, USHORT* bytes_parsed);

static BOOL AVT_Handle_Resp_EOF_Reached_Descriptor(UBYTE* desc, USHORT* bytes_parsed);

static BOOL AVT_Handle_Resp_BOF_Reached_Descriptor(UBYTE* desc, USHORT* bytes_parsed);

static BOOL AVT_Handle_Resp_Play_Jumped_Descriptor(UBYTE* desc, USHORT* bytes_parsed);

static BOOL AVT_Handle_Resp_Content_Expired_Descriptor(UBYTE* desc, USHORT* bytes_parsed);

static BOOL AVT_Handle_Resp_SignalStateDescriptor(UBYTE* desc, USHORT* bytes_parsed);

static BOOL AVT_Handle_Resp_System_Error_Descriptor(UBYTE* desc, USHORT* bytes_parsed);

static void UMR_AVT_UpdateStatusHandler(UMR_EVENT event, void* payload);

static BOOL AVT_Validate_PlayStartDescriptor(UBYTE* desc, USHORT* bytes_parsed);

static BOOL AVT_Validate_PlaySpeedDescriptor(UBYTE* desc, USHORT* bytes_parsed);

static BOOL AVT_ValidatePlayJumpDescriptor(UBYTE* desc, USHORT* bytes_parsed);

static BOOL AVT_ValidateStopDescriptor(UBYTE* desc, USHORT* bytes_parsed);

static STATUS AVT_Convert_API_Errcode_to_Upnp_Errcode(ULONG desc_err, ULONG *upnp_err);

static void AVT_SetPendingRequestParams(UMR_AVT_PENDING_REQUEST **in_pending_req,
                                        UMR_AVT_SYSTEM_STATE *action_params,
                                        UMR_AVT_PL_ACTION_REQUEST *action_req,
                                        UMR_EVENT event,
                                        UMR_AVT_PENDING_REQ_STATE req_state);

static void AVT_GetServiceRefFromSystemState(UMR_AVT_SERVICE_REF *service_ref, UMR_AVT_TRANSPORT_TYPE type);

static void AVT_SetServiceRefToSystemState(UMR_AVT_SERVICE_REF *service_ref, UMR_AVT_TRANSPORT_TYPE type);

static void AVT_SetFolderNameInSystemState(UBYTE desc_type, UBYTE *desc, USHORT folder_name_indx,
                                           UBYTE folder_name_len, UBYTE *folder_name);

static void AVT_GetServiceRefFromDescriptor(UBYTE* desc, USHORT* bytes_parsed, UMR_AVT_SERVICE_REF* service_ref);

static void AVT_SetServiceRefToDescriptor(UMR_AVT_SERVICE_REF *service_ref, UBYTE* desc, USHORT* bytes_added);

static BOOL CompareServiceReference(UMR_AVT_SERVICE_REF* serv1, UMR_AVT_SERVICE_REF*serv2);

static void AddFolderNameToDescriptor(UMR_AVT_TRANSPORT_RECORD file,
                                      UBYTE *desc,
                                      USHORT* bytes_added);

static void AddUdnInfoToDescriptor(UMR_AVT_TRANSPORT_RECORD_HOME_NETWORK cds,
                                      UBYTE *desc,
                                      USHORT* bytes_added);

/* CQ 1469727 */
/* External URI validity */
static BOOL IsValidUri(UBYTE* desc, USHORT* bytes_parsed, USHORT *uri_indx, USHORT *uri_len);
static void AddStringToDescriptor(char *str, UBYTE *desc, USHORT* bytes_added);
static void AVT_SetUdnInSystemState(UBYTE *udn);
static void AVT_SetExtURIInSystemState(UBYTE *desc, USHORT uri_indx, USHORT uri_len);
static void AVT_GetExtUriFromSystemState(UBYTE *uri);
static void AVT_GetUriMetadataFromSystemState(DOMString *uri);
static void AddMetadataToDescriptor(DOMString str,
                                    UBYTE *desc,
                                    USHORT* bytes_added);
static void AVT_UpdateURIMetadataInSystemState(void);

/* CQ 1279319 */
static void RetrieveMediaInfoProperties(UBYTE* desc, USHORT* bytes_parsed,
                                UMR_AVT_MEDIA_INFO_PROPS *media_info_props,
                                BOOL *is_pdl);

static void ConvertMilliSecsToHrMinSecs(const ULONG millisecs, UBYTE *hrs, UBYTE *mins,
                                        UBYTE *secs);
static BOOL ValidateAcceptanceCommand(UBYTE desc_tag, UBYTE *desc,
                                      USHORT *bytes_parsed);
static SYSTEM_STATUS SetCommandResponseTimer(void);
static void ClearCommandResponseTimer(void);
static SYSTEM_STATUS SendResponseOnCommandAcceptance(ULONG errCodeVal);
static void ClearPendingRequest(void);

/* CQ 1479510 */
static void SetPendingReqState(UMR_AVT_PENDING_REQ_STATE req_state);
void ResetPendingFlag(void);

/* CQ 1460564*/
static void RetrieveCurrPosition(UBYTE* desc, USHORT* bytes_parsed,USHORT property_len,
                                 UMR_AVT_MEDIA_INFO_PROPS *media_info_props);
static void RetrieveCurrDuration(UBYTE* desc, USHORT* bytes_parsed,USHORT property_len,
                                 UMR_AVT_MEDIA_INFO_PROPS *media_info_props);
static void RetrieveEventName(UBYTE* desc, USHORT* bytes_parsed,USHORT property_len,
                                 UMR_AVT_MEDIA_INFO_PROPS *media_info_props);
static void RetrieveChannelName(UBYTE* desc, USHORT* bytes_parsed,USHORT property_len,
                                 UMR_AVT_MEDIA_INFO_PROPS *media_info_props);
static void RetrieveEventDescription(UBYTE* desc, USHORT* bytes_parsed,USHORT property_len,
                                 UMR_AVT_MEDIA_INFO_PROPS *media_info_props);
static void RetrieveServiceGenre(UBYTE* desc, USHORT* bytes_parsed,USHORT property_len,
                                 UMR_AVT_MEDIA_INFO_PROPS *media_info_props);
static void RetrieveServiceType(UBYTE* desc, USHORT* bytes_parsed,USHORT property_len,
                                 UMR_AVT_MEDIA_INFO_PROPS *media_info_props);
static void RetrieveEventID(UBYTE* desc, USHORT* bytes_parsed,USHORT property_len,
                                 UMR_AVT_MEDIA_INFO_PROPS *media_info_props);
static void RetrievePDLAssetID(UBYTE* desc, USHORT* bytes_parsed,USHORT property_len,
                                 UMR_AVT_MEDIA_INFO_PROPS *media_info_props);
static void RetrievePDLCatalogID(UBYTE* desc, USHORT* bytes_parsed,USHORT property_len,
                                 UMR_AVT_MEDIA_INFO_PROPS *media_info_props);
static void RetrievePDLGroupID(UBYTE* desc, USHORT* bytes_parsed,USHORT property_len,
                                 UMR_AVT_MEDIA_INFO_PROPS *media_info_props);
static void RetrieveEventXFlags(UBYTE* desc, USHORT* bytes_parsed,USHORT property_len,
                                 UMR_AVT_MEDIA_INFO_PROPS *media_info_props);

static BOOL IsValidLiveServiceRef(UBYTE* desc, USHORT* bytes_parsed ,
                                  UMR_AVT_SERVICE_REF *service_ref);

static BOOL IsValidRBServiceRef(UBYTE* desc, USHORT* bytes_parsed ,
                                UMR_AVT_SERVICE_REF *service_ref);

static BOOL IsValidFolderName(UBYTE* desc, USHORT* bytes_parsed,
                              USHORT *folder_name_indx, UBYTE *folder_name_len);
static BOOL IsValidHNInfo(UBYTE* desc, USHORT* bytes_parsed,
                              USHORT *folder_name_indx, UBYTE *folder_name_len, UBYTE *udn);


STATUS UMR_ConvertEncTypeDVBToUTF8(UBYTE* dest_string, UBYTE* src_string, USHORT src_length, USHORT dest_buffer_len);


/* AVT Action Request Serial Queue Functions */
static BOOL UMR_AVT_ISQEmpty(void);
static BOOL UMR_AVT_ISQFull(void);

/* CQ 1469727 */
static void UMR_AVT_ClearCurrentTrackMetadata(void);
static DOMString UMR_AVT_GetMetadataValue(SYSTEMUTIL_XML_Document_t doc,const char *item );


/* CQ 1460564*/
/* Mapping table to map action name with the UMR event and handler */
static UMR_AVT_ACTION_MAP_TABLE f_umr_avt_action_map[]=
{
  {UMR_AVT_ACTION_NAME_SETAVTRANSPORT_URI, UMR_EV_AVT_ACTION_SET_TRANSPORT_URI, UMR_AVT_ActionSetHandler},
  {UMR_AVT_ACTION_NAME_STOP,               UMR_EV_AVT_ACTION_STOP, UMR_AVT_ActionSetHandler},
  {UMR_AVT_ACTION_NAME_PLAY,               UMR_EV_AVT_ACTION_PLAY_SPEED, UMR_AVT_ActionSetHandler},
  {UMR_AVT_ACTION_NAME_X_DLNA_PS,          UMR_EV_AVT_ACTION_X_DLNA_PS, UMR_AVT_ActionSetHandler},
  {UMR_AVT_ACTION_NAME_SEEK,               UMR_EV_AVT_ACTION_SEEK, UMR_AVT_ActionSetHandler},
  {UMR_AVT_ACTION_NAME_PAUSE,              UMR_EV_AVT_ACTION_PAUSE, UMR_AVT_ActionSetHandler},
  {UMR_AVT_ACTION_NAME_GET_POSITION_INFO,  UMR_EV_AVT_ACTION_GET_POSITION_INFO, UMR_AVT_ActionAsyncGetHandler},
  {UMR_AVT_ACTION_NAME_GET_MEDIA_INFO,          UMR_EV_AVT_ACTION_GET_MEDIA_INFO, UMR_AVT_ActionAsyncGetHandler},
  {UMR_AVT_ACTION_NAME_GET_MEDIA_INFO_EXT,      UMR_EV_AVT_ACTION_GET_MEDIA_INFO_EXT, UMR_AVT_ActionAsyncGetHandler},
  {UMR_AVT_ACTION_NAME_X_NDS_GET_CA_CONDITION,    UMR_EV_AVT_ACTION_X_NDS_GET_CA_CONDITION, UMR_AVT_ActionSyncGetHandler}, /* CQ:01475908 */
  {UMR_AVT_ACTION_NAME_X_NDS_GET_PIN_STATUS,      UMR_EV_AVT_ACTION_X_NDS_GET_PIN_STATUS, UMR_AVT_ActionSyncGetHandler},
  {NULL, UMR_EV_INVALID, NULL}
};

/* CQ 1460564*/
/* Mapping table to map the property id and the corresponding parse function */
static UMR_AVT_MEDIA_INFO_PROP_CB_MAP f_umr_avt_media_info_prop_map[] =
{
    {UMR_AVT_PROP_CURR_POSITION,      RetrieveCurrPosition},
    {UMR_AVT_PROP_CURR_TRACK_DURATION,RetrieveCurrDuration},
    {UMR_AVT_PROP_CURR_EVENT_NAME,    RetrieveEventName},
    {UMR_AVT_PROP_CURR_CHANNEL_NAME,  RetrieveChannelName},
    {UMR_AVT_PROP_CURR_EVENT_DESCR,   RetrieveEventDescription},
    {UMR_AVT_PROP_CURR_SERV_GENRE,    RetrieveServiceGenre},
    {UMR_AVT_PROP_CURR_SERV_TYPE,     RetrieveServiceType},
    {UMR_AVT_PROP_CURR_EVENT_ID,      RetrieveEventID},
    {UMR_AVT_PROP_CURR_PDL_ASSET_ID,  RetrievePDLAssetID},
    {UMR_AVT_PROP_CURR_PDL_CATALOG_ID,  RetrievePDLCatalogID},
    {UMR_AVT_PROP_CURR_PDL_GROUP_ID,  RetrievePDLGroupID},
    {UMR_AVT_PROP_CURR_EVENT_X_FLAGS, RetrieveEventXFlags},
    {0, NULL}
};

/*--------------------------------------------
             AVT_StartService
--------------------------------------------*/
/*!
    \brief
         AVT_StartService starts the AVT service by enabling the device

    \param None
    \return SYSTEM_STATUS_OK / SYSTEM_STATUS_NOT_OK
*/
SYSTEM_STATUS AVT_StartService(void)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_OK;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AVT_StartService","ENTRY"));

    /* Enable Service only if it is disabled */
    if (f_avt_device_enabled == FALSE)
    {
        if (SSM_STATUS_OK != SSM_UPNP_Device_Enable(
                             f_avt_device_handle,
                             SSM_UPNP_DEFAULT_EXPIRY_TIME ))
        {
            UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "AVT_StartService","SSM_UPNP_Device_Enable failed !!!"));
            l_status = SYSTEM_STATUS_NOT_OK;
        }
        else
        {
            /* set the service enable/disable flag*/
            f_avt_device_enabled = TRUE;
        }
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "AVT_StartService","EXIT status = 0x%x", l_status));
    return l_status;
}

/*--------------------------------------------
             AVT_StopService
--------------------------------------------*/
/*!
    \brief
         AVT_StopService stops the AVT service by disabling the device

    \param None
    \return SYSTEM_STATUS_OK / SYSTEM_STATUS_NOT_OK
*/
SYSTEM_STATUS AVT_StopService(void)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_OK;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AVT_StopService","ENTRY"));

    /* Disable Service only if it is enabled */
    if (f_avt_device_enabled == TRUE)
    {
        if (SSM_STATUS_OK != SSM_UPNP_Device_Disable(f_avt_device_handle))
        {
            UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "AVT_StopService","SSM_UPNP_Device_Disable failed !!!"));
            l_status = SYSTEM_STATUS_NOT_OK;
        }
        else
        {
            /* set the service enable/disable flag*/
            f_avt_device_enabled = FALSE;
        }
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "AVT_StopService","EXIT status = 0x%x", l_status));
    return l_status;
}

/*******************************************************************************
 *
 *  Function Name : UMR_AVT_Initialise
 *  Description   : This function initialises the Audio Video Transport (AVT)
 *                : service of the renderer.
 *
 *  Parameters    : none
 *
 *  Returns       : SSM_STATUS_OK, SSM_STATUS_NOT_OK, SSM_STATUS_ERROR
 *
 ******************************************************************************/
SYSTEM_STATUS UMR_AVT_Initialise(void)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_NOT_OK;
    BOOL umr_avt_device_created = TRUE;
    BOOL umr_avt_service_created = TRUE;
    char *state_var_names[] = {"AbsoluteTimePosition",
                               "TransportState",
                               "TransportStatus",
                               "TransportPlaySpeed",
                               "CurrentTrackURI",
                               "AVTransportURI",
                               "CurrentTransportActions",
                               "X_NDS_CACondition", /* CQ:01475908 */
                               "X_NDS_PINStatus"};
    const char *value_exp[] = {"NOT_IMPLEMENTED","STOPPED","NO_MEDIA_PRESENT","1","","","Play,Stop,Seek,Pause,Playspeed", "0", "No_Pin_Required"};
    /* CQ: 1504902, added to initialise pin status and ca condition in AVT system state */
    UMR_AVT_USER_PIN_STATUS pin_info = {UMR_AVT_USER_PIN_CLEAR, UMR_AVT_NO_CA_CONDITION}; /* user pin info */

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_AVT_Initialise", "ENTRY"));

    if(SSM_STATUS_OK != SSM_UPNP_Device_CreateEx(SSM_UPNP_DeviceType_MediaRenderer, &f_avt_device_handle))
    {
        umr_avt_device_created = FALSE;
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_Initialise", \
                                                    "SSM_UPNP_Device_CreateEx UMR failed"));
    }
    else if(SSM_STATUS_OK != SSM_UPNP_Device_CreateServiceEx(f_avt_device_handle,
                    "umr_avt.xml", "upnp-org", "AVTransport", 2, &g_avt_service_handle))
    {
        umr_avt_service_created = FALSE;
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_Initialise", \
                                                    "SSM_UPNP_Device_CreateServiceEx() AVT failed"));
    }
    else if(SSM_STATUS_OK != SSM_UPNP_Device_ServiceAction_AddAsyncCallback(g_avt_service_handle,
                                                                NULL,
                                                                UMR_AVT_ActionCB))
    {
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_Initialise", \
                                                    "SSM_UPNP_Device_ServiceAction_AddAsyncCallback AVT failed"));
    }
    else if(SSM_STATUS_OK != SSM_UPNP_Device_Service_SetStateVariablesFromStrings(g_avt_service_handle,
                                                         AVT_NUM_OF_STATE_VARS,
                                                         (const char **)state_var_names,
                                                         (const char **)value_exp))
    {
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_Initialise", \
                                                    "SSM_UPNP_Device_Service_SetStateVariablesFromStrings AVT failed"));
    }
    else
    {

        /* CQ: 1504902, update pin info in AVT system state */
        UpdateAVTSystemStateForPinStatus(&pin_info);

        l_status = SYSTEM_STATUS_OK;
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_AVT_Initialise", \
                                                    "AVT Module initialised successfully !!"));
    }

    if(SYSTEM_STATUS_OK != l_status)
    {
        UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_AVT_Initialise", \
            "AVT Module initialisation failed !!"));

        /* Destroying Service, if no device created, no need of destroying service */
        if(umr_avt_device_created && umr_avt_service_created)
        {
            if(SSM_STATUS_OK != SSM_UPNP_Device_DestroyService(g_avt_service_handle))
            {
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_Initialise", \
                                                            "SSM_UPNP_Device_DestroyService() failed !"));
            }
        }

        /* Destroying Device */
        if(umr_avt_device_created)
        {
            if(SSM_STATUS_OK != SSM_UPNP_Device_Destroy(f_avt_device_handle))
            {
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_Initialise", \
                                                            "SSM_UPNP_CMC_Device_Destroy() failed ! "));
            }
        }
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_AVT_Initialise", "Status = 0x%X", l_status));
    return l_status;
}

/*******************************************************************************
 *
 *  Function Name : UMR_AVT_Terminate
 *  Description   : This function terminates the Audio Video Transport (AVT)
 *                : service of the renderer.
 *
 *  Parameters    : none
 *
 *  Returns       : SYSTEM_STATUS_OK/SSM_STATUS_NOT_OK
 *
 ******************************************************************************/
SYSTEM_STATUS UMR_AVT_Terminate(void)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_NOT_OK;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_AVT_Terminate", "ENTRY"));

    /* Destroy AVT Service, Destroy Device */
    if(SSM_STATUS_OK != SSM_UPNP_Device_DestroyService(g_avt_service_handle))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_Terminate", \
                                                        "SSM_UPNP_Device_DestroyService() failed !"));
    }
    /* Destroy UMR_AVT Device */
    else if(SSM_STATUS_OK != SSM_UPNP_Device_Destroy(f_avt_device_handle))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_Terminate", \
                                                        "SSM_UPNP_CMC_Device_Destroy() failed ! "));
    }
    else
    {
         l_status = SYSTEM_STATUS_OK;
         UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_AVT_Terminate", "AVT Service Terminated succefully !!"));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_AVT_Terminate", "Status = 0x%X", l_status));

    return l_status;
}


/*******************************************************************************
 *
 *  Function Name : UMR_AVT_ActionCB
 *  Description   : This callback function, called from SSM UPnP can be used to
 *                : trigger any action request sequence.
 *
 *  Parameters    : IN: service_handle, action_name, action_request,
 *                       action_result, cookie
 *
 *  Returns       : void
 *
 ******************************************************************************/
void UMR_AVT_ActionCB(SSM_UPNP_ServiceHdl service_handle,
                        const char *action_name,
                        SYSTEMUTIL_XML_Node_t action_request,
                        SYSTEMUTIL_XML_Node_t action_result,
                        void *cookie)
{
    UMR_AVT_PL_ACTION_REQUEST *payload = NULL;
    UMR_MESSAGE     msg = {UMR_EV_INVALID, NULL, NULL, 0};
    SYSTEM_STATUS   status = SYSTEM_STATUS_OK;
    ULONG            l_action_error_code = AVT_ERR_NONE;
    UMR_AVT_ACTION_MAP_TABLE *action_map_table = f_umr_avt_action_map;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_AVT_ActionCB", \
               "ENTRY: service_handle %u action_name %s", service_handle, action_name));

    if((service_handle != UMR_AVT_SERVICE_HDL_INVALID) && (service_handle == g_avt_service_handle))
    {
        if ((action_name != NULL) && (action_request != NULL) && (action_result != NULL))
        {
            payload = (UMR_AVT_PL_ACTION_REQUEST *)UMR_MEM_POOL_AllocateMemory(
                                                            sizeof(UMR_AVT_PL_ACTION_REQUEST));

            /* Send an action response if the payload is NULL */
            if((NULL != payload))
            {
                payload->service_handle = service_handle;
                payload->action_request = action_request;
                payload->action_result  = action_result;
                payload->cookie         = cookie;
                strcpy((char *)payload->action_name, (char *)action_name);

                msg.payload = (void *)payload;

                /* CQ 1460564*/
                while(action_map_table->action_name != NULL)
                {
                    if((strcmp((const char *)action_name,
                               action_map_table->action_name) == 0))
                    {
                        msg.event   = action_map_table->event;
                        msg.handler = action_map_table->handler;
                        break;
                    }
                    action_map_table++;
                }

                if(msg.event == UMR_EV_INVALID)
                {
                    if(NULL != (strstr((const char *)action_name, (const char *)"Get")))
                    {
                        msg.event   = UMR_EV_AVT_ACTION_GET_INFO;
                        msg.handler = (UMR_MESSAGE_HANDLER_CB)UMR_AVT_ActionGetActionHandler;
                    }
                    else
                    {
                        if((strcmp((const char *)"Next", (const char *)action_name) == 0) ||
                            (strcmp((const char *)"Previous", (const char *)action_name) == 0))
                        {
                            l_action_error_code = AVT_ERR_TRANSITION_NOT_AVAILABLE;
                        }
                        else
                        {
                            /* Invalid ACTION on AVT */
                            l_action_error_code = AVT_ERR_INVALID_ACTION;
                        }
                        status = SYSTEM_STATUS_NOT_OK;

                        /* Free the data storage passed in from AVT. */
                        (void)UMR_MEM_POOL_FreeMemory((void *)payload);
                        payload = NULL;
                    }
                }

                if(SYSTEM_STATUS_OK == status)
                {
                    msg.umr_msg_size = sizeof(UMR_MESSAGE);
                     /* Posting message to UMR Task */
                    if(SYSTEM_STATUS_OK != UMR_PostEvent(&msg))
                    {
                        status = SYSTEM_STATUS_NOT_OK;
                        l_action_error_code = AVT_ERR_ACTION_FAILED;

                        (void)UMR_MEM_POOL_FreeMemory((void *)payload);
                        payload = NULL;
                    }
                }
            }
            else
            {
                UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_ActionCB", \
                            "MEMMAN_API_AllocStaticP() Failed to create msg or payload ! "));
                status = SYSTEM_STATUS_NOT_OK;
                l_action_error_code = AVT_ERR_ACTION_FAILED;
            }
        }
        else
        {
            status = SYSTEM_STATUS_NOT_OK;
            l_action_error_code = AVT_ERR_ACTION_FAILED;
            UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_AVT_ActionCB", "NULL inputs"));
        }
    }
    else
    {
        l_action_error_code = AVT_ERR_ACTION_FAILED;
        status = SYSTEM_STATUS_NOT_OK;
        UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_AVT_ActionCB", "Invalid Service handle"));
    }

    /* Notify SSM of the action response in case of AVT action error scenario. */
    /* If things are fine, action response would be sent from the corresponding action handlers. */
    if(SYSTEM_STATUS_NOT_OK == status)
    {
        (void)UMR_AVT_SetResponseToSsm(action_request, action_result, cookie, action_name, l_action_error_code);
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_AVT_ActionCB", "Status = 0x%X", status));
}

/*******************************************************************************
 *
 *  Function Name : ParseFileUri
 *  Description   : Parses the file URI to retreive the folder name , speed and position parameters
 *                  Expected format is "file://pvr/folder_name?position=0&speed=1"
 *
 *  Parameters    : IN: uri - URI to be parsed
 *                  OUT: The URI parameters would be updated in the state
 *
 *  Returns       : SYSTEM_STATUS_OK - Success
 *                  SYSTEM_STATUS_NOT_OK - Failed to parse
 *
 ******************************************************************************/

static SYSTEM_STATUS ParseFileUri(UBYTE *uri, UMR_AVT_SYSTEM_STATE *state)
{
    SYSTEM_STATUS status                              = SYSTEM_STATUS_NOT_OK;
    char l_position_str[UMR_AVT_MAX_POSITION_STR_LEN] = {0};
    char l_speed_str[UMR_AVT_MAX_SPEED_STR_LEN]       = {0};
    char l_tmp_str[UMR_AVT_MAX_FOLDER_NAME_SIZE]      = {0};
    UBYTE *schema_ptr                                 = uri;

    do
    {
        /* Skip the protocol prefix */
        schema_ptr += strlen((const char *)AVT_SCHEMA_RECORD_SEARCH_STR);

        if(NULL == (schema_ptr = (UBYTE *)strstr((const char *)schema_ptr,
                                                 (const char *)AVT_SCHEMA_FOLDER_NAME_SEARCH_STR)))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                     "ParseFileUri", "PVR folder name not present in URI"));
            break;
        }

        schema_ptr += strlen((const char *)AVT_SCHEMA_FOLDER_NAME_SEARCH_STR);

        (void)sscanf((const char *)schema_ptr, "%32[^?]?position=%32[0-9]%32s",
                      l_tmp_str, l_position_str, l_speed_str);

        /* ULive01741083 - Validate Folder Name availability in URI */
        if (0u == strlen(l_tmp_str))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                     "ParseFileUri", "Folder Name not specified !!"));
            break;
        }
        else
        {
            strncpy((char *)state->transport.file.folder_name, l_tmp_str,
                    UMR_AVT_MAX_FOLDER_NAME_SIZE);
            state->transport.file.folder_name[UMR_AVT_MAX_FOLDER_NAME_SIZE - 1] = '\0';

            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                     "ParseFileUri", "Folder Name passed is %s",
                     state->transport.file.folder_name));
        }

        /* Validate the speed string */
        if (0U == strlen(l_speed_str))
        {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                     "ParseFileUri", "Speed not specified using default"));
            state->speed = 1;
        }
        else if (0 != strncmp(l_speed_str, "&speed=", AVT_SCHEMA_SPEED_PREFIX_LEN))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                     "ParseFileUri", "Failed to find speed information in URI"));
            break;
        }
        else if(SYSTEM_STATUS_OK != AVT_PRV_AVTSpeedToPlayer(&l_speed_str[AVT_SCHEMA_SPEED_PREFIX_LEN],
                                                             &state->speed))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                     "ParseFileUri", "Failed to convert external speed to internal AVT speed"));
            break;
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                     "ParseFileUri", "Converted Speed is %d", state->speed));
        }

        if (0U == strlen(l_position_str))
        {
            state->position = 0u;
        }
        else
        {
            state->position = strtoul((const char *)l_position_str, NULL, 10);
        }

        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "ParseFileUri", "Requested position is %lu", state->position));

        status = SYSTEM_STATUS_OK;
    }while(0);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ParseCdsUri
 *  Description   : Parses the file URI to retreive the folder name , speed and position parameters
 *                  Expected format is "cds://uuid/cds_item_id?position=0&speed=1"
 *
 *  Parameters    : IN: uri - URI to be parsed
 *                  OUT: The URI parameters would be updated in the state
 *
 *  Returns       : SYSTEM_STATUS_OK - Success
 *                  SYSTEM_STATUS_NOT_OK - Failed to parse
 *
 ******************************************************************************/

static SYSTEM_STATUS ParseCdsUri(UBYTE *uri, UMR_AVT_SYSTEM_STATE *state)
{
    SYSTEM_STATUS status                              = SYSTEM_STATUS_NOT_OK;
    char l_position_str[UMR_AVT_MAX_POSITION_STR_LEN] = {0};
    char l_speed_str[UMR_AVT_MAX_SPEED_STR_LEN]       = {0};
    char l_tmp_str[UMR_AVT_MAX_FOLDER_NAME_SIZE]      = {0};
    char l_udn_str[UMR_AVT_MAX_UDN_SIZE]              = {0};
    UBYTE *schema_ptr                                 = uri;

    do
    {
        /* Skip the protocol prefix */
        schema_ptr += strlen((const char *)AVT_SCHEMA_RECORD_HOME_NETWORK_SEARCH_STR);

        (void)sscanf((const char *)schema_ptr, "%41[^/]/%32[^?]?position=%32[0-9]%32s",
                      l_udn_str, l_tmp_str, l_position_str, l_speed_str);

        /* Validate udn availability in URI */
        if (0u == strlen(l_udn_str))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                     "ParseFileUri", "Udn  not specified !!"));
            break;
        }
        else
        {
            strncpy_s((char*)state->transport.cds.udn,
                      UMR_AVT_MAX_UDN_SIZE,
                      (const char *)l_udn_str,
                      UMR_AVT_MAX_UDN_STR_LEN);

            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                     "ParseFileUri", "Udn passed is %s",
                     state->transport.cds.udn));
        }

        /* ULive01741083 - Validate Folder Name availability in URI */
        if (0u == strlen(l_tmp_str))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                     "ParseFileUri", "Folder Name not specified !!"));
            break;
        }
        else
        {
            strncpy((char *)state->transport.cds.file.folder_name, l_tmp_str,
                    UMR_AVT_MAX_FOLDER_NAME_SIZE);
            state->transport.cds.file.folder_name[UMR_AVT_MAX_FOLDER_NAME_SIZE - 1] = '\0';

            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                     "ParseFileUri", "Folder Name passed is %s",
                     state->transport.cds.file.folder_name));
        }

        /* Validate the speed string */
        if (0U == strlen(l_speed_str))
        {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                     "ParseFileUri", "Speed not specified using default"));
            state->speed = 1;
        }
        else if (0 != strncmp(l_speed_str, "&speed=", AVT_SCHEMA_SPEED_PREFIX_LEN))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                     "ParseFileUri", "Failed to find speed information in URI"));
            break;
        }
        else if(SYSTEM_STATUS_OK != AVT_PRV_AVTSpeedToPlayer(&l_speed_str[AVT_SCHEMA_SPEED_PREFIX_LEN],
                                                             &state->speed))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                     "ParseFileUri", "Failed to convert external speed to internal AVT speed"));
            break;
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                     "ParseFileUri", "Converted Speed is %d", state->speed));
        }

        if (0U == strlen(l_position_str))
        {
            state->position = 0u;
        }
        else
        {
            state->position = strtoul((const char *)l_position_str, NULL, 10);
        }

        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "ParseFileUri", "Requested position is %lu", state->position));

        status = SYSTEM_STATUS_OK;
    }while(0);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : AVT_ParseSchema
 *  Description   : Parses the schema string passed in to get the service
 *                  triplets for live and review buffer, program id for recording.
 *                  Expected formats for the input string.
 *                  "dvb://ori_nw_id.ts_id.svc_id;4~20060908T091500Z--PT00H30M00S"
 *                  "file://pvr/folder_name?position=0&speed=1"
 *                  The words dvb and file helps to distinguish transport type.
 *
 *  Parameters    : IN: schema,
 *                  OUT: state
 *
 *  Returns       : void
 *
 ******************************************************************************/
static SYSTEM_STATUS AVT_ParseSchema(UBYTE *schema, UMR_AVT_SYSTEM_STATE *state)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    USHORT ori_network_id = 0;
    USHORT transport_str_id = 0;
    USHORT service_id = 0;
    UBYTE *schema_ptr = NULL;

    UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
             "AVT_ParseSchema", "Schema Passed is %s",schema));

    state->transport_error = f_system_state.transport_error;
    state->signal_state    = f_system_state.signal_state;
    state->position        = f_system_state.position;
    state->speed           = f_system_state.speed;

    if(NULL != (schema_ptr = (UBYTE *)strstr((const char *)schema, (const char *)AVT_SCHEMA_LIVE_SEARCH_STR)))
    {
        schema_ptr += strlen((const char *)AVT_SCHEMA_LIVE_SEARCH_STR);

        state->transport_type = UMR_AVT_TRANSPORT_TYPE_LIVE;
        sscanf((const char *)schema_ptr, AVT_SCHEMA_FORMAT_DVB_TRIPLET_STR, &ori_network_id,
                &transport_str_id, &service_id);

        state->transport.live.service.original_network_id = ori_network_id;
        state->transport.live.service.transport_stream_id = transport_str_id;
        state->transport.live.service.service_id          = service_id;

        status = SYSTEM_STATUS_OK;
    }
    else if(NULL != (schema_ptr = (UBYTE *)strstr((const char *)schema, (const char *)AVT_SCHEMA_RECORD_SEARCH_STR)))
    {
        /* CQ 1736281 */
        status = ParseFileUri(schema, state);

        if (status == SYSTEM_STATUS_OK)
        {
            /* Set the transport Type */
            state->transport_type = UMR_AVT_TRANSPORT_TYPE_RECORDED;
        }
    }
    else if(NULL != (schema_ptr = (UBYTE *)strstr((const char *)schema, (const char *)AVT_SCHEMA_RECORD_HOME_NETWORK_SEARCH_STR)))
    {
        /* CQ 1736281 */
        status = ParseCdsUri(schema, state);

        if (status == SYSTEM_STATUS_OK)
        {
            /* Set the transport Type */
            state->transport_type = UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK;
        }
    }
    else
    {
        /* CQ 1469727 */
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AVT_ParseSchema", "External URI Type"));
        state->transport_type = UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI;
        if(strlen((char *)schema) < UMR_AVT_MAX_EXTERNAL_URL_LEN)
        {
            strncpy((char *)state->transport.uri.src_uri,
                    (char *)schema, UMR_AVT_MAX_EXTERNAL_URL_LEN);
            state->speed = 1;
            state->position = 0;
            status = SYSTEM_STATUS_OK;
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AVT_ParseSchema", "URL length exceeds max length !!!"));
        }
    }

    UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AVT_ParseSchema", "status %d", status));
    return status;
}

static SYSTEM_STATUS UMRAVT_PostEventtoEngine(UBYTE *desc_to_post)
{
    STATUS status = NOT_OK;
    PL_UMR_AVT_COMMAND payload = {NULL};

    if(NULL != desc_to_post)
    {
        payload.desc = desc_to_post;
        if(OK != (status = OSQEasyPost((void *)&payload,
                          sizeof(PL_UMR_AVT_COMMAND),
                          APP_EV_QUEUE,
                          OSGetTaskID(),
                          APP_TASK,
                          EV_UMR_AVT_COMMAND)))
        {
            UMR_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE, "UMRAVT_PostEventtoEngine", \
                            "Failed to send command to engine"));
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMRAVT_PostEventtoEngine", \
                        "Input desc_to_post is NULL "));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : UMRAVT_GenerateStartPlayDesc
 *  Description   : Generates the start play descriptor to be passed to engine.
 *
 *  Parameters    : IN: uri
 *                  OUT: start_play_desc
 *
 *  Returns       : SYSTEM_STATUS_NOT_OK, SYSTEM_STATUS_OK
 *
 ******************************************************************************/
static SYSTEM_STATUS UMRAVT_GenerateStartPlayDesc(UMR_AVT_SYSTEM_STATE *uri, UBYTE **start_play_desc)
{
    SYSTEM_STATUS is_generated = SYSTEM_STATUS_OK;
    USHORT desc_length_index = 1;
    USHORT bytes_added = 0;
    UBYTE* desc = NULL;

    desc = (UBYTE *)UPNP_MGR_MemoryAllocate(COMMAND_DESC_MAX_SIZE);

    if(NULL != desc)
    {
        desc[0] = (UBYTE)UMR_AVT_COMMAND_START_PLAY;
        bytes_added = DESC_HEADER_SIZE; /* Start filling in after desc length field. */

        AddByteToDescriptor(desc,(UBYTE) uri->transport_type, &bytes_added);

        switch(uri->transport_type)
        {
            case UMR_AVT_TRANSPORT_TYPE_LIVE:
                AVT_SetServiceRefToDescriptor(&(uri->transport.live.service), desc, &bytes_added);
                break;

            case UMR_AVT_TRANSPORT_TYPE_RECORDED:
            {
                AddFolderNameToDescriptor(uri->transport.file, desc, &bytes_added);
                AddLongToDescriptor(desc, uri->position, &bytes_added);
                AddLongToDescriptor(desc, uri->speed, &bytes_added);
            }
                break;

            case UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK:
            {
                AddUdnInfoToDescriptor(uri->transport.cds,
                                       desc, &bytes_added);
                AddLongToDescriptor(desc, uri->position, &bytes_added);
                AddLongToDescriptor(desc, uri->speed, &bytes_added);
            }
                break;

            /* CQ 1469727 */
            case UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI:
            {
                AddStringToDescriptor((char *)uri->transport.uri.src_uri,
                                       desc, &bytes_added);

                if(NULL != uri->current_track_metadata)
                {
                    AddMetadataToDescriptor(uri->current_track_metadata ,
                                            desc, &bytes_added);
                }
            }
                break;

            default:
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMRAVT_GenerateStartPlayDesc", \
                         "Unknown action type p_state->transport_type %d", uri->transport_type));
                is_generated = SYSTEM_STATUS_NOT_OK;
                break;
        }
        /* Copy desc length, after actually calculating the written bytes; right after desc tag. */
        AddShortToDescriptor(desc, (bytes_added - DESC_HEADER_SIZE), &desc_length_index);

        /* Memory will be passed onto Engine and freed there. */
        *start_play_desc = desc;
    }
    else
    {
        is_generated = SYSTEM_STATUS_NOT_OK;
        UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMRAVT_GenerateStartPlayDesc", \
                           "ERROR: UPNP_MGR_MemoryAllocate failed !!"));
    }

    return is_generated;
}

/*******************************************************************************
 *
 *  Function Name : UMRAVT_GenerateStopDesc
 *  Description   : Generates the stop play descriptor to be passed to engine.
 *
 *  Parameters    : IN: p_state
 *                  OUT: stop_desc
 *
 *  Returns       : SYSTEM_STATUS_NOT_OK, SYSTEM_STATUS_OK
 *
 ******************************************************************************/
static SYSTEM_STATUS UMRAVT_GenerateStopDesc(UMR_AVT_SYSTEM_STATE *p_state, UBYTE **stop_desc)
{
    SYSTEM_STATUS is_generated = SYSTEM_STATUS_OK;
    USHORT desc_length_index = 1;
    USHORT bytes_added = 0;
    UBYTE* desc = NULL;

    desc = (UBYTE *)UPNP_MGR_MemoryAllocate(COMMAND_DESC_MAX_SIZE);

    if(NULL != desc)
    {
        desc[0] = (UBYTE)UMR_AVT_COMMAND_STOP;
        bytes_added = DESC_HEADER_SIZE; /* Start filling in after desc length field. */

        AddByteToDescriptor(desc,(UBYTE) p_state->transport_type, &bytes_added);

        switch(p_state->transport_type)
        {
            case UMR_AVT_TRANSPORT_TYPE_RB:
                AVT_SetServiceRefToDescriptor(&(p_state->transport.reviewbuf.service), desc, &bytes_added);
                break;

            case UMR_AVT_TRANSPORT_TYPE_RECORDED:
                AddFolderNameToDescriptor(p_state->transport.file, desc, &bytes_added);
                break;

            case UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK:
            {
                AddUdnInfoToDescriptor(p_state->transport.cds, desc, &bytes_added);
            }
                break;

            /* CQ 1469727 */
            case UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI:
            {
                AddStringToDescriptor((char *)p_state->transport.uri.src_uri,
                                      desc, &bytes_added);
            }
                break;

            case UMR_AVT_TRANSPORT_TYPE_LIVE:
                AVT_SetServiceRefToDescriptor(&(p_state->transport.live.service), desc, &bytes_added);
                break;

            default:
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMRAVT_GenerateStopDesc", \
                         "Unknown action type p_state->transport_type %d", p_state->transport_type));
                is_generated = SYSTEM_STATUS_NOT_OK;
                break;
        }
        /* Copy desc length, after actually calculating the written bytes; right after desc tag. */
        AddShortToDescriptor(desc, (bytes_added - DESC_HEADER_SIZE), &desc_length_index);

        /* Memory will be passed onto Engine and freed there. */
        *stop_desc = desc;
    }
    else
    {
        is_generated = SYSTEM_STATUS_NOT_OK;
        UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMRAVT_GenerateStopDesc", \
                           "ERROR: UPNP_MGR_MemoryAllocate failed !!"));
    }

    return is_generated;
}

/*******************************************************************************
 *
 *  Function Name : UMRAVT_GenerateSpeedDesc
 *  Description   : Generates the play speed descriptor to be passed to engine.
 *
 *  Parameters    : IN: p_state
 *                  OUT: speed_desc
 *
 *  Returns       : SYSTEM_STATUS_NOT_OK, SYSTEM_STATUS_OK
 *
 ******************************************************************************/
static SYSTEM_STATUS UMRAVT_GeneratePlaySpeedDesc(UMR_AVT_SYSTEM_STATE *p_state, UBYTE **play_speed_desc)
{
    SYSTEM_STATUS is_generated = SYSTEM_STATUS_OK;
    USHORT desc_length_index = 1;
    USHORT bytes_added = 0;
    UBYTE* desc = NULL;

    desc = (UBYTE *)UPNP_MGR_MemoryAllocate(COMMAND_DESC_MAX_SIZE);

    if(NULL != desc)
    {
        desc[0] = (UBYTE)UMR_AVT_COMMAND_PLAY_SPEED;
        bytes_added = DESC_HEADER_SIZE; /* Start filling in after desc length field. */

        AddLongToDescriptor(desc, p_state->speed, &bytes_added);
        AddByteToDescriptor(desc, (UBYTE) p_state->transport_type, &bytes_added);

        switch(p_state->transport_type)
        {
            case UMR_AVT_TRANSPORT_TYPE_RB:
                AVT_SetServiceRefToDescriptor(&(p_state->transport.reviewbuf.service), desc, &bytes_added);
                break;

            case UMR_AVT_TRANSPORT_TYPE_RECORDED:
                AddFolderNameToDescriptor(p_state->transport.file, desc, &bytes_added);
                break;

            case UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK:
            {
                AddUdnInfoToDescriptor(p_state->transport.cds, desc, &bytes_added);
            }
                break;

            /* CQ 1469727 */
            case UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI:
                AddStringToDescriptor((char *)p_state->transport.uri.src_uri,
                                       desc, &bytes_added);
                break;

            case UMR_AVT_TRANSPORT_TYPE_LIVE:
                AVT_SetServiceRefToDescriptor(&(p_state->transport.live.service), desc, &bytes_added);
                break;

            default:
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMRAVT_GeneratePlaySpeedDesc", \
                         "Unknown action type p_state->transport_type %d", p_state->transport_type));
                is_generated = SYSTEM_STATUS_NOT_OK;
                break;
        }
        /* Copy desc length, after actually calculating the written bytes; right after desc tag. */
        AddShortToDescriptor(desc, (bytes_added - DESC_HEADER_SIZE), &desc_length_index);

        /* Memory will be passed onto Engine and freed there. */
        *play_speed_desc = desc;
    }
    else
    {
        is_generated = SYSTEM_STATUS_NOT_OK;
        UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMRAVT_GeneratePlaySpeedDesc", \
                           "ERROR: UPNP_MGR_MemoryAllocate failed !!"));
    }

    return is_generated;
}

/*******************************************************************************
 *
 *  Function Name : UMRAVT_GenerateGetMediaInfoDesc
 *  Description   : Generates the get media info descriptor to be passed to engine.
 *
 *  Parameters    : IN: p_state
 *                  OUT: get_media_info_desc
 *
 *  Returns       : SYSTEM_STATUS_NOT_OK, SYSTEM_STATUS_OK
 *
 ******************************************************************************/
static SYSTEM_STATUS UMRAVT_GenerateGetMediaInfoDesc(UMR_AVT_SYSTEM_STATE *p_state, UBYTE **get_media_info_desc)
{
    SYSTEM_STATUS is_generated = SYSTEM_STATUS_OK;
    USHORT desc_length_index = 1;
    USHORT bytes_added = 0;
    UBYTE* desc = NULL;

    desc = (UBYTE *)UPNP_MGR_MemoryAllocate(COMMAND_DESC_MAX_SIZE);

    if(NULL != desc)
    {
        desc[0] = (UBYTE)UMR_AVT_COMMAND_GET_MEDIA_INFO;
        bytes_added = DESC_HEADER_SIZE; /* Start filling in after desc length field. */

        AddByteToDescriptor(desc, (UBYTE) p_state->transport_type, &bytes_added);

        switch(p_state->transport_type)
        {
            /* CQ 1460564*/
            case UMR_AVT_TRANSPORT_TYPE_LIVE:
                AVT_SetServiceRefToDescriptor(&(p_state->transport.live.service), desc, &bytes_added);
                break;

            case UMR_AVT_TRANSPORT_TYPE_RB:
                AVT_SetServiceRefToDescriptor(&(p_state->transport.reviewbuf.service), desc, &bytes_added);
                break;

            case UMR_AVT_TRANSPORT_TYPE_RECORDED:
                AddFolderNameToDescriptor(p_state->transport.file, desc, &bytes_added);
                break;

            case UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK:
            {
                AddUdnInfoToDescriptor(p_state->transport.cds, desc, &bytes_added);
            }
                break;

            default:
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMRAVT_GenerateGetMediaInfoDesc", \
                         "Unknown action type p_state->transport_type %d", p_state->transport_type));
                is_generated = SYSTEM_STATUS_NOT_OK;
                break;
        }
        /* Copy desc length, after actually calculating the written bytes; right after desc tag. */
        AddShortToDescriptor(desc, (bytes_added - DESC_HEADER_SIZE), &desc_length_index);

        /* Memory will be passed onto Engine and freed there. */
        *get_media_info_desc = desc;
    }
    else
    {
        is_generated = SYSTEM_STATUS_NOT_OK;
        UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMRAVT_GenerateGetMediaInfoDesc", \
                           "ERROR: UPNP_MGR_MemoryAllocate failed !!"));
    }

    return is_generated;
}

/*******************************************************************************
 *
 *  Function Name : UMRAVT_GenerateSeekDesc
 *  Description   : Generates the stop play descriptor to be passed to engine.
 *
 *  Parameters    : IN: p_state
 *                  OUT: seek_desc
 *
 *  Returns       : SYSTEM_STATUS_NOT_OK, SYSTEM_STATUS_OK
 *
 ******************************************************************************/
static SYSTEM_STATUS UMRAVT_GenerateSeekDesc(UMR_AVT_SYSTEM_STATE *p_state, UBYTE **seek_desc)
{
    SYSTEM_STATUS is_generated = SYSTEM_STATUS_OK;
    USHORT desc_length_index = 1;
    USHORT bytes_added = 0;
    UBYTE* desc = NULL;

    desc = (UBYTE *)UPNP_MGR_MemoryAllocate(COMMAND_DESC_MAX_SIZE);

    if(NULL != desc)
    {
        desc[0] = (UBYTE)UMR_AVT_COMMAND_PLAY_JUMP;
        bytes_added = DESC_HEADER_SIZE; /* Start filling in after desc length field. */

        AddLongToDescriptor(desc, p_state->position, &bytes_added);
        AddByteToDescriptor(desc, (UBYTE) p_state->transport_type, &bytes_added);

        switch(p_state->transport_type)
        {
            case UMR_AVT_TRANSPORT_TYPE_RECORDED:
                AddFolderNameToDescriptor(p_state->transport.file, desc, &bytes_added);
                break;

            case UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK:
            {
                AddUdnInfoToDescriptor(p_state->transport.cds, desc, &bytes_added);
            }
                break;

            case UMR_AVT_TRANSPORT_TYPE_LIVE:
                AVT_SetServiceRefToDescriptor(&(p_state->transport.live.service), desc, &bytes_added);
                break;

            default:
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMRAVT_GenerateSeekDesc", \
                         "Unknown action type p_state->transport_type %d", p_state->transport_type));
                is_generated = SYSTEM_STATUS_NOT_OK;
                break;
        }
        /* Copy desc length, after actually calculating the written bytes; right after desc tag. */
        AddShortToDescriptor(desc, (bytes_added - DESC_HEADER_SIZE), &desc_length_index);

        /* Memory will be passed onto Engine and freed there. */
        *seek_desc = desc;
    }
    else
    {
        is_generated = SYSTEM_STATUS_NOT_OK;
        UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMRAVT_GenerateSeekDesc", \
                           "ERROR: UPNP_MGR_MemoryAllocate failed !!"));
    }

    return is_generated;
}

/*******************************************************************************
 *
 *  Function Name : AVT_PRV_AVTSpeedToPlayer
 *  Description   : Converts the input speed to desired form.
 *
 *  Parameters    : IN: speed
 *                  OUT: value
 *
 *  Returns       : SYSTEM_STATUS_OK, SYSTEM_STATUS_NOT_OK
 *
 ******************************************************************************/
static SYSTEM_STATUS AVT_PRV_AVTSpeedToPlayer(char *speed, LONG *value)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_OK;
    LONG l_rtn_value = 0;
    LONG difference = 0;
    USHORT str_len = 0;

    str_len = strnlen_s((const char *)speed, AVT_SPEED_PARAM_MAX_LEN);

    if (strcmp((const char *)speed, (const char *)"-32") == 0)
    {
       l_rtn_value = AVT_SESSION_SPEED_REWx32;
    }
    else if (strcmp((const char *)speed, (const char *)"-30") == 0)
    {
       l_rtn_value = AVT_SESSION_SPEED_REWx30;
    }
    else if (strcmp((const char *)speed, (const char *)"-16") == 0)
    {
       l_rtn_value = AVT_SESSION_SPEED_REWx16;
    }
    else if (strcmp((const char *)speed, (const char *)"-8") == 0)
    {
        l_rtn_value = AVT_SESSION_SPEED_REWx8;
    }
    else if (strcmp((const char *)speed, (const char *)"-4") == 0)
    {
        l_rtn_value = AVT_SESSION_SPEED_REWx4;
    }
    else if (strcmp((const char *)speed, (const char *)"-2") == 0)
    {
        l_rtn_value = AVT_SESSION_SPEED_REWx2;
    }
    else if (strcmp((const char *)speed, (const char *)"0") == 0)
    {
        l_rtn_value = AVT_SESSION_SPEED_PAUSE;
    }
    else if ((EOK == strncmp_s((const char *)speed, str_len, "1",
            str_len, (int *)&difference)) && (0 == difference))
    {
        l_rtn_value = AVT_SESSION_SPEED_PLAY;
    }
    else if ((EOK == strncmp_s((const char *)speed, str_len, "1/10",
            str_len, (int *)&difference)) && (0 == difference))
    {
        l_rtn_value = AVT_SESSION_SPEED_FFxBY10;
    }
    else if ((EOK == strncmp_s((const char *)speed, str_len, "1/4",
            str_len, (int *)&difference)) && (0 == difference))
    {
        l_rtn_value = AVT_SESSION_SPEED_FFxBY4;
    }
    else if ((EOK == strncmp_s((const char *)speed, str_len, "1/2",
            str_len, (int *)&difference)) && (0 == difference))
    {
        l_rtn_value = AVT_SESSION_SPEED_FFxBY2;
    }
    else if (strcmp((const char *)speed, (const char *)"2") == 0)
    {
        l_rtn_value = AVT_SESSION_SPEED_FFx2;
    }
    else if (strcmp((const char *)speed, (const char *)"4") == 0)
    {
        l_rtn_value = AVT_SESSION_SPEED_FFx4;
    }
    else if (strcmp((const char *)speed, (const char *)"8") == 0)
    {
        l_rtn_value = AVT_SESSION_SPEED_FFx8;
    }
    else if (strcmp((const char *)speed, (const char *)"16") == 0)
    {
        l_rtn_value = AVT_SESSION_SPEED_FFx16;
    }
    else if (strcmp((const char *)speed, (const char *)"30") == 0)
    {
        l_rtn_value = AVT_SESSION_SPEED_FFx30;
    }
    else if (strcmp((const char *)speed, (const char *)"32") == 0)
    {
        l_rtn_value = AVT_SESSION_SPEED_FFx32;
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AVT_PRV_AVTSpeedToPlayer", \
                    "Invalid Speed value given!%s ",speed ));
        l_status = SYSTEM_STATUS_NOT_OK;
    }

    *value = l_rtn_value;
    UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AVT_PRV_AVTSpeedToPlayer", \
             "input speed = %s, output speed = %d", speed, l_rtn_value));

    return l_status;
}

/*******************************************************************************
 *
 *  Function Name : AVT_GetSeekTargetVal
 *  Description   : Reads seek target values.
 *
 *  Parameters    : IN: in_position, seek target string
 *                  OUT: *position, converted position value
 *
 *  Returns       : OK, NOT_OK
 *
 ******************************************************************************/
/* ULive01287782 */
static STATUS AVT_GetSeekTargetVal(const DOMString in_position, LONG *position, BOOL is_abs)
{
    STATUS status = OK;
    USHORT hours = 0u;
    USHORT mins = 0u;
    USHORT secs = 0u;
    USHORT input_items_matched = 0u;
    BOOL has_negative_sign = FALSE;
    LONG pos = 0u;

    /*In case of relative time - sign will be prefixed hence getting string
    by skipping - sign*/

    if (*in_position == '-')
    {
        if (is_abs) /*CQ1934581*/
        {
            status = NOT_OK;
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"AVT_GetSeekTargetVal", \
                            "Error - Negative seek targets are invalid for Absolute time units! \n"));
        }
        else
        {
            in_position++;
            has_negative_sign = TRUE;
        }
    }

    if (OK == status)
    {
        /* read absolute time values */
        input_items_matched = sscanf((const char *)in_position, "%hu:%2hu:%2hu", &hours, &mins, &secs);

        /* Seek params and thier range check */
        if((3u == input_items_matched) && ((hours < 24u) && (mins < 60u) && (secs < 60u)))
        {
            /* All three input items are formatted successfully */
            pos =(ULONG)((hours * (MIN_IN_HOUR * SEC_IN_MINUTE) +
                                     mins * SEC_IN_MINUTE + secs) * 1000);

            if (has_negative_sign)
            {
                *position = (-pos);
            }
            else
            {
                /*For Relative time allowed positive value is zero */
                if ((!is_abs) && (pos > 0))
                {
                    status = NOT_OK;
                }
                else
                {
                    *position = pos;
                }
            }

            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"AVT_GetSeekTargetVal", \
                                "position = %d\n", *position));
        }
        else
        {
            status = NOT_OK;
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"AVT_GetSeekTargetVal", \
                                "position recevied is Invalid !: input_items_matched = %d, hours = %d, mins= %d, secs = %d, in_position = %s\n", \
                                input_items_matched, hours, mins, secs, (const char *)in_position));
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : UMR_AVT_ParseUri
 *  Description   : Parses the received URI to get the required data.
 *
 *  Parameters    : IN: action_request
 *                  OUT: uri
 *
 *  Returns       : SYSTEM_STATUS_OK, SYSTEM_STATUS_NOT_OK
 *
 ******************************************************************************/
static SYSTEM_STATUS UMR_AVT_ParseUri(SYSTEMUTIL_XML_Node_t action_request, UMR_AVT_SYSTEM_STATE *uri)
{
    SYSTEM_STATUS  status = SYSTEM_STATUS_OK;
    UBYTE *uri_str = NULL;

    UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_AVT_ParseUri", "entry  !!!"));

    uri_str = (UBYTE *)UMR_XML_UTIL_GetElementValueByTagName(
                                    (SYSTEMUTIL_XML_Document_t)action_request->ownerDocument,
                                    (const DOMString)("CurrentURI"));
    if(uri_str != NULL)
    {
        status = AVT_ParseSchema(uri_str, uri);

        /* CQ 1479510 */
        UMR_MEM_POOL_FreeMemory((void *)uri_str);
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_AVT_ParseUri", \
                   "URI passed as NULL.No specific Upnp error for this. PLease check !!!"));
        status = SYSTEM_STATUS_NOT_OK;
    }

    return status;
}


BOOL UMR_AVT_IsOTTService(UMR_AVT_SYSTEM_STATE *sys_state)
{
    if((sys_state->transport_type == UMR_AVT_TRANSPORT_TYPE_LIVE) &&
       (sys_state->delivery_type == SERVICE_DELIVERY_TYPE_IP) &&
       (sys_state->delivery_sub_type == SERVICE_DEL_SUB_TYPE_ABR))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}

/*******************************************************************************
 *
 *  Function Name : UMR_AVT_GenerateStopParams
 *  Description   : Parses the received URI to get the required data.
 *
 *  Parameters    : IN: action_request
 *                  OUT: p_stop
 *
 *  Returns       : SYSTEM_STATUS_OK, SYSTEM_STATUS_NOT_OK
 *
 ******************************************************************************/
static SYSTEM_STATUS UMR_AVT_GenerateStopParams(SYSTEMUTIL_XML_Node_t action_request, UMR_AVT_SYSTEM_STATE *p_stop)
{
    SYSTEM_STATUS            status = SYSTEM_STATUS_OK;

    /* Updated stop to system state */
    p_stop->transport_type = f_system_state.transport_type;
    p_stop->speed = f_system_state.speed;
    p_stop->transport_error = f_system_state.transport_error;
    p_stop->signal_state    = f_system_state.signal_state;

    if(f_system_state.transport_type == UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK)
    {
        /* copying udn */
        memzero_s(p_stop->transport.cds.udn,
                  UMR_AVT_MAX_UDN_SIZE);
        strncpy_s((char *)p_stop->transport.cds.udn,
                  UMR_AVT_MAX_UDN_SIZE,
                  (const char *)f_system_state.transport.cds.udn,
                  UMR_AVT_MAX_UDN_STR_LEN);

        /* copying folder name */
        memzero_s(p_stop->transport.cds.file.folder_name,
                  UMR_AVT_MAX_FOLDER_NAME_SIZE);
        strncpy_s((char *)p_stop->transport.cds.file.folder_name,
                  UMR_AVT_MAX_FOLDER_NAME_SIZE,
                  (const char *)f_system_state.transport.cds.file.folder_name,
                  (UMR_AVT_MAX_FOLDER_NAME_SIZE - 1));
    }
    else if(f_system_state.transport_type == UMR_AVT_TRANSPORT_TYPE_RECORDED)
    {
        /* CQ 1271705 */
        memset(p_stop->transport.file.folder_name, 0,
               UMR_AVT_MAX_FOLDER_NAME_SIZE);
        strncpy((char *)p_stop->transport.file.folder_name,
                (const char *)f_system_state.transport.file.folder_name,
                (UMR_AVT_MAX_FOLDER_NAME_SIZE - 1));
    }
    else if(f_system_state.transport_type == UMR_AVT_TRANSPORT_TYPE_RB)
    {
        AVT_GetServiceRefFromSystemState(&(p_stop->transport.reviewbuf.service), UMR_AVT_TRANSPORT_TYPE_RB);
    }
    else if(f_system_state.transport_type == UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI)
    {
        /* CQ 1469727 */
        AVT_GetExtUriFromSystemState(p_stop->transport.uri.src_uri);
        AVT_GetUriMetadataFromSystemState(&(p_stop->current_track_metadata));
    }
    else if(UMR_AVT_IsOTTService(&f_system_state) == TRUE)
    {
        AVT_GetServiceRefFromSystemState(&(p_stop->transport.live.service), UMR_AVT_TRANSPORT_TYPE_LIVE);
    }
    else if (f_system_state.transport_type == UMR_AVT_TRANSPORT_TYPE_LIVE)
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_GenerateStopParams", \
               "ERROR: Stop on Transport_type live is not possible not OTT services!! "));
        status = SYSTEM_STATUS_NOT_OK;
    }
    else
    {
        status = SYSTEM_STATUS_NOT_OK;
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_GenerateStopParams", \
               "Transport_type does not match live, record or RB"));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : UMR_AVT_GenerateSpeedParams
 *  Description   : Parses the received URI to get the required data.
 *
 *  Parameters    : IN: action_request
 *                  OUT: p_speed
 *
 *  Returns       : SYSTEM_STATUS_OK, SYSTEM_STATUS_NOT_OK
 *
 ******************************************************************************/
static SYSTEM_STATUS UMR_AVT_GenerateSpeedParams(SYSTEMUTIL_XML_Node_t action_request, UMR_AVT_SYSTEM_STATE *p_speed)
{
    SYSTEM_STATUS            status = SYSTEM_STATUS_NOT_OK;
    const DOMString given_speed     = NULL;
    LONG l_playerSpeed              = 0;

    /*get and check the speed requested */
    given_speed = UMR_XML_UTIL_GetElementValueByTagName((SYSTEMUTIL_XML_Document_t)action_request->ownerDocument, (const DOMString)("Speed"));

    if(given_speed != NULL)
    {
        if(SYSTEM_STATUS_OK == AVT_PRV_AVTSpeedToPlayer((char*)given_speed, &l_playerSpeed) )
        {
            /* Updated speed to system state */
            p_speed->speed = l_playerSpeed;
            p_speed->position = f_system_state.position;
            p_speed->transport_type  = f_system_state.transport_type;
            p_speed->transport_error = f_system_state.transport_error;
            p_speed->signal_state    = f_system_state.signal_state;

            if(f_system_state.transport_type == UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK)
            {
                status = SYSTEM_STATUS_OK;
                /* copying udn */
                memzero_s(p_speed->transport.cds.udn,
                          UMR_AVT_MAX_UDN_SIZE);
                strncpy_s((char *)p_speed->transport.cds.udn,
                          UMR_AVT_MAX_UDN_SIZE,
                          (const char *)f_system_state.transport.cds.udn,
                          UMR_AVT_MAX_UDN_STR_LEN);

                /* copying folder name */
                memzero_s(p_speed->transport.cds.file.folder_name,
                          UMR_AVT_MAX_FOLDER_NAME_SIZE);
                strncpy_s((char *)p_speed->transport.cds.file.folder_name,
                          UMR_AVT_MAX_FOLDER_NAME_SIZE,
                          (const char *)f_system_state.transport.cds.file.folder_name,
                          (UMR_AVT_MAX_FOLDER_NAME_SIZE - 1));
            }
            else if(f_system_state.transport_type == UMR_AVT_TRANSPORT_TYPE_RECORDED)
            {
                status = SYSTEM_STATUS_OK;
                /* CQ 1271705 */
                memset(p_speed->transport.file.folder_name, 0,
                       UMR_AVT_MAX_FOLDER_NAME_SIZE);
                strncpy((char *)p_speed->transport.file.folder_name,
                        (const char *)f_system_state.transport.file.folder_name,
                        (UMR_AVT_MAX_FOLDER_NAME_SIZE - 1));
            }
            else if(f_system_state.transport_type == UMR_AVT_TRANSPORT_TYPE_RB)
            {
                status = SYSTEM_STATUS_OK;
                AVT_GetServiceRefFromSystemState(&(p_speed->transport.reviewbuf.service),UMR_AVT_TRANSPORT_TYPE_RB);
            }
            else if(f_system_state.transport_type == UMR_AVT_TRANSPORT_TYPE_LIVE)
            {
                /* Speed 0 will be handles as part of Pause command. */
                if((l_playerSpeed < UMR_AVT_SPEED_PAUSE)&&(UMR_AVT_IsOTTService(&f_system_state) == FALSE))
                {
                    AVT_GetServiceRefFromSystemState(&(p_speed->transport.reviewbuf.service), UMR_AVT_TRANSPORT_TYPE_LIVE);
                    p_speed->transport_type  = UMR_AVT_TRANSPORT_TYPE_RB;
                    status = SYSTEM_STATUS_OK;
                }
                else if(UMR_AVT_IsOTTService(&f_system_state) == TRUE)
                {
                    if(l_playerSpeed == AVT_SESSION_SPEED_PLAY)
                    {
                        AVT_GetServiceRefFromSystemState(&(p_speed->transport.live.service),UMR_AVT_TRANSPORT_TYPE_LIVE);
                        status = SYSTEM_STATUS_OK;
                    }
                    else
                    {
                        status = AVT_STATUS_NOT_ALLOWED_SPEED;
                        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_GenerateSpeedParams", \
                               "Illegal Speed: other than play Speed of 1 others are not supported for OTT Live playback.!"));
                    }
                }
                else
                {
                    status = SYSTEM_STATUS_NOT_OK;
                    UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_GenerateSpeedParams", \
                           "Illegal Action: FF Speed not supported for Live stream.! "));
                }
            }
            else if(f_system_state.transport_type == UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI)
            {
                /* CQ 1469727 */
                status = SYSTEM_STATUS_OK;
                AVT_GetExtUriFromSystemState(p_speed->transport.uri.src_uri);
                AVT_GetUriMetadataFromSystemState(&(p_speed->current_track_metadata));
            }
            else
            {
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_GenerateSpeedParams", \
                           "Transport type is not of type live, record or RB. "));
                status = SYSTEM_STATUS_NOT_OK;
            }
        }
        else
        {
            status = AVT_STATUS_INVALID_ARGS;
            UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_AVT_GenerateSpeedParams", \
                       "Mapping of AVT_PRV_AVTSpeedToPlayer failed. Please check it. "));
        }
        (void)UMR_MEM_POOL_FreeMemory((void *)given_speed); /* CQ 1479510 */
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_AVT_GenerateSpeedParams", \
                   "Input speed is NULL. Please check it. "));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_AVT_GenerateSpeedParams", \
                                       "EXIT return status 0x%X ",status));
    return status;
}

/*******************************************************************************
 *  Function Name : AVT_ParseSeekTargetValues
 *  Description   : Read seek parameters.
 *
 *  Parameters    : IN: action_request
 *                  OUT: p_pos
 *
 *  Returns       : SYSTEM_STATUS_OK, if SUCCESS
                    SYSTEM_STATUS_NOT_OK, if XML request is invalid
                    AVT_STATUS_INVALID_ARGS, if Iinvalid Seek Mode
                    AVT_ERR_ILLEGAL_SEEK_TARGET, if Illegal Seek Target Values
 ******************************************************************************/
static SYSTEM_STATUS AVT_ParseSeekTargetValues(SYSTEMUTIL_XML_Node_t action_request,UMR_AVT_SYSTEM_STATE *p_pos,
                                               UBYTE modes_permitted)
{
    SYSTEM_STATUS sys_status = AVT_ERR_ILLEGAL_SEEK_TARGET;
    STATUS status = NOT_OK;
    const DOMString given_position  = NULL;
    LONG l_position                = 0;
    const DOMString givenUnit       = NULL;

    givenUnit = UMR_XML_UTIL_GetElementValueByTagName((SYSTEMUTIL_XML_Document_t)action_request->ownerDocument, (const DOMString)("Unit"));
    /* Get the requested position. */
    given_position = UMR_XML_UTIL_GetElementValueByTagName((SYSTEMUTIL_XML_Document_t)action_request->ownerDocument, (const DOMString)("Target"));

    if((NULL != givenUnit)&&(NULL != given_position))
    {
        /*Abs time is not supported for Live*/
        if(strcmp("ABS_TIME", (const char*)givenUnit) == 0)
        {
            if(modes_permitted & UMR_AVT_SEEK_MODE_ABS_TIME_SUPPORTED)
            {
                status = AVT_GetSeekTargetVal(given_position, &l_position,TRUE);
                if(status != OK)
                {
                    UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AVT_ParseSeekTargetValues", \
                               "invalid seek target values"));
                }
            }
            else
            {
                sys_status = AVT_ERR_NON_ALLOWED_USE;
            }
        }
        else if(strcmp("REL_TIME", (const char*)givenUnit) == 0)
        {
            if(modes_permitted & UMR_AVT_SEEK_MODE_REL_TIME_SUPPORTED)
            {
                status = AVT_GetSeekTargetVal(given_position, &l_position,FALSE);
                if(status != OK)
                {
                    UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AVT_ParseSeekTargetValues", \
                               "invalid seek target values"));
                }
            }
            else
            {
                sys_status = AVT_ERR_NON_ALLOWED_USE;
            }
        }
        else
        {
           /* REL_TIME is only for OTT service and seek mode other than ABS_TIME and REL_TIME,
           AVT says 710: Seek mode not supported */
            sys_status = AVT_STATUS_INVALID_ARGS;
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"AVT_ParseSeekTargetValues", "Invalid Unit type received !"));
        }

        if(status == OK)
        {
            /* Updated speed to system state */
            p_pos->position = l_position;
            p_pos->speed = f_system_state.speed;
            p_pos->transport_type = f_system_state.transport_type;
            p_pos->transport_error = f_system_state.transport_error;
            p_pos->signal_state = f_system_state.signal_state;

            if(f_system_state.transport_type == UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK)
            {
                /* copying udn */
                memzero_s(p_pos->transport.cds.udn,
                          UMR_AVT_MAX_UDN_SIZE);
                strncpy_s((char *)p_pos->transport.cds.udn,
                          UMR_AVT_MAX_UDN_SIZE,
                          (const char *)f_system_state.transport.cds.udn,
                          UMR_AVT_MAX_UDN_STR_LEN);

                /* copying folder name */
                memzero_s(p_pos->transport.cds.file.folder_name,
                          UMR_AVT_MAX_FOLDER_NAME_SIZE);
                strncpy_s((char *)p_pos->transport.cds.file.folder_name,
                          UMR_AVT_MAX_FOLDER_NAME_SIZE,
                          (const char *)f_system_state.transport.cds.file.folder_name,
                          (UMR_AVT_MAX_FOLDER_NAME_SIZE - 1));
            }
            else if(p_pos->transport_type == UMR_AVT_TRANSPORT_TYPE_RECORDED)
            {
                /* copy the folder path and speed */
                /* CQ 1271705 */
                memset(p_pos->transport.file.folder_name, 0,
                       UMR_AVT_MAX_FOLDER_NAME_SIZE);
                strncpy((char *)p_pos->transport.file.folder_name,
                        (const char *)f_system_state.transport.file.folder_name,
                        (UMR_AVT_MAX_FOLDER_NAME_SIZE - 1));
            }
            else if(p_pos->transport_type == UMR_AVT_TRANSPORT_TYPE_LIVE)
            {
                AVT_GetServiceRefFromSystemState(&(p_pos->transport.live.service), UMR_AVT_TRANSPORT_TYPE_LIVE);
            }
            /* successfully generated seek target values */
            sys_status = SYSTEM_STATUS_OK;
        }
    }
    else
    {
        status = SYSTEM_STATUS_NOT_OK;
        UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "AVT_ParseSeekTargetValues", \
                                   "Unit tag or position missing in request!!!!"));
    }

    if(given_position)
    {
        UMR_MEM_POOL_FreeMemory((void *)given_position); /* CQ 1479510 */
    }
    if(givenUnit)
    {
        UMR_MEM_POOL_FreeMemory((void *)givenUnit); /* CQ 1479510 */
    }

    return sys_status;
}

/*******************************************************************************
 *
 *  Function Name : UMR_AVT_GenerateSeekParams
 *  Description   : Parses the received URI to get the required data.
 *
 *  Parameters    : IN: action_request
 *                  OUT: p_pos
 *
 *  Returns       : SYSTEM_STATUS_OK, SYSTEM_STATUS_NOT_OK
 *
 ******************************************************************************/
static SYSTEM_STATUS UMR_AVT_GenerateSeekParams(SYSTEMUTIL_XML_Node_t action_request, UMR_AVT_SYSTEM_STATE *p_pos)
{
    SYSTEM_STATUS  status = SYSTEM_STATUS_NOT_OK;

    /* ULive01287782 */
    /* For LIVE(Non OTT services) , RB content, External URI SEEK not supported */
    if((f_system_state.transport_type == UMR_AVT_TRANSPORT_TYPE_RECORDED) ||
       (f_system_state.transport_type == UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK))
    {
        /* Only for RECORDED/PLAYBACK/ OTT services content we do processing of Seek parameters */
        status = AVT_ParseSeekTargetValues(action_request, p_pos,UMR_AVT_SEEK_MODE_ABS_TIME_SUPPORTED);
    }
    else if(UMR_AVT_IsOTTService(&f_system_state) == TRUE)
    {
        status = AVT_ParseSeekTargetValues(action_request, p_pos,UMR_AVT_SEEK_MODE_REL_TIME_SUPPORTED);
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_GenerateSeekParams", \
                   "SEEK is not possible on LIVE/RB content.!!!"));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : UMR_AVT_GeneratePauseParams
 *  Description   : Generates the params required to send pause commnand to engine.
 *
 *  Parameters    : IN: action_request
 *                  OUT: p_speed
 *
 *  Returns       : SYSTEM_STATUS_OK, SYSTEM_STATUS_NOT_OK
 *
 ******************************************************************************/
static SYSTEM_STATUS UMR_AVT_GeneratePauseParams(SYSTEMUTIL_XML_Node_t action_request, UMR_AVT_SYSTEM_STATE *p_pause)
{
    SYSTEM_STATUS   status = SYSTEM_STATUS_OK;
    UMR_AVT_SYSTEM_STATE *sys_state = &f_system_state;

    /* Updated speed "0" to system state for Pause action. */
    p_pause->speed = UMR_AVT_SPEED_PAUSE;
    p_pause->transport_error = sys_state->transport_error;
    p_pause->signal_state    = sys_state->signal_state;
    p_pause->transport_type  = sys_state->transport_type;

    switch(sys_state->transport_type)
    {
        case UMR_AVT_TRANSPORT_TYPE_RECORDED:
        {
            /* CQ 1271705 */
            memset(p_pause->transport.file.folder_name, 0,
                   UMR_AVT_MAX_FOLDER_NAME_SIZE);
            strncpy((char *)p_pause->transport.file.folder_name,
                    (const char *)f_system_state.transport.file.folder_name,
                    (UMR_AVT_MAX_FOLDER_NAME_SIZE - 1));
        }
        break;

        case UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK:
        {
            /* copying udn */
            memzero_s(p_pause->transport.cds.udn,
                      UMR_AVT_MAX_UDN_SIZE);
            strncpy_s((char *)p_pause->transport.cds.udn,
                      UMR_AVT_MAX_UDN_SIZE,
                      (const char *)f_system_state.transport.cds.udn,
                      UMR_AVT_MAX_UDN_STR_LEN);

            /* copying folder name */
            memzero_s(p_pause->transport.cds.file.folder_name,
                      UMR_AVT_MAX_FOLDER_NAME_SIZE);
            strncpy_s((char *)p_pause->transport.cds.file.folder_name,
                      UMR_AVT_MAX_FOLDER_NAME_SIZE,
                      (const char *)f_system_state.transport.cds.file.folder_name,
                      (UMR_AVT_MAX_FOLDER_NAME_SIZE - 1));
        }
            break;

        case UMR_AVT_TRANSPORT_TYPE_LIVE:
        {
            /*For OTT services it can be paused but it will not genrearates RB as it will be
                network pause and hence transport type will be live*/
            if(UMR_AVT_IsOTTService(sys_state))
            {
                AVT_GetServiceRefFromSystemState(&(p_pause->transport.live.service),
                                                 UMR_AVT_TRANSPORT_TYPE_LIVE);
            }
            else
            {
               /* Pause requested while playing live stream. But pass it as RB in the desc;
                  since Pause action generates a RB internally on Live stream. */
                AVT_GetServiceRefFromSystemState(&(p_pause->transport.reviewbuf.service),
                                                 UMR_AVT_TRANSPORT_TYPE_LIVE);
                p_pause->transport_type = UMR_AVT_TRANSPORT_TYPE_RB;
            }
        }
        break;

        case UMR_AVT_TRANSPORT_TYPE_RB:
        {
            AVT_GetServiceRefFromSystemState(&(p_pause->transport.reviewbuf.service),
                                             UMR_AVT_TRANSPORT_TYPE_RB);
        }
        break;

        /* CQ 1469727 */
        case UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI:
        {
            AVT_GetExtUriFromSystemState(p_pause->transport.uri.src_uri);
        }
        break;

        default:
        {
            status = SYSTEM_STATUS_NOT_OK;
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_GeneratePauseParams", \
                       "Transport type is not valid !!"));
        }
        break;
    }
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_AVT_GeneratePauseParams", \
                                       "EXIT return status 0x%X ",status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : UMR_AVT_GenerateGetMediaInfoParams
 *  Description   : Generates the params required to send getmediainfo commnand to engine.
 *
 *  Parameters    : IN: action_request - Action request document
 *                  OUT: p_get_media_info - AVT state values necessary for getmediainfo command
 *
 *  Returns       : SYSTEM_STATUS_OK, SYSTEM_STATUS_NOT_OK
 *
 ******************************************************************************/
static SYSTEM_STATUS UMR_AVT_GenerateGetMediaInfoParams(SYSTEMUTIL_XML_Node_t action_request,
                                      UMR_AVT_SYSTEM_STATE *p_get_media_info)
{
    SYSTEM_STATUS   status = SYSTEM_STATUS_OK;

    p_get_media_info->transport_type  = f_system_state.transport_type;

    if(f_system_state.transport_type == UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK)
    {
        /* copying udn */
        memzero_s(p_get_media_info->transport.cds.udn,
                  UMR_AVT_MAX_UDN_SIZE);
        strncpy_s((char *)p_get_media_info->transport.cds.udn,
                  UMR_AVT_MAX_UDN_SIZE,
                  (const char *)f_system_state.transport.cds.udn,
                  UMR_AVT_MAX_UDN_STR_LEN);

        /* copying folder name */
        memzero_s(p_get_media_info->transport.cds.file.folder_name,
                  UMR_AVT_MAX_FOLDER_NAME_SIZE);
        strncpy_s((char *)p_get_media_info->transport.cds.file.folder_name,
                  UMR_AVT_MAX_FOLDER_NAME_SIZE,
                  (const char *)f_system_state.transport.cds.file.folder_name,
                  (UMR_AVT_MAX_FOLDER_NAME_SIZE - 1));
    }
    else if(f_system_state.transport_type == UMR_AVT_TRANSPORT_TYPE_RECORDED)
    {
        strncpy((char *)p_get_media_info->transport.file.folder_name,
                (const char *)f_system_state.transport.file.folder_name,
                strlen((const char *)f_system_state.transport.file.folder_name));
    }
    else if(f_system_state.transport_type == UMR_AVT_TRANSPORT_TYPE_RB)
    {
        AVT_GetServiceRefFromSystemState(&(p_get_media_info->transport.reviewbuf.service),
                                         UMR_AVT_TRANSPORT_TYPE_RB);

    }
    else if(f_system_state.transport_type == UMR_AVT_TRANSPORT_TYPE_LIVE)/* CQ 1460564*/
    {
        AVT_GetServiceRefFromSystemState(&(p_get_media_info->transport.live.service),
                                          UMR_AVT_TRANSPORT_TYPE_LIVE);
    }
    else
    {
        status = SYSTEM_STATUS_NOT_OK;
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_GenerateGetMediaInfoParams", \
                   "Transport type is Invalid  "));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_AVT_GenerateGetMediaInfoParams", \
                                       "EXIT return status 0x%X ",status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : UMR_AVT_ActionSetTransportUriHandler
 *  Description   : Event handler for Set transport URI action.
 *
 *  Parameters    : IN: event
 *                  OUT: payload
 *
 *  Returns       : void
 *
 ******************************************************************************/
static SYSTEM_STATUS UMR_AVT_ActionSetTransportUri(UMR_EVENT event, void *payload)
{
    UMR_AVT_PL_ACTION_REQUEST   *avt_payload = NULL;
    UMR_AVT_SYSTEM_STATE         uri_params = {
                                    UMR_AVT_TRANSPORT_TYPE_LIVE,
                                    {{{0, 0, 0, 0}}},
                                    AVT_ERROR_NO_ERROR,
                                    0,
                                    1,
                                    0};;
    SYSTEMALARM_ALARM_INFO       actionAlarm;
    SYSTEM_STATUS                status = SYSTEM_STATUS_OK;
    ULONG                         errorCode = AVT_ERR_ACTION_FAILED;
    UBYTE                        *start_play_desc = NULL;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_AVT_ActionSetTransportUri", \
                           "ENTRY : Event %u", event));

    avt_payload = (UMR_AVT_PL_ACTION_REQUEST *)payload;
    if(NULL != avt_payload)
    {
        status = UMR_AVT_ParseUri((SYSTEMUTIL_XML_Node_t)avt_payload->action_request, &uri_params);

        /* CQ 1469727 Parse metadata */
        UMR_AVT_ParseCurrentTrackMetadata((SYSTEMUTIL_XML_Node_t)avt_payload->action_request,
                                           &uri_params);
        if(SYSTEM_STATUS_OK == status)
        {
            /* CQ 1479510 */
            AVT_SetPendingRequestParams(&(f_pending_req), &uri_params, avt_payload, event,
                                        UMR_AVT_REQ_STATE_AWAITING_ACCP);

            if(SYSTEM_STATUS_OK == UMRAVT_GenerateStartPlayDesc(&uri_params, &start_play_desc))
            {
                status = UMRAVT_PostEventtoEngine(start_play_desc);

                /* Setting Timer for Requested Action to receive COMMAND ACCEPTANCE from EPGE */
                if(OK == status)
                {
                    errorCode = AVT_ERR_NONE;

                    actionAlarm.is_absolute = false;
                    actionAlarm.alarm_data.rel_info.callback = UMR_AVT_HandleTimerExpired;
                    actionAlarm.alarm_data.rel_info.is_repeating = false;
                    actionAlarm.alarm_data.rel_info.timeout = UMR_AVT_COMM_ACCP_DELAY;
                    /*Pass service handle as user data*/
                    actionAlarm.alarm_data.rel_info.user_data = g_avt_service_handle;

                    if (SYSTEMALARM_Set(&actionAlarm, &f_umr_comm_accp_alarm_handle) != SYSTEMALARM_STATUS_OK)
                    {
                        /* Do not send action response if only timer setting has failed. But do check it. */
                        /* Though timer expired, action request could still be posted and engine can process it. */
                        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_ActionSetTransportUri", \
                                "failed to set timeout for action response event "));
                        f_umr_comm_accp_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL; /* ie timer not set */
                    }
                    else
                    {
                        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_AVT_ActionSetTransportUri", \
                               "SYSTEMALARM_Set() with f_umr_comm_accp_alarm_handle = 0x%X", f_umr_comm_accp_alarm_handle));
                    }

                    /* action request serialization flag */
                    f_avt_pending_set_action_response = TRUE;
                }
                else
                {
                    UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_AVT_ActionSetTransportUri", \
                                "UMRAVT_PostEventtoEngine() failed with status = 0x%X", status));
                    status    = SYSTEM_STATUS_NOT_OK;
                    UPNP_MGR_MemoryFree(start_play_desc);
                }
            }
            else
            {
                UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_AVT_ActionSetTransportUri", \
                            "UMRAVT_GenerateStartPlayDesc() failed with status = 0x%X", status));
                status    = SYSTEM_STATUS_NOT_OK;
            }
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_AVT_ActionSetTransportUri", \
                   "UMR_AVT_ParseUri() failed with status = 0x%X", status));

            if(SYSTEM_STATUS_INVALID_PARAMETER == status)
            {
                errorCode = AVT_ERR_INVALID_INSTANCE_ID;
            }
            status    = SYSTEM_STATUS_NOT_OK;
        }

        if(SYSTEM_STATUS_NOT_OK == status)
        {
            (void)UMR_AVT_GenerateSetActionResponse(avt_payload, errorCode);

            /* CQ 1479510 - Clear pending req if something failed */
            ClearPendingRequest();

            /* CQ 1469727 */
            if(NULL != uri_params.current_track_metadata)
            {
                UMR_MEM_POOL_FreeMemory((void*)uri_params.current_track_metadata);
            }
        }
    }
    else
    {
        status    = SYSTEM_STATUS_NOT_OK;
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_ActionSetTransportUri", \
                                "ERROR: FATAL: handler avt_payload is NULL"));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_AVT_ActionSetTransportUri", "EXIT ..."));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : UMR_AVT_ActionPlaySpeedHandler
 *  Description   : Event handler for Set transport URI action.
 *
 *  Parameters    : IN: event
 *                  OUT: payload
 *
 *  Returns       : void
 *
 ******************************************************************************/
static SYSTEM_STATUS UMR_AVT_ActionPlaySpeed(UMR_EVENT event, void *payload)
{
    UMR_AVT_PL_ACTION_REQUEST    *avt_payload = NULL;
    UMR_AVT_SYSTEM_STATE         speed_params;
    SYSTEMALARM_ALARM_INFO       actionAlarm;
    SYSTEM_STATUS                status = SYSTEM_STATUS_OK;
    ULONG                        errorCode = AVT_ERR_ACTION_FAILED;
    UBYTE                        *speed_desc = NULL;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_AVT_ActionPlaySpeed", \
                           "ENTRY : Event %u", event));

    /* CQ 1271705 - Initialise local variables */
    memset(&speed_params, 0 , sizeof(speed_params));
    memset(&actionAlarm, 0 , sizeof(actionAlarm));

    avt_payload = (UMR_AVT_PL_ACTION_REQUEST *)payload;
    if(NULL != avt_payload)
    {
        status = UMR_AVT_GenerateSpeedParams(avt_payload->action_request, &speed_params);

        if(SYSTEM_STATUS_OK == status)
        {
            AVT_SetPendingRequestParams(&(f_pending_req), &speed_params,
                                        avt_payload, event,
                                        UMR_AVT_REQ_STATE_AWAITING_ACCP);

            if(SYSTEM_STATUS_OK == UMRAVT_GeneratePlaySpeedDesc(&speed_params, &speed_desc))
            {
                status = UMRAVT_PostEventtoEngine(speed_desc);

                if(OK == status)
                {
                    errorCode = AVT_ERR_NONE;

                    /* Setting Timer for Requested Action to receive COMMAND ACCEPTANCE from EPGE */
                    actionAlarm.is_absolute = false;
                    actionAlarm.alarm_data.rel_info.callback = UMR_AVT_HandleTimerExpired;
                    actionAlarm.alarm_data.rel_info.is_repeating = false;
                    actionAlarm.alarm_data.rel_info.timeout = UMR_AVT_COMM_ACCP_DELAY;
                    /*Pass service handle as user data*/
                    actionAlarm.alarm_data.rel_info.user_data = g_avt_service_handle;

                    if (SYSTEMALARM_Set(&actionAlarm, &f_umr_comm_accp_alarm_handle) != SYSTEMALARM_STATUS_OK)
                    {
                        /* Do not send action response if only timer setting has failed. But do check it. */
                        /* Though timer expired, action request could still be posted and engine can process it. */
                        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_ActionPlaySpeed","failed to set timeout for action speed"));
                        f_umr_comm_accp_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL; /* ie timer not set */
                    }
                    else
                    {
                        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_AVT_ActionPlaySpeed", \
                                   "SYSTEMALARM_Set() succeeds: f_umr_comm_accp_alarm_handle 0x%X", f_umr_comm_accp_alarm_handle));
                    }

                    /* action request serialization flag */
                    f_avt_pending_set_action_response = TRUE;
                }
                else
                {
                    status = SYSTEM_STATUS_NOT_OK;
                    UPNP_MGR_MemoryFree(speed_desc);
                    UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_ActionPlaySpeed", \
                               "UMRAVT_PostEventtoEngine() failed with status 0x%X ",status));
                }
            }
            else
            {
                status = SYSTEM_STATUS_NOT_OK;
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_ActionPlaySpeed", \
                           "UMRAVT_GenerateSpeedDesc() failed with status 0x%X ",status));
            }
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_AVT_ActionPlaySpeed", \
                   "UMR_AVT_GenerateSpeedParams() failed with status = 0x%X", status));

            if(SYSTEM_STATUS_INVALID_PARAMETER == status)
            {
                errorCode = AVT_ERR_INVALID_INSTANCE_ID;
            }
            else if(AVT_STATUS_INVALID_ARGS == status)
            {
                errorCode = AVT_ERR_PLAY_SPEED_NOT_SUPPORTED;
            }
            else if (AVT_STATUS_NOT_ALLOWED_SPEED == status)
            {
                errorCode = AVT_ERR_NON_ALLOWED_USE;
            }
            status = SYSTEM_STATUS_NOT_OK;
        }

        if(SYSTEM_STATUS_NOT_OK == status)
        {
            (void)UMR_AVT_GenerateSetActionResponse(avt_payload, errorCode);

            /* CQ 1479510 - Clear pending req if something failed */
            ClearPendingRequest();
        }
    }
    else
    {
        status = SYSTEM_STATUS_NOT_OK;
        UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_AVT_ActionPlaySpeed", \
                                 "ERROR: FATAL: handler avt_payload is NULL"));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_AVT_ActionPlaySpeed", "status %lu", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : UMR_AVT_ActionStop
 *  Description   : Event handler for Set transport URI action.
 *
 *  Parameters    : IN: event
 *                  OUT: payload
 *
 *  Returns       : void
 *
 ******************************************************************************/
static SYSTEM_STATUS UMR_AVT_ActionStop(UMR_EVENT event, void *payload)
{
    UMR_AVT_PL_ACTION_REQUEST    *avt_payload;
    UMR_AVT_SYSTEM_STATE         stop_params;
    SYSTEMALARM_ALARM_INFO       actionAlarm;
    SYSTEM_STATUS                status = SYSTEM_STATUS_OK;
    ULONG                        errorCode = AVT_ERR_ACTION_FAILED;
    UBYTE                        *stop_desc = NULL;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_AVT_ActionStop", \
                           "ENTRY : Event %u", event));

    /*CQ 1271705 - Initialise local variables */
    memset(&stop_params, 0 , sizeof(stop_params));
    memset(&actionAlarm, 0 , sizeof(actionAlarm));

    avt_payload = (UMR_AVT_PL_ACTION_REQUEST *)payload;
    if(NULL != avt_payload)
    {
        status = UMR_AVT_GenerateStopParams(avt_payload->action_request, &stop_params);

        if(SYSTEM_STATUS_OK == status)
        {
            AVT_SetPendingRequestParams(&(f_pending_req), &stop_params,
                                        avt_payload, event,
                                        UMR_AVT_REQ_STATE_AWAITING_ACCP);

            if(SYSTEM_STATUS_OK == UMRAVT_GenerateStopDesc(&stop_params, &stop_desc))
            {
                status = UMRAVT_PostEventtoEngine(stop_desc);

                /* Setting Timer for Requested Action to receive COMMAND ACCEPTANCE from EPGE */
                if(OK == status)
                {
                    errorCode = AVT_ERR_NONE;

                    actionAlarm.is_absolute = false;
                    actionAlarm.alarm_data.rel_info.callback = UMR_AVT_HandleTimerExpired;
                    actionAlarm.alarm_data.rel_info.is_repeating = false;
                    actionAlarm.alarm_data.rel_info.timeout = UMR_AVT_COMM_ACCP_DELAY;
                    /*Pass service handle as user data*/
                    actionAlarm.alarm_data.rel_info.user_data = g_avt_service_handle;

                    if (SYSTEMALARM_Set(&actionAlarm, &f_umr_comm_accp_alarm_handle) != SYSTEMALARM_STATUS_OK)
                    {
                        /* Do not send action response if only timer setting has failed. But do check it. */
                        /* Though timer expired, action request could still be posted and engine can process it. */
                        f_umr_comm_accp_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL; /* ie timer not set */
                        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_ActionStop","failed to set timeout for action stop"));
                     }
                    else
                    {
                        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_AVT_ActionStop", \
                               "SYSTEMALARM_Set() with f_umr_comm_accp_alarm_handle = 0x%X", f_umr_comm_accp_alarm_handle));
                    }

                    /* action request serialization flag */
                    f_avt_pending_set_action_response = TRUE;
                }
                else
                {
                    UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_AVT_ActionStop", \
                           "UMRAVT_PostEventtoEngine() failed with status = 0x%X", status));
                    status = SYSTEM_STATUS_NOT_OK;
                    UPNP_MGR_MemoryFree(stop_desc);
                }
            }
            else
            {
                UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_AVT_ActionStop", \
                                    "UMRAVT_GenerateStopDesc() failed !!!"));
                status = SYSTEM_STATUS_NOT_OK;
            }
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_AVT_ActionStop", \
                   "UMR_AVT_GenerateStopParams() failed with status = 0x%X", status));

            if(SYSTEM_STATUS_INVALID_PARAMETER == status)
            {
                errorCode = AVT_ERR_INVALID_INSTANCE_ID;
            }
            status = SYSTEM_STATUS_NOT_OK;
        }

        if(SYSTEM_STATUS_NOT_OK == status)
        {
            (void)UMR_AVT_GenerateSetActionResponse(avt_payload, errorCode);

            /* CQ 1479510 - Clear pending req if something failed */
            ClearPendingRequest();
        }
    }
    else
    {
        status = SYSTEM_STATUS_NOT_OK;
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_ActionStop", \
                             "ERROR: FATAL: handler avt_payload is NULL"));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_AVT_ActionStop", "EXIT ..."));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : UMR_AVT_ActionSeekHandler
 *  Description   : Event handler for Set transport URI action.
 *
 *  Parameters    : IN: event
 *                  OUT: payload
 *
 *  Returns       : void
 *
 ******************************************************************************/
static SYSTEM_STATUS UMR_AVT_ActionSeek(UMR_EVENT event, void *payload)
{
    UMR_AVT_PL_ACTION_REQUEST    *avt_payload;
    UMR_AVT_SYSTEM_STATE         seek_params;
    SYSTEMALARM_ALARM_INFO       actionAlarm;
    SYSTEM_STATUS                status    = SYSTEM_STATUS_OK;
    ULONG                        errorCode = AVT_ERR_ACTION_FAILED;
    UBYTE                        *seek_desc = NULL;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_AVT_ActionSeek", \
                           "ENTRY : Event %u", event));

    /* CQ 1271705 - Initialise local variables */
    memset(&seek_params, 0 , sizeof(seek_params));
    memset(&actionAlarm, 0 , sizeof(actionAlarm));

    avt_payload = (UMR_AVT_PL_ACTION_REQUEST *)payload;
    if(NULL != avt_payload)
    {
        status = UMR_AVT_GenerateSeekParams(avt_payload->action_request, &seek_params);

        if(SYSTEM_STATUS_OK == status)
        {
            AVT_SetPendingRequestParams(&(f_pending_req), &seek_params, avt_payload, event,
                                        UMR_AVT_REQ_STATE_AWAITING_ACCP);

            if(SYSTEM_STATUS_OK == UMRAVT_GenerateSeekDesc(&seek_params, &seek_desc))
            {
                status = UMRAVT_PostEventtoEngine(seek_desc);

                if(OK == status)
                {
                    errorCode = AVT_ERR_NONE;

                    /* Setting Timer for Requested Action to receive COMMAND ACCEPTANCE from EPGE */
                    actionAlarm.is_absolute = false;
                    actionAlarm.alarm_data.rel_info.callback = UMR_AVT_HandleTimerExpired;
                    actionAlarm.alarm_data.rel_info.is_repeating = false;
                    actionAlarm.alarm_data.rel_info.timeout = UMR_AVT_COMM_ACCP_DELAY;
                    /*Pass service handle as user data*/
                    actionAlarm.alarm_data.rel_info.user_data = g_avt_service_handle;

                    /* Do not send action response if only timer setting has failed. But do check it. */
                    /* Though timer expired, action request could still be posted and engine can process it. */
                    if (SYSTEMALARM_Set(&actionAlarm, &f_umr_comm_accp_alarm_handle) != SYSTEMALARM_STATUS_OK)
                    {
                        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_ActionSeek","failed to set timeout for action seek CB"));
                        f_umr_comm_accp_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL; /* ie timer not set */
                    }
                    else
                    {
                        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_ActionSeek", \
                                   "SYSTEMALARM_Set succeeds with f_umr_comm_accp_alarm_handle 0x%X", f_umr_comm_accp_alarm_handle));
                    }

                    /* action request serialization flag */
                    f_avt_pending_set_action_response = TRUE;
                }
                else
                {
                    status = SYSTEM_STATUS_NOT_OK;
                    UPNP_MGR_MemoryFree(seek_desc);
                    UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_ActionSeek", \
                               "UMRAVT_PostEventtoEngine() failed with status 0x%X ",status));
                }
            }
            else
            {
                status = SYSTEM_STATUS_NOT_OK;
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_ActionSeek", \
                           "UMRAVT_GenerateSeekDesc() failed with status 0x%X ",status));
            }
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_AVT_ActionSeek", \
                   "UMR_AVT_GenerateSeekParams() failed with status = 0x%X", status));

            /* ULive01287782 */
            if(AVT_STATUS_INVALID_ARGS == status)
            {
                errorCode = AVT_ERR_SEEK_MODE_NOT_SUPPORTED;
            }
            else if(AVT_ERR_ILLEGAL_SEEK_TARGET == status)
            {
                errorCode = AVT_ERR_ILLEGAL_SEEK_TARGET;
            }
            else if(AVT_ERR_NON_ALLOWED_USE == status)
            {
                errorCode = AVT_ERR_NON_ALLOWED_USE;
            }
            else
            {
                /* Seek on SAT service LIVE/RB results here */
                errorCode = AVT_ERR_ACTION_FAILED;
            }

            status = SYSTEM_STATUS_NOT_OK;
        }

        if(SYSTEM_STATUS_NOT_OK == status)
        {
            (void)UMR_AVT_GenerateSetActionResponse(avt_payload, errorCode);

            /* CQ 1479510 - Clear pending req if something failed */
            ClearPendingRequest();
        }
    }
    else
    {
        status    = SYSTEM_STATUS_NOT_OK;
        errorCode = AVT_ERR_ACTION_FAILED;

        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_ActionSeek", \
                             "ERROR: FATAL: handler avt_payload is NULL. Check !!! "));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_AVT_ActionSeek", "EXIT ...status 0x%X ", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : UMR_AVT_ActionPause
 *  Description   : Event handler for Pause a live or Record content.
 *
 *  Parameters    : IN: event
 *                  OUT: payload
 *
 *  Returns       : void
 *
 ******************************************************************************/
static SYSTEM_STATUS UMR_AVT_ActionPause(UMR_EVENT event, void *payload)
{
    UMR_AVT_PL_ACTION_REQUEST    *avt_payload;
    UMR_AVT_SYSTEM_STATE         pause_params;
    SYSTEMALARM_ALARM_INFO       actionAlarm;
    SYSTEM_STATUS                status    = SYSTEM_STATUS_OK;
    ULONG                        errorCode = AVT_ERR_ACTION_FAILED;
    UBYTE                        *pause_desc = NULL;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_AVT_ActionPause", \
                           "ENTRY : Event %u", event));

    /* CQ 1271705 - Initialise local variables */
    memset(&pause_params, 0 , sizeof(pause_params));
    memset(&actionAlarm, 0 , sizeof(actionAlarm));

    avt_payload = (UMR_AVT_PL_ACTION_REQUEST *)payload;
    if(NULL != avt_payload)
    {
        status = UMR_AVT_GeneratePauseParams(avt_payload->action_request, &pause_params);

        if(SYSTEM_STATUS_OK == status)
        {
            AVT_SetPendingRequestParams(&(f_pending_req), &pause_params,
                                        avt_payload, event,
                                        UMR_AVT_REQ_STATE_AWAITING_ACCP);

            if(SYSTEM_STATUS_OK == UMRAVT_GeneratePlaySpeedDesc(&pause_params, &pause_desc))
            {
                status = UMRAVT_PostEventtoEngine(pause_desc);

                if(OK == status)
                {
                    errorCode = AVT_ERR_NONE;

                    /* Setting Timer for Requested Action to receive COMMAND ACCEPTANCE from EPGE */
                    actionAlarm.is_absolute = false;
                    actionAlarm.alarm_data.rel_info.callback = UMR_AVT_HandleTimerExpired;
                    actionAlarm.alarm_data.rel_info.is_repeating = false;
                    actionAlarm.alarm_data.rel_info.timeout = UMR_AVT_COMM_ACCP_DELAY;
                    /*Pass service handle as user data*/
                    actionAlarm.alarm_data.rel_info.user_data = g_avt_service_handle;

                    /* Do not send action response if only timer setting has failed. But do check it. */
                    /* Though timer expired, action request could still be posted and engine can process it. */
                    if (SYSTEMALARM_Set(&actionAlarm, &f_umr_comm_accp_alarm_handle) != SYSTEMALARM_STATUS_OK)
                    {
                        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_ActionPause","failed to set timeout for action Pause CB"));
                        f_umr_comm_accp_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL; /* ie timer not set */
                    }
                    else
                    {
                        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_ActionPause", \
                                   "SYSTEMALARM_Set succeeds with f_umr_comm_accp_alarm_handle 0x%X", f_umr_comm_accp_alarm_handle));
                    }

                    /* action request serialization flag */
                    f_avt_pending_set_action_response = TRUE;
                }
                else
                {
                    status = SYSTEM_STATUS_NOT_OK;
                    UPNP_MGR_MemoryFree(pause_desc);
                    UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_ActionPause", \
                               "UMRAVT_PostEventtoEngine() failed with status 0x%X ",status));
                }
            }
            else
            {
                status = SYSTEM_STATUS_NOT_OK;
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_ActionPause", \
                           "UMRAVT_GenerateSpeedDesc() failed with status 0x%X ",status));
            }
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_AVT_ActionPause", \
                   "UMR_AVT_ParsePause() failed with status = 0x%X", status));

            if(SYSTEM_STATUS_INVALID_PARAMETER == status)
            {
                errorCode = AVT_ERR_INVALID_INSTANCE_ID;
            }
            status = SYSTEM_STATUS_NOT_OK;
        }

        if(SYSTEM_STATUS_NOT_OK == status)
        {
            (void)UMR_AVT_GenerateSetActionResponse(avt_payload, errorCode);
            /* CQ 1479510 - Clear pending req if something failed */
            ClearPendingRequest();
        }
    }
    else
    {
        status    = SYSTEM_STATUS_NOT_OK;
        errorCode = AVT_ERR_ACTION_FAILED;

        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_ActionPause", \
                             "ERROR: FATAL: handler avt_payload is NULL. Check !!! "));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_AVT_ActionPause", "EXIT ..."));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : UMR_AVT_ActionGetPositionInfo
 *  Description   : Event handler for GetPositionInfo action request .
 *
 *  Parameters    : IN: event
 *                  OUT: payload
 *
 *  Returns       : void
 *
 ******************************************************************************/
static SYSTEM_STATUS UMR_AVT_ActionGetPositionInfo(UMR_EVENT event, void *payload)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    UMR_AVT_PL_ACTION_REQUEST *avt_payload = (UMR_AVT_PL_ACTION_REQUEST*)payload;

    /* GetPositionInfo action is supported only for Record or RB not Live */
    if((f_system_state.transport_type == UMR_AVT_TRANSPORT_TYPE_RECORDED) ||
       (f_system_state.transport_type == UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK) ||
       (f_system_state.transport_type == UMR_AVT_TRANSPORT_TYPE_RB)||
       (UMR_AVT_IsOTTService(&f_system_state) == TRUE))
    {
        /* For GetPositionInfo action we use a common descriptor
         * GetMediaInfo command descriptor which is generic and can be used for
         * actions such as GetMediaInfo and GetMediaInfo_Ext
        */
        status = UMR_AVT_ActionGetMediaInfo(event, payload);
    }
    else
    {
        /* If GetPositionInfo is called for Live return failure as position is not
          applicable for live */
        status = UMR_AVT_SetResponseToSsm(avt_payload->action_request,
                                          avt_payload->action_result,
                                          avt_payload->cookie,
                                          (const char *)avt_payload->action_name,
                                          AVT_ERR_ACTION_FAILED);
    }
    return status;
}
/*******************************************************************************
 *
 *  Function Name : UMR_AVT_ActionGetMediaInfo
 *  Description   : Generic handler which is used for actions such as
 *                  GetPositionInfo(), GetMediaInfo() and GetMediaInfo_Ext()
 *
 *  Parameters    : IN: event
 *                  OUT: payload
 *
 *  Returns       : void
 *
 ******************************************************************************/
static SYSTEM_STATUS UMR_AVT_ActionGetMediaInfo(UMR_EVENT event, void *payload)
{
    UMR_AVT_PL_ACTION_REQUEST    *avt_payload;
    UMR_AVT_SYSTEM_STATE         get_media_info;
    SYSTEMALARM_ALARM_INFO       actionAlarm;
    SYSTEM_STATUS                status    = SYSTEM_STATUS_OK;
    ULONG                        errorCode = AVT_ERR_ACTION_FAILED;
    UBYTE                        *get_media_info_desc = NULL;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_AVT_ActionGetMediaInfo", \
                           "ENTRY : Event %u", event));

    memset(&get_media_info, 0 , sizeof(get_media_info));
    memset(&actionAlarm, 0 , sizeof(actionAlarm));

    avt_payload = (UMR_AVT_PL_ACTION_REQUEST *)payload;
    if(NULL != avt_payload)
    {
        status = UMR_AVT_GenerateGetMediaInfoParams(avt_payload->action_request, &get_media_info);

        if(SYSTEM_STATUS_OK == status)
        {
            AVT_SetPendingRequestParams(&(f_pending_req), &get_media_info,
                                        avt_payload, event,UMR_AVT_REQ_STATE_AWAITING_ACCP);

            if(SYSTEM_STATUS_OK == UMRAVT_GenerateGetMediaInfoDesc(&get_media_info, &get_media_info_desc))
            {
                status = UMRAVT_PostEventtoEngine(get_media_info_desc);

                if(OK == status)
                {
                    errorCode = AVT_ERR_NONE;

                    /* Setting Timer for Requested Action to receive COMMAND ACCEPTANCE from EPGE */
                    actionAlarm.is_absolute = false;
                    actionAlarm.alarm_data.rel_info.callback = UMR_AVT_HandleTimerExpired;
                    actionAlarm.alarm_data.rel_info.is_repeating = false;
                    actionAlarm.alarm_data.rel_info.timeout = UMR_AVT_COMM_ACCP_DELAY;
                    /*Pass service handle as user data*/
                    actionAlarm.alarm_data.rel_info.user_data = g_avt_service_handle;

                    /* Do not send action response if only timer setting has failed. But do check it. */
                    /* Though timer expired, action request could still be posted and engine can process it. */
                    if (SYSTEMALARM_Set(&actionAlarm, &f_umr_comm_accp_alarm_handle) != SYSTEMALARM_STATUS_OK)
                    {
                        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_ActionGetMediaInfo","failed to set timeout for action Pause CB"));
                        f_umr_comm_accp_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL; /* ie timer not set */
                    }
                    else
                    {
                        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_ActionGetMediaInfo", \
                                   "SYSTEMALARM_Set succeeds with f_umr_comm_accp_alarm_handle 0x%X", f_umr_comm_accp_alarm_handle));
                    }

                    /* action request serialization flag */
                    f_avt_pending_set_action_response = TRUE;
                }
                else
                {
                    status = SYSTEM_STATUS_NOT_OK;
                    UPNP_MGR_MemoryFree(get_media_info_desc);
                    UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_ActionGetMediaInfo", \
                               "UMRAVT_PostEventtoEngine() failed with status 0x%X ",status));
                }
            }
            else
            {
                status = SYSTEM_STATUS_NOT_OK;
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_ActionGetMediaInfo", \
                           "UMRAVT_GenerateGetMediaInfoDesc() failed with status 0x%X ",status));
            }
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_AVT_ActionGetMediaInfo", \
                   "UMR_AVT_GenerateGetMediaInfoParams() failed with status = 0x%X", status));

            status = SYSTEM_STATUS_NOT_OK;
        }

        if(SYSTEM_STATUS_NOT_OK == status)
        {
            status = UMR_AVT_SetResponseToSsm(avt_payload->action_request,
                                              avt_payload->action_result,
                                              avt_payload->cookie,
                                              (const char *)avt_payload->action_name,
                                              errorCode);
            /* CQ 1479510 - Clear pending req if something failed */
            ClearPendingRequest();
        }
    }
    else
    {
        status    = SYSTEM_STATUS_NOT_OK;
        errorCode = AVT_ERR_ACTION_FAILED;

        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_ActionGetMediaInfo", \
                             "ERROR: FATAL: handler avt_payload is NULL. Check !!! "));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_AVT_ActionGetMediaInfo", "EXIT ..."));
    return status;
}


/*******************************************************************************
*
*  Function Name : UMR_AVT_PIN_GetStateVariableValue
*  Description   : get variable value from system_state, this sends PIN Status and
                    CA reason state variable values.
*
*  Parameters    : IN: event
*                  OUT: var_value
*
*  Returns       : SYSTEM_STATUS_OK on success otherwise SYSTEM_STATUS_NOT_OK
*
******************************************************************************/
static SYSTEM_STATUS UMR_AVT_PIN_GetStateVariableValue(UMR_EVENT event, char **var_value)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    const char *l_var_val = NULL;
    UMR_AVT_SYSTEM_STATE *l_system_state = &f_system_state;

    if(UMR_EV_AVT_ACTION_X_NDS_GET_CA_CONDITION == event)
    {
        status = GetCAConditionValue(l_system_state->ca_condition, (char **)var_value);
    }
    else if(UMR_EV_AVT_ACTION_X_NDS_GET_PIN_STATUS == event)
    {
        /* CQ: 1504902 */
        l_var_val = GetPinStatusString(l_system_state->pin_status);

        if(NULL != l_var_val)
        {
            strcpy((char *)*var_value, l_var_val);
        }
        else
        {
            status = SYSTEM_STATUS_NOT_OK;
        }
    }
    else
    {
        status = SYSTEM_STATUS_NOT_OK;
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_PIN_GetStateVariableValue","invalid event !!"));
    }

    return status;
}


/*******************************************************************************
*
*  Function Name : UMR_AVT_CreateActionResponse
*  Description   : create action response for GetCACondition and/or GetPinStatus
*
*  Parameters    : IN_OUT: payload, action request payload
                    IN: var_name, state variable name
                   IN: var_value, state variable value
*
*  Returns       : SYSTEM_STATUS_OK on success otherwise SYSTEM_STATUS_NOT_OK
*
******************************************************************************/
static SYSTEM_STATUS UMR_AVT_CreateActionResponse(void *payload, char *var_name, char *var_value)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    UMR_AVT_PL_ACTION_REQUEST *avt_payload = NULL;
    SYSTEMUTIL_XML_Element_t resp_element     = NULL;

    /* payload to AVT action request */
    avt_payload = (UMR_AVT_PL_ACTION_REQUEST *)payload;
    do
    {
        if(SYSTEM_STATUS_OK != AVT_Create_ResponseXMLDoc(avt_payload->action_result,
                                     &resp_element,
                                     (char *)avt_payload->action_name))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_CreateActionResponse","AVT_Create_ResponseXMLDoc failed !!"));
            break;
        }

        /* set up XML document for response */
        if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)resp_element,
                                      (const DOMString)var_name,
                                      (const DOMString)var_value))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_CreateActionResponse",
                     "UMR_XML_UTIL_AppendChildElementAndTextNode call failed for NrTracks"));
            break;
        }
        else
        {
            status = SYSTEM_STATUS_OK;
        }

    }while(0);

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_AVT_CreateActionResponse", "status: %lu", status));
    return status;
}

/*******************************************************************************
*
*  Function Name : UMR_AVT_PIN_GetStateVariableName
*  Description   : get proper state variable for the action, this function restuns
                    PIN status and CA reason state variable accordingly
*
*  Parameters    : IN: action_name, action name
                   OUT: name, state variable name
*
*  Returns       : SYSTEM_STATUS_OK on success otherwise SYSTEM_STATUS_NOT_OK
*
******************************************************************************/
static SYSTEM_STATUS UMR_AVT_PIN_GetStateVariableName(const char *action_name, char **name)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    if(!strcmp((const char *)UMR_AVT_ACTION_NAME_X_NDS_GET_CA_CONDITION, action_name))
    {
        strcpy(*name, UMR_AVT_X_NDS_CA_CONDITION_VAR);
    }
    else if(!strcmp((const char *)UMR_AVT_ACTION_NAME_X_NDS_GET_PIN_STATUS, action_name))
    {
        strcpy(*name, UMR_AVT_X_NDS_PIN_STATUS_VAR);
    }
    else
    {
        status = SYSTEM_STATUS_NOT_OK;
    }

    return status;
}
/*******************************************************************************
*
*  Function Name : UMR_AVT_ActionSyncGetHandler
*  Description   : Event handler for Get action requests which are handled
*                  synchronously
*
*  Parameters    : IN: event, UMR_EVENT
*                  OUT: payload, action request payload
*
*  Returns       : void
*
******************************************************************************/
static void UMR_AVT_ActionSyncGetHandler(UMR_EVENT event, void *payload)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    UMR_AVT_PL_ACTION_REQUEST *avt_payload = NULL;
    ULONG err_code = AVT_ERR_ACTION_FAILED;
    char *var_name = NULL;
    char *var_value = NULL;

    avt_payload = (UMR_AVT_PL_ACTION_REQUEST *)payload;

    /* check AVT instance */  /*CQ:1908235*/
    err_code = UMR_AVT_CheckValidInstanceID(payload);


    if(AVT_ERR_NONE == err_code)
    {
        err_code = AVT_ERR_ACTION_FAILED;

        /* allocate memory for state variable */
        var_name = (char *)UMR_MEM_POOL_AllocateMemory((int)256);

        if(NULL != var_name)
        {
            /* get state variable name */
            status = UMR_AVT_PIN_GetStateVariableName((char *)avt_payload->action_name, (char **)&var_name);

            /* allocate memory for state variable value */
            var_value = (char *)UMR_MEM_POOL_AllocateMemory((int)256);

            if(NULL != var_value)
            {
                /* CQ: 01504902, reset memory */
                memset((char *)var_value, 0, 256);

                /* get state vraiable value from system state */
                status = UMR_AVT_PIN_GetStateVariableValue(event, (char **)&var_value);

                if(SYSTEM_STATUS_OK == status)
                {
                    /* create action response */
                    status = UMR_AVT_CreateActionResponse(payload, var_name, var_value);

                    if(SYSTEM_STATUS_OK != status)
                    {
                        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_ActionSyncGetHandler", \
                                   "UMR_AVT_CreateActionResponse() fails with status 0x%X", status));
                    }
                    else
                    {
                        /* action is success */
                        err_code = AVT_ERR_NONE;
                    }
                }
                else
                {
                    UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_ActionSyncGetHandler", \
                               "UMR_AVT_PIN_GetStateVariableValue() fails with status 0x%X", status));
                }

                /* free variables memory */
                UMR_MEM_POOL_FreeMemory((void *)var_value);
            }
            else
            {
                UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_ActionSyncGetHandler", \
                                                            "variables memory allocation failed"));
            }

            /* free variable name */
            UMR_MEM_POOL_FreeMemory((void *)var_name);
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_ActionSyncGetHandler", \
                                                    "pointer memory allocation failed"));
        }
    }

    /* CQ: 01504902, send action response to Companion Device */
    (void)UMR_AVT_SetResponseToSsm(avt_payload->action_request,
                           avt_payload->action_result,
                           avt_payload->cookie,
                           (const char *)avt_payload->action_name,
                           err_code);

    /* Free the payload allocated in UMR_AVT_ActionCB */
    if (payload != NULL)
    {
        if (!SYSTEM_STATUS_IS_OK(UMR_MEM_POOL_FreeMemory((void *)payload)))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_ActionSyncGetHandler", \
                                                        "Unable to Free payload data"));
        }
        else
        {
            payload = NULL;
        }
    }

    return;
}

/*******************************************************************************
 *
 *  Function Name : UMR_AVT_ActionAsyncGetHandler
 *  Description   : Event handler for any Get action requests which are handle
 *                  asynchronously i.e the necessary info is queried from Engine
 *
 *  Parameters    : IN: event
 *                  OUT: payload
 *
 *  Returns       : void
 *
 ******************************************************************************/
static void UMR_AVT_ActionAsyncGetHandler(UMR_EVENT event, void *payload)
{
    UMR_AVT_GenericAsyncHandler(event, payload);
}
/*******************************************************************************
 *
 *  Function Name : UMR_AVT_ActionGetActionHandler
 *  Description   : Event handler for any Get action requests which are handled
 *                  synchronously i.e necessary information is available in AVT itself
 *
 *  Parameters    : IN: event
 *                  OUT: payload
 *
 *  Returns       : void
 *
 ******************************************************************************/
static void UMR_AVT_ActionGetActionHandler(UMR_EVENT event, void *payload)
{
    UMR_AVT_PL_ACTION_REQUEST  *avt_payload = NULL;
    SYSTEM_STATUS    status       = SYSTEM_STATUS_OK;
    int32_t          err_code     = AVT_ERR_NONE;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_AVT_ActionGetActionHandler", \
                           "ENTRY : Event %u", event));

    if(NULL != payload)
    {
        avt_payload = (UMR_AVT_PL_ACTION_REQUEST *)payload;

        if(AVT_ERR_NONE != (err_code = UMR_AVT_CheckValidInstanceID(payload)))
        {
            status = UMR_AVT_SetResponseToSsm(avt_payload->action_request,
                                              avt_payload->action_result,
                                              avt_payload->cookie,
                                              (const char*)avt_payload->action_name,
                                              err_code);
        }
        else
        {
            if(SYSTEM_STATUS_OK != UMR_AVT_GetInfo(avt_payload->action_request,
                                                   avt_payload->action_result,
                                                   avt_payload->cookie,
                                                   (char *)avt_payload->action_name))
            {
                status        = SYSTEM_STATUS_NOT_OK;
                UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_ActionGetActionHandler", \
                           "UMR_AVT_GetInfo() fails with status 0x%X", status));
            }
            else
            {
                UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_AVT_ActionGetActionHandler", \
                           "UMR_AVT_GetInfo() succeeds !"));
            }
        }

        /* Free the data storage passed in from AVT. */
        (void)UMR_MEM_POOL_FreeMemory((void *)avt_payload);
        avt_payload = NULL;
    }
    else
    {
        status        = SYSTEM_STATUS_NOT_OK;
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_ActionGetActionHandler", \
           "ERROR: FATAL: Cannot post action response as well to ssm upnp. Check !!!"));
    }
    status = status;/* PC-Lint*/

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_AVT_ActionGetActionHandler", "EXIT ..."));
}

ULONG UMR_AVT_CheckValidInstanceID(void *payload)
{
    UMR_AVT_PL_ACTION_REQUEST    *avt_payload = NULL;
    const DOMString              instance_id  = NULL;
    ULONG                      err_code      = AVT_ERR_NONE;

    if(payload != NULL)
    {
        avt_payload = (UMR_AVT_PL_ACTION_REQUEST *)payload;

        /* Retrieving AVT instance_id from the XML Doc */
        instance_id = UMR_XML_UTIL_GetElementValueByTagName(
                                (SYSTEMUTIL_XML_Document_t)avt_payload->action_request->ownerDocument,
                                (const DOMString)("InstanceID"));

        if((instance_id != NULL))
        {
            if(0 != strcmp("0",(const char *)instance_id))
            {
                UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_CheckValidInstanceID", \
                        "InstanceID NOT equal to 0. We support only 0"));
                err_code = AVT_ERR_INVALID_INSTANCE_ID;
            }

            (void)UMR_MEM_POOL_FreeMemory((void *)instance_id);
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_AVT_CheckValidInstanceID", \
                                            "InstanceID tag not found"));
            err_code = AVT_ERR_ACTION_FAILED;
        }
    }
    else
    {
        err_code      = AVT_ERR_ACTION_FAILED;
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_RCS_CheckValidInstanceID", "ERROR: NULL input !!"));
    }

    return err_code;
}

/*--------------------------------------------
             UMR_AVT_GenericAsyncHandler
--------------------------------------------*/
/*!
    \brief
         Generic handler for SET actions and few async GET actions
         Here we have to make sure that we only send one command to engine and next
         command goes after previous one is processed or timed out.
         SO check if there is a pending SET command for which we are awaiting response from
         engine.
         if pending, then the SET action goes into the AVT Q
         if no pending, SET action directly sent to engine
         If pending action being processed and AVT Q full, then send error response to SSM UPNP as we cannot process this request.
         On reponse / timeout, event is poped from Q and processed.
    \param[in]  event
    \param[in]  payload  (data from ssm_upnp with request, response, cookie)
    \return
*/
static void UMR_AVT_GenericAsyncHandler(UMR_EVENT event, void *payload)
{
    SYSTEM_STATUS l_status    = SYSTEM_STATUS_NOT_OK;
    ULONG l_action_status     = AVT_ERR_NONE;
    BOOL bAddedToQ            = FALSE;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_AVT_GenericAsyncHandler", "ENTRY"));

    if(payload != NULL)
    {
        l_action_status = UMR_AVT_CheckValidInstanceID(payload);

        if(AVT_ERR_NONE == l_action_status)
        {
            if(f_avt_pending_set_action_response)
            {
                if(SYSTEM_STATUS_OK != UMR_AVT_AddPayloadToQ(event, payload))
                {
                    UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_GenericAsyncHandler", \
                                            "ERROR - Loosing an Action request !!"));
                }
                else
                {
                    bAddedToQ = TRUE;
                    l_status = SYSTEM_STATUS_OK;
                }
            }
            else
            {
                /* AVT is NOT waiting for the Response from Engine */
                if (FALSE != UMR_AVT_ISQEmpty())
                {
                    /* Q is empty, so immediately process event */
                    l_status = UMR_AVT_SendSetCommandToEngine(event, payload);
                }
                else
                {
                    /* NOTE: This is a new request, by this time there was an error in posting
                     * processing EVENT to Engine. So, f_avt_pending_set_action_response was not updated to TRUE.*/
                    if(SYSTEM_STATUS_OK != UMR_AVT_AddPayloadToQ(event, payload))
                    {
                        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_GenericAsyncHandler", \
                                            "ERROR - Loosing a Action request !!"));
                    }
                    else
                    {
                        bAddedToQ = TRUE;
                        /* This is required in case if previously posting
                         * UMR_EV_AVT_PEND_ACTION_TRIGGER to UMR queue itself fails. */
                        /* If this also fails, then serious system bug which we canot
                         * recover from. Need to resolve that first!! */
                        l_status = UMR_AVT_ProcessPendingAction();
                    }
                }
            }
        }
        else
        {
            l_status = SYSTEM_STATUS_NOT_OK;

            (void)UMR_AVT_GenerateSetActionResponse(payload, l_action_status);
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_GenericAsyncHandler", \
            "ERROR: FATAL: payload read from task is Null. Cannot notify Ssm upnp. Please check!!"));
    }

    /* Free payload allocated in UMR_AVT_ActionCB. If added to Q, then do not free as it is required to be accessed in ProcessPendingAction and then only freed */
    if ((payload != NULL) && (FALSE == bAddedToQ))
    {
        if (!SYSTEM_STATUS_IS_OK(UMR_MEM_POOL_FreeMemory((void *)payload)))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_GenericAsyncHandler", \
                                                        "Unable to Free payload data"));
        }
        else
        {
            payload = NULL;
        }
    }
    l_status = l_status; /* PC-Lint*/

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_AVT_GenericAsyncHandler","EXIT l_status = %d",l_status));
}

/*--------------------------------------------
             UMR_AVT_ActionSetHandler
--------------------------------------------*/
/*!
    \brief
         Action handler for SET Actions
         Here we have to make sure that we only send one command to engine and next
         command goes after previous one is processed or timed out.
         SO check if there is a pending SET command for which we are awaiting response from
         engine.
         if pending, then the SET action goes into the AVT Q
         if no pending, SET action directly sent to engine
         If pending action being processed and AVT Q full, then send error response to SSM UPNP as we cannot process this request.
         On reponse / timeout, event is poped from Q and processed.
    \param[in]  event
    \param[in]  payload  (data from ssm_upnp with request, response, cookie)
    \return
*/
static void UMR_AVT_ActionSetHandler(UMR_EVENT event, void *payload)
{
    UMR_AVT_GenericAsyncHandler(event, payload);
}
/*--------------------------------------------
             UMR_AVT_AddPayloadToQ
--------------------------------------------*/
/*!
    \brief
         Adding Action request payload to Q
    \param[in]  event
    \param[in]  payload  (data from UMR_AVT_ActionCB)
    \return     SYSTEM_STATUS
*/
static SYSTEM_STATUS UMR_AVT_AddPayloadToQ(UMR_EVENT event, void *payload)
{
    ULONG l_action_status                 = AVT_ERR_NONE;
    SYSTEM_STATUS l_status                  = SYSTEM_STATUS_NOT_OK;
    UMR_EVENT_QUEUE_PL *avt_ev_queue_pl     = NULL;

    /* PUSH this req. on to Q */
    if(UMR_AVT_ISQFull()) /* Q full, so return failure */
    {
        l_action_status = AVT_ERR_ACTION_FAILED;
        l_status = SYSTEM_STATUS_NOT_OK;
        l_status |= UMR_AVT_GenerateSetActionResponse(payload, l_action_status);    /*We have to return error anyway, so OR the error*/
    }
    else
    {
        /* Add Request to Q */
        avt_ev_queue_pl = (UMR_EVENT_QUEUE_PL *)UMR_MEM_POOL_AllocateMemory(sizeof(UMR_EVENT_QUEUE_PL));

        if(avt_ev_queue_pl == NULL)
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_AVT_AddPayloadToQ","Unable to allocate memory for payload Q to serialize!!"));
            l_action_status = AVT_ERR_ACTION_FAILED;
            l_status = SYSTEM_STATUS_NOT_OK;
            l_status |= UMR_AVT_GenerateSetActionResponse(payload, l_action_status); /*We have to return error anyway, so OR the error*/
        }
        else
        {
            avt_ev_queue_pl->event = event;
            avt_ev_queue_pl->payload = payload;

            if (!SYSTEM_STATUS_IS_OK(UMR_AddElemToQ(&f_avtqFront, &f_avtqEnd, (void **)&avt_ev_queue_pl, &f_avtqCount, AVT_MAX_PEND_ACTIONS_Q_COUNT)))
            {
                UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UMR_AVT_AddPayloadToQ","ERROR - not able to add to Q"));
            }
            else
            {
                l_status = SYSTEM_STATUS_OK;
                UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UMR_AVT_AddPayloadToQ","Success: add to Q "));
            }
        }
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_AVT_AddPayloadToQ","EXIT l_status = %d f_avtqCount %d",l_status, f_avtqCount));
    return l_status;
}

/*******************************************************************************
 *
 *  Function Name : UMR_AVT_PendingActionHandler
 *  Description   : Gets called when there are ACTIONS pending.
 *
 *  Parameters    : event: PENDING_ACTION event.
 *                  payload: payload  data(NULL)
 *
 *  Returns       : void
 *
 ******************************************************************************/
static void UMR_AVT_PendingActionHandler(UMR_EVENT event, void *payload)
{
    /* Input params event, payload is included to keep the task prototypes in sync.*/
    if(FALSE == f_avt_pending_set_action_response)
    {
       (void)UMR_AVT_ProcessPendingAction();
    }
    /* Else it will be taken care while response or timer expiry happens. */
}

/*******************************************************************************
 *
 *  Function Name : UMR_AVT_HandleTimerExpired
 *  Description   : Gets called when the command accpetance or response timer expires.
 *
 *  Parameters    : IN: handle    The alarms handle.
 *                  OUT: payload  Alarm callback user data
 *
 *  Returns       : void
 *
 ******************************************************************************/
static void UMR_AVT_HandleTimerExpired(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data)
{
    UMR_MESSAGE msg  = {UMR_EV_INVALID, NULL, NULL, 0};

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_AVT_HandleTimerExpired", \
       "f_umr_comm_accp_alarm_handle %lu handle %lu f_umr_resp_alarm_handle %lu ",
       f_umr_comm_accp_alarm_handle, handle, f_umr_resp_alarm_handle));

    if(f_umr_comm_accp_alarm_handle == handle)
    {
        msg.event = UMR_EV_AVT_COMM_ACCP_TIMER;
        msg.payload = (void *)handle;
        msg.handler = UMR_AVT_COMM_ACCP_UpdateTimerExpiryHandler;
        msg.umr_msg_size= sizeof(UMR_MESSAGE);
    }
    else if(f_umr_resp_alarm_handle == handle)
    {
        msg.event = UMR_EV_AVT_ACTION_RESP_TIMER;
        msg.payload = (void *)handle;
        msg.handler = UMR_AVT_RESP_STATUS_UpdateTimerExpiryHandler;
        msg.umr_msg_size= sizeof(UMR_MESSAGE);
    }

    /* CQ 1479510 */
    if(msg.event != UMR_EV_INVALID)
    {
        if (SYSTEM_STATUS_OK != UMR_PostEvent(&msg))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_HandleTimerExpired", \
                       "Failed to post comm accp or resp timer event to UMR queue."));

            /* Perform the handler calls here itself so as to avoid the case wherein
             * posting to umr queue would have failed. This is done to unblock
             * Ssm_Upnp task which would be waiting for the response from Umr. */
            if (SYSTEM_STATUS_OK != UMR_PostEvent(&msg))
            {
                UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_HandleTimerExpired", \
                   "FAILED %lu event..second attempt..SERIOUS ISSUE..NO recovery.", msg.event));
            }
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_AVT_HandleTimerExpired", \
                       "Posting comm accp or resp timer event..."));
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : UMR_AVT_UpdateTimerExpiryHandler
 *  Description   : Common function for Command Acceptance and response
 *                  command Timer expiry Event Handler.
 *
 *  Parameters    : IN: payload
 *
 *  Returns       : void
 *
 ******************************************************************************/
static void UMR_AVT_UpdateTimerExpiryHandler(UMR_EVENT event, void *payload)
{
    ULONG                       errorCode    = AVT_ERR_ACTION_FAILED;
    SYSTEMALARM_ALARM_HANDLE    alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
    SYSTEM_STATUS    status       = SYSTEM_STATUS_NOT_OK;
    bool timer_expiry_valid = false;

    event = event;
    UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_UpdateTimerExpiryHandler", \
               "event %d.", event));

    if(payload != NULL)
    {
       alarm_handle = (SYSTEMALARM_ALARM_HANDLE)payload;
       UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_UpdateTimerExpiryHandler", \
                  "alarm_handle %lu", alarm_handle));
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_UpdateTimerExpiryHandler", \
                   "Payload is NULL !!!"));
    }

    /* CQ 1479510 - Check whether alarm expiry is valid in somecases where alarm could be fired
       just before we clear the alarm in that case expiry should not be handled */

    if((SYSTEMALARM_HANDLE_ILLEGAL != alarm_handle) &&
       ((alarm_handle == f_umr_comm_accp_alarm_handle) ||
       (alarm_handle == f_umr_resp_alarm_handle)))
    {
        timer_expiry_valid = true;
    }

    if((timer_expiry_valid) && (NULL != f_pending_req) &&
        (UMR_AVT_SERVICE_HDL_INVALID != g_avt_service_handle))
    {
        /* CQ 1279319 : For all actions except GetPositionInfo and GetMediaInfo we
         * Need to notify ssm upnp only incase of comm accp timeout.
         * For GetPositionInfo and GetMediaInfo we send error if Response command timeout occurs*/
        if((UMR_EV_AVT_COMM_ACCP_TIMER == event) ||
            ((UMR_EV_AVT_ACTION_RESP_TIMER == event) &&
             (f_pending_req->event >= UMR_EV_AVT_ACTION_GET_POSITION_INFO) &&
             (f_pending_req->event <= UMR_EV_AVT_ACTION_GET_MEDIA_INFO_EXT)))
        {
            status = SSM_UPNP_Device_ServiceActionResults(g_avt_service_handle,
                                        (const char *)f_pending_req->action_name,
                                        f_pending_req->action_request,
                                        f_pending_req->action_result,
                                        (int32_t *)&errorCode,
                                        NULL,
                                        f_pending_req->cookie);

            /* CQ 1479510 - Clear pending req if timer has expired */
            ClearPendingRequest();

            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_UpdateTimerExpiryHandler", \
                               "ServiceActionResults return status 0x%X ", status));
            status = status; /* PC_Lint*/
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_UpdateTimerExpiryHandler", \
                           "Payload is NULL.or  service handle 0x%X ", g_avt_service_handle));
    }

    if(timer_expiry_valid)
    {
        /* Action Serialization Handling */
        f_avt_pending_set_action_response = FALSE;

        (void)UMR_AVT_ProcessPendingAction();
    }
}

/*******************************************************************************
 *
 *  Function Name : UMR_AVT_COMM_ACCP_UpdateTimerExpiryHandler
 *  Description   : Command Acceptance Timer expiry Event Handler.
 *
 *  Parameters    : IN: payload
 *
 *  Returns       : void
 *
 ******************************************************************************/
void UMR_AVT_COMM_ACCP_UpdateTimerExpiryHandler(UMR_EVENT event, void *payload)
{
    UMR_AVT_UpdateTimerExpiryHandler(event, payload);
}
/*******************************************************************************
 *
 *  Function Name : UMR_AVT_COMM_ACCP_UpdateTimerExpiryHandler
 *  Description   : Response status Timer expiry Event Handler.
 *
 *  Parameters    : IN: payload
 *
 *  Returns       : void
 *
 ******************************************************************************/
void UMR_AVT_RESP_STATUS_UpdateTimerExpiryHandler(UMR_EVENT event, void *payload)
{
    UMR_AVT_UpdateTimerExpiryHandler(event, payload);
}

/**********************************************************************************
 *
 *  Function Name : API_UMR_AVT_UpdateStatus
 *  Description   : Application calls AVT to update status with different descriptors.
 *
 *  Parameters    : IN: desc
 *
 *  Returns       : STATUS
 *
 *********************************************************************************/
STATUS API_UMR_AVT_UpdateStatus(UBYTE *desc)
{
    UMR_AVT_PL_STATUS_UPDATE  *payload = NULL;
    SYSTEM_STATUS   status = NOT_OK;
    UMR_MESSAGE     msg = {UMR_EV_INVALID, NULL, NULL, 0};
    UBYTE           comm_id = 0;
    USHORT          desc_length = 0;
    USHORT          bytes_parsed = 0;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "API_UMR_AVT_UpdateStatus", \
                "Called by task %03lu", CORE_GET_TASK_ID));

    if(NULL != desc)
    {
        /* collecting command identifier. */
        comm_id = RetrieveByteFromDescriptor(desc, &bytes_parsed);
        desc_length = RetrieveShortFromDescriptor(desc, &bytes_parsed);
        desc_length += (1 + 2); /* Desc_tag size + desc len size */

        payload = (UMR_AVT_PL_STATUS_UPDATE *)UMR_MEM_POOL_AllocateMemory(
                                                        sizeof(UMR_AVT_PL_STATUS_UPDATE));

        if(NULL != payload)
        {
            payload->desc = (UBYTE *)UMR_MEM_POOL_AllocateMemory(desc_length);
            if(NULL != payload->desc)
            {
                /* Making a copy of the desc in our buffer. */
                memcpy((void*)payload->desc, (const void*)desc, desc_length);

                msg.payload = (void *)payload;
                msg.handler = UMR_AVT_UpdateStatusHandler;
                msg.umr_msg_size = sizeof(UMR_MESSAGE);
                msg.event = UMR_EV_AVT_ACTION_STATUS_UPDATE;

                status = UMR_PostEvent(&msg);
                if(SYSTEM_STATUS_OK != status)
                {
                    UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "API_UMR_AVT_UpdateStatus", \
                           "UMR_PostEvent() Failed with status 0x%X !", status));
                    status = ERROR;
                }
                else
                {
                    status = OK;
                }
            }
            else
            {
                status = ERROR;
            }
        }
        else
        {
            status = ERROR;
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "API_UMR_AVT_UpdateStatus", \
                   "MEMMAN_API_AllocStaticP() Failed to create msg or payload !"));
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "API_UMR_AVT_UpdateStatus", \
                "Input Desc is NULL! Anyhow, cant notify ssm upnp. Pls check !"));
    }

    /* Send action response here to unblock ssm upnp,
     * because if posting fails for comm accp, handler cant post response. */
    if((ERROR == status) && (UMR_AVT_RESP_COMMAND_ACCEPTANCE == comm_id))
    {
        (void)UMR_AVT_GenerateSetActionResponse(f_pending_req, AVT_ERR_ACTION_FAILED);
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "API_UMR_AVT_UpdateStatus", "Status = 0x%X", status));
    return status;
}

/**********************************************************************************
 *
 *  Function Name : AVT_PRV_GET_action_name
 *  Description   : Called to retrieve the action name.
 *
 *  Parameters    : IN: action_name
 *
 *  Returns       : void
 *
 *********************************************************************************/
static void AVT_PRV_GET_action_name(UBYTE *action_name)
{
    if(NULL != f_pending_req)
    {
        if(f_pending_req->event ==  UMR_EV_AVT_ACTION_SET_TRANSPORT_URI)
        {
            strcpy((char *)action_name, (char *)UMR_AVT_ACTION_NAME_SETAVTRANSPORT_URI);
        }
        else if(f_pending_req->event ==  UMR_EV_AVT_ACTION_STOP)
        {
            strcpy((char *)action_name, (char *)UMR_AVT_ACTION_NAME_STOP);
        }
        else if(f_pending_req->event ==  UMR_EV_AVT_ACTION_PLAY_SPEED)
        {
            strcpy((char *)action_name, (char *)UMR_AVT_ACTION_NAME_PLAY);
        }
        else if(f_pending_req->event ==  UMR_EV_AVT_ACTION_SEEK)
        {
            strcpy((char *)action_name, (char *)UMR_AVT_ACTION_NAME_SEEK);
        }
        else if(f_pending_req->event ==  UMR_EV_AVT_ACTION_PAUSE)
        {
            strcpy((char *)action_name, (char *)UMR_AVT_ACTION_NAME_PAUSE);
        }
        else if(f_pending_req->event ==  UMR_EV_AVT_ACTION_X_DLNA_PS)
        {
            strcpy((char *)action_name, (char *)UMR_AVT_ACTION_NAME_X_DLNA_PS);
        }
        else if(f_pending_req->event ==  UMR_EV_AVT_ACTION_GET_POSITION_INFO) /*CQ 1465265*/
        {
            strcpy((char *)action_name, (char *)UMR_AVT_ACTION_NAME_GET_POSITION_INFO);
        }
        else if(f_pending_req->event ==  UMR_EV_AVT_ACTION_GET_MEDIA_INFO)
        {
            strcpy((char *)action_name, (char *)UMR_AVT_ACTION_NAME_GET_MEDIA_INFO);
        }
        else if(f_pending_req->event ==  UMR_EV_AVT_ACTION_GET_MEDIA_INFO_EXT)
        {
            strcpy((char *)action_name, (char *)UMR_AVT_ACTION_NAME_GET_MEDIA_INFO_EXT);
        }
        else
        {
            strcpy((char *)action_name, (char *)"Unknown_Action");
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AVT_PRV_GET_action_name", "Invalid action !"));
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AVT_PRV_GET_action_name", \
                                    "f_pending_req action is NULL!"));
    }
}

/**********************************************************************************
 *
 *  Function Name : AVT_Create_ResponseXMLDoc
 *  Description   : Creates the XML response document.
 *
 *  Parameters    : IN: none
 *
 *  Returns       : void
 *
 *********************************************************************************/
SYSTEM_STATUS AVT_Create_ResponseXMLDoc(SYSTEMUTIL_XML_Node_t action_result,
                                                SYSTEMUTIL_XML_Element_t *new_element,
                                                char *get_action_name)
{
    SYSTEM_STATUS            status = SYSTEM_STATUS_NOT_OK;
    UBYTE *action_name              = NULL;
    BYTE *l_action_name             = NULL;
    const BYTE l_token[]            = "u:";

    if(NULL != action_result)
    {
        action_name = (UBYTE *)UMR_MEM_POOL_AllocateMemory(256U);
        if(NULL != action_name)
        {
            if(NULL == get_action_name)
            {
                AVT_PRV_GET_action_name(action_name);
            }
            else
            {
                strcpy((char *)action_name, (char *)get_action_name);
            }

            l_action_name = UMR_MEM_POOL_AllocateMemory(256U);

            if((l_action_name != NULL))
            {
                (void)strcpy((char *)l_action_name, (const char *)l_token);
                (void)strcat((char *)l_action_name, (const char *)action_name);
                (void)strcat((char *)l_action_name, (const char *)"Response");

                /*Format response to SSM */
                if (!SYSTEM_STATUS_IS_OK(UMR_XML_UTIL_AppendNewChildElementNS(action_result,
                                                                              new_element,
                                                                              (const DOMString)l_action_name,
                                                                              "http://www.w3.org/2000/xmlns/",
                                                                             (const DOMString)"xmlns:u",
                                                                             NSURI_UPNP_AVT_V2)))
                {
                    UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AVT_Create_ResponseXMLDoc", \
                            "AppendNewChildElementNS() fails"));
                }
                else
                {
                    UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AVT_Create_ResponseXMLDoc", \
                                            "Response generated !"));
                    status = SYSTEM_STATUS_OK;
                }

                /* Freeing AVT name string memory */
                (void)UMR_MEM_POOL_FreeMemory((void*)l_action_name);
                l_action_name = NULL;
            }
            else
            {
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AVT_Create_ResponseXMLDoc", \
                                        "l_action_name is not allocated memory. !"));
            }
            (void)UMR_MEM_POOL_FreeMemory((void*)action_name);
            action_name = NULL;
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AVT_Create_ResponseXMLDoc", \
                                    "action_name is not allocated memory. !"));
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AVT_Create_ResponseXMLDoc", \
                                "action_result OR  new_element is NULL. !"));
    }

    return status;
}

/**********************************************************************************
 *
 *  Function Name : AVT_StateVariablesUpdate
 *  Description   : For any action, updates the status to the lower layer.
 *
 *  Parameters    : IN: system_stat
 *
 *  Returns       : SYSTEM_STATUS_OK/SYSTEM_STATUS_NOT_OK
 *
 *********************************************************************************/
static SYSTEM_STATUS AVT_StateVariablesUpdate(UMR_AVT_SYSTEM_STATE *system_stat, UBYTE response_id)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    UBYTE         num_vals = 0;
    char **var_names = NULL;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AVT_StateVariablesUpdate", \
                    "entry : response_id %u ", response_id ));

    switch(response_id)
    {
        case UMR_AVT_RESP_PLAY_STOPPED:
            num_vals = MAX_PLAY_STOPPED_UPDATE_STATE_VARS;
            var_names = (char **)f_avt_play_stopped_state_vars;
            status = UMR_AVT_Stop_Update_State(system_stat, (const char **)var_names);
        break;

        case UMR_AVT_RESP_PLAY_SPEED:
            num_vals = MAX_SPEED_CHANGED_UPDATE_STATE_VARS;
            var_names = (char **)f_avt_speed_changed_state_vars;
            status = UMR_AVT_Speed_Update_State(system_stat, (const char **)var_names);
        break;

        case UMR_AVT_RESP_END_OF_FILE_REACHED:
            num_vals = MAX_EOF_REACHED_OTT_UPDATE_STATE_VARS;
            var_names = (char **)f_avt_eof_reached_state_vars;
            status = UMR_AVT_EOF_Update_State(system_stat, (const char **)var_names);
        break;

        case UMR_AVT_RESP_BEGINNING_OF_FILE_REACHED:
            num_vals = MAX_BOF_REACHED_OTT_UPDATE_STATE_VARS;
            var_names = (char **)f_avt_bof_reached_state_vars;
            status = UMR_AVT_BOF_Update_State(system_stat, (const char **)var_names);
        break;

        case UMR_AVT_RESP_POSITION_CHANGED:
            num_vals = MAX_POS_CHANGED_OTT_UPDATE_STATE_VARS;
            var_names = (char **)f_avt_pos_changed_state_vars;
            status = UMR_AVT_Pos_Changed_Update_State(system_stat, (const char **)var_names);
        break;

        default:
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AVT_StateVariablesUpdate", \
                             "Unknown action type response_id %d", response_id));
            status = SYSTEM_STATUS_NOT_OK;
        break;
    }

    /* Handling Last Change State variable updates here */
    if(SYSTEM_STATUS_OK == status)
    {
        status = UMR_AVT_Send_LastChange_Update(num_vals, (const char **)var_names, g_avt_service_handle);
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AVT_StateVariablesUpdate", "invalid response id !"));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "AVT_StateVariablesUpdate", "exit: status 0x%X", status));

    return status;
}

static SYSTEM_STATUS AVT_FillTimePositions(SYSTEMUTIL_XML_Element_t *resp_element, char *position)
{
    ULONG err_code = AVT_ERR_ACTION_FAILED;
    char rel_time[AVT_MAX_DURATION_STR_SIZE] = {0};

    if(UMR_AVT_IsOTTService(&f_system_state))
    {
        if(strcmp(position,"00:00:00"))
        {
            snprintf(rel_time,AVT_MAX_DURATION_STR_SIZE,"-%s",position);
        }
        else
        {
            strcpy(rel_time,position);
        }

        if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t )(*resp_element),
                                                              (const DOMString)"RelTime",
                                                              (const DOMString)rel_time))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetRelativeTime",
                    "UMR_XML_UTIL_AppendChildElementAndTextNode call failed for RelTime"));
        }
        /*For OTT service, all trick modes are time shifted so the Absolute position would be always
          "00:00:00" */
        else if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t )(*resp_element),
                                                      (const DOMString)"AbsTime",
                                                      (const DOMString)"00:00:00"))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetRelativeTime",
                    "UMR_XML_UTIL_AppendChildElementAndTextNode call failed for RelTime"));
        }
        else
        {
            err_code = AVT_ERR_NONE;
        }
    }
    else
    {
    /* If the service implementation does not support relative time-based position
       information, then this state variable MUST be set to “NOT_IMPLEMENTED" */
        if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)(*resp_element),
                                                              (const DOMString)"RelTime",
                                                              (const DOMString)"NOT_IMPLEMENTED" ))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetRelativeTime",
                    "UMR_XML_UTIL_AppendChildElementAndTextNode call failed for RelTime"));
        }
        else if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t )(*resp_element),
                                              (const DOMString)"AbsTime",
                                              (const DOMString)position))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetRelativeTime",
                    "UMR_XML_UTIL_AppendChildElementAndTextNode call failed for RelTime"));
        }
        else
        {
            err_code = AVT_ERR_NONE;
        }
    }

    return err_code;
}

/**********************************************************************************
 *
 *  Function Name : UMR_AVT_Send_GetPositionInfo_Resp
 *  Description   : Sends the response to SSM-UPNP for a GetPositionInfo action
 *
 *  Parameters    : system_state - Current system state from which required parameters will be used in response
 *
 *  Returns       : AVT_ERR_NONE - If success.
 *                  AVT_ERROR_ACTION_FAILED - If failed to send response.
 *
 *********************************************************************************/
static SYSTEM_STATUS UMR_AVT_Send_GetPositionInfo_Resp(UMR_AVT_MEDIA_INFO_PROPS *media_info_props)
{
    ULONG    err_code       = AVT_ERR_ACTION_FAILED;
    SYSTEMUTIL_XML_Element_t resp_element = NULL;
    char abs_position[AVT_MAX_DURATION_STR_SIZE] = {0};
    char curr_track_duration[AVT_MAX_DURATION_STR_SIZE] = {0};
    UBYTE hours = 0;
    UBYTE mins = 0;
    UBYTE secs = 0;
    char *uri = NULL;
    DOMString cds_xml_fragment = NULL;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_AVT_Send_GetPositionInfo_Resp", "Called by task %03lu", CORE_GET_TASK_ID));


    ConvertMilliSecsToHrMinSecs((const ULONG)media_info_props->current_track_position,
                                &hours, &mins, &secs);
    /* Format the Absolute position in the format HH:MM:SS */
    sprintf ((char*)abs_position, "%02u:%02u:%02u", hours, mins, secs);


    ConvertMilliSecsToHrMinSecs((const ULONG)media_info_props->current_track_duration,
                                &hours, &mins, &secs);
    /* Format the CurrentTrackDuration in the format HH:MM:SS */
    sprintf ((char*)curr_track_duration, "%02u:%02u:%02u", hours, mins, secs);

    /* CQ 1469727 */
    uri = (char*)UMR_MEM_POOL_AllocateMemory(UMR_AVT_MAX_EXTERNAL_URL_LEN);
    if(NULL != uri)
    {
        memset((void *)uri, '\0', UMR_AVT_MAX_EXTERNAL_URL_LEN);
        AVT_GenerateURIFromSystemState(&f_system_state, uri);
    }
    cds_xml_fragment = UMR_AVT_Generate_CDS_XML_Fragment(media_info_props,
                                                         &f_system_state,
                                                         FALSE);

    if(SYSTEM_STATUS_OK != AVT_Create_ResponseXMLDoc(f_pending_req->action_result,
                                     &resp_element,
                                     UMR_AVT_ACTION_NAME_GET_POSITION_INFO))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Send_GetPositionInfo_Resp","AVT_Create_ResponseXMLDoc failed !!"));
    }
    /* set up XML document for response */
    /* According to AVT spec For track unaware media, this state variable is always 1*/
    else if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)resp_element,
                                                              (const DOMString)"Track",
                                                              (const DOMString)"1" ))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Send_GetPositionInfo_Resp",
                 "UMR_XML_UTIL_AppendChildElementAndTextNode call failed for Track"));
    }
    else if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)resp_element,
                                                              (const DOMString)"TrackDuration",
                                                              (const DOMString)curr_track_duration ))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Send_GetPositionInfo_Resp",
                 "UMR_XML_UTIL_AppendChildElementAndTextNode call failed for TrackDuration"));
    }
    /* If the implementation does not support metadata it is
       set to "NOT_IMPLEMENTED" */
    else if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)resp_element,
                                                              (const DOMString)"TrackMetaData",
                                                              (const DOMString)cds_xml_fragment ))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Send_GetPositionInfo_Resp",
                 "UMR_XML_UTIL_AppendChildElementAndTextNode call failed for TrackMetaData"));
    }
    else if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)resp_element,
                                                              (const DOMString)"TrackURI",
                                                              (const DOMString)uri))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Send_GetPositionInfo_Resp",
                 "UMR_XML_UTIL_AppendChildElementAndTextNode call failed for TrackURI"));
    }
    /* If the service implementation does not support relative time-based position
       information, then this state variable MUST be set to “NOT_IMPLEMENTED" */
    else if(SYSTEM_STATUS_OK != AVT_FillTimePositions(&resp_element, abs_position))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Send_GetPositionInfo_Resp",
                "AVT_FillTimePositions call failed for RelTime"));
    }
    /* If the service implementation does not support relative count-based position information, then this state
       variable MUST be set to the maximum value of the i4 data type */
    else if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)resp_element,
                                                              (const DOMString)"RelCount",
                                                              (const DOMString)"2147483647" ))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Send_GetPositionInfo_Resp",
                "UMR_XML_UTIL_AppendChildElementAndTextNode call failed for RelCount"));
    }
    /* If the service implementation does not support absolute count-based position information,
       then this state variable MUST be set to the value 2147483647 */
    else if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)resp_element,
                                                              (const DOMString)"AbsCount",
                                                              (const DOMString)"2147483647" ))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Send_GetPositionInfo_Resp",
                 "UMR_XML_UTIL_AppendChildElementAndTextNode call failed for AbsCount"));
    }
    else
    {
        err_code = AVT_ERR_NONE;
    }

    (void)UMR_AVT_SetResponseToSsm(f_pending_req->action_request,
                                   f_pending_req->action_result,
                                   f_pending_req->cookie,
                                   (const char *)f_pending_req->action_name,
                                   err_code);

    if(NULL != cds_xml_fragment)
    {
        UMR_XML_UTIL_FreeDomString(cds_xml_fragment);
    }

    /* CQ 1469727 */
    if(uri != NULL)
    {
        UMR_MEM_POOL_FreeMemory((void*)uri);
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_AVT_Send_GetPositionInfo_Resp", "err code %lu", err_code));
    return err_code;
}

/**********************************************************************************
 *
 *  Function Name : UMR_AVT_Send_GetMediaInfo_Resp
 *  Description   : Sends the response to SSM-UPNP for a GetMediaInfo/GetMediaInfo_Ext action
 *
 *  Parameters    : UMR_AVT_MEDIA_INFO_PROPS *media_info_props - Properties to be added in response
 *
 *  Returns       : AVT_ERR_NONE - If success.
 *                  AVT_ERROR_ACTION_FAILED - If failed to send response.
 *
 *********************************************************************************/
static SYSTEM_STATUS UMR_AVT_Send_GetMediaInfo_Resp(UMR_AVT_MEDIA_INFO_PROPS *media_info_props,
                                                    BOOL extended_info_req,
                                                    BOOL is_pdl)
{
    ULONG    err_code       = AVT_ERR_ACTION_FAILED;
    SYSTEMUTIL_XML_Element_t resp_element = NULL;
    char *uri = NULL;
    char curr_track_duration[AVT_MAX_DURATION_STR_SIZE] = {0};
    UBYTE hours = 0;
    UBYTE mins = 0;
    UBYTE secs = 0;
    DOMString cds_xml_fragment = NULL;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_AVT_Send_GetMediaInfo_Resp", "Called by task %03lu", CORE_GET_TASK_ID));

    ConvertMilliSecsToHrMinSecs((const ULONG)media_info_props->current_track_duration,
                                &hours, &mins, &secs);
    /* Format the CurrentTrackDuration in the format HH:MM:SS */
    sprintf ((char*)curr_track_duration, "%02u:%02u:%02u", hours, mins, secs);

    /* CQ 1469727 */
    uri = (char*)UMR_MEM_POOL_AllocateMemory(UMR_AVT_MAX_EXTERNAL_URL_LEN);
    if(NULL != uri)
    {
        memset((void *)uri, '\0', UMR_AVT_MAX_EXTERNAL_URL_LEN);
        AVT_GenerateURIFromSystemState(&f_system_state, uri);
    }

    do
    {
        if(SYSTEM_STATUS_OK != AVT_Create_ResponseXMLDoc(f_pending_req->action_result,
                                                         &resp_element,
                                                         NULL)) /* CQ 1465265*/
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Send_GetMediaInfo_Resp","AVT_Create_ResponseXMLDoc failed !!"));
            break;
        }
        /* set up XML document for response */
        /* According to AVT spec For track unaware media, this state variable is always 1*/
        if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)resp_element,
                                      (const DOMString)"NrTracks",
                                      (const DOMString)"1" ))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Send_GetMediaInfo_Resp",
                     "UMR_XML_UTIL_AppendChildElementAndTextNode call failed for NrTracks"));
            break;
        }

        if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)resp_element,
                                      (const DOMString)"MediaDuration",
                                      (const DOMString)curr_track_duration ))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Send_GetMediaInfo_Resp",
                     "UMR_XML_UTIL_AppendChildElementAndTextNode call failed for MediaDuration"));
            break;
        }

        if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)resp_element,
                                      (const DOMString)"CurrentURI",
                                      (const DOMString)uri))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Send_GetMediaInfo_Resp",
                     "UMR_XML_UTIL_AppendChildElementAndTextNode call failed for TrackURI"));
            break;
        }

        cds_xml_fragment = UMR_AVT_Generate_CDS_XML_Fragment(media_info_props,
                                                             &f_system_state,
                                                             is_pdl);

        if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)resp_element,
                                   (const DOMString)"CurrentURIMetaData",
                                   (const DOMString)cds_xml_fragment ))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Send_GetMediaInfo_Resp",
                     "UMR_XML_UTIL_AppendChildElementAndTextNode call failed for TrackMetaData"));
            break;
        }

        UMR_XML_UTIL_FreeDomString(cds_xml_fragment);

        /* If the service implementation does not support relative time-based position
           information, then this state variable MUST be set to “NOT_IMPLEMENTED" */
        if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)resp_element,
                                       (const DOMString)"NextURI",
                                       (const DOMString)"NOT_IMPLEMENTED" ))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Send_GetMediaInfo_Resp",
                    "UMR_XML_UTIL_AppendChildElementAndTextNode call failed for NextURI"));
            break;
        }

        if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)resp_element,
                                       (const DOMString)"NextURIMetaData",
                                       (const DOMString)"NOT_IMPLEMENTED"))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Send_GetMediaInfo_Resp",
                    "UMR_XML_UTIL_AppendChildElementAndTextNode call failed for NextURIMetaData"));
            break;
        }

        if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode(
                                          (SYSTEMUTIL_XML_Node_t)resp_element,
                                          (const DOMString)"PlayMedium",
                                          (const DOMString)"NONE" ))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Send_GetMediaInfo_Resp",
                    "UMR_XML_UTIL_AppendChildElementAndTextNode call failed for PlayMedium"));
            break;
        }

        if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)resp_element,
                                    (const DOMString)"RecordMedium",
                                    (const DOMString)"NOT_IMPLEMENTED" ))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Send_GetMediaInfo_Resp",
                     "UMR_XML_UTIL_AppendChildElementAndTextNode call failed for RecordMedium"));
            break;
        }

        if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)resp_element,
                                         (const DOMString)"WriteStatus",
                                         (const DOMString)"NOT_IMPLEMENTED" ))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_Send_GetMediaInfo_Resp",
                     "UMR_XML_UTIL_AppendChildElementAndTextNode call failed for WriteStatus"));
            break;
        }

        if(TRUE == extended_info_req)
        {
            if(SYSTEM_STATUS_OK != UMR_XML_UTIL_AppendChildElementAndTextNode(
                                            (SYSTEMUTIL_XML_Node_t)resp_element,
                                            (const DOMString)"CurrentType",
                                            (const DOMString)"TRACK_UNAWARE"))
            {
               UMR_DBG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        "UMR_AVT_GetMediaInfo_Ext",
                        "Failed in call to UMR_XML_UTIL_AppendChildElementAndTextNode"));
                break;
            }
        }

        err_code = AVT_ERR_NONE;
    }while(0);

    (void)UMR_AVT_SetResponseToSsm(f_pending_req->action_request,
                                   f_pending_req->action_result,
                                   f_pending_req->cookie,
                                   (const char *)f_pending_req->action_name,
                                   err_code);

    /* CQ 1469727 */
    if(uri != NULL)
    {
        UMR_MEM_POOL_FreeMemory((void*)uri);
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_AVT_Send_GetMediaInfo_Resp", "err code %lu", err_code));
    return err_code;
}

/*******************************************************************************
 *
 *  Function Name : UMR_AVT_UpdateStatusHandler
 *  Description   : Event handler for response from application for action request.
 *
 *  Parameters    : IN: event, payload
 *
 *  Returns       : void
 *
 ******************************************************************************/
static void UMR_AVT_UpdateStatusHandler(UMR_EVENT event, void* payload)
{
    UMR_AVT_PL_STATUS_UPDATE  *command_payload = NULL;
    SYSTEM_STATUS     status  = SYSTEM_STATUS_OK;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_AVT_UpdateStatusHandler", \
                                            "ENTRY event %d", event));

    command_payload = (UMR_AVT_PL_STATUS_UPDATE *)payload;

    if((NULL != command_payload) && (NULL != command_payload->desc))
    {
        UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_AVT_UpdateStatusHandler", \
                "Application calls for command: %u", command_payload->desc[AVT_DESC_ID_INDEX]));

        if(UMR_AVT_RESP_COMMAND_ACCEPTANCE == command_payload->desc[AVT_DESC_ID_INDEX])
        {
            status = UMR_AVT_HandleAcceptanceCommand(command_payload->desc);
        }
        else
        {
            status = UMR_AVT_HandleResponseCommand(command_payload->desc);
        }
        status = status; /* PC_Lint */

        /* Deleting the descriptor received from EPG Engine*/
        if(NULL != command_payload->desc)
        {
            (void)UMR_MEM_POOL_FreeMemory((void *)command_payload->desc);
            command_payload->desc = NULL;
        }

        /* Free the data storage passed in from AVT. */
        if(NULL != command_payload)
        {
            (void)UMR_MEM_POOL_FreeMemory((void *)command_payload);
            command_payload = NULL;
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_AVT_UpdateStatusHandler", \
                         "Payload or desc received is NULL !! "));
    }
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_AVT_UpdateStatusHandler", "EXIT ..."));
}

/*******************************************************************************
 *
 *  Function Name : UMR_AVT_Send_LastChange_Update
 *  Description   : send last change update to Companion Device.
 *
 *  Parameters    : IN: num_values,
                    IN: var_names,
                    IN: service_handle
 *
 *  Returns       : SYSTEM_STATUS_OK, or SYSTEM_STATUS_NOT_OK
 *
 ******************************************************************************/
SYSTEM_STATUS UMR_AVT_Send_LastChange_Update(ULONG num_values, const char **var_names, SSM_UPNP_ServiceHdl service_handle)
{
    SYSTEMUTIL_XML_Document_t doc = NULL;
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    char **var_values = NULL;
    DOMString value = NULL;
    ULONG i = 0;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_AVT_Send_LastChange_Update",
                    "entry: serv hdl %u", service_handle));

    var_values = UMR_MEM_POOL_AllocateMemory((uint32_t)256);

    if(NULL != var_values)
    {
        if(SYSTEM_STATUS_OK != UMR_XML_UTIL_LastChangeDoc_Create(&doc))
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_Send_LastChange_Update", \
                             "UMR_XML_UTIL_LastChangeDoc_Create() fails"));
            status = SYSTEM_STATUS_NOT_OK;
        }
        else
        {
            if((service_handle != UMR_AVT_SERVICE_HDL_INVALID) && (var_values != NULL))
            {
                for(i = 0; i < num_values; i++)
                {
                    var_values[i] = (char*)UMR_MEM_POOL_AllocateMemory((uint32_t)256);
                    if(NULL == var_values[i])
                    {
                        status = SYSTEM_STATUS_NOT_OK;
                        break;
                    }
                }

                if(SYSTEM_STATUS_OK == status)
                {
                    /* get state variables values from SSM */
                    if(SSM_STATUS_OK != SSM_UPNP_Device_Service_GetStateVariablesAsStrings( service_handle,
                                                                                    (ULONG)num_values,
                                                                                    (char**)var_names,
                                                                                    (char**)var_values ))
                    {
                        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_Send_LastChange_Update", \
                                         "GetStateVariablesAsStrings() fails"));
                        status = SYSTEM_STATUS_NOT_OK;
                    }
                    else if(SYSTEM_STATUS_OK != UMR_XML_UTIL_LastChange_Add_Attr(doc,
                                                                             (char **)var_names,
                                                                             var_values,
                                                                             num_values))
                    {
                        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_Send_LastChange_Update", \
                                         "UMR_XML_UTIL_LastChange_Add_Attr() fails"));
                        status = SYSTEM_STATUS_NOT_OK;
                    }
                    else
                    {
                        /* LastChange is XML doc. so this must be escaped before passing to SSM */
                        value = SYSTEMUTIL_XML_DocumenttoString(doc, g_umr_xml_ctx);
                        if(value != NULL)
                        {
                            if(SSM_STATUS_OK != SSM_UPNP_Device_Service_SetStateVariablesFromStrings(service_handle,
                                                                              (size_t)1U,
                                                                              &UMR_AVT_LASTCHANGE_STATE_VAR,
                                                                              (const char **)&value ))
                            {
                                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_Send_LastChange_Update", \
                                                 "SetStateVariablesFromStrings() fails"));
                                status = SYSTEM_STATUS_NOT_OK;
                            }

                            SYSTEMUTIL_XML_FreeDOMString(value, g_umr_xml_ctx);
                        }
                        else
                        {
                            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_Send_LastChange_Update", \
                                             "SYSTEMUTIL_XML_DocumenttoString() fails"));
                            status = SYSTEM_STATUS_NOT_OK;
                        }
                    }
                }
                else
                {
                    UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_Send_LastChange_Update", \
                                         "Memory allocation failed. Please check !!"));
                }

                for (i = 0; i < num_values; i++)
                {
                    if (var_values[i] != NULL)
                    {
                        (void)UMR_MEM_POOL_FreeMemory((void *)(var_values[i]));
                        var_values[i] = NULL;
                    }
                }
            }
            else
            {
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_Send_LastChange_Update", \
                                     "service handle invalid or status is 0x%X", status));
            }

            SYSTEMUTIL_XML_Document_free(doc);
        }

        (void)UMR_MEM_POOL_FreeMemory((void *)var_values);
        var_values = NULL;
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_Send_LastChange_Update", \
                             "mem allocation for var_values failed"));
        status = SYSTEM_STATUS_NOT_OK;
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_AVT_Send_LastChange_Update", \
                     "return status 0x%X", status));
    return status;
}


static BOOL AVT_Validate_PlayStartDescriptor(UBYTE* desc, USHORT* bytes_parsed)
{
    UMR_AVT_SERVICE_REF service_ref = {0};
    BOOL ret_val = FALSE;
    LONG speed = 0;
    LONG position = 0;
    USHORT desc_length = 0;
    UBYTE desc_type = 0;

    desc_length =  RetrieveShortFromDescriptor(desc, bytes_parsed);
    desc_type   =  RetrieveByteFromDescriptor(desc, bytes_parsed);
    desc_length = desc_length; /* PC- Lint */

    switch(desc_type)
    {
        /* CQ 1460564*/
        case UMR_AVT_TRANSPORT_TYPE_LIVE:
             ret_val = IsValidLiveServiceRef(desc, bytes_parsed, &service_ref);
             break;

        case UMR_AVT_TRANSPORT_TYPE_RECORDED:
        {
            ret_val = IsValidFolderName(desc, bytes_parsed, NULL, NULL);

            position = RetrieveLongFromDescriptor(desc, bytes_parsed);
            speed  = RetrieveLongFromDescriptor(desc, bytes_parsed);
            position = position; /* PC-Lint */

            if((ret_val == TRUE) &&
               (f_pending_req->state_requested.speed == speed))
            /* Position need not be compared for start desc validation. */
            {
                ret_val = TRUE;
            }
        }
        break;

        case UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK:
        {
            ret_val = IsValidHNInfo(desc, bytes_parsed, NULL, NULL, NULL);
            position = RetrieveLongFromDescriptor(desc, bytes_parsed);
            speed  = RetrieveLongFromDescriptor(desc, bytes_parsed);
            position = position; /* PC-Lint */

            if((ret_val == TRUE) &&
               (f_pending_req->state_requested.speed == speed))
            /* Position need not be compared for start desc validation. */
            {
                ret_val = TRUE;
            }
        }
            break;

        /* CQ 1469727 */
        case UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI:
        {
            ret_val = IsValidUri(desc, bytes_parsed, NULL, NULL);
        }
        break;

        default:
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AVT_Validate_PlayStartDescriptor", \
                                    "Wrong Transport Type passed in desc_type %d!!", desc_type));
            break;
    }

    return ret_val;
}


static BOOL AVT_Validate_PlaySpeedDescriptor(UBYTE* desc, USHORT* bytes_parsed)
{
    USHORT desc_length = 0;
    UBYTE desc_type = 0;
    UMR_AVT_SERVICE_REF service_ref = {0};
    BOOL ret_val = FALSE;
    LONG speed = 0;

    desc_length = RetrieveShortFromDescriptor(desc, bytes_parsed);
    speed = RetrieveLongFromDescriptor(desc, bytes_parsed);
    desc_type =  RetrieveByteFromDescriptor(desc, bytes_parsed);
    desc_length = desc_length; /* PC-Lint */

    switch(desc_type)
    {
        /* CQ 1460564*/
        case UMR_AVT_TRANSPORT_TYPE_RB:
        {
            if((IsValidRBServiceRef(desc, bytes_parsed, &service_ref) == TRUE) &&
               (speed == f_pending_req->state_requested.speed))
            {
                ret_val = TRUE;
            }
        }
        break;

        case UMR_AVT_TRANSPORT_TYPE_RECORDED:
        {
            if((IsValidFolderName(desc, bytes_parsed, NULL,NULL) == TRUE) &&
                (f_pending_req->state_requested.speed == speed))
            {
                ret_val = TRUE;
            }
        }
        break;

        case UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK:
        {
            if((IsValidHNInfo(desc, bytes_parsed, NULL, NULL, NULL) == TRUE) &&
                (f_pending_req->state_requested.speed == speed))
            {
                ret_val = TRUE;
            }
        }
        break;

        /* CQ 1469727 */
        case UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI:
        {
            ret_val = IsValidUri(desc, bytes_parsed, NULL, NULL);
        }
        break;

        case UMR_AVT_TRANSPORT_TYPE_LIVE:
        {
            if ((IsValidLiveServiceRef(desc, bytes_parsed, &service_ref)) &&
                (speed == f_pending_req->state_requested.speed))
            {
                ret_val = TRUE;
            }
        }
        break;

        default:
            UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "AVT_Validate_PlaySpeedDescriptor", \
                             "Invalid transport type   desc_type %d!!! ..", desc_type));
            break;
    }
    return ret_val;
}

static BOOL AVT_ValidatePlayJumpDescriptor(UBYTE* desc, USHORT* bytes_parsed)
{
    USHORT desc_length = 0;
    UBYTE desc_type = 0;
    BOOL ret_val = FALSE;
    LONG position = 0;
    UMR_AVT_SERVICE_REF serv_ref = {0};

    desc_length =RetrieveShortFromDescriptor(desc, bytes_parsed);
    position = RetrieveLongFromDescriptor(desc, bytes_parsed);
    desc_type =  RetrieveByteFromDescriptor(desc, bytes_parsed);
    desc_length = desc_length; /* PC-Lint */
    position = position; /* PC-Lint */

    switch(desc_type)
    {
        /* CQ 1460564*/
        case UMR_AVT_TRANSPORT_TYPE_RECORDED:
        {
            if((IsValidFolderName(desc, bytes_parsed, NULL,NULL) == TRUE) &&
                (f_pending_req->state_requested.position == position))
            {
                ret_val = TRUE;
            }
        }
        break;

        case UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK:
        {
            if((IsValidHNInfo(desc, bytes_parsed, NULL, NULL, NULL) == TRUE) &&
                (f_pending_req->state_requested.position == position))
            {
                ret_val = TRUE;
            }
        }
        break;

        case UMR_AVT_TRANSPORT_TYPE_LIVE:
            if (IsValidLiveServiceRef( desc, bytes_parsed, &serv_ref) &&
                (f_pending_req->state_requested.position) == position)
            {
                 ret_val = TRUE;
            }
            break;

        default:
            UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "AVT_ValidatePlayJumpDescriptor", \
                             "Invalid transport type   desc_type %d!!! ..", desc_type));
            break;

    }
    return ret_val;
}

static BOOL AVT_ValidateStopDescriptor(UBYTE* desc, USHORT* bytes_parsed)
{
    USHORT desc_length = 0;
    UBYTE desc_type = 0;
    UMR_AVT_SERVICE_REF service_ref = {0};
    BOOL ret_val = FALSE;

    desc_length = RetrieveShortFromDescriptor(desc, bytes_parsed);
    desc_type =  RetrieveByteFromDescriptor(desc, bytes_parsed);
    desc_length = desc_length; /* PC-Lint */

    switch(desc_type)
    {
        /* CQ 1460564*/
        case UMR_AVT_TRANSPORT_TYPE_RB:
            ret_val = IsValidRBServiceRef(desc, bytes_parsed, &service_ref);
            break;

        case UMR_AVT_TRANSPORT_TYPE_RECORDED:
            ret_val = IsValidFolderName(desc, bytes_parsed, NULL, NULL);
            break;

        case UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK:
            ret_val = IsValidHNInfo(desc, bytes_parsed, NULL, NULL, NULL);
            break;

        /* CQ 1469727 */
        case UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI:
        {
            ret_val = IsValidUri(desc, bytes_parsed, NULL, NULL);
        }
        break;
        case UMR_AVT_TRANSPORT_TYPE_LIVE:
            ret_val = IsValidLiveServiceRef(desc, bytes_parsed,&service_ref);
            break;
        default:
            UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "AVT_ValidateStopDescriptor", \
                             "Invalid transport type   desc_type %d!!! ..", desc_type));
            break;
    }
    return ret_val;
}

/**********************************************************************************
 *
 *  Function Name : AVT_ValidateGetMediaInfoDescriptor
 *  Description   : Validate sthe response for a GetMediaInfoCommand
 *
 *  Parameters    : desc - response descriptor
 *                  bytes_parsed - Pointer to the no, of bytes parsed in the desc
 *  Returns       : TRUE - If Descriptor is valid
 *                  FALSE - If Descriptor is not valid
 *********************************************************************************/
static BOOL AVT_ValidateGetMediaInfoDescriptor(UBYTE* desc, USHORT* bytes_parsed)
{
    USHORT desc_length = 0;
    UBYTE desc_type = 0;
    UMR_AVT_SERVICE_REF service_ref = {0};
    BOOL ret_val = FALSE;

    desc_length = RetrieveShortFromDescriptor(desc, bytes_parsed);
    desc_type =  RetrieveByteFromDescriptor(desc, bytes_parsed);
    desc_length = desc_length; /* PC-Lint */

    switch(desc_type)
    {
        /* CQ 1460564*/
        case UMR_AVT_TRANSPORT_TYPE_LIVE:
            ret_val = IsValidLiveServiceRef(desc, bytes_parsed, &service_ref);
            break;

        case UMR_AVT_TRANSPORT_TYPE_RB:
            ret_val = IsValidRBServiceRef(desc, bytes_parsed, &service_ref);
            break;

        case UMR_AVT_TRANSPORT_TYPE_RECORDED:
            ret_val = IsValidFolderName(desc, bytes_parsed, NULL, NULL);
            break;

        case UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK:
            ret_val = IsValidHNInfo(desc, bytes_parsed, NULL, NULL, NULL);
            break;

        default:
            UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "AVT_ValidateGetMediaInfoDescriptor", \
                             "Invalid transport type   desc_type %d!!! ..", desc_type));
            break;

    }
    return ret_val;
}

static STATUS AVT_Convert_API_Errcode_to_Upnp_Errcode(ULONG desc_err, ULONG *upnp_err)
{
    STATUS  retstat = OK;

    switch(desc_err)
    {
        case AVT_ERROR_NO_ERROR:
            *upnp_err = AVT_ERR_NONE;
            break;

        case AVT_ERROR_CONTENT_NOT_FOUND:
            *upnp_err = AVT_ERR_CONTENT_NOT_FOUND;
            break;

        case AVT_ERROR_TRANSPORT_LOCKED:
            *upnp_err = AVT_ERR_TRANSPORT_LOCKED;
            break;

        case AVT_ERROR_ACTION_NOT_ALLOWED:
            *upnp_err = AVT_ERR_TRANSITION_NOT_AVAILABLE;
            break;

        case AVT_ERROR_INFO_NOT_AVAILABLE:
            *upnp_err = AVT_ERR_INFO_NOT_AVAILABLE;
            break;

        case AVT_ERROR_CA_FAILURE:
            *upnp_err = AVT_ERR_CA_FAILURE;
            break;

        case AVT_ERROR_INVALID_SEEK_TARGET:
            *upnp_err = AVT_ERR_ILLEGAL_SEEK_TARGET;
            break;

        case AVT_ERROR_SYSTEM_BUSY:
            *upnp_err = AVT_ERR_SYSTEM_BUSY;
            break;

        case AVT_ERROR_SERVER_NOT_AVAILABLE:
            *upnp_err = AVT_ERR_SERVER_NOT_AVAILABLE;
            break;

        case AVT_ERROR_SERVER_NOT_REACHABLE:
            *upnp_err = AVT_ERR_SERVER_NOT_REACHABLE;
            break;

        case AVT_ERROR_CARD_NOT_CONFIGURED:
            *upnp_err = AVT_ERR_CARD_NOT_CONFIGURED;
            break;

        case AVT_ERROR_UNSPECIFIED:
            *upnp_err = AVT_ERR_ACTION_FAILED;
            break;
        default:
            UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "AVT_Convert_API_Errcode_to_Upnp_Errcode", \
                             "Invalid src_type_id   desc_err %d!!! ..", desc_err));
            retstat = NOT_OK;
            break;
    }

    return retstat;
}

/*******************************************************************************
 *
 *  Function Name : IsTransitioningStateChangeRequired
 *  Description   : Check whether state change required
 *
 *  Parameters    : desc_tag, parameter tag
 *
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/
static BOOL IsTransitioningStateChangeRequired(UBYTE desc_tag)
{
    BOOL isRequired = TRUE;

    switch(desc_tag)
    {
        case UMR_AVT_COMMAND_START_PLAY:
        case UMR_AVT_COMMAND_PLAY_SPEED:
        case UMR_AVT_COMMAND_PLAY_JUMP:
            break;

        default:
            isRequired = FALSE;
            break;
    }

    return isRequired;
}
/*******************************************************************************
 *
 *  Function Name : SendLastChangeReportOnAcceptance
 *  Description   : send the last change report document to Companion Device on
                    command acceptance response from Engine.
 *
 *  Parameters    : void
 *
 *  Returns       : SYSTEM_STATUS_NOT_OK, SYSTEM_STATUS_OK
 *
 ******************************************************************************/
static SYSTEM_STATUS SendLastChangeReportOnAcceptance(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    const char *state_var_value[NUM_STATE_VARS_CHANGE_ON_COMM_ACCEPTANCE] = {"TRANSITIONING"};
    ULONG num_vars = NUM_STATE_VARS_CHANGE_ON_COMM_ACCEPTANCE;

    /* set variable value to SSM */
    status = UMR_AVT_SetStateVariablesFromStrings(num_vars, (const char **)f_avt_on_accp_transport_state_var, (const char **)state_var_value);

    /* send last change doc */
    if(SYSTEM_STATUS_OK == status)
    {
        status = UMR_AVT_Send_LastChange_Update(num_vars, (const char **)f_avt_on_accp_transport_state_var, g_avt_service_handle);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : UMR_AVT_HandleAcceptanceCommand
 *  Description   : Confirm if the acceptance command for any requested action
 *                  is received for the expected service or event.
 *
 *  Parameters    : desc
 *
 *  Returns       : SYSTEM_STATUS_NOT_OK, SYSTEM_STATUS_OK
 *
 ******************************************************************************/
static SYSTEM_STATUS UMR_AVT_HandleAcceptanceCommand(UBYTE *desc)
{
    SYSTEM_STATUS       status = SYSTEM_STATUS_NOT_OK;
    ULONG    errCodeVal = 0xFF;
    ULONG    desc_length  = 0;
    BOOL     comm_accp_valid = FALSE;
    USHORT   bytes_parsed = 0;
    UBYTE    desc_tag = 0;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_AVT_HandleAcceptanceCommand", \
                                "Application calls: Entry !! "));

    /*Skip acceptance byte*/
    bytes_parsed++;

    desc_length = RetrieveShortFromDescriptor(desc, &bytes_parsed);
    errCodeVal = RetrieveLongFromDescriptor(desc, &bytes_parsed);
    desc_tag = RetrieveByteFromDescriptor(desc, &bytes_parsed);
    desc_length = desc_length; /* PC-Lint */

    /* CQ 1279319 */
    comm_accp_valid = ValidateAcceptanceCommand(desc_tag, desc, &bytes_parsed);

    if(comm_accp_valid)
    {
        /*Stop command acceptance timer and start response command timer*/
        if(f_umr_comm_accp_alarm_handle != SYSTEMALARM_HANDLE_ILLEGAL)
        {
            (void)SYSTEMALARM_Cancel(f_umr_comm_accp_alarm_handle);
            f_umr_comm_accp_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
        }

        /* Do not set response timer if the command is not accepted without error. */
        if(AVT_ERR_NONE == errCodeVal)
        {
            /* Set the response command timer */
            status = SetCommandResponseTimer();

            /* CQ 1479510 - Set request state to accepted if acceptance was valid  */
            SetPendingReqState(UMR_AVT_REQ_STATE_AWAITING_RESP);
        }
        else
        {
            /* Timer is cancelled and response not expected. So reset it here. */
            f_avt_pending_set_action_response = FALSE;
        }

        /* CQ 1279319 For GetMediaInfo command we ignore the acceptance command as it is
           not necessary and just process the response command
           Send Response to SSM here only if APP reports failure */
        if ((UMR_AVT_COMMAND_GET_MEDIA_INFO != desc_tag) ||
             (AVT_ERR_NONE != errCodeVal))
        {
            if (NULL != f_pending_req)
            {
                status = SendResponseOnCommandAcceptance(errCodeVal);
            }
            else
            {
                UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_AVT_HandleAcceptanceCommand", \
                                                 "SUSPICIOUS:  f_pending_req is NULL ! "));
            }
        }

        /* CQ:01475908, if command acceptance is success, send last change
        report doc with TransportState change to TRANSITIONING state */
        if((AVT_ERR_NONE == errCodeVal) && IsTransitioningStateChangeRequired(desc_tag))
        {
            SendLastChangeReportOnAcceptance();
        }

        if(AVT_ERR_NONE != errCodeVal)
        {
            ClearPendingRequest();
        }

        /* Process pending actions for this case since response is not expected when there is an error. */
        if((AVT_ERR_NONE != errCodeVal) && (FALSE == f_avt_pending_set_action_response))
        {
            (void)UMR_AVT_ProcessPendingAction();
        }
    }
    else
    {
          /* Keep waiting for another command acceptance descriptor. */
        UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_AVT_HandleAcceptanceCommand", \
                         " comm_accp_valid is not valid! %d errCodeVal %d", comm_accp_valid, errCodeVal));
    }

    return status;
}


static BOOL PlayStarted_IsValidResponse(UBYTE action_resp)
{
    BOOL is_valid = TRUE;

    if(UMR_AVT_TRANSPORT_TYPE_LIVE == f_system_state.transport_type)
    {
        switch(action_resp)
        {
            case UMR_AVT_RESP_PLAY_STARTED:
            case UMR_AVT_RESP_USER_PIN_STATUS:/* CQ:01475908 */
            case UMR_AVT_RESP_SIGNAL_STATE:
            case UMR_AVT_RESP_SYSTEM_ERROR:
                break;

            default:
                is_valid = FALSE;
                break;
        }
    }
    else if((UMR_AVT_TRANSPORT_TYPE_RECORDED == f_system_state.transport_type) ||
            (UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK== f_system_state.transport_type))
    {
        switch(action_resp)
        {
            case UMR_AVT_RESP_PLAY_STARTED:
            case UMR_AVT_RESP_USER_PIN_STATUS:/* CQ:01475908 */
            case UMR_AVT_RESP_AVT_CONTENT_EXPIRED:
            case UMR_AVT_RESP_SYSTEM_ERROR:
                break;

            default:
                is_valid = FALSE;
                break;
        }
    }
    else if(UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI == f_system_state.transport_type)/* CQ 1469727 */
    {
        switch(action_resp)
        {
            case UMR_AVT_RESP_PLAY_STARTED:
            case UMR_AVT_RESP_SYSTEM_ERROR:
                break;

            default:
                is_valid = FALSE;
                break;
        }
    }
    else
    {
        is_valid = FALSE;
    }

    return is_valid;
}

static BOOL PlaySpeed_IsValidResponse(UBYTE action_resp)
{
    BOOL is_valid = TRUE;

    if((UMR_AVT_TRANSPORT_TYPE_RECORDED == f_system_state.transport_type) ||
       (UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK== f_system_state.transport_type) ||
       (UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI == f_system_state.transport_type))
    {
        switch(action_resp)
        {
            case UMR_AVT_RESP_PLAY_SPEED:
            case UMR_AVT_RESP_END_OF_FILE_REACHED:
            case UMR_AVT_RESP_BEGINNING_OF_FILE_REACHED:
            case UMR_AVT_RESP_SYSTEM_ERROR:
                break;

            default:
                is_valid = FALSE;
                break;
        }
    }
    else if(UMR_AVT_TRANSPORT_TYPE_RB == f_system_state.transport_type)
    {
        switch(action_resp)
        {
            case UMR_AVT_RESP_PLAY_SPEED:
            case UMR_AVT_RESP_SIGNAL_STATE:
            case UMR_AVT_RESP_END_OF_FILE_REACHED:
            case UMR_AVT_RESP_BEGINNING_OF_FILE_REACHED:
            case UMR_AVT_RESP_SYSTEM_ERROR:
                break;

            default:
                is_valid = FALSE;
                break;
        }
    }
    else
    {
        is_valid = FALSE;
    }

    return is_valid;
}

static BOOL PlaySeek_IsValidResponse(UBYTE action_resp)
{
    BOOL is_valid = TRUE;

    if ((UMR_AVT_TRANSPORT_TYPE_RECORDED == f_system_state.transport_type) ||
        (UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK== f_system_state.transport_type) ||
        (UMR_AVT_IsOTTService(&f_system_state) == TRUE))
    {
        switch(action_resp)
        {
            case UMR_AVT_RESP_POSITION_CHANGED:
            case UMR_AVT_RESP_END_OF_FILE_REACHED:
            case UMR_AVT_RESP_BEGINNING_OF_FILE_REACHED:
            case UMR_AVT_RESP_SYSTEM_ERROR:
                break;

            default:
                is_valid = FALSE;
                break;
        }
    }
    else
    {
        is_valid = FALSE;
    }

    return is_valid;
}

static BOOL PlayStop_IsValidResponse(UBYTE action_resp)
{
    BOOL is_valid = TRUE;

    if((UMR_AVT_TRANSPORT_TYPE_RECORDED == f_system_state.transport_type) ||
       (UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK== f_system_state.transport_type) ||
       (UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI == f_system_state.transport_type))
    {
        switch(action_resp)
        {
            case UMR_AVT_RESP_PLAY_STOPPED:
            case UMR_AVT_RESP_SYSTEM_ERROR:
                break;

            default:
                is_valid = FALSE;
                break;
        }
    }
    else if((UMR_AVT_TRANSPORT_TYPE_RB == f_system_state.transport_type) ||
            (UMR_AVT_IsOTTService(&f_system_state) == TRUE))
    {
        switch(action_resp)
        {
            case UMR_AVT_RESP_PLAY_STOPPED:
            case UMR_AVT_RESP_SIGNAL_STATE:
            case UMR_AVT_RESP_SYSTEM_ERROR:
                break;

            default:
                is_valid = FALSE;
                break;
        }
    }
    else
    {
        is_valid = FALSE;
    }

    return is_valid;
}

static BOOL PlayPause_IsValidResponse(UBYTE action_resp)
{
    BOOL is_valid = TRUE;

    if((UMR_AVT_TRANSPORT_TYPE_RECORDED == f_system_state.transport_type) ||
       (UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK== f_system_state.transport_type) ||
       (UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI == f_system_state.transport_type))
    {
        switch(action_resp)
        {
            case UMR_AVT_RESP_PLAY_SPEED:
            case UMR_AVT_RESP_SYSTEM_ERROR:
                break;

            default:
                is_valid = FALSE;
                break;
        }
    }
    else if(UMR_AVT_TRANSPORT_TYPE_RB == f_system_state.transport_type)
    {
        switch(action_resp)
        {
            case UMR_AVT_RESP_PLAY_SPEED:
            case UMR_AVT_RESP_SIGNAL_STATE:
            case UMR_AVT_RESP_SYSTEM_ERROR:
                break;

            default:
                is_valid = FALSE;
                break;
        }
    }
    else
    {
        is_valid = FALSE;
    }

    return is_valid;
}

/**********************************************************************************
 *
 *  Function Name : RetrieveCurrPosition
 *  Description   : Handler to retreive the current position property from the
 *                  GetMediaInfo response descriptor
 *  Parameters    :  desc [IN] - Response Descriptor
 *                   bytes_parsed [IN/OUT] - No. of bytes already parsed in the desc
 *                                           Update with no. of bytes processed
 *                   property_len [IN ]- Length of the property to be retreived
 *                   media_info_props[OUT] - structure where the position is updated
 *
 *  Returns       : None
 *********************************************************************************/
static void RetrieveCurrPosition(UBYTE* desc, USHORT* bytes_parsed,USHORT property_len,
                                 UMR_AVT_MEDIA_INFO_PROPS *media_info_props)
{
    /* Position should be only 4 bytes as defined in Interface doc */
    if(property_len == UMR_AVT_CUR_POSITION_LEN)
    {
        media_info_props->current_track_position = RetrieveLongFromDescriptor(desc, bytes_parsed);

        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "RetrieveCurrPosition",
            "media_info_props->current_track_position =  %u",
            media_info_props->current_track_position));
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "RetrieveCurrPosition",
            "Invalid property length received for position %u",property_len ));

    }
}

/**********************************************************************************
 *
 *  Function Name : RetrieveCurrDuration
 *  Description   : Handler to retreive the current duration property from the
 *                  GetMediaInfo response descriptor
 *  Parameters    :  desc [IN] - Response Descriptor
 *                   bytes_parsed [IN/OUT] - No. of bytes already parsed in the desc
 *                                           Update with no. of bytes processed
 *                   property_len [IN ]- Length of the property to be retreived
 *                   media_info_props[OUT] - structure where the duration is updated
 *
 *  Returns       : None
 *********************************************************************************/
static void RetrieveCurrDuration(UBYTE* desc, USHORT* bytes_parsed,USHORT property_len,
                                 UMR_AVT_MEDIA_INFO_PROPS *media_info_props)
{
    /* current_track_duration should be only 4 bytes as defined in Interface doc */
    if(property_len == UMR_AVT_CUR_TRACK_DURATION_LEN)
    {
        media_info_props->current_track_duration = RetrieveLongFromDescriptor(desc, bytes_parsed);

        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "RetrieveShortFromDescriptor",
            "media_info_props->current_track_duration = %u",
            media_info_props->current_track_duration ));

    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "RetrieveCurrPosition",
            "Invalid property length received for current_track_duration %u",property_len ));
    }
}

/**********************************************************************************
 *
 *  Function Name : RetrieveEventName
 *  Description   : Handler to retreive the event name property from the
 *                  GetMediaInfo response descriptor
 *  Parameters    :  desc [IN] - Response Descriptor
 *                   bytes_parsed [IN/OUT] - No. of bytes already parsed in the desc
 *                                           Update with no. of bytes processed
 *                   property_len [IN ]- Length of the property to be retreived
 *                   media_info_props[OUT] - structure where the event name is updated
 *
 *  Returns       : None
 *********************************************************************************/
static void RetrieveEventName(UBYTE* desc, USHORT* bytes_parsed,USHORT property_len,
                                 UMR_AVT_MEDIA_INFO_PROPS *media_info_props)
{
    media_info_props->event_name = (UBYTE *)UMR_MEM_POOL_AllocateMemory((property_len * UMR_AVT_TEXT_LENGTH_MULTIPLIER) + 1);

    if (NULL != media_info_props->event_name)
    {
        memset(media_info_props->event_name, 0 ,(property_len * UMR_AVT_TEXT_LENGTH_MULTIPLIER) + 1);

        if (UMR_ConvertEncTypeDVBToUTF8((UBYTE*)media_info_props->event_name,
                &(desc[*bytes_parsed]), property_len, property_len * UMR_AVT_TEXT_LENGTH_MULTIPLIER) != OK)
        {
                UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                     "RetrieveChannelName",
                     "UMR_ConvertEncTypeDVBToUTF8 Failed"));
        }

        (*bytes_parsed)+=property_len;

        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "RetrieveEventName",
                 "media_info_props->event_name =  %s",
                 media_info_props->event_name));
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                 "RetrieveEventName",
                 "Failed to allocate memory"));
    }

}

/**********************************************************************************
 *
 *  Function Name : RetrieveChannelName
 *  Description   : Handler to retreive the channel name property from the
 *                  GetMediaInfo response descriptor
 *  Parameters    :  desc [IN] - Response Descriptor
 *                   bytes_parsed [IN/OUT] - No. of bytes already parsed in the desc
 *                                           Update with no. of bytes processed
 *                   property_len [IN ]- Length of the property to be retreived
 *                   media_info_props[OUT] - structure where the channel name is updated
 *
 *  Returns       : None
 *********************************************************************************/
static void RetrieveChannelName(UBYTE* desc, USHORT* bytes_parsed,USHORT property_len,
                                 UMR_AVT_MEDIA_INFO_PROPS *media_info_props)
{
    media_info_props->channel_name = (UBYTE *)UMR_MEM_POOL_AllocateMemory((property_len * UMR_AVT_TEXT_LENGTH_MULTIPLIER) + 1);

    if (NULL != media_info_props->channel_name)
    {
        memset(media_info_props->channel_name, 0, (property_len * UMR_AVT_TEXT_LENGTH_MULTIPLIER) + 1);

         if (UMR_ConvertEncTypeDVBToUTF8((UBYTE*)media_info_props->channel_name,
                &(desc[*bytes_parsed]),property_len, property_len * UMR_AVT_TEXT_LENGTH_MULTIPLIER) != OK)
         {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "RetrieveChannelName",
                 "UMR_ConvertEncTypeDVBToUTF8 Failed"));
         }
        (*bytes_parsed)+=property_len;

        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "RetrieveChannelName",
                 "media_info_props->channel_name =  %s",
                 media_info_props->channel_name));
    }
    else
    {
         UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                 "RetrieveChannelName",
                 "Failed to allocate memory"));
    }
}

/**********************************************************************************
 *
 *  Function Name : RetrieveEventDescription
 *  Description   : Handler to retreive the event description property from the
 *                  GetMediaInfo response descriptor
 *  Parameters    :  desc [IN] - Response Descriptor
 *                   bytes_parsed [IN/OUT] - No. of bytes already parsed in the desc
 *                                           Update with no. of bytes processed
 *                   property_len [IN ]- Length of the property to be retreived
 *                   media_info_props[OUT] - structure where the event description is updated
 *
 *  Returns       : None
 *********************************************************************************/

static void RetrieveEventDescription(UBYTE* desc, USHORT* bytes_parsed,USHORT property_len,
                                 UMR_AVT_MEDIA_INFO_PROPS *media_info_props)
{
    media_info_props->event_desc = (UBYTE *)UMR_MEM_POOL_AllocateMemory((property_len * UMR_AVT_TEXT_LENGTH_MULTIPLIER) + 1);

    if (NULL != media_info_props->event_desc)
    {
        memset(media_info_props->event_desc, 0,(property_len * UMR_AVT_TEXT_LENGTH_MULTIPLIER) + 1);

        if (UMR_ConvertEncTypeDVBToUTF8((UBYTE*)media_info_props->event_desc,
                &(desc[*bytes_parsed]),property_len, property_len * UMR_AVT_TEXT_LENGTH_MULTIPLIER) != OK)
        {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "RetrieveEventDescription",
                    "UMR_ConvertEncTypeDVBToUTF8 Failed"));
        }

        (*bytes_parsed)+=property_len;

        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "RetrieveEventDescription",
                 "media_info_props->event_desc =  %s",
                 media_info_props->event_desc));
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                 "RetrieveEventDescription",
                 "Failed to allocate memory"));
    }
}

/**********************************************************************************
 *
 *  Function Name : RetrieveServiceGenre
 *  Description   : Handler to retreive the Service Genre property from the
 *                  GetMediaInfo response descriptor
 *  Parameters    :  desc [IN] - Response Descriptor
 *                   bytes_parsed [IN/OUT] - No. of bytes already parsed in the desc
 *                                           Update with no. of bytes processed
 *                   property_len [IN ]- Length of the property to be retreived
 *                   media_info_props[OUT] - structure where the Service Genre is updated
 *
 *  Returns       : None
 *********************************************************************************/
static void RetrieveServiceGenre(UBYTE* desc, USHORT* bytes_parsed,USHORT property_len,
                                 UMR_AVT_MEDIA_INFO_PROPS *media_info_props)
{
    UBYTE actual_num_genre = 0;

    if(property_len == UMR_AVT_SERVICE_GENRE_LEN)
    {
        actual_num_genre = media_info_props->service_genre_info.actual_num_genre;
        if(actual_num_genre < BYTES_SERVICE_GENRE_LEN)
        {
            media_info_props->service_genre_info.service_genre[actual_num_genre]
                    = RetrieveLongFromDescriptor(desc, bytes_parsed);

            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                     "RetrieveServiceGenre",
                     "service_genre = %u",
                     media_info_props->service_genre_info.service_genre[actual_num_genre]));

            media_info_props->service_genre_info.actual_num_genre++;
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "RetrieveServiceGenre",
            "Invalid property length received for service_genre %u",property_len ));
    }
}

/**********************************************************************************
 *
 *  Function Name : RetrieveEventID
 *  Description   : Handler to retreive the Current event id from the
 *                  GetMediaInfo response descriptor
 *  Parameters    :  desc [IN] - Response Descriptor
 *                   bytes_parsed [IN/OUT] - No. of bytes already parsed in the desc
 *                                           Update with no. of bytes processed
 *                   property_len [IN ]- Length of the property to be retreived
 *                   media_info_props[OUT] - structure where the Service type is updated
 *
 *  Returns       : None
 *********************************************************************************/
static void RetrieveEventID(UBYTE* desc, USHORT* bytes_parsed,USHORT property_len,
                                 UMR_AVT_MEDIA_INFO_PROPS *media_info_props)
{
    /* Event Id is expected to be of 2 Bytes size */
    if(property_len == UMR_AVT_EVENT_ID_LEN)
    {
        media_info_props->event_id = RetrieveShortFromDescriptor(desc,bytes_parsed);

        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "RetrieveEventID",
            "media_info_props->event_id = %hu",
            media_info_props->event_id));
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
              "RetrieveEventID",
              "Invalid property length %hu received for event id",
              property_len ));
    }
}

/**********************************************************************************
 *
 *  Function Name : RetrievePDLAssetID
 *  Description   : Handler to retreive the PDL asset ID from the
 *                  GetMediaInfo response descriptor
 *  Parameters    :  desc [IN] - Response Descriptor
 *                   bytes_parsed [IN/OUT] - No. of bytes already parsed in the desc
 *                                           Update with no. of bytes processed
 *                   property_len [IN ]- Length of the property to be retreived
 *                   media_info_props[OUT] - structure where the Service type is updated
 *
 *  Returns       : None
 *********************************************************************************/
static void RetrievePDLAssetID(UBYTE* desc, USHORT* bytes_parsed,USHORT property_len,
                                 UMR_AVT_MEDIA_INFO_PROPS *media_info_props)
{

    /* asset Id is expected to be of 4 Bytes size */
    if(property_len == UMR_AVT_PDL_ASSET_ID_LEN)
    {
        media_info_props->pdl_asset_id = RetrieveLongFromDescriptor(desc,bytes_parsed);

        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "RetrievePDLAssetID",
            "media_info_props->pdl_asset_id = %hu",
            media_info_props->pdl_asset_id));
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
              "RetrievePDLAssetID",
              "Invalid property length %d received for asset id",
              property_len ));
    }
}

/**********************************************************************************
 *
 *  Function Name : RetrievePDLCatalogID
 *  Description   : Handler to retreive the PDL catalog ID from the
 *                  GetMediaInfo response descriptor
 *  Parameters    :  desc [IN] - Response Descriptor
 *                   bytes_parsed [IN/OUT] - No. of bytes already parsed in the desc
 *                                           Update with no. of bytes processed
 *                   property_len [IN ]- Length of the property to be retreived
 *                   media_info_props[OUT] - structure where the Service type is updated
 *
 *  Returns       : None
 *********************************************************************************/
static void RetrievePDLCatalogID(UBYTE* desc, USHORT* bytes_parsed,USHORT property_len,
                                 UMR_AVT_MEDIA_INFO_PROPS *media_info_props)
{
    /* Catalog Id is expected to be of 2 Bytes size */
    if(property_len == UMR_AVT_PDL_CATALOG_ID_LEN)
    {
        media_info_props->pdl_catalog_id= RetrieveShortFromDescriptor(desc,bytes_parsed);

        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "RetrievePDLCatalogID",
            "media_info_props->pdl_catalog_id = %d",
            media_info_props->pdl_catalog_id));
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
              "RetrievePDLCatalogID",
              "Invalid property length %d received for catalog id",
              property_len ));
    }
}

/**********************************************************************************
 *
 *  Function Name : RetrievePDLGroupID
 *  Description   : Handler to retreive the PDL group ID from the
 *                  GetMediaInfo response descriptor
 *  Parameters    :  desc [IN] - Response Descriptor
 *                   bytes_parsed [IN/OUT] - No. of bytes already parsed in the desc
 *                                           Update with no. of bytes processed
 *                   property_len [IN ]- Length of the property to be retreived
 *                   media_info_props[OUT] - structure where the Service type is updated
 *
 *  Returns       : None
 *********************************************************************************/
static void RetrievePDLGroupID(UBYTE* desc, USHORT* bytes_parsed,USHORT property_len,
                                 UMR_AVT_MEDIA_INFO_PROPS *media_info_props)
{
    /* Group Id is expected to be of 4 Bytes size */
    if(property_len == UMR_AVT_PDL_GROUP_ID_LEN)
    {
        media_info_props->pdl_group_id= RetrieveLongFromDescriptor(desc,bytes_parsed);

        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "RetrievePDLGroupID",
            "media_info_props->pdl_group_id = %hu",
            media_info_props->pdl_group_id));
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
              "RetrievePDLGroupID",
              "Invalid property length %d received for group id",
              property_len ));
    }
}


/**********************************************************************************
 *
 *  Function Name : RetrieveEventXFlags
 *  Description   : Handler to retreive the event flags from the
 *                  GetMediaInfo response descriptor
 *  Parameters    :  desc [IN] - Response Descriptor
 *                   bytes_parsed [IN/OUT] - No. of bytes already parsed in the desc
 *                                           Update with no. of bytes processed
 *                   property_len [IN ]- Length of the property to be retreived
 *                   media_info_props[OUT] - structure where the Service type is updated
 *
 *  Returns       : None
 *********************************************************************************/
static void RetrieveEventXFlags(UBYTE* desc, USHORT* bytes_parsed,USHORT property_len,
                                 UMR_AVT_MEDIA_INFO_PROPS *media_info_props)
{
    /* x_flags is expected to be of 1 Byte size */
    if(property_len == UMR_AVT_EVENT_X_FLAGS_LEN)
    {
        media_info_props->event_flags = RetrieveByteFromDescriptor(desc,bytes_parsed);

        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "RetrieveEventXFlags",
            "media_info_props->event_flags = %#X",
            media_info_props->event_flags));
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
              "RetrieveEventXFlags",
              "Invalid property length %d received for x_flags",
              property_len ));
    }
}

/**********************************************************************************
 *
 *  Function Name : RetrieveServiceType
 *  Description   : Handler to retreive the Service Genre type from the
 *                  GetMediaInfo response descriptor
 *  Parameters    :  desc [IN] - Response Descriptor
 *                   bytes_parsed [IN/OUT] - No. of bytes already parsed in the desc
 *                                           Update with no. of bytes processed
 *                   property_len [IN ]- Length of the property to be retreived
 *                   media_info_props[OUT] - structure where the Service type is updated
 *
 *  Returns       : None
 *********************************************************************************/
static void RetrieveServiceType(UBYTE* desc, USHORT* bytes_parsed,USHORT property_len,
                                 UMR_AVT_MEDIA_INFO_PROPS *media_info_props)
{
    /* Service type is expected to be of 1 Bytes size */
    if(property_len == UMR_AVT_SERVICE_TYPE_LEN)
    {
        media_info_props->service_type = RetrieveByteFromDescriptor(desc, bytes_parsed);

        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "RetrieveServiceType",
            "media_info_props->service_type = %u",
            media_info_props->service_type));
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
              "RetrieveServiceType",
              "Invalid property length received for current_track_duration %u",
              property_len ));
    }
}
/*******************************************************************************
 *
 *  Function Name : RetrieveMediaInfoProperties
 *  Description   : Extracts position and duration information from the
 *                  GetMediaInfo response descriptor.
 *
 *  Parameters    : desc - Response descriptor
 *                  bytes_parsed - No. of bytes already parsed
 *                  is_pdl - if the information pertains to PDL asset or not
 *
 *
 *  Returns       : None
 *
 ******************************************************************************/
static void RetrieveMediaInfoProperties(UBYTE* desc, USHORT* bytes_parsed,
                                    UMR_AVT_MEDIA_INFO_PROPS *media_info_props,
                                    BOOL *is_pdl)
{
    UBYTE property_type = 0;
    USHORT property_len = 0;
    UBYTE num_of_props = 0;
    UMR_AVT_MEDIA_INFO_PROP_CB_MAP *cb_map = f_umr_avt_media_info_prop_map;

    num_of_props = RetrieveByteFromDescriptor(desc, bytes_parsed);

    UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RetrieveMediaInfoProperties", \
                     " Num of props received = %u", num_of_props));

    while(num_of_props > 0)
    {
        property_type = RetrieveByteFromDescriptor(desc, bytes_parsed);
        property_len = RetrieveShortFromDescriptor(desc, bytes_parsed);

        /* CQ 1460564*/
        cb_map = f_umr_avt_media_info_prop_map;

        while(cb_map->property_cb != NULL)
        {
            if(property_type == cb_map->property_type)
            {
                cb_map->property_cb(desc, bytes_parsed,
                                    property_len, media_info_props);

                if (property_type == UMR_AVT_PROP_CURR_PDL_ASSET_ID)
                {
                    *is_pdl = TRUE;
                }
                break;
            }
            cb_map++;
        }

        if(cb_map->property_cb == NULL)
        {
            /* Skip the unidentified property types */
            (*bytes_parsed)+=property_len;
        }
        num_of_props--;
    }
}

/*******************************************************************************
 *
 *  Function Name : ReleaseMediaInfoPropertyMemory
 *  Description   : releases memory allocated for media info properties
 *
 *  Parameters    : UMR_AVT_MEDIA_INFO_PROPS *media_info_props
 *
 *
 *  Returns       : None
 *
 ******************************************************************************/
static void ReleaseMediaInfoPropertyMemory(UMR_AVT_MEDIA_INFO_PROPS *media_info_props)
{
    if (media_info_props->event_name != NULL)
    {
        UMR_MEM_POOL_FreeMemory((void*)media_info_props->event_name);
    }

    if (media_info_props->channel_name!= NULL)
    {
        UMR_MEM_POOL_FreeMemory((void*)media_info_props->channel_name);
    }

    if (media_info_props->event_desc!= NULL)
    {
        UMR_MEM_POOL_FreeMemory((void*)media_info_props->event_desc);
    }
}
/*******************************************************************************
 *
 *  Function Name : ValidateAcceptanceCommand
 *  Description   : Validates the acceptance command from Application with the current
 *                  AVT state
 *
 *  Parameters    : [IN]desc_tag - AVT command descriptor
 *                  [IN]desc - Pointer to the remaining command descriptor
 *                  [IN]bytes_parsed - Pointer to the no. of bytes parsed in the descriptor which will
 *                                     updated in this function
 *
 *  Changes       : None
 *  Returns       : TRUE - If the descriptor is valid for the current state
 *                  FALSE - If the descriptor is not valid for the current state
 *
 ******************************************************************************/
static BOOL ValidateAcceptanceCommand(UBYTE desc_tag, UBYTE *desc,
                                      USHORT *bytes_parsed)
{
    BOOL comm_accp_valid = FALSE;

    switch(desc_tag)
    {
        case UMR_AVT_COMMAND_START_PLAY:
            comm_accp_valid = AVT_Validate_PlayStartDescriptor(desc, bytes_parsed);
            break;

        case UMR_AVT_COMMAND_PLAY_SPEED:
            comm_accp_valid = AVT_Validate_PlaySpeedDescriptor(desc, bytes_parsed);
            break;

        case UMR_AVT_COMMAND_PLAY_JUMP:
            comm_accp_valid = AVT_ValidatePlayJumpDescriptor(desc, bytes_parsed);
            break;

        case UMR_AVT_COMMAND_STOP:
            comm_accp_valid = AVT_ValidateStopDescriptor(desc, bytes_parsed);
            break;

        case UMR_AVT_COMMAND_GET_MEDIA_INFO:
            comm_accp_valid = AVT_ValidateGetMediaInfoDescriptor(desc, bytes_parsed);
            break;

        default:
            UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ValidateAcceptanceCommand", \
                             "Invalid src_type_id   desc_tag %d!!! ..", desc_tag));
            break;
    }

    /* CQ 1479510 - Check for the request state i.e awaiting acceptance before treating it
      as a valid acceptance */
    if(!((comm_accp_valid == TRUE) &&
         (f_pending_req->req_state == UMR_AVT_REQ_STATE_AWAITING_ACCP)))
    {
        comm_accp_valid = FALSE;
    }

    return comm_accp_valid;
}

/*******************************************************************************
 *
 *  Function Name : SetCommandResponseTimer
 *  Description   : Sets the timer for Response command receival
 *
 *  Parameters    : None
 *  Changes       : f_umr_resp_alarm_handle
 *  Returns       : SYSTEM_STATUS_OK - If successfully set the timer
 *                  SYSTEM_STATUS_NOT_OK - If failed to set the timer
 *
 ******************************************************************************/
static SYSTEM_STATUS SetCommandResponseTimer()
{
    SYSTEMALARM_ALARM_INFO actionAlarm;
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    /* Set up alarm to monitor if action response is timeout*/
    actionAlarm.is_absolute = false;
    actionAlarm.alarm_data.rel_info.callback = UMR_AVT_HandleTimerExpired;
    actionAlarm.alarm_data.rel_info.is_repeating = false;
    actionAlarm.alarm_data.rel_info.timeout = UMR_AVT_ACTION_RESP_DELAY;
    /*Pass service handle as user data*/
    actionAlarm.alarm_data.rel_info.user_data = g_avt_service_handle;

    if (SYSTEMALARM_Set(&actionAlarm, &f_umr_resp_alarm_handle) != SYSTEMALARM_STATUS_OK)
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "SetCommandResponseTimer", \
                    "Failed to set timeout for action response event"));
        f_umr_resp_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
        status = SYSTEM_STATUS_NOT_OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ClearCommandResponseTimer
 *  Description   : Clears the timer that was set for Response command receival
 *
 *  Parameters    : None
 *  Changes       : f_umr_resp_alarm_handle
 *  Returns       : None
 *
 ******************************************************************************/
static void ClearCommandResponseTimer()
{
    /*Stop response command timer, since we received the response for proper serv/ prog id. */
    if(f_umr_resp_alarm_handle != SYSTEMALARM_HANDLE_ILLEGAL)
    {
        (void)SYSTEMALARM_Cancel(f_umr_resp_alarm_handle);
        f_umr_resp_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
    }
}
/*******************************************************************************
 *
 *  Function Name : SendResponseOnCommandAcceptance
 *  Description   : Sends the response to SSM on command acceptance from APP
 *
 *  Parameters    : [IN]errCodeVal - Error code returned by APP for any command
 *
 *  Returns       : SYSTEM_STATUS_OK - If successfully sent the response
 *                  SYSTEM_STATUS_NOT_OK - If failed to send the response
 *
 ******************************************************************************/
static SYSTEM_STATUS SendResponseOnCommandAcceptance(ULONG errCodeVal)
{
    SYSTEMUTIL_XML_Element_t new_element  = NULL;
    ULONG    upnp_err_code = (ULONG)AVT_ERROR_UNSPECIFIED;
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    if((SYSTEM_STATUS_OK != AVT_Create_ResponseXMLDoc(f_pending_req->action_result,
                                                      &new_element, NULL)))
    {
        UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "SendResponseOnCommandAcceptance", \
                                         " XML Doc creation failed "));
    }
    else
    {
        /* Determine Ssm error code after conversion. */
        (void)AVT_Convert_API_Errcode_to_Upnp_Errcode(errCodeVal, &upnp_err_code);

        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "SendResponseOnCommandAcceptance", \
                   "UMR_AVT_SetRepsonseToSsm errCodeVal 0x%X upnp_err_code = %u", errCodeVal,upnp_err_code));

        /*Notify ssm*/
        status = UMR_AVT_SetResponseToSsm(f_pending_req->action_request,
                                          f_pending_req->action_result,
                                          f_pending_req->cookie,
                                          (const char *)f_pending_req->action_name,
                                          upnp_err_code);
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ClearPendingRequest
 *  Description   : clears the f_pending_req structure by releasing the buffer allocated
 *                  for it
 *  Parameters    : None
 *
 *  Changes : f_pending_req
 *
 *  Returns       : None
 *
 ******************************************************************************/
static void ClearPendingRequest()
{

    /* CQ 1469727 */
    UMR_AVT_ClearCurrentTrackMetadata();

    if(NULL != f_pending_req)
    {
        (void)UMR_MEM_POOL_FreeMemory((void *)f_pending_req);
        f_pending_req = NULL;
    }
}

/*******************************************************************************
 *
 *  Function Name : SetPendingReqState
 *  Description   : Set the state of pending request to the requested state
 *  Parameters    : None
 *
 *  Changes : f_pending_req
 *
 *  Returns       : None
 *
 ******************************************************************************/

static void SetPendingReqState(UMR_AVT_PENDING_REQ_STATE req_state)
{
    if(NULL != f_pending_req)
    {
        f_pending_req->req_state = req_state;
    }
}

/*******************************************************************************
 *
 *  Function Name : ConvertMilliSecsToHrMinSecs
 *  Description   : Conversts milliseconds to hours, mins and remaining seconds
 *
 *  Parameters    : [IN]millisecs - milliseconds to be converted
 *                  [OUT]hrs - No of hours(00-23)
 *                  [OUT]mins - No of minutes(00-59)
 *                  [OUT]secs - No of residual seconds (00-59)
 *
 *  Returns       : None
 *
 ******************************************************************************/
static void ConvertMilliSecsToHrMinSecs(const ULONG millisecs, UBYTE *hrs, UBYTE *mins,
                                        UBYTE *secs)
{
    ULONG seconds = millisecs;

    seconds /= 1000;
    *secs = (UBYTE) (seconds % 60);
    *mins = (UBYTE) ((seconds %3600) / 60);
    *hrs = (UBYTE) (seconds / 3600);
}

/**********************************************************************************
 *
 *  Function Name : IsValidLiveServiceRef
 *  Description   : Checks whether the service reference passed in the desciptor is
 *                  same as the one stored in the pending request structure
 *  Parameters    :  desc [IN] - Response Descriptor
 *                   bytes_parsed [IN/OUT] - No. of bytes already parsed in the desc
 *                                           Update with no. of bytes processed
 *                   service_ref[OUT] - Service referenece passed in descriptor is updated in this
 *
 *  Returns       : TRUE  - If the service ref matches
 *                  FALSE - If the service ref doesn't match
 *********************************************************************************/
static BOOL IsValidLiveServiceRef(UBYTE* desc, USHORT* bytes_parsed ,
                                  UMR_AVT_SERVICE_REF *service_ref)
{
    BOOL is_valid = FALSE;

    AVT_GetServiceRefFromDescriptor(desc, bytes_parsed, service_ref);

    /* If f_pending_req isn't Null, and comparison fails, then response is not for the expecetd triplet. */
    if((NULL != f_pending_req) &&
       (TRUE == CompareServiceReference(&(f_pending_req->state_requested.transport.live.service),
                                        service_ref)))
    {
        is_valid = TRUE;
    }

    return is_valid;
}

/**********************************************************************************
 *
 *  Function Name : IsValidRBServiceRef
 *  Description   : Checks whether the service reference passed in the desciptor is
 *                  same as the one stored in the pending request structure
 *  Parameters    :  desc [IN] - Response Descriptor
 *                   bytes_parsed [IN/OUT] - No. of bytes already parsed in the desc
 *                                           Update with no. of bytes processed
 *                   service_ref[OUT] - Service referenece passed in descriptor is updated in this
 *
 *  Returns       : TRUE  - If the service ref matches
 *                  FALSE - If the service ref doesn't match
 *********************************************************************************/

static BOOL IsValidRBServiceRef(UBYTE* desc, USHORT* bytes_parsed ,
                                  UMR_AVT_SERVICE_REF *service_ref)
{
    BOOL is_valid = FALSE;

    AVT_GetServiceRefFromDescriptor(desc, bytes_parsed, service_ref);

    /* If f_pending_req isn't Null, and comparison fails, then response is not for the expecetd triplet. */
    if((NULL != f_pending_req) &&
       (TRUE == CompareServiceReference(&(f_pending_req->state_requested.transport.reviewbuf.service),
                                        service_ref)))
    {
        is_valid = TRUE;
    }

    return is_valid;
}

/**********************************************************************************
 *
 *  Function Name : IsValidFolderName
 *  Description   : Checks whether the folder name passed in the desciptor is
 *                  same as the one stored in the pending request structure
 *  Parameters    :  desc [IN] - Response Descriptor
 *                   bytes_parsed [IN/OUT] - No. of bytes already parsed in the desc
 *                                           Update with no. of bytes processed
 *                   folder_name_indx[OUT] - index within the desc where the folder name starts is updated
 *                   folder_name_len[OUT] - Length of the folder name is updated
 *  Returns       : TRUE  - If the service ref matches
 *                  FALSE - If the service ref doesn't match
 *********************************************************************************/
static BOOL IsValidFolderName(UBYTE* desc, USHORT* bytes_parsed,
                              USHORT *folder_name_indx, UBYTE *folder_name_len)
{
    BOOL is_valid = FALSE;
    UBYTE len = 0;
    USHORT indx = 0;

    len = RetrieveByteFromDescriptor(desc, bytes_parsed);

    indx = *bytes_parsed;
    (*bytes_parsed)+=len; /* Skip folder name length. */
    len = AVT_MIN(len, UMR_AVT_MAX_FOLDER_NAME_SIZE);

    if((NULL != f_pending_req) &&
        (strncmp((const char *)f_pending_req->state_requested.transport.file.folder_name,
         (const char *)(&desc[indx]), len) == 0) &&
         (len == strlen((const char *)f_pending_req->state_requested.transport.file.folder_name)))
    {
        is_valid = TRUE;
    }

    if((NULL != folder_name_indx) && (NULL != folder_name_len))
    {
        *folder_name_indx = indx;
        *folder_name_len = len;
    }

    return is_valid;
}

/**********************************************************************************
 *
 *  Function Name : IsValidHNInfo
 *  Description   : Checks whether the udn passed in the desciptor is
 *                  same as the one stored in the pending request structure
 *  Parameters    :  desc [IN] - Response Descriptor
 *                   bytes_parsed [IN/OUT] - No. of bytes already parsed in the desc
 *                                           Update with no. of bytes processed
 *                   folder_name_indx[OUT] - index within the desc where the folder name starts is updated
 *                   folder_name_len[OUT] - Length of the folder name is updated
 *                   udn - String of the udn
 *  Returns       : TRUE  - If the service ref matches
 *                  FALSE - If the service ref doesn't match
 *********************************************************************************/
static BOOL IsValidHNInfo(UBYTE* desc, USHORT* bytes_parsed, USHORT *folder_name_indx, UBYTE *folder_name_len, UBYTE *udn)
{
    BOOL is_valid = FALSE;
    USHORT len = 0;
    ULONG difference = 0;
    USHORT indx = 0;
    UBYTE tmp_udn[UMR_AVT_MAX_UDN_SIZE];
    USHORT udn_len = 0;

    udn_len = RetrieveByteFromDescriptor(desc, bytes_parsed);

    indx = *bytes_parsed;
    (*bytes_parsed)+=udn_len; /* Skip udn name length. */
    udn_len = AVT_MIN(udn_len, UMR_AVT_MAX_UDN_STR_LEN);

    if (udn_len == UMR_AVT_MAX_UDN_STR_LEN)
    {
        strncpy_s((char*)tmp_udn,
                  UMR_AVT_MAX_UDN_SIZE,
                  (const char *)&desc[indx],
                  UMR_AVT_MAX_UDN_STR_LEN);
        if(NULL != udn)
        {
            /*Copying from local udn buffer*/
            memzero_s(udn,UMR_AVT_MAX_UDN_SIZE);
            strncpy_s((char*)udn,
                      UMR_AVT_MAX_UDN_SIZE,
                      tmp_udn,
                      UMR_AVT_MAX_UDN_STR_LEN);
        }


        len = RetrieveByteFromDescriptor(desc, bytes_parsed);
        indx = *bytes_parsed;
        (*bytes_parsed)+=len; /* Skip folder name length. */
        len = AVT_MIN(len, UMR_AVT_MAX_FOLDER_NAME_SIZE);

        if((NULL != f_pending_req) && 
        (udn_len == strlen((const char *)f_pending_req->state_requested.transport.cds.udn)) &&
        ((EOK == strncmp_s((const char *)f_pending_req->state_requested.transport.cds.udn, UMR_AVT_MAX_UDN_STR_LEN,
                                (char *)tmp_udn, UMR_AVT_MAX_UDN_STR_LEN, (int *)&difference)) && (difference == 0)))
        {
            UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "IsValidHNInfo", \
                                             "udn matched"));

            if((NULL != f_pending_req) &&
                (len == strlen((const char *)f_pending_req->state_requested.transport.cds.file.folder_name))&&
                (strncmp((const char *)f_pending_req->state_requested.transport.cds.file.folder_name,
                 (const char *)(&desc[indx]), len) == 0))
            {
                is_valid = TRUE;
                UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "IsValidHNInfo", \
                                                 "folder valid"));
            }
        }

        if((NULL != folder_name_indx) && (NULL != folder_name_len))
        {
            *folder_name_indx = indx;
            *folder_name_len = len;
        }
    }

    return is_valid;
}


/**********************************************************************************
 *
 *  Function Name : IsValidUri
 *  Description   : Checks whether the URI passed in the desciptor is
 *                  same as the one stored in the pending request structure
 *  Parameters    :  desc [IN] - Response Descriptor
 *                   bytes_parsed [IN/OUT] - No. of bytes already parsed in the desc
 *                                           Update with no. of bytes processed
 *                   uri_indx[OUT] - index within the desc where the URI starts is updated
 *                   uri_len[OUT] - Length of the URI is updated
 *  Returns       : TRUE  - If the URI matches
 *                  FALSE - If the URI doesn't match
 *********************************************************************************/

static BOOL IsValidUri(UBYTE* desc, USHORT* bytes_parsed, USHORT *uri_indx, USHORT *uri_len)
{
    BOOL is_valid = FALSE;
    USHORT len = 0;
    USHORT indx = 0;

    len = RetrieveShortFromDescriptor(desc, bytes_parsed);
    indx = *bytes_parsed;
    (*bytes_parsed)+=len; /* Skip folder name length. */
    len = AVT_MIN(len, UMR_AVT_MAX_EXTERNAL_URL_LEN);

    /* Below validation are done to ensure
       1) Pending request has not been reset
       2) Compare only max of UMR_AVT_MAX_EXTERNAL_URL_LEN bytes as that is what
          the max supported , so if APP sends a URI which is greater than this then
          The validation fails */
    if((NULL != f_pending_req) &&
        (strncmp((const char *)f_pending_req->state_requested.transport.uri.src_uri,
         (const char *)(&desc[indx]), len) == 0) &&
         (len == strlen((const char *)f_pending_req->state_requested.transport.uri.src_uri)))
    {
        is_valid = TRUE;
    }

    if((NULL != uri_indx) && (NULL != uri_len))
    {
        *uri_indx = indx;
        *uri_len = len;
    }

    return is_valid;
}


static BOOL AVT_CheckIsValidResponse(UBYTE action_resp)
{
    BOOL is_valid = FALSE;

    if(NULL != f_pending_req)
    {
        switch(f_pending_req->event)
        {
            case UMR_EV_AVT_ACTION_SET_TRANSPORT_URI:
                is_valid = PlayStarted_IsValidResponse(action_resp);
                break;

            case UMR_EV_AVT_ACTION_STOP:
                is_valid = PlayStop_IsValidResponse(action_resp);
                break;

            case UMR_EV_AVT_ACTION_PLAY_SPEED:
            case UMR_EV_AVT_ACTION_X_DLNA_PS:
                is_valid = PlaySpeed_IsValidResponse(action_resp);
                break;

            case UMR_EV_AVT_ACTION_SEEK:
                is_valid = PlaySeek_IsValidResponse(action_resp);
                break;

            case UMR_EV_AVT_ACTION_PAUSE:
                is_valid = PlayPause_IsValidResponse(action_resp);
                break;

            /* CQ 1279319 */
            case UMR_EV_AVT_ACTION_GET_POSITION_INFO:
            /* CQ 1460564*/
            case UMR_EV_AVT_ACTION_GET_MEDIA_INFO:
            case UMR_EV_AVT_ACTION_GET_MEDIA_INFO_EXT:
                is_valid = ((action_resp == UMR_AVT_RESP_GET_MEDIA_INFO) ? TRUE : FALSE);
                break;

            default :
                break;
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "AVT_CheckIsValidResponse", \
                         "ERROR: NULL == f_pending_req!!! Please check.." ));
    }

    return is_valid;
}

/*******************************************************************************
    The function retrieves descriptor legth and type
*******************************************************************************/
static void RetrieveDescLengthAndType(UBYTE* desc, USHORT* bytes_parsed,
                                                USHORT *desc_length, UBYTE *desc_type)
{
    /* retrieve desc_length */
    *desc_length = RetrieveShortFromDescriptor(desc, bytes_parsed);
    /* retrieve desc_type */
    *desc_type =  RetrieveByteFromDescriptor(desc, bytes_parsed);
}

/*******************************************************************************
    The function retrieves descriptor legth, speed and descriptor type
*******************************************************************************/
static void RetrieveDescLengthSpeedAndDescType(UBYTE* desc, USHORT* bytes_parsed, USHORT *desc_length,
                                 LONG *speed, UBYTE *desc_type)
{
    /* retrieve desc_length */
    *desc_length = RetrieveShortFromDescriptor(desc, bytes_parsed);
    /* retrieve speed/position */
    *speed = RetrieveLongFromDescriptor(desc, bytes_parsed);
    /* retrieve desc_type */
    *desc_type =  RetrieveByteFromDescriptor(desc, bytes_parsed);
}

/*******************************************************************************
    The function retrieves descriptor legth, position and descriptor type
*******************************************************************************/
static void RetrieveDescLengthPositionAndDescType(UBYTE* desc, USHORT* bytes_parsed, USHORT *desc_length,
                                 LONG *pos, UBYTE *desc_type)
{
    /* retrieve desc_length */
    *desc_length = RetrieveShortFromDescriptor(desc, bytes_parsed);
    /* retrieve speed/position */
    *pos = RetrieveLongFromDescriptor(desc, bytes_parsed);
    /* retrieve desc_type */
    *desc_type =  RetrieveByteFromDescriptor(desc, bytes_parsed);
}

/*******************************************************************************
    The function retrieves descriptor legth, pin_status and ca_condition
*******************************************************************************/
static void RetrieveDescLengthPinStatusCaCondition(UBYTE* desc, USHORT* bytes_parsed,
                                                USHORT *desc_length, ULONG *pin_status,
                                                ULONG *ca_reason)
{
    /* retrieve desc_length */
    *desc_length = RetrieveShortFromDescriptor(desc, bytes_parsed);
    /* retrieve pin_status */
    *pin_status = RetrieveLongFromDescriptor(desc, bytes_parsed);
    /* retrieve ca_reason/ca_condition */
    *ca_reason =  RetrieveLongFromDescriptor(desc, bytes_parsed);
}

/*******************************************************************************
    validate descriptor type
*******************************************************************************/
static BOOL isValidDescType(UBYTE type)
{
    BOOL isValid = FALSE;

    switch(type)
    {
        case UMR_AVT_TRANSPORT_TYPE_LIVE:
        case UMR_AVT_TRANSPORT_TYPE_RB:
        case UMR_AVT_TRANSPORT_TYPE_RECORDED:
        case UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK:
        case UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI:
            isValid = TRUE;
            break;
        default:
            break;
    }

    return (isValid);
}

/*******************************************************************************
    validate descriptor type to check, is it Review Buffer or Recorded file
*******************************************************************************/
static BOOL isPlaybackContent(UBYTE type)
{
    return ((BOOL)((type == (UBYTE)UMR_AVT_TRANSPORT_TYPE_RB) ||
                  (type == (UBYTE)UMR_AVT_TRANSPORT_TYPE_RECORDED) ||
                  (type == (UBYTE)UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK) ||
                  (type == (UBYTE)UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI)));
}

/**********************************************************************************
 *  Function Name : ValidateResponse
 *  Description   : The function validates whether the response/update is for
 *                   Companion Device request
 *  Parameters    : IN: desc, descriptor stream of bytes
 *                  IN_OUT: bytes_parsed, number of bytes parsed from descriptor
 *                  IN: desc_type, descriptor type
 *                  OUT: u_response_info, response data(service ref/rb ref/file ref)
 *
 *  Returns       : TRUE  - If the service/rb/file referece matches
 *                  FALSE - If the service/rb/file referece doesn't match
*********************************************************************************/
static BOOL ValidateResponse(UBYTE *desc, USHORT *bytes_parsed, UBYTE desc_type,
                                                    UMR_AVT_U_CONTENT_REF *u_response_info)
{
    BOOL matches_request = FALSE;

    switch(desc_type)
    {
        case UMR_AVT_TRANSPORT_TYPE_LIVE:
        {
            matches_request = IsValidLiveServiceRef(desc, bytes_parsed, &(u_response_info->service_ref));
        }
        break;

        case UMR_AVT_TRANSPORT_TYPE_RB:
        {
            matches_request = IsValidRBServiceRef(desc, bytes_parsed, &(u_response_info->service_ref));
        }
        break;

        case UMR_AVT_TRANSPORT_TYPE_RECORDED:
        {
            matches_request = IsValidFolderName(desc, bytes_parsed, &(u_response_info->folder_info.indx),
                                                                &(u_response_info->folder_info.len));
        }
        break;

        case UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK:
        {
            matches_request = IsValidHNInfo(desc, bytes_parsed, &(u_response_info->hn_info.folder_info.indx),
                                      &(u_response_info->hn_info.folder_info.len), u_response_info->hn_info.udn);
        }
        break;

        /* CQ 1469727 */
        case UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI:
        {
            matches_request = IsValidUri(desc, bytes_parsed ,
                                         &(u_response_info->uri_info.indx),
                                         &(u_response_info->uri_info.len));

        }
        break;

        default:
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ValidateResponse", \
                                 "Wrong Transport Type passed in desc_type %d!!", desc_type));
            break;
    }

    UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ValidateResponse", \
                         "matches_req[%d] desc_type[%d]", matches_request, desc_type));

    return matches_request;
}

/**********************************************************************************
 *  Function Name : UpdateUriInAVTSystemState
 *  Description   : update AVT system state with new values
 *  Parameters    : IN: desc_type, descriptor type byte
 *                  IN: desc, Reponse descriptor.
 *                  IN: u_response_info, union of stream information
 *  Returns       : void
 *********************************************************************************/
static void UpdateUriInAVTSystemState(UBYTE desc_type, UBYTE *desc, UMR_AVT_U_CONTENT_REF *u_response_info)
{

    switch(desc_type)
    {
        case UMR_AVT_TRANSPORT_TYPE_LIVE:
        case UMR_AVT_TRANSPORT_TYPE_RB:
        {
            AVT_SetServiceRefToSystemState(&(u_response_info->service_ref),
                                            (UMR_AVT_TRANSPORT_TYPE)desc_type);
        }
        break;

        case UMR_AVT_TRANSPORT_TYPE_RECORDED:
        {
            AVT_SetFolderNameInSystemState(desc_type, desc, u_response_info->folder_info.indx,
                                                 u_response_info->folder_info.len,
                                                 f_system_state.transport.file.folder_name);
        }
        break;

        case UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK:
        {
            AVT_SetUdnInSystemState(u_response_info->hn_info.udn);
            AVT_SetFolderNameInSystemState(desc_type, desc, u_response_info->hn_info.folder_info.indx,
                                                 u_response_info->hn_info.folder_info.len,
                                                 f_system_state.transport.cds.file.folder_name);
        }
        break;

        /* CQ 1469727 */
        case UMR_AVT_TRANSPORT_TYPE_EXTERNAL_URI:
        {
            AVT_SetExtURIInSystemState(desc, u_response_info->folder_info.indx,
                                                 u_response_info->folder_info.len);
            AVT_UpdateURIMetadataInSystemState();
        }
        break;

    default:
        UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UpdateUriInAVTSystemState", \
                         "Invalid src_type_id   desc_type %d!!! ..", desc_type));
        break;
    }

    UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UpdateUriInAVTSystemState", \
                         "   desc_type %d!!! ..", desc_type));
}

/**********************************************************************************
 *  Function Name : UpdateAVTSystemStateForPinStatus
 *  Description   : update pin_status and ca reason in the AVT system state
 *  Parameters    : pin_info, pin information
 *  Returns       : void
 *********************************************************************************/
static void UpdateAVTSystemStateForPinStatus(UMR_AVT_USER_PIN_STATUS *pin_info)
{
    f_system_state.pin_status = pin_info->pin_status;

    /*
        update ca_condition only when pin status is UMR_AVT_USER_PIN_REQUIRED/
        UMR_AVT_USER_PIN_CLEAR, for all other PIN_STATUS values engine will not
        send ca_condition And, reset it when PLAY_STARTED notification is recieved
    */
    if((UMR_AVT_USER_PIN_REQUIRED == pin_info->pin_status) ||
        (UMR_AVT_USER_PIN_CLEAR == pin_info->pin_status))
    {
        f_system_state.ca_condition = pin_info->ca_condition;
    }
}

/**********************************************************************************
 *  Function Name : ValidateUpdateStatusType
 *  Description   : validate the recieved update status type for requested action,
                    if the update status type is valid, clear the response timer
 *  Parameters    : resp_type, response type
 *  Returns       : TRUE/FALSE
 *********************************************************************************/
static BOOL ValidateUpdateStatusType(UBYTE resp_type)
{
    BOOL matches_request = TRUE;

    /* CQ 1479510 - Check whether we have already got acceptance before validating the response  */
    if((TRUE == AVT_CheckIsValidResponse(resp_type)) &&
        (f_pending_req->req_state == UMR_AVT_REQ_STATE_AWAITING_RESP))
    {
        /* clear response timer */
        ClearCommandResponseTimer();
    }
    else
    {
        matches_request = FALSE;
    }

    return matches_request;
}

/**********************************************************************************
 *  Function Name : AVT_Handle_Resp_PlayStoppedDescriptor
 *  Description   : play stopped desc parsing, and setting the state variable values
                    to SSM accordingly
 *  Parameters    : *desc, descriptor byte
 *                  bytes_parsed, number of bytes already parsed from the desc
 *  Returns       : TRUE/FALSE
 *********************************************************************************/
static BOOL AVT_Handle_Resp_PlayStoppedDescriptor(UBYTE* desc, USHORT* bytes_parsed)
{
    BOOL matches_request = FALSE;
    USHORT desc_length = 0;
    UBYTE desc_type = 0;
    UMR_AVT_U_CONTENT_REF u_response_info = {{0}};

    /* CQ 01463963, retrieve descriptor length and type */
    RetrieveDescLengthAndType(desc, bytes_parsed, &desc_length, &desc_type);

    f_system_state.transport_type     = (UMR_AVT_TRANSPORT_TYPE)desc_type;
    desc_length = desc_length; /* PC-Lint */

    if(TRUE == isValidDescType(desc_type))
    {
        /* validate request's(engine) response */
        matches_request = ValidateResponse(desc, bytes_parsed, desc_type, &u_response_info);

        /* update AVT system state */
        UpdateUriInAVTSystemState(desc_type, desc, &u_response_info);
    }

    if(TRUE == matches_request)
    {
        matches_request = ValidateUpdateStatusType(UMR_AVT_RESP_PLAY_STOPPED);
    }

    /* update state variables and send the LastChange document to CD */
    AVT_StateVariablesUpdate(&f_system_state, UMR_AVT_RESP_PLAY_STOPPED);

    return matches_request;
}

/**********************************************************************************
 *  Function Name : AVT_Handle_Resp_PlayStartedDescriptor
 *  Description   : play started desc parsing, and setting the state variable values
                    to SSM accordingly
 *  Parameters    : *desc, descriptor byte
 *                  bytes_parsed, number of bytes already parsed from the desc
 *  Returns       : TRUE/FALSE
 *********************************************************************************/
static BOOL AVT_Handle_Resp_PlayStartedDescriptor(UBYTE* desc, USHORT* bytes_parsed)
{
    BOOL matches_request = FALSE;
    LONG speed = 0;
    USHORT desc_length = 0;
    UBYTE desc_type = 0;
    UMR_AVT_U_CONTENT_REF u_response_info = {{0}};

    /*CQ 01463963, retrieve descriptor length and type */
    RetrieveDescLengthAndType(desc, bytes_parsed, &desc_length, &desc_type);

    f_system_state.transport_type = (UMR_AVT_TRANSPORT_TYPE)desc_type;
    desc_length = desc_length; /* PC-Lint */

    if(TRUE == isValidDescType(desc_type))
    {
        /* validate request's(engine) response */
        matches_request = ValidateResponse(desc, bytes_parsed, desc_type, &u_response_info);

        if(UMR_AVT_TRANSPORT_TYPE_RB == (UMR_AVT_TRANSPORT_TYPE)desc_type)
        {
            speed = RetrieveLongFromDescriptor(desc, bytes_parsed);
            if((matches_request == TRUE)&&
               (f_pending_req->state_requested.speed == speed))
            {
                matches_request = TRUE;
            }

            f_system_state.speed = speed;
        }
        else if (UMR_AVT_TRANSPORT_TYPE_LIVE == (UMR_AVT_TRANSPORT_TYPE)desc_type)
        {
            f_system_state.delivery_type = RetrieveByteFromDescriptor(desc, bytes_parsed);
            if(f_system_state.delivery_type == SERVICE_DELIVERY_TYPE_IP)
            {
                f_system_state.delivery_sub_type = RetrieveByteFromDescriptor(desc, bytes_parsed);
            }
        }

        /* update AVT system state */
        UpdateUriInAVTSystemState(desc_type, desc, &u_response_info);
    }

    if(TRUE == matches_request)
    {
        matches_request = ValidateUpdateStatusType(UMR_AVT_RESP_PLAY_STARTED);
    }

    /* CQ: 1504902, update state variables and send the LastChange document to CD */
    UMR_AVT_StVarsUpdateTransportStatusOnPriority(&f_system_state, UMR_AVT_RESP_PLAY_STARTED);

    return matches_request;
}

/**********************************************************************************
 *  Function Name : GetPINErrorUpdateType
 *  Description   : select a pin status update type according to the PIN STATUS
 *  Parameters    : [in] pin_status, status of the pin handling
 *                  [out] UpdateType, error priority
 *
 *  Returns       : OK/NOT_OK
 *********************************************************************************/
static STATUS GetPINErrorUpdateType(ULONG pin_status, ULONG *UpdateType)
{
    STATUS status = OK;

    switch(pin_status)
    {
        case UMR_AVT_USER_PIN_CORRECT:
            *UpdateType = UPDATE_TYPE_PIN_CORRECT;
        break;

        case UMR_AVT_USER_PIN_CLEAR:
            *UpdateType = UPDATE_TYPE_PIN_CLEAR;
        break;

        default:
            status = NOT_OK;
        break;
    }

    return status;
}
/**********************************************************************************
 *  Function Name : UpdatePinStatusStateVariables
 *  Description   : select a set of variables to be updated for the pin status
 *  Parameters    : pin_status, status of the pin handling
 *
 *  Returns       : SYSTEM_STATUS_OK or SYSTEM_STATUS_NOT_OK
 *********************************************************************************/
static SYSTEM_STATUS UpdatePinStatusStateVariables(ULONG pin_status)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    ULONG num_vals = 0u;
    ULONG UpdateType = 0u;
    ULONG prio = 0; /* PRIO_INVALID */
    char **var_names = NULL;
    bool isRequired = false;

    switch(pin_status)
    {
        case UMR_AVT_USER_PIN_REQUIRED:
            /* CQ: 01504902 */
            UpdateType = UPDATE_TYPE_PIN_REQUIRED;
            /* check whether TransportStatus update required */
            isRequired = IsTransportStatusChangeRequired(UpdateType, &prio);

            if(true == isRequired)
            {
                num_vals = MAX_PIN_REQ_UPDATE_STATE_VARS;
            }
            else
            {
                num_vals = MAX_PIN_REQ_NO_TS_UPDATE_STATE_VARS;
            }

            var_names = (char **)f_avt_pin_required_state_vars;
            status = UMR_AVT_Pin_Required_Update_State(&f_system_state, (const char **)var_names, num_vals);
        break;

        case UMR_AVT_USER_PIN_CORRECT:
        case UMR_AVT_USER_PIN_CLEAR:
            /* CQ: 01504902 */
            (void)GetPINErrorUpdateType(pin_status, &UpdateType);

            /* check whether TransportStatus update required */
            isRequired = IsTransportStatusChangeRequired(UpdateType, &prio);
            if(true == isRequired)
            {
                num_vals = MAX_PIN_CORRECT_CLEAR_UPDATE_STATE_VARS;
            }
            else
            {
                num_vals = MAX_PIN_STATUS_UPDATE_STATE_VARS;
            }

            var_names = (char **)f_avt_pin_correct_clear_state_vars;
            status = UMR_AVT_PIN_Correct_Clear_Update_State(&f_system_state, (const char **)var_names, num_vals);
        break;

        case UMR_AVT_USER_PIN_INCORRECT:
        case UMR_AVT_USER_PIN_BLOCKED:
            num_vals = MAX_PIN_STATUS_UPDATE_STATE_VARS;
            var_names = (char **)f_avt_pin_status_state_vars;
            status = UMR_AVT_Pin_Status_Update_State(&f_system_state, (const char **)var_names);
        break;

        default:
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UpdatePinStatusStateVariables", \
                                 "Wrong pin status %d!!", pin_status));
        break;
    }

    /* send last change update to Companion Device */
    if(SYSTEM_STATUS_OK == UMR_AVT_Send_LastChange_Update(num_vals, (const char **)var_names, g_avt_service_handle))
    {
        /* update the current priority in to global variable only when lastchange eventing is success */
        if(true == isRequired)
        {
            SetTransportStatusErrorPriority(prio);
        }
    }

    return status;
}

/**********************************************************************************
 *  Function Name : AVT_Handle_Resp_UserPinStatusDescriptor
 *  Description   : pin status desc parsing, and setting the state variable values
                    to SSM accordingly
 *  Parameters    : *desc, descriptor byte
 *                  *bytes_parsed, number of bytes already parsed from the desc
 *
 *  Returns       : TRUE/FALSE
 *********************************************************************************/
static BOOL AVT_Handle_Resp_UserPinStatusDescriptor(UBYTE* desc, USHORT* bytes_parsed)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    BOOL matches_request = FALSE;
    USHORT desc_length = 0;
    UBYTE desc_type = 0;
    UMR_AVT_U_CONTENT_REF u_response_info = {{0}};
    UMR_AVT_USER_PIN_STATUS pin_info = {UMR_AVT_USER_PIN_CLEAR, UMR_AVT_NO_CA_CONDITION}; /* user pin info */

    /* retrieve desc_length, pin_status and ca_condition */
    RetrieveDescLengthPinStatusCaCondition(desc, bytes_parsed, &desc_length,
                                            &(pin_info.pin_status), &(pin_info.ca_condition));

    /* retrieve desc_type */
    desc_type = RetrieveByteFromDescriptor(desc, bytes_parsed);

    f_system_state.transport_type = (UMR_AVT_TRANSPORT_TYPE)desc_type;
    desc_length = desc_length; /* PC-Lint */

    /* PIN Status is required only for LIVE/RECORDED */
    if((UMR_AVT_TRANSPORT_TYPE)desc_type != UMR_AVT_TRANSPORT_TYPE_RB)
    {
        /* validate request's(engine) response */
        matches_request = ValidateResponse(desc, bytes_parsed, desc_type, &u_response_info);

        /* update AVT system state */
        UpdateUriInAVTSystemState(desc_type, desc, &u_response_info);

        /* update pin status in AVT system state */
        UpdateAVTSystemStateForPinStatus(&pin_info);

        if(TRUE == matches_request)
        {
            matches_request = ValidateUpdateStatusType(UMR_AVT_RESP_USER_PIN_STATUS);
        }

        /* set state variable values */
        status = UpdatePinStatusStateVariables(pin_info.pin_status);

        if(SYSTEM_STATUS_NOT_OK == status)
        {
            UMR_DBG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "AVT_Handle_Resp_UserPinStatusDescriptor", \
                            "Unable to Set State variables to SSM !! "));
        }
    }

    return matches_request;
}

/**********************************************************************************
 *  Function Name : AVT_Handle_Resp_PlaySpeedDescriptor
 *  Description   : play speed desc parsing, and setting the state variable values
                    to SSM accordingly
 *  Parameters    : *desc, descriptor byte
 *                  bytes_parsed, number of bytes already parsed from the desc
 *  Returns       : TRUE/FALSE
 *********************************************************************************/
static BOOL AVT_Handle_Resp_PlaySpeedDescriptor(UBYTE* desc, USHORT* bytes_parsed)
{
    BOOL matches_request = FALSE;
    LONG speed = 0;
    USHORT desc_length = 0;
    UBYTE desc_type = 0;
    UMR_AVT_U_CONTENT_REF u_response_info = {{0}};

    /*CQ 01463963, retrieve descriptor length, type and other data */
    RetrieveDescLengthSpeedAndDescType(desc, bytes_parsed, &desc_length, &speed, &desc_type);

    f_system_state.speed              = speed;
    f_system_state.transport_type     = (UMR_AVT_TRANSPORT_TYPE)desc_type;
    desc_length = desc_length; /* PC-Lint */

    /* if the content being played is RECORED/RB, only then update system update */
    if((TRUE == isPlaybackContent(desc_type)) || (UMR_AVT_IsOTTService(&f_system_state) == TRUE))
    {
        /* validate request's(engine) response */
        matches_request = ValidateResponse(desc, bytes_parsed, desc_type, &u_response_info);

        /* compare requested speed with result speed recieved in the response */
        if((TRUE == matches_request) && (f_pending_req->state_requested.speed == speed))
        {
            matches_request = TRUE;
        }

        /* update AVT system state */
        UpdateUriInAVTSystemState(desc_type, desc, &u_response_info);
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AVT_Handle_Resp_PlaySpeedDescriptor", \
                                    "wrong descriptor/content type !! "));
    }

    if(TRUE == matches_request)
    {
        matches_request = ValidateUpdateStatusType(UMR_AVT_RESP_PLAY_SPEED);
    }

    /* update state variables and send the LastChange document to CD */
    AVT_StateVariablesUpdate(&f_system_state, UMR_AVT_RESP_PLAY_SPEED);

    return matches_request;
}


/**********************************************************************************
 *  Function Name : AVT_Handle_Resp_SignalStateDescriptor
 *  Description   : signal speed desc parsing, and setting the state variable values
                    to SSM accordingly
 *  Parameters    : *desc, descriptor byte
 *                  bytes_parsed, number of bytes already parsed from the desc
 *  Returns       : TRUE/FALSE
 *********************************************************************************/
static BOOL AVT_Handle_Resp_SignalStateDescriptor(UBYTE* desc, USHORT* bytes_parsed)
{
    BOOL matches_request = FALSE;
    USHORT desc_length = 0;
    UBYTE desc_type = 0;
    UMR_AVT_U_CONTENT_REF u_response_info = {{0}};

    desc_length =  RetrieveShortFromDescriptor(desc, bytes_parsed);

    /* State shall be : 0 - Signal loss, 1 - Signal regain. */
    f_system_state.signal_state =  RetrieveByteFromDescriptor(desc, bytes_parsed);
    desc_type   =  RetrieveByteFromDescriptor(desc, bytes_parsed);

    /* Update the global state variables, so that any time CD queries, proper value is returned. */
    f_system_state.transport_type     = (UMR_AVT_TRANSPORT_TYPE)desc_type;
    desc_length = desc_length; /* PC-Lint */

    if(UMR_AVT_TRANSPORT_TYPE_LIVE == (UMR_AVT_TRANSPORT_TYPE)desc_type)
    {
        /* validate request's(engine) response */
        matches_request = ValidateResponse(desc, bytes_parsed, desc_type, &u_response_info);

        /* update AVT system state */
        UpdateUriInAVTSystemState(desc_type, desc, &u_response_info);
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AVT_Handle_Resp_SignalStateDescriptor", \
                             "Wrong Transport Type passed in desc_type %d !!", desc_type));
    }

    if(TRUE == matches_request)
    {
        matches_request = ValidateUpdateStatusType(UMR_AVT_RESP_SIGNAL_STATE);
    }

    /* CQ: 1504902, update state variables and send the LastChange document to CD */
    UMR_AVT_StVarsUpdateTransportStatusOnPriority(&f_system_state, UMR_AVT_RESP_SIGNAL_STATE);

    return matches_request;
}

/**********************************************************************************
 *  Function Name : AVT_Handle_Resp_EOF_Reached_Descriptor
 *  Description   : EOF desc parsing, and setting the state variable values
                    to SSM accordingly
 *  Parameters    : *desc, descriptor byte
 *                  bytes_parsed, number of bytes already parsed from the desc
 *  Returns       : TRUE/FALSE
 *********************************************************************************/
static BOOL AVT_Handle_Resp_EOF_Reached_Descriptor(UBYTE* desc, USHORT* bytes_parsed)
{
    BOOL matches_request = FALSE;
    USHORT desc_length = 0;
    UBYTE desc_type = 0;
    UMR_AVT_U_CONTENT_REF u_response_info = {{0}};

    /*CQ 01463963, retrieve descriptor length and type */
    RetrieveDescLengthAndType(desc, bytes_parsed, &desc_length, &desc_type);

    f_system_state.transport_type     = (UMR_AVT_TRANSPORT_TYPE)desc_type;
    desc_length = desc_length; /* PC-Lint */

    /* if the content being played is RECORED/RB, only then update system update */
    if(TRUE == isPlaybackContent(desc_type))
    {
        /* validate request's(engine) response */
        matches_request = ValidateResponse(desc, bytes_parsed, desc_type, &u_response_info);

        /* update AVT system state */
        UpdateUriInAVTSystemState(desc_type, desc, &u_response_info);
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AVT_Handle_Resp_EOF_Reached_Descriptor", \
                                    "wrong descriptor/content type !! "));
    }

    if(TRUE == matches_request)
    {
        matches_request = ValidateUpdateStatusType(UMR_AVT_RESP_END_OF_FILE_REACHED);
    }

    /* update state variables and send the LastChange document to CD */
    AVT_StateVariablesUpdate(&f_system_state, UMR_AVT_RESP_END_OF_FILE_REACHED);

    return matches_request;
}

/**********************************************************************************
 *  Function Name : AVT_Handle_Resp_BOF_Reached_Descriptor
 *  Description   : BOF desc parsing, and setting the state variable values
                    to SSM accordingly
 *  Parameters    : *desc, descriptor byte
 *                  bytes_parsed, number of bytes already parsed from the desc
 *  Returns       : TRUE/FALSE
 *********************************************************************************/
static BOOL AVT_Handle_Resp_BOF_Reached_Descriptor(UBYTE* desc, USHORT* bytes_parsed)
{
    BOOL matches_request = FALSE;
    USHORT desc_length = 0;
    UBYTE desc_type = 0;
    LONG position = 0;
    UMR_AVT_U_CONTENT_REF u_response_info = {{0}};

    if(UMR_AVT_IsOTTService(&f_system_state) == TRUE)
    {
        /*CQ 01463963, retrieve descriptor length, type and other data */
        RetrieveDescLengthPositionAndDescType(desc, bytes_parsed, &desc_length, (LONG *)&position, &desc_type);
        f_system_state.position = position;
    }
    else
    {
        /*CQ 01463963, retrieve descriptor length and type */
        RetrieveDescLengthAndType(desc, bytes_parsed, &desc_length, &desc_type);
    }

    f_system_state.transport_type     = (UMR_AVT_TRANSPORT_TYPE)desc_type;
    desc_length = desc_length; /* PC-Lint */

    /* if the content being played is RECORED/RB, only then update system update */
    if((TRUE == isPlaybackContent(desc_type)) || (UMR_AVT_IsOTTService(&f_system_state) == TRUE))
    {
        /* validate request's(engine) response */
        matches_request = ValidateResponse(desc, bytes_parsed, desc_type, &u_response_info);

        /* update AVT system state */
        UpdateUriInAVTSystemState(desc_type, desc, &u_response_info);
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AVT_Handle_Resp_BOF_Reached_Descriptor", \
                                    "wrong descriptor/content type !! "));
    }

    if(TRUE == matches_request)
    {
        matches_request = ValidateUpdateStatusType(UMR_AVT_RESP_BEGINNING_OF_FILE_REACHED);
    }

    /* update state variables and send the LastChange document to CD */
    AVT_StateVariablesUpdate(&f_system_state, UMR_AVT_RESP_BEGINNING_OF_FILE_REACHED);

    return matches_request;
}

/**********************************************************************************
 *  Function Name : AVT_Handle_Resp_Play_Jumped_Descriptor
 *  Description   : Seek desc parsing, and setting the state variable values
                    to SSM accordingly
 *  Parameters    : *desc, descriptor byte
 *                  bytes_parsed, number of bytes already parsed from the desc
 *  Returns       : TRUE/FALSE
 *********************************************************************************/
static BOOL AVT_Handle_Resp_Play_Jumped_Descriptor(UBYTE* desc, USHORT* bytes_parsed)
{
    BOOL matches_request = FALSE;
    LONG position = 0;
    USHORT desc_length = 0;
    UBYTE desc_type = 0;
    UMR_AVT_U_CONTENT_REF u_response_info = {{0}};

    /*CQ 01463963, retrieve descriptor length, type and other data */
    RetrieveDescLengthPositionAndDescType(desc, bytes_parsed, &desc_length, (LONG *)&position, &desc_type);

    f_system_state.transport_type     = (UMR_AVT_TRANSPORT_TYPE)desc_type;
    f_system_state.position = position;
    desc_length = desc_length; /* PC-Lint */

    /* Jump/Seek is not supported on RB content */
    if((UMR_AVT_TRANSPORT_TYPE_RECORDED == (UMR_AVT_TRANSPORT_TYPE)desc_type) ||
       (UMR_AVT_TRANSPORT_TYPE_RECORDED_HOME_NETWORK== (UMR_AVT_TRANSPORT_TYPE)desc_type) ||
       (UMR_AVT_IsOTTService(&f_system_state) == TRUE))
    {
        /* validate request's(engine) response */
        matches_request = ValidateResponse(desc, bytes_parsed, desc_type, &u_response_info);

        /* update AVT system state */
        UpdateUriInAVTSystemState(desc_type, desc, &u_response_info);
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AVT_Handle_Resp_Play_Jumped_Descriptor", \
                             "Wrong Transport Type passed in desc_type %d!!", desc_type));
    }

    if(TRUE == matches_request)
    {
        /* CQ 1479510 - Check whether we have already got acceptance before validating the response  */
         if((FALSE == AVT_CheckIsValidResponse(UMR_AVT_RESP_POSITION_CHANGED))||
            (f_pending_req->req_state != UMR_AVT_REQ_STATE_AWAITING_RESP))
         {
            matches_request = FALSE;
         }
         else
         {
            ClearCommandResponseTimer();
         }
    }

    /* update state variables and send the LastChange document to CD */
    AVT_StateVariablesUpdate(&f_system_state, UMR_AVT_RESP_POSITION_CHANGED);

    return matches_request;
}

/**********************************************************************************
 *
 *  Function Name : AVT_Handle_Resp_Get_Media_Info_Descriptor
 *  Description   : Handles the response for GetMediaInfo command and returns whether
 *                  it is a valid reqsponse for the current AVT state or not.
 *  Parameters    : desc - Reponse descriptor.
 *                  bytes_parsed - No. of bytes parsed
 *  Returns       : TRUE - If Response is valid
 *                  FALSE - If Response is not valid
 *********************************************************************************/
static BOOL AVT_Handle_Resp_Get_Media_Info_Descriptor(UBYTE* desc, USHORT* bytes_parsed)
{
    BOOL matches_request = TRUE;
    USHORT desc_length = 0;
    UBYTE desc_type = 0;
    UMR_AVT_MEDIA_INFO_PROPS media_info_props = {0};
    BOOL extended_info_req = FALSE;
    UMR_AVT_U_CONTENT_REF u_response_info = {{0}};
    BOOL is_pdl = FALSE;

    /*CQ 01463963, retrieve descriptor length and type */
    RetrieveDescLengthAndType(desc, bytes_parsed, &desc_length, &desc_type);

    f_system_state.transport_type = (UMR_AVT_TRANSPORT_TYPE)desc_type;
    desc_length = desc_length; /* PC-Lint */

    /* CQ 1731232 - Retreive the content reference but ignore the status for GetMediaInfo descriptor */
    (void)ValidateResponse(desc, bytes_parsed, desc_type, &u_response_info);

    (*bytes_parsed) += RESERVED_BYTES;

    /* CQ 1460564*/

    RetrieveMediaInfoProperties(desc, bytes_parsed, &media_info_props, &is_pdl);

    if(FALSE == AVT_CheckIsValidResponse(UMR_AVT_RESP_GET_MEDIA_INFO) ||
       (f_pending_req->req_state != UMR_AVT_REQ_STATE_AWAITING_RESP))
    {
       matches_request = FALSE;
    }
    else
    {
        ClearCommandResponseTimer();

        /* CQ 1279319 For GetPositionInfo() action we send the response here
           and no state variables updates are required for this */
        if (f_pending_req->event == UMR_EV_AVT_ACTION_GET_POSITION_INFO)
        {
            UMR_AVT_Send_GetPositionInfo_Resp(&media_info_props);
        }
        else if((f_pending_req->event == UMR_EV_AVT_ACTION_GET_MEDIA_INFO) ||
                (f_pending_req->event == UMR_EV_AVT_ACTION_GET_MEDIA_INFO_EXT))
        {
           /* CQ 1460564*/
           extended_info_req = ((f_pending_req->event == UMR_EV_AVT_ACTION_GET_MEDIA_INFO_EXT)?
                                 TRUE : FALSE);
           UMR_AVT_Send_GetMediaInfo_Resp(&media_info_props,
                                          extended_info_req,
                                          is_pdl);
        }
        else
        {
           /* Do Nothing */
        }
    }

    ReleaseMediaInfoPropertyMemory(&media_info_props);

    return matches_request;
}

/**********************************************************************************
 *  Function Name : AVT_Handle_Resp_Content_Expired_Descriptor
 *  Description   : content expired desc parsing, and setting the state variable values
                    to SSM accordingly
 *  Parameters    : *desc, descriptor byte
 *                  *bytes_parsed, number of bytes already parsed from the desc
 *  Returns       : TRUE/FALSE
 *********************************************************************************/
static BOOL AVT_Handle_Resp_Content_Expired_Descriptor(UBYTE* desc, USHORT* bytes_parsed)
{
    BOOL matches_request = FALSE;
    USHORT desc_length = 0;
    UBYTE  desc_type = 0;
    UMR_AVT_U_CONTENT_REF u_response_info = {{0}};

    /*CQ 01463963, retrieve descriptor length and type */
    RetrieveDescLengthAndType(desc, bytes_parsed, &desc_length, &desc_type);

    f_system_state.transport_type     = (UMR_AVT_TRANSPORT_TYPE)desc_type;
    desc_length = desc_length; /* PC-Lint */
    if(UMR_AVT_TRANSPORT_TYPE_RECORDED == (UMR_AVT_TRANSPORT_TYPE)desc_type)
    {
        /* validate request's(engine) response */
        matches_request = ValidateResponse(desc, bytes_parsed, desc_type, &u_response_info);

        /* update AVT system state */
        UpdateUriInAVTSystemState(desc_type, desc, &u_response_info);
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AVT_Handle_Resp_Content_Expired_Descriptor", \
                                 "Wrong Transport Type passed in desc_type %d!!", desc_type));
    }

    if(TRUE == matches_request)
    {
        matches_request = ValidateUpdateStatusType(UMR_AVT_RESP_AVT_CONTENT_EXPIRED);
    }

    /* CQ: 01504902, update state variables and send the LastChange document to CD */
    UMR_AVT_StVarsUpdateTransportStatusOnPriority(&f_system_state, UMR_AVT_RESP_AVT_CONTENT_EXPIRED);

    return matches_request;
}

/**********************************************************************************
 *  Function Name : AVT_Handle_Resp_System_Error_Descriptor
 *  Description   : system error desc parsing, and setting the state variable values
                    to SSM accordingly
 *  Parameters    : *desc, descriptor byte
 *                  bytes_parsed, number of bytes already parsed from the desc
 *  Returns       : TRUE/FALSE
 *********************************************************************************/
static BOOL AVT_Handle_Resp_System_Error_Descriptor(UBYTE* desc, USHORT* bytes_parsed)
{
    BOOL matches_request = FALSE;
    UMR_AVT_U_CONTENT_REF u_response_info = {{0}};
    USHORT desc_length = 0;
    UBYTE desc_type = 0;
    ULONG error_code = 0;

    desc_length =  RetrieveShortFromDescriptor(desc, bytes_parsed);
    desc_length += (1 + 2); /* Size of the desc tag + desc_len . */

    error_code  =  RetrieveLongFromDescriptor(desc, bytes_parsed);
    *bytes_parsed += 12; /* reserved bytes*/
    desc_type   =  RetrieveByteFromDescriptor(desc, bytes_parsed);
    f_system_state.transport_type     = (UMR_AVT_TRANSPORT_TYPE)desc_type;
    f_system_state.transport_error   = (UMR_AVT_TRANSPORT_ERROR)error_code;
    desc_length = desc_length; /* PC-Lint */

    /* ULive01463963:Updates done when AVT is in SYSTEM_ERROR with error code
        AVT_ERROR_TRANSPORT_LOCKED
    -------------------------------------------------------------------------------
        Request Source             |         EPG         |           CD
    -------------------------------------------------------------------------------
        system state               |         No          |           No
        clear Response Timer       |         No          |           Yes
        Last Change                |         No          |           No
    -------------------------------------------------------------------------------*/

    /* validate request's(engine) response */
    matches_request = ValidateResponse(desc, bytes_parsed, desc_type, &u_response_info);

    /* CQ: 01504902 */
    if((TRUE == matches_request) && (AVT_ERROR_TRANSPORT_LOCKED ==
                                                (UMR_AVT_TRANSPORT_ERROR)error_code))
    {
        /* CD Request: cancel the timer */
        matches_request = ValidateUpdateStatusType(UMR_AVT_RESP_SYSTEM_ERROR);
    }
    else if((FALSE == matches_request) && (AVT_ERROR_TRANSPORT_LOCKED ==
                                                (UMR_AVT_TRANSPORT_ERROR)error_code))
    {
        /* EPG Request: Do nothing */
    }
    else
    {
        /* update AVT system state */
        UpdateUriInAVTSystemState(desc_type, desc, &u_response_info);

        if(TRUE == matches_request)
        {
            matches_request = ValidateUpdateStatusType(UMR_AVT_RESP_SYSTEM_ERROR);
        }

        /* CQ: 01504902, update state variables and send the LastChange document to CD */
        UMR_AVT_StVarsUpdateTransportStatusOnPriority(&f_system_state, UMR_AVT_RESP_SYSTEM_ERROR);
    }

    return matches_request;
}

/*******************************************************************************
 *
 *  Function Name : UMR_AVT_HandleResponseCommand
 *  Description   : Confirm if the response status update for any requested
 *                  action is received for the expected service or event.
 *
 *  Parameters    : desc, response_status
 *
 *  Returns       : SYSTEM_STATUS_NOT_OK, SYSTEM_STATUS_OK
 *
 ******************************************************************************/
static SYSTEM_STATUS UMR_AVT_HandleResponseCommand(UBYTE *desc)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    BOOL  resp_comm_valid = FALSE;
    USHORT   bytes_parsed = 0;
    UBYTE    desc_tag = 0;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_AVT_HandleResponseCommand", \
                                "Application calls: Entry !! "));

    desc_tag = RetrieveByteFromDescriptor(desc, &bytes_parsed);

    /* Irrespective of whether the response is for the valid service/ prog id or not, update the
     * f_system_state so that any time CD queries for the current state of the system,
     * AVT is able to query from system state and pass it on. */
    switch(desc_tag)
    {
        case UMR_AVT_RESP_PLAY_STOPPED:
            resp_comm_valid = AVT_Handle_Resp_PlayStoppedDescriptor(desc, &bytes_parsed);
            break;

        case UMR_AVT_RESP_PLAY_STARTED:
            resp_comm_valid = AVT_Handle_Resp_PlayStartedDescriptor(desc, &bytes_parsed);
            break;

        case UMR_AVT_RESP_USER_PIN_STATUS: /* CQ:01475908 */
            resp_comm_valid = AVT_Handle_Resp_UserPinStatusDescriptor(desc, &bytes_parsed);
            break;

        case UMR_AVT_RESP_PLAY_SPEED:
            resp_comm_valid = AVT_Handle_Resp_PlaySpeedDescriptor(desc, &bytes_parsed);
            break;

        case UMR_AVT_RESP_SIGNAL_STATE:
            resp_comm_valid = AVT_Handle_Resp_SignalStateDescriptor(desc, &bytes_parsed);
            break;

        case UMR_AVT_RESP_END_OF_FILE_REACHED:
            resp_comm_valid = AVT_Handle_Resp_EOF_Reached_Descriptor(desc, &bytes_parsed);
            break;

        case UMR_AVT_RESP_BEGINNING_OF_FILE_REACHED:
            resp_comm_valid = AVT_Handle_Resp_BOF_Reached_Descriptor(desc, &bytes_parsed);
            break;

        case UMR_AVT_RESP_POSITION_CHANGED:
            resp_comm_valid = AVT_Handle_Resp_Play_Jumped_Descriptor(desc, &bytes_parsed);
            break;

        /* CQ 1279319 */
        case UMR_AVT_RESP_GET_MEDIA_INFO:
            resp_comm_valid = AVT_Handle_Resp_Get_Media_Info_Descriptor(desc, &bytes_parsed);
            break;

        case UMR_AVT_RESP_AVT_CONTENT_EXPIRED:
            resp_comm_valid = AVT_Handle_Resp_Content_Expired_Descriptor(desc, &bytes_parsed);
            break;

        case UMR_AVT_RESP_SYSTEM_ERROR:
            resp_comm_valid = AVT_Handle_Resp_System_Error_Descriptor(desc, &bytes_parsed);
            break;

        default:
            status = SYSTEM_STATUS_NOT_OK;
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_HandleResponseCommand", \
                                 "Wrong desc_tag passed in desc_tag %d!!", desc_tag));
            break;
    }

    /* CQ 1460564*/
    if(TRUE == resp_comm_valid)
    {
        /* CQ 1479510 - Clear pending request if it was a valid response  */

        ClearPendingRequest();

        /* Action Serialization Handling */
        f_avt_pending_set_action_response = FALSE;

        /* Triggering Next Action Posting to Engine */
        (void)UMR_AVT_ProcessPendingAction();
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_AVT_HandleResponseCommand", \
                 "Response not received for the expected service/ prog id...status 0x%X", status));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : AVT_GetServiceRefFromSystemState
 *  Description   : Sets the service reference onto the AVT system state based
 *                  on the transport type passed in.
 *
 *  Parameters    : type IN,
 *                  *service_ref OUT
 *
 *  Returns       : none
 *
 ******************************************************************************/
static void AVT_GetServiceRefFromSystemState(UMR_AVT_SERVICE_REF *service_ref, UMR_AVT_TRANSPORT_TYPE type)
{
    if(UMR_AVT_TRANSPORT_TYPE_LIVE == type)
    {
        service_ref->original_network_id = f_system_state.transport.live.service.original_network_id;
        service_ref->transport_stream_id = f_system_state.transport.live.service.transport_stream_id;
        service_ref->service_id          = f_system_state.transport.live.service.service_id;
    }
    else if(UMR_AVT_TRANSPORT_TYPE_RB == type)
    {
        service_ref->original_network_id = f_system_state.transport.reviewbuf.service.original_network_id;
        service_ref->transport_stream_id = f_system_state.transport.reviewbuf.service.transport_stream_id;
        service_ref->service_id          = f_system_state.transport.reviewbuf.service.service_id;
    }
    else
    {
        /* MISRA */
    }
}

/*******************************************************************************
 *
 *  Function Name : AVT_SetServiceRefToSystemState
 *  Description   : Sets the service reference onto the AVT system state based
 *                  on the transport type passed in.
 *
 *  Parameters    : type IN,
 *                  *service_ref OUT
 *
 *  Returns       : none
 *
 ******************************************************************************/
static void AVT_SetServiceRefToSystemState(UMR_AVT_SERVICE_REF *service_ref, UMR_AVT_TRANSPORT_TYPE type)
{
    if(UMR_AVT_TRANSPORT_TYPE_LIVE == type)
    {
        f_system_state.transport.live.service.original_network_id = service_ref->original_network_id;
        f_system_state.transport.live.service.transport_stream_id = service_ref->transport_stream_id;
        f_system_state.transport.live.service.service_id          = service_ref->service_id;
    }
    else if(UMR_AVT_TRANSPORT_TYPE_RB == type)
    {
        f_system_state.transport.reviewbuf.service.original_network_id = service_ref->original_network_id;
        f_system_state.transport.reviewbuf.service.transport_stream_id = service_ref->transport_stream_id;
        f_system_state.transport.reviewbuf.service.service_id          = service_ref->service_id;
    }
    else
    {
        /* MISRA */
    }
}

/*******************************************************************************
 *
 *  Function Name : AVT_SetFolderNameInSystemState
 *  Description   : Sets the folder name onto the AVT system state
 *
 *  Parameters    : desc_type IN - descriptor type,
                    desc IN - response descriptor
 *                  folder_name_indx IN - index in the desc structure where the folder name starts
 *                  folder_name_len IN - length of the folder name
 *  Returns       : none
 *
 ******************************************************************************/
static void AVT_SetFolderNameInSystemState(UBYTE desc_type, UBYTE *desc, USHORT folder_name_indx,
                                           UBYTE folder_name_len, UBYTE *folder_name)
{
    memzero_s((void *)folder_name,
            UMR_AVT_MAX_FOLDER_NAME_SIZE);
    strncpy_s((char *)folder_name,
            UMR_AVT_MAX_FOLDER_NAME_SIZE,
            (const char *)(&desc[folder_name_indx]),
            folder_name_len);

    if(folder_name_len > 0) /* Safety null addition. */
    {
        if(UMR_AVT_MAX_FOLDER_NAME_SIZE == folder_name_len)
        {
            folder_name[folder_name_len - 1] = '\0';
        }
        else
        {
            folder_name[folder_name_len] = '\0';
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : AVT_SetUdnInSystemState
 *  Description   : Sets the folder name onto the AVT system state
 *
 *  Parameters    : udn IN - device udn
 *  Returns       : none
 *
 ******************************************************************************/
static void AVT_SetUdnInSystemState(UBYTE *udn)
{
    /* copying folder name */
    memzero_s(f_system_state.transport.cds.udn,
              UMR_AVT_MAX_UDN_SIZE);
    strncpy_s((char *)f_system_state.transport.cds.udn,
              UMR_AVT_MAX_UDN_SIZE,
              (const char *)udn,
              UMR_AVT_MAX_UDN_STR_LEN);
}

/*******************************************************************************
 *
 *  Function Name : AVT_SetExtURIInSystemState
 *  Description   : Sets the External URI in the AVT system state
 *
 *  Parameters    : desc IN - response descriptor,
 *                  folder_name_indx IN - index in the desc structure where the URI starts
 *                  folder_name_len IN - length of the URI
 *  Returns       : none
 *
 ******************************************************************************/
static void AVT_SetExtURIInSystemState(UBYTE *desc, USHORT uri_indx,
                                       USHORT uri_len)
{
    memset((void *)f_system_state.transport.uri.src_uri, 0,
           UMR_AVT_MAX_EXTERNAL_URL_LEN);

    if(uri_len > 0)
    {
        strncpy((char *)f_system_state.transport.uri.src_uri,
                (const char *)(&desc[uri_indx]),
                uri_len);

       /* Safety null addition. */
       if(UMR_AVT_MAX_EXTERNAL_URL_LEN == uri_len)
       {
           f_system_state.transport.uri.src_uri[uri_len - 1] = '\0';
       }
       else
       {
           f_system_state.transport.uri.src_uri[uri_len] = '\0';
       }
    }
}

/*******************************************************************************
 *
 *  Function Name : AVT_UpdateURIMetadataInSystemState
 *  Description   : Updates the current track metadata in system state from f_pending_req
 *
 *  Parameters    : none
 *  Returns       : none
 *
 ******************************************************************************/

static void AVT_UpdateURIMetadataInSystemState()
{
        if(NULL != f_system_state.current_track_metadata)
                {
                            (void)UMR_MEM_POOL_FreeMemory((void *)f_system_state.current_track_metadata);
    }

    if(NULL != f_pending_req)
    {
        f_system_state.current_track_metadata =
                        (DOMString)UMR_STRDUP((const char *)f_pending_req->state_requested.current_track_metadata);
    }
}

/*******************************************************************************
 *
 *  Function Name : AVT_GetServiceRefFromDescriptor
 *  Description   : Gets the service reference from the descriptor pointer passed
 *                  in based on the transport type passed in.
 *
 *  Parameters    : *desc           IN,
 *                  * bytes_parsed  IN/OUT
 *                  *service_ref    OUT
 *
 *  Returns       : none
 *
 ******************************************************************************/
static void AVT_GetServiceRefFromDescriptor(UBYTE* desc, USHORT* bytes_parsed, UMR_AVT_SERVICE_REF* service_ref)
{
    service_ref->original_network_id = RetrieveShortFromDescriptor(desc, bytes_parsed);
    service_ref->transport_stream_id = RetrieveShortFromDescriptor(desc, bytes_parsed);
    service_ref->service_id          = RetrieveShortFromDescriptor(desc, bytes_parsed);
}

/*******************************************************************************
 *
 *  Function Name : AVT_GetExtUriFromSystemState
 *  Description   : Gets the external URI from the system state
 *
 *  Parameters    : *uri - Pointer to the buffer where the URI is copied INTO
 *                         The buffer sise should be atleast UMR_AVT_MAX_EXTERNAL_URL_LEN
 *
 *  Returns       : none
 *
 ******************************************************************************/
static void AVT_GetExtUriFromSystemState(UBYTE *uri)
{
    /* size of the argument uri should be atleast UMR_AVT_MAX_EXTERNAL_URL_LEN */
    strcpy((char *)uri, (char *)f_system_state.transport.uri.src_uri);
}

/*******************************************************************************
 *
 *  Function Name : AVT_GetUriMetadataFromSystemState
 *  Description   : Gets the external URI metadata from the system state
 *
 *  Parameters    : *uri - Pointer where a reference to the current track metadata is stored
 *
 *  Returns       : none
 *
 ******************************************************************************/

static void AVT_GetUriMetadataFromSystemState(DOMString *uri)
{
    /* Get the reference of Metdata doc */
    *uri = f_system_state.current_track_metadata;
}

/*******************************************************************************
 *
 *  Function Name : AVT_SetServiceRefToDescriptor
 *  Description   : Sets the service reference onto the descriptor pointer passed
 *                  in based on the transport type passed in.
 *
 *  Parameters    : *desc           IN/OUT,
 *                  * bytes_parsed  IN/OUT
 *                  service_ref     IN
 *
 *  Returns       : none
 *
 ******************************************************************************/
static void AVT_SetServiceRefToDescriptor(UMR_AVT_SERVICE_REF *service_ref, UBYTE* desc, USHORT* bytes_added)
{
    AddShortToDescriptor(desc, service_ref->original_network_id, bytes_added);
    AddShortToDescriptor(desc, service_ref->transport_stream_id, bytes_added);
    AddShortToDescriptor(desc, service_ref->service_id, bytes_added);
}

/*******************************************************************************
 *
 *  Function Name : AVT_SetPendingRequestParams
 *  Description   : Sets the pending request params when any request is made to
 *                  Engine. This will be overriden when the next request
 *                  is taken up for processing.
 *
 *  Parameters    : *desc           IN/OUT,
 *                  * bytes_parsed  IN/OUT
 *                  service_ref     IN
 *
 *  Returns       : none
 *
 ******************************************************************************/
static void AVT_SetPendingRequestParams(UMR_AVT_PENDING_REQUEST **pending_req,
                                        UMR_AVT_SYSTEM_STATE *action_params,
                                        UMR_AVT_PL_ACTION_REQUEST *action_req,
                                        UMR_EVENT event,
                                        UMR_AVT_PENDING_REQ_STATE req_state)
{
    if(NULL == *pending_req)
    {
        *pending_req = (UMR_AVT_PENDING_REQUEST *)UMR_MEM_POOL_AllocateMemory(sizeof(UMR_AVT_PENDING_REQUEST));
    }
    /* Check made to ensure alloc function returns a valid memory. */
    if(NULL != *pending_req)
    {
        (*pending_req)->action_request = action_req->action_request;
        (*pending_req)->action_result =  action_req->action_result;

        memcpy((void*)((*pending_req)->action_name), (const void*)action_req->action_name, AVT_MAX_ACTION_NAME_LEN);

        (*pending_req)->event           = event;

        (*pending_req)->cookie = action_req->cookie;
        memcpy((void*)(&((*pending_req)->state_requested)), (const void*)action_params, sizeof(UMR_AVT_SYSTEM_STATE));

        (*pending_req)->req_state = req_state;

        UMR_DBG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "AVT_SetPendingRequestParams", \
                                 "memory ALLOCated for pending_req 0x%X", (*pending_req)));

    }
    else
    {
        UMR_DBG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "AVT_SetPendingRequestParams", \
                                 "memory not allocated for pending_req"));
    }
}

/*--------------------------------------------
             UMR_AVT_SendSetCommandToEngine
--------------------------------------------*/
/*!
    \brief
         Will send the SET action command to engine after generating the descriptor as per API spec.
         Event is posted to engine, and on successful post, timer is set for command acceptance response.
         The actual update for SET action will be informed through API_AVT_UpdateStatus. In case of no response
         from engine, timer expires and we generate a fail response to SSM_UPNP
    \param[in]  event
    \param[in]  payload  (data from ssm_upnp with request, response, cookie)
    \return         status
*/
static SYSTEM_STATUS UMR_AVT_SendSetCommandToEngine(UMR_EVENT event, void *payload)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_OK;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_AVT_SendSetCommandToEngine","ENTRY event %d", event));

    switch(event)
    {
        case UMR_EV_AVT_ACTION_SET_TRANSPORT_URI:
            l_status = UMR_AVT_ActionSetTransportUri(event, payload);
        break;

        case UMR_EV_AVT_ACTION_STOP:
            l_status = UMR_AVT_ActionStop(event, payload);
        break;

        case UMR_EV_AVT_ACTION_PLAY_SPEED:
        case UMR_EV_AVT_ACTION_X_DLNA_PS:
            l_status = UMR_AVT_ActionPlaySpeed(event, payload);
        break;

        case UMR_EV_AVT_ACTION_SEEK:
            l_status = UMR_AVT_ActionSeek(event, payload);
        break;

        case UMR_EV_AVT_ACTION_PAUSE:
            l_status = UMR_AVT_ActionPause(event, payload);
        break;

        /* CQ 1279319 */
        case UMR_EV_AVT_ACTION_GET_POSITION_INFO:
            l_status = UMR_AVT_ActionGetPositionInfo(event, payload);
        break;

        /* CQ 1460564*/
        case UMR_EV_AVT_ACTION_GET_MEDIA_INFO:
        case UMR_EV_AVT_ACTION_GET_MEDIA_INFO_EXT:
            l_status = UMR_AVT_ActionGetMediaInfo(event, payload);
        break;

        default:
            l_status = SYSTEM_STATUS_NOT_OK;
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"UMR_AVT_SendSetCommandToEngine","Invalid Event"));
        break;
    }

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_AVT_SendSetCommandToEngine","EXIT l_status %d",l_status));
    return l_status;
}

/*--------------------------------------------
             UMR_AVT_ProcessPendingAction
--------------------------------------------*/
/*!
    \brief
        Process any pending SET action.
        NOTE: this is valid only for SET action since we are serializing in CORE to make sure engine gets only
        one command at a time
        We pop from AVT Q if any event exists in Q and process it.
    param [in]
    param[out]
    return status
*/
static SYSTEM_STATUS UMR_AVT_ProcessPendingAction(void)
{
    UMR_EVENT_QUEUE_PL* pload = NULL;
    UMR_MESSAGE umr_msg = {UMR_EV_INVALID, NULL, NULL, 0};
    SYSTEM_STATUS l_status = SYSTEM_STATUS_NOT_OK;
    ULONG ret_val = SYSTEM_STATUS_OK;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_AVT_ProcessPendingAction","Entry"));
    if (UMR_AVT_ISQEmpty()) /*Q empty*/
    {
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_AVT_ProcessPendingAction", \
                   "No Pending SET action. Return OK"));
        l_status = SYSTEM_STATUS_OK;
    }
    else
    {
        /*Pop event from Q and send to Engine*/
        l_status = UMR_RemoveElemFromQ(&f_avtqFront, &f_avtqEnd, (void **)&pload, &f_avtqCount);

        if ((l_status == SYSTEM_STATUS_OK) && (pload != NULL))
        {
            ret_val = UMR_AVT_SendSetCommandToEngine(pload->event, pload->payload);
            /* Free action request memory and UMR_EVENT_QUEUE_PL memory anyway. */
            if (!SYSTEM_STATUS_IS_OK(UMR_MEM_POOL_FreeMemory((void *)(pload->payload))))
            {
                UMR_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE, "UMR_AVT_ProcessPendingAction","Could not free payload. (Payload in elem from Q)"));
            }
            else
            {
                pload->payload = NULL;
            }

            if (!SYSTEM_STATUS_IS_OK(UMR_MEM_POOL_FreeMemory((void *)pload)))
            {
                UMR_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE, "UMR_AVT_ProcessPendingAction","Could not free pload .(Element pooped from Q)"));
            }
            else
            {
                pload = NULL;
            }
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE, "UMR_AVT_ProcessPendingAction", \
                                    "Unable to get element. Q EMPTY ?"));
            l_status = SYSTEM_STATUS_NOT_OK;
        }
    }

    /* Posting an EVENT to Engine failed, so triggering the posting of
     *   Next pending action in the Queue to Engine. */
    if(((SYSTEM_STATUS_OK != ret_val) || (SYSTEM_STATUS_OK != l_status)) &&
                            (FALSE == UMR_AVT_ISQEmpty()))
    {
        umr_msg.event = UMR_EV_AVT_PEND_ACTION_TRIGGER;
        umr_msg.handler = (UMR_MESSAGE_HANDLER_CB)UMR_AVT_PendingActionHandler;
        umr_msg.payload = NULL;

        umr_msg.umr_msg_size = sizeof(UMR_MESSAGE);
        /* Posting message to UMR Task */

        l_status = UMR_PostEvent(&umr_msg);
        if(SYSTEM_STATUS_OK != l_status)
        {
            /* NOTE: If this post fails, action payloads could be pending in the Queue.
             *       Nothing can be done about it here.*/
            /*Case should not happen. If msg post fails, somethng seriously wrong.
            But we cannot keep SSM UPNP blocked waiting for response permanently as timer expiry indicates SET response is not coming.
            Try once more. Calling UMR_AVT_PeningActionHandler directly will become recursive. So post once more. If it stikl fails,
            it is a serious system error from which we cannot recover*/
            if (!SYSTEM_STATUS_IS_OK(UMR_PostEvent(&umr_msg)))
            {
                UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_ProcessPendingAction", \
                    "FAILED to send TRIGGER event second time. SERIOUS SYSTEM ERROR. No recovery..."));
            }
        }
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_AVT_ProcessPendingAction","Exit l_status %d", l_status));
    return l_status;
}


/*--------------------------------------------
             UMR_AVT_GenerateSetActionResponse
--------------------------------------------*/
/*!
    \brief
         Response generation handler for SET Actions.
         Generates XML success/error response. This response only indicates that the command was accepted for processing
         by EPGE. Actual status will be through status updates and they will be notified through lastChange variable update.

    \param[in]  payload
    \param[in]  l_action_status  action status to generate error
    \return         status
*/

SYSTEM_STATUS UMR_AVT_GenerateSetActionResponse(void *payload, ULONG l_action_code)
{
    UMR_AVT_PL_ACTION_REQUEST    *avt_payload = NULL;
    SYSTEMUTIL_XML_Element_t l_response_element = NULL;
    SYSTEM_STATUS l_status = SYSTEM_STATUS_NOT_OK;
    const char l_token[] = "u:";
    char *l_action_name = NULL;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_AVT_GenerateSetActionResponse", \
            "l_action_code %lu", l_action_code));

    if (payload != NULL)
    {
        avt_payload = (UMR_AVT_PL_ACTION_REQUEST *)payload;
        l_action_name = UMR_MEM_POOL_AllocateMemory(256U);
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_GenerateSetActionResponse", \
                                            "ERROR: FATAL: Invalid input payload !!"));
    }

    if ((avt_payload != NULL) && (avt_payload->action_name != NULL) &&
                (avt_payload->action_result != NULL) && (l_action_name != NULL))
    {
        (void)strcpy(l_action_name, l_token);
        (void)strcat(l_action_name, (const char *)avt_payload->action_name);
        (void)strcat(l_action_name, "Response");
        if (!SYSTEM_STATUS_IS_OK(UMR_XML_RCS_AppendNewChildElementNS(avt_payload->action_result,
                                                                      (const DOMString)l_action_name,
                                                                      (const DOMString)"xmlns:u",
                                                                      (const DOMString)NSURI_UPNP_AVT_V2,
                                                                      &l_response_element)))
        {
             UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_AVT_GenerateSetActionResponse", \
                                    "ERROR: FATAL: Unable to create response element"));
        }
        else
        {
             /*Notify ssm*/
             l_status = UMR_AVT_SetResponseToSsm(avt_payload->action_request,
                                             avt_payload->action_result,
                                             avt_payload->cookie,
                                             (const char *)avt_payload->action_name,
                                             l_action_code);
        }
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_AVT_GenerateSetActionResponse", \
                            "ERROR: FATAL: Invalid payload or memory allocation failed !!"));
    }

    if (NULL != l_action_name)
    {
        (void)UMR_MEM_POOL_FreeMemory((void*)l_action_name);
        l_action_name = NULL;
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_AVT_GenerateSetActionResponse", "Exit l_status %d", l_status));
    return l_status;
}

static BOOL CompareServiceReference(UMR_AVT_SERVICE_REF* serv1, UMR_AVT_SERVICE_REF*serv2)
{
    BOOL ret_val = FALSE;

    if((serv1->original_network_id == serv2->original_network_id)&&
        (serv1->transport_stream_id == serv2->transport_stream_id)&&
        (serv1->service_id==serv2->service_id))
    {
        ret_val = TRUE;
    }

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : AddFolderNameToDescriptor
 *  Description   : Adds the folder name property to the descriptor
 *
 *  Parameters    : file [IN]- Structure containing the folder name
 *                  desc[OUT] - Pointer to the desc where the folder name is added
 *                  bytes_added[IN/OUT] - No. of bytes in the desc processed
 *  Returns       : none
 *
 ******************************************************************************/
static void AddFolderNameToDescriptor(UMR_AVT_TRANSPORT_RECORD file,
                                      UBYTE *desc,
                                      USHORT* bytes_added)
{
    UBYTE size;

    size = strlen((const char *)file.folder_name);
    AddByteToDescriptor(desc, size, bytes_added);
    memcpy((void *)(&(desc[*bytes_added])), (const void *)file.folder_name, size);
    (*bytes_added)+= size;
}

/*******************************************************************************
 *
 *  Function Name : AddUdnInfoToDescriptor
 *  Description   : Adds the UDN info to the descriptor
 *
 *  Parameters    : cds [IN]- Structure containing the UDN info
 *                  desc[OUT] - Pointer to the desc where the UDN info added
 *                  bytes_added[IN/OUT] - No. of bytes in the desc processed
 *  Returns       : none
 *
 ******************************************************************************/
static void AddUdnInfoToDescriptor(UMR_AVT_TRANSPORT_RECORD_HOME_NETWORK cds,
                                      UBYTE *desc,
                                      USHORT* bytes_added)
{
    UBYTE size;

    size = strnlen_s((const char *)cds.udn, UMR_AVT_MAX_UDN_STR_LEN);
    AddByteToDescriptor(desc, size, bytes_added);
    memcpy_s((void *)(&(desc[*bytes_added])),UMR_AVT_MAX_UDN_STR_LEN,(const void *)cds.udn, size);
    (*bytes_added)+= size;

    AddFolderNameToDescriptor(cds.file, desc, bytes_added);
}

/*******************************************************************************
 *
 *  Function Name : AddFolderNameToDescriptor
 *  Description   : Adds the folder name property to the descriptor
 *
 *  Parameters    : file [IN]- Structure containing the folder name
 *                  desc[OUT] - Pointer to the desc where the folder name is added
 *                  bytes_added[IN/OUT] - No. of bytes in the desc processed
 *  Returns       : none
 *
 ******************************************************************************/

static void AddStringToDescriptor(char *str,
                                  UBYTE *desc,
                                  USHORT* bytes_added)
{
    USHORT size;

    size = strlen((const char *)str);
    AddShortToDescriptor(desc, size, bytes_added);
    memcpy((void *)(&(desc[*bytes_added])), (const void *)str, size);
    (*bytes_added)+= size;
}


/*******************************************************************************
 *
 *  Function Name : AddMetadataToDescriptor
 *  Description   : Adds the current track metadata properties to the descriptor
 *
 *  Parameters    : str [IN]- Pointer to the CurrentTrackMetadata string from request
 *                  desc[OUT] - Pointer to the desc where the folder name is added
 *                  bytes_added[IN/OUT] - No. of bytes in the desc processed
 *  Returns       : none
 *
 ******************************************************************************/

static void AddMetadataToDescriptor(DOMString str,
                                    UBYTE *desc,
                                    USHORT* bytes_added)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Document_t doc = NULL;
    SYSTEMUTIL_XML_Element_t ele = NULL;
    DOMString title_string = NULL;
    DOMString class_string = NULL;
    const DOMString protocol_string = NULL;
    USHORT title_len = 0, class_len = 0, protocol_len = 0;
    UBYTE no_of_props = 0;
    UBYTE *temp = NULL;

    status = SYSTEMUTIL_XML_ParseBuffer((const uint8_t *)str,
                   &doc,
                   g_umr_xml_ctx);

    /* Update the number of properies*/
    temp = &desc[*bytes_added];
    (*bytes_added)+=1; /* Increment size of no. of props */

    if(status == SYSTEMUTIL_STATUS_OK)
    {
        title_string = UMR_AVT_GetMetadataValue(doc, "dc:title");
        class_string = UMR_AVT_GetMetadataValue(doc, "upnp:class");

        if(NULL != title_string)
        {
            title_len = strlen((char *)title_string);
        }
        if(NULL != class_string)
        {
            class_len = strlen((char *)class_string);
        }


        ele = SYSTEMUTIL_XML_Document_getElementById(doc, (DOMString)"res");
        if(NULL != ele)
        {
            protocol_string = SYSTEMUTIL_XML_Element_getAttribute(ele, (DOMString)"protocolInfo");
        }

        if(NULL != protocol_string)
        {
            protocol_len = strlen((char *)protocol_string);
        }

        if(COMMAND_DESC_MAX_SIZE > ((*bytes_added) + title_len + class_len + protocol_len +
            (UMR_AVT_EXTERNAL_PLAY_NUM_METADATA_PROPS * UMR_AVT_EXTERNAL_PLAY_METADATA_PROP_LEN)))

        {
            /* Write the content title */
            if(0 != title_len)
            {
                AddByteToDescriptor(desc, UMR_AVT_PROP_DC_TITLE, bytes_added);
                AddStringToDescriptor((char *)title_string, desc, bytes_added);
                no_of_props++;
            }
            /* Write the UPnP Class */
            if(0 != class_len)
            {
                AddByteToDescriptor(desc, UMR_AVT_PROP_UPNP_CLASS, bytes_added);
                AddStringToDescriptor((char *)class_string, desc, bytes_added);
                no_of_props++;
            }

            /* Write the Protocol info */
            if(0 != protocol_len)
            {
                AddByteToDescriptor(desc, UMR_AVT_PROP_RES_PROTOCOL_INFO, bytes_added);
                AddStringToDescriptor((char *)protocol_string, desc, bytes_added);
                no_of_props++;
            }
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AddMetadataToDescriptor",
                     "Descriptor buffer not enough to hold the data"));
        }

        if(NULL != title_string)
        {
            UMR_MEM_POOL_FreeMemory((void *)title_string);
        }
        if(NULL != class_string)
        {
            UMR_MEM_POOL_FreeMemory((void *)class_string);
        }

        SYSTEMUTIL_XML_Document_free(doc);
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "AddMetadataToDescriptor",
                 "SYSTEMUTIL_XML_ParseBuffer failed with status = %u",status));
    }

    *temp = no_of_props;
}

/*******************************************************************************
 *
 *  Function Name : UMR_AVT_ClearCurrentTrackMetadata
 *  Description   : clears the current track metadata from the f_pending_req and release the memory
 *
 *  Parameters    : None
 *  Returns       : none
 *
 ******************************************************************************/

static void UMR_AVT_ClearCurrentTrackMetadata()
{
   DOMString current_metadata = NULL;

    /* If metadata string is cached, free here */
    if(f_pending_req != NULL)
    {
        current_metadata = f_pending_req->state_requested.current_track_metadata;
        if(NULL != current_metadata)
        {
           UMR_MEM_POOL_FreeMemory(current_metadata);
           f_pending_req->state_requested.current_track_metadata = current_metadata = NULL;
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : UMR_AVT_GetMetadataValue
 *  Description   : Parses the input doc and returns a copy of the value of the property
 *                  node requested.
 *                  Buffer for the metadata value shall be allocated inside the function so the
 *                  caller is expected to free the buffer
 *
 *  Parameters    : doc [IN]- Doc pointer pointing to the CurrentTrackMetadata node from request
 *                  item[IN] - Node name for which the value is requested
 *  Returns       : DOMString - Pointer to the node value
 *
 ******************************************************************************/
static DOMString UMR_AVT_GetMetadataValue(SYSTEMUTIL_XML_Document_t doc,const char *item )
{
    SYSTEMUTIL_XML_NodeList_t nodeList = NULL;
    SYSTEMUTIL_XML_Node_t textNode = NULL;
    SYSTEMUTIL_XML_Node_t tmpNode = NULL;
    DOMString ret = NULL;

    nodeList = SYSTEMUTIL_XML_Document_getElementsByTagName( doc, (DOMString)item );
    if( nodeList == NULL )
    {
        return NULL;
    }

    if( ( tmpNode = SYSTEMUTIL_XML_NodeList_item( nodeList, 0 ) ) == NULL )
    {
        SYSTEMUTIL_XML_NodeList_free( nodeList );
        return NULL;
    }

    textNode = SYSTEMUTIL_XML_Node_getFirstChild( tmpNode );

    ret = (DOMString)UMR_STRDUP((char *)SYSTEMUTIL_XML_Node_getNodeValue(textNode));
    if( !ret )
    {
        SYSTEMUTIL_XML_NodeList_free( nodeList );
        return NULL;
    }

    SYSTEMUTIL_XML_NodeList_free( nodeList );

    return ret;
}

/*--------------------------------------------
        UMR_AVT_ISQEmpty
--------------------------------------------*/
/*!
    \brief
        Check if AVT Q is empty
    \param[in] void
    \param[out]
    \return bool
*/
static BOOL UMR_AVT_ISQEmpty(void)
{
    return (BOOL)(f_avtqCount == 0);
}

/*--------------------------------------------
            UMR_AVT_ISQFull
--------------------------------------------*/
/*!
    \brief
        Check if AVT Q is full
    \param[in] void
    \param[out]
    \return bool
 */
static BOOL UMR_AVT_ISQFull(void)
{
    return (BOOL)(f_avtqCount >= AVT_MAX_PEND_ACTIONS_Q_COUNT);
}

/*--------------------------------------------
			 UMR_AVT_GetErrorFromCode
--------------------------------------------*/
/*!
	\brief
		 Get error string from error code
	\param[in] 	error_code
	\paramout] 	error string
	\return 		status
*/
char *UMR_AVT_GetErrorFromCode(const ULONG error_code)
{
    char *rval = "Unknown";

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_AVT_GetErrorFromCode", \
                    "error_code = 0x%X", error_code));
    switch(error_code)
    {
        case AVT_ERR_NONE:
            rval = "Success";
            break;

        case AVT_ERR_INVALID_ACTION:
            rval = "Invalid action";
            break;

        case AVT_ERR_ACTION_FAILED:
            rval = "Action failed";
            break;

        case AVT_ERR_CONTENT_NOT_FOUND:
            rval = "Resource not found";
            break;

        case AVT_ERR_TRANSPORT_LOCKED:
            rval = "Transport is locked";
            break;

        case AVT_ERR_SEEK_MODE_NOT_SUPPORTED:
            rval = "Seek mode not supported";
            break;

        case AVT_ERR_ILLEGAL_SEEK_TARGET:
            rval = "Illegal seek target";
            break;

        case AVT_ERR_PLAY_SPEED_NOT_SUPPORTED:
            rval = "Play speed not supported";
            break;

        case AVT_ERR_INVALID_INSTANCE_ID:
            rval = "Invalid InstanceID";
            break;

        case AVT_ERR_CA_FAILURE:
            rval = "Conditional access failure";
            break;

        case AVT_ERR_CONTENT_EXPIRED:
            rval = "Expired content";
            break;

        case AVT_ERR_NON_ALLOWED_USE:
            rval = "Non allowed use";
            break;

        case AVT_ERR_TRANSITION_NOT_AVAILABLE:
            rval = "Transition not available";
            break;

        case AVT_ERR_INFO_NOT_AVAILABLE:
            rval = "Info not available";
            break;

        case AVT_ERR_SYSTEM_BUSY:
            rval = "System is Busy";
            break;

        case AVT_ERR_SERVER_NOT_AVAILABLE:
            rval = "Server not available";
            break;

        case AVT_ERR_SERVER_NOT_REACHABLE:
            rval = "Server not reachable";
            break;

        case AVT_ERR_CARD_NOT_CONFIGURED:
            rval = "Card Not Configured";
            break;

        default:
            break;
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_AVT_GetErrorFromCode", \
                        "rval = %s", rval));
    return rval;
}

/***************************************************************************************
 * Function Name: IsSystemInPauseState
 * Description  : check whether system is in paused state or playing state
 *
 * parameter    : [out] speed => current speed of the content playing
 * return       : TRUE/FALSE
 ***************************************************************************************/
BOOL IsSystemInPauseState(LONG *speed)
{
    BOOL is_paused = FALSE;

    /* get system speed */
    *speed = f_system_state.speed;

    if((LONG)0 == *speed)
    {
        /* system is in pasued state */
        is_paused = TRUE;
    }

    return(is_paused);
}

/*--------------------------------------------
			 ResetPendingFlag
--------------------------------------------*/
/*!
	\brief
		 Used ONLY for Unit testing.
	\param[in] 	none
	\paramout] 	none
	\return 		none
*/
void ResetPendingFlag(void)
{
    f_avt_pending_set_action_response = FALSE;
}

/*******************************************************************************
 *  Function Name : UMR_ConvertEncTypeDVBToUTF8
 *  Description   : Function to convert the DVB string to UTF8 string
 *
 *  Parameters    : [out] dest_string => Output string, UTF8 formatted
 *                  [in]src_string => Input string, this will be of any encode type with DVB prefix
 *                  [in]src_length => src length
 *                  [in]dest_buffer_len => String length of input string
 *  Changes       :
 *  Returns       : Status OK --    Conversion to UTF8 Success
 *                 :Status NOT-OK -- Conversion to UTF8 not Done. Src string will be copied to dest_string
 ******************************************************************************/
STATUS UMR_ConvertEncTypeDVBToUTF8(UBYTE* dest_string, UBYTE* src_string, USHORT src_length, USHORT dest_buffer_len)
{
    STATUS return_status=NOT_OK;
    SYSTEMSTRING_Encoding encoding_type = SYSTEMSTRING_ENCODING_DVB;
    ULONG string_length =0;
    UBYTE prefix_length = 0;
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;
    SYSTEMSTRING_Handle sys_string_hdl;

    if (src_string != NULL)
    {
        if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_CreateLong(src_string,
                                     src_length,
                                     encoding_type,
                                     SYSTEMLANG_ISO639_any,
                                     true,
                                     &sys_string_hdl))
        {
             UMR_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__," SYSTEMSTRING_CreateLong failed "));
        }
        else
        {
            /* Find the encoding type using the System String (using DVB) and use that encode type
             * for creating new SystemString specific to new encode type
             */
            status = SYSTEMSTRING_GetEncoding(sys_string_hdl, &encoding_type);
            status = SYSTEMSTRING_GetPrefixLength(sys_string_hdl,&prefix_length);

            if(prefix_length)
            {
                src_string += prefix_length; /* Skip the DVB Prefix */
                src_length -= prefix_length; /* CQ1734231*/
            }
            status = SYSTEMSTRING_Destroy(sys_string_hdl);

            if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_CreateLong(src_string,
                                         src_length,
                                         encoding_type,
                                         SYSTEMLANG_ISO639_any,
                                         true,
                                         &sys_string_hdl))
            {
                 UMR_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__," SYSTEMSTRING_CreateLong failed "));
            }
            else
            {
                status  = SYSTEMSTRING_GetBytes(sys_string_hdl,
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    dest_buffer_len,
                                    (uint32_t *)&string_length,
                                    dest_string);
                if(SYSTEMSTRING_STATUS_OK == status )
                {
                    return_status = OK;
                }
                else
                {
                    UMR_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__," SystemString GetBytes Failed"));
                }

                SYSTEMSTRING_Destroy(sys_string_hdl);
            }
        }
    }

    return return_status;
}


