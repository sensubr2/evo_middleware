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
*  Task/Module Name    :  Browser event handler
*  File Name           :  brevhdnl.c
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
*  $Revision:   1.183  $$Author:   amits  $$Date:   Mar 05 2007 15:04:46  $
*
******************************************************************************/

#include <string.h>

#include "brow_cfg.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#include "xtv1_037.h"
#endif
#include "apitype.h"
#include "apiinit.h"
#include "apievent.h"
#include "apiofs.h"
#include "apigui.h"
#include "api_ieng.h"
#include "apirtc.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "appmgrevent.h"

#include "jsapi.h"

#include "brow_lib.h"

#include "frame.h"
#include "actobj.h"
#include "contobj.h"
#include "browser.h"
#include "page.h"
#include "history.h"
#include "events.h"
#include "eventhdl.h"
#include "image.h"
#include "bg_image.h"
#include "fontman.h"
#include "htmlpars.h"
#include "timer.h"
#include "htmltag.h"
#include "css.h"
#include "bpalette.h"
#include "hourglas.h"
#include "browser.h"
#include "javascr.h"
#include "jssievnt.h"
#include "jssienq.h"

#include "appmgr.h"

#ifdef FEATURE_IP_SUPPORT
    #include "api_soc.h"
    #include "jssocket.h"
#endif /* FEATURE_IP_SUPPORT */

#ifdef JS_SOUNDCLIP_SUPPORTED
	#include "sndclip.h"
#endif

#ifdef JSMODEM_SUPPORTED
	#include "jsmodem.h"
#endif

#ifdef JSVOD_SUPPORTED
	#include "jsvod.h"
#endif

#ifdef JSDOM_SUPPORTED
    #include "jsddoc.h"
#endif

#ifdef JSIVG_SUPPORTED
#include "n3t309.h"
#include "apicagen.h"
#include "apicaprv.h"
#endif

#ifdef SUBTITLE_FINGERPRINT_SUPPORTED
#include "graphobj.h"
#endif /* SUBTITLE_FINGERPRINT_SUPPORTED */

#ifdef KEY_TRANSLATION_REQUIRED
#include "mapkey.h"
#endif

#include "apiprov.h"
#include "apidld.h"
#include "apicontext.h"
#include "api_ffs.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"


#include "storage.h"
#include "system.h"
#include "states.h"


#ifdef FEATURE_XMLDOM_PARSER
extern STATUS XMLDOM_FileAcquired( CONTENT_OBJ *obj);
extern STATUS XMLDOM_FileNotAcquired( CONTENT_OBJ *obj);

#endif /* FEATURE_XMLDOM_PARSER*/

static void attemptExit(BOOLEAN exitToiPG);

/* Define event handlers here */
#ifdef FEATURE_IP_SUPPORT
STATUS JSNBSocketHandler(ULONG event, void *payload);
#endif /*FEATURE_IP_SUPPORT*/
static STATUS BrowserEvent_KeyPress(ULONG event, void *payload);

#ifdef FEATURE_RCU_LOW_BATTERY
static STATUS BrowserLowBatteryHandler(ULONG event, void *payload);
#endif /* FEATURE_RCU_LOW_BATTERY */

static STATUS BrowserEvent_BackKey(ULONG event, void *payload);

static STATUS BrowserEvent_ObjectAcquired(ULONG event, void *payload);
static STATUS ProcessObjectAcquired(ULONG event, void *payload);
static STATUS BrowserEvent_ObjectNotAcquired(ULONG event, void *payload);
static STATUS BrowserEvent_ObjectUpdated(ULONG event, void *payload);
static STATUS BrowserEvent_CommLinkStatus(ULONG event, void *payload);

static STATUS BrowserEvent_SecondTick(ULONG event, void *payload);
static STATUS BrowserEvent_MarkerEvent(ULONG event, void *payload);

static STATUS BrowserEvent_Standby(ULONG event, void *payload);

#ifdef JSDOM_SUPPORTED
static STATUS BrowserEvent_DomDataReady(ULONG event, void *payload);
static STATUS BrowserEvent_DomDataNotFound(ULONG event, void *payload);
static STATUS BrowserEvent_DomContentChanged(ULONG event, void *payload);
static STATUS BrowserEvent_DomDocumentChanged(ULONG event, void *payload);
static STATUS BrowserEvent_DomOutOfMemory(ULONG event, void *payload);
#endif

#ifdef JSIVG_SUPPORTED
static STATUS BrowserEvent_IvgCaStatus(ULONG event, void *payload);
static STATUS BrowserEvent_IvgConfigChange(ULONG event, void *payload);
static STATUS BrowserEvent_IvgBmailStatus(ULONG event, void *payload);
#ifdef FEATURE_APPLICATION_SIGNING
static STATUS BrowserHashfileStatusHandler(ULONG event, void *payload);
#endif /*FEATURE_APPLICATION_SIGNING*/
#endif /* JSIVG_SUPPORTED */

static STATUS BrowserEvent_ComponentStatus(ULONG event, void *payload);

#ifdef SUBTITLE_FINGERPRINT_SUPPORTED
static STATUS BrowserEvent_DisplayGraphicObject(ULONG event, void *payload);
static STATUS BrowserEvent_RemoveGraphicObject(ULONG event, void *payload);
#endif /* SUBTITLE_FINGERPRINT_SUPPORTED */

#ifdef KEY_TRANSLATION_REQUIRED
static ULONG GetMappedKey(ULONG event);
#endif
static USHORT GetPayloadErrorCode(STATUS plStatus);


/* Handler Events */
static STATUS BrowserEvent_OFSHandler(ULONG event,void *payload);
#ifdef JSDOM_SUPPORTED
static STATUS JSDOMEventHandler(ULONG event,void *payload);
#endif
#ifdef SUBTITLE_FINGERPRINT_SUPPORTED
static STATUS BrowserEvent_GraphicObjectEventHandler(ULONG event,void *payload);
#endif

#define EV_IR_KEYBOARD		 		 				0x00080600UL
#define EVENT_KEYBOARD_MASK		 				0xFFFFFF00UL

#define EV_OFS						 				0x000A0000UL
#define EVENT_OFS_MASK				 				0xFFFF0000UL

#define EV_GRAPHIC_OBJECT			 				0x00020000UL
#define EVENT_GRAPHIC_OBJECT_MASK 				0xFFFF0000UL

/* NOTE: All the events related to OFS should be in BrowserEvent_OFSHandler
		All the DOM related events should be in EV_DOM if introduced at later time */
