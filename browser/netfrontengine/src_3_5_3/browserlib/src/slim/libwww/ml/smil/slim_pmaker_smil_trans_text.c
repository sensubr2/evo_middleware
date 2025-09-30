/*
	slim_pmaker_smil_trans_text.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_SMIL


/* ugh! only use partialy. we should use this value to all function */
struct TSMILPageEditorDraw_ {
	slim_opaque fAWSDC; /* TWWWPixelMap* */
	slim_char *fContentString;
	slim_char *fEditorContentString;
	slim_int fCharSet;
	TEditorItem_Inline *fInline;
	slim_pix fInlinePix;
	TEditorItem_Line *fLine;
	TEditorItem *fLeaf;
	slim_int fBlockX, fBlockY;
	slim_int fParaX, fParaY;
	slim_int fLeafX, fLeafY, fLeafWidth, fLeafHeight;
	slim_int fUnderhangWidth, fOverhangWidth;
	slim_int fMaxLineUnderhangHeight, fMaxLineOverhangHeight;
	SMILAWSDrawTextToPixelMapProc fAWSDrawTextToPixelMapProc;
};
typedef struct TSMILPageEditorDraw_ TSMILPageEditorDraw;


slim_bool
TSMILPageMaker_GetBackgroundColor(TSMILPageMaker *self, TSMILBox *in_box, TColor *out_color)
{
	TStyleTuple tuple;
	slim_pix editor_elem;

	tuple.uObject.fName = SLIM_STYLE_NAME_BACKGROUND_COLOR;
	editor_elem = in_box->uElement.fBase.fEditorElement;
	if (!editor_elem)
		return slim_false;
	TPageEditor_ReadStyle(TSMILPageMaker_Editor(self), editor_elem, &tuple);
	if (tuple.uObject.fEnum != SLIM_STYLE_ENUM_UNDEFINED && tuple.uObject.fEnum != SLIM_STYLE_ENUM_INHERIT) {
		if (tuple.uScalar.u.Color != SLIM_COLOR_TRANSPARENT) {
			*out_color = tuple.uScalar.u.Color;
			return slim_true;
		}
	}

	*out_color = TSMILPageMaker_GetRootLayoutBGColor(self);
	return slim_true;
}


static slim_int
TSMILPageMaker_ScreenPixelMapType(TSMILPageMaker *self)
{
	return TSMILPageMaker_PageDepot(self)->fClass->fWWWImageClass.fPixelMapTypeTo[SLIM_WWWPIXMAP_RGB32].fNativePixelMapType; /* ??? */
}


static slim_bool
TSMILPageMaker_WWWPixelMapInitializeCommon(TSMILPageMaker *self, TWWWPixelMap *out_pixmap, TRect *in_rect)
{
	TWWWPixelMap_Initialize(out_pixmap, &TSMILPageMaker_PageDepot(self)->fClass->fWWWPixelMapClassPool);
	TWWWPixelMap_SetType(out_pixmap, TSMILPageMaker_ScreenPixelMapType(self));
	TWWWPixelMap_SetSize(out_pixmap, in_rect->fWidth, in_rect->fHeight);
	if(!TWWWPixelMap_AllocPixels(out_pixmap)){
		TWWWPixelMap_Finalize(out_pixmap);
		return slim_false;
	}
	out_pixmap->fValidLines = in_rect->fHeight;
	out_pixmap->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;
	return slim_true;
}


slim_bool
TSMILPageMaker_WWWPixelMapInitializeWithFillColor(TSMILPageMaker *self, TWWWPixelMap *out_pixmap, TRect *in_rect, TColor in_color)
{
	TRect r;
	if(!TSMILPageMaker_WWWPixelMapInitializeCommon(self, out_pixmap, in_rect)){
		return slim_false;
	}
	TRect_SetRect(&r, in_rect);
	TRect_Offset0(&r);
	if(in_color == SLIM_COLOR_TRANSPARENT){
		TWWWPixelMap_FillRectTransp(out_pixmap, &r);
	}else {
		TWWWPixelMap_FillRect(out_pixmap, &r, SMILTransition_ReduceColor(in_color, out_pixmap->fPixelMapType));
	}
	return slim_true;
}


static slim_bool
TTextTransition_PrepareBackground(TSMILPageMaker *self, TSMILBox *in_box, TWWWPixelMap *out_map)
{
	TRect r;

	TSMILPageMaker_MediaGetRect(self, in_box, &r);
	TRect_Offset0(&r);
	if (!TSMILPageMaker_WWWPixelMapInitializeCommon(self, out_map, &r)) {
		return slim_false;
	}
	TWWWPixelMap_FillRectTransp(out_map, &r);
	return slim_true;
}


static slim_bool
TSMILPageMaker_WWWPixelMapInitializeWithDump(TSMILPageMaker *self, TWWWPixelMap *out_pixmap, TRect *in_rect)
{
	TRect r, bound;
	TPageLayout *layout;

	if(!TSMILPageMaker_WWWPixelMapInitializeCommon(self, out_pixmap, in_rect)){
		return slim_false;
	}

	layout = &(TSMILPageMaker_Pane(self)->fPageLayout);
	if (!TPageLayout_BoundRectWithMargin(layout, 0, &bound))
		return slim_false;
	TRect_IntersectRect(in_rect, &bound, &r);
	if(!TSMILPageMaker_DumpScreenToPixelMap(self, out_pixmap, &r)){
		TWWWPixelMap_Finalize(out_pixmap);
		return slim_false;
	}
	return slim_true;
}


static slim_bool
TTextTransition_PrepareForeground(TSMILPageMaker *self, TSMILBox *in_box, TWWWPixelMap *out_map)
{
	TRect r;

	TSMILPageMaker_MediaGetRect(self, in_box, &r);
	return TSMILPageMaker_WWWPixelMapInitializeWithDump(self, out_map, &r);
}


static slim_bool
TTextTransOut_PrepareForeground(TSMILPageMaker *self, TSMILBox *in_box, TWWWPixelMap *out_map)
{
	TRect r;
	TSMILPageMaker_MediaGetRect(self, in_box, &r);
	return TSMILPageMaker_WWWPixelMapInitializeWithDump(self, out_map, &r);
}


static slim_bool
TSMILPageMaker_WWWPixelMapInitializeWithTransp(TSMILPageMaker *self, TWWWPixelMap *out_pixmap, TRect *in_rect)
{
	TRect r;
	if(!TSMILPageMaker_WWWPixelMapInitializeCommon(self, out_pixmap, in_rect)){
		return slim_false;
	}
	TRect_SetRect(&r, in_rect);
	TRect_Offset0(&r);
	TWWWPixelMap_FillRectTransp(out_pixmap, &r);
	return slim_true;
}


static slim_bool
TTextTransOut_PrepareBackground(TSMILPageMaker *self, TSMILBox *in_box, TWWWPixelMap *out_map)
{
	TRect r;
	TSMILPageMaker_MediaGetRect(self, in_box, &r);
	return TSMILPageMaker_WWWPixelMapInitializeWithTransp(self, out_map, &r);
}


/* almost the same as TSMILPageMaker_InitStyle */
static slim_bool
TSMILPageMaker_TextBoxStyleInit(TSMILPageMaker *self, TElementStyle *out_style, slim_pix in_pix, TSMILBox *in_box, slim_bool in_hidden )
{
	TElementStyleInitializer style_init;
	TElementStyle empty_style;
	slim_int err;
	slim_pix result_style_pix;

	result_style_pix = slim_pix_nil;

	if(!styleInit_Init(self, &style_init, out_style, &empty_style, SLIM_STYLE_TYPE_BROWSER))
		return slim_false;

	if(!TSMILPageMaker_DefaultStyle(self, in_pix, in_box, &style_init, slim_false)){
		styleInit_End(self, &style_init, &empty_style);
		return slim_false;
	}

	/* ugh! dirty */
	if(!slim_false && (TSMILBox_TypeID(in_box) != SLIM_OUTLINE_TYPEID_ROOT)){
		err = TPageMaker_LookUpCSSStyle((TPageMaker*)self, in_pix, &result_style_pix);
		if (err == SLIM_E_NOMEM) {
			styleInit_End(self, &style_init, &empty_style);
			return slim_false;
		}
		if (err == SLIM_E_OK) {
			ElementStyle_Init_SetStyleType(&style_init, SLIM_STYLE_TYPE_DEFAULT);
			TSMILPageMaker_SetCSSStyleX(self, &style_init, result_style_pix, SLIM_CSS_STYLE_TYPE_DEFAULT);
			ElementStyle_Init_SetStyleType(&style_init, SLIM_STYLE_TYPE_USER);
			TSMILPageMaker_SetCSSStyleX(self, &style_init, result_style_pix, SLIM_CSS_STYLE_TYPE_USER);
		}
	}

	ElementStyle_Init_SetStyleType(&style_init, SLIM_STYLE_TYPE_MLATTR);
	if(!TSMILPageMaker_AttrStyle(self, in_pix, in_box, &style_init, slim_false)){
		styleInit_End(self, &style_init, &empty_style);
		return slim_false;
	}
	if(in_hidden) {
		ElementStyle_Init_SetStyleType(&style_init, SLIM_STYLE_TYPE_BROWSER);
		ElementStyle_Init_AddEnum(&style_init, SLIM_STYLE_NAME_VISIBILITY, SLIM_FLAG_NONE, SLIM_STYLE_ENUM_HIDDEN);
	}

	if(!slim_false && (TSMILBox_TypeID(in_box) != SLIM_OUTLINE_TYPEID_ROOT)) {
		ElementStyle_Init_SetStyleType(&style_init, SLIM_STYLE_TYPE_AUTHOR);
		TSMILPageMaker_SetCSSStyleX(self, &style_init, result_style_pix, SLIM_CSS_STYLE_TYPE_AUTHOR);
	}
	if (!TPageDepot_IsInvalidCSSStyle(&self->fBase.fPane->fPageDepot, result_style_pix)) {
		TCSSDict_ReduceLookupEntry(&self->fBase.fPane->fPageDepot.fCSSParser.fDict, result_style_pix);
	}

	return styleInit_End(self, &style_init, &empty_style);
}

