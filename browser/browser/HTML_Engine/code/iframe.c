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
*  Task/Module Name    :  Still I-Frame Image handler
*  File Name           :  iframe.c
*  Author              :  Steve Taylor
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.30.1.0.1.2  $$Author:   sreenathr  $$Date:   Jun 22 2007 14:22:52  $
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
#include "apigui.h"
#include "apigui32.h"
#include "apigfx.h"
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
#include "iframe.h"
#include "image.h"
#include "bg_image.h"
#include "bpalette.h"
#include "htmltag.h"
#include "css.h"
#include "actobj.h"
#ifdef FORMS_INCLUDED
#include "form.h"
#endif
#include "table.h"
#include "video.h"
#include "htmlpars.h"

#ifdef STILLPLANE_SUPPORTED
typedef struct tagPENDING_IFRAME_LIST
{
    CONTENT_OBJ *content_obj;
    USHORT x;
    USHORT y;
    USHORT width;
    USHORT height;
	USHORT border;
    struct tagPENDING_IFRAME_LIST *next;
} PENDING_IFRAME_LIST;

#define FIRST_IFRAME_QUALIFIER	(100)

static PENDING_IFRAME_LIST *f_PendingIframeList = NULL;
static CONTENT_OBJ *mpeg_iframe_obj = NULL;
static FRAME *f_SavedFrame=NULL;
static USHORT f_SavedX=0;
static USHORT f_SavedY=0;
static USHORT f_SavedWidth=0;
static USHORT f_SavedHeight=0;
static USHORT f_SavedBorder=0;
static UBYTE f_ubIframeEventQualifier=FIRST_IFRAME_QUALIFIER;
#endif

