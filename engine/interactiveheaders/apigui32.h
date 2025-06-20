/* 
* Core TRUE COLOUR APIs
*
*/
/* This file complements the file "apigui.h" for True Colour support */

#ifndef APIGUI32_H
#define APIGUI32_H

#include "hditype.h"
#include "hdiosd.h"

typedef struct tag_FONT_FORMAT_TRUECOLOUR
{
    CORE_FONT *core_font;
    UBYTE point_size;
    UBYTE font_style;
    UBYTE line_spacing; /* if 0, don't perform word 	wrapping in Core */
    ULONG bg_colour;
    ULONG fg_colour;
    ULONG emphasis_bg;
    ULONG emphasis_fg;
    UBYTE scaling_factor;
    UBYTE justification;
} FONT_FORMAT_TRUECOLOUR;


typedef struct tag_OSDOBJFORMAT_TRUECOLOUR
{
    enum BDR_STYLE border;
    ULONG border_colour1, border_colour2;
    UBYTE border_width;         /* in the range 1-8 */
    ULONG fill_colour;
}OSDOBJFORMAT_TRUECOLOUR;

typedef struct tag_TEXTFORMAT_TRUECOLOUR
{
    ULONG colour_bg;
    ULONG colour_fg;
    ULONG emphasis_bg;
    ULONG emphasis_fg;
    const FONT *font;
    UBYTE line_spacing;
    enum SF text_size;
    enum JFY justification;
}TEXTFORMAT_TRUECOLOUR;

/* Object Types */

/*
Object Type     Static  Active  List
Generic         0x0000
Lang Text       0x0001  0x0101  0x0201
String          0x0002  0x0102  0x0202
Direct Bitmap   0x0003  0x0103  0x0203
Indirect Bitmap 0x0004  0x0104  0x0204
Numerical Data  0x0005  0x0105  0x0205
Lang Font       0x0006  0x0106  0x0206
String Font     0x0007  0x0107  0x0207
Linear Scale    0x0010  0x0110  0x0210
Widgets         0x001x  0x011x  0x021x
Private         0x008x  0x018x  0x028x
*/



/* These types are passed as a field of the OSDOBJ by the Application
     to tell what type of object to be created                                        */
#define OSDOBJ_TYPE_GENERIC_TRUECOLOUR             0x8000
#define OSDOBJ_TYPE_DIR_BITMAP_TRUECOLOUR          0x8003
#define OSDOBJ_TYPE_DIR_BITMAP_TRUECOLOUR_LIST     0x8203
#define OSDOBJ_TYPE_INDIR_BITMAP_TRUECOLOUR        0x8004
#define OSDOBJ_TYPE_INDIR_BITMAP_TRUECOLOUR_LIST   0x8204
#define OSDOBJ_TYPE_LANG_FONT_TRUECOLOUR           0x8006
#define OSDOBJ_TYPE_LANG_FONT_TRUECOLOUR_LIST      0x8206
#define OSDOBJ_TYPE_STRING_FONT_TRUECOLOUR         0x8007
#define OSDOBJ_TYPE_STRING_FONT_TRUECOLOUR_LIST    0x8207
#define OSDOBJ_TYPE_LINEAR_SCALE_TRUECOLOUR        0x8010
#define OSDOBJ_TYPE_LINEAR_SCALE_TRUECOLOUR_LIST   0x8210
#define OSDOBJ_TYPE_CHECK_BOX_TRUECOLOUR           0x8011
#define OSDOBJ_TYPE_CHECK_BOX_TRUECOLOUR_LIST      0x8211


/* Mask to findout whether an OSDOBJect is of TRUE COLOUR */
#define OSDOBJ_TRUECOLOUR_MASK 0x8000

/* Function Prototypes */
STATUS APIClearAreaTrueColour(TAG area_tag, ULONG bg_colour); 