static const EVENTHDL browser_event_handler_list[] =
{
#ifndef FEATURE_MULTI_PROC_SYSTEM
    {EV_TICK_SECOND,                          EVENT_MASK_NONE,    BrowserEvent_SecondTick},
    /* OFS events: */
    {EV_OFS,								 EVENT_OFS_MASK,	BrowserEvent_OFSHandler},
	/* Events that cannot be overridden by Browser/JavaScript */
    {EV_IR_KEY_STANDBY,                     EVENT_MASK_NONE,    BrowserEvent_Standby},
    {EV_FP_KEY_STANDBY,                     EVENT_MASK_NONE,    BrowserEvent_Standby},

#ifdef FEATURE_RCU_LOW_BATTERY
    {EV_IR_KEY,                  EV_IR_KEY_MASK,     BrowserLowBatteryHandler},
    {EV_IR_APPLICATION_KEY,      EV_IR_KEY_MASK,     BrowserLowBatteryHandler},
#endif /* FEATURE_RCU_LOW_BATTERY */

    /* Events which can be trapped/handled by JavaScript before being passed onto the Browser: */
    {EV_KEY,                                     EV_KEY_MASK,     BrowserEvent_KeyPress},	/*CQ#191743*/
    /* Handle the keyboard keys for use in text areas */
    {EV_IR_KEYBOARD,                 EVENT_KEYBOARD_MASK,    BrowserEvent_KeyPress},
    {EV_IR_KEYBOARD_KEY_BASE,                  EV_IR_KEYBOARD_MASK,BrowserEvent_KeyPress},

#ifdef INCLUDE_XTV
    {EV_XTV_SEGMENT_START,              EVENT_MASK_NONE,    FireJavascriptEvent},
    {EV_XTV_SEGMENT_END,                  EVENT_MASK_NONE,    FireJavascriptEvent},
#endif

/* Events which are _always_ passed onto the Browser: */
    {EV_MARKER,                                    EVENT_MASK_NONE,    BrowserEvent_MarkerEvent},
#ifdef STILLPLANE_SUPPORTED
    {EV_DRAW_STILL_PICT_STATUS,       EVENT_MASK_NONE,    Image_HandleDecodeStatus},
#endif
    {EV_COMPONENT_STATUS,                           EVENT_MASK_NONE,    BrowserEvent_ComponentStatus},

    /* DOM events */
#ifdef JSDOM_SUPPORTED
    {EV_DOM,		EVENT_DOM_MASK,	JSDOMEventHandler},
#endif

#ifdef JSIVG_SUPPORTED
#ifdef FEATURE_IVG
    {EV_CA_IVG_STATUS,                             EVENT_MASK_NONE,    BrowserEvent_IvgCaStatus},
    {EV_IVG_CONFIG_CHANGE,                     EVENT_MASK_NONE,    BrowserEvent_IvgConfigChange},
    {EV_CA_EMAIL_CHANGE_IN_STATUS,       EVENT_MASK_NONE,    BrowserEvent_IvgBmailStatus},
#endif
#ifdef FEATURE_APPLICATION_SIGNING
    /* application signing handler*/
	{EV_IENG_HASHFILE_STATUS,            EVENT_MASK_NONE,    BrowserHashfileStatusHandler},
#endif /*FEATURE_APPLICATION_SIGNING*/
#endif

	/* VOD events */
#ifdef JSVOD_SUPPORTED
    {EV_VOD_BASE,                        EV_VOD_MASK,        JSVOD_BrowserEvent},
#endif

    /* Subtitle and fingerprinting events */
#ifdef SUBTITLE_FINGERPRINT_SUPPORTED
    {EV_GRAPHIC_OBJECT,           EVENT_GRAPHIC_OBJECT_MASK,    BrowserEvent_GraphicObjectEventHandler},
#endif
    {EV_NONE,                            EVENT_MASK_NONE,    NULL}
#else /* FEATURE_MULTI_PROC_SYSTEM */
    {EV_TICK_SECOND,                          EVENT_MASK_NONE,    BrowserEvent_SecondTick, NULL},
    /* OFS events: */
    {EV_OFS,								 EVENT_OFS_MASK,	BrowserEvent_OFSHandler, NULL},
	/* Events that cannot be overridden by Browser/JavaScript */
    {EV_IR_KEY_STANDBY,                     EVENT_MASK_NONE,    BrowserEvent_Standby, NULL},
    {EV_FP_KEY_STANDBY,                     EVENT_MASK_NONE,    BrowserEvent_Standby, NULL},

#ifdef FEATURE_RCU_LOW_BATTERY
    {EV_IR_KEY,                  EV_IR_KEY_MASK,     BrowserLowBatteryHandler, NULL},
    {EV_IR_APPLICATION_KEY,      EV_IR_KEY_MASK,     BrowserLowBatteryHandler, NULL},
#endif /* FEATURE_RCU_LOW_BATTERY */

    /* Events which can be trapped/handled by JavaScript before being passed onto the Browser: */
    {EV_KEY,                                     EV_KEY_MASK,     BrowserEvent_KeyPress, NULL},	/*CQ#191743*/
    /* Handle the keyboard keys for use in text areas */
    {EV_IR_KEYBOARD,                 EVENT_KEYBOARD_MASK,    BrowserEvent_KeyPress, NULL},
    {EV_IR_KEYBOARD_KEY_BASE,                  EV_IR_KEYBOARD_MASK,BrowserEvent_KeyPress, NULL},

#ifdef INCLUDE_XTV
    {EV_XTV_SEGMENT_START,              EVENT_MASK_NONE,    FireJavascriptEvent, NULL},
    {EV_XTV_SEGMENT_END,                  EVENT_MASK_NONE,    FireJavascriptEvent, NULL},
#endif

/* Events which are _always_ passed onto the Browser: */
    {EV_MARKER,                                    EVENT_MASK_NONE,    BrowserEvent_MarkerEvent, NULL},
#ifdef STILLPLANE_SUPPORTED
    {EV_DRAW_STILL_PICT_STATUS,       EVENT_MASK_NONE,    Image_HandleDecodeStatus, NULL},
#endif
    {EV_COMPONENT_STATUS,                           EVENT_MASK_NONE,    BrowserEvent_ComponentStatus, NULL},

    /* DOM events */
#ifdef JSDOM_SUPPORTED
    {EV_DOM,		EVENT_DOM_MASK,	JSDOMEventHandler, NULL},
#endif

#ifdef JSIVG_SUPPORTED
#ifdef FEATURE_IVG
    {EV_CA_IVG_STATUS,                             EVENT_MASK_NONE,    BrowserEvent_IvgCaStatus, NULL},
    {EV_IVG_CONFIG_CHANGE,                     EVENT_MASK_NONE,    BrowserEvent_IvgConfigChange, NULL},
    {EV_CA_EMAIL_CHANGE_IN_STATUS,       EVENT_MASK_NONE,    BrowserEvent_IvgBmailStatus, NULL},
#endif
#ifdef FEATURE_APPLICATION_SIGNING
    /* application signing handler*/
	{EV_IENG_HASHFILE_STATUS,            EVENT_MASK_NONE,    BrowserHashfileStatusHandler, NULL},
#endif /*FEATURE_APPLICATION_SIGNING*/
#endif

	/* VOD events */
#ifdef JSVOD_SUPPORTED
    {EV_VOD_BASE,                        EV_VOD_MASK,        JSVOD_BrowserEvent, NULL},
#endif

    /* Subtitle and fingerprinting events */
#ifdef SUBTITLE_FINGERPRINT_SUPPORTED
    {EV_GRAPHIC_OBJECT,           EVENT_GRAPHIC_OBJECT_MASK,    BrowserEvent_GraphicObjectEventHandler, NULL},
#endif
    {EV_NONE,                            EVENT_MASK_NONE,    NULL, NULL}
#endif /* FEATURE_MULTI_PROC_SYSTEM */
};


/*****************************************************************************
*
* Function Name :   InitBrowserEventHandlers
* Description   :   Initialise default and 'standard' event handlers for the Browser
*
* Parameters    :
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS InitBrowserEventHandlers(void)
{
    STATUS status;

    /* Set up the event handlers */
#ifdef FEATURE_OVERLAY_APP
    status = APPMGRPushRunHandlerList((EVENTHDL *)(browser_event_handler_list));
#else
    status = APPMGR_SetHandlerList((EVENTHDL *)(browser_event_handler_list));
#endif /* FEATURE_OVERLAY_APP */

    return(status);
}

#ifdef FEATURE_RCU_LOW_BATTERY
/*****************************************************************************
*
* Function Name :   BrowserLowBatteryHandler
* Description   : Notify AppEngine about the RCU battery status.
*
* Parameters    : ULONG event
*                 void *payload
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
static STATUS BrowserLowBatteryHandler(ULONG event, void *payload)
{
    STATUS ret_status = STATUS_CONTINUE;
    BOOLEAN is_low_battery = FALSE;

    APPMGRInvokeOperation(APPMGR_CB_GET_BATTERY_STATUS, &is_low_battery);

#if defined(OUTPUT_DEBUG_INFO)
    DEBUG_OutputDebugString("BrowserLowBatteryHandler: IsLowBattery = %d, event = %ld \n", is_low_battery, event);
#endif

    /* This condition check will pass only if the current battery status is low battery
       or EPG has snoozed low battery notification. Or the current event is
       RCU low battery event.
    */
    if ((is_low_battery == TRUE) || (event == EV_IR_RCU_LOW_POWER))
    {
        APPMGRInvokeOperation(APPMGR_CB_LOW_BATTERY_HANDLER, &event);
        if ( event == EV_IR_RCU_LOW_POWER )
        {
            ret_status = OK;
        }
    }

    return ret_status;
}
#endif /* FEATURE_RCU_LOW_BATTERY */