/*****************************************************************************
*
* Function Name :   IFrame_Init
* Description   :   Initialise all IFrame globals. Call on browser launch.
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
void IFrame_Init( void )
{
#ifdef STILLPLANE_SUPPORTED
	f_PendingIframeList = NULL;
    if (mpeg_iframe_obj)
    {
        BROWSER_free(mpeg_iframe_obj);
        mpeg_iframe_obj = NULL;
    }
	f_SavedFrame=NULL;
	f_SavedX=0;
	f_SavedY=0;
	f_SavedWidth=0;
	f_SavedHeight=0;
	f_SavedBorder=0;
	f_ubIframeEventQualifier=FIRST_IFRAME_QUALIFIER;
    g_RenderingIFrameImage=FALSE;
#endif
}


/*****************************************************************************
*
* Function Name :   IFrame_DisplayIFrameImage
* Description   :   Display the IFrame image in the given area starting at the required coords
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS IFrame_DisplayIFrameImage(CONTENT_OBJ *content_obj, USHORT x, USHORT y, USHORT width, USHORT height, USHORT border)
{
#ifndef STILLPLANE_SUPPORTED
    return(ERROR);
#else
    STATUS status=ERROR;

    if (IFrame_ValidateSize(width, height)
        && IFrame_ValidatePos(x, y))
    {
        /* Only decode one I-Frame at a time */
        if (!mpeg_iframe_obj)
        {
			f_ubIframeEventQualifier++;
			if (f_ubIframeEventQualifier==0)
			{
				f_ubIframeEventQualifier = FIRST_IFRAME_QUALIFIER;
			}
            status = APIDrawDataToStillPlane(content_obj->data, content_obj->size, (USHORT)(x + g_AreaXStart), (USHORT)(y==0 ? 0 : (y + g_AreaYStart)), f_ubIframeEventQualifier); /* iframe, num_bytes, x, y, identifier */
            if (status==OK)
            {
#if defined(OUTPUT_DEBUG_INFO) && defined(OUTPUT_IFRAME_INFO)
                DEBUG_OutputDebugString("IFrame_DisplayIFrameImage: APIDrawDataToStillPlane(..., %u, %u, %u, %u) returned OK\n", size, (USHORT)(x + g_AreaXStart), (USHORT)(y==0 ? 0 : (y + g_AreaYStart)), f_ubIframeEventQualifier);
#endif
                f_SavedX = x;
                f_SavedY = y;
                f_SavedWidth = width;
                f_SavedHeight = height;
				f_SavedBorder = border;

                /* Keep the data until the I-Frame has been decoded */
                mpeg_iframe_obj = content_obj;
                BgImage_InvalidateLastBgImage(FALSE);
            }
        }
        else
        {
            /* Add the I-Frame to the pending list - to be decoded when the previous I-Frame is finished */
            PENDING_IFRAME_LIST *new_iframe = BROWSER_malloc(sizeof(PENDING_IFRAME_LIST));
            if (new_iframe)
            {
#if defined(OUTPUT_DEBUG_INFO) && defined(OUTPUT_IFRAME_INFO)
                DEBUG_OutputDebugString("IFrame_DisplayIFrameImage: Adding IFrame image to pending list (%u, %u, %u)\n", size, x, y);
#endif
				PENDING_IFRAME_LIST *tail = f_PendingIframeList;
				while (tail && tail->next)
				{
					tail = tail->next;
				}
                new_iframe->next = NULL;
                new_iframe->content_obj = content_obj;
                new_iframe->x = x;
                new_iframe->y = y;
                new_iframe->width = width;
                new_iframe->height = height;
				new_iframe->border = border;
				if (tail)
				{
					tail->next = new_iframe;
				}
				else
				{
					f_PendingIframeList = new_iframe;
				}
                status = OK;
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"IFrame_DisplayIFrameImage new_iframe");
            }
        }
    }
    else
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("MPEG I-Frame failed size/height/width restrictions (%u, %u, %u x %u) y offset=%u\n", x, y, width, height, g_AreaYStart);
#endif
    }

    if (status==OK)
    {
        /* CQ14105 WG : If there is a content object associated with the frame associated
           with the I-frame content object then we need to save a reference to the frame
           so that we can trigger any remaining HTML that needs parsing (or highlight the
           intial active object within the frame). NOTE: We always pause the process of
           parsing HTML whilst an I-frame is being rendered. */
        if (content_obj->frame->content_obj != NULL)
        {
            f_SavedFrame = content_obj->frame;
        }
        else
        {
            f_SavedFrame = NULL;
        }

		content_obj->frame->background = (UBYTE)TT_IFRAMEIMAGE;

        /* Only allow exit from the browser if the I-Frame decoding flag is clear.  This
           flag is checked in Browser_CanExit() and fixes CQ3249 (it is possible to exit
           the browser when an I-Frame is in the process of being rendered).  The exact
           problem that this fixes is that an I-Frame could be requested by the browser
           and before the I-Frame was rendered, the browser is exited.  The I-Frame would
           then be displayed by the iPG.

           cah (CQ58725): It also prevents a new queued HTML page from being requested
           while waiting for an I-Frame to decode from an existing page. */
        g_RenderingIFrameImage=TRUE;
    }
    else
    {
        /* Invalidate the last background I-Frame frame */
        f_SavedFrame = NULL;
    }

    return(status);
#endif /* STILLPLANE_SUPPORTED */
}

