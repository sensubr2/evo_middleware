/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: XDEBUG - debug mesasages library OLD API

  ===========================================================================

\*****************************************************************************/

#ifndef _XDEBUG_H_
#define _XDEBUG_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"

#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
#include "xtvfsapi.h"
#include "xdebugxcore.h"
#endif


#ifdef __cplusplus
extern "C" {
#endif



/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************/
/* debug messages levels - to allow filtering of messages at different levels of detail */
/* NOTE: these must be "#define" and not "enum" because we use them in "#if" statements */
/* OLD way */

#define XDEBUG_LEVEL_NONE     0u
#define XDEBUG_LEVEL_ERR1     1u
#define XDEBUG_LEVEL_ERR2     2u
#define XDEBUG_LEVEL_WARN1    3u
#define XDEBUG_LEVEL_WARN2    4u
#define XDEBUG_LEVEL_TRACE1   5u
#define XDEBUG_LEVEL_TRACE2   6u
#define XDEBUG_LEVEL_TRACE3   7u
#define XDEBUG_LEVEL_MAX      7u	/* maximal trace level */

#if defined(XDEBUG_LAB_COMPILE_LEVEL) && !defined(XDEBUG_CONFIG_COMPILE_LEVEL)
#define XDEBUG_CONFIG_COMPILE_LEVEL XDEBUG_LEVEL_TRACE2 /* OLD way */
#undef XDEBUG_FLD_COMPILE_LEVEL
#define XDEBUG_FLD_COMPILE_LEVEL

#elif defined(XDEBUG_FLD_COMPILE_LEVEL) && !defined(XDEBUG_CONFIG_COMPILE_LEVEL)
#define XDEBUG_CONFIG_COMPILE_LEVEL XDEBUG_LEVEL_TRACE1 /* OLD way */
#elif !defined(XDEBUG_CONFIG_COMPILE_LEVEL)
#define XDEBUG_CONFIG_COMPILE_LEVEL XDEBUG_LEVEL_NONE
#endif



/*****************************************************************************/
/* XDEBUG debug msg info structure */

/* NOTE: to declare these structures and set their values use the XDEBUG_DEFINE_... macros below */


/* source file debug info struct */
typedef struct XDEBUG_FILE_INFO_ {
	int fileId;	/* source file unique id within its group */
	char * fileName;	/* file name string - to print in debug messages */
} XDEBUG_FILE_INFO;

/* function debug info struct */
typedef struct XDEBUG_FUNC_INFO_ {
	int funcId;	/* function unique id within its source file */
	char * funcName;	/* function name string - to print in debug messages */
} XDEBUG_FUNC_INFO;

/* debug message info struct */
typedef struct XDEBUG_MSG_INFO_ {
	XUCHAR *groupId;	/* group info */
	XDEBUG_FILE_INFO * fileInfo;	/* source file info */
	XDEBUG_FUNC_INFO * funcInfo;	/* function info */
	void *dummy;
} XDEBUG_MSG_INFO;

/* ST20 gives a warning when comparing with a 0u. Thus, instead of x>y, we'll do (x+1u)>(y+1u). Since the domain of x and y here is [0,7], there's no possibility of overflow */
#if ((XDEBUG_CONFIG_COMPILE_LEVEL+1u) > (XDEBUG_LEVEL_NONE+1u))	/* if some debug code needs to be generated */

/* a macro to declare and initialize a default XDEBUG group info structure for the current source file */
/* NOTE: every C file must declare this macro - or it can be declared in a common H file */
#define XDEBUG_DEFINE_GROUP_INFO(groupId, groupName) \
	static XUCHAR	_XDEBUG_group_id =  groupId


/* a macro to declare and initialize a default XDEBUG file info structure for the current source file */
/* NOTE: every C file must declare this macro in its global variables list */
#define XDEBUG_DEFINE_FILE_INFO(fileId, fileName) \
	static XDEBUG_FILE_INFO	_XDEBUG_FileInfo = { fileId, fileName }


/* a macro to declare and initialize a default XDEBUG function info struct for the current function */
/* NOTE: every function must declare this macro in its variables list */
#define XDEBUG_DEFINE_FUNC_INFO(funcName) \
	static XDEBUG_FUNC_INFO	_XDEBUG_FuncInfo = { 0, funcName }; \
	static XDEBUG_MSG_INFO	_XDEBUG_MsgInfo = {& _XDEBUG_group_id, & _XDEBUG_FileInfo, & _XDEBUG_FuncInfo, (void*)& _XDEBUG_MsgInfo}

#define XDEBUG_DEFINE_FUNC_INFO_EPG(funcName) \
	static XDEBUG_FUNC_INFO	_XDEBUG_FuncInfo = { 0, funcName }; \
	static XDEBUG_MSG_INFO	_XDEBUG_MsgInfo = {& _XDEBUG_group_id, & _XDEBUG_FileInfo, & _XDEBUG_FuncInfo, (void*)& _XDEBUG_MsgInfo}; \
	XDEBUG_PRINT_0(XDEBUG_LEVEL_API, "enter")

#define XDEBUG_DEFINE_FUNC_INFO_N(funcName) \
	static XDEBUG_FUNC_INFO	_XDEBUG_FuncInfo = { 0, funcName }; \
	static XDEBUG_MSG_INFO	_XDEBUG_MsgInfo = {& _XDEBUG_group_id, & _XDEBUG_FileInfo, & _XDEBUG_FuncInfo, (void*)& _XDEBUG_MsgInfo};

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_TRACE2)	/* if some debug code needs to be generated */

