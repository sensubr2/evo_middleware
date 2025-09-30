/*
	slim_editor.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

/* default width and height (px). compatible to IE */
#define SLIM_EDITOR_DEFAULT_IFRAME_WIDTH	300
#define SLIM_EDITOR_DEFAULT_IFRAME_HEIGHT	150
#define SLIM_EDITOR_DEFAULT_EMBED_WIDTH		192
#define SLIM_EDITOR_DEFAULT_EMBED_HEIGHT	192

/* for table */
#define SLIM_EDITOR_MIN_TABLE_SCALE_THRESHOLD 70 /* % */

SLIM_PRIVATE SLIM_ROM TEditorCompactStylePref cSlim_DefaultEditorCompactStylePref = {
	6,							/* marker padding */

	/* element with "display: list-item; list-style-position: outside;" */
	1, 2, SLIM_STYLE_UNIT_EM,	/* margin-start: 0.5em; (if list-style-type property has value "none") */
	1, 1, SLIM_STYLE_UNIT_EM,	/* margin-start: 1.0em; (if list-style-type property has value "circle", "disc" or "square") */
	5, 2, SLIM_STYLE_UNIT_EM,	/* margin-start: 2.5em; (if list-style-type property has other value) */

	/*
		integer value (px)
			10px	-> fXXX = 10, fXXXDenom = 0, fXXXUnit = SLIM_STYLE_UNIT_PX

		fixed point value (em, ex, pt, %)
			1em		-> fXXX = 1, fXXXDenom = 1, fXXXUnit = SLIM_STYLE_UNIT_EM
			1.5ex	-> fXXX = 15, fXXXDenom = 10, fXXXUnit = SLIM_STYLE_UNIT_EX
			12.5%	-> fXXX = 125, fXXXDenom = 10, fXXXUnit = SLIM_STYLE_UNIT_PERCENT
	*/
};

static void
TPageEditor_AdjustBoxTypeStyle_Default(TPageEditor *self, slim_int *inout_display,
									   slim_int *inout_position, slim_int *inout_flottante,
									   slim_int *inout_overflow_x, slim_int *inout_overflow_y,
									   slim_int *inout_overflow_style, slim_bool in_is_replaced)
{
	TPageMakerClass *pagemaker_class;
	slim_bool abs;

	if (in_is_replaced) {
		if (*inout_display == SLIM_STYLE_ENUM_TABLE_COLUMN || *inout_display == SLIM_STYLE_ENUM_TABLE_COLUMN_GROUP)
			*inout_display = SLIM_STYLE_ENUM_NONE;
	}
	if (*inout_display == SLIM_STYLE_ENUM_NONE)
		return;

	if (TBrowserPane_RevisePosition(self->fPane)) {
		pagemaker_class = self->fPane->fPageMakerStore.uPageMaker.fClass;	/* Ugh!: */
		if (pagemaker_class && pagemaker_class->fPageMakerType == SLIM_PAGEMAKER_HTML_CSS) {
			*inout_position = SLIM_STYLE_ENUM_STATIC;
		}
	}

	if (*inout_display == SLIM_STYLE_ENUM_WAP_MARQUEE) {
		*inout_display = SLIM_STYLE_ENUM_BLOCK;
		*inout_overflow_x = *inout_overflow_y = SLIM_STYLE_ENUM_HIDDEN;
	}

	/* adjust float: */
	if (*inout_position == SLIM_STYLE_ENUM_ABSOLUTE ||
		*inout_position == SLIM_STYLE_ENUM_FIXED) {
		*inout_flottante = SLIM_STYLE_ENUM_NONE;
		abs = slim_true;
	} else {
		abs = slim_false;
	}

	/* adjust display: */
	if (abs || *inout_flottante != SLIM_STYLE_ENUM_NONE) {
		switch (*inout_display) {
		case SLIM_STYLE_ENUM_LIST_ITEM:
		case SLIM_STYLE_ENUM_TABLE:
			break;
		case SLIM_STYLE_ENUM_INLINE_TABLE:
			*inout_display = SLIM_STYLE_ENUM_TABLE;
			break;
		default:
			*inout_display = SLIM_STYLE_ENUM_BLOCK;
			break;
		}
	}
	if (in_is_replaced) {
		switch (*inout_display) {
		case SLIM_STYLE_ENUM_LIST_ITEM:
			break;
		case SLIM_STYLE_ENUM_INLINE:
		case SLIM_STYLE_ENUM_INLINE_BLOCK:
		case SLIM_STYLE_ENUM_INLINE_TABLE:
			*inout_display = SLIM_STYLE_ENUM_INLINE;
			break;
		default:
			*inout_display = SLIM_STYLE_ENUM_BLOCK;
			break;
		}
	}

	/* adjust position: */
	if (*inout_position == SLIM_STYLE_ENUM_RELATIVE) {
		switch (*inout_display) {
		case SLIM_STYLE_ENUM_TABLE_HEADER_GROUP:
		case SLIM_STYLE_ENUM_TABLE_FOOTER_GROUP:
		case SLIM_STYLE_ENUM_TABLE_ROW_GROUP:
		case SLIM_STYLE_ENUM_TABLE_ROW:
		case SLIM_STYLE_ENUM_TABLE_COLUMN_GROUP:
		case SLIM_STYLE_ENUM_TABLE_COLUMN:
		case SLIM_STYLE_ENUM_TABLE_CELL:
		case SLIM_STYLE_ENUM_TABLE_CAPTION:
			*inout_position = SLIM_STYLE_ENUM_STATIC;
			break;
		default:
			break;
		}
	}

	/* adjust overflow: */
	switch (*inout_display) {
	case SLIM_STYLE_ENUM_BLOCK:
	case SLIM_STYLE_ENUM_LIST_ITEM:
	case SLIM_STYLE_ENUM_INLINE_BLOCK:
		if (!in_is_replaced)
			break;
		/* fall through */
	default:
		*inout_overflow_x = *inout_overflow_y = SLIM_STYLE_ENUM_VISIBLE;
		break;
	}
}

static slim_int
TPageEditor_ReadElementStyleVisibility_Default(TPageEditor *self, slim_pix in_element_pix, TElementStyleReader *in_reader)
{
	TPageMakerClass *pagemaker_class;
	TEditorItem_Element *element;
	slim_bool generated;

	pagemaker_class = self->fPane->fPageMakerStore.uPageMaker.fClass;	/* Ugh!: */
	if (!(TBrowserPane_ReviseVisibility(self->fPane)) ||
		!pagemaker_class || pagemaker_class->fPageMakerType != SLIM_PAGEMAKER_HTML_CSS)
		return TElementStyleReader_Visibility(in_reader);

	element = TPageEditor_LocateItem(self, in_element_pix);
	generated = (element->fType->fVariantFlag & (SLIM_EDITOR_ELEMVARIANT_BEFORE|SLIM_EDITOR_ELEMVARIANT_AFTER));
	TPageEditor_UnlocateItem(self, in_element_pix);
	if (generated)
		return TElementStyleReader_Visibility(in_reader);
	return SLIM_STYLE_ENUM_VISIBLE;
}

static slim_int
TPageEditor_CalcClearedPosition(TPageEditor *self, slim_pix in_floatbase_pix, slim_pix in_pix, slim_int in_clear)
{
	TTreeTraverse trav;
	TEditorItem_FloatBase *fb;
	TEditorItem_FloatMark *mark;
	TEditorItem_Block *block;
	TEditorItem_Paragraph *para;
	slim_int dir;
	slim_pix pix, block_pix;
	slim_int max_clear_y = 0;
	slim_int clear_y;

	SLIM_ASSERT(in_floatbase_pix != slim_pix_nil);
	TTreeTraverse_Initialize(&trav, in_pix, SLIM_UP);
	for (;;) {
		TPageEditorTraverse_Prev(&trav, &self->fTree.fBase, &pix, &dir);
		SLIM_ASSERT(pix != slim_pix_nil);
		if (pix == in_floatbase_pix) {
			break;
		}
		if (dir == SLIM_UP)
			continue;
		switch (TPageEditor_ItemTypeID(self, pix)) {
		case SLIM_EDITOR_TYPEID_FLOATMARK:
			mark = TPageEditor_LocateItem(self, pix);
			if (mark->fFloatMarkFlag & SLIM_EDITOR_FLOATMARK_ADDED) {
				fb = TPageEditor_LocateItem(self, mark->fFloatBase);
				block_pix = TPageEditor_FirstChild(self, mark->fFloatBase);
				block = TPageEditor_LocateItem(self, block_pix);
				clear_y = fb->fY + block->fStyle.fMargin[SLIM_STYLE_TOP] + block->fRect.fHeight + block->fStyle.fMargin[SLIM_STYLE_BOTTOM];
				if ((in_clear ==  SLIM_STYLE_ENUM_BOTH)
					|| (in_clear == SLIM_STYLE_ENUM_LEFT && mark->fAlign == SLIM_LEFT)
					|| (in_clear == SLIM_STYLE_ENUM_RIGHT && mark->fAlign == SLIM_RIGHT)) {
					if (max_clear_y < clear_y) {
						max_clear_y = clear_y;
					}
				}
				TPageEditor_UnlocateItem(self, block_pix);
				TPageEditor_UnlocateItem(self, mark->fFloatBase);
			}
			TPageEditor_UnlocateItem(self, pix);
			break;
		case SLIM_EDITOR_TYPEID_PARAGRAPH:
			para = TPageEditor_LocateItem(self, pix);
			if (!(para->fParaFlag & SLIM_EDITOR_PARA_HASFLOATMARK))
				TTreeTraverse_SkipDescendants(&trav);
			TPageEditor_UnlocateItem(self, pix);
			break;
		case SLIM_EDITOR_TYPEID_BLOCK:
			break;
		default:
			TTreeTraverse_SkipDescendants(&trav);
			break;
		}
	}
	return max_clear_y;
}

void
PageEditor_Initialize(TPageEditorClass *in_class)
{
	in_class->fFlag = SLIM_FLAG_NONE;
	in_class->fNSPlugin = slim_nil;
	in_class->fCompactStylePref = (void *)&cSlim_DefaultEditorCompactStylePref;
	in_class->fMouseDragThreshold = 0;
	in_class->fGetFocusColor = slim_nil;
	in_class->fGetSelectedTextColor = slim_nil;
	in_class->fComputeCurrentInputStyleProc = slim_nil;
	in_class->fContBlockSizeOfFixedProc = slim_nil;
	in_class->fGetCursorContextShapeProc = slim_nil;
	in_class->fAdjustBoxTypeStyleProc = TPageEditor_AdjustBoxTypeStyle_Default;
	in_class->fReadElementStyleVisibilityProc = TPageEditor_ReadElementStyleVisibility_Default;
	in_class->fPreAdjustImageSize = slim_nil;
	in_class->fPostAdjustImageSize = slim_nil;
	in_class->fMaxStayTimeFG = 100; in_class->fMaxStayTimeBG = 100;
#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL
	in_class->fDrawDelayPeriod = 300;
#endif
	in_class->fUIEventHandler = slim_nil;
	in_class->fEventDefaultActionProc = slim_nil;
	PageEditor_InitDefStyleEx(in_class);
	in_class->fDefaultIFrameWidth = SLIM_EDITOR_DEFAULT_IFRAME_WIDTH;
	in_class->fDefaultIFrameHeight = SLIM_EDITOR_DEFAULT_IFRAME_HEIGHT;

	in_class->fDefaultEmbedWidth = SLIM_EDITOR_DEFAULT_EMBED_WIDTH;
	in_class->fDefaultEmbedHeight = SLIM_EDITOR_DEFAULT_EMBED_HEIGHT;

	in_class->fMinTableScaleThreshold = SLIM_EDITOR_MIN_TABLE_SCALE_THRESHOLD;
	in_class->fTabWidth = SLIM_EDITOR_DEFAULT_TAB_WIDTH;
#ifdef SLIM_CONFIG_USE_CANVAS
	in_class->fDefaultCanvasWidth = SLIM_EDITOR_DEFAULT_CANVAS_WIDTH;
	in_class->fDefaultCanvasHeight = SLIM_EDITOR_DEFAULT_CANVAS_HEIGHT;
#endif /* SLIM_CONFIG_USE_CANVAS */
}

void
PageEditor_Finalize(TPageEditorClass *in_class)
{
}

void
TPageEditor_Initialize(TPageEditor *in_obj, TPageEditorClass *in_class, TBrowserPane *in_pane)
{
	slim_memset(in_obj, 0, sizeof(TPageEditor));
	in_obj->fClass = in_class;
	in_obj->fElementRoot = slim_pix_nil;
	in_obj->fContextRoot = slim_pix_nil;
	in_obj->fFirstScroll = slim_pix_nil;
	in_obj->fPageLayout = &in_pane->fPageLayout;
	in_obj->fPageDepot = &in_pane->fPageDepot;
	in_obj->fAWSPane = in_pane->fAWSPane;
	in_obj->fPane = in_pane;
	in_obj->fAWSInterface = in_pane->fBrowserWindow->fAWSInterface;
	in_obj->fFormatCtx.fSizeFixedImageMinY = SLIM_INT_MAX;
#ifdef  STB_PATCHES_ONCHANGE
	in_obj->fFiredOnChangeByTextInput=slim_false;
#endif /*STB_PATCHES_ONCHANGE*/
#ifdef SLIM_CONFIG_DEBUG
	SLIM_FROM_PUSH(SLIM_LAYOUT_FROM_EDITOR);
	SLIM_FROM_PUSH(SLIM_FROM_DEBUG);
	in_obj->fItemCount = slim_memory_alloc(sizeof(slim_int)* (SLIM_EDITOR_TYPEIDS+1));
	SLIM_FROM_POP();
	SLIM_FROM_POP();
#endif	
}

void
TPageEditor_Finalize(TPageEditor *self)
{
#ifdef SLIM_CONFIG_DEBUG
	if (self->fItemCount)
		slim_memory_free(self->fItemCount);
#endif	
}

slim_bool
TPageEditor_Start(TPageEditor *self)
{
	slim_bool ok;
	slim_pix pix;

	self->fContextRoot = slim_pix_nil;
	self->fFirstScroll = slim_pix_nil;
	SLIM_FROM_PUSH(SLIM_LAYOUT_FROM_EDITOR);
	ok = TPageEditor_TreeInitialize(self);
	SLIM_FROM_POP();
	if (!ok)
		return slim_false;
	SLIM_FROM_PUSH(SLIM_LAYOUT_FROM_EDITOR);
	ok = TContentString_Initialize(&self->fContentString, self->fClass->fTabWidth);
	SLIM_FROM_POP();
	if (!ok) {
		TPageEditor_TreeFinalize(self);
		return slim_false;
	}
	ok = TPageEditor_StyleExVarBagInitialize(self);
	if (!ok) {
		TPageEditor_TreeFinalize(self);
		TContentString_Finalize(&self->fContentString);
		return slim_false;
	}
	pix = TPageEditor_NewRoot(self);
	if (pix == slim_pix_nil){
		TPageEditor_TreeFinalize(self);
		TPageEditor_StyleExVarBagFinalize(self);
		TContentString_Finalize(&self->fContentString);
		return slim_false;
	}
	TPageEditor_SetRoot(self, pix);
#ifdef STB_PATCHES_CANCELED_EVENT_FIX
	self->fCanceledEvent=slim_nil;
#endif
	self->fEditorFlag = SLIM_FLAG_NONE;
	self->fNextClickEventElementPix = slim_pix_nil;
	self->fLastMouseDownPix = slim_pix_nil;
	self->fLastMouseMovePix = slim_pix_nil;
	self->fFocusedPluginPix = slim_pix_nil;
	self->fOmitDrawBGBoxPix = slim_pix_nil;
	TEditorSelection_MakeNone(&self->fCurrentSelection);
	self->fCursorPageInputPix = slim_pix_nil;
	self->fCursorPluginPix = slim_pix_nil;
	self->fCursorContextShape = SLIM_CURSOR_SHAPE_UNCERTAIN;
	self->fCursorContextAux = slim_nil;
	self->fFormattingContext = slim_pix_nil;
	self->fDirtyContexts = 0;
	self->fFormatCtx.fAppendedFormatTrav.fPix = slim_pix_nil;
	self->fFormatCtx.fNextPixInParagraph = slim_pix_nil;
	self->fFormatCtx.fSizeFixedImageMinY = SLIM_INT_MAX;
	if (self->fClass->fFlag & SLIM_EDITOR_FLAG_DISABLE_SKIP_REFORMAT)
		self->fEditorFlag |= SLIM_EDITOR_DISABLE_SKIP_REFORMAT;
	else
		self->fEditorFlag &= ~SLIM_EDITOR_DISABLE_SKIP_REFORMAT;
#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL
	self->fLastDrawTime = slimGetTickCount() - self->fClass->fDrawDelayPeriod;
#endif
#ifdef SLIM_CONFIG_DEBUG
	if (self->fItemCount)
		slim_memset(self->fItemCount, 0, sizeof(slim_int)* (SLIM_EDITOR_TYPEIDS+1));
#endif	
	self->fColumnRenderingResizedWidth = -1;
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE /* beirong_nds */
	self->fImageDocodeDone = slim_false;
#endif

	return slim_true;
}

void
TPageEditor_Tidy(TPageEditor *self)
{
	TPageEditor_AbortFormat(self, self->fContextRoot);
	TContentString_Finalize(&self->fContentString);
	TPageEditor_TreeFinalize(self);
	TPageEditor_StyleExVarBagFinalize(self);
	self->fElementRoot = slim_pix_nil;
	self->fContextRoot = slim_pix_nil;
	self->fFirstScroll = slim_pix_nil;
	self->fNextClickEventElementPix = slim_pix_nil;
	self->fLastMouseDownPix = slim_pix_nil; /* avoid inappropriate event handling */
	self->fLastMouseMovePix = slim_pix_nil; /* avoid inappropriate event handling */
	self->fFocusedPluginPix = slim_pix_nil; /* avoid inappropriate event handling */
	self->fOmitDrawBGBoxPix = slim_pix_nil;
	self->fCursorPageInputPix = slim_pix_nil;
	self->fCursorPluginPix = slim_pix_nil;
	self->fCursorContextShape = SLIM_CURSOR_SHAPE_UNCERTAIN;
	self->fCursorContextAux = slim_nil;
	self->fFormattingContext = slim_pix_nil;
	self->fDirtyContexts = 0;
	self->fFormatCtx.fAppendedFormatTrav.fPix = slim_pix_nil;
	self->fFormatCtx.fNextPixInParagraph = slim_pix_nil;
	self->fFormatCtx.fSizeFixedImageMinY = SLIM_INT_MAX;
	self->fColumnRenderingResizedWidth = -1;
}

void
TPageEditor_SetHTMLQuirksMode(TPageEditor *self, slim_bool in_quirks)
{
	if (in_quirks)
		self->fEditorFlag |= SLIM_EDITOR_HTMLQUIRKSMODE;
	else
		self->fEditorFlag &= ~SLIM_EDITOR_HTMLQUIRKSMODE;
}

void
TPageEditor_SetFullStandardsMode(TPageEditor *self, slim_bool in_full_standards)
{
	if (in_full_standards)
		self->fEditorFlag |= SLIM_EDITOR_FULLSTANDARDSMODE;
	else
		self->fEditorFlag &= ~SLIM_EDITOR_FULLSTANDARDSMODE;
}

void
TPageEditor_MarkContextDirty(TPageEditor *self, slim_pix in_box_pix)
{
	TEditorItem *item;
	slim_bool br = slim_false;
	slim_pix top_table_pix = slim_pix_nil;

	SLIM_ASSERT(self->fFormattingContext == slim_pix_nil);

	if (self->fEditorFlag & (SLIM_EDITOR_MULTILAYERHINT|SLIM_EDITOR_TABLECELLHINT)) {
		for (;;) {
			in_box_pix = TPageEditor_ParentItem(self, in_box_pix);
			if (in_box_pix == slim_pix_nil) {
				SLIM_ASSERT(slim_false);
				break;
			}
			item = TPageEditor_LocateItem(self, in_box_pix);
			switch(item->uObject.fType->fID) {
			case SLIM_EDITOR_TYPEID_CONTEXT:
				br = slim_true;
				if (!(item->uContext.fFormatCtx.fFormatFlag & SLIM_EDITORCTX_DIRTY)) {
					self->fDirtyContexts++;
					item->uContext.fFormatCtx.fFormatFlag |= SLIM_EDITORCTX_DIRTY;
				}
				if (top_table_pix != slim_pix_nil && item->uContext.fFormatCtx.fTopTablePix == top_table_pix) {
					item->uContext.fFormatCtx.fFormatFlag |= SLIM_EDITORCTX_MEASUREDIRTY;
				}
				break;
			case SLIM_EDITOR_TYPEID_FLOATBASE:
				item->uFloatBase.fFlag &= ~(SLIM_EDITOR_FLOATBASE_MEASURE_START|SLIM_EDITOR_FLOATBASE_MEASURE_DONE|SLIM_EDITOR_FLOATBASE_FORMAT_DONE);
				break;
			case SLIM_EDITOR_TYPEID_TABLE:
				top_table_pix = in_box_pix;
				break;
			}
			TPageEditor_UnlocateItem(self, in_box_pix);
			if (br)
				break;
		}
	} else if (self->fContextRoot != slim_pix_nil) {
		item = TPageEditor_LocateItem(self, self->fContextRoot);
		if (!(item->uContext.fFormatCtx.fFormatFlag & SLIM_EDITORCTX_DIRTY)) {
			self->fDirtyContexts++;
			item->uContext.fFormatCtx.fFormatFlag |= SLIM_EDITORCTX_DIRTY;
		}
		TPageEditor_UnlocateItem(self, self->fContextRoot);
	}
	self->fEditorFlag &= ~SLIM_EDITOR_NEEDCHECKCONTEXT;
}

slim_pix
TPageEditor_FindAncestor(TPageEditor *self, slim_pix in_pix, slim_int in_type)
{
	while (in_pix){
		in_pix = TPageEditor_ParentItem(self, in_pix);
		if (in_pix == slim_pix_nil)
			break;
		if (TPageEditor_ItemTypeID(self, in_pix) == in_type)
			break;
	}
	return in_pix;
}

slim_pix
TPageEditor_FindSelfOrAncestor(TPageEditor *self, slim_pix in_pix, slim_int in_type)
{
	while (in_pix){
		if (TPageEditor_ItemTypeID(self, in_pix) == in_type)
			break;
		in_pix = TPageEditor_ParentItem(self, in_pix);
		if (in_pix == slim_pix_nil)
			break;
	}
	return in_pix;
}

slim_pix
TPageEditor_BlockContextOfBlock(TPageEditor *self, slim_pix in_pix)
{
	TTreeTraverse trav;
	slim_pix pix;
	slim_int dir;
	slim_bool br;
	TEditorItem *item;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	pix = slim_pix_nil;
#endif
	SLIM_PIX_UNINITIALIZE(pix);

	/* find the peer block context of the block in_pix */

	TTreeTraverse_Initialize(&trav, self->fContextRoot, SLIM_DOWN);
	br = slim_false;
	for (;;) {
		if (TTreeTraverse_Visited(&trav, self->fContextRoot, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		if (dir == SLIM_DOWN){
			item = TPageEditor_LocateItem(self, pix);
			switch (item->uObject.fType->fID){
			case SLIM_EDITOR_TYPEID_BLOCKCONTEXT:
				if (item->uBlockContext.fBlockPix == in_pix)
					br = slim_true;
				break;
			case SLIM_EDITOR_TYPEID_INLINECONTEXT:
			case SLIM_EDITOR_TYPEID_CONTEXT:
			case SLIM_EDITOR_TYPEID_FLOATCONTEXT:
				break;
			default:
				SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_FLOATBASE);
				TPageEditorTraverse_SkipDescendants(&trav);
				break;
			}
			TPageEditor_UnlocateItem(self, pix);
			if (br)
				break;
		}
	}
	SLIM_ASSERT(br);
	return pix;
}

slim_pix
TPageEditor_CurrentContext(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem *item;
	slim_bool br;
	slim_pix pix, res_pix;

	SLIM_PIX_UNINITIALIZE(res_pix);

	/* find the current stacking context which in_pix resides */

	pix = in_pix;
	if (TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_INLINE){
		br = slim_false;
		while (!br){
			pix = TPageEditor_ParentItem(self, pix);
			if (pix == slim_pix_nil)
				break;
			item = TPageEditor_LocateItem(self, pix);
			SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_INLINE);
			if (item->uInline.fType->fVariantFlag & SLIM_EDITOR_INLINEVARIANT_HASCONTEXT) {
				res_pix = item->uInline.fInlineContext;
				br = slim_true;
			}
			TPageEditor_UnlocateItem(self, pix);
		}
		if (pix != slim_pix_nil)
			return res_pix;
		item = TPageEditor_LocateItem(self, in_pix);
		pix = TPageEditor_ParentItem(self, item->uInline.fParagraphItem);
		TPageEditor_UnlocateItem(self, in_pix);
	}

	br = slim_false;
	while (!br){
		pix = TPageEditor_ParentItem(self, pix);
		if (pix == slim_pix_nil)
			return slim_pix_nil;
		item = TPageEditor_LocateItem(self, pix);
		if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_FLOATBASE && item->uFloatBase.fContext){
			res_pix = item->uFloatBase.fContext;
			br = slim_true;
		}else if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_BLOCK
				&& (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_BLOCKCONTEXT)){
			res_pix = TPageEditor_BlockContextOfBlock(self, pix);
			br = slim_true;
		}
		TPageEditor_UnlocateItem(self, pix);
	}
	return res_pix;
}

slim_pix
TPageEditor_ParentContextOfAbsolute(TPageEditor *self, slim_pix in_pix, slim_pix *out_cont_pix)
{
	TEditorItem *item;
	slim_pix pix, ctx_pix, res_pix, containing_pix;
	slim_bool br;

	/* determine the parent stacking context and the containing block of a new absolute block in_pix */

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH);

	/* find the current stacking context and the containing block */
	ctx_pix = slim_pix_nil;
	containing_pix = slim_pix_nil;
	pix = in_pix;
	for (;;){
		pix = TPageEditor_ParentItem(self, pix);
		if (pix == slim_pix_nil)
			break;
		item = TPageEditor_LocateItem(self, pix);
		switch (item->uObject.fType->fID){
		case SLIM_EDITOR_TYPEID_FLOATBASE:
			if (ctx_pix == slim_pix_nil && item->uFloatBase.fContext != slim_pix_nil)
				ctx_pix = item->uFloatBase.fContext;
			if (containing_pix == slim_pix_nil){
				if (SLIM_EDITOR_FLOATBASE_ISABSOLUTE(&item->uFloatBase)
						|| SLIM_EDITOR_FLOATBASE_HASFIXEDPOS(&item->uFloatBase))
					containing_pix = TPageEditor_FirstChild(self, pix);
			}
			break;
		case SLIM_EDITOR_TYPEID_BLOCK:
			if (ctx_pix == slim_pix_nil && (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_BLOCKCONTEXT))
				ctx_pix = TPageEditor_BlockContextOfBlock(self, pix);
			if (containing_pix == slim_pix_nil && item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_RELATIVE)
				containing_pix = pix;
			break;
		}
		TPageEditor_UnlocateItem(self, pix);
		if (ctx_pix != slim_pix_nil && containing_pix != slim_pix_nil)
			break;
	}

	/* skip psueudo stacking contexts (established by floating blocks) and stacking contexts wish 'z-index: auto' */
	br = slim_false;
	res_pix = slim_pix_nil;
	while (ctx_pix){
		item = TPageEditor_LocateItem(self, ctx_pix);
		if ((item->uContextBase.fContextFlag & SLIM_EDITOR_CONTEXT_ZMASK) == SLIM_EDITOR_CONTEXT_Z_NONE){
			if (res_pix == slim_nil) {
				res_pix = ctx_pix;
			}
			if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_CONTEXT) {
				if (containing_pix == slim_pix_nil)
					containing_pix = TPageEditor_FirstChild(self, item->uContext.fFloatBase);
				br = slim_true;
			}
		}
		TPageEditor_UnlocateItem(self, ctx_pix);
		if (br)
			break;
		ctx_pix = TPageEditor_ParentItem(self, ctx_pix);
	}
	*out_cont_pix = containing_pix;
	return res_pix;
}

slim_pix
TPageEditor_ParentContextOfPositioned(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem *item;
	slim_bool br;

	/* determine the parent stacking context of a new positioned block in_pix */

	/* first find the current stacking context */
	in_pix = TPageEditor_CurrentContext(self, in_pix);
	/* then skip psueudo stacking contexts (established by floating blocks)
	   and stacking contexts wish 'z-index: auto' */
	br = slim_false;
	while (in_pix){
		item = TPageEditor_LocateItem(self, in_pix);
		if ((item->uContextBase.fContextFlag & SLIM_EDITOR_CONTEXT_ZMASK) == SLIM_EDITOR_CONTEXT_Z_NONE)
			br = slim_true;
		TPageEditor_UnlocateItem(self, in_pix);
		if (br)
			break;
		in_pix = TPageEditor_ParentItem(self, in_pix);
	}
	return in_pix;
}

slim_pix
TPageEditor_ParentScroll(TPageEditor *self, slim_pix in_pix)
{
	slim_pix pix, next_pix, found_pix;
	TEditorItem *item;
	TEditorItem_Block *block;
	slim_bool is_scroll;

	if (self->fFirstScroll == slim_pix_nil)
		return slim_pix_nil;

	pix = in_pix;
	found_pix = slim_pix_nil;
	while (pix != slim_pix_nil) {
		next_pix = slim_pix_nil;
		item = TPageEditor_LocateItem(self, pix);
		switch (item->uObject.fType->fID) {
		case SLIM_EDITOR_TYPEID_CONTEXT:
			TPageEditor_UnlocateItem(self, pix);
			return slim_pix_nil;
		case SLIM_EDITOR_TYPEID_FLOATBASE:
			if (SLIM_EDITOR_FLOATBASE_ISABSOLUTE(&item->uFloatBase)) {
				next_pix = item->uFloatBase.fCoordRelativeTo;
				if (next_pix != slim_pix_nil) {
					block = TPageEditor_LocateItem(self, item->uFloatBase.fCoordRelativeTo);
					is_scroll = block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK
						&& ((block->fBlockType & SLIM_EDITOR_BOX_OVERFLOWMASK) != SLIM_EDITOR_BOX_OVERFLOW_VISIBLE);
					TPageEditor_UnlocateItem(self, item->uFloatBase.fCoordRelativeTo);
					if (is_scroll) {
						/* This absolute block, the containing block of which is 
						   scrollable (marquee, overflow:hidden;), is affected by 
						   scrollLeft and scrollTop of the containing block. */
						found_pix = TPageEditor_LastChild(self, next_pix);
					}
				}
			} else if (SLIM_EDITOR_FLOATBASE_HASFIXEDPOS(&item->uFloatBase)) {
				next_pix = self->fContextRoot;
			} else {
				next_pix = item->uFloatBase.fCoordRelativeTo;
			}
			break;
		case SLIM_EDITOR_TYPEID_MARQUEE:
		case SLIM_EDITOR_TYPEID_SCROLL:
			found_pix = pix;
			break;
		default:
			break;
		}
		if (found_pix != slim_pix_nil) {
			TPageEditor_UnlocateItem(self, pix);
			return found_pix;
		}
		if (next_pix == slim_pix_nil) {
			next_pix = TEditorItem_ParentItem(item);
		}
		TPageEditor_UnlocateItem(self, pix);
		pix = next_pix;
	}
	return slim_pix_nil;
}

slim_pix
TPageEditor_AncestorElementOfAnonBox(TPageEditor *self, slim_pix in_box_pix)
{
	TEditorItem *item;
	slim_pix pix, element_pix = slim_pix_nil;

	pix = in_box_pix;
	while(pix != slim_pix_nil) {
		item = TPageEditor_LocateItem(self, pix);
		if (!(item->uObject.fType->fVariantFlag & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS) &&
			(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_BLOCK)) {
			element_pix = item->uBlock.fElement;
			TPageEditor_UnlocateItem(self, pix);
			return element_pix;
		}
		TPageEditor_UnlocateItem(self, pix);
		pix = TPageEditor_ParentItem(self, pix);
	}
	return slim_pix_nil;
}

slim_pix
TPageEditor_AncestorBlockElement(TPageEditor *self, slim_pix in_element_pix)
{
	while (in_element_pix){
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_element_pix) == SLIM_EDITOR_TYPEID_ELEMENT);
		in_element_pix = TPageEditor_ParentItem(self, in_element_pix);
		if (in_element_pix == slim_pix_nil)
			break;
		if (TPageEditor_ElementBoxTypeID(self, in_element_pix) == SLIM_EDITOR_TYPEID_BLOCK)
			break;
	}
	return in_element_pix;
}

slim_pix
TPageEditor_SelfOrAncestorBlockElement(TPageEditor *self, slim_pix in_element_pix)
{
	while (in_element_pix){
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_element_pix) == SLIM_EDITOR_TYPEID_ELEMENT);
		if (TPageEditor_ElementBoxTypeID(self, in_element_pix) == SLIM_EDITOR_TYPEID_BLOCK)
			break;
		in_element_pix = TPageEditor_ParentItem(self, in_element_pix);
		if (in_element_pix == slim_pix_nil)
			break;
	}
	return in_element_pix;
}

slim_pix
TPageEditor_ElementSelfOrAncestorBlock(TPageEditor *self, slim_pix in_element_pix, slim_pix *out_inline_pix)
{
	slim_pix element_pix, box_pix, block_pix, inline_pix;
	TEditorItem_Element *element;
	TEditorItem *item;
	slim_bool br;

	br = slim_false;
	inline_pix = slim_pix_nil;
	block_pix = slim_pix_nil;
	element_pix = in_element_pix;
	while (element_pix != slim_pix_nil) {
		element = TPageEditor_LocateItem(self, element_pix);
		if (element->fType->fID == SLIM_EDITOR_TYPEID_ELEMENT)
			box_pix = element->fBox;
		else
			box_pix = slim_pix_nil;
		TPageEditor_UnlocateItem(self, element_pix);
		if (box_pix == slim_pix_nil) {
			if (out_inline_pix)
				*out_inline_pix = slim_pix_nil;
			return box_pix;
		}
		item = TPageEditor_LocateItem(self, box_pix);
		switch(item->uObject.fType->fID) {
		case SLIM_EDITOR_TYPEID_INLINE:
			if (inline_pix == slim_pix_nil)
				inline_pix = box_pix;
			break;
		case SLIM_EDITOR_TYPEID_LINEBREAK:
			break;
		case SLIM_EDITOR_TYPEID_BLOCK:
			if ((item->uBlock.fBlockType & SLIM_EDITOR_BOX_DISPLAYMASK) == SLIM_EDITOR_BOX_DISPLAY_TABLE) {
				block_pix = TPageEditor_LastChild(self, box_pix);
				SLIM_ASSERT(TPageEditor_ItemTypeID(self, block_pix) == SLIM_EDITOR_TYPEID_TABLE);
			} else {
				block_pix = box_pix;
			}
			if (inline_pix == slim_pix_nil)
				inline_pix = item->uBlock.fAnonInline;
			br = slim_true;
			break;
		case SLIM_EDITOR_TYPEID_TBODY:
		case SLIM_EDITOR_TYPEID_TROW:
		case SLIM_EDITOR_TYPEID_TCOLGROUP:
		case SLIM_EDITOR_TYPEID_TCOL:
			block_pix = box_pix;
			br = slim_true;
			break;
		default:
			block_pix = slim_pix_nil;
			br = slim_true;
			SLIM_ASSERT(slim_false);
			break;
		}
		TPageEditor_UnlocateItem(self, box_pix);
		if (br)
			break;
		element_pix = TPageEditor_ParentItem(self, element_pix);
	}
	if (out_inline_pix) {
		if (inline_pix == slim_pix_nil) {
			/* table-row table-row-group doesn't have inline */
			if (element_pix != slim_pix_nil) {
				element_pix = TPageEditor_ParentItem(self, element_pix);
			}
			while (element_pix != slim_pix_nil) {
				element = TPageEditor_LocateItem(self, element_pix);
				if ((element->fType->fID == SLIM_EDITOR_TYPEID_ELEMENT) && (element->fBox != slim_pix_nil)) {
					item = TPageEditor_LocateItem(self, element->fBox);
					switch(item->uObject.fType->fID) {
					case SLIM_EDITOR_TYPEID_BLOCK:
						inline_pix = item->uBlock.fAnonInline;
						break;
					case SLIM_EDITOR_TYPEID_INLINE:
						inline_pix = element->fBox;
						break;
					}
					TPageEditor_UnlocateItem(self, element->fBox);
				}
				TPageEditor_UnlocateItem(self, element_pix);
				if (inline_pix != slim_pix_nil)
					break;
				element_pix = TPageEditor_ParentItem(self, element_pix);
			}
		}
		*out_inline_pix = inline_pix;
	}
	return block_pix;
}

slim_pix
TPageEditor_MarkerPixOfListItem(TPageEditor *self, slim_pix in_listitem_box_pix, slim_pix *out_marker_inline_pix)
{
	slim_pix marker_inline_pix, marker_pix;
	TEditorItem_Block *block;
	TEditorItem_Inline *inline_item;

	SLIM_ASSERT(in_listitem_box_pix != slim_pix_nil);
	if (in_listitem_box_pix == slim_pix_nil) {
		return slim_pix_nil;
	}

	if (out_marker_inline_pix != slim_nil) {
		*out_marker_inline_pix = slim_pix_nil;
	}
	marker_inline_pix = slim_pix_nil;
	block = TPageEditor_LocateItem(self, in_listitem_box_pix);
	if (block->fBlockFlag & SLIM_EDITOR_BLOCK_HAS_MARKER) {
		if (block->fAnonInline != slim_pix_nil) {
			marker_inline_pix = TPageEditor_FirstChild(self, block->fAnonInline);
		}
	}
	TPageEditor_UnlocateItem(self, in_listitem_box_pix);
	if (marker_inline_pix == slim_pix_nil) {
		return slim_pix_nil;
	}
	inline_item = TPageEditor_LocateItem(self, marker_inline_pix);
	marker_pix = inline_item->fParagraphItem;
	TPageEditor_UnlocateItem(self, marker_inline_pix);
	if (out_marker_inline_pix != slim_nil) {
		*out_marker_inline_pix = marker_inline_pix;
	}
	return marker_pix;
}

