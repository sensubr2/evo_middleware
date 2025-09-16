/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: XDEBUG - debug mesasages library API

  ===========================================================================
  VSS file:    $Workfile: xdebug.h $    $Revision: 6 $
  VSS last change:    $Author: Dkharito $    $Date: 12/01/03 8:52p $    $Modtime: 12/01/03 11:47a $

\*****************************************************************************/

#ifndef _XDEBUG_H_
#define _XDEBUG_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"


#ifdef __cplusplus
extern "C" {
#endif


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* component error statuses */
typedef XSTATUS		XDEBUG_STATUS;

#define XDEBUG_OK	(X_OK)
#define XDEBUG_ERROR	(X_ERROR)


/*****************************************************************************/
/* debug messages levels - to allow filtering of messages at different levels of detail */
/* NOTE: these must be "#define" and not "enum" because we use them in "#if" statements */

#define XDEBUG_LEVEL_NONE		0	/* no debug output */
#define XDEBUG_LEVEL_ERR1		1	/* error messages level */
#define XDEBUG_LEVEL_ERR2		2
#define XDEBUG_LEVEL_WARN1		3	/* warning messages levels */
#define XDEBUG_LEVEL_WARN2		4
#define XDEBUG_LEVEL_TRACE1		5	/* trace messages levels */
#define XDEBUG_LEVEL_TRACE2		6
#define XDEBUG_LEVEL_TRACE3		7
#define XDEBUG_LEVEL_MAX		XDEBUG_LEVEL_TRACE3	/* maximal trace level */

typedef int		XDEBUG_LEVEL;	/* debug level type */


/* define this macro for code size optimization - this is the max debug level for which calls to output
  debug messages will be generated, or XDEBUG_LEVEL_NONE if no debug code should be
  generated.
  This macro can be defined in the project build file, or per each source file.
  But if it is not defined, we define it here :
*/
#ifndef XDEBUG_CONFIG_COMPILE_LEVEL
#define XDEBUG_CONFIG_COMPILE_LEVEL		XDEBUG_LEVEL_MAX	 /* by default we generate code for all message levels */
#endif /* not XDEBUG_CONFIG_COMPILE_LEVEL */


/*****************************************************************************/
/* files and groups ids for source files that call XDEBUG */

#define XDEBUG_MAX_GROUPS		64 /* max groups */
#define XDEBUG_MAX_GROUP_FILES		32 /* max files in a group */

#define XDEBUG_ALL_GROUPS_ID		(0) /* this group id is reserved to refer to all groups */
#define XDEBUG_ALL_GROUP_FILES_ID		(0) /* this file id is reserved id to refer to all files in a group */


/*****************************************************************************/
/* XDEBUG debug msg info structure */

/* NOTE: to declare these structures and set their values use the XDEBUG_DEFINE_... macros below */

/* source files group debug info struct */
typedef struct XDEBUG_GROUP_INFO_ {
	int groupId;	/* group unique id */
	char * groupName;	/* group name string - to print in debug messages */
} XDEBUG_GROUP_INFO;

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
	XDEBUG_GROUP_INFO * groupInfo;	/* group info */
	XDEBUG_FILE_INFO * fileInfo;	/* source file info */
	XDEBUG_FUNC_INFO * funcInfo;	/* function info */
} XDEBUG_MSG_INFO;


#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)	/* if some debug code needs to be generated */

/* a macro to declare and initialize a default XDEBUG group info structure for the current source file */
/* NOTE: every C file must declare this macro - or it can be declared in a common H file */
#define XDEBUG_DEFINE_GROUP_INFO(groupId, groupName) \
	static XDEBUG_GROUP_INFO	_XDEBUG_GroupInfo = { groupId, groupName }


/* a macro to declare and initialize a default XDEBUG file info structure for the current source file */
/* NOTE: every C file must declare this macro in its global variables list */
#define XDEBUG_DEFINE_FILE_INFO(fileId, fileName) \
	static XDEBUG_FILE_INFO	_XDEBUG_FileInfo = { fileId, fileName }


/* a macro to declare and initialize a default XDEBUG function info struct for the current function */
/* NOTE: every function must declare this macro in its variables list */
#ifdef _MSC_VER /* Microsoft compiler has a problem with using __LINE__ for static variable initialization in a function */
#define XDEBUG_DEFINE_FUNC_INFO(funcName) \
	static XDEBUG_FUNC_INFO	_XDEBUG_FuncInfo = { 0, funcName }; \
	static XDEBUG_MSG_INFO	_XDEBUG_MsgInfo = {& _XDEBUG_GroupInfo, & _XDEBUG_FileInfo, & _XDEBUG_FuncInfo}

#else /* not _MSC_VER */
#define XDEBUG_DEFINE_FUNC_INFO(funcName) \
	static XDEBUG_FUNC_INFO	_XDEBUG_FuncInfo = { __LINE__, funcName }; \
	static XDEBUG_MSG_INFO	_XDEBUG_MsgInfo = {& _XDEBUG_GroupInfo, & _XDEBUG_FileInfo, & _XDEBUG_FuncInfo}
#endif /* not _MSC_VER */


#else		/* no debug code needs to be generated */

#define XDEBUG_DEFINE_GROUP_INFO(groupId, groupName) \
	static char _XDEBUG_NoGroupInfo /* just a placeholder for C compilation */

#define XDEBUG_DEFINE_FILE_INFO(fileId, fileName) \
	static char _XDEBUG_NoFileInfo /* just a placeholder for C compilation */

#define XDEBUG_DEFINE_FUNC_INFO(funcName) \
	static char _XDEBUG_NoFuncInfo /* just a placeholder for C compilation */

