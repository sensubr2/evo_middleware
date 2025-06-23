/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Application manager public interface
*  Task/Module Name    :  Application manager
*  File Name           :  appmgr.h
*  Author              :  James Wilson
*
*  Description         :  Interface for application manager. Used by both the
*                         IPG and iTV Engines
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.40  $$Author:   vinodm  $$Date:   Jun 12 2007 19:23:42  $
*
******************************************************************************/

#ifndef _APPMGR_H
#define _APPMGR_H

#if (defined FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION  && defined WIN32)
#include "gre_defs.h"
#endif

#include "locator.h"


#ifdef FEATURE_CMAF
#include "systemstring.h"

#ifdef FEATURE_APPSTORE
#include "appinfo.h"
#endif

#endif
#ifdef FEATURE_CMAF
#define APPMGR_LIST_MAX_APPLICATIONS  50 //moved from applist.h
#define APPSTORE_APPLICATION_ROOT "/mnt/flash/appstore"
#define DEFAULT_EPG_PROVIDER_ID 0x0
#define DEFAULT_EPG_APP_ID 0x0
#endif

/* Generic error codes */
typedef enum
{
    APPMGR_ERROR_NONE                    =(USHORT)(0),
    APPMGR_ERROR_UNKNOWN                =(USHORT)(1),
    APPMGR_ERROR_NO_MEMORY_LEFT            =(USHORT)(2),
    APPMGR_ERROR_FILE_NOT_FOUND            =(USHORT)(3),
    APPMGR_ERROR_FILE_OPEN                =(USHORT)(4),
    APPMGR_ERROR_FONT                    =(USHORT)(5),
    /* HTML Engine specific errors */
    APPMGR_ERROR_JAVASCRIPT                =(USHORT)(6),
    APPMGR_ERROR_HTML_TAG                =(USHORT)(7),
    /*HTTP errors*/
    APPMGR_ERROR_HTTP_BAD_REQUEST        =(USHORT)(8),
    APPMGR_ERROR_HTTP_ACCESS_FORBIDDEN  =(USHORT)(9),
    APPMGR_ERROR_HTTP_CONTENT_NOT_FOUND =(USHORT)(10),
    APPMGR_ERROR_HTTP_CONTENT_GONE      =(USHORT)(11),
    APPMGR_ERROR_HTTP_SERVER_ERROR      =(USHORT)(12),
    /*AppSigning feature related errors */
    APPMGR_ERROR_IN_APPLICATION_SIGNATURE  =(USHORT)(13),
    /* Mchai error */
    APPMGR_ERROR_MCHAI_UNHANDLED_EXCEPTION =(USHORT)(14)
}APPMGR_ERROR_CODE;

/*Application Signing related enum*/
typedef enum
{
	ACTION_START_ITVENGINE =0,
	ACTION_SHOW_APPLICATION,
	ACTION_DO_NOTHING,
	ACTION_ACQURE_APP_FILE,
	ACTION_LAUNCH_HTML_FILE,
	ACTION_TRIGER_EPG_TO_ITV
}APPSIGN_ACTION;

#define APPMGR_ERROR_KEYBOARD_MAPPING_BASE          (USHORT)(100)
#define APPMGR_ERROR_KEYBOARD_NOT_FOUND             (USHORT)(APPMGR_ERROR_KEYBOARD_MAPPING_BASE+1)
#define APPMGR_ERROR_KEYBOARD_MAPPING_NO_MAP_FOUND  (USHORT)(APPMGR_ERROR_KEYBOARD_NOT_FOUND+1)
#define APPMGR_ERROR_KEYBOARD_MAPPING_UNITIALISED   (USHORT)(APPMGR_ERROR_KEYBOARD_MAPPING_NO_MAP_FOUND+1)
#define APPMGR_ERROR_KEYBOARD_TOO_MANY_KEYBOARDS    (USHORT)(APPMGR_ERROR_KEYBOARD_MAPPING_UNITIALISED+1)

/* Number of iTV engines that can register with App Manager */
#define MAX_REGISTERED_ENGINES (4)

/* Content types that an iTV Engine may register as being a handler for. An iTV Engine
   may register as being able to handle more than one content type by ORing content
   types together */
#define APPMGR_CONTENT_TYPE_UNKNOWN (0x00000000)
#define APPMGR_CONTENT_TYPE_HTML    (0x00000001)
#define APPMGR_CONTENT_TYPE_ACC     (0x00000002)
#define APPMGR_CONTENT_TYPE_PNG     (0x00000004)
#define APPMGR_CONTENT_TYPE_JAVA    (0x00000008)
#define	APPMGR_CONTENT_TYPE_FLASH	(0x00000010)
#define APPMGR_CONTENT_TYPE_APK     (0x00000020)
#define APPMGR_CONTENT_TYPE_QML     (0x00000040)


#define INVALID_APP_TAG             (0xFFFF)

/*AMS related */
#define APPAMS_EVENT_APP_TRIGGER        (USHORT)(1)
#define APPAMS_EVENT_APP_LOADED         (USHORT)(2)
#define APPAMS_EVENT_APP_UNLOADED       (USHORT)(3)
#define APPAMS_EVENT_APP_PRIVATE_DATA   (USHORT)(4)

#define APPMGR_STATUS_EVENT_HANDLED         (0)
#define APPMGR_STATUS_EVENT_NOT_HANDLED     (1)
/* Duplicate tuning return status */
#define APPMGR_STATUS_DUPLICATE_TUNING      (USHORT)(2)

/* Definitions of keyboard key presses that do not appear in apievent.h and do not
   translate to Unicode characters. These keys are "action" keys. Start these constants
   at 0x00080000 so that they do not interfere with 0x0000 - 0xFFFF which are used for
   Unicode character translations. */
#define APPMGR_KEYBOARD_ACTION_BASE         (0x00080000)
#define APPMGR_KEYBOARD_ACTION_PAGE_UP      (APPMGR_KEYBOARD_ACTION_BASE+1)
#define APPMGR_KEYBOARD_ACTION_PAGE_DOWN    (APPMGR_KEYBOARD_ACTION_BASE+2)
#define APPMGR_KEYBOARD_ACTION_HOME         (APPMGR_KEYBOARD_ACTION_BASE+3)
#define APPMGR_KEYBOARD_ACTION_END          (APPMGR_KEYBOARD_ACTION_BASE+4)
#define APPMGR_KEYBOARD_ACTION_INSERT       (APPMGR_KEYBOARD_ACTION_BASE+5)
#define APPMGR_KEYBOARD_ACTION_LANG_TOGGLE  (APPMGR_KEYBOARD_ACTION_BASE+6)
#define APPMGR_KEYBOARD_ACTION_F_KEY_BASE   (APPMGR_KEYBOARD_ACTION_BASE+100)
#define APPMGR_KEYBOARD_ACTION_F1           (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+0)
#define APPMGR_KEYBOARD_ACTION_F2           (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+1)
#define APPMGR_KEYBOARD_ACTION_F3           (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+2)
#define APPMGR_KEYBOARD_ACTION_F4           (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+3)
#define APPMGR_KEYBOARD_ACTION_F5           (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+4)
#define APPMGR_KEYBOARD_ACTION_F6           (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+5)
#define APPMGR_KEYBOARD_ACTION_F7           (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+6)
#define APPMGR_KEYBOARD_ACTION_F8           (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+7)
#define APPMGR_KEYBOARD_ACTION_F9           (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+8)
#define APPMGR_KEYBOARD_ACTION_F10          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+9)
#define APPMGR_KEYBOARD_ACTION_F11          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+10)
#define APPMGR_KEYBOARD_ACTION_F12          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+11)
#define APPMGR_KEYBOARD_ACTION_F13          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+12)
#define APPMGR_KEYBOARD_ACTION_F14          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+13)
#define APPMGR_KEYBOARD_ACTION_F15          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+14)
#define APPMGR_KEYBOARD_ACTION_F16          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+15)
#define APPMGR_KEYBOARD_ACTION_F17          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+16)
#define APPMGR_KEYBOARD_ACTION_F18          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+17)
#define APPMGR_KEYBOARD_ACTION_F19          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+18)
#define APPMGR_KEYBOARD_ACTION_F20          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+19)
#define APPMGR_KEYBOARD_ACTION_F21          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+20)
#define APPMGR_KEYBOARD_ACTION_F22          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+21)
#define APPMGR_KEYBOARD_ACTION_F23          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+22)
#define APPMGR_KEYBOARD_ACTION_F24          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+23)
#define APPMGR_KEYBOARD_ACTION_F25          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+24)
#define APPMGR_KEYBOARD_ACTION_F26          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+25)
#define APPMGR_KEYBOARD_ACTION_F27          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+26)
#define APPMGR_KEYBOARD_ACTION_F28          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+27)
#define APPMGR_KEYBOARD_ACTION_F29          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+28)
#define APPMGR_KEYBOARD_ACTION_F30          (APPMGR_KEYBOARD_ACTION_F_KEY_BASE+29)

/* Application specific key codes must be defined from APPMGR_KEYBOARD_USER_DEFINED_BASE onwards */
#define APPMGR_KEYBOARD_USER_DEFINED_BASE   (0x00090000)

/* Length of application ID descriptor */
#define APP_ID_DESCRIPTOR_LEN   (10)

/* SD - HD Related Codes */
#define APPMGR_RESOLUTION_ERROR        (-1) /* INVALID    */
#define APPMGR_RESOLUTION_SD_NTSC      (1)  /* 720X480    */
#define APPMGR_RESOLUTION_SD_PAL       (2)  /* 720X576    */
#define APPMGR_RESOLUTION_HD_720p      (3)  /* 1280X720P  */
#define APPMGR_RESOLUTION_HD_1080i     (4)  /* 1920X1080I */
#define APPMGR_RESOLUTION_HD_1080p     (5)  /* 1920X1080P */

/* For HTTP playback, Application can set start position as string.
 * This macro defines Maximum length of the start byte offset position string */
#define MAX_PLAY_START_BYTE_OFFSET_LENGTH 20

#define INVALID_GFX_HANDLE -1

/*********************************************************************************
* The following interface identifiers are used to provide support for the generic
* EPG/iTV callback mechanism.
* Used by APPMGRRegisterCallbacks() & APPMGRInvokeOperation().
*
* Please update STA-15906 when adding new identifiers.
*********************************************************************************/

/* Operation identifiers (grouped according to type of operation) */
typedef enum
{
    APPMGR_CB_IXTV                               =(0x00010000),
    APPMGR_CB_IXTV_SETSPEED                      =(0x00010001),
    APPMGR_CB_IXTV_GETSPEED                      =(0x00010002),
    APPMGR_CB_IXTV_SETPOSITION                   =(0x00010003),
    APPMGR_CB_IXTV_GETPOSITION                   =(0x00010004),
    APPMGR_CB_IXTV_STOP                          =(0x00010005),
    APPMGR_CB_IXTV_GET_SUPPORTED_SPEEDS          =(0x00010006),
    APPMGR_CB_IXTV_GETDURATION                   =(0x00010007),
    APPMGR_CB_IXTV_NOTIFY_BOF                    =(0x00010008),
    APPMGR_CB_IXTV_NOTYFY_EOF                    =(0x00010009),
    APPMGR_CB_IXTV_NOTIFY_SPEED                  =(0x0001000A),
    APPMGR_CB_IXTV_NOTYFY_POSITION               =(0x0001000B),
    APPMGR_CB_XTREAMPLAY                         =(0x00010500),
    APPMGR_CB_XTREAMPLAY_ENABLEFRAMETICKS        =(0x00010501),
    APPMGR_CB_XTREAMPLAY_FRAMETICKRECEIVED       =(0x00010502),
    APPMGR_CB_BOOK_ENABLEREMINDERS               =(0x00010A00),
    APPMGR_CB_BOOK_SIGNALITVREMINDER             =(0x00010A01),
    APPMGR_CB_BOOK_ACCEPTREMINDER                =(0x00010A02),
    APPMGR_CB_UPDATE_BMAIL_STATUS                =(0x00010B00),
    APPMGR_CB_UPDATE_USER_MUTE_STATUS            =(0x00010B01),
    APPMGR_CB_IPPLAYER                           =(0x00012000),
    APPMGR_CB_IPPLAYER_CREATE_PLAYER             =(0x00012001),
    APPMGR_CB_IPPLAYER_DESTROY_PLAYER            =(0x00012002),
    APPMGR_CB_IPPLAYER_CREATE_PLAYER_SESSION     =(0x00012003),
    APPMGR_CB_IPPLAYER_DESTROY_PLAYER_SESSION    =(0x00012004),
    APPMGR_CB_IPPLAYER_START_PLAY                =(0x00012005),
    APPMGR_CB_IPPLAYER_STOP_PLAY                 =(0x00012006),
    APPMGR_CB_IPPLAYER_SET_POSITION              =(0x00012007),
    APPMGR_CB_IPPLAYER_SET_SPEED                 =(0x00012008),
    APPMGR_CB_IPPLAYER_GET_POSITION              =(0x00012009),
    APPMGR_CB_IPPLAYER_GET_SPEED                 =(0x0001200A),
    APPMGR_CB_IPPLAYER_GET_PLAYER_STREAM_STATUS  =(0x0001200B),
    APPMGR_CB_IPPLAYER_GET_PLAYER_ERROR          =(0x0001200C),
    APPMGR_CB_IPPLAYER_GET_CATALOGUE             =(0x0001200D),
    APPMGR_CB_IPPLAYER_GET_SYNOPSIS              =(0x0001200E),
    APPMGR_CB_IPPLAYER_GET_FECM                  =(0x0001200F),
    APPMGR_CB_IPPLAYER_GET_ASSETID               =(0x00012010),
    APPMGR_CB_IPPLAYER_GET_EXTENDED_EVENT_INFO   =(0x00012011),
    APPMGR_CB_IPPLAYER_GET_PROGRAM_GROUP_LIST    =(0x00012012),
    APPMGR_CB_IPPLAYER_GET_PROGRAM_EVENT_LIST    =(0x00012013),
    APPMGR_CB_AMS_WRITE_APP_TRANSITION_LOG       =(0x00012014),
    APPMGR_CB_AMS_WRITE_APPLICATION_LOG          =(0x00012015),
    APPMGR_CB_REQUEST_RECREATE_OSD               =(0x00012016),
    APPMGR_CB_GET_VIDEO_RESOLUTION               =(0x00012017),
    APPMGR_CB_RETURNPATH                         =(0x00012018),
    APPMGR_CB_READ_RESOURCE                         =(0x00012019),
    APPMGR_CB_RES_ACQUISITION_STATUS             =(0x0001201A),
    APPMGR_CB_SET_APP_TYPE                         =(0x0001201B),
    APPMGR_CB_JEPG_SHUTDOWN                         =(0x0001201C),
    APPMGR_GET_PTS_PCR                           = (0x0001201D),
    APPMGR_CB_GET_APP_FDR                        = (0x0001201E),
    APPMGR_CB_IMAGE_RUNNING_FROM_RAM             = (0x0001201F),
    APPMGR_CB_LOW_BATTERY_HANDLER				 =(0X00012020),
    APPMGR_CB_GET_BATTERY_STATUS                 =(0X00012021),
    APPMGR_CB_GET_CA_SYSTEM_ID                   =(0X00012022),
    APPMGR_CB_HASHFILE_INVALID                   = (0X00012023),
    APPMGR_CB_GET_CONTENT_IDENTIFIER             =(0X00012024),
    APPMGR_CB_GET_USER_PREF_DISPLAY_RESOLUTION   =(0X00012025),
    APPMGR_CB_CABLEVOD_GET_VOD_GROUP_ID          =(0X00012026),
    APPMGR_CB_CABLEPLAYER_GET_EVENT_REF          =(0X00012027),
    APPMGR_CB_CABLEPLAYER_GET_TUNING_PARAMS      =(0X00012028),
    APPMGR_CB_CABLEPLAYER_REG_SUPPLEMENTARY_SEC  =(0X00012029),
    APPMGR_CB_VOD2PLAYER_CREATE_PLAYER_SESSION   =(0X00012030),
    APPMGR_CB_GET_VOD_PLAYER_TYPE                =(0X00012031),
    APPMGR_CB_CABLEPLAYER_GET_VOD_SERVER_URL     =(0X00012032),
    APPMGR_CB_CABLEPLAYER_IS_CABLE_VOD_SUPPORTED =(0X00012033),
    APPMGR_CB_CABLEPLAYER_GET_NIT_CABLE_VOD_OTHER_NW_ID =(0X00012034),
    APPMGR_CB_CABLEPLAYER_GET_DELIVERY_PARAMS     =(0X00012035),
    APPMGR_CB_SET_VOD_SNMP_INFO                  =(0X00012036),
    APPMGR_CB_GET_CLIENT_APP_FDR_NAME			 =(0X00012037),
    APPMGR_CB_NOTIFY_APP_MESSAGE                 =(0X00012038),
    APPMGR_CB_SET_KEY_EVENT_MODE                 =(0X00012039),
    APPMGR_CB_IPPLAYER_GET_ERRORGROUP_CODE       =(0X0001203A),
    APPMGR_CB_CREATE_PLAYER_SESSION_EX           =(0X0001203B),
    APPMGR_CB_SET_PLAYER_PARAMETERS              =(0X0001203C),
    APPMGR_CB_START_PLAYER_SESSION               = (0X0001203D),
    APPMGR_CB_SET_SW_DWLD_STATE                  =(0X0001203E),
    APPMGR_CB_IS_SW_DWLD_INFO_PENDING            =(0X0001203F),
    APPMGR_CB_GET_SW_DWLD_INFO                   =(0X00012040),
    APPMGR_CB_SET_SW_DWLD_LISTENER_CALLBACK      =(0X00012041),
    APPMGR_CB_GET_APPLICATION_TYPE               =(0X00012042),
    APPMGR_CB_START_TIMER                        =(0X00012043),
    APPMGR_CB_STOP_TIMER                         =(0X00012044),
    APPMGR_CB_GET_NUM_ENHANCED_KEY               =(0X00012045),
    APPMGR_CB_GET_ENHANCED_KEY_INFO              =(0X00012046),
    APPMGR_CB_GET_ENHANCED_KEY_DURATION          =(0X00012047),
    APPMGR_CB_NVRAM_GET_SCREENSAVER_SETTINGS     =(0X00012048),
    APPMGR_CB_AUTOSTANDBY_ACTION_ON_KEY_PRESSED  = (0X00012049),
    APPMGR_CB_CABLEVOD_GET_VOD_GROUP_ID_EX       =(0X0001204A),
    APPMGR_CB_GET_SGD_FROM_VOD_BARKER_TSID       =(0X0001204B),
    APPMGR_CB_LAUNCH_OVERLAY_APPLICATION         =(0X0001204C),
    APPMGR_CB_PROPAGATE_SYSTEM_EVENT_INFO        =(0X0001204D),
    APPMGR_CB_VOD_IS_TSID_SUPPORTED_FROM_SRM     =(0X0001204E),
    APPMGR_CB_RESET_LAST_SGD_NIT_VERSION         =(0X0001204F),
    APPMGR_CB_LEDDISPLAY_SHOWSTRING				= (0X00012050),
    APPMGR_CB_LEDDISPLAY_CLEAR					= (0X00012051),
    APPMGR_CB_LEDDISPLAY_INIT					= (0X00012052),
    APPMGR_CB_IS_OVERLAY_APP_USE_OFF_SCREEN     = (0X00012053),
    APPMGR_CB_CONFIGURE_PSTN					= (0X00012054),
    APPMGR_CB_CONTROL_VIDEO_PLANE			= (0X00012055),
    APPMGR_CB_REGISTER_ALARM_CLIENT             = (0X00012056),
    APPMGR_CB_SET_ALARM_CALL                     = (0X00012057),
    APPMGR_CB_PLAYER_CREATE_PLAYER              =(0X00012058),
    APPMGR_CB_PLAYER_DESTROY_PLAYER             =(0X00012059),
    APPMGR_CB_CREATE_MEDIA_PLAYER_SESSION_EX    =(0X0001205A),
    APPMGR_CB_PLAYER_DESTROY_PLAYER_SESSION     =(0X0001205B),
    APPMGR_CB_START_MEDIA_PLAYER_SESSION        =(0X0001205C),
    APPMGR_CB_PLAYER_START_PLAY                 =(0X0001205D),
    APPMGR_CB_PLAYER_STOP_PLAY                  =(0X0001205E),
    APPMGR_CB_PLAYER_SET_POSITION               =(0X0001205F),
    APPMGR_CB_PLAYER_SET_SPEED                  =(0X00012060),
    APPMGR_CB_PLAYER_GET_POSITION               =(0X00012061),
    APPMGR_CB_PLAYER_GET_SPEED                  =(0X00012062),
    APPMGR_CB_PLAYER_GET_DURATION               =(0X00012063),
    APPMGR_CB_PLAYER_GET_PLAYER_STREAM_STATUS   =(0X00012064),
    APPMGR_CB_PLAYER_GET_ERRORGROUP_CODE        =(0X00012065),
    APPMGR_CB_PLAYER_UPDATE_PLAYBACK_INFO       =(0X00012066),
    APPMGR_CB_PLAYER_SET_PLAYER_PARAMETERS      =(0X00012067),
    APPMGR_CB_RP_REGISTER_NOTIFICATION          =(0X00012068),
    APPMGR_CB_RP_UNREGISTER_NOTIFICATION        =(0X00012069),
    APPMGR_CB_CABLEPLAYER_GET_ASSET_FLAGS       =(0X00012070),
    APPMGR_CB_CABLEPLAYER_GET_TSTV_WINDOW       =(0X00012071),
    APPMGR_CB_SET_NWF_PLB_DELIVERY_DESCRIPTOR   =(0X00012072),
    APPMGR_CB_CLEAR_NWF_PLB_DELIVERY_DESCRIPTOR =(0X00012073),
    APPMGR_CB_SET_SUBTITLE_ENABLE_STATE         =(0X00012074),
    APPMGR_CB_OVERLAY_EXIT                      =(0X00012075),
    APPMGR_CB_GET_RETURNPATH_AVAILABILITY       =(0X00012076),
    APPMGR_CB_SET_TIMER                         =(0X00012077),
    APPMGR_CB_CLEAR_TIMER                       =(0X00012078),

#if (defined FEATURE_LONG_REPEAT_KEY_SUPPORT || defined FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR)
    APPMGR_CB_GET_ENHANCED_KEY_CONFIG           =(0X00012079),
#endif

    APPMGR_CB_GET_LEGACY_IAPP_KEY_HANDLING_INFO =(0X00012080),
    APPMGR_CB_RESET_MUTE_ON_APP_EXIT			=(0X00012081),
    APPMGR_CB_MDM_DESTROY_IMAGE_CONTENT_REQUEST =(0X00012082),
    APPMGR_CB_IS_ADVANCEDENGINE_ENABLED = (0X00012083),
#ifdef FEATURE_APPSTORE
	APPMGR_CB_APPSTORE_PAITXMLVER_LINKAGE_DESCRIPTOR =(0X00012084),
#endif

    APPMGR_CB_HANDLE_ENHANCED_KEY_PRESS = (0X00012085),

#if (defined FEATURE_MULTIPLE_SURFACE_PLANES || defined FEATURE_MULTIPLE_SURFACE_CANVAS)
	APPMGR_CB_REQUEST_CREATE_OSD				=(0X00012086),
	APPMGR_CB_REQUEST_DESTROY_OSD				=(0X00012087),
#endif
#ifdef FEATURE_APPSTORE
     APPMGR_CB_GET_PAIT_PROFILE_ID = (0X00012088),
#endif

 #ifdef FEATURE_MCHAI_DEBUGGER
	APPMGR_CB_GET_APP_RHE                       = (0X0001FFFF),
 #endif

    APPMGR_CB_TERMINATOR                        =(0x00000000)
}APPMGR_CALLBACK_FUNCTION_ID;

/*
  Each callback will be passed the ID of the operation that caused it to be
  invoked and some data that is specific to the operation. Please see below
  for the details of data that is passed for each operation:

  Operation ID                                      Data argument
  ------------                                      -------------

  APPMGR_CB_IPPLAYER_CREATE_PLAYER                  APPMGR_CB_IPPLAYER_CREATE_PLAYER_DATA *
  APPMGR_CB_IPPLAYER_DESTROY_PLAYER                 APPMGR_CB_IPPLAYER_DESTROY_PLAYER_DATA *
  APPMGR_CB_IPPLAYER_CREATE_PLAYER_SESSION          APPMGR_CB_IPPLAYER_CREATE_PLAYER_SESSION_DATA *
  APPMGR_CB_IPPLAYER_DESTROY_PLAYER_SESSION         APPMGR_CB_IPPLAYER_DESTROY_PLAYER_SESSION_DATA *
  APPMGR_CB_IPPLAYER_START_PLAY                     APPMGR_CB_IPPLAYER_START_PLAY_DATA *
  APPMGR_CB_IPPLAYER_STOP_PLAY                      APPMGR_CB_IPPLAYER_STOP_PLAY_DATA *
  APPMGR_CB_IPPLAYER_SET_POSITION                   APPMGR_CB_IPPLAYER_SET_POSITION_DATA *
  APPMGR_CB_IPPLAYER_SET_SPEED                      APPMGR_CB_IPPLAYER_SET_SPEED_DATA *
  APPMGR_CB_IPPLAYER_GET_POSITION                   APPMGR_CB_IPPLAYER_GET_POSITION_DATA *
  APPMGR_CB_IPPLAYER_GET_SPEED                      APPMGR_CB_IPPLAYER_GET_SPEED_DATA *
  APPMGR_CB_IPPLAYER_GET_PLAYER_STREAM_STATUS       APPMGR_CB_IPPLAYER_GET_PLAYER_STREAM_STATUS_DATA *
  APPMGR_CB_IPPLAYER_GET_PLAYER_ERROR               APPMGR_CB_IPPLAYER_GET_PLAYER_ERROR_DATA *
  APPMGR_CB_IPPLAYER_GET_CATALOGUE                  APPMGR_CB_IPPLAYER_GET_CATALOGUE_DATA *
  APPMGR_CB_IPPLAYER_GET_SYNOPSIS                   APPMGR_CB_IPPLAYER_GET_SYNOPSIS_DATA *
  APPMGR_CB_IPPLAYER_GET_FECM                       APPMGR_CB_IPPLAYER_GET_FECM_DATA *
  APPMGR_CB_IPPLAYER_GET_ASSETID                    APPMGR_CB_IPPLAYER_GET_ASSETID_DATA *

*/

/* Structures and #defines for use with the Callbacks */

#ifdef FEATURE_APPSTORE
typedef struct {
	UBYTE version;
	UBYTE paitLinkageDesType;
	UBYTE paitAppID;
}APPMGR_CB_APPSTORE_PAITXMLVER_LINKAGE_DESCRIPTOR_DATA;

#endif

#define APPMGR_MAX_EVENT_NAME_LEN   (62)    /* 30 + null terminator - Taken from iKonics+ iPG */