#define XDEBUG_DEFINE_FUNC_INFO_3(funcName) \
	static XDEBUG_FUNC_INFO	_XDEBUG_FuncInfo = { 0, funcName }; \
	static XDEBUG_MSG_INFO	_XDEBUG_MsgInfo = {& _XDEBUG_group_id, & _XDEBUG_FileInfo, & _XDEBUG_FuncInfo, (void*)& _XDEBUG_MsgInfo};

#else
#define XDEBUG_DEFINE_FUNC_INFO_3(funcName)
#endif

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_TRACE1)	/* if some debug code needs to be generated */

#define XDEBUG_DEFINE_FUNC_INFO_2(funcName) \
	static XDEBUG_FUNC_INFO	_XDEBUG_FuncInfo = { 0, funcName }; \
	static XDEBUG_MSG_INFO	_XDEBUG_MsgInfo = {& _XDEBUG_group_id, & _XDEBUG_FileInfo, & _XDEBUG_FuncInfo, (void*)& _XDEBUG_MsgInfo};
#else
#define XDEBUG_DEFINE_FUNC_INFO_2(funcName)
#endif

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_WARN2)

#define XDEBUG_DEFINE_FUNC_INFO_1(funcName) \
	static XDEBUG_FUNC_INFO	_XDEBUG_FuncInfo = { 0, funcName }; \
	static XDEBUG_MSG_INFO	_XDEBUG_MsgInfo = {& _XDEBUG_group_id, & _XDEBUG_FileInfo, & _XDEBUG_FuncInfo, (void*)& _XDEBUG_MsgInfo};
#else
#define XDEBUG_DEFINE_FUNC_INFO_1(funcName)
#endif

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_WARN1)
#define XDEBUG_DEFINE_FUNC_INFO_0(funcName) \
	static XDEBUG_FUNC_INFO	_XDEBUG_FuncInfo = { 0, funcName }; \
	static XDEBUG_MSG_INFO	_XDEBUG_MsgInfo = {& _XDEBUG_group_id, & _XDEBUG_FileInfo, & _XDEBUG_FuncInfo, (void*)& _XDEBUG_MsgInfo};
#else
#define XDEBUG_DEFINE_FUNC_INFO_0(funcName)
#endif


#else		/* no debug code needs to be generated */

#define XDEBUG_DEFINE_GROUP_INFO(groupId, groupName) typedef int XXX_un_used_group

#define XDEBUG_DEFINE_FILE_INFO(fileId, fileName) typedef int XXX_un_used_file

 /*(Modify you code to use XDEBUG_DEFINE_FUNC_INFO_N (without ";" see above
  * XDEBUG_DEFINE_FUNC_INFO_N it has ";") - to remove warning */
#define XDEBUG_DEFINE_FUNC_INFO(funcName) typedef int XXX_un_used_func
#define XDEBUG_DEFINE_FUNC_INFO_EPG(funcName) typedef int XXX_un_used_func

#define XDEBUG_DEFINE_FUNC_INFO_N(funcName)

#define XDEBUG_DEFINE_FUNC_INFO_0(funcName)
#define XDEBUG_DEFINE_FUNC_INFO_1(funcName)
#define XDEBUG_DEFINE_FUNC_INFO_2(funcName)
#define XDEBUG_DEFINE_FUNC_INFO_3(funcName)

#define XDEBUG_STACK_CHECK

#endif /* XDEBUG_CONFIG_COMPILE_LEVEL */


/*****************************************************************************/
/* macros to print a message with the default XDEBUG msg info at some trace level with
  different numbers of arguments

  NOTE: for code size optimization, to allow to #ifdef out the debug code according to the message trace level,
  source files should NOT use these XDEBUG_PRINT_ macros directly - use the other macros below
*/
#if ((XDEBUG_CONFIG_COMPILE_LEVEL+1u) > (XDEBUG_LEVEL_NONE+1u))		/* debug code needs to be generated */


/* We allow message if either:
 A. Group Enabled && Level chosen OR
 B. Group _dis_abled && level is an error
 */
#define XDEBUG_OLD_CK_FILTER(level) \
	( ( (XDEBUG_CK_MASK(*_XDEBUG_MsgInfo.groupId,XDEBUG_API_level_mask_large[level])) && \
	    (XDEBUG_CK_MASK(*_XDEBUG_MsgInfo.groupId,XDEBUG_API_group_mask_large)) ) ||  \
    ( (XDEBUG_API_enable_errors & XDEBUG_BIT_ID(level)) &&	\
		  !(XDEBUG_CK_MASK(*_XDEBUG_MsgInfo.groupId,XDEBUG_API_group_mask_large)) ) \
		)

#define XDEBUG_PRINT_0(level, text) XDEBUG_PrintMsg_ln(& _XDEBUG_MsgInfo,  __LINE__, level, text)

#define XDEBUG_PRINT_1(level, text, p1) XDEBUG_PrintMsg_ln(& _XDEBUG_MsgInfo,  __LINE__, level, text, p1)

#define XDEBUG_PRINT_2(level, text, p1, p2)	XDEBUG_PrintMsg_ln(& _XDEBUG_MsgInfo,  __LINE__, level, text, p1, p2)

#define XDEBUG_PRINT_3(level, text, p1, p2, p3)	 XDEBUG_PrintMsg_ln(& _XDEBUG_MsgInfo,  __LINE__, level, text, p1, p2, p3)

#define XDEBUG_PRINT_4(level, text, p1, p2, p3, p4)	XDEBUG_PrintMsg_ln(& _XDEBUG_MsgInfo,  __LINE__, level, text, p1, p2, p3, p4)

