/*****************************************************************************\
	Copyright (C) 2003  : NDS Ltd.

	P R O P R I E T A R Y        C O N F I D E N T I A L

	The copyright of this document is vested in NDS Ltd. without whose prior
	written permission its contents must not be published,adapted
	or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Purpose: XDEBUG - Next Generation API. This file is broken into two parts: USER and SYSTEM. Anything marked USER is intended for use; Levels, Flags, Macros, and APIs. SYSTEM contains internal defines that, while necessary in this file, probably will not be very meaningful to a user.

===========================================================================

\*****************************************************************************/

#ifndef _XDEBUG_NG_LOCAL_H_
#define _XDEBUG_NG_LOCAL_H_

/* We don't need either other header */
#define _XDEBUG_H_
#define _XDEBUG_API_H_

/*****************************************************************************\
\Include files
\*****************************************************************************/

/* system include files */
#include <stdarg.h>
#ifdef __KERNEL__
#include <linux/kernel.h>
#else /* we use the following macros for printk. They should be deinfed empty.*/
#include <stdio.h>
#define KERN_EMERG
#define KERN_ALERT
#define KERN_CRIT
#define KERN_ERR
#define KERN_WARNING
#define KERN_NOTICE
#define KERN_INFO
#define KERN_DEBUG
#endif


#ifndef XDEBUG_CONFIG_DIRECT_PRINTF
/* project include files */
#include "xtvtypes.h"
#include "xdebug_external.h"
#else
#define	XDEBUG_BIT_ID(g)		( ((unsigned long)1u) << g)
#endif /* XDEBUG_CONFIG_DIRECT_PRINTF */

XSTATUS         XDEBUG_Xtvfs_Msg(const char *format, va_list args);

#ifdef __cplusplus
extern          "C" {
#endif

/* USER: Basic Levels. See XT-T800 for more information */
/* Errors that cannot be handled; triggers an automatic assert */
#define XDEBUG_LEVEL_FATAL				(0uL)
/* Errors that are not handled */
#define XDEBUG_LEVEL_ERROR				(1uL)
/* Errors that are handled */
#define XDEBUG_LEVEL_WARNING			(2uL)
/* Unexpected flow */
#define XDEBUG_LEVEL_CAUTION			(3uL)
/* Known points in the code; not to be confused with XRay. DTV: NOTICE */
#define XDEBUG_LEVEL_MILESTONE		(4uL)
/* Infrequent Trace Messages. DTV: Debug */
#define XDEBUG_LEVEL_LOW_REPORT		(5uL)
/* Detailed / Frequent Trace Messages; DTV: API */
#define XDEBUG_LEVEL_HIGH_REPORT	(6uL)
/* Messages with no other level (e.g., o_printf callbacks) */
#define XDEBUG_LEVEL_ALL_OLD			(7uL)
/* Asyncronous Message */
#define XDEBUG_LEVEL_MSG					(8uL)
/* API Flow */
#define XDEBUG_LEVEL_API					(9uL)
    /* External API */
#define XDEBUG_LEVEL_EAPI              (10uL)
/* Events */
#define XDEBUG_LEVEL_EVN               (11uL)
    /* Development debug only */
#define XDEBUG_LEVEL_DEV               (12uL)

/* Useful Shortcuts for registration. Fatal is always enabled. */
/* EWCM------ */
#define IMPORTANT_DEBUG \
    (XDEBUG_BIT_ID(XDEBUG_LEVEL_ERROR) |   \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_WARNING) | \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_CAUTION) | \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_MILESTONE) \
     )
/* EWCML----- */
#define NORMAL_DEBUG \
    (XDEBUG_BIT_ID(XDEBUG_LEVEL_ERROR) |      \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_WARNING) |    \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_CAUTION) |    \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_MILESTONE) |  \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_LOW_REPORT) | \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_API) |        \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_EAPI) |       \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_DEV)          \
     )
/* EWCMLH---- */
#define EXTRA_DEBUG \
    (XDEBUG_BIT_ID(XDEBUG_LEVEL_ERROR) |      \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_WARNING) |    \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_CAUTION) |    \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_MILESTONE) |  \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_LOW_REPORT) | \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_HIGH_REPORT) |\
     XDEBUG_BIT_ID(XDEBUG_LEVEL_API) |        \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_EAPI) |       \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_DEV)          \
     )
    /* EWCMLHAMAE */
#define FULL_DEBUG \
    (XDEBUG_BIT_ID(XDEBUG_LEVEL_ERROR) |       \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_WARNING) |     \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_CAUTION) |     \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_MILESTONE) |   \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_LOW_REPORT) |  \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_HIGH_REPORT) | \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_ALL_OLD) |     \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_MSG) |         \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_API) |         \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_EAPI) |        \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_EVN) |         \
     XDEBUG_BIT_ID(XDEBUG_LEVEL_DEV)          \
     )


/* SYSTEM: Internal information about the levels */
#define	XDEBUG_MAX_LEVELS				16uL
#define XDEBUG_MAX_MASK_LEVELS	0x0000FFFFuL

/* SYSTEM: Mapping between the various compile defines and their labels */

/* XDEBUG_API.H style: LAB Level (FEWCMLHA--- / TRACE2) */
#if defined(XDEBUG_LAB_COMPILE_LEVEL)

#define XDEBUG_LEVEL_FATAL_ENABLE
#define XDEBUG_LEVEL_ERROR_ENABLE
#define XDEBUG_LEVEL_WARNING_ENABLE
#define XDEBUG_LEVEL_CAUTION_ENABLE
#define XDEBUG_LEVEL_MILESTONE_ENABLE
#define XDEBUG_LEVEL_LOW_REPORT_ENABLE
#define XDEBUG_LEVEL_HIGH_REPORT_ENABLE
#define XDEBUG_LEVEL_ALL_OLD_ENABLE
#define XDEBUG_LEVEL_MSG_ENABLE
#define XDEBUG_LEVEL_API_ENABLE
#define XDEBUG_LEVEL_EAPI_ENABLE
#define XDEBUG_LEVEL_EVN_ENABLE
#define XDEBUG_LEVEL_DEV_ENABLE

#define XDEBUG_INTERNAL_LEVELS_DEFINED

#if !defined(XDEBUG_CONFIG_COMPILE_LEVEL)
#define XDEBUG_CONFIG_COMPILE_LEVEL XDEBUG_LEVEL_DEV
#endif

/* XDEBUG_API.H style: FLD Level (FEWCML-A--- / TRACE1)*/
#elif defined(XDEBUG_FLD_COMPILE_LEVEL) && !defined(XDEBUG_LAB_COMPILE_LEVEL)

#define XDEBUG_LEVEL_FATAL_ENABLE
#define XDEBUG_LEVEL_ERROR_ENABLE
#define XDEBUG_LEVEL_WARNING_ENABLE
#define XDEBUG_LEVEL_CAUTION_ENABLE
#define XDEBUG_LEVEL_MILESTONE_ENABLE
#define XDEBUG_LEVEL_LOW_REPORT_ENABLE
#define XDEBUG_LEVEL_ALL_OLD_ENABLE

#if !defined(XDEBUG_CONFIG_COMPILE_LEVEL)
#define XDEBUG_CONFIG_COMPILE_LEVEL XDEBUG_LEVEL_TRACE1
#endif

#define XDEBUG_INTERNAL_LEVELS_DEFINED

#else

/* XDEBUG_API.H style: Default (nondebug) */
#if	!defined(XDEBUG_CONFIG_COMPILE_LEVEL)
#define XDEBUG_CONFIG_COMPILE_LEVEL XDEBUG_LEVEL_NONE
#endif

#endif

/* XDEBUG.H style - this overrides the above, since it's more specific. Ideally, however, no make scripts should be using this unless they know what they're doing... */

#define XDEBUG_LEVEL_NONE     0u
#define XDEBUG_LEVEL_ERR1     1u
#define XDEBUG_LEVEL_ERR2     2u
#define XDEBUG_LEVEL_WARN1    3u
#define XDEBUG_LEVEL_WARN2    4u
#define XDEBUG_LEVEL_TRACE1   5u
#define XDEBUG_LEVEL_TRACE2   6u
#define XDEBUG_LEVEL_TRACE3   7u

#if defined(XDEBUG_CONFIG_COMPILE_LEVEL) && !defined(XDEBUG_INTERNAL_LEVELS_DEFINED)

#if (XDEBUG_CONFIG_COMPILE_LEVEL == XDEBUG_LEVEL_ERR1) || (XDEBUG_CONFIG_COMPILE_LEVEL == XDEBUG_LEVEL_ERR2)

#define XDEBUG_LEVEL_FATAL_ENABLE
#define XDEBUG_LEVEL_ERROR_ENABLE

#elif (XDEBUG_CONFIG_COMPILE_LEVEL == XDEBUG_LEVEL_WARN1)

#define XDEBUG_LEVEL_FATAL_ENABLE
#define XDEBUG_LEVEL_ERROR_ENABLE
#define XDEBUG_LEVEL_WARNING_ENABLE

#elif  (XDEBUG_CONFIG_COMPILE_LEVEL == XDEBUG_LEVEL_WARN2)

#define XDEBUG_LEVEL_FATAL_ENABLE
#define XDEBUG_LEVEL_ERROR_ENABLE
#define XDEBUG_LEVEL_WARNING_ENABLE
#define XDEBUG_LEVEL_CAUTION_ENABLE

#elif (XDEBUG_CONFIG_COMPILE_LEVEL == XDEBUG_LEVEL_TRACE1)

#define XDEBUG_LEVEL_FATAL_ENABLE
#define XDEBUG_LEVEL_ERROR_ENABLE
#define XDEBUG_LEVEL_WARNING_ENABLE
#define XDEBUG_LEVEL_CAUTION_ENABLE
#define XDEBUG_LEVEL_MILESTONE_ENABLE
#define XDEBUG_LEVEL_LOW_REPORT_ENABLE

#define XDEBUG_LEVEL_ALL_OLD_ENABLED

#elif (XDEBUG_CONFIG_COMPILE_LEVEL == XDEBUG_LEVEL_TRACE2) || (XDEBUG_CONFIG_COMPILE_LEVEL == XDEBUG_LEVEL_TRACE3)

#define XDEBUG_LEVEL_FATAL_ENABLE
#define XDEBUG_LEVEL_ERROR_ENABLE
#define XDEBUG_LEVEL_WARNING_ENABLE
#define XDEBUG_LEVEL_CAUTION_ENABLE
#define XDEBUG_LEVEL_MILESTONE_ENABLE
#define XDEBUG_LEVEL_LOW_REPORT_ENABLE
#define XDEBUG_LEVEL_HIGH_REPORT_ENABLE
#define XDEBUG_LEVEL_ALL_OLD_ENABLE
#define XDEBUG_LEVEL_API_ENABLE
#define XDEBUG_LEVEL_EAPI_ENABLE
#define XDEBUG_LEVEL_DEV_ENABLE

#elif (XDEBUG_CONFIG_COMPILE_LEVEL != XDEBUG_LEVEL_NONE)

#error Unknown value for XDEBUG_CONFIG_COMPILE_LEVEL

#endif											 /* XDEBUG_CONFIG_COMPILE_LEVEL == foo */

#endif											 /* XDEBUG_CONFIG_COMPILE_LEVEL */

/* Customized Levels -  these always override everything. This is the preferred way to customize debug. */
#if defined(XDEBUG_LEVEL_FATAL_DISABLE)
#undef XDEBUG_LEVEL_FATAL_ENABLED
#elif defined(XDEBUG_LEVEL_FATAL_ENABLE)
#define XDEBUG_LEVEL_FATAL_ENABLED
#endif

#if defined(XDEBUG_LEVEL_ERROR_DISABLE)
#undef XDEBUG_LEVEL_ERROR_ENABLED
#elif defined(XDEBUG_LEVEL_ERROR_ENABLE)
#define XDEBUG_LEVEL_ERROR_ENABLED
#endif

#if defined(XDEBUG_LEVEL_WARNING_DISABLE)
#undef XDEBUG_LEVEL_WARNING_ENABLED
#elif defined(XDEBUG_LEVEL_WARNING_ENABLE)
#define XDEBUG_LEVEL_WARNING_ENABLED
#endif

#if defined(XDEBUG_LEVEL_CAUTION_DISABLE)
#undef XDEBUG_LEVEL_CAUTION_ENABLED
#elif defined(XDEBUG_LEVEL_CAUTION_ENABLE)
#define XDEBUG_LEVEL_CAUTION_ENABLED
#endif

#if defined(XDEBUG_LEVEL_MILESTONE_DISABLE)
#undef XDEBUG_LEVEL_MILESTONE_ENABLED
#elif defined(XDEBUG_LEVEL_MILESTONE_ENABLE)
#define XDEBUG_LEVEL_MILESTONE_ENABLED
#endif

