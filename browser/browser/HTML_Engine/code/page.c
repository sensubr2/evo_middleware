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
*  Task/Module Name    :  HTML Page Handler
*  File Name           :  page.c
*  Author              :  Steve Taylor
*  Originated          :  Peter Rogers
*
*  Description         :  This module handles the loading of HTML pages
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.127.1.0  $$Author:   sujayb  $$Date:   Feb 09 2007 11:02:16  $
*
******************************************************************************/

#include <string.h>

#include "brow_cfg.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "apiinit.h"
#include "apigui.h"
#include "apigui32.h"
#include "apievent.h"
#include "apiofs.h"
#include "api_ieng.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"

#include "jsapi.h"

#include "brow_lib.h"

#include "contobj.h"
#include "frame.h"
#include "browser.h"
#include "events.h"
#include "actobj.h"
#include "htmltag.h"
#include "page.h"
#include "history.h"
#include "image.h"
#include "events.h"
#include "eventhdl.h"
#include "javascr.h"
#include "bpalette.h"
#include "htmltext.h"
#include "css.h"
#ifdef FORMS_INCLUDED
#include "form.h"
#endif
#include "table.h"
#include "fontman.h"
#include "video.h"
#include "htmlpars.h"
#include "timer.h"
#include "link.h"
#include "hourglas.h"

#ifdef JS_SOUNDCLIP_SUPPORTED
	#include "sndclip.h"
#endif

typedef struct page_request_list
{
	UBYTE *szPageUrl;
	UBYTE *szTarget;
	BOOLEAN bSave;
    FRAME *targetFrame;
    struct page_request_list *next;
} PAGE_REQUEST_LIST;

static FRAME *f_pageCurrentFrame=NULL;

static UBYTE f_szHomePage[MAX_HREF+1];
static UBYTE *f_szSavedFrameName=NULL;

static PAGE_REQUEST_LIST *f_pageRequestList = NULL;

/* Flags whether we are currently rendering a page i.e. single frame or frameset */
static BOOLEAN f_bRenderingPage = FALSE;

#ifdef OUTPUT_PAGE_RENDER_TIME
#include <stdio.h> /* for sprintf */
#include "apirtc.h"
#include "bpalette.h"
static ULONG f_PageRenderStart;
static ULONG f_PageRenderFinish;
static char DEBUG_timingbuf[10];
extern CORE_FONT starf20_corefont;
static FONT_FORMAT_TRUECOLOUR DEBUG_fontformat={&starf20_corefont, 20, FONT_STYLE_ANY, 28, 0, 0, 0, 0, SF_1_1, JFY_LEFT};
#endif

static STATUS QueuePageRequest(UBYTE *szPageUrl, FRAME *targetFrame, UBYTE *szTarget, BOOLEAN save);
static STATUS GoToNextPage(UBYTE *szNewPage, FRAME *targetFrame, UBYTE *szTarget, BOOLEAN save, BOOLEAN makeRequest, OBJ_TAG tag);
static STATUS ClearAllQueuedPageRequests(void);
static BOOLEAN IsAtHomePage(void);
static FRAME *GetNextFrameForRender(void);

/*****************************************************************************
*
* Function Name :   GetCurrentFrame
* Description   :   Returns the current or active frame
*
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
FRAME *GetCurrentFrame(void)
{
    FRAME *frame;

    /* Use the frame into which we are drawing */
    /* If we have already finished the page, then active frame may be set - use this */

    frame=f_pageCurrentFrame;

    if (!frame)
    {
        frame = GetActiveFrame();
    }
    return frame;
}

