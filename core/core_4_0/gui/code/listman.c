/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Phase One API
*  Task/Module Name    :    GUI
*  File Name           :
*  Author              :    Peter Rogers
*  Originated          :
*
*  Description         :	This file supports the handing of lists within 
*                           the EPG. Two types of lists are supported. One 
*                           the the list scroll and the other has the 
*                           highlight scrolling.
*                      
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.14  $$Author:   kiteleys  $$Date:   Jul 28 2004 12:55:40  $
*
******************************************************************************/
#include "type.h" 
#include "apitype.h"
#include "apigui.h"
#include "apievent.h"

#include "guicfg.h"
#include "osdobj.h"
#include "guipool.h"
#include "gui.h"

#include "scrnman.h"

#include "hditype.h"
#include "hdiosd.h"

typedef struct
{
    const LIST_CONTROL *lc;
    USHORT current_object;      /* the group index of the currently highlighted object */
    USHORT first_object;        /* the group index of the top/left most object */
    USHORT last_object;         /* the group index of the bottom/right object */
    USHORT list_index;          /* the index in the virtual list represented by the highlighted item */
}LIST;

static STATUS SendListObjEvent(TAG obj, ULONG event, void *payload, BOOLEAN chain);
static STATUS LMMoveObjectRel(TAG obj, SHORT dx, SHORT dy, BOOLEAN copy_pixels);

static STATUS ListManagerStaticHighlight(TAG list_tag, ULONG event, void *payload, LIST *list);
static STATUS ListManagerStaticHighlightCirc(TAG list_tag, ULONG event, void *payload, LIST *list);
static STATUS ListManagerMovingHighlight(TAG list_tag, ULONG event, void *payload, LIST *list);
static STATUS ListManagerMovingHighlightCirc(TAG list_tag, ULONG event, void *payload, LIST *list);

#ifdef BUILD_REFRESH_LIST
static STATUS RefreshList(TAG list_tag);
static STATUS RefreshStaticHighlight(TAG list_tag, LIST *list);
static STATUS RefreshStaticHighlightCirc(TAG list_tag, LIST *list);
static STATUS RefreshMovingHighlight(TAG list_tag, LIST *list);
#endif

/***********************************************************************************************
 *
 * Function Name:   APICreateList
 * Description:     This function creates a list from the given list control structure and
 *                  returns a tag to the list. It first uses GetTagMemoryBlock() to allocate
 *                  a block of memory to store the list. Each object in the list control,
 *                  and any associated objects, are then tied to the list group. The list
 *                  length is retrieved from the application using the supplied ListLength
 *                  function. The indexes of the objects are then set by sending a SET_DATA
 *                  message, ensuring that the initial highlight object receives the index
 *                  specified by 'initial_index'. Any objects that come before the beginning
 *                  of the indexing (index would be smaller then 0) or that come after the
 *                  end (index would be greater than 'list_length') are set with NULL data.
 *
 * Parameters:
 *      lc          : The List Control structure
 *      list_tag    : TAG for the created list
 * Changes:
 *      list_tag
 * Returns:
 *      status      : ERROR, OK
 *
 **********************************************************************************************/

STATUS APICreateList(const LIST_CONTROL *lc, TAG *list_tag)
{
    USHORT o;
    OSDOBJLIST_EXT *ext;
    LIST *list;
    USHORT ll;  /* the list length */
    TAG *list_obj;
    LMPL_SET_DATA set_data;
    LMPL_GAIN_FOCUS gain_focus;
    USHORT li;
    TAG obj;

    if((*list_tag = GetTagMemoryBlock(osdobj_pool, sizeof(LIST),LIST_TAG)) == NULL)
    {
        return(ERROR);
    }
    if((list = LocateTagMemory(*list_tag, LIST_TAG)) == NULL)
    {
        return(ERROR);
    }

    /* tie all objects to the list group */
    for(o = 0; o < lc->group_size; o++)
    {
        if((ext = GetListExtension(lc->obj_group[o])) == NULL)
        {
            return(ERROR);
        }
        ext->list_control = *list_tag;
        obj = ext->associate;
        while(obj) /* walk down the linked list of associates */
        {
            if((ext = GetListExtension(obj)) == NULL)
            {
                return(ERROR);
            }
            ext->list_control = *list_tag;
            obj = ext->associate;
        }
    }

    /* send all objects init data messages */
    /* use initial highlight and initial_position */

    ll = (*(lc->ListLength))(*list_tag);
    set_data.init = TRUE;

    switch(lc->list_algorithm)
    {
#ifdef BUILD_STATIC_HL_LIST
        case LST_ALG_STATIC_HIGHLIGHT:
            if(lc->initial_index >= ll) return(ERROR);
            if(lc->initial_highlight >= lc->group_size) return(ERROR);
            list_obj = lc->obj_group;
            if(lc->initial_highlight > lc->initial_index)
            {
                /* set blank objects */
                for(o = 0; o < (lc->initial_highlight-lc->initial_index); o++)
                {
                    set_data.list_index = SET_DATA_NULL;  /* empty object */
                    SendListObjEvent(*list_obj, LMMSG_SET_DATA, &set_data, TRUE);
                    list_obj++;
                }
                li = 0;
            }
            else
            {
                li = lc->initial_index - lc->initial_highlight;
                o = 0;
            }

            while((o < lc->group_size) && (li < ll))
            {
                    set_data.list_index = li;
                    SendListObjEvent(*list_obj, LMMSG_SET_DATA, &set_data, TRUE);
                    list_obj++;
                    o++;
                    li++;
            } /* can end because filled-in all objects or run out of list data */

            while(o < lc->group_size) /* complete any remnaining objects with NULL data */
            {
                    set_data.list_index = SET_DATA_NULL;  /* empty object */
                    SendListObjEvent(*list_obj, LMMSG_SET_DATA, &set_data, TRUE);
                    list_obj++;
                    o++;
            }
            list->list_index = lc->initial_index;
            break;

        case LST_ALG_STATIC_HIGHLIGHT_CIRC:
            if(lc->initial_index >= ll) return(ERROR);
            if(lc->initial_highlight >= lc->group_size) return(ERROR);
            if(ll < lc->group_size) return(ERROR);  /* can't have a circular list that doesn't wrap around */
            list_obj = lc->obj_group;
            if(lc->initial_highlight > lc->initial_index)
            {
                /* set wrapped objects */
                li = ll - (lc->initial_highlight - lc->initial_index);
                for(o = 0; o < (lc->initial_highlight - lc->initial_index); o++)
                {
                    set_data.list_index = li++;
                    SendListObjEvent(*list_obj, LMMSG_SET_DATA, &set_data, TRUE);
                    list_obj++;
                }
                li = 0;
            }
            else
            {
                li = lc->initial_index - lc->initial_highlight;
                o = 0;
            }

            while(o < lc->group_size)
            {
                    set_data.list_index = li;
                    SendListObjEvent(*list_obj, LMMSG_SET_DATA, &set_data, TRUE);
                    list_obj++;
                    o++;
                    li = (li +1 )% ll; /* if wrapped around then restart at first object */
            }
            list->list_index = lc->initial_index;
            break;
#endif /* static highlight */

#ifdef BUILD_MOVING_HL_LIST
        case LST_ALG_MOVING_EDGE_FIRST:
        case LST_ALG_MOVING_FROM_MIDDLE:
        case LST_ALG_MOVING_HIGHLIGHT_CIRC:
            if(lc->initial_index >= ll)
            {
                list->list_index = ll;
            }
            else
            {
                list->list_index = lc->initial_index;
            }

			/* Calculate the first item on the page. As we are breaking the list into pages its */
			/* quite easy.                                                                      */
			li = (lc->initial_index / lc->group_size) * lc->group_size;

            for(o = 0; (o < lc->group_size) && (li < ll); o++)
            {
                    set_data.list_index = li;
                    SendListObjEvent(lc->obj_group[o], LMMSG_SET_DATA, &set_data, TRUE);
                    li++;
            }
            for( ; o < lc->group_size; o++) /* complete any remnaining objects with NULL data */
            {
                    set_data.list_index = SET_DATA_NULL;  /* empty object */
                    SendListObjEvent(lc->obj_group[o], LMMSG_SET_DATA, &set_data, TRUE);
            }
            break;
#endif
    }
    list->lc = lc;
    list->first_object = 0;
    list->last_object  = lc->group_size-1;
    list->current_object = lc->initial_highlight;

    gain_focus.ok_draw_obj = FALSE; /* Do not draw object but set highlight parameters on current object */
    SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &gain_focus, TRUE);

    return(OK);
}

/***********************************************************************************************
 *
 * Function Name:   ListManHandleEvent
 * Description:     Handles list events from the application. After verifying the validity
 *                  of the list, the event is offered to the current object. If the object
 *                  does not handle the event then it is passed on the the relevant function
 *                  depending on the algorithm that the list is using.
 *
 * Parameters:
 *      list_tag    : TAG to list
 *      event       : Event to be handled
 *      payload     : payload data for event
 *
 * Changes:
 * Returns:
 *      status      : ERROR, OK
 *
 **********************************************************************************************/

