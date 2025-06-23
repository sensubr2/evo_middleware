/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Application Manager
*  Task/Module Name    :
*  File Name           :  appcomm.c
*  Author              :  Satish Ambati
*  Originated          :
*
*  Description         :  Generic interface between the NDS iPG/iADK applications
*                         and interactive application engines.
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.45  $$Author:   amits  $$Date:   Feb 06 2007 16:26:10  $
*
******************************************************************************/

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "appmgr.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>
#include <stdarg.h>
#include "appmgr_mutex.h"

/* For prototype of debugmessage() */

#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define APPMGR_DBG(params)  APPMGR_COMM_DBG(params)
#else
    #define APPMGR_DBG(params)
#endif

/* iPG defined callbacks for service related calls */
static APPMGR_SELECT_SERVICE_CALLBACK               f_selectService = NULL;
static APPMGR_CURRENT_SERVICE_STATUS_CALLBACK       f_currentServiceStatus = NULL;
static APPMGR_CURRENT_COMPONENT_STATUS_CALLBACK     f_currentComponentStatus = NULL;
static APPMGR_SELECT_COMPONENT_CALLBACK             f_selectComponent = NULL;
static APPMGR_VIDEO_PARAMETERS_CALLBACK             f_videoParameters = NULL;
static APPMGR_ENABLE_COMPONENT_CALLBACK             f_enableComponent = NULL;
#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
static APPMGR_MOUNT_DATACOMPONENT_CALLBACK          f_mountDataComponent = NULL;
static APPMGR_GET_LASTEPGSERVICE_CALLBACK		f_getLastEPGService = NULL;
static APPMGR_ENQUIRY_SERVICE_GET_UP_DOWN   f_getServiceUpDown = NULL;
#endif /*FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION*/
static APPMGR_START_VIDEO_DECODING_CALLBACK         f_startVideoDecoding = NULL;
static APPMGR_SET_CURRENT_FREEZE_FRAME_MODE         f_setFreezeFrameMode = NULL;
static APPMGR_GET_CURRENT_FREEZE_FRAME_MODE         f_getFreezeFrameMode = NULL;
static APPMGR_ENQUIRE_CURRENT_XCONNECTION           f_enquireXConnection = NULL;
static APPMGR_ENQUIRY_SERVICE_NAME                  f_getServiceName = NULL;
static APPMGR_ENQUIRY_SERVICE_PROVIDER              f_getServiceProvider = NULL;
static APPMGR_ENQUIRY_SERVICE_INFO                  f_getServiceInfo = NULL;
static APPMGR_ENQUIRY_SERVICE_TYPE                  f_getServiceType = NULL;
static APPMGR_ENQUIRY_SERVICE_REF_TO_PSEUDO_CH      f_serviceRefToPseudoCh = NULL;
static APPMGR_ENQUIRY_SCH_EVENT_DESCRIPTION         f_schEventDescription = NULL;
static APPMGR_ENQUIRY_GENRE_SCH_GRID_EVENT          f_genreSchGridEvent = NULL;
static APPMGR_EVENT_BOOKING_CALLBACK                f_epgEventBooking = NULL;
static APPMGR_GET_NUM_AUDIO_LANGS_CALLBACK          f_get_num_audio_langs = NULL;
static APPMGR_GET_AUDIO_LANG_CALLBACK               f_get_audio_lang = NULL;

/* iPG defined callbacks for CA related calls */
static APPMGR_IS_PURCHASE_SLOT_FREE_CALLBACK        f_isPurchaseSlotFree = NULL;
static APPMGR_STORE_PURCHASE_RECORD_CALLBACK        f_storePurchaseRecord = NULL;

/* EPG defined callbacks for PIN related calls */
static APPMGR_LIMITS_OVERRIDEN_CALLBACK             f_limitsOverriden = NULL;
static APPMGR_PIN_VALIDATED_CALLBACK                f_pinValidated = NULL;

/* iTV engine defined callbacks for service related events */
static APPMGR_SERVICE_STATUS_CALLBACK               f_serviceStatus = NULL;

/* EPG defined callback for blocked service enquiries */
static APPMGR_BLOCKED_SERVICE_CALLBACK              f_isServiceBlocked = NULL;

static APPMGR_PARENTAL_LOCK_PIN_REQUIRED_CALLBACK   f_isParentalLockPinRequired = NULL;

/* iXTV callbacks */
static APPMGR_CALLBACK_FN                           f_iXTV_getSupported_Speed = NULL;
static APPMGR_CALLBACK_FN                           f_iXTV_setSpeed = NULL;
static APPMGR_CALLBACK_FN                           f_iXTV_getSpeed = NULL;
static APPMGR_CALLBACK_FN                           f_iXTV_setPosition = NULL;
static APPMGR_CALLBACK_FN                           f_iXTV_getPosition = NULL;
static APPMGR_CALLBACK_FN                           f_iXTV_getDuration = NULL;
static APPMGR_CALLBACK_FN                           f_iXTV_notifyBOF = NULL;
static APPMGR_CALLBACK_FN                           f_iXTV_notifyEOF = NULL;
static APPMGR_CALLBACK_FN                           f_iXTV_notifySpeed = NULL;
static APPMGR_CALLBACK_FN                           f_iXTV_notifyPosition = NULL;
static APPMGR_CALLBACK_FN                           f_iXTV_stop = NULL;

/* Xtreamplay callbacks */
static APPMGR_CALLBACK_FN                           f_xtreamplay_enableFrameTicks = NULL;
static APPMGR_CALLBACK_FN                           f_xtreamplay_frameTickReceived = NULL;

/* Booking reminder callbacks */
static APPMGR_CALLBACK_FN                           f_book_signalReminder = NULL;
static APPMGR_CALLBACK_FN                           f_book_enableReminders = NULL;
static APPMGR_CALLBACK_FN                           f_book_acceptReminder = NULL;

/* ipplayer callbacks */
static APPMGR_CALLBACK_FN                           f_ipplayer_createPlayer             = NULL;
static APPMGR_CALLBACK_FN                           f_ipplayer_destroyPlayer            = NULL;
static APPMGR_CALLBACK_FN                           f_ipplayer_createPlayerSession      = NULL;
static APPMGR_CALLBACK_FN                           f_ipplayer_startPlayerSession      = NULL;
static APPMGR_CALLBACK_FN                           f_ipplayer_destroyPlayerSession     = NULL;
static APPMGR_CALLBACK_FN                           f_ipplayer_startPlay                = NULL;
static APPMGR_CALLBACK_FN                           f_ipplayer_stopPlay                 = NULL;
static APPMGR_CALLBACK_FN                           f_ipplayer_setPosition              = NULL;
static APPMGR_CALLBACK_FN                           f_ipplayer_setSpeed                 = NULL;
static APPMGR_CALLBACK_FN                           f_ipplayer_getPosition              = NULL;
static APPMGR_CALLBACK_FN                           f_ipplayer_getSpeed                 = NULL;
static APPMGR_CALLBACK_FN                           f_ipplayer_getPlayerStreamStatus    = NULL;
static APPMGR_CALLBACK_FN                           f_ipplayer_getPlayerError           = NULL;
static APPMGR_CALLBACK_FN                           f_ipplayer_getCatalogue             = NULL;
static APPMGR_CALLBACK_FN                           f_ipplayer_getSynopsis              = NULL;
static APPMGR_CALLBACK_FN                           f_ipplayer_getFECM                  = NULL;
static APPMGR_CALLBACK_FN                           f_ipplayer_getAssetID               = NULL;
static APPMGR_CALLBACK_FN                           f_ipplayer_getExtendedEventInfo     = NULL;
static APPMGR_CALLBACK_FN                           f_ipplayer_getProgramGrouplist      = NULL;
static APPMGR_CALLBACK_FN                           f_ipplayer_getProgramEventList      = NULL;
static APPMGR_CALLBACK_FN                           f_cableplayer_get_event_ref = NULL;
static APPMGR_CALLBACK_FN                           f_cableplayer_get_player_type = NULL;
static APPMGR_CALLBACK_FN                           f_vod2_createPlayerSession = NULL;
static APPMGR_CALLBACK_FN                           f_cablevod_get_group_id             = NULL;
static APPMGR_CALLBACK_FN                           f_cablevod_get_group_id_ex             = NULL;
static APPMGR_CALLBACK_FN                           f_cablevod_get_gid_from_ts_id = NULL;
static APPMGR_CALLBACK_FN                           f_cableplayer_get_tuning_params = NULL;
static APPMGR_CALLBACK_FN                           f_cableplayer_get_delivery_params = NULL;
static APPMGR_CALLBACK_FN                           f_cableplayer_reg_supplementary_sec = NULL;
static APPMGR_CALLBACK_FN                           f_cableplayer_get_vod_server_url    = NULL;
static APPMGR_CALLBACK_FN                           f_get_ca_system_id                  = NULL;
static APPMGR_CALLBACK_FN                           f_cableplayer_get_asset_flag = NULL;
static APPMGR_CALLBACK_FN                           f_cableplayer_get_TSTV_window = NULL;

static APPMGR_CALLBACK_FN                           f_cableplayer_cable_vod_support     = NULL;
static APPMGR_CALLBACK_FN                           f_cableplayer_cable_vod_nit_other_nw_id = NULL;
static APPMGR_CALLBACK_FN                           f_cable_vod_is_tsid_supported_from_srm = NULL;
static APPMGR_CALLBACK_FN                           f_reset_last_sgd_nit_version = NULL;
static APPMGR_CALLBACK_FN                           f_get_player_create_session_ex = NULL;
static APPMGR_CALLBACK_FN                           f_set_player_session_parameters = NULL;
static APPMGR_CALLBACK_FN                           f_set_nwf_plb_delivery_parameters = NULL;
static APPMGR_CALLBACK_FN                           f_clear_nwf_plb_delivery_parameters = NULL;

static APPMGR_CALLBACK_FN                           f_request_recreate_osd              = NULL;
static APPMGR_CALLBACK_FN                           f_get_current_video_resolution      = NULL;

static APPMGR_CALLBACK_FN                           f_returnpath                        = NULL;
static APPMGR_CALLBACK_FN                           f_returnpath_availability           = NULL;
static APPMGR_CALLBACK_FN                           f_configurePSTN                     = NULL;
/* Update Bmail status callbacks */
static APPMGR_CALLBACK_FN                           f_bmail_update_status               = NULL;
static APPMGR_CALLBACK_FN                           f_update_user_mute_status           = NULL;

static APPMGR_CALLBACK_FN                           f_read_resource                     = NULL;
static APPMGR_CALLBACK_FN                           f_notify_resource_acquisition       = NULL;
static APPMGR_CALLBACK_FN                           f_set_app_type                        = NULL;
static APPMGR_CALLBACK_FN                           f_jepg_shutdown                        = NULL;
static APPMGR_CALLBACK_FN                           f_lastptspcr                        = NULL;
static APPMGR_CALLBACK_FN                           f_get_app_fdr                       = NULL;
 #ifdef FEATURE_MCHAI_DEBUGGER
static APPMGR_CALLBACK_FN                           f_get_app_rhe = NULL;
 #endif
static APPMGR_CALLBACK_FN                           f_image_running_from_ram            = NULL;
static APPMGR_CALLBACK_FN                           f_low_battery_handler               = NULL;
static APPMGR_CALLBACK_FN                           f_get_battery_status                    = NULL;
static APPMGR_CALLBACK_FN                           f_hashfile_invalid                  = NULL;
static APPMGR_CALLBACK_FN                           f_get_content_identifier                = NULL;
static APPMGR_CALLBACK_FN                           f_get_user_pref_display_resolution  = NULL;
static APPMGR_CALLBACK_FN                           f_set_vod_snmp_info                = NULL;
static APPMGR_CALLBACK_FN                           f_get_app_name = NULL;
#ifdef FEATURE_OVERLAY_APP
static APPMGR_CALLBACK_FN                           f_launch_ovelay_application = NULL;
static APPMGR_CALLBACK_FN                           f_notify_app_message  = NULL;
#endif /* FEATURE_OVERLAY_APP */
#ifdef FEATURE_ENHANCED_KEY_HANDLING
static APPMGR_CALLBACK_FN                           f_set_key_event_mode        = NULL;
#endif /* FEATURE_ENHANCED_KEY_HANDLING */
static APPMGR_CALLBACK_FN                           f_player_geterror_groupcode = NULL;
static APPMGR_CALLBACK_FN                           f_nvram_get_screensaver_settings = NULL;
static APPMGR_CALLBACK_FN                           f_on_overlay_exit = NULL;
static APPMGR_CALLBACK_FN                           f_reset_mute_on_app_exit = NULL;
static APPMGR_CALLBACK_FN                           f_is_advancedengine_enabled = NULL;

#if (defined FEATURE_MULTIPLE_SURFACE_PLANES || defined FEATURE_MULTIPLE_SURFACE_CANVAS)
static APPMGR_CALLBACK_FN							f_create_osd = NULL;
static APPMGR_CALLBACK_FN							f_destroy_osd = NULL;
#endif 

/*software download related function point*/
static APPMGR_CALLBACK_FN f_set_swdwld_state = NULL;
static APPMGR_CALLBACK_FN f_is_swdwld_pending = NULL;
static APPMGR_CALLBACK_FN f_get_swdwld_info = NULL;
static APPMGR_CALLBACK_FN f_set_listener_callback = NULL;

/* EPG passed in service reference of the last valid tv service */
static SERVICE_REF f_LastEPGTVServiceRef;
/*Application Type*/
static APPMGR_CALLBACK_FN f_get_application_type = NULL;

#ifdef FEATURE_LONG_REPEAT_KEY_SUPPORT
static APPMGR_CALLBACK_FN f_start_timer                 = NULL;
static APPMGR_CALLBACK_FN f_stop_timer                  = NULL;
static APPMGR_CALLBACK_FN f_get_num_enhanced_key        = NULL;
static APPMGR_CALLBACK_FN f_get_enhanced_key_info       = NULL;
static APPMGR_CALLBACK_FN f_get_enhanced_key_duration   = NULL;
static APPMGR_CALLBACK_FN f_get_legacy_iapp_key_handlign_info = NULL;
#endif /* FEATURE_LONG_REPEAT_KEY_SUPPORT */

#if (defined FEATURE_LONG_REPEAT_KEY_SUPPORT || defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR)
static APPMGR_CALLBACK_FN f_handle_enhanced_key_press = NULL;
static APPMGR_CALLBACK_FN f_get_enhanced_key_config   = NULL;
#endif

#ifdef FEATURE_AUTO_STANDBY
static APPMGR_CALLBACK_FN f_action_on_key_pressed = NULL;
#endif /* FEATURE_AUTO_STANDBY */

/* LED Display APIs for Interactive */
static APPMGR_CALLBACK_FN f_leddisplay_showstring   = NULL;
static APPMGR_CALLBACK_FN f_leddisplay_clear        = NULL;
static APPMGR_CALLBACK_FN f_leddisplay_init         = NULL;

static APPMGR_CALLBACK_FN f_propagate_system_event_info   = NULL;

/* API which decides OFF SCREEN area for overlay application is required or not */
static APPMGR_CALLBACK_FN f_is_overlay_app_use_off_screen_canvas  = NULL;

static APPMGR_CALLBACK_FN f_control_video_plane   = NULL;
/* API to register the alarm client handler */
static APPMGR_CALLBACK_FN f_register_alarm_client  = NULL;

/* API to set the client based Alarm call  */
static APPMGR_CALLBACK_FN f_set_alarm_call  = NULL;
static APPMGR_CALLBACK_FN f_set_subtitle_state  = NULL;

static APPMGR_CALLBACK_FN f_player_createPlayer = NULL;
static APPMGR_CALLBACK_FN f_player_destroyPlayer = NULL;
static APPMGR_CALLBACK_FN f_player_createPlayerSession_ex = NULL;
static APPMGR_CALLBACK_FN f_player_startPlayerSession = NULL;
static APPMGR_CALLBACK_FN f_player_destroyPlayerSession = NULL;
static APPMGR_CALLBACK_FN f_player_startPlay = NULL;
static APPMGR_CALLBACK_FN f_player_stopPlay = NULL;
static APPMGR_CALLBACK_FN f_player_setPosition = NULL;
static APPMGR_CALLBACK_FN f_player_setSpeed = NULL;
static APPMGR_CALLBACK_FN f_player_getPosition = NULL;
static APPMGR_CALLBACK_FN f_player_getDuration = NULL;
static APPMGR_CALLBACK_FN f_player_getSpeed = NULL;
static APPMGR_CALLBACK_FN f_player_getPlayerStreamStatus = NULL;
static APPMGR_CALLBACK_FN f_media_player_geterror_groupcode = NULL;
static APPMGR_CALLBACK_FN f_player_updatePlaybackInfo = NULL;
static APPMGR_CALLBACK_FN f_player_setPlayerSessionParameters = NULL;
static APPMGR_CALLBACK_FN f_set_timer = NULL;
static APPMGR_CALLBACK_FN f_clear_timer = NULL;


static APPMGR_CALLBACK_FN f_rp_register_notification    = NULL;
static APPMGR_CALLBACK_FN f_rp_unregister_notification  = NULL;

#ifdef FEATURE_METADATA_IMAGE_CACHING
static APPMGR_CALLBACK_FN f_destroy_image_content_request = NULL;
#endif /*FEATURE_METADATA_IMAGE_CACHING*/