#if defined(XDEBUG_LEVEL_LOW_REPORT_DISABLE)
#undef XDEBUG_LEVEL_LOW_REPORT_ENABLED
#elif defined(XDEBUG_LEVEL_LOW_REPORT_ENABLE)
#define XDEBUG_LEVEL_LOW_REPORT_ENABLED
#endif

#if defined(XDEBUG_LEVEL_HIGH_REPORT_DISABLE)
#undef XDEBUG_LEVEL_HIGH_REPORT_ENABLED
#elif defined(XDEBUG_LEVEL_HIGH_REPORT_ENABLE)
#define XDEBUG_LEVEL_HIGH_REPORT_ENABLED
#endif

#if defined(XDEBUG_LEVEL_API_DISABLE)
#undef XDEBUG_LEVEL_API_ENABLED
#elif defined(XDEBUG_LEVEL_API_ENABLE)
#define XDEBUG_LEVEL_API_ENABLED
#endif

#if defined(XDEBUG_LEVEL_EAPI_DISABLE)
#undef XDEBUG_LEVEL_EAPI_ENABLED
#elif defined(XDEBUG_LEVEL_EAPI_ENABLE)
#define XDEBUG_LEVEL_EAPI_ENABLED
#endif

#if defined(XDEBUG_LEVEL_MSG_DISABLE)
#undef XDEBUG_LEVEL_MSG_ENABLED
#elif defined(XDEBUG_LEVEL_MSG_ENABLE)
#define XDEBUG_LEVEL_MSG_ENABLED
#endif

#if defined(XDEBUG_LEVEL_EVN_DISABLE)
#undef XDEBUG_LEVEL_EVN_ENABLED
#elif defined(XDEBUG_LEVEL_EVN_ENABLE)
#define XDEBUG_LEVEL_EVN_ENABLED
#endif

#if defined(XDEBUG_LEVEL_DEV_DISABLE)
#undef XDEBUG_LEVEL_DEV_ENABLED
#elif defined(XDEBUG_LEVEL_DEV_ENABLE)
#define XDEBUG_LEVEL_DEV_ENABLED
#endif

/* SYSTEM: Legacy Definitions, to allow xdebug_ng.h to completely replace xdebug.h and xdebug_api.h */
#ifndef XDEBUG_CONFIG_DIRECT_PRINTF
/* File */
	typedef struct XDEBUG_FILE_INFO_ {
		int             fileId;	 /* source file unique id within its group */
		char           *fileName;	/* file name string - to print in debug messages */
	void               *dummy;     /* Group + this struct */
	void               *dummy2;     /* Group + this struct */
	} XDEBUG_FILE_INFO;

	/* Function */
	typedef struct XDEBUG_FUNC_INFO_ {
		int             funcId;	 /* function unique id within its source file */
		char           *funcName;	/* function name string - to print in debug messages */
	} XDEBUG_FUNC_INFO;

	/* Message (new style; xdebug_ng.h) */
	typedef struct XDEBUG_MSG_INFO2_ {
		XUCHAR        **groupId; /* group info */
		XDEBUG_FILE_INFO *fileInfo;	/* source file info */
		XDEBUG_FUNC_INFO *funcInfo;	/* function info */
		void           *dummy;
	} XDEBUG_MSG_INFO2;

	/* Message (old style: xdebug.h) */
	typedef struct XDEBUG_MSG_INFO_ {
		XUCHAR         *groupId; /* group info */
		XDEBUG_FILE_INFO *fileInfo;	/* source file info */
		XDEBUG_FUNC_INFO *funcInfo;	/* function info */
		void           *dummy;
	} XDEBUG_MSG_INFO;

#endif                       /* !XDEBUG_CONFIG_DIRECT_PRINTF */

/* USER: Unit Test Prototype */
/* Typedef for the unit test functions. It should receive one unsigned long, and return nothing. This should be passed during registration (See REGISTER_COMP / XDEBUG_RegisterComp below), and will appear in the OSD Menu. If no unit test is available, XDEBUG_UNIT_TEST_NONE should be passed */

    typedef void    (*XDEBUG_UNIT_TEST) (unsigned long p1);
#define XDEBUG_UNIT_TEST_NONE (XDEBUG_UNIT_TEST)0

/* Debug compilation (since any debug must have FATAL prints defined) */
#ifdef XDEBUG_LEVEL_FATAL_ENABLED

#ifndef XDEBUG_CONFIG_DIRECT_PRINTF
	/*lint -save -e960 *//* Allow concatenating of more than one parameter */
/* USER: Define this once per component (in a .c file, not an .h) */
#define XDEBUG_DEFINE_VAR(comp) \
	XUCHAR _XDEBUG_##comp##_idx=0xFFu;

/* USER: Define this once per source file */
#define XDEBUG_DEFINE_FILE(file,comp) \
	extern XUCHAR _XDEBUG_##comp##_idx; \
	static XUCHAR * _XDEBUG_GROUP_ID = &_XDEBUG_##comp##_idx; \
    static XDEBUG_FILE_INFO _XDEBUG_FILE_NAME = {0, file, (void *) &_XDEBUG_GROUP_ID, (void *) &_XDEBUG_FILE_NAME};