/*****************************************************************************
*
* Function Name :   BrowserEvent_KeyPress
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
static STATUS BrowserEvent_KeyPress(ULONG event, void *payload)
{
    STATUS status = OK;
	BOOLEAN bAllowEvent=FALSE;

#ifdef FEATURE_OVERLAY_APP
    if ((Browser_IsOverlayApplication() == TRUE) &&
        (APPMGRGetOverlayAppState() != APPMGR_APP_STATE_ACTIVE_FOCUSSED))
    {
        /* In case of Overlay Application and when it is not in active 
           focussed state, do not handle the key events */
        status = STATUS_DEFER_DEFAULT;
    }
    else
#endif
    {
        switch(event)
    	{
    		case EV_IR_KEYBOARD_KEY_CAPS:
    			APPMGRCapsLockPressed();
    			break;
    		case EV_IR_KEY_CANCEL:	/* Only allow Back if idle */
    		case EV_FP_KEY_CANCEL:
    			if (Browser_IsIdle())
    			{
    				bAllowEvent = TRUE;
    			}
    			break;
    		default:
    			/* CQ15937 WG : Do not allow the cursor highlight to be moved when
    			   the hourglass is showing */
    			if (Browser_CanExit() && !APPMGRIsHourGlassVisible())	/* Make sure we're not doing anything asynchronous such as I-frame decode */
    			{
    				bAllowEvent = TRUE;
    			}
    			break;
    	}

    	if(bAllowEvent)
    	{
            /* Translate Core4.0 Private key codes to Core3.1 Private key codes, if required */
            #ifdef KEY_TRANSLATION_REQUIRED
                event = GetMappedKey(event);
            #endif
    		status = JavascriptEventHandler(event, payload);

    		/* CQ2218: Show hourglass within safe area if required */
    		if (ContentObjectsPending())
    		{
    			Browser_ShowHourGlass(TRUE);
    		}


		if(ENGAPISystemIsBrowserKeyCachingEnabled() == TRUE)
		{
#ifdef REPORT_WARNINGS
			Browser_ReportWarning("calling ENGAPIAppStateSetLastITVExitEvent from browsr, event - %d\n", event);
#endif
			ENGAPIAppStateSetLastITVExitEvent(event);
		}

            /* If an unhandled SELECT keypress has occurred but we are not idle
               then flag the event as being handled to prevent the EPG from
               handling the event and shutting us down */
            if (((event == EV_IR_KEY_SELECT) || (event == EV_FP_KEY_SELECT)) &&
                (status == STATUS_DEFER_DEFAULT) &&
                !Browser_IsIdle())
            {
                status = OK;
            }
    	}
    }

    return status;
}

/*****************************************************************************
*
* Function Name :   Browser_HandleKeyPress
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS Browser_HandleKeyPress(ULONG event, ULONG eventMask, void *payload)
{
    STATUS ret = STATUS_DEFER_DEFAULT;
    STATUS status;
    switch(event)
    {
        case EV_IR_KEY_CANCEL:
        case EV_FP_KEY_CANCEL:
            BrowserEvent_BackKey(event, payload);
            ret = OK;   /* The event has been handled */
            break;
        default:
            status = ActobjEvent(event, eventMask, payload);

            /* If the Active object handler has not explicitly handled the
               event and returned OK, then pass it onto the default handler */

            if (status==OK)
			{
			   ret = OK;
			}
            break;
    }
    return (ret);
}

/*****************************************************************************
*
* Function Name :   BrowserEvent_BackKey
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
static STATUS BrowserEvent_BackKey(ULONG event, void *payload)
{
    /* Only allow BACK key press when Browser can exit i.e. not loading a page */
    if (Browser_CanExit())
    {
        History_GoBack();
    }

    return OK;
}

/*****************************************************************************
*
* Function Name :   BrowserEvent_ObjectAcquired
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
static STATUS BrowserEvent_ObjectAcquired(ULONG event, void *payload)
{
    PL_OFS_OBJECT_ACQUIRED *pl = (PL_OFS_OBJECT_ACQUIRED *)payload;
    CONTENT_OBJ *content_obj = NULL;
    STATUS status       = ERROR;
    STATUS ret_status   = STATUS_DEFER_DEFAULT;

#ifdef OUTPUT_PROFILE_TIMING
    DEBUG_OutputProfileTiming("BrowserEvent_ObjectAcquired IN");
#endif

    if (Browser_GetStatus() != BROWSER_ERROR)
    {
        content_obj = PeekContentObject(pl->object_tag);
        if (content_obj)
        {
            content_obj->size = pl->object_size;
            content_obj->data_available = TRUE;
#ifdef FEATURE_APPLICATION_SIGNING
            status = Browser_ProcessHashfileStatus(content_obj->szSrc);

            if ((status == OK) && (Browser_GetStatus() != BROWSER_WAITING_FOR_HASHFILE))
            {
#endif /*FEATURE_APPLICATION_SIGNING*/
                status = ProcessObjectAcquired(event, payload);
                if (status == OK)
                {
#ifdef FEATURE_APPLICATION_SIGNING

/* HTML  Engine has receved the responce of previous request.
   Now it check if any other request(from iApp)is in pending list
*/
                    BOOLEAN newHashFile = FALSE;
					newHashFile = IsNewVerificationRequestRequired();
					if( TRUE == newHashFile)
					{

						sendNewHashFileRequest();
						Browser_ShowHourGlass(TRUE);
					}
                    else
					{
#endif /*FEATURE_APPLICATION_SIGNING*/
                        if (ContentObjectsPending() || g_RenderingIFrameImage)
                    	{
                        	Browser_ShowHourGlass(TRUE);
                    	}
                    	else
                    	{
                        	Browser_ShowHourGlass(FALSE);
                        	Browser_SetStatus(BROWSER_IDLE);
                     	}
#ifdef FEATURE_APPLICATION_SIGNING
					}
#endif
                }
                else
                {
                    /* some error occured, should shutdown engine */
                      Browser_ReportError(ERROR_APPLICATION_SIGNATURE, (UBYTE *)"Browser_Show failed due to Invalid file\n");
                }
#ifdef FEATURE_APPLICATION_SIGNING
            }
            else
            {
                APIOfsObjectClose(pl->object_tag);
            }
#endif /*FEATURE_APPLICATION_SIGNING*/
            if (status != OK)
            {
                /* shutdown the browser */
                Browser_ReportError(ERROR_APPLICATION_SIGNATURE, (UBYTE *)"Browser_Show failed due to invalid hashfile\n");

            }
            ret_status = OK;
        }
    }

#ifdef OUTPUT_PROFILE_TIMING
    DEBUG_OutputProfileTiming("BrowserEvent_ObjectAcquired OUT");
#endif

    return ret_status;
}

