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
*  Task/Module Name    :  Start/Finish Browsing
*  File Name           :  browser.c
*  Author              :  Steve Taylor
*
*  Description         :  This module implements the Browser interface
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.188.1.2  $$Author:   sujayb  $$Date:   Mar 14 2007 20:40:22  $
*
******************************************************************************/

#include "brow_cfg.h"

#include <string.h>
#include <ctype.h> /* for tolower() */


/*  For HTML memory statistics */
#ifdef MHDK_STBS
	#define REPORT_WARNINGS		(1)
#endif


#if defined(OUTPUT_DEBUG_INFO) || defined(REPORT_WARNINGS)
#include <stdio.h> /* for sprintf */
#include <stdarg.h> /* for va_start etc. */
#endif

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "apiscrmn.h"
#include "apigui.h"
#include "apigfx.h"
#include "apiofs.h"
#if defined(OUTPUT_PROFILE_TIMING) && defined(_WINDOWS) && defined(_DEBUG)
#include "apirtc.h"
#endif
#include "apiinit.h"
#include "api_ieng.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "apievent.h"
#include "appmgrevent.h"

#include "jsapi.h"
#include "brow_lib.h"
#include "contobj.h"
#include "frame.h"
#include "browser.h"
#include "timer.h"
#include "bpalette.h"
#include "bg_image.h"
#include "page.h"
#include "history.h"
#include "htmltag.h"
#include "css.h"
#include "actobj.h"
#ifdef FORMS_INCLUDED
#include "form.h"
#endif
#include "table.h"
#include "trigger.h"
#include "image.h"
#include "iframe.h"
#include "video.h"
#include "charset.h"
#include "hourglas.h"
#include "htmlpars.h"

#include "javascr.h"
#include "graphobj.h"
#include "jssienq.h"
#include "appams.h"
#include "apigui32.h"
#include "davinciapi.h"
#include "api_dvci.h"

#if API >= 40
#include "apihdtv.h"
#endif

#if defined(_DEBUG) && defined(_WINDOWS)
extern void DisplayErrorMessageBox(char*, char*);
#endif

#ifdef REPORT_WARNINGS
/* Defined in SMALLOC.C in jscript.lib */
extern UBYTE *JAVASCRIPT_DumpJAVASCRIPTMemStats(void);
#endif /* REPORT_WARNINGS */

#ifdef _WINDOWS
/* if _DEBUG is defined, then the application can output debug strings to the output window
   with the OutputDebugString function.
   NB: The function is explicitly imported as including the windows header file causes problems
*/
#define OutputDebugString(x) OutputDebugStringA(x)
extern void __stdcall OutputDebugStringA(const char *lpOutputString);

/* The Windows simulator also provides an error output window (used for warning as well here) */
extern void PrintErrorLine(const char*);
#endif /* _WINDOWS */

#ifdef REPORT_WARNINGS
extern void InteractiveSendRs232Info(UBYTE *debug_str);
#endif

#ifdef FEATURE_OVERLAY_APP
extern STATUS JSAppMgr_HandleOverlayApplStateChange(ULONG state);
extern STATUS JSAppMgr_HandleOverlayAppMessage(APPMGR_APP_MESSAGE_DATA* message);
#endif

/* Global Data */
USHORT g_TopMargin=0;
USHORT g_BottomMargin=0;
USHORT g_LeftMargin=0;
USHORT g_RightMargin=0;
USHORT g_ActiveScreenHeight=0;
USHORT g_ActiveScreenWidth=0;
USHORT g_AreaXStart=0;
USHORT g_AreaYStart=0;
USHORT g_AreaWidth=0;
USHORT g_AreaHeight=0;
TAG bg_area=NULL;
TAG tarea=NULL;

BOOLEAN g_bKeepOriginalStillPlaneImage = FALSE;

BOOLEAN g_bAttemptBrowserExit = FALSE;
BOOLEAN g_bOnExitGoToiPG = FALSE;

UBYTE   *g_iTvURL = NULL;
UBYTE js_engine_type 		= APPMGR_ENGINE_TYPE_LEGACY;
UBYTE js_application_type 	= APPMGR_CONTENT_TYPE_UNKNOWN;
UBYTE *js_appName 			= NULL;

/* Buffer for temporary storage of URI strings */
UBYTE g_browserHrefBuffer[MAX_HREF + 1];

/* Browser register itself with App manager & client handle is identification. */
static ULONG f_browser_alarm_client_handle;

/* Local Data */
static BROWSER_STATUS f_BrowserStatus=BROWSER_INACTIVE;

static USHORT f_BrowserErrorState = ERROR_NONE;
static APP_TAG fBrowserAppTag;

#ifdef FEATURE_OVERLAY_APP
static BOOLEAN f_is_overlay_application = FALSE;
#endif /* FEATURE_OVERLAY_APP */

/* Flag for keeping same iframe when iApp starts */
BOOLEAN gKeepIFrameOnAppStart = FALSE;

/* Whether one iApp is launched from within another iApp */
BOOLEAN gLaunchingIAppFromWithinIApp = FALSE;

/* Local function prototypes */
static void Browser_SetupOSD(BOOLEAN forceKeepIFrame);
#ifdef FEATURE_OVERLAY_APP
static STATUS Browser_AppMgr_OverlayStateChange(APPMGR_APPLICATION_HANDLE app_handle, APPMGR_APP_STATE previousState, APPMGR_APP_STATE new_state);
static STATUS Browser_AppMgr_Message_Notification(APPMGR_APP_MESSAGE_DATA *message_data);
#endif /* FEATURE_OVERLAY_APP */

static STATUS BrowserEvent_AlarmCall(void);

static APPMGR_CALLBACK_ENTRY APPMGRBrowserInterfaces[]={
    {APPMGR_CB_BOOK_SIGNALITVREMINDER,  BrowserBooking_HandleBookingReminderSignal},
    {APPMGR_CB_TERMINATOR,              NULL}};

/*****************************************************************************
*
* Function Name :   Browser_Initialise
* Description   :   Initialise the Browser (call on Application Startup)
*
*
* Parameters    :   None
* Changes       :
* Returns       :   STATUS - if not OK, then the browser failed to initialise
*
*****************************************************************************/
STATUS Browser_Initialise(void)
{
    STATUS status=OK;

    f_BrowserErrorState = ERROR_NONE;

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("Browser_Initialise()\n");
#endif

#ifdef REPORT_WARNINGS
    Browser_ReportWarning("Welcome to the NDS HTML Engine (version %s)\n", Browser_GetVersion());
#endif

#ifdef COOKIES_SUPPORTED
    /* Initialise Cookies file */
    APIInitCookies();
#endif

#ifdef CSS_SUPPORTED
    /* Initialise CSS style index */
    InitCssStyleIndex();
#endif

    /* register the internal text modifier for UTF-8 to Unicode */
    APPMGRRegisterTextModifierFn(CHARSET_UNICODE, FALSE, ConvertUTF8ToUCS2);

    return(status);
}


/*****************************************************************************
*
* Function Name :   Browser_Shutdown
* Description   :   Called to shutdown the Browser
*
* Parameters    :   None
*
* Changes       :
* Returns       :   STATUS - if not OK, then the browser failed to shutdown
*
*****************************************************************************/
STATUS Browser_Shutdown(void)
{
    STATUS status = OK;

    History_ClearBuffer();
    APIClearCookies();

    return status;
}

