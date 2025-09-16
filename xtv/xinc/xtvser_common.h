/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: XTV services common include file

  ===========================================================================
  VSS file:    $Workfile: XTVSer_common.h $    $Revision: 11 $
  VSS last change:    $Author: Dkharito $    $Date: 7/20/04 3:45p $    $Modtime: 7/20/04 3:40p $

\*****************************************************************************/

#ifndef _XTVSER_COMMON_H_
#define _XTVSER_COMMON_H_

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h" /* XTV common types visible for 3rd parties */
#include "tv_core.h" /* XTV common types defined by the middleware vendor */

#include "xdebug.h" /* XTV common debug library */
#include "xtv_version.h"
#include "x37_xdevman.h"   
    

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* check that we compile with all the necessary definitions */
#ifndef SKIT_EPG_BRIDGE_COMPILATION

#if ! defined (XTVSER_CONFIG_PROJECT_NAME)
#error "XTVSER_CONFIG_PROJECT_NAME not defined"
#endif
#if ! defined (XTVSER_CONFIG_MW_NAME)
#error "XTVSER_CONFIG_MW_NAME not defined"
#endif
#if ! defined (XTVSER_CONFIG_PLATFORM_NAME)
#error "XTVSER_CONFIG_PLATFORM_NAME not defined"
#endif
#if ! defined (XTVSER_CONFIG_CPU_NAME)
#error "XTVSER_CONFIG_CPU_NAME not defined"
#endif
#if ! defined (XTVSER_CONFIG_CPU_BIG_ENDIAN) && ! defined(XTVSER_CONFIG_CPU_LITTLE_ENDIAN)
#error "XTVSER_CONFIG_CPU_BIG/LITTLE_ENDIAN not defined"
#endif

#endif /* SKIT_EPG_BRIDGE_COMPILATION */

/*****************************************************************************\
  \PCDB Definitions
\*****************************************************************************/

#ifndef XTVSER_FEATURE_PCDB 
#define PCDB_MAX_SESSIONS (0)

#else

#ifdef MW_SERVICES_GSA_MAX_SEARCH_SESSIONS
#define PCDB_GSA_MAX_SEARCH_SESSIONS    (MW_SERVICES_GSA_MAX_SEARCH_SESSIONS)
#else
#define PCDB_GSA_MAX_SEARCH_SESSIONS    (0U) 
#endif /* MW_SERVICES_GSA_MAX_SEARCH_SESSIONS */

#ifdef MW_SERVICES_GSA_MAX_AC_SESSIONS
#define PCDB_GSA_MAX_AUTOCOMP_SESSIONS  (MW_SERVICES_GSA_MAX_AC_SESSIONS)
#else
#define PCDB_GSA_MAX_AUTOCOMP_SESSIONS  (0U) 
#endif /* MW_SERVICES_GSA_MAX_AC_SESSIONS */

#ifdef MW_SERVICES_MRDVR_MAX_SERVER_SESSIONS
#define PCDB_MRDVR_MAX_SESSIONS  (MW_SERVICES_MRDVR_MAX_SERVER_SESSIONS)
#else 
#define PCDB_MRDVR_MAX_SESSIONS  (0U)
#endif  /*MW_SERVICES_MRDVR_MAX_SERVER_SESSIONS*/

#ifdef MW_SERVICES_CD_MAX_SERVER_SESSIONS 
#define PCDB_CD_MAX_SESSIONS     (MW_SERVICES_CD_MAX_SERVER_SESSIONS)
#else 
#define PCDB_CD_MAX_SESSIONS     (0U)
#endif  /*MW_SERVICES_CD_MAX_SERVER_SESSIONS*/

#define PCDB_GSA_MAX_SESSIONS (PCDB_GSA_MAX_SEARCH_SESSIONS  +\
                               PCDB_GSA_MAX_AUTOCOMP_SESSIONS)

#define PCDB_UMS_MAX_SESSIONS (PCDB_MRDVR_MAX_SESSIONS +\
                               PCDB_CD_MAX_SESSIONS)

#define PCDB_MAX_SESSIONS (PCDB_GSA_MAX_SESSIONS   +\
                           PCDB_UMS_MAX_SESSIONS)  

#endif
    
/*****************************************************************************/
/* XTV version numbers */