#endif /* XDEBUG_CONFIG_COMPILE_LEVEL */


/*****************************************************************************/
/* macros to print a message with the default XDEBUG msg info at some trace level with
  different numbers of arguments

  NOTE: for code size optimization, to allow to #ifdef out the debug code according to the message trace level,
  source files should NOT use these XDEBUG_PRINT_ macros directly - use the other macros below
*/

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)		/* debug code needs to be generated */

#define XDEBUG_PRINT_0(level, text)		(XDEBUG_PrintMsg(& _XDEBUG_MsgInfo, level, text))
#define XDEBUG_PRINT_1(level, text, p1)		(XDEBUG_PrintMsg(& _XDEBUG_MsgInfo, level, text, p1))
#define XDEBUG_PRINT_2(level, text, p1, p2)		(XDEBUG_PrintMsg(& _XDEBUG_MsgInfo, level, text, p1, p2))
#define XDEBUG_PRINT_3(level, text, p1, p2, p3)		(XDEBUG_PrintMsg(& _XDEBUG_MsgInfo, level, text, p1, p2, p3))
#define XDEBUG_PRINT_4(level, text, p1, p2, p3, p4)		(XDEBUG_PrintMsg(& _XDEBUG_MsgInfo, level, text, p1, p2, p3, p4))
#define XDEBUG_PRINT_5(level, text, p1, p2, p3, p4, p5)		(XDEBUG_PrintMsg(& _XDEBUG_MsgInfo, level, text, p1, p2, p3, p4, p5))
#define XDEBUG_PRINT_6(level, text, p1, p2, p3, p4, p5, p6)		(XDEBUG_PrintMsg(& _XDEBUG_MsgInfo, level, text, p1, p2, p3, p4, p5, p6))
#define XDEBUG_PRINT_7(level, text, p1, p2, p3, p4, p5, p6, p7)		(XDEBUG_PrintMsg(& _XDEBUG_MsgInfo, level, text, p1, p2, p3, p4, p5, p6, p7))
#define XDEBUG_PRINT_8(level, text, p1, p2, p3, p4, p5, p6, p7, p8)		(XDEBUG_PrintMsg(& _XDEBUG_MsgInfo, level, text, p1, p2, p3, p4, p5, p6, p7, p8))
#define XDEBUG_PRINT_9(level, text, p1, p2, p3, p4, p5, p6, p7, p8, p9)		(XDEBUG_PrintMsg(& _XDEBUG_MsgInfo, level, text, p1, p2, p3, p4, p5, p6, p7, p8, p9))
#define XDEBUG_PRINT_10(level, text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10) \
	(XDEBUG_PrintMsg(& _XDEBUG_MsgInfo, level, text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10))

#else		/* no debug code generated */

#define XDEBUG_PRINT_0(level, text)		(XDEBUG_OK)
#define XDEBUG_PRINT_1(level, text, p1)		(XDEBUG_OK)
#define XDEBUG_PRINT_2(level, text, p1, p2)		(XDEBUG_OK)
#define XDEBUG_PRINT_3(level, text, p1, p2, p3)		(XDEBUG_OK)
#define XDEBUG_PRINT_4(level, text, p1, p2, p3, p4)		(XDEBUG_OK)
#define XDEBUG_PRINT_5(level, text, p1, p2, p3, p4, p5)		(XDEBUG_OK)
#define XDEBUG_PRINT_6(level, text, p1, p2, p3, p4, p5, p6)		(XDEBUG_OK)
#define XDEBUG_PRINT_7(level, text, p1, p2, p3, p4, p5, p6, p7)		(XDEBUG_OK)
#define XDEBUG_PRINT_8(level, text, p1, p2, p3, p4, p5, p6, p7, p8)		(XDEBUG_OK)
#define XDEBUG_PRINT_9(level, text, p1, p2, p3, p4, p5, p6, p7, p8, p9)		(XDEBUG_OK)
#define XDEBUG_PRINT_10(level, text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)		(XDEBUG_OK)

#endif /* XDEBUG_CONFIG_COMPILE_LEVEL */


/*****************************************************************************/
/* macros to print a debug message at the required trace, warning, or error levels with different
   numbers of arguments.

  NOTE: for code size optimization, to allow to #ifdef out the debug code according to the message trace level,
   files should use these macros below (and NOT the XDEBUG_PRINT_ macros above)
*/


#if (XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_ERR1)		/* debug code for this level needs to be generated */

#define XDEBUG_ERR1_0(text)		(XDEBUG_PRINT_0(XDEBUG_LEVEL_ERR1, text))
#define XDEBUG_ERR1_1(text, p1)		(XDEBUG_PRINT_1(XDEBUG_LEVEL_ERR1, text, p1))
#define XDEBUG_ERR1_2(text, p1, p2)		(XDEBUG_PRINT_2(XDEBUG_LEVEL_ERR1, text, p1, p2))
#define XDEBUG_ERR1_3(text, p1, p2, p3)		(XDEBUG_PRINT_3(XDEBUG_LEVEL_ERR1, text, p1, p2, p3))
#define XDEBUG_ERR1_4(text, p1, p2, p3, p4)		(XDEBUG_PRINT_4(XDEBUG_LEVEL_ERR1, text, p1, p2, p3, p4))
#define XDEBUG_ERR1_5(text, p1, p2, p3, p4, p5)		(XDEBUG_PRINT_5(XDEBUG_LEVEL_ERR1, text, p1, p2, p3, p4, p5))
#define XDEBUG_ERR1_6(text, p1, p2, p3, p4, p5, p6)		(XDEBUG_PRINT_6(XDEBUG_LEVEL_ERR1, text, p1, p2, p3, p4, p5, p6))
#define XDEBUG_ERR1_7(text, p1, p2, p3, p4, p5, p6, p7)		(XDEBUG_PRINT_7(XDEBUG_LEVEL_ERR1, text, p1, p2, p3, p4, p5, p6, p7))
#define XDEBUG_ERR1_8(text, p1, p2, p3, p4, p5, p6, p7, p8)		(XDEBUG_PRINT_8(XDEBUG_LEVEL_ERR1, text, p1, p2, p3, p4, p5, p6, p7, p8))
#define XDEBUG_ERR1_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)		(XDEBUG_PRINT_9(XDEBUG_LEVEL_ERR1, text, p1, p2, p3, p4, p5, p6, p7, p8, p9))
#define XDEBUG_ERR1_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10) \
	(XDEBUG_PRINT_10(XDEBUG_LEVEL_ERR1, text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10))