/*****************************************************************************
*
* Function Name :   Browser_Show
* Description   :   Called to show the Browser
*                   If area_tag is of type FG_AND_BG_PAGE, then Anim GIFs will work etc.
*
* Parameters    :   szHomePageURL:              Start/Homepage URL
*                   area tag:                   Screen area tag
*                   offscreen_area tag:         Offscreen area tag (for anim GIFs, or NULL)
*                   ExitCallbackFunction:       Exit Callback function (or NULL) - called when the browser wants to exit
*                                               Exit Callback function must return OK if it handles the callback - ERROR otherwise
*                   protect_still_plane         If set the browser must not load new backgound images onto the still plane
*                   video_shown                 Whether video is currently being shown (i.e. not hidden)
* Changes       :
* Returns       :   STATUS - if not OK, then the browser failed to show
*
*****************************************************************************/
STATUS Browser_Show(UBYTE *szHomePageURL,
                         TAG area_tag,
                         TAG offscreen_area_tag,
                         STATUS (*ExitCallbackFunction)(void),
                         BOOLEAN protect_still_plane,
                         BOOLEAN video_shown)
{
    STATUS status;
    BOOLEAN appTransitionLoggingEnabled = FALSE;
    UBYTE  userAgentBuff[MAX_USERAGENT_BUFFERSIZE];
    UBYTE  *userAgentCommentBuff[MAX_USERAGENT_COMMENTS] = {NULL};
    USHORT number_of_useragentComments = 0;
    USHORT  current_dispResln = 0;
    COLOUR_DEPTH colour_depth;
    /* The below array should be in sync with enum defined for COLOUR_DEPTH*/
    UBYTE *ColourDepthString[] = {(UBYTE *)"OSD: 2", (UBYTE *)"OSD: 4", (UBYTE *)"OSD: 8", (UBYTE *)"",
                                  (UBYTE *)"OSD: 16", (UBYTE *)"", (UBYTE *)"", (UBYTE *)"",
                                  (UBYTE *)"OSD: 24", (UBYTE *)"", (UBYTE *)"", (UBYTE *)"",
                                  (UBYTE *)"", (UBYTE *)"", (UBYTE *)"", (UBYTE *)"", (UBYTE *)"OSD: 32"};
#ifdef FEATURE_LEGACY_HTMLENGINE_WITH_CMAF_2_0
    ULONG config_data = 0;
    STATUS rc;
    APPMGR_VIDEO_PLANE_CONTROL_DATA control_info;
    APPMGR_APP_TYPE app_type = 0;
    
    /* Inform the Core that subtitles are being enabled/disabled */
    rc = APISetCoreConfigParam(ENABLE_INTERACTIVE_APPS_SUBTITLES,
                                (TAG)config_data);    
    if (rc == OK)
    {
        APPMGRInvokeOperation(APPMGR_CB_SET_SUBTITLE_ENABLE_STATE, (void*)&config_data);
    }
    
    control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_GET_VIDEO_WINDOW_ENABLE_STATUS;
    if (APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info) == OK)
    {
        control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_ENABLE_INPUT_OUTPUT_WINDOW;
        control_info.control_param.enable_IO_window_info.output_win_enable = FALSE;
        rc = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);
    }
    
    control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_GET_ENABLE_STATUS;
    APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);
    APPMGRSetInteractiveRunningStatus(TRUE);
    
    /* set app type */
    app_type = APPMGR_APP_TYPE_ITV;
    APPMGRInvokeOperation(APPMGR_CB_SET_APP_TYPE, &app_type);

#endif /* FEATURE_LEGACY_HTMLENGINE_WITH_CMAF_2_0 */

    APIDavinci_GetColourDepth(&colour_depth);
    userAgentCommentBuff[number_of_useragentComments++] = ColourDepthString[colour_depth];

#if API>=40
    APIDavinci_GetInputResolution(&current_dispResln);
    switch(current_dispResln)
    {
        case DR_1280X720P:
        case DR_1920X1080I:
            userAgentCommentBuff[number_of_useragentComments++] = (UBYTE *)"HD";
            break;
        default:
            userAgentCommentBuff[number_of_useragentComments++] = (UBYTE *)"SD";
            break;
    }
#else
    userAgentCommentBuff[number_of_useragentComments++] = (UBYTE *)"SD";
#endif

    APICreateUserAgentString(userAgentBuff, (const UBYTE*)"NDS Browser", (const UBYTE*)Browser_GetVersion(), userAgentCommentBuff, number_of_useragentComments);
    APIOfsConfigUserAgent(userAgentBuff);

    /* Configuring DV3 to support old transparency handling for PNGs - Nishanth */
    APIConfigureGraphics(DAVINCI_FEATURE_HTMLENGINE_PNG_TRANSPARENCY);

    /** CQ#115621 FIX START **/
    if(BROWSER_INACTIVE != Browser_GetStatus())
    {
        /*
          Browser is not in startup state it should be bring to this state.
          Reset all settings for the current status of the browser.
          As there is no hide complete prior to start/show.
        */
      Browser_Hide();
    }
    /** FIX END **/

    /* Update the Tags for refreshing */
    tarea = area_tag;
    bg_area = offscreen_area_tag;


#if defined(HD_GRAPHICS)
#ifdef FEATURE_OVERLAY_APP
    /* Do not recreate the OSD in case of Overlay Application */
    if (Browser_IsOverlayApplication() == FALSE)
#endif /* FEATURE_OVERLAY_APP */
    {
        USHORT  cur_dispResln = 0;
        DEF_LINE_STD defLineStd = 0;

        /* Recreating the OSD in SD mode at startup.
                    Change in the resolution would be app's responsibility */
        APIDavinci_GetInputResolution(&cur_dispResln);

#ifdef OUTPUT_DEBUG_INFO
        DEBUG_OutputDebugString("Browser_Show -> APIDavinci_GetInputResolution defLineStd: %d, cur_dispResln: %d, 0x%x, 0x%x \n",
                        defLineStd, cur_dispResln, tarea, bg_area);
#endif
        /* If not SD, recreate in SD */
        if(cur_dispResln != DR_720X576P && cur_dispResln != DR_720X480P)
        {
            APIGetDefLineStandard(&defLineStd);
            cur_dispResln = ((defLineStd==dls_625_line)?DR_720X576P:DR_720X480P);
            status = APPMGRRecreateOsd(cur_dispResln, &tarea, &bg_area);
#ifdef OUTPUT_DEBUG_INFO
            DEBUG_OutputDebugString("Browser_Show -> Called APPMGRRecreateOsd defLineStd: %d, cur_dispResln: %d, 0x%x, 0x%x \n",
                        defLineStd, cur_dispResln, tarea, bg_area);
#endif
            if(status != OK)
            {
                #ifdef REPORT_WARNINGS
                    Browser_ReportWarning(" Browser_Show -> APPMGRRecreateOsd Failed. \n");
                #endif
            }
        }

        /*  Refresh the osd screen */
        if(tarea && bg_area)
        {
            APIClearArea(tarea, 0);
            APIClearArea(bg_area, 0);
            APIShowArea(tarea, TRUE);
        }
    }
#endif

    APPMGRRegisterCallbacks(APPMGRBrowserInterfaces);

    /* Register with App Manager as a client */
    APPMGRRegisterForAlarmEvent(fBrowserAppTag, BrowserEvent_AlarmCall,&f_browser_alarm_client_handle);
        
#ifdef FEATURE_OVERLAY_APP
    if (Browser_IsOverlayApplication() == TRUE)
    {
        /* Set the Overlay Application State Change Callback in the AppManager */
        APPMGRRegisterApplicationStateChangeHandler(fBrowserAppTag, (APPENG_STATE_CHANGE_HANDLER)Browser_AppMgr_OverlayStateChange);
		APPMGRRegisterApplicationMessageHandler(fBrowserAppTag, (APPENG_MESSAGE_NOTIFY_HANDLER)Browser_AppMgr_Message_Notification);
    }
#endif /* FEATURE_OVERLAY_APP */


#ifdef SUBTITLE_FINGERPRINT_SUPPORTED
    InitGraphicObjects();
#endif
    APPAMS_IsTransitionLoggingEnabled(&appTransitionLoggingEnabled);
 if(appTransitionLoggingEnabled)
 {
    /* Signal to the AMS engine that we are starting up as the result of
    receiving a start URL trigger */
        APPAMS_SignalApplicationStart();
 }

    g_bKeepOriginalStillPlaneImage = protect_still_plane;

    if (szHomePageURL != NULL)
    {
        History_ClearBuffer();
    }

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("Browser_Show(%s, 0x%x, 0x%x, 0x%x, %s)\n", (szHomePageURL ? (char *)szHomePageURL : "NULL"), tarea, bg_area, ExitCallbackFunction, (protect_still_plane ? "true" : "false"));
#endif

    f_BrowserErrorState = ERROR_NONE;

    status = InitBrowserEventHandlers();

    IFrame_Init();


    /* When setting up OSD, keep same iframe when iApp launched but not when it is launched from another iApp.
       That means when iApp launched from EPG keep same back-ground iframe */
       /*ULive00493229*/