static STATUS ProcessObjectAcquired(ULONG event, void *payload)
{
    PL_OFS_OBJECT_ACQUIRED *pl = (PL_OFS_OBJECT_ACQUIRED *)payload;
    CONTENT_OBJ *content_obj;
    STATUS ret = ERROR;
	#ifdef FEATURE_APPLICATION_SIGNING
    STATUS file_verify_status = OK;
	#endif /*FEATURE_APPLICATION_SIGNING*/


    if (Browser_GetStatus() != BROWSER_ERROR)
    {
        content_obj = GetContentObject(pl->object_tag);
        if (content_obj)
        {
            content_obj->size = pl->object_size;
            content_obj->data_available = TRUE;

#if defined(OUTPUT_DEBUG_INFO) && defined(OUTPUT_OBJECT_INFO)
            DEBUG_OutputDebugString("ObjectAcquired: %s(%d) - type=%d\n", content_obj->szSrc, content_obj->size, content_obj->content_type);
#endif

            ret = FillContentObject(content_obj, pl);
            /* need to validate file data */
#ifdef FEATURE_APPLICATION_SIGNING
            file_verify_status = Browser_VerifyFileDatawithHashfile(content_obj->szSrc, content_obj->data,content_obj->size);
#endif /*FEATURE_APPLICATION_SIGNING*/
            if (ret==NOT_OK)
            {
                /* Image_TriggerImage needs to deal with the content object even if the data is missing */
                if(content_obj->content_type == CT_IMAGE_KNOWN_SIZE)
                {
                    if (content_obj->frame)
                    {
                        Browser_SetStatus(BROWSER_WORKING);
                        Image_TriggerImage(content_obj->frame, content_obj);
                    }
                }
                /* So does Image_DisplayBackgroundImage */
                else if((content_obj->content_type == CT_BG_IMAGE) || (content_obj->content_type == CT_TABLE_IMAGE))
                {
                    if (content_obj->frame)
                    {
                        Browser_SetStatus(BROWSER_WORKING);
                        BgImage_DisplayBackgroundImage(content_obj->frame, content_obj);
                    }
                }
#ifdef JS_SOUNDCLIP_SUPPORTED
                /* Even partial objects *can* play */
                else if (content_obj->content_type == CT_MPEG_AUDIO_CLIP )
                {
                    SoundClip_Trigger( content_obj );
                }
#endif

#ifdef FEATURE_XMLDOM_PARSER
                else if (content_obj->content_type == CT_XML_DATA_FILE )
                {
		      XMLDOM_FileAcquired(content_obj);
                }
#endif

            }
            if (ret==OK)
            {
#ifdef FEATURE_APPLICATION_SIGNING
                if (file_verify_status == OK)
                {
#endif /*FEATURE_APPLICATION_SIGNING*/
                    /* tie in dealing with new data with last request */
                    if(content_obj->content_type == CT_HTML)
                    {

                        Browser_SetStatus(BROWSER_WORKING);
                        TriggerDisplayFrame(content_obj);
                    }
    #ifdef JS_SOUNDCLIP_SUPPORTED
                    else if (content_obj->content_type == CT_MPEG_AUDIO_CLIP )
				{
					SoundClip_Trigger( content_obj );
				}
#endif

#ifdef FEATURE_XMLDOM_PARSER
                else if (content_obj->content_type == CT_XML_DATA_FILE )
                {
		      XMLDOM_FileAcquired(content_obj);
                }
#endif
                else if(content_obj->content_type == CT_IMAGE_KNOWN_SIZE)
                {
                    if (content_obj->frame)
                    {
                        Browser_SetStatus(BROWSER_WORKING);
                        Image_TriggerImage(content_obj->frame, content_obj);
                    }
                }
                else if(content_obj->content_type == CT_IMAGE_UNKNOWN_SIZE ||
                        content_obj->content_type == CT_IMAGE_BUTTON)
                {
                    if (content_obj->frame)
                    {
                        Browser_SetStatus(BROWSER_WORKING);
                        Image_DisplayBitmap( content_obj->frame, content_obj );
                    }
                }
                else if((content_obj->content_type == CT_BG_IMAGE) || (content_obj->content_type == CT_TABLE_IMAGE))
                {
                    if (content_obj->frame)
                    {
                        Browser_SetStatus(BROWSER_WORKING);
                        BgImage_DisplayBackgroundImage(content_obj->frame, content_obj);
                    }
                }
                else if(content_obj->content_type == CT_JAVASCRIPT)
                {
                    /* Compile the JavaScript source file into the current frame */
                    if (content_obj->frame)
                    {
                        if (!content_obj->frame->jsobjWindow)
                        {
                            CreateJSWindowObject(g_JavascriptContext, content_obj->frame);
                        }
                        if (content_obj->frame->jsobjWindow)
                        {
                            STATUS status;
                            Browser_SetStatus(BROWSER_WORKING);
                            status = CompileJavaScriptSourceFile(content_obj, content_obj->frame->jsobjWindow);

                            /* CQ21550 WG : If STATUS_DEFER_DEFAULT was returned then the JavaScript that
                               was executed will have requested a number of image objects so wait for them
                               to arrive before continuing to decode the HTML in the frame */
                            if (status == OK)
                            {
                                /* continue decoding the HTML in the frame */
                                TriggerHTML(content_obj->frame);
                            }
                            else if (status == ERROR)
                            {
								Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"BrowserEvent_ObjectAcquired: Compiling Javascript in current frame");
                            }
                            FreeContentObject(content_obj);
                            content_obj = NULL;
                        }
                    }
                }
                else if (content_obj->content_type == CT_DOWNLOADEDFONT)
                {
                    if (content_obj->frame)
                    {
                        Browser_SetStatus(BROWSER_WORKING);
                        Fontman_RegisterDownloadedFont(content_obj->frame, content_obj);
                    }
                }
                else if (content_obj->content_type == CT_DOWNLOADEDPALETTE)
                {
                    if (content_obj->frame)
                    {
                        Browser_SetStatus(BROWSER_WORKING);
                        SetDownloadedPalette(content_obj->frame, content_obj);
                    }
                }
#ifdef CSS_SUPPORTED
				/* Cascading style sheet */
				else if (content_obj->content_type == CT_CSS)
				{
					if (content_obj->frame)
					{
						Browser_SetStatus(BROWSER_WORKING);
						TriggerCSS(content_obj->frame, content_obj);
					}
				}
#endif /* CSS_SUPPORTED */
                else if (content_obj->content_type == CT_DOWNLOADED_HOURGLASS)
                {
                    if (content_obj->frame)
                    {
                        Browser_SetStatus(BROWSER_WORKING);
                        SetDownloadedHourGlass(content_obj->frame, content_obj);
                    }
                }
#ifdef FEATURE_APPLICATION_SIGNING
            }
                else
                {
                    ret = ERROR;
                }
 #endif /*FEATURE_APPLICATION_SIGNING*/
            }
            else
            {
                /* Object found that we don't want - ignore it */
#ifdef REPORT_WARNINGS
                Browser_ReportWarning("Object acquired (%s), but FillContentObject returned ERROR\n", content_obj->szSrc);
#endif
            }
        }
    }
    return ret;

}

