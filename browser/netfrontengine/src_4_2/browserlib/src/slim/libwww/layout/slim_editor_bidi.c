/*
	slim_editor_bidi.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_BIDI

typedef struct TEditorBiDiItemInfo_ TEditorBiDiItemInfo;
struct TEditorBiDiItemInfo_ {
	slim_int fFlag;
	slim_pix fLineItemPix;
	/*
	 * Ugh!: We use union in order to reduce working memory, but it's dangerous...
	 * Ugh!: We should not use union.
	 */
	union {
		slim_int CharOffset;
		TEditorBiDiItemInfo *NestedOpenInlineItemInfo;
	} u;
};

enum {
	SLIM_EDITOR_BIDIITEM_REORDERED = 0x00000001,	/**< denotes that an item has been reordered. */
	SLIM_EDITOR_BIDIITEM_EMPTY     = 0x00000002		/**< denotes that rectangle of an item is empty. */
};

struct TEditorBiDiInfo_ {
	slim_int fTypeFlag;
	slim_int fBaseLevel;
	TBiDiLine fBiDiLine;
	TEditorBiDiItemInfo *fItemInfo;
};
typedef struct TEditorBiDiInfo_ TEditorBiDiInfo;

static slim_int
TEditorBiDiInfo_Initialize(TEditorBiDiInfo *self, TWordWrapState *in_state,
						   slim_pix in_next_line_start_pix, slim_int in_chars)
{
	slim_bool eop;
	slim_int result;

	self->fTypeFlag = SLIM_FLAG_NONE;

	if (in_state->fDirection == SLIM_STYLE_ENUM_RTL) {
		self->fBaseLevel = 1;
	} else {
		self->fBaseLevel = 0;
	}

	if (in_state->fBreakAtParaSeparator || in_next_line_start_pix == slim_pix_nil) {
		eop = slim_true;
	} else {
		eop = slim_false;
	}
	result = TBiDiLine_InitializeX(&self->fBiDiLine, in_state->fCharSet, in_chars, eop);
	if (result != SLIM_E_OK) {
		return result;
	}

	self->fItemInfo = slim_memory_alloc(sizeof(TEditorBiDiItemInfo) * in_chars);
	if (self->fItemInfo == slim_nil) {
		TBiDiLine_Finalize(&self->fBiDiLine);
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

static void
TEditorBiDiInfo_Finalize(TEditorBiDiInfo *self)
{
	slim_memory_free(self->fItemInfo);
	TBiDiLine_Finalize(&self->fBiDiLine);
}

static slim_int
TPageEditor_PrepareBiDiInfoAsOpenEmbeddingLevel(TPageEditor *self, slim_pix in_pix,
	slim_pix in_inline_pix, slim_int in_chars, slim_bool in_add_bn, TEditorBiDiInfo *out_info)
{
	slim_int chars;
	TBiDiChar *bidi_char;
	TEditorBiDiItemInfo *bidi_info;
	TEditorStyle_InlineEx *inline_style_ex;

	inline_style_ex = TPageEditor_LocateInlineStyleEx(self, in_inline_pix);
	switch (inline_style_ex->fUnicodeBidi) {
	case SLIM_STYLE_ENUM_EMBED:
		if (out_info != slim_nil) {
			bidi_char = out_info->fBiDiLine.fBase.fChar + in_chars;
			bidi_char->fPtr = slim_nil;
			bidi_char->fBytes = 0;
			if (inline_style_ex->fDirection == SLIM_STYLE_ENUM_RTL) {
				bidi_char->fType = SLIM_BIDI_TYPE_RLE;
				out_info->fTypeFlag |= SLIM_BIDI_TYPEFLAG_RLE;
			} else {
				bidi_char->fType = SLIM_BIDI_TYPE_LRE;
				out_info->fTypeFlag |= SLIM_BIDI_TYPEFLAG_LRE;
			}
			bidi_char->fResolvedType = bidi_char->fType;
			bidi_char->fLevel = 0;
			bidi_char->fMirror = 0;
			bidi_info = out_info->fItemInfo + in_chars;
			bidi_info->fFlag = SLIM_FLAG_NONE;
			bidi_info->fLineItemPix = in_pix;
			bidi_info->u.NestedOpenInlineItemInfo = slim_nil;
		}
		chars = 1;
		break;
	case SLIM_STYLE_ENUM_BIDI_OVERRIDE:
		if (out_info != slim_nil) {
			bidi_char = out_info->fBiDiLine.fBase.fChar + in_chars;
			bidi_char->fPtr = slim_nil;
			bidi_char->fBytes = 0;
			if (inline_style_ex->fDirection == SLIM_STYLE_ENUM_RTL) {
				bidi_char->fType = SLIM_BIDI_TYPE_RLO;
				out_info->fTypeFlag |= SLIM_BIDI_TYPEFLAG_RLO;
			} else {
				bidi_char->fType = SLIM_BIDI_TYPE_LRO;
				out_info->fTypeFlag |= SLIM_BIDI_TYPEFLAG_LRO;
			}
			bidi_char->fResolvedType = bidi_char->fType;
			bidi_char->fLevel = 0;
			bidi_char->fMirror = 0;
			bidi_info = out_info->fItemInfo + in_chars;
			bidi_info->fFlag = SLIM_FLAG_NONE;
			bidi_info->fLineItemPix = in_pix;
			bidi_info->u.NestedOpenInlineItemInfo = slim_nil;
		}
		chars = 1;
		break;
	default:
		if (in_add_bn) {
			chars = 1;
			if (out_info != slim_nil) {
				bidi_char = out_info->fBiDiLine.fBase.fChar + in_chars;
				bidi_char->fPtr = slim_nil;
				bidi_char->fBytes = 0;
				bidi_char->fType = SLIM_BIDI_TYPE_BN;
				bidi_char->fResolvedType = SLIM_BIDI_TYPE_BN;
				bidi_char->fLevel = 0;
				bidi_char->fMirror = 0;
				bidi_info = out_info->fItemInfo + in_chars;
				bidi_info->fFlag = SLIM_FLAG_NONE;
				bidi_info->fLineItemPix = in_pix;
				bidi_info->u.NestedOpenInlineItemInfo = slim_nil;
				out_info->fTypeFlag |= SLIM_BIDI_TYPEFLAG_BN;
			}
		} else {
			chars = 0;
		}
		break;
	}
	TPageEditor_UnlocateInlineStyleEx(self, in_inline_pix);

	return in_chars + chars;
}

static slim_int
TPageEditor_PrepareBiDiInfoAsCloseEmbeddingLevel(TPageEditor *self, slim_pix in_pix,
	slim_pix in_inline_pix, slim_int in_chars, slim_bool in_add_bn, TEditorBiDiInfo *out_info)
{
	slim_int chars;
	TBiDiChar *bidi_char;
	TEditorBiDiItemInfo *bidi_info;
	TEditorStyle_InlineEx *inline_style_ex;

	inline_style_ex = TPageEditor_LocateInlineStyleEx(self, in_inline_pix);
	switch (inline_style_ex->fUnicodeBidi) {
	case SLIM_STYLE_ENUM_EMBED:
	case SLIM_STYLE_ENUM_BIDI_OVERRIDE:
		if (out_info != slim_nil) {
			bidi_char = out_info->fBiDiLine.fBase.fChar + in_chars;
			bidi_char->fPtr = slim_nil;
			bidi_char->fBytes = 0;
			bidi_char->fType = SLIM_BIDI_TYPE_PDF;
			bidi_char->fResolvedType = SLIM_BIDI_TYPE_PDF;
			bidi_char->fLevel = 0;
			bidi_char->fMirror = 0;
			bidi_info = out_info->fItemInfo + in_chars;
			bidi_info->fFlag = SLIM_FLAG_NONE;
			bidi_info->fLineItemPix = in_pix;
			bidi_info->u.NestedOpenInlineItemInfo = slim_nil;
			out_info->fTypeFlag |= SLIM_BIDI_TYPEFLAG_PDF;
		}
		chars = 1;
		break;
	default:
		if (in_add_bn) {
			chars = 1;
			if (out_info != slim_nil) {
				bidi_char = out_info->fBiDiLine.fBase.fChar + in_chars;
				bidi_char->fPtr = slim_nil;
				bidi_char->fBytes = 0;
				bidi_char->fType = SLIM_BIDI_TYPE_BN;
				bidi_char->fResolvedType = SLIM_BIDI_TYPE_BN;
				bidi_char->fLevel = 0;
				bidi_char->fMirror = 0;
				bidi_info = out_info->fItemInfo + in_chars;
				bidi_info->fFlag = SLIM_FLAG_NONE;
				bidi_info->fLineItemPix = in_pix;
				bidi_info->u.NestedOpenInlineItemInfo = slim_nil;
				out_info->fTypeFlag |= SLIM_BIDI_TYPEFLAG_BN;
			}
		} else {
			chars = 0;
		}
		break;
	}
	TPageEditor_UnlocateInlineStyleEx(self, in_inline_pix);

	return in_chars + chars;
}

static slim_int
TPageEditor_PrepareBiDiInfo(TPageEditor *self, TEditorItem_Line *in_line,
							TWordWrapState *in_state, TEditorBiDiInfo *out_info)
{
	slim_bool ok;
	slim_pix pix, end_pix, text_pix;
	slim_char *text;
	slim_int len, charset, var_flag, bidi_flag;
	slim_int i, chars, bytes, text_chars;
	TEditorItem *item;
	TEditorItem_Text *text_item;
	TBiDiChar *bidi_char;
	TEditorBiDiItemInfo *bidi_info;

	chars = 0;

	pix = in_line->fStartItem;
	end_pix = in_line->fEndItem;
	charset = in_state->fCharSet;

	SLIM_ASSERT(pix != slim_pix_nil);
	SLIM_ASSERT(end_pix != slim_pix_nil);

	for (;;) {
		item = TPageEditor_LockItem(self, pix);
		switch (item->uObject.fType->fID) {
		case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
		case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
			if (item->uTextFragmentBase.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR) {
				text = in_state->fEditorContent + item->uTextFragment_Editor.fText.off;
			} else {
				text = in_state->fContent + item->uTextFragment.fText.off;
			}
			len = item->uTextFragmentBase.fText.len;
			text_chars = CharSet_StringChars(text, len, charset);
			if (text_chars <= 0) {
				break;
			}
			if (out_info != slim_nil) {
				text_pix = TPageEditor_ParentItem(self, pix);
				SLIM_ASSERT(text_pix != slim_pix_nil);
				text_item = TPageEditor_LocateItem(self, text_pix);
				SLIM_ASSERT((text_item->fType->fID == SLIM_EDITOR_TYPEID_TEXT)
							||(text_item->fType->fID == SLIM_EDITOR_TYPEID_TRANSFORMEDTEXT));
				var_flag = text_item->fType->fVariantFlag;
				TPageEditor_UnlocateItem(self, text_pix);
				if ((var_flag & SLIM_EDITOR_TEXTVARIANT_SHY)) {
					/*
					 * http://www.unicode.org/Public/UNIDATA/UnicodeData.txt.
					 *   00AD;SOFT HYPHEN;Cf;0;BN;;;;;N;;;;;
					 *
					 * Ugh!: The bidirectional type of SHY is BN. But we treat it as L
					 * Ugh!: in order to display a hyphen.
					 */
					bidi_char = out_info->fBiDiLine.fBase.fChar + chars;
					bidi_char->fPtr = slim_nil;
					bidi_char->fBytes = 0;
					bidi_char->fType = SLIM_BIDI_TYPE_L;
					bidi_char->fResolvedType = SLIM_BIDI_TYPE_L;
					bidi_char->fLevel = 0;
					bidi_char->fMirror = 0;
					bidi_info = out_info->fItemInfo + chars;
					bidi_info->fFlag = SLIM_FLAG_NONE;
					bidi_info->fLineItemPix = pix;
					bidi_info->u.CharOffset = item->uTextFragmentBase.fText.off;
					out_info->fTypeFlag |= SLIM_BIDI_TYPEFLAG_L;
				} else if ((var_flag & SLIM_EDITOR_TEXTVARIANT_NBSP)) {
					/*
					 * http://www.unicode.org/Public/UNIDATA/UnicodeData.txt
					 *  00A0;NO-BREAK SPACE;Zs;0;CS;<noBreak> 0020;;;;N;NON-BREAKING SPACE;;;;
					 */
					bidi_char = out_info->fBiDiLine.fBase.fChar + chars;
					bidi_char->fPtr = slim_nil;
					bidi_char->fBytes = 0;
					bidi_char->fType = SLIM_BIDI_TYPE_CS;
					bidi_char->fResolvedType = SLIM_BIDI_TYPE_CS;
					bidi_char->fLevel = 0;
					bidi_char->fMirror = 0;
					bidi_info = out_info->fItemInfo + chars;
					bidi_info->fFlag = SLIM_FLAG_NONE;
					bidi_info->fLineItemPix = pix;
					bidi_info->u.CharOffset = item->uTextFragmentBase.fText.off;
					out_info->fTypeFlag |= SLIM_BIDI_TYPEFLAG_CS;
				} else {
					if (item->uTextFragmentBase.fWidth == 0) {
						bidi_flag = SLIM_EDITOR_BIDIITEM_EMPTY;
					} else {
						bidi_flag = SLIM_FLAG_NONE;
					}
					bidi_char = out_info->fBiDiLine.fBase.fChar + chars;
					ok = BiDi_PrepareChars(
						text, len, charset, text_chars, bidi_char, &out_info->fTypeFlag);
					if (!ok) {
						TPageEditor_UnlockItem(self, pix);
						return -1;
					}
					bidi_info = out_info->fItemInfo + chars;
					bytes = 0;
					for (i = 0; i < text_chars; i++) {
						bidi_info[i].fFlag = bidi_flag;
						bidi_info[i].fLineItemPix = pix;
						bidi_info[i].u.CharOffset = item->uTextFragmentBase.fText.off + bytes;
						bytes += bidi_char[i].fBytes;
					}
				}
			}
			chars += text_chars;
			break;
		case SLIM_EDITOR_TYPEID_IMAGE:
		case SLIM_EDITOR_TYPEID_CANVAS:
		case SLIM_EDITOR_TYPEID_INPUT:
		case SLIM_EDITOR_TYPEID_IFRAME:
		case SLIM_EDITOR_TYPEID_EMBED:
		case SLIM_EDITOR_TYPEID_INLINEBLOCKMARK:
		case SLIM_EDITOR_TYPEID_MARKER:
		case SLIM_EDITOR_TYPEID_PROGRESS:
			/*
			 * We treat this item as OBJECT REPLACEMENT CHARACTER whose
			 * bidirectional type is ON.
			 */
			chars = TPageEditor_PrepareBiDiInfoAsOpenEmbeddingLevel(
				self, slim_pix_nil, item->uInlineBase.fInline, chars, slim_false, out_info);
			if (out_info != slim_nil) {
				bidi_char = out_info->fBiDiLine.fBase.fChar + chars;
				bidi_char->fPtr = slim_nil;
				bidi_char->fBytes = 0;
				bidi_char->fType = SLIM_BIDI_TYPE_ON;
				bidi_char->fResolvedType = SLIM_BIDI_TYPE_ON;
				bidi_char->fLevel = 0;
				bidi_char->fMirror = 0;
				bidi_info = out_info->fItemInfo + chars;
				bidi_info->fFlag = SLIM_FLAG_NONE;
				bidi_info->fLineItemPix = pix;
				bidi_info->u.NestedOpenInlineItemInfo = slim_nil;
				out_info->fTypeFlag |= SLIM_BIDI_TYPEFLAG_ON;
			}
			chars = TPageEditor_PrepareBiDiInfoAsCloseEmbeddingLevel(
				self, slim_pix_nil, item->uInlineBase.fInline, chars + 1, slim_false, out_info);
			break;
		case SLIM_EDITOR_TYPEID_FLOATMARK:
		case SLIM_EDITOR_TYPEID_ABSOLUTEMARK:
		case SLIM_EDITOR_TYPEID_MARKERMARK:
			/* We treat these items as BN, so we merely ignore these items. */
			break;
		case SLIM_EDITOR_TYPEID_OPENINLINE:
			chars = TPageEditor_PrepareBiDiInfoAsOpenEmbeddingLevel(
				self, pix, item->uInlineBase.fInline, chars, slim_true, out_info);
			break;
		case SLIM_EDITOR_TYPEID_CLOSEINLINE:
			chars = TPageEditor_PrepareBiDiInfoAsCloseEmbeddingLevel(
				self, pix, item->uInlineBase.fInline, chars, slim_true, out_info);
			break;
		case SLIM_EDITOR_TYPEID_LINEBREAK:
			/*
			 * If the line break follows zero-width items, the line break is not
			 * the first and last item of the line.
			 */
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		TPageEditor_UnlockItem(self, pix);
		if (pix == end_pix) {
			break;
		}
		pix = TPageEditor_ParagraphNextItem(self, pix);
	}

	SLIM_ASSERT(chars >= 0);

	return chars;
}

static slim_int
TPageEditor_ReorderBiDiText(TPageEditor *self, TEditorItem_Line *in_line,
							TWordWrapState *in_state, TEditorBiDiInfo *inout_info)
{
	slim_byte *str;
	slim_pix pix, text_pix;
	slim_int result, chars;
	TBiDiContext context;
	TBiDiProcessor processor;
	TBiDiText *bidi_text;
	TEditorItem *item;
	TEditorItem_Text *text_item;
	TEditorStyle_InlineEx *inline_style_ex;

	bidi_text = &inout_info->fBiDiLine.fBase;

	/*
	 * Value of SLIM_BIDI_FLAG_LTR and SLIM_BIDI_FLAG_RTL is equal to base level.
	 */
	processor = BiDiProcessor_New(inout_info->fBaseLevel);
	if (processor == slim_nil) {
		return SLIM_E_NOMEM;
	}

	context = self->fFormatCtx.fParaFormatProgress.fBiDiContext;
	if (context != slim_nil) {
		TBiDiProcessor_LoadContext(processor, context);
		TBiDiContext_Delete(context);
		self->fFormatCtx.fParaFormatProgress.fBiDiContext = slim_nil;
	}

	chars = TBiDiProcessor_ResolveLevels(processor, bidi_text);
	result = TBiDiProcessor_SaveContext(processor, &context);
	if (result == SLIM_E_OK) {
		if (context != slim_nil) {
			self->fFormatCtx.fParaFormatProgress.fBiDiContext = context;
		}
		pix = TPageEditor_ParagraphNextItem(self, in_line->fEndItem);
		while (chars > 0) {
			if (pix == slim_pix_nil) {
				/* End of paragraph. */
				chars = TBiDiProcessor_PostResolveByType(processor, SLIM_BIDI_TYPE_B, bidi_text);
				SLIM_ASSERT(chars == 0);
				chars = 0;	/* for safety */
				break;
			} else {
				item = TPageEditor_LockItem(self, pix);
				switch (item->uObject.fType->fID) {
				case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
				case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
					if (item->uTextFragmentBase.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR) {
						str = (slim_byte *)in_state->fEditorContent;
					} else {
						str = (slim_byte *)in_state->fContent;
					}
					text_pix = TPageEditor_ParentItem(self, pix);
					SLIM_ASSERT(text_pix != slim_pix_nil);
					text_item = TPageEditor_LockItem(self, text_pix);
					SLIM_ASSERT((text_item->fType->fID == SLIM_EDITOR_TYPEID_TEXT)
								||(text_item->fType->fID == SLIM_EDITOR_TYPEID_TRANSFORMEDTEXT));
					if ((text_item->fType->fVariantFlag & SLIM_EDITOR_TEXTVARIANT_SHY)) {
						chars = TBiDiProcessor_PostResolveByType(processor, SLIM_BIDI_TYPE_L, bidi_text);
					} else if ((text_item->fType->fVariantFlag & SLIM_EDITOR_TEXTVARIANT_NBSP)) {
						chars = TBiDiProcessor_PostResolveByType(processor, SLIM_BIDI_TYPE_CS, bidi_text);
					} else if (item->uTextFragmentBase.fText.len > 0) {
						chars = TBiDiProcessor_PostResolveByText(
							processor, str + item->uTextFragmentBase.fText.off, item->uTextFragmentBase.fText.len, bidi_text);
					}
					TPageEditor_UnlockItem(self, text_pix);
					break;
				case SLIM_EDITOR_TYPEID_IMAGE:
				case SLIM_EDITOR_TYPEID_CANVAS:
				case SLIM_EDITOR_TYPEID_INPUT:
				case SLIM_EDITOR_TYPEID_IFRAME:
				case SLIM_EDITOR_TYPEID_EMBED:
				case SLIM_EDITOR_TYPEID_PROGRESS:
				case SLIM_EDITOR_TYPEID_INLINEBLOCKMARK:
				case SLIM_EDITOR_TYPEID_MARKER:
					/*
					 * We treat this item as OBJECT REPLACEMENT CHARACTER whose
					 * bidirectional type is ON.
					 */
					chars = TBiDiProcessor_PostResolveByType(processor, SLIM_BIDI_TYPE_ON, bidi_text);
					break;
				case SLIM_EDITOR_TYPEID_FLOATMARK:
				case SLIM_EDITOR_TYPEID_ABSOLUTEMARK:
				case SLIM_EDITOR_TYPEID_MARKERMARK:
					/* We treat these items as BN, so we merely ignore these items. */
					break;
				case SLIM_EDITOR_TYPEID_OPENINLINE:
					inline_style_ex = TPageEditor_LocateInlineStyleEx(self, item->uInlineBase.fInline);
					if (inline_style_ex->fUnicodeBidi == SLIM_STYLE_ENUM_EMBED ||
						inline_style_ex->fUnicodeBidi == SLIM_STYLE_ENUM_BIDI_OVERRIDE) {
						/*
						 * We pass LRE or RLR to TBiDiProcessor_PostResolveByType as value of in_type.
						 * Here we don't need to consider an actual value of CSS unicode-bidi property
						 * because we only need to determine a bidirectional type of eor.
						 */
						if (inline_style_ex->fDirection == SLIM_STYLE_ENUM_RTL) {
							chars = TBiDiProcessor_PostResolveByType(processor, SLIM_BIDI_TYPE_RLE, bidi_text);
						} else {
							chars = TBiDiProcessor_PostResolveByType(processor, SLIM_BIDI_TYPE_LRE, bidi_text);
						}
					}
					TPageEditor_UnlocateInlineStyleEx(self, item->uInlineBase.fInline);
					break;
				case SLIM_EDITOR_TYPEID_CLOSEINLINE:
					inline_style_ex = TPageEditor_LocateInlineStyleEx(self, item->uInlineBase.fInline);
					if (inline_style_ex->fUnicodeBidi == SLIM_STYLE_ENUM_EMBED ||
						inline_style_ex->fUnicodeBidi == SLIM_STYLE_ENUM_BIDI_OVERRIDE) {
						chars = TBiDiProcessor_PostResolveByType(processor, SLIM_BIDI_TYPE_PDF, bidi_text);
					}
					TPageEditor_UnlocateInlineStyleEx(self, item->uInlineBase.fInline);
					break;
				case SLIM_EDITOR_TYPEID_LINEBREAK:
					chars = TBiDiProcessor_PostResolveByType(processor, SLIM_BIDI_TYPE_B, bidi_text);
					SLIM_ASSERT(chars == 0);
					chars = 0;	/* for safety */
					break;
				default:
					SLIM_ASSERT(slim_false);
					break;
				}
				TPageEditor_UnlockItem(self, pix);
			}
			pix = TPageEditor_ParagraphNextItem(self, pix);
		}

		if (chars == 0) {
			result = TBiDiLine_Reorder(&inout_info->fBiDiLine, inout_info->fBaseLevel);
		} else {
			SLIM_ASSERT(chars == -1);
			result = SLIM_E_GENERIC;
		}
	}

	TBiDiProcessor_Delete(processor);

	return result;
}

static slim_pix
TPageEditor_SplitTextFragByRange(TPageEditor *self, slim_pix in_pix, slim_offlen *in_range,
								 slim_bool in_rtl, TEditorItem_Line *out_line,
								 TWordWrapState *out_state, TEditorBiDiInfo *out_info)
{
	slim_bool rtl, is_editor_contstr;
	slim_int i, range_off, range_len, end, chars, len;
	slim_int range_off_o, range_len_o, end_o, len_o;
	slim_pix text_pix, text_frag_pix;
	TEditorItem *item;
	TEditorItem_TextFragmentBase *new_text_frag;
	TBiDiChar *bidi_char;
	TEditorBiDiItemInfo *item_info;

	text_pix = TPageEditor_ParentItem(self, in_pix);
	text_frag_pix = slim_pix_nil;
	range_off = in_range->off;
	range_len = in_range->len;
	range_off_o = range_len_o = end_o = 0;

	item = TPageEditor_LocateItem(self, in_pix);
	SLIM_ASSERT(item->uTextFragmentBase.fText.off <= range_off);
	SLIM_ASSERT(item->uTextFragmentBase.fText.off + item->uTextFragmentBase.fText.len >= range_off + range_len);
	end = item->uTextFragmentBase.fText.off + item->uTextFragmentBase.fText.len;
	is_editor_contstr = (item->uTextFragmentBase.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR);
	rtl = (item->uTextFragmentBase.fType->fVariantFlag & SLIM_EDITOR_TFRAGVARIANT_RTL);

	if (is_editor_contstr) {
		range_off_o = TPageEditor_CalcTextFragOutlineOffset(self, in_pix, range_off);
		range_len_o = TPageEditor_CalcTextFragOutlineOffset(self, in_pix, range_off + range_len) - range_off_o;
		end_o = item->uTextFragment_Editor.fOutlineText.off + item->uTextFragment_Editor.fOutlineText.len;
	}
	TPageEditor_UnlocateItem(self, in_pix);

	chars = out_info->fBiDiLine.fBase.fChars;
	bidi_char = out_info->fBiDiLine.fBase.fChar;
	item_info = out_info->fItemInfo;

	item = TPageEditor_LockItem(self, in_pix);
	if (item->uTextFragmentBase.fText.off != range_off) {
		/*
		 * +--- in_pix -------------------------+
		 *                +--- in_range ---+
		 *                |
		 *                V
		 * +--- in_pix ---+--- text_frag_pix ---+
		 */
		if (!is_editor_contstr) {
			if (in_rtl) {
				text_frag_pix = TPageEditor_NewRTLTextFragment(self, range_off, end - range_off);
			} else {
				text_frag_pix = TPageEditor_NewTextFragment(self, range_off, end - range_off);
			}
		} else {
			if (in_rtl) {
				text_frag_pix = TPageEditor_NewRTLTextFragment_Editor(self, range_off, end - range_off,
																	  range_off_o, end_o - range_off_o);
			} else {
				text_frag_pix = TPageEditor_NewTextFragment_Editor(self, range_off, end - range_off,
																   range_off_o, end_o - range_off_o);
			}
		}
		if (text_frag_pix != slim_pix_nil) {
			if (out_line->fEndItem == in_pix) {
				out_line->fEndItem = text_frag_pix;
			}
			if (out_state->fPrevBreakablePix == in_pix) {
				out_state->fPrevBreakablePix = text_frag_pix;
			}
			new_text_frag = TPageEditor_LocateItem(self, text_frag_pix);
			new_text_frag->fY = item->uTextFragmentBase.fY;
			new_text_frag->fHeight = item->uTextFragmentBase.fHeight;
			TPageEditor_UnlocateItem(self, text_frag_pix);
			TPageEditor_ChainChildAfter(self, text_pix, in_pix, text_frag_pix);
			item->uTextFragmentBase.fText.len = range_off - item->uTextFragmentBase.fText.off;
			if (is_editor_contstr) {
				item->uTextFragment_Editor.fOutlineText.len = range_off_o - item->uTextFragment_Editor.fOutlineText.off;
			}
			for (i = 0; i < chars; i++) {
				if (item_info[i].fLineItemPix == in_pix &&
					item_info[i].u.CharOffset >= range_off &&
					item_info[i].u.CharOffset + bidi_char[i].fBytes <= end) {
					item_info[i].fLineItemPix = text_frag_pix;
				}
			}
		}
	} else {
		/*
		 * +--- in_pix ------------------+
		 * +--- in_range -----+
		 *                |
		 *                V
		 * +--- text_frag_pix -----------+
		 */
		text_frag_pix = in_pix;
		TPageEditor_ChangeTextFragmentDir(self, text_frag_pix, in_rtl);
	}
	TPageEditor_UnlockItem(self, in_pix);
	if (text_frag_pix == slim_pix_nil) {
		return slim_pix_nil;
	}

	in_pix = text_frag_pix;
	text_frag_pix = slim_pix_nil;

	item = TPageEditor_LockItem(self, in_pix);
	if (range_len > 0 && item->uTextFragmentBase.fText.len != range_len) {
		/*
		 * +-----+--- in_pix ---------------------------+
		 *       +--- in_range ---+
		 *                 |
		 *                 V
		 * +-----+--- in_pix -----+--- text_frag_pix ---+
		 */
		range_off += range_len;
		range_off_o += range_len_o;
		if (!is_editor_contstr) {
			len = item->uTextFragment.fText.len - range_len;
			if (rtl) {
				text_frag_pix = TPageEditor_NewRTLTextFragment(self, range_off, len);
			} else {
				text_frag_pix = TPageEditor_NewTextFragment(self, range_off, len);
			}
		} else {
			len = item->uTextFragment_Editor.fText.len - range_len;
			len_o = item->uTextFragment_Editor.fOutlineText.len - range_len_o;
			if (rtl) {
				text_frag_pix = TPageEditor_NewRTLTextFragment_Editor(self, range_off, len, range_off_o, len_o);
			} else {
				text_frag_pix = TPageEditor_NewTextFragment_Editor(self, range_off, len, range_off_o, len_o);
			}
		}
		if (text_frag_pix != slim_pix_nil) {
			if (out_line->fEndItem == in_pix) {
				out_line->fEndItem = text_frag_pix;
			}
			if (out_state->fPrevBreakablePix == in_pix) {
				out_state->fPrevBreakablePix = text_frag_pix;
			}
			new_text_frag = TPageEditor_LocateItem(self, text_frag_pix);
			new_text_frag->fY = item->uTextFragmentBase.fY;
			new_text_frag->fHeight = item->uTextFragmentBase.fHeight;
			TPageEditor_UnlocateItem(self, text_frag_pix);
			TPageEditor_ChainChildAfter(self, text_pix, in_pix, text_frag_pix);
			item->uTextFragmentBase.fText.len = range_len;
			if (is_editor_contstr) {
				item->uTextFragment_Editor.fOutlineText.len = range_len_o;
			}
			for (i = 0; i < chars; i++) {
				if (item_info[i].fLineItemPix == in_pix &&
					item_info[i].u.CharOffset >= range_off &&
					item_info[i].u.CharOffset + bidi_char[i].fBytes <= end) {
					item_info[i].fLineItemPix = text_frag_pix;
				}
			}
			text_frag_pix = in_pix;
		}
	} else {
		/*
		 * +-----+--- in_pix ----------+
		 *       +--- in_range --------+
		 *                 |
		 *                 V
		 * +-----+--- text_frag_pix ---+
		 */
		text_frag_pix = in_pix;
#ifdef SLIM_CONFIG_DEBUG
		if (in_rtl) {
			SLIM_ASSERT((item->uTextFragment.fType->fVariantFlag & SLIM_EDITOR_TFRAGVARIANT_RTL) != 0);
		} else {
			SLIM_ASSERT((item->uTextFragment.fType->fVariantFlag & SLIM_EDITOR_TFRAGVARIANT_RTL) == 0);
		}
#endif
	}
	TPageEditor_UnlockItem(self, in_pix);

	return text_frag_pix;
}

static TEditorBiDiItemInfo *
PageEditor_FindBiDiItemInfoByPix(TEditorBiDiInfo *in_info, slim_pix in_pix)
{
	slim_int i, chars;
	TEditorBiDiItemInfo *item_info;

	SLIM_ASSERT(in_pix != slim_pix_nil);

	chars = in_info->fBiDiLine.fBase.fChars;
	item_info = in_info->fItemInfo;

	for (i = 0; i < chars; i++) {
		if (item_info[i].fLineItemPix == in_pix) {
			return &item_info[i];
		}
	}

	return slim_nil;
}

static slim_pix
TPageEditor_InlinePixOfLineItem(TPageEditor *self, slim_pix in_pix)
{
	slim_pix text_pix, inline_pix;
	TEditorItem *item;
	TEditorItem_Text *text;

	inline_pix = slim_pix_nil;

	item = TPageEditor_LocateItem(self, in_pix);
	switch (item->uObject.fType->fID) {
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
		text_pix = TPageEditor_ParentItem(self, in_pix);
		text = TPageEditor_LocateItem(self, text_pix);
		inline_pix = text->fInline;
		TPageEditor_UnlocateItem(self, text_pix);
		break;
	case SLIM_EDITOR_TYPEID_IMAGE:
	case SLIM_EDITOR_TYPEID_CANVAS:
	case SLIM_EDITOR_TYPEID_INPUT:
	case SLIM_EDITOR_TYPEID_IFRAME:
	case SLIM_EDITOR_TYPEID_EMBED:
	case SLIM_EDITOR_TYPEID_PROGRESS:
	case SLIM_EDITOR_TYPEID_INLINEBLOCKMARK:
		inline_pix = TPageEditor_ParentItem(self, item->uReplaced.fInline);
		break;
	case SLIM_EDITOR_TYPEID_MARKER:
	case SLIM_EDITOR_TYPEID_FLOATMARK:
	case SLIM_EDITOR_TYPEID_ABSOLUTEMARK:
	case SLIM_EDITOR_TYPEID_MARKERMARK:
		break;
	case SLIM_EDITOR_TYPEID_TEXT:
	case SLIM_EDITOR_TYPEID_TRANSFORMEDTEXT:
	case SLIM_EDITOR_TYPEID_OPENINLINE:
	case SLIM_EDITOR_TYPEID_CLOSEINLINE:
	case SLIM_EDITOR_TYPEID_LINEBREAK:
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TPageEditor_UnlocateItem(self, in_pix);

	return inline_pix;
}

static void
TPageEditor_RecalcXOfOpenInlines(TPageEditor *self, slim_pix in_pix, slim_pix in_start_pix,
								 TEditorBiDiInfo *inout_info, slim_int *inout_x)
{
	slim_bool found;
	slim_int x;
	slim_pix pix, inline_pix;
	TEditorItem *item;
	TEditorBiDiItemInfo *item_info, *open_inline_item_info;

	SLIM_ASSERT(in_pix != slim_pix_nil);
	SLIM_ASSERT(in_start_pix != slim_pix_nil);
	SLIM_ASSERT(inout_x != slim_nil);

	if (in_pix == in_start_pix) {
		return;
	}

	inline_pix = TPageEditor_InlinePixOfLineItem(self, in_pix);
	if (inline_pix == slim_pix_nil) {
		return;
	}

	found = slim_false;
	open_inline_item_info = slim_nil;
	pix = TPageEditor_ParagraphPrevItem(self, in_pix);

	for (;;) {
		item_info = PageEditor_FindBiDiItemInfoByPix(inout_info, pix);
		if (item_info != slim_nil) {
			if ((item_info->fFlag & SLIM_EDITOR_BIDIITEM_REORDERED) == SLIM_EDITOR_BIDIITEM_REORDERED) {
				break;
			}
			item = TPageEditor_LocateItem(self, pix);
			if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_OPENINLINE &&
				item->uOpenInline.fInline == inline_pix) {
				found = slim_true;
			}
			TPageEditor_UnlocateItem(self, pix);
			if (found) {
				if (open_inline_item_info != slim_nil) {
					item_info->u.NestedOpenInlineItemInfo = open_inline_item_info;
				}
				open_inline_item_info = item_info;
				inline_pix = TPageEditor_ParentItem(self, inline_pix);
				if (inline_pix == slim_pix_nil) {
					break;
				}
				found = slim_false;
			}
		}
		if (pix == in_start_pix) {
			break;
		}
		pix = TPageEditor_ParagraphPrevItem(self, pix);
	}

	x = *inout_x;
	while (open_inline_item_info != slim_nil) {
		pix = open_inline_item_info->fLineItemPix;
		item = TPageEditor_LocateItem(self, pix);
		item->uOpenInline.fRect.fX = x;
		x += item->uOpenInline.fRect.fWidth;
		TPageEditor_UnlocateItem(self, pix);
		open_inline_item_info->fFlag |= SLIM_EDITOR_BIDIITEM_REORDERED;
		open_inline_item_info = open_inline_item_info->u.NestedOpenInlineItemInfo;
	}
	*inout_x = x;
}

static void
TPageEditor_RecalcXOfCloseInlines(TPageEditor *self, slim_pix in_pix, slim_pix in_start_pix,
								  slim_pix in_end_pix, TEditorBiDiInfo *inout_info, slim_int *inout_x)
{
	slim_bool found, check_open;
	slim_int x;
	slim_pix open_pix, close_pix, inline_pix;
	TEditorItem *item;
	TEditorBiDiItemInfo *item_info;

	SLIM_ASSERT(in_pix != slim_pix_nil);
	SLIM_ASSERT(in_start_pix != slim_pix_nil);
	SLIM_ASSERT(in_end_pix != slim_pix_nil);
	SLIM_ASSERT(inout_x != slim_nil);

	if (in_pix == in_end_pix) {
		return;
	}

	found = slim_false;
	inline_pix = TPageEditor_InlinePixOfLineItem(self, in_pix);
	if (inline_pix == slim_pix_nil) {
		return;
	}

	found = slim_false;
	if (in_pix == in_start_pix) {
		check_open = slim_false;
	} else {
		check_open = slim_true;
	}
	x = *inout_x;
	open_pix = close_pix = in_pix;

	for (;;) {
		while (check_open) {
			open_pix = TPageEditor_ParagraphPrevItem(self, open_pix);
			item_info = PageEditor_FindBiDiItemInfoByPix(inout_info, open_pix);
			if (item_info != slim_nil) {
				if ((item_info->fFlag & SLIM_EDITOR_BIDIITEM_REORDERED) != SLIM_EDITOR_BIDIITEM_REORDERED) {
					/*
					 * The line item specified by in_pix is not the last item surrounded
					 * with open inline and close inline in logical order.
					 */
					goto end;
				}
				item = TPageEditor_LocateItem(self, open_pix);
				if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_OPENINLINE &&
					item->uCloseInline.fInline == inline_pix) {
					found = slim_true;
				}
				TPageEditor_UnlocateItem(self, open_pix);
			}
			if (open_pix == in_start_pix) {
				check_open = slim_false;
			}
			if (found) {
				found = slim_false;
				break;
			}
		}

		for (;;) {
			close_pix = TPageEditor_ParagraphNextItem(self, close_pix);
			item_info = PageEditor_FindBiDiItemInfoByPix(inout_info, close_pix);
			if (item_info != slim_nil) {
				item = TPageEditor_LocateItem(self, close_pix);
				if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_CLOSEINLINE &&
					item->uCloseInline.fInline == inline_pix) {
					found = slim_true;
				}
				TPageEditor_UnlocateItem(self, close_pix);
				if (found) {
					SLIM_ASSERT((item_info->fFlag & SLIM_EDITOR_BIDIITEM_REORDERED) != SLIM_EDITOR_BIDIITEM_REORDERED);
					item = TPageEditor_LocateItem(self, close_pix);
					item->uCloseInline.fRect.fX = x;
					x += item->uCloseInline.fRect.fWidth;
					TPageEditor_UnlocateItem(self, close_pix);
					item_info->fFlag |= SLIM_EDITOR_BIDIITEM_REORDERED;
				} else {
					if ((item_info->fFlag & SLIM_EDITOR_BIDIITEM_REORDERED) != SLIM_EDITOR_BIDIITEM_REORDERED) {
						/*
						 * The line item specified by in_pix is not the last item surrounded
						 * with open inline and close inline in logical order.
						 */
						goto end;
					}
				}
			}
			if (close_pix == in_end_pix) {
				goto end;
			}
			if (found) {
				found = slim_false;
				break;
			}
		}

		inline_pix = TPageEditor_ParentItem(self, inline_pix);
		if (inline_pix == slim_pix_nil) {
			break;
		}
	}

end:
	*inout_x = x;
}

static void
TPageEditor_RecalcXWOfTextFragment(TPageEditor *self, slim_pix in_text_pix, slim_pix in_text_frag_pix,
								   slim_bool in_text_frag_empty, TWordWrapState *in_state, slim_int *inout_x)
{
	TEditorItem_TextFragment *text_frag;
	TEditorItem_Text *text;
	TEditorStyle_InlineEx *inline_style_ex;
	TWordWrapState state;

	if (in_text_frag_empty) {
		/*
		 * TextFragment width is equal to zero (that doesn't mean TextFragment len is equal to zero).
		 * We don't need to measure its width.
		 */
		text_frag = TPageEditor_LocateItem(self, in_text_frag_pix);
		text_frag->fX = *inout_x;
		TPageEditor_UnlocateItem(self, in_text_frag_pix);
		return;
	}

	slim_memcpy(&state, in_state, sizeof(TWordWrapState));

	state.fX = *inout_x;
	state.fPreFormat = slim_true;	/* because the text fragment had already been formatted */
	state.fPrevLetter = SLIM_I18N_WRAP_NONE;
	state.fWordWidth = 0;
	state.fIsTextHead = slim_false;
	PageEditor_ClearSpacePosition(&state);
	state.fTailSpacePix = slim_pix_nil;
	state.fClear = SLIM_STYLE_ENUM_NONE;
	state.fPrevBreakablePix = slim_pix_nil;
	state.fLastType = SLIM_EDITOR_TYPEID_NONE;
	state.fStartItem = slim_pix_nil;
	state.fFloatBreak = slim_false;
	state.fFloatRight = 0;
	state.fCreateLine = slim_false;
	text = TPageEditor_LocateItem(self, in_text_pix);
	inline_style_ex = TPageEditor_LocateInlineStyleEx(self, text->fInline);
	state.fLetterSpacing = inline_style_ex->fLetterSpacing;
	TPageEditor_UnlocateInlineStyleEx(self, text->fInline);
	TPageEditor_UnlocateItem(self, in_text_pix);
	state.fCurPix = in_text_frag_pix;
	state.fCurEditorItem_Text = slim_pix_nil;
	state.fCurEditorItem_Inline = slim_pix_nil;

	state.fItem = TPageEditor_LockItem(self, in_text_frag_pix);
	TPageEditor_CheckWordWrapText(self, &state);
	*inout_x += state.fItem->uTextFragmentBase.fWidth;
	TPageEditor_UnlockItem(self, in_text_frag_pix);
}

static void
TPageEditor_RecalcXOfReplaced(TPageEditor *self, slim_pix in_pix, slim_int *inout_x)
{
	TEditorItem_Replaced *replaced;

	replaced = TPageEditor_LocateItem(self, in_pix);
	replaced->fRect.fX = *inout_x;
	*inout_x += replaced->fRect.fWidth;
	TPageEditor_UnlocateItem(self, in_pix);
}

static void
TPageEditor_RecalcXOfMarker(TPageEditor *self, TWordWrapState *in_state,
							slim_pix in_pix, slim_bool in_rtl, slim_int *inout_x)
{
	TEditorItem_Marker *marker;
	slim_int padding;

	marker = TPageEditor_LocateItem(self, in_pix);
	if (marker->fMarkerFlag & SLIM_EDITOR_MARKER_PADDING)
		padding = in_state->fMarkerPadding;
	else
		padding = 0;
	if (marker->fMarkerFlag & SLIM_EDITOR_MARKER_INSIDE) {
		if (in_rtl) {
			marker->fRect.fX = *inout_x + padding;
			*inout_x += marker->fRect.fWidth;
		} else {
			marker->fRect.fX = *inout_x;
			*inout_x += marker->fRect.fWidth + padding;
		}
	} else {
		if (in_rtl) {
			marker->fRect.fX = *inout_x + padding;
		} else {
			marker->fRect.fX = -padding - marker->fRect.fWidth;
		}
	}
	TPageEditor_UnlocateItem(self, in_pix);
}

enum {
	SLIM_EDITOR_BIDI_FIRST_TEXT_FRAGMENT = 0x00000001,
	SLIM_EDITOR_BIDI_LAST_TEXT_FRAGMENT = 0x00000002
};

static slim_int
TPageEditor_CheckTextFragPosInText(TPageEditor *self, slim_pix in_text_pix, slim_pix in_text_frag_pix,
								   TEditorBiDiInfo *in_info)
{
	slim_pix pix;
	slim_int result;
	slim_int num, num_reordered;
	TEditorBiDiItemInfo *item_info;

	SLIM_ASSERT(in_text_pix != slim_pix_nil);
	SLIM_ASSERT(in_text_frag_pix != slim_pix_nil);

	result = SLIM_FLAG_NONE;

	num = 0;
	num_reordered = 0;

	pix = TPageEditor_FirstChild(self, in_text_pix);
	SLIM_ASSERT(pix != slim_pix_nil);
	do {
		if (pix != in_text_frag_pix) {
			item_info = PageEditor_FindBiDiItemInfoByPix(in_info, pix);
			/*
			 * BG marks could be inserted between text fragments by TPageEditor_ParaCollectBGMark.
			 * PageEditor_FindBiDiItemInfoByPix returns slim_nil if pix points to a BG mark,
			 * because the BG marks are not included in TEditorBiDiInfo::fItemInfo. In this case,
			 * PageEditor_FindBiDiItemInfoByPix returns slim_nil.
			 */
			if (item_info != slim_nil) {
				if ((item_info->fFlag & SLIM_EDITOR_BIDIITEM_REORDERED) == SLIM_EDITOR_BIDIITEM_REORDERED) {
					num_reordered++;
				}
				num++;
			}
		}
		pix = TPageEditor_NextItem(self, pix);
	} while (pix != slim_pix_nil);

	if (num_reordered == 0) {
		/* the first text fragment in the text in display order */
		result |= SLIM_EDITOR_BIDI_FIRST_TEXT_FRAGMENT;
	}
	if (num == num_reordered) {
		result |= SLIM_EDITOR_BIDI_LAST_TEXT_FRAGMENT;
	}

	return result;
}

static slim_bool
TPageEditor_ReorderTextFragment(TPageEditor *self,
	slim_pix in_text_frag_pix, slim_offlen *in_text_frag_range, slim_bool in_text_frag_empty,
	slim_bool in_text_frag_rtl, TEditorItem_Line *inout_line, TWordWrapState *inout_state,
	TEditorBiDiInfo *inout_info, slim_int *inout_x)
{
	slim_int text_frag_pos;
	slim_pix text_pix, new_text_frag_pix;

	/* split text fragment */
	new_text_frag_pix = TPageEditor_SplitTextFragByRange(
		self, in_text_frag_pix, in_text_frag_range, in_text_frag_rtl,
		inout_line, inout_state, inout_info);
	if (new_text_frag_pix == slim_pix_nil) {
		return slim_false;
	}

	text_pix = TPageEditor_ParentItem(self, new_text_frag_pix);
	text_frag_pos = TPageEditor_CheckTextFragPosInText(self, text_pix, new_text_frag_pix, inout_info);
	if ((text_frag_pos & SLIM_EDITOR_BIDI_FIRST_TEXT_FRAGMENT) == SLIM_EDITOR_BIDI_FIRST_TEXT_FRAGMENT) {
		TPageEditor_RecalcXOfOpenInlines(self, new_text_frag_pix, inout_line->fStartItem, inout_info, inout_x);
	}
	TPageEditor_RecalcXWOfTextFragment(self, text_pix, new_text_frag_pix, in_text_frag_empty, inout_state, inout_x);
	if ((text_frag_pos & SLIM_EDITOR_BIDI_LAST_TEXT_FRAGMENT) == SLIM_EDITOR_BIDI_LAST_TEXT_FRAGMENT) {
		TPageEditor_RecalcXOfCloseInlines(self, new_text_frag_pix, inout_line->fStartItem, inout_line->fEndItem, inout_info, inout_x);
	}

	return slim_true;
}

static void
TPageEditor_ReorderEmptyItems(TPageEditor *self, slim_int in_x, TEditorBiDiInfo *inout_info)
{
	slim_int i, chars;
	slim_pix pix;
	TEditorItem *item;
	TEditorBiDiItemInfo *item_info;

	chars = inout_info->fBiDiLine.fBase.fChars;
	item_info = inout_info->fItemInfo;

	for (i = 0; i < chars; i++) {
		if ((item_info[i].fFlag & SLIM_EDITOR_BIDIITEM_REORDERED) == SLIM_EDITOR_BIDIITEM_REORDERED) {
			continue;
		}

		pix = item_info[i].fLineItemPix;
		if (pix == slim_pix_nil) {
			/*
			 * LRE/LRO/RLE/RLO/PDF surrounding a replaced element.
			 * Please refer to TPageEditor_PrepareBiDiInfo.
			 */
			continue;
		}

		item = TPageEditor_LocateItem(self, pix);
		switch (item->uObject.fType->fID) {
		case SLIM_EDITOR_TYPEID_OPENINLINE:
		case SLIM_EDITOR_TYPEID_CLOSEINLINE:
			item->uInlineBase.fRect.fX = in_x;
			in_x += item->uInlineBase.fRect.fWidth;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		TPageEditor_UnlocateItem(self, pix);
	}
}

static slim_bool
TPageEditor_ReorderLineItems(TPageEditor *self, TEditorItem_Line *inout_line,
							 TWordWrapState *inout_state, TEditorBiDiInfo *inout_info)
{
	slim_bool result, reorder_text_frag;
	slim_bool empty, rtl;
	slim_bool text_frag_empty, text_frag_rtl;
	slim_pix pix, text_frag_pix;
	slim_int type, i, disp_chars;
	slim_int log_index, prev_log_index;
	slim_int x, off, len;
	slim_offlen text_frag_range;
	TBiDiLine *bidi_line;
	TBiDiChar *bidi_char;
	TEditorBiDiItemInfo *item_info;

	SLIM_BOOL_UNINITIALIZE(text_frag_empty);
	SLIM_BOOL_UNINITIALIZE(text_frag_rtl);
	SLIM_OFFLEN_UNINITIALIZE(text_frag_range);

	result = slim_true;
	reorder_text_frag = slim_false;

	bidi_line = &inout_info->fBiDiLine;
	bidi_char = bidi_line->fBase.fChar;
	item_info = inout_info->fItemInfo;
	disp_chars = TBiDiLine_DisplayTextChars(bidi_line);

	text_frag_pix = slim_pix_nil;
	prev_log_index = -1;

	x = inout_state->fInitialX;

	for (i = 0; i < disp_chars; i++) {
		log_index = TBiDiLine_DisplayIndexToLogicalIndex(bidi_line, i);
		SLIM_ASSERT(log_index >= 0);
		SLIM_ASSERT(log_index < bidi_line->fBase.fChars);
		pix = item_info[log_index].fLineItemPix;
		empty = (item_info[log_index].fFlag & SLIM_EDITOR_BIDIITEM_EMPTY);
		rtl = (bidi_char[log_index].fLevel & 1);
		SLIM_ASSERT(pix != slim_pix_nil);

		type = TPageEditor_ItemTypeID(self, pix);
		if ((type == SLIM_EDITOR_TYPEID_TEXTFRAGMENT) 
			|| (type == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR)) {
			/* text fragment */
			off = item_info[log_index].u.CharOffset;
			len = bidi_char[log_index].fBytes;
			if (text_frag_pix == slim_pix_nil) {
				text_frag_pix = pix;
				text_frag_range.off = off;
				text_frag_range.len = len;
				text_frag_empty = empty;
				text_frag_rtl = rtl;
			} else {
				if (text_frag_pix == pix) {
					if (text_frag_rtl && rtl && log_index == prev_log_index - 1) {
						/* right-to-left */
						text_frag_range.off = off;
						text_frag_range.len += len;
					} else if (!text_frag_rtl && !rtl && log_index == prev_log_index + 1) {
						/* left-to-right */
						text_frag_range.len += len;
					} else {
						/* different direction or gap */
						reorder_text_frag = slim_true;
					}
				} else {
					/* differect text fragment */
					reorder_text_frag = slim_true;
				}

				if (reorder_text_frag) {
					result = TPageEditor_ReorderTextFragment(self, text_frag_pix,
						&text_frag_range, text_frag_empty, text_frag_rtl, inout_line, inout_state, inout_info, &x);
					if (!result) {
						break;
					}
					text_frag_pix = item_info[log_index].fLineItemPix;
					text_frag_range.off = off;
					text_frag_range.len = len;
					text_frag_empty = empty;
					text_frag_rtl = rtl;
					reorder_text_frag = slim_false;
				}
			}
		} else {
			/* not text fragment */
			if (text_frag_pix != slim_pix_nil) {
				result = TPageEditor_ReorderTextFragment(self, text_frag_pix,
					&text_frag_range, text_frag_empty, text_frag_rtl, inout_line, inout_state, inout_info, &x);
				if (!result) {
					break;
				}
				text_frag_pix = slim_pix_nil;
				reorder_text_frag = slim_false;
			}

			switch (type) {
			case SLIM_EDITOR_TYPEID_IMAGE:
			case SLIM_EDITOR_TYPEID_CANVAS:
			case SLIM_EDITOR_TYPEID_INPUT:
			case SLIM_EDITOR_TYPEID_IFRAME:
			case SLIM_EDITOR_TYPEID_EMBED:
			case SLIM_EDITOR_TYPEID_PROGRESS:
			case SLIM_EDITOR_TYPEID_INLINEBLOCKMARK:
				TPageEditor_RecalcXOfOpenInlines(self, pix, inout_line->fStartItem, inout_info, &x);
				TPageEditor_RecalcXOfReplaced(self, pix, &x);
				TPageEditor_RecalcXOfCloseInlines(self, pix, inout_line->fStartItem, inout_line->fEndItem, inout_info, &x);
				break;
			case SLIM_EDITOR_TYPEID_MARKER:
				/*
				 * There are no open/close inlines surrounding a marker.
				 * So we don't need to recalculate X position of open/close inlines.
				 */
				TPageEditor_RecalcXOfMarker(self, inout_state, pix, rtl, &x);
				break;
			case SLIM_EDITOR_TYPEID_FLOATMARK:
			case SLIM_EDITOR_TYPEID_ABSOLUTEMARK:
			case SLIM_EDITOR_TYPEID_MARKERMARK:
			case SLIM_EDITOR_TYPEID_OPENINLINE:
			case SLIM_EDITOR_TYPEID_CLOSEINLINE:
			default:
				SLIM_ASSERT(slim_false);
				break;
			}
		}

		item_info[log_index].fFlag |= SLIM_EDITOR_BIDIITEM_REORDERED;
		prev_log_index = log_index;
	}

	if (!result) {
		return slim_false;
	}

	if (text_frag_pix != slim_pix_nil) {
		result = TPageEditor_ReorderTextFragment(self, text_frag_pix,
			&text_frag_range, text_frag_empty, text_frag_rtl, inout_line, inout_state, inout_info, &x);
		if (!result) {
			return slim_false;
		}
	}

	TPageEditor_ReorderEmptyItems(self, x, inout_info);

	return slim_true;
}

#define SLIM_EDITOR_BIDI_L_MASK	(SLIM_BIDI_TYPEFLAG_L   | \
								 SLIM_BIDI_TYPEFLAG_LRE | \
								 SLIM_BIDI_TYPEFLAG_LRO )

#define SLIM_EDITOR_BIDI_R_MASK	(SLIM_BIDI_TYPEFLAG_R   | \
								 SLIM_BIDI_TYPEFLAG_AL  | \
								 SLIM_BIDI_TYPEFLAG_AN  | \
								 SLIM_BIDI_TYPEFLAG_RLE | \
								 SLIM_BIDI_TYPEFLAG_RLO )