#ifdef RETAIN_STILLPLANE_STATUS_ON_BROWSER_START
/*Donot disable stillplane on Browser startup if RETAIN_STILLPLANE_STATUS_ON_BROWSER_START is enabled*/
    Browser_SetupOSD(TRUE);
#else
    Browser_SetupOSD((BOOLEAN)(gKeepIFrameOnAppStart && !gLaunchingIAppFromWithinIApp));
#endif

    Video_Initialise(video_shown);

    status |= SetupPalette();

#if defined (WIN32)
    {
        extern STATUS SetDefaultPaletteExternally();
        STATUS Retstatus = 0 ;
        Retstatus = SetDefaultPaletteExternally();
        if(Retstatus != OK)
        {
        #ifdef REPORT_WARNINGS
              Browser_ReportWarning(" DefaultPaletteExternally Setting Failed. \n");
        #endif
        }
    }
#endif

    SetDefaultTruecolours();

    status |= SetHomePage(szHomePageURL ? szHomePageURL : (UBYTE *)DEFAULT_HOME_PAGE);

    status |= SetupHtmlStyleStack();

    status |= SetupHtmlParser();

#ifdef FEATURE_APPLICATION_SIGNING
    status |= Browser_ProcessHashfileStatus(szHomePageURL);
#endif /*FEATURE_APPLICATION_SIGNING*/

    if (status==OK)
    {
        status = Browser_LoadApplication(szHomePageURL);

    }
    else
    {
#ifdef OUTPUT_DEBUG_INFO
        DEBUG_OutputDebugString("ERROR: Browser_Show: status=%u\n", status);
#endif
        Browser_ReportError(ERROR_UNKNOWN, (UBYTE *)"Browser_Show failed\n");
    }

    return(status);
}

/*****************************************************************************
*
* Function Name :   Browser_Hide
* Description   :   Called to hide the Browser
*
*
* Parameters    :   None
* Changes       :
* Returns       :   STATUS - if not OK, then the browser failed to hide
*
*****************************************************************************/
STATUS Browser_Hide(void)
{
  USHORT ams_error;
  BOOLEAN appTransitionLoggingEnabled = FALSE;
  APPMGR_APP_ERROR_CODE_PARAMS errorCodeParams= {0};

#ifdef FEATURE_LEGACY_HTMLENGINE_WITH_CMAF_2_0
    USHORT			  display_resolution = 0;
    APPMGR_VIDEO_PLANE_CONTROL_DATA control_info;
    STATUS status = ERROR;
#endif /* FEATURE_LEGACY_HTMLENGINE_WITH_CMAF_2_0 */

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("Browser_Hide()\n");
#endif
    APPAMS_IsTransitionLoggingEnabled(&appTransitionLoggingEnabled);
    if(appTransitionLoggingEnabled)
    {
    /* Signal to the AMS engine that we are shutting down any currently
       running application */
      ams_error = f_BrowserErrorState;
      errorCodeParams.appHandle = 0;
      errorCodeParams.errorCode = &ams_error;
      Browser_AppMgr_ErrorCode(0, &errorCodeParams);      
      APPAMS_SignalShutdown(ams_error);
    }

    /* WG 30/07/2001 Defect Fix 3470 (DBS) */
    /* NOTE: Do NOT attempt to show full screen video when the
             Browser shuts down.  We must assume the application
             will take care of this. */

    History_ClearBuffer();

    /* Stop rendering the current frameset - notifying JavaScript event handlers */
    AbortPage(FALSE);

    FinishJavaScript();

    FreeHtmlStyleStack();

#ifdef CSS_SUPPORTED
    /* Free all CSS style structures */
    FreeCssStyleInfo();
#endif

    /* Invalidate the last background image we rendered, as it won't be valid when we get shown again */
    BgImage_InvalidateLastBgImage(TRUE);

    Video_Reset();

    f_BrowserStatus=BROWSER_INACTIVE;

#ifdef SUBTITLE_FINGERPRINT_SUPPORTED
    CleanupGraphicObjects();
#endif

    APPMGRCleanupBookingReminders();

#ifdef FEATURE_OVERLAY_APP
    if (Browser_IsOverlayApplication() == TRUE)
    {
        /* Clear the Overlay Application State Change Callback in the AppManager */
        APPMGRRegisterApplicationStateChangeHandler(fBrowserAppTag, NULL);
    }
#endif /* FEATURE_OVERLAY_APP */

#ifdef REPORT_WARNINGS
    Browser_ReportMemStats();
#endif

    /* UnRegister with App Manager as a client */
    APPMGRUnRegisterForAlarmEvent(f_browser_alarm_client_handle);

#ifdef FEATURE_LEGACY_HTMLENGINE_WITH_CMAF_2_0
    /*Set Video Input/Output Window*/
    control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_GET_VIDEO_WINDOW_ENABLE_STATUS;
    if (APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info) == OK)
    {
        control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_ENABLE_INPUT_OUTPUT_WINDOW;
        control_info.control_param.enable_IO_window_info.input_win_enable = FALSE;
        status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);
    }
    if (APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info) == OK)
    {
        control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_ENABLE_INPUT_OUTPUT_WINDOW;
        control_info.control_param.enable_IO_window_info.output_win_enable = FALSE;
        status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);
    }
    /*Change the Resolution back to HD*/
    if(CLIENT_GetBootUpOSDResolution(&display_resolution) == OK)
    {
        if(display_resolution < MAX_DISPLAY_RESOLUTIONS)
        {
            APIDavinci_SetInputResolution(display_resolution);
        }
    }
    /*Enable Video Plane back on exiting iTV*/
    ENGAPISystemEnableVideoPlane(TRUE);
#endif /* FEATURE_LEGACY_HTMLENGINE_WITH_CMAF_2_0 */

    return(OK);
}

/*****************************************************************************
*
* Function Name :   Browser_CanExit
* Description   :   Returns whether the Browser can safely be exited
*                   (This is probably a temp fix until browser shutdown is sorted out)
*
* Parameters    :
* Changes       :
* Returns       :   TRUE if the browser can exit, FALSE otherwise
*
*****************************************************************************/
BOOLEAN Browser_CanExit(void)
{
    BOOLEAN bRet=FALSE;

    if ((g_RenderingIFrameImage) || (f_BrowserStatus==BROWSER_ABORTING))
    {
        /* JamesW, 18/7/01 : Only allow exit from the browser if the I-Frame decoding flag is clear. This
           flasg is set/cleared in the I-Frame rendering code and fixes CQ3249 (it is possible to exit
           the browser when an I-Frame is in the process of being rendered). The exact problem that this
           fixes is that an I-Frame could be requested by the browser and before the I-Frame was rendered,
           the browser is exited. The I-Frame would then be displayed by the iPG. */
        bRet = FALSE;
    }
    else
    {
        bRet = TRUE; /* can exit whilst waiting for objects to load and not currently aborting */
    }

    return (bRet);
}

/*****************************************************************************
*
* Function Name :   Browser_IsIdle
* Description   :   Determine if the Browser is idle, i.e. in a state where it is safe
*                   to stop, accept a new URL, etc.
*
* Parameters    :   None
* Changes       :
* Returns       :   TRUE if the browser is idle, FALSE otherwise
*
*****************************************************************************/
BOOLEAN Browser_IsIdle(void)
{
    BOOLEAN ret = FALSE;
    if ((f_BrowserStatus == BROWSER_INACTIVE) || (f_BrowserStatus == BROWSER_IDLE))
    {
        if (!g_RenderingIFrameImage && !ContentObjectsPending())
        {
            ret = TRUE;
        }
    }
    return ret;
}