/*****************************************************************************
*
* Function Name :   SetCurrentFrame
* Description   :   Sets the current frame
*
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
void SetCurrentFrame(FRAME *frame)
{
    f_pageCurrentFrame = frame;
}

/*****************************************************************************
*
* Function Name : GoToNextPage
* Originated    : GoToNewPage()
* Description   : Inform the browser to goto the next page and optionally to
*                 request the content object for that page.  If bMakeRequest
*                 is set to FALSE then no request is made for the content
*                 object; content will arrive automatically from the OFS e.g.
*                 as the result of posting form data to a server side script
*
* Parameters    : szNewPage    - URL of the page to be loaded
*                 targetFrame  - (optional) Frame to load page into
*                 szTarget     - (optional) Named HTML frame to load page into
*                 bSave        - Save the URL in the history?
*                 bMakeRequest - Make a request for the page content object?
*                 tag          - OFS tag of the previously requested content
*                                object; only used if bMakeRequest is FALSE
*
*                 NOTE: szTarget will only be used if targetFrame is NOT
*                       specified
* Changes       :
* Returns       : OK on success, ERROR otherwise
*
*****************************************************************************/
static STATUS GoToNextPage(UBYTE *szNewPage, FRAME *targetFrame, UBYTE *szTarget,
                           BOOLEAN bSave, BOOLEAN bMakeRequest, OBJ_TAG tag)
{
    STATUS              status = OK;
    CONTENT_OBJ         *content_obj = NULL;
	URL_SCHEME_TYPE     new_page_url_type;
	BOOLEAN             bProcessPage = FALSE;
    APPMGR_CONTENT_TYPE contentType;

	APIGetURLSchemeType(szNewPage, &new_page_url_type);

    /* Queue this page request if we are still loading another page */
	if (ContentObjectsPending()==TRUE)
	{
        /* CQ7197 WG : Do not queue requests for pages that use fragment or
           mailto schemes as they will never be acted on when handled.  Failure
           to ensure this can cause requests to remain unhandled within the
           page request list if more than one entry exists. */
        if ((new_page_url_type != URL_SCHEME_FRAGMENT) &&
            (new_page_url_type != URL_SCHEME_MAILTO))
        {
            status = QueuePageRequest(szNewPage, targetFrame, szTarget, bSave);
        }
	}
    else
	{
		switch( new_page_url_type )
		{
			case URL_SCHEME_TV:
#ifdef DIRECTV
                if(szNewPage[3]){ /* tv:foo rather than just tv: */
    				APPMGRHandleTVURL(szNewPage);
                    /* Presumably we want to fall through here,
                       and do the old "tv:" processing, too. */
                }
#endif /*DIRECTV*/
		        /* try and exit the browser - need to go back to video (iPG) */
				APISetMarkerEvent(MARKER_EXIT_ALL_INTERACTIVE);
#ifdef OUTPUT_DEBUG_INFO
				DEBUG_OutputDebugString("GoToNextPage(tv:) - called APISetMarkerEvent(MARKER_EXIT_ALL_INTERACTIVE)\n");
#endif
				break;

#ifndef DIRECTV
			case URL_SCHEME_DVB:
				APPMGRHandleDVBURL(szNewPage);
				break;

#else /*DIRECTV*/
            case URL_SCHEME_EID: /* Not supporting applications via eid: URL for now */
                APPMGRHandleEIDURL(szNewPage);
                break;

            case URL_SCHEME_BFDP:       /* these are unsupported */
            case URL_SCHEME_UDPSTREAM:  /* placeholders, so ignore them */
#endif /*DIRECTV*/
			case URL_SCHEME_FRAGMENT:
			case URL_SCHEME_MAILTO:
				break;					/* ignore */

			case URL_SCHEME_FILE:
			case URL_SCHEME_HTTP:
			case URL_SCHEME_HTTPS:
			case URL_SCHEME_UNKNOWN:
			default:
				bProcessPage = TRUE;
				break;
		}
        status = APPMGRDetermineContentType(szNewPage, NULL, &contentType);
        if (status == OK)
        {
            if (contentType != APPMGR_CONTENT_TYPE_HTML)
            {
                /* As this is something external to the browser, don't continue
                   trying to load it. Instead pass it to the app manager to sort */
                bProcessPage = FALSE;

                g_iTvURL = BROWSER_malloc(strlen((char *)szNewPage)+1);
                if (g_iTvURL != NULL)
                {
                    strcpy ((char *)g_iTvURL, (char *)szNewPage);
                    APISetMarkerEvent (MARKER_START_ITV_ENGINE);
                }
            }
        }
	}

	if( bProcessPage )
	{
        if (bMakeRequest)
        {
            content_obj = RequestContentObject(szNewPage, CT_HTML);
        }
        else
        {
            /* Add an entry into the list of requested content */
            content_obj = AddContentObject(szNewPage, CT_HTML, tag);
        }
        if (content_obj)
        {
#ifdef OUTPUT_PAGE_RENDER_TIME
            if (!f_PageRenderStart)
            {
                APIGetOSTime(&f_PageRenderStart);
            }
#endif
            /* Determine the frame that the next page will be loaded into;
               this will either be targetFrame (if available), resolved
               from szTarget or be the current frame */

            /* Use the frame reference provided */
            if (targetFrame)
            {
                content_obj->frame = targetFrame;
            }
            /* Resolve any HTML frame name */
            else if (szTarget && *szTarget)
            {
                /* If this is NOT the name of the top frame */
                if (strcmp((char *)szTarget, "_top"))
                {
                    content_obj->frame = FindFrame(szTarget);
                }
                else
                {
                    content_obj->frame = g_TopFrame;
                }
            }
            /* Otherwise */
            else
            {
                /* Get the current frame */
                content_obj->frame = GetCurrentFrame();
            }

            /* If we need to update the page history */
            if (bSave)
            {
                /* If we do not have a reference to a frame to load the content
                   object into or we do and it is the top level frame */
                if (!content_obj->frame || (content_obj->frame == g_TopFrame))
                {
                    /* Save this page for use by 'back' */
                    History_SaveCurrentPage(szNewPage, (UBYTE *)"_top");
                }
                else
                {
                    /* Check to see whether the frame that the new page will be loaded into
                       has been changed before.  If not then write the current state of it
                       in the History so that it will get replaced properly */
				    if (History_FirstChange(content_obj->frame->szName))
				    {
                        History_SaveCurrentPage(content_obj->frame->szSrc, content_obj->frame->szName);
				    }
                    /* Save this page for use by 'back' */
                    History_SaveCurrentPage(szNewPage, content_obj->frame->szName);
                }
            }
        }
    }

    return status;
}

