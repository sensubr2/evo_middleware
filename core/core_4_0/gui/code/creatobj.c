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
*  $Revision:   1.1  $$Author:   TAYLORST  $$Date:   Jun 06 2000 11:55:08  $
*
******************************************************************************/

#include "type.h" 
#include "apitype.h"
#include "apigui.h"
#include "guicfg.h"
#include "guipool.h"
#include "osdobj.h"

#include "gui.h"

/* local global data */
struct type_to_class
{
    USHORT object_type;
    const OSDOBJCLASS *class;
};

static const struct type_to_class classes[] = {
    OSDOBJ_TYPE_GENERIC,            &generic_obj_class,
#ifdef OLD_FONT_DEF_USED
    OSDOBJ_TYPE_LANG_TEXT,          &lang_text_obj_class,
    OSDOBJ_TYPE_LANG_TEXT_LIST,     &list_lang_text_obj_class,
    OSDOBJ_TYPE_STRING,             &string_obj_class,
    OSDOBJ_TYPE_STRING_LIST,        &list_string_obj_class,
#endif
    OSDOBJ_TYPE_LANG_FONT,          &lang_font_obj_class,
    OSDOBJ_TYPE_LANG_FONT_LIST,     &list_lang_font_obj_class,
    OSDOBJ_TYPE_STRING_FONT,        &string_font_obj_class,
    OSDOBJ_TYPE_STRING_FONT_LIST,   &list_string_font_obj_class,
    OSDOBJ_TYPE_DIR_BITMAP,         &dir_bitmap_obj_class,
    OSDOBJ_TYPE_INDIR_BITMAP,       &indir_bitmap_obj_class,
    OSDOBJ_TYPE_DIR_BITMAP_LIST,    &list_dir_bitmap_obj_class,
    OSDOBJ_TYPE_INDIR_BITMAP_LIST,  &list_indir_bitmap_obj_class,
    OSDOBJ_TYPE_LINEAR_SCALE,       &scale_obj_class,
    OSDOBJ_TYPE_CHECK_BOX,          &check_box_obj_class,
    OSDOBJ_TYPE_CHECK_BOX_LIST,     &list_check_box_obj_class,
    };


/* API Functions */

/* API Create OSD Object                                                                        */
/* Determine object type from first field of structure passed in.                               */
/* The class table is searched to find the correct create function for the object type          */
/* Prototype                                                                                    */
/* STATUS APICreateObject(void *obj, TAG *tag);                                                 */
/* Parameters                                                                                   */
/* · obj : the object data to be used for creation                                              */
/* · tag : the TAG of the created object                                                        */
/* Return                                                                                       */
/* · OK                                                                                         */
/*· ILLEGAL_OBJECT_TYPE                                                                         */
/*· ILLEGAL_PARAMETER                                                                           */
/*· NOT_ENOUGH_MEMORY                                                                           */
STATUS APICreateObject(const void *obj, TAG *tag)
{
    /*struct type_to_class *type;*/
    USHORT obj_type;
    USHORT i;

    obj_type = ((OSDOBJ_C*)obj)->object_type;

    for(i=0 ;i<sizeof(classes)/sizeof(classes[0]); i++)
    {
        if(classes[i].object_type == obj_type)
        {
            return( (*(classes[i].class)->Create)(obj, tag) );
        }
    }
    /* not found object type */
    *tag = NULL;
    return(ERROR);
}

/* API Delete Object List                                                                       */
/* Delete all objects in turn and clear area’s first object reference.                          */




/* API Delete Object                                                                            */
/* This calls the class function for the supplied object TAG                                    */
/* Prototype                                                                                    */
/* STATUS APIDeleteObject(TAG tag);                                                                */
/* Parameters                                                                                   */
/* · tag                                                                                        */
/* Return                                                                                       */
/* · OK                                                                                         */
STATUS APIDeleteObject(TAG tag)
{
    OSDOBJ *obj;

    if ((obj = LocateTagMemory(tag, OBJECT)) != NULL)
    {
        return((*(obj->class->Delete))(tag));
    }
    else
    {
        return(ERROR);
    }
}

/* Local Functions */

/* Create Object                                                                                */
/* This function will take the create structure for any object type,                            */
/*  allocate a TAGged memory block and fill-in all the basic object parameters                  */
/*  (type, x, y co-ordinates and object_format).                                         */
/* The caller is responsible for object specific parameters.                                    */
/* Will range check x,y parameters and set area_tag and next to zero.                           */
/* Prototype                                                                                    */
/* STATUS CreateObject(void *obj, TAG *tag);                                                     */
/* Parameters                                                                                   */
/* · obj                                                                                        */
/* · tag : space for the returned tag.                                                          */
/* Return                                                                                       */
/* · OK                                                                                         */
/* · ILLEGAL_PARAMETER                                                                          */
/* · OUT_OF_MEMORY                                                                              */
STATUS CreateObject(const void *obj_c, TAG *tag, USHORT obj_size)
{        

    OSDOBJ *obj;

    if((*tag = GetTagMemoryBlock(osdobj_pool, obj_size, OBJECT)) == NULL)
    {
        return(ERROR);
    }
    if((obj = LocateTagMemory(*tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    /* fill-in */
    obj->object_type = ((OSDOBJ_C*)obj_c)->object_type;
    obj->x = ((OSDOBJ_C*)obj_c)->x;
    obj->y = ((OSDOBJ_C*)obj_c)->y;
    obj->width = ((OSDOBJ_C*)obj_c)->width;
    obj->height = ((OSDOBJ_C*)obj_c)->height;
    obj->format = ((OSDOBJ_C*)obj_c)->format;          
    obj->next = NULL;
    obj->area = NULL;  

#ifdef VALIDATE_INPUT    
    /* Check that parameters fit on screen */
    if(((obj->x+obj->width) > SCREEN_WIDTH)||
       ((obj->y+obj->height) > SCREEN_HEIGHT))
    {
        FreeTagMemory(*tag);
        return(ERROR);
    }

    /* Check border is not too wide */
    if(((USHORT)(obj->format->border_width*2) > obj->width)||
       ((USHORT)(obj->format->border_width*2) > obj->height))
    {
        FreeTagMemory(*tag);
        return(ERROR);
    }
#endif          
    return(OK);

}

/* Delete Object                                                                                */
/* Frees the memory associated with an object.                                                  */
/* Prototype                                                                                    */
/* STATUS DeleteObject(TAG obj);                                                                */
/* Parameters                                                                                   */
/* · obj                                                                                        */
/* Return                                                                                       */
/* · OK                                                                                         */
STATUS DeleteObject(TAG obj)
{
    return(OK);
}