#define XDEBUG_PRINT_5(level, text, p1, p2, p3, p4, p5) XDEBUG_PrintMsg_ln(& _XDEBUG_MsgInfo,  __LINE__, level, text, p1, p2, p3, p4, p5)

#define XDEBUG_PRINT_6(level, text, p1, p2, p3, p4, p5, p6)	XDEBUG_PrintMsg_ln(& _XDEBUG_MsgInfo,  __LINE__, level, text, p1, p2, p3, p4, p5, p6)

#define XDEBUG_PRINT_7(level, text, p1, p2, p3, p4, p5, p6, p7) XDEBUG_PrintMsg_ln(& _XDEBUG_MsgInfo,  __LINE__, level, text, p1, p2, p3, p4, p5, p6, p7)

#define XDEBUG_PRINT_8(level, text, p1, p2, p3, p4, p5, p6, p7, p8)	XDEBUG_PrintMsg_ln(& _XDEBUG_MsgInfo,  __LINE__, level, text, p1, p2, p3, p4, p5, p6, p7, p8)

#define XDEBUG_PRINT_9(level, text, p1, p2, p3, p4, p5, p6, p7, p8, p9)	XDEBUG_PrintMsg_ln(& _XDEBUG_MsgInfo,  __LINE__, level, text, p1, p2, p3, p4, p5, p6, p7, p8, p9)

#define XDEBUG_PRINT_10(level, text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10) XDEBUG_PrintMsg_ln(& _XDEBUG_MsgInfo,  __LINE__, level, text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)

#else		/* no debug code generated */

#define XDEBUG_PRINT_0(level, text)
#define XDEBUG_PRINT_1(level, text, p1)
#define XDEBUG_PRINT_2(level, text, p1, p2)
#define XDEBUG_PRINT_3(level, text, p1, p2, p3)
#define XDEBUG_PRINT_4(level, text, p1, p2, p3, p4)
#define XDEBUG_PRINT_5(level, text, p1, p2, p3, p4, p5)
#define XDEBUG_PRINT_6(level, text, p1, p2, p3, p4, p5, p6)
#define XDEBUG_PRINT_7(level, text, p1, p2, p3, p4, p5, p6, p7)
#define XDEBUG_PRINT_8(level, text, p1, p2, p3, p4, p5, p6, p7, p8)
#define XDEBUG_PRINT_9(level, text, p1, p2, p3, p4, p5, p6, p7, p8, p9)
#define XDEBUG_PRINT_10(level, text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)

#endif /* XDEBUG_CONFIG_COMPILE_LEVEL */


/*****************************************************************************/
/* macros to print a debug message at the required trace, warning, or error levels with different
   numbers of arguments.

  NOTE: for code size optimization, to allow to #ifdef out the debug code according to the message trace level,
   files should use these macros below (and NOT the XDEBUG_PRINT_ macros above)
*/


#if ((XDEBUG_CONFIG_COMPILE_LEVEL+1u) >= (XDEBUG_LEVEL_ERR1+1u))		/* debug code for this level needs to be generated */
#define XDEBUG_ERR1_0(text)		XDEBUG_PRINT_0(XDEBUG_LEVEL_ERROR, text)
#define XDEBUG_ERR1_1(text, p1)		XDEBUG_PRINT_1(XDEBUG_LEVEL_ERROR, text, p1)
#define XDEBUG_ERR1_2(text, p1, p2)		XDEBUG_PRINT_2(XDEBUG_LEVEL_ERROR, text, p1, p2)
#define XDEBUG_ERR1_3(text, p1, p2, p3)		XDEBUG_PRINT_3(XDEBUG_LEVEL_ERROR, text, p1, p2, p3)
#define XDEBUG_ERR1_4(text, p1, p2, p3, p4)		XDEBUG_PRINT_4(XDEBUG_LEVEL_ERROR, text, p1, p2, p3, p4)
#define XDEBUG_ERR1_5(text, p1, p2, p3, p4, p5)		XDEBUG_PRINT_5(XDEBUG_LEVEL_ERROR, text, p1, p2, p3, p4, p5)
#define XDEBUG_ERR1_6(text, p1, p2, p3, p4, p5, p6)		XDEBUG_PRINT_6(XDEBUG_LEVEL_ERROR, text, p1, p2, p3, p4, p5, p6)
#define XDEBUG_ERR1_7(text, p1, p2, p3, p4, p5, p6, p7)		XDEBUG_PRINT_7(XDEBUG_LEVEL_ERROR, text, p1, p2, p3, p4, p5, p6, p7)
#define XDEBUG_ERR1_8(text, p1, p2, p3, p4, p5, p6, p7, p8)		XDEBUG_PRINT_8(XDEBUG_LEVEL_ERROR, text, p1, p2, p3, p4, p5, p6, p7, p8)
#define XDEBUG_ERR1_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)		XDEBUG_PRINT_9(XDEBUG_LEVEL_ERROR, text, p1, p2, p3, p4, p5, p6, p7, p8, p9)
#define XDEBUG_ERR1_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10) XDEBUG_PRINT_10(XDEBUG_LEVEL_ERROR, text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)

#else		/* no debug code generated */

