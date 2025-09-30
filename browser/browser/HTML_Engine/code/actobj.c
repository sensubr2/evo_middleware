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
*  Task/Module Name    :  Active object handler
*  File Name           :  actobj.c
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
*  $Revision:   1.60.1.0  $$Author:   sujayb  $$Date:   Feb 09 2007 10:11:00  $
*
******************************************************************************/

#include <string.h>
#include <stdlib.h> /* for abs */

#include "brow_cfg.h"

#include "type.h"
#include "apitype.h"

#include "apigui.h"
#include "apigui32.h"


#include "apievent.h"

#include "apiofs.h"

#include "jsapi.h"

#include "brow_lib.h"

#include "frame.h"
#include "browser.h"
#include "actobj.h"
#include "page.h"
#include "javascr.h"

static ACTOBJ *f_active_actobj = NULL;        /* Currently highlighted active object */
static ACTOBJ *f_selected_actobj = NULL;      /* Last object encountered that was specified as being highlighted */
static ACTOBJ *f_prev_actobj = NULL;		  /* Previously highlighted active object */
static ACTOBJ *f_first_actobj = NULL;         /* First active object added */
static ACTOBJ *f_first_enabled_actobj = NULL; /* First enabled active object added */
static ACTOBJ *f_last_actobj = NULL;          /* Last active object added */
static ACTOBJ *f_last_enabled_actobj = NULL;  /* Last enabled active object added */
static ACTOBJ *f_js_focus_actobj = NULL;      /* Object that has had focus set with JS */
static ACTOBJ *f_js_blur_actobj = NULL;       /* Object that has had focus blurred with JS */

static ACTOBJ *FindNearestActobj(ULONG event);
static STATUS HighlightActobj(ACTOBJ *actobj);
static BOOLEAN IsNewPointNearer(USHORT cur_x, USHORT cur_y, USHORT cur_w,
								 USHORT newobj_x, USHORT newobj_y, USHORT newobj_w,
								 USHORT oldobj_x, USHORT oldobj_y, USHORT oldobj_w,
								 BOOLEAN bFavourRight);

static ACTOBJ *GetNextActobj(void);
static ACTOBJ *GetPrevActobj(void);
static void HighlightObject(ACTOBJ *object);
static void DehighlightObject(ACTOBJ *object);
static ACTOBJ *GetActObj(void *widget);


#define DELETE_OBJECT(obj) if((obj)->methods->Delete) ((*((obj)->methods->Delete))((obj)->widget));

/*****************************************************************************
*
* Function Name :   GetCurrentActobj
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
ACTOBJ *GetCurrentActobj(void)
{
	return(f_last_actobj);
}

/*****************************************************************************
*
* Function Name :   GetActiveObj
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
ACTOBJ *GetActiveObj(void)
{
	return(f_active_actobj);
}

/*****************************************************************************
*
* Function Name :   GetActiveObj
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
ACTOBJ *GetFirstActiveObj(void)
{
    return(f_first_actobj);
}

/*****************************************************************************
*
* Function Name :   AddActobj
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
ACTOBJ *AddActobj(TAG tag, void *widget, const ACTOBJ_METHODS *methods, UBYTE flags,
                  BOOLEAN bIsLink, BOOLEAN bSelected)
{
   ACTOBJ *actobj;

   actobj = (ACTOBJ *)BROWSER_malloc(sizeof(ACTOBJ));
   if(actobj) /* ensure there is space */
   {
		memset(actobj, 0, sizeof(ACTOBJ));

        actobj->prev = NULL;
        actobj->next = NULL;
        actobj->widget = widget;
        actobj->methods = methods;
        actobj->bIsLink = bIsLink;
        actobj->flags = flags | AOFLAG_OBJECT_BLURRED;
        if (bSelected)
        {
            if (!FLAGSET(actobj->flags, AOFLAG_DISABLED))
            {
                f_selected_actobj = actobj;
            }
        }
        actobj->frame = GetCurrentFrame();
        actobj->jsObject = NULL;

        if (!f_first_actobj)
        {
            f_first_actobj = actobj;
        }
        if (f_last_actobj)
        {
            f_last_actobj->next = actobj;
            actobj->prev = f_last_actobj;
        }
        f_last_actobj = actobj;
        if ( FLAGSET( actobj->flags, AOFLAG_DISABLED ) == FALSE)
        {
            f_last_enabled_actobj = actobj;
            if (!f_first_enabled_actobj)
            {
                f_first_enabled_actobj = actobj;
            }
        }

		actobj->tag = tag;
   }
   else
   {
        Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddActobj: actobj");
   }

   return actobj;
}

