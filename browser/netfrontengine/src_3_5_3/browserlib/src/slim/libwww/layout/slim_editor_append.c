/*
	slim_editor_append.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/token/rmnum.h>

/* function (Ugh!: these should be move to libslim */

static slim_int
slim_format_lower_alpha(slim_char *out_s, slim_int in_n)
{
	slim_char buf[7];	/* the longest is "fxshrxw" */
	slim_char *p, *endp;
	slim_int r;

	if (in_n <= 0)
		return 0;
	p = &buf[7]; endp = p;
	do {
		r = in_n % 26;
		if (r == 0)
			*--p = SLIM_C('z');
		else
			*--p = (slim_char)(in_n % 26 + SLIM_C('a') - 1);
		in_n /= 26;
		if (r == 0)
			in_n--;
	} while (in_n != 0);
	if (out_s)
		return slim_format_ss(out_s, p, endp - p);
	else
		return endp - p;
}

static slim_int
slim_format_upper_alpha(slim_char *out_s, slim_int in_n)
{
	slim_char buf[7];	/* the longest is "FXSHRXW" */
	slim_char *p, *endp;
	slim_int r;

	if (in_n <= 0)
		return 0;
	p = &buf[7]; endp = p;
	do {
		r = in_n % 26;
		if (r == 0)
			*--p = SLIM_C('Z');
		else
			*--p = (slim_char)(in_n % 26 + SLIM_C('A') - 1);
		in_n /= 26;
		if (r == 0)
			in_n--;
	} while (in_n != 0);
	if (out_s)
		return slim_format_ss(out_s, p, endp - p);
	else
		return endp - p;
}

#define SLIM_ROMANNUM_L1(n)		(n > 0 ? RomanNumInfo_GetItemName(SLIM_TKID_RMNUM_i + (n) - 1) : SLIM_T(""))
#define SLIM_ROMANNUM_L10(n)	(n > 0 ? RomanNumInfo_GetItemName(SLIM_TKID_RMNUM_x + (n) - 1) : SLIM_T(""))
#define SLIM_ROMANNUM_L100(n)	(n > 0 ? RomanNumInfo_GetItemName(SLIM_TKID_RMNUM_c + (n) - 1) : SLIM_T(""))
#define SLIM_ROMANNUM_U1(n)		(n > 0 ? RomanNumInfo_GetItemName(SLIM_TKID_RMNUM_I + (n) - 1) : SLIM_T(""))
#define SLIM_ROMANNUM_U10(n)	(n > 0 ? RomanNumInfo_GetItemName(SLIM_TKID_RMNUM_X + (n) - 1) : SLIM_T(""))
#define SLIM_ROMANNUM_U100(n)	(n > 0 ? RomanNumInfo_GetItemName(SLIM_TKID_RMNUM_C + (n) - 1) : SLIM_T(""))

#define SLIM_ROMANNUMLEN_L1(n)		(n > 0 ? RomanNumInfo_GetItemNameLen(SLIM_TKID_RMNUM_i + (n) - 1) : 0)
#define SLIM_ROMANNUMLEN_L10(n)		(n > 0 ? RomanNumInfo_GetItemNameLen(SLIM_TKID_RMNUM_x + (n) - 1) : 0)
#define SLIM_ROMANNUMLEN_L100(n)	(n > 0 ? RomanNumInfo_GetItemNameLen(SLIM_TKID_RMNUM_c + (n) - 1) : 0)
#define SLIM_ROMANNUMLEN_U1(n)		(n > 0 ? RomanNumInfo_GetItemNameLen(SLIM_TKID_RMNUM_I + (n) - 1) : 0)
#define SLIM_ROMANNUMLEN_U10(n)		(n > 0 ? RomanNumInfo_GetItemNameLen(SLIM_TKID_RMNUM_X + (n) - 1) : 0)
#define SLIM_ROMANNUMLEN_U100(n)	(n > 0 ? RomanNumInfo_GetItemNameLen(SLIM_TKID_RMNUM_C + (n) - 1) : 0)

static slim_int
slim_format_lower_roman(slim_char *out_s, slim_int in_n)
{
	slim_char buf[12];
	slim_int len, n;
	slim_int i, x, c, m;
	slim_int i_len, x_len, c_len;

	if (in_n <= 0)
		return 0;

	if (in_n >= 400)
		return slim_format_int(out_s, in_n);

	m = in_n / 1000;
	in_n %= 1000;
	c = in_n / 100;
	in_n %= 100;
	x = in_n / 10;
	i = in_n % 10;

	c_len = SLIM_ROMANNUMLEN_L100(c);
	x_len = SLIM_ROMANNUMLEN_L10(x);
	i_len = SLIM_ROMANNUMLEN_L1(i);

	len = m + c_len + x_len + i_len;
	SLIM_ASSERT(len < 12);

	if (out_s != slim_nil) {
		for (n = 0; n < m; ++n) {
			buf[n] = SLIM_C('m');
		}
		if (c) {
			slim_memcpy(&buf[n], SLIM_ROMANNUM_L100(c), c_len);
			n += c_len;
		}
		if (x) {
			slim_memcpy(&buf[n], SLIM_ROMANNUM_L10(x), x_len);
			n += x_len;
		}
		if (i) {
			slim_memcpy(&buf[n], SLIM_ROMANNUM_L1(i), i_len);
		}

		slim_format_ss(out_s, buf, len);
	}

	return len;
}

static slim_int
slim_format_upper_roman(slim_char *out_s, slim_int in_n)
{

	slim_char buf[12];
	slim_int len, n;
	slim_int i, x, c, m;
	slim_int i_len, x_len, c_len;

	if (in_n <= 0)
		return 0;

	if (in_n >= 400)
		return slim_format_int(out_s, in_n);

	m = in_n / 1000;
	in_n %= 1000;
	c = in_n / 100;
	in_n %= 100;
	x = in_n / 10;
	i = in_n % 10;

	c_len = SLIM_ROMANNUMLEN_U100(c);
	x_len = SLIM_ROMANNUMLEN_U10(x);
	i_len = SLIM_ROMANNUMLEN_U1(i);

	len = m + c_len + x_len + i_len;
	SLIM_ASSERT(len < 12);

	if (out_s != slim_nil) {
		for (n = 0; n < m; ++n) {
			buf[n] = SLIM_C('M');
		}
		if (c) {
			slim_memcpy(&buf[n], SLIM_ROMANNUM_U100(c), c_len);
			n += c_len;
		}
		if (x) {
			slim_memcpy(&buf[n], SLIM_ROMANNUM_U10(x), x_len);
			n += x_len;
		}
		if (i) {
			slim_memcpy(&buf[n], SLIM_ROMANNUM_U1(i), i_len);
		}

		slim_format_ss(out_s, buf, len);
	}

	return len;
}

/* API (Ugh!: sould move to slim_editor.c or else */

slim_int
PageEditor_NumericMarkerTextLen(slim_int in_symbol, slim_int in_value)
{
	slim_int len = 0;
	switch (in_symbol){
	case SLIM_STYLE_ENUM_LOWER_ALPHA:
	case SLIM_STYLE_ENUM_LOWER_LATIN:
		len = slim_format_lower_alpha(slim_nil, in_value);
		break;
	case SLIM_STYLE_ENUM_UPPER_ALPHA:
	case SLIM_STYLE_ENUM_UPPER_LATIN:
		len = slim_format_upper_alpha(slim_nil, in_value);
		break;
	case SLIM_STYLE_ENUM_LOWER_ROMAN:
		len = slim_format_lower_roman(slim_nil, in_value);
		break;
	case SLIM_STYLE_ENUM_UPPER_ROMAN:
		len = slim_format_upper_roman(slim_nil, in_value);
		break;
	case SLIM_STYLE_ENUM_DECIMAL_LEADING_ZERO:
		len = slim_format_int(slim_nil, in_value);
		if ((in_value >= 0) && (in_value <= 9))
			len++;
		break;
	default:
		len = slim_format_int(slim_nil, in_value);
		break;
	}

	return len;
}

void
TPageEditor_NumericMarkerText(TPageEditor *self, slim_int in_symbol, slim_int in_value, TAWSFont in_font,
	slim_int in_direction, slim_char *in_buf, slim_int *out_len)
{
	slim_char *p;

	p = in_buf;
	if (in_direction == SLIM_STYLE_ENUM_RTL) {
		*p++ = SLIM_C('.');
	}
	switch (in_symbol){
	case SLIM_STYLE_ENUM_LOWER_ALPHA:
	case SLIM_STYLE_ENUM_LOWER_LATIN:
		p += slim_format_lower_alpha(p, in_value);
		break;
	case SLIM_STYLE_ENUM_UPPER_ALPHA:
	case SLIM_STYLE_ENUM_UPPER_LATIN:
		p += slim_format_upper_alpha(p, in_value);
		break;
	case SLIM_STYLE_ENUM_LOWER_ROMAN:
		p += slim_format_lower_roman(p, in_value);
		break;
	case SLIM_STYLE_ENUM_UPPER_ROMAN:
		p += slim_format_upper_roman(p, in_value);
		break;
	case SLIM_STYLE_ENUM_DECIMAL_LEADING_ZERO:
		if ((in_value >= 0) && (in_value <= 9))
			*p++ = SLIM_C('0');
		/* go through */
	default:
		p += slim_format_int(p, in_value);
		break;
	}
	if (in_direction != SLIM_STYLE_ENUM_RTL) {
		*p++ = SLIM_C('.');
	}
	*out_len = p - in_buf;
}

/* function */

slim_bool
TPageEditor_CheckInTableElement(TPageEditor *self, slim_pix in_parent_element_pix)
{
	slim_int bind_type;

	bind_type = TPageEditor_ElementBindType(self, in_parent_element_pix);
	switch(bind_type) {
#if 0
	case SLIM_EDITOR_BIND_TABLE:
	case SLIM_EDITOR_BIND_INLINETABLE:
	case SLIM_EDITOR_BIND_FLOATTABLE:
	case SLIM_EDITOR_BIND_ABSOLUTETABLE:
	case SLIM_EDITOR_BIND_TBODY:
	case SLIM_EDITOR_BIND_TROW:
#endif
	case SLIM_EDITOR_BIND_IFRAME:
	case SLIM_EDITOR_BIND_FLOATIFRAME:
	case SLIM_EDITOR_BIND_ABSOLUTEIFRAME:
	case SLIM_EDITOR_BIND_BLOCKIFRAME:
	case SLIM_EDITOR_BIND_IMAGE:
	case SLIM_EDITOR_BIND_FLOATIMAGE:
	case SLIM_EDITOR_BIND_ABSOLUTEIMAGE:
	case SLIM_EDITOR_BIND_BLOCKIMAGE:
	case SLIM_EDITOR_BIND_CANVAS:
	case SLIM_EDITOR_BIND_FLOATCANVAS:
	case SLIM_EDITOR_BIND_ABSOLUTECANVAS:
	case SLIM_EDITOR_BIND_BLOCKCANVAS:
	case SLIM_EDITOR_BIND_TCOLGROUP:
	case SLIM_EDITOR_BIND_TCOL:
	case SLIM_EDITOR_BIND_EMBED:
	case SLIM_EDITOR_BIND_FLOATEMBED:
	case SLIM_EDITOR_BIND_ABSOLUTEEMBED:
	case SLIM_EDITOR_BIND_BLOCKEMBED:
		return slim_true;
	default:
		return slim_false;
	}
	/* Ugh!: should check select */
}

void
TPageEditor_ElementContextInfo(TPageEditor *self, slim_pix in_element_pix, slim_int in_box_type,
	slim_int *out_zindex, slim_int *out_ztype, slim_decimal_fixed_point *out_opacity)
{
	TEditorItem_Element *element;
	TElementStyleReader reader;
	slim_int zauto, zindex, ztype;
	slim_bool positioned, floating, inline_block, replaced;
	slim_decimal_fixed_point opacity;

	element = TPageEditor_LocateItem(self, in_element_pix);
	TElementStyleReader_Locate(&reader, &element->fCurrentStyle, TPageEditor_ElementStyleClass(self));
	TElementStyleReader_ZIndex(&reader, &zauto, &zindex);
	opacity = TElementStyleReader_Opacity(&reader);
	TElementStyleReader_Unlocate(&reader);
	replaced = TEditorItem_Element_IsReplaced(element);
	TPageEditor_UnlocateItem(self, in_element_pix);

	positioned = ((in_box_type & SLIM_EDITOR_BOX_POSITIONMASK) != SLIM_EDITOR_BOX_POSITION_STATIC);
	floating = ((in_box_type & SLIM_EDITOR_BOX_FLOATMASK) != SLIM_EDITOR_BOX_FLOAT_NONE);
	inline_block = (((in_box_type & SLIM_EDITOR_BOX_DISPLAYMASK) == SLIM_EDITOR_BOX_DISPLAY_INLINEBLOCK) ||
		((in_box_type & SLIM_EDITOR_BOX_DISPLAYMASK) == SLIM_EDITOR_BOX_DISPLAY_INLINETABLE));
	if (!positioned && opacity == SLIM_STYLE_OPACITY_OPAQUE) {
		zindex = 0;
		ztype = ((floating || (inline_block && !replaced)) ? SLIM_EDITOR_CONTEXT_Z_FLOAT : SLIM_EDITOR_CONTEXT_Z_AUTO);
	} else if (zauto == SLIM_STYLE_ENUM_AUTO && opacity != SLIM_STYLE_OPACITY_OPAQUE) {
		zindex = 0;
		ztype = SLIM_EDITOR_CONTEXT_Z_NONE;
	} else {
		/* zindex is computed value */
		ztype = (zauto == SLIM_STYLE_ENUM_AUTO ? SLIM_EDITOR_CONTEXT_Z_AUTO : SLIM_EDITOR_CONTEXT_Z_NONE);
	}
	if (out_zindex != slim_nil) {
#ifdef STB_PATCHES_168
		if ((!positioned) && (opacity != SLIM_STYLE_OPACITY_OPAQUE))	{*out_zindex = 0;}
		else {*out_zindex = zindex;}
#else	/* STB_PATCHES_168 */
		*out_zindex = zindex;
#endif /* STB_PATCHES_168 */
	}
	if (out_ztype != slim_nil) {
		*out_ztype = ztype;
	}
	if (out_opacity != slim_nil) {
		*out_opacity = opacity;
	}
}

static slim_bool
TPageEditor_PrepareBlockContext(TPageEditor *self, slim_pix in_element_pix, slim_int in_box_type, slim_pix in_block_pix,
		TEditorBeforeThis *in_before_info, slim_int in_zindex, slim_int in_ztype, slim_decimal_fixed_point in_opacity)
{
	slim_pix cur_ctx_pix, ctx_pix;
	TEditorItem_Block *block;
	TEditorItem_BlockContext *block_ctx;

	cur_ctx_pix = TPageEditor_ParentContextOfPositioned(self, in_block_pix);
#ifdef CORE_BUG_PIERIS_214395
	ctx_pix = TPageEditor_AddBlockContext(self, cur_ctx_pix, in_zindex, in_ztype, in_opacity, in_element_pix, in_block_pix,
		!in_before_info->fIsBefore);
#else /* CORE_BUG_PIERIS_214395 */
	ctx_pix = TPageEditor_AddBlockContext(self, cur_ctx_pix, in_zindex, in_ztype, in_opacity, in_element_pix, in_block_pix,
		in_before_info->fElementPix == slim_pix_nil);
#endif /* CORE_BUG_PIERIS_214395 */
	if (ctx_pix == slim_pix_nil)
		return slim_false;
	block_ctx = TPageEditor_LocateItem(self, ctx_pix);
	block = TPageEditor_LocateItem(self, in_block_pix);
	if ((in_box_type & SLIM_EDITOR_BOX_POSITIONMASK) == SLIM_EDITOR_BOX_POSITION_RELATIVE) {
		block->fBlockFlag |= (SLIM_EDITOR_BLOCK_RELATIVE|SLIM_EDITOR_BLOCK_BLOCKCONTEXT);
	} else {
		block->fBlockFlag |= SLIM_EDITOR_BLOCK_BLOCKCONTEXT;
	}
	block_ctx->fScrollPix = TPageEditor_ParentScroll(self, in_block_pix);
	TPageEditor_UnlocateItem(self, in_block_pix);
	TPageEditor_UnlocateItem(self, ctx_pix);
	return slim_true;
}

slim_bool
TPageEditor_PrepareInlineContext(TPageEditor *self, slim_pix in_element_pix, slim_pix in_para_pix, slim_pix in_inline_pix,
		TEditorBeforeThis *in_before_info, slim_int in_zindex, slim_int in_ztype, slim_decimal_fixed_point in_opacity)
{
	slim_pix cur_ctx_pix, block_pix, ctx_pix;
	TEditorItem_Inline *inline_item;
	TEditorItem_InlineContext *inline_ctx;

	cur_ctx_pix = TPageEditor_ParentContextOfPositioned(self, in_inline_pix);
	block_pix = TPageEditor_ParentItem(self, in_para_pix);
#ifdef SLIM_CONFIG_USE_HBBTV /* Ugh!: has not been reviewed yet by core team */
	{
		slim_bool append;

		append = in_before_info->fElementPix == slim_pix_nil;
		if (append) {
			slim_pix ctx_itr;
			slim_pix parent_element_pix;

			parent_element_pix = TPageEditor_ParentItem(self, in_element_pix);
			ctx_itr = TPageEditor_FirstChild(self, cur_ctx_pix);

			while (ctx_itr != slim_pix_nil) {
				TEditorItem_ContextBase *ctx_item;
				slim_pix elem_pix;

				ctx_item = TPageEditor_LocateItem(self, ctx_itr);
				if (SLIM_EDITOR_TYPEID_CONTEXT <= ctx_item->fType->fID && ctx_item->fType->fID <= SLIM_EDITOR_TYPEID_INLINECONTEXT) {
					elem_pix = ctx_item->fElementPix;
					if (elem_pix == parent_element_pix) {
						TPageEditor_UnlocateItem(self, ctx_itr);
						append = slim_false;
						break;
					}
				}
				TPageEditor_UnlocateItem(self, ctx_itr);
				ctx_itr = TPageEditor_NextItem(self, ctx_itr);
			}
		}
#ifdef CORE_BUG_PIERIS_214395
		ctx_pix = TPageEditor_AddInlineContext(self, cur_ctx_pix, in_zindex, in_ztype, in_opacity, in_element_pix,
			block_pix, in_inline_pix, !in_before_info->fIsBefore);
#else /* CORE_BUG_PIERIS_214395 */
		ctx_pix = TPageEditor_AddInlineContext(self, cur_ctx_pix, in_zindex, in_ztype, in_opacity, in_element_pix,
			block_pix, in_inline_pix, append);
#endif /* CORE_BUG_PIERIS_214395 */
	}


#else /* SLIM_CONFIG_USE_HBBTV */

#ifdef CORE_BUG_PIERIS_214395
	ctx_pix = TPageEditor_AddInlineContext(self, cur_ctx_pix, in_zindex, in_ztype, in_opacity, in_element_pix,
		block_pix, in_inline_pix, !in_before_info->fIsBefore);
#else /* CORE_BUG_PIERIS_214395 */
	ctx_pix = TPageEditor_AddInlineContext(self, cur_ctx_pix, in_zindex, in_ztype, in_opacity, in_element_pix,
		block_pix, in_inline_pix, in_before_info->fElementPix == slim_pix_nil);
#endif /* CORE_BUG_PIERIS_214395 */

#endif /* SLIM_CONFIG_USE_HBBTV */

	
	if (ctx_pix == slim_pix_nil)
		return slim_false;
	inline_item = TPageEditor_LocateItem(self, in_inline_pix);
	SLIM_ASSERT((inline_item->fType->fVariantFlag & SLIM_EDITOR_INLINEVARIANT_RELATIVE) != SLIM_FLAG_NONE ||
		in_opacity != SLIM_STYLE_OPACITY_OPAQUE);
	inline_item->fInlineContext = ctx_pix;
	TPageEditor_UnlocateItem(self, in_inline_pix);
	TPageEditor_Inline_SetHasContext(self, in_inline_pix, slim_true);
	inline_ctx = TPageEditor_LocateItem(self, ctx_pix);
	inline_ctx->fScrollPix = TPageEditor_ParentScroll(self, block_pix);
	TPageEditor_UnlocateItem(self, ctx_pix);
	return slim_true;
}