#define XDEBUG_ERR1_0(text)
#define XDEBUG_ERR1_1(text, p1)
#define XDEBUG_ERR1_2(text, p1, p2)
#define XDEBUG_ERR1_3(text, p1, p2, p3)
#define XDEBUG_ERR1_4(text, p1, p2, p3, p4)
#define XDEBUG_ERR1_5(text, p1, p2, p3, p4, p5)
#define XDEBUG_ERR1_6(text, p1, p2, p3, p4, p5, p6)
#define XDEBUG_ERR1_7(text, p1, p2, p3, p4, p5, p6, p7)
#define XDEBUG_ERR1_8(text, p1, p2, p3, p4, p5, p6, p7, p8)
#define XDEBUG_ERR1_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)
#define XDEBUG_ERR1_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)

#endif /* XDEBUG_CONFIG_COMPILE_LEVEL */


#if ((XDEBUG_CONFIG_COMPILE_LEVEL+1u) >= (XDEBUG_LEVEL_ERR2+1u))		/* debug code for this level needs to be generated */

#define XDEBUG_ERR2_0(text)		XDEBUG_PRINT_0(XDEBUG_LEVEL_ERROR, text)
#define XDEBUG_ERR2_1(text, p1)		XDEBUG_PRINT_1(XDEBUG_LEVEL_ERROR, text, p1)
#define XDEBUG_ERR2_2(text, p1, p2)		XDEBUG_PRINT_2(XDEBUG_LEVEL_ERROR, text, p1, p2)
#define XDEBUG_ERR2_3(text, p1, p2, p3)		XDEBUG_PRINT_3(XDEBUG_LEVEL_ERROR, text, p1, p2, p3)
#define XDEBUG_ERR2_4(text, p1, p2, p3, p4)		XDEBUG_PRINT_4(XDEBUG_LEVEL_ERROR, text, p1, p2, p3, p4)
#define XDEBUG_ERR2_5(text, p1, p2, p3, p4, p5)		XDEBUG_PRINT_5(XDEBUG_LEVEL_ERROR, text, p1, p2, p3, p4, p5)
#define XDEBUG_ERR2_6(text, p1, p2, p3, p4, p5, p6)		XDEBUG_PRINT_6(XDEBUG_LEVEL_ERROR, text, p1, p2, p3, p4, p5, p6)
#define XDEBUG_ERR2_7(text, p1, p2, p3, p4, p5, p6, p7)		XDEBUG_PRINT_7(XDEBUG_LEVEL_ERROR, text, p1, p2, p3, p4, p5, p6, p7)
#define XDEBUG_ERR2_8(text, p1, p2, p3, p4, p5, p6, p7, p8)		XDEBUG_PRINT_8(XDEBUG_LEVEL_ERROR, text, p1, p2, p3, p4, p5, p6, p7, p8)
#define XDEBUG_ERR2_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)		XDEBUG_PRINT_9(XDEBUG_LEVEL_ERROR, text, p1, p2, p3, p4, p5, p6, p7, p8, p9)
#define XDEBUG_ERR2_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)	XDEBUG_PRINT_10(XDEBUG_LEVEL_ERROR, text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)

#else		/* no debug code generated */

#define XDEBUG_ERR2_0(text)
#define XDEBUG_ERR2_1(text, p1)
#define XDEBUG_ERR2_2(text, p1, p2)
#define XDEBUG_ERR2_3(text, p1, p2, p3)
#define XDEBUG_ERR2_4(text, p1, p2, p3, p4)
#define XDEBUG_ERR2_5(text, p1, p2, p3, p4, p5)
#define XDEBUG_ERR2_6(text, p1, p2, p3, p4, p5, p6)
#define XDEBUG_ERR2_7(text, p1, p2, p3, p4, p5, p6, p7)
#define XDEBUG_ERR2_8(text, p1, p2, p3, p4, p5, p6, p7, p8)
#define XDEBUG_ERR2_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)
#define XDEBUG_ERR2_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)

#endif /* XDEBUG_CONFIG_COMPILE_LEVEL */


#if ((XDEBUG_CONFIG_COMPILE_LEVEL+1u) >= (XDEBUG_LEVEL_WARN1+1u))		/* debug code for this level needs to be generated */

#define XDEBUG_WARN1_0(text)		XDEBUG_PRINT_0(XDEBUG_LEVEL_WARNING, text)
#define XDEBUG_WARN1_1(text, p1)		XDEBUG_PRINT_1(XDEBUG_LEVEL_WARNING, text, p1)
#define XDEBUG_WARN1_2(text, p1, p2)		XDEBUG_PRINT_2(XDEBUG_LEVEL_WARNING, text, p1, p2)
#define XDEBUG_WARN1_3(text, p1, p2, p3)		XDEBUG_PRINT_3(XDEBUG_LEVEL_WARNING, text, p1, p2, p3)
#define XDEBUG_WARN1_4(text, p1, p2, p3, p4)		XDEBUG_PRINT_4(XDEBUG_LEVEL_WARNING, text, p1, p2, p3, p4)
#define XDEBUG_WARN1_5(text, p1, p2, p3, p4, p5)		XDEBUG_PRINT_5(XDEBUG_LEVEL_WARNING, text, p1, p2, p3, p4, p5)
#define XDEBUG_WARN1_6(text, p1, p2, p3, p4, p5, p6)		XDEBUG_PRINT_6(XDEBUG_LEVEL_WARNING, text, p1, p2, p3, p4, p5, p6)
#define XDEBUG_WARN1_7(text, p1, p2, p3, p4, p5, p6, p7)		XDEBUG_PRINT_7(XDEBUG_LEVEL_WARNING, text, p1, p2, p3, p4, p5, p6, p7)
#define XDEBUG_WARN1_8(text, p1, p2, p3, p4, p5, p6, p7, p8)		XDEBUG_PRINT_8(XDEBUG_LEVEL_WARNING, text, p1, p2, p3, p4, p5, p6, p7, p8)
#define XDEBUG_WARN1_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)		XDEBUG_PRINT_9(XDEBUG_LEVEL_WARNING, text, p1, p2, p3, p4, p5, p6, p7, p8, p9)
#define XDEBUG_WARN1_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)	XDEBUG_PRINT_10(XDEBUG_LEVEL_WARNING, text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)