/*****************************************************************************
*
* Function Name :   GetActiveFrame
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
FRAME *GetActiveFrame(void)
{
    return(f_active_actobj ? f_active_actobj->frame : NULL);
}

/*****************************************************************************
*
* Function Name :   HighlightActobj
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static STATUS HighlightActobj(ACTOBJ *actobj)
{
    ACTOBJ *saved_current_active_object;
    BOOLEAN bOverrideHighlight = FALSE;
    STATUS status = STATUS_CONTINUE;


    if (actobj != NULL)
    {
        if (f_active_actobj != NULL)
        {
            if (f_active_actobj != actobj)
            {
                /* Save a pointer to the current active object */
                saved_current_active_object = f_active_actobj;

                DehighlightObject(f_active_actobj);
                status = OK;

                /* If the current active object has changed as a result of
                   dehighlighting the current active object then we need
                   to override any highlighting as the focus will have been
                   already set (and highlighted) by JavaScript */
                if (f_active_actobj != saved_current_active_object)
                {
                    bOverrideHighlight = TRUE;
                }
                else
                {
                    f_prev_actobj = f_active_actobj;
                    f_active_actobj = actobj;
                }
            }
        }
        else
        {
            f_active_actobj = actobj;
        }
        if (!bOverrideHighlight)
        {
            HighlightObject(f_active_actobj);
            status = OK;
        }
    }
    return status;
}

/*****************************************************************************
*
* Function Name :   SetActobj
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
void SetActobj(void *widget)
{
    ACTOBJ *setActObj = f_first_enabled_actobj;

    while (setActObj)
    {
        if (setActObj->widget == widget)
        {
            if ( FLAGSET( setActObj->flags, AOFLAG_DISABLED ) == FALSE )
            {
                if (f_active_actobj)
                {
                    DehighlightObject( f_active_actobj);
					f_prev_actobj = f_active_actobj;
                }
                f_active_actobj = setActObj;
                HighlightObject( f_active_actobj);
            }
            break; /* out of the while loop */
        }
        setActObj = setActObj->next;
    }
}

/*****************************************************************************
*
* Function Name :   ClearActobj
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
void ClearActobj(void *widget)
{
   if (f_active_actobj && (f_active_actobj->widget == widget) )
   {
      DehighlightObject( f_active_actobj );
   }
}

/*****************************************************************************
*
* Function Name : HighlightInitialActobj
* Description   :
*
* Parameters    :
* Changes       : f_active_actobj
* Returns       :
*
*****************************************************************************/
void HighlightInitialActobj(UBYTE *szTargetFrame)
{
    FRAME *target = NULL;
    ACTOBJ *activeObj = NULL;

    /* Use any object that JavaScript has specified to be highlighted */
    if (f_js_focus_actobj != NULL)
    {
        activeObj = f_js_focus_actobj;
    }
    /* ...or use the last object that was specified as being selected
       e.g. <A HREF="somepage.htm" SELECTED> */
    else if (f_selected_actobj != NULL)
    {
        activeObj = f_selected_actobj;
    }
    /* Otherwise look at the frame name provided */
    else if (szTargetFrame != NULL)
    {
        if (*szTargetFrame != '\0')
        {
            target = FindFrame(szTargetFrame);

            if (target != NULL)
            {
                /* If the current active object is not associated with the target frame
                   then we need to search the list of enabled active objects to find an
                   object to highlight */
                if (!((f_active_actobj != NULL) &&
                      (f_active_actobj->frame == target)))
                {
                    /* Search the list of enabled active objects */
                    activeObj = f_first_enabled_actobj;

                    while (activeObj != NULL)
                    {
                        /* Choose this object if it is not disabled and is located
                           within the target frame */
                        if (!FLAGSET(activeObj->flags, AOFLAG_DISABLED) &&
                            (activeObj->frame == target))
                        {
                            break;
                        }
                        activeObj = activeObj->next;
                    }
                }
            }
        }
    }

    /* If we have still not chosen our object */
    if (activeObj == NULL)
    {
        /* Choose the currently active object if it is not disabled */
        if (f_active_actobj != NULL)
        {
            if (!FLAGSET(f_active_actobj->flags, AOFLAG_DISABLED))
            {
                activeObj = f_active_actobj;
            }
        }

        /* Otherwise choose the first enabled active object */
        if (activeObj == NULL)
        {
            activeObj = f_first_enabled_actobj;
        }
    }

    if (activeObj != NULL)
    {
        /* Only attempt to highlight the object if it does not match the object
           blurred by JavaScript AND it does not match the current active object
           (as we don't wan't to re-highlight an object that is already highlighted)*/
        if ((activeObj != f_js_blur_actobj) && (activeObj != f_active_actobj))
        {
            HighlightActobj(activeObj);
        }
        /* Otherwise we need to set this as the currently active active object
           so that users are able to at least navigate to other links within
           the page despite no highlight being rendered initially. */
        else
        {
            f_active_actobj = activeObj;
        }
    }

    /* Always reset the last object encountered that was specified as being
       selected as this only effects the initial object highlight */
    f_selected_actobj = NULL;
}

