/*
	style.h
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_STYLE_H_PRIVATE
#define SLIM_WWW_STYLE_H_PRIVATE

#include <slim/private/token/htel.h>
#include <slim/private/token/cssp.h>

SLIM_BEGIN_C_LINKAGE

/*       */
/* style */
/*       */

#define SLIM_STYLEINFO_TOBEINHERITED		0x01	/* the tuple is to be inherited implicitly */
#define SLIM_STYLEINFO_NONTRIVIAL_INITVAL	0x02	/* initial value is nontrivial (depends on other properties) */
#define SLIM_STYLEINFO_NEED_REFORMAT		0x04
#define SLIM_STYLEINFO_NEED_REPAGEMAKE		0x08
#define SLIM_STYLEINFO_NONTRIVIAL_EFFECT	0x10
#define SLIM_STYLEINFO_DIMENSION			0x20
#define SLIM_STYLEINFO_OUTLINE				0x40

#define SLIM_STYLE_TEXTDECOR_NONE				0x00000000
#define SLIM_STYLE_TEXTDECOR_UNDERLINE			0x00000001
#define SLIM_STYLE_TEXTDECOR_OVERLINE			0x00000002
#define SLIM_STYLE_TEXTDECOR_LINETHROUGH		0x00000004
#define SLIM_STYLE_TEXTDECOR_BLINK				0x00000008
#define SLIM_STYLE_TEXTDECOR_FOCUSED			0x00000010
#define SLIM_STYLE_TEXTDECOR_BLINKSTOP			0x00000020
#define SLIM_STYLE_TEXTDECOR_IMAGE_FOCUSED		0x00000040


#define SLIM_STYLE_ISFONTPROPERTY(n) (SLIM_STYLE_NAME_FONT_SIZE<=(n)&&(n)<=SLIM_STYLE_NAME_FONT_HEIGHT)
	/* be careful, very fragile */
#define SLIM_STYLE_ISMARGIN(n) (SLIM_STYLE_NAME_MARGIN_TOP<=(n)&&(n)<=SLIM_STYLE_NAME_MARGIN_LEFT)
#define SLIM_STYLE_ISBORDERWIDTH(n) (SLIM_STYLE_NAME_BORDER_TOP_WIDTH<=(n)&&(n)<=SLIM_STYLE_NAME_BORDER_LEFT_WIDTH)
#define SLIM_STYLE_ISBORDERSTYLE(n) (SLIM_STYLE_NAME_BORDER_TOP_STYLE<=(n)&&(n)<=SLIM_STYLE_NAME_BORDER_LEFT_STYLE)
#define SLIM_STYLE_ISPADDING(n) (SLIM_STYLE_NAME_PADDING_TOP<=(n)&&(n)<=SLIM_STYLE_NAME_PADDING_LEFT)

#define SLIM_STYLE_UNIT_PX			0x00
#define SLIM_STYLE_UNIT_EM			0x01
#define SLIM_STYLE_UNIT_EX			0x02
#define SLIM_STYLE_UNIT_PT			0x03
#define SLIM_STYLE_UNIT_PERCENT		0x04
#define SLIM_STYLE_UNIT_NONE		0x05
#define SLIM_STYLE_UNITMASK			0x07
#define SLIM_STYLE_COLOR_NONE		0x00
#define SLIM_STYLE_COLOR_HTML		0x01
#define SLIM_STYLE_COLOR_SYSTEM		0x02
#define SLIM_STYLE_COLOR_HEX		0x03
#define SLIM_STYLE_COLOR_SMALLHEX	0x04
#define SLIM_STYLE_COLOR_RGB		0x05
#define SLIM_STYLE_COLORMASK		0x07
#define SLIM_STYLE_SCALARPAIR_FLOAT 0x08    /* Used for scalar pair */
#define SLIM_STYLE_CLIPRECT_FLOAT   0x08    /* Used for clip rect */
#define SLIM_STYLE_CLIPRECT_AUTO    0x10    /* Used for clip rect */
#define SLIM_STYLE_READONLY			0x08	/* overwriting the tuple is not permitted */
#define SLIM_STYLE_INHERITED		0x10
#define SLIM_STYLE_TYPE_ANON		0x00
#define SLIM_STYLE_TYPE_DEFAULT		0x20
#define SLIM_STYLE_TYPE_USER		0x40
#define SLIM_STYLE_TYPE_MLATTR		0x60
#define SLIM_STYLE_TYPE_AUTHOR		0x80
#define SLIM_STYLE_TYPE_STYLEATTR	0xA0
#define SLIM_STYLE_TYPE_BROWSER		0xC0
#define SLIM_STYLE_TYPE_REPLACEINIT 0xE0
#define SLIM_STYLE_TYPEMASK			0xE0

