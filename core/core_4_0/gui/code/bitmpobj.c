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

typedef struct
{
    OSDOBJ_STRUCT
    USHORT x_offset, y_offset;
    const BITMAP *bm;
    enum SF scale;
} OSDOBJDIRBITMAP;

typedef struct
{
    OSDOBJ_STRUCT
    USHORT x_offset, y_offset;
    const BITMAP *bm;
    enum SF scale;
    const UBYTE *colour_map;
} OSDOBJINDIRBITMAP;


/* Local Function Prototypes */
static STATUS CreateDirectBitmapObject(const void *obj, TAG *tag);
static STATUS CreateListDirectBitmapObject(const void *obj, TAG *tag);
static STATUS DrawDirectBitmapObj(TAG obj, enum DR_OPT option);
static STATUS DeleteDirectBitmapObj(TAG obj);
static STATUS DeleteListDirectBitmapObj(TAG obj);

static STATUS CreateIndirectBitmapObject(const void *obj, TAG *tag);
static STATUS CreateListIndirectBitmapObject(const void *obj, TAG *tag);
static STATUS DrawIndirectBitmapObj(TAG obj, enum DR_OPT option);
static STATUS DeleteIndirectBitmapObj(TAG obj);
static STATUS DeleteListIndirectBitmapObj(TAG obj);

const OSDOBJCLASS dir_bitmap_obj_class   = { CreateDirectBitmapObject, DrawDirectBitmapObj, DeleteDirectBitmapObj };
const OSDOBJCLASS indir_bitmap_obj_class = { CreateIndirectBitmapObject, DrawIndirectBitmapObj, DeleteIndirectBitmapObj };
const OSDOBJCLASS list_dir_bitmap_obj_class   = { CreateListDirectBitmapObject, DrawDirectBitmapObj, DeleteListDirectBitmapObj};
const OSDOBJCLASS list_indir_bitmap_obj_class = { CreateListIndirectBitmapObject, DrawIndirectBitmapObj, DeleteListIndirectBitmapObj};