/*****************************************************************************
*
* Function Name :   ClearAllActobjs
* Description   :   Frees all actobj data associated with this frame
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
void ClearAllActobjs(FRAME *frame)
{
    /* step through all the active objects */
    ACTOBJ *actobj = f_first_actobj;
    ACTOBJ *temp;

    while (actobj)
    {
        temp = actobj->next;

        if (actobj->frame == frame)
        {
            if (actobj->jsObject)
            {
				JS_ClearScope(g_JavascriptContext, actobj->jsObject);
                JS_RemoveRoot(g_JavascriptContext, &actobj->jsObject);
            }
            if (actobj->prev)
            {
                actobj->prev->next = actobj->next;
            }
            if (actobj->next)
            {
                actobj->next->prev = actobj->prev;
            }
            if (actobj == f_first_actobj)
            {
                f_first_actobj = actobj->next;
            }
            if (actobj == f_last_actobj)
            {
                f_last_actobj = f_last_actobj->prev;
            }
            if (actobj == f_first_enabled_actobj)
            {
                /* CQ8687 WG : Search the list of active objects for an enabled widget
                   starting with the first object. Ensure that we clear the first enabled
                   active object if no such widget can be found. */
                f_first_enabled_actobj = f_first_actobj;
                while ((f_first_enabled_actobj != NULL) && (FLAGSET(f_first_enabled_actobj->flags, AOFLAG_DISABLED) == TRUE))
                {
                    f_first_enabled_actobj = f_first_enabled_actobj->next;
                }
            }
            if (actobj == f_last_enabled_actobj)
            {
                /* CQ8687 WG : Search the list of active objects for an enabled widget
                   starting with the last object. Ensure that we clear the last enabled
                   active object if no such widget can be found. */
                f_last_enabled_actobj = f_last_actobj;
                while ((f_last_enabled_actobj != NULL) && (FLAGSET(f_last_enabled_actobj->flags, AOFLAG_DISABLED) == TRUE))
                {
                    f_last_enabled_actobj = f_last_enabled_actobj->prev;
                }
            }
            if (actobj == f_active_actobj)
            {
                f_active_actobj = NULL;
            }
            if (actobj == f_prev_actobj)
            {
                f_prev_actobj = NULL;
            }
            if (actobj == f_js_focus_actobj)
            {
                f_js_focus_actobj = NULL;
            }
            if (actobj == f_js_blur_actobj)
            {
                f_js_blur_actobj = NULL;
            }
            DELETE_OBJECT(actobj);
            BROWSER_free(actobj);
        }
        actobj = temp;
    }
}

