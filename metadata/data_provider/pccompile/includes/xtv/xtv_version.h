
#ifndef _XTV_VERSION_H_
#define _XTV_VERSION_H_


#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/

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
#elif defined (XTVSER_CONFIG_CPU_NEC_EMMA2)	
      #define XTVSER_CONFIG_CPU_NAME      "NEC_EMMA2"
  #elif defined (XTVSER_CONFIG_CPU_BCM_7405)
         #define XTVSER_CONFIG_CPU_NAME               "BCM_7405"
 #elif defined (XTVSER_CONFIG_CPU_BCM_7335)
	#define XTVSER_CONFIG_CPU_NAME		"BCM_7335"
#elif defined (XTVSER_CONFIG_CPU_BCM_7230)
	#define XTVSER_CONFIG_CPU_NAME		"BCM_7230"


#endif

#if( defined (XTVSER_FEATURE_PULLVOD) || defined (XTVSER_FEATURE_PDL))
#define XTVSER_FEATURE_IP_PROGRAMS
#endif
/*****************************************************************************/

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

/* Feature support string */
#ifdef XDEBUG_MILESTONES
#define XTVSER_FEATURE_MILESTONES_STR "MILS "
#else
#define XTVSER_FEATURE_MILESTONES_STR
#endif


#ifdef XTVSER_FEATURE_PULLVOD
#define XTVSER_FEATURE_PULLVOD_STR "PULLVOD "
#else
#define XTVSER_FEATURE_PULLVOD_STR
#endif  /* XTVSER_FEATURE_PULLVOD */

#ifdef XTVSER_FEATURE_PDL
#define XTVSER_FEATURE_PDL_STR "PDL "
#else
#define XTVSER_FEATURE_PDL_STR
#endif  /* XTVSER_FEATURE_PDL */

#ifdef XTVSER_FEATURE_DUAL_DECODE
#define XTVSER_FEATURE_DUAL_DECODE_STR "DUAL_DECODE "
#else
#define XTVSER_FEATURE_DUAL_DECODE_STR
#endif  /* XTVSER_FEATURE_DUAL_DECODE */

#define XTVSER_FEATURE_STR "FEATURES: " XTVSER_FEATURE_PULLVOD_STR XTVSER_FEATURE_PDL_STR XTVSER_FEATURE_DUAL_DECODE_STR XTVSER_FEATURE_MILESTONES_STR

/* build type - debug level */
#if ((XDEBUG_CONFIG_COMPILE_LEVEL+1u) > (XDEBUG_LEVEL_NONE+1u))
#define XTVSER_BUILD_TYPE	"DEBUG (" XTVSER_STRING_MACRO(XDEBUG_CONFIG_COMPILE_LEVEL) ")"
/* another build type string for NDS-UK RCS */
#define XTVSER_BUILD_TYPE2	"DEBUG" XTVSER_STRING_MACRO(XDEBUG_CONFIG_COMPILE_LEVEL)

#else		/* no debug code needs to be generated */
#define XTVSER_BUILD_TYPE	"NONDEBUG"
#define XTVSER_BUILD_TYPE2	"PRODUCT"
#endif

/* the final build info string */
#ifdef XTVSER_MHDK_STBS
/*In windows value from makefile is not passed as expected. A workaround to unblock simulator.*/
#define XTVSER_BUILD_NAME	"PROJECT: " "MOR" \
	" PLATFORM: " "BCM7401" \
	" CPU: " XTVSER_CONFIG_CPU_NAME \
	" MW: " XTVSER_CONFIG_MW_NAME \
	" BUILD: " XTVSER_BUILD_TYPE \
	" DATE: " XTVSER_BUILD_DATE

#else
#define XTVSER_BUILD_NAME	"PROJECT: " XTVSER_CONFIG_PROJECT_NAME \
	" PLATFORM: " XTVSER_CONFIG_PLATFORM_NAME \
	" CPU: " XTVSER_CONFIG_CPU_NAME \
	" MW: " XTVSER_CONFIG_MW_NAME \
	" BUILD: " XTVSER_BUILD_TYPE \
	" DATE: " XTVSER_BUILD_DATE

#endif

/* macro to define a component version string */
/* NOTE: - it defines a number of separate strings for various automatic tools with different format - WHAT.com, RCS, ... */

#define XTVSER_VERSION_STRING(component_str, version_str) \
	XTVSER_VERSION_STRING_F(component_str, version_str, "")

#define XTVSER_VERSION_STRING_F(component_str, version_str, comp_feature_str) \
	"@(#) XTVSer: " component_str " version: [" XTVSER_CONFIG_XTV_ROADMAP_NAME "]." version_str " " \
	XTVSER_BUILD_NAME \
	XTVSER_FEATURE_STR " " comp_feature_str \
	"\0@@ XTVSer: " component_str " @ObjectVer@" version_str "@" XTVSER_CONFIG_CPU_NAME "@" XTVSER_BUILD_TYPE2 "@" __DATE__ "@"



#ifdef __cplusplus
}
#endif

#endif /* _XTV_VERSION_H_ */