#ifdef FEATURE_APPSTORE
static APPMGR_CALLBACK_FN f_appStore_paitVerFromLinkageDes  = NULL;
static APPMGR_CALLBACK_FN f_appStore_paitProfileID = NULL;
#endif

static ISO639   fISO639Language = {{'e','n','g'}};

#ifdef FEATURE_APPLICATION_SIGNING

static BOOLEAN fHashfileRequired = FALSE;
static  APPSIGN_ACTION giTV_action = ACTION_DO_NOTHING;

#endif /*FEATURE_APPLICATION_SIGNING*/

static BOOLEAN  f_stringAutoReverse = FALSE;

static BOOLEAN  fInteractiveRunning;

static BOOLEAN  fUserMuteRequired = TRUE;

/* These variable is declared in \iengine\browser\code\browser.c */
extern BOOLEAN gKeepIFrameOnAppStart;

#if defined (FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION) && ! defined (WIN32)
/*****************************************************************************
*
* Function Name :   APPMGRRegisterServiceCallbacks
* Description   :   Register callbacks for service selection routines
*                   Called by iPG during initialisation phase
*
* Parameters    :   IN  : selectService - service selection function
*                   IN  : currentServiceStatus - service status enquiry function
*                   IN  : currentComponentStatus - component status enquiry function
*                   IN  : selectComponent - component selection function
*                   IN  : currentVideoParameters - video parameters enquiry function
*                   IN  : enableComponent - component enable function
*                   IN  : startVideoDecoding - video decode start function
*                   IN  : setCurrentFreezeFrameMode - get current video freeze frame mode
*                   IN  : getCurrentFreezeFrameMode - set current video freeze frame mode
*                   IN  : getServiceName - get the service name of the given service
*                   IN  : getServiceProvider - get the service provider for the given service
*                   IN  : getServiceInfo - get service info from the given service
*                   IN  : getServiceType - get the service type of the given service
*                   IN  : getServiceUpDown - get the next / previous service
*                   IN  : serviceRefToPseudoCh - get the pseudo channel number of the given service
*                   IN  : schEventDescription - get schedule event description
*                   IN  : enquireXConnection - enquire on the current (viewing) X connection
*                   IN  : mountDataComponent - enable and mount new data component
*                   IN  : getLastEPGService - get the last tuned service from EPG
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRRegisterServiceCallbacks(APPMGR_SELECT_SERVICE_CALLBACK selectService,
                                      APPMGR_CURRENT_SERVICE_STATUS_CALLBACK currentServiceStatus,
                                      APPMGR_CURRENT_COMPONENT_STATUS_CALLBACK currentComponentStatus,
                                      APPMGR_SELECT_COMPONENT_CALLBACK selectComponent,
                                      APPMGR_VIDEO_PARAMETERS_CALLBACK videoParameters,
                                      APPMGR_ENABLE_COMPONENT_CALLBACK enableComponent,
                                      APPMGR_START_VIDEO_DECODING_CALLBACK startVideoDecoding,
                                      APPMGR_SET_CURRENT_FREEZE_FRAME_MODE setFreezeFrameMode,
                                      APPMGR_GET_CURRENT_FREEZE_FRAME_MODE getFreezeFrameMode,
                                      APPMGR_ENQUIRY_SERVICE_NAME getServiceName,
                                      APPMGR_ENQUIRY_SERVICE_PROVIDER getServiceProvider,
                                      APPMGR_ENQUIRY_SERVICE_INFO getServiceInfo,
                                      APPMGR_ENQUIRY_SERVICE_TYPE getServiceType,
                                      APPMGR_ENQUIRY_SERVICE_GET_UP_DOWN getServiceUpDown,
                                      APPMGR_ENQUIRY_SERVICE_REF_TO_PSEUDO_CH serviceRefToPseudoCh,
                                      APPMGR_ENQUIRY_SCH_EVENT_DESCRIPTION schEventDescription,
                                      APPMGR_ENQUIRE_CURRENT_XCONNECTION enquireXConnection,
                                      APPMGR_MOUNT_DATACOMPONENT_CALLBACK mountDataComponent,
                                      APPMGR_GET_LASTEPGSERVICE_CALLBACK getLastEPGService)
{
    STATUS status = OK;
    APPMGR_ENTRY_DBG((" APPMGRRegisterServiceCallbacks "));

    f_selectService = selectService;
    f_currentServiceStatus = currentServiceStatus;
    f_currentComponentStatus = currentComponentStatus;
    f_selectComponent = selectComponent;
    f_videoParameters = videoParameters;
    f_enableComponent = enableComponent;
    f_startVideoDecoding = startVideoDecoding;
    f_setFreezeFrameMode = setFreezeFrameMode;
    f_getFreezeFrameMode = getFreezeFrameMode;
    f_getServiceName = getServiceName;
    f_getServiceProvider = getServiceProvider;
    f_getServiceInfo = getServiceInfo;
    f_getServiceType = getServiceType;
    f_getServiceUpDown = getServiceUpDown;
    f_serviceRefToPseudoCh = serviceRefToPseudoCh;
    f_enquireXConnection = enquireXConnection;
    f_schEventDescription = schEventDescription;
    f_mountDataComponent = mountDataComponent;
    f_getLastEPGService = getLastEPGService;

    APPMGR_EXIT_DBG((" APPMGRRegisterServiceCallbacks "));

    return status;
}
#else
/*****************************************************************************
*
* Function Name :   APPMGRRegisterServiceCallbacks
* Description   :   Register callbacks for service selection routines
*                   Called by iPG during initialisation phase
*
* Parameters    :   IN  : selectService - service selection function
*                   IN  : currentServiceStatus - service status enquiry function
*                   IN  : currentComponentStatus - component status enquiry function
*                   IN  : selectComponent - component selection function
*                   IN  : currentVideoParameters - video parameters enquiry function
*                   IN  : enableComponent - component enable function
*                   IN  : startVideoDecoding - video decode start function
*                   IN  : setCurrentFreezeFrameMode - get current video freeze frame mode
*                   IN  : getCurrentFreezeFrameMode - set current video freeze frame mode
*                   IN  : getServiceName - get the service name of the given service
*                   IN  : getServiceProvider - get the service provider for the given service
*                   IN  : getServiceInfo - get service info from the given service
*                   IN  : getServiceType - get the service type of the given service
*                   IN  : serviceRefToPseudoCh - get the pseudo channel number of the given service
*                   IN  : schEventDescription - get schedule event description
*                   IN  : enquireXConnection - enquire on the current (viewing) X connection
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRRegisterServiceCallbacks(APPMGR_SELECT_SERVICE_CALLBACK selectService,
                                      APPMGR_CURRENT_SERVICE_STATUS_CALLBACK currentServiceStatus,
                                      APPMGR_CURRENT_COMPONENT_STATUS_CALLBACK currentComponentStatus,
                                      APPMGR_SELECT_COMPONENT_CALLBACK selectComponent,
                                      APPMGR_VIDEO_PARAMETERS_CALLBACK videoParameters,
                                      APPMGR_ENABLE_COMPONENT_CALLBACK enableComponent,
                                      APPMGR_START_VIDEO_DECODING_CALLBACK startVideoDecoding,
                                      APPMGR_SET_CURRENT_FREEZE_FRAME_MODE setFreezeFrameMode,
                                      APPMGR_GET_CURRENT_FREEZE_FRAME_MODE getFreezeFrameMode,
                                      APPMGR_ENQUIRY_SERVICE_NAME getServiceName,
                                      APPMGR_ENQUIRY_SERVICE_PROVIDER getServiceProvider,
                                      APPMGR_ENQUIRY_SERVICE_INFO getServiceInfo,
                                      APPMGR_ENQUIRY_SERVICE_TYPE getServiceType,
                                      APPMGR_ENQUIRY_SERVICE_REF_TO_PSEUDO_CH serviceRefToPseudoCh,
                                      APPMGR_ENQUIRY_SCH_EVENT_DESCRIPTION schEventDescription,
                                      APPMGR_ENQUIRE_CURRENT_XCONNECTION enquireXConnection
                                      )
{
    STATUS status = OK;
    APPMGR_ENTRY_DBG((" APPMGRRegisterServiceCallbacks "));

    f_selectService = selectService;
    f_currentServiceStatus = currentServiceStatus;
    f_currentComponentStatus = currentComponentStatus;
    f_selectComponent = selectComponent;
    f_videoParameters = videoParameters;
    f_enableComponent = enableComponent;
    f_startVideoDecoding = startVideoDecoding;
    f_setFreezeFrameMode = setFreezeFrameMode;
    f_getFreezeFrameMode = getFreezeFrameMode;
    f_getServiceName = getServiceName;
    f_getServiceProvider = getServiceProvider;
    f_getServiceInfo = getServiceInfo;
    f_getServiceType = getServiceType;
    f_serviceRefToPseudoCh = serviceRefToPseudoCh;
    f_enquireXConnection = enquireXConnection;
    f_schEventDescription = schEventDescription;

    APPMGR_EXIT_DBG((" APPMGRRegisterServiceCallbacks "));

    return status;
}
#endif /*(FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION) && ! defined (WIN32)*/

#if defined (FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION) && ! defined (WIN32)
STATUS APPMGRServiceSelectService(SERVICE_REF *service_ref, TAG xConnection, BOOLEAN track_last_tuned_service, BOOLEAN enable_default_components)
{
    STATUS ret = ERROR;

    APPMGR_ENTRY_DBG((" APPMGRServiceSelectService "));

    if (f_selectService != NULL)
    {
        APPMGR_DBG(("APPMGRServiceSelectService -> calling selectService callback = 0x%x, org_nw_id = 0x%x, trans_stream_id = 0x%x,  service_id = 0x%x, xConn = 0x%x",
                f_selectService, service_ref->original_network_id, service_ref->transport_stream_id, service_ref->service_id, xConnection));

        ret = f_selectService(service_ref,xConnection, track_last_tuned_service, enable_default_components);
    }

    APPMGR_DBG(("APPMGRServiceSelectService -> ret = %d ", ret));

    APPMGR_EXIT_DBG((" APPMGRServiceSelectService "));

    return ret;
}

#else
STATUS APPMGRServiceSelectService(SERVICE_REF *service_ref, TAG xConnection)
{
    STATUS ret = ERROR;

    APPMGR_ENTRY_DBG((" APPMGRServiceSelectService "));

    if (f_selectService != NULL)
    {
        APPMGR_DBG(("APPMGRServiceSelectService -> calling selectService callback = 0x%x, org_nw_id = 0x%x, trans_stream_id = 0x%x,  service_id = 0x%x, xConn = 0x%x",
                f_selectService, service_ref->original_network_id, service_ref->transport_stream_id, service_ref->service_id, xConnection));

        ret = f_selectService(service_ref,xConnection);
    }

    APPMGR_DBG(("APPMGRServiceSelectService -> ret = %d ", ret));

    APPMGR_EXIT_DBG((" APPMGRServiceSelectService "));

    return ret;
}
#endif

STATUS APPMGRServiceCurrentServiceStatus(SERVICE_REF *service,
                                         SERVICE_STATUS *status,
                                         TAG xConnection)
{
    STATUS ret = ERROR;

    LOCK_APPMGR_MUTEX;
    APPMGR_ENTRY_DBG((" APPMGRServiceCurrentServiceStatus "));

    if (f_currentServiceStatus != NULL)
    {
        APPMGR_DBG(("APPMGRServiceCurrentServiceStatus -> calling currentServiceStatus callback = 0x%x, org_nw_id = 0x%x, transp_stream_id = 0x%x, service_id = 0x%x, xConn = 0x%x",
                f_currentServiceStatus, service->original_network_id, service->transport_stream_id, service->service_id, xConnection));

        ret = f_currentServiceStatus(service,
                                     status,
                                     xConnection);
    }

    APPMGR_DBG(("APPMGRServiceCurrentServiceStatus -> ret = %d, status = %d ", ret, *status));

    APPMGR_EXIT_DBG((" APPMGRServiceCurrentServiceStatus "));

    UNLOCK_APPMGR_MUTEX;
    return ret;
}

STATUS APPMGRServiceCurrentComponentStatus(SERVICE_REF *service,
                                           COMPONENT_TYPE component_type,
                                           COMPONENT_STATUS *component_status,
                                           TAG xConnection)
{
    STATUS ret = ERROR;
	LOCK_APPMGR_MUTEX;

    APPMGR_ENTRY_DBG((" APPMGRServiceCurrentComponentStatus "));

    if (f_currentComponentStatus != NULL)
    {

        APPMGR_DBG(("APPMGRServiceCurrentComponentStatus -> calling currentcomponentstatus callback = 0x%x, org_nw_id = 0x%x, transp_stream_id = 0x%x, service_id = 0x%x, component_type = %d, xConn = 0x%x",
                f_currentComponentStatus, service->original_network_id,
                service->transport_stream_id, service->service_id,
                component_type, xConnection));


        ret = f_currentComponentStatus(service,
                                       component_type,
                                       component_status,
                                       xConnection);
    }

    APPMGR_DBG(("APPMGRServiceCurrentComponentStatus -> ret = %d, component_status = %d ",
                    ret, *component_status));

    APPMGR_EXIT_DBG((" APPMGRServiceCurrentComponentStatus "));
    UNLOCK_APPMGR_MUTEX;

    return ret;
}

STATUS APPMGRServiceSelectComponent(SERVICE_REF *service_ref,
                                    UBYTE component_tag,
                                    TAG xConnection)
{
    STATUS ret = ERROR;

    APPMGR_ENTRY_DBG((" APPMGRServiceSelectComponent "));

    if (f_selectComponent != NULL)
    {
        APPMGR_DBG(("APPMGRServiceSelectComponent -> calling ServiceSelectComponent callback = 0x%x, org_nw_id = 0x%x, transp_stream_id = 0x%x, service_id = 0x%x, component_type = %d, xConn = 0x%x",
                f_selectComponent, service_ref->original_network_id,
                service_ref->transport_stream_id, service_ref->service_id,
                component_tag, xConnection));

        ret = f_selectComponent (service_ref,
                                 component_tag,
                                 xConnection);
    }

    APPMGR_DBG(("APPMGRServiceSelectComponent -> ret = %d ", ret));

    APPMGR_EXIT_DBG((" APPMGRServiceSelectComponent "));

    return ret;
}

STATUS APPMGRServiceEnquireVideoParameters(VIDEO_CONFIG *vc,
                                           TAG xConnection)
{
    STATUS ret = ERROR;

    APPMGR_ENTRY_DBG((" APPMGRServiceEnquireVideoParameters "));

    if (f_videoParameters != NULL)
    {
        APPMGR_DBG(("APPMGRServiceEnquireVideoParameters -> calling ServiceEnquireVideoParameters callback = 0x%x, horiz_res = %d, vert_res = %d, aspect_ratio = %d, fr = %d, line_std_allowed = %d, xConn = 0x%x",
                f_videoParameters, vc->horiz_res,
                vc->vert_res, vc->aspect_ratio,
                vc->fr, vc->line_std_allowed, xConnection));


        ret = f_videoParameters(vc, xConnection);
    }

    APPMGR_DBG(("APPMGRServiceEnquireVideoParameters -> ret = %d ", ret));

    APPMGR_EXIT_DBG((" APPMGRServiceEnquireVideoParameters "));

    return ret;
}

STATUS APPMGRServiceEnableComponent(COMPONENT_TYPE component,
                                    BOOLEAN enable,
                                    TAG xConnection)
{
    STATUS ret = ERROR;

    APPMGR_ENTRY_DBG((" APPMGRServiceEnableComponent "));

    if (f_enableComponent != NULL)
    {
        APPMGR_DBG(("APPMGRServiceEnableComponent -> calling enableComponent callback = 0x%x, component = %d,     enable = %d, xConn = 0x%x",
                f_enableComponent, component, enable, xConnection));


        ret = f_enableComponent(component,
                                enable,
                                xConnection);
    }

    APPMGR_DBG(("APPMGRServiceEnableComponent -> ret = %d ", ret));

    APPMGR_EXIT_DBG((" APPMGRServiceEnableComponent "));

    return ret;
}

#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
/* Mounts the new data carousel
*/
STATUS APPMGRMountDataCarousel(USHORT *tag_list, ULONG list_size,
                                                                            MOUNT_CAROUSEL_TYPE mount_carousel_type)
{
     STATUS ret = ERROR;

    APPMGR_ENTRY_DBG((" APPMGRMountDataCarousel "));

    if (f_mountDataComponent != NULL)
    {
        APPMGR_DBG(("APPMGRMountDataCarousel -> calling mountDataComponent callback = 0x%x, list_size = %d",
                f_mountDataComponent, list_size));


        ret = f_mountDataComponent(tag_list,list_size, mount_carousel_type);
    }

    APPMGR_DBG(("APPMGRMountDataCarousel -> ret = %d ", ret));

    APPMGR_EXIT_DBG((" APPMGRMountDataCarousel "));

    return ret;

}
#endif

STATUS APPMGRServiceStartVideoDecoding(TAG xConnection)
{
    STATUS ret = ERROR;

    APPMGR_ENTRY_DBG((" APPMGRServiceStartVideoDecoding "));

    if (f_startVideoDecoding != NULL)
    {
        APPMGR_DBG(("APPMGRServiceStartVideoDecoding -> calling startVideoDecoding callback = 0x%x, xConn = 0x%x",
                f_startVideoDecoding, xConnection));

        ret = f_startVideoDecoding(xConnection);
    }

    APPMGR_DBG(("APPMGRServiceStartVideoDecoding -> ret = %d ", ret));

    APPMGR_EXIT_DBG((" APPMGRServiceStartVideoDecoding "));

    return ret;
}

