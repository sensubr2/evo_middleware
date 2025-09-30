/*
	ebl_skin_converter.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include "eblprivate.h"
#ifndef SLIM_CONFIG_USE_COVERITY_CONFIG
#include "eblskinconverter.h"

#define TWWWPixelMapFactory_WWWPixelMapClassPool(self) ((self)->fWWWPixelMapClassPool)
#define TWWWPixelMapFactory_PixelMapType(self) ((self)->fPixelMapType)
#define TWWWPixelMapFactory_PixelMapTypeA(self) ((self)->fPixelMapTypeA)

#define	swap32(a) (((a & 0xff) << 24) | ((a & 0xff00) << 8) | ((a >> 8) & 0xff00) | ((a >> 24) & 0xff))

enum {
	PLATE_BUTTONTYPE_PUSH = 0,
	PLATE_BUTTONTYPE_CHECKBOX,
	PLATE_BUTTONTYPE_RADIO,
	PLATE_BUTTONTYPES
};

enum {
	WAVE_SKIN_PUSH_TYPE_NORMAL = 0,
	WAVE_SKIN_PUSH_TYPE_FOCUSED,
	WAVE_SKIN_PUSH_TYPE_HIT,
	WAVE_SKIN_PUSH_TYPE_DISABLED,
	WAVE_SKIN_PUSH_TYPES
};

enum {
	WAVE_SKIN_CHECKBOX_TYPE_BACKGROUND_NORMAL = 0,
	WAVE_SKIN_CHECKBOX_TYPE_BACKGROUND_FOCUSED,
	WAVE_SKIN_CHECKBOX_TYPE_BACKGROUND_HIT,
	WAVE_SKIN_CHECKBOX_TYPE_BACKGROUND_DISABLED,
	WAVE_SKIN_CHECKBOX_TYPE_BASE_NORMAL,
	WAVE_SKIN_CHECKBOX_TYPE_BASE_FOCUSED,
	WAVE_SKIN_CHECKBOX_TYPE_BASE_HIT,
	WAVE_SKIN_CHECKBOX_TYPE_BASE_DISABLED,
	WAVE_SKIN_CHECKBOX_TYPE_MARK_NORMAL,
	WAVE_SKIN_CHECKBOX_TYPE_MARK_FOCUSED,
	WAVE_SKIN_CHECKBOX_TYPE_MARK_HIT,
	WAVE_SKIN_CHECKBOX_TYPE_MARK_DISABLED,
	WAVE_SKIN_CHECKBOX_TYPES
};

enum {
	WAVE_SKIN_RADIO_TYPE_BACKGROUND_NORMAL = 0,
	WAVE_SKIN_RADIO_TYPE_BACKGROUND_FOCUSED,
	WAVE_SKIN_RADIO_TYPE_BACKGROUND_HIT,
	WAVE_SKIN_RADIO_TYPE_BACKGROUND_DISABLED,
	WAVE_SKIN_RADIO_TYPE_BASE_NORMAL,
	WAVE_SKIN_RADIO_TYPE_BASE_FOCUSED,
	WAVE_SKIN_RADIO_TYPE_BASE_HIT,
	WAVE_SKIN_RADIO_TYPE_BASE_DISABLED,
	WAVE_SKIN_RADIO_TYPE_MARK_NORMAL,
	WAVE_SKIN_RADIO_TYPE_MARK_FOCUSED,
	WAVE_SKIN_RADIO_TYPE_MARK_HIT,
	WAVE_SKIN_RADIO_TYPE_MARK_DISABLED,
	WAVE_SKIN_RADIO_TYPES
};

enum {
	WAVE_SKIN_LIST_TYPE_BACKGROUND_NORMAL = 0,
	WAVE_SKIN_LIST_TYPE_BACKGROUND_FOCUSED,
	WAVE_SKIN_LIST_TYPE_BACKGROUND_HIT,
	WAVE_SKIN_LIST_TYPE_BACKGROUND_DISABLED,
	WAVE_SKIN_LIST_TYPE_ITEM_NORMAL,
	WAVE_SKIN_LIST_TYPE_ITEM_SELECTED,
	WAVE_SKIN_LIST_TYPE_ITEM_CARET,
	WAVE_SKIN_LIST_TYPE_ITEM_SELECTED_CARET,
	WAVE_SKIN_LIST_TYPE_ITEM_DISABLED,
	WAVE_SKIN_LIST_TYPE_ITEM_SELECTED_DISABLED,
	WAVE_SKIN_LIST_TYPE_ITEM_CARET_DISABLED,
	WAVE_SKIN_LIST_TYPE_ITEM_SELECTED_CARET_DISABLED,
	WAVE_SKIN_LIST_TYPES
};

enum {
	WAVE_SKIN_CHOICE_TYPE_DROPDOWN_BACKGROUND_NORMAL = 0,
	WAVE_SKIN_CHOICE_TYPE_DROPDOWN_BACKGROUND_FOCUSED,
	WAVE_SKIN_CHOICE_TYPE_DROPDOWN_BACKGROUND_HIT,
	WAVE_SKIN_CHOICE_TYPE_DROPDOWN_BACKGROUND_DISABLED,
	WAVE_SKIN_CHOICE_TYPE_DROPDOWN_ITEM_NORMAL,
	WAVE_SKIN_CHOICE_TYPE_DROPDOWN_ITEM_SELECTED,
	WAVE_SKIN_CHOICE_TYPE_DROPDOWN_ITEM_CARET,
	WAVE_SKIN_CHOICE_TYPE_DROPDOWN_ITEM_SELECTED_CARET,
	WAVE_SKIN_CHOICE_TYPE_DROPDOWN_ITEM_DISABLED,
	WAVE_SKIN_CHOICE_TYPE_DROPDOWN_ITEM_SELECTED_DISABLED,
	WAVE_SKIN_CHOICE_TYPE_DROPDOWN_ITEM_CARET_DISABLED,
	WAVE_SKIN_CHOICE_TYPE_DROPDOWN_ITEM_SELECTED_CARET_DISABLED,
	WAVE_SKIN_CHOICE_TYPE_CHOICE_BACKGROUND_NORMAL,
	WAVE_SKIN_CHOICE_TYPE_CHOICE_BACKGROUND_FOCUSED,
	WAVE_SKIN_CHOICE_TYPE_CHOICE_BACKGROUND_HIT,
	WAVE_SKIN_CHOICE_TYPE_CHOICE_BACKGROUND_DISABLED,
	WAVE_SKIN_CHOICE_TYPE_CHOICE_SURFACE_NORMAL,
	WAVE_SKIN_CHOICE_TYPE_CHOICE_SURFACE_FOCUSED,
	WAVE_SKIN_CHOICE_TYPE_CHOICE_BUTTON_NORMAL,
	WAVE_SKIN_CHOICE_TYPE_CHOICE_BUTTON_FOCUSED,
	WAVE_SKIN_CHOICE_TYPE_CHOICE_BUTTON_HIT,
	WAVE_SKIN_CHOICE_TYPE_CHOICE_BUTTON_DISABLED,
	WAVE_SKIN_CHOICE_TYPES
};

enum {
	WAVE_SKIN_TEXTBOX_TYPE_NORMAL = 0,
	WAVE_SKIN_TEXTBOX_TYPE_FOCUSED,
	WAVE_SKIN_TEXTBOX_TYPE_HIT,
	WAVE_SKIN_TEXTBOX_TYPE_DISABLED,
	WAVE_SKIN_TEXTBOX_TYPES
};

enum {
	WAVE_SKIN_SCROLLBAR_TYPE_V_BACKGROUND = 0,
	WAVE_SKIN_SCROLLBAR_TYPE_V_KNOB,
	WAVE_SKIN_SCROLLBAR_TYPE_V_BUTTON_UP_NORMAL,
	WAVE_SKIN_SCROLLBAR_TYPE_V_BUTTON_UP_FOCUSED,
	WAVE_SKIN_SCROLLBAR_TYPE_V_BUTTON_UP_HIT,
	WAVE_SKIN_SCROLLBAR_TYPE_V_BUTTON_UP_DISABLED,
	WAVE_SKIN_SCROLLBAR_TYPE_V_BUTTON_DOWN_NORMAL,
	WAVE_SKIN_SCROLLBAR_TYPE_V_BUTTON_DOWN_FOCUSED,
	WAVE_SKIN_SCROLLBAR_TYPE_V_BUTTON_DOWN_HIT,
	WAVE_SKIN_SCROLLBAR_TYPE_V_BUTTON_DOWN_DISABLED,
	WAVE_SKIN_SCROLLBAR_TYPE_H_BACKGROUND,
	WAVE_SKIN_SCROLLBAR_TYPE_H_KNOB,
	WAVE_SKIN_SCROLLBAR_TYPE_H_BUTTON_LEFT_NORMAL,
	WAVE_SKIN_SCROLLBAR_TYPE_H_BUTTON_LEFT_FOCUSED,
	WAVE_SKIN_SCROLLBAR_TYPE_H_BUTTON_LEFT_HIT,
	WAVE_SKIN_SCROLLBAR_TYPE_H_BUTTON_LEFT_DISABLED,
	WAVE_SKIN_SCROLLBAR_TYPE_H_BUTTON_RIGHT_NORMAL,
	WAVE_SKIN_SCROLLBAR_TYPE_H_BUTTON_RIGHT_FOCUSED,
	WAVE_SKIN_SCROLLBAR_TYPE_H_BUTTON_RIGHT_HIT,
	WAVE_SKIN_SCROLLBAR_TYPE_H_BUTTON_RIGHT_DISABLED,
	WAVE_SKIN_SCROLLBAR_TYPE_CROSSAREA,
	WAVE_SKIN_SCROLLBAR_TYPES
};

static slim_int
WAVESkinPixelMapHolder_ValidWAVESkinTypes(slim_int in_skin_id)
{
	switch (in_skin_id) {
	case WAVE_SKIN_PUSH:
		return WAVE_SKIN_PUSH_TYPES;
	case WAVE_SKIN_CHECKBOX:
		return WAVE_SKIN_CHECKBOX_TYPES;
	case WAVE_SKIN_RADIO:
		return WAVE_SKIN_RADIO_TYPES;
	case WAVE_SKIN_LIST:
		return WAVE_SKIN_LIST_TYPES;
	case WAVE_SKIN_CHOICE:
		return WAVE_SKIN_CHOICE_TYPES;
	case WAVE_SKIN_TEXTBOX:
		return WAVE_SKIN_TEXTBOX_TYPES;
	case WAVE_SKIN_SCROLLBAR:
		return WAVE_SKIN_SCROLLBAR_TYPES;
	case WAVE_SKIN_SYSTEM:
	case WAVE_SKIN_LABEL:
	case WAVE_SKIN_PROGRESS:
	case WAVE_SKIN_TAB:
	case WAVE_SKIN_MENU:
	case WAVE_SKIN_DIALOG:
	case WAVE_SKIN_TABLE:
		SLIM_DP(("WAVESkinPixelMapHolder_ValidWAVESkinTypes(): Unsupported skin. (id:%d)", in_skin_id));
		return 0;
	default:
		break;
	}
	SLIM_DP(("WAVESkinPixelMapHolder_ValidWAVESkinTypes(): Invalid skin. (id:=%d)", in_skin_id));
	return 0;
}

static slim_bool
TWAVESkinPixelMapHolder_Initialize(TWAVESkinPixelMapHolder *self)
{
	slim_memset(self, 0, sizeof(TWAVESkinPixelMapHolder));
	return slim_true;
}

static void
TWAVESkinPixelMapHolder_Finalize(TWAVESkinPixelMapHolder *self)
{
	/* nop */
}