/*****************************************************************************
*
* Function Name :   BrowserEvent_ObjectNotAcquired
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
static STATUS BrowserEvent_ObjectNotAcquired(ULONG event, void *payload)
{
    PL_OFS_OBJECT_NOT_ACQUIRED *pl = (PL_OFS_OBJECT_NOT_ACQUIRED *)payload;
    CONTENT_OBJ *content_obj;
    UBYTE text_buffer[MAX_HREF+1];

    /* Store the payload status */
    STATUS pl_status = pl->status;
    STATUS ret_status = STATUS_DEFER_DEFAULT;

    content_obj = PeekContentObject(pl->object_tag);	/* retrieve content obj from pending list - without removing it */
    if (content_obj) /* ignore object not found event if we don't even want the object! */
    {
        /* IP network down */
        if (pl_status == ERR_OFS_IP_NETWORK_DOWN)
        {
            /* CQ12845 WG : Report an error if the IP network is down.  Do not try to
               re-establish the connection as there is no way of knowing whether this
               will be successful. */
            APIStrCpy(text_buffer,(UBYTE *)"IP Network Down");
            Browser_ReportError(ERROR_FILE_NOT_FOUND, text_buffer);
        }
        /* Object moved */
        else if (pl_status == ERR_OFS_OBJECT_MOVED)  /* added by K.C 10/Nov/2000 */
        {
            /* CQ6980 WG : Ensure that any relative URLs are resolved against
            the URL for the original page requested.  This may be the case for
            redirection URLs from MS IIS. */
            ResolveURL(content_obj->frame, pl->additional_info, text_buffer);
            RequestContentObject(text_buffer, content_obj->content_type); /* get object using the new URL */
        }
        else
        {
            FRAME *errorFrame;

            /* Save a pointer to the current frame */
            FRAME *savedFrame = GetCurrentFrame();

            APIOfsObjectClose(pl->object_tag);
            content_obj = GetContentObject(pl->object_tag);	/* remove content obj from pending list */

            /* Save a pointer to the frame where the error has occurred */
            errorFrame = content_obj->frame;

            /* CQ19811 WG : Set the current frame to be the frame that is associated
               with the object not acquired event so that the relevant JS error
               handler is invoked (if multiple handlers exist) */
            SetCurrentFrame(errorFrame);

            switch (content_obj->content_type)
            {
                case CT_HTML:

                    if (content_obj->szSrc)
                    {
						/* cq12763 We can get a long URL greater than MAX_HREF
						 * so ensure we limit the amount that goes into text_buffer
						 * and allow room for the brackets & null
						 */
                        APIStrnCpy(text_buffer, content_obj->szSrc, MAX_HREF - 1);
                    }
                    else
                    {
                        APIStrCpy(text_buffer, (UBYTE*)"HTML");
                    }
                    break;

                case CT_JAVASCRIPT:

                    APIStrCpy(text_buffer,(UBYTE*)"Javascript");
                    break;

                default:

                    if (content_obj->szSrc != NULL)
                    {
                        APIStrnCpy(text_buffer, content_obj->szSrc, MAX_HREF - 1);
                    }
                    else
                    {
                        APIStrCpy(text_buffer,(UBYTE*)"Unknown");
                    }
                    break;
            } /* switch */


#ifdef REPORT_WARNINGS
            Browser_ReportWarning("Object not acquired: %s\n", content_obj->szSrc);
#endif
            content_obj->object_tag = 0;

			if (Browser_GetStatus() != BROWSER_ERROR)
            {
                BOOLEAN bExit = FALSE;

                /* Translate any HTTP error code to the corresponding HTML Engine code */
                USHORT browser_error_code = GetPayloadErrorCode(pl_status);

                /* For HTML and JavaScript content objects we need to exit interactive
                   if the error is not handled */
                if ((content_obj->content_type == CT_JAVASCRIPT) ||
                    (content_obj->content_type == CT_HTML))
                {
                    bExit = TRUE;
                }

                /* Report the error */
                Browser_ReportErrorEx(errorFrame, browser_error_code, text_buffer, bExit);
            }

            /* Restore the current frame using the saved frame reference */
            SetCurrentFrame(savedFrame);

            /* Ignore background image not found */
            if ((content_obj->content_type == CT_BG_IMAGE) ||
                (content_obj->content_type == CT_TABLE_IMAGE))
            {
                Browser_SetStatus(BROWSER_WORKING);
                TriggerHTML(content_obj->frame);
            }
            /* Ignore downloaded font not found */
            else if (content_obj->content_type==CT_DOWNLOADEDFONT)
            {
                Fontman_RegisterDownloadedFont(content_obj->frame, content_obj);
            }
            /* Ignore downloaded palette not found */
            else if (content_obj->content_type==CT_DOWNLOADEDPALETTE)
            {
                SetDownloadedPalette(content_obj->frame, content_obj);
            }
            /* Ignore image of known size */
            else if (content_obj->content_type == CT_IMAGE_KNOWN_SIZE)
            {
                if (content_obj->frame)
                {
                    Image_TriggerImage(content_obj->frame, content_obj);

                    /* Content object should already have been freed */
                    content_obj = NULL;
                }
            }
            /* Ignore image of unknown size */
            else if (content_obj->content_type == CT_IMAGE_UNKNOWN_SIZE ||
                     content_obj->content_type == CT_IMAGE_BUTTON)
            {
                Image_ClearRequest(content_obj->szSrc);
                TriggerHTML(content_obj->frame);
            }
            /* Ignore style sheet not found */
            else if (content_obj->content_type == CT_CSS)
            {
                TriggerHTML(content_obj->frame);
            }
            /* Ignore hour glass not found */
            else if (content_obj->content_type == CT_DOWNLOADED_HOURGLASS)
            {
                /* Revert to default hour glass bitmap */
                APPMGRRevertToDefaultHourGlass();
                TriggerHTML(content_obj->frame);
            }
#ifdef JS_SOUNDCLIP_SUPPORTED
			/* Ignore MPEG_AUDIO if not found */
			else if ( content_obj->content_type == CT_MPEG_AUDIO_CLIP )
			{
				SoundClip_ObjectNotAcquired( content_obj );
			}
#endif /* JS_SOUNDCLIP_SUPPORTED */
            else if (content_obj->content_type == CT_JAVASCRIPT)
            {
                TriggerHTML(content_obj->frame);
            }
#ifdef FEATURE_XMLDOM_PARSER
            else if (content_obj->content_type == CT_XML_DATA_FILE )
            {
		  XMLDOM_FileNotAcquired(content_obj);
            }
#endif
        }

        if (content_obj != NULL)
        {
            FreeContentObject(content_obj);
            content_obj = NULL;
        }
        ret_status = OK;
    }

	/* CQ2218: Show hourglass only during object load time */
	/* if waiting for another content object, then show hourglass until it arrives (or doesn't...) */
	if (ContentObjectsPending() || g_RenderingIFrameImage)
	{
		Browser_ShowHourGlass(TRUE);
	}
	else
	{
		Browser_ShowHourGlass(FALSE);
        Browser_SetStatus(BROWSER_IDLE);
	}
#ifdef FEATURE_APPLICATION_SIGNING
/* HTML  Engine has receved the responce of previous request.
   Now it check if any other request(from iApp)is in pending list
*/
	if(IsNewVerificationRequestRequired())
	{
		sendNewHashFileRequest();
		Browser_ShowHourGlass(TRUE);
	}

#endif/*FEATURE_APPLICATION_SIGNING*/
    return ret_status;
}

/*****************************************************************************
*
* Function Name : BrowserEvent_ObjectUpdated
* Description   : Called when an EV_OFS_MONITORED_OBJECT_UPDATED event is
*                 received
*
* Parameters    : ULONG, void *
* Changes       :
* Returns       : OK if the event was handled, ERROR otherwise
*
*****************************************************************************/
static STATUS BrowserEvent_ObjectUpdated(ULONG event, void *payload)
{
    PL_OFS_MONITORED_OBJECT_UPDATED *pl = (PL_OFS_MONITORED_OBJECT_UPDATED *)payload;
    FRAME *frame = NULL;
    STATUS ret_status = STATUS_DEFER_DEFAULT;
#ifdef FEATURE_APPLICATION_SIGNING
    STATUS status = OK;
#endif /*FEATURE_APPLICATION_SIGNING*/

    if (pl)
    {
        /* Verify this notification and acquire a pointer to the frame
           object whose content object will require reloading */
        if (VerifyObjUpdateNotification(pl->tag, &frame) == OK)
        {
            /* Ensure that we have an associated frame URL */
            if (frame && frame->szSrc)
            {
                /* CQ14633 WG : Invalidate any I-frame background to prevent not
                   decoding the I-frame again when the frame is reloaded i.e. generally
                   for efficiency reasons we will not decode an I-frame background if
                   its URL matches the last background decoded. */
                if ((frame->background == (UBYTE)TT_IFRAMEIMAGE))
                {
                    BgImage_InvalidateLastBgImage(TRUE);
                }
#ifdef FEATURE_APPLICATION_SIGNING
                status = Browser_ProcessHashfileStatus(frame->szSrc);
                if ((status == OK) && (Browser_GetStatus() != BROWSER_WAITING_FOR_HASHFILE))
                {

					    /* Reload the updated page within the frame */
                        GoToNewPage(frame->szSrc, frame, NULL, FALSE);


                }
                if (status != OK)
                {
                    /* Need to exit, as some problem related to hashfile */
                    Browser_ReportError(ERROR_APPLICATION_SIGNATURE, (UBYTE*)"BrowserEvent_ObjectUpdated: Problem in validation of application signature");
                }
 #else
 				GoToNewPage(frame->szSrc, frame, NULL, FALSE);
 #endif /*FEATURE_APPLICATION_SIGNING*/
            }
            ret_status = OK;
        }
#ifdef REPORT_WARNINGS
        else
        {
            Browser_ReportWarning("Received update notification for unknown object (%d)\n",
                pl->tag);
        }
#endif /* REPORT_WARNINGS */
    }

    return ret_status;
}