STATUS APPMGRServiceSetCurrentFreezeFrameMode(VIDEO_STOP_MODES mode, TAG xconnection)
{
    STATUS ret = ERROR;

    APPMGR_ENTRY_DBG((" APPMGRServiceSetCurrentFreezeFrameMode "));

    if (f_setFreezeFrameMode != NULL)
    {
        APPMGR_DBG(("APPMGRServiceSetCurrentFreezeFrameMode -> calling setFreezeFrameMode callback = 0x%x, mode = %d, xConn = 0x%x",
                f_setFreezeFrameMode, mode, xconnection));


        ret = f_setFreezeFrameMode(mode, xconnection);
    }

    APPMGR_DBG(("APPMGRServiceSetCurrentFreezeFrameMode -> ret = %d ", ret));

    APPMGR_EXIT_DBG((" APPMGRServiceSetCurrentFreezeFrameMode "));

    return ret;
}

STATUS APPMGRServiceGetCurrentFreezeFrameMode(VIDEO_STOP_MODES *mode, TAG xconnection)
{
    STATUS ret = ERROR;

    APPMGR_ENTRY_DBG((" APPMGRServiceGetCurrentFreezeFrameMode "));

    if (f_getFreezeFrameMode != NULL)
    {
        APPMGR_DBG(("APPMGRServiceGetCurrentFreezeFrameMode -> calling getFreezeFrameMode callback = 0x%x, xConn = 0x%x",
                f_getFreezeFrameMode, xconnection));

        ret = f_getFreezeFrameMode(mode, xconnection);
    }

    APPMGR_DBG(("APPMGRServiceGetCurrentFreezeFrameMode -> ret = %d, mode = %d ", ret, *mode));

    APPMGR_EXIT_DBG((" APPMGRServiceGetCurrentFreezeFrameMode "));

    return ret;
}

STATUS APPMGREnquiryGetServiceName (SERVICE_REF *service_ref,
                                    UBYTE *name,
                                    UBYTE max_size)
{
    STATUS ret = ERROR;
    LOCK_APPMGR_MUTEX;

    APPMGR_ENTRY_DBG((" APPMGREnquiryGetServiceName "));

    if (f_getServiceName != NULL)
    {
        APPMGR_DBG(("APPMGREnquiryGetServiceName -> calling getServiceName callback = 0x%x, org_nw_id = 0x%x, transp_stream_id = 0x%x, service_id = 0x%x, max_size = %d",
                f_getServiceName, service_ref->original_network_id,
                service_ref->transport_stream_id, service_ref->service_id,
                max_size));


        ret = f_getServiceName(service_ref, name, max_size);
    }

    APPMGR_DBG(("APPMGREnquiryGetServiceName -> ret = %d, name = %s ", ret, name));

    APPMGR_EXIT_DBG((" APPMGREnquiryGetServiceName "));
    UNLOCK_APPMGR_MUTEX;

    return ret;
}

STATUS APPMGREnquiryGetServiceProvider (SERVICE_REF *service_ref,
                                        UBYTE *provider,
                                        UBYTE max_size)
{
    STATUS ret = ERROR;
    LOCK_APPMGR_MUTEX;

    APPMGR_ENTRY_DBG((" APPMGREnquiryGetServiceProvider "));

    if (f_getServiceProvider != NULL)
    {
        APPMGR_DBG(("APPMGREnquiryGetServiceProvider -> calling getServiceProvider callback = 0x%x, org_nw_id = 0x%x, transp_stream_id = 0x%x, service_id = 0x%x, max_size = %d",
                f_getServiceProvider, service_ref->original_network_id,
                service_ref->transport_stream_id, service_ref->service_id,
                max_size));


        ret = f_getServiceProvider(service_ref, provider, max_size);
    }

    APPMGR_DBG(("APPMGREnquiryGetServiceProvider -> ret = %d, provider = %s ", ret, provider));

    APPMGR_EXIT_DBG((" APPMGREnquiryGetServiceProvider "));
    UNLOCK_APPMGR_MUTEX;

    return ret;
}

STATUS APPMGREnquiryGetServiceInfo (SERVICE_REF *service_ref,
                                    SERV_INFO *service_info)
{
    STATUS ret = ERROR;
    LOCK_APPMGR_MUTEX;

    APPMGR_ENTRY_DBG((" APPMGREnquiryGetServiceInfo "));

    if (f_getServiceInfo != NULL)
    {
        APPMGR_DBG(("APPMGREnquiryGetServiceInfo -> calling getServiceInfo callback = 0x%x, org_nw_id = 0x%x, transp_stream_id = 0x%x, service_id = 0x%x ",
                f_getServiceInfo, service_ref->original_network_id,
                service_ref->transport_stream_id, service_ref->service_id));

        ret = f_getServiceInfo(service_ref, service_info);
    }

    APPMGR_DBG(("APPMGREnquiryGetServiceInfo -> ret = %d, eitpf_flag = %d, eitsc_flag = %d, free_ca_mode = %d, running_status = %d",
        ret, service_info->eitpf_flag, service_info->eitsc_flag, service_info->free_ca_mode, service_info->running_status));

    APPMGR_EXIT_DBG((" APPMGREnquiryGetServiceInfo "));
    UNLOCK_APPMGR_MUTEX;

    return ret;
}

STATUS APPMGREnquiryGetServiceType (SERVICE_REF *service_ref,
                                    UBYTE *service_type)
{
    STATUS ret = ERROR;
    LOCK_APPMGR_MUTEX;

    APPMGR_ENTRY_DBG((" APPMGREnquiryGetServiceType "));

    if (f_getServiceType != NULL)
    {
        APPMGR_DBG(("APPMGREnquiryGetServiceType -> calling getServiceType callback = 0x%x, org_nw_id = 0x%x, transp_stream_id = 0x%x, service_id = 0x%x ",
                f_getServiceType, service_ref->original_network_id,
                service_ref->transport_stream_id, service_ref->service_id));

        ret = f_getServiceType(service_ref, service_type);
    }

    APPMGR_DBG(("APPMGREnquiryGetServiceType -> ret = %d, service_type = %d",
                ret, *service_type));


    APPMGR_EXIT_DBG((" APPMGREnquiryGetServiceType "));
    UNLOCK_APPMGR_MUTEX;

    return ret;
}

STATUS APPMGREnquiryServiceRefToPseudoCh(SERVICE_REF *service_ref,
                                         USHORT *ch_no,
                                         TABLE_TYPE table)
{
    STATUS ret = ERROR;
    LOCK_APPMGR_MUTEX;

    APPMGR_ENTRY_DBG((" APPMGREnquiryServiceRefToPseudoCh "));

    if (f_serviceRefToPseudoCh != NULL)
    {
        APPMGR_DBG(("APPMGREnquiryServiceRefToPseudoCh -> calling serviceRefToPseudoCh callback = 0x%x, org_nw_id = 0x%x, transp_stream_id = 0x%x, service_id = 0x%x, table = %d ",
                f_serviceRefToPseudoCh, service_ref->original_network_id,
                service_ref->transport_stream_id, service_ref->service_id, table));

        ret = f_serviceRefToPseudoCh(service_ref, ch_no, table);
    }

    APPMGR_DBG(("APPMGREnquiryServiceRefToPseudoCh -> ret = %d, ch_no = %d ", ret, *ch_no));

    APPMGR_EXIT_DBG((" APPMGREnquiryServiceRefToPseudoCh "));
    UNLOCK_APPMGR_MUTEX;

    return ret;
}

#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
STATUS APPMGRGetServiceUpDown(BOOLEAN get_next, SERVICE_REF *service_ref,
                                                     BOOLEAN match_service_type)
{
    STATUS ret = ERROR;

    APPMGR_ENTRY_DBG((" APPMGRGetServiceUpDown "));

    if (f_getServiceUpDown != NULL)
    {
        APPMGR_DBG(("APPMGRGetServiceUpDown -> calling getServiceUpDown callback = 0x%x, org_nw_id = 0x%x, transp_stream_id = 0x%x, service_id = 0x%x, match_service_type = %d, get_next = %d ",
                f_getServiceUpDown, service_ref->original_network_id,
                service_ref->transport_stream_id, service_ref->service_id, match_service_type, get_next));

        ret = f_getServiceUpDown(get_next, service_ref, match_service_type);
    }

    APPMGR_DBG(("APPMGRGetServiceUpDown -> ret = %d ", ret));

    APPMGR_EXIT_DBG((" APPMGRGetServiceUpDown "));

    return ret;
}
#endif

STATUS APPMGREnquirySchEventDescription(SERVICE_REF *service_ref,
                                        USHORT event_id,
                                        NDS_TIME *date_time,
                                        UBYTE *event_description,
                                        UBYTE *max_size,
                                        BOOLEAN time_search)
{
    STATUS ret = ERROR;

    APPMGR_ENTRY_DBG((" APPMGREnquirySchEventDescription "));

    if (f_schEventDescription != NULL)
    {
        APPMGR_DBG(("APPMGREnquiryServiceRefToPseudoCh -> calling schEventDescription callback = 0x%x, org_nw_id = 0x%x, transp_stream_id = 0x%x, service_id = 0x%x, event_id = %d, date_time = 0x%x,  time_search = %d",
                f_schEventDescription, service_ref->original_network_id,
                service_ref->transport_stream_id, service_ref->service_id, event_id,
                date_time, time_search));

        ret = f_schEventDescription (service_ref,
                                     event_id,
                                     date_time,
                                     event_description,
                                     max_size,
                                     time_search);
    }

    APPMGR_DBG(("APPMGREnquirySchEventDescription -> ret = %d, event_description = %s, max_size = %d ",
        ret, event_description , *max_size));

    APPMGR_EXIT_DBG((" APPMGREnquirySchEventDescription "));

    return ret;
}

/*****************************************************************************
*
* Function Name :   APPMGRRegisterGenreSchEventEnqCallback
* Description   :   Register callback for schedule event enquiry routine.
*                   Uses GENRE_SCH_GRID_EVENT structure to pass event info.
*                   API3x: APIGenreSchGridEvent,
*                   API4x: APISchGetEventInfoByTime
*                   Called by iPG during initialisation phase
*
* Parameters    :   IN  : genreSchGridEvent - schedule event enquiry function
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRRegisterGenreSchEventEnqCallback(APPMGR_ENQUIRY_GENRE_SCH_GRID_EVENT genreSchGridEvent)
{
    APPMGR_ENTRY_DBG((" APPMGRRegisterGenreSchEventEnqCallback "));

    f_genreSchGridEvent = genreSchGridEvent;

    APPMGR_EXIT_DBG((" APPMGRRegisterGenreSchEventEnqCallback "));

    return OK;
}
/*****************************************************************************
*
* Function Name :   APPMGRGenreSchEventEnq
* Description   :   API neutral replacement for API3 APIGenreSchGridEvent
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRGenreSchEventEnq(SERVICE_REF *service_ref,
                              UBYTE present_following,
                              UBYTE max_size,
                              GENRE_SCH_GRID_EVENT *grid_event)
{
    STATUS ret = ERROR;

    LOCK_APPMGR_MUTEX;
    APPMGR_ENTRY_DBG((" APPMGRGenreSchEventEnq "));

    if (f_genreSchGridEvent != NULL)
    {
        APPMGR_DBG(("APPMGRGenreSchEventEnq -> calling genreSchGridEvent callback = 0x%x, org_nw_id = 0x%x, transp_stream_id = 0x%x, service_id = 0x%x, present_following = %d, max_size = %d",
                f_genreSchGridEvent, service_ref->original_network_id,
                service_ref->transport_stream_id, service_ref->service_id, present_following,
                max_size));

        ret = f_genreSchGridEvent(service_ref, present_following, max_size, grid_event);
    }

    APPMGR_DBG(("APPMGRGenreSchEventEnq -> ret = %d, event_content = %d, event_duration = %ld, event_genre = %d, event_id = %d, event_name = %s, event_rating = %d, event_rating = %d, event_start_day = %d, event_start_time = %ld",
        ret, grid_event->event_content, grid_event->event_duration,
        grid_event->event_genre, grid_event->event_id, grid_event->event_name,
        grid_event->event_rating, grid_event->event_rating, grid_event->event_start_day,
        grid_event->event_start_time));

    APPMGR_EXIT_DBG((" APPMGRGenreSchEventEnq "));
    UNLOCK_APPMGR_MUTEX;

    return ret;
}

/*****************************************************************************
*
* Function Name :   APPMGRRegisterServiceHandlerCallbacks
* Description   :   Register handlers for service events
*                   Called by iTV engine during initialisation phase
*
* Parameters    :   IN  : serviceStatus - service status handler
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRRegisterServiceHandlerCallbacks(APPMGR_SERVICE_STATUS_CALLBACK serviceStatus)
{
    STATUS status = OK;

    APPMGR_ENTRY_DBG((" APPMGRRegisterServiceHandlerCallbacks "));

    f_serviceStatus = serviceStatus;

    APPMGR_EXIT_DBG((" APPMGRRegisterServiceHandlerCallbacks "));

    return status;
}

/*****************************************************************************
*
* Function Name :   APPMGRHandleServiceStatusEvent
* Description   :   Inform the iTV engine that an EV_SERVICE_STATUS event has occured.
*                   Called by iPG EV_SERVICE_STATUS event handler.
*
* Parameters    :   IN  : payload - the payload of the EV_SERVICE_STATUS event.
*
* Returns       :   OK
*                   ERROR if parameter NULL
*
*****************************************************************************/
STATUS APPMGRHandleServiceStatusEvent(ULONG event, APPMGR_SERVICE_STATUS *payload)
{
    /* Return STATUS_DEFER_DEFAULT by default as there may not be a registered
       service status handler. In this case, the iPG should do it's default processing */
    STATUS ret = STATUS_DEFER_DEFAULT;

    APPMGR_ENTRY_DBG((" APPMGRHandleServiceStatusEvent "));

    /* If there is no iTV service status callback this is not an error */
    if (f_serviceStatus != NULL)
    {
        APPMGR_DBG(("APPMGRHandleServiceStatusEvent -> calling serviceStatus callback = 0x%x, event = %ld",
                f_serviceStatus, event));

        ret = f_serviceStatus(event, (void *)payload);
    }

    APPMGR_DBG(("APPMGRHandleServiceStatusEvent -> ret = %d", ret));

    APPMGR_EXIT_DBG((" APPMGRHandleServiceStatusEvent "));

    return ret;
}

/*****************************************************************************
*
* Function Name :   APPMGRGetCurrentXConnection
* Description   :   Enquire the current X connection used by the iPG for the
*                   currently running video
*                   Called by iTV engine
*
* Parameters    :   OUT : XConnection - The current X connection
*
* Returns       :   OK
*                   ERROR if iPG did not register service callbacks or parameter NULL
*
*****************************************************************************/
STATUS APPMGRGetCurrentXConnection(TAG *XConnection)
{
    STATUS ret = ERROR;

    LOCK_APPMGR_MUTEX;
    APPMGR_ENTRY_DBG((" APPMGRGetCurrentXConnection "));

    if ((f_enquireXConnection != NULL) && (XConnection != NULL))
    {
        ret = f_enquireXConnection(XConnection);

        APPMGR_DBG(("APPMGRGetCurrentXConnection -> called enquireXConnection callback = 0x%x, ret = %d, xConn = 0x%x",
                f_enquireXConnection, ret, *XConnection));
    }

    APPMGR_EXIT_DBG((" APPMGRGetCurrentXConnection "));
    UNLOCK_APPMGR_MUTEX;

    return ret;
}

/*****************************************************************************
*
* Function Name : APPMGRRegisterCACallbacks
* Description   : Register callbacks for CA related routines
*                 Called by iPG during initialisation phase
*
* Parameters    : IN : isPurchaseSlotFree  - is purchase slot free function
*                 IN : storePurchaseRecord - store purchase record function
*
* Returns       : OK always
*
*****************************************************************************/
STATUS APPMGRRegisterCACallbacks(APPMGR_IS_PURCHASE_SLOT_FREE_CALLBACK isPurchaseSlotFree,
                                 APPMGR_STORE_PURCHASE_RECORD_CALLBACK storePurchaseRecord)
{
    APPMGR_ENTRY_DBG((" APPMGRRegisterCACallbacks "));

    f_isPurchaseSlotFree = isPurchaseSlotFree;
    f_storePurchaseRecord = storePurchaseRecord;

    APPMGR_EXIT_DBG((" APPMGRRegisterCACallbacks "));

    return OK;
}

/*****************************************************************************
*
* Function Name : APPMGRIsPurchaseSlotFree
* Description   : Determines whether the Application has any free purchase
*                 slots. This is called by an iTV engine to determine whether
*                 there is a free NVRAM slot to store a record of an
*                 interactive purchase before the purchase is made.
*
* Parameters    : OUT : b_slot_available - Pointer to a BOOLEAN indicating
*                                          whether there is a free purchase
*                                          slot i.e. set to TRUE if free
*
* Returns       : OK if successful
*
*****************************************************************************/
STATUS APPMGRIsPurchaseSlotFree(BOOLEAN *b_slot_available)
{
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG((" APPMGRIsPurchaseSlotFree "));

    if (f_isPurchaseSlotFree != NULL)
    {
        status = f_isPurchaseSlotFree(b_slot_available);

        APPMGR_DBG(("APPMGRIsPurchaseSlotFree -> called isPurchaseSlotFree callback = 0x%x , status = %d, b_slot_available = %d",
                    f_isPurchaseSlotFree, status, *b_slot_available));
    }

    APPMGR_EXIT_DBG((" APPMGRIsPurchaseSlotFree "));

    return status;
}

