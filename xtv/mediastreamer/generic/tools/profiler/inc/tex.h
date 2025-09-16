/******************************************************************************\

  Copyright (C) 2005: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

 ==============================================================================
  Module Name   : tex.h
  Author		: Amatzia Tov
  Date			: 26/01/2005
  Version	    : 1.0
 ==============================================================================
  Implementation Details:

  Generatl API for tools application extensions.

\******************************************************************************/

/******************************************************************************\

  Define here one of the following according to relevant platform:
  
  TEX_PSC / TEX_LINUX / TEX_KERNEL_DRIVER / TEX_DIRECT 
  
  TEX_GENESIS / TEX_MATAV / TEX_SKY

\******************************************************************************/

#define TEX_KERNEL_DRIVER

/*****************************************************************************/

#ifndef __TEX_COMMON_
#define __TEX_COMMON_

/*****************************************************************************\

  Debug level:
  
  Define TEX_VERBOSE for all debug messages.

  Define TEX_NORMAL for critical debug output.

\******************************************************************************/

#define TEX_VERBOSE

/*****************************************************************************\

  Version number:
  
  Set the current TEX version number (for RIP tracer data).

\******************************************************************************/

#define TEX_VERSION_NUMBER	1

/******************************************************************************\
 
  STBP configuration definitions:
  
  
  STBP_PROFILER					For code profiling.

  or

  STBP_FLOW_PROFILER			For flow profiling only (no performance measurements).
  
  or

  STBP_TRACER					For remote spidering.
  
  or

  STBP_DEBUGGER					For STBP debug database mode.
  
  
  STBP_ACTIVE					For activation upon startup
	
  STBP_ACTIVATE_CODE			Set the STBP activation button

  STBP_TRACE_LENGTH				Default length for STBP trace

  STBP_THRESHOLD				Default costly function threshold in msec.

  STBP_THRESHOLD_CHANGE_RATE	Default threshold change rate.

  STBP_ANALYZE					For post profiling trace analysis.

  STBP_PSC_CONTROL				For PSC layer profiling control

\******************************************************************************/

#define STBP_PROFILER

#define STBP_ACTIVE					TEX_FALSE
#define STBP_ACTIVATE_CODE			TEX_KEY_PAUSE
#define STBP_TRACE_LENGTH			100000
#define STBP_THRESHOLD				10
#define STBP_THRESHOLD_CHANGE_RATE	1

/******************************************************************************\
  
  RIP configuration definitions:

  RIP_ACTIVATE_CODE		Set the RIP activation button.

  RIP_PHONE_NUMBER		Phone number of the modem for dialup link.

  RIP_USERNAME			Username for dialup link.

  RIP_PASSWORD			Password for dialup link.

  RIP_DEST_ADDR			PC server IP address (in hexadecimal format).

\******************************************************************************/

#define RIP_ACTIVATE_CODE			TEX_KEY_PLAY
#define RIP_PHONE_NUMBER			"521202"
#define RIP_USERNAME				"Amatzia"
#define RIP_PASSWORD				"qwer1234"
#define RIP_DEST_ADDR				0x0A3F3D5D

/******************************************************************************\
  
  UNS configuration definitions:

  UNS_ACTIVE				For UNS activation upon startup

  UNS_ACTIVATE_CODE			Set the UNS activation button

  UNS_TIME_CODE				Set the UNS timestamp button

  UNS_TIME_FREQ				Set the UNS timestamp frequency

  UNS_INIT_CODE				A key that initializes the STB application

  UNS_REPLAY_CODE			Set the UNS replay button (replay last 100 keys)
  
\******************************************************************************/

#define UNS_ACTIVE					TEX_FALSE
#define UNS_ACTIVATE_CODE			TEX_KEY_NONE
#define UNS_TIME_CODE				TEX_KEY_NONE
#define UNS_TIME_FREQ				0
#define UNS_INIT_CODE				TEX_KEY_TV_GUIDE
#define UNS_REPLAY_CODE				TEX_KEY_NONE

/******************************************************************************\
  Platform definitions
\******************************************************************************/

#if defined (TEX_GENESIS) || defined (TEX_SKY) || defined (TEX_MATAV)

#define TEX_OCODE

#else

#define TEX_NATIVE

#endif

