/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Microchai VM
*  Task/Module Name    :  Startup code
*  File Name           :  startup.c
*  Author              :  James Wilson
*  Originated          :
*
*  Description         : Main entry routine for Microchai VM.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.57.1.4  $$Author:   latishg  $$Date:   Feb 22 2007 20:25:58  $
*
******************************************************************************/


#include <setjmp.h>

#include "type.h"
#include "api_ffs.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apiofs.h"
#include "apievent.h"
#include "apiinit.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiscrmn.h"
#include "appmgr.h"
#include "appmgrevent.h"
#include "apidev.h"
#include "apixdbg.h"
#include "apirtc.h"
#include "apicagen.h"
#include "apicaprv.h"

#ifdef COVERT_FP_EX
#include "ca_core.h"
#endif

#include "api_dvci.h"
#include "api_ieng.h"

#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
#include "appevent.h"
#endif

#include <string.h>
#include <stdlib.h>
#include <stddef.h> /* JCW (NDS) added */

#include "mchai.h"
#include "vm_defs.h"
#include "startup.h"
#include "com_nds.h"
#include "nds_comm.h"

#if API >= 40
#include "apihdtv.h"
#endif
#include "mch_intf.h"
#include "appams.h"
#include "states.h"
#ifdef FEATURE_GIRGIT_MANAGER
#include "gimtypes.h"
#include "gimapi.h"
#ifdef FEATURE_GiM_COMPRESSSION_SUPPORT
#include "zlib.h"
#endif
#endif

#if defined(ENABLE_CMAF_LOGS)
#include <syslog.h>
#endif /* ENABLE_CMAF_LOGS */

UBYTE	g_epge_comp_id = INVALID_COMP_ID;

#ifdef FEATURE_FREEZED_JAVA_HEAP_COMPRESSION
#include "zlib.h"
#endif /* FEATURE_FREEZED_JAVA_HEAP_COMPRESSION */

#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_STARTUP_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

static MCHAI_STATE f_mchai_state = MCHAI_STATE_SHUTDOWN;

#ifdef FEATURE_EPG_FREEZE_ON_ITV_TRANSITION
    static UBYTE    *f_freezed_FDRBuffer = NULL;
    static u32      *f_freezed_ClassLookupTable[] = {NULL,NULL};
    static Globals  *f_freezed_mchai_gp = NULL;
    extern jmp_buf  gLongjmpBuf;  /* SteveCoul (NDS) We use a jump pair
               within the main execute function, to allow us to abort */

    static void MicroChai_freeze(void);
    static void MicroChai_unfreeze (BOOLEAN image_running_from_ram);
#endif

#ifdef HD_GRAPHICS
    static void RecreateOSDInSDMode(void);
    extern BOOLEAN ENGAPISystemisGraphicsPlaneReConfigRequired(void);
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
    extern STATUS CLIENT_GetBootUpOSDResolution(USHORT *display_resolution);
#endif
#endif

/* GLOBAL VARIABLES */
UBYTE           *gFDRUrl = NULL;
UBYTE		*gAppName = NULL;
TAG             gMicrochaiFGArea=0;
TAG             gMicrochaiBGArea=0;

/* FILE GLOBAL VARIABLES */
static OBJ_TAG  fFDRTag=0;
#ifdef FEATURE_MCHAI_DEBUGGER
static OBJ_TAG  fRHETag=0;
extern unsigned char *reheat_buf;
#ifdef ENABLE_EPG_RELOAD
STATUS ReadRHEfromHTTP(PL_OFS_OBJECT_ACQUIRED *oa_payload);
#endif
#endif

static UBYTE    *fFDRBuffer;

static APP_TAG fMicrochaiAppTag;
static BOOLEAN fFDRBufferAllocated = FALSE;

#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
/* used to cache the subtitle state before lodaing itv app & set
 the same after exiting itv app */
uint32_t f_is_itv_subtitle_enabled = 0;
#endif

static STATUS OFSHandler(ULONG event, void *payload);
static STATUS StartupSecondTickHandler(ULONG event, void *payload);
static STATUS RunMarkerEventHandler(ULONG event, void *payload);

static STATUS mchai_handle_booking_reminder_signal(ULONG interface_identifier, void *params);
static STATUS ExecuteFDR(void);
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
static STATUS ReadFDRFromOFS(UBYTE *url);
#endif
static STATUS StartupMarkerEventHandler(ULONG event, void *payload);

static STATUS TickEventHandler(ULONG event, void *payload);
static STATUS OFS_EventHandler(ULONG event, void *payload);
static STATUS ComponentStatus_EventHandler(ULONG event, void *payload);


static STATUS GraphicObjectHandler(ULONG event,void *payload);
#ifdef FEATURE_PASSIVE_STANDBY
static STATUS PowerManagementHandler(ULONG event, void *payload);
#endif /* FEATURE_PASSIVE_STANDBY */

#ifdef FEATURE_GIRGIT_MANAGER
static void AllocateFDRBuffer(BOOLEAN is_epg_update_app, UBYTE* file_data, ULONG file_size, GiM_EPG_UDPATE_INFO* epg_update_info);
#endif

#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
#include "gre_aem.h"
#include "gre_misc.h"
#endif /*FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION*/
#ifdef FEATURE_APPLICATION_SIGNING
static void ApplicationSigningVerificationProcess(void);
static HASHFILE_STATUS fHashfileStatus = HASHFILE_NOT_ACQUIRED;
#endif /*FEATURE_APPLICATION_SIGNING*/

static USHORT f_usErrorCode = APPMGR_ERROR_NONE;
/* The event handler list used when starting up the VM */
static const EVENTHDL evnt_hndl_start[] = {
#ifndef FEATURE_MULTI_PROC_SYSTEM
    {EV_OFS_OBJECT_ACQUIRED,     EVENT_MASK_NONE,    OFSHandler},
    {EV_OFS_OBJECT_NOT_ACQUIRED, EVENT_MASK_NONE,    OFSHandler},
    {EV_TICK_SECOND,             EVENT_MASK_NONE,    StartupSecondTickHandler},

    /*ULive00631701 - Need to handle standby key when Interactive is getting launched */
    {EV_IR_KEY_STANDBY, EVENT_MASK_NONE, KeyHandler},
    {EV_FP_KEY_STANDBY, EVENT_MASK_NONE, KeyHandler},
    {EV_MARKER, EVENT_MASK_NONE, StartupMarkerEventHandler},
    {EV_NONE,                    EVENT_MASK_NONE,    NULL}
#else /* FEATURE_MULTI_PROC_SYSTEM */
    {EV_OFS_OBJECT_ACQUIRED,     EVENT_MASK_NONE,    OFSHandler, NULL},
    {EV_OFS_OBJECT_NOT_ACQUIRED, EVENT_MASK_NONE,    OFSHandler, NULL},
    {EV_TICK_SECOND,             EVENT_MASK_NONE,    StartupSecondTickHandler, NULL},

    /*ULive00631701 - Need to handle standby key when Interactive is getting launched */
    {EV_IR_KEY_STANDBY, EVENT_MASK_NONE, KeyHandler, NULL},
    {EV_FP_KEY_STANDBY, EVENT_MASK_NONE, KeyHandler, NULL},
    {EV_MARKER, EVENT_MASK_NONE, StartupMarkerEventHandler, NULL},
    {EV_NONE,                    EVENT_MASK_NONE,    NULL, NULL}
#endif /* FEATURE_MULTI_PROC_SYSTEM */
};

/* The event handler list used whilst running a Java application */
/* Add any native event handlers to this list, and prototype in nds_comm.h */


#define EV_IR_KEYBOARD		 		 				0x00080600UL
#define EVENT_KEYBOARD_MASK		 				    0xFFFFFF00UL

#define EV_OFS						 				0x000A0000UL
#define EVENT_OFS_MASK				 				0xFFFF0000UL

#define EV_GRAPHIC_OBJECT			 				0x00020000UL
#define EVENT_GRAPHIC_OBJECT_MASK 				    0xFFFF0000UL

/* NOTE: When a new event is to be added to the handler, check for grouping of the new event with any of
the existing events. */
static const EVENTHDL evnt_hndl_run[] = {
#ifndef FEATURE_MULTI_PROC_SYSTEM
    {EV_TICK_SECOND,             EVENT_MASK_NONE,   TickEventHandler},
    {EV_OFS,     EVENT_OFS_MASK,    OFS_EventHandler},
#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
    {EV_ALARM_CALL,						 EVENT_MASK_NONE,			 ApplicationAlarmHandlerWrapper},
    {EV_HIDE_APPLICATION,       EVENT_MASK_NONE,    HideApplication},
    {EV_SHOW_APPLICATION,      EVENT_MASK_NONE,    ShowApplication},
    {EV_PAUSE_APPLICATION,      EVENT_MASK_NONE,    PauseApplication},
    {EV_RESUME_APPLICATION,    EVENT_MASK_NONE,    ResumeApplication},
    {EV_SERVICE_TUNING_STATUS,		EVENT_MASK_NONE, 	ServiceStatusHandler},
    {EV_FILE_OPEN_SELF,                       EVENT_MASK_NONE,            ProcessOfsFile},
    {AP_EV_REPLACE_FAILED_EVENT,                               EVENT_MASK_NONE,            ReplaceApplication_Failed_Handler},
    {EV_DATA_MOUNT,                 EVENT_MASK_NONE,            ApplicationDataMount},
#endif
#ifdef FEATURE_RCU_LOW_BATTERY
    {EV_IR_KEY,                  EV_IR_KEY_MASK,     LowBatteryHandler},
    {EV_IR_APPLICATION_KEY,      EV_IR_KEY_MASK,     LowBatteryHandler},
    {EV_IR_KEY_PRIVATE,      EV_IR_KEY_PRIVATE_MASK,     LowBatteryHandler},
#endif /* FEATURE_RCU_LOW_BATTERY */
    {EV_KEY,                    EV_KEY_MASK,        KeyHandler},
    /* ULive02217790: [VMENGINE]CLONE of 2210895:Support For Swipe Key Functionality */
    {EV_KEY_SWIPE_HCI,           EVENT_MASK_NONE,    SwipeKeyHandler},
    {EV_IR_KEYBOARD,	EVENT_KEYBOARD_MASK,    KeyHandler},
    {EV_IR_KEYBOARD_KEY_BASE,    EV_IR_KEYBOARD_MASK, KeyHandler},
#ifdef FEATURE_BDOM
    {EV_DOM,   EVENT_DOM_MASK,    DomEvent},
#endif
    {EV_DRAW_STILL_PICT_STATUS,  EVENT_MASK_NONE,    DrawPictStatusHandler},
    {EV_DRAW_IMAGE_ON_CANVAS_STATUS, EVENT_MASK_NONE, DrawImageStatusHandler},
#ifdef FEATURE_IVG
    {EV_CA_EMAIL_CHANGE_IN_STATUS,EVENT_MASK_NONE,   IvgBmailStatusHandler},
    {EV_CA_IVG_STATUS,           EVENT_MASK_NONE,    IvgCaStatusHandler},
#endif /* FEATURE_IVG */
    {EV_COMPONENT_STATUS,        EVENT_MASK_NONE,    ComponentStatus_EventHandler},

    {EV_GRAPHIC_OBJECT,  EVENT_GRAPHIC_OBJECT_MASK,    GraphicObjectHandler},
/*  If EV_SCREEN_MANAGER,EV_OSDAREA_DELETED,EV_OSDAREA_ACK  are added at a later point of time, add them to GraphicObjectHandler */
    {EV_IMAGE_DECODED_STATUS,   EVENT_MASK_NONE,    ImageStateChangedHandler},
    {EV_MARKER,                  EVENT_MASK_NONE,    RunMarkerEventHandler},
    {EV_VIDEO_FRAME_TICK,        EVENT_MASK_NONE,    VideoFrameTickHandler},
    {EV_PLAYER_BASE,                EV_PLAYER_MASK,     IpPlayerEventHandler},
    {EV_AUDIO_FILE_PLAY_STATUS,    EVENT_MASK_NONE,    AudioFileStatusHandler},
#if (defined FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION && defined FEATURE_VGCA_ENABLED)
    {EV_VGC_NOTIFICATION,       EVENT_MASK_NONE,	VGCAppNotificationHandler},
    #ifdef WIN32
    {EV_NOTIFY_JAVAVGC, EVENT_MASK_NONE, VGCNotificationHandler},
    #endif /*WIN32*/
#endif
#if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD))
    {EV_VOD_NODE_GROUP_ID_ACQ_STATUS, EVENT_MASK_NONE, IpPlayerEventHandler},
    {EV_VOD_NODE_GROUP_ID_REF_ACQ_STATUS, EVENT_MASK_NONE, IpPlayerEventHandler},
#endif /* #if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD)) */

#ifdef FEATURE_APPLICATION_SIGNING
    /* application signing handler*/
    {EV_IENG_HASHFILE_STATUS,    EVENT_MASK_NONE,    HashfileHandler},
#endif /*FEATURE_APPLICATION_SIGNING*/

#ifdef FEATURE_ANIMAGIK
    {EV_ANIMATION_STATUS,    EVENT_MASK_NONE,    Animation_Handler},
#endif


    {EV_ACQUIRE_OFS_FILE, EVENT_MASK_NONE, OFSFileHandler},
#ifdef FEATURE_GAMESENGINE
    {EV_GAME_LOOP,    EVENT_MASK_NONE,    GameControllerEventHandler},
#endif /*FEATURE_GAMESENGINE*/
#ifdef FEATURE_OSD_FADE_OUT_SUPPORTED
    {EV_OSD_TRANSITION_STATUS,  EVENT_MASK_NONE,    OSDPlaneTransitionHandler},
    {EV_APP_FADEOUT,                               EVENT_MASK_NONE,            FadeOutHandler},
#endif
#ifdef FEATURE_PLUGGABLE_DEVICE
    {EV_SOUND_PITCH_INFO,              EVENT_MASK_NONE,  MicEventHandler},
#endif /* FEATURE_PLUGGABLE_DEVICE */

#if defined FEATURE_IP_SUPPORT && FEATURE_SERVERSOCKET_SUPPORT
		{EV_SOCKET_ACCEPT,                    EVENT_MASK_NONE,    callServerSocketListener},
#endif
#ifdef FEATURE_PASSIVE_STANDBY
    {EV_WAKE_UP_FROM_SUSPEND, EVENT_MASK_NONE, PowerManagementHandler, NULL},
#endif

    {EV_NONE,                    EVENT_MASK_NONE,    NULL}
#else /* FEATURE_MULTI_PROC_SYSTEM */
    {EV_TICK_SECOND,             EVENT_MASK_NONE,   TickEventHandler, NULL},
    {EV_OFS,     EVENT_OFS_MASK,    OFS_EventHandler, NULL},
#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
    {EV_ALARM_CALL,						 EVENT_MASK_NONE,			 ApplicationAlarmHandlerWrapper, NULL},
    {EV_HIDE_APPLICATION,       EVENT_MASK_NONE,    HideApplication, NULL},
    {EV_SHOW_APPLICATION,      EVENT_MASK_NONE,    ShowApplication, NULL},
    {EV_PAUSE_APPLICATION,      EVENT_MASK_NONE,    PauseApplication, NULL},
    {EV_RESUME_APPLICATION,    EVENT_MASK_NONE,    ResumeApplication, NULL},
    {EV_SERVICE_TUNING_STATUS,		EVENT_MASK_NONE, 	ServiceStatusHandler, NULL},
    {EV_FILE_OPEN_SELF,                       EVENT_MASK_NONE,            ProcessOfsFile, NULL},
    {AP_EV_REPLACE_FAILED_EVENT,                               EVENT_MASK_NONE,            ReplaceApplication_Failed_Handler, NULL},
    {EV_DATA_MOUNT,                 EVENT_MASK_NONE,            ApplicationDataMount, NULL},
#endif
#ifdef FEATURE_RCU_LOW_BATTERY
    {EV_IR_KEY,                  EV_IR_KEY_MASK,     LowBatteryHandler, NULL},
    {EV_IR_APPLICATION_KEY,      EV_IR_KEY_MASK,     LowBatteryHandler, NULL},
    {EV_IR_KEY_PRIVATE,      EV_IR_KEY_PRIVATE_MASK,     LowBatteryHandler, NULL},
#endif /* FEATURE_RCU_LOW_BATTERY */
    {EV_KEY,                    EV_KEY_MASK,        KeyHandler, NULL},
    /* ULive02217790: [VMENGINE]CLONE of 2210895:Support For Swipe Key Functionality */
    {EV_KEY_SWIPE_HCI,           EVENT_MASK_NONE,    SwipeKeyHandler, NULL},
    {EV_IR_KEYBOARD,	EVENT_KEYBOARD_MASK,    KeyHandler, NULL},
    {EV_IR_KEYBOARD_KEY_BASE,    EV_IR_KEYBOARD_MASK, KeyHandler, NULL},
#ifdef FEATURE_BDOM
    {EV_DOM,   EVENT_DOM_MASK,    DomEvent, NULL},
#endif
    {EV_DRAW_STILL_PICT_STATUS,  EVENT_MASK_NONE,    DrawPictStatusHandler, NULL},
    {EV_DRAW_IMAGE_ON_CANVAS_STATUS, EVENT_MASK_NONE, DrawImageStatusHandler, NULL},
#ifdef FEATURE_IVG
    {EV_CA_EMAIL_CHANGE_IN_STATUS,EVENT_MASK_NONE,   IvgBmailStatusHandler, NULL},
    {EV_CA_IVG_STATUS,           EVENT_MASK_NONE,    IvgCaStatusHandler, NULL},
#endif /* FEATURE_IVG */
    {EV_COMPONENT_STATUS,        EVENT_MASK_NONE,    ComponentStatus_EventHandler, NULL},

    {EV_GRAPHIC_OBJECT,  EVENT_GRAPHIC_OBJECT_MASK,    GraphicObjectHandler, NULL},
/*  If EV_SCREEN_MANAGER,EV_OSDAREA_DELETED,EV_OSDAREA_ACK  are added at a later point of time, add them to GraphicObjectHandler */
    {EV_IMAGE_DECODED_STATUS,   EVENT_MASK_NONE,    ImageStateChangedHandler, NULL},
    {EV_MARKER,                  EVENT_MASK_NONE,    RunMarkerEventHandler, NULL},
    {EV_VIDEO_FRAME_TICK,        EVENT_MASK_NONE,    VideoFrameTickHandler, NULL},
    {EV_PLAYER_BASE,                EV_PLAYER_MASK,     IpPlayerEventHandler, NULL},
    {EV_AUDIO_FILE_PLAY_STATUS,    EVENT_MASK_NONE,    AudioFileStatusHandler, NULL},
#if (defined FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION && defined FEATURE_VGCA_ENABLED)
    {EV_VGC_NOTIFICATION, 		 EVENT_MASK_NONE,	VGCAppNotificationHandler, NULL},
    #ifdef WIN32
    {EV_NOTIFY_JAVAVGC, EVENT_MASK_NONE, VGCNotificationHandler, NULL},
    #endif /*WIN32*/
#endif
#if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD))
    {EV_VOD_NODE_GROUP_ID_ACQ_STATUS, EVENT_MASK_NONE, IpPlayerEventHandler, NULL},
    {EV_VOD_NODE_GROUP_ID_REF_ACQ_STATUS, EVENT_MASK_NONE, IpPlayerEventHandler, NULL},
#endif /* #if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD)) */

#ifdef FEATURE_APPLICATION_SIGNING
    /* application signing handler*/
    {EV_IENG_HASHFILE_STATUS,    EVENT_MASK_NONE,    HashfileHandler, NULL},
#endif /*FEATURE_APPLICATION_SIGNING*/

#ifdef FEATURE_ANIMAGIK
    {EV_ANIMATION_STATUS,    EVENT_MASK_NONE,    Animation_Handler, NULL},
#endif


    {EV_ACQUIRE_OFS_FILE, EVENT_MASK_NONE, OFSFileHandler, NULL},
#ifdef FEATURE_GAMESENGINE
    {EV_GAME_LOOP,    EVENT_MASK_NONE,    GameControllerEventHandler, NULL},
#endif /*FEATURE_GAMESENGINE*/
#ifdef FEATURE_OSD_FADE_OUT_SUPPORTED
    {EV_OSD_TRANSITION_STATUS,  EVENT_MASK_NONE,    OSDPlaneTransitionHandler, NULL},
    {EV_APP_FADEOUT,                               EVENT_MASK_NONE,            FadeOutHandler, NULL},
#endif
#ifdef FEATURE_PLUGGABLE_DEVICE
    {EV_SOUND_PITCH_INFO,              EVENT_MASK_NONE,  MicEventHandler, NULL},
#endif /* FEATURE_PLUGGABLE_DEVICE */
#if defined FEATURE_IP_SUPPORT && FEATURE_SERVERSOCKET_SUPPORT
   {EV_SOCKET_ACCEPT, EVENT_MASK_NONE, callServerSocketListener, NULL},
#endif
#ifdef FEATURE_PASSIVE_STANDBY
    {EV_WAKE_UP_FROM_SUSPEND, EVENT_MASK_NONE, PowerManagementHandler, NULL},
#endif

    {EV_NONE,                    EVENT_MASK_NONE,    NULL, NULL}
#endif /* FEATURE_MULTI_PROC_SYSTEM */
};

