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
#define XDEBUG_LEVEL_NONE				0

#ifndef XDEBUG_CONFIG_COMPILE_LEVEL
		/* Just for xtvser_common.h - XXX should be fixed in xtver_common.h */
#if defined(XDEBUG_LAB_COMPILE_LEVEL)

	#define XDEBUG_CONFIG_COMPILE_LEVEL XDEBUG_LEVEL_TRACE2 /* OLD way */

#elif defined(XDEBUG_FLD_COMPILE_LEVEL)

	#define XDEBUG_CONFIG_COMPILE_LEVEL XDEBUG_LEVEL_TRACE1 /* OLD way */
#else
	#define XDEBUG_CONFIG_COMPILE_LEVEL XDEBUG_LEVEL_NONE
#endif
#endif



#define	XDEBUG_MAX_LEVELS		16
#define XDEBUG_MAX_MASK_LEVELS	0x0000FFFF
/* will be used as bit fields via XDEBUG_BIT_ID() macro */
#define XDEBUG_LEVEL_FATAL				0
#define XDEBUG_LEVEL_ERROR				1
#define XDEBUG_LEVEL_WARNING			2
#define XDEBUG_LEVEL_CAUTION			3
#define XDEBUG_LEVEL_MILESTONE			4
#define XDEBUG_LEVEL_LOW_REPORT			5
#define XDEBUG_LEVEL_HIGH_REPORT		6
#define XDEBUG_LEVEL_ALL_OLD			7

#define XDEBUG_LEVEL_MSG				8
#define XDEBUG_LEVEL_API				9
#define XDEBUG_LEVEL_EVN				10

#define XDEBUG_LEVEL_UD_0				11  /* Per internal User Definition */
#define XDEBUG_LEVEL_UD_1				12
#define XDEBUG_LEVEL_UD_2				13
#define XDEBUG_LEVEL_UD_3				14
#define XDEBUG_LEVEL_UD_4				15

#define	XDEBUG_BIT_ID(g)		( ((XULONG)1) << g)

#define XDEBUG_UNUSED_1					0x80000000
#define XDEBUG_UART_MSG_FLAG			0x40000000  /* If this flag is set in msg_flag,
													it will be written also to UART
													(it is important in case D2D is used) */


#define XDEBUG_NO_ENCRYPT_FLAG			0x20000000  /* If this flag is set, do not encrypt this message */

#define XDEBUG_NO_STACK_CK_FLAG			0x10000000  /* If this flag is set, do no stack check will be done */

#define XDEBUG_POPUP_EPG_FLAG			0x10000000  /* In case of EPG only, will be used for POPUP usage */

#define XDEBUG_ENCRYP_DONE_FLAG			0x08000000  /* Encryption was done on this msg */

#define XDEBUG_LABU_MSG_FLAG			0x04000000  /* like XDEBUG_UART_MSG_FLAG, but only in case of
													   LAB debugging, while XDEBUG_UART_MSG_FLAG will
													   be used in the field as well.
													  (for example for "WAD" EPG msgs)
													 */
#define XDEBUG_TO_DO_ENCRYPTION			(XDEBUG_NO_ENCRYPT_FLAG | XDEBUG_ENCRYP_DONE_FLAG)

#define XDEBUG_RAW_MSG_FLAG				0x02000000  /* This msg shuld be printed RAW - no new lines or headers */

#define XDEBUG_TIME_STAMP_FLAG			0x01000000  /* This msg has the time stamp info */


#define XDEBUG_LEVEL_ERROR_GROUP	(XDEBUG_BIT_ID(XDEBUG_LEVEL_FATAL) | XDEBUG_BIT_ID(XDEBUG_LEVEL_ERROR) | \
				XDEBUG_BIT_ID(XDEBUG_LEVEL_WARNING) | XDEBUG_BIT_ID(XDEBUG_LEVEL_CAUTION))

#define XDEBUG_LEVEL_LOW_GROUP		(XDEBUG_BIT_ID(XDEBUG_LEVEL_MILESTONE) | XDEBUG_BIT_ID(XDEBUG_LEVEL_LOW_REPORT))

