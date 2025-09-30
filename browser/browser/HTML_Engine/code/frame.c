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
*  Task/Module Name    :  HTML 3.2 Frame Handler
*  File Name           :  frame.c
*  Author              :  Steve Taylor
*
*  Description         :  This module implements HTML 3.2 frames
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.85.1.1  $$Author:   sreenathr  $$Date:   Jun 22 2007 14:20:42  $
*
******************************************************************************/

#include <string.h>
#include <stdlib.h>

#include "brow_cfg.h"

#include "type.h"
#include "apitype.h"
#include "apiofs.h"
#include "apigui.h"
#include "apigui32.h"
#include "apievent.h"
#include "api_ieng.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "device.h"
#include "apisvm.h"

#include "jsapi.h"

#include "brow_lib.h"

#include "frame.h"
#include "browser.h"
#include "actobj.h"
#include "contobj.h"
#include "events.h"
#include "htmltag.h"
#include "css.h"
#ifdef FORMS_INCLUDED
#include "form.h"
#endif
#include "table.h"
#include "javascr.h"
#include "eventhdl.h"
#include "image.h"
#include "timer.h"
#include "bg_image.h"
#include "video.h"
#ifdef MARQUEE_SUPPORTED
#include "marquee.h"
#endif
#include "page.h"

#ifdef JS_SOUNDCLIP_SUPPORTED
	#include "sndclip.h"
#endif

#ifdef OUTPUT_FRAME_INFO
static void DEBUG_DumpFrame(FRAME *frame);
static void DEBUG_DumpFrameTree(FRAME *startframe);
#endif

static UBYTE SplitList(USHORT total, UBYTE *split_list, USHORT *split, BOOLEAN bAlign);
static FRAME *FindFrameInTree(FRAME *startframe, UBYTE *name);
static void ClearFramesInTree(FRAME *startframe);
static void ClearUpFrame(FRAME *frame);

FRAME *g_TopFrame=NULL;       /* pointer to top frame in window */

/*****************************************************************************
*
* Function Name :   FrameSet
* Description   :   Handles the HTML <FRAMESET> definition
*
*
* Parameters    :   The parent frame/window, the frame direction (cols/rows) and the split list (e.g. "50%,20%,30%")
* Changes       :
* Returns       :
*
*****************************************************************************/
void FrameSet(FRAME *ParentFrame, FRAME_DIRECTION fd, UBYTE *split_list)
{
    if (!ParentFrame)
    {
        /* this is an error condition as the frameset must have been in a window */
        return;
    }

    if (ParentFrame->level==0)
    {
        /* this frameset is in ParentFrame */
      USHORT top_whole_dim=0;

      if(fd == FD_COLS)
      {
         top_whole_dim = ParentFrame->rect.width;

         ParentFrame->splitlevels[0].whole_dim = ParentFrame->rect.height;
         ParentFrame->splitlevels[0].whole_dim_offset = ParentFrame->rect.y_start;
         ParentFrame->splitlevels[0].split_offset = ParentFrame->rect.x_start;
      }
      else if(fd == FD_ROWS)
      {
         top_whole_dim = ParentFrame->rect.height;

         ParentFrame->splitlevels[0].whole_dim = ParentFrame->rect.width;
         ParentFrame->splitlevels[0].whole_dim_offset = ParentFrame->rect.x_start;
         ParentFrame->splitlevels[0].split_offset = ParentFrame->rect.y_start;
      }

      ParentFrame->splitlevels[0].fd = fd;
      ParentFrame->splitlevels[0].frame_count=0;

      ParentFrame->splitlevels[0].num_splits = SplitList(top_whole_dim, split_list, ParentFrame->splitlevels[0].split, (fd == FD_COLS ? TRUE : FALSE));
    }
    else if (ParentFrame->level<MAX_FRAME_LEVELS)
    {
        /* this frameset is being defined within the current frameset and must be merged into its structure */
        /* the new frameset needs to go in the place where the next expected frame is */
      UBYTE i;

      ParentFrame->splitlevels[ParentFrame->level].whole_dim_offset = ParentFrame->splitlevels[ParentFrame->level - 1].split_offset;

      for(i = 0; i < ParentFrame->splitlevels[ParentFrame->level - 1].frame_count; i++)
      {
         ParentFrame->splitlevels[ParentFrame->level].whole_dim_offset += ParentFrame->splitlevels[ParentFrame->level - 1].split[i];
      }

      ParentFrame->splitlevels[ParentFrame->level].whole_dim = ParentFrame->splitlevels[ParentFrame->level - 1].split[ParentFrame->splitlevels[ParentFrame->level - 1].frame_count];
      ParentFrame->splitlevels[ParentFrame->level].split_offset = ParentFrame->splitlevels[ParentFrame->level - 1].whole_dim_offset;

      ParentFrame->splitlevels[ParentFrame->level].fd = fd;
      ParentFrame->splitlevels[ParentFrame->level].frame_count = 0;

      ParentFrame->splitlevels[ParentFrame->level].num_splits = SplitList(ParentFrame->splitlevels[ParentFrame->level - 1].whole_dim, split_list, ParentFrame->splitlevels[ParentFrame->level].split, (fd == FD_COLS ? TRUE : FALSE));

      ParentFrame->splitlevels[ParentFrame->level - 1].frame_count++;
    }

    ParentFrame->level++;
}

