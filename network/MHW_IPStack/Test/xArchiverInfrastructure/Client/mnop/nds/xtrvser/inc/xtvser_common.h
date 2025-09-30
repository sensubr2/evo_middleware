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


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h" /* XTV common types visible for 3rd parties */
#include "tv_core.h" /* XTV common types defined by the middleware vendor */

#include "xdebug.h" /* XTV common debug library */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************/
/* definitions per project, middleware, platform, CPU, etc. */

/* NOTE - thse are with indentation because there is a lot of nesting */

#if defined(XTVSER_CONFIG_PROJECT_SKY_PLUS) /* Sky+ project */

	#define XTVSER_CONFIG_PROJECT_NAME		"Sky+"


	#define XTVSER_CONFIG_MW_OPENTV /* OpenTv middleware */
	#define XTVSER_CONFIG_MW_NAME		"OpenTv"


	/* project platforms */
	#if defined(XTVSER_CONFIG_PLATFORM_PVR1)

		#define XTVSER_CONFIG_PLATFORM_NAME		"PVR1"


		#define XTVSER_CONFIG_CPU_NEC_EMMA1
		#define XTVSER_CONFIG_CPU_NAME		"NEC_EMMA1"
		#define XTVSER_CONFIG_CPU_BIG_ENDIAN


	#elif defined(XTVSER_CONFIG_PLATFORM_PVR2)

		#define XTVSER_CONFIG_PLATFORM_NAME		"PVR2"


		#define XTVSER_CONFIG_CPU_ST5514
		#define XTVSER_CONFIG_CPU_NAME		"ST5514"
		#define XTVSER_CONFIG_CPU_LITTLE_ENDIAN


	#elif defined(XTVSER_CONFIG_PLATFORM_DUAL_DECODE1)

		/* middleware instace (MI) definitions */
		#if defined (XTVSER_CONFIG_MW_MI_MASTER)
			#define XTVSER_CONFIG_MW_MI_NAME	"master MI"

		#elif defined (XTVSER_CONFIG_MW_MI_SLAVE)
			#define XTVSER_CONFIG_MW_MI_NAME	"slave MI"

		#else
			#error "XTVSER_CONFIG_MW_MI not defined"
		#endif


		/* redefine MW name to contain MI name */
		#undef XTVSER_CONFIG_MW_NAME
		#define XTVSER_CONFIG_MW_NAME		"OpenTv" " " XTVSER_CONFIG_MW_MI_NAME


		#define XTVSER_CONFIG_PLATFORM_NAME		"DUAL_DECODE1"


		#define XTVSER_CONFIG_CPU_ST5528
		#define XTVSER_CONFIG_CPU_NAME		"ST5528"
		#define XTVSER_CONFIG_CPU_LITTLE_ENDIAN

	#elif defined XTVSER_CONFIG_PLATFORM_PC

		#define XTVSER_CONFIG_PLATFORM_NAME		"i386"

		#define XTVSER_CONFIG_CPU_INTEL
		#define XTVSER_CONFIG_CPU_NAME		"X86"
		#define XTVSER_CONFIG_CPU_LITTLE_ENDIAN

	#else
		#error "XTVSER_CONFIG_PLATFORM not defined"
	#endif


/*****************************************************************************/
#elif defined (XTVSER_CONFIG_PROJECT_SKYLA) /* Sky LA project */

	#define XTVSER_CONFIG_PROJECT_NAME		"SkyLA"


	#define XTVSER_CONFIG_MW_NDS_CORE /* NDS Core middleware */
	#define XTVSER_CONFIG_MW_NAME		"NDSCore"


	/* project platforms */
	#if defined(XTVSER_CONFIG_PLATFORM_UEC1)

		#define XTVSER_CONFIG_PLATFORM_NAME		"UEC1"


		#define XTVSER_CONFIG_CPU_NEC_EMMA2
		#define XTVSER_CONFIG_CPU_NAME		"NEC_EMMA2"
		#define XTVSER_CONFIG_CPU_BIG_ENDIAN


	#elif defined(XTVSER_CONFIG_PLATFORM_UEC2)

		#define XTVSER_CONFIG_PLATFORM_NAME		"UEC2"

		#define XTVSER_CONFIG_CPU_NEC_EMMA2
		#define XTVSER_CONFIG_CPU_NAME		"NEC_EMMA2"
		#define XTVSER_CONFIG_CPU_BIG_ENDIAN

	#else
		#error "XTVSER_CONFIG_PLATFORM not defined"
	#endif


