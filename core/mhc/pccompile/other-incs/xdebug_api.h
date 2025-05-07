/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: XDEBUG - debug mesasages library API

  ===========================================================================

\*****************************************************************************/

#ifndef _XDEBUG_API_H_
#define _XDEBUG_API_H_

#define _XDEBUG_H_ /* xdebug.h should never be called after xdebug_api.h */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdarg.h>

/* project include files */
#include "xtvtypes.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef XDEBUG_LAB_COMPILE_LEVEL
#ifndef XDEBUG_FLD_COMPILE_LEVEL
#define XDEBUG_FLD_COMPILE_LEVEL
#endif
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* The NEW levels and flags for "MSG_LEVEL_FLAGS" below */
#define XDEBUG_LEVEL_NONE				0u

#ifndef XDEBUG_CONFIG_COMPILE_LEVEL
#if defined(XDEBUG_LAB_COMPILE_LEVEL)
#define XDEBUG_CONFIG_COMPILE_LEVEL XDEBUG_LEVEL_TRACE2 /* OLD way */

#elif defined(XDEBUG_FLD_COMPILE_LEVEL)
#define XDEBUG_CONFIG_COMPILE_LEVEL XDEBUG_LEVEL_TRACE1 /* OLD way */

#else
#define XDEBUG_CONFIG_COMPILE_LEVEL XDEBUG_LEVEL_NONE
#endif

#endif /* !XDEBUG_CONFIG_COMPILE_LEVEL */



#define	XDEBUG_MAX_LEVELS		16uL
#define XDEBUG_MAX_MASK_LEVELS	0x0000FFFFuL

#include "xdebug_external.h"
/* Levels have been moved to xdebug_external.h */

typedef struct _LARGE_BITMASK {
	unsigned char mask[8];
} LARGE_BITMASK;
#define XDEBUG_ZERO_MASK(m)     memset((void *)(&m),0,sizeof(m))
/* Our "bitmask" is defined so that the zeroeth bit is in the _last_ element, in the position of 0 */
/* That way, it reads right to left when viewed in memory (regardless of endian issues) */
#define XDEBUG_SET_MASK(b,m)    (((m).mask[((XUCHAR)sizeof(m)-1u)-((b)/8u)]) |= (XUCHAR)            (1u << ((b)%8u)))
#define XDEBUG_CLR_MASK(b,m)    (((m).mask[((XUCHAR)sizeof(m)-1u)-((b)/8u)]) &= (XUCHAR) ~ ((XUCHAR)(1u << ((b)%8u))))
#define XDEBUG_CK_MASK(b,m)     (((m).mask[((XUCHAR)sizeof(m)-1u)-((b)/8u)]) &  (XUCHAR)            (1u << ((b)%8u)))

/* Flags have been moved to xdebug_external.h */

/*These use values from external, but external customers don't need them, so theyre here */
#define XDEBUG_LEVEL_ERROR_GROUP	(XDEBUG_BIT_ID(XDEBUG_LEVEL_FATAL) | XDEBUG_BIT_ID(XDEBUG_LEVEL_ERROR) | \
				XDEBUG_BIT_ID(XDEBUG_LEVEL_WARNING) | XDEBUG_BIT_ID(XDEBUG_LEVEL_CAUTION))

#define XDEBUG_LEVEL_LOW_GROUP		(XDEBUG_BIT_ID(XDEBUG_LEVEL_MILESTONE) | XDEBUG_BIT_ID(XDEBUG_LEVEL_LOW_REPORT))

#define XDEBUG_LEVEL_API_GROUP		(XDEBUG_BIT_ID(XDEBUG_LEVEL_API) | XDEBUG_BIT_ID(XDEBUG_LEVEL_MSG) | \
									 XDEBUG_BIT_ID(XDEBUG_LEVEL_EVN))

#define XDEBUG_MIN_PREFIX_LEN	27u  /* Assume no file name */

/* Group names have been moved to xdebug_external.h */

/*****************************************************************************\
  \Macros API prototypes
\*****************************************************************************/


		/* The FLD level will be used for XDEBUG LOGs the expected to be
		 * turened on in the field.
		 */
#ifdef XDEBUG_FLD_COMPILE_LEVEL