#else		/* no debug code generated */

#define XDEBUG_WARN1_0(text)
#define XDEBUG_WARN1_1(text, p1)
#define XDEBUG_WARN1_2(text, p1, p2)
#define XDEBUG_WARN1_3(text, p1, p2, p3)
#define XDEBUG_WARN1_4(text, p1, p2, p3, p4)
#define XDEBUG_WARN1_5(text, p1, p2, p3, p4, p5)
#define XDEBUG_WARN1_6(text, p1, p2, p3, p4, p5, p6)
#define XDEBUG_WARN1_7(text, p1, p2, p3, p4, p5, p6, p7)
#define XDEBUG_WARN1_8(text, p1, p2, p3, p4, p5, p6, p7, p8)
#define XDEBUG_WARN1_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)
#define XDEBUG_WARN1_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)

#endif /* XDEBUG_CONFIG_COMPILE_LEVEL */


#if ((XDEBUG_CONFIG_COMPILE_LEVEL+1u) >= (XDEBUG_LEVEL_WARN2+1u))		/* debug code for this level needs to be generated */

#define XDEBUG_WARN2_0(text)		XDEBUG_PRINT_0(XDEBUG_LEVEL_CAUTION, text)
#define XDEBUG_WARN2_1(text, p1)		XDEBUG_PRINT_1(XDEBUG_LEVEL_CAUTION, text, p1)
#define XDEBUG_WARN2_2(text, p1, p2)		XDEBUG_PRINT_2(XDEBUG_LEVEL_CAUTION, text, p1, p2)
#define XDEBUG_WARN2_3(text, p1, p2, p3)		XDEBUG_PRINT_3(XDEBUG_LEVEL_CAUTION, text, p1, p2, p3)
#define XDEBUG_WARN2_4(text, p1, p2, p3, p4)		XDEBUG_PRINT_4(XDEBUG_LEVEL_CAUTION, text, p1, p2, p3, p4)
#define XDEBUG_WARN2_5(text, p1, p2, p3, p4, p5)		XDEBUG_PRINT_5(XDEBUG_LEVEL_CAUTION, text, p1, p2, p3, p4, p5)
#define XDEBUG_WARN2_6(text, p1, p2, p3, p4, p5, p6)		XDEBUG_PRINT_6(XDEBUG_LEVEL_CAUTION, text, p1, p2, p3, p4, p5, p6)
#define XDEBUG_WARN2_7(text, p1, p2, p3, p4, p5, p6, p7)		XDEBUG_PRINT_7(XDEBUG_LEVEL_CAUTION, text, p1, p2, p3, p4, p5, p6, p7)
#define XDEBUG_WARN2_8(text, p1, p2, p3, p4, p5, p6, p7, p8)		XDEBUG_PRINT_8(XDEBUG_LEVEL_CAUTION, text, p1, p2, p3, p4, p5, p6, p7, p8)
#define XDEBUG_WARN2_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)		XDEBUG_PRINT_9(XDEBUG_LEVEL_CAUTION, text, p1, p2, p3, p4, p5, p6, p7, p8, p9)
#define XDEBUG_WARN2_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10) XDEBUG_PRINT_10(XDEBUG_LEVEL_CAUTION, text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)

#else		/* no debug code generated */

#define XDEBUG_WARN2_0(text)
#define XDEBUG_WARN2_1(text, p1)
#define XDEBUG_WARN2_2(text, p1, p2)
#define XDEBUG_WARN2_3(text, p1, p2, p3)
#define XDEBUG_WARN2_4(text, p1, p2, p3, p4)
#define XDEBUG_WARN2_5(text, p1, p2, p3, p4, p5)
#define XDEBUG_WARN2_6(text, p1, p2, p3, p4, p5, p6)
#define XDEBUG_WARN2_7(text, p1, p2, p3, p4, p5, p6, p7)
#define XDEBUG_WARN2_8(text, p1, p2, p3, p4, p5, p6, p7, p8)
#define XDEBUG_WARN2_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)
#define XDEBUG_WARN2_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)

#endif /* XDEBUG_CONFIG_COMPILE_LEVEL */


#if ((XDEBUG_CONFIG_COMPILE_LEVEL+1u) >= (XDEBUG_LEVEL_TRACE1+1u))		/* debug code for this level needs to be generated */

