/*
	slim_editor_style.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

struct TEditorPositionInfo_ {
	TStyleTuple_Scalar fMargin[2];
	TStyleTuple_Scalar fContentSize;
	TStyleTuple_Scalar fFirst;
	TStyleTuple_Scalar fLast;
	slim_bool fDelayedFormat;
};
typedef struct TEditorPositionInfo_ TEditorPositionInfo;

/* style ex */
SLIM_ROM TEditorStyle_BlockEx cSlim_Editor_DefBlockStyleEx = {
	{ 0, 0, 0, SLIM_EDITOR_STYLE_EX_BLOCK },				/* fBase */
	{ 0, 0, 0, 0 },											/* fBorderWidth[] */
	{ 0, 0, 0, 0 },											/* fPadding[] */
	SLIM_STYLE_ENUM_NONE,									/* fClear */
	SLIM_STYLE_ENUM_LEFT,									/* fTextAlign */
	0,														/* fTextIndent */
	-1, -1,													/* fHeight, fOriginHeight */
	SLIM_INT_MAX, 0,										/* fMaxWidth, fMinWidth */
	SLIM_INT_MAX, 0,										/* fMaxHeight, fMinHeight */
	0, 0,													/* fRelX, fRelY */
};

SLIM_ROM TEditorStyle_BlockDisplayEx cSlim_Editor_DefBlockDisplayStyleEx = {
	{ 0, 0, 0, SLIM_EDITOR_STYLE_EX_BLOCK_DISPLAY },		/* fBase */
	SLIM_STYLE_ENUM_SCROLL,									/* fBackgroundAttachment */
	slim_pix_nil,											/* fBackgroundImage */
	{ 0, 0 },												/* fBackgroundPosition[] */
	{ SLIM_STYLE_UNIT_PERCENT, SLIM_STYLE_UNIT_PERCENT },	/* fBackgroundPositionUnit[] */
	SLIM_STYLE_ENUM_REPEAT,									/* fBackgroundRepeat */
	SLIM_COLOR_TRANSPARENT,									/* fBackgroundColor */
	{ SLIM_COLOR_BLACK, SLIM_COLOR_BLACK, SLIM_COLOR_BLACK, SLIM_COLOR_BLACK },
															/* fBorderColor[] */
	{ SLIM_STYLE_ENUM_NONE, SLIM_STYLE_ENUM_NONE, SLIM_STYLE_ENUM_NONE, SLIM_STYLE_ENUM_NONE },
															/* fBorderStyle[] */
	{ 0, 0, 0, 0 },											/* fClip */
	SLIM_STYLE_ENUM_VISIBLE,								/* fVisibility */
	SLIM_COLOR_BLACK,										/* fOutlineColor */
	SLIM_STYLE_ENUM_NONE,									/* fOutlineStyle */
	0, 0,													/* fOutlineWidth, fOutlineOffset */
};

SLIM_ROM TEditorStyle_InlineEx cSlim_Editor_DefInlineStyleEx = {
	{ 0, 0, 0, SLIM_EDITOR_STYLE_EX_INLINE },				/* fBase */
	slim_nil, 0, slim_pix_nil, 0, 0, 0,						/* fAWSFont, fLineHeight, fPageFont, fAscent, fDescent, fV */
	SLIM_STYLE_ENUM_BASELINE, 0,							/* fVerticalAlignEnum, fVerticalAlignPx */
	{ 0, 0, 0, 0 },											/* fMargin[] */
	{ 0, 0, 0, 0 },											/* fBorderWidth[] */
	{ 0, 0, 0, 0 },											/* fPadding[] */
	SLIM_STYLE_ENUM_NORMAL,									/* fWhiteSpace */
	0, 0,													/* fLetterSpacing, fWordSpacing */
	-1, -1,													/* fWidth, fHeight */
	0, 0,													/* fRelX, fRelY */
	SLIM_STYLE_ENUM_LTR, SLIM_STYLE_ENUM_NORMAL,			/* fDirection, fUnicodeBidi */
	SLIM_STYLE_ENUM_NONE,									/* fTextTransform */
};

SLIM_ROM TEditorStyle_InlineDisplayEx cSlim_Editor_DefInlineDisplayStyleEx = {
	{ 0, 0, 0, SLIM_EDITOR_STYLE_EX_INLINE_DISPLAY },		/* fBase */
	SLIM_STYLE_ENUM_SCROLL,									/* fBackgroundAttachment */
	slim_pix_nil,											/* fBackgroundImage */
	{ 0, 0 },												/* fBackgroundPosition[] */
	{ SLIM_STYLE_UNIT_PX, SLIM_STYLE_UNIT_PX },				/* fBackgroundPositionUnit[] */
	SLIM_STYLE_ENUM_REPEAT,									/* fBackgroundRepeat */
	SLIM_COLOR_TRANSPARENT,									/* fBackgroundColor */
	{ SLIM_COLOR_BLACK, SLIM_COLOR_BLACK, SLIM_COLOR_BLACK, SLIM_COLOR_BLACK },
															/* fBorderColor[] */
	{ SLIM_STYLE_ENUM_NONE, SLIM_STYLE_ENUM_NONE, SLIM_STYLE_ENUM_NONE, SLIM_STYLE_ENUM_NONE },
															/* fBorderStyle[] */
	SLIM_COLOR_TRANSPARENT, SLIM_COLOR_TRANSPARENT,			/* fOverlineColor, fLineThroughColor */
	SLIM_COLOR_WHITE,										/* fOpaqueBGColor */
	SLIM_STYLE_ENUM_VISIBLE,								/* fVisibility */
	SLIM_COLOR_BLACK,										/* fOutlineColor */
	SLIM_STYLE_ENUM_NONE,									/* fOutlineStyle */
	0, 0,													/* fOutlineWidth, fOutlineOffset */
};

SLIM_ROM TEditorStyle_TCellEx cSlim_Editor_DefTCellStyleEx = {
	{ 0, 0, 0, SLIM_EDITOR_STYLE_EX_TCELL }, /* fBase */
	SLIM_STYLE_ENUM_MIDDLE, /* fVerticalAlign */
	{ 0, 0, 0, 0}, /* fBorderWidth[SLIM_STYLE_EDGES] */
	{ 0, 0, 0, 0}, /* fPadding[SLIM_STYLE_EDGES] */
};

SLIM_ROM TEditorStyle_TCellDisplayEx cSlim_Editor_DefTCellDisplayStyleEx = {
	{ 0, 0, 0, SLIM_EDITOR_STYLE_EX_TCELL_DISPLAY }, /* fBase */
	SLIM_STYLE_ENUM_SCROLL,									/* fBackgroundAttachment */
	slim_pix_nil,											/* fBackgroundImage */
	{ 0, 0 },												/* fBackgroundPosition[] */
	{ SLIM_STYLE_UNIT_PX, SLIM_STYLE_UNIT_PX },				/* fBackgroundPositionUnit[] */
	SLIM_STYLE_ENUM_REPEAT,									/* fBackgroundRepeat */
	SLIM_COLOR_TRANSPARENT,									/* fBackgroundColor */
	{ SLIM_COLOR_BLACK, SLIM_COLOR_BLACK, SLIM_COLOR_BLACK, SLIM_COLOR_BLACK },
															/* fBorderColor[] */
	{ SLIM_STYLE_ENUM_NONE, SLIM_STYLE_ENUM_NONE, SLIM_STYLE_ENUM_NONE, SLIM_STYLE_ENUM_NONE },
															/* fBorderStyle[] */
	SLIM_STYLE_ENUM_VISIBLE,								/* fVisibility */
	SLIM_COLOR_BLACK,										/* fOutlineColor */
	SLIM_STYLE_ENUM_NONE,									/* fOutlineStyle */
	0, 0,													/* fOutlineWidth, fOutlineOffset */
};

SLIM_ROM slim_int cSlim_Editor_StyleExSize[SLIM_EDITOR_STYLE_EXS] = {
	sizeof(cSlim_Editor_DefBlockStyleEx),
	sizeof(cSlim_Editor_DefBlockDisplayStyleEx),
	sizeof(cSlim_Editor_DefInlineStyleEx),
	sizeof(cSlim_Editor_DefInlineDisplayStyleEx),
	sizeof(cSlim_Editor_DefTCellStyleEx),
	sizeof(cSlim_Editor_DefTCellDisplayStyleEx),
};


static void TPageEditor_AdjustEmExPxPercent(TPageEditor *self, TStyleTuple_Scalar *in_scalar, TPageFont *in_page_font);


/* hash */
static slim_opaque
EditorStyleEx_GetHashKey(void *in_located_item)
{
	return (slim_opaque)in_located_item;
}

static slim_int
EditorStyleEx_ItemHash(slim_opaque in_key_coll, slim_opaque in_item_key)
{
	return ((TEditorStyle_Ex*)in_item_key)->fHash;
}

static slim_int
EditorStyleEx_ExtHash(slim_opaque in_ext_key)
{
	return ((TEditorStyle_Ex*)in_ext_key)->fHash;
}

static slim_bool
EditorStyleEx_HashEqual(slim_opaque in_key_coll, slim_opaque in_item_key, slim_opaque in_ext_key, slim_int in_full_hash)
{
	TEditorStyle_Ex *item, *ext;
	item = (TEditorStyle_Ex*)in_item_key;
	ext = (TEditorStyle_Ex*)in_ext_key;

	return ((item->fType == ext->fType) && (item->fHash == ext->fHash) &&
			(slim_memcmp((slim_byte*)item + sizeof(TEditorStyle_Ex),
						 (slim_byte*)ext + sizeof(TEditorStyle_Ex),
						 cSlim_Editor_StyleExSize[item->fType] - sizeof(TEditorStyle_Ex)) == 0));
}

static void *
EditorStyleEx_HashLock(slim_opaque in_item_coll, slim_opaque in_item)
{
	return TEditorStyleExVarBag_LocateItem((TEditorStyleExVarBag*)in_item_coll, (slim_pix)in_item);
}

static void
EditorStyleEx_HashUnlock(slim_opaque in_item_coll, slim_opaque in_item)
{
	TEditorStyleExVarBag_UnlocateItem((TEditorStyleExVarBag*)in_item_coll, (slim_pix)in_item);
}

/* style ex API */

void
PageEditor_InitDefStyleEx(TPageEditorClass *in_class)
{
	in_class->fDefStyleEx[SLIM_EDITOR_STYLE_EX_BLOCK]			= (void *)&cSlim_Editor_DefBlockStyleEx;
	in_class->fDefStyleEx[SLIM_EDITOR_STYLE_EX_BLOCK_DISPLAY]	= (void *)&cSlim_Editor_DefBlockDisplayStyleEx;
	in_class->fDefStyleEx[SLIM_EDITOR_STYLE_EX_INLINE]			= (void *)&cSlim_Editor_DefInlineStyleEx;
	in_class->fDefStyleEx[SLIM_EDITOR_STYLE_EX_INLINE_DISPLAY]	= (void *)&cSlim_Editor_DefInlineDisplayStyleEx;
	in_class->fDefStyleEx[SLIM_EDITOR_STYLE_EX_TCELL]			= (void *)&cSlim_Editor_DefTCellStyleEx;
	in_class->fDefStyleEx[SLIM_EDITOR_STYLE_EX_TCELL_DISPLAY]	= (void *)&cSlim_Editor_DefTCellDisplayStyleEx;
}

slim_bool
TPageEditor_StyleExVarBagInitialize(TPageEditor *self)
{
	slim_bool result;
	result = TEditorStyleExVarBag_Initialize(&self->fVarBag);
	THash_Initialize(&self->fHash, SLIM_CONFIG_EDITOR_STYLE_EX_HASH_SIZE, SLIM_OFFSETOF(TEditorStyle_Ex, fHashNext),
					 (slim_opaque)&self->fVarBag, (slim_opaque)&self->fVarBag, EditorStyleEx_GetHashKey,
					 EditorStyleEx_ItemHash, EditorStyleEx_ExtHash, EditorStyleEx_HashEqual,
					 EditorStyleEx_HashLock, EditorStyleEx_HashUnlock, &self->fHashTable[0]);
	return result;
}

void
TPageEditor_StyleExVarBagFinalize(TPageEditor *self)
{
	TEditorStyleExVarBag_Finalize(&self->fVarBag);
	THash_Finalize(&self->fHash);
}

void *
TPageEditor_CopyStyleExX(TPageEditor *self, slim_pix in_pix, TEditorStyle_Ex *out_style, slim_int in_type)
{
	TEditorStyle_Ex *ex;
	if (in_pix) {
		ex = TEditorStyleExVarBag_LocateItem(&self->fVarBag, in_pix);
		slim_memcpy(out_style, ex, cSlim_Editor_StyleExSize[in_type]);
		TEditorStyleExVarBag_UnlocateItem(&self->fVarBag, in_pix);
	} else {
		/* default style */
		slim_memcpy(out_style, self->fClass->fDefStyleEx[in_type], cSlim_Editor_StyleExSize[in_type]);
	}
	return out_style;
}

void
TPageEditor_UpdateStyleExX(TPageEditor *self, slim_pix *inout_pix, TEditorStyle_Ex *in_style)
{
	slim_pix pix;
	slim_int size, full_hash;
	slim_bool remove;
	TEditorStyle_Ex *ex;
	TEditorStyleExVarBag *varbag = &self->fVarBag;
	THash *hash = &self->fHash;

	size = cSlim_Editor_StyleExSize[in_style->fType];
	if (slim_memcmp(in_style, self->fClass->fDefStyleEx[in_style->fType], size) != 0) {
		/* not default style, check varbag and share it */
		in_style->fHash = slim_ss_hash((slim_char*)in_style + sizeof(TEditorStyle_Ex), size - sizeof(TEditorStyle_Ex));
		pix = (slim_pix)THash_Find1(hash, (slim_opaque)in_style, &full_hash);
		if (pix) {
			if (pix != *inout_pix) {
				/* same style ex is found, share it */
				ex = TEditorStyleExVarBag_LocateItem(varbag, pix);
				ex->fUseCount++;
				TEditorStyleExVarBag_UnlocateItem(varbag, pix);
			remove_previous_pix:				
				/* previous style should be removed */
				if (*inout_pix) {
					ex = TEditorStyleExVarBag_LocateItem(varbag, *inout_pix);
					ex->fUseCount--;
					remove = (ex->fUseCount == 0);
					TEditorStyleExVarBag_UnlocateItem(varbag, *inout_pix);
					if (remove) {
						THash_Remove1(hash, (slim_opaque)*inout_pix);
						TEditorStyleExVarBag_Remove(varbag, *inout_pix);
					}
				}
			} else {
				/* same style before update, do nothing */
			}
			*inout_pix = pix;
			return;
		} else {
			/* this is new style ex, create and add to hash */
			pix = TEditorStyleExVarBag_NewItem(varbag, size);
			if (pix == slim_pix_nil) {
				SLIM_TRACE();
				goto remove_previous_pix;
			}
			ex = TEditorStyleExVarBag_LocateItem(varbag, pix);
			slim_memcpy(ex, in_style, size);
			ex->fUseCount = 1;
			THash_Insert1(hash, (slim_opaque)pix, ex, full_hash);
			TEditorStyleExVarBag_UnlocateItem(varbag, pix);
			goto remove_previous_pix;
		}
	} else {
		/* default style */
		*inout_pix = slim_pix_nil;
	}
}

/* API */
slim_int
PageEditor_ComputeWidth0(TElementStyleReader *self)
{
	slim_int e, n, unit;

	if (!TElementStyleReader_EnumOrInteger(self, SLIM_STYLE_NAME_WIDTH, &e, &n, &unit))
		e = SLIM_STYLE_ENUM_AUTO;
	if (e != SLIM_STYLE_ENUM_ANON)
		return -1;
	if (unit == SLIM_STYLE_UNIT_PERCENT)
		return -1;
	else
		return n;
}

void
PageEditor_ComputeEdge0(TElementStyleReader *self, slim_int *out_val, slim_int in_base)
{
	TStyleTuple_Scalar *tuple;
	slim_byte *p;

	/* default is 0 */
	out_val[0] = out_val[1] = out_val[2] = out_val[3] = 0;
	if ((self->fExistenceFlag & (SLIM_STYLE_TUPLENAMEHASH(in_base) |
								  SLIM_STYLE_TUPLENAMEHASH(in_base + SLIM_STYLE_RIGHT) |
								  SLIM_STYLE_TUPLENAMEHASH(in_base + SLIM_STYLE_BOTTOM) |
								  SLIM_STYLE_TUPLENAMEHASH(in_base + SLIM_STYLE_LEFT))) &&
		(self->fBuf != slim_nil)) {
		p = self->fBuf;
		for (;;){
			tuple = (TStyleTuple_Scalar *)p;
			if (tuple->fType == SLIM_STYLE_TUPLE_EOL)
				break;
			if ((in_base <= tuple->fName) && (tuple->fName <= in_base + SLIM_STYLE_LEFT)) {
				if ((tuple->fEnum == SLIM_STYLE_ENUM_ANON) &&
					((tuple->fFlag & SLIM_STYLE_UNITMASK) != SLIM_STYLE_UNIT_PERCENT))
					out_val[tuple->fName - in_base] = tuple->u.Integer;
			}
			p += cSlim_Style_TupleSizeTable[tuple->fType];
		}
	}
}