slim_pix
TSMILPageMaker_DummyImageElementPix(TSMILPageMaker *self, slim_pix in_box_pix)
{
	TSMILBox *box;
	slim_pix ctx_pix;
	TTransitionTextCtx *ctx;
	slim_pix dummy_elem_pix;

	box = TSMILPageMaker_LocateItem(self, in_box_pix);
	SLIM_ASSERT(TSMILBox_IsTransitioning(box));
	SLIM_ASSERT(TSMILBox_IsTextMedia(box));
	ctx_pix = box->uMediaElement.fTransitionCtxPix;
	ctx = TSMILPageMaker_LocateItem(self, ctx_pix);
	dummy_elem_pix = ctx->fMediaBoxPix;
	TSMILPageMaker_UnlocateItem(self, ctx_pix);
	TSMILPageMaker_UnlocateItem(self, in_box_pix);

	return dummy_elem_pix;
}

extern slim_bool TSMILPageMaker_GetTupleByAttrID(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, slim_int in_id, TStyleTuple *out_tuple);

/* This fuction is critical. If this function return slim_false, then we must finish the page */
static slim_bool
TSMILPageMaker_TextTransitionCtxAppendDummyImage(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TTransitionTextCtx *in_ctx)
{
	TPageEditor *editor = TSMILPageMaker_Editor(self);
	TElementStyle style;
	slim_pix parent_pix;
	slim_bool ok;

	SLIM_ASSERT(in_ctx->fPageImagePix);

	if(!TSMILPageMaker_TextBoxStyleInit(self, &style, in_pix, in_box, slim_false))
		return slim_false;
	parent_pix = TPageEditor_ParentItem(editor, in_box->uElement.fBase.fEditorElement);
	in_ctx->fMediaBoxPix = slim_pix_nil;

	editor->fEditorFlag |= SLIM_EDITOR_NEEDCHECKCONTEXT;

	ok = TPageEditor_AppendElement(editor, parent_pix, &self->fBase.fBeforeThis, slim_pix_nil, &style, &in_ctx->fMediaBoxPix);
	TElementStyle_Tidy(&style, TSMILPageMaker_ElementStyleClass(self));
	if(!ok)
		goto exit;

	ok = TSMILPageMaker_InitImageElementStyle(self, in_pix, in_box, &style);
	if(!ok)
		goto exit;

	in_ctx->fImageElemPix = slim_pix_nil;
	ok = TPageEditor_AppendImageElement(editor, in_ctx->fMediaBoxPix, &self->fBase.fBeforeThis, &style, in_ctx->fPageImagePix, &in_ctx->fImageElemPix);
	TElementStyle_Tidy(&style, TSMILPageMaker_ElementStyleClass(self));
	if(!ok)
		goto exit;

	ok = TPageEditor_AppendCloseElement(editor, &self->fBase.fBeforeThis, in_ctx->fMediaBoxPix);
	if(!ok)
		goto exit;

	/* copy left and top style from original text */
	{
		TStyleTuple tuple;
		if (TSMILPageMaker_GetTupleByAttrID(self, in_pix, in_box, SLIM_TKID_SMILAT_left, &tuple)) {
			TPageEditor_ChangeStyleNoFlush(editor, in_ctx->fMediaBoxPix, &tuple);
		}
		if (TSMILPageMaker_GetTupleByAttrID(self, in_pix, in_box, SLIM_TKID_SMILAT_top, &tuple)) {
			TPageEditor_ChangeStyleNoFlush(editor, in_ctx->fMediaBoxPix, &tuple);
		}
		if (TSMILPageMaker_GetTupleByAttrID(self, in_pix, in_box, SLIM_TKID_SMILAT_width, &tuple)) {
			TPageEditor_ChangeStyleNoFlush(editor, in_ctx->fMediaBoxPix, &tuple);
		}
		if (TSMILPageMaker_GetTupleByAttrID(self, in_pix, in_box, SLIM_TKID_SMILAT_height, &tuple)) {
			TPageEditor_ChangeStyleNoFlush(editor, in_ctx->fMediaBoxPix, &tuple);
		}
	}
exit:
	editor->fEditorFlag &= ~SLIM_EDITOR_NEEDCHECKCONTEXT;
	return ok;
}


static slim_pix
TSMILPageEditor_MediaBoxFloatBase(TPageEditor *self, slim_pix in_mediabox_pix)
{
	TEditorItem *editor_item;
	slim_pix res;
	editor_item = TPageEditor_LocateItem(self, in_mediabox_pix);
	res = TPageEditor_ParentItem(self, editor_item->uElement.fBox);
	TPageEditor_UnlocateItem(self, in_mediabox_pix);
	return res;
}

/* clone TWWWPixelMap */
static slim_pix
TPageDepot_NewDummyPageImageWithWWWPixelMap(TPageDepot *self, TWWWPixelMap *in_map)
{
	slim_pix page_image_pix, incl_pix;
	TDummyPageImage *dummy_page_image;
	TPageImage *page_image;
	TWWWPixelMap *map;

	incl_pix = TPageDepot_NewDummyImageIncl(self, in_map->fWidth, in_map->fHeight);
	if(!incl_pix)
		return slim_pix_nil;

	page_image_pix = TPageDepot_NewItem(self, sizeof(TDummyPageImage));
	if(!page_image_pix){
		TPageDepot_RemoveItem(self, incl_pix);
		return slim_pix_nil;
	}

	TPageDepot_ChainChildLast(self, incl_pix, page_image_pix);

	dummy_page_image = TPageDepot_LockItem(self, page_image_pix);
	dummy_page_image->fPrepared = slim_true;
	dummy_page_image->fInclPix = incl_pix;

	page_image = &dummy_page_image->fBase;
	page_image->fPageImageType = SLIM_PAGEIMAGE_NORMAL;
	page_image->fPageImageFlag = SLIM_FLAG_NONE;
	page_image->fImageElement = slim_pix_nil;
	page_image->fAltText = slim_nil;
	page_image->fDocWidth = in_map->fWidth;
	page_image->fDocHeight = in_map->fHeight;

	page_image->fImage = WWWImage_New(&self->fClass->fWWWImageClass);
	if(!page_image->fImage){
		TPageDepot_UnlockItem(self, page_image_pix);
		TPageDepot_RemoveItem(self, page_image_pix);
		return slim_pix_nil;
	}
	/* ugh! similar to slim_pmaker_smil_transition.c:TPageDepot_InitPixmap */
	if(!TWWWImage_AppendFirstFrame(page_image->fImage, SLIM_WWWIMAGE_SRC_ARGB32, in_map->fWidth, in_map->fHeight)){
		TWWWImage_Delete(page_image->fImage);
		TPageDepot_UnlockItem(self, page_image_pix);
		TPageDepot_RemoveItem(self, page_image_pix);
		return slim_pix_nil;
	}
	map = TWWWImage_LockPixelMap(page_image->fImage, 0);
	map->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;
	TWWWImage_UnlockPixelMap(page_image->fImage, 0);
	
	if(!TWWWImage_Optimize(page_image->fImage)){
		TWWWImage_Delete(page_image->fImage);
		TPageDepot_UnlockItem(self, page_image_pix);
		TPageDepot_RemoveItem(self, page_image_pix);
		return slim_pix_nil;
	}

	map = TWWWImage_LockPixelMap(page_image->fImage, 0);
	TWWWPixelMap_CopyAllToSameType(in_map, map);
	TWWWImage_UnlockPixelMap(page_image->fImage, 0);

	TPageDepot_UnlockItem(self, page_image_pix);
	
	return page_image_pix;
}


static void TSMILPageEditor_DrawFloatBaseToPixelMap(TPageEditor *self, slim_pix in_pix, TWWWPixelMap *inout_pixelmap, TSMILPageMaker *in_maker);