#define XDEBUG_LEVEL_API_GROUP		(XDEBUG_BIT_ID(XDEBUG_LEVEL_API) | XDEBUG_BIT_ID(XDEBUG_LEVEL_MSG) | \
									 XDEBUG_BIT_ID(XDEBUG_LEVEL_EVN))

#if defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)

#define XDEBUG_MAX_MSG_LEN		253	/* In case of D2D it can be the MAX 253 */

#elif defined(XTVSER_CONFIG_PLATFORM_FOXTEL_PVR2)
/* OUTPUT driver should support upto 200 chars (include '\0') */
#define XDEBUG_MAX_MSG_LEN		197	/* max output message len  not including '\r' '\n' and '\0' */
#else
/* OUTPUT driver should support upto 256 chars (include '\0') */
#define XDEBUG_MAX_MSG_LEN		253	/* max output message len  - same for all streams  not including '\r' '\n' and '\0'*/
#endif

#define XDEBUG_MIN_PREFIX_LEN	27  /* Assume no file name */

/* Group names for XTV and NON-XTV components */

#define	XDEBUG_G_PSC	0    /* PSC only */
#define XDEBUG_G_CTLG	1		/* PSC - CATALOG */
#define XDEBUG_G_XSET	2		/* PSC - MISC, XSETUP */
#define XDEBUG_G_PSCM	XDEBUG_G_XSET /* XDEBUG_G_PSCM should not be used any more;  */
#define XDEBUG_G_PVR	3		/* PSC - PVR */
#define XDEBUG_G_PANL	4		/* PSC - PANEL */
#define	XDEBUG_G_RCM	5
#define	XDEBUG_G_MDI	6    /* MDX */
#define	XDEBUG_G_OCP	7	 /* coreporting */
#define	XDEBUG_G_BRIG	8	 /* EPG Bridge */
#define	XDEBUG_G_XUTL	9		/* XUTILS */
#define	XDEBUG_G_XPSH	10		/* XPUSH */
#define	XDEBUG_G_EPG	11    /* EPG */
#define	XDEBUG_G_BDOM	12    /* MLC and ML2 */
#define	XDEBUG_G_CRID	13
#define	XDEBUG_G_REMB	14		/* REMBOOK */
#define	XDEBUG_G_XDB	15		/* XDB DBASE */
#define	XDEBUG_G_XOS	16		/* XOSGLUE (unused) */
#define	XDEBUG_G_XDEV	17		/* XDEVICEMAN */
#define	XDEBUG_G_SERS	18		/* SERIES */
#define	XDEBUG_G_XFS	19	 /* XTVFS */
#define XDEBUG_G_HIST	20		/* REMBOOK - History */
#define	XDEBUG_G_DBG	21		/* XDEBUG internal debugging */
#define	XDEBUG_G_SSP	22

#define	XDEBUG_G_XTVP	23		/* XTV Project */
#define XDEBUG_G_XBGT	24 		/* BGTask */
#define XDEBUG_G_XCLT	25		/* XCLIENT */
#define XDEBUG_G_XRPC	25		/* Is  XCLIENT */

#define	XDEBUG_G_VER	26		/* VERIFIER */
#define	XDEBUG_G_OTV	27		/* OpenTV (o_printf) */
#define XDEBUG_G_STB	28		/* STB drivers;  (PVR1 - NEC MMAC)  */
#define XDEBUG_G_HARM	29		/* Harmonizer */

#define	XDEBUG_G_RIPC	30		/* XRIPC */
#define	XDEBUG_G_RSV0	31		/* Reserved for LAB/FLD testing */
 

#define XDEBUG_PSC_GROUP	(XDEBUG_BIT_ID(XDEBUG_G_PSC) | XDEBUG_BIT_ID(XDEBUG_G_CTLG) | \
							XDEBUG_BIT_ID(XDEBUG_G_XSET) | XDEBUG_BIT_ID(XDEBUG_G_PVR) | \
							XDEBUG_BIT_ID(XDEBUG_G_PANL) ) 

/*****************************************************************************\
  \Macros API prototypes
\*****************************************************************************/


		/* The FLD level will be used for XDEBUG LOGs the expected to be
		 * turened on in the field.
		 */
#ifdef XDEBUG_FLD_COMPILE_LEVEL