/* If you want to do stack checking, pls define here XDEBUG_CONFIG_STACK_CHECK */
#define XDEBUG_CONFIG_STACK_CHECK

#if defined(XDEBUG_CONFIG_STACK_CHECK) && ( defined(XTVSER_CONFIG_PLATFORM_HERMES) || defined(XTVSER_CONFIG_PLATFORM_PVR1) || \
	defined(XTVSER_CONFIG_PLATFORM_PVR2) || defined(XTVSER_CONFIG_PLATFORM_FOXTEL_PVR2) || defined(XTVSER_CONFIG_PLATFORM_SKYIT_PVR2))

#ifdef _FILE_NAME_
	#define XDEBUG_STACK_CHECK XDEBUG_StackChecking(_GROUP_ID_, _FILE_NAME_, __LINE__)
#else
	#define XDEBUG_STACK_CHECK XDEBUG_StackChecking(_XDEBUG_group_id, _XDEBUG_FileInfo.fileName, __LINE__)
#endif
#else
	#define XDEBUG_STACK_CHECK
	#undef XDEBUG_CONFIG_STACK_CHECK
#endif
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
void
XTVServicesMWReboot(void);
/*!<
  \Description: Warm boot expected to happen
  \Parameters:
      \- void :
  \Returns: void
\*===========================================================================*/

/*===========================================================================*/
void XDEBUG_Init(void);
/*!<
  \Description: init module
  \Parameters:
      \- void :
  \Returns: void
\*===========================================================================*/

/*===========================================================================*/
XSTATUS
XDEBUG_Text_Msg(XUCHAR group_id, char *file_name, int line_no, XULONG level_flags, XUSHORT len, char *text);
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
\*===========================================================================*/

/*===========================================================================*/
XSTATUS
XDEBUG_Binary_Msg(XUCHAR group_id, char *file_name, int line_no, XULONG level_flags, XUSHORT len, const void *data);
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
\*===========================================================================*/



/*===========================================================================*/
void
XDEBUG_Repeat_Event(XUCHAR group_id, char *file_name, int line_no, XULONG level_flags, char *event);
/*!<
  \Description: print repeat events as one message (if possible e.g. in a row)
  \Parameters:
      \- group_id - one of the XDEBUG_G_xxx above (from 0 - 31)
      \- file_name : the file name that was used
      \- line_no   :  the line in the file that the msg got called
      \- level_flags : The message flag (see "MSG_LEVEL_FLAGS" above)
      \- event : text (C null-terminated string)
  \Returns: void
\*===========================================================================*/


#define XDEBUG_G_CK_FILTER(l_f, g_id)	\
	( ( (XDEBUG_CK_MASK((g_id),XDEBUG_API_level_mask_large[((l_f) & 0xFu)])) && \
	    (XDEBUG_CK_MASK((g_id),XDEBUG_API_group_mask_large)) ) || \
    ( (XDEBUG_API_enable_errors & XDEBUG_BIT_ID(((l_f) & 0xFu))) &&	\
		  !(XDEBUG_CK_MASK((g_id),XDEBUG_API_group_mask_large)) ) \
)

#define XDEBUG_CK_FILTER(l_f) XDEBUG_G_CK_FILTER(l_f, _GROUP_ID_)

#define XDEBUG_EVENT(l_f, text) XDEBUG_Repeat_Event(_GROUP_ID_, _FILE_NAME_,  __LINE__, l_f, text)

#define XDEBUG_FLD_TEXT(l_f, len, text)	XDEBUG_Text_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__, l_f, len, text)

#define XDEBUG_FLD_LOG_0(l_f, text)	XDEBUG_FLD_TEXT(l_f, 0u, text)

#define XDEBUG_FLD_LOG_1( l_f, fmt, p1)	XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__, l_f, fmt, p1)

#define XDEBUG_FLD_LOG_2( l_f, fmt, p1, p2)	XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__, l_f, fmt, p1, p2)

#define XDEBUG_FLD_LOG_3( l_f, fmt, p1, p2, p3)	XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__, l_f, fmt, p1, p2, p3)

#define XDEBUG_FLD_LOG_4( l_f, fmt, p1, p2, p3, p4)	XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__, l_f, fmt, p1, p2, p3, p4)

#define XDEBUG_FLD_LOG_5( l_f, fmt, p1, p2, p3, p4, p5)	XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__, l_f, fmt, p1, p2, p3, p4, p5)