static TWWWPixelMap*
TWAVESkinPixelMapHolder_PixelMaps(TWAVESkinPixelMapHolder *self, slim_int in_skin_id, slim_int *out_types)
{
	slim_int types;

	types = WAVESkinPixelMapHolder_ValidWAVESkinTypes(in_skin_id);
	if (out_types) {
		*out_types = types;
	}
	if (types <= 0) {
		SLIM_DP(("TWAVESkinPixelMapHolder_PixelMaps(): invalid parameter. id=%d", in_skin_id));
		return slim_nil;
	}

	switch (in_skin_id) {
	case WAVE_SKIN_PUSH:
		return (TWWWPixelMap *)self->fPush;
	case WAVE_SKIN_CHECKBOX:
		return (TWWWPixelMap *)self->fCheckBox;
	case WAVE_SKIN_RADIO:
		return (TWWWPixelMap *)self->fRadio;
	case WAVE_SKIN_LIST:
		return (TWWWPixelMap *)self->fList;
	case WAVE_SKIN_CHOICE:
		return (TWWWPixelMap *)self->fChoice;
	case WAVE_SKIN_TEXTBOX:
		return (TWWWPixelMap *)self->fTextBox;
	case WAVE_SKIN_SCROLLBAR:
		return (TWWWPixelMap *)self->fScrollBar;
	case WAVE_SKIN_SYSTEM:
	case WAVE_SKIN_LABEL:
	case WAVE_SKIN_PROGRESS:
	case WAVE_SKIN_TAB:
	case WAVE_SKIN_MENU:
	case WAVE_SKIN_DIALOG:
	case WAVE_SKIN_TABLE:
		/* fall throungh: never expect */
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return slim_nil;
}

static void
WAVESkinPixelMapHolder_FinalizePixelMapProc(TWWWPixelMap *in_pixmap)
{
	TWWWPixelMap_Finalize(in_pixmap);
}

static slim_bool
TResourceChain_GetWAVEStyle(TResourceChain *self, slim_int in_id, slim_int *out_sz, TWAVEStyle *out_style)
{
	slim_int sz, byteorder;
	slim_byte *rsc;

	SLIM_ENTER(GetWAVEStyle);

	SLIM_ASSERT(out_sz != slim_nil);
	if (out_sz == slim_nil || out_style == slim_nil)
		return slim_false;
	rsc = (slim_byte *)TResourceChain_ItemReference(self, WAVE_RESOURCE_TYPE_STYLE, in_id, &sz, &byteorder);
	if (rsc == slim_nil)
		return slim_false;
	SLIM_ASSERT((sz % sizeof(slim_word)) == 0);
	SLIM_ASSERT(sz <= sizeof(TWAVEStyle));
	if (out_style) {
		if (byteorder) {
			slim_word i;
			slim_word *p, *q;

			p = (slim_word *)out_style;
			q = (slim_word *)rsc;
			for (i = 0; i < sz / sizeof(slim_word); i++) {
				slim_word tmp = *q++;
				*p++ = swap32(tmp);
			}
		} else
			slim_memcpy(out_style, rsc, sz);
	}
	*out_sz = sz;
	return slim_true;
}

static slim_bool
TResourceChain_GetWAVESkin(TResourceChain *self, slim_int in_id, slim_int *out_sz, TSkinPart *out_skin)
{
	slim_int sz, byteorder;
	slim_byte *rsc;

	SLIM_ENTER(GetSkin);

	SLIM_ASSERT(out_sz != slim_nil);
	if (out_sz == slim_nil)
		return slim_false;
	rsc = (slim_byte *)TResourceChain_ItemReference(self, WAVE_RESOURCE_TYPE_SKIN, in_id, &sz, &byteorder);
	if (rsc == slim_nil)
		return slim_false;
	SLIM_ASSERT((sz % sizeof(slim_word)) == 0);
	if (out_skin) {
		if (byteorder) {
			slim_word i;
			slim_word *p, *q;

			p = (slim_word *)out_skin;
			q = (slim_word *)rsc;
			for (i = 0; i < sz / sizeof(slim_word); i++) {
				slim_word tmp = *q++;
				*p++ = swap32(tmp);
			}
		} else
			slim_memcpy(out_skin, rsc, sz);
	}
	*out_sz = sz;
	return slim_true;
}

static slim_bool
WWWPixelMap_GetPixelMapSub(TWWWPixelMapFactory *in_factory, TPixelMapResource *in_resource, TWWWPixelMap *out_dest)
{
	slim_int type, w, h, align, n, offset, tmp, flag, byteorder, pixmaptype;
	TWWWPixelMap *result;
	void *palette, *mask;

	SLIM_ENTER(GetPixelMapSub);

	SLIM_ASSERT(out_dest);
	SLIM_ASSERT(in_resource != slim_nil);
	if (in_resource == slim_nil)
		return slim_false;

	byteorder = slim_true;
	if (in_resource->fByteOrder == WAVE_PIXELMAP_RESOURCE_HOST_BYTEORDER)
		byteorder = slim_false;

	type = in_resource->fType;
	w = in_resource->fWidth;
	h = in_resource->fHeight;
	align = in_resource->fAlignment;
	n = in_resource->fPaletteEntry;
	flag = in_resource->fFlag;
	if (byteorder) {
		type = swap32(type);
		w = swap32(w);
		h = swap32(h);
		align = swap32(align);
		n = swap32(n);
		flag = swap32(flag);
	}

	result = out_dest;
	
	palette = mask = slim_nil;
	pixmaptype = -1; /* to avoid warning */
	TWWWPixelMap_Initialize(result, TWWWPixelMapFactory_WWWPixelMapClassPool(in_factory));
	TWWWPixelMap_SetPaletteType(result, TWWWPixelMapFactory_PixelMapTypeA(in_factory));
	switch (type) {
	case WAVE_PIXELMAP_RESOURCE_INDEX1:
		tmp = SLIM_ROUNDUP_P2(w,  8);
		tmp /= 8;
		offset = SLIM_ROUNDUP_P2(tmp, align);
		offset *= h;
		if (flag & WAVE_PIXELMAP_RESOURCE_FLAG_MASK) {
			mask = in_resource->fPixels + offset;
			tmp *= h;
			offset += SLIM_ROUNDUP_P2(tmp, align);
		}
		palette = in_resource->fPixels + offset;
		pixmaptype = SLIM_WWWPIXMAP_INDEX1;
		break;
	case WAVE_PIXELMAP_RESOURCE_INDEX2:
		tmp = SLIM_ROUNDUP_P2(w, 4);
		tmp /= 4;
		offset = SLIM_ROUNDUP_P2(tmp, align);
		offset *= h;
		if (flag & WAVE_PIXELMAP_RESOURCE_FLAG_MASK) {
			mask = in_resource->fPixels + offset;
			tmp *= h;
			offset += SLIM_ROUNDUP_P2(tmp, align);
		}
		palette = in_resource->fPixels + offset;
		pixmaptype = SLIM_WWWPIXMAP_INDEX2;
		break;
	case WAVE_PIXELMAP_RESOURCE_INDEX4:
		tmp = SLIM_ROUNDUP_P2(w, 2);
		tmp /= 2;
		offset = SLIM_ROUNDUP_P2(tmp, align);
		offset *= h;
		if (flag & WAVE_PIXELMAP_RESOURCE_FLAG_MASK) {
			mask = in_resource->fPixels + offset;
			tmp *= h;
			offset += SLIM_ROUNDUP_P2(tmp, align);
		}
		palette = in_resource->fPixels + offset;
		pixmaptype = SLIM_WWWPIXMAP_INDEX4;
		break;
	case WAVE_PIXELMAP_RESOURCE_INDEX8:
		offset = SLIM_ROUNDUP_P2(w, align);
		offset *= h;
		offset = SLIM_ROUNDUP_P2(offset, align);
		if (flag & WAVE_PIXELMAP_RESOURCE_FLAG_MASK) {
			mask = in_resource->fPixels + offset;
			offset *= 2;
		}
		palette = in_resource->fPixels + offset;
		pixmaptype = SLIM_WWWPIXMAP_INDEX8;
		break;
	case WAVE_PIXELMAP_RESOURCE_ARGB12:
		pixmaptype = SLIM_WWWPIXMAP_ARGB12;
		break;
	case WAVE_PIXELMAP_RESOURCE_RGB16:
		offset = SLIM_ROUNDUP_P2(w * 2, align);
		offset *= h;
		pixmaptype = SLIM_WWWPIXMAP_RGB16;
		break;
	case WAVE_PIXELMAP_RESOURCE_RGB16MASK:
		offset = SLIM_ROUNDUP_P2(w * 2, align);
		offset *= h;
		mask = in_resource->fPixels + offset;
		pixmaptype = SLIM_WWWPIXMAP_RGB16MASK;
		break;
	case WAVE_PIXELMAP_RESOURCE_ARGB16:
		pixmaptype = SLIM_WWWPIXMAP_ARGB16;
		break;
	case WAVE_PIXELMAP_RESOURCE_RGAB16:
		pixmaptype = SLIM_WWWPIXMAP_RGAB16;
		break;
	case WAVE_PIXELMAP_RESOURCE_ARGB32:
		pixmaptype = SLIM_WWWPIXMAP_ARGB32;
		break;
	case WAVE_PIXELMAP_RESOURCE_SPECIAL32:
		pixmaptype = SLIM_WWWPIXMAP_SPECIAL32;
		break;
	case WAVE_PIXELMAP_RESOURCE_SPECIAL32MASK:
		offset = SLIM_ROUNDUP_P2(w * 4, align);
		offset *= h;
		mask = in_resource->fPixels + offset;
		pixmaptype = SLIM_WWWPIXMAP_SPECIAL32MASK;
		break;
	case WAVE_PIXELMAP_RESOURCE_SPECIAL16:
		pixmaptype = SLIM_WWWPIXMAP_SPECIAL16;
		break;
	case WAVE_PIXELMAP_RESOURCE_SPECIAL16MASK:
		offset = SLIM_ROUNDUP_P2(w * 2, align);
		offset *= h;
		mask = in_resource->fPixels + offset;
		pixmaptype = SLIM_WWWPIXMAP_SPECIAL16MASK;
		break;
	case WAVE_PIXELMAP_RESOURCE_SPECIAL8:
		pixmaptype = SLIM_WWWPIXMAP_SPECIAL8;
		break;
	case WAVE_PIXELMAP_RESOURCE_SPECIAL8MASK:
		offset = SLIM_ROUNDUP_P2(w, align);
		offset *= h;
		mask = in_resource->fPixels + offset;
		pixmaptype = SLIM_WWWPIXMAP_SPECIAL8MASK;
		break;
	}
	SLIM_ASSERT(pixmaptype != -1);
	if ((flag & WAVE_PIXELMAP_RESOURCE_FLAG_TRANSPARENT) == 0){
		result->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_ALLOPAQUE;
	}
	TWWWPixelMap_SetType(result, pixmaptype);
	TWWWPixelMap_SetSize(result, w, h);
	TWWWPixelMap_SetStaticPixels(result, in_resource->fPixels, mask, palette);
	if (pixmaptype != TWWWPixelMapFactory_PixelMapType(in_factory) && pixmaptype != TWWWPixelMapFactory_PixelMapTypeA(in_factory)) {
		if (TWWWPixelMap_IsAllOpaque(result)) {
			TWWWPixelMap_Optimize(result, TWWWPixelMapFactory_PixelMapType(in_factory));
		} else {
			TWWWPixelMap_Optimize(result, TWWWPixelMapFactory_PixelMapTypeA(in_factory));
		}
	}
	return slim_true;
}

static slim_bool
TResourceChain_GetPixelMap(TResourceChain *self, TWWWPixelMapFactory *in_factory, slim_int in_id, TWWWPixelMap *out_dst)
{
	TPixelMapResource *pResource;
	slim_int sz, byteorder;

	SLIM_ENTER(GetPixelMapHandle);

	pResource = (TPixelMapResource *)TResourceChain_ItemReference(self, WAVE_RESOURCE_TYPE_BITMAP, in_id, &sz, &byteorder);
	if (sz == 0 || pResource == slim_nil)
		return slim_false;
	return WWWPixelMap_GetPixelMapSub(in_factory, pResource, out_dst);
}

static slim_bool
TWWWPixelMapFactory_Initialize(TWWWPixelMapFactory *self, TWWWPixelMapClassPool *in_pool, slim_int in_pixelmap_type, slim_int in_pixelmap_typeA)
{
	self->fWWWPixelMapClassPool = in_pool;
	self->fPixelMapType = in_pixelmap_type;
	self->fPixelMapTypeA = in_pixelmap_typeA;

	return slim_true;
}

static void
TWWWPixelMapFactory_Finalize(TWWWPixelMapFactory *self)
{
	/* nop */
}

static slim_bool
TResourceChain_GetWAVEUIInfo(TResourceChain *self, TWWWPixelMapFactory *in_factory, slim_int in_id, slim_int in_skin_num,
	TWAVEStyle *out_style, TSkinPart *out_skins, TWWWPixelMap *out_pixels, slim_int *out_style_size, slim_int *out_skin_size)
{
	slim_int i;
	slim_bool result;

	SLIM_ASSERT(out_style);
	SLIM_ASSERT(out_skins);
	SLIM_ASSERT(out_pixels);
	if (!TResourceChain_GetWAVEStyle(self, in_id, out_style_size, out_style) || !TResourceChain_GetWAVESkin(self, in_id, out_skin_size, out_skins)) {
		return slim_false;
	}
#ifdef SLIM_CONFIG_DEBUG
	if (out_style_size) {
		SLIM_ASSERT((*out_style_size) <= sizeof(TWAVEStyle));
	}
	if (out_skin_size) {
		SLIM_ASSERT(((*out_skin_size) / sizeof(TSkinPart)) == (slim_word)in_skin_num);
	}
#endif
	for (i = 0; i < in_skin_num; i++) {
		result = TResourceChain_GetPixelMap(self, in_factory, out_skins[i].fPixelMapID, &out_pixels[i]);
		if (!result) {
			return slim_false;
		}
	}
	return slim_true;
}

static slim_bool
TPLClass_SetStyle(TPLClass *self, TPLStyle *in_style)
{
	slim_memcpy(self->fDefaultStyle, in_style, sizeof(TPLStyle));
	return slim_true;
}

static slim_bool
TPLGlobal_ClassButton_SetStyle(TPLGlobal *self, TPLClass *in_cls, TPLStyle *in_style)
{
	return TPLClass_SetStyle(in_cls, in_style);
}

static slim_bool
TPLGlobal_ClassCheck_SetStyle(TPLGlobal *self, TPLClass *in_cls, slim_int in_button_type, TPLStyle *in_style)
{
	SLIM_ASSERT(in_cls);
	SLIM_ASSERT(in_cls->fDefaultStyle);
	SLIM_ASSERT(in_style);

	switch (in_button_type) {
	case PLATE_BUTTONTYPE_CHECKBOX:
		slim_memcpy(&in_cls->fDefaultStyle->u.fCheckRadio.fCheck, &in_style->u.fCheckRadio.fCheck, sizeof(in_cls->fDefaultStyle->u.fCheckRadio.fCheck));
		return slim_true;
	case PLATE_BUTTONTYPE_RADIO:
		slim_memcpy(&in_cls->fDefaultStyle->u.fCheckRadio.fRadio, &in_style->u.fCheckRadio.fRadio, sizeof(in_cls->fDefaultStyle->u.fCheckRadio.fRadio));
		return slim_true;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return slim_false;
}

static slim_bool
TPLGlobal_ClassChoice_SetStyle(TPLGlobal *self, TPLClass *in_cls, TPLStyle *in_style)
{
	return TPLClass_SetStyle(in_cls, in_style);
}

static slim_bool
TPLGlobal_ClassList_SetStyle(TPLGlobal *self, TPLClass *in_cls, TPLStyle *in_style)
{
	return TPLClass_SetStyle(in_cls, in_style);
}

static slim_bool
TPLGlobal_ClassScrollBar_SetStyle(TPLGlobal *self, TPLClass *in_cls, TPLStyle *in_style)
{
	return TPLClass_SetStyle(in_cls, in_style);
}

static slim_bool
TPLGlobal_ClassText_SetStyle(TPLGlobal *self, TPLClass *in_cls, TPLStyle *in_style)
{
	return TPLClass_SetStyle(in_cls, in_style);
}

static slim_bool
TPWSGlobalContext_SelectDefaultStyle(TPWSGlobalContext *self, slim_int in_wave_type, TPLStyle *in_style)
{
	TPLClass *cls = slim_nil;
	slim_int classid;
	slim_bool ret;

	classid = -1;
	switch (in_wave_type) {
	case WAVE_SKIN_PUSH:
		classid = PLATE_CLASSID_BUTTON;
		break;
	case WAVE_SKIN_CHECKBOX:
	case WAVE_SKIN_RADIO:
		classid = PLATE_CLASSID_CHECK;
		break;
	case WAVE_SKIN_LIST:
		classid = PLATE_CLASSID_LIST;
		break;
	case WAVE_SKIN_CHOICE:
		classid = PLATE_CLASSID_CHOICE;
		break;
	case WAVE_SKIN_TEXTBOX:
		classid = PLATE_CLASSID_TEXT;
		break;
	case WAVE_SKIN_SCROLLBAR:
		classid = PLATE_CLASSID_SCROLLBAR;
		break;
	default:
		return slim_false;
	}
	cls = TPLGlobal_Class_GetById((TPLGlobal *)self, classid);
	if (cls == slim_nil) {
		return slim_false;
	}

	ret = slim_false;
	switch (classid) {
	case PLATE_CLASSID_SCROLLBAR:
		ret = TPLGlobal_ClassScrollBar_SetStyle((TPLGlobal *)self, cls, in_style);
		break;
	case PLATE_CLASSID_BUTTON: /* Push */
		ret = TPLGlobal_ClassButton_SetStyle((TPLGlobal *)self, cls, in_style);
		break;
	case PLATE_CLASSID_CHECK: /* CheckBox and Radio */
		switch (in_wave_type) {
		case WAVE_SKIN_CHECKBOX:
			ret = TPLGlobal_ClassCheck_SetStyle((TPLGlobal *)self, cls, PLATE_BUTTONTYPE_CHECKBOX, in_style);
			break;
		case WAVE_SKIN_RADIO:
			ret = TPLGlobal_ClassCheck_SetStyle((TPLGlobal *)self, cls, PLATE_BUTTONTYPE_RADIO, in_style);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case PLATE_CLASSID_TEXT:
		ret = TPLGlobal_ClassText_SetStyle((TPLGlobal *)self, cls, in_style);
		break;
	case PLATE_CLASSID_LIST:
		ret = TPLGlobal_ClassList_SetStyle((TPLGlobal *)self, cls, in_style);
		break;
	case PLATE_CLASSID_CHOICE:
		ret = TPLGlobal_ClassChoice_SetStyle((TPLGlobal *)self, cls, in_style);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	return ret;
}

static slim_bool
TPLGlobal_PrepareSkinMode(TPLGlobal *self, slim_int in_class_id, slim_int in_skin_num)
{
	TPLClass *cls;

	cls = TPLGlobal_Class_GetById(self, in_class_id);
	if (!cls) {
		return slim_false;
	}
	TPLClass_SetDrawType(cls, PWS_CONTROL_DRAWTYPE_SKIN);
	return slim_true;
}

#define PLBUTTON_DEFAULT_PADDING 4
static void
TButtonCompoStyle_Convert(TButtonCompoStyle *self, slim_int in_button_type, TPLStyle *out_style)
{
	SLIM_ASSERT(out_style);
	slim_memset(out_style, 0, sizeof(TPLStyle));

	/* set plate default properties */
	out_style->fPadding[SLIM_EDGE_LEFT] = PLBUTTON_DEFAULT_PADDING;
	out_style->fPadding[SLIM_EDGE_RIGHT] = PLBUTTON_DEFAULT_PADDING;
	out_style->fPadding[SLIM_EDGE_TOP] = PLBUTTON_DEFAULT_PADDING;
	out_style->fPadding[SLIM_EDGE_BOTTOM] = PLBUTTON_DEFAULT_PADDING;
/* 	out_style->u.fButton.fShadowColor = PLATE_COMPO_COLOR_DEFAULT_SHADOW;
	out_style->u.fButton.fHighLightColor = PLATE_COMPO_COLOR_DEFAULT_HIGHLIGHT; */

	/* set converted result */
	switch (in_button_type) {
	case PLATE_BUTTONTYPE_PUSH:
		out_style->fInternalMargin[SLIM_EDGE_LEFT] = 0; /*self->fMargin[SLIM_EDGE_LEFT];*/ /* ugh!; */
		out_style->fInternalMargin[SLIM_EDGE_TOP] = 0; /*self->fMargin[SLIM_EDGE_TOP];*/
		out_style->fInternalMargin[SLIM_EDGE_RIGHT] = 0; /*self->fMargin[SLIM_EDGE_RIGHT];*/
		out_style->fInternalMargin[SLIM_EDGE_BOTTOM] = 0; /*self->fMargin[SLIM_EDGE_BOTTOM];*/
		out_style->fPadding[SLIM_EDGE_LEFT] = self->fMargin[SLIM_EDGE_LEFT] + self->fTextMargin[SLIM_EDGE_LEFT]; /* ugh!; */
		out_style->fPadding[SLIM_EDGE_TOP] = self->fMargin[SLIM_EDGE_TOP] + self->fTextMargin[SLIM_EDGE_TOP]; /* ugh!; */
		out_style->fPadding[SLIM_EDGE_RIGHT] = self->fMargin[SLIM_EDGE_RIGHT] + self->fTextMargin[SLIM_EDGE_RIGHT]; /* ugh!; */
		out_style->fPadding[SLIM_EDGE_BOTTOM] = self->fMargin[SLIM_EDGE_BOTTOM] + self->fTextMargin[SLIM_EDGE_BOTTOM]; /* ugh!; */
		out_style->u.fButton.fFocusedTextColor = self->fTextColor[1]; /* focused */
		out_style->u.fButton.fDisabledTextColor = self->fDisabledTextColor[0]; /* text shadow color - disabled */
		out_style->u.fButton.fDisabledTextShadowColor = self->fDisabledTextColor[1]; /* text color - disabled */
		/* out_style->u.fButton.u.fPush.fDummy = self->fStyle.fPush.fDummy; */ /* ? */
		break;
	case PLATE_BUTTONTYPE_CHECKBOX:
		out_style->u.fCheckRadio.fCheck.fInternalMargin[SLIM_EDGE_LEFT] = self->fMargin[SLIM_EDGE_LEFT];
		out_style->u.fCheckRadio.fCheck.fInternalMargin[SLIM_EDGE_TOP] = self->fMargin[SLIM_EDGE_TOP];
		out_style->u.fCheckRadio.fCheck.fInternalMargin[SLIM_EDGE_RIGHT] = self->fMargin[SLIM_EDGE_RIGHT];
		out_style->u.fCheckRadio.fCheck.fInternalMargin[SLIM_EDGE_BOTTOM] = self->fMargin[SLIM_EDGE_BOTTOM];
		out_style->u.fCheckRadio.fCheck.fPadding[SLIM_EDGE_LEFT] = self->fTextMargin[SLIM_EDGE_LEFT];
		out_style->u.fCheckRadio.fCheck.fPadding[SLIM_EDGE_TOP] = self->fTextMargin[SLIM_EDGE_TOP];
		out_style->u.fCheckRadio.fCheck.fPadding[SLIM_EDGE_RIGHT] = self->fTextMargin[SLIM_EDGE_RIGHT];
		out_style->u.fCheckRadio.fCheck.fPadding[SLIM_EDGE_BOTTOM] = self->fTextMargin[SLIM_EDGE_BOTTOM];
/*
		self->fBorder;
		self->fSurfaceColor[0]; 
		self->fSurfaceColor[1]; 
		self->fSurfaceColor[2]; 
		self->fTextColor[0]; 
		self->fTextColor[1]; 
		self->fDisabledTextColor[0]; 
		self->fDisabledTextColor[1]; 
		self->fStyle.fPush.fDummy; 
*/
		break;
	case PLATE_BUTTONTYPE_RADIO:
		out_style->u.fCheckRadio.fRadio.fInternalMargin[SLIM_EDGE_LEFT] = self->fMargin[SLIM_EDGE_LEFT];
		out_style->u.fCheckRadio.fRadio.fInternalMargin[SLIM_EDGE_TOP] = self->fMargin[SLIM_EDGE_TOP];
		out_style->u.fCheckRadio.fRadio.fInternalMargin[SLIM_EDGE_RIGHT] = self->fMargin[SLIM_EDGE_RIGHT];
		out_style->u.fCheckRadio.fRadio.fInternalMargin[SLIM_EDGE_BOTTOM] = self->fMargin[SLIM_EDGE_BOTTOM];
		out_style->u.fCheckRadio.fRadio.fPadding[SLIM_EDGE_LEFT] = self->fTextMargin[SLIM_EDGE_LEFT];
		out_style->u.fCheckRadio.fRadio.fPadding[SLIM_EDGE_TOP] = self->fTextMargin[SLIM_EDGE_TOP];
		out_style->u.fCheckRadio.fRadio.fPadding[SLIM_EDGE_RIGHT] = self->fTextMargin[SLIM_EDGE_RIGHT];
		out_style->u.fCheckRadio.fRadio.fPadding[SLIM_EDGE_BOTTOM] = self->fTextMargin[SLIM_EDGE_BOTTOM];
/*
		self->fBorder;
		self->fSurfaceColor[0]; 
		self->fSurfaceColor[1]; 
		self->fSurfaceColor[2]; 
		self->fTextColor[0]; 
		self->fTextColor[1]; 
		self->fDisabledTextColor[0]; 
		self->fDisabledTextColor[1]; 
		self->fStyle.fPush.fDummy; 
*/
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

static void
TListCompoStyle_Convert(TListCompoStyle *self, TPLStyle *out_style)
{
	SLIM_ASSERT(out_style);
	slim_memset(out_style, 0, sizeof(TPLStyle));

	/* set plate default properties */
	/* out_style->u.fList.DUPAfShadowColor = PLATE_COMPO_COLOR_DEFAULT_SHADOW;
	out_style->u.fList.fHighLightColor = PLATE_COMPO_COLOR_DEFAULT_HIGHLIGHT; */

	/* set converted result */
	out_style->fInternalMargin[SLIM_EDGE_LEFT] = self->fMargin[SLIM_EDGE_LEFT];
	out_style->fInternalMargin[SLIM_EDGE_TOP] = self->fMargin[SLIM_EDGE_TOP];
	out_style->fInternalMargin[SLIM_EDGE_RIGHT] = self->fMargin[SLIM_EDGE_RIGHT];
	out_style->fInternalMargin[SLIM_EDGE_BOTTOM] = self->fMargin[SLIM_EDGE_BOTTOM];
	out_style->fPadding[SLIM_EDGE_LEFT] = self->fTextMargin[SLIM_EDGE_LEFT];
	out_style->fPadding[SLIM_EDGE_TOP] = self->fTextMargin[SLIM_EDGE_TOP];
	out_style->fPadding[SLIM_EDGE_RIGHT] = self->fTextMargin[SLIM_EDGE_RIGHT];
	out_style->fPadding[SLIM_EDGE_BOTTOM] = self->fTextMargin[SLIM_EDGE_BOTTOM];
	out_style->u.fList.fSelectedBackgroundColor = self->fItemBackgroundColor[1]; /* selected */
	out_style->u.fList.fFocusedBackgroundColor = self->fItemBackgroundColor[2]; /* caret */
	out_style->u.fList.fSelectedFocusedBackgroundColor = self->fItemBackgroundColor[3]; /* selected/caret */
	out_style->u.fList.fDisabledBackgroundColor = self->fItemBackgroundColor[4]; /* disabled */
	out_style->u.fList.fDisabledSelectedBackgroundColor = self->fItemBackgroundColor[5]; /* selected/disabled */
	out_style->u.fList.fDisabledFocusedBackgroundColor = self->fItemBackgroundColor[6]; /* caret/disabled */
	out_style->u.fList.fDisabledFocusedSelectedBackgroundColor = self->fItemBackgroundColor[7]; /* selected/caret/disabled */
	out_style->u.fList.fSelectedTextColor = self->fItemTextColor[1]; /* selected */
	out_style->u.fList.fFocusedTextColor = self->fItemTextColor[2]; /* caret */
	out_style->u.fList.fSelectedFocusedTextColor = self->fItemTextColor[3]; /* selected/caret */
	out_style->u.fList.fDisabledTextColor = self->fItemTextColor[4]; /* disabled */
	out_style->u.fList.fDisabledSelectedTextColor = self->fItemTextColor[5]; /* selected/disabled */
	out_style->u.fList.fDisabledFocusedTextColor = self->fItemTextColor[6]; /* caret/disabled */
	out_style->u.fList.fDisabledFocusedSelectedTextColor = self->fItemTextColor[7]; /* selected/caret/disabled */
}

static void
TChoiceCompoStyle_Convert(TChoiceCompoStyle *self, TPLStyle *out_style)
{
	SLIM_ASSERT(out_style);
	slim_memset(out_style, 0, sizeof(TPLStyle));

	/* set plate default properties : nothing */

	/* set converted result */
	out_style->u.fChoice.fDropDownList.fInternalMargin[SLIM_EDGE_LEFT] = self->fDropDownListStyle.fMargin[SLIM_EDGE_LEFT];
	out_style->u.fChoice.fDropDownList.fInternalMargin[SLIM_EDGE_TOP] = self->fDropDownListStyle.fMargin[SLIM_EDGE_TOP];
	out_style->u.fChoice.fDropDownList.fInternalMargin[SLIM_EDGE_RIGHT] = self->fDropDownListStyle.fMargin[SLIM_EDGE_RIGHT];
	out_style->u.fChoice.fDropDownList.fInternalMargin[SLIM_EDGE_BOTTOM] = self->fDropDownListStyle.fMargin[SLIM_EDGE_BOTTOM];
	out_style->u.fChoice.fDropDownList.fPadding[SLIM_EDGE_LEFT] = self->fDropDownListStyle.fTextMargin[SLIM_EDGE_LEFT];
	out_style->u.fChoice.fDropDownList.fPadding[SLIM_EDGE_TOP] = self->fDropDownListStyle.fTextMargin[SLIM_EDGE_TOP];
	out_style->u.fChoice.fDropDownList.fPadding[SLIM_EDGE_RIGHT] = self->fDropDownListStyle.fTextMargin[SLIM_EDGE_RIGHT];
	out_style->u.fChoice.fDropDownList.fPadding[SLIM_EDGE_BOTTOM] = self->fDropDownListStyle.fTextMargin[SLIM_EDGE_BOTTOM];
	out_style->u.fChoice.fDropDownList.fStyle.fSelectedBackgroundColor = self->fDropDownListStyle.fItemBackgroundColor[1]; /* selected */
	out_style->u.fChoice.fDropDownList.fStyle.fFocusedBackgroundColor = self->fDropDownListStyle.fItemBackgroundColor[2]; /* caret */
	out_style->u.fChoice.fDropDownList.fStyle.fSelectedFocusedBackgroundColor = self->fDropDownListStyle.fItemBackgroundColor[3]; /* selected/caret */
	out_style->u.fChoice.fDropDownList.fStyle.fDisabledBackgroundColor = self->fDropDownListStyle.fItemBackgroundColor[4]; /* disabled */
	out_style->u.fChoice.fDropDownList.fStyle.fDisabledSelectedBackgroundColor = self->fDropDownListStyle.fItemBackgroundColor[5]; /* selected/disabled */
	out_style->u.fChoice.fDropDownList.fStyle.fDisabledFocusedBackgroundColor = self->fDropDownListStyle.fItemBackgroundColor[6]; /* caret/disabled */
	out_style->u.fChoice.fDropDownList.fStyle.fDisabledFocusedSelectedBackgroundColor = self->fDropDownListStyle.fItemBackgroundColor[7]; /* selected/caret/disabled */
	out_style->u.fChoice.fDropDownList.fStyle.fSelectedTextColor = self->fDropDownListStyle.fItemTextColor[1]; /* selected */
	out_style->u.fChoice.fDropDownList.fStyle.fFocusedTextColor = self->fDropDownListStyle.fItemTextColor[2]; /* caret */
	out_style->u.fChoice.fDropDownList.fStyle.fSelectedFocusedTextColor = self->fDropDownListStyle.fItemTextColor[3]; /* selected/caret */
	out_style->u.fChoice.fDropDownList.fStyle.fDisabledTextColor = self->fDropDownListStyle.fItemTextColor[4]; /* disabled */
	out_style->u.fChoice.fDropDownList.fStyle.fDisabledSelectedTextColor = self->fDropDownListStyle.fItemTextColor[5]; /* selected/disabled */
	out_style->u.fChoice.fDropDownList.fStyle.fDisabledFocusedTextColor = self->fDropDownListStyle.fItemTextColor[6]; /* caret/disabled */
	out_style->u.fChoice.fDropDownList.fStyle.fDisabledFocusedSelectedTextColor = self->fDropDownListStyle.fItemTextColor[7]; /* selected/caret/disabled */
	out_style->fInternalMargin[SLIM_EDGE_LEFT] = self->fMargin[SLIM_EDGE_LEFT];
	out_style->fInternalMargin[SLIM_EDGE_TOP] = self->fMargin[SLIM_EDGE_TOP];
	out_style->fInternalMargin[SLIM_EDGE_RIGHT] = self->fMargin[SLIM_EDGE_RIGHT];
	out_style->fInternalMargin[SLIM_EDGE_BOTTOM] = self->fMargin[SLIM_EDGE_BOTTOM];
	out_style->fPadding[SLIM_EDGE_LEFT] = self->fTextMargin[SLIM_EDGE_LEFT];
	out_style->fPadding[SLIM_EDGE_TOP] = self->fTextMargin[SLIM_EDGE_TOP];
	out_style->fPadding[SLIM_EDGE_RIGHT] = self->fTextMargin[SLIM_EDGE_RIGHT];
	out_style->fPadding[SLIM_EDGE_BOTTOM] = self->fTextMargin[SLIM_EDGE_BOTTOM];
	out_style->u.fChoice.fFocusedTextColor = self->fTextColor[1]; /* Choice Box Text Color - focused */
	out_style->u.fChoice.fDisabledTextColor = self->fTextColor[2]; /* Choice Box Text Color - disabled */
	out_style->u.fChoice.fButtonWidth = self->fButtonWidth;
}

static void
TTextBoxCompoStyle_Convert(TTextBoxCompoStyle *self, TPLStyle *out_style)
{
	SLIM_ASSERT(out_style);
	slim_memset(out_style, 0, sizeof(TPLStyle));

	/* set plate default properties */
	/* out_style->u.fText.fHighLightColor = PLATE_COMPO_COLOR_DEFAULT_HIGHLIGHT;
	out_style->u.fText.fShadowColor = PLATE_COMPO_COLOR_DEFAULT_SHADOW; */
	out_style->u.fText.fDisabledTextColor = PLATE_COMPO_COLOR_DEFAULT_DISABLED_TEXT;
	out_style->u.fText.fSelectedTextColor = PLATE_COMPO_COLOR_DEFAULT_SELECTED_TEXT;

	/* set converted result */
	out_style->fInternalMargin[SLIM_EDGE_LEFT] = self->fMargin[SLIM_EDGE_LEFT];
	out_style->fInternalMargin[SLIM_EDGE_TOP] = self->fMargin[SLIM_EDGE_TOP];
	out_style->fInternalMargin[SLIM_EDGE_RIGHT] = self->fMargin[SLIM_EDGE_RIGHT];
	out_style->fInternalMargin[SLIM_EDGE_BOTTOM] = self->fMargin[SLIM_EDGE_BOTTOM];
	out_style->fBorder[SLIM_EDGE_LEFT] = self->fBorder;
	out_style->fBorder[SLIM_EDGE_RIGHT] = self->fBorder;
	out_style->fBorder[SLIM_EDGE_TOP] = self->fBorder;
	out_style->fBorder[SLIM_EDGE_BOTTOM] = self->fBorder;
	out_style->fPadding[SLIM_EDGE_LEFT] = self->fTextMargin[SLIM_EDGE_LEFT];
	out_style->fPadding[SLIM_EDGE_TOP] = self->fTextMargin[SLIM_EDGE_TOP];
	out_style->fPadding[SLIM_EDGE_RIGHT] = self->fTextMargin[SLIM_EDGE_RIGHT];
	out_style->fPadding[SLIM_EDGE_BOTTOM] = self->fTextMargin[SLIM_EDGE_BOTTOM];
	out_style->u.fText.fCaretColor = self->fCaretColor;
	out_style->u.fText.fFocusedCaretColor = self->fFocusedCaretColor;
	out_style->u.fText.fReverseBackgroundColor = self->fReverseBackgroundColor;
	out_style->u.fText.fFocusedBackgroundColor = self->fFocusedBackgroundColor;
	out_style->u.fText.fFocusedReverseBackgroundColor = self->fFocusedReverseBackgroundColor;
	out_style->u.fText.fReverseTextColor = self->fReverseTextColor;
	out_style->u.fText.fFocusedTextColor = self->fFocusedTextColor;
	out_style->u.fText.fFocusedReverseTextColor = self->fFocusedReverseTextColor;
}

static void
TScrollBarStyle_Convert(TScrollBarStyle *self, TPLStyle *out_style)
{
	SLIM_ASSERT(out_style);
	slim_memset(out_style, 0, sizeof(TPLStyle));

	/* set plate default properties : nothing */

	/* set converted result */
	out_style->u.fScrollBar.fSeparatorWidth = self->fSeparatorWidth;
	out_style->u.fScrollBar.fButtonBorder = self->fButtonBorder;
	out_style->u.fScrollBar.fKnobBorder = self->fKnobBorder;
	out_style->u.fScrollBar.fColors.fSeparatorColor = self->fScrollSeparatorColor;
	out_style->u.fScrollBar.fColors.fArrowColor = self->fScrollArrowColor;
	out_style->u.fScrollBar.fColors.fCrossAreaColor = self->fScrollCrossAreaColor;
}

static slim_bool
TPWSGlobalContext_SetWaveSkinPixelMap(TPWSGlobalContext *self, slim_int in_plate_type, slim_int in_plate_state, slim_int in_plate_slot,
	TSkinPart *in_wave_skin, TWWWPixelMap *in_wave_pixel, slim_int in_wave_state)
{
	TPLClass *cls;
	TPWSSkin skin;
	slim_bool ret;
	TSkinPart *part;

	cls = TPLGlobal_Class_GetById((TPLGlobal *)self, in_plate_type);
	skin = (TPWSSkin)TPLGlobal_Class_SetSkinPixelMap((TPLGlobal *)self, cls, in_plate_state, in_plate_slot, 0, SLIM_INT_MAX, &in_wave_pixel[in_wave_state]);
	if (skin == slim_nil) {
		return slim_false;
	}
	PWSGlobalContext_SetSkinPixelMapFinalizeProc(skin, WAVESkinPixelMapHolder_FinalizePixelMapProc);

	part = &in_wave_skin[in_wave_state];
	ret = TPWSGlobalContext_SetSkinSeparate(self, skin, part->fX0, part->fX1, part->fY0, part->fY1, slim_false, 0);
	if (!ret) {
		TPWSGlobalContext_DeleteSkin(self, skin);
	}
	SLIM_ASSERT(ret);
	return ret;
}

static slim_bool
TPWSGlobalContext_ApplyWAVEPushSkin(TPWSGlobalContext *self, TResourceChain *in_resource, TWWWPixelMapFactory *in_factory, TWAVESkinPixelMapHolder *in_holder)
{
	TSkinPart skins[WAVE_SKIN_PUSH_TYPES];
	TWAVEStyle style;
	TPLStyle plstyle;
	TWWWPixelMap *pixels;
	slim_int style_size, skin_size;
	slim_int pixels_size;

	if (!TPLGlobal_PrepareSkinMode((TPLGlobal *)self, PLATE_CLASSID_BUTTON, PWS_SKIN_BUTTON_IDS))
		return slim_false;
	pixels = TWAVESkinPixelMapHolder_PixelMaps(in_holder, WAVE_SKIN_PUSH, &pixels_size);
	SLIM_ASSERT(pixels != slim_nil);
	SLIM_ASSERT(pixels_size >= WAVE_SKIN_PUSH_TYPES);
	if (!TResourceChain_GetWAVEUIInfo(in_resource, in_factory, WAVE_SKIN_PUSH, WAVE_SKIN_PUSH_TYPES, &style, skins, pixels, &style_size, &skin_size))
		return slim_false;
	SLIM_ASSERT(style_size == sizeof(TButtonCompoStyle));

	TButtonCompoStyle_Convert(&style.fButtonCompo, PLATE_BUTTONTYPE_PUSH, &plstyle);
	TPWSGlobalContext_SelectDefaultStyle(self, WAVE_SKIN_PUSH, &plstyle);

	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_BUTTON, PWS_STATEFLAG_NORMAL, PWS_SKIN_BUTTON_ID_NORMAL, skins, pixels, WAVE_SKIN_PUSH_TYPE_NORMAL);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_BUTTON, PWS_STATEFLAG_FOCUSED, PWS_SKIN_BUTTON_ID_NORMAL, skins, pixels, WAVE_SKIN_PUSH_TYPE_FOCUSED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_BUTTON, PWS_STATEFLAG_HIT, PWS_SKIN_BUTTON_ID_NORMAL, skins, pixels, WAVE_SKIN_PUSH_TYPE_HIT);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_BUTTON, PWS_STATEFLAG_DISABLED, PWS_SKIN_BUTTON_ID_NORMAL, skins, pixels, WAVE_SKIN_PUSH_TYPE_DISABLED);

	return slim_true;
}

static slim_bool
TPWSGlobalContext_ApplyWAVECheckBoxSkin(TPWSGlobalContext *self, TResourceChain *in_resource, TWWWPixelMapFactory *in_factory, TWAVESkinPixelMapHolder *in_holder)
{
	TSkinPart skins[WAVE_SKIN_CHECKBOX_TYPES];
	TWAVEStyle style;
	TPLStyle plstyle;
	TWWWPixelMap *pixels;
	slim_int style_size, skin_size;
	slim_int pixels_size;

	if (!TPLGlobal_PrepareSkinMode((TPLGlobal *)self, PLATE_CLASSID_CHECK, PWS_SKIN_CHECK_RADIO_IDS)) {
		return slim_false;
	}
	pixels = TWAVESkinPixelMapHolder_PixelMaps(in_holder, WAVE_SKIN_CHECKBOX, &pixels_size);
	SLIM_ASSERT(pixels != slim_nil);
	SLIM_ASSERT(pixels_size >= WAVE_SKIN_CHECKBOX_TYPES);
	if (!TResourceChain_GetWAVEUIInfo(in_resource, in_factory, WAVE_SKIN_CHECKBOX, WAVE_SKIN_CHECKBOX_TYPES, &style, skins, pixels, &style_size, &skin_size)) {
		return slim_false;
	}
	SLIM_ASSERT(style_size == sizeof(TButtonCompoStyle));
	TButtonCompoStyle_Convert(&style.fButtonCompo, PLATE_BUTTONTYPE_CHECKBOX, &plstyle);
	TPWSGlobalContext_SelectDefaultStyle(self, WAVE_SKIN_CHECKBOX, &plstyle);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHECK, PWS_STATEFLAG_NORMAL, PWS_SKIN_CHECK_ID_BACKGROUND, skins, pixels, WAVE_SKIN_CHECKBOX_TYPE_BACKGROUND_NORMAL);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHECK, PWS_STATEFLAG_FOCUSED, PWS_SKIN_CHECK_ID_BACKGROUND, skins, pixels, WAVE_SKIN_CHECKBOX_TYPE_BACKGROUND_FOCUSED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHECK, PWS_STATEFLAG_HIT, PWS_SKIN_CHECK_ID_BACKGROUND, skins, pixels, WAVE_SKIN_CHECKBOX_TYPE_BACKGROUND_HIT);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHECK, PWS_STATEFLAG_DISABLED, PWS_SKIN_CHECK_ID_BACKGROUND, skins, pixels, WAVE_SKIN_CHECKBOX_TYPE_BACKGROUND_DISABLED);

	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHECK, PWS_STATEFLAG_NORMAL, PWS_SKIN_CHECK_ID_NORMAL, skins, pixels, WAVE_SKIN_CHECKBOX_TYPE_BASE_NORMAL);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHECK, PWS_STATEFLAG_FOCUSED, PWS_SKIN_CHECK_ID_NORMAL, skins, pixels, WAVE_SKIN_CHECKBOX_TYPE_BASE_FOCUSED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHECK, PWS_STATEFLAG_HIT, PWS_SKIN_CHECK_ID_NORMAL, skins, pixels, WAVE_SKIN_CHECKBOX_TYPE_BASE_HIT);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHECK, PWS_STATEFLAG_DISABLED, PWS_SKIN_CHECK_ID_NORMAL, skins, pixels, WAVE_SKIN_CHECKBOX_TYPE_BASE_DISABLED);

	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHECK, PWS_STATEFLAG_CHECKED | PWS_STATEFLAG_NORMAL, PWS_SKIN_CHECK_ID_NORMAL, skins, pixels, WAVE_SKIN_CHECKBOX_TYPE_MARK_NORMAL);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHECK, PWS_STATEFLAG_CHECKED | PWS_STATEFLAG_FOCUSED, PWS_SKIN_CHECK_ID_NORMAL, skins, pixels, WAVE_SKIN_CHECKBOX_TYPE_MARK_FOCUSED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHECK, PWS_STATEFLAG_CHECKED | PWS_STATEFLAG_HIT, PWS_SKIN_CHECK_ID_NORMAL, skins, pixels, WAVE_SKIN_CHECKBOX_TYPE_MARK_HIT);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHECK, PWS_STATEFLAG_CHECKED | PWS_STATEFLAG_DISABLED, PWS_SKIN_CHECK_ID_NORMAL, skins, pixels, WAVE_SKIN_CHECKBOX_TYPE_MARK_DISABLED);

	return slim_true;
}