void
PageEditor_ComputeEdge(TElementStyleReader *self, slim_int *out_val, slim_int in_width, slim_int in_base)
{
	TStyleTuple_Scalar *tuple;
	slim_byte *p;
	slim_int n;

	/* default is 0 */
	out_val[0] = out_val[1] = out_val[2] = out_val[3] = 0;
	if ((self->fExistenceFlag & (SLIM_STYLE_TUPLENAMEHASH(in_base) |
								  SLIM_STYLE_TUPLENAMEHASH(in_base + SLIM_STYLE_RIGHT) |
								  SLIM_STYLE_TUPLENAMEHASH(in_base + SLIM_STYLE_BOTTOM) |
								  SLIM_STYLE_TUPLENAMEHASH(in_base + SLIM_STYLE_LEFT))) &&
		(self->fBuf != slim_nil)) {
		p = self->fBuf;
		for (;;){
			tuple = (TStyleTuple_Scalar *)p;
			if (tuple->fType == SLIM_STYLE_TUPLE_EOL)
				break;
			if ((in_base <= tuple->fName) && (tuple->fName <= in_base + SLIM_STYLE_LEFT)) {
				if (tuple->fEnum != SLIM_STYLE_ENUM_ANON) {
					n = 0;
				} else if ((tuple->fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT) {
					n = slim_www_adjust_coord2(in_width, SLIM_DECIMAL_FIXED_POINT_NUMER(tuple->u.Float),
						100 * SLIM_DECIMAL_FIXED_POINT_DENOM(tuple->u.Float));
				} else {
					n = tuple->u.Integer;
				}
				out_val[tuple->fName - in_base] = n;
			}
			p += cSlim_Style_TupleSizeTable[tuple->fType];
		}
	}
}

slim_int
PageEditor_ComputeTextIndent0(TElementStyleReader *self)
{
	slim_int px, unit;

	if (!TElementStyleReader_Integer(self, SLIM_STYLE_NAME_TEXT_INDENT, &px, &unit) ||
		(unit != SLIM_STYLE_UNIT_PX))
		px = 0;
	return px;
}

static void
PageEditor_AdjustFontSizeTuple(TStyleTuple_Scalar *in_tuple, slim_int in_n, slim_int in_denom)
{
	slim_decimal_fixed_point result;

	SLIM_ASSERT(in_tuple->fType == SLIM_STYLE_TUPLE_FLOAT);
	if (in_n == 0) {
		in_tuple->u.Integer = 0;
		in_tuple->fType = SLIM_STYLE_TUPLE_INTEGER;
	} else {
		result = slim_www_adjust_coord2(in_tuple->u.Float, in_n, in_denom);
		if (SLIM_DECIMAL_FIXED_POINT_FRAC(result) == 0) {
			in_tuple->u.Integer = SLIM_DECIMAL_FIXED_POINT_INT(result);
			in_tuple->fType = SLIM_STYLE_TUPLE_INTEGER;
		} else {
			in_tuple->u.Float = result;
		}
	}
	in_tuple->fFlag = (slim_byte)((in_tuple->fFlag & ~SLIM_STYLE_UNITMASK) | SLIM_STYLE_UNIT_PX);
	SLIM_ASSERT_TYPE(in_tuple->fFlag, slim_byte);
}

static void
PageEditor_AdjustFloatTuple(TStyleTuple_Scalar *in_tuple, slim_int in_n, slim_int in_denom)
{
	SLIM_ASSERT(in_tuple->fType == SLIM_STYLE_TUPLE_FLOAT);
	in_n = slim_www_adjust_coord2(in_n, SLIM_DECIMAL_FIXED_POINT_NUMER(in_tuple->u.Float),
		in_denom * SLIM_DECIMAL_FIXED_POINT_DENOM(in_tuple->u.Float));
	in_tuple->u.Integer = in_n;
	in_tuple->fFlag = (slim_byte)((in_tuple->fFlag & ~SLIM_STYLE_UNITMASK) | SLIM_STYLE_UNIT_PX);
	SLIM_ASSERT_TYPE(in_tuple->fFlag, slim_byte);
	in_tuple->fType = SLIM_STYLE_TUPLE_INTEGER;
}

#define PageEditor_AdjustPercentTuple(tuple, n)	PageEditor_AdjustFloatTuple((tuple), (n), 100)

static void
TPageEditor_AdjustStyle0(TPageEditor *self, TElementStyleReader *in_reader, TPageFont *in_page_font)
{
	TStyleTuple_Scalar *tuple;
	slim_int unit, parent_font_size, min, max, dec;
	
	tuple = TElementStyleReader_FindTuple(in_reader, SLIM_STYLE_NAME_FONT_SIZE);
	if (tuple){
		if (tuple->fEnum == SLIM_STYLE_ENUM_ANON){
			unit = tuple->fFlag & SLIM_STYLE_UNITMASK;
			switch (unit){
			case SLIM_STYLE_UNIT_EM:
				if (in_page_font->fFontMetricsInfo.fHeight >= 0) {
					PageEditor_AdjustFontSizeTuple(tuple, in_page_font->fFontMetricsInfo.fHeight, 1);
				} else if (in_page_font->fFontFlag & SLIM_PAGEFONT_FONTSIZE_USE_FLOAT) {
					PageEditor_AdjustFontSizeTuple(tuple,
						SLIM_DECIMAL_FIXED_POINT_NUMER((slim_decimal_fixed_point)in_page_font->fActualSize),
						SLIM_DECIMAL_FIXED_POINT_DENOM((slim_decimal_fixed_point)in_page_font->fActualSize));
				} else {
					PageEditor_AdjustFontSizeTuple(tuple, (slim_int)in_page_font->fActualSize, 1);
				}
				break;
			case SLIM_STYLE_UNIT_EX:
				if (in_page_font->fFontMetricsInfo.fXHeight >= 0) {
					PageEditor_AdjustFontSizeTuple(tuple, in_page_font->fFontMetricsInfo.fXHeight, 1);
				} else if (in_page_font->fFontFlag & SLIM_PAGEFONT_FONTSIZE_USE_FLOAT) {
					PageEditor_AdjustFontSizeTuple(tuple,
						SLIM_DECIMAL_FIXED_POINT_NUMER((slim_decimal_fixed_point)in_page_font->fActualSize),
						SLIM_DECIMAL_FIXED_POINT_DENOM((slim_decimal_fixed_point)in_page_font->fActualSize) * 2);
				} else {
					PageEditor_AdjustFontSizeTuple(tuple, (slim_int)in_page_font->fActualSize, 2);
				}
				break;
			case SLIM_STYLE_UNIT_PERCENT:
				if (in_page_font->fFontMetricsInfo.fHeight >= 0) {
					PageEditor_AdjustFontSizeTuple(tuple, in_page_font->fFontMetricsInfo.fHeight, 100);
				} else if (in_page_font->fFontFlag & SLIM_PAGEFONT_FONTSIZE_USE_FLOAT) {
					PageEditor_AdjustFontSizeTuple(tuple,
						SLIM_DECIMAL_FIXED_POINT_NUMER((slim_decimal_fixed_point)in_page_font->fActualSize),
						SLIM_DECIMAL_FIXED_POINT_DENOM((slim_decimal_fixed_point)in_page_font->fActualSize) * 100);
				} else {
					PageEditor_AdjustFontSizeTuple(tuple, (slim_int)in_page_font->fActualSize, 100);
				}
				break;
			case SLIM_STYLE_UNIT_PT:
				PageEditor_AdjustFloatTuple(tuple, TBrowserPane_CSSDPI(self->fPane), 72 /* 1inch = 72pt */);
				/* through */
			case SLIM_STYLE_UNIT_PX:
				if (tuple->u.Integer >= 0 && !(tuple->fFlag & SLIM_STYLE_INHERITED)){
					if (TBrowserPane_NeedAdjustMag(self->fPane))
						tuple->u.Integer = TBrowserPane_MagToExternal(self->fPane, tuple->u.Integer);
					if (TBrowserPane_NeedAdjustTextMag(self->fPane))
						tuple->u.Integer = TBrowserPane_TextMagToExternal(self->fPane, tuple->u.Integer);
				}
				break;
			}
		}else{
			parent_font_size = in_page_font->fFontStyle.fFontSize;
			switch (tuple->fEnum){
			case SLIM_STYLE_ENUM_LARGER:
				if (parent_font_size < 0 &&
					/* CAUTION: DO NOT use XXXLARGE in this case.
					 * using XXXLARGE here causes a problem on certain profile.
					 */
					parent_font_size < SLIM_FONT_SIZE_XXLARGE){
					tuple->u.Integer = parent_font_size + 1;
					tuple->fType = SLIM_STYLE_TUPLE_INTEGER;
					tuple->fEnum = SLIM_STYLE_ENUM_ANON;
				}else{
					tuple->u.Float = SLIM_DECIMAL_FIXED_POINT(
						in_reader->fClass->fPreference->fLargerFontRatio[0],
						in_reader->fClass->fPreference->fLargerFontRatio[1]);
					tuple->fType = SLIM_STYLE_TUPLE_FLOAT;
					tuple->fEnum = SLIM_STYLE_ENUM_ANON;
					if (parent_font_size < 0)
						parent_font_size = TFontDatabase_GetActualFontSize(TPageEditor_AWSIF(self)->fFontDatabase, self->fPane, parent_font_size);
					PageEditor_AdjustFloatTuple(tuple, parent_font_size, 1);
				}
				break;
			case SLIM_STYLE_ENUM_SMALLER:
				if (parent_font_size < 0 &&
						parent_font_size > SLIM_FONT_SIZE_XXSMALL){
					tuple->u.Integer = parent_font_size - 1;
					tuple->fType = SLIM_STYLE_TUPLE_INTEGER;
					tuple->fEnum = SLIM_STYLE_ENUM_ANON;
				}else{
					tuple->u.Float = SLIM_DECIMAL_FIXED_POINT(
						in_reader->fClass->fPreference->fSmallerFontRatio[0],
						in_reader->fClass->fPreference->fSmallerFontRatio[1]);
					tuple->fType = SLIM_STYLE_TUPLE_FLOAT;
					tuple->fEnum = SLIM_STYLE_ENUM_ANON;
					if (parent_font_size < 0)
						parent_font_size = TFontDatabase_GetActualFontSize(TPageEditor_AWSIF(self)->fFontDatabase, self->fPane, parent_font_size);
					PageEditor_AdjustFloatTuple(tuple, parent_font_size, 1);
				}
				break;
			case SLIM_STYLE_ENUM_X_LARGER:
				parent_font_size = TFontDatabase_GetFontSizeName(TPageEditor_AWSIF(self)->fFontDatabase, self->fPane, parent_font_size);
				if (parent_font_size <= SLIM_FONT_SIZE_XSMALL)
					tuple->u.Integer = SLIM_FONT_SIZE_SMALL;
				else if (parent_font_size <= SLIM_FONT_SIZE_XXLARGE)
					tuple->u.Integer = parent_font_size + 1;
				else
					tuple->u.Integer = SLIM_FONT_SIZE_XXXLARGE;
				tuple->fType = SLIM_STYLE_TUPLE_INTEGER;
				tuple->fEnum = SLIM_STYLE_ENUM_ANON;
				break;
			case SLIM_STYLE_ENUM_X_SMALLER:
				parent_font_size = TFontDatabase_GetFontSizeName(TPageEditor_AWSIF(self)->fFontDatabase, self->fPane, parent_font_size);
				if (parent_font_size >= SLIM_FONT_SIZE_SMALL)
					tuple->u.Integer = parent_font_size - 1;
				else
					tuple->u.Integer = SLIM_FONT_SIZE_XSMALL;
				tuple->fType = SLIM_STYLE_TUPLE_INTEGER;
				tuple->fEnum = SLIM_STYLE_ENUM_ANON;
				break;
			}
		}
		min = TBrowserPane_MinFontSize(self->fPane);
		max = TBrowserPane_MaxFontSize(self->fPane);
		if (min > 0 || max < SLIM_INT_MAX) {
			if (tuple->fEnum == SLIM_STYLE_ENUM_ANON){ 
				switch(tuple->fType) {
				case SLIM_STYLE_TUPLE_INTEGER:
					if (tuple->u.Integer < 0)
						break;
					if (tuple->u.Integer < min)
						tuple->u.Integer = min;
					else if (tuple->u.Integer > max)
						tuple->u.Integer = max;
					break;
				case SLIM_STYLE_TUPLE_FLOAT:
					dec = SLIM_DECIMAL_FIXED_POINT_INT(tuple->u.Float);
					if (dec < min) {
						tuple->fType = SLIM_STYLE_TUPLE_INTEGER;
						tuple->u.Integer = min;
					} else if (dec > max) {
						tuple->fType = SLIM_STYLE_TUPLE_INTEGER;
						tuple->u.Integer = max;
					}
					break;
				}
			}
		}
	}
/*
Info: changed
According to W3C
http://www.w3.org/TR/CSS21/fonts.html#propdef-font-weight
check guibase.h for definitions
 */
	tuple = TElementStyleReader_FindTuple(in_reader, SLIM_STYLE_NAME_FONT_WEIGHT);
	if (tuple){
		switch (tuple->fEnum){
		case SLIM_STYLE_ENUM_BOLD:
			tuple->fEnum = SLIM_DEFINE_BOLD;
			break;

		case SLIM_STYLE_ENUM_BOLDER:
			if (in_page_font->fFontStyle.fFontWeight >= SLIM_FONT_WEIGHT_900) {
				tuple->fEnum = SLIM_FONT_WEIGHT_900;
				break;
			}
			/*600-800*/
			if (in_page_font->fFontStyle.fFontWeight >= SLIM_FONT_WEIGHT_600){
				tuple->fEnum = SLIM_FONT_WEIGHT_900;
			}
			/*400-500*/
			else if(in_page_font->fFontStyle.fFontWeight >= SLIM_FONT_WEIGHT_400){
				tuple->fEnum = SLIM_FONT_WEIGHT_700;
			}
			/*100-300 and default*/
			else{
				tuple->fEnum = SLIM_FONT_WEIGHT_400;
			}
			break;

		case SLIM_STYLE_ENUM_LIGHTER:
			/*800-900 (also safety check if greater)*/
			if (in_page_font->fFontStyle.fFontWeight >= SLIM_FONT_WEIGHT_800) {
				tuple->fEnum = SLIM_FONT_WEIGHT_700;
			}
			/*600-700*/
			else if (in_page_font->fFontStyle.fFontWeight >= SLIM_FONT_WEIGHT_600) {
				tuple->fEnum = SLIM_FONT_WEIGHT_400;
			}
			else{
			/*100-500 and default*/
				tuple->fEnum = SLIM_FONT_WEIGHT_100;
			}
			break;

		case SLIM_STYLE_ENUM_NORMAL:
			tuple->fEnum = SLIM_DEFINE_NORMAL;
			break;
	
		default:
			break;
		}
		SLIM_ASSERT(tuple->fEnum >= SLIM_STYLE_ENUM_100 && tuple->fEnum <= SLIM_STYLE_ENUM_900);
	}
}

static void
TPageEditor_AdjustEmExPxPercent(TPageEditor *self, TStyleTuple_Scalar *in_scalar, TPageFont *in_page_font)
{
	switch (in_scalar->fFlag & SLIM_STYLE_UNITMASK){
	case SLIM_STYLE_UNIT_EM:
		if (in_page_font->fFontMetricsInfo.fHeight >= 0) {
			PageEditor_AdjustFloatTuple(in_scalar, in_page_font->fFontMetricsInfo.fHeight, 1);
		} else if (in_page_font->fFontFlag & SLIM_PAGEFONT_FONTSIZE_USE_FLOAT) {
			PageEditor_AdjustFloatTuple(in_scalar,
				SLIM_DECIMAL_FIXED_POINT_NUMER((slim_decimal_fixed_point)in_page_font->fActualSize),
				SLIM_DECIMAL_FIXED_POINT_DENOM((slim_decimal_fixed_point)in_page_font->fActualSize));
		} else {
			PageEditor_AdjustFloatTuple(in_scalar, (slim_int)in_page_font->fActualSize, 1);
		}
		break;
	case SLIM_STYLE_UNIT_EX:
		if (in_page_font->fFontMetricsInfo.fXHeight >= 0) {
			PageEditor_AdjustFloatTuple(in_scalar, in_page_font->fFontMetricsInfo.fXHeight, 1);
		} else if (in_page_font->fFontFlag & SLIM_PAGEFONT_FONTSIZE_USE_FLOAT) {
			PageEditor_AdjustFloatTuple(in_scalar,
				SLIM_DECIMAL_FIXED_POINT_NUMER((slim_decimal_fixed_point)in_page_font->fActualSize),
				SLIM_DECIMAL_FIXED_POINT_DENOM((slim_decimal_fixed_point)in_page_font->fActualSize) * 2);
		} else {
			PageEditor_AdjustFloatTuple(in_scalar, (slim_int)in_page_font->fActualSize, 2);
		}
		break;
	case SLIM_STYLE_UNIT_PT:
		PageEditor_AdjustFloatTuple(in_scalar, TBrowserPane_CSSDPI(self->fPane), 72 /* 1inch = 72pt */);
		/* fall through */
	case SLIM_STYLE_UNIT_PX:
		if (TBrowserPane_NeedAdjustMag(self->fPane)
				&& !(in_scalar->fFlag & SLIM_STYLE_INHERITED)
				&& in_scalar->fName != SLIM_STYLE_NAME_FONT_SIZE
				&& in_scalar->fName != SLIM_STYLE_NAME_X_MARQUEE_INCREMENT
				&& in_scalar->fName != SLIM_STYLE_NAME_TEXT_DECORATION){
			in_scalar->u.Integer = TBrowserPane_MagToExternal(self->fPane, in_scalar->u.Integer);
		}
		if (TBrowserPane_NeedAdjustTextMag(self->fPane)
				&& !(in_scalar->fFlag & SLIM_STYLE_INHERITED)
				&& in_scalar->fName == SLIM_STYLE_NAME_LINE_HEIGHT){
			in_scalar->u.Integer = TBrowserPane_TextMagToExternal(self->fPane, in_scalar->u.Integer);
		}
		break;
	case SLIM_STYLE_UNIT_PERCENT:
		switch (in_scalar->fName){
		case SLIM_STYLE_NAME_LINE_HEIGHT:
			if (in_page_font->fFontMetricsInfo.fHeight >= 0) {
				PageEditor_AdjustFloatTuple(in_scalar, in_page_font->fFontMetricsInfo.fHeight, 100);
			} else if (in_page_font->fFontFlag & SLIM_PAGEFONT_FONTSIZE_USE_FLOAT) {
				PageEditor_AdjustFloatTuple(in_scalar,
					SLIM_DECIMAL_FIXED_POINT_NUMER((slim_decimal_fixed_point)in_page_font->fActualSize),
					SLIM_DECIMAL_FIXED_POINT_DENOM((slim_decimal_fixed_point)in_page_font->fActualSize) * 100);
			} else {
				PageEditor_AdjustFloatTuple(in_scalar, (slim_int)in_page_font->fActualSize, 100);
			}
			break;
		}
		break;
	}
}

static void
TPageEditor_AdjustStyle1(TPageEditor *self, TElementStyleReader *in_reader, TPageFont *in_page_font)
{
	slim_byte *p;
	TStyleTuple *tuple;
	TStyleTuple_Scalar scalar;
	slim_int i;

	p = in_reader->fBuf;
	if (p == slim_nil)
		return;
	for (;;){
		tuple = (TStyleTuple *)p;
		if (tuple->uObject.fType == SLIM_STYLE_TUPLE_EOL)
			break;
		if (tuple->uObject.fEnum == SLIM_STYLE_ENUM_ANON){
			switch (tuple->uObject.fType){
			case SLIM_STYLE_TUPLE_INTEGER:
			case SLIM_STYLE_TUPLE_FLOAT:
				TPageEditor_AdjustEmExPxPercent(self, &tuple->uScalar, in_page_font);
				break;
			case SLIM_STYLE_TUPLE_SCALARPAIR:
				scalar = tuple->uScalar;
				/* convert x */
				if ((tuple->uScalarPair.fFlagX & SLIM_STYLE_UNITMASK) != SLIM_STYLE_UNIT_PERCENT) {
					if (tuple->uScalarPair.fFlagX & SLIM_STYLE_SCALARPAIR_FLOAT) {
						scalar.fType = SLIM_STYLE_TUPLE_FLOAT;
						scalar.u.Float = tuple->uScalarPair.fX.uFloat;
					} else {
						scalar.fType = SLIM_STYLE_TUPLE_INTEGER;
						scalar.u.Integer = tuple->uScalarPair.fX.uInteger;
					}
					scalar.fFlag = (slim_byte)(tuple->uScalarPair.fFlagX & SLIM_STYLE_UNITMASK);
					TPageEditor_AdjustEmExPxPercent(self, &scalar, in_page_font);
					tuple->uScalarPair.fFlagX = (slim_short)(scalar.fFlag & SLIM_STYLE_UNITMASK);
					tuple->uScalarPair.fX.uInteger = scalar.u.Integer;
				}
				/* convert y */
				if ((tuple->uScalarPair.fFlagY & SLIM_STYLE_UNITMASK) != SLIM_STYLE_UNIT_PERCENT) {
					if (tuple->uScalarPair.fFlagY & SLIM_STYLE_SCALARPAIR_FLOAT) {
						scalar.fType = SLIM_STYLE_TUPLE_FLOAT;
						scalar.u.Float = tuple->uScalarPair.fY.uFloat;
					} else {
						scalar.fType = SLIM_STYLE_TUPLE_INTEGER;
						scalar.u.Integer = tuple->uScalarPair.fY.uInteger;
					}
					scalar.fFlag = (slim_byte)(tuple->uScalarPair.fFlagY & SLIM_STYLE_UNITMASK);
					TPageEditor_AdjustEmExPxPercent(self, &scalar, in_page_font);
					tuple->uScalarPair.fFlagY = (slim_short)(scalar.fFlag & SLIM_STYLE_UNITMASK);
					tuple->uScalarPair.fY.uInteger = scalar.u.Integer;
				}
				break;
			case SLIM_STYLE_TUPLE_CLIPRECT:
				for (i = 0; i < SLIM_EDGES; i++) {
					scalar.fFlag = tuple->uClipRect.fFlags[i];
					if (!(scalar.fFlag & SLIM_STYLE_CLIPRECT_AUTO)) {
						scalar.fName = SLIM_STYLE_NAME_TOP;
						scalar.fEnum = SLIM_STYLE_ENUM_ANON;
						scalar.fFlag &= SLIM_STYLE_UNITMASK;
						SLIM_ASSERT(scalar.fFlag != SLIM_STYLE_UNIT_PERCENT);
						if (scalar.fFlag == SLIM_STYLE_TUPLE_FLOAT) {
							scalar.fType = SLIM_STYLE_TUPLE_FLOAT;
							scalar.u.Float = tuple->uClipRect.fEdges[i].uFloat;
						} else {
							scalar.fType = SLIM_STYLE_TUPLE_INTEGER;
							scalar.u.Integer = tuple->uClipRect.fEdges[i].uInteger;
						}
						if (tuple->uClipRect.fFlag & SLIM_STYLE_INHERITED)
							scalar.fFlag |= SLIM_STYLE_INHERITED;
						TPageEditor_AdjustEmExPxPercent(self, &scalar, in_page_font);
						tuple->uClipRect.fFlags[i] = (slim_byte)(scalar.fFlag & SLIM_STYLE_UNITMASK);
						tuple->uClipRect.fEdges[i].uInteger = scalar.u.Integer; /* ugh!: Float */
					}
				}
				break;
			}
		}

		p += cSlim_Style_TupleSizeTable[tuple->uObject.fType];
	}
}

/* return SLIM_E_OK / SLIM_E_NOMEM / SLIM_E_INVAL */

slim_int
TPageEditor_PrepareBlockBackgroundImage(TPageEditor *self, slim_pix in_element_pix, TElementStyleReader *in_reader,
	slim_pix *inout_pix, slim_int *out_attachment)
{
	TURLString url;
	slim_pix page_image_pix, image_incl_pix;
	TPageInclusion_Image *image_incl;
	TPageImage *page_image;
	TPageDepot *depot = TPageEditor_PageDepot(self);
	slim_int err;

	*out_attachment = TElementStyleReader_BackgroundAttachment(in_reader);
	url = TElementStyleReader_BackgroundImage(in_reader);
	if (url == slim_nil){
		if (*inout_pix != slim_pix_nil)
			TPageDepot_DeletePageBackgroundImage(depot, *inout_pix);
		*inout_pix = slim_pix_nil;
		return SLIM_E_OK;
	}

	err = TPageDepot_NewPageBackgroundImage(depot, url, in_element_pix, *out_attachment, &page_image_pix);
	if (err != SLIM_E_OK) {
		if (*inout_pix != slim_pix_nil)
			TPageDepot_DeletePageBackgroundImage(depot, *inout_pix);
		*inout_pix = slim_pix_nil;
		return err;
	}
	if ((*inout_pix != slim_pix_nil) && (*inout_pix != page_image_pix))
		TPageDepot_DeletePageBackgroundImage(depot, *inout_pix);
	image_incl_pix = TPageDepot_ParentItem(depot, page_image_pix);
	image_incl = TPageDepot_LocateItem(depot, image_incl_pix);
	page_image = TPageDepot_LocateItem(depot, page_image_pix);
	image_incl->fFlag |= SLIM_IMAGEINC_DISPLAYPERMITTED;
	page_image->fImageElement = in_element_pix;
	TPageDepot_UnlocateItem(depot, image_incl_pix);
	TPageDepot_UnlocateItem(depot, page_image_pix);
	*inout_pix = page_image_pix;
	return SLIM_E_OK;
}

slim_pix
TPageEditor_AncestorContBlock(TPageEditor *self, slim_pix in_element_pix,
							  slim_int *out_parent_width, slim_int *out_parent_height)
{
	TEditorItem_Block *block;
	TEditorItem_Scroll *scroll;
	TEditorStyle_BlockEx *style_ex;
	slim_int box_type;
	slim_pix block_elem_pix, block_pix, scroll_pix;

	if (in_element_pix == slim_pix_nil) {
		if (out_parent_width != slim_nil)
			*out_parent_width = 0;
		return slim_pix_nil;
	}
	block_elem_pix = TPageEditor_AncestorBlockElement(self, in_element_pix);
	if (block_elem_pix == slim_pix_nil) {
		if (out_parent_width != slim_nil)
			*out_parent_width = 0;
		return slim_pix_nil;
	}
	block_pix = TPageEditor_ElementBoxPix(self, block_elem_pix); SLIM_ASSERT(block_pix);
	block = TPageEditor_LocateItem(self, block_pix);
	box_type = block->fBlockType;
	if (out_parent_width != slim_nil)
		*out_parent_width = block->fStyle.fWidth;
	TPageEditor_UnlocateItem(self, block_pix);
	if (box_type == SLIM_EDITOR_BOX_MCELL || box_type == SLIM_EDITOR_BOX_SCELL) {
		scroll_pix = TPageEditor_ParentItem(self, block_pix); SLIM_ASSERT(scroll_pix); /* floatbase */
		scroll_pix = TPageEditor_ParentItem(self, scroll_pix); SLIM_ASSERT(scroll_pix); /* marquee/scroll */
		block_pix = TPageEditor_ParentItem(self, scroll_pix); SLIM_ASSERT(block_pix); /* outer block */
		if (out_parent_height != slim_nil) {
			style_ex = TPageEditor_LocateBlockStyleEx(self, block_pix);
			*out_parent_height = style_ex->fOriginHeight;
			TPageEditor_UnlocateBlockStyleEx(self, block_pix);
			if (*out_parent_height >= 0) {
				scroll = TPageEditor_LocateItem(self, scroll_pix);
				if (scroll->fScrollFlag & SLIM_EDITOR_SCROLL_HSCROLLBAR) {
					*out_parent_height -= TPageEditor_OverflowHScrollBarHeight(self);
					if (*out_parent_height < 0)
						*out_parent_height = 0;
				}
				TPageEditor_UnlocateItem(self, scroll_pix);
			}
		}
	} else {
		if (out_parent_height != slim_nil) {
#ifndef STB_PATCHES_248
			if (box_type == SLIM_EDITOR_BOX_ROOT) {
				TEditorItem_Element *element;
				TElementStyleReader reader;
				slim_int height, unit;

				SLIM_ASSERT(block_elem_pix == TPageEditor_ElementRoot(self));
				element = TPageEditor_LocateItem(self, block_elem_pix);
				TElementStyleReader_Locate(&reader, &element->fCurrentStyle, TPageEditor_ElementStyleClass(self));
				height = TElementStyleReader_Height(&reader, &unit);
				TElementStyleReader_Unlocate(&reader);
				TPageEditor_UnlocateItem(self, block_elem_pix);
				if (height == -1) {
					/* it is auto */
					style_ex = TPageEditor_LocateBlockStyleEx(self, block_pix);
					*out_parent_height = style_ex->fOriginHeight;
					TPageEditor_UnlocateBlockStyleEx(self, block_pix);
				} else {
					switch (unit) {
						case SLIM_STYLE_UNIT_PERCENT:
							style_ex = TPageEditor_LocateBlockStyleEx(self, block_pix);
							*out_parent_height = slim_www_adjust_coord2(height, TPageLayout_RootBlockHeight(TPageEditor_PageLayout(self)),
								100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
							TPageEditor_UnlocateBlockStyleEx(self, block_pix);
							break;
						case SLIM_STYLE_UNIT_EM:
						case SLIM_STYLE_UNIT_EX:
						case SLIM_STYLE_UNIT_PT:
						case SLIM_STYLE_UNIT_PX:
						default:
							/* todo : current bahavior is same as auto. */
							style_ex = TPageEditor_LocateBlockStyleEx(self, block_pix);
							*out_parent_height = style_ex->fOriginHeight;
							TPageEditor_UnlocateBlockStyleEx(self, block_pix);
							break;
					}
				}
			} else 
#endif
			{
				style_ex = TPageEditor_LocateBlockStyleEx(self, block_pix);
				*out_parent_height = style_ex->fOriginHeight;
				TPageEditor_UnlocateBlockStyleEx(self, block_pix);
			}
		}
	}
	return block_pix;
}

static void
TPageEditor_ComputeBlockRelOffset(TPageEditor *self, TElementStyleReader *in_reader, TEditorItem_Block *in_block,
								  TEditorStyle_BlockEx *in_style_ex, slim_int in_cont_w, slim_int in_cont_h)
{
	slim_int offset, unit;

	in_style_ex->fRelX = in_style_ex->fRelY = 0;
	if (in_block->fBlockFlag & SLIM_EDITOR_BLOCK_RELATIVE) {
		offset = TElementStyleReader_OffsetX(in_reader, &unit);
		if (unit == SLIM_STYLE_UNIT_PERCENT) {
			if (in_cont_w >= 0) {
				in_style_ex->fRelX = slim_www_adjust_coord2(
					offset, in_cont_w, 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
			}
		} else {
			in_style_ex->fRelX = offset;
		}
		offset = TElementStyleReader_OffsetY(in_reader, &unit);
		if (unit == SLIM_STYLE_UNIT_PERCENT) {
			if (in_cont_h >= 0) {
				in_style_ex->fRelY = slim_www_adjust_coord2(
					offset, in_cont_h, 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
			}
		} else {
			in_style_ex->fRelY = offset;
		}
	}
}

static void
TPageEditor_ComputeBlockBoxSizing(TPageEditor *self, TEditorItem_Block *in_block, TElementStyleReader *in_reader)
{
	slim_int box_sizing;

	box_sizing = TElementStyleReader_BoxSizing(in_reader,
#if 0
		(TPageEditor_HTMLQuirksMode(self)) ? SLIM_STYLE_ENUM_BORDER_BOX :
#endif
		SLIM_STYLE_ENUM_CONTENT_BOX);
	if (box_sizing == SLIM_STYLE_ENUM_BORDER_BOX)
		in_block->fBlockFlag |= SLIM_EDITOR_BLOCK_BORDER_BOX;
	else
		in_block->fBlockFlag &= ~SLIM_EDITOR_BLOCK_BORDER_BOX;
}

slim_bool
TPageEditor_ComputeRootCurrentStyle(TPageEditor *self, slim_pix in_element_pix)
{
	TElementStyleClass *style_class;
	TElementStyle empty_style;
	TEditorItem_Element *element;
	TElementStyleInitializer init;
	slim_bool ok = slim_true;
	TFixedString font_family;
	TFontStyle font_style;
	TPageFont *page_font, *def_page_font;
	TElementStyleReader reader;
	TPageOutline *outline;
	TPageDepot *depot;
	slim_decimal_fixed_point fp_font_size;
	slim_pix def_page_font_pix, page_font_pix;

	outline = TPageEditor_PageOutline(self);
	if (!outline)
		return slim_false;
	depot = TPageEditor_PageDepot(self);
	style_class = TPageEditor_ElementStyleClass(self);
	TElementStyle_Initialize(&empty_style, style_class);
	element = TPageEditor_LockItem(self, in_element_pix);
	if (!ElementStyle_StartInit(&init, style_class, &element->fCurrentStyle, &empty_style, SLIM_STYLE_TYPE_BROWSER)){
		ok = slim_false;
		goto escape;
	}
	ElementStyle_Init_Inherit(&init);
	ElementStyle_Init_AddStyle(&init, &element->fElementStyle);
	if (!ElementStyle_EndInit(&init)){
		ok = slim_false;
		goto escape;
	}

	ElementStyle_DefaultFont(style_class, &font_family, &font_style);
	def_page_font_pix = TPageDepot_FindFont(depot, font_family, &font_style, 0,
		TPageOutline_ContentStringCharSet(outline));
	if (def_page_font_pix == slim_pix_nil){
		ok = slim_false;
		goto escape;
	}
	TPageDepot_SetDefaultPageFont(depot, def_page_font_pix);
	TElementStyleReader_StartModify(&reader, &element->fCurrentStyle, style_class);
	def_page_font = TPageDepot_LocateItem(depot, def_page_font_pix);
	TPageEditor_AdjustStyle0(self, &reader, def_page_font);
	TPageDepot_SetDefaultAWSFont(depot, def_page_font->fAWSFont);
	TPageDepot_UnlocateItem(depot, def_page_font_pix);

	element->fCursorEnum = (slim_byte)TElementStyleReader_Cursor(&reader);

	TElementStyleReader_Font(&reader, &font_family, &font_style, &fp_font_size);
	page_font_pix = TPageDepot_FindFont(depot, font_family, &font_style, fp_font_size,
		TPageOutline_ContentStringCharSet(outline));
	if (page_font_pix == slim_pix_nil){
		TElementStyleReader_EndModify(&reader);
		ok = slim_false;
		goto escape;
	}
	TElementStyleReader_SetPageFont(&reader, page_font_pix);
	page_font = TPageDepot_LocateItem(depot, page_font_pix);
	TPageEditor_AdjustStyle1(self, &reader, page_font);
	TPageDepot_UnlocateItem(depot, page_font_pix);
	ok = TElementStyleReader_EndModify(&reader);

escape:
	TElementStyle_Tidy(&empty_style, style_class);
	TPageEditor_UnlockItem(self, in_element_pix);
	return ok;
}

slim_bool
TPageEditor_ComputeCurrentStyleX(TPageEditor *self, slim_pix in_element_pix, slim_bool in_table)
{
	TEditorItem_Element *element, *parent;
	TElementStyleInitializer init;
	slim_bool ok;
	TElementStyleReader reader;
	TPageFont *parent_page_font, *page_font;
	slim_pix parent_element_pix, parent_page_font_pix, page_font_pix;
	TFixedString font_family;
	TFontStyle font_style;
	TElementStyleClass *style_class;
	TPageOutline *outline;
	TPageDepot *depot;
	slim_decimal_fixed_point fp_font_size;

	outline = TPageEditor_PageOutline(self);
	if (!outline)
		return slim_false;
	depot = TPageEditor_PageDepot(self);
	style_class = TPageEditor_ElementStyleClass(self);
	ok = slim_true;
	parent_element_pix = TPageEditor_ParentItem(self, in_element_pix);
	element = TPageEditor_LockItem(self, in_element_pix);
	parent = TPageEditor_LockItem(self, parent_element_pix);
	TElementStyle_Tidy(&element->fCurrentStyle, style_class);
	if (!ElementStyle_StartInit(&init, style_class, &element->fCurrentStyle, &parent->fCurrentStyle, SLIM_STYLE_TYPE_BROWSER)){
		ok = slim_false;
		goto escape;
	}
	ElementStyle_Init_Inherit(&init);

	/* The color of table is inherited from body when QuirksMode. */
	if (in_table && TPageEditor_HTMLQuirksMode(self)) {
		slim_pix body_pix, element_pix;
		TOutlineItem *ouline_item;
		TEditorItem *editor_item;
		TColor body_color;

		body_pix = TPageOutline_FindHTMLBodyElement(outline);
		SLIM_ASSERT(body_pix != slim_pix_nil);
		
		
		if (body_pix != slim_pix_nil){
			ouline_item = TPageOutline_LocateItem(outline, body_pix);
			SLIM_ASSERT(ouline_item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT);
			element_pix = ouline_item->uElement.fEditorElement;
			TPageOutline_UnlocateItem(outline, body_pix);
			SLIM_ASSERT(element_pix != slim_pix_nil);

			editor_item = TPageEditor_LocateItem(self, element_pix);
			TElementStyleReader_Locate(&reader, &editor_item->uElement.fCurrentStyle, style_class);
			body_color = TElementStyleReader_Color(&reader);
			TElementStyleReader_Unlocate(&reader);
			TPageEditor_UnlocateItem(self, element_pix);

			ElementStyle_Init_AddColor(&init, SLIM_STYLE_NAME_COLOR, SLIM_STYLE_COLOR_HEX, body_color);
		}
	}
	
	ElementStyle_Init_AddStyle(&init, &element->fElementStyle);

	TElementStyleReader_Locate(&reader, &parent->fCurrentStyle, style_class);
	parent_page_font_pix = TElementStyleReader_PageFont(&reader);
	TElementStyleReader_Unlocate(&reader);
	if (!ElementStyle_EndInit(&init)){
		ok = slim_false;
		goto escape;
	}

	TElementStyleReader_StartModify(&reader, &element->fCurrentStyle, style_class);
	parent_page_font = TPageDepot_LocateItem(depot, parent_page_font_pix);
	TPageEditor_AdjustStyle0(self, &reader, parent_page_font);
	TPageDepot_UnlocateItem(depot, parent_page_font_pix);

	element->fCursorEnum = (slim_byte)TElementStyleReader_Cursor(&reader);

	TElementStyleReader_Font(&reader, &font_family, &font_style, &fp_font_size);
	page_font_pix = TPageDepot_FindFont(depot, font_family, &font_style, fp_font_size,
		TPageOutline_ContentStringCharSet(outline));
	if (page_font_pix == slim_pix_nil){
		TElementStyleReader_EndModify(&reader);
		ok = slim_false;
		goto escape;
	}
	TElementStyleReader_SetPageFont(&reader, page_font_pix);
	page_font = TPageDepot_LocateItem(depot, page_font_pix);
	TPageEditor_AdjustStyle1(self, &reader, page_font);
	TPageDepot_UnlocateItem(depot, page_font_pix);
	ok = TElementStyleReader_EndModify(&reader);

escape:
	TPageEditor_UnlockItem(self, parent_element_pix);
	TPageEditor_UnlockItem(self, in_element_pix);
	return ok;
}

static void
TPageEditor_ComputeBlockClipRect(TPageEditor *self, TElementStyleReader *in_reader,
								 TEditorItem_Block *in_block, TEditorStyle_BlockDisplayEx *in_disp_style_ex)
{
	slim_int *values;
	slim_int units[SLIM_STYLE_EDGES];
	slim_bool autos[SLIM_STYLE_EDGES];
	slim_int i;
	slim_pix fb_pix;
	TEditorItem_FloatBase *fb;

	SLIM_ASSERT(in_block->fBlockFlag & SLIM_EDITOR_BLOCK_FLOATBASE_CHILD);
	values = in_disp_style_ex->fClip;
	if (TElementStyleReader_ClipRectInteger(in_reader, autos, values, units)) {
		for (i = 0; i < SLIM_STYLE_EDGES; i++) {
			SLIM_ASSERT(units[i] == SLIM_STYLE_UNIT_PX);
			if (autos[i]) {
				if (i == SLIM_STYLE_TOP || i == SLIM_STYLE_LEFT)
					values[i] = SLIM_INT_MIN;
				else
					values[i] = SLIM_INT_MAX;
			}
		}
		in_block->fBlockFlag |= SLIM_EDITOR_BLOCK_CLIPRECT;
	} else {
		in_block->fBlockFlag &= ~SLIM_EDITOR_BLOCK_CLIPRECT;
	}

	fb_pix = TEditorItem_ParentItem(in_block);
	fb = TPageEditor_LocateItem(self, fb_pix);
	if (in_block->fBlockFlag & SLIM_EDITOR_BLOCK_CLIPRECT)
		fb->fFlag |= SLIM_EDITOR_FLOATBASE_CLIPRECT;
	else
		fb->fFlag &= ~SLIM_EDITOR_FLOATBASE_CLIPRECT;
	TPageEditor_UnlocateItem(self, fb_pix);
}

static slim_bool
TPageEditor_ComputeBlockDisplayStyleEx(TPageEditor *self, slim_pix in_element_pix, TEditorItem_Block *in_block,
	TElementStyleReader *in_reader, TEditorStyle_BlockDisplayEx *in_disp_style_ex)
{
	slim_int err;

	err = TPageEditor_PrepareBlockBackgroundImage(self, in_element_pix, in_reader,
		&in_disp_style_ex->fBackgroundImage, &in_disp_style_ex->fBackgroundAttachment);
	if (err == SLIM_E_NOMEM)
		return slim_false;
	in_disp_style_ex->fBackgroundPosition[SLIM_STYLE_X] =
		TElementStyleReader_BackgroundPosition(in_reader, SLIM_STYLE_X,
										 &in_disp_style_ex->fBackgroundPositionUnit[SLIM_STYLE_X]);
	in_disp_style_ex->fBackgroundPosition[SLIM_STYLE_Y] =
		TElementStyleReader_BackgroundPosition(in_reader, SLIM_STYLE_Y,
										 &in_disp_style_ex->fBackgroundPositionUnit[SLIM_STYLE_Y]);
	in_disp_style_ex->fBackgroundRepeat = TElementStyleReader_BackgroundRepeat(in_reader);
	TElementStyleReader_BorderColor(in_reader, in_disp_style_ex->fBorderColor);
	TElementStyleReader_BorderStyle(in_reader, in_disp_style_ex->fBorderStyle);
	in_disp_style_ex->fVisibility = (*self->fClass->fReadElementStyleVisibilityProc)(self, in_element_pix, in_reader);
	return slim_true;
}

slim_bool
TPageEditor_Compute0RootBlockStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix block_pix;
	TEditorItem_Element *element;
	TEditorItem_Block *block;
	TEditorStyle_BlockDisplayEx disp_style_ex, *p_disp_style_ex;
	TElementStyleReader reader;

	block_pix = TPageEditor_ElementBoxPix(self, in_element_pix);

	element = TPageEditor_LockItem(self, in_element_pix);
	block = TPageEditor_LockItem(self, block_pix);
	
	block->fStyle.fMargin[SLIM_STYLE_TOP] = 0;
	block->fStyle.fMargin[SLIM_STYLE_RIGHT] = 0;
	block->fStyle.fMargin[SLIM_STYLE_BOTTOM] = 0;
	block->fStyle.fMargin[SLIM_STYLE_LEFT] = 0;
	block->fStyle.fWidth = TPageLayout_RootBlockWidth(TPageEditor_PageLayout(self));

	p_disp_style_ex = TPageEditor_CopyBlockDisplayStyleEx(self, block->fDisplayStyleEx, &disp_style_ex);

	TElementStyleReader_Lock(&reader, &element->fCurrentStyle, TPageEditor_ElementStyleClass(self));
	p_disp_style_ex->fBackgroundColor = TElementStyleReader_BackgroundColor(&reader);
	if (!TPageEditor_ComputeBlockDisplayStyleEx(self, in_element_pix, block, &reader, p_disp_style_ex)) {
		goto error_exit;
	}
	p_disp_style_ex->fBackgroundPosition[SLIM_STYLE_X] =
		TElementStyleReader_BackgroundPosition(&reader, SLIM_STYLE_X,
										 &p_disp_style_ex->fBackgroundPositionUnit[SLIM_STYLE_X]);
	p_disp_style_ex->fBackgroundPosition[SLIM_STYLE_Y] =
		TElementStyleReader_BackgroundPosition(&reader, SLIM_STYLE_Y,
										 &p_disp_style_ex->fBackgroundPositionUnit[SLIM_STYLE_Y]);
	TElementStyleReader_Unlock(&reader);
	
	TPageEditor_UpdateBlockDisplayStyleEx(self, &block->fDisplayStyleEx, p_disp_style_ex);
	
	TPageEditor_UnlockItem(self, block_pix);
	TPageEditor_UnlockItem(self, in_element_pix);
	return slim_true;
	
error_exit:
	TElementStyleReader_Unlock(&reader);
	TPageEditor_UnlockItem(self, block_pix);
	TPageEditor_UnlockItem(self, in_element_pix);
	return slim_false;
}

slim_bool
TPageEditor_Compute2RootBlockStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix block_pix;
	TEditorItem_Block *block;
	TEditorStyle_BlockEx block_style_ex;

	block_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	block = TPageEditor_LockItem(self, block_pix);

	TPageEditor_CopyBlockStyleEx(self, block->fStyleEx, &block_style_ex);
	block_style_ex.fHeight = TPageLayout_RootBlockHeight(TPageEditor_PageLayout(self));
	TPageEditor_UpdateBlockStyleEx(self, &block->fStyleEx, &block_style_ex);
	block->fStyle.fWidth = TPageLayout_RootBlockWidth(TPageEditor_PageLayout(self));

	TPageEditor_UnlockItem(self, block_pix);
	return slim_true;
}

slim_int
TPageEditor_AdjustBorderMarginPadding(TPageEditor *self, slim_int in_width100, slim_bool in_width_is_auto, slim_int in_width,
	slim_int in_max_bp, slim_int *inout_border, slim_int *inout_padding, slim_int *inout_margin)
{
	slim_int remain, basement, adjust_width;
	remain = in_width100 - in_width;
	if (remain > in_max_bp)
		remain = in_max_bp;
	if (remain < 0)
		remain = 0;
	/* if the image is bigger than parent width, border > padding > margin */
	basement = inout_border[SLIM_STYLE_LEFT] + inout_border[SLIM_STYLE_RIGHT];
	if ((basement > 0) && (remain < basement)) {
		/* width can be adjusted by border adjustment */
		if (remain <= 1) {
			if (inout_border[SLIM_STYLE_LEFT] > 0 && inout_border[SLIM_STYLE_RIGHT] > 0)
				remain = 2;
			else if (inout_border[SLIM_STYLE_LEFT] > 0 || inout_border[SLIM_STYLE_RIGHT] > 0)
				remain = 1;
		}
		inout_border[SLIM_STYLE_LEFT] =
			SLIM_MAX(remain * inout_border[SLIM_STYLE_LEFT]/basement, 1);
		inout_border[SLIM_STYLE_RIGHT] = remain - inout_border[SLIM_STYLE_LEFT];
		inout_padding[SLIM_STYLE_LEFT] = inout_padding[SLIM_STYLE_RIGHT] = 0;
		inout_margin[SLIM_STYLE_LEFT] = inout_margin[SLIM_STYLE_RIGHT] = 0;
	} else {
		remain -= basement;
		basement = inout_padding[SLIM_STYLE_LEFT] + inout_padding[SLIM_STYLE_RIGHT];
		if ((basement > 0) && (remain < basement)) {
			/* width can be adjusted by padding adjustment */
			inout_padding[SLIM_STYLE_LEFT] = remain * inout_padding[SLIM_STYLE_LEFT]/basement;
			inout_padding[SLIM_STYLE_RIGHT] = remain - inout_padding[SLIM_STYLE_LEFT];
			inout_margin[SLIM_STYLE_LEFT] = inout_margin[SLIM_STYLE_RIGHT] = 0;
		} else {
			remain -= basement;
			basement = inout_margin[SLIM_STYLE_LEFT] + inout_margin[SLIM_STYLE_RIGHT];
			if ((basement > 0) && (remain < basement)) {
				/* width can be adjusted by margin adjustment */
				inout_margin[SLIM_STYLE_LEFT] = remain * inout_margin[SLIM_STYLE_LEFT]/basement;
				inout_margin[SLIM_STYLE_RIGHT] = remain - inout_margin[SLIM_STYLE_LEFT];
			} else {
				goto compare_width;
			}
		}
	}
	if (TPageEditor_BrowserPref(self)->fDisplayCompact) {
		/* if need any adjustment and pref is compact, ignore all */
		inout_margin[SLIM_STYLE_LEFT] = inout_margin[SLIM_STYLE_RIGHT] = 0;
		inout_padding[SLIM_STYLE_LEFT] = inout_padding[SLIM_STYLE_RIGHT] = 0;
	}

compare_width:
	adjust_width = in_width100 - (
		inout_margin[SLIM_STYLE_LEFT] + inout_margin[SLIM_STYLE_RIGHT]
		+ inout_padding[SLIM_STYLE_LEFT] + inout_padding[SLIM_STYLE_RIGHT]
		+ inout_border[SLIM_STYLE_LEFT] + inout_border[SLIM_STYLE_RIGHT]);
	if (!in_width_is_auto) {
		if (adjust_width > in_width)
			adjust_width = in_width;
	}
	return adjust_width;
}

static slim_bool
PageEditor_PrepareDimensionInfo(TEditorDimensionInfo *self, slim_int in_base_width, slim_int in_base_height)
{
	slim_int i;
	slim_bool use_base = slim_false;

	for (i = 0; i < SLIM_STYLE_EDGES; i++){
		if (self->fBorderStyle[i].fEnum == SLIM_STYLE_ENUM_NONE
				|| self->fBorderStyle[i].fEnum == SLIM_STYLE_ENUM_HIDDEN){
			self->fBorderWidth[i].fEnum = SLIM_STYLE_ENUM_ANON;
			self->fBorderWidth[i].u.Integer = 0;
		}
		if ((self->fMargin[i].fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT){
			PageEditor_AdjustPercentTuple(&self->fMargin[i], in_base_width);
			use_base = slim_true;
		}
		if ((self->fPadding[i].fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT){
			PageEditor_AdjustPercentTuple(&self->fPadding[i], in_base_width);
			use_base = slim_true;
		}
	}

	if ((self->fMinWidth.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT){
		PageEditor_AdjustPercentTuple(&self->fMinWidth, in_base_width);
		use_base = slim_true;
	}
	if ((self->fMaxWidth.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT){
		PageEditor_AdjustPercentTuple(&self->fMaxWidth, in_base_width);
		use_base = slim_true;
	}else if (self->fMaxWidth.fEnum == SLIM_STYLE_ENUM_NONE){
		self->fMaxWidth.fEnum = SLIM_STYLE_ENUM_ANON;
		self->fMaxWidth.fFlag =
			(slim_byte)((self->fMaxWidth.fFlag & ~SLIM_STYLE_UNITMASK) | SLIM_STYLE_UNIT_PX);
		self->fMaxWidth.u.Integer = SLIM_INT_MAX;
	}
	if ((self->fMinHeight.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT){
		PageEditor_AdjustPercentTuple(&self->fMinHeight, in_base_height);
		use_base = slim_true;
	}
	if ((self->fMaxHeight.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT){
		PageEditor_AdjustPercentTuple(&self->fMaxHeight, in_base_height);
		use_base = slim_true;
	}else if (self->fMaxHeight.fEnum == SLIM_STYLE_ENUM_NONE){
		self->fMaxHeight.fEnum = SLIM_STYLE_ENUM_ANON;
		self->fMaxHeight.fFlag =
			(slim_byte)((self->fMaxHeight.fFlag & ~SLIM_STYLE_UNITMASK) | SLIM_STYLE_UNIT_PX);
		self->fMaxHeight.u.Integer = SLIM_INT_MAX;
	}
	if (self->fMaxWidth.u.Integer < self->fMinWidth.u.Integer)
		self->fMaxWidth.u.Integer = self->fMinWidth.u.Integer;
	if (self->fMaxHeight.u.Integer < self->fMinHeight.u.Integer)
		self->fMaxHeight.u.Integer = self->fMinHeight.u.Integer;
	return use_base;
}

static void
PageEditor_CopyInfoDimToXPos(TEditorDimensionInfo *in_dim_info, TEditorPositionInfo *out_x_pos_info)
{
	out_x_pos_info->fFirst = in_dim_info->fLeft;
	out_x_pos_info->fMargin[0] = in_dim_info->fMargin[SLIM_STYLE_LEFT];
	out_x_pos_info->fContentSize = in_dim_info->fWidth;
	out_x_pos_info->fMargin[1] = in_dim_info->fMargin[SLIM_STYLE_RIGHT];
	out_x_pos_info->fLast = in_dim_info->fRight;
}

static void
PageEditor_CopyInfoDimToYPos(TEditorDimensionInfo *in_dim_info, TEditorPositionInfo *out_y_pos_info)
{
	out_y_pos_info->fFirst = in_dim_info->fTop;
	out_y_pos_info->fMargin[0] = in_dim_info->fMargin[SLIM_STYLE_TOP];
	out_y_pos_info->fContentSize = in_dim_info->fHeight;
	out_y_pos_info->fMargin[1] = in_dim_info->fMargin[SLIM_STYLE_BOTTOM];
	out_y_pos_info->fLast = in_dim_info->fBottom;
}

static void
PageEditor_CopyInfoPosToDim(TEditorPositionInfo *in_x_pos_info, TEditorPositionInfo *in_y_pos_info,
							TEditorDimensionInfo *out_dim_info)
{
	out_dim_info->fLeft = in_x_pos_info->fFirst;
	out_dim_info->fMargin[SLIM_STYLE_LEFT] = in_x_pos_info->fMargin[0];
	out_dim_info->fWidth = in_x_pos_info->fContentSize;
	out_dim_info->fMargin[SLIM_STYLE_RIGHT] = in_x_pos_info->fMargin[1];
	out_dim_info->fRight = in_x_pos_info->fLast;

	out_dim_info->fTop = in_y_pos_info->fFirst;
	out_dim_info->fMargin[SLIM_STYLE_TOP] = in_y_pos_info->fMargin[0];
	out_dim_info->fHeight = in_y_pos_info->fContentSize;
	out_dim_info->fMargin[SLIM_STYLE_BOTTOM] = in_y_pos_info->fMargin[1];
	out_dim_info->fBottom = in_y_pos_info->fLast;
}

static void
TPageEditor_AdjustBlockBorderMarginPadding(TPageEditor *self, slim_int in_width_100, slim_bool in_width_is_auto,
										   TEditorDimensionInfo *in_info, TEditorItem_Block *inout_block, TEditorStyle_BlockEx *inout_style_ex)
{
	slim_int w, width, bp;
	if (inout_block->fStyle.fMargin[SLIM_STYLE_LEFT] < 0)
		inout_block->fStyle.fMargin[SLIM_STYLE_LEFT] = 0;
	if (inout_block->fStyle.fMargin[SLIM_STYLE_RIGHT] < 0)
		inout_block->fStyle.fMargin[SLIM_STYLE_RIGHT] = 0;
	
	bp = inout_block->fStyle.fMargin[SLIM_STYLE_LEFT] +
		inout_style_ex->fBorderWidth[SLIM_STYLE_LEFT] +
		inout_style_ex->fPadding[SLIM_STYLE_LEFT] +
		inout_style_ex->fPadding[SLIM_STYLE_RIGHT] +
		inout_style_ex->fBorderWidth[SLIM_STYLE_RIGHT] +
		inout_block->fStyle.fMargin[SLIM_STYLE_RIGHT];
	w = bp + inout_block->fStyle.fWidth;
	if ((in_width_100 >= 0 && w > in_width_100) ||
		(in_width_is_auto && bp > in_width_100 / 2)){ /* Ugh!: / 2 is heuristics */
		width = inout_block->fStyle.fWidth;
		if (in_width_is_auto) {
			TEditorStyle_InlineEx *style_ex;
			slim_int line_height;
			/* Ugh!: the minimum auto width should be more than 1 character width.
			 line height is enough to cover 1 character width even in multibyte character envirionment */
			style_ex = TPageEditor_LocateInlineStyleEx(self, inout_block->fAnonInline);
			line_height = style_ex->fLineHeight;
			TPageEditor_UnlocateInlineStyleEx(self, inout_block->fAnonInline);
			if (width < line_height)
				width = line_height;
			if (bp > in_width_100 / 2)
				bp = in_width_100 / 2;
			if (in_width_100 - bp > inout_style_ex->fMaxWidth)
				bp = in_width_100 - inout_style_ex->fMaxWidth;
		}
		inout_block->fStyle.fWidth = TPageEditor_AdjustBorderMarginPadding(self, in_width_100, in_width_is_auto, width,
			bp, inout_style_ex->fBorderWidth, inout_style_ex->fPadding, inout_block->fStyle.fMargin);
		if (inout_block->fStyle.fWidth > inout_style_ex->fMaxWidth)
			inout_block->fStyle.fWidth = inout_style_ex->fMaxWidth;
	}
}

void
TPageEditor_ComputeBlockWidthAndMargin(TPageEditor *self, TEditorItem_Block *in_block, slim_int in_parent_width,
		slim_int in_block_align, TEditorDimensionInfo *inout_info, slim_bool *inout_width_is_auto)
{
	slim_int autos, w, dl, dr, bp, block_align;
#if 1
	slim_bool ignore_margin_align = slim_false;
	slim_bool ignore_text_align = slim_true;
#else
	slim_bool ignore_margin_align = TPageEditor_HTMLQuirksMode(self);
	slim_bool ignore_text_align = slim_false;
#endif

	/* This function possibly modifies fWidth, fMargin[SLIM_STYLE_LEFT], and fMargin[SLIM_STYLE_RIGHT] */

	SLIM_ASSERT(in_parent_width >= 0);
	autos = 0;
	if (inout_info->fMargin[SLIM_STYLE_RIGHT].fEnum == SLIM_STYLE_ENUM_AUTO) {
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
		if (ignore_margin_align)
			inout_info->fMargin[SLIM_STYLE_RIGHT].u.Integer = 0;
		else
#else
		if (!ignore_margin_align)
#endif
			autos++;
	}
	if (inout_info->fMargin[SLIM_STYLE_LEFT].fEnum == SLIM_STYLE_ENUM_AUTO) {
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
		if (ignore_margin_align)
			inout_info->fMargin[SLIM_STYLE_LEFT].u.Integer = 0;
		else
#else
		if (!ignore_margin_align)
#endif
			autos++;
	}
	if (inout_info->fWidth.u.Integer == -1) {
		autos++;
		*inout_width_is_auto = slim_true;
	}

	bp = inout_info->fBorderWidth[SLIM_STYLE_LEFT].u.Integer
		+ inout_info->fPadding[SLIM_STYLE_LEFT].u.Integer
		+ inout_info->fPadding[SLIM_STYLE_RIGHT].u.Integer
		+ inout_info->fBorderWidth[SLIM_STYLE_RIGHT].u.Integer;
	if (in_block->fBlockFlag & SLIM_EDITOR_BLOCK_BORDER_BOX)
		w = in_parent_width;
	else
		w = in_parent_width - bp;

	switch (autos){
	case 0:
		w -= inout_info->fWidth.u.Integer
			+ inout_info->fMargin[SLIM_STYLE_LEFT].u.Integer
			+ inout_info->fMargin[SLIM_STYLE_RIGHT].u.Integer;
		if (w < 0) {
			block_align = SLIM_STYLE_ENUM_LEFT;
		} else {
			switch (in_block_align) {
			case SLIM_STYLE_ENUM_X_LEFT:
				block_align = SLIM_STYLE_ENUM_LEFT;
				break;
			case SLIM_STYLE_ENUM_X_CENTER:
				block_align = SLIM_STYLE_ENUM_CENTER;
				break;
			case SLIM_STYLE_ENUM_X_RIGHT:
				block_align = SLIM_STYLE_ENUM_RIGHT;
				break;
			case SLIM_STYLE_ENUM_LEFT:
			case SLIM_STYLE_ENUM_CENTER:
			case SLIM_STYLE_ENUM_RIGHT:
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
				if (!ignore_text_align) {
					block_align = in_block_align;
					break;
				}
#endif
				/* fall through */
			default:
				block_align = TPageEditor_ElementStyleClass(self)->fPreference->fTextAlign; /* Ugh!: */
				break;
			}
		}
		switch (block_align){
		case SLIM_STYLE_ENUM_LEFT:
			inout_info->fMargin[SLIM_STYLE_RIGHT].u.Integer += w;
			break;
		case SLIM_STYLE_ENUM_RIGHT:
			inout_info->fMargin[SLIM_STYLE_LEFT].u.Integer += w;
			break;
		case SLIM_STYLE_ENUM_CENTER:
			dl = w / 2; dr = w - dl;
			inout_info->fMargin[SLIM_STYLE_LEFT].u.Integer += dl;
			inout_info->fMargin[SLIM_STYLE_RIGHT].u.Integer += dr;
			break;
		}
		break;
	case 1:
		if (inout_info->fMargin[SLIM_STYLE_RIGHT].fEnum == SLIM_STYLE_ENUM_AUTO){
			inout_info->fMargin[SLIM_STYLE_RIGHT].u.Integer =
				w - inout_info->fMargin[SLIM_STYLE_LEFT].u.Integer - inout_info->fWidth.u.Integer;
		}else if (inout_info->fMargin[SLIM_STYLE_LEFT].fEnum == SLIM_STYLE_ENUM_AUTO){
			inout_info->fMargin[SLIM_STYLE_LEFT].u.Integer =
				w - inout_info->fMargin[SLIM_STYLE_RIGHT].u.Integer - inout_info->fWidth.u.Integer;
		}else{
			inout_info->fWidth.u.Integer =
				w - inout_info->fMargin[SLIM_STYLE_LEFT].u.Integer - inout_info->fMargin[SLIM_STYLE_RIGHT].u.Integer;
		}
		break;
	default:
		if (inout_info->fWidth.u.Integer == -1){
			if (inout_info->fMargin[SLIM_STYLE_RIGHT].fEnum == SLIM_STYLE_ENUM_AUTO)
				inout_info->fMargin[SLIM_STYLE_RIGHT].u.Integer = 0;
			if (inout_info->fMargin[SLIM_STYLE_LEFT].fEnum == SLIM_STYLE_ENUM_AUTO)
				inout_info->fMargin[SLIM_STYLE_LEFT].u.Integer = 0;
			inout_info->fWidth.u.Integer = w
				- inout_info->fMargin[SLIM_STYLE_LEFT].u.Integer
				- inout_info->fMargin[SLIM_STYLE_RIGHT].u.Integer;
		}else{
			w -= inout_info->fWidth.u.Integer;
			inout_info->fMargin[SLIM_STYLE_LEFT].u.Integer = w / 2;
			inout_info->fMargin[SLIM_STYLE_RIGHT].u.Integer = w - inout_info->fMargin[SLIM_STYLE_LEFT].u.Integer;
			/* minus margin correction when centering (IE compatible) */
			if (inout_info->fMargin[SLIM_STYLE_LEFT].u.Integer < 0)
				inout_info->fMargin[SLIM_STYLE_LEFT].u.Integer = 0;
			if (inout_info->fMargin[SLIM_STYLE_RIGHT].u.Integer < 0)
				inout_info->fMargin[SLIM_STYLE_RIGHT].u.Integer = 0;
		}
		break;
	}
	if (in_block->fBlockFlag & SLIM_EDITOR_BLOCK_BORDER_BOX)
		inout_info->fWidth.u.Integer -= bp;
	if (inout_info->fWidth.u.Integer < 0)
		inout_info->fWidth.u.Integer = 0;
}

static slim_int
TPageEditor_CalcHeightPercentBase(TPageEditor *self, slim_pix in_pix, slim_int in_parent_height)
{
	slim_int height;
	TEditorItem *item;
	TEditorItem_TCell *tcell;
	TEditorStyle_BlockEx *style_ex;
	slim_pix pix, tcell_pix;
	slim_int docbase_mbp, last_hscrollbar_height;
	slim_bool br, found_docbase;

	in_pix = TPageEditor_ParentItem(self, in_pix);
	height = -1;

	item = TPageEditor_LocateItem(self, in_pix);
	if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_BLOCK
		&& item->uBlock.fBlockType == SLIM_EDITOR_BOX_TCELL) {
		tcell_pix = TPageEditor_ParentItem(self, in_pix);	/* floatbase */
		tcell_pix = TPageEditor_ParentItem(self, tcell_pix);
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, tcell_pix) == SLIM_EDITOR_TYPEID_TCELL);
		tcell = TPageEditor_LocateItem(self, tcell_pix);
		if ((tcell->fCellFlag & SLIM_TCELL_FLAG_STYLE_HEIGHT_PX) != 0)
			height = tcell->fStyle.fHeight;
		TPageEditor_UnlocateItem(self, tcell_pix);
	}
	TPageEditor_UnlocateItem(self, in_pix);
	if (height >= 0)
		return height;
	if (!TPageEditor_HTMLQuirksMode(self))
		return in_parent_height;

	br = found_docbase = slim_false;
	pix = in_pix;
	docbase_mbp = last_hscrollbar_height = 0;
	while (pix != slim_pix_nil) {
		item = TPageEditor_LocateItem(self, pix);
		switch (item->uObject.fType->fID){
		case SLIM_EDITOR_TYPEID_BLOCK:
			if (item->uBlock.fBlockType == SLIM_EDITOR_BOX_SCELL ||
				item->uBlock.fBlockType == SLIM_EDITOR_BOX_MCELL)
				break;
			if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_DOCBASE) {
				found_docbase = slim_true;
				style_ex = TPageEditor_LocateBlockStyleEx(self, pix);
				docbase_mbp += item->uBlock.fStyle.fMargin[SLIM_STYLE_TOP] + item->uBlock.fStyle.fMargin[SLIM_STYLE_BOTTOM]
					+ style_ex->fBorderWidth[SLIM_STYLE_TOP] + style_ex->fBorderWidth[SLIM_STYLE_BOTTOM]
					+ style_ex->fPadding[SLIM_STYLE_TOP] + style_ex->fPadding[SLIM_STYLE_BOTTOM];
				if ((item->uBlock.fBlockType & SLIM_EDITOR_BOX_OVERFLOWMASK) != SLIM_EDITOR_BOX_OVERFLOW_VISIBLE) {
					docbase_mbp += last_hscrollbar_height;
				}
				TPageEditor_UnlocateBlockStyleEx(self, pix);
			}
			if (item->uBlock.fBlockType == SLIM_EDITOR_BOX_ROOT) {
				height = TPageLayout_RootBlockHeight(TPageEditor_PageLayout(self)) - docbase_mbp;
				/* Ugh!: if scroll is auto, add scroll bar width */
				if (height < 0)
					height = 0;
				br = slim_true;
			} else if (!(item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_AUTOWIDTH)) {
				style_ex = TPageEditor_LocateBlockStyleEx(self, pix);
				if (style_ex->fHeight >= 0 || style_ex->fOriginHeight >= 0) {
					if (style_ex->fHeight >= 0) {
						height = item->uBlock.fRect.fHeight
								- style_ex->fBorderWidth[SLIM_STYLE_TOP] - style_ex->fBorderWidth[SLIM_STYLE_BOTTOM]
								- style_ex->fPadding[SLIM_STYLE_TOP] - style_ex->fPadding[SLIM_STYLE_BOTTOM];
					} else {
						height = style_ex->fOriginHeight;
						if (height > style_ex->fMaxHeight)
							height = style_ex->fMaxHeight;
						if (height < style_ex->fMinHeight)
							height = style_ex->fMinHeight;
					}
					if ((item->uBlock.fBlockType & SLIM_EDITOR_BOX_OVERFLOWMASK) != SLIM_EDITOR_BOX_OVERFLOW_VISIBLE) {
						height -= last_hscrollbar_height;
					}
					if (height < 0)
						height = 0;
					br = slim_true;
				}
				TPageEditor_UnlocateBlockStyleEx(self, pix);
			}
			break;
		case SLIM_EDITOR_TYPEID_FLOATBASE:
			if (SLIM_EDITOR_FLOATBASE_ISABSOLUTE(&item->uFloatBase) ||
				SLIM_EDITOR_FLOATBASE_HASFIXEDPOS(&item->uFloatBase) ||
				SLIM_EDITOR_FLOATBASE_ISTABLECELL(&item->uFloatBase) ||
				SLIM_EDITOR_FLOATBASE_ISTABLECAPTION(&item->uFloatBase)) {
				br = slim_true;
			} else if (!found_docbase &&
				!SLIM_EDITOR_FLOATBASE_ISSCROLL(&item->uFloatBase) &&
				!SLIM_EDITOR_FLOATBASE_ISMARQUEE(&item->uFloatBase)) {
				br = slim_true;
			}
			break;
		case SLIM_EDITOR_TYPEID_SCROLL:
		case SLIM_EDITOR_TYPEID_MARQUEE:
			if (item->uScroll.fScrollFlag & SLIM_EDITOR_SCROLL_HSCROLLBAR) {
				last_hscrollbar_height = TPageEditor_OverflowHScrollBarHeight(self);
			} else {
				last_hscrollbar_height = 0;
			}
			break;
		default:
			break;
		}
		TPageEditor_UnlocateItem(self, pix);
		if (br)
			break;
		pix = TPageEditor_ParentItem(self, pix);
	}
	return height;
}

static void			
TPageEditor_ComputeBlockHeight(TPageEditor *self, slim_pix in_block_pix, TEditorItem_Block *in_block,
							   slim_bool in_normal_block, slim_int in_parent_height,
							   TEditorDimensionInfo *in_info, TEditorStyle_BlockEx *out_style_ex)
{
	slim_int parent_height;
	
	parent_height = in_parent_height;
	if (in_normal_block) {
		if ((in_info->fHeight.fEnum != SLIM_STYLE_ENUM_AUTO &&
				(in_info->fHeight.fFlag    & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT)
			|| ((in_info->fMinHeight.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT)
			|| ((in_info->fMaxHeight.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT)) {
			parent_height = TPageEditor_CalcHeightPercentBase(self, in_block_pix, in_parent_height);
		}
	}

	if (in_info->fHeight.fEnum == SLIM_STYLE_ENUM_AUTO){
		out_style_ex->fHeight = -1;
	}else if ((in_info->fHeight.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT){
		if (parent_height < 0) {
			out_style_ex->fHeight = -1;
		} else {
			out_style_ex->fHeight = slim_www_adjust_coord2(parent_height,
				SLIM_DECIMAL_FIXED_POINT_NUMER(in_info->fHeight.u.Float),
				100 * SLIM_DECIMAL_FIXED_POINT_DENOM(in_info->fHeight.u.Float));
		}
	}else{
		out_style_ex->fHeight = in_info->fHeight.u.Integer;
	}
	if ((in_info->fMinHeight.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT){
		if (parent_height < 0) {
			out_style_ex->fMinHeight = 0;
		} else {
			out_style_ex->fMinHeight = slim_www_adjust_coord2(parent_height,
				SLIM_DECIMAL_FIXED_POINT_NUMER(in_info->fMinHeight.u.Float),
				100 * SLIM_DECIMAL_FIXED_POINT_DENOM(in_info->fMinHeight.u.Float));
		}
	}else{
		out_style_ex->fMinHeight = in_info->fMinHeight.u.Integer;
	}
	if ((in_info->fMaxHeight.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT){
		if (parent_height < 0) {
			out_style_ex->fMaxHeight = SLIM_INT_MAX;
		} else {
			out_style_ex->fMaxHeight = slim_www_adjust_coord2(parent_height,
				SLIM_DECIMAL_FIXED_POINT_NUMER(in_info->fMaxHeight.u.Float),
				100 * SLIM_DECIMAL_FIXED_POINT_DENOM(in_info->fMaxHeight.u.Float));
		}
	}else{
		out_style_ex->fMaxHeight = in_info->fMaxHeight.u.Integer;
	}
	if (in_block->fBlockFlag & SLIM_EDITOR_BLOCK_BORDER_BOX) {
		if (out_style_ex->fHeight > 0) {
			out_style_ex->fHeight -=
				out_style_ex->fBorderWidth[SLIM_STYLE_TOP]  + out_style_ex->fBorderWidth[SLIM_STYLE_BOTTOM] +
				out_style_ex->fPadding[SLIM_STYLE_TOP] + out_style_ex->fPadding[SLIM_STYLE_BOTTOM];
			if (out_style_ex->fHeight < 0)
				out_style_ex->fHeight = 0;
		}
		if (out_style_ex->fMinHeight > 0) {
			out_style_ex->fMinHeight -=
				out_style_ex->fBorderWidth[SLIM_STYLE_TOP]  + out_style_ex->fBorderWidth[SLIM_STYLE_BOTTOM] +
				out_style_ex->fPadding[SLIM_STYLE_TOP] + out_style_ex->fPadding[SLIM_STYLE_BOTTOM];
			if (out_style_ex->fMinHeight < 0)
				out_style_ex->fMinHeight = 0;
		}
		if (out_style_ex->fMaxHeight > 0 && out_style_ex->fMaxHeight != SLIM_INT_MAX) {
			out_style_ex->fMaxHeight -=
				out_style_ex->fBorderWidth[SLIM_STYLE_TOP]  + out_style_ex->fBorderWidth[SLIM_STYLE_BOTTOM] +
				out_style_ex->fPadding[SLIM_STYLE_TOP] + out_style_ex->fPadding[SLIM_STYLE_BOTTOM];
			if (out_style_ex->fMaxHeight < 0)
				out_style_ex->fMaxHeight = 0;
		}
	}

	out_style_ex->fOriginHeight = out_style_ex->fHeight;
	if (in_block->fBlockFlag & SLIM_EDITOR_BLOCK_HR)
		return;
	TPageEditor_AdjustBlockHeightPolicy(self, in_block, &out_style_ex->fHeight,
		&out_style_ex->fMinHeight, &out_style_ex->fMaxHeight);
}

void
TPageEditor_AdjustBlockWidthPolicy(TPageEditor *self, slim_int *inout_width,
								   slim_int *inout_min_width, slim_int *inout_max_width)
{
	slim_int policy;

	policy = TBrowserPane_BlockWidthPolicy(self->fPane);
	switch (policy) {
	case SLIM_PREF_BLOCKWIDTHPOLICY_STRETCH:
		if (*inout_min_width < *inout_width)
			*inout_min_width = *inout_width;
		*inout_width = -1;
		*inout_max_width = SLIM_INT_MAX;
		break;
	default:
		break;
	}
}

void
TPageEditor_AdjustBlockHeightPolicy(TPageEditor *self, TEditorItem_Block *in_block, slim_int *inout_height,
									slim_int *inout_min_height, slim_int *inout_max_height)
{
	slim_int policy;

	policy = TBrowserPane_BlockHeightPolicy(self->fPane);
	/*
		(height,min-height,max-height)	NORMAL				FIT			STRETCH
		(auto,   0, none)				auto				auto		auto
		(auto,   0,  > 0)				auto (upper bound)	auto		auto
		(auto,   0,    0)				0					0			0
		(auto, > 0, none)				auto (lower bound)	auto		auto (lower bound)
		(auto, > 0,  > 0)				auto (up/lw bound)	auto		auto (lower bound)
		(auto, > 0,    0)				> 0					auto		auto (lower bound)
		(   0,   0, none)				0					0			0
		(   0,   0,  > 0)				0					0			0
		(   0,   0,    0)				0					0			0
		(   0, > 0, none)				> 0					auto		auto (lower bound)
		(   0, > 0,  > 0)				> 0					auto		auto (lower bound)
		(   0, > 0,    0)				> 0					auto		auto (lower bound)
		( > 0,   0, none)				> 0					auto		auto (lower bound)
		( > 0,   0,  > 0)				> 0					auto		auto (lower bound)
		( > 0,   0,    0)				0					0			0
		( > 0, > 0, none)				> 0					auto		auto (lower bound)
		( > 0, > 0,  > 0)				> 0					auto		auto (lower bound)
		( > 0, > 0,    0)				> 0					auto		auto (lower bound)
	*/
	switch (policy) {
	case SLIM_PREF_BLOCKHEIGHTPOLICY_HYBRID:
		if (in_block && (in_block->fBlockFlag & SLIM_EDITOR_BLOCK_SPECIFIED_BGIMG))
			goto stretch;
		/* through */
	case SLIM_PREF_BLOCKHEIGHTPOLICY_FIT:
		if (*inout_min_height > 0 ||
			(*inout_height > 0 && *inout_max_height > 0)) {
			*inout_height = -1;
			*inout_min_height = 0;
			*inout_max_height = SLIM_INT_MAX;
		} else if (*inout_max_height > 0) {
			*inout_max_height = SLIM_INT_MAX;
		}
		break;
	case SLIM_PREF_BLOCKHEIGHTPOLICY_STRETCH:
stretch:
		if (*inout_min_height > 0 ||
			(*inout_height > 0 && *inout_max_height > 0)) {
			if (*inout_min_height < *inout_height)
				*inout_min_height = *inout_height;
			*inout_height = -1;
			*inout_max_height = SLIM_INT_MAX;
		} else if (*inout_max_height > 0) {
			*inout_max_height = SLIM_INT_MAX;
		}
		break;
	default:
		break;
	}
}

void
TPageEditor_RestrictBlockMarginPadding(TPageEditor *self, TElementStyleReader *in_reader,
	TEditorItem_Block *in_block, slim_int *inout_margin, slim_int *inout_padding,
	TEditorDimensionInfo *inout_info)
{
	TStyleTuple_Scalar *tuple, scalar;
	slim_int margin_first, margin_last, padding_first, padding_last;
	slim_int marker_pos, marker_type, numer, denom, unit, direction;
	slim_pix page_font_pix;
	TPageFont *page_font;

	if (TBrowserPane_RestrictVSpace(self->fPane)) {
		margin_first = margin_last = padding_first = padding_last = 0;
		if (in_block) {
			tuple = TElementStyleReader_FindTuple(in_reader, SLIM_STYLE_NAME_X_MAX_MARGIN_TOP);
			if (tuple)
				margin_first = tuple->u.Integer;
			tuple = TElementStyleReader_FindTuple(in_reader, SLIM_STYLE_NAME_X_MAX_MARGIN_BOTTOM);
			if (tuple)
				margin_last = tuple->u.Integer;
			tuple = TElementStyleReader_FindTuple(in_reader, SLIM_STYLE_NAME_X_MAX_PADDING_TOP);
			if (tuple)
				padding_first = tuple->u.Integer;
			tuple = TElementStyleReader_FindTuple(in_reader, SLIM_STYLE_NAME_X_MAX_PADDING_BOTTOM);
			if (tuple)
				padding_last = tuple->u.Integer;
		}
		if (inout_margin) {
			if (inout_margin[SLIM_STYLE_TOP] <= 0)
				inout_margin[SLIM_STYLE_TOP] = 0;
			else if (inout_margin[SLIM_STYLE_TOP] > margin_first)
				inout_margin[SLIM_STYLE_TOP] = margin_first;
			if (inout_margin[SLIM_STYLE_BOTTOM] <= 0)
				inout_margin[SLIM_STYLE_BOTTOM] = 0;
			else if (inout_margin[SLIM_STYLE_BOTTOM] > margin_last)
				inout_margin[SLIM_STYLE_BOTTOM] = margin_last;
		}
		if (inout_padding) {
			if (inout_padding[SLIM_STYLE_TOP] <= 0)
				inout_padding[SLIM_STYLE_TOP] = 0;
			else if (inout_padding[SLIM_STYLE_TOP] > padding_first)
				inout_padding[SLIM_STYLE_TOP] = padding_first;
			if (inout_padding[SLIM_STYLE_BOTTOM] <= 0)
				inout_padding[SLIM_STYLE_BOTTOM] = 0;
			else if (inout_padding[SLIM_STYLE_BOTTOM] > padding_last)
				inout_padding[SLIM_STYLE_BOTTOM] = padding_last;
		}
		if (inout_info) {
			if (inout_info->fMargin[SLIM_STYLE_TOP].fEnum != SLIM_STYLE_ENUM_AUTO) {
				if (inout_info->fMargin[SLIM_STYLE_TOP].u.Integer <= 0)
					inout_info->fMargin[SLIM_STYLE_TOP].u.Integer = 0;
				else if (inout_info->fMargin[SLIM_STYLE_TOP].u.Integer > margin_first)
					inout_info->fMargin[SLIM_STYLE_TOP].u.Integer = margin_first;
			}
			if (inout_info->fMargin[SLIM_STYLE_BOTTOM].fEnum != SLIM_STYLE_ENUM_AUTO) {
				if (inout_info->fMargin[SLIM_STYLE_BOTTOM].u.Integer <= 0)
					inout_info->fMargin[SLIM_STYLE_BOTTOM].u.Integer = 0;
				else if (inout_info->fMargin[SLIM_STYLE_BOTTOM].u.Integer > margin_last)
					inout_info->fMargin[SLIM_STYLE_BOTTOM].u.Integer = margin_last;
			}
			if (inout_info->fPadding[SLIM_STYLE_TOP].fEnum != SLIM_STYLE_ENUM_AUTO) {
				if (inout_info->fPadding[SLIM_STYLE_TOP].u.Integer <= 0)
					inout_info->fPadding[SLIM_STYLE_TOP].u.Integer = 0;
				else if (inout_info->fPadding[SLIM_STYLE_TOP].u.Integer > padding_first)
					inout_info->fPadding[SLIM_STYLE_TOP].u.Integer = padding_first;
			}
			if (inout_info->fPadding[SLIM_STYLE_BOTTOM].fEnum != SLIM_STYLE_ENUM_AUTO) {
				if (inout_info->fPadding[SLIM_STYLE_BOTTOM].u.Integer <= 0)
					inout_info->fPadding[SLIM_STYLE_BOTTOM].u.Integer = 0;
				else if (inout_info->fPadding[SLIM_STYLE_BOTTOM].u.Integer > padding_last)
					inout_info->fPadding[SLIM_STYLE_BOTTOM].u.Integer = padding_last;
			}
		}
	}
	if (TBrowserPane_RestrictHSpace(self->fPane)) {
		margin_first = margin_last = padding_first = padding_last = 0;
		if (in_block) {
			tuple = TElementStyleReader_FindTuple(in_reader, SLIM_STYLE_NAME_X_MAX_MARGIN_LEFT);
			if (tuple)
				margin_first = tuple->u.Integer;
			tuple = TElementStyleReader_FindTuple(in_reader, SLIM_STYLE_NAME_X_MAX_MARGIN_RIGHT);
			if (tuple)
				margin_last = tuple->u.Integer;
			tuple = TElementStyleReader_FindTuple(in_reader, SLIM_STYLE_NAME_X_MAX_PADDING_LEFT);
			if (tuple)
				padding_first = tuple->u.Integer;
			tuple = TElementStyleReader_FindTuple(in_reader, SLIM_STYLE_NAME_X_MAX_PADDING_RIGHT);
			if (tuple)
				padding_last = tuple->u.Integer;
		}
		if (inout_margin) {
			if (inout_margin[SLIM_STYLE_LEFT] <= 0)
				inout_margin[SLIM_STYLE_LEFT] = 0;
			else if (inout_margin[SLIM_STYLE_LEFT] > margin_first)
				inout_margin[SLIM_STYLE_LEFT] = margin_first;
			if (inout_margin[SLIM_STYLE_RIGHT] <= 0)
				inout_margin[SLIM_STYLE_RIGHT] = 0;
			else if (inout_margin[SLIM_STYLE_RIGHT] > margin_last)
				inout_margin[SLIM_STYLE_RIGHT] = margin_last;
		}
		if (inout_padding) {
			if (inout_padding[SLIM_STYLE_LEFT] <= 0)
				inout_padding[SLIM_STYLE_LEFT] = 0;
			else if (inout_padding[SLIM_STYLE_LEFT] > padding_first)
				inout_padding[SLIM_STYLE_LEFT] = padding_first;
			if (inout_padding[SLIM_STYLE_RIGHT] <= 0)
				inout_padding[SLIM_STYLE_RIGHT] = 0;
			else if (inout_padding[SLIM_STYLE_RIGHT] > padding_last)
				inout_padding[SLIM_STYLE_RIGHT] = padding_last;
		}
		if (inout_info) {
			if (inout_info->fMargin[SLIM_STYLE_LEFT].fEnum != SLIM_STYLE_ENUM_AUTO) {
				if (inout_info->fMargin[SLIM_STYLE_LEFT].u.Integer <= 0)
					inout_info->fMargin[SLIM_STYLE_LEFT].u.Integer = 0;
				else if (inout_info->fMargin[SLIM_STYLE_LEFT].u.Integer > margin_first)
					inout_info->fMargin[SLIM_STYLE_LEFT].u.Integer = margin_first;
			}
			if (inout_info->fMargin[SLIM_STYLE_RIGHT].fEnum != SLIM_STYLE_ENUM_AUTO) {
				if (inout_info->fMargin[SLIM_STYLE_RIGHT].u.Integer <= 0)
					inout_info->fMargin[SLIM_STYLE_RIGHT].u.Integer = 0;
				else if (inout_info->fMargin[SLIM_STYLE_RIGHT].u.Integer > margin_last)
					inout_info->fMargin[SLIM_STYLE_RIGHT].u.Integer = margin_last;
			}
			if (inout_info->fPadding[SLIM_STYLE_LEFT].fEnum != SLIM_STYLE_ENUM_AUTO) {
				if (inout_info->fPadding[SLIM_STYLE_LEFT].u.Integer <= 0)
					inout_info->fPadding[SLIM_STYLE_LEFT].u.Integer = 0;
				else if (inout_info->fPadding[SLIM_STYLE_LEFT].u.Integer > padding_first)
					inout_info->fPadding[SLIM_STYLE_LEFT].u.Integer = padding_first;
			}
			if (inout_info->fPadding[SLIM_STYLE_RIGHT].fEnum != SLIM_STYLE_ENUM_AUTO) {
				if (inout_info->fPadding[SLIM_STYLE_RIGHT].u.Integer <= 0)
					inout_info->fPadding[SLIM_STYLE_RIGHT].u.Integer = 0;
				else if (inout_info->fPadding[SLIM_STYLE_RIGHT].u.Integer > padding_last)
					inout_info->fPadding[SLIM_STYLE_RIGHT].u.Integer = padding_last;
			}
		}

		if (in_block != slim_nil &&
			(in_block->fBlockFlag & SLIM_EDITOR_BLOCK_LISTITEM)) {
			marker_pos = TElementStyleReader_ListStylePosition(in_reader);
			if (marker_pos == SLIM_STYLE_ENUM_OUTSIDE) {
				marker_type = TElementStyleReader_ListStyleType(in_reader);
				switch (marker_type) {
				case SLIM_STYLE_ENUM_NONE:
					numer = self->fClass->fCompactStylePref->fNoneListItemMargin;
					denom = self->fClass->fCompactStylePref->fNoneListItemMarginDenom;
					unit = self->fClass->fCompactStylePref->fNoneListItemMarginUnit;
					break;
				case SLIM_STYLE_ENUM_CIRCLE:
				case SLIM_STYLE_ENUM_DISC:
				case SLIM_STYLE_ENUM_SQUARE:
					numer = self->fClass->fCompactStylePref->fSymbolListItemMargin;
					denom = self->fClass->fCompactStylePref->fSymbolListItemMarginDenom;
					unit = self->fClass->fCompactStylePref->fSymbolListItemMarginUnit;
					break;
				default:
					numer = self->fClass->fCompactStylePref->fNumericListItemMargin;
					denom = self->fClass->fCompactStylePref->fNumericListItemMarginDenom;
					unit = self->fClass->fCompactStylePref->fNumericListItemMarginUnit;
					break;
				}
				direction = TElementStyleReader_Direction(in_reader);
				if (direction == SLIM_STYLE_ENUM_RTL)
					scalar.fName = SLIM_STYLE_NAME_MARGIN_RIGHT;
				else
					scalar.fName = SLIM_STYLE_NAME_MARGIN_LEFT;
				scalar.fEnum = SLIM_STYLE_ENUM_ANON;
				scalar.fFlag = (slim_byte)unit;
				if (denom == 0) {
					scalar.fType = SLIM_STYLE_TUPLE_INTEGER;
					scalar.u.Integer = numer;
				} else {
					scalar.fType = SLIM_STYLE_TUPLE_FLOAT;
					scalar.u.Float = SLIM_DECIMAL_FIXED_POINT(numer, denom);
				}
				page_font_pix = TElementStyleReader_PageFont(in_reader);
				page_font = TPageDepot_LocateItem(TPageEditor_PageDepot(self), page_font_pix);
				TPageEditor_AdjustEmExPxPercent(self, &scalar, page_font);
				TPageDepot_UnlocateItem(TPageEditor_PageDepot(self), page_font_pix);
				if (scalar.fName == SLIM_STYLE_NAME_MARGIN_RIGHT) {
					if (inout_margin &&
						inout_margin[SLIM_STYLE_RIGHT] < scalar.u.Integer) {
						inout_margin[SLIM_STYLE_RIGHT] = scalar.u.Integer;
					}
					if (inout_info &&
						inout_info->fMargin[SLIM_STYLE_RIGHT].fEnum != SLIM_STYLE_ENUM_AUTO &&
						inout_info->fMargin[SLIM_STYLE_RIGHT].u.Integer < scalar.u.Integer) {
						inout_info->fMargin[SLIM_STYLE_RIGHT].u.Integer = scalar.u.Integer;
					}
				} else {
					if (inout_margin &&
						inout_margin[SLIM_STYLE_LEFT] < scalar.u.Integer) {
						inout_margin[SLIM_STYLE_LEFT] = scalar.u.Integer;
					}
					if (inout_info &&
						inout_info->fMargin[SLIM_STYLE_LEFT].fEnum != SLIM_STYLE_ENUM_AUTO &&
						inout_info->fMargin[SLIM_STYLE_LEFT].u.Integer < scalar.u.Integer) {
						inout_info->fMargin[SLIM_STYLE_LEFT].u.Integer = scalar.u.Integer;
					}
				}
			}
		}
	}
}

/*
	calc dimension of a block-level, non-replaced element in normal flow
		(based on W3C REC-CSS2-19980512: 10.3.3 and 10.6.3)
*/
static void
TPageEditor_ComputeBlockDimension(TPageEditor *self, TElementStyleReader *in_reader,
		slim_pix in_block_pix, TEditorItem_Block *in_block, TEditorStyle_BlockEx *in_style_ex,
		slim_int in_parent_width, slim_int in_avail_width, slim_int in_parent_height, slim_int in_text_align)
{
	TEditorDimensionInfo info;
	slim_int parent_block_align, i;
	slim_bool width_is_auto;
	TStyleTuple_Scalar margin_left_save, margin_right_save;

	TEditorDimensionInfo_InitByTuple(&info, in_reader->fBuf, TBrowserPane_Mag(self->fPane));
	PageEditor_PrepareDimensionInfo(&info, in_parent_width, in_parent_height);
	TPageEditor_RestrictBlockMarginPadding(self, in_reader, in_block, slim_nil, slim_nil, &info);

	width_is_auto = slim_false;
	parent_block_align = in_text_align;

	if ((info.fWidth.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT) {
		PageEditor_AdjustPercentTuple(&info.fWidth, in_parent_width);
	} else if (info.fWidth.fEnum == SLIM_STYLE_ENUM_AUTO) {
		info.fWidth.u.Integer = -1;
	}
	TPageEditor_AdjustBlockWidthPolicy(self,
		&info.fWidth.u.Integer, &info.fMinWidth.u.Integer, &info.fMaxWidth.u.Integer);

	/* horizontal dimension adjustment */
	margin_left_save = info.fMargin[SLIM_STYLE_LEFT];
	margin_right_save = info.fMargin[SLIM_STYLE_RIGHT];
	TPageEditor_ComputeBlockWidthAndMargin(self, in_block, in_avail_width, parent_block_align, &info, &width_is_auto);
	if (info.fWidth.u.Integer < info.fMinWidth.u.Integer || info.fWidth.u.Integer > info.fMaxWidth.u.Integer){
		/* should recalculate width and margins */
		width_is_auto = slim_false;
		info.fMargin[SLIM_STYLE_LEFT] = margin_left_save;
		info.fMargin[SLIM_STYLE_RIGHT] = margin_right_save;
		if (info.fWidth.u.Integer < info.fMinWidth.u.Integer)
			info.fWidth = info.fMinWidth;
		else
			info.fWidth = info.fMaxWidth;
		TPageEditor_ComputeBlockWidthAndMargin(self, in_block, in_avail_width, parent_block_align, &info, &width_is_auto);
		if (info.fWidth.u.Integer > info.fMaxWidth.u.Integer)
			width_is_auto = slim_false;
	}

	/* vertical dimension adjustment */
	if (info.fMargin[SLIM_STYLE_TOP].fEnum == SLIM_STYLE_ENUM_AUTO)
		info.fMargin[SLIM_STYLE_TOP].u.Integer = 0;
	if (info.fMargin[SLIM_STYLE_BOTTOM].fEnum == SLIM_STYLE_ENUM_AUTO)
		info.fMargin[SLIM_STYLE_BOTTOM].u.Integer = 0;

	/* return value */
	for (i = 0; i < SLIM_STYLE_EDGES; i++){
		in_block->fStyle.fMargin[i] = info.fMargin[i].u.Integer;				
		in_style_ex->fBorderWidth[i] = info.fBorderWidth[i].u.Integer;
		in_style_ex->fPadding[i] = info.fPadding[i].u.Integer;
	}
	if (in_block->fBlockFlag & SLIM_EDITOR_BLOCK_IMPLICIT_MARGIN) {
		if (TPageEditor_HTMLQuirksMode(self)) {
			if ((info.fMargin[SLIM_STYLE_TOP].fFlag & SLIM_STYLE_TYPEMASK) == SLIM_STYLE_TYPE_DEFAULT)
				in_block->fBlockFlag |= SLIM_EDITOR_BLOCK_IMPLICIT_MARGIN_TOP;
			else
				in_block->fBlockFlag &= ~SLIM_EDITOR_BLOCK_IMPLICIT_MARGIN_TOP;
			if ((info.fMargin[SLIM_STYLE_BOTTOM].fFlag & SLIM_STYLE_TYPEMASK) == SLIM_STYLE_TYPE_DEFAULT)
				in_block->fBlockFlag |= SLIM_EDITOR_BLOCK_IMPLICIT_MARGIN_BOTTOM;
			else
				in_block->fBlockFlag &= ~SLIM_EDITOR_BLOCK_IMPLICIT_MARGIN_BOTTOM;
		} else {
			in_block->fBlockFlag &= ~(SLIM_EDITOR_BLOCK_IMPLICIT_MARGIN_TOP|SLIM_EDITOR_BLOCK_IMPLICIT_MARGIN_BOTTOM);
		}
	}
	in_block->fStyle.fWidth = info.fWidth.u.Integer;
	in_style_ex->fMaxWidth = info.fMaxWidth.u.Integer;
	in_style_ex->fMinWidth = info.fMinWidth.u.Integer;

	/* horizontal dimenjion adjustment */
	if (TBrowserPane_IsFitIntoPane(self->fPane)){
		TPageEditor_AdjustBlockBorderMarginPadding(self, in_avail_width, width_is_auto, &info, in_block, in_style_ex);
	}

	TPageEditor_ComputeBlockHeight(self, in_block_pix, in_block, slim_true,
		in_parent_height, &info, in_style_ex);
	SLIM_DP(("########### height %d",in_style_ex->fHeight));
}

/*
	calc dimension of a floating, non-replaced element
		(based on W3C REC-CSS2-19980512: 10.3.5 and 10.6.3)
*/
static void
TPageEditor_ComputeFloatBlockDimension(TPageEditor *self, TElementStyleReader *in_reader,
	slim_pix in_block_pix, TEditorItem_Block *in_block, TEditorStyle_BlockEx *in_style_ex,
	slim_int in_parent_width, slim_int in_parent_height)
{
	TEditorDimensionInfo info;
	slim_int i, preferred_min_width, preferred_width;
	slim_bool width_is_auto;
	slim_pix fb_pix;
	TEditorItem_FloatBase *fb;
	TEditorItem *mark;

	TEditorDimensionInfo_InitByTuple(&info, in_reader->fBuf, TBrowserPane_Mag(self->fPane));
	PageEditor_PrepareDimensionInfo(&info, in_parent_width, in_parent_height);
	TPageEditor_RestrictBlockMarginPadding(self, in_reader, in_block, slim_nil, slim_nil, &info);

	if (info.fMargin[SLIM_STYLE_RIGHT].fEnum == SLIM_STYLE_ENUM_AUTO)
		info.fMargin[SLIM_STYLE_RIGHT].u.Integer = 0;
	if (info.fMargin[SLIM_STYLE_LEFT].fEnum == SLIM_STYLE_ENUM_AUTO)
		info.fMargin[SLIM_STYLE_LEFT].u.Integer = 0;
	if (info.fMargin[SLIM_STYLE_TOP].fEnum == SLIM_STYLE_ENUM_AUTO)
		info.fMargin[SLIM_STYLE_TOP].u.Integer = 0;
	if (info.fMargin[SLIM_STYLE_BOTTOM].fEnum == SLIM_STYLE_ENUM_AUTO)
		info.fMargin[SLIM_STYLE_BOTTOM].u.Integer = 0;

	if ((info.fWidth.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT) {
		PageEditor_AdjustPercentTuple(&info.fWidth, in_parent_width);
	} else if (info.fWidth.fEnum == SLIM_STYLE_ENUM_AUTO) {
		info.fWidth.u.Integer = -1;
	}
	TPageEditor_AdjustBlockWidthPolicy(self,
		&info.fWidth.u.Integer, &info.fMinWidth.u.Integer, &info.fMaxWidth.u.Integer);
	if (info.fWidth.u.Integer == -1) {
		width_is_auto = slim_true;
		fb_pix = TPageEditor_ParentItem(self, in_block_pix);
		fb = TPageEditor_LocateItem(self, fb_pix);
		mark = TPageEditor_LocateItem(self, fb->fMark);
		switch(mark->uObject.fType->fID) {
		case SLIM_EDITOR_TYPEID_FLOATMARK:
			preferred_min_width = mark->uFloatMark.fMinWidth;
			preferred_width = mark->uFloatMark.fMaxWidth;
			break;
		case SLIM_EDITOR_TYPEID_INLINEBLOCKMARK:
			preferred_min_width = mark->uInlineBlockMark.fMinWidth;
			preferred_width = mark->uInlineBlockMark.fMaxWidth;
			break;
		default:
			preferred_min_width = 0;
			preferred_width = 0;
			SLIM_ASSERT(slim_false);
			break;
		}
		if (fb->fFlag & SLIM_EDITOR_FLOATBASE_EXPANDWIDTH)
			preferred_width = SLIM_INT_MAX;
		TPageEditor_UnlocateItem(self, fb->fMark);
		TPageEditor_UnlocateItem(self, fb_pix);

		info.fWidth.u.Integer = SLIM_MAX(preferred_min_width, in_parent_width);
		if (info.fWidth.u.Integer > preferred_width)
			info.fWidth.u.Integer = preferred_width;
		info.fWidth.u.Integer -= info.fMargin[SLIM_STYLE_LEFT].u.Integer + info.fMargin[SLIM_STYLE_RIGHT].u.Integer;
		if (!(in_block->fBlockFlag & SLIM_EDITOR_BLOCK_BORDER_BOX)) {
			info.fWidth.u.Integer -= info.fBorderWidth[SLIM_STYLE_LEFT].u.Integer + info.fPadding[SLIM_STYLE_LEFT].u.Integer +
				info.fBorderWidth[SLIM_STYLE_RIGHT].u.Integer + info.fPadding[SLIM_STYLE_RIGHT].u.Integer;
		}
		if (info.fWidth.u.Integer < 0)
			info.fWidth.u.Integer = 0;
	} else {
		width_is_auto = slim_false;
	}

	if (info.fWidth.u.Integer < info.fMinWidth.u.Integer)
		info.fWidth.u.Integer = info.fMinWidth.u.Integer;
	else if (info.fWidth.u.Integer > info.fMaxWidth.u.Integer)
		info.fWidth.u.Integer = info.fMaxWidth.u.Integer;
	if (in_block->fBlockFlag & SLIM_EDITOR_BLOCK_BORDER_BOX) {
		info.fWidth.u.Integer -=
			info.fBorderWidth[SLIM_STYLE_LEFT].u.Integer + info.fPadding[SLIM_STYLE_LEFT].u.Integer
			+ info.fBorderWidth[SLIM_STYLE_RIGHT].u.Integer + info.fPadding[SLIM_STYLE_RIGHT].u.Integer;
		if (info.fWidth.u.Integer < 0)
			info.fWidth.u.Integer = 0;
	}

	/* return value */
	for (i = 0; i < SLIM_STYLE_EDGES; i++){
		in_block->fStyle.fMargin[i] = info.fMargin[i].u.Integer;
		in_style_ex->fBorderWidth[i] = info.fBorderWidth[i].u.Integer;
		in_style_ex->fPadding[i] = info.fPadding[i].u.Integer;
	}
	in_block->fStyle.fWidth = info.fWidth.u.Integer;
	in_style_ex->fMaxWidth = info.fMaxWidth.u.Integer;
	in_style_ex->fMinWidth = info.fMinWidth.u.Integer;
	
	/* horizontal dimenjion adjustment */
	if (TBrowserPane_IsFitIntoPane(self->fPane)){
		TPageEditor_AdjustBlockBorderMarginPadding(self, in_parent_width, width_is_auto, &info, in_block, in_style_ex);
	}
	
	TPageEditor_ComputeBlockHeight(self, in_block_pix, in_block, slim_false,
		in_parent_height, &info, in_style_ex);
}

static void
TPageEditor_AdjustTableBorderMarginPadding(TPageEditor *self, slim_int in_width_100,
	TEditorItem_Block *inout_table_block, TEditorItem_Table *inout_table)
{
	slim_int w, width, margin, bp;

	if (inout_table_block->fStyle.fMargin[SLIM_STYLE_LEFT] < 0)
		inout_table_block->fStyle.fMargin[SLIM_STYLE_LEFT] = 0;
	if (inout_table_block->fStyle.fMargin[SLIM_STYLE_RIGHT] < 0)
		inout_table_block->fStyle.fMargin[SLIM_STYLE_RIGHT] = 0;

	margin = inout_table_block->fStyle.fMargin[SLIM_STYLE_LEFT] +
		inout_table_block->fStyle.fMargin[SLIM_STYLE_RIGHT];
	w = inout_table_block->fStyle.fWidth + margin;
	bp = inout_table->fStyle.fBorderWidth[SLIM_STYLE_LEFT] +
		inout_table->fStyle.fPadding[SLIM_STYLE_LEFT] +
		inout_table->fStyle.fPadding[SLIM_STYLE_RIGHT] +
		inout_table->fStyle.fBorderWidth[SLIM_STYLE_RIGHT];
	width = inout_table_block->fStyle.fWidth - bp;
	bp += margin;
	if (in_width_100 >= 0 && (w > in_width_100 || width < 0 || bp > in_width_100 / 2)) { /* heuristics */
		if (width < 0)
			width = 0;
		if (bp > in_width_100 / 2)
			bp = in_width_100 / 2;
		width = TPageEditor_AdjustBorderMarginPadding(self, in_width_100, inout_table->fStyle.fWidthIsAuto, width,
			bp, inout_table->fStyle.fBorderWidth, inout_table->fStyle.fPadding, inout_table_block->fStyle.fMargin);
		width += inout_table->fStyle.fBorderWidth[SLIM_STYLE_LEFT] +
			inout_table->fStyle.fPadding[SLIM_STYLE_LEFT] +
			inout_table->fStyle.fPadding[SLIM_STYLE_RIGHT] +
			inout_table->fStyle.fBorderWidth[SLIM_STYLE_RIGHT];
		inout_table_block->fStyle.fWidth = width;
		inout_table->fStyle.fWidth = width;
	}
}

static void
TPageEditor_ComputeTableDimension(TPageEditor *self, TElementStyleReader *in_reader,
	slim_pix in_block_pix, TEditorItem_Block *in_table_block, TEditorItem_Table *in_table,
	slim_int in_parent_width, slim_int in_available_width, slim_int in_parent_height)
{
	TEditorDimensionInfo info;
	slim_int percent_base_height, i;

	TEditorDimensionInfo_InitByTuple(&info, in_reader->fBuf, TBrowserPane_Mag(self->fPane));
	PageEditor_PrepareDimensionInfo(&info, in_parent_width, in_parent_height);
	TPageEditor_RestrictBlockMarginPadding(self, in_reader, slim_nil, slim_nil, slim_nil, &info);

	if (info.fMargin[SLIM_STYLE_RIGHT].fEnum == SLIM_STYLE_ENUM_AUTO)
		info.fMargin[SLIM_STYLE_RIGHT].u.Integer = 0;
	if (info.fMargin[SLIM_STYLE_LEFT].fEnum == SLIM_STYLE_ENUM_AUTO)
		info.fMargin[SLIM_STYLE_LEFT].u.Integer = 0;
	if (info.fMargin[SLIM_STYLE_TOP].fEnum == SLIM_STYLE_ENUM_AUTO)
		info.fMargin[SLIM_STYLE_TOP].u.Integer = 0;
	if (info.fMargin[SLIM_STYLE_BOTTOM].fEnum == SLIM_STYLE_ENUM_AUTO)
		info.fMargin[SLIM_STYLE_BOTTOM].u.Integer = 0;

	if ((info.fWidth.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT){
		PageEditor_AdjustPercentTuple(&info.fWidth, in_parent_width);
	}
	if (info.fWidth.fEnum == SLIM_STYLE_ENUM_AUTO){
		info.fWidth.u.Integer = in_available_width -
			info.fMargin[SLIM_STYLE_LEFT].u.Integer - info.fMargin[SLIM_STYLE_RIGHT].u.Integer;
		if (info.fWidth.u.Integer < 0)
			info.fWidth.u.Integer = 0;
	} else {
		if ((info.fMaxWidth.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT)
			PageEditor_AdjustPercentTuple(&info.fMaxWidth, in_parent_width);
		if ((info.fMinWidth.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT)
			PageEditor_AdjustPercentTuple(&info.fMinWidth, in_parent_width);
		if (info.fWidth.u.Integer > info.fMaxWidth.u.Integer)
			info.fWidth.u.Integer = info.fMaxWidth.u.Integer;
		if (info.fWidth.u.Integer < info.fMinWidth.u.Integer)
			info.fWidth.u.Integer = info.fMinWidth.u.Integer;
	}

	percent_base_height = -1; /* -1 is used to avoid redundant call of CalcHeightPercentBase() */
	if ((info.fHeight.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT){
		percent_base_height = TPageEditor_CalcHeightPercentBase(self, in_block_pix, in_parent_height);
		if (percent_base_height < 0)
			percent_base_height = 0;
		PageEditor_AdjustPercentTuple(&info.fHeight, percent_base_height);
	}
	if (info.fHeight.fEnum == SLIM_STYLE_ENUM_AUTO){
		info.fHeight.u.Integer = -1;
	} else {
		if ((info.fMaxHeight.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT){
			if (percent_base_height < 0) {
				percent_base_height = TPageEditor_CalcHeightPercentBase(self, in_block_pix, in_parent_height);
				if (percent_base_height < 0)
					percent_base_height = 0;
			}
			PageEditor_AdjustPercentTuple(&info.fMaxHeight, percent_base_height);
		}
		if ((info.fMinHeight.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT){
			if (percent_base_height < 0) {
				percent_base_height = TPageEditor_CalcHeightPercentBase(self, in_block_pix, in_parent_height);
				if (percent_base_height < 0)
					percent_base_height = 0;
			}
			PageEditor_AdjustPercentTuple(&info.fMinHeight, percent_base_height);
		}
		if (info.fHeight.u.Integer > info.fMaxHeight.u.Integer)
			info.fHeight.u.Integer = info.fMaxHeight.u.Integer;
		if (info.fHeight.u.Integer < info.fMinHeight.u.Integer)
			info.fHeight.u.Integer = info.fMinHeight.u.Integer;
	}

	/* return value */
	for (i = 0; i < SLIM_STYLE_EDGES; i++){
		in_table_block->fStyle.fMargin[i] = info.fMargin[i].u.Integer;
		in_table->fStyle.fBorderWidth[i] = info.fBorderWidth[i].u.Integer;
		in_table->fStyle.fPadding[i] = info.fPadding[i].u.Integer;
	}
	in_table_block->fStyle.fWidth = info.fWidth.u.Integer;
	in_table->fStyle.fWidth = info.fWidth.u.Integer;
	in_table->fStyle.fWidthIsAuto = (info.fWidth.fEnum == SLIM_STYLE_ENUM_AUTO);

	if (TBrowserPane_IsFitIntoPane(self->fPane)){
		TPageEditor_AdjustTableBorderMarginPadding(self, in_parent_width, in_table_block, in_table);
	}

	in_table->fStyle.fHeight = info.fHeight.u.Integer;
}

static void
TPageEditor_ComputeFloatTableDimension(TPageEditor *self, TElementStyleReader *in_reader,
	slim_pix in_block_pix, TEditorItem_Block *in_block, TEditorStyle_BlockEx *in_style_ex,
	TEditorItem_Block *in_table_block, TEditorItem_Table *in_table,
	slim_int in_parent_width, slim_int in_parent_height)
{
	TEditorDimensionInfo info;
	slim_int percent_base_height, i;

	TEditorDimensionInfo_InitByTuple(&info, in_reader->fBuf, TBrowserPane_Mag(self->fPane));
	PageEditor_PrepareDimensionInfo(&info, in_parent_width, in_parent_height);
	TPageEditor_RestrictBlockMarginPadding(self, in_reader, slim_nil, slim_nil, slim_nil, &info);

	if (info.fMargin[SLIM_STYLE_RIGHT].fEnum == SLIM_STYLE_ENUM_AUTO)
		info.fMargin[SLIM_STYLE_RIGHT].u.Integer = 0;
	if (info.fMargin[SLIM_STYLE_LEFT].fEnum == SLIM_STYLE_ENUM_AUTO)
		info.fMargin[SLIM_STYLE_LEFT].u.Integer = 0;
	if (info.fMargin[SLIM_STYLE_TOP].fEnum == SLIM_STYLE_ENUM_AUTO)
		info.fMargin[SLIM_STYLE_TOP].u.Integer = 0;
	if (info.fMargin[SLIM_STYLE_BOTTOM].fEnum == SLIM_STYLE_ENUM_AUTO)
		info.fMargin[SLIM_STYLE_BOTTOM].u.Integer = 0;

	if ((info.fWidth.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT){
		PageEditor_AdjustPercentTuple(&info.fWidth, in_parent_width);
	}
	if (info.fWidth.fEnum == SLIM_STYLE_ENUM_AUTO){
		info.fWidth.u.Integer = in_parent_width -
			info.fMargin[SLIM_STYLE_LEFT].u.Integer - info.fMargin[SLIM_STYLE_RIGHT].u.Integer;
		if (info.fWidth.u.Integer < 0)
			info.fWidth.u.Integer = 0;
	} else {
		if ((info.fMaxWidth.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT)
			PageEditor_AdjustPercentTuple(&info.fMaxWidth, in_parent_width);
		if ((info.fMinWidth.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT)
			PageEditor_AdjustPercentTuple(&info.fMinWidth, in_parent_width);
		if (info.fWidth.u.Integer > info.fMaxWidth.u.Integer)
			info.fWidth.u.Integer = info.fMaxWidth.u.Integer;
		if (info.fWidth.u.Integer < info.fMinWidth.u.Integer)
			info.fWidth.u.Integer = info.fMinWidth.u.Integer;
	}

	percent_base_height = -1;
	if ((info.fHeight.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT){
		SLIM_ASSERT(TPageEditor_ParentItem(self, in_block_pix));
		percent_base_height = TPageEditor_CalcHeightPercentBase(self, TPageEditor_ParentItem(self, in_block_pix),
				in_parent_height);
			/* skip floatbase */
		if (percent_base_height < 0)
			percent_base_height = 0;
		PageEditor_AdjustPercentTuple(&info.fHeight, percent_base_height);
	}
	if (info.fHeight.fEnum == SLIM_STYLE_ENUM_AUTO){
		info.fHeight.u.Integer = -1;
	} else {
		if ((info.fMaxHeight.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT){
			if (percent_base_height < 0) {
				percent_base_height = TPageEditor_CalcHeightPercentBase(self, TPageEditor_ParentItem(self, in_block_pix),
						in_parent_height);
				if (percent_base_height < 0)
					percent_base_height = 0;
			}
			PageEditor_AdjustPercentTuple(&info.fMaxHeight, percent_base_height);
		}
		if ((info.fMinHeight.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT){
			if (percent_base_height < 0) {
				percent_base_height = TPageEditor_CalcHeightPercentBase(self, TPageEditor_ParentItem(self, in_block_pix),
						in_parent_height);
				if (percent_base_height < 0)
					percent_base_height = 0;
			}
			PageEditor_AdjustPercentTuple(&info.fMinHeight, percent_base_height);
		}
		if (info.fHeight.u.Integer > info.fMaxHeight.u.Integer)
			info.fHeight.u.Integer = info.fMaxHeight.u.Integer;
		if (info.fHeight.u.Integer < info.fMinHeight.u.Integer)
			info.fHeight.u.Integer = info.fMinHeight.u.Integer;
	}

	/* return value */
	for (i = 0; i < SLIM_STYLE_EDGES; i++){
		in_block->fStyle.fMargin[i] = 0;
		in_style_ex->fBorderWidth[i] = 0;
		in_style_ex->fPadding[i] = 0;

		in_table_block->fStyle.fMargin[i] = info.fMargin[i].u.Integer;
		in_table->fStyle.fBorderWidth[i] = info.fBorderWidth[i].u.Integer;
		in_table->fStyle.fPadding[i] = info.fPadding[i].u.Integer;
	}
	in_table_block->fStyle.fWidth = info.fWidth.u.Integer;
	in_table->fStyle.fWidth = info.fWidth.u.Integer;
	in_table->fStyle.fWidthIsAuto = (info.fWidth.fEnum == SLIM_STYLE_ENUM_AUTO);

	if (TBrowserPane_IsFitIntoPane(self->fPane)){
		TPageEditor_AdjustTableBorderMarginPadding(self, in_parent_width, in_table_block, in_table);
	}

	in_block->fStyle.fWidth = in_table_block->fStyle.fWidth;
	in_style_ex->fHeight = info.fHeight.u.Integer;
	in_style_ex->fOriginHeight = info.fHeight.u.Integer;
	in_table->fStyle.fHeight = info.fHeight.u.Integer;
}

/*
	resolve dimension of an absolute element
	(based on W3C REC-CSS2-19980512: 10.3.7 and 10.6.4)
*/
static void
PageEditor_ResolvAbsoluteConstraint(slim_int in_total, slim_int in_percent_base, slim_int in_preferred_min, slim_int in_preferred,
									 TEditorPositionInfo *inout_info)
{
	slim_int w;

	inout_info->fDelayedFormat = slim_false;
	/* resolve percent */
	if ((inout_info->fFirst.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT) {
		PageEditor_AdjustPercentTuple(&inout_info->fFirst, in_percent_base);
		inout_info->fDelayedFormat = slim_true;
	}
	if ((inout_info->fMargin[0].fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT) {
		PageEditor_AdjustPercentTuple(&inout_info->fMargin[0], in_percent_base);
		inout_info->fDelayedFormat = slim_true;
	}
	if ((inout_info->fContentSize.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT) {
		PageEditor_AdjustPercentTuple(&inout_info->fContentSize, in_percent_base);
		inout_info->fDelayedFormat = slim_true;
	}
	if ((inout_info->fMargin[1].fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT) {
		PageEditor_AdjustPercentTuple(&inout_info->fMargin[1], in_percent_base);
		inout_info->fDelayedFormat = slim_true;
	}
	if ((inout_info->fLast.fFlag & SLIM_STYLE_UNITMASK) == SLIM_STYLE_UNIT_PERCENT) {
		PageEditor_AdjustPercentTuple(&inout_info->fLast, in_percent_base);
		inout_info->fDelayedFormat = slim_true;
	}

	/* exception one */
	if (inout_info->fFirst.fEnum == SLIM_STYLE_ENUM_AUTO &&
		inout_info->fContentSize.fEnum == SLIM_STYLE_ENUM_AUTO &&
		inout_info->fLast.fEnum == SLIM_STYLE_ENUM_AUTO){
		/* treat 'left' like 'static-position' and apply rule number three below */
		inout_info->fFirst.u.Integer = 0;	/* Ugh!: static-position */
		goto rule3;
	}

	/* exception two */
	if (inout_info->fFirst.fEnum != SLIM_STYLE_ENUM_AUTO &&
		inout_info->fContentSize.fEnum != SLIM_STYLE_ENUM_AUTO &&
		inout_info->fLast.fEnum != SLIM_STYLE_ENUM_AUTO){
		inout_info->fDelayedFormat = slim_true;
		w = in_total - inout_info->fFirst.u.Integer
			- inout_info->fContentSize.u.Integer - inout_info->fLast.u.Integer;
		if (inout_info->fMargin[0].fEnum == SLIM_STYLE_ENUM_AUTO &&
			inout_info->fMargin[1].fEnum == SLIM_STYLE_ENUM_AUTO){
			inout_info->fMargin[0].u.Integer = w / 2;
			inout_info->fMargin[1].u.Integer = w - inout_info->fMargin[0].u.Integer;
		}else if (inout_info->fMargin[0].fEnum == SLIM_STYLE_ENUM_AUTO){
			inout_info->fMargin[0].u.Integer = w;
		}else{
			inout_info->fMargin[0].u.Integer = 0;
			inout_info->fMargin[1].u.Integer = w;
		}
		return;
	}

	if (inout_info->fMargin[0].fEnum == SLIM_STYLE_ENUM_AUTO)
		inout_info->fMargin[0].u.Integer = 0;
	if (inout_info->fMargin[1].fEnum == SLIM_STYLE_ENUM_AUTO)
		inout_info->fMargin[1].u.Integer = 0;
	in_total -= inout_info->fMargin[0].u.Integer + inout_info->fMargin[1].u.Integer;

	/* rule 1 */
	if (inout_info->fFirst.fEnum == SLIM_STYLE_ENUM_AUTO &&
		inout_info->fContentSize.fEnum == SLIM_STYLE_ENUM_AUTO){
		if (in_preferred >= 0) {
			w = in_total - inout_info->fLast.u.Integer;
			inout_info->fContentSize.u.Integer = SLIM_MAX(in_preferred_min, w);
			if (inout_info->fContentSize.u.Integer > in_preferred)
				inout_info->fContentSize.u.Integer = in_preferred;
			inout_info->fFirst.u.Integer = w - inout_info->fContentSize.u.Integer;
		} else {
			inout_info->fDelayedFormat = slim_true;
			w = in_total - inout_info->fLast.u.Integer;
			if (w < 0) w = 0;
			inout_info->fFirst.u.Integer = 0;
			inout_info->fContentSize.u.Integer = -1;
		}
		return;
	}
	/* rule 2 */
	if (inout_info->fFirst.fEnum == SLIM_STYLE_ENUM_AUTO &&
		inout_info->fLast.fEnum == SLIM_STYLE_ENUM_AUTO){
		w = in_total - inout_info->fContentSize.u.Integer;
		if (w < 0) w = 0;
		inout_info->fFirst.u.Integer = w / 2;
		inout_info->fLast.u.Integer = w - inout_info->fFirst.u.Integer;	/* Ugh!: */
		return;
	}
	/* rule 3 */
	if (inout_info->fContentSize.fEnum == SLIM_STYLE_ENUM_AUTO &&
		inout_info->fLast.fEnum == SLIM_STYLE_ENUM_AUTO){
rule3:
		if (in_preferred >= 0) {
			w = in_total - inout_info->fFirst.u.Integer;
			inout_info->fContentSize.u.Integer = SLIM_MAX(in_preferred_min, w);
			if (inout_info->fContentSize.u.Integer > in_preferred)
				inout_info->fContentSize.u.Integer = in_preferred;
			inout_info->fLast.u.Integer = w - inout_info->fContentSize.u.Integer;
		} else {
			w = in_total - inout_info->fFirst.u.Integer;
			if (w < 0) w = 0;
			inout_info->fLast.u.Integer = 0;
			inout_info->fContentSize.u.Integer = -1;
		}
		return;
	}
	/* rule 4 */
	if (inout_info->fFirst.fEnum == SLIM_STYLE_ENUM_AUTO){
		inout_info->fDelayedFormat = slim_true;
		w = in_total - inout_info->fContentSize.u.Integer - inout_info->fLast.u.Integer;
		inout_info->fFirst.u.Integer = w;
		return;
	}
	/* rule 5 */
	if (inout_info->fContentSize.fEnum == SLIM_STYLE_ENUM_AUTO){
		inout_info->fDelayedFormat = slim_true;
		w = in_total - inout_info->fFirst.u.Integer - inout_info->fLast.u.Integer;
		if (w < 0) w = 0;
		inout_info->fContentSize.u.Integer = w;
		return;
	}
	/* rule 6 */
	if (inout_info->fLast.fEnum == SLIM_STYLE_ENUM_AUTO){
		w = in_total - inout_info->fFirst.u.Integer - inout_info->fContentSize.u.Integer;
		if (w < 0) w = 0;
		inout_info->fLast.u.Integer = w;
		return;
	}
}

/*
	calc dimension of an absolute element
		(based on W3C REC-CSS2-19980512: 10.3.7 and 10.6.4)
*/

#define TEditorDimensionInfo_XIsStaticPosition(info) ((info)->fLeft.fEnum == SLIM_STYLE_ENUM_AUTO && (info)->fRight.fEnum == SLIM_STYLE_ENUM_AUTO)
#define TEditorDimensionInfo_YIsStaticPosition(info) ((info)->fTop.fEnum == SLIM_STYLE_ENUM_AUTO && (info)->fBottom.fEnum == SLIM_STYLE_ENUM_AUTO)

static void
PageEditor_ComputeTableAbsoluteBlockDimension(TPageEditor *self, TElementStyleReader *in_reader, 
	TEditorItem_Block *in_cont, TEditorStyle_BlockEx *in_cont_style_ex,
	slim_int in_preferred_min_width, slim_int in_preferred_width,
	TEditorDimensionInfo *out_info, slim_bool *out_x_is_auto, slim_bool *out_y_is_auto,
	slim_bool *out_delayed_format, slim_bool *out_width_auto)
{
	TEditorPositionInfo info_x, info_y;
	slim_int cbox_x, cbox_y, cbox_width, cbox_height;
	slim_bool delayed_format_x, delayed_format_y;

	cbox_x = in_cont->fStyle.fMargin[SLIM_STYLE_LEFT] + in_cont_style_ex->fBorderWidth[SLIM_STYLE_LEFT];
	cbox_y = in_cont->fStyle.fMargin[SLIM_STYLE_TOP] + in_cont_style_ex->fBorderWidth[SLIM_STYLE_TOP];
	cbox_width = in_cont_style_ex->fPadding[SLIM_STYLE_LEFT] + in_cont->fStyle.fWidth
		+ in_cont_style_ex->fPadding[SLIM_STYLE_RIGHT];
	if (in_cont->fBlockType == SLIM_EDITOR_BOX_ROOT){
		cbox_height = TPageLayout_RootBlockHeight(TPageEditor_PageLayout(self))
			- in_cont->fStyle.fMargin[SLIM_STYLE_TOP] - in_cont_style_ex->fBorderWidth[SLIM_STYLE_TOP]
			- in_cont_style_ex->fBorderWidth[SLIM_STYLE_BOTTOM] - in_cont->fStyle.fMargin[SLIM_STYLE_BOTTOM];
	}else{
		cbox_height = in_cont_style_ex->fPadding[SLIM_STYLE_TOP] + in_cont_style_ex->fHeight
			+ in_cont_style_ex->fPadding[SLIM_STYLE_BOTTOM];
	}
	if (cbox_height < 0)
		cbox_height = 0;

	TEditorDimensionInfo_InitByTuple(out_info, in_reader->fBuf, TBrowserPane_Mag(self->fPane));
	*out_delayed_format = PageEditor_PrepareDimensionInfo(out_info, cbox_width, cbox_height);
	*out_x_is_auto = TEditorDimensionInfo_XIsStaticPosition(out_info);
	*out_y_is_auto = TEditorDimensionInfo_YIsStaticPosition(out_info);
	*out_width_auto = (out_info->fWidth.fEnum == SLIM_STYLE_ENUM_AUTO);

	/* horizontal dimension adjustment */
	PageEditor_CopyInfoDimToXPos(out_info, &info_x);
	delayed_format_x = slim_false;
	for (;;) {
		PageEditor_ResolvAbsoluteConstraint(cbox_width, cbox_width, in_preferred_min_width, in_preferred_width, &info_x);
		delayed_format_x |= info_x.fDelayedFormat;
		if (info_x.fContentSize.u.Integer > out_info->fMaxWidth.u.Integer) {
			out_info->fWidth.fEnum = SLIM_STYLE_ENUM_ANON;
			out_info->fWidth.fFlag = (slim_byte)((out_info->fWidth.fFlag & ~SLIM_STYLE_UNITMASK) | SLIM_STYLE_UNIT_PX);
			out_info->fWidth.u.Integer = out_info->fMaxWidth.u.Integer;
		} else if (info_x.fContentSize.u.Integer >= 0 &&
				   info_x.fContentSize.u.Integer < out_info->fMinWidth.u.Integer) {
			out_info->fWidth.fEnum = SLIM_STYLE_ENUM_ANON;
			out_info->fWidth.fFlag = (slim_byte)((out_info->fWidth.fFlag & ~SLIM_STYLE_UNITMASK) | SLIM_STYLE_UNIT_PX);
			out_info->fWidth.u.Integer = out_info->fMinWidth.u.Integer;
		} else {
			break;
		}
		PageEditor_CopyInfoDimToXPos(out_info, &info_x);
	}

	/* vertical dimension adjustment */
	PageEditor_CopyInfoDimToYPos(out_info, &info_y);
	delayed_format_y = slim_false;
	for (;;) {
		PageEditor_ResolvAbsoluteConstraint(cbox_height, cbox_height, -1, -1, &info_y);
		delayed_format_y |= info_y.fDelayedFormat;
		if (info_y.fContentSize.u.Integer > out_info->fMaxHeight.u.Integer) {
			out_info->fHeight.fEnum = SLIM_STYLE_ENUM_ANON;
			out_info->fHeight.fFlag = (slim_byte)((out_info->fHeight.fFlag & ~SLIM_STYLE_UNITMASK) | SLIM_STYLE_UNIT_PX);
			out_info->fHeight.u.Integer = out_info->fMaxHeight.u.Integer;
		} else if (info_y.fContentSize.u.Integer >= 0 &&
				   info_y.fContentSize.u.Integer < out_info->fMinHeight.u.Integer) {
			out_info->fHeight.fEnum = SLIM_STYLE_ENUM_ANON;
			out_info->fHeight.fFlag = (slim_byte)((out_info->fHeight.fFlag & ~SLIM_STYLE_UNITMASK) | SLIM_STYLE_UNIT_PX);
			out_info->fHeight.u.Integer = out_info->fMinHeight.u.Integer;
		} else {
			break;
		}
		PageEditor_CopyInfoDimToYPos(out_info, &info_y);
	}

	PageEditor_CopyInfoPosToDim(&info_x, &info_y, out_info);
	out_info->fLeft.u.Integer += cbox_x;
	out_info->fTop.u.Integer += cbox_y;
	*out_delayed_format |= delayed_format_x | delayed_format_y;
}

static void
TPageEditor_ComputeAbsoluteBlockDimension(TPageEditor *self, TElementStyleReader *in_reader, 
	slim_int in_cont_width, slim_int in_preferred_min_width, slim_int in_preferred_width, slim_int in_cont_height,
	TEditorDimensionInfo *out_info, slim_bool *out_x_is_auto, slim_bool *out_y_is_auto, slim_bool *out_delayed_format)
{
	TEditorPositionInfo info_x, info_y;
	slim_int w;
	slim_bool delayed_format_x, delayed_format_y;

	TEditorDimensionInfo_InitByTuple(out_info, in_reader->fBuf, TBrowserPane_Mag(self->fPane));
	*out_delayed_format = PageEditor_PrepareDimensionInfo(out_info, in_cont_width, in_cont_height);
	*out_x_is_auto = TEditorDimensionInfo_XIsStaticPosition(out_info);
	*out_y_is_auto = TEditorDimensionInfo_YIsStaticPosition(out_info);

	/* horizontal dimension adjustment */
	w = in_cont_width
		- out_info->fBorderWidth[SLIM_STYLE_RIGHT].u.Integer - out_info->fBorderWidth[SLIM_STYLE_LEFT].u.Integer
		- out_info->fPadding[SLIM_STYLE_RIGHT].u.Integer - out_info->fPadding[SLIM_STYLE_LEFT].u.Integer;
	PageEditor_CopyInfoDimToXPos(out_info, &info_x);
	delayed_format_x = slim_false;
	for (;;) {
		PageEditor_ResolvAbsoluteConstraint(w, in_cont_width, in_preferred_min_width, in_preferred_width, &info_x);
		delayed_format_x |= info_x.fDelayedFormat;
		if (info_x.fContentSize.u.Integer > out_info->fMaxWidth.u.Integer) {
			out_info->fWidth.fEnum = SLIM_STYLE_ENUM_ANON;
			out_info->fWidth.fFlag = (slim_byte)((out_info->fWidth.fFlag & ~SLIM_STYLE_UNITMASK) | SLIM_STYLE_UNIT_PX);
			out_info->fWidth.u.Integer = out_info->fMaxWidth.u.Integer;
		} else if (info_x.fContentSize.u.Integer >= 0 &&
				   info_x.fContentSize.u.Integer < out_info->fMinWidth.u.Integer) {
			out_info->fWidth.fEnum = SLIM_STYLE_ENUM_ANON;
			out_info->fWidth.fFlag = (slim_byte)((out_info->fWidth.fFlag & ~SLIM_STYLE_UNITMASK) | SLIM_STYLE_UNIT_PX);
			out_info->fWidth.u.Integer = out_info->fMinWidth.u.Integer;
		} else {
			break;
		}
		PageEditor_CopyInfoDimToXPos(out_info, &info_x);
	}

	/* vertical dimension adjustment */
	w = in_cont_height
		- out_info->fBorderWidth[SLIM_STYLE_TOP].u.Integer - out_info->fBorderWidth[SLIM_STYLE_BOTTOM].u.Integer
		- out_info->fPadding[SLIM_STYLE_TOP].u.Integer - out_info->fPadding[SLIM_STYLE_BOTTOM].u.Integer;
	PageEditor_CopyInfoDimToYPos(out_info, &info_y);
	delayed_format_y = slim_false;
	for (;;) {
		PageEditor_ResolvAbsoluteConstraint(w, in_cont_height, -1, -1, &info_y);
		delayed_format_y |= info_y.fDelayedFormat;
		if (info_y.fContentSize.u.Integer > out_info->fMaxHeight.u.Integer) {
			out_info->fHeight.fEnum = SLIM_STYLE_ENUM_ANON;
			out_info->fHeight.fFlag = (slim_byte)((out_info->fHeight.fFlag & ~SLIM_STYLE_UNITMASK) | SLIM_STYLE_UNIT_PX);
			out_info->fHeight.u.Integer = out_info->fMaxHeight.u.Integer;
		} else if (info_y.fContentSize.u.Integer >= 0 &&
				   info_y.fContentSize.u.Integer < out_info->fMinHeight.u.Integer) {
			out_info->fHeight.fEnum = SLIM_STYLE_ENUM_ANON;
			out_info->fHeight.fFlag = (slim_byte)((out_info->fHeight.fFlag & ~SLIM_STYLE_UNITMASK) | SLIM_STYLE_UNIT_PX);
			out_info->fHeight.u.Integer = out_info->fMinHeight.u.Integer;
		} else {
			break;
		}
		PageEditor_CopyInfoDimToYPos(out_info, &info_y);
	}

	PageEditor_CopyInfoPosToDim(&info_x, &info_y, out_info);
	*out_delayed_format |= delayed_format_x | delayed_format_y;
}

static void
TPageEditor_ComputeAbsoluteAnonBlockDimension(TPageEditor *self, TElementStyleReader *in_reader,
	TEditorItem_Inline *in_inline_item, TEditorStyle_InlineEx *in_style_ex,
	TEditorItem_Block *in_block, TEditorStyle_BlockEx *in_block_style_ex,
	slim_int in_cont_width, slim_int in_cont_height, TEditorDimensionInfo *out_info,
	slim_bool *out_x_is_auto, slim_bool *out_y_is_auto, slim_bool *out_delayed_format)
{
	TEditorPositionInfo info_x, info_y;
	TStyleTuple *tuple;
	slim_byte *p;

	TEditorDimensionInfo_Tidy(out_info, TBrowserPane_Mag(self->fPane));
	p = in_reader->fBuf;
	while (p) {
		tuple = (TStyleTuple *)p;
		if (tuple->uObject.fType == SLIM_STYLE_TUPLE_EOL)
			break;
		if (tuple->uObject.fName == SLIM_STYLE_NAME_TOP)
			out_info->fTop = tuple->uScalar;
		else if (tuple->uObject.fName == SLIM_STYLE_NAME_LEFT)
			out_info->fLeft = tuple->uScalar;
		else if (tuple->uObject.fName == SLIM_STYLE_NAME_BOTTOM)
			out_info->fBottom = tuple->uScalar;
		else if (tuple->uObject.fName == SLIM_STYLE_NAME_RIGHT)
			out_info->fRight = tuple->uScalar;
		p += cSlim_Style_TupleSizeTable[tuple->uObject.fType];
	}
	*out_x_is_auto = TEditorDimensionInfo_XIsStaticPosition(out_info);
	*out_y_is_auto = TEditorDimensionInfo_YIsStaticPosition(out_info);

	/* computed size of replaced element */
	out_info->fWidth.fEnum = SLIM_STYLE_ENUM_ANON;
	out_info->fWidth.u.Integer =
		in_style_ex->fMargin[SLIM_STYLE_LEFT] + in_style_ex->fBorderWidth[SLIM_STYLE_LEFT] +
		in_style_ex->fPadding[SLIM_STYLE_LEFT] + in_style_ex->fWidth + 
		in_style_ex->fPadding[SLIM_STYLE_RIGHT] + in_style_ex->fBorderWidth[SLIM_STYLE_RIGHT] +
		in_style_ex->fMargin[SLIM_STYLE_RIGHT];
	out_info->fHeight.fEnum = SLIM_STYLE_ENUM_ANON;
	out_info->fHeight.u.Integer =
		in_style_ex->fMargin[SLIM_STYLE_TOP] + in_style_ex->fBorderWidth[SLIM_STYLE_TOP] +
		in_style_ex->fPadding[SLIM_STYLE_TOP] + in_style_ex->fHeight + 
		in_style_ex->fPadding[SLIM_STYLE_BOTTOM] + in_style_ex->fBorderWidth[SLIM_STYLE_BOTTOM] +
		in_style_ex->fMargin[SLIM_STYLE_BOTTOM];

	PageEditor_CopyInfoDimToXPos(out_info, &info_x);
	PageEditor_CopyInfoDimToYPos(out_info, &info_y);

	/* horizontal dimension adjustment */
	PageEditor_ResolvAbsoluteConstraint(in_cont_width, in_cont_width, -1, -1, &info_x);

	/* vertical dimension adjustment */
	PageEditor_ResolvAbsoluteConstraint(in_cont_height, in_cont_height, -1, -1, &info_y);

	PageEditor_CopyInfoPosToDim(&info_x, &info_y, out_info);
	*out_delayed_format = info_x.fDelayedFormat | info_y.fDelayedFormat;
}

static void
PageEditor_Compute0BlockStyleEx(TElementStyleReader *self, TEditorStyle_BlockEx *in_style_ex, slim_fixed_point in_mag)
{
	TElementStyleReader_BorderWidth(self, in_style_ex->fBorderWidth, in_mag);
	in_style_ex->fClear = TElementStyleReader_Clear(self);
	in_style_ex->fTextAlign = TElementStyleReader_TextAlign(self);
	in_style_ex->fRelX = in_style_ex->fRelY = 0;
}

static void
PageEditor_Compute0AbsoluteBlockStyleEx(TElementStyleReader *self, TEditorStyle_BlockEx *in_style_ex, slim_fixed_point in_mag)
{
	TElementStyleReader_BorderWidth(self, in_style_ex->fBorderWidth, in_mag);
	in_style_ex->fClear = SLIM_STYLE_ENUM_NONE;
	in_style_ex->fTextAlign = TElementStyleReader_TextAlign(self);
	in_style_ex->fRelX = in_style_ex->fRelY = 0;
}

static slim_bool
TPageEditor_Compute0BlockDisplayStyleEx(TPageEditor *self, slim_pix in_element_pix, TEditorItem_Block *in_block,
	TElementStyleReader *in_reader, TEditorStyle_BlockDisplayEx *in_disp_style_ex)
{
	slim_int err, e;

	in_disp_style_ex->fBackgroundPosition[SLIM_STYLE_X] =
		TElementStyleReader_BackgroundPosition(in_reader, SLIM_STYLE_X,
										 &in_disp_style_ex->fBackgroundPositionUnit[SLIM_STYLE_X]);
	in_disp_style_ex->fBackgroundPosition[SLIM_STYLE_Y] =
		TElementStyleReader_BackgroundPosition(in_reader, SLIM_STYLE_Y,
										 &in_disp_style_ex->fBackgroundPositionUnit[SLIM_STYLE_Y]);
	in_disp_style_ex->fBackgroundRepeat = TElementStyleReader_BackgroundRepeat(in_reader);
	in_disp_style_ex->fBackgroundColor = TElementStyleReader_BackgroundColor(in_reader);
	TElementStyleReader_BorderColor(in_reader, in_disp_style_ex->fBorderColor);
	TElementStyleReader_BorderStyle(in_reader, in_disp_style_ex->fBorderStyle);
	in_disp_style_ex->fOutlineStyle = TElementStyleReader_OutlineStyle(in_reader);
	if (in_disp_style_ex->fOutlineStyle == SLIM_STYLE_ENUM_NONE)
		in_disp_style_ex->fOutlineWidth = 0;
	else
		in_disp_style_ex->fOutlineWidth = TElementStyleReader_OutlineWidth(in_reader, TBrowserPane_Mag(self->fPane));
	in_disp_style_ex->fOutlineOffset = TElementStyleReader_OutlineOffset(in_reader);
	TElementStyleReader_OutlineColor(in_reader, &e, &in_disp_style_ex->fOutlineColor);
	if (in_disp_style_ex->fOutlineWidth > 0) 
		in_block->fBlockFlag |= SLIM_EDITOR_BLOCK_HAS_OUTLINE;
	else
		in_block->fBlockFlag &= ~SLIM_EDITOR_BLOCK_HAS_OUTLINE;
	in_disp_style_ex->fVisibility = (*self->fClass->fReadElementStyleVisibilityProc)(self, in_element_pix, in_reader);
	err = TPageEditor_PrepareBlockBackgroundImage(self, in_element_pix, in_reader,
		&in_disp_style_ex->fBackgroundImage, &in_disp_style_ex->fBackgroundAttachment);
	if (err == SLIM_E_NOMEM)
		return slim_false;
	if (in_disp_style_ex->fBackgroundImage != slim_pix_nil)
		in_block->fBlockFlag |= SLIM_EDITOR_BLOCK_SPECIFIED_BGIMG;
	else
		in_block->fBlockFlag &= ~SLIM_EDITOR_BLOCK_SPECIFIED_BGIMG;
	return slim_true;
}

static void
TPageEditor_AdjustAbsolutePosition(TPageEditor *self, TEditorItem_FloatBase *in_fb,
	slim_pix in_cont_pix, slim_int in_x, slim_int in_y, slim_bool in_x_is_auto, slim_bool in_y_is_auto)
{
	TEditorItem_AbsoluteMark *absmark;
	TEditorStyle_BlockEx *cont_style_ex;

	SLIM_ASSERT(in_cont_pix != slim_pix_nil);	/* now all absolute bind types are handled */
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_cont_pix) == SLIM_EDITOR_TYPEID_BLOCK);

	if (in_x_is_auto) {
		absmark = TPageEditor_LocateItem(self, in_fb->fMark);
		in_fb->fX = absmark->fX;
		in_fb->fCoordRelativeToX = TPageEditor_ParentItem(self, in_fb->fMark);
		TPageEditor_UnlocateItem(self, in_fb->fMark);
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_fb->fCoordRelativeToX) == SLIM_EDITOR_TYPEID_PARAGRAPH);
	} else {
		in_fb->fX = in_x;
		in_fb->fCoordRelativeToX = slim_pix_nil;
		if (in_cont_pix) {
			cont_style_ex = TPageEditor_LocateBlockStyleEx(self, in_cont_pix);
			in_fb->fX += cont_style_ex->fBorderWidth[SLIM_STYLE_LEFT];
			TPageEditor_UnlocateBlockStyleEx(self, in_cont_pix);
		}
	}
	if (in_y_is_auto) {
		absmark = TPageEditor_LocateItem(self, in_fb->fMark);
		in_fb->fY = absmark->fY;
		in_fb->fCoordRelativeToY = TPageEditor_ParentItem(self, in_fb->fMark);
		TPageEditor_UnlocateItem(self, in_fb->fMark);
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_fb->fCoordRelativeToY) == SLIM_EDITOR_TYPEID_PARAGRAPH);
	} else {
		in_fb->fY = in_y;
		in_fb->fCoordRelativeToY = slim_pix_nil;
		if (in_cont_pix) {
			cont_style_ex = TPageEditor_LocateBlockStyleEx(self, in_cont_pix);
			in_fb->fY += cont_style_ex->fBorderWidth[SLIM_STYLE_TOP];
			TPageEditor_UnlocateBlockStyleEx(self, in_cont_pix);
		}
	}
}

void
TPageEditor_AdjustCloseFloatBasePosition(TPageEditor *self, slim_pix in_floatbase_pix,
	TEditorItem_FloatBase *in_fb)
{
	slim_pix block_pix, element_pix, cont_pix;
	slim_int e_1, e_2, n, unit, cont_w, cont_h;
	TEditorItem_Block *block;
	TEditorStyle_BlockEx *style_ex, *cont_style_ex;
	TEditorItem_Element *element;
	TElementStyleReader reader;
	TElementStyleClass *style_class;
	TElementStyle *cur_style;

	block_pix = TPageEditor_FirstChild(self, in_floatbase_pix);
	block = TPageEditor_LocateItem(self, block_pix);
	element_pix = block->fElement;
	element = TPageEditor_LocateItem(self, element_pix);
	style_class = TPageEditor_ElementStyleClass(self);
	cur_style = &element->fCurrentStyle;
	TElementStyleReader_Locate(&reader, cur_style, style_class);
	/* check rule 1 in PageEditor_ResolvAbsoluteConstraint */
	if (!(block->fBlockFlag & SLIM_EDITOR_BLOCK_REPLACED)) {
		style_ex = TPageEditor_LocateBlockStyleEx(self, block_pix);
		if (style_ex->fHeight < 0) {
			TElementStyleReader_Edge(&reader, SLIM_STYLE_NAME_TOP, &e_1, &n, &unit);
			TElementStyleReader_Edge(&reader, SLIM_STYLE_NAME_BOTTOM, &e_2, &n, &unit);
			if (e_1 == SLIM_STYLE_ENUM_AUTO && e_2 != SLIM_STYLE_ENUM_AUTO) {
				TPageEditor_ContainingBlockSize(self, element_pix, &cont_w, &cont_h, &cont_pix);
				if (unit == SLIM_STYLE_UNIT_PERCENT)
					n = slim_www_adjust_coord2(n, cont_h, 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
				else if (unit != SLIM_STYLE_UNIT_PX)
					n = 0;
#if 1
				SLIM_ASSERT(cont_pix != slim_pix_nil);
				cont_style_ex = TPageEditor_LocateBlockStyleEx(self, cont_pix);
				cont_h += cont_style_ex->fBorderWidth[SLIM_STYLE_TOP];
				TPageEditor_UnlocateBlockStyleEx(self, cont_pix);
#endif
				in_fb->fY = cont_h - (block->fStyle.fMargin[SLIM_STYLE_TOP] + block->fRect.fHeight
					+ block->fStyle.fMargin[SLIM_STYLE_BOTTOM] + n);
			}
		}
		TPageEditor_UnlocateBlockStyleEx(self, block_pix);
	}
	TElementStyleReader_Unlocate(&reader);
	TPageEditor_UnlocateItem(self, element_pix);
	TPageEditor_UnlocateItem(self, block_pix);
}

/*
   function for computing style:
		_Compute0XXXStyle() ... compute style before determining containing block width
		_Compute1XXXStyle() ... compute style for determining size of table cell
		_Compute2XXXStyle() ... compute style after determining comtaining block width
*/

slim_bool
TPageEditor_Compute0BlockStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix block_pix, fb_pix;
	slim_int width, unit;
	TEditorItem_FloatBase *fb;
	TEditorItem_Element *element;
	TEditorItem_Block *block;
	TEditorStyle_BlockEx style_ex, *p_style_ex;
	TEditorStyle_BlockDisplayEx disp_style_ex, *p_disp_style_ex;
	TElementStyleClass *style_class;
	TElementStyle *cur_style;
	TElementStyleReader reader;
	slim_int policy;
	slim_bool shrink_to_fit;

	block_pix = TPageEditor_ElementBoxPix(self, in_element_pix);

	element = TPageEditor_LockItem(self, in_element_pix);
	block = TPageEditor_LockItem(self, block_pix);
	style_class = TPageEditor_ElementStyleClass(self);
	cur_style = &element->fCurrentStyle;

	p_style_ex = TPageEditor_CopyBlockStyleEx(self, block->fStyleEx, &style_ex);
	TElementStyleReader_Lock(&reader, cur_style, style_class);
	TPageEditor_ComputeBlockBoxSizing(self, block, &reader);
	PageEditor_Compute0BlockStyleEx(&reader, p_style_ex, TBrowserPane_Mag(self->fPane));
	TPageEditor_UpdateBlockStyleEx(self, &block->fStyleEx, p_style_ex);

	p_disp_style_ex = TPageEditor_CopyBlockDisplayStyleEx(self, block->fDisplayStyleEx, &disp_style_ex);
	if (!TPageEditor_Compute0BlockDisplayStyleEx(self, in_element_pix, block, &reader, p_disp_style_ex))
		goto error_exit;
	TElementStyleReader_Unlock(&reader);
	TPageEditor_UpdateBlockDisplayStyleEx(self, &block->fDisplayStyleEx, p_disp_style_ex);

	if (block->fBlockFlag & SLIM_EDITOR_BLOCK_FLOATBASE_CHILD) {
		/* float or inline-block */
		policy = TBrowserPane_BlockWidthPolicy(self->fPane);
		switch (policy) {
		case SLIM_PREF_BLOCKWIDTHPOLICY_STRETCH:
			shrink_to_fit = slim_true;
			break;
		default:
			width = TElementStyleReader_Width(&reader, &unit);
			shrink_to_fit = (width < 0);
			break;
		}
		fb_pix = TPageEditor_ParentItem(self, block_pix);
		fb = TPageEditor_LocateItem(self, fb_pix);
		if (shrink_to_fit)
			fb->fFlag |= SLIM_EDITOR_FLOATBASE_SHRINKTOFIT;
		else
			fb->fFlag &= ~SLIM_EDITOR_FLOATBASE_SHRINKTOFIT;
		TPageEditor_UnlocateItem(self, fb_pix);
	}

	TPageEditor_UnlockItem(self, block_pix);
	TPageEditor_UnlockItem(self, in_element_pix);
	return slim_true;
	
error_exit:
	TElementStyleReader_Unlock(&reader);
	TPageEditor_UnlockItem(self, block_pix);
	TPageEditor_UnlockItem(self, in_element_pix);
	return slim_false;
}

void
TPageEditor_Compute1AnonBlockStyle(TPageEditor *self, slim_pix in_element_pix,
	TEditorStyle_Block *out_style, TEditorStyle_BlockEx *out_style_ex)
{
	out_style->fWidth = -1;
	out_style->fMargin[SLIM_STYLE_LEFT] = out_style->fMargin[SLIM_STYLE_RIGHT] = 0;
	out_style_ex->fBorderWidth[SLIM_STYLE_LEFT] = out_style_ex->fBorderWidth[SLIM_STYLE_RIGHT] = 0;
	out_style_ex->fPadding[SLIM_STYLE_LEFT] = out_style_ex->fPadding[SLIM_STYLE_RIGHT] = 0;
	out_style_ex->fMinWidth = 0;
	out_style_ex->fMaxWidth = SLIM_INT_MAX;
}

void
TPageEditor_Compute1BlockStyle(TPageEditor *self, slim_pix in_element_pix,
	TEditorStyle_Block *out_style, TEditorStyle_BlockEx *out_style_ex)
{
	TEditorItem_Element *element;
	TEditorItem_Block *block;
	TElementStyleClass *style_class;
	TElementStyle *cur_style;
	TElementStyleReader reader;
	slim_int unit;
	slim_pix block_pix;

	block_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	element = TPageEditor_LocateItem(self, in_element_pix);
	block = TPageEditor_LocateItem(self, block_pix);
	style_class = TPageEditor_ElementStyleClass(self);
	cur_style = &element->fCurrentStyle;
	TElementStyleReader_Locate(&reader, cur_style, style_class);
	out_style->fWidth = PageEditor_ComputeWidth0(&reader);
	TElementStyleReader_BorderWidth(&reader, out_style_ex->fBorderWidth, TBrowserPane_Mag(self->fPane));
	PageEditor_ComputeMargin0(&reader, out_style->fMargin);
	PageEditor_ComputePadding0(&reader, out_style_ex->fPadding);
	TPageEditor_RestrictBlockMarginPadding(self, &reader, block, out_style->fMargin, out_style_ex->fPadding, slim_nil);

	out_style_ex->fMinWidth = TElementStyleReader_MinWidth(&reader, &unit);
	if (unit == SLIM_STYLE_UNIT_PERCENT)
		out_style_ex->fMinWidth = 0;
	out_style_ex->fMaxWidth = TElementStyleReader_MaxWidth(&reader, &unit);
	if (unit == SLIM_STYLE_UNIT_PERCENT)
		out_style_ex->fMaxWidth = SLIM_INT_MAX;

	TPageEditor_AdjustBlockWidthPolicy(self, &out_style->fWidth, &out_style_ex->fMinWidth, &out_style_ex->fMaxWidth);

	TElementStyleReader_Unlocate(&reader);
	TPageEditor_UnlocateItem(self, block_pix);
	TPageEditor_UnlocateItem(self, in_element_pix);
}

slim_bool
TPageEditor_Compute2BlockStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix block_pix, parent_block_pix;
	TEditorItem_Element *element;
	TEditorItem_Block *block;
	TEditorStyle_BlockEx *parent_style_ex;
	TEditorStyle_BlockEx style_ex, *p_style_ex;
	TElementStyleReader reader;
	TElementStyleClass *style_class;
	TElementStyle *cur_style;
	slim_int parent_width, parent_height, unit;

	block_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	parent_block_pix = TPageEditor_AncestorContBlock(self, in_element_pix, &parent_width, &parent_height);
	SLIM_ASSERT(parent_block_pix != slim_pix_nil);

	element = TPageEditor_LockItem(self, in_element_pix);
	block = TPageEditor_LockItem(self, block_pix);
	parent_style_ex = TPageEditor_LockBlockStyleEx(self, parent_block_pix);
	style_class = TPageEditor_ElementStyleClass(self);
	cur_style = &element->fCurrentStyle;

	p_style_ex = TPageEditor_CopyBlockStyleEx(self, block->fStyleEx, &style_ex);

	TElementStyleReader_Locate(&reader, cur_style, style_class);

	TPageEditor_ComputeBlockDimension(self, &reader, block_pix, block, p_style_ex,
		parent_width, parent_width, parent_height, parent_style_ex->fTextAlign);
	p_style_ex->fTextIndent = TElementStyleReader_TextIndent(&reader, &unit);
	if (unit == SLIM_STYLE_UNIT_PERCENT) {
		p_style_ex->fTextIndent = slim_www_adjust_coord2(p_style_ex->fTextIndent,
			parent_width, 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
	}
	TPageEditor_ComputeBlockRelOffset(self, &reader, block, &style_ex, parent_width, parent_height);
	TElementStyleReader_Unlocate(&reader);

	TPageEditor_UpdateBlockStyleEx(self, &block->fStyleEx, p_style_ex);

	TPageEditor_UnlockBlockStyleEx(self, parent_block_pix);
	TPageEditor_UnlockItem(self, block_pix);
	TPageEditor_UnlockItem(self, in_element_pix);
	return slim_true;
}

slim_bool
TPageEditor_Compute0ReplacedBlockStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix box_pix, block_pix, pix;
	TEditorItem_Element *element;
	TEditorItem_Block *block;
	TEditorStyle_BlockEx style_ex, *p_style_ex;
	TElementStyleClass *style_class;
	TElementStyle *cur_style;
	TEditorItem_Inline *inline_item;
	TElementStyleReader reader;
	TEditorStyle_BlockDisplayEx disp_style_ex, *p_disp_style_ex;

	box_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	inline_item = TPageEditor_LocateItem(self, box_pix);
	SLIM_ASSERT(inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE);
	pix = inline_item->fParagraphItem;
	TPageEditor_UnlocateItem(self, box_pix);
	block_pix = TPageEditor_ParentItem(self, TPageEditor_ParentItem(self, pix));

	element = TPageEditor_LockItem(self, in_element_pix);
	block = TPageEditor_LockItem(self, block_pix); SLIM_ASSERT(block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
	style_class = TPageEditor_ElementStyleClass(self);
	cur_style = &element->fCurrentStyle;

	block->fStyle.fWidth = -1;
	block->fBlockFlag |= SLIM_EDITOR_BLOCK_REPLACED;
	if (block->fBlockFlag & SLIM_EDITOR_BLOCK_FLOATBASE_CHILD) {
		/* float or absolute */
		block->fBlockFlag |= SLIM_EDITOR_BLOCK_AUTOWIDTH;
	}
	block->fStyle.fMargin[SLIM_STYLE_TOP] = 0;
	block->fStyle.fMargin[SLIM_STYLE_RIGHT] = 0;
	block->fStyle.fMargin[SLIM_STYLE_BOTTOM] = 0;
	block->fStyle.fMargin[SLIM_STYLE_LEFT] = 0;

	p_style_ex = TPageEditor_CopyBlockStyleEx(self, slim_pix_nil /* default */, &style_ex);
	p_disp_style_ex = TPageEditor_CopyBlockDisplayStyleEx(self, block->fDisplayStyleEx, &disp_style_ex);
	TElementStyleReader_Locate(&reader, cur_style, style_class);
	p_style_ex->fClear = TElementStyleReader_Clear(&reader);
	p_style_ex->fRelX = p_style_ex->fRelY = 0;
	p_disp_style_ex->fVisibility = (*self->fClass->fReadElementStyleVisibilityProc)(self, in_element_pix, &reader);
	switch (element->fBindType) {
	case SLIM_EDITOR_BIND_ABSOLUTEIMAGE:
	case SLIM_EDITOR_BIND_ABSOLUTEIMAGEINPUT:
	case SLIM_EDITOR_BIND_ABSOLUTECANVAS:
	case SLIM_EDITOR_BIND_ABSOLUTEINPUT:
	case SLIM_EDITOR_BIND_ABSOLUTEIFRAME:
	case SLIM_EDITOR_BIND_ABSOLUTEEMBED:
	case SLIM_EDITOR_BIND_ABSOLUTEPROG:
		TPageEditor_ComputeBlockClipRect(self, &reader, block, p_disp_style_ex);
		break;
	default:
		break;
	}
	TElementStyleReader_Unlocate(&reader);
	TPageEditor_UpdateBlockStyleEx(self, &block->fStyleEx, p_style_ex);
	TPageEditor_UpdateBlockDisplayStyleEx(self, &block->fDisplayStyleEx, p_disp_style_ex);

	TPageEditor_UnlockItem(self, block_pix);
	TPageEditor_UnlockItem(self, in_element_pix);
	return slim_true;
}

slim_bool
TPageEditor_Compute2ReplacedBlockStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix box_pix, block_pix, pix;
	TElementStyleReader reader;
	TEditorItem_Inline *inline_item;
	TEditorItem_Block *block;
	TEditorItem_Element *element;
	TEditorStyle_BlockEx style_ex, *p_style_ex;
	slim_int w, h;

	box_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	inline_item = TPageEditor_LocateItem(self, box_pix);
	SLIM_ASSERT(inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE);
	pix = inline_item->fParagraphItem;
	TPageEditor_UnlocateItem(self, box_pix);
	block_pix = TPageEditor_ParentItem(self, TPageEditor_ParentItem(self, pix));

	/* display: block; */
	/* Ugh!: use availwidth? */
	TPageEditor_ContainingBlockSize(self, in_element_pix, &w, &h, slim_nil);
	block = TPageEditor_LockItem(self, block_pix);
	element = TPageEditor_LockItem(self, in_element_pix);
	switch (element->fBindType) {
	case SLIM_EDITOR_BIND_BLOCKIMAGE:
	case SLIM_EDITOR_BIND_BLOCKCANVAS:
	case SLIM_EDITOR_BIND_BLOCKINPUT:
	case SLIM_EDITOR_BIND_BLOCKIMAGEINPUT:
	case SLIM_EDITOR_BIND_BLOCKIFRAME:
	case SLIM_EDITOR_BIND_BLOCKEMBED:
	case SLIM_EDITOR_BIND_BLOCKPROG:
		block->fStyle.fWidth = w;
		break;
	case SLIM_EDITOR_BIND_FLOATIMAGE:
	case SLIM_EDITOR_BIND_FLOATCANVAS:
	case SLIM_EDITOR_BIND_FLOATINPUT:
	case SLIM_EDITOR_BIND_FLOATIMAGEINPUT:
	case SLIM_EDITOR_BIND_FLOATIFRAME:
	case SLIM_EDITOR_BIND_FLOATEMBED:
	case SLIM_EDITOR_BIND_FLOATPROG:
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TElementStyleReader_Lock(&reader, &element->fCurrentStyle, TPageEditor_ElementStyleClass(self));
	p_style_ex = TPageEditor_CopyBlockStyleEx(self, block->fStyleEx, &style_ex);
	TPageEditor_ComputeBlockRelOffset(self, &reader, block, &style_ex, w, h);
	TPageEditor_UpdateBlockStyleEx(self, &block->fStyleEx, p_style_ex);
	TElementStyleReader_Unlock(&reader);
	TPageEditor_UnlockItem(self, in_element_pix);

	TPageEditor_UnlockItem(self, block_pix);
	return slim_true;
}

slim_bool
TPageEditor_Compute0FloatBlockStyle(TPageEditor *self, slim_pix in_element_pix)
{
	return TPageEditor_Compute0BlockStyle(self, in_element_pix);
}

void
TPageEditor_Compute1FloatBlockStyle(TPageEditor *self, slim_pix in_element_pix,
	TEditorStyle_Block *out_style, TEditorStyle_BlockEx *out_style_ex)
{
	TPageEditor_Compute1BlockStyle(self, in_element_pix, out_style, out_style_ex);
}

slim_bool
TPageEditor_Compute2FloatBlockStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix block_pix;
	TEditorItem_Element *element;
	TEditorItem_Block *block;
	TEditorStyle_BlockEx style_ex, *p_style_ex;
	TElementStyleClass *style_class;
	TElementStyle *cur_style;
	TElementStyleReader reader;
	slim_int parent_width, parent_height, unit;

	block_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	TPageEditor_AncestorContBlock(self, in_element_pix, &parent_width, &parent_height);

	element = TPageEditor_LockItem(self, in_element_pix);
	block = TPageEditor_LockItem(self, block_pix);
	style_class = TPageEditor_ElementStyleClass(self);
	cur_style = &element->fCurrentStyle;

	p_style_ex = TPageEditor_CopyBlockStyleEx(self, block->fStyleEx, &style_ex);

	TElementStyleReader_Locate(&reader, cur_style, style_class);
	TPageEditor_ComputeFloatBlockDimension(self, &reader, block_pix, block, p_style_ex, parent_width, parent_height);
	p_style_ex->fTextIndent = TElementStyleReader_TextIndent(&reader, &unit);
	if (unit == SLIM_STYLE_UNIT_PERCENT) {
		p_style_ex->fTextIndent = slim_www_adjust_coord2(p_style_ex->fTextIndent,
			parent_width, 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
	}
	TPageEditor_ComputeBlockRelOffset(self, &reader, block, &style_ex, parent_width, parent_height);
	TElementStyleReader_Unlocate(&reader);

	TPageEditor_UpdateBlockStyleEx(self, &block->fStyleEx, p_style_ex);

	TPageEditor_UnlockItem(self, block_pix);
	TPageEditor_UnlockItem(self, in_element_pix);
	return slim_true;
}

slim_bool
TPageEditor_Compute0AbsoluteBlockStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix block_pix, fb_pix;
	slim_int width, unit;
	TEditorItem_FloatBase *fb;
	TEditorItem_Element *element;
	TEditorItem_Block *block;
	TEditorStyle_BlockEx style_ex, *p_style_ex;
	TEditorStyle_BlockDisplayEx disp_style_ex, *p_disp_style_ex;
	TElementStyleClass *style_class;
	TElementStyle *cur_style;
	TElementStyleReader reader;

	block_pix = TPageEditor_ElementBoxPix(self, in_element_pix);

	element = TPageEditor_LockItem(self, in_element_pix);
	block = TPageEditor_LockItem(self, block_pix);
	style_class = TPageEditor_ElementStyleClass(self);
	cur_style = &element->fCurrentStyle;

	p_style_ex = TPageEditor_CopyBlockStyleEx(self, block->fStyleEx, &style_ex);
	TElementStyleReader_Lock(&reader, cur_style, style_class);
	PageEditor_Compute0AbsoluteBlockStyleEx(&reader, p_style_ex, TBrowserPane_Mag(self->fPane));
	TPageEditor_UpdateBlockStyleEx(self, &block->fStyleEx, p_style_ex);

	p_disp_style_ex = TPageEditor_CopyBlockDisplayStyleEx(self, block->fDisplayStyleEx, &disp_style_ex);
	if (!TPageEditor_Compute0BlockDisplayStyleEx(self, in_element_pix, block, &reader, p_disp_style_ex))
		goto error_exit;
	TPageEditor_ComputeBlockClipRect(self, &reader, block, p_disp_style_ex);
	width = TElementStyleReader_Width(&reader, &unit);
	fb_pix = TPageEditor_ParentItem(self, block_pix);
	fb = TPageEditor_LocateItem(self, fb_pix);
	if (width < 0)
		fb->fFlag |= SLIM_EDITOR_FLOATBASE_SHRINKTOFIT;
	else
		fb->fFlag &= ~SLIM_EDITOR_FLOATBASE_SHRINKTOFIT;
	TPageEditor_UnlocateItem(self, fb_pix);
	TElementStyleReader_Unlock(&reader);

	TPageEditor_UpdateBlockDisplayStyleEx(self, &block->fDisplayStyleEx, p_disp_style_ex);

	TPageEditor_UnlockItem(self, block_pix);
	TPageEditor_UnlockItem(self, in_element_pix);
	return slim_true;
	
error_exit:
	TElementStyleReader_Unlock(&reader);
	TPageEditor_UnlockItem(self, block_pix);
	TPageEditor_UnlockItem(self, in_element_pix);
	return slim_false;
}

slim_bool
TPageEditor_Compute2AbsoluteBlockStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix block_pix, fb_pix, cont_pix;
	TEditorDimensionInfo info;
	TEditorItem_Element *element;
	TEditorItem_FloatBase *fb;
	TEditorItem_Block *block, *cont_block;
	TEditorItem_AbsoluteMark *absmark;
	TEditorStyle_BlockEx style_ex, *p_style_ex;
	TElementStyleReader reader;
	TElementStyleClass *style_class;
	TElementStyle *cur_style;
	slim_int cont_w, cont_h, i, unit, preferred_min_width, preferred_width;
	slim_bool x_is_auto, y_is_auto, delayed_format;

	block_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, block_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	element = TPageEditor_LockItem(self, in_element_pix);
	style_class = TPageEditor_ElementStyleClass(self);
	cur_style = &element->fCurrentStyle;

	TElementStyleReader_Lock(&reader, cur_style, style_class);

	fb_pix = TPageEditor_ParentItem(self, block_pix);
	fb = TPageEditor_LockItem(self, fb_pix);
	if (fb->fFlag & SLIM_EDITOR_FLOATBASE_SHRINKTOFIT) {
		absmark = TPageEditor_LocateItem(self, fb->fMark);
		preferred_min_width = absmark->fMeasureMinWidth;
		if (fb->fFlag & SLIM_EDITOR_FLOATBASE_EXPANDWIDTH)
			preferred_width = SLIM_INT_MAX;
		else
			preferred_width = absmark->fMeasureMaxWidth;
		TPageEditor_UnlocateItem(self, fb->fMark);
	} else {
		preferred_min_width = -1;
		preferred_width = -1;
	}
	TPageEditor_ContainingBlockSize(self, in_element_pix, &cont_w, &cont_h, &cont_pix);
	TPageEditor_ComputeAbsoluteBlockDimension(self, &reader,
			cont_w, preferred_min_width, preferred_width, cont_h,
			&info, &x_is_auto, &y_is_auto, &delayed_format);

	if (delayed_format && SLIM_EDITOR_FLOATBASE_ISABSOLUTE(fb)) {
		fb->fFlag |= SLIM_EDITOR_FLOATBASE_DELAYEDFORMAT;
	} else {
		fb->fFlag &= ~SLIM_EDITOR_FLOATBASE_DELAYEDFORMAT;
	}
	
	block = TPageEditor_LockItem(self, block_pix);
	p_style_ex = TPageEditor_CopyBlockStyleEx(self, block->fStyleEx, &style_ex);
	for (i = 0; i < SLIM_STYLE_EDGES; i++){
		block->fStyle.fMargin[i] = info.fMargin[i].u.Integer;
		p_style_ex->fBorderWidth[i] = info.fBorderWidth[i].u.Integer;
		p_style_ex->fPadding[i] = info.fPadding[i].u.Integer;
	}
	block->fStyle.fWidth = info.fWidth.u.Integer;
	p_style_ex->fHeight = info.fHeight.u.Integer;
	p_style_ex->fOriginHeight = info.fHeight.u.Integer;
	p_style_ex->fMinHeight = info.fMinHeight.u.Integer;
	p_style_ex->fMaxHeight = info.fMaxHeight.u.Integer;

	if (!(self->fEditorFlag & SLIM_EDITOR_REPLACE_REDRAW)) {
		TPageEditor_AdjustAbsolutePosition(self, fb, cont_pix,
			info.fLeft.u.Integer, info.fTop.u.Integer, x_is_auto, y_is_auto);
	}
	if (self->fEditorFlag & SLIM_EDITOR_REPLACE_REPOSITION) {
		TPageEditor_AdjustCloseFloatBasePosition(self, fb_pix, fb);
	}

	p_style_ex->fTextIndent = TElementStyleReader_TextIndent(&reader, &unit);
	if (unit == SLIM_STYLE_UNIT_PERCENT) {
		cont_block = TPageEditor_LocateItem(self, cont_pix);
		p_style_ex->fTextIndent = slim_www_adjust_coord2(p_style_ex->fTextIndent,
			cont_block->fStyle.fWidth, 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
		TPageEditor_UnlocateItem(self, cont_pix);
	}

	TPageEditor_UpdateBlockStyleEx(self, &block->fStyleEx, p_style_ex);

	TPageEditor_UnlockItem(self, block_pix);
	
	TPageEditor_UnlockItem(self, fb_pix);
	TElementStyleReader_Unlock(&reader);
	TPageEditor_UnlockItem(self, in_element_pix);
	return slim_true;
}

slim_bool
TPageEditor_Compute0TableStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix block_pix, table_pix;
	TElementStyle *cur_style;
	TElementStyleClass *style_class;
	TEditorItem_Element *element;
	TEditorItem_Table *table;
	TEditorItem_Block *block;
	TEditorStyle_BlockEx style_ex, *p_style_ex;
	TEditorStyle_BlockDisplayEx disp_style_ex, *p_disp_style_ex;
	slim_int visibility, unit, err, e;
	TElementStyleReader reader;
	slim_bool left_is_auto, right_is_auto, width_is_auto;
	slim_int left_flag, right_flag;
#if 1
	slim_bool ignore_text_align = slim_true;
#else
	slim_bool ignore_text_align = slim_false;
#endif

	style_class = TPageEditor_ElementStyleClass(self);
	block_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	table_pix = TPageEditor_LastChild(self, block_pix);

	element = TPageEditor_LockItem(self, in_element_pix);
	table = TPageEditor_LockItem(self, table_pix);
	block = TPageEditor_LockItem(self, block_pix);
	cur_style = &element->fCurrentStyle;

	TElementStyleReader_Lock(&reader, cur_style, style_class);
	table->fStyle.fWidth = TElementStyleReader_Width(&reader, &unit);
	width_is_auto = (table->fStyle.fWidth == -1);
	if (table->fStyle.fWidth != -1 && unit == SLIM_STYLE_UNIT_PX) {
		table->fStyle.fWidthIsAuto = slim_false;
	} else {
		table->fStyle.fWidth = 0;
		table->fStyle.fWidthIsAuto = slim_true;
	}
	table->fStyle.fHeight = TElementStyleReader_Height(&reader, &unit);
	if (table->fStyle.fHeight != -1 && unit != SLIM_STYLE_UNIT_PX)
		table->fStyle.fHeight = -1;
	TElementStyleReader_BorderWidth(&reader, table->fStyle.fBorderWidth, TBrowserPane_Mag(self->fPane));
	table->fStyle.fBorderCollapse = TElementStyleReader_BorderCollapse(&reader);
	if (width_is_auto)
		table->fStyle.fTableLayout = TPageEditor_ElementStyleClass(self)->fPreference->fTableLayout;
	else
		table->fStyle.fTableLayout = TElementStyleReader_TableLayout(&reader);

	TElementStyleReader_BorderColor(&reader, table->fDisplayStyle.fBorderColor);
	TElementStyleReader_BorderStyle(&reader, table->fDisplayStyle.fBorderStyle);
	table->fDisplayStyle.fBackgroundColor = TElementStyleReader_BackgroundColor(&reader);

	err = TPageEditor_PrepareBlockBackgroundImage(self, in_element_pix, &reader,
		&table->fDisplayStyle.fBackgroundImage, &table->fDisplayStyle.fBackgroundAttachment);
	if (err == SLIM_E_NOMEM)
		goto error_exit;
	table->fDisplayStyle.fBackgroundPosition[SLIM_STYLE_X] =
		TElementStyleReader_BackgroundPosition(&reader, SLIM_STYLE_X,
										 &table->fDisplayStyle.fBackgroundPositionUnit[SLIM_STYLE_X]);
	table->fDisplayStyle.fBackgroundPosition[SLIM_STYLE_Y] =
		TElementStyleReader_BackgroundPosition(&reader, SLIM_STYLE_Y,
										 &table->fDisplayStyle.fBackgroundPositionUnit[SLIM_STYLE_Y]);
	table->fDisplayStyle.fBackgroundRepeat = TElementStyleReader_BackgroundRepeat(&reader);
	visibility = (*self->fClass->fReadElementStyleVisibilityProc)(self, in_element_pix, &reader);
	table->fDisplayStyle.fVisibility = visibility;
	table->fDisplayStyle.fOutlineStyle = TElementStyleReader_OutlineStyle(&reader);
	if (table->fDisplayStyle.fOutlineStyle == SLIM_STYLE_ENUM_NONE)
		table->fDisplayStyle.fOutlineWidth = 0;
	else
		table->fDisplayStyle.fOutlineWidth = TElementStyleReader_OutlineWidth(&reader, TBrowserPane_Mag(self->fPane));
	table->fDisplayStyle.fOutlineOffset = TElementStyleReader_OutlineOffset(&reader);
	TElementStyleReader_OutlineColor(&reader, &e, &table->fDisplayStyle.fOutlineColor);

	TElementStyleReader_BorderSpacing(&reader, &table->fStyle.fHSpacing, &table->fStyle.fVSpacing);

	block->fStyle.fWidth = -1;
	PageEditor_ComputeMarginX(&reader, block->fStyle.fMargin, 0, &left_is_auto, &left_flag, &right_is_auto, &right_flag);
	PageEditor_ComputePadding0(&reader, table->fStyle.fPadding);
	TPageEditor_RestrictBlockMarginPadding(self, &reader, slim_nil, block->fStyle.fMargin, table->fStyle.fPadding, slim_nil);
#if 0
	if (TPageEditor_HTMLQuirksMode(self)) {
		if ((left_flag & SLIM_STYLE_TYPEMASK) != SLIM_STYLE_TYPE_MLATTR)
			left_is_auto = slim_false;
		if ((right_flag & SLIM_STYLE_TYPEMASK) != SLIM_STYLE_TYPE_MLATTR)
			right_is_auto = slim_false;
	}
#endif
	if (left_is_auto) {
		if (right_is_auto)
			table->fStyle.fTableAlign = SLIM_STYLE_ENUM_CENTER;
		else
			table->fStyle.fTableAlign = SLIM_STYLE_ENUM_RIGHT;
	} else if (right_is_auto) {
		table->fStyle.fTableAlign = SLIM_STYLE_ENUM_LEFT;
	} else {
		TElementStyleReader parent_reader;
		TEditorItem_Element *parent_element;
		slim_pix parent_element_pix;

		parent_element_pix = TPageEditor_ParentItem(self, in_element_pix);
		parent_element = TPageEditor_LocateItem(self, parent_element_pix);
		TElementStyleReader_Locate(&parent_reader, &parent_element->fCurrentStyle, style_class);
		table->fStyle.fTableAlign = TElementStyleReader_TextAlign(&parent_reader);
		TElementStyleReader_Unlocate(&parent_reader);
		TPageEditor_UnlocateItem(self, parent_element_pix);
		switch (table->fStyle.fTableAlign) {
		case SLIM_STYLE_ENUM_X_LEFT:
			table->fStyle.fTableAlign = SLIM_STYLE_ENUM_LEFT;
			break;
		case SLIM_STYLE_ENUM_X_CENTER:
			table->fStyle.fTableAlign = SLIM_STYLE_ENUM_CENTER;
			break;
		case SLIM_STYLE_ENUM_X_RIGHT:
			table->fStyle.fTableAlign = SLIM_STYLE_ENUM_RIGHT;
			break;
		case SLIM_STYLE_ENUM_LEFT:
		case SLIM_STYLE_ENUM_CENTER:
		case SLIM_STYLE_ENUM_RIGHT:
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
			if (!ignore_text_align)
				break;
#endif
			/* fall through */
		default:
			table->fStyle.fTableAlign = style_class->fPreference->fTextAlign; /* Ugh!: */
			break;
		}
	}

	/* block style_ex */
	p_style_ex = TPageEditor_CopyBlockStyleEx(self, block->fStyleEx, &style_ex);
	p_style_ex->fClear = TElementStyleReader_Clear(&reader);
	p_style_ex->fRelX = p_style_ex->fRelY = 0;
	TPageEditor_UpdateBlockStyleEx(self, &block->fStyleEx, p_style_ex);

	p_disp_style_ex = TPageEditor_CopyBlockDisplayStyleEx(self, block->fDisplayStyleEx, &disp_style_ex);
	p_disp_style_ex->fVisibility = visibility;
	TPageEditor_UpdateBlockDisplayStyleEx(self, &block->fDisplayStyleEx, p_disp_style_ex);

	TElementStyleReader_Unlock(&reader);

	TPageEditor_UnlockItem(self, block_pix);
	TPageEditor_UnlockItem(self, table_pix);
	TPageEditor_UnlockItem(self, in_element_pix);

	return slim_true;
error_exit:
	TElementStyleReader_Unlock(&reader);
	TPageEditor_UnlockItem(self, block_pix);
	TPageEditor_UnlockItem(self, table_pix);
	TPageEditor_UnlockItem(self, in_element_pix);

	return slim_false;
}

void
TPageEditor_Compute1TableBlockStyle(TPageEditor *self, slim_pix in_element_pix,
	TEditorStyle_Block *out_style, TEditorStyle_BlockEx *out_style_ex)
{
	TEditorItem_Element *element;
	TElementStyleClass *style_class;
	TElementStyle *cur_style;
	TElementStyleReader reader;

	element = TPageEditor_LocateItem(self, in_element_pix);
	style_class = TPageEditor_ElementStyleClass(self);
	cur_style = &element->fCurrentStyle;
	TElementStyleReader_Locate(&reader, cur_style, style_class);
	out_style->fWidth = -1;
	PageEditor_ComputeMargin0(&reader, out_style->fMargin);
	TPageEditor_RestrictBlockMarginPadding(self, &reader, slim_nil, out_style->fMargin, slim_nil, slim_nil);
	out_style_ex->fBorderWidth[SLIM_STYLE_LEFT] = out_style_ex->fBorderWidth[SLIM_STYLE_RIGHT] = 0;
	out_style_ex->fPadding[SLIM_STYLE_LEFT] = out_style_ex->fPadding[SLIM_STYLE_RIGHT] = 0;
	out_style_ex->fMinWidth = 0;
	out_style_ex->fMaxWidth = SLIM_INT_MAX;
	TElementStyleReader_Unlocate(&reader);
	TPageEditor_UnlocateItem(self, in_element_pix);
}

void
TPageEditor_Compute1TableStyle(TPageEditor *self, slim_pix in_element_pix, TEditorStyle_Table *out_style)
{
	TElementStyle *cur_style;
	TElementStyleClass *style_class;
	TEditorItem_Element *element;
	slim_int unit;
	TElementStyleReader reader;

	style_class = TPageEditor_ElementStyleClass(self);
	element = TPageEditor_LocateItem(self, in_element_pix);
	cur_style = &element->fCurrentStyle;
	TElementStyleReader_Locate(&reader, cur_style, style_class);
	out_style->fWidth = TElementStyleReader_Width(&reader, &unit);
	if (out_style->fWidth != -1 && unit == SLIM_STYLE_UNIT_PX) {
		out_style->fWidthIsAuto = slim_false;
	} else {
		out_style->fWidth = 0;
		out_style->fWidthIsAuto = slim_true;
	}
	TElementStyleReader_BorderWidth(&reader, out_style->fBorderWidth, TBrowserPane_Mag(self->fPane));
	PageEditor_ComputePadding0(&reader, out_style->fPadding);
	TPageEditor_RestrictBlockMarginPadding(self, &reader, slim_nil, slim_nil, out_style->fPadding, slim_nil);
	out_style->fBorderCollapse = TElementStyleReader_BorderCollapse(&reader);
	TElementStyleReader_Unlocate(&reader);
	TPageEditor_UnlocateItem(self, in_element_pix);
}

void
TPageEditor_Compute1AnonTableStyle(TPageEditor *self, slim_pix in_element_pix, TEditorStyle_Table *out_style)
{
	out_style->fWidth = 0;
	out_style->fWidthIsAuto = slim_true;
	out_style->fBorderWidth[SLIM_STYLE_LEFT] = out_style->fBorderWidth[SLIM_STYLE_RIGHT] = 0;
	out_style->fPadding[SLIM_STYLE_LEFT] = out_style->fPadding[SLIM_STYLE_RIGHT] = 0;
	out_style->fBorderCollapse = SLIM_STYLE_ENUM_SEPARATE;
}

slim_bool
TPageEditor_Compute2TableStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix block_pix, table_pix;
	TElementStyle *cur_style;
	TElementStyleClass *style_class;
	TElementStyleReader reader;
	TEditorItem_Element *element;
	TEditorItem_Block *block;
	TEditorStyle_BlockEx style_ex, *p_style_ex;
	TEditorItem_Table *table;
	slim_int parent_width, parent_height;

	style_class = TPageEditor_ElementStyleClass(self);
	block_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	table_pix = TPageEditor_LastChild(self, block_pix);
	TPageEditor_AncestorContBlock(self, in_element_pix, &parent_width, &parent_height);

	block = TPageEditor_LockItem(self, block_pix);
	p_style_ex = TPageEditor_CopyBlockStyleEx(self, block->fStyleEx, &style_ex);
	
	element = TPageEditor_LocateItem(self, in_element_pix);

	table = TPageEditor_LocateItem(self, table_pix);
	cur_style = &element->fCurrentStyle;

	TElementStyleReader_Locate(&reader, cur_style, style_class);
	TPageEditor_ComputeTableDimension(self, &reader, block_pix, block, table, parent_width, parent_width, parent_height);
	TElementStyleReader_BorderSpacing(&reader, &table->fStyle.fHSpacing, &table->fStyle.fVSpacing);

	TPageEditor_ComputeBlockRelOffset(self, &reader, block, &style_ex, parent_width, parent_height);

	TElementStyleReader_Unlocate(&reader);

	TPageEditor_UnlocateItem(self, table_pix);
	TPageEditor_UnlocateItem(self, in_element_pix);

	TPageEditor_UpdateBlockStyleEx(self, &block->fStyleEx, p_style_ex);

	TPageEditor_UnlockItem(self, block_pix);

	return slim_true;
}

slim_bool
TPageEditor_AdjustTableToAvailWidth(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix block_pix, table_pix;
	TElementStyleReader reader;
	TEditorItem_Element *element;
	TEditorItem_Block *block;
	TEditorItem_Table *table;
	slim_int parent_width, available_width, parent_height, leftedge, rightedge;

	block_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	TPageEditor_AncestorContBlock(self, in_element_pix, &parent_width, &parent_height);

	block = TPageEditor_LocateItem(self, block_pix);

	/* available width */
	TPageEditor_CalcAvailWidth(self, TPageEditor_AncestorBlock(self, block_pix), block->fRect.fY, &leftedge, &rightedge);
	available_width = rightedge - leftedge;

	if (available_width != parent_width) {
		element = TPageEditor_LocateItem(self, in_element_pix);
		table_pix = TPageEditor_LastChild(self, block_pix);
		table = TPageEditor_LocateItem(self, table_pix);
		TElementStyleReader_Locate(&reader, &element->fCurrentStyle, TPageEditor_ElementStyleClass(self));
		TPageEditor_ComputeTableDimension(self, &reader, block_pix, block, table,
			parent_width, available_width, parent_height);
		TElementStyleReader_BorderSpacing(&reader, &table->fStyle.fHSpacing, &table->fStyle.fVSpacing);
		TElementStyleReader_Unlocate(&reader);
		TPageEditor_UnlocateItem(self, table_pix);
		TPageEditor_UnlocateItem(self, in_element_pix);
	}

	TPageEditor_UnlocateItem(self, block_pix);

	return slim_true;
}

slim_bool
TPageEditor_Compute0TableFloatBlockStyle(TPageEditor *self, slim_pix in_element_pix)
{
	TElementStyle *cur_style;
	TElementStyleClass *style_class;
	TElementStyleReader reader;
	TEditorStyle_BlockDisplayEx disp_style_ex, *p_disp_style_ex;
	TEditorItem_Block *block;
	TEditorItem_Element *element;
	slim_pix box_pix, fb_pix, block_pix;
	slim_int width, unit;
	TEditorItem_FloatBase *fb;

	style_class = TPageEditor_ElementStyleClass(self);
	box_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, box_pix) != SLIM_EDITOR_TYPEID_INLINE);
	fb_pix = TPageEditor_AncestorFloatBase(self, box_pix);
	block_pix = TPageEditor_FirstChild(self, fb_pix);

	block = TPageEditor_LockItem(self, block_pix);
	SLIM_ASSERT(block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
	element = TPageEditor_LockItem(self, in_element_pix);
	cur_style = &element->fCurrentStyle;
	TElementStyleReader_Lock(&reader, cur_style, style_class);

	block->fStyle.fWidth = -1;
	block->fStyle.fMargin[SLIM_STYLE_TOP] = 0;
	block->fStyle.fMargin[SLIM_STYLE_RIGHT] = 0;
	block->fStyle.fMargin[SLIM_STYLE_BOTTOM] = 0;
	block->fStyle.fMargin[SLIM_STYLE_LEFT] = 0;

	width = TElementStyleReader_Width(&reader, &unit);
	fb_pix = TPageEditor_ParentItem(self, block_pix);
	fb = TPageEditor_LocateItem(self, fb_pix);
	if (width < 0)
		fb->fFlag |= SLIM_EDITOR_FLOATBASE_SHRINKTOFIT;
	else
		fb->fFlag &= ~SLIM_EDITOR_FLOATBASE_SHRINKTOFIT;
	TPageEditor_UnlocateItem(self, fb_pix);

	p_disp_style_ex = TPageEditor_CopyBlockDisplayStyleEx(self, block->fDisplayStyleEx, &disp_style_ex);
	p_disp_style_ex->fVisibility = (*self->fClass->fReadElementStyleVisibilityProc)(self, in_element_pix, &reader);
	if (element->fBindType == SLIM_EDITOR_BIND_ABSOLUTETABLE) {
		TPageEditor_ComputeBlockClipRect(self, &reader, block, p_disp_style_ex);
	}
	TPageEditor_UpdateBlockDisplayStyleEx(self, &block->fDisplayStyleEx, p_disp_style_ex);

	TElementStyleReader_Unlock(&reader);
	TPageEditor_UnlockItem(self, in_element_pix);
	TPageEditor_UnlockItem(self, block_pix);
	return slim_true;
}

void
TPageEditor_Compute1TableFloatBlockStyle(TPageEditor *self, slim_pix in_element_pix,
	TEditorStyle_Block *out_style, TEditorStyle_BlockEx *out_style_ex)
{
	TPageEditor_Compute1AnonBlockStyle(self, in_element_pix, out_style, out_style_ex);
}

slim_bool
TPageEditor_Compute2TableFloatBlockStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix box_pix, fb_pix, block_pix;
	TEditorItem_Element *element;
	TEditorItem_Block *block;
	TEditorStyle_BlockEx style_ex, *p_style_ex;
	TElementStyleReader reader;
	TElementStyleClass *style_class;
	TElementStyle *cur_style;
	slim_pix table_block_pix, table_pix;
	TEditorItem_Block *table_block;
	TEditorItem_Table *table;
	slim_int parent_width, parent_height;

	box_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	fb_pix = TPageEditor_AncestorFloatBase(self, box_pix);
	block_pix = TPageEditor_FirstChild(self, fb_pix);
	TPageEditor_AncestorContBlock(self, in_element_pix, &parent_width, &parent_height);

	element = TPageEditor_LockItem(self, in_element_pix);
	block = TPageEditor_LockItem(self, block_pix);
	style_class = TPageEditor_ElementStyleClass(self);
	cur_style = &element->fCurrentStyle;

	p_style_ex = TPageEditor_CopyBlockStyleEx(self, block->fStyleEx, &style_ex);

	TElementStyleReader_Locate(&reader, cur_style, style_class);
	table_block_pix = TPageEditor_LastChild(self, block_pix); SLIM_ASSERT(table_block_pix);
	table_pix = TPageEditor_LastChild(self, table_block_pix); SLIM_ASSERT(table_pix);
	table_block = TPageEditor_LocateItem(self, table_block_pix);
	table = TPageEditor_LocateItem(self, table_pix);
	TPageEditor_ComputeFloatTableDimension(self, &reader, block_pix, block, p_style_ex, table_block,
		table, parent_width, parent_height);
	TPageEditor_UnlocateItem(self, table_pix);
	TPageEditor_UnlocateItem(self, table_block_pix);
	TPageEditor_ComputeBlockRelOffset(self, &reader, block, &style_ex, parent_width, parent_height);
	TElementStyleReader_Unlocate(&reader);

	TPageEditor_UpdateBlockStyleEx(self, &block->fStyleEx, p_style_ex);

	TPageEditor_UnlockItem(self, block_pix);
	TPageEditor_UnlockItem(self, in_element_pix);
	return slim_true;
}

slim_bool
TPageEditor_Compute2TableAbsoluteBlockStyle(TPageEditor *self, slim_pix in_element_pix)
{
	TEditorDimensionInfo info;
	slim_pix box_pix, fb_pix, block_pix;
	slim_pix cont_pix;
	TEditorItem_Element *element;
	TEditorItem_Block *block, *cont;
	TEditorItem_FloatBase *fb;
	TEditorItem_AbsoluteMark *absmark;
	TEditorStyle_BlockEx style_ex, *p_style_ex;
	TEditorStyle_BlockEx *cont_style_ex;
	TElementStyleReader reader;
	TElementStyleClass *style_class;
	TElementStyle *cur_style;
	slim_pix table_block_pix, table_pix;
	TEditorItem_Block *table_block;
	TEditorItem_Table *table;
	slim_int i, w, h, preferred_min_width, preferred_width;
	slim_bool x_is_auto, y_is_auto, delayed_format, width_auto;

	box_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	fb_pix = TPageEditor_AncestorFloatBase(self, box_pix);
	TPageEditor_ContBlockSizeOfAbsolute(self, fb_pix, &w, &h, &cont_pix);
	SLIM_ASSERT(cont_pix != slim_pix_nil);
	fb = TPageEditor_LockItem(self, fb_pix);
	block_pix = TPageEditor_FirstChild(self, fb_pix);

	element = TPageEditor_LockItem(self, in_element_pix);
	block = TPageEditor_LockItem(self, block_pix);
	cont = TPageEditor_LockItem(self, cont_pix);
	cont_style_ex = TPageEditor_LockBlockStyleEx(self, cont_pix);
	SLIM_ASSERT(cont_style_ex != slim_nil);

	style_class = TPageEditor_ElementStyleClass(self);
	cur_style = &element->fCurrentStyle;

	p_style_ex = TPageEditor_CopyBlockStyleEx(self, block->fStyleEx, &style_ex);

	TElementStyleReader_Lock(&reader, cur_style, style_class);
	if (fb->fFlag & SLIM_EDITOR_FLOATBASE_SHRINKTOFIT) {
		absmark = TPageEditor_LocateItem(self, fb->fMark);
		preferred_min_width = absmark->fMeasureMinWidth;
		preferred_width = absmark->fMeasureMaxWidth;
		TPageEditor_UnlocateItem(self, fb->fMark);
	} else {
		preferred_min_width = -1;
		preferred_width = -1;
	}
	PageEditor_ComputeTableAbsoluteBlockDimension(self, &reader,
		cont, cont_style_ex, preferred_min_width, preferred_width,
		&info, &x_is_auto, &y_is_auto, &delayed_format, &width_auto);
	if (delayed_format && SLIM_EDITOR_FLOATBASE_ISABSOLUTE(fb)) {
		fb->fFlag |= SLIM_EDITOR_FLOATBASE_DELAYEDFORMAT;
	} else {
		fb->fFlag &= ~SLIM_EDITOR_FLOATBASE_DELAYEDFORMAT;
	}

	for (i = 0; i < SLIM_STYLE_EDGES; i++){
		block->fStyle.fMargin[i] = info.fMargin[i].u.Integer;
		p_style_ex->fBorderWidth[i] = info.fBorderWidth[i].u.Integer;
		p_style_ex->fPadding[i] = info.fPadding[i].u.Integer;
	}
	if (!width_auto)
		block->fStyle.fWidth = info.fWidth.u.Integer;
	else {
		SLIM_ASSERT(!(cont->fBlockFlag & SLIM_EDITOR_BLOCK_AUTOWIDTH));
		block->fStyle.fWidth = cont->fStyle.fWidth;
		block->fStyle.fWidth -= (info.fMargin[SLIM_STYLE_LEFT].u.Integer + info.fMargin[SLIM_STYLE_RIGHT].u.Integer);
		if (block->fStyle.fWidth < 0)
			block->fStyle.fWidth = 0;
	}
	p_style_ex->fHeight = info.fHeight.u.Integer;

	table_block_pix = TPageEditor_LastChild(self, block_pix);
	table_pix = TPageEditor_LastChild(self, table_block_pix);

	table_block = TPageEditor_LocateItem(self, table_block_pix);
	table = TPageEditor_LocateItem(self, table_pix);
	for(i = 0; i < SLIM_STYLE_EDGES; i++) {
		table_block->fStyle.fMargin[i] = block->fStyle.fMargin[i];
		table->fStyle.fBorderWidth[i] = p_style_ex->fBorderWidth[i];
		block->fStyle.fMargin[i] = 0;
		p_style_ex->fBorderWidth[i] = 0;
		p_style_ex->fPadding[i] = 0;
	}
	table->fStyle.fWidth = block->fStyle.fWidth;
	table->fStyle.fWidthIsAuto = width_auto;
	table->fStyle.fHeight = p_style_ex->fHeight;
	block->fStyle.fWidth = -1;
	p_style_ex->fHeight = -1;
	p_style_ex->fOriginHeight = -1;

	TPageEditor_UnlocateItem(self, table_pix);
	TPageEditor_UnlocateItem(self, table_block_pix);

	if (!(self->fEditorFlag & SLIM_EDITOR_REPLACE_REDRAW)) {
		TPageEditor_AdjustAbsolutePosition(self, fb, cont_pix,
			info.fLeft.u.Integer, info.fTop.u.Integer, x_is_auto, y_is_auto);
	}
	if (self->fEditorFlag & SLIM_EDITOR_REPLACE_REPOSITION) {
		TPageEditor_AdjustCloseFloatBasePosition(self, fb_pix, fb);
	}

	TElementStyleReader_Unlock(&reader);

	TPageEditor_UpdateBlockStyleEx(self, &block->fStyleEx, p_style_ex);

	TPageEditor_UnlockBlockStyleEx(self, cont_pix);
	TPageEditor_UnlockItem(self, cont_pix);
	TPageEditor_UnlockItem(self, block_pix);
	TPageEditor_UnlockItem(self, in_element_pix);
	TPageEditor_UnlockItem(self, fb_pix);
	return slim_true;
}

slim_bool
TPageEditor_Compute0TCellStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix block_pix, tcell_pix;
	TElementStyle *cur_style;
	TElementStyleClass *style_class;
	TEditorItem_Element *element;
	TEditorItem_Block *block;
	TEditorItem_TCell *tcell;
	slim_int visibility, unit, err, empty_cells, e, overflow_x, overflow_y;
	TEditorStyle_BlockEx style_ex;
	TEditorStyle_BlockDisplayEx disp_style_ex;
	TEditorStyle_TCellDisplayEx tcell_disp_style_ex;
	TElementStyleReader reader;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&tcell_disp_style_ex, 0, sizeof(TEditorStyle_TCellDisplayEx));
#endif

	style_class = TPageEditor_ElementStyleClass(self);
	block_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	tcell_pix = TPageEditor_ParentItem(self, TPageEditor_ParentItem(self, block_pix));

	element = TPageEditor_LockItem(self, in_element_pix);
	block = TPageEditor_LockItem(self, block_pix);
	tcell = TPageEditor_LockItem(self, tcell_pix);
	cur_style = &element->fCurrentStyle;

	TPageEditor_CopyBlockStyleEx(self, slim_pix_nil /* default */, &style_ex);
	TElementStyleReader_Lock(&reader, cur_style, style_class);
	style_ex.fTextAlign = TElementStyleReader_TextAlign(&reader);
	style_ex.fMaxWidth = TElementStyleReader_MaxWidth(&reader, &unit);
	if (unit == SLIM_STYLE_UNIT_PERCENT)
		style_ex.fMaxWidth = SLIM_INT_MAX;
	style_ex.fMinWidth = TElementStyleReader_MinWidth(&reader, &unit);
	if (unit == SLIM_STYLE_UNIT_PERCENT)
		style_ex.fMinWidth = 0;
	style_ex.fMaxHeight = TElementStyleReader_MaxHeight(&reader, &unit);
	if (unit == SLIM_STYLE_UNIT_PERCENT)
		style_ex.fMaxHeight = SLIM_INT_MAX;
	style_ex.fMinHeight = TElementStyleReader_MinHeight(&reader, &unit);
	if (unit == SLIM_STYLE_UNIT_PERCENT)
		style_ex.fMinHeight = 0;
	TPageEditor_UpdateBlockStyleEx(self, &block->fStyleEx, &style_ex);

	visibility = (*self->fClass->fReadElementStyleVisibilityProc)(self, in_element_pix, &reader);
	TPageEditor_CopyBlockDisplayStyleEx(self, slim_pix_nil /* default */, &disp_style_ex);
	disp_style_ex.fVisibility = visibility;
	TPageEditor_UpdateBlockDisplayStyleEx(self, &block->fDisplayStyleEx, &disp_style_ex);

	TPageEditor_CopyTCellDisplayStyleEx(self, tcell->fDisplayStyleEx, &tcell_disp_style_ex);
	TElementStyleReader_BorderStyle(&reader, tcell_disp_style_ex.fBorderStyle);
	tcell_disp_style_ex.fBackgroundColor = TElementStyleReader_BackgroundColor(&reader);
	err = TPageEditor_PrepareBlockBackgroundImage(self, in_element_pix, &reader,
		&tcell_disp_style_ex.fBackgroundImage, &tcell_disp_style_ex.fBackgroundAttachment);
	if (err == SLIM_E_NOMEM)
		goto error_exit;
	tcell_disp_style_ex.fBackgroundPosition[SLIM_STYLE_X] =
		TElementStyleReader_BackgroundPosition(&reader, SLIM_STYLE_X,
										 &tcell_disp_style_ex.fBackgroundPositionUnit[SLIM_STYLE_X]);
	tcell_disp_style_ex.fBackgroundPosition[SLIM_STYLE_Y] =
		TElementStyleReader_BackgroundPosition(&reader, SLIM_STYLE_Y,
										 &tcell_disp_style_ex.fBackgroundPositionUnit[SLIM_STYLE_Y]);
	tcell_disp_style_ex.fBackgroundRepeat = TElementStyleReader_BackgroundRepeat(&reader);
	tcell_disp_style_ex.fVisibility = visibility;
	TElementStyleReader_BorderColor(&reader, tcell_disp_style_ex.fBorderColor);
	tcell_disp_style_ex.fOutlineStyle = TElementStyleReader_OutlineStyle(&reader);
	if (tcell_disp_style_ex.fOutlineStyle == SLIM_STYLE_ENUM_NONE)
		tcell_disp_style_ex.fOutlineWidth = 0;
	else
		tcell_disp_style_ex.fOutlineWidth = TElementStyleReader_OutlineWidth(&reader, TBrowserPane_Mag(self->fPane));
	tcell_disp_style_ex.fOutlineOffset = TElementStyleReader_OutlineOffset(&reader);
	TElementStyleReader_OutlineColor(&reader, &e, &tcell_disp_style_ex.fOutlineColor);
	empty_cells = TElementStyleReader_EmptyCells(&reader);
	if (empty_cells == SLIM_STYLE_ENUM_HIDE)
		tcell->fCellFlag |= SLIM_TCELL_FLAG_STYLE_EMPTYCELLS_HIDE;
	else
		tcell->fCellFlag &= ~SLIM_TCELL_FLAG_STYLE_EMPTYCELLS_HIDE;
	TElementStyleReader_OverflowXY(&reader, &overflow_x, &overflow_y);
	if (overflow_x == SLIM_STYLE_ENUM_HIDDEN)
		tcell->fCellFlag |= SLIM_TCELL_FLAG_STYLE_OVERFLOW_HIDDEN;
	else
		tcell->fCellFlag &= ~SLIM_TCELL_FLAG_STYLE_OVERFLOW_HIDDEN;
	TElementStyleReader_Unlock(&reader);
	TPageEditor_UpdateTCellDisplayStyleEx(self, &tcell->fDisplayStyleEx, &tcell_disp_style_ex);

	TPageEditor_UnlockItem(self, tcell_pix);
	TPageEditor_UnlockItem(self, block_pix);
	TPageEditor_UnlockItem(self, in_element_pix);

	return slim_true;

error_exit:
	TElementStyleReader_Unlock(&reader);
	TPageEditor_UnlockItem(self, tcell_pix);
	TPageEditor_UnlockItem(self, block_pix);
	TPageEditor_UnlockItem(self, in_element_pix);

	return slim_false;
}

slim_bool
TPageEditor_Compute1TCellStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix block_pix, tcell_pix, table_pix;
	TElementStyle *cur_style;
	TElementStyleClass *style_class;
	TEditorItem_Element *element;
	TEditorItem_TCell *tcell;
	TEditorItem_Table *table;
	TEditorItem_Block *block;
	slim_int unit, framerules;
	TEditorStyle_TCellEx tcell_style_ex;
	TEditorStyle_TCellDisplayEx tcell_disp_style_ex;
	TElementStyleReader reader;

	style_class = TPageEditor_ElementStyleClass(self);
	block_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	tcell_pix = TPageEditor_ParentItem(self, TPageEditor_ParentItem(self, block_pix));
	table_pix = TPageEditor_ParentItem(self, tcell_pix);
	table_pix = TPageEditor_ParentItem(self, table_pix);
	table_pix = TPageEditor_ParentItem(self, table_pix);
	table = TPageEditor_LocateItem(self, table_pix);
	framerules = table->fStyle.fFrame | table->fStyle.fRules;
	TPageEditor_UnlocateItem(self, table_pix);

	element = TPageEditor_LockItem(self, in_element_pix);
	tcell = TPageEditor_LockItem(self, tcell_pix);
	cur_style = &element->fCurrentStyle;

	TElementStyleReader_Locate(&reader, cur_style, style_class);
	tcell->fStyle.fWidth = TElementStyleReader_Width(&reader, &unit);
	if (tcell->fStyle.fWidth > 0) {
		if (unit == SLIM_STYLE_UNIT_PX)
			tcell->fCellFlag |= SLIM_TCELL_FLAG_STYLE_WIDTH_PX;
		else if (unit == SLIM_STYLE_UNIT_PERCENT)
			tcell->fCellFlag |= SLIM_TCELL_FLAG_STYLE_WIDTH_PERCENT;
	}
	tcell->fStyle.fHeight = TElementStyleReader_Height(&reader, &unit);
	if (tcell->fStyle.fHeight != -1) {
		if (unit == SLIM_STYLE_UNIT_PX)
			tcell->fCellFlag |= SLIM_TCELL_FLAG_STYLE_HEIGHT_PX;
		else if (unit == SLIM_STYLE_UNIT_PERCENT)
			tcell->fCellFlag |= SLIM_TCELL_FLAG_STYLE_HEIGHT_PERCENT;
	}
	TPageEditor_CopyTCellStyleEx(self, tcell->fStyleEx, &tcell_style_ex);
	PageEditor_ComputePadding0(&reader, tcell_style_ex.fPadding);
	block = TPageEditor_LocateItem(self, block_pix);
	TPageEditor_RestrictBlockMarginPadding(self, &reader, block, slim_nil, tcell_style_ex.fPadding, slim_nil);
	TPageEditor_UnlocateItem(self, block_pix);

	TPageEditor_CopyTCellDisplayStyleEx(self, tcell->fDisplayStyleEx, &tcell_disp_style_ex);
	TElementStyleReader_TCellBorderWidthStyle(&reader, framerules, tcell_style_ex.fBorderWidth, tcell_disp_style_ex.fBorderStyle);

	TElementStyleReader_Unlocate(&reader);
	
	TPageEditor_UpdateTCellStyleEx(self, &tcell->fStyleEx, &tcell_style_ex);
	TPageEditor_UpdateTCellDisplayStyleEx(self, &tcell->fDisplayStyleEx, &tcell_disp_style_ex);

	TPageEditor_UnlockItem(self, tcell_pix);
	TPageEditor_UnlockItem(self, in_element_pix);

	return slim_true;
}

slim_bool
TPageEditor_Compute2TCellStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix block_pix, fb_pix, tcell_pix;
	TElementStyle *cur_style;
	TEditorItem_Element *element;
	TEditorItem_TCell *tcell;
	TEditorItem_Block *block;
	TEditorItem_FloatBase *fb;
	TEditorStyle_TCellEx *p_tcell_style_ex, tcell_style_ex;
	TEditorStyle_BlockEx style_ex;
	TElementStyleReader reader;
	TElementStyleClass *style_class;
	slim_int unit;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&tcell_style_ex, 0, sizeof(TEditorStyle_TCellEx));
#endif

	style_class = TPageEditor_ElementStyleClass(self);
	block_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	fb_pix = TPageEditor_ParentItem(self, block_pix);
	tcell_pix = TPageEditor_ParentItem(self, fb_pix);

	element = TPageEditor_LockItem(self, in_element_pix);
	tcell = TPageEditor_LockItem(self, tcell_pix);
	block = TPageEditor_LockItem(self, block_pix);
	cur_style = &element->fCurrentStyle;

	block->fStyle.fWidth = tcell->fRect.fWidth;
	if (tcell->fStyleEx) {
		p_tcell_style_ex = TPageEditor_LocateTCellStyleEx(self, tcell_pix);
		block->fStyle.fWidth -= p_tcell_style_ex->fBorderWidth[SLIM_STYLE_LEFT]
			+ p_tcell_style_ex->fPadding[SLIM_STYLE_LEFT] + p_tcell_style_ex->fPadding[SLIM_STYLE_RIGHT]
			+ p_tcell_style_ex->fBorderWidth[SLIM_STYLE_RIGHT];
		TPageEditor_UnlocateTCellStyleEx(self, tcell_pix);
	}
	if (TBrowserPane_IsFitIntoPane(self->fPane)){
		slim_int margin[SLIM_STYLE_EDGES];
		margin[SLIM_STYLE_LEFT] = margin[SLIM_STYLE_RIGHT] = 0;
		TPageEditor_CopyTCellStyleEx(self, tcell->fStyleEx, &tcell_style_ex);
		if (block->fStyle.fWidth < 0) {
			block->fStyle.fWidth = TPageEditor_AdjustBorderMarginPadding(self, tcell->fRect.fWidth, slim_false, 0, SLIM_INT_MAX,
				tcell_style_ex.fBorderWidth, tcell_style_ex.fPadding, margin);
		}
		if (block->fStyle.fWidth < 0) {
			block->fStyle.fWidth = 0;
			tcell->fRect.fWidth = tcell_style_ex.fBorderWidth[SLIM_STYLE_LEFT]
				+ tcell_style_ex.fBorderWidth[SLIM_STYLE_RIGHT];
		}
		fb = TPageEditor_LocateItem(self, fb_pix);
		fb->fX = tcell_style_ex.fBorderWidth[SLIM_STYLE_LEFT] + tcell_style_ex.fPadding[SLIM_STYLE_LEFT];
		TPageEditor_UnlocateItem(self, fb_pix);
		TPageEditor_UpdateTCellStyleEx(self, &tcell->fStyleEx, &tcell_style_ex);
	}
	if (block->fStyle.fWidth < 0)
		block->fStyle.fWidth = 0;

	TPageEditor_CopyBlockStyleEx(self, block->fStyleEx, &style_ex);
	TElementStyleReader_Lock(&reader, cur_style, style_class);
	style_ex.fTextIndent = TElementStyleReader_TextIndent(&reader, &unit);
	if (unit == SLIM_STYLE_UNIT_PERCENT) {
		style_ex.fTextIndent = 0;	/* Ugh!: */
	}
	TPageEditor_UpdateBlockStyleEx(self, &block->fStyleEx, &style_ex);
	TElementStyleReader_Unlock(&reader);

	TPageEditor_UnlockItem(self, block_pix);
	TPageEditor_UnlockItem(self, tcell_pix);
	TPageEditor_UnlockItem(self, in_element_pix);

	return slim_true;
}

slim_bool
TPageEditor_Compute0TCaptionStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix block_pix, tcap_pix;
	TElementStyle *cur_style;
	TElementStyleClass *style_class;
	TEditorItem_Element *element;
	TEditorItem_Block *block;
	TEditorItem_TCaption *tcap;
	TEditorStyle_BlockEx style_ex, *p_style_ex;
	TEditorStyle_BlockDisplayEx disp_style_ex, *p_disp_style_ex;
	slim_int visibility, err, e;
	TElementStyleReader reader;
	
	style_class = TPageEditor_ElementStyleClass(self);
	block_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	tcap_pix = TPageEditor_ParentItem(self, TPageEditor_ParentItem(self, block_pix));
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, tcap_pix) == SLIM_EDITOR_TYPEID_TCAPTION);

	element = TPageEditor_LockItem(self, in_element_pix);
	block = TPageEditor_LockItem(self, block_pix);
	tcap = TPageEditor_LockItem(self, tcap_pix);
	cur_style = &element->fCurrentStyle;

	block->fStyle.fWidth = -1;
	p_style_ex = TPageEditor_CopyBlockStyleEx(self, block->fStyleEx, &style_ex);
	TElementStyleReader_Lock(&reader, cur_style, style_class);
	p_style_ex->fTextAlign = TElementStyleReader_TextAlign(&reader);
	TPageEditor_UpdateBlockStyleEx(self, &block->fStyleEx, p_style_ex);

	visibility = (*self->fClass->fReadElementStyleVisibilityProc)(self, in_element_pix, &reader);
	p_disp_style_ex = TPageEditor_CopyBlockDisplayStyleEx(self, block->fDisplayStyleEx, &disp_style_ex);
	p_disp_style_ex->fVisibility = visibility;
	TPageEditor_UpdateBlockDisplayStyleEx(self, &block->fDisplayStyleEx, p_disp_style_ex);

	tcap->fStyle.fCaptionSide = TElementStyleReader_CaptionSide(&reader);
	TElementStyleReader_BorderWidth(&reader, tcap->fStyle.fBorderWidth, TBrowserPane_Mag(self->fPane));
	PageEditor_ComputePadding0(&reader, tcap->fStyle.fPadding);
	PageEditor_ComputeMargin0(&reader, tcap->fStyle.fMargin);
	TPageEditor_RestrictBlockMarginPadding(self, &reader, slim_nil, tcap->fStyle.fMargin, tcap->fStyle.fPadding, slim_nil);
	TElementStyleReader_BorderColor(&reader, tcap->fDisplayStyle.fBorderColor);
	TElementStyleReader_BorderStyle(&reader, tcap->fDisplayStyle.fBorderStyle);
	tcap->fDisplayStyle.fBackgroundColor = TElementStyleReader_BackgroundColor(&reader);
	tcap->fDisplayStyle.fBackgroundPosition[SLIM_STYLE_X] =
		TElementStyleReader_BackgroundPosition(&reader, SLIM_STYLE_X,
										 &tcap->fDisplayStyle.fBackgroundPositionUnit[SLIM_STYLE_X]);
	tcap->fDisplayStyle.fBackgroundPosition[SLIM_STYLE_Y] =
		TElementStyleReader_BackgroundPosition(&reader, SLIM_STYLE_Y,
										 &tcap->fDisplayStyle.fBackgroundPositionUnit[SLIM_STYLE_Y]);
	tcap->fDisplayStyle.fBackgroundRepeat = TElementStyleReader_BackgroundRepeat(&reader);
	tcap->fDisplayStyle.fVisibility = visibility;
	tcap->fDisplayStyle.fOutlineStyle = TElementStyleReader_OutlineStyle(&reader);
	if (tcap->fDisplayStyle.fOutlineStyle == SLIM_STYLE_ENUM_NONE)
		tcap->fDisplayStyle.fOutlineWidth = 0;
	else
		tcap->fDisplayStyle.fOutlineWidth = TElementStyleReader_OutlineWidth(&reader, TBrowserPane_Mag(self->fPane));
	tcap->fDisplayStyle.fOutlineOffset = TElementStyleReader_OutlineOffset(&reader);
	TElementStyleReader_OutlineColor(&reader, &e, &tcap->fDisplayStyle.fOutlineColor);
	err = TPageEditor_PrepareBlockBackgroundImage(self, in_element_pix, &reader,
		&tcap->fDisplayStyle.fBackgroundImage, &tcap->fDisplayStyle.fBackgroundAttachment);
	TElementStyleReader_Unlock(&reader);
	if (err == SLIM_E_NOMEM)
		goto error_exit;

	TPageEditor_UnlockItem(self, tcap_pix);
	TPageEditor_UnlockItem(self, block_pix);
	TPageEditor_UnlockItem(self, in_element_pix);
	return slim_true;

error_exit:
	TPageEditor_UnlockItem(self, tcap_pix);
	TPageEditor_UnlockItem(self, block_pix);
	TPageEditor_UnlockItem(self, in_element_pix);
	return slim_false;
}

slim_bool
TPageEditor_Compute1TCaptionStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix block_pix, tcap_pix;
	TElementStyle *cur_style;
	TElementStyleClass *style_class;
	TEditorItem_Element *element;
	TEditorItem_TCaption *tcap;
	slim_int unit;
	TElementStyleReader reader;

	style_class = TPageEditor_ElementStyleClass(self);
	block_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	tcap_pix = TPageEditor_ParentItem(self, TPageEditor_ParentItem(self, block_pix));
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, tcap_pix) == SLIM_EDITOR_TYPEID_TCAPTION);

	element = TPageEditor_LocateItem(self, in_element_pix);
	tcap = TPageEditor_LocateItem(self, tcap_pix);
	cur_style = &element->fCurrentStyle;

	TElementStyleReader_Locate(&reader, cur_style, style_class);
	tcap->fStyle.fWidth = TElementStyleReader_Width(&reader, &unit);
	if (tcap->fStyle.fWidth != -1 && unit == SLIM_STYLE_UNIT_PERCENT)
		tcap->fStyle.fWidth = 0;
	tcap->fStyle.fHeight = TElementStyleReader_Height(&reader, &unit);
	if (tcap->fStyle.fHeight != -1 && unit == SLIM_STYLE_UNIT_PERCENT)
		tcap->fStyle.fHeight = 0;
	TElementStyleReader_Unlocate(&reader);

	TPageEditor_UnlocateItem(self, tcap_pix);
	TPageEditor_UnlocateItem(self, in_element_pix);

	return slim_true;
}

slim_bool
TPageEditor_Compute2TCaptionStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix block_pix, tcap_pix;
	TEditorItem_TCaption *tcap;
	TEditorItem_Block *block;

	block_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	tcap_pix = TPageEditor_ParentItem(self, TPageEditor_ParentItem(self, block_pix));
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, tcap_pix) == SLIM_EDITOR_TYPEID_TCAPTION);

	block = TPageEditor_LocateItem(self, block_pix);
	tcap = TPageEditor_LocateItem(self, tcap_pix);

	block->fStyle.fWidth = tcap->fRect.fWidth - (tcap->fStyle.fBorderWidth[SLIM_STYLE_LEFT]
		+ tcap->fStyle.fPadding[SLIM_STYLE_LEFT] + tcap->fStyle.fPadding[SLIM_STYLE_RIGHT]
		+ tcap->fStyle.fBorderWidth[SLIM_STYLE_RIGHT]);
	if (block->fStyle.fWidth < 0)
		block->fStyle.fWidth = 0;

	TPageEditor_UnlocateItem(self, block_pix);
	TPageEditor_UnlocateItem(self, tcap_pix);

	return slim_true;
}

slim_bool
TPageEditor_Compute0TColGroupStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix tcols_pix;
	TElementStyle *cur_style;
	TElementStyleClass *style_class;
	TEditorItem_Element *element;
	TEditorItem_TColGroup *tcols;
	TElementStyleReader reader;

	style_class = TPageEditor_ElementStyleClass(self);
	tcols_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, tcols_pix) == SLIM_EDITOR_TYPEID_TCOLGROUP);

	element = TPageEditor_LocateItem(self, in_element_pix);
	tcols = TPageEditor_LocateItem(self, tcols_pix);
	cur_style = &element->fCurrentStyle;

	TElementStyleReader_Locate(&reader, cur_style, style_class);
	tcols->fWidth = TElementStyleReader_Width(&reader, &tcols->fWUnit);
	TElementStyleReader_Unlocate(&reader);

	TPageEditor_UnlocateItem(self, tcols_pix);
	TPageEditor_UnlocateItem(self, in_element_pix);

	return slim_true;
}