/*****************************************************************************
*
* Function Name :   Browser_ReDraw
* Description   :   Called to redraw the Browser screen (e.g. after change of line standard)
*
*
* Parameters    :
*                   area tag:                   Screen area tag
*                   offscreen_area tag:         Offscreen area tag (for anim GIFs, or NULL)
* Changes       :
* Returns       :   STATUS - if not OK, then the browser failed to redraw the screen
*
*****************************************************************************/
STATUS Browser_ReDraw(TAG area_tag, TAG offscreen_area_tag)
{
    UBYTE *szTopFrameSrc=NULL;
    STATUS retstatus = ERROR;
#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("Browser_ReDraw(0x%x, 0x%x)\n", area_tag, offscreen_area_tag);
#endif



    if ( ( Browser_IsIdle() == FALSE ) && ( g_TopFrame == NULL ) )
    {
        /* If browser is busy and I don't yet have a top-frame, we're almost certainly in the
           middle of a refresh and will have a top frame soon - drop this. */

#ifdef REPORT_WARNINGS
        Browser_ReportWarning("Ignoring redraw request, browser is probably allready doing it.\n");
#endif

    } else {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("Reloading screen\n");
#endif



        /* Reset the OSD area information if it has changed */
        if (area_tag != tarea)
        {
            tarea = area_tag;

            Browser_SetupOSD(FALSE);
            SetupPalette();
        }

        bg_area = offscreen_area_tag;

        if (g_TopFrame && g_TopFrame->szSrc && *(g_TopFrame->szSrc))
        {
            szTopFrameSrc = BROWSER_malloc(strlen((char *)g_TopFrame->szSrc)+1);
            if (szTopFrameSrc)
            {
                strcpy((char *)szTopFrameSrc, (char *)g_TopFrame->szSrc);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"Browser_ReDraw: szTopFrameSrc");
            }
        }

        /* Hide the hourglass if it is still showing */
        Browser_ShowHourGlass(FALSE);

        /* Stop rendering the current frameset - without notifying JavaScript event handlers */
        AbortPage(TRUE);

        /* Refresh current frameset */
        /* Note: This won't reflect changed frames in the frameset... */
        if (szTopFrameSrc)
        {
            GoToNewPage(szTopFrameSrc, NULL, (UBYTE *)"_top", FALSE);
            BROWSER_free(szTopFrameSrc);
        }
        else
        {
            GoToHomePage();
        }
        retstatus = OK;
    }
    return(retstatus);
}

/*****************************************************************************
*
* Function Name :   Browser_RegisterFont
* Description   :   Register a font with the browser
*
*
* Parameters    :   font_tag:           Pointer to font_tag (required to unregister the font later)
*                   point_size:         If bitmap font, then pointsize; otherwise zero (scaleable)
*                   font_face_name:     Font name - ignored for Truedoc
*                   bAutoUnregister:    Whether the browser should automatically free font
*                                       resources when all handles to it are freed (e.g. downloaded font)
*                   charset:            Which charset the font best fits (e.g. UTF8 is Unicode)
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS Browser_RegisterFont(TAG *font_tag, UBYTE point_size, CORE_FONT *font,
                               UBYTE *font_face_name, BOOLEAN bAutoUnregister, UBYTE charset)
{
    STATUS status;
#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("Browser_RegisterFont(..., %u, 0x%x [%d], %s, %s, %d)\n", point_size, font,
                                font->font_type, (char *)font_face_name, (bAutoUnregister ? "TRUE" : "FALSE"), charset);
#endif
    switch(font->font_type)
    {
    case TYPE_FFS_FONT:
        status = APPMGRRegisterFont(font,
                                    (UBYTE *)font->font_ptr.ffs_font->ffs,
                                    font->font_ptr.ffs_font->length,
                                    font_face_name,
                                    bAutoUnregister,
                                    charset, /* language charset */
                                    font->char_set, /* visible charset */
                                    point_size,
                                    TYPE_FFS_FONT);
        break;
    case TYPE_SINOTYPE_FONT:
        status = APPMGRRegisterFont(font,
                                    (UBYTE *)font->font_ptr.sino_type_font->sino_type,
                                    0,
                                    font_face_name,
                                    bAutoUnregister,
                                    charset, /* language charset */
                                    font->char_set, /* visible charset */
                                    point_size,
                                    TYPE_SINOTYPE_FONT);
        break;

    case TYPE_PANORAMA_FONT:
        status = APPMGRRegisterFont(font,
                                    (UBYTE *)font->font_ptr.pano_font->font,
                                    0 /* Font size is zero for scalable fonts  font->font_ptr.pano_font->font_size */,
                                    font_face_name,
                                    bAutoUnregister,
                                    charset, /* language charset */
                                    font->char_set, /* visible charset */
                                    point_size,
                                    TYPE_PANORAMA_FONT);
        break;

    default:
        status = APPMGRRegisterFont(font,
                                    (UBYTE *)font->font_ptr.generic_font,
                                    0,
                                    font_face_name,
                                    bAutoUnregister,
                                    charset, /* language charset */
                                    font->char_set, /* visible charset */
                                    point_size,
                                    font->font_type);
        break;
    }
    return status;
}

/*****************************************************************************
*
* Function Name :   Browser_UnregisterFont
* Description   :   Unregister a font with the browser
*
*
* Parameters    :   font_tag: The tag which Browser_RegisterFont returned
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS Browser_UnregisterFont(TAG font_tag)
{
#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("Browser_UnregisterFont(...)\n");
#endif
    /* JamesW : AppMgr integration - this routine is never called by iADK
       or iPG. Wev'e also lost the concept of font tags on registration so
       this routine should be removed. All dynamically created fonts are
       unregistered through APPMGRUnregisterAllDynamicFonts(), normally called on
       iTV engine shutdown */
    return (ERROR);
}

/*****************************************************************************
*
* Function Name :   Browser_RegisterTextModifierFn
* Description   :   Register a text modifier function with the browser
*
* Parameters    :   charset: API character set (e.g. CHARSET_UNICODE)
*                   bPostWordWrap: TRUE = modify after wordwrap, FALSE = modify before wordwrap
*                   ModifyTextBufferFn: function to perform text modification
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS Browser_RegisterTextModifierFn(  UBYTE charset,
                                        BOOLEAN bPostWordWrap,
                                        BROWSER_MODIFY_TEXT_BUFFER_FN ModifyTextBufferFn)
{
    return(APPMGRRegisterTextModifierFn(charset, bPostWordWrap, ModifyTextBufferFn));
}

/*****************************************************************************
*
* Function Name :   Browser_SecondTick
* Description   :   The owner application should call this every second, so
*                   the browser library can service timers and triggers
*                   (if multiple timers are implemented, this becomes obselete)
*
* Parameters    :   Standard event parameters
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS Browser_SecondTick(ULONG event, void *payload)
{
    if (APPMGRIsHourGlassActive() && !ContentObjectsPending() && !g_RenderingIFrameImage)
    {
        Browser_ShowHourGlass(FALSE);
    }
    if (!APPMGRIsHourGlassVisible())
    {
        APPMGRHourGlassSecondTick();
    }
    if (g_bAttemptBrowserExit)
    {
        if (Browser_CanExit())
        {
            /* Try and exit the browser... */
            if (Browser_Exit(g_bOnExitGoToiPG)==OK)
            {
                /* reset the exit flag */
                g_bAttemptBrowserExit = FALSE;
            }
            else
            {
                /* ... but keep trying if it fails? */
                g_bAttemptBrowserExit = TRUE;
            }
        }
        else
        {
            /* Keep trying to exit until the browser can exit */
            g_bAttemptBrowserExit = TRUE;
        }
    }

    return (STATUS_DEFER_DEFAULT);
}