static slim_int
TSMILPageMaker_TextTransitionPrepareProgress(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box, slim_pix in_ctx_pix, TTransitionCtx *in_ctx)
{
	slim_pix floatbase_pix;
	TTransitionImageCtx *img_ctx = (TTransitionImageCtx *)in_ctx;
	TTransitionTextCtx *text_ctx = (TTransitionTextCtx *)in_ctx;
	TPageEditor *editor = TSMILPageMaker_Editor(self);
	TSMILBox *target_box;

	if (!TSMILPageMaker_Class(self)->fAWSDrawTextToPixelMapProc) {
		return SLIM_POLL_ERROR;
	}

	target_box = TSMILPageMaker_LockItem(self, img_ctx->fBase.fOutlinePix);
	if (TSMILPageMaker_TransitionNeedDumpedBackground(self, img_ctx->fBase.fTransitionPix)) {
		if (TSMILPageMaker_HasBackgroundImage(self, img_ctx->fBase.fOutlinePix, target_box)) {
			if (!TSMILPageMaker_IsBGImageDecoded(self, img_ctx->fBase.fOutlinePix, target_box)) {
				TSMILPageMaker_UnlockItem(self, img_ctx->fBase.fOutlinePix);
				return SLIM_POLL_CONTINUE;
			}
		}
	}
	TSMILPageMaker_UnlockItem(self, img_ctx->fBase.fOutlinePix);

	if(!TTextTransition_PrepareForeground(self, in_box, &img_ctx->fForeground))
		return SLIM_POLL_ERROR;

	if(!TTextTransition_PrepareBackground(self, in_box, &img_ctx->fBase.fBackground)){
		TWWWPixelMap_Finalize(&img_ctx->fForeground);
		return SLIM_POLL_ERROR;
	}
	
	floatbase_pix = TSMILPageEditor_MediaBoxFloatBase(editor, in_box->uElement.fBase.fEditorElement);
	TSMILPageEditor_DrawFloatBaseToPixelMap(editor, floatbase_pix, &img_ctx->fForeground, self);

	text_ctx->fPageImagePix = TPageDepot_NewDummyPageImageWithWWWPixelMap(TSMILPageMaker_PageDepot(self), &img_ctx->fBase.fBackground);
	if(!text_ctx->fPageImagePix){
		TWWWPixelMap_Finalize(&img_ctx->fForeground);
		TWWWPixelMap_Finalize(&img_ctx->fBase.fBackground);
		return SLIM_POLL_ERROR;
	}

	TransitionImageCtx_SetFG(img_ctx);
	TransitionImageCtx_SetBG(img_ctx);

	if(!TSMILPageMaker_TextTransitionCtxAppendDummyImage(self, in_box_pix, in_box, text_ctx)){
		TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
		return SLIM_POLL_ERROR;
	}

	TSMILPageMaker_NeedFormatAll(self);

	/* already format all */
	SLIM_DP(("text prepare"));
	return SLIM_POLL_DONE;
}


static slim_int
TSMILPageMaker_TextTransOutPrepareProgress(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box, slim_pix in_ctx_pix, TTransitionCtx *in_ctx)
{
	TTransitionImageCtx *img_ctx = (TTransitionImageCtx *)in_ctx;
	TTransitionTextCtx *text_ctx = (TTransitionTextCtx *)in_ctx;

	if(!TTextTransOut_PrepareForeground(self, in_box, &img_ctx->fForeground))
		return SLIM_POLL_ERROR;

	if(!TTextTransOut_PrepareBackground(self, in_box, &img_ctx->fBase.fBackground)){
		TWWWPixelMap_Finalize(&img_ctx->fForeground);
		return SLIM_POLL_ERROR;
	}
	

	text_ctx->fPageImagePix = TPageDepot_NewDummyPageImageWithWWWPixelMap(TSMILPageMaker_PageDepot(self), &img_ctx->fForeground);
	if(!text_ctx->fPageImagePix){
		TWWWPixelMap_Finalize(&img_ctx->fForeground);
		TWWWPixelMap_Finalize(&img_ctx->fBase.fBackground);
		return SLIM_POLL_ERROR;
	}

	TransitionImageCtx_SetFG(img_ctx);
	TransitionImageCtx_SetBG(img_ctx);

	if(!TSMILPageMaker_TextTransitionCtxAppendDummyImage(self, in_box_pix, in_box, text_ctx)){
		TSMILPageMaker_SetError(self, SLIM_FLAG_NONE);
		return SLIM_POLL_ERROR;
	}

	if (!TPageEditor_HideBox(TSMILPageMaker_Editor(self), in_box->uElement.fBase.fEditorElement)) {
		TSMILPageMaker_SetError(self, SLIM_SMILMAKER_ERROR_NOMEM);
	}

	TSMILPageMaker_NeedFormatAll(self);

	/* already format all */
	SLIM_DP(("text prepare"));
	return SLIM_POLL_DONE;
}


static slim_int
TTransitionTextCtx_TransOutOne(TTransitionCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_int in_cur_percent)
{
	TRect view_rect;
	TWWWImage image;
	TWWWPixelMap *editor_pix_map;
	iTWWWImage *i_image;
	TTransitionTextCtx *text_ctx = (TTransitionTextCtx*)self;
	TTransitionImageCtx *img_ctx = (TTransitionImageCtx *)self;
	slim_int type, subtype;
	TColor fadeColor;
	TTransitionUpdateRegion update_region;

	image = TPageDepot_PageImageToWWWImage(TSMILPageMaker_PageDepot(in_maker), text_ctx->fPageImagePix);
	if(!image){
		SLIM_ASSERT_MSG(slim_false, "what's going on?");
		return SLIM_E_OK;
	}
	if(self->fPrevPercent == 0){
		if(!TWWWImage_Optimize(image))
			return SLIM_E_GENERIC;
	}


	i_image = TWWWImage_Lock(image);
	editor_pix_map = TWWWImage_LockPixelMap(image, i_image->fCurFrame);

	TSMILPageMaker_PeekTypeSubType(in_maker, &img_ctx->fBase, &type, &subtype);
	TSMILPageMaker_PeekFadeColor(in_maker, &img_ctx->fBase, &fadeColor);
	TransOutOneCore(type, subtype, fadeColor, &img_ctx->fForeground, &img_ctx->fBase.fBackground, editor_pix_map,  img_ctx->fBase.fPrevPercent, in_cur_percent, &update_region);

	TWWWImage_UnlockPixelMap(image, i_image->fCurFrame);
	TWWWImage_Unlock(image);

#ifdef SLIM_CONFIG_SMIL_OPTIMIZE_INVAL_RECT
	{
		slim_int i;
		TRect inval_rect;

		if (update_region.fNumRects == 0) {
			return SLIM_E_OK;
		}
		TPageEditor_MediaBoxGetRect(TSMILPageMaker_Editor(in_maker), text_ctx->fMediaBoxPix, &view_rect);

		for (i = 0; i < update_region.fNumRects; i++) {
			TRect_SetRect(&inval_rect, &update_region.fRect[i]);
			TRect_Offset(&inval_rect, view_rect.fX, view_rect.fY);
			TBrowserPane_AWSInvalRect(TSMILPageMaker_Pane(in_maker), &inval_rect);
		}
	}
#else
	TPageEditor_MediaBoxGetRect(TSMILPageMaker_Editor(in_maker), text_ctx->fMediaBoxPix, &view_rect);
	TBrowserPane_AWSInvalRect(TSMILPageMaker_Pane(in_maker), &view_rect);
#endif

	return SLIM_E_OK;
}


static void
TTransitionTextCtx_Finalize(TTransitionCtx *in_ctx, TSMILPageMaker *in_maker)
{
	TStyleTuple_Scalar tuple;
	TTransitionTextCtx *text_ctx = (TTransitionTextCtx *)in_ctx;
	TTransitionImageCtx *img_ctx = (TTransitionImageCtx *)in_ctx;
	slim_pix editor_pix;
	TEditorItem *editor_box;
	TSMILBox *box;
	TPageEditor *editor;

	SLIM_DP(("text transIn done"));

	editor = TSMILPageMaker_Editor(in_maker);

	if(text_ctx->fBase.fBase.fOutlinePix){
		box = TSMILPageMaker_LocateItem(in_maker, text_ctx->fBase.fBase.fOutlinePix);
		editor_pix = box->uElement.fBase.fEditorElement;
		TSMILPageMaker_UnlocateItem(in_maker, text_ctx->fBase.fBase.fOutlinePix);
		if(!editor_pix){
			TSMILPageMaker_SetError(in_maker, SLIM_SMILMAKER_ERROR_NOMEM);
		}else {
			SLIM_ASSERT(in_ctx->fPrevPercent >= 0 && in_ctx->fPrevPercent <= 100);
			TStyleTuple_Tidy((TStyleTuple*)&tuple);
			tuple.fType = SLIM_STYLE_TUPLE_ENUM;
			tuple.fFlag = SLIM_FLAG_NONE;
			tuple.fName = SLIM_STYLE_NAME_VISIBILITY;
			tuple.fEnum = SLIM_STYLE_ENUM_VISIBLE;
			if(!TPageEditor_ChangeStyleNoFlush(editor, editor_pix, &tuple)) {
				TSMILPageMaker_SetError(in_maker, SLIM_SMILMAKER_ERROR_NOMEM);
			}
		}
	}

	if (text_ctx->fMediaBoxPix) {
		if (!TPageEditor_HideBox(editor, text_ctx->fMediaBoxPix)) {
			TSMILPageMaker_SetError(in_maker, SLIM_SMILMAKER_ERROR_NOMEM);
		}
	}
	if(TransitionImageCtx_HaveFG(img_ctx)){
		SLIM_ASSERT(TransitionImageCtx_HaveBG(img_ctx));
		TWWWPixelMap_Finalize(&img_ctx->fForeground);
	}
	if(TransitionImageCtx_HaveBG(img_ctx)){
		TWWWPixelMap_Finalize(&img_ctx->fBase.fBackground);
	}
	if(text_ctx->fPageImagePix){
		editor_pix = TPageDepot_DeleteDummyPageImage(TSMILPageMaker_PageDepot(in_maker), text_ctx->fPageImagePix);
		TSMILPageMaker_NeedFormatAll(in_maker);
		if(editor_pix){
			editor_box = TPageEditor_LocateItem(editor, editor_pix);
			editor_box->uImage.fPageImage = in_maker->fNullPageImage;
			TPageEditor_UnlocateItem(editor, editor_pix);
		}
	}

	if (text_ctx->fImageElemPix) {
		TPageEditor_DeleteBox(editor, text_ctx->fImageElemPix);
		text_ctx->fImageElemPix = slim_pix_nil;
	}
	if (text_ctx->fMediaBoxPix) {
		TPageEditor_DeleteBox(editor, text_ctx->fMediaBoxPix);
		text_ctx->fMediaBoxPix = slim_pix_nil;
	}
}