/*****************************************************************************
*
* Function Name :   ActobjEvent
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS ActobjEvent(ULONG event, ULONG eventMask, void *payload)
{
    STATUS status=STATUS_CONTINUE;

    if(f_active_actobj != NULL)
    {
        if (f_active_actobj->methods->EventHandler)
        {
            status = (*f_active_actobj->methods->EventHandler)(f_active_actobj->widget, event, eventMask, payload);
        }
        else
        {
            status = ActobjDefaultHandler(f_active_actobj->widget, event, eventMask, payload);
        }
    }
    else
    {
        status = ActobjDefaultHandler(NULL, event, eventMask, payload);
    }

    return status;
}

/*****************************************************************************
*
* Function Name :   ActobjDefaultHandler
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS ActobjDefaultHandler(void *widget, ULONG event, ULONG eventMask, void *payload)
{
    STATUS status=STATUS_CONTINUE;

	switch(event)
	{
        case EV_IR_KEY_UP:
        case EV_FP_KEY_UP:
        case EV_IR_KEY_DOWN:
        case EV_FP_KEY_DOWN:
        case EV_IR_KEY_LEFT:
        case EV_FP_KEY_LEFT:
        case EV_IR_KEY_RIGHT:
        case EV_FP_KEY_RIGHT:

            status = HighlightActobj(FindNearestActobj(event));
            break;
		default:
			break;
	}

    return status;
}

/*****************************************************************************
*
* Function Name :   FindNearestActobj
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static ACTOBJ *FindNearestActobj(ULONG event)
{
    ACTOBJ *ret = NULL;
    ACTOBJ *actobj = NULL;
    ACTOBJ *furthest = NULL;

    /* Need a currently highlighted active object */
    if (f_active_actobj)
    {
        if ((event == EV_IR_KEY_LEFT) || (event == EV_FP_KEY_LEFT))
        {
            /* Get the previous active object */
            ret = GetPrevActobj();
        }
        else if ((event==EV_IR_KEY_RIGHT) || (event==EV_FP_KEY_RIGHT))
        {
            /* Get the next active object */
            ret = GetNextActobj();
        }
        else
        {
			USHORT tmph;
			USHORT cur_x, cur_y, cur_w;
			USHORT ret_x=0, ret_y=0, ret_w=0;
			USHORT furthest_x=0, furthest_y=0;
			USHORT prev_x, prev_y;
			USHORT x, y, w;
			BOOLEAN bFavourRight=FALSE;

			APIGetOSDObjectPos(f_active_actobj->tag, &cur_x, &cur_y);
			APIGetOSDObjectSize(f_active_actobj->tag, &tmph, &cur_w);

			/* If we have a previous link, check its position to see whether we should
			   favour the right of the screen for the next link we choose */
			if (f_prev_actobj)
			{
				if (APIGetOSDObjectPos(f_prev_actobj->tag, &prev_x, &prev_y) == OK)
				{
					if (prev_x > cur_x)
					{
						bFavourRight = TRUE;
					}
				}
			}

            actobj = (f_active_actobj->next ? f_active_actobj->next : f_first_enabled_actobj);

			while (actobj && (actobj != f_active_actobj))
            {
                if (FLAGSET( actobj->flags, AOFLAG_DISABLED ) == FALSE)
                {
					APIGetOSDObjectPos(actobj->tag, &x, &y);
					APIGetOSDObjectSize(actobj->tag, &tmph, &w);

                    switch (event)
                    {
                        case EV_IR_KEY_UP:
                        case EV_FP_KEY_UP:
                            if (y < cur_y)
                            {
                                if (!ret || IsNewPointNearer(cur_x,cur_y,cur_w,x,y,w,ret_x,ret_y,ret_w,bFavourRight))
                                {
                                    ret = actobj;
									ret_x = x;
									ret_y = y;
									ret_w = w;
                                }
                            }
                            /* Keep track of the furthest away object below the current active object to support wrap around from top to bottom */
                            if ((y > cur_y) && (!furthest || (furthest && (furthest_y <= y))))
                            {
                                if ((!furthest)
                                    || ((furthest
										&& (abs(y - cur_y) > abs(furthest_y - cur_y)))
											|| ((y == furthest_y) && (abs(x - cur_x) < abs(furthest_x - cur_x))))
                                   )
                                {
                                    furthest = actobj;
									furthest_x = x;
									furthest_y = y;
                                }
                            }
                            break;
                        case EV_IR_KEY_DOWN:
                        case EV_FP_KEY_DOWN:
                            if (y > cur_y)
                            {
                                if (!ret || IsNewPointNearer(cur_x,cur_y,cur_w,x,y,w,ret_x,ret_y,ret_w,bFavourRight))
                                {
                                    ret = actobj;
									ret_x = x;
									ret_y = y;
									ret_w = w;
                                }
                            }
                            /* Keep track of the furthest away object above the current active object to support wrap around from bottom to top*/
                            if ((y < cur_y) && (!furthest || (furthest && (furthest_y >= y))))
                            {
                                if ((!furthest)
                                    || ((furthest
										&& (abs(y - cur_y) > abs(furthest_y - cur_y)))
											|| ((y == furthest_y) && (abs(x - cur_x)
												< abs(furthest_x - cur_x))))
                                   )
                                {
                                    furthest = actobj;
									furthest_x = x;
									furthest_y = y;
                                }
                            }
                            break;
                        default:
                            break;
                    }
                }

                actobj = actobj->next;
                if (!actobj)
                {
                    actobj = f_first_enabled_actobj;
                }
            }
        }
    }
	else
	{
		HighlightInitialActobj(NULL);
	}

    /* Special case: up and down may wrap around the screen if necessary */
    if (!ret)
    {
        if ((event==EV_IR_KEY_UP) || (event==EV_FP_KEY_UP)
			|| (event==EV_IR_KEY_DOWN) || (event==EV_FP_KEY_DOWN))
        {
            ret = furthest;
        }
    }

    return ret;
}