#define XDEBUG_TRACE1_0(text)		XDEBUG_PRINT_0(XDEBUG_LEVEL_LOW_REPORT, text)
#define XDEBUG_TRACE1_1(text, p1)		XDEBUG_PRINT_1(XDEBUG_LEVEL_LOW_REPORT, text, p1)
#define XDEBUG_TRACE1_2(text, p1, p2)		XDEBUG_PRINT_2(XDEBUG_LEVEL_LOW_REPORT, text, p1, p2)
#define XDEBUG_TRACE1_3(text, p1, p2, p3)		XDEBUG_PRINT_3(XDEBUG_LEVEL_LOW_REPORT, text, p1, p2, p3)
#define XDEBUG_TRACE1_4(text, p1, p2, p3, p4)		XDEBUG_PRINT_4(XDEBUG_LEVEL_LOW_REPORT, text, p1, p2, p3, p4)
#define XDEBUG_TRACE1_5(text, p1, p2, p3, p4, p5)		XDEBUG_PRINT_5(XDEBUG_LEVEL_LOW_REPORT, text, p1, p2, p3, p4, p5)
#define XDEBUG_TRACE1_6(text, p1, p2, p3, p4, p5, p6)		XDEBUG_PRINT_6(XDEBUG_LEVEL_LOW_REPORT, text, p1, p2, p3, p4, p5, p6)
#define XDEBUG_TRACE1_7(text, p1, p2, p3, p4, p5, p6, p7)		XDEBUG_PRINT_7(XDEBUG_LEVEL_LOW_REPORT, text, p1, p2, p3, p4, p5, p6, p7)
#define XDEBUG_TRACE1_8(text, p1, p2, p3, p4, p5, p6, p7, p8)		XDEBUG_PRINT_8(XDEBUG_LEVEL_LOW_REPORT, text, p1, p2, p3, p4, p5, p6, p7, p8)
#define XDEBUG_TRACE1_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)		XDEBUG_PRINT_9(XDEBUG_LEVEL_LOW_REPORT, text, p1, p2, p3, p4, p5, p6, p7, p8, p9)
#define XDEBUG_TRACE1_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)  XDEBUG_PRINT_10(XDEBUG_LEVEL_LOW_REPORT, text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)

#else		/* no debug code generated */

#define XDEBUG_TRACE1_0(text)
#define XDEBUG_TRACE1_1(text, p1)
#define XDEBUG_TRACE1_2(text, p1, p2)
#define XDEBUG_TRACE1_3(text, p1, p2, p3)
#define XDEBUG_TRACE1_4(text, p1, p2, p3, p4)
#define XDEBUG_TRACE1_5(text, p1, p2, p3, p4, p5)
#define XDEBUG_TRACE1_6(text, p1, p2, p3, p4, p5, p6)
#define XDEBUG_TRACE1_7(text, p1, p2, p3, p4, p5, p6, p7)
#define XDEBUG_TRACE1_8(text, p1, p2, p3, p4, p5, p6, p7, p8)
#define XDEBUG_TRACE1_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)
#define XDEBUG_TRACE1_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)

#endif /* XDEBUG_CONFIG_COMPILE_LEVEL */


#if ((XDEBUG_CONFIG_COMPILE_LEVEL+1u) >= (XDEBUG_LEVEL_TRACE2+1u))		/* debug code for this level needs to be generated */

#define XDEBUG_TRACE2_0(text)		XDEBUG_PRINT_0(XDEBUG_LEVEL_HIGH_REPORT, text)
#define XDEBUG_TRACE2_1(text, p1)		XDEBUG_PRINT_1(XDEBUG_LEVEL_HIGH_REPORT, text, p1)
#define XDEBUG_TRACE2_2(text, p1, p2)		XDEBUG_PRINT_2(XDEBUG_LEVEL_HIGH_REPORT, text, p1, p2)
#define XDEBUG_TRACE2_3(text, p1, p2, p3)		XDEBUG_PRINT_3(XDEBUG_LEVEL_HIGH_REPORT, text, p1, p2, p3)
#define XDEBUG_TRACE2_4(text, p1, p2, p3, p4)		XDEBUG_PRINT_4(XDEBUG_LEVEL_HIGH_REPORT, text, p1, p2, p3, p4)
#define XDEBUG_TRACE2_5(text, p1, p2, p3, p4, p5)		XDEBUG_PRINT_5(XDEBUG_LEVEL_HIGH_REPORT, text, p1, p2, p3, p4, p5)
#define XDEBUG_TRACE2_6(text, p1, p2, p3, p4, p5, p6)		XDEBUG_PRINT_6(XDEBUG_LEVEL_HIGH_REPORT, text, p1, p2, p3, p4, p5, p6)
#define XDEBUG_TRACE2_7(text, p1, p2, p3, p4, p5, p6, p7)		XDEBUG_PRINT_7(XDEBUG_LEVEL_HIGH_REPORT, text, p1, p2, p3, p4, p5, p6, p7)
#define XDEBUG_TRACE2_8(text, p1, p2, p3, p4, p5, p6, p7, p8)		XDEBUG_PRINT_8(XDEBUG_LEVEL_HIGH_REPORT, text, p1, p2, p3, p4, p5, p6, p7, p8)
#define XDEBUG_TRACE2_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)		XDEBUG_PRINT_9(XDEBUG_LEVEL_HIGH_REPORT, text, p1, p2, p3, p4, p5, p6, p7, p8, p9)
#define XDEBUG_TRACE2_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)  XDEBUG_PRINT_10(XDEBUG_LEVEL_HIGH_REPORT, text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)

#else		/* no debug code generated */

#define XDEBUG_TRACE2_0(text)
#define XDEBUG_TRACE2_1(text, p1)
#define XDEBUG_TRACE2_2(text, p1, p2)
#define XDEBUG_TRACE2_3(text, p1, p2, p3)
#define XDEBUG_TRACE2_4(text, p1, p2, p3, p4)
#define XDEBUG_TRACE2_5(text, p1, p2, p3, p4, p5)
#define XDEBUG_TRACE2_6(text, p1, p2, p3, p4, p5, p6)
#define XDEBUG_TRACE2_7(text, p1, p2, p3, p4, p5, p6, p7)
#define XDEBUG_TRACE2_8(text, p1, p2, p3, p4, p5, p6, p7, p8)
#define XDEBUG_TRACE2_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)
#define XDEBUG_TRACE2_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)