static slim_bool
TPageEditor_NeedToProcessBiDiAlgo(TPageEditor *self)
{
	TContent content;
	TPageOutline *outline;
	slim_int mime_type, lang;
	slim_bool result;

	result = slim_true;

	content = self->fPane->fContent;
	SLIM_ASSERT(content != slim_nil);

	outline = TPageEditor_PageOutline(self);
	SLIM_ASSERT(outline != slim_nil);

	mime_type = TContent_ContentType(content);
	lang = TPageOutline_OriginalLangSet(outline);

	if (mime_type == SLIM_MIME_TEXT_PLAIN) {
		switch (lang) {
		case SLIM_I18N_LANGSET_ARABIC:
		case SLIM_I18N_LANGSET_HEBREW:
		case SLIM_I18N_LANGSET_UNIVERSAL:
			result = slim_true;
			break;
		default:
			result = slim_false;
			break;
		}
	}

	return result;
}

static slim_bool
TPageEditor_NeedToReorderText(TPageEditor *self, TEditorBiDiInfo *in_info)
{
	/* Ugh!: Not implemented, yet... */
	return slim_true;
}

static slim_bool
TPageEditor_NeedToReorderLineItems(TPageEditor *self, TEditorBiDiInfo *in_info)
{
	if ((in_info->fBiDiLine.fBase.fFlag & (SLIM_BIDI_TEXTFLAG_ODD_LEVEL | SLIM_BIDI_TEXTFLAG_EVEN_LEVEL))
		== SLIM_BIDI_TEXTFLAG_EVEN_LEVEL) {
		/* Only even levels */
		return slim_false;
	}

	return slim_true;
}

