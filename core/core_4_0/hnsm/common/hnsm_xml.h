/*
    Copyright (c) NDS Limited 2013

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef __HNSM_XML_H__ /* __HNSM_XML_H__ */
#define __HNSM_XML_H__

typedef enum SYSTEMJOB_TYPE_TAG
{
    SYSTEMJOB_TYPE_UNDEF = 0,
    SYSTEMJOB_TYPE_PLAY_TO_HTTP,
    SYSTEMJOB_TYPE_LIVE_TO_HTTP,
    SYSTEMJOB_TYPE_LAST
} SYSTEMJOB_Type;

typedef enum HNSM_XML_ActionType_{

    HNSM_XML_ActionTypeUndef = 0,
    HNSM_XML_ActionType_CM_PrepareForConnection,
    HNSM_XML_ActionType_CM_ConnectionComplete,
    HNSM_XML_ActionType_AVT_SetNextAVTransportURI,
    HNSM_XML_ActionType_AVT_SetAVTransportURI,
    HNSM_XML_ActionType_AVT_Play,
    HNSM_XML_ActionType_AVT_Seek,
    HNSM_XML_ActionType_AVT_Stop,
    HNSM_XML_ActionType_AVT_GetPlaybackInfo,
    HNSM_XML_ActionType_AVT_SetPosition,
    HNSM_XML_ActionType_AVT_GetSpeed,
    HNSM_XML_ActionType_AVT_Pause,
    HNSM_XML_ActionType_AVT_GetDurationInfo,
    HNSM_XML_ActionType_AVT_SetDisplayTarget,
    HNSM_XML_ActionType_AVT_SetKeepAlive,
    HNSM_XML_ActionType_BMS_GetServiceListUpdate,
    HNSM_XML_ActionType_AVT_StartRB,
    HNSM_XML_ActionType_AVT_GetPosition,
    HNSM_XML_ActionTypeLast

}HNSM_XML_ActionType;

#define IS_XML_ACTIONTYPE_VALID(action) ( ((action > HNSM_XML_ActionTypeUndef) || (action < HNSM_XML_ActionTypeLast)) ? TRUE: FALSE)


/** @brief  Values describing the transport state enum values*/
typedef enum E_HNSM_XML_TRANSPORT_STATE_
{
    E_HNSM_XML_TRANSPORT_STATE_UNDEF,
    E_HNSM_XML_TRANSPORT_STATE_STOPPED,
    E_HNSM_XML_TRANSPORT_STATE_PLAYING,
    E_HNSM_XML_TRANSPORT_STATE_TRANSITIONING,
    E_HNSM_XML_TRANSPORT_STATE_PAUSED_PLAYBACK,
    E_HNSM_XML_TRANSPORT_STATE_PAUSED_RECORDING,
    E_HNSM_XML_TRANSPORT_STATE_RECORDING,
    E_HNSM_XML_TRANSPORT_STATE_NO_MEDIA_PRESENT,
    E_HNSM_XML_TRANSPORT_STATE_LAST

}E_HNSM_XML_TRANSPORT_STATE;

typedef enum E_HNSM_XML_RB_STATUS_
{
    E_HNSM_XML_RB_STATUS_UNDEF,
    E_HNSM_XML_RB_STATUS_STARTED,
    E_HNSM_XML_RB_STATUS_STOPPED,
    E_HNSM_XML_RB_STATUS_LAST
}E_HNSM_XML_RB_STATUS;

#define IS_XML_TRANSPORT_STATE_VALID(state) ( ((state > E_HNSM_XML_TRANSPORT_STATE_UNDEF) || (state < E_HNSM_XML_TRANSPORT_STATE_LAST)) ? TRUE: FALSE)

/** @brief  Values describing the transport state enum values*/
typedef enum E_HNSM_XML_BMS_DEVICE_STATUS
{
    E_HNSM_XML_BMS_DEVICE_STATUS_UNDEF,
    E_HNSM_XML_BMS_DEVICE_STATUS_NOT_READY,
    E_HNSM_XML_BMS_DEVICE_STATUS_READY,
    E_HNSM_XML_BMS_DEVICE_STATUS_LAST

}E_HNSM_XML_BMS_DEVICE_STATUS;

#define HNSM_XML_SPEED_STR_SIZE 10U
#define HNSM_XML_POSITION_STR_SIZE 15U
#define HNSM_XML_MAX_PROP_NUM   20U /*max properties per system object*/

