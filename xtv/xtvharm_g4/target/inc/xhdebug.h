/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Support functions for standard Harmonizer debug outputs.

  Created by Shlomi Rosenberg Oct 2003
  ===========================================================================
  VSS file:    $Workfile: xhdebug.h $    $Revision: 2 $
  VSS last change:    $Author: Obental $    $Date: 7/11/05 8:16p $    $Modtime: 7/11/05 8:16p $

\*****************************************************************************/

#ifndef _XHDEBUG_H_
#define _XHDEBUG_H_

#include <xdebug_api.h>

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* Define the modules of the harmonizer */
typedef enum
{
	DBG_MOD_GEN = 1,
	DBG_MOD_FS,
	DBG_MOD_PLAYREC,
	DBG_MOD_RASP,
	DBG_MOD_FT,
	DBG_MOD_COMM,
	DBG_MOD_PIPE,
	DBG_MOD_RH,
	DBG_MOD_RCHIP,
	DBG_MOD_VER,
	DBG_MOD_FS_MDI
} XH_DBG_MODULE;

typedef enum
{
	XHARM_DBG_HARM,
	XHARM_DBG_XFS,
	XHARM_DBG_MDI,
	XHARM_DBG_COR,
	XHARM_DBG_PSC,
	XHARM_DBG_ALL

} XHARM_DBG_COMP;

#define XDEBUG_LEVEL_FATAL				(0uL)
#define XDEBUG_LEVEL_ERROR				(1uL)
#define XDEBUG_LEVEL_WARNING			(2uL)
#define XDEBUG_LEVEL_CAUTION			(3uL)
/* DTV - this is called NOTICE */
#define XDEBUG_LEVEL_MILESTONE		(4uL)
/* DTV - this is called DEBUG */
#define XDEBUG_LEVEL_LOW_REPORT		(5uL)
/* DTV - this is called API */
#define XDEBUG_LEVEL_HIGH_REPORT	(6uL)
#define XDEBUG_LEVEL_ALL_OLD			(7uL)
typedef enum
{
	DBG_NONE = 0,
	DBG_ERR,
	DBG_WARN,
	DBG_CAUTION,
	DBG_MLS,
	DBG_LOW,
	DBG_HIGH,
	DBG_ALL
} XH_DBG_LEVEL;
#ifndef DBG_NORM
#define DBG_NORM DBG_ALL
#endif
#define LOG    XTRUE
#define NOLOG  XFALSE


    void XH_DebugInit(void);

void XH_DebugSetLevel(XULONG comp, XULONG level);

void XH_DebugSpecialAction(XULONG add1, XULONG add2);

/* This define is for a nondebug version */
#ifdef DBG_NONE
#define XHARMDBG(X)
#endif

/* This define is for a debug version */
#if defined(DBG_VIA_XTV_HARM_TRACE)
	/* All vendors should supply their own implementation for this prototype ! */
	void  XTV_Harm_trace(const char *format,...);
	#define XHARMDBG(x) XTV_Harm_trace x
#elif defined(DBG_VIA_PRINTF)
	#define XHARMDBG(x) printf x
#else
	#error XHARMDBG Not defined!!!
#endif


void XH_Print(XBOOL toLogTool, XH_DBG_MODULE module, XULONG level, const char *format,...);

/* String lengths */
#define PROMPT_STR_LEN 15
#define OUTPUT_STR_LEN 500

/* for sending a log tool msg to PC */
#define GENERIC_MSG_ID	0x1000
#define LOG_TOOL_MSG	0x8
#define HARM_MSG_DEBUG_SETTING		200