slim_pix
TPageEditor_AppendBlockX(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix,
		slim_int in_box_type, slim_int in_bind_type)
{
	slim_pix parent_block_pix, block_pix, anon_inline_pix, next_block_pix;
	slim_int err, zindex, ztype;
	slim_decimal_fixed_point opacity;

	err = TPageEditor_PrepareAppendBlock(self, in_parent_element_pix, in_before_info, &parent_block_pix, &next_block_pix);
	if (err != SLIM_E_OK)
		return slim_pix_nil;
	block_pix = TPageEditor_AddBlock(self, parent_block_pix, next_block_pix, SLIM_EDITOR_BOX_BLOCK);
	if (block_pix == slim_pix_nil)
		return slim_pix_nil;
	TPageEditor_ElementContextInfo(self, in_element_pix, in_box_type, &zindex, &ztype, &opacity);
	if ((in_box_type & SLIM_EDITOR_BOX_POSITIONMASK) == SLIM_EDITOR_BOX_POSITION_RELATIVE || 
		opacity != SLIM_STYLE_OPACITY_OPAQUE) {
		if (!TPageEditor_PrepareBlockContext(self, in_element_pix, in_box_type, block_pix, in_before_info, zindex, ztype, opacity))
			return slim_pix_nil;
	}
	/* append anonymous inline */
	anon_inline_pix = TPageEditor_AddInline(self, slim_pix_nil, slim_pix_nil);
	if (anon_inline_pix == slim_pix_nil)
		return slim_pix_nil;
	TPageEditor_BindElementAndBlock(self, in_element_pix, in_bind_type, block_pix, anon_inline_pix);
	if (!TPageEditor_ComputeAnonInlineStyle(self, in_element_pix, anon_inline_pix))
		return slim_pix_nil;

	if (!TPageEditor_PrepareBlockBlinker(self, in_element_pix))
		return slim_pix_nil;

	return block_pix;
}

slim_pix
TPageEditor_AppendFloatX(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix,
		slim_int in_box_type, slim_int in_bind_type)
{
	slim_pix para_pix, para_block_pix, parent_block_pix, floatmark_pix, cur_ctx_pix, anon_inline_pix, next_paraitem_pix;
	slim_pix ctx_pix, floatbase_pix, block_pix, pix, next_pix;
	TEditorItem_FloatMark *floatmark;
	TEditorItem_FloatBase *floatbase;
	TEditorItem_FloatContext *ctx;
	TEditorItem_Block *block;
	TEditorItem_Paragraph *para;
	slim_int type, align, zindex, ztype;
	slim_decimal_fixed_point opacity;

	SLIM_ASSERT((in_box_type & SLIM_EDITOR_BOX_FLOATMASK) != SLIM_EDITOR_BOX_FLOAT_NONE);
	if ((in_box_type & SLIM_EDITOR_BOX_FLOATMASK) == SLIM_EDITOR_BOX_FLOAT_LEFT) {
		align = SLIM_LEFT;
	} else {
		align = SLIM_RIGHT;
	}
	switch (in_box_type & SLIM_EDITOR_BOX_OVERFLOWMASK) {
	case SLIM_EDITOR_BOX_OVERFLOW_MARQUEE:
		type = (align == SLIM_LEFT) ? SLIM_EDITOR_BOX_MARQUEE_LFLOAT : SLIM_EDITOR_BOX_MARQUEE_RFLOAT;
		break;
	case SLIM_EDITOR_BOX_OVERFLOW_SCROLL:
		type = (align == SLIM_LEFT) ? SLIM_EDITOR_BOX_SCROLL_LFLOAT : SLIM_EDITOR_BOX_SCROLL_RFLOAT;
		break;
	default:
		type = (align == SLIM_LEFT) ? SLIM_EDITOR_BOX_BLOCK_LFLOAT : SLIM_EDITOR_BOX_BLOCK_RFLOAT;
		break;
	}
	TPageEditor_ElementContextInfo(self, in_element_pix, in_box_type, &zindex, &ztype, &opacity);
	if (!TPageEditor_PrepareAppendInline(self, in_parent_element_pix, in_before_info, &para_pix, slim_nil, slim_nil, &next_paraitem_pix))
		return slim_pix_nil;
	floatmark_pix = TPageEditor_AddFloatMark(self, para_pix, next_paraitem_pix, align);
	if (floatmark_pix == slim_pix_nil)
		return slim_pix_nil;
	if (ztype != SLIM_EDITOR_CONTEXT_Z_FLOAT)
		cur_ctx_pix = TPageEditor_ParentContextOfPositioned(self, para_pix);
	else
		cur_ctx_pix = TPageEditor_CurrentContext(self, para_pix);
#ifdef CORE_BUG_PIERIS_214395
	ctx_pix = TPageEditor_AddFloatContext(self, cur_ctx_pix,
		zindex, ztype, opacity, in_element_pix, !in_before_info->fIsBefore);
#else /* CORE_BUG_PIERIS_214395 */
	ctx_pix = TPageEditor_AddFloatContext(self, cur_ctx_pix,
		zindex, ztype, opacity, in_element_pix, in_before_info->fElementPix == slim_pix_nil);
#endif /* CORE_BUG_PIERIS_214395 */
	if (ctx_pix == slim_pix_nil)
		return slim_pix_nil;
	parent_block_pix = TPageEditor_ParentItem(self, para_pix);
	para_block_pix = TPageEditor_ParentItem(self, para_pix);
	floatbase_pix = TPageEditor_AddFloatBaseToBlock(self, para_block_pix, para_pix, SLIM_EDITOR_FLOATBASE_FLOAT);
	if (floatbase_pix == slim_pix_nil)
		return slim_pix_nil;
	block_pix = TPageEditor_AddBlock(self, floatbase_pix, slim_pix_nil, type);
	if (block_pix == slim_pix_nil)
		return slim_pix_nil;
	anon_inline_pix = TPageEditor_AddInline(self, slim_pix_nil, slim_pix_nil);
	if (anon_inline_pix == slim_pix_nil)
		return slim_pix_nil;

	ctx = TPageEditor_LocateItem(self, ctx_pix);
	ctx->fFloatBase = floatbase_pix;
	ctx->fScrollPix = TPageEditor_ParentScroll(self, parent_block_pix);
	TPageEditor_UnlocateItem(self, ctx_pix);
	para = TPageEditor_LocateItem(self, para_pix);
	para->fParaFlag |= SLIM_EDITOR_PARA_HASFLOATMARK;
	TPageEditor_UnlocateItem(self, para_pix);

	floatbase = TPageEditor_LocateItem(self, floatbase_pix);
	floatbase->fContext = ctx_pix;
	floatbase->fCoordRelativeTo = para_pix;
	floatbase->fMark = floatmark_pix;
	pix = para_block_pix;
	while (pix != slim_pix_nil) {
		block = TPageEditor_LocateItem(self, pix);
		if (block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK) {
			if (block->fBlockFlag & SLIM_EDITOR_BLOCK_RELATIVE) {
				floatbase->fFlag |= SLIM_EDITOR_FLOATBASE_NEEDCHECKRELATIVE;
				TPageEditor_UnlocateItem(self, pix);
				break;
			} else if (block->fBlockFlag & SLIM_EDITOR_BLOCK_FLOATBASE_CHILD) {
				TPageEditor_UnlocateItem(self, pix);
				break;
			}
		}
		next_pix = TEditorItem_ParentItem(block);
		TPageEditor_UnlocateItem(self, pix);
		pix = next_pix;
	}
	TPageEditor_UnlocateItem(self, floatbase_pix);

	floatmark = TPageEditor_LocateItem(self, floatmark_pix);
	floatmark->fFloatBase = floatbase_pix;
	TPageEditor_UnlocateItem(self, floatmark_pix);

	block = TPageEditor_LocateItem(self, block_pix);
	if ((in_box_type & SLIM_EDITOR_BOX_POSITIONMASK) == SLIM_EDITOR_BOX_POSITION_RELATIVE) {
		block->fBlockFlag |= (SLIM_EDITOR_BLOCK_FLOATBASE_CHILD | SLIM_EDITOR_BLOCK_RELATIVE);
	} else {
		block->fBlockFlag |= SLIM_EDITOR_BLOCK_FLOATBASE_CHILD;
	}
	TPageEditor_UnlocateItem(self, block_pix);

	TPageEditor_BindElementAndBlock(self, in_element_pix, in_bind_type, block_pix, anon_inline_pix);

	if (!TPageEditor_ComputeAnonInlineStyle(self, in_element_pix, anon_inline_pix))
		return slim_pix_nil;
	if (!TPageEditor_PrepareBlockBlinker(self, in_element_pix))
		return slim_pix_nil;
	return block_pix;
}

slim_pix
TPageEditor_AppendAbsoluteX(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix,
	slim_int in_box_type, slim_int in_bind_type)
{
	slim_pix para_pix, absmark_pix, cur_ctx_pix, anon_inline_pix, cont_pix, next_paraitem_pix;
	slim_pix ctx_pix, floatbase_pix, block_pix, dfmark_pix;
	TEditorItem_Context *ctx;
	TEditorItem_FloatBase *floatbase;
	TEditorItem_AbsoluteMark *absmark;
	TEditorItem_Block *block;
	slim_int box_type, zindex, ztype;
	slim_decimal_fixed_point opacity;

	if (!TPageEditor_PrepareAppendInline(self, in_parent_element_pix, in_before_info, &para_pix, slim_nil, slim_nil, &next_paraitem_pix))
		return slim_pix_nil;
	absmark_pix = TPageEditor_AddAbsoluteMark(self, para_pix, next_paraitem_pix);
	if (absmark_pix == slim_pix_nil)
		return slim_pix_nil;
	cur_ctx_pix = TPageEditor_ParentContextOfAbsolute(self, para_pix, &cont_pix);
	TPageEditor_ElementContextInfo(self, in_element_pix, in_box_type, &zindex, &ztype, &opacity);
#ifdef SLIM_CONFIG_USE_HBBTV /* Ugh!: has not been reviewed yet by core team */
	{
		slim_bool append;

		append = in_before_info->fElementPix == slim_pix_nil;
		if (append) {
			slim_pix ctx_itr;

			ctx_itr = TPageEditor_FirstChild(self, cur_ctx_pix);
			while (ctx_itr != slim_pix_nil) {
				TEditorItem_Context *ctx_item;
				slim_pix elem_pix;

				ctx_item = TPageEditor_LocateItem(self, ctx_itr);
				if (ctx_item->fType->fID == SLIM_EDITOR_TYPEID_CONTEXT) {
					elem_pix = ctx_item->fElementPix;
					if (elem_pix == in_parent_element_pix) {
						TPageEditor_UnlocateItem(self, ctx_itr);
						append = slim_false;
						break;
					}
				}
				TPageEditor_UnlocateItem(self, ctx_itr);
				ctx_itr = TPageEditor_NextItem(self, ctx_itr);
			}
		}
#ifdef CORE_BUG_PIERIS_214395
		ctx_pix = TPageEditor_AddContext(self, cur_ctx_pix,
			zindex, ztype, opacity, in_element_pix, !in_before_info->fIsBefore);
#else /* CORE_BUG_PIERIS_214395 */
		ctx_pix = TPageEditor_AddContext(self, cur_ctx_pix,
				zindex, ztype, opacity, in_element_pix, append);
#endif /* CORE_BUG_PIERIS_214395 */
	}

#else /* SLIM_CONFIG_USE_HBBTV */

#ifdef CORE_BUG_PIERIS_214395
	ctx_pix = TPageEditor_AddContext(self, cur_ctx_pix,
		zindex, ztype, opacity, in_element_pix, !in_before_info->fIsBefore);
#else /* CORE_BUG_PIERIS_214395 */
	ctx_pix = TPageEditor_AddContext(self, cur_ctx_pix,
		zindex, ztype, opacity, in_element_pix, in_before_info->fElementPix == slim_pix_nil);
#endif /* CORE_BUG_PIERIS_214395 */

#endif /* SLIM_CONFIG_USE_HBBTV */

	if (ctx_pix == slim_pix_nil)
		return slim_pix_nil;
	floatbase_pix = TPageEditor_AddFloatBase(self, ctx_pix, SLIM_EDITOR_FLOATBASE_UNKNOWN);
	if (floatbase_pix == slim_pix_nil)
		return slim_pix_nil;

	switch (in_box_type & SLIM_EDITOR_BOX_OVERFLOWMASK) {
	case SLIM_EDITOR_BOX_OVERFLOW_MARQUEE:
		box_type = SLIM_EDITOR_BOX_MARQUEE_ABSOLUTE;
		break;
	case SLIM_EDITOR_BOX_OVERFLOW_SCROLL:
		box_type = SLIM_EDITOR_BOX_SCROLL_ABSOLUTE;
		break;
	default:
		box_type = SLIM_EDITOR_BOX_BLOCK_ABSOLUTE;
		break;
	}

	self->fDirtyContexts++;
	ctx = TPageEditor_LocateItem(self, ctx_pix);
	ctx->fFormatCtx.fFormatFlag |= SLIM_EDITORCTX_DIRTY;
	ctx->fFloatBase = floatbase_pix;

	floatbase = TPageEditor_LocateItem(self, floatbase_pix);
	floatbase->fContext = ctx_pix;
	floatbase->fMark = absmark_pix;
	if ((in_box_type & SLIM_EDITOR_BOX_POSITIONMASK) == SLIM_EDITOR_BOX_POSITION_FIXED) {
		ctx->fScrollPix = slim_pix_nil;
		floatbase->fFlag = SLIM_EDITOR_FLOATBASE_FIXED;
		floatbase->fCoordRelativeTo = slim_pix_nil;
		self->fPageLayout->fFixedPosLayers++;
		cont_pix = slim_pix_nil;
	} else {
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, cont_pix) == SLIM_EDITOR_TYPEID_BLOCK);
		block = TPageEditor_LocateItem(self, cont_pix);
		block->fBlockFlag |= SLIM_EDITOR_BLOCK_CONTAIN_ABSOLUTE;
		if ((block->fBlockType & SLIM_EDITOR_BOX_OVERFLOWMASK) != SLIM_EDITOR_BOX_OVERFLOW_VISIBLE) {
			ctx->fScrollPix = TPageEditor_LastChild(self, cont_pix);
		} else {
			ctx->fScrollPix = TPageEditor_ParentScroll(self, cont_pix);
		}
		TPageEditor_UnlocateItem(self, cont_pix);
		floatbase->fFlag = SLIM_EDITOR_FLOATBASE_ABSOLUTE;
		floatbase->fCoordRelativeTo = cont_pix;
	}
	TPageEditor_UnlocateItem(self, floatbase_pix);

	TPageEditor_UnlocateItem(self, ctx_pix);

	if (cont_pix != slim_pix_nil) {
		dfmark_pix = TPageEditor_NewDelayedFormatMark(self, ctx_pix);
		if (dfmark_pix == slim_pix_nil)
			return slim_pix_nil;
		TPageEditor_ChainChildFirst(self, cont_pix, dfmark_pix);
	} else {
		dfmark_pix = slim_pix_nil;
	}
	absmark = TPageEditor_LocateItem(self, absmark_pix);
	absmark->fFloatBase = floatbase_pix;
	absmark->fDelayedFormatMark = dfmark_pix;
	TPageEditor_UnlocateItem(self, absmark_pix);

	block_pix = TPageEditor_AddBlock(self, floatbase_pix, slim_pix_nil, box_type);
	if (block_pix == slim_pix_nil)
		return slim_pix_nil;
	anon_inline_pix = TPageEditor_AddInline(self, slim_pix_nil, slim_pix_nil);
	if (anon_inline_pix == slim_pix_nil)
		return slim_pix_nil;

	block = TPageEditor_LocateItem(self, block_pix);
	block->fBlockFlag |= SLIM_EDITOR_BLOCK_FLOATBASE_CHILD;
	TPageEditor_UnlocateItem(self, block_pix);
	TPageEditor_BindElementAndBlock(self, in_element_pix, in_bind_type, block_pix, anon_inline_pix);

	if (box_type == SLIM_EDITOR_BOX_BLOCK_ABSOLUTE) {
		if (!TPageEditor_ComputeAnonInlineStyle(self, in_element_pix, anon_inline_pix))
			return slim_pix_nil;
		if (!TPageEditor_PrepareBlockBlinker(self, in_element_pix))
			return slim_pix_nil;
	}

	return block_pix;
}

