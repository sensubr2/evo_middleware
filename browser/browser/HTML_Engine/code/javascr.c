/*****************************************************************************
*  Copyright (c) 1997-2003  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Javascript Interface
*  File Name           :  javascr.c
*  Author              :  Peter Rogers
*
*  Description         :  This module handles Javascript scripts and passes them
*                      :  to the Javascript interpreter
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.111  $$Author:   nishanthcv  $$Date:   Feb 01 2007 22:10:18  $
*
******************************************************************************/

#include <string.h>
#include <stdlib.h>

#include "brow_cfg.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "apiofs.h"
#include "apigui.h"
#include "api_ieng.h"
#include "apisienq.h"
#include "jsapi.h"

#include "brow_lib.h"

#include "contobj.h"
#include "frame.h"
#include "browser.h"
#include "timer.h"
#include "javascr.h"
#include "events.h"
#include "jsevent.h"
#include "page.h"
#include "image.h"

#include "jsobj.h"
#include "jsfun.h"
#include "jscntxt.h"
#include "jscntxt.h"
#include "jssienq.h"
#include "jssievnt.h"
#include "jsivgpo.h"
#include "jskeybd.h"

#ifdef INCLUDE_XTV
#include "jsxtv.h"
#endif

#ifdef FEATURE_IP_SUPPORT
#include "api_soc.h"
#endif /* FEATURE_IP_SUPPORT */

#ifdef JAVASCRIPT_ALERTBOX_OPTIMIZATION
#include "ucos.h"

static UBYTE Alerterr=0 ;
static OS_EVENT *AlertWaitSem = NULL;
#endif /* JAVASCRIPT_ALERTBOX_OPTIMIZATION  */



static void Javascript_ErrorReporter(JSContext *cx, const char *message, JSErrorReport *report);

/* These defines for JS branching limits are from Mozilla... */
#define MAYBE_GC_BRANCH_COUNT_MASK 0x00000fff
#define MAYBE_STOP_BRANCH_COUNT_MASK 0x003fffff

static JSBool HandleJSBranchCallback(JSContext *cx, JSScript *script);
static ULONG f_JSCallbackCount = 0;

static FRAME *f_JSCurrentScriptFrame = NULL;


JSContext *g_JavascriptContext=NULL;
static JSObject *f_jsobjWindowProto=NULL;
static JSRuntime *f_jsRuntime=NULL;
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
static JSObject *f_jsobjBlink=NULL;
#endif
static JSObject *f_jsobjNavigator=NULL;
static JSObject *f_jsobjScreen=NULL;
static JSObject *f_jsobjHistory=NULL;

/* Object prototypes */
static JSObject *f_jsobjDocumentProto=NULL;
static JSObject *f_jsobjLocationProto=NULL;
static JSObject *f_jsobjImageProto=NULL;
static JSObject *f_jsobjEventProto=NULL;

#ifdef JS_SOUNDCLIP_SUPPORTED
static JSObject *f_jsobjSoundClipProto=NULL;
#endif

#ifdef JSDOM_SUPPORTED
static JSObject *f_jsobjDOMDocumentProto = NULL;
static JSObject *f_jsobjDOMNodeProto = NULL;
static JSObject *f_jsobjDOMNodeListProto = NULL;
static JSObject *f_jsobjDOMNamedNodeMapProto = NULL;
#endif /* JSDOM_SUPPORTED */

static JSObject *f_jsofflineMsgHeader = NULL;
static JSObject *f_jsofflineAppMsg 	    = NULL;

static JSObject *f_jsAppStrtconfig	= NULL;
#ifdef FEATURE_XMLDOM_PARSER
static JSObject *f_jsXMLDOMProto = NULL;
static JSObject *f_jsXMLDOMNodeProto = NULL;
static JSObject *f_jsXMLDOMNodeListProto = NULL;
static JSObject *f_jsXMLDOMNamedNodeMapProto = NULL;
#endif

#ifdef JSIVG_SUPPORTED
static JSObject *f_jsobjIVGProto = NULL;
#ifdef JSIVGCS_SUPPORTED
static JSObject *f_jsobjIVGCaStatusProto = NULL;
#ifdef JSIVGPO_SUPPORTED
static JSObject *f_jsobjIVGPurchOptProto = NULL;
#endif /* JSIVGPO_SUPPORT */
#endif /* JSIVGCS_SUPPORTED */
#ifdef JSIVGCD_SUPPORTED
static JSObject *f_jsobjIVGControlledDataProto = NULL;
#endif
#endif /* JSIVG_SUPPORTED */

#ifdef FEATURE_IP_SUPPORT
static JSObject *f_jsobjSocket = NULL;
static JSObject *f_jsobjNBSocket = NULL;
#endif /* FEATURE_IP_SUPPORT */

#ifdef JSMODEM_SUPPORTED
static JSObject *f_jsobjModem=NULL;
#endif

#ifdef JSVOD_SUPPORTED
static JSObject *f_jsobjVOD=NULL;
static JSObject *f_jsobjVODStream=NULL;
#endif

#ifndef DIRECTV
static JSObject *f_jsobjServiceEnquiry = NULL;
#endif /*DIRECTV*/
static JSObject *f_jsobjServiceEvent   = NULL;

static JSObject *f_jsobjKeyboard = NULL;

static JSObject *f_jsobjAppMgr = NULL;

JSObject *GetJSAppMgrObject(void);

extern JSObject *CreateJSAppMgrObject(JSContext *cx, JSObject *obj);
extern void JSAppMgr_DestroyAppMgrObj(void);

/* Note: Netscape's MAX_JAVASCRIPT_STACK was (8L * 1024UL * 1024L) */
/* Note: EpgTk MAX_JAVASCRIPT_STACK was (70UL * 1024UL) */
/*64-bit platform needs more JavaScript run-time stack memory to launch heavy applications*/
#ifdef ENABLE_LP64_SUPPORT
#define MAX_JAVASCRIPT_STACK    (80UL * 1024UL)
#else
#define MAX_JAVASCRIPT_STACK    (40UL * 1024UL)
#endif /* ENABLE_LP64_SUPPORT */
#define MAX_JS_RUNTIME			(4096)