static void
TPageEditor_ChainContext(TPageEditor *self, slim_pix in_parent_ctx, slim_pix in_ctx,
		slim_int in_z_order, slim_int in_z_type, slim_pix in_element_pix, slim_bool in_append)
{
	TEditorItem_ContextBase *ctx;
	slim_int cmp;
	slim_pix pix;
	slim_int br;

	if (in_z_order == 0){
		pix = TPageEditor_FirstChild(self, in_parent_ctx);
		br = 0;
		while (pix) {
			ctx = TPageEditor_LocateItem(self, pix);
			if (ctx->fType->fID == SLIM_EDITOR_TYPEID_FLOATBASE)
				br = 1;
			else if (ctx->fZOrder >= 0)
				br = 2;
			TPageEditor_UnlocateItem(self, pix);
			if (br)
				break;
			pix = TPageEditor_NextItem(self, pix);
		}
		if (br == 1)
			pix = TPageEditor_NextItem(self, pix);
		br = 0;
		if (in_z_type == SLIM_EDITOR_CONTEXT_Z_FLOAT){
			while (pix){
				ctx = TPageEditor_LocateItem(self, pix);
				if (ctx->fZOrder > 0 || (ctx->fContextFlag & SLIM_EDITOR_CONTEXT_ZMASK) != SLIM_EDITOR_CONTEXT_Z_FLOAT){
					br = 1;
				}else if (!in_append){
					cmp = TPageEditor_NodeCmp(self, ctx->fElementPix, SLIM_DOWN, in_element_pix, SLIM_DOWN);
					if (cmp == SLIM_NODE_CMP_FOLLOWING)
						br = 1;
				}
				TPageEditor_UnlocateItem(self, pix);
				if (br)
					break;
				pix = TPageEditor_NextItem(self, pix);
			}
		}else{
			while (pix){
				ctx = TPageEditor_LocateItem(self, pix);
				if (ctx->fZOrder > 0){
					br = 1;
				}else if (!in_append && (ctx->fContextFlag & SLIM_EDITOR_CONTEXT_ZMASK) != SLIM_EDITOR_CONTEXT_Z_FLOAT){
					cmp = TPageEditor_NodeCmp(self, ctx->fElementPix, SLIM_DOWN, in_element_pix, SLIM_DOWN);
					if (cmp == SLIM_NODE_CMP_FOLLOWING)
						br = 1;
				}
				TPageEditor_UnlocateItem(self, pix);
				if (br)
					break;
				pix = TPageEditor_NextItem(self, pix);
			}
		}
		TPageEditor_ChainChildBefore(self, in_parent_ctx, pix, in_ctx);
	}else if (in_z_order < 0){
		pix = TPageEditor_FirstChild(self, in_parent_ctx);
		br = 0;
		while (pix) {
			ctx = TPageEditor_LocateItem(self, pix);
			if (ctx->fType->fID == SLIM_EDITOR_TYPEID_FLOATBASE || ctx->fZOrder > in_z_order) {
				br = 1;
			} else if (ctx->fZOrder == in_z_order) {
				if (!in_append) {
					cmp = TPageEditor_NodeCmp(self, ctx->fElementPix, SLIM_DOWN, in_element_pix, SLIM_DOWN);
					if (cmp == SLIM_NODE_CMP_FOLLOWING)
						br = 1;
				}
			}
			TPageEditor_UnlocateItem(self, pix);
			if (br)
				break;
			pix = TPageEditor_NextItem(self, pix);
		}
		TPageEditor_ChainChildBefore(self, in_parent_ctx, pix, in_ctx);
	}else{
		pix = TPageEditor_LastChild(self, in_parent_ctx);
		br = 0;
		while (pix) {
			ctx = TPageEditor_LocateItem(self, pix);
			if (ctx->fType->fID == SLIM_EDITOR_TYPEID_FLOATBASE || ctx->fZOrder < in_z_order){
				br = 1;
			} else if (ctx->fZOrder == in_z_order) {
				if (in_append) {
					br = 1;
				} else {
					cmp = TPageEditor_NodeCmp(self, ctx->fElementPix, SLIM_DOWN, in_element_pix, SLIM_DOWN);
					if (cmp == SLIM_NODE_CMP_PRECEDING)
						br = 1;
				}
			}
			TPageEditor_UnlocateItem(self, pix);
			if (br)
				break;
			pix = TPageEditor_PrevItem(self, pix);
		}
		TPageEditor_ChainChildAfter(self, in_parent_ctx, pix, in_ctx);
	}
}

slim_pix
TPageEditor_AddContext(TPageEditor *self, slim_pix in_parent_ctx, slim_int in_z_order, slim_int in_z_type,
					   slim_decimal_fixed_point in_opacity, slim_pix in_element_pix, slim_bool in_append)
{
	slim_pix new_ctx_pix;

	SLIM_ASSERT(SLIM_IF_THEN(in_parent_ctx,
		TPageEditor_ItemTypeID(self, in_parent_ctx) == SLIM_EDITOR_TYPEID_CONTEXT ||
		TPageEditor_ItemTypeID(self, in_parent_ctx) == SLIM_EDITOR_TYPEID_FLOATCONTEXT ||
		TPageEditor_ItemTypeID(self, in_parent_ctx) == SLIM_EDITOR_TYPEID_BLOCKCONTEXT ||
		TPageEditor_ItemTypeID(self, in_parent_ctx) == SLIM_EDITOR_TYPEID_INLINECONTEXT));
	new_ctx_pix = TPageEditor_NewContext(self, in_z_type, in_z_order, in_opacity, in_element_pix);
	if (new_ctx_pix == slim_pix_nil)
		return slim_pix_nil;
	if (in_parent_ctx) {
		self->fEditorFlag |= SLIM_EDITOR_MULTILAYERHINT;
		TPageEditor_ChainContext(self, in_parent_ctx, new_ctx_pix, in_z_order, in_z_type, in_element_pix, in_append);
	}
	return new_ctx_pix;
}

slim_pix
TPageEditor_AddFloatContext(TPageEditor *self, slim_pix in_parent_ctx, slim_int in_z_order, slim_int in_z_type,
							slim_decimal_fixed_point in_opacity, slim_pix in_element_pix, slim_bool in_append)
{
	slim_pix new_ctx_pix;

	SLIM_ASSERT(SLIM_IF_THEN(in_parent_ctx,
		TPageEditor_ItemTypeID(self, in_parent_ctx) == SLIM_EDITOR_TYPEID_CONTEXT ||
		TPageEditor_ItemTypeID(self, in_parent_ctx) == SLIM_EDITOR_TYPEID_FLOATCONTEXT ||
		TPageEditor_ItemTypeID(self, in_parent_ctx) == SLIM_EDITOR_TYPEID_BLOCKCONTEXT ||
		TPageEditor_ItemTypeID(self, in_parent_ctx) == SLIM_EDITOR_TYPEID_INLINECONTEXT));
	new_ctx_pix = TPageEditor_NewFloatContext(self, in_z_type, in_z_order, in_opacity, in_element_pix);
	if (new_ctx_pix == slim_pix_nil)
		return slim_pix_nil;
	if (in_parent_ctx) {
		TPageEditor_ChainContext(self, in_parent_ctx, new_ctx_pix, in_z_order, in_z_type, in_element_pix, in_append);
	}
	return new_ctx_pix;
}

slim_pix
TPageEditor_AddBlockContext(TPageEditor *self, slim_pix in_parent_ctx, slim_int in_z_order, slim_int in_z_type,
		slim_decimal_fixed_point in_opacity, slim_pix in_element_pix, slim_pix in_block_pix, slim_bool in_append)
{
	slim_pix new_ctx_pix;

	SLIM_ASSERT(SLIM_IF_THEN(in_parent_ctx,
		TPageEditor_ItemTypeID(self, in_parent_ctx) == SLIM_EDITOR_TYPEID_CONTEXT ||
		TPageEditor_ItemTypeID(self, in_parent_ctx) == SLIM_EDITOR_TYPEID_FLOATCONTEXT ||
		TPageEditor_ItemTypeID(self, in_parent_ctx) == SLIM_EDITOR_TYPEID_BLOCKCONTEXT ||
		TPageEditor_ItemTypeID(self, in_parent_ctx) == SLIM_EDITOR_TYPEID_INLINECONTEXT));
	new_ctx_pix = TPageEditor_NewBlockContext(self, in_z_type, in_z_order, in_opacity, in_element_pix, in_block_pix);
	if (new_ctx_pix == slim_pix_nil)
		return slim_pix_nil;
	if (in_parent_ctx) {
		/* self->fEditorFlag |= SLIM_EDITOR_MULTILAYERHINT; */ /* Ugh!: the name of the hint is misleading... */
		TPageEditor_ChainContext(self, in_parent_ctx, new_ctx_pix, in_z_order, in_z_type, in_element_pix, in_append);
	}
	return new_ctx_pix;
}

slim_pix
TPageEditor_AddInlineContext(TPageEditor *self, slim_pix in_parent_ctx, slim_int in_z_order, slim_int in_z_type,
		slim_decimal_fixed_point in_opacity, slim_pix in_element_pix, slim_pix in_block_pix, slim_pix in_inline_pix, slim_bool in_append)
{
	slim_pix new_ctx_pix;

	SLIM_ASSERT(SLIM_IF_THEN(in_parent_ctx,
		TPageEditor_ItemTypeID(self, in_parent_ctx) == SLIM_EDITOR_TYPEID_CONTEXT ||
		TPageEditor_ItemTypeID(self, in_parent_ctx) == SLIM_EDITOR_TYPEID_FLOATCONTEXT ||
		TPageEditor_ItemTypeID(self, in_parent_ctx) == SLIM_EDITOR_TYPEID_BLOCKCONTEXT ||
		TPageEditor_ItemTypeID(self, in_parent_ctx) == SLIM_EDITOR_TYPEID_INLINECONTEXT));
	new_ctx_pix = TPageEditor_NewInlineContext(self, in_z_type, in_z_order, in_opacity, in_element_pix, in_block_pix, in_inline_pix);
	if (new_ctx_pix == slim_pix_nil)
		return slim_pix_nil;
	if (in_parent_ctx) {
		/* self->fEditorFlag |= SLIM_EDITOR_MULTILAYERHINT; */ /* Ugh!: the name of the hint is misleading... */
		TPageEditor_ChainContext(self, in_parent_ctx, new_ctx_pix, in_z_order, in_z_type, in_element_pix, in_append);
	}
	return new_ctx_pix;
}

slim_pix
TPageEditor_AddFloatBase(TPageEditor *self, slim_pix in_parent_ctx_or_cell, slim_int in_fb_flag)
{
	slim_pix floatbase_pix, band_root_pix, band_pix;
	TEditorItem_ContextBase *ctx;
	TEditorItem_FloatBase *floatbase;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_ctx_or_cell) == SLIM_EDITOR_TYPEID_CONTEXT ||
		TPageEditor_ItemTypeID(self, in_parent_ctx_or_cell) == SLIM_EDITOR_TYPEID_FLOATCONTEXT ||
		TPageEditor_ItemTypeID(self, in_parent_ctx_or_cell) == SLIM_EDITOR_TYPEID_TCELL ||
		TPageEditor_ItemTypeID(self, in_parent_ctx_or_cell) == SLIM_EDITOR_TYPEID_TCAPTION ||
		TPageEditor_ItemTypeID(self, in_parent_ctx_or_cell) == SLIM_EDITOR_TYPEID_MARQUEE ||
		TPageEditor_ItemTypeID(self, in_parent_ctx_or_cell) == SLIM_EDITOR_TYPEID_SCROLL);
	band_root_pix = TPageEditor_NewFloatRoot(self);
	if (band_root_pix == slim_pix_nil)
		return slim_pix_nil;
	band_pix = TPageEditor_NewFloatBand(self);
	if (band_pix == slim_pix_nil)
		return slim_pix_nil;
	floatbase_pix = TPageEditor_NewFloatBase(self, band_root_pix, SLIM_FLAG_NONE, in_fb_flag);
	if (floatbase_pix == slim_pix_nil)
		return slim_pix_nil;
	TPageEditor_ChainChildLast(self, in_parent_ctx_or_cell, floatbase_pix);
	TPageEditor_ChainChildLast(self, band_root_pix, band_pix);
	ctx = TPageEditor_LocateItem(self, in_parent_ctx_or_cell);
	switch (ctx->fType->fID) {
	case SLIM_EDITOR_TYPEID_CONTEXT:
		floatbase = TPageEditor_LocateItem(self, floatbase_pix);
		floatbase->fContext = in_parent_ctx_or_cell;
		TPageEditor_UnlocateItem(self, floatbase_pix);
		((TEditorItem_Context *)ctx)->fFloatBase = floatbase_pix;
		break;
	case SLIM_EDITOR_TYPEID_FLOATCONTEXT:
		floatbase = TPageEditor_LocateItem(self, floatbase_pix);
		floatbase->fContext = in_parent_ctx_or_cell;
		TPageEditor_UnlocateItem(self, floatbase_pix);
		((TEditorItem_FloatContext *)ctx)->fFloatBase = floatbase_pix;
		break;
	default:
		break;
	}
	TPageEditor_UnlocateItem(self, in_parent_ctx_or_cell);
	return floatbase_pix;
}

slim_pix
TPageEditor_AddAnonFloatBase(TPageEditor *self, slim_pix in_parent_ctx_or_cell)
{
	slim_pix floatbase_pix, band_root_pix, band_pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_ctx_or_cell) == SLIM_EDITOR_TYPEID_TCELL);
	band_root_pix = TPageEditor_NewFloatRoot(self);
	if (band_root_pix == slim_pix_nil)
		return slim_pix_nil;
	band_pix = TPageEditor_NewFloatBand(self);
	if (band_pix == slim_pix_nil)
		return slim_pix_nil;
	floatbase_pix = TPageEditor_NewFloatBase(self, band_root_pix, SLIM_EDITOR_COMMONVARIANT_ANONYMOUS,
		SLIM_EDITOR_FLOATBASE_TABLECELL|SLIM_EDITOR_FLOATBASE_NORMALFLOW);
	if (floatbase_pix == slim_pix_nil)
		return slim_pix_nil;
	TPageEditor_ChainChildLast(self, in_parent_ctx_or_cell, floatbase_pix);
	TPageEditor_ChainChildLast(self, band_root_pix, band_pix);
	return floatbase_pix;
}

slim_pix
TPageEditor_AddFloatBaseToBlock(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_int in_fb_flag)
{
	slim_pix floatbase_pix, band_root_pix, band_pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	band_root_pix = TPageEditor_NewFloatRoot(self);
	if (band_root_pix == slim_pix_nil)
		return slim_pix_nil;
	band_pix = TPageEditor_NewFloatBand(self);
	if (band_pix == slim_pix_nil)
		return slim_pix_nil;
	floatbase_pix = TPageEditor_NewFloatBase(self, band_root_pix, SLIM_FLAG_NONE, in_fb_flag);
	if (floatbase_pix == slim_pix_nil)
		return slim_pix_nil;
	TPageEditor_ChainChildBefore(self, in_parent_pix, in_before_this, floatbase_pix);
	TPageEditor_ChainChildLast(self, band_root_pix, band_pix);
	self->fEditorFlag |= SLIM_EDITOR_TABLECELLHINT;
	return floatbase_pix;
}

slim_pix
TPageEditor_AddBlock(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_int in_block_type)
{
	slim_pix pix;
	slim_pix para_pix;
	TEditorItem_Paragraph *para;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_FLOATBASE ||
		TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_BLOCK ||
		TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_TCELL);
	pix = TPageEditor_NewBlock(self, in_block_type, SLIM_FLAG_NONE);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT)
		TPageEditor_MarkContextDirty(self, in_parent_pix);
	TPageEditor_ChainChildBefore(self, in_parent_pix, in_before_this, pix);
	para_pix = TPageEditor_PrevItem(self, pix);
	if (para_pix != slim_pix_nil && TPageEditor_ItemTypeID(self, para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH){
		para = TPageEditor_LocateItem(self, para_pix);
		SLIM_ASSERT(SLIM_IF_THEN(in_before_this == slim_pix_nil, !(para->fParaFlag & SLIM_EDITOR_PARA_CLOSED)));
		para->fParaFlag |= SLIM_EDITOR_PARA_CLOSED;
		TPageEditor_UnlocateItem(self, para_pix);
	}
	return pix;
}

slim_pix
TPageEditor_AddAnonBlock(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_int in_block_type)
{
	slim_pix pix;
	slim_pix para_pix;
	TEditorItem_Paragraph *para;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_FLOATBASE ||
		TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_BLOCK ||
		TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_TCELL);
	pix = TPageEditor_NewBlock(self, in_block_type, SLIM_EDITOR_COMMONVARIANT_ANONYMOUS);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT)
		TPageEditor_MarkContextDirty(self, in_parent_pix);
	TPageEditor_ChainChildBefore(self, in_parent_pix, in_before_this, pix);
	para_pix = TPageEditor_PrevItem(self, pix);
	if (para_pix != slim_pix_nil && TPageEditor_ItemTypeID(self, para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH){
		para = TPageEditor_LocateItem(self, para_pix);
		SLIM_ASSERT(SLIM_IF_THEN(in_before_this == slim_pix_nil, !(para->fParaFlag & SLIM_EDITOR_PARA_CLOSED)));
		para->fParaFlag |= SLIM_EDITOR_PARA_CLOSED;
		TPageEditor_UnlocateItem(self, para_pix);
	}
	return pix;
}

slim_pix
TPageEditor_AddTable(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_int in_variant_flag)
{
	slim_pix pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	pix = TPageEditor_NewTable(self, in_variant_flag);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT)
		TPageEditor_MarkContextDirty(self, in_parent_pix);
	TPageEditor_ChainChildBefore(self, in_parent_pix, in_before_this, pix);
	self->fEditorFlag |= SLIM_EDITOR_TABLECELLHINT;
	return pix;
}

slim_pix
TPageEditor_AddAnonTable(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_pix *out_table_pix)
{
	slim_pix block_pix, anon_inline_pix, table_pix;
	TEditorItem_Block *block;
	TEditorItem_Table *table;

	block_pix = TPageEditor_AddAnonBlock(self, in_parent_pix, in_before_this, SLIM_EDITOR_BOX_TABLE);
	if (block_pix == slim_pix_nil)
		return slim_pix_nil;
	/* append anonymous inline */
	anon_inline_pix = TPageEditor_AddInline(self, slim_pix_nil, slim_pix_nil);
	if (anon_inline_pix == slim_pix_nil)
		return slim_pix_nil;
	table_pix = TPageEditor_AddTable(self, block_pix, slim_pix_nil, SLIM_EDITOR_COMMONVARIANT_ANONYMOUS);
	if (table_pix == slim_pix_nil)
		return slim_pix_nil;
	block = TPageEditor_LocateItem(self, block_pix);
	block->fAnonInline = anon_inline_pix;
	TPageEditor_UnlocateItem(self, block_pix);

	table = TPageEditor_LocateItem(self, table_pix);
	table->fStyle.fWidth = 0;
	table->fStyle.fWidthIsAuto = slim_true;
	table->fStyle.fHeight = -1;
	table->fStyle.fBorderWidth[SLIM_STYLE_TOP] = 0;
	table->fStyle.fBorderWidth[SLIM_STYLE_RIGHT] = 0;
	table->fStyle.fBorderWidth[SLIM_STYLE_BOTTOM] = 0;
	table->fStyle.fBorderWidth[SLIM_STYLE_LEFT] = 0;
	table->fStyle.fPadding[SLIM_STYLE_TOP] = 0;
	table->fStyle.fPadding[SLIM_STYLE_RIGHT] = 0;
	table->fStyle.fPadding[SLIM_STYLE_BOTTOM] = 0;
	table->fStyle.fPadding[SLIM_STYLE_LEFT] = 0;
	table->fStyle.fHSpacing = table->fStyle.fVSpacing = 0;
	table->fStyle.fBorderCollapse = SLIM_STYLE_ENUM_SEPARATE;
	table->fStyle.fTableAlign = SLIM_STYLE_ENUM_LEFT; /* Ugh!: */
	table->fStyle.fFrame = SLIM_FLAG_NONE;
	table->fStyle.fRules = SLIM_FLAG_NONE;
	table->fStyle.fTableLayout = SLIM_STYLE_ENUM_AUTO;

	table->fDisplayStyle.fBackgroundAttachment = SLIM_STYLE_ENUM_SCROLL;
	table->fDisplayStyle.fBackgroundImage = slim_pix_nil;
	table->fDisplayStyle.fBackgroundPosition[SLIM_STYLE_X] = 0;
	table->fDisplayStyle.fBackgroundPosition[SLIM_STYLE_Y] = 0;
	table->fDisplayStyle.fBackgroundPositionUnit[SLIM_STYLE_X] = SLIM_STYLE_UNIT_PX;
	table->fDisplayStyle.fBackgroundPositionUnit[SLIM_STYLE_Y] = SLIM_STYLE_UNIT_PX;
	table->fDisplayStyle.fBackgroundRepeat = SLIM_STYLE_ENUM_REPEAT;
	table->fDisplayStyle.fBorderColor[SLIM_STYLE_TOP] = SLIM_COLOR_BLACK;
	table->fDisplayStyle.fBorderColor[SLIM_STYLE_RIGHT] = SLIM_COLOR_BLACK;
	table->fDisplayStyle.fBorderColor[SLIM_STYLE_BOTTOM] = SLIM_COLOR_BLACK;
	table->fDisplayStyle.fBorderColor[SLIM_STYLE_LEFT] = SLIM_COLOR_BLACK;
	table->fDisplayStyle.fBorderStyle[SLIM_STYLE_TOP] = SLIM_STYLE_ENUM_NONE;
	table->fDisplayStyle.fBorderStyle[SLIM_STYLE_RIGHT] = SLIM_STYLE_ENUM_NONE;
	table->fDisplayStyle.fBorderStyle[SLIM_STYLE_BOTTOM] = SLIM_STYLE_ENUM_NONE;
	table->fDisplayStyle.fBorderStyle[SLIM_STYLE_LEFT] = SLIM_STYLE_ENUM_NONE;
	table->fDisplayStyle.fBackgroundColor = SLIM_COLOR_TRANSPARENT;
	table->fDisplayStyle.fVisibility = SLIM_STYLE_ENUM_VISIBLE;
	TPageEditor_UnlocateItem(self, table_pix);
	*out_table_pix = table_pix;
	return block_pix;
}

slim_pix
TPageEditor_AddTCaption(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this)
{
	slim_pix pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_TABLE);
	pix = TPageEditor_NewTCaption(self);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT)
		TPageEditor_MarkContextDirty(self, in_parent_pix);
	TPageEditor_ChainChildBefore(self, in_parent_pix, in_before_this, pix);
	self->fEditorFlag |= SLIM_EDITOR_TABLECELLHINT;
	return pix;
}

slim_pix
TPageEditor_AddTBody(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_int in_variant_flag)
{
	slim_pix pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_TABLE);
	pix = TPageEditor_NewTBody(self, in_variant_flag);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT)
		TPageEditor_MarkContextDirty(self, in_parent_pix);
	TPageEditor_ChainChildBefore(self, in_parent_pix, in_before_this, pix);
	return pix;
}

slim_pix
TPageEditor_AddTRow(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_int in_variant_flag)
{
	slim_pix pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_TBODY);
	pix = TPageEditor_NewTRow(self, in_variant_flag);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT)
		TPageEditor_MarkContextDirty(self, in_parent_pix);
	TPageEditor_ChainChildBefore(self, in_parent_pix, in_before_this, pix);
	return pix;
}

slim_pix
TPageEditor_AddTCell(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_int in_variant_flag)
{
	slim_pix pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_TROW);
	pix = TPageEditor_NewTCell(self, in_variant_flag);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT)
		TPageEditor_MarkContextDirty(self, in_parent_pix);
	TPageEditor_ChainChildBefore(self, in_parent_pix, in_before_this, pix);
	self->fEditorFlag |= SLIM_EDITOR_TABLECELLHINT;
	return pix;
}

slim_pix
TPageEditor_AddAnonTCell(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_pix *out_block_pix)
{
	slim_pix tcell_pix, floatbase_pix, block_pix, anon_inline_pix;
	TEditorItem_TCell *tcell;
	TEditorItem_Block *block;

	tcell_pix = TPageEditor_AddTCell(self, in_parent_pix, in_before_this, SLIM_EDITOR_COMMONVARIANT_ANONYMOUS);
	if (tcell_pix == slim_pix_nil)
		return slim_pix_nil;
	floatbase_pix = TPageEditor_AddAnonFloatBase(self, tcell_pix);
	if (floatbase_pix == slim_pix_nil)
		return slim_pix_nil;
	block_pix = TPageEditor_AddAnonBlock(self, floatbase_pix, slim_pix_nil, SLIM_EDITOR_BOX_TCELL);
	if (block_pix == slim_pix_nil)
		return slim_pix_nil;
	anon_inline_pix = TPageEditor_AddInline(self, slim_pix_nil, slim_pix_nil);
	if (anon_inline_pix == slim_pix_nil)
		return slim_pix_nil;

	block = TPageEditor_LocateItem(self, block_pix);
	block->fBlockFlag |= SLIM_EDITOR_BLOCK_FLOATBASE_CHILD;
	block->fAnonInline = anon_inline_pix;
	TPageEditor_UnlocateItem(self, block_pix);

	tcell = TPageEditor_LocateItem(self, tcell_pix);
	tcell->fRowSpan = tcell->fColSpan = 1;
	tcell->fStyle.fWidth = -1;
	tcell->fStyle.fHeight = -1;
	TPageEditor_UnlocateItem(self, tcell_pix);
	if (out_block_pix)
		*out_block_pix = block_pix;
	return tcell_pix;
}

slim_pix
TPageEditor_AddTColGroup(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this,
						 TEditorItem_TColGroup *in_info, slim_int in_variant_flag)
{
	slim_pix pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_TABLE);
	pix = TPageEditor_NewTColGroup(self, in_info, in_variant_flag);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT)
		TPageEditor_MarkContextDirty(self, in_parent_pix);
	TPageEditor_ChainChildBefore(self, in_parent_pix, in_before_this, pix);
	return pix;
}

slim_pix
TPageEditor_AddTCol(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this,
					TEditorItem_TCol *in_info)
{
	slim_pix pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_TCOLGROUP);
	pix = TPageEditor_NewTCol(self, in_info);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT)
		TPageEditor_MarkContextDirty(self, in_parent_pix);
	TPageEditor_ChainChildBefore(self, in_parent_pix, in_before_this, pix);
	return pix;
}

slim_pix
TPageEditor_AddParagraph(TPageEditor *self, slim_pix in_parent_block, slim_pix in_before_this)
{
	slim_pix para_pix, line_root_pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_block) == SLIM_EDITOR_TYPEID_BLOCK);
	line_root_pix = TPageEditor_NewLineRoot(self);
	if (line_root_pix == slim_pix_nil)
		return slim_pix_nil;
	para_pix = TPageEditor_NewParagraph(self, line_root_pix);
	if (para_pix == slim_pix_nil)
		return slim_pix_nil;
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT)
		TPageEditor_MarkContextDirty(self, in_parent_block);
	TPageEditor_ChainChildBefore(self, in_parent_block, in_before_this, para_pix);
	return para_pix;
}

slim_pix
TPageEditor_AddInline(TPageEditor *self, slim_pix in_parent_inline, slim_pix in_before_this)
{
	slim_pix pix;
	TEditorItem_Inline *parent, *inline_item;

	SLIM_ASSERT(SLIM_IF_THEN(in_parent_inline,
		TPageEditor_ItemTypeID(self, in_parent_inline) == SLIM_EDITOR_TYPEID_INLINE));
	pix = TPageEditor_NewInline(self);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	if (in_parent_inline){
		TPageEditor_ChainChildBefore(self, in_parent_inline, in_before_this, pix);
		/* inherit the parent inline context for relative inline */
		parent = TPageEditor_LocateItem(self, in_parent_inline);
		inline_item = TPageEditor_LocateItem(self, pix);
		inline_item->fInlineContext = parent->fInlineContext;
		TPageEditor_UnlocateItem(self, in_parent_inline);
		TPageEditor_UnlocateItem(self, pix);
	}
	return pix;
}

slim_pix
TPageEditor_AddRelativeInline(TPageEditor *self, slim_pix in_parent_inline, slim_pix in_before_this)
{
	slim_pix pix;
	TEditorItem_Inline *parent, *inline_item;

	SLIM_ASSERT(SLIM_IF_THEN(in_parent_inline,
		TPageEditor_ItemTypeID(self, in_parent_inline) == SLIM_EDITOR_TYPEID_INLINE));
	pix = TPageEditor_NewRelativeInline(self);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	if (in_parent_inline) {
		TPageEditor_ChainChildBefore(self, in_parent_inline, in_before_this, pix);
		/* inherit the parent inline context for relative inline */
		parent = TPageEditor_LocateItem(self, in_parent_inline);
		inline_item = TPageEditor_LocateItem(self, pix);
		inline_item->fInlineContext = parent->fInlineContext;
		TPageEditor_UnlocateItem(self, in_parent_inline);
		TPageEditor_UnlocateItem(self, pix);
	}
	return pix;
}

slim_pix
TPageEditor_AddText(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this, slim_pix in_inline,
	slim_int in_off, slim_int in_len)
{
	slim_pix text_frag_pix, pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH);
	text_frag_pix = TPageEditor_NewTextFragment(self, in_off, in_len);
	if (text_frag_pix == slim_pix_nil)
		return slim_pix_nil;
	pix = TPageEditor_NewText(self, in_inline, in_off, in_len);
	if (pix == slim_pix_nil){
		TPageEditor_RemoveItem(self, text_frag_pix);
		return slim_pix_nil;
	}
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT)
		TPageEditor_MarkContextDirty(self, in_para_pix);
	TPageEditor_ChainChildBefore(self, in_para_pix, in_before_this, pix);
	TPageEditor_ChainChildLast(self, pix, text_frag_pix);
	return pix;
}

void
TPageEditor_FreeContentString(TPageEditor *self, slim_int in_off, slim_int in_len)
{
	if (!TContentString_IsEnableFreeList(&self->fContentString)) {
		TContentString_EnableFreeList(&self->fContentString);
	}
	TContentString_Free(&self->fContentString, in_off, in_len);
}

static slim_bool
TPageEditor_WriteCasedContentString(TPageEditor *self, slim_int in_off, slim_int in_len,
									slim_bool in_to_upper, slim_int *out_off, slim_int *out_len)
{
	slim_bool ok;
	slim_char *str, *tr_str;
	slim_int charset, offset, length, tr_strlen;
	TPageOutline *outline;

	outline = TPageEditor_PageOutline(self);
	str = TPageOutline_LockContentString(outline, in_off);
	charset = TPageOutline_ContentStringCharSet(outline);

	tr_str = slim_memory_zeroalloc(in_len * 3 * sizeof(slim_char));
	if (!tr_str) {
		goto error_exit;
	}
	tr_strlen = CharSet_ChangeCase(str, in_len, tr_str, charset, in_to_upper);
	ok = TContentString_WriteContentStringX(&self->fContentString, tr_str, tr_strlen,
											 SLIM_CONTSTR_TEXTFLAG_PRE, &offset, &length);
	slim_memory_free(tr_str);

	if (!ok) {
		goto error_exit;
	}

	if (out_off) {
		*out_off = offset;
	}
	if (out_len) {
		*out_len = length;
	}

	TPageOutline_UnlockContentString(outline);
	return slim_true;

 error_exit:
	TPageOutline_UnlockContentString(outline);
	return slim_false;
}

enum {
	SLIM_EDITOR_CAPITALIZE_NONE = 0,
	SLIM_EDITOR_CAPITALIZE_CURRENT_CHAR,
	SLIM_EDITOR_CAPITALIZE_NEXT_CHAR
};

static slim_bool
TPageEditor_NeedCapitalizeFirstChar(TPageEditor *self, slim_pix in_textnode_pix)
{
	TPageEditorTraverse trav;
	TPageOutline *outline;
	slim_pix pix, textnode_pix, box_pix;
	slim_int dir, offset, length, charset, type_id, bind_type;
	slim_char *outline_str;
	slim_bool is_ignorable, is_cased, is_separate, need_capitalize;
	slim_offlen lastchar;
	TEditorItem_TextNode *textnode;

	SLIM_ASSERT(in_textnode_pix != slim_pix_nil);

	outline = TPageEditor_PageOutline(self);
	outline_str = TPageOutline_LockContentString(outline, 0);
	charset = TPageOutline_ContentStringCharSet(outline);
	need_capitalize = slim_true;

	TPageEditorTraverse_Initialize(&trav, in_textnode_pix, SLIM_DOWN);
	TPageEditorTraverse_Prev(&trav, &self->fTree.fBase, &pix, &dir);
	while (pix != slim_pix_nil) {
		TPageEditorTraverse_Prev(&trav, &self->fTree.fBase, &pix, &dir);
		type_id = TPageEditor_ItemTypeID(self, pix);
		textnode_pix = slim_pix_nil;
		if (dir == SLIM_DOWN) {
			switch (type_id) {
			case SLIM_EDITOR_TYPEID_TEXTNODE:
				textnode_pix = pix;
				break;
			case SLIM_EDITOR_TYPEID_ELEMENT:
				bind_type = TPageEditor_ElementBindType(self, pix);
				switch (bind_type) {
				case SLIM_EDITOR_BIND_NONE:
					TPageEditorTraverse_SkipDescendants(&trav);
					break;
				case SLIM_EDITOR_BIND_INLINE:
					break;
				default:
					pix = slim_pix_nil;
					break;
				}
				break;
			default:
				break;
			}
		} else {
			if (type_id == SLIM_EDITOR_TYPEID_ELEMENT) {
				bind_type = TPageEditor_ElementBindType(self, pix);
				switch (bind_type) {
				case SLIM_EDITOR_BIND_NONE:
				case SLIM_EDITOR_BIND_INLINE:
					break;
				default:
					pix = slim_pix_nil;
					break;
				}
			}
		}
		if (textnode_pix == slim_pix_nil)
			continue;

		textnode = TPageEditor_LocateItem(self, textnode_pix);
		offset = textnode->fText.off;
		length = textnode->fText.len;
		box_pix = textnode->fBox;
		TPageEditor_UnlocateItem(self, textnode_pix);

		lastchar.off = lastchar.len = 0;
		is_ignorable = is_cased = slim_false;

		while (length > 0) {
			slim_i18n_find_lastchar(outline_str, offset, length, charset, &lastchar);
			is_ignorable = slim_i18n_is_ignorable(outline_str + lastchar.off, lastchar.len, charset);
			if (!is_ignorable)
				break;
			length -= lastchar.len;
		}

		/* check : lastchar (and, not ignorable char) is cased or not */
		if ((lastchar.len != 0) && (length > 0)) {
			is_cased = slim_i18n_is_cased(outline_str + lastchar.off, lastchar.len, charset);
			if (is_cased) {
				need_capitalize = slim_false;
			} else {
				is_separate = TPageEditor_IsSeparateChar(self, box_pix, outline_str + lastchar.off, lastchar.len, charset);
				if (!is_separate) {
					need_capitalize = slim_false;
				}
			}
			break;
		}
	}
	TPageOutline_UnlockContentString(outline);
	return need_capitalize;
}

static slim_pix
TPageEditor_MakeCapitalizedText(TPageEditor *self, slim_pix in_inline, slim_int in_off, slim_int in_len,
								slim_int in_style, slim_pix in_text_node_pix)
{
	TPageOutline *outline;
	slim_int charset, offset, length, last_offset, pending_len;
	slim_int state, bytes, tr_offset, tr_length, type_id;
	slim_char *str;
	slim_pix text_pix, text_frag_pix;
	TI18NCharLenInfo chlen_info;
	slim_bool ok, is_separate, is_ignorable, is_prev_separate;
	TEditorItem *item;

	SLIM_ASSERT(in_text_node_pix != slim_pix_nil);

	if (in_len == 0) {
		offset = in_off; length = in_len;
		text_frag_pix = TPageEditor_NewTextFragment(self, offset, length);
		if (text_frag_pix == slim_pix_nil) {
			return slim_pix_nil;
		}
		text_pix = TPageEditor_NewText(self, in_inline, offset, length);
		if (text_pix == slim_pix_nil){
			TPageEditor_RemoveItem(self, text_frag_pix);
			return slim_pix_nil;
		}
		TPageEditor_ChainChildLast(self, text_pix, text_frag_pix);
		return text_pix;
	}

	text_pix = TPageEditor_NewText(self, in_inline, in_off, in_len);
	if (text_pix == slim_pix_nil) {
		return slim_pix_nil;
	}
	if (TPageEditor_NeedCapitalizeFirstChar(self, in_text_node_pix)) {
		state = SLIM_EDITOR_CAPITALIZE_CURRENT_CHAR;
	} else {
		state = SLIM_EDITOR_CAPITALIZE_NONE;
	}

	outline = TPageEditor_PageOutline(self);
	charset = TPageOutline_ContentStringCharSet(outline);
	offset = last_offset = in_off;
	length = in_len;
	pending_len = 0;
	str = TPageOutline_LockContentString(outline, 0);
	ok = slim_true;
	is_ignorable = is_prev_separate = is_separate = slim_false;

	while (length > 0) {
		TI18NCharLenInfo_Init(&chlen_info, charset);
		bytes = slim_i18n_fastcharlen(str + offset, length, &chlen_info);
		bytes = SLIM_ABS(bytes);
		if (bytes == 0) {
			pending_len = length;
			break;
		}
		is_ignorable = slim_i18n_is_ignorable(str + offset, bytes, charset);
		is_separate = TPageEditor_IsSeparateChar(self, slim_pix_nil, str + offset, bytes, charset);

		if (state == SLIM_EDITOR_CAPITALIZE_NEXT_CHAR) {
			state = SLIM_EDITOR_CAPITALIZE_CURRENT_CHAR;
		}
		if (is_separate) {
			state = SLIM_EDITOR_CAPITALIZE_NEXT_CHAR;
		} else {
			if (is_ignorable && !is_prev_separate) {
				state = SLIM_EDITOR_CAPITALIZE_CURRENT_CHAR;
			}
		}
		is_prev_separate = is_separate;

		switch (state) {
		case SLIM_EDITOR_CAPITALIZE_CURRENT_CHAR:
			if (pending_len > 0) {
				text_frag_pix = TPageEditor_NewTextFragment(self, last_offset, pending_len);
				pending_len = 0;
				if (text_frag_pix != slim_pix_nil) {
					TPageEditor_ChainChildLast(self, text_pix, text_frag_pix);
				} else {
					ok = slim_false;
					break;
				}
			}
			ok = TPageEditor_WriteCasedContentString(self, offset, bytes, slim_true /* upper case */,
													 &tr_offset, &tr_length);
			if (ok) {
				text_frag_pix = TPageEditor_NewTextFragment_Editor(self, tr_offset, tr_length, offset, bytes);
				if (text_frag_pix != slim_pix_nil) {
					TPageEditor_ChainChildLast(self, text_pix, text_frag_pix);
				} else {
					TPageEditor_FreeContentString(self, tr_offset, tr_length);
					ok = slim_false;
				}
			}
			if (!ok) {
				break;
			}
			offset += bytes; length -= bytes;
			last_offset = offset;
			break;
		case SLIM_EDITOR_CAPITALIZE_NEXT_CHAR:
		case SLIM_EDITOR_CAPITALIZE_NONE:
			offset += bytes; length -= bytes;
			pending_len += bytes;
			break;
		default:
			SLIM_ASSERT(slim_false);
		}
		if (state != SLIM_EDITOR_CAPITALIZE_NEXT_CHAR) {
			state = SLIM_EDITOR_CAPITALIZE_NONE;
		}
		if (!ok) {
			pending_len = 0;
			break;
		}
	}
	TPageOutline_UnlockContentString(outline);

	/* rest */
	if (pending_len > 0) {
		text_frag_pix = TPageEditor_NewTextFragment(self, last_offset, pending_len);
		if (text_frag_pix != slim_pix_nil) {
			TPageEditor_ChainChildLast(self, text_pix, text_frag_pix);
			ok = slim_true;
		} else {
			ok = slim_false;
		}
	}

	if (!ok) {
		text_frag_pix = TPageEditor_FirstChild(self, text_pix);
		while (text_frag_pix != slim_pix_nil) {
			type_id = TPageEditor_ItemTypeID(self, text_frag_pix);
			if (type_id == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR) {
				TPageEditor_TextFragment_OffLen(self, text_frag_pix, &offset, &length);
				TPageEditor_FreeContentString(self, offset, length);
			}
			TPageEditor_RemoveItem(self, text_frag_pix);
			text_frag_pix = TPageEditor_FirstChild(self, text_pix);
		}
		TPageEditor_RemoveItem(self, text_pix);
		text_pix = slim_pix_nil;
	} else {
		item = TPageEditor_LocateItem(self, text_pix);
		item->uText.fTextNode = in_text_node_pix;
		TPageEditor_UnlocateItem(self, text_pix);
		item = TPageEditor_LocateItem(self, in_text_node_pix);
		item->uTextNode.fText.off = in_off;
		item->uTextNode.fText.len = in_len;
		TPageEditor_UnlocateItem(self, in_text_node_pix);
	}
	return text_pix;
}