/* Create Direct Object                                                                */
/* This simple calls the object creation routine                                        */
/* Prototype                                                                            */
/* STATUS CreateDirectObject(void *obj, TAG *tag)                                     */
/* Parameters                                                                           */
/* � obj                                                                                */
/* � tag                                                                                */
/* Return                                                                               */
/* � OK                                                                                 */
/* � ILLEGAL_PARAMETER                                                                  */
/* � OUT_OF_MEMORY                                                                      */
static STATUS CreateDirectBitmapObject(const void *obj, TAG *tag)
{
    STATUS status;
    OSDOBJDIRBITMAP *bm_obj;

    if((status = CreateObject(obj, tag, sizeof(OSDOBJDIRBITMAP))) != OK)
    {
        return(status);
    }
    if((bm_obj = LocateTagMemory(*tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }
    bm_obj->class = &dir_bitmap_obj_class;

    bm_obj->x_offset = ((OSDOBJDIRBITMAP_C*)obj)->x_offset;
    bm_obj->y_offset = ((OSDOBJDIRBITMAP_C*)obj)->y_offset;
 
    if((bm_obj->x_offset > bm_obj->width)||
       (bm_obj->y_offset > bm_obj->height))
    {                 
        /* Offsets to large for object */
        DeleteDirectBitmapObj(*tag); 
        return(ERROR);
    }                   
    
    bm_obj->bm = ((OSDOBJDIRBITMAP_C*)obj)->bm;
    bm_obj->scale = ((OSDOBJDIRBITMAP_C*)obj)->scale;

    return(OK);
}

static STATUS CreateIndirectBitmapObject(const void *obj, TAG *tag)
{    

    STATUS status;
    OSDOBJINDIRBITMAP *bm_obj;

    if ((status = CreateObject(obj, tag, sizeof(OSDOBJINDIRBITMAP))) != OK)
    {
        return(status);
    }
    if((bm_obj = LocateTagMemory(*tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }
    bm_obj->class =  &indir_bitmap_obj_class;
    bm_obj->x_offset = ((OSDOBJINDIRBITMAP_C*)obj)->x_offset;
    bm_obj->y_offset = ((OSDOBJINDIRBITMAP_C*)obj)->y_offset;
    
    if((bm_obj->x_offset > bm_obj->width)||
       (bm_obj->y_offset > bm_obj->height))
    {                 
        /* Offsets to large for object */
        DeleteIndirectBitmapObj(*tag); 
        return(ERROR);
    }
    
    bm_obj->bm       = ((OSDOBJINDIRBITMAP_C*)obj)->bm;
    bm_obj->scale    = ((OSDOBJINDIRBITMAP_C*)obj)->scale;
    bm_obj->colour_map = ((OSDOBJINDIRBITMAP_C*)obj)->colour_map;

    return(OK);
}

static STATUS CreateListDirectBitmapObject(const void *obj, TAG *tag)
{
    STATUS status;
    OSDOBJDIRBITMAP *bm_obj;

    /* create the basic object type */
    if ((status = CreateDirectBitmapObject(obj, tag)) != OK)
    {
        return(status);
    }

    if((bm_obj = LocateTagMemory(*tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    /* fill-in the correct class */
    bm_obj->class = &list_dir_bitmap_obj_class;

    status = CreateListObjExtension(*tag, ((OSDOBJLISTDIRBITMAP_C*)obj)->Callback);
    if(status != OK)
    {
        DeleteDirectBitmapObj(*tag);
        return(ERROR);
    }
    else
    {
        return(OK);
    }
}

static STATUS CreateListIndirectBitmapObject(const void *obj, TAG *tag)
{
    STATUS status;
    OSDOBJINDIRBITMAP *bm_obj;

    /* create the basic object type */
    if ((status = CreateIndirectBitmapObject(obj, tag)) != OK)
    {
        return(status);
    }
    if((bm_obj = LocateTagMemory(*tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    /* fill-in the correct class */
    bm_obj->class = &list_indir_bitmap_obj_class;

    status = CreateListObjExtension(*tag, ((OSDOBJLISTINDIRBITMAP_C*)obj)->Callback);
    if(status != OK)
    {
        DeleteIndirectBitmapObj(*tag);
        return(ERROR);
    }
    else
    {
        return(OK);
    }
}


/* Draw                                                                                 */
/* Calls support routine to draw the filled border only                                 */
/* Prototype                                                                            */
/* STATUS DrawDirectBitmapObj(TAG obj);                                                 */
/* Parameters                                                                           */
/* � obj                                                                                */
/* Return                                                                               */
/* � OK                                                                                 */

static STATUS DrawDirectBitmapObj(TAG tag, enum DR_OPT option)
{
    OSDOBJDIRBITMAP *bm_obj;
    BPP area_bpp;
#ifdef TWOFIVESIX_COLOURS_USED
    DRAW_OBJECT draw;
#endif

    if((bm_obj = LocateTagMemory(tag, OBJECT)) == NULL) return(ERROR);

    if(GetAreaBitsPerPixel(bm_obj->area, &area_bpp) != OK) return(ERROR);

    if(bm_obj->bm->bits_per_pixel!= area_bpp) return(ERROR);

    if((option == DR_BG_ONLY) || (option == DR_ALL))
    {
        DrawBorderObj((OSDOBJ*)bm_obj);
    }

    if((option == DR_FG_ONLY) || (option == DR_ALL))
    {
        if(!bm_obj->bm) return(OK);

        if(area_bpp == BPP2)
        {
            DrawDirectBitmap4Colour(bm_obj->area, (USHORT)(bm_obj->x+bm_obj->x_offset), (USHORT)(bm_obj->y+bm_obj->y_offset), bm_obj->bm, bm_obj->scale);
        }
        else if(area_bpp == BPP4)
        {
            DrawDirectBitmap16Colour(bm_obj->area, (USHORT)(bm_obj->x+bm_obj->x_offset), (USHORT)(bm_obj->y+bm_obj->y_offset), bm_obj->bm, bm_obj->scale);
        }
#ifdef TWOFIVESIX_COLOURS_USED
        else if(area_bpp == BPP8)
        {
                draw.obj_tag = (OSDOBJDIRBITMAP *)tag;
                draw.obj = (OSDOBJ*) bm_obj;
                draw.area_bpp = area_bpp;
                if(GetAreaHardwareTag(draw.obj->area, &draw.hw_area_tag) != OK)  return(ERROR);
                DrawGuiBitmap(bm_obj->bm->bits_per_pixel, 
                                    bm_obj->area, 
                                    (USHORT)(bm_obj->x+bm_obj->x_offset), 
                                    (USHORT)(bm_obj->y+bm_obj->y_offset), 
                                    bm_obj->bm, 
                                    NULL, 
                                    bm_obj->scale,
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

static STATUS DrawIndirectBitmapObj(TAG tag, enum DR_OPT option)
{
    OSDOBJINDIRBITMAP *bm_obj;
    BPP area_bpp;
#ifdef TWOFIVESIX_COLOURS_USED
    DRAW_OBJECT draw;
#endif

    if((bm_obj = LocateTagMemory(tag, OBJECT)) == NULL) return(ERROR);

    if(!bm_obj->colour_map) return(ERROR);

    if(GetAreaBitsPerPixel(bm_obj->area, &area_bpp) != OK) return(ERROR);

    if((option == DR_BG_ONLY) || (option == DR_ALL))
    {
        DrawBorderObj((OSDOBJ*)bm_obj);
    }

    if((option == DR_FG_ONLY) || (option == DR_ALL))
    {
        if(!bm_obj->bm) return(OK);  /* valid to have a NULL bitmap */

        if(area_bpp == BPP2)
        {
            if(bm_obj->bm->bits_per_pixel == BPP1)
            {
                DrawIndirectBitmap2To4Colour(bm_obj->area, (USHORT)(bm_obj->x+bm_obj->x_offset), (USHORT)(bm_obj->y+bm_obj->y_offset), bm_obj->bm, bm_obj->colour_map, bm_obj->scale);
            }
            else if(bm_obj->bm->bits_per_pixel == BPP2)
            {
                DrawIndirectBitmap4Colour(bm_obj->area, (USHORT)(bm_obj->x+bm_obj->x_offset), (USHORT)(bm_obj->y+bm_obj->y_offset), bm_obj->bm, bm_obj->colour_map, bm_obj->scale);
            }
            else
            {
                return(ERROR);
            }
        }
        else if(area_bpp == BPP4)
        {
            if(bm_obj->bm->bits_per_pixel == BPP1)
            {
                DrawIndirectBitmap2To16Colour(bm_obj->area, (USHORT)(bm_obj->x+bm_obj->x_offset), (USHORT)(bm_obj->y+bm_obj->y_offset), bm_obj->bm, bm_obj->colour_map, bm_obj->scale);
            }
            else if(bm_obj->bm->bits_per_pixel == BPP2)
            {
                DrawIndirectBitmap4To16Colour(bm_obj->area, (USHORT)(bm_obj->x+bm_obj->x_offset), (USHORT)(bm_obj->y+bm_obj->y_offset), bm_obj->bm, bm_obj->colour_map, bm_obj->scale);
            }
            else if(bm_obj->bm->bits_per_pixel == BPP4)
            {
                DrawIndirectBitmap16Colour(bm_obj->area, (USHORT)(bm_obj->x+bm_obj->x_offset), (USHORT)(bm_obj->y+bm_obj->y_offset), bm_obj->bm, bm_obj->colour_map, bm_obj->scale);
            }
            else
            {
                return(ERROR);
            }
        }
#ifdef TWOFIVESIX_COLOURS_USED
        else if(area_bpp == BPP8)
        {
                draw.obj_tag = (OSDOBJINDIRBITMAP *)tag;
                draw.obj = (OSDOBJ*) bm_obj;
                draw.area_bpp = area_bpp;
                if(GetAreaHardwareTag(draw.obj->area, &draw.hw_area_tag) != OK)  return(ERROR);
                DrawGuiBitmap(bm_obj->bm->bits_per_pixel, 
                                    bm_obj->area, 
                                    (USHORT)(bm_obj->x+bm_obj->x_offset), 
                                    (USHORT)(bm_obj->y+bm_obj->y_offset), 
                                    bm_obj->bm, 
                                    bm_obj->colour_map, 
                                    bm_obj->scale,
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
/* after freeing Number memory                                                         */
/* Prototype                                                                           */
/* STATUS DeleteDirectBitmapObj(TAG obj);                                              */
/* Parameters                                                                          */
/* � obj                                                                               */
/* Return                                                                              */
/* � OK                                                                                */
static STATUS DeleteDirectBitmapObj(TAG tag)
{
    if (LocateTagMemory(tag, OBJECT) == NULL)
    {
        return(ERROR);
    }

    return(FreeTagMemory(tag));
}

static STATUS DeleteIndirectBitmapObj(TAG tag)
{
    if(LocateTagMemory(tag, OBJECT) == NULL)
    {
        return(ERROR);
    }

    return(FreeTagMemory(tag));
}

static STATUS DeleteListDirectBitmapObj(TAG tag)
{
    DeleteListObjExtension(tag);

    return(DeleteDirectBitmapObj(tag));
}

static STATUS DeleteListIndirectBitmapObj(TAG tag)
{
    DeleteListObjExtension(tag);

    return(DeleteIndirectBitmapObj(tag));
}


STATUS APISetBitmapData(TAG tag, const BITMAP *bm, enum SF scale)
{
    void *obj;
    OSDOBJDIRBITMAP *dir_bitmap;
    OSDOBJINDIRBITMAP *indir_bitmap;

    if((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    if(OSDOBJSpecificType(obj) == OSDOBJ_TYPE_DIR_BITMAP)
    {
        dir_bitmap = obj;
        dir_bitmap->bm = bm;
        dir_bitmap->scale = scale;
    }
    else if(OSDOBJSpecificType(obj) == OSDOBJ_TYPE_INDIR_BITMAP)
    {
        indir_bitmap = obj;
        indir_bitmap->bm = bm;
        indir_bitmap->scale = scale;
    }
    else
    {
        return(ERROR);
    }
    return(OK);
}

STATUS APIGetBitmapData(TAG tag, const BITMAP **bm, enum SF *scale)
{
    void *obj;
    OSDOBJDIRBITMAP *dir_bitmap;
    OSDOBJINDIRBITMAP *indir_bitmap;

    if((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    if(OSDOBJSpecificType(obj) == OSDOBJ_TYPE_DIR_BITMAP)
    {
        dir_bitmap = obj;
        *bm = dir_bitmap->bm;
        *scale = dir_bitmap->scale;
    }
    else if(OSDOBJSpecificType(obj) == OSDOBJ_TYPE_INDIR_BITMAP)
    {
        indir_bitmap = obj;
        *bm = indir_bitmap->bm;
        *scale = indir_bitmap->scale;
    }
    else
    {
        return(ERROR);
    }
    return(OK);
}

STATUS APISetBitmapColourTable(TAG tag, const UBYTE *colour_map)
{
    void *obj;
    OSDOBJINDIRBITMAP *indir_bitmap;

    if((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    if(OSDOBJSpecificType(obj) == OSDOBJ_TYPE_INDIR_BITMAP)
    {
        indir_bitmap = obj;
        indir_bitmap->colour_map = colour_map;
    }
    else
    {
        return(ERROR);
    }
    return(OK);
}

STATUS APIGetBitmapColourTable(TAG tag, const UBYTE **colour_map)
{
    void *obj;
    OSDOBJINDIRBITMAP *indir_bitmap;

    if((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    if(OSDOBJSpecificType(obj) == OSDOBJ_TYPE_INDIR_BITMAP)
    {
        indir_bitmap = obj;
        *colour_map = indir_bitmap->colour_map;
    }
    else
    {
        return(ERROR);
    }
    return(OK);
}

STATUS APIGetBitmapObjectOfset(TAG tag, USHORT *x_offset, USHORT *y_offset)
{
    void *obj;
    OSDOBJINDIRBITMAP *indir_bitmap;
    OSDOBJDIRBITMAP *dir_bitmap;

    if((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    if(OSDOBJSpecificType(obj) == OSDOBJ_TYPE_INDIR_BITMAP)
    {
        indir_bitmap = obj;
        *x_offset = indir_bitmap->x_offset;
        *y_offset = indir_bitmap->y_offset;
    }
    else if(OSDOBJSpecificType(obj) == OSDOBJ_TYPE_DIR_BITMAP)
    {
        dir_bitmap = obj;
        *x_offset = dir_bitmap->x_offset;
        *y_offset = dir_bitmap->y_offset;
    }
    else
    {
        return(ERROR);
    }
    return(OK);
}

STATUS APISetBitmapObjectOfset(TAG tag, USHORT x_offset, USHORT y_offset)
{
    void *obj;
    OSDOBJINDIRBITMAP *indir_bitmap;
    OSDOBJDIRBITMAP *dir_bitmap;

    if((obj = LocateTagMemory(tag, OBJECT)) == NULL)
    {
        return(ERROR);
    }

    if(OSDOBJSpecificType(obj) == OSDOBJ_TYPE_INDIR_BITMAP)
    {
        indir_bitmap = obj;
        if((x_offset > indir_bitmap->width)||
           (y_offset > indir_bitmap->height))
        {                 
            /* Offsets to large for object */
            return(ERROR);
        }
        indir_bitmap->x_offset = x_offset;
        indir_bitmap->y_offset = y_offset;
    }
    else if(OSDOBJSpecificType(obj) == OSDOBJ_TYPE_DIR_BITMAP)
    {
        dir_bitmap = obj;
        if((x_offset > dir_bitmap->width)||
           (y_offset > dir_bitmap->height))
        {                 
            /* Offsets to large for object */
            return(ERROR);
        }
        dir_bitmap->x_offset = x_offset;
        dir_bitmap->y_offset = y_offset;
    }
    else
    {
        return(ERROR);
    }
    return(OK);
}