/*****************************************************************************
*
* Function Name : APPMGRStorePurchaseRecord
* Description   : Stores a record of an interactive purchase in NVRAM
*
* Parameters    : IN : slot_number - Slot number used for purchase
*                 IN : szTitle     - Purchase title string
*                 IN : szCost      - Purchase cost string
*
* Returns       : OK if successful
*
*****************************************************************************/
STATUS APPMGRStorePurchaseRecord(USHORT slot_number, UBYTE *szTitle, UBYTE *szCost)
{
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG((" APPMGRStorePurchaseRecord "));

    if (f_storePurchaseRecord != NULL)
    {
        status = f_storePurchaseRecord(slot_number, szTitle, szCost);

        APPMGR_DBG(("APPMGRStorePurchaseRecord -> called storePurchaseRecord callback = 0x%x , status = %d, slot_number = %d, szTitle = %s, szCost = %s ",
                    f_storePurchaseRecord, status, slot_number, szTitle, szCost));
    }

    APPMGR_EXIT_DBG((" APPMGRStorePurchaseRecord "));

    return status;
}

/*****************************************************************************
*
* Function Name : APPMGRRegisterPINCallbacks
* Description   : Registers callbacks for PIN related routines
*                 Called by iPG during initialisation phase
*
* Parameters    : IN : limitsOverriden - Limits overriden function
*                 IN : pinValidated    - PIN validated function
*
* Returns       : OK always
*
*****************************************************************************/
STATUS APPMGRRegisterPINCallbacks(APPMGR_LIMITS_OVERRIDEN_CALLBACK limitsOverriden,
                                  APPMGR_PIN_VALIDATED_CALLBACK pinValidated)
{
    APPMGR_ENTRY_DBG((" APPMGRRegisterPINCallbacks "));

    f_limitsOverriden = limitsOverriden;
    f_pinValidated = pinValidated;

    APPMGR_EXIT_DBG((" APPMGRRegisterPINCallbacks "));

    return OK;
}

/*****************************************************************************
*
* Function Name : APPMGRUserLimitsOverriden
* Description   : Notifies the application that user limits have been
*                 overriden using the N3T309 interface (this will have
*                 required a valid PIN entry).  This uses the limits overriden
*                 function that was registered by the EPG on startup.
*
* Parameters    :
*
* Returns       : OK if successful
*
*****************************************************************************/
STATUS APPMGRUserLimitsOverriden(void)
{
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG((" APPMGRUserLimitsOverriden "));

    if (f_limitsOverriden != NULL)
    {
        status = f_limitsOverriden();
    }

    APPMGR_DBG(("APPMGRUserLimitsOverriden -> called limitsOverriden callback = 0x%x ,status = %d",
        f_limitsOverriden, status));

    APPMGR_EXIT_DBG((" APPMGRUserLimitsOverriden "));

    return status;
}

/*****************************************************************************
*
* Function Name : APPMGRPinValidated
* Description   : Notifies the application that a given PIN has been
*                 validated using the N3T309 interface.  This uses the PIN
*                 validated function that was registered by the EPG on
*                 startup.
*
* Parameters    : IN : pin - PIN number that was validated
*
* Returns       : OK if successful
*
*****************************************************************************/
STATUS APPMGRPinValidated(UBYTE *pin)
{
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG((" APPMGRPinValidated "));

    if (f_pinValidated != NULL)
    {
        status = f_pinValidated(pin);
        APPMGR_DBG(("APPMGRPinValidated -> called pinValidated callback = 0x%x, status = %d, pin = %s",
            f_pinValidated, status, pin));
    }

    APPMGR_EXIT_DBG((" APPMGRPinValidated "));

    return status;
}

/*****************************************************************************
*
* Function Name : APPMGRRegisterEventBookingCallback
* Description   : Register callback EPG Event booking
*                 Called by iPG during initialisation phase
*
* Parameters    : IN : iPGEventBooking  - pass details of an event to be booked.
*                       EPG is then responsible for telling iTV engine to exit
*                       so that it can proceed through its booking screens.
*
* Returns       : OK always
*
*****************************************************************************/
STATUS APPMGRRegisterEventBookingCallback (APPMGR_EVENT_BOOKING_CALLBACK epgEventBooking)
{
    APPMGR_ENTRY_DBG((" APPMGRRegisterEventBookingCallback "));

    f_epgEventBooking = epgEventBooking;

    APPMGR_EXIT_DBG((" APPMGRRegisterEventBookingCallback "));

    return OK;
}

/*****************************************************************************
*
* Function Name : APPMGRStartEPGBookingProcess
* Description   : Pass details of an event to be booked. EPG is then responsible
*                 for telling iTV engine to exit so that it can proceed through
*                 its booking screens.
*
* Parameters    : IN : service_ref  - which service is the event on
*                 IN : event_id     - DVB event_id
*
* Returns       : OK if successful
*
*****************************************************************************/
STATUS APPMGRStartEPGBookingProcess(SERVICE_REF *service_ref, USHORT event_id)
{
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG((" APPMGRStartEPGBookingProcess "));

    if (f_epgEventBooking != NULL)
    {
        status = f_epgEventBooking(service_ref, event_id);

        APPMGR_DBG(("APPMGRStartEPGBookingProcess -> calling epgEventBooking callback = 0x%x, status = %d, org_nw_id = 0x%x, transp_stream_id = 0x%x, service_id = 0x%x, event_id = %d",
                f_epgEventBooking, status, service_ref->original_network_id,
                service_ref->transport_stream_id, service_ref->service_id, event_id));
    }

    APPMGR_EXIT_DBG((" APPMGRStartEPGBookingProcess "));

    return status;
}

/*****************************************************************************
*
* Function Name : APPMGRRegisterBlockedServiceCallback
* Description   : Registers the blocked service callback for querying whether
*                 the current service is blocked.
*                 Called by EPG during initialisation phase
*
* Parameters    : IN : isServiceBlocked - Blocked service callback
*
* Returns       : OK always
*
*****************************************************************************/
STATUS APPMGRRegisterBlockedServiceCallback(APPMGR_BLOCKED_SERVICE_CALLBACK isServiceBlocked)
{
    APPMGR_ENTRY_DBG((" APPMGRRegisterBlockedServiceCallback "));

    f_isServiceBlocked = isServiceBlocked;

    APPMGR_EXIT_DBG((" APPMGRRegisterBlockedServiceCallback "));

    return OK;
}

/*****************************************************************************
*
* Function Name : APPMGRIsCurrentServiceBlocked
* Description   : Called by iTV engine.
*                 Determines whether the current service is blocked.
*
* Parameters    : OUT : isBlocked - Pointer to a boolean flag for indicating
*                                   whether the current service is blocked
*
* Returns       : OK if successful
*
*****************************************************************************/
STATUS APPMGRIsCurrentServiceBlocked(BOOLEAN *isBlocked)
{
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG((" APPMGRIsCurrentServiceBlocked "));

    if (f_isServiceBlocked != NULL)
    {
        status = f_isServiceBlocked(isBlocked);

        APPMGR_DBG(("APPMGRIsCurrentServiceBlocked -> calling isServiceBlocked callback = 0x%x, status = %d, isBlocked = %d",
                f_isServiceBlocked, status, *isBlocked));
    }

    APPMGR_EXIT_DBG((" APPMGRIsCurrentServiceBlocked "));

    return status;
}

/*****************************************************************************
*
* Function Name : APPMGRRegisterParentalLockPinRequiredCallback
* Description   : Called by EPG during initialisation phase.
*                 Registers a callback for querying whether an iTV engine
*                 needs to call iVG_OverrideLimits() with a PIN after a N3T309
*                 parental lock exception has been flagged.
*
* Parameters    : IN : isParentalLockPinRequired - Parental lock PIN required
*                                                  callback
*
* Returns       : OK always
*
*****************************************************************************/
STATUS APPMGRRegisterParentalLockPinRequiredCallback(APPMGR_PARENTAL_LOCK_PIN_REQUIRED_CALLBACK isParentalLockPinRequired)
{
    APPMGR_ENTRY_DBG((" APPMGRRegisterParentalLockPinRequiredCallback "));

    f_isParentalLockPinRequired = isParentalLockPinRequired;

    APPMGR_EXIT_DBG((" APPMGRRegisterParentalLockPinRequiredCallback "));

    return OK;
}

/*****************************************************************************
*
* Function Name : APPMGRIsParentalLockPinRequired
* Description   : Called by an iTV engine after a parental lock exception has
*                 been flagged using the N3T309 interface. Determines whether
*                 the iTV engine needs to resolve the problem by calling
*                 iVG_OverrideLimits() with a user PIN. If the iTV engine does
*                 not need to resolve the problem then the EPG will disable
*                 user restrictions in the background without requiring a user
*                 PIN. This will cause the iTV engine to receive a number of
*                 iVG CA status events with the parental lock exception
*                 cleared.
*
* Parameters    : OUT : pinRequired - Pointer to a boolean flag for indicating
*                                     whether the iTV engine needs to resolve
*                                     the parental lock problem by calling
*                                     iVG_OverrideLimits().
*
* Returns       : OK if successful
*
*****************************************************************************/
STATUS APPMGRIsParentalLockPinRequired(BOOLEAN *pinRequired)
{
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG((" APPMGRIsParentalLockPinRequired "));

    if (f_isParentalLockPinRequired != NULL)
    {
        status = f_isParentalLockPinRequired(pinRequired);

        APPMGR_DBG(("APPMGRIsParentalLockPinRequired -> calling isParentalLockPinRequired callback = 0x%x, status = %d, pinRequired = %d",
                f_isParentalLockPinRequired, status, *pinRequired));
    }

    APPMGR_EXIT_DBG((" APPMGRIsParentalLockPinRequired "));
    return status;
}

STATUS APPMGRSetLastEPGServiceViewed (SERVICE_REF *service_ref)
{
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG((" APPMGRSetLastEPGServiceViewed "));

    if (service_ref != NULL)
    {
        f_LastEPGTVServiceRef.service_id            = service_ref->service_id;
        f_LastEPGTVServiceRef.transport_stream_id   = service_ref->transport_stream_id;
        f_LastEPGTVServiceRef.original_network_id   = service_ref->original_network_id;
        status = OK;

        APPMGR_DBG(("APPMGRSetLastEPGServiceViewed -> got  org_nw_id = 0x%x, transp_stream_id = 0x%x, service_id = 0x%x ",
                f_genreSchGridEvent, service_ref->original_network_id,
                service_ref->transport_stream_id, service_ref->service_id));
    }

    APPMGR_EXIT_DBG((" APPMGRSetLastEPGServiceViewed "));

    return (status);
}

STATUS APPMGREnquireLastEPGServiceViewed (SERVICE_REF *service_ref)
{
    STATUS status = ERROR;

    APPMGR_ENTRY_DBG((" APPMGREnquireLastEPGServiceViewed "));

    #ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
        f_getLastEPGService(&f_LastEPGTVServiceRef);
    #endif
    if ((service_ref != NULL) && (f_LastEPGTVServiceRef.service_id != 0))
    {
        service_ref->service_id             = f_LastEPGTVServiceRef.service_id;
        service_ref->transport_stream_id    = f_LastEPGTVServiceRef.transport_stream_id;
        service_ref->original_network_id    = f_LastEPGTVServiceRef.original_network_id;
        status = OK;

        APPMGR_DBG(("APPMGREnquireLastEPGServiceViewed -> filled  org_nw_id = 0x%x, transp_stream_id = 0x%x, service_id = 0x%x",
                        f_genreSchGridEvent, service_ref->original_network_id,
                        service_ref->transport_stream_id, service_ref->service_id));
    }

    APPMGR_EXIT_DBG((" APPMGREnquireLastEPGServiceViewed "));

    return (status);
}

STATUS APPMGRClearLastEPGServiceViewed (void)
{
    f_LastEPGTVServiceRef.service_id = 0;
    f_LastEPGTVServiceRef.transport_stream_id = 0;
    f_LastEPGTVServiceRef.original_network_id = 0;

    return OK;
}