/*****************************************************************************
*
* Function Name :   Browser_HandleTriggerEvent
* Description   :   The owner application should call this on EV_OFS_TRIGGER events
*                   to allow the browser library to add a new trigger.
*
* Parameters    :   Standard event parameters
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS Browser_HandleTriggerEvent(ULONG event, void *payload)
{
    return (Trigger_HandleEvent(event, payload));
}

/*****************************************************************************
*
* Function Name :   Browser_SetupOSD
* Description   :   Setup the OSD for the Browser state
*
* Parameters    :   BOOLEAN :   forceKeepIFrame --- If same iframe need to be used
* Changes       :
* Returns       :
*
*****************************************************************************/
static void Browser_SetupOSD(BOOLEAN forceKeepIFrame)
{
    USHORT x_start, y_start, width=720, height=480;

    if (APIGetAreaPos(tarea, &x_start, &y_start, &width, &height)==OK)
    {
#ifdef FEATURE_OVERLAY_APP
        if (Browser_IsOverlayApplication() == TRUE)
        {
            g_AreaXStart = 0;
            g_AreaYStart = 0;
        }
        else
#endif /* FEATURE_OVERLAY_APP */
        {
            /* Used for absolutely positioning still frames etc. */
            g_AreaXStart = x_start;
            g_AreaYStart = y_start + API_Y_OFFSET;
        }

        /* Used when setting the OSD margins */
        g_AreaWidth  = width;
        g_AreaHeight = height;

        SetupOsdMargins(DEFAULT_TOP_MARGIN, DEFAULT_BOTTOM_MARGIN, DEFAULT_LEFT_MARGIN, DEFAULT_RIGHT_MARGIN);
    }

#ifdef STILLPLANE_SUPPORTED
    /* Temporarily hide the still plane, but not when forceKeepIFrame is true */
    if (!g_bKeepOriginalStillPlaneImage && !forceKeepIFrame)
    {
        APIEnableStillPlane(FALSE);
    }
#endif
}
/*****************************************************************************
*
* Function Name :  Browser_LoadApplication
* Description   :
*
*
* Parameters    :
* Changes       :
* Returns       :   OK if browser exited, ERROR otherwise
*
*****************************************************************************/
STATUS Browser_LoadApplication(UBYTE *szHomePageURL)
{
        STATUS status  = OK;
        /* Request and load application */

        if (szHomePageURL == NULL)
        {
            if (InitialiseJavaScript(JSVERSION_DEFAULT)!=OK)
            {
                Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to initialise JavaScript!");
                status = NOT_OK;
            }
            else
            {
                GoToHomePage();
                History_GoBack();
            }
        }
        else
        {
            if (InitialiseJavaScript(JSVERSION_DEFAULT)!=OK)
            {
                Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to initialise JavaScript!");
                status = NOT_OK;
            }
            else
            {
                GoToHomePage();

                Browser_ShowHourGlass(TRUE);
            }
        }/* end load application */
        return status;
}

#ifdef FEATURE_APPLICATION_SIGNING
/*****************************************************************************
*
* Function Name :  Browser_ProcessHashfileStatus
* Description   :
*
*
* Parameters    :
* Changes       :
* Returns       :   OK if browser exited, ERROR otherwise
*
*****************************************************************************/
STATUS Browser_ProcessHashfileStatus(UBYTE *szHomePageURL)
{
    HASHFILE_STATUS hashfile_status = HASHFILE_NOT_ACQUIRED;
    BOOLEAN hashfile_required = FALSE;
    STATUS status = OK;


    status = APPMGRGetHashfileConfiguration(&hashfile_required);
    if(!hashfile_required)
    {
        return OK;
    }

    status = APIGetHashfileStatus(&hashfile_status);


    if (status == OK )
    {
        switch (hashfile_status)
        {
            case HASHFILE_VALID:
                status = OK;    /* continue to load the application */
            break;

            case HASHFILE_INVALID:  /* exit */
                status = ERROR;
                Browser_SetStatus(BROWSER_ERROR);
            break;

            case HASHFILE_NOT_ACQUIRED:
                if (hashfile_required == FALSE)
                {
                    status = OK;
                }
                else
                {
                    /* shutdown the engine */

                    status = ERROR;
                    Browser_SetStatus(BROWSER_ERROR);

                }
            break;

            case HASHFILE_ACQUISITION_IN_PROGRESS:
                Browser_SetStatus(BROWSER_WAITING_FOR_HASHFILE);
                status = OK;
                break;

            default:
                status = ERROR;
            break;
        }
    }
    return status;
}

/*****************************************************************************
*
* Function Name :   Browser_VerifyFileDatawithHashfile
* Description   :
*
*
* Parameters    :
* Changes       :
* Returns       :   OK if browser exited, ERROR otherwise
*
*****************************************************************************/
/* Now that we have acquired the file data, we need to find a matching file name
 * and check the digest code for the hashfile */
STATUS Browser_VerifyFileDatawithHashfile(UBYTE *szURL, UBYTE *file_data,ULONG data_size)
{
    STATUS    status = OK;
    UBYTE      *file_name = NULL;
    URL_SCHEME_TYPE     url_scheme_type = URL_SCHEME_UNKNOWN;
    /*USHORT    file_name_len = 0;*/
    ULONG      file_len = 0;
    BOOLEAN  hashfile_required = TRUE;
    APPMGRGetHashfileConfiguration(&hashfile_required);

    /* first check if hashfile has been acquired. if yes and valid, then only proceed with this
    * if hashfile is not valid,|| not acquired && required, return a status of OK*/
    status = Browser_ProcessHashfileStatus(szURL);
    if (status == OK && Browser_GetStatus() != BROWSER_WAITING_FOR_HASHFILE && hashfile_required )
    {
        SplitURL(szURL,&url_scheme_type,NULL, NULL, NULL, &file_name, NULL, NULL);
        if ((url_scheme_type != URL_SCHEME_UNKNOWN) && (file_name != NULL))
        {
            /* file_name_len = strlen((void *)file_name);*/
            file_len = data_size;/*strlen((void *)file_data);*/
            status = APIValidateFile(szURL,file_data, file_len);
        }
        else
        {
            status = ERROR;

        }
        BROWSER_free(file_name);


    }
    if (status == OK && Browser_GetStatus() == BROWSER_WAITING_FOR_HASHFILE)
    {
        /* still waiting for hashfile, cannot proceed */
        status = ERROR;
    }
    return status;

}

#endif /*FEATURE_APPLICATION_SIGNING*/

/*****************************************************************************
*
* Function Name :   Browser_Exit
* Description   :   Try and exit the browser (e.g. call the callback exit function)
*
*
* Parameters    :   exitToiPG - should all interactive engines be shut down?
* Changes       :
* Returns       :   OK if browser exited, ERROR otherwise
*
*****************************************************************************/
STATUS Browser_Exit(BOOLEAN exitToiPG)
{
    STATUS status=ERROR;
#ifdef FEATURE_LEGACY_HTMLENGINE_WITH_CMAF_2_0
    USHORT			  display_resolution = 0;
    APPMGR_VIDEO_PLANE_CONTROL_DATA control_info;
#endif /* FEATURE_LEGACY_HTMLENGINE_WITH_CMAF_2_0 */

    History_ClearBuffer();

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("Browser_Exit: Exiting browser . state = %d\n",f_BrowserStatus);
#endif

#ifdef REPORT_WARNINGS
        Browser_ReportWarning("Browser_Exit: Exiting browser . state = %d\n",f_BrowserStatus);
#endif
    
#ifdef FEATURE_OVERLAY_APP
        if (Browser_IsOverlayApplication() == TRUE)
        {
            /* Will be called in case browser is exiting on error */
            status = APPMGRExitOverlayApplication();
        }
        else
#endif /* FEATURE_OVERLAY_APP */
        {
            /* Finish the browser. Let App manager decide if other apps in the chain
               need to be started or simply shut everything down and return to the iPG
               based on the exitToiPG flag. */
            status = APPMGRApplicationFinished(exitToiPG);
        }

#ifdef FEATURE_LEGACY_HTMLENGINE_WITH_CMAF_2_0
    /*Set Video Input/Output Window*/
    control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_GET_VIDEO_WINDOW_ENABLE_STATUS;
    if (APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info) == OK)
    {
        control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_ENABLE_INPUT_OUTPUT_WINDOW;
        control_info.control_param.enable_IO_window_info.input_win_enable = FALSE;
        status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);
    }
    if (APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info) == OK)
    {
        control_info.control_type = APPMGR_VIDEO_PLANE_CONTROL_TYPE_ENABLE_INPUT_OUTPUT_WINDOW;
        control_info.control_param.enable_IO_window_info.output_win_enable = FALSE;
        status = APPMGRInvokeOperation(APPMGR_CB_CONTROL_VIDEO_PLANE, (void*) &control_info);
    }
    /*Change the Resolution back to HD*/
    if(CLIENT_GetBootUpOSDResolution(&display_resolution) == OK)
    {
        if(display_resolution < MAX_DISPLAY_RESOLUTIONS)
        {
            APIDavinci_SetInputResolution(display_resolution);
        }
    }
    /*Enable Video Plane back on exiting iTV*/
    ENGAPISystemEnableVideoPlane(TRUE);