/*****************************************************************************
*
* Function Name :   GoToNewPage
* Description   :   Goto the new URL/target
*
* Parameters    : szNewPage    - URL of the page to be loaded
*                 targetFrame  - (optional) Frame to load page into
*                 szTarget     - (optional) Named HTML frame to load page into
*                 bSave        - Save the URL in the history?
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS GoToNewPage(UBYTE *szNewPage, FRAME *targetFrame, UBYTE *szTarget, BOOLEAN bSave)
{
    STATUS status = ERROR;

    status = GoToNextPage(szNewPage, targetFrame, szTarget, bSave, TRUE, 0);

    return status;
}

/*****************************************************************************
*
* Function Name : GoToNewPageNoRequest
* Description   : No request for content is made.  Instead, content arrives
*                 automatically from the OFS e.g. as a result of posting form
*                 data to a server side script.
*
* Parameters    : szNewPage    - URL of the page to be loaded
*                 targetFrame  - (optional) Frame to load page into
*                 szTarget     - (optional) Named HTML frame to load page into
*                 bSave        - Save the URL in the history?
*                 tag          - OFS tag of the previously requested content
*                                object
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS GoToNewPageNoRequest(UBYTE *szNewPage, FRAME *targetFrame, UBYTE *szTarget,
                            BOOLEAN bSave, OBJ_TAG tag)
{
    STATUS status = ERROR;

    status = GoToNextPage(szNewPage, targetFrame, szTarget, bSave, FALSE, tag);

    return status;
}

/*****************************************************************************
*
* Function Name :   TriggerDisplayFrame
* Description   :   Called when an HTML file has been loaded and is to be displayed
*
*
* Parameters    :   content object
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS TriggerDisplayFrame(CONTENT_OBJ *content_obj)
{
	BOOLEAN bRedrawHourglass=FALSE;

    /* Flag that we are rendering a page */
    f_bRenderingPage = TRUE;

    if (f_pageCurrentFrame)
    {
        Image_ClearSrc(f_pageCurrentFrame);
    }

    if (content_obj)
    {
        if ((!content_obj->frame) || (content_obj->frame == g_TopFrame)) /* no frame => setup top frame */
        {
			APPMGRSetInteractiveRunningStatus(TRUE);

            AbortPage(FALSE); /* As this page is the top frame, clear any pending requests etc., but don't notify JavaScript event handlers */

            Browser_SetStatus(BROWSER_WORKING);

            f_pageCurrentFrame = AddFrame(content_obj, NULL, (UBYTE *)"_top", content_obj->szSrc);  /* create new frame for whole screen (no parent frame) */
            content_obj->frame = f_pageCurrentFrame;
        }
        else
        {
            f_pageCurrentFrame = content_obj->frame;
            if (f_pageCurrentFrame)
            {
                /* if the old frame background was the same as the parent background, need to wipe the background */
                if (f_pageCurrentFrame->parent && (f_pageCurrentFrame->parent->bg_colour==f_pageCurrentFrame->bg_colour))
                {
                    ClearFrameBackground(f_pageCurrentFrame, f_pageCurrentFrame->bg_colour);
                }
                if (f_pageCurrentFrame->bLoaded)
                {
                    /* update the source information for the page and remove any children */
                    UpdateFrameSource(f_pageCurrentFrame, content_obj->szSrc);
                }
            }
        }

        /* initialise for new layout */
        InitLayout(f_pageCurrentFrame);

        display_page_allowed = TRUE;
        content_obj->frame->content_obj = content_obj; /* work that one out then! */

        g_bAnchorOn = FALSE;
        g_bInBody = FALSE;
        f_pageCurrentFrame->bLoaded = TRUE;

        ResetHtmlStyleStack();

        /* load the page into the FRAME, but first save the name of the frame that we are */
		/* loading into so that we are able to set the focus into the correct frame.	  */
		if (content_obj->frame->szName && !f_szSavedFrameName)
		{
			f_szSavedFrameName = BROWSER_malloc(strlen((char *)content_obj->frame->szName)+1);
			if (!f_szSavedFrameName)
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"TriggerDisplayFrame: f_szSavedFrameName");
			}
            else
            {
				strcpy((char*)f_szSavedFrameName, (char *)content_obj->frame->szName);
            }
		}

		/* CQ2218: Show hourglass only during object load time */
		if (APPMGRIsHourGlassVisible())
		{
			if (APPMGRHideHourGlassArea(content_obj->frame->rect.x_start, content_obj->frame->rect.y_start,
										content_obj->frame->rect.width, content_obj->frame->rect.height)==OK)
			{
				bRedrawHourglass=TRUE;
			}
		}

		TriggerHTML(content_obj->frame);

		/* CQ2218: Show hourglass only during object load time */
		if (bRedrawHourglass)
		{
			Browser_ShowHourGlass(TRUE);
		}
    }

    return OK;
}