#else		/* no debug code generated */

#define XDEBUG_ERR1_0(text)		(XDEBUG_OK)
#define XDEBUG_ERR1_1(text, p1)		(XDEBUG_OK)
#define XDEBUG_ERR1_2(text, p1, p2)		(XDEBUG_OK)
#define XDEBUG_ERR1_3(text, p1, p2, p3)		(XDEBUG_OK)
#define XDEBUG_ERR1_4(text, p1, p2, p3, p4)		(XDEBUG_OK)
#define XDEBUG_ERR1_5(text, p1, p2, p3, p4, p5)		(XDEBUG_OK)
#define XDEBUG_ERR1_6(text, p1, p2, p3, p4, p5, p6)		(XDEBUG_OK)
#define XDEBUG_ERR1_7(text, p1, p2, p3, p4, p5, p6, p7)		(XDEBUG_OK)
#define XDEBUG_ERR1_8(text, p1, p2, p3, p4, p5, p6, p7, p8)		(XDEBUG_OK)
#define XDEBUG_ERR1_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)		(XDEBUG_OK)
#define XDEBUG_ERR1_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)		(XDEBUG_OK)

#endif /* XDEBUG_CONFIG_COMPILE_LEVEL */


#if (XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_ERR2)		/* debug code for this level needs to be generated */

#define XDEBUG_ERR2_0(text)		(XDEBUG_PRINT_0(XDEBUG_LEVEL_ERR2, text))
#define XDEBUG_ERR2_1(text, p1)		(XDEBUG_PRINT_1(XDEBUG_LEVEL_ERR2, text, p1))
#define XDEBUG_ERR2_2(text, p1, p2)		(XDEBUG_PRINT_2(XDEBUG_LEVEL_ERR2, text, p1, p2))
#define XDEBUG_ERR2_3(text, p1, p2, p3)		(XDEBUG_PRINT_3(XDEBUG_LEVEL_ERR2, text, p1, p2, p3))
#define XDEBUG_ERR2_4(text, p1, p2, p3, p4)		(XDEBUG_PRINT_4(XDEBUG_LEVEL_ERR2, text, p1, p2, p3, p4))
#define XDEBUG_ERR2_5(text, p1, p2, p3, p4, p5)		(XDEBUG_PRINT_5(XDEBUG_LEVEL_ERR2, text, p1, p2, p3, p4, p5))
#define XDEBUG_ERR2_6(text, p1, p2, p3, p4, p5, p6)		(XDEBUG_PRINT_6(XDEBUG_LEVEL_ERR2, text, p1, p2, p3, p4, p5, p6))
#define XDEBUG_ERR2_7(text, p1, p2, p3, p4, p5, p6, p7)		(XDEBUG_PRINT_7(XDEBUG_LEVEL_ERR2, text, p1, p2, p3, p4, p5, p6, p7))
#define XDEBUG_ERR2_8(text, p1, p2, p3, p4, p5, p6, p7, p8)		(XDEBUG_PRINT_8(XDEBUG_LEVEL_ERR2, text, p1, p2, p3, p4, p5, p6, p7, p8))
#define XDEBUG_ERR2_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)		(XDEBUG_PRINT_9(XDEBUG_LEVEL_ERR2, text, p1, p2, p3, p4, p5, p6, p7, p8, p9))
#define XDEBUG_ERR2_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10) \
	(XDEBUG_PRINT_10(XDEBUG_LEVEL_ERR2, text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10))

#else		/* no debug code generated */

#define XDEBUG_ERR2_0(text)		(XDEBUG_OK)
#define XDEBUG_ERR2_1(text, p1)		(XDEBUG_OK)
#define XDEBUG_ERR2_2(text, p1, p2)		(XDEBUG_OK)
#define XDEBUG_ERR2_3(text, p1, p2, p3)		(XDEBUG_OK)
#define XDEBUG_ERR2_4(text, p1, p2, p3, p4)		(XDEBUG_OK)
#define XDEBUG_ERR2_5(text, p1, p2, p3, p4, p5)		(XDEBUG_OK)
#define XDEBUG_ERR2_6(text, p1, p2, p3, p4, p5, p6)		(XDEBUG_OK)
#define XDEBUG_ERR2_7(text, p1, p2, p3, p4, p5, p6, p7)		(XDEBUG_OK)
#define XDEBUG_ERR2_8(text, p1, p2, p3, p4, p5, p6, p7, p8)		(XDEBUG_OK)
#define XDEBUG_ERR2_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)		(XDEBUG_OK)
#define XDEBUG_ERR2_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)		(XDEBUG_OK)

#endif /* XDEBUG_CONFIG_COMPILE_LEVEL */