/*****************************************************************************
*
* Function Name :   EndFrameSet
* Description   :   Handles the HTML </FRAMESET> definition
*
*
* Parameters    :   The parent frame
* Changes       :
* Returns       :
*
*****************************************************************************/
void EndFrameSet(FRAME *ParentFrame)
{
    if (ParentFrame->level>0)
    {
        ParentFrame->level--;
    }
}

/*****************************************************************************
*
* Function Name :   AddFrame
* Description   :   Called when the <FRAME> tag is encounted - used to add a new
*                   frame to the current tree of frames (or to create the top frame if this is the first)
*
* Parameters    :   The parent frame (or NULL), the frame name and the frame source (URL)
* Changes       :
* Returns       :   A pointer to the created frame (or NULL on failure)
*
*****************************************************************************/
FRAME *AddFrame(CONTENT_OBJ *content_obj, FRAME *ParentFrame, UBYTE *name, UBYTE *src)
{
    USHORT coord, total;
    FRAME *frame;

    /* Create a new, blank, frame */
    frame = (FRAME *)BROWSER_malloc(sizeof(FRAME));
    if(!frame)
    {
        Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddFrame: frame");
        return(NULL);
    }
    memset(frame, 0, sizeof(FRAME));
    frame->first_tag = NULL;
    frame->last_tag = NULL;
    frame->bLoaded = FALSE;
    frame->bMonitoringUpdates = FALSE;
    frame->content_obj = content_obj;

    /* Check to see whether this is to be the top frame */
    if(ParentFrame==NULL)
    {
        if (g_TopFrame)
        {
            /* error - can't have a parentless frame when we already have a frameset */
            return NULL;
        }
        else /* full screen frame */
        {
            g_TopFrame = frame;
            g_TopFrame->parent=NULL;
            frame->rect.x_start = g_LeftMargin;
            frame->rect.y_start = g_TopMargin;
            frame->rect.width = g_ActiveScreenWidth;
            frame->rect.height = g_ActiveScreenHeight;

            if (name && *name)
            {
                frame->szName = (UBYTE *)BROWSER_malloc(strlen((char *)name)+1);
                if (frame->szName)
                {
                    strcpy((char *)frame->szName, (char *)name);
                }
                else
                {
                    Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddFrame: frame->szName");
                }
            }
            frame->szSrc = (UBYTE *)BROWSER_malloc(strlen((char *)src)+1);
            if (frame->szSrc)
            {
                strcpy((char *)frame->szSrc, (char *)src);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddFrame: frame->szSrc");
            }
        }
    }
    else
    {
        /* This frame is a child of the parent frame - therefore work out the relative measurements */
		if ((ParentFrame->level > 0) && (ParentFrame->level <= MAX_FRAME_LEVELS))	/* KB 15-8-2000, DIV frames encountered this at zero */
		{
	        total = ParentFrame->splitlevels[ParentFrame->level - 1].split_offset;
		    for(coord = 0; coord < ParentFrame->splitlevels[ParentFrame->level - 1].frame_count; coord++)
			{
				total += ParentFrame->splitlevels[ParentFrame->level - 1].split[coord];
	        }
		    if(ParentFrame->splitlevels[ParentFrame->level - 1].fd == FD_COLS)
			{
				frame->rect.x_start = (USHORT)total;
	            frame->rect.y_start = ParentFrame->splitlevels[ParentFrame->level - 1].whole_dim_offset;
		        frame->rect.width = (USHORT)ParentFrame->splitlevels[ParentFrame->level - 1].split[ParentFrame->splitlevels[ParentFrame->level - 1].frame_count];
			    frame->rect.height = (USHORT)ParentFrame->splitlevels[ParentFrame->level - 1].whole_dim;
	        }
		    else
			{
				frame->rect.x_start = (USHORT)ParentFrame->splitlevels[ParentFrame->level - 1].whole_dim_offset;
	            frame->rect.y_start = (USHORT)total;
		        frame->rect.width = (USHORT)ParentFrame->splitlevels[ParentFrame->level - 1].whole_dim;
			    frame->rect.height = (USHORT)ParentFrame->splitlevels[ParentFrame->level - 1].split[ParentFrame->splitlevels[ParentFrame->level - 1].frame_count];
	        }
		    ParentFrame->splitlevels[ParentFrame->level - 1].frame_count++;
        }

        if (name && *name)
        {
            frame->szName = (UBYTE *)BROWSER_malloc(strlen((char *)name)+1);
            if (frame->szName)
            {
                strcpy((char *)frame->szName, (char *)name);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddFrame: frame->szName");
            }
        }

	    frame->szSrc = (UBYTE *)BROWSER_malloc(strlen((char *)src)+1);
        if (frame->szSrc)
        {
            strcpy((char *)frame->szSrc, (char *)src);
        }
        else
        {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddFrame: frame->szSrc");
        }

        /* insert this frame into the tree of frames */
        frame->parent = ParentFrame;
        if (!ParentFrame->child)
        {
            /* parent has no children so insert at the start of the children list */
            ParentFrame->child=frame;
            frame->prev = NULL;
            frame->next = NULL;
        }
        else
        {
            /* parent has children so insert at the end of the children list */
            FRAME *last_frame=ParentFrame->child;
            while (last_frame->next)
            {
                last_frame=last_frame->next;
            }
            last_frame->next = frame;
            frame->prev = last_frame;
            frame->next = NULL;
        }
    }

    if (frame)
    {
        /* Link the parent frame (if exists) */
        if (frame->parent && frame->parent->jsobjWindow)
        {
            AddJSWindowChild(g_JavascriptContext, frame->parent, frame);
        }

        frame->jsobjWindow = NULL;
        frame->jsobjDocument = NULL;
        frame->jsobjLocation = NULL;
        frame->jsobjFramesArray = NULL;
        frame->jsobjLinksArray = NULL;
        frame->jsobjImagesArray = NULL;
        frame->javascriptCapturedEvents = NULL;
    }

    return(frame);
}