/*****************************************************************************
*
* Function Name :   IsNewPointNearer
* Description   :   Returns whether the new actobj is closer to the current
*                   position than the old actobj (by calculating direct distance)
*
* Parameters    :
* Changes       :
* Returns       :   BOOLEAN - TRUE if nearer, FALSE if not
*
*****************************************************************************/
#define X_WEIGHT	(2)
static BOOLEAN IsNewPointNearer(USHORT cur_x, USHORT cur_y, USHORT cur_w,
								 USHORT newobj_x, USHORT newobj_y, USHORT newobj_w,
								 USHORT oldobj_x, USHORT oldobj_y, USHORT oldobj_w,
								 BOOLEAN bFavourRight)
{
    ULONG sq_distance_to_old, sq_distance_to_new;
    ULONG x_diff, y_diff;

	/* if links overlap, x_diff is irrelevant.
	   otherwise calculate x_diff from nearest edges but weight it so that y takes priority */
	if (((cur_x >= oldobj_x) && (cur_x < (oldobj_x + oldobj_w)))
		|| ((oldobj_x >= cur_x) && (oldobj_x < (cur_x + cur_w))))
	{
		x_diff = 0;
	}
	else if (cur_x > oldobj_x)
	{
		x_diff = (ULONG)((ULONG)(abs(cur_x - (oldobj_x + oldobj_w - 1)) )* X_WEIGHT);
	}
	else
	{
		x_diff = (ULONG)((ULONG)abs((cur_x + cur_w - 1) - oldobj_x) * X_WEIGHT);
	}

    y_diff = (ULONG)abs(cur_y - oldobj_y);
    sq_distance_to_old = (x_diff * x_diff) + (y_diff * y_diff);

	/* if links overlap, x_diff is irrelevant.
	   otherwise calculate x_diff from nearest edges but weight it so that y takes priority */
	if (((cur_x>=newobj_x) && (cur_x<(newobj_x+newobj_w)))
		|| ((newobj_x>=cur_x) && (newobj_x<(cur_x+cur_w))))
	{
		x_diff = 0;
	}
	else if (cur_x > newobj_x)
	{
		x_diff = (ULONG)((ULONG)abs(cur_x - (newobj_x + newobj_w - 1)) * X_WEIGHT);
	}
	else
	{
		x_diff = (ULONG)((ULONG)abs((cur_x + cur_w - 1) - newobj_x) * X_WEIGHT);
	}

    y_diff = (ULONG)abs(cur_y - newobj_y);
    sq_distance_to_new = (x_diff * x_diff) + (y_diff * y_diff);

	/* return TRUE if new link is nearer than old link
	   OR if distance is the same and we are favouring the right of the screen
	   otherwise return FALSE */
	if ((sq_distance_to_new < sq_distance_to_old)
		|| ((sq_distance_to_new == sq_distance_to_old) && bFavourRight && (newobj_x > cur_x)))
	{
		return(TRUE);
	}
	else
	{
		return(FALSE);
	}
}