/*****************************************************************************
*
* Function Name :   IFrame_HandleDecodeStatus
* Description   :   Called to report I-Frame image decode status
*
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS IFrame_HandleDecodeStatus(ULONG event, void *payload)
{
    STATUS retstatus = OK;
#ifdef STILLPLANE_SUPPORTED

    PL_DRAW_STILL_PICT_STATUS *pl = ((PL_DRAW_STILL_PICT_STATUS *)payload);
    BOOLEAN bBackgroundImage = FALSE;

#if defined(OUTPUT_DEBUG_INFO) && defined(OUTPUT_IFRAME_INFO)
    DEBUG_OutputDebugString("IFrame_HandleDecodeStatus: event_qualifier=%d, status=%d\n", pl->event_qualifier, pl->status);
#endif

    if ((pl->status!=WAITING_FOR_DECODE_COMPLETE) && mpeg_iframe_obj && (pl->event_qualifier==f_ubIframeEventQualifier))
    {
        if ((mpeg_iframe_obj->content_type == CT_BG_IMAGE) || (mpeg_iframe_obj->content_type == CT_TABLE_IMAGE))
        {
            bBackgroundImage = TRUE;
        }
        FreeContentObject(mpeg_iframe_obj);
        mpeg_iframe_obj = NULL;

        IFrame_ShowStillPlane();

        if (f_SavedWidth && f_SavedHeight)
        {
            BOOLEAN bRedrawHourglass = FALSE;

            if (APPMGRIsHourGlassVisible())
            {
                /* CQ16351 WG : Check whether we need to hide the hourglass before
                   we draw our transparent rectangle. These parameters should
                   correspond with the parameters to APIDrawRectangle below. */
                if (APPMGRHideHourGlassArea((USHORT)(f_SavedX + f_SavedBorder),
                                              f_SavedY,
                                              f_SavedWidth,
                                              f_SavedHeight))
	            {
		            bRedrawHourglass = TRUE;
	            }
            }

            /* Draw a transparent rectangle for the I-Frame to be rendered behind */
            /* Remember to compensate for the vertical offset problem... */
            APIDrawRectangleTrueColour(tarea, (USHORT)(f_SavedX + f_SavedBorder),
									(USHORT)(f_SavedX + f_SavedWidth + f_SavedBorder),
									(USHORT)(f_SavedY),
									(USHORT)((int)f_SavedY + (int)f_SavedHeight),
									TRANSP_COLOUR_INDEX);

            if (bRedrawHourglass)
            {
	            Browser_ShowHourGlass(TRUE);
            }
        }

        if (f_PendingIframeList)
        {
            /* There are more I-frames waiting to be decoded in the queue... */
            PENDING_IFRAME_LIST *tmp;
            STATUS status;

#if defined(OUTPUT_DEBUG_INFO) && defined(OUTPUT_IFRAME_INFO)
            DEBUG_OutputDebugString("IFrame_HandleDecodeStatus: Decoding IFrame image from pending list...\n");
#endif

            status = IFrame_DisplayIFrameImage(f_PendingIframeList->content_obj, f_PendingIframeList->x, f_PendingIframeList->y, f_PendingIframeList->width, f_PendingIframeList->height, f_PendingIframeList->border);
            if (status!=OK)
            {
                /* Free the failed iframe object */
                FreeContentObject(f_PendingIframeList->content_obj);
                f_PendingIframeList->content_obj = NULL;
            }

            /* Free the pending item */
            tmp = f_PendingIframeList;
            f_PendingIframeList = f_PendingIframeList->next;
            BROWSER_free(tmp);

            retstatus = STATUS_DEFER_DEFAULT;
        }
        else if (bBackgroundImage && f_SavedFrame)
        {
            /* Continue decoding the HTML in the saved frame */

            TriggerHTML(f_SavedFrame);
            f_SavedFrame = NULL;
        }
    }
#endif /* STILLPLANE_SUPPORTED */
	if(pl->status == OK || pl->status == STILL_PLANE_DATA_ERROR)
	{

	    APPMGRRestoreUserMuteStatusIfRequired();
	}

    return (retstatus);
}

/*****************************************************************************
*
* Function Name :   IFrame_ClearFrame
* Description   :   Clear frame of the current I-Frame image data
*
*
* Parameters    :   None
* Changes       :
* Returns       :
*
*****************************************************************************/
void IFrame_ClearFrame(FRAME *frame)
{
#ifdef STILLPLANE_SUPPORTED
    PENDING_IFRAME_LIST *plist = f_PendingIframeList;
    PENDING_IFRAME_LIST *last = NULL;

    /* Remove all pending I-Frame images for the frame */
    while (plist)
    {
        if (plist->content_obj->frame == frame)
        {
            if (plist->content_obj)
            {
                FreeContentObject(plist->content_obj);
                plist->content_obj = NULL;
            }
            if (last)
            {
                last->next = plist->next;
            }
            if (plist==f_PendingIframeList)
            {
                f_PendingIframeList = plist->next;
            }
            BROWSER_free(plist);
        }
        else
        {
            last = plist;
        }
        plist = (last ? last->next : NULL);
    }
#endif
}