/* The below four new APIs can be avoided if we interpret the 2nd parameter runtime.
    But Murali commented that it looks like a hack. If we call it a TAG  (#defined as void* ), 
    then I think it should be acceptable.
*/
STATUS APISetOSDObjectFormatTrueColour(TAG obj, const OSDOBJFORMAT_TRUECOLOUR *format);
STATUS APIGetOSDObjectFormatTrueColour(TAG obj, const OSDOBJFORMAT_TRUECOLOUR **format);
STATUS APISetFontFormatTrueColour(TAG obj, const FONT_FORMAT_TRUECOLOUR*font_format);
STATUS APIGetFontFormatTrueColour(TAG obj, const FONT_FORMAT_TRUECOLOUR **font_format);

STATUS APIDrawLineTrueColour(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, ULONG argb, const LINE_FORMAT * style);
STATUS APIDrawRectangleTrueColour(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, ULONG true_colour);
STATUS APIDrawFrameTrueColour(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, ULONG true_colour, const LINE_FORMAT *style);
STATUS APIDrawBorderTrueColour(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, const OSDOBJFORMAT_TRUECOLOUR *format);
STATUS APIDrawTextFontTrueColour(TAG area_tag, USHORT x, USHORT y, USHORT width, USHORT height, const UBYTE * string, const FONT_FORMAT_TRUECOLOUR * format);
STATUS APISetAreaOSDFormats(TAG area_tag, OSD_FORMATS osd_formats)  ; 
STATUS APIGetAreaOSDFormats(TAG area_tag, OSD_FORMATS *osd_formats) ;
STATUS APIMarqueeCreateTrueColour( TAG osd_render, USHORT x, USHORT y, USHORT w, USHORT h,
                         UBYTE *text, FONT_FORMAT_TRUECOLOUR *ff, 
                         USHORT scroll_step, UBYTE mode, USHORT tick_delay,
                         USHORT border, 
                         ULONG group_id, ULONG *id);

STATUS APIStringFontWidthTruecolour(const UBYTE *string, const FONT_FORMAT_TRUECOLOUR*format,
                          USHORT *width);

STATUS APIConfigureGraphics(ULONG featureMask);

                          
/*  Object creation structures, used by Application 
    to pass the parameters required when an object is created */

#define OSDOBJ_CREATE_STRUCT_TRUECOLOUR    \
    USHORT object_type;         \
    USHORT x, y;                \
    USHORT width, height;       \
    const OSDOBJFORMAT_TRUECOLOUR *format;

typedef struct
{
    OSDOBJ_CREATE_STRUCT_TRUECOLOUR
} OSDOBJ_TRUECOLOUR_C;

typedef struct
{
    OSDOBJ_CREATE_STRUCT_TRUECOLOUR
} OSDOBJGENERIC_TRUECOLOUR_C;

typedef struct
{
    OSDOBJ_CREATE_STRUCT_TRUECOLOUR
    const FONT_FORMAT_TRUECOLOUR *font_format;
    USHORT lm, rm, tm, bm;  /* four margins */
    USHORT text_no;
} OSDOBJLANGFONT_TRUECOLOUR_C;

typedef struct
{
    OSDOBJ_CREATE_STRUCT_TRUECOLOUR
    const FONT_FORMAT_TRUECOLOUR *font_format;
    USHORT lm, rm, tm, bm;  /* four margins */
    USHORT text_no;
    STATUS (*Callback)(TAG obj, ULONG msg, void *payload);
} OSDOBJLISTLANGFONT_TRUECOLOUR_C;

typedef struct
{
    OSDOBJ_CREATE_STRUCT_TRUECOLOUR
    const FONT_FORMAT_TRUECOLOUR *font_format;
    USHORT lm, rm, tm, bm;  /* four margins */
} OSDOBJSTRINGFONT_TRUECOLOUR_C;

typedef struct
{
    OSDOBJ_CREATE_STRUCT_TRUECOLOUR
    const FONT_FORMAT_TRUECOLOUR *font_format;
    USHORT lm, rm, tm, bm;  /* four margins */
    STATUS (*Callback)(TAG obj, ULONG msg, void *payload);
} OSDOBJLISTSTRINGFONT_TRUECOLOUR_C;

typedef struct
{
    OSDOBJ_CREATE_STRUCT_TRUECOLOUR
    USHORT x_offset, y_offset;
    const BITMAP *bm;
    enum SF scale;
} OSDOBJDIRBITMAP_TRUECOLOUR_C;