slim_pix
TPageEditor_MakeTransformedText(TPageEditor *self, slim_pix in_inline, slim_int in_off, slim_int in_len,
								slim_int in_style, slim_pix in_text_node_pix)
{
	slim_int offset, length;
	slim_bool to_upper = slim_false;
	slim_pix text_pix = slim_pix_nil, text_frag_pix;
	slim_bool ok;

	switch (in_style) {
	case SLIM_STYLE_ENUM_UPPERCASE:
		to_upper = slim_true;
		/* fall through */
	case SLIM_STYLE_ENUM_LOWERCASE:
		ok = TPageEditor_WriteCasedContentString(self, in_off, in_len, to_upper, &offset, &length);
		if (ok) {
			text_frag_pix = TPageEditor_NewTextFragment_Editor(self, offset, length, in_off, in_len);
			if (text_frag_pix == slim_pix_nil) {
				TPageEditor_FreeContentString(self, offset, length);
				break;
			}
			text_pix = TPageEditor_NewTransformedText(self, in_inline, offset, length);
			if (text_pix == slim_pix_nil){
				TPageEditor_FreeContentString(self, offset, length);
				TPageEditor_RemoveItem(self, text_frag_pix);
				break;
			}
			TPageEditor_ChainChildLast(self, text_pix, text_frag_pix);
		}
		break;
	case SLIM_STYLE_ENUM_CAPITALIZE:
		text_pix = TPageEditor_MakeCapitalizedText(self, in_inline, in_off, in_len, in_style, in_text_node_pix);
		break;
	case SLIM_STYLE_ENUM_NONE:
		offset = in_off; length = in_len;
		text_frag_pix = TPageEditor_NewTextFragment(self, offset, length);
		if (text_frag_pix == slim_pix_nil) {
			break;
		}
		text_pix = TPageEditor_NewText(self, in_inline, offset, length);
		if (text_pix == slim_pix_nil){
			TPageEditor_RemoveItem(self, text_frag_pix);
			break;
		}
		TPageEditor_ChainChildLast(self, text_pix, text_frag_pix);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return text_pix;
}

slim_pix
TPageEditor_AddTransformedText(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this,
							   slim_pix in_text_node_pix, slim_pix in_inline,
							   slim_int in_off, slim_int in_len, slim_int in_style)
{
	slim_pix text_pix;

	text_pix = TPageEditor_MakeTransformedText(self, in_inline, in_off, in_len, in_style, in_text_node_pix);
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT)
		TPageEditor_MarkContextDirty(self, in_para_pix);
	if (text_pix != slim_pix_nil) {
		TPageEditor_ChainChildBefore(self, in_para_pix, in_before_this, text_pix);
	}
	return text_pix;
}

slim_pix
TPageEditor_AddNBSPText(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this, slim_pix in_inline,
	slim_int in_off, slim_int in_len)
{
	slim_pix text_frag_pix, pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH);
	text_frag_pix = TPageEditor_NewTextFragment(self, in_off, in_len);
	if (text_frag_pix == slim_pix_nil)
		return slim_pix_nil;
	pix = TPageEditor_NewNBSPText(self, in_inline, in_off, in_len);
	if (pix == slim_pix_nil){
		TPageEditor_RemoveItem(self, text_frag_pix);
		return slim_pix_nil;
	}
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT)
		TPageEditor_MarkContextDirty(self, in_para_pix);
	TPageEditor_ChainChildBefore(self, in_para_pix, in_before_this, pix);
	TPageEditor_ChainChildLast(self, pix, text_frag_pix);
	return pix;
}

slim_pix
TPageEditor_AddSHYText(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this, slim_pix in_inline,
	slim_int in_off, slim_int in_len)
{
	slim_pix text_frag_pix, pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH);
	text_frag_pix = TPageEditor_NewTextFragment(self, in_off, in_len);
	if (text_frag_pix == slim_pix_nil)
		return slim_pix_nil;
	pix = TPageEditor_NewSHYText(self, in_inline, in_off, in_len);
	if (pix == slim_pix_nil){
		TPageEditor_RemoveItem(self, text_frag_pix);
		return slim_pix_nil;
	}
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT)
		TPageEditor_MarkContextDirty(self, in_para_pix);
	TPageEditor_ChainChildBefore(self, in_para_pix, in_before_this, pix);
	TPageEditor_ChainChildLast(self, pix, text_frag_pix);
	return pix;
}

slim_int
TPageEditor_ModifyText(TPageEditor *self, slim_pix in_text_pix, slim_int in_new_off, slim_int in_new_len, slim_int in_diff, slim_int *out_y, slim_pix in_text_node_pix, slim_bool in_is_append_text)
{
	TEditorItem_TextNode *text_node;
	TEditorItem *item;
	slim_int offset, length, style, old_offset, old_length, type_id;
	slim_bool to_upper = slim_false, ok, expand_length, is_nbsp_text, is_shy_text;
	slim_pix inline_pix, para_pix, text_frag_pix, text_pix, new_text_pix;
	slim_int outline_diff, editor_diff, y;

	SLIM_ASSERT(TPageEditor_IsItemTypeID_Text(self, in_text_pix));

	TPageEditor_Text_OffLen(self, in_text_pix, &old_offset, &old_length);
	offset = in_new_off;
	length = in_new_len;
	outline_diff = in_diff;
	editor_diff = 0;
	new_text_pix = slim_pix_nil;

	item = TPageEditor_LocateItem(self, in_text_pix);
	inline_pix = item->uTextBase.fInline;
	SLIM_ASSERT(inline_pix != slim_pix_nil);
	para_pix = TPageEditor_ParentItem(self, in_text_pix);
	SLIM_ASSERT(para_pix != slim_pix_nil);

	style = TPageEditor_TextTransformStyle(self, inline_pix);
	is_nbsp_text = (item->uTextBase.fType->fVariantFlag & SLIM_EDITOR_TEXTVARIANT_NBSP);
	is_shy_text = (item->uTextBase.fType->fVariantFlag & SLIM_EDITOR_TEXTVARIANT_SHY);
	TPageEditor_UnlocateItem(self, in_text_pix);

	text_pix = in_text_pix;
	switch (style) {
	case SLIM_STYLE_ENUM_UPPERCASE:
		to_upper = slim_true;
		/* fall through */
	case SLIM_STYLE_ENUM_LOWERCASE:
		if (is_nbsp_text || is_shy_text) {
			SLIM_ASSERT(!in_is_append_text);
			new_text_pix = TPageEditor_MakeTransformedText(self, inline_pix, in_new_off, in_new_len,
														   style, in_text_node_pix);
			if (new_text_pix == slim_pix_nil) {
				return SLIM_E_NOMEM;
			}
			TPageEditor_ChainChildBefore(self, para_pix, text_pix, new_text_pix);
			TPageEditor_RemoveItem(self, text_pix);
		} else {
			ok = TPageEditor_WriteCasedContentString(self, in_new_off, in_new_len, to_upper, &offset, &length);
			if (ok) {
				SLIM_ASSERT(TPageEditor_ItemTypeID(self, text_pix) == SLIM_EDITOR_TYPEID_TRANSFORMEDTEXT);
				TPageEditor_FreeContentString(self, old_offset, old_length);
				item = TPageEditor_LocateItem(self, text_pix);
				editor_diff = offset - old_offset;
				item->uTransformedText.fText.off = offset;
				item->uTransformedText.fText.len = length;
				TPageEditor_UnlocateItem(self, text_pix);
			} else {
				return SLIM_E_NOMEM;
			}
		}
		break;
	case SLIM_STYLE_ENUM_CAPITALIZE:
		if (is_nbsp_text || is_shy_text) {
			item = TPageEditor_LocateItem(self, text_pix);
			item->uTextBase.fType = TEditorItemTypeByID(SLIM_EDITOR_TYPEID_TEXT, SLIM_FLAG_NONE);
			TPageEditor_UnlocateItem(self, text_pix);
		} else {
			/* create & chain new text */
			new_text_pix = TPageEditor_AddTransformedText(self, para_pix, in_text_pix, in_text_node_pix,
														  inline_pix, in_new_off, in_new_len, style);
			if (new_text_pix == slim_pix_nil) {
				return SLIM_E_GENERIC;
			}
			/* remove old text */
			text_frag_pix = TPageEditor_FirstChild(self, in_text_pix);
			while (text_frag_pix != slim_pix_nil) {
				item = TPageEditor_LocateItem(self, text_frag_pix);
				if (item->uTextFragmentBase.fType->fID == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR) {
					TPageEditor_FreeContentString(self, item->uTextFragment_Editor.fText.off,
												  item->uTextFragment_Editor.fText.len);
				}
				TPageEditor_UnlocateItem(self, text_frag_pix);
				TPageEditor_RemoveItem(self, text_frag_pix);
				text_frag_pix = TPageEditor_FirstChild(self, in_text_pix);
			}
			TPageEditor_RemoveItem(self, in_text_pix);
		}
		break;
	default:
		if (is_nbsp_text || is_shy_text) {
			item = TPageEditor_LocateItem(self, text_pix);
			item->uTextBase.fType = TEditorItemTypeByID(SLIM_EDITOR_TYPEID_TEXT, SLIM_FLAG_NONE);
			TPageEditor_UnlocateItem(self, text_pix);
		}
		break;
	}

	text_node = TPageEditor_LocateItem(self, in_text_node_pix);
	text_node->fText.off = in_new_off;
	text_node->fText.len = in_new_len;
	if (new_text_pix != slim_pix_nil) {
		text_node->fBox = new_text_pix;
		text_pix = new_text_pix;
	}
	TPageEditor_UnlocateItem(self, in_text_node_pix);

	y = SLIM_INT_MAX;
	if (in_is_append_text) {
		text_frag_pix = TPageEditor_LastChild(self, text_pix);
		expand_length = (old_length < length);
		while (text_frag_pix != slim_pix_nil) {
			item = TPageEditor_LocateItem(self, text_frag_pix);
			type_id = item->uTextFragmentBase.fType->fID;
			if (type_id == SLIM_EDITOR_TYPEID_TEXTFRAGMENT) {
				item->uTextFragment.fText.off += outline_diff;
				if (expand_length) {
					/* expand the length of the last textfragment */
					item->uTextFragment.fText.len = length + offset - item->uTextFragment.fText.off;
					expand_length = slim_false;
				}
				y = SLIM_MIN(item->uTextFragment.fY, y);
			} else if (type_id == SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR) {
				item->uTextFragment_Editor.fText.off += editor_diff;
				if (expand_length) {
					/* expand the length of the last textfragment */
					item->uTextFragment_Editor.fText.len = length + offset - item->uTextFragment_Editor.fText.off;
					expand_length = slim_false;
				}
				y = SLIM_MIN(item->uTextFragment_Editor.fY, y);
			}
			TPageEditor_UnlocateItem(self, text_frag_pix);
			text_frag_pix = TPageEditor_PrevItem(self, text_frag_pix);
		}
	} else {
		TPageEditor_ClearParagraphLines(self, para_pix, slim_nil);
		text_frag_pix = TPageEditor_FirstChild(self, text_pix);
		while (text_frag_pix != slim_pix_nil) {
			/* after ClearParagraphLines, Text only has TextFragment as own child. */
			item = TPageEditor_LocateItem(self, text_frag_pix);
			y = SLIM_MIN(item->uTextFragmentBase.fY, y);
			TPageEditor_UnlocateItem(self, text_frag_pix);
			text_frag_pix = TPageEditor_NextItem(self, text_frag_pix);
		}
	}
	if (out_y) {
		*out_y = y;
	}
	return SLIM_E_OK;
}

slim_pix
TPageEditor_AddLineBreak(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this, slim_pix in_inline,
	slim_int in_clear)
{
	slim_pix pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH);
	pix = TPageEditor_NewLineBreak(self, in_inline, in_clear);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT)
		TPageEditor_MarkContextDirty(self, in_para_pix);
	TPageEditor_ChainChildBefore(self, in_para_pix, in_before_this, pix);
	return pix;
}

slim_pix
TPageEditor_AddOpenInline(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this, slim_pix in_inline)
{
	slim_pix pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH);
	pix = TPageEditor_NewOpenInline(self, in_inline);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT)
		TPageEditor_MarkContextDirty(self, in_para_pix);
	TPageEditor_ChainChildBefore(self, in_para_pix, in_before_this, pix);
	return pix;
}

slim_pix
TPageEditor_AddCloseInline(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this, slim_pix in_inline)
{
	TEditorItem_Inline *inline_item;
	TEditorItem_OpenInline *open_item;
	slim_pix pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH);
	pix = TPageEditor_NewCloseInline(self, in_inline);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT)
		TPageEditor_MarkContextDirty(self, in_para_pix);
	TPageEditor_ChainChildBefore(self, in_para_pix, in_before_this, pix);
	inline_item = TPageEditor_LocateItem(self, in_inline);
	open_item = TPageEditor_LocateItem(self, inline_item->fParagraphItem);
	open_item->fCloseInline = pix;
	TPageEditor_UnlocateItem(self, inline_item->fParagraphItem);
	TPageEditor_UnlocateItem(self, in_inline);
	return pix;
}

slim_pix
TPageEditor_AddInlineBlockMark(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this)
{
	slim_pix pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH);
	pix = TPageEditor_NewInlineBlockMark(self);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT)
		TPageEditor_MarkContextDirty(self, in_para_pix);
	TPageEditor_ChainChildBefore(self, in_para_pix, in_before_this, pix);
	return pix;
}

slim_pix
TPageEditor_AddMarker(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this,
	slim_pix in_inline, slim_int in_value, slim_pix in_page_image)
{
	slim_pix pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH);
	pix = TPageEditor_NewMarker(self, in_inline, in_value, in_page_image);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	TPageEditor_ChainChildBefore(self, in_para_pix, in_before_this, pix);
	return pix;
}

slim_pix
TPageEditor_AddImage(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this, slim_pix in_inline,
	slim_pix in_page_image)
{
	slim_pix pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH);
	pix = TPageEditor_NewImage(self, in_inline, in_page_image);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT)
		TPageEditor_MarkContextDirty(self, in_para_pix);
	TPageEditor_ChainChildBefore(self, in_para_pix, in_before_this, pix);
	return pix;
}

#ifdef SLIM_CONFIG_USE_CANVAS
slim_pix
TPageEditor_AddCanvas(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this, slim_pix in_inline,
	slim_pix in_page_canvas)
{
	slim_pix pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_para_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH);
	pix = TPageEditor_NewCanvas(self, in_inline, in_page_canvas);
	if (pix == slim_pix_nil) {
		return slim_pix_nil;
	}
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT) {
		TPageEditor_MarkContextDirty(self, in_para_pix);
	}
	TPageEditor_ChainChildBefore(self, in_para_pix, in_before_this, pix);
	return pix;
}
#endif /* SLIM_CONFIG_USE_CANVAS */

slim_bool
TPageEditor_AddElement(TPageEditor *self, slim_pix in_parent_element_pix, slim_pix in_before_this,
	TElementStyle *in_style, TElementStyle *in_cur_style, slim_bool in_replaced, slim_pix *inout_element_pix)
{
	slim_pix pix;
	TEditorItem_Element *item;
	TElementStyleClass *style_class;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_element_pix) == SLIM_EDITOR_TYPEID_ROOT ||
		TPageEditor_ItemTypeID(self, in_parent_element_pix) == SLIM_EDITOR_TYPEID_ELEMENT);
	pix = *inout_element_pix;
	if (pix == slim_pix_nil) {
		pix = TPageEditor_NewElement(self, in_style, in_cur_style);
		if (pix == slim_pix_nil)
			return slim_false;
		*inout_element_pix = pix;
	} else {
		style_class = TPageEditor_ElementStyleClass(self);
		item = TPageEditor_LockItem(self, pix);
		if (in_style){
			if (!TElementStyle_Copy(&item->fElementStyle, in_style, style_class)) {
				TPageEditor_UnlockItem(self, pix);
				return slim_false;
			}
		}
		if (in_cur_style){
			if (!TElementStyle_Copy(&item->fCurrentStyle, in_cur_style, style_class)) {
				TPageEditor_UnlockItem(self, pix);
				return slim_false;
			}
		}
		TPageEditor_UnlockItem(self, pix);
	}
	item = TPageEditor_LocateItem(self, pix);
	TEditorItem_Element_SetReplaced(item, in_replaced);
	TPageEditor_UnlocateItem(self, pix);
	TPageEditor_ChainChildBefore(self, in_parent_element_pix, in_before_this, pix);
	return slim_true;
}

slim_bool
TPageEditor_AddPseudoElement(TPageEditor *self, slim_pix in_parent_element_pix, slim_pix in_before_this,
	TElementStyle *in_style, TElementStyle *in_cur_style, slim_int in_pseudo_id, slim_pix *inout_element_pix)
{
	slim_pix pix;
	TEditorItem_Element *item;
	TElementStyleClass *style_class;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_element_pix) == SLIM_EDITOR_TYPEID_ROOT ||
		TPageEditor_ItemTypeID(self, in_parent_element_pix) == SLIM_EDITOR_TYPEID_ELEMENT);
	pix = *inout_element_pix;
	if (pix == slim_pix_nil) {
		pix = TPageEditor_NewPseudoElement(self, in_style, in_cur_style, in_pseudo_id);
		if (pix == slim_pix_nil)
			return slim_false;
		*inout_element_pix = pix;
	} else {
		style_class = TPageEditor_ElementStyleClass(self);
		item = TPageEditor_LockItem(self, pix);
		if (in_style){
			if (!TElementStyle_Copy(&item->fElementStyle, in_style, style_class)) {
				TPageEditor_UnlockItem(self, pix);
				return slim_false;
			}
		}
		if (in_cur_style){
			if (!TElementStyle_Copy(&item->fCurrentStyle, in_cur_style, style_class)) {
				TPageEditor_UnlockItem(self, pix);
				return slim_false;
			}
		}
		TPageEditor_UnlockItem(self, pix);
	}
	TPageEditor_ChainChildBefore(self, in_parent_element_pix, in_before_this, pix);
	return slim_true;
}

slim_bool
TPageEditor_AddTextNode(TPageEditor *self, slim_pix in_parent_element_pix, slim_pix in_before_this,
						slim_pix *inout_text_node_pix)
{
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_element_pix) == SLIM_EDITOR_TYPEID_ELEMENT);
	if (*inout_text_node_pix == slim_pix_nil) {
		*inout_text_node_pix = TPageEditor_NewTextNode(self);
		if (*inout_text_node_pix == slim_pix_nil)
			return slim_false;
	}
	TPageEditor_ChainChildBefore(self, in_parent_element_pix, in_before_this, *inout_text_node_pix);
	return slim_true;
}

slim_pix
TPageEditor_AddFloatMark(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this, slim_int in_align)
{
	slim_pix pix;

	pix = TPageEditor_NewFloatMark(self, in_align);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT)
		TPageEditor_MarkContextDirty(self, in_para_pix);
	TPageEditor_ChainChildBefore(self, in_para_pix, in_before_this, pix);
	return pix;
}

slim_pix
TPageEditor_AddAbsoluteMark(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this)
{
	slim_pix pix;

	pix = TPageEditor_NewAbsoluteMark(self);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT)
		TPageEditor_MarkContextDirty(self, in_para_pix);
	TPageEditor_ChainChildBefore(self, in_para_pix, in_before_this, pix);
	return pix;
}

slim_pix
TPageEditor_AddMarquee(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this)
{
	slim_pix marquee_pix, parent_scroll_pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	marquee_pix = TPageEditor_NewMarquee(self);
	if (marquee_pix == slim_pix_nil)
		return slim_pix_nil;
	TPageEditor_ChainChildBefore(self, in_parent_pix, in_before_this, marquee_pix);
	parent_scroll_pix = TPageEditor_ParentScroll(self, in_parent_pix);
	TPageEditor_ChainToScrollTree(self, parent_scroll_pix, marquee_pix);
	self->fEditorFlag |= SLIM_EDITOR_TABLECELLHINT;
	return marquee_pix;
}

slim_pix
TPageEditor_AddScroll(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this)
{
	slim_pix scroll_pix, parent_scroll_pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	scroll_pix = TPageEditor_NewScroll(self);
	if (scroll_pix == slim_pix_nil)
		return slim_pix_nil;
#if 0
	/* Ugh!: necessary? */
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT)
		TPageEditor_MarkContextDirty(self, in_parent_pix);
#endif
	TPageEditor_ChainChildBefore(self, in_parent_pix, in_before_this, scroll_pix);
	parent_scroll_pix = TPageEditor_ParentScroll(self, in_parent_pix);
	TPageEditor_ChainToScrollTree(self, parent_scroll_pix, scroll_pix);
	return scroll_pix;
}

void
TPageEditor_MoveTBodies(TPageEditor *self, slim_pix in_from_table_pix, slim_pix in_from_before_this,
	slim_pix in_to_table_pix, slim_pix in_to_before_this)
{
	slim_pix pix, next_pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_from_table_pix) == SLIM_EDITOR_TYPEID_TABLE);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_to_table_pix) == SLIM_EDITOR_TYPEID_TABLE);
	SLIM_ASSERT(!in_from_before_this || TPageEditor_ParentItem(self, in_from_before_this) == in_from_table_pix);

	pix = TPageEditor_FirstChild(self, in_from_table_pix);
	while(pix && pix != in_from_before_this) {
		next_pix = TPageEditor_NextItem(self, pix);
		TPageEditor_ChainChildBefore(self, in_to_table_pix, in_to_before_this, pix);
		pix = next_pix;
	}
}

void
TPageEditor_MoveTRows(TPageEditor *self, slim_pix in_from_tbody_pix, slim_pix in_from_before_this,
	slim_pix in_to_tbody_pix, slim_pix in_to_before_this)
{
	slim_pix pix, next_pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_from_tbody_pix) == SLIM_EDITOR_TYPEID_TBODY);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_to_tbody_pix) == SLIM_EDITOR_TYPEID_TBODY);
	SLIM_ASSERT(!in_from_before_this || TPageEditor_ParentItem(self, in_from_before_this) == in_from_tbody_pix);

	pix = TPageEditor_FirstChild(self, in_from_tbody_pix);
	while(pix && pix != in_from_before_this) {
		next_pix = TPageEditor_NextItem(self, pix);
		TPageEditor_ChainChildBefore(self, in_to_tbody_pix, in_to_before_this, pix);
		pix = next_pix;
	}
}

void
TPageEditor_MoveTCells(TPageEditor *self, slim_pix in_from_trow_pix, slim_pix in_from_before_this,
	slim_pix in_to_trow_pix, slim_pix in_to_before_this)
{
	slim_pix pix, next_pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_from_trow_pix) == SLIM_EDITOR_TYPEID_TROW);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_to_trow_pix) == SLIM_EDITOR_TYPEID_TROW);
	SLIM_ASSERT(!in_from_before_this || TPageEditor_ParentItem(self, in_from_before_this) == in_from_trow_pix);

	pix = TPageEditor_FirstChild(self, in_from_trow_pix);
	while(pix && pix != in_from_before_this) {
		next_pix = TPageEditor_NextItem(self, pix);
		TPageEditor_ChainChildBefore(self, in_to_trow_pix, in_to_before_this, pix);
		pix = next_pix;
	}
}

void
TPageEditor_MoveBlockChildrens(TPageEditor *self, slim_pix in_from_block_pix, slim_pix in_from_before_this,
	slim_pix in_to_block_pix, slim_pix in_to_before_this)
{
	slim_pix pix, next_pix;

	SLIM_ASSERT(!in_from_before_this || TPageEditor_ParentItem(self, in_from_before_this) == in_from_block_pix);
#ifdef SLIM_CONFIG_DEBUG
	{
		TEditorItem_Block *from_block;
		from_block = TPageEditor_LocateItem(self, in_from_block_pix);
		SLIM_ASSERT(!(from_block->fBlockFlag & (SLIM_EDITOR_BLOCK_RELATIVE|SLIM_EDITOR_BLOCK_CONTAIN_ABSOLUTE)));
		TPageEditor_UnlocateItem(self, in_from_block_pix);
	}
#endif

	pix = TPageEditor_FirstChild(self, in_from_block_pix);
	while(pix && pix != in_from_before_this) {
		next_pix = TPageEditor_NextItem(self, pix);
		TPageEditor_ChainChildBefore(self, in_to_block_pix, in_to_before_this, pix);
		pix = next_pix;
	}
}

void
TPageEditor_MoveTCols(TPageEditor *self, slim_pix in_from_colgroup_pix, slim_pix in_from_before_this,
	slim_pix in_to_colgroup_pix, slim_pix in_to_before_this)
{
	slim_pix pix, next_pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_from_colgroup_pix) == SLIM_EDITOR_TYPEID_TCOLGROUP);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_to_colgroup_pix) == SLIM_EDITOR_TYPEID_TCOLGROUP);
	SLIM_ASSERT(!in_from_before_this || TPageEditor_ParentItem(self, in_from_before_this) == in_from_colgroup_pix);

	pix = TPageEditor_FirstChild(self, in_from_colgroup_pix);
	while(pix && pix != in_from_before_this) {
		next_pix = TPageEditor_NextItem(self, pix);
		TPageEditor_ChainChildBefore(self, in_to_colgroup_pix, in_to_before_this, pix);
		pix = next_pix;
	}
}

static slim_bool
TPageEditor_SplitTable(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_after_this, slim_pix in_before_this,
	slim_pix *out_parent_pix, slim_pix *out_after_this, slim_pix *out_before_this)
{
	slim_pix new_parent_pix, new_after_this, new_before_this, new_table_pix;

	/* in_parent_pix is anonymous table */
	SLIM_ASSERT(TPageEditor_ItemVariantFlag(self, in_parent_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_TABLE);

	new_before_this = TPageEditor_ParentItem(self, in_parent_pix);
	new_parent_pix = TPageEditor_ParentItem(self, new_before_this);

	if (in_after_this == slim_pix_nil) {
		new_after_this = TPageEditor_PrevItem(self, new_before_this);
	} else {
		new_after_this = TPageEditor_AddAnonTable(self, new_parent_pix, new_before_this, &new_table_pix);
		if (!new_after_this)
			return slim_false;
		TPageEditor_MoveTBodies(self, in_parent_pix, in_before_this, new_table_pix, slim_pix_nil);
	}
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, new_parent_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	SLIM_ASSERT(!new_after_this || TPageEditor_ItemTypeID(self, new_after_this) == SLIM_EDITOR_TYPEID_BLOCK ||
		TPageEditor_ItemTypeID(self, new_after_this) == SLIM_EDITOR_TYPEID_PARAGRAPH);
	SLIM_ASSERT(!new_before_this || TPageEditor_ItemTypeID(self, new_before_this) == SLIM_EDITOR_TYPEID_BLOCK);
	*out_parent_pix = new_parent_pix;
	*out_after_this = new_after_this;
	*out_before_this = new_before_this;
	return slim_true;
}

static slim_bool
TPageEditor_SplitTBody(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_after_this, slim_pix in_before_this,
	slim_pix *out_parent_pix, slim_pix *out_after_this, slim_pix *out_before_this)
{
	slim_pix new_parent_pix, new_after_this, new_before_this;

	/* in_parent_pix is anonymous table-row-group */
	SLIM_ASSERT(TPageEditor_ItemVariantFlag(self, in_parent_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_TBODY);

	new_before_this = in_parent_pix;
	new_parent_pix = TPageEditor_ParentItem(self, new_before_this);

	if (in_after_this == slim_pix_nil) {
		new_after_this = TPageEditor_PrevItem(self, new_before_this);
	} else {
		new_after_this = TPageEditor_AddTBody(self, new_parent_pix, new_before_this, SLIM_EDITOR_COMMONVARIANT_ANONYMOUS);
		if (!new_after_this)
			return slim_false;
		TPageEditor_MoveTRows(self, in_parent_pix, in_before_this, new_after_this, slim_pix_nil);
	}
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, new_parent_pix) == SLIM_EDITOR_TYPEID_TABLE);
	SLIM_ASSERT(!new_after_this || TPageEditor_ItemTypeID(self, new_after_this) == SLIM_EDITOR_TYPEID_TBODY ||
		TPageEditor_ItemTypeID(self, new_after_this) == SLIM_EDITOR_TYPEID_TCAPTION ||
		TPageEditor_ItemTypeID(self, new_after_this) == SLIM_EDITOR_TYPEID_TCOLGROUP);
	SLIM_ASSERT(!new_before_this || TPageEditor_ItemTypeID(self, new_before_this) == SLIM_EDITOR_TYPEID_TBODY);
	*out_parent_pix = new_parent_pix;
	*out_after_this = new_after_this;
	*out_before_this = new_before_this;
	return slim_true;
}

static slim_bool
TPageEditor_SplitTRow(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_after_this, slim_pix in_before_this,
	slim_pix *out_parent_pix, slim_pix *out_after_this, slim_pix *out_before_this)
{
	slim_pix new_parent_pix, new_after_this, new_before_this;

	/* in_parent_pix is anonymous table-row */
	SLIM_ASSERT(TPageEditor_ItemVariantFlag(self, in_parent_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_TROW);

	new_before_this = in_parent_pix;
	new_parent_pix = TPageEditor_ParentItem(self, new_before_this);

	if (in_after_this == slim_pix_nil) {
		new_after_this = TPageEditor_PrevItem(self, new_before_this);
	} else {
		new_after_this = TPageEditor_AddTRow(self, new_parent_pix, new_before_this, SLIM_EDITOR_COMMONVARIANT_ANONYMOUS);
		if (!new_after_this)
			return slim_false;
		TPageEditor_MoveTCells(self, in_parent_pix, in_before_this, new_after_this, slim_pix_nil);
	}
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, new_parent_pix) == SLIM_EDITOR_TYPEID_TBODY);
	SLIM_ASSERT(!new_after_this || TPageEditor_ItemTypeID(self, new_after_this) == SLIM_EDITOR_TYPEID_TROW);
	SLIM_ASSERT(!new_before_this || TPageEditor_ItemTypeID(self, new_before_this) == SLIM_EDITOR_TYPEID_TROW);
	*out_parent_pix = new_parent_pix;
	*out_after_this = new_after_this;
	*out_before_this = new_before_this;
	return slim_true;
}

static slim_bool
TPageEditor_SplitTCell(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_after_this, slim_pix in_before_this,
	slim_pix *out_parent_pix, slim_pix *out_after_this, slim_pix *out_before_this)
{
	slim_pix new_parent_pix, new_after_this, new_before_this, new_block_pix;

	/* in_parent_pix is anonymous table-cell's block */
	SLIM_ASSERT(TPageEditor_ItemVariantFlag(self, in_parent_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_BLOCK);

	new_before_this = TPageEditor_ParentItem(self, in_parent_pix);
	new_before_this = TPageEditor_ParentItem(self, new_before_this);
	new_parent_pix = TPageEditor_ParentItem(self, new_before_this);

	if (in_after_this == slim_pix_nil) {
		new_after_this = TPageEditor_PrevItem(self, new_before_this);
	} else {
		new_after_this = TPageEditor_AddAnonTCell(self, new_parent_pix, new_before_this, &new_block_pix);
		if (!new_after_this)
			return slim_false;
		TPageEditor_MoveBlockChildrens(self, in_parent_pix, in_before_this, new_block_pix, slim_pix_nil);
	}
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, new_parent_pix) == SLIM_EDITOR_TYPEID_TROW);
	SLIM_ASSERT(!new_after_this || TPageEditor_ItemTypeID(self, new_after_this) == SLIM_EDITOR_TYPEID_TCELL);
	SLIM_ASSERT(!new_before_this || TPageEditor_ItemTypeID(self, new_before_this) == SLIM_EDITOR_TYPEID_TCELL);
	*out_parent_pix = new_parent_pix;
	*out_after_this = new_after_this;
	*out_before_this = new_before_this;
	return slim_true;
}

static slim_bool
TPageEditor_SplitTColGroup(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_after_this, slim_pix in_before_this,
	slim_pix *out_parent_pix, slim_pix *out_after_this, slim_pix *out_before_this)
{
	slim_pix new_parent_pix, new_after_this, new_before_this;

	/* in_parent_pix is anonymous table-row-group */
	SLIM_ASSERT(TPageEditor_ItemVariantFlag(self, in_parent_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_TCOLGROUP);

	new_before_this = in_parent_pix;
	new_parent_pix = TPageEditor_ParentItem(self, new_before_this);

	if (in_after_this == slim_pix_nil) {
		new_after_this = TPageEditor_PrevItem(self, new_before_this);
	} else {
		new_after_this = TPageEditor_AddTColGroup(self, new_parent_pix, new_before_this, slim_nil, SLIM_EDITOR_COMMONVARIANT_ANONYMOUS);
		if (!new_after_this)
			return slim_false;
		TPageEditor_MoveTCols(self, in_parent_pix, in_before_this, new_after_this, slim_pix_nil);
	}
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, new_parent_pix) == SLIM_EDITOR_TYPEID_TABLE);
	SLIM_ASSERT(!new_after_this || TPageEditor_ItemTypeID(self, new_after_this) == SLIM_EDITOR_TYPEID_TBODY ||
		TPageEditor_ItemTypeID(self, new_after_this) == SLIM_EDITOR_TYPEID_TCAPTION ||
		TPageEditor_ItemTypeID(self, new_after_this) == SLIM_EDITOR_TYPEID_TCOLGROUP);
	SLIM_ASSERT(!new_before_this || TPageEditor_ItemTypeID(self, new_before_this) == SLIM_EDITOR_TYPEID_TCOLGROUP);
	*out_parent_pix = new_parent_pix;
	*out_after_this = new_after_this;
	*out_before_this = new_before_this;
	return slim_true;
}

static slim_pix
TPageEditor_SplitParagraphX(TPageEditor *self, slim_pix in_para_pix, slim_pix in_before_this)
{
	slim_pix para2_pix, block_pix;

	block_pix = TPageEditor_ParentItem(self, in_para_pix);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, block_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	para2_pix = TPageEditor_AddParagraph(self, block_pix, TPageEditor_NextItem(self, in_para_pix));
	if (!para2_pix)
		return slim_pix_nil;
	if (self->fEditorFlag & SLIM_EDITOR_NEEDCHECKCONTEXT)
		TPageEditor_MarkContextDirty(self, block_pix);
	TPageEditor_MoveParagraphItems(self, in_para_pix, in_before_this, para2_pix);
	return para2_pix;
}

static slim_bool
TPageEditor_SplitParagraph(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_after_this, slim_pix in_before_this,
	slim_pix *out_parent_pix, slim_pix *out_after_this, slim_pix *out_before_this)
{
	slim_pix new_parent_pix, new_after_this, new_before_this;

	TPageEditor_ClearParagraphLines(self, in_parent_pix, slim_nil);
	in_after_this = TPageEditor_PrevItem(self, in_before_this);
	if (in_after_this == slim_pix_nil) {
		new_before_this = in_parent_pix;
	} else {
		new_before_this = TPageEditor_SplitParagraphX(self, in_parent_pix, in_before_this);
		if (!new_before_this)
			return slim_false;
	}
	new_parent_pix = TPageEditor_ParentItem(self, new_before_this);
	/* skip previous floatbase */
	for (;;) {
		new_after_this = TPageEditor_PrevItem(self, new_before_this);
		if (!new_after_this || TPageEditor_ItemTypeID(self, new_after_this) != SLIM_EDITOR_TYPEID_FLOATBASE)
			break;
		new_before_this = new_after_this;
	}
	*out_parent_pix = new_parent_pix;
	*out_after_this = new_after_this;
	*out_before_this = new_before_this;
	return slim_true;
}

static slim_bool
TPageEditor_InsertAnonTable(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_after_this, slim_pix in_before_this,
	slim_pix *out_parent_pix, slim_pix *out_after_this, slim_pix *out_before_this)
{
	slim_pix block_pix;
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_BLOCK);

	if ((in_after_this != slim_pix_nil) && (TPageEditor_ItemTypeID(self, in_after_this) == SLIM_EDITOR_TYPEID_BLOCK) &&
		(TPageEditor_ItemVariantFlag(self, in_after_this) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS)) {
		*out_parent_pix = TPageEditor_LastChild(self, in_after_this);
		*out_after_this = TPageEditor_LastChild(self, *out_parent_pix);
		*out_before_this = slim_pix_nil;
	} else {
		block_pix = TPageEditor_AddAnonTable(self, in_parent_pix, in_before_this, out_parent_pix);
		if (!block_pix)
			return slim_false;
		*out_after_this = slim_pix_nil;
		*out_before_this = slim_pix_nil;
	}
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, *out_parent_pix) == SLIM_EDITOR_TYPEID_TABLE);
	SLIM_ASSERT(*out_after_this == slim_pix_nil || TPageEditor_ItemTypeID(self, *out_after_this) == SLIM_EDITOR_TYPEID_TBODY ||
		TPageEditor_ItemTypeID(self, *out_after_this) == SLIM_EDITOR_TYPEID_TCAPTION ||
		TPageEditor_ItemTypeID(self, *out_after_this) == SLIM_EDITOR_TYPEID_TCOLGROUP);
	return slim_true;
}

static slim_bool
TPageEditor_InsertAnonTBody(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_after_this, slim_pix in_before_this,
	slim_pix *out_parent_pix, slim_pix *out_after_this, slim_pix *out_before_this)
{
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_TABLE);

	if ((in_after_this != slim_pix_nil) && (TPageEditor_ItemTypeID(self, in_after_this) == SLIM_EDITOR_TYPEID_TBODY) &&
		(TPageEditor_ItemVariantFlag(self, in_after_this) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS)) {
		*out_parent_pix = in_after_this;
		*out_after_this = TPageEditor_LastChild(self, *out_parent_pix);
		*out_before_this = slim_pix_nil;
	} else {
		*out_parent_pix = TPageEditor_AddTBody(self, in_parent_pix, in_before_this, SLIM_EDITOR_COMMONVARIANT_ANONYMOUS);
		if (!*out_parent_pix)
			return slim_false;
		*out_after_this = slim_pix_nil;
		*out_before_this = slim_pix_nil;
	}
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, *out_parent_pix) == SLIM_EDITOR_TYPEID_TBODY);
	SLIM_ASSERT(*out_after_this == slim_pix_nil || TPageEditor_ItemTypeID(self, *out_after_this) == SLIM_EDITOR_TYPEID_TROW);
	return slim_true;
}

