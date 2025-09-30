/*
	ploffscreen.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libplate.h>
#include <slim/private/libplate.h>

#ifdef SLIM_CONFIG_USE_PLATE
#ifdef SLIM_CONFIG_USE_OFFSCREEN

typedef slim_object TPLOffScreenFont;
struct iTPLOffScreenFont_ {
	TAWSFont fFont;
	TFontStyle fFontStyle;
	slim_int fCharset;
};
typedef struct iTPLOffScreenFont_ iTPLOffScreenFont;
#define TPLOffScreenFont_Lock(self) ((iTPLOffScreenFont *)slim_handle_lock(self))
#define TPLOffScreenFont_Unlock(self) (slim_handle_unlock(self))
#define TPLOffScreenFont_Locate(self) ((iTPLOffScreenFont *)slim_handle_locate(self))
#define TPLOffScreenFont_Unlocate(self) (slim_handle_unlocate(self))

static void iTPLOffScreen_TilePixelMap(iTPLOffScreen *iself, TWWWPixelMap *in_pixmap, TRect *in_r,
	slim_int in_pos_x, slim_int in_pos_y, slim_bool in_repeat_x, slim_bool in_repeat_y);

slim_bool
TPL_OffScreen_Initialize(TPL *self)
{
	slim_bool ret;
	slim_int color_type;
	TPLGlobal *global;

	global = (TPLGlobal *)self->fGlobal->fImplementation;
	color_type = global->fBrowser->fPageDepotClass.fWWWImageClass.fPixelMapTypeTo[SLIM_WWWPIXMAP_ARGB32].fNativePixelMapType;
	if (!TPixelMapOffScreenClass_Initialize(&self->fOffScreenClass, color_type)){
		return slim_false;
	}
	TOffScreenClass_SetDrawTextToOffScreenProc(&self->fOffScreenClass, global->fDrawTextToOffScreenProc);
	ret = TOpaqueList_Initialize(&self->fOffScreens);
	if (!ret){
		return slim_false;
	}
	TOpaqueList_MakeEmpty(&self->fOffScreens);
	return slim_true;
}

void
TPL_OffScreen_Finalize(TPL *self)
{
	TOpaqueList_MakeEmpty(&self->fOffScreens);
	TOpaqueList_Finalize(&self->fOffScreens);
	TPixelMapOffScreenClass_Finalize(&self->fOffScreenClass);
}

slim_pix
TPL_OffScreen_Register(TPL *self, TPLOffScreen in_offscreen)
{
	slim_pix pix;

	pix = TOpaqueList_Append(&self->fOffScreens, (slim_opaque)in_offscreen);
	return pix;
}

slim_pix
TPL_OffScreen_Unregister(TPL *self, TPLOffScreen in_offscreen)
{
	TPLOffScreen offscreen;
	TOpaqueList *list;
	slim_pix pix;

	list = &self->fOffScreens;
	pix = TOpaqueList_First(list);
	while (pix){
		offscreen = (TPLOffScreen)TOpaqueList_GetItem(list, pix);
		if (offscreen == in_offscreen){
			TOpaqueList_Remove(list, pix);
			break;
		}
		pix = TOpaqueList_Next(list, pix);
	}
	return pix;
}

/* -- TPLOffScreen */

static slim_bool
iTPLOffScreen_InitializeFontCache(iTPLOffScreen *iself)
{
	return TOpaqueList_Initialize(&iself->fFontCacheList);
}