typedef struct
{
    OSDOBJ_CREATE_STRUCT_TRUECOLOUR
    USHORT x_offset, y_offset;
    const BITMAP *bm;
    enum SF scale;
    const UBYTE *colour_map;
} OSDOBJINDIRBITMAP_TRUECOLOUR_C;

typedef struct
{
    OSDOBJ_CREATE_STRUCT_TRUECOLOUR
    USHORT x_offset, y_offset;
    BITMAP *bm;
    enum SF scale;
    STATUS (*Callback)(TAG obj, ULONG msg, void *payload);
} OSDOBJLISTDIRBITMAP_TRUECOLOUR_C;

typedef struct
{
    OSDOBJ_CREATE_STRUCT_TRUECOLOUR
    USHORT x_offset, y_offset;
    BITMAP *bm;
    enum SF scale;
    UBYTE *colour_map;
    STATUS (*Callback)(TAG obj, ULONG msg, void *payload);
} OSDOBJLISTINDIRBITMAP_TRUECOLOUR_C;

typedef struct
{
    OSDOBJ_CREATE_STRUCT_TRUECOLOUR
    ULONG colour1;
    ULONG colour2;
    enum LIN_SCL pattern;
    USHORT period;
    USHORT act_mark_wid;
    USHORT inact_mark_wid;
} OSDOBJSCALE_TRUECOLOUR_C;

typedef struct
{
    OSDOBJ_CREATE_STRUCT_TRUECOLOUR
    USHORT x_offset, y_offset;
    enum SF scale;
    const BITMAP *bm_set;
    const BITMAP *bm_clear;
    const UBYTE *cm_set;
    const UBYTE *cm_clear;
} OSDOBJCHECKBOX_TRUECOLOUR_C;

typedef struct
{
    OSDOBJ_CREATE_STRUCT_TRUECOLOUR
    USHORT x_offset, y_offset;
    enum SF scale;
    const BITMAP *bm_set;
    const BITMAP *bm_clear;
    const UBYTE *cm_set;
    const UBYTE *cm_clear;
    STATUS (*Callback)(TAG obj, ULONG msg, void *payload);
} OSDOBJLISTCHECKBOX_TRUECOLOUR_C;

#endif

/* Old APIs that require modifications */
/*
STATUS APISetAreaPalette(TAG area_tag, const OSDYUVCOLOUR *palette)
STATUS APIGetAreaPalette(TAG area_tag, OSDYUVCOLOUR **palette)
STATUS APICreateObject(const void *obj, TAG *tag)
STATUS APIDeleteObject(TAG obj)
STATUS APIDrawOSDObject(TAG obj, enum DR_OPT option)
STATUS APISetBitmapColourTable(TAG obj, const UBYTE *colour_map)
STATUS APIGetBitmapColourTable(TAG obj, const UBYTE **colour_map)
STATUS APISetCheckBoxBitmaps(TAG tag, const BITMAP *bm_set, const BITMAP *bm_clear, const UBYTE *cm_set, const UBYTE *cm_clear)
STATUS APIDrawBitmap(TAG area, USHORT x, USHORT y, const BITMAP *bm, const UBYTE *colour_map, enum SF scale)
STATUS APIMarqueeCreate( TAG osd_render, USHORT x, USHORT y, USHORT w, USHORT h,
                         UBYTE *text, FONT_FORMAT *ff, 
                         USHORT scroll_step, UBYTE mode, USHORT tick_delay,
                         USHORT border, 
                         ULONG group_id, ULONG *id)
STATUS APIGetBitmapData(TAG obj, const BITMAP **bm, enum SF *scale)
STATUS APIGetBitmapObjectOfset(TAG tag, USHORT *x_offset, USHORT *y_offset)
 STATUS APISetBitmapData(TAG obj, const BITMAP *bm, enum SF scale)
STATUS APISetBitmapObjectOfset(TAG tag, USHORT x_offset, USHORT y_offset)
STATUS APISetBitmapColourTable(TAG obj, const UBYTE *colour_map)
STATUS APIGetBitmapColourTable(TAG obj, const UBYTE **colour_map)
 (Some more APIs will be added to this list)

*/