static slim_pix
TPageEditor_AppendInlineBlockX(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix,
		slim_int in_box_type, slim_int in_bind_type)
{
	slim_pix para_pix, parent_block_pix, ibmark_pix, cur_ctx_pix, anon_inline_pix, parent_inline_pix, inline_pix, next_inline_pix, next_paraitem_pix;
	slim_pix ctx_pix, floatbase_pix, block_pix;
	TEditorItem_InlineBlockMark *ibmark;
	TEditorItem_FloatBase *floatbase;
	TEditorItem_FloatContext *ctx;
	TEditorItem_Block *block;
	TEditorItem_Inline *inline_item;
	slim_int zindex, ztype, box_type;
	slim_decimal_fixed_point opacity;

	TPageEditor_ElementContextInfo(self, in_element_pix, in_box_type, &zindex, &ztype, &opacity);
	if (!TPageEditor_PrepareAppendInline(self, in_parent_element_pix, in_before_info, &para_pix, &parent_inline_pix, &next_inline_pix, &next_paraitem_pix))
		return slim_pix_nil;
	inline_pix = TPageEditor_AddInline(self, parent_inline_pix, next_inline_pix);
	if (inline_pix == slim_pix_nil)
		return slim_pix_nil;
	ibmark_pix = TPageEditor_AddInlineBlockMark(self, para_pix, next_paraitem_pix);
	if (ibmark_pix == slim_pix_nil)
		return slim_pix_nil;

	if (ztype != SLIM_EDITOR_CONTEXT_Z_FLOAT)
		cur_ctx_pix = TPageEditor_ParentContextOfPositioned(self, para_pix);
	else
		cur_ctx_pix = TPageEditor_CurrentContext(self, para_pix);
#ifdef CORE_BUG_PIERIS_214395
	ctx_pix = TPageEditor_AddFloatContext(self, cur_ctx_pix,
		zindex, ztype, opacity, in_element_pix, !in_before_info->fIsBefore);
#else /* CORE_BUG_PIERIS_214395 */
	ctx_pix = TPageEditor_AddFloatContext(self, cur_ctx_pix,
		zindex, ztype, opacity, in_element_pix, in_before_info->fElementPix == slim_pix_nil);
#endif /* CORE_BUG_PIERIS_214395 */
	if (ctx_pix == slim_pix_nil)
		return slim_pix_nil;
	parent_block_pix = TPageEditor_ParentItem(self, para_pix);
	floatbase_pix = TPageEditor_AddFloatBaseToBlock(self, parent_block_pix, para_pix, SLIM_EDITOR_FLOATBASE_INLINEBLOCK);
	if (floatbase_pix == slim_pix_nil)
		return slim_pix_nil;

	switch (in_box_type & SLIM_EDITOR_BOX_OVERFLOWMASK) {
	case SLIM_EDITOR_BOX_OVERFLOW_MARQUEE:
		box_type = SLIM_EDITOR_BOX_INLINEMARQUEE;
		break;
	case SLIM_EDITOR_BOX_OVERFLOW_SCROLL:
		box_type = SLIM_EDITOR_BOX_INLINESCROLL;
		break;
	default:
		box_type = SLIM_EDITOR_BOX_INLINEBLOCK;
		break;
	}

	block_pix = TPageEditor_AddBlock(self, floatbase_pix, slim_pix_nil, box_type);
	if (block_pix == slim_pix_nil)
		return slim_pix_nil;
	anon_inline_pix = TPageEditor_AddInline(self, slim_pix_nil, slim_pix_nil);
	if (anon_inline_pix == slim_pix_nil)
		return slim_pix_nil;

	ctx = TPageEditor_LocateItem(self, ctx_pix);
	ctx->fFloatBase = floatbase_pix;
	ctx->fScrollPix = TPageEditor_ParentScroll(self, parent_block_pix);
	TPageEditor_UnlocateItem(self, ctx_pix);

	floatbase = TPageEditor_LocateItem(self, floatbase_pix);
	floatbase->fContext = ctx_pix;
	floatbase->fCoordRelativeTo = para_pix;
	floatbase->fMark = ibmark_pix;
	TPageEditor_UnlocateItem(self, floatbase_pix);
	block = TPageEditor_LocateItem(self, block_pix);
	if ((in_box_type & SLIM_EDITOR_BOX_POSITIONMASK) == SLIM_EDITOR_BOX_POSITION_RELATIVE) {
		block->fBlockFlag |= (SLIM_EDITOR_BLOCK_FLOATBASE_CHILD | SLIM_EDITOR_BLOCK_RELATIVE);
	} else {
		block->fBlockFlag |= SLIM_EDITOR_BLOCK_FLOATBASE_CHILD;
	}
	TPageEditor_UnlocateItem(self, block_pix);
	ibmark = TPageEditor_LocateItem(self, ibmark_pix);
	ibmark->fInline = inline_pix;
	ibmark->fFloatBase = floatbase_pix;
	TPageEditor_UnlocateItem(self, ibmark_pix);
	inline_item = TPageEditor_LocateItem(self, inline_pix);
	inline_item->fElement = in_element_pix;
	inline_item->fParagraphItem = ibmark_pix;
	TPageEditor_UnlocateItem(self, inline_pix);

	TPageEditor_BindElementAndBlock(self, in_element_pix, in_bind_type, block_pix, anon_inline_pix);

	if (!TPageEditor_ComputeAnonInlineStyle(self, in_element_pix, anon_inline_pix))
		return slim_pix_nil;
	return block_pix;
}

slim_bool
TPageEditor_AppendBlock(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix,
						slim_int in_box_type)
{
	slim_pix block_pix;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	block_pix = TPageEditor_AppendBlockX(self, in_parent_element_pix, in_before_info, in_element_pix, in_box_type, SLIM_EDITOR_BIND_BLOCK);
	if (block_pix == slim_pix_nil)
		return slim_false;

	if (!TPageEditor_Compute0BlockStyle(self, in_element_pix))
		return slim_false;
	return slim_true;
}

slim_bool
TPageEditor_AppendInline(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
		slim_pix in_element_pix, slim_int in_box_type)
{
	slim_pix inline_pix, para_pix, parent_inline_pix, open_inline_pix, next_inline_pix, next_paraitem_pix;
	TEditorItem_Inline *inline_item;
	slim_int zindex, ztype;
	slim_bool relative;
	slim_decimal_fixed_point opacity;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	if (!TPageEditor_PrepareAppendInline(self, in_parent_element_pix, in_before_info, &para_pix, &parent_inline_pix, &next_inline_pix, &next_paraitem_pix))
		return slim_false;
	relative = ((in_box_type & SLIM_EDITOR_BOX_POSITIONMASK) == SLIM_EDITOR_BOX_POSITION_RELATIVE);
	if (relative) {
		inline_pix = TPageEditor_AddRelativeInline(self, parent_inline_pix, next_inline_pix);
	} else {
		inline_pix = TPageEditor_AddInline(self, parent_inline_pix, next_inline_pix);
	}
	if (inline_pix == slim_pix_nil)
		return slim_false;
	TPageEditor_BindElementAndInline(self, in_element_pix, SLIM_EDITOR_BIND_INLINE, inline_pix);

	if (!TPageEditor_PrepareBlockBlinker(self, in_element_pix))
		return slim_false;

	/* Note: possibility of memory optimization when dynamic feature (including :hover) is not supported */
	/* e.g.: if (style_ex->fBorderWidth[SLIM_STYLE_LEFT] != 0) ... */
	open_inline_pix = TPageEditor_AddOpenInline(self, para_pix, next_paraitem_pix, inline_pix);
	if (open_inline_pix == slim_pix_nil){
		return slim_false;
	}
	inline_item = TPageEditor_LocateItem(self, inline_pix);
	inline_item->fParagraphItem = open_inline_pix;
	TPageEditor_UnlocateItem(self, inline_pix);

	/* the code below should be after fParagraphItem is initialized */
	TPageEditor_ElementContextInfo(self, in_element_pix, in_box_type, &zindex, &ztype, &opacity);
	if (relative || opacity != SLIM_STYLE_OPACITY_OPAQUE) {
		if (!TPageEditor_PrepareInlineContext(self, in_element_pix, para_pix, inline_pix, in_before_info, zindex, ztype, opacity))
			return slim_false;
	}

	if (!TPageEditor_Compute0InlineStyle(self, in_element_pix))
		return slim_false;

	return slim_true;
}

slim_bool
TPageEditor_AppendFloat(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix,
						slim_int in_box_type)
{
	slim_pix block_pix;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	block_pix = TPageEditor_AppendFloatX(self, in_parent_element_pix, in_before_info, in_element_pix, in_box_type, SLIM_EDITOR_BIND_FLOATBLOCK);
	if (block_pix == slim_pix_nil)
		return slim_false;

	if (!TPageEditor_Compute0FloatBlockStyle(self, in_element_pix))
		return slim_false;
	TPageEditor_DetermineRootBlockPosition(self, block_pix);
	return slim_true;
}

slim_bool
TPageEditor_AppendAbsolute(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, slim_int in_box_type)
{
	slim_pix block_pix;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	block_pix =TPageEditor_AppendAbsoluteX(self, in_parent_element_pix, in_before_info, in_element_pix, in_box_type, SLIM_EDITOR_BIND_ABSOLUTEBLOCK);
	if (block_pix == slim_pix_nil)
		return slim_false;
	if (!TPageEditor_Compute0AbsoluteBlockStyle(self, in_element_pix))
		return slim_false;
	TPageEditor_DetermineRootBlockPosition(self, block_pix);
	return slim_true;
}

slim_bool
TPageEditor_AppendImage(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
		slim_pix in_element_pix, slim_pix in_page_image_pix, slim_int in_box_type)
{
	slim_pix inline_pix, para_pix, image_pix, parent_inline_pix, next_inline_pix, next_paraitem_pix;
	TPageImage *page_image;
	TEditorItem_Inline *inline_item;
	slim_int zindex, ztype;
	slim_bool relative;
	slim_decimal_fixed_point opacity;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	if (!TPageEditor_PrepareAppendInline(self, in_parent_element_pix, in_before_info, &para_pix, &parent_inline_pix, &next_inline_pix, &next_paraitem_pix))
		return slim_false;
	relative = ((in_box_type & SLIM_EDITOR_BOX_POSITIONMASK) == SLIM_EDITOR_BOX_POSITION_RELATIVE);
	if (relative) {
		inline_pix = TPageEditor_AddRelativeInline(self, parent_inline_pix, next_inline_pix);
	} else {
		inline_pix = TPageEditor_AddInline(self, parent_inline_pix, next_inline_pix);
	}
	if (inline_pix == slim_pix_nil)
		return slim_false;
	TPageEditor_BindElementAndInline(self, in_element_pix, SLIM_EDITOR_BIND_IMAGE, inline_pix);

	image_pix = TPageEditor_AddImage(self, para_pix, next_paraitem_pix, inline_pix, in_page_image_pix);
	if (image_pix == slim_pix_nil)
		return slim_false;
	inline_item = TPageEditor_LocateItem(self, inline_pix);
	inline_item->fParagraphItem = image_pix;
	TPageEditor_UnlocateItem(self, inline_pix);
	page_image = TPageDepot_LocateItem(TPageEditor_PageDepot(self), in_page_image_pix);
	page_image->fImageElement = in_element_pix;
	TPageDepot_UnlocateItem(TPageEditor_PageDepot(self), in_page_image_pix);

	/* the code below should be after fParagraphItem is initialized */
	TPageEditor_ElementContextInfo(self, in_element_pix, in_box_type, &zindex, &ztype, &opacity);
	if (relative || opacity != SLIM_STYLE_OPACITY_OPAQUE) {
		if (!TPageEditor_PrepareInlineContext(self, in_element_pix, para_pix, inline_pix, in_before_info, zindex, ztype, opacity))
			return slim_false;
	}

	if (!TPageEditor_Compute0ImageInlineStyle(self, in_element_pix))
		return slim_false;

	return slim_true;
}

slim_bool
TPageEditor_AppendBlockImage(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix,
	slim_pix in_page_image_pix, slim_int in_box_type, slim_int in_bind_type)
{
	slim_pix block_pix, para_pix, parent_inline_pix, inline_pix, image_pix;
	TPageImage *page_image;
	TEditorItem_Inline *inline_item;
	TEditorItem_Block *block;
	TEditorItem_Paragraph *para;
	TEditorBeforeThis before_info;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	switch (in_bind_type) {
	case SLIM_EDITOR_BIND_FLOATIMAGE:
		block_pix = TPageEditor_AppendFloatX(self, in_parent_element_pix, in_before_info, in_element_pix,
						in_box_type, in_bind_type);
		break;
	case SLIM_EDITOR_BIND_ABSOLUTEIMAGE:
		block_pix = TPageEditor_AppendAbsoluteX(self, in_parent_element_pix, in_before_info, in_element_pix,
						in_box_type, in_bind_type);
		break;
	case SLIM_EDITOR_BIND_BLOCKIMAGE:
	default:
		block_pix = TPageEditor_AppendBlockX(self, in_parent_element_pix, in_before_info, in_element_pix,
						in_box_type, in_bind_type);
		break;
	}
	if (block_pix == slim_pix_nil)
		return slim_false;

	if ((in_box_type & SLIM_EDITOR_BOX_DISPLAYMASK) == SLIM_EDITOR_BOX_DISPLAY_LISTITEM) {
		/* replaced element does not have a marker */
		block = TPageEditor_LocateItem(self, block_pix);
		block->fBlockFlag |= SLIM_EDITOR_BLOCK_LISTITEM;
		TPageEditor_UnlocateItem(self, block_pix);
	}

	TEditorBeforeThis_Initialize(&before_info);
	if (!TPageEditor_PrepareAppendInline(self, in_element_pix, &before_info, &para_pix, &parent_inline_pix, slim_nil, slim_nil))
		return slim_false;
	inline_pix = TPageEditor_AddInline(self, parent_inline_pix, slim_pix_nil);
	if (inline_pix == slim_pix_nil)
		return slim_false;
	TPageEditor_BindElementAndInline(self, in_element_pix, in_bind_type, inline_pix);

	image_pix = TPageEditor_AddImage(self, para_pix, slim_pix_nil, inline_pix, in_page_image_pix);
	if (image_pix == slim_pix_nil)
		return slim_false;
	inline_item = TPageEditor_LocateItem(self, inline_pix);
	inline_item->fParagraphItem = image_pix;
	TPageEditor_UnlocateItem(self, inline_pix);
	page_image = TPageDepot_LocateItem(TPageEditor_PageDepot(self), in_page_image_pix);
	page_image->fImageElement = in_element_pix;
	TPageDepot_UnlocateItem(TPageEditor_PageDepot(self), in_page_image_pix);

	para = TPageEditor_LocateItem(self, para_pix);
	para->fParaFlag |= SLIM_EDITOR_PARA_CLOSED;
	TPageEditor_UnlocateItem(self, para_pix);

	if (!TPageEditor_Compute0ReplacedBlockStyle(self, in_element_pix))
		return slim_false;
	if (!TPageEditor_Compute0ImageInlineStyle(self, in_element_pix))
		return slim_false;
	TPageEditor_DetermineRootBlockPosition(self, block_pix);

	return slim_true;
}

slim_bool
TPageEditor_MarkerMetrics(TPageEditor *self, slim_int in_symbol, slim_int in_value, TAWSFont in_font,
	slim_int in_direction, slim_pix in_page_image_pix, slim_int *out_width, slim_int *out_ascent,
	slim_int *out_descent)
{
	slim_char buf[13];
	slim_int len;
	slim_pix image_incl_pix;
	TFontMetricsInfo met;
	TPageInclusion_Image *image_incl;
	TPageImage *page_image;
	TWWWImage image;
	TPageDepot *depot;

	if (in_page_image_pix) {
		depot = TPageEditor_PageDepot(self);
		image_incl_pix = TPageDepot_ParentItem(depot, in_page_image_pix);
		image_incl = TPageDepot_LocateItem(depot, image_incl_pix);
		if ((image_incl->fFlag & (SLIM_IMAGEINC_SIZEAVAIL|SLIM_IMAGEINC_NOTIMAGE)) == SLIM_IMAGEINC_SIZEAVAIL) {
			page_image = TPageDepot_LocateItem(depot, in_page_image_pix);
			if (page_image->fPageImageFlag & SLIM_PAGEIMAGE_NOTIMAGE) {
				image = slim_nil;
			} else {
				image = page_image->fImage;
				if (image == slim_nil)
					image = image_incl->fImage;
			}
			TPageDepot_UnlocateItem(depot, in_page_image_pix);
			if (image != slim_nil && (TWWWImage_Frames(image) != 0 || (image_incl->fFlag & SLIM_IMAGEINC_VALID_IMAGE))) {
				*out_width = image_incl->fLogicalWidth;
				*out_ascent = image_incl->fLogicalHeight;
				if (TBrowserPane_NeedAdjustMag(self->fPane)) {
					*out_width = TBrowserPane_MagToExternal(self->fPane, *out_width);
					*out_ascent = TBrowserPane_MagToExternal(self->fPane, *out_ascent);
				}
				*out_descent = 0;
				TPageDepot_UnlocateItem(depot, image_incl_pix);
				return slim_true;	/* image */
			}
		}
		TPageDepot_UnlocateItem(depot, image_incl_pix);
		/* image is not retrieved or decoded, default is in_symbol */
	}

	switch (in_symbol) {
	case SLIM_STYLE_ENUM_NONE:
		*out_width = *out_ascent = *out_descent = 0;
		break;
	case SLIM_STYLE_ENUM_DISC:
	case SLIM_STYLE_ENUM_CIRCLE:
	case SLIM_STYLE_ENUM_SQUARE:
		SLIM_LOG_FUNCENTER(AWS, GetSymbolMarkerMetrics, 0, ("font=%d symbol=%d (TPageEditor_MarkerMetrics)", in_font, in_symbol));
		(*self->fAWSInterface->fGetSymbolMarkerMetricsProc)(self->fAWSPane, in_font, in_symbol,
			out_width, out_ascent, out_descent);
		SLIM_LOG_FUNCEXIT(("width=%d ascent=%d descent=%d", out_width, out_ascent, out_descent));
		break;
	default:
		TPageEditor_NumericMarkerText(self, in_symbol, in_value, in_font, in_direction, buf, &len);
		*out_width = TBrowserPane_AWSGetCharsWidth(self->fPane, in_font, buf, len, SLIM_CHARSET_ISO_8859_1);
			/* Ugh!: charset */
		TBrowserPane_AWSGetFontMetricsInfo(self->fPane, in_font, &met);
		*out_ascent = met.fAscent; *out_descent = met.fDescent;
		break;
	}
	return slim_false;	/* symbol */
}