slim_bool
TPageEditor_Compute0TColStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix tcol_pix;
	TElementStyle *cur_style;
	TElementStyleClass *style_class;
	TEditorItem_Element *element;
	TEditorItem_TCol *tcol;
	TElementStyleReader reader;

	style_class = TPageEditor_ElementStyleClass(self);
	tcol_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, tcol_pix) == SLIM_EDITOR_TYPEID_TCOL);

	element = TPageEditor_LocateItem(self, in_element_pix);
	tcol = TPageEditor_LocateItem(self, tcol_pix);
	cur_style = &element->fCurrentStyle;

	TElementStyleReader_Locate(&reader, cur_style, style_class);
	tcol->fWidth =  TElementStyleReader_Width(&reader, &tcol->fWUnit);
	TElementStyleReader_Unlocate(&reader);

	TPageEditor_UnlocateItem(self, tcol_pix);
	TPageEditor_UnlocateItem(self, in_element_pix);

	return slim_true;
}

/* "AbsoluteAnonBlock" means implicitly inserted parent block of replaced inline element.
 * For example <img style='position: absolute;...'> */
slim_bool
TPageEditor_Compute2AbsoluteAnonBlockStyle(TPageEditor *self, slim_pix in_element_pix)
{
	TEditorDimensionInfo info;
	slim_pix inline_pix, para_pix, block_pix, fb_pix, cont_pix;
	TElementStyleClass *style_class;
	TEditorItem_Inline *inline_item;
	TEditorItem_Element *element;
	TEditorItem_Block *block;
	TEditorItem_FloatBase *fb;
	TElementStyle *cur_style;
	TElementStyleReader reader;
	TEditorStyle_InlineEx *style_ex;
	TEditorStyle_BlockEx *block_style_ex;
	slim_int w, h;
	slim_bool x_is_auto, y_is_auto, delayed_format;

	inline_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	style_class = TPageEditor_ElementStyleClass(self);
	inline_item = TPageEditor_LockItem(self, inline_pix);
	style_ex = TPageEditor_LockInlineStyleEx(self, inline_pix);
	para_pix = TPageEditor_ParentItem(self, inline_item->fParagraphItem);
	block_pix = TPageEditor_ParentItem(self, para_pix);
	fb_pix = TPageEditor_ParentItem(self, block_pix);
	fb = TPageEditor_LockItem(self, fb_pix);
	block = TPageEditor_LockItem(self, block_pix);
	block_style_ex = TPageEditor_LockBlockStyleEx(self, block_pix);
	element = TPageEditor_LockItem(self, in_element_pix);
	cur_style = &element->fCurrentStyle;

	TPageEditor_ContainingBlockSize(self, in_element_pix, &w, &h, &cont_pix);
	TElementStyleReader_Locate(&reader, cur_style, style_class);
	TPageEditor_ComputeAbsoluteAnonBlockDimension(self, &reader,
		inline_item, style_ex, block, block_style_ex,
		w, h, &info, &x_is_auto, &y_is_auto, &delayed_format);
	if (SLIM_EDITOR_FLOATBASE_ISABSOLUTE(fb)) {
		fb->fFlag |= SLIM_EDITOR_FLOATBASE_DELAYEDFORMAT;
	} else {
		fb->fFlag &= ~SLIM_EDITOR_FLOATBASE_DELAYEDFORMAT;
	}

	if (!(self->fEditorFlag & SLIM_EDITOR_REPLACE_REDRAW)) {
		TPageEditor_AdjustAbsolutePosition(self, fb, cont_pix,
			info.fLeft.u.Integer, info.fTop.u.Integer, x_is_auto, y_is_auto);
	}
	if (self->fEditorFlag & SLIM_EDITOR_REPLACE_REPOSITION) {
		TPageEditor_AdjustCloseFloatBasePosition(self, fb_pix, fb);
	}

	TElementStyleReader_Unlocate(&reader);

	TPageEditor_UnlockItem(self, in_element_pix);
	TPageEditor_UnlockBlockStyleEx(self, block_pix);
	TPageEditor_UnlockItem(self, block_pix);
	TPageEditor_UnlockItem(self, fb_pix);
	TPageEditor_UnlockInlineStyleEx(self, inline_pix);
	TPageEditor_UnlockItem(self, inline_pix);
	return slim_true;
}