static slim_bool
TPWSGlobalContext_ApplyWAVERadioSkin(TPWSGlobalContext *self, TResourceChain *in_resource, TWWWPixelMapFactory *in_factory, TWAVESkinPixelMapHolder *in_holder)
{
	TSkinPart skins[WAVE_SKIN_RADIO_TYPES];
	TWAVEStyle style;
	TPLStyle plstyle;
	TWWWPixelMap *pixels;
	slim_int style_size, skin_size;
	slim_int pixels_size;

#if 0 /* prepare skin for RADIO is already done in CHECK */
	if (!TPLGlobal_PrepareSkinMode(self, PLATE_CLASSID_CHECK, PWS_SKIN_CHECK_RADIO_IDS)) {
		return slim_false;
	}
#endif
	pixels = TWAVESkinPixelMapHolder_PixelMaps(in_holder, WAVE_SKIN_RADIO, &pixels_size);
	SLIM_ASSERT(pixels != slim_nil);
	SLIM_ASSERT(pixels_size >= WAVE_SKIN_RADIO_TYPES);
	if (!TResourceChain_GetWAVEUIInfo(in_resource, in_factory, WAVE_SKIN_RADIO, WAVE_SKIN_RADIO_TYPES, &style, skins, pixels, &style_size, &skin_size)) {
		return slim_false;
	}
	SLIM_ASSERT(style_size == sizeof(TButtonCompoStyle));
	TButtonCompoStyle_Convert(&style.fButtonCompo, PLATE_BUTTONTYPE_RADIO, &plstyle);
	TPWSGlobalContext_SelectDefaultStyle(self, WAVE_SKIN_RADIO, &plstyle);

	/* Ugh!; background, base and mark should be recognized */
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHECK, PWS_STATEFLAG_NORMAL, PWS_SKIN_RADIO_ID_BACKGROUND, skins, pixels, WAVE_SKIN_RADIO_TYPE_BACKGROUND_NORMAL);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHECK, PWS_STATEFLAG_FOCUSED, PWS_SKIN_RADIO_ID_BACKGROUND, skins, pixels, WAVE_SKIN_RADIO_TYPE_BACKGROUND_FOCUSED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHECK, PWS_STATEFLAG_HIT, PWS_SKIN_RADIO_ID_BACKGROUND, skins, pixels, WAVE_SKIN_RADIO_TYPE_BACKGROUND_HIT);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHECK, PWS_STATEFLAG_DISABLED, PWS_SKIN_RADIO_ID_BACKGROUND, skins, pixels, WAVE_SKIN_RADIO_TYPE_BACKGROUND_DISABLED);

	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHECK, PWS_STATEFLAG_NORMAL, PWS_SKIN_RADIO_ID_NORMAL, skins, pixels, WAVE_SKIN_RADIO_TYPE_BASE_NORMAL);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHECK, PWS_STATEFLAG_FOCUSED, PWS_SKIN_RADIO_ID_NORMAL, skins, pixels, WAVE_SKIN_RADIO_TYPE_BASE_FOCUSED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHECK, PWS_STATEFLAG_HIT, PWS_SKIN_RADIO_ID_NORMAL, skins, pixels, WAVE_SKIN_RADIO_TYPE_BASE_HIT);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHECK, PWS_STATEFLAG_DISABLED, PWS_SKIN_RADIO_ID_NORMAL, skins, pixels, WAVE_SKIN_RADIO_TYPE_BASE_DISABLED);

	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHECK, PWS_STATEFLAG_CHECKED | PWS_STATEFLAG_NORMAL, PWS_SKIN_RADIO_ID_NORMAL, skins, pixels, WAVE_SKIN_RADIO_TYPE_MARK_NORMAL);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHECK, PWS_STATEFLAG_CHECKED | PWS_STATEFLAG_FOCUSED, PWS_SKIN_RADIO_ID_NORMAL, skins, pixels, WAVE_SKIN_RADIO_TYPE_MARK_FOCUSED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHECK, PWS_STATEFLAG_CHECKED | PWS_STATEFLAG_HIT, PWS_SKIN_RADIO_ID_NORMAL, skins, pixels, WAVE_SKIN_RADIO_TYPE_MARK_HIT);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHECK, PWS_STATEFLAG_CHECKED | PWS_STATEFLAG_DISABLED, PWS_SKIN_RADIO_ID_NORMAL, skins, pixels, WAVE_SKIN_RADIO_TYPE_MARK_DISABLED);

	return slim_true;
}