slim_bool
TPageEditor_AppendMarker(TPageEditor *self, slim_pix in_parent_element_pix, slim_pix in_element_pix, slim_int in_value)
{
	slim_pix parent_inline_pix, marker_inline_pix, para_pix, marker_pix, page_image_pix, block_pix;
	TEditorItem_Element *element;
	TEditorItem_Inline *inline_item;
	TEditorItem_Block *block;
	TURLString image_url;
	TPageImage *page_image;
	TElementStyleReader reader;
	TEditorBeforeThis before_info;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	TEditorBeforeThis_Initialize(&before_info);
	if (!TPageEditor_PrepareAppendInline(self, in_element_pix, &before_info, &para_pix, &parent_inline_pix, slim_nil, slim_nil))
		return slim_false;
	marker_inline_pix = TPageEditor_AddInline(self, parent_inline_pix, slim_pix_nil);
	if (marker_inline_pix == slim_pix_nil)
		return slim_false;

	block_pix = TPageEditor_ParentItem(self, para_pix);
	block = TPageEditor_LocateItem(self, block_pix);
	block->fBlockFlag |= SLIM_EDITOR_BLOCK_LISTITEM | SLIM_EDITOR_BLOCK_HAS_MARKER;
	TPageEditor_UnlocateItem(self, block_pix);

	element = TPageEditor_LocateItem(self, in_element_pix);
	TElementStyleReader_Locate(&reader, &element->fCurrentStyle, TPageEditor_ElementStyleClass(self));
	image_url = TElementStyleReader_ListStyleImage(&reader);
	TElementStyleReader_Unlocate(&reader);
	TPageEditor_UnlocateItem(self, in_element_pix);

	if (image_url != slim_nil) {
		page_image_pix = TPageDepot_NewPageListItemImage(TPageEditor_PageDepot(self), image_url);
		if (page_image_pix == slim_pix_nil)
			return slim_false;
	} else {
		page_image_pix = slim_pix_nil;
	}
	marker_pix = TPageEditor_AddMarker(self, para_pix, slim_pix_nil, marker_inline_pix, in_value, page_image_pix);
	if (page_image_pix != slim_pix_nil) {
		page_image = TPageDepot_LocateItem(TPageEditor_PageDepot(self), page_image_pix);
		page_image->fImageElement = in_element_pix;
		TPageDepot_UnlocateItem(TPageEditor_PageDepot(self), page_image_pix);
	}
	if (marker_pix == slim_pix_nil)
		return slim_false;

	inline_item = TPageEditor_LocateItem(self, marker_inline_pix);
	inline_item->fElement = in_element_pix;
	inline_item->fParagraphItem = marker_pix;
	TPageEditor_UnlocateItem(self, marker_inline_pix);

	if (!TPageEditor_ComputeMarkerInlineStyle(self, in_element_pix, marker_inline_pix))
		return slim_false;

	return slim_true;
}

slim_bool
TPageEditor_ElementSetMarkerValue(TPageEditor *self, slim_pix in_element_pix, slim_int in_value)
{
	slim_int bind_type;
	slim_pix box_pix, marker_pix;
	TEditorItem_Element *element;
	TEditorItem_Marker *marker;
	slim_bool change;

	change = slim_false;
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_element_pix) == SLIM_EDITOR_TYPEID_ELEMENT);
	element = TPageEditor_LocateItem(self, in_element_pix);
	bind_type = element->fBindType;
	box_pix = element->fBox;
	TPageEditor_UnlocateItem(self, in_element_pix);
	switch (bind_type) {
	case SLIM_EDITOR_BIND_BLOCK:
	case SLIM_EDITOR_BIND_FLOATBLOCK:
	case SLIM_EDITOR_BIND_ABSOLUTEBLOCK:
	case SLIM_EDITOR_BIND_INLINEBLOCK:
		marker_pix = TPageEditor_MarkerPixOfListItem(self, box_pix, slim_nil);
		if (marker_pix == slim_pix_nil) {
			break;
		}
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, marker_pix) == SLIM_EDITOR_TYPEID_MARKER);
		marker = TPageEditor_LocateItem(self, marker_pix);
		change = (marker->fValue != in_value);
		marker->fValue = in_value;
		TPageEditor_UnlocateItem(self, marker_pix);
		break;
	default:
		break;
	}
	return change;
}

void
TPageEditor_DetermineOpenInlinePosition(TPageEditor *self, slim_pix in_pix)
{
	slim_pix inline_pix;
	TEditorItem_OpenInline *open_inline;
	TEditorStyle_InlineEx *style_ex;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_OPENINLINE);
	open_inline = TPageEditor_LocateItem(self, in_pix);
	inline_pix = open_inline->fInline;
	style_ex = TPageEditor_LocateInlineStyleEx(self, inline_pix);
	open_inline->fRect.fWidth =
		style_ex->fMargin[SLIM_STYLE_LEFT] +
		style_ex->fBorderWidth[SLIM_STYLE_LEFT] +
		style_ex->fPadding[SLIM_STYLE_LEFT];
	open_inline->fRect.fHeight =
		style_ex->fBorderWidth[SLIM_STYLE_TOP] + style_ex->fPadding[SLIM_STYLE_TOP] +
		style_ex->fPadding[SLIM_STYLE_BOTTOM] + style_ex->fBorderWidth[SLIM_STYLE_BOTTOM]; 
	if (style_ex->fBorderWidth[SLIM_STYLE_LEFT] > 0 || style_ex->fPadding[SLIM_STYLE_LEFT] > 0
		|| open_inline->fRect.fHeight > 0 || TPageEditor_FullStandardsMode(self)) {
		open_inline->fRect.fHeight += style_ex->fAscent + style_ex->fDescent;
	}
	TPageEditor_UnlocateInlineStyleEx(self, inline_pix);
	TPageEditor_UnlocateItem(self, in_pix);
}

slim_bool
TPageEditor_AppendInlineBlock(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
							  slim_pix in_element_pix, slim_int in_box_type)
{
	slim_pix block_pix;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	block_pix = TPageEditor_AppendInlineBlockX(self, in_parent_element_pix, in_before_info,
		in_element_pix, in_box_type, SLIM_EDITOR_BIND_INLINEBLOCK);
	if (block_pix == slim_pix_nil)
		return slim_false;
	if (!TPageEditor_Compute0FloatBlockStyle(self, in_element_pix))	/* Ugh!: */
		return slim_false;

	if (!TPageEditor_Compute0InlineBlockInlineStyle(self, in_element_pix))
		return slim_false;
	TPageEditor_DetermineRootBlockPosition(self, block_pix);
	if (!TPageEditor_PrepareBlockBlinker(self, in_element_pix))
		return slim_false;
	return slim_true;
}

static slim_pix
TPageEditor_AppendTableX(TPageEditor *self, slim_pix in_parent_element_pix, slim_pix in_element_pix,
						 slim_pix in_parent_block_pix, slim_pix in_next_block_pix, slim_int in_bind_type, TPageTableAttr *in_info)
{
	slim_pix block_pix, anon_inline_pix, table_pix;
	TEditorItem_Table *table;

	block_pix = TPageEditor_AddBlock(self, in_parent_block_pix, in_next_block_pix, SLIM_EDITOR_BOX_TABLE);
	if (block_pix == slim_pix_nil)
		return slim_pix_nil;
	/* append anonymous inline */
	anon_inline_pix = TPageEditor_AddInline(self, slim_pix_nil, slim_pix_nil);
		/* Ugh!: parent == nil is really safe? */
	if (anon_inline_pix == slim_pix_nil)
		return slim_pix_nil;
	TPageEditor_BindElementAndBlock(self, in_element_pix, in_bind_type, block_pix, anon_inline_pix);
	if (!TPageEditor_ComputeAnonInlineStyle(self, in_element_pix, anon_inline_pix))
		return slim_pix_nil;
	table_pix = TPageEditor_AddTable(self, block_pix, slim_pix_nil, SLIM_FLAG_NONE);
	if (table_pix == slim_pix_nil)
		return slim_pix_nil;
	table = TPageEditor_LocateItem(self, table_pix);
	if (in_info == slim_nil) {
		table->fStyle.fFrame = SLIM_FLAG_NONE;
		table->fStyle.fRules = SLIM_FLAG_NONE;
	} else {
		table->fStyle.fFrame = in_info->fFrame;
		table->fStyle.fRules = in_info->fRules;
	}
	TPageEditor_UnlocateItem(self, table_pix);
	return block_pix;
}

slim_bool
TPageEditor_AppendTable(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix,
	slim_int in_box_type, TPageTableAttr *in_info)
{
	slim_pix parent_block_pix, block_pix, next_block_pix;
	slim_int err, zindex, ztype;
	slim_decimal_fixed_point opacity;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	err = TPageEditor_PrepareAppendBlock(self, in_parent_element_pix, in_before_info, &parent_block_pix, &next_block_pix);
	if (err != SLIM_E_OK)
		return (err == SLIM_E_NOMEM) ? slim_false : slim_true;
	block_pix = TPageEditor_AppendTableX(self, in_parent_element_pix, in_element_pix, parent_block_pix, next_block_pix,
		SLIM_EDITOR_BIND_TABLE, in_info);
	if (block_pix == slim_pix_nil)
		return slim_false;

	TPageEditor_ElementContextInfo(self, in_element_pix, in_box_type, &zindex, &ztype, &opacity);
	if ((in_box_type & SLIM_EDITOR_BOX_POSITIONMASK) == SLIM_EDITOR_BOX_POSITION_RELATIVE || 
		opacity != SLIM_STYLE_OPACITY_OPAQUE) {
		if (!TPageEditor_PrepareBlockContext(self, in_element_pix, in_box_type, block_pix, in_before_info, zindex, ztype, opacity))
			return slim_false;
	}

	if (!TPageEditor_Compute0TableStyle(self, in_element_pix))
		return slim_false;
	if (!TPageEditor_PrepareBlockBlinker(self, in_element_pix))
		return slim_false;
	return slim_true;
}

slim_bool
TPageEditor_AppendInlineTable(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix,
	slim_int in_box_type, TPageTableAttr *in_info)
{
	slim_pix block_pix;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	block_pix = TPageEditor_AppendInlineBlockX(self, in_parent_element_pix, in_before_info,
		in_element_pix, in_box_type, SLIM_EDITOR_BIND_INLINETABLE);
	if (block_pix == slim_pix_nil)
		return slim_false;
	if (!TPageEditor_AppendTableX(self, in_parent_element_pix, in_element_pix, block_pix, slim_pix_nil,
		SLIM_EDITOR_BIND_INLINETABLE, in_info))
		return slim_false;

	if (!TPageEditor_Compute0InlineBlockInlineStyle(self, in_element_pix))
		return slim_false;
	if (!TPageEditor_Compute0TableFloatBlockStyle(self, in_element_pix))
		return slim_false;
	TPageEditor_DetermineRootBlockPosition(self, block_pix);

	if (!TPageEditor_Compute0TableStyle(self, in_element_pix))
		return slim_false;
	if (!TPageEditor_PrepareBlockBlinker(self, in_element_pix))
		return slim_false;
	return slim_true;
}

slim_bool
TPageEditor_AppendFloatTable(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix,
	slim_int in_box_type, TPageTableAttr *in_info)
{
	slim_pix float_block_pix;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	float_block_pix = TPageEditor_AppendFloatX(self, in_parent_element_pix, in_before_info, in_element_pix,
		in_box_type, SLIM_EDITOR_BIND_FLOATTABLE);
	if (!float_block_pix)
		return slim_false;
	if (!TPageEditor_AppendTableX(self, in_parent_element_pix, in_element_pix, float_block_pix, slim_pix_nil,
		SLIM_EDITOR_BIND_FLOATTABLE, in_info))
		return slim_false;

	if (!TPageEditor_Compute0TableFloatBlockStyle(self, in_element_pix))
		return slim_false;
	TPageEditor_DetermineRootBlockPosition(self, float_block_pix);

	if (!TPageEditor_Compute0TableStyle(self, in_element_pix))
		return slim_false;
	return slim_true;
}

slim_bool
TPageEditor_AppendAbsoluteTable(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix,
	slim_int in_box_type, TPageTableAttr *in_info)
{
	slim_pix float_block_pix;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	float_block_pix = TPageEditor_AppendAbsoluteX(self, in_parent_element_pix, in_before_info, in_element_pix,
		in_box_type, SLIM_EDITOR_BIND_ABSOLUTETABLE);
	if (!float_block_pix)
		return slim_false;
	if (!TPageEditor_AppendTableX(self, in_parent_element_pix, in_element_pix, float_block_pix, slim_pix_nil,
		SLIM_EDITOR_BIND_ABSOLUTETABLE, in_info))
		return slim_false;

	if (!TPageEditor_Compute0TableFloatBlockStyle(self, in_element_pix))
		return slim_false;
	TPageEditor_DetermineRootBlockPosition(self, float_block_pix);

	if (!TPageEditor_Compute0TableStyle(self, in_element_pix))
		return slim_false;
	return slim_true;
}

slim_bool
TPageEditor_AppendTCaption(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix, TPageTCaptionAttr *in_info)
{
	slim_pix table_pix, tcap_pix, floatbase_pix, block_pix, anon_inline_pix, next_box_pix;
	slim_int err;
	TEditorItem_Block *block;

	if (in_info && in_info->fImplicitCaption) {
		switch (TPageEditor_ElementBindType(self, in_parent_element_pix)) {
		case SLIM_EDITOR_BIND_TABLE:
		case SLIM_EDITOR_BIND_INLINETABLE:
		case SLIM_EDITOR_BIND_FLOATTABLE:
		case SLIM_EDITOR_BIND_ABSOLUTETABLE:
			table_pix = TPageEditor_LastChild(self, TPageEditor_ElementBoxPix(self, in_parent_element_pix));
			break;
		case SLIM_EDITOR_BIND_TBODY:
		case SLIM_EDITOR_BIND_TROW:
			table_pix = TPageEditor_ElementBoxPix(self, in_parent_element_pix);
			table_pix = TPageEditor_FindSelfOrAncestor(self, table_pix, SLIM_EDITOR_TYPEID_TABLE);
			break;
		default:
			table_pix = slim_pix_nil;
			break;
		}
		if (table_pix != slim_pix_nil) {
			next_box_pix = in_before_info->fBoxPix;
			if (next_box_pix != slim_pix_nil && TPageEditor_ParentItem(self, next_box_pix) != table_pix)
				next_box_pix = slim_pix_nil;
		} else {
			err = TPageEditor_PrepareAppendTBody(self, in_parent_element_pix, in_before_info, &table_pix, &next_box_pix);
			if (err != SLIM_E_OK)
				return (err == SLIM_E_NOMEM) ? slim_false : slim_true;
		}
	} else {
		err = TPageEditor_PrepareAppendTBody(self, in_parent_element_pix, in_before_info, &table_pix, &next_box_pix);
		if (err != SLIM_E_OK)
			return (err == SLIM_E_NOMEM) ? slim_false : slim_true;
	}
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, table_pix) == SLIM_EDITOR_TYPEID_TABLE);
	tcap_pix = TPageEditor_AddTCaption(self, table_pix, next_box_pix);
	if (tcap_pix == slim_pix_nil)
		return slim_false;
	floatbase_pix = TPageEditor_AddFloatBase(self, tcap_pix,
		SLIM_EDITOR_FLOATBASE_TABLECAPTION|SLIM_EDITOR_FLOATBASE_NORMALFLOW);
	if (floatbase_pix == slim_pix_nil)
		return slim_false;
	block_pix = TPageEditor_AddBlock(self, floatbase_pix, slim_pix_nil, SLIM_EDITOR_BOX_TCAPTION);
	if (block_pix == slim_pix_nil)
		return slim_false;
	anon_inline_pix = TPageEditor_AddInline(self, slim_pix_nil, slim_pix_nil);
	if (anon_inline_pix == slim_pix_nil)
		return slim_false;

	block = TPageEditor_LocateItem(self, block_pix);
	block->fBlockFlag |= SLIM_EDITOR_BLOCK_FLOATBASE_CHILD;
	TPageEditor_UnlocateItem(self, block_pix);
	TPageEditor_BindElementAndBlock(self, in_element_pix, SLIM_EDITOR_BIND_TCAPTION, block_pix, anon_inline_pix);

	if (!TPageEditor_Compute0TCaptionStyle(self, in_element_pix))
		return slim_false;
	if (!TPageEditor_ComputeAnonInlineStyle(self, in_element_pix, anon_inline_pix))
		return slim_false;
	if (!TPageEditor_PrepareBlockBlinker(self, in_element_pix))
		return slim_false;
	return slim_true;
}

slim_bool
TPageEditor_AppendTBody(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix,
	slim_int in_box_type, TPageTBodyAttr *in_info)
{
	slim_pix table_pix, tbody_pix, next_box_pix;
	TEditorItem_Element *element;
	TEditorItem_TBody *tbody;
	TEditorItem_Table *table;
	slim_int err;

	err = TPageEditor_PrepareAppendTBody(self, in_parent_element_pix, in_before_info, &table_pix, &next_box_pix);
	if (err != SLIM_E_OK)
		return (err == SLIM_E_NOMEM) ? slim_false : slim_true;
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, table_pix) == SLIM_EDITOR_TYPEID_TABLE);
	tbody_pix = TPageEditor_AddTBody(self, table_pix, next_box_pix, SLIM_FLAG_NONE);
	if (tbody_pix == slim_pix_nil)
		return slim_false;
	element = TPageEditor_LocateItem(self, in_element_pix);
	element->fBindType = SLIM_EDITOR_BIND_TBODY;
	element->fBox = tbody_pix;
	TPageEditor_UnlocateItem(self, in_element_pix);
	tbody = TPageEditor_LocateItem(self, tbody_pix);
	switch(in_box_type) {
	case SLIM_EDITOR_BOX_THEAD: tbody->fGroupType = SLIM_EDITOR_TGROUP_THEAD; break;
	case SLIM_EDITOR_BOX_TFOOT: tbody->fGroupType = SLIM_EDITOR_TGROUP_TFOOT; break;
	default: SLIM_ASSERT(slim_false);
	case SLIM_EDITOR_BOX_TBODY: tbody->fGroupType = SLIM_EDITOR_TGROUP_TBODY; break;
	}
	TPageEditor_UnlocateItem(self, tbody_pix);
	if (in_box_type != SLIM_EDITOR_BOX_TBODY) {
		table = TPageEditor_LocateItem(self, table_pix);
		if (in_box_type == SLIM_EDITOR_BOX_THEAD)
			table->fTableFlag |= SLIM_EDITOR_TABLE_CONTAIN_THEAD;
		else
			table->fTableFlag |= SLIM_EDITOR_TABLE_CONTAIN_TFOOT;
		TPageEditor_UnlocateItem(self, table_pix);
	}
	if (!TPageEditor_PrepareBlockBlinker(self, in_element_pix))
		return slim_false;
	return slim_true;
}

slim_bool
TPageEditor_AppendTRow(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix,
	TPageTRowAttr *in_info)
{
	slim_pix tbody_pix, trow_pix, next_box_pix;
	TEditorItem_Element *element;
	slim_int err;

	err = TPageEditor_PrepareAppendTRow(self, in_parent_element_pix, in_before_info, &tbody_pix, &next_box_pix);
	if (err != SLIM_E_OK)
		return (err == SLIM_E_NOMEM) ? slim_false : slim_true;
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, tbody_pix) == SLIM_EDITOR_TYPEID_TBODY);
	trow_pix = TPageEditor_AddTRow(self, tbody_pix, next_box_pix, SLIM_FLAG_NONE);
	if (trow_pix == slim_pix_nil)
		return slim_false;
	element = TPageEditor_LocateItem(self, in_element_pix);
	element->fBindType = SLIM_EDITOR_BIND_TROW;
	element->fBox = trow_pix;
	TPageEditor_UnlocateItem(self, in_element_pix);
	if (!TPageEditor_PrepareBlockBlinker(self, in_element_pix))
		return slim_false;
	return slim_true;
}