#endif /* XDEBUG_CONFIG_COMPILE_LEVEL */


#if ((XDEBUG_CONFIG_COMPILE_LEVEL+1u) >= (XDEBUG_LEVEL_TRACE3+1u))		/* debug code for this level needs to be generated */

#define XDEBUG_TRACE3_0(text)		XDEBUG_PRINT_0(XDEBUG_LEVEL_HIGH_REPORT, text)
#define XDEBUG_TRACE3_1(text, p1)		XDEBUG_PRINT_1(XDEBUG_LEVEL_HIGH_REPORT, text, p1)
#define XDEBUG_TRACE3_2(text, p1, p2)		XDEBUG_PRINT_2(XDEBUG_LEVEL_HIGH_REPORT, text, p1, p2)
#define XDEBUG_TRACE3_3(text, p1, p2, p3)		XDEBUG_PRINT_3(XDEBUG_LEVEL_HIGH_REPORT, text, p1, p2, p3)
#define XDEBUG_TRACE3_4(text, p1, p2, p3, p4)		XDEBUG_PRINT_4(XDEBUG_LEVEL_HIGH_REPORT, text, p1, p2, p3, p4)
#define XDEBUG_TRACE3_5(text, p1, p2, p3, p4, p5)		XDEBUG_PRINT_5(XDEBUG_LEVEL_HIGH_REPORT, text, p1, p2, p3, p4, p5)
#define XDEBUG_TRACE3_6(text, p1, p2, p3, p4, p5, p6)		XDEBUG_PRINT_6(XDEBUG_LEVEL_HIGH_REPORT, text, p1, p2, p3, p4, p5, p6)
#define XDEBUG_TRACE3_7(text, p1, p2, p3, p4, p5, p6, p7)		XDEBUG_PRINT_7(XDEBUG_LEVEL_HIGH_REPORT, text, p1, p2, p3, p4, p5, p6, p7)
#define XDEBUG_TRACE3_8(text, p1, p2, p3, p4, p5, p6, p7, p8)		XDEBUG_PRINT_8(XDEBUG_LEVEL_HIGH_REPORT, text, p1, p2, p3, p4, p5, p6, p7, p8)
#define XDEBUG_TRACE3_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)		XDEBUG_PRINT_9(XDEBUG_LEVEL_HIGH_REPORT, text, p1, p2, p3, p4, p5, p6, p7, p8, p9)
#define XDEBUG_TRACE3_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)  XDEBUG_PRINT_10(XDEBUG_LEVEL_HIGH_REPORT, text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)

#else		/* no debug code generated */

#define XDEBUG_TRACE3_0(text)
#define XDEBUG_TRACE3_1(text, p1)
#define XDEBUG_TRACE3_2(text, p1, p2)
#define XDEBUG_TRACE3_3(text, p1, p2, p3)
#define XDEBUG_TRACE3_4(text, p1, p2, p3, p4)
#define XDEBUG_TRACE3_5(text, p1, p2, p3, p4, p5)
#define XDEBUG_TRACE3_6(text, p1, p2, p3, p4, p5, p6)
#define XDEBUG_TRACE3_7(text, p1, p2, p3, p4, p5, p6, p7)
#define XDEBUG_TRACE3_8(text, p1, p2, p3, p4, p5, p6, p7, p8)
#define XDEBUG_TRACE3_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)
#define XDEBUG_TRACE3_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)

#endif /* XDEBUG_CONFIG_COMPILE_LEVEL */



/*****************************************************************************/
/* expression check macros - if the expression is FALSE it prints an error message with the expression text */

/* NOTE: the checked expression is executed in debug and non-debug compilation (different from ASSERT)
  Example usage in code:
    if (! XDEBUG_CHECK( DoBar() == XSTATUS_OK ))
        return BAR_ERROR;
  or :
    if (! XDEBUG_CHECK( (stat = DoFoo()) == XSTATUS_OK ))
        return stat;

    or, in another coding style:

    XDEBUG_CHECK( (stat = DoFoo()) == OK );
	if (stat == OK)
        XDEBUG_CHECK( (stat = DoBar()) == OK) ;
    if . . .
*/

/* NOTE: these are defined with the C logical OR (||) assuming the order of arguments evaluation - but this is ANSI C standard */

#if ((XDEBUG_CONFIG_COMPILE_LEVEL+1u) >= (XDEBUG_LEVEL_ERR1+1u))		/* debug code for this level needs to be generated */

/* XDEBUG_CHECK1 might be defined in xdebug_api.h first, so we undefine it */
#ifndef XDEBUG_CHECK1
#define XDEBUG_CHECK1(expression)	((expression) ||  \
		(XDEBUG_PrintMsg_ln(& _XDEBUG_MsgInfo,  __LINE__, XDEBUG_LEVEL_ERROR, "**** XDEBUG_CHECK1 failed on:", expression), 0))
#endif /* ifndef XDEBUG_CHECK1 */
#endif /* XDEBUG_CONFIG_COMPILE_LEVEL */


#if ((XDEBUG_CONFIG_COMPILE_LEVEL+1u) >= (XDEBUG_LEVEL_ERR2+1u))		/* debug code for this level needs to be generated */

/* XDEBUG_CHECK2 might be defined in xdebug_api.h first, so we undefine it */
#ifndef XDEBUG_CHECK2
#define XDEBUG_CHECK2(expression)	((expression) ||  \
		(XDEBUG_PrintMsg_ln(& _XDEBUG_MsgInfo,  __LINE__, XDEBUG_LEVEL_ERROR, "**** XDEBUG_CHECK2 failed on:", expression ), 0))
