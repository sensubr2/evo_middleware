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
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   TAYLORST  $$Date:   Jun 06 2000 11:55:08  $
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

static STATUS CreateCheckBoxObject(const void *obj, TAG *tag);
static STATUS CreateListCheckBoxObject(const void *obj, TAG *tag);
static STATUS DrawCheckBoxObj(TAG obj, enum DR_OPT option);
static STATUS DeleteCheckBoxObj(TAG obj);
static STATUS DeleteListCheckBoxObj(TAG obj);

typedef struct
{
    OSDOBJ_STRUCT
    BOOLEAN set_state;
    USHORT x_offset, y_offset;
    enum SF scale;
    const BITMAP *bm_set;
    const BITMAP *bm_clear;
    const UBYTE *cm_set;
    const UBYTE *cm_clear;
} OSDOBJCHECKBOX;


const OSDOBJCLASS check_box_obj_class = { CreateCheckBoxObject, DrawCheckBoxObj, DeleteCheckBoxObj };
const OSDOBJCLASS list_check_box_obj_class = { CreateListCheckBoxObject, DrawCheckBoxObj, DeleteListCheckBoxObj };

/* Create CheckBox Object                                                                */
/* This simple calls the object creation routine, there are no more parameters to add.  */
/* Prototype                                                                            */
/* STATUS CreateCheckBoxObject(void *obj, TAG *tag)                                      */
/* Parameters                                                                           */
/* · obj                                                                                */
/* · tag                                                                                */
/* Return                                                                               */
/* · OK                                                                                 */
/* · ILLEGAL_PARAMETER                                                                  */
/* · OUT_OF_MEMORY                                                                      */
static STATUS CreateCheckBoxObject(const void *obj, TAG *tag)
{
    STATUS status;
    OSDOBJCHECKBOX *check_box_obj;

    if ((status = CreateObject(obj, tag, sizeof(OSDOBJCHECKBOX))) != OK)
    {
        return(status);
    }
    if((check_box_obj = LocateTagMemory(*tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    check_box_obj->x_offset = ((OSDOBJCHECKBOX_C*)obj)->x_offset;
    check_box_obj->y_offset = ((OSDOBJCHECKBOX_C*)obj)->y_offset;

    if((check_box_obj->x_offset > check_box_obj->width)||
       (check_box_obj->y_offset > check_box_obj->height))
    {                 
        /* Offsets to large for object */
        DeleteCheckBoxObj(*tag); 
        return(ERROR);
    }                 
      
    check_box_obj->bm_set = ((OSDOBJCHECKBOX_C*)obj)->bm_set;
    check_box_obj->bm_clear = ((OSDOBJCHECKBOX_C*)obj)->bm_clear;
    check_box_obj->cm_set = ((OSDOBJCHECKBOX_C*)obj)->cm_set;
    check_box_obj->cm_clear = ((OSDOBJCHECKBOX_C*)obj)->cm_clear;
    check_box_obj->set_state = FALSE;
    check_box_obj->scale = ((OSDOBJCHECKBOX_C*)obj)->scale;

    check_box_obj->class = &check_box_obj_class;
    return(OK);
}

static STATUS CreateListCheckBoxObject(const void *obj, TAG *tag)
{
    STATUS status;
    OSDOBJCHECKBOX *cb_obj;

    /* create the basic object type */
    if ((status = CreateCheckBoxObject(obj, tag)) != OK)
    {
        return(status);
    }
    if((cb_obj = LocateTagMemory(*tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    /* fill-in the correct class */
    cb_obj->class = &list_check_box_obj_class;

    status = CreateListObjExtension(*tag, ((OSDOBJLISTCHECKBOX_C*)obj)->Callback);
    if (status != OK)
    {
        DeleteCheckBoxObj(*tag);
        return(ERROR);
    }
    else
    {
        return(OK);
    }
}

/***********************************************************************************************
 *
 * Function Name:   DrawCheckBoxObj()
 * Description:     This function is used to control drawing of a checkbox object. The 
 *                  'option' parameter is used to decide which part of the object is drawn, 
 *                  i.e. background, foreground or both. If background drawing has been 
 *                  specified then the Function DrawBorderObj() is called. If foreground 
 *                  drawing is specified then the bitmap and colour map to be used are 
 *                  decided upon depending on whether the check box is 'checked' or not. 
 *                  The bitmap and colour map are checked for validity, and then the 
 *                  appropriate bitmap drawing routine is called depending on the current 
 *                  OSD area's colour depth.
 *
 *      
 *
 * Parameters:      
 *      tag         : TAG to checkbox object
 *      option      : Draw option
 *
 * Changes:
 * Returns:                      
 *      status      : ERROR, OK
 *
 **********************************************************************************************/
static STATUS DrawCheckBoxObj(TAG tag, enum DR_OPT option)
{
    OSDOBJCHECKBOX *cb_obj;
    BPP area_bpp;
    const BITMAP *bm;
    const UBYTE *cm;
#ifdef TWOFIVESIX_COLOURS_USED
    DRAW_OBJECT draw;
#endif

    if((cb_obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    if (GetAreaBitsPerPixel(cb_obj->area, &area_bpp) != OK)
    {
        return(ERROR);
    }


    if((option == DR_BG_ONLY) || (option == DR_ALL))
    {
        DrawBorderObj((OSDOBJ*)cb_obj);
    }

    if((option == DR_FG_ONLY) || (option == DR_ALL))
    {
        if(cb_obj->set_state)
        {
            bm = cb_obj->bm_set;
            cm = cb_obj->cm_set;
        }
        else
        {
            bm = cb_obj->bm_clear;
            cm = cb_obj->cm_clear;
        }

        if(!cm) return(ERROR);  /* valid to have a NULL bitmap */
        if(!bm) return(OK);  /* valid to have a NULL bitmap */

        if(area_bpp == BPP2)
        {
            if(bm->bits_per_pixel == BPP1)
            {
                DrawIndirectBitmap2To4Colour(cb_obj->area, (USHORT)(cb_obj->x+cb_obj->x_offset), (USHORT)(cb_obj->y+cb_obj->y_offset), bm, cm, cb_obj->scale);
            }
            else if(bm->bits_per_pixel == BPP2)
            {
                DrawIndirectBitmap4Colour(cb_obj->area, (USHORT)(cb_obj->x+cb_obj->x_offset), (USHORT)(cb_obj->y+cb_obj->y_offset), bm, cm, cb_obj->scale);
            }
            else
            {
                return(ERROR);
            }
        }
        else if(area_bpp == BPP4)
        {
            if(bm->bits_per_pixel == BPP1)
            {
                DrawIndirectBitmap2To16Colour(cb_obj->area, (USHORT)(cb_obj->x+cb_obj->x_offset), (USHORT)(cb_obj->y+cb_obj->y_offset), bm, cm, cb_obj->scale);
            }
            else if(bm->bits_per_pixel == BPP2)
            {
                DrawIndirectBitmap4To16Colour(cb_obj->area, (USHORT)(cb_obj->x+cb_obj->x_offset), (USHORT)(cb_obj->y+cb_obj->y_offset), bm, cm, cb_obj->scale);
            }
            else if(bm->bits_per_pixel == BPP4)
            {
                DrawIndirectBitmap16Colour(cb_obj->area, (USHORT)(cb_obj->x+cb_obj->x_offset), (USHORT)(cb_obj->y+cb_obj->y_offset), bm, cm, cb_obj->scale);
            }
            else
            {
                return(ERROR);
            }
        }
#ifdef TWOFIVESIX_COLOURS_USED
        else if(area_bpp == BPP8)
        {
            draw.obj_tag = (OSDOBJCHECKBOX *)tag;
            draw.obj = (OSDOBJ*) cb_obj;
            draw.area_bpp = area_bpp;
            if(GetAreaHardwareTag(draw.obj->area, &draw.hw_area_tag) != OK)  return(ERROR);
            DrawGuiBitmap(bm->bits_per_pixel, 
                                cb_obj->area, 
                                (USHORT)(cb_obj->x+cb_obj->x_offset), 
                                (USHORT)(cb_obj->y+cb_obj->y_offset), 
                                bm, 
                                cm, 
                                cb_obj->scale,
                                &draw);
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
/* STATUS DeleteCheckBoxObj(TAG obj);                                                   */
/* Parameters                                                                          */
/* · obj                                                                               */
/* Return                                                                              */
/* · OK                                                                                */
static STATUS DeleteCheckBoxObj(TAG tag)
{
    return(FreeTagMemory(tag));
}

static STATUS DeleteListCheckBoxObj(TAG tag)
{
    DeleteListObjExtension(tag);

    return(DeleteCheckBoxObj(tag));
}


STATUS APISetCheckBoxState(TAG tag, BOOLEAN set_state)
{
    USHORT type;
    OSDOBJCHECKBOX *check_box_obj;

    if(GetObjectType(tag, &type)) return(ERROR);

    if((type & OSDOBJ_SPECIFIC) != OSDOBJ_TYPE_CHECK_BOX) return(ERROR);

    if ((check_box_obj = LocateTagMemory(tag, OBJECT)) == NULL) return(ERROR);

    check_box_obj->set_state = set_state;

    return(OK);
}

STATUS APIGetCheckBoxState(TAG tag, BOOLEAN *set_state)
{
    USHORT type;
    OSDOBJCHECKBOX *check_box_obj;

    if(GetObjectType(tag, &type)) return(ERROR);

    if((type & OSDOBJ_SPECIFIC) != OSDOBJ_TYPE_CHECK_BOX) return(ERROR);

    if((check_box_obj = LocateTagMemory(tag, OBJECT)) == NULL) return(ERROR);

    *set_state = check_box_obj->set_state;

    return(OK);
}
  
/***********************************************************************************************
 *
 * Function Name:   APISetCheckBoxBitmaps()
 * Description:     Checks that the supplied object is of the correct type and if so obtains
 *                  a pointer to it. The two bitmap and colour map fields are then set to 
 *                  those specified by the input parameters.
 *                  N.B. Two sets are needed one for each state (checked/unchecked).
 *
 *      
 *
 * Parameters:      
 *      tag         : TAG for checkbox object
 *      bm_set      : Pointer to bitmap to be used when checkbox is set
 *      bm_clear    : Pointer to bitmap to be used when checkbox is clear
 *      cm_set      : Pointer to colour map to be used when checkbox is set (for indirect bitmaps only)
 *      cm_clear    : Pointer to colour map to be used when checkbox is clear (for indirect bitmaps only)
 *
 * Changes:
 * Returns:         
 *      status      : ERROR, OK
 **********************************************************************************************/

STATUS APISetCheckBoxBitmaps(TAG tag, const BITMAP *bm_set, const BITMAP *bm_clear, const UBYTE *cm_set, const UBYTE *cm_clear)
{
    USHORT type;
    OSDOBJCHECKBOX *check_box_obj;

    if(GetObjectType(tag, &type)) return(ERROR);

    if((type & OSDOBJ_SPECIFIC) != OSDOBJ_TYPE_CHECK_BOX) return(ERROR);

    if((check_box_obj = LocateTagMemory(tag, OBJECT)) == NULL) return(ERROR);

    check_box_obj->bm_set = bm_set;
    check_box_obj->bm_clear = bm_clear;
    check_box_obj->cm_set = cm_set;
    check_box_obj->cm_clear = cm_clear;

    return(OK);
}