#endif /* FEATURE_LEGACY_HTMLENGINE_WITH_CMAF_2_0 */

    return(status);
}

/*****************************************************************************
*
* Function Name :   Browser_ReportError
* Description   :
*
*
* Parameters    :   err_no:         Browser error number
*                   description:    Error description
* Changes       :
* Returns       :
*
*****************************************************************************/
void Browser_ReportError(USHORT err_no, UBYTE *description)
{
    /* Get the current frame */
    FRAME *frame = GetCurrentFrame();

    /* Call the extended error reporter */
    Browser_ReportErrorEx(frame, err_no, description, TRUE);
}

/*****************************************************************************
*
* Function Name : Browser_ReportErrorEx
* Description   : Extended error reporter
*
* Arguments     : IN: frame       - Pointer to the frame where the error
*                                   occurred
*                 IN: err_no      - Error number
*                 IN: description - Pointer to an error description string
*                 IN: bExit       - Boolean flag that indicates whether we
*                                   should shutdown if the error is not
*                                   handled
* Modifies      :
* Returns       :
*
*****************************************************************************/
void Browser_ReportErrorEx(FRAME *frame, USHORT err_no, UBYTE *description, BOOLEAN bExit)
{
    static USHORT last_err_no = INVALID_ERROR_CODE;

    if (err_no == INVALID_ERROR_CODE)
    {
        err_no = last_err_no;
    }
    else
    {
        last_err_no = err_no;
    }

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("BROWSER ERROR(%d) : %s\n", err_no, (char *)description);
#endif
#ifdef REPORT_WARNINGS
    Browser_ReportWarning("ERROR(%d) : %s\n", err_no, (char *)description);
#endif

    /* Not currently handling an error */
    if (Browser_GetStatus()!=BROWSER_ERROR)
    {
        /* WG - CQ4968.  Any JavaScript errors that are reported to this
           routine will be fatal e.g. out of memory.  Therefore DO NOT
           attempt to call the JS error handler for these errors. */
        if (err_no != ERROR_JAVASCRIPT)
        {
            if (frame != NULL)
            {
                /* Can this error be handled with a JS error handler */
                if (JavaScriptHandleError(frame, err_no, description, frame->szSrc, 0))
                {
                    /* Don't exit the browser */
                    bExit = FALSE;

                    /* Set the browser status to idle so that any queued page requests
                       can be processed i.e. such requests would exist if the JS error
                       handler set the location property of a frame's window object */
                    Browser_SetStatus(BROWSER_IDLE);
                }
            }
        }
        /* Otherwise handle the error as usual */
    }

    if (bExit)
    {
        f_BrowserErrorState = err_no;
        Browser_SetStatus(BROWSER_ERROR);
        /* try and exit the browser - there might be a calling application to go to */
        APISetMarkerEvent(MARKER_EXIT_ALL_INTERACTIVE);
    }
}

/*****************************************************************************
*
* Function Name :   Browser_ReportWarning
* Description   :
*
*
* Parameters    :   fmt, ... : sprintf style parameters
*
* Changes       :
* Returns       :
*
*****************************************************************************/
#ifdef REPORT_WARNINGS
void Browser_ReportWarning(char *fmt, ...)
{
    static char buffer[2048];
    va_list args;

    va_start(args, fmt);

    sprintf(buffer, "HTML Engine: ");

    vsprintf((char *)(buffer+strlen((void *)buffer)), fmt, args);

#ifdef _WINDOWS
    OutputDebugString(buffer);
    PrintErrorLine(buffer);
#else
    InteractiveSendRs232Info((UBYTE *)buffer);
#endif

    va_end(args);
}
#endif /* REPORT_WARNINGS */

#ifdef REPORT_WARNINGS
void Browser_ReportMemStats(void)
{
#ifdef OUTPUT_DEBUG_INFO
    Browser_ReportWarning("%s",BROWSER_DumpBROWSERMemStats());

    Browser_ReportWarning("%s",JAVASCRIPT_DumpJAVASCRIPTMemStats());
#endif /* OUTPUT_DEBUG_INFO */
}
#endif /* REPORT_WARNINGS */

#ifdef OUTPUT_PROFILE_TIMING
void DEBUG_OutputProfileTiming(char *szDesc)
{
#ifdef OUTPUT_DEBUG_INFO
    ULONG osticks;

    APIGetOSTime(&osticks);

    DEBUG_OutputDebugString("PROFILE_TIMING: %ld %s\n", osticks, szDesc);
#endif
}
#endif

/*****************************************************************************
*
* Function Name :   Browser_SetStatus
* Description   :   Sets the current status of the browser
*
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
void Browser_SetStatus(BROWSER_STATUS newStatus)
{
    f_BrowserStatus=newStatus;

#if defined(OUTPUT_DEBUG_INFO) && defined(OUTPUT_STATE_INFO)
    switch(f_BrowserStatus)
    {
        case BROWSER_INACTIVE:
            DEBUG_OutputDebugString("** STATUS = BROWSER_INACTIVE\n");
            break;
        case BROWSER_ERROR:
            DEBUG_OutputDebugString("** STATUS = BROWSER_ERROR\n");
            break;
        case BROWSER_IDLE:
            DEBUG_OutputDebugString("** STATUS = BROWSER_IDLE\n");
            break;
        case BROWSER_WORKING:
            DEBUG_OutputDebugString("** STATUS = BROWSER_WORKING\n");
            break;
        case BROWSER_ABORTING:
            DEBUG_OutputDebugString("** STATUS = BROWSER_ABORTING\n");
            break;
    }
    if (g_RenderingIFrameImage)
    {
        DEBUG_OutputDebugString("** g_RenderingIFrameImage == TRUE\n");
    }
    if (ContentObjectsPending()==TRUE)
    {
        DEBUG_OutputDebugString("** ContentObjectsPending() == TRUE\n");
    }
#endif /* OUTPUT_DEBUG_INFO && OUTPUT_STATE_INFO */

    if ((f_BrowserStatus == BROWSER_IDLE) && !g_RenderingIFrameImage && !ContentObjectsPending())
    {
        GoToNextQueuedPageRequest();
    }
}