typedef struct {
    SERVICE_REF             service_ref;
    GENRE_SCH_GRID_EVENT    event;
    UBYTE                   flags;
    UBYTE                   event_name[APPMGR_MAX_EVENT_NAME_LEN];
}APPMGR_CB_BOOK_SIGNALITVREMINDER_DATA;

/* These defines are used in the 'flags' bitmap above */
#define APPMGR_BOOK_PREFER_AUTO_TUNE    (1)
#define APPMGR_BOOK_PPV_EVENT           (2)

typedef struct{
    SERVICE_REF     service_ref;
    USHORT          event_id;
    UBYTE           action;
}APPMGR_CB_BOOK_ACCEPTREMINDER_DATA;

/* These defines are used in the 'action' field above */
#define APPMGR_BOOK_REJECT                  (0)
#define APPMGR_BOOK_ACCEPT_AND_AUTO_TUNE    (1)
#define APPMGR_BOOK_ACCEPT_NO_AUTO_TUNE     (2)


#ifdef  FEATURE_GIRGIT_1_0

/* Use this for reading resource from old resourcepool and for new resourcepool
   use functions from natrputil.c */
typedef struct
{
    UBYTE type;
    ULONG location;
    ULONG id;
    UBYTE *data;
    ULONG size;
    UBYTE link_type;
    UBYTE girgit_action;
    ULONG extra_info;
}APPMGR_CB_READ_RESOURCE_DATA;

#endif

typedef struct _APPMGR_CB_RP_NOTIFICATION
{
    ULONG RPID;                 /* resource pool ID */
    ULONG resp_type;            /* type of the resource */
    void* handler;              /* call back function */
} APPMGR_CB_RP_NOTIFICATION;

typedef struct _APPMGR_SUPPORTED_SPEEDS
{
    UBYTE no_elements;
    LONG* supported_speeds;
}APPMGR_SUPPORTED_SPEEDS;

typedef struct _APPMGR_PLAYBACK_SET_POSITION
{
    LONG position;
    LONG offset;
}APPMGR_PLAYBACK_SET_POSITION;

typedef struct
{
    TAG obj_tag;
    TAG data;
    ULONG size;
    UBYTE status;
}APPMGR_CB_RES_ACQUISITION_STATUS_DATA;

typedef ULONG APPMGR_CONTENT_TYPE;

typedef enum
{
   APPMGR_ENGINE_TYPE_NONE = 0,
   APPMGR_ENGINE_TYPE_LEGACY = 1,
   APPMGR_ENGINE_TYPE_ADVANCED = 2,
   APPMGR_ENGINE_TYPE_DALVIK = 3,
   APPMGR_ENGINE_TYPE_NETFLIX = 4,
   APPMGR_ENGINE_TYPE_COBALT = 5

}APPMGR_ENGINE_TYPE;

typedef USHORT APP_TAG;
typedef void* APPTAG;

typedef enum {
    APPMGR_APPLICATION_STATE_IDLE,
    APPMGR_APPLICATION_STATE_BUSY
} APPMGR_APPLICATION_STATE;

typedef enum {
    APPMGR_APP_TYPE_CEPG,
    APPMGR_APP_TYPE_JEPG,
    APPMGR_APP_TYPE_ITV
}APPMGR_APP_TYPE;

typedef STATUS(*APPMGR_EXIT_CALLBACK)(void);

/* Application manager application handle. This is a unique value which identifies an individual application.*/
typedef ULONG APPMGR_ApplicationHandle;


typedef struct _APPMGR_SHOW_DATA
{
	UBYTE *url;
	APPMGR_ENGINE_TYPE engineType;
	UBYTE  appType;
	UBYTE *appName;
#ifdef FEATURE_NGBH_SUPPORT
	ULONG appId;
	ULONG providerID;
	UBYTE *extraInfo;
#endif

}APPMGR_SHOW_DATA;

typedef struct {
    UBYTE   *szStartURL;            /* Start URL */
    APPMGR_EXIT_CALLBACK onExit;    /* Ptr to iPG supplied callback routine that will be
                                       called when control is to be returned to the iPG.
                                       Exit Callback function must return OK if it handles
                                       the callback - ERROR otherwise */
    APPMGR_EXIT_CALLBACK onExitCompleted;
    TAG     area_tag;               /* Screen area tag */
    TAG     offscreen_area_tag;     /* Offscreen area tag */
    BOOLEAN protect_still_plane;    /* If set the iTV Engine must not load new backgound images onto the still plane */
    BOOLEAN video_shown;            /* Whether video is currently being shown (i.e. not hidden) */
    BOOLEAN is_overlay_app;         /* Whether the application is Overlay Application or not */
    UBYTE   engine_type;           /* Browser engine in which url will be launched ,Legacy or Advanced(Netfront)*/
    UBYTE	   *appName;	/* the application name that is valid in case the application is of java type */
    void* onscreen_plane_id; /* onscreen plane id */
    void* offscreen_plane_id; /* offscreen palne id */
    LONG       client_gfx_hndl;    /*client handle for MPF*/
#ifdef FEATURE_NGBH_SUPPORT
	UBYTE *extraInfo;
#endif
    BOOLEAN isItvApp; /* Whether its ITV App or EPG application */
	ULONG appHandle; /*CMAF Application Handle */
} APPMGR_START_DATA;


/* Data passed during Application Destroy and registered engine HideComplete notification*/
typedef struct APPMGR_APP_DESTROY_PARAMS_
{
	ULONG requestId; /* unique id for the request */
	ULONG appHandle; /* Application handle */
	BOOLEAN launchPrevApp; /* set to TRUE to launch another application after destroy request */
	BOOLEAN isEngineStopNeeded; /* set to TRUE to stop the engine after destroy */
	BOOLEAN isForceStopNeeded;  /* set to TRUE to kill the process forcefully even though process.cfg is configured  with ON_BOOTUP_DELAY */
	STATUS status; /* registered engine sets the status of its hide callback processing and pass it to appmgr */
}APPMGR_APP_DESTROY_PARAMS;

/* Payload passed with APPMGR_EV_APPLICATION_HIDE event */
typedef struct APPMGR_APP_HIDE_PARAMS_
{
    ULONG requestId; /* unique id for the request */
    ULONG appHandle; /* Application handle */
    BOOLEAN popStack;
}APPMGR_APP_HIDE_PARAMS;

/* Data passed along with APPMGR_REDRAW_CALLBACK engine callback */
typedef struct APPMGR_APP_REDRAW_PARAMS_
{
    TAG areaTag;
    TAG offscreenAreaTag;
}APPMGR_APP_REDRAW_PARAMS;

/* Data passed along with APPMGR_HANDLE_TRIGGER_CALLBACK engine callback */
typedef struct APPMGR_APP_TRIGGER_PARAMS_
{
    ULONG event;
    void *payload;
}APPMGR_APP_TRIGGER_PARAMS;

/* Data passed along with APPMGR_HANDLE_ERROR_CODE_CALLBACK engine callback */
typedef struct APPMGR_APP_ERROR_CODE_PARAMS_
{
    APPMGR_ApplicationHandle appHandle;
    USHORT *errorCode;
}APPMGR_APP_ERROR_CODE_PARAMS;

/* Data passed along with APPMGR_HANDLE_LOW_MEMORY_CALLBACK engine callback */
typedef struct APPMGR_APP_LOW_MEMORY_PARAMS_
{
    ULONG reserved; /*placeholder, currently not used*/
}APPMGR_APP_LOW_MEMORY_PARAMS;

/* Data passed along with APPMGR_MESSAGE_RECEIVED_CALLBACK engine callback */
typedef struct APPMGR_APP_MSG_RECEIVED_PARAMS_
{
    APPMGR_ApplicationHandle appHandle;
    USHORT message_size;
    UBYTE* message_payload;
}APPMGR_APP_MSG_RECEIVED_PARAMS;

/* Data passed along with APPMGR_SHOWVIEW_CALLBACK engine callback */
typedef struct APPMGR_APP_SHOWVIEW_PARAMS_
{
     ULONG reserved; /*placeholder, currently not used*/
}APPMGR_APP_SHOWVIEW_PARAMS;

/* Data passed along with APPMGR_HIDEVIEW_CALLBACK engine callback */
typedef struct APPMGR_APP_HIDEVIEW_PARAMS_
{
     ULONG reserved; /*placeholder, currently not used*/
}APPMGR_APP_HIDEVIEW_PARAMS;


/*! \brief   Type of event references */
typedef enum
{
    APPMGR_EVENT_REF_TAG_DVB = 0
}APPMGR_EVENT_REF_TYPE;

typedef struct _APPMGR_RECTANGLE {
    USHORT x;
    USHORT y;
    USHORT height;
    USHORT width;
} APPMGR_RECTANGLE;

#ifdef FEATURE_OVERLAY_APP
/* Overlay Application Data Structures */

/*!< @brief Illegal handle value for APPMGR_APPLICATION_HANDLE */
#define APPMGR_ILLEGAL_APPLICATION_HANDLE           (0xFFFFFFFFU)

/*!< @brief Application handle value for Default EPG */
#define APPMGR_DEFAULT_EPG_APPLICATION_HANDLE           (0U)

/*!< @brief Illegal handle value for APPMGR_APPLICATION_MESSAGE_ID */
#define APPMGR_ILLEGAL_MESSAGE_ID           (0)

/*!< @brief The maximum allowed number of message communication by Application
    at any instance.
 */
#ifndef MAX_ALLOWED_MESSAGE_COMMUNICATION
    #define MAX_ALLOWED_MESSAGE_COMMUNICATION   (10)
#endif

/*!< @brief The maximum allowed number of simultaneous Applications
    running.
 */
#ifndef MAX_ALLOWED_SIMULTANEOUS_APPLICATIONS
    #define MAX_ALLOWED_SIMULTANEOUS_APPLICATIONS   (2)
#endif

/*!< @brief An unique value which identifies an individual application.
    The default application shall always have a handle value of zero.
 */
typedef ULONG APPMGR_APPLICATION_HANDLE;

/*!< @brief An unique value which identifies an individual application.
    The default application shall always have a handle value of zero.
 */
typedef ULONG APPMGR_APPLICATION_MESSAGE_ID;

/* Application States */
typedef enum
{
    APPMGR_APP_STATE_UNDEF	= 0,
    APPMGR_APP_STATE_ACTIVE_FOCUSSED	= 1,
    APPMGR_APP_STATE_ACTIVE_UNFOCUSSED	= 2,
    APPMGR_APP_STATE_MINIMIZED	= 3,
    APPMGR_APP_STATE_CREATED		= 4,
    APPMGR_APP_STATE_DESTROYED	= 5,
	APPMGR_APP_STATE_FAILED		= 6,
	APPMGR_APP_STATE_LOADING	= 7,
	APPMGR_APP_STATE_PAUSED		= 8,
    APPMGR_APP_STATE_LAST
}APPMGR_APP_STATE;

typedef enum _APPMGR_LIST_FILTER_MASK
{
    APPMGR_LIST_FILTER_MASK_NONE			= 0x00,
    APPMGR_LIST_FILTER_MASK_APP_STATE		= 0x01,
    APPMGR_LIST_FILTER_MASK_APP_TYPE		= 0x02,
    APPMGR_LIST_FILTER_MASK_APP_MODE		= 0x04,
    APPMGR_LIST_FILTER_MASK_MAX				= 0xFFFF
} APPMGR_LIST_FILTER_MASK;

typedef enum _APPMGR_APP_STATE_MASK
{
    APPMGR_APP_STATE_LOADING_MASK             = 0x01,
    APPMGR_APP_STATE_FOCUSSED_MASK            = 0x02,
    APPMGR_APP_STATE_UNFOCUSSED_MASK          = 0x04,
    APPMGR_APP_STATE_PAUSED_MASK              = 0x08,
    APPMGR_APP_STATE_HIDDEN_MASK              = 0x10,
    APPMGR_APP_STATE_MASK_MAX                 = 0x40
} APPMGR_APP_STATE_MASK;

typedef enum _APPMGR_APP_TYPE_MASK
{
    APPMGR_APP_TYPE_EVENT_BOUND_MASK             = 0x01,
    APPMGR_APP_TYPE_SERIVCE_BOUND_MASK           = 0x02,
    APPMGR_APP_TYPE_SERIVCE_UNBOUND_MASK         = 0x04,
    APPMGR_APP_TYPE_MASK_MAX                     = 0x08
} APPMGR_APP_TYPE_MASK;

typedef enum _APPMGR_APP_EXECUTION_MODE_MASK
{
    APPMGR_APP_EXECUTION_MODE_STANDALONE_DEFAULT_MASK         = 0x01,
    APPMGR_APP_EXECUTION_MODE_OVERLAY_MASK                    = 0x02,
    APPMGR_APP_EXECUTION_MODE_STANDALONE_MASK                 = 0x04,
    APPMGR_APP_EXECUTION_MODE_SHARED_OSD_MASK                 = 0x08,
    APPMGR_APP_EXECUTION_MODE_MASK_MAX                        = 0x10
} APPMGR_APP_EXECUTION_MODE_MASK;

typedef APPMGR_APP_STATE APPMGR_OVERLAY_APP_STATE;
typedef struct _APPMGR_OVERLAY_PROPERTIES {
    ULONG 				application_id;
    ULONG 				provider_id;
    BOOLEAN 			is_full_screen;
    BOOLEAN             is_service_bound;
    APPMGR_RECTANGLE    overlay_input_rect;/*These parameters will be taken from PAIT or client configuration*/
    APPMGR_RECTANGLE    overlay_output_rect;
    APPMGR_RECTANGLE    overlay_active_bounds;/*This is the active bound. can be overridded using APPMGRSetApplicationBounds by application*/
    APPMGR_ENGINE_TYPE  engine_type;           /*!< Browser in which url will be launched ,Legacy or Advanced(Netfront)*/
    void*               appData;
} APPMGR_OVERLAY_PROPERTIES;

/** @brief Application Information structure. This structure provides information about an
 *  application which is currently loaded by an application engine and under the control of the app manager. The strings defined
 *  by this structure are null terminated and their length cannot exceed #MAX_STRING_LENGTH.
 */
typedef struct APPMGR_ApplicationInfo
{
    APPMGR_RECTANGLE		overlay_rect;/*This is the active bound*/
    ULONG 					application_id;
    ULONG 					provider_id;
    UBYTE					*url;                /*!< @brief A string string containing the URI of the application */
    BOOLEAN 				is_full_screen;
    BOOLEAN					default_application;                /*!< @brief The Application is  default EPG */
    APPMGR_APPLICATION_HANDLE application_handle;         /*!< @brief The application handle of this application */
    USHORT					appTag;                                     /* The TAG of the iTV engine that executes the URL */
    APPMGR_APP_STATE		current_state;                     /*!< @brief The current state of the application */
    APPMGR_APP_STATE		previous_state;                    /*!< @brief The previous state of the application */
    BOOLEAN             is_service_bound;
    void*                   appData;
    APPMGR_ENGINE_TYPE engine_type;           /*!< Browser in which url will be launched ,Legacy or Advanced(Netfront)*/
    APPMGR_RECTANGLE    overlay_input_rect;
    APPMGR_RECTANGLE    overlay_output_rect;
} APPMGR_APPLICATION_INFO;

typedef struct APPMGR_ApplicationFilter
{
    ULONG filter_mask;
    APPMGR_APP_STATE_MASK state_mask;                        /*!< @brief The current state of the application */
    APPMGR_APP_TYPE_MASK type_mask;                               /*!< @brief The type of current application.*/
    APPMGR_APP_EXECUTION_MODE_MASK  execution_mode_mask;            /*!< @brief The execution mode of current application.*/
} APPMGR_APPLICATION_FILTER;

/** @brief Application Information structure. This structure provides information about an
 *  application which is currently loaded by an application engine and under the control of the app manager. The strings defined
 *  by this structure are null terminated and their length cannot exceed #MAX_STRING_LENGTH.
 */
typedef struct APPMGR_ApplicationStateChangeInfo
{
    APPMGR_APPLICATION_HANDLE application_handle;         /*!< @brief The application handle of this application */
    APPMGR_APP_STATE current_state;                     /*!< @brief The current state of the application */
    APPMGR_APP_STATE previous_state;                    /*!< @brief The previous state of the application */
} APPMGR_APP_STATE_CHANGE_INFO;


/** @brief Application Information structure. This structure provides information about an
 *  application which is currently loaded by an application engine and under the control of the app manager. The strings defined
 *  by this structure are null terminated and their length cannot exceed #MAX_STRING_LENGTH.
 */
typedef struct APPMGR_ApplicationMessageData
{
    APPMGR_APPLICATION_MESSAGE_ID message_id;          /*!< @brief The application message identifier */
    APPMGR_APPLICATION_HANDLE application_handle;     /*!< @brief The application handle of the application
                                                        to which the message has to be sent */
    ULONG sender_application_id;                         /*!< @brief Unique sender application ID */
    ULONG sender_provider_id;                         /*!< @brief Unique sender application provider ID */
    ULONG message_size;                             /*!< @brief The message size in Bytes */
    UBYTE *message_payload;                         /*!< @brief The message payload */
} APPMGR_APP_MESSAGE_DATA;

/** @brief Application Information structure. This structure provides information about an
 *  application which is currently loaded by an application engine and under the control of the app manager. The strings defined
 *  by this structure are null terminated and their length cannot exceed #MAX_STRING_LENGTH.
 */
typedef struct APPMGR_ApplicationMessageNotifyInfo
{
    APPMGR_APPLICATION_MESSAGE_ID message_id;          /*!< @brief The application message identifier */
} APPMGR_APP_NOTIFY_MESSAGE;
/* APPMGR_CB_OVERLAY_PROPERTIES operation data */
typedef struct
{
    UBYTE* url;
    BOOLEAN valid_overlay_properties;
    APPMGR_OVERLAY_PROPERTIES overlay_properties;
} APPMGR_CB_OVERLAY_PROPERTIES;

/* OverLay application property type */
typedef enum
{
    APPMGR_OVERLAY_PROPERTY_NONE = 0,
    APPMGR_OVERLAY_PROPERTY_BOUNDS = 1
}APPMGR_OVERLAY_PROPERTY_TYPE;

typedef struct APPMGR_ApplicationPropertyChangeInfo
{
    APPMGR_APPLICATION_HANDLE application_handle;
    APPMGR_OVERLAY_PROPERTY_TYPE property_type;
} APPMGR_APP_PROPERTY_CHANGE_INFO;

#endif /* FEATURE_OVERLAY_APP */


/* API neutral definition of the SERVICE_STATUS payload associated with
   an EV_SERVICE_STATUS event. The xConnection parameter is only used
   in an XTV build, for non-XTV builds set this parameter to 0 */
typedef struct {
    SERVICE_REF     serviceRef;
    SERVICE_STATUS  status;
    TAG             xConnection;
} APPMGR_SERVICE_STATUS;

/* Each keyboard supported by the EPG must have a keyboard mapping table. The purpose of this
   table is to translate API event codes (such as EV_IR_KEYBOARD_KEY_001) to Unicode characters or
   AppMgr events (APPMGR_KEYBOARD...)
   NOTE : There is currently a limit of 4 keyboards that may be registered with the AppMgr */
typedef struct {
    ISO639 language;            /* The ISO639 language implemented by this keyboard. */
    ULONG  spaceChar;           /* Character for EV_IR_KEYBOARD_KEY_SPACE */
    /* Table entry 0 is char for EV_IR_KEYBOARD_KEY_001, entry 192 is char for EV_IR_KEYBOARD_KEY_193 */
    ULONG  capsOffTable[193];   /* Table for caps lock off */
    ULONG  capsOnTable[193];    /* Table for caps lock on */
} APPMGR_KEYBOARD_MAPPING_TABLE;

typedef struct {
    const UBYTE  *keyboardName;                     /* User friendly name of this keyboard */
    const APPMGR_KEYBOARD_MAPPING_TABLE **mappings;       /* Array of keyboard mapping table pointers, default language first */
    UBYTE        numLanguages;                      /* Number of ISO639 languages implemented by this keyboard
                                                       (length of mappings array) */
} APPMGR_KEYBOARD;

typedef STATUS(*APPMGR_CALLBACK_FN)(ULONG opId, void *data);

typedef struct {
    ULONG                   opId;
    APPMGR_CALLBACK_FN      callback;
}APPMGR_CALLBACK_ENTRY;

typedef struct _APP_FONT {
        CORE_FONT   *coreFont;            /*CORE_FONT for static fonts*/
        UBYTE       *coreFontData;         /*Pointer to font data*/
        ULONG       coreFontSize;          /*Length of font data, for FFS files*/
        UBYTE       *fontName;             /*Font name*/
        BOOLEAN     dynamicRegister;       /*TRUE is font is dynamic (downloaded)*/
        UBYTE       langCharset;          /*The language charset implemented by this font (e.g. CHARSET_ARABIC)*/
        UBYTE 	    visibleCharset;       /*The visible charset used when rendering test in this font (e.g. CHARSET_UNICODE)*/
        UBYTE       pointSize;            /*Point size the font implements, 0 for scaleable*/
        UBYTE       font_type;             /*The CORE type of this font*/
        ULONG 	    fontStyle;             /*The fontStyle supported for e.g Bold,Italic etc*/
        UBYTE       *fontFamily;          /*The font family name of the font*/
	 	ULONG	    language_id;		/*Applicable to PANORAMA font.*/
	void* fontSpecficData; /* data specific to a particular font type - e.g. for font_type = TYPE_PANORAMA_EXT_FONT, fontSpecficData is of type (PROCESSED_FONT_DATA *)
	                                                                                                        for font_type = TYPE_SINOTYPE_FONT, fontSpecificData is of type (UBYTE*) */

} APP_FONT;
/******************************************************************************
 ************** Data structure needed for IP_Player (VOD) *********************
 ******************************************************************************/
/* General defines */
#define APPMGR_VOD_CUR_POSITION    0x80000000
#define APPMGR_VOD_END_POSITION    0x7FFFFFFF
#define APPMGR_VOD_BEGINNING_POSITION 0x00000000

#define APPMGR_VOD_SEEK_SET     (0)
#define APPMGR_VOD_SEEK_CUR     (1)
#define APPMGR_VOD_SEEK_END     (2)

 /* General error codes */
#define APPMGR_VOD_SESSION_OPEN_ERROR   (4)
#define APPMGR_VOD_IP_NOT_SUPPORTED     (5)
#define APPMGR_VOD_IP_CONNECTIVITY_LOST (6)
#define APPMGR_VOD_IP_CARRIER_NOT_PRESENT (34)   /* IP carrier is absent  core macro IP_CARRIER_NOT_PRESENT */

/* Catalogue API Errors */
/* NOTE : These error values are from the STB implementation of OOB SI for RCN */
#define APPMGR_VOD_DEMAND_SI_ERROR                 (10)
#define APPMGR_VOD_INVALID_FILENAME                (APPMGR_VOD_DEMAND_SI_ERROR + 1)
#define APPMGR_VOD_ON_DEMAND_SERVER_NOT_SET        (APPMGR_VOD_DEMAND_SI_ERROR + 2)
#define APPMGR_VOD_RETURN_BUFFER_NOT_VALID         (APPMGR_VOD_DEMAND_SI_ERROR + 3)
#define APPMGR_VOD_MEMORY_REQUEST_ERROR            (APPMGR_VOD_DEMAND_SI_ERROR + 4)
#define APPMGR_VOD_ON_DEMAND_SERVERS_NOT_AVAILABLE (APPMGR_VOD_DEMAND_SI_ERROR + 5)
#define APPMGR_VOD_TFTP_REQUEST_ERROR              (APPMGR_VOD_DEMAND_SI_ERROR + 6)
#define APPMGR_VOD_TFTP_BAD_REQUEST                (APPMGR_VOD_DEMAND_SI_ERROR + 7)


/* General defines */
#define APPMGR_MEDIA_CUR_POSITION    0x80000000
#define APPMGR_MEDIA_END_POSITION    0x7FFFFFFF

#define APPMGR_MEDIA_SEEK_SET     (0)
#define APPMGR_MEDIA_SEEK_CUR     (1)
#define APPMGR_MEDIA_SEEK_END     (2)

#define APPMGR_HTTP_LO_LENGTH                  (16)
#define APPMGR_HTTP_LO_IDENTIFIDER             ("http://127.0.0.1")

/* Structure to store parameters to create IP session */
/* Types of players */
typedef enum
{
    APPMGR_IP_PLAYER = 0,
	APPMGR_CABLE_PLAYER =1,
	APPMGR_HTTP_PLAYER = 2,
    APPMGR_HTTP_LO_PLAYER = 3,
	APPMGR_PLAYER_TYPE_NONE = 0xFF
} APPMGR_PLAYER_TYPE;

/* Sort type for getting IP Catalogue from OIG */
typedef enum
{
    APPMGR_SORT_A_Z = 0,
    APPMGR_SORT_BOUQUET_ORDER
} APPMGR_IP_CATALOG_SORT_TYPE;

/* IP player stream status */
typedef enum
{
    APPMGR_STREAM_NOT_STARTED = 0,
    APPMGR_STREAM_PLAY,
    APPMGR_STREAM_PAUSED,
    APPMGR_STREAM_FF,
    APPMGR_STREAM_REWIND,
    APPMGR_STREAM_STOPPED,
    APPMGR_STREAM_REACHED_START,
    APPMGR_STREAM_REACHED_END,
    APPMGR_STREAM_REACHED_LIVE,
    APPMGR_STREAM_ERROR
} APPMGR_PLAYER_STREAM_STATUS;

typedef enum _appmgr_player_content_format
{
    APPMGR_PLAYER_CONTENT_FORMAT_UNKNOWN  = 0,
    APPMGR_PLAYER_CONTENT_FORMAT_MPEG2_TS
}APPMGR_PLAYER_CONTENT_FORMAT;

#ifdef FEATURE_HID_SUPPORT
/* Maximum device name length */
#define APPMGR_MAX_DEVICE_NAME_LEN (22)

/* Maximum HID devices */
#define APPMGR_MAX_HID_DEVICE       (2)

/* HID device info structure */
typedef struct appmgr_hid_device_info
{
    ULONG device_class;                                 /* HID device class */
    ULONG protocol;                                     /* HID protocol */
    UBYTE device_name[APPMGR_MAX_DEVICE_NAME_LEN];      /* HID Device name */
} APPMGR_HID_DEVICE_INFO;
#endif /* FEATURE_HID_SUPPORT */

/* Maximum even name length */
#define APPMGR_VOD_MAX_EVENT_NAME_LEN (255)

