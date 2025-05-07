/*****************************************************************************
*  Copyright (c) 1995 - 2004  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the licence that you have entered into with NDS Limited. Use of
*  this material without an express licence from NDS Limited shall be
*  an infringement of copyright and any other intellectual property
*  rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        :    iEngine
*  Task/Module Name    :    Legacygraphics
*  File Name           :    object.c
*  Author              :    Mans Rullgard
*  Creation Date       :    05/2006
*
*  Description         :    Core GUI object emulation
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.32  $$Author:   janakiramr  $$Date:   Jul 23 2007 18:34:32  $
*
******************************************************************************/

#include <string.h>
#include "type.h"
#include "xtvtypes.h"
#include "apitype.h"
#include "apiscrmn.h"
#include "apigui.h"
#include "apigui32.h"
#include "apigfx.h"
#include "api_cmm.h"
#include "davinciapi.h"
#include "legacygraphics.h"
#include "guicfg.h"
#include "osdobj.h"
#include "osdobj32.h"
#include "apigui32.h"
#include "davinciheap.h"

#define GET_OO(t, n) t *oo = n; if(oo == NULL) \
    {\
		DBG((CVR_API, MOD_LGC, "Macro GET_OO - object null - status:0x%0X", ERROR));\
		return ERROR; \
	}
/* #define OSDOBJPOOL_DEBUG   Define this to trace object pool operations */
#define MAX_STRING_FONT_TEXT_LENGTH (1024)

static OSDOBJ object_pool[OSDOBJ_POOL_NUM_BLOCKS];
static OSDOBJ *pool_free;

#ifdef OSDOBJPOOL_DEBUG
static int free_objs = OSDOBJ_POOL_NUM_BLOCKS;
static int used_objs = 0;
static OSDOBJ *last_free;
static OSDOBJ *last_used;
#endif


#ifdef ENABLE_LP64_SUPPORT
#include "stdint.h"
#endif
extern STATUS LGDrawScaleObj(TAG tag, enum DR_OPT option);
void CheckPool(OSDOBJ *fobj);
STATUS InitGUI(void);
STATUS APISet_HTMLPalette(const OSDRGBCOLOUR rgbpalette [ ], const OSDYUVCOLOUR yuvpalette [ ]);


#ifdef OSDOBJPOOL_DEBUG
void CheckPool(OSDOBJ *fobj)
{
    static int flag = 0;
    OSDOBJ *obj = pool_free;
    int n = 0;

    LG_ASSERT(free_objs + used_objs == OSDOBJ_POOL_NUM_BLOCKS);

    flag++;

    while(obj)
    {
        /*LG_ASSERT((long)obj & 0x80000000);*/
        LG_ASSERT(obj->free.flag < flag);
        LG_ASSERT(obj != fobj);
        obj->free.flag = flag;
        obj = obj->free.next;
        n++;
    }

    LG_ASSERT(n == free_objs);
}
#endif

STATUS InitGUI(void)
{
    int i;

    for(i = 0; i < OSDOBJ_POOL_NUM_BLOCKS-1; i++)
    {
        object_pool[i].free.next = &object_pool[i+1];
    }

    pool_free = &object_pool[0];

    return OK;
}

OSDOBJ *LGGetObject(USHORT type)
{
    OSDOBJ *oo = pool_free;

    if(oo != NULL)
    {
        /*LG_ASSERT((long)oo->free.next & 0x80000000);*/
        pool_free = oo->free.next;
#ifdef OSDOBJPOOL_DEBUG
        free_objs--;
        used_objs++;
        DBG((CVR_FRQ, MOD_LGC, "LGGetObject: %d + %d = %d  (free+used=total)\n", free_objs,used_objs,free_objs+used_objs));
		last_used = oo;

#endif

        memset(oo, 0, sizeof(*oo));
        oo->gen.type = type;
        oo->gen.marker = OSDOBJ_START_MARKER;
    }

    return oo;
}

/*
TODO: Check whether obj pointer is from Pool memory or not.
*/
void LGFreeObject(OSDOBJ *obj)
{
    /*LG_ASSERT((long)obj & 0x80000000);*/
    if(obj == NULL)
    {
        DBG((CVR_ERR, MOD_LGC, "LGFreeObject: FATAL ERROR: Freeing a NULL Object - Object not freed. This may result in a memory leak \n"));
        return;
    }

    if(obj != NULL)
    {
        /* Check whether the object being freed is from pool */
#ifdef ENABLE_LP64_SUPPORT
        uintptr_t obj_p=0, start_p = 0, end_p = 0;
#else
        uint32_t obj_p=0, start_p = 0, end_p = 0;
#endif /* ENABLE_LP64_SUPPORT */
#ifdef ENABLE_LP64_SUPPORT
        obj_p = (uintptr_t)obj;
        start_p = (uintptr_t)&object_pool[0];
        end_p   = (uintptr_t)&object_pool[OSDOBJ_POOL_NUM_BLOCKS-1];
#else
        obj_p = (uint32_t)obj;
        start_p = (uint32_t)&object_pool[0];
        end_p   = (uint32_t)&object_pool[OSDOBJ_POOL_NUM_BLOCKS-1];
#endif /* ENABLE_LP64_SUPPORT */

        /* Check whether the object being released is from the right slot*/
        if(obj_p >= start_p && obj_p <= end_p && ((obj_p - start_p)%sizeof(OSDOBJ)) == 0 && obj->gen.marker == OSDOBJ_START_MARKER)
        {

			/* Object being is released is from the right slot, so, mark it as free slot */
            obj->gen.marker = 0; /* Remove the marker */
            obj->free.next = pool_free;
            pool_free = obj;
#ifdef OSDOBJPOOL_DEBUG
			last_free = obj;
            free_objs++;
            used_objs--;
            DBG((CVR_FRQ, MOD_LGC, "LGFreeObject: %d + %d = %d  (free+used=total)\n", free_objs,used_objs,free_objs+used_objs));
#endif     
        }
        else
        {
			/* Trying to free memory outside the pool memory that is not aligned to any of the slots in the pool */
            DBG((CVR_ERR, MOD_LGC, "LGFreeObject: Freeing an invalid Object (pointer:%p). Object not freed. This may result in a memory leak  \n", obj));
        }
    }
}

STATUS APICreateObject_TrueColour(const void * obj, TAG * tag)
{
    return APICreateObject((const void *)obj,tag);
}

STATUS APIDeleteObject_TrueColour(TAG obj)
{
	STATUS status = ERROR;
	status=APIDeleteObject(obj);
	return status;
}