/*****************************************************************************
*
* Function Name :   BrowserEvent_CommLinkStatus
* Description   :   Default handler for communication link status
*
* Parameters    :
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
static STATUS BrowserEvent_CommLinkStatus(ULONG event, void *payload)
{
    PL_OFS_COMM_LINK_STATUS *pload;

    pload = (PL_OFS_COMM_LINK_STATUS *)payload;
    if (pload->conx_state == MODEM_IS_CONNECTED)
    {
#ifdef JSMODEM_SUPPORTED
		APISetPSTNConnectionStatus(TRUE);
		JSModem_IsConnected();
#endif /* JSMODEM_SUPPORTED */
        RetryContentObject();
    }
    else if (pload->conx_state == MODEM_NOT_CONNECTED)
    {
        /* SteveT: Add an error return code here */
        /* no network connection - app should display an error page */
#ifdef JSMODEM_SUPPORTED
		APISetPSTNConnectionStatus(FALSE);
		JSModem_IsDisconnected();
#endif /* JSMODEM_SUPPORTED */
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("No Network connection\n");
#endif
    }
    else
    {
        /* SteveT: Add an error return code here */
        /* problem with modem */
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("Modem Error detected\n");
#endif
#ifdef JSMODEM_SUPPORTED
		JSModem_ModemError();
#endif /* JSMODEM_SUPPORTED */

    }

    /* CQ21135 WG : Always allow the EPG to be notified about this event */
    return STATUS_DEFER_DEFAULT;
}

static void attemptExit(BOOLEAN exitToiPG)
{
    g_bAttemptBrowserExit = FALSE;
    if (Browser_CanExit())
    {
        /* Try and exit the browser... */
        if (Browser_Exit(exitToiPG)!=OK)
        {
            /* ... but keep trying if it fails? */
            g_bAttemptBrowserExit = TRUE;
            g_bOnExitGoToiPG = exitToiPG;
        }
    }
    else
    {
        /* Keep trying to exit until the browser can exit */
        g_bAttemptBrowserExit = TRUE;
        g_bOnExitGoToiPG = exitToiPG;
    }
}

/*****************************************************************************
*
* Function Name :   BrowserEvent_MarkerEvent
* Description   :   Called when an EV_MARKER_EVENT is received
*
* Parameters    :
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
static STATUS BrowserEvent_MarkerEvent(ULONG event, void *payload)
{

	APPMGR_SHOW_DATA appmgr_show_data;

#ifdef FEATURE_APPLICATION_SIGNING
	BOOLEAN hashfile_required = FALSE;
#endif
    switch (((PL_MARKER *)payload)->marker)
    {
        case MARKER_EXIT_BROWSER:
            attemptExit(FALSE);
            break;
        case MARKER_EXIT_ALL_INTERACTIVE:
            attemptExit(TRUE);
            break;

        case MARKER_START_ITV_ENGINE:
            if (Browser_CanExit())
            {
                if (g_iTvURL != NULL)
                {

#ifdef FEATURE_APPLICATION_SIGNING
                   HASHFILE_STATUS hashfile_status = HASHFILE_INVALID;
                   
				   APPMGRGetHashfileConfiguration(&hashfile_required);
				   if(hashfile_required)
				   {	
                   APIGetHashfileStatus(&hashfile_status);
                   if( HASHFILE_VALID == hashfile_status)
                   {
                       BOOLEAN isSameContext = TRUE;

                       isSameContext = APIIsSameStartTriggerContext(g_iTvURL);
                       if(isSameContext == TRUE)
                       {
                                                 appmgr_show_data.url 			= g_iTvURL;
                                                 appmgr_show_data.engineType 	= js_engine_type;
                                                 appmgr_show_data.appType 	= js_application_type;
                                                 appmgr_show_data.appName 	= js_appName;
							APPMGRShowApplication (appmgr_show_data);
                       }
                       else
                       {
                            APPMGRSetApplicationSigningAction(ACTION_SHOW_APPLICATION);
						    APIInitAppVerification(g_iTvURL);
                       }
                    }
				  }
				  else
				  {
                                      appmgr_show_data.url 			= g_iTvURL;
                                      appmgr_show_data.engineType 	= js_engine_type;
                                      appmgr_show_data.appType 		= js_application_type;
                                      appmgr_show_data.appName 		= js_appName;
					   APPMGRShowApplication (appmgr_show_data);
				  }
					   
#else

				appmgr_show_data.url 			= g_iTvURL;
				appmgr_show_data.engineType 	= js_engine_type;
				appmgr_show_data.appType 	= js_application_type;
				appmgr_show_data.appName 	= js_appName;
				APPMGRShowApplication (appmgr_show_data);
#endif
				if(js_appName != NULL)
				{
					BROWSER_free(js_appName);
					js_appName = NULL;
				}
				BROWSER_free(g_iTvURL);
				g_iTvURL = NULL;
				js_engine_type 		= APPMGR_ENGINE_TYPE_LEGACY;
				js_application_type 	= APPMGR_CONTENT_TYPE_UNKNOWN;
                }
            }
            break;

        case MARKER_START_EPG_BOOKING_PROCESS:
            {
                STATUS status;
                SERVICE_REF *service_ref;
                USHORT event_id;

                status = GetJSServiceEventToBook(&service_ref, &event_id);

                if (status == OK)
                {
                    status = APPMGRStartEPGBookingProcess(service_ref, event_id);
#ifdef REPORT_WARNINGS
                    if (status != OK)
                    {
                        Browser_ReportWarning("Failed to start EPG booking process (dvb://%X.%X.%X, Event ID: %d)\n",
                            service_ref->original_network_id, service_ref->transport_stream_id, service_ref->service_id,
                            event_id);
                    }
                    else
                    {
                        Browser_ReportWarning("Started EPG booking process (dvb://%X.%X.%X, Event ID: %d)\n",
                            service_ref->original_network_id,
                            service_ref->transport_stream_id,
                            service_ref->service_id, event_id);
                    }
#endif
                }
            }
            break;

        case MARKER_BOOKING_REMINDER:
            {
#ifdef REPORT_WARNINGS
                STATUS status;

				status = JavaScriptHandleBookingReminder();

                if (status != OK)
                {
                    Browser_ReportWarning("Failed to handle Booking Reminder\n");
                }
#else
                JavaScriptHandleBookingReminder();
#endif
			}
        default:
            break;
    }

    return(OK);
}

/*****************************************************************************
*
* Function Name :   BrowserEvent_MarkerEvent
* Description   :   Called when an EV_SECOND_TICK is received
*
* Parameters    :
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
static STATUS BrowserEvent_SecondTick(ULONG event, void *payload)
{
    return Browser_SecondTick(event,payload);
}


/*****************************************************************************
*
* Function Name :   BrowserEvent_Standby
* Description   :   Called when Standby key pressed. Must force immediate exit of browser
*					Flag as error since this will be passed to the Browser_Exit() handler and
*					clear down the start URL so that we do not automatically attempt a restart.
* Parameters    :
* Changes       :
* Returns       :   STATUS_DEFER_DEFAULT to allow event to trigger iPG to complete Standby sequence
*
*****************************************************************************/
static STATUS BrowserEvent_Standby(ULONG event, void *payload)
{
	APISetMarkerEvent(MARKER_EXIT_ALL_INTERACTIVE);
    return(STATUS_DEFER_DEFAULT);
}