STATUS APIListManHandleEvent(TAG list_tag, ULONG event, void *payload)
{
    LIST *list;
    STATUS status;

    if((list = LocateTagMemory(list_tag, LIST_TAG)) == NULL)
    {
        return(ERROR);
    }

    /* offer event to current object */
    status = SendListObjEvent(list->lc->obj_group[list->current_object], event, payload, FALSE);
    /* only chain along associates until a result is achieved */
    if(status != LM_NOT_HANDLED)
    {
        return(status);
    }

    switch(list->lc->list_algorithm)
    {
        case LST_ALG_STATIC_HIGHLIGHT:
            status = ListManagerStaticHighlight(list_tag, event, payload, list);
            break;

        case LST_ALG_STATIC_HIGHLIGHT_CIRC:
            status = ListManagerStaticHighlightCirc(list_tag, event, payload, list);
            break;

        case LST_ALG_MOVING_EDGE_FIRST:
        case LST_ALG_MOVING_FROM_MIDDLE:
            status = ListManagerMovingHighlight(list_tag, event, payload, list);
			break;

        case LST_ALG_MOVING_HIGHLIGHT_CIRC:
            status = ListManagerMovingHighlightCirc(list_tag, event, payload, list);
            break;
    }
    return(status);
}
/***********************************************************************************************
 *
 * Function Name:   ListManagerStaticHighlight
 * Description:     Handles  'Next Item' and 'Previous Item' events for Static Highlight
 *                  Lists , either horizontal or vertical.
 *                  Next Item
 *                  If current focus is not already at the end of the list then each object
 *                  on the screen (except the first one) is moved up/left one spacing. If
 *                  the object being moved currently has focus then a LOSE_FOCUS message is
 *                  sent to it. If the object is the one gaining focus then a GAIN_FOCUS
 *                  message is sent. Once the objects have been moved their list indexes
 *                  are updated to their new positions.
 *                  Previous Item
 *                  This works in the same way as for next item except the objects are moved
 *                  down or right.
 * Parameters:
 *      list_tag        : TAG to list
 *      event           : Event to be handled
 *      payload         : payload data for event
 *      list            : The List
 * Changes:
 *      list
 * Returns:
 *      status          : ERROR, OK
 *
 **********************************************************************************************/

