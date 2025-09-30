/*
	slim_editor_debug.c
	Copyright(c) 2007-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#ifdef SLIM_CONFIG_EDITOR_DEBUG_DUMPTREE

#define DUMP_RECT(r)	(r).fX, (r).fY, (r).fWidth, (r).fHeight
#define DUMP_EDGE(e)	(e)[0], (e)[1], (e)[2], (e)[3]
#define DUMP_AXES(e)	(e)[0], (e)[1]

static void
dump_edge(slim_byte *in_end_table, slim_bool in_end, slim_int in_depth, PageEditor_DebugDumpTreeProc in_write_proc, slim_opaque in_aux)
{
	slim_int i;
	slim_bool b;

	if (in_depth <= 0) {
		return ;
	}
	i = in_depth - 1;
	if (i < 256 * 8) {
		if (in_end) {
			in_end_table[i >> 3] |= 1 << (i & 7);
		} else {
			in_end_table[i >> 3] &= ~(1 << (i & 7));
		}
	}
	for (i = 0; i < in_depth; i++) {
		if (i >= 256 * 8) {
			b = slim_true;
		} else {
			b = in_end_table[i >> 3] & (1 << (i & 7));
		}
		if (i == in_depth - 1) {
			if (b) {
				(*in_write_proc)(in_aux, "`---");
			} else {
				(*in_write_proc)(in_aux, "+---");
			}
		} else {
			if (b) {
				(*in_write_proc)(in_aux, "    ");
			} else {
				(*in_write_proc)(in_aux, "|   ");
			}
		}
	}
}

static void
dump_text(slim_char *in_s, slim_int in_len, PageEditor_DebugDumpTreeProc in_write_proc, slim_opaque in_aux)
{
	slim_split_ss ss[2];
	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	while (ss[0].len > 0) {
		slim_splboth_delim(ss, SLIM_T("\n\r"));
		(*in_write_proc)(in_aux, "%.*s", ss[1].len, ss[1].s);
	}
}

static void
dump_block_style(TPageEditor *self, TEditorItem_Block *in_block, PageEditor_DebugDumpTreeProc in_write_proc, slim_opaque in_aux, slim_int in_depth, slim_byte *in_end_table, slim_bool in_end)
{
	slim_int left, right, top, bottom;
	TEditorBlockInfoEx *in_block_info_ex;
	slim_int depth = in_depth;

	left = right = top = bottom = 0;
	if (in_block->fInfoEx) {
		in_block_info_ex = TPageEditor_LocateItem(self, in_block->fInfoEx);
		left = in_block_info_ex->fUnderhangWidth; right = in_block_info_ex->fOverhangWidth;
		top = in_block_info_ex->fUnderhangHeight; bottom = in_block_info_ex->fOverhangHeight;
		TPageEditor_UnlocateItem(self, in_block->fInfoEx);
	}

	/* Child */
	depth++;
	dump_edge(in_end_table, in_end, depth, in_write_proc, in_aux);
	(*in_write_proc)(in_aux, "Block rect(%d, %d, %d, %d), hang[L=%d;R=%d;T=%d;B=%d]\n", DUMP_RECT(in_block->fRect), left, right, top, bottom);

	/* Grandchild */
	depth++;
	dump_edge(in_end_table, slim_false, depth, in_write_proc, in_aux);
	(*in_write_proc)(in_aux, "element %x\n", in_block->fElement);

	dump_edge(in_end_table, slim_false, depth, in_write_proc, in_aux);
	(*in_write_proc)(in_aux, "BlockStyle: width %d, Mgn(%d, %d, %d, %d)\n",
		in_block->fStyle.fWidth, DUMP_EDGE(in_block->fStyle.fMargin));

	if (in_block->fStyleEx) {
		TEditorStyle_BlockEx *in_block_ex = TEditorStyleExVarBag_LocateItem(&self->fVarBag, in_block->fStyleEx);
		dump_edge(in_end_table, slim_false, depth, in_write_proc, in_aux);
		(*in_write_proc)(in_aux, "Block StyleEx: (%x) TextAlign %d, BDWidth(%d, %d, %d, %d), Pad(%d, %d, %d, %d), clear %d, text indent %d, "
			"height %d, MaxWidth %d, MinWidth %d, MaxHeight %d, MinHeight %d, OrgHeight %d, RelX %d, RelY %d, UseCount %d\n",
			in_block->fStyleEx, in_block_ex->fTextAlign, DUMP_EDGE(in_block_ex->fBorderWidth), DUMP_EDGE(in_block_ex->fPadding), in_block_ex->fClear, in_block_ex->fTextIndent,
			in_block_ex->fHeight, in_block_ex->fMaxWidth, in_block_ex->fMinWidth, in_block_ex->fMaxHeight, in_block_ex->fMinHeight, in_block_ex->fOriginHeight,
			in_block_ex->fRelX, in_block_ex->fRelY, in_block_ex->fBase.fUseCount);
		TEditorStyleExVarBag_UnlocateItem(&self->fVarBag, in_block->fStyleEx);
	}

	dump_edge(in_end_table, in_block->fDisplayStyleEx == slim_nil, depth, in_write_proc, in_aux);
	(*in_write_proc)(in_aux, "Block Display:\n");

	if (in_block->fDisplayStyleEx) {
		TEditorStyle_BlockDisplayEx *in_block_ex = TEditorStyleExVarBag_LocateItem(&self->fVarBag, in_block->fDisplayStyleEx);
		dump_edge(in_end_table, slim_true, depth, in_write_proc, in_aux);
#ifdef SLIM_CONFIG_DEBUG
		(*in_write_proc)(in_aux, "Block DisplayEx: (%x)  BGColor %x, BGAttachment %d, BGImg %x, BGPos(%d, %d), BGRep %d, "
			"BDCol(%x, %x, %x, %x), BDStyle(%d, %d, %d, %d), Clip(%d, %d, %d, %d), Visibility %d, UseCount %d\n", 
			in_block->fDisplayStyleEx, in_block_ex->fBackgroundColor, in_block_ex->fBackgroundAttachment, in_block_ex->fBackgroundImage, DUMP_AXES(in_block_ex->fBackgroundPosition),	
			in_block_ex->fBackgroundRepeat, 
			DUMP_EDGE(in_block_ex->fBorderColor), DUMP_EDGE(in_block_ex->fBorderStyle), DUMP_EDGE(in_block_ex->fClip),
			in_block_ex->fVisibility, in_block_ex->fBase.fUseCount);
#else
		(*in_write_proc)(in_aux, "Block DisplayEx: (%x) BGAttachment %d, BGImg %x, BGPos(%d, %d), BGRep %d, "
			"BDCol(%x, %x, %x, %x), BDStyle(%d, %d, %d, %d), Clip(%d, %d, %d, %d), Visibility %d\n", 
			in_block->fDisplayStyleEx, in_block_ex->fBackgroundAttachment, in_block_ex->fBackgroundImage, DUMP_AXES(in_block_ex->fBackgroundPosition),	
			in_block_ex->fBackgroundRepeat, 
			DUMP_EDGE(in_block_ex->fBorderColor), DUMP_EDGE(in_block_ex->fBorderStyle), DUMP_EDGE(in_block_ex->fClip),
			in_block_ex->fVisibility);
#endif
		TEditorStyleExVarBag_UnlocateItem(&self->fVarBag, in_block->fDisplayStyleEx);
	}
}