static const LINE_FORMAT border_lf = { LINE_NORM, DEFAULT_BORDER_WIDTH };

/*****************************************************************************
*
* Function Name : HighlightOSDObject
* Description   : Highlight the given OSD object
*
* Parameters    : OSD object TAG
* Changes       :
* Returns       :
*
*****************************************************************************/
void HighlightOSDObject(TAG tag)
{
    USHORT type;
    USHORT x,y,w,h;
    TAG area_tag;
    OSDOBJFORMAT_TRUECOLOUR *pf;
	UBYTE offset=0;

	APIGetOSDObjectType(tag, &type);
	APIGetOSDObjectFormatTrueColour(tag, (const OSDOBJFORMAT_TRUECOLOUR **)&pf);
	APIGetOSDObjectPos(tag, &x, &y);
	APIGetOSDObjectSize(tag, &h, &w);
	APIGetOSDObjectArea(tag, &area_tag);
	type = type | OSDOBJ_TRUECOLOUR_MASK;
	if (type==OSDOBJ_TYPE_STRING_FONT_TRUECOLOUR)
	{
		/* CQ2075 - Highlight border is normally drawn above and to left of object */
		/* Draw border within object size for text and button objects */
		offset = pf->border_width;
	}

	/*APIDrawFrame(area_tag, (USHORT)(x - pf->border_width + offset), (USHORT)(x + w),
				(USHORT)(y - pf->border_width + offset), (USHORT)(y + h),
				pf->border_colour2, &border_lf);
	*/

	APIDrawFrameTrueColour(area_tag, (USHORT)(x - pf->border_width + offset), (USHORT)(x + w),
				(USHORT)(y - pf->border_width + offset), (USHORT)(y + h),
				pf->border_colour2, &border_lf);
}

/*****************************************************************************
*
* Function Name : DehighlightOSDObject
* Description   : Dehighlight the given OSD object
*
* Parameters    : OSD object TAG
* Changes       :
* Returns       :
*
*****************************************************************************/
void DehighlightOSDObject(TAG tag)
{
    USHORT type;
    USHORT x,y,w,h;
    TAG area_tag;
    OSDOBJFORMAT_TRUECOLOUR *pf;
	UBYTE offset=0;

	APIGetOSDObjectType(tag, &type);
	APIGetOSDObjectFormatTrueColour(tag, (const OSDOBJFORMAT_TRUECOLOUR **)&pf);
	APIGetOSDObjectPos(tag, &x, &y);
	APIGetOSDObjectSize(tag, &h, &w);
	APIGetOSDObjectArea(tag, &area_tag);
	type = type | OSDOBJ_TRUECOLOUR_MASK;
	if (type==OSDOBJ_TYPE_STRING_FONT_TRUECOLOUR)
	{
		/* CQ2075 - Highlight border is normally drawn above and to left of object */
		/* Draw border within object size for text and button objects */
		offset = pf->border_width;
	}

	APIDrawFrameTrueColour(area_tag, (USHORT)(x - pf->border_width + offset), (USHORT)(x + w),
				(USHORT)(y - pf->border_width + offset), (USHORT)(y + h),
				pf->fill_colour, &border_lf);
}