#ifdef JSDOM_SUPPORTED
/*****************************************************************************
*
* Function Name : BrowserEvent_DomDataReady
* Description   : Handler for EV_DOM_DATA_READY events
*
* Parameters    : ULONG, void *
* Changes       :
* Returns       : OK
*
*****************************************************************************/
static STATUS BrowserEvent_DomDataReady(ULONG event, void *payload)
{
    PL_DOM_DATA_READY *pl = (PL_DOM_DATA_READY *)payload;

    if (pl != NULL)
    {
        HandleJSDomDataReadyEvent(pl->context);
    }
    return OK;
}

/*****************************************************************************
*
* Function Name : BrowserEvent_DomDataNotFound
* Description   : Handler for EV_DOM_DATA_NOT_FOUND events
*
* Parameters    : ULONG, void *
* Changes       :
* Returns       : OK
*
*****************************************************************************/
static STATUS BrowserEvent_DomDataNotFound(ULONG event, void *payload)
{
    PL_DOM_DATA_NOT_FOUND *pl = (PL_DOM_DATA_NOT_FOUND *)payload;

    if (pl != NULL)
    {
        HandleJSDomDataNotFoundEvent(pl->context);
    }
    return OK;
}

/*****************************************************************************
*
* Function Name : BrowserEvent_DomContentChanged
* Description   : Handler for EV_DOM_CONTENT_CHANGED events
*
* Parameters    : ULONG, void *
* Changes       :
* Returns       : OK
*
*****************************************************************************/
static STATUS BrowserEvent_DomContentChanged(ULONG event, void *payload)
{
    PL_DOM_CONTENT_CHANGED *pl = (PL_DOM_CONTENT_CHANGED *)payload;

    if (pl != NULL)
    {
        HandleJSDomContentChangedEvent(pl->context);
    }
    return OK;
}

/*****************************************************************************
*
* Function Name : BrowserEvent_DomDocumentChanged
* Description   : Handler for EV_DOM_DOCUMENT_CHANGED events
*
* Parameters    : ULONG, void *
* Changes       :
* Returns       : OK
*
*****************************************************************************/
static STATUS BrowserEvent_DomDocumentChanged(ULONG event, void *payload)
{
    PL_DOM_DOCUMENT_CHANGED *pl = (PL_DOM_DOCUMENT_CHANGED *)payload;

    if (pl != NULL)
    {
        HandleJSDomDocumentChangedEvent(pl->context);
    }
    return OK;
}

/*****************************************************************************
*
* Function Name : BrowserEvent_DomOutOfMemory
* Description   : Handler for EV_DOM_OUT_OF_MEMORY events
*
* Parameters    : ULONG, void *
* Changes       :
* Returns       : OK
*
*****************************************************************************/
static STATUS BrowserEvent_DomOutOfMemory(ULONG event, void *payload)
{
    PL_DOM_OUT_OF_MEMORY *pl = (PL_DOM_OUT_OF_MEMORY *)payload;

    if (pl != NULL)
    {
        HandleJSDomOutOfMemoryEvent(pl->context);
    }
    return OK;
}
#endif

#ifdef JSIVG_SUPPORTED
#ifdef FEATURE_IVG
/*****************************************************************************
*
* Function Name : BrowserEvent_IvgCaStatus
* Description   : Handler for EV_CA_IVG_STATUS events
*
* Parameters    : ULONG, void *
* Changes       :
* Returns       : OK if event handled, STATUS_DEFER_DEFAULT otherwise
*
*****************************************************************************/
static STATUS BrowserEvent_IvgCaStatus(ULONG event, void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;
    IVG_EVENT_PAYLOAD_DATA *pl = (IVG_EVENT_PAYLOAD_DATA *)payload;

    if (pl != NULL)
    {
        status = JavaScriptHandleIvgCaStatus((ULONG)(pl->request_handle));
    }

    return status;
}

/*****************************************************************************
*
* Function Name : BrowserEvent_IvgConfigChange
* Description   : Handler for EV_IVG_CONFIG_CHANGE events
*
* Parameters    : IN: event   - Event ID
*                 IN: payload - Pointer to the event payload
*
* Returns       : OK always
*
*****************************************************************************/
  static STATUS BrowserEvent_IvgConfigChange(ULONG event, void *payload)
{
    JavaScriptHandleIvgCaConfigChange();

    return OK;
}

/*****************************************************************************
*
* Function Name : BrowserEvent_IvgBmailStatus
* Description   : Handler for EV_CA_EMAIL_CHANGE_IN_STATUS events
*                 This is the same event as handled by the EPG for BMAIL's so ensure it
*                 is cascaded in case the EPG needs to do some background processing.
* Parameters    : ULONG, void *
* Changes       :
* Returns       : STATUS_DEFER_DEFAULT
*
*****************************************************************************/
static STATUS BrowserEvent_IvgBmailStatus(ULONG event, void *payload)
{
    JavaScriptHandleIvgBmailStatus();

    return STATUS_DEFER_DEFAULT;
}
#endif /* FEATURE_IVG */
#ifdef FEATURE_APPLICATION_SIGNING
/*****************************************************************************
*
* Function Name : BrowserHashfileStatusHandler
* Description   : Handler for EV_IENG_HASHFILE_STATUS events
*
*
* Parameters    : ULONG, void *
* Changes       :
* Returns       : STATUS_DEFER_DEFAULT
*
*****************************************************************************/

static STATUS BrowserHashfileStatusHandler(ULONG event, void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;

    PL_HASHFILE_STATUS_NOTIFICATION *pl = (PL_HASHFILE_STATUS_NOTIFICATION *) payload;

		if (pl)
		{
			if(pl->hashfile_status == HASHFILE_VALID)
			{
				APPSIGN_ACTION appSignAction = ACTION_DO_NOTHING;
				APPMGRGetApplicationSigningAction(&appSignAction);


				switch(appSignAction)
				{

	         	    case ACTION_LAUNCH_HTML_FILE:
	         	    	{
	         	    	  APPMGRSetApplicationSigningAction(ACTION_DO_NOTHING);
						  GoToNewPage(pl->szURL, NULL, (UBYTE *)"_top", FALSE);
	         	    	  status = OK;
					    }
	         	         break;
                         case ACTION_ACQURE_APP_FILE:
                 		{
                            /* A new hash file for new context has been acquired,
                                now it sends other request(from iApp) that present in pending list
                            */
                            APPMGRSetApplicationSigningAction(ACTION_DO_NOTHING);
                            if(NULL != pl->szURL)
                            {
                               sendPendingContentObjectRequest(pl->szURL);
                            }
							status = OK;
						}
					    break;
	         	    default:
	         	         status = STATUS_DEFER_DEFAULT;

				}
			}
		}

	return status;

}
#endif/*FEATURE_APPLICATION_SIGNING*/


#endif /* JSIVG_SUPPORTED   */

/*****************************************************************************
*
* Function Name : BrowserEvent_ComponentStatus
* Description   : Handler for EV_COMPONENT_STATUS events
* Parameters    : ULONG, void *
* Changes       :
* Returns       : STATUS_DEFER_DEFAULT
*
*****************************************************************************/
static STATUS BrowserEvent_ComponentStatus(ULONG event, void *payload)
{
    JavaScriptHandleCurrentComponentStatus(payload);

    return STATUS_DEFER_DEFAULT;
}

#ifdef SUBTITLE_FINGERPRINT_SUPPORTED
/*****************************************************************************
*
* Function Name : BrowserEvent_DisplayGraphicObject
* Description   : Handler for the EV_GRAPHIC_OBJECT_DISPLAY event. This will
*                 trigger the display of a subtitle/fingerprint OSD object.
*
* Arguments     : IN: event   - event ID
*                 IN: payload - Pointer to the event payload
* Modifies      :
* Returns       : OK always
*
*****************************************************************************/
static STATUS BrowserEvent_DisplayGraphicObject(ULONG event, void *payload)
{
    PL_GRAPHIC_OBJECT_DISPLAY *pl = (PL_GRAPHIC_OBJECT_DISPLAY *)payload;
    STATUS status = STATUS_DEFER_DEFAULT;

#ifdef FEATURE_OVERLAY_APP
    if (Browser_IsOverlayApplication() == TRUE)
    {
        status = STATUS_DEFER_DEFAULT;
    }
    else
#endif
    if (pl != NULL)
    {
        DisplayGraphicObject(pl->go_tag, pl->go_type);
        status = OK;
    }
    return status;
}