/*****************************************************************************
*
* Function Name :   IFrame_ClearAll
* Description   :   Clear all of the current I-Frame image data
*
*
* Parameters    :   None
* Changes       :
* Returns       :
*
*****************************************************************************/
void IFrame_ClearAll(void)
{
#ifdef STILLPLANE_SUPPORTED
    /* Clear up the currently pending IFrame */
    if (mpeg_iframe_obj)
    {
        BROWSER_free(mpeg_iframe_obj);
        mpeg_iframe_obj = NULL;
    }
    /* Clear up all pending IFrame images */
    while (f_PendingIframeList)
    {
        PENDING_IFRAME_LIST *next = f_PendingIframeList->next;
        if (f_PendingIframeList->content_obj)
        {
            FreeContentObject(f_PendingIframeList->content_obj);
            f_PendingIframeList->content_obj = NULL;
        }
        BROWSER_free(f_PendingIframeList);
        f_PendingIframeList = next;
    }
    f_SavedFrame = NULL;
    /* Turn off the still plane */
    if (!g_bKeepOriginalStillPlaneImage)
	{
		APIEnableStillPlane(FALSE);
	}
#endif
}

/*****************************************************************************
*
* Function Name :   IFrame_ValidateSize
* Description   :   Validate I-Frame size against any hardware restrictions
*
*
* Parameters    :   width, height : size of I-Frame
* Changes       :
* Returns       :   BOOLEAN
*
*****************************************************************************/
BOOLEAN IFrame_ValidateSize(USHORT width, USHORT height)
{
    BOOLEAN retstate=FALSE;

#ifdef STILLPLANE_SUPPORTED

    if (((width % IFRAME_IMAGE_WIDTH_ALIGNMENT)==0) && ((height % IFRAME_IMAGE_HEIGHT_ALIGNMENT)==0))
    {
        retstate=TRUE;
    }
    else
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("MPEG I-Frame failed size/height/width restrictions (%u x %u)\n", width, height);
#endif
    }

#endif /* STILLPLANE_SUPPORTED */

    return(retstate);
}

/*****************************************************************************
*
* Function Name :   IFrame_ValidatePos
* Description   :   Validate I-Frame position against any hardware restrictions
*
*
* Parameters    :   x,y : coords of I-Frame
* Changes       :
* Returns       :   BOOLEAN
*
*****************************************************************************/
BOOLEAN IFrame_ValidatePos(USHORT x, USHORT y)
{
    BOOLEAN retstate=FALSE;

#ifdef STILLPLANE_SUPPORTED

    if ((((x + g_AreaXStart) % IFRAME_IMAGE_X_ALIGNMENT)==0)
        && ((((y + g_AreaYStart) % IFRAME_IMAGE_Y_ALIGNMENT)==0)
            || (y==0)))
    {
        retstate=TRUE;
    }
    else
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("MPEG I-Frame failed position restrictions (%u, %u) y offset=%u\n", x, y, g_AreaYStart);
#endif
    }
#endif /* STILLPLANE_SUPPORTED */

    return(retstate);
}

/*****************************************************************************
*
* Function Name :   IFrame_ShowStillPlane
* Description   :   Shows the still plane
*
*
* Parameters    :   None
* Changes       :
* Returns       :
*
*****************************************************************************/
void IFrame_ShowStillPlane(void)
{
#ifdef STILLPLANE_SUPPORTED

    /* Turn on the still plane */
    APIEnableStillPlane(TRUE);

	/* CQ22402 SK 120803
	 * We want to switch off the video plane irrespective of whether video is already showing
	 * to coerce the TP3 into action. Just don't do it if showing windowed video.
	 */

    if (Video_IsShowingFullScreen() || !Video_IsShowing())
    {/* Turn off the video plane */
        Video_Hide(NULL);
    }

#endif /* STILLPLANE_SUPPORTED */
}