#define SLIM_STYLE_FONTSPECIFIED			0x00000001

#define SLIM_STYLE_FLAG_BORDERCOLOR_SPECIAL (1<<0) 

#define SLIM_STYLE_OPACITY_OPAQUE		SLIM_DECIMAL_FIXED_POINT(1, 1)
#define SLIM_STYLE_OPACITY_TRANSPARENT	SLIM_DECIMAL_FIXED_POINT(0, 1)

#ifdef SLIM_CONFIG_POINTER_MEMNODE
#define TElementStyleVarBag_Initialize(varbag)			TPtrVarBag_Initialize(varbag)
#define TElementStyleVarBag_Finalize(varbag)			TPtrVarBag_Finalize(varbag)
#define TElementStyleVarBag_NewItem(varbag, size)		TPtrVarBag_NewItem(varbag, size)
#define TElementStyleVarBag_Remove(varbag, pix)			TPtrVarBag_Remove(varbag, pix)
#define TElementStyleVarBag_LockItem(varbag, pix)		TPtrVarBag_LockItem(varbag, pix)
#define TElementStyleVarBag_UnlockItem(varbag, pix)		TPtrVarBag_UnlockItem(varbag, pix)
#define TElementStyleVarBag_LocateItem(varbag, pix)		TPtrVarBag_LocateItem(varbag, pix)
#define TElementStyleVarBag_UnlocateItem(varbag, pix)	TPtrVarBag_UnlocateItem(varbag, pix)
#define TElementStyleVarBag_DebugOutStatistics(varbag, flag)	TPtrVarBag_DebugOutStatistics(varbag, flag)
#else
#define TElementStyleVarBag_Initialize(varbag)			TVarBag_Initialize(varbag)
#define TElementStyleVarBag_Finalize(varbag)			TVarBag_Finalize(varbag)
#define TElementStyleVarBag_NewItem(varbag, size)		TVarBag_NewItem(varbag, size)
#define TElementStyleVarBag_Remove(varbag, pix)			TVarBag_Remove(varbag, pix)
#define TElementStyleVarBag_LockItem(varbag, pix)		TVarBag_LockItem(varbag, pix)
#define TElementStyleVarBag_UnlockItem(varbag, pix)		TVarBag_UnlockItem(varbag, pix)
#define TElementStyleVarBag_LocateItem(varbag, pix)		TVarBag_LocateItem(varbag, pix)
#define TElementStyleVarBag_UnlocateItem(varbag, pix)	TVarBag_UnlocateItem(varbag, pix)
#define TElementStyleVarBag_DebugOutStatistics(varbag, flag)	TVarBag_DebugOutStatistics(varbag, flag)
#endif


#define SLIM_STYLE_TUPLENAMEHASH(name) (1 << SLIM_POSITIVE_MOD_P2(name, 32))  /* for exsistence flag */
#define SLIM_STYLE_TUPLENAMEHASH_BORDERWIDTH \
	(SLIM_STYLE_TUPLENAMEHASH(SLIM_STYLE_NAME_BORDER_TOP_WIDTH) | \
	 SLIM_STYLE_TUPLENAMEHASH(SLIM_STYLE_NAME_BORDER_RIGHT_WIDTH) | \
	 SLIM_STYLE_TUPLENAMEHASH(SLIM_STYLE_NAME_BORDER_BOTTOM_WIDTH) | \
	 SLIM_STYLE_TUPLENAMEHASH(SLIM_STYLE_NAME_BORDER_LEFT_WIDTH))
#define SLIM_STYLE_TUPLENAMEHASH_BORDERSTYLE \
	(SLIM_STYLE_TUPLENAMEHASH(SLIM_STYLE_NAME_BORDER_TOP_STYLE) | \
	 SLIM_STYLE_TUPLENAMEHASH(SLIM_STYLE_NAME_BORDER_RIGHT_STYLE) | \
	 SLIM_STYLE_TUPLENAMEHASH(SLIM_STYLE_NAME_BORDER_BOTTOM_STYLE) | \
	 SLIM_STYLE_TUPLENAMEHASH(SLIM_STYLE_NAME_BORDER_LEFT_STYLE))
#define TElementStyleTuple_Size(self)	(SLIM_OFFSETOF(TElementStyleTuple, fTuple) + (self)->fLen)

extern SLIM_ROM slim_int cSlim_Style_TupleSizeTable[];

#define ElementStyle_Init_SetStyleType(init, type) ((init)->fStyleType = type)
#define ElementStyle_Init_StyleType(init) ((init)->fStyleType)
#define ElementStyle_Init_SetPseudo(init, pseudo)	((init)->fPseudo = (pseudo))
#define ElementStyle_Init_Pseudo(init)	((init)->fPseudo)
#define ElementStyle_Init_AddInteger(init, name, flag, value) \
	(ElementStyle_Init_AddEnumOrInteger((init), (name), (flag), SLIM_STYLE_ENUM_ANON, (value)))