/*****************************************************************************
*
* Function Name :   FindFrame
* Description   :   Find the frame in the current frame tree which matches the
*                   frame name
*
* Parameters    :   Frame name
* Changes       :
* Returns       :   Pointer to the frame (if found), or NULL (if not found)
*
*****************************************************************************/
FRAME *FindFrame(UBYTE *name)
{
    return(FindFrameInTree(g_TopFrame, name));
}

/*****************************************************************************
*
* Function Name :   FindFrameInTree
* Description   :   Perform a depth first search of the frames tree, starting
*                   at the given node
*
* Parameters    :   The start frame node in the tree, and the frame name
* Changes       :
* Returns       :   Pointer to the frame (if found), or NULL (if not found)
*
*****************************************************************************/
static FRAME *FindFrameInTree(FRAME *startframe, UBYTE *name)
{
    FRAME *retframe=NULL;

    if(startframe->szName && *startframe->szName && !strcmp((char *)startframe->szName, (char *)name)) /* matches */
    {
        retframe = startframe;
    }
    else
    {
        /* Check for the frame in the child frames first (depth first) */
        if (startframe->child)
        {
            retframe = FindFrameInTree(startframe->child, name);
        }
        /* Otherwise check for the frame in the sibling frames */
        if (!retframe && startframe->next)
        {
            retframe = FindFrameInTree(startframe->next, name);
        }
    }

    return(retframe);
}