#define XTV_CP058_VERSION_NUMBER					0
#define XTV_CP065_MAN_REC_VERSION_NUMBER			1
#define XTV_RB_VERSION_NUMBER 						2
#define XTV_SL_NO_DST_VERSION_NUMBER				3
#define XTV_SL_VERSION_NUMBER						4
#define XTV_2SR_NO_DST_VERSION_NUMBER				5
#define XTV_NO_DST_VERSION_NUMBER					XTV_2SR_NO_DST_VERSION_NUMBER
#define XTV_2SR_VERSION_NUMBER						6
#define XTV_PHASE4_VERSION_NUMBER					7
#define XTV_HD_VERSION_NUMBER						8
#define XTV_HPF1_VERSION_NUMBER						9
#define XTV_PVOD_VERSION_NUMBER						11
#define XTV_ORCHID_VERSION_NUMBER					12
#define XTV_IP_VOD_VERSION_NUMBER					13

#ifdef XTVSER_CONFIG_PROJECT_MOR
/* MOR versions */ 
#define XTV_CATALOG_VERSION_MOR_PRIORITY_UPDATE		14
#define XTV_CATALOG_VERSION_MOR_NEW_STATUSES    	15
#define XTV_CATALOG_VERSION_MOR_EXTERNAL_DISK       16
#define XTV_CATALOG_VERSION_MOR_EPG_FLAG_UPDATE       17
#define XTV_CATALOG_VERSION_MOR_OECM_URL_UPDATE       18
#define XTV_CATALOG_VERSION_MOR_XPUSH_NOTIFY_UPDATE   19
#define XTV_CATALOG_VERSION_MOR_OPPV_OPCODE_UPDATE   20
#define XTV_CATALOG_VERSION_MOR_EVENT_BODY_ST_TIME   21
#define XTV_CATALOG_VERSION_MOR_OFFSET_START_TIME   22
#define XTV_CATALOG_VERSION_THUMBNAIL_EXISTS_UPDATE	23
#define XTV_CATALOG_VERSION_COMPDEVICE_MRDVR_BROADCASTSTARTTIME  24
#define XTV_CATALOG_VERSION_MRDVR_SERVERPLAYBACK 25
#define XTV_CATALOG_BDL_PROPERTIES_UPDATE	26
#define XTV_CATALOG_VERSION_MRDVR_CLIENTPLAYPOSITION 27
#define XTV_CATALOG_VERSION_MRDVR_HEPVIEWED 28
#define XTV_CATALOG_VERSION_RECORD_PLAY_DESCRIPTOR 29
#define XTV_CATALOG_VERSION_CONTENT_ID    30
#define XTV_CATALOG_VERSION_PDL_DURATION_FLAG 31
#define XTV_CATALOG_VERSION_XTAG  32
#define XTV_CATALOG_VERSION_EVENT_RENAMED 33
#define XTV_CATALOG_VERSION_EHDD 34
#define XTV_CATALOG_VERSION_EVENT_METADATA 35
#define XTV_CATALOG_VERSION_PLAYBACK_RECOMMENDED 36
#define XTV_CATALOG_VERSION_PDL_CONTENT_GROUP_ID 37
#define XTV_CATALOG_VERSION_DRM_LICENSE 38
#define XTV_CATALOG_VERSION_FILE_NAME_LENGTH_UPDATE 39
#define XTV_CATALOG_VERSION_EST_SUPPORT 40
#define XTV_CATALOG_VERSION_CONTENT_ENCRYPTION_TYPE 41
#define XTV_CATALOG_VERSION_CONTENT_INSTANCE_ID 42
#define XTV_CATALOG_VERSION_UPDATE_PT_EXPIRY_TIME 43
#define XTV_CATALOG_VERSION_UPDATE_PT_GUARD_TIME 44
#define XTV_CATALOG_VERSION_PROFILE_EXTENSION 45
#define XTV_CATALOG_VERSION_PARENT_GROUP_PROPERTY_SUPPORT 46
#define XTV_CATALOG_VERSION_EST_OFFER 47
#define XTV_CATALOG_VERSION_NW_QOUTA_REDUCE 48
#define XTV_CATALOG_VERSION_CONTENT_SKIP_OFFSETS 49
#define XTV_CATALOG_VERSION_ARCHIVE_CONTENT 50
#define XTV_CATALOG_VERSION_ADSMART 51

#endif /* MOR */

#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS
/* SKY PLUS versions */ 
#define XTV_CATALOG_VERSION_SKY_PLUS_PR7				14
#define XTV_CATALOG_VERSION_SKY_PLUS_ORCHID_1_55        15
#define XTV_CATALOG_VERSION_SKY_PLUS_NEW_STATUSES       16
#endif /* SkyPlus */