STATUS APISet_HTMLPalette(const OSDRGBCOLOUR rgbpalette [ ], const OSDYUVCOLOUR yuvpalette [ ])
{
    return OK;
}
STATUS APICreateObject(const void *obj, TAG *tag)
{
    
    DAVINCI_DECL;
    const OSDOBJ_C *o = (OSDOBJ_C *)obj;
    const OSDOBJSTRINGFONT_C *sfo;
    const OSDOBJLISTSTRINGFONT_C *sflo;
    const OSDOBJLANGFONT_C *lfo;
    const OSDOBJINDIRBITMAP_C *ibmo;
    const OSDOBJDIRBITMAP_C *bmo;

    const OSDOBJ_TRUECOLOUR_C *otc = (OSDOBJ_TRUECOLOUR_C *)obj;
    const OSDOBJSTRINGFONT_TRUECOLOUR_C *sfotc;
    const OSDOBJLISTSTRINGFONT_TRUECOLOUR_C *sflotc;
    const OSDOBJLANGFONT_TRUECOLOUR_C *lfotc;
    const OSDOBJINDIRBITMAP_TRUECOLOUR_C *ibmotc;
    const OSDOBJDIRBITMAP_TRUECOLOUR_C *bmotc;
    OSDOBJ *oo;
    BOOLEAN is_truecolour;
    DBG((CVR_API, MOD_LGC, "APICreateObject"));

	DAVINCI_CHECK_POINTER(obj);
	DAVINCI_CHECK_POINTER(tag);
	DAVINCI_RETURN_IF_FAILED;
    oo = LGGetObject(o->object_type); /* Allocate memory from pool */
    if(oo == NULL)
    {
        DBG((CVR_ERR, MOD_LGC, "APICreateObject - status:0x%0X", ERROR));
        return ERROR;
    }
    /* find out whether it is a truecolour object */
    is_truecolour = (oo->gen.type & OSDOBJ_TRUECOLOUR_MASK)?TRUE:FALSE;
    if( is_truecolour)
    {
        oo->gen.type = otc->object_type;
        oo->gen.x = otc->x;
        oo->gen.y = otc->y;
        oo->gen.w = otc->width;
        oo->gen.h = otc->height;
    }
	else
    {
        oo->gen.type = o->object_type;
        oo->gen.x = o->x;
        oo->gen.y = o->y;
        oo->gen.w = o->width;
        oo->gen.h = o->height;
    }

    davinci_rc = is_truecolour ? APISetOSDObjectFormatTrueColour(oo, otc->format): \
                    APISetOSDObjectFormat(oo, o->format);
    if(davinci_rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_LGC, "APICreateObject - status:0x%0X", CORE_STATUS));
        return CORE_STATUS;
    }
	/* All the objects (both true colour & non-truecolour) are populated here here  */
    switch(o->object_type & (~OSDOBJ_TRUECOLOUR_MASK))
    /*Object type is masked with ~OSDOBJ_TRUECOLOUR_MASK so that, all the objects will be handled in side switch*/
    {
    case OSDOBJ_TYPE_STRING_FONT_LIST: /* OSDOBJ_TEXTFONT */
        if( is_truecolour)
        {
            sflotc = (OSDOBJLISTSTRINGFONT_TRUECOLOUR_C *) obj;
            CreateListObjExtension(oo, sflotc->Callback);
        }
        else
        {
            sflo = (OSDOBJLISTSTRINGFONT_C *) obj;
            CreateListObjExtension(oo, sflo->Callback);
        }
        /* fall through */
    case OSDOBJ_TYPE_STRING_FONT:
        if( is_truecolour)
        {
            sfotc = (OSDOBJSTRINGFONT_TRUECOLOUR_C *) obj;
            APISetFontFormatTrueColour(oo, sfotc->font_format);
            oo->textfont.lm = sfotc->lm;
            oo->textfont.rm = sfotc->rm;
            oo->textfont.tm = sfotc->tm;
            oo->textfont.bm = sfotc->bm;
            oo->textfont.text = NULL;
        }
        else
        {
            sfo = (OSDOBJSTRINGFONT_C *) obj;
            APISetFontFormat(oo, sfo->font_format);
            oo->textfont.lm = sfo->lm;
            oo->textfont.rm = sfo->rm;
            oo->textfont.tm = sfo->tm;
            oo->textfont.bm = sfo->bm;
            oo->textfont.text = NULL;
        }

        break;

   case OSDOBJ_TYPE_LANG_FONT_LIST: /* OSDOBJ_LANGFONT */
        if( is_truecolour)
        {
            OSDOBJLISTLANGFONT_TRUECOLOUR_C * oo_c = (OSDOBJLISTLANGFONT_TRUECOLOUR_C *) obj;
            CreateListObjExtension(oo, oo_c->Callback);
        }
        else
        {
            OSDOBJLISTLANGFONT_C * oo_c = (OSDOBJLISTLANGFONT_C *) obj;
            CreateListObjExtension(oo, oo_c->Callback);
        }
    /* fall through */
    case OSDOBJ_TYPE_LANG_FONT:
        if( is_truecolour)
        {
            lfotc = (OSDOBJLANGFONT_TRUECOLOUR_C *) obj;
            APISetFontFormatTrueColour(oo, lfotc->font_format);
            oo->langfont.lm = lfotc->lm;
            oo->langfont.rm = lfotc->rm;
            oo->langfont.tm = lfotc->tm;
            oo->langfont.bm = lfotc->bm;
            oo->langfont.text_no = lfotc->text_no;
        }
        else
        {
            lfo = (OSDOBJLANGFONT_C *) obj;
            APISetFontFormat(oo, lfo->font_format);
            oo->langfont.lm = lfo->lm;
            oo->langfont.rm = lfo->rm;
            oo->langfont.tm = lfo->tm;
            oo->langfont.bm = lfo->bm;
            oo->langfont.text_no = lfo->text_no;
        }
        break;

   case OSDOBJ_TYPE_CHECK_BOX_LIST:
        if( is_truecolour)
        {
            OSDOBJLISTCHECKBOX_TRUECOLOUR_C * oo_c = (OSDOBJLISTCHECKBOX_TRUECOLOUR_C *) obj;
            CreateListObjExtension(oo, oo_c->Callback);
        }
        else
        {
            OSDOBJLISTCHECKBOX_C * oo_c = (OSDOBJLISTCHECKBOX_C *) obj;
            CreateListObjExtension(oo, oo_c->Callback);
        }
    /* fall through */
    case OSDOBJ_TYPE_CHECK_BOX:
        /* Headers useful to the daVinci in function "recognizes" to
           understand the image format */
        oo->checkbox.checked.bitmapimage.prefix_type = BITMAP_IMAGE_NDS_PREFIX_TYPE;
        oo->checkbox.checked.bitmapimage.bitmap_type = BITMAP_IMAGE_CORE_BITMAP_TYPE;
        oo->checkbox.unchecked.bitmapimage.prefix_type = BITMAP_IMAGE_NDS_PREFIX_TYPE;
        oo->checkbox.unchecked.bitmapimage.bitmap_type = BITMAP_IMAGE_CORE_BITMAP_TYPE;
        /* Default unchecked */
        oo->checkbox.ischecked = 0;

        if( is_truecolour)
        {
            OSDOBJCHECKBOX_TRUECOLOUR_C * cbo = (OSDOBJCHECKBOX_TRUECOLOUR_C *) obj;

            oo->checkbox.x_offset = cbo->x_offset;
            oo->checkbox.y_offset = cbo->y_offset;

            oo->checkbox.checked.bitmapimage.scale = cbo->scale;
            oo->checkbox.checked.bitmapimage.bm = (BITMAP *)(cbo->bm_set);
            oo->checkbox.checked.bitmapimage.colour_map = cbo->cm_set;

            oo->checkbox.unchecked.bitmapimage.scale = cbo->scale;
            oo->checkbox.unchecked.bitmapimage.bm = (BITMAP *)(cbo->bm_clear);
            oo->checkbox.unchecked.bitmapimage.colour_map = cbo->cm_clear;

        }
        else
        {
            OSDOBJCHECKBOX_C *cbo = (OSDOBJCHECKBOX_C *) obj;

            oo->checkbox.x_offset = cbo->x_offset;
            oo->checkbox.y_offset = cbo->y_offset;

            oo->checkbox.checked.bitmapimage.scale = cbo->scale;
            oo->checkbox.checked.bitmapimage.bm = (BITMAP *)(cbo->bm_set);
            oo->checkbox.checked.bitmapimage.colour_map = cbo->cm_set;

            oo->checkbox.unchecked.bitmapimage.scale = cbo->scale;
            oo->checkbox.unchecked.bitmapimage.bm = (BITMAP *)(cbo->bm_clear);
            oo->checkbox.unchecked.bitmapimage.colour_map = cbo->cm_clear;
        }
        break;

   case OSDOBJ_TYPE_INDIR_BITMAP_LIST:
        if( is_truecolour)
        {
            OSDOBJLISTINDIRBITMAP_TRUECOLOUR_C * oo_c = (OSDOBJLISTINDIRBITMAP_TRUECOLOUR_C *) obj;
            CreateListObjExtension(oo, oo_c->Callback);
        }
        else
        {
            OSDOBJLISTINDIRBITMAP_C * oo_c = (OSDOBJLISTINDIRBITMAP_C *) obj;
            CreateListObjExtension(oo, oo_c->Callback);
        }
    /* fall through */
    case OSDOBJ_TYPE_INDIR_BITMAP:
        if( is_truecolour)
        {
            ibmotc = (OSDOBJINDIRBITMAP_TRUECOLOUR_C *) obj;
            oo->indirbitmap.x_offset = ibmotc->x_offset;
            oo->indirbitmap.y_offset = ibmotc->y_offset;
            oo->indirbitmap.bm   = ibmotc->bm;
            oo->indirbitmap.scale = ibmotc->scale;
            oo->indirbitmap.colour_map = ibmotc->colour_map;
/*            LGDecodeBitmap(ibmotc->bm, ibmotc->colour_map, oo->indirbitmap.bm->data);
            Legacy CEPG cannot be supported with this (LGDecodeBitmap) type of storage.
            In order to support the Functions APIGetBitmapData & APIGetBitmapColourtable,
            both data & colour_map must be stored */

        }
        else
        {
            ibmo = (OSDOBJINDIRBITMAP_C *) obj;
            oo->indirbitmap.x_offset = ibmo->x_offset;
            oo->indirbitmap.y_offset = ibmo->y_offset;
            oo->indirbitmap.bm   = ibmo->bm;
            oo->indirbitmap.scale = ibmo->scale;
            oo->indirbitmap.colour_map = ibmo->colour_map;
        }
        break;

   case OSDOBJ_TYPE_DIR_BITMAP_LIST:
        if( is_truecolour)
        {
            OSDOBJLISTDIRBITMAP_TRUECOLOUR_C * oo_c = (OSDOBJLISTDIRBITMAP_TRUECOLOUR_C *) obj;
            CreateListObjExtension(oo, oo_c->Callback);
        }
        else
        {
            OSDOBJLISTDIRBITMAP_C * oo_c = (OSDOBJLISTDIRBITMAP_C *) obj;
            CreateListObjExtension(oo, oo_c->Callback);
        }
    /* fall through */
    case OSDOBJ_TYPE_DIR_BITMAP:
        if( is_truecolour)
        {
            bmotc = (OSDOBJDIRBITMAP_TRUECOLOUR_C *) obj;
            oo->dirbitmap.x_offset = bmotc->x_offset;
            oo->dirbitmap.y_offset = bmotc->y_offset;
            oo->dirbitmap.bm   = bmotc->bm;
            oo->dirbitmap.scale = bmotc->scale;
            /* No colour map for direct bitmap, Global colourmap must be used by DV*/
        }
        else
        {
            bmo = (OSDOBJDIRBITMAP_C *) obj;
            oo->dirbitmap.x_offset = bmo->x_offset;
            oo->dirbitmap.y_offset = bmo->y_offset;
            oo->dirbitmap.bm   = bmo->bm;
            oo->dirbitmap.scale = bmo->scale;
        }
        break;

    case OSDOBJ_TYPE_GENERIC:
        break;
    case OSDOBJ_TYPE_LINEAR_SCALE:
        if( is_truecolour)
        {
            OSDOBJSCALE_TRUECOLOUR_C *scale = (OSDOBJSCALE_TRUECOLOUR_C *) obj;
            oo->scale.colour1= scale->colour1;
            oo->scale.colour2= scale->colour2;
            oo->scale.pattern   = scale->pattern;
            oo->scale.period = scale->period;
            oo->scale.act_mark_wid = scale->act_mark_wid;
            oo->scale.inact_mark_wid = scale->inact_mark_wid;
        }
        else
        {
            OSDOBJSCALE_C *scale = (OSDOBJSCALE_C *) obj;
            oo->scale.colour1= argb_palette[ scale->colour1];
            oo->scale.colour2= argb_palette[scale->colour2];
            oo->scale.pattern   = scale->pattern;
            oo->scale.period = scale->period;
            oo->scale.act_mark_wid = scale->act_mark_wid;
            oo->scale.inact_mark_wid = scale->inact_mark_wid;
        }
       break;

    case OSDOBJ_TYPE_LINEAR_SCALE_LIST:
    /* This type is not supported */
    /* fall through */

    default:
        DBG((CVR_ERR, MOD_LGC, "APICreateObject: unknown object type %d", oo->gen.type));
        /* Delete The Object here */
        LGFreeObject(oo);
        davinci_rc = ERR_DAVINCI_UNIMPLEMENTED;
        break;
    }

    *tag = oo;

    DBG((CVR_API, MOD_LGC, "APICreateObject - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}


/* To be investigated where the bitmap data & palette are being deleted
If they are not getting deleted any where (including application), then the date & palette
have to be freed here */
STATUS APIDeleteObject(TAG obj)
{
    DAVINCI_DECL;
    GET_OO(OSDOBJ, obj); /*If obj is null, the macro returns error */
    {
	  DBG((CVR_API, MOD_LGC, "APIDeleteObject"));
    }
	/* Delete extensions & other internally allocated memory if any  */
    switch(oo->gen.type & (~OSDOBJ_TRUECOLOUR_MASK))
    /*Object type is masked with ~OSDOBJ_TRUECOLOUR_MASK so that, all the objects will be handled in side switch*/
    {
    case OSDOBJ_TYPE_STRING_FONT_LIST:
        DeleteListObjExtension(obj);
        /* fall through */
    case OSDOBJ_TYPE_STRING_FONT:
        if(oo->textfont.text)
            daVinciHEAP_free(oo->textfont.text);
        break;

    case OSDOBJ_TYPE_LANG_FONT_LIST:
        DeleteListObjExtension(obj);
        /* fall through */
    case OSDOBJ_TYPE_LANG_FONT:
        /* No action required */
        break;

    case OSDOBJ_TYPE_CHECK_BOX_LIST:
        DeleteListObjExtension(obj);
        /* fall through */
    case OSDOBJ_TYPE_CHECK_BOX:

        break;


    case OSDOBJ_TYPE_DIR_BITMAP_LIST:
        DeleteListObjExtension(obj);
        /* fall through */
    case OSDOBJ_TYPE_DIR_BITMAP:
        /* No action required; object will be deleted at the end of the function */
        break;

    case OSDOBJ_TYPE_INDIR_BITMAP_LIST:
        DeleteListObjExtension(obj);
        /* fall through */
    case OSDOBJ_TYPE_INDIR_BITMAP:
        break;

    case OSDOBJ_TYPE_GENERIC:
        break;
    case OSDOBJ_TYPE_LINEAR_SCALE:
        break;
    default:
        davinci_rc = ERR_DAVINCI_BADPARAM;
    }

    LGFreeObject(obj);
    DBG((CVR_API, MOD_LGC, "APIDeleteObject - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

#ifndef UNIT_TESTING
STATUS APISetOSDObjectArea(TAG obj, TAG area_tag)
{
    DAVINCI_DECL;
    GET_OO(OSDOBJ_GENERIC, obj);
    {
	DBG((CVR_API, MOD_LGC, "APISetOSDObjectArea"));
    }
    DAVINCI_CHECK_AREA_TAG(area_tag);
    DAVINCI_IF {
        oo->area = area_tag;
    }
    DBG((CVR_API, MOD_LGC, "APISetOSDObjectArea - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS APISetOSDObjectPos(TAG obj, USHORT x, USHORT y)
{
    GET_OO(OSDOBJ_GENERIC, obj);
    {
	DBG((CVR_API, MOD_LGC, "APISetOSDObjectPos"));
    }
    oo->x = x;
    oo->y = y;
    DBG((CVR_API, MOD_LGC, "APISetOSDObjectPos - status:0x%0X", OK));
    return OK;
}


STATUS APISetOSDObjectSize(TAG obj, USHORT height, USHORT width)
{
    GET_OO(OSDOBJ_GENERIC, obj);
    {
	DBG((CVR_API, MOD_LGC, "APISetOSDObjectSize"));
    }
    oo->w = width;
    oo->h = height;
    DBG((CVR_API, MOD_LGC, "APISetOSDObjectSize - status:0x%0X", OK));
    return OK;
}

#endif

/* Legacy (8bit)  OSDObjects must NOT use this API */
STATUS APISetOSDObjectFormatTrueColour(TAG obj,
                                        const OSDOBJFORMAT_TRUECOLOUR *format)
{
    DAVINCI_DECL;
    GET_OO(OSDOBJ_GENERIC, obj);
    {
	  DBG((CVR_API, MOD_LGC, "APISetOSDObjectFormatTrueColour"));
    }
    if(oo == NULL || format== NULL || 0 ==(oo->type & OSDOBJ_TRUECOLOUR_MASK))
    {
        davinci_rc = ERR_DAVINCI_BADPARAM;
    }
    else
    {
        memcpy(&(oo->format),format, sizeof(OSDOBJFORMAT_TRUECOLOUR));

        /*Store the pointer of the OSDOBJFORMAT supplied
        This is used in the API, APIGetOSDObjectFormat, which is being used
        by legacy C EPG.
        This may also be used to free the OSDOBJFORMAT during the destruction of
        the OSDObject */

        /*   oo->format_legacy may be used to free the OSDOBJFORMAT
        during the destruction of the OSDObject,
        There is no harm in storing the pointer */
        oo->format_legacy = (OSDOBJFORMAT *)format;
    }

    DBG((CVR_API, MOD_LGC, "APISetOSDObjectFormatTrueColour - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

/* TrueColour (32bit)  OSDObjects must NOT use this API */
STATUS APISetOSDObjectFormat(TAG obj, const OSDOBJFORMAT *format)
{
    DAVINCI_DECL;
    GET_OO(OSDOBJ_GENERIC, obj);
    {
	  DBG((CVR_API, MOD_LGC, "APISetOSDObjectFormat"));
    }
    if( format== NULL ) /*rjr: C_EPG, DV3 || (oo->type & OSDOBJ_TRUECOLOUR_MASK))*/
    {
        SET_STATUS(ERR_DAVINCI_BADPARAM);
    }
    else
    {

        oo->format.border         = format->border;
        oo->format.border_colour1 = argb_palette[format->border_colour1];
        oo->format.border_colour2 = argb_palette[format->border_colour2] ;
        oo->format.border_width   = format->border_width;
        oo->format.fill_colour    =  argb_palette[format->fill_colour];

        /*Store the pointer of the OSDOBJFORMAT supplied
        This is used in the API, APIGetOSDObjectFormat, which is being used
        by legacy C EPG.
        This may also be used to free the OSDOBJFORMAT during the destruction of
        the OSDObject */
        oo->format_legacy = (OSDOBJFORMAT *)format; /* Bala - BUILD */
    }

    DBG((CVR_API, MOD_LGC, "APISetOSDObjectFormat - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

#ifndef UNIT_TESTING
/*
* Function Name: APISetOSDObjectNext
*    osdobj.h has been modified to implement this function
*   added "TAG next" field to the OSDOBJ_COMMON (OSDOBJ_STRUCT equivalent of Core4)
*
*/
STATUS APISetOSDObjectNext(TAG obj, TAG next_obj)
{
    DAVINCI_DECL;
    GET_OO(OSDOBJ_GENERIC, obj);
    {
	DBG((CVR_API, MOD_LGC, "APISetOSDObjectNext"));
    }
    DAVINCI_CHECK_POINTER(next_obj);
    DAVINCI_IF
    {
        oo ->next = next_obj;
    }
    DBG((CVR_API, MOD_LGC, "APISetOSDObjectNext - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS APIGetOSDObjectType(TAG obj, USHORT *type)
{
    DAVINCI_DECL;
    GET_OO(OSDOBJ_GENERIC, obj);
    {
	DBG((CVR_API, MOD_LGC, "APIGetOSDObjectType"));
    }
    DAVINCI_CHECK_POINTER(type);
    DAVINCI_IF
    {
        *type = oo->type;
    }
    DBG((CVR_API, MOD_LGC, "APIGetOSDObjectType - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS APIGetOSDObjectArea(TAG obj, TAG *area_tag)
{
    DAVINCI_DECL;
    GET_OO(OSDOBJ_GENERIC, obj);
    {
	  DBG((CVR_API, MOD_LGC, "APIGetOSDObjectArea"));
    }
    DAVINCI_CHECK_POINTER(area_tag);
    DAVINCI_IF
    {
        *area_tag = oo->area;
    }
    DBG((CVR_API, MOD_LGC, "APIGetOSDObjectArea - status:0x%0X", OK));
    return OK;
}

STATUS APIGetOSDObjectPos(TAG obj, USHORT *x, USHORT *y)
{
    DAVINCI_DECL;
    GET_OO(OSDOBJ_GENERIC, obj);
    {
	  DBG((CVR_API, MOD_LGC, "APIGetOSDObjectPos"));
    }
    if( !x || !y)
    {
        davinci_rc = ERR_DAVINCI_BADPARAM;

    }else{
        *x = oo->x;
        *y = oo->y;
    }
    DBG((CVR_API, MOD_LGC, "APIGetOSDObjectPos - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS APIGetOSDObjectSize(TAG obj, USHORT *height, USHORT *width)
{
    DAVINCI_DECL;
    GET_OO(OSDOBJ_GENERIC, obj);
    {
	  DBG((CVR_API, MOD_LGC, "APIGetOSDObjectSize"));
    }
    DAVINCI_CHECK_POINTER(height);
    DAVINCI_CHECK_POINTER(width);
    DAVINCI_IF
    {
        *width = oo->w;
        *height = oo->h;
    }
    DBG((CVR_API, MOD_LGC, "APIGetOSDObjectSize - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS APIGetOSDObjectFormat(TAG obj, const OSDOBJFORMAT **format)
{
    DAVINCI_DECL;
    GET_OO(OSDOBJ_GENERIC, obj);
    {
	  DBG((CVR_API, MOD_LGC, "APIGetOSDObjectFormat"));
    }
    if(  (oo->type & OSDOBJ_TRUECOLOUR_MASK) )
    {
        davinci_rc = ERR_DAVINCI_BADPARAM; /* Object passed in was a true colour one */
    }
    else
    {
        DAVINCI_CHECK_POINTER(format);
        DAVINCI_IF
        {
            *format = oo->format_legacy;
        }
    }

    DBG((CVR_API, MOD_LGC, "APIGetOSDObjectFormat - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS APIGetOSDObjectFormatTrueColour(TAG obj, const OSDOBJFORMAT_TRUECOLOUR **format)
{
    DAVINCI_DECL;
    GET_OO(OSDOBJ_GENERIC, obj);
    {
	  DBG((CVR_API, MOD_LGC, "APIGetOSDObjectFormatTrueColour"));
    }
    if( (oo->type & OSDOBJ_TRUECOLOUR_MASK) == 0)
    {
        davinci_rc = ERR_DAVINCI_BADPARAM; /* Object passed out was palette based */
    }
    else
    {
        DAVINCI_CHECK_POINTER(format);
        DAVINCI_IF
        {
            *format = &(oo->format);
        }
    }
    DBG((CVR_API, MOD_LGC, "APIGetOSDObjectFormatTrueColour - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

#if 0
/* Not used by SkyLife */
static STATUS DrawBitmap(TAG area, bitmap *bm, int x, int y)
{
    LGDavinciArea *da = area;
    DAVINCI_DECL;
    DAVINCI_CHECK_POINTER(area);
    DAVINCI_CHECK_POINTER(bm);
    DAVINCI_RETURN_IF_FAILED;
    if(bm->data != NULL)
    {
        int w = bm->width;
        int h = bm->height;
        BITMAP_IMAGE image;
        image.bitmap_type = BITMAP_IMAGE_CORE_BITMAP_TYPE;
        image.prefix_type = BITMAP_IMAGE_NDS_PREFIX_TYPE;
        image.bm = bm;
        image.colour_map = NULL;
        image.scale = SF_1_1;
        DAVINCI(APIDrawImage(area, x, y, &image, 0));
/*        daVinci3_BlitPaletteImageData2D(LGClientID, da->canvas, x, y,
                                        x + w - 1, y + h - 1, bm->data,
                                        w, w, h, 0, 0, NULL);
*/
    }
    else
    {
        daVinci3_ClearRect(LGClientID, da->canvas, x, y, bm->width, bm->height);
    }

    return davinci_rc;
}

#endif

/*
* Function Name: APIGetOSDObjectNext
*    osdobj.h has been modified to implement this function
*   added next field to the OSDOBJ_COMMON (OSDOBJ_STRUCT equivalent of Core4)
*
*/
STATUS APIGetOSDObjectNext(TAG obj, TAG *next_obj)
{
   DAVINCI_DECL;
   GET_OO(OSDOBJ_GENERIC, obj);
   {
	  DBG((CVR_API, MOD_LGC, "APIGetOSDObjectNext"));
   }
   DAVINCI_CHECK_POINTER(next_obj);
    DAVINCI_IF{
        *next_obj = oo ->next;
    }
    DBG((CVR_API, MOD_LGC, "APIGetOSDObjectNext - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS APIDrawOSDObject(TAG obj, enum DR_OPT option)
{
    uint32_t s = NOT_OK;
    const UBYTE *text;
    USHORT istruecolour;
    OSDOBJ *oobj = obj;
    ULONG length = 0;
    DAVINCI_DECL;
    GET_OO(OSDOBJ_GENERIC, obj);
    {
	 DBG((CVR_API, MOD_LGC, "APIDrawOSDObject"));
    }
    istruecolour = oobj->gen.type & (OSDOBJ_TRUECOLOUR_MASK) ? 1: 0;

    if(option == DR_BG_ONLY || option == DR_ALL)
    {
            s = APIDrawBorderTrueColour(oo->area, (USHORT)(oo->x), (USHORT)(oo->x + oo->w) , (USHORT)(oo->y),
                          (USHORT)(oo->y + oo->h) , &(oo->format));
    }
    if(oo->type == OSDOBJ_TYPE_GENERIC || oo->type == OSDOBJ_TYPE_GENERIC_TRUECOLOUR)
    {
        if(option == DR_BG_ONLY || option == DR_ALL)
            return s;
        else
            return ERROR;
    }

    switch(oo->type & (~OSDOBJ_TRUECOLOUR_MASK))
    {
        case OSDOBJ_TYPE_STRING_FONT:
        case OSDOBJ_TYPE_STRING_FONT_LIST:
            {
                OSDOBJ_TEXTFONT *oot = obj;
                if(oot->text != NULL)
                s = APIDrawTextFontTrueColour(oot->area, (USHORT)(oot->x + oot->rm), (USHORT)(oot->y + oot->tm),
                                        (USHORT)(oot->w - oot->rm - oot->lm),
                                        (USHORT)(oot->h - oot->tm - oot->bm),
                                        oot->text, &(oot->font));


            }
            break;
        case OSDOBJ_TYPE_LANG_FONT:
        case OSDOBJ_TYPE_LANG_FONT_LIST:
            {
                OSDOBJ_LANGFONT * lf = (OSDOBJ_LANGFONT *)obj;
                s = APIExtractLanguageText(lf->text_no, &text);
                if(s == OK)
                {
                    s = APIDrawTextFontTrueColour(lf->area, (USHORT)(lf->x + lf->rm), (USHORT)(lf->y + lf->tm),
                                        (USHORT)(lf->w - lf->rm - lf->lm),
                                        (USHORT)(lf->h - lf->tm - lf->bm),
                                        text, &(lf->font));
                }

            }
            break;
        case OSDOBJ_TYPE_CHECK_BOX:
        case OSDOBJ_TYPE_CHECK_BOX_LIST:
            {

                OSDOBJ_CHECKBOX *ooc = (OSDOBJ_CHECKBOX *)obj;
                if( ooc->ischecked)
                {
                    s = APIDrawImage(ooc->area, (USHORT)(ooc->x + ooc->x_offset), (USHORT)(ooc->y + ooc->y_offset), (const UBYTE *) &(ooc->checked.bitmapimage), length);
                }
                else
                {
                    s = APIDrawImage(ooc->area, (USHORT)(ooc->x + ooc->x_offset), (USHORT)(ooc->y + ooc->y_offset), (const UBYTE *) &(ooc->unchecked.bitmapimage), length);
                }
            }
            break;
/*
    NDSUK wanted to implement the checkbox as simple as possible.
    We cannot use NDSUK defintion as that defintion doesnt support C-EPG (legacy EPG)
*/

        case OSDOBJ_TYPE_INDIR_BITMAP:
        case OSDOBJ_TYPE_INDIR_BITMAP_LIST:
            {
                OSDOBJ_INDIRBITMAP  *OO = (OSDOBJ_INDIRBITMAP *) obj;
                BITMAP_IMAGE bitmapimage;
                bitmapimage.prefix_type = BITMAP_IMAGE_NDS_PREFIX_TYPE;
                bitmapimage.bitmap_type = BITMAP_IMAGE_CORE_BITMAP_TYPE;
                bitmapimage.bm = (BITMAP *)OO->bm;
                bitmapimage.colour_map = OO->colour_map;
                bitmapimage.scale = OO->scale;
                s = APIDrawImage(OO->area, (USHORT)(OO->x + OO->x_offset), (USHORT)(OO->y + OO->y_offset), (const UBYTE *) &bitmapimage, length);
            }
            break;

        case OSDOBJ_TYPE_DIR_BITMAP:
        case OSDOBJ_TYPE_DIR_BITMAP_LIST:
            {
                OSDOBJ_DIRBITMAP  *OO = (OSDOBJ_DIRBITMAP *) obj;
                BITMAP_IMAGE bitmapimage;
                bitmapimage.prefix_type = BITMAP_IMAGE_NDS_PREFIX_TYPE;
                bitmapimage.bitmap_type = BITMAP_IMAGE_CORE_BITMAP_TYPE;
                bitmapimage.bm = (BITMAP *)OO->bm;
                bitmapimage.colour_map = NULL;
                bitmapimage.scale = OO->scale;
                s = APIDrawImage(OO->area, (USHORT)(OO->x + OO->x_offset), (USHORT)(OO->y + OO->y_offset), (const UBYTE *) &bitmapimage, length);
            }
            break;

        case OSDOBJ_TYPE_LINEAR_SCALE:

            s = LGDrawScaleObj(obj, option);

            break;
        case OSDOBJ_TYPE_LINEAR_SCALE_LIST:

        default:
            DBG((CVR_ERR, MOD_LGC, "APIDrawOSDObject: Unimplemented object type %d", oo->type));
            s = ERR_DAVINCI_UNIMPLEMENTED;
            break;
    } /*End of switch(oo->type & (~OSDOBJ_TRUECOLOUR_MASK)) */
    SET_STATUS(s);
    /*SMReleaseSemaphore();*/
    DBG((CVR_API, MOD_LGC, "APIDrawOSDObject - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

#endif
STATUS APISetFontFormat(TAG obj, const FONT_FORMAT *font)
{
    DAVINCI_DECL;
    OSDOBJ_GENERIC *OO = obj;
    DBG((CVR_API, MOD_LGC, "APISetFontFormat"));
    if(OO == NULL) 
    {
        DBG((CVR_ERR, MOD_LGC, "Macro GET_OO - status:0x%0X", ERROR));
        return ERROR;
    }
    
    if(OO->type == OSDOBJ_TYPE_STRING_FONT || OO->type == OSDOBJ_TYPE_STRING_FONT_LIST)
    {
        GET_OO(OSDOBJ_TEXTFONT, obj);
        oo->font_legacy = font; /* For legacy support APIGetFontFormat */
        davinci_rc = convertFontFormat(font, & oo->font);
    }
    else  if(OO->type == OSDOBJ_TYPE_LANG_FONT || OO->type == OSDOBJ_TYPE_LANG_FONT_LIST)
    {
        GET_OO(OSDOBJ_LANGFONT, obj);
        oo->font_legacy = font; /* For legacy support APIGetFontFormat */
        davinci_rc = convertFontFormat(font, & oo->font);
    }
    else
    {
        davinci_rc = ERR_DAVINCI_BADPARAM;
    }

    DBG((CVR_API, MOD_LGC, "APISetFontFormat - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS APISetFontFormatTrueColour(TAG obj, const FONT_FORMAT_TRUECOLOUR *font)
{
    DAVINCI_DECL;
    OSDOBJ_GENERIC *OO = obj;
    DBG((CVR_API, MOD_LGC, "APISetFontFormatTrueColour"));
    if(OO == NULL) 
    {
        DBG((CVR_ERR, MOD_LGC, "Macro GET_OO - status:0x%0X", ERROR));
        return ERROR;
    }
    
    DAVINCI_CHECK_POINTER(font);
    DAVINCI_IF
    {
        if(OO->type == OSDOBJ_TYPE_STRING_FONT_TRUECOLOUR || OO->type == OSDOBJ_TYPE_STRING_FONT_TRUECOLOUR_LIST)
        {
            GET_OO(OSDOBJ_TEXTFONT, obj);
            oo->font_legacy = (FONT_FORMAT*)font; /* Useful in destruction of the obj */
            memcpy( &(oo->font),font, sizeof(FONT_FORMAT_TRUECOLOUR));

        }
        else    if(OO->type == OSDOBJ_TYPE_LANG_FONT_TRUECOLOUR  || OO->type == OSDOBJ_TYPE_LANG_FONT_TRUECOLOUR_LIST)
        {
            GET_OO(OSDOBJ_LANGFONT, obj);
            oo->font_legacy = (FONT_FORMAT*)font; /* Useful in destruction of the obj */
            memcpy( &(oo->font),font, sizeof(FONT_FORMAT_TRUECOLOUR));
        }
        else
        {
            davinci_rc = ERR_DAVINCI_BADPARAM;
        }
    }
    DBG((CVR_API, MOD_LGC, "APISetFontFormatTrueColour - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

#ifndef UNIT_TESTING
STATUS APIGetFontFormat(TAG obj, FONT_FORMAT **font_format)
{
    DAVINCI_DECL;
    OSDOBJ_GENERIC *OO = obj;
    DBG((CVR_API, MOD_LGC, "APIGetFontFormat"));
    if(OO == NULL) 
    {
        DBG((CVR_ERR, MOD_LGC, "Macro GET_OO - status:0x%0X", ERROR));
        return ERROR;
    }    
    DAVINCI_CHECK_POINTER(font_format);
    DAVINCI_RETURN_IF_FAILED;

    if(OO->type == OSDOBJ_TYPE_STRING_FONT || OO->type == OSDOBJ_TYPE_STRING_FONT_LIST)
    {
        GET_OO(OSDOBJ_TEXTFONT, obj);
        *font_format = (FONT_FORMAT *)oo->font_legacy; /* Bala - BUILD*/
    }
    else if(OO->type == OSDOBJ_TYPE_LANG_FONT || OO->type == OSDOBJ_TYPE_LANG_FONT_LIST)
    {
        GET_OO(OSDOBJ_LANGFONT, obj);
        *font_format = (FONT_FORMAT *)oo->font_legacy; /* Bala - BUILD*/
        DAVINCI_CHECK_POINTER(*font_format);
    }
    else
    {
        davinci_rc = ERR_DAVINCI_BADPARAM;
    }

    DBG((CVR_API, MOD_LGC, "APIGetFontFormat - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS APIGetFontFormatTrueColour(TAG obj, const FONT_FORMAT_TRUECOLOUR **font_format)
{
    DAVINCI_DECL;
    OSDOBJ_GENERIC *OO = obj;
    DBG((CVR_API, MOD_LGC, "APIGetFontFormatTrueColour"));
    if(OO == NULL) 
    {
        DBG((CVR_ERR, MOD_LGC, "Macro GET_OO - status:0x%0X", ERROR));
        return ERROR;
    }
    DAVINCI_CHECK_POINTER(font_format);
    DAVINCI_RETURN_IF_FAILED;

    if(OO->type == OSDOBJ_TYPE_STRING_FONT_TRUECOLOUR || OO->type == OSDOBJ_TYPE_STRING_FONT_TRUECOLOUR_LIST)
    {
        GET_OO(OSDOBJ_TEXTFONT, obj);
        *font_format = (FONT_FORMAT_TRUECOLOUR *)oo->font_legacy;

    }
    else    if(OO->type == OSDOBJ_TYPE_LANG_FONT_TRUECOLOUR || OO->type == OSDOBJ_TYPE_LANG_FONT_TRUECOLOUR_LIST)
    {
        GET_OO(OSDOBJ_LANGFONT, obj);
        *font_format = (FONT_FORMAT_TRUECOLOUR *)oo->font_legacy;
    }
    else
    {
        davinci_rc = ERR_DAVINCI_BADPARAM;
    }

    DBG((CVR_API, MOD_LGC, "APIGetFontFormatTrueColour - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS APISetStringFontObjText(TAG obj, const UBYTE *text)
{
    STATUS status = ERROR;
    USHORT istrlength=0;
    DAVINCI_DECL;
    GET_OO(OSDOBJ_TEXTFONT, obj);
    {
	 DBG((CVR_API, MOD_LGC, "APISetStringFontObjText"));
    }
    DAVINCI_CHECK_POINTER(text);
    DAVINCI_RETURN_IF_FAILED;

	APIStrLen(text , &istrlength );

	if(text!= NULL)
    {
        if(oo->text)
            daVinciHEAP_free(oo->text);
		oo->text = daVinciHEAP_allocate(istrlength,DAVINCI_HEAP_USER_LEGACY);
    }
    if(oo->text != NULL)
    {
 		memset(oo->text,0,istrlength);
		memcpy(oo->text, text, istrlength);
        status = OK;
    }
    DBG((CVR_API, MOD_LGC, "APISetStringFontObjText - status:0x%0X", status));
    return status;
}


extern const UBYTE *strip_prefix(const UBYTE *str, int *bpc);
STATUS APIGetStringFontObjText(TAG obj, UBYTE *text, size_t length)
{
    int32_t bpc = 1;
    uint32_t length_calculated = 0;
    DAVINCI_DECL;
    GET_OO(OSDOBJ_TEXTFONT, obj);
    {
	 DBG((CVR_API, MOD_LGC, "APIGetStringFontObjText"));
    }
    DAVINCI_CHECK_POINTER(obj);
    DAVINCI_CHECK_POINTER(oo->text);
    DAVINCI_CHECK_POINTER(text);
    DAVINCI_RETURN_IF_FAILED;


    if( text != NULL )
    {
        strip_prefix(oo->text, &bpc);
        if(bpc == 1)
        {
             length_calculated = strlen((char *)(oo->text));
             length = 1 + (length<length_calculated?length: length_calculated); /* Added for '\0' character */
             if(length > MAX_STRING_FONT_TEXT_LENGTH) length = MAX_STRING_FONT_TEXT_LENGTH;
             memset(text,0,length);
             strncpy((char *)text,(char *)(oo->text),length);
        }
        else
        {
             for(length_calculated = 1; oo->text[length_calculated] || oo->text[length_calculated+1]; length_calculated+= 2);
             length = 2 +(length<length_calculated?length: length_calculated); /* adding 1 byte for string prefix & adding 2 bytes for null termination in case of unicode string*/
             if(length > MAX_STRING_FONT_TEXT_LENGTH) length = MAX_STRING_FONT_TEXT_LENGTH;
             memset(text,0,length);
             memcpy(text,oo->text,length);
        }
    }
    else
    {
        davinci_rc = ERR_DAVINCI_BADPARAM;
    }
    DBG((CVR_API, MOD_LGC, "APIGetStringFontObjText - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS APISetCheckBoxState(TAG obj, BOOLEAN set)
{
  DAVINCI_DECL;
  GET_OO(OSDOBJ_CHECKBOX, obj);
  {
     DBG((CVR_API, MOD_LGC, "APISetCheckBoxState"));
  }
  oo->ischecked = set;
  DBG((CVR_API, MOD_LGC, "APISetCheckBoxState - status:0x%0X", CORE_STATUS));
  return CORE_STATUS;
}

STATUS APIGetCheckBoxState(TAG obj, BOOLEAN *set)
{
    DAVINCI_DECL;
    GET_OO(OSDOBJ_CHECKBOX, obj);
    {
	 DBG((CVR_API, MOD_LGC, "APIGetCheckBoxState"));
    }
    DAVINCI_CHECK_POINTER(set);
    DAVINCI_IF
    {
        *set = oo->ischecked;
    }
    DBG((CVR_API, MOD_LGC, "APIGetCheckBoxState - status:0x%0X", OK));
    return OK;
}
/* Lang Font */
STATUS APISetLangTextNo(TAG obj, USHORT text_no)
{
    GET_OO(OSDOBJ_LANGFONT, obj);
    {
	DBG((CVR_API, MOD_LGC, "APISetLangTextNo"));
    }
    oo->text_no = text_no;
    DBG((CVR_API, MOD_LGC, "APISetLangTextNo - status:0x%0X", OK));
    return OK;
}
STATUS APIGetLangTextNo(TAG obj, USHORT *text_no)
{
    GET_OO(OSDOBJ_LANGFONT, obj);
    {
	  DBG((CVR_API, MOD_LGC, "APIGetLangTextNo"));
    }
    if( text_no != NULL)
    {
        *text_no = oo->text_no;
    }
    else
    {
        DBG((CVR_ERR, MOD_LGC, "APIGetLangTextNo - status:0x%0X", ERROR));
        return ERROR;
    }
    DBG((CVR_API, MOD_LGC, "APIGetLangTextNo - status:0x%0X", OK));
    return OK;
}

/* Deprecated types are not supported any more
* Please see core4 reference manual/userguide for deprecated string object types */
/* The above API name & functinality do not match. Actualy LangText number is to be set.
 But in code, LANG_FONT text has been set
STATUS APISetLangTextNo(TAG tag, USHORT text_no)
{
    GET_OO(OSDOBJ_LANGTEXT, obj);
    {
       DBG((CVR_API, MOD_LGC, "APISetLangTextNo"));
    }
    oo->text_no = text_no;
    DBG((CVR_API, MOD_LGC, "APISetLangTextNo - status:0x%0X", OK));
    return OK;
}
One of the above two APIs need to be discarded. Since NDS UK Changed the Name of the Object
OSDOBJ_LANGTEXT ot OSDOBJ_LANG_FONT, its good to keep the above API */

/* Other types are not supported here.
* Please see core4 reference manual/userguide for deprecated string object types */



#if 0
 The deprecated types are not supported any more. So, used are the above APIs
//rjr  TBV ;
STATUS APISetLangTextNo(TAG obj, USHORT text_no)
{
    STATUS retstate= NOT_OK;
    OSDOBJ_LANGTEXT *oolt =NULL;
    OSDOBJ_LANGFONT *oolf =NULL;
    GET_OO(OSDOBJ_GENERIC,obj);
    {
	  DBG((CVR_API, MOD_LGC, "APISetLangTextNo"));
    }
    switch (oo->gen.type)
    {
        case OSDOBJ_TYPE_LANG_TEXT:
            oolt = obj;
            oolt->text_no = text_no;
            retstate = OK;
            break;
        case OSDOBJ_TYPE_LANG_FONT:
            oolf = obj;
            oolf->text_no = text_no;
            retstate = OK;
            break;
    }
    DBG((CVR_API, MOD_LGC, "APISetLangTextNo - status:0x%0X", retstate));
    return retstate;
}

//rjr TBV
STATUS APIGetLangTextNo(TAG tag, USHORT *text_no)
{
    STATUS retstate= NOT_OK;
    OSDOBJ_LANGTEXT *oolt =NULL;
    OSDOBJ_LANGFONT *oolf =NULL;
    GET_OO(OSDOBJ_GENERIC,obj);
    {
	  DBG((CVR_API, MOD_LGC, "APIGetLangTextNo"));
    }
    switch (oo->gen.type)
    {
        case OSDOBJ_TYPE_LANG_TEXT:
            oolt = obj;
            *text_no = oolt->text_no;
            retstate = OK;
            break;
        case OSDOBJ_TYPE_LANG_FONT:
            oolf = obj;
            *text_no = oolf->text_no;
            retstate = OK;
            break;
    }
    DBG((CVR_API, MOD_LGC, "APIGetLangTextNo - status:0x%0X", retstate));
    return retstate;
}

#endif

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
 *      cm_set      : NOT USED as of now: Pointer to colour map to be used when checkbox is set (for indirect bitmaps only)
 *      cm_clear    : NOT USED as of now: Pointer to colour map to be used when checkbox is clear (for indirect bitmaps only)
 *
 * Changes:
 * Returns:
 *      status      : ERROR, OK
 **********************************************************************************************/
STATUS APISetCheckBoxBitmaps(TAG tag, const BITMAP *bm_set, const BITMAP *bm_clear, const UBYTE *cm_set, const UBYTE *cm_clear)
{
    GET_OO(OSDOBJ_CHECKBOX, tag);
    {
	  DBG((CVR_API, MOD_LGC, "APISetCheckBoxBitmaps"));
    }
    if((oo->type & OSDOBJ_SPECIFIC) != OSDOBJ_TYPE_CHECK_BOX)
    {
        DBG((CVR_ERR, MOD_LGC, "APISetCheckBoxBitmaps - status:0x%0X", ERROR));
        return ERROR;
    }
    if( bm_set != NULL)
        oo->checked.bitmapimage.bm = (BITMAP *)bm_set;
    if( bm_clear != NULL)
        oo->unchecked.bitmapimage.bm = (BITMAP *)bm_clear;
    if( cm_set != NULL)
        oo->checked.bitmapimage.colour_map = cm_set;
    if( cm_clear != NULL)
        oo->unchecked.bitmapimage.colour_map = cm_clear;
    /* cm_set & cm_clear, which are color maps for the two bitmaps maintained in Legacy Core.
        Now, that, its upto the requirements to use the separate bitmaps for the checked & unchecked or to go for a da Vinci default palette
   */
    DBG((CVR_API, MOD_LGC, "APISetCheckBoxBitmaps - status:0x%0X", OK));
    return OK;
}



STATUS APISetTextMargin(TAG obj, USHORT lm, USHORT rm, USHORT tm, USHORT bm)
{
    GET_OO(OSDOBJ_TEXTFONT, obj);
    {
	DBG((CVR_API, MOD_LGC, "APISetTextMargin"));
    }
    oo ->lm = lm;
    oo->rm = rm;
    oo->tm = tm;
    oo->bm = bm;
    DBG((CVR_API, MOD_LGC, "APISetTextMargin - status:0x%0X", OK));
    return OK;
}


STATUS APIGetTextMargin(TAG obj, USHORT *lm, USHORT *rm, USHORT *tm, USHORT *bm)
{
    DAVINCI_DECL;
    GET_OO(OSDOBJ_TEXTFONT, obj);
    {
	  DBG((CVR_API, MOD_LGC, "APIGetTextMargin"));
    }
    DAVINCI_CHECK(lm && rm && tm && bm);
    DAVINCI_IF{
        *lm = oo->lm;
        *rm = oo->rm;
        *tm = oo->tm;
        *bm = oo->bm;
    }
    DBG((CVR_API, MOD_LGC, "APIGetTextMargin - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}



/************************************************************************
*Moving an Object - object.c                                               *
* API Functions                                                         *
* API Move Object                                                       *
* Move an object to the new location                                    *
************************************************************************/

STATUS APIMoveObject(TAG obj, USHORT new_x, USHORT new_y, TAG new_area)
{
    /* IF new_area is null, then it means that the movement is in the same area...
    * First the copy the osd area to the given location then set the x, y and area  parameters of the object.
    */
    DAVINCI_DECL;
    LGDavinciArea *da_s = NULL;
    LGDavinciArea *da_d = NULL;
    GET_OO(OSDOBJ_GENERIC, obj);
    {
	DBG((CVR_API, MOD_LGC, "APIMoveObject"));
    }
	/*SMWaitOnSemaphore();*/
    DAVINCI_CHECK_POINTER(obj);
    DAVINCI_RETURN_IF_FAILED;
    da_s = (LGDavinciArea *)LGGetAreaPointer(((OSDOBJ_GENERIC *)(obj))->area);
    da_d = (LGDavinciArea *)LGGetAreaPointer(new_area);
    if( da_d == NULL || da_d == da_s ) /* The move is within the area */
    {
       da_d = da_s;
    }
    DAVINCI_CHECK_POINTER(da_s);
    DAVINCI(daVinci3_Blit(LGClientID,                               \
        da_d->canvas, new_x, new_y, new_x+ oo->w -1 , new_y+ oo->h -1,         \
        da_s->canvas, oo->x,oo->y, oo->x + oo->w -1, oo->y + oo->h -1, 0, 0));
    /* Application will clean the old area */
    DAVINCI( APISetOSDObjectPos(obj, new_x, new_y));
    if( da_d != da_s && davinci_rc == ERR_DAVINCI_OK)
    {
       /* moved to a different area, so associate the moved object with new area */
       DAVINCI(APISetOSDObjectArea(obj, new_area));
    }
    DBG((CVR_API, MOD_LGC, "APIMoveObject - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}
#endif

