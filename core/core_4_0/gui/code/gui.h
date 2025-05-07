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
*  $Revision:   1.17  $$Author:   Couls  $$Date:   07 Mar 2002 10:13:46  $
*
******************************************************************************/

/* screen size */
/* screen size */
#ifndef SCREEN_WIDTH
#define SCREEN_WIDTH    (720)
#endif

#define SCREEN_HEIGHT   576


/*  Global data */
/* state where initialised, used, modified */

/* initialised in gui.h when pool is created */
/* used by all modules the want to allocate memory from pool */
/* never modified once set up */
extern POOL *osdobj_pool;

/* declared in drtxtln.c */
/* used by several low level drawing functions and needs semaphore protection */
extern UBYTE line_buf[];

/* class structures */
extern const OSDOBJCLASS generic_obj_class;

#ifdef OLD_FONT_DEF_USED
extern const OSDOBJCLASS lang_text_obj_class;
extern const OSDOBJCLASS list_lang_text_obj_class;

extern const OSDOBJCLASS string_obj_class;
extern const OSDOBJCLASS list_string_obj_class;
#endif

extern const OSDOBJCLASS lang_font_obj_class;
extern const OSDOBJCLASS list_lang_font_obj_class;

extern const OSDOBJCLASS string_font_obj_class;
extern const OSDOBJCLASS list_string_font_obj_class;

extern const OSDOBJCLASS dir_bitmap_obj_class;
extern const OSDOBJCLASS indir_bitmap_obj_class;
extern const OSDOBJCLASS list_dir_bitmap_obj_class;
extern const OSDOBJCLASS list_indir_bitmap_obj_class;

extern const OSDOBJCLASS scale_obj_class;

extern const OSDOBJCLASS check_box_obj_class;
extern const OSDOBJCLASS act_check_box_obj_class;
extern const OSDOBJCLASS list_check_box_obj_class;


/* Function Prototypes */

/* functions in creatobj.c */
STATUS CreateObject(const void *obj, TAG *tag, USHORT obj_size);
STATUS DeleteObject(TAG obj);

/* functions in osdobj.c */
STATUS GetObjectType(TAG tag, USHORT *type);
STATUS SetObjectType(TAG tag, USHORT *type);
STATUS ValidateFunctionPointer(STATUS (*Callback)(TAG obj, ULONG msg, void *payload));

/* functions is gui.c */ 
void AccessLineBuf(void);
void ReleaseLineBuf(void);


/* functions in draw.c */
STATUS DrawBorderObj(OSDOBJ *obj);
STATUS DrawBorder(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, OSDOBJFORMAT *format);
STATUS DrawMultiRow(TAG hw_area, USHORT x, USHORT y_base, USHORT width, USHORT height, UBYTE *l_buf);
UBYTE NearestColourYuv(OSDRGBCOLOUR *rgb, OSDYUVCOLOUR *yuv_palette, USHORT cols, USHORT exclude);

/* functions in textdraw.c */
#ifdef OLD_FONT_DEF_USED
STATUS DrawMultiTextObj(TAG tag, const TEXTFORMAT *format, USHORT lm, USHORT rm, USHORT tm, USHORT bm, const UBYTE *string);
#endif
STATUS DrawMultiTextFontObj(TAG tag, const FONT_FORMAT *font_format, USHORT lm, USHORT rm, USHORT tm, USHORT bm, const UBYTE *string);

/* functions in textobj.c */
STATUS ExtractLangText(USHORT text_no, const UBYTE **string);
STATUS CopyLangText(USHORT text_no, UBYTE *string, USHORT len);

#ifdef OLD_FONT_DEF_USED
/* functions in lntxtobj.c */
STATUS GetLangTextTextNo(TAG obj, USHORT *text_no);
STATUS SetLangTextTextNo(TAG obj, USHORT text_no);
STATUS GetLangTextTextFormat(TAG obj, const TEXTFORMAT **text_format);
STATUS SetLangTextTextFormat(TAG obj, const TEXTFORMAT *text_format);
STATUS GetLangTextMargin(TAG obj, USHORT *lm, USHORT *rm, USHORT *tm, USHORT *bm);
STATUS SetLangTextMargin(TAG obj, USHORT lm, USHORT rm, USHORT tm, USHORT bm);

/* functions in strnobj.c */
STATUS GetStringTextNo(TAG obj, USHORT *text_no);
STATUS SetStringTextTextNo(TAG obj, USHORT text_no);
STATUS GetStringTextFormat(TAG obj, const TEXTFORMAT **text_format);
STATUS SetStringTextFormat(TAG obj, const TEXTFORMAT *text_format);
STATUS GetStringMargin(TAG obj, USHORT *lm, USHORT *rm, USHORT *tm, USHORT *bm);
STATUS SetStringMargin(TAG obj, USHORT lm, USHORT rm, USHORT tm, USHORT bm);
#endif /* OLD_FONT_DEF_USED */

