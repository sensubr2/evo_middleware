/*****************************************************************************
 *  Copyright (c) 2009  : NDS Limited
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : MH CORE
 *  Task/Module Name    : Navigator
 *  File Name           :  navigator_upnp.c
 *  Author                :   Chandrashekar D kadlajji
 *  Originated          :
 *
 *  Description         : This contains the Discovery manager implementations of the Navigator module.
 *
 *                      :
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726*/
/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/*General  Include */
/*#include "ucos.h"*/

/*API Include*/
#include "parambagtypes.h"
#include "parambagapi.h"

/*Intermodule Include*/
#include "system_common.h"
#include "systemutil_xml.h"
#include "systemutil_ctx.h"

/*Intramodule Include*/
#include "navitypes.h"
#include "naviapi.h"
#include "simclist.h"
#include "navigator_internal.h"
#include "navigator_dlnadevice.h"
#include "navigator_port.h"
#include "navigator_common.h"
#include "navigator_discovery_mgr.h"
#include "navigator_upnp.h"

#include "navigator_utils.h"
#include "navigator_item_mgr.h"
#include "navigator_container_mgr.h"
#include "navigator_browse_mgr.h"
#include "navigator_search_mgr.h"
#include "navigator_xml.h"
#include "navigator_upnp_wrapper.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "navt_port.h"
#include "navtools.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

/******************************* Macros *****************************************/
#define NAV_UPNP_SUCCESS (200) /* UPNP success code */

#define CONVERT_MILLISECS_TO_SECS   (1000)


/************************* Internal Data Structures ****************************/
/* Nav queue pointer */
extern OS_EVENT *NAV_EV_QUEUE;

/* Handle to the single registered client with Upnp Stack */
static NAV_OPERATION_HANDLE upnp_discovery_handle[NAV_DMS_MAX];/*CQ1461654*/

/* Discovery Callback event payload entry */
typedef struct _service_payload
{
    NAV_SERVICE_EVENT_TYPE event_type;
    void * event_cookie;
    void * event_data;
}NAV_DISCOVERY_CALLBACK_EVENT_PL;
/* Discovery Callback event data structure entry */
typedef struct _disc_event_payload
{
    NAV_OPERATION_HANDLE    session_id;
    NAV_OPERATION_HANDLE    service_handle;
    NAV_UBYTE               dev_udn[NAV_MAX_UDN_LEN];
    NAV_UBYTE *             xml_doc;
}NAV_DISCOVERY_EVENT_DATA_PL;

/* Navigator internal payload browse request */
typedef struct _nav_setobject_param
{
    NAV_UBYTE                        index;
    NAV_BOOL                         in_use;
    NAV_SET_PARAM_PAYLOAD *set_param_payload;
    NAV_ULONG     upnp_wrap_client_handle;                   /* UPNP:Wrapper client handle  */
    NAV_ULONG     cds_service_handle;                       /* UPNP: CDS service handle */
    NAV_ULONG     x_md_service_handle;                      /* UPNP: X_METADATA service handle */
}NAV_SETOBJECT_PARAM;

void NAV_SetObj_ULongHandler(NAV_BYTE  *value, NAVT_REQUESTED_DATA_TYPES data);

void NAV_SetObj_StringHandler(NAV_BYTE  *value, NAVT_REQUESTED_DATA_TYPES data);

void NAV_SetObj_BoolHandler(NAV_BYTE  *value, NAVT_REQUESTED_DATA_TYPES data);

typedef void (*NAV_SetObj_datatypehandler)(NAV_BYTE  *value, NAVT_REQUESTED_DATA_TYPES data);

typedef struct _setobject_navtools_data_info
{
    NAVT_REQ_PROPERTY_TYPE navt_property_type;
    NAV_PARAM_FILTER_TYPE nav_filter_type;
    NAVT_REQ_PROPERTY_DATA_TYPE data_type;
    NAV_UBYTE  object_string_value[MAX_LEN_OF_FILTER_TYPE_STR];
    NAV_SetObj_datatypehandler datahandler_fun;
}SETOBJECT_NAVTOOLS_DATA_INFO;

/* ULive01489835 START */
static SETOBJECT_NAVTOOLS_DATA_INFO setobject_data_info[] =
{   /* NAV_SET_PARAMETER_LVP */
    {PARAM_TYPE_LAST_PLAYBACK_POS, NAV_FILTER_LAST_PLAYBACK_POS, DATATYPE_SYSTEM_STRING, "vx:X_lastPlaybackPosition", NAV_SetObj_StringHandler},
     /* NAV_SET_PARAMETER_IS_VIEW_STATUS */
    {PARAM_TYPE_IS_VIEWED, NAV_FILTER_IS_VIEWED, DATATYPE_SYSTEM_STRING, "vx:X_isViewed", NAV_SetObj_StringHandler},
    /* NAV_SET_PARAMETER_IS_FULLY_VIEW_STATUS */
    {PARAM_TYPE_IS_FULLY_VIEWED, NAV_FILTER_IS_FULLY_VIEWED, DATATYPE_SYSTEM_STRING, "vx:X_isFullyViewed", NAV_SetObj_StringHandler},
    /* NAV_SET_PARAMETER_REPORTED_VIEWED */
    {PARAM_TYPE_REPORTED_VIEWED, NAV_FILTER_REPORTED_VIEWED, DATATYPE_SYSTEM_STRING, "vx:X_reportedViewed", NAV_SetObj_StringHandler}
};
/* ULive01489835 END */

static NAV_SETOBJECT_PARAM g_simultaneous_setobject[NAV_MAX_SIMULTANEOUS_SETOBJECT_REQUESTS];


/*Browse requiered for Phase 2*/
#ifdef ENABLE_SERIES_COLLAPSE_SUPPORT
/*CQ1477913 : RootContainerBrowse*/
static NAV_API_STATUS NAV_SOAP_ProcessStreamObjUpnpResponse( NAV_INT_PAYLOAD_TYPE payload_type, void* pHandler_param, void *ret_handle);

static void NAV_StreamObj_MRDVR_ProcessBrowseResult( NAV_BROWSEMGR_BROWSE_PARAM *upnp_cookie,
                                                    SYSTEMUTIL_XML_Document_t pActionResult,
                                                    NAV_BROWSE_RESPONSE* pBrowseResponse);

#endif
/************************* Discovery Function Prototypes ****************************/
static void NAV_SetObject_DestroySlot(NAV_SETOBJECT_PARAM * simult_setobj_slot); /*CQ1502247*/

/*CQ01461654*/
static NAV_BOOL NAV_DISCOVERYMGR_IsDevMonitorModeValid(NAV_DEVICE_MONITORED monitor_mode);

static void NAV_DISCOVERYMGR_HandleDiscoveryResp(SSM_UPNP_ClientHdl client_handle,
                                                 NAV_OPERATION_HANDLE session_id,
                                                 size_t num_services,
                                                 SSM_UPNP_ClientServiceStruct** service_struct,
                                                 SSM_UPNP_SERVICE_STATUS service_status );

static NAV_BYTE * NAV_DISCOVERYMGR_GetSearchTargetStr(NAV_DEVICE_MONITORED monitor_mode);

void NAV_DISCOVERYMGR_UPNPCallBack( SSM_UPNP_ClientHdl client_handle,
                                    size_t num_services,
                                    SSM_UPNP_ClientServiceStruct** service_struct,
                                    SSM_UPNP_SERVICE_STATUS service_status );

static NAV_LONG NAV_DISCOVERYMGR_InitControlPoint(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr);

static NAV_API_STATUS NAV_DISCOVERYMGR_FilterUnAuthDevices( NAV_DISC_SESSION *sess_hdl,
                                                            SYSTEMUTIL_XML_Document_t desc_doc);

static NAV_API_STATUS NAV_DISCOVERYMGR_CheckIfSearchexists(NAV_DISC_SESSION  *sess_hdl,
        NAV_UBYTE* search_target);


NAV_API_STATUS NAV_DISCOVERYMGR_ProcessServiceAdd(NAV_INT_PAYLOAD_TYPE type, void* pHandler_param,
                                                                void *ret_handle);

static NAV_API_STATUS NAV_DISCOVERYMGR_AddServiceToDevList(NAV_DISCOVERY_SERVICE_DESCRIPTION *event_payload);


NAV_API_STATUS NAV_DISCOVERYMGR_ProcessDeviceAdd(NAV_INT_PAYLOAD_TYPE type, void* pHandler_param,
                                                        void *ret_handle);

NAV_API_STATUS NAV_DISCOVERYMGR_ProcessDeviceRemoval(NAV_INT_PAYLOAD_TYPE payload_type,
                                                    void* pHandler_param, void *ret_handle);
static NAV_BOOL NAV_DISCOVERYMGR_ServiceAdditionSanityCheck(void *param1);

static NAV_BOOL ProcessServiceAdd_sanity(void *pHandler_param);

/************************* Browse Function Prototypes ****************************/
static void NAV_SOAP_ProcessBrowseResult( void *payload );

static void NAV_BROWSEMGR_MRDVR_ProcessBrowseResult( void *payload, NAVT_ULONG resp_handle );

static void NAV_DISCOVERYMGR_DeviceDesc_cb( SSM_UPNP_ClientHdl client_handle,
                                            SSM_UPNP_ServiceHdl service_handle,
                                            SSM_UPNP_UserTag user_tag,
                                            char *base_url,
                                            char *xml_doc);

static void NAV_SOAP_ParseBrowseResult(BROWSE_RESP_RAW *raw_browse_response,
        NAV_BROWSE_RESPONSE *p_browse_response,
        void *response_memory_pointer);

static void NAV_BROWSEMGR_MRDVR_ParseBrowseResult(BROWSE_RESP_RAW *p_browse_resp_raw,
                                                  NAV_BROWSE_RESPONSE *p_browse_response,
                                                  void *upnp_cookie);

static DLNA_RESULT DLNA_SOAP_CopyObjectToClientMemory( NAV_OBJECT *object,
        NAV_BROWSE_RESPONSE *p_browse_response,
        void *response_memory_pointer);

static DLNA_RESULT DLNA_SOAP_GetObjectType(char * upnp_class, NAV_OBJECT_TYPE *obj_type);

static NAV_API_STATUS NAV_BROWSEMGR_PostPlaylistpayload(NAV_BROWSE_GETSESSIONPROPERTIES_PL *payload);

NAV_API_STATUS NAV_BROWSEMGR_PlaylistSendRequest(NAV_PLYALIST_PARAMETERS *playlist_params,
                                                 NAV_BROWSEMGR_PLAYLIST_PARAM *simult_pl_index,
                                                 PARAMBAG_PARAMETER_BAG parameter_bag,
                                                 NAV_ULONG  upnp_client_handle);


NAV_API_STATUS NAV_SOAP_ProcessUpnpResponse( NAV_INT_PAYLOAD_TYPE payload_type, void* pHandler_param, void *ret_handle);

NAV_API_STATUS NAV_BROWSEMGR_Getplaylistparams(NAV_OPERATION_HANDLE sess_hdl,
                                               NAV_SESSION_PROPERTY *properties,
                                               NAV_GetSessionPropertiesCallBackFn GetProperties_Callback,
                                               NAV_USER_COOKIE user_ctx);

NAV_API_STATUS NAV_SetParameter_LastViewedPosition(NAV_INT_PAYLOAD_TYPE type,void *pParam, void *ret_handle);

void NAV_SOAP_SetParamUpnpCallBack( NAV_OPERATION_HANDLE client_handle,
                                    NAV_OPERATION_HANDLE service_handle,
                                    NAV_ULONG cookie,
                                    SYSTEM_STATUS ret_status,
                                    int32_t error_code,
                                    const char* error_text,
                                    SYSTEMUTIL_XML_Document_t action_result );

void NAV_SetObject_Browse_UpnpCallBack( NAV_OPERATION_HANDLE client_handle,
                                    NAV_OPERATION_HANDLE service_handle,
                                    NAV_ULONG cookie,
                                    SYSTEM_STATUS ret_status,
                                    int32_t error_code,
                                    const char* error_text,
                                    SYSTEMUTIL_XML_Document_t action_result );

void PrepareSetObject_Payload(NAV_SET_PARAM_PAYLOAD   *set_param_payload,
                                                  NAV_SET_PARAMETER *set_param_info,
                                                  NAV_OPERATION_HANDLE       session_handle,
                                                  NAV_SetObjectValueCallbackFn  Setobjectvalue_Callback,
                                                  NAV_USER_COOKIE            user_ctx);

void FillUpdateObjectParams(SET_OBJECT_PARAMS  *set_object_params, NAV_SETOBJECT_PARAM *upnp_cookie, NAV_BYTE  *current_value, NAV_BYTE  *new_value);

void UpdateCaller(NAV_SET_PARAM_PAYLOAD *set_param_payload, NAV_API_STATUS status);

void NAV_SETOBJ_SemLock(void);

void NAV_SETOBJ_SemUnLock(void);

void Prepare_Action_callback_data(NAV_BROWSE_UPNP_CALLBACK_PARAM *payload,
                                                                           NAV_ULONG cookie,
                                                                           NAV_WRAPPER_ACTION_RESPONSE *upnp_event);

NAV_API_STATUS Prepare_Send_UpdateObject_request(NAV_SETOBJECT_PARAM *upnp_cookie, NAVT_REQUESTED_DATA_TYPES data);

void PrepareWorkerThread_Payload(NAV_INT_PAYLOAD   *worker_thrd_paylaod, NAV_INT_PAYLOAD_TYPE payload_type,
                                                                      void* payload, NAV_INT_EventHandler event_handler);

void FillHandlerInfo_for_Browse( NAV_BROWSE_ACTION_HANDLER *phdlr_info, NAV_PARTIAL_DEVICE_INFO * p_partial_dev_info );

void Free_action_result_params(SYSTEMUTIL_XML_Document_t action_result,
                                                                     NAV_WRAPPER_ACTION_RESPONSE *upnp_event,
                                                                     NAV_BROWSE_UPNP_CALLBACK_PARAM *payload);

SYSTEMUTIL_XML_Document_t Prepare_UpdateObject_XML(NAV_BYTE *action_name, SET_OBJECT_PARAMS  *set_object_params);

void FillAction_Req_Params( NAV_ACTION_REQ_PARAMS *req_params, NAV_SET_PARAM_PAYLOAD   *set_param_payload );

NAV_API_STATUS NAV_SetObject_ProcessUpnpResponse( NAV_INT_PAYLOAD_TYPE payload_type, void* pHandler_param, void *ret_handle);

NAV_SETOBJECT_PARAM *GetFreeSlot_Simult_SetObject_Array(NAV_SET_PARAM_PAYLOAD   *set_param_payload, NAV_PARTIAL_DEVICE_INFO * p_partial_dev_info);

NAV_API_STATUS AllocateRequired_Memory(NAV_BROWSE_UPNP_CALLBACK_PARAM **payload, NAV_WRAPPER_ACTION_RESPONSE **upnp_event);

void FillSourceParams_For_Browse(NAV_BROWSEMGR_BROWSE_PARAM * src_params, NAV_SET_PARAM_PAYLOAD   *set_param_payload);

NAV_API_STATUS NAV_SEARCHMGR_ProcessUpnpResponse( NAV_INT_PAYLOAD_TYPE payload_type, void* pHandler_param, void *ret_handle);

static void NAV_SEARCHMGR_ProcessSearchResult( void *payload );

static void NAV_SEARCHMGR_MRDVR_ProcessSearchResult( void *payload, NAVT_ULONG resp_handle );

static void NAV_SEARCHMGR_MRDVR_ParseSearchResult(SEARCH_RESP_RAW *p_search_resp_raw,
        NAV_SEARCH_RESPONSE *p_search_response,
        void *upnp_cookie);

static void NAV_SEARCHMGR_ParseSearchResult(SEARCH_RESP_RAW *p_search_resp_raw,
        NAV_SEARCH_RESPONSE *p_search_response,
        void *upnp_cookie);

NAV_ULONG NAV_Get_ContItemCount(const BYTE *string, SYSTEMUTIL_XML_Document_t action_response);

NAV_ULONG NAV_Get_Property(const NAV_UBYTE *string, SYSTEMUTIL_XML_Document_t action_response);

static DLNA_RESULT DLNA_SEARCHMGR_CopyObjectToClientMemory(NAV_OBJECT *object,
                            NAV_SEARCH_RESPONSE *p_search_response,void *upnp_cookie);

void Prepare_upnp_event(NAV_WRAPPER_ACTION_RESPONSE *upnp_event,
                                                       int32_t error_code,
                                                       SYSTEM_STATUS ret_status,
                                                        SYSTEMUTIL_XML_Document_t action_result,
                                                        NAV_ULONG cookie,
                                                        NAV_OPERATION_HANDLE service_handle,
                                                        NAV_OPERATION_HANDLE client_handle);

NAV_API_STATUS Prepare_send_Browse(BROWSE_PARAMS * dst_params,
                                  NAV_BROWSEMGR_BROWSE_PARAM * src_params,
                                  NAV_ACTION_REQ_PARAMS *req_params,
                                  NAV_BROWSE_ACTION_HANDLER *phdlr_info,
                                  NAV_UBYTE cookie);

NAV_API_STATUS NAV_SetObject_Browse_ProcessUpnpResponse( NAV_INT_PAYLOAD_TYPE payload_type, void* pHandler_param, void *ret_handle);

NAV_API_STATUS NAV_SetObject_RemoveSimulthandle(NAV_ULONG s_index);

NAV_API_STATUS PostToNavigator_Task(NAV_INT_PAYLOAD   *worker_thrd_paylaod, NAV_BOOL free_flag);

NAV_API_STATUS NAV_SetObject_DecodeSimulthandle(NAV_ULONG s_index, NAV_SETOBJECT_PARAM  **psimult);

NAV_API_STATUS GetRequired_Parameters(NAV_PARTIAL_DEVICE_INFO ** p_partial_dev_info,
                                                         NAV_SET_PARAM_PAYLOAD   *set_param_payload,
                                                         NAV_SETOBJECT_PARAM **simult_setobj_slot);

NAV_API_STATUS NAV_SetObject_Handler(NAV_INT_PAYLOAD_TYPE type,void *pParam, void *ret_handle);

void NAV_SOAP_SetObjectUpnpCallBack( NAV_OPERATION_HANDLE client_handle,
                                    NAV_OPERATION_HANDLE service_handle,
                                    NAV_ULONG cookie,
                                    SYSTEM_STATUS ret_status,
                                    int32_t error_code,
                                    const char* error_text,
                                    SYSTEMUTIL_XML_Document_t action_result );

extern char *strcasestr(const char *haystack, const char *needle);

extern NAV_API_STATUS NAV_BROWSEMGR_FillBrowseStrParams(NAV_BROWSE_ACTION_HANDLER *phdlr_info);

extern NAV_API_STATUS NAV_BROWSEMGR_AllocMemoryForDstParams(BROWSE_PARAMS * dst_params,
                                              NAV_BROWSEMGR_BROWSE_PARAM * src_params);

extern NAV_API_STATUS NAV_BROWSEMGR_SetActionRequestParams(BROWSE_PARAMS * dst_params,
                                             NAV_ACTION_REQ_PARAMS * req_params);

extern NAV_API_STATUS NAV_BROWSEMGR_FrameXMLRequest(NAV_BROWSE_ACTION_HANDLER *phdlr_info,
                                                    BROWSE_PARAMS  *pbrowse_info);

/*ULive01723356*/
static NAV_BOOL NAV_IsActionResultFormatValid(NAV_ACTION_RESULT_FORMAT action_result_format);
static NAV_ACTION_RESULT_FORMAT NAV_GetActionResultFormatFromActionType(NAV_RESPONSE_TYPE action_type);
static NAV_API_STATUS NAV_AllocResourceForActionResult(NAV_ACTION_RESULT_FORMAT_DATA * , NAV_WRAPPER_ACTION_RESPONSE *);
static void NAV_SEARCHMGR_FillActionResultToFormat(NAV_ACTION_RESULT_FORMAT_DATA * , void*);
static void NAV_BROWSEMGR_FillActionResultToFormat(NAV_ACTION_RESULT_FORMAT_DATA *, void*);
static NAV_API_STATUS NAV_AllocNavToolsFreeSlot(NAV_ACTION_RESULT_FORMAT_DATA *, NAV_WRAPPER_ACTION_RESPONSE *);

/************************* Internal Function Handlers ****************************/

static OBJECT_HANDLER object_handler[] =
{
    {CDS_CONTAINER, DlnaAddContainer},
    {CDS_STORAGE_FOLDER, DlnaAddContainerStorageFolder},
    {CDS_ALBUM, DlnaAddContainerAlbum},
    {CDS_GENRE, DlnaAddContainerGenre},
    {CDS_PERSON, DlnaAddContainerPerson},
    {CDS_PLAYLIST_CONTAINER, DlnaAddContainerPlaylistContainer},
    {CDS_STORAGE_SYSTEM, DlnaAddContainerStorageSystem},
    {CDS_STORAGE_VOLUME, DlnaAddContainerStorageVolume},
    {CDS_MUSIC_ALBUM, DlnaAddContainerAlbumMusicAlbum},
    {CDS_PHOTO_ALBUM, DlnaAddContainerAlbumPhotoAlbum},
    {CDS_MOVIE_GENRE, DlnaAddContainerGenreMovieGenre},
    {CDS_MUSIC_GENRE, DlnaAddContainerGenreMusicGenre},
    {CDS_MUSIC_ARTIST, DlnaAddContainerPersonMusicArtist},
    {CDS_ITEM, DlnaAddItem},
    {CDS_AUDIO_ITEM, DlnaAddItemAudio},
    {CDS_IMAGE_ITEM, DlnaAddItemImage},
    {CDS_PLAYLIST_ITEM, DlnaAddItemPlaylist},
    {CDS_TEXT_ITEM, DlnaAddItemText},
    {CDS_VIDEO_ITEM, DlnaAddItemVideo},
    {CDS_AUDIO_BOOK, DlnaAddItemAudioBook},
    {CDS_AUDIO_BROADCAST, DlnaAddItemAudioBroadcast},
    {CDS_MUSIC_TRACK, DlnaAddItemMusicTrack},
    {CDS_PHOTO, DlnaAddItemImagePhoto},
    {CDS_MUSIC_VIDEOCLIP, DlnaAddItemMusicVideoClip},
    {CDS_MOVIE, DlnaAddItemVideo},
    {CDS_VIDEO_BROADCAST, DlnaAddItemVideoBroadcast},

    /*  PRIVATE CONTAINER TYPES  */
    {PRIVATE_AUDIO_ROOT, DlnaAddContainerStorageFolder},
    {PRIVATE_VIDEO_ROOT, DlnaAddContainerStorageFolder},
    {PRIVATE_IMAGE_ROOT, DlnaAddContainerStorageFolder},
    {PRIVATE_INTERNET_ROOT, DlnaAddContainerStorageFolder},
    {PRIVATE_FOLDER_ROOT, DlnaAddContainerStorageFolder},
    {PRIVATE_GENRE_ROOT, DlnaAddContainerStorageFolder},
    {PRIVATE_PUBLISHER_ROOT, DlnaAddContainerStorageFolder},
    {PRIVATE_ALBUM_ROOT, DlnaAddContainerStorageFolder},
    {PRIVATE_PLAYLIST_ROOT, DlnaAddContainerStorageFolder},
    {PRIVATE_ARTIST_ROOT, DlnaAddContainerStorageFolder},
    {PRIVATE_DATE_ROOT, DlnaAddContainerStorageFolder},
    {PRIVATE_ALL_ROOT, DlnaAddContainerStorageFolder},
    {CDS_DUMMY, NULL}
};

/*CQ01461654*/
typedef NAV_API_STATUS (*NAV_StartDeviceMonitorHdlr)(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr);
typedef NAV_API_STATUS (*NAV_RescanDeviceHdlr)(NAV_DISCOVERY_RESCAN_OPR_HDLR *p_opr_hdlr);
typedef void (* NAV_FP_DiscoveryUpnpCallBack)(SSM_UPNP_ClientHdl client_handle,
                                              size_t num_services,
                                              SSM_UPNP_ClientServiceStruct** service_struct,
                                              SSM_UPNP_SERVICE_STATUS service_status );
typedef NAV_INT32 (*NAV_MonitorMediashareService)(NAV_OPERATION_HANDLE cp_handle, NAV_FP_DiscoveryUpnpCallBack callback_hdlr);
typedef NAV_INT32 (*NAV_MonitorMrdvrService)(NAV_OPERATION_HANDLE cp_handle, NAV_FP_DiscoveryUpnpCallBack callback_hdlr);
typedef NAV_INT32 (*NAV_RescanMrdvrService)(NAV_OPERATION_HANDLE cp_handle);
typedef NAV_INT32 (*NAV_MonitorHybridHNService)(NAV_OPERATION_HANDLE cp_handle, NAV_FP_DiscoveryUpnpCallBack callback_hdlr);
typedef NAV_API_STATUS (* NAV_StopDeviceMonitorHdlr)(NAV_STOP_DISCOVERY_HDLR* p_stop_session);

static NAV_API_STATUS NAV_DISCOVERYMGR_StopMediashareMonitor(NAV_STOP_DISCOVERY_HDLR* p_stop_session);
static NAV_API_STATUS NAV_DISCOVERYMGR_StopMrdvrMonitor(NAV_STOP_DISCOVERY_HDLR* p_stop_session);
static NAV_API_STATUS NAV_DISCOVERYMGR_StopVideoscapeMonitor(NAV_STOP_DISCOVERY_HDLR* p_stop_session);
static NAV_API_STATUS NAV_DISCOVERYMGR_StopMRDVRVideoscapeMonitor(NAV_STOP_DISCOVERY_HDLR* p_stop_session);
static NAV_API_STATUS NAV_DISCOVERYMGR_StopHybridHNMonitor(NAV_STOP_DISCOVERY_HDLR* p_stop_session);
static NAV_API_STATUS NAV_DISCOVERYMGR_StopMediaGatewayMonitor(NAV_STOP_DISCOVERY_HDLR* p_stop_session);

static NAV_API_STATUS NAV_DISCOVERYMGR_StartMediashareDevMonitor(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr);
static NAV_API_STATUS NAV_DISCOVERYMGR_StartMrdvrDevMonitor(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr);
static NAV_API_STATUS NAV_DISCOVERYMGR_StartHybridHNMonitor(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr);
static NAV_INT32 NAV_DISCOVERYMGR_StartXTVersityService(NAV_OPERATION_HANDLE cp_handle, NAV_FP_DiscoveryUpnpCallBack callback_hdlr);
static NAV_INT32 NAV_DISCOVERYMGR_StartMrdvrCDSService(NAV_OPERATION_HANDLE cp_handle, NAV_FP_DiscoveryUpnpCallBack callback_hdlr);
static NAV_INT32 NAV_DISCOVERYMGR_StartVSOService(NAV_OPERATION_HANDLE cp_handle, NAV_FP_DiscoveryUpnpCallBack callback_hdlr);
static NAV_INT32 NAV_DISCOVERYMGR_StartGatewayVSOService(NAV_OPERATION_HANDLE cp_handle, NAV_FP_DiscoveryUpnpCallBack callback_hdlr);
static NAV_INT32 NAV_DISCOVERYMGR_StartMediashareCDS(NAV_OPERATION_HANDLE cp_handle, NAV_FP_DiscoveryUpnpCallBack callback_hdlr);
static NAV_API_STATUS NAV_DISCOVERYMGR_StartMediaGatewayMonitor(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr);
static NAV_INT32 NAV_DISCOVERYMGR_StartCMService(NAV_OPERATION_HANDLE cp_handle, NAV_FP_DiscoveryUpnpCallBack callback_hdlr);
static NAV_INT32 NAV_DISCOVERYMGR_StartAVTService(NAV_OPERATION_HANDLE cp_handle, NAV_FP_DiscoveryUpnpCallBack callback_hdlr);
static NAV_INT32 NAV_DISCOVERYMGR_StartBMSService(NAV_OPERATION_HANDLE cp_handle, NAV_FP_DiscoveryUpnpCallBack callback_hdlr);
#if defined(MRDVR_SRS_CLIENT)
static NAV_INT32 NAV_DISCOVERYMGR_StartMrdvrSRSService(NAV_OPERATION_HANDLE cp_handle, NAV_FP_DiscoveryUpnpCallBack callback_hdlr);
#endif /* MRDVR_SRS_CLIENT */
static NAV_API_STATUS NAV_DISCOVERYMGR_StartVideoscapeMonitor(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr);
static NAV_API_STATUS NAV_DISCOVERYMGR_StartMRDVRVideoscapeMonitor(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr);
static NAV_INT32 NAV_DISCOVERYMGR_RescanMrdvrCDSService(NAV_OPERATION_HANDLE cp_handle);
static NAV_API_STATUS NAV_DISCOVERYMGR_RescanMrdvrDev(NAV_DISCOVERY_RESCAN_OPR_HDLR *p_opr_hdlr);

static NAV_StartDeviceMonitorHdlr NAV_FP_StartDeviceMonitorHdlr[NAV_DMS_MAX] =
{
    NAV_DISCOVERYMGR_StartMediashareDevMonitor,
    NAV_DISCOVERYMGR_StartMrdvrDevMonitor,
    NAV_DISCOVERYMGR_StartHybridHNMonitor,
    NAV_DISCOVERYMGR_StartMediaGatewayMonitor,
    NAV_DISCOVERYMGR_StartVideoscapeMonitor,
    NAV_DISCOVERYMGR_StartMRDVRVideoscapeMonitor
};
static NAV_RescanDeviceHdlr NAV_FP_RescanDeviceHdlr[NAV_DMS_MAX] =
{
    NULL,
    NAV_DISCOVERYMGR_RescanMrdvrDev,
    NULL,
    NULL,
    NULL,
    NULL
};

static NAV_MonitorMediashareService NAV_FP_MonitorMediashareService[] =
{
    NAV_DISCOVERYMGR_StartXTVersityService,
    NAV_DISCOVERYMGR_StartMediashareCDS,
    NULL
};

static NAV_MonitorMrdvrService NAV_FP_MonitorMrdvrService[] =
{
    NAV_DISCOVERYMGR_StartMrdvrCDSService,
#if defined(MRDVR_SRS_CLIENT)
    NAV_DISCOVERYMGR_StartMrdvrSRSService,
#endif /* MRDVR_SRS_CLIENT */

    NULL
};
static NAV_RescanMrdvrService NAV_FP_RescanMrdvrService[] =
{
    NAV_DISCOVERYMGR_RescanMrdvrCDSService,
    NULL
};

static NAV_MonitorMrdvrService NAV_FP_MonitorVideoscapeService[] =
{
    NAV_DISCOVERYMGR_StartVSOService,

    NULL
};

static NAV_MonitorMrdvrService NAV_FP_MonitorMRDVRVideoscapeService[] =
{
    NAV_DISCOVERYMGR_StartMrdvrCDSService,
    NAV_DISCOVERYMGR_StartVSOService,

    NULL
};

static NAV_MonitorHybridHNService NAV_FP_MonitorHybridHNService[] =
{
    NAV_DISCOVERYMGR_StartXTVersityService,
    NAV_DISCOVERYMGR_StartMediashareCDS,
    NAV_DISCOVERYMGR_StartMrdvrCDSService,
    NULL
};

/*ULive01923642*/
static NAV_MonitorHybridHNService NAV_FP_MonitorMediaGatewayService[] =
{
    NAV_DISCOVERYMGR_StartCMService,
    NAV_DISCOVERYMGR_StartAVTService,
    NAV_DISCOVERYMGR_StartBMSService,
    NAV_DISCOVERYMGR_StartGatewayVSOService,
    NULL
};


static NAV_StopDeviceMonitorHdlr NAV_FP_StopDeviceMonitorHdlr[NAV_DMS_MAX] =
{
    NAV_DISCOVERYMGR_StopMediashareMonitor,
    NAV_DISCOVERYMGR_StopMrdvrMonitor,
    NAV_DISCOVERYMGR_StopHybridHNMonitor,
    NAV_DISCOVERYMGR_StopMediaGatewayMonitor,
    NAV_DISCOVERYMGR_StopVideoscapeMonitor,
    NAV_DISCOVERYMGR_StopMRDVRVideoscapeMonitor
};

/* ULive01489835 START*/
void NAV_SetObj_ULongHandler(NAV_BYTE  *value, NAVT_REQUESTED_DATA_TYPES data)
{
    sprintf((char *)value, "%lu", data.ulong_value);

    return;
}

void NAV_SetObj_StringHandler(NAV_BYTE  *value, NAVT_REQUESTED_DATA_TYPES data)
{
    NAV_UINT32    Length = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_SetObj_StringHandler");
    NAV_LOG_ENTRY();

    if(SYSTEMSTRING_GetBytes(data.
                                                 sys_string, SYSTEMSTRING_ENCODING_UNCHANGED,
                                                 NAV_MAX_STR_LEN,
                                                 &Length,
                                                 (NAV_UBYTE *)value) != SYSTEMSTRING_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Failed to get string form systemstring"));
    }

    return;
}

void NAV_SetObj_BoolHandler(NAV_BYTE  *value, NAVT_REQUESTED_DATA_TYPES data)
{
    sprintf((char *)value, "%d", data.bool_value);

    return;
}
/* ULive01489835 END*/

/*************************** Function Definitions ******************************/
/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_GetDevFilters
 *
 ******************************************************************************/
/*!
 *     \brief This function is used to get the device types being asked by Clients.
 *
 *
 *      \return  Returns the type of devices being asked to monitor by clients.
 ******************************************************************************/
/*RC: Common code should be moved in 1 function */
/*RC: Take all parameters from a Parambag and hold in corresponding Handler structures */
/*RC: Remove use of DO-WHILE loop in blw function */
NAV_DEVICE_MONITORED NAV_DISCOVERYMGR_GetDevFilters(PARAMBAG_PARAMETER_BAG parmbag)
{
    PARAMBAG_BAG_PARAMETER param_devfiltrs;
    PARAMBAG_API_STATUS  parambag_status = PARAMBAG_STATUS_NOT_OK;
    NAV_USHORT no_of_dev_filters = 0;
    NAV_BOOL loop_cond = NAV_FALSE;
    NAV_DEVICE_FILTER *nav_device_filter=NULL;
    USHORT filter_index = 0;
    NAV_DEVICE_MONITORED device_monitored = NAV_DMS_MEDIASHARE;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_GetDevFilters");
    NAV_LOG_ENTRY();

    do
    {
        /*open the param bag and get the number of device filter*/
        param_devfiltrs.type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_DISCOVERY_DEVICE_FILTER;

        param_devfiltrs.data.aggr_data.data = NAV_PORT_malloc(sizeof(NAV_DEVICE_FILTER));

        parambag_status = PARAMBAG_API_GetParameter(parmbag, &param_devfiltrs, 1);
        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                            "PARAMBAG_API_GetParameter parambag_status = 0X%X",
                            parambag_status));

        if((PARAMBAG_STATUS_OK != parambag_status) ||(PARAMBAG_PARAMETER_INVALID == param_devfiltrs.validity))
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "PARAMBAG_API_GetParameter failed "));
            break;
        }

        nav_device_filter = (NAV_DEVICE_FILTER*)(param_devfiltrs.data.aggr_data.data);
        no_of_dev_filters = nav_device_filter->number_of_device_filters;

        if(no_of_dev_filters > 1)
        {
            if(strstr((const char *)nav_device_filter->device_filters[filter_index].string, (const char *)"Yes") &&
               strstr((const char *)nav_device_filter->device_filters[filter_index + 1].string, (const char *)"NDS"))
            {
                device_monitored = NAV_DMS_MEDIASHARE_MRDVR;
            }
            else if(strstr((const char *)nav_device_filter->device_filters[filter_index].string, (const char *)"NDS") &&
                    strstr((const char *)nav_device_filter->device_filters[filter_index + 1].string, (const char *)"Yes"))
            {
                device_monitored = NAV_DMS_MEDIASHARE_MRDVR;
            }
            else if(strstr((const char *)nav_device_filter->device_filters[filter_index].string, (const char *)"NDS") &&
                    strstr((const char *)nav_device_filter->device_filters[filter_index + 1].string, (const char *)"Videoscape"))
            {
                device_monitored = NAV_DMS_MRDVR_VIDEOSCAPE;
            }
            else if(strstr((const char *)nav_device_filter->device_filters[filter_index].string, (const char *)"Videoscape") &&
               strstr((const char *)nav_device_filter->device_filters[filter_index + 1].string, (const char *)"NDS"))
            {
                device_monitored = NAV_DMS_MRDVR_VIDEOSCAPE;
            }
            /* As the manufacturer name is also one of the mandatory param for filtering authorized devices,
             * the below filter added to identify the Videoscape device with manufacturer name "CISCO".
             */
            else if(strstr((const char *)nav_device_filter->device_filters[filter_index].string, (const char *)"Videoscape") &&
               strstr((const char *)nav_device_filter->device_filters[filter_index + 1].string, (const char *)"CISCO"))
            {
                device_monitored = NAV_DMS_VIDEOSCAPE;
            }
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Device Type to be monitored: MRDVR & YES"));
        }
        else
        {
            if(strstr((const char *)nav_device_filter->device_filters[filter_index].string, (const char *)"Yes"))
            {
                NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Device Type to be monitored: YES alone "));
                device_monitored = NAV_DMS_MEDIASHARE;
            }
            else if(strstr((const char *)nav_device_filter->device_filters[filter_index].string, (const char *)"NDS"))
            {
                NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Device Type to be monitored: MRDVR alone"));
                device_monitored = NAV_DMS_MRDVR;
            }
            else if(strstr((const char *)nav_device_filter->device_filters[filter_index].string, (const char *)"CISCO"))
            {
                NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Device Type to be monitored: GATEWAY alone"));
                device_monitored = NAV_DMS_MEDIA_GATEWAY;
            }
            else if(strstr((const char *)nav_device_filter->device_filters[filter_index].string, (const char *)"Videoscape"))
            {
                NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Device Type to be monitored: Videoscape alone"));
                device_monitored = NAV_DMS_VIDEOSCAPE;
            }
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Device Type to be monitored: Default"));
        }
    }while(loop_cond);

    if(NULL != param_devfiltrs.data.aggr_data.data)
        NAV_PORT_free(param_devfiltrs.data.aggr_data.data);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Device Type to be monitored: %d", device_monitored));

    return device_monitored;
}
/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_IsDevMonitorModeValid
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 ******************************************************************************/
static NAV_BOOL NAV_DISCOVERYMGR_IsDevMonitorModeValid(NAV_DEVICE_MONITORED monitor_mode)
{/*CQ1461654*/
    NAV_BOOL ret_val = NAV_FALSE;

    if(monitor_mode < NAV_DMS_MAX)
    {
        ret_val = NAV_TRUE;
    }
    return ret_val;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_GetControlPointHandle
 *
 ******************************************************************************/
/*!
 *  \brief  This function returns Control Point handle created for Discovery operation
 *
 ******************************************************************************/
NAV_OPERATION_HANDLE NAV_DISCOVERYMGR_GetControlPointHandle(NAV_DEVICE_MONITORED monitor_mode)
{/*CQ1461654*/
    NAV_OPERATION_HANDLE cp_handle = NAV_INVALID_HANDLE;
    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_GetControlPointHandle");

    if(NAV_TRUE == NAV_DISCOVERYMGR_IsDevMonitorModeValid(monitor_mode))
    {
        cp_handle = upnp_discovery_handle[monitor_mode];
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                "Discovery ControlPoint Handle 0x%x for MonitorType:%d", cp_handle, monitor_mode));
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Received Invalid Monitor Mode : %d", monitor_mode));
    }

    return cp_handle;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_SetControlPointHandle
 *
 ******************************************************************************/
/*!
 *  \brief  This function updates the ControlPoint param handle managed at Navigator
 *
 ******************************************************************************/
void NAV_DISCOVERYMGR_SetControlPointHandle(NAV_OPERATION_HANDLE cp_handle, NAV_DEVICE_MONITORED monitor_mode)
{/*CQ1461654*/

    if(NAV_TRUE == NAV_DISCOVERYMGR_IsDevMonitorModeValid(monitor_mode))
    {
        upnp_discovery_handle[monitor_mode] = cp_handle;
    }
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_InitControlPoint
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 ******************************************************************************/
static NAV_LONG NAV_DISCOVERYMGR_InitControlPoint(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr)
{/*CQ1461654*/
    NAV_LONG upnpstatus = NAV_EC_SUCCESS;
    NAV_OPERATION_HANDLE cp_handle = NAV_INVALID_HANDLE;

    NAV_LOG_DECLARE_FUNCTION("NAV_CreateDiscoveryCPInstance");

    p_opr_hdlr->p_session->upnp_instance = NAV_INVALID_HANDLE;

    upnpstatus = NAV_WRAPPER_CreateControlPoint(&cp_handle);
    if(NAV_EC_SUCCESS == upnpstatus)
    {
        upnpstatus = NAV_WRAPPER_EnableControlPoint(cp_handle);
        if(NAV_EC_SUCCESS != upnpstatus)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"NAV_WRAPPER_EnableControlPoint failed"));

            (void)NAV_WRAPPER_DestroyControlPoint(cp_handle);
            cp_handle = NAV_INVALID_HANDLE;
        }
        else
        {
            p_opr_hdlr->p_session->upnp_instance = cp_handle;
        }
    }
    p_opr_hdlr->opr_error_code = (NAV_USHORT)upnpstatus;
    NAV_DISCOVERYMGR_SetControlPointHandle(cp_handle, p_opr_hdlr->appln_type);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                "Discovery Control point handle [0x%x - type:%d], upnpstatus:%d",
                p_opr_hdlr->p_session->upnp_instance,p_opr_hdlr->appln_type, p_opr_hdlr->opr_error_code));
    return upnpstatus;
}


/****************************************************************************
*
*  Function Name    :   NAV_DISCOVERYMGR_StartCMService
*  Description      :   Registers with SSM UPNP to monitor CM Service on Media
*                       Gateway device
*  Parameters       :
*  Returns          :   None
*
*****************************************************************************/
/*ULive01923642*/
static NAV_INT32 NAV_DISCOVERYMGR_StartCMService(NAV_OPERATION_HANDLE cp_handle, NAV_FP_DiscoveryUpnpCallBack callback_hdlr)
{
    return NAV_WRAPPER_MonitorServices(cp_handle,
                                       callback_hdlr,
                                       NAV_DEVICE_TYPE_MEDIA_GATEWAY,
                                       NAV_DEFUALT_MEDIA_GATEWAY_DEVICE_VERSION,
                                       NAV_DEFUALT_SERVICE_TYPE_CM,
                                       NAV_TRUE);
}

/****************************************************************************
*
*  Function Name    :   NAV_DISCOVERYMGR_StartAVTService
*  Description      :   Registers with SSM UPNP to monitor AVT Service on Media
*                       Gateway device
*  Parameters       :
*  Returns          :   None
*
*****************************************************************************/
/*ULive01923642*/
static NAV_INT32 NAV_DISCOVERYMGR_StartAVTService(NAV_OPERATION_HANDLE cp_handle, NAV_FP_DiscoveryUpnpCallBack callback_hdlr)
{
    return NAV_WRAPPER_MonitorServices(cp_handle,
                                       callback_hdlr,
                                       NAV_DEVICE_TYPE_MEDIA_GATEWAY,
                                       NAV_DEFUALT_MEDIA_GATEWAY_DEVICE_VERSION,
                                       NAV_DEFUALT_SERVICE_TYPE_AVT,
                                       NAV_TRUE);
}

/****************************************************************************
*
*  Function Name    :   NAV_DISCOVERYMGR_StartBMSService
*  Description      :   Registers with SSM UPNP to monitor BMS Service on Media
*                       Gateway device
*  Parameters       :
*  Returns          :   None
*
*****************************************************************************/
static NAV_INT32 NAV_DISCOVERYMGR_StartBMSService(NAV_OPERATION_HANDLE cp_handle, NAV_FP_DiscoveryUpnpCallBack callback_hdlr)
{
    return NAV_WRAPPER_MonitorServices(cp_handle,
                                       callback_hdlr,
                                       NAV_DEVICE_TYPE_MEDIA_GATEWAY,
                                       NAV_DEFUALT_MEDIA_GATEWAY_DEVICE_VERSION,
                                       NAV_DEFUALT_SERVICE_TYPE_BMS,
                                       NAV_TRUE);
}


static NAV_INT32 NAV_DISCOVERYMGR_StartXTVersityService(NAV_OPERATION_HANDLE cp_handle, NAV_FP_DiscoveryUpnpCallBack callback_hdlr)
{/*CQ01461654*/
    return NAV_WRAPPER_MonitorServices(cp_handle,
                                       callback_hdlr,
                                       NAV_DEFUALT_DEVICE_TYPE,
                                       NAV_DEFUALT_MEDIASHARE_DEVICE_VERSION,
                                       NAV_DEFUALT_SERVICE_TYPE_MEDIASHARE_METADATA,
                                       NAV_TRUE);
}

static NAV_INT32 NAV_DISCOVERYMGR_StartMediashareCDS(NAV_OPERATION_HANDLE cp_handle, NAV_FP_DiscoveryUpnpCallBack callback_hdlr)
{/*CQ01461654*/
    return NAV_WRAPPER_MonitorServices(cp_handle,
                                       callback_hdlr,
                                       NAV_DEFUALT_DEVICE_TYPE,
                                       NAV_DEFUALT_MEDIASHARE_DEVICE_VERSION,
                                       NAV_DEFUALT_SERVICE_TYPE_CDS,
                                       NAV_TRUE);
}

static NAV_API_STATUS NAV_DISCOVERYMGR_StartMediashareDevMonitor(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr)
{/*CQ01461654*/
    NAV_API_STATUS status = NAV_STATUS_OK;
    NAV_OPERATION_HANDLE cp_handle = NAV_INVALID_HANDLE;
    NAV_UBYTE lindex = 0;
    NAV_FP_DiscoveryUpnpCallBack p_callback_hdlr = (NAV_FP_DiscoveryUpnpCallBack)NAV_DISCOVERYMGR_UPNPCallBack;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_StartMediashareDevMonitor");

    p_opr_hdlr->opr_error_code = NAV_EC_SUCCESS;

    cp_handle = NAV_DISCOVERYMGR_GetControlPointHandle(p_opr_hdlr->appln_type);
    if(NAV_INVALID_HANDLE != cp_handle)
    {
        while((NAV_EC_SUCCESS == p_opr_hdlr->opr_error_code) && (NULL != NAV_FP_MonitorMediashareService[lindex]))
        {
            p_opr_hdlr->opr_error_code = NAV_FP_MonitorMediashareService[lindex](cp_handle,p_callback_hdlr);
            if(NAV_EC_SUCCESS != p_opr_hdlr->opr_error_code)
            {
                NAV_DISCOVERYMGR_DeInitControlPoint(cp_handle, p_opr_hdlr->appln_type);
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Failed to StartMonitor for Mediashare Services [%d - %d]",
                                 p_opr_hdlr->opr_error_code, lindex));
                status = NAV_STATUS_NOT_OK;
                break;
            }
            lindex++;
        }
    }
    return status;
}

static NAV_INT32 NAV_DISCOVERYMGR_StartMrdvrCDSService(NAV_OPERATION_HANDLE cp_handle, NAV_FP_DiscoveryUpnpCallBack callback_hdlr)
{/*CQ01461654*/
    return NAV_WRAPPER_MonitorServices(cp_handle,
                                       callback_hdlr,
                                       NAV_DEFUALT_DEVICE_TYPE,
                                       NAV_DEFUALT_MRDVR_DEVICE_VERSION,
                                       NAV_DEFUALT_SERVICE_TYPE_CDS,
                                       NAV_TRUE);
}

static NAV_INT32 NAV_DISCOVERYMGR_RescanMrdvrCDSService(NAV_OPERATION_HANDLE cp_handle)
{
    return NAV_WRAPPER_RescanServices(cp_handle);
}
static NAV_INT32 NAV_DISCOVERYMGR_StartGatewayVSOService(NAV_OPERATION_HANDLE cp_handle, NAV_FP_DiscoveryUpnpCallBack callback_hdlr)
{/*CQ01461654*/
    return NAV_WRAPPER_MonitorServices(cp_handle,
                                       callback_hdlr,
                                       NAV_DEVICE_TYPE_MEDIA_GATEWAY,
                                       NAV_DEFUALT_MEDIA_GATEWAY_DEVICE_VERSION,
                                       NAV_DEFUALT_SERVICE_TYPE_VSOAPI,
                                       NAV_TRUE);
}

static NAV_INT32 NAV_DISCOVERYMGR_StartVSOService(NAV_OPERATION_HANDLE cp_handle, NAV_FP_DiscoveryUpnpCallBack callback_hdlr)
{/*CQ01461654*/
    return NAV_WRAPPER_MonitorServices(cp_handle,
                                       callback_hdlr,
                                       NAV_DEVICE_TYPE_VIDEOSCAPE,
                                       NAV_DEFUALT_VIDEOSCAPE_DEVICE_VERSION,
                                       NAV_DEFUALT_SERVICE_TYPE_VSOAPI,
                                       NAV_TRUE);
}

#if defined(MRDVR_SRS_CLIENT)

static NAV_INT32 NAV_DISCOVERYMGR_StartMrdvrSRSService(NAV_OPERATION_HANDLE cp_handle, NAV_FP_DiscoveryUpnpCallBack callback_hdlr)
{
    return NAV_WRAPPER_MonitorServices(cp_handle,
                                       callback_hdlr,
                                       NAV_DEFUALT_DEVICE_TYPE,
                                       NAV_DEFUALT_MRDVR_DEVICE_VERSION,
                                       NAV_DEFUALT_SERVICE_TYPE_SRS,
                                       NAV_TRUE);
}

#endif /* MRDVR_SRS_CLIENT */

static NAV_API_STATUS NAV_DISCOVERYMGR_StartMrdvrDevMonitor(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr)
{/*CQ01461654*/
    NAV_API_STATUS status = NAV_STATUS_OK;
    NAV_OPERATION_HANDLE cp_handle = NAV_INVALID_HANDLE;
    NAV_UBYTE lindex = 0;
    NAV_FP_DiscoveryUpnpCallBack p_callback_hdlr = (NAV_FP_DiscoveryUpnpCallBack)NAV_DISCOVERYMGR_UPNPCallBack;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_StartMrdvrDevMonitor");

    p_opr_hdlr->opr_error_code = NAV_EC_SUCCESS;

    cp_handle = NAV_DISCOVERYMGR_GetControlPointHandle(p_opr_hdlr->appln_type);
    if(NAV_INVALID_HANDLE != cp_handle)
    {
        while((NAV_EC_SUCCESS == p_opr_hdlr->opr_error_code) && (NULL != NAV_FP_MonitorMrdvrService[lindex]))
        {
            p_opr_hdlr->opr_error_code = NAV_FP_MonitorMrdvrService[lindex](cp_handle,p_callback_hdlr);
            if(NAV_EC_SUCCESS != p_opr_hdlr->opr_error_code)
            {
                NAV_DISCOVERYMGR_DeInitControlPoint(cp_handle, p_opr_hdlr->appln_type);
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Failed to StartMonitor for MRDVR Services [%d - %d]",
                                 p_opr_hdlr->opr_error_code, lindex));
                status = NAV_STATUS_NOT_OK;
                break;
            }
            lindex++;
        }
    }
    return status;
}
static NAV_API_STATUS NAV_DISCOVERYMGR_RescanMrdvrDev(NAV_DISCOVERY_RESCAN_OPR_HDLR *p_opr_hdlr)
{
    NAV_API_STATUS status = NAV_STATUS_OK;
    NAV_OPERATION_HANDLE cp_handle = NAV_INVALID_HANDLE;
    NAV_UBYTE lindex = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_RescanMrdvrDev");

    p_opr_hdlr->opr_error_code = NAV_EC_SUCCESS;
    cp_handle = NAV_DISCOVERYMGR_GetControlPointHandle(p_opr_hdlr->appln_type);
    if(NAV_INVALID_HANDLE != cp_handle)
    {
        while((NAV_EC_SUCCESS == p_opr_hdlr->opr_error_code) && (NULL != NAV_FP_RescanMrdvrService[lindex]))
        {
            p_opr_hdlr->opr_error_code = NAV_FP_RescanMrdvrService[lindex](cp_handle);
            if(NAV_EC_SUCCESS != p_opr_hdlr->opr_error_code)
            {

                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Failed to ReSCan for MRDVR Services [%d - %d]",
                                 p_opr_hdlr->opr_error_code, lindex));
                status = NAV_STATUS_NOT_OK;
                break;
            }
            lindex++;
        }
    }
    return status;
}
static NAV_API_STATUS NAV_DISCOVERYMGR_StartHybridHNMonitor(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr)
{/*CQ01461654*/
    NAV_API_STATUS status = NAV_STATUS_OK;
    NAV_OPERATION_HANDLE cp_handle = NAV_INVALID_HANDLE;
    NAV_UBYTE lindex = 0;
    NAV_FP_DiscoveryUpnpCallBack p_callback_hdlr = (NAV_FP_DiscoveryUpnpCallBack)NAV_DISCOVERYMGR_UPNPCallBack;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_StartHybridHNMonitor");

    p_opr_hdlr->opr_error_code = NAV_EC_SUCCESS;

    cp_handle = NAV_DISCOVERYMGR_GetControlPointHandle(p_opr_hdlr->appln_type);
    if(NAV_INVALID_HANDLE != cp_handle)
    {
        while((NAV_EC_SUCCESS == p_opr_hdlr->opr_error_code) && (NULL != NAV_FP_MonitorHybridHNService[lindex]))
        {
            p_opr_hdlr->opr_error_code = NAV_FP_MonitorHybridHNService[lindex](cp_handle,p_callback_hdlr);
            if(NAV_EC_SUCCESS != p_opr_hdlr->opr_error_code)
            {
                NAV_DISCOVERYMGR_DeInitControlPoint(cp_handle, p_opr_hdlr->appln_type);

                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Failed to StartMonitor for HybridHN Services [%d - %d]",
                                 p_opr_hdlr->opr_error_code, lindex));
                status = NAV_STATUS_NOT_OK;
                break;
            }
            lindex++;
        }
    }
    return status;
}

/****************************************************************************
*
*  Function Name    :   NAV_DISCOVERYMGR_StartCMService
*  Description      :   Starts monitoring of Media Gateway Device
*  Parameters       :
*  Returns          :   None
*
*****************************************************************************/
/*ULive01923642*/
static NAV_API_STATUS NAV_DISCOVERYMGR_StartMediaGatewayMonitor(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr)
{
    NAV_API_STATUS status = NAV_STATUS_OK;
    NAV_OPERATION_HANDLE cp_handle = NAV_INVALID_HANDLE;
    NAV_UBYTE lindex = 0;
    NAV_FP_DiscoveryUpnpCallBack p_callback_hdlr = (NAV_FP_DiscoveryUpnpCallBack)NAV_DISCOVERYMGR_UPNPCallBack;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_StartMediaGatewayMonitor");

    p_opr_hdlr->opr_error_code = NAV_EC_SUCCESS;

    cp_handle = NAV_DISCOVERYMGR_GetControlPointHandle(p_opr_hdlr->appln_type);
    if(NAV_INVALID_HANDLE != cp_handle)
    {
        while((NAV_EC_SUCCESS == p_opr_hdlr->opr_error_code) && (NULL != NAV_FP_MonitorMediaGatewayService[lindex]))
        {
            p_opr_hdlr->opr_error_code = NAV_FP_MonitorMediaGatewayService[lindex](cp_handle,p_callback_hdlr);
            if(NAV_EC_SUCCESS != p_opr_hdlr->opr_error_code)
            {
                NAV_DISCOVERYMGR_DeInitControlPoint(cp_handle, p_opr_hdlr->appln_type);

                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Failed to StartMonitor for media gateway Services [%d - %d]",
                                 p_opr_hdlr->opr_error_code, lindex));
                status = NAV_STATUS_NOT_OK;
                break;
            }
            lindex++;
        }
    }
    return status;
}


static NAV_API_STATUS NAV_DISCOVERYMGR_StartVideoscapeMonitor(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr)
{/*CQ01461654*/
    NAV_API_STATUS status = NAV_STATUS_OK;
    NAV_OPERATION_HANDLE cp_handle = NAV_INVALID_HANDLE;
    NAV_UBYTE lindex = 0;
    NAV_FP_DiscoveryUpnpCallBack p_callback_hdlr = (NAV_FP_DiscoveryUpnpCallBack)NAV_DISCOVERYMGR_UPNPCallBack;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_StartVideoscapeMonitor");

    p_opr_hdlr->opr_error_code = NAV_EC_SUCCESS;

    cp_handle = NAV_DISCOVERYMGR_GetControlPointHandle(p_opr_hdlr->appln_type);
    if(NAV_INVALID_HANDLE != cp_handle)
    {
        while((NAV_EC_SUCCESS == p_opr_hdlr->opr_error_code) && (NULL != NAV_FP_MonitorVideoscapeService[lindex]))
        {
            p_opr_hdlr->opr_error_code = NAV_FP_MonitorVideoscapeService[lindex](cp_handle,p_callback_hdlr);
            if(NAV_EC_SUCCESS != p_opr_hdlr->opr_error_code)
            {
                NAV_DISCOVERYMGR_DeInitControlPoint(cp_handle, p_opr_hdlr->appln_type);
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Failed to StartMonitor for Videoscape Services [%d - %d]",
                                 p_opr_hdlr->opr_error_code, lindex));
                status = NAV_STATUS_NOT_OK;
                break;
            }
            lindex++;
        }
    }
    return status;
}


static NAV_API_STATUS NAV_DISCOVERYMGR_StartMRDVRVideoscapeMonitor(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr)
{/*CQ01461654*/
    NAV_API_STATUS status = NAV_STATUS_OK;
    NAV_OPERATION_HANDLE cp_handle = NAV_INVALID_HANDLE;
    NAV_UBYTE lindex = 0;
    NAV_FP_DiscoveryUpnpCallBack p_callback_hdlr = (NAV_FP_DiscoveryUpnpCallBack)NAV_DISCOVERYMGR_UPNPCallBack;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_StartMRDVRVideoscapeMonitor");

    p_opr_hdlr->opr_error_code = NAV_EC_SUCCESS;

    cp_handle = NAV_DISCOVERYMGR_GetControlPointHandle(p_opr_hdlr->appln_type);
    if(NAV_INVALID_HANDLE != cp_handle)
    {
        while((NAV_EC_SUCCESS == p_opr_hdlr->opr_error_code) && (NULL != NAV_FP_MonitorMRDVRVideoscapeService[lindex]))
        {
            p_opr_hdlr->opr_error_code = NAV_FP_MonitorMRDVRVideoscapeService[lindex](cp_handle,p_callback_hdlr);
            if(NAV_EC_SUCCESS != p_opr_hdlr->opr_error_code)
            {
                NAV_DISCOVERYMGR_DeInitControlPoint(cp_handle, p_opr_hdlr->appln_type);
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Failed to StartMonitor for MRDVR & Videoscape Services [%d - %d]",
                                 p_opr_hdlr->opr_error_code, lindex));
                status = NAV_STATUS_NOT_OK;
                break;
            }
            lindex++;
        }
    }
    return status;
}





/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_UPnPDiscoveryHandler
 *
 ******************************************************************************/
/*!
 *     \brief This is the handler function used to start the Navigator device discovery.
 *              This also invokes the callback function for this session at the end of the operation.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_UPnPDiscoveryHandler(NAV_DISCOVERY_OPR_HDLR *p_opr_hdlr)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_DISCOVERY_START_PL *startParam = p_opr_hdlr->p_start_payload;
    PARAMBAG_API_STATUS  parambag_status = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER param_timeout;
    NAV_UBYTE search_target[NAV_MAX_SEARCH_TARGET_LEN] = {0};
    void *tmr_handle; /*timer handle*/
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_UPnPDiscoveryHandler");
    NAV_LOG_ENTRY();

    do
    {
        if(NAV_TRUE != NAV_IsNavigationAllowed())
        {
            status = NAV_STATUS_NOT_INITIALIZED;
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL, "Navigator Operations are not allowed..."));
            break; /* Break DO-WHILE loop */
        }

        p_opr_hdlr->appln_type = NAV_DISCOVERYMGR_GetDevFilters(p_opr_hdlr->p_session->session_parameters);
        p_opr_hdlr->p_session->monitor_mode = p_opr_hdlr->appln_type;

        status = NAV_DISCOVERYMGR_CheckIfSearchexists(p_opr_hdlr->p_session,search_target);
        if (NAV_STATUS_OK == status)
        {
            /*if all the condition matches call the calback fucntion with notify type  NAV_DEV_RETRIEVE_LIST*/
            startParam->discovery_callback(startParam->discovery_handle,0,
                            NAV_DEV_RETRIEVE_LIST,NAV_API_TYPE_DISCOVERY,NAV_EC_SUCCESS);
            status = NAV_STATUS_OK;
            break;
        }
        else if (NAV_STATUS_INVALID_PARAMS == status)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Search target is not set and the status is  = 0%d",status));
        }

        memset(&param_timeout, 0, sizeof(PARAMBAG_BAG_PARAMETER));

        /*get the timeout*/
        /*open the param bag and get the timoeut set by the application*/
        param_timeout.type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
        parambag_status = PARAMBAG_API_GetParameter(p_opr_hdlr->p_session->session_parameters, &param_timeout, 1);
        if ( (PARAMBAG_STATUS_OK != parambag_status) ||(PARAMBAG_PARAMETER_INVALID == param_timeout.validity ))
        {
            /*If time out is not set then use the default time out value*/
            /* Once the request is made to UPNP , next request is allowed once current request time out occurs.
               Currently Nav , SSM_UPNP run parellel timer to sync , hence add 1 sec extra to ensure 
               UPNP has really completed the current request */
            param_timeout.data.int_value = NAV_DEFUALT_DISCOVERY_TIMEOUT + NAV_DISCOVERY_TIMEOUT_MARGIN;
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Discovery timeout not set, using the default timeout of %d",NAV_DEFUALT_DISCOVERY_TIMEOUT));
        }

        if(NAV_STATUS_OK != NAV_SetConfigParameters())
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Failed to set user agent and device filters to SSM_UPNP"));
            break;
        }

        /*CQ1461654*/
        p_opr_hdlr->opr_error_code = NAV_EC_SUCCESS;
        p_opr_hdlr->p_session->upnp_instance = NAV_DISCOVERYMGR_GetControlPointHandle(p_opr_hdlr->appln_type);
        if(NAV_INVALID_HANDLE == p_opr_hdlr->p_session->upnp_instance)
        {
            if(NAV_EC_SUCCESS != NAV_DISCOVERYMGR_InitControlPoint(p_opr_hdlr))
            {
                NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                            "Creation of Discovery ControlPoint instance failed..."));
                status =  NAV_STATUS_NOT_OK;
                break;
            }
        }
        /*CQ01461654: Initiate Device Monitoring */
        if(NULL != NAV_FP_StartDeviceMonitorHdlr[p_opr_hdlr->appln_type])
        {
            status = NAV_FP_StartDeviceMonitorHdlr[p_opr_hdlr->appln_type](p_opr_hdlr);
        }
        else
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "Device Monitoring is not supported in Navigator for Type:%d", p_opr_hdlr->appln_type));
            NAV_DISCOVERYMGR_DeInitControlPoint(p_opr_hdlr->p_session->upnp_instance, p_opr_hdlr->appln_type);
            break;
        }

        /*Currently this is planned to be handled in EPG*/
        /*Start the timer for device timeout monitoring */
        /* Post discover timeout event to Application after configured timeout */
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Alarm Staring Timer: %ld", OSTimeGet()));
        tmr_handle = NAV_PORT_SetAlarm((param_timeout.data.int_value * NAV_NUMBER_OF_TICS_PER_SECOND),
                                        NAV_DeviceTimeoutAlarmCallback);
        if (NULL == tmr_handle)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "NAV_PORT_SetAlarm failed"));
            NAV_DISCOVERYMGR_DeInitControlPoint(p_opr_hdlr->p_session->upnp_instance, p_opr_hdlr->appln_type);
            break; /* Break DO-WHILE loop */
        }
        p_opr_hdlr->p_session->tmr_hdl = tmr_handle;

        status = NAV_STATUS_ASYNC;
        p_opr_hdlr->p_session->current_state = NAV_DISC_REQUEST_SENT;

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "Navigator Discovery state is changes to NAV_DISC_REQUEST_SENT"));
    }while(loop_cond);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"return status = 0X%X",status));
    NAV_LOG_EXIT();

    return status;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_UPnPRescanHandler
 *
 ******************************************************************************/
/*!
 *     \brief This is the handler function used to start the Navigator device discovery.
 *              This also invokes the callback function for this session at the end of the operation.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_UPnPRescanHandler(NAV_DISCOVERY_RESCAN_OPR_HDLR *p_opr_hdlr)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_DISCOVERY_RESCAN_PL *startParam = p_opr_hdlr->p_start_payload;
    PARAMBAG_API_STATUS  parambag_status = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER param_timeout;
    void *tmr_handle; /*timer handle*/
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_UPnPRescanHandler");

    NAV_LOG_ENTRY();

    do
    {
        if(NAV_TRUE != NAV_IsNavigationAllowed())
        {
            status = NAV_STATUS_NOT_INITIALIZED;
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL, "Navigator Operations are not allowed..."));
            break; /* Break DO-WHILE loop */
        }

        if( p_opr_hdlr->p_session->tmr_hdl != NULL)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL, "Navigator Discovery in progress , Rescan cannot be started..."));           
            break;
        }
        p_opr_hdlr->appln_type = NAV_DISCOVERYMGR_GetDevFilters(p_opr_hdlr->p_session->session_parameters);
        p_opr_hdlr->p_session->monitor_mode = p_opr_hdlr->appln_type;

        memset(&param_timeout, 0, sizeof(PARAMBAG_BAG_PARAMETER));

        /*get the timeout*/
        /*open the param bag and get the timoeut set by the application*/
        param_timeout.type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_DISCOVERY_TIMEOUT;
        parambag_status = PARAMBAG_API_GetParameter(p_opr_hdlr->p_session->session_parameters, &param_timeout, 1);
        if ( (PARAMBAG_STATUS_OK != parambag_status) ||(PARAMBAG_PARAMETER_INVALID == param_timeout.validity ))
        {
            /*If time out is not set then use the default time out value*/
            /* Once the request is made to UPNP , next request is allowed once current request time out occurs.
               Currently Nav , SSM_UPNP run parellel timer to sync , hence add 1 sec extra to ensure 
               UPNP has really completed the current request */
            param_timeout.data.int_value = NAV_DEFUALT_DISCOVERY_TIMEOUT + NAV_DISCOVERY_TIMEOUT_MARGIN ;
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Discovery timeout not set, using the default timeout of %d",NAV_DEFUALT_DISCOVERY_TIMEOUT));
        }

        /*CQ1461654*/
        p_opr_hdlr->opr_error_code = NAV_EC_SUCCESS;
        p_opr_hdlr->p_session->upnp_instance = NAV_DISCOVERYMGR_GetControlPointHandle(p_opr_hdlr->appln_type);
        if(NAV_INVALID_HANDLE == p_opr_hdlr->p_session->upnp_instance)
        {
                NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                            "Control Point does not exist..."));
                status =  NAV_STATUS_NOT_OK;
                break;
        }
        /*Initiate Device Rescan */
        if(NULL != NAV_FP_RescanDeviceHdlr[p_opr_hdlr->appln_type])
        {
            status = NAV_FP_RescanDeviceHdlr[p_opr_hdlr->appln_type](p_opr_hdlr);
        }
        else
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "Device rescan is not supported in Navigator for Type:%d", p_opr_hdlr->appln_type));
            break;
        }

        /*Currently this is planned to be handled in EPG*/
        /*Start the timer for device timeout monitoring */
        /* Post discover timeout event to Application after configured timeout */
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Alarm Staring Timer: %ld", OSTimeGet()));
        tmr_handle = NAV_PORT_SetAlarm((param_timeout.data.int_value * NAV_NUMBER_OF_TICS_PER_SECOND),
                                        NAV_DeviceTimeoutAlarmCallback);
        if (NULL == tmr_handle)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "NAV_PORT_SetAlarm failed"));
            break; /* Break DO-WHILE loop */
        }
        p_opr_hdlr->p_session->tmr_hdl = tmr_handle;

        status = NAV_STATUS_ASYNC;
        p_opr_hdlr->p_session->current_state = NAV_DISC_RESCAN_SENT;

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "Navigator Discovery state is changes to NAV_DISC_RESCAN_SENT"));
    }while(loop_cond);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"return status = 0X%X",status));
    NAV_LOG_EXIT();

    return status;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_CheckIfSearchexists
 *
 ******************************************************************************/
/*!
 *     \brief This function cheks in the gloabl device list if a similar .
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If all the device filters are matching
 *                           2. NAV_STATUS_NOT_OK - If there is a mismatch in device filter.
 ******************************************************************************/
/*RC: Don't need to chk for NULL param within local static functions */
static NAV_API_STATUS NAV_DISCOVERYMGR_CheckIfSearchexists(NAV_DISC_SESSION  *sess_hdl,
        NAV_UBYTE* search_target)
{

    PARAMBAG_BAG_PARAMETER param_devtype;
    PARAMBAG_BAG_PARAMETER param_serchtarget;
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_API_STATUS ret_status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG session_parameters = sess_hdl->session_parameters;
    NAV_UBYTE *ret= NULL;
    PARAMBAG_API_STATUS  parambag_status = PARAMBAG_STATUS_NOT_OK;
    NAV_USHORT nav_index = NAV_INVALID_INDEX;
    NAV_USHORT tmp_dev_index;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_CheckIfSearchexists");
    NAV_LOG_ENTRY();

    do
    {
        /*parameter check for NULL*/
        if ( (NULL == sess_hdl) || (NULL == search_target))
        {
            ret_status = NAV_STATUS_INVALID_PARAMS;
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Invalid input params = 0X%X",status));
            break;
        }

        /*open the param bag and get the type of device*/
        param_devtype.type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_DISCOVERY_TYPE_OF_DEVICE;
        parambag_status = PARAMBAG_API_GetParameter(session_parameters, &param_devtype, 1);
        if((PARAMBAG_STATUS_OK != parambag_status) ||(PARAMBAG_PARAMETER_INVALID == param_devtype.validity))
        {
            ret_status = NAV_STATUS_INVALID_PARAMS;
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "PBag_GetParameter [DISCOVERY_TYPE_OF_DEVICE] failed and status = 0X%X",status));
            break;
        }

        /*open the param bag and get the search target and device filter*/
        param_serchtarget.type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_DISCOVERY_SEARCH_TARGET;
        param_serchtarget.data_type = PARAMBAG_PARAM_DATATYPE_STRING;
        param_serchtarget.data.string_data.string = NAV_PORT_malloc(NAV_MAX_SEARCH_TARGET_LEN);   /*The magical number needs to be removed*/
        if (param_serchtarget.data.string_data.string == NULL)
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL, "NAV_PORT_malloc failed"));
            status = NAV_STATUS_NOT_OK;
            break;
        }

#if 0 /*TODO: To be used when Appln sets search string in PBag*/
        parambag_status = PARAMBAG_API_GetParameter(session_parameters, &param_serchtarget, 1);
        if((PARAMBAG_STATUS_OK != parambag_status) || (PARAMBAG_PARAMETER_INVALID == param_serchtarget.validity))
        {/*CQ01461654*/
            ret_status = NAV_STATUS_INVALID_PARAMS;
            NAV_PORT_free(param_serchtarget.data.string_data.string);
            param_serchtarget.data.string_data.string = NULL;
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                                "PBag_GetParameter[DISCOVERY_SEARCH_TARGET] failed and status = 0X%X",status));
            break;
        }
#else
        parambag_status = PARAMBAG_API_GetParameter(session_parameters, &param_serchtarget, 1);
        if((PARAMBAG_STATUS_OK != parambag_status) || (PARAMBAG_PARAMETER_INVALID == param_serchtarget.validity))
        {/*CQ1256712: MRDVR_PH1_FIXES*/
            ret_status = NAV_STATUS_INVALID_PARAMS;
            /*NAV_PORT_free(param_serchtarget.data.string_data.string);*/
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                                "PARAMBAG_API_GetParameter failed and status = 0X%X",status));
            /*break; Don't break MRDVR_PH1_FIXES*/
        }
#endif
        /*Check if device type is DMS, if so add the default search target*/
        if(PARAMBAG_PARAMETER_INVALID == param_serchtarget.validity)
        {/*CQ1256712: MRDVR_PH1_FIXES*/
            NAV_STRCPY(param_serchtarget.data.string_data.string, NAV_DISCOVERYMGR_GetSearchTargetStr(sess_hdl->monitor_mode));
        }

        /*Copy the search target to the out param*/
        NAV_STRCPY(search_target,param_serchtarget.data.string_data.string);
        NAV_PORT_free(param_serchtarget.data.string_data.string);

        /*check if search target is "all"*/
        ret = (NAV_UBYTE *)strstr((const char *)search_target,(const char *)"ssdp:all");
        if (ret == NULL)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"search_target IF: \"%s\"",search_target));
            /*check for the search target*/
            status = NAV_DISCOVERYMGR_IsSearchTargetConfigured(session_parameters,search_target,&nav_index);
            if ( status == NAV_STATUS_OK)
            {
                ret_status = NAV_STATUS_OK;
                /*clear the old one and add the new index*/
                tmp_dev_index = sess_hdl->global_dev_list_indx[0];
                NAV_DISCOVERYMGR_ClearGlobalDevList(tmp_dev_index);
                NAV_DISCOVERYMGR_DecrementGlobalDevListInstanceReferenceCount(tmp_dev_index);
                sess_hdl->global_dev_list_indx[0] = nav_index;
                sess_hdl->observer = TRUE;
                break;
            }
        }
        else /*RC: [AI: Raghav] Remove the below section and confirm by testing */
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"search_target Else: \"%s\"",search_target));
            /*i.e if search target contains all, Check for both renderer and server*/
            /*Checking for servers*/
            status = NAV_DISCOVERYMGR_IsSearchTargetConfigured(session_parameters,(NAV_UBYTE *)NAV_DEFUALT_SEARCH_TARGET,&nav_index);
            if ( status != NAV_STATUS_OK)
            {
                ret_status = NAV_STATUS_NOT_OK;
            }

            /*If servers are found add the index to slot 0 and check for renderers*/
            /*clear the old one and add the new index*/
            tmp_dev_index = sess_hdl->global_dev_list_indx[0];
            NAV_DISCOVERYMGR_ClearGlobalDevList(tmp_dev_index);
            NAV_DISCOVERYMGR_DecrementGlobalDevListInstanceReferenceCount(tmp_dev_index);
            sess_hdl->global_dev_list_indx[0] = nav_index;
            sess_hdl->observer = TRUE;
            status = NAV_DISCOVERYMGR_IsSearchTargetConfigured(session_parameters,(NAV_UBYTE *)NAV_SEARCH_TARGET_RENDERER,&nav_index);
            if ( status == NAV_STATUS_OK)
            {
                /*If renderers are also found , call is successfull add both the index*/
                ret_status = NAV_STATUS_OK;
                sess_hdl->global_dev_list_indx[1] = nav_index;
                break;
            }
        }

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                            "Calling NAV_DISCOVERYMGR_UpdateSearchTarget. search_target: \"%s\"",
                            search_target));

        /*Update in Global device for the search target*/
        status = NAV_DISCOVERYMGR_UpdateSearchTarget(sess_hdl,search_target);
        if ( NAV_STATUS_OK != status )
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                            "NAV_DISCOVERYMGR_UpdateSearchTarget() failed [%d]", status));
            status = NAV_STATUS_NOT_OK;
            break;
        }

        status = NAV_DISCOVERYMGR_AddParambagInfo(sess_hdl);
        if(NAV_STATUS_OK != status)
            break;

    }while (loop_cond);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "return status = 0X%X",ret_status));
    NAV_LOG_EXIT();
    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_FilterUnAuthDevices
 *
 ******************************************************************************/
/*!
 *  \brief   This function filters DLNA messages from un-authorized servers.
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - Success case
 *                           2. NAV_STATUS_NOT_OK - Failure condition
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_FilterUnAuthDevices( NAV_DISC_SESSION *sess_hdl,
                                                            SYSTEMUTIL_XML_Document_t desc_doc)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_DEVICE_FILTER nav_device_filter = {0};
    USHORT l_index = 0;
    NAV_UBYTE *manufacturer = NULL;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_FilterUnAuthDevices");
    NAV_LOG_ENTRY();

    do
    {
        /* Fetch the Model Name entry from received Device description document */
        manufacturer = NAV_DlnaUtil_GetFirstDocumentItem(desc_doc, (const NAV_UBYTE *)NAV_MANUFACTURER_STR );
        if( NULL == manufacturer )
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            " Model Name entry does not present in Desc Document "));
            break; /* Break DO-WHILE loop */
        }
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Manufacturer Name:%s [XML Doc]", manufacturer));

        memset(&nav_device_filter, 0, sizeof(NAV_DEVICE_FILTER));

        if(NAV_STATUS_OK != NAV_COMMON_GetAggParamFromParamBag(sess_hdl->session_parameters,
                NAV_PARAM_TYPE_DISCOVERY_DEVICE_FILTER, &nav_device_filter))
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "Device Filter is not configured in ParamBag"));
            break; /* Break DO-WHILE loop */
        }

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"No of device filters: %d",nav_device_filter.number_of_device_filters));

        /* Perform Model-Name check and return corresponding status */
        for (l_index = 0; l_index < nav_device_filter.number_of_device_filters; l_index++)
        {
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"FromXML:%s, Configured[%d]: %s", manufacturer, l_index, nav_device_filter.device_filters[l_index].string));
            if (0 == NAV_STRCMP(manufacturer, nav_device_filter.device_filters[l_index].string))
            {
                NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"Device Filter Match found"));
                status = NAV_STATUS_OK;
                break;
            }
            else
            {
                NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                                    "Match not found. manufacturer: %s, device_filters[%d].string: %s",
                                    manufacturer,l_index,nav_device_filter.device_filters[l_index].string));
            }
        }
    }while(loop_cond);


    if(NULL != manufacturer)
    {/*TODO: This shall be updated whenever strdup is corrected in Navigator source */
        free( manufacturer );
    }

    NAV_LOG_EXIT();

    return status;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_FillServiceEntry
 *
 ******************************************************************************/
/*!
 *     \brief : This function fills the service entry to post event to Navigator task
 *
 *     \param[in]:  NAV_OPERATION_HANDLE - UPNP Wrapper Client Handle
 *                  SSM_UPNP_ClientServiceStruct* : Pointer to service entry
 *
 *     \return :
 *              NAV_DISCOVERY_SERVICE_DESCRIPTION * : Pointer to service entry event
 *              NULL : On failure
 ******************************************************************************/
static NAV_DISCOVERY_SERVICE_DESCRIPTION * NAV_DISCOVERYMGR_FillServiceEntry(
                                                        NAV_OPERATION_HANDLE session_id,
                                                        SSM_UPNP_ClientServiceStruct* service)
{
    NAV_DISCOVERY_SERVICE_DESCRIPTION * service_entry = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_FillServiceEntry");
    NAV_LOG_ENTRY();

    /* NOTE: Validation of incoming arguments is not required, as called from local function */
    if(NULL != service->device_udn)
    {/* Expect a valid device udn */
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Removing Device with UDN:[%s]", service->device_udn));
        service_entry = (NAV_DISCOVERY_SERVICE_DESCRIPTION *)NAV_PORT_malloc(sizeof(NAV_DISCOVERY_SERVICE_DESCRIPTION));
        if(NULL != service_entry)
        {
            /* NOTE: Copy memory pointers only, as source memory is also from same Navigator memory pool */
            service_entry->session_id = session_id;
            service_entry->service_handle = service->service_handle;

            strncpy((char *)service_entry->device_udn, (const char *)service->device_udn, NAV_MAX_UDN_LEN);
            service_entry->device_udn[NAV_MAX_UDN_LEN - 1] = '\0';
        }
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Received Device UDN is NULL..."));
    }
    NAV_LOG_EXIT();

    /*NOTE: Memory allocated for 'service_entry' shall be freed at the caller function */
    return service_entry;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_DeviceDesc_cb
 *
 ******************************************************************************/
/*!
 *     \brief : This function processes the UPNP Wrapper's device description
 *              callback response.
 *              It Validates the Devices (based on model name/friendly name)
 *              - If, filtering successed, then post event to Navigator task to add
 *               the device entry into Device list.
 *              - Else, remove the entry from Service list and ignore the event
 *
 *     \param[in]:
 *
 *     \return : None
 ******************************************************************************/
static void NAV_DISCOVERYMGR_DeviceDesc_cb( SSM_UPNP_ClientHdl client_handle,
                                            SSM_UPNP_ServiceHdl service_handle,
                                            SSM_UPNP_UserTag user_tag,
                                            char *base_url,
                                            char *xml_doc)
{
    OS_STATUS os_status = OS_FAILURE;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_DISCOVERY_CALLBACK_EVENT_PL * payload = NULL;
    NAV_DISCOVERY_EVENT_DATA_PL * event_payload = NULL;
    NAV_INT_PAYLOAD nav_task_payload;
    NAV_DEVICE_DESC_COOKIE * p_user_cookie = (NAV_DEVICE_DESC_COOKIE *)user_tag;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_DeviceDesc_cb");
    NAV_LOG_ENTRY();

    client_handle = client_handle; /*To avoid PC Lint warnings*/
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"[NAV_DISCOVERYMGR_DeviceDesc_cb][Navigator][Result]Callback for Device DescriptionDoc: %ld",
                        NAV_COMMON_GetRTCTics()));
    memset(&nav_task_payload, 0, sizeof(NAV_INT_PAYLOAD));

    do
    {
        if(NULL == xml_doc)
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL, "Reciev XML Dev Description document is NULL"));
            break; /* Break FOR loop */
        }

        /* Post device add event to Navigator worker task */
        /* Allocate memory for Discovery Service Event payload*/
        payload = (NAV_DISCOVERY_CALLBACK_EVENT_PL*)NAV_PORT_malloc(sizeof(NAV_DISCOVERY_CALLBACK_EVENT_PL));
        if (NULL == payload)
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL, "NAV_PORT_malloc failed for Discovery UPNP Callback"));
            break; /* Break FOR loop */
        }

        event_payload = (NAV_DISCOVERY_EVENT_DATA_PL *)NAV_PORT_malloc(sizeof(NAV_DISCOVERY_EVENT_DATA_PL));
        if (NULL == event_payload)
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL, "NAV_PORT_malloc failed for Discovery Event payload"));
            break; /* Break FOR loop */
        }

        event_payload->xml_doc = (NAV_UBYTE *)NAV_PORT_malloc(NAV_STRLEN(xml_doc) + 1);
        if(NULL == event_payload->xml_doc)
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL, "NAV_PORT_malloc failed for DeviceDesc XML doc"));
            break; /* Break FOR loop */
        }

        /* Fill event data details, memory of received callback params is within navigator context */
        event_payload->session_id = p_user_cookie->session_id;
        event_payload->service_handle = service_handle;
        NAV_STRCPY(event_payload->dev_udn, p_user_cookie->device_udn);
        NAV_STRCPY(event_payload->xml_doc, xml_doc);

        /* Update message payload parameter information */
        payload->event_cookie = (void *)p_user_cookie->session_id;
        payload->event_type = NAV_DISCOVERY_ADVERTISEMENT_ALIVE;
        payload->event_data = (void *) event_payload;

        nav_task_payload.type = NAV_INT_PAYLOAD_DISCOVERY_CB_EVENT;
        nav_task_payload.pHandler_param = (void *) payload;
        nav_task_payload.handler = NAV_DISCOVERYMGR_ProcessDeviceAdd ;

        /*post the handler to Navigator as this is in UPnP context and may be blocking the UPnP task*/
        os_status = OSQEasyPost(&nav_task_payload,
                                sizeof(NAV_INT_PAYLOAD),
                                NAV_EV_QUEUE,
                                OSGetTaskID(),
                                NAV_TASK_ID,
                                NAV_EV_NEW_WORK);
        if(OS_NO_ERR != os_status)
        {/* Post failure */
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                           "OSQEasyPost() Failure in Navigator [Error Code:%d]",
                           os_status));
            break; /* Break FOR loop */
        }

        nav_status = NAV_STATUS_OK;

    }while(loop_cond);


    if(NULL != p_user_cookie)
    {
        NAV_PORT_free(p_user_cookie);
    }

    if(NULL != base_url)
    {
        NAV_XML_FreeCallbackMemory((NAV_UBYTE *)base_url);
    }

    if(NULL != xml_doc)
    {
        NAV_XML_FreeCallbackMemory((NAV_UBYTE *)xml_doc);
    }

    if(NAV_STATUS_OK != nav_status)
    {
        if(NULL != payload)
        {
            NAV_PORT_free(payload);
        }

        if(NULL != event_payload)
        {
            if(NULL != event_payload->xml_doc)
            {
                NAV_PORT_free(event_payload->xml_doc);
            }

            NAV_PORT_free(event_payload);
        }
    }
    NAV_LOG_EXIT();
}


/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_ProcessServiceActiveEvent
 *
 ******************************************************************************/
/*!
 *     \brief : This function processes the Service Active callback update.
 *                  - Initiate request to fetch device description of service event
 *
 *     \param[in]:  SSM_UPNP_ClientHdl - UPNP Wrapper Client Handle
 *                  num_services : Number of service response events received
 *                  SSM_UPNP_ClientServiceStruct** : Pointer to service event respones
 *
 *     \return :
 *              NAV_STATUS_OK : On success
 *              NAV_STATUS_NOT_OK: On failure to process
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_ProcessServiceActiveEvent( NAV_OPERATION_HANDLE session_id,
                                                                  size_t num_services,
                                                                  SSM_UPNP_ClientServiceStruct** service_struct)
{/*CQ01461654*/
    OS_STATUS os_status = OS_FAILURE;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_DISCOVERY_CALLBACK_EVENT_PL * payload = NULL;
    NAV_DISCOVERY_SERVICE_DESCRIPTION * event_payload = NULL;
    NAV_INT_PAYLOAD nav_task_payload;
    NAV_UBYTE count ;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_ProcessServiceActiveEvent");
    NAV_LOG_ENTRY();
    memset(&nav_task_payload, 0, sizeof(NAV_INT_PAYLOAD));

    /* NOTE: Validation of incoming arguments is not required, as called from local function */


    /* Process all the service events */
    for(count = 0; count < num_services; count++)
    {
        /*Free Service Description XML Document*/
        SSM_UPNP_Client_XMLRelease(service_struct[count]->service_description);
        service_struct[count]->service_description = NULL;

        /* Post device add event to Navigator worker task */
        /* Allocate memory for Discovery Service Event payload*/
        payload = (NAV_DISCOVERY_CALLBACK_EVENT_PL*)NAV_PORT_malloc(sizeof(NAV_DISCOVERY_CALLBACK_EVENT_PL));
        if (NULL == payload)
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL, "NAV_PORT_malloc failed for Discovery UPNP Callback"));
            break; /* Break FOR loop */
        }

        event_payload = (NAV_DISCOVERY_SERVICE_DESCRIPTION *)NAV_PORT_malloc(sizeof(NAV_DISCOVERY_SERVICE_DESCRIPTION));
        if (NULL == event_payload)
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL, "NAV_PORT_malloc failed for Discovery Event payload"));
            break; /* Break FOR loop */
        }

        /* Fill event data details, memory of received callback params is within navigator context */
        event_payload->session_id    = session_id;
        event_payload->service_handle   = service_struct[count]->service_handle;
        NAV_STRCPY(event_payload->service_type,service_struct[count]->service_type);
        NAV_STRCPY(event_payload->device_udn,service_struct[count]->device_udn);

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Received service [%s] with handle [%d] for udn [%s]",\
                            service_struct[count]->service_type,
                            service_struct[count]->service_handle,
                            event_payload->device_udn));


        /* Update message payload parameter information */
        payload->event_cookie = (void *)session_id;
        payload->event_type = NAV_DISCOVERY_ADD_SERVICE;
        payload->event_data = (void *) event_payload;

        nav_task_payload.type = NAV_INT_PAYLOAD_DISCOVERY_ADD_SERVICE_EVENT;
        nav_task_payload.pHandler_param = (void *) payload;
        nav_task_payload.handler = NAV_DISCOVERYMGR_ProcessServiceAdd ;
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"[NAV_DISCOVERYMGR_ProcessServiceActiveEvent][SSM_UPNP][Result]End: %ld",
                            NAV_COMMON_GetRTCTics()));
        /*post the handler to Navigator as this is in UPnP context and may be blocking the UPnP task*/
        os_status = OSQEasyPost(&nav_task_payload,
                                sizeof(NAV_INT_PAYLOAD),
                                NAV_EV_QUEUE,
                                OSGetTaskID(),
                                NAV_TASK_ID,
                                NAV_EV_NEW_WORK);
        if(OS_NO_ERR != os_status)
        {/* Post failure */
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                           "OSQEasyPost() Failure in Navigator [Error Code:%d]", os_status));
            break; /* Break FOR loop */
        }

        nav_status = NAV_STATUS_OK;
    }

    if(NAV_STATUS_OK != nav_status)
    {
        if(NULL != payload)
        {
            NAV_PORT_free(payload);
        }
        if(NULL != event_payload)
        {
            NAV_PORT_free(event_payload);
        }
    }

    NAV_LOG_EXIT();
    return nav_status;
}


/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_ProcessServiceInActiveEvent
 *
 ******************************************************************************/
/*!
 *     \brief : This function processes the Service In-Active callback update.
 *              Operations:
 *                  - Post event to Navigator Worker thread to remove the entry
 *                    from device list.
 *
 *     \param[in]:  SSM_UPNP_ClientHdl - UPNP Wrapper Client Handle
 *                  num_services : Number of service response events received
 *                  SSM_UPNP_ClientServiceStruct** : Pointer to service event respones
 *                  service_status: Status of service response callback
 *
 *     \return :
 *              NAV_STATUS_OK : On success
 *              NAV_STATUS_NOT_OK: On failure to process
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_ProcessServiceInActiveEvent(NAV_OPERATION_HANDLE session_id,
                                                                   size_t num_services,
                                                                   SSM_UPNP_ClientServiceStruct** service_struct)
{
    OS_STATUS os_status = OS_FAILURE;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_UBYTE count ;
    NAV_DISCOVERY_CALLBACK_EVENT_PL * payload = NULL;
    NAV_DISCOVERY_SERVICE_DESCRIPTION *service_entry = NULL;
    NAV_INT_PAYLOAD nav_task_payload;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_ProcessServiceInActiveEvent");
    NAV_LOG_ENTRY();
    memset(&nav_task_payload, 0, sizeof(NAV_INT_PAYLOAD));

    /* NOTE: Validation of incoming arguments is not required, as called from local function */
    for(count = 0; count < num_services; count++)
    {
        /*Free Service Description XML Document*/
        SSM_UPNP_Client_XMLRelease(service_struct[count]->service_description);
        service_struct[count]->service_description = NULL;

        /* Allocate memory for Discovery Service Event payload*/
        payload = (NAV_DISCOVERY_CALLBACK_EVENT_PL*)NAV_PORT_malloc(sizeof(NAV_DISCOVERY_CALLBACK_EVENT_PL));
        if (NULL == payload)
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL, "NAV_PORT_malloc failed for Discovery UPNP Callback"));
            nav_status = NAV_STATUS_NOT_OK;
            break; /* Break FOR loop */
        }

        /* Fill Service event entry */
        service_entry = NAV_DISCOVERYMGR_FillServiceEntry(session_id, service_struct[count]);
        if(NULL == service_entry)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "Failed to fillup the Service entry payload "));
            nav_status = NAV_STATUS_NOT_OK;
            break; /* Break FOR loop */
        }

        /* Update message payload parameter information */
        payload->event_cookie = (void *)session_id;/*CQ01461654*/
        payload->event_type = NAV_DISCOVERY_ADVERTISEMENT_BYEBYE;
        payload->event_data = (void *) service_entry;

        nav_task_payload.type = NAV_INT_PAYLOAD_DISCOVERY_CB_EVENT;
        nav_task_payload.pHandler_param = (void *) payload;
        nav_task_payload.handler = NAV_DISCOVERYMGR_ProcessDeviceRemoval ;

        /*post the handler to Navigator as this is in UPnP context and may be blocking the UPnP task*/
        os_status = OSQEasyPost(&nav_task_payload,
                                sizeof(NAV_INT_PAYLOAD),
                                NAV_EV_QUEUE,
                                OSGetTaskID(),
                                NAV_TASK_ID,
                                NAV_EV_NEW_WORK);
        if(OS_NO_ERR != os_status)
        {/* Post failure */
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                           "OSQEasyPost() Failure in Navigator [Error Code:%d]",
                           os_status));
            nav_status = NAV_STATUS_NOT_OK;
            break; /* Break FOR loop */
        }

        nav_status = NAV_STATUS_OK;
    }

    if(NAV_STATUS_OK != nav_status)
    { /* Free the memory allocated for current un-posted entry, only */
        if(NULL != service_entry)
        {
            NAV_PORT_free(service_entry);
        }

        if(NULL != payload)
        {
            NAV_PORT_free(payload);
        }
    }

    NAV_LOG_EXIT();

    return nav_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_HandleDiscoveryResp
 *
 ******************************************************************************/
/*!
 *     \brief
 ******************************************************************************/
static void NAV_DISCOVERYMGR_HandleDiscoveryResp(SSM_UPNP_ClientHdl client_handle,
                                          NAV_OPERATION_HANDLE session_id,
                                          size_t num_services,
                                          SSM_UPNP_ClientServiceStruct** service_struct,
                                          SSM_UPNP_SERVICE_STATUS service_status )
{/*CQ01461654*/
    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_HandleDiscoveryResp");

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "Received Discovery Response for session [ClntHandle:0x%x, SessionId:0x%x, ServiceStatus:%d]",
                    client_handle, session_id, service_status));

    client_handle = client_handle; /*To avoid PC Lint warnings*/

    if(SSM_UPNP_SERVICE_STATUS_ACTIVE == service_status)
    {/* Active/New device service. Add to device list if filtering successed */
        if(NAV_STATUS_OK != NAV_DISCOVERYMGR_ProcessServiceActiveEvent(session_id,num_services,service_struct))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, " Failed to process Service Active Event"));
        }/*On failure, memory would be freed from above function only */
    }
    else if(SSM_UPNP_SERVICE_STATUS_INACTIVE == service_status)
    {
        if(NAV_STATUS_OK != NAV_DISCOVERYMGR_ProcessServiceInActiveEvent(session_id,num_services,service_struct))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, " Failed to process Service Active Event"));
        }/*On failure, memory would be freed from above function only */
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        " Received Un-Supported Service status [status:0x%x]", service_status));
    }
}
/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_UPNPCallBack
 *
 ******************************************************************************/
/*!
 *     \brief
 ******************************************************************************/
void NAV_DISCOVERYMGR_UPNPCallBack( SSM_UPNP_ClientHdl client_handle,
                                    size_t num_services,
                                    SSM_UPNP_ClientServiceStruct** service_struct,
                                    SSM_UPNP_SERVICE_STATUS service_status )
{/*CQ01461654*/
    NAV_DISC_SESSION *session_handle = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_UPNPCallBack");
    NAV_LOG_ENTRY();

  /* Reference:
   * We get a callback after the initial registration. In this case, all active services
   * are reported. The same happens if we request a rescan. Otherwise, only updates will
   * be received. In this case the (single) service can become active, or become inactive*/
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"[NAV_DISCOVERYMGR_UpnpCallBack][SSM_UPNP][Result]Update: %ld",
                        NAV_COMMON_GetRTCTics()));
    if(NULL != service_struct)
    {
        if(NAV_STATUS_OK == NAV_DISCOVERYMGR_GetSessionByClntHandle(client_handle,&session_handle))
        {
            NAV_DISCOVERYMGR_HandleDiscoveryResp(client_handle, session_handle->session_id,
                                                 num_services,service_struct,service_status);
        }
    }
    NAV_LOG_EXIT();
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_ProcessGetDevDescription
 *
 ******************************************************************************/
/*!
 *   \brief
 *
 *
 *   \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
static NAV_BOOL NAV_DISCOVERYMGR_ServiceAdditionSanityCheck(void *param1)
{
    return ((param1 == NULL)?(NAV_FALSE):(NAV_TRUE));
}

static NAV_BOOL ProcessServiceAdd_sanity(void *pHandler_param)
{
    NAV_DISCOVERY_SERVICE_DESCRIPTION * event_payload = NULL;

    if(!NAV_DISCOVERYMGR_ServiceAdditionSanityCheck(pHandler_param))
        return NAV_FALSE;

    /*Can even be a macro or a function*/
    event_payload = (NAV_DISCOVERY_SERVICE_DESCRIPTION *)((NAV_DISCOVERY_CALLBACK_EVENT_PL*)pHandler_param)->event_data;

    if(!NAV_DISCOVERYMGR_ServiceAdditionSanityCheck(event_payload))
        return NAV_FALSE;

    return NAV_TRUE;
}

NAV_API_STATUS NAV_DISCOVERYMGR_ProcessServiceAdd(NAV_INT_PAYLOAD_TYPE type, void* pHandler_param,
                                                         void *ret_handle)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_DISCOVERY_SERVICE_DESCRIPTION * event_payload = NULL;
    NAV_DISC_SESSION    *session_handle = NULL;
    NAV_BOOL is_device_desc_request_already_sent = NAV_FALSE;
    NAV_UBYTE max_num_devices = 0;
    NAV_BOOL loop_cond = NAV_FALSE;
    NAV_DEVICE_DESC_COOKIE * p_user_cookie = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_ProcessServiceAdd");
    NAV_LOG_ENTRY();

    type = type; /*To avoid PC Lint warnings*/
    ret_handle = ret_handle;/*To avoid PC Lint warnings*/

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"\r\n[NAV_DISCOVERYMGR_ProcessServiceAdd][Navigator][Result]Start: %ld\r\n", NAV_COMMON_GetRTCTics()));
    /* NOTE: Validation of incoming arguments is not required, as called from local function */

    /* Process the service event */
    do
    {
        event_payload = (NAV_DISCOVERY_SERVICE_DESCRIPTION *)((NAV_DISCOVERY_CALLBACK_EVENT_PL*)pHandler_param)->event_data;

        if(ProcessServiceAdd_sanity(pHandler_param) == NAV_FALSE)
        {
            break;
        }

        /* Get Discovery session handler corresponding to cookie */
        nav_status = NAV_DISCOVERYMGR_GetSessionByHandle(event_payload->session_id, &session_handle);
        if (NAV_STATUS_OK!= nav_status)
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL, "Invalid session handle passed"));
            break; /* Break DO-WHILE loop */
        }

        max_num_devices = get_max_num_devices(session_handle);


        if (NAV_IsMaxDeviceListReached(session_handle->global_dev_list_indx[0], max_num_devices))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "MAX number of devices exist in device list"));
            break; /* Break DO-WHILE loop */
        }
         /*check if device already exist in the list
                 if yes: dont sent devc desc fetch request(as already sent)
                 else  : sent devc desc fetch request
         */

        nav_status =  NAV_DeviceList_CheckIfDeviceExist(event_payload->device_udn,session_handle->global_dev_list_indx[0]);

        if( NAV_STATUS_OK == nav_status)
        {
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_CRITICAL,"request for devc desc already sent to SSM"));
            is_device_desc_request_already_sent = NAV_TRUE;
        }

        /* Add service details to device node of the device list */
        nav_status =  NAV_DISCOVERYMGR_AddServiceToDevList(event_payload);

        if(NAV_STATUS_OK != nav_status)
        {
           NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                               "Failed at add service details to device list"));
           break;  /* Break FOR loop */
        }


        if(!is_device_desc_request_already_sent)
        {
            p_user_cookie = (NAV_DEVICE_DESC_COOKIE *)NAV_PORT_malloc(sizeof(NAV_DEVICE_DESC_COOKIE));
            if(NULL == p_user_cookie)
            {
               NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                   "Memory allocation failure for UserCookie in Discovery cb"));
               break;  /* Break FOR loop */
            }
            memset(p_user_cookie, 0, sizeof(NAV_DEVICE_DESC_COOKIE));
            strncpy((char *)p_user_cookie->device_udn,(const char *)event_payload->device_udn, NAV_STRLEN(event_payload->device_udn));
            p_user_cookie->device_udn[NAV_MAX_UDN_LEN-1] = '\0';
            p_user_cookie->session_id = event_payload->session_id;
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"[NAV_DISCOVERYMGR_ProcessServiceAdd][Navigator][Result]Request For Device DescriptionDoc: %ld", NAV_COMMON_GetRTCTics()));
            /* Initiate request to fetch Device Description information */
            nav_status = NAV_WRAPPER_GetDeviceDescription(session_handle->upnp_instance,
                                                          event_payload->service_handle,
                                                          (SSM_UPNP_UserTag)p_user_cookie,
                                                          NAV_DISCOVERYMGR_DeviceDesc_cb);

            if(NAV_STATUS_OK != nav_status)
            {
               NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                   "Failed at get Device Description document from UPNP Wrapper"));
               break;  /* Break FOR loop */
            }
        }

        nav_status = NAV_STATUS_OK;
    }while(loop_cond);


    if(NAV_STATUS_OK != nav_status)
    {
        if(NULL != p_user_cookie)
        {
            NAV_PORT_free(p_user_cookie);
        }
    }

    if(NULL != pHandler_param)
    {
        if(NULL != event_payload)
        {
            NAV_PORT_free(event_payload);
        }
        NAV_PORT_free(pHandler_param);
    }

    NAV_LOG_EXIT();
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_AddServiceToDevList
 *
 ******************************************************************************/
/*!
 *     \brief This function is used to add service details to device node of the device list.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_AddServiceToDevList(NAV_DISCOVERY_SERVICE_DESCRIPTION *event_payload)
{
    NAV_API_STATUS   status = NAV_STATUS_NOT_OK;
    NAV_DISC_SESSION *session_handle = NULL;
    NAV_DEVICE       *p_device = NULL ;
    NAV_BOOL         new_device_flag = NAV_FALSE;
    NAV_BOOL         loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_AddServiceToDevList");
    NAV_LOG_ENTRY();

    do
    {
        /* Validate incoming function arguments */
        if(NULL == event_payload)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,  "Received argument Handler paramer is NULL"));
            break; /* Break DO-WHILE loop */
        }


        /* Get Discovery session handler corresponding to cookie */
        status = NAV_DISCOVERYMGR_GetSessionByHandle(event_payload->session_id, &session_handle);
        if (NAV_STATUS_OK!= status)
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL, "Invalid session handle passed"));
            break; /* Break DO-WHILE loop */
        }


        /* Fetch the device list index information */
        if(NAV_INVALID_INDEX == session_handle->global_dev_list_indx[0])
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL, "Invalid index or Session already terminated :"));
            break; /* Break DO-WHILE loop */
        }

        /* check if device with this UDN exist
                if yes
                use that device
                else
                malloc a new device
            */

        /*Seek for the device number*/
        status = NAV_DeviceList_GetDeviceFromUDN(session_handle->global_dev_list_indx[0],
                                                 event_payload->device_udn, &p_device);

        if(NAV_STATUS_OK != status)
        {
            p_device = (NAV_DEVICE *)NAV_PORT_malloc(sizeof(NAV_DEVICE));
            if (NULL == p_device)
            {
                NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL, "NAV_PORT_malloc failed for device in Discovery Event payload"));
                break; /* Break FOR loop */
            }
            new_device_flag = NAV_TRUE;
            memset(p_device,'\0',sizeof(NAV_DEVICE));
            strncpy((char *)p_device->device.udn, (const char *)event_payload->device_udn,NAV_MAX_UDN_LEN);
        }

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Adding service [%s] with handle [%d] for udn [%s] to list",
                            event_payload->service_type,
                            event_payload->service_handle,
                            event_payload->device_udn));

        /* add service to corresponding entry in dev list */
        if (NULL != strcasestr((const char *)event_payload->service_type,(const char *)all_cds_service))
        {
            p_device->device_specific_service.service_handle = event_payload->service_handle;
            p_device->cds_service_handle = event_payload->service_handle;
        }
        else if(NULL != strcasestr((const char *)event_payload->service_type,(const char *)all_metadata_service))
        {
            p_device->metadata_service.service_handle = event_payload->service_handle;
        }
        else if(NULL != strcasestr((const char *)event_payload->service_type,(const char *)all_ConnectioManager_service))
        {
            p_device->cm_service_handle = event_payload->service_handle;
        }
        else if(NULL != strcasestr((const char *)event_payload->service_type,(const char *)all_AVTransport_service))
        {
            p_device->avt_service_handle = event_payload->service_handle;
        }
        else if(NULL != strcasestr((const char *)event_payload->service_type,(const char *)all_BasicManagement_service))
        {
            p_device->bms_service_handle = event_payload->service_handle;
        }
        else if(NULL != strcasestr((const char *)event_payload->service_type,(const char *)all_srs_service))
        {
            p_device->srs_service.service_handle = event_payload->service_handle;
        }
        else if(NULL != strcasestr((const char *)event_payload->service_type,(const char *)all_vsoapi_service))
        {
            p_device->vsoapi_service_handle = event_payload->service_handle;
        }
        else
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL, "Unrecognised service type:%s",
                                                        event_payload->service_type));
            break;
        }

        /* Add device entry into the navigator device list */
        status =  NAV_DeviceList_UpdateDevice(p_device, session_handle->global_dev_list_indx[0]);

        if( NAV_STATUS_OK != status)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                             "NAV_DeviceList_AddDevice failed with status : 0X%X", status));
            break;
        }

    }while(loop_cond);


    if((NULL != p_device) && (NAV_TRUE == new_device_flag))
    {
        NAV_PORT_free(p_device);
    }

    NAV_LOG_EXIT();

    return status;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_ProcessDeviceAdd
 *
 ******************************************************************************/
/*!
 *     \brief This is the handler function used to stop the Navigator device discovery.
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_ProcessDeviceAdd(NAV_INT_PAYLOAD_TYPE type,void* pHandler_param,
                                                        void *ret_handle)
{
    NAV_BOOL loop_cond = NAV_FALSE;
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE cookie = 0;
    NAV_DISC_SESSION *session_handle = NULL;
    NAV_DEVICE  *p_device = NULL ;
    NAV_DISCOVERY_EVENT_DATA_PL * event_payload = NULL;
    SYSTEMUTIL_XML_Document_t desc_doc = NULL;
    NAV_ULONG device_number;
    DiscStartAuthenticationHdlr start_auth_hdlr = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_ProcessDeviceAdd");
    NAV_LOG_ENTRY();

    type = type; /*To avoid PC Lint warnings*/
    ret_handle = ret_handle; /*To avoid PC Lint warnings*/

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"\r\n[NAV_DISCOVERYMGR_ProcessDeviceAdd][Navigator][Result]Handling Device DescriptionDoc: %ld\r\n", NAV_COMMON_GetRTCTics()));
    do
    {
        /* Validate incoming function arguments */
        if(NULL == pHandler_param)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,  "Received argument Handler paramer is NULL"));
            break; /* Break DO-WHILE loop */
        }
        event_payload = (NAV_DISCOVERY_EVENT_DATA_PL *)((NAV_DISCOVERY_CALLBACK_EVENT_PL*)pHandler_param)->event_data;
        if(NULL == event_payload)
        {/* Received event payload should not be NULL*/
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL, "Received event payload argument is NULL"));
            break; /* Break DO-WHILE loop */
        }
        cookie = (NAV_OPERATION_HANDLE) ((NAV_DISCOVERY_CALLBACK_EVENT_PL*)pHandler_param)->event_cookie;

        /* Get Discovery session handler corresponding to cookie */
        status = NAV_DISCOVERYMGR_GetSessionByHandle(cookie, &session_handle);
        if (NAV_STATUS_OK!= status)
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL, "Invalid session handle passed"));
            break; /* Break DO-WHILE loop */
        }

        /* Fetch the device list index information */
        if(NAV_INVALID_INDEX == session_handle->global_dev_list_indx[0])
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL, "Invalid index or Session already terminated :"));
            break; /* Break DO-WHILE loop */
        }

        /* Update the session state*/
        session_handle->current_state = NAV_DEV_DESCRIPTION_REQUEST_SENT;

        /* check if device with this UDN exist
                if yes
                use that device
                else
                malloc a new device
            */


        /*Seek for the device number*/
        status = NAV_DeviceList_GetDeviceFromUDN(session_handle->global_dev_list_indx[0], event_payload->dev_udn, &p_device);
        if(NAV_STATUS_OK != status)
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL, "device not found in list for udn:%s",event_payload->dev_udn));
            break; /* Break loop */
        }


         /*Update the state*/
        session_handle->current_state = NAV_DEV_DESCRIPTION_PARSING;

        status = NAV_XML_ConvertStringToDoc(event_payload->xml_doc, &desc_doc);
        if(NAV_STATUS_OK != status)
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL, "NAV_XML_ConvertStringToDoc failed"));
            break; /* Break DO-WHILE loop */
        }

        /* Update Service handle */
        p_device->upnp_wrap_client_handle = session_handle->upnp_instance;


        if(NAV_STATUS_OK != NAV_DISCOVERYMGR_FilterUnAuthDevices(session_handle, desc_doc))
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "Device Filter Matching failed"));

            /* Remove the device from the list */
            NAV_DeviceList_RemoveDevice(session_handle->global_dev_list_indx[0],
                            p_device->device.udn, &device_number);
            status = NAV_STATUS_NOT_OK;
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                "Device num [%d] removed as unauthorized device udn[%s]",
                device_number, p_device->device.udn));
            break;
        }

/* ULive01723836 End */

        /* Parse device description */
        status = (NAV_API_STATUS) NAV_ParseDeviceDescription(p_device, desc_doc, event_payload->dev_udn);
        if( NAV_STATUS_OK != status)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                             "NAV_ParseDeviceDescription failed with status:0X%X",status));
            break;
        }

        /* Device will be ready but authorisation is not yet done */
        p_device->ready_to_use = NAV_TRUE;
        p_device->auth_status = NAV_DEVICE_AUTH_STATUS_INITAIL;

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Device List Index for Server: %d", session_handle->global_dev_list_indx[0]));
        /* Add device entry into the navigator device list */
        status =  NAV_DeviceList_UpdateDevice(p_device, session_handle->global_dev_list_indx[0]);
        if( NAV_STATUS_OK != status)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                             "NAV_DeviceList_AddDevice failed with status : 0X%X", status));
            break;
        }

        IPC_MILESTONE_NAV_LOG((NAV_TRACE_INFO_MILESTONE, "IPCMSB5 Device Discovered Device Type %s", p_device->device.device_type));

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"[NAV_DISCOVERYMGR_ProcessDeviceAdd][Navigator][Result]End: %ld", NAV_COMMON_GetRTCTics()));
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"[NAV_DISCOVERYMGR_ProcessDeviceAdd][Navigator] Added Device: %s", p_device->device.friendly_name));
#ifdef ENABLE_EXTD_DBG
        NAV_COMMON_PrintDeviceInfo(p_device);
#endif
        status = NAV_DISCOVERYMGR_GetStartAuthenticationHandler(p_device, &start_auth_hdlr);

        /* Calling the authentcation handler to find whether the deivce
           is authenticated or not */
        if ((start_auth_hdlr == NULL) || (status != NAV_STATUS_OK) ||
              (NAV_STATUS_OK != start_auth_hdlr(
                                     p_device->device.dev_ip_address,
                                     p_device->device.port_no,
                                     p_device->device.udn,
                                     cookie)))
        {
            NAV_DeviceList_RemoveDevice(session_handle->global_dev_list_indx[0],
                            p_device->device.udn, &device_number);
            status = NAV_STATUS_NOT_OK;
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL, "Device num [%d] removed as start authentication failed", device_number));
            break; /* Break DO-WHILE loop */
        }

        status = NAV_STATUS_OK;
#ifdef ENABLE_EXTD_DBG
        NAV_COMMON_PrintAddDeviceNotification(p_device);
#endif
    }while(loop_cond);

    if (NULL != desc_doc)
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Freeing Description Document"));
        SYSTEMUTIL_XML_Document_free(desc_doc);
        desc_doc = NULL;
    }

    if(NULL != pHandler_param)
    {
        if(NULL != event_payload)
        {
            if(NULL != event_payload->xml_doc)
            {
                NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Freeing event_payload->xml_doc"));
                NAV_PORT_free(event_payload->xml_doc);
            }
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Freeing event_payload"));
            NAV_PORT_free(event_payload);
        }
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Freeing pHandler_param"));
        NAV_PORT_free(pHandler_param);
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Return Status:%d", status));
    NAV_LOG_EXIT();

    return status;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_ProcessDeviceRemoval
 *
 ******************************************************************************/
/*!
 *     \brief This is the handler function for UPNP_DISCOVERY_ADVERTISEMENT_BYEBYE .
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful with the Un-Initialisation
 *                           2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
 *                               Navigator are not destroyed
 ******************************************************************************/
NAV_API_STATUS NAV_DISCOVERYMGR_ProcessDeviceRemoval(NAV_INT_PAYLOAD_TYPE payload_type,
                                                    void* pHandler_param, void *ret_handle)
{
    NAV_BOOL loop_cond = NAV_FALSE;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_OPERATION_HANDLE cookie = 0;
    NAV_DISCOVERY_SERVICE_DESCRIPTION * event_payload = NULL;
    NAV_DISC_SESSION *session_handle = NULL;
    NAV_ULONG   device_number;
    NAV_DEVICE* pDevice = NULL;
    DiscStopAuthenticationHdlr stop_auth_hdlr = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_ProcessDeviceRemoval");
    NAV_LOG_ENTRY();

    payload_type = payload_type; /*To avoid PC Lint warnings*/
    ret_handle = ret_handle; /*To avoid PC Lint warnings*/

    do
    {
        /* Validate incoming function arguments */
        if(NULL == pHandler_param)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                             "Received argument Handler paramer is NULL"));
            break; /* Break DO-WHILE loop */
        }
        event_payload = (NAV_DISCOVERY_SERVICE_DESCRIPTION *)((NAV_DISCOVERY_CALLBACK_EVENT_PL*)pHandler_param)->event_data;
        if(NULL == event_payload)
        {/* Expected valid data here */
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                             "Received event_data argument Handler paramer is NULL"));
            break; /* Break DO-WHILE loop */
        }
        /* Fetch data from payload *//*CQ01461654*/
        cookie = (NAV_OPERATION_HANDLE) ((NAV_DISCOVERY_CALLBACK_EVENT_PL*)pHandler_param)->event_cookie;

        /* Get Discovery session handler corresponding to cookie *//*CQ01461654*/
        nav_status = NAV_DISCOVERYMGR_GetSessionByHandle(cookie, &session_handle);
        if (NAV_STATUS_OK!= nav_status)
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL, "Invalid session handle passed"));
            break;
        }

        pDevice = (NAV_DEVICE*)NAV_PORT_malloc(sizeof(NAV_DEVICE));
        if(pDevice == NULL)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                             "No memory to allocate for device info"));
            break; /* Break DO-WHILE loop */
        }

         memset(pDevice, 0x00, sizeof(NAV_DEVICE));
 
         /*Seek for the device structure*/
         nav_status = NAV_DeviceList_GetDeviceInfoFromUDN(event_payload->device_udn, pDevice);
         if(NAV_STATUS_OK != nav_status)
         {
             NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL, "device not found in list for udn:%s",event_payload->device_udn));
             break; /* Break loop */
         }
 
         nav_status = NAV_DISCOVERYMGR_GetStopAuthenticationHandler(pDevice, &stop_auth_hdlr);
 
         if(stop_auth_hdlr && nav_status == NAV_STATUS_OK)
         {
             stop_auth_hdlr(event_payload->device_udn);
         }
 
         /*Firstly, update the state*/
         session_handle->current_state = NAV_DEV_UPDATE_DEVICE_REMOVED;
         NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                             "changing the state to NAV_DEV_UPDATE_DEVICE_REMOVED"));
 
         NAV_DeviceList_RemoveDevice( session_handle->global_dev_list_indx[0] ,
                                      event_payload->device_udn, &device_number );
         if( NAV_INVALID_HANDLE == device_number )
         {
             NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL, "Device doesnt exist "));
             break; /* Break DO-WHILE loop */
         }
 
         /* Update status back to the application */
         NAV_DISCOVERYMGR_InvokeCallback(session_handle,
                                         device_number,
                                         NAV_DEV_REMOVED,
                                         NAV_API_TYPE_DISCOVERY,
                                         NAV_EC_SUCCESS);
         nav_status = NAV_STATUS_OK;
 
         /* update the state*/
         session_handle->current_state = NAV_DEV_UPDATE_NOTIFICATION_SENT_TO_APP;			 
    }while(loop_cond);

    if(pDevice != NULL)
    {
        /*Free the device memory*/
        NAV_PORT_free(pDevice);
        pDevice = NULL;
    } 

    if(NULL != event_payload)
    {
        NAV_PORT_free(event_payload);
    }

    if(NULL != pHandler_param)
    {
        NAV_PORT_free(pHandler_param);
    }

    NAV_LOG_EXIT();

    return nav_status;
}


/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_StopMediashareMonitor
 *
 ******************************************************************************/
/*!
 *     \brief
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_StopMediashareMonitor(NAV_STOP_DISCOVERY_HDLR* p_stop_session)
{/*CQ01461654*/
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_LONG upnpstatus = NAV_EC_SUCCESS;
    NAV_OPERATION_HANDLE cp_handle = NAV_INVALID_HANDLE;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_StopMediashareMonitor");

    cp_handle = NAV_DISCOVERYMGR_GetControlPointHandle(p_stop_session->device_monitored);
    if(NAV_INVALID_HANDLE != cp_handle)
    {
        upnpstatus = NAV_WRAPPER_MonitorServices(cp_handle, NULL,
                                                 NAV_DEFUALT_DEVICE_TYPE,
                                                 NAV_DEFUALT_MEDIASHARE_DEVICE_VERSION,
                                                 NAV_DEFUALT_SERVICE_TYPE_MEDIASHARE_METADATA,
                                                 NAV_FALSE);
        if(NAV_EC_SUCCESS != upnpstatus)
        {
             NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                       "Failed to StopMonitor XTVersity Mediashare Services[err:%d]", upnpstatus));
             nav_status = NAV_STATUS_NOT_OK;
        }
        else
        {
             upnpstatus = NAV_WRAPPER_MonitorServices(cp_handle, NULL,
                                                 NAV_DEFUALT_DEVICE_TYPE,
                                                 NAV_DEFUALT_MEDIASHARE_DEVICE_VERSION,
                                                 NAV_DEFUALT_SERVICE_TYPE_CDS,
                                                 NAV_FALSE);
             if(NAV_EC_SUCCESS != upnpstatus)
             {
                 NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Failed to StopMonitor CDS Mediashare Services[err:%d]", upnpstatus));
                 nav_status =  NAV_STATUS_NOT_OK;
             }
        }
    }
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_StopMrdvrMonitor
 *
 ******************************************************************************/
/*!
 *     \brief
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_StopMrdvrMonitor(NAV_STOP_DISCOVERY_HDLR* p_stop_session)
{/*CQ01461654*/
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_LONG upnpstatus = NAV_EC_SUCCESS;
    NAV_OPERATION_HANDLE cp_handle = NAV_INVALID_HANDLE;
    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_StopMrdvrMonitor");

    cp_handle = NAV_DISCOVERYMGR_GetControlPointHandle(p_stop_session->device_monitored);
    if(NAV_INVALID_HANDLE != cp_handle)
    {
        upnpstatus = NAV_WRAPPER_MonitorServices(cp_handle, NULL,
                                     NAV_DEFUALT_DEVICE_TYPE,
                                     NAV_DEFUALT_MRDVR_DEVICE_VERSION,
                                     NAV_DEFUALT_SERVICE_TYPE_CDS,
                                     NAV_FALSE);
        if(NAV_EC_SUCCESS != upnpstatus)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Failed to StopMonitor CDS MRDVR Services[err:%d]", upnpstatus));
            nav_status = NAV_STATUS_NOT_OK;
        }
    }

    return nav_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_StopVideoscapeMonitor
 *
 ******************************************************************************/
/*!
 *     \brief
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_StopVideoscapeMonitor(NAV_STOP_DISCOVERY_HDLR* p_stop_session)
{/*CQ01461654*/
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_LONG upnpstatus = NAV_EC_SUCCESS;
    NAV_OPERATION_HANDLE cp_handle = NAV_INVALID_HANDLE;
    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_StopVideoscapeMonitor");

    cp_handle = NAV_DISCOVERYMGR_GetControlPointHandle(p_stop_session->device_monitored);
    if(NAV_INVALID_HANDLE != cp_handle)
    {
        upnpstatus = NAV_WRAPPER_MonitorServices(cp_handle, NULL,
                                     NAV_DEVICE_TYPE_VIDEOSCAPE,
                                     NAV_DEFUALT_VIDEOSCAPE_DEVICE_VERSION,
                                     NAV_DEFUALT_SERVICE_TYPE_VSOAPI,
                                     NAV_FALSE);
        if(NAV_EC_SUCCESS != upnpstatus)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Failed to StopMonitor VSOAPI Videoscape Services[err:%d]", upnpstatus));
            nav_status = NAV_STATUS_NOT_OK;
        }
    }
    return nav_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_StopMRDVRVideoscapeMonitor
 *
 ******************************************************************************/
/*!
 *     \brief
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_StopMRDVRVideoscapeMonitor(NAV_STOP_DISCOVERY_HDLR* p_stop_session)
{/*CQ01461654*/
    NAV_API_STATUS nav_status = NAV_STATUS_OK;

    nav_status = NAV_DISCOVERYMGR_StopMrdvrMonitor(p_stop_session);
    nav_status |= NAV_DISCOVERYMGR_StopVideoscapeMonitor(p_stop_session);

    return nav_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_StopHybridHNMonitor
 *
 ******************************************************************************/
/*!
 *     \brief
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_StopHybridHNMonitor(NAV_STOP_DISCOVERY_HDLR* p_stop_session)
{/*CQ01461654*/
    NAV_API_STATUS nav_status = NAV_STATUS_OK;

    nav_status = NAV_DISCOVERYMGR_StopMediashareMonitor(p_stop_session);
    nav_status |= NAV_DISCOVERYMGR_StopMrdvrMonitor(p_stop_session);

    return nav_status;
}
/******************************************************************************
 *
 *  Function Name : NAV_DISCOVERYMGR_StopMediaGatewayMonitor
 *
 ******************************************************************************/
/*!
 *     \brief
 *
 ******************************************************************************/
static NAV_API_STATUS NAV_DISCOVERYMGR_StopMediaGatewayMonitor(NAV_STOP_DISCOVERY_HDLR* p_stop_session)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_LONG upnpstatus = NAV_EC_SUCCESS;
    NAV_OPERATION_HANDLE cp_handle = NAV_INVALID_HANDLE;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_StopMediaGatewayMonitor");
    cp_handle = NAV_DISCOVERYMGR_GetControlPointHandle(p_stop_session->device_monitored);
    if(NAV_INVALID_HANDLE != cp_handle)
    {
        upnpstatus = NAV_WRAPPER_MonitorServices(cp_handle, NULL,
                                                 NAV_DEVICE_TYPE_MEDIA_GATEWAY,
                                                 NAV_DEFUALT_MEDIA_GATEWAY_DEVICE_VERSION,
                                                 NAV_DEFUALT_SERVICE_TYPE_CM,
                                                 NAV_FALSE);
        if(NAV_EC_SUCCESS != upnpstatus)
        {
             NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                       "Failed to StopMonitor ConnectionManager Services[err:%d]", upnpstatus));
             nav_status = NAV_STATUS_NOT_OK;
        }
        else
        {
             upnpstatus = NAV_WRAPPER_MonitorServices(cp_handle, NULL,
                                                 NAV_DEVICE_TYPE_MEDIA_GATEWAY,
                                                 NAV_DEFUALT_MEDIA_GATEWAY_DEVICE_VERSION,
                                                 NAV_DEFUALT_SERVICE_TYPE_AVT,
                                                 NAV_FALSE);
             if(NAV_EC_SUCCESS != upnpstatus)
             {
                 NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Failed to StopMonitor AVTransport Services[err:%d]", upnpstatus));
                 nav_status =  NAV_STATUS_NOT_OK;
             }
             else
             {
                 upnpstatus = NAV_WRAPPER_MonitorServices(cp_handle, NULL,
                                                 NAV_DEVICE_TYPE_MEDIA_GATEWAY,
                                                 NAV_DEFUALT_MEDIA_GATEWAY_DEVICE_VERSION,
                                                 NAV_DEFUALT_SERVICE_TYPE_BMS,
                                                 NAV_FALSE);
                 if(NAV_EC_SUCCESS != upnpstatus)
                 {
                     NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                            "Failed to StopMonitor BasicManagement Services[err:%d]", upnpstatus));
                     nav_status =  NAV_STATUS_NOT_OK;
                 }
             }
        }
    }
    return nav_status;
}

NAV_API_STATUS NAV_DISCOVERYMGR_UpnpUnint(NAV_STOP_DISCOVERY_HDLR* p_stop_session)
{/*CQ01461654*/
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_DISCOVERYMGR_UpnpUnint");
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                "Stopping DeviceMonitoring for Type: %d", p_stop_session->device_monitored));

    /*Unmonitor only if you are the actual initiator of sdiscovery*/
    if(p_stop_session->observer_flag)
    {
        if(NULL != NAV_FP_StopDeviceMonitorHdlr[p_stop_session->device_monitored])
        {
            nav_status = NAV_FP_StopDeviceMonitorHdlr[p_stop_session->device_monitored](p_stop_session);
        }
    }
    else
    {
        nav_status = NAV_STATUS_OK;
    }

    return nav_status;
}

/******************************************************************************
 *
 *  Function Name : NAV_SOAP_SetParamUpnpCallBack
 *
 ******************************************************************************/
/*!
 *     \brief This is the callback for Setparameter function
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful
 *
 ******************************************************************************/
void NAV_SOAP_SetParamUpnpCallBack( NAV_OPERATION_HANDLE client_handle,
                                    NAV_OPERATION_HANDLE service_handle,
                                    NAV_ULONG cookie,
                                    SYSTEM_STATUS ret_status,
                                    int32_t error_code,
                                    const char* error_text,
                                    SYSTEMUTIL_XML_Document_t action_result )
{
    NAV_LOG_DECLARE_FUNCTION("NAV_SOAP_SetParamUpnpCallBack");


    client_handle = client_handle;  /*To avoid PC Lint warnings*/
    service_handle = service_handle;/*To avoid PC Lint warnings*/
    cookie = cookie;                /*To avoid PC Lint warnings*/
    ret_status = ret_status;        /*To avoid PC Lint warnings*/
    error_code = error_code;        /*To avoid PC Lint warnings*/
    error_text = error_text;        /*To avoid PC Lint warnings*/

    /* Free the callback parameter memories */
    if(NULL != action_result)
    {
        SYSTEMUTIL_XML_Document_free(action_result);
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
        "Memory freed in NAV_SOAP_SetParamUpnpCallBack ..."));
}

NAV_API_STATUS NAV_SetObject_DecodeSimulthandle(NAV_ULONG s_index, NAV_SETOBJECT_PARAM  **psimult)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_UBYTE s_setobj_index = (NAV_UBYTE)s_index;

    NAV_LOG_DECLARE_FUNCTION("NAV_SetObject_DecodeSimulthandle");

    if((s_setobj_index < NAV_MAX_SIMULTANEOUS_BROWSE_REQUESTS) &&
       (s_setobj_index == g_simultaneous_setobject[s_setobj_index].index) &&
       (NAV_TRUE == g_simultaneous_setobject[s_setobj_index].in_use))
    {
        *psimult = &(g_simultaneous_setobject[s_setobj_index]);
        status = NAV_STATUS_OK;
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                "return status = %d [Session ID:%x]", status, s_setobj_index));

    return status;
}

void UpdateCaller(NAV_SET_PARAM_PAYLOAD *set_param_payload, NAV_API_STATUS status)
{
    if(NULL != set_param_payload->Setobjectvalue_Callback)
    {
        set_param_payload->Setobjectvalue_Callback(status, set_param_payload->user_ctx);
    }
}
NAV_API_STATUS NAV_SetObject_ProcessUpnpResponse( NAV_INT_PAYLOAD_TYPE payload_type, void* pHandler_param, void *ret_handle)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_UPNP_CALLBACK_PARAM *input = ((NAV_BROWSE_UPNP_CALLBACK_PARAM *)pHandler_param);
    NAV_SETOBJECT_PARAM  *upnp_cookie = NULL ;
    NAV_WRAPPER_ACTION_RESPONSE *upnp_event = (NAV_WRAPPER_ACTION_RESPONSE *) (input->event);
    NAV_INT32 error_code = upnp_event->error_code;

    payload_type = payload_type; /* To avoid PC Lint warnings*/
    ret_handle = ret_handle; /*To avoi PC Lint warnings*/

    if(NAV_STATUS_OK == NAV_SetObject_DecodeSimulthandle(((NAV_ULONG)(input->cookie)), (&upnp_cookie)))
    {
        if(NAV_EC_SUCCESS == error_code)
            status = NAV_STATUS_OK;
        UpdateCaller(upnp_cookie->set_param_payload, status);

        NAV_SetObject_RemoveSimulthandle((NAV_ULONG)(input->cookie));
    }

    Free_action_result_params(upnp_event->ActionResult, upnp_event, input);

    return status;
}

NAV_API_STATUS AllocateRequired_Memory(NAV_BROWSE_UPNP_CALLBACK_PARAM **payload, NAV_WRAPPER_ACTION_RESPONSE **upnp_event)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BOOL loop_cond =NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_SetObject_Browse_UpnpCallBack");
    NAV_LOG_ENTRY();
    do
    {
        (*payload) = (NAV_BROWSE_UPNP_CALLBACK_PARAM *) NAV_PORT_malloc(sizeof(NAV_BROWSE_UPNP_CALLBACK_PARAM));
        if(NULL == (*payload))
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Memory Allocation Failure for Payload - UPNP Callback"));
            break; /* Break DO-WHILE loop */
        }

        (*upnp_event) = (NAV_WRAPPER_ACTION_RESPONSE *) NAV_PORT_malloc(sizeof(NAV_WRAPPER_ACTION_RESPONSE));
        if(NULL == (*upnp_event))
        {
            NAV_PORT_free(*payload);
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Memory Allocation Failure for Event - UPNP Callback"));
            break; /* Break DO-WHILE loop */
        }
        status = NAV_STATUS_OK;
    }while(loop_cond);

    NAV_LOG_EXIT();

    return status;
}


/******************************************************************************
 *
 *  Function Name : NAV_SOAP_SetObjectUpnpCallBack
 *
 ******************************************************************************/
/*!
 *     \brief This is the callback for Setparameter function
 *
 *
 *      \return  Returns the status of the request as NAV_API_STATUS.
 *                  Possible values are
 *                           1. NAV_STATUS_OK - If succesful
 *
 ******************************************************************************/
void NAV_SOAP_SetObjectUpnpCallBack( NAV_OPERATION_HANDLE client_handle,
                                    NAV_OPERATION_HANDLE service_handle,
                                    NAV_ULONG cookie,
                                    SYSTEM_STATUS ret_status,
                                    int32_t error_code,
                                    const char* error_text,
                                    SYSTEMUTIL_XML_Document_t action_result )
{
    NAV_API_STATUS  status = NAV_STATUS_NOT_OK; /* Do not alter the initial values */
    NAV_BROWSE_UPNP_CALLBACK_PARAM *payload = NULL;
    NAV_INT_PAYLOAD nav_task_payload;
    NAV_WRAPPER_ACTION_RESPONSE *upnp_event = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_SetObject_Browse_UpnpCallBack");
    NAV_LOG_ENTRY();

    memset(&nav_task_payload, 0, sizeof(NAV_INT_PAYLOAD));
    error_text = error_text; /*To avoid PC Lint warnings*/

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "cookie is %d", cookie));

    if(NAV_STATUS_OK == AllocateRequired_Memory(&payload, &upnp_event))
    {
        Prepare_upnp_event(upnp_event, error_code, ret_status, action_result, cookie, service_handle, client_handle);
        Prepare_Action_callback_data(payload, cookie, upnp_event);
        PrepareWorkerThread_Payload(&nav_task_payload, (NAV_INT_PAYLOAD_TYPE)NAV_SETOBJECT_CONTROL_ACTION_COMPLETE,
                                                              (void *) payload, NAV_SetObject_ProcessUpnpResponse);
        status = PostToNavigator_Task(&nav_task_payload, NAV_FALSE);
    }
    if(NAV_STATUS_ASYNC != status)
    { /* Free the local host memory allocated for response */
        NAV_SetObject_RemoveSimulthandle(cookie);
        Free_action_result_params(action_result, upnp_event, payload);
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Return Status:%d", status));
    NAV_LOG_EXIT();
    return ;
}


/*************************** Browse UPNP Functions *****************************/

/******************************************************************************
 *
 *  Function Name : NAV_SOAP_UpnpCallBack
 *
 ******************************************************************************/
/*!
 *  \brief    : This is the UPnP call back function for browse response. This is
 *              called in the UPNP task context.
 *
 *  \param[in]: event_type   - type of payload
 *              event - actual response of the action
 *              cookie - index of global simultaneous browse array
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                 NAV_STATUS_OK - Successfully handled Browse response call back.
 *                                 Posted event to Navigator task successfully.
 *                 NAV_STATUS_NOT_OK - Failded to handle UPNP Browse response
 *                                 call back. No indication is updated to Navigator
 *                                 task.
 ******************************************************************************/
void NAV_SOAP_UpnpCallBack( NAV_OPERATION_HANDLE client_handle,
                            NAV_OPERATION_HANDLE service_handle,
                            NAV_ULONG cookie,
                            SYSTEM_STATUS ret_status,
                            int32_t error_code,
                            const char* error_text,
                            SYSTEMUTIL_XML_Document_t action_result )
{
    NAV_API_STATUS  status = NAV_STATUS_NOT_OK; /* Do not alter the initial values */
    OS_STATUS os_status = OS_FAILURE;
    NAV_BROWSE_UPNP_CALLBACK_PARAM *payload = NULL;
    NAV_INT_PAYLOAD nav_task_payload;
    NAV_WRAPPER_ACTION_RESPONSE *upnp_event = NULL;
    NAV_BROWSEMGR_BROWSE_PARAM  *browse_session = NULL ;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_SOAP_UpnpCallBack");
    NAV_LOG_ENTRY();
    memset(&nav_task_payload, 0, sizeof(NAV_INT_PAYLOAD));

    error_text = error_text; /*To avoid PC Lint warnings*/

    do
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "cookie is 0x[%x]", cookie));

        /* Decode browse session using the event cookie */
        status = NAV_BROWSEMGR_DecodeSessionHdl(cookie, (&browse_session));
        if(NAV_STATUS_OK != status)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Failed to Decode session handle [Status:%d :: Handle: Ox%X]",
                        status, ((NAV_OPERATION_HANDLE)cookie) ));
            break; /* Break DO-WHILE loop */
        }

        /* Store received data from UPNP response */
        payload = (NAV_BROWSE_UPNP_CALLBACK_PARAM *) NAV_PORT_malloc(sizeof(NAV_BROWSE_UPNP_CALLBACK_PARAM));
        if(NULL == payload)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                        "Memory Allocation Failure for Payload - UPNP Callback for Browser session"));

            /* Remove entry from global browse array */
            NAV_BROWSEMGR_RemoveSimlSubBrwsrSesssion(browse_session->uniqueid_index);
            break; /* Break DO-WHILE loop */
        }

        upnp_event = (NAV_WRAPPER_ACTION_RESPONSE *) NAV_PORT_malloc(sizeof(NAV_WRAPPER_ACTION_RESPONSE));
        if(NULL == upnp_event)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                        "Memory Allocation Failure for Event - UPNP Callback for Browser session"));

            /* Remove entry from global browse array */
            NAV_BROWSEMGR_RemoveSimlSubBrwsrSesssion(browse_session->uniqueid_index);
            break; /* Break DO-WHILE loop */
        }

        /* Store the UPNP Response */
        upnp_event->ActionResult = action_result;
        upnp_event->error_code = error_code;
        upnp_event->ret_status = ret_status;
        upnp_event->cookie = cookie;
        upnp_event->service_handle = service_handle;
        upnp_event->client_handle = client_handle;

        /* Update Message payload parameters */
        payload->cookie = (void *) cookie;
        payload->event  = (void *) upnp_event;
        payload->event_type = (NAV_UINT32)NAV_BROWSE_CONTROL_ACTION_COMPLETE;

        nav_task_payload.type = (NAV_INT_PAYLOAD_TYPE)NAV_BROWSE_CONTROL_ACTION_COMPLETE;
        nav_task_payload.pHandler_param = (void *) payload;
        nav_task_payload.handler = NAV_SOAP_ProcessUpnpResponse;

        /*post the handler to Navigator as this is in UPnP context and may be blocking the UPnP task*/
        os_status = OSQEasyPost( &nav_task_payload,
                                 sizeof(NAV_INT_PAYLOAD),
                                 NAV_EV_QUEUE,
                                 OSGetTaskID(),
                                 NAV_TASK_ID,
                                 NAV_EV_NEW_WORK);
        if(OS_NO_ERR != os_status)
        {/* Post failure */
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                           "OSQEasyPost() Failure - UPNP Browse response [Err:%d]", os_status));
            /* Remove entry from global browse array */
            NAV_BROWSEMGR_RemoveSimlSubBrwsrSesssion(browse_session->uniqueid_index);
            break; /* Break DO-WHILE loop */
        }

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Successfully posted UPNP Callback event to Navigator task"));

        status = NAV_STATUS_OK;
    }while(loop_cond);

    if(NAV_STATUS_OK != status)
    { /* Free the local host memory allocated for response */

        if(NULL != action_result)
        {
            SYSTEMUTIL_XML_Document_free(action_result);
        }

        if(NULL != upnp_event)
        {
            NAV_PORT_free(upnp_event);
        }

        if(NULL != payload)
        {
            NAV_PORT_free(payload);
        }
    }

    NAV_LOG_EXIT();

    return ;
}

void Prepare_upnp_event(NAV_WRAPPER_ACTION_RESPONSE *upnp_event,
                                                       int32_t error_code,
                                                       SYSTEM_STATUS ret_status,
                                                        SYSTEMUTIL_XML_Document_t action_result,
                                                        NAV_ULONG cookie,
                                                        NAV_OPERATION_HANDLE service_handle,
                                                        NAV_OPERATION_HANDLE client_handle)
{
    upnp_event->ActionResult = action_result;
    upnp_event->error_code = error_code;
    upnp_event->ret_status = ret_status;
    upnp_event->cookie = cookie;
    upnp_event->service_handle = service_handle;
    upnp_event->client_handle = client_handle;
}

void Prepare_Action_callback_data(NAV_BROWSE_UPNP_CALLBACK_PARAM *payload,
                                                                           NAV_ULONG cookie,
                                                                           NAV_WRAPPER_ACTION_RESPONSE *upnp_event)
{
    /* Update Message payload parameters */
    payload->cookie = (void *) cookie;
    payload->event  = (void *) upnp_event;
    payload->event_type = (NAV_UINT32)NAV_BROWSE_CONTROL_ACTION_COMPLETE;
}

void Free_action_result_params(SYSTEMUTIL_XML_Document_t action_result,
                                                                     NAV_WRAPPER_ACTION_RESPONSE *upnp_event,
                                                                     NAV_BROWSE_UPNP_CALLBACK_PARAM *payload)
{
    if(NULL != action_result)
    {
        SYSTEMUTIL_XML_Document_free(action_result);
    }

    if(NULL != upnp_event)
    {
        NAV_PORT_free(upnp_event);
    }

    if(NULL != payload)
    {
        NAV_PORT_free(payload);
    }
}

void NAV_SetObject_Browse_UpnpCallBack( NAV_OPERATION_HANDLE client_handle,
                            NAV_OPERATION_HANDLE service_handle,
                            NAV_ULONG cookie,
                            SYSTEM_STATUS ret_status,
                            int32_t error_code,
                            const char* error_text,
                            SYSTEMUTIL_XML_Document_t action_result )
{
    NAV_API_STATUS  status = NAV_STATUS_NOT_OK; /* Do not alter the initial values */
    NAV_BROWSE_UPNP_CALLBACK_PARAM *payload = NULL;
    NAV_INT_PAYLOAD nav_task_payload;
    NAV_WRAPPER_ACTION_RESPONSE *upnp_event = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_SetObject_Browse_UpnpCallBack");
    NAV_LOG_ENTRY();
    memset(&nav_task_payload, 0, sizeof(NAV_INT_PAYLOAD));

    error_text = error_text; /*To avoid PC Lint warnings*/

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "cookie is %d", cookie));

    if(NAV_STATUS_OK == AllocateRequired_Memory(&payload, &upnp_event))
    {
        Prepare_upnp_event(upnp_event, error_code, ret_status, action_result, cookie, service_handle, client_handle);

        Prepare_Action_callback_data(payload, cookie, upnp_event);

        PrepareWorkerThread_Payload(&nav_task_payload, (NAV_INT_PAYLOAD_TYPE)NAV_BROWSE_CONTROL_ACTION_COMPLETE,
                                                              (void *) payload, NAV_SetObject_Browse_ProcessUpnpResponse);

        status = PostToNavigator_Task(&nav_task_payload, NAV_FALSE);
    }

    if(NAV_STATUS_ASYNC != status)
    { /* Free the local host memory allocated for response */
        NAV_SetObject_RemoveSimulthandle(cookie);
        Free_action_result_params(action_result, upnp_event, payload);
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Return Status:%d", status));
    NAV_LOG_EXIT();

    return ;
}




/*******************************************************************************
 *
 *  Function Name : NAV_SOAP_ProcessUpnpResponse
 *
 *******************************************************************************/
/*!
 *  \brief    : This is the Navigator Task's handler function to handle Browse response
 *
 *  \param[in]: payload_type   - type of payload
 *              pHandler_param - actual response of the action
 *
 *  \return   : NAV_USHORT
 *               NAV_STATUS_NOT_OK - Failed to update Browse response to Application
 *               NAV_STATUS_OK - Successfully updated Browse resposne status to application.
 *******************************************************************************/
NAV_API_STATUS NAV_SOAP_ProcessUpnpResponse( NAV_INT_PAYLOAD_TYPE payload_type, void* pHandler_param, void *ret_handle)
{
    NAV_BOOL loop_cond = NAV_FALSE;
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_UPNP_CALLBACK_PARAM *input = ((NAV_BROWSE_UPNP_CALLBACK_PARAM *)pHandler_param);
    NAV_BROWSEMGR_BROWSE_PARAM  *upnp_cookie = NULL ;
    NAV_WRAPPER_ACTION_RESPONSE *upnp_event = (NAV_WRAPPER_ACTION_RESPONSE *) (input->event);
    NAV_INT32 error_code = upnp_event->error_code;
    NAV_BROWSE_RESPONSE browse_response;   /* Updated Object data */
    PARAMBAG_API_STATUS parambag_status = PARAMBAG_STATUS_NOT_OK; /* Do not alter initial status */
    NAV_PARTIAL_DEVICE_INFO *partial_dev_info;
    PARAMBAG_BAG_PARAMETER param_device_info;
    NAV_ACTION_RESULT_FORMAT_DATA result_data;/*ULive01723356*/

    NAV_LOG_DECLARE_FUNCTION("NAV_SOAP_ProcessUpnpResponse");
    NAV_LOG_ENTRY();

    payload_type = payload_type;/*To avoid PC Lint warnings*/
    ret_handle = ret_handle; /*To avoid PC Lint warnings*/

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"UPNP Event Details: [Error Code:%d]", error_code));

    memset(&browse_response, 0, sizeof(NAV_BROWSE_RESPONSE));
    memset(&param_device_info, 0, sizeof(PARAMBAG_BAG_PARAMETER));
    memset(&result_data, 0, sizeof(NAV_ACTION_RESULT_FORMAT_DATA)); /*ULive01723356*/

    do
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "cookie is %d", ((NAV_OPERATION_HANDLE)(input->cookie))));

        status = NAV_BROWSEMGR_DecodeSessionHdl(((NAV_ULONG)(input->cookie)), (&upnp_cookie));
        if((NAV_API_STATUS)NAV_STATUS_OK != status)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Failed to Decode session handle [Status:%d - Handle: Ox%X]",
                        status, ((NAV_OPERATION_HANDLE)(input->cookie)) ));

            break; /* Break DO-WHILE loop */
        }

        if(NULL == NAV_BROWSEMGR_GetSessionInfo(upnp_cookie->session_handle))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Browse request is already destroyed for session:0x%x",
                             upnp_cookie->session_handle));
            NAV_BROWSEMGR_RemoveSimlSubBrwsrSesssion(upnp_cookie->uniqueid_index);
            break;
        }

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"UPNP Cookie Details:[mapping-structure]"));
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "[Session ID:0X%x - UserCtx:%d - ParamBag ID:%d - InUse flag:%d - BrowseCallback Ptr:%p]",
                    upnp_cookie->session_handle, upnp_cookie->user_ctx, upnp_cookie->parameter_bag,
                    upnp_cookie->in_use, upnp_cookie->browse_callback));

        /* Update session state, return value need not be handled */
        NAV_BROWSEMGR_SetSessionState(upnp_cookie->session_handle, NAV_BRWSR_STATE_RCVD_RSEP);

        param_device_info.data_type = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        param_device_info.data.aggr_data.data = (NAV_PARTIAL_DEVICE_INFO *)NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
        if(NULL == param_device_info.data.aggr_data.data)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                        "Memory Allocation failure for Control URL - Browse operation"));
            error_code = NAV_EC_CANCELED;
        }
        else
        {
            param_device_info.data.aggr_data.data_len = sizeof(NAV_PARTIAL_DEVICE_INFO);
            param_device_info.type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO;

            parambag_status = PARAMBAG_API_GetParameter(upnp_cookie->parameter_bag, &param_device_info, 1);
            if ( (PARAMBAG_STATUS_OK != parambag_status) ||
                    (PARAMBAG_PARAMETER_VALID != param_device_info.validity) )
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "Failed to fetch Device Info for Server [Session ID:0X%x - Error Code:%d]",
                            upnp_cookie->session_handle, parambag_status));

                error_code = NAV_EC_CANCELED;
            }
            else
            {
                partial_dev_info = (NAV_PARTIAL_DEVICE_INFO *)param_device_info.data.aggr_data.data;

                if(NAV_Verify_Manufacturer_Type(partial_dev_info->manufacturer_name))
                {
                    browse_response.type = NAV_MEDIASHARE_RESPONSE;
                }
                else
                {
                    browse_response.type = NAV_MRDVR_RESPONSE;
                }
                /*ULive01723356*/
                if(NAV_FALSE == NAV_IsActionResultFormatValid(upnp_cookie->result_type))
                {
                    result_data.result_type = NAV_GetActionResultFormatFromActionType(browse_response.type);
                }
                else
                {
                    result_data.result_type = upnp_cookie->result_type;
                }

                if(NAV_EC_SUCCESS == error_code)
                {/*Allocate resources only when valid response is received*/
                    status = NAV_AllocResourceForActionResult(&result_data, upnp_event);
                    if(NAV_STATUS_OK != status)
                    {
                        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Failed to alloc resources for Browse Result processing"));
                        error_code = NAV_EC_CANCELED;
                    }
                }
            }
        }

        if(NAV_EC_SUCCESS != error_code)
        {
            if( (NULL == upnp_cookie) || (NULL == upnp_cookie->browse_callback) || (NULL == upnp_cookie->browse_request) )
            {
                NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "Failed to update UPNP failure response to application - Cookie params are NULL"));
                break; /* Break DO-WHILE loop */
            }

            /* Indicate Application about the failure response */
            browse_response.containers_returned = 0;
            browse_response.items_returned = 0;
            browse_response.number_returned = 0;
            browse_response.total_count = 0;
            browse_response.p_dlna_object = (NAV_OBJECT *) (upnp_cookie->browse_request->application_mem.allocated_memory);

            status = upnp_cookie->browse_callback(upnp_cookie->session_handle,
                    (& browse_response),
                    NAV_BROWSE_NOT_OK, NAV_API_TYPE_BROWSE,
                    error_code, upnp_cookie->user_ctx);

            if(NAV_STATUS_OK != status)
            {
                NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "Failed to update UPNP failure response to application - [ErrorCode:%d]",
                            status));
                /*Note: Do not Break DO-WHILE loop */
            }
            /* Update session state, return value need not be handled */
            NAV_BROWSEMGR_SetSessionState(upnp_cookie->session_handle,NAV_BRWSR_STATE_UPDATED_FAILURE_RESP);

            /* Remove entry from global browse array */
            NAV_BROWSEMGR_RemoveSimlSubBrwsrSesssion(upnp_cookie->uniqueid_index);

            status = NAV_STATUS_NOT_OK; /* Error response for UPNP Action request */
            break; /* Break DO-WHILE loop */
        }

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Processing UPNP Action Response..."));

        /* Process the UPNP action response */
        NAV_BROWSEMGR_FillActionResultToFormat(&result_data, pHandler_param); /*ULive01723356*/

        status = NAV_STATUS_OK;

    }while(loop_cond);

    if(NULL != param_device_info.data.aggr_data.data)
        NAV_PORT_free(param_device_info.data.aggr_data.data);

    /* Free the memory of UPNP Action result/response */
    if(NULL != upnp_event)
    {
        if((NAV_ACTION_RESULT_FORMAT_OBJECT_HANDLE != result_data.result_type) || (NAV_STATUS_OK != status))
        {
            if(NULL != upnp_event->ActionResult)
            {
                SYSTEMUTIL_XML_Document_free(upnp_event->ActionResult);
            }
        }

        NAV_PORT_free(upnp_event);
    }

    if(NULL != pHandler_param)
    {
        NAV_PORT_free(pHandler_param);
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "UPNP Response handling Status : %d", status));

    NAV_LOG_EXIT();

    return status;
}

void NAV_SETOBJ_SemLock(void)
{
   /* SetObject feature currently doesn't need semaphore, in futrue if it is requiremd, we need to update only this function */
    return ;
}

void NAV_SETOBJ_SemUnLock(void)
{
    /* SetObject feature currently doesn't need semaphore, in futrue if it is requiremd, we need to update only this function */
    return;
}

NAV_API_STATUS NAV_SetObject_RemoveSimulthandle(NAV_ULONG s_index)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_UBYTE s_smult_index = (NAV_UBYTE)s_index;

    NAV_LOG_DECLARE_FUNCTION("NAV_SetObject_RemoveSimulthandle");

    NAV_SETOBJ_SemLock();

    if((s_smult_index < NAV_MAX_SIMULTANEOUS_BROWSE_REQUESTS) &&
       (s_smult_index == g_simultaneous_setobject[s_smult_index].index) &&
       (NAV_TRUE == g_simultaneous_setobject[s_smult_index].in_use))
    {
        g_simultaneous_setobject[s_smult_index].cds_service_handle = NAV_INVALID_INDEX;
        g_simultaneous_setobject[s_smult_index].x_md_service_handle= NAV_INVALID_INDEX;
        g_simultaneous_setobject[s_smult_index].index = NAV_INVALID_INDEX;
        g_simultaneous_setobject[s_smult_index].in_use = NAV_FALSE;
        g_simultaneous_setobject[s_smult_index].upnp_wrap_client_handle= NAV_INVALID_INDEX;

        NAV_PORT_free(g_simultaneous_setobject[s_smult_index].set_param_payload);

        g_simultaneous_setobject[s_smult_index].set_param_payload = NULL;
        status = NAV_STATUS_OK;
    }

    NAV_SETOBJ_SemUnLock();

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                "return status = %d [Session ID:%x]", status, s_smult_index));

    return status;
}


void FillUpdateObjectParams(SET_OBJECT_PARAMS  *set_object_params, NAV_SETOBJECT_PARAM *upnp_cookie, NAV_BYTE  *current_value, NAV_BYTE  *new_value)
{
     /* Copy the Object Id to be sent */
     NAV_STRCPY(set_object_params->param_name[0], "ObjectID");
     NAV_STRCPY(set_object_params->param_value[0],upnp_cookie->set_param_payload->set_param_info.object_id);

    /* Copy the CurrentTag value */
    NAV_STRCPY(set_object_params->param_name[1], "CurrentTagValue");
    sprintf( (char *) set_object_params->param_value[1], "<%s>%s</%s>", setobject_data_info[upnp_cookie->set_param_payload->set_param_info.set_param_type].object_string_value,
                 current_value,
                 setobject_data_info[upnp_cookie->set_param_payload->set_param_info.set_param_type].object_string_value);

    /* Copy the NewTag value */
    NAV_STRCPY(set_object_params->param_name[2], "NewTagValue");
    sprintf( (char *) set_object_params->param_value[2], "<%s>%s</%s>", setobject_data_info[upnp_cookie->set_param_payload->set_param_info.set_param_type].object_string_value,
                  new_value,
                  setobject_data_info[upnp_cookie->set_param_payload->set_param_info.set_param_type].object_string_value);

    return;
}

SYSTEMUTIL_XML_Document_t Prepare_UpdateObject_XML(NAV_BYTE *action_name, SET_OBJECT_PARAMS  *set_object_params)
{
    SYSTEMUTIL_XML_Document_t          updateobject_action_request = NULL;
    NAV_USHORT                         param_index = 0;
    SYSTEMUTIL_XML_Element_t new_element = NULL;
    NAV_API_STATUS                     status = NAV_STATUS_OK;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("Prepare_UpdateObject_XML");
    NAV_LOG_ENTRY();

    do
    {/* Create ACTION Request XML document */
        if(NAV_STATUS_OK != NAV_XML_CreateDocument(&updateobject_action_request))
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Prepare_UpdateObject_XML createDocument failed"));
            break;
        }
        /* Append New Child element corresponding to its NameSpace */
        if(NAV_STATUS_OK != NAV_XML_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t) updateobject_action_request,
                                                 (const NAV_UBYTE *)action_name,
                                                 (const NAV_UBYTE *)NAV_XML_ATTR_NS_NAME_STR,
                                                 (const NAV_UBYTE *)NAV_XML_ATTR_NS_CDS_VALUE_STR,
                                                 (SYSTEMUTIL_XML_Element_t *) &new_element))
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Prepare_UpdateObject_XML Appending namespace failed"));
            break;
        }
        /* Append all the sub element parameters of the action request */
        /* Create / Build a UPNP Action request */
        param_index = 0;
        while( (param_index < SET_OBJECT_VALUE_COUNT) && (NAV_STATUS_OK == status) )
        {
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Appending[%d]: ParamName[%s] ParamValue[%s]",
            param_index,set_object_params->param_name[param_index], set_object_params->param_value[param_index]));

            status = NAV_XML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t) new_element,
                                                            (NAV_UBYTE *) set_object_params->param_name[param_index],
                                                            (NAV_UBYTE *) set_object_params->param_value[param_index],
                                                             NULL);

            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"status is %d",status));

            param_index++;
        }
    }while(loop_cond);

    if(NAV_STATUS_OK == status)
        return updateobject_action_request;
    else
        return NULL;
}

NAV_API_STATUS Prepare_Send_UpdateObject_request(NAV_SETOBJECT_PARAM *upnp_cookie, NAVT_REQUESTED_DATA_TYPES data)
{
    NAV_LONG                           upnp_status = NAV_EC_SUCCESS;   /* Should be of type "int" only and initialize to SUCCESS */
    NAV_API_STATUS                     status = NAV_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Document_t          upnp_action_request = NULL;
    SET_OBJECT_PARAMS               *set_object_params;
    NAV_BYTE                           action_name[NAV_ACTION_NAME_STR_LEN] = {0,};
    NAV_BYTE                           current_value[NAV_MAX_STR_LEN] = {0,};
    NAV_BOOL         loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("Prepare_Send_UpdateObject_request");
    NAV_LOG_ENTRY();

    do
    {
        set_object_params = (SET_OBJECT_PARAMS *)NAV_PORT_malloc(sizeof(SET_OBJECT_PARAMS));
        if(NULL == set_object_params)
            break;

        memset(set_object_params,0x0,sizeof(SET_OBJECT_PARAMS));

        NAV_STRCPY(action_name,NAV_UPNP_ACTION_SET_OBJECT_VAL);

        setobject_data_info[upnp_cookie->set_param_payload->set_param_info.set_param_type].datahandler_fun(current_value, data);

        FillUpdateObjectParams(set_object_params, upnp_cookie, current_value, upnp_cookie->set_param_payload->set_param_info.string_value);

        upnp_action_request = Prepare_UpdateObject_XML(action_name, set_object_params);
        if(NULL != upnp_action_request)
        {
           /* Send UPNP UPDATEOJECT request */
            upnp_status = NAV_WRAPPER_InvokeAction(upnp_cookie->upnp_wrap_client_handle,
                                                  upnp_cookie->cds_service_handle, upnp_cookie->index,
                                                  (const char *)action_name, upnp_action_request,
                                                  (SSM_UPNP_Client_Action_cb)NAV_SOAP_SetObjectUpnpCallBack);
            if( NAV_EC_SUCCESS != upnp_status )
            {/* Failed to post UPNP Action request */
                 NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Failed to build UPNP LVP request [ErrorCode:%d]",upnp_status));
            }
            else
            {/* Successfully sent UPNP Action Request */
                NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Successfully sent UPNP SetLVP action request"));
                status = NAV_STATUS_OK;
            }
        }

        NAV_PORT_free(set_object_params);
    }while(loop_cond);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Prepare_Send_UpdateObject_request... status = %d",status));
    NAV_LOG_EXIT();
    return (status);
}


NAV_API_STATUS NAV_SetObject_Browse_ProcessUpnpResponse( NAV_INT_PAYLOAD_TYPE payload_type, void* pHandler_param, void *ret_handle)
{
    NAV_BOOL loop_cond = NAV_FALSE;
    NAV_API_STATUS status = NAV_STATUS_OK;
    NAV_BROWSE_UPNP_CALLBACK_PARAM *input = ((NAV_BROWSE_UPNP_CALLBACK_PARAM *)pHandler_param);
    NAV_SETOBJECT_PARAM  *upnp_cookie = NULL ;
    NAV_WRAPPER_ACTION_RESPONSE *upnp_event = (NAV_WRAPPER_ACTION_RESPONSE *) (input->event);
    NAV_INT32 error_code = upnp_event->error_code;
    NAVT_ULONG resp_handle = NAVT_INVALID_NUM;
    NAVT_REQUESTED_DATA_TYPES data;

    NAV_LOG_DECLARE_FUNCTION("NAV_SetObject_Browse_ProcessUpnpResponse");
    NAV_LOG_ENTRY();

    payload_type = payload_type;    /*To avoid PC Lint warnings*/
    ret_handle = ret_handle; /*To avoid PC Lint warnings*/
    do
    {
        if(NAV_STATUS_OK != NAV_SetObject_DecodeSimulthandle(((NAV_ULONG)(input->cookie)), (&upnp_cookie)))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Failed to Decode session handle [Status:%d - Handle: Ox%X]",
                        status, ((NAV_OPERATION_HANDLE)(input->cookie))));
            break;
        }
        if(NAVT_STATUS_OK != NAVTOOLS_API_GetFreeSlot(&resp_handle, upnp_event->ActionResult, NAV_XML_GetContextHandle()))
        {
           error_code = NAV_EC_CANCELED;
           break;
        }
        if(NAVT_STATUS_OK != NAVTOOLS_API_GetParameter_AtIndex(resp_handle,
                                                                                0,  1,
                                                                                setobject_data_info[upnp_cookie->set_param_payload->set_param_info.set_param_type].navt_property_type,
                                                                                setobject_data_info[upnp_cookie->set_param_payload->set_param_info.set_param_type].data_type,
                                                                                (NAVT_REQUESTED_DATA_TYPES *)&data))
        {
            error_code = NAV_EC_CANCELED;
            break;
        }

        status = Prepare_Send_UpdateObject_request(upnp_cookie, data);
    }while(loop_cond);

    if((NAV_STATUS_OK != status) || (NAV_EC_SUCCESS!= error_code))
    {
        UpdateCaller(upnp_cookie->set_param_payload, status);

        NAV_SetObject_RemoveSimulthandle(upnp_cookie->index);
    }

    Free_action_result_params(NULL, upnp_event, input);
    (void)NAVTOOLS_API_DestroyRespHandle(resp_handle);

    NAV_LOG_EXIT();

    return status;
}



/*******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_MRDVR_ProcessSearchResult
 *
 *******************************************************************************/
/*!
 *  \brief    : This function processes the search result of MRDVR(Action respons in XML).
 *
 *  \param[in]: payload - which contains the search response
 *
 *  \return   : none
 *
 *******************************************************************************/
static void NAV_BROWSEMGR_MRDVR_ProcessBrowseResult( void *payload, NAVT_ULONG resp_handle )
{

    NAV_BROWSE_NOTIFY_TYPE ntfType = NAV_BROWSE_NOT_OK;

    NAV_BROWSE_UPNP_CALLBACK_PARAM *input = ((NAV_BROWSE_UPNP_CALLBACK_PARAM *)payload);

    NAV_BROWSEMGR_BROWSE_PARAM *upnp_cookie = NULL;

    NAV_WRAPPER_ACTION_RESPONSE *upnp_event = (NAV_WRAPPER_ACTION_RESPONSE *) (input->event);

    BROWSE_RESP_RAW browse_resp_raw = {0};        /* Raw XML data */
    NAV_BROWSE_RESPONSE browse_resp_objs;   /* Updated Object data */

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_MRDVR_ProcessBrowseResult");
    NAV_LOG_ENTRY();

    memset(&browse_resp_objs, 0, sizeof(NAV_BROWSE_RESPONSE));

    NAV_BROWSEMGR_DecodeSessionHdl(((NAV_ULONG)(input->cookie)), (&upnp_cookie));

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"UPNP Event Details: [Error Code:%d]",
                        upnp_event->error_code));

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"UPNP Cookie Details:[mapping-structure]"));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                "[Session ID:0X%x - UserCtx:%d - ParamBag ID:%d - InUse flag:%d - BrowseCallback Ptr:%p]",
                upnp_cookie->session_handle, upnp_cookie->user_ctx, upnp_cookie->parameter_bag,
                upnp_cookie->in_use, upnp_cookie->browse_callback));

    /* Update session state, return value need not be handled */
    NAV_BROWSEMGR_SetSessionState(upnp_cookie->session_handle, NAV_BRWSR_STATE_PARSING_RESP);

    /***************************************************************************/

    /* Parse the ITEMS & CONTAINERS from the XML UPNP Action Response */
    browse_resp_raw.browse_action_response = upnp_event->ActionResult;


    NAV_BROWSEMGR_MRDVR_ParseBrowseResult( (& browse_resp_raw), (& browse_resp_objs), upnp_cookie );

    /***************************************************************************/

    browse_resp_objs.p_dlna_object = NULL;

    browse_resp_objs.mrdvr_resp_handle = resp_handle;

    browse_resp_objs.type = NAV_MRDVR_RESPONSE;

    if(browse_resp_objs.number_returned > 0)
    {/* XML response contains objects */

        ntfType = NAV_BROWSE_OK;  /* Status update */

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "Number of Objects in UPNP Response (XML): %d [response handle:%d]",
                    browse_resp_objs.number_returned, browse_resp_objs.mrdvr_resp_handle));
    }
    else
    { /* XML response has empty list */
        ntfType = NAV_BROWSE_EMPTY; /* Status update */

        browse_resp_objs.number_returned = browse_resp_raw.number_returned;
        browse_resp_objs.p_dlna_object = (NAV_OBJECT *) (upnp_cookie->browse_request->application_mem.allocated_memory);
        browse_resp_objs.total_count = browse_resp_raw.total_count;
        browse_resp_objs.containers_returned = 0;
        browse_resp_objs.items_returned = 0;

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "UPNP Action Response (XML) is empty..."));
    }

    /* Notify Application using registered callback */

    if( NULL != upnp_cookie->browse_callback)
    {
        /* WARNING: Make sure that Appilcation does not use this context
           to process the contents of the XML document */
        if( (ntfType == NAV_BROWSE_OK) || (ntfType == NAV_BROWSE_EMPTY) )/* Considering Future references */
        {

            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "Navigator Search Operation is Successful... [Session ID:0X%x - UserCtx:%d]",
                        upnp_cookie->session_handle, upnp_cookie->user_ctx));

            upnp_cookie->browse_callback(upnp_cookie->session_handle,
                                         (void *) &browse_resp_objs,
                                          ntfType, NAV_API_TYPE_BROWSE,
                                          NAV_UPNP_SUCCESS, upnp_cookie->user_ctx);

            /* Update session state, return value need not be handled */
            NAV_SEARCHMGR_SetSessionState( upnp_cookie->session_handle, (NAV_SEARCH_STATES)NAV_BRWSR_STATE_UPDATED_SUCCESS_RESP);
        }
    }

    /* Free memory allocated for the Action Response */
    /* remove entry from global search array */
    NAV_BROWSEMGR_RemoveSimlSubBrwsrSesssion(upnp_cookie->uniqueid_index);

    NAV_LOG_EXIT();

    return;
}


/*******************************************************************************
 *
 *  Function Name : NAV_SOAP_ProcessBrowseResult
 *
 *******************************************************************************/
/*!
 *  \brief    : This function processes the browse result (Action respons in XML).
 *
 *  \param[in]: payload - which contains the browse response
 *
 *  \return   : none
 *
 *******************************************************************************/
static void NAV_SOAP_ProcessBrowseResult( void *payload )
{

    NAV_BROWSE_NOTIFY_TYPE ntfType = NAV_BROWSE_NOT_OK;

    NAV_BROWSE_UPNP_CALLBACK_PARAM *input = ((NAV_BROWSE_UPNP_CALLBACK_PARAM *)payload);

    NAV_BROWSEMGR_BROWSE_PARAM *upnp_cookie = NULL;

    NAV_WRAPPER_ACTION_RESPONSE *upnp_event = (NAV_WRAPPER_ACTION_RESPONSE *) (input->event);

    BROWSE_RESP_RAW browse_resp_raw;        /* Raw XML data */
    NAV_BROWSE_RESPONSE browse_resp_objs;   /* Updated Object data */

    NAV_LOG_DECLARE_FUNCTION("NAV_SOAP_ProcessBrowseResult");
    NAV_LOG_ENTRY();

    NAV_BROWSEMGR_DecodeSessionHdl(((NAV_ULONG)(input->cookie)), (&upnp_cookie));

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"UPNP Event Details: [Error Code:%d]",
                        upnp_event->error_code));

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"UPNP Cookie Details:[mapping-structure]"));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                "[Session ID:0X%x - UserCtx:%d - ParamBag ID:%d - InUse flag:%d - BrowseCallback Ptr:%p]",
                upnp_cookie->session_handle, upnp_cookie->user_ctx, upnp_cookie->parameter_bag,
                upnp_cookie->in_use, upnp_cookie->browse_callback));


    /* Update session state, return value need not be handled */
    NAV_BROWSEMGR_SetSessionState(upnp_cookie->session_handle, NAV_BRWSR_STATE_PARSING_RESP);

    /***************************************************************************/

    /* Parse the ITEMS & CONTAINERS from the XML UPNP Action Response */
    browse_resp_raw.browse_action_response = upnp_event->ActionResult;

    NAV_SOAP_ParseBrowseResult( (& browse_resp_raw), (& browse_resp_objs), upnp_cookie );

    /***************************************************************************/

    browse_resp_objs.mrdvr_resp_handle = NAVT_INVALID_NUM;

    browse_resp_objs.type = NAV_MEDIASHARE_RESPONSE;

    if(browse_resp_objs.number_returned > 0)
    {/* XML response contains objects */

        ntfType = NAV_BROWSE_OK;  /* Status update */

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "Number of Objects in UPNP Response (XML): %d", browse_resp_objs.number_returned));

    }
    else
    { /* XML response has empty list */
        ntfType = NAV_BROWSE_EMPTY; /* Status update */

        browse_resp_objs.number_returned = browse_resp_raw.number_returned;
        browse_resp_objs.p_dlna_object = (NAV_OBJECT *) (upnp_cookie->browse_request->application_mem.allocated_memory);
        browse_resp_objs.total_count = browse_resp_raw.total_count;
        browse_resp_objs.containers_returned = 0;
        browse_resp_objs.items_returned = 0;

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "UPNP Action Response (XML) is empty..."));
    }

    /* Notify Application using registered callback */

    if( NULL != upnp_cookie->browse_callback)
    {
        /* WARNING: Make sure that Appilcation does not use this context
           to process the contents of the XML document */
        if( (ntfType == NAV_BROWSE_OK) || (ntfType == NAV_BROWSE_EMPTY) )/* Considering Future references */
        {

            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "Navigator Browse Operation is Successful... [Session ID:0X%x - UserCtx:%d]",
                        upnp_cookie->session_handle, upnp_cookie->user_ctx));

            upnp_cookie->browse_callback(upnp_cookie->session_handle,
                    (NAV_BROWSE_RESPONSE *) &browse_resp_objs,
                    ntfType, NAV_API_TYPE_BROWSE,
                    NAV_UPNP_SUCCESS, upnp_cookie->user_ctx);

            /* Update session state, return value need not be handled */
            NAV_BROWSEMGR_SetSessionState( upnp_cookie->session_handle, NAV_BRWSR_STATE_UPDATED_SUCCESS_RESP);
        }
    }

    /* Free memory allocated for the Action Response */
    /* remove entry from global browse array */
    NAV_BROWSEMGR_RemoveSimlSubBrwsrSesssion(upnp_cookie->uniqueid_index);

    NAV_LOG_EXIT();

    return;
}

/*******************************************************************************
 *
 *  Function Name : NAV_BROWSEMGR_MRDVR_ParseBrowseResult
 *
 *******************************************************************************/
/*!
 *  \brief    : This function parses the search result
 *
 *  \param[in]: SEARCH_RESP_RAW * - Pointer to received action response - raw data
 *  \param[in]: NAV_SEARCH_RESPONSE * - Pointer to received action response - general
 *                                  response in objects form
 *              void * - Pointer to UPNP Cookie structure
 *
 *  \return   : none
 *
 *******************************************************************************/
static void NAV_BROWSEMGR_MRDVR_ParseBrowseResult(BROWSE_RESP_RAW *p_browse_resp_raw,
                                                  NAV_BROWSE_RESPONSE *p_browse_response,
                                                  void *upnp_cookie)
{
    NAV_BOOL loop_cond = NAV_FALSE;
    NAV_ULONG total_matches = 0;
    NAV_ULONG num_returned = 0;
    NAV_ULONG update_id = 0;
    SYSTEMUTIL_XML_Document_t action_response = p_browse_resp_raw->browse_action_response;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_MRDVR_ParseBrowseResult");
    NAV_LOG_ENTRY();
    upnp_cookie = upnp_cookie; /*To avoid PC Lint warnings*/
    do
    {
       total_matches = NAV_Get_Property((const NAV_UBYTE *)NAV_TOTAL_MATCHES_STR,(SYSTEMUTIL_XML_Document_t)action_response);

        /* Update in Response Structures */
        p_browse_resp_raw->total_count = total_matches;
        p_browse_response->total_count = total_matches;

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "DLNA Parsing: XML Object-> TotalMatches : %d",
                    total_matches));

        /* Parsing Object:"NumberReturned" in XML response */
        /* Reference: NumberReturned: Total Number of Objects in search response */

        num_returned = NAV_Get_Property((const NAV_UBYTE *)NAV_NUMBER_RETURNED_STR,(SYSTEMUTIL_XML_Document_t)action_response);

        /* Update in Response Structures */
        p_browse_resp_raw->number_returned = num_returned;
        p_browse_response->number_returned = num_returned;

        num_returned = NAV_Get_Property((const NAV_UBYTE *)NAV_UPDATE_ID_STR,(SYSTEMUTIL_XML_Document_t)action_response);
        /* Update in Response Structures */

        p_browse_response->update_id = update_id;

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"DLNA Parsing: XML Object-> UpdateID : %d",update_id));

        /******************* Perform DLNA XML Objects parsing *********************/
        /* Initialise count values */
        p_browse_response->containers_returned = 0;
        p_browse_response->items_returned = 0;

        /******************* CONTAINER Parsing *********************/

        p_browse_response->containers_returned = (NAV_USHORT)NAV_Get_ContItemCount((const BYTE *)"container",(SYSTEMUTIL_XML_Document_t)action_response);


        /******************* ITEM List Parsing *********************/

        p_browse_response->items_returned = (NAV_USHORT)NAV_Get_ContItemCount((const BYTE *)"item",(SYSTEMUTIL_XML_Document_t)action_response);

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "DLNA Parsing: ITEM objects of action response..."));
    } while (loop_cond);

    NAV_LOG_EXIT();
    return;
}



/*******************************************************************************
 *
 *  Function Name : NAV_SOAP_ParseBrowseResult
 *
 *******************************************************************************/
/*!
 *  \brief    : This function parses the browse result
 *
 *  \param[in]: BROWSE_RESP_RAW * - Pointer to received action response - raw data
 *  \param[in]: NAV_BROWSE_RESPONSE * - Pointer to received action response - general
 *                                  response in objects form
 *              void * - Pointer to UPNP Cookie structure
 *
 *  \return   : none
 *
 *******************************************************************************/
#if 0
typedef struct _nav_soap_obj_param
{
    NAV_OBJECT_TYPE object_type;
    NAV_UBYTE *p_obj_str;
    OBJECT_HANDLER *p_obj_hndlr;
    SYSTEMUTIL_XML_Node_t object_node;
    SYSTEMUTIL_XML_NodeList_t object_list;
}NAV_SOAP_OBJECT_PARAM;

typedef enum _nav_action_type
{
    NAV_SOAP_ACTION_BROWSE,
    NAV_SOAP_ACTION_SEARCH
}NAV_SOAP_ACTION_TYPE;

typedef struct _soap_result_param
{
    void * p_clnt_mem;
    void * p_cookie;
    NAV_USHORT containers_count;
    NAV_USHORT items_count;
    NAV_ULONG  number_count;
    NAV_ULONG total_matches;
    NAV_SOAP_ACTION_TYPE action_type;
    SYSTEMUTIL_XML_Document_t action_response;
    SYSTEMUTIL_XML_Document_t p_result_xml;

    NAV_ULONG update_id;                    /*SEARCH*/
    NAV_UBYTE device_udn[NAV_MAX_UDN_LEN];  /*BROWSE*/
}NAV_SOAP_PARSE_RESULT_PARAM;

#define NAV_UPNP_RESULT_STR         "Result"
#define NAV_UPNP_TOTAL_MATCHES_STR  "TotalMatches"
#define NAV_UPNP_CONTAINER_STR      "container"
#define NAV_UPNP_ITEM_STR           "item"
#define NAV_UPNP_CLASS_STR          "upnp:class"
#define NAV_UPNP_UPDATE_ID_STR      "UpdateID"

typedef DLNA_RESULT (*CopyObjectToClientMemory)(NAV_OBJECT *p_object, NAV_SOAP_PARSE_RESULT_PARAM * p_hdlr);

typedef NAV_API_STATUS (*ParseBrowseResultHdlr)(NAV_SOAP_PARSE_RESULT_PARAM * p_hdlr);

static NAV_API_STATUS NAV_SOAP_GetDeviceUDN(NAV_SOAP_PARSE_RESULT_PARAM * p_hdlr);

static NAV_API_STATUS NAV_SOAP_GetResultXMLDoc(NAV_SOAP_PARSE_RESULT_PARAM * p_hdlr);

static NAV_API_STATUS NAV_SOAP_GetTotalMatches(NAV_SOAP_PARSE_RESULT_PARAM * p_hdlr);

static NAV_API_STATUS NAV_BROWSEMGR_GetContainerInfo(NAV_SOAP_PARSE_RESULT_PARAM * p_hdlr);

static NAV_API_STATUS NAV_BROWSEMGR_GetItemInfo(NAV_SOAP_PARSE_RESULT_PARAM * p_hdlr);

static DLNA_RESULT NAV_BROWSEMGR_CopyObjectToClient(NAV_OBJECT *p_object, NAV_SOAP_PARSE_RESULT_PARAM * p_hdlr);

static DLNA_RESULT NAV_SEARCHMGR_CopyObjectToClient(NAV_OBJECT *p_object, NAV_SOAP_PARSE_RESULT_PARAM * p_hdlr);

static CopyObjectToClientMemory NAV_FP_CopyObjectToClientMemory[] =
                                                    {
                                                        NAV_BROWSEMGR_CopyObjectToClient,
                                                        NAV_SEARCHMGR_CopyObjectToClient,
                                                        NULL
                                                    };

static ParseBrowseResultHdlr NAV_FP_ParseBrowseResultHdlr[] =
                                                    {
                                                        NAV_SOAP_GetDeviceUDN,
                                                        NAV_SOAP_GetResultXMLDoc,
                                                        NAV_SOAP_GetTotalMatches,
                                                        NAV_BROWSEMGR_GetContainerInfo,
                                                        NAV_BROWSEMGR_GetItemInfo,
                                                        NULL
                                                    };

static NAV_API_STATUS NAV_SOAP_GetDeviceUDN(NAV_SOAP_PARSE_RESULT_PARAM * p_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_PARTIAL_DEVICE_INFO partial_dev_info;
    NAV_BROWSEMGR_BROWSE_PARAM * p_cookie = (NAV_BROWSEMGR_BROWSE_PARAM *)p_hdlr->p_cookie;

    NAV_LOG_DECLARE_FUNCTION("NAV_SOAP_GetDeviceUDN");
#if 1
    nav_status = NAV_COMMON_GetAggParamFromParamBag(p_cookie->parameter_bag,
                                NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO,(&(partial_dev_info)));
#else
    nav_status = NAV_COMMON_GetAggrigateParamFromPBag(p_cookie->parameter_bag,
                                NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO,(&(partial_dev_info)));
#endif
    if(NAV_STATUS_OK == nav_status)
    {
        NAV_STRCPY(p_hdlr->device_udn, partial_dev_info.udn);
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"DLNA Parsing: Device UDN:%s\n", p_hdlr->device_udn));
    }

    return nav_status;
}

static NAV_API_STATUS NAV_SOAP_GetResultXMLDoc(NAV_SOAP_PARSE_RESULT_PARAM * p_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_BYTE *p_tmp_buf = NULL;

    p_tmp_buf = (NAV_BYTE *)NAV_DlnaUtil_GetFirstDocumentItem(p_hdlr->action_response, NAV_UPNP_RESULT_STR);
    if(NULL != p_tmp_buf)
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_XML_ParseBuffer(p_tmp_buf,&(p_hdlr->p_result_xml),NAV_XML_GetContextHandle()))
        {
            nav_status = NAV_STATUS_OK;
        }
        free(p_tmp_buf);
    }

    return nav_status;
}

static NAV_API_STATUS NAV_SOAP_GetTotalMatches(NAV_SOAP_PARSE_RESULT_PARAM * p_hdlr)
{
    NAV_BYTE *p_tmp_buf = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_SOAP_GetTotalMatches");

    p_hdlr->total_matches = 0;
    p_tmp_buf = (NAV_BYTE *) NAV_DlnaUtil_GetFirstDocumentItem(p_hdlr->action_response, NAV_UPNP_TOTAL_MATCHES_STR);
    if(NULL != p_tmp_buf)
    {
        p_hdlr->total_matches = atoi((const char *) p_tmp_buf);
        free(p_tmp_buf);
    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"DLNA Parsing: TotalMatches:%ld\n", p_hdlr->total_matches));

    return NAV_STATUS_OK;
}

static void NAV_SOAP_UpdateObjectParseResults(NAV_SOAP_PARSE_RESULT_PARAM * p_hdlr, NAV_SOAP_OBJECT_PARAM * p_obj_param)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_SOAP_UpdateObjectParseResults");

    p_hdlr->number_count++;

    if(NAV_STRCMP(p_obj_param->p_obj_str, NAV_UPNP_CONTAINER_STR) == 0)
            p_hdlr->containers_count++;
    else if(NAV_STRCMP(p_obj_param->p_obj_str, NAV_UPNP_ITEM_STR) == 0)
            p_hdlr->items_count++;

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Number Count:%ld - Container Count:%ld - Item Count:%ld\n",
                    p_hdlr->number_count, p_hdlr->containers_count, p_hdlr->items_count));
}

static DLNA_RESULT NAV_BROWSEMGR_CopyObjectToClient(NAV_OBJECT *p_object, NAV_SOAP_PARSE_RESULT_PARAM * p_hdlr)
{
    DLNA_RESULT dlna_result = DLNA_NOK;

    /* CQ1122946 Navigator services has to be abstracted from Higher (EPGE) layer.*/
    memcpy(p_object->udn, p_hdlr->device_udn, NAV_MAX_UDN_LEN);

    ((NAV_BROWSE_RESPONSE *)p_hdlr->p_clnt_mem)->number_returned = p_hdlr->number_count;
    dlna_result = DLNA_SOAP_CopyObjectToClientMemory(p_object, (NAV_BROWSE_RESPONSE *)p_hdlr->p_clnt_mem, p_hdlr->p_cookie);

    return dlna_result;
}

static DLNA_RESULT NAV_SEARCHMGR_CopyObjectToClient(NAV_OBJECT *p_object, NAV_SOAP_PARSE_RESULT_PARAM * p_hdlr)
{
    DLNA_RESULT dlna_result = DLNA_NOK;
    ((NAV_SEARCH_RESPONSE *)p_hdlr->p_clnt_mem)->number_returned = p_hdlr->number_count;
    dlna_result = DLNA_SEARCHMGR_CopyObjectToClientMemory(p_object, (NAV_SEARCH_RESPONSE *)p_hdlr->p_clnt_mem,p_hdlr->p_cookie);
    return dlna_result;
}

static DLNA_RESULT NAV_SOAP_ProcessObjectData(NAV_SOAP_PARSE_RESULT_PARAM * p_hdlr, NAV_SOAP_OBJECT_PARAM *p_obj_param)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_OBJECT object;
    DLNA_RESULT dlna_result = DLNA_NOK;

    memset((&object), 0, sizeof(NAV_OBJECT));

    object.type = p_obj_param->object_type;

    dlna_result = (*p_obj_param->p_obj_hndlr->handler)(p_obj_param->object_node, (&(object.generic_object)) );

    if(DLNA_OK == dlna_result)
    {
        dlna_result = NAV_FP_CopyObjectToClientMemory[p_hdlr->action_type]((&object), p_hdlr);
        if(DLNA_OK == dlna_result)
        {
            NAV_SOAP_UpdateObjectParseResults(p_hdlr, p_obj_param);
        }
    }

    return dlna_result;
}

static DLNA_RESULT NAV_SOAP_ProcessObjectNode(NAV_SOAP_PARSE_RESULT_PARAM * p_hdlr, NAV_SOAP_OBJECT_PARAM * p_obj_param)
{
    DLNA_RESULT dlna_result = DLNA_NOK;

    p_obj_param->p_obj_hndlr = object_handler;

    while(NULL != p_obj_param->p_obj_hndlr->handler)
    {
        if(p_obj_param->p_obj_hndlr->obj_type == p_obj_param->object_type)
        {
            dlna_result = NAV_SOAP_ProcessObjectData(p_hdlr, p_obj_param);
            break;
        }
        p_obj_param->p_obj_hndlr++;
    }
    return dlna_result;
}

static DLNA_RESULT NAV_SOAP_ParseObjectNode(NAV_SOAP_PARSE_RESULT_PARAM * p_hdlr, NAV_SOAP_OBJECT_PARAM * p_obj_param)
{
    DLNA_RESULT dlna_result = DLNA_NOK;
    NAV_SHORT list_length = 0;
    NAV_USHORT count = 0;
    NAV_BYTE *p_tmp_buf = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_SOAP_ParseObjectNode");

    list_length = SYSTEMUTIL_XML_NodeList_length(p_obj_param->object_list);
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"DLNA Parsing: Object List length is %d\n", list_length));

    for(count = 0; ((count < list_length) && (DLNA_OK_REACHED_MAX_APP_REQUEST != dlna_result)); count++)
    {
        p_obj_param->object_node = SYSTEMUTIL_XML_NodeList_item(p_obj_param->object_list, count);

        p_tmp_buf = NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)p_obj_param->object_node, NAV_UPNP_CLASS_STR);
        if(NULL != p_tmp_buf)
        {
            if(DLNA_OK == DLNA_SOAP_GetObjectType((char *) p_tmp_buf, &(p_obj_param->object_type)))
            {
                NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"DLNA Parsing: Object Class:%s - Object Type:%d",
                                    p_tmp_buf, p_obj_param->object_type));

                dlna_result = NAV_SOAP_ProcessObjectNode(p_hdlr, p_obj_param);
            }
            free(p_tmp_buf);
        }
    }
    return dlna_result;
}

static DLNA_RESULT NAV_SOAP_ParseResultObject(NAV_SOAP_PARSE_RESULT_PARAM * p_hdlr, NAV_SOAP_OBJECT_PARAM * p_obj_param)
{
    DLNA_RESULT dlna_result = DLNA_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_SOAP_ParseResultObject");

    p_obj_param->object_list = SYSTEMUTIL_XML_Document_getElementsByTagName(p_hdlr->p_result_xml,p_obj_param->p_obj_str);
    if(NULL != p_obj_param->object_list)
    {
        dlna_result = NAV_SOAP_ParseObjectNode(p_hdlr, p_obj_param);

        SYSTEMUTIL_XML_NodeList_free(p_obj_param->object_list);
        p_obj_param->object_list = NULL;
    }
    else
    {
        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "DLNA Parsing: %s List is empty", p_obj_param->p_obj_str));
    }

    return dlna_result;
}

static NAV_API_STATUS NAV_BROWSEMGR_GetContainerInfo(NAV_SOAP_PARSE_RESULT_PARAM * p_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_SOAP_OBJECT_PARAM object_param;

    memset(&object_param, 0, sizeof(NAV_SOAP_OBJECT_PARAM));
    object_param.p_obj_str = NAV_UPNP_CONTAINER_STR;

    if(DLNA_OK == NAV_SOAP_ParseResultObject(p_hdlr, &object_param))
    {
        nav_status = NAV_STATUS_OK;
    }
    return nav_status;
}

static NAV_API_STATUS NAV_BROWSEMGR_GetItemInfo(NAV_SOAP_PARSE_RESULT_PARAM * p_hdlr)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_SOAP_OBJECT_PARAM object_param;

    memset(&object_param, 0, sizeof(NAV_SOAP_OBJECT_PARAM));
    object_param.p_obj_str = NAV_UPNP_ITEM_STR;

    if(DLNA_OK == NAV_SOAP_ParseResultObject(p_hdlr, &object_param))
    {
        nav_status = NAV_STATUS_OK;
    }
    return nav_status;
}

static void NAV_SOAP_DestroyParseResultHdlr(NAV_SOAP_PARSE_RESULT_PARAM *p_hdlr)
{
    if(NULL != p_hdlr)
    {
        if(NULL != p_hdlr->p_result_xml)
            SYSTEMUTIL_XML_Document_free(p_hdlr->p_result_xml);

        NAV_PORT_free(p_hdlr);
    }
}

static void NAV_BROWSEMGR_CopyBrowseResults(NAV_SOAP_PARSE_RESULT_PARAM *p_hdlr, BROWSE_RESP_RAW *p_raw_resp,
                                       NAV_BROWSE_RESPONSE *p_browse_resp)
{
    p_raw_resp->number_returned         = p_hdlr->number_count;
    p_browse_resp->number_returned      = p_hdlr->number_count;
    p_browse_resp->containers_returned  = p_hdlr->containers_count;
    p_browse_resp->items_returned       = p_hdlr->items_count;
    p_browse_resp->total_count          = p_hdlr->total_matches;
}

static void NAV_BROWSEMGR_InitResponseParam(BROWSE_RESP_RAW *p_raw_resp, NAV_BROWSE_RESPONSE *p_browse_resp)
{
    p_raw_resp->number_returned         = 0;
    p_browse_resp->number_returned      = 0;
    p_browse_resp->containers_returned  = 0;
    p_browse_resp->items_returned       = 0;
    p_browse_resp->total_count          = 0;
}

static NAV_API_STATUS NAV_BROWSEMGR_InitParseResultParam(NAV_SOAP_PARSE_RESULT_PARAM ** p_hdlr, BROWSE_RESP_RAW *p_raw_resp,
                                                         NAV_BROWSE_RESPONSE *p_browse_resp,void *p_cookie)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_SOAP_PARSE_RESULT_PARAM * p_browse_hdlr = NULL;

    NAV_BROWSEMGR_InitResponseParam(p_raw_resp, p_browse_resp);

    p_browse_hdlr = NAV_PORT_malloc(sizeof(NAV_SOAP_PARSE_RESULT_PARAM));
    if(NULL != p_browse_hdlr)
    {
        p_browse_hdlr->p_cookie = (NAV_BROWSEMGR_BROWSE_PARAM *)p_cookie;
        p_browse_hdlr->action_response = p_raw_resp->browse_action_response;
        p_browse_hdlr->action_type = NAV_SOAP_ACTION_BROWSE;
        p_browse_hdlr->p_clnt_mem = (void*)p_browse_resp;

        (*p_hdlr) = p_browse_hdlr;
        nav_status = NAV_STATUS_OK;
    }
    return nav_status;
}

static void NAV_SOAP_ParseBrowseResult(BROWSE_RESP_RAW *p_raw_resp, NAV_BROWSE_RESPONSE *p_browse_resp,void *p_cookie)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_SOAP_PARSE_RESULT_PARAM *p_browse_hdlr = NULL;
    NAV_UBYTE count = 0;

    nav_status = NAV_BROWSEMGR_InitParseResultParam(&p_browse_hdlr, p_raw_resp, p_browse_resp, p_cookie);

    while((NAV_FP_ParseBrowseResultHdlr[count] != NULL) && (NAV_STATUS_OK == nav_status))
    {
        nav_status = NAV_FP_ParseBrowseResultHdlr[count](p_browse_hdlr);
        count++;
    }

    if(NAV_STATUS_OK == nav_status)
    {
        NAV_BROWSEMGR_CopyBrowseResults(p_browse_hdlr, p_raw_resp, p_browse_resp);
    }
    NAV_SOAP_DestroyParseResultHdlr(p_browse_hdlr);
}
#else
static void NAV_SOAP_ParseBrowseResult(BROWSE_RESP_RAW *p_browse_resp_raw,
                    NAV_BROWSE_RESPONSE *p_browse_response,void *upnp_cookie)
{
    DLNA_RESULT result = DLNA_NOK;
    DLNA_RESULT dlna_status = DLNA_NOK;
    NAV_BOOL loop_cond = NAV_FALSE;
    NAV_ULONG list_length = 0, loop_index = 0;
    NAV_ULONG total_matches = 0;
    NAV_UBYTE *p_tmp_buf = NULL;
    NAV_PARTIAL_DEVICE_INFO *partial_device_info = NULL;
    PARAMBAG_BAG_PARAMETER param_device_info;
    PARAMBAG_API_STATUS parambag_status = PARAMBAG_STATUS_NOT_OK; /* Do not alter initial status */
    static NAV_OBJECT object;
    NAV_OBJECT_TYPE object_type;
    OBJECT_HANDLER *p_obj_hndlr = NULL;
    SYSTEMUTIL_XML_Document_t action_response = p_browse_resp_raw->browse_action_response;
    SYSTEMUTIL_XML_Document_t result_obj_domtree = NULL;
    SYSTEMUTIL_XML_NodeList_t container_list = NULL;
    SYSTEMUTIL_XML_NodeList_t item_list = NULL;
    SYSTEMUTIL_XML_Node_t container_node = NULL;
    SYSTEMUTIL_XML_Node_t item_node = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_SOAP_ParseBrowseResult");
    NAV_LOG_ENTRY();

    /* CQ1122946 Navigator services has to be abstracted from Higher (EPGE) layer.*/
    memset(&(param_device_info), 0, sizeof(PARAMBAG_BAG_PARAMETER));

    do
    {
        if(NULL == action_response)
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL, "Action Response pointer is NULL - Browse operation"));
            /* To return failure status to Application */
            p_browse_response->number_returned = 0 ;
            break; /* Break DO-WHILE loop */
        }

        /* Verify and access the Device Information of Server  */
        param_device_info.data_type = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        param_device_info.data.aggr_data.data = (NAV_PARTIAL_DEVICE_INFO *)NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
        if(NULL == param_device_info.data.aggr_data.data)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                        "Memory Allocation failure for Partial Device Info - Browse operation"));
            break; /* Break DO-WHILE loop */
        }

        param_device_info.data.aggr_data.data_len = sizeof(NAV_PARTIAL_DEVICE_INFO);
        param_device_info.type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO;

        parambag_status = PARAMBAG_API_GetParameter(((NAV_BROWSEMGR_BROWSE_PARAM *)upnp_cookie)->parameter_bag, &param_device_info, 1);
        if ( (PARAMBAG_STATUS_OK != parambag_status) ||
                (PARAMBAG_PARAMETER_VALID != param_device_info.validity) )
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Failed to fetch device info for Server [Param bag ID:0X%x - Error Code:%d]",
                        ((NAV_BROWSEMGR_BROWSE_PARAM *)upnp_cookie)->parameter_bag, parambag_status));

            break; /* Break DO-WHILE loop */
        }

        partial_device_info = (NAV_PARTIAL_DEVICE_INFO *)param_device_info.data.aggr_data.data;

        /* Parsing Object:"TotalMatchs" in XML response */
        /* Reference: TotalMatchs: Total Number of Objects in browse response */
        p_tmp_buf = NAV_DlnaUtil_GetFirstDocumentItem( (SYSTEMUTIL_XML_Document_t)action_response,
                                                       (const NAV_UBYTE *)NAV_TOTAL_MATCHES_STR);
        if(NULL != p_tmp_buf)
        {/* Object Found */
            total_matches = (NAV_ULONG)atoi((const char *) p_tmp_buf);
            free(p_tmp_buf);
        }/* Object NOT found */

        /* Update in Response Structures */
        p_browse_resp_raw->total_count = total_matches;
        p_browse_response->total_count = total_matches;

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "DLNA Parsing: XML Object-> TotalMatches : %d",
                    total_matches));

        /* DIDL-Lite result parsing */
        p_tmp_buf = NAV_DlnaUtil_GetFirstDocumentItem((SYSTEMUTIL_XML_Document_t)action_response,
                                                      (const NAV_UBYTE *)NAV_RESULT_STR);
        if(NULL != p_tmp_buf)
        {
            (void)SYSTEMUTIL_XML_ParseBuffer((const NAV_UBYTE *)p_tmp_buf,
                                                     &result_obj_domtree,
                                                     NAV_XML_GetContextHandle());
            free(p_tmp_buf);
        }
        else
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "DLNA Parsing: XML Object-> Result : (nil)\n"));
        }

        /******************* Perform DLNA XML Objects parsing *********************/
        /* Initialise count values */
        p_browse_resp_raw->number_returned = 0;
        p_browse_response->number_returned = 0;
        p_browse_response->containers_returned = 0;
        p_browse_response->items_returned = 0;

        p_browse_response->total_count = total_matches;

        /******************* CONTAINER Parsing *********************/

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "DLNA Parsing: CONTAINER objects of action response..."));

        /* Fetch the CONTAINER list from the domtree */
        container_list = SYSTEMUTIL_XML_Document_getElementsByTagName( result_obj_domtree, (const NAV_UBYTE *)NAV_CONTAINER_STR ); /* count */
        if( NULL != container_list )
        {
            /* Access the length of Container list */
            list_length =  SYSTEMUTIL_XML_NodeList_length( container_list ); /* count */


            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "DLNA Parsing: CONTAINER List lenght is %ld\n", list_length));


            for( loop_index = 0; loop_index < list_length; loop_index++ )
            {
                /* Fetch the CONTAINER element / node from the list */
                container_node = SYSTEMUTIL_XML_NodeList_item( container_list, loop_index ); /* reference */

                /* id */
                /* title */
                /* class */
                p_tmp_buf = NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
                                                             (const NAV_UBYTE *)"upnp:class");
                if (NULL != p_tmp_buf)
                {

                    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                "DLNA Parsing: CONTAINER Class found: %s", p_tmp_buf));


                    if( DLNA_OK != DLNA_SOAP_GetObjectType((char *) p_tmp_buf, &object_type) )
                    {
                        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                                    "DLNA Parsing: Container Object Type is Unknown [%s]",
                                    p_tmp_buf));
                    }
                    else
                    {
                        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                    "DLNA Parsing: Container Object Class:%s - Object Type:%d",
                                    p_tmp_buf, object_type));

                        /* Access the internal values or parameters */
                        p_obj_hndlr = object_handler;
                        while( NULL != p_obj_hndlr->handler )
                        {
                            if( p_obj_hndlr->obj_type == object_type )
                            {

                                NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                            "DLNA Parsing: Accessing elements of Container Object: %s",
                                            p_tmp_buf));

                                /* Fill the memory with NUL character. Mandatory
                                 * requirement from Engine/Application*/
                                memset((&object), '\0', sizeof(NAV_OBJECT));

                                object.type = object_type;
                                result = (*p_obj_hndlr->handler)( container_node, (&(object.generic_object)) );

                                /* CQ1122946 Navigator services has to be abstracted from Higher (EPGE) layer.*/

                                memcpy(object.udn, partial_device_info->udn, NAV_MAX_UDN_LEN);
                                break; /* Break WHILE loop */
                            }
                            else
                            {
                                p_obj_hndlr++;
                            }
                        }
                        if (DLNA_OK == result)
                        {
                            /* Copy the entries of parsed node to application memory area */
                            dlna_status = DLNA_SOAP_CopyObjectToClientMemory((&object),
                                    p_browse_response,
                                    upnp_cookie);
                            if(DLNA_OK == dlna_status)
                            {
                                NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                            "Copied Container Object [%s] elements to Appilcation memory",
                                            p_tmp_buf));

                                /* Update Object count in the Action response */
                                p_browse_resp_raw->number_returned++;
                                p_browse_response->number_returned++;
                                p_browse_response->containers_returned++;
                            }
                            else if(DLNA_OK_REACHED_MAX_APP_REQUEST == dlna_status)
                            {

                                NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                                            "Container: Reached Max application requested entry count"));

                                /* Free the memory allocated by iXML parser for Container Object/Node */
                                free(p_tmp_buf);

                                break; /* Break FOR loop */
                            }
                            else
                            {
                                NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                                            "Failed to Copy Container Object's [%s] elements to Appilcation memory [Error Code:%d]",
                                            p_tmp_buf, dlna_status));
                            }
                        }
                    }
                    /* Free the memory allocated by iXML parser for Container Object/Node */
                    free(p_tmp_buf);
                }
            }
            /* Free the memory allocated by iXML parser for Container List */
            SYSTEMUTIL_XML_NodeList_free( container_list );
        }
        else
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "DLNA Parsing: CONTAINER List is empty"));
        }

        /* Terminate processing if reached max application allocated memory */
        if(DLNA_OK_REACHED_MAX_APP_REQUEST == dlna_status)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "DLNA Parsing: CONTAINER-ITEMS: Reached Max application requested entry count"));

            break; /* Break DO-WHILE loop */
        }


        /******************* ITEM List Parsing *********************/

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "DLNA Parsing: ITEM objects of action response..."));

        /* Fetch the ITEM list from the domtree */
        item_list = SYSTEMUTIL_XML_Document_getElementsByTagName( result_obj_domtree, (const NAV_UBYTE *)NAV_ITEM_STR); /* malloc(!) */
        if( NULL != item_list )
        {
            /* Access the length tof ITEM List */
            list_length =  SYSTEMUTIL_XML_NodeList_length( item_list ); /* count */

            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "DLNA Parsing: ITEM List length is %ld", list_length));

            for( loop_index = 0; loop_index < list_length; loop_index++ )
            {
                item_node = SYSTEMUTIL_XML_NodeList_item( item_list, loop_index ); /* reference */

                p_tmp_buf = NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,(const NAV_UBYTE *)"upnp:class");
                if( NULL != p_tmp_buf )
                {

                    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                "DLNA Parsing: ITEM Class found: %s", p_tmp_buf));

                    if( DLNA_OK != DLNA_SOAP_GetObjectType((char *) p_tmp_buf, &object_type) )
                    {
                        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                                    "DLNA Parsing: Item Object Type is Unknown [%s]",
                                    p_tmp_buf));
                    }
                    else
                    {

                        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                    "DLNA Parsing: Item Object Class:%s - Object Type:%d",
                                    p_tmp_buf, object_type));

                        /* Access the internal values or parameters */
                        p_obj_hndlr = object_handler;
                        while(p_obj_hndlr->handler != NULL)
                        {
                            if(p_obj_hndlr->obj_type == object_type)
                            {

                                NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                            "DLNA Parsing: Accessing elements of Item Object: %s",
                                            p_tmp_buf));

                                /* Fill the memory with NUL character. Mandatory
                                 * requirement from Engine/Application*/
                                memset((&object), '\0', sizeof(NAV_OBJECT));

                                object.type = object_type;
                                result = (*p_obj_hndlr->handler)(item_node, (&(object.generic_object)));

                                /* CQ1122946 Navigator services has to be abstracted from Higher (EPGE) layer.*/

                                memcpy(object.udn, partial_device_info->udn, NAV_MAX_UDN_LEN);
                                break; /* Break WHILE loop */
                            }
                            else
                            {
                                p_obj_hndlr++;
                            }
                        }

                        if(DLNA_OK == result)
                        {
                            /* Copy the identified Item node parameters to Appilcation memory area */
                            dlna_status = DLNA_SOAP_CopyObjectToClientMemory((&object),
                                    p_browse_response,
                                    upnp_cookie);
                            if(DLNA_OK == dlna_status)
                            {

                                NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                            "Copied Item Object [%s] elements to Appilcation memory",
                                            p_tmp_buf));

                                p_browse_resp_raw->number_returned++;
                                p_browse_response->number_returned++;
                                p_browse_response->items_returned++;
                            }
                            else if(DLNA_OK_REACHED_MAX_APP_REQUEST == dlna_status)
                            {

                                NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                                            "DLNA Parsing: Items: Reached Max application requested entry count"));

                                /* Free the memory allocated by iXML parser for Container Object/Node */
                                free(p_tmp_buf);

                                break; /* Break FOR loop */
                            }
                            else
                            {
                                NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                                            "Failed to Copy Item Object's [%s] elements to Appilcation memory [Error Code:%d]",
                                            p_tmp_buf, dlna_status));
                            }
                        }
                    }
                    /* Free the memory allocated by iXML parser for Item Object/Node */
                    free(p_tmp_buf);
                }
            }
            /* Free the memory allocated by iXML parser for Container List */
            SYSTEMUTIL_XML_NodeList_free( item_list );
        }
        else
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "DLNA Parsing: ITEM List is empty..."));
        }
    } while (loop_cond);

    /* Free the dynamic memory used by iXML parser & local operations */
    if( NULL != result_obj_domtree )
        SYSTEMUTIL_XML_Document_free( result_obj_domtree );

    if((param_device_info.data_type == (PARAMBAG_PARAM_DATATYPE)PARAMBAG_PARAM_DATATYPE_AGGREGATE) && (NULL != param_device_info.data.aggr_data.data))
    {
        NAV_PORT_free(param_device_info.data.aggr_data.data);
    }

    NAV_LOG_EXIT();
    return;
}
#endif
#if 0
/*******************************************************************************
 *
 *  Function Name : DLNA_SOAP_GetObjectVal
 *
 *******************************************************************************/
/*!
 *  \brief    :
 *
 *  \param[in]:
 *
 *  \return   :
 *******************************************************************************/
static DLNA_RESULT DLNA_SOAP_GetObjectVal(NAV_UBYTE * src_str, NAV_UPNP_OBJ_TYPE *obj_type_list,
                                                        NAV_OBJECT_TYPE *obj_type)
{
    DLNA_RESULT status = DLNA_NOK;
    NAV_USHORT l_count = 0;

    for(l_count = 0; (obj_type_list[l_count].obj_val != CDS_DUMMY); l_count++)
    {
        if(0 == NAV_STRCMP(src_str, obj_type_list[l_count].obj_str))
        {
            *obj_type = obj_type_list[l_count].obj_val;
            status = DLNA_OK;
            break;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : DLNA_SOAP_GetContainerObjectType
 *
 *******************************************************************************/
/*!
 *  \brief    :
 *
 *  \param[in]:
 *
 *  \return   :
 *******************************************************************************/
static DLNA_RESULT DLNA_SOAP_GetContainerObjectType(NAV_UBYTE* src_str, NAV_OBJECT_TYPE *obj_type)
{
    DLNA_RESULT status = DLNA_NOK;
    NAV_UBYTE * temp_str = NULL;

    NAV_LOG_DECLARE_FUNCTION("DLNA_SOAP_GetContainerObjectType");

    temp_str = (NAV_UBYTE *)strstr((const char *)src_str, (const char *)NAV_DLNA_OBJ_SEPERATOR_STR);
    if(NULL != temp_str)
    {
        temp_str++; /*Increment to next char byte*/
        *obj_type = CDS_CONTAINER;
        status = DLNA_SOAP_GetObjectVal(temp_str, &(f_upnp_container_obj_types[0]), obj_type);
    }

    NAV_LOG_LOW_REPORT(( NAV_TRACE_INFO_LOW_REPORT," Ret Status:%d", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : DLNA_SOAP_GetItemObjectType
 *
 *******************************************************************************/
/*!
 *  \brief    :
 *
 *  \param[in]:
 *
 *  \return   :
 *******************************************************************************/
static DLNA_RESULT DLNA_SOAP_GetItemObjectType(NAV_UBYTE * src_str, NAV_OBJECT_TYPE *obj_type)
{
    DLNA_RESULT status = DLNA_NOK;
    NAV_UBYTE * temp_str = strstr((const char *)src_str, (const char *)NAV_DLNA_OBJ_SEPERATOR_STR);
    NAV_LOG_DECLARE_FUNCTION("DLNA_SOAP_GetItemObjectType");

    if(NULL != temp_str)
    {
        temp_str++; /*Increment to next char byte*/
        *obj_type = CDS_ITEM;
        status = DLNA_SOAP_GetObjectVal(temp_str, &(f_upnp_item_obj_types[0]), obj_type);
    }
    NAV_LOG_LOW_REPORT(( NAV_TRACE_INFO_LOW_REPORT," Ret Status:%d", status));
    return status;
}
#endif
/*******************************************************************************
 *
 *  Function Name : DLNA_SOAP_GetObjectType
 *
 *******************************************************************************/
/*!
 *  \brief    : This function finds the type of the object being parsed and updates
 *              it to the caller.
 *  \param[in]: char* - Pointer to Object string
 *  \param[out]: NAV_OBJECT_TYPE * - Pointer holding the response object type
 *
 *  \return   : DLNA_RESULT
 *                  DLNA_NOK - Failed to get required object type
 *                  DLNA_OK - Successfully got required object type
 *******************************************************************************/
#if 1
static DLNA_RESULT DLNA_SOAP_GetObjectType(char * upnp_class, NAV_OBJECT_TYPE *obj_type)
{
    DLNA_RESULT status = DLNA_OK;

    NAV_LOG_DECLARE_FUNCTION("DLNA_SOAP_GetObjectType");
    NAV_LOG_ENTRY();

    /* standard container types */

    if(strcmp(upnp_class, "object.container") == 0)
    {
        *obj_type = CDS_CONTAINER;
    }
    else if(strcmp(upnp_class, "object.container.person") == 0)
    {
        *obj_type = CDS_PERSON;
    }
    else if(strcmp(upnp_class, "object.container.album") == 0)
    {
        *obj_type = CDS_ALBUM;
    }
    else if(strcmp(upnp_class, "object.container.playlistContainer") == 0)
    {
        *obj_type = CDS_PLAYLIST_CONTAINER;
    }
    else if(strcmp(upnp_class, "object.container.genre") == 0)
    {
        *obj_type = CDS_GENRE;
    }
    else if(strcmp(upnp_class, "object.container.storageSystem") == 0)
    {
        *obj_type = CDS_STORAGE_SYSTEM;
    }
    else if(strcmp(upnp_class, "object.container.storageVolume") == 0)
    {
        *obj_type = CDS_STORAGE_VOLUME;
    }
    else if(strcmp(upnp_class, "object.container.storageFolder") == 0)
    {
        *obj_type = CDS_STORAGE_FOLDER;
    }
    else if(strcmp(upnp_class, "object.container.person.musicArtist") == 0)
    {
        *obj_type = CDS_MUSIC_ARTIST;
    }
    else if(strcmp(upnp_class, "object.container.album.photoAlbum") == 0)
    {
        *obj_type = CDS_PHOTO_ALBUM;
    }
    else if(strcmp(upnp_class, "object.container.album.musicAlbum") == 0)
    {
        *obj_type = CDS_MUSIC_ALBUM;
    }
    else if(strcmp(upnp_class, "object.container.genre.musicGenre") == 0)
    {
        *obj_type = CDS_MUSIC_GENRE;
    }
    else if(strcmp(upnp_class, "object.container.genre.movieGenre") == 0)
    {
        *obj_type = CDS_MOVIE_GENRE;
    }
    /* private container types */
    else if(strcmp(upnp_class, "object.container.audioRoot") == 0)
    {
        *obj_type = PRIVATE_AUDIO_ROOT;
    }
    else if(strcmp(upnp_class, "object.container.videoRoot") == 0)
    {
        *obj_type = PRIVATE_VIDEO_ROOT;
    }
    else if(strcmp(upnp_class, "object.container.imageRoot") == 0)
    {
        *obj_type = PRIVATE_IMAGE_ROOT;
    }
    else if(strcmp(upnp_class, "object.container.internetRoot") == 0)
    {
        *obj_type = PRIVATE_INTERNET_ROOT;
    }
    else if(strcmp(upnp_class, "object.container.folderRoot") == 0)
    {
        *obj_type = PRIVATE_FOLDER_ROOT;
    }
    else if(strcmp(upnp_class, "object.container.genreRoot") == 0)
    {
        *obj_type = PRIVATE_GENRE_ROOT;
    }
    else if(strcmp(upnp_class, "object.container.publisherRoot") == 0)
    {
        *obj_type = PRIVATE_PUBLISHER_ROOT;
    }
    else if(strcmp(upnp_class, "object.container.albumRoot") == 0)
    {
        *obj_type = PRIVATE_ALBUM_ROOT;
    }
    else if(strcmp(upnp_class, "object.container.playlistRoot") == 0)
    {
        *obj_type = PRIVATE_PLAYLIST_ROOT;
    }
    else if(strcmp(upnp_class, "object.container.artistRoot") == 0)
    {
        *obj_type = PRIVATE_ARTIST_ROOT;
    }
    else if(strcmp(upnp_class, "object.container.dateRoot") == 0)
    {
        *obj_type = PRIVATE_DATE_ROOT;
    }
    else if(strcmp(upnp_class, "object.container.allRoot") == 0)
    {
        *obj_type = PRIVATE_ALL_ROOT;
    }
    /* ITEM TYPES */
    else if(strcmp(upnp_class, "object.item") == 0)
    {
        *obj_type = CDS_ITEM;
    }
    else if(strcmp(upnp_class, "object.item.audioItem") == 0)
    {
        *obj_type = CDS_AUDIO_ITEM;
    }
    else if(strcmp(upnp_class, "object.item.imageItem") == 0)
    {
        *obj_type = CDS_IMAGE_ITEM;
    }
    else if(strcmp(upnp_class, "object.item.playlistItem") == 0)
    {
        *obj_type = CDS_PLAYLIST_ITEM;
    }
    else if(strcmp(upnp_class, "object.item.textItem") == 0)
    {
        *obj_type = CDS_TEXT_ITEM;
    }
    else if(strcmp(upnp_class, "object.item.videoItem") == 0)
    {
        *obj_type = CDS_VIDEO_ITEM;
    }
    else if(strcmp(upnp_class, "object.item.audioItem.audioBook") == 0)
    {
        *obj_type = CDS_AUDIO_BOOK;
    }
    else if(strcmp(upnp_class, "object.item.audioItem.audioBroadcast") == 0)
    {
        *obj_type = CDS_AUDIO_BROADCAST;
    }
    else if(strcmp(upnp_class, "object.item.audioItem.musicTrack") == 0)
    {
        *obj_type = CDS_MUSIC_TRACK;
    }
    else if(strcmp(upnp_class, "object.item.imageItem.photo") == 0)
    {
        *obj_type = CDS_PHOTO;
    }
    else if(strcmp(upnp_class, "object.item.videoItem.musicVideoClip") == 0)
    {
        *obj_type = CDS_MUSIC_VIDEOCLIP;
    }
    else if(strcmp(upnp_class, "object.item.videoItem.movie") == 0)
    {
        *obj_type = CDS_MOVIE;
    }
    else if(strcmp(upnp_class, "object.item.videoItem.videoBroadcast") == 0)
    {
        *obj_type = CDS_VIDEO_BROADCAST;
    }
    else
    {
        *obj_type = CDS_DUMMY;
        status = DLNA_NOK;
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"return status = %d", status));

    NAV_LOG_EXIT();

    return status;
}
#else
static DLNA_RESULT DLNA_SOAP_GetObjectType(char * upnp_class, NAV_OBJECT_TYPE *obj_type)
{
    DLNA_RESULT status = DLNA_NOK;
    NAV_UBYTE *temp_ptr = NULL;
    NAV_LOG_DECLARE_FUNCTION("DLNA_SOAP_GetObjectType");

    *obj_type = CDS_DUMMY;

    if(NULL != (temp_ptr = strstr((const char *)upnp_class, (const char *)"object")))
    {
        if(NULL != (temp_ptr = strstr((const char *)upnp_class, (const char *)"container")))
            status = DLNA_SOAP_GetContainerObjectType(temp_ptr, obj_type);

        else if(NULL != (temp_ptr = strstr((const char *)upnp_class, (const char *)"item")))
            status = DLNA_SOAP_GetItemObjectType(temp_ptr, obj_type);
    }

    NAV_LOG_LOW_REPORT(( NAV_TRACE_INFO_LOW_REPORT," Ret Status:%d", status));

    return status;
}
#endif

/*******************************************************************************
 *
 *  Function Name : DLNA_SOAP_CopyObjectToClientMemory
 *
 *******************************************************************************/
/*!
 *  \brief    :This function copies the browsed object metadata to application/client's
 *             memory area.
 *
 *  \param[in]: NAV_OBJECT *          - Pointer the parsed objects metadata
 *  \param[in]: NAV_BROWSE_RESPONSE * - Pointer to appln structure holding memory area
 *  \param[in]: void *                - Pointer holding browse request information

 *  \return   :status of copying to clients memory
 *                  DLNA_NOK - Failed to copy parsed response object data to application
 *                             memory areaa
 *                  DLNA_INVALID_PARAMS - Received Invalid function arguments
 *                  DLNA_OK - Successfully copied parsed response object to application
 *******************************************************************************/
static DLNA_RESULT DLNA_SOAP_CopyObjectToClientMemory(NAV_OBJECT *object,
        NAV_BROWSE_RESPONSE *p_browse_response,
        void *upnp_cookie)
{
    DLNA_RESULT status = DLNA_NOK;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_BROWSEMGR_BROWSE_PARAM *simultaneous_browse_index = (NAV_BROWSEMGR_BROWSE_PARAM *)upnp_cookie;

    NAV_LOG_DECLARE_FUNCTION("DLNA_SOAP_CopyObjectToClientMemory");
    NAV_LOG_ENTRY();

    do
    {
        /* Validate incoming function arguments */
        if( (NULL == object) || (NULL == p_browse_response) || (NULL == upnp_cookie) )
        {
            NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                        "Received INVALID function arguments..."));

            status = DLNA_INVALID_PARAMS;
            break; /* Break DO-WHILE loop */
        }
        /* Map Application's memory area for copy response data */
        p_browse_response->p_dlna_object = (NAV_OBJECT *) simultaneous_browse_index->browse_request->application_mem.allocated_memory;

        /* Verify whether reached max application memory limit */
        if(p_browse_response->number_returned >= simultaneous_browse_index->browse_request->requested_count)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Reached max application requested entries count - No further copy !!!!"));

            status = DLNA_OK_REACHED_MAX_APP_REQUEST; /* Should be Fine */
            break; /* Break DO-WHILE loop */
        }
        /* Copy the data object to application memory area */
        /* Ref: Empty parameters will be filled with NUL '\0' character at the
         * caller function, when memory 'NAV_OBJECT *object' pointer is allocated.
         */
        memcpy( &(p_browse_response->p_dlna_object[p_browse_response->number_returned]),
                object, sizeof(NAV_OBJECT) );

        status = DLNA_OK;

    }while ( loop_cond );


    NAV_LOG_LOW_REPORT(( NAV_TRACE_INFO_LOW_REPORT,
                "Exitting function DLNA_SOAP_CopyObjectToClientMemory() : [Status:%d]",
                status));

    NAV_LOG_EXIT();
    return status ;
}

/*******************************************************************************
 *
 *  Function Name : DLNA_SEARCHMGR_CopyObjectToClientMemory
 *
 *******************************************************************************/
/*!
 *  \brief    :This function copies the searchd object metadata to application/client's
 *             memory area.
 *
 *  \param[in]: NAV_OBJECT *          - Pointer the parsed objects metadata
 *  \param[in]: NAV_SEARCH_RESPONSE * - Pointer to appln structure holding memory area
 *  \param[in]: void *                - Pointer holding search request information

 *  \return   :status of copying to clients memory
 *                  DLNA_NOK - Failed to copy parsed response object data to application
 *                             memory areaa
 *                  DLNA_INVALID_PARAMS - Received Invalid function arguments
 *                  DLNA_OK - Successfully copied parsed response object to application
 *******************************************************************************/
static DLNA_RESULT DLNA_SEARCHMGR_CopyObjectToClientMemory(NAV_OBJECT *object,
        NAV_SEARCH_RESPONSE *p_search_response,
        void *upnp_cookie)
{
    DLNA_RESULT status = DLNA_NOK;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_SEARCHMGR_SEARCH_PARAM *simultaneous_search_index = (NAV_SEARCHMGR_SEARCH_PARAM *)upnp_cookie;

    NAV_LOG_DECLARE_FUNCTION("DLNA_SEARCHMGR_CopyObjectToClientMemory");
    NAV_LOG_ENTRY();

    do
    {
        /* Validate incoming function arguments */
        if( (NULL == object) || (NULL == p_search_response) || (NULL == upnp_cookie) )
        {
            NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                        "Received INVALID function arguments..."));

            status = DLNA_INVALID_PARAMS;
            break; /* Break DO-WHILE loop */
        }

        /* Map Application's memory area for copy response data */
        p_search_response->p_dlna_object = (NAV_OBJECT *) simultaneous_search_index->search_request->application_mem.allocated_memory;


        /* Verify whether reached max application memory limit */
        if(p_search_response->number_returned >= simultaneous_search_index->search_request->requested_count)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Reached max application requested entries count - No further copy !!!!"));

            status = DLNA_OK_REACHED_MAX_APP_REQUEST; /* Should be Fine */
            break; /* Break DO-WHILE loop */
        }
        /* Copy the data object to application memory area */
        /* Ref: Empty parameters will be filled with NUL '\0' character at the
         * caller function, when memory 'NAV_OBJECT *object' pointer is allocated.
         */
        memcpy( &(p_search_response->p_dlna_object[p_search_response->number_returned]),
                object, sizeof(NAV_OBJECT) );

        status = DLNA_OK;

    }while ( loop_cond );

    NAV_LOG_LOW_REPORT(( NAV_TRACE_INFO_LOW_REPORT,
                "Exitting function DLNA_SOAP_CopyObjectToClientMemory() : [Status:%d]",
                status));

    NAV_LOG_EXIT();
    return status ;
}




/*  CQ886958: Mediashare Phase2 Implementation  */

/*******************************************************************************
*
*  Function Name : NAV_BROWSEMGR_Getplaylistparams
*
*******************************************************************************/
/*!
*  \brief    :This function prepares playlist params and post to Nav Task
*
*
*  \param[in]: sess_hdl          - Session handle for browse session
*  \param[in]: properties - input navigator session property
*  \param[in]: GetProperties_Callback - getsession properties callback
*  \param[in]: user_ctx    - used for request/response mapping
*
*          \return  Returns the status of the request as NAV_API_STATUS.
*                  Possible values are
*             1. NAV_STATUS_OK - If succesful with the Un-Initialisation
*             2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
*                               Navigator are not destroyed *
*             3. NAV_STATUS_OK - If Success
*
*******************************************************************************/
NAV_API_STATUS NAV_BROWSEMGR_Prepareplaylistpld(NAV_IN      NAV_OPERATION_HANDLE sess_hdl,
                                               NAV_IN_OUT  NAV_SESSION_PROPERTY *properties,
                                               NAV_IN      NAV_GetSessionPropertiesCallBackFn GetProperties_Callback,
                                               NAV_IN      NAV_USER_COOKIE user_ctx,
                                               NAV_IN_OUT  NAV_BROWSE_GETSESSIONPROPERTIES_PL **payload)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_SESSION_PROPERTY   *property;
    NAV_PLYALIST_PARAMETERS   *received_playlist_ptr;
    NAV_PLYALIST_PARAMETERS *playlist_total_and_index;
    NAV_BOOL   failed = NAV_FALSE;
    NAV_USHORT icount = 0;
    NAV_USHORT temp_count = 0;
    NAV_BROWSE_GETSESSIONPROPERTIES_PL *temp_payload = *payload;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_Prepareplaylistpld");
    NAV_LOG_ENTRY();

    do
    {
        /* Validate the data sent as input */
        if( properties->data.aggr_data.data_len != sizeof(NAV_PLYALIST_PARAMETERS))
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                      "wrong parameters passed"));

            break;
        }

        received_playlist_ptr = properties->data.aggr_data.data;

        /* check for pointers NULL conditions */
        if(NULL == received_playlist_ptr
           || NULL == received_playlist_ptr->parent_object_id.string
           || NULL == received_playlist_ptr->name_of_file.string
           || NULL == received_playlist_ptr->application_mem.allocated_memory)
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                      "NULL pointers Passed"));

            break;
        }
        /* For Now, only title based sorting is supported */
        if( NULL != received_playlist_ptr->sort_values )
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                       "only title based sorting supported"));
            status = NAV_STATUS_NOT_OK;
            break;
        }
         /*Allocating for payload as it is asynchronus handling*/
        temp_payload = (NAV_BROWSE_GETSESSIONPROPERTIES_PL *)NAV_PORT_malloc(sizeof(NAV_BROWSE_GETSESSIONPROPERTIES_PL));
        if ( NULL == temp_payload )
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                      "NAV_PORT_malloc failed"));

            break;
        }
        /* make pointer from other function point to allocated memory */
        (*payload) = temp_payload;

          /*Allocating for properties as it is asynchronus handling*/
        property = (NAV_SESSION_PROPERTY *)NAV_PORT_malloc(sizeof(NAV_SESSION_PROPERTY));
        if ( NULL == property )
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                      "NAV_PORT_malloc failed"));
            NAV_PORT_free(temp_payload);      /* Free the allocated memory */
            break;
        }
        memcpy( property, properties, sizeof(NAV_SESSION_PROPERTY));

          /*Allocating for properties as it is asynchronus handling*/
        playlist_total_and_index = (NAV_PLYALIST_PARAMETERS *)NAV_PORT_malloc(sizeof(NAV_PLYALIST_PARAMETERS));
        if ( NULL == playlist_total_and_index )
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                      "NAV_PORT_malloc failed"));
            NAV_PORT_free(temp_payload);      /* Free the allocated memory */
            NAV_PORT_free(property);
            break;
        }
        memcpy( playlist_total_and_index, properties->data.aggr_data.data, sizeof(NAV_PLYALIST_PARAMETERS));

          /*Allocating for internal pointers of properties as it is asynchronus handling*/
        playlist_total_and_index->parent_object_id.string = NAV_PORT_malloc(received_playlist_ptr->parent_object_id.string_len);

        if ( NULL == playlist_total_and_index->parent_object_id.string )
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                      "NAV_PORT_malloc failed"));
            NAV_PORT_free(playlist_total_and_index);
            NAV_PORT_free(property);
            NAV_PORT_free(temp_payload);      /* Free the allocated memory */
            break;
        }
        strncpy((char *)playlist_total_and_index->parent_object_id.string,
                (const char *)received_playlist_ptr->parent_object_id.string,
                received_playlist_ptr->parent_object_id.string_len);

          /*Allocating for internal pointers of properties as it is asynchronus handling*/
        playlist_total_and_index->name_of_file.string = NAV_PORT_malloc(received_playlist_ptr->name_of_file.string_len);

        if ( NULL == playlist_total_and_index->name_of_file.string )
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                      "NAV_PORT_malloc failed"));
            NAV_PORT_free(playlist_total_and_index->parent_object_id.string);
            NAV_PORT_free(playlist_total_and_index);
            NAV_PORT_free(property);
            NAV_PORT_free(temp_payload);      /* Free the allocated memory */
            break;
        }
        strncpy((char *) playlist_total_and_index->name_of_file.string, (char *)received_playlist_ptr->name_of_file.string,
                                                            received_playlist_ptr->name_of_file.string_len);

        /* For Future use, currently this if condition is alwasy false
           please check for memory freeing of below allocations once it is enabled everywhere */

        if((received_playlist_ptr->number_of_sort_types > 0) && (NULL != received_playlist_ptr->sort_values))
        {
            /*Allocating for internal pointers of properties as it is asynchronus handling*/
            playlist_total_and_index->sort_values = NAV_PORT_malloc(received_playlist_ptr->number_of_sort_types *
                                                                    sizeof(NAV_SORT_PARAMETERS));

            if ( NULL == playlist_total_and_index->sort_values )
            {
                NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                          "NAV_PORT_malloc failed"));
                NAV_PORT_free(playlist_total_and_index->parent_object_id.string);   /* Free the allocated memory */
                NAV_PORT_free(playlist_total_and_index->name_of_file.string);
                NAV_PORT_free(property);
                NAV_PORT_free(temp_payload);
                break;
            }
            memcpy( playlist_total_and_index->sort_values, received_playlist_ptr->sort_values,
                    received_playlist_ptr->number_of_sort_types * sizeof(NAV_SORT_PARAMETERS));

            switch( received_playlist_ptr->sort_values->type_of_data )
            {
                case NAV_TYPE_INT       :
                 playlist_total_and_index->sort_values->array_of_data.int_value =
                      NAV_PORT_malloc(received_playlist_ptr->sort_values->number_of_parameters);
                 if( NULL == playlist_total_and_index->sort_values->array_of_data.int_value)
                 {
                     failed = NAV_TRUE;
                 }
                 else
                 {
                     memcpy(playlist_total_and_index->sort_values->array_of_data.int_value,
                            received_playlist_ptr->sort_values->array_of_data.int_value,
                            (sizeof(NAV_ULONG) * received_playlist_ptr->sort_values->number_of_parameters));
                 }
                 break;

                case NAV_TYPE_STRING    :
                 playlist_total_and_index->sort_values->array_of_data.string_data =
                  NAV_PORT_malloc(received_playlist_ptr->sort_values->number_of_parameters
                                                                       * sizeof(NAV_UINT32));

                 if( NULL == playlist_total_and_index->sort_values->array_of_data.string_data )
                 {
                     failed = NAV_TRUE;
                     break;
                 }
                 else
                 {
                     memcpy(playlist_total_and_index->sort_values->array_of_data.string_data,
                            received_playlist_ptr->sort_values->array_of_data.string_data,
                            ((received_playlist_ptr->sort_values->number_of_parameters)
                                                                    * sizeof(NAV_UINT32)));
                 }

                 for(icount = 0; icount < received_playlist_ptr->sort_values->number_of_parameters; icount++)
                 {
                     playlist_total_and_index->sort_values->array_of_data.string_data[icount].string =
                      NAV_PORT_malloc(received_playlist_ptr->sort_values->array_of_data.string_data[icount].string_len);

                     if( NULL == playlist_total_and_index->sort_values->array_of_data.string_data[icount].string )
                     {
                         NAV_PORT_free(playlist_total_and_index->sort_values->array_of_data.string_data);
                         /* Free the memory which is already allocated before malloc failed */
                         while(temp_count < icount)
                         {
                             NAV_PORT_free(playlist_total_and_index->sort_values->array_of_data.string_data[temp_count].string);
                         }
                         failed = NAV_TRUE;
                         break;
                     }
                     else
                     {
                         memcpy(playlist_total_and_index->sort_values->array_of_data.string_data[icount].string,
                                received_playlist_ptr->sort_values->array_of_data.string_data[icount].string,
                                received_playlist_ptr->sort_values->array_of_data.string_data[icount].string_len);
                     }
                 }
                 break;

                case NAV_TYPE_AGGREGATE :
                 playlist_total_and_index->sort_values->array_of_data.aggr_data =
                  NAV_PORT_malloc(received_playlist_ptr->sort_values->number_of_parameters
                                                                       * sizeof(NAV_UINT32));

                 if( NULL == playlist_total_and_index->sort_values->array_of_data.aggr_data )
                 {
                     failed = NAV_TRUE;
                     break;
                 }
                 else
                 {
                     memcpy(playlist_total_and_index->sort_values->array_of_data.aggr_data,
                            received_playlist_ptr->sort_values->array_of_data.aggr_data,
                            ((received_playlist_ptr->sort_values->number_of_parameters)
                                                                    * sizeof(NAV_INT32)));

                 }

                 for(icount = 0; icount < received_playlist_ptr->sort_values->number_of_parameters; icount++)
                 {
                     playlist_total_and_index->sort_values->array_of_data.aggr_data[icount].data =
                      NAV_PORT_malloc(received_playlist_ptr->sort_values->number_of_parameters);

                     if( NULL == playlist_total_and_index->sort_values->array_of_data.aggr_data[icount].data )
                     {
                         NAV_PORT_free(playlist_total_and_index->sort_values->array_of_data.aggr_data);
                         /* Free the memory which is already allocated before malloc failed */
                         while(temp_count < icount)
                         {
                             NAV_PORT_free(playlist_total_and_index->sort_values->array_of_data.aggr_data[temp_count].data);
                         }
                         failed = NAV_TRUE;
                         break;
                     }
                     else
                     {
                         memcpy(playlist_total_and_index->sort_values->array_of_data.aggr_data[icount].data,
                                received_playlist_ptr->sort_values->array_of_data.aggr_data[icount].data,
                                received_playlist_ptr->sort_values->array_of_data.aggr_data[icount].data_len);
                     }
                 }
                 break;

                default:
                      break;
            }

            /* Above switch cases malloc failure case is handled below */
            if( NAV_TRUE == failed )
            {
                NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                          "NAV_PORT_malloc failed"));
                NAV_PORT_free(temp_payload);      /* Free the allocated memory */
                NAV_PORT_free(property);
                NAV_PORT_free(playlist_total_and_index);
                NAV_PORT_free(playlist_total_and_index->parent_object_id.string);
                NAV_PORT_free(playlist_total_and_index->name_of_file.string);
                NAV_PORT_free(playlist_total_and_index->sort_values);
                break;
            }
        }

        /* Proper Assignments for pointers */
        property->data.aggr_data.data = (void *)playlist_total_and_index;

        temp_payload->getsessionprop_callback   = GetProperties_Callback;
        temp_payload->properties                = property;
        temp_payload->session_handle            = sess_hdl;
        temp_payload->user_ctx                  = user_ctx;

        status = NAV_STATUS_OK;

    }while(loop_cond);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"return status = 0X%X",status));
    NAV_LOG_EXIT();

    return (status);
}

/*******************************************************************************
*
*  Function Name : NAV_SetParameter
*
*******************************************************************************/
/*!
*  \brief    :This function sets parameter(s) either locally or at server side.
*
*   *
*  \param[in] session_handle           - Handle to the session.
*  \param[in] param_bag                - Parameter bag containing parameters that need to be set.
*  \param[in]SetParmeter_Callback   - callback which will be called after SetParameter
*  \param[in] user_ctx                   - Client User Context which is returned as-is
*                                                  in the call-back function NAV_SetParameterCallBackFn
*
*  \return  Returns the status of the request as NAV_API_STATUS.
*                  Possible values are
*             1. NAV_STATUS_OK              - If succesful
*             2. NAV_STATUS_NOT_OK       - in case of failure
*
*******************************************************************************/
NAV_API_STATUS NAV_SetParameter(NAV_OPERATION_HANDLE       session_handle,
                                PARAMBAG_PARAMETER_BAG     param_bag,
                                NAV_SetParameterCallBackFn SetParameter_Callback,
                                NAV_USER_COOKIE            user_ctx)
{
   NAV_API_STATUS                   status = NAV_STATUS_OK;
   NAV_INT_PAYLOAD                  worker_thrd_paylaod;
   PARAMBAG_API_STATUS              parambag_status = PARAMBAG_STATUS_NOT_OK;
   PARAMBAG_BAG_PARAMETER           get_parameter = {0,};
   NAV_PARAM_LAST_VIEWED_POSITION   *lvp_payload = NULL;
   NAV_BOOL                         loop_cond = NAV_FALSE;
   OS_STATUS                        os_status = OS_FAILURE;
   NAV_PARTIAL_DEVICE_INFO          *partial_device_info = NULL;

   NAV_LOG_DECLARE_FUNCTION("NAV_SetParameter");
   NAV_LOG_ENTRY();

  /* At present things are done specific to LVP and can be enhanced in future for generecity*/

   session_handle=session_handle;
   SetParameter_Callback=SetParameter_Callback;
   memset(&worker_thrd_paylaod, 0, sizeof(NAV_INT_PAYLOAD));

   do
   {

       memset(&(get_parameter), '\0', sizeof(PARAMBAG_BAG_PARAMETER));

       get_parameter.type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SET_PARAM_LVP_AT_SERVER;

       parambag_status = PARAMBAG_API_GetParameter(param_bag, &get_parameter, 1);

       if ( (PARAMBAG_STATUS_OK != parambag_status) ||
            (PARAMBAG_PARAMETER_VALID != get_parameter.validity) )
       {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Failed to get set parameter param type [Error Code:%d]", parambag_status));

            status = NAV_STATUS_INVALID_PARAMS;
            break;
       }
       else
       {
            /* Get values from parambag and set in payload */
            lvp_payload = (NAV_PARAM_LAST_VIEWED_POSITION *)NAV_PORT_malloc(sizeof(NAV_PARAM_LAST_VIEWED_POSITION));

            if ( NULL == lvp_payload )
            {
                NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                          "NAV_PORT_malloc failed"));
                status = NAV_STATUS_INVALID_PARAMS;
                break;
            }

            lvp_payload->user_ctx = user_ctx;

            memset(&(get_parameter), '\0', sizeof(PARAMBAG_BAG_PARAMETER));

            get_parameter.data_type = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
            get_parameter.data.aggr_data.data = (NAV_PARTIAL_DEVICE_INFO *) NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
            if(NULL == get_parameter.data.aggr_data.data)
            {
                NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "Memory Allocation failure for Control URL - SetParam operation"));
                status = NAV_STATUS_INVALID_PARAMS;
                break;
            }

            get_parameter.data.aggr_data.data_len = sizeof(NAV_PARTIAL_DEVICE_INFO);
            get_parameter.type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO;

            parambag_status = PARAMBAG_API_GetParameter(param_bag, &get_parameter, 1);
            if ( (PARAMBAG_STATUS_OK != parambag_status) ||
                    (PARAMBAG_PARAMETER_VALID != get_parameter.validity) )
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "Failed to fetch Device Info for Server [ Error Code:%d]", parambag_status));
                status = NAV_STATUS_INVALID_PARAMS;
                break;
            }
            else
            {
                partial_device_info = (NAV_PARTIAL_DEVICE_INFO *)get_parameter.data.aggr_data.data;
                lvp_payload->x_md_service_handle = partial_device_info->x_md_service_handle;
                lvp_payload->client_handle       = partial_device_info->upnp_wrap_client_handle;
                NAV_PORT_free(get_parameter.data.aggr_data.data);
            }

            memset(&(get_parameter), '\0', sizeof(PARAMBAG_BAG_PARAMETER));

            get_parameter.data.string_data.string = (NAV_UBYTE *) NAV_PORT_malloc(NAV_MAX_STR_LEN);
            if(NULL == get_parameter.data.string_data.string)
            {
                NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "Memory Allocation failure for Control URL - Browse operation"));
                status = NAV_STATUS_INVALID_PARAMS;
                break;
            }

            get_parameter.type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SET_PARAM_LVP_STR_OBJECT_ID;

            parambag_status = PARAMBAG_API_GetParameter(param_bag, &get_parameter, 1);
            if ( (PARAMBAG_STATUS_OK != parambag_status) ||
                    (PARAMBAG_PARAMETER_VALID != get_parameter.validity) )
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "Failed to fetch Device ID for setparam [Error Code:%d]", parambag_status));
                status = NAV_STATUS_INVALID_PARAMS;

                break;
            }
            else
            {
                strncpy((char *)(lvp_payload->object_id),(char *)get_parameter.data.string_data.string, NAV_MAX_STR_LEN );
                NAV_PORT_free(get_parameter.data.string_data.string);
            }

            memset(&(get_parameter), '\0', sizeof(PARAMBAG_BAG_PARAMETER));

            get_parameter.type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_SET_PARAM_LVP_INT_LVP;

            parambag_status = PARAMBAG_API_GetParameter(param_bag, &get_parameter, 1);
            if ( (PARAMBAG_STATUS_OK != parambag_status) ||
                    (PARAMBAG_PARAMETER_VALID != get_parameter.validity) )
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "Failed to fetch LVP fro SetParam [Error Code:%d]", parambag_status));
                status = NAV_STATUS_INVALID_PARAMS;

                break;
            }
            else
            {
                lvp_payload->lvp = ((get_parameter.data.int_value)/(CONVERT_MILLISECS_TO_SECS));
            }


            worker_thrd_paylaod.type           =   NAV_INT_PAYLOAD_TYPE_SET_LVP_AT_SERVER;
            worker_thrd_paylaod.pHandler_param =  (void *)lvp_payload;
            worker_thrd_paylaod.handler        =  NAV_SetParameter_LastViewedPosition;
       }

       /*Async post to Navigator task for setting the parameter */
       if(status != NAV_STATUS_OK)
       {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                              "Not able to set parameter"));
            break;
       }

       os_status = OSQEasyPost( &worker_thrd_paylaod,
                                       sizeof(NAV_INT_PAYLOAD),
                                       NAV_EV_QUEUE,
                                       OSGetTaskID(),
                                       NAV_TASK_ID,
                                       NAV_EV_NEW_WORK);
       if (OS_NO_ERR != os_status)
       {
              NAV_PORT_free(lvp_payload);
              NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                                "OSQEasyPost failed with os_status X%X",os_status));
       }
       else
       {
           status = NAV_STATUS_ASYNC;
       }
   }while(loop_cond);

   NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                       "return status = 0X%X",status));
   NAV_LOG_EXIT();

return (status);

}

NAV_SETOBJECT_PARAM *GetFreeSlot_Simult_SetObject_Array(NAV_SET_PARAM_PAYLOAD   *set_param_payload, NAV_PARTIAL_DEVICE_INFO * p_partial_dev_info)
{
    NAV_SETOBJECT_PARAM * phdlr_info = NULL;
    NAV_UBYTE l_count = 0;

    NAV_SETOBJ_SemLock();
    for(l_count = 0; l_count < NAV_MAX_SIMULTANEOUS_SETOBJECT_REQUESTS; l_count++)
    {
        if(NAV_FALSE == g_simultaneous_setobject[l_count].in_use)
        {
            g_simultaneous_setobject[l_count].in_use = NAV_TRUE;
            g_simultaneous_setobject[l_count].set_param_payload = set_param_payload;
            g_simultaneous_setobject[l_count].upnp_wrap_client_handle = p_partial_dev_info->upnp_wrap_client_handle;
            g_simultaneous_setobject[l_count].cds_service_handle = p_partial_dev_info->cds_service_handle;
            g_simultaneous_setobject[l_count].x_md_service_handle = p_partial_dev_info->x_md_service_handle;
            g_simultaneous_setobject[l_count].index = l_count;
            phdlr_info = &g_simultaneous_setobject[l_count];
            break;
        }
    }
    NAV_SETOBJ_SemUnLock();
    return phdlr_info;
}

void FillSourceParams_For_Browse(NAV_BROWSEMGR_BROWSE_PARAM * src_params, NAV_SET_PARAM_PAYLOAD   *set_param_payload)
{
    src_params->uniqueid_index = NAV_INVALID_ULONG_IDENTFIER;
    src_params->in_use = NAV_FALSE;
    src_params->parameter_bag = PARAMBAG_INVALID_HANDLE;
    src_params->session_handle = NAV_INVALID_HANDLE;
    src_params->session_state = NAV_BRWSR_STATE_IDLE;
    src_params->user_ctx = NAV_INVALID_INDEX;
    src_params->browse_callback = NULL;
    src_params->browse_request->application_mem.allocated_memory= NULL;
    src_params->browse_request->application_mem.allocate_size= 0;
    src_params->browse_request->browse_filter.filter = NULL;
    src_params->browse_request->browse_filter.number_of_filters = 0;
    src_params->browse_request->browse_flag = NAV_BROWSE_METADATA;
    src_params->browse_request->object_id = set_param_payload->set_param_info.object_id;
    src_params->browse_request->param_bag = PARAMBAG_INVALID_HANDLE;
    src_params->browse_request->property_filters.no_of_values = 1;
    src_params->browse_request->property_filters.filter_type[0] = setobject_data_info[set_param_payload->set_param_info.set_param_type].nav_filter_type;
    src_params->browse_request->property_filters.param_bag = PARAMBAG_INVALID_HANDLE;
    src_params->browse_request->requested_count = 1;
    src_params->browse_request->starting_index= 0;
}


void FillAction_Req_Params( NAV_ACTION_REQ_PARAMS *req_params, NAV_SET_PARAM_PAYLOAD   *set_param_payload )
{
    req_params->object_id = set_param_payload->set_param_info.object_id;
    req_params->filter_object.no_of_values = 1;
    req_params->filter_object.filter_type[0] = setobject_data_info[set_param_payload->set_param_info.set_param_type].nav_filter_type;
    req_params->filter_object.param_bag = PARAMBAG_INVALID_HANDLE;
    req_params->requested_count = 1;
    req_params->req_type = NAV_BROWSE_METADATA;
    req_params->search_criteria.criteria_str = NULL;
    req_params->sort_criteria.sort_order = NAV_SORT_ORDER_NONE;
    req_params->sort_criteria.type_of_sort = NAV_SORT_NONE;
    req_params->starting_index = 0;
}

void FillHandlerInfo_for_Browse( NAV_BROWSE_ACTION_HANDLER *phdlr_info, NAV_PARTIAL_DEVICE_INFO * p_partial_dev_info )
{
    phdlr_info->pdevice_info = p_partial_dev_info;
    phdlr_info->psub_session_instance = NULL;
    phdlr_info->paccept_lang = NULL;
    phdlr_info->paccept_lang = NULL;
    NAV_BROWSEMGR_FillBrowseStrParams(phdlr_info);
}

NAV_API_STATUS Prepare_send_Browse(BROWSE_PARAMS * dst_params,
                                  NAV_BROWSEMGR_BROWSE_PARAM * src_params,
                                  NAV_ACTION_REQ_PARAMS *req_params,
                                  NAV_BROWSE_ACTION_HANDLER *phdlr_info,
                                  NAV_UBYTE cookie)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;

    if(NAV_STATUS_OK == NAV_BROWSEMGR_AllocMemoryForDstParams(dst_params, src_params))
    {

        (void)NAV_BROWSEMGR_SetActionRequestParams(dst_params, req_params);

        if(NAV_STATUS_OK ==NAV_BROWSEMGR_FrameXMLRequest(phdlr_info, dst_params))
        {

            phdlr_info->action_status = NAV_WRAPPER_InvokeAction(phdlr_info->pdevice_info->upnp_wrap_client_handle,
                                     phdlr_info->pdevice_info->cds_service_handle,
                                     cookie,
                                     (const char *)phdlr_info->action_name,
                                     phdlr_info->xml_action_request,
                                     (SSM_UPNP_Client_Action_cb)NAV_SetObject_Browse_UpnpCallBack);

            if(NAV_EC_SUCCESS == phdlr_info->action_status)
                nav_status = NAV_STATUS_OK;
        }
    }

    return nav_status;
}

NAV_API_STATUS GetRequired_Parameters(NAV_PARTIAL_DEVICE_INFO ** p_partial_dev_info,
                                                         NAV_SET_PARAM_PAYLOAD   *set_param_payload,
                                                         NAV_SETOBJECT_PARAM **simult_setobj_slot)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BOOL loop_cond = NAV_FALSE;

    do
    {
        (*p_partial_dev_info) = NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
        if(NULL == (*p_partial_dev_info))
        {
            break;
        }
        if(NAV_STATUS_OK != GetDeviceInfo((*p_partial_dev_info), set_param_payload->set_param_info.udn))
        {
            NAV_PORT_free((*p_partial_dev_info));
            break;
        }
        (*simult_setobj_slot) = GetFreeSlot_Simult_SetObject_Array(set_param_payload, *p_partial_dev_info);
        if(NULL== (*simult_setobj_slot))
        {
            NAV_PORT_free((*p_partial_dev_info));
            break;
        }
        status = NAV_STATUS_OK;
    }while(loop_cond);

    return status;
}

/*******************************************************************************
*
*  Function Name : NAV_SetObject_LastViewedPosition
*
*******************************************************************************/
/*!
*  \brief    :This function sets parameter(s) either locally or at server side.
*
*   *
*  \param[in] session_handle           - Handle to the session.
*  \param[in] param_bag                - Parameter bag containing parameters that need to be set.
*  \param[in]SetParmeter_Callback   - callback which will be called after SetParameter
*  \param[in] user_ctx                   - Client User Context which is returned as-is
*                                                  in the call-back function NAV_SetParameterCallBackFn
*
*  \return  Returns the status of the request as NAV_API_STATUS.
*                  Possible values are
*             1. NAV_STATUS_OK              - If succesful
*             2. NAV_STATUS_NOT_OK       - in case of failure
*
*******************************************************************************/
NAV_API_STATUS NAV_SetObject_Handler(NAV_INT_PAYLOAD_TYPE type,void *pParam, void *ret_handle)
{
    NAV_API_STATUS                     status = NAV_STATUS_NOT_OK;
    NAV_SET_PARAM_PAYLOAD   *set_param_payload = NULL;
    NAV_PARTIAL_DEVICE_INFO *p_partial_dev_info = NULL;
    BROWSE_PARAMS  dst_params ;
    NAV_BROWSEMGR_BROWSE_PARAM src_params = {0,};
    NAV_ACTION_REQ_PARAMS req_params = {0,};
    NAV_BROWSE_ACTION_HANDLER phdlr_info = {0,};
    NAV_SETOBJECT_PARAM *simult_setobj_slot = NULL;
    NAV_BROWSE_REQUEST              browse_request = {0,};
    NAV_PARAM_FILTER_TYPE           filter_type = NAV_FILTER_ALL;
    NAV_PARAM_FILTER_TYPE           req_filter_type = NAV_FILTER_ALL;

    NAV_LOG_DECLARE_FUNCTION("NAV_SetObject_Handler");
    NAV_LOG_ENTRY();

    type=type;
    ret_handle=ret_handle;

    set_param_payload = (NAV_SET_PARAM_PAYLOAD *)pParam;
    src_params.browse_request = &browse_request;
    src_params.browse_request->property_filters.filter_type= &filter_type;
    req_params.filter_object.filter_type = &req_filter_type;

    if (NAV_STATUS_OK == GetRequired_Parameters(&p_partial_dev_info, set_param_payload, &simult_setobj_slot))
    {
        FillSourceParams_For_Browse(&src_params, set_param_payload);

        FillAction_Req_Params(&req_params, set_param_payload);

        FillHandlerInfo_for_Browse(&phdlr_info, p_partial_dev_info);

        status = Prepare_send_Browse(&dst_params, &src_params, &req_params, &phdlr_info, simult_setobj_slot->index);

        NAV_PORT_free(p_partial_dev_info);

        NAV_BROWSEMGR_DestroyMemoryOfDstParams(&dst_params);
    }
    if(NAV_STATUS_OK != status)
    {
        NAV_SetObject_DestroySlot(simult_setobj_slot); /*CQ1502247*/
        NAV_PORT_free(set_param_payload);
        UpdateCaller(set_param_payload, status);
    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"NAV_SetParameter_LastViewedPosition... status = %d",status));

    return (status);
}

    /*******************************************************************************
    *
    *  Function Name : NAV_BROWSEMGR_PostPlaylistpayload
    *
    *******************************************************************************/
    /*!
    *  \brief    :This function posts playlist params and post to Nav Task
    *
    *
    *  \param[in]: payload          - payload to be sent
    *
    *  \return  Returns the status of the request as NAV_API_STATUS.
    *                  Possible values are
    *             1. NAV_STATUS_OK - If succesful with the Un-Initialisation
    *             2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
    *                               Navigator are not destroyed *
    *             3. NAV_STATUS_OK - If Success
    *
    *******************************************************************************/
    NAV_API_STATUS NAV_BROWSEMGR_PostPlaylistpayload(NAV_IN NAV_BROWSE_GETSESSIONPROPERTIES_PL *payload)
    {
        OS_STATUS os_status;
        NAV_API_STATUS    status = NAV_STATUS_NOT_OK;
        NAV_INT_PAYLOAD   worker_thrd_paylaod;
        NAV_PLYALIST_PARAMETERS   *playlist_total_and_index = NULL;
        NAV_SESSION_PROPERTY   *property = NULL;

        NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_PostPlaylistpayload");
        NAV_LOG_ENTRY();

        memset(&worker_thrd_paylaod, 0, sizeof(NAV_INT_PAYLOAD));

        /*Async post to Navigator task for getting playlist use case params */
        worker_thrd_paylaod.type = NAV_INT_PAYLOAD_TYPE_GET_SESSION_PROPERTIES;
        worker_thrd_paylaod.pHandler_param =  (void *)payload;
        worker_thrd_paylaod.handler        =  NAV_BROWSEMGR_GenericPlaylisthandler;

        os_status = OSQEasyPost( &worker_thrd_paylaod,
                            sizeof(NAV_INT_PAYLOAD),
                            NAV_EV_QUEUE,
                            OSGetTaskID(),
                            NAV_TASK_ID,
                            (NAV_ULONG)NAV_EV_NEW_WORK);
        if (OS_NO_ERR != os_status)
        {
             property = payload->properties;
             playlist_total_and_index = property->data.aggr_data.data;
             NAV_PORT_free(playlist_total_and_index->parent_object_id.string);
             NAV_PORT_free(playlist_total_and_index->name_of_file.string);
             NAV_PORT_free(playlist_total_and_index);
             NAV_PORT_free(property);
             NAV_PORT_free(payload);
             NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"OSQEasyPost failed with status X%X",status));
        }
        else
        {
          status = NAV_STATUS_ASYNC;
        }

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"return status = 0X%X",status));
        NAV_LOG_EXIT();
        return (status);
    }

void PrepareWorkerThread_Payload(NAV_INT_PAYLOAD   *worker_thrd_paylaod, NAV_INT_PAYLOAD_TYPE payload_type,
                                                                      void* payload, NAV_INT_EventHandler event_handler)
{
    worker_thrd_paylaod->type                    =   payload_type;
    worker_thrd_paylaod->pHandler_param =  (void *)payload;
    worker_thrd_paylaod->handler               =  event_handler;
}

void PrepareSetObject_Payload(NAV_SET_PARAM_PAYLOAD   *set_param_payload,
                                                  NAV_SET_PARAMETER *set_param_info,
                                                  NAV_OPERATION_HANDLE       session_handle,
                                                  NAV_SetObjectValueCallbackFn  Setobjectvalue_Callback,
                                                  NAV_USER_COOKIE            user_ctx)
{
    set_param_payload->session_handle                = session_handle;
    set_param_payload->Setobjectvalue_Callback  = Setobjectvalue_Callback;
    set_param_payload->user_ctx                           = user_ctx;

    memcpy(&(set_param_payload->set_param_info), set_param_info, sizeof(NAV_SET_PARAMETER));
}


NAV_API_STATUS PostToNavigator_Task(NAV_INT_PAYLOAD   *worker_thrd_paylaod, NAV_BOOL free_flag)
{
    NAV_API_STATUS status = NAV_STATUS_POST_FAILED;
    OS_STATUS                        os_status = OS_FAILURE;

    NAV_LOG_DECLARE_FUNCTION("NAV_SetObjValue");
    NAV_LOG_ENTRY();

    os_status = OSQEasyPost( worker_thrd_paylaod,
                                    sizeof(NAV_INT_PAYLOAD),
                                    NAV_EV_QUEUE,
                                    OSGetTaskID(),
                                    NAV_TASK_ID,
                                    NAV_EV_NEW_WORK);
    if (OS_NO_ERR != os_status)
    {
           if(free_flag)
               NAV_PORT_free(worker_thrd_paylaod->pHandler_param);
           NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                             "OSQEasyPost failed with os_status X%X",os_status));
    }
    else
    {
        status = NAV_STATUS_ASYNC;
    }

    NAV_LOG_EXIT();
    return status;
}

/*******************************************************************************
*
*  Function Name : NAV_SetObjValue
*
*******************************************************************************/
/*!
*  \brief    :This function sets parameter(s) either locally or at server side.
*
*   *
*  \param[in] session_handle           - Handle to the session.
*  \param[in] param_bag                - Parameter bag containing parameters that need to be set.
*  \param[in]SetParmeter_Callback   - callback which will be called after SetParameter
*  \param[in] user_ctx                   - Client User Context which is returned as-is
*                                                  in the call-back function NAV_SetParameterCallBackFn
*
*  \return  Returns the status of the request as NAV_API_STATUS.
*                  Possible values are
*             1. NAV_STATUS_OK              - If succesful
*             2. NAV_STATUS_NOT_OK       - in case of failure
*
*******************************************************************************/
NAV_API_STATUS NAV_SetObjValue(NAV_OPERATION_HANDLE       session_handle,
                                NAV_SET_PARAMETER *set_param_info,
                                NAV_SetObjectValueCallbackFn  Setobjectvalue_Callback,
                                NAV_USER_COOKIE            user_ctx)
{
    NAV_API_STATUS                   status = NAV_STATUS_NOT_OK;
    NAV_INT_PAYLOAD                  worker_thrd_paylaod;
    NAV_SET_PARAM_PAYLOAD   *set_param_payload = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_SetObjValue");
    NAV_LOG_ENTRY();

    memset(&worker_thrd_paylaod, 0, sizeof(NAV_INT_PAYLOAD));

    set_param_payload = (NAV_SET_PARAM_PAYLOAD *)NAV_PORT_malloc(sizeof(NAV_SET_PARAM_PAYLOAD));

    if ( NULL != set_param_payload )
    {
        PrepareSetObject_Payload(set_param_payload,set_param_info, session_handle, Setobjectvalue_Callback, user_ctx);

        PrepareWorkerThread_Payload(&worker_thrd_paylaod, NAV_INT_PAYLOAD_TYPE_SET_PARAMETER,
                                                              (void *)set_param_payload, NAV_SetObject_Handler);

        status = PostToNavigator_Task(&worker_thrd_paylaod, NAV_TRUE);
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"return status = 0X%X",status));
    NAV_LOG_EXIT();

     return (status);
}



/*******************************************************************************
*
*  Function Name : NAV_SetParameter_LastViewedPosition
*
*******************************************************************************/
/*!
*  \brief    :This function sets last viewed position at server
*               so that user can play from that position subsequently.
*
*   *
*  \param[in] type                        - payload type .
*  \param[in] pParam                    - parameters.
*  \param[in]ret_handle                 - callback which will be called after SetParameter
*
*  \return  Returns the status of the request as NAV_API_STATUS.
*                  Possible values are
*             1. NAV_STATUS_OK              - If succesful
*             2. NAV_STATUS_NOT_OK       - in case of failure
*
*******************************************************************************/
NAV_API_STATUS NAV_SetParameter_LastViewedPosition(NAV_INT_PAYLOAD_TYPE type,void *pParam, void *ret_handle)

{
     NAV_LONG                           upnp_status = NAV_EC_SUCCESS;   /* Should be of type "int" only and initialize to SUCCESS */
     NAV_USHORT                         param_index = 0;
     NAV_API_STATUS                     status = NAV_STATUS_OK;
     SYSTEMUTIL_XML_Document_t          upnp_action_request = NULL;
     SET_PARAMETER_PARAMS               set_parameter_params;
     NAV_BYTE                           action_name[NAV_ACTION_NAME_STR_LEN] = {0,};
     NAV_PARAM_LAST_VIEWED_POSITION     *lvp_payload = NULL;
     NAV_BOOL                           loop_cond = NAV_FALSE;

     SYSTEMUTIL_XML_Element_t new_element = NULL;

     NAV_LOG_DECLARE_FUNCTION("NAV_SetParameter_LastViewedPosition");
     NAV_LOG_ENTRY();

     type=type;
     ret_handle=ret_handle;

     memset(&set_parameter_params,0x0,sizeof(SET_PARAMETER_PARAMS));

     lvp_payload = (NAV_PARAM_LAST_VIEWED_POSITION *)pParam;


     do
     {
         NAV_STRCPY(action_name,NAV_UPNP_ACTION_SET_LVP);

         /* Copy the SecondsFromStart value */
         NAV_STRCPY(set_parameter_params.param_name[0], "SecondsFromStart" );
         sprintf( (char *) set_parameter_params.param_value[0], "%lu", (lvp_payload->lvp) );


         /* Copy the Object Id sent */
         NAV_STRCPY(set_parameter_params.param_name[1], "ObjectID" );
         NAV_STRCPY(set_parameter_params.param_value[1],lvp_payload->object_id);


        /* CQ1256712: Create LVP action request and send request using SSM_UPNP interfaces */
        /* Create ACTION Request XML document */
        status = NAV_XML_CreateDocument(&upnp_action_request);
        if(NAV_STATUS_OK != status)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Failed to create XML Doc for LVP "));
            break; /* Break DO-WHILE loop */
        }

        /* Append New Child element corresponding to its NameSpace */
        status = NAV_XML_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t) upnp_action_request,
                                                 (const NAV_UBYTE *)action_name,
                                                 (const NAV_UBYTE *)NAV_XML_ATTR_NS_NAME_STR,
                                                 (const NAV_UBYTE *)NAV_XML_ATTR_NS_MDS_VALUE_STR,
                                                 (SYSTEMUTIL_XML_Element_t *) &new_element);
        if(NAV_STATUS_OK != status)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Failed to append UPNP Action name in LVP "));
            break; /* Break DO-WHILE loop */
        }

        /* Append all the sub element parameters of the action request */
        /* Create / Build a UPNP Action request */
        param_index = 0;
        while( (param_index < SET_PARAMETER_PARAM_COUNT) && (NAV_STATUS_OK == status) )
        {
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "LVP Params[%d].param_name = %s -- LVP Params[%d].param_value = %s\n",
                        param_index, set_parameter_params.param_name[param_index],
                        param_index, set_parameter_params.param_value[param_index] ));
            status |= NAV_XML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t) new_element,
                                                            (NAV_UBYTE *) set_parameter_params.param_name[param_index],
                                                            (NAV_UBYTE *) set_parameter_params.param_value[param_index],
                                                             NULL);
            param_index++;
        }
        if(NAV_STATUS_OK != status)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Failed to build UPNP LVP request"));
            break; /* Break DO-WHILE loop */
        }

        /* RAGHAV, needs changes for multiple clients */
        /* Send UPNP Browse request */
        upnp_status = NAV_WRAPPER_InvokeAction(lvp_payload->client_handle,
                                               lvp_payload->x_md_service_handle,
                                               lvp_payload->client_handle,
                                               (const char *)action_name,
                                               upnp_action_request,
                                               (SSM_UPNP_Client_Action_cb)NAV_SOAP_SetParamUpnpCallBack);
         if( NAV_EC_SUCCESS != upnp_status )
         {/* Failed to post UPNP Action request */
              NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                         "Failed to build UPNP LVP request [ErrorCode:%d]",
                         upnp_status));
             status = NAV_STATUS_NOT_OK;
         }
         else
         {/* Successfully sent UPNP Action Request */

             NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                         "Successfully sent UPNP SetLVP action request..."));
             status = NAV_STATUS_OK;

         }
     }while(loop_cond);

     if(NULL != lvp_payload )
     {
        NAV_PORT_free(lvp_payload);
     }

     NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                              "NAV_SetParameter_LastViewedPosition... status = %d",status));

    return (status);

}

/*******************************************************************************
 *
  *  Function Name : NAV_BROWSEMGR_Getplaylistparams
 *
 *******************************************************************************/
/*!
  *  \brief    :This function prepares playlist params and post to Nav Task
  *
  *
  *  \param[in]: sess_hdl          - Session handle for browse session
  *  \param[in]: properties - input navigator session property
  *  \param[in]: GetProperties_Callback - getsession properties callback
  *  \param[in]: user_ctx    - used for request/response mapping
  *
  *          \return  Returns the status of the request as NAV_API_STATUS.
  *                  Possible values are
  *             1. NAV_STATUS_OK - If succesful with the Un-Initialisation
  *             2. NAV_STATUS_NOT_OK - If Un-Initialisation failed because all applications for
  *                               Navigator are not destroyed *
  *             3. NAV_STATUS_OK - If Success
 *
 *******************************************************************************/
  NAV_API_STATUS NAV_BROWSEMGR_Getplaylistparams(NAV_IN      NAV_OPERATION_HANDLE sess_hdl,
                                                 NAV_IN_OUT  NAV_SESSION_PROPERTY *properties,
                                                 NAV_IN      NAV_GetSessionPropertiesCallBackFn GetProperties_Callback,
                                                 NAV_IN      NAV_USER_COOKIE user_ctx)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_GETSESSIONPROPERTIES_PL *payload = NULL;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_Getplaylistparams");
    NAV_LOG_ENTRY();

    do
    {
        status = NAV_BROWSEMGR_Prepareplaylistpld(sess_hdl, properties, GetProperties_Callback,
                                                  user_ctx, &payload);
        if(NAV_STATUS_NOT_OK == status)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                                  "Preparation of playlist payload is failed"));
            break;
        }

        status = NAV_BROWSEMGR_PostPlaylistpayload(payload);

    }while ( loop_cond );

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                          "return status = 0X%X",status));
    NAV_LOG_EXIT();

    return (status);
}

/*******************************************************************************
 *
*  Function Name : NAV_BROWSEMGR_PlaylistSendRequest
 *
 *******************************************************************************/
/*!
*  \brief    :This function prepares playlist params and send request to UPnP
*
*  \param[in]: playlist_params    - Type of Payload*
*  \param[in]: icount - Handler Parameters*
*  \param[in]: nav_index - synchronous return values
*  \param[in]: upnp_client_handle
*  \param[in]: playlist_resp
*
*  \return   : NAV_API_STATUS
*                 NAV_STATUS_OK - Successfully sent playlist requests
*                 NAV_STATUS_NOT_OK - Failed to send playlist requests
 *
 *******************************************************************************/
#if 0
NAV_API_STATUS NAV_BROWSEMGR_PlaylistSendRequest(NAV_PLYALIST_PARAMETERS *playlist_params,
                                                 NAV_BROWSEMGR_PLAYLIST_PARAM *simult_pl_index,
                                                 PARAMBAG_PARAMETER_BAG parameter_bag,
                                                 NAV_ULONG  upnp_client_handle)
{
    NAV_USHORT param_index = 0;
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_REQUEST browse_req = {0};
    NAV_USHORT filter_slot = 0;
    NAV_BROWSEMGR_BROWSE_PARAM browse_param = {0};
    BROWSE_PARAMS browse_params = {0};
    NAV_PARTIAL_DEVICE_INFO *partial_device_info = NULL;
    SYSTEMUTIL_XML_Document_t upnp_action_request = NULL;
    SYSTEMUTIL_XML_Element_t new_element;
    NAV_INT32 upnp_code = NAV_EC_SUCCESS;

    NAV_UBYTE action_name[10];
    NAV_ULONG service_handle = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_PlaylistSendRequest");
    NAV_LOG_ENTRY();

    browse_req.starting_index = 0;
    browse_req.requested_count = 1;
    browse_req.param_bag = parameter_bag;
    browse_req.object_id = playlist_params->parent_object_id.string;
    browse_req.browse_flag = NAV_BROWSE_DIRETCHILDREN; /*TODO*/
    browse_req.browse_filter.number_of_filters = 1;
    browse_req.browse_filter.filter = &filter_slot;
    browse_req.property_filters.filter_type = NULL;
    browse_req.property_filters.no_of_values = 0;
    browse_req.property_filters.param_bag = parameter_bag;
    browse_req.application_mem.allocated_memory = NULL;
    browse_req.application_mem.allocate_size = 0;

    browse_param.browse_request = &browse_req;
    browse_param.browse_callback = NULL;
    browse_param.index = simult_pl_index->index;
    browse_param.in_use = simult_pl_index->in_use;
    browse_param.parameter_bag = parameter_bag;
    browse_param.session_handle = simult_pl_index->session_handle;
    browse_param.session_state = NAV_BRWSR_STATE_OPR_IN_PROGRESS;
    browse_param.user_ctx = NAV_INVALID_HANDLE;

    do
    {
        NAV_STRCPY(action_name, NAV_UPNP_ACTION_SEARCH_STRING);

        partial_device_info = (NAV_PARTIAL_DEVICE_INFO *)NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
        if(NULL == partial_device_info)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Memory allocation failed for Playlist"));
            break;
        }

        if(NAV_STATUS_OK != NAV_COMMON_GetAggParamFromParamBag(parameter_bag, NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO, partial_device_info))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Failed to fetch Partial Device Info from ParamBag"));
            break;
        }

        if( 0 == upnp_client_handle )
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                  "Navigator Browser Component is not registered with DLNA/UPNP [Session ID:0X%x]",
                  browse_param.session_handle));
            break;
        }
        upnp_client_handle = partial_device_info->upnp_wrap_client_handle;
        service_handle = partial_device_info->cds_service_handle;

        if(NAV_STATUS_OK != NAV_BROWSEMGR_CreateSearchRequest(&browse_param, &browse_params,
                                          playlist_params, simult_pl_index->int_request_number))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                  "Failed to frame arguments for Browse request[Session ID:0X%x]",
                  browse_param.session_handle));
            break;
        }

        /* Create ACTION Request XML document */
        status = NAV_XML_CreateDocument(&upnp_action_request);
        if(NAV_STATUS_OK != status)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Failed to create XML Doc for UPNP Browse Action Request "));
            break; /* Break DO-WHILE loop */
        }

        status = NAV_XML_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t) upnp_action_request,
                                                 action_name,
                                                 (const NAV_UBYTE *)NAV_XML_ATTR_NS_NAME_STR,
                                                 (const NAV_UBYTE *)NAV_XML_ATTR_NS_CDS_VALUE_STR,
                                                 (SYSTEMUTIL_XML_Element_t *) &new_element);
        if(NAV_STATUS_OK != status)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Failed to append UPNP Action name in Browse Action Request "));
            break;
        }

        while((param_index < BROWSE_PARAM_COUNT) && (NAV_STATUS_OK == status))
        {
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "Playlist Params[%d].param_name = %s -- Playlist Params[%d].param_value = %s\n",
                        param_index, browse_params.param_name[param_index],
                        param_index, browse_params.param_value[param_index] ));
            status |= NAV_XML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t) new_element,
                                                           (const NAV_UBYTE *) browse_params.param_name[param_index],
                                                           (const NAV_UBYTE *) browse_params.param_value[param_index],
                                                            NULL);
            param_index++;
        }
        if(NAV_STATUS_OK != status)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Failed to build UPNP Browse request "));
            break;
        }

        /* Send UPNP Browse request */
        upnp_code = NAV_WRAPPER_InvokeAction(upnp_client_handle, service_handle,
                                             (NAV_ULONG)simult_pl_index->index,
                                             action_name, upnp_action_request,
                                             NAV_SOAP_Playlist_UpnpCallBack);
        if( NAV_EC_SUCCESS != upnp_code )
        {/* Failed to post UPNP Action request */
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Failed to Send UPNP Search Action request [Session ID:0X%x - ErrorCode:%d]",
                        browse_param.session_handle, upnp_code));
            status = NAV_STATUS_NOT_OK;
        }
        else
        {/* Successfully sent UPNP Action Request */
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "Successfully sent UPNP Search action request[SessionID:0X%x - SubSession ID:0x%x]...",
                        browse_param.session_handle, simult_pl_index->index));
            status = NAV_STATUS_OK;
        }

    }while(NAV_FALSE);

    if(NULL != partial_device_info)
    {
        NAV_PORT_free(partial_device_info);
        partial_device_info = NULL;

   }

    NAV_BROWSEMGR_DestroyMemoryOfDstParams(&browse_params);

    NAV_LOG_EXIT();
    return status;
}
#else
NAV_API_STATUS NAV_BROWSEMGR_PlaylistSendRequest(NAV_PLYALIST_PARAMETERS *playlist_params,
                                                 NAV_BROWSEMGR_PLAYLIST_PARAM *simult_pl_index,
                                                 PARAMBAG_PARAMETER_BAG parameter_bag,
                                                 NAV_ULONG  upnp_client_handle)
{
    NAV_USHORT param_index = 0;
    NAV_UBYTE  request_number = simult_pl_index->int_request_number;
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;  /* Do not alter initial status */
    PARAMBAG_API_STATUS parambag_status = PARAMBAG_STATUS_NOT_OK; /* Do not alter initial status */

    NAV_PARTIAL_DEVICE_INFO *partial_device_info = NULL;
    PARAMBAG_BAG_PARAMETER param_device_info;

    int upnp_wrapper_status = NAV_EC_SUCCESS;  /* Should be of type "int" only and initialize to SUCCESS */
    SYSTEMUTIL_XML_Document_t upnp_action_request = NULL;
    BROWSE_PARAMS   browse_params;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_USHORT filter;
    NAV_UBYTE object_identifier[256];
    NAV_BROWSE_REQUEST browse_req;

    NAV_BROWSEMGR_BROWSE_PARAM pbrowse_param;

    PARAMBAG_PARAMETER_BAG sess_param_bag = parameter_bag;

    NAV_UBYTE action_name[10];

    SYSTEMUTIL_XML_Element_t new_element;
    NAV_ULONG service_handle = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_PlaylistSendRequest");
    NAV_LOG_ENTRY();

    memset(&(param_device_info), '\0', sizeof(PARAMBAG_BAG_PARAMETER));

    do
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_LOW_REPORT,
                    "simult_pl_index.int_request_number is %d\n",simult_pl_index->int_request_number));

        NAV_LOG_WARNING((NAV_TRACE_INFO_LOW_REPORT,
                    "simult_pl_index->index is %d\n",simult_pl_index->index));

        /* Initialize the browser parameters for search request */

        pbrowse_param.browse_request = &browse_req;
        pbrowse_param.browse_request->object_id = (NAV_UBYTE *)object_identifier;
        pbrowse_param.browse_request->browse_filter.filter = &filter;

        pbrowse_param.browse_request->property_filters.no_of_values = 0;
        pbrowse_param.browse_request->property_filters.filter_type = NULL;

        pbrowse_param.browse_request->object_id = playlist_params->parent_object_id.string;
        pbrowse_param.browse_request->starting_index = 0;
        pbrowse_param.browse_request->requested_count = 1;
        pbrowse_param.browse_request->browse_filter.number_of_filters = 1;
        pbrowse_param.browse_request->browse_filter.filter[0] = (NAV_USHORT)playlist_params->type_of_data_to_search;
        pbrowse_param.session_handle = simult_pl_index->session_handle;
        pbrowse_param.parameter_bag = sess_param_bag;

        if(NAV_TRUE != NAV_IsNavigationAllowed())
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL, "Navigator Operations are not allowed..."));
            break; /* Break DO-WHILE loop */
        }

        /* Verify and access the Device Information of Server  */
        param_device_info.data_type = PARAMBAG_PARAM_DATATYPE_AGGREGATE;
        param_device_info.data.aggr_data.data = (NAV_PARTIAL_DEVICE_INFO *)NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
        if(NULL == param_device_info.data.aggr_data.data)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                        "Memory Allocation failure for Control URL - Browse operation"));
            break; /* Break DO-WHILE loop */
        }

        param_device_info.data.aggr_data.data_len = sizeof(NAV_PARTIAL_DEVICE_INFO);
        param_device_info.type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO;

        parambag_status = PARAMBAG_API_GetParameter(sess_param_bag, &param_device_info, 1);
        if ( (PARAMBAG_STATUS_OK != parambag_status) ||
                (PARAMBAG_PARAMETER_VALID != param_device_info.validity) )
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Failed to fetch Device Info for Server [Session ID:0X%x - Error Code:%d]",
                        pbrowse_param.session_handle, parambag_status));

            break; /* Break DO-WHILE loop */
        }

        partial_device_info = (NAV_PARTIAL_DEVICE_INFO *)param_device_info.data.aggr_data.data;

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "DLNA Server's Control URL [Session ID:0X%x - URL: %s - ClientHandle:0x%x]",
                    pbrowse_param.session_handle,
                    partial_device_info->control_url, partial_device_info->upnp_wrap_client_handle));

        /*CQ1256712: Fetch service handle information */
        upnp_client_handle = partial_device_info->upnp_wrap_client_handle;

        service_handle = partial_device_info->cds_service_handle;

        /*CQ1256712: Fetch service handle information */


        /* Frame arguments for a Search Request given by application */
        if(NAV_STATUS_OK != NAV_BROWSEMGR_CreateSearchRequest(&pbrowse_param,
                                                              &browse_params,
                                                              playlist_params,
                                                              request_number ))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                  "Failed to frame arguments for Browse request[Session ID:0X%x]",
                  pbrowse_param.session_handle));

            break; /* Break DO-WHILE loop */
        }

        NAV_STRCPY(action_name,NAV_UPNP_ACTION_SEARCH_STRING);

        /*CQ1256712*/
        /* Create ACTION Request XML document */
        status = NAV_XML_CreateDocument(&upnp_action_request);
        if(NAV_STATUS_OK != status)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Failed to create XML Doc for UPNP Browse Action Request "));
            break; /* Break DO-WHILE loop */
        }

        /* Append New Child element corresponding to its NameSpace */
        status = NAV_XML_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t) upnp_action_request,
                                                            (const NAV_UBYTE *)action_name,
                                                            (const NAV_UBYTE *)NAV_XML_ATTR_NS_NAME_STR,
                                                            (const NAV_UBYTE *)NAV_XML_ATTR_NS_CDS_VALUE_STR,
                                                            (SYSTEMUTIL_XML_Element_t *) &new_element);
        if(NAV_STATUS_OK != status)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Failed to append UPNP Action name in Browse Action Request "));
            break; /* Break DO-WHILE loop */
        }

        /* Append all the sub element parameters of the action request */
        /* Create / Build a UPNP Action request */
        param_index = 0;
        while( (param_index < BROWSE_PARAM_COUNT) && (NAV_STATUS_OK == status) )
        {
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "Browse Params[%d].param_name = %s -- Browse Params[%d].param_value = %s\n",
                        param_index, browse_params.param_name[param_index],
                        param_index, browse_params.param_value[param_index] ));
            status |= NAV_XML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t) new_element,
                                                            (NAV_UBYTE *) browse_params.param_name[param_index],
                                                            (NAV_UBYTE *) browse_params.param_value[param_index],
                                                             NULL);
            param_index++;
        }
        if(NAV_STATUS_OK != status)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Failed to build UPNP Browse request "));
            break; /* Break DO-WHILE loop */
        }
        /* Send UPNP Browse request */
        upnp_wrapper_status = NAV_WRAPPER_InvokeAction(upnp_client_handle,
                                                       service_handle,
                                                       ((NAV_ULONG)simult_pl_index->index),
                                                       (const char *)action_name,
                                                       upnp_action_request,
                                                       (SSM_UPNP_Client_Action_cb)NAV_SOAP_Playlist_UpnpCallBack);
        if( NAV_EC_SUCCESS != upnp_wrapper_status )
        {/* Failed to post UPNP Action request */
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Failed to Send UPNP Search Action request [Session ID:0X%x - ErrorCode:%d]",
                        pbrowse_param.session_handle, upnp_wrapper_status));
            status = NAV_STATUS_NOT_OK;
        }
        else
        {/* Successfully sent UPNP Action Request */
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "Successfully sent UPNP Search action request[SessionID:0X%x - SubSession ID:0x%x]...",
                        pbrowse_param.session_handle,
                        simult_pl_index->index));
            status = NAV_STATUS_OK;

        }
    }while (loop_cond);


    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                "DLNA Browse Handler: Final Return Status [Navigator Status:%d]", status));


    /* Handle Browse failure actions */
    if(NAV_STATUS_OK != status)
    {
        /* Update Browse initiate failure status to Application */
        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                    "Attempt to DLNA Browse Operation Failed - Status update to Application[%d]",
                    status));
    }

    if((param_device_info.data_type == PARAMBAG_PARAM_DATATYPE_AGGREGATE) && (NULL != param_device_info.data.aggr_data.data))
    {
        NAV_PORT_free(param_device_info.data.aggr_data.data);
    }

    NAV_BROWSEMGR_DestroyMemoryOfDstParams(&browse_params);

    /* Reference: "pbrowse_param->browse_request" memory will be freed in function
     * NAV_BROWSEMGR_RemoveSimlSubBrwsrSesssion() */

    NAV_LOG_EXIT();

    return status;
}
#endif
/*******************************************************************************
 *
*  Function Name : NAV_SOAP_Playlist_UpnpCallBack
 *
 *******************************************************************************/
/*!
*  \brief    :This is a callback function from UPnP for playlist use-case
*
*  \param[in]: event_type     - Type of event
*
*  \param[in]: event          - Payload for particular event
 *
*  \param[in]: cookie         - g_simultaneous_playlist array index
*
*  \return   :status          - status of the operation done
 *******************************************************************************/
NAV_INT32 NAV_SOAP_Playlist_UpnpCallBack( NAV_OPERATION_HANDLE client_handle,
                                          NAV_OPERATION_HANDLE service_handle,
                                          NAV_ULONG cookie,
                                          SYSTEM_STATUS ret_status,
                                          int32_t error_code,
                                          const char* error_text,
                                          SYSTEMUTIL_XML_Document_t action_result )
{
    NAV_API_STATUS  status = NAV_STATUS_NOT_OK; /* Do not alter the initial values */
    OS_STATUS os_status = OS_FAILURE;
    NAV_BROWSE_UPNP_CALLBACK_PARAM *payload = NULL;
    NAV_INT_PAYLOAD nav_task_payload;
    NAV_WRAPPER_ACTION_RESPONSE *upnp_event = NULL;
    NAV_BROWSEMGR_PLAYLIST_PARAM  *session = NULL ;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_SOAP_Playlist_UpnpCallBack");
    NAV_LOG_ENTRY();

    memset(&nav_task_payload, 0, sizeof(NAV_INT_PAYLOAD));
    error_text = error_text; /*To avoid PC Lint warnings*/
    do
    {
        /* Process UPnP Event  */
        status = NAV_BROWSEMGR_DecodePlaylistHdl(((NAV_UBYTE)cookie), (&session));

        if(NAV_STATUS_OK != status)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Failed to Decode session handle [Status:%d :: Handle: Ox%X]",
                        status, ((NAV_OPERATION_HANDLE)cookie) ));

            break; /* Break DO-WHILE loop */
        }

        /* Store received data from UPNP response */
        payload = NAV_PORT_malloc(sizeof(NAV_BROWSE_UPNP_CALLBACK_PARAM));
        if(NULL == payload)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                        "Memory Allocation Failure for Payload - UPNP Callback for Playlist callback"));

            /* Remove entry from global browse array */
            NAV_BROWSEMGR_RemoveSimlPlaylistSession(session->index);

            break; /* Break DO-WHILE loop */
        }

        upnp_event = (NAV_WRAPPER_ACTION_RESPONSE *) NAV_PORT_malloc(sizeof(NAV_WRAPPER_ACTION_RESPONSE));
        if(NULL == upnp_event)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                        "Memory Allocation Failure for Event - UPNP Callback for Browser session"));

            /* Remove entry from global browse array */
            NAV_BROWSEMGR_RemoveSimlPlaylistSession(session->index);
            break; /* Break DO-WHILE loop */
        }

        /* Store the UPNP Response */
        upnp_event->ActionResult = action_result;
        upnp_event->error_code = error_code;
        upnp_event->ret_status = ret_status;
        upnp_event->cookie = cookie;
        upnp_event->service_handle = service_handle;
        upnp_event->client_handle = client_handle;

        /* Update Message payload parameters */
        payload->cookie = (void *)cookie;
        payload->event  = (void *) upnp_event;
        payload->event_type = (NAV_UINT32)NAV_BROWSE_CONTROL_ACTION_COMPLETE;

        nav_task_payload.type = NAV_INT_PAYLOAD_PLAYLIST_SEARCH_CB_EVENT;
        nav_task_payload.pHandler_param = (void *) payload;
        nav_task_payload.handler = NAV_SOAP_Playlist_ProcessUpnpResponse ;

        /*post the handler to Navigator as this is in UPnP context and may be blocking the UPnP task*/
        os_status = OSQEasyPost( &nav_task_payload,
                                 sizeof(NAV_INT_PAYLOAD),
                                 NAV_EV_QUEUE,
                                 OSGetTaskID(),
                                 NAV_TASK_ID,
                                 NAV_EV_NEW_WORK);
        if(OS_NO_ERR != os_status)
        {/* Post failure */
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                        "OSQEasyPost() Failure - UPNP Playlist browse response [Err:%d]", os_status));
            /* Remove entry from global browse array */
            NAV_BROWSEMGR_RemoveSimlPlaylistSession(session->index);

            break; /* Break DO-WHILE loop */
        }

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Successfully posted UPNP Callback event to Navigator task"));

        status = NAV_STATUS_OK;
    }while ( loop_cond );

    if(NAV_STATUS_OK != status)
    { /* Free the local host memory allocated for response */

        if(NULL != upnp_event)
        {
            NAV_PORT_free(upnp_event);
        }

        if(NULL != action_result)
        {
            SYSTEMUTIL_XML_Document_free(action_result);
        }

        if(NULL != payload)
        {
            NAV_PORT_free(payload);
        }
    }

    NAV_LOG_EXIT();

    return (NAV_INT32)status ;
}


/*************************** Search UPNP Functions *****************************/

/******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_UpnpCallBack
 *
 ******************************************************************************/
/*!
 *  \brief    : This is the UPnP call back function for search response. This is
 *              called in the UPNP task context.
 *
 *  \param[in]: event_type       - type of payload
 *                  event               - actual response of the action
 *                  cookie              - index of global simultaneous search array
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.

 *                 NAV_STATUS_OK - Successfully handled Search response call back.
 *                                            Posted event to Navigator task successfully.
 *                 NAV_STATUS_NOT_OK - Failded to handle UPNP Search response call back.
 *                                                   No indication is updated to Navigator task.
 *
 ******************************************************************************/
void NAV_SEARCHMGR_UpnpCallBack( NAV_OPERATION_HANDLE client_handle,
                                 NAV_OPERATION_HANDLE service_handle,
                                 NAV_ULONG cookie,
                                 SYSTEM_STATUS ret_status,
                                 int32_t error_code,
                                 const char* error_text,
                                 SYSTEMUTIL_XML_Document_t action_result )
{
    NAV_API_STATUS  status = NAV_STATUS_NOT_OK; /* Do not alter the initial values */
    OS_STATUS os_status = OS_FAILURE;
    NAV_SEARCH_UPNP_CALLBACK_PARAM *payload = NULL;
    NAV_INT_PAYLOAD nav_task_payload;
    NAV_WRAPPER_ACTION_RESPONSE *upnp_event = NULL;
    NAV_SEARCHMGR_SEARCH_PARAM  *search_session = NULL ;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_UpnpCallBack");
    NAV_LOG_ENTRY();
    error_text = error_text; /*To avoid PC Lint warnings*/

    memset(&nav_task_payload, 0, sizeof(NAV_INT_PAYLOAD));

    do
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "cookie is %d", cookie));

        status = NAV_SEARCHMGR_DecodeSessionHdl(cookie, (&search_session));
        if(NAV_STATUS_OK != status)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Failed to Decode session handle [Status:%d :: Handle: Ox%X]",
                        status, ((NAV_OPERATION_HANDLE)cookie) ));

            break; /* Break DO-WHILE loop */
        }

        /* Store received data from UPNP response */
        payload = NAV_PORT_malloc(sizeof(NAV_SEARCH_UPNP_CALLBACK_PARAM));
        if(NULL == payload)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                        "Memory Allocation Failure for Payload - UPNP Callback for Searchr session"));

            /* Remove the cloned request allocated */
            NAV_SEARCHMGR_DestroyClonedRequest(search_session->search_request);

            /* Remove entry from global search array */
            NAV_SEARCHMGR_RemoveSimlSubSearchSesssion(search_session->index);

            break; /* Break DO-WHILE loop */
        }

        upnp_event = (NAV_WRAPPER_ACTION_RESPONSE *) NAV_PORT_malloc(sizeof(NAV_WRAPPER_ACTION_RESPONSE));
        if(NULL == upnp_event)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                        "Memory Allocation Failure for Event - UPNP Callback for Browser session"));

            /* Remove the cloned request allocated */
            NAV_SEARCHMGR_DestroyClonedRequest(search_session->search_request);

            /* Remove entry from global browse array */
            NAV_SEARCHMGR_RemoveSimlSubSearchSesssion(search_session->index);

            break; /* Break DO-WHILE loop */
        }

        /* Store the UPNP Response */
        upnp_event->ActionResult = action_result;
        upnp_event->error_code = error_code;
        upnp_event->ret_status = ret_status;
        upnp_event->cookie = cookie;
        upnp_event->service_handle = service_handle;
        upnp_event->client_handle = client_handle;

        /* Update Message payload parameters */
        payload->cookie     = (void *)cookie;
        payload->event      = (void *) upnp_event;
        payload->event_type = (NAV_UINT32)NAV_SEARCH_CONTROL_ACTION_COMPLETE;

        nav_task_payload.type = (NAV_INT_PAYLOAD_TYPE)NAV_SEARCH_CONTROL_ACTION_COMPLETE;
        nav_task_payload.pHandler_param = (void *) payload;
        nav_task_payload.handler = NAV_SEARCHMGR_ProcessUpnpResponse ;

        /*post the handler to Navigator as this is in UPnP context and may be blocking the UPnP task*/
        os_status = OSQEasyPost( &nav_task_payload,
                                 sizeof(NAV_INT_PAYLOAD),
                                 NAV_EV_QUEUE,
                                 OSGetTaskID(),
                                 NAV_TASK_ID,
                                 NAV_EV_NEW_WORK);
        if(OS_NO_ERR != os_status)
        {/* Post failure */
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                        "OSQEasyPost() Failure - UPNP search response [Err:%d]", os_status));

            /* Remove the cloned request allocated */
            NAV_SEARCHMGR_DestroyClonedRequest(search_session->search_request);

            /* Remove entry from global search array */
            NAV_SEARCHMGR_RemoveSimlSubSearchSesssion(search_session->index);

            break; /* Break DO-WHILE loop */
        }

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Successfully posted UPNP Callback event to Navigator task"));

        status = NAV_STATUS_OK;
    }while(loop_cond);

    if(NAV_STATUS_OK != status)
    { /* Free the local host memory allocated for response */

        if(NULL != action_result)
        {
            SYSTEMUTIL_XML_Document_free(action_result);
        }

        if(NULL != upnp_event)
        {
            NAV_PORT_free(upnp_event);
        }

        if(NULL != payload)
        {
            NAV_PORT_free(payload);
        }
    }

    NAV_LOG_EXIT();
}


/*******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_ProcessUpnpResponse
 *
 *******************************************************************************/
/*!
 *  \brief    : This is the Navigator Task's handler function to handle Search response
 *
 *  \param[in]: payload_type   - type of payload
 *              pHandler_param - actual response of the action
 *
 *  \return   : NAV_USHORT
 *               NAV_STATUS_NOT_OK - Failed to update Search response to Application
 *               NAV_STATUS_OK - Successfully updated Search resposne status to application.
 *******************************************************************************/
NAV_API_STATUS NAV_SEARCHMGR_ProcessUpnpResponse( NAV_INT_PAYLOAD_TYPE payload_type, void* pHandler_param, void *ret_handle)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_SEARCH_UPNP_CALLBACK_PARAM *input = ((NAV_SEARCH_UPNP_CALLBACK_PARAM *)pHandler_param);
    NAV_SEARCHMGR_SEARCH_PARAM  *upnp_cookie = NULL ;

    NAV_WRAPPER_ACTION_RESPONSE *upnp_event = (NAV_WRAPPER_ACTION_RESPONSE *) (input->event);
    NAV_INT32 error_code = upnp_event->error_code;

    NAV_SEARCH_RESPONSE search_response;   /* Updated Object data */
    NAV_BOOL loop_cond = NAV_FALSE;
    NAV_PARTIAL_DEVICE_INFO *partial_dev_info = NULL;

    NAV_ACTION_RESULT_FORMAT_DATA result_data;/*ULive01723356*/

    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_ProcessUpnpResponse");
    NAV_LOG_ENTRY();

    payload_type = payload_type;  /* To Avoid PC Lint warning*/
    ret_handle = (void *)ret_handle;    /* To Avoid PC Lint warning*/

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"UPNP Event Details: [Error Code:%d]",error_code));

    memset(&search_response, 0, sizeof(NAV_SEARCH_RESPONSE));
    memset(&result_data, 0, sizeof(NAV_ACTION_RESULT_FORMAT_DATA)); /*ULive01723356*/
    do
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "cookie is %d", ((NAV_OPERATION_HANDLE)(input->cookie))));

        status = NAV_SEARCHMGR_DecodeSessionHdl(((NAV_ULONG)(input->cookie)), (&upnp_cookie));
        if(NAV_STATUS_OK != status)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Failed to Decode session handle [Status:%d - Handle: Ox%X]",
                        status, ((NAV_OPERATION_HANDLE)(input->cookie)) ));

            break; /* Break DO-WHILE loop */
        }

        partial_dev_info =(NAV_PARTIAL_DEVICE_INFO *)NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
        if(NULL == partial_dev_info)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL, "Unable to allocate memory - Create SEARCH req"));
            status = NAV_STATUS_NOT_OK;
            error_code = NAV_EC_CANCELED;
        }
        else
        {
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"UPNP Cookie Details:[mapping-structure]"));
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "[Session ID:0X%x - UserCtx:%d - ParamBag ID:%d - InUse flag:%d - SearchCallback Ptr:%p - Memory:%p (size:%d B)]",
                    upnp_cookie->session_handle, upnp_cookie->user_ctx, upnp_cookie->parameter_bag,
                    upnp_cookie->in_use, upnp_cookie->search_callback,
                    upnp_cookie->search_request->application_mem.allocated_memory,
                    upnp_cookie->search_request->application_mem.allocate_size));
            if(NAV_STATUS_OK != NAV_COMMON_GetAggParamFromParamBag(
                                upnp_cookie->parameter_bag,
                                NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO,
                                partial_dev_info))
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING, "Failed to get param from param bag"));
                error_code = NAV_EC_CANCELED;
            }
            else
            {
                if(NAV_Verify_Manufacturer_Type(partial_dev_info->manufacturer_name))
                {
                     search_response.type = NAV_MEDIASHARE_RESPONSE;
                }
                else
                {
                    search_response.type = NAV_MRDVR_RESPONSE;
                }

                /*ULive01723356*/
                if(NAV_FALSE == NAV_IsActionResultFormatValid(upnp_cookie->result_type))
                {
                    result_data.result_type = NAV_GetActionResultFormatFromActionType(search_response.type);
                }
                else
                {
                    result_data.result_type = upnp_cookie->result_type;
                }

                if(NAV_EC_SUCCESS == error_code)
                {/*Allocate resources only when valid response is received*/
                    status = NAV_AllocResourceForActionResult(&result_data, upnp_event);
                    if(NAV_STATUS_OK != status)
                    {
                        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Failed to alloc resources for Action Result processing"));
                        error_code = NAV_EC_CANCELED;
                    }
                }
            }
        }

        /* Update session state, return value need not be handled */
        NAV_SEARCHMGR_SetSessionState( upnp_cookie->session_handle,NAV_SEARCH_STATE_RCVD_RSEP);
        if(NAV_EC_SUCCESS != error_code)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "Received UPNP Error response [Session ID:%ld - Error Code:%d]",
                        upnp_cookie->session_handle, error_code));

            if( (NULL == upnp_cookie) ||
                    (NULL == upnp_cookie->search_callback) ||
                    (NULL == upnp_cookie->search_request) )
            {
                NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "Failed to update UPNP failure response to application - Cookie params are NULL"));
                break; /* Break DO-WHILE loop */
            }

            /* Indicate Application about the failure response */
            search_response.containers_returned = 0;
            search_response.items_returned = 0;
            search_response.number_returned = 0;
            search_response.total_count = 0;
            search_response.p_dlna_object = (NAV_OBJECT *) (upnp_cookie->search_request->application_mem.allocated_memory);
            search_response.mrdvr_resp_handle = NAVT_INVALID_NUM;

            status = upnp_cookie->search_callback(upnp_cookie->session_handle,
                    (& search_response),
                    NAV_SEARCH_NOT_OK, NAV_API_TYPE_SEARCH,
                    error_code, upnp_cookie->user_ctx);

            if(NAV_STATUS_OK != status)
            {
                NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "Failed to update UPNP failure response to application - [ErrorCode:%d]",
                            status));
                /*Note: Do not Break DO-WHILE loop */
            }
            /* Update session state, return value need not be handled */
            NAV_SEARCHMGR_SetSessionState( upnp_cookie->session_handle,NAV_SEARCH_STATE_UPDATED_FAILURE_RESP);

            /* Remove the cloned request allocated */
            NAV_SEARCHMGR_DestroyClonedRequest(upnp_cookie->search_request);

            /* Remove entry from global search array */
            NAV_SEARCHMGR_RemoveSimlSubSearchSesssion(upnp_cookie->index);

            status = NAV_STATUS_NOT_OK; /* Error response for UPNP Action request */
            break; /* Break DO-WHILE loop */
        }

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Processing UPNP Action Response..."));

        NAV_SEARCHMGR_FillActionResultToFormat(&result_data, pHandler_param); /*ULive01723356*/

        status = NAV_STATUS_OK;

    }while ( loop_cond );

    /* CQ1256712: Free the memory of UPNP Action result/response */
    if(NULL != upnp_event)
    {
        if((NAV_ACTION_RESULT_FORMAT_OBJECT_HANDLE != result_data.result_type) || (NAV_STATUS_OK != status))
        {
            if(NULL != upnp_event->ActionResult)
            {
                SYSTEMUTIL_XML_Document_free(upnp_event->ActionResult);
            }
        }

        NAV_PORT_free(upnp_event);
    }

    if(NULL != pHandler_param)
    {
        NAV_PORT_free(pHandler_param);
    }

    if(NULL != partial_dev_info)
    {
        NAV_PORT_free(partial_dev_info);
    }


    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "UPNP Response handling Status : %d", status));

    NAV_LOG_EXIT();

    return status;
}

/*******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_MRDVR_ProcessSearchResult
 *
 *******************************************************************************/
/*!
 *  \brief    : This function processes the search result of MRDVR(Action respons in XML).
 *
 *  \param[in]: payload - which contains the search response
 *
 *  \return   : none
 *
 *******************************************************************************/
static void NAV_SEARCHMGR_MRDVR_ProcessSearchResult( void *payload, NAVT_ULONG resp_handle )
{

    NAV_SEARCH_NOTIFY_TYPE ntfType = NAV_SEARCH_NOT_OK;

    NAV_SEARCH_UPNP_CALLBACK_PARAM *input = ((NAV_SEARCH_UPNP_CALLBACK_PARAM *)payload);

    NAV_SEARCHMGR_SEARCH_PARAM *upnp_cookie = NULL;

    NAV_WRAPPER_ACTION_RESPONSE *upnp_event = (NAV_WRAPPER_ACTION_RESPONSE *) (input->event);

    SEARCH_RESP_RAW search_resp_raw;        /* Raw XML data */
    NAV_SEARCH_RESPONSE search_resp_objs;   /* Updated Object data */

    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_ProcessSearchResult");
    NAV_LOG_ENTRY();

    NAV_SEARCHMGR_DecodeSessionHdl(((NAV_ULONG)(input->cookie)), (&upnp_cookie));

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"UPNP Event Details: [Error Code:%d]",
                        upnp_event->error_code));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"UPNP Cookie Details:[mapping-structure]"));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                "[Session ID:0X%x - UserCtx:%d - ParamBag ID:%d - InUse flag:%d - SearchCallback Ptr:%p - Memory:%p (size:%d B)]",
                upnp_cookie->session_handle, upnp_cookie->user_ctx, upnp_cookie->parameter_bag,
                upnp_cookie->in_use, upnp_cookie->search_callback,
                upnp_cookie->search_request->application_mem.allocated_memory,
                upnp_cookie->search_request->application_mem.allocate_size));

    /* Update session state, return value need not be handled */
    NAV_SEARCHMGR_SetSessionState( upnp_cookie->session_handle,NAV_SEARCH_STATE_PARSING_RESP);

    /***************************************************************************/

    /* Parse the TOTAL ITEMS & CONTAINERS from the XML UPNP Action Response */
    search_resp_raw.search_action_response = upnp_event->ActionResult;

    NAV_SEARCHMGR_MRDVR_ParseSearchResult( (& search_resp_raw), (& search_resp_objs), upnp_cookie );

    /***************************************************************************/

    search_resp_objs.p_dlna_object = NULL;

    search_resp_objs.mrdvr_resp_handle = resp_handle;

    search_resp_objs.type = NAV_MRDVR_RESPONSE;

    if(search_resp_objs.number_returned > 0)
    {/* XML response contains objects */

        ntfType = NAV_SEARCH_OK;  /* Status update */

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "Number of Objects in UPNP Response (XML): %d", search_resp_objs.number_returned));
    }
    else
    { /* XML response has empty list */
        ntfType = NAV_SEARCH_EMPTY; /* Status update */

        search_resp_objs.number_returned = search_resp_raw.number_returned;
        search_resp_objs.p_dlna_object = (NAV_OBJECT *) (upnp_cookie->search_request->application_mem.allocated_memory);
        search_resp_objs.total_count = search_resp_raw.total_count;
        search_resp_objs.containers_returned = 0;
        search_resp_objs.items_returned = 0;
        search_resp_objs.update_id = search_resp_raw.update_id;

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "UPNP Action Response (XML) is empty..."));
    }

    /* Notify Application using registered callback */

    if( NULL != upnp_cookie->search_callback)
    {
        /* WARNING: Make sure that Appilcation does not use this context
           to process the contents of the XML document */
        if( (ntfType == NAV_SEARCH_OK) || (ntfType == NAV_SEARCH_EMPTY) )/* Considering Future references */
        {

            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "Navigator Search Operation is Successful... [Session ID:0X%x - UserCtx:%d]",
                        upnp_cookie->session_handle, upnp_cookie->user_ctx));

            upnp_cookie->search_callback(upnp_cookie->session_handle,
                                         (NAV_SEARCH_RESPONSE *) &search_resp_objs,
                                          ntfType, NAV_API_TYPE_SEARCH,
                                          NAV_UPNP_SUCCESS, upnp_cookie->user_ctx);

            /* Update session state, return value need not be handled */
            NAV_SEARCHMGR_SetSessionState( upnp_cookie->session_handle,NAV_SEARCH_STATE_UPDATED_SUCCESS_RESP);
        }
    }

    /* Remove the cloned request allocated */
    NAV_SEARCHMGR_DestroyClonedRequest(upnp_cookie->search_request);

    /* Free memory allocated for the Action Response */
    /* remove entry from global search array */
    NAV_SEARCHMGR_RemoveSimlSubSearchSesssion(upnp_cookie->index);

    NAV_LOG_EXIT();

    return;
}

/*******************************************************************************
 *
 *  Function Name : NAV_Get_Property
 *
 *******************************************************************************/
/*!
 *  \brief    : This function Gets the requested independent property of integer type
 *
 *  \param[in]: SEARCH_RESP_RAW * - Pointer to received action response - raw data
 *  \param[in]: NAV_SEARCH_RESPONSE * - Pointer to received action response - general
 *                                  response in objects form
 *              void * - Pointer to UPNP Cookie structure
 *
 *  \return   : none
 *
 *******************************************************************************/
 NAV_ULONG NAV_Get_Property(const NAV_UBYTE *string, SYSTEMUTIL_XML_Document_t action_response)
{
    NAV_UBYTE *p_tmp_buf = NULL;
    NAV_ULONG int_property = 0;

    p_tmp_buf = NAV_DlnaUtil_GetFirstDocumentItem((SYSTEMUTIL_XML_Document_t)action_response,
                                                  (const NAV_UBYTE *)string);
    if(NULL != p_tmp_buf)
    {/* Object Found */
        int_property = (NAV_ULONG)atoi((const char *) p_tmp_buf);
        free(p_tmp_buf);

    }/* Object NOT found */
    return int_property;
}

/*******************************************************************************
 *
 *  Function Name : NAV_Get_ContItemCount
 *
 *******************************************************************************/
/*!
 *  \brief    : This function Gets the container/item count
 *
 *  \param[in]: SEARCH_RESP_RAW * - Pointer to received action response - raw data
 *  \param[in]: NAV_SEARCH_RESPONSE * - Pointer to received action response - general
 *                                  response in objects form
 *              void * - Pointer to UPNP Cookie structure
 *
 *  \return   : none
 *
 *******************************************************************************/
 NAV_ULONG NAV_Get_ContItemCount(const BYTE *string, SYSTEMUTIL_XML_Document_t action_response)
{
    NAV_BYTE *p_tmp_buf = NULL;
    SYSTEMUTIL_XML_Document_t result_obj_domtree = NULL;
    SYSTEMUTIL_XML_NodeList_t list = NULL;
    NAV_ULONG list_length = 0;

    NAV_LOG_DECLARE_FUNCTION("NAV_Get_ContItemCount");
    NAV_LOG_ENTRY();

    /* DIDL-Lite result parsing */
    p_tmp_buf = (NAV_BYTE *)NAV_DlnaUtil_GetFirstDocumentItem((SYSTEMUTIL_XML_Document_t)action_response,
            (const NAV_UBYTE *)NAV_RESULT_STR);
    if(NULL != p_tmp_buf)
    {
        (void)SYSTEMUTIL_XML_ParseBuffer((const NAV_UBYTE *)p_tmp_buf,&result_obj_domtree, NAV_XML_GetContextHandle());
        free(p_tmp_buf);
    }
    else
    {
        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"DLNA Parsing: XML Object-> Result : (nil)\n"));
    }

    /* Fetch the CONTAINER list from the domtree */
    list = SYSTEMUTIL_XML_Document_getElementsByTagName( result_obj_domtree, (const NAV_UBYTE *)string); /* count */
    if( NULL != list )
    {
        /* Access the length of Container list */
        list_length =  (NAV_ULONG)SYSTEMUTIL_XML_NodeList_length( list ); /* count */

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "DLNA Parsing: CONTAINER List lenght is %d\n", list_length));

        /* Free the memory allocated by iXML parser for Container List */
        SYSTEMUTIL_XML_NodeList_free( list );
    }
    else
    {
        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "DLNA Parsing: %s List is empty", string));
    }

    /* Free the dynamic memory used by iXML parser & local operations */
    if( NULL != result_obj_domtree )
    {
        SYSTEMUTIL_XML_Document_free( result_obj_domtree );
    }

    NAV_LOG_EXIT();

    return list_length;
}

/*******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_MRDVR_ParseSearchResult
 *
 *******************************************************************************/
/*!
 *  \brief    : This function parses the search result
 *
 *  \param[in]: SEARCH_RESP_RAW * - Pointer to received action response - raw data
 *  \param[in]: NAV_SEARCH_RESPONSE * - Pointer to received action response - general
 *                                  response in objects form
 *              void * - Pointer to UPNP Cookie structure
 *
 *  \return   : none
 *
 *******************************************************************************/
static void NAV_SEARCHMGR_MRDVR_ParseSearchResult(SEARCH_RESP_RAW *p_search_resp_raw,
        NAV_SEARCH_RESPONSE *p_search_response,
        void *upnp_cookie)
{
    NAV_BOOL loop_cond = NAV_FALSE;
    NAV_ULONG total_matches = 0;
    NAV_ULONG num_returned = 0;
    NAV_ULONG update_id = 0;
    SYSTEMUTIL_XML_Document_t action_response = p_search_resp_raw->search_action_response;

    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_ParseSearchResult");
    NAV_LOG_ENTRY();
    upnp_cookie = upnp_cookie; /*To avoid PC Lint warnings*/
    do
    {
       total_matches = NAV_Get_Property((const NAV_UBYTE *)NAV_TOTAL_MATCHES_STR,(SYSTEMUTIL_XML_Document_t)action_response);

        /* Update in Response Structures */
        p_search_resp_raw->total_count = total_matches;
        p_search_response->total_count = total_matches;

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "DLNA Parsing: XML Object-> TotalMatches : %d",
                    total_matches));

        /* Parsing Object:"NumberReturned" in XML response */
        /* Reference: NumberReturned: Total Number of Objects in search response */

        num_returned = NAV_Get_Property((const NAV_UBYTE *)NAV_NUMBER_RETURNED_STR,(SYSTEMUTIL_XML_Document_t)action_response);

        /* Update in Response Structures */
        p_search_resp_raw->number_returned = num_returned;
        p_search_response->number_returned = num_returned;

        num_returned = NAV_Get_Property((const NAV_UBYTE *)NAV_UPDATE_ID_STR,(SYSTEMUTIL_XML_Document_t)action_response);
        /* Update in Response Structures */
        p_search_resp_raw->update_id = update_id;
        p_search_response->update_id = update_id;

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"DLNA Parsing: XML Object-> UpdateID : %d",update_id));

        /******************* Perform DLNA XML Objects parsing *********************/
        /* Initialise count values */
        p_search_response->containers_returned = 0;
        p_search_response->items_returned = 0;


        /******************* CONTAINER Parsing *********************/

        p_search_response->containers_returned = (NAV_USHORT)NAV_Get_ContItemCount((const BYTE *)"container",(SYSTEMUTIL_XML_Document_t)action_response);


        /******************* ITEM List Parsing *********************/

        p_search_response->items_returned = (NAV_USHORT)NAV_Get_ContItemCount((const BYTE *)"item",(SYSTEMUTIL_XML_Document_t)action_response);


        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "DLNA Parsing: ITEM objects of action response..."));
    } while (loop_cond);

    NAV_LOG_EXIT();
    return;
}

/*******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_ProcessSearchResult
 *
 *******************************************************************************/
/*!
 *  \brief    : This function processes the search result (Action respons in XML).
 *
 *  \param[in]: payload - which contains the search response
 *
 *  \return   : none
 *
 *******************************************************************************/
static void NAV_SEARCHMGR_ProcessSearchResult( void *payload )
{
    NAV_SEARCH_NOTIFY_TYPE ntfType = NAV_SEARCH_NOT_OK;

    NAV_SEARCH_UPNP_CALLBACK_PARAM *input = ((NAV_SEARCH_UPNP_CALLBACK_PARAM *)payload);

    NAV_SEARCHMGR_SEARCH_PARAM *upnp_cookie = NULL;

    NAV_WRAPPER_ACTION_RESPONSE *upnp_event = (NAV_WRAPPER_ACTION_RESPONSE *) (input->event);

    SEARCH_RESP_RAW search_resp_raw;        /* Raw XML data */
    NAV_SEARCH_RESPONSE search_resp_objs;   /* Updated Object data */


    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_ProcessSearchResult");
    NAV_LOG_ENTRY();

    NAV_SEARCHMGR_DecodeSessionHdl(((NAV_ULONG)(input->cookie)), (&upnp_cookie));

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"UPNP Event Details: [Error Code:%d]",
                        upnp_event->error_code));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"UPNP Cookie Details:[mapping-structure]"));
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                "[Session ID:0X%x - UserCtx:%d - ParamBag ID:%d - InUse flag:%d - SearchCallback Ptr:%p - Memory:%p (size:%d B)]",
                upnp_cookie->session_handle, upnp_cookie->user_ctx, upnp_cookie->parameter_bag,
                upnp_cookie->in_use, upnp_cookie->search_callback,
                upnp_cookie->search_request->application_mem.allocated_memory,
                upnp_cookie->search_request->application_mem.allocate_size));


    /* Update session state, return value need not be handled */
    NAV_SEARCHMGR_SetSessionState( upnp_cookie->session_handle,NAV_SEARCH_STATE_PARSING_RESP);

    /***************************************************************************/

    /* Parse the ITEMS & CONTAINERS from the XML UPNP Action Response */
    search_resp_raw.search_action_response = upnp_event->ActionResult;

    NAV_SEARCHMGR_ParseSearchResult( (& search_resp_raw), (& search_resp_objs), upnp_cookie );

    /***************************************************************************/

    search_resp_objs.mrdvr_resp_handle = NAVT_INVALID_NUM;

    search_resp_objs.type = NAV_MEDIASHARE_RESPONSE;

    if(search_resp_objs.number_returned > 0)
    {/* XML response contains objects */

        ntfType = NAV_SEARCH_OK;  /* Status update */

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "Number of Objects in UPNP Response (XML): %d", search_resp_objs.number_returned));

    }
    else
    { /* XML response has empty list */
        ntfType = NAV_SEARCH_EMPTY; /* Status update */

        search_resp_objs.number_returned = search_resp_raw.number_returned;
        search_resp_objs.p_dlna_object = (NAV_OBJECT *) (upnp_cookie->search_request->application_mem.allocated_memory);
        search_resp_objs.total_count = search_resp_raw.total_count;
        search_resp_objs.containers_returned = 0;
        search_resp_objs.items_returned = 0;
        search_resp_objs.update_id = search_resp_raw.update_id;

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "UPNP Action Response (XML) is empty..."));
    }

    /* Notify Application using registered callback */

    if( NULL != upnp_cookie->search_callback)
    {
        /* WARNING: Make sure that Appilcation does not use this context
           to process the contents of the XML document */
        if( (ntfType == NAV_SEARCH_OK) || (ntfType == NAV_SEARCH_EMPTY) )/* Considering Future references */
        {

            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "Navigator Search Operation is Successful... [Session ID:0X%x - UserCtx:%d]",
                        upnp_cookie->session_handle, upnp_cookie->user_ctx));

            upnp_cookie->search_callback(upnp_cookie->session_handle,
                                         (NAV_SEARCH_RESPONSE *) &search_resp_objs,
                                          ntfType, NAV_API_TYPE_SEARCH,
                                          NAV_UPNP_SUCCESS, upnp_cookie->user_ctx);

            /* Update session state, return value need not be handled */
            NAV_SEARCHMGR_SetSessionState( upnp_cookie->session_handle,NAV_SEARCH_STATE_UPDATED_SUCCESS_RESP);
        }
    }

    /* Remove the cloned request allocated */
    NAV_SEARCHMGR_DestroyClonedRequest(upnp_cookie->search_request);

    /* Free memory allocated for the Action Response */
    /* remove entry from global search array */
    NAV_SEARCHMGR_RemoveSimlSubSearchSesssion(upnp_cookie->index);

    NAV_LOG_EXIT();

    return;
}


/*******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_ParseSearchResult
 *
 *******************************************************************************/
/*!
 *  \brief    : This function parses the search result
 *
 *  \param[in]: SEARCH_RESP_RAW * - Pointer to received action response - raw data
 *  \param[in]: NAV_SEARCH_RESPONSE * - Pointer to received action response - general
 *                                  response in objects form
 *              void * - Pointer to UPNP Cookie structure
 *
 *  \return   : none
 *
 *******************************************************************************/
#if 0
static void NAV_SEARCHMGR_CopySearchResults(NAV_SOAP_PARSE_RESULT_PARAM *p_hdlr, SEARCH_RESP_RAW *p_raw_resp,
                                            NAV_SEARCH_RESPONSE *p_search_resp)
{
    p_raw_resp->number_returned         = p_hdlr->number_count;
    p_search_resp->number_returned      = p_hdlr->number_count;
    p_search_resp->containers_returned  = p_hdlr->containers_count;
    p_search_resp->items_returned       = p_hdlr->items_count;
    p_search_resp->total_count          = p_hdlr->total_matches;
    p_raw_resp->update_id               = p_hdlr->update_id;
    p_search_resp->update_id            = p_hdlr->update_id;

}

static void NAV_SEARCHMGR_InitResponseParam(SEARCH_RESP_RAW *p_raw_resp, NAV_SEARCH_RESPONSE *p_search_resp)
{
    p_raw_resp->number_returned         = 0;
    p_raw_resp->update_id               = 0;
    p_search_resp->update_id            = 0;
    p_search_resp->number_returned      = 0;
    p_search_resp->containers_returned  = 0;
    p_search_resp->items_returned       = 0;
    p_search_resp->total_count          = 0;
}

typedef NAV_API_STATUS (*ParseSearchResultHdlr)(NAV_SOAP_PARSE_RESULT_PARAM * p_hdlr);
static NAV_API_STATUS NAV_SOAP_GetUpdateID(NAV_SOAP_PARSE_RESULT_PARAM * p_hdlr);
static ParseSearchResultHdlr NAV_FP_ParseSearchResultHdlr[] =
                                                    {
                                                        NAV_SOAP_GetResultXMLDoc,
                                                        NAV_SOAP_GetTotalMatches,
                                                        NAV_SOAP_GetUpdateID,
                                                        NAV_BROWSEMGR_GetContainerInfo,
                                                        NAV_BROWSEMGR_GetItemInfo,
                                                        NULL
                                                    };

static NAV_API_STATUS NAV_SOAP_GetUpdateID(NAV_SOAP_PARSE_RESULT_PARAM * p_hdlr)
{
    NAV_BYTE *p_tmp_buf = NULL;

    p_hdlr->update_id = 0;
    p_tmp_buf = (NAV_BYTE *) NAV_DlnaUtil_GetFirstDocumentItem(p_hdlr->action_response, NAV_UPNP_UPDATE_ID_STR);
    if(NULL != p_tmp_buf)
    {
        p_hdlr->update_id = atoi((const char *) p_tmp_buf);
        free(p_tmp_buf);
    }
    return NAV_STATUS_OK;
}

static NAV_API_STATUS NAV_SEARCHMGR_InitParseResultParam(NAV_SOAP_PARSE_RESULT_PARAM ** p_hdlr,
                            SEARCH_RESP_RAW *p_raw_resp, NAV_SEARCH_RESPONSE *p_search_resp, void *p_cookie)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_SOAP_PARSE_RESULT_PARAM * p_search_hdlr = NULL;

    NAV_SEARCHMGR_InitResponseParam(p_raw_resp, p_search_resp);

    p_search_hdlr = NAV_PORT_malloc(sizeof(NAV_SOAP_PARSE_RESULT_PARAM));
    if(NULL != p_search_hdlr)
    {
        p_search_hdlr->p_cookie = (NAV_SEARCHMGR_SEARCH_PARAM *)p_cookie;
        p_search_hdlr->action_response = p_raw_resp->search_action_response;
        p_search_hdlr->action_type = NAV_SOAP_ACTION_SEARCH;
        p_search_hdlr->p_clnt_mem = (void*)p_search_resp;

        (*p_hdlr) = p_search_hdlr;
        nav_status = NAV_STATUS_OK;
    }
    return nav_status;
}

static void NAV_SEARCHMGR_ParseSearchResult(SEARCH_RESP_RAW *p_raw_resp, NAV_SEARCH_RESPONSE *p_search_resp, void *p_cookie)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_SOAP_PARSE_RESULT_PARAM * p_search_hdlr = NULL;
    NAV_UBYTE count = 0;

    nav_status = NAV_SEARCHMGR_InitParseResultParam(&p_search_hdlr, p_raw_resp, p_search_resp, p_cookie);

    while((NAV_FP_ParseSearchResultHdlr[count] != NULL) && (NAV_STATUS_OK == nav_status))
    {
        nav_status = NAV_FP_ParseSearchResultHdlr[count](p_search_hdlr);
        count++;
    }

    if(NAV_STATUS_OK == nav_status)
    {
        NAV_SEARCHMGR_CopySearchResults(p_search_hdlr, p_raw_resp, p_search_resp);
    }

    NAV_SOAP_DestroyParseResultHdlr(p_search_hdlr);
}
#else
static void NAV_SEARCHMGR_ParseSearchResult(SEARCH_RESP_RAW *p_search_resp_raw,
        NAV_SEARCH_RESPONSE *p_search_response,
        void *upnp_cookie)
{
    DLNA_RESULT result = DLNA_NOK;
    DLNA_RESULT dlna_status = DLNA_NOK;
    NAV_BOOL loop_cond = NAV_FALSE;
    NAV_ULONG list_length = 0,loop_index = 0;
    NAV_ULONG total_matches = 0;
    NAV_ULONG update_id = 0;
    NAV_BYTE *p_tmp_buf = NULL;
    static NAV_OBJECT object;
    NAV_OBJECT_TYPE object_type;
    OBJECT_HANDLER *p_obj_hndlr = NULL;
    SYSTEMUTIL_XML_Document_t action_response = p_search_resp_raw->search_action_response;
    SYSTEMUTIL_XML_Document_t result_obj_domtree = NULL;
    SYSTEMUTIL_XML_NodeList_t container_list = NULL;
    SYSTEMUTIL_XML_NodeList_t item_list = NULL;
    SYSTEMUTIL_XML_Node_t container_node = NULL;
    SYSTEMUTIL_XML_Node_t  item_node = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_SEARCHMGR_ParseSearchResult");
    NAV_LOG_ENTRY();

    do
    {
        /* Parsing Object:"TotalMatchs" in XML response */
        /* Reference: TotalMatchs: Total Number of Objects in search response */
        p_tmp_buf = (NAV_BYTE *) NAV_DlnaUtil_GetFirstDocumentItem( (SYSTEMUTIL_XML_Document_t)action_response,
                (const NAV_UBYTE *)NAV_TOTAL_MATCHES_STR);
        if(NULL != p_tmp_buf)
        {/* Object Found */
            total_matches = (NAV_ULONG)atoi((const char *) p_tmp_buf);
            free(p_tmp_buf);

        }/* Object NOT found */

        /* Update in Response Structures */
        p_search_resp_raw->total_count = total_matches;
        p_search_response->total_count = total_matches;

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "DLNA Parsing: XML Object-> TotalMatches : %d",
                    total_matches));

        /* Parsing Object:"UpdateID" in XML response */
        /* Reference: UpdateID: if UpdateID changes, then search response earlier given has changed now.*/
        p_tmp_buf = (NAV_BYTE *) NAV_DlnaUtil_GetFirstDocumentItem( (SYSTEMUTIL_XML_Document_t)action_response,
                                                        (const NAV_UBYTE *)NAV_UPDATE_ID_STR);
        if(NULL != p_tmp_buf)
        {/* Object Found */
            update_id = (NAV_ULONG)atoi((const char *) p_tmp_buf);
            free(p_tmp_buf);

        }/* Object NOT found */

        /* Update in Response Structures */
        p_search_resp_raw->update_id = update_id;
        p_search_response->update_id = update_id;

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"DLNA Parsing: XML Object-> UpdateID : %d",update_id));

        /* DIDL-Lite result parsing */
        p_tmp_buf = (NAV_BYTE *)NAV_DlnaUtil_GetFirstDocumentItem((SYSTEMUTIL_XML_Document_t)action_response,
                                                        (const NAV_UBYTE *)NAV_RESULT_STR);
        if(NULL != p_tmp_buf)
        {
            (void)SYSTEMUTIL_XML_ParseBuffer((const NAV_UBYTE *)p_tmp_buf, &result_obj_domtree,
                                                     NAV_XML_GetContextHandle());
            free(p_tmp_buf);
        }
        else
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "DLNA Parsing: XML Object-> Result : (nil)\n"));
        }

        /******************* Perform DLNA XML Objects parsing *********************/
        /* Initialise count values */
        p_search_resp_raw->number_returned = 0;
        p_search_response->number_returned = 0;
        p_search_response->containers_returned = 0;
        p_search_response->items_returned = 0;

        p_search_response->total_count = total_matches;

        /******************* CONTAINER Parsing *********************/

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "DLNA Parsing: CONTAINER objects of action response..."));

        /* Fetch the CONTAINER list from the domtree */
        container_list = SYSTEMUTIL_XML_Document_getElementsByTagName( result_obj_domtree, (const NAV_UBYTE *)NAV_CONTAINER_STR); /* count */
        if( NULL != container_list )
        {
            /* Access the length of Container list */
            list_length =  (NAV_ULONG)SYSTEMUTIL_XML_NodeList_length( container_list ); /* count */


            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "DLNA Parsing: CONTAINER List lenght is %d\n", list_length));


            for( loop_index = 0; loop_index < list_length; loop_index++ )
            {
                /* Fetch the CONTAINER element / node from the list */
                container_node = SYSTEMUTIL_XML_NodeList_item( container_list, loop_index ); /* reference */

                /* id */
                /* title */
                /* class */
                p_tmp_buf = (NAV_BYTE *)NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)container_node,
                                                                         (const NAV_UBYTE *)"upnp:class");
                if (NULL != p_tmp_buf)
                {

                    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                "DLNA Parsing: CONTAINER Class found: %s", p_tmp_buf));


                    if( DLNA_OK != DLNA_SOAP_GetObjectType((char *) p_tmp_buf, &object_type) )
                    {
                        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                                    "DLNA Parsing: Container Object Type is Unknown [%s]",
                                    p_tmp_buf));
                    }
                    else
                    {
                        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                    "DLNA Parsing: Container Object Class:%s - Object Type:%d",
                                    p_tmp_buf, object_type));

                        /* Access the internal values or parameters */
                        p_obj_hndlr = object_handler;
                        while( NULL != p_obj_hndlr->handler )
                        {
                            if( p_obj_hndlr->obj_type == object_type )
                            {

                                NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                            "DLNA Parsing: Accessing elements of Container Object: %s",
                                            p_tmp_buf));

                                /* Fill the memory with NUL character. Mandatory
                                                    * requirement from Engine/Application*/
                                memset((&object), '\0', sizeof(NAV_OBJECT));

                                object.type = object_type;
                                result = (*p_obj_hndlr->handler)( container_node, (&(object.generic_object)) );
                                break; /* Break WHILE loop */
                            }
                            else
                            {
                                p_obj_hndlr++;
                            }
                        }
                        if (DLNA_OK == result)
                        {
                            /* Copy the entries of parsed node to application memory area */
                            dlna_status = DLNA_SEARCHMGR_CopyObjectToClientMemory((&object),
                                    p_search_response,
                                    upnp_cookie);
                            if(DLNA_OK == dlna_status)
                            {
                                NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                            "Copied Container Object [%s] elements to Appilcation memory",
                                            p_tmp_buf));

                                /* Update Object count in the Action response */
                                p_search_resp_raw->number_returned++;
                                p_search_response->number_returned++;
                                p_search_response->containers_returned++;
                            }
                            else if(DLNA_OK_REACHED_MAX_APP_REQUEST == dlna_status)
                            {

                                NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                                            "Container: Reached Max application requested entry count"));

                                /* Free the memory allocated by iXML parser for Container Object/Node */
                                free(p_tmp_buf);

                                break; /* Break FOR loop */
                            }
                            else
                            {
                                NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                                            "Failed to Copy Container Object's [%s] elements to Appilcation memory [Error Code:%d]",
                                            p_tmp_buf, dlna_status));
                            }
                        }
                    }
                    /* Free the memory allocated by iXML parser for Container Object/Node */
                    free(p_tmp_buf);
                }
            }
            /* Free the memory allocated by iXML parser for Container List */
            SYSTEMUTIL_XML_NodeList_free( container_list );
        }
        else
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT, "DLNA Parsing: CONTAINER List is empty"));
        }

        /* Terminate processing if reached max application allocated memory */
        if(DLNA_OK_REACHED_MAX_APP_REQUEST == dlna_status)
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "DLNA Parsing: CONTAINER-ITEMS: Reached Max application requested entry count"));

            break; /* Break DO-WHILE loop */
        }


        /******************* ITEM List Parsing *********************/

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "DLNA Parsing: ITEM objects of action response..."));

        /* Fetch the ITEM list from the domtree */
        item_list = SYSTEMUTIL_XML_Document_getElementsByTagName( result_obj_domtree, (const NAV_UBYTE *)NAV_ITEM_STR); /* malloc(!) */
        if( NULL != item_list )
        {
            /* Access the length tof ITEM List */
            list_length =  SYSTEMUTIL_XML_NodeList_length( item_list ); /* count */

            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "DLNA Parsing: ITEM List length is %d", list_length));

            for( loop_index = 0; loop_index < list_length; loop_index++ )
            {
                item_node = SYSTEMUTIL_XML_NodeList_item( item_list, loop_index ); /* reference */

                p_tmp_buf = (NAV_BYTE *)NAV_DlnaUtil_GetFirstElementItem((SYSTEMUTIL_XML_Element_t)item_node,
                                                                         (const NAV_UBYTE *)"upnp:class");
                if( NULL != p_tmp_buf )
                {

                    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                "DLNA Parsing: ITEM Class found: %s", p_tmp_buf));

                    if( DLNA_OK != DLNA_SOAP_GetObjectType((char *) p_tmp_buf, &object_type) )
                    {
                        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                                    "DLNA Parsing: Item Object Type is Unknown [%s]",
                                    p_tmp_buf));
                    }
                    else
                    {

                        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                    "DLNA Parsing: Item Object Class:%s - Object Type:%d",
                                    p_tmp_buf, object_type));

                        /* Access the internal values or parameters */
                        p_obj_hndlr = object_handler;
                        while(p_obj_hndlr->handler != NULL)
                        {
                            if(p_obj_hndlr->obj_type == object_type)
                            {

                                NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                            "DLNA Parsing: Accessing elements of Item Object: %s",
                                            p_tmp_buf));

                                /* Fill the memory with NUL character. Mandatory
                                                     * requirement from Engine/Application*/
                                memset((&object), '\0', sizeof(NAV_OBJECT));

                                object.type = object_type;
                                result = (*p_obj_hndlr->handler)(item_node, (&(object.generic_object)));
                                break; /* Break WHILE loop */
                            }
                            else
                            {
                                p_obj_hndlr++;
                            }
                        }

                        if(DLNA_OK == result)
                        {
                            /* Copy the identified Item node parameters to Appilcation memory area */
                            dlna_status = DLNA_SEARCHMGR_CopyObjectToClientMemory((&object),
                                    p_search_response,
                                    upnp_cookie);
                            if(DLNA_OK == dlna_status)
                            {

                                NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                            "Copied Item Object [%s] elements to Appilcation memory",
                                            p_tmp_buf));

                                p_search_resp_raw->number_returned++;
                                p_search_response->number_returned++;
                                p_search_response->items_returned++;
                            }
                            else if(DLNA_OK_REACHED_MAX_APP_REQUEST == dlna_status)
                            {

                                NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                                            "DLNA Parsing: Items: Reached Max application requested entry count"));

                                /* Free the memory allocated by iXML parser for Container Object/Node */
                                free(p_tmp_buf);

                                break; /* Break FOR loop */
                            }
                            else
                            {
                                NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                                            "Failed to Copy Item Object's [%s] elements to Appilcation memory [Error Code:%d]",
                                            p_tmp_buf, dlna_status));
                            }
                        }
                    }
                    /* Free the memory allocated by iXML parser for Item Object/Node */
                    free(p_tmp_buf);
                }
            }
            /* Free the memory allocated by iXML parser for Container List */
            SYSTEMUTIL_XML_NodeList_free( item_list );
        }
        else
        {
            NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "DLNA Parsing: ITEM List is empty..."));
        }
    } while (loop_cond);

    /* Free the dynamic memory used by iXML parser & local operations */
    if( NULL != result_obj_domtree )
        SYSTEMUTIL_XML_Document_free( result_obj_domtree );


    NAV_LOG_EXIT();
    return;
}
#endif

static NAV_BYTE * NAV_DISCOVERYMGR_GetSearchTargetStr(NAV_DEVICE_MONITORED monitor_mode)
{
    NAV_BYTE * p_search_target = (NAV_BYTE *)NAV_DEFUALT_SEARCH_TARGET;

    if(NAV_DMS_MEDIASHARE == monitor_mode)
    {
        p_search_target = (NAV_BYTE *)NAV_DEFUALT_DVER1_SEARCH_TARGET;
    }
    else if(NAV_DMS_MRDVR == monitor_mode)
    {
        p_search_target = (NAV_BYTE *)NAV_DEFUALT_DVER2_SEARCH_TARGET;
    }
    else if(NAV_DMS_MEDIA_GATEWAY == monitor_mode)
    {
            p_search_target = (NAV_BYTE *)NAV_DEFUALT_MEDIAGATEWAY_SEARCH_TARGET;
    }
    else if(NAV_DMS_VIDEOSCAPE == monitor_mode)
    {
            p_search_target = (NAV_BYTE *)NAV_DEFAULT_VIDEOSCAPE_SEARCH_TARGET;
    }
    return p_search_target;
}

#ifdef ENABLE_SERIES_COLLAPSE_SUPPORT
/*CQ1477913 : RootContainerBrowse*/
/*******************************************************************************
 *
 *  Function Name : NAV_SEARCHMGR_MRDVR_ProcessSearchResult
 *
 *******************************************************************************/
/*!
 *  \brief    : This function processes the search result of MRDVR(Action respons in XML).
 *
 *  \param[in]: payload - which contains the search response
 *
 *  \return   : none
 *
 *******************************************************************************/
static void NAV_StreamObj_MRDVR_ProcessBrowseResult( NAV_BROWSEMGR_BROWSE_PARAM *upnp_cookie,
                                                    SYSTEMUTIL_XML_Document_t pActionResult,
                                                    NAV_OUT NAV_BROWSE_RESPONSE* pBrowseResponse)
{
    BROWSE_RESP_RAW browse_resp_raw = {0};        /* Raw XML data */

    NAV_LOG_DECLARE_FUNCTION("NAV_StreamObj_MRDVR_ProcessBrowseResult");
    NAV_LOG_ENTRY();

    /***************************************************************************/

    /* Parse the ITEMS & CONTAINERS from the XML UPNP Action Response */
    browse_resp_raw.browse_action_response = pActionResult;

    NAV_BROWSEMGR_MRDVR_ParseBrowseResult( (& browse_resp_raw), pBrowseResponse, upnp_cookie );

    /***************************************************************************/

    pBrowseResponse->type = NAV_MRDVR_RESPONSE;

    if(pBrowseResponse->number_returned > 0)
    {
        /* XML response contains objects */
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                    "Number of Objects in UPNP Response (XML): %d", pBrowseResponse->number_returned));
    }
    else
    {
        /* XML response has empty list */
        pBrowseResponse->number_returned = 0;
        pBrowseResponse->p_dlna_object = NULL;
        pBrowseResponse->total_count = browse_resp_raw.total_count;
        pBrowseResponse->containers_returned = 0;
        pBrowseResponse->items_returned = 0;

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "UPNP Action Response (XML) is empty..."));
    }

    NAV_LOG_EXIT();
}

/*******************************************************************************
 *
 *  Function Name : NAV_SOAP_ProcessStreamObjUpnpResponse
 *
 *******************************************************************************/
/*!
 *  \brief    : This is the Navigator Task's handler function to handle Browse response
 *
 *  \param[in]: payload_type   - type of payload
 *              pHandler_param - actual response of the action
 *
 *  \return   : NAV_USHORT
 *               NAV_STATUS_NOT_OK - Failed to update Browse response to Application
 *               NAV_STATUS_OK - Successfully updated Browse resposne status to application.
 *******************************************************************************/
static NAV_API_STATUS NAV_SOAP_ProcessStreamObjUpnpResponse( NAV_INT_PAYLOAD_TYPE payload_type, void* pHandler_param, void *ret_handle)
{
    NAV_BOOL loop_cond = NAV_FALSE;
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_BROWSE_UPNP_CALLBACK_PARAM *input = ((NAV_BROWSE_UPNP_CALLBACK_PARAM *)pHandler_param);
    NAV_BROWSEMGR_BROWSE_PARAM  *upnp_cookie = NULL ;
    NAV_WRAPPER_ACTION_RESPONSE *upnp_event = (NAV_WRAPPER_ACTION_RESPONSE *) (input->event);
    NAV_INT32 error_code = upnp_event->error_code;
    NAV_BROWSE_RESPONSE browse_response;   /* Updated Object data */
    NAVT_ULONG resp_handle = NAVT_INVALID_NUM;
    NAV_ULONG ntfType;

    NAV_LOG_DECLARE_FUNCTION("NAV_SOAP_ProcessStreamObjUpnpResponse");
    NAV_LOG_ENTRY();

    payload_type = payload_type;/*To avoid PC Lint warnings*/
    ret_handle = ret_handle; /*To avoid PC Lint warnings*/

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"UPNP Event Details: [Error Code:%d]",
                        upnp_event->error_code));

    memset(&browse_response, 0, sizeof(NAV_BROWSE_RESPONSE));

    do
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "cookie is %x", ((NAV_OPERATION_HANDLE)(input->cookie))));

        if(NAV_STATUS_OK != NAV_BROWSEMGR_DecodeSessionHdl((NAV_ULONG)input->cookie, (&upnp_cookie)))
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                        "Failed to Decode session handle [Status:%d - Handle: Ox%X]",
                        status, ((NAV_OPERATION_HANDLE)(input->cookie)) ));

            break; /* Break DO-WHILE loop */
        }
        else
        {
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "[Session ID:0X%x - Session Handkle[%x] - UserCtx:%d - ParamBag ID:%d - InUse flag:%d - BrowseCallback Ptr:%p]",
                        upnp_cookie->uniqueid_index,
                        upnp_cookie->session_handle, upnp_cookie->user_ctx, upnp_cookie->parameter_bag,
                        upnp_cookie->in_use, upnp_cookie->browse_callback));
        }

        NAV_BROWSEMGR_UpdActiveSessionState(upnp_cookie->session_handle, NAV_BRWSR_STATE_RCVD_RSEP);

        if(GET_DEVICE_TYPE_OF_BROWSE_IDENTIFIER((NAV_ULONG)input->cookie) == NAV_DMS_MEDIASHARE)
        {
            browse_response.type = NAV_MEDIASHARE_RESPONSE;

            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                        "STREAM OBJECT IMPLEMENTATION OF BROWSE FOR MEDIASHARE IS NOT REALISED, MEDIASHARE HAS TO MOVE TO NAVTOOLS IMPLEMENTSTION FIRST"));
            break;
        }
        else
        {
            browse_response.type = NAV_MRDVR_RESPONSE;
            if(NAVT_STATUS_OK != NAVTOOLS_API_GetFreeSlot(&resp_handle, upnp_event->ActionResult, NAV_XML_GetContextHandle()))
            {
                error_code = NAV_EC_CANCELED;

                browse_response.containers_returned = 0;
                browse_response.items_returned = 0;
                browse_response.number_returned = 0;
                browse_response.total_count = 0;
                browse_response.p_dlna_object = NULL;
                browse_response.mrdvr_resp_handle = NAVT_INVALID_NUM;

                ntfType = NAV_BROWSE_NOT_OK;
            }
            else
            {
                NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Processing UPNP Action Response..."));

                NAV_StreamObj_MRDVR_ProcessBrowseResult(upnp_cookie, upnp_event->ActionResult, &browse_response);

                browse_response.p_dlna_object = NULL;
                browse_response.mrdvr_resp_handle = resp_handle;

                if(browse_response.number_returned > 0)
                {
                    ntfType = NAV_BROWSE_OK;
                }
                else
                {
                    ntfType = NAV_BROWSE_EMPTY;
                }

                status = NAV_STATUS_OK;
            }
        }

        /* Notify Application using registered callback */
        if( NULL != upnp_cookie->browse_callback)
        {
            /* WARNING: Make sure that Appilcation does not use this context
               to process the contents of the XML document */

            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "Navigator Search Operation is Successful... [Session ID:0X%x - UserCtx:%d]",
                        upnp_cookie->session_handle, upnp_cookie->user_ctx));

            upnp_cookie->browse_callback(upnp_cookie->session_handle,
                                         (void *) &browse_response,
                                          ntfType, NAV_API_TYPE_BROWSE,
                                          error_code, upnp_cookie->user_ctx);
        }
    }while(loop_cond);


    /* Free the memory of UPNP Action result/response */
    if(NULL != upnp_event)
    {
        if(NAV_STATUS_OK != status)
        {
            if(NULL != upnp_event->ActionResult)
            {
                SYSTEMUTIL_XML_Document_free(upnp_event->ActionResult);
            }
        }

        NAV_PORT_free(upnp_event);
    }

    if(NULL != pHandler_param)
    {
        NAV_PORT_free(pHandler_param);
    }

    if(upnp_cookie)
    {
        /* Remove entry from global browse array */
        NAV_BROWSEMGR_RemoveSimlSubBrwsrSesssion(upnp_cookie->uniqueid_index);
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "UPNP Response handling Status : %d", status));

    NAV_LOG_EXIT();

    return status;
}
/******************************************************************************
 *
 *  Function Name : NAV_StreamObj_SOAP_UpnpCallBack
 *
 ******************************************************************************/
/*!
 *  \brief    : This is the UPnP call back function for browse response. This is
 *              called in the UPNP task context.
 *
 *  \param[in]: event_type   - type of payload
 *              event - actual response of the action
 *              cookie - index of global simultaneous browse array
 *
 *  \return  Returns the status of the request as NAV_API_STATUS.
 *                 NAV_STATUS_OK - Successfully handled Browse response call back.
 *                                 Posted event to Navigator task successfully.
 *                 NAV_STATUS_NOT_OK - Failded to handle UPNP Browse response
 *                                 call back. No indication is updated to Navigator
 *                                 task.
 ******************************************************************************/
void NAV_StreamObj_SOAP_UpnpCallBack( NAV_OPERATION_HANDLE client_handle,
                            NAV_OPERATION_HANDLE service_handle,
                            NAV_ULONG cookie,
                            SYSTEM_STATUS ret_status,
                            int32_t error_code,
                            const char* error_text,
                            SYSTEMUTIL_XML_Document_t action_result )
{
    NAV_API_STATUS  status = NAV_STATUS_NOT_OK; /* Do not alter the initial values */
    OS_STATUS os_status = OS_FAILURE;
    NAV_BROWSE_UPNP_CALLBACK_PARAM *payload = NULL;
    NAV_INT_PAYLOAD nav_task_payload;
    NAV_WRAPPER_ACTION_RESPONSE *upnp_event = NULL;
    NAV_BROWSEMGR_BROWSE_PARAM  *browse_session = NULL ;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_StreamObj_SOAP_UpnpCallBack");
    NAV_LOG_ENTRY();

    memset(&nav_task_payload, 0, sizeof(NAV_INT_PAYLOAD));

    error_text = error_text; /*To avoid PC Lint warnings*/

    do
    {
        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "cookie is %d", cookie));

        /* Decode browse session using the event cookie */
        status = NAV_BROWSEMGR_DecodeSessionHdl(cookie, (&browse_session));
        if(NAV_STATUS_OK != status)
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                        "Failed to Decode session handle [Status:%d :: Handle: Ox%X]",
                        status, ((NAV_OPERATION_HANDLE)cookie) ));

            break; /* Break DO-WHILE loop */
        }

        /* Store received data from UPNP response */
        payload = (NAV_BROWSE_UPNP_CALLBACK_PARAM *) NAV_PORT_malloc(sizeof(NAV_BROWSE_UPNP_CALLBACK_PARAM));
        if(NULL == payload)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                        "Memory Allocation Failure for Payload - UPNP Callback for Browser session"));

            /* Remove entry from global browse array */
            NAV_BROWSEMGR_RemoveSimlSubBrwsrSesssion(browse_session->uniqueid_index);

            break; /* Break DO-WHILE loop */
        }

        upnp_event = (NAV_WRAPPER_ACTION_RESPONSE *) NAV_PORT_malloc(sizeof(NAV_WRAPPER_ACTION_RESPONSE));
        if(NULL == upnp_event)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                        "Memory Allocation Failure for Event - UPNP Callback for Browser session"));

            /* Remove entry from global browse array */
            NAV_BROWSEMGR_RemoveSimlSubBrwsrSesssion(browse_session->uniqueid_index);

            break; /* Break DO-WHILE loop */
        }

        /* Store the UPNP Response */
        upnp_event->ActionResult = action_result;
        upnp_event->error_code = error_code;
        upnp_event->ret_status = ret_status;
        upnp_event->cookie = cookie;
        upnp_event->service_handle = service_handle;
        upnp_event->client_handle = client_handle;

        /* Update Message payload parameters */
        payload->cookie = (void *) cookie;
        payload->event  = (void *) upnp_event;
        payload->event_type = (NAV_UINT32)NAV_BROWSE_CONTROL_ACTION_COMPLETE;

        nav_task_payload.type = (NAV_INT_PAYLOAD_TYPE)NAV_BROWSE_CONTROL_ACTION_COMPLETE;
        nav_task_payload.pHandler_param = (void *) payload;

        nav_task_payload.handler = NAV_SOAP_ProcessStreamObjUpnpResponse;

        /*post the handler to Navigator as this is in UPnP context and may be blocking the UPnP task*/
        os_status = OSQEasyPost( &nav_task_payload,
                                 sizeof(NAV_INT_PAYLOAD),
                                 NAV_EV_QUEUE,
                                 OSGetTaskID(),
                                 NAV_TASK_ID,
                                 NAV_EV_NEW_WORK);

        if(OS_NO_ERR != os_status)
        {/* Post failure */
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                           "OSQEasyPost() Failure - UPNP Browse response [Err:%d]", os_status));

            /* Remove entry from global browse array */
            NAV_BROWSEMGR_RemoveSimlSubBrwsrSesssion(browse_session->uniqueid_index);

            break; /* Break DO-WHILE loop */
        }

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Successfully posted UPNP Callback event to Navigator task"));

        status = NAV_STATUS_OK;
    }while(loop_cond);

    if(NAV_STATUS_OK != status)
    {
        /* Free the local host memory allocated for response */
        if(NULL != action_result)
        {
            SYSTEMUTIL_XML_Document_free(action_result);
        }

        if(NULL != upnp_event)
        {
            NAV_PORT_free(upnp_event);
        }

        if(NULL != payload)
        {
            NAV_PORT_free(payload);
        }
    }

    NAV_LOG_EXIT();

    return ;
}
#endif

/*******************************************************************************
*
*  Function Name : NAV_SetObject_DestroySlot
*
*******************************************************************************/
/*!
*  \brief    : This function verifies the validity of received SetObject pointer and
*              then removes its instance from the allocated slot of simultaneous browse
*              sessions.
*
*  \param[in]: NAV_SETOBJECT_PARAM * - Pointer to SetObject structure
*
*  \return   : none
*
*******************************************************************************/
static void NAV_SetObject_DestroySlot(NAV_SETOBJECT_PARAM * simult_setobj_slot)
{/*CQ1502247*/
    if(NULL != simult_setobj_slot)
    {
        NAV_SetObject_RemoveSimulthandle(simult_setobj_slot->index);
    }
}

/*******************************************************************************
*
*  Function Name :NAV_AllocNavToolsFreeSlot
*
*******************************************************************************/
/*!
*  \brief    : This function allocates required resources based on the configured
*              action result format.
*
*  \param[in]: NAV_ACTION_RESULT_FORMAT_DATA * : Pointer to Action result format structure
*  \param[in]: NAV_WRAPPER_ACTION_RESPONSE * : Pointer to Action response structure
*
*  \return   : NAV_API_STATUS
*                           - NAV_STATUS_OK - Successful execution
*                           - NAV_STATUS_NOT_OK - Operation failed
*******************************************************************************/
static NAV_API_STATUS NAV_AllocNavToolsFreeSlot(NAV_ACTION_RESULT_FORMAT_DATA * action_result, NAV_WRAPPER_ACTION_RESPONSE *response_data)
{/*ULive01723356*/
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAVT_STATUS navt_status = NAVT_STATUS_NOT_OK;
    NAV_ACTION_RESULT_FORMAT_TYPE_OBJECT_HANDLE * tmp_obj_handle_format = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_AllocNavToolsFreeSlot");

    tmp_obj_handle_format = &(action_result->result_data.obj_handle_format);
    tmp_obj_handle_format->action_result = response_data->ActionResult;

    navt_status = NAVTOOLS_API_GetFreeSlot(&(tmp_obj_handle_format->response_handle),
                                           tmp_obj_handle_format->action_result,
                                           NAV_XML_GetContextHandle());
    if(NAVT_STATUS_OK != navt_status)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "NAVTOOLS_API_GetFreeSlot() failed at NAV_AllocNavToolsFreeSlot [%d]",
                        navt_status));
        nav_status = NAV_STATUS_NOT_OK;
    }

    return nav_status;
}

/*******************************************************************************
*
*  Function Name :NAV_IsActionResultFormatValid
*
*******************************************************************************/
/*!
*  \brief    :
*
*  \param[in]:
*
*  \return   :
*
*******************************************************************************/
static NAV_BOOL NAV_IsActionResultFormatValid(NAV_ACTION_RESULT_FORMAT action_result_format)
{/*ULive01723356*/
    NAV_BOOL ret_val = NAV_FALSE;

    if((action_result_format > NAV_ACTION_RESULT_FORMAT_MIN) &&
       (action_result_format < NAV_ACTION_RESULT_FORMAT_MAX))
    {
        ret_val = NAV_TRUE;
    }
    return ret_val;
}

/*******************************************************************************
*
*  Function Name :NAV_GetActionResultFormatFromActionType
*
*******************************************************************************/
/*!
*  \brief    :
*
*  \param[in]:
*
*  \return   :
*
*******************************************************************************/
static NAV_ACTION_RESULT_FORMAT NAV_GetActionResultFormatFromActionType(NAV_RESPONSE_TYPE action_type)
{/*ULive01723356*/
    NAV_ACTION_RESULT_FORMAT result_format = NAV_ACTION_RESULT_FORMAT_MAX;

    if(NAV_MEDIASHARE_RESPONSE == action_type)
    {
        result_format = NAV_ACTION_RESULT_FORMAT_AGGREGATE;
    }
    else
    {
        result_format = NAV_ACTION_RESULT_FORMAT_OBJECT_HANDLE;
    }
    return result_format;
}

/*******************************************************************************
*
*  Function Name :NAV_AllocResourceForActionResult
*
*******************************************************************************/
/*!
*  \brief    :  This function allocates resources based on configured action
*               result format type.
*
*  \param[in]:  NAV_ACTION_RESULT_FORMAT_DATA *: Pointer to Action Result format structure
*
*  \return   : NAV_API_STATUS
*                           - NAV_STATUS_OK - Successful execution
*                           - NAV_STATUS_NOT_OK - Operation failed
*
*******************************************************************************/
static NAV_API_STATUS NAV_AllocResourceForActionResult(NAV_ACTION_RESULT_FORMAT_DATA * action_result, NAV_WRAPPER_ACTION_RESPONSE *response_data)
{/*ULive01723356*/
    NAV_API_STATUS nav_status = NAV_STATUS_OK;

    /*Currently added support for NavTools ObjectHandle, as in Navigator*/
    if(NAV_ACTION_RESULT_FORMAT_OBJECT_HANDLE == action_result->result_type)
    {
        nav_status = NAV_AllocNavToolsFreeSlot(action_result, response_data);
    }

    return nav_status;
}

/*******************************************************************************
*
*  Function Name :NAV_SEARCHMGR_FillActionResultToFormat
*
*******************************************************************************/
/*!
*  \brief    : This function initiates processing of SEARCH Action response based on the
*              configured result format type.
*
*  \param[in]: NAV_ACTION_RESULT_FORMAT_DATA *: Pointer to action result storage structure
*  \param[in]: pHandler_param : Pointer to action response data
*
*  \return   : None
*
*******************************************************************************/
static void NAV_SEARCHMGR_FillActionResultToFormat(NAV_ACTION_RESULT_FORMAT_DATA * action_result, void* pHandler_param)
{/*ULive01723356*/
    NAV_ULONG response_handle = 0;

    /*Currently added support for NavTools ObjectHandle*/
    if(NAV_ACTION_RESULT_FORMAT_AGGREGATE == action_result->result_type)
    {
        NAV_SEARCHMGR_ProcessSearchResult(pHandler_param);
    }
    else
    {
        response_handle = action_result->result_data.obj_handle_format.response_handle;
        NAV_SEARCHMGR_MRDVR_ProcessSearchResult(pHandler_param, response_handle);
    }
}

/*******************************************************************************
*
*  Function Name :NAV_BROWSEMGR_FillActionResultToFormat
*
*******************************************************************************/
/*!
*  \brief    : This function initiates processing of browse action response based on the
*              configured result format type.
*
*  \param[in]: NAV_ACTION_RESULT_FORMAT_DATA *: Pointer to action result storage structure
*  \param[in]: pHandler_param : Pointer to action response data
*
*  \return   : None
*
*******************************************************************************/
static void NAV_BROWSEMGR_FillActionResultToFormat(NAV_ACTION_RESULT_FORMAT_DATA * action_result, void* pHandler_param)
{/*ULive01723356*/
    NAV_ULONG response_handle = 0;

    /*Currently added support for NavTools ObjectHandle*/
    if(NAV_ACTION_RESULT_FORMAT_AGGREGATE == action_result->result_type)
    {
        NAV_SOAP_ProcessBrowseResult(pHandler_param);
    }
    else
    {
        response_handle = action_result->result_data.obj_handle_format.response_handle;
        NAV_BROWSEMGR_MRDVR_ProcessBrowseResult(pHandler_param, response_handle);
    }
}

/*******************************************************************************
*
*  Function Name : NAV_ACTION_GetResultFormat
*
*******************************************************************************/
/*!
*  \brief    : This function fetches the Action Result format value from the given
*              ParamBag handle and returns the value to caller.
*
*  \param[in]: PARAMBAG_PARAMETER_BAG - ParamBag instance handle
*
*  \return   : NAV_ACTION_RESULT_FORMAT
*                   - NAV_ACTION_RESULT_FORMAT_MAX : If received invalid arguments
*                   - NAV_ACTION_RESULT_FORMAT (Aggr/Obj Handle): On Success
*
*******************************************************************************/
NAV_ACTION_RESULT_FORMAT NAV_ACTION_GetResultFormat(PARAMBAG_PARAMETER_BAG pbag_handle)
{/*ULive01723356*/
    NAV_ACTION_RESULT_FORMAT action_result_format = NAV_ACTION_RESULT_FORMAT_MAX;
    PARAMBAG_BAG_PARAMETER config_pbag;
    PARAMBAG_API_STATUS pbag_status = PARAMBAG_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_ACTION_GetResultFormat");

    memset(&config_pbag, 0, sizeof(PARAMBAG_BAG_PARAMETER));

    config_pbag.type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_ACTION_RESULT_FORMAT;
    config_pbag.data_type = PARAMBAG_PARAM_DATATYPE_INT;

    pbag_status = PARAMBAG_API_GetParameter(pbag_handle, &config_pbag, 1);
    if((PARAMBAG_STATUS_OK == pbag_status) &&
       (PARAMBAG_PARAMETER_VALID == config_pbag.validity))
    {
        action_result_format = (NAV_ACTION_RESULT_FORMAT)config_pbag.data.int_value;
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                        "No Action Result Format is Configured... Setting Error Value"));
    }

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "Returning Action Result Format:%d", action_result_format));

    return action_result_format;
}

/*******************************************************************************
*
*  Function Name : NAV_ACTION_SetResultFormatToObjHandle
*
*******************************************************************************/
/*!
*  \brief    :  This function sets object handle action result format in the given
*               parameter bag.
*
*  \param[in]:  PARAMBAG_PARAMETER_BAG : Caller's parameter bag handle
*
*  \return   :  NAV_API_STATUS
*                   - NAV_ACTION_RESULT_FORMAT_MAX : If received invalid arguments
*                   - NAV_ACTION_RESULT_FORMAT (Aggr/Obj Handle): On Success
*
*******************************************************************************/
NAV_API_STATUS NAV_ACTION_SetResultFormatToObjHandle(PARAMBAG_PARAMETER_BAG pbag_handle)
{/*ULive01723356*/
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    PARAMBAG_API_STATUS    pbag_status = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER config_pbag;

    NAV_LOG_DECLARE_FUNCTION("NAV_ACTION_SetResultFormatToObjHandle");

    memset(&config_pbag, 0, sizeof(PARAMBAG_BAG_PARAMETER));

    config_pbag.type           = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_ACTION_RESULT_FORMAT;
    config_pbag.data_type      = PARAMBAG_PARAM_DATATYPE_INT;
    config_pbag.data.int_value = (PARAMBAG_ULONG)NAV_ACTION_RESULT_FORMAT_OBJECT_HANDLE;

    pbag_status = PARAMBAG_API_SetParameter(pbag_handle, &config_pbag, 1);
    if(PARAMBAG_STATUS_OK != pbag_status)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "Failed to Set Action Result Format to OBJECT_HANDLE [status:%d]",pbag_status));
        nav_status = NAV_STATUS_NOT_OK;
    }

    return nav_status;
}