static STATUS ListManagerStaticHighlight(TAG list_tag, ULONG event, void *payload, LIST *list)
{
#ifndef BUILD_STATIC_HL_LIST
    return(ERROR);
#else
    STATUS status = OK;
    USHORT o;
    LMPL_SET_DATA set_data;
    USHORT ll;
    USHORT new_current_obj;
    SHORT dx, dy;
    LMPL_LOSE_FOCUS draw_lose_focus; /* Payload to tell callback function to lose focus and draw object */
    LMPL_LOSE_FOCUS lose_focus;      /* Tell callback function to lose focus but do not draw object */
    LMPL_GAIN_FOCUS draw_gain_focus; /* Tell callback function to gain focus and draw object */
    LMPL_GAIN_FOCUS gain_focus;      /* Tell callback function to gain focus but do not draw obj */

    draw_lose_focus.ok_draw_obj = TRUE; /* Set up payload variables used to control drawing objects */
    lose_focus.ok_draw_obj = FALSE;
    draw_gain_focus.ok_draw_obj = TRUE;
    gain_focus.ok_draw_obj = FALSE;

    ll = (*(list->lc->ListLength))(list_tag);

    set_data.init = FALSE;

    switch(event)
    {
        case EV_LM_NEXT_ITEM:
            /* can only move if not at end of list and list is not empty */
            if((list->list_index == ll-1) || (ll == 0))
            {
                status = ERROR;
                break;
            }
            if(list->current_object != list->lc->group_size-1)
            {
                new_current_obj = list->current_object + 1;
            }
            else
            {
                new_current_obj = 0;
            }
            if(list->lc->h_v)
            {
                dx = -((SHORT)list->lc->spacing);
                dy = 0;
            }
            else
            {
                dx = 0;
                dy = -((SHORT)list->lc->spacing);
            }

            /* move 2nd object upwards up one spacing */
            if(list->first_object != list->lc->group_size-1)
            {
                for(o = list->first_object+1; o < list->lc->group_size; o++)
                {
                    if(o == list->current_object)
                    {
                        LMMoveObjectRel(list->lc->obj_group[o], dx, dy, FALSE);
                        SendListObjEvent(list->lc->obj_group[o], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
                    }
                    else if(o == new_current_obj)
                    {
                        LMMoveObjectRel(list->lc->obj_group[o], dx, dy, FALSE);
                        SendListObjEvent(list->lc->obj_group[o], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
                    }
                    else
                    {
                        LMMoveObjectRel(list->lc->obj_group[o], dx, dy, TRUE);
                    }
                }
            }
            if(list->last_object != list->lc->group_size-1)
            {
                for(o = 0; o <= list->last_object; o++)
                {
                    if(o == list->current_object)
                    {
                        LMMoveObjectRel(list->lc->obj_group[o], dx, dy, FALSE);
                        SendListObjEvent(list->lc->obj_group[o], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
                    }
                    else if(o == new_current_obj)
                    {
                        LMMoveObjectRel(list->lc->obj_group[o], dx, dy, FALSE);
                        SendListObjEvent(list->lc->obj_group[o], LMMSG_GAIN_FOCUS, &draw_lose_focus, TRUE);
                    }
                    else
                    {
                        LMMoveObjectRel(list->lc->obj_group[o], dx, dy, TRUE);
                    }
                }
            }
            /* calculate new list index for bootom object to assume */
            if(list->last_object >= list->current_object)
            {
                set_data.list_index = list->list_index + (list->last_object - list->current_object) + 1;
            }
            else
            {
                set_data.list_index = list->list_index + ((list->last_object+list->lc->group_size)- list->current_object) + 1;
            }
            /* if off the end of the list */
            if(set_data.list_index >= ll)
            {
                set_data.list_index = SET_DATA_NULL;
            }
            /* move top object to bottom and all associates */
            if(list->lc->h_v)
            {
                dx = (list->lc->group_size-1) * list->lc->spacing;
                dy = 0;
            }
            else
            {
                dx = 0;
                dy = (list->lc->group_size-1) * list->lc->spacing;
            }

            LMMoveObjectRel(list->lc->obj_group[list->first_object], dx, dy, FALSE);


            /* If the first obj == current then first obj is highlighted. As this has just been moved
                   to the bottom it needs dehighlighting
             */
            if (list->first_object == list->current_object)
            {
              SendListObjEvent(list->lc->obj_group[list->first_object], LMMSG_LOSE_FOCUS, &lose_focus, TRUE);
            }
            /* if the last item is the highlight then this will need to gain focus
             */
            else if (list->last_object == list->current_object)
            {
              SendListObjEvent(list->lc->obj_group[list->first_object], LMMSG_GAIN_FOCUS, &lose_focus, TRUE);
            }


            /* tell bottom object new index */
            if(list->last_object == list->lc->group_size-1)  /* set data on new object at bottom of list */
            {
                SendListObjEvent(list->lc->obj_group[0], LMMSG_SET_DATA, &set_data, TRUE);
            }
            else
            {
                SendListObjEvent(list->lc->obj_group[list->last_object+1], LMMSG_SET_DATA, &set_data, TRUE);
            }


            /* update list fields */
            list->list_index++;
            if(list->current_object != list->lc->group_size-1)
            {
                list->current_object++;
            }
            else
            {
                list->current_object = 0;
            }
            if(list->last_object != list->lc->group_size-1)
            {
                list->last_object++;
            }
            else
            {
                list->last_object = 0;
            }
            if(list->first_object != list->lc->group_size-1)
            {
                list->first_object++;
            }
            else
            {
                list->first_object = 0;
            }
            break;

        case EV_LM_PREV_ITEM:
            /* can only move if not at end of list and list is not empty */
            if((list->list_index == 0) || (ll == 0))
            {
                status = ERROR;
                break;
            }
            if(list->current_object != 0)
            {
                new_current_obj = list->current_object - 1;
            }
            else
            {
                new_current_obj = list->lc->group_size-1;
            }

            /* move all but last object downwards up one spacing starting at bottom */
            if(list->lc->h_v)
            {
                dx = (SHORT)list->lc->spacing;
                dy = 0;
            }
            else
            {
                dx = 0;
                dy = (SHORT)list->lc->spacing;
            }
            if(list->last_object != 0)
            {
                o = list->last_object;
                do
                {
                    o--;
                    if(o == list->current_object)
                    {
                        LMMoveObjectRel(list->lc->obj_group[o], dx, dy, FALSE);
                        SendListObjEvent(list->lc->obj_group[o], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
                    }
                    else if(o == new_current_obj)
                    {
                        LMMoveObjectRel(list->lc->obj_group[o], dx, dy, FALSE);
                        SendListObjEvent(list->lc->obj_group[o], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
                    }
                    else
                    {
                        LMMoveObjectRel(list->lc->obj_group[o], dx, dy, TRUE);
                    }

                } while(o);
            }
            if(list->first_object != 0)
            {
                o = list->lc->group_size;
                do
                {
                    o--;
                    if(o == list->current_object)
                    {
                        LMMoveObjectRel(list->lc->obj_group[o], dx, dy, FALSE);
                        SendListObjEvent(list->lc->obj_group[o], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
                    }
                    else if(o == new_current_obj)
                    {
                        LMMoveObjectRel(list->lc->obj_group[o], dx, dy, FALSE);
                        SendListObjEvent(list->lc->obj_group[o], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
                    }
                    else
                    {
                        LMMoveObjectRel(list->lc->obj_group[o], dx, dy, TRUE);
                    }
                }while(o != list->first_object);
            }

            /* calculate new list index for top object to assume */

            if(list->first_object > list->current_object)
            {
                /* Determine if the top object is to be calculated or if a blank line can be placed there */
                /* (group size - first obj)+ curr = number of menu items above highlight */

                if(list->list_index > ((list->lc->group_size - list->first_object)+list->current_object))
                { /* simple subtraction */
                    set_data.list_index = list->list_index - ((list->lc->group_size - list->first_object)+
                                          list->current_object) -1;
                }
                else
                {
                    set_data.list_index = SET_DATA_NULL;
                }

            }
            else
            {
                /* Determine if the top object is to be calculated or if a blank line can be placed there */
                if( list->list_index  >= ((list->current_object - list->first_object)+1))
                /* (index) = number of objects left above the highlighted one in the virtual list
                   (current_obj - first_obj) = number of object spaces available in the visible menu above highlight
                 */
                {
                    set_data.list_index = list->list_index - (list->current_object - list->first_object) -1;
                   /* from earlier if() we know that first_obj > 0 since  curr_obj > first_obj */
                }
                else
                {
                    set_data.list_index = SET_DATA_NULL;
                }
            }
            /* move bottom object to top */
            if(list->lc->h_v)
            {
                dx = (SHORT) ((-1) * (list->lc->group_size-1) * list->lc->spacing);
                dy = 0;
            }
            else
            {
                dx = 0;
                dy = (SHORT) ((-1) * (list->lc->group_size-1) * list->lc->spacing);
            }
            LMMoveObjectRel(list->lc->obj_group[list->last_object], dx, dy, FALSE);



            /* If the top object is the highlight then make it gain focus  */
            if (list->current_object == list->first_object)
            {
              SendListObjEvent(list->lc->obj_group[list->last_object], LMMSG_GAIN_FOCUS, &gain_focus, TRUE);
            }

            /* If the bottom object is the highlight then lose focus since it has just moved to the top. */
            else if (list->current_object == list->last_object)
            {
              SendListObjEvent(list->lc->obj_group[list->last_object], LMMSG_LOSE_FOCUS, &lose_focus, TRUE);
            }


            /* tell top object new index */
            if(list->first_object == 0)
            {
                SendListObjEvent(list->lc->obj_group[list->lc->group_size-1], LMMSG_SET_DATA, &set_data, TRUE);
            }
            else
            {
                SendListObjEvent(list->lc->obj_group[list->first_object-1], LMMSG_SET_DATA, &set_data, TRUE);
            }

            /* update list fields */
            list->list_index--;
            if(list->current_object != 0)
            {
                list->current_object--;
            }
            else
            {
                list->current_object = list->lc->group_size-1;
            }
            if(list->last_object != 0)
            {
                list->last_object--;
            }
            else
            {
                list->last_object = list->lc->group_size-1;
            }
            if(list->first_object != 0)
            {
                list->first_object--;
            }
            else
            {
                list->first_object = list->lc->group_size-1;
            }
            break;

        case EV_LM_NEXT_PAGE:
            
#ifdef BUILD_REFRESH_LIST
            /* can only move to next page if number of list items is
             * greater than the size of the window.
             */
            if (ll > list->lc->group_size)
            {
                /* update list index by size of window into list */
                list->list_index += list->lc->group_size;

                /* check that we don't pass the end of the list */
                if (list->list_index > (ll -1))
                {
                    list->list_index = ll - 1;
                }
                
                /* inform highlighted object that it has lost focus */
                SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
#ifdef BUILD_REFRESH_LIST
                /* now redraw list - also current_object will point to new highlighted item */
                RefreshList(list_tag);
#endif
                
                /* inform new highlighted object that it has gained focus */
                SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
            }
            else
#endif                
            {
                status = ERROR;
            }
            break;
                
        case EV_LM_PREV_PAGE:

#ifdef BUILD_REFRESH_LIST            
            /* can only move to previous page if number of list items is
             * greater than the size of the window.
             */
            if (ll > list->lc->group_size)
            {
                /* update list index by size of window into list */
                if (list->lc->group_size < list->list_index)
                {
                    list->list_index -= list->lc->group_size;
                }
                else
                {
                    list->list_index = 0;
                }

                /* inform highlighted object that it has lost focus */
                SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
#ifdef BUILD_REFRESH_LIST
                /* now redraw list - also current_object will point to new highlighted item */
                RefreshList(list_tag);
#endif
                
                /* inform new highlighted object that it has gained focus */
                SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
            }
            else
#endif                
            {
                status = ERROR;
            }
            break;
            
        default:
            status = LM_NOT_HANDLED;
            break;
    }
    return(status);
#endif    
}

/***********************************************************************************************
 *
 * Function Name:   ListManagerStaticHighlightCirc
 * Description:     Handles 'Next Item' and 'Previous Item' events for Circular Static
 *                  Highlight Lists. The process is the same as for standard Static
 *                  Highlight lists except that if the end of the list is reached then the
 *                  list is wrapped back around to the first item.
 *
 * Parameters:
 *      list_tag        : TAG to list
 *      event           : Event to be handled
 *      payload         : payload data for event
 *      list            : The List
 * Changes:
 *      list
 * Returns:
 *      status          : ERROR, OK
 *
 **********************************************************************************************/

static STATUS ListManagerStaticHighlightCirc(TAG list_tag, ULONG event, void *payload, LIST *list)
{
#ifndef BUILD_STATIC_HL_LIST
    return(ERROR);
#else
    STATUS status = OK;
    USHORT o;
    LMPL_SET_DATA set_data;
    USHORT ll;
    USHORT new_current_obj;
    SHORT dx, dy;
    LMPL_LOSE_FOCUS draw_lose_focus; /* Payload to tell callback function to lose focus and draw object */
    LMPL_LOSE_FOCUS lose_focus;      /* Tell callback function to lose focus but do not draw object */
    LMPL_GAIN_FOCUS draw_gain_focus; /* Tell callback function to gain focus and draw object */
    LMPL_GAIN_FOCUS gain_focus;      /* Tell callback function to gain focus but do not draw obj */

    draw_lose_focus.ok_draw_obj = TRUE; /* Set up payload variables used to control drawing objects */
    lose_focus.ok_draw_obj = FALSE;
    draw_gain_focus.ok_draw_obj = TRUE;
    gain_focus.ok_draw_obj = FALSE;

    ll = (*(list->lc->ListLength))(list_tag);

    set_data.init = FALSE;
    switch(event)
    {
        case EV_LM_NEXT_ITEM:
            /* can only move if not at end of list and list is not empty */
            if(list->current_object != list->lc->group_size-1)
            {
                new_current_obj = list->current_object + 1;
            }
            else
            {
                new_current_obj = 0;
            }
            if(list->lc->h_v)
            {
                dx = -((SHORT)list->lc->spacing);
                dy = 0;
            }
            else
            {
                dx = 0;
                dy = -((SHORT)list->lc->spacing);
            }

            /* move 2nd object upwards up one spacing */
            if(list->first_object != list->lc->group_size-1)
            {
                for(o = list->first_object+1; o < list->lc->group_size; o++)
                {
                    if(o == list->current_object)
                    {
                        LMMoveObjectRel(list->lc->obj_group[o], dx, dy, FALSE);
                        SendListObjEvent(list->lc->obj_group[o], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
                    }
                    else if(o == new_current_obj)
                    {
                        LMMoveObjectRel(list->lc->obj_group[o], dx, dy, FALSE);
                        SendListObjEvent(list->lc->obj_group[o], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
                    }
                    else
                    {
                        LMMoveObjectRel(list->lc->obj_group[o], dx, dy, TRUE);
                    }
                }
            }
            if(list->last_object != list->lc->group_size-1)
            {
                for(o = 0; o <= list->last_object; o++)
                {
                    if(o == list->current_object)
                    {
                        LMMoveObjectRel(list->lc->obj_group[o], dx, dy, FALSE);
                        SendListObjEvent(list->lc->obj_group[o], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
                    }
                    else if(o == new_current_obj)
                    {
                        LMMoveObjectRel(list->lc->obj_group[o], dx, dy, FALSE);
                        SendListObjEvent(list->lc->obj_group[o], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
                    }
                    else
                    {
                        LMMoveObjectRel(list->lc->obj_group[o], dx, dy, TRUE);
                    }
                }
            }
            /* calculate new list index for bottom object to assume */
            if(list->last_object >= list->current_object)
            {
                set_data.list_index = list->list_index + (list->last_object - list->current_object) + 1;
            }
            else
            {
                set_data.list_index = list->list_index + ((list->last_object+list->lc->group_size)- list->current_object) + 1;
            }
            /* if off the end of the list wrap around */
            if(set_data.list_index >= ll)
            {
                set_data.list_index -= ll;
            }
            /* move top object to bottom and all associates */
            if(list->lc->h_v)
            {
                dx = (list->lc->group_size-1) * list->lc->spacing;
                dy = 0;
            }
            else
            {
                dx = 0;
                dy = (list->lc->group_size-1) * list->lc->spacing;
            }

            LMMoveObjectRel(list->lc->obj_group[list->first_object], dx, dy, FALSE);

            /* If the first object (just moved) used to be a highlight then turn it off */

            if (list->first_object == list->current_object)
            {
              SendListObjEvent(list->lc->obj_group[list->first_object], LMMSG_LOSE_FOCUS, &lose_focus, TRUE);
            }
            /* If the last obj == current then this needs highlighting.*/
            else if (list->last_object == list->current_object)
            {
              SendListObjEvent(list->lc->obj_group[list->first_object], LMMSG_GAIN_FOCUS, &gain_focus, TRUE);
            }

            /* tell bottom object new index */
            if(list->last_object == list->lc->group_size-1)  /* set data on new object at bottom of list */
            {
                SendListObjEvent(list->lc->obj_group[0], LMMSG_SET_DATA, &set_data, TRUE);
            }
            else
            {
                SendListObjEvent(list->lc->obj_group[list->last_object+1], LMMSG_SET_DATA, &set_data, TRUE);
            }

            /* update list fields */
            if(list->list_index != ll-1)
            {
                list->list_index++;
            }
            else
            {
                list->list_index = 0;
            }
            if(list->current_object != list->lc->group_size-1)
            {
                list->current_object++;
            }
            else
            {
                list->current_object = 0;
            }
            if(list->last_object != list->lc->group_size-1)
            {
                list->last_object++;
            }
            else
            {
                list->last_object = 0;
            }
            if(list->first_object != list->lc->group_size-1)
            {
                list->first_object++;
            }
            else
            {
                list->first_object = 0;
            }
            break;

        case EV_LM_PREV_ITEM:
            if(list->current_object != 0)
            {
                new_current_obj = list->current_object - 1;
            }
            else
            {
                new_current_obj = list->lc->group_size-1;
            }

            /* move all but last object downwards up one spacing starting at bottom */
            if(list->lc->h_v)
            {
                dx = (SHORT)list->lc->spacing;
                dy = 0;
            }
            else
            {
                dx = 0;
                dy = (SHORT)list->lc->spacing;
            }
            if(list->last_object != 0)
            {
                o = list->last_object;
                do
                {
                    o--;
                    if(o == list->current_object)
                    {
                        LMMoveObjectRel(list->lc->obj_group[o], dx, dy, FALSE);
                        SendListObjEvent(list->lc->obj_group[o], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
                    }
                    else if(o == new_current_obj)
                    {
                        LMMoveObjectRel(list->lc->obj_group[o], dx, dy, FALSE);
                        SendListObjEvent(list->lc->obj_group[o], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
                    }
                    else
                    {
                        LMMoveObjectRel(list->lc->obj_group[o], dx, dy, TRUE);
                    }

                } while(o);
            }
            if(list->first_object != 0)
            {
                o = list->lc->group_size;
                do
                {
                    o--;
                    if(o == list->current_object)
                    {
                        LMMoveObjectRel(list->lc->obj_group[o], dx, dy, FALSE);
                        SendListObjEvent(list->lc->obj_group[o], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
                    }
                    else if(o == new_current_obj)
                    {
                        LMMoveObjectRel(list->lc->obj_group[o], dx, dy, FALSE);
                        SendListObjEvent(list->lc->obj_group[o], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
                    }
                    else
                    {
                        LMMoveObjectRel(list->lc->obj_group[o], dx, dy, TRUE);
                    }
                }while(o != list->first_object);
            }

            /* calculate new list index for top object to assume */


            if(list->first_object > list->current_object)
            {
                /*Can top obj be calulated by simple subtraction or is wrap around involved? */
                /* (group size - first obj)+ curr = number of menu items above highlight
                 */
                if(list->list_index > ((list->lc->group_size - list->first_object)+list->current_object))
                { /* simple subtraction */
                    set_data.list_index = list->list_index - ((list->lc->group_size - list->first_object)+
                                          list->current_object) -1;
                }
                else
                {   /* involve wrapround in calculation ...
                      No. menu items from top to to zero'th object = (group_size - first_obj)
                      No. menu items from zero'th to hilight = current_obj
                      Total No. menu items above hilight = (group_size - first_obj) + current_obj
                      This total must be subtracted from list index using modular (list length)
                      arithmetic to get the index of the top menu item. A further value of one must
                      be subtracted to get the new index of the top menu item.
                     */
                    set_data.list_index = (list->list_index + (ll-1)) -
                                           ((list->lc->group_size - list->first_object)
                                            + list->current_object);
                }

            }
            else
            {
                /* Determine if top object can be found from subtraction or needs to wrap round */
                /* (index) = number of objects left above the highlighted one in the virtual list
                   (current_obj - first_obj) = number of object spaces available in the visible menu above highlight
                 */
                if( list->list_index  > (list->current_object - list->first_object))
                {  /* As no wrap around is needed, top obj = first object -1 */
                   /* from earlier if() we know that first_obj > 0 since  curr_obj > first_obj */
                    set_data.list_index = list->list_index - (list->current_object - list->first_object)- 1;
                }
                else
                {   /* wrap-round has happened,  top obj =
                       ll-1 (= last menu item) subtract
                       (curr - first) (= number menu items above highlight) plus
                       index (= how many menu items of the above are over the wrap round)
                     */
                    set_data.list_index = (ll-1) - (list->current_object - list->first_object) + list->list_index;
                }
            }
            /* move bottom object to top */
            if(list->lc->h_v)
            {
                dx =(SHORT) ( (-1) * (list->lc->group_size-1) * list->lc->spacing);
                dy = 0;
            }
            else
            {
                dx = 0;
                dy = (SHORT) ((-1) * (list->lc->group_size-1) * list->lc->spacing);
            }
            LMMoveObjectRel(list->lc->obj_group[list->last_object], dx, dy, FALSE);

            /* If the top object is the highlight then make it gain focus.*/
            if (list->current_object == list->first_object)
            {
              SendListObjEvent(list->lc->obj_group[list->last_object], LMMSG_GAIN_FOCUS, &gain_focus, TRUE);
            }
            /* If the last obj == current then last obj is highlighted. As this has just been moved
                   to the top it needs dehighlighting
             */
            else if (list->last_object == list->current_object)
            {
              SendListObjEvent(list->lc->obj_group[list->last_object], LMMSG_LOSE_FOCUS, &lose_focus, TRUE);
            }

            /* tell top object new index */
            if(list->first_object == 0)
            {
                SendListObjEvent(list->lc->obj_group[list->lc->group_size-1], LMMSG_SET_DATA, &set_data, TRUE);
            }
            else
            {
                SendListObjEvent(list->lc->obj_group[list->first_object-1], LMMSG_SET_DATA, &set_data, TRUE);
            }


            /* update list fields */
            if(list->list_index)
            {
                list->list_index--;
            }
            else
            {
                list->list_index = ll-1;
            }
            if(list->current_object != 0)
            {
                list->current_object--;
            }
            else
            {
                list->current_object = list->lc->group_size-1;
            }
            if(list->last_object != 0)
            {
                list->last_object--;
            }
            else
            {
                list->last_object = list->lc->group_size-1;
            }
            if(list->first_object != 0)
            {
                list->first_object--;
            }
            else
            {
                list->first_object = list->lc->group_size-1;
            }
            break;

        case EV_LM_NEXT_PAGE:

#ifdef BUILD_REFRESH_LIST            
            /* can only move to next page if number of list items is
             * greater than the size of the window.
             */
            if (ll > list->lc->group_size)
            {
                /* update list index by size of window into list */
                list->list_index += list->lc->group_size;

                /* check for wraparound */
                if (list->list_index > (ll - 1))
                {
                    list->list_index -= ll;
                }

                /* inform highlighted object that it has lost focus */
                SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
#ifdef BUILD_REFRESH_LIST
                /* now redraw list - also current_object will point to new highlighted item */
                RefreshList(list_tag);
#endif
                
                /* inform new highlighted object that it has gained focus */
                SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
                
            }
            else
#endif                
            {
                status = ERROR;
            }
            break;
                
        case EV_LM_PREV_PAGE:

#ifdef BUILD_REFRESH_LIST
            /* can only move to previous page if number of list items is
             * greater than the size of the window.
             */
            if (ll > list->lc->group_size)
            {
                /* check for wraparound */
                if (list->list_index < list->lc->group_size)
                {
                    list->list_index += ll;
                }

                /* update list index by size of window into list */
                list->list_index -= list->lc->group_size;

                /* inform highlighted object that it has lost focus */
                SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
#ifdef BUILD_REFRESH_LIST
                /* now redraw list - also current_object will point to new highlighted item */
                RefreshList(list_tag);
#endif
                
                /* inform new highlighted object that it has gained focus */
                SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
            }
            else
#endif                
            {
                status = ERROR;
            }
            break;
            
        default:
            status = LM_NOT_HANDLED;
            break;
    }
    return(status);
#endif
}


/***********************************************************************************************
 *
 * Function Name:   ListManagerMovingHighlight
 * Description:     Handles 'Next Item' and 'Previous Item' events for Moving Highlight lists.
 *                  If the highlight is not already at the end of the onscreen part of the
 *                  list then the focus is simply moved to the next item - a LOSE_FOCUS and
 *                  GAIN_FOCUS message being sent to the relevant objects. if the highlight
 *                  is already at the edge of the screen then the list is scrolled, this is
 *                  done in the same way as for the static highlight lists.
 *     
 *                  IMPORTANT: The version of the routine which is included when
 *                             SPACE_TV_FEATURES is not included contains a number of faults 
 *                             but needs to be kept as some EPGs account for these fault and
 *                             'adjust' the results to get around them. With correct list code
 *                             the EPG 'adjustments' cause the EPG to misbehave.
 * 
 *                             The alternate routine is required for working MOVING HL. This
 *                             code correctly implements the paging and wrapping between pages.
 *
 * Parameters:
 *      list_tag        : TAG to list
 *      event           : Event to be handled
 *      payload         : payload data for event
 *      list            : The List
 * Changes:
 *      list
 * Returns:
 *      status          : ERROR, OK
 *
 **********************************************************************************************/

#ifndef SPACE_TV_FEATURES

static STATUS ListManagerMovingHighlight(TAG list_tag, ULONG event, void *payload, LIST *list)
{
#ifndef BUILD_MOVING_HL_LIST
    return(ERROR);
#else
    STATUS status = OK;
    USHORT o;
    LMPL_SET_DATA set_data;
    USHORT ll;
    /*USHORT new_current_obj;*/
    SHORT dx, dy;
    LMPL_LOSE_FOCUS draw_lose_focus; /* Payload to tell callback function to lose focus and draw object */
    LMPL_LOSE_FOCUS lose_focus;      /* Tell callback function to lose focus but do not draw object */
    LMPL_GAIN_FOCUS draw_gain_focus; /* Tell callback function to gain focus and draw object */
    LMPL_GAIN_FOCUS gain_focus;      /* Tell callback function to gain focus but do not draw obj */

    draw_lose_focus.ok_draw_obj = TRUE; /* Set up payload variables used to control drawing objects */
    lose_focus.ok_draw_obj = FALSE;
    draw_gain_focus.ok_draw_obj = TRUE;
    gain_focus.ok_draw_obj = FALSE;

    ll = (*(list->lc->ListLength))(list_tag);

    set_data.init = FALSE;
    switch(event)
    {
        case EV_LM_NEXT_ITEM:
            /* can only move if not at end of list and list is not empty */
            if((list->list_index == ll-1) || (ll == 0))
            {
                status = ERROR;
                break;
            }
            if(list->current_object != list->last_object) /* just move focus down */
            {
                SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);

                if(list->current_object != list->lc->group_size-1)
                {
                    list->current_object += 1;
                }
                else
                {
                    list->current_object = 0;
                }
                SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
                list->list_index++;
            }
            else  /* need to scroll whole list */
            {
                if(list->lc->h_v)
                {
                    dx = -((SHORT)list->lc->spacing);
                    dy = 0;
                }
                else
                {
                    dx = 0;
                    dy = -((SHORT)list->lc->spacing);
                }
                /* move 2nd object upwards up one spacing */
                if(list->first_object != list->lc->group_size-1)
                {
                    for(o = list->first_object+1; o < list->lc->group_size; o++)
                    {
                        if(o == list->current_object)
                        {
                            LMMoveObjectRel(list->lc->obj_group[o], dx, dy, FALSE);
                            SendListObjEvent(list->lc->obj_group[o], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
                        }
                        else
                        {
                            LMMoveObjectRel(list->lc->obj_group[o], dx, dy, TRUE);
                        }
                    }
                }
                if(list->last_object != list->lc->group_size-1)
                {
                    for(o = 0; o <= list->last_object; o++)
                    {
                        if(o == list->current_object)
                        {
                            LMMoveObjectRel(list->lc->obj_group[o], dx, dy, FALSE);
                            SendListObjEvent(list->lc->obj_group[o], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
                        }
                        else
                        {
                            LMMoveObjectRel(list->lc->obj_group[o], dx, dy, TRUE);
                        }
                    }
                }
                /* calculate new list index for bottom object to assume */
                set_data.list_index = list->list_index + 1;
                /* move top object to bottom and all associates */
                if(list->lc->h_v)
                {
                    dx = (list->lc->group_size-1) * list->lc->spacing;
                    dy = 0;
                }
                else
                {
                    dx = 0;
                    dy = (list->lc->group_size-1) * list->lc->spacing;
                }

                LMMoveObjectRel(list->lc->obj_group[list->first_object], dx, dy, FALSE);

                /* tell bottom object new index and set focus */
                if(list->last_object == list->lc->group_size-1)  /* set data on new object at bottom of list */
                {
                    list->last_object = 0;
                }
                else
                {
                    list->last_object++;
                }
                SendListObjEvent(list->lc->obj_group[list->last_object], LMMSG_GAIN_FOCUS, &gain_focus, TRUE);
                SendListObjEvent(list->lc->obj_group[list->last_object], LMMSG_SET_DATA, &set_data, TRUE);

                /* update list fields */
                list->list_index++;
                if(list->current_object != list->lc->group_size-1)
                {
                    list->current_object++;
                }
                else
                {
                    list->current_object = 0;
                }
                if(list->first_object != list->lc->group_size-1)
                {
                    list->first_object++;
                }
                else
                {
                    list->first_object = 0;
                }
            }
            break;

        case EV_LM_PREV_ITEM:
            /* can only move if not at end of list and list is not empty */
            if((list->list_index == 0) || (ll == 0))
            {
                status = ERROR;
                break;
            }
            if(list->current_object != list->first_object)
            {
                SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);

                if(list->current_object != 0)
                {
                    list->current_object -= 1;
                }
                else
                {
                    list->current_object = list->lc->group_size-1;
                }
                SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
                list->list_index--;
            }
            else  /* need to scroll whole list */
            {
                /* move all but last object downwards up one spacing starting at bottom */
                if(list->lc->h_v)
                {
                    dx = (SHORT)list->lc->spacing;
                    dy = 0;
                }
                else
                {
                    dx = 0;
                    dy = (SHORT)list->lc->spacing;
                }
                if(list->last_object != 0)
                {
                    o = list->last_object;
                    do
                    {
                        o--;
                        if(o == list->current_object)
                        {
                            LMMoveObjectRel(list->lc->obj_group[o], dx, dy, FALSE);
                            SendListObjEvent(list->lc->obj_group[o], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
                        }
                        else
                        {
                            LMMoveObjectRel(list->lc->obj_group[o], dx, dy, TRUE);
                        }

                    } while(o);
                }
                if(list->first_object != 0)
                {
                    o = list->lc->group_size;
                    do
                    {
                        o--;
                        if(o == list->current_object)
                        {
                            LMMoveObjectRel(list->lc->obj_group[o], dx, dy, FALSE);
                            SendListObjEvent(list->lc->obj_group[o], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
                        }
                        else
                        {
                            LMMoveObjectRel(list->lc->obj_group[o], dx, dy, TRUE);
                        }
                    }while(o != list->first_object);
                }

                /* calculate new list index for top object to assume */
                set_data.list_index = list->list_index - 1;
                /* move bottom object to top */
                if(list->lc->h_v)
                {
                    dx = (SHORT) ((-1) * (list->lc->group_size-1) * list->lc->spacing);
                    dy = 0;
                }
                else
                {
                    dx = 0;
                    dy = (SHORT) ((-1) * (list->lc->group_size-1) * list->lc->spacing);
                }
                LMMoveObjectRel(list->lc->obj_group[list->last_object], dx, dy, FALSE);

                /* tell top object new index and set focus */
                if(list->first_object != 0)
                {
                    list->first_object--;
                }
                else
                {
                    list->first_object = list->lc->group_size-1;
                }
                SendListObjEvent(list->lc->obj_group[list->first_object], LMMSG_GAIN_FOCUS, &gain_focus, TRUE);
                SendListObjEvent(list->lc->obj_group[list->first_object], LMMSG_SET_DATA, &set_data, TRUE);
                /* update list fields */
                list->list_index--;
                if(list->current_object != 0)
                {
                    list->current_object--;
                }
                else
                {
                    list->current_object = list->lc->group_size-1;
                }
                if(list->last_object != 0)
                {
                    list->last_object--;
                }
                else
                {
                    list->last_object = list->lc->group_size-1;
                }
            }
            break;

        case EV_LM_NEXT_PAGE:
            
#ifdef BUILD_REFRESH_LIST                        
            /* can only move to next page if number of list items is
             * greater than the size of the window.
             */
            if (ll > list->lc->group_size)
            {
                /* update list index by size of window into list */
                list->list_index += list->lc->group_size;

                if (list->list_index > (ll -1))
                {
                    list->list_index = ll - 1;
                }
                
                /* inform highlighted object that it has lost focus */
                SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);

                /* now redraw list - also current_object will point to new highlighted item */
                RefreshList(list_tag);
                
                /* inform new highlighted object that it has gained focus */
                SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
            }
            else
#endif                
            {
                status = ERROR;
            }
            break;
                
        case EV_LM_PREV_PAGE:

#ifdef BUILD_REFRESH_LIST                        
            /* can only move to previous page if number of list items is
             * greater than the size of the window.
             */
            if (ll > list->lc->group_size)
            {
                /* update list index by size of window into list */
                if (list->lc->group_size < list->list_index)
                {
                    list->list_index -= list->lc->group_size;
                }
                else
                {
                    list->list_index = 0;
                }

                /* inform highlighted object that it has lost focus */
                SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);

                /* now redraw list - also current_object will point to new highlighted item */
                RefreshList(list_tag);
                
                /* inform new highlighted object that it has gained focus */
                SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
            }
            else
#endif                
            {
                status = ERROR;
            }
            break;

        default:
            status = LM_NOT_HANDLED;
            break;
    }
    return(status);
#endif
}

#else /* SPACE_TV_FEATIRES */


static STATUS ListManagerMovingHighlight(TAG list_tag, ULONG event, void *payload, LIST *list)
{
#ifndef BUILD_MOVING_HL_LIST
    return(ERROR);
#else
    STATUS        status = OK;
    LMPL_SET_DATA set_data;
    USHORT        ll;
	USHORT        current_page = 0;

    LMPL_LOSE_FOCUS draw_lose_focus; /* Payload to tell callback function to lose focus and draw object */
    LMPL_LOSE_FOCUS lose_focus;      /* Tell callback function to lose focus but do not draw object */
    LMPL_GAIN_FOCUS draw_gain_focus; /* Tell callback function to gain focus and draw object */
    LMPL_GAIN_FOCUS gain_focus;      /* Tell callback function to gain focus but do not draw obj */

    draw_lose_focus.ok_draw_obj = TRUE; /* Set up payload variables used to control drawing objects */
    lose_focus.ok_draw_obj = FALSE;
    draw_gain_focus.ok_draw_obj = TRUE;
    gain_focus.ok_draw_obj = FALSE;

    ll = (*(list->lc->ListLength))(list_tag);

    set_data.init = FALSE;

	/* work out the page that we are on. This is so that we only refresh when we change pages. */
	current_page = list->list_index / list->lc->group_size;
    
	switch(event)
    {
        case EV_LM_NEXT_ITEM:

			/* Move to the next item, but wrap if we have to. */
			if (list->list_index != (ll -1))
			{
				list->list_index++;
			}
			break;

        case EV_LM_PREV_ITEM:            /* can only move if not at end of list and list is not empty */

			/* update list index by size of window into list */
			if (list->list_index > 0)
			{
				list->list_index -= 1;
			}
            break;

        case EV_LM_NEXT_PAGE:
			/* Move the index to match the highlight which was highlighted on the previous screen. */
            list->list_index += list->lc->group_size;

			/* If we are still off the end the just set the value to the last item. */
			if (list->list_index > (ll - 1))
			{
				list->list_index = ll - 1;
			}
            break;
                
        case EV_LM_PREV_PAGE:
			/* We are going to run off the start of the list so move to the last page. */
			if (list->list_index < list->lc->group_size)
			{
				list->list_index = 0;
			}
			else
			{
		        /* update list index by size of window into list */
	            list->list_index -= list->lc->group_size;
			}
            
            break;

        default:
            status = LM_NOT_HANDLED;
            break;
    }

   	/* Now that we have moved the index we need to update the screen. 

	/* inform highlighted object that it has lost focus */
    SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);

   	/* Make the adjustment if we have run off the end of the list. */
    list->current_object = list->list_index % list->lc->group_size;

#ifdef BUILD_REFRESH_LIST
	if ((list->list_index / list->lc->group_size) != current_page)
	{
		/* now redraw list - also current_object will point to new highlighted item */
		RefreshList(list_tag);
	}
#endif

	/* inform new highlighted object that it has gained focus */
    SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);

	return(status);
#endif
}

#endif /* SPACE_TV_FEATURES */

/***********************************************************************************************
 *
 * Function Name:   ListManagerMovingHighlightCirc
 * Description:     Handles 'Next Item' and 'Previous Item' events for Moving Highlight
 *                   Circular lists.
 *                  If the highlight is not already at the end of the onscreen part of the
 *                  list then the focus is simply moved to the next item - a LOSE_FOCUS and
 *                  GAIN_FOCUS message being sent to the relevant objects. if the highlight
 *                  is already at the edge of the screen then the highlight is scrolled
 *                  (wrapped).
 *
 *                  IMPORTANT: The version of the routine which is included when
 *                             SPACE_TV_FEATURES is not included contains a number of faults 
 *                             but needs to be kept as some EPGs account for these fault and
 *                             'adjust' the results to get around them. With correct list code
 *                             the EPG 'adjustments' cause the EPG to misbehave.
 * 
 *                             The alternate routine is required for working MOVING HL. This
 *                             code correctly implements the paging and wrapping between pages.
 *
 * Parameters:
 *      list_tag        : TAG to list
 *      event           : Event to be handled
 *      payload         : payload data for event
 *      list            : The List
 * Changes:
 *      list
 * Returns:
 *      status          : ERROR, OK
 *
 **********************************************************************************************/

#ifndef SPACE_TV_FEATURES

static STATUS ListManagerMovingHighlightCirc(TAG list_tag, ULONG event, void *payload, LIST *list)
{
#ifndef BUILD_MOVING_HL_LIST
    return(ERROR);
#else
    STATUS status = OK;
    LMPL_SET_DATA set_data;
    USHORT ll;
    /*USHORT new_current_obj;*/
    LMPL_LOSE_FOCUS draw_lose_focus; /* Payload to tell callback function to lose focus and draw object */
    LMPL_LOSE_FOCUS lose_focus;      /* Tell callback function to lose focus but do not draw object */
    LMPL_GAIN_FOCUS draw_gain_focus; /* Tell callback function to gain focus and draw object */
    LMPL_GAIN_FOCUS gain_focus;      /* Tell callback function to gain focus but do not draw obj */

    draw_lose_focus.ok_draw_obj = TRUE; /* Set up payload variables used to control drawing objects */
    lose_focus.ok_draw_obj = FALSE;
    draw_gain_focus.ok_draw_obj = TRUE;
    gain_focus.ok_draw_obj = FALSE;

    ll = (*(list->lc->ListLength))(list_tag);

    set_data.init = FALSE;
    switch(event)
    {
        case EV_LM_NEXT_ITEM:
            /* cannot move if list is empty */
            if(ll == 0)
            {
                status = ERROR;
                break;
            }
			/* If last item in HLIST is currently selected and navigating right */
			/* highlight first item in HLIST  (wrap around - circular list) */
			if(list->list_index == ll-1)
            {
                if(list->current_object == list->last_object)
				{
                    SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);

                    if(list->current_object == list->lc->group_size-1)
					{
                        list->current_object = 0;
					}
                    SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
                    list->list_index = 0;
				}                
                break;
            }

            if(list->current_object != list->last_object) /* just move focus down */
            {
                SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);

                if(list->current_object != list->lc->group_size-1)
                {
                    list->current_object += 1;
                }
                else
                {
                    list->current_object = 0;
                }
                SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
                list->list_index++;
            }
            break;

        case EV_LM_PREV_ITEM:
            /* Cannot move if list is empty */
            if(ll == 0)
            {
                status = ERROR;
                break;
            }
			/* If first item in HLIST is currently selected and navigating left */
			/* highlight last item in HLIST (wrap around - circular list) */
            if(list->list_index == 0)
            {
                if(list->current_object == list->first_object)
				{
                    SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);

                    if(list->current_object == 0)
					{
                        list->current_object = list->lc->group_size-1;
					}
                    SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
                    list->list_index = list->lc->group_size-1;
				}              
                break;
            }

            if(list->current_object != list->first_object)
            {
                SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);

                if(list->current_object != 0)
                {
                    list->current_object -= 1;
                }
                else
                {
                    list->current_object = list->lc->group_size-1;
                }
                SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
                list->list_index--;
            }
            break;

        case EV_LM_NEXT_PAGE:

#ifdef BUILD_REFRESH_LIST            
            /* can only move to next page if number of list items is
             * greater than the size of the window.
             */
            if (ll > list->lc->group_size)
            {
                /* update list index by size of window into list */
                list->list_index += list->lc->group_size;

                /* check for wraparound */
                if (list->list_index > (ll - 1))
                {
                    list->list_index -= ll;
                }

                /* inform highlighted object that it has lost focus */
                SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);

                /* now redraw list - also current_object will point to new highlighted item */
                RefreshList(list_tag);
                
                /* inform new highlighted object that it has gained focus */
                SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
            }
            else
#endif                
            {
                status = ERROR;
            }
            break;
                
        case EV_LM_PREV_PAGE:

#ifdef BUILD_REFRESH_LIST
            /* can only move to previous page if number of list items is
             * greater than the size of the window.
             */
            if (ll > list->lc->group_size)
            {
                /* check for wraparound */
                if (list->list_index < list->lc->group_size)
                {
                    list->list_index += ll;
                }

                /* update list index by size of window into list */
                list->list_index -= list->lc->group_size;

                /* inform highlighted object that it has lost focus */
                SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);

                /* now redraw list - also current_object will point to new highlighted item */
                RefreshList(list_tag);
                
                /* inform new highlighted object that it has gained focus */
                SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
            }
            else
#endif                
            {
                status = ERROR;
            }
            break;

        default:
            status = LM_NOT_HANDLED;
            break;
    }
    return(status);
#endif
}


#else /* SPACE_TV_FEATURES */

static STATUS ListManagerMovingHighlightCirc(TAG list_tag, ULONG event, void *payload, LIST *list)
{
#ifndef BUILD_MOVING_HL_LIST
    return(ERROR);
#else
    STATUS status = OK;
    LMPL_SET_DATA set_data;
    USHORT ll;
	USHORT current_page       = 0;
	USHORT first_item_on_page = 0;

    /*USHORT new_current_obj;*/
    LMPL_LOSE_FOCUS draw_lose_focus; /* Payload to tell callback function to lose focus and draw object */
    LMPL_LOSE_FOCUS lose_focus;      /* Tell callback function to lose focus but do not draw object */
    LMPL_GAIN_FOCUS draw_gain_focus; /* Tell callback function to gain focus and draw object */
    LMPL_GAIN_FOCUS gain_focus;      /* Tell callback function to gain focus but do not draw obj */

    draw_lose_focus.ok_draw_obj = TRUE; /* Set up payload variables used to control drawing objects */
    lose_focus.ok_draw_obj = FALSE;
    draw_gain_focus.ok_draw_obj = TRUE;
    gain_focus.ok_draw_obj = FALSE;

	ll = (*(list->lc->ListLength))(list_tag);

    set_data.init = FALSE;

	/* work out the page that we are on. This is so that we only refresh when we change pages. */
	current_page       = list->list_index / list->lc->group_size;

    switch(event)
    {
        case EV_LM_NEXT_ITEM:

			/* Move to the next item, but wrap if we have to. */
			if (list->list_index == (ll -1))
			{
				list->list_index = 0;
			}
			else 
			{
				list->list_index++;
			}
			break;

        case EV_LM_PREV_ITEM:            /* can only move if not at end of list and list is not empty */

			/* update list index by size of window into list */
			if (list->list_index > 0)
			{
				list->list_index -= 1;
			}
			else
			{
				/* wrap to the end of the list. */
				list->list_index = ll - 1;
			}
            break;

        case EV_LM_NEXT_PAGE:
            
            /* Find the first item on the page so that we can more on by group_size without worrying */
			/* the length of the page that we are going to.                                          */
            list->list_index  = (list->list_index / list->lc->group_size) * list->lc->group_size;
			list->list_index += list->lc->group_size;

			/* If we are still off the end the just set the value to the last item. */
			if (list->list_index > (ll - 1))
			{
				list->list_index = 0;
			}

			/* Move the index to match the highlight which was highlighted on the previous screen. */
            list->list_index += list->current_object;

			/* If we are still off the end the just set the value to the last item. */
			if (list->list_index > (ll - 1))
			{
				list->list_index = ll - 1;
			}
            
            break;
                
        case EV_LM_PREV_PAGE:

			/* We are going to run off the start of the list so move to the last page. */
			if (list->list_index < list->lc->group_size)
			{
				list->list_index = (ll - 1);
			}
			else
			{
		        /* update list index by size of window into list */
	            list->list_index -= list->lc->group_size;
			}
            
			/* Find the first index to be displayed on the current screen.            */
			first_item_on_page = list->list_index - (list->list_index % list->lc->group_size);
			/* Adjust so that the same row is highlighted within the EPG.             */
            list->list_index   = first_item_on_page + list->current_object;

			/* Check if the previous highlight would take us off the end of the list. */
			/* If it does adjust it to the last item in the list.                     */
			if (list->list_index > (ll - 1))
			{
				list->list_index = (ll - 1);
			}

            break;

        default:
            status = LM_NOT_HANDLED;
            break;
    }

	/* Now that we have moved the index we need to update the screen. 

	/* inform highlighted object that it has lost focus */
    SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);

   	/* Make the adjustment if we have run off the end of the list. */
    list->current_object = list->list_index % list->lc->group_size;
    
#ifdef BUILD_REFRESH_LIST
	if ((list->list_index / list->lc->group_size) != current_page)
	{
		/* now redraw list - also current_object will point to new highlighted item */
		RefreshList(list_tag);
	}
#endif

	/* inform new highlighted object that it has gained focus */
    SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);

    return(status);
#endif
}

#endif /* SPACE_TV_FEATURES */


/***********************************************************************************************
 *
 * Function Name:   SendListObjEvent
 * Description:     Offers the given event to the given objects callback function. If 'chain'
 *                  is true the event is also offered to any associated objects' callback
 *                  functions.
 *
 * Parameters:
 *      obj         : TAG to object to send event to
 *      event       : event to be handled
 *      payload     : event payload data
 *      chain       : option to chain events to associated objects
 *
 * Changes:
 * Returns:
 *      status      : ERROR, OK
 *
 **********************************************************************************************/
static STATUS SendListObjEvent(TAG obj, ULONG event, void *payload, BOOLEAN chain)
{
    OSDOBJLIST_EXT *extension;
    STATUS s;

    /* offer event to object call-back function */
    if((extension = GetListExtension(obj)) == NULL)
    {
        return(ERROR);
    }

    s = ValidateFunctionPointer(extension->Callback);

    if(s == OK)
    {
        s = (*(extension->Callback))(obj, event, payload);

        if(!chain) return(s);


        while(extension->associate) /* send to all associates */
        {
            obj = extension->associate;
            if((extension = GetListExtension(obj)) == NULL)
            {
                return(ERROR);
            }

            s = ValidateFunctionPointer(extension->Callback);

            if(s == OK)
            {
                s = (*(extension->Callback))(obj, event, payload);

                if(!chain) return(s);
            }
        }
    }
    return(s);
}

/***********************************************************************************************
 *
 * Function Name:   APIGetCurrentListItem
 * Description:     Uses the given tag to obtain a pointer to a list and then sets 'obj' to
 *                  point to the 'current' object in this list. Returns error if the list does
 *                  not exist.
 *
 * Parameters:
 *      list_tag    : TAG to list
 *      obj         : TAG to current list object
 *
 * Changes:
 *      obj
 * Returns:
 *      status      : ERROR, OK
 *
 **********************************************************************************************/

STATUS APIGetCurrentListItem(TAG list_tag, TAG *obj)
{
    LIST *list;

    if((list = LocateTagMemory(list_tag,LIST_TAG)) == NULL)
    {
        return(ERROR);
    }

    *obj = list->lc->obj_group[list->current_object];
    return(OK);
}

STATUS APIGetListPos(TAG list_tag, USHORT *pos)
{
    LIST *list;

    if((list = LocateTagMemory(list_tag,LIST_TAG)) == NULL)
    {
        return(ERROR);
    }

    *pos = list->list_index;
    return(OK);
}


/*******************************************************************************
 *
 *  Function Name : APISetListPos
 *  Description   : This function allows the user to set the index of the list
 *                  a specific value. 0 being the first item in the list. The 
 *                  function also refreshes the list to ensure all is up to date.
 *                 
 *                  For moving highlights the current_object is adjusted to 
 *                  ensure that each page of the vlist starts in the correct 
 *                  position.
 *
 *  Parameters    : list_tag - the list that we are moving the index for.
 *					pos - the position that has been requested.
 * 
 *  Changes       : None
 *  Returns       : ERROR - list_tag doesn't point to valid list
 *					OK - otherwise.
 *    
 ******************************************************************************/
STATUS APISetListPos(TAG list_tag, USHORT pos)
{
    LIST *list;
	USHORT list_length;
	USHORT current_page = 0;

	LMPL_LOSE_FOCUS draw_lose_focus; /* Payload to tell callback function to lose focus and draw object */
    LMPL_LOSE_FOCUS draw_gain_focus; /* Tell callback function to lose focus but do not draw object */

	if((list = LocateTagMemory(list_tag, LIST_TAG)) == NULL)
    {
        return(ERROR);
    }

    list_length = (*(list->lc->ListLength))(list_tag);

	/* work out the page that we are on. This is so that we only refresh when we change pages. */
	current_page = list->list_index / list->lc->group_size;
	
	/* Find the first index displayed on screen. Then add the pos to find the index selected. */
	list->list_index = pos;

	if (list->list_index > list_length - 1)
	{
		list->list_index = list_length - 1;
	}
	
    draw_lose_focus.ok_draw_obj = TRUE; /* Set up payload variables used to control drawing objects */
    draw_gain_focus.ok_draw_obj = TRUE; /* Set up payload variables used to control drawing objects */

    /* inform highlighted object that it has lost focus */
    SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);

	switch (list->lc->list_algorithm)
	{
	case LST_ALG_MOVING_EDGE_FIRST:
	case LST_ALG_MOVING_FROM_MIDDLE:
	case LST_ALG_MOVING_HIGHLIGHT_CIRC:
		/* work out the new highlighted object */
		list->current_object = list->list_index % list->lc->group_size;
		break;
	default:
		/* For a static highlight we want to leave the current_object as it was. */
		break;
	}

#ifdef BUILD_REFRESH_LIST
	if ((list->list_index / list->lc->group_size) != current_page)
	{
		RefreshList(list_tag);
	}
#endif

    /* inform new highlighted object that it has gained focus */
    SendListObjEvent(list->lc->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);

	return (OK);
}

STATUS APIDeleteList(TAG list_tag)
{
    return(FreeTagMemory(list_tag));
}

/***********************************************************************************************
 *
 * Function Name:   LMMoveObjectRel
 * Description:     Gets the screen position of the supplied object. If 'copy_pixels' flag
 *                  is set then the objects tag and size are obtained and HDICopyOSDBlock is
 *                  called to move the pixels to the new screen position, specified by 'dx'
 *                  and 'dy'. The objects position is updated using 'dx' and 'dy' and then
 *                  the associated object is retrieved (if there is one). The above procedure
 *                  is repeated while there are more associated objects in the list.
 *
 * Parameters:
 *      obj         : TAG to object to be moved
 *      dx,dy       : delta x,y co-ordinates
 *      copy_pixels : indicates whether to do a pixel copy
 *
 * Changes:
 * Returns:
 *      status      : ERROR, OK
 *
 **********************************************************************************************/

static STATUS LMMoveObjectRel(TAG obj, SHORT dx, SHORT dy, BOOLEAN copy_pixels)
{
    USHORT x, y, w, h;
    TAG area_tag;
    OSDOBJLIST_EXT *extension;
    TAG hw_area;

    do
    {
        APIGetOSDObjectPos(obj, &x, &y);

        if(copy_pixels)
        {
            APIGetOSDObjectArea(obj, &area_tag);
            APIGetOSDObjectSize(obj, &h, &w);
            if(!GetAreaHardwareTag(area_tag, &hw_area))
            {
                (void) HDICopyOSDBlock(hw_area, hw_area, x, y, w, h, (USHORT)(x+dx), (USHORT)(y+dy));
            }
        }

        APISetOSDObjectPos(obj, (USHORT)(x+dx), (USHORT)(y+dy));

        if((extension = GetListExtension(obj)) == NULL)
        {
            return(ERROR);
        }
        obj = extension->associate;

    } while(obj);

    return(OK);
}

#ifdef BUILD_REFRESH_LIST
STATUS APIRefreshList(TAG list_tag)
{
    return (RefreshList(list_tag));
}

static STATUS RefreshList(TAG list_tag)
{
    LIST *list;
    STATUS status = ERROR;

    if((list = LocateTagMemory(list_tag,LIST_TAG)) == NULL)
    {
        return(ERROR);
    }

    switch(list->lc->list_algorithm)
    {
        case LST_ALG_STATIC_HIGHLIGHT: /* can have blank lines */
            status = RefreshStaticHighlight(list_tag, list);
            break;

        case LST_ALG_STATIC_HIGHLIGHT_CIRC: /* no blank lines but wraps around */
            status = RefreshStaticHighlightCirc(list_tag, list);
            break;

        case LST_ALG_MOVING_EDGE_FIRST:  /* no blank lines and no wrap around */
        case LST_ALG_MOVING_FROM_MIDDLE:
		case LST_ALG_MOVING_HIGHLIGHT_CIRC:
            status = RefreshMovingHighlight(list_tag, list);
            break;
            
        default:
            break;
    }
    return(status);
}

static STATUS RefreshStaticHighlight(TAG list_tag, LIST *list)
{
    const LIST_CONTROL *lc;
    USHORT obj;
    USHORT index;
    USHORT null_objects;
    USHORT o;
    USHORT ll;
    LMPL_SET_DATA set_data;

    lc  = list->lc;

    ll = (*(lc->ListLength))(list_tag);

    set_data.init = FALSE;
    obj = list->current_object;
    index = list->list_index;
    null_objects = 0;
    while(obj != list->first_object) /* get back to the first object and its index */
    {
        if((index != SET_DATA_NULL)&&(index != 0))
        {
            index--;
        }
        else
        {
            index = SET_DATA_NULL;
            null_objects++;
        }
        if(obj != 0)
        {
            obj--;
        }
        else
        {
            obj = lc->group_size-1;
        }
    }
    set_data.list_index = SET_DATA_NULL;
    for(o = 0; o < null_objects; o++)
    {
        SendListObjEvent(lc->obj_group[obj], LMMSG_SET_DATA, &set_data, TRUE);
        if(obj != lc->group_size-1)
        {
            obj++;
        }
        else
        {
            obj = 0;
        }
    }
    if(index == SET_DATA_NULL)
    {
        index = 0;
    }
    while(obj != list->last_object)
    {
        set_data.list_index = index;
        SendListObjEvent(lc->obj_group[obj], LMMSG_SET_DATA, &set_data, TRUE);
        if(index == ll-1)
        {
             break;
        }
        else
        {
            index++;
        }
        if(obj != lc->group_size-1)
        {
            obj++;
        }
        else
        {
            obj = 0;
        }
    } /* can finished because end of active list menbers or actually reached end of objects */
    set_data.list_index = SET_DATA_NULL;
    while(obj != list->last_object)  /* write bank items at end of list */
    {
        SendListObjEvent(lc->obj_group[obj], LMMSG_SET_DATA, &set_data, TRUE);
        if(obj != lc->group_size-1)
        {
            obj++;
        }
        else
        {
            obj = 0;
        }
    }
    /* actually send to last object */
    SendListObjEvent(lc->obj_group[obj], LMMSG_SET_DATA, &set_data, TRUE);
    return(OK);
}

static STATUS RefreshStaticHighlightCirc(TAG list_tag, LIST *list)
{
    const LIST_CONTROL *lc;
    USHORT obj;
    USHORT index;
    USHORT ll;
    LMPL_SET_DATA set_data;

    lc  = list->lc;

    set_data.init = FALSE;
    ll = (*(lc->ListLength))(list_tag);

    obj = list->current_object;
    index = list->list_index;

    while(obj != list->first_object) /* get back to the first object and its index */
    {
        if(index == 0)
        {
            index = ll-1;
        }
        else
        {
            index--;
        }
        if(obj != 0)
        {
            obj--;
        }
        else
        {
            obj = lc->group_size-1;
        }
    }
    while(obj != list->last_object)
    {
        set_data.list_index = index;
        SendListObjEvent(lc->obj_group[obj], LMMSG_SET_DATA, &set_data, TRUE);
        if(index == ll-1)
        {
            index = 0;
        }
        else
        {
            index++;
        }
        if(obj != lc->group_size-1)
        {
            obj++;
        }
        else
        {
            obj = 0;
        }
    }
    /* actually send to last object */
    set_data.list_index = index;
    SendListObjEvent(lc->obj_group[obj], LMMSG_SET_DATA, &set_data, TRUE);
    return(OK);

}

static STATUS RefreshMovingHighlight(TAG list_tag, LIST *list)
{
    const LIST_CONTROL *lc;
    USHORT obj;
    USHORT index;
    LMPL_SET_DATA set_data;

    USHORT list_length;  /* the list length */

    lc  = list->lc;

    set_data.init = FALSE;

	/* Get the length of the list so that we can check if we have run off the end. */
	list_length = (*(lc->ListLength))((void *)list_tag);
	
	/* Find the first item in the list to be drawn. */
    index = list->list_index - list->current_object;

	for (obj = 0; obj < lc->group_size; obj ++)
	{
		/* actually send to last object */
		set_data.list_index = index;

		if (index >= list_length) 
		{
			set_data.list_index = SET_DATA_NULL;
		}
		
		SendListObjEvent(lc->obj_group[obj], LMMSG_SET_DATA, &set_data, TRUE);
		
		/* Move the index to the next item in the list. */
		index++;
	}
	
	return(OK);
}
#endif  /* API Refresh List */