/* If you want to do stack checking, pls define here XDEBUG_CONFIG_STACK_CHECK */
#define XDEBUG_CONFIG_STACK_CHECK

#if defined(XDEBUG_CONFIG_STACK_CHECK) && ( defined(XTVSER_SKY_HD_PROJECT) || defined(XTVSER_CONFIG_PLATFORM_PVR1) || \
	defined(XTVSER_CONFIG_PLATFORM_PVR2) || defined(XTVSER_CONFIG_PLATFORM_FOXTEL_PVR2))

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
  \Returns: X_OK if ok, other if failed
\*===========================================================================*/

/*===========================================================================*/
char *
XDEBUG_Get_Msg_Name(XUSHORT msg_type);
/*!<
  \Description: will convert the message type to the message name
  \Parameters:
      \- msg_type - the message enum type
  \Returns: string of the message name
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



#ifdef XTVSER_CONFIG_PLATFORM_PC
	#define	XDEBUG_SERIAL_OUT(format)	printf(format)
	#define	XDEBUG_SERIAL_OUT1(format, p1)	printf(format, p1)
	#define	XDEBUG_SERIAL_OUT2(format, p1, p2)	printf(format, p1, p2)
#else
        #define	XDEBUG_SERIAL_OUT(format) if(XDEBUG_uart_ready)  XTV_Harm_trace(format)
        #define	XDEBUG_SERIAL_OUT1(format, p1) if(XDEBUG_uart_ready)  XTV_Harm_trace(format, p1)
        #define	XDEBUG_SERIAL_OUT2(format, p1, p2) if(XDEBUG_uart_ready)  XTV_Harm_trace(format, p1, p2)
#endif

#define XDEBUG_G_CK_FILTER(l_f, g_id)   \
	((XDEBUG_API_level_flags_mask & XDEBUG_BIT_ID((XUCHAR)(l_f & 0xF))) && \
	 ((XDEBUG_API_group_mask & XDEBUG_BIT_ID(g_id)) || \
	 (XDEBUG_API_enable_errors & XDEBUG_BIT_ID((XUCHAR)(l_f & 0xF)))))


#define XDEBUG_CK_FILTER(l_f) XDEBUG_G_CK_FILTER(l_f, _GROUP_ID_)

#define XDEBUG_EVENT(l_f, text)	\
	{ if(XDEBUG_CK_FILTER(l_f)) XDEBUG_Repeat_Event(_GROUP_ID_, _FILE_NAME_, __LINE__, l_f, text);}

#define XDEBUG_FLD_TEXT(l_f, len, text)	  XDEBUG_Text_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__, l_f, len, text)

#define XDEBUG_FLD_LOG_0(l_f, text)	XDEBUG_FLD_TEXT(l_f, 0, text)

#define XDEBUG_FLD_LOG_1( l_f, fmt, p1)	XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__, l_f, fmt, p1)

#define XDEBUG_FLD_LOG_2( l_f, fmt, p1, p2)	\
	{ if(XDEBUG_CK_FILTER(l_f)) XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__, l_f, fmt, p1, p2);}

#define XDEBUG_FLD_LOG_3( l_f, fmt, p1, p2, p3)	\
	{ if(XDEBUG_CK_FILTER(l_f)) XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__, l_f, fmt, p1, p2, p3);}

#define XDEBUG_FLD_LOG_4( l_f, fmt, p1, p2, p3, p4)	\
	{ if(XDEBUG_CK_FILTER(l_f)) XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__, l_f, fmt, p1, p2, p3, p4);}

#define XDEBUG_FLD_LOG_5( l_f, fmt, p1, p2, p3, p4, p5)	\
	{ if(XDEBUG_CK_FILTER(l_f)) XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__, l_f, fmt, p1, p2, p3, p4, p5);}

#define XDEBUG_FLD_LOG_6( l_f, fmt, p1, p2, p3, p4, p5, p6)	\
	{ if(XDEBUG_CK_FILTER(l_f)) XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__, l_f, fmt, p1, p2, p3, p4, p5, p6);}

#define XDEBUG_FLD_LOG_7( l_f, fmt, p1, p2, p3, p4, p5, p6, p7)	\
	{ if(XDEBUG_CK_FILTER(l_f)) XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__, l_f, fmt, p1, p2, p3, p4, p5, p6, p7);}

#define XDEBUG_FLD_LOG_8( l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8)	\
	{ if(XDEBUG_CK_FILTER(l_f)) XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__, l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8);}

#define XDEBUG_FLD_LOG_9( l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9)	 \
	{ if(XDEBUG_CK_FILTER(l_f)) XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__, l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9);}

#define XDEBUG_FLD_LOG_10( l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)	\
	{ if(XDEBUG_CK_FILTER(l_f)) XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__,  l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10);}

#define XDEBUG_IF_CHECK(expression)	((expression) || (XDEBUG_CK_FILTER(XDEBUG_LEVEL_ERROR) && (XDEBUG_Text_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__, XDEBUG_LEVEL_ERROR, 0, "**** XDEBUG_CHECK failed on: " #expression), 0)))

/*****************************************************************************/
/* expression ASSERT macros - if the expression is FALSE it prints an error message with the expression text and abort execution */