/*****************************************************************************
*
* Function Name :   Browser_GetStatus
* Description   :   Gets the current status of the browser
*
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
BROWSER_STATUS Browser_GetStatus(void)
{
    return f_BrowserStatus;
}

/*****************************************************************************
*
* Function Name :   Browser_SetISO639Language
* Description   :   The owner application should call this to inform the Browser which
*                   ISO639 language code describes the current application language (e.g. "eng", "chi")
*                   The default is English.
*
* Parameters    :   Pointer to ISO639 language struct
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS Browser_SetISO639Language(ISO639 *iso639_language)
{
    STATUS status;
    status = APPMGRSetISO639Language (iso639_language);
    return(status);
}

/*****************************************************************************
*
* Function Name :   Browser_GetISO639Language
* Description   :   The owner application should call this to retrieve from the Browser which
*                   ISO639 language code describes the current application language (e.g. "eng", "chi")
*                   The default is English.
*
* Parameters    :   Pointer to ISO639 language struct
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS Browser_GetISO639Language(ISO639 *iso639_language)
{
    STATUS status;
    status = APPMGRGetISO639Language (iso639_language);
    return(status);
}

/*****************************************************************************
*
* Function Name :   Browser_ConfigureHourGlass
* Description   :   Configure (or disable) the hourglass loading indicator.
*                   ======================= NOTE ========================
*                   This is a legacy interface and should not be used for new applications.
*                   Use APPMGRConfigureHourGlass() instead. The pointer to the bitmap must be static,
*                   i.e. the EPG will never change or free the memory.
*
* Parameters    :   num_secs_before_show:       Number of seconds to wait during loading before showing hourglass
*                   pbmHourGlass:               Hourglass bitmap image (or NULL to use default hour glass)
*                   x_pos:                      X coordinate of top-left of displayed hourglass
*                   y_pos:                      Y coordinate of top-left of displayed hourglass
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS Browser_ConfigureHourGlass (UBYTE num_secs_before_show,
                                   const UBYTE *pubHourGlassBitmap,
                                   USHORT x_pos,
                                   USHORT y_pos)
{
    /* Any external users of the browser library (such as the iPG) that set an hour
       glass should be considered to be setting the default hour glass and the hour
       glass is static, i.e. should not be copied by AppMgr */
    return APPMGRConfigureHourGlass ((UBYTE *)pubHourGlassBitmap,
                                           0,
                                           num_secs_before_show,
                                           x_pos, y_pos, TRUE, FALSE);
}

#ifdef OUTPUT_DEBUG_INFO
void DEBUG_OutputDebugString(char *fmt, ...)
{
#if defined(_WINDOWS) || defined(_ICC) || defined (ITV_CA_DEBUG)
    static char buffer[2048];
    va_list args;

    va_start(args, fmt);

    vsprintf(buffer, fmt, args);

#ifdef ITV_CA_DEBUG
    CaDebugPrintLine((unsigned char *)buffer);
#elif _WINDOWS
    OutputDebugString(buffer);
#else
    InteractiveSendRs232Info((UBYTE *)buffer);
#endif

    va_end(args);
#endif /* _WINDOWS || _ICC */
}
#endif /* OUTPUT_DEBUG_INFO */

/* This is a bit like stricmp (which isn't supported by the embedded compilers...) */
BOOLEAN StringsEqualNoCase(const UBYTE *string1, const UBYTE *string2)
{
    while (*string1 && *string2 && (tolower(*(string1++)) == tolower((*string2++))))
        ; /* loop until NULL char or chars don't compare */

    return ((!(*string1) && !(*string2)) ? TRUE : FALSE);
}

#ifdef ATVEF_TRIGGERS_SUPPORTED
/*****************************************************************************
*
* Function Name : Browser_GetATVEFStartupURL
* Description   : Called when the Browser is hidden and an ATVEF trigger is
*                 received.  Determinies whether the Browser needs to be
*                 started with the URL associated with the trigger.  If so,
*                 the URL and any expiry date that applies to the trigger
*                 will be passed back to the caller.
*
* Parameters    : payload    - ATVEF trigger payload (PL_OFS_ATVEF_TRIGGER)
*                 urlBuffer  - buffer to store URL
*                 bufferSize - size of buffer
*                 expiry     - pointer to NDS_TIME structure to store any
*                              expiry date
* Changes       :
* Returns       : STATUS - OK if the Browser should be started with the URL
*                          provided; ERROR otherwise
*
*****************************************************************************/
STATUS Browser_GetATVEFStartupURL(void *payload, UBYTE *buffer, USHORT bufferSize,
                                  NDS_TIME *expiry)
{
    STATUS status = ERROR;
    PL_OFS_ATVEF_TRIGGER *trigger = (PL_OFS_ATVEF_TRIGGER *)payload;

    /* Stores the trigger text to be parsed */
    UBYTE *szTriggerText = NULL;

    /* Trigger attribute values */
    UBYTE *szUrl = NULL;
    UBYTE *szName = NULL;

    /* Need a valid payload, buffer and expiry structure */
    if (trigger && trigger->payload_len && buffer && (bufferSize > 0) && expiry)
    {
        /* Allocate memory to store trigger text */
        szTriggerText = BROWSER_malloc(trigger->payload_len);

        if (szTriggerText)
        {
            /* Read the trigger text */
            if (APIOfsReadAtvefTriggerPayload(trigger->tag, szTriggerText, trigger->payload_len) == OK)
            {
                /* Parse the trigger text */
                if (ParseATVEFTrigger(szTriggerText, &szUrl, &szName, NULL,
                    expiry) == OK)
                {
                    /* The Browser should only be started if the trigger
                       included a URL and a name */
                    if (szUrl && *szUrl && szName && *szName)
                    {
                        /* Copy the URL into the buffer provided */
                        if (strlen((char *)szUrl) < bufferSize)
                        {
                            strcpy((char *)buffer, (char *)szUrl);
                            status = OK;
                        }
#ifdef REPORT_WARNINGS
                        else
                        {
                            Browser_ReportWarning("Unable to get startup URL from ATVEF trigger.  Text buffer too small.\n");
                        }
#endif
                    }

                    if (szUrl)
                    {
                        BROWSER_free(szUrl);
                        szUrl = NULL;
                    }
                    if (szName)
                    {
                        BROWSER_free(szName);
                        szName = NULL;
                    }
                }
            }

            BROWSER_free(szTriggerText);
            szTriggerText = NULL;
        }
#ifdef REPORT_WARNINGS
        else
        {
            Browser_ReportWarning("Out of memory - Browser_GetATVEFStartupURL : szTriggerText\n");
        }
#endif
    }

    return status;
}
#endif /* ATVEF_TRIGGERS_SUPPORTED */


/*****************************************************************************
*
* Function Name : Browser_StoreReturnPathConfig( IP_NETWK_IFACE *config )
*
* Description   : THIS FUNCTION HAS BEEN DEPRECATED. WE USED TO STORE A COPY
*                 OF RETURN PATH CONFIGURATION SO WE COULD MODIFY PORTIONS
*                 OF IT WITHIN THE JSMODEM OBJECT. NEW CORE APIS USED IN THE
*                 JAVASCRIPT OBJECT MAKE THIS STORAGE REDUNDANT.
*
* Returns       : OK (does nothing)
*
*****************************************************************************/
STATUS Browser_StoreReturnPathConfig(IP_NETWK_IFACE *config)
{
    return OK;
}

/*****************************************************************************
*
* Function Name : Browser_RetrieveReturnPathConfig( IP_NETWK_IFACE *config )
*
* Description   : THIS FUNCTION HAS BEEN DEPRECATED. WE USED TO STORE A COPY
*                 OF RETURN PATH CONFIGURATION SO WE COULD MODIFY PORTIONS
*                 OF IT WITHIN THE JSMODEM OBJECT. NEW CORE APIS USED IN THE
*                 JAVASCRIPT OBJECT MAKE THIS STORAGE REDUNDANT.
*
* Returns       : ERROR - you shouldn't be calling this anymore :-)
*
*****************************************************************************/
STATUS Browser_RetrieveReturnPathConfig(IP_NETWK_IFACE *config)
{
    return ERROR;
}

/*****************************************************************************
*
* Function Name : Browser_GetErrorState(void)
* Description   : Returns last known Browser error state
*
* Returns       : Error Status as define in this API header. ERROR_NONE=no error
*
*****************************************************************************/

USHORT Browser_GetErrorState(void)
{
    return( f_BrowserErrorState );
}

/*****************************************************************************
******************************************************************************
********************  APP MANAGER INTERFACE ROUTINES  ************************
******************************************************************************
******************************************************************************/

STATUS Browser_AppMgr_Version(UBYTE **version)
{
    if (version != NULL)
    {
        *version = (UBYTE *)Browser_GetVersion();
    }
    return OK;
}

STATUS Browser_AppMgr_State(APPMGR_ApplicationHandle appHandle, APPMGR_APPLICATION_STATE *state)
{
    if (state != NULL)
    {
        switch (f_BrowserStatus)
        {
            case BROWSER_INACTIVE:
            case BROWSER_IDLE:
                *state = APPMGR_APPLICATION_STATE_IDLE;
                break;
            case BROWSER_ERROR:
            case BROWSER_WORKING:
            case BROWSER_ABORTING:
                *state = APPMGR_APPLICATION_STATE_BUSY;
                break;
            default:
                *state = APPMGR_APPLICATION_STATE_IDLE;
                break;
        }
    }
    return OK;
}

