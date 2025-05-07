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
*  $Revision:   1.3  $$Author:   muralis  $$Date:   Sep 23 2004 10:16:14  $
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


/* Set OSD Object ‘Next’ Tag                                                                    */
/* Sets the ‘next’ object relative to the one supplied.                                         */
/* Prototype:                                                                                   */
/* STATUS APISetOSDObjectNext(TAG obj_tag, TAG next_obj_tag);                                   */
/* Parameters:                                                                                  */
/* · obj_tag                                                                                    */
/* · next_obj_tag                                                                               */
/* Return:                                                                                      */
/* · OK                                                                                         */
STATUS APISetOSDObjectNext(TAG obj_tag, TAG next_obj_tag)
{
    OSDOBJ *obj;
    
    /* Validate the existance of the next object */              
    if ((obj = LocateTagMemory(next_obj_tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }                                              
    
    /* Retrieve object and set 'next' field */
    if((obj = LocateTagMemory(obj_tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    obj->next = next_obj_tag;
    return(OK);
}

/* Set OSD Object Area Tag                                                                      */
/* Sets the TAG of the area this object is based on.                                            */
/* Prototype:                                                                                   */
/* STATUS APISetOSDObjectArea(TAG obj_tag, TAG area_tag);                                       */
/* Parameters:                                                                                  */
/* · obj_tag                                                                                    */
/* · area_tag                                                                                   */
/* Return:                                                                                      */
/* · OK                                                                                         */
STATUS APISetOSDObjectArea(TAG obj_tag, TAG area_tag)
{
    OSDOBJ *obj;
    USHORT width;
    USHORT height;
    STATUS status;

    
    if((obj = LocateTagMemory(obj_tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    /* Ensure object will fit in to this area */
    status = GetAreaSize(area_tag, &width, &height );
                     
    if((status == OK)&&
       ((obj->x + obj->width) <= width)&&
       ((obj->y + obj->height) <= height))
    {
        /* area is large enough */
        obj->area = area_tag;
    }
    else
    {
        status = ERROR;
    }
    
    return(status);
}

/* Set OSD Object Position                                                                      */
/* Sets the position of the supplied object.                                                    */
/* Prototype:                                                                                   */
/* STATUS APISetOSDObjectPos(TAG obj_tag, USHORT x, USHORT y);                                  */
/* Parameters:                                                                                  */
/* · obj_tag                                                                                    */
/* · x :- the horizontal position of this object relative to its area in pixels.                */
/* · y :- the vertical position of this object relative to its area in lines.                   */
/* Return:                                                                                      */
STATUS APISetOSDObjectPos(TAG obj_tag, USHORT x, USHORT y)
{
    OSDOBJ *obj; 
    STATUS status;
    USHORT width,height;
    
    status = OK;

    if((obj = LocateTagMemory(obj_tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }
                                              
    /* If object has an area then ensure it still fits */
    if(obj->area)
    {
        status = GetAreaSize(obj->area, &width, &height);
        if(status == OK)
        {
            if(((x + obj->width) > width)||     
               ((y + obj->height) > height))
            {        
                status = ERROR;
            }
        }
    }   
    else
    {
        /* No area so validate co-ordinates against screen size */
        if(((x + obj->width) > SCREEN_WIDTH)||
           ((y + obj->height) > SCREEN_HEIGHT))
        {
            status = ERROR;
        }
    }
        
    if(status == OK)
    {
        obj->x = x;
        obj->y = y;
    }
    
    return(status);
}

/* Set OSD Object Size                                                                          */
/* Sets the size of the supplied object.                                                        */
/* Prototype:                                                                                   */
/* STATUS APISetOSDObjectSize(TAG obj_tag, USHORT height, USHORT width);                        */
/* Parameters:                                                                                  */
/* · obj_tag                                                                                    */
/* · height :- the height of the object in lines.                                               */
/* · width :- the width of the object in pixels                                                 */
/* Return:                                                                                      */
/* · OK                                                                                         */
STATUS APISetOSDObjectSize(TAG obj_tag, USHORT height, USHORT width)
{
    OSDOBJ *obj;   
    STATUS  status;
    USHORT  area_width;
    USHORT  area_height;
    
    status=OK;

    if((obj = LocateTagMemory(obj_tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    /* If object has an area then ensure it still fits */
    if(obj->area)
    {
        status = GetAreaSize(obj->area, &area_width, &area_height);
        if(status == OK)
        {
            if(((obj->x + width) > area_width)||        
               ((obj->y + height) > area_height))
            {
                status = ERROR;
            }
        }
    }   
    else
    {
        /* No area so validate co-ordinates against screen size */
        if(((obj->x + width) > SCREEN_WIDTH)||
           ((obj->y + height) > SCREEN_HEIGHT))
        {
            status = ERROR;
        }
    }
        
    if(status == OK)
    {
        obj->width = width;
        obj->height = height;
    }
    
    return(status);
}


/* Set OSD Object Border Parameters                                                             */
/* Sets the parameters describing the border of the supplied object                             */
/* Prototype:                                                                                   */
/* STATUS APISetOSDObjectFormat(TAG obj_tag, OSDOBJFORMAT *format);                             */
/* Parameters:                                                                                  */
/* · obj_tag                                                                                    */
/* · border :- the border style of this object                                                  */
/* · colour1 :- the first colour number associated with this object                             */
/* · colour2 :- the second colour number associated with this object                            */
/* Return:                                                                                      */
/* · OK                                                                                         */
STATUS APISetOSDObjectFormat(TAG obj_tag, const OSDOBJFORMAT *format)
{
    OSDOBJ *obj;

    if((obj = LocateTagMemory(obj_tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    obj->format = format;
    return(OK);

}

/* Get OSD Object ‘Next’ Tag                                                                    */
/* Extracts the ‘next’ object relative to the one supplied.                                     */
/* Prototype:                                                                                   */
/* STATUS APIGetOSDObjectNext(TAG obj_tag, TAG *next_obj_tag);                                  */
/* Parameters:                                                                                  */
/* · obj_tag                                                                                    */
/* · next_obj_tag                                                                               */
/* Return:                                                                                      */
/* · OK                                                                                         */
/* · NO_NEXT_OBJECT                                                                             */
STATUS APIGetOSDObjectNext(TAG obj_tag, TAG *next_obj_tag)
{
    OSDOBJ *obj;

    if((obj = LocateTagMemory(obj_tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    *next_obj_tag = obj->next;
    return(OK);
}

/* Get OSD Object Area Tag                                                                      */
/* Extracts the TAG of the area this object is based on.                                        */
/* Prototype:                                                                                   */
/* STATUS APIGetOSDObjectArea(TAG obj_tag, TAG *area_tag);                                      */
/* Parameters:                                                                                  */
/* · obj_tag                                                                                    */
/* · area_tag                                                                                   */
/* Return:                                                                                      */
/* · OK                                                                                         */
STATUS APIGetOSDObjectArea(TAG obj_tag, TAG *area_tag)
{
    OSDOBJ *obj;

    if((obj = LocateTagMemory(obj_tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    *area_tag = obj->area;
    return(OK);
}

/* Get OSD Object Position                                                                      */
/* Extracts the position of the supplied object.                                                */
/* Prototype:                                                                                   */
/* STATUS APIGetOSDObjectPos(TAG obj_tag, USHORT *x, USHORT *y);                                */
/* Parameters:                                                                                  */
/* · obj_tag                                                                                    */
/* · x :- the horizontal position of this object relative to its area in pixels.                */
/* · y :- the vertical position of this object relative to its area in lines.                   */
/* Return:                                                                                      */
STATUS APIGetOSDObjectPos(TAG obj_tag, USHORT *x, USHORT *y)
{
    OSDOBJ *obj;

    if((obj = LocateTagMemory(obj_tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    *x = obj->x;
    *y = obj->y;
    return(OK);
}

/* Get OSD Object Size                                                                          */
/* Extracts the size of the supplied object.                                                    */
/* Prototype:                                                                                   */
/* STATUS APIGetOSDObjectSize(TAG obj_tag, USHORT *height, USHORT *width);                      */
/* Parameters:                                                                                  */
/* · obj_tag                                                                                    */
/* · height :- the height of the object in lines.                                               */
/* · width :- the width of the object in pixels                                                 */
/* Return:                                                                                      */
/* · OK                                                                                         */
STATUS APIGetOSDObjectSize(TAG obj_tag, USHORT *height, USHORT *width)
{
    OSDOBJ *obj;

    if((obj = LocateTagMemory(obj_tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    *width = obj->width;
    *height = obj->height;
    return(OK);
}


/* Get OSD Object Border Parameters                                                             */
/* Extracts the parameters describing the border of the supplied object                         */
/* Prototype:                                                                                   */
/* STATUS APIGetOSDObjectFormat(TAG obj_tag, OSDOBJFORMAT **format);                            */
/* Parameters:                                                                                  */
/* · obj_tag                                                                                    */
/* · border :- the border style of this object                                                  */
/* · c1 :- the first colour number associated with this object                                  */
/* · c2 :- the second colour number associated with this object                                 */
/* Return:                                                                                      */
/* · OK                                                                                         */
STATUS APIGetOSDObjectFormat(TAG obj_tag, const OSDOBJFORMAT **format)
{
    OSDOBJ *obj;

    if((obj = LocateTagMemory(obj_tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    *format = obj->format;
    return(OK);
}

STATUS APIGetOSDObjectType(TAG obj_tag, USHORT *type)
{
    return(GetObjectType(obj_tag, type));
}

/* local functions */
STATUS GetObjectType(TAG tag, USHORT *type)
{
    OSDOBJ *obj;

    if((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    *type = obj->object_type;
    return(OK);
}


STATUS ValidateFunctionPointer(STATUS (*Callback)(TAG obj, ULONG msg, void *payload))
{
    if(!Callback)
    {
        return(ERROR);
    }
    return(OK);
}