/*****************************************************************************
*
* Function Name :   APPMGRRegisterAudioCallbacks
* Description   :   Register callbacks for Audio Language of current service
*                   enquiry routines.
*                   Called by iPG during initialisation phase
*
* Parameters    :   IN  : get_num_audio_langs - number of audio langs
*                   IN  : get_audio_lang - audio language enquiry
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRRegisterAudioCallbacks(APPMGR_GET_NUM_AUDIO_LANGS_CALLBACK get_num_audio_langs,
                                    APPMGR_GET_AUDIO_LANG_CALLBACK get_audio_lang)
{
    STATUS status = OK;

    APPMGR_ENTRY_DBG((" APPMGRRegisterAudioCallbacks "));

    f_get_num_audio_langs = get_num_audio_langs;
    f_get_audio_lang      = get_audio_lang;

    APPMGR_EXIT_DBG((" APPMGRRegisterAudioCallbacks "));

    return status;
}


/*****************************************************************************
*
* Function Name :   APPMGRGetNumAudioLangs
* Description   :   API neutral replacement for API3 APINumAudioLangs
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRGetNumAudioLangs(SERVICE_REF *service_ref,
                                           USHORT *language_count,
                                           TAG xConnection)
{
    STATUS ret = ERROR;

    APPMGR_ENTRY_DBG((" APPMGRGetNumAudioLangs "));

    if (f_get_num_audio_langs != NULL)
    {
        APPMGR_DBG(("APPMGRGetNumAudioLangs -> calling get_num_audio_langs callback = 0x%x, org_nw_id = 0x%x, transp_stream_id = 0x%x, service_id = 0x%x, xConn = 0x%x ",
                        f_get_num_audio_langs, service_ref->original_network_id,
                        service_ref->transport_stream_id, service_ref->service_id,
                        xConnection));

        ret = f_get_num_audio_langs(service_ref, language_count, xConnection);
    }

    APPMGR_DBG(("APPMGRGetNumAudioLangs -> ret = %d, language_count = %d ", ret, *language_count));

    APPMGR_EXIT_DBG((" APPMGRGetNumAudioLangs "));

    return(ret);
}

/*****************************************************************************
*
* Function Name :   APPMGRGetAudioLang
* Description   :   API neutral replacement for API3 APIAudioLang
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRGetAudioLang(SERVICE_REF *service_ref,
                          USHORT language_number,
                          ISO639 *language,
                          TAG xConnection)
{
    STATUS ret = ERROR;

    APPMGR_ENTRY_DBG((" APPMGRGetAudioLang "));

    if (f_get_audio_lang != NULL)
    {

        APPMGR_DBG(("APPMGRGetAudioLang -> calling get_audio_lang callback = 0x%x, org_nw_id = 0x%x, transp_stream_id = 0x%x, service_id = 0x%x, language_number, = %d, xConn = 0x%x ",
                        f_get_audio_lang, service_ref->original_network_id,
                        service_ref->transport_stream_id, service_ref->service_id,
                        language_number, xConnection));

        ret = f_get_audio_lang(service_ref, language_number, language, xConnection);
    }

    APPMGR_DBG(("APPMGRGetAudioLang -> ret = %d, language->lang[0] = %ld , language->lang[1] = %ld , language->lang[2] = %ld ",
                ret, language->lang[0], language->lang[1], language->lang[2]));

    APPMGR_EXIT_DBG((" APPMGRGetAudioLang "));

    return(ret);
}

/*****************************************************************************
*
* Function Name :   APPMGRRegisterCallbacks
* Description   :   API to register new interfaces. See STA-15906.
*
* Returns       :   STATUS
*
*
*****************************************************************************/
STATUS APPMGRRegisterCallbacks(APPMGR_CALLBACK_ENTRY *callbackList)
{
    STATUS          ret = OK;

    APPMGR_ENTRY_DBG((" APPMGRRegisterCallbacks "));

    if (callbackList == NULL)
    {
        ret = PARAMETER_ERROR;
    }
    else
    {
        do{
            if (callbackList->opId != APPMGR_CB_TERMINATOR)
            {

                switch(callbackList->opId)
                {
                case APPMGR_CB_IXTV_GET_SUPPORTED_SPEEDS:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x , APPMGR_CB_IXTV_GET_SUPPORTED_SPEEDS", callbackList->opId));
                        f_iXTV_getSupported_Speed = callbackList->callback;

                    }
                    break;
                case APPMGR_CB_IXTV_SETSPEED:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IXTV_SETSPEED", callbackList->opId));
                        f_iXTV_setSpeed = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_OVERLAY_EXIT:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_OVERLAY_EXIT", callbackList->opId));
                        f_on_overlay_exit = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_IXTV_GETSPEED:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IXTV_GETSPEED", callbackList->opId));
                        f_iXTV_getSpeed = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_IXTV_SETPOSITION:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IXTV_SETPOSITION", callbackList->opId));
                        f_iXTV_setPosition = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_IXTV_GETPOSITION:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IXTV_GETPOSITION", callbackList->opId));
                        f_iXTV_getPosition = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_IXTV_GETDURATION:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IXTV_GETPLAYBACKDURATION", callbackList->opId));
                        f_iXTV_getDuration = callbackList->callback;
                    }
                    break;

                case APPMGR_CB_IXTV_NOTYFY_EOF:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IXTV_EOF", callbackList->opId));
                        f_iXTV_notifyEOF = callbackList->callback;
                    }
                    break;

                case APPMGR_CB_IXTV_NOTIFY_BOF:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IXTV_BOF", callbackList->opId));
                        f_iXTV_notifyBOF = callbackList->callback;
                    }
                    break;

                case APPMGR_CB_IXTV_NOTIFY_SPEED:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IXTV_EOF", callbackList->opId));
                        f_iXTV_notifySpeed = callbackList->callback;
                    }
                    break;

                case APPMGR_CB_IXTV_NOTYFY_POSITION:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IXTV_BOF", callbackList->opId));
                        f_iXTV_notifyPosition = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_IXTV_STOP:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IXTV_STOP", callbackList->opId));
                        f_iXTV_stop = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_XTREAMPLAY_ENABLEFRAMETICKS:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_XTREAMPLAY_ENABLEFRAMETICKS", callbackList->opId));
                        f_xtreamplay_enableFrameTicks = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_XTREAMPLAY_FRAMETICKRECEIVED:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_XTREAMPLAY_FRAMETICKRECEIVED", callbackList->opId));
                        f_xtreamplay_frameTickReceived = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_BOOK_SIGNALITVREMINDER:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_BOOK_SIGNALITVREMINDER", callbackList->opId));
                        f_book_signalReminder = callbackList->callback;
                    }
                    break;

                case APPMGR_CB_BOOK_ENABLEREMINDERS:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_BOOK_ENABLEREMINDERS", callbackList->opId));
                        f_book_enableReminders = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_BOOK_ACCEPTREMINDER:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_BOOK_ACCEPTREMINDER", callbackList->opId));
                        f_book_acceptReminder = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_IPPLAYER_CREATE_PLAYER:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IPPLAYER_CREATE_PLAYER", callbackList->opId));
                        f_ipplayer_createPlayer = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_IPPLAYER_DESTROY_PLAYER:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IPPLAYER_DESTROY_PLAYER", callbackList->opId));
                        f_ipplayer_destroyPlayer = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_IPPLAYER_CREATE_PLAYER_SESSION:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IPPLAYER_CREATE_PLAYER_SESSION", callbackList->opId));
                        f_ipplayer_createPlayerSession = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_START_PLAYER_SESSION:
                    {
                        f_ipplayer_startPlayerSession = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_IPPLAYER_DESTROY_PLAYER_SESSION:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IPPLAYER_DESTROY_PLAYER_SESSION", callbackList->opId));
                        f_ipplayer_destroyPlayerSession = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_IPPLAYER_START_PLAY:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IPPLAYER_START_PLAY", callbackList->opId));
                        f_ipplayer_startPlay = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_IPPLAYER_STOP_PLAY:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IPPLAYER_STOP_PLAY", callbackList->opId));
                        f_ipplayer_stopPlay = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_IPPLAYER_SET_POSITION:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IPPLAYER_SET_POSITION", callbackList->opId));
                        f_ipplayer_setPosition = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_IPPLAYER_SET_SPEED:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IPPLAYER_SET_SPEED", callbackList->opId));
                        f_ipplayer_setSpeed = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_IPPLAYER_GET_POSITION:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IPPLAYER_GET_POSITION", callbackList->opId));
                        f_ipplayer_getPosition = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_IPPLAYER_GET_SPEED:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IPPLAYER_GET_SPEED", callbackList->opId));
                        f_ipplayer_getSpeed = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_IPPLAYER_GET_PLAYER_STREAM_STATUS:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IPPLAYER_GET_PLAYER_STREAM_STATUS", callbackList->opId));
                        f_ipplayer_getPlayerStreamStatus = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_IPPLAYER_GET_PLAYER_ERROR:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IPPLAYER_GET_PLAYER_ERROR", callbackList->opId));
                        f_ipplayer_getPlayerError = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_IPPLAYER_GET_CATALOGUE:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IPPLAYER_GET_CATALOGUE", callbackList->opId));
                        f_ipplayer_getCatalogue = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_IPPLAYER_GET_SYNOPSIS:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IPPLAYER_GET_SYNOPSIS", callbackList->opId));
                        f_ipplayer_getSynopsis = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_IPPLAYER_GET_FECM:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IPPLAYER_GET_FECM", callbackList->opId));
                        f_ipplayer_getFECM = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_IPPLAYER_GET_ASSETID:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IPPLAYER_GET_ASSETID", callbackList->opId));
                        f_ipplayer_getAssetID = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_UPDATE_BMAIL_STATUS:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_UPDATE_BMAIL_STATUS", callbackList->opId));
                        f_bmail_update_status = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_UPDATE_USER_MUTE_STATUS:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_UPDATE_USER_MUTE_STATUS", callbackList->opId));
                        f_update_user_mute_status = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_IPPLAYER_GET_EXTENDED_EVENT_INFO:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IPPLAYER_GET_EXTENDED_EVENT_INFO", callbackList->opId));
                        f_ipplayer_getExtendedEventInfo = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_IPPLAYER_GET_PROGRAM_GROUP_LIST:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IPPLAYER_GET_PROGRAM_GROUP_LIST", callbackList->opId));
                        f_ipplayer_getProgramGrouplist = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_IPPLAYER_GET_PROGRAM_EVENT_LIST:
                    {
                        APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IPPLAYER_GET_PROGRAM_EVENT_LIST", callbackList->opId));
                        f_ipplayer_getProgramEventList = callbackList->callback;
                    }
                    break;
                case APPMGR_CB_REQUEST_RECREATE_OSD:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_REQUEST_RECREATE_OSD", callbackList->opId));
                    f_request_recreate_osd = callbackList->callback;
                }
                break;
                case APPMGR_CB_GET_VIDEO_RESOLUTION:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_GET_VIDEO_RESOLUTION", callbackList->opId));
                    f_get_current_video_resolution = callbackList->callback;
                }
                break;
                case APPMGR_CB_RETURNPATH:
                {
                   APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_RETURNPATH", callbackList->opId));
                   f_returnpath = callbackList->callback;
                }
                break;

                case APPMGR_CB_READ_RESOURCE:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_READ_RESOURCE", callbackList->opId));
                    f_read_resource = callbackList->callback;
                }
                break;
                case APPMGR_CB_RES_ACQUISITION_STATUS:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_RES_ACQUISITION_STATUS", callbackList->opId));
                    f_notify_resource_acquisition = callbackList->callback;
                }
                break;
                case APPMGR_CB_SET_APP_TYPE:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_SET_APP_TYPE", callbackList->opId));
                    f_set_app_type = callbackList->callback;
                }
                break;
                case APPMGR_CB_JEPG_SHUTDOWN:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_JEPG_SHUTDOWN", callbackList->opId));
                    f_jepg_shutdown = callbackList->callback;
                }
                break;
                case APPMGR_GET_PTS_PCR:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_GET_PTS_PCR", callbackList->opId));
                    f_lastptspcr = callbackList->callback;
                }
                break;
                case APPMGR_CB_CABLEPLAYER_GET_EVENT_REF:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_CABLEPLAYER_GET_EVENT_REF", callbackList->opId));
                    f_cableplayer_get_event_ref = callbackList->callback;
                }
                break;
                case APPMGR_CB_CABLEPLAYER_GET_TUNING_PARAMS:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_CABLEPLAYER_GET_TUNING_PARAMS", callbackList->opId));
                    f_cableplayer_get_tuning_params = callbackList->callback;
                }
                break;
                case APPMGR_CB_CABLEPLAYER_GET_DELIVERY_PARAMS:
                {
                    f_cableplayer_get_delivery_params = callbackList->callback;
                }
                break;
                case APPMGR_CB_CABLEPLAYER_GET_VOD_SERVER_URL:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_CABLEPLAYER_GET_VOD_SERVER_URL", callbackList->opId));
                    f_cableplayer_get_vod_server_url = callbackList->callback;
                }
                break;
                case APPMGR_CB_CABLEPLAYER_GET_ASSET_FLAGS:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_CABLEPLAYER_GET_ASSET_FLAGS", callbackList->opId));
                    f_cableplayer_get_asset_flag = callbackList->callback;
                }
                break;
                case APPMGR_CB_CABLEPLAYER_GET_TSTV_WINDOW:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_CABLEPLAYER_GET_TSTV_WINDOW", callbackList->opId));
                    f_cableplayer_get_TSTV_window = callbackList->callback;
                }
                break;
                case APPMGR_CB_CABLEPLAYER_IS_CABLE_VOD_SUPPORTED:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_CABLEPLAYER_IS_CABLE_VOD_SUPPORTED", callbackList->opId));
                    f_cableplayer_cable_vod_support = callbackList->callback;
                }
                break;
                case APPMGR_CB_CABLEPLAYER_GET_NIT_CABLE_VOD_OTHER_NW_ID:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_CABLEPLAYER_GET_NIT_CABLE_VOD_OTHER_NW_ID", callbackList->opId));
                    f_cableplayer_cable_vod_nit_other_nw_id = callbackList->callback;
                }
                break;

                case APPMGR_CB_VOD_IS_TSID_SUPPORTED_FROM_SRM:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_VOD_IS_TSID_SUPPORTED_FROM_SRM", callbackList->opId));
                    f_cable_vod_is_tsid_supported_from_srm = callbackList->callback;
                }
                break;
                case APPMGR_CB_RESET_LAST_SGD_NIT_VERSION:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_RESET_LAST_SGD_NIT_NERSION", callbackList->opId));
                    f_reset_last_sgd_nit_version = callbackList->callback;
                }
                break;
                case APPMGR_CB_GET_VOD_PLAYER_TYPE:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_GET_VOD_PLAYER_TYPE", callbackList->opId));
                    f_cableplayer_get_player_type = callbackList->callback;
                }
                break;
                case APPMGR_CB_CABLEPLAYER_REG_SUPPLEMENTARY_SEC:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_CABLEPLAYER_REG_SUPPLEMENTARY_SEC", callbackList->opId));
                    f_cableplayer_reg_supplementary_sec = callbackList->callback;
                }
                break;
                case APPMGR_CB_CABLEVOD_GET_VOD_GROUP_ID:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_CABLEVOD_GET_VOD_GROUP_ID", callbackList->opId));
                    f_cablevod_get_group_id = callbackList->callback;

                }
                break;
                case APPMGR_CB_CABLEVOD_GET_VOD_GROUP_ID_EX:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_CABLEVOD_GET_VOD_GROUP_ID_EX", callbackList->opId));
                    f_cablevod_get_group_id_ex = callbackList->callback;

                }
                break;
                case APPMGR_CB_GET_SGD_FROM_VOD_BARKER_TSID:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_GET_SGD_FROM_VOD_BARKER_TSID", callbackList->opId));
                    f_cablevod_get_gid_from_ts_id = callbackList->callback;

                }
                break;
                case APPMGR_CB_VOD2PLAYER_CREATE_PLAYER_SESSION:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_VOD2PLAYER_CREATE_PLAYER_SESSION", callbackList->opId));
                    f_vod2_createPlayerSession = callbackList->callback;
                }
                break;

                case APPMGR_CB_CREATE_PLAYER_SESSION_EX:
                {
                    f_get_player_create_session_ex = callbackList->callback;
                }
                break;
                case APPMGR_CB_SET_PLAYER_PARAMETERS:
                {
                    f_set_player_session_parameters = callbackList->callback;
                }
                break;
                case APPMGR_CB_GET_APP_FDR:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_GET_APP_FDR", callbackList->opId));
                    f_get_app_fdr = callbackList->callback;
                }
                break;

 #ifdef FEATURE_MCHAI_DEBUGGER
                case APPMGR_CB_GET_APP_RHE:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_GET_APP_RHE", callbackList->opId));
                    f_get_app_rhe = callbackList->callback;
                }
                break;
#endif
                case APPMGR_CB_IMAGE_RUNNING_FROM_RAM:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IMAGE_RUNNING_FROM_RAM", callbackList->opId));
                    f_image_running_from_ram = callbackList->callback;
                }
                break;
                case APPMGR_CB_LOW_BATTERY_HANDLER:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_LOW_BATTERY_HANDLER", callbackList->opId));
                    f_low_battery_handler  = callbackList->callback;
                }
                break;
                case APPMGR_CB_GET_BATTERY_STATUS:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_GET_BATTERY_STATUS", callbackList->opId));
                    f_get_battery_status = callbackList->callback;
                }
                break;
                case APPMGR_CB_GET_CA_SYSTEM_ID:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_GET_CA_SYSTEM_ID", callbackList->opId));
                    f_get_ca_system_id = callbackList->callback;
                }
                break;
                case APPMGR_CB_HASHFILE_INVALID:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_HASHFILE_INVALID", callbackList->opId));
                    f_hashfile_invalid = callbackList->callback;
                }
                break;
                case APPMGR_CB_GET_CONTENT_IDENTIFIER:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_GET_CONTENT_IDENTIFIER", callbackList->opId));
                    f_get_content_identifier = callbackList->callback;
                }
                break;
                case APPMGR_CB_GET_USER_PREF_DISPLAY_RESOLUTION:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_GET_USER_PREF_DISPLAY_RESOLUTION", callbackList->opId));
                    f_get_user_pref_display_resolution = callbackList->callback;
                }
                break;

                case APPMGR_CB_SET_VOD_SNMP_INFO:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_SET_VOD_SNMP_INFO", callbackList->opId));
                    f_set_vod_snmp_info = callbackList->callback;
                }
                break;

                case APPMGR_CB_GET_CLIENT_APP_FDR_NAME:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_GET_CLIENT_APP_FDR_NAME", callbackList->opId));
                    f_get_app_name = callbackList->callback;
                }
                break;

#ifdef FEATURE_OVERLAY_APP
                case APPMGR_CB_LAUNCH_OVERLAY_APPLICATION:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_LAUNCH_OVERLAY_APPLICATION", callbackList->opId));
                    f_launch_ovelay_application = callbackList->callback;
                    break;
                }
                case APPMGR_CB_NOTIFY_APP_MESSAGE:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_NOTIFY_APP_MESSAGE", callbackList->opId));
                    f_notify_app_message = callbackList->callback;
                }
                break;
#endif /* FEATURE_OVERLAY_APP */

#ifdef FEATURE_ENHANCED_KEY_HANDLING
                case APPMGR_CB_SET_KEY_EVENT_MODE:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_SET_KEY_EVENT_MODE", callbackList->opId));
                    f_set_key_event_mode = callbackList->callback;
                }
                break;
#endif /* FEATURE_ENHANCED_KEY_HANDLING */

                case APPMGR_CB_IPPLAYER_GET_ERRORGROUP_CODE:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IPPLAYER_GET_ERRORGROUP_CODE", callbackList->opId));
                    f_player_geterror_groupcode = callbackList->callback;
                }
                break;

                case APPMGR_CB_SET_SW_DWLD_STATE:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_SET_SW_DWLD_STATE", callbackList->opId));
                    f_set_swdwld_state = callbackList->callback;
                }
                break;

                case APPMGR_CB_IS_SW_DWLD_INFO_PENDING:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IS_SW_DWLD_INFO_PENDING", callbackList->opId));
                    f_is_swdwld_pending = callbackList->callback;
                }
                break;

                case APPMGR_CB_GET_SW_DWLD_INFO:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_GET_SW_DWLD_INFO", callbackList->opId));
                    f_get_swdwld_info = callbackList->callback;
                }
                break;

                case APPMGR_CB_SET_SW_DWLD_LISTENER_CALLBACK:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_SET_SW_DWLD_LISTENER_CALLBACK", callbackList->opId));
                    f_set_listener_callback = callbackList->callback;
                }
                break;

                case APPMGR_CB_GET_APPLICATION_TYPE:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_GET_APPLICATION_TYPE", callbackList->opId));
                    f_get_application_type = callbackList->callback;
                }
                break;

#ifdef FEATURE_LONG_REPEAT_KEY_SUPPORT
                case APPMGR_CB_START_TIMER:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_START_TIMER", callbackList->opId));
                    f_start_timer = callbackList->callback;
                }
                break;

                case APPMGR_CB_STOP_TIMER:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_STOP_TIMER", callbackList->opId));
                    f_stop_timer = callbackList->callback;
                }
                break;

                case APPMGR_CB_GET_NUM_ENHANCED_KEY:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_GET_NUM_ENHANCED_KEY", callbackList->opId));
                    f_get_num_enhanced_key = callbackList->callback;
                }
                break;

                case APPMGR_CB_GET_ENHANCED_KEY_INFO:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_GET_ENHANCED_KEY_INFO", callbackList->opId));
                    f_get_enhanced_key_info = callbackList->callback;
                }
                break;

                case APPMGR_CB_GET_ENHANCED_KEY_DURATION:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_GET_ENHANCED_KEY_DURATION", callbackList->opId));
                    f_get_enhanced_key_duration = callbackList->callback;
                }
                break;

                case APPMGR_CB_GET_LEGACY_IAPP_KEY_HANDLING_INFO:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_GET_LEGACY_IAPP_KEY_HANDLING_INFO", callbackList->opId));
                    f_get_legacy_iapp_key_handlign_info = callbackList->callback;
                }

                break;
#endif  /*FEATURE_LONG_REPEAT_KEY_SUPPORT*/

#if (defined FEATURE_LONG_REPEAT_KEY_SUPPORT || defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR)
                case APPMGR_CB_HANDLE_ENHANCED_KEY_PRESS:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_HANDLE_ENHANCED_KEY_PRESS", callbackList->opId));
                    f_handle_enhanced_key_press = callbackList->callback;
                }

                break;

                case APPMGR_CB_GET_ENHANCED_KEY_CONFIG:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_GET_ENHANCED_KEY_CONFIG", callbackList->opId));
                    f_get_enhanced_key_config = callbackList->callback;
                }
                break;