#if (XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_WARN1)		/* debug code for this level needs to be generated */

#define XDEBUG_WARN1_0(text)		(XDEBUG_PRINT_0(XDEBUG_LEVEL_WARN1, text))
#define XDEBUG_WARN1_1(text, p1)		(XDEBUG_PRINT_1(XDEBUG_LEVEL_WARN1, text, p1))
#define XDEBUG_WARN1_2(text, p1, p2)		(XDEBUG_PRINT_2(XDEBUG_LEVEL_WARN1, text, p1, p2))
#define XDEBUG_WARN1_3(text, p1, p2, p3)		(XDEBUG_PRINT_3(XDEBUG_LEVEL_WARN1, text, p1, p2, p3))
#define XDEBUG_WARN1_4(text, p1, p2, p3, p4)		(XDEBUG_PRINT_4(XDEBUG_LEVEL_WARN1, text, p1, p2, p3, p4))
#define XDEBUG_WARN1_5(text, p1, p2, p3, p4, p5)		(XDEBUG_PRINT_5(XDEBUG_LEVEL_WARN1, text, p1, p2, p3, p4, p5))
#define XDEBUG_WARN1_6(text, p1, p2, p3, p4, p5, p6)		(XDEBUG_PRINT_6(XDEBUG_LEVEL_WARN1, text, p1, p2, p3, p4, p5, p6))
#define XDEBUG_WARN1_7(text, p1, p2, p3, p4, p5, p6, p7)		(XDEBUG_PRINT_7(XDEBUG_LEVEL_WARN1, text, p1, p2, p3, p4, p5, p6, p7))
#define XDEBUG_WARN1_8(text, p1, p2, p3, p4, p5, p6, p7, p8)		(XDEBUG_PRINT_8(XDEBUG_LEVEL_WARN1, text, p1, p2, p3, p4, p5, p6, p7, p8))
#define XDEBUG_WARN1_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)		(XDEBUG_PRINT_9(XDEBUG_LEVEL_WARN1, text, p1, p2, p3, p4, p5, p6, p7, p8, p9))
#define XDEBUG_WARN1_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10) \
	(XDEBUG_PRINT_10(XDEBUG_LEVEL_WARN1, text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10))

#else		/* no debug code generated */

#define XDEBUG_WARN1_0(text)		(XDEBUG_OK)
#define XDEBUG_WARN1_1(text, p1)		(XDEBUG_OK)
#define XDEBUG_WARN1_2(text, p1, p2)		(XDEBUG_OK)
#define XDEBUG_WARN1_3(text, p1, p2, p3)		(XDEBUG_OK)
#define XDEBUG_WARN1_4(text, p1, p2, p3, p4)		(XDEBUG_OK)
#define XDEBUG_WARN1_5(text, p1, p2, p3, p4, p5)		(XDEBUG_OK)
#define XDEBUG_WARN1_6(text, p1, p2, p3, p4, p5, p6)		(XDEBUG_OK)
#define XDEBUG_WARN1_7(text, p1, p2, p3, p4, p5, p6, p7)		(XDEBUG_OK)
#define XDEBUG_WARN1_8(text, p1, p2, p3, p4, p5, p6, p7, p8)		(XDEBUG_OK)
#define XDEBUG_WARN1_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)		(XDEBUG_OK)
#define XDEBUG_WARN1_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)		(XDEBUG_OK)

#endif /* XDEBUG_CONFIG_COMPILE_LEVEL */


#if (XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_WARN2)		/* debug code for this level needs to be generated */

#define XDEBUG_WARN2_0(text)		(XDEBUG_PRINT_0(XDEBUG_LEVEL_WARN2, text))
#define XDEBUG_WARN2_1(text, p1)		(XDEBUG_PRINT_1(XDEBUG_LEVEL_WARN2, text, p1))
#define XDEBUG_WARN2_2(text, p1, p2)		(XDEBUG_PRINT_2(XDEBUG_LEVEL_WARN2, text, p1, p2))
#define XDEBUG_WARN2_3(text, p1, p2, p3)		(XDEBUG_PRINT_3(XDEBUG_LEVEL_WARN2, text, p1, p2, p3))
#define XDEBUG_WARN2_4(text, p1, p2, p3, p4)		(XDEBUG_PRINT_4(XDEBUG_LEVEL_WARN2, text, p1, p2, p3, p4))
#define XDEBUG_WARN2_5(text, p1, p2, p3, p4, p5)		(XDEBUG_PRINT_5(XDEBUG_LEVEL_WARN2, text, p1, p2, p3, p4, p5))
#define XDEBUG_WARN2_6(text, p1, p2, p3, p4, p5, p6)		(XDEBUG_PRINT_6(XDEBUG_LEVEL_WARN2, text, p1, p2, p3, p4, p5, p6))
#define XDEBUG_WARN2_7(text, p1, p2, p3, p4, p5, p6, p7)		(XDEBUG_PRINT_7(XDEBUG_LEVEL_WARN2, text, p1, p2, p3, p4, p5, p6, p7))
#define XDEBUG_WARN2_8(text, p1, p2, p3, p4, p5, p6, p7, p8)		(XDEBUG_PRINT_8(XDEBUG_LEVEL_WARN2, text, p1, p2, p3, p4, p5, p6, p7, p8))
#define XDEBUG_WARN2_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)		(XDEBUG_PRINT_9(XDEBUG_LEVEL_WARN2, text, p1, p2, p3, p4, p5, p6, p7, p8, p9))
#define XDEBUG_WARN2_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10) \
	(XDEBUG_PRINT_10(XDEBUG_LEVEL_WARN2, text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10))

#else		/* no debug code generated */

