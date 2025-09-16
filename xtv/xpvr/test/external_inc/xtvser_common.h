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

//#include "xdebug.h" /* XTV common debug library */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************/
/* definitions per project, middleware, platform, CPU, etc. */

/* NOTE - these defines are written with indentation because there is a lot of nesting */
/* WARNING: As long as Foxtel is based on PVR2, and no work had been made */
/* on the defines of the code, Foxtel MUST become before Sky projects			  */
#if defined (XTVSER_CONFIG_PROJECT_FOXTEL) /* Foxtel project */

	#define XTVSER_CONFIG_PROJECT_NAME		"Foxtel"
	#define XTVSER_CONFIG_MW_OPENTV /* OpenTv middleware */

	/* project definitions */
	#define XTVSER_DEFAULT_DISK_POWER_SAVE_MODE (XFALSE)

/* The order is significant since SKYIT will use also the XTVSER_CONFIG_PROJECT_SKY_PLUS define */
#elif defined(XTVSER_CONFIG_PROJECT_SKYIT) /* SkyIT project */

	#define XTVSER_CONFIG_PROJECT_NAME		"SkyIT"
	#define XTVSER_CONFIG_MW_OPENTV /* OpenTv middleware */

	/* project features */
	#define XTVSER_CONFIG_SUPPORT_GENESIS
	#define XTVSER_CONFIG_SUPPORT_XCA_XTV_SERVICE
	#define XTVSER_CONFIG_SUPPORT_MULTI_STREAM_REC
    #define XTVSER_CONFIG_EXTENDED_SYNOPSIS
    #define XTVSER_FEATURE_IS_PAIRED_CHECK

	/* project definitions */
	#define XTVSER_DEFAULT_DISK_POWER_SAVE_MODE (XFALSE)

#elif defined(XTVSER_CONFIG_PROJECT_SKY_PLUS) /* Sky+ project */

	#define XTVSER_CONFIG_PROJECT_NAME		"Sky+"

	#define XTVSER_CONFIG_MW_OPENTV /* OpenTv middleware */

	/* project definitions */
	#define XTVSER_DEFAULT_DISK_POWER_SAVE_MODE (XTRUE)

#elif defined (XTVSER_CONFIG_PROJECT_MOR) /* MOR project */

	#define XTVSER_CONFIG_PROJECT_NAME		"MOR"

	#define XTVSER_CONFIG_MW_NDS_CORE /* NDS Core middleware */

	/* project definitions */
	#define XTVSER_DEFAULT_DISK_POWER_SAVE_MODE (XFALSE)

#elif defined (XTVSER_CONFIG_PROJECT_SKYLA) /* Sky LA project */

	#define XTVSER_CONFIG_PROJECT_NAME		"SkyLA"


	#define XTVSER_CONFIG_MW_NDS_CORE /* NDS Core middleware */

	/* project definitions */
	#define XTVSER_DEFAULT_DISK_POWER_SAVE_MODE (XFALSE)

#elif defined (XTVSER_CONFIG_PROJECT_DIRECTV) /* DirecTV project */

	#define XTVSER_CONFIG_PROJECT_NAME		"DirecTv"

	#define XTVSER_CONFIG_MW_NDS_CORE /* NDS Core middleware */

	/* project definitions */
	#define XTVSER_DEFAULT_DISK_POWER_SAVE_MODE (XFALSE)

#elif defined (XTVSER_CONFIG_PROJECT_DOGAN) /* Dogan (Turkey) project */

	#define XTVSER_CONFIG_PROJECT_NAME		"Dogan"

	#define XTVSER_CONFIG_MW_NDS_CORE /* NDS Core middleware */

	/* project definitions */
	#define XTVSER_DEFAULT_DISK_POWER_SAVE_MODE (XFALSE)

#else
#error "XTVSER_CONFIG_PROJECT not defined"
#endif