#endif /* FEATURE_LONG_REPEAT_KEY_SUPPORT || FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR */

                case APPMGR_CB_NVRAM_GET_SCREENSAVER_SETTINGS:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_NVRAM_GET_SCREENSAVER_SETTINGS", callbackList->opId));
                    f_nvram_get_screensaver_settings = callbackList->callback;
                }
                break;

#ifdef FEATURE_AUTO_STANDBY
                case APPMGR_CB_AUTOSTANDBY_ACTION_ON_KEY_PRESSED:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_AUTOSTANDBY_ACTION_ON_KEY_PRESSED", callbackList->opId));
                    f_action_on_key_pressed = callbackList->callback;
                }
                break;
#endif /* FEATURE_AUTO_STANDBY */
        case APPMGR_CB_LEDDISPLAY_SHOWSTRING:
        {
            APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_LEDDISPLAY_ENABLE", callbackList->opId));
            f_leddisplay_showstring = callbackList->callback;
        }
        break;

        case APPMGR_CB_LEDDISPLAY_CLEAR:
        {
            APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_LEDDISPLAY_CLEAR", callbackList->opId));
            f_leddisplay_clear = callbackList->callback;
        }
        break;

        case APPMGR_CB_LEDDISPLAY_INIT:
        {
            APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_LEDDISPLAY_INIT", callbackList->opId));
            f_leddisplay_init = callbackList->callback;
        }
        break;

                case APPMGR_CB_PROPAGATE_SYSTEM_EVENT_INFO:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_PROPAGATE_SYSTEM_EVENT_INFO", callbackList->opId));
                    f_propagate_system_event_info = callbackList->callback;
                }
                break;
#ifndef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
                case APPMGR_CB_IS_OVERLAY_APP_USE_OFF_SCREEN:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IS_OVERLAY_APP_USE_OFF_SCREEN", callbackList->opId));
                    f_is_overlay_app_use_off_screen_canvas = callbackList->callback;
                }
                break;
        case APPMGR_CB_CONFIGURE_PSTN:
        {
            APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_CONFIGURE_PSTN", callbackList->opId));
            f_configurePSTN = callbackList->callback;
        }
        break;
		#endif /*FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION*/
        case APPMGR_CB_CONTROL_VIDEO_PLANE:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_CONTROL_VIDEO_PLANE", callbackList->opId));
                    f_control_video_plane = callbackList->callback;
                }
                break;

                case APPMGR_CB_REGISTER_ALARM_CLIENT:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_REGISTER_ALARM_CLIENT", callbackList->opId));
                    f_register_alarm_client = callbackList->callback;
                }
                break;

                case APPMGR_CB_SET_ALARM_CALL:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_SET_ALARM_CALL", callbackList->opId));
                    f_set_alarm_call = callbackList->callback;
                }
                break;

                case APPMGR_CB_PLAYER_CREATE_PLAYER:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_PLAYER_CREATE_PLAYER", callbackList->opId));
                    f_player_createPlayer = callbackList->callback;
                }
                break;
                case APPMGR_CB_PLAYER_DESTROY_PLAYER:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_PLAYER_DESTROY_PLAYER", callbackList->opId));
                    f_player_destroyPlayer = callbackList->callback;
                }
                break;
                case APPMGR_CB_CREATE_MEDIA_PLAYER_SESSION_EX:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_CREATE_MEDIA_PLAYER_SESSION_EX", callbackList->opId));
                    f_player_createPlayerSession_ex = callbackList->callback;
                }
                break;
                case APPMGR_CB_PLAYER_DESTROY_PLAYER_SESSION:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_PLAYER_DESTROY_PLAYER_SESSION", callbackList->opId));
                    f_player_destroyPlayerSession = callbackList->callback;
                }
                break;
                case APPMGR_CB_START_MEDIA_PLAYER_SESSION:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_START_MEDIA_PLAYER_SESSION", callbackList->opId));
                    f_player_startPlayerSession = callbackList->callback;
                }
                break;
                case APPMGR_CB_PLAYER_START_PLAY:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_PLAYER_START_PLAY", callbackList->opId));
                    f_player_startPlay = callbackList->callback;
                }
                break;
                case APPMGR_CB_PLAYER_STOP_PLAY:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_PLAYER_STOP_PLAY", callbackList->opId));
                    f_player_stopPlay = callbackList->callback;
                }
                break;
                case APPMGR_CB_PLAYER_SET_POSITION:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_PLAYER_SET_POSITION", callbackList->opId));
                    f_player_setPosition = callbackList->callback;
                }
                break;
                case APPMGR_CB_PLAYER_SET_SPEED:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_PLAYER_SET_SPEED", callbackList->opId));
                    f_player_setSpeed = callbackList->callback;
                }
                break;
                case APPMGR_CB_PLAYER_GET_POSITION:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_PLAYER_GET_POSITION", callbackList->opId));
                    f_player_getPosition = callbackList->callback;
                }
                case APPMGR_CB_PLAYER_GET_DURATION:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_PLAYER_GET_DURATION", callbackList->opId));
                    f_player_getDuration = callbackList->callback;
                }
                break;
                case APPMGR_CB_PLAYER_GET_SPEED:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_PLAYER_GET_SPEED", callbackList->opId));
                    f_player_getSpeed = callbackList->callback;
                }
                break;
                case APPMGR_CB_PLAYER_GET_PLAYER_STREAM_STATUS:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_PLAYER_GET_PLAYER_STREAM_STATUS", callbackList->opId));
                    f_player_getPlayerStreamStatus = callbackList->callback;
                }
                break;
                case APPMGR_CB_PLAYER_GET_ERRORGROUP_CODE:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_PLAYER_GET_ERRORGROUP_CODE", callbackList->opId));
                    f_media_player_geterror_groupcode = callbackList->callback;
                }
                break;
                case APPMGR_CB_PLAYER_UPDATE_PLAYBACK_INFO:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_PLAYER_UPDATE_PLAYBACK_INFO", callbackList->opId));
                    f_player_updatePlaybackInfo = callbackList->callback;
                }
                break;
                case APPMGR_CB_PLAYER_SET_PLAYER_PARAMETERS:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_PLAYER_SET_PLAYER_PARAMETERS", callbackList->opId));
                    f_player_setPlayerSessionParameters = callbackList->callback;
                }
                break;

                case APPMGR_CB_SET_TIMER:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_SET_TIMER", callbackList->opId));
                    f_set_timer = callbackList->callback;
                }
                break;
                case APPMGR_CB_CLEAR_TIMER:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_CLEAR_TIMER", callbackList->opId));
                    f_clear_timer = callbackList->callback;
                }
                break;
                case APPMGR_CB_RP_REGISTER_NOTIFICATION:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_RP_REGISTER_NOTIFICATION", callbackList->opId));
                    f_rp_register_notification = callbackList->callback;

                }
                break;

                case APPMGR_CB_RP_UNREGISTER_NOTIFICATION:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_RP_UNREGISTER_NOTIFICATION", callbackList->opId));
                    f_rp_unregister_notification = callbackList->callback;
                }
                break;

                case APPMGR_CB_SET_NWF_PLB_DELIVERY_DESCRIPTOR:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_SET_NWF_PLB_DELIVERY_DESCRIPTOR", callbackList->opId));
                    f_set_nwf_plb_delivery_parameters = callbackList->callback;
                }
                break;

                case APPMGR_CB_CLEAR_NWF_PLB_DELIVERY_DESCRIPTOR:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_CLEAR_NWF_PLB_DELIVERY_DESCRIPTOR", callbackList->opId));
                    f_clear_nwf_plb_delivery_parameters = callbackList->callback;
                }
                break;

                case APPMGR_CB_SET_SUBTITLE_ENABLE_STATE:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_SET_SUBTITLE_ENABLE_STATE", callbackList->opId));
                    f_set_subtitle_state = callbackList->callback;
                }
                break;

#ifdef FEATURE_METADATA_IMAGE_CACHING
                case APPMGR_CB_MDM_DESTROY_IMAGE_CONTENT_REQUEST:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_MDM_DESTROY_IMAGE_CONTENT_REQUEST", callbackList->opId));
                    f_destroy_image_content_request = callbackList->callback;
                }
                break;
#endif /*FEATURE_METADATA_IMAGE_CACHING*/

                case APPMGR_CB_GET_RETURNPATH_AVAILABILITY:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_GET_RETURNPATH_AVAILABILITY", callbackList->opId));
                    f_returnpath_availability = callbackList->callback;
                }
                break;

                case APPMGR_CB_RESET_MUTE_ON_APP_EXIT:
                {
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_RESET_MUTE_ON_APP_EXIT", callbackList->opId));
                    f_reset_mute_on_app_exit = callbackList->callback;
                }
                break;

	case APPMGR_CB_IS_ADVANCEDENGINE_ENABLED:
	{
	    APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_IS_ADVANCEDENGINE_ENABLED", callbackList->opId));
	    f_is_advancedengine_enabled = callbackList->callback;
	}
	break;

#ifdef FEATURE_APPSTORE
    case APPMGR_CB_APPSTORE_PAITXMLVER_LINKAGE_DESCRIPTOR:
    {
           APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_APPSTORE_PAITXMLVER_LINKAGE_DESCRIPTOR", callbackList->opId));
           f_appStore_paitVerFromLinkageDes = callbackList->callback;
    }
    break;
    case APPMGR_CB_GET_PAIT_PROFILE_ID:
    {
           APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_GET_PAIT_PROFILE_ID", callbackList->opId));
           f_appStore_paitProfileID = callbackList->callback;
    }
    break;
#endif
#if (defined FEATURE_MULTIPLE_SURFACE_PLANES || defined FEATURE_MULTIPLE_SURFACE_CANVAS)
				case APPMGR_CB_REQUEST_CREATE_OSD:
				{
					APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_REQUEST_CREATE_OSD", callbackList->opId));
					f_create_osd = callbackList->callback;
					break;
				}
				case APPMGR_CB_REQUEST_DESTROY_OSD:
				{
					APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_REQUEST_DESTROY_OSD", callbackList->opId));
					f_destroy_osd = callbackList->callback;
					break;
				}
#endif
                default:
                {
                    /* interface is not defined or not registered */
                    APPMGR_DBG(("APPMGRRegisterCallbacks -> unsupported Interface = 0x%x", callbackList->opId));
                    ret = FEATURE_NOT_SUPPORTED;
                }
                break;
                }/* End switch */
                callbackList++;
            }
        }while (callbackList->opId != APPMGR_CB_TERMINATOR);
    }


    APPMGR_DBG(("APPMGRRegisterCallbacks -> ret = %d", ret));

    APPMGR_EXIT_DBG((" APPMGRRegisterCallbacks "));

    return ret;
}