#define XDEBUG_WARN2_0(text)		(XDEBUG_OK)
#define XDEBUG_WARN2_1(text, p1)		(XDEBUG_OK)
#define XDEBUG_WARN2_2(text, p1, p2)		(XDEBUG_OK)
#define XDEBUG_WARN2_3(text, p1, p2, p3)		(XDEBUG_OK)
#define XDEBUG_WARN2_4(text, p1, p2, p3, p4)		(XDEBUG_OK)
#define XDEBUG_WARN2_5(text, p1, p2, p3, p4, p5)		(XDEBUG_OK)
#define XDEBUG_WARN2_6(text, p1, p2, p3, p4, p5, p6)		(XDEBUG_OK)
#define XDEBUG_WARN2_7(text, p1, p2, p3, p4, p5, p6, p7)		(XDEBUG_OK)
#define XDEBUG_WARN2_8(text, p1, p2, p3, p4, p5, p6, p7, p8)		(XDEBUG_OK)
#define XDEBUG_WARN2_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)		(XDEBUG_OK)
#define XDEBUG_WARN2_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)		(XDEBUG_OK)

#endif /* XDEBUG_CONFIG_COMPILE_LEVEL */


#if (XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_TRACE1)		/* debug code for this level needs to be generated */

#define XDEBUG_TRACE1_0(text)		(XDEBUG_PRINT_0(XDEBUG_LEVEL_TRACE1, text))
#define XDEBUG_TRACE1_1(text, p1)		(XDEBUG_PRINT_1(XDEBUG_LEVEL_TRACE1, text, p1))
#define XDEBUG_TRACE1_2(text, p1, p2)		(XDEBUG_PRINT_2(XDEBUG_LEVEL_TRACE1, text, p1, p2))
#define XDEBUG_TRACE1_3(text, p1, p2, p3)		(XDEBUG_PRINT_3(XDEBUG_LEVEL_TRACE1, text, p1, p2, p3))
#define XDEBUG_TRACE1_4(text, p1, p2, p3, p4)		(XDEBUG_PRINT_4(XDEBUG_LEVEL_TRACE1, text, p1, p2, p3, p4))
#define XDEBUG_TRACE1_5(text, p1, p2, p3, p4, p5)		(XDEBUG_PRINT_5(XDEBUG_LEVEL_TRACE1, text, p1, p2, p3, p4, p5))
#define XDEBUG_TRACE1_6(text, p1, p2, p3, p4, p5, p6)		(XDEBUG_PRINT_6(XDEBUG_LEVEL_TRACE1, text, p1, p2, p3, p4, p5, p6))
#define XDEBUG_TRACE1_7(text, p1, p2, p3, p4, p5, p6, p7)		(XDEBUG_PRINT_7(XDEBUG_LEVEL_TRACE1, text, p1, p2, p3, p4, p5, p6, p7))
#define XDEBUG_TRACE1_8(text, p1, p2, p3, p4, p5, p6, p7, p8)		(XDEBUG_PRINT_8(XDEBUG_LEVEL_TRACE1, text, p1, p2, p3, p4, p5, p6, p7, p8))
#define XDEBUG_TRACE1_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)		(XDEBUG_PRINT_9(XDEBUG_LEVEL_TRACE1, text, p1, p2, p3, p4, p5, p6, p7, p8, p9))
#define XDEBUG_TRACE1_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10) \
	(XDEBUG_PRINT_10(XDEBUG_LEVEL_TRACE1, text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10))

#else		/* no debug code generated */

#define XDEBUG_TRACE1_0(text)		(XDEBUG_OK)
#define XDEBUG_TRACE1_1(text, p1)		(XDEBUG_OK)
#define XDEBUG_TRACE1_2(text, p1, p2)		(XDEBUG_OK)
#define XDEBUG_TRACE1_3(text, p1, p2, p3)		(XDEBUG_OK)
#define XDEBUG_TRACE1_4(text, p1, p2, p3, p4)		(XDEBUG_OK)
#define XDEBUG_TRACE1_5(text, p1, p2, p3, p4, p5)		(XDEBUG_OK)
#define XDEBUG_TRACE1_6(text, p1, p2, p3, p4, p5, p6)		(XDEBUG_OK)
#define XDEBUG_TRACE1_7(text, p1, p2, p3, p4, p5, p6, p7)		(XDEBUG_OK)
#define XDEBUG_TRACE1_8(text, p1, p2, p3, p4, p5, p6, p7, p8)		(XDEBUG_OK)
#define XDEBUG_TRACE1_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)		(XDEBUG_OK)
#define XDEBUG_TRACE1_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)		(XDEBUG_OK)

#endif /* XDEBUG_CONFIG_COMPILE_LEVEL */


#if (XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_TRACE2)		/* debug code for this level needs to be generated */