/* VOD Program structure */
typedef struct appmgr_vod_program
{
    UBYTE  event_name[APPMGR_VOD_MAX_EVENT_NAME_LEN]; /* Event name */
    UBYTE  event_genre;         /* Genre and Sub-genre */
    UBYTE  event_content;       /* Content rating */
    UBYTE  event_rating;        /* Parental rating */
    ULONG  event_duration;      /* Event duration */
    USHORT event_id;            /* Event ID */
    USHORT service_id;          /* Service ID */
    USHORT transport_stream_id; /* Transport stream ID */
    USHORT original_network_id; /* Original network ID */
    NDS_TIME  start_date_time;  /* Event starting date/time */
} APPMGR_VOD_PROGRAM;

/* START: ipplayer API argument structures */
/* APPMGR_CB_IPPLAYER_CREATE_PLAYER operation data */
typedef struct
{
    APPMGR_PLAYER_TYPE player_type;    /* IN: player type */
    ULONG *player_handle;              /* OUT: player handle */
} APPMGR_CB_IPPLAYER_CREATE_PLAYER_DATA;

/* APPMGR_CB_IPPLAYER_DESTROY_PLAYER operation data */
typedef struct
{
    ULONG player_handle;               /* IN: player handle */
} APPMGR_CB_IPPLAYER_DESTROY_PLAYER_DATA;

/* APPMGR_CB_IPPLAYER_CREATE_PLAYER_SESSION operation data */
typedef struct
{
    ULONG   player_handle;             /* IN: player handle */
    UBYTE  *fecm;                      /* IN: fecm data */
    USHORT  fecm_len;                  /* IN: length of fecm data */
    UBYTE  *assetID;                   /* IN: assetID of the event */
    USHORT  assetID_len;               /* IN: assetID length */
    ULONG  *session_handle;            /* OUT: session handle */
} APPMGR_CB_IPPLAYER_CREATE_PLAYER_SESSION_DATA;

/* APPMGR_CB_CABLEPLAYER_CREATE_PLAYER_SESSION_DATA operation data */
typedef struct
{
    ULONG   player_handle;             /* IN: player handle */
    UBYTE  *fecm;                      /* IN: fecm data */
    USHORT  fecm_len;                  /* IN: length of fecm data */
    UBYTE  *assetID;                   /* IN: assetID of the event */
    USHORT  assetID_len;               /* IN: assetID length */
    ULONG  *session_handle;            /* OUT: session handle */

    UBYTE  *service_name;
    USHORT  service_name_len;
    UBYTE  *offering_id;
    USHORT  offering_id_len;
    ULONG   flags;

    ULONG   group_id;                  /* IN: service group ID */
} APPMGR_CB_CABLEPLAYER_CREATE_PLAYER_SESSION_DATA;

/* APPMGR_CB_IPPLAYER_DESTROY_PLAYER_SESSION operation data */
typedef struct
{
    ULONG player_handle;               /* IN: player handle */
    ULONG session_handle;              /* IN: session handle */
} APPMGR_CB_IPPLAYER_DESTROY_PLAYER_SESSION_DATA;

/* APPMGR_CB_IPPLAYER_START_PLAY operation data */
typedef struct
{
    ULONG  player_handle;              /* IN: player handle */
    ULONG  session_handle;             /* IN: session handle */
    USHORT event_id;                   /* IN: Event ID */
    USHORT service_id;                 /* IN: Service ID */
    USHORT transport_stream_id;        /* IN: Transport stream ID */
    USHORT original_network_id;        /* IN: Original network ID */
    UBYTE *contentLocation;            /* IN: content location, received from session create success event payload */
    USHORT contentLocation_len;        /* IN: content location length */
    ULONG  start_position;             /* IN: position where to start play */
    ULONG  stop_position;              /* IN: position where to stop play */
    SHORT  speed_num;                  /* IN: speed numerator */
    USHORT speed_den;                  /* IN: speed denominator */
} APPMGR_CB_IPPLAYER_START_PLAY_DATA;

/* APPMGR_CB_IPPLAYER_STOP_PLAY operation data */
typedef struct
{
    ULONG player_handle;              /* IN: player handle */
    ULONG session_handle;             /* IN: session handle */
} APPMGR_CB_IPPLAYER_STOP_PLAY_DATA;

/* APPMGR_CB_IPPLAYER_SET_POSITION operation data */
typedef struct
{
    ULONG player_handle;              /* IN: player handle */
    ULONG session_handle;             /* IN: session handle */
    ULONG offset;                     /* IN: offset from specified position */
    UBYTE whence;                     /* IN: from which position offset needs to be added/subtracted */
} APPMGR_CB_IPPLAYER_SET_POSITION_DATA;

/* APPMGR_CB_IPPLAYER_SET_SPEED operation data */
typedef struct
{
    ULONG player_handle;              /* IN: player handle */
    ULONG session_handle;             /* IN: session handle */
    SHORT speed_numerator;            /* IN: speed numerator */
    USHORT speed_denominator;         /* IN: speed denominator */
    ULONG position;                   /* IN: from which position speed needs to be changed */
} APPMGR_CB_IPPLAYER_SET_SPEED_DATA;

/* APPMGR_CB_IPPLAYER_GET_POSITION operation data */
typedef struct
{
    ULONG player_handle;              /* IN: player handle */
    ULONG session_handle;             /* IN: session handle */
    ULONG *postion_in_msecs;          /* OUT: current position */
} APPMGR_CB_IPPLAYER_GET_POSITION_DATA;

/* APPMGR_CB_IPPLAYER_GET_DURATION operation data */
typedef struct
{
    ULONG player_handle;              /* IN: player handle */
    ULONG session_handle;             /* IN: session handle */
    ULONG *duration_in_msecs;          /* OUT: content duration */
} APPMGR_CB_IPPLAYER_GET_DURATION_DATA;

/* APPMGR_CB_IPPLAYER_GET_SPEED operation data */
typedef struct
{
    ULONG player_handle;              /* IN: player handle */
    ULONG session_handle;             /* IN: session handle */
    SHORT *numerator;                 /* OUT: speed numerator */
    USHORT *denominator;              /* OUT: speed denominator */
} APPMGR_CB_IPPLAYER_GET_SPEED_DATA;

/* APPMGR_CB_IPPLAYER_GET_PLAYER_STREAM_STATUS operation data */
typedef struct
{
    ULONG player_handle;              /* IN: player handle */
    ULONG session_handle;             /* IN: session handle */
    APPMGR_PLAYER_STREAM_STATUS *stream_status; /* OUT: stream status, e.g. play/pause/ff/rew/stopped */
} APPMGR_CB_IPPLAYER_GET_PLAYER_STREAM_STATUS_DATA;

/* APPMGR_CB_IPPLAYER_GET_PLAYER_ERROR operation data */
typedef struct
{
    ULONG player_handle;              /* IN: player handle */
    ULONG session_handle;             /* IN: session handle */
    USHORT *player_error;             /* OUT: player error code */
} APPMGR_CB_IPPLAYER_GET_PLAYER_ERROR_DATA;

/* APPMGR_CB_IPPLAYER_GET_CATALOGUE operation data */
typedef struct
{
    USHORT    event_id;               /* IN: Event ID */
    USHORT    service_id;             /* IN: Service ID */
    USHORT    transport_stream_id;    /* IN: Transport stream ID */
    USHORT    original_network_id;    /* IN: Original network ID */
    NDS_TIME  start_date_time;        /* IN: Event starting date/time */
    UBYTE    *max_events;             /* IN/OUT: max-event-required/max-event-actualy-returned */
    BOOLEAN   direction;              /* IN: direction of the catalogue, TRUE=down, FALSE=upward */
    APPMGR_IP_CATALOG_SORT_TYPE sort_type; /* IN: sort-type, SORT_A_Z/SORT_BOUQUET_ORDER */
    BOOLEAN   ippv_flag;              /* IN: ippv filter is required or not */
    UBYTE     filter_genre;           /* IN: filter genre */
    BOOLEAN   filter_by_sub_genre;    /* IN: sub-genre filter is required or not */
    USHORT    bouquet_id;             /* IN: bouquet-id */
    UBYTE    *title_match_string;     /* IN: title-match-string */
    UBYTE     title_match_len;        /* IN: title-match-string length */
    APPMGR_VOD_PROGRAM *vod_program;  /* OUT: vod-program array to get output vod event list */
} APPMGR_CB_IPPLAYER_GET_CATALOGUE_DATA;

/* APPMGR_CB_IPPLAYER_GET_SYNOPSIS operation data */
typedef struct
{
    USHORT    event_id;               /* IN: Event ID */
    USHORT    service_id;             /* IN: Service ID */
    USHORT    transport_stream_id;    /* IN: Transport stream ID */
    USHORT    original_network_id;    /* IN: Original network ID */
    UBYTE    *synopsis;               /* OUT: synopsis */
    USHORT   *synopsis_len;           /* IN/OUT: output array size/actual synopsis size that is copied in the array */
} APPMGR_CB_IPPLAYER_GET_SYNOPSIS_DATA;

/* PPMGR_CB_IPPLAYER_GET_FECM operation data */
typedef struct
{
    USHORT    event_id;               /* IN: Event ID */
    USHORT    service_id;             /* IN: Service ID */
    USHORT    transport_stream_id;    /* IN: Transport stream ID */
    USHORT    original_network_id;    /* IN: Original network ID */
    UBYTE    *fecm;                   /* OUT: fecm */
    USHORT   *fecm_len;               /* IN/OUT: output array size/actual fecm size that is copied in the array */
} APPMGR_CB_IPPLAYER_GET_FECM_DATA;

/* APPMGR_CB_IPPLAYER_GET_ASSETID operation data */
typedef struct
{
    USHORT    event_id;               /* IN: Event ID */
    USHORT    service_id;             /* IN: Service ID */
    USHORT    transport_stream_id;    /* IN: Transport stream ID */
    USHORT    original_network_id;    /* IN: Original network ID */
    UBYTE    *assetID;                /* OUT: assetID */
    USHORT   *assetID_len;            /* IN/OUT: output array size/actual assetID size that is copied in the array */
} APPMGR_CB_IPPLAYER_GET_ASSETID_DATA;

/* APPMGR_CB_IPPLAYER_GET_SYNOPSIS operation data */
typedef struct
{
    USHORT    event_id;               /* IN: Event ID */
    USHORT    service_id;             /* IN: Service ID */
    USHORT    transport_stream_id;    /* IN: Transport stream ID */
    USHORT    original_network_id;    /* IN: Original network ID */
    APPMGR_VOD_PROGRAM *vod_program;  /* OUT: vod-program to get output vod event data */
} APPMGR_CB_IPPLAYER_GET_EXTENDED_EVENT_INFO_DATA;

/* APPMGR_CB_PLAYER_UPDATE_PLAYBACK_INFO operation data */
typedef struct
{
    SERVICE_REF svc_ref;              /* IN: Service Referecne given by CORE for this playabck. */
    ULONG xconnection;                  /* IN: X-Connection created for HTTP playback. */
    BOOLEAN is_playback_starting;     /* IN: To denote whether Playback is about to start / stop. */
} APPMGR_CB_PLAYER_UPDATE_PLAYBACK_INFO_DATA;

typedef enum appmgr_program_event_group_type
{
 SERIES_
}APPMGR_PROGRAM_GROUP_TYPE;

/* Direction to search groups or episodes */
 typedef enum appmgr_search_direction
   {
     APPMGR_FORWARD,
     APPMGR_BACKWARD
   }APPMGR_SEARCH_DIRECTION;

typedef enum _APPMGR_IP_CONTENT_FILTER
{
  BROADCAST_AND_ON_DEMAND_,
  BROADCAST_ONLY_,
  ON_DEMAND_ONLY_
}APPMGR_CONTENT_DELIVERY_FILTER;


typedef struct appmgr_program_group_request
{

  UBYTE *sort_string;
  UBYTE sort_string_length;
  UBYTE filter_genre;
  APPMGR_CONTENT_DELIVERY_FILTER content_filter;
  USHORT group_id;
  APPMGR_PROGRAM_GROUP_TYPE group_type;
  USHORT bouquet_id;

  APPMGR_SEARCH_DIRECTION direction;
  BOOLEAN include_current;
  BOOLEAN filter_by_sub_genre;
}APPMGR_PROGRAM_GROUP_REQUEST;

typedef struct appmgr_program_group_response
{
  UBYTE group_name[APPMGR_VOD_MAX_EVENT_NAME_LEN];
  UBYTE group_name_length;
  USHORT group_id;
}APPMGR_PROGRAM_GROUP_RESPONSE;

/*CR169*/
typedef struct _APPMGR_CB_IPPLAYER_GET_PROGRAM_GROUP_LIST_DATA
{
   APPMGR_PROGRAM_GROUP_REQUEST    program_group_request;
   APPMGR_PROGRAM_GROUP_RESPONSE *program_group_response;
   UBYTE max_entries;
}APPMGR_CB_IPPLAYER_GET_PROGRAM_GROUP_LIST_DATA;



typedef struct appmgr_program_group_event_list_request
{
   UBYTE                      event_title[APPMGR_VOD_MAX_EVENT_NAME_LEN];
   USHORT                     group_id;
   APPMGR_PROGRAM_GROUP_TYPE       group_type;
   USHORT                     episode_number;
   APPMGR_SEARCH_DIRECTION    direction;
   BOOLEAN                    include_current;
   USHORT                     event_id;
   USHORT                     service_id;
   USHORT                     transport_stream_id;
   USHORT                     original_network_id;
   NDS_TIME                   start_date_time;
   APPMGR_CONTENT_DELIVERY_FILTER   content_filter;

}APPMGR_PROGRAM_GROUP_EVENT_LIST_REQUEST;

typedef struct appmgr_program_group_event_list_response
{

  UBYTE event_title[APPMGR_VOD_MAX_EVENT_NAME_LEN];
  UBYTE title_len;
  UBYTE event_genre;
  UBYTE event_content;
  UBYTE event_rating; /*parental rating*/
  USHORT episode_number;
  ULONG duration;

  USHORT event_id;
  USHORT service_id;
  USHORT transport_stream_id;
  USHORT original_network_id;
  NDS_TIME start_date_time;

}APPMGR_PROGRAM_GROUP_EVENT_LIST_RESPONSE;

typedef struct appmgr_program_event_list
{
   APPMGR_PROGRAM_GROUP_EVENT_LIST_REQUEST  request;
   APPMGR_PROGRAM_GROUP_EVENT_LIST_RESPONSE *response;
   UBYTE max_entries;
}APPMGR_CB_IPPLAYER_GET_PROGRAM_EVENT_LIST_DATA;


typedef struct appmgr_request_recreate_osd
{

  USHORT  u16DisplayResolution;
  TAG     rNewAreaTag;
  TAG     rNewOffScreenAreaTag;
}APPMGR_CB_REQUEST_RECREATE_OSD_DATA;

#if (defined FEATURE_MULTIPLE_SURFACE_PLANES || defined FEATURE_MULTIPLE_SURFACE_CANVAS)
typedef struct appmgr_request_create_osd_data
{
	TAG fgAreaTag;
	TAG bgAreaTag;
}APPMGR_CB_REQUEST_CREATE_OSD_DATA;
#endif
typedef struct appmgr_get_video_resolution
{
  USHORT  u16Width;
  USHORT  u16Height;
}APPMGR_CB_GET_VIDEO_RESOLUTION_DATA;

/* END: ipplayer API argument structures */
/* APPMGR_CB_AMS_LOGITVEVENT operation data */
typedef struct {
    ULONG appId;                    /* IN: Application ID */
    ULONG providerId;               /* IN: Provider ID */
    USHORT eventType;               /* IN: Event type - see APPMGR_EVENT_* defs above */
    UBYTE *data;                    /* IN: Pointer to data */
    USHORT dataLength;              /* IN: Length of data provided */
} APPMGR_CB_LOGITVEVENT_DATA;

typedef struct _appmgr_get_pts_pcr_data
{
    UBYTE pts[5];
    UBYTE pcr[5];
    int   componentType;
    TAG   xconn;
}APPMGR_GET_PTS_PCR_DATA;

typedef struct _appmgr_get_content_identifier_data
{
    UBYTE content_identifier[5];
    SERVICE_REF service_reference;
    USHORT event_id;
}APPMGR_GET_CONTENT_IDENTIFIER_DATA;

typedef struct _APP_MGR_DVB_EVENT_REF
{
	USHORT event_id;
	USHORT service_id;
	USHORT transport_stream_id;
	USHORT original_network_id;

}APP_MGR_DVB_EVENT_REF;

typedef struct appmgr_player_generic_event_ref
{
    UBYTE tag; /* Event reference type */
    union
    {
        APP_MGR_DVB_EVENT_REF    dvb_ref;
    }event_ref;
} APPMGR_PLAYER_GENERIC_EVENT_REF;

typedef struct player_parameter_event_ref
{
    APPMGR_PLAYER_GENERIC_EVENT_REF event_ref;
}APPMGR_PLAYER_PARAMETER_EVENT_REF;

typedef struct player_parameter_funing_info
{
    ULONG tuning_freq;
    ULONG symbol_rate;
    UBYTE modulation;
}APPMGR_PLAYER_PARAMETER_TUNING_INFO;

/* delivery descriptors */
typedef struct appmgr_satellite_delivery
{
    ULONG frequency;
    ULONG symbol_rate;
    USHORT orbital_position;
    UBYTE modulation;
    UBYTE FEC_inner;
    UBYTE west_east_flag;
    UBYTE polarisation;
} APPMGR_SATELLITE_DELIVERY;

typedef struct appmgr_cable_delivery
{
    ULONG frequency;
    ULONG symbol_rate;
    UBYTE modulation;
    UBYTE FEC_inner;
    UBYTE FEC_outer;
} APPMGR_CABLE_DELIVERY;

typedef struct appmgr_terrestrial_delivery
{
    ULONG frequency;
    UBYTE bandwidth;
    UBYTE hierarchy_info;
    UBYTE code_rate_lo;
    UBYTE code_rate_hi;
    UBYTE constellation;
    UBYTE guard_interval;
    UBYTE transmission_mode;
    UBYTE other_frequency_flag;
} APPMGR_TERRESTRIAL_DELIVERY;

typedef struct appmgr_analogue_cable_delivery
{
    USHORT channel_number;
    USHORT service_id;
} APPMGR_ANALOGUE_CABLE_DELIVERY;

/* Below code added in order to support core session create info  structure change. now it is SESSION_CREATE_INFO_EX  [GETIPZapper]*/
/*SESSION_CREATE_INFO can be removed once SESSION_CREATE_INFO_EX tested for all VOD2 projects. */
typedef enum appmgr_delivery_tag
{
	APPMGR_SATELLITE_DELIVERY_TAG       = 0,
	APPMGR_CABLE_DELIVERY_TAG           = 1,
	APPMGR_TERRESTRIAL_DELIVERY_TAG     = 2,
	APPMGR_SC_SATELLITE_DELIVERY_TAG    = 3,
	APPMGR_SC_CABLE_DELIVERY_TAG        = 4,
	APPMGR_IP_DELIVERY_TAG              = 5,
	APPMGR_IP_MS_DELIVERY_TAG           = 6
}APPMGR_DELIVERY_TAG;

#define APPMGR_IPV6_ADDRESS_LENGTH (16)
#define APPMGR_MAX_IP_DELIVERY_NAME_LENGTH (48)

typedef struct appmgr_cIpAddress
{
    UBYTE   type;
    union
    {
        ULONG   IPv4_Address;
        UBYTE   IPv6_Address [APPMGR_IPV6_ADDRESS_LENGTH];
    }address;
}APPMGR_IPADDRESS;

typedef struct appmgr_ip_delivery
{
    USHORT port_no; /* Use 0 as the port, if not known */
    UBYTE  stream_type; /* to identify is it AV stream or SI or OCT. */
    UBYTE  desc_type; /* 1 - Name; 0 - IP Address */
    union
    {
        UBYTE 				host_name[APPMGR_MAX_IP_DELIVERY_NAME_LENGTH];
        APPMGR_IPADDRESS 	ip_address;
    }ip_desc_type;
}APPMGR_IP_DELIVERY;

typedef struct
{
    UBYTE tag;
    union
    {
        APPMGR_SATELLITE_DELIVERY satellite;
        APPMGR_CABLE_DELIVERY cable;
        APPMGR_TERRESTRIAL_DELIVERY terrestrial;
        APPMGR_ANALOGUE_CABLE_DELIVERY analogue_cable;
		APPMGR_IP_DELIVERY      ip;            /*IP Delivery decriptor*/
    } network;
} APPMGR_PLAYER_PARAMETER_DELIVERY_INFO;


typedef struct
{
    UBYTE *vod_server_url;
    UBYTE vod_server_url_length;
}APPMGR_PLAYER_PARAMETER_VOD_SERVER_URL;

typedef struct
{
    UBYTE *vod_server_url;
    USHORT vod_server_url_length;
}APPMGR_PLAYER_PARAMETER_VOD_SERVER_URL_EX;

/*This structure informs about Timeout for HTTP session, which can be configured
  by Application. */
typedef struct appmgr_player_parameter_http_timeout
{
    ULONG timeout;
}APPMGR_PLAYER_PARAMETER_HTTP_TIMEOUT;

/* The structure used to set the HTTP playback start position(as byte offset) by the application*/
typedef struct appmgr_player_parameter_start_byte_position
{
    UBYTE  *position;
    UBYTE   length;
}APPMGR_PLAYER_PARAMETER_START_BYTE_POSITION;

typedef struct appmgr_player_parameter_content_url
{
    UBYTE *url;         /* URL of the content */
    UBYTE url_length;   /* string length of the above parameter */
}APPMGR_PLAYER_PARAMETER_CONTENT_URL;

/*This structure informs about the playback bitrate of the content.*/
typedef struct appmgr_player_parameter_avg_stream_bitrate_Bps
{
    ULONG bitrate_Bps;  /* Bytes per second */
}APPMGR_PLAYER_PARAMETER_AVG_STREAM_BITRATE_BPS;

/*This structure informs about the duration of the content to be played back.*/
typedef struct appmgr_player_parameter_content_duration
{
    ULONG duration;    /* Content duration in seconds */
}APPMGR_PLAYER_PARAMETER_CONTENT_DURATION;

/*This structure informs about the size of the content to be played back.*/
typedef struct appmgr_player_parameter_content_size
{
    UBYTE *size;
    UBYTE size_length;
}APPMGR_PLAYER_PARAMETER_CONTENT_SIZE;

/*This structure informs about the format in which the content in encoded.*/
typedef struct appmgr_player_parameter_content_format
{
    APPMGR_PLAYER_CONTENT_FORMAT format;
}APPMGR_PLAYER_PARAMETER_CONTENT_FORMAT;

typedef struct
{
    ULONG window_start_time;        /* ! \brief start time of the current TSTV window in EPOCH time */
    ULONG window_end_time;          /* ! \brief end time of the current TSTV window in EPOCH time */
}APPMGR_PLAYER_PARAMETER_TSTV_WINDOW;

typedef enum
{
    /* 00 */    APPMGR_PLAYER_PARAM_TYPE_PLAYER_TYPE  = 0,
    /* Deprecated - Use PLAYER_PARAM_TYPE_VOD_SERVER_URL_EX
       instead of PLAYER_PARAM_TYPE_VOD_SERVER_URL */
    /* 01 */    APPMGR_PLAYER_PARAM_TYPE_VOD_SERVER_URL,   /*Vod Server URL */
    /* Deprecated - Use PLAYER_PARAM_TYPE_DELIVERY_INFO
       instead of PLAYER_PARAM_TYPE_TUNING_INFO */
    /* 02 */    APPMGR_PLAYER_PARAM_TYPE_TUNING_INFO,
    /* 03 */    APPMGR_PLAYER_PARAM_TYPE_VOD_EVENT_REF,
    /* 04 */    APPMGR_PLAYER_PARAM_TYPE_DELIVERY_INFO,         /* Get */
    /* 05 */    APPMGR_PLAYER_PARAM_TYPE_ASSET_FECM,            /* Set */
    /* 06 */    APPMGR_PLAYER_PARAM_TYPE_ASSET_PHYSICAL_CONTENT_ID,
    /* 07 */    APPMGR_PLAYER_PARAM_TYPE_ASSET_PROGRAMME_ID,     /* Set */
    /* 08 */    APPMGR_PLAYER_PARAM_TYPE_VENDOR_SPECIFIC,        /* Set */
    /* 09 */    APPMGR_PLAYER_PARAM_TYPE_ENABLE_STREAM_ROUTING,  /* Set */
    /* 10 */    APPMGR_PLAYER_PARAM_TYPE_VOD_SERVICE_GROUP_ID,   /* set */
    /* 11 */    APPMGR_PLAYER_PARAM_TYPE_ASSET_FLAGS,
    /* 12 */    APPMGR_PLAYER_PARAM_TYPE_AVG_STREAM_BITRATE_BPS, /* Set */
    /* 13 */    APPMGR_PLAYER_PARAM_TYPE_CONTENT_URL,            /* Set */
    /* 14 */    APPMGR_PLAYER_PARAM_TYPE_CONTENT_DURATION,       /* Set */
    /* 15 */    APPMGR_PLAYER_PARAM_TYPE_CONTENT_SIZE,           /* Set */
    /* 16 */    APPMGR_PLAYER_PARAM_TYPE_CONTENT_FORMAT,         /* Set */
    /* 17 */    APPMGR_PLAYER_PARAM_TYPE_VOD_SERVER_URL_EX,      /* Set */
    /* 18 */    APPMGR_PLAYER_PARAM_TYPE_TSTV_WINDOW,            /* Get */
    /* 19 */    APPMGR_PLAYER_PARAM_TYPE_HTTP_TIMEOUT,           /* set */
    /* 20 */    APPMGR_PLAYER_PARAM_TYPE_HTTP_START_BYTE_POSITION /*set */
}APPMGR_PLAYER_PARAMETER_TYPE;


/* Generic session creation info structure */
typedef enum APPMGR_VOD_VENDOR_TYPE_
{
    APPMGR_CABLE_VOD_VENDOR_TYPE_TANDBERG_CISCO = 0,  /* Used for GET Cable VOD */
    APPMGR_CABLE_VOD_VENDOR_TYPE_CISCO_TRAXIS, 	    		/* Used for Aster */
    APPMGR_IP_VOD_VENDOR_TYPE_BITBAND, 			/* Used for DBS */
    APPMGR_VOD_VENDOR_TYPE_XTEND,   			/* Will be used for xTend */
    APPMGR_IP_VOD_VENDOR_TYPE_TANDBERG_CISCO,
    APPMGR_CABLE_VOD_VENDOR_TYPE_HARMONIC_EVENTIS, /*used for KBW VOD*/
    APPMGR_CABLE_VOD_VENDOR_TYPE_HUAWEI,         /*Used for Wenzhou*/
    APPMGR_VOD_VENDOR_TYPE_SEACHANGE,           /*Used for SCTV */
    APPMGR_IP_VOD_VENDOR_TYPE_HUAWEI,     /*Used for IPVod forv Wenzhou*/
    APPMGR_VOD_VENDOR_TYPE_INVALID = 0xFFFF
}APPMGR_VOD_VENDOR_TYPE;