/*****************************************************************************
*
* Function Name :   APPMGRInvokeOperation
* Description   :   API to use new interfaces. See STA-15906.
*
* Returns       :   STATUS
*
*
*****************************************************************************/
STATUS APPMGRInvokeOperation(ULONG opId, void *data)
{
    STATUS                  ret = FEATURE_NOT_SUPPORTED;
    APPMGR_CALLBACK_FN      fnPtr = NULL;

    APPMGR_ENTRY_DBG((" APPMGRInvokeOperation "));

    switch(opId)
    {
    case APPMGR_CB_IXTV_GET_SUPPORTED_SPEEDS:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IXTV_GET_SUPPORTED_SPEEDS", opId));
            fnPtr = f_iXTV_getSupported_Speed;

        }
        break;
    case APPMGR_CB_IXTV_SETSPEED:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IXTV_SETSPEED", opId));
            fnPtr = f_iXTV_setSpeed;
        }
        break;

    case APPMGR_CB_OVERLAY_EXIT:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x, APPMGR_CB_OVERLAY_EXIT", opId));
            fnPtr = f_on_overlay_exit;
        }
        break;
    case APPMGR_CB_IXTV_GETSPEED:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IXTV_GETSPEED", opId));
            fnPtr = f_iXTV_getSpeed;
        }
        break;
    case APPMGR_CB_IXTV_SETPOSITION:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IXTV_SETPOSITION", opId));
            fnPtr = f_iXTV_setPosition;
        }
        break;
    case APPMGR_CB_IXTV_GETPOSITION:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IXTV_GETPOSITION", opId));
            fnPtr = f_iXTV_getPosition;
        }
        break;
    case APPMGR_CB_IXTV_GETDURATION:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IXTV_GETSPEED", opId));
            fnPtr = f_iXTV_getDuration;
        }
        break;
    case APPMGR_CB_IXTV_NOTYFY_EOF:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IXTV_EOF", opId));
            fnPtr = f_iXTV_notifyEOF;
        }
        break;
    case APPMGR_CB_IXTV_NOTIFY_BOF:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IXTV_BOF", opId));
            fnPtr = f_iXTV_notifyBOF;
        }
        break;
    case APPMGR_CB_IXTV_NOTIFY_SPEED:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IXTV_EOF", opId));
            fnPtr = f_iXTV_notifySpeed;
        }
        break;
    case APPMGR_CB_IXTV_NOTYFY_POSITION:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IXTV_BOF", opId));
            fnPtr = f_iXTV_notifyPosition;
        }
        break;
    case APPMGR_CB_IXTV_STOP:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IXTV_STOP", opId));
            fnPtr = f_iXTV_stop;
        }
        break;
    case APPMGR_CB_XTREAMPLAY_ENABLEFRAMETICKS:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_XTREAMPLAY_ENABLEFRAMETICKS", opId));
            fnPtr = f_xtreamplay_enableFrameTicks;
        }
        break;
    case APPMGR_CB_XTREAMPLAY_FRAMETICKRECEIVED:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_XTREAMPLAY_FRAMETICKRECEIVED", opId));
            fnPtr = f_xtreamplay_frameTickReceived;
        }
        break;
    case APPMGR_CB_BOOK_SIGNALITVREMINDER:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_BOOK_SIGNALITVREMINDER", opId));
            fnPtr = f_book_signalReminder;
        }
        break;

    case APPMGR_CB_BOOK_ENABLEREMINDERS:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_BOOK_ENABLEREMINDERS", opId));
            fnPtr = f_book_enableReminders;
        }
        break;

    case APPMGR_CB_BOOK_ACCEPTREMINDER:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_BOOK_ACCEPTREMINDER", opId));
            fnPtr = f_book_acceptReminder;
        }
        break;
    case APPMGR_CB_IPPLAYER_CREATE_PLAYER:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IPPLAYER_CREATE_PLAYER", opId));
            fnPtr = f_ipplayer_createPlayer;
        }
        break;
    case APPMGR_CB_IPPLAYER_DESTROY_PLAYER:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IPPLAYER_DESTROY_PLAYER", opId));
            fnPtr = f_ipplayer_destroyPlayer;
        }
        break;
    case APPMGR_CB_IPPLAYER_CREATE_PLAYER_SESSION:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IPPLAYER_CREATE_PLAYER_SESSION", opId));
            fnPtr = f_ipplayer_createPlayerSession;
        }
        break;
    case APPMGR_CB_START_PLAYER_SESSION:
        {
            fnPtr = f_ipplayer_startPlayerSession;
        }
        break;
    case APPMGR_CB_IPPLAYER_DESTROY_PLAYER_SESSION:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IPPLAYER_DESTROY_PLAYER_SESSION", opId));
            fnPtr = f_ipplayer_destroyPlayerSession;
        }
        break;
    case APPMGR_CB_IPPLAYER_START_PLAY:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IPPLAYER_START_PLAY", opId));
            fnPtr = f_ipplayer_startPlay;
        }
        break;
    case APPMGR_CB_IPPLAYER_STOP_PLAY:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IPPLAYER_STOP_PLAY", opId));
            fnPtr = f_ipplayer_stopPlay;
        }
        break;
    case APPMGR_CB_IPPLAYER_SET_POSITION:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IPPLAYER_SET_POSITION", opId));
            fnPtr = f_ipplayer_setPosition;
        }
        break;
    case APPMGR_CB_IPPLAYER_SET_SPEED:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IPPLAYER_SET_SPEED", opId));
            fnPtr = f_ipplayer_setSpeed;
        }
        break;
    case APPMGR_CB_IPPLAYER_GET_POSITION:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IPPLAYER_GET_POSITION", opId));
            fnPtr = f_ipplayer_getPosition;
        }
        break;
    case APPMGR_CB_IPPLAYER_GET_SPEED:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IPPLAYER_GET_SPEED", opId));
            fnPtr = f_ipplayer_getSpeed;
        }
        break;
    case APPMGR_CB_IPPLAYER_GET_PLAYER_STREAM_STATUS:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IPPLAYER_GET_PLAYER_STREAM_STATUS", opId));
            fnPtr = f_ipplayer_getPlayerStreamStatus;
        }
        break;
    case APPMGR_CB_IPPLAYER_GET_PLAYER_ERROR:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IPPLAYER_GET_PLAYER_ERROR", opId));
            fnPtr = f_ipplayer_getPlayerError;
        }
        break;
    case APPMGR_CB_IPPLAYER_GET_CATALOGUE:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IPPLAYER_GET_CATALOGUE", opId));
            fnPtr = f_ipplayer_getCatalogue;
        }
        break;
    case APPMGR_CB_IPPLAYER_GET_SYNOPSIS:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IPPLAYER_GET_SYNOPSIS", opId));
            fnPtr = f_ipplayer_getSynopsis;
        }
        break;
    case APPMGR_CB_IPPLAYER_GET_FECM:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IPPLAYER_GET_FECM", opId));
            fnPtr = f_ipplayer_getFECM;
        }
        break;
    case APPMGR_CB_IPPLAYER_GET_ASSETID:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IPPLAYER_GET_ASSETID", opId));
            fnPtr = f_ipplayer_getAssetID;
        }
        break;
    case APPMGR_CB_UPDATE_BMAIL_STATUS:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_UPDATE_BMAIL_STATUS", opId));
            fnPtr = f_bmail_update_status;
        }
        break;
    case APPMGR_CB_UPDATE_USER_MUTE_STATUS:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_UPDATE_USER_MUTE_STATUS", opId));
            fnPtr = f_update_user_mute_status;
        }
        break;
    case APPMGR_CB_IPPLAYER_GET_EXTENDED_EVENT_INFO:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IPPLAYER_GET_EXTENDED_EVENT_INFO", opId));
            fnPtr = f_ipplayer_getExtendedEventInfo;
        }
        break;
    case APPMGR_CB_IPPLAYER_GET_PROGRAM_GROUP_LIST:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IPPLAYER_GET_PROGRAM_GROUP_LIST", opId));
           /*NDS_Debug("In side APPMGRRegisterCallbacks  APPMGR_CB_IPPLAYER_GET_PROGRAM_GROUP_LIST");*/
           fnPtr = f_ipplayer_getProgramGrouplist;
        }
        break;
    case APPMGR_CB_IPPLAYER_GET_PROGRAM_EVENT_LIST:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IPPLAYER_GET_PROGRAM_EVENT_LIST", opId));
          /*CoreDebug("In side APPMGRInvokeOperation  APPMGR_CB_IPPLAYER_GET_PROGRAM_EVENT_LIST");*/
          fnPtr = f_ipplayer_getProgramEventList;
        }
        break;
    case APPMGR_CB_REQUEST_RECREATE_OSD:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_REQUEST_RECREATE_OSD", opId));
            fnPtr = f_request_recreate_osd;
        }
        break;

    case APPMGR_CB_GET_VIDEO_RESOLUTION:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_GET_VIDEO_RESOLUTION", opId));
            fnPtr = f_get_current_video_resolution;
        }
        break;
    case APPMGR_CB_RETURNPATH:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_RETURNPATH", opId));
            fnPtr = f_returnpath;
        }
        break;

    case APPMGR_CB_READ_RESOURCE:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_READ_RESOURCE", opId));
            fnPtr = f_read_resource;
        }
        break;
    case APPMGR_CB_RES_ACQUISITION_STATUS:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_RES_ACQUISITION_STATUS", opId));
            fnPtr = f_notify_resource_acquisition;
        }
        break;
    case APPMGR_CB_SET_APP_TYPE:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_SET_APP_TYPE", opId));
            fnPtr = f_set_app_type;
        }
        break;
    case APPMGR_CB_JEPG_SHUTDOWN:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_JEPG_SHUTDOWN", opId));
            fnPtr = f_jepg_shutdown;
        }
        break;
    case APPMGR_GET_PTS_PCR:
       {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_GET_PTS_PCR", opId));
            fnPtr = f_lastptspcr;
       }
       break;
    case APPMGR_CB_CABLEPLAYER_GET_EVENT_REF:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_CABLEPLAYER_GET_EVENT_REF", opId));
            fnPtr = f_cableplayer_get_event_ref;
        }
        break;
    case APPMGR_CB_CABLEPLAYER_GET_TUNING_PARAMS:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_CABLEPLAYER_GET_TUNING_PARAMS", opId));
            fnPtr = f_cableplayer_get_tuning_params;
        }
        break;
    case APPMGR_CB_CABLEPLAYER_GET_DELIVERY_PARAMS:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_CABLEPLAYER_GET_DELIVERY_PARAMS", opId));
            fnPtr = f_cableplayer_get_delivery_params;
        }
        break;
    case APPMGR_CB_CABLEPLAYER_GET_VOD_SERVER_URL:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_CABLEPLAYER_GET_VOD_SERVER_URL", opId));
            fnPtr = f_cableplayer_get_vod_server_url;
        }
        break;
    case APPMGR_CB_CABLEPLAYER_GET_ASSET_FLAGS:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_CABLEPLAYER_GET_ASSET_FLAGS", opId));
            fnPtr = f_cableplayer_get_asset_flag;
        }
        break;

    case APPMGR_CB_CABLEPLAYER_GET_TSTV_WINDOW:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_CABLEPLAYER_GET_TSTV_WINDOW", opId));
            fnPtr = f_cableplayer_get_TSTV_window;
        }
        break;
    case APPMGR_CB_CABLEPLAYER_IS_CABLE_VOD_SUPPORTED:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_CABLEPLAYER_IS_CABLE_VOD_SUPPORTED", opId));
            fnPtr = f_cableplayer_cable_vod_support;
        }
        break;
    case APPMGR_CB_CABLEPLAYER_GET_NIT_CABLE_VOD_OTHER_NW_ID:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_CABLEPLAYER_GET_NIT_CABLE_VOD_OTHER_NW_ID", opId));
            fnPtr = f_cableplayer_cable_vod_nit_other_nw_id;
        }
        break;
    case APPMGR_CB_VOD_IS_TSID_SUPPORTED_FROM_SRM:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_VOD_IS_TSID_SUPPORTED_FROM_SRM", opId));
            fnPtr = f_cable_vod_is_tsid_supported_from_srm;
        }
        break;
     case APPMGR_CB_RESET_LAST_SGD_NIT_VERSION:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_RESET_LAST_SGD_NIT_NERSION", opId));
            fnPtr = f_reset_last_sgd_nit_version;
        }
        break;
    case APPMGR_CB_GET_VOD_PLAYER_TYPE:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_GET_VOD_PLAYER_TYPE", opId));
            fnPtr = f_cableplayer_get_player_type;
        }
        break;
    case APPMGR_CB_CABLEPLAYER_REG_SUPPLEMENTARY_SEC:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_CABLEPLAYER_REG_SUPPLEMENTARY_SEC", opId));
            fnPtr = f_cableplayer_reg_supplementary_sec;
        }
        break;
    case APPMGR_CB_CABLEVOD_GET_VOD_GROUP_ID:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_CABLEVOD_GET_VOD_GROUP_ID", opId));
            fnPtr = f_cablevod_get_group_id;
        }
        break;
    case APPMGR_CB_CABLEVOD_GET_VOD_GROUP_ID_EX:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_CABLEVOD_GET_VOD_GROUP_ID_EX", opId));
            fnPtr = f_cablevod_get_group_id_ex;
        }
        break;

    case APPMGR_CB_GET_SGD_FROM_VOD_BARKER_TSID:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_GET_SGD_FROM_VOD_BARKER_TSID", opId));
            fnPtr = f_cablevod_get_gid_from_ts_id;
        }
        break;

    case APPMGR_CB_VOD2PLAYER_CREATE_PLAYER_SESSION:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_VOD2PLAYER_CREATE_PLAYER_SESSION", opId));
            fnPtr = f_vod2_createPlayerSession;
        }
        break;

    case APPMGR_CB_CREATE_PLAYER_SESSION_EX:
        {
            fnPtr = f_get_player_create_session_ex;
        }
        break;
    case APPMGR_CB_SET_PLAYER_PARAMETERS:
        {
            fnPtr = f_set_player_session_parameters;
        }
        break;
    case APPMGR_CB_GET_APP_FDR:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_GET_APP_FDR", opId));
            fnPtr = f_get_app_fdr;
        }
        break;

 #ifdef FEATURE_MCHAI_DEBUGGER
case APPMGR_CB_GET_APP_RHE:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_GET_APP_RHE", opId));
            fnPtr = f_get_app_rhe;
        }
        break;
#endif

    case APPMGR_CB_IMAGE_RUNNING_FROM_RAM:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IMAGE_RUNNING_FROM_RAM", opId));
            fnPtr = f_image_running_from_ram;
        }
        break;
    case APPMGR_CB_LOW_BATTERY_HANDLER:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_LOW_BATTERY_HANDLER", opId));
            fnPtr = f_low_battery_handler;
        }
        break;
    case APPMGR_CB_GET_BATTERY_STATUS:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_GET_BATTERY_STATUS", opId));
            fnPtr = f_get_battery_status;
        }
        break;
     case APPMGR_CB_GET_CA_SYSTEM_ID:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_GET_CA_SYSTEM_ID", opId));
            fnPtr = f_get_ca_system_id;
        }
        break;
    case APPMGR_CB_HASHFILE_INVALID:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_HASHFILE_INVALID", opId));
            fnPtr = f_hashfile_invalid ;
        }
        break;
    case APPMGR_CB_GET_CONTENT_IDENTIFIER:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_GET_CONTENT_IDENTIFIER", opId));
            fnPtr = f_get_content_identifier;
        }
        break;
    case APPMGR_CB_GET_USER_PREF_DISPLAY_RESOLUTION:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_GET_USER_PREF_DISPLAY_RESOLUTION", opId));
            fnPtr = f_get_user_pref_display_resolution;
        }
        break;
    case APPMGR_CB_SET_VOD_SNMP_INFO:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_SET_VOD_SNMP_INFO", opId));
            fnPtr = f_set_vod_snmp_info;
        }
        break;
    case APPMGR_CB_GET_CLIENT_APP_FDR_NAME:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_GET_CLIENT_APP_FDR_NAME", opId));
            fnPtr = f_get_app_name;
        }
        break;

#ifdef FEATURE_OVERLAY_APP
    case APPMGR_CB_LAUNCH_OVERLAY_APPLICATION:
        {
            APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_LAUNCH_OVERLAY_APPLICATION", opId));
            fnPtr = f_launch_ovelay_application;
            break;
        }

    case APPMGR_CB_NOTIFY_APP_MESSAGE:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_NOTIFY_APP_MESSAGE", opId));
            fnPtr = f_notify_app_message;
            break;
        }

#endif /* FEATURE_OVERLAY_APP */

#ifdef FEATURE_ENHANCED_KEY_HANDLING
    case APPMGR_CB_SET_KEY_EVENT_MODE:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_SET_KEY_EVENT_MODE", opId));
            fnPtr = f_set_key_event_mode;
        }
        break;
#endif /* FEATURE_ENHANCED_KEY_HANDLING */
    case APPMGR_CB_IPPLAYER_GET_ERRORGROUP_CODE:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IPPLAYER_GET_ERRORGROUP_CODE", opId));
            fnPtr = f_player_geterror_groupcode;
        }
        break;

    case APPMGR_CB_SET_SW_DWLD_STATE:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x, APPMGR_CB_SET_SW_DWLD_STATE", opId));
            fnPtr = f_set_swdwld_state;
        }
        break;

    case APPMGR_CB_IS_SW_DWLD_INFO_PENDING:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x, APPMGR_CB_IS_SW_DWLD_INFO_PENDING", opId));
            fnPtr = f_is_swdwld_pending;
        }
        break;

        case APPMGR_CB_GET_SW_DWLD_INFO:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x, APPMGR_CB_GET_SW_DWLD_INFO", opId));
            fnPtr = f_get_swdwld_info;
        }
        break;

    case APPMGR_CB_SET_SW_DWLD_LISTENER_CALLBACK:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x, APPMGR_CB_SET_SW_DWLD_LISTENER_CALLBACK", opId));
            fnPtr = f_set_listener_callback;
        }
        break;
    case APPMGR_CB_GET_APPLICATION_TYPE:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_GET_APPLICATION_TYPE", opId));
            fnPtr = f_get_application_type;
        }
        break;

#ifdef FEATURE_LONG_REPEAT_KEY_SUPPORT
    case APPMGR_CB_START_TIMER:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_START_TIMER", opId));
            fnPtr = f_start_timer;
        }
        break;

    case APPMGR_CB_STOP_TIMER:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_STOP_TIMER", opId));
            fnPtr = f_stop_timer;
        }
        break;

    case APPMGR_CB_GET_NUM_ENHANCED_KEY:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_GET_NUM_ENHANCED_KEY", opId));
            fnPtr = f_get_num_enhanced_key;
        }
        break;

    case APPMGR_CB_GET_ENHANCED_KEY_INFO:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_GET_ENHANCED_KEY_INFO", opId));
            fnPtr = f_get_enhanced_key_info;
        }
        break;

    case APPMGR_CB_GET_ENHANCED_KEY_DURATION:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_GET_ENHANCED_KEY_DURATION", opId));
            fnPtr = f_get_enhanced_key_duration;
        }
        break;

    case APPMGR_CB_GET_LEGACY_IAPP_KEY_HANDLING_INFO:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_GET_LEGACY_IAPP_KEY_HANDLING_INFO", opId));
            fnPtr = f_get_legacy_iapp_key_handlign_info;
        }
     break;
#endif  /*FEATURE_LONG_REPEAT_KEY_SUPPORT*/

#if (defined FEATURE_LONG_REPEAT_KEY_SUPPORT || defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR)
    case APPMGR_CB_HANDLE_ENHANCED_KEY_PRESS:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_HANDLE_ENHANCED_KEY_PRESS", opId));
            fnPtr = f_handle_enhanced_key_press;
        }
    break;

    case APPMGR_CB_GET_ENHANCED_KEY_CONFIG:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_GET_ENHANCED_KEY_CONFIG", opId));
            fnPtr = f_get_enhanced_key_config;
        }
     break;
#endif /* FEATURE_LONG_REPEAT_KEY_SUPPORT || FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR */

    case APPMGR_CB_NVRAM_GET_SCREENSAVER_SETTINGS:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_NVRAM_GET_SCREENSAVER_SETTINGS", opId));
            fnPtr = f_nvram_get_screensaver_settings;
        }
        break;

#ifdef FEATURE_AUTO_STANDBY
    case APPMGR_CB_AUTOSTANDBY_ACTION_ON_KEY_PRESSED:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_AUTOSTANDBY_ACTION_ON_KEY_PRESSED", opId));
            fnPtr = f_action_on_key_pressed;
        }
        break;
#endif /* FEATURE_AUTO_STANDBY */

    case APPMGR_CB_LEDDISPLAY_SHOWSTRING:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_LEDDISPLAY_SHOWSTRING", opId));
            fnPtr = f_leddisplay_showstring;
        }
        break;

    case APPMGR_CB_LEDDISPLAY_CLEAR:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_LEDDISPLAY_CLEAR", opId));
            fnPtr = f_leddisplay_clear;
        }
        break;
    case APPMGR_CB_LEDDISPLAY_INIT:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_LEDDISPLAY_INIT", opId));
            fnPtr = f_leddisplay_init;
        }
        break;

    case APPMGR_CB_PROPAGATE_SYSTEM_EVENT_INFO:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_GET_ENHANCED_KEY_DURATION", opId));
            fnPtr = f_propagate_system_event_info;
        }
        break;


    case APPMGR_CB_RP_REGISTER_NOTIFICATION:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_RP_REGISTER_NOTIFICATION", opId));
            fnPtr = f_rp_register_notification;

        }
        break;

    case APPMGR_CB_RP_UNREGISTER_NOTIFICATION:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_RP_UNREGISTER_NOTIFICATION", opId));
            fnPtr = f_rp_unregister_notification;
        }
        break;