/* list of interfaces. */
static APPMGR_CALLBACK_ENTRY APPMGRMChaiInterfaces[]={
#ifdef FEATURE_IXTV
    {APPMGR_CB_IXTV_NOTIFY_SPEED,                       mchai_ixtv_handler},
    {APPMGR_CB_IXTV_NOTYFY_POSITION,                    mchai_ixtv_handler},
    {APPMGR_CB_IXTV_NOTYFY_EOF,                         mchai_ixtv_handler},
    {APPMGR_CB_IXTV_NOTIFY_BOF,                         mchai_ixtv_handler},
#endif
    {APPMGR_CB_BOOK_SIGNALITVREMINDER,                  mchai_handle_booking_reminder_signal},
    {APPMGR_CB_HASHFILE_INVALID,                        Microchai_TriggerApp_HashFileInvalid},
    {APPMGR_CB_TERMINATOR,                              NULL}
};
/**/

extern char *Microchai_GetVersion(void);
extern char *GetMHCoreEPGEngVersion(void);
#ifdef FEATURE_OVERLAY_APP
extern void NotifyJava_AppStateChangeHandler(APPMGR_APPLICATION_HANDLE handle_id, APPMGR_APP_STATE previous_state, APPMGR_APP_STATE current_state);
#endif

static void printMchaiReturnMessage(i32 retval);

extern STATUS APPSTATE_SetInteractiveFonts(void);

extern void com_nds_core_services_complete_shutdown();

#if (defined FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION && defined FEATURE_VGCA_ENABLED)
#ifdef WIN32
STATUS VGCNotificationHandler(ULONG event, void *payload)
{
	STATUS status = NOT_OK;
	if (payload != NULL)
	{
		VGCNotifyApp(payload);
		status = OK;
	}
	return status;
}
#endif	/*WIN32*/
#endif	/*(defined FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION && defined FEATURE_VGCA_ENABLED)*/
static void printMchaiReturnMessage(i32 retval)
{
#if defined(DEBUG) || defined(_DEBUG)
    char *errorStr;
    /* Given a return code from mchai_execute, print an appropriate error message */
    switch (retval)
    {
        case MCErr_fail_clinit:
            errorStr = "MCErr_fail_clinit";
            break;
        case MCErr_mainmeth_not_found:
            errorStr = "MCErr_mainmeth_not_found";
            break;
        case MCErr_exceed_max_threads:
            errorStr = "MCErr_exceed_max_threads";
            break;
        case MCErr_unhandled_exception:
            errorStr = "MCErr_unhandled_exception";
            break;
        case MCErr_bad_opcode:
            errorStr = "MCErr_bad_opcode";
            break;
        case MCErr_exit_called:
            errorStr = "MCErr_exit_called";
            break;
        case MCErr_nomem_alloc_globals:
            errorStr = "MCErr_nomem_alloc_globals";
            break;
        case MCErr_nomem_alloc_objtable:
            errorStr = "MCErr_nomem_alloc_objtable";
            break;
        case MCErr_nomem_alloc_java_heap:
            errorStr = "MCErr_nomem_alloc_java_heap";
            break;
        case MCErr_nomem_static_buffer:
            errorStr = "MCErr_nomem_static_buffer";
            break;
        case MCErr_nomem_static_bitmap:
            errorStr = "MCErr_nomem_static_bitmap";
            break;
        case MCErr_nomem_alloc_thread_heap:
            errorStr = "MCErr_nomem_alloc_thread_heap";
            break;
        case MCErr_nomem_alloc_java_thread:
            errorStr = "MCErr_nomem_alloc_java_thread";
            break;
        case MCErr_nomem_alloc_nomem_obj:
            errorStr = "MCErr_nomem_alloc_nomem_obj";
            break;
        case MCErr_nomem_fd_buffers:
            errorStr = "MCErr_nomem_fd_buffers";
            break;
        case MCErr_nomem_class_list:
            errorStr = "MCErr_nomem_class_list";
            break;
        case MCErr_main_thread_init:
            errorStr = "MCErr_main_thread_init";
            break;
        case MCErr_platform_init:
            errorStr = "MCErr_platform_init";
            break;
        case MCErr_no_base_FD_file:
            errorStr = "MCErr_no_base_FD_file";
            break;
        case MCErr_base_FD_file_wrong_byte_order:
            errorStr = "MCErr_base_FD_file_wrong_byte_order";
            break;
        case MCErr_nomem_clinit_list:
            errorStr = "MCErr_nomem_clinit_list";
            break;
        case MCErr_thread_init_not_found:
            errorStr = "MCErr_thread_init_not_found";
            break;
        case MCErr_opstack_overflow:
            errorStr = "MCErr_opstack_overflow";
            break;
        case MCErr_intf_stack:
            errorStr = "MCErr_intf_stack";
            break;
        case MCErr_missing_code:
            errorStr = "MCErr_missing_code";
            break;
        case MCErr_missing_class:
            errorStr = "MCErr_missing_class";
            break;
        case MCErr_missing_array:
            errorStr = "MCErr_missing_array";
            break;
        case MCErr_missing_field:
            errorStr = "MCErr_missing_field";
            break;
        case MCErr_missing_method:
            errorStr = "MCErr_missing_method";
            break;
        case MCErr_method_not_found:
            errorStr = "MCErr_method_not_found";
            break;
        case MCErr_nomem_first_ram_header:
            errorStr = "MCErr_nomem_first_ram_header";
            break;
        case MCErr_nomem_thread_info:
            errorStr = "MCErr_nomem_thread_info";
            break;
        case MCErr_nomem_monitor_info:
            errorStr = "MCErr_nomem_monitor_info";
            break;
        case MCErr_nomem_ccache:
            errorStr = "MCErr_nomem_ccache";
            break;
        case MCErr_nomem_ldc_cache:
            errorStr = "MCErr_nomem_ldc_cache";
            break;
        case MCErr_nomem_alloc_mark_stack:
            errorStr = "MCErr_nomem_alloc_mark_stack";
            break;
        case MCErr_nomem_natv_idx_map:
            errorStr = "MCErr_nomem_natv_idx_map";
            break;
        case MCErr_nomem_incr_ram_header:
            errorStr = "MCErr_nomem_incr_ram_header";
            break;
        case MCErr_nomem_java_out_of_mem:
            errorStr = "MCErr_nomem_java_out_of_mem";
            break;
        case MCErr_nomem_out_of_objects:
            errorStr = "MCErr_nomem_out_of_objects";
            break;
        case MCErr_nomem_out_of_threads:
            errorStr = "MCErr_nomem_out_of_threads";
            break;
        case MCErr_varparam_heap_size:
            errorStr = "MCErr_varparam_heap_size";
            break;
        case MCErr_varparam_objtable_size:
            errorStr = "MCErr_varparam_objtable_size";
            break;
        case MCErr_varparam_max_frames:
            errorStr = "MCErr_varparam_max_frames";
            break;
        case MCErr_varparam_javastack_size:
            errorStr = "MCErr_varparam_javastack_size";
            break;
        case MCErr_varparam_num_threads:
            errorStr = "MCErr_varparam_num_threads";
            break;
        case MCErr_varparam_num_monitors:
            errorStr = "MCErr_varparam_num_monitors";
            break;
        case MCErr_varparam_mark_stack_depth:
            errorStr = "MCErr_varparam_mark_stack_depth";
            break;
        case MCErr_varparam_ccache_size:
            errorStr = "MCErr_varparam_ccache_size";
            break;
        case MCErr_varparam_event_timer:
            errorStr = "MCErr_varparam_event_timer";
            break;
        case MCErr_varparam_evt_threads:
            errorStr = "MCErr_varparam_evt_threads";
            break;
#ifdef MCHAI_64K_CLASSES_SUPPORTED
		case MCErr_nomem_alloc_gctable:
			errorStr = "MCErr_nomem_alloc_gctable";
			break;
#endif
        default:
            errorStr = "unknown error code";
            break;
    }
    EPGE_DBG((" %s : mchai_execute returned error %s", VM_PUBLIC_NAME, errorStr));
#else  /* !DEBUG */
    EPGE_DBG((" %s : mchai_execute returned error %d", VM_PUBLIC_NAME, retval));
#endif /* !DEBUG */
}