static void
TTransOutTextCtx_Finalize(TTransitionCtx *in_ctx, TSMILPageMaker *in_maker)
{
	TTransitionTextCtx *text_ctx = (TTransitionTextCtx *)in_ctx;
	TTransitionImageCtx *img_ctx = (TTransitionImageCtx *)in_ctx;
	slim_pix editor_pix;
	TEditorItem *editor_box;
	TPageEditor *editor;
	SLIM_D(TSMILBox *box);

	SLIM_DP(("text transOut done"));

	editor = TSMILPageMaker_Editor(in_maker);
#ifdef SLIM_CONFIG_DEBUG
	if(text_ctx->fBase.fBase.fOutlinePix){
		box = TSMILPageMaker_LockItem(in_maker, text_ctx->fBase.fBase.fOutlinePix);
		if(TSMILBox_StateActive(box) && !TSMILPageMaker_IsMinTimerRegistered(in_maker, text_ctx->fBase.fBase.fOutlinePix)){
			SLIM_ASSERT(TSMILBox_StateActive(box));
			SLIM_ASSERT(TSMILBox_Appearance(box) == SLIM_E_SMIL_APPEARANCE_ACTING);
		}
		TSMILPageMaker_UnlockItem(in_maker, text_ctx->fBase.fBase.fOutlinePix);
	}
#endif

	if(TransitionImageCtx_HaveFG(img_ctx)){
		SLIM_ASSERT(TransitionImageCtx_HaveBG(img_ctx));
		TWWWPixelMap_Finalize(&img_ctx->fForeground);
	}
	if(TransitionImageCtx_HaveBG(img_ctx)){
		TWWWPixelMap_Finalize(&img_ctx->fBase.fBackground);
	}
	if (text_ctx->fMediaBoxPix) {
		if(!TPageEditor_HideBox(editor, text_ctx->fMediaBoxPix)){
			TSMILPageMaker_SetError(in_maker, SLIM_SMILMAKER_ERROR_NOMEM);
			return ;
		}
	}
	if(text_ctx->fPageImagePix){
		editor_pix = TPageDepot_DeleteDummyPageImage(TSMILPageMaker_PageDepot(in_maker), text_ctx->fPageImagePix);
		TSMILPageMaker_NeedFormatAll(in_maker);
		if(editor_pix){
			editor_box = TPageEditor_LocateItem(editor, editor_pix);
			editor_box->uImage.fPageImage = in_maker->fNullPageImage;
			TPageEditor_UnlocateItem(editor, editor_pix);
		}
	}

	if (text_ctx->fImageElemPix) {
		TPageEditor_DeleteBox(editor, text_ctx->fImageElemPix);
		text_ctx->fImageElemPix = slim_pix_nil;
	}
	if (text_ctx->fMediaBoxPix) {
		TPageEditor_DeleteBox(editor, text_ctx->fMediaBoxPix);
		text_ctx->fMediaBoxPix = slim_pix_nil;
	}
}


static slim_pix
TransOutTextCtx_New(TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_pix in_trans_pix)
{
	slim_pix pix;
	TTransitionTextCtx *ctx;
	pix = TSMILPageMaker_NewItem(in_maker, sizeof(TTransitionTextCtx));
	if(!pix)
		return slim_pix_nil;
	ctx = TSMILPageMaker_LocateItem(in_maker, pix);
	ctx->fBase.fBase.fOutlinePix = in_pix;
	TTransitionCtx_BaseInitialize(&ctx->fBase.fBase, in_trans_pix, in_maker,
		SLIM_E_SMIL_TRANS_CTX_IMAGE, 
		TTransitionTextCtx_TransOutOne, TSMILPageMaker_TextTransOutPrepareProgress,
		TTransOutTextCtx_Finalize);
	TSMILPageMaker_UnlocateItem(in_maker, pix);
	return pix;
}


slim_bool
TSMILPageMaker_StartTransOutText(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box)
{
	slim_pix transition_pix;

	transition_pix = TSMILPageMaker_SearchTransitionPix(self, in_box_pix, in_box, SLIM_TKID_SMILAT_transOut);
	SLIM_ASSERT(transition_pix);

	in_box->uMediaElement.fTransitionCtxPix =
		TransOutTextCtx_New(self, in_box_pix, in_box, transition_pix);

	if(!in_box->uMediaElement.fTransitionCtxPix){
		return slim_true; /* ignore */
	}

	if(!TSMILPageMaker_StartTransition(self, in_box_pix, in_box)){
		/* you mustn't delete fTrancitionCtxPix */
		TSMILPageMaker_RemoveItem(self, in_box->uMediaElement.fTransitionCtxPix);
		return slim_true;
	}

	return slim_true;
}


TColor
SMILTransition_ReduceColor(TColor in_color, slim_int in_to_type)
{
	switch (in_to_type) {
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_RGB16MASK:
		return (((in_color & 0x00f80000) >> 8) | ((in_color & 0x0000fc00) >> 5) | ((in_color & 0x000000f8) >> 3));
		break;
	case SLIM_WWWPIXMAP_ARGB16:
	case SLIM_WWWPIXMAP_SPECIAL16:
	case SLIM_WWWPIXMAP_SPECIAL16MASK:
		return (((in_color & 0x00f80000) >> 9) | ((in_color & 0x0000f800) >> 6) | ((in_color & 0x000000f8) >> 3));
	case SLIM_WWWPIXMAP_RGAB16:
		return (((in_color & 0x00f80000) >> 8) | ((in_color & 0x0000f800) >> 5) | ((in_color & 0x000000f8) >> 3)) | (1 << 5);
	case SLIM_WWWPIXMAP_RGB32:
		return (in_color & 0x00ffffff);
	case SLIM_WWWPIXMAP_ARGB32:
	case SLIM_WWWPIXMAP_SPECIAL32:
	case SLIM_WWWPIXMAP_SPECIAL32MASK:
		return in_color;
	default:
		SLIM_ASSERT(slim_false);
		return in_color;
	}
}


static void
TBrowserPane_AWSFillRectToPixelMap(TBrowserPane *self, slim_opaque in_dc, TRect *in_r, TColor in_color)
{
	TWWWPixelMap *map = (TWWWPixelMap *)in_dc;
	TColor color = SMILTransition_ReduceColor(in_color, map->fPixelMapType);
	TRect map_r, r;

	TRect_SetXYWH(&map_r, 0, 0, map->fWidth, map->fHeight);
	TRect_IntersectRect(in_r, &map_r, &r);
	TWWWPixelMap_FillRect(map, &r, color);
}