/*****************************************************************************
*
* Function Name :   InitialiseJavaScript
* Description   :   Initialise the javascript interpreter and the objects
*                   required in the environment
*
* Parameters    :   The version of the Javascript language (e.g. JSVERSION_1_2)
* Changes       :
* Returns       :   STATUS - OK or ERROR if there was a problem
*
*****************************************************************************/
STATUS InitialiseJavaScript(JSVersion javascriptVersion)
{
    if (f_jsRuntime || g_JavascriptContext)
    {
        /* already initialised somewhere - must be a bug! */
        return ERROR;
    }

    f_jsRuntime = JS_NewRuntime((uint32)(MAX_JAVASCRIPT_STACK));
    if (!f_jsRuntime)
    {
        Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to create JavaScript runtime");
        return ERROR;
    }
    g_JavascriptContext = JS_NewContext(f_jsRuntime, MAX_JS_RUNTIME);
    if (!g_JavascriptContext)
    {
        Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to create JavaScript context");
        return ERROR;
    }

    JS_SetErrorReporter(g_JavascriptContext, Javascript_ErrorReporter);
    JS_SetVersion(g_JavascriptContext, javascriptVersion);

    /* Global functions/objects */
    f_jsobjWindowProto = CreateJSWindowPrototype(g_JavascriptContext);
    if (!f_jsobjWindowProto)
    {
        Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to create JavaScript window proto");
        return ERROR;
    }
    JS_AddRoot(g_JavascriptContext, &f_jsobjWindowProto);

    if (!JS_InitStandardClasses(g_JavascriptContext, f_jsobjWindowProto))
    {
        Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to init JavaScript standard classes");
        return ERROR;
    }

    f_jsobjDocumentProto = InitJSDocumentClass(g_JavascriptContext, f_jsobjWindowProto);
	if (!f_jsobjDocumentProto)
    {
        Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to init JavaScript document class");
        return ERROR;
    }
    JS_AddRoot(g_JavascriptContext, &f_jsobjDocumentProto);

    f_jsobjLocationProto = InitJSLocationClass(g_JavascriptContext, f_jsobjWindowProto);
	if (!f_jsobjLocationProto)
    {
        Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to init JavaScript location class");
        return ERROR;
    }
    JS_AddRoot(g_JavascriptContext, &f_jsobjLocationProto);

    f_jsobjImageProto = InitJSImageClass(g_JavascriptContext, f_jsobjWindowProto);
	if (!f_jsobjImageProto)
    {
        Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to init JavaScript image class");
        return ERROR;
    }
    JS_AddRoot(g_JavascriptContext, &f_jsobjImageProto);

#ifdef JS_SOUNDCLIP_SUPPORTED
    f_jsobjSoundClipProto = InitJSSoundClipClass(g_JavascriptContext, f_jsobjWindowProto);
	if (!f_jsobjSoundClipProto)
    {
        Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to init JavaScript SoundClip class");
        return ERROR;
    }
    JS_AddRoot(g_JavascriptContext, &f_jsobjSoundClipProto);
#endif

#ifdef JSDOM_SUPPORTED
    f_jsobjDOMDocumentProto = InitJSDOMDocClass(g_JavascriptContext, f_jsobjWindowProto);
    if (!f_jsobjDOMDocumentProto)
    {
        Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to init JavaScript DOM Document class");
        return ERROR;
    }
    JS_AddRoot(g_JavascriptContext, &f_jsobjDOMDocumentProto);

    f_jsobjDOMNodeProto = InitJSDOMNodeClass(g_JavascriptContext, f_jsobjWindowProto);
    if (!f_jsobjDOMNodeProto)
    {
        Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to init JavaScript DOM Node class");
        return ERROR;
    }
    JS_AddRoot(g_JavascriptContext, &f_jsobjDOMNodeProto);

    f_jsobjDOMNodeListProto = InitJSDOMNodeListClass(g_JavascriptContext, f_jsobjWindowProto);
    if (!f_jsobjDOMNodeListProto)
    {
        Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to init JavaScript DOM NodeList class");
        return ERROR;
    }
    JS_AddRoot(g_JavascriptContext, &f_jsobjDOMNodeListProto);

    f_jsobjDOMNamedNodeMapProto = InitJSDOMNamedNodeMapClass(g_JavascriptContext, f_jsobjWindowProto);
    if (!f_jsobjDOMNamedNodeMapProto)
    {
        Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to init JavaScript DOM NamedNodeMap class");
        return ERROR;
    }
    JS_AddRoot(g_JavascriptContext, &f_jsobjDOMNamedNodeMapProto);
#endif /* JSDOM_SUPPORTED */

/* offline communication */
    f_jsofflineMsgHeader = InitJSOffheaderClass(g_JavascriptContext, f_jsobjWindowProto);
    if (!f_jsofflineMsgHeader)
    {
        Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to init JavaScript Offline Message Header class");
        return ERROR;
    }
	    JS_AddRoot(g_JavascriptContext, &f_jsofflineMsgHeader);


   f_jsofflineAppMsg = InitJSofflineAppMsgClass(g_JavascriptContext, f_jsobjWindowProto);
    if (!f_jsofflineAppMsg)
    {
        Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to init JavaScript Offline App Msg class");
        return ERROR;
    }
	    JS_AddRoot(g_JavascriptContext, &f_jsofflineAppMsg);

   f_jsAppStrtconfig  = InitAppStrtConfigClass(g_JavascriptContext, f_jsobjWindowProto);
   if(!f_jsAppStrtconfig)
   {
        Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to init JavaScript Offline App Strt Config class");
        return ERROR;
   }
	    JS_AddRoot(g_JavascriptContext, &f_jsAppStrtconfig);
/* offline communication */

/* XML DOM Parser */
#ifdef FEATURE_XMLDOM_PARSER
    f_jsXMLDOMProto = InitJSXMLDOMDocClass(g_JavascriptContext, f_jsobjWindowProto);
    if (!f_jsXMLDOMProto)
    {
        Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to init JavaScript XMLDOMDOC class");
        return ERROR;
    }
	    JS_AddRoot(g_JavascriptContext, &f_jsXMLDOMProto);


    f_jsXMLDOMNodeProto = InitJSXMLDOMNodeClass(g_JavascriptContext, f_jsobjWindowProto);
    if (!f_jsXMLDOMNodeProto)
    {
        Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to init JavaScript XMLDOMENODE class");
        return ERROR;
    }
	    JS_AddRoot(g_JavascriptContext, &f_jsXMLDOMNodeProto);

    f_jsXMLDOMNamedNodeMapProto = InitJSXMLDOMNamedNodeMapClass(g_JavascriptContext, f_jsobjWindowProto);
    if (!f_jsXMLDOMNamedNodeMapProto)
    {
        Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to init JavaScript XMLDOMENODEMAP class");
        return ERROR;
    }
	    JS_AddRoot(g_JavascriptContext, &f_jsXMLDOMNamedNodeMapProto);

    f_jsXMLDOMNodeListProto = InitJSXMLDOMNodeListClass(g_JavascriptContext, f_jsobjWindowProto);
    if (!f_jsXMLDOMNodeListProto)
    {
        Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to init JavaScript XMLDOMENODELIST class");
        return ERROR;
    }
	    JS_AddRoot(g_JavascriptContext, &f_jsXMLDOMNodeListProto);
#endif /* FEATURE_XMLDOM_PARSER */

/* XML DOM Parser */


#ifdef JSIVG_SUPPORTED
    f_jsobjIVGProto = InitJSiVGClass(g_JavascriptContext, f_jsobjWindowProto);
    if (!f_jsobjIVGProto)
    {
        Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to init JavaScript iVG class");
        return ERROR;
    }
    JS_AddRoot(g_JavascriptContext, &f_jsobjIVGProto);

#ifdef JSIVGCS_SUPPORTED
    /* 25/06/2002 WG: The JS iVG_CaStatus class will only be initialised if CA for iTV is supported
       by the iVerifier.  Therefore do not report an error if NULL is returned here. */
    f_jsobjIVGCaStatusProto = InitJSiVGCaStatusClass(g_JavascriptContext, f_jsobjWindowProto);
    if (f_jsobjIVGCaStatusProto != NULL)
    {
        JS_AddRoot(g_JavascriptContext, &f_jsobjIVGCaStatusProto);

#ifdef JSIVGPO_SUPPORTED
        f_jsobjIVGPurchOptProto = InitJSiVGPurchOptClass(g_JavascriptContext, f_jsobjWindowProto);

        if (!f_jsobjIVGPurchOptProto)
        {
            Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to init JavaScript iVG_PurchaseOption class");
            return ERROR;
        }
        JS_AddRoot(g_JavascriptContext, &f_jsobjIVGPurchOptProto);
#endif /* JSIVGPO_SUPPORTED */
    }
#endif /* JSIVGCS_SUPPORTED */
#ifdef JSIVGCD_SUPPORTED
    f_jsobjIVGControlledDataProto = InitJSiVGControlledDataClass(g_JavascriptContext, f_jsobjWindowProto);
    if (!f_jsobjIVGControlledDataProto)
    {
        Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to init JavaScript iVGControlledData class");
        return ERROR;
    }
    JS_AddRoot(g_JavascriptContext, &f_jsobjIVGControlledDataProto);
#endif
#endif /* JSIVG_SUPPORTED */

#ifdef FEATURE_IP_SUPPORT
    f_jsobjSocket = InitJSSocketClass(g_JavascriptContext, f_jsobjWindowProto);
    if (!f_jsobjSocket)
    {
        Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to init JavaScript Socket class");
        return ERROR;
    }
    JS_AddRoot(g_JavascriptContext, &f_jsobjSocket);

    /* Trigger the initialization of the JSNBSocketClass */
    f_jsobjNBSocket = InitJSNBSocketClass(g_JavascriptContext, f_jsobjWindowProto);
    if (!f_jsobjNBSocket )
    {
        Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to init JavaScript NBSocket class");
        return ERROR;
    }
    JS_AddRoot(g_JavascriptContext, &f_jsobjNBSocket);
#endif /* FEATURE_IP_SUPPORT */

    f_jsobjEventProto = InitJSEventClass(g_JavascriptContext, f_jsobjWindowProto);
	if (!f_jsobjEventProto)
    {
        Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to init JavaScript event class");
        return ERROR;
    }
    JS_AddRoot(g_JavascriptContext, &f_jsobjEventProto);

#ifdef INCLUDE_XTV
    if (!InitialiseJS_XTV(g_JavascriptContext, f_jsobjWindowProto))
    {
        Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to init JavaScript XTV API");
        return ERROR;
    }
#endif

#ifndef DIRECTV
   	f_jsobjServiceEnquiry = InitJSServiceEnquiryClass( g_JavascriptContext, f_jsobjWindowProto );
	if ( !f_jsobjServiceEnquiry )
	{
		Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to init Javascript service enquiry class");
		return ERROR;
	}
    JS_AddRoot(g_JavascriptContext, &f_jsobjServiceEnquiry );

    f_jsobjServiceEvent = InitJSServiceEventClass( g_JavascriptContext, f_jsobjWindowProto );
	if ( !f_jsobjServiceEvent )
	{
		Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to init Javascript service event class");
		return ERROR;
	}
    JS_AddRoot(g_JavascriptContext, &f_jsobjServiceEvent );
#endif /*DIRECTV*/

    f_jsobjKeyboard = InitJSKeyboardClass( g_JavascriptContext, f_jsobjWindowProto );
	if ( f_jsobjKeyboard == NULL )
	{
		Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"Failed to init Javascript keyboard class");
		return ERROR;
	}
    JS_AddRoot(g_JavascriptContext, &f_jsobjKeyboard );

	f_JSCallbackCount = 0;
    JS_SetBranchCallback(g_JavascriptContext, HandleJSBranchCallback);

	f_JSCurrentScriptFrame = NULL;