static STATUS OFSHandler(ULONG event, void *payload)
{
    STATUS status;
    STATUS application_running_status = ERROR;
	#ifdef ENABLE_EPG_RELOAD
	UBYTE osd_message[100];
	#endif

    EPGE_ENTRY_DBG(("OFSHandler"));
    /* Turn off the hour glass for any OFS event. As this handler is only called during VM startup
       its safe to just turn the hour glass off regardless of the actual event (acquired/not acquired).
    */
    APPMGRShowHourGlass(FALSE);
    f_usErrorCode = APPMGR_ERROR_NONE;

    switch (event)
    {
        case EV_OFS_OBJECT_ACQUIRED:
            {
                PL_OFS_OBJECT_ACQUIRED  *pl = (PL_OFS_OBJECT_ACQUIRED *)payload;

                if (pl->object_tag == fFDRTag)
                {
                    EPGE_DBG((" %s : opened FDR file", VM_PUBLIC_NAME));
                    EPGE_BOOT_UP_PERFORMANCE_DBG(("\n : opened FDR file"));
                    if ((pl->obj_ptr != NULL) && (pl->object_size != 0))
                    {
                        EPGE_DBG(("%s : got FDR data", VM_PUBLIC_NAME));
                        /* JamesW(NDS) added code to check magic, major and minor version numbers */
                        fFDRBuffer = PDalloc((size_t)pl->object_size);
                        fFDRBufferAllocated = TRUE;

                        if (fFDRBuffer == NULL)
                        {
                            f_usErrorCode = APPMGR_ERROR_NO_MEMORY_LEFT;
                            EPGE_ERROR_DBG((" %s : Failed to allocate memory for copying FDR content", VM_PUBLIC_NAME));
                            APPMGRApplicationFinished(FALSE);
                            APIOfsObjectClose (pl->object_tag);
                        }
                        else
                        {
                            memcpy (fFDRBuffer, pl->obj_ptr, (size_t)pl->object_size);
                            /* first validate the fdr data, if OK, allow execution*/
#ifdef FEATURE_APPLICATION_SIGNING
                            status = MicroChai_ProcessHashfileStatus(gFDRUrl);
                            if (status == OK)
                            {
                                if (fHashfileStatus != HASHFILE_ACQUISITION_IN_PROGRESS)
                                {
                                    status = MicroChai_ValidateFileData(gFDRUrl, fFDRBuffer, pl->object_size);
                                    if (status == OK)
                                    {
										if (OK == (status = ExecuteFDR()))
										{
                            				application_running_status = OK;
										}
                                        EPGE_DBG((" %s : Execute FDR - status = %d", VM_PUBLIC_NAME, status));
                                        /* close the file, as there's no point in keeping the
                                           file in memory now that we have a copy of it */
                                        APIOfsObjectClose (pl->object_tag);
                                    }
                                    else
                                    {
                                        /* Error in Application Signature, Shutdown the iAPP */
                                        EPGE_ERROR_DBG((" %s : Error in application signature. Shutdown the iAPP", VM_PUBLIC_NAME));
                                        f_usErrorCode = APPMGR_ERROR_IN_APPLICATION_SIGNATURE;
                                        APPMGRApplicationFinished(FALSE);
                                    }
                                }
                                else
                                {
                                    /* close the open fdr object, we will re-request on receiving HASHFILE
                                     * notification */
                                    APIOfsObjectClose (pl->object_tag);

                                }
                            }
                            else
                            {
                                /* Error in Application Signature, Shutdown the iAPP */
                                EPGE_ERROR_DBG((" %s : Error in application signature. Shutdown the iAPP", VM_PUBLIC_NAME));
                                f_usErrorCode = APPMGR_ERROR_IN_APPLICATION_SIGNATURE;
                                APPMGRApplicationFinished(FALSE);

                                APIOfsObjectClose (pl->object_tag);
                            }

#else

#if defined(ENABLE_CMAF_LOGS)
                            syslog(LOG_INFO, "mchai %s : Acquired FDR file, calling ExecuteFDR", VM_PUBLIC_NAME);
#endif

                            if (OK == (status = ExecuteFDR()))
                            {
                            	application_running_status = OK;
                            }
                            EPGE_DBG((" %s : Execute FDR - status = %d", VM_PUBLIC_NAME, status));
#if defined(ENABLE_CMAF_LOGS)
                            syslog(LOG_INFO, "mchai %s : Execute FDR - status = %d error_code:0x%x", VM_PUBLIC_NAME, status, f_usErrorCode);
#endif

                            EPGE_BOOT_UP_PERFORMANCE_DBG(("\n : Execute FDR file complete"));
                            /* close the file, as there's no point in keeping the
                            file in memory now that we have a copy of it */
                            APIOfsObjectClose (pl->object_tag);
#endif /* FEATURE_APPLICATION_SIGNING*/
                        }
                    }
                    /* Got the file we were hoping for, so thats that */
                    status = OK;
                }
#if ((defined FEATURE_MCHAI_DEBUGGER) && (defined ENABLE_EPG_RELOAD))
		 else if(pl->object_tag == fRHETag)
               {
               	status = ReadRHEfromHTTP(pl);
               	EPGE_DBG(("OFSHandler - ReadRHEfromHTTP returned status = %d\n",status));
               }
#endif
               else
               {
                    /* Got some other file, so defer handling */
                    status = STATUS_DEFER_DEFAULT;
               }
            }
            break;
        case EV_OFS_OBJECT_NOT_ACQUIRED:
            {
                PL_OFS_OBJECT_NOT_ACQUIRED  *pl = (PL_OFS_OBJECT_NOT_ACQUIRED *)payload;
                if (pl->object_tag == fFDRTag)
                {
#if defined(ENABLE_CMAF_LOGS)
                    syslog(LOG_INFO, "mchai %s : FAILED to open FDR file", VM_PUBLIC_NAME);
#endif

                    EPGE_ERROR_DBG((" %s : FAILED to open FDR file", VM_PUBLIC_NAME));
					#ifdef ENABLE_EPG_RELOAD
					APIStrCpy(osd_message,(const UBYTE *)"FDR is missing or not acquired!!!");
					ENGAPIAppStateDisplayOSD(osd_message);
					#endif
                    /* Shutdown Java on error, but no need
                       to exit all interactive, just this app. */
                    f_usErrorCode = APPMGR_ERROR_FILE_NOT_FOUND;
                    APPMGRApplicationFinished(FALSE);
                    /* Didn't get the file we were hoping for, so thats that */
                    status = OK;
                }
#if ((defined FEATURE_MCHAI_DEBUGGER) && (defined ENABLE_EPG_RELOAD))
		 else if(pl->object_tag == fRHETag)
               {
               	EPGE_DBG(("OFSHandler - failed to open RHE file from HTTP\n"));
			status = OK;
               }
#endif
                else
                {
                    /* Got some other file, so defer handling */
                    status = STATUS_DEFER_DEFAULT;
                }
            }
            break;
        default:
            status = STATUS_DEFER_DEFAULT;
            break;
    }

    #ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
    GRE_SendApplicationRunningEvent(application_running_status);
    #endif /*FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION*/

    EPGE_DBG(("OFSHandler -> event = %ld, status = %u", event, status));

    EPGE_EXIT_DBG(("OFSHandler"));

    return status;
}

static STATUS StartupSecondTickHandler(ULONG event, void *payload)
{
    /* Used to keep the AppManager hour glass logic ticking over whilst VM Engine
       is starting up */
    APPMGRHourGlassSecondTick();
    return OK;
}

/* Check the return status of the CallVoidMethod routine. If The method called System.exit(0)
   then this routine will shutdown the VM, if System.exit(<non zero>) was called then all
   interactive engines are shut down.
   @param retValueOfCallVoidMethod is the return status of CallVoidMethod.
   @return EXIT_ACTION_OK if method executed correctly and System.exit() was not called
           EXIT_ACTION_EXIT_APP if method was executed correctly and System.exit(0) was called
           EXIT_ACTION_EXIT_ALL if method was executed correctly and System.exit(!0) was called
           EXIT_ACTION_ERROR if method failed to execute
   */
UBYTE CheckCallVoidMethodReturn(i32 retValueOfCallVoidMethod)
{
    UBYTE ret;
    APPMGR_SHOW_DATA appmgr_show_data;
    EPGE_ENTRY_DBG(("CheckCallVoidMethodReturn"));

    if (retValueOfCallVoidMethod == MCErr_exit_called)
    {
        #if defined(ENABLE_CMAF_LOGS)
        syslog(LOG_INFO, "mchai MCErr_exit_called");
        #endif
        /* System.exit(int) was called from the applications handler. The app can
           pass zero (normal exit) or non-zero (error) which will be stored in
           gp->exit_status */
        if (g_mchai_gp->exit_status == 0)
        {
            /* Just exit this interactive app */
            /* If we have exited because of a showDocument we need to get the URL
             * and pass it to the AppMgr
             */
            if (getNextApplicationURL() != NULL)
            {
                appmgr_show_data.url 		= getNextApplicationURL();
                appmgr_show_data.engineType 	= getEngineType();
                appmgr_show_data.appType 	= getApplicationType();
                appmgr_show_data.appName 	= getApplicationName();
#ifdef FEATURE_APPLICATION_SIGNING
                ApplicationSigningVerificationProcess();

#else
                #if defined(ENABLE_CMAF_LOGS)
                syslog(LOG_INFO, "mchai calling APPMGRShowApplication");
                #endif
                if (APPMGRShowApplication(appmgr_show_data) != OK)
                {
                    APPMGRApplicationFinished(FALSE);
                }
#endif /* FEATURE_APPLICATION_SIGNING */
            }
            else
            {
                #if defined(ENABLE_CMAF_LOGS)
                syslog(LOG_INFO, "mchai getNextApplicationURL is null");
                #endif
                APPMGRApplicationFinished(FALSE);
            }

            #if defined(ENABLE_CMAF_LOGS)
            syslog(LOG_INFO, "mchai exit_status as 0");
            #endif

            f_usErrorCode = APPMGR_ERROR_NONE;
            ret = EXIT_ACTION_EXIT_APP;       /* System.exit(0) called */
        }
        else
        {
            #if defined(ENABLE_CMAF_LOGS)
            syslog(LOG_INFO, "mchai MCErr_exit_called with exit_status:%d",g_mchai_gp->exit_status);
            #endif

            /* Sets the last iTv exit status to the APP engine */
            ENGAPIAppStateSetLastITVExitStatusCode(g_mchai_gp->exit_status);
            /* exit all interactive on non-zero exit value */
            f_usErrorCode = APPMGR_ERROR_UNKNOWN;
#ifdef FEATURE_APPLICATION_SIGNING
            APPMGRSetApplicationSigningAction(ACTION_DO_NOTHING);
#endif /*FEATURE_APPLICATION_SIGNING*/
            APPMGRApplicationFinished(TRUE);
            ret = EXIT_ACTION_EXIT_ALL;       /* System.exit(!0) called */
        }
    }
    else if (retValueOfCallVoidMethod == MCErr_unhandled_exception)
    {
        #if defined(ENABLE_CMAF_LOGS)
        syslog(LOG_INFO, "mchai MCErr_unhandled_exception");
        #endif

        /* ULive00994887: handling of unchecked exceptions */
        f_usErrorCode = APPMGR_ERROR_MCHAI_UNHANDLED_EXCEPTION;
        APPMGRApplicationFinished(TRUE);
        ret = EXIT_ACTION_ERROR;
    }
    else if (retValueOfCallVoidMethod != MCErr_no_error)
    {
        #if defined(ENABLE_CMAF_LOGS)
        syslog(LOG_INFO, "mchai Error on calling Java listener so exit all interactive ");
        #endif

        /* Error on calling Java listener so exit all interactive */
        f_usErrorCode = APPMGR_ERROR_UNKNOWN;
        APPMGRApplicationFinished(TRUE);
        ret = EXIT_ACTION_ERROR;             /* VM failed to execute the method */
    }
    else
    {
        /* ret is MCErr_no_error - so all is OK and System.exit() was not called */
        ret = EXIT_ACTION_OK;
    }

    EPGE_EXIT_DBG(("CheckCallVoidMethodReturn"));

    return ret;
}

/*is_itv_to_itv_transition is to indicate if this is an ITV-ITV transition and to prevent unnecessary graphics operations including resolution changes.
restoration of input/output video window, video plane will still be needed as previous itv app can use it.
is_itv_to_itv_transition is used only for IVP use cases for now. In evolution cases, screen resolution and other graphics restorations are handled in AppMgr. */
void MicroChai_abort(BOOLEAN is_itv_to_itv_transition)
{
    APPMGR_APP_TYPE app_type;
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
    APPMGR_VIDEO_PLANE_CONTROL_DATA control_info;
    USHORT display_resolution = 0;
    STATUS status =	ERROR;
    void *planeID = NULL;
    ULONG config_data = 0;
#endif

    EPGE_ENTRY_DBG(("MicroChai_abort"));

    /* VM finished, now clean up */
    EPGE_DBG(("%s : shutting down", VM_PUBLIC_NAME));

    platform_shutdown(g_mchai_gp);

    APPMGRInvokeOperation(APPMGR_CB_JEPG_SHUTDOWN, NULL);
    if (g_mchai_gp != NULL)
    {
        /* if we didn't get as far as creating the context, then
           don't attempt to clean it up! */
        EPGE_DBG(("%s : mchai run finalizers on exit", VM_PUBLIC_NAME));
        uChaiRunFinalizersOnExit( g_mchai_gp );     /* NATIVE_FINALIZERS: */
        if (g_mchai_gp->exit_status != MCErr_no_error)
        {
            printMchaiReturnMessage(g_mchai_gp->exit_status);
        }

        EPGE_DBG(("%s : mchai cleanup", VM_PUBLIC_NAME));
        mchai_cleanup(g_mchai_gp);
    }

    g_mchai_gp = NULL;
    if (fFDRBuffer != NULL)
    {
        /* Free the buffer only if it has been allocated */
        if(fFDRBufferAllocated == TRUE)
        {
            PDfree(fFDRBuffer);
            fFDRBufferAllocated = FALSE;
        }
        fFDRBuffer = NULL;
    }


#if ((defined FEATURE_MCHAI_DEBUGGER) && (defined ENABLE_EPG_RELOAD))
		if (fRHETag != 0)
		{
			APIOfsObjectClose (fRHETag);
			fRHETag = 0;
		}

		if (reheat_buf != NULL)
		{
			PDfree(reheat_buf);
			reheat_buf = NULL;
		}
#endif

    if (gFDRUrl != NULL)
    {
        PDfree(gFDRUrl);
        gFDRUrl = NULL;
    }
    if (fFDRTag != 0)
    {
        APIOfsObjectClose (fFDRTag);
        fFDRTag = 0;
    }


    PDclose_log_file();
#if defined JAVA_PROFILE
    if (gbDumpProfile)
    {
        PDdump_profile();
    }
#endif
    /* set the application and engine types */
    EPGE_DBG(("%s : set the application type as ITV", VM_PUBLIC_NAME));
    app_type = APPMGR_APP_TYPE_ITV;
    APPMGRInvokeOperation(APPMGR_CB_SET_APP_TYPE, &app_type);
/*this code below has to be revisited once CF9994 is implemented*/
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
    /*Set Video Input/Output Window*/
    control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_GET_VIDEO_WINDOW_ENABLE_STATUS;
    if (APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info) == OK)
    {
        control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_ENABLE_INPUT_OUTPUT_WINDOW;
        control_info.control_param.enable_IO_window_info.input_win_enable = FALSE;
        status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);
    }
    control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_GET_VIDEO_WINDOW_ENABLE_STATUS;
    if (APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info) == OK)
    {
    	control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_ENABLE_INPUT_OUTPUT_WINDOW;
    	control_info.control_param.enable_IO_window_info.output_win_enable = FALSE;
        status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);
    }

    if(is_itv_to_itv_transition == FALSE)
    {
        if(f_is_itv_subtitle_enabled)
        {
#if defined(ENABLE_CMAF_LOGS)
            syslog(LOG_INFO, "mchai MicroChai_abort Inform the Core that subtitles are being disable and suspend for a moment");
#endif
            config_data = FALSE;
            /* Inform the Core that subtitles are being enabled/disabled */
            status = APISetCoreConfigParam(ENABLE_INTERACTIVE_APPS_SUBTITLES,
                                        (TAG)config_data);
            if (status == OK)
            {
                APPMGRInvokeOperation(APPMGR_CB_SET_SUBTITLE_ENABLE_STATE, (void*)&config_data);
            }

            /* To avoid subtitle size reduced and moved to left while exiting interactive*/
            APISuspendSubtitles();

        }
        else
        {
#if defined(ENABLE_CMAF_LOGS)
            syslog(LOG_INFO, "mchai MicroChai_abort Inform the Core that subtitles are being disabled SKIPPED");
#endif
        }

        /* set the visiblity of iTV app to false since its being destroyed */
        APIDavinci_GetOnScreenPlaneID(&planeID);
        if ( planeID != NULL )
        {
            APIDavinci_SetVisibility(planeID, FALSE);
            EPGE_DBG(("SetVisibility FALSE"));
        }

        /*Change the Resolution back to HD*/
        if(CLIENT_GetBootUpOSDResolution(&display_resolution) == OK)
        {
            if(display_resolution < MAX_DISPLAY_RESOLUTIONS)
            {
                APIDavinci_SetInputResolution(display_resolution);
            }
        }

#if defined(ENABLE_CMAF_LOGS)
        syslog(LOG_INFO, "mchai MicroChai_abort Inform the Core that subtitles are being resumed");
#endif
        APIResumeSubtitles();

        if(f_is_itv_subtitle_enabled)
        {
#if defined(ENABLE_CMAF_LOGS)
            syslog(LOG_INFO, "mchai MicroChai_abort Inform the Core that subtitles are being enabled");
#endif
            config_data = TRUE;
        }
        else
        {
            config_data = FALSE;
#if defined(ENABLE_CMAF_LOGS)
            syslog(LOG_INFO, "mchai MicroChai_abort Inform the Core that subtitles are being disabled");
#endif
        }
        /* Inform the Core that subtitles are being enabled/disabled */
        status = APISetCoreConfigParam(ENABLE_INTERACTIVE_APPS_SUBTITLES,
                                    (TAG)config_data);
        if (status == OK)
        {
            APPMGRInvokeOperation(APPMGR_CB_SET_SUBTITLE_ENABLE_STATE, (void*)&config_data);
        }


        APPMGRClearInteractiveRunningStatus();
        /*Enable Video Plane back on exiting iTV*/
        ENGAPISystemEnableVideoPlane(TRUE);
#ifdef COVERT_FP_EX
        CA_UpdateInputResolution();
#endif
    }