static void
TSMILPageEditor_DrawText(TPageEditor *self, TSMILPageEditorDraw *in_cookie, slim_char *in_s, slim_int in_len)
{
	TEditorStyle_InlineEx *style_ex;
	TEditorStyle_InlineDisplayEx *disp_style_ex;
	TRect r;
	TColor text_color, bg_color, line_through_color;

	if (in_len <= 0)
		return;
	if (in_cookie->fInline->fDisplayStyle.fTextDecor & SLIM_STYLE_TEXTDECOR_FOCUSED){
		/* Ugh! config */
		text_color = SLIM_COLOR_WHITE;
		bg_color = SLIM_COLOR_BLUE;
		if(self->fClass->fGetFocusColor){
			self->fClass->fGetFocusColor(self, in_cookie->fInlinePix, &text_color, &bg_color);
		}
		TRect_SetXYWH(&r, in_cookie->fLeafX, in_cookie->fLeafY, in_cookie->fLeafWidth, in_cookie->fLeafHeight);
		TBrowserPane_AWSFillRectToPixelMap(self->fPane, in_cookie->fAWSDC, &r, bg_color);
	}else{
		text_color = in_cookie->fInline->fDisplayStyle.fColor;
	}
	if (!(in_cookie->fInline->fDisplayStyle.fTextDecor & SLIM_STYLE_TEXTDECOR_BLINK)
			|| (in_cookie->fInline->fDisplayStyle.fTextDecor & SLIM_STYLE_TEXTDECOR_BLINKSTOP)
			|| !(TPageEditor_PageDepot(self)->fFlag & SLIM_DEPOT_BLINKOFF)
			|| (self->fPane->fBrowserWindow->fWindowFlag & SLIM_BRWIN_FLAG_BATCHMODE)){
		/* underline */
		if (in_cookie->fInline->fDisplayStyle.fUnderlineColor != SLIM_COLOR_TRANSPARENT){
			SLIM_ASSERT(in_cookie->fInline->fDisplayStyle.fTextDecor & SLIM_STYLE_TEXTDECOR_UNDERLINE);
			TRect_SetXYWH(&r, in_cookie->fLeafX, in_cookie->fLeafY + in_cookie->fLeafHeight - 1,
				in_cookie->fLeafWidth, 1);
			TBrowserPane_AWSFillRectToPixelMap(self->fPane, in_cookie->fAWSDC, &r,
				in_cookie->fInline->fDisplayStyle.fUnderlineColor);
		}

		/* overline */
		if (in_cookie->fInline->fDisplayStyleEx){
			disp_style_ex = TPageEditor_LockInlineDisplayStyleEx(self, in_cookie->fInlinePix);
			if (disp_style_ex->fOverlineColor != SLIM_COLOR_TRANSPARENT){
				SLIM_ASSERT(in_cookie->fInline->fDisplayStyle.fTextDecor & SLIM_STYLE_TEXTDECOR_OVERLINE);
				TRect_SetXYWH(&r, in_cookie->fLeafX, in_cookie->fLeafY, in_cookie->fLeafWidth, 1);
				TBrowserPane_AWSFillRectToPixelMap(self->fPane, in_cookie->fAWSDC, &r, disp_style_ex->fOverlineColor);
			}
			line_through_color = disp_style_ex->fLineThroughColor;
			TPageEditor_UnlockInlineDisplayStyleEx(self, in_cookie->fInlinePix);
		} else {
			line_through_color = SLIM_COLOR_TRANSPARENT;
		}

		/* text */
		style_ex = TPageEditor_LockInlineStyleEx(self, in_cookie->fInlinePix);
		if (in_cookie->fAWSDrawTextToPixelMapProc) {
			if (!in_cookie->fAWSDrawTextToPixelMapProc(
			         self->fPane->fAWSPane,
					 (TWWWPixelMap *)(in_cookie->fAWSDC), style_ex->fAWSFont,
					 in_s, in_len, in_cookie->fCharSet,
					 in_cookie->fLeafX, in_cookie->fLeafY,
					 in_cookie->fLeafWidth, in_cookie->fLeafHeight, text_color)) {
				TPageEditor_UnlockInlineStyleEx(self, in_cookie->fInlinePix);
				SLIM_DP(("draw text fail"));
				return;
			}
		}
		TPageEditor_UnlockInlineStyleEx(self, in_cookie->fInlinePix);

		/* linethrough */
		if (line_through_color != SLIM_COLOR_TRANSPARENT){
			SLIM_ASSERT(in_cookie->fInline->fDisplayStyle.fTextDecor & SLIM_STYLE_TEXTDECOR_LINETHROUGH);
			TRect_SetXYWH(&r, in_cookie->fLeafX, in_cookie->fLeafY + in_cookie->fLeafHeight/2,
				in_cookie->fLeafWidth, 1);
			TBrowserPane_AWSFillRectToPixelMap(self->fPane, in_cookie->fAWSDC, &r, line_through_color);
		}
	}
}


static void
TSMILPageEditor_DrawLineItemToPixelMap(TPageEditor *self, TSMILPageEditorDraw *in_cookie, slim_pix in_pix, slim_int *inout_x, slim_int *inout_y, TWWWPixelMap *inout_pixelmap)
{
	TEditorItem_Text *text;
	TEditorItem_CloseInline *close;
	TEditorItem_Line *line;
	slim_pix parent;

	 /* ugh! */
	in_cookie->fParaX = *inout_x;
	in_cookie->fParaY = *inout_y;
	in_cookie->fAWSDC = (slim_opaque)inout_pixelmap;

	in_cookie->fLeaf = TPageEditor_LockItem(self, in_pix);

	switch (in_cookie->fLeaf->uObject.fType->fID){
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
		in_cookie->fLeafX = in_cookie->fLeaf->uTextFragment.fX;
		in_cookie->fLeafY = in_cookie->fLeaf->uTextFragment.fY;
		in_cookie->fLeafWidth = in_cookie->fLeaf->uTextFragment.fWidth;
		in_cookie->fLeafHeight = in_cookie->fLeaf->uTextFragment.fHeight;
		parent = TEditorItem_ParentItem(in_cookie->fLeaf);
		text = TPageEditor_LocateItem(self, parent);
		in_cookie->fInlinePix = text->fInline;
		TPageEditor_UnlocateItem(self, parent);
		break;
	case SLIM_EDITOR_TYPEID_IMAGE:
	case SLIM_EDITOR_TYPEID_INPUT:
	case SLIM_EDITOR_TYPEID_IFRAME:
	case SLIM_EDITOR_TYPEID_EMBED:
	case SLIM_EDITOR_TYPEID_MARKER:
		SLIM_ASSERT(slim_false);
		in_cookie->fLeafX = in_cookie->fLeaf->uInlineBase.fRect.fX;
		in_cookie->fLeafY = in_cookie->fLeaf->uInlineBase.fRect.fY;
		in_cookie->fLeafWidth = in_cookie->fLeaf->uInlineBase.fRect.fWidth;
		in_cookie->fLeafHeight = in_cookie->fLeaf->uInlineBase.fRect.fHeight;
		in_cookie->fInlinePix = in_cookie->fLeaf->uInlineBase.fInline;
		break;
	case SLIM_EDITOR_TYPEID_OPENINLINE:
		in_cookie->fLeafX = in_cookie->fLeaf->uOpenInline.fRect.fX;
		in_cookie->fLeafY = in_cookie->fLeaf->uOpenInline.fRect.fY;
		if (in_cookie->fLeaf->uOpenInline.fCloseInline
			&& in_cookie->fLeaf->uOpenInline.fBGRight != SLIM_INT_MIN)
			in_cookie->fLeafWidth = in_cookie->fLeaf->uOpenInline.fBGRight - in_cookie->fLeafX;
		else
			in_cookie->fLeafWidth = in_cookie->fLeaf->uOpenInline.fRect.fWidth;
		in_cookie->fLeafHeight = in_cookie->fLeaf->uOpenInline.fRect.fHeight;
		in_cookie->fInlinePix = in_cookie->fLeaf->uOpenInline.fInline;
		break;
	case SLIM_EDITOR_TYPEID_CLOSEINLINEBGMARK:
		close = TPageEditor_LocateItem(self, in_cookie->fLeaf->uCloseInlineBGMark.fCloseInline);
		in_cookie->fLeafX = close->fBGLeft;
		in_cookie->fLeafY = close->fRect.fY;
		in_cookie->fLeafWidth = close->fRect.fX + close->fRect.fWidth - close->fBGLeft;
		in_cookie->fLeafHeight = close->fRect.fHeight;
		in_cookie->fInlinePix = close->fInline;
		TPageEditor_UnlocateItem(self, in_cookie->fLeaf->uCloseInlineBGMark.fCloseInline);
		break;
	case SLIM_EDITOR_TYPEID_LINEBGMARK:
		line = TPageEditor_LocateItem(self, in_cookie->fLeaf->uLineBGMark.fLine);
		in_cookie->fLeafX = line->fRect.fX;
		in_cookie->fLeafY = in_cookie->fLeaf->uLineBGMark.fY;
		in_cookie->fLeafWidth = line->fRect.fWidth;
		in_cookie->fLeafHeight = in_cookie->fLeaf->uLineBGMark.fHeight;
		in_cookie->fInlinePix = in_cookie->fLeaf->uLineBGMark.fInline;
		TPageEditor_UnlocateItem(self, in_cookie->fLeaf->uLineBGMark.fLine);
		break;
	default:
		TPageEditor_UnlockItem(self, in_pix);
		return;
	}
	in_cookie->fLeafX += in_cookie->fParaX;
	in_cookie->fLeafY += in_cookie->fParaY;

	in_cookie->fInline = TPageEditor_LockItem(self, in_cookie->fInlinePix);

#if 0
	if (in_cookie->fInline->fDisplayStyleEx){
		disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(self, in_cookie->fInlinePix);
		visibility = disp_style_ex->fVisibility;
		TPageEditor_UnlocateInlineDisplayStyleEx(self, in_cookie->fInlinePix);
		if (visibility != SLIM_STYLE_ENUM_VISIBLE) {
			switch (in_cookie->fLeaf->uObject.fType->fID){
			case SLIM_EDITOR_TYPEID_INPUT:
			case SLIM_EDITOR_TYPEID_IFRAME:
			case SLIM_EDITOR_TYPEID_EMBED:
				SLIM_ASSERT(slim_false);
				break;
			}
			goto escape;
		}
	}
#endif

	switch (in_cookie->fLeaf->uObject.fType->fID){
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT:
		TSMILPageEditor_DrawText(self, in_cookie,
			in_cookie->fContentString + in_cookie->fLeaf->uTextFragment.fText.off,
			in_cookie->fLeaf->uTextFragment.fText.len);
		break;
	case SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR:
		TSMILPageEditor_DrawText(self, in_cookie,
			in_cookie->fEditorContentString + in_cookie->fLeaf->uTextFragment_Editor.fText.off,
			in_cookie->fLeaf->uTextFragment_Editor.fText.len);
		break;
	case SLIM_EDITOR_TYPEID_IMAGE:
	case SLIM_EDITOR_TYPEID_INPUT:
	case SLIM_EDITOR_TYPEID_IFRAME:
	case SLIM_EDITOR_TYPEID_EMBED:
		SLIM_ASSERT(slim_false);
		break;
	case SLIM_EDITOR_TYPEID_OPENINLINE:
		SLIM_ASSERT(slim_false);
		break;
	case SLIM_EDITOR_TYPEID_CLOSEINLINEBGMARK:
		SLIM_ASSERT(slim_false);
		break;
	case SLIM_EDITOR_TYPEID_LINEBGMARK:
		SLIM_ASSERT(slim_false);
		break;
	case SLIM_EDITOR_TYPEID_MARKER:
		SLIM_ASSERT(slim_false);
		/* ugh! should we support ? */
		/* TPageEditor_DrawMarker(self, in_cookie); */
		break;
	}

#if 0
escape:
#endif
	TPageEditor_UnlockItem(self, in_cookie->fInlinePix);

	TPageEditor_UnlockItem(self, in_pix);
}