/*****************************************************************************
*
* Function Name : GetNextActobj
* Description   : Gets the next active object i.e. the next in sequence when
*                 reading objects across the screen from left to right in a
*                 downwards direction
*
* Parameters    :
* Changes       :
* Returns       : ACTOBJ * - pointer to the next active object
*
*****************************************************************************/
static ACTOBJ *GetNextActobj(void)
{
    ACTOBJ *tmpObj = NULL;
    ACTOBJ *nextInline = NULL;  /* Next object inline at same Y pos */
    ACTOBJ *nextOffset = NULL;  /* Best next object NOT at same Y pos */
    USHORT dX = 0, tmp_dX = 0;
	USHORT cur_x, cur_y, tmp_x, tmp_y, nextobj_x=0, nextobj_y=0;

    if (f_active_actobj)
    {
        tmpObj = f_first_enabled_actobj;

		APIGetOSDObjectPos(f_active_actobj->tag, &cur_x, &cur_y);

        /* For each active object */
        while (tmpObj)
        {
			APIGetOSDObjectPos(tmpObj->tag, &tmp_x, &tmp_y);

            /* If the object is not currently active and it is enabled */
            if ((tmpObj != f_active_actobj) &&
                !FLAGSET(tmpObj->flags, AOFLAG_DISABLED))
            {
                /* Found an object that appears to the right of the current
                   active object and is on the same Y axis */
                if ((cur_y == tmp_y) &&
                    (tmp_x > cur_x))
                {
                    tmp_dX = tmp_x - cur_x;

                    /* If we haven't found another object on the same Y axis
                       as the current active object or we have but this one
                       is closer to the current object */
                    if (!nextInline || (tmp_dX < dX))
                    {
                        dX = tmp_dX;
                        nextInline = tmpObj;
                    }
                }

                /* If we haven't found a next object on the same Y axis as
                   the current active object then check for a best next
                   object as close as possible to this axis */
                if (!nextInline)
                {
                    /* Must be below current object */
                    if (tmp_y > cur_y)
                    {
                        /* No offset found yet or this offset is in a
                           better position than any previously found */
                        if (!nextOffset ||
                            ((nextOffset
								&& (tmp_y < nextobj_y))
									||((tmp_y == nextobj_y) && (tmp_x < nextobj_x))))
                        {
                            nextOffset = tmpObj;
							nextobj_x=tmp_x;
							nextobj_y=tmp_y;
                        }
                    }
                }
            }
            tmpObj = tmpObj->next;
        }
    }
    return (nextInline ? nextInline : nextOffset);
}

/*****************************************************************************
*
* Function Name : GetPrevActobj
* Description   : Gets the previous active object i.e. the previous in
*                 sequence when reading objects across the screen from left to
*                 right in a downwards direction
*
* Parameters    :
* Changes       :
* Returns       : ACTOBJ * - pointer to the previous active object
*
*****************************************************************************/
static ACTOBJ *GetPrevActobj(void)
{
    ACTOBJ *tmpObj = NULL;
    ACTOBJ *prevInline = NULL;  /* Previous object inline at same Y pos */
    ACTOBJ *prevOffset = NULL;  /* Best previous object NOT at same Y pos */
    USHORT dX = 0, tmp_dX = 0;
	USHORT cur_x, cur_y, tmp_x, tmp_y, prev_x=0, prev_y=0;

    if (f_active_actobj)
    {
        tmpObj = f_first_enabled_actobj;

		APIGetOSDObjectPos(f_active_actobj->tag, &cur_x, &cur_y);

        /* For each active object */
        while (tmpObj)
        {
			APIGetOSDObjectPos(tmpObj->tag, &tmp_x, &tmp_y);

            /* If the object is not currently active and it is enabled */
            if ((tmpObj != f_active_actobj) &&
                !FLAGSET(tmpObj->flags, AOFLAG_DISABLED))
            {
                /* Found an object that appears to the left of the current
                   active object and is on the same Y axis */
                if ((cur_y == tmp_y) &&
                    (tmp_x < cur_x))
                {
                    tmp_dX = cur_x - tmp_x;

                    /* If we haven't found another object on the same Y axis
                       as the current active object or we have but this one
                       is closer to the current object */
                    if (!prevInline || (tmp_dX < dX))
                    {
                        dX = tmp_dX;
                        prevInline = tmpObj;
                    }
                }

                /* If we haven't found a previous object on the same Y axis
                   as the current active object then check for a best previous
                   object as close as possible to this axis */
                if (!prevInline)
                {
                    /* Must be above current object */
                    if (tmp_y < cur_y)
                    {
                        /* No offset found yet or this offset is in a
                           better position than any previously found */
                        if (!prevOffset ||
                            ((prevOffset
								&& (tmp_y > prev_y))
									||((tmp_y == prev_y) && (tmp_x > prev_x))))
                        {
                            prevOffset = tmpObj;
							prev_x=tmp_x;
							prev_y=tmp_y;
                        }
                    }
                }
            }
            tmpObj = tmpObj->next;
        }
    }
    return (prevInline ? prevInline : prevOffset);
}

/*****************************************************************************
*
* Function Name : HighlightObject
* Description   : Highlights an active object on screen
*
* Parameters    : object - Pointer to an active object to highlight
* Changes       :
* Returns       :
*
*****************************************************************************/
static void HighlightObject(ACTOBJ *object)
{
    if (object != NULL)
    {
        object->flags &= ~AOFLAG_OBJECT_BLURRED;

        if (object->methods->Highlight != NULL)
        {
            (*(object->methods->Highlight))(object->widget);
        }
    }
}