/*****************************************************************************\
  \Macros - FIELD
\*****************************************************************************/
#ifndef USE_XDEBUG_LOG

    #define XDEBUG_FLD_TEXT_HARM (SendtoLogTool,module,l_f, len, text) XH_Print(SendtoLogTool,module, l_f,text);	
    #define XDEBUG_FLD_LOG_0_HARM(SendtoLogTool,module,l_f, text) 	     XH_Print( SendtoLogTool,module,l_f, text) 
    #define XDEBUG_FLD_LOG_1_HARM(SendtoLogTool,module,l_f, fmt, p1) 	     XH_Print( SendtoLogTool,module, l_f, fmt, p1) 
    #define XDEBUG_FLD_LOG_2_HARM(SendtoLogTool,module,l_f, fmt, p1, p2) 	     XH_Print( SendtoLogTool,module, l_f, fmt, p1, p2) 
    #define XDEBUG_FLD_LOG_3_HARM(SendtoLogTool,module,l_f, fmt, p1, p2, p3)	     XH_Print( SendtoLogTool,module,l_f, fmt, p1, p2, p3)
    #define XDEBUG_FLD_LOG_4_HARM(SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4) 	     XH_Print( SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4) 
    #define XDEBUG_FLD_LOG_5_HARM(SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5) 	     XH_Print( SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5) 
    #define XDEBUG_FLD_LOG_6_HARM(SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6) 	     XH_Print( SendtoLogTool,module, l_f, fmt, p1, p2, p3, p4, p5, p6) 
    #define XDEBUG_FLD_LOG_7_HARM(SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7) 	     XH_Print( SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7) 
    #define XDEBUG_FLD_LOG_8_HARM(SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8) 	     XH_Print( SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8) 
    #define XDEBUG_FLD_LOG_9_HARM(SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9) 	     XH_Print( SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9) 
    #define XDEBUG_FLD_LOG_10_HARM(SendtoLogTool,module,l_f,fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)	     XH_Print( SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)

    #define XDEBUG_LAB_TEXT_HARM (SendtoLogTool,module,l_f, len, text)	 XH_Print( SendtoLogTool,module,l_f, text)
    #define XDEBUG_LAB_LOG_0_HARM(SendtoLogTool,module,l_f, text) 	     XH_Print( SendtoLogTool,module,l_f, text) 
    #define XDEBUG_LAB_LOG_1_HARM(SendtoLogTool,module,l_f, fmt, p1)	     XH_Print( SendtoLogTool,module, l_f, fmt, p1) 
    #define XDEBUG_LAB_LOG_2_HARM(SendtoLogTool,module,l_f, fmt, p1, p2)	     XH_Print( SendtoLogTool,module, l_f, fmt, p1, p2) 
    #define XDEBUG_LAB_LOG_3_HARM(SendtoLogTool,module,l_f, fmt, p1, p2, p3)	     XH_Print( SendtoLogTool,module,l_f, fmt, p1, p2, p3)
    #define XDEBUG_LAB_LOG_4_HARM(SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4)	     XH_Print( SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4) 
    #define XDEBUG_LAB_LOG_5_HARM(SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5)	     XH_Print( SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5) 
    #define XDEBUG_LAB_LOG_6_HARM(SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6) 	     XH_Print( SendtoLogTool,module, l_f, fmt, p1, p2, p3, p4, p5, p6) 
    #define XDEBUG_LAB_LOG_7_HARM(SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7) 	     XH_Print( SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7) 
    #define XDEBUG_LAB_LOG_8_HARM(SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8)	     XH_Print( SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8) 
    #define XDEBUG_LAB_LOG_9_HARM(SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9)	     XH_Print( SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9) 
    #define XDEBUG_LAB_LOG_10_HARM(SendtoLogTool,module,l_f,fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10) 	     XH_Print( SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)

#else

/*****************************************************************************\
  \Macros - FIELD
\*****************************************************************************/

    #define XDEBUG_FLD_TEXT_HARM(SendtoLogTool,module,l_f, len, text)	\
	    { (XDEBUG_FLD_TEXT)(l_f, len, text);\
		    XH_Print(SendtoLogTool,module,l_f,text);}

    #define XDEBUG_FLD_LOG_0_HARM(SendtoLogTool,module,l_f, text)  \
	    {  XDEBUG_FLD_LOG_0(l_f, text); \
	       XH_Print(SendtoLogTool,module,l_f,text);}

    #define XDEBUG_FLD_LOG_1_HARM(SendtoLogTool,module, l_f, fmt, p1)	\
	    { XDEBUG_FLD_LOG_1(l_f, fmt, p1); \
	    XH_Print(SendtoLogTool,module,l_f, fmt, p1);}

    #define XDEBUG_FLD_LOG_2_HARM(SendtoLogTool,module, l_f, fmt, p1, p2)	\
	    { XDEBUG_FLD_LOG_2(l_f,  fmt, p1, p2);\
	    XH_Print(SendtoLogTool,module,l_f, fmt, p1, p2);}

    #define XDEBUG_FLD_LOG_3_HARM( SendtoLogTool,module,l_f, fmt, p1, p2, p3)	\
		    { XDEBUG_FLD_LOG_3(l_f, fmt, p1, p2, p3);\
	    XH_Print(SendtoLogTool,module,l_f, fmt,  p1, p2, p3);}

    #define XDEBUG_FLD_LOG_4_HARM( SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4)	\
	    { XDEBUG_FLD_LOG_4(l_f, fmt, p1, p2, p3, p4);\
	    XH_Print(SendtoLogTool,module,l_f, fmt,  p1, p2, p3, p4);}

    #define XDEBUG_FLD_LOG_5_HARM( SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5)	\
	    { XDEBUG_FLD_LOG_5(l_f, fmt, p1, p2, p3, p4, p5);\
	    XH_Print(SendtoLogTool,module,l_f,fmt, p1, p2, p3, p4, p5);}

    #define XDEBUG_FLD_LOG_6_HARM(SendtoLogTool,module, l_f, fmt, p1, p2, p3, p4, p5, p6)	\
	    { XDEBUG_FLD_LOG_6(l_f, fmt, p1, p2, p3, p4, p5, p6);\
	    XH_Print(SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6);}

    #define XDEBUG_FLD_LOG_7_HARM( SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7)	\
	    { XDEBUG_FLD_LOG_7(l_f, fmt, p1, p2, p3, p4, p5, p6, p7);\
	    XH_Print(SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7);}

    #define XDEBUG_FLD_LOG_8_HARM( SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8)	\
	    { XDEBUG_FLD_LOG_8(l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8);\
	    XH_Print(SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8);}

    #define XDEBUG_FLD_LOG_9_HARM( SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9)	 \
	    { XDEBUG_FLD_LOG_9(l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9);\
	    XH_Print(SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9);}

    #define XDEBUG_FLD_LOG_10_HARM( SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)	\
	    { XDEBUG_FLD_LOG_10(l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10);\
	    XH_Print(SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10);}