static void
iTPLOffScreen_FinalizeFontCache(iTPLOffScreen *iself)
{
	TPLOffScreenFont offscr_font;
	iTPLOffScreenFont *ioffscr_font;
	TPLGlobal *global;
	TPWSInterface *pws_if;
	slim_pix pix;

	global = (TPLGlobal *)iself->fPL->fGlobal->fImplementation;
	pix = TOpaqueList_First(&iself->fFontCacheList);
	while (pix) {
		offscr_font = (TPLOffScreenFont)TOpaqueList_GetItem(&iself->fFontCacheList, pix);
		pws_if = global->fPWSInterface[TPLPane_GetDevice((iself->fPL->fRootPane))];
		ioffscr_font = TPLOffScreenFont_Lock(offscr_font);
		(*pws_if->fForgetFontProc)(ioffscr_font->fFont);
		TPLOffScreenFont_Unlock(offscr_font);

		slim_handle_free(offscr_font);
		pix = TOpaqueList_Next(&iself->fFontCacheList, pix);
	}
	TOpaqueList_Finalize(&iself->fFontCacheList);
}

TPLOffScreen
PLOffScreen_New(TPL *in_pl, slim_int in_width, slim_int in_height)
{
	TPLOffScreen self;
	iTPLOffScreen *iself;

	self = slim_handle_alloc(sizeof(iTPLOffScreen));
	if (self){
		iself = TPLOffScreen_Lock(self);
		iself->fPL = in_pl;
		iself->fEnabled = slim_false;
		if (!iTPLOffScreen_InitializeFontCache(iself)) {
			goto error;
		}
		iself->fData = OffScreen_New((TOffScreenClass *)&in_pl->fOffScreenClass, in_width, in_height, in_width, in_height);
		if (!iself->fData){
			iTPLOffScreen_FinalizeFontCache(iself);
			goto error;
		}
		TPLOffScreen_Unlock(self);
	}
	return self;

error:
	TPLOffScreen_Unlock(self);
	slim_handle_free(self);
	return slim_nil;
}

void
TPLOffScreen_Delete(TPLOffScreen self)
{
	iTPLOffScreen *iself;

	iself = TPLOffScreen_Lock(self);
	iTPLOffScreen_FinalizeFontCache(iself);
	TOffScreen_Delete(iself->fData);
	TPLOffScreen_Unlock(self);
	slim_handle_free(self);
}

void
TPLOffScreen_Clear(TPLOffScreen self, TColor in_color)
{
	iTPLOffScreen *iself;

	iself = TPLOffScreen_Lock(self);
	TOffScreen_Clear(iself->fData, in_color);
	TPLOffScreen_Unlock(self);
}

void
TPLOffScreen_SetEnable(TPLOffScreen self, slim_bool in_enable)
{
	iTPLOffScreen *iself;

	iself = TPLOffScreen_Locate(self);
	iself->fEnabled = in_enable;
	TPLOffScreen_Unlocate(self);
}

void
TPLOffScreen_SetVirtualSize(TPLOffScreen self, slim_int in_width, slim_int in_height)
{
	iTPLOffScreen *iself;

	iself = TPLOffScreen_Lock(self);
	TOffScreen_SetVirtualSize(iself->fData, in_width, in_height);
	TPLOffScreen_Unlock(self);
}

void
TPLOffScreen_GetVirtualSize(TPLOffScreen self, slim_int *out_width, slim_int *out_height)
{
	iTPLOffScreen *iself;

	iself = TPLOffScreen_Lock(self);
	TOffScreen_GetVirtualSize(iself->fData, out_width, out_height);
	TPLOffScreen_Unlock(self);
}

void
TPLOffScreen_GetRealSize(TPLOffScreen self, slim_int *out_width, slim_int *out_height)
{
	iTPLOffScreen *iself;

	iself = TPLOffScreen_Lock(self);
	TOffScreen_GetRealSize(iself->fData, out_width, out_height);
	TPLOffScreen_Unlock(self);
}

void
TPLOffScreen_FillRect(TPLOffScreen self, TRect *in_r, TColor in_color)
{
	iTPLOffScreen *iself;

	iself = TPLOffScreen_Lock(self);
	TOffScreen_FillRect(iself->fData, in_r, in_color, SLIM_OFFSCREEN_REDUCE_EDGE);
	TPLOffScreen_Unlock(self);
}