#define XDEBUG_FLD_LOG_6( l_f, fmt, p1, p2, p3, p4, p5, p6)	XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__, l_f, fmt, p1, p2, p3, p4, p5, p6)

#define XDEBUG_FLD_LOG_7( l_f, fmt, p1, p2, p3, p4, p5, p6, p7)	XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__, l_f, fmt, p1, p2, p3, p4, p5, p6, p7)

#define XDEBUG_FLD_LOG_8( l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8)	XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__, l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8)

#define XDEBUG_FLD_LOG_9( l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9) XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__, l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9)

#define XDEBUG_FLD_LOG_10( l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)	XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__,  l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)

#define XDEBUG_IF_CHECK(expression)	((expression) || (XDEBUG_CK_FILTER(XDEBUG_LEVEL_ERROR) && (XDEBUG_Text_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__, XDEBUG_LEVEL_ERROR, 0u, "**** XDEBUG_CHECK failed on: " #expression), 0u)))

/*****************************************************************************/
/* expression ASSERT macros - if the expression is FALSE it prints an error message with the expression text and abort execution */

/* NOTE: as in ANSI C, the checked expression is NOT executed in non-debug compilation */

/* define using C conditional expression (?:) and not with OR (||)  - some compilers produce warnings on || if the vaule is not used */