#if defined (TEX_GENESIS) || defined (TEX_PSC) || defined (TEX_SKY)

#define TEX_FAST_STB

#endif

#if defined (TEX_OCODE)

#ifndef STBP_FLOW_PROFILER

#define TEX_GLUE

#endif

#ifndef EN2

#define EN2

#endif

#ifdef TEX_IENGINE

#define TEX_TIMER_PARAMS		TimerID timer_id, PageInstance *this_page

#define TEX_HANDLER_PARAMS		o_message *msg		

#else

#define TEX_TIMER_PARAMS		void *ptr, o_message *msg

#define TEX_HANDLER_PARAMS		void *ptr, o_message *msg

#endif

#define TEX_DELAY				{int TEX_delay;for(TEX_delay=0;TEX_delay<300;TEX_delay++){}}

#define TEX_MEMSET				O_memset

#define TEX_MEMCPY				O_memcpy

#define TEX_MALLOC				O_malloc

#define TEX_FREE				O_free

#define TEX_PRINT				O_debug

#elif defined (TEX_PSC)

#define TEX_TIMER_PARAMS		void

#define TEX_HANDLER_PARAMS		void

#define TEX_DELAY				X_NDS_OS_Time_Delay(100)

#define TEX_MEMSET				memset

#define TEX_MEMCPY				memcpy

#define TEX_MALLOC				xmalloc

#define TEX_FREE				xfree

#define TEX_PRINT				XPSC_Printf

#elif defined (TEX_DIRECT)

#define TEX_TIMER_PARAMS		void

#define TEX_HANDLER_PARAMS		void

#define TEX_DELAY				X_NDS_OS_Time_Delay(100)

#define TEX_MEMSET				memset

#define TEX_MEMCPY				memcpy

#define TEX_MALLOC				malloc

#define TEX_FREE				free

#define PSC_debuglogf			XPSC_Printf

#define PSC_DEBUGLOGF(s)		XPSC_Printf##s

#define TEX_PRINT				XPSC_Printf

#elif defined (TEX_LINUX) || defined (TEX_KERNEL_DRIVER)

#define TEX_TIMER_PARAMS		void

#define TEX_HANDLER_PARAMS		void

#define TEX_DELAY				X_NDS_OS_Time_Delay(100)

#define TEX_MEMSET				memset

#define TEX_MEMCPY				memcpy

#define TEX_MALLOC				malloc

#define TEX_FREE				free

extern int PSC_debuglogf(const char *, ...);

#define TEX_PRINT				printf

#endif

/******************************************************************************\
  Definitions
\******************************************************************************/

#define TEX_TRUE					1
#define TEX_FALSE					0

#define TEX_SUCCESS					0
#define TEX_ERROR					-1

#define MAX_NAME_SIZE				20
#define TEX_OUTPUT_LINE_LENGTH		20

#define TEX_KEY_NONE				-1
#define TEX_KEY_HELP				1
#define	TEX_KEY_INFO				2
#define TEX_KEY_LEFT				8
#define TEX_KEY_RIGHT				9
#define TEX_KEY_DOWN				10
#define TEX_KEY_UP					11

#ifdef TEX_VOOM

#define TEX_KEY_BACK_UP				13
#define TEX_KEY_SELECT				14

#else

#define TEX_KEY_SELECT				13
#define TEX_KEY_BACK_UP				14

#endif

#define TEX_KEY_STOP				16
#define TEX_KEY_PLAY				17
#define TEX_KEY_PAUSE				18
#define TEX_KEY_REC					19
#define TEX_KEY_FAV_PLUS			20
#define TEX_KEY_FAV_MINUS			21
#define TEX_KEY_LNG					22
#define TEX_KEY_F1					27
#define TEX_KEY_RED					28
#define TEX_KEY_GREEN				29
#define TEX_KEY_BLUE				30
#define TEX_KEY_YELLOW				31
#define TEX_KEY_PP					40
#define TEX_KEY_AT					41
#define TEX_KEY_0					48
#define TEX_KEY_1					49
#define TEX_KEY_2					50
#define TEX_KEY_3					51
#define TEX_KEY_4					52
#define TEX_KEY_5					53
#define TEX_KEY_6					54
#define TEX_KEY_7					55
#define TEX_KEY_8					56
#define TEX_KEY_9					57
#define TEX_KEY_ASTERISK			66
#define TEX_KEY_MATAV				144
#define TEX_KEY_FAV					145
#define TEX_KEY_FF					158
#define TEX_KEY_RW					159
#define TEX_KEY_MOSAIC				512
#define TEX_KEY_CHANNEL_DOWN		1280
#define TEX_KEY_CHANNEL_UP			1281
#define TEX_KEY_F2					1282
#define TEX_KEY_TV_GUIDE			1536
#define TEX_KEY_VOOM				1536
#define TEX_KEY_BOX_OFFICE			1792
#define TEX_KEY_SERVICES			1794
#define TEX_KEY_WATCH				2049
#define TEX_KEY_INTERACTIVE			2050