/*! \brief   FECM required for session creation */
typedef struct appmgr_player_parameter_asset_fecm
{
    UBYTE    *fecm;
    USHORT    fecm_len;
}APPMGR_PLAYER_PARAMETER_ASSET_FECM;

typedef struct appmgr__player_parameter_phys_content_id
{
    UBYTE    *physical_content_id;
    USHORT    physical_content_id_len;
}APPMGR_PLAYER_PARAMETER_ASSET_PHYS_CONTENT_ID;

typedef struct APPMGR_TANDBERG_CISCO_SPECIFIC_SESSION_PARAMS_
{
    UBYTE       *service_name;
    USHORT      service_name_length;
    UBYTE       *offering_id;
    USHORT      offering_id_len;
}APPMGR_TANDBERG_CISCO_SPECIFIC_SESSION_PARAMS;

typedef struct APPMGR_CISCO_SPECIFIC_SESSION_PARAMS_
{
    UBYTE   *offering_id;
    USHORT   offering_id_len;
    UBYTE   *srm_url;         /* SRM URL as obtained from OIG */
    USHORT   srm_url_length;
}APPMGR_CISCO_SPECIFIC_SESSION_PARAMS;

/*! \brief  Parameters of specific eventis related sessions   */
typedef struct _APPMGR_HARMONIC_EVENTIS_SESSION_PARAMS
{
    UBYTE *purchase_token; /* nothing but the asset id provided as string */
    ULONG smart_card_id;
    ULONG stb_serial_no;
}APPMGR_HARMONIC_EVENTIS_SESSION_PARAMS;

typedef struct _APPMGR_HUAWEI_SPECIFIC_SESSION_PARAMS
{
    UBYTE *service_heartbeat_url;       /* Null terminated - Service Heartbeat URL */
    UBYTE *vod_qam_ip_addr;             /* Null terminated - QAM IP Address */
    UBYTE *vod_qam_ip_port_range;       /* Null terminated - QAM IP - Port Range */
    USHORT service_heartbeat_interval;   /* Interval between the Service Heartbeat - while VOD Play is in progress */
    UBYTE *http_cookie;                 /* Null terminated HTTP Cookie field */
}APPMGR_HUAWEI_SPECIFIC_SESSION_PARAMS;

typedef struct _APPMGR_IP_HUAWEI_SPECIFIC_SESSION_PARAMS
{
    UBYTE *service_heartbeat_url;       /* Null terminated - Service Heartbeat URL */
    USHORT service_heartbeat_interval;   /* Interval between the Service Heartbeat - while VOD Play is in progress */
    UBYTE *http_cookie;                 /* Null terminated HTTP Cookie field */
}APPMGR_IP_HUAWEI_SPECIFIC_SESSION_PARAMS;

typedef struct _APPMGR_SEACHANGE_SPECIFIC_SESSION_PARAMS
{
    ULONG unique_token_id; /* Unique token ID passed from EPG for session creation */
    UBYTE *gateway_mac_address; /* Gateway MAC address passed from EPG */
}APPMGR_SEACHANGE_SPECIFIC_SESSION_PARAMS;

typedef APPMGR_TANDBERG_CISCO_SPECIFIC_SESSION_PARAMS APPMGR_CABLE_TANDBERG_CISCO_SPECIFIC_SESSION_PARAMS;
typedef APPMGR_CISCO_SPECIFIC_SESSION_PARAMS APPMGR_CABLE_TRAXIS_CISCO_SPECIFIC_SESSION_PARAMS;
typedef APPMGR_TANDBERG_CISCO_SPECIFIC_SESSION_PARAMS APPMGR_IP_TANDBERG_CISCO_SPECIFIC_SESSION_PARAMS;
typedef APPMGR_HUAWEI_SPECIFIC_SESSION_PARAMS         APPMGR_CABLE_HUAWEI_SPECIFIC_SESSION_PARAMS;


typedef struct appmgr_player_parameter_vendor_specific
{
    APPMGR_VOD_VENDOR_TYPE vendor_type;

    /*! \brief    VOD Vendor Specific Params */
    union
    {
        APPMGR_CABLE_TANDBERG_CISCO_SPECIFIC_SESSION_PARAMS cab_tdg_cis;
        APPMGR_CABLE_TRAXIS_CISCO_SPECIFIC_SESSION_PARAMS cab_trx_cis;
        APPMGR_IP_TANDBERG_CISCO_SPECIFIC_SESSION_PARAMS  ip_tdg_cis;
        APPMGR_HARMONIC_EVENTIS_SESSION_PARAMS  cab_eventis;
        APPMGR_CABLE_HUAWEI_SPECIFIC_SESSION_PARAMS cab_huwei;
        APPMGR_SEACHANGE_SPECIFIC_SESSION_PARAMS seachange;
        APPMGR_IP_HUAWEI_SPECIFIC_SESSION_PARAMS ip_huawei;
    }vod_vsp;
}APPMGR_PLAYER_PARAMETER_VOD_VENDOR_SPECIFIC;

/*structure to get the session handle with player handle*/
typedef struct _APPMGR_GET_SESSION_HANDLE
{
    ULONG	player_handle;      /* IN: player handle */
    ULONG   *session_handle;    /* OUT: session handle */
}APPMGR_GET_SESSION_HANDLE;

/* Union used to set the session parameters*/
typedef union {
    APPMGR_PLAYER_TYPE player_type;
    APPMGR_PLAYER_PARAMETER_VOD_SERVER_URL param_VOD_server_url;
    APPMGR_PLAYER_PARAMETER_EVENT_REF param_event_ref;
    APPMGR_PLAYER_PARAMETER_TUNING_INFO param_tuning_info;
    APPMGR_PLAYER_PARAMETER_DELIVERY_INFO param_delivery_info;
    APPMGR_PLAYER_PARAMETER_ASSET_FECM fecm;
    APPMGR_PLAYER_PARAMETER_ASSET_PHYS_CONTENT_ID phys_cont_id;
    APPMGR_PLAYER_PARAMETER_VOD_VENDOR_SPECIFIC vod_vendor_params;
    ULONG asset_programme_id;
    BOOLEAN enable_stream_routing;
    ULONG vod_service_group_id;
    ULONG asset_flags;
    APPMGR_PLAYER_PARAMETER_AVG_STREAM_BITRATE_BPS content_bitrate;
    APPMGR_PLAYER_PARAMETER_CONTENT_URL content_url;
    APPMGR_PLAYER_PARAMETER_CONTENT_DURATION content_duration;
    APPMGR_PLAYER_PARAMETER_CONTENT_SIZE content_size;
    APPMGR_PLAYER_PARAMETER_CONTENT_FORMAT content_format;
    APPMGR_PLAYER_PARAMETER_VOD_SERVER_URL_EX  param_VOD_server_url_ex;
    APPMGR_PLAYER_PARAMETER_TSTV_WINDOW  param_tstv_window;
    APPMGR_PLAYER_PARAMETER_HTTP_TIMEOUT http_timeout;
    APPMGR_PLAYER_PARAMETER_START_BYTE_POSITION start_position;
}APPMGR_PLAYER_PARAMETER;

typedef struct{
    ULONG player_handle;
    ULONG session_handle;
    APPMGR_PLAYER_PARAMETER player_param_type;
}APPMGR_CB_GET_SESSION_PARAMETER_INFO;

typedef struct _APPMGR_CB_GET_SESSION_PARAMETER_INFO{
    ULONG player_handle;
    ULONG session_handle;
    APPMGR_PLAYER_PARAMETER_TYPE param_type;
    APPMGR_PLAYER_PARAMETER player_param;
}APPMGR_CB_SET_SESSION_PARAMETER_INFO;

typedef struct _APPMGR_CB_NWF_PLB_DELIVERY_PARAMETERS{
    IP_DELIVERY_DESC_EX delivery_desc_ex;
    SERVICE_REF service_ref;
}APPMGR_CB_NWF_PLB_DELIVERY_PARAMETERS;

typedef GROUP_ID_REF APPMGR_GROUP_ID_REF;

typedef struct{
    USHORT     groupid_acq_source;
    BOOLEAN force_acq;
    ULONG*  barker_ts_id;
  }APPMGR_CB_GET_VOD_GROUP_ID_INFO;

typedef struct _APPMGR_CB_GET_VOD_GROUP_ID_INFO_EX
{
    APPMGR_CB_GET_VOD_GROUP_ID_INFO info;/*_in_*/
    APPMGR_GROUP_ID_REF group_id_ref; /* _out_ */
}APPMGR_CB_GET_VOD_GROUP_ID_INFO_EX;

typedef struct _APPMGR_SGD_FROM_VOD_BARKER_TSID
{
    GROUP_ID_REF group_id_ref; /* _in_ */
    ULONG*  groupid; /*out*/
}APPMGR_SGD_FROM_VOD_BARKER_TSID;

/* Event Reference that maps to tv_core.h */
typedef struct APPMGR_MW_EVENT_REF_ {
    USHORT service_id;
    USHORT transport_stream_id;
    USHORT original_network_id;
    USHORT event_id;
} APPMGR_MW_EVENT_REF;

/******************************************************************************
 ************ END: Data structure needed for IP_Player (VOD) ******************
 ******************************************************************************/

/* APPMGR_CB_UPDATE_BMAIL_STATUS operation data */
typedef struct
{
    UBYTE num_unread; /*IN : Total numbers of unread Bmails */
    UBYTE total_num; /*IN : Total numbers of Bmails */
} APPMGR_CB_UPDATE_BMAIL_STATUS_DATA;

/******************************************************************************
 ************ END: Data structure needed for BMAIL Update to EPG **************
 ******************************************************************************/
/******************************************************************************
 ************ Data structure needed for  (VOD2 session create info) ******************
 ******************************************************************************/
typedef enum APPMGR_IP_VOD_STREAMING_PROTOCOL_
{
    APPMGR_IP_VOD_STREAMING_PROTOCOL_UDP = 0,
    APPMGR_IP_VOD_STREAMING_PROTOCOL_RTP,
    APPMGR_IP_VOD_STREAMING_PROTOCOL_ANY
}APPMGR_IP_VOD_STREAMING_PROTOCOL;

typedef struct APPMGR_IP_VOD_SESSION_CREATE_INFO_
{
    /* BOOLEAN stream_tune_required; this is part of flags in the  session_create_info */
    BOOLEAN stream_tune_required;
    APPMGR_IP_VOD_STREAMING_PROTOCOL strm_protocol;
}APPMGR_IP_VOD_SESSION_CREATE_INFO;

typedef struct APPMGR_CABLE_VOD_SESSION_CREATE_INFO_
{
    ULONG group_id;

}APPMGR_CABLE_VOD_SESSION_CREATE_INFO;


/* Generic session creation info structure */
typedef struct _appmgr_session_start_player_session
{
    ULONG player_handle;
    ULONG session_handle;
}APPMRE_SESSION_START_PLAYER_SESSION;

/******************************************************************************
 ************ END: Data structure needed for (VOD2 session create info) ******************
 ******************************************************************************/
/* APPMGR_CB_SET_SNMP_INFO operation data */
typedef struct _APPMGR_CB_SET_SNMP_INFO
{
    UBYTE   diag_info_type; /* IN - SNMP diagnostics info type */
    TAG     info;           /* IN -SNMP diagnostics info */
} APPMGR_CB_SET_SNMP_INFO;

/* Player related session error info.*/
typedef struct _APPMGR_CB_IPPLAYER_ERROR_INFO
{
    USHORT error_code;/* IN - error code */
    USHORT group_code;/* OUT - error group code as classified in apierror.h*/
}APPMGR_CB_IPPLAYER_ERROR_INFO;

/******************************************************************************
 ************ END: Data structure needed for SNMP client Update to CORE **************
 ******************************************************************************/

typedef enum _appmgr_video_plane_control_type
{
	APPMGR_VIDEO_PLANE_CONTROL_TYPE_ENABLE_PLANE,
	APPMGR_VIDEO_PLANE_CONTROL_TYPE_SET_INPUT_WINDOW,
	APPMGR_VIDEO_PLANE_CONTROL_TYPE_SET_OUTPUT_WINDOW,
	APPMGR_VIDEO_PLANE_CONTROL_TYPE_MOVE_OUTPUT_WINDOW,
	APPMGR_VIDEO_PLANE_CONTROL_TYPE_ENABLE_INPUT_OUTPUT_WINDOW,
	APPMGR_VIDEO_PLANE_CONTROL_TYPE_GET_ENABLE_STATUS,
	APPMGR_VIDEO_PLANE_CONTROL_TYPE_GET_VIDEO_WINDOW_ENABLE_STATUS

}APPMGR_VIDEO_PLANE_CONTROL_TYPE;

typedef struct _appmgr_video_window
{
	USHORT x;
	USHORT y;
	USHORT width;
	USHORT height;
}APPMGR_VIDEO_WINDOW;



typedef struct _appmgr_video_plane_control_data
{
	APPMGR_VIDEO_PLANE_CONTROL_TYPE control_type;

	union
	{
		BOOLEAN enable_plane_info; /* Enable Plane status*/
		APPMGR_VIDEO_WINDOW input_window_info; /* Set Input Window */
		APPMGR_VIDEO_WINDOW output_window_info; /* Set Output Window */
		struct
		{
			APPMGR_VIDEO_WINDOW out_win;
			USHORT steps;
		}move_output_window_info; /* Move Output Window */
		struct
		{
			BOOLEAN input_win_enable;
			BOOLEAN output_win_enable;
		}enable_IO_window_info; /* Enable Input Output Window */

	}control_param;

}APPMGR_VIDEO_PLANE_CONTROL_DATA;

typedef struct _APPMGR_REGISTERED_ENGINE
{
    APPMGR_CONTENT_TYPE             contentType;
    APPMGR_ENGINE_TYPE             engineType;
}APPMGR_REGISTERED_ENGINE;

typedef struct _appmgr_reset_mute_status
{
	BOOLEAN bMute_value;
	BOOLEAN reset_on_exit_value;
}APPMGR_RESET_MUTE_STATUS;

typedef struct _APPMGR_CB_IMAGE_CONTENT_REQUEST_DATA
{
    ULONG request_handle;
    ULONG data_handle;
}APPMGR_CB_IMAGE_CONTENT_REQUEST_DATA;

#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
/*! \brief  Mount carousel, specific type */
typedef enum
{
    MOUNT_CAROUSEL_TYPE_NONE=0x00,
    MOUNT_CAROUSEL_TYPE_DATA_CAROUSEL,
    MOUNT_CAROUSEL_TYPE_REMOUNT_DATA_CAROUSEL
}MOUNT_CAROUSEL_TYPE;
#endif /*FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION*/



#ifdef FEATURE_MULTI_PROC_SYSTEM
typedef struct __CRASH_INFO
{
    LONG crashed_componentID; 	/*ID of the component which is crashed*/
    LONG crashed_instanceID; 	/*instance of the component which is crashed*/

    LONG isExternal; 			/*tells if the component who is interested in the notification has an external client*/
    LONG interested_instanceID;	/*instance ID of the  component who is interested in the notification*/

}CRASH_INFO;

typedef void (*CrashHandler)(CRASH_INFO *CrashInfo);

typedef struct __CRASH_ACTION
{
    LONG interested_componentID; /*ID of the component who is interested in the notification*/
    LONG interested_instanceID; 	/*instance ID of the component who is interested in the notification*/

    LONG crash_componentID; 		/*componentID whose crash should be notified*/
    CrashHandler handler; 		/*handler to be invoked*/

}CRASH_ACTION;

typedef struct __COMP_HANDLER_NODE
{
	CRASH_ACTION crashAction;
	struct __COMP_HANDLER_NODE* next;
}COMP_HANDLER_NODE;

typedef enum
{
	WEBKIT_COMP_ID 	= 1,
	APPMGR_COMP_ID 	= 2,
	APPENG_COMP_ID 	= 3,
	GRAPHICS_COMP_ID = 4

}COMPONENT_ID;
#endif /*FEATURE_MULTI_PROC_SYSTEM*/


typedef STATUS(*APPMGR_VERSION_CALLBACK)(UBYTE **version);
typedef STATUS(*APPMGR_STATE_CALLBACK)(APPMGR_ApplicationHandle appHandle, APPMGR_APPLICATION_STATE *state);
typedef STATUS(*APPMGR_START_CALLBACK)(APPMGR_ApplicationHandle appHandle, APPMGR_START_DATA *start);
/*Along with STOP request appmgr passes the launchPrevApp value to registered engine hide callback.
   Engine callback would pass the data back to appmgr through APPMGRHideComplete. if launchPrevApp is TRUE,
   then appmgr triggers launching another application. */
typedef STATUS(*APPMGR_HIDE_CALLBACK)(APPMGR_ApplicationHandle appHandle, APPMGR_APP_DESTROY_PARAMS *appDestroyParams);
typedef STATUS(*APPMGR_HANDLE_ERROR_CODE_CALLBACK)(APPMGR_ApplicationHandle appHandle, APPMGR_APP_ERROR_CODE_PARAMS *errorCodeParams);
typedef STATUS(*APPMGR_MESSAGE_RECEIVED_CALLBACK) (APPMGR_ApplicationHandle appHandle, APPMGR_APP_MSG_RECEIVED_PARAMS *msgReceivedParams);
typedef STATUS(*APPMGR_SHOWVIEW_CALLBACK)( APPMGR_ApplicationHandle appHandle, APPMGR_APP_SHOWVIEW_PARAMS *showViewParams );
typedef STATUS(*APPMGR_HIDEVIEW_CALLBACK)( APPMGR_ApplicationHandle appHandle, APPMGR_APP_HIDEVIEW_PARAMS *hideViewParams );

/* Below callbacks are referring to system state & not specifically for any application, hence appHandle is not passed */
typedef STATUS(*APPMGR_REDRAW_CALLBACK)(APPMGR_APP_REDRAW_PARAMS *reDrawParams);
typedef STATUS(*APPMGR_HANDLE_TRIGGER_CALLBACK)(APPMGR_APP_TRIGGER_PARAMS *triggerParams);
typedef STATUS(*APPMGR_HANDLE_LOW_MEMORY_CALLBACK)(APPMGR_APP_LOW_MEMORY_PARAMS *lowMemoryParams);

typedef STATUS (*APPMGR_MODIFY_TEXT_BUFFER_FN)(UBYTE *pTextBufIn,
                                               UBYTE *pTextBufOut,
                                               USHORT usStringOutLen,
                                               BOOLEAN bRightToLeftText);

typedef STATUS (*APPMGR_CONVERT_TEXT_BUFFER_FN)(UBYTE *pTextBufIn,
                                                USHORT usTextInLen,
                                                UBYTE *pTextBufOut);

#if defined (FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION) && ! defined (WIN32)
typedef STATUS (*APPMGR_SELECT_SERVICE_CALLBACK)(SERVICE_REF *service, TAG xConnection,
                                                 BOOLEAN track_last_tuned_service, BOOLEAN enable_default_components);
#else
typedef STATUS (*APPMGR_SELECT_SERVICE_CALLBACK)(SERVICE_REF *service
														, TAG xConnection);
#endif
typedef STATUS (*APPMGR_CURRENT_SERVICE_STATUS_CALLBACK)(SERVICE_REF *service,
                                                        SERVICE_STATUS *status,
                                                        TAG xConnection);
typedef STATUS (*APPMGR_CURRENT_COMPONENT_STATUS_CALLBACK)(SERVICE_REF *service,
                                                          COMPONENT_TYPE componentType,
                                                          COMPONENT_STATUS *componentStatus,
                                                          TAG xConnection);
typedef STATUS (*APPMGR_SELECT_COMPONENT_CALLBACK)(SERVICE_REF *serviceRef,
                                                  UBYTE componentTag,
                                                  TAG xConnection);
typedef STATUS (*APPMGR_VIDEO_PARAMETERS_CALLBACK)(VIDEO_CONFIG *vc, TAG xConnection);
typedef STATUS (*APPMGR_ENABLE_COMPONENT_CALLBACK)(COMPONENT_TYPE component,
                                                  BOOLEAN enable,
                                                  TAG xConnection);

#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
typedef STATUS (*APPMGR_MOUNT_DATACOMPONENT_CALLBACK)(USHORT *tag_list,
                                                  ULONG list_size, MOUNT_CAROUSEL_TYPE mount_carousel_type);

typedef STATUS (*APPMGR_GET_LASTEPGSERVICE_CALLBACK)(SERVICE_REF* service_ref);
#endif /*FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION*/

typedef STATUS (*APPMGR_START_VIDEO_DECODING_CALLBACK)(TAG xConnection);
typedef STATUS (*APPMGR_SET_CURRENT_FREEZE_FRAME_MODE)(VIDEO_STOP_MODES mode, TAG xConnection);
typedef STATUS (*APPMGR_GET_CURRENT_FREEZE_FRAME_MODE)(VIDEO_STOP_MODES *mode, TAG xConnection);

typedef STATUS (*APPMGR_ENQUIRY_SERVICE_NAME)(SERVICE_REF *service_ref, UBYTE *name, UBYTE max_size);
typedef STATUS (*APPMGR_ENQUIRY_SERVICE_PROVIDER)(SERVICE_REF *service_ref, UBYTE *provider, UBYTE max_size);
typedef STATUS (*APPMGR_ENQUIRY_SERVICE_INFO)(SERVICE_REF *service_ref, SERV_INFO *service_info);
typedef STATUS (*APPMGR_ENQUIRY_SERVICE_TYPE)(SERVICE_REF *service_ref, UBYTE *service_type);
#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
typedef STATUS (*APPMGR_ENQUIRY_SERVICE_GET_UP_DOWN)(BOOLEAN get_next, SERVICE_REF *service_ref, BOOLEAN match_service_type);
#endif /*FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION*/
typedef STATUS (*APPMGR_ENQUIRY_SERVICE_REF_TO_PSEUDO_CH)(SERVICE_REF *service_ref, USHORT *ch_no, TABLE_TYPE table);

typedef STATUS (*APPMGR_ENQUIRY_SCH_EVENT_DESCRIPTION)(SERVICE_REF *service_reference,
                                                       USHORT event_id,
                                                       NDS_TIME *date_time,
                                                       UBYTE *event_description,
                                                       UBYTE *max_size,
                                                       BOOLEAN time_search);

typedef STATUS(*APPMGR_ENQUIRE_CURRENT_XCONNECTION)(TAG *enquireXConnection);

typedef STATUS(*APPMGR_SERVICE_STATUS_CALLBACK)(ULONG event, void *payload);

typedef STATUS(*APPMGR_IS_PURCHASE_SLOT_FREE_CALLBACK)(BOOLEAN* b_slot_available);

typedef STATUS(*APPMGR_STORE_PURCHASE_RECORD_CALLBACK)(USHORT slot_number, UBYTE *title, UBYTE *price);

typedef STATUS(*APPMGR_LIMITS_OVERRIDEN_CALLBACK)(void);

typedef STATUS(*APPMGR_PIN_VALIDATED_CALLBACK)(UBYTE *pin);

typedef STATUS (*APPMGR_ENQUIRY_GENRE_SCH_GRID_EVENT)(SERVICE_REF *service_ref,
                                                      UBYTE present_following,
                                                      UBYTE max_size,
                                                      GENRE_SCH_GRID_EVENT *grid_event);

typedef STATUS (*APPMGR_EVENT_BOOKING_CALLBACK)(SERVICE_REF *service_ref, USHORT event_id);

typedef STATUS (*APPMGR_BLOCKED_SERVICE_CALLBACK)(BOOLEAN *isCurrentServiceBlocked);

typedef STATUS (*APPMGR_SUBTITLE_FONT_CALLBACK)(FONT *subtitle_font);

typedef STATUS (*APPMGR_PARENTAL_LOCK_PIN_REQUIRED_CALLBACK)(BOOLEAN *isParentalLockPinRequired);


typedef STATUS (*APPMGR_GET_NUM_AUDIO_LANGS_CALLBACK)(SERVICE_REF *service_ref, USHORT *language_count, TAG xconnection);
typedef STATUS (*APPMGR_GET_AUDIO_LANG_CALLBACK)(SERVICE_REF *service_ref, USHORT language_number, ISO639 *language, TAG xconnection);

/* Returns a string detailing the App Manager library version */
char *AppManager_GetVersion(void);

/* These routines must be called by the host application at system startup. Only call
   those routines for libraries included for a particular customer. */
STATUS AppMgr_Microchai_Init(void);
STATUS AppMgr_Browser_Init(void);
STATUS AppMgr_Flash_Init(void);
#ifdef FEATURE_NETFRONT_BROWSER
STATUS AppMgr_NetfrontBrowser_Init(void);
#endif /* FEATURE_NETFRONT_BROWSER */
#ifdef FEATURE_WEBKIT_BROWSER
STATUS AppMgr_WebkitBrowser_Init(void);
#endif /* FEATURE_WEBKIT_BROWSER */
#ifdef FEATURE_NETFLIX_APP
STATUS AppMgr_NetflixApp_Init(void);
#endif /* FEATURE_NETFLIX_APP */
#ifdef FEATURE_MULTI_PROC_SYSTEM
STATUS AppMgr_HandleCrashEvent(LONG ComponentID, LONG instanceID);
#endif /*FEATURE_MULTI_PROC_SYSTEM*/

/* Check if both advanced browsers are enabled in defines.mk */
#if defined(FEATURE_NETFRONT_BROWSER) && defined(FEATURE_WEBKIT_BROWSER)
#error "FEATURE_NETFRONT_BROWSER and FEATURE_WEBKIT_BROWSER are mutually exclusive!!!"
#endif


/* Used to hold ApplicationFinished params */
typedef struct _APPMGR_APP_FINISH_PARAM
{
	BOOLEAN exitAllInteractive;
	BOOLEAN launchPrevApp; /* Set to TRUE to trigger launching another application after destroying current application */
	ULONG requestId;      /* unique id for the request */
	ULONG appHandle;      /* CMAF application Handle */
}APPMGR_APP_FINISH_PARAM;


/* Used to hold ApplicationLaunch params */
typedef struct _APPMGR_APP_LAUNCH_PARAM
{
	ULONG requestId;      /* unique id for the request */
	ULONG appHandle;      /* CMAF application Handle */
}APPMGR_APP_LAUNCH_PARAM;

typedef int (*APPMGR_GFX_CALLBACK_FUNC)(int client_id, void* plane_handle, int visibility);
typedef STATUS (*APPMGR_GFX_PLANE_VISIBILITY_CHANGE_CALLBACK_FUNC)(int visibility);

/* Used to hold client Graphics callback param */
typedef struct _APPMGR_APP_GFX_CALLBACK_PARAM
{
    APPMGR_GFX_PLANE_VISIBILITY_CHANGE_CALLBACK_FUNC  visibility_change_callback_fn;
} APPMGR_APP_GFX_CALLBACK_PARAM;