/*****************************************************************************
*
* Function Name : TriggerNextFrame
* Description   : This is called after the HTML and images have been loaded
*                 for a page. It triggers the loading of the next page if
*                 there are more.
*
* Parameters    :
* Changes       : f_pageCurrentFrame
* Returns       : OK
*
*****************************************************************************/
STATUS TriggerNextFrame(void)
{
    CONTENT_OBJ *new_content_obj;
    BROWSER_STATUS currentBrowserStatus;
    FRAME *nextFrame = NULL;

    if (f_pageCurrentFrame != NULL)
    {
        if (f_pageCurrentFrame->content_obj != NULL)
        {
            /* CQ7095 WG : Only trigger decoding HTML in the current frame if data is
               available otherwise just ignore.  When ignoring, any subsequent HTML will
               be decoded once the pending content object has been received. */
            if (f_pageCurrentFrame->content_obj->data_available)
            {
                /* Continue decoding the current page if there is content left */
                TriggerHTML(f_pageCurrentFrame);
            }
        }
        else
        {
            /* Fire the Javascript onLoad event if we are not in an error
               or aborting state */
            currentBrowserStatus = Browser_GetStatus();

            if ((currentBrowserStatus != BROWSER_ERROR)
			    && (currentBrowserStatus != BROWSER_ABORTING))
            {
                FireJavascriptEvent(EV_BROWSER_ONLOAD, NULL);
            }

            /* Clear all image data for the current frame */
            Image_ClearSrc(f_pageCurrentFrame);

            /* CQ49501: Do not trigger the next frame if there are any HTML
               content objects pending - these my have been requested by a
               JS onload handler performing a frame reload. Any pending HTML
               objects will correctly trigger the next frame once they have
               been received and processed. */
            if (!ContentObjTypePending(CT_HTML))
            {
                /* Determine the next frame to render */
                nextFrame = GetNextFrameForRender();

                if (nextFrame != NULL)
                {
                    /* Set the current frame */
                    f_pageCurrentFrame = nextFrame;

                    /* Request loading the source for the next frame */
                    new_content_obj = RequestContentObject(f_pageCurrentFrame->szSrc, CT_HTML);

                    /* If the load request was successful */
                    if (new_content_obj != NULL)
                    {
                        f_pageCurrentFrame->content_obj = new_content_obj;
                        new_content_obj->frame = f_pageCurrentFrame;

                        /* Initialise for new layout */
                        InitLayout(f_pageCurrentFrame);
                    }
                }
                else
                {
#ifdef OUTPUT_PAGE_RENDER_TIME
                    if (f_PageRenderStart)
                    {
                        APIGetOSTime(&f_PageRenderFinish);
#ifdef OUTPUT_DEBUG_INFO
                        DEBUG_OutputDebugString("Page render took %2d ticks\n", f_PageRenderFinish - f_PageRenderStart);
#endif
                        sprintf(DEBUG_timingbuf, "%2d", f_PageRenderFinish - f_PageRenderStart);
                        DEBUG_fontformat.fg_colour = g_WhiteColourIndex;
                        DEBUG_fontformat.bg_colour = g_BlackColourIndex;
                        APIDrawRectangleTrueColour(tarea, (USHORT)(g_ActiveScreenWidth - 64), (USHORT)g_ActiveScreenWidth, (USHORT)(g_ActiveScreenHeight - 40), (USHORT)g_ActiveScreenHeight, DEBUG_fontformat.bg_colour);
                        APIDrawTextFontTrueColour(tarea, (USHORT)(g_ActiveScreenWidth - 64), (USHORT)(g_ActiveScreenHeight - 38), 64, 38, (const UBYTE *)DEBUG_timingbuf, &DEBUG_fontformat);
                        f_PageRenderStart = 0;
                    }
#endif
	                /* CQ2218: Show hourglass within safe area if required */
	                Browser_ShowHourGlass(FALSE);

                    /* Highlight the initial active object on page */
                    if (f_szSavedFrameName)
                    {
		                HighlightInitialActobj(f_szSavedFrameName);
		                BROWSER_free(f_szSavedFrameName);
                        f_szSavedFrameName = NULL;
                    }
	                else
	                {
		                HighlightInitialActobj(NULL);
	                }

                    /* Flag that we have finished rendering the page */
                    f_bRenderingPage = FALSE;

                    /* Reset the current frame */
                    f_pageCurrentFrame = NULL;
                }
            }
        }
    } /* if (f_pageCurrentFrame != NULL) */

    /* Set the browser state to idle if there are no pending content
       objects and all I-Frames have been rendered.  This will cause
       any queued page requests to be processed. */
    if (!ContentObjectsPending() && !g_RenderingIFrameImage)
    {
        Browser_SetStatus(BROWSER_IDLE);
    }

    return OK;
}