#endif
    EPGE_EXIT_DBG(("MicroChai_abort"));
} /* MicroChai_abort() */

#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
STATUS MicroChai_ChangeURL(UBYTE *szURL)
{
    STATUS  status = ERROR;

    EPGE_ENTRY_DBG(("MicroChai_ChangeURL"));

     if (NULL != gFDRUrl)
     {
        PDfree(gFDRUrl);
        gFDRUrl = PDalloc((ULONG)strlen((char *)szURL)+1);
        if (gFDRUrl != NULL)
        {
    		strcpy ((char *)gFDRUrl, (char *)szURL);
              status = OK;
        }
        else
        {
            EPGE_DBG(("MicroChai_ChangeURL -> PDalloc for gFDRUrl failed"));
        }
     }
     else
     {
        EPGE_DBG(("MicroChai_ChangeURL -> gFDRUrl == NULL"));
     }

    return status;
}
#endif
#define FFS_SCHEMA      "file:/STB_FFS/"
#define FFS_SCHEMA_NEW  "ffs://"
#ifdef ENABLE_EPG_RELOAD
#define FFS_SCHEMA      "ffs://"
#endif
/* ENABLE_EPG_RELOAD is a debug feature which allows the STB to store the EPG assets, EPG code(FDR) as files in the STBs flash file system/HTTP server
 This feature is to be used by EPG developers to validate fixes at a faster rate
 NOTE : EPG_FREEZE_ON_ITV_TRANSITION to be disabled if the above feature is to be used */

	/* blocking AMS calls in case of EPG */
#define VERSION_STRING_SIZE (128)

STATUS MicroChai_show(UBYTE *szURL,             /* Start URL */
                      TAG   area_tag,           /* Screen area tag */
                      TAG   offscreen_area_tag) /* Offscreen area tag */
{
    STATUS  status = ERROR;
    BOOLEAN is_java_epg = TRUE; /*By default assume it is java epg*/

    BOOLEAN image_running_from_ram = FALSE;
    UBYTE  userAgentBuff[MAX_USERAGENT_BUFFERSIZE];
    UBYTE  *userAgentCommentBuff[MAX_USERAGENT_COMMENTS] = {NULL};
    USHORT number_of_useragentComments = 0;
    USHORT  current_dispResln = 0;
    COLOUR_DEPTH colour_depth;
    /* The below array should be in sync with enum defined for COLOUR_DEPTH*/
    UBYTE *ColourDepthString[] = {(UBYTE *)"OSD: 2", (UBYTE *)"OSD: 4", (UBYTE *)"OSD: 8", (UBYTE *)"",
                                  (UBYTE *)"OSD: 16", (UBYTE *)"", (UBYTE *)"", (UBYTE *)"",
                                  (UBYTE *)"OSD: 24", (UBYTE *)"", (UBYTE *)"", (UBYTE *)"",
                                  (UBYTE *)"", (UBYTE *)"", (UBYTE *)"", (UBYTE *)"", (UBYTE *)"OSD: 32"};
	UBYTE app_fdr[MAX_URL_LENGTH] = {0};
	UBYTE temp_fdr[MAX_URL_LENGTH] = {0};
    STATUS application_running_status = ERROR;
    APPMGR_APP_TYPE app_type = 0;
    APPMGR_APP_TYPE tempapp_type = 0;
    URL_SCHEME_TYPE url_type = URL_SCHEME_UNKNOWN;
    /* Indicates if the URL corresponds to an EPG Update Application (Fdr). If it's FALSE it means that the Base Fdr is being loaded */
    BOOLEAN is_epg_update_app = FALSE;
#ifdef FEATURE_GIRGIT_MANAGER
    GiM_EPG_UDPATE_INFO gim_epg_update_info = {{0}};
#endif
    UBYTE release_num[10] = {0,};
    ULONG rel_no = 0;
    UBYTE version[VERSION_STRING_SIZE] = {0,};
    UBYTE *ptr = NULL;
    UBYTE temp_string[VERSION_STRING_SIZE] = {0}   ;

#ifdef FEATURE_EPG_FREEZE_ON_ITV_TRANSITION
    i32     error = MCErr_no_error;
#endif

#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
    ULONG config_data = 0;
    STATUS rc;
    APPMGR_VIDEO_PLANE_CONTROL_DATA control_info;
    f_is_itv_subtitle_enabled = IsInteractiveSubtitleEnabled();
    if(f_is_itv_subtitle_enabled)
    {
#if defined(ENABLE_CMAF_LOGS)
        syslog(LOG_INFO, "mchai MicroChai_show Inform the Core that subtitles are being disabled");
#endif
        /* Inform the Core that subtitles are being enabled/disabled */
        rc = APISetCoreConfigParam(ENABLE_INTERACTIVE_APPS_SUBTITLES,
                                    (TAG)config_data);
        if (rc == OK)
        {
            APPMGRInvokeOperation(APPMGR_CB_SET_SUBTITLE_ENABLE_STATE, (void*)&config_data);
        }
    }
    else
    {
        /* suspend subtitle, so that itv app does not have control over subtitle when EPG has disabled it.*/
         APISuspendSubtitles();
#if defined(ENABLE_CMAF_LOGS)
        syslog(LOG_INFO, "mchai MicroChai_show Inform the Core that subtitles are being disabled SKIPPED");
#endif
    }

    control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_GET_VIDEO_WINDOW_ENABLE_STATUS;
    if (APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info) == OK)
    {
        control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_ENABLE_INPUT_OUTPUT_WINDOW;
        control_info.control_param.enable_IO_window_info.output_win_enable = FALSE;
        rc = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);
    }

    control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_GET_ENABLE_STATUS;
    APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);

    /* set app type */
    app_type = APPMGR_APP_TYPE_ITV;
    APPMGRInvokeOperation(APPMGR_CB_SET_APP_TYPE, &app_type);
    app_type = 0;
#endif /* ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF)) */

    EPGE_DBG(("[MHK]MicroChai_show:: Enter"));
    EPGE_ENTRY_DBG(("MicroChai_show"));

#ifdef FEATURE_GIRGIT_MANAGER
    /* Check if this Url corresponds to an EPG Update Application. */
    if(GiMAPIGirgitManagerGetEpgUpdateAppInfo(szURL, &gim_epg_update_info) == GiM_OK)
    {
        is_epg_update_app = TRUE;
    }
#endif
    EPGE_DBG(("is_epg_update_app:%d, szURL: %s", is_epg_update_app, szURL));

    /* CQ#265279:: Client Identification needed from HTTP request's user-agent field */
    APIDavinci_GetColourDepth(&colour_depth);
    userAgentCommentBuff[number_of_useragentComments++] = ColourDepthString[colour_depth];
#if API>=40
    APIDavinci_GetInputResolution(&current_dispResln);
    switch(current_dispResln)
    {
        case DR_1280X720P:
        case DR_1920X1080I:
            userAgentCommentBuff[number_of_useragentComments++] = (UBYTE *)"HD";
            break;
        default:
            userAgentCommentBuff[number_of_useragentComments++] = (UBYTE *)"SD";
            break;
    }
    EPGE_DBG(("MicroChai_show -> current display resolution = %d", current_dispResln));
#else
    userAgentCommentBuff[number_of_useragentComments++] = (UBYTE *)"SD";
#endif

    /* Reciever Release Number */
    ENGAPIDiagnosticsGetOriginalReleaseNumber(&rel_no);
    APPBASE_Itoa(rel_no, release_num, 16);

    /* Reciever Release version */
    strncpy((char *)temp_string, (const char*)GetReceiverSwVersion(), VERSION_STRING_SIZE);
    temp_string[VERSION_STRING_SIZE - 1] = '\0';

    /* Get Component Name from rcsId string */
    ptr = (UBYTE *)strtok((char *)temp_string, (const char *)"@");
    ptr = (UBYTE *)strtok(NULL, (const char *)"@");

    /* Get Version ID from rcsId string */
    ptr = (UBYTE *)strtok(NULL, (const char *)"@");
    APISprintf(0, version, ptr);

    /* Get Proc Type from rcsId string */
    ptr = (UBYTE *)strtok(NULL, (const char *)"@");
    /* Get Build type (Product/Debug) from rcsId string */
    ptr = (UBYTE *)strtok(NULL, (const char *)"@");
    /* Get date from rscId string */
    ptr = (UBYTE *)strtok(NULL, (const char *)"@");

    strncat((char *)version, " ", 1);
    strncat((char *)version, (const char *)ptr, strlen((char *)ptr));

    userAgentCommentBuff[number_of_useragentComments++] = (UBYTE*) version;

    APICreateUserAgentString(userAgentBuff,
                             (const UBYTE*)"CISCO MediaHighway",
                             (const UBYTE*)release_num,
                             userAgentCommentBuff,
                             number_of_useragentComments);
    EPGE_DBG(("User Agent String: [%s]", userAgentBuff));
    APIOfsConfigUserAgent(userAgentBuff);

    APPMGRInvokeOperation(APPMGR_CB_GET_CLIENT_APP_FDR_NAME, (void*)temp_fdr);

	APIStrCpy(app_fdr, (const UBYTE*) "file:"); /* Prefix "file:", as core expects szURL in this format -> "file:/filename.fdr"*/
	APIStrCat(app_fdr, (const UBYTE *) temp_fdr);

#if !((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
    APIStrCmp((const UBYTE *)szURL,(const UBYTE *)app_fdr,&is_java_epg) ;
#ifdef ENABLE_EPG_RELOAD
	if(strstr(szURL,"ffs") != NULL || strstr(szURL,"http") != NULL)/* Though the fdr is loaded from ffs/http, it is still java epg. So setting is_java_epg as TRUE */
	{
		is_java_epg = TRUE;
	}
#endif

    /* EPG Update Application is a Java Application. Hence setting is_java_epg to TRUE */
    if(is_epg_update_app == TRUE){
        is_java_epg = TRUE;
    }
#else
    /* Incase of JVM, Java EPG is launched as ITV App, so this flag needs to be set to FALSE by default.*/
    is_java_epg = FALSE;