static slim_bool
TPWSGlobalContext_ApplyWAVEListSkin(TPWSGlobalContext *self, TResourceChain *in_resource, TWWWPixelMapFactory *in_factory, TWAVESkinPixelMapHolder *in_holder)
{
	TSkinPart skins[WAVE_SKIN_LIST_TYPES];
	TWAVEStyle style;
	TPLStyle plstyle;
	TWWWPixelMap *pixels;
	slim_int style_size, skin_size;
	slim_int pixels_size;

	if (!TPLGlobal_PrepareSkinMode((TPLGlobal *)self, PLATE_CLASSID_LIST, PWS_SKIN_LIST_IDS)) {
		return slim_false;
	}
	pixels = TWAVESkinPixelMapHolder_PixelMaps(in_holder, WAVE_SKIN_LIST, &pixels_size);
	SLIM_ASSERT(pixels != slim_nil);
	SLIM_ASSERT(pixels_size >= WAVE_SKIN_LIST_TYPES);
	if (!TResourceChain_GetWAVEUIInfo(in_resource, in_factory, WAVE_SKIN_LIST, WAVE_SKIN_LIST_TYPES, &style, skins, pixels, &style_size, &skin_size)) {
		return slim_false;
	}
	SLIM_ASSERT(style_size == sizeof(TListCompoStyle));
	TListCompoStyle_Convert(&style.fListCompo, &plstyle);
	TPWSGlobalContext_SelectDefaultStyle(self, WAVE_SKIN_LIST, &plstyle);

	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_LIST, PWS_STATEFLAG_NORMAL, PWS_SKIN_LIST_ID_BACKGROUND, skins, pixels, WAVE_SKIN_LIST_TYPE_BACKGROUND_NORMAL);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_LIST, PWS_STATEFLAG_FOCUSED, PWS_SKIN_LIST_ID_BACKGROUND, skins, pixels, WAVE_SKIN_LIST_TYPE_BACKGROUND_FOCUSED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_LIST, PWS_STATEFLAG_SELECTED, PWS_SKIN_LIST_ID_BACKGROUND, skins, pixels, WAVE_SKIN_LIST_TYPE_BACKGROUND_HIT);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_LIST, PWS_STATEFLAG_DISABLED, PWS_SKIN_LIST_ID_BACKGROUND, skins, pixels, WAVE_SKIN_LIST_TYPE_BACKGROUND_DISABLED);

	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_LIST, PWS_STATEFLAG_NORMAL, PWS_SKIN_LIST_ID_NORMAL, skins, pixels, WAVE_SKIN_LIST_TYPE_ITEM_NORMAL);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_LIST, PWS_STATEFLAG_SELECTED, PWS_SKIN_LIST_ID_NORMAL, skins, pixels, WAVE_SKIN_LIST_TYPE_ITEM_SELECTED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_LIST, PWS_STATEFLAG_FOCUSED, PWS_SKIN_LIST_ID_NORMAL, skins, pixels, WAVE_SKIN_LIST_TYPE_ITEM_CARET);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_LIST, PWS_STATEFLAG_SELECTED | PWS_STATEFLAG_FOCUSED, PWS_SKIN_LIST_ID_NORMAL, skins, pixels, WAVE_SKIN_LIST_TYPE_ITEM_SELECTED_CARET);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_LIST, PWS_STATEFLAG_DISABLED, PWS_SKIN_LIST_ID_NORMAL, skins, pixels, WAVE_SKIN_LIST_TYPE_ITEM_DISABLED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_LIST, PWS_STATEFLAG_SELECTED | PWS_STATEFLAG_DISABLED, PWS_SKIN_LIST_ID_NORMAL, skins, pixels, WAVE_SKIN_LIST_TYPE_ITEM_SELECTED_DISABLED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_LIST, PWS_STATEFLAG_FOCUSED | PWS_STATEFLAG_DISABLED, PWS_SKIN_LIST_ID_NORMAL, skins, pixels, WAVE_SKIN_LIST_TYPE_ITEM_CARET_DISABLED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_LIST, PWS_STATEFLAG_SELECTED | PWS_STATEFLAG_FOCUSED | PWS_STATEFLAG_DISABLED, PWS_SKIN_LIST_ID_NORMAL, skins, pixels, WAVE_SKIN_LIST_TYPE_ITEM_SELECTED_CARET_DISABLED);

	return slim_true;
}