/*****************************************************************************/
#elif defined (XTVSER_CONFIG_PROJECT_FOXTEL) /* Foxtel project */

	#define XTVSER_CONFIG_PROJECT_NAME		"Foxtel"


	#define XTVSER_CONFIG_MW_OPENTV /* OpenTv middleware */
	#define XTVSER_CONFIG_MW_NAME		"OpenTv"


	/* project platforms */
	#if defined(XTVSER_CONFIG_PLATFORM_FOXTEL1)

		#define XTVSER_CONFIG_PLATFORM_NAME		"FOXTEL1 ???"

		/* TBD what is this platform ? */
		#define XTVSER_CONFIG_CPU_xxx
		#define XTVSER_CONFIG_CPU_NAME		"???"
		#define XTVSER_CONFIG_CPU_BIG_ENDIAN

	#else
		#error "XTVSER_CONFIG_PLATFORM not defined"
	#endif


/*****************************************************************************/
#elif defined (XTVSER_CONFIG_PROJECT_DIRECTV) /* DirecTV project */

	#define XTVSER_CONFIG_PROJECT_NAME		"DirecTv"


	#define XTVSER_CONFIG_MW_NDS_CORE /* NDS Core middleware */
	#define XTVSER_CONFIG_MW_NAME		"NDSCore"


	/* project platforms */
	#if defined(XTVSER_CONFIG_PLATFORM_UEC1)

		#define XTVSER_CONFIG_PLATFORM_NAME		"UEC1"


		#define XTVSER_CONFIG_CPU_NEC_EMMA2
		#define XTVSER_CONFIG_CPU_NAME		"NEC_EMMA2"
		#define XTVSER_CONFIG_CPU_BIG_ENDIAN

	#elif defined XTVSER_CONFIG_PLATFORM_PC

		#define XTVSER_CONFIG_PLATFORM_NAME		"i386"

		#define XTVSER_CONFIG_CPU_INTEL
		#define XTVSER_CONFIG_CPU_NAME		"X86"
		#define XTVSER_CONFIG_CPU_LITTLE_ENDIAN

	#elif defined XTVSER_CONFIG_PLATFORM_HUMAX

		#define XTVSER_CONFIG_PLATFORM_NAME		"DTV1"


		#define XTVSER_CONFIG_CPU_ST5528
		#define XTVSER_CONFIG_CPU_NAME		"ST5528"
		#define XTVSER_CONFIG_CPU_LITTLE_ENDIAN
		/* shai: to verify that humax is BE! */

	#else
		#error "XTVSER_CONFIG_PLATFORM not defined"
	#endif

/*****************************************************************************/
#else
	#error "XTVSER_CONFIG_PROJECT not defined"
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
/* a general version string format for XTV components */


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

/* disk print string */
#ifdef XDEBUG_CONFIG_SUPPORT_DISK_PRINT
#define XTVSER_DISK_PRINT_STR "DISK_PRINT"
#else
#define XTVSER_DISK_PRINT_STR 
#endif

/* build type - debug level */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
#define XTVSER_BUILD_TYPE	"DEBUG (" XTVSER_STRING_MACRO(XDEBUG_CONFIG_COMPILE_LEVEL) ")" " " XTVSER_ABORT_STR " " XTVSER_DISK_PRINT_STR 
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

#define XTVSER_VERSION_STRING(component_str, version_str) \
	"@(#) XTVSer: " component_str " version: [" XTVSER_CONFIG_XTV_ROADMAP_NAME "]." version_str " " \
	XTVSER_BUILD_NAME \
	"\0@@ XTVSer: " component_str " @ObjectVer@" version_str "@" XTVSER_CONFIG_CPU_NAME "@" XTVSER_BUILD_TYPE2 "@" __DATE__ "@"


/*****************************************************************************/

/*#define XASSERT		XDEBUG_ASSERT*/

/* find number of elements of an array */
#define XELEMENTS(a)         (sizeof(a)/sizeof(*(a)))
#define NELEMENTS(a)         XELEMENTS(a)


/*****************************************************************************/
/* more XTV common types */

/* XTV services message */
union XMESSAGE_INFO {
	XCHAR	c[8];
	XSHORT	s[4];
	XLONG	l[2];
};

typedef struct XMSG_
{
	XUSHORT	class;
	XUSHORT	type;
	union XMESSAGE_INFO	info;
} XMSG;

#define XCLASS class
#define XTYPE  type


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

#endif /* _XTVSER_COMMON_H_ */