/*****************************************************************************
*
* Function Name :   AbortPage
* Description   :   Aborts the loading of the current page
*
*
* Parameters    :   bNotifyJavaScriptEventHandlers
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS AbortPage(BOOLEAN bNotifyJavaScriptEventHandlers)
{
    display_page_allowed = FALSE;

    if (bNotifyJavaScriptEventHandlers)
    {
        Browser_SetStatus(BROWSER_ABORTING); /* This will stop all JavaScript notifications etc. */
    }

#ifdef JS_SOUNDCLIP_SUPPORTED
	SoundClip_ClearAll();
#endif

    Image_ClearAll(); /* clean up any animated GIFs etc. */

    Timer_RemoveAllHTTPRefresh();
    Timer_DestroyAll(); /* clean up any timers */

    Video_Reset(); /* Reset video window/status */

    ClearAllFrames();
    f_pageCurrentFrame=NULL;

    ResetJavaScript();

    CleanUpTables( ); /* Make sure table memory is deallocated in error condition */
#ifdef FORMS_INCLUDED
    EndForm( );       /* Make sure that forms have closed down ok */
#endif

    ClearAllPendingContentObjects(); /* remove any pending objects from the waiting list... */
#ifdef FEATURE_APPLICATION_SIGNING
    ClearAllPendingContObjDiffSecurityContext();