/* platform definitions */
#if defined(XTVSER_CONFIG_PLATFORM_FOXTEL_PVR2)

	#define XTVSER_CONFIG_PLATFORM_NAME		"Pace"
	#define XTVSER_CONFIG_CPU_ST5514
	#define XTVSER_CONFIG_CPU_LITTLE_ENDIAN

#elif defined(XTVSER_CONFIG_PLATFORM_SKYIT_PVR2)

	#define XTVSER_CONFIG_PLATFORM_NAME		"PVR2"
	#define XTVSER_CONFIG_TREE_NAME			"ISOP"
	#define XTVSER_CONFIG_PLATFORM_PVR2

	#define XTVSER_CONFIG_CPU_ST5514
	#define XTVSER_CONFIG_CPU_LITTLE_ENDIAN

#elif defined(XTVSER_CONFIG_PLATFORM_SKYIT_AMS_HD)
	#define XTVSER_CONFIG_PLATFORM_NAME		"AMSTRAD_HD"
	#define XTVSER_CONFIG_TREE_NAME			"ICOA"
	#define XTVSER_CONFIG_PLATFORM_CNXT

	#define XTVSER_CONFIG_CPU_DRX780i
	#define XTVSER_CONFIG_CPU_LITTLE_ENDIAN

#elif defined(XTVSER_CONFIG_PLATFORM_SKYIT_PACE_HD)
	#define XTVSER_CONFIG_PLATFORM_NAME		"PACE_HD"
	#define XTVSER_CONFIG_TREE_NAME			"IBOP"
	#define XTVSER_CONFIG_PLATFORM_BCM
	#define XTVSER_CONFIG_OS_VXWORKS

	#define XTVSER_CONFIG_CPU_BROADCOM
	#define XTVSER_CONFIG_CPU_BIG_ENDIAN

#elif defined(XTVSER_CONFIG_PLATFORM_SKYIT_PACE_SD)
	#define XTVSER_CONFIG_PLATFORM_NAME		"PACE_SD"
	#define XTVSER_CONFIG_TREE_NAME			"IBOP_SD"
	#define XTVSER_CONFIG_PLATFORM_BCM
	#define XTVSER_CONFIG_OS_VXWORKS

	#define XTVSER_CONFIG_CPU_BROADCOM
	#define XTVSER_CONFIG_CPU_BIG_ENDIAN

#elif defined(XTVSER_CONFIG_PLATFORM_SKYIT_SAMS_SD)
	#define XTVSER_CONFIG_PLATFORM_NAME		"SAMSUNG_SD"
	#define XTVSER_CONFIG_TREE_NAME			"IBOS"
	#define XTVSER_CONFIG_PLATFORM_BCM
	#define XTVSER_CONFIG_OS_VXWORKS

	#define XTVSER_CONFIG_CPU_BROADCOM
	#define XTVSER_CONFIG_CPU_BIG_ENDIAN

#elif defined(XTVSER_CONFIG_PLATFORM_PVR1)

	#define XTVSER_CONFIG_PLATFORM_NAME		"PVR1"

	#define XTVSER_CONFIG_CPU_NEC_EMMA1
	#define XTVSER_CONFIG_CPU_NAME		"NEC_EMMA1"
	#define XTVSER_CONFIG_CPU_BIG_ENDIAN

#elif defined(XTVSER_CONFIG_PLATFORM_HERMES)

	#define XTVSER_SKY_HD_PROJECT
	#define XTVSER_CONFIG_PLATFORM_NAME		"Hermes"

	#define XTVSER_CONFIG_CPU_NEC_EMMA1
	#define XTVSER_CONFIG_CPU_NAME		        "BROADCOM"
	#define XTVSER_CONFIG_CPU_BIG_ENDIAN

#elif defined(XTVSER_CONFIG_PLATFORM_PVR2)

	#define XTVSER_CONFIG_PLATFORM_NAME		"PVR2"

	#define XTVSER_CONFIG_CPU_ST5514
	#define XTVSER_CONFIG_CPU_LITTLE_ENDIAN