/*****************************************************************************
*
* Function Name :   UpdateFrameSource
* Description   :   Called when the source of an existing frame is changed
*                   (e.g.) when a new HTML file is loaded into a frame
*                   This involves clearing all old context and creating the
*                   as if from new (except with the same layout/measurements)
*
* Parameters    :   The frame to be updated, and the new source (URL)
* Changes       :
* Returns       :
*
*****************************************************************************/
void UpdateFrameSource(FRAME *frame, UBYTE *src)
{
    if (frame)
    {
        BROWSER_STATUS currentBrowserStatus = Browser_GetStatus();

        /* If the frame has children, then remove them - the new frame won't want them (don't tell the CSA!) */
        if (frame->child)
        {
            ClearFramesInTree(frame->child);
            /* Clearing the frames in the tree changes the current frame, so change it back! */
            SetCurrentFrame(frame);
        }
        frame->child=NULL;

		/* CQ48597 (SteveT) - send onUnload event if we can */
		/* NOTE - code copied from ClearUpFrame - perhaps this can all be merged into a single function one day? */
        if ((currentBrowserStatus != BROWSER_ERROR) && (currentBrowserStatus != BROWSER_ABORTING))
        {
            /* Set temporary focus to this frame - shouldn't be required, but just in case (it's late...) */
            SetCurrentFrame(frame);

            /* Fire Javascript onUnload event */
            FireJavascriptEvent(EV_BROWSER_ONUNLOAD, NULL);
        }

        /* Clear all objects related to the frame */
        ClearAllActobjs(frame);
        DeleteObjects(frame);

#ifdef JS_SOUNDCLIP_SUPPORTED
		SoundClip_ClearFrame( frame );
#endif

        Image_ClearFrame(frame);
        Image_ClearSrc(frame);

        Video_Hide(frame);

        /* Clear up the old memory for the old source URL */
        if (frame->szSrc)
        {
            BROWSER_free(frame->szSrc);
            frame->szSrc = NULL;
        }

        /* Allocate memory and store the new source URL */
        frame->szSrc = BROWSER_malloc(strlen((char *)src) + 1);
        if (frame->szSrc)
        {
            strcpy((char *)frame->szSrc, (char *)src);
        }
        else
        {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"UpdateFrameSource: frame->szSrc");
        }

        /* Clear any timeouts */
        if (frame->bHasJSTimeout)
        {
            ClearJSTimeout( frame, CLEAR_ALL_TIMERS_FOR_FRAME );
        }

        /* Clear any Javascript objects related to the frame */
        if (frame->jsobjWindow
            || frame->jsobjLocation
            || frame->jsobjDocument
            || frame->jsobjFramesArray
            || frame->jsobjLinksArray
            || frame->jsobjImagesArray)
        {
            DeleteFrameJSObject(frame);
        }
        /* Remove the list of javascriptCapturedEvents */
        if (frame->javascriptCapturedEvents)
        {
            ClearJavascriptCapturedEventsList(frame->javascriptCapturedEvents);
            frame->javascriptCapturedEvents = NULL;
        }

        if (frame->bHasHTTPRefreshTimeout)
        {
            ClearHTTPRefreshTimeout( frame, CLEAR_ALL_TIMERS_FOR_FRAME );
        }

#ifdef MARQUEE_SUPPORTED
        if (frame->bHasMarquee)
        {
        	Marquee_DestroyFrame(frame); /* clean up any marquee scrollers in the frame */
        }
#endif

#ifdef STILLPLANE_SUPPORTED
		if ((frame->background == (UBYTE)TT_IFRAMEIMAGE) && (g_TopFrame->background == (UBYTE)TT_IFRAMEIMAGE))
		{
            BgImage_ReloadBgIframe() ;
        }
#endif

        /* Stop monitoring any updates for the content object
           associated with this frame if monitoring was started */
        if (frame->bMonitoringUpdates && (StopMonitoringObjUpdates(frame) == OK))
        {
            frame->bMonitoringUpdates = FALSE;
        }

        frame->bLoaded = FALSE;

#ifdef REPORT_WARNINGS
        Browser_ReportMemStats();
#endif
    }
}