#endif
    ResetHtmlStyleStack();
    RemoveAllFontFormats();
    RemoveAllObjectFormats();
    ResetTextCharsetToDefault();
    ResetTranslucentColours();

	FreeCurrentLink(); /* Free current link data if is being processed */

    Fontman_UnregisterAllDownloadedFonts();

	if (bg_area)
	{
        APPMGRRelinquishOffScreenHourGlassArea();
		/* Clear the offscreen area - resets free position etc. */
		APIClearAreaTrueColour(bg_area, g_BlackColourIndex);

        APPMGRRegainOffScreenHourGlassArea();
        APPMGRShowHourGlass(FALSE);
	}

    if (f_szSavedFrameName)
    {
		BROWSER_free(f_szSavedFrameName);
        f_szSavedFrameName = NULL;
    }

    if (bNotifyJavaScriptEventHandlers)
    {
        Browser_SetStatus(BROWSER_IDLE); /* This will allow further JavaScript notifications etc. */
    }

    /* JamesW : CQ4472 : clear the loading image flag to make sure that if the browser
       is exited in middle of image cycle, that it is not held up on next load */
    g_bLoadingImage = FALSE;

    /* Clear any queued page requests */
    ClearAllQueuedPageRequests();

    return(OK);
}

/*****************************************************************************
*
* Function Name :   GoToHomePage
* Description   :   Triggers the loading of the home page
*
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS GoToHomePage(void)
{
    STATUS status = ERROR;

    if (!IsAtHomePage())
    {
        status = GoToNewPage(f_szHomePage, NULL, (UBYTE *)"_top", TRUE);
    }

    return(status);
}

/*****************************************************************************
*
* Function Name :   SetHomePage
* Description   :   Sets the home page
*
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS SetHomePage(UBYTE *home_page)
{
    STATUS status=ERROR;
    FRAME *current_frame;

    if (home_page && *home_page && (strlen((char *)home_page)<=MAX_HREF))
    {
        current_frame = GetCurrentFrame();
        if (current_frame && current_frame->szSrc)
        {
            ResolveURL(current_frame, home_page, f_szHomePage);
        }
        else
        {
            strcpy((char *)f_szHomePage, (char *)home_page);
        }

        status=OK;
    }

    return status;
}

/*****************************************************************************
*
* Function Name :   IsAtHomePage
* Description   :   Is the browser currently displaying the home page?
*
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static BOOLEAN IsAtHomePage(void)
{
    if (*f_szHomePage && g_TopFrame && g_TopFrame->szSrc && *g_TopFrame->szSrc && !strcmp((char *)g_TopFrame->szSrc, (char *)f_szHomePage))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}


/*****************************************************************************
*
* Function Name : QueuePageRequest
* Description   : Queues a request for a page to be dealt with later when the
*                 browser is idle
*
* Parameters    : szPageUrl   - URL of page
*                 targetFrame - (optional) target frame to load page into
*                 szTarget    - (optional) named HTML frame to load page into
*                 bSave       - flag for saving this page in history
* Changes       : f_pageRequestList
* Returns       : OK on success, ERROR otherwise
*
*****************************************************************************/
static STATUS QueuePageRequest(UBYTE *szPageUrl, FRAME *targetFrame, UBYTE *szTarget, BOOLEAN bSave)
{
    STATUS status = OK;

	/* Must have a page URL */
	if (szPageUrl && *szPageUrl)
	{
		PAGE_REQUEST_LIST *newRequest = BROWSER_malloc(sizeof(PAGE_REQUEST_LIST));

		if (newRequest)
		{
			newRequest->szPageUrl = BROWSER_malloc(strlen((char *)szPageUrl) + 1);

			if (newRequest->szPageUrl)
			{
				strcpy((char *)newRequest->szPageUrl, (char *)szPageUrl);

                newRequest->targetFrame = targetFrame;
			    newRequest->bSave = bSave;
			    newRequest->next = NULL;

                /* Copy any target frame name */
			    if (szTarget && *szTarget)
			    {
				    newRequest->szTarget = BROWSER_malloc(strlen((char *)szTarget)+1);

				    if (newRequest->szTarget)
				    {
					    strcpy((char *)newRequest->szTarget, (char *)szTarget);
				    }
				    else
				    {
                        status = ERROR;
					    Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"QueuePageRequest: newRequest->szTarget");
				    }
			    }
                else
                {
                    newRequest->szTarget = NULL;
                }
			}
			else
			{
                status = ERROR;
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"QueuePageRequest: newRequest->szPageUrl");
			}

            /* If we have a valid page request entry */
            if (status == OK)
            {
			    /* Add this request to end of page request list */
			    if (f_pageRequestList)
			    {
				    PAGE_REQUEST_LIST *last = f_pageRequestList;

				    while (last->next)
				    {
					    last = last->next;
				    }
				    last->next = newRequest;
			    }
			    else
			    {
				    f_pageRequestList = newRequest;
			    }
            }
            /* Otherwise clean up */
            else
            {
                if (newRequest->szPageUrl)
                {
                    BROWSER_free(newRequest->szPageUrl);
                    newRequest->szPageUrl = NULL;
                }
                if (newRequest->szTarget)
                {
                    BROWSER_free(newRequest->szTarget);
                    newRequest->szTarget = NULL;
                }
            }
		}
		else
		{
            status = ERROR;
			Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"QueuePageRequest: newRequest");
		}
	}
    else
    {
        status = ERROR;
    }

    return status;
}