static slim_bool
TPWSGlobalContext_ApplyWAVEChoiceSkin(TPWSGlobalContext *self, TResourceChain *in_resource, TWWWPixelMapFactory *in_factory, TWAVESkinPixelMapHolder *in_holder)
{
	TSkinPart skins[WAVE_SKIN_CHOICE_TYPES];
	TWAVEStyle style;
	TPLStyle plstyle;
	TWWWPixelMap *pixels;
	slim_int style_size, skin_size;
	slim_int pixels_size;

	if (!TPLGlobal_PrepareSkinMode((TPLGlobal *)self, PLATE_CLASSID_CHOICE, PWS_SKIN_CHOICE_IDS)) {
		return slim_false;
	}
	pixels = TWAVESkinPixelMapHolder_PixelMaps(in_holder, WAVE_SKIN_CHOICE, &pixels_size);
	SLIM_ASSERT(pixels != slim_nil);
	SLIM_ASSERT(pixels_size >= WAVE_SKIN_CHOICE_TYPES);
	if (!TResourceChain_GetWAVEUIInfo(in_resource, in_factory, WAVE_SKIN_CHOICE, WAVE_SKIN_CHOICE_TYPES, &style, skins, pixels, &style_size, &skin_size)) {
		return slim_false;
	}
	SLIM_ASSERT(style_size == sizeof(TChoiceCompoStyle));
	TChoiceCompoStyle_Convert(&style.fChoiceCompo, &plstyle);
	TPWSGlobalContext_SelectDefaultStyle(self, WAVE_SKIN_CHOICE, &plstyle);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHOICE, PWS_STATEFLAG_NORMAL, PWS_SKIN_CHOICE_ID_LIST_BACKGROUND, skins, pixels, WAVE_SKIN_CHOICE_TYPE_DROPDOWN_BACKGROUND_NORMAL);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHOICE, PWS_STATEFLAG_FOCUSED, PWS_SKIN_CHOICE_ID_LIST_BACKGROUND, skins, pixels, WAVE_SKIN_CHOICE_TYPE_DROPDOWN_BACKGROUND_FOCUSED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHOICE, PWS_STATEFLAG_SELECTED, PWS_SKIN_CHOICE_ID_LIST_BACKGROUND, skins, pixels, WAVE_SKIN_CHOICE_TYPE_DROPDOWN_BACKGROUND_HIT);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHOICE, PWS_STATEFLAG_DISABLED, PWS_SKIN_CHOICE_ID_LIST_BACKGROUND, skins, pixels, WAVE_SKIN_CHOICE_TYPE_DROPDOWN_BACKGROUND_DISABLED);

	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHOICE, PWS_STATEFLAG_NORMAL, PWS_SKIN_CHOICE_ID_LIST_ITEM, skins, pixels, WAVE_SKIN_CHOICE_TYPE_DROPDOWN_ITEM_NORMAL);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHOICE, PWS_STATEFLAG_SELECTED, PWS_SKIN_CHOICE_ID_LIST_ITEM, skins, pixels, WAVE_SKIN_CHOICE_TYPE_DROPDOWN_ITEM_SELECTED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHOICE, PWS_STATEFLAG_FOCUSED, PWS_SKIN_CHOICE_ID_LIST_ITEM, skins, pixels, WAVE_SKIN_CHOICE_TYPE_DROPDOWN_ITEM_CARET);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHOICE, PWS_STATEFLAG_SELECTED | PWS_STATEFLAG_FOCUSED, PWS_SKIN_CHOICE_ID_LIST_ITEM, skins, pixels, WAVE_SKIN_CHOICE_TYPE_DROPDOWN_ITEM_SELECTED_CARET);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHOICE, PWS_STATEFLAG_DISABLED, PWS_SKIN_CHOICE_ID_LIST_ITEM, skins, pixels, WAVE_SKIN_CHOICE_TYPE_DROPDOWN_ITEM_DISABLED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHOICE, PWS_STATEFLAG_SELECTED | PWS_STATEFLAG_DISABLED, PWS_SKIN_CHOICE_ID_LIST_ITEM, skins, pixels, WAVE_SKIN_CHOICE_TYPE_DROPDOWN_ITEM_SELECTED_DISABLED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHOICE, PWS_STATEFLAG_FOCUSED | PWS_STATEFLAG_DISABLED, PWS_SKIN_CHOICE_ID_LIST_ITEM, skins, pixels, WAVE_SKIN_CHOICE_TYPE_DROPDOWN_ITEM_CARET_DISABLED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHOICE, PWS_STATEFLAG_SELECTED | PWS_STATEFLAG_FOCUSED | PWS_STATEFLAG_DISABLED, PWS_SKIN_CHOICE_ID_LIST_ITEM, skins, pixels, WAVE_SKIN_CHOICE_TYPE_DROPDOWN_ITEM_SELECTED_CARET_DISABLED);

	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHOICE, PWS_STATEFLAG_NORMAL, PWS_SKIN_CHOICE_ID_BOX_BACKGROUND, skins, pixels, WAVE_SKIN_CHOICE_TYPE_CHOICE_BACKGROUND_NORMAL);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHOICE, PWS_STATEFLAG_FOCUSED, PWS_SKIN_CHOICE_ID_BOX_BACKGROUND, skins, pixels, WAVE_SKIN_CHOICE_TYPE_CHOICE_BACKGROUND_FOCUSED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHOICE, PWS_STATEFLAG_HIT, PWS_SKIN_CHOICE_ID_BOX_BACKGROUND, skins, pixels, WAVE_SKIN_CHOICE_TYPE_CHOICE_BACKGROUND_HIT);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHOICE, PWS_STATEFLAG_DISABLED, PWS_SKIN_CHOICE_ID_BOX_BACKGROUND, skins, pixels, WAVE_SKIN_CHOICE_TYPE_CHOICE_BACKGROUND_DISABLED);

	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHOICE, PWS_STATEFLAG_NORMAL, PWS_SKIN_CHOICE_ID_BOX_SURFACE, skins, pixels, WAVE_SKIN_CHOICE_TYPE_CHOICE_SURFACE_NORMAL);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHOICE, PWS_STATEFLAG_FOCUSED, PWS_SKIN_CHOICE_ID_BOX_SURFACE, skins, pixels, WAVE_SKIN_CHOICE_TYPE_CHOICE_SURFACE_FOCUSED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHOICE, PWS_STATEFLAG_FOCUSED | PWS_STATEFLAG_SELECTED, PWS_SKIN_CHOICE_ID_BOX_SURFACE, skins, pixels, WAVE_SKIN_CHOICE_TYPE_CHOICE_SURFACE_FOCUSED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHOICE, PWS_STATEFLAG_DISABLED, PWS_SKIN_CHOICE_ID_BOX_SURFACE, skins, pixels, WAVE_SKIN_CHOICE_TYPE_CHOICE_SURFACE_NORMAL);

	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHOICE, PWS_STATEFLAG_NORMAL, PWS_SKIN_CHOICE_ID_BUTTON, skins, pixels, WAVE_SKIN_CHOICE_TYPE_CHOICE_BUTTON_NORMAL);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHOICE, PWS_STATEFLAG_FOCUSED, PWS_SKIN_CHOICE_ID_BUTTON, skins, pixels, WAVE_SKIN_CHOICE_TYPE_CHOICE_BUTTON_FOCUSED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHOICE, PWS_STATEFLAG_HIT, PWS_SKIN_CHOICE_ID_BUTTON, skins, pixels, WAVE_SKIN_CHOICE_TYPE_CHOICE_BUTTON_HIT);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_CHOICE, PWS_STATEFLAG_DISABLED, PWS_SKIN_CHOICE_ID_BUTTON, skins, pixels, WAVE_SKIN_CHOICE_TYPE_CHOICE_BUTTON_DISABLED);

	return slim_true;
}