#ifdef JAVASCRIPT_ALERTBOX_OPTIMIZATION
	AlertWaitSem = OSSemCreate (0);
#endif /* JAVASCRIPT_ALERTBOX_OPTIMIZATION  */

	return OK;
}

#ifdef JSVOD_SUPPORTED
/*****************************************************************************
*
* Function Name :   GetJSVODObject
* Description   :   Get/create the JavaScript VOD object
*
* Parameters    :
* Changes       :
* Returns       :   The JavaScript object, or NULL on error
*
*****************************************************************************/
JSObject *GetJSVODObject(void)
{
    if (f_jsobjVOD==NULL)
    {
        f_jsobjVOD = CreateJSVODObject(g_JavascriptContext, f_jsobjWindowProto);
        if (f_jsobjVOD!=NULL)
        {
            JS_AddRoot(g_JavascriptContext, &f_jsobjVOD);

			f_jsobjVODStream = CreateJSVODStreamObject(g_JavascriptContext, f_jsobjWindowProto);
			if (f_jsobjVODStream!=NULL)
			{
				JS_AddRoot(g_JavascriptContext, &f_jsobjVODStream);
			}
		}
	}
    return f_jsobjVOD;
}
#endif /* JSVOD_SUPPORTED */

#ifdef JSMODEM_SUPPORTED
/*****************************************************************************
*
* Function Name :   GetJSModemObject
* Description   :   Get/create the JavaScript modem object
*
* Parameters    :
* Changes       :
* Returns       :   The JavaScript modem object, or NULL on error
*
*****************************************************************************/
JSObject *GetJSModemObject(void)
{
    if (!f_jsobjModem)
    {
        f_jsobjModem = CreateJSModemObject(g_JavascriptContext, f_jsobjWindowProto);
        if (f_jsobjModem)
        {
            JS_AddRoot(g_JavascriptContext, &f_jsobjModem);
        }
	}
    return f_jsobjModem;
}

#endif /* JSMODEM_SUPPORTED */

/*****************************************************************************
*
* Function Name :   GetJSNavigatorObject
* Description   :   Get/create the JavaScript navigator object
*
* Parameters    :   None
* Changes       :
* Returns       :   The JavaScript navigator object, or NULL on error
*
*****************************************************************************/
JSObject *GetJSNavigatorObject(void)
{
    if (!f_jsobjNavigator)
    {
        f_jsobjNavigator = CreateJSNavigatorObject(g_JavascriptContext, f_jsobjWindowProto);
        if (f_jsobjNavigator)
        {
            JS_AddRoot(g_JavascriptContext, &f_jsobjNavigator);
        }
    }
    return f_jsobjNavigator;
}

#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
/*****************************************************************************
*
* Function Name :   GetJSBlinkObject
* Description   :   Create the JavaScript blink object
*
* Parameters    :   None
* Changes       :
* Returns       :   The JavaScript blink object, or NULL on error
*
*****************************************************************************/
JSObject *GetJSBlinkObject(void)
{
    if (!f_jsobjBlink)
    {
        f_jsobjBlink = CreateJSBlinkObject(g_JavascriptContext, f_jsobjWindowProto);
        if (f_jsobjBlink)
        {
            JS_AddRoot(g_JavascriptContext, &f_jsobjBlink);
        }
    }
    return f_jsobjBlink;
}
#endif

/*****************************************************************************
*
* Function Name :   GetJSScreenObject
* Description   :   Get/create the JavaScript screen object
*
* Parameters    :   None
* Changes       :
* Returns       :   The JavaScript screen object, or NULL on error
*
*****************************************************************************/
JSObject *GetJSScreenObject(void)
{
    if (!f_jsobjScreen)
    {
        f_jsobjScreen = CreateJSScreenObject(g_JavascriptContext, f_jsobjWindowProto);
        if (f_jsobjScreen)
        {
            JS_AddRoot(g_JavascriptContext, &f_jsobjScreen);
        }
    }
    return f_jsobjScreen;
}

/*****************************************************************************
*
* Function Name :   GetJSHistoryObject
* Description   :   Get/create the JavaScript history object
*
* Parameters    :   None
* Changes       :
* Returns       :   The JavaScript history object, or NULL on error
*
*****************************************************************************/
JSObject *GetJSHistoryObject(void)
{
    if (!f_jsobjHistory)
    {
        f_jsobjHistory = CreateJSHistoryObject(g_JavascriptContext, f_jsobjWindowProto);
        if (f_jsobjHistory)
        {
            JS_AddRoot(g_JavascriptContext, &f_jsobjHistory);
        }
    }
    return f_jsobjHistory;
}

/*****************************************************************************
*
* Function Name :   GetJSAppMgrObject
* Description   :   Get/create the JavaScript appmgr object
*
* Parameters    :   None
* Changes       :
* Returns       :   The JavaScript history object, or NULL on error
*
*****************************************************************************/
JSObject *GetJSAppMgrObject(void)
{
	if(!f_jsobjAppMgr)
	{
		f_jsobjAppMgr = CreateJSAppMgrObject(g_JavascriptContext, f_jsobjWindowProto);
		if(f_jsobjAppMgr)
		{
			JS_AddRoot(g_JavascriptContext, &f_jsobjAppMgr);
		}
	}
	return f_jsobjAppMgr;
}