static void
dump_floatbanad(TPageEditor *self, TEditorItem_FloatBase *in_base, PageEditor_DebugDumpTreeProc in_write_proc, slim_opaque in_aux, slim_int in_depth, slim_byte *in_end_table, slim_bool in_end)
{
	TEditorItem_FloatBand *band;
	slim_pix float_pix, next_pix;
	slim_int depth = in_depth;

	/* Child */
	depth++;
	dump_edge(in_end_table, in_end, depth, in_write_proc, in_aux);
	(*in_write_proc)(in_aux, "FloatBandRoot\n");

	/* Grandchild */
	depth++;
	float_pix = TPageEditor_FirstChild(self, in_base->fFloatBand);
	while (float_pix) {
		band = TPageEditor_LocateItem(self, float_pix);
		next_pix = TPageEditor_NextItem(self, float_pix);
		dump_edge(in_end_table, next_pix == slim_nil, depth, in_write_proc, in_aux);
		(*in_write_proc)(in_aux, "FloatBand (%x) %x L=%d R=%d T=%d H=%d\n", float_pix, band->fBandFlag,
			band->fLeft, band->fRight, band->fTop, band->fHeight);
		TPageEditor_UnlocateItem(self, float_pix);
		float_pix = next_pix;
	}
}

static void
dump_inline_style(TPageEditor *self, TEditorItem_Inline *in_inline_item, PageEditor_DebugDumpTreeProc in_write_proc, slim_opaque in_aux, slim_int in_depth, slim_byte *in_end_table, slim_bool in_end)
{
	slim_int depth = in_depth;
	slim_bool end;
	
	/* Child */
	depth++;
	dump_edge(in_end_table, slim_false, depth, in_write_proc, in_aux);
	(*in_write_proc)(in_aux, "element %x, context %x\n", in_inline_item->fElement, in_inline_item->fInlineContext);

	dump_edge(in_end_table, slim_false, depth, in_write_proc, in_aux);
	(*in_write_proc)(in_aux, "Inline Style: \n");

	if (in_inline_item->fStyleEx) {
		TEditorStyle_InlineEx *inline_ex = TEditorStyleExVarBag_LocateItem(&self->fVarBag, in_inline_item->fStyleEx);
		slim_char direction_style, bidi_style;
		dump_edge(in_end_table, slim_false, depth, in_write_proc, in_aux);
		if (inline_ex->fDirection == SLIM_STYLE_ENUM_RTL) {
			direction_style = SLIM_C('r');
		} else {
			direction_style = SLIM_C('l');
		}
		if (inline_ex->fUnicodeBidi == SLIM_STYLE_ENUM_EMBED) {
			bidi_style = SLIM_C('e');
		} else if (inline_ex->fUnicodeBidi == SLIM_STYLE_ENUM_BIDI_OVERRIDE) {
			bidi_style = SLIM_C('o');
		} else {
			bidi_style = SLIM_C('n');
		}
		(*in_write_proc)(in_aux, "Inline StyleEx: (%x) , aws font %x, line height %d, page font %x, ascent %d, descent %d, V %d, VAlignEnum %d, VAlignPx %d, MgnL %d, MgnR %d, BorderL %d, "
			"BorderR %d, PadL %d, PadR %d, WhiteSp %d, LetterSp %d, WordSp %d, "
			"Width %d, Height %d, RelX %d, RelY %d, Dir %c, Bidi %c, UseConunt %d\n",
			in_inline_item->fStyleEx, inline_ex->fAWSFont, inline_ex->fLineHeight,
			inline_ex->fPageFont, inline_ex->fAscent, inline_ex->fDescent, inline_ex->fV, 
			inline_ex->fVerticalAlignEnum, inline_ex->fVerticalAlignPx, inline_ex->fMargin[SLIM_STYLE_LEFT], 
			inline_ex->fMargin[SLIM_STYLE_RIGHT], inline_ex->fBorderWidth[SLIM_STYLE_LEFT], inline_ex->fBorderWidth[SLIM_STYLE_RIGHT],
			inline_ex->fPadding[SLIM_STYLE_LEFT], inline_ex->fPadding[SLIM_STYLE_RIGHT],
			inline_ex->fWhiteSpace, inline_ex->fLetterSpacing, inline_ex->fWordSpacing,
			inline_ex->fWidth, inline_ex->fHeight, inline_ex->fRelX, inline_ex->fRelY,
			direction_style, bidi_style, inline_ex->fBase.fUseCount);
		TEditorStyleExVarBag_UnlocateItem(&self->fVarBag, in_inline_item->fStyleEx);
	}

	end = (in_inline_item->fDisplayStyleEx == slim_nil) && (in_inline_item->fParagraphItem == slim_nil);
	dump_edge(in_end_table, end, depth, in_write_proc, in_aux);
	(*in_write_proc)(in_aux, "Inline Display: color %x, ul color %x, text decor %d\n", in_inline_item->fDisplayStyle.fColor, 
		in_inline_item->fDisplayStyle.fUnderlineColor, in_inline_item->fDisplayStyle.fTextDecor);

	if (in_inline_item->fDisplayStyleEx) {
		TEditorStyle_InlineDisplayEx *inline_ex = TEditorStyleExVarBag_LocateItem(&self->fVarBag, in_inline_item->fDisplayStyleEx);
		end = in_inline_item->fParagraphItem == slim_nil;
		dump_edge(in_end_table, end, depth, in_write_proc, in_aux);
		(*in_write_proc)(in_aux, "Inline DisplayEx: (%x) BGAttachment %d, BGCol %x, BGImg %x, BGPos(%d, %d), BGRep %d, "
			"BDCol(%x, %x, %x, %x), BDStyle(%d, %d, %d, %d), "
			"OverLCol %x, LineThruCol %x, Visibility %d, UseCount %d\n", in_inline_item->fDisplayStyleEx, inline_ex->fBackgroundAttachment, inline_ex->fBackgroundColor,
			inline_ex->fBackgroundImage, DUMP_AXES(inline_ex->fBackgroundPosition),
			inline_ex->fBackgroundRepeat, DUMP_EDGE(inline_ex->fBorderColor), DUMP_EDGE(inline_ex->fBorderStyle),
			inline_ex->fOverlineColor, inline_ex->fLineThroughColor, inline_ex->fVisibility, inline_ex->fBase.fUseCount);
		TEditorStyleExVarBag_UnlocateItem(&self->fVarBag, in_inline_item->fDisplayStyleEx);
	}

	if (in_inline_item->fParagraphItem) {
		dump_edge(in_end_table, slim_true, depth, in_write_proc, in_aux);
#ifdef SLIM_CONFIG_DEBUG
		{
			TEditorItem *para_item = TPageEditor_LocateItem(self, in_inline_item->fParagraphItem);
			(*in_write_proc)(in_aux, "Paragraph Item: %s (%x)\n", para_item->uObject.fType->fDebugName, in_inline_item->fParagraphItem);
			TPageEditor_UnlocateItem(self, in_inline_item->fParagraphItem);
		}
#else
		(*in_write_proc)(in_aux, "Paragraph Item: (%x)\n", in_inline_item->fParagraphItem);
#endif
	}
}