static slim_bool
TPWSGlobalContext_ApplyWAVETextBoxSkin(TPWSGlobalContext *self, TResourceChain *in_resource, TWWWPixelMapFactory *in_factory, TWAVESkinPixelMapHolder *in_holder)
{
	TSkinPart skins[WAVE_SKIN_TEXTBOX_TYPES];
	TWAVEStyle style;
	TPLStyle plstyle;
	TWWWPixelMap *pixels;
	slim_int style_size, skin_size;
	slim_int pixels_size;

	if (!TPLGlobal_PrepareSkinMode((TPLGlobal *)self, PLATE_CLASSID_TEXT, PWS_SKIN_TEXT_IDS)) {
		return slim_false;
	}
	pixels = TWAVESkinPixelMapHolder_PixelMaps(in_holder, WAVE_SKIN_TEXTBOX, &pixels_size);
	SLIM_ASSERT(pixels != slim_nil);
	SLIM_ASSERT(pixels_size >= WAVE_SKIN_TEXTBOX_TYPES);
	if (!TResourceChain_GetWAVEUIInfo(in_resource, in_factory, WAVE_SKIN_TEXTBOX, WAVE_SKIN_TEXTBOX_TYPES, &style, skins, pixels, &style_size, &skin_size)) {
		return slim_false;
	}
	SLIM_ASSERT(style_size == sizeof(TTextBoxCompoStyle));

	TTextBoxCompoStyle_Convert(&style.fTextBoxCompo, &plstyle);
	TPWSGlobalContext_SelectDefaultStyle(self, WAVE_SKIN_TEXTBOX, &plstyle);

	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_TEXT, PWS_STATEFLAG_NORMAL, PWS_SKIN_TEXT_ID_NORMAL, skins, pixels, WAVE_SKIN_TEXTBOX_TYPE_NORMAL);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_TEXT, PWS_STATEFLAG_FOCUSED, PWS_SKIN_TEXT_ID_NORMAL, skins, pixels, WAVE_SKIN_TEXTBOX_TYPE_FOCUSED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_TEXT, PWS_STATEFLAG_HIT, PWS_SKIN_TEXT_ID_NORMAL, skins, pixels, WAVE_SKIN_TEXTBOX_TYPE_HIT);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_TEXT, PWS_STATEFLAG_DISABLED, PWS_SKIN_TEXT_ID_NORMAL, skins, pixels, WAVE_SKIN_TEXTBOX_TYPE_DISABLED);

	return slim_true;
}