static void
TWWWPixelMap_Rect(TWWWPixelMap *self, TRect *out_rect)
{
	out_rect->fX = out_rect->fY = 0;
	out_rect->fWidth = self->fWidth;
	out_rect->fHeight = self->fHeight;
}


static void
TSMILPageEditor_DrawLineToPixelMap(TPageEditor *self, TSMILPageEditorDraw *in_cookie, slim_pix in_line_pix, TEditorItem_Line *in_line,
								   TEditorItem_Paragraph *in_paragraph, slim_int *inout_x, slim_int *inout_y, TWWWPixelMap *inout_pixelmap)
{
	slim_pix pix;
	TRect r, maprect;

	TRect_SetXYWH(&r, *inout_x, *inout_y + in_line->fRect.fY, in_paragraph->fRect.fWidth, in_line->fRect.fHeight);

	TRect_InsetEdges(&r, -in_cookie->fMaxLineUnderhangHeight, -in_cookie->fOverhangWidth,
		-in_cookie->fMaxLineOverhangHeight, -in_cookie->fUnderhangWidth);
	if (r.fWidth < 0)
		r.fWidth = 0;
	TWWWPixelMap_Rect(inout_pixelmap, &maprect);

	if (!TRect_IntersectRect(&r, &maprect, slim_nil))
		return;
	pix = in_line->fStartItem;
	while (pix){
		TSMILPageEditor_DrawLineItemToPixelMap(self, in_cookie, pix, inout_x, inout_y, inout_pixelmap);
		if (pix == in_line->fEndItem)
			break;
		pix = TPageEditor_ParagraphNextItem(self, pix);
	}
}


static void
TSMILPageEditor_DrawParagraphToPixelMap(TPageEditor *self, TSMILPageEditorDraw *in_cookie, slim_pix in_pix, TEditorItem_Paragraph *in_paragraph, slim_int *inout_x, slim_int *inout_y, TWWWPixelMap *inout_pixelmap)
{
	slim_pix line_pix;
	TEditorParagraphInfoEx *info_ex;
	TRect r, maprect;

	if (TPageEditor_FirstChild(self, in_pix) == slim_pix_nil)
		return;

	TRect_SetXYWH(&r, *inout_x, *inout_y, in_paragraph->fRect.fWidth, in_paragraph->fRect.fHeight);
	if (in_paragraph->fInfoEx) {
		info_ex = TPageEditor_LocateItem(self, in_paragraph->fInfoEx);
		TRect_InsetEdges(&r, -info_ex->fUnderhangHeight, -info_ex->fOverhangWidth,
			-info_ex->fOverhangHeight, -info_ex->fUnderhangWidth);
		TPageEditor_UnlocateItem(self, in_paragraph->fInfoEx);
	}
	if (r.fWidth < 0)
		r.fWidth = 0;
	TWWWPixelMap_Rect(inout_pixelmap, &maprect);
	if (!TRect_IntersectRect(&r, &maprect, slim_nil))
		return;

	if (in_paragraph->fInfoEx) {
		info_ex = TPageEditor_LocateItem(self, in_paragraph->fInfoEx);
		in_cookie->fUnderhangWidth = info_ex->fUnderhangWidth;
		in_cookie->fOverhangWidth = info_ex->fOverhangWidth;
		in_cookie->fMaxLineUnderhangHeight = info_ex->fMaxLineUnderhangHeight;
		in_cookie->fMaxLineOverhangHeight = info_ex->fMaxLineOverhangHeight;
		TPageEditor_UnlocateItem(self, in_paragraph->fInfoEx);
	} else {
		in_cookie->fUnderhangWidth = in_cookie->fOverhangWidth = 0;
		in_cookie->fMaxLineUnderhangHeight = in_cookie->fMaxLineOverhangHeight = 0;
	}

	line_pix = TPageEditor_FirstChild(self, in_paragraph->fLineList);
	while (line_pix){
		in_cookie->fLine = TPageEditor_LockItem(self, line_pix);
		TSMILPageEditor_DrawLineToPixelMap(self, in_cookie, line_pix, in_cookie->fLine, in_paragraph, inout_x, inout_y, inout_pixelmap);
		TPageEditor_UnlockItem(self, line_pix);
		line_pix = TPageEditor_NextItem(self, line_pix);
	}
}


static void
TBrowserPane_AWSDrawBorderToPixelMap(TBrowserPane *self, TAWSDrawContext in_dc, TRect *in_outer_r, TRect *in_inner_r,
		TColor *in_color, slim_int *in_style)
{
	/* do nothing */
}


static void
TPageDepot_DrawBackgroundImageToPixelMap(TPageDepot *self, slim_opaque in_awsdc, TRect *in_r, TRect *in_base_r,
										 TEditorStyle_BGImageBlock *in_style)
{
	SLIM_DP(("draw bg image"));
}


static void
TSMILPageEditor_DrawBlockToPixelMap(TPageEditor *self, TSMILPageEditorDraw *in_cookie, slim_pix in_pix, TEditorItem_Block *in_block, slim_int *inout_x, slim_int *inout_y, TWWWPixelMap *inout_pixelmap)
{
	TRect r, rr;
	TEditorStyle_BlockEx *style_ex;
	TEditorStyle_BlockDisplayEx *disp_style_ex;
	
	disp_style_ex = TPageEditor_LockBlockDisplayStyleEx(self, in_pix);
#if 0
	if (disp_style_ex->fVisibility != SLIM_STYLE_ENUM_VISIBLE) {
		TPageEditor_UnlockBlockDisplayStyleEx(self, in_pix);
		return;
	}
#endif
	
	r = in_block->fRect;
	TRect_Offset(&r, *inout_x, *inout_y);
	if (in_block->fDisplayStyleEx == slim_pix_nil){
		if (disp_style_ex->fBackgroundColor != SLIM_COLOR_TRANSPARENT)
			TBrowserPane_AWSFillRectToPixelMap(self->fPane, in_cookie->fAWSDC, &r, disp_style_ex->fBackgroundColor);
	}else{
		style_ex = TPageEditor_LocateBlockStyleEx(self, in_pix);
		if (style_ex->fBorderWidth[SLIM_STYLE_TOP] == 0
			&& style_ex->fBorderWidth[SLIM_STYLE_RIGHT] == 0
			&& style_ex->fBorderWidth[SLIM_STYLE_BOTTOM] == 0
			&& style_ex->fBorderWidth[SLIM_STYLE_LEFT] == 0) {
			TPageEditor_UnlocateBlockStyleEx(self, in_pix);

			if (disp_style_ex->fBackgroundColor != SLIM_COLOR_TRANSPARENT)
				TBrowserPane_AWSFillRect(self->fPane, in_cookie->fAWSDC, &r, disp_style_ex->fBackgroundColor);
			if (disp_style_ex->fBackgroundImage) {
				TPageDepot_DrawBackgroundImage(TPageEditor_PageDepot(self), in_cookie->fAWSDC, &r, &r,
					SLIM_EDITORITEM_BGIMAGEBLOCK(disp_style_ex));
			}
		} else {
			rr = r;
			TRect_InsetEdges(&rr, style_ex->fBorderWidth[SLIM_STYLE_TOP], style_ex->fBorderWidth[SLIM_STYLE_RIGHT],
					style_ex->fBorderWidth[SLIM_STYLE_BOTTOM], style_ex->fBorderWidth[SLIM_STYLE_LEFT]);
			TPageEditor_UnlocateBlockStyleEx(self, in_pix);

			if (disp_style_ex->fBackgroundColor != SLIM_COLOR_TRANSPARENT)
				TBrowserPane_AWSFillRectToPixelMap(self->fPane, in_cookie->fAWSDC, &r, disp_style_ex->fBackgroundColor);
			if (disp_style_ex->fBackgroundImage){
				TPageDepot_DrawBackgroundImageToPixelMap(TPageEditor_PageDepot(self), in_cookie->fAWSDC, &r, &rr,
					SLIM_EDITORITEM_BGIMAGEBLOCK(disp_style_ex));
			}
			TBrowserPane_AWSDrawBorderToPixelMap(self->fPane, in_cookie->fAWSDC, &r, &rr, disp_style_ex->fBorderColor,
					disp_style_ex->fBorderStyle);
		}
	}
	TPageEditor_UnlockBlockDisplayStyleEx(self, in_pix);

}