static void 
TPageEditor_DumpBox(TPageEditor *self, slim_pix in_pix, PageEditor_DebugDumpTreeProc in_write_proc, slim_opaque in_aux, slim_int in_depth, 	slim_byte *end_table, slim_bool in_inline_end)
{
	TPageOutlineTraverse trav;
	slim_pix pix;
	slim_int id, depth, dir;
	slim_bool end;
	slim_char *s;
	slim_bool dump_inline;
	slim_pix inline_pix;
	slim_int off, len;
	TEditorItem *editor_item;
	TPageOutline *outline = TPageEditor_PageOutline(self);
	slim_char indication[2];
	slim_bool first_flg = slim_true;

	TPageEditorTraverse_Initialize(&trav, in_pix, SLIM_DOWN);
	depth = in_depth;
	for (;;) {
		if (TPageEditorTraverse_Visited(&trav, in_pix, SLIM_UP)) {
			break;
		}
		depth += TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		if (dir == SLIM_UP) {
			continue;
		}
		end = TPageEditor_NextItem(self, pix) == slim_pix_nil;
		editor_item = TPageEditor_LockItem(self, pix);
		id = editor_item->uObject.fType->fID;
		if (first_flg) {
			first_flg = slim_false;
			end = in_inline_end;
		}
		dump_edge(end_table, end, depth, in_write_proc, in_aux);

		indication[1] = SLIM_C('\0');
		switch (id) {
		case SLIM_EDITOR_TYPEID_LINEROOT:
		case SLIM_EDITOR_TYPEID_TABLE:
		case SLIM_EDITOR_TYPEID_TCELL:
		case SLIM_EDITOR_TYPEID_TCOLGROUP:
			indication[0] = SLIM_C('/');	/* TVIS_BOLD */
			break;
		case SLIM_EDITOR_TYPEID_LINE:
		case SLIM_EDITOR_TYPEID_INLINE:
			indication[0] = SLIM_C('\0');	/* NONE */
			break;
		default:
			indication[0] = SLIM_C('*');	/* TVIS_BOLD | TVIS_EXPANDED */
			break;
		}
		(*in_write_proc)(in_aux, "%s", indication);

#ifdef SLIM_CONFIG_DEBUG
		(*in_write_proc)(in_aux, "%s %s ", editor_item->uObject.fType->fDebugName, editor_item->uObject.fDebugName);
#endif
		(*in_write_proc)(in_aux, "(%x) ", pix);

		dump_inline = slim_false;
		inline_pix = slim_pix_nil;
		switch (id) {
		case SLIM_EDITOR_TYPEID_CONTEXT:
		case SLIM_EDITOR_TYPEID_FLOATCONTEXT:
		case SLIM_EDITOR_TYPEID_BLOCKCONTEXT:
		case SLIM_EDITOR_TYPEID_INLINECONTEXT:
			{
				TEditorItem_ContextBase *context = &editor_item->uContextBase;
				slim_char *z_type;
				switch ((context->fContextFlag & SLIM_EDITOR_CONTEXT_ZMASK)) {
				case SLIM_EDITOR_CONTEXT_Z_NONE:
					z_type = SLIM_T("none"); break;
				case SLIM_EDITOR_CONTEXT_Z_AUTO:
					z_type = SLIM_T("auto"); break;
				case SLIM_EDITOR_CONTEXT_Z_FLOAT:
					z_type = SLIM_T("float"); break;
				default:
					z_type = SLIM_T("???"); break;
				}
				switch (id) {
				case SLIM_EDITOR_TYPEID_CONTEXT:
					(*in_write_proc)(in_aux, ", zOrder %d, zType [%s], opacity %01d.%03d, element %x, scroll %x, FB %x\n",
						context->fZOrder, z_type,
						SLIM_DECIMAL_FIXED_POINT_INT(context->fOpacity), SLIM_DECIMAL_FIXED_POINT_FRAC(context->fOpacity),
						context->fElementPix, context->fScrollPix, editor_item->uContext.fFloatBase);
					break;
				case SLIM_EDITOR_TYPEID_FLOATCONTEXT:
					(*in_write_proc)(in_aux, ", zOrder %d, zType [%s], opacity %01d.%03d, element %x, scroll %x, FB %x\n",
						context->fZOrder, z_type,
						SLIM_DECIMAL_FIXED_POINT_INT(context->fOpacity), SLIM_DECIMAL_FIXED_POINT_FRAC(context->fOpacity),
						context->fElementPix, context->fScrollPix, editor_item->uFloatContext.fFloatBase);
					break;
				case SLIM_EDITOR_TYPEID_BLOCKCONTEXT:
					(*in_write_proc)(in_aux, ", zOrder %d, zType [%s], opacity %01d.%03d, element %x, scroll %x, block %x\n",
						context->fZOrder, z_type,
						SLIM_DECIMAL_FIXED_POINT_INT(context->fOpacity), SLIM_DECIMAL_FIXED_POINT_FRAC(context->fOpacity),
						context->fElementPix, context->fScrollPix, editor_item->uBlockContext.fBlockPix);
					break;
				case SLIM_EDITOR_TYPEID_INLINECONTEXT:
					{
						TEditorItem_InlineContext *inline_context = &editor_item->uInlineContext;
						(*in_write_proc)(in_aux, ", zOrder %d, zType [%s], opacity %01d.%03d, element %x, scroll %x, block %x, inline %x, BoundRect [%d %d %d %d]\n",
							context->fZOrder, z_type,
							SLIM_DECIMAL_FIXED_POINT_INT(context->fOpacity), SLIM_DECIMAL_FIXED_POINT_FRAC(context->fOpacity),
							context->fElementPix, context->fScrollPix, inline_context->fBlockPix, inline_context->fInlinePix,
							DUMP_RECT(inline_context->fBoundRect));
					}
					break;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
				default:
					SLIM_ASSERT(slim_false);
					break;
#endif
				}
			}
			break;
		case SLIM_EDITOR_TYPEID_FLOATBASE:
			{
				TEditorItem_FloatBase *base = &editor_item->uFloatBase;
				(*in_write_proc)(in_aux, ", Context %x, Flag %x, FloatBand %x, Mark %x, X %d, Y %d, RelTo %x, ToX %x, ToY %x\n",
					base->fContext, base->fFlag, base->fFloatBand, base->fMark, base->fX, base->fY, base->fCoordRelativeTo,
					base->fCoordRelativeToX, base->fCoordRelativeToY);
				dump_floatbanad(self, base, in_write_proc, in_aux, depth, end_table, TPageEditor_FirstChild(self, pix) == slim_pix_nil);
			}
			break;
		case SLIM_EDITOR_TYPEID_FLOATMARK:
			{
				TEditorItem_FloatMark *mark = &editor_item->uFloatMark;
				(*in_write_proc)(in_aux, ", FB %x, Align %d, Flag %x, MinW %d, MaxW %d\n", mark->fFloatBase, mark->fAlign, mark->fFloatMarkFlag, mark->fMinWidth, mark->fMaxWidth);
			}
			break;
		case SLIM_EDITOR_TYPEID_INLINEBLOCKMARK:
			{
				TEditorItem_InlineBlockMark *mark = &editor_item->uInlineBlockMark;
				(*in_write_proc)(in_aux, ", FB %x, Rect(%d, %d, %d, %d), MinW %d, MaxW %d\n", mark->fFloatBase, DUMP_RECT(mark->fRect), mark->fMinWidth, mark->fMaxWidth);
				inline_pix = mark->fInline;
				dump_inline = slim_true;
			}
			break;
		case SLIM_EDITOR_TYPEID_ABSOLUTEMARK:
			{
				TEditorItem_AbsoluteMark *mark = &editor_item->uAbsoluteMark;
				(*in_write_proc)(in_aux, ", FB %x X %d, Y %d, DFMark %x, MinW %d, MaxW %d\n", mark->fFloatBase, mark->fX, mark->fY, mark->fDelayedFormatMark, mark->fMeasureMinWidth, mark->fMeasureMaxWidth);
			}
			break;
		case SLIM_EDITOR_TYPEID_DELAYEDFORMATMARK:
			{
				TEditorItem_DelayedFormatMark *mark = &editor_item->uDelayedFormatMark;
				(*in_write_proc)(in_aux, ", Context %x\n", mark->fContext);
			}
			break;
		case SLIM_EDITOR_TYPEID_BLOCK:
			{
				TEditorItem_Block *block = &editor_item->uBlock;
				(*in_write_proc)(in_aux, ", type %d, flag %x\n", block->fBlockType, block->fBlockFlag);
				dump_block_style(self, block, in_write_proc, in_aux, depth, end_table, TPageEditor_FirstChild(self, pix) == slim_pix_nil);
				inline_pix = block->fAnonInline;
				dump_inline = slim_true;
			}
			break;
		case SLIM_EDITOR_TYPEID_TEXT:
			{
				TEditorItem_Text *text = &editor_item->uText;
				TEditorItem_TextNode *text_node;
				text_node = TPageEditor_LocateItem(self, text->fTextNode);
				off = text_node->fText.off;
				len = text_node->fText.len;
				TPageEditor_UnlocateItem(self, text->fTextNode);
				(*in_write_proc)(in_aux, ", (O:%d:%d), \"", off, len);
				s = TPageOutline_LockContentString(outline, off);
				dump_text(s, len, in_write_proc, in_aux);
				TPageOutline_UnlockContentString(outline);
				(*in_write_proc)(in_aux, "\"\n");
				inline_pix = text->fInline;
				dump_inline = slim_true;
			}
			break;
		case SLIM_EDITOR_TYPEID_TRANSFORMEDTEXT:
			{
				TEditorItem_TransformedText *text = &editor_item->uTransformedText;
				off = text->fText.off;
				len = text->fText.len;
				(*in_write_proc)(in_aux, ", (E:%d:%d), \"", off, len);
				s = TPageEditor_LockContentString(self, off);
				dump_text(s, len, in_write_proc, in_aux);
				TPageEditor_UnlockContentString(self);
				(*in_write_proc)(in_aux, "\"\n");
				inline_pix = text->fInline;
				dump_inline = slim_true;
			}
			break;
		case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
		case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
			{
				TEditorItem_TextFragment *text_frag = &editor_item->uTextFragment;

				if (text_frag->fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR) {
					(*in_write_proc)(in_aux, ", (E:%d:%d)(%d, %d, %d, %d), \"", text_frag->fText.off, text_frag->fText.len, DUMP_RECT(*text_frag));
					s = TPageEditor_LockContentString(self, text_frag->fText.off);
					dump_text(s, text_frag->fText.len, in_write_proc, in_aux);
					TPageEditor_UnlockContentString(self);
				} else {
					(*in_write_proc)(in_aux, ", (O:%d:%d)(%d, %d, %d, %d), \"", text_frag->fText.off, text_frag->fText.len, DUMP_RECT(*text_frag));
					s = TPageOutline_LockContentString(outline, text_frag->fText.off);
					dump_text(s, text_frag->fText.len, in_write_proc, in_aux);
					TPageOutline_UnlockContentString(outline);
				}
				(*in_write_proc)(in_aux, "\"\n");
				dump_inline = slim_false;
			}
			break;
		case SLIM_EDITOR_TYPEID_LINEBREAK:
			{
				TEditorItem_LineBreak *line = &editor_item->uLineBreak;
				(*in_write_proc)(in_aux, ", clear %d\n", line->fClear);
				inline_pix = line->fInline;
				dump_inline = slim_true;
			}
			break;
		case SLIM_EDITOR_TYPEID_PARAGRAPH:
			{
				TEditorItem_Paragraph *para = &editor_item->uParagraph;
				TEditorParagraphInfoEx *para_info_ex;
				slim_int left, right, top, bottom, max_line_top, max_line_bottom;
				left = right = top = bottom = max_line_top = max_line_bottom = 0;
				if (para->fInfoEx) {
					para_info_ex = TPageEditor_LocateItem(self, para->fInfoEx);
					left = para_info_ex->fUnderhangWidth; right = para_info_ex->fOverhangWidth;
					top = para_info_ex->fUnderhangHeight; bottom = para_info_ex->fOverhangHeight;
					max_line_top = para_info_ex->fMaxLineUnderhangHeight;
					max_line_bottom = para_info_ex->fMaxLineOverhangHeight;
					TPageEditor_UnlocateItem(self, para->fInfoEx);
				}
				(*in_write_proc)(in_aux, ", Rect(%d, %d, %d, %d), hang[L=%d;R=%d;T=%d;B=%d;LT=%d;LB=%d], line list %x, flag %08X\n",
					DUMP_RECT(para->fRect), left, right, top, bottom, max_line_top, max_line_bottom, para->fLineList, para->fParaFlag);
				inline_pix = para->fLineList;
				dump_inline = slim_true;
			}
			break;
		case SLIM_EDITOR_TYPEID_LINEROOT:
			/* state:TVIS_BOLD */
			(*in_write_proc)(in_aux, "\n");
			break;
		case SLIM_EDITOR_TYPEID_LINE:
			/* state:NONE */
			{
				TEditorItem_Line *line = &editor_item->uLine;
				(*in_write_proc)(in_aux, ", Rect(%d, %d, %d, %d), start %x, end %x\n",
					DUMP_RECT(line->fRect), line->fStartItem, line->fEndItem);
			}
			break;
		case SLIM_EDITOR_TYPEID_INLINE:
			/* state:NONE */
			SLIM_ASSERT(in_depth != 0);
			(*in_write_proc)(in_aux, "\n");
			dump_inline_style(self, &editor_item->uInline, in_write_proc, in_aux, depth, end_table, TPageEditor_FirstChild(self, pix) == slim_pix_nil);
			TPageEditor_UnlockItem(self, pix);
			return; /* skip children */
		case SLIM_EDITOR_TYPEID_FRAMESET:
			{
				TEditorItem_FrameSet *frameset = &editor_item->uFrameSet;
				(*in_write_proc)(in_aux, ", page frameset %x\n", frameset->fPageFrameSet);
			}
			break;
		case SLIM_EDITOR_TYPEID_FRAME:
			{
				TEditorItem_Frame *frame = &editor_item->uFrame;
				(*in_write_proc)(in_aux, ", page frame %x\n", frame->fPageFrame);
			}
			break;
		case SLIM_EDITOR_TYPEID_IFRAME:
			{
				TEditorItem_IFrame *frame = &editor_item->uIFrame;
				(*in_write_proc)(in_aux, ", Rect(%d, %d, %d, %d), page frame %x\n", DUMP_RECT(frame->fRect), frame->fPageFrame);
				inline_pix = frame->fInline;
				dump_inline = slim_true;
			}
			break;
		case SLIM_EDITOR_TYPEID_IMAGE:
			{
				TEditorItem_Image *image = &editor_item->uImage;
				(*in_write_proc)(in_aux, ", Rect(%d, %d, %d, %d), page image %x\n", DUMP_RECT(image->fRect), image->fPageImage);
				inline_pix = image->fInline;
				dump_inline = slim_true;
			}
			break;
#ifdef SLIM_CONFIG_USE_CANVAS
		case SLIM_EDITOR_TYPEID_CANVAS:
			{
				TEditorItem_Canvas *canvas = &editor_item->uCanvas;
				(*in_write_proc)(in_aux, ", Rect(%d, %d, %d, %d), page canvas %x\n", DUMP_RECT(canvas->fRect), canvas->fPageCanvas);
				inline_pix = canvas->fInline;
				dump_inline = slim_true;
			}
			break;
#endif /* SLIM_CONFIG_USE_CANVAS */
		case SLIM_EDITOR_TYPEID_MARKER:
			{
				TEditorItem_Marker *marker = &editor_item->uMarker;
				(*in_write_proc)(in_aux, ", Rect(%d, %d, %d, %d), symbol %d, flag %d, value %d, page image %x mark %x\n", 
					DUMP_RECT(marker->fRect), marker->fSymbol, marker->fMarkerFlag,
					marker->fValue, marker->fPageImage, marker->fMark);
				inline_pix = marker->fInline;
				dump_inline = slim_true;
			}
			break;
		case SLIM_EDITOR_TYPEID_MARKERMARK:
			{
				TEditorItem_MarkerMark *mark = &editor_item->uMarkerMark;
				(*in_write_proc)(in_aux, ", marker %x\n", mark->fMarker);
			}
			break;
		case SLIM_EDITOR_TYPEID_OPENINLINE:
			{
				TEditorItem_OpenInline *open = &editor_item->uOpenInline;
				(*in_write_proc)(in_aux, ", Rect(%d, %d, %d, %d), BGRight %d\n", DUMP_RECT(open->fRect), open->fBGRight);
				inline_pix = open->fInline;
				dump_inline = slim_true;
			}
			break;
		case SLIM_EDITOR_TYPEID_CLOSEINLINE:
			{
				TEditorItem_CloseInline *close = &editor_item->uCloseInline;
				(*in_write_proc)(in_aux, ", Rect(%d, %d, %d, %d), BGLeft %d\n", DUMP_RECT(close->fRect), close->fBGLeft);
				inline_pix = close->fInline;
				dump_inline = slim_true;
			}
			break;
		case SLIM_EDITOR_TYPEID_CLOSEINLINEBGMARK:
			{
				TEditorItem_CloseInlineBGMark *bgmark = &editor_item->uCloseInlineBGMark;
				(*in_write_proc)(in_aux, ", CloseInline %x\n", bgmark->fCloseInline);
			}
			break;
		case SLIM_EDITOR_TYPEID_LINEBGMARK:
			{
				TEditorItem_LineBGMark *bgmark = &editor_item->uLineBGMark;
				(*in_write_proc)(in_aux, ", line %x, y %d, h %d\n", bgmark->fLine, bgmark->fY, bgmark->fHeight);
				inline_pix = bgmark->fInline;
				dump_inline = slim_true;
			}
			break;
		case SLIM_EDITOR_TYPEID_INLINEBGGAP:
			{
				TEditorItem_InlineBGGap *bggap = &editor_item->uInlineBGGap;
				(*in_write_proc)(in_aux, ", left %d, right %d\n", bggap->fLeft, bggap->fRight);
			}
			break;
		case SLIM_EDITOR_TYPEID_INPUT:
			{
				TEditorItem_Input *input = &editor_item->uInput;
				(*in_write_proc)(in_aux, ", Rect(%d, %d, %d, %d), page input %x\n", DUMP_RECT(input->fRect), input->fPageInput);
				inline_pix = input->fInline;
				dump_inline = slim_true;
			}
			break;
		case SLIM_EDITOR_TYPEID_EMBED:
			{
				TEditorItem_Embed *embed = &editor_item->uEmbed;
				(*in_write_proc)(in_aux, ", Rect(%d, %d, %d, %d), page embed %x\n", DUMP_RECT(embed->fRect), embed->fPageEmbed);
				inline_pix = embed->fInline;
				dump_inline = slim_true;
			}
			break;
		case SLIM_EDITOR_TYPEID_TABLE:
			/* state:TVIS_BOLD; */
			{
				TEditorItem_Table *table = &editor_item->uTable;
				TEditorBlockInfoEx *block_info_ex;
				slim_int min = -1, max = -1;
				slim_int left = 0, right = 0, top = 0, bottom = 0;
				if (table->fTableInfo) {
					TEditorTableInfo *info = TPageEditor_LocateItem(self, table->fTableInfo);
					min = info->fMinWidth; max = info->fMaxWidth;
					TPageEditor_UnlocateItem(self, table->fTableInfo);
				}
				if (table->fInfoEx) {
					block_info_ex = TPageEditor_LocateItem(self, table->fInfoEx);
					left = block_info_ex->fUnderhangWidth; right = block_info_ex->fOverhangWidth;
					top = block_info_ex->fUnderhangHeight; bottom = block_info_ex->fOverhangHeight;
					TPageEditor_UnlocateItem(self, table->fInfoEx);
				}
				(*in_write_proc)(in_aux, ", flag %x, Rect(%d, %d, %d, %d), BoundW %d, BoundH %d, MinW %d, MaxW %d, hang[L=%d;R=%d;T=%d;B=%d]\n", table->fTableFlag,
					DUMP_RECT(table->fRect), table->fBoundRectWidth, table->fBoundRectHeight, min, max, left, right, top, bottom);
			}
			break;
		case SLIM_EDITOR_TYPEID_TCAPTION:
			{
				TEditorItem_TCaption *tcap = &editor_item->uTCaption;
				(*in_write_proc)(in_aux, ", Rect(%d, %d, %d, %d)\n", DUMP_RECT(tcap->fRect));
			}
			break;
		case SLIM_EDITOR_TYPEID_TCELL:
			/* state:TVIS_BOLD */
			{
				TEditorItem_TCell *tcell = &editor_item->uTCell;
				(*in_write_proc)(in_aux, ", Rect(%d, %d, %d, %d), Pos(%d, %d), Span(%d, %d)",
					DUMP_RECT(tcell->fRect), tcell->fCellCol, tcell->fCellRow,
					tcell->fColSpan, tcell->fRowSpan);
#ifdef SLIM_CONFIG_DEBUG
				(*in_write_proc)(in_aux, ", MinW %d, MaxW %d", tcell->fMinWidth, tcell->fMaxWidth);
#endif
				(*in_write_proc)(in_aux, "\n");
			}
			break;
		case SLIM_EDITOR_TYPEID_TCOLGROUP:
			/* state:TVIS_BOLD; */
			{
				TEditorItem_TColGroup *tcols = &editor_item->uTColGroup;
				(*in_write_proc)(in_aux, ", Span = %d, Width = %d\n", tcols->fSpan, tcols->fWidth);
			}
			break;
		case SLIM_EDITOR_TYPEID_TCOL:
			{
				TEditorItem_TCol *tcol = &editor_item->uTCol;
				(*in_write_proc)(in_aux, ", Span = %d, Width = %d\n", tcol->fSpan, tcol->fWidth);
			}
			break;
		case SLIM_EDITOR_TYPEID_MARQUEE:
			{
				TEditorItem_Marquee *marquee = (TEditorItem_Marquee*)editor_item;
				(*in_write_proc)(in_aux, ", flag %x, scroll (%d %d %d %d), client (%d %d %d %d), page marquee %x, style %d, dir %d, loop %d, incr %d, speed %d, measure max width %d, underhang (%d, %d), parent %x, prev %x, next %x, firstchild %x\n",
					marquee->fScrollFlag, DUMP_RECT(marquee->fScrollRect), DUMP_RECT(marquee->fClientRect),
					marquee->fPageMarquee, marquee->fBehavior, marquee->fDirection, marquee->fLoop,
					marquee->fScrollAmount, marquee->fScrollDelay, marquee->fMeasureMaxWidth,
					marquee->fUnderhangWidth, marquee->fUnderhangHeight,
					marquee->fParentScroll, marquee->fPrevScroll, marquee->fNextScroll, marquee->fFirstChildScroll);
			}
			break;
		case SLIM_EDITOR_TYPEID_SCROLL:
			{
				TEditorItem_Scroll *scroll = (TEditorItem_Scroll*)editor_item;
				(*in_write_proc)(in_aux, ", flag %x, scroll (%d %d %d %d), client (%d %d %d %d), OverflowX %d, OverflowY %d, parent %x, prev %x, next %x, firstchild %x\n",
					scroll->fScrollFlag, DUMP_RECT(scroll->fScrollRect), DUMP_RECT(scroll->fClientRect),
					scroll->fOverflowX, scroll->fOverflowY,
					scroll->fParentScroll, scroll->fPrevScroll, scroll->fNextScroll, scroll->fFirstChildScroll);
			}
			break;
		case SLIM_EDITOR_TYPEID_FLOATROOT:
		case SLIM_EDITOR_TYPEID_FLOATBAND:
		case SLIM_EDITOR_TYPEID_TBODY:
		case SLIM_EDITOR_TYPEID_TROW:
			(*in_write_proc)(in_aux, "\n");
			break;
		default:
			(*in_write_proc)(in_aux, "\n");
			SLIM_ASSERT(slim_false);
			break;
		}
		TPageEditor_UnlockItem(self, pix);

		if (dump_inline) {
			TPageEditor_DumpBox(self, inline_pix, in_write_proc, in_aux, depth + 1, end_table, TPageEditor_FirstChild(self, pix) == slim_pix_nil);
		}
	}
}

