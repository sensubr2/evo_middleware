/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Karakatoa
*  Task/Module Name    :  VM native methods
*  File Name           :  nds_comm.h
*  Author              :  James Wilson
*  Originated          :
*
*  Description         :  Common defines for NDS class implementations
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.31  $$Author:   amits  $$Date:   Nov 25 2006 14:10:12  $
*
******************************************************************************/
#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#include"dc_utils/natdata.h"

#ifdef CUSTOM_MAX_STRING_BUFFER_SIZE
#define MAX_STRING_BUFFER_SIZE (CUSTOM_MAX_STRING_BUFFER_SIZE)
#else
#define MAX_STRING_BUFFER_SIZE (4095)
#endif /* CUSTOM_JAVA_HEAP_SIZE_KBYTES */

/* See CheckCallVoidMethodReturn() description */
#define EXIT_ACTION_OK                      ((UBYTE)0)
#define EXIT_ACTION_EXIT_APP                ((UBYTE)1)
#define EXIT_ACTION_EXIT_ALL                ((UBYTE)2)
#define EXIT_ACTION_ERROR                   ((UBYTE)3)

/* Marker events */
#define MARKER_START_EPG_BOOKING_PROCESS    (1100)
#define MARKER_BOOKING_REMINDER				(1101)
#define MARKER_EXIT_ITV_ON_STANDBY          (1102)
#define MARKER_EXIT_ITV_ON_STOP_PLAYBACK    (1103)

#ifndef FEATURE_STANDARD_JNI
extern Globals *g_mchai_gp;
#endif

extern unsigned char    *gFDRUrl;
extern unsigned char    *gAppName;

extern	UBYTE		tempStringBuffer[];
extern	int			CollapseJavaStringToANSI(NatEnv *env, jstring javaString );

void timerWakeup(void);

extern jint g_CoreFileSemaphore;
extern jobject g_CoreFileObject;

/* Called by platform code to shut down all native code that could
   have allocated resources */
#ifndef FEATURE_STANDARD_JNI
void platform_shutdown(Globals *gp);
#endif

/* Shut down the java.util.Timer native implementation */
void java_util_Timer_shutdown(void);

/* Shut down the com.nds.core.Services native implementation */
void com_nds_core_services_shutdown( void );

/* Shut down the com.nds.core.Event native implementation */
void com_nds_core_event_eventman_shutdown( void );

/* Shut down still plane memory usage */
void com_nds_core_stillplane_shutdown( void );

/* Shut down return path implementation */
void com_nds_core_rpath_shutdown(void);

/* Shut down vod & held data structure */
void com_nds_core_vod_shutdown(void);

/* Shut down all VOD2 releated callbacks data structure*/
void com_nds_core_vod_vod2shutdown(void);

/* Shut down com.nds.core.ServiceEnquiry native implementation */
void com_nds_core_servenq_shutdown(void);
/* shut down IVGCaStatus query native implementation */
void com_nds_core_ivideoguard_ivgcastatus_shutdown(void);
/* Shut down ImageStateChangedHandler callback implementation */
void com_nds_core_daVinci_shutdown(void);
/* shut down  pnp module */
void com_nds_core_pnp_shutdown(void);
#ifdef FEATURE_MEDIA_EXTENDER
/* shut down DLNA module */
void com_nds_core_dlna_shutdown(Globals *gp);
#endif

/* shut down Media module */
void com_nds_core_media_shutdown(void);

#ifdef FEATURE_IP_SUPPORT
/* Shut down socket sessions  */
void java_net_socket_shutdown(void);
/* Socket handler for Non Blocking Socket */
STATUS NBSocketHandler(ULONG event, void *payload);

#ifdef FEATURE_SERVERSOCKET_SUPPORT
STATUS callServerSocketListener(ULONG event, void *payload);
#endif

/* Shut down ip module  */
void com_nds_core_ip_shutdown( void );
#endif  /* FEATURE_IP_SUPPORT*/

/* Shut down The Graphic Object Slots */
void com_nds_core_graphicobject_shutdown(void);

STATUS FileHandler(ULONG event, void *payload);
STATUS KeyHandler(ULONG event, void *payload);
/* Ulive02210895:[EPGE]CLONE of 1952830: Support For Swipe Key Functionality */
STATUS SwipeKeyHandler(ULONG event, void *payload);
STATUS ServiceStatusHandler(ULONG event, void *payload);
STATUS StartTriggerHandler(ULONG event, void *payload);
STATUS SecondTicker( ULONG event, void *payload );
STATUS DomEvent(ULONG event, void *payload);
STATUS TimeSecondTick( ULONG event, void *payload );
STATUS DisplayMessageHandler(ULONG event, void *payload);
STATUS DrawPictStatusHandler(ULONG event, void *payload);
STATUS DrawImageStatusHandler(ULONG event, void *payload);
STATUS CommLinkStatusHandler(ULONG event, void *payload);
STATUS IvgBmailStatusHandler(ULONG event, void *payload);
STATUS IvgCaStatusHandler(ULONG event, void *payload);
STATUS ComponentStatusHandler(ULONG event, void *payload);
STATUS GraphicObjectDisplayHandler(ULONG event, void *payload);
STATUS GraphicObjectRemoveHandler(ULONG event, void *payload);
STATUS ImageStateChangedHandler(ULONG event, void *payload);
STATUS AudioFileStatusHandler(ULONG event, void *payload);
STATUS BookingMarkerHandler(ULONG event, void *payload);
/* debashish: added for VOD/IP */
STATUS IpPlayerEventHandler (ULONG event, void *payload);
STATUS MediaPlayerEventHandler (ULONG event, void *payload);
STATUS LowBatteryHandler(ULONG event, void *payload);
STATUS Pnp_Handler(ULONG event,void *payload);