static void
TSMILPageEditor_DrawCloseBlockToPixelMap(TPageEditor *self, TSMILPageEditorDraw *in_cookie,
			       slim_pix in_pix, TEditorItem_Block *in_block, slim_int *inout_x, slim_int *inout_y, TWWWPixelMap *inout_pixelmap)
{
	TEditorStyle_BlockEx *style_ex;

	/* ignore clip */

	*inout_x -= in_block->fRect.fX;
	*inout_y -= in_block->fRect.fY;
	if (in_block->fStyleEx){
		style_ex = TPageEditor_LocateBlockStyleEx(self, in_pix);
		*inout_x -= style_ex->fRelX;
		*inout_y -= style_ex->fRelY;
		TPageEditor_UnlocateBlockStyleEx(self, in_pix);
	}
}


static void
TSMILPageEditor_DrawOpenBlockToPixelMap(TPageEditor *self, TSMILPageEditorDraw *in_cookie, TTreeTraverse *in_trav,
	slim_pix in_pix, TEditorItem_Block *in_block, slim_int *inout_x, slim_int *inout_y, TWWWPixelMap *inout_pixelmap)
{
	TRect r;
	TEditorStyle_BlockEx *style_ex;
	TEditorBlockInfoEx *block_info_ex;

	/* check if the block is visible through the rectangle in_r */
	/* Ugh!: visiblie rect and block rect are possibly different! */
	r = in_block->fRect;
	TRect_Offset(&r, *inout_x, *inout_y);
	if (in_block->fStyleEx){
		style_ex = TPageEditor_LocateBlockStyleEx(self, in_pix);
		TRect_Offset(&r, style_ex->fRelX, style_ex->fRelY);
		TPageEditor_UnlocateBlockStyleEx(self, in_pix);
	}
	if (in_block->fInfoEx){
		block_info_ex = TPageEditor_LocateItem(self, in_block->fInfoEx);
		TRect_InsetEdges(&r, -block_info_ex->fUnderhangHeight, -block_info_ex->fOverhangWidth,
			-block_info_ex->fOverhangHeight, -block_info_ex->fUnderhangWidth);
		TPageEditor_UnlocateItem(self, in_block->fInfoEx);
	}

	if ((in_block->fBlockFlag & SLIM_EDITOR_BLOCK_FORMATTED)){
		TSMILPageEditor_DrawBlockToPixelMap(self, in_cookie, in_pix, in_block, inout_x, inout_y, inout_pixelmap);
	}else{
		TTreeTraverse_SkipDescendants(in_trav);
	}

	*inout_x += in_block->fRect.fX;
	*inout_y += in_block->fRect.fY;
	if (in_block->fStyleEx){
		style_ex = TPageEditor_LocateBlockStyleEx(self, in_pix);
		*inout_x += style_ex->fRelX;
		*inout_y += style_ex->fRelY;
		TPageEditor_UnlocateBlockStyleEx(self, in_pix);
	}

	/* ignore clip rect */
}


static void
TSMILPageEditor_DrawTCaptionToPixelMap(TPageEditor *self, TSMILPageEditorDraw *in_cookie, slim_pix in_pix, TEditorItem_TCaption *in_tcap)
{
	TRect r, rr;

#if 0
	if (in_tcap->fDisplayStyle.fVisibility != SLIM_STYLE_ENUM_VISIBLE)
		return;
#endif

	r = in_tcap->fRect;
	TRect_Offset(&r, in_cookie->fBlockX, in_cookie->fBlockY);
	rr = r;
	TRect_InsetEdges(&rr,
		in_tcap->fStyle.fBorderWidth[SLIM_STYLE_TOP], in_tcap->fStyle.fBorderWidth[SLIM_STYLE_RIGHT],
		in_tcap->fStyle.fBorderWidth[SLIM_STYLE_BOTTOM], in_tcap->fStyle.fBorderWidth[SLIM_STYLE_LEFT]);
	if (in_tcap->fDisplayStyle.fBackgroundColor != SLIM_COLOR_TRANSPARENT)
		TBrowserPane_AWSFillRectToPixelMap(self->fPane, in_cookie->fAWSDC, &r, in_tcap->fDisplayStyle.fBackgroundColor);
	if (in_tcap->fDisplayStyle.fBackgroundImage){
		TPageDepot_DrawBackgroundImageToPixelMap(TPageEditor_PageDepot(self), in_cookie->fAWSDC, &r, &rr,
			SLIM_EDITORITEM_BGIMAGEBLOCK(&in_tcap->fDisplayStyle));
	}
	if (in_tcap->fStyle.fBorderWidth[SLIM_STYLE_TOP] == 0
		&& in_tcap->fStyle.fBorderWidth[SLIM_STYLE_RIGHT] == 0
		&& in_tcap->fStyle.fBorderWidth[SLIM_STYLE_BOTTOM] == 0
		&& in_tcap->fStyle.fBorderWidth[SLIM_STYLE_LEFT] == 0)
		return;
	TBrowserPane_AWSDrawBorderToPixelMap(self->fPane, in_cookie->fAWSDC, &r, &rr, in_tcap->fDisplayStyle.fBorderColor,
		in_tcap->fDisplayStyle.fBorderStyle);
}


static void
TSMILPageEditor_DrawFloatBaseToPixelMap(TPageEditor *self, slim_pix in_pix, TWWWPixelMap *inout_pixelmap, TSMILPageMaker *in_maker)
{
	TEditorItem *item;
	TPageEditorTraverse trav;
	TPageOutline *outline;
	slim_pix pix;
	slim_int x, y, dir;
	TSMILPageEditorDraw cookie;

	SLIM_ASSERT(TSMILPageMaker_Class(in_maker)->fAWSDrawTextToPixelMapProc);

	x = y  = 0;

	outline = TPageEditor_PageOutline(self);
	if (!outline)
		return;

#if 0
	TPageEditor_TransCoordToDoc(self, in_pix, &x, &y);
#endif
	TPageEditorTraverse_Initialize(&trav, in_pix, SLIM_DOWN);
	TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
	cookie.fContentString = TPageOutline_LockContentString(outline, 0);
	cookie.fEditorContentString = TPageEditor_LockContentString(self, 0);
	cookie.fCharSet = TPageOutline_ContentStringCharSet(outline);
	cookie.fAWSDC = (slim_opaque)inout_pixelmap;
	cookie.fAWSDrawTextToPixelMapProc = TSMILPageMaker_Class(in_maker)->fAWSDrawTextToPixelMapProc;

	for (;;){
		if (TPageEditorTraverse_Visited(&trav, in_pix, SLIM_UP))
			break;
		TPageEditorTraverse_Next(&trav, &self->fTree.fBase, &pix, &dir);
		item = TPageEditor_LockItem(self, pix);
		switch (item->uObject.fType->fID){
		case SLIM_EDITOR_TYPEID_FLOATBASE:
			if (dir == SLIM_DOWN){
				x += item->uFloatBase.fX;
				y += item->uFloatBase.fY;
			}else{
				x -= item->uFloatBase.fX;
				y -= item->uFloatBase.fY;
			}
			break;
		case SLIM_EDITOR_TYPEID_BLOCK:
			if (dir == SLIM_DOWN){
				TSMILPageEditor_DrawOpenBlockToPixelMap(self, &cookie,  &trav, pix, &item->uBlock, &x, &y,inout_pixelmap);
			}else{
				TSMILPageEditor_DrawCloseBlockToPixelMap(self, &cookie, pix, &item->uBlock, &x, &y, inout_pixelmap);
			}
			break;
		case SLIM_EDITOR_TYPEID_PARAGRAPH:
			if (dir == SLIM_DOWN){
				x += item->uParagraph.fRect.fX;
				y += item->uParagraph.fRect.fY;
				TSMILPageEditor_DrawParagraphToPixelMap(self, &cookie, pix, &item->uParagraph, &x, &y, inout_pixelmap);
				TPageEditorTraverse_SkipDescendants(&trav);
				x -= item->uParagraph.fRect.fX;
				y -= item->uParagraph.fRect.fY;
			}
			break;
		case SLIM_EDITOR_TYPEID_TCAPTION:
			if (dir == SLIM_DOWN){
				/* ugh! inconsistent! */
				cookie.fBlockX = x;
				cookie.fBlockY = y;
				TSMILPageEditor_DrawTCaptionToPixelMap(self, &cookie, pix, &item->uTCaption);
				x += item->uTCaption.fRect.fX;
				y += item->uTCaption.fRect.fY;
			}else{
				x -= item->uTCaption.fRect.fX;
				y -= item->uTCaption.fRect.fY;
			}
			break;
		}
		TPageEditor_UnlockItem(self, pix);
	}
	TPageEditor_UnlockContentString(self);
	TPageOutline_UnlockContentString(outline);
}