#define XDEBUG_TRACE2_0(text)		(XDEBUG_PRINT_0(XDEBUG_LEVEL_TRACE2, text))
#define XDEBUG_TRACE2_1(text, p1)		(XDEBUG_PRINT_1(XDEBUG_LEVEL_TRACE2, text, p1))
#define XDEBUG_TRACE2_2(text, p1, p2)		(XDEBUG_PRINT_2(XDEBUG_LEVEL_TRACE2, text, p1, p2))
#define XDEBUG_TRACE2_3(text, p1, p2, p3)		(XDEBUG_PRINT_3(XDEBUG_LEVEL_TRACE2, text, p1, p2, p3))
#define XDEBUG_TRACE2_4(text, p1, p2, p3, p4)		(XDEBUG_PRINT_4(XDEBUG_LEVEL_TRACE2, text, p1, p2, p3, p4))
#define XDEBUG_TRACE2_5(text, p1, p2, p3, p4, p5)		(XDEBUG_PRINT_5(XDEBUG_LEVEL_TRACE2, text, p1, p2, p3, p4, p5))
#define XDEBUG_TRACE2_6(text, p1, p2, p3, p4, p5, p6)		(XDEBUG_PRINT_6(XDEBUG_LEVEL_TRACE2, text, p1, p2, p3, p4, p5, p6))
#define XDEBUG_TRACE2_7(text, p1, p2, p3, p4, p5, p6, p7)		(XDEBUG_PRINT_7(XDEBUG_LEVEL_TRACE2, text, p1, p2, p3, p4, p5, p6, p7))
#define XDEBUG_TRACE2_8(text, p1, p2, p3, p4, p5, p6, p7, p8)		(XDEBUG_PRINT_8(XDEBUG_LEVEL_TRACE2, text, p1, p2, p3, p4, p5, p6, p7, p8))
#define XDEBUG_TRACE2_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)		(XDEBUG_PRINT_9(XDEBUG_LEVEL_TRACE2, text, p1, p2, p3, p4, p5, p6, p7, p8, p9))
#define XDEBUG_TRACE2_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10) \
	(XDEBUG_PRINT_10(XDEBUG_LEVEL_TRACE2, text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10))

#else		/* no debug code generated */

#define XDEBUG_TRACE2_0(text)		(XDEBUG_OK)
#define XDEBUG_TRACE2_1(text, p1)		(XDEBUG_OK)
#define XDEBUG_TRACE2_2(text, p1, p2)		(XDEBUG_OK)
#define XDEBUG_TRACE2_3(text, p1, p2, p3)		(XDEBUG_OK)
#define XDEBUG_TRACE2_4(text, p1, p2, p3, p4)		(XDEBUG_OK)
#define XDEBUG_TRACE2_5(text, p1, p2, p3, p4, p5)		(XDEBUG_OK)
#define XDEBUG_TRACE2_6(text, p1, p2, p3, p4, p5, p6)		(XDEBUG_OK)
#define XDEBUG_TRACE2_7(text, p1, p2, p3, p4, p5, p6, p7)		(XDEBUG_OK)
#define XDEBUG_TRACE2_8(text, p1, p2, p3, p4, p5, p6, p7, p8)		(XDEBUG_OK)
#define XDEBUG_TRACE2_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)		(XDEBUG_OK)
#define XDEBUG_TRACE2_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)		(XDEBUG_OK)

#endif /* XDEBUG_CONFIG_COMPILE_LEVEL */


#if (XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_TRACE3)		/* debug code for this level needs to be generated */

#define XDEBUG_TRACE3_0(text)		(XDEBUG_PRINT_0(XDEBUG_LEVEL_TRACE3, text))
#define XDEBUG_TRACE3_1(text, p1)		(XDEBUG_PRINT_1(XDEBUG_LEVEL_TRACE3, text, p1))
#define XDEBUG_TRACE3_2(text, p1, p2)		(XDEBUG_PRINT_2(XDEBUG_LEVEL_TRACE3, text, p1, p2))
#define XDEBUG_TRACE3_3(text, p1, p2, p3)		(XDEBUG_PRINT_3(XDEBUG_LEVEL_TRACE3, text, p1, p2, p3))
#define XDEBUG_TRACE3_4(text, p1, p2, p3, p4)		(XDEBUG_PRINT_4(XDEBUG_LEVEL_TRACE3, text, p1, p2, p3, p4))
#define XDEBUG_TRACE3_5(text, p1, p2, p3, p4, p5)		(XDEBUG_PRINT_5(XDEBUG_LEVEL_TRACE3, text, p1, p2, p3, p4, p5))
#define XDEBUG_TRACE3_6(text, p1, p2, p3, p4, p5, p6)		(XDEBUG_PRINT_6(XDEBUG_LEVEL_TRACE3, text, p1, p2, p3, p4, p5, p6))
#define XDEBUG_TRACE3_7(text, p1, p2, p3, p4, p5, p6, p7)		(XDEBUG_PRINT_7(XDEBUG_LEVEL_TRACE3, text, p1, p2, p3, p4, p5, p6, p7))
#define XDEBUG_TRACE3_8(text, p1, p2, p3, p4, p5, p6, p7, p8)		(XDEBUG_PRINT_8(XDEBUG_LEVEL_TRACE3, text, p1, p2, p3, p4, p5, p6, p7, p8))
#define XDEBUG_TRACE3_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)		(XDEBUG_PRINT_9(XDEBUG_LEVEL_TRACE3, text, p1, p2, p3, p4, p5, p6, p7, p8, p9))
#define XDEBUG_TRACE3_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10) \
	(XDEBUG_PRINT_10(XDEBUG_LEVEL_TRACE3, text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10))

#else		/* no debug code generated */

#define XDEBUG_TRACE3_0(text)		(XDEBUG_OK)
#define XDEBUG_TRACE3_1(text, p1)		(XDEBUG_OK)
#define XDEBUG_TRACE3_2(text, p1, p2)		(XDEBUG_OK)
#define XDEBUG_TRACE3_3(text, p1, p2, p3)		(XDEBUG_OK)
#define XDEBUG_TRACE3_4(text, p1, p2, p3, p4)		(XDEBUG_OK)
#define XDEBUG_TRACE3_5(text, p1, p2, p3, p4, p5)		(XDEBUG_OK)
#define XDEBUG_TRACE3_6(text, p1, p2, p3, p4, p5, p6)		(XDEBUG_OK)
#define XDEBUG_TRACE3_7(text, p1, p2, p3, p4, p5, p6, p7)		(XDEBUG_OK)
#define XDEBUG_TRACE3_8(text, p1, p2, p3, p4, p5, p6, p7, p8)		(XDEBUG_OK)
#define XDEBUG_TRACE3_9(text, p1, p2, p3, p4, p5, p6, p7, p8, p9)		(XDEBUG_OK)
#define XDEBUG_TRACE3_10(text, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)		(XDEBUG_OK)