STATUS Animation_Handler(ULONG event, void *payload);
#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
STATUS ApplicationAlarmHandlerWrapper(ULONG event, void *payload);
#endif


#ifdef FEATURE_GAMESENGINE
STATUS GameControllerEventHandler(ULONG event, void *payload);
#endif /* FEATURE_GAMESENGINE */

STATUS OFSFileHandler(ULONG event, void *payload);

STATUS MicEventHandler(ULONG event, void *payload);

#ifdef FEATURE_APPSTORE
void com_nds_core_appstore_shutdown(void);
#endif


void com_nds_core_coremain_startup( void );
void com_nds_core_coremain_shutdown( void );

#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
void NotifyJava_ApplicationHide(void);
void NotifyJava_ApplicationShow(void);
void NotifyJava_ApplicationPause(void);
void NotifyJava_ApplicationResume(void);
void NotifyJava_ReplaceApplicationFailed();
#endif

#ifdef FEATURE_OSD_FADE_OUT_SUPPORTED
STATUS OSDPlaneTransitionHandler(ULONG event, void *payload);
#endif

#ifdef FEATURE_VGCA_ENABLED
void VGCNotifyApp(void *payload);
STATUS VGCAppNotificationHandler(ULONG event, void *payload);
#endif


#ifdef FEATURE_OVERLAY_APP
void com_nds_core_appmgr_shutdown(void);
#endif /* FEATURE_OVERLAY_APP */

/* Check the return status of the CallVoidMethod routine. If The method called System.exit(0)
   then this routine will shutdown the VM, if System.exit(<non zero>) was called then all
   interactive engines are shut down.
   @param retValueOfCallVoidMethod is the return status of CallVoidMethod.
   @return EXIT_ACTION_OK if method executed correctly and System.exit() was not called
           EXIT_ACTION_EXIT_APP if method was executed correctly and System.exit(0) was called
           EXIT_ACTION_EXIT_ALL if method was executed correctly and System.exit(!0) was called
           EXIT_ACTION_ERROR if method failed to execute
   */
UBYTE CheckCallVoidMethodReturn(i32 retValueOfCallVoidMethod);

void coreFileGetData( jobject jFile, UBYTE **dataPointer, ULONG *sizePointer );

/* Convert between nds time and java time */
ULONG NDS_COMM_ConvertNDSTimeToJavaTime(NDS_TIME *p_ndsTime);
void NDS_COMM_ConvertJavaTimeToNDSTime(ULONG javatime, NDS_TIME *p_ndsTime);

/* Get the length of DVB / Non DVB string */
STATUS NDS_COMM_GetStringLength(const UBYTE* string, USHORT* length);

/* Used by exit code to check if showDocument has stored a URL for us to
 * try and launch
 */
UBYTE *getNextApplicationURL( void );
UBYTE getEngineType(void);
UBYTE getApplicationType(void);
UBYTE* getApplicationName(void);
void resetNextApplicationURLandParams( void );
STATUS   Microchai_TriggerApp_HashFileInvalid(ULONG identifier, void *error_code);

#ifdef FEATURE_APPLICATION_SIGNING
STATUS HashfileHandler(ULONG event, void *payload);
#endif /*FEATURE_APPLICATION_SIGNING*/
void   com_nds_core_core_file_clear_pending_list(void);
void  com_nds_core_coreaudio_shutdown(void);
void  com_nds_core_corefile_shutdown(NatEnv *gp);
void  com_nds_core_dom_shutdown(void);
#ifdef FEATURE_ANIMAGIK
void
    com_nds_core_epg_graphics_animation_startup(void);
void
    com_nds_core_epg_graphics_animation_shutdown(void);
#endif

void com_nds_core_davinci_async_image_decoder_shutdown(void);

#ifdef FEATURE_KARAOKE
void com_nds_core_karaokeman_shutdown(void);
#endif /*FEATURE_KARAOKE*/

#ifdef FEATURE_PLUGGABLE_DEVICE
void com_nds_core_pluggable_device_shutdown(void);
void com_nds_core_pluggable_micdevice_shutdown(void);
#endif /* FEATURE_PLUGGABLE_DEVICE */

#ifdef EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING
void com_nds_core_xtvdevicevalidation_shutdown(void);
#endif /* EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING */

#ifdef FEATURE_WIFI_USB_CLIENT_SUPPORT
void com_nds_core_wifi_shutdown(void);
#endif

#ifdef FEATURE_RF_RCU_SUPPORT
void com_nds_core_rf4ce_shutdown(void);
#endif

#ifdef FEATURE_VOICE_RECOGNITION
void com_nds_core_voice_shutdown(void);
#endif

#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
void com_nds_core_QRCodeResponse_shutdown(USHORT requestType);
#endif

#ifdef FEATURE_DCSS_REPROGRAMMING
void com_nds_core_dcssreprog_shutdown(void);
#endif

#ifdef FEATURE_REMOTE_QUICKSET
void com_nds_core_rcuconfig_shutdown(void);
#endif /* FEATURE_REMOTE_QUICKSET */

/* Self post function [post a self event to application task]callback for OFS objects*/
void OFSFunction_Callback(ULONG event, void *payload, UBYTE payload_size);
#ifdef __cplusplus
}
#endif