static slim_bool
TPageEditor_InsertAnonTRow(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_after_this, slim_pix in_before_this,
	slim_pix *out_parent_pix, slim_pix *out_after_this, slim_pix *out_before_this)
{
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_TBODY);

	if ((in_after_this != slim_pix_nil) && (TPageEditor_ItemTypeID(self, in_after_this) == SLIM_EDITOR_TYPEID_TROW) &&
		(TPageEditor_ItemVariantFlag(self, in_after_this) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS)) {
		*out_parent_pix = in_after_this;
		*out_after_this = TPageEditor_LastChild(self, *out_parent_pix);
		*out_before_this = slim_pix_nil;
	} else {
		*out_parent_pix = TPageEditor_AddTRow(self, in_parent_pix, in_before_this, SLIM_EDITOR_COMMONVARIANT_ANONYMOUS);
		if (!*out_parent_pix)
			return slim_false;
		*out_after_this = slim_pix_nil;
		*out_before_this = slim_pix_nil;
	}
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, *out_parent_pix) == SLIM_EDITOR_TYPEID_TROW);
	SLIM_ASSERT(*out_after_this == slim_pix_nil || TPageEditor_ItemTypeID(self, *out_after_this) == SLIM_EDITOR_TYPEID_TCELL);
	return slim_true;
}

static slim_bool
TPageEditor_InsertAnonTCell(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_after_this, slim_pix in_before_this,
	slim_pix *out_parent_pix, slim_pix *out_after_this, slim_pix *out_before_this)
{
	slim_pix tcell_pix;
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_TROW);

	if ((in_after_this != slim_pix_nil) && (TPageEditor_ItemTypeID(self, in_after_this) == SLIM_EDITOR_TYPEID_TCELL) &&
		(TPageEditor_ItemVariantFlag(self, in_after_this) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS)) {
		*out_parent_pix = TPageEditor_LastChild(self, in_after_this);
		*out_parent_pix = TPageEditor_LastChild(self, *out_parent_pix);
		*out_after_this = TPageEditor_LastChild(self, *out_parent_pix);
		*out_before_this = slim_pix_nil;
	} else {
		tcell_pix = TPageEditor_AddAnonTCell(self, in_parent_pix, in_before_this, out_parent_pix);
		if (!tcell_pix)
			return slim_false;
		*out_after_this = slim_pix_nil;
		*out_before_this = slim_pix_nil;
	}
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, *out_parent_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	return slim_true;
}

static slim_bool
TPageEditor_InsertAnonTColGroup(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_after_this, slim_pix in_before_this,
	slim_pix *out_parent_pix, slim_pix *out_after_this, slim_pix *out_before_this)
{
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_parent_pix) == SLIM_EDITOR_TYPEID_TABLE);

	if ((in_after_this != slim_pix_nil) && (TPageEditor_ItemTypeID(self, in_after_this) == SLIM_EDITOR_TYPEID_TCOLGROUP) &&
		(TPageEditor_ItemVariantFlag(self, in_after_this) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS)) {
		*out_parent_pix = in_after_this;
		*out_after_this = TPageEditor_LastChild(self, *out_parent_pix);
		*out_before_this = slim_pix_nil;
	} else {
		*out_parent_pix = TPageEditor_AddTColGroup(self, in_parent_pix, in_before_this, slim_nil, SLIM_EDITOR_COMMONVARIANT_ANONYMOUS);
		if (!*out_parent_pix)
			return slim_false;
		*out_after_this = slim_pix_nil;
		*out_before_this = slim_pix_nil;
	}
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, *out_parent_pix) == SLIM_EDITOR_TYPEID_TCOLGROUP);
	SLIM_ASSERT(*out_after_this == slim_pix_nil || TPageEditor_ItemTypeID(self, *out_after_this) == SLIM_EDITOR_TYPEID_TCOL);
	return slim_true;
}

static slim_bool
TPageEditor_FindAncestorForPrepareAppend(TPageEditor *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_int in_box_id)
{
	slim_pix pix;

	pix = in_before_this;
	do{
		pix = TPageEditor_ParentItem(self, pix);
		if (pix == slim_pix_nil) {
			/* Ugh!: if insert tr before x-tr */
			SLIM_ASSERT(pix != slim_pix_nil);
			return slim_false;
		}
		if (TPageEditor_ItemTypeID(self, pix) == in_box_id)
			return slim_true;
	}while(pix != in_parent_pix);
	return slim_false;
}

