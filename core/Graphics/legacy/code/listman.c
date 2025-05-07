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
*  Description         :
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.1  $$Author:   janakiramr  $$Date:   Jan 14 2007 15:28:36  $
*
******************************************************************************/
#include "type.h" 
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "apigui32.h"
#include "apievent.h"

#include "davinciapi.h"
#include "legacygraphics.h"
#include "guicfg.h"
#include "osdobj.h"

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
static STATUS ValidateFunctionPointer(STATUS (*Callback)(TAG obj, ULONG msg, void *payload));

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
 *      list_control          : The List Control structure
 *      list_tag    : TAG for the created list
 * Changes:
 *      list_tag
 * Returns:
 *      status      : ERROR, OK
 *
 **********************************************************************************************/
STATUS APICreateList(const LIST_CONTROL *list_control, TAG *list_tag)
{
    USHORT object_counter;
    OSDOBJLIST_EXT *ext;
    LIST *list;
    USHORT list_length;  /* the list length */
    TAG *list_obj;
    LMPL_SET_DATA set_data;
    LMPL_GAIN_FOCUS gain_focus;
    USHORT list_index;
    TAG obj;

    if((*list_tag = LGGetObject(OSDOBJ_LIST)) == NULL)
    {
        return(ERROR);
    }

    list = *list_tag;

    /* tie all objects to the list group */
    for(object_counter = 0; object_counter < list_control->group_size; object_counter++)
    {
        if((ext = GetListExtension(list_control->obj_group[object_counter])) == NULL)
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

    list_length = (*(list_control->ListLength))(*list_tag);
    set_data.init = TRUE;

    switch(list_control->list_algorithm)
    {
#ifdef BUILD_STATIC_HL_LIST
        case LST_ALG_MOVING_EDGE_FIRST:
        case LST_ALG_MOVING_FROM_MIDDLE:
        case LST_ALG_STATIC_HIGHLIGHT:
            /* if the vlist's initial index is greater than, or equal to, the vlist length...*/
            if(list_control->initial_index >= list_length)
            {   
                return(ERROR);
            }
            
            if(list_control->initial_highlight >= list_control->group_size) 
            {
                return(ERROR);
            }

            list_obj = list_control->obj_group;

            if(list_control->initial_highlight > list_control->initial_index)
            {
                /* set blank objects */
                for(object_counter = 0; object_counter < (list_control->initial_highlight-list_control->initial_index); object_counter++)
                {
                    set_data.list_index = SET_DATA_NULL;  /* empty object */
                    SendListObjEvent(*list_obj, LMMSG_SET_DATA, &set_data, TRUE);
                    list_obj++;
                }
                list_index = 0;
            }
            else
            {
                list_index = list_control->initial_index - list_control->initial_highlight;
                object_counter = 0;
            }

            /* SPD */
            while((object_counter < list_control->group_size) && (list_index < list_length))
            {
                    set_data.list_index = list_index;
                    SendListObjEvent(*list_obj, LMMSG_SET_DATA, &set_data, TRUE);
                    list_obj++;
                    object_counter++;
                    list_index++;
            } /* can end because filled-in all objects or run out of list data */

            while(object_counter < list_control->group_size) /* complete any remnaining objects with NULL data */
            {
                    set_data.list_index = SET_DATA_NULL;  /* empty object */
                    SendListObjEvent(*list_obj, LMMSG_SET_DATA, &set_data, TRUE);
                    list_obj++;
                    object_counter++;
            }
            list->list_index = list_control->initial_index;
            break;

        /* Circular list-type navigation lists */
        case LST_ALG_MOVING_HIGHLIGHT_CIRC:
        case LST_ALG_STATIC_HIGHLIGHT_CIRC:
            if(list_control->initial_index >= list_length) 
            {
                return(ERROR);
            }

            if(list_control->initial_highlight >= list_control->group_size) 
            {
                return(ERROR);
            }
            
            if(list_length < list_control->group_size) 
            {
                return(ERROR);  /* can't have a circular list that doesn't wrap around */
            }

            list_obj = list_control->obj_group;

            if(list_control->initial_highlight > list_control->initial_index)
            {
                list_index = list_length - (list_control->initial_highlight-list_control->initial_index);
                for(object_counter = 0; object_counter < (list_control->initial_highlight-list_control->initial_index); object_counter++)
                {
                    set_data.list_index = list_index++;
                    SendListObjEvent(*list_obj, LMMSG_SET_DATA, &set_data, TRUE);
                    list_obj++;
                }
                list_index = 0;
            }
            
            else
            {
                list_index = list_control->initial_index - list_control->initial_highlight;
                object_counter = 0;
            }

            while(object_counter < list_control->group_size)
            {
                    set_data.list_index = list_index;
                    SendListObjEvent(*list_obj, LMMSG_SET_DATA, &set_data, TRUE);
                    list_obj++;
                    object_counter++;
                    list_index = (list_index +1 )% list_length; /* if wrapped around then restart at first object */
            }
            list->list_index = list_control->initial_index;
            break;

#endif /* static highlight */
    }

    list->list_control = list_control;
    list->first_object = 0;
    list->last_object  = list_control->group_size-1;
    list->current_object = list_control->initial_highlight;

    gain_focus.ok_draw_obj = FALSE; /* Do not draw object but set highlight parameters on current object */

    SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &gain_focus, TRUE);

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
    LIST *list = list_tag;
    STATUS status;

    /* offer event to current object */
    status = SendListObjEvent(list->list_control->obj_group[list->current_object], event, payload, FALSE);

    /* only chain along associates until a result is achieved */
    if(status != LM_NOT_HANDLED)
    {
        return(status);
    }

    switch(list->list_control->list_algorithm)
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
    USHORT object_counter;
    LMPL_SET_DATA set_data;
    USHORT list_length;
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

    /* list length */
    list_length = (*(list->list_control->ListLength))(list_tag);

    set_data.init = FALSE;

    switch(event)
    {
        case EV_LM_NEXT_ITEM:
            /* can only move if not at end of list and list is not empty */
            if((list->list_index == list_length-1) || (list_length == 0))
            {
                status = ERROR;
                break;
            }

            /* do wrap around */
            if(list->current_object != list->list_control->group_size-1)
            {
                /* move one item */
                new_current_obj = list->current_object + 1;
            }
            else
            {
                /* jump to the start of the list */
                new_current_obj = 0;
            }

            /* work out if we are horizontal or vertical */
            if(list->list_control->h_v)
            {
                /* horizontal */
                dx = -((SHORT)list->list_control->spacing);
                dy = 0;
            }
            else
            {
                /* vertical */
                dx = 0;
                dy = -((SHORT)list->list_control->spacing);
            }

            /* if the first object is not empty */
            if(list->first_object != list->list_control->group_size-1)
            {
                /* loop through the objects on screen but not the first one as that will be moved later */
                for(object_counter = list->first_object+1; object_counter < list->list_control->group_size; object_counter++)
                {
                    if(object_counter == list->current_object)
                    {
                        /* the previouse highlight */
                        LMMoveObjectRel(list->list_control->obj_group[object_counter], dx, dy, FALSE);
                        SendListObjEvent(list->list_control->obj_group[object_counter], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
                    }
                    else if(object_counter == new_current_obj)
                    {
                        /* the new highlight */
                        LMMoveObjectRel(list->list_control->obj_group[object_counter], dx, dy, FALSE);
                        SendListObjEvent(list->list_control->obj_group[object_counter], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
                    }
                    else
                    {
                        /* a normal object */
                        LMMoveObjectRel(list->list_control->obj_group[object_counter], dx, dy, TRUE);
                    }
                }
            }

            /* if the last object is not empty */ 
            if(list->last_object != list->list_control->group_size-1)
            {
                /* loop through the object from the start  */
                for(object_counter = 0; object_counter <= list->last_object; object_counter++)
                {
                    if(object_counter == list->current_object)
                    {
                        /* the old highlight */
                        LMMoveObjectRel(list->list_control->obj_group[object_counter], dx, dy, FALSE);
                        SendListObjEvent(list->list_control->obj_group[object_counter], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
                    }
                    else if(object_counter == new_current_obj)
                    {
                        /* the new highlight */
                        LMMoveObjectRel(list->list_control->obj_group[object_counter], dx, dy, FALSE);
                        SendListObjEvent(list->list_control->obj_group[object_counter], LMMSG_GAIN_FOCUS, &draw_lose_focus, TRUE);
                    }
                    else
                    {
                        /* a normal object */
                        LMMoveObjectRel(list->list_control->obj_group[object_counter], dx, dy, TRUE);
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
                set_data.list_index = list->list_index + ((list->last_object+list->list_control->group_size)- list->current_object) + 1;
            }

            /* if off at the end of the list */
            if(set_data.list_index >= list_length)
            {
                set_data.list_index = SET_DATA_NULL;
            }

            /* move top object to bottom and all associates */
            if(list->list_control->h_v)
            {
                /* horizontal */
                dx = (list->list_control->group_size-1) * list->list_control->spacing;
                dy = 0;
            }
            else
            {
                /* vertical */
                dx = 0;
                dy = (list->list_control->group_size-1) * list->list_control->spacing;
            }

            /* reuse the botom object at the top */
            LMMoveObjectRel(list->list_control->obj_group[list->first_object], dx, dy, FALSE);


            /* If the first obj == current then first obj is highlighted. As this has just been moved
                   to the bottom it needs dehighlighting
             */
            if (list->first_object == list->current_object)
            {
                SendListObjEvent(list->list_control->obj_group[list->first_object], LMMSG_LOSE_FOCUS, &lose_focus, TRUE);
            }
            /* if the last item is the highlight then this will need to gain focus
             */
            else if (list->last_object == list->current_object)
            {
                SendListObjEvent(list->list_control->obj_group[list->first_object], LMMSG_GAIN_FOCUS, &lose_focus, TRUE);
            }

            /* tell bottom object new index */
            if(list->last_object == list->list_control->group_size-1)  /* set data on new object at bottom of list */
            {
                SendListObjEvent(list->list_control->obj_group[0], LMMSG_SET_DATA, &set_data, TRUE);
            }
            else
            {
                SendListObjEvent(list->list_control->obj_group[list->last_object+1], LMMSG_SET_DATA, &set_data, TRUE);
            }


            /* update list fields */
            list->list_index++;

            /* update the current object */
            if(list->current_object != list->list_control->group_size-1)
            {
                /* next object */
                list->current_object++;
            }
            else
            {
                /* wrap around */
                list->current_object = 0;
            }

            /* update the last object */
            if(list->last_object != list->list_control->group_size-1)
            {
                /* next object */
                list->last_object++;
            }
            else
            {
                /* wrap around */
                list->last_object = 0;
            }

            /* update the first object */
            if(list->first_object != list->list_control->group_size-1)
            {
                /* next object */
                list->first_object++;
            }
            else
            {
                /* wrap around */
                list->first_object = 0;
            }
            break;

        case EV_LM_PREV_ITEM:
            /* can only move if not at end of list and list is not empty */
            if((list->list_index == 0) || (list_length == 0))
            {
                status = ERROR;
                break;
            }

            /* if at the begining of the list and trying to move */
            if(list->current_object != 0)
            {
                /* previouse object */
                new_current_obj = list->current_object - 1;
            }
            else
            {
                /* wrap around */
                new_current_obj = list->list_control->group_size-1;
            }

            /* move all but last object downwards up one spacing starting at bottom */
            if(list->list_control->h_v)
            {
                /* horizontal */
                dx = (SHORT)list->list_control->spacing;
                dy = 0;
            }
            else
            {
                /* vertical */
                dx = 0;
                dy = (SHORT)list->list_control->spacing;
            }

            /* if the last object is not empty */
            if(list->last_object != 0)
            {
                /* loop through all of the objects from the bottom of the list */
                object_counter = list->last_object;
                do
                {
                    object_counter--;
                    if(object_counter == list->current_object)
                    {
                        /* lose focus */
                        LMMoveObjectRel(list->list_control->obj_group[object_counter], dx, dy, FALSE);
                        SendListObjEvent(list->list_control->obj_group[object_counter], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
                    }
                    else if(object_counter == new_current_obj)
                    {
                        /* gain focus */
                        LMMoveObjectRel(list->list_control->obj_group[object_counter], dx, dy, FALSE);
                        SendListObjEvent(list->list_control->obj_group[object_counter], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
                    }
                    else
                    {
                        /* normal move */
                        LMMoveObjectRel(list->list_control->obj_group[object_counter], dx, dy, TRUE);
                    }

                } while(object_counter);
            }
            
            /* if the first object is not empty */
            if(list->first_object != 0)
            {
                /* loop through all of the object on the screen */
                object_counter = list->list_control->group_size;
                do
                {
                    /* skip the last one as it will be delt with later */
                    object_counter--;
                    if(object_counter == list->current_object)
                    {
                        /* luse focus */
                        LMMoveObjectRel(list->list_control->obj_group[object_counter], dx, dy, FALSE);
                        SendListObjEvent(list->list_control->obj_group[object_counter], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
                    }
                    else if(object_counter == new_current_obj)
                    {
                        /* gain focus */
                        LMMoveObjectRel(list->list_control->obj_group[object_counter], dx, dy, FALSE);
                        SendListObjEvent(list->list_control->obj_group[object_counter], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
                    }
                    else
                    {
                        /* other objects */
                        LMMoveObjectRel(list->list_control->obj_group[object_counter], dx, dy, TRUE);
                    }
                }while(object_counter != list->first_object);
            }

            /* calculate new list index for top object to assume */
            if(list->first_object > list->current_object)
            {
                /* Determine if the top object is to be calculated or if a blank line can be placed there */
                /* (group size - first obj)+ curr = number of menu items above highlight */

                if(list->list_index > ((list->list_control->group_size - list->first_object)+list->current_object))
                { /* simple subtraction */
                    set_data.list_index = list->list_index - ((list->list_control->group_size - list->first_object)+
                                          list->current_object) -1;
                }
                else
                {
                    /* this is a blank line */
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
                    /* use a blank line */
                    set_data.list_index = SET_DATA_NULL;
                }
            }

            /* move bottom object to top */
            if(list->list_control->h_v)
            {
                /* horizontal */
                dx = (SHORT) ((-1) * (list->list_control->group_size-1) * list->list_control->spacing);
                dy = 0;
            }
            else
            {
                /* vertical */
                dx = 0;
                dy = (SHORT) ((-1) * (list->list_control->group_size-1) * list->list_control->spacing);
            }

            /* move the top object to the bottom */
            LMMoveObjectRel(list->list_control->obj_group[list->last_object], dx, dy, FALSE);

            /* If the top object is the highlight then make it gain focus  */
            if (list->current_object == list->first_object)
            {
                SendListObjEvent(list->list_control->obj_group[list->last_object], LMMSG_GAIN_FOCUS, &gain_focus, TRUE);
            }

            /* If the bottom object is the highlight then lose focus since it has just moved to the top. */
            else if (list->current_object == list->last_object)
            {
                SendListObjEvent(list->list_control->obj_group[list->last_object], LMMSG_LOSE_FOCUS, &lose_focus, TRUE);
            }

            /* tell top object new index */
            if(list->first_object == 0)
            {
                SendListObjEvent(list->list_control->obj_group[list->list_control->group_size-1], LMMSG_SET_DATA, &set_data, TRUE);
            }
            else
            {
                SendListObjEvent(list->list_control->obj_group[list->first_object-1], LMMSG_SET_DATA, &set_data, TRUE);
            }

            /* update list fields */
            list->list_index--;

            /* update the current object */
            if(list->current_object != 0)
            {
                /* move up */
                list->current_object--;
            }
            else
            {
                /* wrap around */
                list->current_object = list->list_control->group_size-1;
            }

            /* update the last object */
            if(list->last_object != 0)
            {
                /* move up */
                list->last_object--;
            }
            else
            {
                /* wrap around */
                list->last_object = list->list_control->group_size-1;
            }

            /* update the first object */
            if(list->first_object != 0)
            {
                /* move up */
                list->first_object--;
            }
            else
            {
                /* wrap around */
                list->first_object = list->list_control->group_size-1;
            }
            break;

        case EV_LM_NEXT_PAGE:
            
#ifdef BUILD_REFRESH_LIST
            /* can only move to next page if number of list items is
             * greater than the size of the window.
             */
            if (list_length > list->list_control->group_size)
            {
                /* if we are not already displaying the last page */
                if (list_length > (list->list_index + list->list_control->group_size))
                {            
                    /* lose highlight on the current object */
                    SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &lose_focus, TRUE);

                    /* update list index by size of window into list */
                    list->list_index += list->list_control->group_size - 1;

                    /* check that we don't pass the end of the list */
                    if (list->list_index > (list_length -1))
                    {
                        list->list_index = list_length - 1;
                    }
                
                    /* now redraw list */
                    RefreshList(list_tag);

                    /* gain highlight on the current object */
                    SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
                }
                else
                {
                    status = ERROR;
                }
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
             if (list->list_index != 0)
            {
                /* lose highlight on the current object */
                SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &lose_focus, TRUE);

                /* update list index by size of window into list */
                if (list->list_control->group_size < list->list_index)
                {
                    list->list_index -= list->list_control->group_size -1;
                }
                else
                {
                    list->list_index = 0;
                }

                /* now redraw list */
                RefreshList(list_tag);

                /* gain highlight on the current object */
                SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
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
    USHORT object_counter;
    LMPL_SET_DATA set_data;
    USHORT list_length;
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

    /* list length */
    list_length = (*(list->list_control->ListLength))(list_tag);

    set_data.init = FALSE;
    switch(event)
    {
        case EV_LM_NEXT_ITEM:
            /* if not at the end of the list */
            if(list->current_object != list->list_control->group_size-1)
            {
                /* move to the next item */
                new_current_obj = list->current_object + 1;
            }
            else
            {
                /* wrap around */
                new_current_obj = 0;
            }

            /* dertermin the amount to move */
            if(list->list_control->h_v)
            {
                /* horizontal */
                dx = -((SHORT)list->list_control->spacing);
                dy = 0;
            }
            else
            {
                /* vertical */
                dx = 0;
                dy = -((SHORT)list->list_control->spacing);
            }

            /* move 2nd object upwards up one spacing */
            if(list->first_object != list->list_control->group_size-1)
            {
                /* move all of the onscreen objects except the first one that will be handled later */
                for(object_counter = list->first_object+1; object_counter < list->list_control->group_size; object_counter++)
                {
                    /* if the current hilighter object */
                    if(object_counter == list->current_object)
                    {
                        /* lose focus */
                        LMMoveObjectRel(list->list_control->obj_group[object_counter], dx, dy, FALSE);
                        SendListObjEvent(list->list_control->obj_group[object_counter], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
                    }
                    /* if the new highlight object */
                    else if(object_counter == new_current_obj)
                    {
                        /* gain focus */
                        LMMoveObjectRel(list->list_control->obj_group[object_counter], dx, dy, FALSE);
                        SendListObjEvent(list->list_control->obj_group[object_counter], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
                    }
                    else
                    {
                        /* move the other objects */
                        LMMoveObjectRel(list->list_control->obj_group[object_counter], dx, dy, TRUE);
                    }
                }
            }

            /* if not at the end of the list */
            if(list->last_object != list->list_control->group_size-1)
            {
                /* loop through all of the objects */
                for(object_counter = 0; object_counter <= list->last_object; object_counter++)
                {
                    /* if the current highlighted object */
                    if(object_counter == list->current_object)
                    {
                        /* lose focus */
                        LMMoveObjectRel(list->list_control->obj_group[object_counter], dx, dy, FALSE);
                        SendListObjEvent(list->list_control->obj_group[object_counter], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
                    }
                    /* if teh new highlight object */
                    else if(object_counter == new_current_obj)
                    {
                        /* gain highlight */
                        LMMoveObjectRel(list->list_control->obj_group[object_counter], dx, dy, FALSE);
                        SendListObjEvent(list->list_control->obj_group[object_counter], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
                    }
                    else
                    {
                        /* move the other objects */
                        LMMoveObjectRel(list->list_control->obj_group[object_counter], dx, dy, TRUE);
                    }
                }
            }

            /* calculate new list index for bottom object to assume */
            if(list->last_object >= list->current_object)
            {
                /* more item */
                set_data.list_index = list->list_index + (list->last_object - list->current_object) + 1;
            }
            else
            {
                /* last item */
                set_data.list_index = list->list_index + ((list->last_object+list->list_control->group_size)- list->current_object) + 1;
            }

            /* if off the end of the list wrap around */
            if(set_data.list_index >= list_length)
            {
                set_data.list_index -= list_length;
            }

            /* work out how much to move */
            if(list->list_control->h_v)
            {
                /* horizontal */
                dx = (list->list_control->group_size-1) * list->list_control->spacing;
                dy = 0;
            }
            else
            {
                /* vertical */
                dx = 0;
                dy = (list->list_control->group_size-1) * list->list_control->spacing;
            }

            /* move top object to bottom */
            LMMoveObjectRel(list->list_control->obj_group[list->first_object], dx, dy, FALSE);

            /* If the first object (just moved) used to be a highlight then turn it off */
            if (list->first_object == list->current_object)
            {
                SendListObjEvent(list->list_control->obj_group[list->first_object], LMMSG_LOSE_FOCUS, &lose_focus, TRUE);
            }

            /* tell the bottom object the new index */
            if(list->last_object == list->list_control->group_size-1)  /* set data on new object at bottom of list */
            {
                SendListObjEvent(list->list_control->obj_group[0], LMMSG_SET_DATA, &set_data, TRUE);
            }
            else
            {
                SendListObjEvent(list->list_control->obj_group[list->last_object+1], LMMSG_SET_DATA, &set_data, TRUE);
            }

            /* Send the gain focus agin new we have updated the data to stop the VLIST geting the value wrong at the edge of a list */
            if (list->last_object == list->current_object)
            {
                SendListObjEvent(list->list_control->obj_group[list->first_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
            }

            /* update list fields */
            if(list->list_index != list_length-1)
            {
                /* next item */
                list->list_index++;
            }
            else
            {
                /* wrap to the top */
                list->list_index = 0;
            }

            /* update the current object */
            if(list->current_object != list->list_control->group_size-1)
            {
                /* next item */
                list->current_object++;
            }
            else
            {
                /* wrap to the top */
                list->current_object = 0;
            }

            /* update the last object */
            if(list->last_object != list->list_control->group_size-1)
            {
                /* next item */
                list->last_object++;
            }
            else
            {
                /* wrap to the top */
                list->last_object = 0;
            }

            /* update the first object */
            if(list->first_object != list->list_control->group_size-1)
            {
                /* next item */
                list->first_object++;
            }
            else
            {
                /* wrap to the top */
                list->first_object = 0;
            }
            break;

        case EV_LM_PREV_ITEM:
            /* if not at the end of the list */
            if(list->current_object != 0)
            {
                /* move to the next item */
                new_current_obj = list->current_object - 1;
            }
            else
            {
                /* wrap to the bittom */
                new_current_obj = list->list_control->group_size-1;
            }

            /* work out how far to move */
            if(list->list_control->h_v)
            {
                /* horizontal */
                dx = (SHORT)list->list_control->spacing;
                dy = 0;
            }
            else
            {
                /* vertical */
                dx = 0;
                dy = (SHORT)list->list_control->spacing;
            }

            /* if not the last object */
            if(list->last_object != 0)
            {
                /* loop through all of the objects */
                object_counter = list->last_object;
                do
                {
                    /* skip the last object the first time through */
                    object_counter--;

                    /* if the current highlight */
                    if(object_counter == list->current_object)
                    {
                        /* lose focus */
                        LMMoveObjectRel(list->list_control->obj_group[object_counter], dx, dy, FALSE);
                        SendListObjEvent(list->list_control->obj_group[object_counter], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
                    }
                    /* if the new highlight */
                    else if(object_counter == new_current_obj)
                    {
                        /* gain focus */
                        LMMoveObjectRel(list->list_control->obj_group[object_counter], dx, dy, FALSE);
                        SendListObjEvent(list->list_control->obj_group[object_counter], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
                    }
                    else
                    {
                        /* other objects */
                        LMMoveObjectRel(list->list_control->obj_group[object_counter], dx, dy, TRUE);
                    }

                } while(object_counter);
            }

            /* if not the first object */
            if(list->first_object != 0)
            {
                /* loop through all of the on screen objects */
                object_counter = list->list_control->group_size;
                do
                {
                    /* skip the last object it will be handled later */
                    object_counter--;

                    /* if the current highlighted object */
                    if(object_counter == list->current_object)
                    {
                        /* lose highlight */
                        LMMoveObjectRel(list->list_control->obj_group[object_counter], dx, dy, FALSE);
                        SendListObjEvent(list->list_control->obj_group[object_counter], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
                    }
                    /* if the new highlight */
                    else if(object_counter == new_current_obj)
                    {
                        /* gain highlight */
                        LMMoveObjectRel(list->list_control->obj_group[object_counter], dx, dy, FALSE);
                        SendListObjEvent(list->list_control->obj_group[object_counter], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
                    }
                    else
                    {
                        /* just move it */
                        LMMoveObjectRel(list->list_control->obj_group[object_counter], dx, dy, TRUE);
                    }
                }while(object_counter != list->first_object);
            }

            /* calculate new list index for top object to assume */

            /* if not at the first object */
            if(list->first_object > list->current_object)
            {
                /*Can top obj be calulated by simple subtraction or is wrap around involved? */
                /* (group size - first obj)+ curr = number of menu items above highlight
                 */
                if(list->list_index > ((list->list_control->group_size - list->first_object)+list->current_object))
                { /* simple subtraction */
                    set_data.list_index = list->list_index - ((list->list_control->group_size - list->first_object)+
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
                    set_data.list_index = (list->list_index + (list_length-1)) -
                                           ((list->list_control->group_size - list->first_object)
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
                       list_length-1 (= last menu item) subtract
                       (curr - first) (= number menu items above highlight) plus
                       index (= how many menu items of the above are over the wrap round)
                     */
                    set_data.list_index = (list_length-1) - (list->current_object - list->first_object) + list->list_index;
                }
            }

            /* calculate the distance to move */
            if(list->list_control->h_v)
            {
                /* horizontal */
                dx =(SHORT) ( (-1) * (list->list_control->group_size-1) * list->list_control->spacing);
                dy = 0;
            }
            else
            {
                /* vertical */
                dx = 0;
                dy = (SHORT) ((-1) * (list->list_control->group_size-1) * list->list_control->spacing);
            }

            /* move bottom object to top */
            LMMoveObjectRel(list->list_control->obj_group[list->last_object], dx, dy, FALSE);

            /* indicate lose focus */
            if (list->last_object == list->current_object)
            {
                SendListObjEvent(list->list_control->obj_group[list->last_object], LMMSG_LOSE_FOCUS, &lose_focus, TRUE);
            }

            /* tell top object new index */
            if(list->first_object == 0)
            {
                SendListObjEvent(list->list_control->obj_group[list->list_control->group_size-1], LMMSG_SET_DATA, &set_data, TRUE);
            }
            else
            {
                SendListObjEvent(list->list_control->obj_group[list->first_object-1], LMMSG_SET_DATA, &set_data, TRUE);
            }

            /* Send the gain focus agin new we have updated the data to stop the VLIST geting the value wrong at the edge of a list */
            if (list->current_object == list->first_object)
            {
                SendListObjEvent(list->list_control->obj_group[list->last_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
            }

            /* update list fields */
            if(list->list_index)
            {
                /* move to next item */
                list->list_index--;
            }
            else
            {
                /* wrap to top */
                list->list_index = list_length-1;
            }

            /* update the current on scree object index */
            if(list->current_object != 0)
            {
                /* move to the next object */
                list->current_object--;
            }
            else
            {
                /* wrap around */
                list->current_object = list->list_control->group_size-1;
            }

            /* update the last on screen object */
            if(list->last_object != 0)
            {
                /* move to the next object */
                list->last_object--;
            }
            else
            {
                /* wrap around */
                list->last_object = list->list_control->group_size-1;
            }
    
            /* update the first on screen object */
            if(list->first_object != 0)
            {
                /* move to the next object */
                list->first_object--;
            }
            else
            {
                /* wrap around */
                list->first_object = list->list_control->group_size-1;
            }
            break;

        case EV_LM_NEXT_PAGE:

#ifdef BUILD_REFRESH_LIST            
            /* can only move to next page if number of list items is
             * greater than the size of the window.
             */
            if (list_length >= list->list_control->group_size)
            {
                /* lose highlight on the current object */
                SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &lose_focus, TRUE);

                /* update list index by size of window into list */
                list->list_index += list->list_control->group_size - 1;

                /* check for wraparound */
                if (list->list_index > (list_length - 1))
                {
                    list->list_index -= list_length;
                }

                /* now redraw list */
                RefreshList(list_tag);

                /* gain highlight on the current object */
                SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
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
            if (list_length >= list->list_control->group_size)
            {
                /* lose highlight on the current object */
                SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &lose_focus, TRUE);

                /* check for wraparound */
                if (list->list_index < list->list_control->group_size-1)
                {
                    list->list_index += list_length;
                }

                /* update list index by size of window into list */
                list->list_index -= list->list_control->group_size - 1;

                /* now redraw list */
                RefreshList(list_tag);

                /* gain highlight on the current object */
                SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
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
 * Function Name:   ListManagerMovingHighlightCirc
 * Description:     Handles 'Next Item' and 'Previous Item' events for Moving Highlight 
 *                  Circular lists.
 *                  If the highlight is not already at the end of the onscreen part of the
 *                  list then the focus is simply moved to the next item - a LOSE_FOCUS and
 *                  GAIN_FOCUS message being sent to the relevant objects. if the highlight
 *                  is already at the edge of the screen then the list is scrolled, this is
 *                  done in the same way as for the static highlight lists.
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
 static STATUS ListManagerMovingHighlightCirc(TAG list_tag, ULONG event, void *payload, LIST *list)
 {
#ifndef BUILD_MOVING_HL_LIST
     return(ERROR);
#else
     STATUS status = OK;
     LMPL_SET_DATA set_data;
     USHORT list_length;
     USHORT list_move;
     LMPL_LOSE_FOCUS draw_lose_focus; /* Payload to tell callback function to lose focus and draw object */
     LMPL_LOSE_FOCUS lose_focus;      /* Tell callback function to lose focus but do not draw object */
     LMPL_GAIN_FOCUS draw_gain_focus; /* Tell callback function to gain focus and draw object */
     LMPL_GAIN_FOCUS gain_focus;      /* Tell callback function to gain focus but do not draw obj */
     
     draw_lose_focus.ok_draw_obj = TRUE; /* Set up payload variables used to control drawing objects */
     lose_focus.ok_draw_obj = FALSE;
     draw_gain_focus.ok_draw_obj = TRUE;
     gain_focus.ok_draw_obj = FALSE;
     
     /* list length */
     list_length = (*(list->list_control->ListLength))(list_tag);
     
     set_data.init = FALSE;
     switch(event)
     {
     case EV_LM_NEXT_ITEM:
         /* if not at the bottom of the screen */
         if(list->current_object != list->last_object) /* just move focus down */
         {
             /* move the highlight */
             SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
             
             /* if not at the end of the list */
             if(list->current_object != list->list_control->group_size-1)
             {
                 /* move to the next item */
                 list->current_object++;
             }
             else
             {
                 /* wrap around */
                 list->current_object = 0;
             }
             
             /* highlight the next object */
             SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
             
             /* update the list index */
             if(list->list_index != list_length-1)
             {
                 /* next item */
                 list->list_index++;
             }
             else
             {
                 /* wrap to the top */
                 list->list_index = 0;
             }
         }
         else if(list_length == list->list_control->group_size)
         {
             /* move the highlight */
             SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
             
             /* move to the next item */
             list->current_object = 0;
             
             /* highlight the next object */
             SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
             
             /* next item */
             list->list_index = 0;
         }
         else  /* need to scroll whole list */
         {
             /* use the static highlight functions */
             status = ListManagerStaticHighlightCirc(list_tag, event, payload, list);
         }
         break;
         
     case EV_LM_PREV_ITEM:
         /* if not at the top of the list */
         if(list->current_object != list->first_object)
         {
             /* send lose focus */
             SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
             
             /* if not at the top of the list */
             if(list->current_object != 0)
             {
                 /* move to next object */
                 list->current_object--;
             }
             else
             {
                 /* wrap around */
                 list->current_object = list->list_control->group_size-1;
             }
             
             /* send gain focus */
             SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
             
             /* update list fields */
             if(list->list_index)
             {
                 /* move to next item */
                 list->list_index--;
             }
             else
             {
                 /* wrap to top */
                 list->list_index = list_length-1;
             }
         }
         else if(list_length == list->list_control->group_size)
         {
             /* send lose focus */
             SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
             
             /* move to next object */
             list->current_object = (list->list_control->group_size -1);
             
             /* send gain focus */
             SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
             
             /* move to next item */
             list->list_index = (list->list_control->group_size-1);
         }
         else  /* need to scroll whole list */
         {
             /* use the static highlight functions */
             status = ListManagerStaticHighlightCirc(list_tag, event, payload, list);
         }
         break;
         
     case EV_LM_NEXT_PAGE:
#ifdef BUILD_REFRESH_LIST
         /* if we are not at the end of the list */
         if (list->list_index < (list_length-1))
         {
             /* if we are not at the bottom of the list */
             if (list->current_object != list->last_object)
             {
                 /* if we are on the first page */
                 if ((list->current_object - list->first_object) > 0)
                 {
                     /* the calculation is simple */
                     list_move = list->current_object - list->first_object;
                 }
                 else
                 {
                     /* find out how far away from the top we are */
                     for (list_move = 0; ((list->first_object + list_move) % list->list_control->group_size) != list->current_object;list_move++);
                 }
                 
                 /* now workout how far from the end of the on screen list */
                 if (list_length < list->list_control->group_size)
                 {
                     list_move = list_length - list_move - 1;
                 }
                 else
                 {
                     list_move = list->list_control->group_size - list_move - 1;
                 }
                 
                 /* send lose focus */
                 SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
                 
                 /* set to top of list */
                 if (list_length < list->list_control->group_size)
                 {
                     list->current_object += list_move;
                 }
                 else
                 {
                     list->current_object = list->last_object;
                 }
                 
                 
                 /* send gain focus */
                 SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
                 
                 /* update index */
                 list->list_index += list_move;
             }
             else
             {
                 /* lose highlight on the current object */
                 SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &lose_focus, TRUE);

                 /* move one page minus one item */
                 list->list_index += list->list_control->group_size -1;
                 
                 /* if we have pased the end of the list wrap around */
                 if(list->list_index >= (list_length-1))
                 {
                     /* wrap back into a valid item */
                     list->list_index -= list_length -1;
                 }
                 
                 /* now redraw list */
                 RefreshList(list_tag);

                 /* gain highlight on the current object */
                 SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
             }
         }
#else
         status = ERROR;
#endif                
         break;
         
     case EV_LM_PREV_PAGE:
#ifdef BUILD_REFRESH_LIST
         /* if we are not on the first item */
         if (list->list_index != 0)
         {
             /* if we are not at the top of the list */
             if (list->current_object != list->first_object)
             {
                 /* if we are on the first page */
                 if ((list->current_object - list->first_object) > 0)
                 {
                     /* the calculation is simple */
                     list_move = list->current_object - list->first_object;
                 }
                 else
                 {
                     /* find out how far away from the top we are */
                     for (list_move = 0; ((list->first_object + list_move) % list->list_control->group_size) != list->current_object;list_move++);
                 }
                 
                 /* send lose focus */
                 SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
                 
                 /* set to top of list */
                 list->current_object = list->first_object;
                 
                 /* send gain focus */
                 SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
                 
                 /* update index */
                 list->list_index -= list_move;
             }
             else
             {
                 /* lose highlight on the current object */
                 SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &lose_focus, TRUE);

                 /* if we will are less than one list away from the begining */
                 if(list->list_index < (list->list_control->group_size -1))
                 {
                     /* wrap back into a valid item */
                     list->list_index += list_length -1;
                     list->list_index -= list->list_control->group_size -1;
                 }
                 else
                 {
                     /* move one page minus one item */
                     list->list_index -= list->list_control->group_size -1;
                 }
                 
                 /* now redraw list */
                 RefreshList(list_tag);

                 /* gain highlight on the current object */
                 SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
             }
         }
#else
         status = ERROR;
#endif                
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
 static STATUS ListManagerMovingHighlight(TAG list_tag, ULONG event, void *payload, LIST *list)
 {
#ifndef BUILD_MOVING_HL_LIST
     return(ERROR);
#else
     STATUS status = OK;
     LMPL_SET_DATA set_data;
     USHORT list_length;
     USHORT list_move;
     LMPL_LOSE_FOCUS draw_lose_focus; /* Payload to tell callback function to lose focus and draw object */
     LMPL_LOSE_FOCUS lose_focus;      /* Tell callback function to lose focus but do not draw object */
     LMPL_GAIN_FOCUS draw_gain_focus; /* Tell callback function to gain focus and draw object */
     LMPL_GAIN_FOCUS gain_focus;      /* Tell callback function to gain focus but do not draw obj */
     
     draw_lose_focus.ok_draw_obj = TRUE; /* Set up payload variables used to control drawing objects */
     lose_focus.ok_draw_obj = FALSE;
     draw_gain_focus.ok_draw_obj = TRUE;
     gain_focus.ok_draw_obj = FALSE;
     
     /* list length */
     list_length = (*(list->list_control->ListLength))(list_tag);
     
     set_data.init = FALSE;
     switch(event)
     {
     case EV_LM_NEXT_ITEM:
         /* can only move if not at end of list and list is not empty */
         if((list->list_index == list_length-1) || (list_length == 0))
         {
             status = ERROR;
             break;
         }
         
         /* if not at the bottom of the screen */
         if(list->current_object != list->last_object) /* just move focus down */
         {
             /* move the highlight */
             SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
             
             /* if not at the end of the list */
             if(list->current_object != list->list_control->group_size-1)
             {
                 /* move to the next item */
                 list->current_object += 1;
             }
             else
             {
                 /* wrap around */
                 list->current_object = 0;
             }
             
             /* highlight the next object */
             SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
             
             /* update the list index */
             if(list->list_index != list_length-1)
             {
                 /* next item */
                 list->list_index++;
             }
             else
             {
                 /* wrap to the top */
                 list->list_index = 0;
             }
         }
         else  /* need to scroll whole list */
         {
             /* use the static highlight functions */
             status = ListManagerStaticHighlightCirc(list_tag, event, payload, list);
         }
         break;
         
     case EV_LM_PREV_ITEM:
         /* can only move if not at end of list and list is not empty */
         if((list->list_index == 0) || (list_length == 0))
         {
             status = ERROR;
             break;
         }
         
         /* if not at the top of the list */
         if(list->current_object != list->first_object)
         {
             /* send lose focus */
             SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
             
             /* if not at the start of the list */
             if(list->current_object != 0)
             {
                 /* move object in list */
                 list->current_object -= 1;
             }
             else
             {
                 /* wrap around */
                 list->current_object = list->list_control->group_size-1;
             }
             
             /* send gain focus */
             SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
             
             /* update list fields */
             if(list->list_index)
             {
                 /* move to next item */
                 list->list_index--;
             }
             else
             {
                 /* wrap to top */
                 list->list_index = list_length-1;
             }
         }
         else  /* need to scroll whole list */
         {
             /* use the static highlight functions */
             status = ListManagerStaticHighlightCirc(list_tag, event, payload, list);
         }
         break;
         
     case EV_LM_NEXT_PAGE:
#ifdef BUILD_REFRESH_LIST
         /* if we are not at the end of the list */
         if (list->list_index < (list_length-1))
         {
             /* if we are not at the bottom of the list */
             if (list->current_object != list->last_object)
             {
                 /* if we are on the first page */
                 if ((list->current_object - list->first_object) > 0)
                 {
                     /* the calculation is simple */
                     list_move = list->current_object - list->first_object;
                 }
                 else
                 {
                     /* find out how far away from the top we are */
                     for (list_move = 0; ((list->first_object + list_move) % list->list_control->group_size) != list->current_object;list_move++);
                 }
                 
                 /* now workout how far from the end of the on screen list */
                 if (list_length < list->list_control->group_size)
                 {
                     list_move = list_length - list_move - 1;
                 }
                 else
                 {
                     list_move = list->list_control->group_size - list_move - 1;
                 }
                 
                 /* send lose focus */
                 SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
                 
                 /* set to top of list */
                 if (list_length < list->list_control->group_size)
                 {
                     list->current_object += list_move;
                 }
                 else
                 {
                     list->current_object = list->last_object;
                 }
                 
                 
                 /* send gain focus */
                 SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
                 
                 /* update index */
                 list->list_index += list_move;
             }
             else if ((list_length - list->list_index) < list->list_control->group_size)
             {
                 /* lose highlight on the current object */
                 SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &lose_focus, TRUE);

                 /* set to the end of the list */
                 list->list_index = list_length - 1;
                 
                 /* now redraw list */
                 RefreshList(list_tag);

                 /* gain highlight on the current object */
                 SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
             }
             else
             {
                 /* lose highlight on the current object */
                 SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &lose_focus, TRUE);

                 /* move one page minus one item */
                 list->list_index += list->list_control->group_size -1;
                 
                 /* now redraw list */
                 RefreshList(list_tag);

                 /* gain highlight on the current object */
                 SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
             }
         }
#else
         status = ERROR;
#endif                
         break;
         
     case EV_LM_PREV_PAGE:
#ifdef BUILD_REFRESH_LIST
         /* if we are not on the first item */
         if (list->list_index != 0)
         {
             /* if we are not at the top of the list */
             if (list->current_object != list->first_object)
             {
                 /* if we are on the first page */
                 if ((list->current_object - list->first_object) > 0)
                 {
                     /* the calculation is simple */
                     list_move = list->current_object - list->first_object;
                 }
                 else
                 {
                     /* find out how far away from the top we are */
                     for (list_move = 0; ((list->first_object + list_move) % list->list_control->group_size) != list->current_object;list_move++);
                 }
                 
                 /* send lose focus */
                 SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &draw_lose_focus, TRUE);
                 
                 /* set to top of list */
                 list->current_object = list->first_object;
                 
                 /* send gain focus */
                 SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
                 
                 /* update index */
                 list->list_index -= list_move;
             }
             else if (list->list_index < list->list_control->group_size)
             {
                 /* lose highlight on the current object */
                 SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &lose_focus, TRUE);

                 /* go to the fist item in the list */
                 list->list_index = 0;
                 
                 /* now redraw list */
                 RefreshList(list_tag);

                 /* gain highlight on the current object */
                 SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
             }
             else
             {
                 /* lose highlight on the current object */
                 SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_LOSE_FOCUS, &lose_focus, TRUE);

                 /* move one page minus one item */
                 list->list_index -= list->list_control->group_size -1;

                 /* now redraw list */
                 RefreshList(list_tag);

                 /* gain highlight on the current object */
                 SendListObjEvent(list->list_control->obj_group[list->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);
             }
         }
#else
         status = ERROR;
#endif                
         break;
         
     default:
         status = LM_NOT_HANDLED;
         break;
    }
    return(status);
#endif
}

static STATUS ValidateFunctionPointer(STATUS (*Callback)(TAG obj, ULONG msg, void *payload))
{
    if(!Callback)
    {
        return(ERROR);
    }
    return(OK);
}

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
    LIST *list = list_tag;

    *obj = list->list_control->obj_group[list->current_object];
    return(OK);
}

/***********************************************************************************************
 *
 * Function Name:   APIGetListPos
 * Description:     
 *                  
 *                  
 *
 * Parameters:
 *      list_tag    : 
 *      pos         : 
 *
 * Changes:
 *      
 * Returns:
 *      status      : ERROR, OK
 *
 **********************************************************************************************/
STATUS APIGetListPos(TAG list_tag, USHORT *pos)
{
    LIST *list = list_tag;

    *pos = list->list_index;
    return(OK);
}

/***********************************************************************************************
 *
 * Function Name:   APISetListPos
 * Description:     
 *                  
 *                  
 *
 * Parameters:
 *      list_tag    : 
 *      pos         : 
 *
 * Changes:
 *      
 * Returns:
 *      status      : ERROR, OK
 *
 **********************************************************************************************/
STATUS APISetListPos(TAG list_tag, USHORT pos)
{
    /* this is non trivial !! */
    return(ERROR);
}

/***********************************************************************************************
 *
 * Function Name:   APIDeleteList
 * Description:     
 *                  
 *                  
 *
 * Parameters:
 *      list_tag    : 
 *
 * Changes:
 *      
 * Returns:
 *      status      : ERROR, OK
 *
 **********************************************************************************************/
STATUS APIDeleteList(TAG list_tag)
{
    LGFreeObject(list_tag);
    return OK;
}

/***********************************************************************************************
 *
 * Function Name:   LMMoveObjectRel
 * Description:     Gets the screen position of the supplied object. If 'copy_pixels' flag
 *                  is set then the objects tag and size are obtained and OSD_CopyOSDBlock is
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

    do
    {
        APIGetOSDObjectPos(obj, &x, &y);

        if(copy_pixels)
        {
            APIGetOSDObjectArea(obj, &area_tag);
            APIGetOSDObjectSize(obj, &h, &w);
            APICopyPixels(area_tag, x, y, w, h, area_tag, (USHORT)(x+dx), (USHORT)(y+dy));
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
/***********************************************************************************************
 *
 * Function Name:   APIRefreshList
 * Description:     
 *                  
 *                  
 *
 * Parameters:
 *      list_tag    : 
 *
 * Changes:
 *      
 * Returns:
 *      status      : ERROR, OK
 *
 **********************************************************************************************/
STATUS APIRefreshList(TAG list_tag)
{
    STATUS status = ERROR;

    /* lose highlight on the current object */
/*    SendListObjEvent(list_tag->list_control->obj_group[list_tag->current_object], LMMSG_LOSE_FOCUS, &lose_focus, TRUE);*/

    status = RefreshList(list_tag);

    /* gain highlight on the current object */
/*    SendListObjEvent(list_tag->list_control->obj_group[list_tag->current_object], LMMSG_GAIN_FOCUS, &draw_gain_focus, TRUE);*/

    return (status);
}

/***********************************************************************************************
 *
 * Function Name:   RefreshList
 * Description:     
 *                  
 *                  
 *
 * Parameters:
 *      list_tag    : 
 *
 * Changes:
 *      
 * Returns:
 *      status      : ERROR, OK
 *
 **********************************************************************************************/
static STATUS RefreshList(TAG list_tag)
{
    LIST *list = list_tag;
    STATUS status = ERROR;

    switch(list->list_control->list_algorithm)
    {
        case LST_ALG_STATIC_HIGHLIGHT: /* can have blank lines */
            status = RefreshStaticHighlight(list_tag, list);
            break;

        case LST_ALG_STATIC_HIGHLIGHT_CIRC: /* no blank lines but wraps around */
            status = RefreshStaticHighlightCirc(list_tag, list);
            break;

        case LST_ALG_MOVING_EDGE_FIRST:  /* no blank lines and no wrap around */
        case LST_ALG_MOVING_FROM_MIDDLE:
            status = RefreshMovingHighlight(list_tag, list);
            break;

        case LST_ALG_MOVING_HIGHLIGHT_CIRC:
            /* we will use the static highlight for the time being */
            status = RefreshStaticHighlightCirc(list_tag, list);
            break;
            
        default:
            break;
    }
    return(status);
}

/***********************************************************************************************
 *
 * Function Name:   RefreshStaticHighlight
 * Description:     
 *                  
 *                  
 *
 * Parameters:
 *      list_tag    : 
 *      list        : 
 *
 * Changes:
 *      
 * Returns:
 *      status      : ERROR, OK
 *
 **********************************************************************************************/
static STATUS RefreshStaticHighlight(TAG list_tag, LIST *list)
{
    const LIST_CONTROL *list_control;
    USHORT obj;
    USHORT index;
    USHORT null_objects;
    USHORT object_counter;
    USHORT list_length;
    LMPL_SET_DATA set_data;

    list_control  = list->list_control;

    list_length = (*(list_control->ListLength))(list_tag);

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
            obj = list_control->group_size-1;
        }
    }
    set_data.list_index = SET_DATA_NULL;
    for(object_counter = 0; object_counter < null_objects; object_counter++)
    {
        SendListObjEvent(list_control->obj_group[obj], LMMSG_SET_DATA, &set_data, TRUE);
        if(obj != list_control->group_size-1)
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
        SendListObjEvent(list_control->obj_group[obj], LMMSG_SET_DATA, &set_data, TRUE);
        if(index == list_length-1)
        {
            obj++;
            index++;
            break;
        }
        else
        {
            index++;
        }
        if(obj != list_control->group_size-1)
        {
            obj++;
        }
        else
        {
            obj = 0;
        }
    } /* can finished because end of active list members or actually reached end of objects */
    if (obj != list->last_object)
    {
        set_data.list_index = SET_DATA_NULL;
        while(obj != list->last_object)  /* write bank items at end of list */
        {
            SendListObjEvent(list_control->obj_group[obj], LMMSG_SET_DATA, &set_data, TRUE);
            if(obj != list_control->group_size-1)
            {
                obj++;
            }
            else
            {
                obj = 0;
            }
        }
    }
    else
    {
        set_data.list_index = index;
    }
    /* actually send to last object */
    SendListObjEvent(list_control->obj_group[obj], LMMSG_SET_DATA, &set_data, TRUE);
    return(OK);
}

/***********************************************************************************************
 *
 * Function Name:   RefreshStaticHighlightCirc
 * Description:     
 *                  
 *                  
 *
 * Parameters:
 *      list_tag    : 
 *      list        : 
 *
 * Changes:
 *      
 * Returns:
 *      status      : ERROR, OK
 *
 **********************************************************************************************/
static STATUS RefreshStaticHighlightCirc(TAG list_tag, LIST *list)
{
    const LIST_CONTROL *list_control;
    USHORT obj;
    USHORT index;
    USHORT list_length;
    LMPL_SET_DATA set_data;

    list_control  = list->list_control;

    set_data.init = FALSE;
    list_length = (*(list_control->ListLength))(list_tag);

    obj = list->current_object;
    index = list->list_index;

    if(index > list_length-1)
    {
        index = 0;
    }

    while(obj != list->first_object) /* get back to the first object and its index */
    {
        if(index == 0)
        {
            index = list_length-1;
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
            obj = list_control->group_size-1;
        }
    }
    while(obj != list->last_object)
    {
        set_data.list_index = index;
        SendListObjEvent(list_control->obj_group[obj], LMMSG_SET_DATA, &set_data, TRUE);
        if(index >= list_length-1)
        {
            index = 0;
        }
        else
        {
            index++;
        }
        if(obj != list_control->group_size-1)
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
    SendListObjEvent(list_control->obj_group[obj], LMMSG_SET_DATA, &set_data, TRUE);
    return(OK);

}

/***********************************************************************************************
 *
 * Function Name:   RefreshMovingHighlight
 * Description:     
 *                  
 *                  
 *
 * Parameters:
 *      list_tag    : 
 *      list        : 
 *
 * Changes:
 *      
 * Returns:
 *      status      : ERROR, OK
 *
 **********************************************************************************************/
static STATUS RefreshMovingHighlight(TAG list_tag, LIST *list)
{
    const LIST_CONTROL *list_control;
    USHORT obj;
    USHORT index;
    LMPL_SET_DATA set_data;

    list_control  = list->list_control;

    set_data.init = FALSE;

    obj = list->current_object;
    index = list->list_index;

    while(obj != list->first_object) /* get back to the first object and its index */
    {
        index--;
        if(obj != 0)
        {
            obj--;
        }
        else
        {
            obj = list_control->group_size-1;
        }
    }
    while(obj != list->last_object)
    {
        set_data.list_index = index;
        SendListObjEvent(list_control->obj_group[obj], LMMSG_SET_DATA, &set_data, TRUE);
        index++;
        if(obj != list_control->group_size-1)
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
    SendListObjEvent(list_control->obj_group[obj], LMMSG_SET_DATA, &set_data, TRUE);
    return(OK);
}
#endif  /* API Refresh List */