#define HNSM_XML_DECIMAL_FRACTION "%"PRId32"/%"PRIu32
#define HNSM_XML_64_HI_LOW "[%"PRId32":%"PRIu32"]"
#define HNSM_XML_2_INTS "%"PRId32":%"PRId32
#define HNSM_XML_STATE_VARIABLE_LAST_CHANGE             "LastChange"
#define HNSM_XML_BMS_SERVICE_TEMPLATE   "urn:schemas-upnp-org:service:BasicManagement:1"
#define HNSM_XML_AVT_SERVICE_TEMPLATE   "urn:schemas-upnp-org:service:AVTransport:2"

#define HNSM_XML_CM_SERVICE_TEMPLATE     "urn:schemas-upnp-org:service:ConnectionManager:2"

#define HNSM_XML_SPEED_STR_SIZE 10U

#define HNSM_XML_STATE_VARIABLE_TRANSPORT_STATE         "TransportState"
#define HNSM_XML_STATE_VARIABLE_TRANSPORT_STATUS            "TransportStatus"
#define HNSM_XML_STATE_VARIABLE_TRANSPORT_PLAY_SPEED        "TransportPlaySpeed"
#define HNSM_XML_STATE_VARIABLE_NDS_NEW_PSI                   "X_CISCO_NewPSI"
#define HNSM_XML_STATE_VARIABLE_LICENSE_DATA_UPDATE     "X_CISCO_PVR_DRMData"
#define HNSM_XML_STATE_VARIABLE_EIT_PF_DATA_UPDATE      "X_CISCO_EIT_PF_Data"
#define HNSM_XML_STATE_VARIABLE_SIGNAL_STATUS           "X_CISCO_SignalStatus"
#define HNSM_XML_STATE_VARIABLE_CADRM_STATUS            "X_CISCO_CA_DRM_ERROR"
#define HNSM_XML_STATE_VARIABLE_CADRM_FINGER_PRINT            "X_CISCO_CA_DRM_FINGER_PRINT"
#define HNSM_XML_STATE_VARIABLE_GET_SERVICE_LIST_UPDATE        "X_CISCO_GetServiceListUpdate"
#define HNSM_XML_STATE_VARIABLE_RB_STATUS               "X_CISCO_RB_Status"
#define HNSM_XML_STATE_VARIABLE_PR_RATING               "X_CISCO_PR_Rating"

/** @brief  Values describing the transportStatus values*/

#define HNSM_XML_STATUS_STR_OK                              "OK"
#define HNSM_XML_STATUS_STR_ERROR_OCCURED                   "ERROR_OCCURRED"
#define HNSM_XML_STATUS_STR_SET_SPEED_ERROR                 "X_NDSSETSPEED_ERROR"
#define HNSM_XML_STATUS_STR_UNSUPPORTED_SPEED               "X_NDSUNSUPPORTED_SPEED"
#define HNSM_XML_STATUS_STR_POSITION_OUT_OF_BOUNDS          "X_NDSPOSITION_OUT_OF_BOUNDS"
#define HNSM_XML_STATUS_STR_NEW_SCALE                       "X_NDSNEW_SCALE"
#define HNSM_XML_STATUS_STR_COMMUNICATION_ERROR             "X_NDSCOMM_ERROR"
#define HNSM_XML_STATUS_STR_WRITE_DELAY_ERROR               "X_SYNAMEDIA_WRITE_DELAY_ERROR"


#define HNSM_XML_TRANSPORT_STATE_STOPPED                "STOPPED"
#define HNSM_XML_TRANSPORT_STATE_PLAYING                "PLAYING"
#define HNSM_XML_TRANSPORT_STATE_TRANSITIONING       "TRANSITIONING"
#define HNSM_XML_TRANSPORT_STATE_PAUSED_PLAYBACK        "PAUSED_PLAYBACK"
#define HNSM_XML_TRANSPORT_STATE_PAUSED_RECORDING   "PAUSED_RECORDING"
#define HNSM_XML_TRANSPORT_STATE_RECORDING          "RECORDING"
#define HNSM_XML_TRANSPORT_STATE_NO_MEDIA_PRESENT   "NO_MEDIA_PRESENT"

#define HNSM_XML_RB_STATUS_STARTED                "RB_STARTED"
#define HNSM_XML_RB_STATUS_STOPPED                "RB_STOPPED"