/*****************************************************************************
*
* Function Name :   CompileJavascriptSourceFile
* Description   :   Compile the script in the given source file object
*
* Parameters    :   A content object containing the javascript script
*                   A JavaScript object to compile the script into
* Changes       :
* Returns       :   STATUS - OK or ERROR if there was a problem
*
*****************************************************************************/
STATUS CompileJavaScriptSourceFile(CONTENT_OBJ *content_obj, JSObject *obj)
{
    STATUS status=OK;
    USHORT *uszJSBuffer=NULL;
    ULONG source_size;

#ifdef OUTPUT_PROFILE_TIMING
    DEBUG_OutputProfileTiming("CompileJavaScriptSourceFile IN");
#endif

    if (obj && content_obj && content_obj->data)
    {
        jsval rval;

        /* CQ25891 WG : Ignore any trailing NULL character that may have been placed
           by iPackager at the end of any auto generated JavaScript DOM source file. */
        if (content_obj->data[content_obj->size - 1] == 0x00)
        {
            source_size = content_obj->size - 1;
        }
        else
        {
            source_size = content_obj->size;
        }

        uszJSBuffer = BROWSER_malloc((size_t) (source_size*sizeof(USHORT)));
        if (uszJSBuffer)
        {
			ULONG idx;

			for ( idx = 0; idx < source_size; idx++ )
			{
				uszJSBuffer[idx] = (USHORT) content_obj->data[idx];
			}

            status = ExecuteJavaScriptUCSource(content_obj->frame, content_obj->szSrc, obj, uszJSBuffer, source_size, &rval);

            if (status == OK)
            {
                /* CQ21550 WG : If this JavaScript has requested a number of images then wait to
                   receive these images before continuing decoding any HTML */
                if (Image_LoadingImage(content_obj->frame))
                {
                    status = STATUS_DEFER_DEFAULT;
                }
            }

            BROWSER_free(uszJSBuffer);
        }
        else
        {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CompileJavaScriptSourceFile: uszJSBuffer");
        }
    }

#ifdef OUTPUT_PROFILE_TIMING
    DEBUG_OutputProfileTiming("CompileJavaScriptSourceFile OUT");
#endif

    return status;
}

/*****************************************************************************
*
* Function Name :   DeleteFrameJSObject
* Description   :   Delete the frame object and the associated JS objects
*              (e.g. window, document, location)
*
* Parameters    :   The frame
* Changes       :
* Returns       :
*
*****************************************************************************/
void DeleteFrameJSObject(FRAME *frame)
{
    if (g_JavascriptContext)
    {
        if (frame->jsobjFramesArray)
        {
			JS_ClearScope(g_JavascriptContext, frame->jsobjFramesArray);
            JS_RemoveRoot(g_JavascriptContext, &frame->jsobjFramesArray);
            frame->jsobjFramesArray = NULL;
        }
        if (frame->jsobjLinksArray)
        {
			JS_ClearScope(g_JavascriptContext, frame->jsobjLinksArray);
            JS_RemoveRoot(g_JavascriptContext, &frame->jsobjLinksArray);
            frame->jsobjLinksArray = NULL;
        }
        if (frame->jsobjImagesArray)
        {
			JS_ClearScope(g_JavascriptContext, frame->jsobjImagesArray);
            JS_RemoveRoot(g_JavascriptContext, &frame->jsobjImagesArray);
            frame->jsobjImagesArray = NULL;
        }
        if (frame->jsobjLocation)
        {
			JS_ClearScope(g_JavascriptContext, frame->jsobjLocation);
            JS_RemoveRoot(g_JavascriptContext, &frame->jsobjLocation);
            frame->jsobjLocation = NULL;
        }
        if (frame->jsobjDocument)
        {
			JS_ClearScope(g_JavascriptContext, frame->jsobjDocument);
            JS_RemoveRoot(g_JavascriptContext, &frame->jsobjDocument);
            frame->jsobjDocument = NULL;
        }
        if (frame->jsobjWindow)
        {
            JS_ClearScope(g_JavascriptContext, frame->jsobjWindow);
            JS_RemoveRoot(g_JavascriptContext, &frame->jsobjWindow);
            frame->jsobjWindow = NULL;
        }

		JS_GC(g_JavascriptContext);
    }
}

/*****************************************************************************
*
* Function Name : Javascript_ErrorReporter
* Description   : Called by the javascript interpreter on error
*
* Parameters    : JSContext *, const char *, JSErrorReport *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void Javascript_ErrorReporter(JSContext *cx, const char *message, JSErrorReport *report)
{
	FRAME *currentFrame = NULL;
	UBYTE szErrorText[30];

    if (report && message)
    {
        /* Determine whether this is a fatal error */
        switch(report->errorNumber)
        {
            case JSMSG_OUT_OF_MEMORY:
            case JSMSG_NO_REG_EXPS:
            case JSMSG_NO_PROTO:
            case JSMSG_BAD_ATOMIC_NUMBER:
            case JSMSG_TOO_MANY_LITERALS:
            case JSMSG_STACK_UNDERFLOW:
            case JSMSG_NEED_DIET:
            case JSMSG_STACK_OVERFLOW:
            case JSMSG_OVER_RECURSED:
            case JSMSG_BAD_BYTECODE:
            case JSMSG_BYTECODE_TOO_BIG:
            case JSMSG_UNKNOWN_FORMAT:
            case JSMSG_NO_STRING_PROTO:
            case JSMSG_TOO_MANY_CASES:

				/* Build error message & exit */
				sprintf( (char *)szErrorText, "JavaScript Error (%d)", report->errorNumber);
				Browser_ReportError(ERROR_JAVASCRIPT, szErrorText);
                break;

            default:
	            /* Get the current frame */
	            currentFrame = GetCurrentFrame();

	            /* Must have the current frame */
	            if (currentFrame)
	            {
		            UBYTE *szUrl = NULL;
		            USHORT lineNo = 0;

		            /* Get the URL and line number from the JS error report */
			        szUrl = (UBYTE *)report->filename;
			        lineNo = (USHORT)report->lineno;

		            /* Call JS onError handler */
		            JavaScriptHandleError(currentFrame, ERROR_JAVASCRIPT, (UBYTE *)message, szUrl, lineNo);
	            }
                break;
        }
#ifdef REPORT_WARNINGS
		Browser_ReportWarning("JavaScript Error... %s; Line: %u, Filename: %s, Error: %s\n",
			message, report->lineno, report->filename, report->tokenptr);
#endif
    }
    else if (message)
    {
#ifdef REPORT_WARNINGS
		Browser_ReportWarning("JavaScript Error... %s\n", message);
#endif
    }
    else
    {
#ifdef REPORT_WARNINGS
		Browser_ReportWarning("JavaScript Error... unknown\n");
#endif
    }
}

/*****************************************************************************
*
* Function Name :   ResetJavaScript
* Description   :   Resets the javascript session and tries to clear all objects
*
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
void ResetJavaScript(void)
{
    if(g_JavascriptContext)
    {
        /* Remove all of the Javascript Timers */
        Timer_RemoveAllJS();

		JS_GC(g_JavascriptContext);
    }

	f_JSCallbackCount = 0;

	f_JSCurrentScriptFrame = NULL;
}

