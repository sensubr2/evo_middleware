/*****************************************************************************
*  Copyright (c) 1997-2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Browser header file
*  File Name           :  browser.h
*  Author              :  Steve Taylor
*  Originated          :  Peter Rogers
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.101.1.0  $$Author:   nishanthcv  $$Date:   Jan 09 2007 22:35:40  $
*
******************************************************************************/

#ifndef _BROWSER_H
#define _BROWSER_H

#include "frame.h"
#ifdef OUTPUT_DEBUG_INFO
extern void DEBUG_OutputDebugString(char *fmt, ...);
#endif

#ifdef REPORT_WARNINGS
extern void Browser_ReportWarning(char *fmt, ...);
extern void Browser_ReportMemStats(void);
#endif

#ifdef OUTPUT_PROFILE_TIMING
extern void DEBUG_OutputProfileTiming(char *szDesc);
#endif

#ifdef MHDK_STBS
	#define OUTPUT_DEBUG_INFO
#endif

#ifdef OUTPUT_DEBUG_INFO
size_t BROWSER_getMemCount(void);
size_t BROWSER_getMemAlloc(void);
size_t BROWSER_getMemHigh(void);
size_t BROWSER_getMemLargest(void);
#endif /* OUTPUT_DEBUG_INFO */

#define START_TAG '<'
#define END_TAG '>'

#define NUM_ELEMENTS(x) (sizeof(x)/sizeof(x[0]))

#define MAX_NAME 73     /* defined by HTML */
#define MAX_ATTR_VAL 1025 /* defined by HTML */

#define MAX_HREF 300 /* should be same as MAX_ATTR_VAL */

#define MAX_OPTION_TEXT  64  /* longest text string for use within a list */

/* EV_MARKER events are used to send events to the browser */
/* MARKER_EXIT_BROWSER will cause the browser to exit and return to the
   previous app in te call chain, if any. Use when the browser naturally
   exits, e.g. no history left for go back operation. */
#define MARKER_EXIT_BROWSER                 (1000)

/* MARKER_EXIT_ALL_INTERACTIVE will cause the browser to exit and force
   any previous iTV engines to be shut down also. Use when control should
   be immediatly returned to the iPG. */
#define MARKER_EXIT_ALL_INTERACTIVE         (1001)

#define MARKER_START_ITV_ENGINE             (1002)

/* MARKER_START_EPG_BOOKING_PROCESS will cause the HTML Engine to trigger
   the EPG booking process. This should cause interactive to shutdown. */
#define MARKER_START_EPG_BOOKING_PROCESS    (1003)

/* MARKER_BOOKING_REMINDER notifies the app that a booking reminder has
   been received. Unlike the other marker events, this won't cause
   interactive to shut down. */
#define MARKER_BOOKING_REMINDER             (1004)

#define INVALID_ERROR_CODE ((USHORT)-1)

#define DEFAULT_BORDER_WIDTH    (2)


typedef enum {
    BROWSER_INACTIVE,   /* 0 */
    BROWSER_ERROR,      /* 1 */
    BROWSER_WORKING,    /* 2 */
    BROWSER_IDLE,       /* 3 */
    BROWSER_ABORTING,   /* 4 */
    BROWSER_WAITING_FOR_HASHFILE    /* 5 */
} BROWSER_STATUS;

typedef enum {
   IA_TEXT, /* Used if this isn't an image */
   IA_TOP,
   IA_MIDDLE,
   IA_BOTTOM,
   IA_LEFT,
   IA_RIGHT
} IMAGE_ALIGN;

/* GLOBAL DATA */

/* Defined in BROWSER.C */
extern USHORT g_TopMargin;
extern USHORT g_BottomMargin;
extern USHORT g_LeftMargin;
extern USHORT g_RightMargin;
extern USHORT g_ActiveScreenHeight;
extern USHORT g_ActiveScreenWidth;
extern USHORT g_AreaXStart;
extern USHORT g_AreaYStart;
extern USHORT g_AreaWidth;
extern USHORT g_AreaHeight;
extern TAG tarea;
extern TAG bg_area;
extern BOOLEAN g_bKeepOriginalStillPlaneImage;

extern BOOLEAN g_bAttemptBrowserExit;
extern BOOLEAN g_bOnExitGoToiPG;

extern UBYTE *g_iTvURL;
extern UBYTE   js_engine_type;
extern UBYTE   js_application_type;
extern UBYTE  *js_appName;

extern UBYTE g_browserHrefBuffer[];

/* Defined in HTMLPARS.C */
extern BOOLEAN display_page_allowed;

/* PUBLIC FUNCTIONS */

/* functions in BROWSER.C */
extern STATUS Browser_Exit(BOOLEAN exitToiPG);
extern void Browser_ReportError(USHORT err_no, UBYTE *description);
extern void Browser_ReportErrorEx(FRAME *frame, USHORT err_no, UBYTE *description, BOOLEAN bExit);
extern void Browser_SetStatus(BROWSER_STATUS newStatus);
extern BROWSER_STATUS Browser_GetStatus(void);
extern STATUS Browser_GetISO639Language(ISO639 *iso639_language);
extern void Browser_ShowHourGlass(BOOLEAN bShow);
extern STATUS Browser_HideHourGlassArea(USHORT x, USHORT y, USHORT width, USHORT height);

#ifdef FEATURE_APPLICATION_SIGNING
extern STATUS Browser_ProcessHashfileStatus(UBYTE *szHomePageURL);
extern STATUS Browser_VerifyFileDatawithHashfile(UBYTE *szURL, UBYTE *file_data, ULONG data_size);
#endif
extern STATUS Browser_LoadApplication(UBYTE *szHomePageURL);

extern BOOLEAN StringsEqualNoCase(const UBYTE *string1, const UBYTE *string2);

/* functions in BREVHNDL.C */
extern STATUS InitBrowserEventHandlers(void);
extern STATUS Browser_HandleKeyPress(ULONG event, ULONG eventMask, void *payload);

/* functions in BMALLOC.C */
extern void *BROWSER_malloc(size_t size);
extern void BROWSER_free(void *memblock);
extern void *BROWSER_realloc(void *memblock, size_t new_size);
extern void Browser_Refresh_SetupOSD(void);
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
extern STATUS BrowserEvent_Exit(void);
#endif

#if defined(REPORT_WARNINGS) && defined(OUTPUT_DEBUG_INFO)
extern UBYTE *BROWSER_DumpBROWSERMemStats(void);
#endif

#ifdef FEATURE_OVERLAY_APP
BOOLEAN Browser_IsOverlayApplication(void);
void Browser_SetOverlayApplicationCallbacks(void);
#endif

/* Gets the Browser application Engine alarm client handle  */
ULONG Browser_GetAlarmClientHandle(void);


#endif /* _BROWSER_H */