/* Used to hold Graphics Plane params */
typedef struct _APPMGR_GRAPHICS_PLANE_PARAM
{
    int client_id;      /* client id */
    int visibility;      /* plane visibility */
    void* plane_handle;      /* plane Handle */
    APPMGR_GFX_CALLBACK_FUNC  callback_fn; /* client browser callback function */
}APPMGR_GRAPHICS_PLANE_PARAM;

/*****************************************************************************
*
* Function Name :   APPMGR_RegisterGraphicsCallbackHandler
* Description   :   blink browser process registers for client callback function to show/hide blink osd
* Parameters    :   IN  : event - APPMGR_EV_APPLICATION_REGISTER_GRAPHICS_CALLBACK
*                   IN  : payload - pointer to payload data which contains client handle, plane handle and callfunc pointer
* Returns       :   returns OK if successfull ERROR otherwise
*
****************************************************************************/
STATUS APPMGR_RegisterGraphicsCallbackHandler (_in_ ULONG event, _in_ void* payload);

/*****************************************************************************
*
* Function Name :   APPMGR_SetPlaneVisibility
* Description   :   returns status of Visibility change request message posted to client(blink) process
* Parameters    :   None
* Returns       :   returns OK if successfull ERROR otherwise
*
****************************************************************************/
STATUS APPMGR_SetPlaneVisibility (int visibility);

/*****************************************************************************
*
* Function Name :   APPMGR_RegisterGraphicsCallback
* Description   :   Blink browser process registers client callback function to show/hide blink osd from EPG
* Parameters    :   IN  : client_id - unique id of the registering client
*                   IN  : plane_handle - unique handle of the graphics plane used by client
*                   IN  : callback_fn - pointer to callback function to be by called by EPG when it requires blink osd to be hidden/shown back
* Returns       :   returns OK if successfull ERROR otherwise
*
****************************************************************************/
STATUS APPMGR_RegisterGraphicsCallback ( int client_id, void* plane_handle, APPMGR_GFX_CALLBACK_FUNC  callback_fn );

#ifdef FEATURE_OVERLAY_APP
/*****************************************************************************
*
* Function Name :   APPMGRGetOverlayApplicationInfo
* Description   :   returns the overlay application context
* Parameters    :    out : app_info (the overlay application context)
* Returns       :   returns OK if successfull ERROR otherwise
*
****************************************************************************/
STATUS APPMGRGetOverlayApplicationInfo( APPMGR_APPLICATION_INFO *app_info);
#endif

/*****************************************************************************
*
* Function Name :   APPMGRDetermineContentType
* Description   :   Given a URL, try to determine the content type of the file
*                   Called by IPG
*
* Parameters    :   IN  : url - the URL to examine
*                   IN  : data - pointer to the files data (optional)
*                   OUT : contentType - the content type of the URL or APPMGR_CONTENT_TYPE_UNKNOWN
* Returns       :   OK if content type recognised or ERROR
*
*****************************************************************************/
STATUS APPMGRDetermineContentType (UBYTE *url, UBYTE *data, APPMGR_CONTENT_TYPE *contentType);



/*****************************************************************************
*
* Function Name :   APPMGRDetermineInteractiveAppURL
* Description   :   Given a URL, try to determine the interactive URL type
*
*
* Parameters    :   IN  : url - the URL to examine
*                   IN  : urlLen - length of URL
*                   OUT : *isIAppURL- TRUE, if the URL is for iApp, else returns FALSE
* Returns       :   OK
*
*****************************************************************************/
STATUS APPMGRDetermineInteractiveAppURL (UBYTE *url, USHORT urlLen, BOOLEAN *isIAppURL);


/*****************************************************************************
*
* Function Name :   APPMGRInit
* Description   :   Call at IPG initialisation (system startup).
*                   Called by IPG
*
* Parameters    :   nil
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRInit (void);

/*****************************************************************************
*
* Function Name :  	APPMGRHandleLowMemory
*
* Description      :  	This will be called from the AppEngine whenever there is a change in the resource pool
*
* Argumants       :  	NONE
*
* Returns           :  	STATUS
*****************************************************************************/
STATUS APPMGRHandleLowMemory(void);

/*****************************************************************************
* Function Name :   APPMGRRegister
* Description   :   Call by iTV Engine - register the engine with APP manager.
*                   Called by iTV Engine during initialisation phase
*
* Parameters    :   IN  : contentType - content types that this iTV Engine can handle
*					IN  : engineType - Browser Engine in which url will be launched,Legacy or Advanced
*                   OUT : appTag - a unigue tag assigned for each iTV Engine
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRRegister (APPMGR_CONTENT_TYPE contentType, APPMGR_ENGINE_TYPE engineType, APP_TAG *appTag);

/*****************************************************************************
* Function Name :   APPMGRGetNumOfRegisteredEngines
* Description   :   called to get the number of registered application engines.
*
* Parameters    :   IN  : none
*
* Returns       :   number of registered engines
*
*****************************************************************************/
USHORT APPMGRGetNumOfRegisteredEngines(void);

/*****************************************************************************
* Function Name :   APPMGRGetRegisteredEngines
* Description   :   called to get the list of registered engines.
*
* Parameters    :  OUT : enginelist - list of registered engines.
*
* Returns       :   number of registered engines
*
*****************************************************************************/
USHORT APPMGRGetRegisteredEngines(APPMGR_REGISTERED_ENGINE* enginelist);

/*****************************************************************************
* Function Name :   APPMGRGetConfiguredHTMLAppEngine
* Description   :   This API returns the default HTML browser to be used based on the project
*                         configuration.
*
* Parameters    :  none.
*
* Returns       :   the engine type based on the project configuration.
*                       APPMGR_ENGINE_TYPE_LEGACY - if only legacy browser supported or both
*                                                                         legacy and advanced browsers are supported.
*                       APPMGR_ENGINE_TYPE_ADVANCED - if only advanced browser is supported.
*
*****************************************************************************/
APPMGR_ENGINE_TYPE APPMGRGetConfiguredHTMLAppEngine(void);

/*****************************************************************************
*
* Function Name :   APPMGRSetCallbacks
* Description   :   Associate the specified callback routines with the specified
*                   iTV Engine.
*                   Called by iTV Engine during initialisation phase
*
* Parameters    :   IN  : appTag - The tag that identifies the iTV Engine
*                   IN  : version - iTV Engine defined function to use to get iTV Engine version, or NULL
*                   IN  : state - iTV Engine defined function to use to get iTV Engine state, or NULL
*                   IN  : show - iTV Engine defined function to use to show iTV Engine
*                   IN  : hide - iTV Engine defined function to use to hide iTV Engine
*                   IN  : redraw - iTV Engine defined function to use to re-draw iTV Engine
*                   IN  : handleTrigger - iTV Engine defined function to use to handle a trigger event, or NULL
*                   IN  : errorCode - iTV Engine defined function to use to obtain last iTV Engine error code, or NULL
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
typedef struct _APPMGR_ENGINE_CALLBACKS_ {

    APPMGR_VERSION_CALLBACK                 version;
    APPMGR_STATE_CALLBACK                   state;
    APPMGR_START_CALLBACK                   start;
    APPMGR_HIDE_CALLBACK                    stop;
    APPMGR_REDRAW_CALLBACK                  redraw;
    APPMGR_HANDLE_TRIGGER_CALLBACK          handleTrigger;
    APPMGR_HANDLE_ERROR_CODE_CALLBACK       errorCode;
    APPMGR_HANDLE_LOW_MEMORY_CALLBACK       lowMemoryHandler;
    APPMGR_MESSAGE_RECEIVED_CALLBACK        messageReceived;
    APPMGR_SHOWVIEW_CALLBACK                showView;
    APPMGR_HIDEVIEW_CALLBACK                hideView;

} APPMGR_ENGINE_CALLBACKS;


STATUS APPMGRSetCallbacks ( APP_TAG appTag, APPMGR_ENGINE_CALLBACKS *engineCallbacks );
/*
STATUS APPMGRSetCallbacks (APP_TAG appTag,
                           APPMGR_VERSION_CALLBACK version,
                           APPMGR_STATE_CALLBACK state,
                           APPMGR_START_CALLBACK start,
                           APPMGR_HIDE_CALLBACK hide,
                           APPMGR_REDRAW_CALLBACK redraw,
                           APPMGR_HANDLE_TRIGGER_CALLBACK handleTrigger,
                           APPMGR_HANDLE_ERROR_CODE_CALLBACK errorCode,
                           APPMGR_HANDLE_LOW_MEMORY_CALLBACK lowMemoryHandler,
                           APPMGR_MESSAGE_RECEIVED_CALLBACK messageReceived,
                           APPMGR_SHOWVIEW_CALLBACK showView,
                           APPMGR_HIDEVIEW_CALLBACK hideView
                           );
*/

/*****************************************************************************
*
* Function Name :   APPMGRGetApplicationTag
* Description   :   App manager will return the tag of the iTV Engine that has
*                   registered itself as being able to handle the specified
*                   content type.
*                   Called by IPG
*
* Parameters    :   IN  : contentType - Type of content
*					IN  : engineType - Browser Engine in which url will be launched,Legacy or Advanced
*                   OUT : appTag - a unique tag assigned for each iTV Engine
*
* Returns       :   OK    -
*                   ERROR -
*
*****************************************************************************/
STATUS APPMGRGetApplicationTag (APPMGR_CONTENT_TYPE contentType, APPMGR_ENGINE_TYPE engine_type, APP_TAG *appTag);

/*****************************************************************************
*
* Function Name :   APPMGRStartApplication
* Description   :   Called to show the supplied URL
*                   Called by IPG
*
* Parameters    :   IN  : start - Pointer to start data
*
* Returns       :   STATUS - if not OK, then the iTV Engine failed to start
*
*****************************************************************************/
STATUS APPMGRStartApplication (APPMGR_START_DATA *start);

/*****************************************************************************
*
* Function Name :   APPMGRShowApplication
* Description   :   Called to show the application.
*                   Called by iTV engine
*
* Parameters    :	IN  	: appmgr_show_data  - contains URL of application,engine_type,app type,app name
*
* Returns       :   STATUS - if not OK, then the iTV Engine failed to show
*
*****************************************************************************/

STATUS APPMGRShowApplication (APPMGR_SHOW_DATA appmgr_show_data);


/*****************************************************************************
*
* Function Name :   APPMGRClearApplicationStack
* Description   :   Called to clear the application stack. Use if starting an
*                   application on a new service, in which case previous applications
*                   may no longer be valid.
*                   Called by iTV engine
*
* Parameters    :   nil
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRClearApplicationStack(void);

/*****************************************************************************
*
* Function Name :   APPMGRHide
* Description   :   Called to hide any and all iTV engines so that control
*                   may be returned to the iPG.
*                   Called by IPG
*
* Parameters    :   nil
*
* Returns       :   STATUS - if not OK, then the iTV Engine failed to hide
*
*****************************************************************************/
STATUS APPMGRHide (void);

/****************************************************************************
*
* Function Name :   APPMGRHideComplete
* Description   :   Called to inform App Manager that the (possibly asynchronous)
*                   hide call has completed.
*                   Called by iTV engine.
*
* Parameters    :   IN: launchPrevApp - set to TRUE to trigger launching another application
*                          after destroying current application.
*
* Returns       :   nil
*
*****************************************************************************/
void APPMGRHideComplete(APPMGR_ApplicationHandle appHandle, APPMGR_APP_DESTROY_PARAMS *appDestroyParams);

/*****************************************************************************
*
* Function Name :   APPMGRApplicationFinished
* Description   :   Called to inform App Manager that an iTV engine has finished executing.
*                   Called by iTV Engine
*
* Parameters    :   IN  : exitAllInteractive - TRUE if all interactive application engines
*                                              be shutdown and control returned to the iPG.
*                                              FALSE if App manager should return control to
*                                              the previous app (if any) in the chain.
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRApplicationFinished (BOOLEAN exitAllInteractive);

STATUS APPMbootupProcess(void);
/*****************************************************************************
*
* Function Name :   APPMGRRedrawApplication
* Description   :   Called to redraw the application screen (e.g. after
*                   change of line standard).
*                   Called by IPG
*
* Parameters    :   IN  : areaTag - Vsible screen area tag
*                   IN  : offscreenAreaTag - Offscreen (invisible) area tag
*
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRRedrawApplication (TAG areaTag, TAG offscreenAreaTag);

/*****************************************************************************
*
* Function Name :   APPMGRGetApplicationState
* Description   :   Get the state of the iTV Engine.
*                   Called by IPG
*
* Parameters    :   OUT : state - The current state of the iTV Engine
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRGetApplicationState (APPMGR_APPLICATION_STATE *state);

/*****************************************************************************
*
* Function Name :   APPMGRGetApplicationVersion
* Description   :   Get the version string of specified iTV Engine.
*                   Called by IPG
*
* Parameters    :   IN  : appTag - The iTV Engine to obtain version from
*                   OUT : version - The current version of the iTV Engine
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRGetApplicationVersion (APP_TAG appTag, UBYTE **version);

/*****************************************************************************
*
* Function Name :   APPMGRGetApplicationErrorCode
* Description   :   Obtain last known iTV Engine error state
*                   Called by IPG
*
* Parameters    :   OUT : errorCode - The last reported error from the iTV
*                         Engine, or APPMGR_ERROR_NONE
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRGetApplicationErrorCode (USHORT *errorCode);

/*****************************************************************************
*
* Function Name :   APPMGRHandleTriggerEvent
* Description   :   The owner application should call this on EV_OFS_TRIGGER events
*                   to allow the iTV Engine/App manager to handle a trigger
*                   Called by IPG
*
* Parameters    :   IN  : event - Standard event parameters
*                   IN  : payload - Standard event parameters
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRHandleTriggerEvent (ULONG event, void *payload);

/*****************************************************************************
*
* Function Name :   APPMGRRegisterFont
* Description   :   Register a font with the application manager. If font is supplied
*                   then data & size are ignored.
*                   Called by the IPG
*
* Parameters    :   IN  : font              - Pointer to existing CORE_FONT for static fonts
*                   IN  : data              - Pointer to font data
*                   IN  : size              - Length of font data, for FFS files
*                   IN  : font_face_name    - Font name - ignored for Truedoc
*                   IN  : dynamic           - TRUE is font is dynamic (downloaded)
*                   IN  : language_charset  - The language charset implemented by this font (e.g. CHARSET_ARABIC)
*                   IN  : visible_charset   - The visible charset used when rendering test in this font (e.g. CHARSET_UNICODE)
*                   IN  : point_size        - Point size the font implements, 0 for scaleable
*                   IN  : font_type         - The CORE type of this font
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRRegisterFont (CORE_FONT *font,
                           UBYTE *data,
                           ULONG size,
                           UBYTE *font_face_name,
                           BOOLEAN dynamic,
                           UBYTE language_charset,
                           UBYTE visible_charset,
                           UBYTE point_size,
                           UBYTE font_type);

/*****************************************************************************
*
* Function Name :   APPMGRUnregisterAllDynamicFonts
* Description   :   Unregister all dynamic fonts with the application manager.
*                   Note that ALL dynamic fonts are unregistered, regardless of
*                   whether they ae in use or not. The iTV engine must ensure
*                   that this routine is only called on shutdown.
*                   Called by iTV Engine
*
* Parameters    :   nil
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRUnregisterAllDynamicFonts (void);

/*****************************************************************************
*
* Function Name :   APPMGRRequestFont
* Description   :   Request a font from the application manager
*                   Called by iTV Engine
*
* Parameters    :   IN     : szFontFaceName - Optional face name of the requested font
*                   IN     : charset        - character set of the requested font
*                   IN/OUT : pFontFormat    - additional font parameters for request.
*                                             parameters updated with selected font details and
*                                             core_font field set on return (if successful)
*
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRRequestFont(UBYTE *szFontFaceName, UBYTE charset, FONT_FORMAT *pFontFormat);

/*****************************************************************************
*
* Function Name :   APPMGRReleaseFont
* Description   :   Release a previously requested font
*                   Called by iTV Engine
*
* Parameters    :   IN  : font - The font to release
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRReleaseFont(CORE_FONT *font);

/*****************************************************************************
*
* Function Name :   APPMGRGetNumberFonts
* Description   :   Get the number of fonts known about by the application manager
*                   Called by iTV Engine
*
* Parameters    :   OUT : count - number of fonts
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRGetNumberFonts(USHORT *count);

/*****************************************************************************
*
* Function Name :   APPMGRGetFontDetails
* Description   :   Get the details of the specified font
*                   Called by iTV Engine
*
* Parameters    :   IN  : index - font index to get details of (from 0 to n-1)
*                   OUT : pointSize - point size of the specified font
*                   OUT : charSet - character set of the specified font
*                   OUT : fontFaceName - face name of the specified font
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRGetFontDetails(USHORT font_index, UBYTE *pointSize, UBYTE *charSet, UBYTE **fontFaceName);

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
STATUS APPMGRGetISO639Language (ISO639 *iso639Language);

/*****************************************************************************
*
* Function Name :   APPMGRSetISO639Language
* Description   :   Set the ISO639 language currently in use by the IPG.
*                   Called by IPG
*
* Parameters    :   IN : iso639Language - Pointer to ISO639 language struct
*
* Returns       :   OK
*
*****************************************************************************/
STATUS APPMGRSetISO639Language (ISO639 *iso639Language);

/*****************************************************************************
*
* Function Name :   APPMGRRegisterTextModifierFn
* Description   :   Register a text modifier function with the application manager
*                   Currently a limit of 10 text modifier functions is imposed
*                   Called by IPG
*
* Parameters    :   IN : charset        - API character set (e.g. CHARSET_UNICODE)
*                   IN : bPostWordWrap  - TRUE = modify after wordwrap, FALSE = modify before wordwrap
*                   IN : modifyTextBufferFn - function to perform text modification
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRRegisterTextModifierFn(UBYTE charset,
                                    BOOLEAN bPostWordWrap,
                                    APPMGR_MODIFY_TEXT_BUFFER_FN modifyTextBufferFn);

/*****************************************************************************
*
* Function Name :   APPMGRGetTextModifierFn
* Description   :   Obtain a text modifier function for the given character set
*                   Called by iTV Engine
*
* Parameters    :   IN  : charset        - API character set (e.g. CHARSET_UNICODE)
*                   OUT : pPreModifyTextBufferFn - function to perform pre word wrap text modification
*                   OUT : pPostModifyTextBufferFn - function to perform post word wrap text modification
*
* Returns       :   STATUS - OK if appropriate modifier function found, ERROR otherwise
*
*****************************************************************************/
STATUS APPMGRGetTextModifiers(UBYTE charset,
                              APPMGR_MODIFY_TEXT_BUFFER_FN *pPreModifyTextBufferFn,
                              APPMGR_MODIFY_TEXT_BUFFER_FN *pPostModifyTextBufferFn);

/*****************************************************************************
*
* Function Name :   APPMGRRegisterTextConversionFn
* Description   :   Register a text conversion function with the application manager
*                   Currently a limit of 5 text conversion functions is imposed
*                   Called by IPG
*
* Parameters    :   IN : fromCharset    - API character set of source (e.g. CHARSET_GB2312)
*                   IN : toCharset      - API character set converted to (e.g. UNICODE)
*                   IN : convertTextBufferFn - function to perform text conversion
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRRegisterTextConversionFn(UBYTE fromCharset,
                                      UBYTE toCharset,
                                      APPMGR_CONVERT_TEXT_BUFFER_FN convertTextBufferFn);

/*****************************************************************************
*
* Function Name :   APPMGRGetTextConversionFn
* Description   :   Obtain a text conversion function for the given character set
*                   Called by iTV Engine
*
* Parameters    :   IN : fromCharset    - API character set of source (e.g. CHARSET_GB2312)
*                   IN : toCharset      - API character set required (e.g. UNICODE)
*                   OUT : convertTextBufferFn - function to perform text conversion
*
* Returns       :   STATUS - OK if appropriate modifier function found, ERROR otherwise
*
*****************************************************************************/
STATUS APPMGRGetTextConversionFn(UBYTE fromCharset,
                                 UBYTE toCharset,
                                 APPMGR_CONVERT_TEXT_BUFFER_FN *pConvertTextBufferFn);

/*****************************************************************************
*
* Function Name : APPMGRSplitATVEFStartupURL
* Description   : Called when the IPG is active and an ATVEF trigger is
*                 received.  Determinies whether a handling application needs
*                 to be started with the URL associated with the trigger.  If so,
*                 the URL and any expiry date that applies to the trigger
*                 will be passed back to the IPG.
*                 Called by the IPG
*
* Parameters    : IN  : payload    - ATVEF trigger payload (PL_OFS_ATVEF_TRIGGER)
*                 OUT : urlBuffer  - URL obtained from trigger
*                 IN  : bufferSize - size of buffer
*                 OUT : expiry     - pointer to NDS_TIME structure to store any
*                                    expiry date
*
* Returns       : STATUS - OK if a handling application should be started with the URL
*                          provided; ERROR otherwise
*
*****************************************************************************/
STATUS APPMGRSplitATVEFStartupURL(void *payload, UBYTE *urlBuffer,
                                  USHORT urlBufferSize, NDS_TIME *expiry);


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
                                      APPMGR_SET_CURRENT_FREEZE_FRAME_MODE setCurrentFreezeFrameMode,
                                      APPMGR_GET_CURRENT_FREEZE_FRAME_MODE getCurrentFreezeFrameMode,
                                      APPMGR_ENQUIRY_SERVICE_NAME getServiceName,
                                      APPMGR_ENQUIRY_SERVICE_PROVIDER getServiceProvider,
                                      APPMGR_ENQUIRY_SERVICE_INFO getServiceInfo,
                                      APPMGR_ENQUIRY_SERVICE_TYPE getServiceType,
                                      APPMGR_ENQUIRY_SERVICE_GET_UP_DOWN getServiceUpDown,
                                      APPMGR_ENQUIRY_SERVICE_REF_TO_PSEUDO_CH serviceRefToPseudoCh,
                                      APPMGR_ENQUIRY_SCH_EVENT_DESCRIPTION schEventDescription,
                                      APPMGR_ENQUIRE_CURRENT_XCONNECTION enquireXConnection,
                                      APPMGR_MOUNT_DATACOMPONENT_CALLBACK mountDataComponent,
                                      APPMGR_GET_LASTEPGSERVICE_CALLBACK getLastEPGService);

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
                                      APPMGR_SET_CURRENT_FREEZE_FRAME_MODE setCurrentFreezeFrameMode,
                                      APPMGR_GET_CURRENT_FREEZE_FRAME_MODE getCurrentFreezeFrameMode,
                                      APPMGR_ENQUIRY_SERVICE_NAME getServiceName,
                                      APPMGR_ENQUIRY_SERVICE_PROVIDER getServiceProvider,
                                      APPMGR_ENQUIRY_SERVICE_INFO getServiceInfo,
                                      APPMGR_ENQUIRY_SERVICE_TYPE getServiceType,
                                      APPMGR_ENQUIRY_SERVICE_REF_TO_PSEUDO_CH serviceRefToPseudoCh,
                                      APPMGR_ENQUIRY_SCH_EVENT_DESCRIPTION schEventDescription,
                                      APPMGR_ENQUIRE_CURRENT_XCONNECTION enquireXConnection);
#endif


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
STATUS APPMGRRegisterGenreSchEventEnqCallback(APPMGR_ENQUIRY_GENRE_SCH_GRID_EVENT genreSchGridEvent);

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
                              GENRE_SCH_GRID_EVENT *grid_event);

#if defined (FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION) && ! defined (WIN32)
/*****************************************************************************
*
* Function Name :   APPMGRServiceSelectService
* Description   :   API neutral replacement for API3 APISelectAVService
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRServiceSelectService(SERVICE_REF *service_ref, TAG xConnection, BOOLEAN track_last_tuned_service,
                                                        BOOLEAN enable_default_components);
#else
/*****************************************************************************
*
* Function Name :   APPMGRServiceSelectService
* Description   :   API neutral replacement for API3 APISelectAVService
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRServiceSelectService(SERVICE_REF *service_ref, TAG xConnection);
#endif

/*****************************************************************************
*
* Function Name :   APPMGRServiceCurrentServiceStatus
* Description   :   API neutral replacement for API3 APICurrentServiceStatus
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRServiceCurrentServiceStatus(SERVICE_REF *service,
                                         SERVICE_STATUS *status,
                                         TAG xConnection);

/*****************************************************************************
*
* Function Name :   APPMGRServiceCurrentComponentStatus
* Description   :   API neutral replacement for API3 APICurrentComponentStatus
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRServiceCurrentComponentStatus(SERVICE_REF *service,
                                           COMPONENT_TYPE component_type,
                                           COMPONENT_STATUS *component_status,
                                           TAG xConnection);

/*****************************************************************************
*
* Function Name :   APPMGRServiceSelectComponent
* Description   :   API neutral replacement for API3 APISelectComponent
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRServiceSelectComponent(SERVICE_REF *service_ref,
                                    UBYTE component_tag,
                                    TAG xConnection);

/*****************************************************************************
*
* Function Name :   APPMGRServiceEnquireVideoParameters
* Description   :   API neutral replacement for API3 APIEnquireVideoParameters
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRServiceEnquireVideoParameters(VIDEO_CONFIG *vc,
                                           TAG xConnection);

/*****************************************************************************
*
* Function Name :   APPMGRServiceEnableComponent
* Description   :   API neutral replacement for API3 APIEnableComponent
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRServiceEnableComponent(COMPONENT_TYPE component,
                                    BOOLEAN enable,
                                    TAG xConnection);

/*****************************************************************************
*
* Function Name :   APPMGRServiceStartVideoDecoding
* Description   :   API neutral replacement for API3 APIStartVideoDecoding
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRServiceStartVideoDecoding(TAG xConnection);

/*****************************************************************************
*
* Function Name :   APPMGRServiceSetCurrentFreezeFrameMode
* Description   :   API neutral replacement for API3 APISetFreezeFrameMode
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRServiceSetCurrentFreezeFrameMode(VIDEO_STOP_MODES mode, TAG xconnection);

/*****************************************************************************
*
* Function Name :   APPMGRServiceGetCurrentFreezeFrameMode
* Description   :   API neutral replacement for API3 APIGetFreezeFrameMode
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRServiceGetCurrentFreezeFrameMode(VIDEO_STOP_MODES *mode, TAG xconnection);

/*****************************************************************************
*
* Function Name :   APPMGREnquiryGetServiceName
* Description   :   API neutral replacement for API3 APIGetServiceName
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGREnquiryGetServiceName (SERVICE_REF *service_ref,
                                    UBYTE *name,
                                    UBYTE max_size);

/*****************************************************************************
*
* Function Name :   APPMGRServiceGetServiceProvider
* Description   :   API neutral replacement for API3 APIGetServiceProvider
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGREnquiryGetServiceProvider (SERVICE_REF *service_ref,
                                        UBYTE *provider,
                                        UBYTE max_size);

/*****************************************************************************
*
* Function Name :   APPMGRGetServiceInfo
* Description   :   API neutral replacement for API3 APIGetServiceInfo
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGREnquiryGetServiceInfo (SERVICE_REF *service_ref,
                                    SERV_INFO *service_info);

/*****************************************************************************
*
* Function Name :   APPMGRServiceGetServiceType
* Description   :   API neutral replacement for API3 APIGetServiceType
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGREnquiryGetServiceType (SERVICE_REF *service_ref,
                                    UBYTE *service_type);

/*****************************************************************************
*
* Function Name :   APPMGRGetServiceUpDown
*
* Description   :   Gets the previous or next service, used only for Fusion
*                         When boundary of list is reached, it will loop. ie Circular list of services
*
* Argumants     :   BOOLEAN get_next - TRUE will get the next service, else get previous service
                           SERVICE_REF *service_ref - passes the current pointed service and gets the new service
*                          BOOLEAN match_service_type  -  TRUE will get the next/previous service of same type
* Returns       :   STATUS - OK when a service has been found.
*                                       ERROR when no service is got for the request (when only one service of same type exists)
*
*****************************************************************************/
STATUS APPMGRGetServiceUpDown(BOOLEAN get_next, SERVICE_REF *service_ref,
                                                     BOOLEAN match_service_type);