#endif /* XDEBUG_CONFIG_COMPILE_LEVEL */


/*****************************************************************************/
/* expression check macros - if the expression is FALSE it prints an error message with the expression text */

/* NOTE: the checked expression is executed in debug and non-debug compilation (different from ASSERT)
  Example usage in code:
    if (! XDEBUG_CHECK( DoBar() == X_OK ))
        return BAR_ERROR;
  or :
    if (! XDEBUG_CHECK( (stat = DoFoo()) == X_OK ))
        return stat;

    or, in another coding style:

    XDEBUG_CHECK( (stat = DoFoo()) == OK );
	if (stat == OK)
        XDEBUG_CHECK( (stat = DoBar()) == OK) ;
    if . . .
*/

#if (XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_ERR1)		/* debug code for this level needs to be generated */

/* NOTE: this implementation assumes the order of logical OR arguments evaluation - but this is ANSI C standard */
#define XDEBUG_CHECK1(expression)	( (expression) || \
	(XDEBUG_PRINT_0(XDEBUG_LEVEL_ERR1, "XDEBUG_CHECK1 failed: " #expression), 0) )

#else		/* no debug code generated */
#define XDEBUG_CHECK1(expression)	(expression)	/* execute the expression also in non-debug compilation */
#endif /* XDEBUG_CONFIG_COMPILE_LEVEL */


#if (XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_ERR2)		/* debug code for this level needs to be generated */

/* NOTE: this implementation assumes the order of logical OR arguments evaluation - but this is ANSI C standard */
#define XDEBUG_CHECK2(expression)	( (expression) || \
	(XDEBUG_PRINT_0(XDEBUG_LEVEL_ERR2, "XDEBUG_CHECK2 failed: " #expression), 0) )

#else		/* no debug code generated */
#define XDEBUG_CHECK2(expression)	(expression)	/* execute the expression also in non-debug compilation */
#endif /* XDEBUG_CONFIG_COMPILE_LEVEL */


/*****************************************************************************/
/* expression ASSERT macros - if the expression is FALSE it prints an error message with the expression text and abort execution */

/* NOTE: as in ANSI C, the checked expression is NOT executed in non-debug compilation */

#if (XDEBUG_CONFIG_COMPILE_LEVEL >= XDEBUG_LEVEL_ERR1)		/* debug code for this level needs to be generated */

#ifdef XTVFS_UNIT
#define XDEBUG_ASSERT(expression)    CU_ASSERT_FATAL(expression)
#else 
#define XDEBUG_ASSERT(expression)	 if(!(expression))  \
	XDEBUG_Abort("XDEBUG_ASSERT failed: " #expression, __FILE__, __LINE__) 
#endif

/* XDEBUG_ASSERT zero to abort but with a message text - e.g. XDEBUG_ASSERT_ZERO("Bad parameter")) */
#define XDEBUG_ASSERT_ZERO(message)		( XDEBUG_Abort("XDEBUG_ASSERT failed: " #message, __FILE__, __LINE__) )

#else		/* no debug code generated */
#define XDEBUG_ASSERT(expression)	((void) 0)	/* do NOT execute the expression in non-debug compilation */
#define XDEBUG_ASSERT_ZERO(message)		((void) 0)
#endif /* XDEBUG_CONFIG_COMPILE_LEVEL */




/*****************************************************************************/
/* XDEBUG message format options */

#define F_XDEBUG_MSG_FORMAT_NONE		0x00	/* no prefix added */

#define F_XDEBUG_MSG_FORMAT_XTV_STRING		0x01	/* add an XTV specific prefix string */
#define F_XDEBUG_MSG_FORMAT_TIME		0x02	/* add time stamp */
#define F_XDEBUG_MSG_FORMAT_GROUP_ID		0x04	/* add group id number */
#define F_XDEBUG_MSG_FORMAT_GROUP_NAME		0x08	/* add group name string */
#define F_XDEBUG_MSG_FORMAT_FILE_ID		0x10	/* add file id number */
#define F_XDEBUG_MSG_FORMAT_FILE_NAME		0x20	/* add file name string */
#define F_XDEBUG_MSG_FORMAT_FUNC_ID		0x40	/* add function id */
#define F_XDEBUG_MSG_FORMAT_FUNC_NAME		0x80	/* add function name string */
#define F_XDEBUG_MSG_FORMAT_LEVEL_NUM		0x0100	/* add level number */
#define F_XDEBUG_MSG_FORMAT_LEVEL_NAME		0x0200	/* add level name string */

#define F_XDEBUG_MSG_FORMAT_LAST	F_XDEBUG_MSG_FORMAT_LEVEL_NAME	/* last value */
#define F_XDEBUG_MSG_FORMAT_ALL		(-1)	/* mask of all values */


typedef unsigned int XDEBUG_MSG_FORMAT; /* a bit mask of the above values */


/*****************************************************************************/
/* XDEBUG output stream options for output redirection */

#define F_XDEBUG_OUTPUT_STREAM_NONE		0	/* no output streams */

#define F_XDEBUG_OUTPUT_STREAM_SERIAL1		0x01	/* serial port 1 */
#define F_XDEBUG_OUTPUT_STREAM_SERIAL2		0x02	/* serial port 2 (if supported) */
#define F_XDEBUG_OUTPUT_STREAM_MEM		0x04	/* memory buffer */
#define F_XDEBUG_OUTPUT_STREAM_DISK1		0x08	/* disk 1 */
#define F_XDEBUG_OUTPUT_STREAM_DISK2		0x10	/* disk 2 (if supported) */

#define F_XDEBUG_OUTPUT_STREAM_LAST		F_XDEBUG_OUTPUT_STREAM_DISK2	/* last value */
#define F_XDEBUG_OUTPUT_STREAM_ALL		(-1)	/* mask of all values */


typedef unsigned int XDEBUG_OUTPUT_STREAMS; /* a bit mask of the above values */


#define XDEBUG_MAX_MSG_LEN		256	/* max output message len  - same for all streams */


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
XDEBUG_STATUS XDEBUG_Init(void);
/*!<
  \Description: init module
  \Parameters:
      \- void :
  \Returns: XDEBUG_OK if ok, other if failed
\*===========================================================================*/

/*===========================================================================*/
XDEBUG_STATUS XDEBUG_Shut(void);
/*!<
  \Description: shut module
  \Parameters:
      \- void :
  \Returns: XDEBUG_OK if ok, other if failed
\*===========================================================================*/

/*===========================================================================*/
XDEBUG_STATUS XDEBUG_SetOutputStreams(XDEBUG_OUTPUT_STREAMS outStreams);
/*!<
  \Description: set the debug messages output streams
  \Parameters:
      \- outStreams : output streams
  \Returns: XDEBUG_OK if ok, other if failed
\*===========================================================================*/

/*===========================================================================*/
XDEBUG_STATUS XDEBUG_GetOutputStreams(XDEBUG_OUTPUT_STREAMS * pOutStreams);
/*!<
  \Description: get the debug messages output streams
  \Parameters:
      \- pOutStreams :
  \Returns: XDEBUG_OK if ok, other if failed
\*===========================================================================*/

/*===========================================================================*/
XDEBUG_STATUS XDEBUG_SetMsgFormat(XDEBUG_OUTPUT_STREAMS outStreams, XDEBUG_MSG_FORMAT msgFormat);
/*!<
  \Description: set the debug messages format on the output streams
  \Parameters:
      \- outStreams : output streams
      \- msgFormat : message format on the specified output streams
  \Returns: XDEBUG_OK if ok, other if failed
\*===========================================================================*/

/*===========================================================================*/
XDEBUG_STATUS XDEBUG_GetMsgFormat(XDEBUG_OUTPUT_STREAMS outStream, XDEBUG_MSG_FORMAT *pMsgFormat);
/*!<
  \Description: get the debug messages format on the output stream
  \Parameters:
      \- outStreams : output stream - one of the XDEBUG_OUTPUT_STREAMS values
      \- pMsgFormat : message format on the specified output stream
  \Returns: XDEBUG_OK if ok, other if failed
\*===========================================================================*/

/*===========================================================================*/
XDEBUG_STATUS XDEBUG_SetTraceLevel(int groupId, int fileId, XDEBUG_LEVEL traceLevel);
/*!<
  \Description: set the trace level of a file in a group - only messages at level <= traceLevel will be output
  NOTE: The MAXIMAL output level of the message file id, group id, and global is used for the message filtering, i.e.
  for the message to be output, the message level should be less then its file level OR its group level OR the global level.
  \Parameters:
      \- groupId : a group id, or XDEBUG_ALL_GROUPS_ID for all groups
      \- fileId : a file id, or XDEBUG_ALL_GROUP_FILES_ID for all the group files
      \- traceLevel :
  \Returns: XDEBUG_OK if ok, other if failed
\*===========================================================================*/

/*===========================================================================*/
XDEBUG_STATUS XDEBUG_GetTraceLevel(int groupId, int fileId, XDEBUG_LEVEL * pTraceLevel);
/*!<
  \Description: get the global trace level of a file in a group
  \Parameters:
      \- groupId :
      \- fileId :
      \- pTraceLevel :
  \Returns: XDEBUG_OK if ok, other if failed
\*===========================================================================*/

/*===========================================================================*/
XDEBUG_STATUS XDEBUG_PrintMsg(XDEBUG_MSG_INFO * msgInfo, XDEBUG_LEVEL level, char * format, ...);
/*!<
  \Description: print a formatted message with the XDEBUG message info at trace level 'level' to the output streams
  \Parameters:
      \- msgInfo : pointer to message info, or NULL if this message has no extra info
      \- level : message trace level - to be compared with the trace level of the message file, group, etc.
      \- format : same as C printf() format and its arguments
  \Returns: XDEBUG_OK if ok, other if failed
\*===========================================================================*/

/*===========================================================================*/
XDEBUG_STATUS XDEBUG_PrintText(char * text);
/*!<
  \Description: print raw, non formatted text (without any additions) to the output streams
  \Parameters:
      \- text : text (C null-terminated string)
  \Returns: XDEBUG_OK if ok, other if failed
\*===========================================================================*/

/*===========================================================================*/
XDEBUG_STATUS XDEBUG_Abort(char * text, char *fileName, int lineNum);
/*!<
  \Description: print message text and abort execution
  \Parameters: 
      \- text : message text
      \- fileName : __FILE__ macro at calling line
      \- lineNum : __LINE__ macro at calling line
  \Returns: 
\*===========================================================================*/
void XDBG_Printf( const char *format, ...);
#ifdef __cplusplus
}
#endif

#endif /*_XDEBUG_H_*/