#elif defined(XTVSER_CONFIG_PLATFORM_DUAL_DECODE1)

	#define XTVSER_FEATURE_DUAL_DECODE

	#define XTVSER_CONFIG_PLATFORM_NAME		"DUAL_DECODE1"

	#define XTVSER_CONFIG_CPU_ST5528
	#define XTVSER_CONFIG_CPU_LITTLE_ENDIAN

#elif defined(XTVSER_CONFIG_PLATFORM_DUAL_DECODE_AMS)

	#define XTVSER_FEATURE_DUAL_DECODE

	#define XTVSER_CONFIG_PLATFORM_NAME		"DUAL_DECODE_AMS"

	#define XTVSER_CONFIG_CPU_CX24167
	#define XTVSER_CONFIG_CPU_LITTLE_ENDIAN

#elif defined XTVSER_CONFIG_PLATFORM_PC

	#define XTVSER_CONFIG_PLATFORM_NAME		"i386"

	#define XTVSER_CONFIG_CPU_INTEL
	#define XTVSER_CONFIG_CPU_LITTLE_ENDIAN

#elif defined(XTVSER_CONFIG_PLATFORM_UEC1)

	#define XTVSER_CONFIG_PLATFORM_NAME		"UEC1"


	#define XTVSER_CONFIG_CPU_NEC_EMMA2
	#define XTVSER_CONFIG_CPU_BIG_ENDIAN


#elif defined(XTVSER_CONFIG_PLATFORM_STBS)

	#define XTVSER_CONFIG_PLATFORM_NAME		"STBS"

	#define XTVSER_CONFIG_CPU_INTEL
	#define XTVSER_CONFIG_CPU_LITTLE_ENDIAN

#elif defined(XTVSER_CONFIG_PLATFORM_BCM7401)

	#define XTVSER_CONFIG_PLATFORM_NAME		"BCM7401"

	#define XTVSER_CONFIG_CPU_BCM_7401
	#define XTVSER_CONFIG_CPU_LITTLE_ENDIAN

#elif defined XTVSER_CONFIG_PLATFORM_CNXNT

	#define XTVSER_CONFIG_PLATFORM_NAME     "CNXNT"
   	#define XTVSER_CONFIG_CPU_CX24167
	#define XTVSER_CONFIG_CPU_LITTLE_ENDIAN

#elif defined(XTVSER_CONFIG_PLATFORM_UEC2)

	#define XTVSER_CONFIG_PLATFORM_NAME		"UEC2"

	#define XTVSER_CONFIG_CPU_NEC_EMMA2
	#define XTVSER_CONFIG_CPU_BIG_ENDIAN

#elif defined XTVSER_CONFIG_PLATFORM_HUMAX

	#define XTVSER_CONFIG_PLATFORM_NAME		"DTV1"


	#define XTVSER_CONFIG_CPU_ST5528
	#define XTVSER_CONFIG_CPU_LITTLE_ENDIAN

#elif defined XTVSER_CONFIG_PLATFORM_BCM

	#define XTVSER_CONFIG_PLATFORM_NAME		"BCM"

	#define XTVSER_CONFIG_CPU_BCM
	#define XTVSER_CONFIG_CPU_BIG_ENDIAN

#elif defined(XTVSER_CONFIG_PLATFORM_DOGAN_HUMAX)

	#define XTVSER_CONFIG_PLATFORM_NAME		"DOGAN_HUMAX"

	#define XTVSER_CONFIG_CPU_CX24252
	#define XTVSER_CONFIG_CPU_LITTLE_ENDIAN

#elif defined(XTVSER_CONFIG_PLATFORM_HUMAX_BCM)

	#define XTVSER_CONFIG_PLATFORM_NAME		"HUMAX_BCM"

	#define XTVSER_CONFIG_CPU_BCM_7453
	#define XTVSER_CONFIG_CPU_LITTLE_ENDIAN