slim_bool
TPageEditor_AppendTCell(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix,
	slim_int in_box_type, TPageTCellAttr *in_info)
{
	slim_pix trow_pix, tcell_pix, floatbase_pix, block_pix, anon_inline_pix, next_box_pix;
	TEditorItem_TCell *tcell;
	TEditorItem_Block *block;
	slim_int err;

	err = TPageEditor_PrepareAppendTCell(self, in_parent_element_pix, in_before_info, &trow_pix, &next_box_pix);
	if (err != SLIM_E_OK)
		return (err == SLIM_E_NOMEM) ? slim_false : slim_true;
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, trow_pix) == SLIM_EDITOR_TYPEID_TROW);
	tcell_pix = TPageEditor_AddTCell(self, trow_pix, next_box_pix, SLIM_FLAG_NONE);
	if (tcell_pix == slim_pix_nil)
		return slim_false;
	floatbase_pix = TPageEditor_AddFloatBase(self, tcell_pix,
		SLIM_EDITOR_FLOATBASE_TABLECELL|SLIM_EDITOR_FLOATBASE_NORMALFLOW);
	if (floatbase_pix == slim_pix_nil)
		return slim_false;
	block_pix = TPageEditor_AddBlock(self, floatbase_pix, slim_pix_nil, SLIM_EDITOR_BOX_TCELL);
	if (block_pix == slim_pix_nil)
		return slim_false;
	anon_inline_pix = TPageEditor_AddInline(self, slim_pix_nil, slim_pix_nil);
	if (anon_inline_pix == slim_pix_nil)
		return slim_false;

	block = TPageEditor_LocateItem(self, block_pix);
	block->fBlockFlag |= SLIM_EDITOR_BLOCK_FLOATBASE_CHILD;
	if ((in_box_type & SLIM_EDITOR_BOX_POSITIONMASK) == SLIM_EDITOR_BOX_POSITION_RELATIVE) {
		block->fBlockFlag |= SLIM_EDITOR_BLOCK_RELATIVE;
	}
	TPageEditor_UnlocateItem(self, block_pix);
	TPageEditor_BindElementAndBlock(self, in_element_pix, SLIM_EDITOR_BIND_TCELL, block_pix, anon_inline_pix);

	if (!TPageEditor_Compute0TCellStyle(self, in_element_pix))
		return slim_false;
	if (!TPageEditor_ComputeAnonInlineStyle(self, in_element_pix, anon_inline_pix))
		return slim_false;
	tcell = TPageEditor_LocateItem(self, tcell_pix);
	if (in_info == slim_nil) {
		tcell->fRowSpan = tcell->fColSpan = 1;
	} else {
		tcell->fRowSpan = in_info->fRowSpan;
		tcell->fColSpan = in_info->fColSpan;
		if (in_info->fNoWrap)
			tcell->fCellFlag |= SLIM_TCELL_FLAG_STYLE_NOWRAP;
	}
	TPageEditor_UnlocateItem(self, tcell_pix);
	if (!TPageEditor_PrepareBlockBlinker(self, in_element_pix))
		return slim_false;
	return slim_true;
}

slim_bool
TPageEditor_AppendTColGroup(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix,
	TEditorItem_TColGroup *in_info)
{
	slim_pix table_pix, tcols_pix, next_box_pix;
	TEditorItem_Element *element;
	TEditorItem_TColGroup *tcols;
	slim_int err;

	err = TPageEditor_PrepareAppendTBody(self, in_parent_element_pix, in_before_info, &table_pix, &next_box_pix);
	if (err != SLIM_E_OK)
		return (err == SLIM_E_NOMEM) ? slim_false : slim_true;
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, table_pix) == SLIM_EDITOR_TYPEID_TABLE);
	tcols_pix = TPageEditor_AddTColGroup(self, table_pix, next_box_pix, in_info, SLIM_FLAG_NONE);
	if (tcols_pix == slim_pix_nil)
		return slim_false;
	element = TPageEditor_LocateItem(self, in_element_pix);
	element->fBindType = SLIM_EDITOR_BIND_TCOLGROUP;
	element->fBox = tcols_pix;
	TPageEditor_UnlocateItem(self, in_element_pix);
	tcols = TPageEditor_LocateItem(self, tcols_pix);
	tcols->fElement = in_element_pix;
	TPageEditor_UnlocateItem(self, tcols_pix);
	if (!TPageEditor_Compute0TColGroupStyle(self, in_element_pix))
		return slim_false;
	return slim_true;
}

slim_bool
TPageEditor_AppendTCol(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix,
	TEditorItem_TCol *in_info)
{
	slim_pix tcols_pix, tcol_pix, next_box_pix;
	TEditorItem_Element *element;
	TEditorItem_TCol *tcol;
	slim_int err;

	err = TPageEditor_PrepareAppendTCol(self, in_parent_element_pix, in_before_info, &tcols_pix, &next_box_pix);
	if (err != SLIM_E_OK)
		return (err == SLIM_E_NOMEM) ? slim_false : slim_true;
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, tcols_pix) == SLIM_EDITOR_TYPEID_TCOLGROUP);
	tcol_pix = TPageEditor_AddTCol(self, tcols_pix, next_box_pix, in_info);
	if (tcol_pix == slim_pix_nil)
		return slim_false;
	element = TPageEditor_LocateItem(self, in_element_pix);
	element->fBindType = SLIM_EDITOR_BIND_TCOL;
	element->fBox = tcol_pix;
	TPageEditor_UnlocateItem(self, in_element_pix);
	tcol = TPageEditor_LocateItem(self, tcol_pix);
	tcol->fElement = in_element_pix;
	TPageEditor_UnlocateItem(self, tcol_pix);
	if (!TPageEditor_Compute0TColStyle(self, in_element_pix))
		return slim_false;
	return slim_true;
}

slim_bool
TPageEditor_IsSeparateChar(TPageEditor *self, slim_pix in_text_pix, slim_char *in_s,
						   slim_int in_bytes, slim_int in_charset)
{
	slim_int variant_flag;

	/* check text variant flag at first*/
	if (in_text_pix != slim_pix_nil) {
		/* Standard Spaces : NBSP */
		variant_flag = TPageEditor_ItemVariantFlag(self, in_text_pix);
		if ((variant_flag & SLIM_EDITOR_TEXTVARIANT_NBSP) == SLIM_EDITOR_TEXTVARIANT_NBSP) {
			return slim_true;
		}
	}

	if ((in_bytes == 0) || (in_s == slim_nil)) {
		return slim_false;
	}
	return (slim_i18n_is_separate_char(in_s, in_bytes, in_charset));
}



slim_int
TPageEditor_TextTransformStyle(TPageEditor *self, slim_pix in_inline_pix)
{
	TEditorStyle_InlineEx *style_ex;
	slim_int style;
	style_ex = TPageEditor_LocateInlineStyleEx(self, in_inline_pix);
	style = style_ex->fTextTransform;
	TPageEditor_UnlocateInlineStyleEx(self, in_inline_pix);
	return style;
}

slim_bool
TPageEditor_AppendText(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
					   slim_int in_off, slim_int in_len, slim_pix *inout_textnode_pix)
{
	slim_pix text_node_pix, para_pix, inline_pix, text_pix, next_paraitem_pix;
	TEditorItem_TextNode *text_node;
	TEditorItem_Text *text;
	slim_int style;

	/* Ugh!: should check parent bind type */
	if (!TPageEditor_AddTextNode(self, in_parent_element_pix, in_before_info->fElementPix, inout_textnode_pix))
		return slim_false;
	text_node_pix = *inout_textnode_pix;
	if (TPageEditor_ElementBoxPix(self, in_parent_element_pix) == slim_pix_nil){
		/* means display property of parent is none */
		*inout_textnode_pix = text_node_pix;
		return slim_true;
	}
	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix)) {
		*inout_textnode_pix = text_node_pix;
		return slim_true;
	}

	if (!TPageEditor_PrepareAppendInline(self, in_parent_element_pix, in_before_info, &para_pix, &inline_pix, slim_nil, &next_paraitem_pix))
		return slim_false;
	style = TPageEditor_TextTransformStyle(self, inline_pix);
	switch (style) {
	case SLIM_STYLE_ENUM_UPPERCASE:
	case SLIM_STYLE_ENUM_LOWERCASE:
	case SLIM_STYLE_ENUM_CAPITALIZE:
		text_pix = TPageEditor_AddTransformedText(self, para_pix, next_paraitem_pix, text_node_pix,
												  inline_pix, in_off, in_len, style);
		break;
	default:
		text_pix = TPageEditor_AddText(self, para_pix, next_paraitem_pix, inline_pix, in_off, in_len);
		break;
	}
	if (text_pix == slim_pix_nil) {
		return slim_false;
	}
	text_node = TPageEditor_LocateItem(self, text_node_pix);
	text = TPageEditor_LocateItem(self, text_pix);
	text_node->fBox = text_pix;
	text_node->fText.off = in_off;
	text_node->fText.len = in_len;
	if (text->fType->fID == SLIM_EDITOR_TYPEID_TEXT) {
		text->fTextNode = text_node_pix;
	}
	TPageEditor_UnlocateItem(self, text_pix);
	TPageEditor_UnlocateItem(self, text_node_pix);
	*inout_textnode_pix = text_node_pix;
	return slim_true;
}

slim_bool
TPageEditor_AppendNBSPText(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
						   slim_int in_off, slim_int in_len, slim_pix *inout_textnode_pix)
{
	slim_pix text_node_pix, para_pix, inline_pix, text_pix, next_paraitem_pix;
	TEditorItem_TextNode *text_node;
	TEditorItem_Text *text;

	/* Ugh!: should check parent bind type */
	if (!TPageEditor_AddTextNode(self, in_parent_element_pix, in_before_info->fElementPix, inout_textnode_pix))
		return slim_false;
	text_node_pix = *inout_textnode_pix;
	if (TPageEditor_ElementBoxPix(self, in_parent_element_pix) == slim_pix_nil){
		/* means display property of parent is none */
		*inout_textnode_pix = text_node_pix;
		return slim_true;
	}
	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix)) {
		*inout_textnode_pix = text_node_pix;
		return slim_true;
	}

	if (!TPageEditor_PrepareAppendInline(self, in_parent_element_pix, in_before_info, &para_pix, &inline_pix, slim_nil, &next_paraitem_pix))
		return slim_false;
	text_pix = TPageEditor_AddNBSPText(self, para_pix, next_paraitem_pix, inline_pix, in_off, in_len);
	if (text_pix == slim_pix_nil)
		return slim_false;
	text_node = TPageEditor_LocateItem(self, text_node_pix);
	text = TPageEditor_LocateItem(self, text_pix);
	text_node->fBox = text_pix;
	text_node->fText.off = in_off;
	text_node->fText.len = in_len;
	text->fTextNode = text_node_pix;
	TPageEditor_UnlocateItem(self, text_pix);
	TPageEditor_UnlocateItem(self, text_node_pix);

	*inout_textnode_pix = text_node_pix;
	return slim_true;
}

slim_bool
TPageEditor_AppendSHYText(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
						  slim_int in_off, slim_int in_len, slim_pix *inout_textnode_pix)
{
	slim_pix text_node_pix, para_pix, inline_pix, text_pix, next_paraitem_pix;
	TEditorItem_TextNode *text_node;
	TEditorItem_Text *text;

	/* Ugh!: should check parent bind type */
	if (!TPageEditor_AddTextNode(self, in_parent_element_pix, in_before_info->fElementPix, inout_textnode_pix))
		return slim_false;
	text_node_pix = *inout_textnode_pix;
	if (TPageEditor_ElementBoxPix(self, in_parent_element_pix) == slim_pix_nil){
		/* means display property of parent is none */
		*inout_textnode_pix = text_node_pix;
		return slim_true;
	}
	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix)) {
		*inout_textnode_pix = text_node_pix;
		return slim_true;
	}

	if (!TPageEditor_PrepareAppendInline(self, in_parent_element_pix, in_before_info, &para_pix, &inline_pix, slim_nil, &next_paraitem_pix))
		return slim_false;
	text_pix = TPageEditor_AddSHYText(self, para_pix, next_paraitem_pix, inline_pix, in_off, in_len);
	if (text_pix == slim_pix_nil)
		return slim_false;
	text_node = TPageEditor_LocateItem(self, text_node_pix);
	text = TPageEditor_LocateItem(self, text_pix);
	text_node->fBox = text_pix;
	text_node->fText.off = in_off;
	text_node->fText.len = in_len;
	text->fTextNode = text_node_pix;
	TPageEditor_UnlocateItem(self, text_pix);
	TPageEditor_UnlocateItem(self, text_node_pix);

	*inout_textnode_pix = text_node_pix;
	return slim_true;
}

static slim_bool
TPageEditor_PrepareMarquee(TPageEditor *self, slim_pix in_element_pix, slim_pix in_outline_pix,
						   slim_pix in_marquee_pix)
{
	TPageDepot *depot;
	TEditorItem_Marquee *marquee;
	slim_pix page_marquee_pix, event_target_pix, listener_pix;

	depot = TPageEditor_PageDepot(self);

	/* page marquee */
	page_marquee_pix = TPageDepot_PreparePageMarquee(depot, in_element_pix);
	if (!page_marquee_pix)
		return slim_false;
	marquee = TPageEditor_LocateItem(self, in_marquee_pix);
	marquee->fPageMarquee = page_marquee_pix;
	TPageEditor_UnlocateItem(self, in_marquee_pix);

	/* Create event target */
	event_target_pix = TPageEditor_ElementEventTarget(self, in_element_pix, in_outline_pix);
	if (event_target_pix == slim_pix_nil)
		return slim_false;
	listener_pix = TPageDepot_FindEventListenerByType(depot,
		event_target_pix, slim_pix_nil, SLIM_PAGEEVENT_LISTENER_TYPE_MARQUEE);
	if (listener_pix == slim_pix_nil) {
		listener_pix = TPageDepot_NewMarqueeListener(depot, page_marquee_pix);
		if (listener_pix == slim_pix_nil)
			return slim_false;
		TPageDepot_AppendEventListener(depot, event_target_pix, listener_pix);
	}
	return slim_true;
}

static slim_pix
TPageEditor_AppendMarqueeX(TPageEditor *self, slim_pix in_element_pix, slim_pix in_block_pix, slim_int in_bind_type)
{
	slim_pix anon_inline_pix, marquee_pix, floatbase_pix, mblock_pix;
	TEditorItem_Block *mblock;

	marquee_pix = TPageEditor_AddMarquee(self, in_block_pix, slim_pix_nil);
	if (!marquee_pix)
		return slim_pix_nil;

	floatbase_pix = TPageEditor_AddFloatBase(self, marquee_pix,
		SLIM_EDITOR_FLOATBASE_MARQUEE|SLIM_EDITOR_FLOATBASE_NORMALFLOW);
	if (floatbase_pix == slim_pix_nil)
		return slim_pix_nil;
	mblock_pix = TPageEditor_AddBlock(self, floatbase_pix, slim_pix_nil, SLIM_EDITOR_BOX_MCELL);
	if (mblock_pix == slim_pix_nil)
		return slim_pix_nil;
	anon_inline_pix = TPageEditor_AddInline(self, slim_pix_nil, slim_pix_nil);
	if (anon_inline_pix == slim_pix_nil)
		return slim_pix_nil;

	mblock = TPageEditor_LocateItem(self, mblock_pix);
	mblock->fBlockFlag |= SLIM_EDITOR_BLOCK_FLOATBASE_CHILD;
	TPageEditor_UnlocateItem(self, mblock_pix);
	TPageEditor_BindElementAndBlock(self, in_element_pix, in_bind_type, mblock_pix, anon_inline_pix);

	if (!TPageEditor_Compute0ScrollStyle(self, in_element_pix))
		return slim_pix_nil;
	if (!TPageEditor_ComputeAnonInlineStyle(self, in_element_pix, anon_inline_pix))
		return slim_pix_nil;
	TPageEditor_DetermineRootBlockPosition(self, mblock_pix);

	return marquee_pix;
}

slim_bool
TPageEditor_AppendMarquee(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix,
						  slim_pix in_outline_pix, slim_int in_box_type)
{
	slim_pix parent_block_pix, next_block_pix, block_pix, anon_inline_pix, marquee_pix;
	slim_int err, zindex, ztype;
	slim_decimal_fixed_point opacity;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	err = TPageEditor_PrepareAppendBlock(self, in_parent_element_pix, in_before_info, &parent_block_pix, &next_block_pix);
	if (err != SLIM_E_OK)
		return (err == SLIM_E_NOMEM) ? slim_false : slim_true;
	block_pix = TPageEditor_AddBlock(self, parent_block_pix, next_block_pix, SLIM_EDITOR_BOX_MARQUEE);
	if (block_pix == slim_pix_nil)
		return slim_false;
	TPageEditor_ElementContextInfo(self, in_element_pix, in_box_type, &zindex, &ztype, &opacity);
	if ((in_box_type & SLIM_EDITOR_BOX_POSITIONMASK) == SLIM_EDITOR_BOX_POSITION_RELATIVE || 
		opacity != SLIM_STYLE_OPACITY_OPAQUE) {
		if (!TPageEditor_PrepareBlockContext(self, in_element_pix, in_box_type, block_pix, in_before_info, zindex, ztype, opacity))
 			return slim_false;
	}
	anon_inline_pix = TPageEditor_AddInline(self, slim_pix_nil, slim_pix_nil);
	if (anon_inline_pix == slim_pix_nil)
		return slim_false;
	TPageEditor_BindElementAndBlock(self, in_element_pix, SLIM_EDITOR_BIND_MARQUEE, block_pix, anon_inline_pix);

	marquee_pix = TPageEditor_AppendMarqueeX(self, in_element_pix, block_pix, SLIM_EDITOR_BIND_MARQUEE);
	if (marquee_pix == slim_pix_nil)
		return slim_false;
	if (!TPageEditor_PrepareMarquee(self, in_element_pix, in_outline_pix, marquee_pix))
		return slim_false;

	if (!TPageEditor_PrepareBlockBlinker(self, in_element_pix))
		return slim_false;
	return slim_true;
}

slim_bool
TPageEditor_AppendFloatMarquee(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix,
							   slim_pix in_outline_pix, slim_int in_box_type)
{
	slim_pix block_pix, marquee_pix;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	block_pix = TPageEditor_AppendFloatX(self, in_parent_element_pix, in_before_info, in_element_pix,
		in_box_type, SLIM_EDITOR_BIND_FLOATMARQUEE);
	if (block_pix == slim_pix_nil)
		return slim_false;

	marquee_pix = TPageEditor_AppendMarqueeX(self, in_element_pix, block_pix, SLIM_EDITOR_BIND_FLOATMARQUEE);
	if (marquee_pix == slim_pix_nil)
		return slim_false;
	if (!TPageEditor_PrepareMarquee(self, in_element_pix, in_outline_pix, marquee_pix))
		return slim_false;

	if (!TPageEditor_PrepareBlockBlinker(self, in_element_pix))
		return slim_false;
	
	return slim_true;
}