/*****************************************************************************
*
* Function Name :   APPMGREnquiryServiceRefToPseudoCh
* Description   :   API neutral replacement for API3 APIServiceRefToPseudoCh
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGREnquiryServiceRefToPseudoCh(SERVICE_REF *service_ref,
                                         USHORT *ch_no,
                                         TABLE_TYPE table);

/*****************************************************************************
*
* Function Name :   APPMGREnquirySchEventDescription
* Description   :   API neutral replacement for API3 APISchEventDescription
*                   Called by iTV engine
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGREnquirySchEventDescription(SERVICE_REF *service_ref,
                                        USHORT event_id,
                                        NDS_TIME *date_time,
                                        UBYTE *event_description,
                                        UBYTE *max_size,
                                        BOOLEAN time_search);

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
STATUS APPMGRRegisterServiceHandlerCallbacks(APPMGR_SERVICE_STATUS_CALLBACK serviceStatus);

/*****************************************************************************
*
* Function Name :   APPMGRHandleServiceStatusEvent
* Description   :   Inform the iTV engine that an EV_SERVICE_STATUS event has occured.
*                   Called by iPG EV_SERVICE_STATUS event handler.
*
* Parameters    :   IN  : payload - the payload of the EV_SERVICE_STATUS event.
*
* Returns       :   STATUS from iTV engine registered service status handler
*                   or STATUS_DEFER_DEFAULT if iTV engine not active or iTV engine
*                   not registered a service status handler.
*
*****************************************************************************/
STATUS APPMGRHandleServiceStatusEvent(ULONG event, APPMGR_SERVICE_STATUS *payload);

/*****************************************************************************
*
* Function Name :   APPMGRGetCurrentXConnection
* Description   :   Enquire the current X connection for the viewed video
*                   Called by iTV engine
*
* Parameters    :   OUT : XConnection - The current X connection
*
* Returns       :   OK, ERROR
*
*****************************************************************************/
STATUS APPMGRGetCurrentXConnection(TAG *XConnection);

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
                                 APPMGR_STORE_PURCHASE_RECORD_CALLBACK storePurchaseRecord);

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
STATUS APPMGRIsPurchaseSlotFree(BOOLEAN *b_slot_available);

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
STATUS APPMGRStorePurchaseRecord(USHORT slot_number, UBYTE *szTitle, UBYTE *szCost);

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
                                  APPMGR_PIN_VALIDATED_CALLBACK pinValidated);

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
STATUS APPMGRUserLimitsOverriden(void);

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
STATUS APPMGRPinValidated(UBYTE *pin);

/*****************************************************************************
*
* Function Name : APPMGRRegisterKeyboards
* Description   : Register 1 or more keyboard definitions for subsequent use
*                 by the iPG and iTV engines. Subsequent calls to this routine
*                 will replace any previous keyboard definitions.
*                 Called by iPG
*
* Parameters    : IN : tables - Array of keyboard definitions
*                 IN : numberKeyboards - length of the tables array
*
* Returns       : OK if successful
*                 ERROR if parameters bad
*                 APPMGR_ERROR_KEYBOARD_TOO_MANY_KEYBOARDS if limit of keyboards exceeded
*
*****************************************************************************/
STATUS APPMGRRegisterKeyboards(const APPMGR_KEYBOARD *keyboards[], UBYTE numberKeyboards);

/*****************************************************************************
*
* Function Name : APPMGREnquireKeyboards
* Description   : Enquire as to available registered keyboard definitons.
*                 Called by iPG or iTV engine
*
* Parameters    : OUT : keyboards - Pointer to array of keyboard definitions
*                 OUT : numberKeyboards - Current number of keyboard definitions
*
* Returns       : OK if successful, ERROR if parameters bad
*
*****************************************************************************/
STATUS APPMGREnquireKeyboards(const APPMGR_KEYBOARD ***keyboards, UBYTE *numberKeyboards);

/*****************************************************************************
*
* Function Name : APPMGRREnquireCurrentKeyboard
* Description   : Enquire on the current keyboard and the current language selected
*                 on that keyboard
*                 Called by iPG or iTV engine
*
* Parameters    : OUT : keyboard - Pointer to currently selected keyboard definition
*                 OUT : language - Language code that is selected for the current keyboard
*
* Returns       : OK if successful
*                 ERROR if parameters bad
*                 APPMGR_ERROR_KEYBOARD_MAPPING_UNITIALISED if keyboard mapping unitialised
*
*****************************************************************************/
STATUS APPMGREnquireCurrentKeyboard (const APPMGR_KEYBOARD **keyboard, ISO639 *language);

/*****************************************************************************
*
* Function Name : APPMGRSelectKeyboardLanguage
* Description   : Set the key mapping table of the current keyboard to the given language code.
*                 The ISO639 language may be specified in any case, e.g. {'e','N','g'}.
*                 Called by iPG or iTV engine
*
* Parameters    : IN : language - keyboard language to use
*
* Returns       : - OK if successful
*                 - ERROR if parameters bad
*                 - APPMGR_ERROR_KEYBOARD_MAPPING_NO_MAP_FOUND if required mapping unavailable
*                   for this keyboard
*
*****************************************************************************/
STATUS APPMGRSelectKeyboardLanguage (ISO639 language);

/*****************************************************************************
*
* Function Name : APPMGRSelectKeyboard
* Description   : Set the current key mapping table by the user friendly keyboard
*                 name. The name must be specified in the same case as the name
*                 in the keyboard map. On successful selection of the keyboard, the
*                 mapping table will be as last selected by APPMGRSelectKeyboardLanguage, or
*                 the default mapping for this keyboard if APPMGRSelectKeyboardLanguage had
*                 not previously been called for this keyboard.
*                 Called by iPG or iTV engine
*
* Parameters    : IN : name - The user friendly name of the keyboard required.
*
* Returns       : - OK if successful
*                 - ERROR if parameters bad
*                 - APPMGR_ERROR_KEYBOARD_NOT_FOUND if keyboard with this name is unavailable
*
*****************************************************************************/
STATUS APPMGRSelectKeyboard (UBYTE *name);

/*****************************************************************************
*
* Function Name : APPMGRTranslateKeyboardKey
* Description   : Given an API event code, translate to a character, as defined by
*                 the current keyboard and current character mapping table.
*                 Called by iPG or iTV engine
*
* Parameters    : IN  : keyboardEvent - The API event code
*                 OUT : translation - set to the translated Unicode character
*                       (stored as a USHORT), an APPMGR event code,  or 0 if no
*                       mapping is available.
*
* Returns       : - OK if successful
*                 - ERROR if parameters bad
*
*****************************************************************************/
STATUS APPMGRTranslateKeyboardKey(ULONG keyboardEvent, ULONG *translation);

/*****************************************************************************
*
* Function Name : APPMGRCapsLockPressed
* Description   : MUST be called by an application handling keyboard events when
*                 the caps lock key event is recieved. Updates the App Managers
*                 internal state of the caps lock key.
*                 Called by iPG or iTV engine
*
* Parameters    :
*
* Returns       : OK
*
*****************************************************************************/
STATUS APPMGRCapsLockPressed(void);

/*****************************************************************************
*
* Function Name :   APPMGRSetLastEPGTVService
* Description   :   Called on entering iTV to store the EPG's last valid service
*                   (non iPortal) so that it can be accessed by an iTV app.
*                   Called by EPG
*
* Parameters    :   IN  : *service_ref of the service.
*
* Returns       :   STATUS
*                       ERROR if null parameter else OK
*
*****************************************************************************/
STATUS APPMGRSetLastEPGServiceViewed (SERVICE_REF *service_ref);

/*****************************************************************************
*
* Function Name :   APPMGREnquireLastEPGTVService
* Description   :   Called to enquire upon EPG's last known valid service at
*                   point of starting iTV
*                   Called by iTV Engine
*
* Parameters    :   IN  : *service_ref to store value
*
* Returns       :   STATUS
*                       ERROR if null parameter or not set from EPG else OK
*
*****************************************************************************/
STATUS APPMGREnquireLastEPGServiceViewed (SERVICE_REF *service_ref);

#ifndef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION

/*****************************************************************************
*
* Function Name :   APPMGRHandleDVBURL
* Description   :   Called to parse and tune to DVB URL
*                   Called by iTV Engine
*
* Parameters    :   IN  : *szURL contains selected URL
*
* Returns       :   STATUS
*                       ERROR if null or incomplete parameter
*
*****************************************************************************/
STATUS APPMGRHandleDVBURL(UBYTE *szURL);
#else
/*****************************************************************************
*
* Function Name :   APPMGRHandleDVBURL
* Description   :   Called to parse and tune to DVB URL
*                   Called by iTV Engine
*
* Parameters    :   IN  : *szURL contains selected URL
*				IN  : track_last_tuned_service -  whether to track thelast tuned service or not
*				IN  : mount_carousel_type - mount carousel type
*
* Returns       :   STATUS
*                       ERROR if null or incomplete parameter
*
*****************************************************************************/
STATUS APPMGRHandleDVBURL(UBYTE *szURL, BOOLEAN track_last_tuned_service,
                                                                      MOUNT_CAROUSEL_TYPE mount_carousel_type);
#endif

/*****************************************************************************
*
* Function Name :   APPMGRHandleEIDURL
* Description   :   Called to parse and tune to EID URL; used by DirecTV
*                   Called by iTV Engine
*
* Parameters    :   IN  : *szURL contains selected URL
*
* Returns       :   STATUS
*                       APPMGR_ERROR_UNKNOWN for invalid URL parameter
*
*****************************************************************************/
STATUS APPMGRHandleEIDURL(const UBYTE *szURL);

/*****************************************************************************
*
* Function Name :   APPMGRHandleTVURL
* Description   :   Called to parse and tune to TV URL with parameters (tv:foo
*                   as opposed to tv:, used by DirecTV)
                    Called by iTV Engine
*
* Parameters    :   IN  : *szURL contains selected URL
*
* Returns       :   STATUS
*                       APPMGR_ERROR_NONE always (as no parameter checking is done)
*
*****************************************************************************/
STATUS APPMGRHandleTVURL(const UBYTE *szURL);

/*****************************************************************************
*
* Function Name :   APPMGRSpaceOnApplicationStack
* Description   :   Enquire on whether there is any space on the application stack
*                   to enable another application to be launched.
*                   Called by iTV Engine
*
* Returns       :   TRUE    space available for another app
*                   FALSE   no space available for another app
*
*****************************************************************************/
BOOLEAN APPMGRSpaceOnApplicationStack(void);

/*****************************************************************************
*
* Function Name :   APPMGRConfigureHourGlass
* Description   :   Configure (or disable) the hourglass loading indicator
*
* Parameters    :   pubHourGlassBitmap:     Hourglass bitmap image (or NULL to use default)
*                   ulBitmapSize:           Size (in bytes) of the supplied bitmap image
*                   ubNumSecsBeforeShow:    Number of seconds to wait during loading before showing hourglass
*                   usXpos:                 X coordinate of top-left of displayed hourglass
*                   usYpos:                 Y coordinate of top-left of displayed hourglass
*                   bSetAsDefault:          Use the supplied parameters as the default hour glass parameters
*                   bCopyBitmap:            Set to TRUE to have AppMgr copy the data (as in the case of downloaded images)
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRConfigureHourGlass(UBYTE   *pubHourGlassBitmap,
                                ULONG   ulBitmapSize,
                                UBYTE   ubNumSecsBeforeShow,
                                USHORT  usXpos,
                                USHORT  usYpos,
                                BOOLEAN bSetAsDefault,
                                BOOLEAN bCopyBitmap);

/*****************************************************************************
*
* Function Name :   APPMGRGetHourGlassParameters
* Description   :   Get the current operating value of the hour glass
*
* Parameters    :   pusX - current X co-ordinate of hour glass bitmap
*               :   pusY - current X co-ordinate of hour glass bitmap
*               :   pubTimeout - current timeout value of hour glass
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRGetHourGlassParameters(USHORT *pusX, USHORT *pusY, UBYTE *pubTimeout);

/*****************************************************************************
*
* Function Name :   APPMGRSetHourGlassParameters
* Description   :   Set the current operating value of the hour glass
*
* Parameters    :   usX - new X co-ordinate of hour glass bitmap
*               :   usY - new X co-ordinate of hour glass bitmap
*               :   ubTimeout - new timeout value of hour glass
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRSetHourGlassParameters(USHORT usX, USHORT usY, UBYTE ubTimeout);

/*****************************************************************************
*
* Function Name :   APPMGRHourGlassSecondTick
* Description   :   Called by the host application (e.g EPG) every second
*
* Parameters    :   none
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRHourGlassSecondTick(void);

/*****************************************************************************
*
* Function Name :   APPMGRShowHourGlass
* Description   :   Show or hide the hour glass indicator.
*
* Parameters    :   bShow : Set to TRUE to show the hour glass, or FALSE to hide
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRShowHourGlass(BOOLEAN bShow);

/*****************************************************************************
*
* Function Name :   APPMGRHideHourGlassArea
* Description   :   Clear the hourglass on the screen if it falls within the given area
*
* Parameters    :   x, y, width, height - coordinates and size of area
* Changes       :
* Returns       :   STATUS - OK if hourglass hidden, ERROR otherwise
*
*****************************************************************************/
STATUS APPMGRHideHourGlassArea(USHORT x, USHORT y, USHORT width, USHORT height);

/*****************************************************************************
*
* Function Name :   APPMGRIsHourGlassVisible
* Description   :   Determine if the hour glass is currently visible
*
* Parameters    :   none
*
* Changes       :
* Returns       :   BOOLEAN - TRUE if hour glass is visible, FALSE otherwise
*
*****************************************************************************/
BOOLEAN APPMGRIsHourGlassVisible(void);

/*****************************************************************************
*
* Function Name :   APPMGRIsHourGlassActive
* Description   :   Determine if the hour glass is currently active.  Note
*                   that being active doesn't imply the hourglass is yet
*                   visible, as it only gets shown after a delay.
*
* Parameters    :   none
*
* Changes       :
* Returns       :   BOOLEAN - TRUE if hour glass is active, FALSE otherwise
*
*****************************************************************************/
BOOLEAN APPMGRIsHourGlassActive(void);

/*****************************************************************************
*
* Function Name :   APPMGRRevertToDefaultHourGlass
* Description   :   Revert the current hour glass bitmap, location & timeout to the
*                   default values
*
* Parameters    :   none
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRRevertToDefaultHourGlass(void);

/*****************************************************************************
*
* Function Name :   APPMGRRelinquishOffScreenHourGlassArea
* Description   :   Inform the App Manager that the off-screen area is about to become
*                   invalid. Called by the iTV engine if the off-screen area is about
*                   to be cleared.
*
* Parameters    :   none
*
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRRelinquishOffScreenHourGlassArea(void);

/*****************************************************************************
*
* Function Name :   APPMGRRegainOffScreenHourGlassArea
* Description   :   Inform the App Manager that the off-screen area is valid again
*                   following a call to APPMGRRelinquishOffScreenHourGlassArea()
*
* Parameters    :   none
*
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRRegainOffScreenHourGlassArea(void);

/*****************************************************************************
*
* Function Name : APPMGRRegisterEventBookingCallback
* Description   : Register callback for EPG Event booking
*                 Called by EPG during initialisation phase
*
* Parameters    : IN : epgEventBooking  - pass details of an event to be booked.
*                           EPG is then responsible for telling iTV engine to exit
*                           so that it can proceed through its booking screens.
*
* Returns       : OK always
*
*****************************************************************************/
STATUS APPMGRRegisterEventBookingCallback (APPMGR_EVENT_BOOKING_CALLBACK epgEventBooking);

/*****************************************************************************
*
* Function Name : APPMGRStartEPGBookingProcess
* Description   : Called by iTV Engine.
*                 Pass details of an event to be booked. EPG is then responsible
*                 for telling iTV engine to exit so that it can proceed through
*                 its booking screens.
*
* Parameters    : IN : service_ref  - which service is the event on
*                 IN : event_id     - DVB event_id
*
* Returns       : OK if successful
*
*****************************************************************************/
STATUS APPMGRStartEPGBookingProcess(SERVICE_REF *service_ref, USHORT event_id);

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
STATUS APPMGRRegisterBlockedServiceCallback(APPMGR_BLOCKED_SERVICE_CALLBACK isServiceBlocked);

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
STATUS APPMGRIsCurrentServiceBlocked(BOOLEAN *isBlocked);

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
STATUS APPMGRRegisterParentalLockPinRequiredCallback(APPMGR_PARENTAL_LOCK_PIN_REQUIRED_CALLBACK isParentalLockPinRequired);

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
STATUS APPMGRIsParentalLockPinRequired(BOOLEAN *pinRequired);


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
                                    APPMGR_GET_AUDIO_LANG_CALLBACK get_audio_lang);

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
                                           TAG xConnection);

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
                          TAG xConnection);

/*****************************************************************************
*
* Function Name :   APPMGRRegisterCallbacks
* Description   :   API to register new interfaces. See STA-15906
*
* Returns       :   STATUS
*
*
*****************************************************************************/
STATUS APPMGRRegisterCallbacks(APPMGR_CALLBACK_ENTRY *interfaces);

/*****************************************************************************
*
* Function Name :   APPMGRInvokeInterface
* Description   :   API to use new interfaces. See STA-15906
*
* Returns       :   STATUS
*
*
*****************************************************************************/
STATUS APPMGRInvokeOperation(ULONG opId, void *data);

/*******************************************************************************
 *
 *  Function Name : APPMGRHandleBookingReminderSignal
 *
 *  Description   : Sends a booking reminder to Interactive.
 *                  This consists of
 *                  1) Storing the details of the booking reminder
 *                  2) Posting a marker event
 *
 *                  The EPG will send us one event per second for each outstanding
 *                  reminder but the iApp only wants to receive a single event for each
 *                  so we maintain a list of the reminders we've received and check
 *                  each event we receive isn't in that list before storing it.
 *                  In this function we also walk the list of sent reminders and clear out
 *                  those which haven't had an event in the last minute.
 *
 *  Arguments     : ULONG interface_identifier
 *                  void *params
 *
 *  Modifies      : f_booking_reminder_list and f_booking_reminder_processed_list
 *
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APPMGRHandleBookingReminderSignal(ULONG interface_identifier, void *params);

/*******************************************************************************
 *
 *  Function Name : APPMGRRetrieveBookingReminder
 *
 *  Description   : Retrieves a booking Reminder and gives it to the interactive app
 *                  Does not free the entry in the linked list, moves it to the
 *                  processed list.
 *
 *
 *  Arguments     : reminder_data to be filled in
 *
 *  Modifies      : reminder_data plus the globals
 *                  booking_reminder_list and booking_reminder_processed_list
 *
 *  Returns       : status
 *
 ******************************************************************************/
STATUS APPMGRRetrieveBookingReminder(APPMGR_CB_BOOK_SIGNALITVREMINDER_DATA* reminder_data);

/*******************************************************************************
 *
 *  Function Name : APPMGRCleanupBookingReminders
 *
 *  Description   : Walks the reminder and processed lists freeing everything.
 *                  Then disables reminders from the EPG.
 *
 *
 *  Arguments     : None
 *
 *  Modifies      : booking_reminder_list and booking_reminder_processed_list
 *
 *  Returns       : Nothing
 *
 ******************************************************************************/
void APPMGRCleanupBookingReminders(void);
/*****************************************************************************
*
* Function Name : APPMGRGetAppId
* Description   : Gets the Application ID Descriptor for a given interactive
*                 application. This descriptor must be passed into a number of
*                 iVG Verifier interfaces and has the following format:
*
*                 Field              Length  Description
*                 -----              ------  -----------
*                 Descriptor Tag     1       0x09
*                 Descriptor Length  1       Length of descriptor data
*                 Application ID     4       Unique application ID
*                 Provider ID        4       Unique provider ID
*
* Arguments     : IN: appId - Pointer to a buffer to store the descriptor
*                 IN: url   - Pointer to a URL string for a source file
*                             belonging to the interactive application
* Modifies      :
* Returns       : OK if successful or ERROR otherwise
*



*****************************************************************************/
STATUS APPMGRGetAppId(UBYTE appId[APP_ID_DESCRIPTOR_LEN], UBYTE *url);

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
STATUS APPMGRKeepIFrameOnAppStart(BOOLEAN keepIFrame);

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
STATUS APPMGRRestoreUserMuteStatusIfRequired( void );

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
*
* Argumants     :   running - FALSE an iApp is being shut down.
*                           - TRUE  is an iApp is being launched.
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRSetInteractiveRunningStatus(BOOLEAN running);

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
STATUS APPMGRGetAutoBiDiProceeeing(BOOLEAN *automatic);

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
STATUS APPMGRSetAutoBiDiProceeeing(BOOLEAN automatic);                        /* CQ# 155054 */

/*****************************************************************************
*
* Function Name :   APPMGRRecreateOsd
*
* Description   :   Recreatess OSD.
*
* Argumants     :   u16DispResolution - OSD display resolution
*                    onScreenArea      - Visible OSD
*                    offScreenArea     - OFFScreen OSD
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRRecreateOsd(USHORT u16DispResolution, TAG *onScreenArea, TAG *offScreenArea);            /* CQ# 155054 */

/*****************************************************************************
*
* Function Name :   APPAMSRegisterCallback
* Description   :   API to register new interfaces for AMS.
*
* Returns       :   STATUS
*
*
*****************************************************************************/
STATUS APPAMSRegisterCallback(APPMGR_CALLBACK_FN callback);

/*****************************************************************************
*
* Function Name :   APPMGREnableTransitionLogging
*
* Description   :   API to register new interfaces for AMS.
*
* Returns       :   STATUS
*
*
*****************************************************************************/
STATUS APPMGREnableTransitionLogging(BOOLEAN enabled);


#ifdef MHDK_STBS
/*****************************************************************************
*
* Function Name :   APPMGRGetiAppURL
*
* Description   :   Fetches the iApp URL path from a global variable if an application
					is opened from Simulator UI else gets the iApp URL from carousel.
*
* Argumants     :   TAG tag - a dummy tag to recognize the URL
					UBYTE * ptr - pointer to store the URL string
					UBYTE ptr_len - Length of the URL
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRGetiAppURL(TAG tag, UBYTE *ptr, UBYTE ptr_len);
#endif /*MHDK_STBS*/

/*****************************************************************************
*
* Function Name :   APPMGRGetStartURL
*
* Description   :   Gets the start URL of the current service.
*
* Argumants     :   UBYTE * startURL - pointer to store the URL string
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRGetStartURL(UBYTE *startURL);

#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
/*****************************************************************************
*
* Function Name :   APPMGRMountDataCarousel
*
* Description   :   Mounts the new data carousel, used only for Fusion
*
* Argumants     :   USHORT *tag_list - list of component tags, may contain data tag if app specified
*                                                       if not specifed will use default data track tag
                            ULONG list_size - size of tag_list
*                          MOUNT_CAROUSEL_TYPE mount_carousel_type - type of carousel
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRMountDataCarousel(USHORT *tag_list, ULONG list_size,
                                                                            MOUNT_CAROUSEL_TYPE mount_carousel_type);
#endif

#ifdef FEATURE_APPLICATION_SIGNING

/*****************************************************************************
*
* Function Name :   APPMGRSetHashfileConfiguration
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
STATUS APPMGRSetHashfileConfiguration(BOOLEAN hashfile_required);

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
STATUS APPMGRGetHashfileConfiguration(BOOLEAN *hashfile_required);



/*****************************************************************************
*
* Function Name :   APPMGRSetApplicationSigningAction
*
* Description   :   Should be called by HTMLEngine/VMEngine/AppEngine to set
*                    the next action to do.
*
*
* Argumants     :   int appSingAction
*
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRSetApplicationSigningAction(APPSIGN_ACTION appSingAction);


/*****************************************************************************
*
* Function Name :   APPMGRGetApplicationSigningAction
*
* Description   :   Should be called by HTMLEngine/VMEngine/AppEngine to set
*                    the next action to do.
*
*
* Argumants     :   int *appSingAction
*
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRGetApplicationSigningAction(APPSIGN_ACTION *appSingAction);

#endif /*FEATURE_APPLICATION_SIGNING*/

/*****************************************************************************
*
* Function Name :   APPMGRRegisterSetSubtitleFontCallback
*
* Description   :   API to register for subtitle font call back.
*
* Argumants     :   APPMGR_SUBTITLE_FONT_CALLBACK call back function
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRRegisterSetSubtitleFontCallback(APPMGR_SUBTITLE_FONT_CALLBACK subtitle_font_callback);

/*****************************************************************************
*
* Function Name :   APPMGRSetSubtitleFont
*
* Description   :   Sets the subtitle font value at run time.
*
* Argumants     :   subtitle_font * subtitle font object.
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRSetSubtitleFont(TAG subtitle_font);


/*******************************************************************************
 *
 *  Function Name : APPMGRAMSLogAppTransitionData
 *
 *  Description   : Called by interactive engines to log application transition data.
 *
 *
 *  Arguments     : Data to be written.
 *
 *
 *  Modifies      : None.
 *
 *
 *  Returns       :	status
 *
 ******************************************************************************/
STATUS APPMGRAMSLogAppTransitionData(void *data);


/*******************************************************************************
 *
 *  Function Name : APPMGRAMSLogApplicationData
 *
 *  Description   : Called by interactive engines to log application data.
 *
 *
 *  Arguments     : Data to be written.
 *
 *
 *  Modifies      : None.
 *
 *
 *  Returns       :	status
 *
 ******************************************************************************/
STATUS APPMGRAMSLogApplicationData(void *data);