/* functions in lnfntobj.c */
STATUS GetLangFontTextNo(TAG obj, USHORT *text_no);
STATUS SetLangFontTextNo(TAG obj, USHORT text_no);
STATUS GetLangFontFontFormat(TAG obj, const FONT_FORMAT **font_format);
STATUS SetLangFontFontFormat(TAG obj, const FONT_FORMAT *font_format);
STATUS GetLangFontMargin(TAG obj, USHORT *lm, USHORT *rm, USHORT *tm, USHORT *bm);
STATUS SetLangFontMargin(TAG obj, USHORT lm, USHORT rm, USHORT tm, USHORT bm);

/* functions in strfobj.c */
STATUS GetStringFontTextNo(TAG obj, USHORT *text_no);
STATUS SetStringFontTextNo(TAG obj, USHORT text_no);
STATUS GetStringFontFontFormat(TAG obj, const FONT_FORMAT **font_format);
STATUS SetStringFontFontFormat(TAG obj, const FONT_FORMAT *font_format);
STATUS GetStringFontMargin(TAG obj, USHORT *lm, USHORT *rm, USHORT *tm, USHORT *bm);
STATUS SetStringFontMargin(TAG obj, USHORT lm, USHORT rm, USHORT tm, USHORT bm);

/* functions in listobj.h */
STATUS CreateListObjExtension(TAG tag, STATUS (*Callback)(TAG obj, ULONG msg, void *payload));
STATUS DeleteListObjExtension(TAG tag);
OSDOBJLIST_EXT *GetListExtension(TAG tag);

/* low level bitmap drawing routine in drbitmap.c */
STATUS DrawDirectBitmap4Colour(TAG area,  USHORT x, USHORT y,  const BITMAP *bm, enum SF scale);
STATUS DrawDirectBitmap16Colour(TAG area,  USHORT x, USHORT y,  const BITMAP *bm, enum SF scale);

STATUS DrawIndirectBitmap2To4Colour(TAG area,  USHORT x, USHORT y,  const BITMAP *bm, const UBYTE *map, enum SF scale);
STATUS DrawIndirectBitmap4Colour(TAG area,  USHORT x, USHORT y,  const BITMAP *bm, const UBYTE *map, enum SF scale);
STATUS DrawIndirectBitmap2To16Colour(TAG area,  USHORT x, USHORT y,  const BITMAP *bm, const UBYTE *map, enum SF scale);
STATUS DrawIndirectBitmap4To16Colour(TAG area,  USHORT x, USHORT y,  const BITMAP *bm, const UBYTE *map, enum SF scale);
STATUS DrawIndirectBitmap16Colour(TAG area,  USHORT x, USHORT y,  const BITMAP *bm, const UBYTE *map, enum SF scale);

/* low level scale drawing routines in drscale.c */
STATUS DrawScale4Colour(OSDOBJ *scale_obj, UBYTE colour1, UBYTE colour2, enum LIN_SCL pattern, USHORT period, USHORT act, USHORT inact, USHORT scale);
STATUS DrawScale16Colour(OSDOBJ *scale_obj, UBYTE colour1, UBYTE colour2, enum LIN_SCL pattern, USHORT period, USHORT act, USHORT inact,USHORT scale);

/* 256 colour additions */
typedef struct {
   TAG obj_tag;
   OSDOBJ *obj;
   TAG hw_area_tag;
   BPP area_bpp;
} DRAW_OBJECT;

STATUS DrawGuiBitmap(BPP bm_bpp, TAG area,  USHORT x, USHORT y,  
                     const BITMAP *bm, const UBYTE *map,  enum SF scale,
                     DRAW_OBJECT *draw);

STATUS DrawScale256Colour(OSDOBJ *scale_obj, UBYTE colour1, UBYTE colour2, enum LIN_SCL pattern, USHORT period, USHORT act, USHORT inact,USHORT scale);
STATUS DrawDirectBitmap256Colour(TAG area,  USHORT x, USHORT y,  const BITMAP *bm, enum SF scale);


/* Font Support */
void   ANSIToUnicode(UBYTE *str, int max_size);

/* Standard bitmap font text drawing routine in drtxtln.c */
STATUS DrawTextLineBm(const UBYTE string[], const FONT_FORMAT *font_format, 
					  const UBYTE *c2f_lut, BOOLEAN *emphasis_on, BITMAP *text_bitmap);
USHORT StringWidthBm(const UBYTE *ch, const FONT_FORMAT *font_format, const UBYTE *c2f_lut);
UBYTE CharWidthBm(const UBYTE *ch, const FONT_FORMAT *font_format, const UBYTE *c2f_lut);

#ifdef DOUBLEBYTE_CHARSET_USED
/* Double byte character set support: */
STATUS DrawTextLineDBBm(const UBYTE string[], const FONT_FORMAT *font_format, 
						BOOLEAN *emphasis_on, BITMAP *text_bitmap);
USHORT StringWidthDBBm(const UBYTE *string, const FONT_FORMAT *font_format);
UBYTE CharWidthDBBm(const UBYTE *ch, const FONT_FORMAT *font_format);
#endif /* DOUBLEBYTE_CHARSET_USED */