#ifdef XTVSER_CONFIG_PROJECT_FOXTEL
/* FOXTEL versions */
#define XTV_CATALOG_VERSION_FOXTEL_IQ2_POST_LAUNCH      15
#define XTV_CATALOG_VERSION_FOXTEL_AMS_NEW_STATUSES     16
#define XTV_CATALOG_VERSION_FOXTEL_PDL     17
#endif /* Foxtel */

/* the current build version number - one of the above */
/* TODO move this define to makefile - see CQ 132699 */

#ifdef XTVSER_CONFIG_PROJECT_MOR
/* MOR Project Version Number */
#define XTV_VERSION_NUMBER              XTV_CATALOG_VERSION_ADSMART
/* This is a kludge, to separate XTV_VERSION_NUMBER values for different Foxtel/SNT platforms */
	/* will be fixed up in post-launch */
#elif defined XTVSER_CONFIG_PROJECT_FOXTEL && defined XTVSER_CONFIG_OPENTV_CORE11
/* Foxtel Project Version Number for Delivery A*/
#define XTV_VERSION_NUMBER                          XTV_ORCHID_VERSION_NUMBER
#elif defined XTVSER_CONFIG_PROJECT_FOXTEL && defined XTVSER_CONFIG_OPENTV_CORE20
/* Foxtel Project Version Number for Delivery B*/
#define XTV_VERSION_NUMBER                          XTV_CATALOG_VERSION_FOXTEL_PDL
#else		
/* Default Version (SKY) */
#define XTV_VERSION_NUMBER							XTV_CATALOG_VERSION_SKY_PLUS_NEW_STATUSES
#endif


/*****************************************************************************/

/*#define XASSERT		XDEBUG_ASSERT*/

/* find number of elements of an array */
#define XELEMENTS(a)         (sizeof(a)/sizeof(*(a)))

#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
#define XMALLOC_RCM_MEMORY_CONFG  0x7D000  /* 500 K B */
#define XMALLOC_PVR_MEMORY_CONFG   0x4B000 /* 300 KB */
#endif

/*****************************************************************************/
/* more XTV common types */

#define BIT_SET(y, mask)	( y |=  (mask) )
#define BIT_CLEAR(y, mask)	( y &= ~(mask) )
#define BIT_FLIP(y, mask)	( y ^=  (mask) )
#define BIT_IS_SET(y, mask) ( (y & mask) != 0 )

/* XTV services message */

#ifdef ENABLE_LP64_SUPPORT
typedef struct  XMESSAGE_INFO_ 
{
 XCHAR c[8];
 XSHORT s[4];
 XLONG l[2];
 void*   vfp[2];
}XMESSAGE_INFO;

#else
union XMESSAGE_INFO_ 
{
 XCHAR c[8];
 XSHORT s[4];
 XLONG l[2];
 void*   vfp[2];
};
typedef union XMESSAGE_INFO_ XMESSAGE_INFO;

#endif



typedef struct XMSG_
{
	XUSHORT	msg_class;
	XUSHORT	type;
	XMESSAGE_INFO	info;
} XMSG;

#define XCLASS msg_class
#define XTYPE  type

#define XTVSER_MSG_CLASS       256 /* XTV services message class */

#define XNOTIFY_TYPE_PSC_RANGE_START  0x7001
#define XNOTIFY_TYPE_PSC_RANGE_END  0x7200

#define XNOTIFY_TYPE_OCP_RANGE_START  0x7201
#define XNOTIFY_TYPE_OCP_RANGE_END  0x7600

#define XNOTIFY_TYPE_RCM_RANGE_START  0x7601
#define XNOTIFY_TYPE_RCM_RANGE_END  0x7700

#define XNOTIFY_TYPE_XUTILS_RANGE_START  0x7701
#define XNOTIFY_TYPE_XUTILS_RANGE_END  0x7800

#define XNOTIFY_TYPE_XTV_PROJECT_RANGE_START  0x7801
#define XNOTIFY_TYPE_XTV_PROJECT_RANGE_END  0x7900

#define XNOTIFY_TYPE_IMPEXP_RANGE_START  0x7901
#define XNOTIFY_TYPE_IMPEXP_RANGE_END  0x8000

#define XNOTIFY_TYPE_eHDDMGR_RANGE_START 0x8001
#define XNOTIFY_TYPE_eHDDMGR_RANGE_END 0x8900