/*****************************************************************************
*
* Function Name :   ClearAllFrames
* Description   :   Clear all of the frames in the frames tree
*
*
* Parameters    :   None
* Changes       :
* Returns       :
*
*****************************************************************************/
void ClearAllFrames(void)
{
    if (g_TopFrame)
    {

#ifdef OUTPUT_FRAME_INFO
#ifdef OUTPUT_DEBUG_INFO
        DEBUG_OutputDebugString("Dumping frame tree...\n");
#endif
        DEBUG_DumpFrameTree(g_TopFrame);
#endif

        /* Clear all of the frames starting at this node (the top node) */
        ClearFramesInTree(g_TopFrame);

        CleanUpTables( ); /* Make sure table memory is deallocated  */
#ifdef FORMS_INCLUDED
        EndForm( );       /* Make sure that forms have closed down ok */
#endif

#ifdef REPORT_WARNINGS
        Browser_ReportMemStats();
#endif
    }

    /* Now the frames tree is empty */
    g_TopFrame=NULL;
}

/*****************************************************************************
*
* Function Name :   ClearFramesInTree
* Description   :   Perform a depth first 'cleanse' of the frames tree starting
*                   at the given node
*
* Parameters    :   The starting frame node
* Changes       :
* Returns       :
*
*****************************************************************************/
static void ClearFramesInTree(FRAME *startframe)
{
    /* Clear all child frames (depth first) */
    if (startframe->child)
    {
        ClearFramesInTree(startframe->child);
        startframe->child=NULL;
    }
    /* Clear all sibling frames */
    if (startframe->next)
    {
        ClearFramesInTree(startframe->next);
        startframe->next = NULL;
    }
    /* Clear the given frame */
    ClearUpFrame(startframe);
}