/* USER: Define this once per function (or once per file globally...) */
#define XDEBUG_DEFINE_FUNC(func) \
	static XDEBUG_FUNC_INFO _XDEBUG_FUNC_INFO = {0, #func};\
	static XDEBUG_MSG_INFO2 _XDEBUG_MSG_INFO = {&_XDEBUG_GROUP_ID, &_XDEBUG_FILE_NAME, &_XDEBUG_FUNC_INFO, (void *) &_XDEBUG_MSG_INFO};
/*lint -restore */

/* USER: Registration. See the prototype of XDEBUG_RegisterComp for more details */
	/*lint -save -e960 *//* Allow concatenating of more than one parameter */
#define XDEBUG_REGISTER(comp,enabled,default_level,version_string,unit_test) \
	XDEBUG_RegisterComp(#comp,&_XDEBUG_##comp##_idx,enabled,default_level,version_string,unit_test)
/*lint -restore */

#else                        /* XDEBUG_CONFIG_DIRECT_PRINTF */

   typedef struct _XDEBUG_FILE_COMP_NAME {
       char *fileName;
       char *compName;
       void *dummy;
   } XDEBUG_FILE_COMP_NAME;

   typedef struct _XDEBUG_FUNC_NAME {
       char *funcName;
       void *dummy;
   } XDEBUG_FUNC_NAME;
#define XDEBUG_DEFINE_VAR(comp)
#define XDEBUG_DEFINE_FILE(file,comp) \
    static XDEBUG_FILE_COMP_NAME _XDEBUG_FILE_COMP_NAME={file,#comp,(void *)&_XDEBUG_FILE_COMP_NAME}; \
    static volatile unsigned char _XDEBUG_ABORT_FAILURE_VAR = 5;
#define XDEBUG_DEFINE_FUNC(func) \
    static XDEBUG_FUNC_NAME _XDEBUG_FUNC_NAME={#func, (void *)&_XDEBUG_FUNC_NAME};
#define XDEBUG_REGISTER(comp,enabled,default_level,version_string,unit_test) 0 

#endif                       /* XDEBUG_CONFIG_DIRECT_PRINTF */

#else												 /* !XDEBUG_LEVEL_FATAL_ENABLED */

#ifndef XDEBUG_CONFIG_DIRECT_PRINTF
	/*lint -save -e960 *//* Allow concatenating of more than one parameter */
#define XDEBUG_DEFINE_VAR(comp) \
	XUCHAR _XDEBUG_##comp##_idx=0xFFu;
#define XDEBUG_DEFINE_FILE(file,comp) \
    extern XUCHAR _XDEBUG_##comp##_idx;
	/*lint -restore */
#else                        /* XDEBUG_CONFIG_DIRECT_PRINTF */
#define XDEBUG_DEFINE_VAR(comp)
#define XDEBUG_DEFINE_FILE(file,comp)
#endif /* !XDEBUG_CONFIG_DIRECT_PRINTF */
#define XDEBUG_DEFINE_FUNC(func)

#ifndef XDEBUG_CONFIG_DIRECT_PRINTF

/* For a non-debug build, register the component as not outputting any debug. */
	/*lint -save -e960 *//* Allow concatenating of more than one parameter */
#define XDEBUG_REGISTER(comp,enabled,default_level,version_string,unit_test) \
	XDEBUG_RegisterComp(#comp,&_XDEBUG_##comp##_idx,XFALSE,XDEBUG_BIT_ID(XDEBUG_LEVEL_FATAL),version_string,unit_test)
	/*lint -restore */

#else                        /* XDEBUG_CONFIG_DIRECT_PRINTF */

#define XDEBUG_REGISTER(comp,enabled,default_level,version_string,unit_test) 0

#endif                       /* XDEBUG_CONFIG_DIRECT_PRINTF */
#endif											 /* !XDEBUG_LEVEL_FATAL_ENABLED */

/* USER: XDebug Trace Macros. They're all in the format XDEBUG_<level>_n, where 'n' is the number of parameters */
#ifdef XDEBUG_LEVEL_FATAL_ENABLED

#ifndef XDEBUG_CONFIG_DIRECT_PRINTF

#define XDEBUG_FATAL_0(flags,fmt) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_FATAL | (flags), fmt)
#define XDEBUG_FATAL_1(flags,fmt,p1) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_FATAL | (flags), fmt,p1)
#define XDEBUG_FATAL_2(flags,fmt,p1,p2) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_FATAL | (flags), fmt,p1,p2)
#define XDEBUG_FATAL_3(flags,fmt,p1,p2,p3) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_FATAL | (flags), fmt,p1,p2,p3)
#define XDEBUG_FATAL_4(flags,fmt,p1,p2,p3,p4) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_FATAL | (flags), fmt,p1,p2,p3,p4)
#define XDEBUG_FATAL_5(flags,fmt,p1,p2,p3,p4,p5) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_FATAL | (flags), fmt,p1,p2,p3,p4,p5)
#define XDEBUG_FATAL_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_FATAL | (flags), fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_FATAL_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_FATAL | (flags), fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_FATAL_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_FATAL | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_FATAL_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_FATAL | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_FATAL_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_FATAL | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#else /* !XDEBUG_CONFIG_DIRECT_PRINTF */

#define XDEBUG_FATAL_0(flags,fmt) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_CRIT "0000 ^00000000 !FTL -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__),(HALT(1))
#define XDEBUG_FATAL_1(flags,fmt,p1) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_CRIT "0000 ^00000000 !FTL -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1),(HALT(1))
#define XDEBUG_FATAL_2(flags,fmt,p1,p2) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_CRIT "0000 ^00000000 !FTL -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2),(HALT(1))
#define XDEBUG_FATAL_3(flags,fmt,p1,p2,p3) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_CRIT "0000 ^00000000 !FTL -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3),(HALT(1))
#define XDEBUG_FATAL_4(flags,fmt,p1,p2,p3,p4) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_CRIT "0000 ^00000000 !FTL -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4),(HALT(1))
#define XDEBUG_FATAL_5(flags,fmt,p1,p2,p3,p4,p5) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_CRIT "0000 ^00000000 !FTL -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5),(HALT(1))
#define XDEBUG_FATAL_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_CRIT "0000 ^00000000 !FTL -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6),(HALT(1))
#define XDEBUG_FATAL_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_CRIT "0000 ^00000000 !FTL -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7),(HALT(1))
#define XDEBUG_FATAL_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_CRIT "0000 ^00000000 !FTL -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8),(HALT(1))
#define XDEBUG_FATAL_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_CRIT "0000 ^00000000 !FTL -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9),(HALT(1))
#define XDEBUG_FATAL_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_CRIT "0000 ^00000000 !FTL -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10),(HALT(1))

#endif /* !XDEBUG_CONFIG_DIRECT_PRINTF */

#else
#define XDEBUG_FATAL_0(flags,fmt)
#define XDEBUG_FATAL_1(flags,fmt,p1)
#define XDEBUG_FATAL_2(flags,fmt,p1,p2)
#define XDEBUG_FATAL_3(flags,fmt,p1,p2,p3)
#define XDEBUG_FATAL_4(flags,fmt,p1,p2,p3,p4)
#define XDEBUG_FATAL_5(flags,fmt,p1,p2,p3,p4,p5)
#define XDEBUG_FATAL_6(flags,fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_FATAL_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_FATAL_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_FATAL_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_FATAL_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)
#endif

#ifdef XDEBUG_LEVEL_ERROR_ENABLED

#ifndef XDEBUG_CONFIG_DIRECT_PRINTF

#define XDEBUG_ERROR_0(flags,fmt) (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_ERROR | (flags), fmt)
#define XDEBUG_ERROR_1(flags,fmt,p1) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_ERROR | (flags), fmt,p1)
#define XDEBUG_ERROR_2(flags,fmt,p1,p2) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_ERROR | (flags), fmt,p1,p2)
#define XDEBUG_ERROR_3(flags,fmt,p1,p2,p3) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_ERROR | (flags), fmt,p1,p2,p3)
#define XDEBUG_ERROR_4(flags,fmt,p1,p2,p3,p4) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_ERROR | (flags), fmt,p1,p2,p3,p4)
#define XDEBUG_ERROR_5(flags,fmt,p1,p2,p3,p4,p5) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_ERROR | (flags), fmt,p1,p2,p3,p4,p5)
#define XDEBUG_ERROR_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_ERROR | (flags), fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_ERROR_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_ERROR | (flags), fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_ERROR_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_ERROR | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_ERROR_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_ERROR | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_ERROR_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_ERROR | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#else /* !XDEBUG_CONFIG_DIRECT_PRINTF */

#define XDEBUG_ERROR_0(flags,fmt) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_ERR "0000 ^00000000 !ERR -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__)
#define XDEBUG_ERROR_1(flags,fmt,p1) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_ERR "0000 ^00000000 !ERR -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1)
#define XDEBUG_ERROR_2(flags,fmt,p1,p2) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_ERR "0000 ^00000000 !ERR -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2)
#define XDEBUG_ERROR_3(flags,fmt,p1,p2,p3) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_ERR "0000 ^00000000 !ERR -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3)
#define XDEBUG_ERROR_4(flags,fmt,p1,p2,p3,p4) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_ERR "0000 ^00000000 !ERR -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4)
#define XDEBUG_ERROR_5(flags,fmt,p1,p2,p3,p4,p5) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_ERR "0000 ^00000000 !ERR -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5)
#define XDEBUG_ERROR_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_ERR "0000 ^00000000 !ERR -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6)
#define XDEBUG_ERROR_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_ERR "0000 ^00000000 !ERR -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_ERROR_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_ERR "0000 ^00000000 !ERR -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_ERROR_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_ERR "0000 ^00000000 !ERR -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_ERROR_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_ERR "0000 ^00000000 !ERR -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#endif /* !XDEBUG_CONFIG_DIRECT_PRINTF */
#else
#define XDEBUG_ERROR_0(flags,fmt)
#define XDEBUG_ERROR_1(flags,fmt,p1)
#define XDEBUG_ERROR_2(flags,fmt,p1,p2)
#define XDEBUG_ERROR_3(flags,fmt,p1,p2,p3)
#define XDEBUG_ERROR_4(flags,fmt,p1,p2,p3,p4)
#define XDEBUG_ERROR_5(flags,fmt,p1,p2,p3,p4,p5)
#define XDEBUG_ERROR_6(flags,fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_ERROR_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_ERROR_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_ERROR_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_ERROR_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)
#endif

#ifdef XDEBUG_LEVEL_WARNING_ENABLED

#ifndef XDEBUG_CONFIG_DIRECT_PRINTF

#define XDEBUG_WARNING_1(flags,fmt,p1) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_WARNING | (flags), fmt,p1)
#define XDEBUG_WARNING_2(flags,fmt,p1,p2) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_WARNING | (flags), fmt,p1,p2)
#define XDEBUG_WARNING_3(flags,fmt,p1,p2,p3) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_WARNING | (flags), fmt,p1,p2,p3)
#define XDEBUG_WARNING_4(flags,fmt,p1,p2,p3,p4) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_WARNING | (flags), fmt,p1,p2,p3,p4)
#define XDEBUG_WARNING_5(flags,fmt,p1,p2,p3,p4,p5) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_WARNING | (flags), fmt,p1,p2,p3,p4,p5)
#define XDEBUG_WARNING_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_WARNING | (flags), fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_WARNING_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_WARNING | (flags), fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_WARNING_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_WARNING | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_WARNING_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_WARNING | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_WARNING_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_WARNING | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)
#define XDEBUG_WARNING_0(flags,fmt) (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_WARNING | (flags), fmt)

#else /* !XDEBUG_CONFIG_DIRECT_PRINTF */

#define XDEBUG_WARNING_0(flags,fmt) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_WARNING "0000 ^00000000 !WRN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__)
#define XDEBUG_WARNING_1(flags,fmt,p1) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_WARNING "0000 ^00000000 !WRN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1)
#define XDEBUG_WARNING_2(flags,fmt,p1,p2) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_WARNING "0000 ^00000000 !WRN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2)
#define XDEBUG_WARNING_3(flags,fmt,p1,p2,p3) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_WARNING "0000 ^00000000 !WRN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3)
#define XDEBUG_WARNING_4(flags,fmt,p1,p2,p3,p4) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_WARNING "0000 ^00000000 !WRN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4)
#define XDEBUG_WARNING_5(flags,fmt,p1,p2,p3,p4,p5) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_WARNING "0000 ^00000000 !WRN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5)
#define XDEBUG_WARNING_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_WARNING "0000 ^00000000 !WRN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6)
#define XDEBUG_WARNING_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_WARNING "0000 ^00000000 !WRN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_WARNING_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_WARNING "0000 ^00000000 !WRN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_WARNING_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_WARNING "0000 ^00000000 !WRN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_WARNING_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_WARNING "0000 ^00000000 !WRN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#endif /* !XDEBUG_CONFIG_DIRECT_PRINTF */
#else
#define XDEBUG_WARNING_0(flags,fmt)
#define XDEBUG_WARNING_1(flags,fmt,p1)
#define XDEBUG_WARNING_2(flags,fmt,p1,p2)
#define XDEBUG_WARNING_3(flags,fmt,p1,p2,p3)
#define XDEBUG_WARNING_4(flags,fmt,p1,p2,p3,p4)
#define XDEBUG_WARNING_5(flags,fmt,p1,p2,p3,p4,p5)
#define XDEBUG_WARNING_6(flags,fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_WARNING_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_WARNING_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_WARNING_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_WARNING_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)
#endif

#ifdef XDEBUG_LEVEL_CAUTION_ENABLED

#ifndef XDEBUG_CONFIG_DIRECT_PRINTF

#define XDEBUG_CAUTION_0(flags,fmt) (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_CAUTION | (flags), fmt)
#define XDEBUG_CAUTION_1(flags,fmt,p1) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_CAUTION | (flags), fmt,p1)
#define XDEBUG_CAUTION_2(flags,fmt,p1,p2) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_CAUTION | (flags), fmt,p1,p2)
#define XDEBUG_CAUTION_3(flags,fmt,p1,p2,p3) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_CAUTION | (flags), fmt,p1,p2,p3)
#define XDEBUG_CAUTION_4(flags,fmt,p1,p2,p3,p4) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_CAUTION | (flags), fmt,p1,p2,p3,p4)
#define XDEBUG_CAUTION_5(flags,fmt,p1,p2,p3,p4,p5) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_CAUTION | (flags), fmt,p1,p2,p3,p4,p5)
#define XDEBUG_CAUTION_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_CAUTION | (flags), fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_CAUTION_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_CAUTION | (flags), fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_CAUTION_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_CAUTION | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_CAUTION_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_CAUTION | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_CAUTION_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_CAUTION | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#else /* !XDEBUG_CONFIG_DIRECT_PRINTF */

#define XDEBUG_CAUTION_0(flags,fmt) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !CTN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__)
#define XDEBUG_CAUTION_1(flags,fmt,p1) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !CTN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1)
#define XDEBUG_CAUTION_2(flags,fmt,p1,p2) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !CTN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2)
#define XDEBUG_CAUTION_3(flags,fmt,p1,p2,p3) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !CTN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3)
#define XDEBUG_CAUTION_4(flags,fmt,p1,p2,p3,p4) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !CTN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4)
#define XDEBUG_CAUTION_5(flags,fmt,p1,p2,p3,p4,p5) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !CTN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5)
#define XDEBUG_CAUTION_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !CTN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6)
#define XDEBUG_CAUTION_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !CTN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_CAUTION_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !CTN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_CAUTION_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !CTN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_CAUTION_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !CTN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#endif /* !XDEBUG_CONFIG_DIRECT_PRINTF */
#else
#define XDEBUG_CAUTION_0(flags,fmt)
#define XDEBUG_CAUTION_1(flags,fmt,p1)
#define XDEBUG_CAUTION_2(flags,fmt,p1,p2)
#define XDEBUG_CAUTION_3(flags,fmt,p1,p2,p3)
#define XDEBUG_CAUTION_4(flags,fmt,p1,p2,p3,p4)
#define XDEBUG_CAUTION_5(flags,fmt,p1,p2,p3,p4,p5)
#define XDEBUG_CAUTION_6(flags,fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_CAUTION_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_CAUTION_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_CAUTION_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_CAUTION_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)
#endif

#ifdef XDEBUG_LEVEL_MILESTONE_ENABLED

#ifndef XDEBUG_CONFIG_DIRECT_PRINTF

#define XDEBUG_MILESTONE_0(flags,fmt) (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_MILESTONE | (flags), fmt)
#define XDEBUG_MILESTONE_1(flags,fmt,p1) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_MILESTONE | (flags), fmt,p1)
#define XDEBUG_MILESTONE_2(flags,fmt,p1,p2) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_MILESTONE | (flags), fmt,p1,p2)
#define XDEBUG_MILESTONE_3(flags,fmt,p1,p2,p3) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_MILESTONE | (flags), fmt,p1,p2,p3)
#define XDEBUG_MILESTONE_4(flags,fmt,p1,p2,p3,p4) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_MILESTONE | (flags), fmt,p1,p2,p3,p4)
#define XDEBUG_MILESTONE_5(flags,fmt,p1,p2,p3,p4,p5) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_MILESTONE | (flags), fmt,p1,p2,p3,p4,p5)
#define XDEBUG_MILESTONE_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_MILESTONE | (flags), fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_MILESTONE_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_MILESTONE | (flags), fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_MILESTONE_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_MILESTONE | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_MILESTONE_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_MILESTONE | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_MILESTONE_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_MILESTONE | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#else /* !XDEBUG_CONFIG_DIRECT_PRINTF */

#define XDEBUG_MILESTONE_0(flags,fmt) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !MIL -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__)
#define XDEBUG_MILESTONE_1(flags,fmt,p1) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !MIL -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1)
#define XDEBUG_MILESTONE_2(flags,fmt,p1,p2) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !MIL -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2)
#define XDEBUG_MILESTONE_3(flags,fmt,p1,p2,p3) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !MIL -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3)
#define XDEBUG_MILESTONE_4(flags,fmt,p1,p2,p3,p4) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !MIL -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4)
#define XDEBUG_MILESTONE_5(flags,fmt,p1,p2,p3,p4,p5) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !MIL -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5)
#define XDEBUG_MILESTONE_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !MIL -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6)
#define XDEBUG_MILESTONE_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !MIL -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_MILESTONE_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !MIL -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_MILESTONE_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !MIL -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_MILESTONE_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !MIL -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#endif /* !XDEBUG_CONFIG_DIRECT_PRINTF */
#else
#define XDEBUG_MILESTONE_0(flags,fmt)
#define XDEBUG_MILESTONE_1(flags,fmt,p1)
#define XDEBUG_MILESTONE_2(flags,fmt,p1,p2)
#define XDEBUG_MILESTONE_3(flags,fmt,p1,p2,p3)
#define XDEBUG_MILESTONE_4(flags,fmt,p1,p2,p3,p4)
#define XDEBUG_MILESTONE_5(flags,fmt,p1,p2,p3,p4,p5)
#define XDEBUG_MILESTONE_6(flags,fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_MILESTONE_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_MILESTONE_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_MILESTONE_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_MILESTONE_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)
#endif

#ifdef XDEBUG_LEVEL_LOW_REPORT_ENABLED

#ifndef XDEBUG_CONFIG_DIRECT_PRINTF

#define XDEBUG_LOW_REPORT_0(flags,fmt) (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_LOW_REPORT | (flags), fmt)
#define XDEBUG_LOW_REPORT_1(flags,fmt,p1) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_LOW_REPORT | (flags), fmt,p1)
#define XDEBUG_LOW_REPORT_2(flags,fmt,p1,p2) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_LOW_REPORT | (flags), fmt,p1,p2)
#define XDEBUG_LOW_REPORT_3(flags,fmt,p1,p2,p3) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_LOW_REPORT | (flags), fmt,p1,p2,p3)
#define XDEBUG_LOW_REPORT_4(flags,fmt,p1,p2,p3,p4) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_LOW_REPORT | (flags), fmt,p1,p2,p3,p4)
#define XDEBUG_LOW_REPORT_5(flags,fmt,p1,p2,p3,p4,p5) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_LOW_REPORT | (flags), fmt,p1,p2,p3,p4,p5)
#define XDEBUG_LOW_REPORT_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_LOW_REPORT | (flags), fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_LOW_REPORT_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_LOW_REPORT | (flags), fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_LOW_REPORT_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_LOW_REPORT | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_LOW_REPORT_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_LOW_REPORT | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_LOW_REPORT_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_LOW_REPORT | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#else /* !XDEBUG_CONFIG_DIRECT_PRINTF */

#define XDEBUG_LOW_REPORT_0(flags,fmt) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__)
#define XDEBUG_LOW_REPORT_1(flags,fmt,p1) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1)
#define XDEBUG_LOW_REPORT_2(flags,fmt,p1,p2) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2)
#define XDEBUG_LOW_REPORT_3(flags,fmt,p1,p2,p3) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3)
#define XDEBUG_LOW_REPORT_4(flags,fmt,p1,p2,p3,p4) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4)
#define XDEBUG_LOW_REPORT_5(flags,fmt,p1,p2,p3,p4,p5) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5)
#define XDEBUG_LOW_REPORT_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6)
#define XDEBUG_LOW_REPORT_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_LOW_REPORT_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_LOW_REPORT_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_LOW_REPORT_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !LO  -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#endif /* !XDEBUG_CONFIG_DIRECT_PRINTF */
#else
#define XDEBUG_LOW_REPORT_0(flags,fmt)
#define XDEBUG_LOW_REPORT_1(flags,fmt,p1)
#define XDEBUG_LOW_REPORT_2(flags,fmt,p1,p2)
#define XDEBUG_LOW_REPORT_3(flags,fmt,p1,p2,p3)
#define XDEBUG_LOW_REPORT_4(flags,fmt,p1,p2,p3,p4)
#define XDEBUG_LOW_REPORT_5(flags,fmt,p1,p2,p3,p4,p5)
#define XDEBUG_LOW_REPORT_6(flags,fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_LOW_REPORT_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_LOW_REPORT_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_LOW_REPORT_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_LOW_REPORT_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)
#endif

#ifdef XDEBUG_LEVEL_HIGH_REPORT_ENABLED

#ifndef XDEBUG_CONFIG_DIRECT_PRINTF

#define XDEBUG_HIGH_REPORT_0(flags,fmt) (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_HIGH_REPORT | (flags), fmt)
#define XDEBUG_HIGH_REPORT_1(flags,fmt,p1) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_HIGH_REPORT | (flags), fmt,p1)
#define XDEBUG_HIGH_REPORT_2(flags,fmt,p1,p2) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_HIGH_REPORT | (flags), fmt,p1,p2)
#define XDEBUG_HIGH_REPORT_3(flags,fmt,p1,p2,p3) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_HIGH_REPORT | (flags), fmt,p1,p2,p3)
#define XDEBUG_HIGH_REPORT_4(flags,fmt,p1,p2,p3,p4) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_HIGH_REPORT | (flags), fmt,p1,p2,p3,p4)
#define XDEBUG_HIGH_REPORT_5(flags,fmt,p1,p2,p3,p4,p5) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_HIGH_REPORT | (flags), fmt,p1,p2,p3,p4,p5)
#define XDEBUG_HIGH_REPORT_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_HIGH_REPORT | (flags), fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_HIGH_REPORT_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_HIGH_REPORT | (flags), fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_HIGH_REPORT_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_HIGH_REPORT | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_HIGH_REPORT_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_HIGH_REPORT | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_HIGH_REPORT_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_HIGH_REPORT | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#else /* !XDEBUG_CONFIG_DIRECT_PRINTF */

#define XDEBUG_HIGH_REPORT_0(flags,fmt) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !HI  -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__)
#define XDEBUG_HIGH_REPORT_1(flags,fmt,p1) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !HI  -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1)
#define XDEBUG_HIGH_REPORT_2(flags,fmt,p1,p2) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !HI  -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2)
#define XDEBUG_HIGH_REPORT_3(flags,fmt,p1,p2,p3) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !HI  -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3)
#define XDEBUG_HIGH_REPORT_4(flags,fmt,p1,p2,p3,p4) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !HI  -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4)
#define XDEBUG_HIGH_REPORT_5(flags,fmt,p1,p2,p3,p4,p5) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !HI  -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5)
#define XDEBUG_HIGH_REPORT_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !HI  -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6)
#define XDEBUG_HIGH_REPORT_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !HI  -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_HIGH_REPORT_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !HI  -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_HIGH_REPORT_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !HI  -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_HIGH_REPORT_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !HI  -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#endif /* !XDEBUG_CONFIG_DIRECT_PRINTF */
#else
#define XDEBUG_HIGH_REPORT_0(flags,fmt)
#define XDEBUG_HIGH_REPORT_1(flags,fmt,p1)
#define XDEBUG_HIGH_REPORT_2(flags,fmt,p1,p2)
#define XDEBUG_HIGH_REPORT_3(flags,fmt,p1,p2,p3)
#define XDEBUG_HIGH_REPORT_4(flags,fmt,p1,p2,p3,p4)
#define XDEBUG_HIGH_REPORT_5(flags,fmt,p1,p2,p3,p4,p5)
#define XDEBUG_HIGH_REPORT_6(flags,fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_HIGH_REPORT_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_HIGH_REPORT_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_HIGH_REPORT_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_HIGH_REPORT_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)
#endif

#ifdef XDEBUG_LEVEL_API_ENABLED

#ifndef XDEBUG_CONFIG_DIRECT_PRINTF

#define XDEBUG_API_0(flags,fmt) (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), fmt)
#define XDEBUG_API_1(flags,fmt,p1) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), fmt,p1)
#define XDEBUG_API_2(flags,fmt,p1,p2) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), fmt,p1,p2)
#define XDEBUG_API_3(flags,fmt,p1,p2,p3) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), fmt,p1,p2,p3)
#define XDEBUG_API_4(flags,fmt,p1,p2,p3,p4) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), fmt,p1,p2,p3,p4)
#define XDEBUG_API_5(flags,fmt,p1,p2,p3,p4,p5) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), fmt,p1,p2,p3,p4,p5)
#define XDEBUG_API_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_API_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_API_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_API_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_API_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#define XDEBUG_APIENTER_0(flags,fmt) (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), "ENTER: " fmt)
#define XDEBUG_APIENTER_1(flags,fmt,p1) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), "ENTER: " fmt,p1)
#define XDEBUG_APIENTER_2(flags,fmt,p1,p2) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), "ENTER: " fmt,p1,p2)
#define XDEBUG_APIENTER_3(flags,fmt,p1,p2,p3) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), "ENTER: " fmt,p1,p2,p3)
#define XDEBUG_APIENTER_4(flags,fmt,p1,p2,p3,p4) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), "ENTER: " fmt,p1,p2,p3,p4)
#define XDEBUG_APIENTER_5(flags,fmt,p1,p2,p3,p4,p5) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), "ENTER: " fmt,p1,p2,p3,p4,p5)
#define XDEBUG_APIENTER_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), "ENTER: " fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_APIENTER_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), "ENTER: " fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_APIENTER_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), "ENTER: " fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_APIENTER_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), "ENTER: " fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_APIENTER_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), "ENTER: " fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#define XDEBUG_APIEXIT_0(flags,fmt) (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), "EXIT: " fmt)
#define XDEBUG_APIEXIT_1(flags,fmt,p1) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), "EXIT: " fmt,p1)
#define XDEBUG_APIEXIT_2(flags,fmt,p1,p2) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), "EXIT: " fmt,p1,p2)
#define XDEBUG_APIEXIT_3(flags,fmt,p1,p2,p3) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), "EXIT: " fmt,p1,p2,p3)
#define XDEBUG_APIEXIT_4(flags,fmt,p1,p2,p3,p4) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), "EXIT: " fmt,p1,p2,p3,p4)
#define XDEBUG_APIEXIT_5(flags,fmt,p1,p2,p3,p4,p5) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), "EXIT: " fmt,p1,p2,p3,p4,p5)
#define XDEBUG_APIEXIT_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), "EXIT: " fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_APIEXIT_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), "EXIT: " fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_APIEXIT_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), "EXIT: " fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_APIEXIT_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), "EXIT: " fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_APIEXIT_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_API | (flags), "EXIT: " fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#else /* !XDEBUG_CONFIG_DIRECT_PRINTF */

#define XDEBUG_API_0(flags,fmt) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__)
#define XDEBUG_API_1(flags,fmt,p1) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1)
#define XDEBUG_API_2(flags,fmt,p1,p2) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2)
#define XDEBUG_API_3(flags,fmt,p1,p2,p3) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3)
#define XDEBUG_API_4(flags,fmt,p1,p2,p3,p4) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4)
#define XDEBUG_API_5(flags,fmt,p1,p2,p3,p4,p5) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5)
#define XDEBUG_API_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6)
#define XDEBUG_API_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_API_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_API_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_API_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#define XDEBUG_APIENTER_0(flags,fmt) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__)
#define XDEBUG_APIENTER_1(flags,fmt,p1) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1)
#define XDEBUG_APIENTER_2(flags,fmt,p1,p2) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2)
#define XDEBUG_APIENTER_3(flags,fmt,p1,p2,p3) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3)
#define XDEBUG_APIENTER_4(flags,fmt,p1,p2,p3,p4) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4)
#define XDEBUG_APIENTER_5(flags,fmt,p1,p2,p3,p4,p5) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5)
#define XDEBUG_APIENTER_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6)
#define XDEBUG_APIENTER_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_APIENTER_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_APIENTER_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_APIENTER_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#define XDEBUG_APIEXIT_0(flags,fmt) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__)
#define XDEBUG_APIEXIT_1(flags,fmt,p1) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1)
#define XDEBUG_APIEXIT_2(flags,fmt,p1,p2) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2)
#define XDEBUG_APIEXIT_3(flags,fmt,p1,p2,p3) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3)
#define XDEBUG_APIEXIT_4(flags,fmt,p1,p2,p3,p4) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4)
#define XDEBUG_APIEXIT_5(flags,fmt,p1,p2,p3,p4,p5) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5)
#define XDEBUG_APIEXIT_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6)
#define XDEBUG_APIEXIT_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_APIEXIT_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_APIEXIT_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_APIEXIT_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !API -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#endif /* !XDEBUG_CONFIG_DIRECT_PRINTF */

#else

#define XDEBUG_API_0(flags,fmt)
#define XDEBUG_API_1(flags,fmt,p1)
#define XDEBUG_API_2(flags,fmt,p1,p2)
#define XDEBUG_API_3(flags,fmt,p1,p2,p3)
#define XDEBUG_API_4(flags,fmt,p1,p2,p3,p4)
#define XDEBUG_API_5(flags,fmt,p1,p2,p3,p4,p5)
#define XDEBUG_API_6(flags,fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_API_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_API_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_API_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_API_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#define XDEBUG_APIENTER_0(flags,fmt)
#define XDEBUG_APIENTER_1(flags,fmt,p1)
#define XDEBUG_APIENTER_2(flags,fmt,p1,p2)
#define XDEBUG_APIENTER_3(flags,fmt,p1,p2,p3)
#define XDEBUG_APIENTER_4(flags,fmt,p1,p2,p3,p4)
#define XDEBUG_APIENTER_5(flags,fmt,p1,p2,p3,p4,p5)
#define XDEBUG_APIENTER_6(flags,fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_APIENTER_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_APIENTER_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_APIENTER_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_APIENTER_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#define XDEBUG_APIEXIT_0(flags,fmt)
#define XDEBUG_APIEXIT_1(flags,fmt,p1)
#define XDEBUG_APIEXIT_2(flags,fmt,p1,p2)
#define XDEBUG_APIEXIT_3(flags,fmt,p1,p2,p3)
#define XDEBUG_APIEXIT_4(flags,fmt,p1,p2,p3,p4)
#define XDEBUG_APIEXIT_5(flags,fmt,p1,p2,p3,p4,p5)
#define XDEBUG_APIEXIT_6(flags,fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_APIEXIT_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_APIEXIT_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_APIEXIT_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_APIEXIT_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#endif

#ifdef XDEBUG_LEVEL_EAPI_ENABLED

#ifndef XDEBUG_CONFIG_DIRECT_PRINTF

#define XDEBUG_EAPI_0(flags,fmt) (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), fmt)
#define XDEBUG_EAPI_1(flags,fmt,p1) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), fmt,p1)
#define XDEBUG_EAPI_2(flags,fmt,p1,p2) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), fmt,p1,p2)
#define XDEBUG_EAPI_3(flags,fmt,p1,p2,p3) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), fmt,p1,p2,p3)
#define XDEBUG_EAPI_4(flags,fmt,p1,p2,p3,p4) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), fmt,p1,p2,p3,p4)
#define XDEBUG_EAPI_5(flags,fmt,p1,p2,p3,p4,p5) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), fmt,p1,p2,p3,p4,p5)
#define XDEBUG_EAPI_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_EAPI_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_EAPI_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_EAPI_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_EAPI_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#define XDEBUG_EAPIENTER_0(flags,fmt) (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "ENTER: " fmt)
#define XDEBUG_EAPIENTER_1(flags,fmt,p1) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "ENTER: " fmt,p1)
#define XDEBUG_EAPIENTER_2(flags,fmt,p1,p2) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "ENTER: " fmt,p1,p2)
#define XDEBUG_EAPIENTER_3(flags,fmt,p1,p2,p3) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "ENTER: " fmt,p1,p2,p3)
#define XDEBUG_EAPIENTER_4(flags,fmt,p1,p2,p3,p4) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "ENTER: " fmt,p1,p2,p3,p4)
#define XDEBUG_EAPIENTER_5(flags,fmt,p1,p2,p3,p4,p5) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "ENTER: " fmt,p1,p2,p3,p4,p5)
#define XDEBUG_EAPIENTER_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "ENTER: " fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_EAPIENTER_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "ENTER: " fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_EAPIENTER_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "ENTER: " fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_EAPIENTER_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "ENTER: " fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_EAPIENTER_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "ENTER: " fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#define XDEBUG_EAPIEXIT_0(flags,fmt) (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "EXIT: " fmt)
#define XDEBUG_EAPIEXIT_1(flags,fmt,p1) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "EXIT: " fmt,p1)
#define XDEBUG_EAPIEXIT_2(flags,fmt,p1,p2) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "EXIT: " fmt,p1,p2)
#define XDEBUG_EAPIEXIT_3(flags,fmt,p1,p2,p3) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "EXIT: " fmt,p1,p2,p3)
#define XDEBUG_EAPIEXIT_4(flags,fmt,p1,p2,p3,p4) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "EXIT: " fmt,p1,p2,p3,p4)
#define XDEBUG_EAPIEXIT_5(flags,fmt,p1,p2,p3,p4,p5) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "EXIT: " fmt,p1,p2,p3,p4,p5)
#define XDEBUG_EAPIEXIT_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "EXIT: " fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_EAPIEXIT_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "EXIT: " fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_EAPIEXIT_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "EXIT: " fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_EAPIEXIT_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "EXIT: " fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_EAPIEXIT_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "EXIT: " fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#define XDEBUG_EXTBEFORE_0(flags,fmt) (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "BEFORE: : " fmt)
#define XDEBUG_EXTBEFORE_1(flags,fmt,p1) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "BEFORE: : " fmt,p1)
#define XDEBUG_EXTBEFORE_2(flags,fmt,p1,p2) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "BEFORE: : " fmt,p1,p2)
#define XDEBUG_EXTBEFORE_3(flags,fmt,p1,p2,p3) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "BEFORE: : " fmt,p1,p2,p3)
#define XDEBUG_EXTBEFORE_4(flags,fmt,p1,p2,p3,p4) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "BEFORE: : " fmt,p1,p2,p3,p4)
#define XDEBUG_EXTBEFORE_5(flags,fmt,p1,p2,p3,p4,p5) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "BEFORE: : " fmt,p1,p2,p3,p4,p5)
#define XDEBUG_EXTBEFORE_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "BEFORE: : " fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_EXTBEFORE_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "BEFORE: : " fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_EXTBEFORE_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "BEFORE: : " fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_EXTBEFORE_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "BEFORE: : " fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_EXTBEFORE_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "BEFORE: : " fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#define XDEBUG_EXTAFTER_0(flags,fmt) (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "AFTER: : " fmt)
#define XDEBUG_EXTAFTER_1(flags,fmt,p1) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "AFTER: : " fmt,p1)
#define XDEBUG_EXTAFTER_2(flags,fmt,p1,p2) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "AFTER: : " fmt,p1,p2)
#define XDEBUG_EXTAFTER_3(flags,fmt,p1,p2,p3) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "AFTER: : " fmt,p1,p2,p3)
#define XDEBUG_EXTAFTER_4(flags,fmt,p1,p2,p3,p4) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "AFTER: : " fmt,p1,p2,p3,p4)
#define XDEBUG_EXTAFTER_5(flags,fmt,p1,p2,p3,p4,p5) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "AFTER: : " fmt,p1,p2,p3,p4,p5)
#define XDEBUG_EXTAFTER_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "AFTER: : " fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_EXTAFTER_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "AFTER: : " fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_EXTAFTER_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "AFTER: : " fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_EXTAFTER_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "AFTER: : " fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_EXTAFTER_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EAPI | (flags), "AFTER: : " fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)
#else                        /* !XDEBUG_CONFIG_DIRECT_PRINTF */

#define XDEBUG_EAPI_0(flags,fmt) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__)
#define XDEBUG_EAPI_1(flags,fmt,p1) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1)
#define XDEBUG_EAPI_2(flags,fmt,p1,p2) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2)
#define XDEBUG_EAPI_3(flags,fmt,p1,p2,p3) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3)
#define XDEBUG_EAPI_4(flags,fmt,p1,p2,p3,p4) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4)
#define XDEBUG_EAPI_5(flags,fmt,p1,p2,p3,p4,p5) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5)
#define XDEBUG_EAPI_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6)
#define XDEBUG_EAPI_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_EAPI_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_EAPI_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_EAPI_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#define XDEBUG_EAPIENTER_0(flags,fmt) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__)
#define XDEBUG_EAPIENTER_1(flags,fmt,p1) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1)
#define XDEBUG_EAPIENTER_2(flags,fmt,p1,p2) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2)
#define XDEBUG_EAPIENTER_3(flags,fmt,p1,p2,p3) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3)
#define XDEBUG_EAPIENTER_4(flags,fmt,p1,p2,p3,p4) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4)
#define XDEBUG_EAPIENTER_5(flags,fmt,p1,p2,p3,p4,p5) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5)
#define XDEBUG_EAPIENTER_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6)
#define XDEBUG_EAPIENTER_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_EAPIENTER_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_EAPIENTER_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_EAPIENTER_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "ENTER: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#define XDEBUG_EAPIEXIT_0(flags,fmt) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__)
#define XDEBUG_EAPIEXIT_1(flags,fmt,p1) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1)
#define XDEBUG_EAPIEXIT_2(flags,fmt,p1,p2) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2)
#define XDEBUG_EAPIEXIT_3(flags,fmt,p1,p2,p3) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3)
#define XDEBUG_EAPIEXIT_4(flags,fmt,p1,p2,p3,p4) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4)
#define XDEBUG_EAPIEXIT_5(flags,fmt,p1,p2,p3,p4,p5) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5)
#define XDEBUG_EAPIEXIT_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6)
#define XDEBUG_EAPIEXIT_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_EAPIEXIT_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_EAPIEXIT_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_EAPIEXIT_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "EXIT: " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#define XDEBUG_EXTBEFORE_0(flags,fmt) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "BEFORE: : " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__)
#define XDEBUG_EXTBEFORE_1(flags,fmt,p1) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "BEFORE: : " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1)
#define XDEBUG_EXTBEFORE_2(flags,fmt,p1,p2) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "BEFORE: : " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2)
#define XDEBUG_EXTBEFORE_3(flags,fmt,p1,p2,p3) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "BEFORE: : " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3)
#define XDEBUG_EXTBEFORE_4(flags,fmt,p1,p2,p3,p4) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "BEFORE: : " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4)
#define XDEBUG_EXTBEFORE_5(flags,fmt,p1,p2,p3,p4,p5) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "BEFORE: : " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5)
#define XDEBUG_EXTBEFORE_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "BEFORE: : " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6)
#define XDEBUG_EXTBEFORE_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "BEFORE: : " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_EXTBEFORE_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "BEFORE: : " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_EXTBEFORE_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "BEFORE: : " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_EXTBEFORE_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "BEFORE: : " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#define XDEBUG_EXTAFTER_0(flags,fmt) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "AFTER: : " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__)
#define XDEBUG_EXTAFTER_1(flags,fmt,p1) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "AFTER: : " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1)
#define XDEBUG_EXTAFTER_2(flags,fmt,p1,p2) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "AFTER: : " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2)
#define XDEBUG_EXTAFTER_3(flags,fmt,p1,p2,p3) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "AFTER: : " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3)
#define XDEBUG_EXTAFTER_4(flags,fmt,p1,p2,p3,p4) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "AFTER: : " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4)
#define XDEBUG_EXTAFTER_5(flags,fmt,p1,p2,p3,p4,p5) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "AFTER: : " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5)
#define XDEBUG_EXTAFTER_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "AFTER: : " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6)
#define XDEBUG_EXTAFTER_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "AFTER: : " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_EXTAFTER_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "AFTER: : " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_EXTAFTER_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "AFTER: : " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_EXTAFTER_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF(KERN_NOTICE "0000 ^00000000 !EAPI -%-4s <F:%s P:%s L:%d >" "AFTER: : " fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#endif                       /* !XDEBUG_CONFIG_DIRECT_PRINTF */

#else

#define XDEBUG_EAPI_0(flags,fmt)
#define XDEBUG_EAPI_1(flags,fmt,p1)
#define XDEBUG_EAPI_2(flags,fmt,p1,p2)
#define XDEBUG_EAPI_3(flags,fmt,p1,p2,p3)
#define XDEBUG_EAPI_4(flags,fmt,p1,p2,p3,p4)
#define XDEBUG_EAPI_5(flags,fmt,p1,p2,p3,p4,p5)
#define XDEBUG_EAPI_6(flags,fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_EAPI_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_EAPI_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_EAPI_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_EAPI_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#define XDEBUG_EAPIENTER_0(flags,fmt)
#define XDEBUG_EAPIENTER_1(flags,fmt,p1)
#define XDEBUG_EAPIENTER_2(flags,fmt,p1,p2)
#define XDEBUG_EAPIENTER_3(flags,fmt,p1,p2,p3)
#define XDEBUG_EAPIENTER_4(flags,fmt,p1,p2,p3,p4)
#define XDEBUG_EAPIENTER_5(flags,fmt,p1,p2,p3,p4,p5)
#define XDEBUG_EAPIENTER_6(flags,fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_EAPIENTER_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_EAPIENTER_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_EAPIENTER_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_EAPIENTER_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#define XDEBUG_EAPIEXIT_0(flags,fmt)
#define XDEBUG_EAPIEXIT_1(flags,fmt,p1)
#define XDEBUG_EAPIEXIT_2(flags,fmt,p1,p2)
#define XDEBUG_EAPIEXIT_3(flags,fmt,p1,p2,p3)
#define XDEBUG_EAPIEXIT_4(flags,fmt,p1,p2,p3,p4)
#define XDEBUG_EAPIEXIT_5(flags,fmt,p1,p2,p3,p4,p5)
#define XDEBUG_EAPIEXIT_6(flags,fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_EAPIEXIT_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_EAPIEXIT_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_EAPIEXIT_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_EAPIEXIT_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#define XDEBUG_EXTBEFORE_0(flags,fmt)
#define XDEBUG_EXTBEFORE_1(flags,fmt,p1)
#define XDEBUG_EXTBEFORE_2(flags,fmt,p1,p2)
#define XDEBUG_EXTBEFORE_3(flags,fmt,p1,p2,p3)
#define XDEBUG_EXTBEFORE_4(flags,fmt,p1,p2,p3,p4)
#define XDEBUG_EXTBEFORE_5(flags,fmt,p1,p2,p3,p4,p5)
#define XDEBUG_EXTBEFORE_6(flags,fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_EXTBEFORE_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_EXTBEFORE_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_EXTBEFORE_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_EXTBEFORE_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#define XDEBUG_EXTAFTER_0(flags,fmt)
#define XDEBUG_EXTAFTER_1(flags,fmt,p1)
#define XDEBUG_EXTAFTER_2(flags,fmt,p1,p2)
#define XDEBUG_EXTAFTER_3(flags,fmt,p1,p2,p3)
#define XDEBUG_EXTAFTER_4(flags,fmt,p1,p2,p3,p4)
#define XDEBUG_EXTAFTER_5(flags,fmt,p1,p2,p3,p4,p5)
#define XDEBUG_EXTAFTER_6(flags,fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_EXTAFTER_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_EXTAFTER_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_EXTAFTER_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_EXTAFTER_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#endif

#ifdef XDEBUG_LEVEL_EVN_ENABLED

#ifndef XDEBUG_CONFIG_DIRECT_PRINTF

#define XDEBUG_EVN_0(flags,fmt) (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EVN | (flags), fmt)
#define XDEBUG_EVN_1(flags,fmt,p1) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EVN | (flags), fmt,p1)
#define XDEBUG_EVN_2(flags,fmt,p1,p2) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EVN | (flags), fmt,p1,p2)
#define XDEBUG_EVN_3(flags,fmt,p1,p2,p3) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EVN | (flags), fmt,p1,p2,p3)
#define XDEBUG_EVN_4(flags,fmt,p1,p2,p3,p4) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EVN | (flags), fmt,p1,p2,p3,p4)
#define XDEBUG_EVN_5(flags,fmt,p1,p2,p3,p4,p5) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EVN | (flags), fmt,p1,p2,p3,p4,p5)
#define XDEBUG_EVN_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EVN | (flags), fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_EVN_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EVN | (flags), fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_EVN_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EVN | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_EVN_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EVN | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_EVN_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_EVN | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#else /* !XDEBUG_CONFIG_DIRECT_PRINTF */

#define XDEBUG_EVN_0(flags,fmt) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !EVN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__)
#define XDEBUG_EVN_1(flags,fmt,p1) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !EVN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1)
#define XDEBUG_EVN_2(flags,fmt,p1,p2) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !EVN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2)
#define XDEBUG_EVN_3(flags,fmt,p1,p2,p3) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !EVN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3)
#define XDEBUG_EVN_4(flags,fmt,p1,p2,p3,p4) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !EVN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4)
#define XDEBUG_EVN_5(flags,fmt,p1,p2,p3,p4,p5) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !EVN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5)
#define XDEBUG_EVN_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !EVN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6)
#define XDEBUG_EVN_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !EVN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_EVN_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !EVN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_EVN_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !EVN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_EVN_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !EVN -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#endif /* !XDEBUG_CONFIG_DIRECT_PRINTF */
#else
#define XDEBUG_EVN_0(flags,fmt)
#define XDEBUG_EVN_1(flags,fmt,p1)
#define XDEBUG_EVN_2(flags,fmt,p1,p2)
#define XDEBUG_EVN_3(flags,fmt,p1,p2,p3)
#define XDEBUG_EVN_4(flags,fmt,p1,p2,p3,p4)
#define XDEBUG_EVN_5(flags,fmt,p1,p2,p3,p4,p5)
#define XDEBUG_EVN_6(flags,fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_EVN_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_EVN_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_EVN_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_EVN_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)
#endif

#ifdef XDEBUG_LEVEL_MSG_ENABLED

#ifndef XDEBUG_CONFIG_DIRECT_PRINTF

#define XDEBUG_MSG_0(flags,fmt) (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_MSG | (flags), fmt)
#define XDEBUG_MSG_1(flags,fmt,p1) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_MSG | (flags), fmt,p1)
#define XDEBUG_MSG_2(flags,fmt,p1,p2) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_MSG | (flags), fmt,p1,p2)
#define XDEBUG_MSG_3(flags,fmt,p1,p2,p3) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_MSG | (flags), fmt,p1,p2,p3)
#define XDEBUG_MSG_4(flags,fmt,p1,p2,p3,p4) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_MSG | (flags), fmt,p1,p2,p3,p4)
#define XDEBUG_MSG_5(flags,fmt,p1,p2,p3,p4,p5) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_MSG | (flags), fmt,p1,p2,p3,p4,p5)
#define XDEBUG_MSG_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_MSG | (flags), fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_MSG_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_MSG | (flags), fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_MSG_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_MSG | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_MSG_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_MSG | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_MSG_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
	(void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_MSG | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#else /* !XDEBUG_CONFIG_DIRECT_PRINTF */

#define XDEBUG_MSG_0(flags,fmt) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !MSG -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__)
#define XDEBUG_MSG_1(flags,fmt,p1) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !MSG -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1)
#define XDEBUG_MSG_2(flags,fmt,p1,p2) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !MSG -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2)
#define XDEBUG_MSG_3(flags,fmt,p1,p2,p3) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !MSG -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3)
#define XDEBUG_MSG_4(flags,fmt,p1,p2,p3,p4) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !MSG -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4)
#define XDEBUG_MSG_5(flags,fmt,p1,p2,p3,p4,p5) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !MSG -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5)
#define XDEBUG_MSG_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !MSG -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6)
#define XDEBUG_MSG_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !MSG -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_MSG_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !MSG -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_MSG_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !MSG -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_MSG_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
	(void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !MSG -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#endif /* !XDEBUG_CONFIG_DIRECT_PRINTF */
#else
#define XDEBUG_MSG_0(flags,fmt)
#define XDEBUG_MSG_1(flags,fmt,p1)
#define XDEBUG_MSG_2(flags,fmt,p1,p2)
#define XDEBUG_MSG_3(flags,fmt,p1,p2,p3)
#define XDEBUG_MSG_4(flags,fmt,p1,p2,p3,p4)
#define XDEBUG_MSG_5(flags,fmt,p1,p2,p3,p4,p5)
#define XDEBUG_MSG_6(flags,fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_MSG_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_MSG_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_MSG_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_MSG_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)
#endif

#ifdef XDEBUG_LEVEL_DEV_ENABLED

#ifndef XDEBUG_CONFIG_DIRECT_PRINTF

#define XDEBUG_DEV_0(flags,fmt) (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_DEV | (flags), fmt)
#define XDEBUG_DEV_1(flags,fmt,p1) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_DEV | (flags), fmt,p1)
#define XDEBUG_DEV_2(flags,fmt,p1,p2) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_DEV | (flags), fmt,p1,p2)
#define XDEBUG_DEV_3(flags,fmt,p1,p2,p3) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_DEV | (flags), fmt,p1,p2,p3)
#define XDEBUG_DEV_4(flags,fmt,p1,p2,p3,p4) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_DEV | (flags), fmt,p1,p2,p3,p4)
#define XDEBUG_DEV_5(flags,fmt,p1,p2,p3,p4,p5) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_DEV | (flags), fmt,p1,p2,p3,p4,p5)
#define XDEBUG_DEV_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_DEV | (flags), fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_DEV_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_DEV | (flags), fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_DEV_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_DEV | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_DEV_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_DEV | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_DEV_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    (void) XDEBUG_NG_Format_Msg(&_XDEBUG_MSG_INFO, __LINE__, XDEBUG_LEVEL_DEV | (flags), fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#else                        /* !XDEBUG_CONFIG_DIRECT_PRINTF */

#define XDEBUG_DEV_0(flags,fmt) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !DEV -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__)
#define XDEBUG_DEV_1(flags,fmt,p1) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !DEV -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1)
#define XDEBUG_DEV_2(flags,fmt,p1,p2) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !DEV -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2)
#define XDEBUG_DEV_3(flags,fmt,p1,p2,p3) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !DEV -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3)
#define XDEBUG_DEV_4(flags,fmt,p1,p2,p3,p4) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !DEV -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4)
#define XDEBUG_DEV_5(flags,fmt,p1,p2,p3,p4,p5) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !DEV -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5)
#define XDEBUG_DEV_6(flags,fmt,p1,p2,p3,p4,p5,p6) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !DEV -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6)
#define XDEBUG_DEV_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !DEV -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_DEV_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !DEV -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_DEV_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !DEV -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_DEV_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) \
    (void) XDEBUG_CONFIG_DIRECT_PRINTF("0000 ^00000000 !DEV -%-4s <F:%s P:%s L:%d >"fmt "\n", _XDEBUG_FILE_COMP_NAME.compName, _XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)

#endif                       /* !XDEBUG_CONFIG_DIRECT_PRINTF */
#else
#define XDEBUG_DEV_0(flags,fmt)
#define XDEBUG_DEV_1(flags,fmt,p1)
#define XDEBUG_DEV_2(flags,fmt,p1,p2)
#define XDEBUG_DEV_3(flags,fmt,p1,p2,p3)
#define XDEBUG_DEV_4(flags,fmt,p1,p2,p3,p4)
#define XDEBUG_DEV_5(flags,fmt,p1,p2,p3,p4,p5)
#define XDEBUG_DEV_6(flags,fmt,p1,p2,p3,p4,p5,p6)
#define XDEBUG_DEV_7(flags,fmt,p1,p2,p3,p4,p5,p6,p7)
#define XDEBUG_DEV_8(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8)
#define XDEBUG_DEV_9(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)
#define XDEBUG_DEV_10(flags,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)
#endif
/* SYSTEM: Ugly hack; XUtils (and maybe others) need to stop using this! */
#ifndef XDEBUG_MAX_MSG_LEN
#define XDEBUG_MAX_MSG_LEN 197u
#endif

/* SYSTEM: Structure for storing levels internally */
/* Our "bitmask" is defined so that the zeroeth bit is in the _last_ element, in the position of 0. That way, it reads right to left when viewed in memory (regardless of endian issues) */
	typedef struct _LARGE_BITMASK {
		unsigned char   mask[8];
	} LARGE_BITMASK;
#define XDEBUG_ZERO_MASK(m)     memset((void *)(&m),0,sizeof(m))
#define XDEBUG_SET_MASK(b,m)    (((m).mask[((XUCHAR)sizeof(m)-1u)-((b)/8u)]) |= (XUCHAR)            (1u << ((b)%8u)))
#define XDEBUG_CLR_MASK(b,m)    (((m).mask[((XUCHAR)sizeof(m)-1u)-((b)/8u)]) &= (XUCHAR) ~ ((XUCHAR)(1u << ((b)%8u))))
#define XDEBUG_CK_MASK(b,m)     (((m).mask[((XUCHAR)sizeof(m)-1u)-((b)/8u)]) &  (XUCHAR)            (1u << ((b)%8u)))

	/* Flags have been moved to xdebug_external.h */

	/*These use values from external, but external customers don't need them, so theyre here */
#define XDEBUG_LEVEL_ERROR_GROUP	(XDEBUG_BIT_ID(XDEBUG_LEVEL_FATAL) | XDEBUG_BIT_ID(XDEBUG_LEVEL_ERROR) | \
		XDEBUG_BIT_ID(XDEBUG_LEVEL_WARNING) | XDEBUG_BIT_ID(XDEBUG_LEVEL_CAUTION))

#define XDEBUG_LEVEL_LOW_GROUP		(XDEBUG_BIT_ID(XDEBUG_LEVEL_MILESTONE) | XDEBUG_BIT_ID(XDEBUG_LEVEL_LOW_REPORT))

#define XDEBUG_LEVEL_API_GROUP		(XDEBUG_BIT_ID(XDEBUG_LEVEL_EAPI) | XDEBUG_BIT_ID(XDEBUG_LEVEL_API) | XDEBUG_BIT_ID(XDEBUG_LEVEL_MSG) | XDEBUG_BIT_ID(XDEBUG_LEVEL_EVN) | XDEBUG_BIT_ID(XDEBUG_LEVEL_DEV))

#define XDEBUG_MIN_PREFIX_LEN	27u	/* Assume no file name */

	/* Group names have been moved to xdebug_external.h */

#ifndef XDEBUG_CONFIG_DIRECT_PRINTF
	/* SYSTEM: Variables for legacy XDebug macros */
	extern LARGE_BITMASK XDEBUG_API_level_mask_large[];
	extern LARGE_BITMASK XDEBUG_API_group_mask_large;
	extern XUCHAR   XDEBUG_API_enable_errors;
	extern XBOOL    XDEBUG_uart_ready;

	/* USER: Function Prototypes */
	/*===========================================================================*/
	PUBFUNC void XTVServicesMWReboot(void);
	/*!<
	   \Description: Warm boot expected to happen
	   \Parameters:
	   \- void :
	   \Returns: void
	   \*=========================================================================== */

	/*===========================================================================*/
	PUBFUNC XSTATUS XDEBUG_RegisterComp(const char *comp_name, unsigned char *comp_id, XBOOL enabled, XULONG default_levels, const char *version_string, XDEBUG_UNIT_TEST unit_test_cb);
	/*!<
	   \Description: Registers a component
	   \Parameters:
	   \- comp_name [in]      : Name of this component
	   \- comp_id [out]       : ID for this component
	   \- enabled [in]        : Component is Active or Inactive
	   \- default_levels [in] : Bitmask of which levels are enabled (or one of the shortcuts above)
	   \- version_string [in] : Version string (or NULL)
	   \- unit_test_cb [in]   : Unit Test (or XDEBUG_UNIT_TEST_NONE)
	   \Returns: XSTATUS_OK, XSTATUS_IN_USE, XSTATUS_NOT_AVAILABLE
	   \*=========================================================================== */

/*===========================================================================*/
/*lint -save -e960 *//* var_args */
	PUBFUNC XSTATUS XDEBUG_NG_Format_Msg(const XDEBUG_MSG_INFO2 * msgInfo, int line, XULONG flags, const char *fmt, ...);
/*lint -restore */
	/*!<
	   \Description: Internal prints. Not intended for direct use (called by the macros)
	   \Parameters:
	   \Returns: void
	   \*=========================================================================== */

	/*===========================================================================*/
	void            XDEBUG_Init(void);
	/*!<
	   \Description: init module
	   \Parameters:
	   \- void :
	   \Returns: void
	   \*=========================================================================== */

	/*===========================================================================*/
	XSTATUS         XDEBUG_Text_Msg(XUCHAR group_id, char *file_name, int line_no, XULONG level_flags, XUSHORT len, char *text);
	/*!<
	   \Description: print raw, non formatted text (without any additions) to the output streams
	   \Parameters:
	   \- group_id - one of the XDEBUG_G_xxx above (from 0 - 31)
	   \- file_name : the file name that was used
	   \- line_no   :  the line in the file that the msg got called
	   \- len - the text length; (if 0 - strlen will be used to check the text length)
	   \- level_flags : The message flag (see "MSG_LEVEL_FLAGS" above)
	   \- text : text (C null-terminated string)
	   \Returns: XSTATUS_OK if ok, other if failed
	   \*=========================================================================== */

	/*===========================================================================*/
	XSTATUS         XDEBUG_Binary_Msg(XUCHAR group_id, char *file_name, int line_no, XULONG level_flags, XUSHORT len, const void *data);
	/*!<
	   \Description: print binary data
	   \Parameters:
	   \- group_id - one of the XDEBUG_G_xxx above (from 0 - 31)
	   \- file_name : the file name that was used
	   \- line_no   :  the line in the file that the msg got called
	   \- len - the length of the data. Do not set this to 0 -- strlen can't be used here
	   \- level_flags : The message flag (see "MSG_LEVEL_FLAGS" above). Binary and RAW will automatically be added
	   \- data : void * pointer to the data to be printed
	   \Returns: XSTATUS_OK if ok, other if failed
	   \*=========================================================================== */

	/*===========================================================================*/
	void            XDEBUG_Repeat_Event(XUCHAR group_id, char *file_name, int line_no, XULONG level_flags, char *event);
	/*!<
	   \Description: print repeat events as one message (if possible e.g. in a row)
	   \Parameters:
	   \- group_id - one of the XDEBUG_G_xxx above (from 0 - 31)
	   \- file_name : the file name that was used
	   \- line_no   :  the line in the file that the msg got called
	   \- level_flags : The message flag (see "MSG_LEVEL_FLAGS" above)
	   \- event : text (C null-terminated string)
	   \Returns: void
	   \*=========================================================================== */

#define XDEBUG_G_CK_FILTER(l_f, g_id)	\
	( ( (XDEBUG_CK_MASK((g_id),XDEBUG_API_level_mask_large[((l_f) & 0xFu)])) && \
			(XDEBUG_CK_MASK((g_id),XDEBUG_API_group_mask_large)) ) || \
		( (XDEBUG_API_enable_errors & XDEBUG_BIT_ID(((l_f) & 0xFu))) &&	\
			!(XDEBUG_CK_MASK((g_id),XDEBUG_API_group_mask_large)) ) \
	)

#endif /* XDEBUG_CONFIG_DIRECT_PRINTF */

#ifdef XDEBUG_LEVEL_FATAL_ENABLED

#ifndef XDEBUG_CONFIG_DIRECT_PRINTF

#define ABORT_FUNC(do_abort, text, filename, linenum, expression) XDEBUG_Abort_With_Arg(do_abort, text, filename, linenum, expression)
#ifdef XDEBUG_CONFIG_DIRECT_PRINTF_ASSERT
#error XDEBUG_CONFIG_DIRECT_PRINTF_ASSERT should not be defined if XDEBUG_CONFIG_DIRECT_PRINTF is not defined!
#endif                       /* XDEBUG_CONFIG_DIRECT_PRINTF_ASSERT */
#define SKIP_HALT(file,func,line,expr,expr_str) (0u)
/* Simple definition of ASSERT: cut code size */
#define XDEBUG_ASSERT(expression) \
    ((expression) \
     ? (void) 1u \
     : ((XDEBUG_CONFIG_ASSERT_CALL),\
	 (void) ABORT_FUNC(1u, "**** XDEBUG_ASSERT failed on:", __FILE__,  __LINE__, #expression) \
       ) \
    )
    /* XDEBUG_ASSERT_ZERO will always trigger an abort, with the given string */
#define XDEBUG_ASSERT_ZERO(message)		((XDEBUG_CONFIG_ASSERT_CALL), (void) ABORT_FUNC(1u, "XDEBUG_ASSERT_ZERO:", __FILE__,  __LINE__, (char *) message))

#else /* !XDEBUG_CONFIG_DIRECT_PRINTF */

#ifdef XDEBUG_CONFIG_DIRECT_PRINTF_ASSERT
#define SKIP_HALT(file,func,line,expr,expr_str) (XDEBUG_CONFIG_DIRECT_PRINTF_ASSERT(file,func,line,expr,expr_str))
#else
#define SKIP_HALT(file,func,line,expr,expr_str) (0u)
#endif
#ifdef XDEBUG_CONFIG_DISABLE_ABORT
#define HALT(do_abort) (do_abort) ?  (_XDEBUG_ABORT_FAILURE_VAR=0) : (_XDEBUG_ABORT_FAILURE_VAR=0)
#else
#ifdef __KERNEL__
#define HALT(do_abort) dump_stack()
#else
#define HALT(do_abort) (do_abort) ? _XDEBUG_ABORT_FAILURE_VAR=(1/(_XDEBUG_ABORT_FAILURE_VAR-_XDEBUG_ABORT_FAILURE_VAR)) : (_XDEBUG_ABORT_FAILURE_VAR=0)
#endif
#endif
#define ABORT_FUNC(do_abort, text, filename, linenum, expression) (void) XDEBUG_CONFIG_DIRECT_PRINTF("**** XDEBUG_ASSERT failed in file %s, L:%d on %s\n",filename,linenum,expression),(HALT(do_abort))

#define XDEBUG_ASSERT(expression) \
    ( \
    (SKIP_HALT(_XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__, expression, #expression)) \
      ? ((expression) \
	  ? ((void) 1u) \
	  : ((XDEBUG_CONFIG_ASSERT_CALL), (void) ABORT_FUNC(0u, "**** XDEBUG_ASSERT failed on:",_XDEBUG_FILE_COMP_NAME.fileName, __LINE__, #expression)) \
	) \
      : ((expression) \
	  ? ((void) 1u) \
	  : ((XDEBUG_CONFIG_ASSERT_CALL), (void) ABORT_FUNC(1u, "**** XDEBUG_ASSERT failed on:",_XDEBUG_FILE_COMP_NAME.fileName, __LINE__, #expression)) \
	) \
    )

    /* XDEBUG_ASSERT_ZERO will always trigger an abort, with the given string */
#define XDEBUG_ASSERT_ZERO(message) (ABORT_FUNC(!SKIP_HALT(_XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__, 0, "XDEBUG_ASSERT_ZERO(" message ")"), "XDEBUG_ASSERT_ZERO:", _XDEBUG_FILE_COMP_NAME.fileName, __LINE__, (char *) message))

#endif /* !XDEBUG_CONFIG_DIRECT_PRINTF */

#ifndef XDEBUG_CONFIG_ASSERT_CALL
#define XDEBUG_CONFIG_ASSERT_CALL (void) 0u
#endif /* XDEBUG_CONFIG_ASSERT_CALL */
	/* Error Checking Macros */
	/* XDEBUG_ASSERT will test the given condition, and continue if it's true. If it's false, it will trigger an Abort */

	/* XDEBUG_CHECK1 and _CHECK2 will test the given condition, and continue silently if it's true. If it's false, it will print an error. */
	/* These can be used in statements [if (XDEBUG_CHECK1(foo==bar)) { ... } else { ... } ], or on their own [XDEBUG_CHECK1(foo==bar);]. If used as a standalone statement, it will evaluate to a statement with no side effects; prefix with (void) to prevent the Lint warning [(void) XDEBUG_CHECK1(foo==bar);] */
/*lint -save -e522 */
#define XDEBUG_CHECK1(expression)	((expression) ? 1u : (XDEBUG_ERROR_1(0u, "***** XDEBUG_CHECK failed on: %s", #expression), 0u))
/*lint -restore */
	/* CHECK1_P takes two parameters, and tests if they're equal. If not, it prints a warning, with their values */
	/*lint -save -e960 *//* Allow multiple quotations */
#define XDEBUG_CHECK_P(p1,p2)	(((p1)==(p2)) ? 1u : (XDEBUG_ERROR_6(0u, "***** XDEBUG_CHECK_P %s != %s (%d/0x%X != %d/0x%X)", #p1, #p2, (int) p1, (int) p1, (int) p2, (int) p2), 0u))
/*lint -restore */

#define XDEBUG_CHECK2 XDEBUG_CHECK1
#define XDEBUG_IF_CHECK XDEBUG_CHECK1
#define XDEBUG_CHECK_ABORT(expression) ((expression) ? 1u : (ABORT_FUNC(SKIP_HALT(_XDEBUG_FILE_COMP_NAME.fileName,_XDEBUG_FUNC_NAME.funcName,__LINE__,expression, #expression), "**** XDEBUG_ASSERT failed on:", __FILE__,  __LINE__, #expression), 0u))

	/* XERR_GO will test the given condition, and jump to the exit point if it fails */
#define XERR_GO(expression) \
	do { \
		if (!(expression)) { \
			XDEBUG_ERROR_1(0u, "**** XERR_GO: %s failed", #expression); \
			goto __XDEBUG_EXIT_LABEL; \
		} \
	} while(0)
#define XJMP_GO(expression) \
	do { \
		if (!(expression)) { \
			XDEBUG_API_1(0u, "**** XJMP_GO: %s failed", #expression); \
			goto __XDEBUG_EXIT_LABEL; \
		} \
	} while(0)
	/*lint -save -e960 *//* Allow multiple quotations */
#define XERR_GO_P(p1,p2) \
	do { \
		if (!((p1) == (p2))) { \
			XDEBUG_ERROR_6(0u, "***** XERR_GO_P: %s != %s (%d/0x%X != %d/0x%X)", #p1, #p2, (int) (p1), (int) (p1), (int) (p2), (int) (p2)); \
			goto __XDEBUG_EXIT_LABEL; \
		} \
	} while(0)
#define XJMP_GO_P(p1,p2) \
	do { \
		if (!((p1) == (p2))) { \
			XDEBUG_API_6(0u, "***** XJMP_GO_P: %s != %s (%d/0x%X != %d/0x%X)", #p1, #p2, (int) (p1), (int) (p1), (int) (p2), (int) (p2)); \
			goto __XDEBUG_EXIT_LABEL; \
		} \
	} while(0)
#define XERR_GO_S(expression) \
	do { \
		if (!(expression)) { \
			goto __XDEBUG_EXIT_LABEL; \
		} \
	} while(0)
#define XJMP_GO_S(expression) XERR_GO_S(expression)
#define XERR_CHECK_RAISE(expression,stat,err) \
    do { \
	if (!(expression)) { \
	    XDEBUG_ERROR_1(0u, "**** XERR_CHECK_RAISE: %s failed", #expression); \
	    stat = (err); \
	    XDEBUG_ERROR_2(0u, "**** XERR_CHECK_RAISE: Setting %s to %s", #stat, #err); \
	    goto __XDEBUG_EXIT_LABEL; \
	} \
    } while(0)
#define XERR_CHECK_RAISE_S(expression,stat,err) \
    do { \
	if (!(expression)) { \
	    stat = (err); \
	    goto __XDEBUG_EXIT_LABEL; \
	} \
    } while(0)
#define XERR_CHECK_RAISE_P(p1,p2,stat,err) \
    do { \
	if (!((p1) == (p2))) { \
	    XDEBUG_API_6(0u, "***** XERR_CHECK_RAISE_P: %s != %s (%d/0x%X != %d/0x%X)", #p1, #p2, (int) (p1), (int) (p1), (int) (p2), (int) (p2)); \
	    stat = (err); \
	    XDEBUG_ERROR_2(0u, "**** XERR_CHECK_RAISE: Setting %s to %s", #stat, #err); \
	    goto __XDEBUG_EXIT_LABEL; \
	} \
    } while(0)
/*lint -restore */

	/* XERR_AB is like XERR_GO, but attempts to halt on an assert. If the assert is disabled, it still jumps to the exit point */
	/*lint -save -e960 *//* Allow multiple quotations */
#define XERR_AB(expression) \
	do { \
		if (!(expression)) { \
	    XDEBUG_ERROR_1(0u, "**** XERR_AB: %s failed", #expression); \
	    (void) ABORT_FUNC(!(SKIP_HALT(_XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__, expression, #expression)), "**** XERR_AB failed!", __FILE__,  __LINE__, #expression); \
			goto __XDEBUG_EXIT_LABEL; \
		} \
	} while(0)

#define XERR_AB_P(p1,p2) \
	do { \
		if (!((p1) == (p2))) { \
	    XDEBUG_ERROR_6(0u, "***** XERR_AB_P: %s != %s (%d/0x%X != %d/0x%X)", #p1, #p2, (int) (p1), (int) (p1), (int) (p2), (int) (p2)); \
	    (void) ABORT_FUNC(!(SKIP_HALT(_XDEBUG_FILE_COMP_NAME.fileName, _XDEBUG_FUNC_NAME.funcName, __LINE__, (p1) == (p2), #p1 "==" #p2)), "**** XERR_AB_P failed!", __FILE__,  __LINE__, #p1 "==" #p2 ); \
			goto __XDEBUG_EXIT_LABEL; \
		} \
	} while(0)
	/*lint -restore */

	/* XERR_RAISE will set the given variable to the given error code, and jump to the exit point. */
	/*lint -save -e960 *//* Allow multiple quotations */
#define XERR_RAISE(stat, err) \
	do { \
		stat = (err); \
		XDEBUG_ERROR_2(0u, "**** XERR_RAISE: Setting %s to %s", #stat, #err); \
		goto __XDEBUG_EXIT_LABEL; \
	} while (0)
/*lint -restore */
	/* XERR_RECOVER(stat) resets the given variable to XSTATUS_OK. */
#define XERR_RECOVER(stat) \
	do { \
		stat = XSTATUS_OK; \
		XDEBUG_ERROR_1(0u, "**** XERR_RECOVER: Resetting %s", #stat); \
	} while (0)

#else                        /* !XDEBUG_LEVEL_FATAL_ENABLED */

	/* In non-debug mode, asserts do nothing. The other macros behave the same as before, just without the prints */
#define XDEBUG_CHECK1(expression)	(expression)
#define XDEBUG_CHECK2 XDEBUG_CHECK1
#define XDEBUG_CHECK_P(p1,p2) ((p1) == (p2))
#define XDEBUG_IF_CHECK XDEBUG_CHECK1
#define XDEBUG_CHECK_ABORT(expression)	(expression)
#define XERR_GO(expression) \
	do { \
		if (!(expression)) { \
			goto __XDEBUG_EXIT_LABEL; \
		} \
	} while(0)
#define XJMP_GO(expression) XERR_GO(expression)
#define XERR_GO_P(p1,p2) \
	do { \
		if (!((p1)==(p2))) { \
			goto __XDEBUG_EXIT_LABEL; \
		} \
	} while(0)
#define XJMP_GO_P(p1,p2) XERR_GO_P(p1,p2)
#define XERR_GO_S(expression) XERR_GO(expression)
#define XJMP_GO_S(expression) XERR_GO_S(expression)
#define XERR_CHECK_RAISE(expression,stat,err) \
    do { \
	if (!(expression)) { \
	    stat = (err); \
	    goto __XDEBUG_EXIT_LABEL; \
	} \
    } while(0)
#define XERR_CHECK_RAISE_S(expression,stat,err) XERR_CHECK_RAISE(expression,stat,err) 
#define XERR_CHECK_RAISE_P(p1,p2,stat,err) \
    do { \
	if (!((p1) == (p2))) { \
	    stat = (err); \
	    goto __XDEBUG_EXIT_LABEL; \
	} \
    } while(0)

#define XERR_AB XERR_GO
#define XERR_AB_P XERR_GO_P
#define XERR_RAISE(stat, err) \
	do { \
		stat = (err); \
		goto __XDEBUG_EXIT_LABEL; \
	} while (0)
#define XERR_RECOVER(stat) \
	do { \
		stat = XSTATUS_OK; \
	} while (0)
#define XDEBUG_ASSERT(expression)	((void) 0)
#define XDEBUG_ASSERT_ZERO(message)		((void) 0)

#endif                        /* !XDEBUG_LEVEL_FATAL_ENABLED */

/* The exit point. _N takes no colon (to help with indentation) */
#define XDEBUG_EXIT_POINT	__XDEBUG_EXIT_LABEL:
#define XDEBUG_EXIT_POINT_N	__XDEBUG_EXIT_LABEL

/* Shortcuts for testing a variable against XSTATUS_OK */
#define XERR_OK_GO(stat)	XERR_GO((stat) == XSTATUS_OK)
#define XERR_OK_AB(stat)	XERR_AB((stat) == XSTATUS_OK)

#ifndef XDEBUG_CONFIG_DIRECT_PRINTF

	/*****************************************************************************/
	/* XDEBUG support for setting a hook callback function that will be called when XDEBUG_Abort is reached */

	/* NOTE - the callback function can return XSTATUS_OK or other value value to say if the Abort should be ignored.
	   If the callback returns XSTATUS_OK then the exception will be triggered as in a normal assert.
	   If the callback returns another value then no exception will be done and the process will continue running - at your own risk ...
	 */

	/* NOTE - you should NOT do XDEBUG_ASSERT inside the hook callback function or it will cause a recursion */

	/* NOTE - the parameters are similar to XDEBUG_Abort (for whatever you want to do in the callback) but
	   without the internal msg info struct - to keep it internal */
	typedef         XSTATUS(*XDEBUG_ABORT_HOOK_CALLBACK) (const char *text, char *fileName, int lineNum);

	/* constant to define no callback function - for canceling the setting */
#define XDEBUG_ABORT_HOOK_CALLBACK_NONE		((XDEBUG_ABORT_HOOK_CALLBACK) NULL)

	/*****************************************************************************/
	/* XDEBUG support for registering callback functions to be called in native-code from O-code */

	/* native code hook callback function that a module can register for an event (with data to pass to the callback) */
	typedef         XSTATUS(*XDEBUG_NATIVE_HOOK_CALLBACK) (int event, int dataLen, char *data);

	/* constant to define no callback function - for canceling registration */
#define XDEBUG_NATIVE_HOOK_CALLBACK_NONE	((XDEBUG_NATIVE_HOOK_CALLBACK) NULL)

	/*===========================================================================*/
	XSTATUS         XDEBUG_Abort_With_Arg(XUCHAR do_abort, const char *text, char *fileName, int lineNum, const char *expression);
	/*!<
	   \Description: print message text and abort execution
	   \Parameters:
	   \- msgInfo : pointer to message info, or NULL if this message has no extra info
	   \- text : message text
	   \- fileName : __FILE__ macro at calling line
	   \- lineNum : __LINE__ macro at calling line
	   \Returns: does not return
	   \*=========================================================================== */

	/* XDEBUG_Abort has been moved to xdebug_external.h */

	/*===========================================================================*/
	XSTATUS         XDEBUG_SetAbortHook(XDEBUG_ABORT_HOOK_CALLBACK func);
	/*!<
	   \Description: register an abort callback function
	   \Parameters:
	   \- func : callback function pointer
	   \Returns: XSTATUS_OK if ok, other if failed
	   \*=========================================================================== */

	/*===========================================================================*/
	XSTATUS         XDEBUG_RegisterNativeHook(char *name, int event, XDEBUG_NATIVE_HOOK_CALLBACK func);
	/*!<
	   \Description: register a callback function for an event
	   \Parameters:
	   \- name : registration name string - for debug purposes
	   \- event : event number
	   \- func : callback function pointer
	   \Returns: XSTATUS_OK if ok, other if failed
	   \*=========================================================================== */

	/*===========================================================================*/
	XSTATUS         XDEBUG_NativeHook(int event, int dataLen, char *data);
	/*!<
	   \Description: call the native hook function for an event
	   \Parameters:
	   \- event : event number
	   \- dataLen : data length
	   \- data : data passed to the callback function
	   \Returns: XSTATUS_OK if ok, other if failed
	   \*=========================================================================== */

	/*===========================================================================*/
	void            XDEBUG_Start(void);
	/*!<
	   \Description: Start XDEBUG task, and normal operation
	   \Parameters: void
	   \Returns: void
	   \*=========================================================================== */

	/*===========================================================================*/
	int             XDEBUG_StackChecking(XUCHAR group_id, char *file_name, int line_no);
	/*!<
	   \Description: Will perform stack check
	   \Parameters:
	   \- group_id : calling component
	   \- file_name : calling file
	   \- line_no : calling line
	   \Returns: remaining stack size
	   \*=========================================================================== */

		/*===========================================================================*/
	XSTATUS         XDEBUG_GetMaxMsgLen(XULONG * max_len);
	/*!<
	   \Description: Returns the maximum length of a message
	   \Parameters
	   \- max_len : maximum length
	   \Returns: XSTATUS_OK
	   \*=========================================================================== */

		/*===========================================================================*/
	extern void     XTVServicesMWDebugInit(void);
	/*!<
	   \Description: Calls XDEBUG_Init
	   \Parameters
	   \Returns: none
	   \*=========================================================================== */

		/*===========================================================================*/
	XSTATUS         XDEBUG_SaveCurrentConfig(void);
	/*!<
	   \Description: Saves a configuration from disk
	   \Parameters
	   \Returns: XSTATUS_OK / XSTATUS_ERROR
	   \*=========================================================================== */
		/*===========================================================================*/
	XSTATUS         XDEBUG_LoadCurrentConfig(void);
	/*!<
	   \Description: Loads a configuration from disk
	   \Parameters
	   \Returns: XSTATUS_OK / XSTATUS_ERROR
	   \*=========================================================================== */

		/*===========================================================================*/
    XSTATUS         XDEBUG_DeleteCurrentConfig(void);
    /*!<
      \Description: Loads a configuration from disk
      \Parameters
      \Returns: XSTATUS_OK / XSTATUS_ERROR
      \*=========================================================================== */

    /*===========================================================================*/
	/*lint -save -e960 *//* var_args */
	PUBFUNC int     XDEBUG_FullPrintf(unsigned char group_id, char *file_name, char *func_name, int line, unsigned long level_flags, const char *format, ...);
	/*lint -restore */
	PUBFUNC int     XDEBUG_FullVPrintf(unsigned char group_id, char *file_name, char *func_name, int line, unsigned long level_flags, const char *format, va_list args);
	/*!<
	   \Description: Prints a message
	   \Parameters
	   \- group_id : calling component
	   \- file_name : calling file
	   \- func_name : calling function
	   \- line_no : calling line
	   \- level_flags : level ORed with any flags
	   \- format : printf compatible format string
	   \Returns: XSTATUS_OK
	   \*=========================================================================== */
	/* "Special" Debug functions */
	XSTATUS         XDEBUG_PrintText(XUSHORT str_len, XULONG level_flags, char *string);
	XSTATUS         XDEBUG_Mlc2_Msg(char *spec_prefix, const char *is_error, const char *format, va_list args);
	XSTATUS         XDEBUG_Mlc_Msg(int nLevel, const char *format, va_list args);
	/*lint -save -e960 *//* var_args */
	XSTATUS         XDEBUG_Ver_Msg(const char *format, ...);
	/*lint -restore */
	XSTATUS         XDEBUG_Mdi_Msg(int nLevel, const char *format, va_list args);

	/* FIXME: Ugly hack; XUtils (and maybe others) need to stop using this! */
#ifndef XDEBUG_MAX_MSG_LEN
#define XDEBUG_MAX_MSG_LEN 197u
#endif

	/* Legacy functions; not to be used */
	XSTATUS         XDEBUG_Print_Text_ln(const XDEBUG_MSG_INFO * msgInfo, int line_no, XULONG level, const char *text);
	/*lint -save -e960 *//* var_args */
	XSTATUS         XDEBUG_Format_Msg(XUCHAR group_id, char *file_name, int line_no, XULONG level_flags, const char *format, ...);
	XSTATUS         XDEBUG_PrintMsg_ln(const XDEBUG_MSG_INFO * msgInfo, int line_no, XULONG level, const char *format, ...);
	/*lint -restore */
#define XDEBUG_DISK_EVENT 	int
	/* This should be XDEBUG_Disk_Status, but it exists in other places as well... */
	void            Xdebug_Disk_Status(const char *disk_name, XDEBUG_DISK_EVENT disk_status);

#endif                       /* !XDEBUG_CONFIG_DIRECT_PRINTF */

#ifdef __cplusplus
}
#endif
#endif /*_XDEBUG_NG_H_*/
