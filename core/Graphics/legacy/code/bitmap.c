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
*  Project Name        :    Phase TWO API (SkyLife TV Portal)
*  Task/Module Name    :    daVinci3
*  File Name           :    decoder_bitmap.c
*  Author              :    Janaki Ram R
*  Originated          :    
*
*  Description         :    Support for NDS Core Bitmaps in daVinci3
*                      :    Plese note that this Bitmap is
*                      :    not a Microsoft Windows BMP image
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.8  $$Author:   janakiramr  $$Date:   Mar 05 2007 20:21:44  $
*
******************************************************************************/


#include <string.h>

#include "type.h"
#include "apitype.h"
#include "apiscrmn.h"
#include "apigui.h"
#include "api_cmm.h"
#include "davinciapi.h"
#include "legacygraphics.h"
#include "osdobj.h"

#define GET_OO(t, n) t *oo = n; \
    if(oo == NULL) \
    { \
        DBG((CVR_API, MOD_LGC, "Macro: GET_OO in Bitmap.c - status:0x%0X", ERROR)); \
        return ERROR; \
    }

/*****************************************************
* Bitmap Objects, OSDOBJ_DIRBITMAP &  OSDOBJ_INDIRBITMAP, are defined in osdobj.h  
*****************************************************/
 STATUS APISetBitmapData(TAG obj, const BITMAP *bm, enum SF scale)
{
    OSDOBJ_DIRBITMAP *oo_dir ;
    OSDOBJ_INDIRBITMAP *oo_indir ;
    USHORT objtype_gen; 
    DAVINCI_DECL;
    GET_OO(OSDOBJ_GENERIC, obj); 
    {	
        DBG((CVR_API, MOD_LGC, "APISetBitmapData"));
    }   /* mask the truecolour bit of the type */
    objtype_gen = oo->type & (~OSDOBJ_TRUECOLOUR_MASK);
    /* Find out the type of bitmap  */
    if ( (objtype_gen & OSDOBJ_SPECIFIC) == OSDOBJ_TYPE_DIR_BITMAP  )
    {
        oo_dir = obj;
        oo_dir->bm = bm; 
        oo_dir->scale = scale;
    }
    else if ((objtype_gen & OSDOBJ_SPECIFIC)  == OSDOBJ_TYPE_INDIR_BITMAP)
    {
        oo_indir = obj;
        oo_indir->bm = bm; 
        oo_indir->scale = scale;
    }
    else
    {
        davinci_rc = ERR_DAVINCI_BADPARAM;
    }
    DBG((CVR_API, MOD_LGC, "APISetBitmapData - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

/* nalini: Shouldn't it be routed through the bitmap Decoder? */
STATUS APIGetBitmapData(TAG obj, const BITMAP **bm, enum SF *scale)
{
    OSDOBJ_DIRBITMAP *oo_dir ;
    OSDOBJ_INDIRBITMAP *oo_indir ;
    USHORT objtype_gen; 
    DAVINCI_DECL;
    GET_OO(OSDOBJ_GENERIC, obj); 
    {
	DBG((CVR_API, MOD_LGC, "APIGetBitmapData"));
    }
    DAVINCI_CHECK_POINTER(bm);
    DAVINCI_CHECK_POINTER(scale);
    DAVINCI_IF
    {    
        /* mask the truecolour bit of the type */
        objtype_gen = oo->type & (~OSDOBJ_TRUECOLOUR_MASK);
        if ( (objtype_gen & OSDOBJ_SPECIFIC)  == OSDOBJ_TYPE_DIR_BITMAP)
        {
            oo_dir = obj;
            *bm = oo_dir->bm; 
            *scale = oo_dir->scale;
        }
        else if ((objtype_gen & OSDOBJ_SPECIFIC)  == OSDOBJ_TYPE_INDIR_BITMAP)
        {
            oo_indir = obj;
            *bm = oo_indir->bm;
            *scale = oo_indir->scale;
        }
        else
        {
            davinci_rc = ERR_DAVINCI_BADPARAM;
        }
    }
    DBG((CVR_API, MOD_LGC, "APIGetBitmapData - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}


/* APIs that deal with OSDOBJECTS */
/* There wont be a function like APISetBitmapColourTable_TrueColour() */
STATUS APISetBitmapColourTable(TAG obj, const UBYTE *colour_map)
{
    DAVINCI_DECL;
    OSDOBJ_INDIRBITMAP *oo_indir ;
    GET_OO(OSDOBJ_GENERIC, obj);
    {
      DBG((CVR_API, MOD_LGC, "APISetBitmapColourTable") );
    }
	if( ((oo->type)&(~OSDOBJ_TRUECOLOUR_MASK) & OSDOBJ_SPECIFIC ) == OSDOBJ_TYPE_INDIR_BITMAP )
    {
        oo_indir = (OSDOBJ_INDIRBITMAP *)oo;
        oo_indir->colour_map = colour_map;
    }
    else 
    {
        davinci_rc = ERR_DAVINCI_BADPARAM;
    }    
    DBG((CVR_API, MOD_LGC, "APISetBitmapColourTable - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}


STATUS APIGetBitmapColourTable(TAG obj, const UBYTE **colour_map)
{
    DAVINCI_DECL;
    OSDOBJ_INDIRBITMAP *oo_indir ;
    GET_OO(OSDOBJ_GENERIC, obj);
    {
        DBG((CVR_API, MOD_LGC, "APIGetBitmapColourTable") );
    }
    if( (((oo->type)&(~OSDOBJ_TRUECOLOUR_MASK) & OSDOBJ_SPECIFIC ) == OSDOBJ_TYPE_INDIR_BITMAP) && colour_map != NULL )
    {
        oo_indir = (OSDOBJ_INDIRBITMAP *)oo;
        *colour_map = oo_indir->colour_map;
    }
    else 
    {
        davinci_rc = ERR_DAVINCI_BADPARAM;
    }    
    DBG((CVR_API, MOD_LGC, "APIGetBitmapColourTable - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS APIGetBitmapObjectOfset(TAG obj, USHORT *x_offset, USHORT *y_offset)
{
    OSDOBJ_DIRBITMAP *oo_dir ;
    OSDOBJ_INDIRBITMAP *oo_indir ;
    USHORT objtype_gen; 
    DAVINCI_DECL;
    GET_OO(OSDOBJ_GENERIC, obj);
    {
        DBG((CVR_API, MOD_LGC, "APIGetBitmapObjectOfset"));
    }
    DAVINCI_CHECK_POINTER(x_offset);
    DAVINCI_CHECK_POINTER(y_offset);
    DAVINCI_IF{
        /* mask the truecolour bit of the type */
        objtype_gen = oo->type & (~OSDOBJ_TRUECOLOUR_MASK);
        if ((objtype_gen & OSDOBJ_SPECIFIC)  == OSDOBJ_TYPE_INDIR_BITMAP)
        {
            oo_indir = (OSDOBJ_INDIRBITMAP *)obj;
            *x_offset = oo_indir->x_offset;   
            *y_offset = oo_indir->y_offset;
        }
        else if ((objtype_gen & OSDOBJ_SPECIFIC)  == OSDOBJ_TYPE_DIR_BITMAP)
        {
            oo_dir = (OSDOBJ_DIRBITMAP *)obj;
            *x_offset = oo_dir->x_offset;   
            *y_offset = oo_dir->y_offset;
        } 
        else
        {
            davinci_rc = ERR_DAVINCI_BADPARAM;
        }    
    }
    DBG((CVR_API, MOD_LGC, "APIGetBitmapObjectOfset - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}
    

STATUS APISetBitmapObjectOfset(TAG obj, USHORT x_offset, USHORT y_offset)
{
    OSDOBJ_DIRBITMAP *oo_dir ;
    OSDOBJ_INDIRBITMAP *oo_indir ;
    USHORT objtype_gen = 0; 
    DAVINCI_DECL;
    GET_OO(OSDOBJ_GENERIC, obj); 
    {
        DBG((CVR_API, MOD_LGC, "APISetBitmapObjectOfset"));
    }
    /* mask the truecolour bit of the type */
    objtype_gen = oo->type & (~OSDOBJ_TRUECOLOUR_MASK);
    if ((objtype_gen & OSDOBJ_SPECIFIC)  == OSDOBJ_TYPE_INDIR_BITMAP)
    {
        oo_indir = obj;
        oo_indir->x_offset = x_offset;
        oo_indir->y_offset = y_offset;
    }
    else if ((objtype_gen & OSDOBJ_SPECIFIC)  == OSDOBJ_TYPE_DIR_BITMAP)
    {
        oo_dir = obj;
        oo_dir->x_offset = x_offset;
        oo_dir->y_offset = y_offset;
    } 
    else
    {
        davinci_rc = ERR_DAVINCI_BADPARAM;
    }    
    DBG((CVR_API, MOD_LGC, "APISetBitmapObjectOfset - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