#elif defined(XTVSER_CONFIG_PLATFORM_SKY_PACE_HD)

	#define XTVSER_SKY_HD_PROJECT
	#define XTVSER_CONFIG_PLATFORM_NAME		"PACE_HD"

	/* TODO: VERIFY ENDIANNESS OF THIS CHIP!!!!! */
	#define XTVSER_CONFIG_CPU_BCM_7401
	#define XTVSER_CONFIG_CPU_BIG_ENDIAN

#elif defined(XTVSER_CONFIG_PLATFORM_SKY_SAMSUNG_HD)

	#define XTVSER_SKY_HD_PROJECT
	#define XTVSER_CONFIG_PLATFORM_NAME		"SAMSUNG_HD"

	/* TODO: VERIFY ENDIANNESS OF THIS CHIP!!!!! */
	#define XTVSER_CONFIG_CPU_BCM_7401
	#define XTVSER_CONFIG_CPU_BIG_ENDIAN

#endif

/* MW definitions */
#if defined (XTVSER_CONFIG_MW_OPENTV) /* OpenTv middleware */
	#define XTVSER_CONFIG_MW_NAME		"OpenTv"
	#ifdef XTVSER_FEATURE_DUAL_DECODE
		/* middleware instace (MI) definitions */
		#if defined (XTVSER_CONFIG_MW_MI_SLAVE)
			#define XTVSER_CONFIG_MW_MI_NAME    "Slave MI"

		#else
			#define XTVSER_CONFIG_MW_MI_NAME    "Master MI"

		#endif

		/* redefine MW name to contain MI name */
		#undef XTVSER_CONFIG_MW_NAME
		#define XTVSER_CONFIG_MW_NAME		"OpenTv" " " XTVSER_CONFIG_MW_MI_NAME
	#endif     /* XTVSER_FEATURE_DUAL_DECODE */

#elif defined (XTVSER_CONFIG_MW_NDS_CORE) /* NDS Core middleware */
	#define XTVSER_CONFIG_MW_NAME		"NDSCore"
#endif

/* CPU definitions */
#if defined (XTVSER_CONFIG_CPU_ST5514)
	#define XTVSER_CONFIG_CPU_NAME		"ST5514"
#elif defined (XTVSER_CONFIG_CPU_DRX780i)
	#define XTVSER_CONFIG_CPU_NAME		"DRX780i"
#elif defined (XTVSER_CONFIG_CPU_BROADCOM)
	#define XTVSER_CONFIG_CPU_NAME		"Broadcom"
#elif defined (XTVSER_CONFIG_CPU_ST5528)
	#define XTVSER_CONFIG_CPU_NAME		"ST5528"
#elif defined (XTVSER_CONFIG_CPU_CX24167)
	#define XTVSER_CONFIG_CPU_NAME      "CX24167"
#elif defined (XTVSER_CONFIG_CPU_INTEL)
	#define XTVSER_CONFIG_CPU_NAME		"X86"
#elif defined (XTVSER_CONFIG_CPU_NEC_EMMA2)
	#define XTVSER_CONFIG_CPU_NAME		"NEC_EMMA2"
#elif defined (XTVSER_CONFIG_CPU_BCM_7401)
	#define XTVSER_CONFIG_CPU_NAME		"BCM_7401"
#elif defined (XTVSER_CONFIG_CPU_CX24167)
	#define XTVSER_CONFIG_CPU_NAME      "CX24167"
#elif defined (XTVSER_CONFIG_CPU_BCM)
	#define XTVSER_CONFIG_CPU_NAME		"BCM7038/7314"
#elif defined (XTVSER_CONFIG_CPU_CX24252)
	#define XTVSER_CONFIG_CPU_NAME      "CX24252"
#elif defined (XTVSER_CONFIG_CPU_BCM_7453)
	#define XTVSER_CONFIG_CPU_NAME      "BCM_7453"
#endif

#if( defined (XTVSER_FEATURE_PULLVOD) || defined (XTVSER_FEATURE_PDL))
#define XTVSER_FEATURE_IP_PROGRAMS
#endif
/*****************************************************************************/
/* check that we compile with all the necessary definitions */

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