/* NOTE: as in ANSI C, the checked expression is NOT executed in non-debug compilation */

/* define using C conditional expression (?:) and not with OR (||)  - some compilers produce warnings on || if the vaule is not used */
#define XDEBUG_ASSERT(expression)	((expression) ? \
	(void) 1 : (void) XDEBUG_Abort(1, "**** XDEBUG_ASSERT failed on: " #expression, __FILE__, __LINE__))


/* XDEBUG_ASSERT zero to abort but with a message text - e.g. XDEBUG_ASSERT_ZERO("Bad parameter")) */
#define XDEBUG_ASSERT_ZERO(message)		((void) XDEBUG_Abort(1, "XDEBUG_ASSERT_ZERO: " #message, __FILE__, __LINE__))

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

#define XDEBUG_LAB_TEXT(l_f, len, text)	\
	{ if(XDEBUG_CK_FILTER(l_f)) XDEBUG_Text_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__, l_f, len, text);}

#define XDEBUG_LAB_LOG_0( l_f, text)	XDEBUG_LAB_TEXT(l_f, 0, text)

#define XDEBUG_LAB_LOG_1( l_f, fmt, p1)	\
	{ if(XDEBUG_CK_FILTER(l_f)) XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__, l_f, fmt, p1);}

#define XDEBUG_LAB_LOG_2( l_f, fmt, p1, p2)	\
	{ if(XDEBUG_CK_FILTER(l_f)) XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__, l_f, fmt, p1, p2);}

#define XDEBUG_LAB_LOG_3( l_f, fmt, p1, p2, p3)	\
	{ if(XDEBUG_CK_FILTER(l_f)) XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__, l_f, fmt, p1, p2, p3);}

#define XDEBUG_LAB_LOG_4( l_f, fmt, p1, p2, p3, p4)	\
	{ if(XDEBUG_CK_FILTER(l_f)) XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__, l_f, fmt, p1, p2, p3, p4);}

#define XDEBUG_LAB_LOG_5( l_f, fmt, p1, p2, p3, p4, p5)	\
	{ if(XDEBUG_CK_FILTER(l_f)) XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__, l_f, fmt, p1, p2, p3, p4, p5);}

#define XDEBUG_LAB_LOG_6( l_f, fmt, p1, p2, p3, p4, p5, p6)	\
	{ if(XDEBUG_CK_FILTER(l_f)) XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__, l_f, fmt, p1, p2, p3, p4, p5, p6);}

#define XDEBUG_LAB_LOG_7( l_f, fmt, p1, p2, p3, p4, p5, p6, p7)	\
	{ if(XDEBUG_CK_FILTER(l_f)) XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__, l_f, fmt, p1, p2, p3, p4, p5, p6, p7);}

#define XDEBUG_LAB_LOG_8( l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8)	\
	{ if(XDEBUG_CK_FILTER(l_f)) XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__, l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8);}

#define XDEBUG_LAB_LOG_9( l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9)	 \
	{ if(XDEBUG_CK_FILTER(l_f)) XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__, l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9);}

#define XDEBUG_LAB_LOG_10( l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)	\
	{ if(XDEBUG_CK_FILTER(l_f)) XDEBUG_Format_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__,  l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10);}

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