#define TEX_TYPE_KEY_DOWN			7
#define TEX_TYPE_KEY_UP				8
#define TEX_TYPE_KEY_REPEAT			9

#define TEX_SEED					5645127

#ifdef TEX_VOOM

#define TEX_CLASS_KEY				1012

#elif defined (TEX_GENESIS)

#define TEX_CLASS_KEY				MP_CLASS_UIMS

#define TEX_CLASS_COMM				MP_CLASS_COMM

#define TEX_CLASS_SOCKET			MP_CLASS_SOCKET

#elif defined (TEX_MATAV)

#define TEX_CLASS_KEY				MD_CLASS_UIMS

#elif defined (TEX_SKY)

#define TEX_CLASS_KEY				MD_CLASS_KEY

#else

#define TEX_CLASS_KEY				0

#endif

/******************************************************************************\
  Public interface
\******************************************************************************/

/*============================================================================*\
  
  Description: Setting initial seeds to ptgfsr[N_RAND] using the generator 
               Line 25 of Table 1 in [KNUTH 1981, The Art of Computer 
			   Programming Vol. 2 (2nd Ed.), pp102]
  Returns    : void
  Paremeters : The seed, should be different than 0.

\*============================================================================*/
void TEX_Set_rand(unsigned int seed);

/*============================================================================*\
  
  Description: Generate a random number
  Returns    : A random number
  Paremeters : void

\*============================================================================*/
unsigned int TEX_Rand(void);

/*============================================================================*\
  
  Description: Compute CRC value of input buffer.
  Returns    : CRC value
  Paremeters : Input buffer, input buffer length

\*============================================================================*/
unsigned short TEX_Slow_sign(char input_bytes[], unsigned short num_of_input_bytes);

/*============================================================================*\
  
  Description: Compute CRC value of input buffer using CRC table (fast).
  Returns    : CRC value
  Paremeters : Input buffer, input buffer length

\*============================================================================*/
unsigned short TEX_Sign(char input_bytes[],unsigned short num_of_input_bytes);

/*============================================================================*\
  
  Description: Register handler to oTV events of UIMS class.
  Returns    : void
  Paremeters : Handler function.

\*============================================================================*/
void TEX_Register_handler(int otv_class, void *handler);

/*============================================================================*\
  
  Description: Start a timer with a handler function
  Returns    : void
  Paremeters : Handler function, timer interval (in msec).

\*============================================================================*/
unsigned char TEX_Start_timer(void *timer_handler, unsigned int interval);

/*============================================================================*\
  
  Description: Stop a timer
  Returns    : void
  Paremeters : Timer id

\*============================================================================*/
void TEX_Stop_timer(unsigned char id);

/*============================================================================*\
  
  Description: Get name of given key.
  Returns    : Name of given key.
  Paremeters : code - key code.

\*============================================================================*/

char* TEX_Get_key_name(int code);

/*============================================================================*\
  
  Description: Get name of given message type.
  Returns    : Name of given message type.
  Paremeters : code - message type code.

\*============================================================================*/

char* TEX_Get_type_name(int code);

/*============================================================================*\
  
  Description: Get code for given key name.
  Returns    : Code for given key name.
  Paremeters : name - key name. 

\*============================================================================*/

short TEX_Get_key_code(char* name);

/*============================================================================*\
  
  Description: Get code for given message type name.
  Returns    : Code for given message type name.
  Paremeters : name - message type name. 

\*============================================================================*/

short TEX_Get_type_code(char* name);

#endif