#endif

    tempapp_type = ENGAPIStatesGetApplicationType();

    if (is_java_epg == TRUE)
    {
    	EPGE_DBG(("[MHK]MicroChai_show:: MCHAI_STATE_EPG"));
        f_mchai_state = MCHAI_STATE_EPG;

        app_type = APPMGR_APP_TYPE_JEPG;

		APPMGRInvokeOperation(APPMGR_CB_SET_APP_TYPE, &app_type);
    }
    else
    {
    	  BOOLEAN appTransitionLoggingEnabled = FALSE;
    	EPGE_DBG(("[MHK]MicroChai_show:: MCHAI_STATE_ITV"));
        f_mchai_state = MCHAI_STATE_ITV;

        app_type = APPMGR_APP_TYPE_ITV;

		APPMGRInvokeOperation(APPMGR_CB_SET_APP_TYPE, &app_type);

	 APPAMS_IsTransitionLoggingEnabled(&appTransitionLoggingEnabled);
	    if(appTransitionLoggingEnabled)
	    {
	    	EPGE_DBG(("[MHK]MicroChai_show:: APPAMS_SignalApplicationStart"));
	        APPAMS_SignalApplicationStart();
	    }
    }

    EPGE_DBG(("MicroChai_show -> mchai state = %d", f_mchai_state));


    APPMGRRegisterCallbacks(&(APPMGRMChaiInterfaces[0]));
    /* Not checking the return value of this, we don't want to stop the engine
     * from starting just because we won't be able to use these callbacks */

    /* Platform Time has to be initialized before calling TestApp.start() or
       TestApp.unFreeze() as application can strat Timer in this call itself.
       Configuring Timer after these calls will result in wrong timer expiry
       notifications to application */
    PDSetTimeAndTick();

    /* Update the global copy of the URL where the FDR came from. Used
    in native implementation of nds.core.Environment */
    gFDRUrl = PDalloc((u32)strlen((char *)szURL)+1);
    if (gFDRUrl != NULL)
    {
        strcpy ((char *)gFDRUrl, (char *)szURL);
        gMicrochaiFGArea = area_tag;
        gMicrochaiBGArea = offscreen_area_tag;

#ifndef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
#ifdef HD_GRAPHICS
	 if(ENGAPISystemisGraphicsPlaneReConfigRequired())
	 {
        EPGE_DBG(("MicroChai_show -> calling  RecreateOSDInSDMode() "));
		RecreateOSDInSDMode();
	 }
#endif /* HD_GRAPHICS */
#else
#if ((defined WIN32) && (defined HD_GRAPHICS))
	 if(ENGAPISystemisGraphicsPlaneReConfigRequired())
	 {
		RecreateOSDInSDMode();
	  }
#endif
#endif
#ifdef COVERT_FP_EX
        CA_UpdateInputResolution();
#endif
         area_tag = gMicrochaiFGArea;
         offscreen_area_tag = gMicrochaiBGArea;
        /* Need to clear the area before giving it to the application   */
        APIClearArea(area_tag, 0);
        APIClearArea(offscreen_area_tag, 0);
        APIShowArea(area_tag, TRUE);
        APPMGRInvokeOperation(APPMGR_CB_IMAGE_RUNNING_FROM_RAM, &image_running_from_ram);
#ifdef ENABLE_EPG_RELOAD
	if(strstr(szURL,"ffs") != NULL || strstr(szURL,"http") != NULL)/* This is done to handle http case in the below conditional switch. Else it always takes the file: path */
	{
		image_running_from_ram = FALSE;
	}
#endif
    /* EPG Update Application runs from FFS. It does not run from RAM. Hence setting image_running_from_ram to FALSE */
    if(is_epg_update_app == TRUE){
        image_running_from_ram = FALSE;
    }
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
    if(NULL != strstr((char *)szURL, "dsmcc:")){
       image_running_from_ram = FALSE;
    }
#endif
        EPGE_DBG(("%s : attempt to open URL %s", VM_PUBLIC_NAME, szURL));
#ifdef _DEBUG
        /* Print Memory Status in Debug mode */
        PDPrintMemoryStatus();
#endif /* _DEBUG */

#ifdef FEATURE_OVERLAY_APP
        status = APPMGRPushRunHandlerList(evnt_hndl_start);
#else
        status = APPMGR_SetHandlerList(evnt_hndl_start);
#endif /* FEATURE_OVERLAY_APP */

#ifdef FEATURE_EPG_FREEZE_ON_ITV_TRANSITION
        /*
         *  FREEZING EPG: While EPG shutdown, Heap & VM Engine data of EPG
         *    is cached and ITV application is launched as existing.
         *  UNFREEZING EPG: While EPG launch, if the Heap & VM Engine data
         *    of EPG has been cached (using freeze), the cached data is used
         *    to launch back the EPG
         *  This feature requires, specific EPG implementation of freeze() &
         *  unFreeze() APIs in TestApp.java and extra CORE heap memory based
         *  on the projects.
         *  Has to be used along with light weight davinci implementations for
         *  DV2 or DV3 (CQ249459)
         *  The setjmp() will be used before unfreezeing, since any VM Engine
         *  failure will result in relaunch of VM Engine freshly as per the
         *  existing implementation.
         */
        error = (i32)setjmp(gLongjmpBuf);
        if ((error == 0) && (is_java_epg == TRUE)  && (f_freezed_mchai_gp != NULL))
        {
            EPGE_DBG(("MicroChai_show -> Calling unfreeze"));
            /* call complete shutdown to reset the timer delay values */
            com_nds_core_services_complete_shutdown();
            MicroChai_unfreeze(image_running_from_ram);
        }
        else
#endif /* FEATURE_EPG_FREEZE_ON_ITV_TRANSITION */
        {
            if (status == OK)
            {
                if((szURL != NULL) &&
                    ((strncmp((const char*)szURL, (const char*)FFS_SCHEMA, strlen((const char*)FFS_SCHEMA)) == 0) || is_epg_update_app))
                {
                    FFS_ERROR IOerror = FFS_ERR_OK;
                    ULONG fileHandle = -1;
                    ULONG file_size = 0;
                    const UBYTE* file_name = NULL;
                    fFDRBufferAllocated = FALSE;

                    if(is_epg_update_app)
                    {
                         file_name = (const UBYTE *)(szURL + strlen((const char*)FFS_SCHEMA_NEW));
                    }
                    else
                    {
                         file_name = (const UBYTE *)(szURL + strlen((const char*)FFS_SCHEMA));
                    }
                    IOerror = APIFFS_Open(file_name,O_RDONLY,0,FALSE,&fileHandle,0);
                    if(IOerror == FFS_ERR_OK)
                    {
                        IOerror = APIFFS_GetFileSize((const ULONG)fileHandle, &file_size);
                        if(IOerror == FFS_ERR_OK)
                        {
                            UBYTE *buffer = PDalloc((size_t)file_size);
                            if(buffer !=NULL)
                            {
                                IOerror = APIFFS_Read((const ULONG)fileHandle, 0, buffer, &file_size);
                                if(IOerror == FFS_ERR_OK)
                                {
#ifdef FEATURE_GIRGIT_MANAGER
                                    AllocateFDRBuffer(is_epg_update_app, buffer, file_size, &gim_epg_update_info);
#else
                                    fFDRBuffer =buffer;
                                    fFDRBufferAllocated = TRUE;
#endif

                                    if(fFDRBufferAllocated == TRUE)
                                    {
                                        ExecuteFDR();
                                    }
                                    else
                                    {
                                        EPGE_ERROR_DBG(("MicroChai_show -> IOerror:0x%x  APIFFS_Read failed while getting file data from ffs\n", IOerror));
                                    }
                                }
                                else
                                {
                                    PDfree(buffer);
                                    EPGE_ERROR_DBG(("MicroChai_show -> APIFFS_Read failed while getting fdr file data from ffs. IOerror:0x%x\n", IOerror));
                                }
                            }
                            else
                            {
                                EPGE_ERROR_DBG(("MicroChai_show -> Memory allocation failed for fdr data. IOerror:0x%x\n", IOerror));
                            }
                        }
                        else
                        {
                            EPGE_ERROR_DBG(("MicroChai_show -> APIFFS_GetFileSize failed while getting file data from ffs. IOerror:0x%x\n", IOerror));
                        }
                        APIFFS_Close(fileHandle);
                        fileHandle = -1;
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("MicroChai_show -> APIFFS_Open failed while getting file data from ffs. IOerror:0x%x\n", IOerror));
                    }
#ifdef FEATURE_GIRGIT_MANAGER
                    if((is_epg_update_app) &&
                        (f_usErrorCode != APPMGR_ERROR_NONE  || IOerror != FFS_ERR_OK || fFDRBufferAllocated == FALSE))
                    {

                        /* 1. (f_usErrorCode != APPMGR_ERROR_NONE) => It means that there was some error in executing the Fdr (ExecuteFdr() method).
                         *                                            It could be because that the Fdr was corrupt.
                         * 2. (IOerror != FFS_ERR_OK) => It means that an error has occurred when trying to open and read the Fdr file.
                         * 3. (uncomp_status != OK) => It means that there was an error in uncompressing the compressed Fdr.
                         *
                         * If any of these happen, it means that the Fdr in the EPG Update is corrupt. The following action has to be taken:
                         *      1. Remove the EPG Update from the STB.
                         *      2. Reboot the STB.
                         * For this purpose a notification is sent to Girgit Manager, as this component is the one that deals with EPG Update.
                         */
                        EPGE_ERROR_DBG(("MicroChai_show -> f_usErrorCode:0x%x, IOerror:0x%x, fFDRBufferAllocated:0x%x", f_usErrorCode,IOerror, fFDRBufferAllocated));
                            EPGE_ERROR_DBG(("MicroChai_show -> Error in loading EPG. Sending notification to GiM to reboot STB"));

                            GiMAPIGirgitManagerHandleEPGUpdateAppLoadError();
                    }
#endif
                    }
                    else if((is_java_epg == TRUE) && (image_running_from_ram == TRUE))
                    {
                        APPMGRInvokeOperation(APPMGR_CB_GET_APP_FDR, &fFDRBuffer);
                        EPGE_DBG(("MicroChai_show -> Calling ExecuteFDR"));
                        ExecuteFDR();
                    }
                    else if(NULL != szURL &&!strstr((char *)szURL, ".fdr"))
                    {
                        status = ERROR;
                        APIGetURLSchemeType(szURL, &url_type);
                        EPGE_DBG(("MicroChai_show : szURL %s, url_type %d",szURL,url_type));
                        if(URL_SCHEME_DVB == url_type)
                        {
#ifndef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
                        	EPGE_DBG(("MicroChai_show : tuning..."));
                        	if(APPMGR_ERROR_NONE == APPMGRHandleDVBURL(szURL))
                        	{
                        	   status = OK;
                        	}
#endif/*no need for an 'else', it is handled in JNI layer.*/
                        }
                    }
                    else
                    {
                        /* Request the FDR file from the OFS */
                        EPGE_DBG(("MicroChai_show -> Request for FDR file from OFS"));
#if defined(ENABLE_CMAF_LOGS)
                        syslog(LOG_INFO, "mchai MicroChai_show -> Request for FDR file from OFS file:%s",szURL);
#endif

                        status = APIOfsObjectOpen ((UBYTE *)szURL, (UBYTE *)"r", 0, &fFDRTag);
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
                        f_usErrorCode = APPMGR_ERROR_NONE;
                        if(NULL != strstr((char *)szURL, "linuxfs:"))
                        {
                            if (status == OK)
                            {
                                status = ReadFDRFromOFS(szURL);
                                if(status == OK)
                                {
                                    if(fFDRBufferAllocated == TRUE)
                                    {
                                        EPGE_DBG(("MicroChai_show -> Calling ExecuteFDR with f_usErrorCode:0x%x \n",f_usErrorCode));
                                        status = ExecuteFDR();
                                        if(status != OK)
                                        {
                                            EPGE_ERROR_DBG(("MicroChai_show -> Status:0x%x  ExecuteFDR FAILED from LINUX FS\n", status));
                                        }
                                    }
                                    else
                                    {
                                        status = ERROR;
                                        EPGE_ERROR_DBG(("MicroChai_show -> Status:0x%x  ExecuteFDR() not called bcz fFDRBufferAllocated is FALSE\n", status));
                                    }
                                }
                                else
                                {
                                    EPGE_ERROR_DBG(("MicroChai_show -> ReadFDRFromOFS() FAILED status:0x%x",status ));
                                }
                            }
                            else
                            {
                                EPGE_ERROR_DBG(("MicroChai_show -> Status:0x%x  APIOfsObjectOpen failed for FDR Data for LinuxFS\n", status));
                            }
                        }
                        else if(image_running_from_ram == TRUE)
                        {
                           APPMGRInvokeOperation(APPMGR_CB_GET_APP_FDR, &fFDRBuffer);
                           EPGE_DBG(("MicroChai_show -> Calling ExecuteFDR with f_usErrorCode:0x%x \n",f_usErrorCode));
                           status = ExecuteFDR();
                        }

                        if ( f_usErrorCode != APPMGR_ERROR_NONE )
                        {
                            status = ERROR;
                            EPGE_ERROR_DBG(("MicroChai_show -> f_usErrorCode:0x%x Failed to execute the fdr\n", f_usErrorCode));
                            f_usErrorCode = APPMGR_ERROR_NONE;
                        }

#endif
                    }
#ifdef FEATURE_MCHAI_DEBUGGER
#ifdef ENABLE_EPG_RELOAD
		if(strstr(szURL,"http")!=NULL || strstr(szURL,"ffs")!=NULL)
		{
			UBYTE rheurl[50];
			int len;
			strcpy(rheurl,szURL);
			len = strlen(rheurl);
			rheurl[len-3]='r';
			rheurl[len-2]='h';
			rheurl[len-1]='e';

			EPGE_DBG(("MicroChai_show rheURL = %s\n",rheurl));

			if(strstr(szURL,"http")!=NULL)
			{
				status = APIOfsObjectOpen ((UBYTE *)rheurl, (UBYTE *)"r", 0, &fRHETag);
				EPGE_DBG(("MicroChai_show - APIOfsObjectOpen() for RHE returned status : %d\n",status));
			}
			else // for ffs schema
			{
				FFS_ERROR IOerror = FFS_ERR_OK;
				ULONG fileHandle = -1;
				ULONG file_size = 0;
				IOerror = APIFFS_Open((const UBYTE *)(rheurl + strlen((const char*)FFS_SCHEMA)),O_RDONLY,0,FALSE,&fileHandle,0);
				if(IOerror == FFS_ERR_OK)
				{
					EPGE_DBG(("MicroChai_show - APIFFS_Open done for file = %s\n",(const UBYTE *)(rheurl + strlen((const char*)FFS_SCHEMA))));
					IOerror = APIFFS_GetFileSize((const ULONG)fileHandle, &file_size);
					if(IOerror == FFS_ERR_OK)
					{
						EPGE_DBG(("MicroChai_show - APIFFS_GetFileSize  size=%lu\n",file_size));
						reheat_buf = PDalloc((size_t)file_size);
						if(reheat_buf != NULL)
						{
							IOerror = APIFFS_Read((const ULONG)fileHandle, 0, reheat_buf, &file_size);
							if(IOerror != FFS_ERR_OK)
							{
								EPGE_ERROR_DBG(("MicroChai_show - APIFFS_Read failed while getting file data from ffs\n"));
							}
						}
						else
						{
							EPGE_ERROR_DBG(("MicroChai_show - Memory allocation failed for rhe data\n"));
						}
					}
					else
					{
						EPGE_ERROR_DBG(("MicroChai_show - APIFFS_GetFileSize failed while getting file data from ffs\n"));
					}
					APIFFS_Close(fileHandle);
					fileHandle = -1;
				}
				else
				{
					EPGE_ERROR_DBG(("MicroChai_show - APIFFS_Open failed while getting file data from ffs\n"));
				}
			}
		}
		else
		{
#endif
                    /* get the reheat data from filelist.c */
                    APPMGRInvokeOperation(APPMGR_CB_GET_APP_RHE, &reheat_buf);
#ifdef ENABLE_EPG_RELOAD
		}
#endif
#endif
            }
        }
        if (status != OK)
        {
            PDfree(gFDRUrl);
            gFDRUrl = NULL;
			/* fdr could not be opened successfully. Reset the app type value*/
            if(ENGAPIStatesGetApplicationType() != tempapp_type)
            {
				APPMGRInvokeOperation(APPMGR_CB_SET_APP_TYPE, &tempapp_type);
			}
        }
        else
        {
            /* The object has been successfuly requested so turn on the hour glass. The hour glass
               configuration used is the default on VM startup, as set by the EPG or other interactive engine previously */
            if(is_java_epg == TRUE)
            {
                EPGE_DBG(("MicroChai_show -> Application type - EPG"));
            }
            else
            {
				EPGE_DBG(("MicroChai_show -> Application type - ITV"));
                APPMGRShowHourGlass(TRUE);
            }
            application_running_status = OK;
        }
    }
#ifdef FEATURE_OVERLAY_APP
    APPMGRRegisterApplicationStateChangeHandler(fMicrochaiAppTag, (APPENG_STATE_CHANGE_HANDLER)NotifyJava_AppStateChangeHandler);
#endif
#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
    if (OK != application_running_status)
    {
        GRE_SendApplicationRunningEvent(application_running_status);
    }
    else
    {
        /* event running will be informed at java execution time  */
	EPGE_DBG(("MicroChai_show -> Event running will be informed at java execution time "));
    }
#endif /*FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION*/

    APICAHandleResolutionUpdateForScrollFP();

    EPGE_DBG(("MicroChai_show -> status = %d", status));

    EPGE_EXIT_DBG(("MicroChai_show"));

    return status;
}

STATUS Microchai_AppMgr_Hide(APPMGR_ApplicationHandle appHandle, APPMGR_APP_DESTROY_PARAMS *appDestroyParams)
{

       EPGE_ENTRY_DBG(("Microchai_AppMgr_Hide"));
	EPGE_DBG(("[MHK]Microchai_AppMgr_Hide:: Enter f_mchai_state[%d]", f_mchai_state));
#ifndef FEATURE_CMAF_2_0
	if((f_mchai_state == MCHAI_STATE_ITV))
	{
		USHORT err_code_ams;
    		BOOLEAN appTransitionLoggingEnabled = FALSE;
		err_code_ams = (USHORT) VM_GetLastErrorCode();

	    APPAMS_IsTransitionLoggingEnabled(&appTransitionLoggingEnabled);
	    if(appTransitionLoggingEnabled)
	    {
	    	EPGE_DBG(("[MHK]Microchai_AppMgr_Hide:: APPAMS_SignalShutdown"));
	        EPGE_DBG((" %s : APPAMS signal shutdown", VM_PUBLIC_NAME));
	        APPAMS_SignalShutdown(err_code_ams);
	    }
	}
#endif
    EPGE_DBG((" %s : hide called", VM_PUBLIC_NAME));
	#ifdef ENABLE_EPG_RELOAD
		EPGE_DBG(("Microchai_AppMgr_Hide -> calling GIRGITMANAGER_UnInit (ENABLE_EPG_RELOAD)"));
		GIRGITMANAGER_UnInit();
	#endif

#ifdef _DEBUG
    /* Print Memory Status in Debug mode */
    PDPrintMemoryStatus();
#endif /* _DEBUG */

#ifndef FEATURE_CMAF_2_0
#ifdef FEATURE_EPG_FREEZE_ON_ITV_TRANSITION
    /*
     *  FREEZING EPG: While EPG shutdown, Heap & VM Engine data of EPG
     *    is cached and ITV application is launched as existing.
     *  UNFREEZING EPG: While EPG launch, if the Heap & VM Engine data
     *    of EPG has been cached (using freeze), the cached data is used
     *    to launch back the EPG
     *  This feature requires, specific EPG implementation of freeze() &
     *  unFreeze() APIs in TestApp.java and extra CORE heap memory based
     *  on the projects.
     *  Has to be used along with light weight davinci implementations for
     *  DV2 or DV3 (CQ249459)
     */
    if ((f_mchai_state == MCHAI_STATE_EPG) || (f_mchai_state == MCHAI_STATE_EPG_UNFREEZE_MODE))
    {
		EPGE_DBG(("Microchai_AppMgr_Hide -> Calling freeze"));
        MicroChai_freeze();
		APPSTATE_SetInteractiveFonts();
    }
    else
#endif /* FEATURE_EPG_FREEZE_ON_ITV_TRANSITION */
#endif /* FEATURE_CMAF_2_0 */
    {
        EPGE_DBG(("Microchai_AppMgr_Hide -> calling abort"));
        MicroChai_abort(FALSE) ;
    }

#ifdef FEATURE_OVERLAY_APP
    EPGE_DBG((" %s : Pop run handler list", VM_PUBLIC_NAME));
    APPMGRPopRunHandlerList();
#endif /* FEATURE_OVERLAY_APP */

    EPGE_DBG((" %s : calling APIDavinci_CloseDownEngine", VM_PUBLIC_NAME));
    APIDavinci_CloseDownEngine();


    /* Has to be done before APPMGRHideComplete
       Has to be done after coremain_shutdown */
    f_mchai_state = MCHAI_STATE_SHUTDOWN;

    /* gFDRUrl is allocated before the OFS handler is installed. If the iPG kills the
       app BEFORE the OFS object acquired event, then this will not be freed. Free it now */
    EPGE_DBG((" %s : unregister all dynamic fonts", VM_PUBLIC_NAME));
    APPMGRUnregisterAllDynamicFonts();

    EPGE_DBG((" %s : reset next application url", VM_PUBLIC_NAME));
    resetNextApplicationURLandParams();
	#ifdef ENABLE_EPG_RELOAD
		EPGE_DBG(("Microchai_AppMgr_Hide -> calling GIRGITMANAGER_Init (ENABLE_EPG_RELOAD)"));
		GIRGITMANAGER_Init();
	#endif

    APPMGRHideComplete(appHandle, appDestroyParams);

    EPGE_EXIT_DBG(("Microchai_AppMgr_Hide"));

    return OK;
}