void
TPLOffScreen_BitBltFromPixelMap(TPLOffScreen self, slim_int in_dest_x, slim_int in_dest_y, TWWWPixelMap *in_pixmap, TRect *in_src_r)
{
	iTPLOffScreen *iself;

	iself = TPLOffScreen_Lock(self);
	TOffScreen_BitBltFromPixelMap(iself->fData, in_dest_x, in_dest_y, in_pixmap, in_src_r);
	TPLOffScreen_Unlock(self);
}

void
TPLOffScreen_AlphaBlend(TPLOffScreen self, slim_int in_src_x, slim_int in_src_y, TPLOffScreen out_offscreen, TRect *in_dest_r, slim_int in_alpha)
{
	iTPLOffScreen *iself, *ioffscreen;

	iself = TPLOffScreen_Lock(self);
	ioffscreen = TPLOffScreen_Lock(out_offscreen);
	TOffScreen_AlphaBlend(iself->fData, in_src_x, in_src_y, ioffscreen->fData, in_dest_r, in_alpha);
	TPLOffScreen_Unlock(out_offscreen);
	TPLOffScreen_Unlock(self);
}

void
TPLOffScreen_DrawFocusOutline(TPLOffScreen self, TRect *in_r, TColor in_color, slim_int in_width)
{
	iTPLOffScreen *iself;

	iself = TPLOffScreen_Lock(self);
	TOffScreen_DrawFocusOutline(iself->fData, in_r, in_color, in_width);
	TPLOffScreen_Unlock(self);
}

void
TPLOffScreen_DrawBorder(TPLOffScreen self, TRect *in_outer_r, TRect *in_inner_r, TColor *in_color, slim_int *in_type)
{
	iTPLOffScreen *iself;

	iself = TPLOffScreen_Lock(self);
	TOffScreen_DrawBorder(iself->fData, in_outer_r, in_inner_r, in_color, in_type);
	TPLOffScreen_Unlock(self);
}

void
TPLOffScreen_SetClipRect(TPLOffScreen self, TRect *in_r)
{
	iTPLOffScreen *iself;

	iself = TPLOffScreen_Lock(self);
	TOffScreen_SetClipRect(iself->fData, in_r);
	TPLOffScreen_Unlock(self);
}

void
TPLOffScreen_GetClipRect(TPLOffScreen self, TRect *out_r)
{
	iTPLOffScreen *iself;

	iself = TPLOffScreen_Lock(self);
	TOffScreen_GetClipRect(iself->fData, out_r);
	TPLOffScreen_Unlock(self);
}

void
TPLOffScreen_DrawText(TPLOffScreen self, TAWSFont in_font,
	slim_char *in_s, slim_int in_len, slim_int in_charset,
	slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height,
	TColor in_color, slim_int in_mode)
{
	iTPLOffScreen *iself;
	TWWWPixelMapClassPool *pool;

	iself = TPLOffScreen_Lock(self);
	pool = TPLGlobal_GetPixelMapClassPool((TPLGlobal *)iself->fPL->fGlobal->fImplementation);
	TOffScreen_DrawText(iself->fData, pool, iself->fPL->fRootPane, in_font, in_s, in_len, in_charset, in_x, in_y, in_width, in_height, in_color, in_mode);
	TPLOffScreen_Unlock(self);
}

void
TPLOffScreen_TilePixelMap(TPLOffScreen self, TWWWPixelMap *in_pixmap, TRect *in_r,
	slim_int in_pos_x, slim_int in_pos_y,
	slim_bool in_repeat_x, slim_bool in_repeat_y)
{
	iTPLOffScreen *iself;

	iself = TPLOffScreen_Lock(self);
	iTPLOffScreen_TilePixelMap(iself, in_pixmap, in_r, in_pos_x, in_pos_y, in_repeat_x, in_repeat_y);
	TPLOffScreen_Unlock(self);
}