#define ElementStyle_Init_AddFloat(init, name, flag, value) \
	(ElementStyle_Init_AddEnumOrFloat((init), (name), (flag), SLIM_STYLE_ENUM_ANON, (value)))
#define ElementStyle_Init_SetBitFlag(init, name, flag, val) \
	(ElementStyle_Init_SetClearBitFlag((init),(name),(flag),(val),slim_true))
#define ElementStyle_Init_ClearBitFlag(init, name, flag, val) \
	(ElementStyle_Init_SetClearBitFlag((init),(name),(flag),(val),slim_false))
#define ElementStyle_Init_AddPix(init, name, flag, value) \
	(ElementStyle_Init_AddEnumOrPix((init), (name), (flag), SLIM_STYLE_ENUM_ANON, (value)))
#define ElementStyle_Init_AddColor(init, name, flag, value) \
	(ElementStyle_Init_AddEnumOrColor((init), (name), (flag), SLIM_STYLE_ENUM_ANON, (value)))
#define ElementStyle_Init_AddString(init, name, flag, value) \
	(ElementStyle_Init_AddEnumOrString((init), (name), (flag), SLIM_STYLE_ENUM_ANON, (value)))
#define ElementStyle_Init_AddURL(init, name, flag, value) \
	(ElementStyle_Init_AddEnumOrURL((init), (name), (flag), SLIM_STYLE_ENUM_ANON, (value)))
#define ElementStyle_Init_AddScalarPair(init, name, flag, x, y, fx, fy) \
	(ElementStyle_Init_AddEnumOrScalarPair((init), (name), (flag), SLIM_STYLE_ENUM_ANON, (x), (y), (fx), (fy)))
#define ElementStyle_Init_AddIntegerPair(init, name, flag, x, y, ux, uy) \
	(ElementStyle_Init_AddEnumOrScalarPair((init), (name), (flag), SLIM_STYLE_ENUM_ANON, (slim_opaque)(x), (slim_opaque)(y), (ux), (uy)))
#define ElementStyle_Init_AddFloatPair(init, name, flag, x, y, ux, uy) \
	(ElementStyle_Init_AddEnumOrScalarPair((init), (name), (flag), SLIM_STYLE_ENUM_ANON, (slim_opaque)(x), (slim_opaque)(y), (ux) | SLIM_STYLE_SCALARPAIR_FLOAT, (uy) | SLIM_STYLE_SCALARPAIR_FLOAT))
#define ElementStyle_Init_AddClipRectInteger(init, name, flag, v, u, a) \
	(ElementStyle_Init_AddEnumOrClipRectInteger((init), (name), (flag), SLIM_STYLE_ENUM_ANON, (v), (u), (a)))
#define ElementStyle_Init_AddClipRectFloat(init, name, flag, v, u, a) \
	(ElementStyle_Init_AddEnumOrClipRectFloat((init), (name), (flag), SLIM_STYLE_ENUM_ANON, (v), (u), (a)))

/* accessor */
#ifdef SLIM_CONFIG_MEMORY_DEBUG
#else
#define TElementStyleReader_Unlocate(in_reader)	{\
	if ((in_reader)->fStyleTuple) \
		TElementStyleVarBag_UnlocateItem(&(in_reader)->fClass->fVarBag, (in_reader)->fStyle->fPix); \
}
#endif

#define TElementStyleReader_SetPageFont(in_reader, in_page_font) {(in_reader)->fPageFont = (in_page_font);}

#define TElementStyleReader_PageFont(in_reader) ((in_reader)->fPageFont)

#ifdef SLIM_CONFIG_DEBUG
extern SLIM_ROM char * SLIM_ROM cSlim_Style_DebugStringOfName[SLIM_STYLE_NAMES + 1];
extern SLIM_ROM char * SLIM_ROM cSlim_Style_DebugStringOfEnum[SLIM_STYLE_ENUMS + 2];
#define ElementStyle_DebugTupleName(id) (cSlim_Style_DebugStringOfName[(id)])
#define TStyleTuple_DebugName(self) (cSlim_Style_DebugStringOfName[((TStyleTuple_Object *)(self))->fName])
#define ElementStyle_DebugDebugTupleEnum(id) (cSlim_Style_DebugStringOfEnum[(id)])
#define TStyleTuple_DebugEnum(self) (cSlim_Style_DebugStringOfEnum[((TStyleTuple_Object *)(self))->fEnum])
#endif


SLIM_END_C_LINKAGE

#endif
