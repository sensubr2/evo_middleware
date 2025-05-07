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
*  $Revision:   1.1  $$Author:   GIBBSP  $$Date:   Jun 08 1999 15:42:54  $
*
******************************************************************************/

#include "type.h" 
#include "apitype.h"
#include "apigui.h"

#include "guicfg.h"
#include "osdobj.h"
#include "guipool.h"
#include "gui.h"

#include "scrnman.h"

/* Local Fucntion Prototypes */
STATUS CreateScaleObject(const void *obj, TAG *tag);
STATUS DrawScaleObj(TAG obj, enum DR_OPT option);
STATUS DeleteScaleObj(TAG obj);

typedef struct
{
    OSDOBJ_STRUCT
    UBYTE colour1;
    UBYTE colour2;
    enum LIN_SCL pattern;   /* dermines the direction and paterm of the scale */
    USHORT period;
    USHORT act_mark_wid;
    USHORT inact_mark_wid;
    SHORT scale;           /* no of pixels of the scale */
} OSDOBJSCALE;


const OSDOBJCLASS scale_obj_class = { CreateScaleObject, DrawScaleObj, DeleteScaleObj };

/* Create Scale Object                                                                */
/* This simple calls the object creation routine, there are no more parameters to add.  */
/* Prototype                                                                            */
/* STATUS CreateScaleObject(void *obj, TAG *tag)                                      */
/* Parameters                                                                           */
/* · obj                                                                                */
/* · tag                                                                                */
/* Return                                                                               */
/* · OK                                                                                 */
/* · ILLEGAL_PARAMETER                                                                  */
/* · OUT_OF_MEMORY                                                                      */
STATUS CreateScaleObject(const void *obj, TAG *tag)
{
    STATUS status;
    OSDOBJSCALE *scale_obj;

    if ((status = CreateObject(obj, tag, sizeof(OSDOBJSCALE))) != OK)
    {
        return(status);
    }
    if ((scale_obj = LocateTagMemory(*tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    scale_obj->colour1 = ((OSDOBJSCALE_C*)obj)->colour1;
    scale_obj->colour2 = ((OSDOBJSCALE_C*)obj)->colour2;
    scale_obj->pattern = ((OSDOBJSCALE_C*)obj)->pattern;
    scale_obj->period = ((OSDOBJSCALE_C*)obj)->period;
    scale_obj->act_mark_wid = ((OSDOBJSCALE_C*)obj)->act_mark_wid;
    scale_obj->inact_mark_wid = ((OSDOBJSCALE_C*)obj)->inact_mark_wid;
    scale_obj->scale = 0;
    
    
    /* Ensure mark widths are within object width and period */
    if((scale_obj->period > scale_obj->width)||
       (scale_obj->act_mark_wid > scale_obj->period)||
       (scale_obj->inact_mark_wid > scale_obj->period)||
       (scale_obj->act_mark_wid == 0)||
       (scale_obj->inact_mark_wid == 0)||
       (scale_obj->period == 0))
    {                 
        /* Illegal parameters */
        DeleteScaleObj(*tag); 
        return(ERROR);
    }                 

    scale_obj->class = &scale_obj_class;
    return(OK);
}

/* Draw                                                                                 */
/* Prototype                                                                            */
/* STATUS DrawScaleObj(TAG obj);                                                        */
/* Parameters                                                                           */
/* · obj                                                                                */
/* Return                                                                               */
/* · OK                                                                                 */
STATUS DrawScaleObj(TAG tag, enum DR_OPT option)
{
    OSDOBJSCALE *o;
    BPP area_bpp;

    if((o = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    if((option == DR_BG_ONLY) || (option == DR_ALL))
    {
        DrawBorderObj((OSDOBJ*)o);
    }

    /* draw the scale part */
    if((option == DR_FG_ONLY) || (option == DR_ALL))
    {

        if(GetAreaBitsPerPixel(o->area, &area_bpp)) return(ERROR);

        if(area_bpp == BPP2)
        {
            DrawScale4Colour((OSDOBJ*)o, o->colour1, o->colour2, o->pattern, o->period, o->act_mark_wid, o->inact_mark_wid, o->scale);
        }
        else if(area_bpp == BPP4)
        {
            DrawScale16Colour((OSDOBJ*)o, o->colour1, o->colour2, o->pattern, o->period, o->act_mark_wid, o->inact_mark_wid, o->scale);
        }
#ifdef TWOFIVESIX_COLOURS_USED
        else if(area_bpp == BPP8)
        {
            DrawScale256Colour((OSDOBJ*)o, o->colour1, o->colour2, o->pattern, o->period, o->act_mark_wid, o->inact_mark_wid, o->scale);
        }
#endif
        else
        {
            return(ERROR);
        }
    }
    return(OK);
}

/* Delete                                                                              */
/* Calls support routine to delete an object                                           */
/* Prototype                                                                           */
/* STATUS DeleteScaleObj(TAG obj);                                                     */
/* Parameters                                                                          */
/* · obj                                                                               */
/* Return                                                                              */
/* · OK                                                                                */
STATUS DeleteScaleObj(TAG tag)
{
    return(FreeTagMemory(tag));
}

STATUS APISetScale(TAG tag, USHORT scale)
{
    USHORT type;
    OSDOBJSCALE *scale_obj;

    if(GetObjectType(tag, &type)) return(ERROR);

    if(type != OSDOBJ_TYPE_LINEAR_SCALE) return(ERROR);

    if((scale_obj = LocateTagMemory(tag, OBJECT)) == NULL) return(ERROR);

    scale_obj->scale = scale;
    return(OK);
}

STATUS APISetScalePercent(TAG tag, USHORT scale_percent)
{
    USHORT type;
    OSDOBJSCALE *scale_obj;

    if(GetObjectType(tag, &type)) return(ERROR);

    if(type != OSDOBJ_TYPE_LINEAR_SCALE) return(ERROR);

    if((scale_obj = LocateTagMemory(tag, OBJECT)) == NULL) return(ERROR);

    if ((scale_obj->pattern == LIN_SCL_V_SCROLL) || (scale_obj->pattern == LIN_SCL_V_PROG))
    {
      scale_obj->scale = (SHORT) (((ULONG)scale_percent * (ULONG)(scale_obj->height - (2*scale_obj->format->border_width))) / 100L);
    }
    else  /* A Horizontal bar is displayed */
    {
      scale_obj->scale = (SHORT) (((ULONG)scale_percent * (ULONG)(scale_obj->width - (2*scale_obj->format->border_width))) / 100L);
    }
    return(OK);
}

STATUS APIGetScale(TAG tag, USHORT *scale)
{
    USHORT type;
    OSDOBJSCALE *scale_obj;

    if(GetObjectType(tag, &type)) return(ERROR);

    if(type != OSDOBJ_TYPE_LINEAR_SCALE) return(ERROR);

    if((scale_obj = LocateTagMemory(tag, OBJECT)) == NULL) return(ERROR);

    *scale = scale_obj->scale;
    return(OK);
}