/*****************************************************************************
*
* Function Name :   FinishJavaScript
* Description   :   Finishes the javascript session and destroys all objects
*
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/

void FinishJavaScript(void)
{
	if(g_JavascriptContext)
	{
		if(f_jsAppStrtconfig != NULL)
		{
			JS_RemoveRoot(g_JavascriptContext, &f_jsAppStrtconfig);
			f_jsAppStrtconfig = NULL;
		}
		if (f_jsofflineMsgHeader != NULL)
		{
			JS_RemoveRoot(g_JavascriptContext, &f_jsofflineMsgHeader);
			f_jsofflineMsgHeader = NULL;
		}
		if (f_jsofflineAppMsg != NULL)
		{
			JS_RemoveRoot(g_JavascriptContext, &f_jsofflineAppMsg);
			f_jsofflineAppMsg = NULL;
		}
		if (f_jsobjEventProto != NULL)
		{
			JS_RemoveRoot(g_JavascriptContext, &f_jsobjEventProto);
			f_jsobjEventProto = NULL;
		}
		if (f_jsobjDocumentProto != NULL)
		{
			JS_RemoveRoot(g_JavascriptContext, &f_jsobjDocumentProto);
			f_jsobjDocumentProto = NULL;
		}
		if (f_jsobjLocationProto != NULL)
		{
			JS_RemoveRoot(g_JavascriptContext, &f_jsobjLocationProto);
			f_jsobjLocationProto = NULL;
		}
		if (f_jsobjImageProto != NULL)
		{
			JS_RemoveRoot(g_JavascriptContext, &f_jsobjImageProto);
			f_jsobjImageProto = NULL;
		}

#ifdef FEATURE_XMLDOM_PARSER
		if (f_jsXMLDOMNodeProto != NULL)
		{
			JS_RemoveRoot(g_JavascriptContext, &f_jsXMLDOMNodeProto);
			f_jsXMLDOMNodeProto = NULL;
		}

		if (f_jsXMLDOMNodeListProto != NULL)
		{
			JS_RemoveRoot(g_JavascriptContext, &f_jsXMLDOMNodeListProto);
			f_jsXMLDOMNodeListProto = NULL;
		}

		if (f_jsXMLDOMNamedNodeMapProto != NULL)
		{
			JS_RemoveRoot(g_JavascriptContext, &f_jsXMLDOMNamedNodeMapProto);
			f_jsXMLDOMNamedNodeMapProto = NULL;
		}

		if (f_jsXMLDOMProto != NULL)
		{
			JS_RemoveRoot(g_JavascriptContext, &f_jsXMLDOMProto);
			f_jsXMLDOMProto = NULL;
		}

#endif



#ifdef JS_SOUNDCLIP_SUPPORTED
		if (f_jsobjSoundClipProto != NULL)
		{
			JS_RemoveRoot(g_JavascriptContext, &f_jsobjSoundClipProto);
			f_jsobjSoundClipProto = NULL;
		}
#endif
#ifdef JSDOM_SUPPORTED
        if (f_jsobjDOMDocumentProto != NULL)
        {
			JS_RemoveRoot(g_JavascriptContext, &f_jsobjDOMDocumentProto);
            f_jsobjDOMDocumentProto = NULL;
        }
        if (f_jsobjDOMNodeProto != NULL)
        {
            JS_RemoveRoot(g_JavascriptContext, &f_jsobjDOMNodeProto);
            f_jsobjDOMNodeProto = NULL;
        }
        if (f_jsobjDOMNodeListProto != NULL)
        {
            JS_RemoveRoot(g_JavascriptContext, &f_jsobjDOMNodeListProto);
            f_jsobjDOMNodeListProto = NULL;
        }
        if (f_jsobjDOMNamedNodeMapProto != NULL)
        {
            JS_RemoveRoot(g_JavascriptContext, &f_jsobjDOMNamedNodeMapProto);
            f_jsobjDOMNamedNodeMapProto = NULL;
        }
#endif /* JSDOM_SUPPORTED */
#ifdef JSIVG_SUPPORTED
		if (f_jsobjIVGProto != NULL)
		{
            JS_RemoveRoot(g_JavascriptContext, &f_jsobjIVGProto);
            f_jsobjIVGProto = NULL;
		}
#ifdef JSIVGCS_SUPPORTED
        if (f_jsobjIVGCaStatusProto != NULL)
        {
            CloseJSiVGCaStatusClass();
            JS_RemoveRoot(g_JavascriptContext, &f_jsobjIVGCaStatusProto);
            f_jsobjIVGCaStatusProto = NULL;
        }
#ifdef JSIVGPO_SUPPORTED
        if (f_jsobjIVGPurchOptProto != NULL)
        {
            JS_RemoveRoot(g_JavascriptContext, &f_jsobjIVGPurchOptProto);
            f_jsobjIVGPurchOptProto = NULL;
        }
#endif /* JSIVGPO_SUPPORTED */
#endif /* JSIVGCS_SUPPORTED */
#ifdef JSIVGCD_SUPPORTED
		if (f_jsobjIVGControlledDataProto != NULL)
		{
            JS_RemoveRoot(g_JavascriptContext, &f_jsobjIVGControlledDataProto);
            f_jsobjIVGControlledDataProto = NULL;
		}
#endif /* JSIVGCD_SUPPORTED */
#endif /* JSIVG_SUPPORTED */

#ifdef FEATURE_IP_SUPPORT
        if (f_jsobjSocket != NULL)
        {
            JS_RemoveRoot(g_JavascriptContext, &f_jsobjSocket);
            f_jsobjSocket = NULL;
            /* remove all the socket Related data structure */
            APISocket_CloseAll();
        }

        if (f_jsobjNBSocket != NULL)
        {
            JS_RemoveRoot(g_JavascriptContext, &f_jsobjNBSocket);
            f_jsobjNBSocket = NULL;
            /* remove all the socket Related data structure */
            APISocket_CloseAll();
        }
#endif /* FEATURE_IP_SUPPORT */

        if (f_jsobjNavigator != NULL)
        {
            JS_RemoveRoot(g_JavascriptContext, &f_jsobjNavigator);
            f_jsobjNavigator = NULL;
        }
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
        if (f_jsobjBlink != NULL)
        {
            JS_RemoveRoot(g_JavascriptContext, &f_jsobjBlink);
            f_jsobjBlink = NULL;
        }
#endif
#ifdef JSMODEM_SUPPORTED
        if (f_jsobjModem != NULL)
        {
            JS_RemoveRoot(g_JavascriptContext, &f_jsobjModem);
            f_jsobjModem = NULL;
        }
#endif
#ifdef JSVOD_SUPPORTED
        if (f_jsobjVOD != NULL)
        {
            JS_RemoveRoot(g_JavascriptContext, &f_jsobjVOD);
            f_jsobjVOD = NULL;
        }
        if (f_jsobjVODStream != NULL)
        {
            JS_RemoveRoot(g_JavascriptContext, &f_jsobjVODStream);
            f_jsobjVODStream = NULL;
        }
#endif
        if (f_jsobjScreen != NULL)
        {
            JS_RemoveRoot(g_JavascriptContext, &f_jsobjScreen);
            f_jsobjScreen = NULL;
        }
        if (f_jsobjHistory != NULL)
        {
            JS_RemoveRoot(g_JavascriptContext, &f_jsobjHistory);
            f_jsobjHistory = NULL;
        }
#ifndef DIRECTV
		if (f_jsobjServiceEnquiry != NULL)
		{
            JS_RemoveRoot(g_JavascriptContext, &f_jsobjServiceEnquiry);
            f_jsobjServiceEnquiry = NULL;
		}