/*****************************************************************************
*
* Function Name :   ClearUpFrame
* Description   :   Clear all context, memory, etc. related to the given frame
*
*
* Parameters    :   The frame
* Changes       :
* Returns       :
*
*****************************************************************************/
static void ClearUpFrame(FRAME *frame)
{
    if (frame)
    {
        BROWSER_STATUS currentBrowserStatus = Browser_GetStatus();

        if ((currentBrowserStatus != BROWSER_ERROR) && (currentBrowserStatus != BROWSER_ABORTING))
        {
            /* Set temporary focus to this frame */
            SetCurrentFrame(frame);

            /* Fire Javascript onUnload event */
            FireJavascriptEvent(EV_BROWSER_ONUNLOAD, NULL);
        }

        /* Clear any objects related to the frame */
        ClearAllActobjs(frame);
        DeleteObjects(frame);
        if (frame->content_obj)
        {
            FreeContentObject(frame->content_obj); /* clean up before leave */
            frame->content_obj=NULL;
        }

        if (Video_IsShowing())
        {
            Video_Hide(frame);
        }

#ifdef JS_SOUNDCLIP_SUPPORTED
		SoundClip_ClearFrame( frame );
#endif

        Image_ClearFrame(frame);
        Image_ClearSrc(frame);

        /* Clear any timeouts */
        if (frame->bHasJSTimeout)
        {
            ClearJSTimeout( frame, CLEAR_ALL_TIMERS_FOR_FRAME );
        }
        /* Delete any Javascript objects related to the frame */
        if (frame->jsobjWindow
            || frame->jsobjLocation
            || frame->jsobjDocument
            || frame->jsobjFramesArray
            || frame->jsobjLinksArray
            || frame->jsobjImagesArray)
        {
            DeleteFrameJSObject(frame);
        }
        /* Remove the list of javascriptCapturedEvents */
        if (frame->javascriptCapturedEvents)
        {
            ClearJavascriptCapturedEventsList(frame->javascriptCapturedEvents);
            frame->javascriptCapturedEvents = NULL;
        }

        if (frame->bHasHTTPRefreshTimeout)
        {
            ClearHTTPRefreshTimeout( frame, CLEAR_ALL_TIMERS_FOR_FRAME );
        }

#ifdef MARQUEE_SUPPORTED
        if (frame->bHasMarquee)
        {
        	Marquee_DestroyFrame(frame); /* clean up any marquee scrollers in the frame */
        }
#endif

        /* Clear all queued page requests for this frame */
        ClearQueuedPageRequests(frame);

        /* Clear up any allocated memory */
        if (frame->szName)
        {
            BROWSER_free(frame->szName);
            frame->szName = NULL;
        }
        if (frame->szSrc)
        {
            BROWSER_free(frame->szSrc);
            frame->szSrc = NULL;
        }
		if (frame->szBaseURI)
		{
			BROWSER_free(frame->szBaseURI);
			frame->szBaseURI = NULL;
		}

        /* Stop monitoring any updates for the content object
           associated with this frame if monitoring was started */
        if (frame->bMonitoringUpdates && (StopMonitoringObjUpdates(frame) == OK))
        {
            /* Might as well update this for correctness... */
            frame->bMonitoringUpdates = FALSE;
        }
        BROWSER_free(frame);
        frame = NULL;
    }
}

/*****************************************************************************
*
* Function Name :   SplitList
* Description   :   Handles the 'split list' string which is a parameter of the
*                   HTML 3.2 <FRAMESET> tag - defining the measurements of the frames.
*                   It takes incoming total space and provides a set of split sizes
*                   depending on the split list
*
* Parameters    :   Total incoming space, split list string, split list storage
* Changes       :
* Returns       :   Number of splits
*
*****************************************************************************/
static UBYTE SplitList(USHORT total, UBYTE *split_list, USHORT *split, BOOLEAN bAlign)
{
    UBYTE separators[] = ", \t\n\r";
    UBYTE *token;
    UBYTE s;
    UBYTE count;
    USHORT undef;
    USHORT committed;
    USHORT uncommitted;
    BOOLEAN bFoundUndef=FALSE;

    UBYTE undef_splits[MAX_FRAME_SPLITS];

    memset(undef_splits, 0, MAX_FRAME_SPLITS * sizeof(UBYTE));

    s = 0;

    token = (UBYTE *)strtok((char *)split_list, (char *)separators);     /* Find first token        */

    while((token != NULL) && (s < MAX_FRAME_SPLITS))
    {
        /* token should be either num* (or * == 1*), num% or pixels */
        if(token[strlen((char *)token)-1] == '*')
        {
            split[s] = (USHORT)-1;
            undef_splits[s]=(UBYTE)(token[0]=='*' ? 1 : atoi((char *)token));
            bFoundUndef = TRUE;
        }
        else if(token[strlen((char *)token)-1] == '%')
        {
            split[s] = (USHORT)( (atoi((char *)token) * total) / 100);
        }
        else
        {
            split[s] = (USHORT)atoi((char *)token);
        }

        s++;

        token = (UBYTE *)strtok(NULL, (char *)separators );   /* Find next token         */
    }

    count = s;

    undef = 0;
    committed = 0;

    for(s = 0; s < count; s++)
    {
        if(split[s] == (USHORT)-1)
        {
            undef+=undef_splits[s];
        }
        else
        {
            committed += split[s];
        }
    }

    if((committed < total) || !total)
    {
        uncommitted = total - committed;
    }
    else
    {
        USHORT scale;

        /* Correct for over-run by scaling down all frames */
        uncommitted = total;
        if (committed)
        {
            scale = (USHORT)((total * 100)/ committed);
        }
        else
        {
            scale = 100;  /* to stop LINT complaint about possible division by zero... */
        }
        for(s = 0; s < count; s++)
        {
            if(split[s] != (USHORT)-1)
            {
                split[s] = (USHORT)((scale * split[s]) / 100);
                uncommitted-=split[s];
            }
        }
    }

    if (bFoundUndef && undef && uncommitted)
    {
        for(s = 0; s < count; s++)
        {
            if((split[s] == (USHORT)-1) && undef)
            {
                split[s] = (USHORT)((uncommitted / undef) * undef_splits[s]);
            }
        }
    }
    else /* Correct under-run by adding to last frame */
    {
        split[count-1]+=uncommitted;
    }

    return(count);
}