#endif /* ifndef XDEBUG_CHECK2 */
#endif /* XDEBUG_CONFIG_COMPILE_LEVEL */


#if ((XDEBUG_CONFIG_COMPILE_LEVEL+1u) > (XDEBUG_LEVEL_NONE+1u))		/* debug code needs to be generated */

/* macro to goto exit point on error */
/* uses a check macro with a specific message */

/* _XDEBUG_CHECK_GO might be defined in xdebug_api.h first, undefine it */
#ifndef _XDEBUG_CHECK_GO
#define _XDEBUG_CHECK_GO(expression)	( (expression) ||   \
		(XDEBUG_PrintMsg_ln(& _XDEBUG_MsgInfo,  __LINE__, XDEBUG_LEVEL_ERROR, "**** XERR_GO on: ", #expression ), 0))
#endif /* ifndef _XDEBUG_CHECK_GO */


/* macro to "raise" an error - set a status to an error value, print a standard message, and goto exit point */

/* _XDEBUG_CHECK_RAISE might be defined in xdebug_api.h first, undefine it */
#ifndef _XDEBUG_CHECK_RAISE
#define _XDEBUG_CHECK_RAISE(stat, err)	( (stat = (err)), \
	XDEBUG_PrintMsg_ln(& _XDEBUG_MsgInfo,  __LINE__, XDEBUG_LEVEL_ERROR, "**** XERR_RAISE : ", #err), 0)
#endif /* ifndef _XDEBUG_CHECK_RAISE */


/* macro to "recover" from an error - set a status to XSTATUS_OK */

/* XERR_RECOVER might be defined in xdebug_api.h first, undefine it */
#ifndef XERR_RECOVER
#define XERR_RECOVER(stat)	( (stat = (XSTATUS_OK)), \
	XDEBUG_PrintMsg_ln(& _XDEBUG_MsgInfo,  __LINE__, XDEBUG_LEVEL_ERROR, "**** XERR_RECOVER") )
#endif /* ifndef XERR_RECOVER */

#endif /* XDEBUG_CONFIG_COMPILE_LEVEL */



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
XSTATUS XDEBUG_Shut(void);
/*!<
  \Description: shut module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK if ok, other if failed
\*===========================================================================*/


/*===========================================================================*/
/*lint -save -e960 */ /* var_args */
XSTATUS XDEBUG_PrintMsg_ln(const XDEBUG_MSG_INFO *msgInfo, int line_no, XULONG level, const char * format, ...);
/*lint -restore */
/*!<
  \Description: print a formatted message with the XDEBUG message info at trace level 'level' to the output streams
  \Parameters:
      \- msgInfo : pointer to message info, or NULL if this message has no extra info
      \- level : message trace level - to be compared with the trace level of the message file, group, etc.
      \- format : same as C printf() format and its arguments
  \Returns: XSTATUS_OK if ok, other if failed
\*===========================================================================*/


/*===========================================================================*/
XSTATUS XDEBUG_Print_Text_ln(const XDEBUG_MSG_INFO *msgInfo, int line_no, XULONG level, const char *text);
/*!<
  \Description: print a text message with the XDEBUG message info at trace level 'level' to the output streams
  \Parameters:
      \- msgInfo : pointer to message info, or NULL if this message has no extra info
      \- level : message trace level - to be compared with the trace level of the message file, group, etc.
      \- text : text message (no parameters)
  \Returns: XSTATUS_OK if ok, other if failed
\*===========================================================================*/

/*===========================================================================*/
#define XDEBUG_DISK_EVENT 	int
/* This should be XDEBUG_Disk_Status, but it exists in other places as well... */
void Xdebug_Disk_Status(const char *disk_name, XDEBUG_DISK_EVENT disk_status);
/*!<
  \Description: Notify XDEBUG module what is the current disk status
  \Parameters:
      \- dist_status : READY, NOT_READY, FLASH before set to not ready
  \Returns: void
\*===========================================================================*/



#ifdef __cplusplus
}
#endif

#include "xdebug_api.h"

#endif /*_XDEBUG_H_*/

/* Even if we didn't actually include this file (for example, we're within XDebug itself), we need the levels) */
#if !defined(XDEBUG_LEVEL_NONE)
#define XDEBUG_LEVEL_NONE		0u
#endif

#if !defined(XDEBUG_LEVEL_ERR1)
#define XDEBUG_LEVEL_ERR1		1u
#endif

#if !defined(XDEBUG_LEVEL_ERR2)
#define XDEBUG_LEVEL_ERR2		2u
#endif

#if !defined(XDEBUG_LEVEL_WARN1)
#define XDEBUG_LEVEL_WARN1		3u
#endif

#if !defined(XDEBUG_LEVEL_WARN2)
#define XDEBUG_LEVEL_WARN2		4u
#endif

#if !defined(XDEBUG_LEVEL_TRACE1)
#define XDEBUG_LEVEL_TRACE1		5u
#endif

#if !defined(XDEBUG_LEVEL_TRACE2)
#define XDEBUG_LEVEL_TRACE2		6u
#endif

#if !defined(XDEBUG_LEVEL_TRACE3)
#define XDEBUG_LEVEL_TRACE3		7u
#endif

#if !defined(XDEBUG_LEVEL_MAX)
#define XDEBUG_LEVEL_MAX		7u	/* maximal trace level */
#endif

/* End repetitive garbage */