/*****************************************************************************\
  \Macros - LAB
\*****************************************************************************/
   #define XDEBUG_LAB_TEXT_HARM(SendtoLogTool,module,l_f, len, text)	\
	    { (XDEBUG_LAB_TEXT)(l_f, len, text);\
		    XH_Print(SendtoLogTool,module,l_f,text);}

    #define XDEBUG_LAB_LOG_0_HARM(SendtoLogTool,module,l_f, text)  \
	    {  XDEBUG_LAB_LOG_0(l_f, text); \
	       XH_Print(SendtoLogTool,module,l_f,text);}

    #define XDEBUG_LAB_LOG_1_HARM(SendtoLogTool,module, l_f, fmt, p1)	\
	    { XDEBUG_LAB_LOG_1(l_f, fmt, p1); \
	    XH_Print(SendtoLogTool,module,l_f, fmt, p1);}

    #define XDEBUG_LAB_LOG_2_HARM(SendtoLogTool,module, l_f, fmt, p1, p2)	\
	    { XDEBUG_LAB_LOG_2(l_f,  fmt, p1, p2);\
	    XH_Print(SendtoLogTool,module,l_f, fmt, p1, p2);}

    #define XDEBUG_LAB_LOG_3_HARM( SendtoLogTool,module,l_f, fmt, p1, p2, p3)	\
		    { XDEBUG_LAB_LOG_3(l_f, fmt, p1, p2, p3);\
	    XH_Print(SendtoLogTool,module,l_f, fmt,  p1, p2, p3);}

    #define XDEBUG_LAB_LOG_4_HARM( SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4)	\
	    { XDEBUG_LAB_LOG_4(l_f, fmt, p1, p2, p3, p4);\
	    XH_Print(SendtoLogTool,module,l_f, fmt,  p1, p2, p3, p4);}

    #define XDEBUG_LAB_LOG_5_HARM( SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5)	\
	    { XDEBUG_LAB_LOG_5(l_f, fmt, p1, p2, p3, p4, p5);\
	    XH_Print(SendtoLogTool,module,l_f,fmt, p1, p2, p3, p4, p5);}

    #define XDEBUG_LAB_LOG_6_HARM(SendtoLogTool,module, l_f, fmt, p1, p2, p3, p4, p5, p6)	\
	    { XDEBUG_LAB_LOG_6(l_f, fmt, p1, p2, p3, p4, p5, p6);\
	    XH_Print(SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6);}

    #define XDEBUG_LAB_LOG_7_HARM( SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7)	\
	    { XDEBUG_LAB_LOG_7(l_f, fmt, p1, p2, p3, p4, p5, p6, p7);\
	    XH_Print(SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7);}

    #define XDEBUG_LAB_LOG_8_HARM( SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8)	\
	    { XDEBUG_LAB_LOG_8(l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8);\
	    XH_Print(SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8);}

    #define XDEBUG_LAB_LOG_9_HARM( SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9)	 \
	    { XDEBUG_LAB_LOG_9(l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9);\
	    XH_Print(SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9);}

    #define XDEBUG_LAB_LOG_10_HARM( SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10)	\
	    { XDEBUG_LAB_LOG_10(l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10);\
	    XH_Print(SendtoLogTool,module,l_f, fmt, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10);}
#endif
/*****************************************************************************\
  \Globals functions
\*****************************************************************************/

#endif // _XHDEBUG_H_