void 
TPageEditor_DebugDumpBoxTree(TPageEditor *self, slim_pix in_pix, PageEditor_DebugDumpTreeProc in_write_proc, slim_opaque in_aux)
{
	slim_byte end_table[256];
	TPageEditor_DumpBox(self, in_pix, in_write_proc, in_aux, 0, end_table, slim_false);
}

void 
TPageEditor_DebugDumpElementTree(TPageEditor *self, slim_pix in_pix, PageEditor_DebugDumpTreeProc in_write_proc, slim_opaque in_aux)
{
	TPageOutlineTraverse trav;
	slim_pix pix;
	slim_int id, depth, dir;
	slim_bool end;
	slim_byte end_table[256];
	TEditorItem *editor_item;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(end_table, 0, sizeof(slim_byte)*256);
#endif
	depth = 0;
	TPageEditorTraverse_Initialize(&trav, in_pix, SLIM_DOWN);
	for (;;) {
		if (TPageEditorTraverse_Visited(&trav, in_pix, SLIM_UP)) {
			break;
		}
		depth += TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		end = TPageEditor_NextItem(self, pix) == slim_pix_nil;
		editor_item = TPageEditor_LockItem(self, pix);
		if (dir == SLIM_UP) {
			TPageEditor_UnlockItem(self, pix);
			continue;
		}
		
		dump_edge(end_table, end, depth, in_write_proc, in_aux);
		(*in_write_proc)(in_aux, "*");
#ifdef SLIM_CONFIG_DEBUG
		(*in_write_proc)(in_aux, "%s %s (%x) ", editor_item->uObject.fType->fDebugName, editor_item->uObject.fDebugName, pix);
#endif

		id = editor_item->uObject.fType->fID;
		switch (id) {
		case SLIM_EDITOR_TYPEID_ROOT:
			(*in_write_proc)(in_aux, "\n");
			break;
		case SLIM_EDITOR_TYPEID_ELEMENT:
			{
				TEditorItem_Element *element = &editor_item->uElement;
				(*in_write_proc)(in_aux, "%s%s, box %x, type %d, cursor %d, elem flag %x, evt tgt %x, style %x, cur style %x\n",
					(element->fType->fVariantFlag & SLIM_EDITOR_ELEMVARIANT_BEFORE) ? SLIM_T(":before") : SLIM_T(""),
					(element->fType->fVariantFlag & SLIM_EDITOR_ELEMVARIANT_AFTER) ? SLIM_T(":after") : SLIM_T(""),
					element->fBox, element->fBindType, element->fCursorEnum, element->fElementFlag,
					element->fEventTarget, element->fElementStyle.fPix, element->fCurrentStyle.fPix);
			}
			break;
		case SLIM_EDITOR_TYPEID_TEXTNODE:
			{
				TEditorItem_TextNode *text_node = &editor_item->uTextNode;
				(*in_write_proc)(in_aux, ", box %x\n", text_node->fBox);
			}
			break;
		default:
			(*in_write_proc)(in_aux, "\n");
			SLIM_ASSERT(slim_false);
			break;
		}
		TPageEditor_UnlockItem(self, pix);
	}
}

#endif /* SLIM_CONFIG_EDITOR_DEBUG_DUMPTREE */