#define HNSM_XML_CM_REMOTE_PROTOCOL_INFO             "RemoteProtocolInfo"
#define HNSM_XML_CM_PEER_CONNECTION_MANAGER          "PeerConnectionManager"
#define HNSM_XML_CM_PEER_CONNECTION_ID               "PeerConnectionID"
#define HNSM_XML_CM_DIRECTION                        "Direction"
#define HNSM_XML_CM_CONNECTION_ID                    "ConnectionID"

#define HNSM_XML_AV_TRANSPORT_ID              "AVTransportID"
#define HNSM_XML_AVT_CURRENT_URI              "CurrentURI"
#define HNSM_XML_AVT_NEXT_URI                 "NextURI"
#define HNSM_XML_AVT_CURRENT_URI_METADATA     "CurrentURIMetaData"
#define HNSM_XML_AVT_NEXT_URI_METADATA        "NextURIMetaData"
#define HNSM_XML_AVT_SPEED                    "Speed"
#define HNSM_XML_AVT_POSITION                 "Position"
#define HNSM_XML_AVT_DURATION                 "Duration"
#define HNSM_XML_AVT_DRM_META                 "DRM_meta"
#define HNSM_XML_AVT_HNSM_META                "HNSM_meta"

#define HNSM_XML_BMS_DEVICE_STATUS      "DeviceStatus"

#define HNSM_XML_RCS_ID                       "RcsID"

#define HNSM_XML_INSTANCE_ID                  "InstanceID"

#define HNSM_XML_ATTR_NS_NAME_STR             "xmlns:u"

#define HNSM_XML_INSTANCE_ID_VAL              "val"

#define HNSM_XML_URI_TAG                      "URI_tag"
#define HNSM_XML_REMOTE_JOB_TYPE              "remote_job_type"
#define HNSM_XML_VGDRM_TAG                    "VGDRM_tag"

#define HNSM_XML_SIGNAL_STATE_LOCKED          "Signal Locked"
#define HNSM_XML_SIGNAL_STATE_UNLOCKED        "Signal Unlocked"
#define HNSM_XML_AVT_KEEP_ALIVE               "KeepAlive"

#define HNSM_XML_BMS_SERVICE_LIST_UPDATE            "ServiceListUpdate"

typedef struct HNSM_XML_CM_Prepare_Param_{
    UBYTE*   remoteProtocolInfo;
    UBYTE    PeerConnectionManager[HNSM_UPNP_DEVICE_UDN_LEN];
    LONG     PeerConnectionID;
    UBYTE*   Direction;
}HNSM_XML_CM_Prepare_Param;


typedef struct HNSM_XML_CM_Comp_Param_{
    LONG ConnectionID;
}HNSM_XML_CM_Comp_Param;

typedef struct  HNSM_XML_AVT_URIMetaData_
{
    ULONG        URI_tag;
    ULONG        vgdrm_tag;

    struct
    {
        SYSTEMJOB_Type job_type;
        /*union of job specific parameters cud be added here*/
    }job_params;
}HNSM_XML_AVT_URIMetaData;

typedef struct HNSM_XML_AVT_URI_Param_{
    BYTE*           URI;
    HNSM_XML_AVT_URIMetaData URIMetaData;
}HNSM_XML_AVT_URI_Param;

typedef struct HNSM_XML_AVT_Play_Param_{
    LONG         Speed;
    UBYTE        Origin;
    LONG         Position;
}HNSM_XML_AVT_Play_Param;

typedef struct HNSM_XML_AVT_KeepAlive_Param_ {
    ULONG keep_alive_type;
} HNSM_XML_AVT_KeepAlive_Param;

typedef struct HNSM_XML_BMS_ServiceListUpdate_Param_
{
    ULONG service_list_update_id;
}HNSM_XML_BMS_ServiceListUpdate_Param;

typedef struct HNSM_XML_Action_
{
    HNSM_XML_ActionType action_type;
    ULONG cookie;
    LONG InstanceID;
    union
    {
        HNSM_XML_CM_Prepare_Param            cm_prepare;
        HNSM_XML_CM_Comp_Param               cm_comp;
        HNSM_XML_AVT_URI_Param                 avt_url;
        HNSM_XML_AVT_Play_Param                play;
        HNSM_XML_AVT_KeepAlive_Param         keep_alive;
        HNSM_XML_BMS_ServiceListUpdate_Param    service_list_update;
    } params;

}HNSM_XML_Action;