static slim_bool
TSMILPageMaker_AppendHiddenTextBox(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box)
{
	TPageEditor *editor = TSMILPageMaker_Editor(self);
	TElementStyle style;
	slim_pix parent_pix;
	slim_bool ok;

	parent_pix = prepareParent(self, in_box, in_pix);
	if(parent_pix == slim_pix_nil)
		return slim_false;

	if(!TSMILPageMaker_TextBoxStyleInit(self, &style, in_pix, in_box, slim_true))
		return slim_false;

	editor->fEditorFlag |= SLIM_EDITOR_NEEDCHECKCONTEXT;
	ok = TPageEditor_AppendElement(editor, parent_pix,
		&self->fBase.fBeforeThis, slim_pix_nil, &style, &in_box->uTextElement.fBase.fEditorElement);
	editor->fEditorFlag &= ~SLIM_EDITOR_NEEDCHECKCONTEXT;

	TElementStyle_Tidy(&style, TSMILPageMaker_ElementStyleClass(self));
	return ok;
}


static slim_int
TTransitionTextCtx_TransitionOne(TTransitionCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_int in_cur_percent)
{
	TRect view_rect;
	TWWWImage image;
	TWWWPixelMap *editor_pix_map;
	iTWWWImage *i_image;
	TTransitionTextCtx *text_ctx = (TTransitionTextCtx*)self;
	TTransitionImageCtx *img_ctx = (TTransitionImageCtx *)self;
	slim_int type, subtype;
	TColor fadeColor;
	TTransitionUpdateRegion update_region;

	image = TPageDepot_PageImageToWWWImage(TSMILPageMaker_PageDepot(in_maker), text_ctx->fPageImagePix);
	if(!image){
		SLIM_ASSERT_MSG(slim_false, "what's going on?");
		return SLIM_E_OK;
	}
	if(self->fPrevPercent == 0){
		if(!TWWWImage_Optimize(image))
			return SLIM_E_GENERIC;
	}


	i_image = TWWWImage_Lock(image);
	editor_pix_map = TWWWImage_LockPixelMap(image, i_image->fCurFrame);

	TSMILPageMaker_PeekTypeSubType(in_maker, &img_ctx->fBase, &type, &subtype);
	TSMILPageMaker_PeekFadeColor(in_maker, &img_ctx->fBase, &fadeColor);
	TransitionOneCore(type, subtype, fadeColor, &img_ctx->fForeground, &img_ctx->fBase.fBackground, editor_pix_map,  img_ctx->fBase.fPrevPercent, in_cur_percent, &update_region);

	TWWWImage_UnlockPixelMap(image, i_image->fCurFrame);
	TWWWImage_Unlock(image);

#ifdef SLIM_CONFIG_SMIL_OPTIMIZE_INVAL_RECT
	{
		slim_int i;
		TRect inval_rect;

		if (update_region.fNumRects == 0) {
			return SLIM_E_OK;
		}
		TPageEditor_MediaBoxGetRect(TSMILPageMaker_Editor(in_maker), text_ctx->fMediaBoxPix, &view_rect);
		TTransitionUpdateRegion_Adjust(&update_region, TWWWImage_Width(image), TWWWImage_Height(image), &view_rect);

		for (i = 0; i < update_region.fNumRects; i++) {
			TRect_SetRect(&inval_rect, &update_region.fRect[i]);
			TBrowserPane_AWSInvalRect(TSMILPageMaker_Pane(in_maker), &inval_rect);
		}
	}
#else
	TPageEditor_MediaBoxGetRect(TSMILPageMaker_Editor(in_maker), text_ctx->fMediaBoxPix, &view_rect);
	TBrowserPane_AWSInvalRect(TSMILPageMaker_Pane(in_maker), &view_rect);
#endif	

	return SLIM_E_OK;
}


static slim_pix
TransitionTextCtx_New(TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_pix in_trans_pix)
{
	slim_pix pix;
	TTransitionTextCtx *ctx;
	pix = TSMILPageMaker_NewItem(in_maker, sizeof(TTransitionTextCtx));
	if(!pix)
		return slim_pix_nil;
	ctx = TSMILPageMaker_LocateItem(in_maker, pix);
	ctx->fBase.fBase.fOutlinePix = in_pix;
	TTransitionCtx_BaseInitialize(&ctx->fBase.fBase, in_trans_pix, in_maker, SLIM_E_SMIL_TRANS_CTX_IMAGE, 
				      TTransitionTextCtx_TransitionOne, TSMILPageMaker_TextTransitionPrepareProgress,
				      TTransitionTextCtx_Finalize);
	TSMILPageMaker_UnlocateItem(in_maker, pix);
	return pix;
}


static slim_bool
TSMILPageMaker_PlayTextWithTransition(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyle *in_dummy, slim_pix in_trans_pix)
{
	TPageEditor *editor = TSMILPageMaker_Editor(self);
	slim_bool ok;

	SLIM_ASSERT(TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_text || TSMILBox_SMIL_TKID(in_box) == SLIM_TKID_SMILEL_textstream);
	if(TSMILBox_IsError(in_box))
		return slim_false;

	if (!TSMILPageMaker_AppendHiddenTextBox(self, in_pix, in_box)) {
		TSMILPageMaker_SetError(self, SLIM_SMILMAKER_ERROR_NOMEM);
		return slim_false;
	}
	if (!TSMILPageMaker_AppendMediaElement(self, in_box->uTextElement.fBase.fEditorElement,
		in_pix, in_box, &in_box->uTextElement.fEditorTextNode)) {
		SLIM_DP(("ugh! editor pix == slim_pix_nil. What should I do? "));
		/* when delete, deleteEditorElement will be crash. */
		TSMILPageMaker_SetError(self, SLIM_SMILMAKER_ERROR_NOMEM);
		return slim_false;
	}
	TSMILBox_SetActive(in_box);

	editor->fEditorFlag |= SLIM_EDITOR_NEEDCHECKCONTEXT;
	ok = TPageEditor_AppendCloseElement(editor, &self->fBase.fBeforeThis, in_box->uTextElement.fBase.fEditorElement);
	editor->fEditorFlag &= ~SLIM_EDITOR_NEEDCHECKCONTEXT;
	if(!ok){
		TSMILPageMaker_SetError(self, SLIM_SMILMAKER_ERROR_NOMEM);
		return slim_false;
	}
	in_box->uMediaElement.fTransitionCtxPix =
		TransitionTextCtx_New(self, in_pix, in_box, in_trans_pix);

	if(!in_box->uMediaElement.fTransitionCtxPix){
		TSMILPageMaker_SetError(self, SLIM_SMILMAKER_ERROR_NOMEM);
		return slim_false;
	}
	if(!TSMILPageMaker_StartTransition(self, in_pix, in_box)){
		/* you mustn't delete fTrancitionCtxPix */
		TSMILPageMaker_RemoveItem(self, in_box->uMediaElement.fTransitionCtxPix);
		TSMILPageMaker_SetError(self, SLIM_SMILMAKER_ERROR_NOMEM);
		return slim_false;
	}
	
	TSMILPageMaker_NeedFormatAll(self);
	return slim_true;
}


slim_bool
TSMILPageMaker_TransitionPlayText(TSMILPageMaker *self, slim_pix in_pix, TSMILBox *in_box, TElementStyle *in_dummy)
{
	slim_pix transition_pix;
	transition_pix = TSMILPageMaker_SearchTransitionPix(self, in_pix, in_box, SLIM_TKID_SMILAT_transIn);
	if (transition_pix)
		return TSMILPageMaker_PlayTextWithTransition(self, in_pix, in_box, in_dummy, transition_pix);
	else
		return TSMILPageMaker_PlayTextDefault(self, in_pix, in_box, in_dummy);
}


void
SMILPageMaker_TransitionTextInitialize (TSMILPageMakerClass *in_class)
{
	in_class->fPlayTextProc = TSMILPageMaker_TransitionPlayText;
}


#endif