slim_bool
TPageEditor_AppendAbsoluteMarquee(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix,
								  slim_pix in_outline_pix, slim_int in_box_type)
{
	slim_pix block_pix, marquee_pix;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	block_pix = TPageEditor_AppendAbsoluteX(self, in_parent_element_pix, in_before_info, in_element_pix,
		in_box_type, SLIM_EDITOR_BIND_ABSOLUTEMARQUEE);
	if (block_pix == slim_pix_nil)
		return slim_false;

	marquee_pix = TPageEditor_AppendMarqueeX(self, in_element_pix, block_pix, SLIM_EDITOR_BIND_ABSOLUTEMARQUEE);
	if (marquee_pix == slim_pix_nil)
		return slim_false;
	if (!TPageEditor_PrepareMarquee(self, in_element_pix, in_outline_pix, marquee_pix))
		return slim_false;

	if (!TPageEditor_PrepareBlockBlinker(self, in_element_pix))
		return slim_false;
	
	return slim_true;
}

slim_bool
TPageEditor_AppendInlineMarquee(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix,
								slim_pix in_outline_pix, slim_int in_box_type)
{
	slim_pix block_pix, marquee_pix;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	block_pix = TPageEditor_AppendInlineBlockX(self, in_parent_element_pix, in_before_info,
		in_element_pix, in_box_type, SLIM_EDITOR_BIND_INLINEMARQUEE);
	if (block_pix == slim_pix_nil)
		return slim_false;

	marquee_pix = TPageEditor_AppendMarqueeX(self, in_element_pix, block_pix, SLIM_EDITOR_BIND_INLINEMARQUEE);
	if (marquee_pix == slim_pix_nil)
		return slim_false;

	if (!TPageEditor_Compute0InlineBlockInlineStyle(self, in_element_pix))
		return slim_false;
	if (!TPageEditor_PrepareMarquee(self, in_element_pix, in_outline_pix, marquee_pix))
		return slim_false;
	if (!TPageEditor_PrepareBlockBlinker(self, in_element_pix))
		return slim_false;
	return slim_true;
}

static void
TPageEditor_AppendCloseMarquee(TPageEditor *self, slim_pix in_element_pix)
{
	slim_pix box_pix, page_marquee_pix;
	TEditorItem_Marquee *marquee;
	TPageDepot *depot;
	depot = TPageEditor_PageDepot(self);

	box_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	if (!box_pix)
		return;
	box_pix = TPageEditor_ParentItem(self, box_pix);
	box_pix = TPageEditor_ParentItem(self, box_pix);
	marquee = TPageEditor_LocateItem(self, box_pix);
	page_marquee_pix = marquee->fPageMarquee;
	TPageEditor_UnlocateItem(self, box_pix);
	TPageDepot_ClearMarqueeSignal(depot, page_marquee_pix);
}

static slim_pix
TPageEditor_AppendScrollX(TPageEditor *self, slim_pix in_element_pix, slim_pix in_block_pix, slim_int in_bind_type)
{
	slim_pix anon_inline_pix, scroll_pix, floatbase_pix, mblock_pix;
	TEditorItem_Block *mblock;

	scroll_pix = TPageEditor_AddScroll(self, in_block_pix, slim_pix_nil);
	if (scroll_pix == slim_pix_nil)
		return slim_pix_nil;

	floatbase_pix = TPageEditor_AddFloatBase(self, scroll_pix,
			SLIM_EDITOR_FLOATBASE_SCROLL|SLIM_EDITOR_FLOATBASE_NORMALFLOW);
	if (floatbase_pix == slim_pix_nil)
		return slim_pix_nil;
	mblock_pix = TPageEditor_AddBlock(self, floatbase_pix, slim_pix_nil, SLIM_EDITOR_BOX_SCELL);
	if (mblock_pix == slim_pix_nil)
		return slim_pix_nil;
	anon_inline_pix = TPageEditor_AddInline(self, slim_pix_nil, slim_pix_nil);
	if (anon_inline_pix == slim_pix_nil)
		return slim_pix_nil;

	mblock = TPageEditor_LocateItem(self, mblock_pix);
	mblock->fBlockFlag |= SLIM_EDITOR_BLOCK_FLOATBASE_CHILD;
	TPageEditor_UnlocateItem(self, mblock_pix);
	TPageEditor_BindElementAndBlock(self, in_element_pix, in_bind_type, mblock_pix, anon_inline_pix);

	if (!TPageEditor_Compute0ScrollStyle(self, in_element_pix))
		return slim_pix_nil;
	if (!TPageEditor_ComputeAnonInlineStyle(self, in_element_pix, anon_inline_pix))
		return slim_pix_nil;
	TPageEditor_DetermineRootBlockPosition(self, mblock_pix);

	return scroll_pix;
}

slim_bool
TPageEditor_AppendScroll(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
		slim_pix in_element_pix, slim_int in_box_type)
{
	slim_pix parent_block_pix, next_block_pix, block_pix, anon_inline_pix, scroll_pix;
	slim_int err, zindex, ztype;
	slim_decimal_fixed_point opacity;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	err = TPageEditor_PrepareAppendBlock(self, in_parent_element_pix, in_before_info, &parent_block_pix, &next_block_pix);
	if (err != SLIM_E_OK)
		return (err == SLIM_E_NOMEM) ? slim_false : slim_true;
	block_pix = TPageEditor_AddBlock(self, parent_block_pix, next_block_pix, SLIM_EDITOR_BOX_SCROLL);
	if (block_pix == slim_pix_nil)
		return slim_false;
	TPageEditor_ElementContextInfo(self, in_element_pix, in_box_type, &zindex, &ztype, &opacity);
	if ((in_box_type & SLIM_EDITOR_BOX_POSITIONMASK) == SLIM_EDITOR_BOX_POSITION_RELATIVE || 
		opacity != SLIM_STYLE_OPACITY_OPAQUE) {
		if (!TPageEditor_PrepareBlockContext(self, in_element_pix, in_box_type, block_pix, in_before_info, zindex, ztype, opacity))
 			return slim_false;
	}
	anon_inline_pix = TPageEditor_AddInline(self, slim_pix_nil, slim_pix_nil);
	if (anon_inline_pix == slim_pix_nil)
		return slim_false;
	TPageEditor_BindElementAndBlock(self, in_element_pix, SLIM_EDITOR_BIND_SCROLL, block_pix, anon_inline_pix);

	scroll_pix = TPageEditor_AppendScrollX(self, in_element_pix, block_pix, SLIM_EDITOR_BIND_SCROLL);
	if (scroll_pix == slim_pix_nil)
		return slim_false;

	if (!TPageEditor_PrepareBlockBlinker(self, in_element_pix))
		return slim_false;
	return slim_true;
}

slim_bool
TPageEditor_AppendFloatScroll(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
		slim_pix in_element_pix, slim_int in_box_type)
{
	slim_pix block_pix, scroll_pix;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	block_pix = TPageEditor_AppendFloatX(self, in_parent_element_pix, in_before_info, in_element_pix,
		in_box_type, SLIM_EDITOR_BIND_FLOATSCROLL);
	if (block_pix == slim_pix_nil)
		return slim_false;

	scroll_pix = TPageEditor_AppendScrollX(self, in_element_pix, block_pix, SLIM_EDITOR_BIND_FLOATSCROLL);
	if (scroll_pix == slim_pix_nil)
		return slim_false;

	if (!TPageEditor_PrepareBlockBlinker(self, in_element_pix))
		return slim_false;
	return slim_true;
}

slim_bool
TPageEditor_AppendAbsoluteScroll(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
		slim_pix in_element_pix, slim_int in_box_type)
{
	slim_pix block_pix, scroll_pix;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	block_pix = TPageEditor_AppendAbsoluteX(self, in_parent_element_pix, in_before_info, in_element_pix,
		in_box_type, SLIM_EDITOR_BIND_ABSOLUTESCROLL);
	if (block_pix == slim_pix_nil)
		return slim_false;

	scroll_pix = TPageEditor_AppendScrollX(self, in_element_pix, block_pix, SLIM_EDITOR_BIND_ABSOLUTESCROLL);
	if (scroll_pix == slim_pix_nil)
		return slim_false;

	if (!TPageEditor_PrepareBlockBlinker(self, in_element_pix))
		return slim_false;
	return slim_true;
}

slim_bool
TPageEditor_AppendInlineScroll(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
							   slim_pix in_element_pix, slim_int in_box_type)
{
	slim_pix block_pix, scroll_pix;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	block_pix = TPageEditor_AppendInlineBlockX(self, in_parent_element_pix, in_before_info,
		in_element_pix, in_box_type, SLIM_EDITOR_BIND_INLINESCROLL);
	if (block_pix == slim_pix_nil)
		return slim_false;

	scroll_pix = TPageEditor_AppendScrollX(self, in_element_pix, block_pix, SLIM_EDITOR_BIND_INLINESCROLL);
	if (scroll_pix == slim_pix_nil)
		return slim_false;

	if (!TPageEditor_Compute0InlineBlockInlineStyle(self, in_element_pix))
		return slim_false;
	if (!TPageEditor_PrepareBlockBlinker(self, in_element_pix))
		return slim_false;
	return slim_true;
}

slim_bool
TPageEditor_AppendElementBox(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
							 slim_pix in_outline_pix, slim_pix in_element_pix, TEditorAttrInfo *in_attr_info,
							 slim_bool in_ignore_overflow)
{
	TPageTBodyAttr trowgroup_info;
	slim_int box_type;

	box_type = TPageEditor_DetermineBoxType(self, in_element_pix);
	if (in_ignore_overflow) {
		box_type &= ~SLIM_EDITOR_BOX_OVERFLOWMASK;
		box_type |= SLIM_EDITOR_BOX_OVERFLOW_VISIBLE;
	} else if (in_outline_pix == slim_pix_nil &&
		(box_type & SLIM_EDITOR_BOX_OVERFLOWMASK) == SLIM_EDITOR_BOX_OVERFLOW_MARQUEE) {
		box_type &= ~SLIM_EDITOR_BOX_OVERFLOWMASK;
		box_type |= SLIM_EDITOR_BOX_OVERFLOW_SCROLL;
	}
	switch (box_type) {
	case SLIM_EDITOR_BOX_BLOCK:
	case SLIM_EDITOR_BOX_BLOCK_RELATIVE:
		if (!TPageEditor_AppendBlock(self, in_parent_element_pix, in_before_info, in_element_pix, box_type))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_INLINE:
	case SLIM_EDITOR_BOX_INLINE_RELATIVE:
		if (!TPageEditor_AppendInline(self, in_parent_element_pix, in_before_info, in_element_pix, box_type))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_BLOCK_LFLOAT:
	case SLIM_EDITOR_BOX_BLOCK_RFLOAT:
	case SLIM_EDITOR_BOX_BLOCK_LFLOAT_RELATIVE:
	case SLIM_EDITOR_BOX_BLOCK_RFLOAT_RELATIVE:
		if (!TPageEditor_AppendFloat(self, in_parent_element_pix, in_before_info, in_element_pix, box_type))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_BLOCK_ABSOLUTE:
	case SLIM_EDITOR_BOX_BLOCK_FIXED:
		if (!TPageEditor_AppendAbsolute(self, in_parent_element_pix, in_before_info, in_element_pix, box_type))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_NONE:
		break;
	case SLIM_EDITOR_BOX_LISTITEM:
	case SLIM_EDITOR_BOX_LISTITEM_RELATIVE:
		if (!TPageEditor_AppendBlock(self, in_parent_element_pix, in_before_info, in_element_pix, box_type))
			return slim_false;
		if (!TPageEditor_AppendMarker(self, in_parent_element_pix, in_element_pix, (in_attr_info && in_attr_info->fMarker) ? in_attr_info->fMarker->fValue : 1))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_LISTITEM_LFLOAT:
	case SLIM_EDITOR_BOX_LISTITEM_RFLOAT:
	case SLIM_EDITOR_BOX_LISTITEM_LFLOAT_RELATIVE:
	case SLIM_EDITOR_BOX_LISTITEM_RFLOAT_RELATIVE:
		if (!TPageEditor_AppendFloat(self, in_parent_element_pix, in_before_info, in_element_pix, box_type))
			return slim_false;
		if (!TPageEditor_AppendMarker(self, in_parent_element_pix, in_element_pix,  (in_attr_info && in_attr_info->fMarker) ? in_attr_info->fMarker->fValue : 1))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_LISTITEM_ABSOLUTE:
	case SLIM_EDITOR_BOX_LISTITEM_FIXED:
		if (!TPageEditor_AppendAbsolute(self, in_parent_element_pix, in_before_info, in_element_pix, box_type))
			return slim_false;
		if (!TPageEditor_AppendMarker(self, in_parent_element_pix, in_element_pix,  (in_attr_info && in_attr_info->fMarker) ? in_attr_info->fMarker->fValue : 1))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_INLINEBLOCK:
	case SLIM_EDITOR_BOX_INLINEBLOCK_RELATIVE:
		if (!TPageEditor_AppendInlineBlock(self, in_parent_element_pix, in_before_info, in_element_pix, box_type))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_TABLE:
	case SLIM_EDITOR_BOX_TABLE_RELATIVE:
		if (!TPageEditor_AppendTable(self, in_parent_element_pix, in_before_info, in_element_pix, box_type, in_attr_info ? in_attr_info->fTable : slim_nil))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_INLINETABLE:
	case SLIM_EDITOR_BOX_INLINETABLE_RELATIVE:
		if (!TPageEditor_AppendInlineTable(self, in_parent_element_pix, in_before_info, in_element_pix, box_type, in_attr_info ? in_attr_info->fTable : slim_nil))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_TABLE_LFLOAT:
	case SLIM_EDITOR_BOX_TABLE_RFLOAT:
	case SLIM_EDITOR_BOX_TABLE_LFLOAT_RELATIVE:
	case SLIM_EDITOR_BOX_TABLE_RFLOAT_RELATIVE:
		if (!TPageEditor_AppendFloatTable(self, in_parent_element_pix, in_before_info, in_element_pix, box_type, in_attr_info ? in_attr_info->fTable : slim_nil))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_TABLE_ABSOLUTE:
	case SLIM_EDITOR_BOX_TABLE_FIXED:
		if (!TPageEditor_AppendAbsoluteTable(self, in_parent_element_pix, in_before_info, in_element_pix, box_type, in_attr_info ? in_attr_info->fTable : slim_nil)) 
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_TCELL:
	case SLIM_EDITOR_BOX_TCELL_RELATIVE:
		if (!TPageEditor_AppendTCell(self, in_parent_element_pix, in_before_info, in_element_pix, box_type, in_attr_info ? in_attr_info->fTableCell : slim_nil))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_TCAPTION:
		if (!TPageEditor_AppendTCaption(self, in_parent_element_pix, in_before_info, in_element_pix, in_attr_info ? in_attr_info->fTableCaption : slim_nil))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_THEAD:
	case SLIM_EDITOR_BOX_TFOOT:
	case SLIM_EDITOR_BOX_TBODY:
		if (!TPageEditor_AppendTBody(self, in_parent_element_pix, in_before_info, in_element_pix, box_type, &trowgroup_info))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_TROW:
		if (!TPageEditor_AppendTRow(self, in_parent_element_pix, in_before_info, in_element_pix, in_attr_info ? in_attr_info->fTableRow : slim_nil))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_TCOLGROUP:
		if (!TPageEditor_AppendTColGroup(self, in_parent_element_pix, in_before_info, in_element_pix, in_attr_info ? in_attr_info->fTableColGroup : slim_nil))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_TCOL:
		if (!TPageEditor_AppendTCol(self, in_parent_element_pix, in_before_info, in_element_pix, in_attr_info ? in_attr_info->fTableCol : slim_nil))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_MARQUEE:
	case SLIM_EDITOR_BOX_MARQUEE_RELATIVE:
		if (!TPageEditor_AppendMarquee(self, in_parent_element_pix, in_before_info, in_element_pix, in_outline_pix, box_type))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_MARQUEE_LFLOAT:
	case SLIM_EDITOR_BOX_MARQUEE_LFLOAT_RELATIVE:
	case SLIM_EDITOR_BOX_MARQUEE_RFLOAT:
	case SLIM_EDITOR_BOX_MARQUEE_RFLOAT_RELATIVE:
		if (!TPageEditor_AppendFloatMarquee(self, in_parent_element_pix, in_before_info, in_element_pix, in_outline_pix, box_type))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_MARQUEE_ABSOLUTE:
	case SLIM_EDITOR_BOX_MARQUEE_FIXED:
		if (!TPageEditor_AppendAbsoluteMarquee(self, in_parent_element_pix, in_before_info, in_element_pix, in_outline_pix, box_type))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_INLINEMARQUEE:
	case SLIM_EDITOR_BOX_INLINEMARQUEE_RELATIVE:
		if (!TPageEditor_AppendInlineMarquee(self, in_parent_element_pix, in_before_info, in_element_pix, in_outline_pix, box_type))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_LISTITEM_MARQUEE:
	case SLIM_EDITOR_BOX_LISTITEM_MARQUEE_RELATIVE:
		if (!TPageEditor_AppendMarquee(self, in_parent_element_pix, in_before_info, in_element_pix, in_outline_pix, box_type))
			return slim_false;
		if (!TPageEditor_AppendMarker(self, in_parent_element_pix, in_element_pix, (in_attr_info && in_attr_info->fMarker) ? in_attr_info->fMarker->fValue : 1))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_LISTITEM_MARQUEE_LFLOAT:
	case SLIM_EDITOR_BOX_LISTITEM_MARQUEE_RFLOAT:
	case SLIM_EDITOR_BOX_LISTITEM_MARQUEE_LFLOAT_RELATIVE:
	case SLIM_EDITOR_BOX_LISTITEM_MARQUEE_RFLOAT_RELATIVE:
		if (!TPageEditor_AppendFloatMarquee(self, in_parent_element_pix, in_before_info, in_element_pix, in_outline_pix, box_type))
			return slim_false;
		if (!TPageEditor_AppendMarker(self, in_parent_element_pix, in_element_pix, (in_attr_info && in_attr_info->fMarker) ? in_attr_info->fMarker->fValue : 1))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_LISTITEM_MARQUEE_ABSOLUTE:
	case SLIM_EDITOR_BOX_LISTITEM_MARQUEE_FIXED:
		if (!TPageEditor_AppendAbsoluteMarquee(self, in_parent_element_pix, in_before_info, in_element_pix, in_outline_pix, box_type))
			return slim_false;
		if (!TPageEditor_AppendMarker(self, in_parent_element_pix, in_element_pix, (in_attr_info && in_attr_info->fMarker) ? in_attr_info->fMarker->fValue : 1))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_SCROLL:
	case SLIM_EDITOR_BOX_SCROLL_RELATIVE:
		if (!TPageEditor_AppendScroll(self, in_parent_element_pix, in_before_info, in_element_pix, box_type))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_SCROLL_LFLOAT:
	case SLIM_EDITOR_BOX_SCROLL_RFLOAT:
	case SLIM_EDITOR_BOX_SCROLL_LFLOAT_RELATIVE:
	case SLIM_EDITOR_BOX_SCROLL_RFLOAT_RELATIVE:
		if (!TPageEditor_AppendFloatScroll(self, in_parent_element_pix, in_before_info, in_element_pix, box_type))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_SCROLL_ABSOLUTE:
	case SLIM_EDITOR_BOX_SCROLL_FIXED:
		if (!TPageEditor_AppendAbsoluteScroll(self, in_parent_element_pix, in_before_info, in_element_pix, box_type))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_INLINESCROLL:
	case SLIM_EDITOR_BOX_INLINESCROLL_RELATIVE:
		if (!TPageEditor_AppendInlineScroll(self, in_parent_element_pix, in_before_info, in_element_pix, box_type))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_LISTITEM_SCROLL:
	case SLIM_EDITOR_BOX_LISTITEM_SCROLL_RELATIVE:
		if (!TPageEditor_AppendScroll(self, in_parent_element_pix, in_before_info, in_element_pix, box_type))
			return slim_false;
		if (!TPageEditor_AppendMarker(self, in_parent_element_pix, in_element_pix, (in_attr_info && in_attr_info->fMarker) ? in_attr_info->fMarker->fValue : 1))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_LISTITEM_SCROLL_LFLOAT:
	case SLIM_EDITOR_BOX_LISTITEM_SCROLL_RFLOAT:
	case SLIM_EDITOR_BOX_LISTITEM_SCROLL_LFLOAT_RELATIVE:
	case SLIM_EDITOR_BOX_LISTITEM_SCROLL_RFLOAT_RELATIVE:
		if (!TPageEditor_AppendFloatScroll(self, in_parent_element_pix, in_before_info, in_element_pix, box_type))
			return slim_false;
		if (!TPageEditor_AppendMarker(self, in_parent_element_pix, in_element_pix, (in_attr_info && in_attr_info->fMarker) ? in_attr_info->fMarker->fValue : 1))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_LISTITEM_SCROLL_ABSOLUTE:
	case SLIM_EDITOR_BOX_LISTITEM_SCROLL_FIXED:
		if (!TPageEditor_AppendAbsoluteScroll(self, in_parent_element_pix, in_before_info, in_element_pix, box_type))
			return slim_false;
		if (!TPageEditor_AppendMarker(self, in_parent_element_pix, in_element_pix, (in_attr_info && in_attr_info->fMarker) ? in_attr_info->fMarker->fValue : 1))
			return slim_false;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return slim_true;
}

static slim_bool
TPageEditor_AppendElementX(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_outline_pix,
		TElementStyle *in_style, TEditorAttrInfo *in_attr_info, slim_pix *inout_element_pix)
{
	if (!TPageEditor_AddElement(self, in_parent_element_pix, in_before_info->fElementPix, in_style, slim_nil, slim_false, inout_element_pix))
		return slim_false;

#ifdef SLIM_CONFIG_DEBUG
	{
		TEditorItem_Element *elem;
		elem = TPageEditor_LocateItem(self, *inout_element_pix);
		elem->fDebugOutlinePix = in_outline_pix;
		TPageEditor_UnlocateItem(self, *inout_element_pix);
	}
#endif
	if (TPageEditor_ElementBoxPix(self, in_parent_element_pix) == slim_pix_nil) {
		/* means display property of parent is none */
		return slim_true;
	}

	if (!TPageEditor_ComputeCurrentStyle(self, *inout_element_pix))
		return slim_false;

	if (!TPageEditor_AppendElementBox(self, in_parent_element_pix, in_before_info,
		in_outline_pix, *inout_element_pix, in_attr_info, slim_false))
		return slim_false;

	return slim_true;
}

slim_bool
TPageEditor_AppendElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_outline_pix,
		TElementStyle *in_style, slim_pix *inout_element_pix)
{
	return TPageEditor_AppendElementX(self, in_parent_element_pix, in_before_info, in_outline_pix, in_style, slim_nil, inout_element_pix);
}

