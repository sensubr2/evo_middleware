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
*  Task/Module Name    :  Link handler
*  File Name           :  link.c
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
*  $Revision:   1.42  $$Author:   gibsonw  $$Date:   Oct 26 2004 16:27:04  $
*
******************************************************************************/

#include <string.h>

#include "brow_cfg.h"

#include "type.h"
#include "apitype.h"
#include "apievent.h"
#include "apigui.h"
#include "apiofs.h"

#include "jsapi.h"

#include "brow_lib.h"

#include "frame.h"
#include "browser.h"
#include "actobj.h"
#include "page.h"
#include "link.h"
#include "javascr.h"
#include "events.h"
#include "eventhdl.h"

static void HighlightLink(TAG link_tag);
static void DehighlightLink(TAG link_tag);
static void DeleteLink(TAG link_tag);
static STATUS EventHdlLink(TAG link_tag, ULONG event, ULONG eventMask, void *payload);
static void CreateLinkActObj(TAG tag);
static void FreeLink(LINK *link);

static const ACTOBJ_METHODS link_methods = { HighlightLink, DehighlightLink, DeleteLink, EventHdlLink };

static LINK *f_CurrentLink=NULL;

LINK *GetCurrentLink(void)
{
    if (f_CurrentLink)
    {
        return f_CurrentLink;
    }
    else
    {
        ACTOBJ *current_actobj;
    
        current_actobj = GetCurrentActobj();
    
        return (current_actobj ? current_actobj->widget : NULL);
    }
}

void AddLink(FRAME *frame, UBYTE *href, UBYTE *target, UBYTE *id, 
             JAVASCRIPT_CAPTURED_EVENTS *javascriptCapturedEvents, BOOLEAN bSelected)
{
    LINK *link;
    
    link = (LINK *)BROWSER_malloc(sizeof(LINK));
    if(link) /* ensure there is space */
    {   
        UBYTE fullURL[MAX_HREF+1];

		/* CQ8165 WG : Ensure we free any existing current link - as would be
		   the case if we have encountered an anchor without a closing </A> tag */
		if (f_CurrentLink != NULL)
		{
			FreeLink(f_CurrentLink);
		}
        f_CurrentLink = link;

        /* Resolve any relative link */
		ResolveURL(frame, href, fullURL);

        link->szHref = (UBYTE *)BROWSER_malloc(strlen((char *)fullURL)+1);
        if (link->szHref)
        {
            strcpy((char *)link->szHref, (char *)fullURL);
        }
        else
        {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddLink: link->szHref");
        }
        link->szTarget = NULL;
        if (target)
        {
            link->szTarget = (UBYTE *)BROWSER_malloc(strlen((char *)target)+1);
            if (link->szTarget)
            {
                strcpy((char *)link->szTarget, (char *)target);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddLink: link->szTarget");
            }
        }
        link->szId = NULL;
        if (id)
        {
            link->szId = (UBYTE *)BROWSER_malloc(strlen((char *)id)+1);
            if (link->szId)
            {
                strcpy((char *)link->szId, (char *)id);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddLink: link->szId");
            }
        }
        link->element = NULL; 
        link->frame = frame;
        link->javascriptCapturedEvents = javascriptCapturedEvents;
        link->bSelected = bSelected;
    }
    else
    {
        Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddLink: link");
    }
}

static void HighlightLink(TAG link_tag)
{
	LINK_ELEM *link_elem=NULL;
	LINK *link = (LINK *)link_tag;

	if(link)
	{
		link_elem = link->element;

        /* Fire Javascript onFocus event */
        FireJavascriptEvent(EV_BROWSER_ONFOCUS, NULL);
	}

	while(link_elem)
	{
		HighlightLinkElement(link_elem->tagObj);
		link_elem = link_elem->next;
	}
}

static void DehighlightLink(TAG link_tag)
{
    LINK_ELEM *link_elem = NULL;
	LINK *link = (LINK *)link_tag;

    if(link)
    {
        link_elem = link->element;

        /* Fire Javascript onFocus event */
        FireJavascriptEvent(EV_BROWSER_ONBLUR, NULL);
    }
    
    while(link_elem)
    {
        DehighlightLinkElement(link_elem->tagObj);
        link_elem = link_elem->next;
    }
}