/*****************************************************************************
*
* Function Name : DehighlightObject
* Description   : Dehighlights an active object on screen
*
* Parameters    : object - Pointer to an active object to highlight
* Changes       :
* Returns       :
*
*****************************************************************************/
static void DehighlightObject(ACTOBJ *object)
{
    if (object != NULL)
    {
        /* CQ14105 WG : Do not attempt to dehighlight an object that is already blurred */
        if (!FLAGSET(object->flags, AOFLAG_OBJECT_BLURRED))
        {
            object->flags |= AOFLAG_OBJECT_BLURRED;

            if (object->methods->Dehighlight != NULL)
            {
                (*(object->methods->Dehighlight))(object->widget);
            }
        }
    }
}

/*****************************************************************************
*
* Function Name : FocusActObj
* Description   : Called by JavaScript to set the focus for a particular
*                 active object
*
* Parameters    : widget - Widget associated with the active object
* Changes       : f_js_focus_actobj
* Returns       : OK if successful, ERROR otherwise
*
*****************************************************************************/
STATUS FocusActObj(void *widget)
{
    STATUS status = ERROR;
    ACTOBJ *object;

    if (widget != NULL)
    {
        object = GetActObj(widget);

        if (object != NULL)
        {
            /* Only attempt to focus this object if it is not disabled */
            if (FLAGSET(object->flags, AOFLAG_DISABLED) == FALSE)
            {
                /* CQ13123 WG : The file globals f_js_focus_actobj and f_js_blur_actobj are used
                   to influence the initial object highlight which is set once a page has been
                   rendered.  Therefore these should only be set if we are currently rendering a
                   page i.e. before the initial highlight is set. */
                if (IsRenderingPage())
                {
                    f_js_focus_actobj = object;

                    /* Reset the blurred active object if it matches this object */
                    if (f_js_focus_actobj == f_js_blur_actobj)
                    {
                        f_js_blur_actobj = NULL;
                    }
                }
                /* Update the cursor highlight if we are not in the middle of rendering a page */
                else
                {
                    /* CQ14574 WG : Do not set this object to be the active object if it
                       matches the current active object */
                    if (object != f_active_actobj)
                    {
                        SetActobj(widget);
                    }
                }

                status = OK;
            }
        }
    }
    return status;
}

/*****************************************************************************
*
* Function Name : BlurActObj
* Description   : Called by JavaScript to blur the focus for a particular
*                 active object
*
* Parameters    : widget - Widget associated with the active object
* Changes       : f_js_blur_actobj
* Returns       : OK if successful, ERROR otherwise
*
*****************************************************************************/
STATUS BlurActObj(void *widget)
{
    STATUS status = ERROR;
    ACTOBJ *object;

    if (widget != NULL)
    {
        object = GetActObj(widget);

        if (object != NULL)
        {
            /* CQ13123 WG : The file globals f_js_focus_actobj and f_js_blur_actobj are used
               to influence the initial object highlight which is set once a page has been
               rendered.  Therefore these should only be set if we are currently rendering a
               page i.e. before the initial highlight is set. */
            if (IsRenderingPage())
            {
                f_js_blur_actobj = object;

                /* Reset the focused active object if it matches this object */
                if (f_js_blur_actobj == f_js_focus_actobj)
                {
                    f_js_focus_actobj = NULL;
                }
            }
            /* Update the cursor highlight if we are not in the middle of rendering a page */
            else
            {
                ClearActobj(widget);
            }

            status = OK;
        }
    }
    return status;
}

/*****************************************************************************
*
* Function Name : GetActObj
* Description   : Gets the active object associated with a particular widget
*
* Parameters    : widget - Widget associated with the active object
* Changes       :
* Returns       :
*
*****************************************************************************/
static ACTOBJ *GetActObj(void *widget)
{
    ACTOBJ *object = f_first_actobj;

    if (widget != NULL)
    {
        while (object != NULL)
        {
            /* If the widgets match then we have our associated active object */
            if (object->widget == widget)
            {
                break;
            }
            object = object->next;
        }
    }
    return object;
}