void
TPLOffScreen_DrawSymbolMarker(TPLOffScreen self, TAWSFont in_font, slim_int in_symbol, TRect *in_r, TColor in_color)
{
	iTPLOffScreen *iself;

	iself = TPLOffScreen_Lock(self);
	TOffScreen_DrawSymbolMarker(iself->fData, in_font, in_symbol, in_r, in_color);
	TPLOffScreen_Unlock(self);
}

/* -- TPL_OffScreen (AWS draw functions) */

slim_bool
TPL_OffScreen_NeedDraw(TPL *self)
{
	return !(TOpaqueList_IsEmpty(&self->fOffScreens));
}

void
TPL_OffScreen_FillRect(TPL *self, TRect *in_r, TColor in_color)
{
	TPLOffScreen offscreen;
	iTPLOffScreen *iself;
	TOpaqueList *list;
	slim_pix pix;

	list = &self->fOffScreens;
	pix = TOpaqueList_First(list);
	while (pix){
		offscreen = (TPLOffScreen)TOpaqueList_GetItem(list, pix);
		iself = TPLOffScreen_Lock(offscreen);
		if (iself->fEnabled){
			TOffScreen_FillRect(iself->fData, in_r, in_color, SLIM_OFFSCREEN_REDUCE_EDGE);
		}
		TPLOffScreen_Unlock(offscreen);
		pix = TOpaqueList_Next(list, pix);
	}
}

void
TPL_OffScreen_BitBlt(TPL *self, TWWWPixelMap *in_pixmap, TRect *in_r, slim_int in_src_x, slim_int in_src_y)
{
	TPLOffScreen offscreen;
	iTPLOffScreen *iself;
	TOpaqueList *list;
	slim_pix pix;
	slim_int dest_x, dest_y;
	TRect src_r;

	dest_x = in_r->fX;
	dest_y = in_r->fY;
	TRect_SetXYWH(&src_r, in_src_x, in_src_y, in_r->fWidth, in_r->fHeight);

	list = &self->fOffScreens;
	pix = TOpaqueList_First(list);
	while (pix){
		offscreen = (TPLOffScreen)TOpaqueList_GetItem(list, pix);
		iself = TPLOffScreen_Lock(offscreen);
		if (iself->fEnabled){
			TOffScreen_BitBltFromPixelMap(iself->fData, dest_x, dest_y, in_pixmap, &src_r);
		}
		TPLOffScreen_Unlock(offscreen);
		pix = TOpaqueList_Next(list, pix);
	}
}

void
TPL_OffScreen_DrawBorder(TPL *self, TRect *in_outer_r, TRect *in_inner_r, TColor *in_color, slim_int *in_style)
{
	TPLOffScreen offscreen;
	iTPLOffScreen *iself;
	TOpaqueList *list;
	slim_pix pix;

	list = &self->fOffScreens;
	pix = TOpaqueList_First(list);
	while (pix){
		offscreen = (TPLOffScreen)TOpaqueList_GetItem(list, pix);
		iself = TPLOffScreen_Lock(offscreen);
		if (iself->fEnabled){
			TOffScreen_DrawBorder(iself->fData, in_outer_r, in_inner_r, in_color, in_style);
		}
		TPLOffScreen_Unlock(offscreen);
		pix = TOpaqueList_Next(list, pix);
	}
}

void
TPL_OffScreen_SetVirtualSize(TPL *self, slim_int in_width, slim_int in_height)
{
	TPLOffScreen offscreen;
	iTPLOffScreen *iself;
	TOpaqueList *list;
	slim_pix pix;

	list = &self->fOffScreens;
	pix = TOpaqueList_First(list);
	while (pix){
		offscreen = (TPLOffScreen)TOpaqueList_GetItem(list, pix);
		iself = TPLOffScreen_Lock(offscreen);
		if (iself->fEnabled){
			TOffScreen_SetVirtualSize(iself->fData, in_width, in_height);
		}
		TPLOffScreen_Unlock(offscreen);
		pix = TOpaqueList_Next(list, pix);
	}
}