/*****************************************************************************/
/* XTV version numbers */

#define XTV_CP058_VERSION_NUMBER			0
#define XTV_CP065_MAN_REC_VERSION_NUMBER	1
#define XTV_RB_VERSION_NUMBER 				2
#define XTV_SL_NO_DST_VERSION_NUMBER		3
#define XTV_SL_VERSION_NUMBER				4
#define XTV_2SR_NO_DST_VERSION_NUMBER		5
#define XTV_NO_DST_VERSION_NUMBER			XTV_2SR_NO_DST_VERSION_NUMBER
#define XTV_2SR_VERSION_NUMBER				6
#define XTV_PHASE4_VERSION_NUMBER			7
#define XTV_HD_VERSION_NUMBER		        8
#define XTV_HPF1_VERSION_NUMBER		        9
#define XTV_PVOD_VERSION_NUMBER		        11
#define XTV_ORCHID_VERSION_NUMBER		    12
#define XTV_IP_VOD_VERSION_NUMBER		    13

/* the current build version number - one of the above */
/* TODO move this define to makefile - see CQ 132699 */
#ifdef XTVSER_FEATURE_PDL
#define XTV_VERSION_NUMBER					XTV_IP_VOD_VERSION_NUMBER
#else
#define XTV_VERSION_NUMBER					XTV_ORCHID_VERSION_NUMBER
#endif

/*****************************************************************************/
/* XTV roadmap steps numbers */

#if defined(XTVSER_CONFIG_XTV_ROADMAP_3)
#define XTVSER_CONFIG_XTV_ROADMAP_NAME	"3"

#elif defined (XTVSER_CONFIG_XTV_ROADMAP_4)
#define XTVSER_CONFIG_XTV_ROADMAP_NAME	"4"

#elif defined (XTVSER_CONFIG_XTV_ROADMAP_5)
#define XTVSER_CONFIG_XTV_ROADMAP_NAME	"5"

#elif defined (XTVSER_CONFIG_XTV_ROADMAP_6)
#define XTVSER_CONFIG_XTV_ROADMAP_NAME	"6"

#elif defined (XTVSER_CONFIG_XTV_ROADMAP_7)
#define XTVSER_CONFIG_XTV_ROADMAP_NAME	"7"

#else
#error "XTVSER_CONFIG_XTV_ROADMAP not defined"
#endif


/*****************************************************************************/
/* a general version string format for XTV components */

/* build date and time */
#define XTVSER_BUILD_DATE		__DATE__" " __TIME__

/* macro to convert a value to string */
#define XTVSER_STRING_MACRO(x)		XTVSER_STRING_MACRO2(x)
#define XTVSER_STRING_MACRO2(x)		#x

/* abort string */
#ifdef XDEBUG_CONFIG_ABORT_ENABLED
#define XTVSER_ABORT_STR "ABORT_ENABLED"
#else
#define XTVSER_ABORT_STR
#endif

/* xdebug string */
#ifdef XDEBUG_CONFIG_SUPPORT_DISK_PRINT
#define XTVSER_DISK_PRINT_STR "D2D"
#else
#define XTVSER_DISK_PRINT_STR
#endif

#ifdef XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT
#define XTVSER_SERIAL_PRINT_STR "D2S"
#else
#define XTVSER_SERIAL_PRINT_STR
#endif

#ifdef XDEBUG_MILESTONES
#define XTVSER_MILESTONES_STR "MILS"
#else
#define XTVSER_MILESTONES_STR
#endif

/* OTV xdebug support string */
#ifdef OTV_XDEBUG_SUPPORT
#define XTVSER_OTV_DBG_SUPPORT_STR "OTV_DBG_SUPPORT"
#else
#define XTVSER_OTV_DBG_SUPPORT_STR
#endif

/* Feature support string */
#ifdef XTVSER_FEATURE_PULLVOD
#define XTVSER_FEATURE_PULLVOD_STR "PULLVOD"
#else
#define XTVSER_FEATURE_PULLVOD_STR
#endif  /* XTVSER_FEATURE_PULLVOD */