extern XULONG XDEBUG_API_level_flags_mask;

extern XULONG XDEBUG_API_group_mask;
extern XUCHAR  XDEBUG_API_enable_errors;

extern XBOOL  XDEBUG_uart_ready;

#ifdef XDEBUG_FLD_COMPILE_LEVEL
/*****************************************************************************/
/* expression check macros - if the expression is FALSE it prints an error message with the expression text */

/* NOTE: the checked expression is executed in debug and non-debug compilation (different from ASSERT)
  Example usage in code:
    if (! XDEBUG_CHECK( DoBar() == XDEBUG_OK ))
        return BAR_ERROR;
  or :
    if (! XDEBUG_CHECK( (stat = DoFoo()) == XDEBUG_OK ))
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

#ifndef XDEBUG_CHECK1 /* Was not defined by xdebug.h */

#define XDEBUG_CHECK1(expression)	((expression) || (XDEBUG_CK_FILTER(XDEBUG_LEVEL_ERROR) && \
		(XDEBUG_Text_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__, XDEBUG_LEVEL_ERROR, 0, "**** XDEBUG_CHECK1 failed on: " #expression), 0)))

#define XDEBUG_CHECK2(expression)	((expression) || (XDEBUG_OLD_CK_FILTER(XDEBUG_LEVEL_ERROR) && \
		(XDEBUG_Text_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__, XDEBUG_LEVEL_ERROR, 0, "**** XDEBUG_CHECK2 failed on: " #expression ), 0)))

#define _XDEBUG_CHECK_GO(expression)	( (expression) ||  (XDEBUG_OLD_CK_FILTER(XDEBUG_LEVEL_ERROR) && \
		(XDEBUG_Text_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__, XDEBUG_LEVEL_ERROR, 0, "**** XERR_GO on: " #expression ), 0)))

/* macro to "raise" an error - set a status to an error value, print a standard message, and goto exit point */
#define _XDEBUG_CHECK_RAISE(stat, err)	( (stat = (err)), \
	XDEBUG_Text_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__, XDEBUG_LEVEL_ERROR, 0, "**** XERR_RAISE : " #err), 0)

/* macro to "recover" from an error - set a status to XDEBUG_OK */
#define XERR_RECOVER(stat)	( (stat = (XDEBUG_OK)), \
	XDEBUG_Text_Msg(_GROUP_ID_, _FILE_NAME_, __LINE__, XDEBUG_LEVEL_ERROR, 0, "**** XERR_RECOVER") )

#endif

#define XERR_GO(expression) if ( ! _XDEBUG_CHECK_GO(expression) ) goto __XDEBUG_EXIT_LABEL

#define XERR_RAISE(stat, err)       if ( ! _XDEBUG_CHECK_RAISE(stat, err) ) goto __XDEBUG_EXIT_LABEL

#define XDEBUG_CHECK_ABORT(expression)	((expression) || (XDEBUG_Abort(1, "**** XDEBUG_CHECK_ABORT failed on: " #expression, __FILE__, __LINE__), 0))

/* macro to goto exit point on error */
/* uses a check macro with a specific message */

/* macro to abort on error */
#define _XDEBUG_CHECK_AB(expression)    ((expression) || \
	   XDEBUG_Abort(1, "**** XERR_AB on: " #expression, __FILE__, __LINE__))

#define XERR_AB(expression) if ( ! _XDEBUG_CHECK_AB(expression) ) goto __XDEBUG_EXIT_LABEL

#else
#define XDEBUG_CHECK1(expression)	(expression)	/* execute the expression also in non-debug compilation */
#define XDEBUG_CHECK2(expression)	(expression)	/* execute the expression also in non-debug compilation */
#define XDEBUG_CHECK_ABORT(expression)	(expression)	/* execute the expression also in non-debug compilation */

#define XERR_GO(expression) if ( ! (expression) ) goto __XDEBUG_EXIT_LABEL
#define XERR_AB(expression) XERR_GO(expression)
/* use an if to do assignment and goto in one statement */
#define XERR_RAISE(stat, err)   if ( (stat = (err)), 1 ) goto __XDEBUG_EXIT_LABEL
#define XERR_RECOVER(stat)  (stat = (XDEBUG_OK))

#endif


/*****************************************************************************/
/* exception checking macros - if the expression is FALSE it prints an error message and does GOTO to an error handling label */

/* NOTE: people asked to keep these macros names short because they are used a LOT - so they have
  the XERR_ prefix, not the XDEBUG_ prefix*/

/* the exit label for XDEBUG GO - should be defined even in nondebug versions */
#define XDEBUG_EXIT_POINT	__XDEBUG_EXIT_LABEL:


/* macros for comparison with X_OK */
#define XERR_OK_GO(stat)	XERR_GO((stat) == X_OK)

#define XERR_OK_AB(stat)	XERR_AB((stat) == X_OK)

/*****************************************************************************/
/* XDEBUG support for setting a hook callback function that will be called when XDEBUG_Abort is reached */

/* NOTE - the callback function can return X_OK or other value value to say if the Abort should be ignored.
If the callback returns X_OK then the exception will be triggered as in a normal assert.
If the callback returns another value then no exception will be done and the process will continue running - at your own risk ... 
*/

/* NOTE - you should NOT do XDEBUG_ASSERT inside the hook callback function or it will cause a recursion */

/* NOTE - the parameters are similar to XDEBUG_Abort (for whatever you want to do in the callback) but
without the internal msg info struct - to keep it internal */
typedef XSTATUS (* XDEBUG_ABORT_HOOK_CALLBACK)(char * text, char *fileName, int lineNum);

/* constant to define no callback function - for canceling the setting */
#define XDEBUG_ABORT_HOOK_CALLBACK_NONE		((XDEBUG_ABORT_HOOK_CALLBACK) NULL)


/*****************************************************************************/
/* XDEBUG support for registering callback functions to be called in native-code from O-code */

/* native code hook callback function that a module can register for an event (with data to pass to the callback) */
typedef XSTATUS (* XDEBUG_NATIVE_HOOK_CALLBACK)(int event, int dataLen, char *data);

/* constant to define no callback function - for canceling registration */
#define XDEBUG_NATIVE_HOOK_CALLBACK_NONE	((XDEBUG_NATIVE_HOOK_CALLBACK) NULL)

/*===========================================================================*/
XSTATUS
XDEBUG_Format_Msg(XUCHAR group_id, char *file_name, int line_no, XULONG level_flags, char *format, ...);
/*!<
  \Description: print xdebug internal message, using msg_flag
  \Parameters:
      \- group_id - one of the XDEBUG_G_xxx above (from 0 - 31)
      \- file_name : the file name that was used
      \- line_no   :  the line in the file that the msg got called
      \- level_flags : The message flag (see "MSG_LEVEL_FLAGS" above)
      \- format : same as C printf() format and its arguments
  \Returns: X_OK if ok, other if failed
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XDEBUG_Abort(XUCHAR do_abort, char * text, char *fileName, int lineNum);
/*!<
  \Description: print message text and abort execution
  \Parameters: 
      \- msgInfo : pointer to message info, or NULL if this message has no extra info
      \- text : message text
      \- fileName : __FILE__ macro at calling line
      \- lineNum : __LINE__ macro at calling line
  \Returns: does not return
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XDEBUG_SetAbortHook(XDEBUG_ABORT_HOOK_CALLBACK func);
/*!<
  \Description: register an abort callback function
  \Parameters: 
      \- func : callback function pointer
  \Returns: X_OK if ok, other if failed
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XDEBUG_RegisterNativeHook(char * name, int event, XDEBUG_NATIVE_HOOK_CALLBACK func);
/*!<
  \Description: register a callback function for an event
  \Parameters: 
      \- name : registration name string - for debug purposes
      \- event : event number
      \- func : callback function pointer
  \Returns: X_OK if ok, other if failed
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XDEBUG_NativeHook(int event, int dataLen, char *data);
/*!<
  \Description: call the native hook function for an event
  \Parameters: 
      \- event : event number
      \- dataLen : data length
      \- data : data passed to the callback function
  \Returns: X_OK if ok, other if failed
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

#ifdef __cplusplus
}
#endif

#endif /*_XDEBUG_API_H_*/