void
TPL_OffScreen_SetClipRect(TPL *self, TRect *in_r)
{
	TPLOffScreen offscreen;
	iTPLOffScreen *iself;
	TOpaqueList *list;
	slim_pix pix;

	list = &self->fOffScreens;
	pix = TOpaqueList_First(list);
	while (pix){
		offscreen = (TPLOffScreen)TOpaqueList_GetItem(list, pix);
		iself = TPLOffScreen_Lock(offscreen);
		if (iself->fEnabled){
			TOffScreen_SetClipRect(iself->fData, in_r);
		}
		TPLOffScreen_Unlock(offscreen);
		pix = TOpaqueList_Next(list, pix);
	}
}

void
TPL_OffScreen_GetClipRect(TPL *self, TRect *out_r)
{
	TPLOffScreen offscreen;
	iTPLOffScreen *iself;
	TOpaqueList *list;
	slim_pix pix;

	list = &self->fOffScreens;
	pix = TOpaqueList_First(list);
	while (pix){
		offscreen = (TPLOffScreen)TOpaqueList_GetItem(list, pix);
		iself = TPLOffScreen_Lock(offscreen);
		if (iself->fEnabled){
			TOffScreen_GetClipRect(iself->fData, out_r);
		}
		TPLOffScreen_Unlock(offscreen);
		pix = TOpaqueList_Next(list, pix);
	}
}

static void
iTPLOffScreen_FillRect_As_Text(iTPLOffScreen *iself, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TColor in_color)
{
	TRect rect;
	TRect_SetXYWH(&rect, in_x, (in_y + in_y + in_height - 1) / 2, in_width, 1);
	TOffScreen_FillRect(iself->fData, &rect, in_color, SLIM_OFFSCREEN_STRETCH_EDGE);
}

static TAWSFont
iTPLOffScreen_FindFont(iTPLOffScreen *iself, TFontStyle *in_style, slim_int in_charset)
{
	TPLOffScreenFont offscr_font;
	iTPLOffScreenFont *ioffscr_font;
	TAWSFont font;
	slim_pix pix;

	font = slim_nil;
	pix = TOpaqueList_First(&iself->fFontCacheList);
	while (pix) {
		offscr_font = (TPLOffScreenFont)TOpaqueList_GetItem(&iself->fFontCacheList, pix);
		ioffscr_font = TPLOffScreenFont_Locate(offscr_font);
		if (ioffscr_font->fFontStyle.fFontSize == in_style->fFontSize &&
			ioffscr_font->fFontStyle.fFontWeight == in_style->fFontWeight &&
			ioffscr_font->fFontStyle.fFontStyle == in_style->fFontStyle &&
			ioffscr_font->fFontStyle.fFontSize == in_style->fFontSize &&
			ioffscr_font->fFontStyle.fFontSizeAdjust == in_style->fFontSizeAdjust &&
			ioffscr_font->fFontStyle.fFontStretch == in_style->fFontStretch &&
			ioffscr_font->fFontStyle.fFontVariant == in_style->fFontVariant &&
			ioffscr_font->fCharset == in_charset) {
			font = ioffscr_font->fFont;
		}
		TPLOffScreenFont_Unlocate(offscr_font);
		if (font != slim_nil) {
			break;
		}
		pix = TOpaqueList_Next(&iself->fFontCacheList, pix);
	}
	return font;
}

static slim_bool
iTPLOffScreen_RegisterFont(iTPLOffScreen *iself, TAWSFont in_font, TFontStyle *in_style, slim_int in_charset)
{
	TPLOffScreenFont offscr_font;
	iTPLOffScreenFont *ioffscr_font;

	offscr_font = slim_handle_alloc(sizeof(iTPLOffScreenFont));
	if (offscr_font == slim_nil) {
		return slim_false;
	}
	ioffscr_font = TPLOffScreenFont_Lock(offscr_font);
	ioffscr_font->fFont = in_font;
	slim_memcpy(&ioffscr_font->fFontStyle, in_style, sizeof(TFontStyle));
	ioffscr_font->fCharset = in_charset;
	TPLOffScreenFont_Unlock(offscr_font);
	TOpaqueList_Append(&iself->fFontCacheList, (slim_opaque)offscr_font);
	return slim_true;
}