#define XDEBUG_ASSERT(expression)	((expression) ? \
	(void) 1u : (void) XDEBUG_Abort_With_Arg(1u, "**** XDEBUG_ASSERT failed on:", __FILE__,  __LINE__, #expression))

/* XDEBUG_ASSERT zero to abort but with a message text - e.g. XDEBUG_ASSERT_ZERO("Bad parameter")) */
#define XDEBUG_ASSERT_ZERO(message)		((void) XDEBUG_Abort_With_Arg(1u, "XDEBUG_ASSERT_ZERO:", __FILE__,  __LINE__, (char *) message))

#else
#define XDEBUG_SERIAL_OUT(f)
#define XDEBUG_SERIAL_OUT1(f, p)
#define XDEBUG_SERIAL_OUT2(f, p1, p2)

#define XDEBUG_EVENT(l_f, text)
#define XDEBUG_FLD_TEXT(l_f, len, text)

#define XDEBUG_FLD_LOG_0(l_f, fmt)
#define XDEBUG_FLD_LOG_1(l_f, fmt, p1)
#define XDEBUG_FLD_LOG_2(l_f, fmt, p1, p2)
#define XDEBUG_FLD_LOG_3(l_f, fmt, p1, p2, p3)
#define XDEBUG_FLD_LOG_4(l_f, fmt, p1, p2, p3, p4)
#define XDEBUG_FLD_LOG_5(l_f, fmt, p1, p2, p3, p4, p5)
#define XDEBUG_FLD_LOG_6(l_f, fmt, p1, p2, p3, p4, p5, p6)
#define XDEBUG_FLD_LOG_7(l_f, fmt, p1, p2, p3, p4, p5, p6, p7)
#define XDEBUG_FLD_LOG_8(l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8)
#define XDEBUG_FLD_LOG_9(l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9)
#define XDEBUG_FLD_LOG_10(l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)

#define XDEBUG_IF_CHECK(expression)  (expression)

#define XDEBUG_ASSERT(expression)	((void) 0)	/* do NOT execute the expression in non-debug compilation */
#define XDEBUG_ASSERT_ZERO(message)		((void) 0)
#endif

	/* LAB will be used for more lab debugging levels that will not be in the
	 * field; if LAB is ON FLD will be ON as well */
#ifdef XDEBUG_LAB_COMPILE_LEVEL

#define XDEBUG_LAB_BINARY(l_f, len, p_data) XDEBUG_Binary_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__, l_f, len, p_data)

#define XDEBUG_LAB_TEXT(l_f, len, text)	XDEBUG_Text_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__, l_f, len, text)

#define XDEBUG_LAB_LOG_0(l_f, text)	XDEBUG_LAB_TEXT(l_f, 0u, text)

#define XDEBUG_LAB_LOG_1(l_f, fmt, p1)	XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__, l_f, fmt, p1)

#define XDEBUG_LAB_LOG_2(l_f, fmt, p1, p2) XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__, l_f, fmt, p1, p2)

#define XDEBUG_LAB_LOG_3(l_f, fmt, p1, p2, p3)	XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_,   __LINE__, l_f, fmt, p1, p2, p3)

#define XDEBUG_LAB_LOG_4(l_f, fmt, p1, p2, p3, p4)	XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__, l_f, fmt, p1, p2, p3, p4)

#define XDEBUG_LAB_LOG_5(l_f, fmt, p1, p2, p3, p4, p5)	XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__, l_f, fmt, p1, p2, p3, p4, p5)

#define XDEBUG_LAB_LOG_6(l_f, fmt, p1, p2, p3, p4, p5, p6)	XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__, l_f, fmt, p1, p2, p3, p4, p5, p6)

#define XDEBUG_LAB_LOG_7(l_f, fmt, p1, p2, p3, p4, p5, p6, p7)	XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__, l_f, fmt, p1, p2, p3, p4, p5, p6, p7)

#define XDEBUG_LAB_LOG_8(l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8)	XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__, l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8)

#define XDEBUG_LAB_LOG_9(l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9)	XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__, l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9)

#define XDEBUG_LAB_LOG_10(l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)	XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__,  l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)

#else

#define XDEBUG_LAB_TEXT(l_f, len, text)

#define XDEBUG_LAB_LOG_0(l_f, fmt)
#define XDEBUG_LAB_LOG_1(l_f, fmt, p1)
#define XDEBUG_LAB_LOG_2(l_f, fmt, p1, p2)
#define XDEBUG_LAB_LOG_3(l_f, fmt, p1, p2, p3)
#define XDEBUG_LAB_LOG_4(l_f, fmt, p1, p2, p3, p4)
#define XDEBUG_LAB_LOG_5(l_f, fmt, p1, p2, p3, p4, p5)
#define XDEBUG_LAB_LOG_6(l_f, fmt, p1, p2, p3, p4, p5, p6)
#define XDEBUG_LAB_LOG_7(l_f, fmt, p1, p2, p3, p4, p5, p6, p7)
#define XDEBUG_LAB_LOG_8(l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8)
#define XDEBUG_LAB_LOG_9(l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9)
#define XDEBUG_LAB_LOG_10(l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)

#endif

/*****************************************************************************\
  \Globals prototypes
\*****************************************************************************/

extern LARGE_BITMASK XDEBUG_API_level_mask_large[];
extern LARGE_BITMASK XDEBUG_API_group_mask_large;
extern XUCHAR  XDEBUG_API_enable_errors;
extern XBOOL  XDEBUG_uart_ready;

#ifdef XDEBUG_FLD_COMPILE_LEVEL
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

#if defined(_FILE_NAME_) && defined(_GROUP_ID_) /* The new definition can be used */
#undef XDEBUG_CHECK1
#undef XDEBUG_CHECK2
#undef _XDEBUG_CHECK_GO
#undef _XDEBUG_CHECK_RAISE
#undef XERR_RECOVER
#endif


/* FIXME MHM: In MOR, this may be undefined, but we can't use it unless _file_name_ and _group_id_ are defined. Related to the xdebug/xdebug_api includes */
#if !defined(XDEBUG_CHECK1) /* Was not defined by xdebug.h */ 

#define XDEBUG_CHECK1(expression)	((expression) || (XDEBUG_CK_FILTER(XDEBUG_LEVEL_ERROR) && \
		(XDEBUG_Text_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__, XDEBUG_LEVEL_ERROR, 0, "**** XDEBUG_CHECK1 failed on: " #expression), 0)))

#define XDEBUG_CHECK2(expression)	((expression) || (XDEBUG_CK_FILTER(XDEBUG_LEVEL_ERROR) && \
		(XDEBUG_Text_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__, XDEBUG_LEVEL_ERROR, 0, "**** XDEBUG_CHECK2 failed on: " #expression ), 0)))

#define _XDEBUG_CHECK_GO(expression)	( (expression) ||  (XDEBUG_CK_FILTER(XDEBUG_LEVEL_ERROR) && \
		(XDEBUG_Text_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__, XDEBUG_LEVEL_ERROR, 0, "**** XERR_GO on: " #expression ), 0)))

/* macro to "raise" an error - set a status to an error value, print a standard message, and goto exit point */
#define _XDEBUG_CHECK_RAISE(stat, err)	( (stat = (err)), \
	XDEBUG_Text_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__, XDEBUG_LEVEL_ERROR, 0, "**** XERR_RAISE : " #err), 0)

/* macro to "recover" from an error - set a status to XSTATUS_OK */
#define XERR_RECOVER(stat)	( (stat = (XSTATUS_OK)), \
	XDEBUG_Text_Msg(_GROUP_ID_, _FILE_NAME_,  __LINE__, XDEBUG_LEVEL_ERROR, 0, "**** XERR_RECOVER") )

#endif
#define XERR_GO(expression) if ( ! _XDEBUG_CHECK_GO(expression) ) goto __XDEBUG_EXIT_LABEL

#define XERR_RAISE(stat, err)       if ( ! _XDEBUG_CHECK_RAISE(stat, err) ) goto __XDEBUG_EXIT_LABEL

#define XDEBUG_CHECK_ABORT(expression)	((expression) || (XDEBUG_Abort_With_Arg(1, "**** XDEBUG_CHECK_ABORT failed on:", __FILE__,  __LINE__, #expression), 0))
/* macro to goto exit point on error */
/* uses a check macro with a specific message */

/* macro to abort on error */

#define _XDEBUG_CHECK_AB(expression)    ((expression) || \
	   XDEBUG_Abort_With_Arg(1, "**** XERR_AB on:", __FILE__,  __LINE__,#expression))

#define XERR_AB(expression) if ( ! _XDEBUG_CHECK_AB(expression) ) goto __XDEBUG_EXIT_LABEL

#else
#define XDEBUG_CHECK1(expression)	(expression)	/* execute the expression also in non-debug compilation */
#define XDEBUG_CHECK2(expression)	(expression)	/* execute the expression also in non-debug compilation */
#define XDEBUG_CHECK_ABORT(expression)	(expression)	/* execute the expression also in non-debug compilation */

#define XERR_GO(expression) if ( ! (expression) ) goto __XDEBUG_EXIT_LABEL
#define XERR_AB(expression) XERR_GO(expression)
/* use an if to do assignment and goto in one statement */
#define XERR_RAISE(stat, err)   if ( (stat = (err)), 1 ) goto __XDEBUG_EXIT_LABEL
#define XERR_RECOVER(stat)  (stat = (XSTATUS_OK))

#endif


/*****************************************************************************/
/* exception checking macros - if the expression is FALSE it prints an error message and does GOTO to an error handling label */

/* NOTE: people asked to keep these macros names short because they are used a LOT - so they have
  the XERR_ prefix, not the XDEBUG_ prefix*/

/* the exit label for XDEBUG GO - should be defined even in nondebug versions */
#define XDEBUG_EXIT_POINT	__XDEBUG_EXIT_LABEL:


/* macros for comparison with XSTATUS_OK */
#define XERR_OK_GO(stat)	XERR_GO((stat) == XSTATUS_OK)

#define XERR_OK_AB(stat)	XERR_AB((stat) == XSTATUS_OK)

/*****************************************************************************/
/* XDEBUG support for setting a hook callback function that will be called when XDEBUG_Abort is reached */

/* NOTE - the callback function can return XSTATUS_OK or other value value to say if the Abort should be ignored.
If the callback returns XSTATUS_OK then the exception will be triggered as in a normal assert.
If the callback returns another value then no exception will be done and the process will continue running - at your own risk ...
*/

/* NOTE - you should NOT do XDEBUG_ASSERT inside the hook callback function or it will cause a recursion */

/* NOTE - the parameters are similar to XDEBUG_Abort (for whatever you want to do in the callback) but
without the internal msg info struct - to keep it internal */
typedef XSTATUS (* XDEBUG_ABORT_HOOK_CALLBACK)(const char * text, char *fileName, int lineNum);

/* constant to define no callback function - for canceling the setting */
#define XDEBUG_ABORT_HOOK_CALLBACK_NONE		((XDEBUG_ABORT_HOOK_CALLBACK) 0)

/*****************************************************************************/
/* XDEBUG support for registering callback functions to be called in native-code from O-code */

/* native code hook callback function that a module can register for an event (with data to pass to the callback) */
typedef XSTATUS (* XDEBUG_NATIVE_HOOK_CALLBACK)(int event, int dataLen, char *data);

/* constant to define no callback function - for canceling registration */
#define XDEBUG_NATIVE_HOOK_CALLBACK_NONE	((XDEBUG_NATIVE_HOOK_CALLBACK) 0)

/*===========================================================================*/
/*lint -save -e960 */ /* var_args */
XSTATUS XDEBUG_Format_Msg(XUCHAR group_id, char *file_name, int line_no, XULONG level_flags, const char *format, ...);
/*lint -restore */
/*!<
  \Description: print xdebug internal message, using msg_flag
  \Parameters:
      \- group_id - one of the XDEBUG_G_xxx above (from 0 - 31)
      \- file_name : the file name that was used
      \- line_no   :  the line in the file that the msg got called
      \- level_flags : The message flag (see "MSG_LEVEL_FLAGS" above)
      \- format : same as C printf() format and its arguments
  \Returns: XSTATUS_OK if ok, other if failed
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XDEBUG_Abort_With_Arg(XUCHAR do_abort, const char * text, char *fileName, int lineNum,const char * expression);
/*!<
  \Description: print message text and abort execution
  \Parameters:
      \- msgInfo : pointer to message info, or NULL if this message has no extra info
      \- text : message text
      \- fileName : __FILE__ macro at calling line
      \- lineNum : __LINE__ macro at calling line
  \Returns: does not return
\*===========================================================================*/

/* XDEBUG_Abort has been moved to xdebug_external.h */

/*===========================================================================*/
XSTATUS XDEBUG_SetAbortHook(XDEBUG_ABORT_HOOK_CALLBACK func);
/*!<
  \Description: register an abort callback function
  \Parameters:
      \- func : callback function pointer
  \Returns: XSTATUS_OK if ok, other if failed
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XDEBUG_RegisterNativeHook(char * name, int event, XDEBUG_NATIVE_HOOK_CALLBACK func);
/*!<
  \Description: register a callback function for an event
  \Parameters:
      \- name : registration name string - for debug purposes
      \- event : event number
      \- func : callback function pointer
  \Returns: XSTATUS_OK if ok, other if failed
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XDEBUG_NativeHook(int event, int dataLen, char *data);
/*!<
  \Description: call the native hook function for an event
  \Parameters:
      \- event : event number
      \- dataLen : data length
      \- data : data passed to the callback function
  \Returns: XSTATUS_OK if ok, other if failed
\*===========================================================================*/

/*===========================================================================*/
void XDEBUG_Start(void);
/*!<
  \Description: Start XDEBUG task, and normal operation
  \Parameters: void
  \Returns: void
\*===========================================================================*/

/*===========================================================================*/
int
XDEBUG_StackChecking(XUCHAR group_id, char *file_name, int line_no );
/*!<
   \Description: Will perform stack check
   \Parameters:
       \- group_id : calling component
       \- file_name : calling file
       \- line_no : calling line
   \Returns: remaining stack size
\*===========================================================================*/

/*===========================================================================*/
extern void XTVServicesMWDebugInit(void);
/*!<
  \Description: Calls XDEBUG_Init
  \Parameters
  \Returns: none
\*===========================================================================*/

/* "Special" Debug functions */
XSTATUS XDEBUG_PrintText(XUSHORT str_len, XULONG level_flags, char *string);
XSTATUS XDEBUG_Xtvfs_Msg(const char *format, va_list args);
XSTATUS XDEBUG_Mlc2_Msg(char *spec_prefix, const char *is_error, const char *format, va_list args);
XSTATUS XDEBUG_Mlc_Msg(int nLevel, const char *format, va_list args);
/*lint -save -e960 */  /* var_args */
XSTATUS XDEBUG_Ver_Msg(const char *format,...);
/*lint -restore */
XSTATUS XDEBUG_Mdi_Msg(int nLevel, const char *format, va_list args);

/* FIXME: Ugly hack; XUtils (and maybe others) need to stop using this! */
#ifndef XDEBUG_MAX_MSG_LEN
#define XDEBUG_MAX_MSG_LEN 197u
#endif

#ifdef __cplusplus
}
#endif

#endif /*_XDEBUG_API_H_*/
