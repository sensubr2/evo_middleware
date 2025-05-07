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
*  File Name           :    osdobj.h
*  Author              :    Mans Rullgard
*  Creation Date       :    05/2006
*
*  Description         :    Legacygraphics internal declarations
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.5  $$Author:   janakiramr  $$Date:   Apr 05 2007 18:13:34  $
*
******************************************************************************/

#ifndef OSDOBJ_H
#define OSDOBJ_H

#include "osdobj32.h"
#if 0
#include "guicfg.h"

struct bitmap {
    uint8_t *data;
    int width;
    int height;
};
#define OSDOBJ_COMMON                           \
    USHORT type;                                \
    TAG next;                                   \
    TAG area;                                   \
    USHORT x, y;                                \
    USHORT w, h;                                \
    OSDOBJFORMAT format;                        \
    void *extension

typedef struct OSDOBJ_GENERIC {
    OSDOBJ_COMMON;  

} OSDOBJ_GENERIC;

/* Replaces OSDOBJ_TEXTFONT in Core */

typedef struct OSDOBJ_TEXTFONT {
    OSDOBJ_COMMON;
    FONT_FORMAT font;
    UBYTE *text;
    USHORT lm, rm, tm, bm;
} OSDOBJ_TEXTFONT;


typedef struct OSDOBJ_LANG_FONT {
    OSDOBJ_COMMON;
    FONT_FORMAT font;
    USHORT lm, rm, tm, bm;
    USHORT text_no;
} OSDOBJ_LANG_FONT;
/* Replaces OSDOBJ_LANGFONT in Core */
typedef struct
{
    OSDOBJ_COMMON;
    const FONT_FORMAT *font_format;
    USHORT lm, rm, tm, bm;  /* four margins */
    USHORT text_no;
} OSDOBJ_LANGTEXT;
/*rjr: Any one of the two OSDOBJ_LANG_FONT and OSDOBJ_LANGTEXT should be removed.
History: NDS UK Renamed  OSDOBJ_LANGTEXT to OSDOBJ_LANG_FONT of which the later name is relevent */


/* Suports NDS Direct Bitmaps */
typedef struct
{
    OSDOBJ_COMMON;
    USHORT x_offset, y_offset;
    const BITMAP *bm;
    enum SF scale;
} OSDOBJ_DIRBITMAP;

/* Supports NDS Indirect Bitmaps */
typedef struct
{
    OSDOBJ_COMMON;
    USHORT x_offset, y_offset;
    const BITMAP *bm;
    enum SF scale;
    const UBYTE *colour_map;
} OSDOBJ_INDIRBITMAP;

/*Prev Version */
/*
typedef struct OSDOBJ_CHECKBOX {
    OSDOBJ_COMMON;
    USHORT xoff, yoff;
    BOOLEAN ischecked;
    struct bitmap checked, unchecked;
} OSDOBJ_CHECKBOX;
*/

/*Version when checked in */
/* Any one of the two should go */
typedef struct OSDOBJ_CHECKBOX {
    OSDOBJ_COMMON;
    USHORT xoff, yoff;
    BOOLEAN ischecked;
    struct checkbox {
        uint8_t *data;
        uint8_t *cm;  /* cm is introduced to support own color-maps for both checked & unchecked bitmaps */
        int width;
        int height;
    } checked, unchecked;
    enum SF scale; /* scale is introduced to support scale factor in Legacy Core */
} OSDOBJ_CHECKBOX;
/*rjr: Is this added by NDS UK? */
typedef struct OSDOBJ_BITMAP {
    OSDOBJ_COMMON;
    USHORT xoff, yoff;
    struct bitmap bm;
} OSDOBJ_BITMAP;

typedef struct
{
    USHORT type;
    TAG list_control;
    TAG associate;
    STATUS (*Callback)(TAG obj, ULONG event, void *payload);
    UBYTE extra_data[LIST_EXTRA_DATA];
} OSDOBJLIST_EXT;

typedef struct LIST {
    USHORT type;
    const LIST_CONTROL *list_control;
    USHORT current_object;      /* the group index of the currently highlighted object */
    USHORT first_object;        /* the group index of the top/left most object */
    USHORT last_object;         /* the group index of the bottom/right object */
    USHORT list_index;          /* the index in the virtual list represented by the highlighted item */
} LIST;

typedef union OSDOBJ {
    struct {
        union OSDOBJ *next;
        int flag;
    } free;
/*    USHORT type;      rjr: This field has to be removed? The same exists in OSDOBJ_COMMON. Check whether this line exists in untouched DV3 code*/
    OSDOBJ_GENERIC gen;
    OSDOBJ_TEXT text;
    OSDOBJ_CHECKBOX checkbox;
    LIST list;
    OSDOBJLIST_EXT list_ext;
    OSDOBJ_LANG_FONT lang_font;
    OSDOBJ_BITMAP bitmap;
} OSDOBJ;

/* get a free entry from the object pool, or NULL if none left */
OSDOBJ *LGGetObject(USHORT type);
void LGFreeObject(OSDOBJ *obj);

STATUS CreateListObjExtension(TAG tag, STATUS (*Callback)(TAG obj, ULONG msg, void *payload));
STATUS DeleteListObjExtension(TAG tag);
OSDOBJLIST_EXT *GetListExtension(TAG tag);
#endif /* 0 */

#endif /* OSDOBJ_H */