void
TPL_OffScreen_DrawText(TPL *self, TAWSFont in_font,
	slim_char *in_s, slim_int in_len, slim_int in_charset,
	slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height,
	TColor in_color, slim_int in_mode)
{
	TPLOffScreen offscreen;
	iTPLOffScreen *iself;
	TOpaqueList *list;
	slim_pix pix;
	slim_int rwidth, rheight, vwidth, vheight, actual_size;
	slim_bool has_draw_text_offscreen_proc;
	TFontStyle font_style;
	TPLGlobal *global;
	TPWSInterface *pws_if;
	TFontDatabaseFont *dbfont;
	TAWSFont font;
	TWWWPixelMapClassPool *pool;

	list = &self->fOffScreens;
	global = (TPLGlobal *)self->fGlobal->fImplementation;
	pix = TOpaqueList_First(list);
	while (pix){
		offscreen = (TPLOffScreen)TOpaqueList_GetItem(list, pix);
		iself = TPLOffScreen_Lock(offscreen);
		if (iself->fEnabled){
			TOffScreen_GetRealSize(iself->fData, &rwidth, &rheight);
			TOffScreen_GetVirtualSize(iself->fData, &vwidth, &vheight);
			has_draw_text_offscreen_proc = (TOffScreenClass_DrawTextToOffScreenProc(&iself->fPL->fOffScreenClass) != slim_nil);
			if (!has_draw_text_offscreen_proc) {
				iTPLOffScreen_FillRect_As_Text(iself, in_x, in_y, in_width, in_height, in_color);
			} else {
				actual_size = SLIM_MAX(1, SLIM_MIN(in_height * rwidth / vwidth, in_height * rheight / vheight));
				if (actual_size < global->fPref.fOffScreenFontMinSizeThreshold) {
					iTPLOffScreen_FillRect_As_Text(iself, in_x, in_y, in_width, in_height, in_color);
				} else {
					font_style.fFontSize = actual_size;
					font_style.fFontSizeAdjust = 0;
					font_style.fFontStretch = SLIM_FONT_STRETCH_NORMAL;
					font_style.fFontStyle = SLIM_FONT_STYLE_NORMAL;
					font_style.fFontVariant = SLIM_FONT_VARIANT_NORMAL;
					font_style.fFontWeight = SLIM_FONT_WEIGHT_NORMAL;
					font = iTPLOffScreen_FindFont(iself, &font_style, in_charset);
					if (font == slim_nil) {
						pws_if = global->fPWSInterface[TPLPane_GetDevice((self->fRootPane))];
						dbfont = TFontDatabase_FindFont(pws_if->fFontDatabase , slim_nil, &font_style, actual_size, in_charset);
						SLIM_ASSERT(dbfont != slim_nil);
						if (dbfont->fAWSFont == slim_nil) {
							font = PWSFindFont(self->fRootPane, dbfont, actual_size, slim_nil, &font_style, in_charset);
							SLIM_ASSERT(font != slim_nil);
						} else {
							font = dbfont->fAWSFont;
						}
						iTPLOffScreen_RegisterFont(iself, font, &font_style, in_charset);
					}
					pool = TPLGlobal_Class_GetPixelMapClassPool(global, TPL_Class_GetById(self, PLATE_CLASSID_PLATE));
					TOffScreen_DrawText(iself->fData, pool, self->fRootPane, font, in_s, in_len, in_charset, in_x, in_y, in_width, in_height, in_color, in_mode);
				}
			}
		}
		TPLOffScreen_Unlock(offscreen);
		pix = TOpaqueList_Next(list, pix);
	}
}