/*****************************************************************************
*
* Function Name :   APPMGRApplicationHideHandler
* Description   :   Calls hide of application engine through TaskApp
*
* Parameters    :   IN: event -
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRApplicationHideHandler(_in_ ULONG event, _in_ void* payload);


#ifdef FEATURE_MULTI_PROC_SYSTEM
/*****************************************************************************
*
* Function Name :   APPMGRApplicationHideCompleteHandler
* Description   :   Completes hide through TaskApp
*
* Parameters    :   IN: event - state change event type .
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRApplicationHideCompleteHandler(_in_ ULONG event, _in_ void* payload);
/*****************************************************************************
*
* Function Name :   APPMGRApplicationStartHandler
* Description   :   Calls start of application engine through TaskApp
*
* Parameters    :   IN: event -
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRApplicationStartHandler(_in_ ULONG event, _in_ void* payload);
/*****************************************************************************
*
* Function Name :   APPMGRApplicationFinishHandler
* Description   :   Calls finish of application engine through TaskApp
*
* Parameters    :   IN: event -
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRApplicationFinishHandler(_in_ ULONG event, _in_ void* payload);
/*****************************************************************************
*
* Function Name :   APPMGRApplicationEngineStoppedHandler
* Description   :   StopENgine notification reached TaskApp
*
* Parameters    :   IN: event -
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRApplicationEngineStoppedHandler(_in_ ULONG event, _in_ void* payload);


/*****************************************************************************
*
* Function Name :   AppMgr_CreateDavinciClient
* Description   :   This API will create Davinci client if it is not already created.
*                   If it is created then returns client handle already created.
*
* Parameters    :   OUT handle - updates with Davinci handle
*
* Returns       :   OK - if Davinci Client creation is success.
*                   ERROR - if Davinci Client creation is failed.
*
*****************************************************************************/
STATUS AppMgr_CreateDavinciClient ( LONG *handle );


/*****************************************************************************
*
* Function Name :   AppMgr_TerminateDavinciClient
* Description   :   This API will create destroy the davinci client handle created
*                   by AppMgr_CreateDavinciClient function.
*
* Parameters    :   IN handle - Davinci client handle created using AppMgr_CreateDavinciClient
*                   IN isAbort - to be aborted or graceful exit
*
* Returns       :   OK - if Davinci Client destroy is  success.
*                   ERROR - if Davinci Client destroy is failed.
*
*****************************************************************************/

STATUS AppMgr_TerminateDavinciClient ( LONG handle, BOOLEAN isAbort );

/*****************************************************************************
*
* Function Name :   APPMGR_RegisterCrashInfo
* Description   :   Registers the crash handler (crash Information) of internal/external components
* 			     to get the crash notification of the desired component.
*
* Parameters    :   IN: CrashAction.
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGR_RegisterCrashInfo(CRASH_ACTION *CrashAction);

/*****************************************************************************
*
* Function Name :   APPMGR_DeRegisterCrashInfo
* Description   :   De-Registers the crash handler which was registered to get crash notification of the desired component.
*
* Parameters    :   IN: interested_compID, interested_instID,crash_compID.
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGR_DeRegisterCrashInfo(LONG interested_compID, LONG interested_instID, LONG crash_compID);

/*****************************************************************************
*
* Function Name :   APPMGRStopEngine
* Description   :   Stops the current overlay engine
*
* Parameters    :   IN: url   - Pointer to a URL string for the overlay application
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRStopEngine(UBYTE *url);

/*****************************************************************************
*
* Function Name :   APPMGRForceStopEngine
* Description   :   Terminates the current overlay app process
*
* Parameters    :   IN: url   - Pointer to a URL string for the overlay application
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRForceStopEngine(UBYTE *url);

/*****************************************************************************
*
* Function Name :   APPMGRKillSupendedApplication
* Description   :   Terminates the suspended app process
*
* Parameters    :   None
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRKillSupendedApplication(void);

#endif /*FEATURE_MULTI_PROC_SYSTEM*/



#ifdef FEATURE_OVERLAY_APP
/*****************************************************************************
*
* Function Name :   APPMGRPushRunHandlerList
* Description   :   Called by HTMLEngine/VMEngine to push the corresponding run
*                   handl;er list into the handler list stack
*
* Parameters    :   EVENTHDL*
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRPushRunHandlerList(const EVENTHDL* list);

/*****************************************************************************
*
* Function Name :   APPMGRPopRunHandlerList
* Description   :   Called by HTMLEngine/VMEngine to pop the corresponding
*                   run handler lsit
*
* Parameters    :   None
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRPopRunHandlerList(void);

/*****************************************************************************
*
* Function Name :   APPMGRRegisterEventHandler
* Description   :   Registers the run handler with CORE - One time registration
*
* Parameters    :   None
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRRegisterEventHandler(void);

/*****************************************************************************
*
* Function Name :   APPMGRGetOverlayAppState
* Description   :   Returns the current state of the Overlay Application
*
* Parameters    :   None
*
* Returns       :   APPMGR_APP_STATE - Current state
*
*****************************************************************************/
APPMGR_APP_STATE APPMGRGetOverlayAppState(void);

/*****************************************************************************
*
* Function Name :   APPMGRShowOverlayApplication
* Description   :   Called to show the overlay application.
*                   Called by AppEngine
*
* Parameters    :   IN  : url - URL of the application to show
*                   IN  :engineType  - Browser Engine in which application will be launched
*                   IN  : isFocus - launching application in focussed/unfocussed state
*
* Returns       :   STATUS - if not OK, then the iTV Engine failed to show
*
*****************************************************************************/
STATUS APPMGRShowOverlayApplication(UBYTE* url,APPMGR_ENGINE_TYPE engineType,
                                    BOOLEAN isFocus);

/*****************************************************************************
*
* Function Name :   APPMGRExitOverlayApplication
* Description   :   Exits the Overlay Application
*
* Parameters    :   None
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRExitOverlayApplication(void);

/*****************************************************************************
*
* Function Name :   APPMGRExitOverlayApplicationEx
* Description   :   Exits the Overlay Application process based on the input flag
*
* Parameters    :   IN   : exit_flag - whether overlay app to be killed or not
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRExitOverlayApplicationEx(BOOLEAN exit_flag);

/*****************************************************************************
*
* Function Name :   APPMGRForceExitOverlayApplication
* Description   :   Exits the Overlay Application
*
* Parameters    :   IN   : exitSuspendedApp - whether suspended app to be killed or not
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRForceExitOverlayApplication(BOOLEAN exitSuspendedApp);

/*****************************************************************************
*
* Function Name :   APPMGRMinimizeOverlayApplication
* Description   :   Minimizes the Overlay Application
*
* Parameters    :   NONE
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRMinimizeOverlayApplication(void);

/*****************************************************************************
*
* Function Name :   APPMGRRestoreOverlayApplication
* Description   :   Restores the Overlay Application
*
* Parameters    :   NONE
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRRestoreOverlayApplication(BOOLEAN is_focussed);

/*****************************************************************************
*
* Function Name :   APPMGROverlayApplicationSetFocus
* Description   :   Changes the focus of the application
*
* Parameters    :   IN: foucs
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGROverlayApplicationSetFocus(BOOLEAN focus);

/*****************************************************************************
*
* Function Name :   APPMGRGetOverlayApplicationProperties
* Description   :   Returns the property of the active Overlay application
*
* Parameters    :   OUT: url
*                   OUT: overlay_prop
*
* Returns       :   STATUS - ERROR if no active Overlay Application
*
*****************************************************************************/
STATUS APPMGRGetOverlayApplicationProperties(UBYTE** url, APPMGR_OVERLAY_PROPERTIES* overlay_prop);

/*****************************************************************************
*
* Function Name :   APPMGROverlayApplicationHandle
* Description   :   Gets the Application Handle for overlay Application
*
* Parameters    :   OUT: application_handle
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGROverlayApplicationHandle(APPMGR_APPLICATION_HANDLE *application_handle);

/*****************************************************************************
*
* Function Name :   APPMGRCreateOverlayApplication
* Description   :   Creates the overlay Application and sends the created state change notification.
*
* Parameters    :   IN  : url - URL of the application to create
*                   IN  : overlay_prop - Property of the overlay application
* Returns       :   void
*
*****************************************************************************/
void APPMGRCreateOverlayApplication(UBYTE* str_url,
                                    APPMGR_OVERLAY_PROPERTIES* property);

/*****************************************************************************
*
* Function Name :   APPMGRSetApplicationBounds
* Description   :   Resets the application active bound and sends the property change event notification.
*
* Parameters    :   IN  : application_handle - application handle
*                   IN  : rect_bounds - New rectangular bound
* Returns       :   void
*
*****************************************************************************/

STATUS APPMGRSetApplicationBounds(_in_ APPMGR_APPLICATION_HANDLE application_handle, _in_ APPMGR_RECTANGLE *rect_bounds);

/*****************************************************************************
*
* Function Name :   APPMGRLaunchOverlayApplication
* Description   :   Launches the overlay Application
*
* Parameters    :   IN: overlay_properties : overlay application properties.
*                   IN: force_create : represents whether to force create or not
*
* Returns       :   STATUS - ERROR if already any application is exist
*
*****************************************************************************/
STATUS APPMGRLaunchOverlayApplication(APPMGR_CB_OVERLAY_PROPERTIES* overlay_properties, BOOLEAN force_create);

/*****************************************************************************
*
* Function Name :   APPENG_STATE_CHANGE_HANDLER
* Description   :   Call back for state change notfications to the Application Engines
*
* Parameters    :   IN: application handle
*                   IN: previous state of the application
*                   IN: current state of the application
* Returns       :   void
*
*****************************************************************************/
typedef void (*APPENG_STATE_CHANGE_HANDLER)(APPMGR_APPLICATION_HANDLE app_handle, APPMGR_APP_STATE previousState, APPMGR_APP_STATE state);

/*****************************************************************************
*
* Function Name :   APPMGR_PROPERTY_CHANGE_HANDLER
* Description   :   Call back for application property change notfications to the Application Engines
*
* Parameters    :   IN: application handle
*                   IN: property tye changed.
* Returns       :   void
*
*****************************************************************************/
typedef void (*APPMGR_PROPERTY_CHANGE_HANDLER)(APPMGR_APPLICATION_HANDLE app_handle, APPMGR_OVERLAY_PROPERTY_TYPE property_type);

/*****************************************************************************
*
* Function Name :   APPENG_STATE_CHANGE_HANDLER
* Description   :   Call back for message notfications to the Application Engines
* Parameters    :   IN: message data
*
* Returns       :   STATUS
*
*****************************************************************************/

typedef STATUS (*APPENG_MESSAGE_NOTIFY_HANDLER)(APPMGR_APP_MESSAGE_DATA *message_data);

/*****************************************************************************
*
* Function Name :   APPMGRRegisterStateChangeHandler
* Description   :   Registers Application state change Handler
*
* Parameters    :   IN: appTag & handler
*
* Returns       :   void
*
*****************************************************************************/
void APPMGRRegisterApplicationStateChangeHandler(_in_ APP_TAG appTag,
                                                 _in_ APPENG_STATE_CHANGE_HANDLER handler);

/** @brief Synchronously retrieves the number of loaded applications which are under the control of the App manager.
 *  The caller of this function is responsible for allocating and freeing the memory pointed to by the argument.
 *  @param[in] application_filter  This specifies the filter by which application list is fetched
 *  @param[out] count  This specifies the number of applications which are loaded and under the control of the App Manager.
 *  @param[out] application_handle_list  List of applications handles of size 'count'.
 *  A value of 0 means that no applications are loaded.
 *  @return #STATUS_OK if successful.
 *  @return #STATUS_ERROR in case of error.
 */
STATUS APPMGRGetApplicationList (_in_ APPMGR_APPLICATION_FILTER *application_filter,
                                 _out_ USHORT* count,
                                 _out_ APPMGR_APPLICATION_HANDLE *application_handle_list);

/** @brief Get the application Information
 *
 *  @param[in] application_handle  The application handle
 *  @param[out] application_info  The application information
 *
 *  @return #STATUS_OK if successful.
 *  @return #STATUS_ERROR in case of error.
 */
STATUS APPMGRGetApplicationInfo (_in_ APPMGR_APPLICATION_HANDLE application_handle,
                                 _out_ APPMGR_APPLICATION_INFO* application_info);

/** @brief Get the application Information
 *
 *  @param[in] application_handle  The application handle
 *  @param[out] application_info  The application information
 *
 *  @return #STATUS_OK if successful.
 *  @return #STATUS_ERROR in case of error.
 */
/*STATUS APPMGRGetApplicationState (_in_ APPMGR_APPLICATION_HANDLE application_handle,
                                 _out_ APPMGR_APP_STATE* application_state);*/

/*****************************************************************************
*
* Function Name :   APPMGRExitApplication
* Description   :   Exit the Application
*
* Parameters    :   IN: application_handle
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRExitApplication(_in_ APPMGR_APPLICATION_HANDLE application_handle);

/*****************************************************************************
*
* Function Name :   APPMGRExitSuspendedApplication
* Description   :   Exit the Suspended Application
*
* Parameters    :   None
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRExitSuspendedApplication(void);

/*****************************************************************************
*
* Function Name :   APPMGRExitApplicationProcess
* Description   :   Exit the Application forcefully
*
* Parameters    :   IN: application_handle
*                   IN: exit_flag - decides to exit app forcefully or not
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRExitApplicationProcess(_in_ APPMGR_APPLICATION_HANDLE application_handle, _in_ BOOLEAN exit_flag);

/*****************************************************************************
*
* Function Name :   APPMGRMinimizeApplication
* Description   :   Minimizes the Application
*
* Parameters    :   IN: application_handle
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRMinimizeApplication(_in_ APPMGR_APPLICATION_HANDLE application_handle);

/*****************************************************************************
*
* Function Name :   APPMGRRestoreApplication
* Description   :   Restores the Application
*
* Parameters    :   IN: application_handle, IN: foucs
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRRestoreApplication(_in_ APPMGR_APPLICATION_HANDLE application_handle,
                                _in_ BOOLEAN is_focussed);

/*****************************************************************************
*
* Function Name :   APPMGRApplicationSetFocus
* Description   :   Changes the focus of the application
*
* Parameters    :   IN: application_handle, IN: foucs
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRApplicationSetFocus(_in_ APPMGR_APPLICATION_HANDLE application_handle,
                                 _in_ BOOLEAN focus);


/*****************************************************************************
*
* Function Name :   APPMGRNotifyApplicationStateChange
* Description   :   Notify Application state change notifcations
*
* Parameters    :   IN: event - state change event type .
*                   IN: payload - application state change information.
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRNotifyApplicationStateChange(_in_ ULONG event, _in_ void* payload);

/*****************************************************************************
*
* Function Name :   APPMGRNotifyApplicationPropertyChange
* Description   :   Notify Application property change notifcations
*
* Parameters    :   IN: event - property change event type .
*                   IN: payload - Property type.
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRNotifyApplicationPropertyChange(_in_ ULONG event, _in_ void* payload);

/*****************************************************************************
*
* Function Name :   APPMGRApplicationSendMessage
* Description   :   Requests that a message is sent to another application.
*                   A message is defined as a number of bytes.
*
* Parameters    :   IN: reciever_app_handle - to which the message should be sent,
*					IN: sender_app_handle - by which the message is sent,
*                   IN: message_payload - the message to be sent &
*                   IN: message_size - Size of the message in Bytes
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRApplicationSendMessage(_in_ APPMGR_APPLICATION_HANDLE reciever_app_handle,
                                    _in_ APPMGR_APPLICATION_HANDLE sender_app_handle,
                                    _in_ UBYTE *message_payload,
                                    _in_ ULONG message_size);

/*****************************************************************************
*
* Function Name :   APPMGRNotifyApplicationMessage
* Description   :   Notify Application message notifcations.
*                   A message is defined as a number of bytes.
*
* Parameters    :   IN: payload - the message ID.
*
* Returns       :   void
*
*****************************************************************************/

void APPMGRNotifyApplicationMessage(_in_ void* payload);

/*****************************************************************************
*
* Function Name :   APPMGRApplicationReadMessage
* Description   :   Requests to read the message data.
*
* Parameters    :   IN: message_id - The identifier for the message,
*                   OUT: message_payload - the message payload &
*                   OUT: message_size - Size of the message in Bytes
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRApplicationReadMessage(_in_ APPMGR_APPLICATION_MESSAGE_ID message_id,
                                    _out_ const UBYTE *message_payload,
                                    _out_ ULONG *message_size);

/*****************************************************************************
*
* Function Name :   APPMGRApplicationDestroyMessage
* Description   :   Requests to destroy the message and free the resources associated with it.
*
* Parameters    :   IN: message_id - The identifier for the message
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRApplicationDestroyMessage(_in_ APPMGR_APPLICATION_MESSAGE_ID message_id);

/*****************************************************************************
*
* Function Name :   APPMGRRegisterApplicationMessageHandler
* Description   :   Registers Application message notify Handler
*
* Parameters    :   IN: appTag & handler
*
* Returns       :   void
*
*****************************************************************************/
void APPMGRRegisterApplicationMessageHandler(_in_ APP_TAG appTag,
                                             _in_ APPENG_MESSAGE_NOTIFY_HANDLER handler);


/*****************************************************************************
*
* Function Name :   APPMGRRegisterApplicationPropertyChangeHandler
* Description   :   Registers Application property change Handler
*
* Parameters    :   IN: appTag & handler
*
* Returns       :   void
*
*****************************************************************************/
void APPMGRRegisterApplicationPropertyChangeHandler(_in_ APP_TAG appTag,
                                                 _in_ APPMGR_PROPERTY_CHANGE_HANDLER handler);
#endif /* FEATURE_OVERLAY_APP */

#ifdef FEATURE_HID_SUPPORT

/*****************************************************************************
*
* Function Name :   APPMGRGetHIDDeviceInfo
* Description   :   Retrieves the HID Device Information
*
* Parameters    :   IN_OUT: num_of_device
*                       :   OUT: device Information buffer
*
* Returns       :   Status and number of HID devices
*
*****************************************************************************/
STATUS APPMGRGetHIDDeviceInfo(_out_ APPMGR_HID_DEVICE_INFO *hid_dev_info,
                                        _in_out_ USHORT *num_of_device);
#endif /* FEATURE_HID_SUPPORT */

/*****************************************************************************
*
* Function Name :   AppMgr_Engine_Init
* Description   :   Initializes the ENGINES based on the project configuration
*
* Parameters    :
*
* Returns       :   STATUS - ERROR if error in initializing Engines
*
*****************************************************************************/
STATUS AppMgr_Engine_Init(void);

/*****************************************************************************
*
* Function Name :   APPMGRClearLastEPGServiceViewed
* Description   :   Clears the last viewed serivce cache information
*
* Parameters    :
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS APPMGRClearLastEPGServiceViewed (void);

/*****************************************************************************
    Register functions to handle VM Engine
*****************************************************************************/
extern STATUS Microchai_AppMgr_Hide(APPMGR_ApplicationHandle appHandle, APPMGR_APP_DESTROY_PARAMS *appDestroyParams);

extern STATUS Microchai_AppMgr_Version(UBYTE **version);

extern STATUS Microchai_AppMgr_State(APPMGR_ApplicationHandle appHandle, APPMGR_APPLICATION_STATE *state);

extern STATUS Microchai_AppMgr_Start(APPMGR_ApplicationHandle appHandle, APPMGR_START_DATA *start);

extern STATUS Microchai_AppMgr_ReDraw(APPMGR_APP_REDRAW_PARAMS *reDrawParams);

extern STATUS Microchai_AppMgr_Terminate(void);

extern STATUS Microchai_AppMgr_HandleTrigger(APPMGR_APP_TRIGGER_PARAMS *triggerParams);

extern STATUS Microchai_AppMgr_ErrorCode(APPMGR_ApplicationHandle appHandle, APPMGR_APP_ERROR_CODE_PARAMS *errorCodeParams);

extern STATUS Microchai_AppMgr_HandleLowMemory(APPMGR_APP_LOW_MEMORY_PARAMS *lowMemoryParams);

/*****************************************************************************
    Register functions to handle Browser Engine
*****************************************************************************/

extern STATUS Browser_AppMgr_Version(UBYTE **version);

extern STATUS Browser_AppMgr_State(APPMGR_ApplicationHandle appHandle, APPMGR_APPLICATION_STATE *state);

extern STATUS Browser_AppMgr_Start(APPMGR_ApplicationHandle appHandle, APPMGR_START_DATA *start);

extern STATUS Browser_AppMgr_Hide(APPMGR_ApplicationHandle appHandle, APPMGR_APP_DESTROY_PARAMS *appDestroyParams);

extern STATUS Browser_AppMgr_ReDraw(APPMGR_APP_REDRAW_PARAMS *reDrawParams);

extern STATUS Browser_AppMgr_HandleTrigger(APPMGR_APP_TRIGGER_PARAMS *triggerParams);

extern STATUS Browser_AppMgr_ErrorCode(APPMGR_ApplicationHandle appHandle, APPMGR_APP_ERROR_CODE_PARAMS *errorCodeParams);


/*****************************************************************************
*
* Function Name :   APPMGRRegisterFontEx
* Description   :   Register a font with the application manager. If font is supplied
*                   then data & size are ignored.
*                   Called by the IPG
*
* Parameters    :   IN  : APP_FONT structure . Members are defined below
*                    coreFont         - Pointer to existing CORE_FONT for static fonts
*                    coreFontData     - Pointer to font data
*                    coreFontSize     - Length of font data, for FFS files
*                    fontName         - Font name - ignored for Truedoc
*                    dynamicRegister  - TRUE is font is dynamic (downloaded)
*                    langCharset      - The language charset implemented by this font (e.g. CHARSET_ARABIC)
*                    visibleCharset   - The visible charset used when rendering test in this font (e.g. CHARSET_UNICODE)
*                    pointSize        - Point size the font implements, 0 for scaleable
*                    font_type        - The CORE type of this font
*                    fontStyle        - The fontStyle supported for e.g Bold,Italic etc
*                    fontFamily       - The font Family of the font to search
* Returns       :   OK, ERROR
*
*****************************************************************************/
extern STATUS APPMGRRegisterFontEx (APP_FONT *app_font);

/*****************************************************************************
*
* Function Name :   APPMGRClearInteractiveRunningStatus
*
* Description   :   Method to clear the interactive running status.
*
*                   This method must be called from within interactive application
*                   only
*
* Argumants     :   None
*
* Returns       :   Void
*
*****************************************************************************/
void APPMGRClearInteractiveRunningStatus(void);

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
*                   Sets the user mute status.
*
* Argumants     :   mute_status
*
* Returns       :   VOID
*
*****************************************************************************/
void APPMGRSetUserMuteStatus(BOOLEAN mute_status);

/*****************************************************************************
*
* Function Name :   APPMGRStrDup
*
* Description   :  A version of string duplicate function .
*                       Which uses APIMalloc routine
*
* Argumants     :   Source string to duplicate
*
* Returns       :   Duplicated String , NULL
*****************************************************************************/
UBYTE *APPMGRStrDup (UBYTE *src);

/*****************************************************************************
*
* Function Name :   APPMGR_GetInputResolution
*
* Description   :  WIll be called by Application Engines (VM, Browser)
*                   to get current input resolution.
*
* Argumants     :   Address of variable from caller.
*
* Returns       :   OK on success.
*****************************************************************************/
STATUS APPMGR_GetInputResolution(USHORT* resolution);

/*****************************************************************************
*
* Function Name :   APPMGR_GetCurrentOSDHeight
*
* Description   :  WIll be called by Application Engines (VM, Browser)
*                   to get current osd height.
*
* Argumants     :   Address of variable from caller.
*
* Returns       :   OK on success.
*****************************************************************************/
STATUS APPMGR_GetCurrentOSDHeight(USHORT *height);

/*****************************************************************************
*
* Function Name :   APPMGR_GetCurrentOSDWidth
*
* Description   :  WIll be called by Application Engines (VM, Browser)
*                   to get current osd width.
*
* Argumants     :   Address of variable from caller.
*
* Returns       :   OK on success.
*****************************************************************************/
STATUS APPMGR_GetCurrentOSDWidth(USHORT *width);

#ifdef FEATURE_APPLICATION_SIGNING
/*****************************************************************************
*
* Function Name :  APPMGRIsHashFileValidationRequired
*
* Description   :  To determine hash file configuarion is required or not,If engine
*				   type is ADVANCED_BROWSER then hash file configuration not required,
*				   Advanced Engine (Netfront) is not supporting application signing
*
* Argumants     :   engineType - Engine type ,in which application will launch
*
* Returns       :   TRUE - if hash file configuartion is required
*					FALSE - if hash file configuartion is not required
*****************************************************************************/

BOOLEAN APPMGRIsHashFileValidationRequired (APPMGR_ENGINE_TYPE engineType);
#endif
/*****************************************************************************
*
* Function Name :  	APPMGRIsEngineTypeForUrlAvailable
*
* Description   :  	To check if selected engine type is supported for the
*                   specified URL
*
* Argumants     :  	url - url to be launched
*                   engineType - Engine type ,in which application will launch
*
* Returns       :  	TRUE - if engine type is supported for specified url
*				   	FALSE - if engine type is not supported for specified url
*****************************************************************************/

BOOLEAN APPMGRIsEngineAvailableForURL (UBYTE *url,
                                           APPMGR_ENGINE_TYPE engineType);


/*****************************************************************************
*
* Function Name :  	APPMGRIsEngineAvailableForApp
*
* Description   :  	To check if selected engine type is supported for the
*                   specified Application Type
*
* Argumants     :  	apptype - type of application to be launched
*                   engineType - Engine type ,in which application will launch
*
* Returns       :  	TRUE - if engine type is supported for specified AppType to be launched
*				FALSE - if engine type is not supported for specified AppType to be launched
*****************************************************************************/

BOOLEAN APPMGRIsEngineAvailableForApp(UBYTE apptype,APPMGR_ENGINE_TYPE engineType);



/*****************************************************************************
*
* Function Name :  	APPMGRIsAppLaunchAllowed
*
* Description   :  	To check if a given application can be launched depending on app type, project
*                           config and client config(if any)
*
* Argumants     :  	itvUrl - type of application to be launched
*                   engineType - Engine type ,in which application will launch
*
* Returns       :  	TRUE - if application launch is allowed
*				FALSE - if application launch is not allowed
*****************************************************************************/
BOOLEAN APPMGRIsAppLaunchAllowed(UBYTE* itvUrl, APPMGR_ENGINE_TYPE engineType);

/*****************************************************************************
*
* Function Name :  APPMGRShowLoadingIcon
*
* Description      : 	Shows an animated loading Icon
*
* Argumants       : 	None
*
* Returns           : 	OK - if success
*				ERROR - if animation cannot be displayed
*****************************************************************************/
STATUS APPMGRShowLoadingIcon(void);

/*****************************************************************************
*
* Function Name :  Hide the loading icon
*
* Description      : 	Hide a currently playing loading icon
*
* Argumants       :
*
* Returns           : 	OK - the loading icon has been hidden successfully
*				        ERROR - in case of error
*****************************************************************************/
STATUS APPMGRHideLoadingIcon(void);

