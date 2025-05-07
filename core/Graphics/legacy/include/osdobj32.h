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
*  File Name           :    legacy/inc/osdobj32.h
*  Author              :    Janaki Ram
*  Creation Date       :    12/2007
*
*  Description         :    Legacygraphics internal declarations
*                      :    This file is a replacement for the file "osdobj.h".
*                      :    Objects that support true colour are defined here
*                      :    osdobj.h should not be included when this file 
*                      :    is included
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.10  $$Author:   janakiramr  $$Date:   Mar 28 2007 20:31:14  $
*
******************************************************************************/


/* File Name:   legacy/inc/osdobj32.h
    First Created on: 26-12-2006
*/
/* This file will replace the file "osdobj.h" */
#ifndef OSDOBJ32_H
#define OSDOBJ32_H

#include "apigui32.h"
#include "guicfg.h"

/* OSDOBJ_START_MARKER is used to detect memory corruption in OSD Object Pool (Legacy Graphics) */
#define OSDOBJ_START_MARKER (0xABCD2008)
/* All the OSDOBJs are 32bit */
/* All the APIs dealing with these OSDOBJs have to be modified */
/* The plan is to remove the field *format_legacy in future    */
#define OSDOBJ_COMMON_TRUECOLOUR                \
    ULONG marker;                               \
    USHORT type;                                \
    TAG next;                                   \
    TAG area;                                   \
    USHORT x, y;                                \
    USHORT w, h;                                \
    OSDOBJFORMAT_TRUECOLOUR format;             \
    OSDOBJFORMAT *format_legacy;            \
    void *extension

typedef struct tag_OSDOBJ_GENERIC {
    OSDOBJ_COMMON_TRUECOLOUR;  

} OSDOBJ_GENERIC;

/* Replaces OSDOBJ_TEXTFONT in Core */
/* Also termed as STRINGFONT */
typedef struct tag_OSDOBJ_TEXTFONT {
    OSDOBJ_COMMON_TRUECOLOUR;
    FONT_FORMAT_TRUECOLOUR font;
    const FONT_FORMAT *font_legacy; /* The plan is to remove this field in future */ /* Bala - BUILD */
    USHORT lm, rm, tm, bm; /* four margins */
    UBYTE *text;
} OSDOBJ_TEXTFONT;


/* Replaces OSDOBJ_LANGFONT in Core */
typedef struct tag_OSDOBJ_LANGFONT
{
    OSDOBJ_COMMON_TRUECOLOUR;
    FONT_FORMAT_TRUECOLOUR font;
    const FONT_FORMAT *font_legacy; /* Bala - BUILD */
    USHORT lm, rm, tm, bm;  /* Four margins */
    USHORT text_no;
} OSDOBJ_LANGFONT;


/* Supports NDS Direct Bitmaps in TRUECOLOUR BORDERS etc.. */
typedef struct tag_OSDOBJ_DIRBITMAP
{
    OSDOBJ_COMMON_TRUECOLOUR;
    USHORT x_offset, y_offset;
    const BITMAP *bm;
    enum SF scale;
} OSDOBJ_DIRBITMAP;


/* Supports NDS Indirect Bitmaps */
typedef struct tag_OSDOBJ_INDIRBITMAP
{
    OSDOBJ_COMMON_TRUECOLOUR;
    USHORT x_offset, y_offset;
    const BITMAP *bm;
    enum SF scale;
    const UBYTE *colour_map;
} OSDOBJ_INDIRBITMAP;

typedef struct tag_OSDOBJ_CHECKBOX{
    OSDOBJ_COMMON_TRUECOLOUR;
    USHORT x_offset, y_offset;
    BOOLEAN ischecked;
    struct checkbox {
        BITMAP_IMAGE bitmapimage; /*uint8_t *data */
    } checked, unchecked;
} OSDOBJ_CHECKBOX;
typedef struct tag_OSDOBJ_SCALE{
    OSDOBJ_COMMON_TRUECOLOUR;
    ULONG colour1;
    ULONG colour2;
    enum LIN_SCL pattern;   /* dermines the direction and paterm of the scale */
    USHORT period;
    USHORT act_mark_wid;
    USHORT inact_mark_wid;
    SHORT scale;           /* no of pixels of the scale */
} OSDOBJ_SCALE;


typedef struct tag_OSDOBJLIST_EXT
{
    USHORT type;
    TAG list_control;
    TAG associate;
    STATUS (*Callback)(TAG obj, ULONG event, void *payload);
    UBYTE extra_data[LIST_EXTRA_DATA];
} OSDOBJLIST_EXT;

typedef struct tag_LIST {
    USHORT type;
    const LIST_CONTROL *list_control;
    USHORT current_object;      /* the group index of the currently highlighted object */
    USHORT first_object;        /* the group index of the top/left most object */
    USHORT last_object;         /* the group index of the bottom/right object */
    USHORT list_index;          /* the index in the virtual list represented by the highlighted item */
} LIST;


   
typedef union tag_OSDOBJ {
    struct {
        union tag_OSDOBJ *next;
        int flag;
    } free;
    OSDOBJ_GENERIC gen;
    OSDOBJ_LANGFONT langfont;
    OSDOBJ_TEXTFONT textfont;
    OSDOBJ_CHECKBOX checkbox;
    OSDOBJ_DIRBITMAP dirbitmap;
    OSDOBJ_INDIRBITMAP indirbitmap;
    OSDOBJ_SCALE scale;
    LIST list;
    OSDOBJLIST_EXT list_ext;
} OSDOBJ;

/* get a free entry from the object pool, or NULL if none left */
OSDOBJ *LGGetObject(USHORT type);
void LGFreeObject(OSDOBJ *obj);

STATUS CreateListObjExtension(TAG tag, STATUS (*Callback)(TAG obj, ULONG msg, void *payload));
STATUS DeleteListObjExtension(TAG tag);
OSDOBJLIST_EXT *GetListExtension(TAG tag);
STATUS convertFontFormat(const FONT_FORMAT *format, FONT_FORMAT_TRUECOLOUR *format_tc);
STATUS convertOSDObjectFormat(const OSDOBJFORMAT *format, OSDOBJFORMAT_TRUECOLOUR *format_tc);


#endif