slim_bool
TPageEditor_AppendPseudoElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_outline_pix,
		TElementStyle *in_style, slim_int in_pseudo_id, slim_pix *inout_element_pix)
{
	if (!TPageEditor_AddPseudoElement(self, in_parent_element_pix, in_before_info->fElementPix,
		in_style, slim_nil, in_pseudo_id, inout_element_pix))
		return slim_false;
#ifdef SLIM_CONFIG_DEBUG
	{
		TEditorItem_Element *elem;
		elem = TPageEditor_LocateItem(self, *inout_element_pix);
		elem->fDebugOutlinePix = in_outline_pix;
		TPageEditor_UnlocateItem(self, *inout_element_pix);
	}
#endif
	if (TPageEditor_ElementBoxPix(self, in_parent_element_pix) == slim_pix_nil){
		/* means display property of parent is none */
		return slim_true;
	}

	if (!TPageEditor_ComputeCurrentStyle(self, *inout_element_pix))
		return slim_false;

	if (!TPageEditor_AppendElementBox(self, in_parent_element_pix, in_before_info,
		in_outline_pix, *inout_element_pix, slim_nil, slim_false))
		return slim_false;

	return slim_true;
}

slim_bool
TPageEditor_AppendCloseElement(TPageEditor *self, TEditorBeforeThis *in_before_info, slim_pix in_element_pix)
{
	slim_pix para_pix, box_pix, close_inline_pix, next_paraitem_pix;
	slim_int bind_type;
	TEditorItem_Paragraph *para;

	box_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	if (box_pix == slim_pix_nil)
		return slim_true;
	switch (TPageEditor_ItemTypeID(self, box_pix)){
	case SLIM_EDITOR_TYPEID_INLINE:
		/* Ugh!: Ok? */
		if (!TPageEditor_PrepareAppendInline(self, TPageEditor_ParentItem(self, in_element_pix), in_before_info,
			&para_pix, slim_nil, slim_nil, &next_paraitem_pix))
			return slim_false;

		/* Note: possibility of memory optimization when dynamic feature (including :hover) is not supported */
		/* e.g.: if (style_ex->fBorderWidth[SLIM_STYLE_RIGHT] != 0) ... */
		close_inline_pix = TPageEditor_AddCloseInline(self, para_pix, next_paraitem_pix, box_pix);
		if (close_inline_pix == slim_pix_nil){
			return slim_false;
		}
		break;
	case SLIM_EDITOR_TYPEID_BLOCK:
		bind_type = TPageEditor_ElementBindType(self, in_element_pix);
		switch(bind_type) {
		case SLIM_EDITOR_BIND_MARQUEE:
		case SLIM_EDITOR_BIND_FLOATMARQUEE:
		case SLIM_EDITOR_BIND_ABSOLUTEMARQUEE:
		case SLIM_EDITOR_BIND_INLINEMARQUEE:
			TPageEditor_AppendCloseMarquee(self, in_element_pix);
			break;
		}
		/* through */
	default:
		para_pix = TPageEditor_LastChild(self, box_pix);
		if (para_pix != slim_pix_nil && TPageEditor_ItemTypeID(self, para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH){
			para = TPageEditor_LocateItem(self, para_pix);
			SLIM_ASSERT(!(para->fParaFlag & SLIM_EDITOR_PARA_CLOSED));
			para->fParaFlag |= SLIM_EDITOR_PARA_CLOSED;
			TPageEditor_UnlocateItem(self, para_pix);
		}
		break;
	}

	return slim_true;
}

void
TPageEditor_DetermineCloseInlinePosition(TPageEditor *self, slim_pix in_pix)
{
	slim_pix inline_pix;
	TEditorItem_CloseInline *close_inline;
	TEditorStyle_InlineEx *style_ex;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_CLOSEINLINE);
	close_inline = TPageEditor_LocateItem(self, in_pix);
	inline_pix = close_inline->fInline;
	style_ex = TPageEditor_LocateInlineStyleEx(self, inline_pix);
	close_inline->fRect.fWidth =
		style_ex->fMargin[SLIM_STYLE_RIGHT] +
		style_ex->fBorderWidth[SLIM_STYLE_RIGHT] +
		style_ex->fPadding[SLIM_STYLE_RIGHT];
	close_inline->fRect.fHeight =
		style_ex->fBorderWidth[SLIM_STYLE_TOP] + style_ex->fPadding[SLIM_STYLE_TOP] +
		style_ex->fPadding[SLIM_STYLE_BOTTOM] + style_ex->fBorderWidth[SLIM_STYLE_BOTTOM];
	if (style_ex->fBorderWidth[SLIM_STYLE_RIGHT] > 0 || style_ex->fPadding[SLIM_STYLE_RIGHT] > 0
		|| close_inline->fRect.fHeight > 0 || TPageEditor_FullStandardsMode(self)) {
		close_inline->fRect.fHeight += style_ex->fAscent + style_ex->fDescent;
	}
	TPageEditor_UnlocateInlineStyleEx(self, inline_pix);
	TPageEditor_UnlocateItem(self, in_pix);
}

slim_bool
TPageEditor_AppendLineBreakElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
								   TElementStyle *in_style, slim_pix *inout_element_pix)
{
	slim_pix element_pix, para_pix, inline_pix, pix, next_paraitem_pix;
	TEditorItem_Element *element;
	slim_int box_type;

	if (!TPageEditor_AddElement(self, in_parent_element_pix, in_before_info->fElementPix, in_style, slim_nil, slim_false, inout_element_pix))
		return slim_false;
	element_pix = *inout_element_pix;
	if (TPageEditor_ElementBoxPix(self, in_parent_element_pix) == slim_pix_nil) {
		/* means display property of parent is none */
		return slim_true;
	}
	if (!TPageEditor_ComputeCurrentStyle(self, element_pix))
		return slim_false;

	box_type = TPageEditor_DetermineBoxType(self, element_pix);
	switch (box_type){
	case SLIM_EDITOR_BOX_NONE:
		return slim_true;
	}
	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix))
		return slim_true;
	if (!TPageEditor_PrepareAppendInline(self, in_parent_element_pix, in_before_info, &para_pix, &inline_pix, slim_nil, &next_paraitem_pix))
		return slim_false;
	pix = TPageEditor_AddLineBreak(self, para_pix, next_paraitem_pix, inline_pix, SLIM_STYLE_ENUM_NONE);
	if (pix == slim_pix_nil)
		return slim_false;

	element = TPageEditor_LocateItem(self, element_pix);
	element->fBindType = SLIM_EDITOR_BIND_LINEBREAK;
	element->fBox = pix;
	TPageEditor_UnlocateItem(self, element_pix);

	if (!TPageEditor_Compute0LineBreakStyle(self, element_pix))
		return slim_false;

	return slim_true;
}

slim_bool
TPageEditor_AppendListItemElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
	slim_pix in_outline_pix, TElementStyle *in_style, slim_int in_value, slim_pix *inout_element_pix)
{
	TEditorAttrInfo attr_info;
	TEditorItem_Marker marker;

	attr_info.fMarker = &marker;
	marker.fValue = in_value;
	attr_info.fTable = slim_nil;
	attr_info.fTableGroup = slim_nil;
	attr_info.fTableRow = slim_nil;
	attr_info.fTableCell = slim_nil;
	attr_info.fTableCaption = slim_nil;
	attr_info.fTableColGroup = slim_nil;
	attr_info.fTableCol = slim_nil;
	return TPageEditor_AppendElementX(self, in_parent_element_pix, in_before_info, in_outline_pix, in_style, &attr_info, inout_element_pix);
}

slim_bool
TPageEditor_AppendImageElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
							   TElementStyle *in_style, slim_pix in_page_image_pix, slim_pix *inout_element_pix)
{
	TPageImage *page_image;
	slim_pix element_pix;
	slim_int box_type;

	if (!TPageEditor_AddElement(self, in_parent_element_pix, in_before_info->fElementPix, in_style, slim_nil, slim_true, inout_element_pix))
		return slim_false;
	element_pix = *inout_element_pix;
	if (TPageEditor_ElementBoxPix(self, in_parent_element_pix) == slim_pix_nil){
		/* means display property of parent is none */
		page_image = TPageDepot_LocateItem(TPageEditor_PageDepot(self), in_page_image_pix);
		page_image->fImageElement = element_pix;
		TPageDepot_UnlocateItem(TPageEditor_PageDepot(self), in_page_image_pix);
		return slim_true;
	}

	if (!TPageEditor_ComputeCurrentStyle(self, element_pix))
		return slim_false;

	box_type = TPageEditor_DetermineBoxType(self, element_pix);
	switch (box_type) {
	case SLIM_EDITOR_BOX_INLINE:
	case SLIM_EDITOR_BOX_INLINE_RELATIVE:
		if (!TPageEditor_AppendImage(self, in_parent_element_pix, in_before_info,
					element_pix, in_page_image_pix, box_type))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_BLOCK_LFLOAT:
	case SLIM_EDITOR_BOX_BLOCK_RFLOAT:
	case SLIM_EDITOR_BOX_BLOCK_LFLOAT_RELATIVE:
	case SLIM_EDITOR_BOX_BLOCK_RFLOAT_RELATIVE:
	case SLIM_EDITOR_BOX_LISTITEM_LFLOAT:
	case SLIM_EDITOR_BOX_LISTITEM_RFLOAT:
	case SLIM_EDITOR_BOX_LISTITEM_LFLOAT_RELATIVE:
	case SLIM_EDITOR_BOX_LISTITEM_RFLOAT_RELATIVE:
		if (!TPageEditor_AppendBlockImage(self, in_parent_element_pix, in_before_info, element_pix, in_page_image_pix,
										  box_type, SLIM_EDITOR_BIND_FLOATIMAGE))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_BLOCK_ABSOLUTE:
	case SLIM_EDITOR_BOX_BLOCK_FIXED:
	case SLIM_EDITOR_BOX_LISTITEM_ABSOLUTE:
	case SLIM_EDITOR_BOX_LISTITEM_FIXED:
		if (!TPageEditor_AppendBlockImage(self, in_parent_element_pix, in_before_info, element_pix, in_page_image_pix,
										  box_type, SLIM_EDITOR_BIND_ABSOLUTEIMAGE))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_BLOCK:
	case SLIM_EDITOR_BOX_BLOCK_RELATIVE:
	case SLIM_EDITOR_BOX_LISTITEM:
	case SLIM_EDITOR_BOX_LISTITEM_RELATIVE:
		if (!TPageEditor_AppendBlockImage(self, in_parent_element_pix, in_before_info, element_pix, in_page_image_pix,
										  box_type, SLIM_EDITOR_BIND_BLOCKIMAGE))
			return slim_false;
		break;
	case SLIM_EDITOR_BOX_NONE:
		page_image = TPageDepot_LocateItem(TPageEditor_PageDepot(self), in_page_image_pix);
		page_image->fImageElement = element_pix;
		TPageDepot_UnlocateItem(TPageEditor_PageDepot(self), in_page_image_pix);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return slim_true;
}

#ifdef SLIM_CONFIG_USE_CANVAS
slim_bool
TPageEditor_AppendCanvas(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
		slim_pix in_element_pix, slim_pix in_page_canvas_pix, slim_int in_box_type)
{
	slim_pix inline_pix, para_pix, canvas_pix, parent_inline_pix, next_inline_pix, next_paraitem_pix;
	TEditorItem_Inline *inline_item;
	slim_int zindex, ztype;
	slim_bool relative;
	slim_decimal_fixed_point opacity;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix)) {
		return slim_true;
	}
	if (!TPageEditor_PrepareAppendInline(self, in_parent_element_pix, in_before_info, &para_pix, &parent_inline_pix, &next_inline_pix, &next_paraitem_pix)) {
		return slim_false;
	}
	relative = ((in_box_type & SLIM_EDITOR_BOX_POSITIONMASK) == SLIM_EDITOR_BOX_POSITION_RELATIVE);
	if (relative) {
		inline_pix = TPageEditor_AddRelativeInline(self, parent_inline_pix, next_inline_pix);
	} else {
		inline_pix = TPageEditor_AddInline(self, parent_inline_pix, next_inline_pix);
	}
	if (inline_pix == slim_pix_nil) {
		return slim_false;
	}
	TPageEditor_BindElementAndInline(self, in_element_pix, SLIM_EDITOR_BIND_CANVAS, inline_pix);

	canvas_pix = TPageEditor_AddCanvas(self, para_pix, next_paraitem_pix, inline_pix, in_page_canvas_pix);
	if (canvas_pix == slim_pix_nil) {
		return slim_false;
	}
	inline_item = TPageEditor_LocateItem(self, inline_pix);
	inline_item->fParagraphItem = canvas_pix;
	TPageEditor_UnlocateItem(self, inline_pix);

	/* the code below should be after fParagraphItem is initialized */
	TPageEditor_ElementContextInfo(self, in_element_pix, in_box_type, &zindex, &ztype, &opacity);
	if (relative || opacity != SLIM_STYLE_OPACITY_OPAQUE) {
		if (!TPageEditor_PrepareInlineContext(self, in_element_pix, para_pix, inline_pix, in_before_info, zindex, ztype, opacity)) {
			return slim_false;
		}
	}

	if (!TPageEditor_Compute0CanvasInlineStyle(self, in_element_pix)) {
		return slim_false;
	}

	return slim_true;
}