#endif /*DIRECTV*/
		if (f_jsobjServiceEvent != NULL)
		{
            JS_RemoveRoot(g_JavascriptContext, &f_jsobjServiceEvent);
            f_jsobjServiceEvent = NULL;
		}
		if (f_jsobjKeyboard != NULL)
		{
            JS_RemoveRoot(g_JavascriptContext, &f_jsobjKeyboard);
            f_jsobjKeyboard = NULL;
		}
        if (f_jsobjAppMgr!= NULL)
		{
			        JS_ClearScope(g_JavascriptContext,f_jsobjAppMgr);
            		JS_RemoveRoot(g_JavascriptContext, &f_jsobjAppMgr);
            		f_jsobjAppMgr = NULL;
		}

		JSAppMgr_DestroyAppMgrObj();

		JS_ClearScope(g_JavascriptContext,f_jsobjWindowProto); /* do this only for appmgr obj so that finalizer is called */
		JS_RemoveRoot(g_JavascriptContext, &f_jsobjWindowProto);
		f_jsobjWindowProto = NULL;

		JS_DestroyContext(g_JavascriptContext);
		g_JavascriptContext=NULL;

		JS_DestroyRuntime(f_jsRuntime);
		f_jsRuntime=NULL;

#ifdef JAVASCRIPT_ALERTBOX_OPTIMIZATION
		/* Destroying Alert Box semaphore */
        if (AlertWaitSem != NULL)
    		OSSemDestroy(AlertWaitSem) ;
#endif /* JAVASCRIPT_ALERTBOX_OPTIMIZATION  */

		/* Now _really_ shutdown the JS engine! */
		JS_ShutDown();

        /* Now shutdown any use of daVinci for the purposes of dynamic images.
           This has to be done after JS_DestroyContext() otherwise we could
           have a number of remaining JS image objects that reference daVinci
           canvases. We would get a crash if daVinci is shutdown before these
           canvases are destroyed. */
        JSImage_ShutdownDavinci();

	}

	f_JSCallbackCount = 0;

	f_JSCurrentScriptFrame = NULL;
}

/*****************************************************************************
*
* Function Name :   StoreJavaScriptSource
* Description   :   Read Javascript code from html page into local buffer
*                   Code must be terminated with the </script tag on a line of its own
*                   followed by the closing >
*                   /script must be all upper or lower case
*                   Comment embedded script <!-- and //--> must be on their own lines
*
* Parameters    :
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS StoreJavaScriptSource(FRAME *frame)
{
    UBYTE *lptr;
    UBYTE *p;
    USHORT *uszJSBuffer=NULL;
    STATUS status=OK;
    jsval rval;

    if (!frame)
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("Error: Trying to process Javascript in a null frame.");
#endif
        return ERROR; /* ERROR! */
    }

#ifdef OUTPUT_PROFILE_TIMING
    DEBUG_OutputProfileTiming("StoreJavaScriptSource IN");
#endif

    lptr = frame->content_obj->data_ptr;
    /* remove all leading whitespace */
    while ((*lptr==' ') || (*lptr=='\t') || (*lptr=='\r') || (*lptr=='\n'))
    {
        lptr++;
    }
    /* if first line is an HTML comment, remove this as well */
    if (!strcmp((char *)lptr, "<!--"))
    {
        p=(UBYTE *)strchr((char *)lptr, '\n');
        if (p)
        {
            lptr = p+1;
        }
    }
    /* find the end of script tag, but leave lptr at the start of the javascript source */
    p=(UBYTE *)strstr((char *)lptr, "</");
    while(p && ((UBYTE)(p-lptr)<(frame->content_obj->size + 9)))
    {
		/* ST080801: CQ3636 */
        if (StringsEqualNoCaseMaxLen((UBYTE*)"script>", (p+2), 7))
        {
            break;
        }
        /* if not found, try next tag */
        p = (UBYTE *)strstr((char *)(p+2), "</");
    }
    if (!p)
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("Error: End of JavaScript, </script> tag, not found.");
#endif
        return ERROR; /* no end of script tag! */
    }

    frame->content_obj->data_ptr = p+9; /* 9 is length of "script>" */

    /* Copy the script into a buffer so that we only pass in the Javascript code, not including any HTML */
    /* NOTE: Can't just NULL terminate here because the data could be in flash - not writable!! */

    uszJSBuffer = BROWSER_malloc((size_t)((p - lptr + 1)*sizeof(USHORT)));
    if (uszJSBuffer)
    {
		ULONG idx, len = (p-lptr);

		for ( idx = 0; idx < len; idx ++ )
		{
			uszJSBuffer[idx] = (USHORT)lptr[ idx ];
		}
		uszJSBuffer[len] = 0;

        /* Abort JS if display_page_allowed is FALSE */
        if (display_page_allowed)
        {
            if (!frame->jsobjWindow)
            {
                CreateJSWindowObject(g_JavascriptContext, frame);
            }
            status = ExecuteJavaScriptUCSource(frame, frame->szSrc, frame->jsobjWindow, uszJSBuffer, len, &rval);
        }

        BROWSER_free(uszJSBuffer);
    }
    else
    {
        Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CompileJavaScriptSourceFile: szJSBuffer");
    }

#ifdef REPORT_WARNINGS
    if (status!=OK)
    {
        Browser_ReportWarning("An error occurred while processing Javascript source\n");
    }
#endif

#ifdef OUTPUT_PROFILE_TIMING
    DEBUG_OutputProfileTiming("StoreJavaScriptSource OUT");
#endif

    return status;
}

/*****************************************************************************
*
* Function Name :   SetJavaScriptVersion
* Description   :   Set the JavaScript version
*
*
* Parameters    :   A string describing the required JavaScript version (or NULL for default version)
*
* Changes       :
* Returns       :
*
*****************************************************************************/
void SetJavaScriptVersion(UBYTE *szJavascriptVersion)
{
    JSVersion javascriptVersion=JSVERSION_DEFAULT;

    if (szJavascriptVersion && *szJavascriptVersion)
    {
        if(!strcmp((char *)szJavascriptVersion, "JAVASCRIPT1.0"))
        {
            javascriptVersion=JSVERSION_1_0;
        }
        else if(!strcmp((char *)szJavascriptVersion, "JAVASCRIPT1.1"))
        {
            javascriptVersion=JSVERSION_1_1;
        }
        else if(!strcmp((char *)szJavascriptVersion, "JAVASCRIPT1.2"))
        {
            javascriptVersion=JSVERSION_1_2;
        }
        else if(!strcmp((char *)szJavascriptVersion, "JAVASCRIPT1.3"))
        {
            javascriptVersion=JSVERSION_1_3;
        }
        else if(!strcmp((char *)szJavascriptVersion, "JAVASCRIPT1.4"))
        {
            javascriptVersion=JSVERSION_1_4;
        }
        else if(!strcmp((char *)szJavascriptVersion, "JAVASCRIPT1.5"))
        {
            javascriptVersion=JSVERSION_1_5;
        }
    }

    if (g_JavascriptContext)
    {
        JS_SetVersion(g_JavascriptContext, javascriptVersion);
    }
}

/*****************************************************************************
*
* Function Name :   ExecuteJavaScriptSource
* Description   :   Compile and execute the javascript code in the given JS obj
*
*
* Parameters    :   The owner frame, the owner object URL, JS obj and the javascript source code
*                   Pointer to a jsval for the return code from the executed script
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS ExecuteJavaScriptSource(FRAME *frame, UBYTE *szFrameSrc, JSObject *obj, const UBYTE *script, jsval *rval)
{
    STATUS status = ERROR;
    *rval=JSVAL_VOID;

/* From JSAPI.H:
 * NB: you must use JS_NewScriptObject and root a pointer to its return value
 * in order to keep a JSScript and its atoms safe from garbage collection after
 * creating the script via JS_Compile* and before a JS_ExecuteScript* call.
 * E.g., and without error checks:
 *
 *    JSScript *script = JS_CompileFile(cx, global, filename);
 *    JSObject *scrobj = JS_NewScriptObject(cx, script);
 *    JS_AddNamedRoot(cx, &scrobj, "scrobj");
 *    do {
 *        jsval result;
 *        JS_ExecuteScript(cx, global, script, &result);
 *        JS_GC();
 *    } while (!JSVAL_IS_BOOLEAN(result) || JSVAL_TO_BOOLEAN(result));
 *    JS_RemoveRoot(cx, &scrobj);
 */