/*****************************************************************************
*
* Function Name : GoToNextQueuedPageRequest
* Description   : Processes the next page request that has been queueud
*
* Parameters    :
* Changes       : f_pageRequestList
* Returns       : OK on success, ERROR otherwise
*
*****************************************************************************/
STATUS GoToNextQueuedPageRequest(void)
{
    STATUS status = OK;

	/* We have queued page requests */
	if (f_pageRequestList)
	{
		PAGE_REQUEST_LIST *request = f_pageRequestList;

		/* Remove request from front of queue */
		f_pageRequestList = f_pageRequestList->next;

		/* Processs request */
		status = GoToNewPage(request->szPageUrl, request->targetFrame, request->szTarget,
            request->bSave);

		/* Free request object */
		if (request->szPageUrl)
		{
			BROWSER_free(request->szPageUrl);
			request->szPageUrl = NULL;
		}
		if (request->szTarget)
		{
			BROWSER_free(request->szTarget);
			request->szTarget = NULL;
		}
		BROWSER_free(request);
	}

    return status;
}


/*****************************************************************************
*
* Function Name : ClearAllQueuedPageRequests
* Description   : Clears all queued page requests
*
* Parameters    :
* Changes       : f_pageRequestList
* Returns       : OK for success (always)
*
*****************************************************************************/
static STATUS ClearAllQueuedPageRequests(void)
{
    PAGE_REQUEST_LIST *entry = NULL;

    while (f_pageRequestList)
    {
        entry = f_pageRequestList;
        f_pageRequestList = f_pageRequestList->next;

        if (entry->szPageUrl)
        {
            BROWSER_free(entry->szPageUrl);
            entry->szPageUrl = NULL;
        }
        if (entry->szTarget)
        {
            BROWSER_free(entry->szTarget);
            entry->szTarget = NULL;
        }
        BROWSER_free(entry);
        entry = NULL;
    }

    return OK;
}