static slim_bool
TPWSGlobalContext_ApplyWAVEScrollBarSkin(TPWSGlobalContext *self, TResourceChain *in_resource, TWWWPixelMapFactory *in_factory, TWAVESkinPixelMapHolder *in_holder)
{
	TSkinPart skins[WAVE_SKIN_SCROLLBAR_TYPES];
	TWAVEStyle style;
	TPLStyle plstyle;
	TWWWPixelMap *pixels;
	slim_int style_size, skin_size;
	slim_int pixels_size;

	if (!TPLGlobal_PrepareSkinMode((TPLGlobal *)self, PLATE_CLASSID_SCROLLBAR, PWS_SKIN_SCROLLBAR_IDS)) {
		return slim_false;
	}
	pixels = TWAVESkinPixelMapHolder_PixelMaps(in_holder, WAVE_SKIN_SCROLLBAR, &pixels_size);
	SLIM_ASSERT(pixels != slim_nil);
	SLIM_ASSERT(pixels_size >= WAVE_SKIN_SCROLLBAR_TYPES);
	if (!TResourceChain_GetWAVEUIInfo(in_resource, in_factory, WAVE_SKIN_SCROLLBAR, WAVE_SKIN_SCROLLBAR_TYPES, &style, skins, pixels, &style_size, &skin_size)) {
		return slim_false;
	}
	SLIM_ASSERT(style_size == sizeof(TScrollBarStyle));

	TScrollBarStyle_Convert(&style.fScrollBar, &plstyle);
	TPWSGlobalContext_SelectDefaultStyle(self, WAVE_SKIN_SCROLLBAR, &plstyle);

	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_SCROLLBAR, PWS_STATEFLAG_NORMAL, PWS_SKIN_SCROLLBAR_ID_V_BACK, skins, pixels, WAVE_SKIN_SCROLLBAR_TYPE_V_BACKGROUND);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_SCROLLBAR, PWS_STATEFLAG_NORMAL, PWS_SKIN_SCROLLBAR_ID_V_BAR, skins, pixels, WAVE_SKIN_SCROLLBAR_TYPE_V_KNOB);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_SCROLLBAR, PWS_STATEFLAG_NORMAL, PWS_SKIN_SCROLLBAR_ID_V_UP, skins, pixels, WAVE_SKIN_SCROLLBAR_TYPE_V_BUTTON_UP_NORMAL);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_SCROLLBAR, PWS_STATEFLAG_FOCUSED, PWS_SKIN_SCROLLBAR_ID_V_UP, skins, pixels, WAVE_SKIN_SCROLLBAR_TYPE_V_BUTTON_UP_FOCUSED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_SCROLLBAR, PWS_STATEFLAG_HIT, PWS_SKIN_SCROLLBAR_ID_V_UP, skins, pixels, WAVE_SKIN_SCROLLBAR_TYPE_V_BUTTON_UP_HIT);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_SCROLLBAR, PWS_STATEFLAG_DISABLED, PWS_SKIN_SCROLLBAR_ID_V_UP, skins, pixels, WAVE_SKIN_SCROLLBAR_TYPE_V_BUTTON_UP_DISABLED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_SCROLLBAR, PWS_STATEFLAG_NORMAL, PWS_SKIN_SCROLLBAR_ID_V_DOWN, skins, pixels, WAVE_SKIN_SCROLLBAR_TYPE_V_BUTTON_DOWN_NORMAL);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_SCROLLBAR, PWS_STATEFLAG_FOCUSED, PWS_SKIN_SCROLLBAR_ID_V_DOWN, skins, pixels, WAVE_SKIN_SCROLLBAR_TYPE_V_BUTTON_DOWN_FOCUSED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_SCROLLBAR, PWS_STATEFLAG_HIT, PWS_SKIN_SCROLLBAR_ID_V_DOWN, skins, pixels, WAVE_SKIN_SCROLLBAR_TYPE_V_BUTTON_DOWN_HIT);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_SCROLLBAR, PWS_STATEFLAG_DISABLED, PWS_SKIN_SCROLLBAR_ID_V_DOWN, skins, pixels, WAVE_SKIN_SCROLLBAR_TYPE_V_BUTTON_DOWN_DISABLED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_SCROLLBAR, PWS_STATEFLAG_NORMAL, PWS_SKIN_SCROLLBAR_ID_H_BACK, skins, pixels, WAVE_SKIN_SCROLLBAR_TYPE_H_BACKGROUND);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_SCROLLBAR, PWS_STATEFLAG_NORMAL, PWS_SKIN_SCROLLBAR_ID_H_BAR, skins, pixels, WAVE_SKIN_SCROLLBAR_TYPE_H_KNOB);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_SCROLLBAR, PWS_STATEFLAG_NORMAL, PWS_SKIN_SCROLLBAR_ID_H_LEFT, skins, pixels, WAVE_SKIN_SCROLLBAR_TYPE_H_BUTTON_LEFT_NORMAL);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_SCROLLBAR, PWS_STATEFLAG_FOCUSED, PWS_SKIN_SCROLLBAR_ID_H_LEFT, skins, pixels, WAVE_SKIN_SCROLLBAR_TYPE_H_BUTTON_LEFT_FOCUSED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_SCROLLBAR, PWS_STATEFLAG_HIT, PWS_SKIN_SCROLLBAR_ID_H_LEFT, skins, pixels, WAVE_SKIN_SCROLLBAR_TYPE_H_BUTTON_LEFT_HIT);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_SCROLLBAR, PWS_STATEFLAG_DISABLED, PWS_SKIN_SCROLLBAR_ID_H_LEFT, skins, pixels, WAVE_SKIN_SCROLLBAR_TYPE_H_BUTTON_LEFT_DISABLED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_SCROLLBAR, PWS_STATEFLAG_NORMAL, PWS_SKIN_SCROLLBAR_ID_H_RIGHT, skins, pixels, WAVE_SKIN_SCROLLBAR_TYPE_H_BUTTON_RIGHT_NORMAL);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_SCROLLBAR, PWS_STATEFLAG_FOCUSED, PWS_SKIN_SCROLLBAR_ID_H_RIGHT, skins, pixels, WAVE_SKIN_SCROLLBAR_TYPE_H_BUTTON_RIGHT_FOCUSED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_SCROLLBAR, PWS_STATEFLAG_HIT, PWS_SKIN_SCROLLBAR_ID_H_RIGHT, skins, pixels, WAVE_SKIN_SCROLLBAR_TYPE_H_BUTTON_RIGHT_HIT);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_SCROLLBAR, PWS_STATEFLAG_DISABLED, PWS_SKIN_SCROLLBAR_ID_H_RIGHT, skins, pixels, WAVE_SKIN_SCROLLBAR_TYPE_H_BUTTON_RIGHT_DISABLED);
	TPWSGlobalContext_SetWaveSkinPixelMap(self, PLATE_CLASSID_SCROLLBAR, PWS_STATEFLAG_NORMAL, PWS_SKIN_SCROLLBAR_ID_CROSSAREA, skins, pixels, WAVE_SKIN_SCROLLBAR_TYPE_CROSSAREA);

	return slim_true;
}