static void DeleteLink(TAG link_tag)
{
	FreeLink((LINK *)link_tag);
}
  
static STATUS EventHdlLink(TAG link_tag, ULONG event, ULONG eventMask, void *payload)
{
	LINK *link = (LINK *)link_tag;
    STATUS status=OK;

    switch(event)
    {
        case EV_IR_KEY_SELECT:
        case EV_FP_KEY_SELECT:
            GoToNewPage(link->szHref, NULL, link->szTarget, TRUE);
            status = OK;
            break;

        default:
        	status = ActobjDefaultHandler(link, event, eventMask, payload);
        	break;        
    }

    return status;
}

static void CreateLinkActObj(TAG tag)
{
    ACTOBJ *linkActObj;

    LINK *link = GetCurrentLink();
    if (link)
    {
        linkActObj = AddActobj(tag, link, &link_methods, FALSE, TRUE, link->bSelected); /* not hidden active object */
        if (!linkActObj)  /* returns ERROR if failed */
        {
            BROWSER_free(link);
            return;
        }
        if (g_JavascriptContext)
        {
            /* Only create a Javascript link object if the link has an ID or captured events */
            if (link->szId || link->javascriptCapturedEvents)
            {
                /* Create a JS link object */
                linkActObj->jsObject = CreateJSLinkObject(g_JavascriptContext, link->frame, link);
                if (linkActObj->jsObject)
                {
                    JS_AddRoot(g_JavascriptContext, &linkActObj->jsObject);

                    CompileBrowserCapturedEvents(g_JavascriptContext, linkActObj->jsObject, link->javascriptCapturedEvents);
                }
            }
        }
    }
}

/*****************************************************************************
*
* Function Name : FreeLink
* Description   : Frees all memory allocated for a link object
*
* Parameters    : link - Link object to free
* Changes       : f_CurrentLink
* Returns       :
*
*****************************************************************************/
static void FreeLink(LINK *link)
{
    if (link != NULL)
    {
        if (f_CurrentLink == link)
        {
            f_CurrentLink = NULL;
        }
        ClearAllLinkElements(link->element);        
        link->element=NULL;
        if (link->szHref)
        {
            BROWSER_free(link->szHref);
            link->szHref = NULL;
        }
        if (link->szTarget)
        {
            BROWSER_free(link->szTarget);
            link->szTarget = NULL;
        }
        if (link->szId)
        {
            BROWSER_free(link->szId);
            link->szId = NULL;
        }
        if (link->javascriptCapturedEvents)
        {
            ClearJavascriptCapturedEventsList(link->javascriptCapturedEvents);
            link->javascriptCapturedEvents = NULL;
        }
        BROWSER_free(link);
    }
}

/*****************************************************************************
*
* Function Name : ActivateCurrentLink
* Description   : Activates the current link by creating an active object
*                 using the first link element tag.  The current link will be
*                 deleted if no link elements exist.
*
* Parameters    : 
* Changes       : f_CurrentLink
* Returns       :
*
*****************************************************************************/
void ActivateCurrentLink(void)
{
	/* Must have a current link */
	if (f_CurrentLink != NULL)
	{
		/* Only activate if at least one link element exists */
		if (f_CurrentLink->element != NULL)
		{
			CreateLinkActObj(f_CurrentLink->element->tagObj);
		}
		/* Otherwise free the current link */
		else
		{
			FreeLink(f_CurrentLink);
		}
		/* Reset the current link variable even if we created the active object
		   to prevent link from being deleted if the page is aborted */
		f_CurrentLink = NULL;
	}
}

/*****************************************************************************
*
* Function Name : FreeCurrentLink
* Description   : Frees all memory allocated for the current link.  NOTE: If
*                 the current link is set then either an end anchor tag </A>
*                 was omitted from the HTML source or the page was aborted
*                 before the end tag was processed.
*
* Parameters    : 
* Changes       : f_CurrentLink
* Returns       :
*
*****************************************************************************/
void FreeCurrentLink(void)
{
	if (f_CurrentLink != NULL)
	{
		FreeLink(f_CurrentLink);
		f_CurrentLink = NULL;
	}
}