STATUS Microchai_AppMgr_Version(UBYTE **version)
{
    EPGE_ENTRY_DBG(("Microchai_AppMgr_Version"));

    if (version != NULL)
    {
        *version = (UBYTE *)Microchai_GetVersion();
    }

    EPGE_EXIT_DBG(("Microchai_AppMgr_Version"));

    return OK;
}

STATUS Microchai_AppMgr_State(APPMGR_ApplicationHandle appHandle, APPMGR_APPLICATION_STATE *state)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("Microchai_AppMgr_State"));

    if (state != NULL)
    {
        /* The VM Engine has no concept of state so flag that we are
           idle to indicate that we can be shutdown at any point */
        *state = APPMGR_APPLICATION_STATE_IDLE;

        status = OK;
    }

    EPGE_EXIT_DBG(("Microchai_AppMgr_State"));

    return status;
}

STATUS Microchai_AppMgr_Start(APPMGR_ApplicationHandle appHandle, APPMGR_START_DATA *start)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("Microchai_AppMgr_Start"));

    if (start != NULL)
    {
#ifdef FEATURE_OVERLAY_APP
        if (start->is_overlay_app == TRUE)
        {
            /* Overlay Application of Java is not supported as of now */
            status = ERROR;
        }
        else
#endif /* FEATURE_OVERLAY_APP */
        {

		if(gAppName != NULL)
		{
			PDfree(gAppName);
			gAppName = NULL;
		}

            status = MicroChai_show(start->szStartURL ,
                                    start->area_tag ,
                                    start->offscreen_area_tag) ;


		if(start->appName != NULL)
		{
			gAppName = PDalloc((u32)strlen((char *)start->appName)+1);
			if (gAppName != NULL)
			{
				strcpy ((char *)gAppName, (char *)start->appName);
				gAppName[strlen((char *)start->appName)] = 0;
			}
		}
        }
    }
    EPGE_DBG(("Microchai_AppMgr_Start -> status = %d", status));

    EPGE_EXIT_DBG(("Microchai_AppMgr_Start"));

    return status;
}

STATUS Microchai_AppMgr_ReDraw(APPMGR_APP_REDRAW_PARAMS *reDrawParams)
{
    return OK;
}

STATUS Microchai_AppMgr_Terminate(void)
{
    return OK;
}

STATUS Microchai_AppMgr_HandleTrigger(APPMGR_APP_TRIGGER_PARAMS *triggerParams)
{
    /* CQ8908 - handle a start URL. Will get here if the Java app did
       not explicitly handle the trigger. */
    UBYTE *szURL = NULL;
    PL_OFS_START_URL_TRIGGER *pl_trigger = NULL;
    APPMGR_SHOW_DATA appmgr_show_data;
    EPGE_ENTRY_DBG(("Microchai_AppMgr_HandleTrigger"));

    if(triggerParams != NULL)
    {
        pl_trigger = (PL_OFS_START_URL_TRIGGER *)triggerParams->payload;
    }

    if ((pl_trigger!=NULL) && (pl_trigger->payload_len!=0))
    {
        szURL = APIMalloc(pl_trigger->payload_len);
        if(szURL != NULL)
        {
#ifdef FEATURE_APPLICATION_SIGNING
            BOOLEAN hashfile_required = FALSE;
            STATUS status  = APPMGRGetHashfileConfiguration(&hashfile_required);
#endif /*FEATURE_APPLICATION_SIGNING*/

		#ifdef MHDK_STBS
			APPMGRGetiAppURL(pl_trigger->tag, szURL, pl_trigger->payload_len);
		#else
            APIOfsReadStartUrlTriggerPayload(pl_trigger->tag, szURL, pl_trigger->payload_len);
		#endif
            APPMGRClearApplicationStack();

            EPGE_DBG(("Microchai_AppMgr_HandleTrigger -> URL = 0x%x", szURL));
            appmgr_show_data.url 			= szURL;
            appmgr_show_data.engineType 	= APPMGR_ENGINE_TYPE_LEGACY;
            appmgr_show_data.appType 		= APPMGR_CONTENT_TYPE_UNKNOWN;
            appmgr_show_data.appName 		= NULL;
 #ifdef FEATURE_APPLICATION_SIGNING
                if(status == OK && hashfile_required == TRUE  )
                {
#ifdef WIN32
/* CQ#285548 - Application signing is not working if Java application is loading on a sequence */
                        APPMGRSetApplicationSigningAction(ACTION_SHOW_APPLICATION);
                        APIInitAppVerification(szURL);
#else
/* CQ#450308 - Game portal does not launch when launched from iPortal */
                    if(APIIsVerificationRequestSent(szURL) == FALSE)
                    {
                        APPMGRSetApplicationSigningAction(ACTION_SHOW_APPLICATION);
                        APIInitAppVerification(szURL);
                    }
#endif

                }
                else
                {

                    APPMGRShowApplication(appmgr_show_data);
                }
#else
            APPMGRShowApplication(appmgr_show_data);
#endif /*FEATURE_APPLICATION_SIGNING*/
            APIFree(szURL);
        }
    }

    EPGE_EXIT_DBG(("Microchai_AppMgr_HandleTrigger"));

    return OK;
}

STATUS Microchai_AppMgr_ErrorCode(APPMGR_ApplicationHandle appHandle, APPMGR_APP_ERROR_CODE_PARAMS *errorCodeParams)
{
    if (errorCodeParams!= NULL && errorCodeParams->errorCode != NULL)
    {
        *(errorCodeParams->errorCode) = f_usErrorCode;
    }
    return OK;
}

STATUS Microchai_AppMgr_HandleLowMemory(APPMGR_APP_LOW_MEMORY_PARAMS *lowMemoryParams)
{
    if (g_mchai_gp != NULL)
    {
        collect_garbage(g_mchai_gp);
    }
    return OK;
}
/* Called by host application during system startup */
STATUS AppMgr_Microchai_Init(void)
{
    STATUS status;
    APPMGR_ENGINE_CALLBACKS engineCallbacks = {
                                     Microchai_AppMgr_Version,
                                     Microchai_AppMgr_State,
                                     Microchai_AppMgr_Start,
                                     Microchai_AppMgr_Hide,
                                     Microchai_AppMgr_ReDraw,
                                     Microchai_AppMgr_HandleTrigger,
                                     Microchai_AppMgr_ErrorCode,
                                     Microchai_AppMgr_HandleLowMemory,
									 NULL,NULL,NULL
    };
	/* CQ#482960 - Below registration portion is for CEPG where AppEngine will not be the part of project*/
	if(g_epge_comp_id == INVALID_COMP_ID)
	{
		APPDebugRegisterCompXDebug("EPGE",&g_epge_comp_id);
	}

    EPGE_ENTRY_DBG(("AppMgr_Microchai_Init"));
    status = APPMGRRegister (APPMGR_CONTENT_TYPE_JAVA, APPMGR_ENGINE_TYPE_LEGACY, &fMicrochaiAppTag);
    if (status == OK)
    {
        status = APPMGRSetCallbacks (fMicrochaiAppTag,&engineCallbacks);
    }

    EPGE_DBG(("AppMgr_Microchai_Init -> status = %d", status));

    EPGE_EXIT_DBG(("AppMgr_Microchai_Init"));

    return status;
}


/*****************************************************************************
*
* Function Name : mchai_handle_booking_reminder_signal
* Description   : This is the registered callback for APPMGR_CB_BOOK_SIGNALITVREMINDER
*                 Calls the app manager reminder handler which stores the
*                 reminder. Then sets a marker event which we'll get later
*                 to allow us to retrieve the stored event and deal with it.
*
* Parameters    : standard callback parameters
*
* Returns       : status
*
*****************************************************************************/
static STATUS mchai_handle_booking_reminder_signal(ULONG interface_identifier, void *params)
{
    STATUS status;

    EPGE_ENTRY_DBG(("mchai_handle_booking_reminder_signal"));

    status = APPMGRHandleBookingReminderSignal(interface_identifier, params);
    if (status == OK)
    {
        status = APISetMarkerEvent(MARKER_BOOKING_REMINDER);
    }

    EPGE_DBG(("mchai_handle_booking_reminder_signal -> status = %d", status));
    EPGE_EXIT_DBG(("mchai_handle_booking_reminder_signal"));

    return status;
}


/*****************************************************************************
*
* Function Name : ExecuteFDR
* Description   :
*
* Parameters    :
*
* Returns       : status
*
*****************************************************************************/

/* start processing fdr major and minor version no.s,
 * do any byte swap if necessary, and start up and execute
 * mchai interpreter. */