/*****************************************************************************
*
* Function Name :   SetFrameColours
* Description   :   Set the frame colours
*
*
* Parameters    :   The frame, and all the related colours
* Changes       :
* Returns       :
*
*****************************************************************************/
void SetFrameColours(FRAME *frame, ULONG bg_colour, ULONG text_colour, ULONG link_colour, ULONG alink_colour)
{
    if(frame)
    {
        frame->bg_colour = bg_colour;
        frame->text_colour = text_colour;
        frame->link_colour = link_colour;
        frame->alink_colour = alink_colour;
    }
}

/*****************************************************************************
*
* Function Name :   GetFrameColours
* Description   :   Get the frame colours
*
*
* Parameters    :   The frame, and storage for all the related colours
* Changes       :
* Returns       :
*
*****************************************************************************/
void GetFrameColours(FRAME *frame, ULONG *bg_colour, ULONG *text_colour, ULONG *link_colour, ULONG *alink_colour)
{
   if(frame)
   {
      *bg_colour = frame->bg_colour;
      *text_colour = frame->text_colour;
      *link_colour = frame->link_colour;
      *alink_colour = frame->alink_colour;
   }
}

#ifdef OUTPUT_FRAME_INFO
/* Dump the frame tree to the debug output window in MSVC - displaying the frame tree top down */
static void DEBUG_DumpFrameTree(FRAME *startframe)
{
#if defined(_WINDOWS) && defined(OUTPUT_DEBUG_INFO)
    DEBUG_DumpFrame(startframe);
    if (startframe->next)
    {
        DEBUG_DumpFrameTree(startframe->next);
    }
    if (startframe->child)
    {
        DEBUG_DumpFrameTree(startframe->child);
    }
#endif
}

static void DEBUG_DumpFrame(FRAME *frame)
{
#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("0x%08x ; Name: %s ; Src:%s ; Parent:0x%08x ; Child:0x%08x ; Prev:0x%08x ; Next:0x%08x\n", frame, frame->szName, frame->szSrc, frame->parent, frame->child, frame->prev, frame->next);
#endif
}
#endif /* OUTPUT_FRAME_INFO */

/**********************************************************
*  Function Name  : ResolveURL
*
*  Parameters     :
*
*  Description    : Takes a frame reference and a relative URL
*					Produces an absolute URL
*                   szResolvedURL is deemed to have
*					enough space for a maximum URL
***********************************************************/
void ResolveURL(FRAME *frame, UBYTE *szRelativeURL, UBYTE *szResolvedURL)
{
	UBYTE *szAbsoluteBaseURL = NULL;

	/* Determine the base URL to use */
	if (frame != NULL)
	{
		szAbsoluteBaseURL = ((frame->szBaseURI != NULL) && (*(frame->szBaseURI) != '\0'))
            ? frame->szBaseURI : frame->szSrc;
	}

    /* Resolve the relative URL against the base URL */
    APIResolveURL(szRelativeURL, szAbsoluteBaseURL, szResolvedURL);
}

/*****************************************************************************
*
* Function Name : GetTopFrame
* Description   : Gets the top level frame for the current page being
*                 displayed
*
* Parameters    : void
* Changes       :
* Returns       : FRAME * - pointer to the top level frame
*
*****************************************************************************/
FRAME *GetTopFrame(void)
{
    return g_TopFrame;
}