void
TPageEditor_Compute1InlineBlockStyle(TPageEditor *self, slim_pix in_element_pix,
	TEditorStyle_Block *out_style, TEditorStyle_BlockEx *out_style_ex)
{
	TPageEditor_Compute1BlockStyle(self, in_element_pix, out_style, out_style_ex);
}

slim_bool
TPageEditor_Compute0ScrollStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix scell_pix, scroll_pix, scroll_fb_pix, outer_pix, outer_fb_pix;
	TEditorItem_Element *element;
	TEditorItem_Block *scell, *outer;
	TEditorItem_FloatBase *outer_fb;
	TEditorItem_Scroll *scroll;
	TEditorItem_Marquee *marquee;
	TEditorStyle_BlockEx scell_style_ex, outer_style_ex, *p_scell_style_ex, *p_outer_style_ex;
	TEditorStyle_BlockDisplayEx scell_disp_style_ex, *p_scell_disp_style_ex;
	TEditorStyle_BlockDisplayEx outer_disp_style_ex, *p_outer_disp_style_ex;
	TElementStyleClass *style_class;
	TElementStyle *cur_style;
	TElementStyleReader reader;
	slim_int bind_type, policy, width, unit, overflow_x, overflow_y;
	slim_bool shrink_to_fit, ok = slim_true;

	bind_type = TPageEditor_ElementBindType(self, in_element_pix);
	scell_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	scroll_fb_pix = TPageEditor_ParentItem(self, scell_pix);
	scroll_pix = TPageEditor_ParentItem(self, scroll_fb_pix);
	outer_pix = TPageEditor_ParentItem(self, scroll_pix);

	element = TPageEditor_LockItem(self, in_element_pix);
	style_class = TPageEditor_ElementStyleClass(self);
	cur_style = &element->fCurrentStyle;
	TElementStyleReader_Lock(&reader, cur_style, style_class);

	scell = TPageEditor_LockItem(self, scell_pix);
	outer = TPageEditor_LockItem(self, outer_pix);

	width = TElementStyleReader_Width(&reader, &unit);
	if (outer->fBlockFlag & SLIM_EDITOR_BLOCK_FLOATBASE_CHILD) {
		policy = TBrowserPane_BlockWidthPolicy(self->fPane);
		switch (policy) {
		case SLIM_PREF_BLOCKWIDTHPOLICY_STRETCH:
			if (bind_type != SLIM_EDITOR_BIND_ABSOLUTEMARQUEE && bind_type != SLIM_EDITOR_BIND_ABSOLUTESCROLL) {
				shrink_to_fit = slim_true;
				break;
			}
			/* fall through */
		default:
			shrink_to_fit = (width < 0);
			break;
		}
		outer_fb_pix = TPageEditor_ParentItem(self, outer_pix);
		outer_fb = TPageEditor_LocateItem(self, outer_fb_pix);
		if (shrink_to_fit)
			outer_fb->fFlag |= SLIM_EDITOR_FLOATBASE_SHRINKTOFIT;
		else
			outer_fb->fFlag &= ~SLIM_EDITOR_FLOATBASE_SHRINKTOFIT;
		TPageEditor_UnlocateItem(self, outer_fb_pix);
	}

	TPageEditor_ComputeBlockBoxSizing(self, outer, &reader);
	p_scell_style_ex = TPageEditor_CopyBlockStyleEx(self, scell->fStyleEx, &scell_style_ex);
	p_outer_style_ex = TPageEditor_CopyBlockStyleEx(self, outer->fStyleEx, &outer_style_ex);

	PageEditor_Compute0BlockStyleEx(&reader, p_outer_style_ex, TBrowserPane_Mag(self->fPane));
	if (bind_type == SLIM_EDITOR_BIND_ABSOLUTEMARQUEE || bind_type == SLIM_EDITOR_BIND_ABSOLUTESCROLL) {
		p_outer_style_ex->fClear = SLIM_STYLE_ENUM_NONE;
	}
	p_scell_style_ex->fTextAlign = p_outer_style_ex->fTextAlign;
	p_scell_style_ex->fBorderWidth[SLIM_STYLE_TOP] = 0;
	p_scell_style_ex->fBorderWidth[SLIM_STYLE_RIGHT] = 0;
	p_scell_style_ex->fBorderWidth[SLIM_STYLE_BOTTOM] = 0;
	p_scell_style_ex->fBorderWidth[SLIM_STYLE_LEFT] = 0;
	p_scell_style_ex->fClear = p_outer_style_ex->fClear;

	TPageEditor_UpdateBlockStyleEx(self, &outer->fStyleEx, p_outer_style_ex);
	TPageEditor_UpdateBlockStyleEx(self, &scell->fStyleEx, p_scell_style_ex);

	p_scell_disp_style_ex = TPageEditor_CopyBlockDisplayStyleEx(self, scell->fDisplayStyleEx, &scell_disp_style_ex);
	p_outer_disp_style_ex = TPageEditor_CopyBlockDisplayStyleEx(self, outer->fDisplayStyleEx, &outer_disp_style_ex);
	if (!TPageEditor_Compute0BlockDisplayStyleEx(self, in_element_pix, outer, &reader, p_outer_disp_style_ex)) {
		ok = slim_false;
		goto error_exit;
	}
	if (bind_type == SLIM_EDITOR_BIND_ABSOLUTEMARQUEE || bind_type == SLIM_EDITOR_BIND_ABSOLUTESCROLL) {
		TPageEditor_ComputeBlockClipRect(self, &reader, outer, p_outer_disp_style_ex);
	}
	p_scell_disp_style_ex->fBackgroundColor = SLIM_COLOR_TRANSPARENT;
	p_scell_disp_style_ex->fVisibility = p_outer_disp_style_ex->fVisibility;
	TPageEditor_UpdateBlockDisplayStyleEx(self, &scell->fDisplayStyleEx, p_scell_disp_style_ex);
	TPageEditor_UpdateBlockDisplayStyleEx(self, &outer->fDisplayStyleEx, p_outer_disp_style_ex);

	outer->fBlockFlag |= SLIM_EDITOR_BLOCK_USEAVAILWIDTH;

	scroll = TPageEditor_LocateItem(self, scroll_pix);
	TElementStyleReader_OverflowXY(&reader, &overflow_x, &overflow_y);
	/*
		scroll->fOverflowX and scroll->fOverflowY should be limited to 
		SLIM_STYLE_ENUM_HIDDEN, SLIM_STYLE_ENUM_AUTO or SLIM_STYLE_ENUM_SCROLL.
		If TPageEditorClass::fAdjustBoxTypeStyleProc is customized,
		TElementStyleReader_OverflowXY() may return SLIM_STYLE_ENUM_VISIBLE;
		we guard it by forcely overriding with SLIM_STYLE_ENUM_AUTO.
	*/
	if (overflow_x == SLIM_STYLE_ENUM_VISIBLE)
		overflow_x = SLIM_STYLE_ENUM_AUTO;
	if (overflow_y == SLIM_STYLE_ENUM_VISIBLE)
		overflow_y = SLIM_STYLE_ENUM_AUTO;
	scroll->fOverflowX = (slim_byte)overflow_x;
	scroll->fOverflowY = (slim_byte)overflow_y;
	switch (bind_type) {
	case SLIM_EDITOR_BIND_MARQUEE:
	case SLIM_EDITOR_BIND_FLOATMARQUEE:
	case SLIM_EDITOR_BIND_ABSOLUTEMARQUEE:
	case SLIM_EDITOR_BIND_INLINEMARQUEE:
		marquee = (TEditorItem_Marquee *)scroll;
		marquee->fScrollFlag &= ~(SLIM_EDITOR_SCROLL_HSCROLLBAR|SLIM_EDITOR_SCROLL_VSCROLLBAR);
		marquee->fBehavior = (slim_short)TElementStyleReader_MarqueeStyle(&reader);
		marquee->fDirection = (slim_short)TElementStyleReader_MarqueeDirection(&reader);
		marquee->fLoop = TElementStyleReader_MarqueePlayCount(&reader);
		marquee->fScrollDelay = TElementStyleReader_MarqueeSpeed(&reader);
		marquee->fScrollAmount = TElementStyleReader_MarqueeIncrement(&reader);
		if (width < 0) {
			marquee->fScrollFlag |= SLIM_EDITOR_SCROLL_AUTO_WIDTH;
		} else {
			marquee->fScrollFlag &= ~SLIM_EDITOR_SCROLL_AUTO_WIDTH;
		}
		if (TElementStyleReader_Display(&reader) == SLIM_STYLE_ENUM_WAP_MARQUEE) {
			marquee->fScrollFlag |= SLIM_EDITOR_SCROLL_WCSS_MARQUEE;
		} else {
			marquee->fScrollFlag &= ~SLIM_EDITOR_SCROLL_WCSS_MARQUEE;
		}
		break;
	default:
		if (scroll->fOverflowX == SLIM_STYLE_ENUM_SCROLL)
			scroll->fScrollFlag |= SLIM_EDITOR_SCROLL_HSCROLLBAR;
		else
			scroll->fScrollFlag &= ~SLIM_EDITOR_SCROLL_HSCROLLBAR;
		if (scroll->fOverflowY == SLIM_STYLE_ENUM_SCROLL)
			scroll->fScrollFlag |= SLIM_EDITOR_SCROLL_VSCROLLBAR;
		else
			scroll->fScrollFlag &= ~SLIM_EDITOR_SCROLL_VSCROLLBAR;
		break;
	}
	TPageEditor_UnlocateItem(self, scroll_pix);