static TResourceChain*
TWAVESkinInfo_PrepareResourceChain(TWAVESkinInfo *self)
{
	slim_handle skin;

	SLIM_ASSERT(self->fSkin == slim_nil);
	if (self->fAddr == 0 || self->fSize <= 0) {
		return slim_nil; /* to avoid crash in waveResourceInitialize() */
	}
	skin = waveResourceInitialize(self->fSize, self->fAddr);
	if (skin == slim_nil) {
		return slim_nil;
	}
	TResourceChain_Initialize(&self->fChain);
	TResourceChain_Link(&self->fChain, skin);
	self->fSkin = skin;

	return &self->fChain;
}

static void
TWAVESkinInfo_TidyResourceChain(TWAVESkinInfo *self)
{
	if (self->fSkin != slim_nil) {
		TResourceChain_Unlink(&self->fChain, self->fSkin);
		TResourceChain_Finalize(&self->fChain);
		waveResourceFinalize(self->fSkin);
		self->fSkin = slim_nil;
	}
}

static slim_bool
TWAVESkinInfo_Initialize(TWAVESkinInfo *self)
{
	slim_memset(self, 0, sizeof(TWAVESkinInfo));
	return slim_true;
}

static void
TWAVESkinInfo_Finalize(TWAVESkinInfo *self)
{
	TWAVESkinInfo_TidyResourceChain(self);
	SLIM_ASSERT(self->fSkin == slim_nil);
}

static slim_bool
TWAVESkinInfo_SetSkinData(TWAVESkinInfo *self, SLIM_ROM slim_byte *in_skin, slim_int in_skin_size)
{
	SLIM_ASSERT(self->fSkin == slim_nil);

	/* here, in_skin and in_skin_size are assumed to be ROM info */
	self->fAddr = (slim_byte *)in_skin;
	self->fSize = in_skin_size;
	return slim_true;
}

static slim_bool TPWSGlobalContext_ApplyWAVESkinData(TPWSGlobalContext *self,
													 TWAVESkinInfo *in_info,
													 TWWWPixelMapFactory *in_factory,
													 TWAVESkinPixelMapHolder *in_holder)
{
	TResourceChain *chain;
	slim_int id;
	slim_bool result;

	chain = TWAVESkinInfo_PrepareResourceChain(in_info);
	if (chain == slim_nil) {
		return slim_false; /* use default Plate skin */
	}

	result = slim_true;
	for (id = -1; /* nop */; /* nop */) {
		id = TResourceChain_EnumItems(chain, WAVE_RESOURCE_TYPE_STYLE, id);
		if (id < 0) {
			break;
		}

		switch (id) {
		case WAVE_SKIN_PUSH:
			result = TPWSGlobalContext_ApplyWAVEPushSkin(self, chain, in_factory, in_holder);
			break;
		case WAVE_SKIN_CHECKBOX:
			result = TPWSGlobalContext_ApplyWAVECheckBoxSkin(self, chain, in_factory, in_holder);
			break;
		case WAVE_SKIN_RADIO:
			result = TPWSGlobalContext_ApplyWAVERadioSkin(self, chain, in_factory, in_holder);
			break;
		case WAVE_SKIN_LIST:
			result = TPWSGlobalContext_ApplyWAVEListSkin(self, chain, in_factory, in_holder);
			break;
		case WAVE_SKIN_CHOICE:
			result = TPWSGlobalContext_ApplyWAVEChoiceSkin(self, chain, in_factory, in_holder);
			break;
		case WAVE_SKIN_TEXTBOX:
			result = TPWSGlobalContext_ApplyWAVETextBoxSkin(self, chain, in_factory, in_holder);
			break;
		case WAVE_SKIN_SCROLLBAR:
			result = TPWSGlobalContext_ApplyWAVEScrollBarSkin(self, chain, in_factory, in_holder);
			break;
		default:
			/* skip */
			break;
		}
		if (!result) {
			SLIM_DP(("Failed to apply Skin (type:%d)", id));
			break;
		}
	}
	TWAVESkinInfo_TidyResourceChain(in_info);

	return result;
}

sEBLSkinConverter * EBL_skinConverter_New(TWWWPixelMapClassPool *in_pool,
											   slim_int in_pixelmap_type,
											   slim_int in_pixelmap_typeA)
{
	sEBLSkinConverter *self;
	slim_bool init_info;
	slim_bool init_holder;
	slim_bool init_factory;

	self = slim_nil;
	init_info = slim_false;
	init_holder = slim_false;
	init_factory = slim_false;

	self = (sEBLSkinConverter *)slim_memory_alloc(sizeof(sEBLSkinConverter));
	if (self == slim_nil) {
		goto error_exit;
	}
	init_info = TWAVESkinInfo_Initialize(&self->fSkinInfo);
	if (!init_info) {
		goto error_exit;
	}
	init_holder = TWAVESkinPixelMapHolder_Initialize(&self->fPixelMapHolder);
	if (!init_holder) {
		goto error_exit;
	}
	init_factory = TWWWPixelMapFactory_Initialize(&self->fPixelMapFactory, in_pool, in_pixelmap_type, in_pixelmap_typeA);
	if (!init_factory) {
		goto error_exit;
	}

	return self;

error_exit:
	SLIM_DP(("EBL_skinConverter_New(): Failed."));
	if (init_factory) {
		TWWWPixelMapFactory_Finalize(&self->fPixelMapFactory);
	}
	if (init_holder) {
		TWAVESkinPixelMapHolder_Finalize(&self->fPixelMapHolder);
	}
	if (init_info) {
		TWAVESkinInfo_Finalize(&self->fSkinInfo);
	}
	if (self) {
		slim_memory_free(self);
	}
	return slim_nil;
}

void EBL_skinConverter_Delete(sEBLSkinConverter *self)
{
	TWWWPixelMapFactory_Finalize(&self->fPixelMapFactory);
	TWAVESkinPixelMapHolder_Finalize(&self->fPixelMapHolder);
	TWAVESkinInfo_Finalize(&self->fSkinInfo);
	slim_memory_free(self);
}

slim_bool EBL_skinConverter_SetSkinData(sEBLSkinConverter *self,
											 const slim_byte *in_skin,
											 slim_int in_skin_size)
{
	slim_bool ret;

	ret = TWAVESkinInfo_SetSkinData(&self->fSkinInfo, in_skin, in_skin_size);
	return ret;
}

slim_bool EBL_skinConverter_ApplyToPlate(sEBLSkinConverter *self,
											  TPWSGlobalContext *in_pwsctx)
{
	slim_bool result = slim_false;
	TPLClass *cls = slim_nil;

	result = TPWSGlobalContext_ApplyWAVESkinData(in_pwsctx, &self->fSkinInfo, &self->fPixelMapFactory, &self->fPixelMapHolder);
	if (!result) {
		return slim_false;
	}

	/* use default cursor */
	cls = TPLGlobal_Class_GetById((TPLGlobal *)in_pwsctx, PLATE_CLASSID_CURSOR);
#ifndef STB_PATCHES_160
	result = TPLGlobal_Class_SetDefaultSkin((TPLGlobal *)in_pwsctx, cls);
#else
	result = TPWSGlobalContext_SetDefaultSkin(in_pwsctx);
#endif /* STB_PATCHES_160 */
	if (!result) {
		return slim_false;
	}
	TPLGlobal_Class_SetDrawType((TPLGlobal *)in_pwsctx, cls, PWS_CONTROL_DRAWTYPE_SKIN);

	return slim_true;
}

#endif /* SLIM_CONFIG_USE_COVERITY_CONFIG */