slim_bool
TPageEditor_ReorderLine(TPageEditor *self, TEditorItem_Line *inout_line, TWordWrapState *inout_state,
						slim_bool *out_reordered)
{
	slim_bool result;
	slim_pix pix;
	slim_int err, chars;
	TEditorBiDiInfo info;

	SLIM_ASSERT(out_reordered != slim_nil);

	*out_reordered = slim_false;

	/* Checking whether we need to process the bidirectional algorithm or not. */
	if (!TPageEditor_NeedToProcessBiDiAlgo(self)) {
		return slim_true;
	}

	/* Count a number of characters in the line. */
	chars = TPageEditor_PrepareBiDiInfo(self, inout_line, inout_state, slim_nil);
	if (chars <= 0) {
		/*
		 * There are no characters in the line.
		 * It is not necessary to reorder line items in the line.
		 */
		return slim_true;
	}

	/* Initialize BiDi information, BiDi line and BiDi item info. */
	pix = TPageEditor_ParagraphNextItem(self, inout_line->fEndItem);
	err = TEditorBiDiInfo_Initialize(&info, inout_state, pix, chars);
	if (err != SLIM_E_OK) {
		return slim_false;
	}

	/* Set BiDi information. */
	err = TPageEditor_PrepareBiDiInfo(self, inout_line, inout_state, &info);
	if (err <= 0) {
		/*
		 * There are unsupported characters in the line.
		 * In this case, we don't reorder line items in the line.
		 */
		result = slim_true;
		goto end;
	}
	SLIM_ASSERT(err == chars);

	/* Checking whether we need to reorder the text or not. */
	if (!TPageEditor_NeedToReorderText(self, &info)) {
		/* Reordering line items is not needed. */
		result = slim_true;
		goto end;
	}

	/*
	 * Resolve embedding level of the BiDi characters in the BiDi text
	 * and reorder these characters.
	 */
	err = TPageEditor_ReorderBiDiText(self, inout_line, inout_state, &info);
	if (err != SLIM_E_OK) {
		result = slim_false;
		goto end;
	}

	/* Checking whether we need to reorder line items or not. */
	if (TPageEditor_NeedToReorderLineItems(self, &info)) {
		*out_reordered = slim_true;
		result = TPageEditor_ReorderLineItems(self, inout_line, inout_state, &info);
	} else {
		/*
		 * Embedding level of all characters in the line is even. In this case,
		 * we don't need to reorder line items.
		 */
		result = slim_true;
	}

end:
	TEditorBiDiInfo_Finalize(&info);
	return result;
}