error_exit:
	TPageEditor_UnlockItem(self, outer_pix);
	TPageEditor_UnlockItem(self, scell_pix);
	TElementStyleReader_Unlock(&reader);
	TPageEditor_UnlockItem(self, in_element_pix);
	return ok;
}

slim_bool
TPageEditor_Compute2ScrollStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix scell_pix, parent_block_pix, scroll_pix, outer_pix, fb_pix;
	TEditorItem_Element *element;
	TEditorItem_Block *outer;
	TEditorItem_FloatBase *fb;
	TEditorStyle_BlockEx *parent_style_ex;
	TEditorStyle_BlockEx outer_style_ex, *p_outer_style_ex;
	TElementStyleReader reader;
	TElementStyleClass *style_class;
	TElementStyle *cur_style;
	slim_int parent_width, parent_height, bind_type, unit;
	slim_bool is_float = slim_false;

	bind_type = TPageEditor_ElementBindType(self, in_element_pix);
	switch (bind_type) {
	case SLIM_EDITOR_BIND_MARQUEE:
	case SLIM_EDITOR_BIND_SCROLL:
		break;
	case SLIM_EDITOR_BIND_FLOATMARQUEE:
	case SLIM_EDITOR_BIND_INLINEMARQUEE:
	case SLIM_EDITOR_BIND_FLOATSCROLL:
	case SLIM_EDITOR_BIND_INLINESCROLL:
		is_float = slim_true;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	scell_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	fb_pix = TPageEditor_ParentItem(self, scell_pix);
	scroll_pix = TPageEditor_ParentItem(self, fb_pix);
	outer_pix = TPageEditor_ParentItem(self, scroll_pix);
	parent_block_pix = TPageEditor_AncestorContBlock(self, in_element_pix, &parent_width, &parent_height);
	SLIM_ASSERT(parent_block_pix);

	element = TPageEditor_LockItem(self, in_element_pix);
	style_class = TPageEditor_ElementStyleClass(self);
	cur_style = &element->fCurrentStyle;

	outer = TPageEditor_LockItem(self, outer_pix);

	p_outer_style_ex = TPageEditor_CopyBlockStyleEx(self, outer->fStyleEx, &outer_style_ex);

	TElementStyleReader_Locate(&reader, cur_style, style_class);

	if (is_float) {
		TPageEditor_ComputeFloatBlockDimension(self, &reader, outer_pix, outer, p_outer_style_ex,
			parent_width, parent_height);
	} else {
		parent_style_ex = TPageEditor_LockBlockStyleEx(self, parent_block_pix);
		TPageEditor_ComputeBlockDimension(self, &reader, outer_pix, outer, p_outer_style_ex,
			parent_width, parent_width, parent_height, parent_style_ex->fTextAlign);
		TPageEditor_UnlockBlockStyleEx(self, parent_block_pix);
	}
	p_outer_style_ex->fTextIndent = TElementStyleReader_TextIndent(&reader, &unit);
	if (unit == SLIM_STYLE_UNIT_PERCENT) {
		p_outer_style_ex->fTextIndent = slim_www_adjust_coord2(p_outer_style_ex->fTextIndent,
			parent_width, 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
	}
	TPageEditor_ComputeBlockRelOffset(self, &reader, outer, &outer_style_ex, parent_width, parent_height);
	TElementStyleReader_Unlocate(&reader);

	fb = TPageEditor_LocateItem(self, fb_pix);
	fb->fX = p_outer_style_ex->fBorderWidth[SLIM_STYLE_LEFT];
	fb->fY = p_outer_style_ex->fBorderWidth[SLIM_STYLE_TOP];
	TPageEditor_UnlocateItem(self, fb_pix);

	TPageEditor_UpdateBlockStyleEx(self, &outer->fStyleEx, p_outer_style_ex);

	TPageEditor_UnlockItem(self, outer_pix);
	TPageEditor_UnlockItem(self, in_element_pix);
	return slim_true;
}

slim_bool
TPageEditor_Compute2AbsoluteScrollStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix scell_pix, scroll_fb_pix, scroll_pix, outer_pix, abs_fb_pix, cont_pix;
	TEditorDimensionInfo info;
	TEditorStyle_BlockEx outer_style_ex, *p_outer_style_ex;
	TElementStyle *cur_style;
	TElementStyleClass *style_class;
	TEditorItem_Block *outer;
	TEditorItem_Element *element;
	TEditorItem_FloatBase *abs_fb, *scroll_fb;
	TEditorItem_AbsoluteMark *absmark;
	TElementStyleReader reader;
	slim_int cont_w, cont_h, preferred_min_width, preferred_width, unit, i;
	slim_bool x_is_auto, y_is_auto, delayed_format;

	scell_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	scroll_fb_pix = TPageEditor_ParentItem(self, scell_pix);
	scroll_pix = TPageEditor_ParentItem(self, scroll_fb_pix);
	outer_pix = TPageEditor_ParentItem(self, scroll_pix);
	abs_fb_pix = TPageEditor_ParentItem(self, outer_pix);

	element = TPageEditor_LockItem(self, in_element_pix);
	style_class = TPageEditor_ElementStyleClass(self);
	cur_style = &element->fCurrentStyle;

	/* */
	TElementStyleReader_Lock(&reader, cur_style, style_class);

	abs_fb = TPageEditor_LockItem(self, abs_fb_pix);
	if ((abs_fb->fFlag & SLIM_EDITOR_FLOATBASE_SHRINKTOFIT) &&
		!(abs_fb->fFlag & SLIM_EDITOR_FLOATBASE_EXPANDWIDTH)) {
		absmark = TPageEditor_LocateItem(self, abs_fb->fMark);
		preferred_min_width = absmark->fMeasureMinWidth;
		preferred_width = absmark->fMeasureMaxWidth;
		TPageEditor_UnlocateItem(self, abs_fb->fMark);
	} else {
		preferred_min_width = -1;
		preferred_width = -1;
	}

	TPageEditor_ContainingBlockSize(self, in_element_pix, &cont_w, &cont_h, &cont_pix);
	TPageEditor_ComputeAbsoluteBlockDimension(self, &reader,
		cont_w, preferred_min_width, preferred_width,
		cont_h, &info, &x_is_auto, &y_is_auto, &delayed_format);

	if (delayed_format && SLIM_EDITOR_FLOATBASE_ISABSOLUTE(abs_fb)) {
		abs_fb->fFlag |= SLIM_EDITOR_FLOATBASE_DELAYEDFORMAT;
	} else {
		abs_fb->fFlag &= ~SLIM_EDITOR_FLOATBASE_DELAYEDFORMAT;
	}

	outer = TPageEditor_LockItem(self, outer_pix);
	p_outer_style_ex = TPageEditor_CopyBlockStyleEx(self, outer->fStyleEx, &outer_style_ex);
	if (info.fWidth.u.Integer >= 0) {
		outer->fStyle.fWidth = info.fWidth.u.Integer;
	} else {
		/* if width is auto, expand width */
		outer->fStyle.fWidth = cont_w - (info.fMargin[SLIM_STYLE_LEFT].u.Integer + info.fMargin[SLIM_STYLE_RIGHT].u.Integer +
			info.fBorderWidth[SLIM_STYLE_LEFT].u.Integer + info.fBorderWidth[SLIM_STYLE_RIGHT].u.Integer +
			info.fPadding[SLIM_STYLE_LEFT].u.Integer + info.fPadding[SLIM_STYLE_RIGHT].u.Integer +
			info.fLeft.u.Integer + info.fRight.u.Integer);
		if (outer->fStyle.fWidth > info.fMaxWidth.u.Integer)
			outer->fStyle.fWidth = info.fMaxWidth.u.Integer;
		if (outer->fStyle.fWidth < info.fMinWidth.u.Integer)
			outer->fStyle.fWidth = info.fMinWidth.u.Integer;
	}
	p_outer_style_ex->fMinWidth = info.fMinWidth.u.Integer;
	p_outer_style_ex->fMaxWidth = info.fMaxWidth.u.Integer;
	p_outer_style_ex->fHeight = info.fHeight.u.Integer;
	p_outer_style_ex->fOriginHeight = info.fHeight.u.Integer;
	p_outer_style_ex->fMinHeight = info.fMinHeight.u.Integer;
	p_outer_style_ex->fMaxHeight = info.fMaxHeight.u.Integer;
	for (i = 0; i < SLIM_STYLE_EDGES; i++) {
		outer->fStyle.fMargin[i] = info.fMargin[i].u.Integer;
		p_outer_style_ex->fBorderWidth[i] = info.fBorderWidth[i].u.Integer;
		p_outer_style_ex->fPadding[i] = info.fPadding[i].u.Integer;
	}
	p_outer_style_ex->fTextIndent = TElementStyleReader_TextIndent(&reader, &unit);
	if (unit == SLIM_STYLE_UNIT_PERCENT) {
		p_outer_style_ex->fTextIndent = slim_www_adjust_coord2(p_outer_style_ex->fTextIndent,
			cont_w, 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
	}

	scroll_fb = TPageEditor_LocateItem(self, scroll_fb_pix);
	scroll_fb->fX = p_outer_style_ex->fBorderWidth[SLIM_STYLE_LEFT];
	scroll_fb->fY = p_outer_style_ex->fBorderWidth[SLIM_STYLE_TOP];
	TPageEditor_UnlocateItem(self, scroll_fb_pix);

	TPageEditor_UpdateBlockStyleEx(self, &outer->fStyleEx, p_outer_style_ex);
	TPageEditor_UnlockItem(self, outer_pix);

	if (!(self->fEditorFlag & SLIM_EDITOR_REPLACE_REDRAW)) {
		TPageEditor_AdjustAbsolutePosition(self, abs_fb, cont_pix,
			info.fLeft.u.Integer, info.fTop.u.Integer, x_is_auto, y_is_auto);
	}
	if (self->fEditorFlag & SLIM_EDITOR_REPLACE_REPOSITION) {
		TPageEditor_AdjustCloseFloatBasePosition(self, abs_fb_pix, abs_fb);
	}

	TPageEditor_UnlockItem(self, abs_fb_pix);
	TElementStyleReader_Unlock(&reader);
	TPageEditor_UnlockItem(self, in_element_pix);
	return slim_true;
}

slim_bool
TPageEditor_Compute2ScrollCellBlockStyle(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix outer_pix, scroll_pix, fb_pix, scell_pix;
	TEditorStyle_BlockEx scell_style_ex, *p_outer_style_ex, *p_scell_style_ex;
	TEditorItem_FloatBase *fb;
	TEditorItem_Block *outer, *scell;
	TEditorItem_Scroll *scroll;
	TEditorItem_Marquee *marquee;
	slim_int bind_type;

	bind_type = TPageEditor_ElementBindType(self, in_element_pix);
	scell_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	fb_pix = TPageEditor_ParentItem(self, scell_pix);
	scroll_pix = TPageEditor_ParentItem(self, fb_pix);
	outer_pix = TPageEditor_ParentItem(self, scroll_pix);

	scell = TPageEditor_LockItem(self, scell_pix);

	p_scell_style_ex = TPageEditor_CopyBlockStyleEx(self, scell->fStyleEx, &scell_style_ex);

	outer = TPageEditor_LocateItem(self, outer_pix);
	scell->fStyle.fWidth = outer->fStyle.fWidth;
	TPageEditor_UnlocateItem(self, outer_pix);

	scroll = TPageEditor_LocateItem(self, scroll_pix);
	if (scroll->fScrollFlag & SLIM_EDITOR_SCROLL_VSCROLLBAR) {
		if (scell->fStyle.fWidth >= 0) {
			scell->fStyle.fWidth -= TPageEditor_OverflowVScrollBarWidth(self);
			if (scell->fStyle.fWidth < 0)
				scell->fStyle.fWidth = 0;
		}
	}
	if (bind_type == SLIM_EDITOR_BIND_MARQUEE ||
		bind_type == SLIM_EDITOR_BIND_FLOATMARQUEE ||
		bind_type == SLIM_EDITOR_BIND_ABSOLUTEMARQUEE ||
		bind_type == SLIM_EDITOR_BIND_INLINEMARQUEE) {
		marquee = (TEditorItem_Marquee *)scroll;
		if (marquee->fDirection != SLIM_STYLE_ENUM_DOWN &&
			marquee->fDirection != SLIM_STYLE_ENUM_UP) {
			fb = TPageEditor_LocateItem(self, fb_pix);
			if (!(fb->fFlag & SLIM_EDITOR_FLOATBASE_EXPANDWIDTH) ||
				marquee->fMeasureMaxWidth > scell->fStyle.fWidth) {
				scell->fStyle.fWidth = marquee->fMeasureMaxWidth;
			}
			TPageEditor_UnlocateItem(self, fb_pix);
		}
	} 
	TPageEditor_UnlocateItem(self, scroll_pix);

	p_outer_style_ex = TPageEditor_LocateBlockStyleEx(self, outer_pix);
	*p_scell_style_ex = *p_outer_style_ex;
	p_scell_style_ex->fHeight = -1;
	p_scell_style_ex->fOriginHeight = -1;
	p_scell_style_ex->fMinHeight = 0;
	p_scell_style_ex->fMaxHeight = SLIM_INT_MAX;
	p_scell_style_ex->fBorderWidth[SLIM_STYLE_TOP] = 0;
	p_scell_style_ex->fBorderWidth[SLIM_STYLE_RIGHT] = 0;
	p_scell_style_ex->fBorderWidth[SLIM_STYLE_BOTTOM] = 0;
	p_scell_style_ex->fBorderWidth[SLIM_STYLE_LEFT] = 0;
	TPageEditor_UnlocateBlockStyleEx(self, outer_pix);

	TPageEditor_UpdateBlockStyleEx(self, &scell->fStyleEx, p_scell_style_ex);
	TPageEditor_UnlockItem(self, scell_pix);
	return slim_true;
}

slim_bool
TPageEditor_AdjustToAvailWidth(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix scroll_pix, block_pix, parent_block_pix, inner_pix;
	TEditorItem_Element *element;
	TEditorItem_Block *block;
	TEditorStyle_BlockEx *parent_style_ex;
	TEditorStyle_BlockEx style_ex, *p_style_ex;
	TElementStyleReader reader;
	slim_int parent_width, available_width, parent_height, bind_type, leftedge, rightedge;

	bind_type = TPageEditor_ElementBindType(self, in_element_pix);
	switch (bind_type) {
	case SLIM_EDITOR_BIND_MARQUEE:
	case SLIM_EDITOR_BIND_SCROLL:
		inner_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
		scroll_pix = TPageEditor_ParentItem(self, inner_pix);
		scroll_pix = TPageEditor_ParentItem(self, scroll_pix);
		block_pix = TPageEditor_ParentItem(self, scroll_pix);
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, block_pix) == SLIM_EDITOR_TYPEID_BLOCK);
		break;
	default:
		block_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
		scroll_pix = slim_pix_nil;
		break;
	}
	parent_block_pix = TPageEditor_AncestorContBlock(self, in_element_pix, &parent_width, &parent_height);
	SLIM_ASSERT(parent_block_pix != slim_pix_nil);

	block = TPageEditor_LockItem(self, block_pix);

	TPageEditor_CalcAvailWidth(self, TPageEditor_AncestorBlock(self, block_pix), block->fRect.fY, &leftedge, &rightedge);
	available_width = rightedge - leftedge;

	if (available_width != parent_width) {
		p_style_ex = TPageEditor_CopyBlockStyleEx(self, block->fStyleEx, &style_ex);

		element = TPageEditor_LocateItem(self, in_element_pix);
		parent_style_ex = TPageEditor_LocateBlockStyleEx(self, parent_block_pix);

		TElementStyleReader_Locate(&reader, &element->fCurrentStyle, TPageEditor_ElementStyleClass(self));
		TPageEditor_ComputeBlockDimension(self, &reader, block_pix, block, p_style_ex,
			parent_width, available_width, parent_height, parent_style_ex->fTextAlign);
		TElementStyleReader_Unlocate(&reader);

		block->fRect.fX = leftedge + block->fStyle.fMargin[SLIM_STYLE_LEFT];
		block->fRect.fWidth = block->fStyle.fWidth
			+ p_style_ex->fBorderWidth[SLIM_STYLE_LEFT] + p_style_ex->fPadding[SLIM_STYLE_LEFT]
			+ p_style_ex->fPadding[SLIM_STYLE_RIGHT] + p_style_ex->fBorderWidth[SLIM_STYLE_RIGHT];

		TPageEditor_UnlocateBlockStyleEx(self, parent_block_pix);
		TPageEditor_UnlocateItem(self, in_element_pix);

		TPageEditor_UpdateBlockStyleEx(self, &block->fStyleEx, p_style_ex);
	}

	TPageEditor_UnlockItem(self, block_pix);
	return slim_true;
}