slim_int
TPageEditor_PrepareAppendTBody(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
	slim_pix *out_parent_pix, slim_pix *out_before_this)
{
	slim_pix ancestor_pix, parent_pix, before_this, after_this;
	slim_int box_id;
	slim_bool split;

	ancestor_pix = TPageEditor_ElementSelfOrAncestorBlock(self, in_parent_element_pix, slim_nil);

	before_this = (in_before_info->fPartialBlockPix == ancestor_pix) ? in_before_info->fBoxPix : slim_pix_nil;
	if (before_this != slim_pix_nil) {
		parent_pix = TPageEditor_ParentItem(self, before_this);
		after_this = TPageEditor_PrevItem(self, before_this);
		box_id = TPageEditor_ItemTypeID(self, parent_pix);
		switch(box_id) {
		case SLIM_EDITOR_TYPEID_PARAGRAPH:
			if (!TPageEditor_SplitParagraph(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
				return SLIM_E_NOMEM;
			break;
		case SLIM_EDITOR_TYPEID_TCOLGROUP:
			if (!(TPageEditor_ItemVariantFlag(self, parent_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS))
				break;
			if (!TPageEditor_SplitTColGroup(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
				return SLIM_E_NOMEM;
			break;
		}
		split = TPageEditor_FindAncestorForPrepareAppend(self, ancestor_pix, before_this, SLIM_EDITOR_TYPEID_TABLE);
		if (split) {
			box_id = TPageEditor_ItemTypeID(self, parent_pix);
			switch(box_id) {
			case SLIM_EDITOR_TYPEID_BLOCK: /* anonymous tcell's block */
				if (!TPageEditor_SplitTCell(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
					return SLIM_E_NOMEM;
				/* through */
			case SLIM_EDITOR_TYPEID_TROW:
				if (!TPageEditor_SplitTRow(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
					return SLIM_E_NOMEM;
				/* through */
			case SLIM_EDITOR_TYPEID_TBODY:
				if (!TPageEditor_SplitTBody(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
					return SLIM_E_NOMEM;
				/* through */
			case SLIM_EDITOR_TYPEID_TABLE:
				*out_parent_pix = parent_pix;
				*out_before_this = before_this;
				return SLIM_E_OK;
			}
		}
	} else {
		parent_pix = ancestor_pix;
		after_this = TPageEditor_LastChild(self, parent_pix);
		before_this = slim_pix_nil;
	}
	box_id = TPageEditor_ItemTypeID(self, parent_pix);
	switch(box_id) {
	case SLIM_EDITOR_TYPEID_TBODY:
		if (!TPageEditor_InsertAnonTRow(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
			return SLIM_E_NOMEM;
		/* through */
	case SLIM_EDITOR_TYPEID_TROW:
		if (!TPageEditor_InsertAnonTCell(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
			return SLIM_E_NOMEM;
		/* through */
	case SLIM_EDITOR_TYPEID_BLOCK:
		if (!TPageEditor_InsertAnonTable(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
			return SLIM_E_NOMEM;
		/* through */
	case SLIM_EDITOR_TYPEID_TABLE:
		break;
	default:
		return SLIM_E_NOTSUPPORTED;
	}
	*out_parent_pix = parent_pix;
	*out_before_this = before_this;
	return SLIM_E_OK;
}

slim_int
TPageEditor_PrepareAppendTRow(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
	slim_pix *out_parent_pix, slim_pix *out_before_this)
{
	slim_pix ancestor_pix, parent_pix, before_this, after_this;
	slim_int box_id;
	slim_bool split;

	ancestor_pix = TPageEditor_ElementSelfOrAncestorBlock(self, in_parent_element_pix, slim_nil);

	before_this = (in_before_info->fPartialBlockPix == ancestor_pix) ? in_before_info->fBoxPix : slim_pix_nil;
	if (before_this != slim_pix_nil) {
		parent_pix = TPageEditor_ParentItem(self, before_this);
		after_this = TPageEditor_PrevItem(self, before_this);
		box_id = TPageEditor_ItemTypeID(self, parent_pix);
		switch(box_id) {
		case SLIM_EDITOR_TYPEID_PARAGRAPH:
			if (!TPageEditor_SplitParagraph(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
				return SLIM_E_NOMEM;
			break;
		case SLIM_EDITOR_TYPEID_TCOLGROUP:
			if (!(TPageEditor_ItemVariantFlag(self, parent_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS))
				break;
			if (!TPageEditor_SplitTColGroup(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
				return SLIM_E_NOMEM;
			break;
		}
		split = TPageEditor_FindAncestorForPrepareAppend(self, ancestor_pix, before_this, SLIM_EDITOR_TYPEID_TBODY);
		if (split) {
			box_id = TPageEditor_ItemTypeID(self, parent_pix);
			switch(box_id) {
			case SLIM_EDITOR_TYPEID_BLOCK: /* anonymous tcell's block */
				if (!TPageEditor_SplitTCell(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
					return SLIM_E_NOMEM;
				/* through */
			case SLIM_EDITOR_TYPEID_TROW:
				if (!TPageEditor_SplitTRow(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
					return SLIM_E_NOMEM;
				/* through */
			case SLIM_EDITOR_TYPEID_TBODY:
				*out_parent_pix = parent_pix;
				*out_before_this = before_this;
				return SLIM_E_OK;
			}
		}
	} else {
		parent_pix = ancestor_pix;
		after_this = TPageEditor_LastChild(self, parent_pix);
		before_this = slim_pix_nil;
	}
	box_id = TPageEditor_ItemTypeID(self, parent_pix);
	switch(box_id) {
	case SLIM_EDITOR_TYPEID_TROW:
		if (!TPageEditor_InsertAnonTCell(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
			return SLIM_E_NOMEM;
		/* through */
	case SLIM_EDITOR_TYPEID_BLOCK:
		if (!TPageEditor_InsertAnonTable(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
			return SLIM_E_NOMEM;
		/* through */
	case SLIM_EDITOR_TYPEID_TABLE:
		if (!TPageEditor_InsertAnonTBody(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
			return SLIM_E_NOMEM;
		/* through */
	case SLIM_EDITOR_TYPEID_TBODY:
		break;
	default:
		return SLIM_E_NOTSUPPORTED;
	}
	*out_parent_pix = parent_pix;
	*out_before_this = before_this;
	return SLIM_E_OK;
}

slim_int
TPageEditor_PrepareAppendTCell(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
	slim_pix *out_parent_pix, slim_pix *out_before_this)
{
	slim_pix parent_pix, before_this, after_this;
	slim_int box_id;

	parent_pix = TPageEditor_ElementSelfOrAncestorBlock(self, in_parent_element_pix, slim_nil);

	before_this = (in_before_info->fPartialBlockPix == parent_pix) ? in_before_info->fBoxPix : slim_pix_nil;
	if (before_this != slim_pix_nil) {
		parent_pix = TPageEditor_ParentItem(self, before_this);
		after_this = TPageEditor_PrevItem(self, before_this);
		box_id = TPageEditor_ItemTypeID(self, parent_pix);
		switch(box_id) {
		case SLIM_EDITOR_TYPEID_PARAGRAPH:
			if (!TPageEditor_SplitParagraph(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
				return SLIM_E_NOMEM;
			/* through */
		case SLIM_EDITOR_TYPEID_BLOCK:
			if (!(TPageEditor_ItemVariantFlag(self, parent_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS))
				break;
			/* anonymous tcell's block */
			if (!TPageEditor_SplitTCell(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
				return SLIM_E_NOMEM;
			/* through */
		case SLIM_EDITOR_TYPEID_TROW:
			*out_parent_pix = parent_pix;
			*out_before_this = before_this;
			return SLIM_E_OK;
		case SLIM_EDITOR_TYPEID_TCOLGROUP:
			if (!(TPageEditor_ItemVariantFlag(self, parent_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS))
				break;
			if (!TPageEditor_SplitTColGroup(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
				return SLIM_E_NOMEM;
			break;
		}
	} else {
		after_this = TPageEditor_LastChild(self, parent_pix);
		before_this = slim_pix_nil;
	}
	box_id = TPageEditor_ItemTypeID(self, parent_pix);
	switch(box_id) {
	case SLIM_EDITOR_TYPEID_BLOCK:
		if (!TPageEditor_InsertAnonTable(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
			return SLIM_E_NOMEM;
		/* through */
	case SLIM_EDITOR_TYPEID_TABLE:
		if (!TPageEditor_InsertAnonTBody(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
			return SLIM_E_NOMEM;
		/* through */
	case SLIM_EDITOR_TYPEID_TBODY:
		if (!TPageEditor_InsertAnonTRow(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
			return SLIM_E_NOMEM;
		/* through */
	case SLIM_EDITOR_TYPEID_TROW:
		break;
	default:
		return SLIM_E_NOTSUPPORTED;
	}
	*out_parent_pix = parent_pix;
	*out_before_this = before_this;
	return SLIM_E_OK;
}

slim_int
TPageEditor_PrepareAppendTCol(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
	slim_pix *out_parent_pix, slim_pix *out_before_this)
{
	slim_pix ancestor_pix, parent_pix, before_this, after_this;
	slim_int box_id;
	slim_bool split;

	ancestor_pix = TPageEditor_ElementSelfOrAncestorBlock(self, in_parent_element_pix, slim_nil);

	before_this = (in_before_info->fPartialBlockPix == ancestor_pix) ? in_before_info->fBoxPix : slim_pix_nil;
	if (before_this != slim_pix_nil) {
		parent_pix = TPageEditor_ParentItem(self, before_this);
		after_this = TPageEditor_PrevItem(self, before_this);
		box_id = TPageEditor_ItemTypeID(self, parent_pix);
		switch(box_id) {
		case SLIM_EDITOR_TYPEID_PARAGRAPH:
			if (!TPageEditor_SplitParagraph(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
				return SLIM_E_NOMEM;
			break;
		case SLIM_EDITOR_TYPEID_TCOLGROUP:
			*out_parent_pix = parent_pix;
			*out_before_this = before_this;
			return SLIM_E_OK;
		}
		split = TPageEditor_FindAncestorForPrepareAppend(self, ancestor_pix, before_this, SLIM_EDITOR_TYPEID_TABLE);
		if (split) {
			box_id = TPageEditor_ItemTypeID(self, parent_pix);
			switch(box_id) {
			case SLIM_EDITOR_TYPEID_BLOCK: /* anonymous tcell's block */
				if (!TPageEditor_SplitTCell(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
					return SLIM_E_NOMEM;
				/* through */
			case SLIM_EDITOR_TYPEID_TROW:
				if (!TPageEditor_SplitTRow(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
					return SLIM_E_NOMEM;
				/* through */
			case SLIM_EDITOR_TYPEID_TBODY:
				if (!TPageEditor_SplitTBody(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
					return SLIM_E_NOMEM;
				/* through */
			case SLIM_EDITOR_TYPEID_TABLE:
				break;
			}
		}
	} else {
		parent_pix = ancestor_pix;
		after_this = TPageEditor_LastChild(self, parent_pix);
		before_this = slim_pix_nil;
	}
	box_id = TPageEditor_ItemTypeID(self, parent_pix);
	switch(box_id) {
	case SLIM_EDITOR_TYPEID_TBODY:
		if (!TPageEditor_InsertAnonTRow(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
			return SLIM_E_NOMEM;
		/* through */
	case SLIM_EDITOR_TYPEID_TROW:
		if (!TPageEditor_InsertAnonTCell(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
			return SLIM_E_NOMEM;
		/* through */
	case SLIM_EDITOR_TYPEID_BLOCK:
		if (!TPageEditor_InsertAnonTable(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
			return SLIM_E_NOMEM;
		/* through */
	case SLIM_EDITOR_TYPEID_TABLE:
		if (!TPageEditor_InsertAnonTColGroup(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
			return SLIM_E_NOMEM;
		/* through */
	case SLIM_EDITOR_TYPEID_TCOLGROUP:
		break;
	default:
		return SLIM_E_NOTSUPPORTED;
	}
	*out_parent_pix = parent_pix;
	*out_before_this = before_this;
	return SLIM_E_OK;
}

slim_int
TPageEditor_PrepareAppendBlock(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
	slim_pix *out_parent_block_pix, slim_pix *out_next_block_pix)
{
	slim_pix ancestor_pix, before_this, after_this, parent_pix;
	slim_int box_id;
	slim_bool split;

	ancestor_pix = TPageEditor_ElementSelfOrAncestorBlock(self, in_parent_element_pix, slim_nil);

	before_this = (in_before_info->fPartialBlockPix == ancestor_pix) ? in_before_info->fBoxPix : slim_pix_nil;
	if (before_this != slim_pix_nil) {
		parent_pix = TPageEditor_ParentItem(self, before_this);
		after_this = TPageEditor_PrevItem(self, before_this);
		box_id = TPageEditor_ItemTypeID(self, parent_pix);
		switch(box_id) {
		case SLIM_EDITOR_TYPEID_TCOLGROUP:
			if (!(TPageEditor_ItemVariantFlag(self, parent_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS))
				break;
			if (!TPageEditor_SplitTColGroup(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
				return SLIM_E_NOMEM;
			break;
		}
		split = TPageEditor_FindAncestorForPrepareAppend(self, ancestor_pix, before_this, SLIM_EDITOR_TYPEID_BLOCK);
		/* Ugh!: should exclude table-block */
		if (split) {
			box_id = TPageEditor_ItemTypeID(self, parent_pix);
			switch(box_id) {
			case SLIM_EDITOR_TYPEID_PARAGRAPH:
				if (!TPageEditor_SplitParagraph(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
					return SLIM_E_NOMEM;
				break;
			case SLIM_EDITOR_TYPEID_BLOCK:
				break;
			case SLIM_EDITOR_TYPEID_TROW:
				if (!TPageEditor_SplitTRow(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
					return SLIM_E_NOMEM;
				/* through */
			case SLIM_EDITOR_TYPEID_TBODY:
				if (!TPageEditor_SplitTBody(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
					return SLIM_E_NOMEM;
				/* through */
			case SLIM_EDITOR_TYPEID_TABLE:
				if (!TPageEditor_SplitTable(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
					return SLIM_E_NOMEM;
				break;
			default:
				return SLIM_E_NOTSUPPORTED;
			}
			*out_parent_block_pix = parent_pix;
			*out_next_block_pix = before_this;
			return SLIM_E_OK;
		}
	} else {
		parent_pix = ancestor_pix;
		after_this = TPageEditor_LastChild(self, parent_pix);
		before_this = slim_pix_nil;
	}
	box_id = TPageEditor_ItemTypeID(self, parent_pix);
	switch(box_id) {
	case SLIM_EDITOR_TYPEID_TABLE:
		if (!TPageEditor_InsertAnonTBody(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
			return SLIM_E_NOMEM;
		/* through */
	case SLIM_EDITOR_TYPEID_TBODY:
		if (!TPageEditor_InsertAnonTRow(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
			return SLIM_E_NOMEM;
		/* through */
	case SLIM_EDITOR_TYPEID_TROW:
		if (!TPageEditor_InsertAnonTCell(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
			return SLIM_E_NOMEM;
		/* through */
	case SLIM_EDITOR_TYPEID_BLOCK:
		break;
	default:
		return SLIM_E_NOTSUPPORTED;
	}
	*out_parent_block_pix = parent_pix;
	*out_next_block_pix = before_this;
	return SLIM_E_OK;
}

slim_bool
TPageEditor_PrepareAppendInline(TPageEditor *self, slim_pix in_parent_element_pix, TEditorBeforeThis *in_before_info,
	slim_pix *out_para_pix, slim_pix *out_inline_pix, slim_pix *out_next_inline_pix, slim_pix *out_next_paraitem_pix)
{
	slim_pix ancestor_pix, para_pix, inline_pix, next_inline_pix, next_paraitem_pix;
	TEditorItem_Paragraph *para;
	slim_pix before_this, after_this, parent_pix;
	slim_int box_id;
	slim_bool split;

	ancestor_pix = TPageEditor_ElementSelfOrAncestorBlock(self, in_parent_element_pix, &inline_pix);

	before_this = (in_before_info->fPartialBlockPix == ancestor_pix) ? in_before_info->fBoxPix : slim_pix_nil;
	if (before_this != slim_pix_nil) {
		parent_pix = TPageEditor_ParentItem(self, before_this);
		after_this = TPageEditor_PrevItem(self, before_this);
		box_id = TPageEditor_ItemTypeID(self, parent_pix);
		if (box_id != SLIM_EDITOR_TYPEID_PARAGRAPH && box_id != SLIM_EDITOR_TYPEID_BLOCK) {
			switch(box_id) {
			case SLIM_EDITOR_TYPEID_TCOLGROUP:
				if (!(TPageEditor_ItemVariantFlag(self, parent_pix) & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS))
					break;
				if (!TPageEditor_SplitTColGroup(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
					return slim_false;
				break;
			}
			split = TPageEditor_FindAncestorForPrepareAppend(self, ancestor_pix, before_this, SLIM_EDITOR_TYPEID_BLOCK);
			/* Ugh!: should exclude table-block */
			if (split) {
				switch(box_id) {
				case SLIM_EDITOR_TYPEID_TROW:
					if (!TPageEditor_SplitTRow(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
						return slim_false;
					/* through */
				case SLIM_EDITOR_TYPEID_TBODY:
					if (!TPageEditor_SplitTBody(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
						return slim_false;
					/* through */
				case SLIM_EDITOR_TYPEID_TABLE:
					if (!TPageEditor_SplitTable(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
						return slim_false;
					break;
				}
			}
		}
	} else {
		parent_pix = ancestor_pix;
		after_this = TPageEditor_LastChild(self, parent_pix);
		before_this = slim_pix_nil;
	}
	box_id = TPageEditor_ItemTypeID(self, parent_pix);
	switch(box_id) {
	case SLIM_EDITOR_TYPEID_TABLE:
		if (!TPageEditor_InsertAnonTBody(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
			return slim_false;
		/* through */
	case SLIM_EDITOR_TYPEID_TBODY:
		if (!TPageEditor_InsertAnonTRow(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
			return slim_false;
		/* through */
	case SLIM_EDITOR_TYPEID_TROW:
		if (!TPageEditor_InsertAnonTCell(self, parent_pix, after_this, before_this, &parent_pix, &after_this, &before_this))
			return slim_false;
		/* through */
	case SLIM_EDITOR_TYPEID_BLOCK: /* may be tcell's block */
		if (after_this != slim_pix_nil && TPageEditor_ItemTypeID(self, after_this) == SLIM_EDITOR_TYPEID_PARAGRAPH) {
			parent_pix = after_this;
		} else {
			parent_pix = TPageEditor_AddParagraph(self, parent_pix, before_this);
			if (!parent_pix)
				return slim_false;
		}
		before_this = slim_pix_nil;
		/* through */
	case SLIM_EDITOR_TYPEID_PARAGRAPH:
		para_pix = parent_pix;
		next_paraitem_pix = before_this;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	para = TPageEditor_LocateItem(self, para_pix);
	para->fParaFlag &= ~SLIM_EDITOR_PARA_FORMATTED;
	TPageEditor_UnlocateItem(self, para_pix);

	next_inline_pix = slim_pix_nil;
	if (out_para_pix)
		*out_para_pix = para_pix;
	if (out_inline_pix)
		*out_inline_pix = inline_pix;
	if (out_next_inline_pix)
		*out_next_inline_pix = next_inline_pix;
	if (out_next_paraitem_pix)
		*out_next_paraitem_pix = next_paraitem_pix;
	return slim_true;
}

void
TPageEditor_BindElementAndBlock(TPageEditor *self, slim_pix in_element_pix, slim_int in_bind_type,
	slim_pix in_block_pix, slim_pix in_anon_inline_pix)
{
	TEditorItem_Element *element;
	TEditorItem_Block *block;
	TEditorItem_Inline *inline_item;

	element = TPageEditor_LocateItem(self, in_element_pix);
	block = TPageEditor_LocateItem(self, in_block_pix);
	inline_item = TPageEditor_LocateItem(self, in_anon_inline_pix);
	SLIM_ASSERT(element->fType->fID == SLIM_EDITOR_TYPEID_ELEMENT);
	SLIM_ASSERT(block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
	SLIM_ASSERT(inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE);
	element->fBindType = (slim_byte)in_bind_type;
	element->fBox = in_block_pix;
	block->fElement = in_element_pix;
	block->fAnonInline = in_anon_inline_pix;
	inline_item->fElement = in_element_pix;
	TPageEditor_UnlocateItem(self, in_anon_inline_pix);
	TPageEditor_UnlocateItem(self, in_block_pix);
	TPageEditor_UnlocateItem(self, in_element_pix);
}

void
TPageEditor_BindElementAndInline(TPageEditor *self, slim_pix in_element_pix, slim_int in_bind_type,
	slim_pix in_inline_pix)
{
	TEditorItem_Element *element;
	TEditorItem_Inline *inline_item;

	element = TPageEditor_LocateItem(self, in_element_pix);
	inline_item = TPageEditor_LocateItem(self, in_inline_pix);
	SLIM_ASSERT(element->fType->fID == SLIM_EDITOR_TYPEID_ELEMENT);
	SLIM_ASSERT(inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE);
	element->fBindType = (slim_byte)in_bind_type;
	element->fBox = in_inline_pix;
	inline_item->fElement = in_element_pix;
	TPageEditor_UnlocateItem(self, in_inline_pix);
	TPageEditor_UnlocateItem(self, in_element_pix);
}

slim_pix
TPageEditor_ElementBGImageBoxPix(TPageEditor *self, slim_pix in_element_pix)
{
	TEditorItem *item;
	slim_pix box_pix, inline_pix;

	box_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	switch (TPageEditor_ElementBindType(self, in_element_pix)) {
	case SLIM_EDITOR_BIND_MARQUEE:
	case SLIM_EDITOR_BIND_INLINEMARQUEE:
	case SLIM_EDITOR_BIND_FLOATMARQUEE:
	case SLIM_EDITOR_BIND_ABSOLUTEMARQUEE:
	case SLIM_EDITOR_BIND_SCROLL:
	case SLIM_EDITOR_BIND_INLINESCROLL:
	case SLIM_EDITOR_BIND_FLOATSCROLL:
	case SLIM_EDITOR_BIND_ABSOLUTESCROLL:
		box_pix = TPageEditor_ParentItem(self, box_pix);
		/* through */
	case SLIM_EDITOR_BIND_TCELL:
	case SLIM_EDITOR_BIND_TCAPTION:
		box_pix = TPageEditor_ParentItem(self, box_pix);
		box_pix = TPageEditor_ParentItem(self, box_pix);
		break;
	case SLIM_EDITOR_BIND_TABLE:
	case SLIM_EDITOR_BIND_INLINETABLE:
	case SLIM_EDITOR_BIND_FLOATTABLE:
	case SLIM_EDITOR_BIND_ABSOLUTETABLE:
		box_pix = TPageEditor_LastChild(self, box_pix);
		break;
	case SLIM_EDITOR_BIND_IMAGE:
	case SLIM_EDITOR_BIND_BLOCKIMAGE:
	case SLIM_EDITOR_BIND_FLOATIMAGE:
	case SLIM_EDITOR_BIND_ABSOLUTEIMAGE:
	case SLIM_EDITOR_BIND_CANVAS:
	case SLIM_EDITOR_BIND_BLOCKCANVAS:
	case SLIM_EDITOR_BIND_FLOATCANVAS:
	case SLIM_EDITOR_BIND_ABSOLUTECANVAS:
	case SLIM_EDITOR_BIND_IFRAME:
	case SLIM_EDITOR_BIND_BLOCKIFRAME:
	case SLIM_EDITOR_BIND_FLOATIFRAME:
	case SLIM_EDITOR_BIND_ABSOLUTEIFRAME:
	case SLIM_EDITOR_BIND_EMBED:
	case SLIM_EDITOR_BIND_BLOCKEMBED:
	case SLIM_EDITOR_BIND_FLOATEMBED:
	case SLIM_EDITOR_BIND_ABSOLUTEEMBED:
	case SLIM_EDITOR_BIND_PROG:
	case SLIM_EDITOR_BIND_BLOCKPROG:
	case SLIM_EDITOR_BIND_FLOATPROG:
	case SLIM_EDITOR_BIND_ABSOLUTEPROG:
	case SLIM_EDITOR_BIND_INPUT:
	case SLIM_EDITOR_BIND_BLOCKINPUT:
	case SLIM_EDITOR_BIND_FLOATINPUT:
	case SLIM_EDITOR_BIND_ABSOLUTEINPUT:
	case SLIM_EDITOR_BIND_IMAGEINPUT:
	case SLIM_EDITOR_BIND_BLOCKIMAGEINPUT:
	case SLIM_EDITOR_BIND_FLOATIMAGEINPUT:
	case SLIM_EDITOR_BIND_ABSOLUTEIMAGEINPUT:
		inline_pix = box_pix;
		item = TPageEditor_LocateItem(self, inline_pix);
		SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_INLINE);
		box_pix = item->uInline.fParagraphItem;
		TPageEditor_UnlocateItem(self, inline_pix);
		break;
	default:
		break;
	}
	return box_pix;
}

static slim_int
TPageEditor_ContainedBottom(TPageEditor *self, slim_pix in_pix, slim_pix in_expand_pix, slim_int in_top)
{
	TEditorStyle_BlockEx *style_ex;
	TEditorItem *item, *item2;
	slim_pix pix, pix2;
	slim_int bottom;

	if (in_expand_pix) {
		pix = in_expand_pix;
	} else {
		pix = TPageEditor_LastChild(self, in_pix);
		if (pix == slim_pix_nil)
			return in_top;
	}
	item = TPageEditor_LocateItem(self, pix);
	switch (item->uObject.fType->fID) {
	case SLIM_EDITOR_TYPEID_PARAGRAPH:
		bottom = item->uParagraph.fRect.fY + item->uParagraph.fRect.fHeight;
		break;
	case SLIM_EDITOR_TYPEID_BLOCK:
		bottom = item->uBlock.fRect.fY + item->uBlock.fRect.fHeight;
		break;
	case SLIM_EDITOR_TYPEID_TABLE:
		/* new_bottom = item->uTable.fBoundRectY + item->uTable.fBoundRectHeight; */
		bottom = item->uTable.fBoundRectHeight; /* BoundRectY is always 0 */
		break;
	case SLIM_EDITOR_TYPEID_MARQUEE:
	case SLIM_EDITOR_TYPEID_SCROLL:
		pix2 = TEditorItem_FirstChild(item);
		pix2 = TPageEditor_FirstChild(self, pix2);
		item2 = TPageEditor_LocateItem(self, pix2);
		bottom = item2->uBlock.fRect.fY + item2->uBlock.fRect.fHeight;
		TPageEditor_UnlocateItem(self, pix2);
		pix2 = TEditorItem_ParentItem(item);
		style_ex = TPageEditor_LocateBlockStyleEx(self, pix2);
		bottom += style_ex->fBorderWidth[SLIM_STYLE_TOP];
		bottom -= style_ex->fPadding[SLIM_STYLE_BOTTOM];
		TPageEditor_UnlocateBlockStyleEx(self, pix2);
		break;
	case SLIM_EDITOR_TYPEID_DELAYEDFORMATMARK:
		TPageEditor_UnlocateItem(self, pix);
		return in_top;
	default:
		SLIM_ASSERT(slim_false);
		TPageEditor_UnlocateItem(self, pix);
		return in_top;
	}
	TPageEditor_UnlocateItem(self, pix);
	return bottom;
}

static slim_int
TPageEditor_AdjustBlockAutoHeight(TPageEditor *self, slim_pix in_block_pix, TEditorItem_Block *in_block,
								  TEditorStyle_BlockEx *in_style_ex, slim_pix in_expand_pix)
{
	TEditorItem_Scroll *scroll;
	slim_pix child_pix;
	slim_int bottom, bp_top, bp_bottom, bp, h, dh, limit, dv, sb_h;

	SLIM_ASSERT(in_style_ex->fMinHeight <= in_style_ex->fMaxHeight);

	bp_top = in_style_ex->fPadding[SLIM_STYLE_TOP] + in_style_ex->fBorderWidth[SLIM_STYLE_TOP];
	bp_bottom = in_style_ex->fPadding[SLIM_STYLE_BOTTOM] + in_style_ex->fBorderWidth[SLIM_STYLE_BOTTOM];
	bp = bp_top + bp_bottom;
	in_block->fBlockFlag &= ~SLIM_EDITOR_BLOCK_CONSTRAINED_HEIGHT;

	if ((in_block->fBlockType & SLIM_EDITOR_BOX_OVERFLOWMASK) == SLIM_EDITOR_BOX_OVERFLOW_VISIBLE) {
		if (in_expand_pix == slim_pix_nil) {
			h = in_block->fRect.fHeight;
			bottom = h - bp_bottom;
		} else {
			bottom = TPageEditor_ContainedBottom(self, in_block_pix, in_expand_pix, bp_top);
			h = bottom + bp_bottom;
		}
		if (in_block->fBlockFlag & SLIM_EDITOR_BLOCK_FLOATBASE_CHILD) {
			dh = TPageEditor_AdjustFloat(self, TEditorItem_ParentItem(in_block),
				in_block->fRect.fY + bottom, SLIM_STYLE_ENUM_BOTH);
			if (dh != 0) {
				h += dh;
			}
		}
		if (in_style_ex->fMaxHeight != SLIM_INT_MAX) {
			limit = in_style_ex->fMaxHeight + bp;
			if (h > limit) {
				h = limit;
				in_block->fBlockFlag |= SLIM_EDITOR_BLOCK_CONSTRAINED_HEIGHT;
			}
		}
		limit = in_style_ex->fMinHeight + bp;
		if (h < limit) {
			h = limit;
			in_block->fBlockFlag |= SLIM_EDITOR_BLOCK_CONSTRAINED_HEIGHT;
		}
	} else {
		child_pix = TPageEditor_LastChild(self, in_block_pix);
		scroll = TPageEditor_LocateItem(self, child_pix);
		if (scroll->fScrollFlag & SLIM_EDITOR_SCROLL_HSCROLLBAR) {
			sb_h = TPageEditor_OverflowHScrollBarHeight(self);
		} else {
			sb_h = 0;
		}
		if (in_expand_pix == slim_pix_nil) {
			h = in_block->fRect.fHeight;
			bottom = h - bp_bottom - sb_h;
		} else {
			bottom = TPageEditor_ContainedBottom(self, in_block_pix, in_expand_pix, bp_top);
			h = bottom + bp_bottom + sb_h;
		}
		if (in_block->fBlockFlag & SLIM_EDITOR_BLOCK_FLOATBASE_CHILD) {
			dh = TPageEditor_AdjustFloat(self, TEditorItem_ParentItem(in_block),
				in_block->fRect.fY + bottom, SLIM_STYLE_ENUM_BOTH);
			if (dh != 0) {
				h += dh;
			}
		}
		if (in_style_ex->fMaxHeight != SLIM_INT_MAX) {
			limit = in_style_ex->fMaxHeight + bp;
			if (h > limit) {
				h = limit;
				in_block->fBlockFlag |= SLIM_EDITOR_BLOCK_CONSTRAINED_HEIGHT;
			}
		}
		limit = in_style_ex->fMinHeight + bp;
		if (h < limit) {
			h = limit;
			in_block->fBlockFlag |= SLIM_EDITOR_BLOCK_CONSTRAINED_HEIGHT;
		}
		scroll->fClientRect.fHeight = h - in_style_ex->fBorderWidth[SLIM_STYLE_TOP]
			- in_style_ex->fBorderWidth[SLIM_STYLE_BOTTOM] - sb_h;
		TPageEditor_UnlocateItem(self, child_pix);
	} 

	dv = h - in_block->fRect.fHeight;
	in_block->fRect.fHeight += dv;
	return dv;
}

/* if you modify this function, please reflect the same change to TPageEditor_PropagateHangs().*/
slim_bool
TPageEditor_PropagateExpand(TPageEditor *self, slim_pix in_pix, slim_int in_dv,
							slim_int in_left, slim_int in_right, slim_int in_margin_right,
							slim_int in_top, slim_int in_bottom)
{
	slim_pix pix, child_pix;
	TEditorItem *item, *child_item;
	TEditorItem_Paragraph *paragraph;
	slim_int dv, left, right, top, bottom, w, outline_ext, margin_right;
	slim_int temp_value, para_x, para_y, para_width, para_height;
	TEditorStyle_BlockEx *style_ex;
	TEditorStyle_BlockDisplayEx *disp_style_ex;
	TEditorItemHangArg hang_arg, dummy_hang_arg;
	slim_bool br, child_has_context;

	pix = in_pix;
	child_pix = slim_pix_nil;
	dv = in_dv;
	left = in_left; right = in_right;
	top = in_top; bottom = in_bottom;
	margin_right = in_margin_right;
	br = child_has_context = slim_false;
	for (;;){
		item = TPageEditor_LockItem(self, pix);
		if (pix == in_pix){
			if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_BLOCK){
				style_ex = TPageEditor_LocateBlockStyleEx(self, pix);
				if (style_ex->fHeight < 0 || item->uBlock.fBlockType == SLIM_EDITOR_BOX_ROOT) {
					TPageEditor_AdjustBlockAutoHeight(self, pix, &item->uBlock, style_ex, slim_pix_nil);
				}
				TPageEditor_UnlocateBlockStyleEx(self, pix);
				child_has_context = (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_BLOCKCONTEXT);
			} else if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_PARAGRAPH) {
				paragraph = TPageEditor_LocateItem(self, pix);
				para_x = paragraph->fRect.fX;
				para_y = paragraph->fRect.fY;
				para_width = paragraph->fRect.fWidth;
				para_height = paragraph->fRect.fHeight; 
				TPageEditor_UnlocateItem(self, pix);
				temp_value = right - para_x - para_width;
				if (temp_value < 0)
					temp_value = 0;
				if (!TPageEditor_SetParagraphOverhangWidth(self, pix, temp_value, &dummy_hang_arg))
					goto cleanup;
				temp_value = -left + para_x;
				if (temp_value < 0)
					temp_value = 0;
				if (!TPageEditor_SetParagraphUnderhangWidth(self, pix, temp_value, &dummy_hang_arg))
					goto cleanup;
				temp_value = bottom - para_y - para_height;
				if (temp_value < 0)
					temp_value = 0;
				if (!TPageEditor_SetParagraphOverhangHeight(self, pix, temp_value, &dummy_hang_arg))
					goto cleanup;
				temp_value = -top + para_y;
				if (temp_value < 0)
					temp_value = 0;
				if (!TPageEditor_SetParagraphUnderhangHeight(self, pix, temp_value, &dummy_hang_arg))
					goto cleanup;
			}
		} else {
			if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_FLOATBASE){
				br = slim_true;
			}else{
				SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
				style_ex = TPageEditor_LockBlockStyleEx(self, pix);
				if (style_ex->fHeight >= 0 && item->uBlock.fBlockType != SLIM_EDITOR_BOX_ROOT) {
					/* means height is fixed */
					dv = 0;
				}else{
					if (dv != 0) {
						dv = TPageEditor_AdjustBlockAutoHeight(self, pix, &item->uBlock, style_ex, child_pix);
						if (!TPageEditor_HandleOverhangHeightChange(self, pix, dv)) {
							TPageEditor_UnlockBlockStyleEx(self, pix);
							goto cleanup;
						}
						/* These tricky code is for the code commented out below; dv is used in that code */
					}
				}
				TPageEditor_UnlockBlockStyleEx(self, pix);
				outline_ext = 0;
				if (item->uBlock.fDisplayStyleEx != slim_pix_nil){
					disp_style_ex = TPageEditor_LocateBlockDisplayStyleEx(self, pix);
					if (disp_style_ex->fOutlineWidth > 0 && (disp_style_ex->fOutlineWidth + disp_style_ex->fOutlineOffset) > 0)
						outline_ext = disp_style_ex->fOutlineWidth + disp_style_ex->fOutlineOffset;
					TPageEditor_UnlocateBlockDisplayStyleEx(self, pix);
				}
				hang_arg.fOverhangWidthDecreased = hang_arg.fUnderhangWidthDecreased = slim_false;
				hang_arg.fOverhangHeightDecreased = hang_arg.fUnderhangHeightDecreased = slim_false;
				if (right > 0){
					if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_AUTOWIDTH){
						style_ex = TPageEditor_LocateBlockStyleEx(self, pix);
						child_item = TPageEditor_LocateItem(self, child_pix);
						/* child_item must be float or absolutely positioned replaced element */
						SLIM_ASSERT(child_item->uObject.fType->fID == SLIM_EDITOR_TYPEID_PARAGRAPH);
						w = child_item->uParagraph.fRect.fX + child_item->uParagraph.fRect.fWidth + margin_right + style_ex->fPadding[SLIM_STYLE_RIGHT] + style_ex->fBorderWidth[SLIM_STYLE_RIGHT];
						TPageEditor_UnlocateItem(self, child_pix);
						TPageEditor_UnlocateBlockStyleEx(self, pix);
						if (item->uBlock.fRect.fWidth < w)
							item->uBlock.fRect.fWidth = w;
					}
					if (child_has_context)
						right = 0;
					if (right < outline_ext + item->uBlock.fRect.fWidth)
						right = outline_ext + item->uBlock.fRect.fWidth;
					temp_value = right - item->uBlock.fRect.fWidth;
					SLIM_ASSERT(temp_value >= 0);
					if (!TPageEditor_SetBlockOverhangWidth(self, pix, temp_value, &hang_arg))
						goto cleanup;
					right += item->uBlock.fRect.fX;
					margin_right = item->uBlock.fStyle.fMargin[SLIM_STYLE_RIGHT];
				}
				if (left < 0){
					if (child_has_context)
						left = 0;
					if (left > -outline_ext)
						left = -outline_ext;
					if (!TPageEditor_SetBlockUnderhangWidth(self, pix, -left, &hang_arg))
						goto cleanup;
					left += item->uBlock.fRect.fX;
				}
				if (bottom > 0) {
					if (child_has_context)
						bottom = 0;
					if (bottom < outline_ext + item->uBlock.fRect.fHeight)
						bottom = outline_ext + item->uBlock.fRect.fHeight;
					temp_value = bottom - item->uBlock.fRect.fHeight;
					SLIM_ASSERT(temp_value >= 0);
					if (!TPageEditor_SetBlockOverhangHeight(self, pix, temp_value, &hang_arg))
						goto cleanup;
					bottom += item->uBlock.fRect.fY;
				}
				if (top < 0){
					if (child_has_context)
						top = 0;
					if (top > -outline_ext)
						top = -outline_ext;
					if (!TPageEditor_SetBlockUnderhangHeight(self, pix, -top, &hang_arg))
						goto cleanup;
					top += item->uBlock.fRect.fY;
				}
				child_has_context = (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_BLOCKCONTEXT);
				if (hang_arg.fOverhangWidthDecreased || hang_arg.fUnderhangWidthDecreased ||
					hang_arg.fOverhangHeightDecreased || hang_arg.fUnderhangHeightDecreased) {
					if (!TPageEditor_RecalcBlockHangs(self, pix, &hang_arg))
						goto cleanup;
				}
			}
		} 
		TPageEditor_UnlockItem(self, pix);
		if (br)
			break;
#if 0
		/* Ugh!: This code is for future use */
		{
			slim_pix pix2;
			TEditorItem *item2;
			pix2 = TPageEditor_NextItem(self, pix);
			if (dv != 0){
				while (pix2){
					item2 = TPageEditor_LocateItem(self, pix2);
					switch (item2->uObject.fType->fID){
					case SLIM_EDITOR_TYPEID_PARAGRAPH:
						item2->uParagraph.fRect.fY += dv;
						break;
					case SLIM_EDITOR_TYPEID_FLOATBASE:
						break;
					default:
						SLIM_ASSERT(item2->uObject.fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
						item2->uBlock.fRect.fY += dv;
						break;
					}
					TPageEditor_UnlocateItem(self, pix2);
					pix2 = TPageEditor_NextItem(self, pix2);
				}
			}
		}
#endif
		child_pix = pix;
		pix = TPageEditor_ParentItem(self, child_pix);
	}
	return slim_true;
cleanup:
	TPageEditor_UnlockItem(self, pix);
	return slim_false;
}

static slim_bool
TPageEditor_RecalcTableHangs(TPageEditor *self, slim_pix in_pix)
{
	TTreeTraverse trav;
	slim_int dir, type, cells_min_left, cells_max_right, cells_min_top, cells_max_bottom, temp, outline_ext;
	slim_pix pix, tcell_pix, tcap_pix, fb_pix, block_pix;
	TEditorItem_Table *table;
	TEditorItem_TCaption *tcap;
	TEditorItem_TCell *tcell;
	TEditorItem_FloatBase *fb;
	TEditorItem_Block *block;
	TEditorBlockInfoEx *block_info_ex;
	TEditorStyle_TCellDisplayEx *disp_style_ex;

	cells_min_left = cells_max_right = cells_min_top = cells_max_bottom = 0;
	TPageEditorTraverse_Initialize(&trav, in_pix, SLIM_DOWN);
	for (;;) {
		if (TPageEditorTraverse_Visited(&trav, in_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		if (dir == SLIM_UP)
			continue;
		type = TPageEditor_ItemTypeID(self, pix);
		switch (type) {
		case SLIM_EDITOR_TYPEID_TCELL:
			tcell_pix = pix;
			fb_pix = TPageEditor_FirstChild(self, tcell_pix);
			block_pix = TPageEditor_FirstChild(self, fb_pix);
			block = TPageEditor_LocateItem(self, block_pix);
			tcell = TPageEditor_LocateItem(self, tcell_pix);
			if (block->fInfoEx != slim_pix_nil && !(tcell->fCellFlag & SLIM_TCELL_FLAG_STYLE_OVERFLOW_HIDDEN)) {
				fb = TPageEditor_LocateItem(self, fb_pix);
				block_info_ex = TPageEditor_LocateItem(self, block->fInfoEx);
				if (block_info_ex->fUnderhangWidth != 0) {
					temp = tcell->fRect.fX + fb->fX + block->fRect.fX - block_info_ex->fUnderhangWidth;
					if (cells_min_left > temp)
						cells_min_left = temp;
				}
				if (block_info_ex->fOverhangWidth != 0) {
					temp = tcell->fRect.fX + fb->fX + block->fRect.fX + block->fRect.fWidth + block_info_ex->fOverhangWidth;
					if (cells_max_right < temp)
						cells_max_right = temp;
				}
				if (block_info_ex->fUnderhangHeight != 0) {
					temp = tcell->fRect.fY + fb->fY + block->fRect.fY - block_info_ex->fUnderhangHeight;
					if (cells_min_top > temp)
						cells_min_top = temp;
				}
				if (block_info_ex->fOverhangHeight != 0) {
					temp = tcell->fRect.fY + fb->fY + block->fRect.fY + block->fRect.fHeight + block_info_ex->fOverhangHeight;
					if (cells_max_bottom < temp)
						cells_max_bottom = temp;
				}
				TPageEditor_UnlocateItem(self, block->fInfoEx);
				TPageEditor_UnlocateItem(self, fb_pix);
			}
			disp_style_ex = TPageEditor_LocateTCellDisplayStyleEx(self, tcell_pix);
			if (disp_style_ex->fOutlineWidth > 0 && disp_style_ex->fOutlineWidth + disp_style_ex->fOutlineOffset > 0) {
				outline_ext = disp_style_ex->fOutlineWidth + disp_style_ex->fOutlineOffset;
				temp = tcell->fRect.fX - outline_ext;
				if (cells_min_left > temp)
					cells_min_left = temp;
				temp = tcell->fRect.fX + tcell->fRect.fWidth + outline_ext;
				if (cells_max_right < temp)
					cells_max_right = temp;
				temp = tcell->fRect.fY - outline_ext;
				if (cells_min_top > temp)
					cells_min_top = temp;
				temp = tcell->fRect.fY + tcell->fRect.fHeight + outline_ext;
				if (cells_max_bottom < temp)
					cells_max_bottom = temp;
			}
			TPageEditor_UnlocateTCellDisplayStyleEx(self, tcell_pix);
			TPageEditor_UnlocateItem(self, tcell_pix);
			TPageEditor_UnlocateItem(self, block_pix);
			TPageEditorTraverse_SkipDescendants(&trav);
			break;
		case SLIM_EDITOR_TYPEID_TCAPTION:
			tcap_pix = pix;
			fb_pix = TPageEditor_FirstChild(self, tcap_pix);
			block_pix = TPageEditor_FirstChild(self, fb_pix);
			block = TPageEditor_LocateItem(self, block_pix);
			tcap = TPageEditor_LocateItem(self, tcap_pix);
			if (block->fInfoEx != slim_pix_nil) {
				fb = TPageEditor_LocateItem(self, fb_pix);
				block_info_ex = TPageEditor_LocateItem(self, block->fInfoEx);
				if (block_info_ex->fUnderhangWidth != 0) {
					temp = tcap->fRect.fX + fb->fX + block->fRect.fX - block_info_ex->fUnderhangWidth;
					if (cells_min_left > temp)
						cells_min_left = temp;
				}
				if (block_info_ex->fOverhangWidth != 0) {
					temp = tcap->fRect.fX + fb->fX + block->fRect.fX + block->fRect.fWidth + block_info_ex->fOverhangWidth;
					if (cells_max_right < temp)
						cells_max_right = temp;
				}
				if (block_info_ex->fUnderhangHeight != 0) {
					temp = tcap->fRect.fY + fb->fY + block->fRect.fY - block_info_ex->fUnderhangHeight;
					if (cells_min_top > temp)
						cells_min_top = temp;
				}
				if (block_info_ex->fOverhangHeight != 0) {
					temp = tcap->fRect.fY + fb->fY + block->fRect.fY + block->fRect.fHeight + block_info_ex->fOverhangHeight;
					if (cells_max_bottom < temp)
						cells_max_bottom = temp;
				}
				TPageEditor_UnlocateItem(self, block->fInfoEx);
				TPageEditor_UnlocateItem(self, fb_pix);
			} else {
				temp = tcap->fRect.fX;
				if (cells_min_left > temp)
					cells_min_left = temp;
				temp = tcap->fRect.fX + tcap->fRect.fWidth;
				if (cells_max_right < temp)
					cells_max_right = temp;
				temp = tcap->fRect.fY;
				if (cells_min_top > temp)
					cells_min_top = temp;
				temp = tcap->fRect.fY + tcap->fRect.fHeight;
				if (cells_max_bottom < temp)
					cells_max_bottom = temp;
			}
			if (tcap->fDisplayStyle.fOutlineWidth > 0 && tcap->fDisplayStyle.fOutlineWidth + tcap->fDisplayStyle.fOutlineOffset > 0) {
				outline_ext = tcap->fDisplayStyle.fOutlineWidth + tcap->fDisplayStyle.fOutlineOffset;
				temp = tcap->fRect.fX - outline_ext;
				if (cells_min_left > temp)
					cells_min_left = temp;
				temp = tcap->fRect.fX + tcap->fRect.fWidth + outline_ext;
				if (cells_max_right < temp)
					cells_max_right = temp;
				temp = tcap->fRect.fY - outline_ext;
				if (cells_min_top > temp)
					cells_min_top = temp;
				temp = tcap->fRect.fY + tcap->fRect.fHeight + outline_ext;
				if (cells_max_bottom < temp)
					cells_max_bottom = temp;
			}
			TPageEditor_UnlocateItem(self, tcap_pix);
			TPageEditor_UnlocateItem(self, block_pix);
			TPageEditorTraverse_SkipDescendants(&trav);
			break;
		default:
			break;
		}
	}
	table = TPageEditor_LockItem(self, in_pix);
	cells_min_left += table->fRect.fX;
	cells_max_right += table->fRect.fX;
	cells_min_top += table->fRect.fY;
	cells_max_bottom += table->fRect.fY;
	if (cells_min_left < 0 || cells_min_top < 0 ||
		cells_max_right > table->fBoundRectWidth || cells_max_bottom > table->fBoundRectHeight) {
		if (table->fInfoEx == slim_pix_nil) {
			table->fInfoEx = TPageEditor_NewEditorBlockInfoEx(self);
			if (table->fInfoEx == slim_pix_nil) {
				TPageEditor_UnlockItem(self, in_pix);
				return slim_false; /* memory error */
			}
		}
		block_info_ex = TPageEditor_LocateItem(self, table->fInfoEx);
		block_info_ex->fUnderhangWidth = SLIM_MAX(-cells_min_left, 0);
		block_info_ex->fOverhangWidth = SLIM_MAX(cells_max_right - table->fBoundRectWidth, 0);
		block_info_ex->fUnderhangHeight = SLIM_MAX(-cells_min_top, 0);
		block_info_ex->fOverhangHeight = SLIM_MAX(cells_max_bottom - table->fBoundRectHeight, 0);
		TPageEditor_UnlocateItem(self, table->fInfoEx);
	}
	if (table->fDisplayStyle.fOutlineWidth > 0 &&
		table->fDisplayStyle.fOutlineWidth + table->fDisplayStyle.fOutlineOffset > 0) {
		outline_ext = table->fDisplayStyle.fOutlineWidth + table->fDisplayStyle.fOutlineOffset;
		if (table->fInfoEx == slim_pix_nil) {
			table->fInfoEx = TPageEditor_NewEditorBlockInfoEx(self);
			if (table->fInfoEx == slim_pix_nil) {
				TPageEditor_UnlockItem(self, in_pix);
				return slim_false; /* memory error */
			}
		}
		block_info_ex = TPageEditor_LocateItem(self, table->fInfoEx);
		block_info_ex->fUnderhangWidth = SLIM_MAX(block_info_ex->fUnderhangWidth, outline_ext);
		block_info_ex->fOverhangWidth = SLIM_MAX(block_info_ex->fOverhangWidth, outline_ext);
		block_info_ex->fUnderhangHeight = SLIM_MAX(block_info_ex->fUnderhangHeight, outline_ext);
		block_info_ex->fOverhangHeight = SLIM_MAX(block_info_ex->fOverhangHeight, outline_ext);
		TPageEditor_UnlocateItem(self, table->fInfoEx);
	}
	TPageEditor_UnlockItem(self, in_pix);
	return slim_true;
}

/* if you modify this function, please reflect the same change to TPageEditor_PropagateExpand().*/
slim_bool
TPageEditor_PropagateHangs(TPageEditor *self, slim_pix in_pix, slim_int in_left,
						   slim_int in_right, slim_int in_top, slim_int in_bottom)
{
	slim_pix pix;
	TEditorItem *item;
	TEditorItem_Paragraph *paragraph;
	slim_int left, right, top, bottom, outline_ext;
	slim_int temp_value, para_x, para_y, para_width, para_height;
	TEditorStyle_BlockDisplayEx *disp_style_ex;
	TEditorItemHangArg hang_arg, dummy_hang_arg;
	slim_bool br, child_has_context;

	pix = in_pix;
	left = in_left; right = in_right;
	top = in_top; bottom = in_bottom;
	br = child_has_context = slim_false;
	for (;;) {
		item = TPageEditor_LockItem(self, pix);
		if (pix == in_pix) {
			if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_BLOCK) {
				child_has_context = (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_BLOCKCONTEXT);
			} else if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_PARAGRAPH) {
				paragraph = TPageEditor_LocateItem(self, pix);
				para_x = paragraph->fRect.fX;
				para_y = paragraph->fRect.fY;
				para_width = paragraph->fRect.fWidth;
				para_height = paragraph->fRect.fHeight; 
				TPageEditor_UnlocateItem(self, pix);
				temp_value = right - para_x - para_width;
				if (temp_value < 0)
					temp_value = 0;
				if (!TPageEditor_SetParagraphOverhangWidth(self, pix, temp_value, &dummy_hang_arg))
					goto cleanup;
				temp_value = -left + para_x;
				if (temp_value < 0)
					temp_value = 0;
				if (!TPageEditor_SetParagraphUnderhangWidth(self, pix, temp_value, &dummy_hang_arg))
					goto cleanup;
				temp_value = bottom - para_y - para_height;
				if (temp_value < 0)
					temp_value = 0;
				if (!TPageEditor_SetParagraphOverhangHeight(self, pix, temp_value, &dummy_hang_arg))
					goto cleanup;
				temp_value = -top + para_y;
				if (temp_value < 0)
					temp_value = 0;
				if (!TPageEditor_SetParagraphUnderhangHeight(self, pix, temp_value, &dummy_hang_arg))
					goto cleanup;
			}
		} else {
			if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_FLOATBASE) {
				slim_pix parent_pix;
				slim_int parent_type;

				parent_pix = TPageEditor_ParentItem(self, pix);
				parent_type = TPageEditor_ItemTypeID(self, parent_pix);
				if (parent_type != SLIM_EDITOR_TYPEID_TCELL && parent_type != SLIM_EDITOR_TYPEID_TCAPTION) {
					br = slim_true;
				} else {
					TPageEditor_UnlockItem(self, pix);
					if (parent_type == SLIM_EDITOR_TYPEID_TCELL) {
						pix = parent_pix; /* tcell */
						pix = TPageEditor_ParentItem(self, pix); /* trow */
						pix = TPageEditor_ParentItem(self, pix); /* tbody */
						pix = TPageEditor_ParentItem(self, pix); /* table */
					} else {
						pix = parent_pix; /* tcaption */
						pix = TPageEditor_ParentItem(self, pix); /* table */
					}
					item = TPageEditor_LockItem(self, pix);
					SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_TABLE);
					if (!TPageEditor_RecalcTableHangs(self, pix)) {
						goto cleanup;
					}
					{
						TEditorItem_Block *block;
						TEditorBlockInfoEx *block_info_ex;
						slim_pix block_pix;

						block_pix = TPageEditor_ParentItem(self, pix);
						block = TPageEditor_LocateItem(self, block_pix);
						SLIM_ASSERT(block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
						TPageEditor_UnlocateItem(self, block_pix);

						left = top = 0;
						right = item->uTable.fBoundRectWidth;
						bottom = item->uTable.fBoundRectHeight;
						if (item->uTable.fInfoEx != slim_pix_nil) {
							block_info_ex = TPageEditor_LocateItem(self, item->uTable.fInfoEx);
							if (block_info_ex->fUnderhangWidth > 0)
								left -= block_info_ex->fUnderhangWidth;
							if (block_info_ex->fOverhangWidth > 0)
								right += block_info_ex->fOverhangWidth;
							if (block_info_ex->fUnderhangHeight > 0)
								top -= block_info_ex->fUnderhangHeight;
							if (block_info_ex->fOverhangHeight > 0)
								bottom += block_info_ex->fOverhangHeight;
							TPageEditor_UnlocateItem(self, item->uTable.fInfoEx);
						}
					}
					child_has_context = slim_false;
				}
			} else {
				SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
				outline_ext = 0;
				if (item->uBlock.fDisplayStyleEx != slim_pix_nil) {
					disp_style_ex = TPageEditor_LocateBlockDisplayStyleEx(self, pix);
					if (disp_style_ex->fOutlineWidth > 0 && (disp_style_ex->fOutlineWidth + disp_style_ex->fOutlineOffset) > 0)
						outline_ext = disp_style_ex->fOutlineWidth + disp_style_ex->fOutlineOffset;
					TPageEditor_UnlocateBlockDisplayStyleEx(self, pix);
				}
				hang_arg.fOverhangWidthDecreased = hang_arg.fUnderhangWidthDecreased = slim_false;
				hang_arg.fOverhangHeightDecreased = hang_arg.fUnderhangHeightDecreased = slim_false;
				if (right > 0) {
					if (child_has_context)
						right = 0;
					if (right < outline_ext + item->uBlock.fRect.fWidth)
						right = outline_ext + item->uBlock.fRect.fWidth;
					temp_value = right - item->uBlock.fRect.fWidth;
					SLIM_ASSERT(temp_value >= 0);
					if (!TPageEditor_SetBlockOverhangWidth(self, pix, temp_value, &hang_arg))
						goto cleanup;
					right += item->uBlock.fRect.fX;
				}
				if (left < 0) {
					if (left > -outline_ext)
						left = -outline_ext;
					if (!TPageEditor_SetBlockUnderhangWidth(self, pix, -left, &hang_arg))
						goto cleanup;
					left += item->uBlock.fRect.fX;
				}
				if (bottom > 0) {
					if (child_has_context)
						bottom = 0;
					if (bottom < outline_ext + item->uBlock.fRect.fHeight)
						bottom = outline_ext + item->uBlock.fRect.fHeight;
					temp_value = bottom - item->uBlock.fRect.fHeight;
					SLIM_ASSERT(temp_value >= 0);
					if (!TPageEditor_SetBlockOverhangHeight(self, pix, temp_value, &hang_arg))
						goto cleanup;
					bottom += item->uBlock.fRect.fY;
				}
				if (top < 0) {
					if (child_has_context)
						top = 0;
					if (top > -outline_ext)
						top = -outline_ext;
					if (!TPageEditor_SetBlockUnderhangHeight(self, pix, -top, &hang_arg))
						goto cleanup;
					top += item->uBlock.fRect.fY;
				}
				child_has_context = (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_BLOCKCONTEXT);
				if (hang_arg.fOverhangWidthDecreased || hang_arg.fUnderhangWidthDecreased ||
					hang_arg.fOverhangHeightDecreased || hang_arg.fUnderhangHeightDecreased) {
					if (!TPageEditor_RecalcBlockHangs(self, pix, &hang_arg))
						goto cleanup;
				}
			}
		} 
		TPageEditor_UnlockItem(self, pix);
		if (br)
			break;
		pix = TPageEditor_ParentItem(self, pix);
	}
	return slim_true;
cleanup:
	TPageEditor_UnlockItem(self, pix);
	return slim_false;
}

slim_bool
TPageEditor_HandleOverhangHeightChange(TPageEditor *self, slim_pix in_pix, slim_int in_dy)
{
	TEditorItem_Block *block;
	TEditorBlockInfoEx *block_info;
	TEditorItemHangArg hang_arg;
	slim_int cur_oh_height, temp_oh_height;
	slim_bool ok = slim_true;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&hang_arg, 0, sizeof(TEditorItemHangArg));
#endif

	block = TPageEditor_LocateItem(self, in_pix);
	if (block->fInfoEx != slim_pix_nil) {
		block_info = TPageEditor_LocateItem(self, block->fInfoEx);
		cur_oh_height = block_info->fOverhangHeight;
		TPageEditor_UnlocateItem(self, block->fInfoEx);
	} else {
		cur_oh_height = 0;
	}
	TPageEditor_UnlocateItem(self, in_pix);

	hang_arg.fOverhangWidthDecreased = hang_arg.fUnderhangWidthDecreased = slim_false;
	hang_arg.fOverhangHeightDecreased = hang_arg.fUnderhangHeightDecreased = slim_false;
	temp_oh_height = cur_oh_height - in_dy;
	if (temp_oh_height < 0)
		temp_oh_height = 0;
	if (in_dy > 0) {
		/* shrinked */
		ok = TPageEditor_SetBlockOverhangHeight(self, in_pix, temp_oh_height, &hang_arg);
		if (ok && hang_arg.fOverhangHeightDecreased) {
			ok = TPageEditor_RecalcBlockHangs(self, in_pix, &hang_arg);
		}
	}
	if (in_dy < 0) {
		/* expanded */
		if (cur_oh_height == 0) {
			hang_arg.fOverhangHeightDecreased = slim_true;
			hang_arg.fPrevOverhangHeight = temp_oh_height;
			ok = TPageEditor_RecalcBlockHangs(self, in_pix, &hang_arg);
		} else {
			ok = TPageEditor_SetBlockOverhangHeight(self, in_pix, temp_oh_height, &hang_arg);
		}
	}
	return ok;
}

slim_bool
TPageEditor_IsEmptyMarkerParagraph(TPageEditor *self, slim_pix in_para_pix)
{
	slim_pix pix;
	TEditorItem *item;
	slim_bool is_outside;

	if (self->fClass->fFlag & SLIM_EDITOR_FLAG_DISABLE_SMARTLISTITEMMARGIN)
		return slim_false;
	pix = TPageEditor_FirstChild(self, in_para_pix);
	if (pix == slim_pix_nil)
		return slim_false;
	if (pix != TPageEditor_LastChild(self, in_para_pix))
		return slim_false;
	if (TPageEditor_ItemTypeID(self, pix) != SLIM_EDITOR_TYPEID_MARKER)
		return slim_false;
	item = TPageEditor_LocateItem(self, pix);
	is_outside = !(item->uMarker.fMarkerFlag & SLIM_EDITOR_MARKER_INSIDE);
	TPageEditor_UnlocateItem(self, pix);
	return is_outside;
}

slim_bool
TPageEditor_IsEmptyParagraph(TPageEditor *self, slim_pix in_para_pix)
{
	TEditorItem *item;
	slim_bool is_empty;

	item = TPageEditor_LocateItem(self, in_para_pix);
	if (item->uParagraph.fLineList)
		is_empty = (TPageEditor_FirstChild(self, item->uParagraph.fLineList) == slim_pix_nil);
	else
		is_empty = slim_true;
	TPageEditor_UnlocateItem(self, in_para_pix);
	return is_empty;
}

static slim_bool
TPageEditor_HasBlockHangHeight(TPageEditor *self, TEditorItem_Block *in_block)
{
	TEditorBlockInfoEx *block_info;
	slim_int hang;

	if (in_block->fInfoEx == slim_pix_nil)
		return slim_false;
	block_info = TPageEditor_LocateItem(self, in_block->fInfoEx);
	hang = block_info->fOverhangHeight + block_info->fUnderhangHeight;
	TPageEditor_UnlocateItem(self, in_block->fInfoEx);
	return (hang > 0);
}

static slim_pix
TPageEditor_GetCollapseMarginMoveTarget(TPageEditor *self, slim_pix in_pix, slim_pix in_wall_pix, slim_int in_depth, slim_int *out_distance)
{
	slim_int depth;
	slim_pix target_pix = slim_pix_nil;
	slim_pix ancestor, wall_ancestor;
	
	depth = in_depth;
	*out_distance = 0;
	
	ancestor = in_pix;
	wall_ancestor = in_wall_pix;
	
	if (depth > 0){
		while (depth-- > 0)
			wall_ancestor = TPageEditor_ParentItem(self, wall_ancestor);
	}else{
		while (depth++ < 0){
			target_pix = ancestor;
			(*out_distance) ++;
			ancestor = TPageEditor_ParentItem(self, ancestor);
		}
	}
	while (ancestor != wall_ancestor){
		target_pix = ancestor;
		wall_ancestor = TPageEditor_ParentItem(self, wall_ancestor);
		ancestor = TPageEditor_ParentItem(self, ancestor);
		(*out_distance) ++;
	}
	SLIM_ASSERT(target_pix);
	(*out_distance) --;	/* current out_distance is to ancestor from in_pix. so decrement it here */

	return target_pix;
}

slim_bool
TPageEditor_CollapseMargin(TPageEditor *self, slim_pix in_pix, slim_int in_dir)
{
	TTreeTraverse trav;
	slim_pix pix, fb_pix, last_pix3;
	slim_int dir, br, y, depth, dy, uhh, ohh, top, bottom;
	slim_int max_plus_explicit, min_minus_explicit, max_plus_implicit;
	TEditorItem *item;
	TEditorStyle_BlockEx *style_ex;
	TEditorItem_Block *block;
	TEditorBlockInfoEx *block_info_ex;
	slim_bool skip_fb, ok = slim_true;
	slim_bool rebuild_floatband = slim_false;
	slim_int cleared_y, max_cleared_y = -1;
	slim_pix pix2 = slim_pix_nil, found_float = slim_pix_nil, found_cleared = slim_pix_nil;
	slim_int found_float_depth = 0, found_cleared_depth = 0;
	slim_int distance = 0, float_distance = 0, distance2 = 0;

	SLIM_INT_UNINITIALIZE(y);

	br = 0;
	max_plus_explicit = min_minus_explicit = max_plus_implicit = 0;	/* assume implicit margin is not negative */
	item = TPageEditor_LocateItem(self, in_pix);
	if (item->uObject.fType->fID != SLIM_EDITOR_TYPEID_PARAGRAPH){
		SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
		if (in_dir == SLIM_UP){
			if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_IMPLICIT_MARGIN_TOP) {
				if (max_plus_implicit < item->uBlock.fStyle.fMargin[SLIM_STYLE_TOP])
					max_plus_implicit = item->uBlock.fStyle.fMargin[SLIM_STYLE_TOP];
				SLIM_ASSERT(item->uBlock.fStyle.fMargin[SLIM_STYLE_TOP] >= 0);
			} else {
				if (max_plus_explicit < item->uBlock.fStyle.fMargin[SLIM_STYLE_TOP])
					max_plus_explicit = item->uBlock.fStyle.fMargin[SLIM_STYLE_TOP];
				else if (min_minus_explicit > item->uBlock.fStyle.fMargin[SLIM_STYLE_TOP])
					min_minus_explicit = item->uBlock.fStyle.fMargin[SLIM_STYLE_TOP];
			}
			if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_CLEARED) {
				TEditorStyle_BlockEx *style_ex;
				style_ex = TPageEditor_LocateBlockStyleEx(self, in_pix);
				cleared_y = TPageEditor_CalcClearedPosition(self, TPageEditor_AncestorFloatBase(self, in_pix), in_pix, style_ex->fClear);
				if (max_cleared_y < cleared_y) {
					max_cleared_y = cleared_y;
				}
				TPageEditor_UnlocateBlockStyleEx(self, in_pix);
				if (found_cleared == slim_pix_nil) {
					found_cleared = in_pix;
					found_cleared_depth = 0;
				}
			}
		}
	}
	TPageEditor_UnlocateItem(self, in_pix);
	/* find "solid wall" which prevents margin collapse while collect minimum and maximum value of margin */
	depth = 0;
	TPageEditorTraverse_Initialize(&trav, in_pix, in_dir);
	depth += TPageEditorTraverse_Prev(&trav, &self->fTree.fBase, &pix, &dir);	/* skip in_pix itself */
	skip_fb = slim_false;
	for (;;) {
		depth += TPageEditorTraverse_Prev(&trav, &self->fTree.fBase, &pix, &dir);
		item = TPageEditor_LocateItem(self, pix);
		if (dir == SLIM_DOWN){
			switch (item->uObject.fType->fID){
			case SLIM_EDITOR_TYPEID_BLOCK:
				if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_IMPLICIT_MARGIN_BOTTOM) {
					if (max_plus_implicit < item->uBlock.fStyle.fMargin[SLIM_STYLE_BOTTOM])
						max_plus_implicit = item->uBlock.fStyle.fMargin[SLIM_STYLE_BOTTOM];
					SLIM_ASSERT(item->uBlock.fStyle.fMargin[SLIM_STYLE_BOTTOM] >= 0);
				} else {
					if (max_plus_explicit < item->uBlock.fStyle.fMargin[SLIM_STYLE_BOTTOM])
						max_plus_explicit = item->uBlock.fStyle.fMargin[SLIM_STYLE_BOTTOM];
					else if (min_minus_explicit > item->uBlock.fStyle.fMargin[SLIM_STYLE_BOTTOM])
						min_minus_explicit = item->uBlock.fStyle.fMargin[SLIM_STYLE_BOTTOM];
				}
				style_ex = TPageEditor_LocateBlockStyleEx(self, pix);
				if (style_ex->fBorderWidth[SLIM_STYLE_BOTTOM] != 0 || style_ex->fPadding[SLIM_STYLE_BOTTOM] != 0 ||
					((item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_CONSTRAINED_HEIGHT) &&
					 (style_ex->fHeight != 0 || TPageEditor_HasBlockHangHeight(self, &item->uBlock)))) {
					y = item->uBlock.fRect.fY + item->uBlock.fRect.fHeight;
					TPageEditor_TransCoordToFloatBase(self, TPageEditor_ParentItem(self, pix), slim_nil, &y);
					br = 3;
				}
				TPageEditor_UnlocateBlockStyleEx(self, pix);
				break;
			case SLIM_EDITOR_TYPEID_PARAGRAPH:
				if (TPageEditor_IsEmptyParagraph(self, pix))
					break;
				if (TPageEditor_IsEmptyMarkerParagraph(self, pix) && (TPageEditor_NextItem(self, pix) != slim_pix_nil)) {
					SLIM_ASSERT(TPageEditor_PrevItem(self, pix) == slim_pix_nil || TPageEditor_ItemTypeID(self, TPageEditor_PrevItem(self, pix)) == SLIM_EDITOR_TYPEID_DELAYEDFORMATMARK);
					y = item->uParagraph.fRect.fY - (SLIM_MAX(max_plus_explicit, max_plus_implicit) + min_minus_explicit);
				} else {
					y = item->uParagraph.fRect.fY + item->uParagraph.fRect.fHeight;
				}
				TPageEditor_TransCoordToFloatBase(self, TPageEditor_ParentItem(self, pix), slim_nil, &y);
				br = 2;
				break;
			case SLIM_EDITOR_TYPEID_TABLE:
				pix2 = TPageEditor_ParentItem(self, pix);
				block = TPageEditor_LocateItem(self, pix2);
				y = block->fRect.fY + block->fRect.fHeight;
				TPageEditor_TransCoordToFloatBase(self, TPageEditor_ParentItem(self, pix2), slim_nil, &y);
				TPageEditor_UnlocateItem(self, pix2);
				br = 5;
				break;
			case SLIM_EDITOR_TYPEID_MARQUEE:
			case SLIM_EDITOR_TYPEID_SCROLL:
				pix2 = TPageEditor_ParentItem(self, pix);
				block = TPageEditor_LocateItem(self, pix2);
				style_ex = TPageEditor_LocateBlockStyleEx(self, pix2);
				y = block->fRect.fY + block->fRect.fHeight - style_ex->fBorderWidth[SLIM_STYLE_BOTTOM]
					- style_ex->fPadding[SLIM_STYLE_BOTTOM];
				TPageEditor_UnlocateBlockStyleEx(self, pix2);
				TPageEditor_TransCoordToFloatBase(self, TPageEditor_ParentItem(self, pix2), slim_nil, &y);
				TPageEditor_UnlocateItem(self, pix2);
				br = 6;
				break;
			case SLIM_EDITOR_TYPEID_FLOATBASE:
				SLIM_ASSERT(!SLIM_EDITOR_FLOATBASE_ISNORMALFLOW(&item->uFloatBase));
				if (SLIM_EDITOR_FLOATBASE_ISFLOATING(&item->uFloatBase)) {
					rebuild_floatband = slim_true;
					if (found_float == slim_pix_nil && max_cleared_y != -1) {
						found_float = pix;
						found_float_depth = depth;
					}
				}
				skip_fb = slim_true;
				break;
			default:
				break;
			}
		}else{
			switch (item->uObject.fType->fID){
			case SLIM_EDITOR_TYPEID_BLOCK:
				style_ex = TPageEditor_LocateBlockStyleEx(self, pix);
				if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_CLEARED) {
					if (found_cleared == slim_pix_nil) {
						found_cleared = pix;
						found_cleared_depth = depth;
					}
					cleared_y = TPageEditor_CalcClearedPosition(self, TPageEditor_AncestorFloatBase(self, pix), pix, style_ex->fClear);
					if (max_cleared_y < cleared_y) {
						max_cleared_y = cleared_y;
					}
				}
				if ((item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_FLOATBASE_CHILD)
					|| style_ex->fBorderWidth[SLIM_STYLE_TOP] != 0
					|| style_ex->fPadding[SLIM_STYLE_TOP] != 0
					) {
					y = item->uBlock.fRect.fY + style_ex->fBorderWidth[SLIM_STYLE_TOP] +
						style_ex->fPadding[SLIM_STYLE_TOP];
					TPageEditor_TransCoordToFloatBase(self, TPageEditor_ParentItem(self, pix), slim_nil, &y);

					if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_FLOATBASE_CHILD)
						br = 1;
					else
						br = 4;
				} else {
					if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_IMPLICIT_MARGIN_TOP) {
						if (max_plus_implicit < item->uBlock.fStyle.fMargin[SLIM_STYLE_TOP])
							max_plus_implicit = item->uBlock.fStyle.fMargin[SLIM_STYLE_TOP];
						SLIM_ASSERT(item->uBlock.fStyle.fMargin[SLIM_STYLE_TOP] >= 0);
					} else {
						if (max_plus_explicit < item->uBlock.fStyle.fMargin[SLIM_STYLE_TOP])
							max_plus_explicit = item->uBlock.fStyle.fMargin[SLIM_STYLE_TOP];
						else if (min_minus_explicit > item->uBlock.fStyle.fMargin[SLIM_STYLE_TOP])
							min_minus_explicit = item->uBlock.fStyle.fMargin[SLIM_STYLE_TOP];
					}
				}
				TPageEditor_UnlocateBlockStyleEx(self, pix);
				break;
			case SLIM_EDITOR_TYPEID_FLOATBASE:
				y = 0;
				br = 1;
				break;
			default:
				break;
			}
		}
		TPageEditor_UnlocateItem(self, pix);
		if (br)
			break;
		if (skip_fb){
			TTreeTraverse_SkipDescendants(&trav);
			depth += TPageEditorTraverse_Prev(&trav, &self->fTree.fBase, &pix, &dir);	/* skip (fb_pix, SLIM_UP) */
			skip_fb = slim_false;
		}
	}

	if (in_dir == SLIM_UP){
		/* determine pivot box (=> pix3) of margin collapse */
		last_pix3 = TPageEditor_GetCollapseMarginMoveTarget(self, in_pix, pix, depth, &distance);
		if (found_float != slim_pix_nil) {
			pix2 = TPageEditor_GetCollapseMarginMoveTarget(self, in_pix, found_float, found_float_depth, &float_distance);
			SLIM_ASSERT(pix2);
			if (distance > float_distance) {
				last_pix3 = pix2;
				distance = float_distance;
			}
		}
		/* Ugh!: if the target is ancestor of cleared block, don't move the target and change target. */
		if (found_cleared != slim_pix_nil) {
			pix2 = slim_pix_nil;
			pix = in_pix;
			while (pix) {	/* similar with TPageEditor_IsAncestorOf() */
				if (pix == found_cleared) {
					pix2 = pix;
					break;
				}
				pix = TPageEditor_ParentItem(self, pix);
				distance2 ++;
			}
			if (pix2 == slim_pix_nil) {
				distance2 = 0;
				pix2 = TPageEditor_GetCollapseMarginMoveTarget(self, in_pix, found_cleared, found_cleared_depth, &distance2);
				SLIM_ASSERT(pix2);
			}
			if (pix2 != slim_pix_nil) {
				if (distance > distance2) {
					last_pix3 = pix2;
				}
			}
		}
		item = TPageEditor_LockItem(self, last_pix3);
		/* if margin collapse is occured at the edge of float base, do nothing */
		/* Ugh!: This behavior is incompatible with CSS. Should check if margins are specified as 'auto' */
		if (br == 1)
			y += max_plus_explicit + min_minus_explicit;
		else
			y += SLIM_MAX(max_plus_explicit, max_plus_implicit) + min_minus_explicit;
		if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_PARAGRAPH){
			dy = item->uParagraph.fRect.fY;
			fb_pix = TPageEditor_TransCoordToFloatBase(self, TPageEditor_ParentItem(self, last_pix3), slim_nil, &dy);
			if (max_cleared_y != -1 && y < max_cleared_y) {
				y = max_cleared_y;
			}
			dy = y - dy;
			item->uParagraph.fRect.fY += dy;
			if (rebuild_floatband && dy != 0) {
				ok = TPageEditor_RebuildFloatBandX(self, fb_pix, in_pix, last_pix3, dy);
			}
		}else{
			/* Ugh!: NF don't support all behaviour of negative clearance, So this is needed. */
			if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_CLEARED && in_pix != last_pix3) {
				ok = slim_true;
			} else {
				SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
				dy = item->uBlock.fRect.fY;
				fb_pix = TPageEditor_TransCoordToFloatBase(self, TPageEditor_ParentItem(self, last_pix3), slim_nil, &dy);
				if (max_cleared_y != -1 && y < max_cleared_y) {
					y = max_cleared_y;
				}
				dy = y - dy;
				item->uBlock.fRect.fY += dy;
				if (item->uBlock.fInfoEx != slim_pix_nil) {
					block_info_ex = TPageEditor_LocateItem(self, item->uBlock.fInfoEx);
					uhh = block_info_ex->fUnderhangHeight;
					ohh = block_info_ex->fOverhangHeight;
					TPageEditor_UnlocateItem(self, item->uBlock.fInfoEx);
				} else {
					uhh = ohh = 0;
				}
				top = item->uBlock.fRect.fY - uhh;
				bottom = item->uBlock.fRect.fY + item->uBlock.fRect.fHeight + ohh;
				if (rebuild_floatband && dy != 0 && last_pix3 != in_pix) {
					ok = TPageEditor_RebuildFloatBandX(self, fb_pix, in_pix, last_pix3, dy);
				}
				ok = ok && TPageEditor_PropagateExpand(self, last_pix3, dy, 0, -1, 0, top, bottom);
			}
		}
		TPageEditor_UnlockItem(self, last_pix3);
	}else{
		item = TPageEditor_LocateItem(self, in_pix);
		style_ex = TPageEditor_LocateBlockStyleEx(self, in_pix);
		SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
		/* if margin collapse is occured at the edge of float base, do nothing */
		/* Ugh!: This behavior is incompatible with CSS. Should check if margins are specified as 'auto' */
		if (item->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_FLOATBASE_CHILD)
			y += max_plus_explicit + min_minus_explicit;
		else
			y += SLIM_MAX(max_plus_explicit, max_plus_implicit) + min_minus_explicit;
		dy = item->uBlock.fRect.fY + style_ex->fBorderWidth[SLIM_STYLE_TOP] + style_ex->fPadding[SLIM_STYLE_TOP];
		TPageEditor_TransCoordToFloatBase(self, TPageEditor_ParentItem(self, in_pix), slim_nil, &dy);
		if (max_cleared_y != -1 && y < max_cleared_y) {
			y = max_cleared_y;
		}
		if (y < dy)
			y = dy;
		dy = y - (dy + item->uBlock.fRect.fHeight
			- style_ex->fBorderWidth[SLIM_STYLE_TOP] - style_ex->fPadding[SLIM_STYLE_TOP]
			- style_ex->fBorderWidth[SLIM_STYLE_BOTTOM] - style_ex->fPadding[SLIM_STYLE_BOTTOM]);
		item->uBlock.fRect.fHeight += dy;
		TPageEditor_UnlocateBlockStyleEx(self, in_pix);
		TPageEditor_UnlocateItem(self, in_pix);
		if (dy != 0) {
			ok = TPageEditor_ExpandBlockOverhangHeight(self, in_pix, -dy);
		}
		ok = ok && TPageEditor_PropagateExpand(self, in_pix, dy, 0, -1, 0, 0, -1);
	}
	return ok;
}

void
TPageEditor_DetermineRootBlockPosition(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_Block *block;
	TEditorStyle_BlockEx *style_ex;
	slim_int h;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	block = TPageEditor_LocateItem(self, in_pix);
	style_ex = TPageEditor_LocateBlockStyleEx(self, in_pix);
	block->fRect.fX = block->fStyle.fMargin[SLIM_STYLE_LEFT];
	block->fRect.fWidth = style_ex->fBorderWidth[SLIM_STYLE_LEFT] + style_ex->fPadding[SLIM_STYLE_LEFT] +
		style_ex->fPadding[SLIM_STYLE_RIGHT] + style_ex->fBorderWidth[SLIM_STYLE_RIGHT];
	if (block->fStyle.fWidth >= 0)
		block->fRect.fWidth += block->fStyle.fWidth;
	block->fRect.fY = block->fStyle.fMargin[SLIM_STYLE_TOP];
	block->fRect.fHeight = style_ex->fBorderWidth[SLIM_STYLE_TOP] + style_ex->fPadding[SLIM_STYLE_TOP] +
		style_ex->fPadding[SLIM_STYLE_BOTTOM] + style_ex->fBorderWidth[SLIM_STYLE_BOTTOM];
	if (block->fBlockType == SLIM_EDITOR_BOX_ROOT) {
		block->fBlockFlag &= ~SLIM_EDITOR_BLOCK_CONSTRAINED_HEIGHT;
	} else if (style_ex->fHeight >= 0) {
		h = SLIM_MIN(style_ex->fHeight, style_ex->fMaxHeight);
		h = SLIM_MAX(h, style_ex->fMinHeight);
		block->fRect.fHeight += h;
		block->fBlockFlag |= SLIM_EDITOR_BLOCK_CONSTRAINED_HEIGHT;
	} else if (style_ex->fMinHeight > 0) {
		block->fRect.fHeight += style_ex->fMinHeight;
		block->fBlockFlag |= SLIM_EDITOR_BLOCK_CONSTRAINED_HEIGHT;
	} else {
		block->fBlockFlag &= ~SLIM_EDITOR_BLOCK_CONSTRAINED_HEIGHT;
	}
	TPageEditor_UnlocateBlockStyleEx(self, in_pix);
	TPageEditor_UnlocateItem(self, in_pix);
}

slim_bool
TPageEditor_CalcBlockYPosition(TPageEditor *self, slim_pix in_pix, TEditorItem_Block *in_block, slim_int in_clear, 
	slim_pix in_parent_pix, TEditorStyle_BlockEx *in_parent_style_ex, slim_int *out_y)
{
	slim_pix prev_pix, fb_pix;
	slim_int y, dy, fb_y, prev_type;
	TEditorItem_Block *prev_block;
	TEditorItem_Paragraph *prev_para;
	slim_bool cleared;

	y = in_parent_style_ex->fBorderWidth[SLIM_STYLE_TOP] + in_parent_style_ex->fPadding[SLIM_STYLE_TOP];
	prev_pix = TPageEditor_PrevItem(self, in_pix);
	prev_type = SLIM_EDITOR_TYPEID_NONE;
	while (prev_pix){
		prev_type = TPageEditor_ItemTypeID(self, prev_pix);
		if (prev_type != SLIM_EDITOR_TYPEID_FLOATBASE)
			break;
		prev_pix = TPageEditor_PrevItem(self, prev_pix);
	}
	if (prev_pix == slim_pix_nil) {
		prev_type = SLIM_EDITOR_TYPEID_NONE;
	}
	switch (prev_type){
	case SLIM_EDITOR_TYPEID_NONE:
	case SLIM_EDITOR_TYPEID_DELAYEDFORMATMARK:
		dy = 0;
		break;
	case SLIM_EDITOR_TYPEID_PARAGRAPH:
		prev_para = TPageEditor_LocateItem(self, prev_pix);
		dy = prev_para->fRect.fY + prev_para->fRect.fHeight;
		TPageEditor_UnlocateItem(self, prev_pix);
		break;
	default:
		SLIM_ASSERT(prev_type == SLIM_EDITOR_TYPEID_BLOCK);
		prev_block = TPageEditor_LocateItem(self, prev_pix);
		dy = prev_block->fRect.fY + prev_block->fRect.fHeight;
		TPageEditor_UnlocateItem(self, prev_pix);
		break;
	}
	cleared = slim_false;
	y += dy;
	if (in_clear != SLIM_STYLE_ENUM_NONE){
		fb_y = y;
		fb_pix = TPageEditor_TransCoordToFloatBase(self, in_parent_pix, slim_nil, &fb_y);
		dy = TPageEditor_AdjustFloat(self, fb_pix, fb_y, in_clear);
		if (dy != 0){
			cleared = slim_true;
			y += dy;
		}
	}
	*out_y = y;
	return cleared;
}

void
TPageEditor_DetermineSCellBlockPosition(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_Block *scell, *outer;
	TEditorItem_Scroll *scroll;
	TEditorStyle_BlockEx *scell_style_ex, *outer_style_ex;
	slim_pix scroll_pix, outer_pix;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	scroll_pix = TPageEditor_ParentItem(self, in_pix);
	scroll_pix = TPageEditor_ParentItem(self, scroll_pix);
	outer_pix = TPageEditor_ParentItem(self, scroll_pix);

	scell = TPageEditor_LocateItem(self, in_pix);
	scell_style_ex = TPageEditor_LocateBlockStyleEx(self, in_pix);
	scell->fRect.fX = scell->fStyle.fMargin[SLIM_STYLE_LEFT];
	scell->fRect.fWidth = scell_style_ex->fBorderWidth[SLIM_STYLE_LEFT] + scell_style_ex->fPadding[SLIM_STYLE_LEFT] +
		scell_style_ex->fPadding[SLIM_STYLE_RIGHT] + scell_style_ex->fBorderWidth[SLIM_STYLE_RIGHT];
	if (scell->fStyle.fWidth >= 0)
		scell->fRect.fWidth += scell->fStyle.fWidth;
	scell->fRect.fY = scell->fStyle.fMargin[SLIM_STYLE_TOP];
	scell->fRect.fHeight = scell_style_ex->fBorderWidth[SLIM_STYLE_TOP] + scell_style_ex->fPadding[SLIM_STYLE_TOP] +
		scell_style_ex->fPadding[SLIM_STYLE_BOTTOM] + scell_style_ex->fBorderWidth[SLIM_STYLE_BOTTOM];
	scell->fBlockFlag &= ~SLIM_EDITOR_BLOCK_CONSTRAINED_HEIGHT;
	TPageEditor_UnlocateBlockStyleEx(self, in_pix);
	TPageEditor_UnlocateItem(self, in_pix);

	scroll = TPageEditor_LocateItem(self, scroll_pix);
	outer = TPageEditor_LocateItem(self, outer_pix);
	outer_style_ex = TPageEditor_LocateBlockStyleEx(self, outer_pix);
	TRect_SetXYWH(&scroll->fClientRect,
		outer_style_ex->fBorderWidth[SLIM_STYLE_LEFT], /* Ugh!: + TPageEditor_OverflowVScrollBarWidth(self) (for RtL) */
		outer_style_ex->fBorderWidth[SLIM_STYLE_TOP],
		outer->fRect.fWidth - outer_style_ex->fBorderWidth[SLIM_STYLE_LEFT] - outer_style_ex->fBorderWidth[SLIM_STYLE_RIGHT],
		outer->fRect.fHeight - outer_style_ex->fBorderWidth[SLIM_STYLE_TOP] - outer_style_ex->fBorderWidth[SLIM_STYLE_BOTTOM]);
	if (scroll->fScrollFlag & SLIM_EDITOR_SCROLL_VSCROLLBAR) {
		scroll->fClientRect.fWidth -= TPageEditor_OverflowVScrollBarWidth(self);
	}
	if (scroll->fScrollFlag & SLIM_EDITOR_SCROLL_HSCROLLBAR) {
		scroll->fClientRect.fHeight -= TPageEditor_OverflowHScrollBarHeight(self);
	}
	if (scroll->fClientRect.fWidth < 0)
		scroll->fClientRect.fWidth = 0;
	if (scroll->fClientRect.fHeight < 0)
		scroll->fClientRect.fHeight = 0;
	TPageEditor_UnlocateBlockStyleEx(self, outer_pix);
	TPageEditor_UnlocateItem(self, outer_pix);
	TPageEditor_UnlocateItem(self, scroll_pix);
}

slim_bool
TPageEditor_DetermineBlockPosition(TPageEditor *self, slim_pix in_pix)
{
	slim_pix parent_pix;
	TEditorItem_Block *block;
	TEditorStyle_BlockEx *style_ex, *parent_style_ex;
	TEditorBlockInfoEx *block_info_ex;
	slim_bool collapse_margin, ok = slim_true;
	slim_int old_height, h, uhw, ohw, uhh, ohh;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	parent_pix = TPageEditor_AncestorBlock(self, in_pix); 
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, parent_pix) == SLIM_EDITOR_TYPEID_BLOCK);

	block = TPageEditor_LockItem(self, in_pix);
	style_ex = TPageEditor_LockBlockStyleEx(self, in_pix);
	parent_style_ex = TPageEditor_LockBlockStyleEx(self, parent_pix);

	block->fRect.fX = parent_style_ex->fBorderWidth[SLIM_STYLE_LEFT] + parent_style_ex->fPadding[SLIM_STYLE_LEFT] +
		block->fStyle.fMargin[SLIM_STYLE_LEFT];
	block->fRect.fWidth = style_ex->fBorderWidth[SLIM_STYLE_LEFT] + style_ex->fPadding[SLIM_STYLE_LEFT] +
		style_ex->fPadding[SLIM_STYLE_RIGHT] + style_ex->fBorderWidth[SLIM_STYLE_RIGHT];
	if (block->fStyle.fWidth >= 0)
		block->fRect.fWidth += block->fStyle.fWidth;
	collapse_margin = (style_ex->fBorderWidth[SLIM_STYLE_TOP] + style_ex->fPadding[SLIM_STYLE_TOP] != 0)
			|| style_ex->fHeight >= 0 || style_ex->fMinHeight > 0
			|| (block->fBlockType == SLIM_EDITOR_BOX_MARQUEE) || (block->fBlockType == SLIM_EDITOR_BOX_SCROLL);
	old_height = block->fRect.fHeight;
	block->fRect.fHeight = style_ex->fBorderWidth[SLIM_STYLE_TOP] + style_ex->fPadding[SLIM_STYLE_TOP] +
		style_ex->fPadding[SLIM_STYLE_BOTTOM] + style_ex->fBorderWidth[SLIM_STYLE_BOTTOM];
	if (style_ex->fHeight >= 0) {
		h = SLIM_MIN(style_ex->fHeight, style_ex->fMaxHeight);
		h = SLIM_MAX(h, style_ex->fMinHeight);
		block->fRect.fHeight += h;
		block->fBlockFlag |= SLIM_EDITOR_BLOCK_CONSTRAINED_HEIGHT;
	} else if (style_ex->fMinHeight > 0) {
		block->fRect.fHeight += style_ex->fMinHeight;
		block->fBlockFlag |= SLIM_EDITOR_BLOCK_CONSTRAINED_HEIGHT;
	} else {
		block->fBlockFlag &= ~SLIM_EDITOR_BLOCK_CONSTRAINED_HEIGHT;
	}
	if ((self->fEditorFlag & SLIM_EDITOR_MEASURING_TABLE) && old_height > block->fRect.fHeight)
		block->fBlockFlag |= SLIM_EDITOR_BLOCK_DRAWDESCENDANTS;

	if (block->fInfoEx != slim_pix_nil) {
		block_info_ex = TPageEditor_LocateItem(self, block->fInfoEx);
		uhw = block_info_ex->fUnderhangWidth;
		ohw = block_info_ex->fOverhangWidth;
		uhh = block_info_ex->fUnderhangHeight;
		ohh = block_info_ex->fOverhangHeight;
		TPageEditor_UnlocateItem(self, block->fInfoEx);
	} else {
		uhw = ohw = uhh = ohh = 0;
	}
	if (TPageEditor_CalcBlockYPosition(self, in_pix, block, style_ex->fClear, parent_pix, parent_style_ex, &block->fRect.fY)) {
		block->fBlockFlag |= SLIM_EDITOR_BLOCK_CLEARED;
		/* Clearing the floats causes recalculation of ancestors' height */
		ok = TPageEditor_PropagateExpand(self, in_pix, 1, block->fRect.fX - uhw,
				block->fRect.fX + block->fRect.fWidth + ohw, block->fStyle.fMargin[SLIM_STYLE_RIGHT],
				block->fRect.fY - uhh, block->fRect.fY + block->fRect.fHeight + ohh);
			/* Ugh!: The value of the argument in_dv is temporarily set to 1.                 */
			/*       Currently the value itself is not used in TPageEditor_PropagateExpand(). */
			/*       You should change the type of in_dv to slim_bool...                      */
	} else {
		block->fBlockFlag &= ~SLIM_EDITOR_BLOCK_CLEARED;
		ok = TPageEditor_PropagateExpand(self, in_pix, block->fRect.fHeight, block->fRect.fX - uhw,
				block->fRect.fX + block->fRect.fWidth + ohw, block->fStyle.fMargin[SLIM_STYLE_RIGHT],
				block->fRect.fY - uhh, block->fRect.fY + block->fRect.fHeight + ohh);
	}

	TPageEditor_UnlockBlockStyleEx(self, parent_pix);
	TPageEditor_UnlockBlockStyleEx(self, in_pix);
	TPageEditor_UnlockItem(self, in_pix);
	if (ok)
		if (collapse_margin)
			ok = TPageEditor_CollapseMargin(self, in_pix, SLIM_UP);
	return ok;
}

slim_bool
TPageEditor_DetermineParagraphPosition(TPageEditor *self, slim_pix in_pix)
{
	slim_pix prev_pix, block_pix;
	TEditorItem_Paragraph *para;
	TEditorItem_Block *block, *prev_block;
	TEditorStyle_BlockEx *style_ex;
	
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_PARAGRAPH);
	block_pix = TPageEditor_ParentItem(self, in_pix);
	para = TPageEditor_LocateItem(self, in_pix);
	block = TPageEditor_LocateItem(self, block_pix);
	style_ex = TPageEditor_LocateBlockStyleEx(self, block_pix);
	para->fRect.fX = style_ex->fBorderWidth[SLIM_STYLE_LEFT] + style_ex->fPadding[SLIM_STYLE_LEFT];
	if (block->fBlockFlag & SLIM_EDITOR_BLOCK_AUTOWIDTH){
		para->fRect.fWidth = -1;
	}else{
		para->fRect.fWidth = block->fRect.fWidth - para->fRect.fX - style_ex->fBorderWidth[SLIM_STYLE_RIGHT] -
			style_ex->fPadding[SLIM_STYLE_RIGHT];
	}
	prev_pix = TPageEditor_PrevItem(self, in_pix);
	while (prev_pix){
		if (TPageEditor_ItemTypeID(self, prev_pix) != SLIM_EDITOR_TYPEID_FLOATBASE &&
			TPageEditor_ItemTypeID(self, prev_pix) != SLIM_EDITOR_TYPEID_DELAYEDFORMATMARK)
			break;
		prev_pix = TPageEditor_PrevItem(self, prev_pix);
	}
	if (prev_pix == slim_pix_nil){
		para->fRect.fY = style_ex->fBorderWidth[SLIM_STYLE_TOP] + style_ex->fPadding[SLIM_STYLE_TOP];
	}else{
		SLIM_ASSERT(TPageEditor_ItemTypeID(self, prev_pix) == SLIM_EDITOR_TYPEID_BLOCK);
		prev_block = TPageEditor_LocateItem(self, prev_pix);
		para->fRect.fY = prev_block->fRect.fY + prev_block->fRect.fHeight;
		TPageEditor_UnlocateItem(self, prev_pix);
	}
	para->fRect.fHeight = 0;
	TPageEditor_UnlocateBlockStyleEx(self, block_pix);
	TPageEditor_UnlocateItem(self, block_pix);
	TPageEditor_UnlocateItem(self, in_pix);
	return TPageEditor_CollapseMargin(self, in_pix, SLIM_UP);
}

void
TPageEditor_DetermineInlineReplacedPosition(TPageEditor *self, slim_pix in_pix)
{
	slim_pix inline_pix;
	TEditorItem_Replaced *replaced;
	TEditorStyle_InlineEx *style_ex;

	replaced = TPageEditor_LocateItem(self, in_pix);
	inline_pix = replaced->fInline;
	style_ex = TPageEditor_LocateInlineStyleEx(self, inline_pix);
	replaced->fInnerRect.fX =
		style_ex->fMargin[SLIM_STYLE_LEFT] +
		style_ex->fBorderWidth[SLIM_STYLE_LEFT] +
		style_ex->fPadding[SLIM_STYLE_LEFT];
	replaced->fInnerRect.fY =
		style_ex->fMargin[SLIM_STYLE_TOP] +
		style_ex->fBorderWidth[SLIM_STYLE_TOP] +
		style_ex->fPadding[SLIM_STYLE_TOP];
	if (style_ex->fWidth == -1)
		replaced->fInnerRect.fWidth = 0;	/* Ugh!: take account of ALT string */
	else
		replaced->fInnerRect.fWidth = style_ex->fWidth;
	if (style_ex->fHeight == -1)
		replaced->fInnerRect.fHeight = 0;	/* Ugh!: take account of ALT string */
	else
		replaced->fInnerRect.fHeight = style_ex->fHeight;
	replaced->fRect.fWidth =
		replaced->fInnerRect.fX + replaced->fInnerRect.fWidth +
		style_ex->fPadding[SLIM_STYLE_RIGHT] +
		style_ex->fBorderWidth[SLIM_STYLE_RIGHT] +
		style_ex->fMargin[SLIM_STYLE_RIGHT];
	replaced->fRect.fHeight =
		replaced->fInnerRect.fY + replaced->fInnerRect.fHeight +
		style_ex->fPadding[SLIM_STYLE_BOTTOM] +
		style_ex->fBorderWidth[SLIM_STYLE_BOTTOM] +
		style_ex->fMargin[SLIM_STYLE_BOTTOM];
	TPageEditor_UnlocateInlineStyleEx(self, inline_pix);
	TPageEditor_UnlocateItem(self, in_pix);
}

slim_bool
TPageEditor_DetermineTableBlockPosition(TPageEditor *self, slim_pix in_pix)
{
	slim_pix parent_pix, table_pix;
	TEditorItem_Block *block;
	TEditorStyle_BlockEx *style_ex, *parent_style_ex;
	TEditorItem_Table *table;
	slim_bool anonymous;
	slim_int leftedge, rightedge, available_width;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	parent_pix = TPageEditor_AncestorBlock(self, in_pix); 
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, parent_pix) == SLIM_EDITOR_TYPEID_BLOCK);

	block = TPageEditor_LocateItem(self, in_pix);
	style_ex = TPageEditor_LocateBlockStyleEx(self, in_pix);
	parent_style_ex = TPageEditor_LocateBlockStyleEx(self, parent_pix);

	block->fRect.fX = parent_style_ex->fBorderWidth[SLIM_STYLE_LEFT] + parent_style_ex->fPadding[SLIM_STYLE_LEFT]
		+ block->fStyle.fMargin[SLIM_STYLE_LEFT];

	if (TPageEditor_CalcBlockYPosition(self, in_pix, block, style_ex->fClear, parent_pix, parent_style_ex, &block->fRect.fY)) {
		block->fBlockFlag |= SLIM_EDITOR_BLOCK_CLEARED;
	} else {
		block->fBlockFlag &= ~SLIM_EDITOR_BLOCK_CLEARED;
	}
	anonymous = (block->fType->fVariantFlag & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS);
	TPageEditor_UnlocateItem(self, in_pix);
	TPageEditor_UnlocateBlockStyleEx(self, in_pix);
	TPageEditor_UnlocateBlockStyleEx(self, parent_pix);

	if (!TPageEditor_CollapseMargin(self, in_pix, SLIM_UP))
		return slim_false;

	if (anonymous) {
		/* see TPageEditor_ComputeTableDimension */
		block = TPageEditor_LocateItem(self, in_pix);
		TPageEditor_CalcAvailWidth(self, parent_pix, block->fRect.fY, &leftedge, &rightedge);
		available_width = rightedge - leftedge;
		table_pix = TPageEditor_LastChild(self, in_pix);
		table = TPageEditor_LocateItem(self, table_pix);
		block->fStyle.fWidth = available_width;
		table->fStyle.fWidth = available_width;
		table->fStyle.fWidthIsAuto = slim_true;
		TPageEditor_UnlocateItem(self, table_pix);
		TPageEditor_UnlocateItem(self, in_pix);
	}
	return slim_true;
}

void
TPageEditor_DetermineTablePosition(TPageEditor *self, slim_pix in_pix)
{
	slim_pix parent_pix, floatbase_pix, table_pix;
	TEditorItem_Block *block, *parent_block;
	TEditorItem_Table *table;
	TEditorStyle_BlockEx *parent_style_ex;
#if 0
	TEditorStyle_BlockEx *style_ex;
#endif
	slim_int parent_width, table_width, x, fb_x, fb_y, leftedge, rightedge, margin, bind_type;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	parent_pix = TPageEditor_ParentItem(self, in_pix);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, parent_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	floatbase_pix = TPageEditor_AncestorFloatBase(self, parent_pix);
	table_pix = TPageEditor_LastChild(self, in_pix);

	block = TPageEditor_LockItem(self, in_pix);
	parent_block = TPageEditor_LockItem(self, parent_pix);
	parent_style_ex = TPageEditor_LockBlockStyleEx(self, parent_pix);
	table = TPageEditor_LockItem(self, table_pix);

	x = parent_style_ex->fBorderWidth[SLIM_STYLE_LEFT] + parent_style_ex->fPadding[SLIM_STYLE_LEFT]
		+ block->fStyle.fMargin[SLIM_STYLE_LEFT];

	table_width = table->fBoundRectWidth;
	margin = block->fStyle.fMargin[SLIM_STYLE_LEFT] + block->fStyle.fMargin[SLIM_STYLE_RIGHT];
	if (block->fType->fVariantFlag & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS)
		bind_type = -1;
	else
		bind_type = TPageEditor_ElementBindType(self, block->fElement);
	if ((bind_type == SLIM_EDITOR_BIND_FLOATTABLE) || (bind_type == SLIM_EDITOR_BIND_INLINETABLE) ||
		(bind_type == SLIM_EDITOR_BIND_ABSOLUTETABLE)) {
		block->fRect.fX = x;
		block->fRect.fWidth = table_width;
		/* adjust a width of a floatbase's block */
		parent_block->fStyle.fWidth = table_width + margin;
		parent_block->fRect.fWidth = parent_block->fStyle.fWidth
			+ parent_style_ex->fBorderWidth[SLIM_STYLE_LEFT] + parent_style_ex->fPadding[SLIM_STYLE_LEFT]
			+ parent_style_ex->fPadding[SLIM_STYLE_RIGHT] + parent_style_ex->fBorderWidth[SLIM_STYLE_RIGHT];
	} else {
		parent_width = parent_block->fStyle.fWidth;
		fb_x = x;
		fb_y = block->fRect.fY;
		TPageEditor_TransCoordToFloatBase(self, parent_pix, &fb_x, &fb_y);
		TPageEditor_FloatEdge(self, floatbase_pix, fb_y, &leftedge, &rightedge);
		if (leftedge < fb_x)
			leftedge = fb_x;
		if (rightedge > fb_x + parent_width)
			rightedge = fb_x + parent_width;

		switch(table->fStyle.fTableAlign) {
		case SLIM_STYLE_ENUM_CENTER:
			if (table_width + margin < rightedge - leftedge)
				leftedge += (rightedge - leftedge - table_width - margin) / 2;
			break;
		case SLIM_STYLE_ENUM_RIGHT:
			if (table_width + margin < rightedge - leftedge)
				leftedge += (rightedge - leftedge - table_width - margin);
			break;
		}
		block->fRect.fX = leftedge - fb_x + x;
		block->fRect.fWidth = table_width;
	}

#if 0
	style_ex = TPageEditor_LockBlockStyleEx(self, in_pix);
	block->fRect.fHeight = style_ex->fBorderWidth[SLIM_STYLE_TOP] + style_ex->fPadding[SLIM_STYLE_TOP] +
		style_ex->fPadding[SLIM_STYLE_BOTTOM] + style_ex->fBorderWidth[SLIM_STYLE_BOTTOM];
	if (style_ex->fHeight >= 0)
		block->fRect.fHeight += style_ex->fHeight;

	/* TPageEditor_PropagateExpand return slim_false if memory error occurs. */
	/* Please modify the code to return slim_bool so that the following function */
	/* can handle the error: */
	/* - TPageEditor_FormatTable2 */
	/* - TPageEditor_FormatPartial */
	TPageEditor_PropagateExpand(self, in_pix, block->fRect.fHeight, 0, -1, 0, 0, -1);
	TPageEditor_UnlockBlockStyleEx(self, in_pix);
#endif

	TPageEditor_UnlockItem(self, table_pix);
	TPageEditor_UnlockBlockStyleEx(self, parent_pix);
	TPageEditor_UnlockItem(self, parent_pix);
	TPageEditor_UnlockItem(self, in_pix);
}

void
TPageEditor_DetermineTCaptionPosition(TPageEditor *self, slim_pix in_pix)
{
	TEditorItem_Block *block;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	block = TPageEditor_LocateItem(self, in_pix);

	block->fRect.fX = 0;
	block->fRect.fY = 0;
	block->fRect.fWidth = block->fStyle.fWidth;

	TPageEditor_UnlocateItem(self, in_pix);
}

void
TPageEditor_DetermineTCellPosition(TPageEditor *self, slim_pix in_pix)
{
	slim_pix floatbase_pix, tcell_pix;
	TEditorItem_TCell *tcell;
	TEditorItem_Block *block;

	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	floatbase_pix = TPageEditor_ParentItem(self, in_pix);
	tcell_pix = TPageEditor_ParentItem(self, floatbase_pix);

	tcell = TPageEditor_LocateItem(self, tcell_pix);
	block = TPageEditor_LocateItem(self, in_pix);

	block->fRect.fX = 0;
	block->fRect.fY = 0;
	if (block->fType->fVariantFlag & SLIM_EDITOR_COMMONVARIANT_ANONYMOUS) {
		block->fStyle.fWidth = tcell->fRect.fWidth;
	} else {
		/* block->fStyle.fWidth is set in TPageEditor_Compute2TCellStyle() */
	}
	block->fRect.fWidth = block->fStyle.fWidth;
	if (tcell->fCellFlag & SLIM_TCELL_FLAG_FORMATTED)
		block->fBlockFlag |= SLIM_EDITOR_BLOCK_DRAWDESCENDANTS;
	TPageEditor_UnlocateItem(self, in_pix);
	TPageEditor_UnlocateItem(self, tcell_pix);
}

void
TPageEditor_DetermineRootBlockStyle(TPageEditor *self, slim_pix in_root_block_pix)
{
	TEditorStyle_BlockDisplayEx *p_disp_style_ex;

	p_disp_style_ex = TPageEditor_LocateBlockDisplayStyleEx(self, in_root_block_pix);
	TPageLayout_SetCanvasStyle(self->fPageLayout, p_disp_style_ex->fBackgroundColor, p_disp_style_ex);
	TPageEditor_UnlocateBlockDisplayStyleEx(self, in_root_block_pix);
}

slim_bool
TPageEditor_PrepareElementRoot(TPageEditor *self, TElementStyle *in_root_style)
{
	return TPageEditor_AddElement(self, TPageEditor_Root(self), slim_pix_nil, in_root_style, slim_nil, slim_false, &self->fElementRoot);
}

slim_pix
TPageEditor_PrepareRoot(TPageEditor *self, TElementStyle *in_root_style)
{
	slim_pix ctx_pix, floatbase_pix, root_element_pix, root_block_pix, anon_inline_pix;
	TEditorItem_Context *ctx;
	TEditorItem_Block *root_block;
	TEditorItem_Inline *inline_item;
	TEditorItem_Element *root_element;

	if (!TPageEditor_PrepareElementRoot(self, in_root_style))
		return slim_pix_nil;
	if (self->fContextRoot == slim_pix_nil) {
		ctx_pix = TPageEditor_AddContext(self, slim_pix_nil,
				0, SLIM_EDITOR_CONTEXT_Z_NONE, SLIM_STYLE_OPACITY_OPAQUE, self->fElementRoot, slim_true);
		if (ctx_pix == slim_pix_nil)
			return slim_pix_nil;
		self->fContextRoot = ctx_pix;
		floatbase_pix = TPageEditor_AddFloatBase(self, ctx_pix,
			SLIM_EDITOR_FLOATBASE_ROOTDOC|SLIM_EDITOR_FLOATBASE_NORMALFLOW);
	} else {
		ctx = TPageEditor_LocateItem(self, self->fContextRoot);
		floatbase_pix = ctx->fFloatBase;
		TPageEditor_UnlocateItem(self, self->fContextRoot);
		SLIM_ASSERT(floatbase_pix);
	}

	if (floatbase_pix == slim_pix_nil)
		return slim_pix_nil;

	root_element_pix = self->fElementRoot;
	root_element = TPageEditor_LocateItem(self, root_element_pix);
	root_block_pix = root_element->fBox;
	TPageEditor_UnlocateItem(self, root_element_pix);
	/* avoid to multiple create */
	if (root_block_pix == slim_pix_nil) {
		/* add root block and element */
		root_block_pix = TPageEditor_AddBlock(self, floatbase_pix, slim_pix_nil, SLIM_EDITOR_BOX_ROOT);
		if (root_block_pix == slim_pix_nil)
			return slim_pix_nil;
		anon_inline_pix = TPageEditor_AddInline(self, slim_pix_nil, slim_pix_nil);
		if (anon_inline_pix == slim_pix_nil)
			return slim_pix_nil;
		root_block = TPageEditor_LocateItem(self, root_block_pix);
		root_element = TPageEditor_LocateItem(self, root_element_pix);
		root_element->fBindType = SLIM_EDITOR_BIND_ROOT;
		root_element->fBox = root_block_pix;
		root_block->fBlockFlag |= SLIM_EDITOR_BLOCK_FLOATBASE_CHILD|SLIM_EDITOR_BLOCK_DOCBASE;
		root_block->fElement = root_element_pix;
		root_block->fAnonInline = anon_inline_pix;
		inline_item = TPageEditor_LocateItem(self, anon_inline_pix);
		inline_item->fElement = root_element_pix;
		TPageEditor_UnlocateItem(self, anon_inline_pix);
#ifdef SLIM_CONFIG_DEBUG
		root_block->fDebugName = SLIM_T("ROOT");
#endif
		TPageEditor_UnlocateItem(self, root_block_pix);
		TPageEditor_UnlocateItem(self, root_element_pix);
	} else {
		root_block = TPageEditor_LocateItem(self, root_block_pix);
		anon_inline_pix = root_block->fAnonInline;
		TPageEditor_UnlocateItem(self, root_block_pix);
	}
	if (!TPageEditor_ComputeRootCurrentStyle(self, root_element_pix))
		return slim_pix_nil;
	if (!TPageEditor_Compute0RootBlockStyle(self, root_element_pix))
		return slim_pix_nil;
	if (!TPageEditor_ComputeAnonInlineStyle(self, root_element_pix, anon_inline_pix))
		return slim_pix_nil;
	TPageEditor_DetermineRootBlockPosition(self, root_block_pix);
	TPageEditor_DetermineRootBlockStyle(self, root_block_pix);
	self->fEditorFlag |= SLIM_EDITOR_ROOTISPREPARED;

	return root_element_pix;
}

slim_bool
TPageEditor_StartBody(TPageEditor *self, slim_pix in_outline_pix, TElementStyle *in_root_style,
					  TElementStyle *in_style, slim_bool in_ignore_body_overflow, slim_pix *inout_element_pix)
{
	slim_pix root_element_pix, element_pix, box_pix;
	slim_int root_display;
	TElementStyleReader root_reader;
	TEditorItem_Element *root_element;
	TEditorItem *item;
	TEditorBeforeThis info;
	slim_bool ok;

	/* root element */
	root_element_pix = TPageEditor_PrepareRoot(self, in_root_style);
	if(!root_element_pix)
		return slim_false;
	if (!TPageEditor_PrepareBlockBlinker(self, root_element_pix))
		return slim_false;

	/* add body element and box */
	if (!TPageEditor_AddElement(self, root_element_pix, slim_pix_nil, in_style, slim_nil, slim_false, inout_element_pix))
		return slim_false;
	element_pix = *inout_element_pix;
	root_element = TPageEditor_LocateItem(self, root_element_pix);
	TElementStyleReader_Locate(&root_reader, &root_element->fCurrentStyle, TPageEditor_ElementStyleClass(self));
	root_display = TElementStyleReader_Display(&root_reader);
	TElementStyleReader_Unlocate(&root_reader);
	TPageEditor_UnlocateItem(self, root_element_pix);
	if (root_display == SLIM_STYLE_ENUM_NONE)
		return slim_true;

	if (!TPageEditor_ComputeCurrentStyle(self, element_pix))
		return slim_false;
	TEditorBeforeThis_Initialize(&info);
	ok = TPageEditor_AppendElementBox(self, root_element_pix, &info,
		in_outline_pix, element_pix, slim_nil, in_ignore_body_overflow);
	if (!ok)
		return slim_false;

	box_pix = TPageEditor_ElementBoxPix(self, element_pix);
	if (box_pix != slim_pix_nil) {
		item = TPageEditor_LocateItem(self, box_pix);
#ifdef SLIM_CONFIG_DEBUG
		item->uObject.fDebugName = SLIM_T("BODY");
#endif
		if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_BLOCK) {
			if (item->uBlock.fBlockType == SLIM_EDITOR_BOX_MCELL ||
				item->uBlock.fBlockType == SLIM_EDITOR_BOX_SCELL) {
				TPageEditor_UnlocateItem(self, box_pix);
				box_pix = TPageEditor_ParentItem(self, box_pix);
				box_pix = TPageEditor_ParentItem(self, box_pix);
				box_pix = TPageEditor_ParentItem(self, box_pix);
				item = TPageEditor_LocateItem(self, box_pix);
				SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
			}
			item->uBlock.fBlockFlag |= SLIM_EDITOR_BLOCK_DOCBASE;
		}
		TPageEditor_UnlocateItem(self, box_pix);
	}
	return slim_true;
}

slim_int
TPageEditor_DetermineBoxType(TPageEditor *self, slim_pix in_element_pix)
{
	TEditorItem_Element *element;
	slim_int display, flottante, position, type, overflow_x, overflow_y, overflow_style;
	TElementStyleReader reader;
	slim_bool is_replaced;

	/* determine box type
	   (based on W3C WD-CSS21-20060411: 9.7 Relationships between 'display', 'position', and 'float') */
	element = TPageEditor_LocateItem(self, in_element_pix);
	is_replaced = TEditorItem_Element_IsReplaced(element);
	TElementStyleReader_Locate(&reader, &element->fCurrentStyle, TPageEditor_ElementStyleClass(self));
	display = TElementStyleReader_Display(&reader);
	flottante = TElementStyleReader_Float(&reader);
	position = TElementStyleReader_Position(&reader);
	TElementStyleReader_OverflowXY(&reader, &overflow_x, &overflow_y);
	overflow_style = TElementStyleReader_OverflowStyle(&reader);
	(*self->fClass->fAdjustBoxTypeStyleProc)(self, &display, &position, &flottante,
		&overflow_x, &overflow_y, &overflow_style, is_replaced);
	if (display == SLIM_STYLE_ENUM_NONE){
		type = SLIM_EDITOR_BOX_NONE;
	}else{
		type = 0;
		switch (display) {
		case SLIM_STYLE_ENUM_BLOCK:					type |= SLIM_EDITOR_BOX_DISPLAY_BLOCK; break;
		case SLIM_STYLE_ENUM_LIST_ITEM:				type |= SLIM_EDITOR_BOX_DISPLAY_LISTITEM; break;
		case SLIM_STYLE_ENUM_INLINE_BLOCK:			type |= SLIM_EDITOR_BOX_DISPLAY_INLINEBLOCK; break;
		case SLIM_STYLE_ENUM_TABLE:					type |= SLIM_EDITOR_BOX_DISPLAY_TABLE; break;
		case SLIM_STYLE_ENUM_INLINE_TABLE:			type |= SLIM_EDITOR_BOX_DISPLAY_INLINETABLE; break;
		case SLIM_STYLE_ENUM_TABLE_HEADER_GROUP:	type |= SLIM_EDITOR_BOX_DISPLAY_THEAD; break;
		case SLIM_STYLE_ENUM_TABLE_FOOTER_GROUP:	type |= SLIM_EDITOR_BOX_DISPLAY_TFOOT; break;
		case SLIM_STYLE_ENUM_TABLE_ROW_GROUP:		type |= SLIM_EDITOR_BOX_DISPLAY_TBODY; break;
		case SLIM_STYLE_ENUM_TABLE_ROW:				type |= SLIM_EDITOR_BOX_DISPLAY_TROW; break;
		case SLIM_STYLE_ENUM_TABLE_COLUMN_GROUP:	type |= SLIM_EDITOR_BOX_DISPLAY_TCOLGROUP; break;
		case SLIM_STYLE_ENUM_TABLE_COLUMN:			type |= SLIM_EDITOR_BOX_DISPLAY_TCOL; break;
		case SLIM_STYLE_ENUM_TABLE_CELL:			type |= SLIM_EDITOR_BOX_DISPLAY_TCELL; break;
		case SLIM_STYLE_ENUM_TABLE_CAPTION:			type |= SLIM_EDITOR_BOX_DISPLAY_TCAPTION; break;
		case SLIM_STYLE_ENUM_NONE:					type |= SLIM_EDITOR_BOX_DISPLAY_NONE; break;
		default:									type |= SLIM_EDITOR_BOX_DISPLAY_INLINE; break;
		}
		switch (flottante) {
		case SLIM_STYLE_ENUM_LEFT:	type |= SLIM_EDITOR_BOX_FLOAT_LEFT; break;
		case SLIM_STYLE_ENUM_RIGHT:	type |= SLIM_EDITOR_BOX_FLOAT_RIGHT; break;
		default:					type |= SLIM_EDITOR_BOX_FLOAT_NONE; break;
		}
		switch (position) {
		case SLIM_STYLE_ENUM_RELATIVE:	type |= SLIM_EDITOR_BOX_POSITION_RELATIVE; break;
		case SLIM_STYLE_ENUM_ABSOLUTE:	type |= SLIM_EDITOR_BOX_POSITION_ABSOLUTE; break;
		case SLIM_STYLE_ENUM_FIXED:		type |= SLIM_EDITOR_BOX_POSITION_FIXED; break;
		default:						type |= SLIM_EDITOR_BOX_POSITION_STATIC; break;
		}
		switch (overflow_x) {
		case SLIM_STYLE_ENUM_HIDDEN:
		case SLIM_STYLE_ENUM_SCROLL:
		case SLIM_STYLE_ENUM_AUTO:
			SLIM_ASSERT(overflow_y == SLIM_STYLE_ENUM_HIDDEN ||
						overflow_y == SLIM_STYLE_ENUM_SCROLL || 
						overflow_y == SLIM_STYLE_ENUM_AUTO);
			switch (overflow_style) {
			case SLIM_STYLE_ENUM_MARQUEE_LINE:
			case SLIM_STYLE_ENUM_MARQUEE_BLOCK:
				type |= SLIM_EDITOR_BOX_OVERFLOW_MARQUEE;
				break;
			default:
				type |= SLIM_EDITOR_BOX_OVERFLOW_SCROLL;
				break;
			}
			break;
		default:
			SLIM_ASSERT(overflow_y == SLIM_STYLE_ENUM_VISIBLE);
			type |= SLIM_EDITOR_BOX_OVERFLOW_VISIBLE;
			break;
		}
	}
	TElementStyleReader_Unlocate(&reader);
	TPageEditor_UnlocateItem(self, in_element_pix);
	return type;
}

/* returns the parent block of the paragraph if the paragraph is the first paragraph of the parent block;
 * otherwise returns slim_pix_nil */
slim_pix
TPageEditor_ParentOfFirstParagraph(TPageEditor *self, slim_pix in_para_pix)
{
	slim_pix pix;
	slim_int type;

	pix = TPageEditor_PrevItem(self, in_para_pix);
	while (pix){
		type = TPageEditor_ItemTypeID(self, pix);
		if (type == SLIM_EDITOR_TYPEID_BLOCK ||
			type == SLIM_EDITOR_TYPEID_PARAGRAPH ||
			type == SLIM_EDITOR_TYPEID_DELAYEDFORMATMARK)
			return slim_pix_nil;
		SLIM_ASSERT(type == SLIM_EDITOR_TYPEID_FLOATBASE);
		pix = TPageEditor_PrevItem(self, pix);
	}
	return TPageEditor_ParentItem(self, in_para_pix);
}

slim_bool
TPageEditor_PrepareBlockBlinker(TPageEditor *self, slim_pix in_element_pix)
{
	TEditorItem_Element *element;
	slim_word decor;
	TElementStyleReader reader;

	element = TPageEditor_LocateItem(self, in_element_pix);
	TElementStyleReader_Locate(&reader, &element->fCurrentStyle, TPageEditor_ElementStyleClass(self));
	decor = TElementStyleReader_TextDecoration(&reader);
	TElementStyleReader_Unlocate(&reader);
	TPageEditor_UnlocateItem(self, in_element_pix);
	
	if (decor & SLIM_STYLE_TEXTDECOR_BLINK){
		if (TPageDepot_PreparePageBlinker(TPageEditor_PageDepot(self), in_element_pix) == slim_pix_nil){
			return slim_false;
		}
	}
	return slim_true;
}

/*
	TPageEditor_FloatEdge() returns x coordinate of left and right edges of floating boxes on y == in_y.
*/
void
TPageEditor_FloatEdge(TPageEditor *self, slim_pix in_floatbase_pix, slim_int in_y,
		slim_int *out_leftedge, slim_int *out_rightedge)
{
	TEditorItem_FloatBase *floatbase;
	TEditorItem_FloatBand *band;
	slim_pix pix;
	slim_bool found;

	floatbase = TPageEditor_LocateItem(self, in_floatbase_pix);
	pix = TPageEditor_FirstChild(self, floatbase->fFloatBand);
	found = slim_false;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
	for (;;){
#else
	while(pix){
#endif
		band = TPageEditor_LocateItem(self, pix);
		if (band->fHeight < 0 || in_y < band->fTop + band->fHeight){
			found = slim_true;
			*out_leftedge = band->fLeft; *out_rightedge = band->fRight;
		}
		TPageEditor_UnlocateItem(self, pix);
		if (found)
			break;
		pix = TPageEditor_NextItem(self, pix);
	}
	TPageEditor_UnlocateItem(self, in_floatbase_pix);
	SLIM_ASSERT(found);
}

slim_int
TPageEditor_AdjustFloat(TPageEditor *self, slim_pix in_floatbase_pix, slim_int in_y, slim_int in_clear)
{
	TEditorItem_FloatBase *floatbase;
	TEditorItem_FloatBand *band;
	slim_pix pix;
	slim_bool found;
	slim_int testflag, y;

	switch (in_clear){
	case SLIM_STYLE_ENUM_BOTH: testflag = SLIM_EDITOR_BAND_LEFTFLOAT|SLIM_EDITOR_BAND_RIGHTFLOAT; break;
	case SLIM_STYLE_ENUM_LEFT: testflag = SLIM_EDITOR_BAND_LEFTFLOAT; break;
	case SLIM_STYLE_ENUM_RIGHT: testflag = SLIM_EDITOR_BAND_RIGHTFLOAT; break;
	default: return 0;
	}
	floatbase = TPageEditor_LocateItem(self, in_floatbase_pix);
	pix = TPageEditor_LastChild(self, floatbase->fFloatBand);
	TPageEditor_UnlocateItem(self, in_floatbase_pix);
	found = slim_false;
	while (pix){
		band = TPageEditor_LocateItem(self, pix);
		if (band->fBandFlag & testflag)
			found = slim_true;
		TPageEditor_UnlocateItem(self, pix);
		if (found)
			break;
		pix = TPageEditor_PrevItem(self, pix);
	}
	if (!found)
		return 0;
	pix = TPageEditor_NextItem(self, pix); SLIM_ASSERT(pix);
	band = TPageEditor_LocateItem(self, pix);
	y = SLIM_MAX(band->fTop, in_y);
	TPageEditor_UnlocateItem(self, pix);
	return y - in_y;
}

/* calculate available space at in_y considering floats; all coords are based on in_pix; in_pix should be block */
/* should be called after the position is determined */
void
TPageEditor_CalcAvailWidth(TPageEditor *self, slim_pix in_pix, slim_int in_y, slim_int *out_left, slim_int *out_right)
{
	TEditorItem_Block *block;
	slim_pix fb_pix;
	slim_int dx, fb_y, leftfloat, rightfloat, leftedge, rightedge;
	TEditorStyle_BlockEx *style_ex;

	dx = 0; fb_y = in_y;
	TPageEditor_TransCoordToFloatBase(self, in_pix, &dx, &fb_y);
	fb_pix = TPageEditor_AncestorFloatBase(self, in_pix);
	TPageEditor_FloatEdge(self, fb_pix, fb_y, &leftfloat, &rightfloat);
	if (leftfloat != SLIM_INT_MIN)
		leftfloat -= dx;
	if (rightfloat != SLIM_INT_MAX)
		rightfloat -= dx;
	block = TPageEditor_LocateItem(self, in_pix);
	style_ex = TPageEditor_LocateBlockStyleEx(self, in_pix);
	leftedge = style_ex->fBorderWidth[SLIM_STYLE_LEFT] + style_ex->fPadding[SLIM_STYLE_LEFT];
	rightedge = block->fRect.fWidth - style_ex->fPadding[SLIM_STYLE_RIGHT] - style_ex->fBorderWidth[SLIM_STYLE_RIGHT];
	leftedge = SLIM_MAX(leftedge, leftfloat);
	rightedge = SLIM_MIN(rightedge, rightfloat);
	if (rightedge < leftedge)
		rightedge = leftedge;
	*out_left = leftedge;
	*out_right = rightedge;
	TPageEditor_UnlocateBlockStyleEx(self, in_pix);
	TPageEditor_UnlocateItem(self, in_pix);
}

void
TPageEditor_NotifyAppendFinished(TPageEditor *self)
{
	slim_bool scrolled;

	self->fEditorFlag |= SLIM_EDITOR_APPENDFINISHED;
	if (self->fFormatCtx.fAppendedFormatTrav.fPix == slim_pix_nil
		&& self->fDirtyContexts <= 0){
		TPageEditor_FormatAppendedDone(self);
	}
	if (!(self->fPane->fBrowserWindow->fWindowFlag & SLIM_BRWIN_FLAG_BATCHMODE)){
		scrolled = TPageLayout_CheckDelayedScroll(self->fPageLayout, slim_false);
		if (scrolled) {
			TPageDepot_HideChildren(&self->fPane->fPageDepot);
			TPageLayout_AdjustVScroll(self->fPageLayout, slim_false);
			TPageLayout_AdjustHScroll(self->fPageLayout, slim_false);
			TPageEditor_Draw(self, slim_nil);
			TPageLayout_ScrollDone(self->fPageLayout);
		}
	}
#ifdef SLIM_CONFIG_DEBUG
	if (self->fContextRoot){
		TTreeTraverse trav;
		slim_pix pix, block_pix, element_pix;
		slim_int dir;
		TEditorItem *item;
		TEditorItem_Block *block;
		TEditorItem_Element *element;
		TTreeTraverse_Initialize(&trav, self->fContextRoot, SLIM_DOWN);
		for (;;){
			if (TTreeTraverse_Visited(&trav, self->fContextRoot, SLIM_UP))
				break;
			TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
			if (dir == SLIM_DOWN){
				item = TPageEditor_LocateItem(self, pix);
				if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_PARAGRAPH){
					if (!(item->uParagraph.fParaFlag & SLIM_EDITOR_PARA_CLOSED)){
						block_pix = TPageEditor_ParentItem(self, pix);
						block = TPageEditor_LocateItem(self, block_pix);
						element_pix = block->fElement;
						TPageEditor_UnlocateItem(self, block_pix);
						if (element_pix){
							element = TPageEditor_LocateItem(self, element_pix);
							if (element->fBindType != SLIM_EDITOR_BIND_TCAPTION
								&& element->fBindType != SLIM_EDITOR_BIND_MARQUEE
								&& element->fBindType != SLIM_EDITOR_BIND_FLOATMARQUEE
								&& element->fBindType != SLIM_EDITOR_BIND_ABSOLUTEMARQUEE
								&& element->fBindType != SLIM_EDITOR_BIND_INLINEMARQUEE) {
								SLIM_DP(("******* [%s] *******", element->fDebugName));
								SLIM_ASSERT(slim_false);
							}
							TPageEditor_UnlocateItem(self, element_pix);
						}
					}
				}
				TPageEditor_UnlocateItem(self, pix);
			}
		}
	}
#endif
}

static slim_pix
TPageEditor_SplitFloatBand(TPageEditor *self, slim_pix in_pix, slim_int in_y)
{
	slim_pix parent_pix, pix;
	TEditorItem_FloatBand *band1, *band2;

	pix = TPageEditor_NewFloatBand(self);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	band1 = TPageEditor_LocateItem(self, in_pix);
	band2 = TPageEditor_LocateItem(self, pix);
	SLIM_ASSERT(band1->fTop < in_y);
	SLIM_ASSERT(band1->fHeight < 0 || in_y < band1->fTop + band1->fHeight);
	band2->fBandFlag = band1->fBandFlag;
	band2->fLeft = band1->fLeft; band2->fRight = band1->fRight;
	if (band1->fTop < 0 && band1->fTop + SLIM_INT_MAX < in_y) {
		band2->fHeight = SLIM_INT_MAX;
		band2->fTop = in_y - SLIM_INT_MAX;
	} else {
		band2->fTop = band1->fTop;
		band2->fHeight = in_y - band1->fTop;
	}
	band1->fTop = in_y;
	if (band1->fHeight >= 0)
		band1->fHeight -= band2->fHeight;
	TPageEditor_UnlocateItem(self, pix);
	TPageEditor_UnlocateItem(self, in_pix);
	parent_pix = TPageEditor_ParentItem(self, in_pix);
	TPageEditor_ChainChildBefore(self, parent_pix, in_pix, pix);
	return pix;
}

slim_bool
TPageEditor_AddFloat(TPageEditor *self, slim_pix in_floatbase_pix, TRect *in_r, slim_int in_side)
{
	TEditorItem_FloatBase *floatbase;
	TEditorItem_FloatBand *band;
	slim_pix pix, new_pix;
	slim_bool found;
	slim_int y, bottom, band_top;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	band_top = 0;
#endif

	SLIM_INT_UNINITIALIZE(band_top);

	y = in_r->fY;
	floatbase = TPageEditor_LocateItem(self, in_floatbase_pix);
	pix = TPageEditor_FirstChild(self, floatbase->fFloatBand);
	found = slim_false;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
	for (;;){
#else
	while(pix){
#endif
		band = TPageEditor_LocateItem(self, pix);
		if (band->fHeight < 0 || y < band->fTop + band->fHeight){
			found = slim_true;
			band_top = band->fTop;
		} else
			band->fBandFlag |= SLIM_EDITOR_BAND_DONT_PUT_FLOAT;
		TPageEditor_UnlocateItem(self, pix);
		if (found)
			break;
		pix = TPageEditor_NextItem(self, pix);
	}
	TPageEditor_UnlocateItem(self, in_floatbase_pix);
	SLIM_ASSERT(found);

	if (y > band_top){
		new_pix = TPageEditor_SplitFloatBand(self, pix, y);
		if (new_pix == slim_pix_nil)
			return slim_false;
		band = TPageEditor_LocateItem(self, new_pix);
		band->fBandFlag |= SLIM_EDITOR_BAND_DONT_PUT_FLOAT;
		TPageEditor_UnlocateItem(self, new_pix);
	}
	bottom = y + in_r->fHeight;
	found = slim_false;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
	for (;;){
#else
	while(pix){
#endif
		band = TPageEditor_LocateItem(self, pix);
		if (band->fHeight < 0 || bottom < band->fTop + band->fHeight){
			band_top = band->fTop;
			found = slim_true;
		}else{
			if (in_side == SLIM_LEFT){
				band->fBandFlag |= SLIM_EDITOR_BAND_LEFTFLOAT;
				band->fLeft = in_r->fX + in_r->fWidth;
			}else{
				band->fBandFlag |= SLIM_EDITOR_BAND_RIGHTFLOAT;
				band->fRight = in_r->fX;
			}
		}
		TPageEditor_UnlocateItem(self, pix);
		if (found)
			break;
		pix = TPageEditor_NextItem(self, pix);
	}
	if (bottom <= band_top)
		return slim_true;
	new_pix = TPageEditor_SplitFloatBand(self, pix, bottom);
	if (new_pix == slim_pix_nil)
		return slim_false;	/* Ugh!: need to restore? */
	band = TPageEditor_LocateItem(self, new_pix);
	if (in_side == SLIM_LEFT){
		band->fBandFlag |= SLIM_EDITOR_BAND_LEFTFLOAT;
		band->fLeft = in_r->fX + in_r->fWidth;
	}else{
		band->fBandFlag |= SLIM_EDITOR_BAND_RIGHTFLOAT;
		band->fRight = in_r->fX;
	}
	TPageEditor_UnlocateItem(self, new_pix);
	return slim_true;
}

void
TPageEditor_DetermineFloatPosition(TPageEditor *self, slim_pix in_floatbase_pix,
		slim_int in_leftedge, slim_int in_rightedge, TRect *inout_r, slim_int in_side, slim_int in_clear,
		slim_bool *out_overflow)
{
	TEditorItem_FloatBase *floatbase;
	TEditorItem_FloatBand *band;
	slim_pix pix;
	slim_bool found, cleared;
	slim_int y, leftfloat, rightfloat;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	leftfloat = 0;
	rightfloat = 0;
#endif
	y = inout_r->fY;
	if (in_clear != SLIM_STYLE_ENUM_NONE)
		y += TPageEditor_AdjustFloat(self, in_floatbase_pix, y, in_clear);
	floatbase = TPageEditor_LocateItem(self, in_floatbase_pix);
	pix = TPageEditor_FirstChild(self, floatbase->fFloatBand);
	found = slim_false;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
	for (;;){
#else
	while(pix){
#endif
		band = TPageEditor_LocateItem(self, pix);
		if (band->fHeight < 0 || y < band->fTop + band->fHeight)
			found = slim_true;
		TPageEditor_UnlocateItem(self, pix);
		if (found)
			break;
		pix = TPageEditor_NextItem(self, pix);
	}
	TPageEditor_UnlocateItem(self, in_floatbase_pix);
	SLIM_ASSERT(found);

	found = slim_false; cleared = slim_false;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
	for (;;){
#else
	while(pix){
#endif
		band = TPageEditor_LocateItem(self, pix);
		leftfloat = SLIM_MAX(in_leftedge, band->fLeft);
		rightfloat = SLIM_MIN(in_rightedge, band->fRight);
		if (band->fHeight < 0) {
			found = slim_true;
		} else if (!(band->fBandFlag & SLIM_EDITOR_BAND_DONT_PUT_FLOAT)) {
			if (inout_r->fWidth <= rightfloat - leftfloat)
				found = slim_true;
			else if (leftfloat == in_leftedge && rightfloat == in_rightedge)
				found = slim_true;
		}
		if (found && cleared)
			y = band->fTop;
		TPageEditor_UnlocateItem(self, pix);
		if (found)
			break;
		cleared = slim_true;
		pix = TPageEditor_NextItem(self, pix);
	}
	inout_r->fY = y;
	if (in_side == SLIM_LEFT){
		inout_r->fX = leftfloat;
	}else{
		inout_r->fX = rightfloat - inout_r->fWidth;
		if (inout_r->fX < in_leftedge)
			inout_r->fX = in_leftedge;
	}
	*out_overflow = (inout_r->fWidth >= rightfloat - leftfloat);
}

slim_int
TPageEditor_ClearFloat(TPageEditor *self, slim_pix in_floatbase_pix, slim_int in_y,
		slim_int in_leftedge, slim_int in_rightedge, slim_int *out_left, slim_int *out_right)
{
	TEditorItem_FloatBase *floatbase;
	TEditorItem_FloatBand *band;
	slim_pix pix;
	slim_bool found;
	slim_int left, right, dy;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	left = SLIM_INT_MAX;
	right = SLIM_INT_MAX;
	dy = SLIM_INT_MAX;
#endif

	SLIM_INT_UNINITIALIZE(left);
	SLIM_INT_UNINITIALIZE(right);

	floatbase = TPageEditor_LocateItem(self, in_floatbase_pix);
	pix = TPageEditor_FirstChild(self, floatbase->fFloatBand);
	found = slim_false;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
	for (;;){
#else
	while(pix){
#endif
		band = TPageEditor_LocateItem(self, pix);
		if (band->fHeight < 0 || in_y < band->fTop + band->fHeight){
			found = slim_true;
			left = band->fLeft; right = band->fRight;
		}
		TPageEditor_UnlocateItem(self, pix);
		if (found)
			break;
		pix = TPageEditor_NextItem(self, pix);
	}
	TPageEditor_UnlocateItem(self, in_floatbase_pix);
	SLIM_ASSERT(found);
	if (left == SLIM_INT_MIN && right == SLIM_INT_MAX){
		*out_left = in_leftedge; *out_right = in_rightedge;
		return 0;
	}
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
	if (pix) {
#endif
		pix = TPageEditor_NextItem(self, pix); SLIM_ASSERT(pix);
		band = TPageEditor_LocateItem(self, pix);
		dy = band->fTop - in_y;
		*out_left = SLIM_MAX(in_leftedge, band->fLeft); *out_right = SLIM_MIN(in_rightedge, band->fRight);
		TPageEditor_UnlocateItem(self, pix);
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
	}
#endif
	return dy;
}

slim_pix
TPageEditor_ElementZOrderContextPix(TPageEditor *self, slim_pix in_element_pix, slim_int in_bind_type,
									slim_bool in_find_float, slim_bool *out_skip_descendants)
{
	TEditorItem_Inline *inline_item;
	TEditorItem_FloatBase *fb;
	TEditorItem_ContextBase *ctx;
	TEditorItem_Block *block;
	slim_pix box_pix, para_pix, fb_pix, ctx_pix;

	box_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	switch (in_bind_type) {
	case SLIM_EDITOR_BIND_BLOCKIMAGE:
	case SLIM_EDITOR_BIND_BLOCKCANVAS:
	case SLIM_EDITOR_BIND_BLOCKEMBED:
	case SLIM_EDITOR_BIND_BLOCKPROG:
	case SLIM_EDITOR_BIND_BLOCKINPUT:
	case SLIM_EDITOR_BIND_BLOCKIMAGEINPUT:
	case SLIM_EDITOR_BIND_BLOCKIFRAME:
	case SLIM_EDITOR_BIND_FLOATIMAGE:
	case SLIM_EDITOR_BIND_FLOATCANVAS:
	case SLIM_EDITOR_BIND_FLOATEMBED:
	case SLIM_EDITOR_BIND_FLOATPROG:
	case SLIM_EDITOR_BIND_FLOATINPUT:
	case SLIM_EDITOR_BIND_FLOATIMAGEINPUT:
	case SLIM_EDITOR_BIND_FLOATIFRAME:
	case SLIM_EDITOR_BIND_ABSOLUTEIMAGE:
	case SLIM_EDITOR_BIND_ABSOLUTECANVAS:
	case SLIM_EDITOR_BIND_ABSOLUTEEMBED:
	case SLIM_EDITOR_BIND_ABSOLUTEPROG:
	case SLIM_EDITOR_BIND_ABSOLUTEINPUT:
	case SLIM_EDITOR_BIND_ABSOLUTEIMAGEINPUT:
	case SLIM_EDITOR_BIND_ABSOLUTEIFRAME:
		inline_item = TPageEditor_LocateItem(self, box_pix);
		SLIM_ASSERT(inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE);
		para_pix = TPageEditor_ParentItem(self, inline_item->fParagraphItem);
		TPageEditor_UnlocateItem(self, box_pix);
		box_pix = TPageEditor_ParentItem(self, para_pix);
		/* fall through */
	case SLIM_EDITOR_BIND_NONE:
	case SLIM_EDITOR_BIND_IMAGE:
	case SLIM_EDITOR_BIND_CANVAS:
	case SLIM_EDITOR_BIND_EMBED:
	case SLIM_EDITOR_BIND_PROG:
	case SLIM_EDITOR_BIND_INPUT:
	case SLIM_EDITOR_BIND_IMAGEINPUT:
	case SLIM_EDITOR_BIND_IFRAME:
	case SLIM_EDITOR_BIND_TCOLGROUP:
	case SLIM_EDITOR_BIND_TCOL:
	case SLIM_EDITOR_BIND_LINEBREAK:
	case SLIM_EDITOR_BIND_OPTION:
	case SLIM_EDITOR_BIND_OPTGROUP:
	case SLIM_EDITOR_BIND_FRAMESET:
	case SLIM_EDITOR_BIND_FRAME:
		*out_skip_descendants = slim_true;
		break;
	default:
		*out_skip_descendants = slim_false;
		break;
	}
	switch (in_bind_type) {
	case SLIM_EDITOR_BIND_ABSOLUTEMARQUEE:
	case SLIM_EDITOR_BIND_ABSOLUTESCROLL:
		box_pix = TPageEditor_ParentItem(self, box_pix);
		box_pix = TPageEditor_ParentItem(self, box_pix);
		/* fall through */
	case SLIM_EDITOR_BIND_ABSOLUTETABLE:
		box_pix = TPageEditor_ParentItem(self, box_pix);
		/* fall through */
	case SLIM_EDITOR_BIND_ABSOLUTEBLOCK:
	case SLIM_EDITOR_BIND_ABSOLUTEIMAGE:
	case SLIM_EDITOR_BIND_ABSOLUTECANVAS:
	case SLIM_EDITOR_BIND_ABSOLUTEEMBED:
	case SLIM_EDITOR_BIND_ABSOLUTEPROG:
	case SLIM_EDITOR_BIND_ABSOLUTEINPUT:
	case SLIM_EDITOR_BIND_ABSOLUTEIMAGEINPUT:
	case SLIM_EDITOR_BIND_ABSOLUTEIFRAME:
		fb_pix = TPageEditor_ParentItem(self, box_pix);
		fb = TPageEditor_LocateItem(self, fb_pix);
		ctx_pix = fb->fContext;
		TPageEditor_UnlocateItem(self, fb_pix);
		break;
	case SLIM_EDITOR_BIND_MARQUEE:
	case SLIM_EDITOR_BIND_SCROLL:
		box_pix = TPageEditor_ParentItem(self, box_pix);
		box_pix = TPageEditor_ParentItem(self, box_pix);
		box_pix = TPageEditor_ParentItem(self, box_pix);
		/* fall through */
	case SLIM_EDITOR_BIND_BLOCK:
	case SLIM_EDITOR_BIND_BLOCKIMAGE:
	case SLIM_EDITOR_BIND_BLOCKCANVAS:
	case SLIM_EDITOR_BIND_BLOCKEMBED:
	case SLIM_EDITOR_BIND_BLOCKPROG:
	case SLIM_EDITOR_BIND_BLOCKINPUT:
	case SLIM_EDITOR_BIND_BLOCKIMAGEINPUT:
	case SLIM_EDITOR_BIND_BLOCKIFRAME:
	case SLIM_EDITOR_BIND_TABLE:
		block = TPageEditor_LocateItem(self, box_pix);
		if (block->fBlockFlag & SLIM_EDITOR_BLOCK_BLOCKCONTEXT) {
			ctx_pix = TPageEditor_BlockContextOfBlock(self, box_pix); SLIM_ASSERT(ctx_pix);
		} else {
			ctx_pix = slim_pix_nil;
		}
		TPageEditor_UnlocateItem(self, box_pix);
		break;
	case SLIM_EDITOR_BIND_FLOATMARQUEE:
	case SLIM_EDITOR_BIND_FLOATSCROLL:
	case SLIM_EDITOR_BIND_INLINEMARQUEE:
	case SLIM_EDITOR_BIND_INLINESCROLL:
		box_pix = TPageEditor_ParentItem(self, box_pix);
		box_pix = TPageEditor_ParentItem(self, box_pix);
		/* fall through */
	case SLIM_EDITOR_BIND_FLOATTABLE:
	case SLIM_EDITOR_BIND_INLINETABLE:
		box_pix = TPageEditor_ParentItem(self, box_pix);
		/* fall through */
	case SLIM_EDITOR_BIND_FLOATBLOCK:
	case SLIM_EDITOR_BIND_FLOATIMAGE:
	case SLIM_EDITOR_BIND_FLOATCANVAS:
	case SLIM_EDITOR_BIND_FLOATEMBED:
	case SLIM_EDITOR_BIND_FLOATPROG:
	case SLIM_EDITOR_BIND_FLOATINPUT:
	case SLIM_EDITOR_BIND_FLOATIMAGEINPUT:
	case SLIM_EDITOR_BIND_FLOATIFRAME:
	case SLIM_EDITOR_BIND_INLINEBLOCK:
		box_pix = TPageEditor_ParentItem(self, box_pix);
		ctx_pix = slim_pix_nil;
		fb = TPageEditor_LocateItem(self, box_pix);
		if (fb->fContext) {
			ctx = TPageEditor_LocateItem(self, fb->fContext);
			if (in_find_float || (ctx->fContextFlag & SLIM_EDITOR_CONTEXT_ZMASK) != SLIM_EDITOR_CONTEXT_Z_FLOAT)
				ctx_pix = fb->fContext;
			TPageEditor_UnlocateItem(self, fb->fContext);
		}
		TPageEditor_UnlocateItem(self, box_pix);
		break;
	case SLIM_EDITOR_BIND_INLINE:
	case SLIM_EDITOR_BIND_IMAGE:
	case SLIM_EDITOR_BIND_CANVAS:
	case SLIM_EDITOR_BIND_EMBED:
	case SLIM_EDITOR_BIND_PROG:
	case SLIM_EDITOR_BIND_INPUT:
	case SLIM_EDITOR_BIND_IMAGEINPUT:
	case SLIM_EDITOR_BIND_IFRAME:
		inline_item = TPageEditor_LocateItem(self, box_pix);
		if (inline_item->fType->fVariantFlag & SLIM_EDITOR_INLINEVARIANT_HASCONTEXT) {
			ctx_pix = inline_item->fInlineContext; SLIM_ASSERT(ctx_pix);
		} else {
			ctx_pix = slim_pix_nil;
		}
		TPageEditor_UnlocateItem(self, box_pix);
		break;
	default:
		/* display:none, table-* */
		/* root, option, optgroup, frameset, frame */
		ctx_pix = slim_pix_nil;
		break;
	}
	return ctx_pix;
}

static void
TPageEditor_AdjustZOrderX(TPageEditor *self, slim_pix in_element_pix, slim_int in_z_order, slim_int in_z_type, slim_bool in_adjust_float,
						  slim_bool *out_adjusted_this, slim_bool *out_adjusted_others, slim_bool *out_skip_descendants)
{
	TEditorItem_ContextBase *ctx;
	slim_pix parent_ctx_pix, ctx_pix, pix, next_pix;
	slim_int bind_type;
	slim_bool rechain_this, rechain_children, rechain_siblings;

	bind_type = TPageEditor_ElementBindType(self, in_element_pix);
	ctx_pix = TPageEditor_ElementZOrderContextPix(self, in_element_pix, bind_type, in_adjust_float, out_skip_descendants);
	*out_adjusted_others = slim_false;
	if (ctx_pix == slim_pix_nil) {
		*out_adjusted_this = slim_false;
		return;
	}

	ctx = TPageEditor_LocateItem(self, ctx_pix);
	rechain_this = (ctx->fZOrder != in_z_order);
	if ((ctx->fContextFlag & SLIM_EDITOR_CONTEXT_ZMASK) != in_z_type) {
		if (in_z_type != SLIM_EDITOR_CONTEXT_Z_NONE) {
			/* children contexts -> sibling contexts */
			rechain_children = slim_true;
			rechain_siblings = slim_false;
		} else {
			/* sibling contexts -> children contexts */
			rechain_children = slim_false;
			rechain_siblings = slim_true;
		}
	} else {
		rechain_children = rechain_siblings = slim_false;
	}
	ctx->fZOrder = in_z_order;
	ctx->fContextFlag = in_z_type;
	TPageEditor_UnlocateItem(self, ctx_pix);

	*out_adjusted_this = rechain_this;
	if (!rechain_this && !rechain_children && !rechain_siblings)
		return;

	parent_ctx_pix = TPageEditor_ParentItem(self, ctx_pix);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, parent_ctx_pix) == SLIM_EDITOR_TYPEID_CONTEXT ||
			TPageEditor_ItemTypeID(self, parent_ctx_pix) == SLIM_EDITOR_TYPEID_FLOATCONTEXT ||
			TPageEditor_ItemTypeID(self, parent_ctx_pix) == SLIM_EDITOR_TYPEID_BLOCKCONTEXT ||
			TPageEditor_ItemTypeID(self, parent_ctx_pix) == SLIM_EDITOR_TYPEID_INLINECONTEXT);
	if (rechain_this) {
		TPageEditor_Unchain(&self->fTree.fBase, ctx_pix);
		TPageEditor_ChainContext(self, parent_ctx_pix, ctx_pix, in_z_order, in_z_type, in_element_pix, slim_false);
	}
	if (rechain_children) {
		pix = TPageEditor_FirstChild(self, ctx_pix);
		while (pix != slim_pix_nil) {
			next_pix = TPageEditor_NextItem(self, pix);
			ctx = TPageEditor_LocateItem(self, pix);
			switch (ctx->fType->fID) {
			case SLIM_EDITOR_TYPEID_CONTEXT:
			case SLIM_EDITOR_TYPEID_BLOCKCONTEXT:
			case SLIM_EDITOR_TYPEID_INLINECONTEXT:
				TPageEditor_Unchain(&self->fTree.fBase, pix);
				TPageEditor_ChainContext(self, parent_ctx_pix, pix,
					ctx->fZOrder, ctx->fContextFlag, ctx->fElementPix, slim_false);
				*out_adjusted_others = slim_true;
				break;
			case SLIM_EDITOR_TYPEID_FLOATBASE:
			case SLIM_EDITOR_TYPEID_FLOATCONTEXT:
				break;
			default:
				SLIM_ASSERT(slim_false);
				break;
			}
			TPageEditor_UnlocateItem(self, pix);
			pix = next_pix;
		}
	}
	if (rechain_siblings) {
		pix = TPageEditor_FirstChild(self, parent_ctx_pix);
		while (pix != slim_pix_nil) {
			next_pix = TPageEditor_NextItem(self, pix);
			if (pix != ctx_pix) {
				ctx = TPageEditor_LocateItem(self, pix);
				switch (ctx->fType->fID) {
				case SLIM_EDITOR_TYPEID_CONTEXT:
				case SLIM_EDITOR_TYPEID_BLOCKCONTEXT:
				case SLIM_EDITOR_TYPEID_INLINECONTEXT:
					if (TPageEditor_IsAncestorOf(self, in_element_pix, ctx->fElementPix)) {
						TPageEditor_Unchain(&self->fTree.fBase, pix);
						TPageEditor_ChainContext(self, ctx_pix, pix,
							ctx->fZOrder, ctx->fContextFlag, ctx->fElementPix, slim_false);
						*out_adjusted_others = slim_true;
					}
					break;
				case SLIM_EDITOR_TYPEID_FLOATBASE:
				case SLIM_EDITOR_TYPEID_FLOATCONTEXT:
					break;
				default:
					SLIM_ASSERT(slim_false);
					break;
				}
				TPageEditor_UnlocateItem(self, pix);
			}
			pix = next_pix;
		}
	}
}

slim_bool
TPageEditor_AdjustZOrder(TPageEditor *self, slim_pix in_element_pix, slim_bool in_cascade)
{
	TPageEditorTraverse trav;
	TElementStyleReader reader;
	TStyleTuple_Object *tuple;
	TEditorItem_Element *element;
	slim_pix pix;
	slim_int dir, zindex, ztype, box_type;
	slim_bool adjusted_this, skip_descendants, adjusted_others, adjusted_others_whole = slim_false;

	TPageEditorTraverse_Initialize(&trav, in_element_pix, SLIM_DOWN);
	for (;;) {
		if (TPageEditorTraverse_Visited(&trav, in_element_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		element = TPageEditor_LocateItem(self, pix);
		if (dir == SLIM_DOWN && element->fType->fID == SLIM_EDITOR_TYPEID_ELEMENT) {
			box_type = TPageEditor_DetermineBoxType(self, pix);
			TPageEditor_ElementContextInfo(self, pix, box_type, &zindex, &ztype, slim_nil);
			TPageEditor_AdjustZOrderX(self, pix, zindex, ztype, slim_false, &adjusted_this, &adjusted_others, &skip_descendants);
			if (adjusted_others)
				adjusted_others_whole = slim_true;
			if (pix != in_element_pix) {
				if (adjusted_this)
					adjusted_others_whole = slim_true;
				if (!in_cascade && !skip_descendants) {
					TElementStyleReader_Locate(&reader, &element->fElementStyle, TPageEditor_ElementStyleClass(self));
					tuple = TElementStyleReader_FindTuple(&reader, SLIM_STYLE_NAME_Z_INDEX);
					if (tuple == slim_nil || tuple->fEnum != SLIM_STYLE_ENUM_INHERIT)
						skip_descendants = slim_true;
					TElementStyleReader_Unlocate(&reader);
				}
			}
			if (skip_descendants)
				TTreeTraverse_SkipDescendants(&trav);
		}
		TPageEditor_UnlocateItem(self, pix);
	}
	return adjusted_others_whole;
}

static slim_bool
TPageEditor_AddBlockContextToBlock(TPageEditor *self, slim_pix in_block_pix, slim_int in_z_order, slim_int in_z_type,
		slim_decimal_fixed_point in_opacity, slim_bool *out_need_reformat)
{
	TEditorItem_Block *block;
	TEditorItem_ContextBase *ctx;
	slim_pix element_pix, ctx_pix, cur_ctx_pix, pix, next_pix;
	slim_int type_id;

	*out_need_reformat = slim_false;
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_block_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	block = TPageEditor_LocateItem(self, in_block_pix);
	element_pix = block->fElement;
	TPageEditor_UnlocateItem(self, in_block_pix);
	cur_ctx_pix = TPageEditor_ParentContextOfPositioned(self, in_block_pix);
	ctx_pix = TPageEditor_AddBlockContext(self, cur_ctx_pix, in_z_order, in_z_type, in_opacity,
		element_pix, in_block_pix, slim_false);
	if (ctx_pix == slim_pix_nil) {
		return slim_false;
	}
	block = TPageEditor_LocateItem(self, in_block_pix);
	block->fBlockFlag |= SLIM_EDITOR_BLOCK_BLOCKCONTEXT;
	TPageEditor_UnlocateItem(self, in_block_pix);

	/* sibling contexts -> children contexts */
	if (in_z_type == SLIM_EDITOR_CONTEXT_Z_NONE) {
		pix = TPageEditor_FirstChild(self, cur_ctx_pix);
		while (pix != slim_pix_nil) {
			next_pix = TPageEditor_NextItem(self, pix);
			type_id = TPageEditor_ItemTypeID(self, pix);
			if ((pix != ctx_pix) &&
				(type_id == SLIM_EDITOR_TYPEID_CONTEXT || type_id == SLIM_EDITOR_TYPEID_BLOCKCONTEXT ||
				type_id == SLIM_EDITOR_TYPEID_INLINECONTEXT || type_id == SLIM_EDITOR_TYPEID_FLOATCONTEXT)) {
				ctx = TPageEditor_LocateItem(self, pix);
				if (TPageEditor_IsAncestorOf(self, element_pix, ctx->fElementPix)) {
					TPageEditor_UnchainItem(self, pix);
					TPageEditor_ChainContext(self, ctx_pix, pix,
						ctx->fZOrder, ctx->fContextFlag & SLIM_EDITOR_CONTEXT_ZMASK, ctx->fElementPix, slim_false);
				}
				TPageEditor_UnlocateItem(self, pix);
			}
			pix = next_pix;
		}
	}

	/* update overhang/underhang of ancestors */
	*out_need_reformat = slim_true;

	return slim_true;
}

#ifndef CORE_BUG_0293503
static slim_bool
TPageEditor_RemoveBlockContextFromBlock(TPageEditor *self, slim_pix in_ctx_pix, slim_bool *out_need_reformat)
{
	TEditorItem_Block *block;
	TEditorItem_ContextBase *ctx;
	TEditorBlockInfoEx *block_info_ex;
	slim_pix block_pix, parent_ctx_pix, pix, next_pix;
	slim_int left, right, top, bottom;
	slim_bool relative, ok = slim_true;

	*out_need_reformat = slim_false;
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_ctx_pix) == SLIM_EDITOR_TYPEID_BLOCKCONTEXT);
	ctx = TPageEditor_LocateItem(self, in_ctx_pix);
	block_pix = ((TEditorItem_BlockContext *)ctx)->fBlockPix;
	TPageEditor_UnlocateItem(self, in_ctx_pix);
	block = TPageEditor_LocateItem(self, block_pix);
	relative = (block->fBlockFlag & SLIM_EDITOR_BLOCK_RELATIVE) ? slim_true : slim_false;
	TPageEditor_UnlocateItem(self, block_pix);
	if (!relative) {
		parent_ctx_pix = TPageEditor_ParentItem(self, in_ctx_pix);
		pix = TPageEditor_FirstChild(self, in_ctx_pix);
		while (pix != slim_pix_nil) {
			SLIM_ASSERT(TPageEditor_ItemTypeID(self, pix) == SLIM_EDITOR_TYPEID_CONTEXT ||
				TPageEditor_ItemTypeID(self, pix) == SLIM_EDITOR_TYPEID_BLOCKCONTEXT ||
				TPageEditor_ItemTypeID(self, pix) == SLIM_EDITOR_TYPEID_INLINECONTEXT ||
				TPageEditor_ItemTypeID(self, pix) == SLIM_EDITOR_TYPEID_FLOATCONTEXT);
			next_pix = TPageEditor_NextItem(self, pix);
			ctx = TPageEditor_LocateItem(self, pix);
			TPageEditor_UnchainItem(self, pix);
			TPageEditor_ChainContext(self, parent_ctx_pix, pix,
				ctx->fZOrder, ctx->fContextFlag & SLIM_EDITOR_CONTEXT_ZMASK, ctx->fElementPix, slim_false);
			TPageEditor_UnlocateItem(self, pix);
			pix = next_pix;
		}
		TPageEditor_RemoveItem(self, in_ctx_pix);
		block = TPageEditor_LocateItem(self, block_pix);
		block->fBlockFlag &= ~SLIM_EDITOR_BLOCK_BLOCKCONTEXT;
		if (block->fInfoEx != slim_pix_nil) {
			block_info_ex = TPageEditor_LocateItem(self, block->fInfoEx);
			left = block->fRect.fX - block_info_ex->fUnderhangWidth;
			right = block->fRect.fX + block->fRect.fWidth + block_info_ex->fOverhangWidth;
			top = block->fRect.fY - block_info_ex->fUnderhangHeight;
			bottom = block->fRect.fY + block->fRect.fHeight + block_info_ex->fOverhangHeight;
			TPageEditor_UnlocateItem(self, block->fInfoEx);
		} else {
			left = block->fRect.fX;
			right = block->fRect.fX + block->fRect.fWidth;
			top = block->fRect.fY;
			bottom = block->fRect.fY + block->fRect.fHeight;
		}
		TPageEditor_UnlocateItem(self, block_pix);
		ok = TPageEditor_PropagateHangs(self, block_pix, left, right, top, bottom);
	}
	return ok;
}
#endif /* CORE_BUG_0293503 */

static slim_bool
TPageEditor_AddInlineContextToInline(TPageEditor *self, slim_pix in_inline_pix, slim_int in_z_order, slim_int in_z_type,
		slim_decimal_fixed_point in_opacity, slim_bool *out_need_reformat)
{
	TEditorItem_Inline *inline_item;
	TEditorItem_Paragraph *para;
	TEditorItem_Line *line;
	TEditorItem_ContextBase *ctx;
	TTreeTraverse trav;
	slim_pix element_pix, ctx_pix, cur_ctx_pix, block_pix, para_pix, line_pix, pix, next_pix;
	slim_int type_id, para_x, para_y, left, right, underhang, overhang, dir;
	slim_bool need_reformat;

	*out_need_reformat = slim_false;
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_inline_pix) == SLIM_EDITOR_TYPEID_INLINE);
	inline_item = TPageEditor_LocateItem(self, in_inline_pix);
	element_pix = inline_item->fElement;
	para_pix = TPageEditor_AncestorParagraph(self, inline_item->fParagraphItem);
	TPageEditor_UnlocateItem(self, in_inline_pix);
	block_pix = TPageEditor_ParentItem(self, para_pix);
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, block_pix) == SLIM_EDITOR_TYPEID_BLOCK);
	cur_ctx_pix = TPageEditor_ParentContextOfPositioned(self, in_inline_pix);
	ctx_pix = TPageEditor_AddInlineContext(self, cur_ctx_pix, in_z_order, in_z_type, in_opacity,
		element_pix, block_pix, in_inline_pix, slim_false);
	if (ctx_pix == slim_pix_nil) {
		return slim_false;
	}
	inline_item = TPageEditor_LocateItem(self, in_inline_pix);
	inline_item->fInlineContext = ctx_pix;
	TPageEditor_UnlocateItem(self, in_inline_pix);
	TPageEditor_Inline_SetHasContext(self, in_inline_pix, slim_true);

	/* sibling contexts -> children contexts */
	if (in_z_type == SLIM_EDITOR_CONTEXT_Z_NONE) {
		pix = TPageEditor_FirstChild(self, cur_ctx_pix);
		while (pix != slim_pix_nil) {
			next_pix = TPageEditor_NextItem(self, pix);
			type_id = TPageEditor_ItemTypeID(self, pix);
			if ((pix != ctx_pix) &&
				(type_id == SLIM_EDITOR_TYPEID_CONTEXT || type_id == SLIM_EDITOR_TYPEID_BLOCKCONTEXT ||
				type_id == SLIM_EDITOR_TYPEID_INLINECONTEXT || type_id == SLIM_EDITOR_TYPEID_FLOATCONTEXT)) {
				ctx = TPageEditor_LocateItem(self, pix);
				if (TPageEditor_IsAncestorOf(self, element_pix, ctx->fElementPix)) {
					TPageEditor_UnchainItem(self, pix);
					TPageEditor_ChainContext(self, ctx_pix, pix,
						ctx->fZOrder, ctx->fContextFlag & SLIM_EDITOR_CONTEXT_ZMASK, ctx->fElementPix, slim_false);
				}
				TPageEditor_UnlocateItem(self, pix);
			}
			pix = next_pix;
		}
	}

	/* update TEditorItem_Inline::fInlineContext */
	TPageEditorTraverse_Initialize(&trav, in_inline_pix, SLIM_DOWN);
	TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
	for (;;) {
		if (TPageEditorTraverse_Visited(&trav, in_inline_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		if (dir == SLIM_DOWN) {
			SLIM_ASSERT(TPageEditor_ItemTypeID(self, pix) == SLIM_EDITOR_TYPEID_INLINE);
			inline_item = TPageEditor_LocateItem(self, pix);
			if (inline_item->fType->fVariantFlag & SLIM_EDITOR_INLINEVARIANT_HASCONTEXT) {
				TPageEditorTraverse_SkipDescendants(&trav);
			} else {
				inline_item->fInlineContext = ctx_pix;
			}
			TPageEditor_UnlocateItem(self, pix);
		}
	}

	/* update TEditorItem_InlineContext::fBoundRect */
	para = TPageEditor_LocateItem(self, para_pix);
	line_pix = TPageEditor_FirstChild(self, para->fLineList);
	para_x = para->fRect.fX;
	para_y = para->fRect.fY;
	TPageEditor_UnlocateItem(self, para_pix);
	while (line_pix != slim_pix_nil) {
		line = TPageEditor_LockItem(self, line_pix);
		TPageEditor_UpdateLineOutlineHangs(self, line, slim_pix_nil, para_x, para_y,
			&left, &right, &underhang, &overhang, &need_reformat);
		TPageEditor_UnlockItem(self, line_pix);
		if (need_reformat) {
			*out_need_reformat = slim_true;
			return slim_true;
		}
		line_pix = TPageEditor_NextItem(self, line_pix);
	}

	return slim_true;
}

#ifndef CORE_BUG_0293503
static void
TPageEditor_RemoveInlineContextFromInline(TPageEditor *self, slim_pix in_ctx_pix, slim_bool *out_need_reformat)
{
	TEditorItem_Inline *inline_item;
	TEditorItem_ContextBase *ctx;
	TEditorItem_InlineContext *inline_ctx, *parent_inline_ctx;
	TTreeTraverse trav;
	slim_pix inline_pix, parent_ctx_pix, pix, next_pix, parent_inline_pix, parent_inline_ctx_pix;
	slim_int dir;
	slim_bool relative;

	*out_need_reformat = slim_false;
	SLIM_ASSERT(TPageEditor_ItemTypeID(self, in_ctx_pix) == SLIM_EDITOR_TYPEID_INLINECONTEXT);
	ctx = TPageEditor_LocateItem(self, in_ctx_pix);
	inline_pix = ((TEditorItem_InlineContext *)ctx)->fInlinePix;
	TPageEditor_UnlocateItem(self, in_ctx_pix);
	inline_item = TPageEditor_LocateItem(self, inline_pix);
	relative = (inline_item->fType->fVariantFlag & SLIM_EDITOR_INLINEVARIANT_RELATIVE) ? slim_true : slim_false;
	TPageEditor_UnlocateItem(self, inline_pix);
	if (!relative) {
		parent_inline_pix = TPageEditor_ParentItem(self, inline_pix);
		if (parent_inline_pix != slim_pix_nil) {
			inline_item = TPageEditor_LocateItem(self, parent_inline_pix);
			parent_inline_ctx_pix = inline_item->fInlineContext;
			TPageEditor_UnlocateItem(self, parent_inline_pix);
		} else {
			parent_inline_ctx_pix = slim_pix_nil;
		}
		if (parent_inline_ctx_pix != slim_pix_nil) {
			inline_ctx = TPageEditor_LocateItem(self, in_ctx_pix);
			parent_inline_ctx = TPageEditor_LocateItem(self, parent_inline_ctx_pix);
			TRect_UnionRect(&parent_inline_ctx->fBoundRect, &inline_ctx->fBoundRect, &parent_inline_ctx->fBoundRect);
			TPageEditor_UnlocateItem(self, parent_inline_ctx_pix);
			TPageEditor_UnlocateItem(self, in_ctx_pix);
		}

		parent_ctx_pix = TPageEditor_ParentItem(self, in_ctx_pix);
		pix = TPageEditor_FirstChild(self, in_ctx_pix);
		while (pix != slim_pix_nil) {
			SLIM_ASSERT(TPageEditor_ItemTypeID(self, pix) == SLIM_EDITOR_TYPEID_CONTEXT ||
				TPageEditor_ItemTypeID(self, pix) == SLIM_EDITOR_TYPEID_BLOCKCONTEXT ||
				TPageEditor_ItemTypeID(self, pix) == SLIM_EDITOR_TYPEID_INLINECONTEXT ||
				TPageEditor_ItemTypeID(self, pix) == SLIM_EDITOR_TYPEID_FLOATCONTEXT);
			next_pix = TPageEditor_NextItem(self, pix);
			ctx = TPageEditor_LocateItem(self, pix);
			TPageEditor_UnchainItem(self, pix);
			TPageEditor_ChainContext(self, parent_ctx_pix, pix,
				ctx->fZOrder, ctx->fContextFlag & SLIM_EDITOR_CONTEXT_ZMASK, ctx->fElementPix, slim_false);
			TPageEditor_UnlocateItem(self, pix);
			pix = next_pix;
		}
		TPageEditor_RemoveItem(self, in_ctx_pix);
		TPageEditor_Inline_SetHasContext(self, inline_pix, slim_false);

		/* update TEditorItem_Inline::fInlineContext */
		TPageEditorTraverse_Initialize(&trav, inline_pix, SLIM_DOWN);
		for (;;) {
			if (TPageEditorTraverse_Visited(&trav, inline_pix, SLIM_UP))
				break;
			TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
			if (dir == SLIM_DOWN) {
				SLIM_ASSERT(TPageEditor_ItemTypeID(self, pix) == SLIM_EDITOR_TYPEID_INLINE);
				inline_item = TPageEditor_LocateItem(self, pix);
				if (inline_item->fType->fVariantFlag & SLIM_EDITOR_INLINEVARIANT_HASCONTEXT) {
					TPageEditorTraverse_SkipDescendants(&trav);
				} else {
					inline_item->fInlineContext = parent_inline_ctx_pix;
				}
				TPageEditor_UnlocateItem(self, pix);
			}
		}
	}
}
#endif /* CORE_BUG_0293503 */

slim_bool
#ifdef CORE_BUG_0293503
TPageEditor_AdjustOpacity(TPageEditor *self, slim_pix in_element_pix, slim_int *inout_effect)
#else
TPageEditor_AdjustOpacity(TPageEditor *self, slim_pix in_element_pix, slim_bool *out_need_reformat)
#endif /* CORE_BUG_0293503 */
{
	TEditorItem_ContextBase *ctx;
	TEditorItem_Inline *inline_item;
	slim_pix ctx_pix, box_pix, para_pix;
	slim_int bind_type, box_type, zindex, ztype;
	slim_bool adjusted_this, adjusted_others, skip_descendants;
	slim_decimal_fixed_point opacity;
	slim_bool ok = slim_true;
#ifdef CORE_BUG_0293503
	slim_bool need_reformat;
#endif

	box_type = TPageEditor_DetermineBoxType(self, in_element_pix);
	TPageEditor_ElementContextInfo(self, in_element_pix, box_type, &zindex, &ztype, &opacity);
	bind_type = TPageEditor_ElementBindType(self, in_element_pix);
	ctx_pix = TPageEditor_ElementZOrderContextPix(self, in_element_pix, bind_type, slim_true, &skip_descendants);
	if (ctx_pix != slim_pix_nil) {
		ctx = TPageEditor_LocateItem(self, ctx_pix);
		ctx->fOpacity = opacity;
		TPageEditor_UnlocateItem(self, ctx_pix);
		switch (TPageEditor_ItemTypeID(self, ctx_pix)) {
		case SLIM_EDITOR_TYPEID_BLOCKCONTEXT:
#ifndef CORE_BUG_0293503
			if (opacity == SLIM_STYLE_OPACITY_OPAQUE) {
				ok = TPageEditor_RemoveBlockContextFromBlock(self, ctx_pix, out_need_reformat);
			}
			break;
#endif /* CORE_BUG_0293503 */
		case SLIM_EDITOR_TYPEID_INLINECONTEXT:
			if (opacity == SLIM_STYLE_OPACITY_OPAQUE) {
#ifdef CORE_BUG_0293503
				*inout_effect = SLIM_STYLE_EFFECT_REPAGEMAKE;
#else
				TPageEditor_RemoveInlineContextFromInline(self, ctx_pix, out_need_reformat);

#endif /* CORE_BUG_0293503 */
			}
			break;
		default:
			TPageEditor_AdjustZOrderX(self, in_element_pix, zindex, ztype, slim_true, &adjusted_this, &adjusted_others, &skip_descendants);
			break;
		}
	} else if (opacity != SLIM_STYLE_OPACITY_OPAQUE) {
#ifdef CORE_BUG_0293503
		need_reformat = slim_false;
#endif /* CORE_BUG_0293503 */
		box_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
		switch (bind_type) {
		case SLIM_EDITOR_BIND_BLOCKIMAGE:
		case SLIM_EDITOR_BIND_BLOCKCANVAS:
		case SLIM_EDITOR_BIND_BLOCKEMBED:
		case SLIM_EDITOR_BIND_BLOCKPROG:
		case SLIM_EDITOR_BIND_BLOCKINPUT:
		case SLIM_EDITOR_BIND_BLOCKIMAGEINPUT:
		case SLIM_EDITOR_BIND_BLOCKIFRAME:
			inline_item = TPageEditor_LocateItem(self, box_pix);
			SLIM_ASSERT(inline_item->fType->fID == SLIM_EDITOR_TYPEID_INLINE);
			para_pix = TPageEditor_ParentItem(self, inline_item->fParagraphItem);
			TPageEditor_UnlocateItem(self, box_pix);
			box_pix = TPageEditor_ParentItem(self, para_pix);
			/* fall through */
		case SLIM_EDITOR_BIND_BLOCK:
		case SLIM_EDITOR_BIND_TABLE:
#ifdef CORE_BUG_0293503
			ok = TPageEditor_AddBlockContextToBlock(self, box_pix, zindex, ztype, opacity, &need_reformat);
#else
			ok = TPageEditor_AddBlockContextToBlock(self, box_pix, zindex, ztype, opacity, out_need_reformat);
#endif /* CORE_BUG_0293503 */
			break;
		case SLIM_EDITOR_BIND_MARQUEE:
		case SLIM_EDITOR_BIND_SCROLL:
			box_pix = TPageEditor_ParentItem(self, box_pix);
			box_pix = TPageEditor_ParentItem(self, box_pix);
			box_pix = TPageEditor_ParentItem(self, box_pix);
#ifdef CORE_BUG_0293503
			ok = TPageEditor_AddBlockContextToBlock(self, box_pix, zindex, ztype, opacity, &need_reformat);
#else
			ok = TPageEditor_AddBlockContextToBlock(self, box_pix, zindex, ztype, opacity, out_need_reformat);
#endif /* CORE_BUG_0293503 */
			break;
		case SLIM_EDITOR_BIND_INLINE:
		case SLIM_EDITOR_BIND_IMAGE:
		case SLIM_EDITOR_BIND_CANVAS:
		case SLIM_EDITOR_BIND_EMBED:
		case SLIM_EDITOR_BIND_PROG:
		case SLIM_EDITOR_BIND_INPUT:
		case SLIM_EDITOR_BIND_IMAGEINPUT:
		case SLIM_EDITOR_BIND_IFRAME:
#ifdef CORE_BUG_0293503
			ok = TPageEditor_AddInlineContextToInline(self, box_pix, zindex, ztype, opacity, &need_reformat);
#else
			ok = TPageEditor_AddInlineContextToInline(self, box_pix, zindex, ztype, opacity, out_need_reformat);
#endif /* CORE_BUG_0293503 */
			break;
		default:
			break;
		}
#ifdef CORE_BUG_0293503
		if (ok && need_reformat && *inout_effect < SLIM_STYLE_EFFECT_REFORMAT) {
			*inout_effect = SLIM_STYLE_EFFECT_REFORMAT;
		}
#endif /* CORE_BUG_0293503 */
	}
	return ok;
}

slim_bool
TPageEditor_HasInheritedOutlineSize(TPageEditor *self, slim_pix in_element_pix)
{
	TEditorItem_Element *element;
	TElementStyleReader reader;
	slim_bool inherit_found = slim_false;

	element = TPageEditor_LocateItem(self, in_element_pix);
	if (element->fType->fID == SLIM_EDITOR_TYPEID_TEXTNODE) {
		TPageEditor_UnlocateItem(self, in_element_pix);
		return slim_false;
	}

	TElementStyleReader_Locate(&reader, &element->fElementStyle, TPageEditor_ElementStyleClass(self));
	if (TElementStyleReader_IsInherit(&reader, SLIM_STYLE_NAME_OUTLINE_WIDTH) ||
		TElementStyleReader_IsInherit(&reader, SLIM_STYLE_NAME_OUTLINE_OFFSET)) {
		inherit_found = slim_true;
	}
	TElementStyleReader_Unlocate(&reader);
	TPageEditor_UnlocateItem(self, in_element_pix);

	return inherit_found;
}

static slim_int
TPageEditor_BlockOutlineExt(TPageEditor *self, slim_pix in_block_pix)
{
	TEditorStyle_BlockDisplayEx *disp_style_ex;
	slim_int outline_ext;

	disp_style_ex = TPageEditor_LocateBlockDisplayStyleEx(self, in_block_pix);
	if (disp_style_ex->fOutlineWidth > 0 && disp_style_ex->fOutlineWidth + disp_style_ex->fOutlineOffset > 0)
		outline_ext = disp_style_ex->fOutlineWidth + disp_style_ex->fOutlineOffset;
	else
		outline_ext = 0;
	TPageEditor_UnlocateBlockDisplayStyleEx(self, in_block_pix);

	return outline_ext;
}

static slim_int
TPageEditor_TableOutlineExt(TPageEditor *self, slim_pix in_table_pix)
{
	TEditorItem_Table *table;
	slim_int outline_ext;

	table = TPageEditor_LocateItem(self, in_table_pix);
	if (table->fDisplayStyle.fOutlineWidth > 0 && table->fDisplayStyle.fOutlineWidth + table->fDisplayStyle.fOutlineOffset > 0)
		outline_ext = table->fDisplayStyle.fOutlineWidth + table->fDisplayStyle.fOutlineOffset;
	else
		outline_ext = 0;
	TPageEditor_UnlocateItem(self, in_table_pix);
	return outline_ext;
}

static slim_bool
TPageEditor_UpdateTableOutlineHangs(TPageEditor *self, slim_pix in_block_pix, slim_bool *out_need_reformat)
{
	TEditorItem_Table *table;
	TEditorBlockInfoEx *block_info_ex;
	TEditorItemHangArg hang_arg;
	slim_pix table_pix, info_pix;
	slim_bool ok;
	slim_int outline_ext, left, right, top, bottom;

	table_pix = TPageEditor_FirstChild(self, in_block_pix);
	if (table_pix == slim_pix_nil)
		return slim_true; /* nothing to do */

	outline_ext = TPageEditor_TableOutlineExt(self, table_pix);
	table = TPageEditor_LockItem(self, table_pix);
	SLIM_ASSERT(table->fType->fID == SLIM_EDITOR_TYPEID_TABLE);

	/* prepare table's info ex */
	info_pix = table->fInfoEx;
	if (info_pix == slim_pix_nil) {
		if (outline_ext == 0) {
			TPageEditor_UnlockItem(self, table_pix);
			return slim_true; /* nothing to do */
		}
		info_pix = TPageEditor_NewEditorBlockInfoEx(self);
		if (info_pix == slim_pix_nil) {
			TPageEditor_UnlockItem(self, table_pix);
			return slim_false; /* memory error */
		}
		table->fInfoEx = info_pix;
	}

	/* update table's info ex */
	block_info_ex = TPageEditor_LockItem(self, info_pix);
	if (block_info_ex->fOverhangWidth <= outline_ext && block_info_ex->fUnderhangWidth <= outline_ext &&
			block_info_ex->fOverhangHeight <= outline_ext && block_info_ex->fUnderhangHeight <= outline_ext) {
		/* hang expanded */
		block_info_ex->fOverhangWidth = block_info_ex->fUnderhangWidth = outline_ext;
		block_info_ex->fOverhangHeight = block_info_ex->fUnderhangHeight = outline_ext;
	} else {
		/* hang shrinked */
		TPageEditor_RecalcTableHangs(self, table_pix);
	}

	/* copy table's hangs to parent block */
	ok = TPageEditor_SetBlockOverhangWidth(self, in_block_pix, block_info_ex->fOverhangWidth, &hang_arg);
	ok = ok && TPageEditor_SetBlockUnderhangWidth(self, in_block_pix, block_info_ex->fUnderhangWidth, &hang_arg);
	ok = ok && TPageEditor_SetBlockOverhangHeight(self, in_block_pix, block_info_ex->fOverhangHeight, &hang_arg);
	ok = ok && TPageEditor_SetBlockUnderhangHeight(self, in_block_pix, block_info_ex->fUnderhangHeight, &hang_arg);
	if (!ok) {
		TPageEditor_UnlockItem(self, info_pix);
		TPageEditor_UnlockItem(self, table_pix);
		return slim_false;
	}

	/* propagete block's hangs to ancestors */
	left = top = 0;
	right = table->fBoundRectWidth;
	bottom = table->fBoundRectHeight;
	if (block_info_ex->fUnderhangWidth > 0)
		left -= block_info_ex->fUnderhangWidth;
	if (block_info_ex->fOverhangWidth > 0)
		right += block_info_ex->fOverhangWidth;
	if (block_info_ex->fUnderhangHeight > 0)
		top -= block_info_ex->fUnderhangHeight;
	if (block_info_ex->fOverhangHeight > 0)
		bottom += block_info_ex->fOverhangHeight;
	ok = TPageEditor_PropagateHangs(self, in_block_pix, left, right, top, bottom);

	TPageEditor_UnlockItem(self, info_pix);
	TPageEditor_UnlockItem(self, table_pix);

	return ok;
}

static slim_bool
TPageEditor_UpdateTCaptionOutlineHangs(TPageEditor *self, slim_pix in_block_pix, slim_bool *out_need_reformat)
{
	TEditorItem_Block *block;
	TEditorBlockInfoEx *block_info_ex;
	TEditorItem_FloatBase *fb;
	TEditorItem_TCaption *tcap;
	slim_pix block_pix, fb_pix, tcap_pix;
	slim_bool ok = slim_false;
	slim_int left, right, top, bottom;

	*out_need_reformat = slim_false;
	block = TPageEditor_LocateItem(self, in_block_pix);
	SLIM_ASSERT(block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
	SLIM_ASSERT((block->fBlockType & SLIM_EDITOR_BOX_DISPLAYMASK) == SLIM_EDITOR_BOX_DISPLAY_TCAPTION);
	TPageEditor_UnlocateItem(self, in_block_pix);

	block_pix = in_block_pix;
	fb_pix = TPageEditor_ParentItem(self, block_pix); /* floatbase */
	tcap_pix = TPageEditor_ParentItem(self, fb_pix);  /* caption */
	block = TPageEditor_LocateItem(self, block_pix);
	fb = TPageEditor_LocateItem(self, fb_pix);
	tcap = TPageEditor_LocateItem(self, tcap_pix);
	left = tcap->fRect.fX + fb->fX + block->fRect.fX;
	right = left + block->fRect.fWidth;
	top = tcap->fRect.fY + fb->fY + block->fRect.fY;
	bottom = top + block->fRect.fHeight;
	if (block->fInfoEx != slim_pix_nil) {
		block_info_ex = TPageEditor_LocateItem(self, block->fInfoEx);
		left -= block_info_ex->fUnderhangWidth;
		right += block_info_ex->fOverhangWidth;
		top -= block_info_ex->fUnderhangHeight;
		bottom += block_info_ex->fOverhangHeight;
		TPageEditor_UnlocateItem(self, block->fInfoEx);
	}
	TPageEditor_UnlocateItem(self, tcap_pix);
	TPageEditor_UnlocateItem(self, fb_pix);
	TPageEditor_UnlocateItem(self, block_pix);

	ok = TPageEditor_PropagateHangs(self, block_pix, left, right, top, bottom);
	return ok;
}

static slim_bool
TPageEditor_UpdateTCellOutlineHangs(TPageEditor *self, slim_pix in_block_pix, slim_bool *out_need_reformat)
{
	TEditorItem_Block *block;
	TEditorBlockInfoEx *block_info_ex;
	TEditorItem_FloatBase *fb;
	TEditorItem_TCell *tcell;
	slim_pix block_pix, fb_pix, tcell_pix;
	slim_bool ok = slim_false;
	slim_int left, right, top, bottom;

	*out_need_reformat = slim_false;
	block = TPageEditor_LocateItem(self, in_block_pix);
	SLIM_ASSERT(block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
	SLIM_ASSERT((block->fBlockType & SLIM_EDITOR_BOX_DISPLAYMASK) == SLIM_EDITOR_BOX_DISPLAY_TCELL);
	TPageEditor_UnlocateItem(self, in_block_pix);

	block_pix = in_block_pix;
	fb_pix = TPageEditor_ParentItem(self, block_pix); /* floatbase */
	tcell_pix = TPageEditor_ParentItem(self, fb_pix); /* tcell */
	block = TPageEditor_LocateItem(self, block_pix);
	fb = TPageEditor_LocateItem(self, fb_pix);
	tcell = TPageEditor_LocateItem(self, tcell_pix);
	left = tcell->fRect.fX + fb->fX + block->fRect.fX;
	right = left + block->fRect.fWidth;
	top = tcell->fRect.fY + fb->fY + block->fRect.fY;
	bottom = top + block->fRect.fHeight;
	if (block->fInfoEx != slim_pix_nil) {
		block_info_ex = TPageEditor_LocateItem(self, block->fInfoEx);
		left -= block_info_ex->fUnderhangWidth;
		right += block_info_ex->fOverhangWidth;
		top -= block_info_ex->fUnderhangHeight;
		bottom += block_info_ex->fOverhangHeight;
		TPageEditor_UnlocateItem(self, block->fInfoEx);
	}
	TPageEditor_UnlocateItem(self, tcell_pix);
	TPageEditor_UnlocateItem(self, fb_pix);
	TPageEditor_UnlocateItem(self, block_pix);

	ok = TPageEditor_PropagateHangs(self, block_pix, left, right, top, bottom);
	return ok;
}

static slim_bool
TPageEditor_UpdateBlockOutlineHangs(TPageEditor *self, slim_pix in_block_pix, slim_bool *out_need_reformat)
{
	TEditorItem_Block *block;
	TEditorItemHangArg hang_arg;
	TEditorBlockInfoEx *block_info_ex;
	slim_pix block_pix;
	slim_bool ok = slim_false, is_scroll = slim_false;
	slim_int display_type, outline_ext, left, right, top, bottom;

	*out_need_reformat = slim_false;
	block = TPageEditor_LocateItem(self, in_block_pix);
	SLIM_ASSERT(block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
	display_type = block->fBlockType & SLIM_EDITOR_BOX_DISPLAYMASK;
	TPageEditor_UnlocateItem(self, in_block_pix);

	is_scroll = (display_type == SLIM_EDITOR_BOX_DISPLAY_SCELL || display_type == SLIM_EDITOR_BOX_DISPLAY_MCELL);
	if (is_scroll) {
		block_pix = TPageEditor_ParentItem(self, in_block_pix); /* floatbase */
		block_pix = TPageEditor_ParentItem(self, block_pix); /* scroll or marquee */
		block_pix = TPageEditor_ParentItem(self, block_pix); /* outer block */
	} else {
		block_pix = in_block_pix;
	}

	outline_ext = TPageEditor_BlockOutlineExt(self, block_pix);
	block = TPageEditor_LockItem(self, block_pix);
	if (block->fInfoEx == slim_pix_nil && outline_ext == 0) {
		ok = slim_true;
		goto cleanup; /* nothing to do */
	}

	ok = TPageEditor_SetBlockOverhangWidth(self, block_pix, outline_ext, &hang_arg);
	ok = ok && TPageEditor_SetBlockUnderhangWidth(self, block_pix, outline_ext, &hang_arg);
	ok = ok && TPageEditor_SetBlockOverhangHeight(self, block_pix, outline_ext, &hang_arg);
	ok = ok && TPageEditor_SetBlockUnderhangHeight(self, block_pix, outline_ext, &hang_arg);
	if (!ok)
		goto cleanup;

	if (!is_scroll) {
		if (hang_arg.fOverhangWidthDecreased || hang_arg.fUnderhangWidthDecreased ||
			hang_arg.fOverhangHeightDecreased || hang_arg.fUnderhangHeightDecreased) {
			ok = TPageEditor_RecalcBlockHangs(self, block_pix, &hang_arg);
			if (!ok)
				goto cleanup;
		}
	}

	SLIM_ASSERT(block->fInfoEx != slim_pix_nil);
	block_info_ex = TPageEditor_LocateItem(self, block->fInfoEx);
	left = block->fRect.fX - block_info_ex->fUnderhangWidth;
	right = block->fRect.fX + block->fRect.fWidth + block_info_ex->fOverhangWidth;
	top = block->fRect.fY - block_info_ex->fUnderhangHeight;
	bottom = block->fRect.fY + block->fRect.fHeight + block_info_ex->fOverhangHeight;
	TPageEditor_UnlocateItem(self, block->fInfoEx);

	ok = TPageEditor_PropagateHangs(self, block_pix, left, right, top, bottom);
cleanup:
	TPageEditor_UnlockItem(self, block_pix);
	return ok;
}

/* if you modify this function, please reflect the same change to TPageEditor_CheckOutlineHangs().*/
slim_bool
TPageEditor_UpdateOutlineHangs(TPageEditor *self, slim_pix in_element_pix, slim_bool *out_need_reformat)
{
	TEditorItem_Block *block;
	slim_pix box_pix, pix;
	slim_int type_id, display_type;
	slim_bool ok;

	*out_need_reformat = slim_false;
	box_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	if (box_pix == slim_pix_nil)
		return slim_true;

	type_id = TPageEditor_ItemTypeID(self, box_pix);
	if (type_id == SLIM_EDITOR_TYPEID_INLINE) {
		ok = TPageEditor_UpdateInlineOutlineHangs(self, box_pix, out_need_reformat);
	} else if (type_id == SLIM_EDITOR_TYPEID_BLOCK) {
		/* check if child element has outline-{width,offset}:inherit */
		pix = TPageEditor_FirstChild(self, in_element_pix);
		while (pix != slim_pix_nil) {
			if (TPageEditor_HasInheritedOutlineSize(self, pix)) {
				*out_need_reformat = slim_true;
				return slim_true;
			}
			pix = TPageEditor_NextItem(self, pix);
		}
		block = TPageEditor_LocateItem(self, box_pix);
		SLIM_ASSERT(block->fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
		display_type = (block->fBlockType & SLIM_EDITOR_BOX_DISPLAYMASK);
		TPageEditor_UnlocateItem(self, box_pix);
		if (display_type == SLIM_EDITOR_BOX_DISPLAY_TABLE) {
			ok = TPageEditor_UpdateTableOutlineHangs(self, box_pix, out_need_reformat);
		} else if (display_type == SLIM_EDITOR_BOX_DISPLAY_TCAPTION) {
			ok = TPageEditor_UpdateTCaptionOutlineHangs(self, box_pix, out_need_reformat);
		} else if (display_type == SLIM_EDITOR_BOX_DISPLAY_TCELL) {
			ok = TPageEditor_UpdateTCellOutlineHangs(self, box_pix, out_need_reformat);
		} else {
			ok = TPageEditor_UpdateBlockOutlineHangs(self, box_pix, out_need_reformat);
		}
	} else {
		SLIM_ASSERT(slim_false);
		ok = slim_true;
	}
	return ok;
}

/* if you modify this function, please reflect the same change to TPageEditor_UpdateOutlineHangs().*/
void
TPageEditor_CheckOutlineHangs(TPageEditor *self, slim_pix in_element_pix, slim_bool *out_need_reformat)
{
	slim_pix box_pix, pix;
	slim_int type_id;

	*out_need_reformat = slim_false;

	box_pix = TPageEditor_ElementBoxPix(self, in_element_pix);
	if (box_pix == slim_pix_nil)
		return;

	type_id = TPageEditor_ItemTypeID(self, box_pix);
	if (type_id == SLIM_EDITOR_TYPEID_INLINE) {
		TPageEditor_CheckInlineOutlineHangs(self, box_pix, out_need_reformat);
	} else if (type_id == SLIM_EDITOR_TYPEID_BLOCK) {
		/* check if child element has outline-{width,offset}:inherit */
		pix = TPageEditor_FirstChild(self, in_element_pix);
		while (pix != slim_pix_nil) {
			if (TPageEditor_HasInheritedOutlineSize(self, pix)) {
				*out_need_reformat = slim_true;
				return;
			}
			pix = TPageEditor_NextItem(self, pix);
		}
	} else {
		SLIM_ASSERT(slim_false);
	}
}

slim_bool
TPageEditor_IsAncestorOf(TPageEditor *self, slim_pix in_ancestor_pix, slim_pix in_descendant_pix)
{
	while(in_descendant_pix) {
		if (in_descendant_pix == in_ancestor_pix)
			return slim_true;
		in_descendant_pix = TPageEditor_ParentItem(self, in_descendant_pix);
	}
	return slim_false;
}

slim_bool
TPageEditor_ElementIsDescendantOfRoot(TPageEditor *self, slim_pix in_element_pix)
{
	if (TPageEditor_ElementBindType(self, in_element_pix) != SLIM_EDITOR_BIND_NONE)
		return slim_true;
	else if (TPageEditor_IsAncestorOf(self, self->fElementRoot, in_element_pix))
		return slim_true;
	else
		return slim_false;
}

void
TPageEditor_InlineRelativeOffsetToParagraph(TPageEditor *self, slim_pix in_inline_pix,
		slim_int *out_rdx, slim_int *out_rdy)
{
	slim_pix pix;
	TEditorItem_Inline *inline_item;
	slim_int rdx, rdy;
	TEditorStyle_InlineEx *style_ex;

	pix = in_inline_pix;
	rdx = 0; rdy = 0;
	while (pix != slim_pix_nil){
		inline_item = TPageEditor_LocateItem(self, pix);
		if (inline_item->fType->fVariantFlag & SLIM_EDITOR_INLINEVARIANT_RELATIVE) {
			if (inline_item->fStyleEx != slim_pix_nil) {
				style_ex = TPageEditor_LocateInlineStyleEx(self, pix);
				rdx += style_ex->fRelX;
				rdy += style_ex->fRelY;
				TPageEditor_UnlocateInlineStyleEx(self, pix);
			}
		}
		TPageEditor_UnlocateItem(self, pix);
		pix = TPageEditor_ParentItem(self, pix);
	}
	*out_rdx = rdx; *out_rdy = rdy;
}

void
TPageEditor_OffsetRectAsRelativeInline(TPageEditor *self, slim_pix in_inline_pix, TRect *inout_r)
{
	slim_int rdx, rdy;

	TPageEditor_InlineRelativeOffsetToParagraph(self, in_inline_pix, &rdx, &rdy);
	TRect_Offset(inout_r, rdx, rdy);
}