#ifdef OUTPUT_PROFILE_TIMING
    DEBUG_OutputProfileTiming("ExecuteJavaScriptSource IN");
#endif

	f_JSCallbackCount = 0;
	f_JSCurrentScriptFrame = frame;

    if (g_JavascriptContext && obj)
    {
        JSScript *js_script = NULL;
        static JSObject *scrobj = NULL;
        js_script = JS_CompileScript(g_JavascriptContext, obj, (const char *)script, strlen((char *)script), (const char *)szFrameSrc, 0);
        if( js_script && g_JavascriptContext) /* g_JavascriptContext may not be valid if compilescript failed */
        {
            scrobj = JS_NewScriptObject(g_JavascriptContext, js_script);
            if (scrobj != NULL)
            {
                JS_AddRoot(g_JavascriptContext,&scrobj);
                if (JS_ExecuteScript(g_JavascriptContext, obj, js_script, rval))
                {
                    status = OK;
                }
				JS_ClearScope(g_JavascriptContext, scrobj);
                JS_RemoveRoot(g_JavascriptContext, &scrobj);
                JS_GC(g_JavascriptContext);
            }
        }
    }

#ifdef OUTPUT_PROFILE_TIMING
    DEBUG_OutputProfileTiming("ExecuteJavaScriptSource OUT");
#endif

    return status;
}

/*****************************************************************************
*
* Function Name :   ExecuteJavaScriptUCSource
* Description   :   Compile and execute the javascript code in the given JS obj
*
* This is a copy of the above routine "ExecuteJavaScriptSource" except the
* source string has already been expanded into 16 bit character so we don't
* need an intermediate buffer.
*
*****************************************************************************/
STATUS ExecuteJavaScriptUCSource(FRAME *frame, UBYTE *szFrameSrc, JSObject *obj, const USHORT *script, ULONG length, jsval *rval)
{
    STATUS status = ERROR;
    *rval=JSVAL_VOID;

#ifdef OUTPUT_PROFILE_TIMING
    DEBUG_OutputProfileTiming("ExecuteJavaScriptUCSource IN");
#endif

	f_JSCallbackCount = 0;
	f_JSCurrentScriptFrame = frame;

    if (g_JavascriptContext && obj)
    {
        JSScript *js_script = NULL;
        static JSObject *scrobj = NULL;
        js_script = JS_CompileUCScript(g_JavascriptContext, obj, (const jschar *)script, (size_t)length, (const char *)szFrameSrc, 0);
        if( js_script && g_JavascriptContext) /* g_JavascriptContext may not be valid if compilescript failed */
        {
            scrobj = JS_NewScriptObject(g_JavascriptContext, js_script);
            if (scrobj != NULL)
            {
                JS_AddRoot(g_JavascriptContext,&scrobj);
                if (JS_ExecuteScript(g_JavascriptContext, obj, js_script, rval))
                {
                    status = OK;
                }
				JS_ClearScope(g_JavascriptContext, scrobj);
                JS_RemoveRoot(g_JavascriptContext, &scrobj);
                JS_GC(g_JavascriptContext);
            }
        }
    }

#ifdef OUTPUT_PROFILE_TIMING
    DEBUG_OutputProfileTiming("ExecuteJavaScriptUCSource OUT");
#endif

    return status;
}

/*****************************************************************************
*
* Function Name :   CallJSFunction
* Description   :   A wrapper around JS_CallFunction to enable us to track all Javascript calls
*
*
* Parameters    :
*
* Changes       :
* Returns       :   JSBool
*
*****************************************************************************/
JSBool CallJSFunction(FRAME *frame, JSContext *cx, JSObject *obj, JSFunction *fun, uintN argc,
						jsval *argv, jsval *rval)
{
	f_JSCallbackCount = 0;
	f_JSCurrentScriptFrame = frame;

	return (JS_CallFunction(cx, obj, fun, argc, argv, rval));
}

/*****************************************************************************
*
* Function Name :   CallJSFunctionValue
* Description   :   A wrapper around JS_CallFunctionValue to enable us to track all Javascript calls
*
*
* Parameters    :
*
* Changes       :
* Returns       :   JSBool
*
*****************************************************************************/
JSBool CallJSFunctionValue(FRAME *frame, JSContext *cx, JSObject *obj, jsval fval, uintN argc,
							jsval *argv, jsval *rval)
{
	f_JSCallbackCount = 0;
	f_JSCurrentScriptFrame = frame;

	return (JS_CallFunctionValue(cx, obj, fval, argc, argv, rval));
}

/*****************************************************************************
*
* Function Name :   CheckJSSecurityPrivilege
* Description   :   Check what current Javascript script is allowed to do
*
*
* Parameters    :   Security privilege to check
*
* Changes       :
* Returns       :   JSBool
*
*****************************************************************************/
BOOLEAN CheckJSSecurityPrivilege(ULONG security_privilege)
{
	BOOLEAN rc = FALSE;	/* Assume failed */
	URL_SCHEME_TYPE url_scheme_type;

	if ( f_JSCurrentScriptFrame )
	{
		SplitURL(f_JSCurrentScriptFrame->szSrc, &url_scheme_type, NULL, NULL, NULL, NULL, NULL, NULL);

		switch(security_privilege)
		{
			case SP_MODEM_PARAM_CHANGE: /* can we change the modem parameters? */
				switch( url_scheme_type )
				{
					case URL_SCHEME_HTTP:	rc = FALSE; break;
					case URL_SCHEME_HTTPS:	rc = FALSE; break;
					default:				rc = TRUE;  break;
				}
				break;
			case SP_UNKNOWN: /* unknown privilege - assume failure! */
			default:
				rc = FALSE;
				break;
		}
	}
	return(rc);
}

/*****************************************************************************
*
* Function Name : GetCurrentJSFrame
* Description   : Gets the frame that is currently executing JavaScript source
*
* Arguments     :
* Modifies      :
* Returns       : Pointer to a frame or NULL if no such frame
*
*****************************************************************************/
FRAME *GetCurrentJSFrame(void)
{
    return f_JSCurrentScriptFrame;
}

/*****************************************************************************
*
* Function Name :   LoadJavaScriptSourceFile
* Description   :   Request that the JavaScript source file be loaded.
*
* Parameters    :   frame, background image URL
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS LoadJavaScriptSourceFile(FRAME *frame, UBYTE *js_url)
{
    STATUS status=ERROR;

    if (frame)
    {
        UBYTE full_name[MAX_HREF+1];
        CONTENT_OBJ *content_obj;

        ResolveURL(frame, js_url, full_name);

        content_obj = RequestContentObject(full_name, CT_JAVASCRIPT);
        if (content_obj!=NULL) /* have actually found reference */
        {
            content_obj->frame = frame;
            status = OK;
        }
    }

    return(status);
}