#ifndef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION

    case APPMGR_CB_IS_OVERLAY_APP_USE_OFF_SCREEN:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IS_OVERLAY_APP_USE_OFF_SCREEN", opId));
            fnPtr = f_is_overlay_app_use_off_screen_canvas;
        }
        break;
    case APPMGR_CB_CONFIGURE_PSTN:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_CONFIGURE_PSTN", opId));
            fnPtr = f_configurePSTN;
        }
        break;
		#endif /*FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION*/
    case APPMGR_CB_CONTROL_VIDEO_PLANE:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_CONTROL_VIDEO_PLANE", opId));
            fnPtr = f_control_video_plane;
        }
        break;

    case APPMGR_CB_REGISTER_ALARM_CLIENT:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_REGISTER_ALARM_CLIENT", opId));
            fnPtr = f_register_alarm_client;
        }
        break;

    case APPMGR_CB_SET_ALARM_CALL:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_SET_ALARM_CALL", opId));
            fnPtr = f_set_alarm_call;
        }
        break;

    case APPMGR_CB_PLAYER_CREATE_PLAYER:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_PLAYER_CREATE_PLAYER", opId));
            fnPtr = f_player_createPlayer;
        }
        break;

    case APPMGR_CB_PLAYER_DESTROY_PLAYER:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_PLAYER_DESTROY_PLAYER", opId));
            fnPtr = f_player_destroyPlayer;
        }
        break;

    case APPMGR_CB_CREATE_MEDIA_PLAYER_SESSION_EX:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_CREATE_MEDIA_PLAYER_SESSION_EX", opId));
            fnPtr = f_player_createPlayerSession_ex;
        }
        break;

    case APPMGR_CB_PLAYER_DESTROY_PLAYER_SESSION:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_PLAYER_DESTROY_PLAYER_SESSION", opId));
            fnPtr = f_player_destroyPlayerSession;
        }
        break;

    case APPMGR_CB_START_MEDIA_PLAYER_SESSION:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_START_MEDIA_PLAYER_SESSION", opId));
            fnPtr = f_player_startPlayerSession;
        }
        break;

    case APPMGR_CB_PLAYER_START_PLAY:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_PLAYER_START_PLAY", opId));
            fnPtr = f_player_startPlay;
        }
        break;

    case APPMGR_CB_PLAYER_STOP_PLAY:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_PLAYER_STOP_PLAY", opId));
            fnPtr = f_player_stopPlay;
        }
        break;

    case APPMGR_CB_PLAYER_SET_POSITION:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_PLAYER_SET_POSITION", opId));
            fnPtr = f_player_setPosition;
        }
        break;

    case APPMGR_CB_PLAYER_SET_SPEED:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_PLAYER_SET_SPEED", opId));
            fnPtr = f_player_setSpeed;
        }
        break;

    case APPMGR_CB_PLAYER_GET_POSITION:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_PLAYER_GET_POSITION", opId));
            fnPtr = f_player_getPosition;
        }
        break;

    case APPMGR_CB_PLAYER_GET_DURATION:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_PLAYER_GET_DURATION", opId));
            fnPtr = f_player_getDuration;
        }
        break;

    case APPMGR_CB_PLAYER_GET_SPEED:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_PLAYER_GET_SPEED", opId));
            fnPtr = f_player_getSpeed;
        }
        break;

    case APPMGR_CB_PLAYER_GET_PLAYER_STREAM_STATUS:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_PLAYER_GET_PLAYER_STREAM_STATUS", opId));
            fnPtr = f_player_getPlayerStreamStatus;
        }
        break;

    case APPMGR_CB_PLAYER_GET_ERRORGROUP_CODE:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_PLAYER_GET_ERRORGROUP_CODE", opId));
            fnPtr = f_media_player_geterror_groupcode;
        }
        break;

    case APPMGR_CB_PLAYER_UPDATE_PLAYBACK_INFO:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_PLAYER_UPDATE_PLAYBACK_INFO", opId));
            fnPtr = f_player_updatePlaybackInfo;
        }
        break;

    case APPMGR_CB_PLAYER_SET_PLAYER_PARAMETERS:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_PLAYER_SET_PLAYER_PARAMETERS", opId));
            fnPtr = f_player_setPlayerSessionParameters;
        }
        break;

    case APPMGR_CB_SET_NWF_PLB_DELIVERY_DESCRIPTOR:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_SET_NWF_PLB_DELIVERY_DESCRIPTOR", opId));
            fnPtr = f_set_nwf_plb_delivery_parameters;
        }
        break;

    case APPMGR_CB_CLEAR_NWF_PLB_DELIVERY_DESCRIPTOR:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_CLEAR_NWF_PLB_DELIVERY_DESCRIPTOR", opId));
            fnPtr = f_clear_nwf_plb_delivery_parameters;
        }
        break;

    case APPMGR_CB_SET_SUBTITLE_ENABLE_STATE:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_SET_SUBTITLE_ENABLE_STATE", opId));
            fnPtr = f_set_subtitle_state;
        }
        break;
#if (defined FEATURE_MULTIPLE_SURFACE_PLANES || defined FEATURE_MULTIPLE_SURFACE_CANVAS)
		case APPMGR_CB_REQUEST_CREATE_OSD:
		{
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_REQUEST_CREATE_OSD", opId));
			fnPtr = f_create_osd;
			break;
		}
		case APPMGR_CB_REQUEST_DESTROY_OSD:
		{
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_REQUEST_DESTROY_OSD", opId));
			fnPtr = f_destroy_osd;
			break;
		}
#endif 
	case APPMGR_CB_GET_RETURNPATH_AVAILABILITY:
	{
		APPMGR_DBG(("APPMGRRegisterCallbacks -> opId = 0x%x, APPMGR_CB_GET_RETURNPATH_AVAILABILITY", opId));
		fnPtr = f_returnpath_availability;
	}
	break;

    case APPMGR_CB_RESET_MUTE_ON_APP_EXIT:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_RESET_MUTE_ON_APP_EXIT", opId));
            fnPtr = f_reset_mute_on_app_exit;
        }
        break;

    case APPMGR_CB_SET_TIMER:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_SET_TIMER", opId));
            fnPtr = f_set_timer;
        }
        break;

    case APPMGR_CB_CLEAR_TIMER:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_CLEAR_TIMER", opId));
            fnPtr = f_clear_timer;
        }
        break;

#ifdef FEATURE_METADATA_IMAGE_CACHING
    case APPMGR_CB_MDM_DESTROY_IMAGE_CONTENT_REQUEST:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_MDM_DESTROY_IMAGE_CONTENT_REQUEST", opId));
            fnPtr = f_destroy_image_content_request;
        }
        break;
#endif /*FEATURE_METADATA_IMAGE_CACHING*/

    case APPMGR_CB_IS_ADVANCEDENGINE_ENABLED:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_IS_ADVANCEDENGINE_ENABLED", opId));
            fnPtr = f_is_advancedengine_enabled;
        }
        break;
		
#ifdef FEATURE_APPSTORE
    case APPMGR_CB_APPSTORE_PAITXMLVER_LINKAGE_DESCRIPTOR:
        {
            APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_APPSTORE_PAITXMLVER_LINKAGE_DESCRIPTOR", opId));
            fnPtr = f_appStore_paitVerFromLinkageDes;
        }
        break;
    case APPMGR_CB_GET_PAIT_PROFILE_ID:
    {
           APPMGR_DBG(("APPMGRInvokeOperation -> opId = 0x%x , APPMGR_CB_GET_PAIT_PROFILE_ID", opId));
           fnPtr = f_appStore_paitProfileID;
    }
    break;
#endif

    default:
        {
            fnPtr = NULL;
        }
        break;
    }/* End switch */

    if (fnPtr != NULL)
    {
        APPMGR_DBG(("APPMGRInvokeOperation -> calling the registered callback , fnPtr = 0x%x, opId = 0x%x, data = 0x%x", fnPtr, opId, data));

        ret = fnPtr(opId, data);
    }
    else
    {
        /* interface is not defined or not registered */
        APPMGR_DBG(("APPMGRInvokeOperation -> unsupported Interface, opId = 0x%x", opId));
    }

    APPMGR_DBG(("APPMGRInvokeOperation -> ret = %d", ret));

    APPMGR_EXIT_DBG((" APPMGRInvokeOperation "));

    return ret;
}

/*****************************************************************************
*
* Function Name :   APPMGRGetISO639Language
* Description   :   Obtain the ISO639 language code for the application language
*                   (e.g. "eng", "chi").
*                   Called by iTV Engine
*
* Parameters    :   OUT : iso639Language - Pointer to ISO639 language struct
*
* Returns       :   OK
*
*****************************************************************************/
STATUS APPMGRGetISO639Language (ISO639 *iso639_language)
{
    STATUS status = ERROR;
    LOCK_APPMGR_MUTEX;
    APPMGR_ENTRY_DBG((" APPMGRGetISO639Language "));

    if (iso639_language != NULL)
    {
        memcpy (iso639_language, &fISO639Language, sizeof(ISO639));
        status = OK;
    }

    APPMGR_DBG(("APPMGRGetISO639Language -> status = %d, iso639_language.lang[0] = %ld , iso639_language.lang[1] = %ld , iso639_language.lang[2] = %ld ",
                status, iso639_language->lang[0], iso639_language->lang[1], iso639_language->lang[2]));

    APPMGR_EXIT_DBG((" APPMGRGetISO639Language "));
    UNLOCK_APPMGR_MUTEX;

    return status;
}

/*****************************************************************************
*
* Function Name :   APPMGRSetISO639Language
* Description   :   Set the ISO639 language currently in use by the IPG.
*                   Called by IPG
*
* Parameters    :   IN : iso639_language - Pointer to ISO639 language struct
*
* Returns       :   OK
*
*****************************************************************************/
STATUS APPMGRSetISO639Language (ISO639 *iso639_language)
{
    STATUS status = ERROR;
    APPMGR_ENTRY_DBG((" APPMGRSetISO639Language "));

    if (iso639_language != NULL)
    {
        memcpy (&fISO639Language, iso639_language, sizeof(ISO639));
        status = OK;
    }

    APPMGR_DBG(("APPMGRSetISO639Language -> status = %d, iso639_language->lang[0] = %ld , iso639_language->lang[1] = %ld , iso639_language->lang[2] = %ld ",
                status, iso639_language->lang[0], iso639_language->lang[1], iso639_language->lang[2]));


    APPMGR_EXIT_DBG((" APPMGRSetISO639Language "));
    return status;
}

#ifdef FEATURE_APPLICATION_SIGNING

/******************************************************************************
*Function Name :   APPMGRSetHashfileConfiguration
*
* Description   :   Should be called by EPG on startup.
*                    Configures whether Application signing is enabled or not.
*                   Sets a boolean variable hashfie_required. If this is set to TRUE,
*                    before loading any application, the presence of the hashfile will be checked and validated.
*                    If this is set to FALSE, if a hashfile is availbel it will be validated, if not,
*                    loading will continue without any validation.
*
* Argumants     :   hashfile_required - FALSE allow the application to load even if hashfile not present
*                   - TRUE  hashfile must be present and verified before loading an application.
*                    defualt value is FALSE, to enable legacy boxes to continue as usual.
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRSetHashfileConfiguration(BOOLEAN hashfile_required)
{
    STATUS status = OK;
    APPMGR_ENTRY_DBG((" APPMGRSetHashfileConfiguration "));

    fHashfileRequired = hashfile_required;

    APPMGR_EXIT_DBG((" APPMGRSetHashfileConfiguration "));

    return status;
}

/*****************************************************************************
*
* Function Name :   APPMGRGetHashfileConfiguration
*
* Description   :   Should be called by HTMLEngine/VMEngine to check
*                    if hashfile is required to be present and valid in order to allow an
*                    application to load.
*
* Argumants     :   BOOLEAN *hashfile_required - FALSE allow the application to load even if hashfile not present
*                   - TRUE  hashfile must be present and verified before loading an application.
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRGetHashfileConfiguration(BOOLEAN *hashfile_required)
{
    STATUS status = OK;

    APPMGR_ENTRY_DBG((" APPMGRGetHashfileConfiguration "));
    if (!hashfile_required)
    {
        status = ERROR;
    }
    else
    {
        *hashfile_required = fHashfileRequired;

    }
    APPMGR_DBG(("APPMGRGetHashfileConfiguration -> status = %d, fHashfileRequired = %d",
                status, fHashfileRequired));

    APPMGR_EXIT_DBG((" APPMGRGetHashfileConfiguration "));
    return status;
}

/*****************************************************************************
*
* Function Name :   APPMGRSetApplicationSigningAction
*
* Description   :   Should be called by HTMLEngine/VMEngine/AppEngine to set
*                    the next action to do.
*
*
* Argumants     :   int appSignAction
*
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRSetApplicationSigningAction(APPSIGN_ACTION appSignAction)
{
  STATUS status = OK;
  APPMGR_ENTRY_DBG((" APPMGRSetApplicationSigningAction "));

  giTV_action = appSignAction;

  APPMGR_DBG(("APPMGRSetApplicationSigningAction -> appSignAction = %d", appSignAction));

  APPMGR_EXIT_DBG((" APPMGRSetApplicationSigningAction "));

  return status;
}


/*****************************************************************************
*
* Function Name :   APPMGRGetApplicationSigningAction
*
* Description   :   Should be called by HTMLEngine/VMEngine/AppEngine to set
*                    the next action to do.
*
*
* Argumants     :   int *appSignAction
*
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRGetApplicationSigningAction(APPSIGN_ACTION *appSignAction)
{
    STATUS status = OK;
    APPMGR_ENTRY_DBG((" APPMGRGetApplicationSigningAction "));

    if(appSignAction == NULL)
    {
        status = ERROR;
    }
    else
    {
        *appSignAction = giTV_action;
    }

    APPMGR_DBG(("APPMGRGetApplicationSigningAction -> status = %d, appSignAction = %d", status, *appSignAction));

    APPMGR_EXIT_DBG((" APPMGRGetApplicationSigningAction "));
    return status;
}

#endif /*FEATURE_APPLICATION_SIGNING*/

/*****************************************************************************
*
* Function Name :   APPMGRKeepIFrameOnAppStart
*
* Description   :   Shall not clear the IFrame when an iApp is launched from
*                   within an EPG. Called by iPG during iApp launching.
*
* Argumants     :   IN: keepIFrame - IF TRUE then background shall not be
*                                    cleared.
*
* Returns       :   STATUS
*
*
*****************************************************************************/
STATUS APPMGRKeepIFrameOnAppStart(BOOLEAN keepIFrame)
{
    APPMGR_ENTRY_DBG((" APPMGRKeepIFrameOnAppStart "));

    gKeepIFrameOnAppStart = keepIFrame;

    APPMGR_EXIT_DBG((" APPMGRKeepIFrameOnAppStart "));
    return OK;
}

/*****************************************************************************
*
* Function Name :   APPMGRSetAutoBiDiProceeeing
*
* Description   :   This function enables Right to left automatic string
*                    conversion .(For Languages like Hebrew )
*
* Argumants     :   automatic - TRUE automatic conversion is enabled.
*                              - FALSE automatic conversion is not enabled.
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRSetAutoBiDiProceeeing(BOOLEAN automatic)
{
    APPMGR_ENTRY_DBG((" APPMGRSetAutoBiDiProceeeing "));

    f_stringAutoReverse = automatic;

    APPMGR_EXIT_DBG((" APPMGRSetAutoBiDiProceeeing "));

    return OK;
}

/*****************************************************************************
*
* Function Name :   APPMGRGetAutoBiDiProceeeing
*
* Description   :   This function returns whether Right to left automatic string
*                    conversion is enabled or not.(For Languages like Hebrew )
*
* Argumants     :   automatic - Boolean pointer to reflect the status
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRGetAutoBiDiProceeeing(BOOLEAN *automatic)
{
    APPMGR_ENTRY_DBG((" APPMGRGetAutoBiDiProceeeing "));

    *automatic = f_stringAutoReverse;

    APPMGR_EXIT_DBG((" APPMGRGetAutoBiDiProceeeing "));
    return OK;
}

/*****************************************************************************
*
* Function Name :   APPMGRSetInteractiveRunningStatus
*
* Description   :   iTV engine should notify core when an iApp is launched from
*                   within another iApp. This will enable core/casm to post any
*                   graphic object that was already being displayed.
*
*                   This method must be called from within interactive application
*                   only
					The function call will not have any effect if the FD FEATURE_NATIVE_FP 
					is enabled. May impact CC
*
* Argumants     :   running - FALSE an iApp is being shut down.
*                           - TRUE  is an iApp is being launched.
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRSetInteractiveRunningStatus(BOOLEAN running)
{
    APPMGR_ENTRY_DBG((" APPMGRSetInteractiveRunningStatus "));

    if(fInteractiveRunning != running)
    {
        fInteractiveRunning = running;

        APPMGR_DBG(("APPMGRSetInteractiveRunningStatus -> calling APISetCoreConfigParam(INTERACTIVE_APP_RUNNING), fInteractiveRunning = %d",
                fInteractiveRunning));

        APISetCoreConfigParam(INTERACTIVE_APP_RUNNING, (TAG)running);
    }
    else if(fInteractiveRunning && running)
    {

        APPMGR_DBG(("APPMGRSetInteractiveRunningStatus -> calling APISetCoreConfigParam(INTERACTIVE_APP_RUNNING), fInteractiveRunning = %d, running = %d ",
                    fInteractiveRunning, running));

        APISetCoreConfigParam(INTERACTIVE_APP_RUNNING, (TAG)FALSE);
        APISetCoreConfigParam(INTERACTIVE_APP_RUNNING, (TAG)TRUE);
    }

    APPMGR_EXIT_DBG((" APPMGRSetInteractiveRunningStatus "));
    return OK;
}

/** @brief An method to clear the interactive running status.
*/
void APPMGRClearInteractiveRunningStatus(void)
{
    APPMGR_ENTRY_DBG((" APPMGRClearInteractiveRunningStatus "));

    fInteractiveRunning = FALSE;

    APPMGR_EXIT_DBG((" APPMGRClearInteractiveRunningStatus "));
}

/*****************************************************************************
*
* Function Name :   APPMGRRestoreUserMuteStatusIfRequired
*
* Description   :   EPG may mute audio before launching the iApp. iTV engine
*                   should enable audio in this case.
*
*                   If the user had muted audio before the app was launched then
*                   audio should remain in muted state. Audio mute status needs
*                   to be restored when an iApp is launched.
*
*                   Restoring of user mute status must be avoided when an iApp
*                   launches another iApp. This function should be called from
*                   within th iTV engine components only.
*
* Argumants     :   None
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRRestoreUserMuteStatusIfRequired()
{
    APPMGR_ENTRY_DBG((" APPMGRRestoreUserMuteStatusIfRequired "));

    if(fUserMuteRequired)
    {
        fUserMuteRequired = FALSE;

        APPMGR_DBG(("APPMGRRestoreUserMuteStatusIfRequired -> calling APPMGRInvokeOperation(APPMGR_CB_UPDATE_USER_MUTE_STATUS)"));

        APPMGRInvokeOperation(APPMGR_CB_UPDATE_USER_MUTE_STATUS, NULL);
    }

    APPMGR_EXIT_DBG((" APPMGRRestoreUserMuteStatusIfRequired "));
    return OK;
}

/** @brief An method to set the user status maintained by App manager
*/
void APPMGRSetUserMuteStatus(BOOLEAN mute_status)
{
    APPMGR_ENTRY_DBG((" APPMGRSetUserMuteStatus "));

    fUserMuteRequired = mute_status;

    APPMGR_EXIT_DBG((" APPMGRSetUserMuteStatus "));

}