/*****************************************************************************
*
* Function Name : BrowserEvent_RemoveGraphicObject
* Description   : Handler for the EV_GRAPHIC_OBJECT_REMOVE event. This will
*                 trigger the removal of a subtitle/fingerprint OSD object.
*
* Arguments     : IN: event   - event ID
*                 IN: payload - Pointer to the event payload
* Modifies      :
* Returns       : OK always
*
*****************************************************************************/
static STATUS BrowserEvent_RemoveGraphicObject(ULONG event, void *payload)
{
    PL_GRAPHIC_OBJECT_REMOVE *pl = (PL_GRAPHIC_OBJECT_REMOVE *)payload;
    STATUS status = STATUS_DEFER_DEFAULT;

#ifdef FEATURE_OVERLAY_APP
    if (Browser_IsOverlayApplication() == TRUE)
    {
        status = STATUS_DEFER_DEFAULT;
    }
    else
#endif
    if (pl != NULL)
    {
        RemoveGraphicObject(pl->go_tag);
    }
    return status;
}
#endif /* SUBTITLE_FINGERPRINT_SUPPORTED */

/*****************************************************************************
*
* Function Name : GetPayloadErrorCode
* Description   : Gets the error code for a given object not acquired payload
*                 status
*
* Arguments     : IN: plStatus - Object not acquired payload status
* Modifies      :
* Returns       : Error code
*
*****************************************************************************/
static USHORT GetPayloadErrorCode(STATUS plStatus)
{
    USHORT errorCode;

    /* Translate any HTTP error code to the corresponding HTML Engine code */
    switch(plStatus)
    {
        /* 400 - syntax not understood by the server */
        case ERR_OFS_BAD_REQUEST:
            errorCode = ERROR_HTTP_BAD_REQUEST;
            break;

        /* 403 - request refused by the server */
        case ERR_OFS_ACCESS_FORBIDDEN:
            errorCode = ERROR_HTTP_ACCESS_FORBIDDEN;
            break;

        /* 404 - Request-URI unmatched by the server */
        case ERR_OFS_CONTENT_NOT_FOUND:
            errorCode = ERROR_HTTP_CONTENT_NOT_FOUND;
            break;

        /* 410 - no longer available at the server */
        case ERR_OFS_CONTENT_GONE:
            errorCode = ERROR_HTTP_CONTENT_GONE;
            break;

        /* 5xx - error at the server */
        case ERR_OFS_SERVER_ERROR:
            errorCode = ERROR_HTTP_SERVER_ERROR;
            break;

        /* By default just flag a file not found error code */
        default:
            errorCode = ERROR_FILE_NOT_FOUND;
            break;
    }
    return errorCode;
}
#ifdef KEY_TRANSLATION_REQUIRED
/**************************************************************************
*Function:      GetMappedKey
*Description:   Map the private key codes from Core4.0 to Core3.1. This is required
*               for legacy applications.
*Returns:       IN: ULONG  new_key_code
*Parameters:    ULONG event
**************************************************************************/
static ULONG GetMappedKey(ULONG event)
{
    ULONG new_key_code = 0;

    switch(event)
    {
        case ENG_4X_EV_IR_KEY_PRIVATE_000:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_000;
        break;
        case ENG_4X_EV_IR_KEY_PRIVATE_001:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_001;
        break;
        case ENG_4X_EV_IR_KEY_PRIVATE_003:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_003;
        break;
        case ENG_4X_EV_IR_KEY_PRIVATE_004:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_004;
        break;
        case ENG_4X_EV_IR_KEY_PRIVATE_005:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_005;
        break;
        case ENG_4X_EV_IR_KEY_PRIVATE_006:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_006;
        break;
        case ENG_4X_EV_IR_KEY_PRIVATE_007:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_007;
        break;
        case ENG_4X_EV_IR_KEY_PRIVATE_008:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_008;
        break;
        case ENG_4X_EV_IR_KEY_PRIVATE_009:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_009;
        break;
        case ENG_4X_EV_IR_KEY_PRIVATE_010:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_010;
        break;
        case ENG_4X_EV_IR_KEY_PRIVATE_011:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_011;
        break;
        case ENG_4X_EV_IR_KEY_PRIVATE_012:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_012;
        break;
        case ENG_4X_EV_IR_KEY_PRIVATE_013:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_013;
        break;
        case ENG_4X_EV_IR_KEY_PRIVATE_014:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_014;
        break;
        default:
               new_key_code = event;
        break;
    }
    return new_key_code;
}
#endif
static STATUS BrowserEvent_OFSHandler(ULONG event,void *payload)
{
	STATUS status = ERROR;
#ifdef OUTPUT_DEBUG_INFO
    	DEBUG_OutputDebugString("BrowserEvent_OFSHandler \n");
#endif

	switch(event)
	{
		case EV_OFS_OBJECT_ACQUIRED:
			status = BrowserEvent_ObjectAcquired(event,payload);

			break;
		case EV_OFS_OBJECT_NOT_ACQUIRED:
			status = BrowserEvent_ObjectNotAcquired(event,payload);

			break;
		case EV_OFS_COMM_LINK_STATUS:
			status = BrowserEvent_CommLinkStatus(event,payload);

			break;
		case EV_OFS_MONITORED_OBJECT_UPDATED:
			status = BrowserEvent_ObjectUpdated(event,payload);


			break;
#ifdef FEATURE_IP_SUPPORT
		case EV_SOCKET_NOTIFY:
			status = JSNBSocketHandler(event,payload);

#endif
			break;

		default:
			status = STATUS_DEFER_DEFAULT;
	}

	if(status == STATUS_CONTINUE)
	{
		status = OK;
	}

	return status;
}

#ifdef JSDOM_SUPPORTED
static STATUS JSDOMEventHandler(ULONG event,void *payload)
{
	STATUS status = ERROR;
#ifdef OUTPUT_DEBUG_INFO
    	DEBUG_OutputDebugString("JSDOMEventHandler \n");
#endif

	switch(event)
	{
		case EV_DOM_DATA_READY:
			status = BrowserEvent_DomDataReady(event,payload);
			break;
		case EV_DOM_DATA_NOT_FOUND:
			status = BrowserEvent_DomDataNotFound(event,payload);
			break;
		case EV_DOM_CONTENT_CHANGED:
			status = BrowserEvent_DomContentChanged(event,payload);
			break;
		case EV_DOM_DOCUMENT_CHANGED:
			status = BrowserEvent_DomDocumentChanged(event,payload);
			break;
		case EV_DOM_OUT_OF_MEMORY:
			status = BrowserEvent_DomOutOfMemory(event,payload);
			break;
		default:
			status = STATUS_DEFER_DEFAULT;
	}

	if(status == STATUS_CONTINUE)
	{
		status = OK;
	}
	return status;

}
#endif

#ifdef SUBTITLE_FINGERPRINT_SUPPORTED
static STATUS BrowserEvent_GraphicObjectEventHandler(ULONG event,void *payload)
{
	STATUS status = ERROR;
#ifdef OUTPUT_DEBUG_INFO
    	DEBUG_OutputDebugString("BrowserEvent_GraphicObjectEventHandler \n");
#endif

	switch(event)
	{
		case EV_GRAPHIC_OBJECT_DISPLAY:
			status = BrowserEvent_DisplayGraphicObject(event,payload);
			break;
		case EV_GRAPHIC_OBJECT_REMOVE:
			status = BrowserEvent_RemoveGraphicObject(event,payload);
			break;
		default:
			status = STATUS_DEFER_DEFAULT;
	}

	if(status == STATUS_CONTINUE)
	{
		status = OK;
	}

	return status;
}
#endif