/*****************************************************************************
*
* Function Name : JavaScriptHandleError
* Description   : Calls the JavaScript error handler setup for the JS window
*                 object.  Returns TRUE if the error is handled OK.
*
*                 IMPORANT (WG - CQ4968): Fatal JavaScript errors SHOULD NOT
*                 be reported to this routine e.g. out of memory, stack
*                 overflow, bad byte code etc...
*
* Parameters    : FRAME *, USHORT, UBYTE *, UBYTE *, USHORT
* Changes       :
* Returns       : BOOLEAN
*
*****************************************************************************/
BOOLEAN JavaScriptHandleError(FRAME *frame, USHORT errNo, UBYTE *szDescription,
                              UBYTE *szUrl, USHORT lineNo)
{
	BOOLEAN bHandled = FALSE;
    FRAME *handlerFrame = NULL;
	JSBool jsbSuccess = JS_FALSE;
    BOOLEAN bFoundHandler = FALSE;
    jsval handler=0;
	static BOOLEAN bAlreadyInFunc = FALSE; /* to protect against recursive callbacks with errors during errors in JS */

    /* WG - CQ4968.  Any fatal JavaScript errors SHOULD NOT be
       reported to this routine e.g. out of memory */
	if (frame && !bAlreadyInFunc)
	{
		bAlreadyInFunc = TRUE;

        /* Search for a JS onerror handler starting
           from the current frame upwards */
        handlerFrame = frame;

        do
        {
            /* If the frame has a JS window object */
            if (handlerFrame->jsobjWindow)
            {
                /* Attempt to get the onerror window property */
                jsbSuccess = JS_GetProperty(g_JavascriptContext, handlerFrame->jsobjWindow,
                    "onerror", &handler);

                /* If we managed to retrieve the onerror property
                   and it is a JS function */
                if ((jsbSuccess == JS_TRUE) &&
                    JSVAL_IS_FUNCTION(g_JavascriptContext, handler))
                {
                    bFoundHandler = TRUE;
                }
            }
            handlerFrame = handlerFrame->parent;
        }
        while (handlerFrame && !bFoundHandler);

		/* If the property exists and is a function */
		if (bFoundHandler)
		{
			UBYTE *szErrorType = NULL;
			jsval argv[4], retVal;
			int i;

			/* Determine the type of error */
 			switch(errNo)
			{
				case ERROR_NO_MEMORY_LEFT:
					szErrorType = (UBYTE *)"memory";
					break;

				case ERROR_JAVASCRIPT:
					szErrorType = (UBYTE *)"javascript";
					break;

				case ERROR_FILE_NOT_FOUND:
					szErrorType = (UBYTE *)"file_not_found";
					break;

				case ERROR_FILE_OPEN_ERROR:
					szErrorType = (UBYTE *)"file_open";
					break;

				case ERROR_HTML_TAG_ERROR:
					szErrorType = (UBYTE *)"html";
					break;

                /* HTTP error codes */
                case ERROR_HTTP_BAD_REQUEST:
                    szErrorType = (UBYTE *)"http_bad_request";
                    break;

                case ERROR_HTTP_ACCESS_FORBIDDEN:
                    szErrorType = (UBYTE *)"http_access_forbidden";
                    break;

                case ERROR_HTTP_CONTENT_NOT_FOUND:
                    szErrorType = (UBYTE *)"http_content_not_found";
                    break;

                case ERROR_HTTP_CONTENT_GONE:
                    szErrorType = (UBYTE *)"http_content_gone";
                    break;

                case ERROR_HTTP_SERVER_ERROR:
                    szErrorType = (UBYTE *)"http_server_error";
                    break;

				/* Unknown error */
 				default:
					szErrorType = (UBYTE *)"unknown";
					break;
			}

			/* Initialise arguments list for the error handler */
 			for (i = 0; i < 4; i++)
			{
				argv[i] = 0;
			}

			/* Description */
 			if (szDescription)
			{
				JSString *description = JS_NewStringCopyZ(g_JavascriptContext, (char *)szDescription);
				argv[0] = STRING_TO_JSVAL(description);
			}

			/* URL */
 			if (szUrl)
			{
				JSString *url = JS_NewStringCopyZ(g_JavascriptContext, (char *)frame->szSrc);
				argv[1] = STRING_TO_JSVAL(url);
			}

			/* Line number */
 			argv[2] = INT_TO_JSVAL(lineNo);

			/* Error type */
 			if (szErrorType)
			{
				JSString *type = JS_NewStringCopyZ(g_JavascriptContext, (char *)szErrorType);
				argv[3] = STRING_TO_JSVAL(type);
			}

			/* Call JS error handler with arguments */
			jsbSuccess = CallJSFunctionValue(frame, g_JavascriptContext, frame->jsobjWindow, handler, 4, argv, &retVal);

			/* Handler called OK */
			if (jsbSuccess == JS_TRUE)
			{
				/* Use return value */
				bHandled = (BOOLEAN) JSVAL_TO_BOOLEAN(retVal);
			}
		}
		bAlreadyInFunc = FALSE;
	}
	return bHandled;
}

/*****************************************************************************
*
* Function Name :   HandleJSBranchCallback
* Description   :   Handle branch callback from Javascript engine to stop infinite loops
*
* Parameters    :
* Changes       :
* Returns       :   JS_TRUE is branching can continue, JS_FALSE is script is to be stopped immediately
*
*****************************************************************************/
static JSBool HandleJSBranchCallback(JSContext *cx, JSScript *script)
{
	/* Filter out most of the calls to this callback */
	if (++f_JSCallbackCount & MAYBE_GC_BRANCH_COUNT_MASK)
		return JS_TRUE;

	/* Run the GC if we get this far. */
	JS_MaybeGC(cx);

	/* Filter out most of the calls to this callback that make it this far */
	if (f_JSCallbackCount & MAYBE_STOP_BRANCH_COUNT_MASK)
		return JS_TRUE;

	/* If we get here we're most likely executing an infinite loop in JS, so we'll stop the script! */

#ifdef REPORT_WARNINGS
	Browser_ReportWarning("Stopping possibly infinite Javascript loop after %d iterations\n", MAYBE_STOP_BRANCH_COUNT_MASK);
#endif

	return JS_FALSE;
}

/*****************************************************************************
*
* Function Name : GetCurrentJSURL
* Description   : Gets the URL of the HTML frame where JavaScript was last
*                 interpreted
*
* Arguments     :
* Modifies      :
* Returns       : URL string of HTML frame if successful or NULL otherwise
*
*****************************************************************************/
UBYTE *GetCurrentJSURL(void)
{
    UBYTE *rval = (f_JSCurrentScriptFrame != NULL) ? f_JSCurrentScriptFrame->szSrc : NULL;

    return rval;
}
#ifdef JAVASCRIPT_ALERTBOX_OPTIMIZATION
/*****************************************************************************
*
* Function Name : JavaScript_AlertBox_Sem_Pend
* Description   : Blockking call which pends on Alert Box semaphore
*                  This is used for optimization of alert box timeout calculation where do-while loop was
*                  executing with each OS tick. Now with optimization changes, a timer would be created
*                  with one second timeout and do-while loop will pend on Alert Box semaphore using
*                  this function call.
*
* Arguments     :
* Modifies      :
* Returns       : Nothing
*
*****************************************************************************/
void JavaScript_AlertBox_Sem_Pend (void)
{
    if (AlertWaitSem != NULL)
     	OSSemPend(AlertWaitSem, 0, &Alerterr) ;
}

/*****************************************************************************
*
* Function Name : JavaScript_AlertBox_Sem_Post
* Description   : Release the semaphore which is blocked by JavaScript_AlertBox_Sem_Pend()
*
* Arguments     :
* Modifies      :
* Returns       : Nothing
*
*****************************************************************************/
void JavaScript_AlertBox_Sem_Post(void)
{
    if (AlertWaitSem != NULL)
      OSSemPost(AlertWaitSem);
}
#endif /*JAVASCRIPT_ALERTBOX_OPTIMIZATION */