/* recording event states */
typedef enum RECORD_STATE_ {
	E_RECORD_STATE_UNDEF = 0,

	E_RECORD_STATE_PRE_TUNE,
	E_RECORD_STATE_SGT,
	E_RECORD_STATE_SREX,
	E_RECORD_STATE_BODY,
	E_RECORD_STATE_EREX,
	E_RECORD_STATE_EGT,
	E_RECORD_STATE_PAST_EGT,
	E_RECORD_STATE_STOPPING,
	E_RECORD_STATE_STOPPED,

	E_RECORD_STATE_LAST /* enum last value */
} RECORD_STATE;

/*****************************************************************************/
/* XTV common messages payload fields */

/* Note: >>>??? we should not have XTV common messages - each component has to define internal. Dany K. */

/* PVR messages */
#define PVR_MSG_PROGRAM_ID		info.l[0]
#define PVR_MSG_CONNECTION_ID	info.l[0]
#define PVR_MSG_SHORT_CONNECTION_ID info.s[0]
#define PVR_MSG_REASON			info.l[1]
#define PVR_MSG_SHORT_REASON        info.s[1]
/*for speed and offset position*/
#define PVR_MSG_SPEED			info.l[1]
#define PVR_MSG_OFFSET			info.l[1]

/* catalog messages */
#define CATALOG_MSG_PROGRAM_ID		info.l[0]
#define CATALOG_MSG_STATUS			info.l[1]

/* conflict messages */
#define CONFLICT_MSG_PROGRAM_ID		info.l[0]
#define CONFLICT_MSG_INTERACTIVE    info.s[2]

/*****************************************************************************/
/* XTV common steps definitions - used for flagging initialization / termination steps for
 tracking errors. */

#define XTV_STEP_NONE	0
#define XTV_STEP_XMW_STEP_RANGE_START	(0x01)
#define XTV_STEP_XMW_STEP_RANGE_END		(0xFF)

/*****************************************************************************/
/* DVB definitions section */

/* service & event references */

/* Note: >>>??? these should be moved to CorePorting after EPG bridge uses new XT-T037 API. Dany K. */

typedef XUSHORT                  NETWORK_ID;
typedef XUSHORT                  SERVICE_ID;
typedef XUSHORT		        	 TRANSPORT_ID;
typedef XUSHORT                  XEVENT_ID;

typedef struct _XSERVICE_REF {
	NETWORK_ID network_id;
	TRANSPORT_ID transport_id;
	SERVICE_ID service_id;
}XSERVICE_REF;

typedef struct _XEVENT_REF {
	XSERVICE_REF service_ref;
	XEVENT_ID event_id;
} XEVENT_REF;


/*****************************************************************************/
/* XSI  definitions section */

/* service & event references */

/* Note: >>>??? these should be moved to CorePorting after EPG bridge uses new XT-T037 API. Dany K. */

typedef struct _XSI_SERVICE_REF {
	XUSHORT channel_key;
	XUSHORT svl_id;
} XSI_SERVICE_REF;

typedef struct _XSI_EVENT_REF{
	XSI_SERVICE_REF service_ref;
	XEVENT_ID event_id;
} XSI_EVENT_REF;


/*****************************************************************************/

/* language descriptor */
/* Note: >>>??? this should move to xsetup.c after EPG bridge uses new XT-T037 API. Dany K. */

typedef struct _XLANG {
	XULONG  code;
	XUCHAR  name [3];
} XLANG;


/* CA stream reference */
typedef struct _XSTREAM_REF {
    XULONG stream_type;
    XULONG stream_number;
} XSTREAM_REF;


/******************************************************************************/
/* DVR-Lite new types, used in the new API: <comp-name>_EnterMode, which is called by Xinit 
	and implemented by the different XTV components.
*/

/** @brief system-modes */
typedef enum _XSYSTEM_MODE 
{
    E_XMODE_UNDEF = 0, 	/*!< @brief Undefined value*/

	E_XMODE_LIVE = 0x01,	/*!< @brief Live-viewing mode. */

	E_XMODE_PVR = 0x02,		/*!< @brief PVR mode - PVR functionality is enabled. */

	E_XMODE_PDL = 0x04,		/*!< @brief PDL mode - PDL functionality is enabled. */

	E_XMODE_DB = 0x08		/*!< @brief DB mode – DB is available. */

    
} XSYSTEM_MODE;

/** @brief Bitwise OR of the #XSYSTEM_MODE values */
typedef XULONG XSYSTEM_MODE_BITMASK;