static slim_bool
TPageEditor_CollectBGGapByRange(TPageEditor *self, slim_pix in_pix, slim_pix in_item_pix,
								slim_int in_left, slim_int in_right)
{
	slim_pix bggap_pix, after_this_pix;
	slim_pix left_bggap_pix, right_bggap_pix;
	slim_int cat, left, right, prev_right;
	TEditorItem *item;

	SLIM_ASSERT(in_item_pix != slim_pix_nil);

	left = in_right;
	right = left;

	item = TPageEditor_LocateItem(self, in_item_pix);
	switch (item->uObject.fType->fID) {
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
		if (item->uTextFragmentBase.fWidth > 0) {
			left = item->uTextFragmentBase.fX;
			right = item->uTextFragmentBase.fX + item->uTextFragmentBase.fWidth;
		}
		break;
	case SLIM_EDITOR_TYPEID_IMAGE:
	case SLIM_EDITOR_TYPEID_CANVAS:
	case SLIM_EDITOR_TYPEID_INPUT:
	case SLIM_EDITOR_TYPEID_IFRAME:
	case SLIM_EDITOR_TYPEID_EMBED:
	case SLIM_EDITOR_TYPEID_PROGRESS:
	case SLIM_EDITOR_TYPEID_INLINEBLOCKMARK:
		if (item->uReplaced.fRect.fWidth > 0) {
			left = item->uReplaced.fRect.fX;
			right = item->uReplaced.fRect.fX + item->uReplaced.fRect.fWidth;
		}
		break;
	case SLIM_EDITOR_TYPEID_OPENINLINE:
	case SLIM_EDITOR_TYPEID_CLOSEINLINE:
		if (item->uInlineBase.fRect.fWidth > 0) {
			left = item->uInlineBase.fRect.fX;
			right = item->uInlineBase.fRect.fX + item->uInlineBase.fRect.fWidth;
		}
		break;
	case SLIM_EDITOR_TYPEID_FLOATMARK:
	case SLIM_EDITOR_TYPEID_ABSOLUTEMARK:
	case SLIM_EDITOR_TYPEID_MARKER:
	case SLIM_EDITOR_TYPEID_MARKERMARK:
	default:
		break;
	}
	TPageEditor_UnlocateItem(self, in_item_pix);

	if (right <= in_left || in_right <= left) {
		return slim_true;
	}

	SLIM_ASSERT(left < right);

	left -= in_left;
	right -= in_left;

	cat = 0;
	prev_right = SLIM_INT_MIN;
	bggap_pix = TPageEditor_FirstChild(self, in_pix);
	after_this_pix = left_bggap_pix = right_bggap_pix = slim_pix_nil;
	while (bggap_pix != slim_pix_nil && cat < 2) {
		item = TPageEditor_LocateItem(self, bggap_pix);
		if (item->uInlineBGGap.fRight < left) {
			if (after_this_pix == slim_pix_nil ||
				item->uInlineBGGap.fRight > prev_right) {
				prev_right = item->uInlineBGGap.fRight;
				after_this_pix = bggap_pix;
			}
		} else if (item->uInlineBGGap.fRight == left) {
			SLIM_ASSERT(left_bggap_pix == slim_pix_nil);
			item->uInlineBGGap.fRight = right;
			cat++;
			left_bggap_pix = bggap_pix;
		} else if (item->uInlineBGGap.fLeft == right) {
			SLIM_ASSERT(right_bggap_pix == slim_pix_nil);
			item->uInlineBGGap.fLeft = left;
			cat++;
			right_bggap_pix = bggap_pix;
		}
		TPageEditor_UnlocateItem(self, bggap_pix);

		bggap_pix = TPageEditor_NextItem(self, bggap_pix);
	}

	if (cat > 0) {
		SLIM_ASSERT(cat <= 2);
		if (cat == 2 && left_bggap_pix != slim_pix_nil && right_bggap_pix != slim_pix_nil) {
			/* Concatinate inline BG gaps. */
			item = TPageEditor_LocateItem(self, right_bggap_pix);
			right = item->uInlineBGGap.fRight;
			TPageEditor_UnlocateItem(self, right_bggap_pix);
			item = TPageEditor_LocateItem(self, left_bggap_pix);
			item->uInlineBGGap.fRight = right;
			TPageEditor_UnlocateItem(self, left_bggap_pix);
			TPageEditor_RemoveItem(self, right_bggap_pix);
		}
		return slim_true;
	}

	bggap_pix = TPageEditor_NewInlineBGGap(self, left, right);
	if (bggap_pix == slim_pix_nil) {
		return slim_false;
	}
	TPageEditor_ChainChildAfter(self, in_pix, after_this_pix, bggap_pix);

	return slim_true;
}