static void
iTPLOffScreen_TilePixelMap(iTPLOffScreen *iself, TWWWPixelMap *in_pixmap, TRect *in_r,
	slim_int in_pos_x, slim_int in_pos_y,
	slim_bool in_repeat_x, slim_bool in_repeat_y)
{
	TRect r, rr;
	slim_int x_tail, y_tail;
	slim_int dest_x, dest_y;
	TRect src_r;

	if (in_repeat_x){
		if (in_pos_x >= 0)
			in_pos_x = SLIM_POSITIVE_MOD(in_pos_x, in_pixmap->fWidth);
		else
			in_pos_x = in_pixmap->fWidth - SLIM_POSITIVE_MOD(-in_pos_x, in_pixmap->fWidth);
		if (in_pos_x != 0)
			in_pos_x -= in_pixmap->fWidth;
	}
	if (in_repeat_y){
		if (in_pos_y >= 0)
			in_pos_y = SLIM_POSITIVE_MOD(in_pos_y, in_pixmap->fHeight);
		else
			in_pos_y = in_pixmap->fHeight - SLIM_POSITIVE_MOD(-in_pos_y, in_pixmap->fHeight);
		if (in_pos_y != 0)
			in_pos_y -= in_pixmap->fHeight;
	}
	r.fWidth = in_pixmap->fWidth; r.fHeight = in_pixmap->fHeight;
	x_tail = in_r->fX + in_r->fWidth; y_tail = in_r->fY + in_r->fHeight;
	for (r.fY = in_pos_y + in_r->fY; r.fY < y_tail; r.fY += r.fHeight){
		for (r.fX = in_pos_x + in_r->fX; r.fX < x_tail; r.fX += r.fWidth){
			TRect_IntersectRect(&r, in_r, &rr);
			dest_x = rr.fX;
			dest_y = rr.fY;
			TRect_SetXYWH(&src_r, rr.fX - r.fX, rr.fY - r.fY, rr.fWidth, rr.fHeight);
			TOffScreen_BitBltFromPixelMap(iself->fData, dest_x, dest_y, in_pixmap, &src_r);
			if (!in_repeat_x)
				break;
		}
		if (!in_repeat_y)
			break;
	}
}

void
TPL_OffScreen_TilePixelMap(TPL *self, TWWWPixelMap *in_pixmap, TRect *in_r,
	slim_int in_pos_x, slim_int in_pos_y,
	slim_bool in_repeat_x, slim_bool in_repeat_y)
{
	TPLOffScreen offscreen;
	iTPLOffScreen *iself;
	TOpaqueList *list;
	slim_pix pix;

	if (in_pixmap->fWidth == 0 || in_pixmap->fHeight == 0)
		return;

	list = &self->fOffScreens;
	pix = TOpaqueList_First(list);
	while (pix){
		offscreen = (TPLOffScreen)TOpaqueList_GetItem(list, pix);
		iself = TPLOffScreen_Lock(offscreen);
		if (iself->fEnabled){
			iTPLOffScreen_TilePixelMap(iself, in_pixmap, in_r, in_pos_x, in_pos_y, in_repeat_x, in_repeat_y);
		}
		TPLOffScreen_Unlock(offscreen);
		pix = TOpaqueList_Next(list, pix);
	}
}

void
TPL_OffScreen_DrawSymbolMarker(TPL *self, TAWSFont in_font, slim_int in_symbol, TRect *in_r, TColor in_color)
{
	TPLOffScreen offscreen;
	iTPLOffScreen *iself;
	TOpaqueList *list;
	slim_pix pix;

	list = &self->fOffScreens;
	pix = TOpaqueList_First(list);
	while (pix){
		offscreen = (TPLOffScreen)TOpaqueList_GetItem(list, pix);
		iself = TPLOffScreen_Lock(offscreen);
		if (iself->fEnabled){
			TOffScreen_DrawSymbolMarker(iself->fData, in_font, in_symbol, in_r, in_color);
		}
		TPLOffScreen_Unlock(offscreen);
		pix = TOpaqueList_Next(list, pix);
	}
}

#endif
#endif