STATUS Browser_AppMgr_Start(APPMGR_ApplicationHandle appHandle, APPMGR_START_DATA *start)
{
    STATUS status = ERROR;
    if (start != NULL)
    {
#ifdef FEATURE_OVERLAY_APP
        f_is_overlay_application = start->is_overlay_app;
#endif /* FEATURE_OVERLAY_APP */

        status = Browser_Show(start->szStartURL,
                              start->area_tag,
                              start->offscreen_area_tag,
                              NULL,
                              start->protect_still_plane,
                              start->video_shown);
    }
    return status;
}

STATUS Browser_AppMgr_Hide(APPMGR_ApplicationHandle appHandle, APPMGR_APP_DESTROY_PARAMS *appDestroyParams)
{
    STATUS status;

    status = Browser_Hide();

    if (status == OK)
    {
#ifdef FEATURE_OVERLAY_APP
        APPMGRPopRunHandlerList();
        if (Browser_IsOverlayApplication() == FALSE)
#endif /* FEATURE_OVERLAY_APP */
        {
            APPMGRHideComplete(appHandle, appDestroyParams) ;
        }

#ifdef FEATURE_OVERLAY_APP
        f_is_overlay_application = FALSE;
#endif /* FEATURE_OVERLAY_APP */
    }

    return status;
}

STATUS Browser_AppMgr_ReDraw(APPMGR_APP_REDRAW_PARAMS *reDrawParams)
{
    STATUS status = ERROR;
    if(reDrawParams != NULL)
    {
        status = Browser_ReDraw(reDrawParams->areaTag, reDrawParams->offscreenAreaTag);
    }
    return status;
}

STATUS Browser_AppMgr_HandleTrigger(APPMGR_APP_TRIGGER_PARAMS *triggerParams)
{
    STATUS status = ERROR;
    if(triggerParams != NULL)
    {
        status = Browser_HandleTriggerEvent(triggerParams->event, triggerParams->payload);
    }
    return status;
}

STATUS Browser_AppMgr_ErrorCode(APPMGR_ApplicationHandle appHandle, APPMGR_APP_ERROR_CODE_PARAMS *errorCodeParams)
{
    USHORT appMgrErrorCode = APPMGR_ERROR_NONE;
    if (errorCodeParams != NULL && errorCodeParams->errorCode != NULL)
    {
        /* translate browser error codes to appmgr codes */
        switch (Browser_GetErrorState())
        {
            case ERROR_NONE:
                appMgrErrorCode = APPMGR_ERROR_NONE;
                break;
            case ERROR_UNKNOWN:
                appMgrErrorCode = APPMGR_ERROR_UNKNOWN;
                break;
            case ERROR_NO_MEMORY_LEFT:
                appMgrErrorCode = APPMGR_ERROR_NO_MEMORY_LEFT;
                break;
            case ERROR_FILE_NOT_FOUND:
                appMgrErrorCode = APPMGR_ERROR_FILE_NOT_FOUND;
                break;
            case ERROR_FILE_OPEN_ERROR:
                appMgrErrorCode = APPMGR_ERROR_FILE_OPEN;
                break;
            case ERROR_JAVASCRIPT:
                appMgrErrorCode = APPMGR_ERROR_JAVASCRIPT;
                break;
            case ERROR_HTML_TAG_ERROR:
                appMgrErrorCode = APPMGR_ERROR_HTML_TAG;
                break;
            case ERROR_HTTP_BAD_REQUEST:
                appMgrErrorCode = APPMGR_ERROR_HTTP_BAD_REQUEST;
                break;
            case ERROR_HTTP_ACCESS_FORBIDDEN:
                appMgrErrorCode = APPMGR_ERROR_HTTP_ACCESS_FORBIDDEN;
                break;
            case ERROR_HTTP_CONTENT_NOT_FOUND:
                appMgrErrorCode = APPMGR_ERROR_HTTP_CONTENT_NOT_FOUND;
                break;
            case ERROR_HTTP_CONTENT_GONE:
                appMgrErrorCode = APPMGR_ERROR_HTTP_CONTENT_GONE;
                break;
            case ERROR_HTTP_SERVER_ERROR:
                appMgrErrorCode = APPMGR_ERROR_HTTP_SERVER_ERROR;
                break;

            case ERROR_APPLICATION_SIGNATURE:
                appMgrErrorCode = APPMGR_ERROR_IN_APPLICATION_SIGNATURE;
            default:
                break;
        }
        *(errorCodeParams->errorCode) = appMgrErrorCode;
    }
    return OK;
}

/* Called by host application during system startup */
STATUS AppMgr_Browser_Init(void)
{
    STATUS status;
	APPMGR_ENGINE_CALLBACKS engineCallbacks = {
	                                 Browser_AppMgr_Version,
                                     Browser_AppMgr_State,
                                     Browser_AppMgr_Start,
                                     Browser_AppMgr_Hide,
                                     Browser_AppMgr_ReDraw,
                                     Browser_AppMgr_HandleTrigger,
                                     Browser_AppMgr_ErrorCode,
                                     NULL,
									 NULL,
									 NULL,
									 NULL
	};

    Browser_Initialise();

    status = APPMGRRegister (APPMGR_CONTENT_TYPE_HTML, APPMGR_ENGINE_TYPE_LEGACY, &fBrowserAppTag);
    if (status == OK)
    {
        status = APPMGRSetCallbacks (fBrowserAppTag, &engineCallbacks );

    }
    return status;
}

/*****************************************************************************
*
* Function Name : Browser_Refresh_SetupOSD()
* Description   : Function called when the display resolution requested by Application,
*                 is different from the current display resolution.
*                 This function refresh the osd setup (as the resolution is changed).
*                 Recreate the pallete wrt the new osd.
* Returns       : void
*
*****************************************************************************/
void Browser_Refresh_SetupOSD()
{
  Browser_SetupOSD(FALSE);
  SetupPalette();
}

#ifdef FEATURE_OVERLAY_APP
BOOLEAN Browser_IsOverlayApplication(void)
{
    return f_is_overlay_application;
}

static STATUS Browser_AppMgr_OverlayStateChange(APPMGR_APPLICATION_HANDLE app_handle, APPMGR_APP_STATE previousState, APPMGR_APP_STATE new_state)
{
	APPMGR_APPLICATION_HANDLE overlay_application_handle = APPMGR_ILLEGAL_APPLICATION_HANDLE;
	
	APPMGROverlayApplicationHandle(&overlay_application_handle);
	
	if((TRUE == Browser_IsOverlayApplication()) && (app_handle == overlay_application_handle))
	{
		JSAppMgr_HandleOverlayApplStateChange((ULONG)new_state);
	}
	
    return OK;
}

static STATUS Browser_AppMgr_Message_Notification(APPMGR_APP_MESSAGE_DATA *message_data)
{
    if(message_data != NULL)
    {
        /* Notify Application message information to application */
#ifdef OUTPUT_DEBUG_INFO
		DEBUG_OutputDebugString(" Browser_AppMgr_Message_Notification: calling JSAppMgr_HandleOverlayAppMessage\n");
#endif
        JSAppMgr_HandleOverlayAppMessage(message_data);
    }
    return OK;
}
#endif /* FEATURE_OVERLAY_APP */

/* Call back registered with App Manager for Alarm notifcations */
static STATUS BrowserEvent_AlarmCall(void)
{
    Timer_UpdateAll();

    return(OK);
}

/* Gets the Browser application Engine alarm client handle  */
ULONG Browser_GetAlarmClientHandle(void)
{
    return f_browser_alarm_client_handle;
}
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
STATUS BrowserEvent_Exit( )
{
     APISetMarkerEvent(MARKER_EXIT_ALL_INTERACTIVE);
     return(OK);
}
#endif