typedef struct HNSM_XML_CM_Prepare_Res_{
    LONG          ConnectionID;
    LONG          AVTransportID;
    LONG          RcsID;
}HNSM_XML_CM_Prepare_Res;

typedef struct HNSM_XML_AVT_PLAY_Res_{
    LONG       position;
    LONG       duration;
} HNSM_XML_AVT_PLAY_Res;

typedef struct HNSM_XML_Results_
{
    HNSM_XML_ActionType                     action_type;
    union
    {
        HNSM_XML_CM_Prepare_Res             cm_prepare_res;
        HNSM_SERVICE_LIST_UPDATE_INFO    serviceListUpdate;
        HNSM_XML_AVT_PLAY_Res                 avt_play_res;
    }params;

}HNSM_XML_Results;

/*======VARIABLE states===== */
/* number of state variables that can be notified simultaneously ).
 */
#define MAX_STATE_VARIABLES_NOTIFIED    3u

typedef enum E_HNSM_XML_VariableType_{
    E_HNSM_XML_VariableTypeUndef = 0,
    E_HNSM_XML_VariableType_AVT_TransportState,
    E_HNSM_XML_VariableType_AVT_NewPSI,
    E_HNSM_XML_VariableType_AVT_NewEIT,
    E_HNSM_XML_VariableType_AVT_LastPositionChange,
    E_HNSM_XML_VariableType_AVT_TransportStatus,
    E_HNSM_XML_VariableType_AVT_TransportPlaySpeed,
    E_HNSM_XML_VariableType_AVT_EOCI,
    E_HNSM_XML_VariableType_AVT_ShowMessage,
    E_HNSM_XML_VariableType_AVT_MSSI,
    E_HNSM_XML_VariableType_AVT_SSI,
    E_HNSM_XML_VariableType_AVT_RecordingInterruption,
    E_HNSM_XML_VariableType_AVT_LicenseDataUpdate,
    E_HNSM_XML_VariableType_AVT_VodStatus,
    E_HNSM_XML_VariableType_AVT_SSO,
    E_HNSM_XML_VariableType_AVT_NewService,
    E_HNSM_XML_VariableType_AVT_CADRMStatus,
    E_HNSM_XML_VariableType_AVT_EitPfUpdate,
    E_HNSM_XML_VariableType_BMS_ServiceListUpdate,
    E_HNSM_XML_VariableType_AVT_RBStatus,
    E_HNSM_XML_VariableType_AVT_CADRM_FingerPrint,
    E_HNSM_XML_VariableType_AVT_PRUpdate,
    E_HNSM_XML_VariableTypeLast
}E_HNSM_XML_VariableType;

typedef struct HNSM_XML_VariableState_PMTData_
{
    UBYTE * pmt_data;
    ULONG  pmt_data_size;
}HNSM_XML_VariableState_PMTData;

typedef struct HNSM_XML_VariableState_LicenseData_
{
    UBYTE * license_id;
    ULONG  license_id_size;
    UBYTE * license_blob;
    ULONG  license_blob_size;
}HNSM_XML_VariableState_LicenseData;

typedef struct HNSM_XML_VariableState_EitPfData_
{
    UBYTE * eit_pf_section_zero;
    ULONG   eit_pf_section_zero_size;
    UBYTE * eit_pf_section_one;
    ULONG   eit_pf_section_one_size;
}HNSM_XML_VariableState_EitPfData;

typedef struct HNSM_XML_VariableState_CADRMStatus_
{
    ULONG drm_viewing_problem;
    ULONG ca_viewing_problem;
    ULONG ca_card_error;
}HNSM_XML_VariableState_CADRMStatus;

#define MAX_OFP_TEXT_LENGTH 9
#define OFP_REGION_DATA_LENGTH 11

typedef struct HNSM_XML_VariableState_CADRMFingerPrint_
{
 UBYTE ofp_source;                           /* OFP From ECM/EMM, not to store in recording,
                                              * will be sent to IP Client to decide FP Display priority */
 UBYTE ofp_active;                           /* Finger Print 0 - Off, 1 - on */
 UBYTE region_data[OFP_REGION_DATA_LENGTH];  /* Finger Print Degion Data */
 UBYTE text_length;                          /* Finger Print Text Length */
 UBYTE text[MAX_OFP_TEXT_LENGTH];            /* Finger Print Text */

}HNSM_XML_VariableState_CADRM_FingerPrint;