slim_bool
TPageEditor_AppendBlockCanvas(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_element_pix,
	slim_pix in_page_canvas_pix, slim_int in_box_type, slim_int in_bind_type)
{
	slim_pix block_pix, para_pix, parent_inline_pix, inline_pix, canvas_pix;
	TEditorItem_Inline *inline_item;
	TEditorItem_Block *block;
	TEditorItem_Paragraph *para;
	TEditorBeforeThis before_info;

	if (TPageEditor_CheckInTableElement(self, in_parent_element_pix)) {
		return slim_true;
	}
	switch (in_bind_type) {
	case SLIM_EDITOR_BIND_FLOATCANVAS:
		block_pix = TPageEditor_AppendFloatX(self, in_parent_element_pix, in_before_info, in_element_pix,
						in_box_type, in_bind_type);
		break;
	case SLIM_EDITOR_BIND_ABSOLUTECANVAS:
		block_pix = TPageEditor_AppendAbsoluteX(self, in_parent_element_pix, in_before_info, in_element_pix,
						in_box_type, in_bind_type);
		break;
	case SLIM_EDITOR_BIND_BLOCKCANVAS:
	default:
		block_pix = TPageEditor_AppendBlockX(self, in_parent_element_pix, in_before_info, in_element_pix,
						in_box_type, in_bind_type);
		break;
	}
	if (block_pix == slim_pix_nil) {
		return slim_false;
	}

	if ((in_box_type & SLIM_EDITOR_BOX_DISPLAYMASK) == SLIM_EDITOR_BOX_DISPLAY_LISTITEM) {
		/* replaced element does not have a marker */
		block = TPageEditor_LocateItem(self, block_pix);
		block->fBlockFlag |= SLIM_EDITOR_BLOCK_LISTITEM;
		TPageEditor_UnlocateItem(self, block_pix);
	}

	TEditorBeforeThis_Initialize(&before_info);
	if (!TPageEditor_PrepareAppendInline(self, in_element_pix, &before_info, &para_pix, &parent_inline_pix, slim_nil, slim_nil)) {
		return slim_false;
	}
	inline_pix = TPageEditor_AddInline(self, parent_inline_pix, slim_pix_nil);
	if (inline_pix == slim_pix_nil) {
		return slim_false;
	}
	TPageEditor_BindElementAndInline(self, in_element_pix, in_bind_type, inline_pix);

	canvas_pix = TPageEditor_AddCanvas(self, para_pix, slim_pix_nil, inline_pix, in_page_canvas_pix);
	if (canvas_pix == slim_pix_nil) {
		return slim_false;
	}
	inline_item = TPageEditor_LocateItem(self, inline_pix);
	inline_item->fParagraphItem = canvas_pix;
	TPageEditor_UnlocateItem(self, inline_pix);

	para = TPageEditor_LocateItem(self, para_pix);
	para->fParaFlag |= SLIM_EDITOR_PARA_CLOSED;
	TPageEditor_UnlocateItem(self, para_pix);

	if (!TPageEditor_Compute0ReplacedBlockStyle(self, in_element_pix)) {
		return slim_false;
	}
	if (!TPageEditor_Compute0CanvasInlineStyle(self, in_element_pix)) {
		return slim_false;
	}
	TPageEditor_DetermineRootBlockPosition(self, block_pix);

	return slim_true;
}

slim_bool
TPageEditor_AppendCanvasElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
							   TElementStyle *in_style, slim_pix in_page_canvas_pix, slim_pix *inout_element_pix)
{
	slim_pix element_pix;
	slim_int box_type;

	if (!TPageEditor_AddElement(self, in_parent_element_pix, in_before_info->fElementPix, in_style, slim_nil, slim_true, inout_element_pix)) {
		return slim_false;
	}
	element_pix = *inout_element_pix;
	if (TPageEditor_ElementBoxPix(self, in_parent_element_pix) == slim_pix_nil) {
		/* means display property of parent is none */
		return slim_true;
	}

	if (!TPageEditor_ComputeCurrentStyle(self, element_pix)) {
		return slim_false;
	}

	box_type = TPageEditor_DetermineBoxType(self, element_pix);
	switch (box_type) {
	case SLIM_EDITOR_BOX_INLINE:
	case SLIM_EDITOR_BOX_INLINE_RELATIVE:
		if (!TPageEditor_AppendCanvas(self, in_parent_element_pix, in_before_info, element_pix, in_page_canvas_pix, box_type)) {
			return slim_false;
		}
		break;
	case SLIM_EDITOR_BOX_BLOCK_LFLOAT:
	case SLIM_EDITOR_BOX_BLOCK_RFLOAT:
	case SLIM_EDITOR_BOX_BLOCK_LFLOAT_RELATIVE:
	case SLIM_EDITOR_BOX_BLOCK_RFLOAT_RELATIVE:
	case SLIM_EDITOR_BOX_LISTITEM_LFLOAT:
	case SLIM_EDITOR_BOX_LISTITEM_RFLOAT:
	case SLIM_EDITOR_BOX_LISTITEM_LFLOAT_RELATIVE:
	case SLIM_EDITOR_BOX_LISTITEM_RFLOAT_RELATIVE:
		if (!TPageEditor_AppendBlockCanvas(self, in_parent_element_pix, in_before_info, element_pix, in_page_canvas_pix,
										  box_type, SLIM_EDITOR_BIND_FLOATCANVAS)) {
			return slim_false;
		}
		break;
	case SLIM_EDITOR_BOX_BLOCK_ABSOLUTE:
	case SLIM_EDITOR_BOX_BLOCK_FIXED:
	case SLIM_EDITOR_BOX_LISTITEM_ABSOLUTE:
	case SLIM_EDITOR_BOX_LISTITEM_FIXED:
		if (!TPageEditor_AppendBlockCanvas(self, in_parent_element_pix, in_before_info, element_pix, in_page_canvas_pix,
										  box_type, SLIM_EDITOR_BIND_ABSOLUTECANVAS)) {
			return slim_false;
		}
		break;
	case SLIM_EDITOR_BOX_BLOCK:
	case SLIM_EDITOR_BOX_BLOCK_RELATIVE:
	case SLIM_EDITOR_BOX_LISTITEM:
	case SLIM_EDITOR_BOX_LISTITEM_RELATIVE:
		if (!TPageEditor_AppendBlockCanvas(self, in_parent_element_pix, in_before_info, element_pix, in_page_canvas_pix,
										  box_type, SLIM_EDITOR_BIND_BLOCKCANVAS)) {
			return slim_false;
		}
		break;
	case SLIM_EDITOR_BOX_NONE:
		/* no depot for canvas */
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return slim_true;
}
#endif /* SLIM_CONFIG_USE_CANVAS */

slim_bool
TPageEditor_AppendInlineBlockElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
									 slim_pix in_outline_pix, TElementStyle *in_style, slim_pix *inout_element_pix)
{
	slim_pix element_pix;

	if (!TPageEditor_AddElement(self, in_parent_element_pix, in_before_info->fElementPix, in_style, slim_nil, slim_false, inout_element_pix))
		return slim_false;
	element_pix = *inout_element_pix;
	if (TPageEditor_ElementBoxPix(self, in_parent_element_pix) == slim_pix_nil){
		/* means display property of parent is none */
		return slim_true;
	}

	if (!TPageEditor_ComputeCurrentStyle(self, element_pix))
		return slim_false;

	if (!TPageEditor_AppendInlineBlock(self, in_parent_element_pix, in_before_info, element_pix, SLIM_EDITOR_BOX_INLINEBLOCK))
		return slim_false;
	return slim_true;
}

slim_bool
TPageEditor_AppendInlineButtonElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
									  slim_pix in_outline_pix, TElementStyle *in_style, slim_pix *inout_element_pix)
{
	TEditorItem_Block *block;
	slim_pix block_pix;

	if (!TPageEditor_AppendElement(self, in_parent_element_pix, in_before_info,
		in_outline_pix, in_style, inout_element_pix))
		return slim_false;
	if (*inout_element_pix != slim_pix_nil) {
		block_pix = TPageEditor_ElementBoxPix(self, *inout_element_pix);
		if (block_pix != slim_pix_nil) {
			block = TPageEditor_LocateItem(self, block_pix);
			if (block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK) {
				if (block->fBlockType == SLIM_EDITOR_BOX_MCELL || block->fBlockType == SLIM_EDITOR_BOX_SCELL) {
					TPageEditor_UnlocateItem(self, block_pix);
					block_pix = TPageEditor_ParentItem(self, block_pix);
					block_pix = TPageEditor_ParentItem(self, block_pix);
					block_pix = TPageEditor_ParentItem(self, block_pix);
					block = TPageEditor_LocateItem(self, block_pix);
				}
				block->fBlockFlag |= SLIM_EDITOR_BLOCK_BUTTON;
			}
			TPageEditor_UnlocateItem(self, block_pix);
		}
	}
	return slim_true;
}

slim_bool
TPageEditor_AppendBlockElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
							   slim_pix in_outline_pix, TElementStyle *in_style, slim_pix *inout_element_pix)
{
	slim_pix element_pix;

	if (!TPageEditor_AddElement(self, in_parent_element_pix, in_before_info->fElementPix, in_style, slim_nil, slim_false, inout_element_pix))
		return slim_false;
	element_pix = *inout_element_pix;
	if (TPageEditor_ElementBoxPix(self, in_parent_element_pix) == slim_pix_nil){
		/* means display property of parent is none */
		return slim_true;
	}

	if (!TPageEditor_ComputeCurrentStyle(self, element_pix))
		return slim_false;

	if (!TPageEditor_AppendBlock(self, in_parent_element_pix, in_before_info, element_pix, SLIM_EDITOR_BOX_BLOCK))
		return slim_false;
	return slim_true;
}

slim_bool
TPageEditor_AppendStaticInlineElement(TPageEditor *self, slim_pix in_parent_element_pix,
		TEditorBeforeThis *in_before_info, slim_pix in_outline_pix, TElementStyle *in_style,
		slim_pix *inout_element_pix)
{
	slim_pix element_pix;

	if (!TPageEditor_AddElement(self, in_parent_element_pix, in_before_info->fElementPix, in_style, slim_nil, slim_false, inout_element_pix))
		return slim_false;
	element_pix = *inout_element_pix;
	if (TPageEditor_ElementBoxPix(self, in_parent_element_pix) == slim_pix_nil){
		/* means display property of parent is none */
		return slim_true;
	}

	if (!TPageEditor_ComputeCurrentStyle(self, element_pix))
		return slim_false;

	if (!TPageEditor_AppendInline(self, in_parent_element_pix, in_before_info, element_pix, SLIM_EDITOR_BOX_INLINE))
		return slim_false;
	return slim_true;
}

slim_bool
TPageEditor_AppendTableElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
							   TElementStyle *in_style, TPageTableAttr *in_info, slim_pix *inout_element_pix)
{
	TEditorAttrInfo attr_info;

	attr_info.fTable = in_info;
	attr_info.fTableGroup = slim_nil;
	attr_info.fTableRow = slim_nil;
	attr_info.fTableCell = slim_nil;
	attr_info.fTableCaption = slim_nil;
	attr_info.fTableColGroup = slim_nil;
	attr_info.fTableCol = slim_nil;
	attr_info.fMarker = slim_nil;
	return TPageEditor_AppendElementX(self, in_parent_element_pix, in_before_info, slim_pix_nil, in_style, &attr_info, inout_element_pix);
}

slim_bool
TPageEditor_AppendTCaptionElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
								  TElementStyle *in_style, TPageTCaptionAttr *in_info, slim_pix *inout_element_pix)
{
	TEditorAttrInfo attr_info;

	attr_info.fTableCaption = in_info;
	attr_info.fTable = slim_nil;
	attr_info.fTableGroup = slim_nil;
	attr_info.fTableRow = slim_nil;
	attr_info.fTableCell = slim_nil;
	attr_info.fTableColGroup = slim_nil;
	attr_info.fTableCol = slim_nil;
	attr_info.fMarker = slim_nil;
	return TPageEditor_AppendElementX(self, in_parent_element_pix, in_before_info, slim_pix_nil, in_style, &attr_info, inout_element_pix);
}

slim_bool
TPageEditor_AppendTBodyElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
							   TElementStyle *in_style, TPageTBodyAttr *in_info, slim_pix *inout_element_pix)
{
	TEditorAttrInfo attr_info;

	attr_info.fTableGroup = in_info;
	attr_info.fTable = slim_nil;
	attr_info.fTableRow = slim_nil;
	attr_info.fTableCell = slim_nil;
	attr_info.fTableCaption = slim_nil;
	attr_info.fTableColGroup = slim_nil;
	attr_info.fTableCol = slim_nil;
	attr_info.fMarker = slim_nil;
	return TPageEditor_AppendElementX(self, in_parent_element_pix, in_before_info, slim_pix_nil, in_style, &attr_info, inout_element_pix);
}

slim_bool
TPageEditor_AppendTRowElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
							  TElementStyle *in_style, TPageTRowAttr *in_info, slim_pix *inout_element_pix)
{
	TEditorAttrInfo attr_info;

	attr_info.fTableRow = in_info;
	attr_info.fTable = slim_nil;
	attr_info.fTableGroup = slim_nil;
	attr_info.fTableCell = slim_nil;
	attr_info.fTableCaption = slim_nil;
	attr_info.fTableColGroup = slim_nil;
	attr_info.fTableCol = slim_nil;
	attr_info.fMarker = slim_nil;
	return TPageEditor_AppendElementX(self, in_parent_element_pix, in_before_info, slim_pix_nil, in_style, &attr_info, inout_element_pix);
}

slim_bool
TPageEditor_AppendTCellElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_outline_pix,
							   TElementStyle *in_style, TPageTCellAttr *in_info, slim_pix *inout_element_pix)
{
	TEditorAttrInfo attr_info;

	attr_info.fTableCell = in_info;
	attr_info.fTable = slim_nil;
	attr_info.fTableGroup = slim_nil;
	attr_info.fTableRow = slim_nil;
	attr_info.fTableCaption = slim_nil;
	attr_info.fTableColGroup = slim_nil;
	attr_info.fTableCol = slim_nil;
	attr_info.fMarker = slim_nil;
	return TPageEditor_AppendElementX(self, in_parent_element_pix, in_before_info, in_outline_pix, in_style, &attr_info, inout_element_pix);
}

slim_bool
TPageEditor_AppendTColGroupElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
								   TElementStyle *in_style, TEditorItem_TColGroup *in_info, slim_pix *inout_element_pix)
{
	TEditorAttrInfo attr_info;

	attr_info.fTableColGroup = in_info;
	attr_info.fTable = slim_nil;
	attr_info.fTableGroup = slim_nil;
	attr_info.fTableRow = slim_nil;
	attr_info.fTableCell = slim_nil;
	attr_info.fTableCaption = slim_nil;
	attr_info.fTableCol = slim_nil;
	attr_info.fMarker = slim_nil;
	return TPageEditor_AppendElementX(self, in_parent_element_pix, in_before_info, slim_pix_nil, in_style, &attr_info, inout_element_pix);
}

slim_bool
TPageEditor_AppendTColElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
							  TElementStyle *in_style, TEditorItem_TCol *in_info, slim_pix *inout_element_pix)
{
	TEditorAttrInfo attr_info;

	attr_info.fTableCol = in_info;
	attr_info.fTable = slim_nil;
	attr_info.fTableGroup = slim_nil;
	attr_info.fTableRow = slim_nil;
	attr_info.fTableCell = slim_nil;
	attr_info.fTableCaption = slim_nil;
	attr_info.fTableColGroup = slim_nil;
	attr_info.fMarker = slim_nil;
	return TPageEditor_AppendElementX(self, in_parent_element_pix, in_before_info, slim_pix_nil, in_style, &attr_info, inout_element_pix);
}

slim_bool
TPageEditor_AppendMarqueeElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
								 slim_pix in_outline_pix, TElementStyle *in_style, slim_pix *inout_element_pix)
{
	TEditorItem_Block *block;
	TEditorItem_Marquee *marquee;
	slim_pix block_pix, marquee_pix;
	slim_bool ok;

	ok = TPageEditor_AppendElementX(self, in_parent_element_pix, in_before_info, in_outline_pix, in_style, slim_nil, inout_element_pix);
	if (!ok)
		return slim_false;

	block_pix = TPageEditor_ElementBoxPix(self, *inout_element_pix);
	if (block_pix == slim_pix_nil)
		return slim_true;
	block = TPageEditor_LocateItem(self, block_pix);
	if (block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK && block->fBlockType == SLIM_EDITOR_BOX_MCELL) {
		marquee_pix = TPageEditor_ParentItem(self, block_pix);
		marquee_pix = TPageEditor_ParentItem(self, marquee_pix);
		marquee = TPageEditor_LocateItem(self, marquee_pix);
		marquee->fScrollFlag |= SLIM_EDITOR_SCROLL_MARQUEE_ELEM;
		TPageEditor_UnlocateItem(self, marquee_pix);
	}
	TPageEditor_UnlocateItem(self, block_pix);
	return slim_true;
}

slim_bool
TPageEditor_AppendHRElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
							slim_pix in_outline_pix, TElementStyle *in_style, slim_pix *inout_element_pix)
{
	slim_pix element_pix, block_pix = slim_pix_nil;
	TEditorItem_Block *block;

	if (!TPageEditor_AddElement(self, in_parent_element_pix, in_before_info->fElementPix, in_style, slim_nil, slim_false, inout_element_pix))
		return slim_false;
	element_pix = *inout_element_pix;
	if (TPageEditor_ElementBoxPix(self, in_parent_element_pix) == slim_pix_nil){
		/* means display property of parent is none */
		return slim_true;
	}

	if (!TPageEditor_ComputeCurrentStyle(self, element_pix))
		return slim_false;

	if (!TPageEditor_AppendElementBox(self, in_parent_element_pix, in_before_info,
		in_outline_pix, element_pix, slim_nil, slim_false))
		return slim_false;

	block_pix = TPageEditor_ElementBoxPix(self, element_pix);
	if (block_pix == slim_pix_nil)
		return slim_true;
	block = TPageEditor_LocateItem(self, block_pix);
	if (block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK) {
		if (block->fBlockType == SLIM_EDITOR_BOX_MCELL || block->fBlockType == SLIM_EDITOR_BOX_SCELL) {
			TPageEditor_UnlocateItem(self, block_pix);
			block_pix = TPageEditor_ParentItem(self, block_pix);
			block_pix = TPageEditor_ParentItem(self, block_pix);
			block_pix = TPageEditor_ParentItem(self, block_pix);
			block = TPageEditor_LocateItem(self, block_pix);
		}
		block->fBlockFlag |= SLIM_EDITOR_BLOCK_HR;
		if (TPageEditor_ElementBindType(self, element_pix) == SLIM_EDITOR_BIND_BLOCK) {
			block->fBlockFlag |= SLIM_EDITOR_BLOCK_USEAVAILWIDTH;
		}
	}
	TPageEditor_UnlocateItem(self, block_pix);
	return slim_true;
}

slim_bool
TPageEditor_AppendHiddenElement(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info, slim_pix in_outline_pix,
								TElementStyle *in_style, slim_pix *inout_element_pix)
{
	slim_pix element_pix;

	if (!TPageEditor_AddElement(self, in_parent_element_pix, in_before_info->fElementPix, in_style, slim_nil, slim_true, inout_element_pix))
		return slim_false;
	element_pix = *inout_element_pix;
#ifdef SLIM_CONFIG_DEBUG
	{
		TEditorItem_Element *elem;
		elem = TPageEditor_LocateItem(self, element_pix);
		elem->fDebugOutlinePix = in_outline_pix;
		TPageEditor_UnlocateItem(self, element_pix);
	}
#endif
	if (TPageEditor_ElementBoxPix(self, in_parent_element_pix) == slim_pix_nil) {
		/* means display property of parent is none */
		return slim_true;
	}
	if (!TPageEditor_ComputeCurrentStyle(self, element_pix))
		return slim_false;
	return slim_true;
}