static slim_bool
TPageEditor_CollectBGGapsByRange(TPageEditor *self, slim_pix in_pix, slim_pix in_start_pix, slim_pix in_end_pix,
								 slim_pix in_left_pix, slim_pix in_right_pix, slim_int in_left, slim_int in_right)
{
	slim_pix pix;

	SLIM_ASSERT(in_start_pix != slim_pix_nil);
	SLIM_ASSERT(in_end_pix != slim_pix_nil);

	if (in_left_pix != slim_pix_nil) {
		pix = in_left_pix;
		for (;;) {
			if (!TPageEditor_CollectBGGapByRange(self, in_pix, pix, in_left, in_right)) {
				return slim_false;
			}
			if (pix == in_start_pix) {
				break;
			}
			pix = TPageEditor_ParagraphPrevItem(self, pix);
		}
	}

	if (in_right_pix != slim_pix_nil) {
		pix = in_right_pix;
		for (;;) {
			if (!TPageEditor_CollectBGGapByRange(self, in_pix, pix, in_left, in_right)) {
				return slim_false;
			}
			if (pix == in_end_pix) {
				break;
			}
			pix = TPageEditor_ParagraphNextItem(self, pix);
		}
	}

	return slim_true;
}

slim_bool
TPageEditor_CollectBGGaps(TPageEditor *self, TEditorItem_Line *in_line)
{
	slim_bool ok;
	slim_pix pix, start_pix, end_pix;
	slim_pix left_pix, right_pix;
	slim_pix close_inline_pix;
	slim_int left, right;
	TEditorItem *item;

	start_pix = in_line->fStartItem;
	end_pix = in_line->fEndItem;

	pix = start_pix;

	/* Skip line BG marks. */
	while (TPageEditor_ItemTypeID(self, pix) == SLIM_EDITOR_TYPEID_LINEBGMARK) {
		if (pix == end_pix) {
			return slim_true;
		}

		pix = TPageEditor_ParagraphNextItem(self, pix);
	}

	/* Collect BG gaps of all close inline BG marks. */
	while (TPageEditor_ItemTypeID(self, pix) == SLIM_EDITOR_TYPEID_CLOSEINLINEBGMARK) {
		item = TPageEditor_LocateItem(self, pix);
		SLIM_ASSERT(item->uCloseInlineBGMark.fCloseInline != slim_pix_nil);
		right_pix = item->uCloseInlineBGMark.fCloseInline;
		TPageEditor_UnlocateItem(self, pix);

		item = TPageEditor_LocateItem(self, right_pix);
		SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_CLOSEINLINE);
		SLIM_ASSERT(item->uCloseInline.fBGLeft == 0);
		right = item->uCloseInline.fRect.fX + item->uCloseInline.fRect.fWidth;
		TPageEditor_UnlocateItem(self, right_pix);

		if (right_pix != end_pix) {
			right_pix = TPageEditor_ParagraphNextItem(self, right_pix);
			ok = TPageEditor_CollectBGGapsByRange(
				self, pix, start_pix, end_pix, start_pix, right_pix, 0, right);
			if (!ok) {
				return slim_false;
			}
		}

		if (pix == end_pix) {
			return slim_true;
		}

		pix = TPageEditor_ParagraphNextItem(self, pix);
	}

	/* Collect BG gaps of all open inlines. */
	start_pix = pix;
	for (;;) {
		item = TPageEditor_LocateItem(self, pix);
		if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_OPENINLINE) {
			left = item->uOpenInline.fRect.fX;
			if (item->uOpenInline.fBGRight != SLIM_INT_MIN) {
				right = item->uOpenInline.fBGRight;
			} else {
				right = item->uOpenInline.fRect.fX + item->uOpenInline.fRect.fWidth;
			}
			SLIM_ASSERT(left <= right);
		} else {
			left = right = 0;
		}

		left_pix = right_pix = slim_pix_nil;
		if (left != right) {
			SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_OPENINLINE);
			close_inline_pix = item->uOpenInline.fCloseInline;

			if (pix != start_pix) {
				left_pix = TPageEditor_ParagraphPrevItem(self, pix);
			}

			if (close_inline_pix != slim_pix_nil) {
				SLIM_ASSERT(TPageEditor_ItemTypeID(self, close_inline_pix) == SLIM_EDITOR_TYPEID_CLOSEINLINE);
				right_pix = pix;
				while (right_pix != end_pix) {
					right_pix = TPageEditor_ParagraphNextItem(self, right_pix);
					if (right_pix == close_inline_pix) {
						break;
					}
				}
				if (right_pix == end_pix) {
					right_pix = slim_pix_nil;
				} else {
					right_pix = TPageEditor_ParagraphNextItem(self, right_pix);
				}
			}
		}
		TPageEditor_UnlocateItem(self, pix);

		if (left_pix != slim_pix_nil || right_pix != slim_pix_nil) {
			ok = TPageEditor_CollectBGGapsByRange(
				self, pix, start_pix, end_pix, left_pix, right_pix, left, right);
			if (!ok) {
				return slim_false;
			}
		}

		if (pix == end_pix) {
			break;
		}

		pix = TPageEditor_ParagraphNextItem(self, pix);
	}

	return slim_true;
}

#endif /* SLIM_CONFIG_USE_BIDI */