/*****************************************************************************
*
* Function Name :   APPMGROFSHandler
* Description   :   OFS Handler for AppManager Module
*
* Parameters    :   nil
*
* Returns       :   OK, ERROR, STATUS_DEFER_DEFAULT
*
*****************************************************************************/
STATUS APPMGROFSHandler(ULONG event, void *payload);

typedef struct {
    BOOLEAN externalEngine; /*will be true if engine used is from outside MW process*/
    union /* The TAG of the iTV engine that executes the URL */
    {
        USHORT appTag;
        APPTAG tag;
    }tag;
    UBYTE *szURL; /* The applications URL */
    UBYTE *appName; /* The name of the application that is required if the application is of type java and URL contains a query string */
    UBYTE   appType;
    UBYTE   engineType;
#ifdef FEATURE_NGBH_SUPPORT
	ULONG appID;
	ULONG providerID;
	UBYTE *extraInfo;
#endif
	LONG    gfx_clnt_hndl; /*needed for MPF support*/
	ULONG appHandle; /* CMAF application Handle */
	USHORT resolution; /* system input resolution while launching the application */
} APP_STACK_ENTRY;

typedef struct _APPMGR_APPLICATION_LAUNCH_INFO
{
    UBYTE    			    *newShowURL;
    APPMGR_ENGINE_TYPE 		engineType;
    UBYTE	    			*nextApplicationName;	/* this is required only for java app */
    UBYTE 					appType;
#ifdef FEATURE_NGBH_SUPPORT
	ULONG appID;
	ULONG providerID;
	UBYTE *extraInfo;
#endif
	ULONG					appHandle; /* CMAF application Handle */

}APPMGR_APPLICATION_LAUNCH_INFO;

STATUS APPMGR_RegisterHotKeyApplication(ULONG key, ULONG appID, ULONG orgID, UBYTE *extraInfo);


STATUS APPMGRUnRegisterFont (APP_FONT *app_font);


#if defined(FEATURE_CMAF) && defined(FEATURE_APPSTORE)

#define APPMGR_MAX_STRING_LENGTH	(256U)      /*!< @brief Maximum length of strings returned by the AEM. This includes the terminating null character. */


/** Illegal handle value for APPMGR_ApplicationHandle.*/
#define APPMGR_OBJECT_ILLEGAL_HANDLE (0xFFFFFFFFU)

 /** brief Illegal handle value for APPMGR_ApplicationParameterHandle.*/
#define APPMGR_PARAMETER_ILLEGAL_HANDLE (0xFFFFFFFFU)

/** Application manager application parameter handle. This is a unique value which identifies individual parameter list.*/
typedef ULONG APPMGR_ApplicationParametersHandle;


/* CMAF request types */
typedef enum _APPMGR_CMAF_Request_Type
{
    APPMGR_CMAF_Launch_Request,
    APPMGR_CMAF_Destroy_Request,
    APPMGR_CMAF_Install_Request,
    APPMGR_CMAF_Uninstall_Request,
    APPMGR_CMAF_Invalid_Request
}APPMGR_CMAF_Request_Type;


/* CMAF RequestReplyData */
typedef struct _APPMGR_Request_Reply_Data
{
ULONG requestId;
APPMGR_ApplicationHandle appHandle;
STATUS status;
}APPMGR_Request_Reply_Data;


/**Application Data object property identifiers.*/
typedef enum APPMGR_Application_DataPropIdTag
{
	APPMGR_Application_DataPropId_UNDEF = 0U, /* Uninitialised */
	APPMGR_Application_DataPropId_Int_ApplicationType = 29U, /**[Int] The application Type  (See AppType in MHC_ACM/appstore/include/appinfo.h)  */
	APPMGR_Application_DataPropId_SystemString_ApplicationBundleUrl = 30U, /**[SystemString] The application CRX URI */
	APPMGR_Application_DataPropId_SystemString_Icon_Path = 2U,
	APPMGR_Application_DataPropId_SystemString_ApplicationName = 28U,
	APPMGR_Application_DataPropId_SystemString_ApplicationVersion = 32U,
	APPMGR_Application_DataPropId_SystemString_RootPath,
	APPMGR_Application_DataPropId_SystemString_StartObject,
	APPMGR_Application_DataPropId_SystemString_BaseURI,
	APPMGR_Application_DataPropId_SystemString_AppDescription,
	APPMGR_Application_DataPropId_Int_DownloadState,
	APPMGR_Application_DataPropId_Int_ProviderID,
	APPMGR_Application_DataPropId_Int_AppID,
	APPMGR_Application_DataPropId_Int_TransportProtocol,
	APPMGR_Application_DataPropId_LAST_VALUE /* Last Value */
}APPMGR_Application_DataPropId;

/** APPMGR application identifier structure. This structure contains provider_id and application_id.
 *  Those two parameters are only being set when engine launches an application.
 */
typedef struct APPMGR_ApplicationRuntimeTag
{
  ApplicationState state;                     /*!< @brief The current state of the application */
  ApplicationVisibility visibility;           /*!< @brief The current visibility state of the application */
  BOOLEAN has_focus;                                     /*!< @brief The current application has focus or not.*/
}APPMGR_ApplicationRuntimeInfo;

/** Application Information structure. This structure provides information about an
 *  application which is currently loaded by an application engine and under the control of the APPMGR. The strings defined
 *  by this structure are null terminated and their length cannot exceed #APPMGR_MAX_STRING_LENGTH.
 */
typedef struct APPMGR_Client_ApplicationInfoTag
{
  APPMGR_ApplicationHandle application_handle;       /*!< @brief The application handle of this application */
  ApplicationInfo *appInfo;
} APPMGR_Client_ApplicationInfo;

typedef struct _APPMGR_CONFIGURE_KEYS_PARAMS
{
    int8_t    *package_id;
    int8_t    *application_id;
    uint32_t  *keys_list;
    uint16_t   keys_count;
}APPMGR_CONFIGURE_KEYS_PARAMS;


/**
* Range of error codes is 0 to 0xFFFF which is same as STATUS.
* API's will continue to have return type as 'STATUS'.
* Success is always 'OK' and general or unknown error is 'ERROR'. Rest of the error codes are listed below:
*/
typedef enum _APPMGR_Client_API_Status
{
	APPMGR_CLIENT_STATUS_INVALIDPARAMS = 1,/*Parameters passed to function are NULL or invalid*/
	APPMGR_CLIENT_STATUS_IPC_ERROR, /*Any error related to IPC communication*/
	APPMGR_CLIENT_STATUS_INVALID_APPSTATE, /*App is not in stopped state,
							 				*App is not yet downloaded*/
	APPMGR_CLIENT_STATUS_INVALID_APPTYPE, /*Contentent type cannot be determined*/

	APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR, /*To indicate internal errors such as
														adding appinfo to list etc.*/
	APPMGR_CLIENT_STATUS_LIST_ACQUIRE_METADATA_ERROR, /*Failed to acquire pait.xml or .crx or manifest.
												Failed to read stored application meta data from flash.
												In case no application was attempted to install, list
												API will return 'OK' status and list size will be '0'.*/
}APPMGR_Client_API_Status;

/*****************************************************************************
*
* Function Name :   APPMGR_CMAF_REQUEST_HANDLER
* Description   :   Call back for notifying CMAF request status to the Application Engines
*
* Parameters    :   IN: request type
*                    IN: application handle
*                   IN: request status
* Returns       :   void
*
*****************************************************************************/
typedef void (*APPMGR_CMAF_REQUEST_HANDLER)(APPMGR_CMAF_Request_Type cmaf_req_type, APPMGR_Request_Reply_Data *reply_data);

/*****************************************************************************
*
* Function Name :   APPMGR_ConfigureKeysRequestListener
* Description   :   Callback for notifying Browser Engine to configure the list of keys
*                   to be passed to Application. Memory for *configure_keys is passed from
*                   VWS, hence after the return of the callbak, it will be released
*                   in VWS context.
*
* Parameters    :   IN: *configure_keys
*
* Returns       :   OK - Request is successful.
*                   ERROR - Request failed.
*
*****************************************************************************/
typedef STATUS (*APPMGR_ConfigureKeysRequestListener)(APPMGR_CONFIGURE_KEYS_PARAMS *configure_keys);
/*****************************************************************************
*
* Function Name :   APPMGR_RegisterConfigureKeysListener
* Description   :   Browser Engine can register a callback to receive configure
*                   keys request notification from APPMGR.
*
* Parameters    :   IN: listener callback
*
* Returns       :   OK - Request is successful.
*                   ERROR - Request failed.
*
*****************************************************************************/
STATUS APPMGR_RegisterConfigureKeysListener(APPMGR_ConfigureKeysRequestListener listener);
/*****************************************************************************
*
* Function Name :   APPMGR_UnRegisterConfigureKeysListener
* Description   :   Browser Engine can UnRegister the callback which is used to
*                   receive configure keys request notification from APPMGR.
*
* Parameters    :   IN: listener callback
*
* Returns       :   OK - Request is successful.
*                   ERROR - Request failed.
*
*****************************************************************************/
STATUS APPMGR_UnRegisterConfigureKeysListener(void);
/*****************************************************************************
*
* Function Name :   APPMGR_HandleConfigureKeysRequest
* Description   :   VWS service provider forwards the configure keys request to APPMGR
*                   along with application info and keys list.
*
* Parameters    :   IN: *configure_keys - appinfo and keys list
*
* Returns       :   OK - Request is successful.
*                   ERROR - Request failed.
*
*****************************************************************************/
STATUS APPMGR_HandleConfigureKeysRequest(APPMGR_CONFIGURE_KEYS_PARAMS *configure_keys);



/*****************************************************************************
*
* Function Name :   APPMGR_Client_RegisterCMAFRequestHandler
* Description   :   Registers Application cmaf request Handler
*
* Parameters    :   IN: appTag & handler
*
* Returns       :   void
*
*****************************************************************************/
void APPMGR_Client_RegisterCMAFRequestHandler(_in_ APP_TAG appTag,
                                                 _in_ APPMGR_CMAF_REQUEST_HANDLER handler);


/*****************************************************************************
*
* Function Name :   APPMGR_Client_AppInstall
* Description   :   Downloads and installs an application archive file.
*			  If creation is successful, application handle is notified to registered
*			  request handler along with the requestID.
*
* Parameters    :   IN  : requestId - this request id is given back to caller in async response.
					params - application type and url of the .crx archive file.
* Returns       :   OK - Request is successful.
*				     Application install status is notified via regestered callback function.
*
*			    APPMGR_CLIENT_STATUS_INVALIDPARAMS - params is invalid
*
*			    APPMGR_CLIENT_STATUS_IPC_ERROR - IPC request error.
*			    ERROR - malloc failure; OR
*					    system string read failure.
*****************************************************************************/
STATUS APPMGR_Client_AppInstall(ULONG requestId, APPMGR_ApplicationParametersHandle params);

/*****************************************************************************
*
* Function Name :   APPMGR_Client_AppUninstall
* Description   :   Un-installs the passed application handle.
*
* Parameters    :   IN  : requestId - this request id is given back to caller in async response.
*					app_handle - valid handle to APPMGR_ApplicationParametersHandle.
*
* Returns       :   OK - Request is successful.
*				     Application un-install status is notified via regestered callback function.
*
*			    APPMGR_CLIENT_STATUS_INVALIDPARAMS - app_handle is invalid
*
*			    APPMGR_CLIENT_STATUS_IPC_ERROR - IPC request error.
*
*			    ERROR - malloc failure; OR
*					    system string read failure.
*****************************************************************************/
STATUS APPMGR_Client_AppUninstall (ULONG requestId, APPMGR_ApplicationHandle app_handle);

/*****************************************************************************
*
* Function Name :   APPMGR_Client_AppList
* Description   :   Fills the passed  APPMGR_ApplicationHandle array with the 'nb_applications'
*				number of APPMGR_ApplicationHandle's. 'nb_applications' is updated with
*				actual app handles count. So, when there are no installed applications,
*				'nb_applications' will be updated to '0'.
*
* Parameters    :   IN  : application_array - valid APPMGR_ApplicationHandle array.
*				IN  : nb_applications - required number of application handles.
*					nb_applications <= application_array size.
* Returns       :
*			    OK  - list is empty; OR app handles are retrieved.
*			    APPMGR_CLIENT_STATUS_INVALIDPARAMS - passed arguments are NULL; OR request for 0 handles.
*			    ERROR - unknown error
*			    APPMGR_CLIENT_STATUS_LIST_AQUIRE_METADATA_ERROR - last action on list.
*
*****************************************************************************/
STATUS APPMGR_Client_AppList(APPMGR_ApplicationHandle *application_array, ULONG *nb_applications);

/*****************************************************************************
*
* Function Name :   APPMGR_Client_AppLaunch
* Description   :   APPMGR client API for Launching Application using Handle
*
* Parameters    :   IN : requestId - unique id for the request
*                          IN  : appHandle - Installed application handle.
* Returns       :
*			    OK - RPC request is successful (only in multi-process environment); OR
*			            Passed handle is valid, launchable and APPMGR has initiated launch sequence.
*			            Actual launch status will be notified via registered callback function.
*
*			    APPMGR_CLIENT_STATUS_INVALIDPARAMS - appHandle is invalid.
*			    APPMGR_CLIENT_STATUS_INVALID_APPSTATE - App is not in stopped state
*													      App is not yet downloaded
*			    APPMGR_CLIENT_STATUS_INVALID_APPTYPE - Contentent type cannot be determined
*
*			    APPMGR_CLIENT_STATUS_IPC_ERROR - IPC request error.
*												 (only in multi-process environment)
*			    APPMGR_CLIENT_STATUS_INTERNAL_OPERATIONAL_ERROR -
*						internal errors such as: application stack is full; OR
*						could not find currently launched app
*
*			    ERROR - unknown error
*****************************************************************************/
STATUS APPMGR_Client_AppLaunch (ULONG requestId, ULONG appHandle);

/*****************************************************************************
*
* Function Name :   APPMGR_Client_AppDestroy
* Description   :   APPMGR client API for Destroying Application using Handle
*
* Parameters    :   IN : requestId - unique id for the request
*                          IN  : appHandle - Application handle.
* Returns       :
*			    OK - RPC request is successful (only in multi-process environment); OR
*			            Passed handle is valid, running and APPMGR has initiated hide sequence.
*			            Actual destroy status will be notified via registered callback function.
*
*			    APPMGR_CLIENT_STATUS_IPC_ERROR - IPC request error.
*												 (only in multi-process environment)
*			    ERROR - app is not in running state
*
*****************************************************************************/
STATUS APPMGR_Client_AppDestroy (ULONG requestId, ULONG appHandle);

/*****************************************************************************
*
* Function Name :   APPMGR_Client_AppHideView
* Description   :   APPMGR client API to Hide the current application visible
*                   This API is an ASYNC RPC
*
* Parameters    :   IN  : appHandle - Application handle.
* Returns       :
*			    OK - RPC request is successful.
*
*			    ERROR - IPC request failed.
*
*****************************************************************************/
STATUS APPMGR_Client_AppHideView( ULONG appHandle );

/*****************************************************************************
*
* Function Name :   APPMGR_Client_AppParamCreate
* Description   :   creates a new APPMGR_ApplicationParametersHandle,
*			which can then be used to set parameters for use in 'APPMGR_Client_AppInstall' API.
*
* Parameters    :   IN  : handle - empty APPMGR_ApplicationParametersHandle pointer.
*                   OUT : * handle - newly created application parameters handle.
* Returns       :   OK if application parameter handle was created successfuly, ERROR otherwise.
*
*****************************************************************************/
STATUS APPMGR_Client_AppParamCreate(APPMGR_ApplicationParametersHandle* handle);


/*****************************************************************************
*
* Function Name :   APPMGR_Client_AppParamDelete
* Description   :   destroys application parameter handle.
*
* Parameters    :   IN  : param - APPMGR_ApplicationParametersHandle.
* Returns       :   OK if param is destroyed successful, ERROR otherwise.
*
*****************************************************************************/
STATUS APPMGR_Client_AppParamDelete(APPMGR_ApplicationParametersHandle param);


/*****************************************************************************
*
* Function Name :   APPMGR_Client_AppSetStringProperty
* Description   :   sets the passed string handle to the passed application paramter.
*
* Parameters    :   IN  : param - valid handle to APPMGR_ApplicationParametersHandle.
*				IN  : propId - valid APPMGR_Application_DataPropId.
*				IN  : property - SYSTEMSTRING_Handle value to be set to the param handle.
* Returns       :   OK if parameter property is updated successfuly, ERROR otherwise.
*
*****************************************************************************/
STATUS APPMGR_Client_AppSetStringProperty(APPMGR_ApplicationParametersHandle param,
                                                              APPMGR_Application_DataPropId propId,
                                                              SYSTEMSTRING_Handle property);

/*****************************************************************************
*
* Function Name :   APPMGR_Client_AppSetIntegerProperty
* Description   :   sets the passed int property to the passed application paramter's handle
*
* Parameters    :   IN  : param - valid handle to APPMGR_ApplicationParametersHandle.
*				IN  : propId - valid APPMGR_Application_DataPropId.
*				IN  : property - int value to be set to the param handle.
* Returns       :   OK if parameter property is updated successfuly, ERROR otherwise.
*
*****************************************************************************/
STATUS APPMGR_Client_AppSetIntegerProperty(APPMGR_ApplicationParametersHandle param,
                                                               APPMGR_Application_DataPropId propId,
                                                               LONG property);

/*****************************************************************************
*
* Function Name :   APPMGR_Client_AppGetStringProperty
* Description      :   Get a particular string property value of an application.
*
* Parameters     :   IN  : application_handle - valid APPMGR_ApplicationHandle.
*				IN   : propId - Property that needs to be retrieved.
*				Out : StringHandle - The string handle will be copied to this address.
* 				The returned handle is a cloned one of the APPMGR internal handle,
*				so it is the caller responsibility to free the corresponding memory
* Returns          :  	OK - stringHandle is filled with requested property (can be NULL).
*
*				APPMGR_CLIENT_STATUS_INVALIDPARAMS - application_handle is invalid; OR
*													    StringHandle is NULL; OR
*													    propId is unknown.
*				ERROR - System string could not be created.
*
*****************************************************************************/
STATUS APPMGR_Client_AppGetStringProperty(APPMGR_ApplicationHandle application_handle,
                                                    APPMGR_Application_DataPropId propId, SYSTEMSTRING_Handle* stringHandle);

/*****************************************************************************
*
* Function Name :   APPMGR_Client_AppGetRuntimeInfo
* Description      :   Returns the application information of a specified application, to allow
*				the caller to see any property of the application.
*
* Parameters     :   IN  : application_handle - valid APPMGR_ApplicationHandle.
*				Out: application_info - A pointer to an APPMGR_Client_ApplicationInfo.
*     				The caller of this function is responsible for freeing the memory
*				pointed to by this pointer.
* Returns          :  	OK - retrieved runtime-info for requested handle.
*
*				APPMGR_CLIENT_STATUS_INVALIDPARAMS - application_handle is invalid; OR
*													    application_info is NULL.
*
*			       APPMGR_CLIENT_STATUS_IPC_ERROR - IPC request error.
*												 (only in multi-process environment)
*
*****************************************************************************/
STATUS APPMGR_Client_AppGetRuntimeInfo(APPMGR_ApplicationHandle application_handle,
																	APPMGR_ApplicationRuntimeInfo*  application_info);
/*****************************************************************************
*
* Function Name :   APPMGR_Client_AppGetIntProperty
* Description      :   Get a particular numeric property value of an application.
*
* Parameters     :   IN  : application_handle - valid APPMGR_ApplicationHandle.
*				IN   : propId - Property that needs to be retrieved.
*				Out : value - updated with the number property.
* Returns          :  	OK - value is filled with requested property.
*
*				APPMGR_CLIENT_STATUS_INVALIDPARAMS - application_handle is invalid; OR
*													    value is NULL; OR
*													    propId is unknown.
*
*****************************************************************************/
STATUS APPMGR_Client_AppGetIntProperty(APPMGR_ApplicationHandle application_handle,
                                                    APPMGR_Application_DataPropId propId, uint32_t* value);

/*****************************************************************************
*
* Function Name :   APPMGR_Client_AppGetPrivateData
* Description      :   Get a particular string property value from an application's
*				private data.
*
* Parameters     :   IN  : application_handle - valid APPMGR_ApplicationHandle.
*				IN   : primaryKey - Identifies the list of private data from
*						which value is required.
*				IN   : secondaryKey - key for which value is required.
*				Out : stringHandle - The string handle will be copied to this address.
* 				The returned handle is a cloned one of the APPMGR internal handle,
*				so it is the caller responsibility to free the corresponding memory
* Returns          :  	OK - stringHandle is filled with requested property.
*
*				APPMGR_CLIENT_STATUS_INVALIDPARAMS - application_handle is invalid; OR
*													    primaryKey is NULL or invalid; OR
*													    secondaryKey is NULL or invalid; OR
*													    stringHandle is NULL; OR
*				ERROR - System string could not be created; OR
*						app does not have private data
*
*****************************************************************************/
STATUS APPMGR_Client_AppGetPrivateData(APPMGR_ApplicationHandle application_handle,
                                                    SYSTEMSTRING_Handle primaryKey,
                                                    SYSTEMSTRING_Handle secondaryKey,
                                                    SYSTEMSTRING_Handle* stringHandle);

/*****************************************************************************
*
* Function Name :   APPMGR_Client_AppGetPrimaryKeyCount
* Description      :   Get number of primary keys in the private data of a
*                    given application.
*
* Parameters     :   IN  : application_handle - valid APPMGR_ApplicationHandle.
*				Out : *count - updated with number of primary keys.
* Returns          :  	OK - private data count retrieved (can be 0).
*
*				APPMGR_CLIENT_STATUS_INVALIDPARAMS - application_handle is invalid; OR
*													    count is NULL; OR
*
*****************************************************************************/
STATUS APPMGR_Client_AppGetPrimaryKeyCount(APPMGR_ApplicationHandle application_handle, ULONG *count);

/*****************************************************************************
*
* Function Name :   APPMGR_Client_AppGetAllPrimaryKeys
* Description      :   Fills the passed array with 'count' number of primary
*                    key string handles for the given application.
*
* Parameters     :   IN  : application_handle - valid APPMGR_ApplicationHandle.
*				     IN  : *primaryKeys_array - valid array of size 'count'.
*				     IN  : count - value obtained from API
*                          'APPMGR_Client_AppGetPrimaryKeyCount'.
*				Out : *primaryKeys_array - filled with primary key string handles.
* Returns          :  	OK - primaryKeys_array is filled with available primary keys for app.
*
*				APPMGR_CLIENT_STATUS_INVALIDPARAMS - application_handle is invalid; OR
*													    count is 0; OR
*													    primaryKeys_array is NULL; OR
*				ERROR - System string could not be created; OR
*						app does not have private data; OR
*
*****************************************************************************/
STATUS APPMGR_Client_AppGetAllPrimaryKeys(APPMGR_ApplicationHandle application_handle,
													SYSTEMSTRING_Handle *primaryKeys_array, ULONG count);

/*****************************************************************************
*
* Function Name :   APPMGR_Client_AppGetSecondaryKeyCount
* Description      :   Get number of secondary keys in the private data of a
*                    given application for a particular primary key.
*
* Parameters     :   IN  : application_handle - valid APPMGR_ApplicationHandle.
*				     IN  : primaryKey - primary key for which secondary key
*						count is required.
*				Out : *count - updated with number of secondary keys.
* Returns          :  	OK - secondary key count retrieved (can be 0).
*
*				APPMGR_CLIENT_STATUS_INVALIDPARAMS - application_handle is invalid; OR
*													    count is NULL; OR
*													    primaryKey is NULL; OR
*
*				ERROR - System string could not be created; OR
*						app does not have requested private data.
*****************************************************************************/
STATUS APPMGR_Client_AppGetSecondaryKeyCount(APPMGR_ApplicationHandle application_handle,
														SYSTEMSTRING_Handle primaryKey, ULONG *count);

/*****************************************************************************
*
* Function Name :   APPMGR_Client_AppGetAllSecondaryKeys
* Description      :   Fills the passed array with 'count' number of secondary
*                    key and value string handles for the given primary key
*                    of an application.
*
* Parameters     :   IN  : application_handle - valid APPMGR_ApplicationHandle.
*				     IN  : primaryKey - primary key for which details are required.
*				     IN  : *secondaryKeys_array - valid array of size 'count'.
*				     IN  : *values_array - valid array of size 'count'.
*				     IN  : count - value obtained from API
*                          'APPMGR_Client_AppGetSecondaryKeyCount'.
*				Out : *primaryKeys_array - filled with secondary key string handles.
*				Out : *values_array - filled with corresponding value string handles.
* Returns          :  	OK - secondaryKeys_array is filled with requested keys for app.
*
*				APPMGR_CLIENT_STATUS_INVALIDPARAMS - application_handle is invalid; OR
*													    count is 0; OR
*													    primaryKey is NULL or invalid; OR
*													    secondaryKeys_array is NULL; OR
*													    values_array is NULL;
*				ERROR - System string could not be created; OR
*						app does not have private data; OR
*
*****************************************************************************/
STATUS APPMGR_Client_AppGetAllSecondaryKeys(APPMGR_ApplicationHandle application_handle,
 SYSTEMSTRING_Handle primaryKey, SYSTEMSTRING_Handle *secondaryKeys_array, SYSTEMSTRING_Handle *values_array,
 ULONG count);

STATUS APPMGR_Internal_AppInstall(uint8_t *url, ULONG requestId );
STATUS APPMGR_Internal_AppUninstall(ULONG appHandle, ULONG requestId);

/*****************************************************************************
 * *
 * * Function Name 	: APPMGRGetNumberOfFreeSlotsInEventQueue
 * * Description 	: Returns the number of free slots in the priority event queue
 * *
 * * Parameters		: Out : n - Number of free slots.
 * * Returns            :  OK - if successful or ERROR otherwise
 * *
 * *****************************************************************************/
STATUS APPMGRGetNumberOfFreeSlotsInEventQueue(ULONG *n);

/*****************************************************************************
 * *
 * * Function Name 	: APPMGR_IsJSONFileFormat
 * * Description 	: 	Checkif passed URL file extension is .json
 * *
 * * Parameters		: in : url - File URL to check.
 * * Returns            :  TRUE - if JSON,FALSE otherwise
 * *
 * *****************************************************************************/
BOOLEAN APPMGR_IsJSONFileFormat(_in_ UBYTE* url);

#endif /* FEATURE_CMAF && FEATURE_APPSTORE */

#ifdef ITV_EXCLUSIVE_FONT
STATUS APPMGRRemoveStaticFont(UBYTE *name);
STATUS APPMGRAddStaticFont (CLIENT_FONT_EX *client_font);
#endif /* ITV_EXCLUSIVE_FONT */

#endif