static STATUS ExecuteFDR(void)
{
    STATUS      status          = OK;
    BOOLEAN     bAttemptLaunch  = FALSE;
    i32         retval;

#ifdef BOOT_UP_PERFORMANCE_LEVEL1
   ULONG os_ticks = 0;
#endif
    EPGE_ENTRY_DBG(("ExecuteFDR"));
   #ifdef BOOT_UP_PERFORMANCE_LEVEL1
   APIGetOSTime(&os_ticks);
   EPGE_BOOT_UP_PERFORMANCE_DBG(("\n>%d> ExecuteFDR called\n",os_ticks));
   #endif

    MicroChai_ProcessFDRFormat(fFDRBuffer,&bAttemptLaunch);

    EPGE_DBG((" Current version of EpgEngine = %s", GetMHCoreEPGEngVersion()));

    if(((FDHeader *)fFDRBuffer)->vm_version != 0)
    {
        /*VMEngine Version in fdr is stored in following manner
        1st byte - major version
        2nd byte - mid version
        3rd byte - minor version
        4th byte - minimum version*/
        char *BytePtr = (char *)&((FDHeader *)fFDRBuffer)->vm_version;
        if(BytePtr != NULL)
        {
			EPGE_DBG((" Application fdr built using EpgEngine Version:%d.%d.%d.%d version = %u",
				*BytePtr, *(BytePtr + 1), *(BytePtr + 2), *(BytePtr + 3) , ((FDHeader *)fFDRBuffer)->vm_version));
		}
    }
    else
    {
        EPGE_DBG((" Application fdr built using EpgEngine Version:Version not found "));
    }

    if (bAttemptLaunch == TRUE)
    {
        if (((FDHeader *)fFDRBuffer)->major_version == FD_MAJOR_VERSION)
        {
            if (
                (((FDHeader *)fFDRBuffer)->minor_version == FD_MINOR_VERSION) ||
                /* Handle backwards compatability - CQ10938 & CQ11088.
                   Read both 2.2 & 2.3 version FDR files */
                (((FDHeader *)fFDRBuffer)->minor_version == 2) ||
                /* FDR reader 2.4 can read 2.2, 2.3 & 2.4 FDR formats */
                (((FDHeader *)fFDRBuffer)->minor_version == 3) ||
                /* FDR reader 2.5 can read 2.2, 2.3, 2.4 & 2.5 FDR formats */
                (((FDHeader *)fFDRBuffer)->minor_version == 4) ||
                /* FDR reader 2.6 can read 2.2, 2.3, 2.4, 2.5 & 2.6 FDR formats */
                (((FDHeader *)fFDRBuffer)->minor_version == 5) ||
                /* FDR reader 2.7 can read 2.2, 2.3, 2.4, 2.5, 2.6 & 2.7 FDR formats */
                (((FDHeader *)fFDRBuffer)->minor_version == 6) ||
                /* FDR reader 2.7 can read 2.2, 2.3, 2.4, 2.5, 2.6 & 2.7 FDR formats */
                (((FDHeader *)fFDRBuffer)->minor_version == 7) ||
                /* FDR reader 2.7 can read 2.2, 2.3, 2.4, 2.5, 2.6, 2.7 & 2.8 FDR formats */
                (((FDHeader *)fFDRBuffer)->minor_version == 8) ||
                /* FDR reader 2.7 can read 2.2, 2.3, 2.4, 2.5, 2.6, 2.7 & 2.8 & 2.9 FDR formats */
                (((FDHeader *)fFDRBuffer)->minor_version == 9) ||
				/* FDR reader 2.11 can read 2.2, 2.3, 2.4, 2.5, 2.6, 2.7 & 2.8 & 2.9 & 2.10 FDR formats */
                (((FDHeader *)fFDRBuffer)->minor_version == 10) ||
                (((FDHeader *)fFDRBuffer)->minor_version == 11) ||
                (((FDHeader *)fFDRBuffer)->minor_version == 12) ||
                (((FDHeader *)fFDRBuffer)->minor_version == 13)
               )

            {
#ifdef FEATURE_OVERLAY_APP
                APPMGRPopRunHandlerList();
                status = APPMGRPushRunHandlerList(evnt_hndl_run);
#else
                status = APPMGR_SetHandlerList(evnt_hndl_run);
#endif /* FEATURE_OVERLAY_APP */

                EPGE_RAW_DBG((" FDR WAS BUILT WITH Version:%d.%d, CURRENT FDCON Version:%d.%d \n",
                 ((FDHeader *)fFDRBuffer)->major_version, ((FDHeader *)fFDRBuffer)->minor_version, FD_MAJOR_VERSION, FD_MINOR_VERSION));

                status = APPMGRRegisterServiceHandlerCallbacks(ServiceStatusHandler);

                /* Claim control of the fullscreen OSD before we startup Davinci */
                APPMGRSetInteractiveRunningStatus(TRUE);

                APIDavinci_StartEngine(gMicrochaiFGArea,gMicrochaiBGArea);

                PDstartup();
                APPMGRRestoreUserMuteStatusIfRequired();
                retval = mchai_execute(fFDRBuffer, NULL, 0);

                if (retval != MCErr_no_error)
                {
                    /* Shutdown Java on error, but no need
                       to exit all interactive, just this app. */
                    f_usErrorCode = APPMGR_ERROR_UNKNOWN;
                }
            }
            else
            {
                EPGE_ERROR_DBG((" %s failed - FDR file has incorrect minor version number (got %d, expected %d)",VM_PUBLIC_NAME,
                          ((FDHeader *)fFDRBuffer)->minor_version,
                          FD_MINOR_VERSION));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("%s failed - FDR file has incorrect major version number (got %d, expected %d)", VM_PUBLIC_NAME,
                      ((FDHeader *)fFDRBuffer)->major_version,
                      FD_MAJOR_VERSION));
        }
    }

    EPGE_DBG(("ExecuteFDR -> status = %d", status));

    EPGE_EXIT_DBG(("ExecuteFDR"));

    #ifdef BOOT_UP_PERFORMANCE_LEVEL1
    APIGetOSTime(&os_ticks);
    EPGE_BOOT_UP_PERFORMANCE_DBG(("\n>%d> ExecuteFDR complete\n",os_ticks));
    #endif
    return status;
}
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
static STATUS ReadFDRFromOFS(UBYTE *url)
{
    OFS_OBJECT_ATTRIBUTES attributes;
    ULONG file_size = 0;
    UBYTE *fileData = NULL;
    STATUS  status = ERROR;

    EPGE_ENTRY_DBG(("ReadFDRFromOFS"));

    status = APIOfsGetObjectAttributes(url,&attributes);
    if(status == OK)
    {
        file_size = attributes.object_size.data[0];
        EPGE_DBG(("ReadFDRFromOFS: file_size[%d]", file_size));
        fileData = PDalloc(file_size);
        if(fileData != NULL)
        {
            status = APIOfsObjectReadData(fFDRTag,fileData,file_size,TRUE,&file_size);
            if(status == OK)
            {
                fFDRBuffer = fileData;
                fFDRBufferAllocated = TRUE;
            }
            else
            {
                EPGE_ERROR_DBG(("ReadFDRFromOFS -> Status:0x%x  OFS Read failed while getting file data from LINUX FS\n", status));
            }
        }
        else
        {
            status = ERROR;
            EPGE_ERROR_DBG(("ReadFDRFromOFS -> Status:0x%x  Memory Allocation failed for FDR Data for LinuxFS\n", status));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ReadFDRFromOFS -> Status:0x%x  APIOfsGetObjectAttributes failed for LinuxFS\n", status));
    }

    EPGE_DBG(("ReadFDRFromOFS -> status = %d", status));

    EPGE_EXIT_DBG(("ReadFDRFromOFS"));
    return status;
}
#endif

#ifdef FEATURE_APPLICATION_SIGNING

/*****************************************************************************
*
* Function Name : MicroChai_ProcessHashfileStatus
* Description   :
*
* Parameters    :
*
* Returns       : status
*
*****************************************************************************/
STATUS MicroChai_ProcessHashfileStatus(UBYTE *szURL)
{
    BOOLEAN hashfile_required = FALSE;
    STATUS status = OK;

    EPGE_ENTRY_DBG(("MicroChai_ProcessHashfileStatus"));

    status = APPMGRGetHashfileConfiguration(&hashfile_required);

    if(status != OK)
    {
        EPGE_EXIT_DBG(("MicroChai_ProcessHashfileStatus"));
        return APPSIGN_HASHFILE_CONF_FAILED;

    }

    if(hashfile_required == FALSE)
    {
        EPGE_EXIT_DBG(("MicroChai_ProcessHashfileStatus"));
        /* It must return OK as this feature is not enabled */
        return OK;

    }

    status = APIGetHashfileStatus(&fHashfileStatus);

    if (status == OK )
    {
        switch (fHashfileStatus)
        {
            case HASHFILE_VALID:
                status = OK;    /* continue to load the application */
            break;

            case HASHFILE_INVALID:  /* exit */
                status = APPSIGN_HASHFILE_INVALID;
            break;

            case HASHFILE_NOT_ACQUIRED:
                /* shutdown the engine */
                status = APPSIGN_HASHFILE_NOT_ACQUIRED;
            break;

            case HASHFILE_ACQUISITION_IN_PROGRESS:
                status = OK;
                break;

            default:
                status = APPSIGN_HASHFILE_STATUS_UNKNOWN;
            break;
        }
    }
    else
    {
        fHashfileStatus = HASHFILE_INVALID;
    }

    EPGE_DBG(("MicroChai_ProcessHashfileStatus -> Hash file status = %d, status = %d", fHashfileStatus, status));
    EPGE_EXIT_DBG(("MicroChai_ProcessHashfileStatus"));

    return status;

}

/*****************************************************************************
*
* Function Name : MicroChai_ValidateFileData
* Description   :
*
* Parameters    :
*
* Returns       : status
*
*****************************************************************************/

STATUS MicroChai_ValidateFileData(UBYTE *szURL, UBYTE *data_buffer, ULONG data_size)
{
    STATUS status = APPSIGN_VALIDATION_FAILURE;

    BOOLEAN hashfile_required = TRUE;

    EPGE_ENTRY_DBG(("MicroChai_ValidateFileData"));

    status = APPMGRGetHashfileConfiguration(&hashfile_required);

    EPGE_DBG(("MicroChai_ValidateFileData -> fHashfileStatus = %d, hashfile_required = %s", fHashfileStatus, (hashfile_required ? "TRUE" : "FALSE")));

    if(status != OK)
    {
        EPGE_DBG(("MicroChai_ValidateFileData -> status = %d", status));
        EPGE_EXIT_DBG(("MicroChai_ValidateFileData"));
        return status;
    }

    if ((fHashfileStatus == HASHFILE_VALID) && hashfile_required)
    {
      status = APIValidateFile(szURL,data_buffer,data_size );
    }

    EPGE_DBG(("MicroChai_ValidateFileData -> status = %d", status));

    EPGE_EXIT_DBG(("MicroChai_ValidateFileData"));

    return status;
}


#endif /*FEATURE_APPLICATION_SIGNING*/

MCHAI_STATE
    MicroChai_GetCurrentState(void)
    {
        return f_mchai_state;
    }


#ifdef FEATURE_EPG_FREEZE_ON_ITV_TRANSITION
/* Create backup for Global structure & look up table */
static void MicroChai_freeze (void)
{
    BOOLEAN image_running_from_ram = FALSE;
    APPMGR_APP_TYPE app_type = APPMGR_APP_TYPE_ITV;

#ifdef  OFFSET_BASED_FREEZE
    u32*    used_heap_ptr = NULL;
    u32     used_heap_len = 0;
#ifdef FEATURE_FREEZED_JAVA_HEAP_COMPRESSION
    STATUS  status = ERROR;
    u32*    compressed_heap_ptr = NULL;
    u32     compressed_heap_len = 0;
#endif /* FEATURE_FREEZED_JAVA_HEAP_COMPRESSION */
#endif /* OFFSET_BASED_FREEZE  */
#ifdef FEATURE_GIRGIT_MANAGER
    GiM_EPG_UDPATE_INFO gim_epg_update_info = {{0}};
#endif
    EPGE_ENTRY_DBG(("MicroChai_freeze"));

    EPGE_DBG(("%s : Freezing Resident Application", VM_PUBLIC_NAME));

    /* Before Freezing the EPG Area, make sure the SHUTDOWN is already invoked.
       This will make sure that all objects which are cleared during shutdown
       process are available for Garbage Collection.
       This change is done as part of below CQ: ULive02392807. */
    platform_shutdown(g_mchai_gp);

    APPMGRInvokeOperation(APPMGR_CB_JEPG_SHUTDOWN, NULL);

#ifdef OFFSET_BASED_FREEZE
    collect_garbage(g_mchai_gp);
#endif /* OFFSET_BASED_FREEZE */

    mchai_freeze(g_mchai_gp);

    APPMGRInvokeOperation(APPMGR_CB_SET_APP_TYPE, &app_type);
    APPMGRInvokeOperation(APPMGR_CB_IMAGE_RUNNING_FROM_RAM, &image_running_from_ram);
#ifdef FEATURE_GIRGIT_MANAGER
    /* EPG Update Application runs from FFS and not from RAM. Hence setting image_running_From_ram to FALSE */
    if(GiMAPIGirgitManagerGetEpgUpdateAppInfo(gFDRUrl,&gim_epg_update_info) == GiM_OK) {
        image_running_from_ram = FALSE;
    }
#endif
#ifdef  OFFSET_BASED_FREEZE
    /* Heap Re-allocation */
    used_heap_len = (g_mchai_gp->java_heap->next_free) << 2;
    EPGE_DBG(("MicroChai_freeze - Heap usage while freezing EPG = %d KB ", (used_heap_len / 1024)));
#ifdef FEATURE_FREEZED_JAVA_HEAP_COMPRESSION
    {
        compressed_heap_ptr = PDalloc(used_heap_len);
        if (compressed_heap_ptr == NULL)
        {
            PDabort("Unable to allocate Heap memory - Used Heap");
        }

        compressed_heap_len = used_heap_len;
        status = NATIVE_compress2 ((UBYTE*)compressed_heap_ptr,
                            &compressed_heap_len,
                            (UBYTE*)g_mchai_gp->java_heap->data,
                            used_heap_len,
                            Z_BEST_SPEED);

        EPGE_DBG(("Compression status = %d Compressed heap size = %ld KB ", status, compressed_heap_len/1024));
        if (status == OK)
        {
            PDfree(g_mchai_gp->java_heap->data);
            g_mchai_gp->java_heap->data = (u32*)PDalloc(compressed_heap_len);
            if (g_mchai_gp->java_heap->data == NULL)
            {
                PDabort("Unable to allocate Heap memory - Compressed Heap");
            }
            g_mchai_gp->java_heap->size = compressed_heap_len;
            memcpy((void*)g_mchai_gp->java_heap->data, (void*)compressed_heap_ptr, compressed_heap_len);
            PDfree(compressed_heap_ptr);
        }
        else
        {
            PDabort("Error in Java Heap Compression !!! ");
        }
    }
#else /* FEATURE_FREEZED_JAVA_HEAP_COMPRESSION */
    used_heap_ptr = PDalloc(used_heap_len);
    if (used_heap_ptr == NULL)
    {
        PDabort("Unable to allocate Heap memory - Used Heap");
    }
    memcpy((void*)used_heap_ptr, (void*)g_mchai_gp->java_heap->data, used_heap_len);

    PDfree(g_mchai_gp->java_heap->data);
    g_mchai_gp->java_heap->data = used_heap_ptr;
    g_mchai_gp->java_heap->size = used_heap_len;
#endif /* FEATURE_FREEZED_JAVA_HEAP_COMPRESSION */
    #endif /* OFFSET_BASED_FREEZE */

    if (image_running_from_ram == TRUE)
    {
        /* Do nothing */
        fFDRBuffer = NULL;
    }
    else
    {
        f_freezed_FDRBuffer = fFDRBuffer;
        fFDRBuffer = NULL;
    }

    if (gFDRUrl)
    {
        PDfree(gFDRUrl);
        gFDRUrl = NULL;
    }
    if (fFDRTag != 0)
    {
        APIOfsObjectClose (fFDRTag);
        fFDRTag = 0;
    }

    f_freezed_mchai_gp = g_mchai_gp;
    g_mchai_gp = NULL;

    f_freezed_ClassLookupTable[LOOKUP_TABLE_BASE] = gClassLookupTable[LOOKUP_TABLE_BASE];
    f_freezed_ClassLookupTable[LOOKUP_TABLE_INC]  = gClassLookupTable[LOOKUP_TABLE_INC];
    gClassLookupTable[LOOKUP_TABLE_BASE] = NULL;
    gClassLookupTable[LOOKUP_TABLE_INC] = NULL;

    EPGE_EXIT_DBG(("MicroChai_freeze"));
}

/* Using the stored Java EPG globals and heap, start the EPG */
static void MicroChai_unfreeze (BOOLEAN image_running_from_ram)
{
#ifdef  OFFSET_BASED_FREEZE
    u32 *actual_heap_ptr = NULL;
#ifdef FEATURE_FREEZED_JAVA_HEAP_COMPRESSION
    ULONG  dest_len = 0;
    STATUS status = ERROR;
#endif /* FEATURE_FREEZED_JAVA_HEAP_COMPRESSION */
#endif /* OFFSET_BASED_FREEZE  */

    EPGE_ENTRY_DBG(("MicroChai_unfreeze"));

    f_mchai_state = MCHAI_STATE_EPG_UNFREEZE_MODE;

    if (image_running_from_ram == TRUE)
    {
        APPMGRInvokeOperation(APPMGR_CB_GET_APP_FDR, &fFDRBuffer);
    }
    else
    {
        fFDRBuffer = f_freezed_FDRBuffer;
        f_freezed_FDRBuffer = NULL;
    }

    g_mchai_gp = f_freezed_mchai_gp;
    f_freezed_mchai_gp = NULL;

    gClassLookupTable[LOOKUP_TABLE_BASE] = f_freezed_ClassLookupTable[LOOKUP_TABLE_BASE];
    gClassLookupTable[LOOKUP_TABLE_INC]  = f_freezed_ClassLookupTable[LOOKUP_TABLE_INC];
    f_freezed_ClassLookupTable[LOOKUP_TABLE_BASE] = NULL;
    f_freezed_ClassLookupTable[LOOKUP_TABLE_INC] = NULL;

	/*ULive00779486*/
    gFdrMinorVersion = ((FDHeader *)fFDRBuffer)->minor_version;
#ifdef  OFFSET_BASED_FREEZE
    /* Heap Re-allocation */
    actual_heap_ptr = PDalloc(MCP_HEAP_SIZE);
    if (actual_heap_ptr == NULL)
    {
        PDabort("UnFreeze failure");
    }

#ifdef FEATURE_FREEZED_JAVA_HEAP_COMPRESSION
    {
        dest_len = MCP_HEAP_SIZE;

        status = NATIVE_uncompress((UBYTE*)actual_heap_ptr,
                            &dest_len,
                            (UBYTE*)g_mchai_gp->java_heap->data,
                            g_mchai_gp->java_heap->size);

        PDfree(g_mchai_gp->java_heap->data);
        g_mchai_gp->java_heap->data = NULL;

        if (status != Z_OK)
        {
            PDabort("Error in Java Heap Un-Compression !!! \n");
        }
        else
        {
            EPGE_DBG(("Un-Compression Results: Source Heap = %ld KB  Dest Heap = %ld KB ", g_mchai_gp->java_heap->size/1024, dest_len/1024));
            g_mchai_gp->java_heap->data = actual_heap_ptr;
            g_mchai_gp->java_heap->size = MCP_HEAP_SIZE >> 2;
        }
    }
#else /* FEATURE_FREEZED_JAVA_HEAP_COMPRESSION */
    memcpy((void*)actual_heap_ptr, (void*)g_mchai_gp->java_heap->data, g_mchai_gp->java_heap->size);

    PDfree(g_mchai_gp->java_heap->data);
    g_mchai_gp->java_heap->data = actual_heap_ptr;
    g_mchai_gp->java_heap->size = MCP_HEAP_SIZE >> 2;
#endif /* FEATURE_FREEZED_JAVA_HEAP_COMPRESSION */
#endif /* OFFSET_BASED_FREEZE  */


#ifdef FEATURE_OVERLAY_APP
    APPMGRPopRunHandlerList();
    APPMGRPushRunHandlerList(evnt_hndl_run);
#else
    APPMGR_SetHandlerList(evnt_hndl_run);
#endif /* FEATURE_OVERLAY_APP */

    APPMGRRegisterServiceHandlerCallbacks(ServiceStatusHandler);

    /* Claim control of the fullscreen OSD before we startup Davinci */
    APPMGRSetInteractiveRunningStatus(TRUE);

    APIDavinci_StartEngine(gMicrochaiFGArea, gMicrochaiBGArea);

    PDstartup();
    APPMGRRestoreUserMuteStatusIfRequired();
    if (mchai_unfreeze(g_mchai_gp) != MCErr_no_error)
    {
        /* Error Case - Unable to unfreeze */
        f_usErrorCode = APPMGR_ERROR_UNKNOWN;
    }

    EPGE_EXIT_DBG(("MicroChai_unfreeze"));
}

#endif /* FEATURE_EPG_FREEZE_ON_ITV_TRANSITION */

#ifdef HD_GRAPHICS
static void RecreateOSDInSDMode(void)
{
    USHORT  current_dispResln = 0;
    DEF_LINE_STD defLineStd = 0;

    EPGE_ENTRY_DBG(("RecreateOSDInSDMode"));

    /* Recreating the OSD in SD mode for simulation.
       In STB, it would be EPGs responsibility to set/reset OSD input resolution. */
    APIDavinci_GetInputResolution(&current_dispResln);

   EPGE_DBG(("RecreateOSDInSDMode-> APIDavinci_GetInputResolution returned current_dispResln = %d, gMicrochaiFGArea = 0x%x, gMicrochaiBGArea = 0x%x ", current_dispResln, gMicrochaiFGArea, gMicrochaiBGArea));

    if(current_dispResln != DR_720X576P && current_dispResln != DR_720X480P)
    {
        APIGetDefLineStandard(&defLineStd);
        current_dispResln = ((defLineStd==dls_625_line)?DR_720X576P:DR_720X480P);
        APPMGRRecreateOsd(current_dispResln, &gMicrochaiFGArea, &gMicrochaiBGArea);
        EPGE_DBG(("RecreateOSDInSDMode -> Called APPMGRRecreateOsd defLineStd: %d, current_dispResln: %d, 0x%x, 0x%x", defLineStd, current_dispResln, gMicrochaiFGArea, gMicrochaiBGArea));
    }

    EPGE_EXIT_DBG(("RecreateOSDInSDMode"));
}
#endif /* HD_GRAPHICS */

/*
This startup marker handler is required only for startup handler (during the time of loading FDR by OFS open).
It is different from RunMarkerEventHandler based on the return status.
When startup handler is registered, we are allowing the default handler to handle the marker event by returning
DEFER DEFAULT for all scenarios except if payload EXIT_ITV_ON_STANDBY.
When run handler is registered, marker event with all payloads will be consumed as it was before.
This added because pressing standby key will make the ITV exit as asynchronous by setting marker and allows
default handler to put the box to standby as EPG is not alive.
*/
static STATUS StartupMarkerEventHandler(ULONG event, void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;
    PL_MARKER *pl = (PL_MARKER *)payload;

    EPGE_DBG(("StartupMarkerEventHandler -> payload marker = %d", pl->marker));

    switch (pl->marker)
    {
#ifdef FEATURE_EPG_FREEZE_ON_ITV_TRANSITION
        case MARKER_EXIT_ITV_ON_STANDBY:
        {
            APPMGRApplicationFinished(TRUE/* exit all interactive */);
            status = OK;
            break;
        }
#endif /* FEATURE_EPG_FREEZE_ON_ITV_TRANSITION */

        default:
            break;
    }
    return status;
}


/* Event handler for EV_MARKER */
static STATUS RunMarkerEventHandler(ULONG event, void *payload)
{
    PL_MARKER *pl = (PL_MARKER *)payload;

    EPGE_ENTRY_DBG(("RunMarkerEventHandler"));

    EPGE_DBG(("RunMarkerEventHandler -> payload marker = %d", pl->marker));

    switch (pl->marker)
    {
        case MARKER_START_EPG_BOOKING_PROCESS:
        case MARKER_BOOKING_REMINDER:
        {
            BookingMarkerHandler(event, payload);
            break;
        }

#ifdef FEATURE_EPG_FREEZE_ON_ITV_TRANSITION
        case MARKER_EXIT_ITV_ON_STANDBY:
        {
            APPMGRApplicationFinished(TRUE/* exit all interactive */);
            break;
        }
#endif /* FEATURE_EPG_FREEZE_ON_ITV_TRANSITION */

        default:
            break;
    }

    EPGE_EXIT_DBG(("RunMarkerEventHandler"));

    return OK;
}

#ifdef FEATURE_APPLICATION_SIGNING
static void ApplicationSigningVerificationProcess(void)
{
    APPMGR_SHOW_DATA appmgr_show_data;
    appmgr_show_data.url 			= getNextApplicationURL();
    appmgr_show_data.engineType 	= getEngineType();
    appmgr_show_data.appType 		= getApplicationType();
    appmgr_show_data.appName 		= getApplicationName();
    if(APPMGRIsHashFileValidationRequired(getEngineType()) == TRUE)
    {
        BOOLEAN hashfile_required = FALSE;
        STATUS status  = APPMGRGetHashfileConfiguration(&hashfile_required);
        if (status == OK && hashfile_required == TRUE  )
        {
            platform_shutdown(g_mchai_gp);
            APPMGRInvokeOperation(APPMGR_CB_JEPG_SHUTDOWN, NULL);
            if (APIIsVerificationRequestSent(getNextApplicationURL()) == FALSE)
            {
                APPMGRSetApplicationSigningAction(ACTION_SHOW_APPLICATION);
                status = APIInitAppVerification(getNextApplicationURL());
            }
            else
            {
                status = ERROR;
            }
            if (status != OK)
            {
                APPMGRSetApplicationSigningAction(ACTION_DO_NOTHING);
                APPMGRApplicationFinished(FALSE);
            }
        }
        else
        {
            if (APPMGRShowApplication(appmgr_show_data) != OK)
            {
                APPMGRApplicationFinished(FALSE);
            }
        }
    }
    else
    {
        if (APPMGRShowApplication(appmgr_show_data) != OK)
        {
            APPMGRApplicationFinished(FALSE);
        }
    }
}

#endif

/* Checks the given FDR for same Endian format & swaps the bytes if didn't match */
void MicroChai_ProcessFDRFormat(UBYTE* fdr_buffer,BOOLEAN *bAttemptLaunch)
{
    EPGE_ENTRY_DBG(("MicroChai_ProcessFDRFormat"));

    EPGE_DBG(("MicroChai_ProcessFDRFormat -> Fdr magic 0x%x ",((FDHeader *)fdr_buffer)->magic));

    if(((FDHeader *)fdr_buffer)->magic == FD_MAGIC_SWAP)
    {
        /* The FDR file has the wrong byte sex, so reverse it. */
        byteswap_fd_buffer((FDHeader_FDR_File_Data *)fdr_buffer);
        *bAttemptLaunch = TRUE;
		EPGE_DBG(("MicroChai_ProcessFDRFormat -> Fdr magic after swap 0x%x ",((FDHeader *)fdr_buffer)->magic));
    }
    else if (((FDHeader *)fdr_buffer)->magic == FD_MAGIC)
    {
        /* SteveC(NDS) : M5 fdcon2.2 num_constants

          FDCON2.2 doesn't ensure the num_constants field in
          the FDR Header is in the same endian format as the
          rest of the header. We have code in the byteswap routine
          to *not* swap this field for 22 builds.

          The Phillips M5 is a big-endian processor, and hence gets
          to this point ( not calling the swap ).

          The code below ( only active for 2.2 generated FDR files ),
          reads the num_constants field in both byte orders, and
          if swapping produces a smaller number than not-swapping,
          then it is assumed that the field is little-endian and
          needs swapping.
        */
        if ( ((FDHeader *)fdr_buffer)->minor_version == 2 )
        {
            u32 nativeValue = ((FDHeader *)fdr_buffer)->num_constants;
            u32 swappedValue = nativeValue;
            swap_u32( &swappedValue );

            if ( swappedValue < nativeValue )
            {
                swap_u32( &(((FDHeader *)fdr_buffer)->num_constants) );
            }
		}

        *bAttemptLaunch = TRUE;
    }
    else
    {
        EPGE_DBG(("%s : bad magic number in FDR file", VM_PUBLIC_NAME));
    }

	gFdrMinorVersion = ((FDHeader *)fdr_buffer)->minor_version;
    if (gFdrMinorVersion >=4)
    {
        /* Work around a problem whereby the fdheader_flds did not match the
           FDHeader structure for incrememntal FDR support (FDR format 2.4 onwards).
           In this case num_base_classes was not being swapped
           in the FDR file. The number of base classes cannot be > 64K so this
           special case ensures that it is correct! Fixed in 2.6 */
        if (((FDHeader_FDR_File_Data *)fdr_buffer)->num_base_classes > 0xFFFF)
        {
            swap_u32(&((FDHeader_FDR_File_Data *)fdr_buffer)->num_base_classes);
        }
    }

    EPGE_EXIT_DBG(("MicroChai_ProcessFDRFormat"));
	return;
}

USHORT MicroChai_GetApplicationEngineTag(void)
{
    return fMicrochaiAppTag;
}

#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
STATUS HideApplication(ULONG event, void *payload)
{
	NotifyJava_ApplicationHide();
       GRE_UI_Show(UI_SHOWSTATE_HIDE);
       return OK;
}

STATUS ShowApplication(ULONG event, void *payload)
{
       GRE_UI_Show(UI_SHOWSTATE_SHOW);
	NotifyJava_ApplicationShow();
       return OK;
}

STATUS PauseApplication(ULONG event, void *payload)
{
	NotifyJava_ApplicationPause();
       GRE_UI_Show(UI_SHOWSTATE_PAUSE);
       GRE_SendApplicationPauseEvent();
       return OK;
}

STATUS ResumeApplication(ULONG event, void *payload)
{
       GRE_UI_Show(UI_SHOWSTATE_RESUME);
	NotifyJava_ApplicationResume();
       GRE_SendApplicationResumeEvent();
       return OK;
}
void ReplaceApplication_Failed_Handler(ULONG event, void *payload)
{
    GRE_AEM_ResetApplicationReplace();
    NotifyJava_ReplaceApplicationFailed();
    return;
}
#endif
static STATUS TickEventHandler(ULONG event, void *payload)
{
	STATUS status = ERROR;
	EPGE_DBG(("Event 0x%08X captured by TickEventHandler", event));

	status = TimeSecondTick(event,payload);

	if(status == STATUS_CONTINUE)
	{
		status = SecondTicker(event,payload);
	}

	if(status == STATUS_CONTINUE)
	{
		status = OK;
	}
	return status;
}

static STATUS ComponentStatus_EventHandler(ULONG event, void *payload)
{
	STATUS status = ERROR;
	status = ComponentStatusHandler(event, payload);
	return status;
}

static STATUS OFS_EventHandler(ULONG event, void *payload)
{
	STATUS status = ERROR;
	EPGE_DBG(("Event 0x%08X captured by OFS_EventHandler", event));

	switch(event)
	{

#if API >= 40
		case EV_OFS_REQUEST_ACK_NO_REPLY:
				status = FileHandler(event,payload);
				break;
#endif



#ifdef FEATURE_IP_SUPPORT
		case EV_SOCKET_NOTIFY:
				status = NBSocketHandler(event,payload);
				break;
#endif /* FEATURE_IP_SUPPORT */

		case EV_OFS_OBJECT_ACQUIRED:
				status = FileHandler(event,payload);
				break;
		case EV_OFS_OBJECT_NOT_ACQUIRED:
				status = FileHandler(event,payload);
				break;
		case EV_OFS_MONITORED_OBJECT_UPDATED:
				status = FileHandler(event,payload);
				break;
		case EV_OFS_START_URL_TRIGGER:
				status = StartTriggerHandler(event,payload);
				break;
#ifdef RETURN_PATH_SUPPORTED
		case EV_OFS_COMM_LINK_STATUS:
				status = CommLinkStatusHandler(event,payload);
				break;
#endif /* RETURN_PATH_SUPPORTED */
		default:
				EPGE_DBG(("OFS_EventHandler -> Event not found"));
				status = STATUS_DEFER_DEFAULT;
	}

	if(status == STATUS_CONTINUE)
	{
		status = OK;
	}
	return status;

}



static STATUS GraphicObjectHandler(ULONG event,void *payload)
{
	STATUS status = ERROR;
	EPGE_DBG(("Event 0x%08X captured by GrahicObjectHandler", event));

	switch(event)
	{
		case EV_GRAPHIC_OBJECT_DISPLAY:
				status = GraphicObjectDisplayHandler(event,payload);
				break;	/* as the abv method returns OK always */

		case EV_GRAPHIC_OBJECT_REMOVE:
				status = GraphicObjectRemoveHandler(event,payload);
				break;  /* as the abv method returns OK always */
		default:
				EPGE_DBG(("GraphicObjectHandler -> Event not found"));
				status = STATUS_DEFER_DEFAULT;
	}

	if(status == STATUS_CONTINUE)
	{
		status = OK;
	}
	return status;
}

#if ((defined FEATURE_MCHAI_DEBUGGER) && (defined ENABLE_EPG_RELOAD))
STATUS ReadRHEfromHTTP(PL_OFS_OBJECT_ACQUIRED *oa_payload)
{
	STATUS  ret_status = OK;

	if ((oa_payload->obj_ptr != NULL) && (oa_payload->object_size != 0))
	{
		if(reheat_buf != NULL)
		{
			PDfree(reheat_buf);
		}

		reheat_buf = PDalloc((size_t)oa_payload->object_size);
		if(reheat_buf == NULL)
		{
			EPGE_DBG(("ReadRHEfromHTTP .. Failed to allocate memory for copying RHE content\n"));
			APIOfsObjectClose (oa_payload->object_tag);
		}
		else
		{
			memcpy (reheat_buf, oa_payload->obj_ptr, (size_t)oa_payload->object_size);
			APIOfsObjectClose (oa_payload->object_tag);
		}
	}
	return ret_status;
}
#endif

#ifdef FEATURE_PASSIVE_STANDBY
static STATUS PowerManagementHandler(ULONG event, void *payload)
{
    RestartTimers();
    return OK;
}
#endif /* FEATURE_PASSIVE_STANDBY */

#ifdef FEATURE_GIRGIT_MANAGER
static void AllocateFDRBuffer(BOOLEAN is_epg_update_app, UBYTE* file_data, ULONG file_size, GiM_EPG_UDPATE_INFO* epg_update_info)
{
    STATUS status = ERROR;
    /* The EPG Application (Fdr file) could have been compressed and stored in FFS.
     * If it is compressed, then first uncompress and then execute the Fdr.
     */
    if(is_epg_update_app && epg_update_info->is_compressed)
    {
#ifdef FEATURE_GiM_COMPRESSSION_SUPPORT
        EPGE_DBG(("AllocateFDRBuffer -> epg_update_info.is_compressed:%d, epg_update_info.uncompressed_size:%d", epg_update_info->is_compressed, epg_update_info->uncompressed_size));
        fFDRBuffer = PDalloc((size_t)epg_update_info->uncompressed_size);
        if(fFDRBuffer != NULL)
        {
            if(NATIVE_uncompress(fFDRBuffer,&epg_update_info->uncompressed_size,file_data,file_size) != Z_OK)
            {
                EPGE_ERROR_DBG(("AllocateFDRBuffer -> Fdr UnCompression Failed\n"));
                PDfree(fFDRBuffer);
                status = ERROR;
            }
            else
            {
                fFDRBufferAllocated = TRUE;
                status = OK;
            }
        }
        else
        {
            EPGE_ERROR_DBG(("AllocateFDRBuffer -> Memory allocation failed for fdr data\n"));
            status = ERROR;
        }
#endif
        PDfree(file_data);
    }
    else
    {
        fFDRBuffer = file_data;
        fFDRBufferAllocated = TRUE;
        status = OK;
    }
}
#endif