#ifdef XTVSER_FEATURE_PDL
#define XTVSER_FEATURE_PDL_STR "PDL"
#else
#define XTVSER_FEATURE_PDL_STR
#endif  /* XTVSER_FEATURE_PDL */

#ifdef XTVSER_FEATURE_DUAL_DECODE
#define XTVSER_FEATURE_DUAL_DECODE_STR "DUAL_DECODE"
#else
#define XTVSER_FEATURE_DUAL_DECODE_STR
#endif  /* XTVSER_FEATURE_DUAL_DECODE */

#define XTVSER_FEATURE_STR "FEATURES: " XTVSER_FEATURE_PULLVOD_STR " " XTVSER_FEATURE_PDL_STR " " XTVSER_FEATURE_DUAL_DECODE_STR

/* build type - debug level */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
#define XTVSER_BUILD_TYPE	"DEBUG (" XTVSER_STRING_MACRO(XDEBUG_CONFIG_COMPILE_LEVEL) ")" " " XTVSER_ABORT_STR \
			" " XTVSER_DISK_PRINT_STR " " XTVSER_SERIAL_PRINT_STR " " XTVSER_MILESTONES_STR " " XTVSER_OTV_DBG_SUPPORT_STR
/* another build type string for NDS-UK RCS */
#define XTVSER_BUILD_TYPE2	"DEBUG" XTVSER_STRING_MACRO(XDEBUG_CONFIG_COMPILE_LEVEL) " " XTVSER_ABORT_STR " " XTVSER_DISK_PRINT_STR

#else		/* no debug code needs to be generated */
#define XTVSER_BUILD_TYPE	"NONDEBUG"
#define XTVSER_BUILD_TYPE2	"PRODUCT"
#endif

/* the final build info string */
#define XTVSER_BUILD_NAME	"PROJECT: " XTVSER_CONFIG_PROJECT_NAME \
	" PLATFORM: " XTVSER_CONFIG_PLATFORM_NAME \
	" CPU: " XTVSER_CONFIG_CPU_NAME \
	" MW: " XTVSER_CONFIG_MW_NAME \
	" BUILD: " XTVSER_BUILD_TYPE \
	" DATE: " XTVSER_BUILD_DATE


/* macro to define a component version string */
/* NOTE: - it defines a number of separate strings for various automatic tools with different format - WHAT.com, RCS, ... */

#ifndef WIN32
#define XTVSER_VERSION_STRING(component_str, version_str) \
	"@(#) XTVSer: " component_str " version: [" XTVSER_CONFIG_XTV_ROADMAP_NAME "]." version_str " " \
	XTVSER_BUILD_NAME \
	XTVSER_FEATURE_STR \
	"\0@@ XTVSer: " component_str " @ObjectVer@" version_str "@" XTVSER_CONFIG_CPU_NAME "@" XTVSER_BUILD_TYPE2 "@" __DATE__ "@"
#endif

#ifdef WIN32
#define XTVSER_VERSION_STRING(component_str, version_str) \
	"@(#) XTVSer: "
#endif

/*****************************************************************************/

/*#define XASSERT		XDEBUG_ASSERT*/

/* find number of elements of an array */
#define XELEMENTS(a)         (sizeof(a)/sizeof(*(a)))


/*****************************************************************************/
/* more XTV common types */

/* XTV services message */
typedef union XMESSAGE_INFO_ {
	XCHAR	c[8];
	XSHORT	s[4];
	XLONG	l[2];
	void* vfp[2];
} XMESSAGE_INFO ;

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
#define XTV_STEP_PSC_STEP_RANGE_START	(0x01)
#define XTV_STEP_PSC_STEP_RANGE_END		(0xBF)
#define XTV_STEP_XMW_STEP_RANGE_START	(0xC0)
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


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#ifdef __cplusplus
}
#endif

#endif /* _XTVSER_COMMON_H_ */