/* XTV current supported modes */ 
#define SYSTEM_MODE_LIVE_ONLY        	((XSYSTEM_MODE)E_XMODE_LIVE)
#define SYSTEM_MODE_FULL_PVR         	(((XSYSTEM_MODE)E_XMODE_LIVE) | ((XSYSTEM_MODE)E_XMODE_PVR) | ((XSYSTEM_MODE)E_XMODE_PDL) | ((XSYSTEM_MODE)E_XMODE_DB))
#define SYSTEM_MODE_LIVE_AND_DB 		(((XSYSTEM_MODE)E_XMODE_LIVE) | ((XSYSTEM_MODE)E_XMODE_DB))


/** @brief system-mode actions */
typedef enum _XSYSTEM_MODE_ACTION
{
    E_XMODE_ACTION_UNDEF = 0, 	/*!< @brief Undefined action*/

	E_XMODE_ACTION_PREPARE,		/*!< @brief Initialization and preparation of the required mode */

	E_XMODE_ACTION_RUN,			/*!< @brief Activation of the required mode */

    E_XMODE_ACTION_LAST 		/*!< @brief Dummy last value. */
} XSYSTEM_MODE_ACTION;

/**  @brief Xinit Callback function is called by each XTV component when EnterMode operation is completed {ASYNC}
  *
  *  @param[in] required_mode	The mode that was specified by Xinit in the last EnterMode call. 
  *  @param[in] mode_status		The status of the EnterMode operation.
  *  @param[in] compTag			The compTag that was specified by Xinit in the last EnterMode call. 
  *
  */
typedef void (*XINIT_CHANGE_MODE_CALLBACK)(
			XSYSTEM_MODE_BITMASK 	required_mode,
			XSTATUS			mode_status,
			XULONG 			compTag);


/**  @brief Prototype of the EnterMode function which should be declared and implemented by XTV components
  *
  *  @param[in] mode			The required mode to start. bitmask of XSYSTEM_MODE values.
  *  @param[in] action			The required action in relate to the specified mode.
  *  @param[in] cb_func			A callback function to notify completion, in case the EnterMode operation is asynchronous.
  *  @param[in] compTag			Component's identifier, to be returned in the above callback. Used by Xinit only. 
  *
  */
typedef XSTATUS (*XTVComp_EnterMode) (
	XSYSTEM_MODE_BITMASK			mode,
	XSYSTEM_MODE_ACTION 			action,
	XINIT_CHANGE_MODE_CALLBACK		cb_func,
	XULONG							compTag);

/******************************************************************************/
/* DVR-Lite new types, used in the new API: <comp-name>_StopDeviceActivity, which is called by Xinit 
	and implemented by the different XTV components.
*/

/** @brief reasons for stopping a device */
typedef enum _XSTOP_DEVICE_REASON
{
    E_XSTOP_REASON_UNDEF = 0, 				/*!< @brief Undefined reason*/

	E_XSTOP_REASON_ORDERLY_DISCONNECTION,		/*!< @brief The device is orderly disconnected */

	E_XSTOP_REASON_DISORDERLY_DISCONNECTION,	/*!< @brief The device disorderly disconnected */

    E_XSTOP_REASON_LAST 						/*!< @brief Dummy last value. */
} XSTOP_DEVICE_REASON;


/**  @brief Xinit Callback function is called by each XTV component when StopDeviceActivity operation is completed {ASYNC}
  *
  *  @param[in] stopped_device	Handle of the stopped device. 
  *  @param[in] stop_status		The status of the StopDeviceActivity operation (success or failure).
  *  @param[in] compTag			The compTag that was specified by Xinit in the StopDeviceActivity call. 
  *
  */
typedef void (*XINIT_STOP_DEVICE_CALLBACK)(
			XDEVMAN_LOGICAL_DEVICE_HANDLE 			stopped_device,
			XSTATUS									stop_status,
			XULONG 									compTag);


/**  @brief Prototype of the StopDeviceActivity function which should be declared and implemented by XTV components
  *
  *  @param[in] hDevice			The stopped device.
  *  @param[in] reason			The reason for stopping the device.
  *  @param[in] cb_func			A callback function to notify completion, in case the StopDeviceActivity operation is asynchronous.
  *  @param[in] compTag			Component's identifier, to be returned in the above callback. Used by Xinit only. 
  *
  */
typedef XSTATUS (*XTVComp_StopDeviceActivity) (
	XDEVMAN_LOGICAL_DEVICE_HANDLE	hDevice,
	XSTOP_DEVICE_REASON				reason,
	XINIT_STOP_DEVICE_CALLBACK		cb_func,
	XULONG							compTag);


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#ifdef __cplusplus
}
#endif

#endif /* _XTVSER_COMMON_H_ */