typedef struct HNSM_XML_VariableState_PRData_
{
    UBYTE  pr_data;
}HNSM_XML_VariableState_PRData;

typedef struct HNSM_XML_VariableState_
{
    E_HNSM_XML_VariableType     variable_type;
    LONG                     InstanceID;
    union
    {
        E_HNSM_XML_TRANSPORT_STATE                  transportState;
        HNSM_INT_STATUS                             transportStatus;
        LONG                                        transportPlaySpeed;
        HNSM_XML_VariableState_LicenseData          licenseData;
        HNSM_XML_VariableState_PMTData              pmtData;
        HNSM_XML_VariableState_EitPfData            eitpfData;
        HNSM_MGW_STATUS                             signalStatus;
        HNSM_SERVICE_LIST_UPDATE_INFO               serviceListUpdate;
        HNSM_XML_VariableState_CADRMStatus          caDrmStatus;
        E_HNSM_XML_RB_STATUS                        rbStatus;
        HNSM_XML_VariableState_CADRM_FingerPrint    caDrmFingerPrint;
        HNSM_XML_VariableState_PRData               prData;
    } specific;

}HNSM_XML_VariableState;

#ifdef ENABLE_MEDIA_GATEWAY
HNSM_INT_STATUS HNSM_XML_Action_ParseNode(SYSTEMUTIL_XML_Node_t node, HNSM_XML_Action* action);
HNSM_INT_STATUS HNSM_XML_ActionRes_GenerateNode(SYSTEMUTIL_XML_Node_t node,const HNSM_XML_Results* results);
HNSM_INT_STATUS HNSM_XML_StateVariable_GenerateDoc(SYSTEMUTIL_XML_Document_t* doc_param,
                                                                                                            const HNSM_XML_VariableState variable_state_arr[],
                                                                                                            BYTE** name_of_state_variable,
                                                                                                            ULONG num_variable_state);

const char* HNSM_XML_ActionType2Str(HNSM_XML_ActionType action_type);
#endif

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT

SYSTEMJOB_Type HNSM_JobType2SystemJob(HNSMC_JOB_TYPE hnsm_job_type);

HNSM_INT_STATUS HNSM_XML_ActionGenerateDoc(
                                         _HNSM_OUT_  SYSTEMUTIL_XML_Document_t* doc_param,
                                         _HNSM_IN_   const HNSM_XML_Action* action,
                                         _HNSM_IN_   const BYTE** action_name,
                                         _HNSM_IN_   SYSTEMUTIL_CTX_Context caller_ctx);

HNSM_INT_STATUS HNSM_XML_FillActionParams(
                                         _HNSM_IN_ SYSTEMUTIL_XML_Document_t doc,
                                         _HNSM_IN_ const HNSM_XML_Action* action,
                                         _HNSM_IN_ const BYTE** action_name,
                                         _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx);

HNSM_INT_STATUS HNSM_XmlUtil_GetPlaySpeedString(
                                            _HNSM_IN_ LONG  speed,
                                            _HNSM_IN_ BYTE* speed_str,
                                            _HNSM_IN_ ULONG buf_len);

HNSM_INT_STATUS HNSM_XmlUtil_GetOffsetAndPositionString(
                                            _HNSM_IN_ UBYTE  play_offset,
                                            _HNSM_IN_ LONG   play_position,
                                            _HNSM_IN_ BYTE*  position_str,
                                            _HNSM_IN_ ULONG  buf_len);

HNSM_INT_STATUS HNSM_XML_FillResultStructure(
                                        _HNSM_IN_ HNSM_XML_ActionType action_type,
                                        _HNSM_IN_ SYSTEMUTIL_XML_Element_t root_element,
                                        _HNSM_OUT_ HNSM_XML_Results* results);

HNSM_INT_STATUS HNSM_AddTransportStatusVariableToOutputBuffer(
                                            _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                            _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx,
                                            _HNSM_OUT_ HNSM_XML_VariableState* output_buf);


HNSM_INT_STATUS HNSM_AddNewPSIVariableToOutputBuffer(
                            _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                            _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx,
                            _HNSM_OUT_  HNSM_XML_VariableState* output_buf);