/*****************************************************************************
*
* Function Name : ClearQueuedPageRequests
* Description   : Clears all queued page requests for a given frame
*
* Arguments     : IN: frame - Pointer to frame whose queued page requests to
*                             clear
* Modifies      : f_pageRequestList
* Returns       :
*
*****************************************************************************/
void ClearQueuedPageRequests(FRAME *frame)
{
    PAGE_REQUEST_LIST *next = f_pageRequestList;
    PAGE_REQUEST_LIST *prev = NULL;
    PAGE_REQUEST_LIST *free = NULL;

    while (next != NULL)
    {
        if (next->targetFrame == frame)
        {
            free = next;

            /* Unlink the item */
            if (prev != NULL)
            {
                prev->next = free->next;
            }
            else
            {
                f_pageRequestList = free->next;
            }
        }

        /* Free any item marked for deletion */
        if (free != NULL)
        {
            if (free->szPageUrl != NULL)
            {
                BROWSER_free(free->szPageUrl);
            }
            if (free->szTarget != NULL)
            {
                BROWSER_free(free->szTarget);
            }
            BROWSER_free(free);
            free = NULL;
        }
        else
        {
            prev = next;
        }
        next = next->next;
    }
}

/*****************************************************************************
*
* Function Name : GetNextFrameForRender
* Description   : Determines the next frame that will be rendered
*
* Parameters    : None
* Changes       :
* Returns       : Reference to the next frame to be rendered
*
*****************************************************************************/
static FRAME *GetNextFrameForRender(void)
{
    FRAME *nextFrame = NULL;
    BOOLEAN bSearchUpTree = FALSE;

    /* While we do not have a next frame but we have a current frame */
    while ((nextFrame == NULL) && (f_pageCurrentFrame != NULL))
    {
        /* Use any child frame of the current frame */
        if (!bSearchUpTree && (f_pageCurrentFrame->child != NULL))
        {
            f_pageCurrentFrame = f_pageCurrentFrame->child;
        }
        /* Otherwise use any next frame of the current frame */
        else if (f_pageCurrentFrame->next)
        {
            /* CQ59300 WG : Because we are about to process a sibling frame we need
               to flag that we are no longer searching back up the frame hierarchy
               as we need to search down the hierarchy from this point until all
               child frames have been processed. */
            bSearchUpTree = FALSE;

            f_pageCurrentFrame = f_pageCurrentFrame->next;
        }
        /* Otherwise if the current frame has a parent */
        else if (f_pageCurrentFrame->parent != NULL)
        {
            /* CQ59300 WG : Ensure that we search back up the frame hierarchy
               until we process the next sibling of one of the parent frames. */
            bSearchUpTree = TRUE;

            f_pageCurrentFrame = f_pageCurrentFrame->parent;
        }
        else
        {
            break; /* no more frames */
        }

        if((f_pageCurrentFrame->szSrc) && (!f_pageCurrentFrame->bLoaded)) /* don't re-load */
        {
            nextFrame = f_pageCurrentFrame;
        }
    }
    return nextFrame;
}

/*****************************************************************************
*
* Function Name : IsRenderingPage
* Description   : Determines whether we are busy rendering a page i.e. single
*                 frame page or frameset
*
* Parameters    : None
* Changes       :
* Returns       : TRUE if a page is being rendered, FALSE otherwise
*
*****************************************************************************/
BOOLEAN IsRenderingPage(void)
{
    return f_bRenderingPage;
}