HNSM_INT_STATUS HNSM_AddToOutputBuffer(
                                _HNSM_IN_ BYTE* node_name,
                                _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                _HNSM_IN_ LONG InstanceID,
                                _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx,
                                _HNSM_OUT_ HNSM_XML_VariableState* output_buf);

HNSM_INT_STATUS HNSM_XML_ParseStateVariables(
                                                _HNSM_IN_ SYSTEMUTIL_XML_Node_t root_node,
                                                _HNSM_OUT_ HNSM_XML_VariableState variable_state_arr[],
                                                _HNSM_OUT_ ULONG* num_of_state_variables,
                                                _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx);

HNSM_INT_STATUS HNSM_XML_StateVariable_ParseDoc(
                                                _HNSM_IN_ SYSTEMUTIL_XML_Document_t doc,
                                                _HNSM_IN_ HNSM_XML_VariableState variable_state_arr[],
                                                _HNSM_IN_ ULONG* num_of_state_variables,
                                                _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx);


HNSM_INT_STATUS HNSM_XML_FillConnectionCompleteResults(
                                        _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                        _HNSM_OUT_ HNSM_XML_Results* results);

HNSM_INT_STATUS HNSM_XML_FillSetNextTransportURIResults(
                                        _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                        _HNSM_OUT_ HNSM_XML_Results* results);

HNSM_INT_STATUS HNSM_XML_FillSetTransportURIResults(
                                        _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                        _HNSM_OUT_ HNSM_XML_Results* results);

HNSM_INT_STATUS HNSM_XML_FillAVTPlayResults(
                                        _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                        _HNSM_OUT_ HNSM_XML_Results* results);

HNSM_INT_STATUS HNSM_XML_FillAVTStopResults(
                                        _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                        _HNSM_OUT_ HNSM_XML_Results* results);

HNSM_INT_STATUS HNSM_XML_FillPrepareForConnectionResults(
                                        _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                        _HNSM_OUT_ HNSM_XML_Results* results);

HNSM_INT_STATUS HNSM_XML_FillAVTStartRbResults(
                                        _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                        _HNSM_OUT_ HNSM_XML_Results* results);

HNSM_INT_STATUS HNSM_XML_FillAVTPauseResults(
                                        _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                        _HNSM_OUT_ HNSM_XML_Results* results);

HNSM_INT_STATUS HNSM_XML_FillAVTSetPlayPositionResults(
                                        _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                        _HNSM_OUT_ HNSM_XML_Results* results);

HNSM_INT_STATUS HNSM_XML_FillServiceListUpdateStatusResults(
                                        _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                        _HNSM_OUT_ HNSM_XML_Results* results);

HNSM_INT_STATUS HNSM_XML_ActionRes_ParseDoc(
                                        _HNSM_IN_ HNSM_XML_ActionType action_type,
                                        _HNSM_IN_ SYSTEMUTIL_XML_Document_t doc,
                                        _HNSM_OUT_ HNSM_XML_Results* results);

HNSM_INT_STATUS HNSM_AddTransportStateVariableToOutputBuffer(
                                            _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                            _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx,
                                            _HNSM_OUT_ HNSM_XML_VariableState* output_buf);


HNSM_INT_STATUS HNSM_AddLicenseDataUpdateVariableToOutputBuffer(
                                                _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                                _HNSM_IN_ SYSTEMUTIL_CTX_Context caller_ctx,
                                                _HNSM_OUT_  HNSM_XML_VariableState* output_buf);

HNSM_INT_STATUS HNSM_XML_FillAVTGetPlaybackInfoResults(
                                        _HNSM_IN_ SYSTEMUTIL_XML_Element_t child_elem,
                                        _HNSM_OUT_ HNSM_XML_Results* results);

#endif
HNSM_INT_STATUS HNSM_XML_HandleHNSMMetaInfo(SYSTEMUTIL_XML_Element_t metaURI_root, HNSM_XML_AVT_URIMetaData* pMetaURI);

void HNSM_XmlUtilPrintDoc(const SYSTEMUTIL_XML_Document_t doc, const SYSTEMUTIL_CTX_Context ctx);

void HNSM_XmlUtilPrintNode(const SYSTEMUTIL_XML_Node_t node, const SYSTEMUTIL_CTX_Context vrmCtx);
void HNSM_XmlUtilPrintDomString(DOMString str);

#endif /* _HNSM_XML_INT_H */


