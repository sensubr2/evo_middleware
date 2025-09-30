/*
	slim_depot_image.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcodec.h>
#include <slim/libwww.h>

/* config */
#define SLIM_IMAGEINC_UPDATEPERIOD	1000

#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
/*TPageDepot_ImagePrepare() uses this*/
static void TPageDepot_MaintainVisibleImages(TPageDepot *self);

/**  TPageDepot_ResetImageInclusionX() sets this to true */
static slim_bool gPixmapDeleted = slim_false;

#ifdef STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP
/** Defined in slim_content.c - prevents deleting a content (and thus reallocating memory) while we're in a mem crisis handling */
slim_bool gInMemCrisisHandling;
#endif

#endif /*STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP*/

#ifdef MEMORY_CRISIS_STB_PATCHES
extern  void notify(slim_char* out_msg);
#endif

static void
TPageDepot_AllocTemporaryImage(TPageDepot *self, slim_pix in_pix, TEditorStyle_BGImageBlock *in_style,
							   slim_bool in_anime);

#define TPageDepot_RequestBackgroundImageUS(self,url,pix) TPageDepot_RequestImageUS((self),(url),SLIM_CHARSET_US_ASCII, SLIM_DEPOT_REQIMG_BACKGROUND,(pix))
#define TPageDepot_RequestMarkerImageUS(self,url,pix) TPageDepot_RequestImageUS((self),(url),SLIM_CHARSET_US_ASCII, SLIM_DEPOT_REQIMG_MARKER,(pix))
#define TPageDepot_NoShareRequestImageUS(self,url,pix) TPageDepot_RequestImageUS((self),(url),SLIM_CHARSET_US_ASCII, SLIM_DEPOT_REQIMG_NO_SHARE,(pix))
#define TPageDepot_ForceRequestImageUS(self,url,pix) TPageDepot_RequestImageUS((self),(url),SLIM_CHARSET_US_ASCII, SLIM_DEPOT_REQIMG_ALWAYS,(pix))

/* variable */

/* function */

slim_pix
TPageDepot_PageImageBoxPix(TPageDepot *self, slim_pix in_page_image_pix)
{
	TPageImage *page_image;
	slim_pix element_pix, box_pix, inline_pix, marker_pix;
	TEditorItem *item;
	TPageEditor *editor = TPageDepot_PageEditor(self);

	page_image = TPageDepot_LocateItem(self, in_page_image_pix);
	element_pix = page_image->fImageElement;
	if (!element_pix) {
		TPageDepot_UnlocateItem(self, in_page_image_pix);
		return slim_pix_nil;
	}
	switch (page_image->fPageImageType) {
	case SLIM_PAGEIMAGE_NORMAL:
		inline_pix = TPageEditor_ElementBoxPix(editor, element_pix);
		if (!inline_pix) {
			box_pix = slim_pix_nil;
			break;
		}
		item = TPageEditor_LocateItem(editor, inline_pix);
		SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_INLINE);
		box_pix = item->uInline.fParagraphItem;
		TPageEditor_UnlocateItem(editor, inline_pix);
		SLIM_ASSERT(TPageEditor_ItemTypeID(editor, box_pix) == SLIM_EDITOR_TYPEID_IMAGE);
		break;
	case SLIM_PAGEIMAGE_BACKGROUND:
		box_pix = TPageEditor_ElementBGImageBoxPix(editor, element_pix);
		break;
	case SLIM_PAGEIMAGE_LISTITEM:
		box_pix = TPageEditor_ElementBoxPix(editor, element_pix);
		if (box_pix) {
			marker_pix = TPageEditor_MarkerPixOfListItem(editor, box_pix, slim_nil);
			if (marker_pix == slim_pix_nil) {
				break;
			}
			item = TPageEditor_LocateItem(editor, marker_pix);
			if (item->uObject.fType->fID == SLIM_EDITOR_TYPEID_MARKERMARK) {
				box_pix = item->uMarkerMark.fMarker;
			} else {
				SLIM_ASSERT(item->uObject.fType->fID == SLIM_EDITOR_TYPEID_MARKER);
				box_pix = marker_pix;
			}
			TPageEditor_UnlocateItem(editor, marker_pix);
		}
		break;
	default:
		box_pix = slim_pix_nil;
		SLIM_ASSERT(slim_false);
		break;
	}
	TPageDepot_UnlocateItem(self, in_page_image_pix);
	return box_pix;
}

static slim_bool
TPageDepot_PageImageRect(TPageDepot *self, slim_pix in_page_image_pix, slim_bool in_clip, TRect *out_rect)
{
	TPageImage *page_image;
	slim_pix element_pix, image_box_pix, parent_pix;
	slim_int page_image_type, bind_type, dx, dy, visibility;
	TEditorItem *editor_box;
	TEditorItem_Image *editor_image;
	TEditorItem_Marker *editor_marker;
	TPageEditor *editor = TPageDepot_PageEditor(self);
	TEditorStyle_BlockDisplayEx *block_disp_style_ex;
	TEditorStyle_InlineDisplayEx *inline_disp_style_ex;
	TEditorStyle_TCellDisplayEx *tcell_disp_style_ex;
	TRect r, clip_r;
	TPageLayout *layout;
	TEditorStyle_BlockEx *block_style_ex;
	slim_bool clipped;

	slim_memset(&r, 0, sizeof(TRect));

	page_image = TPageDepot_LocateItem(self, in_page_image_pix);
	element_pix = page_image->fImageElement;
	page_image_type = page_image->fPageImageType;
	TPageDepot_UnlocateItem(self, in_page_image_pix);
	if (element_pix == slim_pix_nil)
		return slim_false;
	image_box_pix = TPageDepot_PageImageBoxPix(self, in_page_image_pix);
	if (!image_box_pix) {
		/* display: none; */
		return slim_false;
	}
#ifdef STB_PATCHES_237
	if ( TPageEditor_IsDisplayNone(editor, element_pix) ){
		/* display of related element is none */
		/* will avoid drawing of image and/or its background */
		return slim_false;
	}
#endif /* STB_PATCHES_237 */

	editor_box = TPageEditor_LocateItem(editor, image_box_pix);
	switch (page_image_type) {
	case SLIM_PAGEIMAGE_NORMAL:
		editor_image = &editor_box->uImage;
		if (in_clip) {
			inline_disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(editor, editor_image->fInline);
			visibility = inline_disp_style_ex->fVisibility;
			TPageEditor_UnlocateInlineDisplayStyleEx(editor, editor_image->fInline);
			if (visibility != SLIM_STYLE_ENUM_VISIBLE) {
				TPageEditor_UnlocateItem(editor, image_box_pix);
				return slim_false;
			}
		}
		/* calc absolute coordinate of image */
		r = editor_image->fInnerRect;
		TRect_Offset(&r, editor_image->fRect.fX, editor_image->fRect.fY);
		TPageEditor_OffsetRectAsRelativeInline(editor, editor_image->fInline, &r);
		break;
	case SLIM_PAGEIMAGE_LISTITEM:
		editor_marker = &editor_box->uMarker;
		if (in_clip) {
			inline_disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(editor, editor_marker->fInline);
			visibility = inline_disp_style_ex->fVisibility;
			TPageEditor_UnlocateInlineDisplayStyleEx(editor, editor_marker->fInline);
			if (visibility != SLIM_STYLE_ENUM_VISIBLE) {
				TPageEditor_UnlocateItem(editor, image_box_pix);
				return slim_false;
			}
		}
		r = editor_marker->fRect;
		break;
	case SLIM_PAGEIMAGE_BACKGROUND:
		bind_type = TPageEditor_ElementBindType(editor, element_pix);
		switch (bind_type) {
		case SLIM_EDITOR_BIND_ROOT:
			TPageEditor_UnlocateItem(editor, image_box_pix);
			if (in_clip) {
				block_disp_style_ex = TPageEditor_LocateBlockDisplayStyleEx(editor, image_box_pix);
				visibility = block_disp_style_ex->fVisibility;
				TPageEditor_UnlocateBlockDisplayStyleEx(editor, image_box_pix);
				if (visibility != SLIM_STYLE_ENUM_VISIBLE)
					return slim_false;
			}
			layout = editor->fPageLayout;
			if (in_page_image_pix == layout->fCanvasStyle.fBackgroundImage) {
				TRect_SetXYWH(out_rect, 0, 0, TPageLayout_ContentWidth(layout),
					TPageLayout_ContentHeight(layout));
				return slim_true;
			} else {
				return slim_false;
			}
		case SLIM_EDITOR_BIND_INLINE:
			if (in_clip) {
				inline_disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(editor, image_box_pix);
				visibility = inline_disp_style_ex->fVisibility;
				TPageEditor_UnlocateInlineDisplayStyleEx(editor, image_box_pix);
				if (visibility != SLIM_STYLE_ENUM_VISIBLE) {
					TPageEditor_UnlocateItem(editor, image_box_pix);
					return slim_false;
				}
			}
			TPageEditor_ElementRectForInval(editor, editor_box->uInline.fElement, out_rect);
			TPageEditor_UnlocateItem(editor, image_box_pix);
			return slim_true;
		case SLIM_EDITOR_BIND_TCELL:
			if (in_clip) {
				tcell_disp_style_ex = TPageEditor_LocateTCellDisplayStyleEx(editor, image_box_pix);
				visibility = tcell_disp_style_ex->fVisibility;
				TPageEditor_UnlocateTCellDisplayStyleEx(editor, image_box_pix);
				if (visibility != SLIM_STYLE_ENUM_VISIBLE) {
					TPageEditor_UnlocateItem(editor, image_box_pix);
					return slim_false;
				}
			}
			r = editor_box->uTCell.fRect;
			break;
		case SLIM_EDITOR_BIND_TCAPTION:
			if (in_clip && editor_box->uTCaption.fDisplayStyle.fVisibility != SLIM_STYLE_ENUM_VISIBLE) {
				TPageEditor_UnlocateItem(editor, image_box_pix);
				return slim_false;
			}
			r = editor_box->uTCaption.fRect;
			break;
		case SLIM_EDITOR_BIND_TABLE:
		case SLIM_EDITOR_BIND_INLINETABLE:
		case SLIM_EDITOR_BIND_FLOATTABLE:
		case SLIM_EDITOR_BIND_ABSOLUTETABLE:
			if (in_clip && editor_box->uTable.fDisplayStyle.fVisibility != SLIM_STYLE_ENUM_VISIBLE) {
				TPageEditor_UnlocateItem(editor, image_box_pix);
				return slim_false;
			}
			r = editor_box->uTable.fRect;
			break;
		case SLIM_EDITOR_BIND_IMAGE:
		case SLIM_EDITOR_BIND_CANVAS:
		case SLIM_EDITOR_BIND_IFRAME:
		case SLIM_EDITOR_BIND_EMBED:
		case SLIM_EDITOR_BIND_PROG:
		case SLIM_EDITOR_BIND_INPUT:
		case SLIM_EDITOR_BIND_IMAGEINPUT:
			if (in_clip) {
				inline_disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(editor, editor_box->uReplaced.fInline);
				visibility = inline_disp_style_ex->fVisibility;
				TPageEditor_UnlocateInlineDisplayStyleEx(editor, editor_box->uReplaced.fInline);
				if (visibility != SLIM_STYLE_ENUM_VISIBLE) {
					TPageEditor_UnlocateItem(editor, image_box_pix);
					return slim_false;
				}
			}
			r = editor_box->uReplaced.fRect;
			TPageEditor_OffsetRectAsRelativeInline(editor, editor_box->uReplaced.fInline, &r);
			break;
		case SLIM_EDITOR_BIND_BLOCKIMAGE:
		case SLIM_EDITOR_BIND_FLOATIMAGE:
		case SLIM_EDITOR_BIND_ABSOLUTEIMAGE:
		case SLIM_EDITOR_BIND_BLOCKCANVAS:
		case SLIM_EDITOR_BIND_FLOATCANVAS:
		case SLIM_EDITOR_BIND_ABSOLUTECANVAS:
		case SLIM_EDITOR_BIND_BLOCKIFRAME:
		case SLIM_EDITOR_BIND_FLOATIFRAME:
		case SLIM_EDITOR_BIND_ABSOLUTEIFRAME:
		case SLIM_EDITOR_BIND_BLOCKEMBED:
		case SLIM_EDITOR_BIND_FLOATEMBED:
		case SLIM_EDITOR_BIND_ABSOLUTEEMBED:
		case SLIM_EDITOR_BIND_BLOCKPROG:
		case SLIM_EDITOR_BIND_FLOATPROG:
		case SLIM_EDITOR_BIND_ABSOLUTEPROG:
		case SLIM_EDITOR_BIND_BLOCKINPUT:
		case SLIM_EDITOR_BIND_FLOATINPUT:
		case SLIM_EDITOR_BIND_ABSOLUTEINPUT:
		case SLIM_EDITOR_BIND_BLOCKIMAGEINPUT:
		case SLIM_EDITOR_BIND_FLOATIMAGEINPUT:
		case SLIM_EDITOR_BIND_ABSOLUTEIMAGEINPUT:
			if (in_clip) {
				inline_disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(editor, editor_box->uReplaced.fInline);
				visibility = inline_disp_style_ex->fVisibility;
				TPageEditor_UnlocateInlineDisplayStyleEx(editor, editor_box->uReplaced.fInline);
				if (visibility != SLIM_STYLE_ENUM_VISIBLE) {
					TPageEditor_UnlocateItem(editor, image_box_pix);
					return slim_false;
				}
			}
			r = editor_box->uReplaced.fRect;
			break;
		default:
			SLIM_ASSERT(editor_box->uObject.fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
			if (in_clip) {
				block_disp_style_ex = TPageEditor_LocateBlockDisplayStyleEx(editor, image_box_pix);
				visibility = block_disp_style_ex->fVisibility;
				TPageEditor_UnlocateBlockDisplayStyleEx(editor, image_box_pix);
				if (visibility != SLIM_STYLE_ENUM_VISIBLE) {
					TPageEditor_UnlocateItem(editor, image_box_pix);
					return slim_false;
				}
			}
			r = editor_box->uBlock.fRect;
			if (editor_box->uBlock.fBlockFlag & SLIM_EDITOR_BLOCK_RELATIVE) {
				block_style_ex = TPageEditor_LocateBlockStyleEx(editor, image_box_pix);
				TRect_Offset(&r, block_style_ex->fRelX, block_style_ex->fRelY);
				TPageEditor_UnlocateBlockStyleEx(editor, image_box_pix);
			}
			break;
		}
		break;
	}
	parent_pix = TEditorItem_ParentItem(editor_box);
	TPageEditor_UnlocateItem(editor, image_box_pix);

	if (in_clip) {
		clipped = TPageEditor_TransCoordToView(editor, parent_pix, &dx, &dy, &clip_r);
		TRect_SetRect(out_rect, &r);
		TRect_Offset(out_rect, dx, dy);
		if (clipped && !TRect_IntersectRect(out_rect, &clip_r, out_rect))
			return slim_false;
	} else {
		TPageEditor_TransCoordToDoc(editor, parent_pix, &r.fX, &r.fY);
		TRect_SetXYWH(out_rect, r.fX - editor->fPageLayout->fDisplayLeft, r.fY - editor->fPageLayout->fDisplayTop, 
			r.fWidth, r.fHeight);
	}
	return slim_true;
}

#define SLIM_DEPOT_NTFYIMGSZ_RESET_SIZEAVAIL	0x00000001

static slim_bool
TPageDepot_NotifyImageSizeChanged(TPageDepot *self, slim_pix in_page_image_pix, slim_int in_flag)
{
	slim_pix para_pix, image_box_pix;
	slim_int y, rdx, rdy, dummy;
	TPageEditor *editor;
	TPageImage *page_image;
	TEditorItem *editor_box;
	TEditorItem_Image *editor_image;
	TEditorItem_Marker *marker;

	editor = TPageDepot_PageEditor(self);
	para_pix = slim_pix_nil;
	page_image = TPageDepot_LocateItem(self, in_page_image_pix);
	image_box_pix = TPageDepot_PageImageBoxPix(self, in_page_image_pix);
	if (image_box_pix != slim_pix_nil){
		switch (page_image->fPageImageType){
		case SLIM_PAGEIMAGE_NORMAL:
			page_image->fPageImageFlag &= ~SLIM_PAGEIMAGE_SIZEUNDETERMINED;
			editor_box = TPageEditor_LocateItem(editor, image_box_pix);
			editor_image = &editor_box->uImage;
			if (in_flag & SLIM_DEPOT_NTFYIMGSZ_RESET_SIZEAVAIL)
				editor_image->fEditorImageFlag &= ~SLIM_EDITOR_IMAGE_ORIG_SIZE_AVAIL;
			if ((editor_image->fEditorImageFlag & (SLIM_EDITOR_IMAGE_ORIG_SIZE_AVAIL|SLIM_EDITOR_IMAGE_SIZE_SPECIFIED))
				== SLIM_FLAG_NONE){
				para_pix = TPageEditor_ParentItem(editor, image_box_pix);
				y = editor_image->fRect.fY;
				TPageEditor_InlineRelativeOffsetToParagraph(editor, editor_image->fInline, &rdx, &rdy);
				y += rdy;
				dummy = 0;
				TPageEditor_TransCoordToDoc(editor, para_pix, &dummy, &y);
				TPageEditor_RequestReformatPartial(editor, para_pix, y);
			}
			TPageEditor_UnlocateItem(editor, image_box_pix);
			break;
		case SLIM_PAGEIMAGE_LISTITEM:
			editor_box = TPageEditor_LocateItem(editor, image_box_pix);
			marker = &editor_box->uMarker;
			if (!(marker->fMarkerFlag & SLIM_EDITOR_MARKER_IMAGEMETRICS)) {
				para_pix = TPageEditor_ParentItem(editor, image_box_pix);
				y = marker->fRect.fY;
				dummy = 0;
				TPageEditor_TransCoordToDoc(editor, para_pix, &dummy, &y);
				TPageEditor_RequestReformatPartial(editor, para_pix, y);
			}
			TPageEditor_UnlocateItem(editor, image_box_pix);
			break;
		case SLIM_PAGEIMAGE_BACKGROUND:
			break;
		}
	}
	TPageDepot_UnlocateItem(self, in_page_image_pix);
	if (para_pix == slim_pix_nil)
		return slim_false;
	return slim_true;
}

static void
TPageDepot_NotifyImageSizeFixed(TPageDepot *self, slim_pix in_pix)
{
	TPageImage *page_image;
	slim_pix pix;
	slim_bool adjusted;

	/* Ugh!: the code below is commented out for safety; should check if fEditorImageFlag is set properly
	 * and enable it */
#if 0
	if (!TPageDepot_BrowserPref(self)->fIncrementalReflow)
		return;
#endif

	adjusted = slim_false;
	pix = TPageDepot_FirstChild(self, in_pix);
	while (pix != slim_pix_nil) {
		page_image = TPageDepot_LocateItem(self, pix);
		if (page_image->fPageImageType == SLIM_PAGEIMAGE_NORMAL) {
			adjusted |= TPageDepot_NotifyImageSizeChanged(self, pix, SLIM_DEPOT_NTFYIMGSZ_RESET_SIZEAVAIL);
		}
		TPageDepot_UnlocateItem(self, pix);
		pix = TPageDepot_NextItem(self, pix);
	}
	if (adjusted) {
		self->fIncrementalReflowPix = (slim_pix)((slim_int)self->fIncrementalReflowPix + 1);	/* Ugh!: */
	}
}

slim_bool
TPageDepot_CheckImageSizeFixed(TPageDepot *self, slim_pix in_incl_pix, TPageInclusion_Image *in_incl)
{
	TPageEditor *editor;
	TPageImage *page_image;
	TEditorItem *editor_box;
	slim_pix image_box_pix, pix;
	slim_bool fixed = slim_true;

	if (in_incl->fFlag & SLIM_IMAGEINC_SIZEAVAIL)
		return slim_true;
	if (in_incl->fState != SLIM_IMAGEINC_NEEDCONTENTTYPE
		&& in_incl->fState != SLIM_IMAGEINC_NEEDSIZE)
		return slim_true;
	editor = TPageDepot_PageEditor(self);
	pix = TPageDepot_FirstChild(self, in_incl_pix);
	while (pix) {
		page_image = TPageDepot_LocateItem(self, pix);
		switch (page_image->fPageImageType) {
		case SLIM_PAGEIMAGE_NORMAL:
			image_box_pix = TPageDepot_PageImageBoxPix(self, pix);
			if (image_box_pix) {
				editor_box = TPageEditor_LocateItem(editor, image_box_pix);
				if (!(editor_box->uImage.fEditorImageFlag & (SLIM_EDITOR_IMAGE_ORIG_SIZE_AVAIL|SLIM_EDITOR_IMAGE_SIZE_SPECIFIED)))
					fixed = slim_false;
				TPageEditor_UnlocateItem(editor, image_box_pix);
			}
			break;
		case SLIM_PAGEIMAGE_LISTITEM:
			fixed = slim_false;
			break;
		default:
			break;
		}
		TPageDepot_UnlocateItem(self, pix);
		if (!fixed)
			return slim_false;
		pix = TPageDepot_NextItem(self, pix);
	}
	return slim_true;
}

static void
TPageDepot_MaxImageWidthHeightX(TPageDepot *self, slim_int *out_width, slim_int *out_height)
{
	TPageLayout *layout;

	layout = &self->fPane->fPageLayout;

	/* hint for decoder,  max_width, max_height */
	*out_width = self->fClass->fMaxImageWidth;
	if (*out_width < 0)
		*out_width = TPageLayout_ViewPortWidth(layout);
	else if (*out_width == 0)
		*out_width = -1;
	if (TBrowserPane_IsFitIntoPane(self->fPane) &&
		(TPageDepot_BrowserPref(self)->fImageResizeAlgorithm == SLIM_WWWPIXMAP_RESIZE_NEARESTNEIGHBOR ||
		 TPageDepot_BrowserPref(self)->fImageResizeAlgorithm == SLIM_WWWPIXMAP_RESIZE_NEARESTNEIGHBORFIXEDPOINT) &&
		((*out_width == -1) || (*out_width > TPageLayout_RootBlockWidth(layout))))
		*out_width = TPageLayout_RootBlockWidth(layout);

	*out_height = self->fClass->fMaxImageHeight;
	if (*out_height < 0)
		*out_height = TPageLayout_ViewPortHeight(layout);
	else if (*out_height == 0)
		*out_height = -1;
}

static void
TPageDepot_AdjustBackgroundImageSize(TPageDepot *self, slim_int *inout_width, slim_int *inout_height)
{
	slim_int numer, denom, width, height;
	TEditorReplacedInfo info;
	TPageEditor *editor;

	editor = TPageDepot_PageEditor(self);
	width = *inout_width;
	height = *inout_height;

	numer = TBrowserPane_MagNumer(self->fPane);
	denom = TBrowserPane_MagDenom(self->fPane);
	if (numer != denom) {
		width = slim_www_adjust_coord2(width, numer, denom);
		height = slim_www_adjust_coord2(height, numer, denom);
		if (width == 0 && *inout_width != 0)
			width = 1;
		if (height == 0 && *inout_height != 0)
			height = 1;
	}
	info.fWidth.fValue = width;
	info.fHeight.fValue = height;
	info.fWidth.fUnit = info.fHeight.fUnit = SLIM_STYLE_UNIT_PX;
	info.fMinWidth.fValue = info.fMinHeight.fValue = 0;
	info.fMaxWidth.fValue = info.fMaxHeight.fValue = SLIM_INT_MAX;
	info.fMinWidth.fUnit = info.fMaxWidth.fUnit = info.fMinHeight.fUnit = info.fMaxHeight.fUnit = SLIM_STYLE_UNIT_PX;
	TPageEditor_PreAdjustImageSize(editor, &info);
	TPageEditor_PostAdjustImageSize(editor, &info);
	*inout_width = info.fWidth.fValue;
	*inout_height = info.fHeight.fValue;
}

static void
TPageDepot_NotifyImageEventToPageImage(TPageDepot *self, slim_pix in_page_image_pix, slim_int in_event_id)
{
	TPageImage *page_image;
	TPageEditor *editor = TPageDepot_PageEditor(self);
	slim_pix element_pix;
	TPageEvent event;

	page_image = TPageDepot_LockItem(self, in_page_image_pix);
	switch (page_image->fPageImageType){
	case SLIM_PAGEIMAGE_NORMAL:
		element_pix = page_image->fImageElement;
		slim_memset(&event, 0, sizeof(TPageEvent));
		event.u.Object.fEventType = &cSlim_PageEventType[in_event_id];
		event.u.Object.fCurrentFlag = event.u.Object.fEventType->fFlag;
		TPageEditor_FireEventAtElement(editor, element_pix, &event);
		break;
	case SLIM_PAGEIMAGE_BACKGROUND:
	case SLIM_PAGEIMAGE_LISTITEM:
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TPageDepot_UnlockItem(self, in_page_image_pix);
}

static void
TPageDepot_NotifyImageEvent(TPageDepot *self, slim_pix in_image_incl_pix, slim_int in_event_id)
{
	TPageInclusion_Image *image_incl;
	slim_pix page_image_pix;
	TPageEditor *editor;
	TPageImage *page_image;
	TPageEvent event;
	slim_pix element_pix;
	SLIM_ROM TPageEventType *event_type = slim_nil;

	image_incl = TPageDepot_LocateItem(self, in_image_incl_pix);
	switch (in_event_id) {
	case SLIM_PAGEEVENT_TYPEID_ERROR:
		if (!(image_incl->fFlag & SLIM_IMAGEINC_ONERROR_FIRED)) {
			image_incl->fFlag |= SLIM_IMAGEINC_ONERROR_POSTED;
			if (self->fFlag & SLIM_DEPOT_PERMIT_IMAGEEVENT) {
				image_incl->fFlag |= SLIM_IMAGEINC_ONERROR_FIRED;
				event_type = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_ERROR];
			}
		}
		break;
	case SLIM_PAGEEVENT_TYPEID_LOAD:
		if (!(image_incl->fFlag & SLIM_IMAGEINC_ONLOAD_FIRED)) {
			image_incl->fFlag |= SLIM_IMAGEINC_ONLOAD_POSTED;
			if (self->fFlag & SLIM_DEPOT_PERMIT_IMAGEEVENT) {
				image_incl->fFlag |= SLIM_IMAGEINC_ONLOAD_FIRED;
				event_type = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_LOAD];
			}
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TPageDepot_UnlocateItem(self, in_image_incl_pix);

	if (event_type == slim_nil) return;

	editor = TPageDepot_PageEditor(self);
	page_image_pix = TPageDepot_FirstChild(self, in_image_incl_pix);
	while (page_image_pix){
		page_image = TPageDepot_LockItem(self, page_image_pix);
		switch (page_image->fPageImageType){
		case SLIM_PAGEIMAGE_NORMAL:
			element_pix = page_image->fImageElement;
			slim_memset(&event, 0, sizeof(TPageEvent));
			event.u.Object.fEventType = event_type;
			event.u.Object.fCurrentFlag = event_type->fFlag;
			TPageEditor_FireEventAtElement(editor, element_pix, &event);
			break;
		case SLIM_PAGEIMAGE_BACKGROUND:
		case SLIM_PAGEIMAGE_LISTITEM:
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		TPageDepot_UnlockItem(self, page_image_pix);
		page_image_pix = TPageDepot_NextItem(self, page_image_pix);
	}
}

/* API */

slim_bool
TPageDepot_InitImageInclList(TPageDepot *self)
{
	slim_int i, flag;
	slim_bool ok;
	slim_pix pix, *p_pix;
	TPageInclusion_Image *image_incl;

	SLIM_PTR_UNINITIALIZE(p_pix);
	SLIM_INT_UNINITIALIZE(flag);

	self->fNotFoundImageIncl = self->fCorruptImageIncl = self->fLoadingImageIncl = slim_pix_nil;
	/* create dummy image inclusion whose url and content is nil */
	ok = slim_true;
	for(i=0; i < 3; i++){
		switch(i){
		case 0:
			p_pix = &self->fNotFoundImageIncl;
			flag = SLIM_IMAGEINC_NOTIMAGE|SLIM_IMAGEINC_NOTFOUND;
			break;
		case 1:
			p_pix = &self->fCorruptImageIncl;
			flag = SLIM_IMAGEINC_NOTIMAGE;
			break;
		case 2:
			p_pix = &self->fLoadingImageIncl;
			flag = SLIM_FLAG_NONE;
			break;
		}

		pix = TPageDepot_NewItem(self, sizeof(TPageInclusion_Image));
		if (pix == slim_pix_nil){
			ok = slim_false;
			break;
		}
		image_incl = TPageDepot_LocateItem(self, pix);
		slim_memset(image_incl, 0, sizeof(TPageInclusion_Image));
		image_incl->fBase.fOriginalType = SLIM_PAGEINCL_TYPE_IMAGE;
		image_incl->fBase.fInclusionType = SLIM_PAGEINCL_TYPE_IMAGE;
		image_incl->fState = SLIM_IMAGEINC_DORMANT;
		image_incl->fFlag |= flag;
		TPageDepot_UnlocateItem(self, pix);

		*p_pix = pix;
	}

	if(!ok)
		return slim_false;
	return slim_true;
}

void
TPageDepot_TidyDummyImageIncl(TPageDepot *self, slim_int in_method)
{
	slim_int i;
	slim_pix pix;
	TPageInclusion_Image *imgincl;

	SLIM_PIX_UNINITIALIZE(pix);

	for(i=0; i < 3; i++){
		switch(i){
		case 0:
			pix = self->fNotFoundImageIncl;
			break;
		case 1:
			pix = self->fCorruptImageIncl;
			break;
		case 2:
			pix = self->fLoadingImageIncl;
			break;
		}

		if(pix){
			imgincl = TPageDepot_LockItem(self, pix);
			TPageDepot_TidyImageInclusion(self, pix, imgincl, in_method);
			TPageDepot_ChangeInclusionType(self, &imgincl->fBase, SLIM_PAGEINCL_TYPE_IMAGE);
			TPageDepot_UnlockItem(self, pix);
		}
	}
}

slim_bool
TPageDepot_TidyImageInclusionX(TPageDepot *self, slim_pix in_pix, TPageInclusion_Image *in_inclusion, slim_bool in_reload, slim_int in_method)
{
	TDepotTree *tree;
	TDepotTreeVisit visit;
	TPageImage *page_image;
	slim_bool remove;

#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
	PRINT_IMAGE_URL(in_inclusion, "[LP_DEBUG]TPageDepot_TidyImageInclusionX: %s ");
#endif

	tree = &self->fTree;
	if (TDepotTree_BeginVisit(tree, in_pix, &visit)){
		for (page_image = TDepotTree_VisitFirstChild(tree, &visit); page_image; page_image = TDepotTree_VisitNext(tree, &visit)){
			if (page_image->fImage){
				TWWWImage_Delete(page_image->fImage);
				page_image->fImage = slim_nil;
			}
			if (!in_reload && page_image->fAltText){
				TString_Delete(page_image->fAltText);
				page_image->fAltText = slim_nil;
			}
			page_image->fDocWidth = -1;
			page_image->fDocHeight = -1;
		}
	}
	TDepotTree_EndVisit(tree, &visit);
	if (in_inclusion->fImage)
		TWWWImage_Delete(in_inclusion->fImage);

	if (in_inclusion->fDecoder) {
		(*in_inclusion->fDecoderInfo->fImageDecoderClass->fDeleteProc)(in_inclusion->fDecoder);
		if ((in_inclusion->fFlag & SLIM_IMAGEINC_ANIMATION) == 0) {
			self->fClass->fActiveDecoders--;
			SLIM_ASSERT(self->fClass->fActiveDecoders >= 0);
		} else {
			self->fClass->fActiveAnimeDecoders--;
			SLIM_ASSERT(self->fClass->fActiveAnimeDecoders >= 0);
		}
	}

	TPageDepot_ChangeInclusionType(self, &in_inclusion->fBase, SLIM_PAGEINCL_TYPE_BASE);

	if(in_reload)
		return slim_false;

	remove = slim_false;
	if(in_method == SLIM_DEPOT_RENOVATE){
		slim_pix cur_image, next_image;
		/* remove page image and update flag */
		cur_image = TPageDepot_FirstChild(self, in_pix);
		while (cur_image) {
			next_image = TPageDepot_NextItem(self, cur_image);
			TPageDepot_RemoveItem(self, cur_image);
			cur_image = next_image;
		}
		if(!in_inclusion->fBase.fContent)
			remove = slim_true;
	}else
		remove = slim_true;
	return remove;
}

static slim_int
TPageDepot_ImageDecodedSize(TPageDepot *self, void *in_cont, slim_int in_cur_len, slim_int in_whole_len,
							TPageInclusion_Image *in_incl, slim_int *out_width, slim_int *out_height)
{
	slim_int poll, w, h, max_pixels, max_width, max_height;

	max_pixels = self->fClass->fMaxPixelsPerDecodedPixelMap;
	if (in_incl->fFlag & SLIM_IMAGEINC_HAS_BACKGROUND) {
		max_width = in_incl->fLogicalWidth;
		max_height = in_incl->fLogicalHeight;
		SLIM_ASSERT(max_width > 0 && max_height > 0);
		TPageDepot_AdjustBackgroundImageSize(self, &max_width, &max_height);
	} else {
		TPageDepot_MaxImageWidthHeightX(self, &max_width, &max_height);
	}
	for (;;) {
		poll = (*in_incl->fDecoderInfo->fImageDecoderClass->fGetSizeProc)
					(in_cont, in_cur_len, in_whole_len, max_width, max_height, &w, &h);
		if (poll != SLIM_POLL_DONE || max_pixels >= w * h || max_pixels < 0)
			break;
		max_width  = (max_width  < 0) ? (w >> 1) : (max_width  >> 1);
		max_height = (max_height < 0) ? (h >> 1) : (max_height >> 1);
		if (max_width == 0 || max_height == 0) {
			poll = SLIM_POLL_ERROR;
			break;
		}
	}
	if (poll == SLIM_POLL_DONE) {
		if (w <= 0 || h <= 0) {
			poll = SLIM_POLL_ERROR;
		} else {
			*out_width = w;
			*out_height = h;
		}
	}
	return poll;
}

static void
TPageDepot_ImageDormant(TPageDepot *self, slim_pix in_pix, TPageInclusion_Image *in_incl)
{
	in_incl->fState = SLIM_IMAGEINC_DORMANT;
	in_incl->fFlag |= SLIM_IMAGEINC_NOTIMAGE;
	if(in_incl->fBase.fContent && !TContent_CheckDone(in_incl->fBase.fContent))
		TContent_Abort(in_incl->fBase.fContent);
	TPageDepot_NotifyImageEvent(self, in_pix, SLIM_PAGEEVENT_TYPEID_ERROR);
	TPageDepot_NotifyImageUpdate(self, in_pix, slim_pix_nil, SLIM_NOTIFYIMG_ENTIRE);
}

static slim_bool
TPageDepot_CheckRedecodeImage(TPageDepot *self, slim_pix in_pix, TPageInclusion_Image *in_incl)
{
	slim_vhandle content;
	void *p;
	slim_int content_len, current_len, w, h, poll;
	slim_bool wait;

	if ((in_incl->fFlag & (SLIM_IMAGEINC_NOTFOUND|SLIM_IMAGEINC_NOTIMAGE|
			SLIM_IMAGEINC_CORRUPT_IMAGE|SLIM_IMAGEINC_DECODEDSIZEAVAIL)) == SLIM_FLAG_NONE
		&& in_incl->fState != SLIM_IMAGEINC_NEEDOPEN
		&& in_incl->fState != SLIM_IMAGEINC_NEEDCONTENTTYPE
		&& in_incl->fState != SLIM_IMAGEINC_NEEDSIZE) {
		SLIM_ASSERT(in_incl->fWidth > 0 && in_incl->fHeight > 0);
		content = TContent_Content(in_incl->fBase.fContent);
		content_len = TContent_ContentLength(in_incl->fBase.fContent);
		current_len = TContent_CurrentLength(in_incl->fBase.fContent);
		p = slim_vhandle_lock(content);
		poll = TPageDepot_ImageDecodedSize(self, p, current_len, content_len, in_incl, &w, &h);
		slim_vhandle_unlock(content);
		if (poll != SLIM_POLL_DONE) {
			if (poll == SLIM_POLL_ERROR) {
				TPageDepot_ImageDormant(self, in_pix, in_incl);
			} else {
				SLIM_ASSERT(poll == SLIM_POLL_CONTINUE);
			}
			return slim_false;
		}
		if (w > in_incl->fWidth || h > in_incl->fHeight) {
			wait = in_incl->fFlag & SLIM_IMAGEINC_WAITDECODE;
			TPageDepot_ResetImageInclusion(self, in_pix);
			if (in_incl->fState == SLIM_IMAGEINC_NEEDCONTENTTYPE) {
				/* need TPageDepot_ImagePrepare() */
				TPageDepot_Browser(self)->fBrowserFlag |= SLIM_BROWSER_REQUEST_ONEMORE_PROGRESS;
#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
				PRINT_IMAGE_URL(in_incl, "[LP_DEBUG] TPageDepot_CheckRedecodeImage() requested ONEMORE_PROGRESS %s ");
#endif /*STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP*/
			}
			if (!wait)
				in_incl->fFlag &= ~SLIM_IMAGEINC_WAITDECODE;
			in_incl->fWidth = w;
			in_incl->fHeight = h;
		}
		in_incl->fFlag |= SLIM_IMAGEINC_DECODEDSIZEAVAIL;
	}
	return slim_true;
}

#define SLIM_DEPOT_MEAN_IMAGEHEADER_LEN	32

slim_int
TPageDepot_ImagePrepare(TPageDepot *self, slim_pix in_pix, TPageInclusion_Image *in_incl)
{
	slim_int crisis_type;
	slim_int content_type, content_len, current_len, poll, w, h, lw, lh, max_pixels;
	slim_vhandle content;
	void *p;
	TImageDecoderClass *decoder_class;
	TContent tcontent;
	slim_int sleep;

	/* change memory crisis_type */
	crisis_type = TBrowser_SetMemoryCrisisType(TPageDepot_Browser(self), SLIM_BROWSER_MEMORYCRISIS_IMAGE);

	tcontent = in_incl->fBase.fContent;
	if (tcontent == slim_nil) {
		SLIM_LOG_MSG(("content not created"));
		TBrowser_SetMemoryCrisisType(TPageDepot_Browser(self), crisis_type);
		return SLIM_INT_MAX;
	}
	content = TContent_Content(tcontent);
	if (content == slim_nil) {
		SLIM_LOG_MSG(("content not avail"));
		if(TContent_CheckDone(tcontent) && in_incl->fState != SLIM_IMAGEINC_DORMANT) {
			TPageDepot_ImageDormant(self, in_pix, in_incl);
		}
		TBrowser_SetMemoryCrisisType(TPageDepot_Browser(self), crisis_type);
		return SLIM_INT_MAX;
	}

	sleep = 0;

	switch (in_incl->fState) {
	case SLIM_IMAGEINC_NEEDCONTENTTYPE:
		if (TContent_IsTypeAvail(tcontent)) {
#ifdef SLIM_CONFIG_USE_MPG
			TString name;
			slim_char *char_name;
#endif /*SLIM_CONFIG_USE_MPG*/
			
			content_type = TContent_ContentType(tcontent);
			
#ifdef SLIM_CONFIG_USE_MPG
			TContent_MakeFileName(tcontent,&name);
			char_name=TString_Lock(name);
			if(slim_strstr(char_name,SLIM_T(".mpg1"))!=0&&content_type==SLIM_MIME_VIDEO_MPEG){
			
			content_type=SLIM_MIME_IMAGE_MPG;
			}
			TString_Unlock(name);
			TString_Delete(name);
#endif /*SLIM_CONFIG_USE_MPG*/
			/* content type is now determined */
			in_incl->fDecoderInfo = PageDepot_FindImageDecoder(self->fClass, content_type);
			if (!in_incl->fDecoderInfo && TContent_IsDRM(tcontent)) {
				TDRMUsageContext dummy;
				slim_int err;
				/* DRM */
				TDRMUsageContext_Initialize(&dummy);
				err = TContent_GetDRMMediaObject(tcontent, &dummy, slim_nil);
				if (err == SLIM_E_OK) {
					content_type = TContent_ContentType(tcontent);
					in_incl->fDecoderInfo = PageDepot_FindImageDecoder(self->fClass, content_type);
				} else if (err == SLIM_E_WOULDBLOCK) {
					sleep = 0;
					break;
				}
			}
			if (in_incl->fDecoderInfo) {
				in_incl->fState = SLIM_IMAGEINC_NEEDSIZE;
				goto again;
			}
			TPageDepot_ImageDormant(self, in_pix, in_incl);
			break;
		} else if (TContent_CheckDone(tcontent)) {
			/* whole content is transferred while its content type is not determined */
			TPageDepot_ImageDormant(self, in_pix, in_incl);
		}
		sleep = SLIM_INT_MAX;
		break;
	case SLIM_IMAGEINC_NEEDSIZE:
again:
		content = TContent_Content(tcontent);
		content_len = TContent_ContentLength(tcontent);
		current_len = TContent_CurrentLength(tcontent);
		if (current_len < SLIM_DEPOT_MEAN_IMAGEHEADER_LEN && !TContent_CheckDone(tcontent)) {
			/* Ugh! image decoders shold not use the whole length to detect end-of-file */
			sleep = SLIM_INT_MAX;
			break;
		}
		p = slim_vhandle_lock(content);
		if (!(in_incl->fFlag & SLIM_IMAGEINC_SIZEAVAIL) || (in_incl->fFlag & SLIM_IMAGEINC_RECALCSIZE)) {
			max_pixels = self->fClass->fMaxPixelsPerImage;
			decoder_class = in_incl->fDecoderInfo->fImageDecoderClass;
			poll = (*decoder_class->fGetSizeProc)(p, current_len, content_len, -1, -1, &lw, &lh);
			if (poll == SLIM_POLL_DONE && (lw <= 0 || lw > SLIM_SHORT_MAX || lh <= 0 || lh > SLIM_SHORT_MAX ||
				(max_pixels >= 0 && lw * lh > max_pixels))) {
				poll = SLIM_POLL_ERROR;
			}
			if (poll != SLIM_POLL_DONE) {
				slim_vhandle_unlock(content);
				if (poll == SLIM_POLL_ERROR) {
					TPageDepot_ImageDormant(self, in_pix, in_incl);
				} else {
					SLIM_ASSERT(poll == SLIM_POLL_CONTINUE);
				}
				break;
			}
			if ((in_incl->fFlag & SLIM_IMAGEINC_SIZEAVAIL) && (in_incl->fLogicalWidth == lw) && (in_incl->fLogicalHeight == lh)) {
				/* size is not changed */
			} else {
				in_incl->fLogicalWidth  = lw;
				in_incl->fLogicalHeight = lh;
				in_incl->fFlag |= SLIM_IMAGEINC_SIZEAVAIL;
				TPageDepot_NotifyImageSizeFixed(self, in_pix);
			}
		}
		if (!(in_incl->fFlag & SLIM_IMAGEINC_DECODEDSIZEAVAIL) || (in_incl->fFlag & SLIM_IMAGEINC_RECALCSIZE)) {
			poll = TPageDepot_ImageDecodedSize(self, p, current_len, content_len, in_incl, &w, &h);
			if (poll != SLIM_POLL_DONE) {
				slim_vhandle_unlock(content);
				if (poll == SLIM_POLL_ERROR) {
					TPageDepot_ImageDormant(self, in_pix, in_incl);
				} else {
					SLIM_ASSERT(poll == SLIM_POLL_CONTINUE);
				}
				break;
			}
			in_incl->fWidth = w;
			in_incl->fHeight = h;
			in_incl->fFlag |= SLIM_IMAGEINC_DECODEDSIZEAVAIL;
		}
		in_incl->fFlag &= ~SLIM_IMAGEINC_RECALCSIZE;
		slim_vhandle_unlock(content);
		in_incl->fState = SLIM_IMAGEINC_NEEDDECODE;
		break;
	case SLIM_IMAGEINC_NEEDDECODE:
#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP 
		/* If this was deleted during the last memory crisis while it was invisible */
		if (in_incl->fFlag & SLIM_IMAGEINC_SWAPPED_INVISIBLE) {
		  slim_bool mark_decode = slim_false;
		  
		  /* Check if in the meantime it became visible */
		 if (slim_true == in_incl->fVisible) {
			  /* This allows it to be decoded on the next ImageDecodeProgress call*/
			  mark_decode = slim_true;
		  } else {
			  /* Update the visible/invisible status of the images */
			  TPageDepot_MaintainVisibleImages(self);
			  /* Check if in the meantime it became visible */
			  if (slim_true == in_incl->fVisible)
			  {
				  /* This allows it to be decoded on the next ImageDecodeProgress call*/
				  mark_decode = slim_true;
			  }
		  }
		  if (mark_decode) {
				  in_incl->fFlag &= ~SLIM_IMAGEINC_SWAPPED_INVISIBLE;
				  PRINT_IMAGE_URL(in_incl, "[LP_DEBUG] TPageDepot_ImagePrepare() PREPARING MARK FOR DECODE %s ");
		  }
		}	
		/* FALL THROUGH */
#endif /* STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP */
	case SLIM_IMAGEINC_PROGRESS:
		sleep = SLIM_INT_MAX;
		break;
	}

	if ((in_incl->fState == SLIM_IMAGEINC_NEEDOPEN) ||
		(in_incl->fState == SLIM_IMAGEINC_DORMANT)) {
		sleep = SLIM_INT_MAX;
	}	
	TBrowser_SetMemoryCrisisType(TPageDepot_Browser(self), crisis_type);
	return sleep;
}

slim_int
TPageDepot_ImageDecodeProgress(TPageDepot *self, slim_pix in_pix, TPageInclusion_Image *in_incl, slim_bool *inout_again)
{
	slim_int crisis_type;
	slim_int content_len, current_len, poll;
	slim_vhandle content;
	slim_bool need_update;
	void *p;
	TImageDecoderClass *decoder_class;
	TContent tcontent;
	iTWWWImage *img;
	slim_int sleep;
	slim_bool is_last_loop;
	slim_int notify_event;

	/* change memory crisis_type */
	crisis_type = TBrowser_SetMemoryCrisisType(TPageDepot_Browser(self), SLIM_BROWSER_MEMORYCRISIS_IMAGE);

	tcontent = in_incl->fBase.fContent;
	if (tcontent == slim_nil){
		if (TPageInclusion_IsWaitForReply(&in_incl->fBase) ||
			(in_incl->fBase.fInclFlag & SLIM_PAGEINCL_FLAG_DELETE_CONTENT) ||
			(in_incl->fState == SLIM_IMAGEINC_NEEDOPEN) ||
			(in_incl->fState == SLIM_IMAGEINC_DORMANT)) {
			TBrowser_SetMemoryCrisisType(TPageDepot_Browser(self), crisis_type);
			return SLIM_INT_MAX;
		}
		SLIM_LOG_MSG(("content not created"));
		TPageDepot_ImageDormant(self, in_pix, in_incl);
		TBrowser_SetMemoryCrisisType(TPageDepot_Browser(self), crisis_type);
		return SLIM_INT_MAX;
	}
	content = TContent_Content(tcontent);
	if (content == slim_nil){
		SLIM_LOG_MSG(("content not avail"));
		if(TContent_CheckDone(tcontent) && in_incl->fState != SLIM_IMAGEINC_DORMANT)
			TPageDepot_ImageDormant(self, in_pix, in_incl);

		TBrowser_SetMemoryCrisisType(TPageDepot_Browser(self), crisis_type);
		return SLIM_INT_MAX;
	}

	sleep = 0;
	notify_event = SLIM_PAGEEVENT_TYPEID_NONE;

	if (!TPageDepot_CheckRedecodeImage(self, in_pix, in_incl))
		goto exit;
	switch (in_incl->fState){
	case SLIM_IMAGEINC_NEEDCONTENTTYPE:
	case SLIM_IMAGEINC_NEEDSIZE:
		sleep = SLIM_INT_MAX;
		break;
	case SLIM_IMAGEINC_NEEDDECODE:
		if (in_incl->fFlag & SLIM_IMAGEINC_WAITDECODE &&
			!(self->fFlag & SLIM_DEPOT_ENABLE_START_DECODE_IMAGE) &&
			(in_incl->fFlag & (SLIM_IMAGEINC_ONLOAD_FIRED | SLIM_IMAGEINC_ONLOAD_POSTED | SLIM_IMAGEINC_ONERROR_FIRED | SLIM_IMAGEINC_ONERROR_POSTED)) == SLIM_FLAG_NONE &&
			TContent_CheckDone(tcontent)) {
			notify_event = TContent_IsError(tcontent) ? SLIM_PAGEEVENT_TYPEID_ERROR : SLIM_PAGEEVENT_TYPEID_LOAD;
		}
		if ((in_incl->fFlag & (SLIM_IMAGEINC_WAITDECODE|SLIM_IMAGEINC_WAITREQUEST)) ||
#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
			(in_incl->fFlag & (SLIM_IMAGEINC_WAITDECODE|SLIM_IMAGEINC_SWAPPED_INVISIBLE)) ||
#endif
			((self->fClass->fMaxActiveDecoders > 0) && (self->fClass->fActiveDecoders >= self->fClass->fMaxActiveDecoders))) {
			
#ifdef DRAWATONCE_EXPERIMENTAL_FIX
			if(!in_incl->fWasAlreadyDeletedByMC){
#endif /*DRAWATONCE_EXPERIMENTAL_FIX*/
				SLIM_DP(("Checking the inclusions flag check, time : %d>[%s],  fState is [%d]", slimGetTickCountPeer(), TURLString_Lock( in_incl->fBase.fRequestURL ),in_incl->fState));
				TURLString_Unlock( in_incl->fBase.fRequestURL );	
				sleep = SLIM_INT_MAX;
				break;
#ifdef DRAWATONCE_EXPERIMENTAL_FIX
			}
#endif /*DRAWATONCE_EXPERIMENTAL_FIX*/


		}
		decoder_class = in_incl->fDecoderInfo->fImageDecoderClass;
		in_incl->fDecoder = (*decoder_class->fNewProc)(decoder_class);
		if (in_incl->fDecoder == slim_nil){
			TPageDepot_ImageDormant(self, in_pix, in_incl);
			break;
		}
		/* active decoder */
		if (in_incl->fFlag & SLIM_IMAGEINC_ANIMATION) {
			self->fClass->fActiveAnimeDecoders++;	/* maybe re-decoded */
		} else {
			self->fClass->fActiveDecoders++;
		}
		in_incl->fState = SLIM_IMAGEINC_PROGRESS;
		in_incl->fDecodedFrames = 0;
		in_incl->fKeepFrames = SLIM_IMAGEINCL_MAX_DECODED_IMAGE;
		/* through */
	case SLIM_IMAGEINC_PROGRESS:
		if (in_incl->fDecodedFrames >= in_incl->fKeepFrames) {
			sleep = SLIM_INT_MAX;
			break;
		}
		if((self->fFlag & SLIM_DEPOT_SUSPEND_IMG_ANIMATION) &&
		   TWWWImage_Frames(in_incl->fImage) > 1){
			in_incl->fNextFrameExpire = slimGetTickCount() + SLIM_IMAGEINC_UPDATEPERIOD;
			in_incl->fFlag |= SLIM_IMAGEINC_EXPIREUNCERTAIN;
			sleep = SLIM_INT_MAX;
			break;
		}
#ifdef STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP
/*
	If we pass through PROGRESS state although we were in NEEDDECODE state and we have deleted the content because of a memory crisis, it mights create crash because in PROGRESS state we use the content.
*/
		if(in_incl->fFlag & SLIM_IMAGEINC_RESTART_INCLUSION){
			sleep = SLIM_INT_MAX;
			break;
		}
#endif /* STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP */
		decoder_class = in_incl->fDecoderInfo->fImageDecoderClass;
		content = TContent_Content(tcontent);
		content_len = TContent_ContentLength(tcontent);
		current_len = TContent_CurrentLength(tcontent);
               /* Assume content A is 100KB and 50KB was received and then
                  aborted. When NF3 reloads A by range request, the return value
                  of TContent_ContentLength is -1 before receiving header, 50KB
                  when received header, 100KB when receiving body data.
                  when content_len == current_len, TImageDecoder_Progress considers
                  it as end of data and may return SLIM_POLL_ERROR.
                  content_len is overidden as workaround */
		if (!TContent_CheckDone(tcontent)) {
			if (content_len == current_len) {
				content_len = -1;
			}
		}
		p = slim_vhandle_lock(content);

		SLIM_ASSERT(content_len == -1 || current_len <= content_len);
		SLIM_LOG_FUNCENTER(TImageDecoderClass, ProgressProc, in_incl->fDecoder, ("Current=%d Content=%d w=%d h=%d", current_len, content_len, in_incl->fWidth, in_incl->fHeight));
		poll = (*decoder_class->fProgressProc)(in_incl->fDecoder, in_incl->fImage, p, current_len, content_len,
											   in_incl->fWidth, in_incl->fHeight /* Ugh!: safe? */);
		SLIM_LOG_FUNCEXIT(("ret=%s", slimGetPollName(poll)));
		slim_vhandle_unlock(content);
		if (!TBrowserPane_AnimateImage(self->fPane) || (TPageDepot_WindowFlag(self) & SLIM_BRWIN_FLAG_BATCHMODE)) {
			img = TWWWImage_Locate(in_incl->fImage);
			if (img->fFrames == 1 && (poll & SLIM_DECODER_SIGFRAMEBITS)) {
				poll |= SLIM_POLL_DONEBIT;
			}
			TWWWImage_Unlocate(in_incl->fImage);
		} else if ((poll & (SLIM_DECODER_SIGFRAMEBITS | SLIM_POLL_DONEBIT)) != 0 &&
			(in_incl->fFlag & SLIM_IMAGEINC_ANIMATION) == 0 && 
			TWWWImage_Frames(in_incl->fImage) > 1) {
			self->fClass->fActiveDecoders--;
			self->fClass->fActiveAnimeDecoders++;
			in_incl->fFlag |= SLIM_IMAGEINC_ANIMATION;
			SLIM_ASSERT(self->fClass->fActiveDecoders >= 0);
		}
		if (poll & SLIM_DECODER_SIGFRAMEBITS) {
			notify_event = SLIM_PAGEEVENT_TYPEID_LOAD;
			in_incl->fFlag |= SLIM_IMAGEINC_VALID_IMAGE;
			in_incl->fDecodedFrames++;
			if (in_incl->fFlag & SLIM_IMAGEINC_FRAMESDETERMINED &&
				in_incl->fDecodedFrames == TWWWImage_Frames(in_incl->fImage)) {
				in_incl->fTidyFrame = 0;
				poll |= SLIM_POLL_DONEBIT;
			}
			if (in_incl->fFlag & SLIM_IMAGEINC_EXPIREUNCERTAIN) {
				in_incl->fNextFrameExpire = slimGetTickCount();
				in_incl->fFlag &= ~SLIM_IMAGEINC_EXPIREUNCERTAIN;
			}
		}

		if (poll & SLIM_POLL_DONEBIT){
			in_incl->fFlag |= SLIM_IMAGEINC_FRAMESDETERMINED;
			if((poll & SLIM_POLL_ERROR) == SLIM_POLL_ERROR){
				in_incl->fFlag |= SLIM_IMAGEINC_CORRUPT_IMAGE;
#if defined SLIM_CONFIG_USE_GFX_IMAGE_GIF_DECODER || defined SLIM_CONFIG_USE_GFX_IMAGE_JPEG_DECODER || defined SLIM_CONFIG_USE_GFX_IMAGE_PNG_DECODER || defined SLIM_CONFIG_USE_EXT_IMAGE_JPEG_DECODER || defined SLIM_CONFIG_USE_EXT_IMAGE_PNG_DECODER || defined SLIM_CONFIG_USE_MPG
				in_incl->fDecodedFrames = TWWWImage_DecodedFrames(in_incl->fImage);
#endif
			}
			if(TWWWImage_DecodedFrames(in_incl->fImage) > 0){
				in_incl->fFlag |= SLIM_IMAGEINC_VALID_IMAGE;
			}
			(*decoder_class->fDeleteProc)(in_incl->fDecoder);
			if ((in_incl->fFlag & SLIM_IMAGEINC_ANIMATION) == 0) {
				self->fClass->fActiveDecoders--;
				SLIM_ASSERT(self->fClass->fActiveDecoders >= 0);
			} else {
				self->fClass->fActiveAnimeDecoders--;
				SLIM_ASSERT(self->fClass->fActiveAnimeDecoders >= 0);
			}
			img = TWWWImage_Locate(in_incl->fImage);
			need_update = (poll & SLIM_POLL_ERROR) == SLIM_POLL_ERROR;
			is_last_loop = img->fLoops > 0 && img->fCurLoop == img->fLoops - 1;
			TWWWImage_Unlocate(in_incl->fImage);
			if (is_last_loop || in_incl->fDecodedFrames == TWWWImage_Frames(in_incl->fImage) ||
				(poll & SLIM_POLL_ERROR) == SLIM_POLL_ERROR) {
				/* A decoder stops */
				in_incl->fDecoder = slim_nil;
				/*in_incl->fState = SLIM_IMAGEINC_DORMANT;*/
#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
				PRINT_IMAGE_URL(in_incl, "[LP_DEBUG] TPageDepot_ImageDecodeProgress : DECODING %s END ");
				SLIM_DP(("[LP_DEBUG] TPageDepot_ImageDecodeProgress : used mem: %8d ", slimMemoryAltTotalAllocatedMemory()));
				/* mark the last drawing time - in this case the decoding time, as this wasn't yet drawn */
				in_incl->fLastDrawTimeStamp = slimGetTickCountPeer();
#endif
				if (!TWWWImage_Optimize(in_incl->fImage)) {
					in_incl->fFlag |= SLIM_IMAGEINC_NOTIMAGE | SLIM_IMAGEINC_ALLBITS;
					in_incl->fState = SLIM_IMAGEINC_DORMANT;
					break;
				}
			} else {
				/* A decoder continues (active animation decoder) */
				in_incl->fDecoder = (*decoder_class->fNewProc)(decoder_class);
				if (in_incl->fDecoder == slim_nil){
					in_incl->fState = SLIM_IMAGEINC_DORMANT;
					in_incl->fFlag |= SLIM_IMAGEINC_NOTIMAGE | SLIM_IMAGEINC_ALLBITS;
					break;
				}
				in_incl->fFlag |= SLIM_IMAGEINC_ANIMATION;
				self->fClass->fActiveAnimeDecoders++;
				break;
			}
			if(need_update)
				TPageDepot_NotifyImageUpdate(self, in_pix, slim_pix_nil, SLIM_NOTIFYIMG_ENTIRE);
			in_incl->fState = SLIM_IMAGEINC_DORMANT;
		} else if (poll == SLIM_POLL_SLEEP) {
			sleep = SLIM_INT_MAX;
		} else if (poll == SLIM_POLL_CONTINUE) {
			*inout_again = slim_true;
		} else if (poll == SLIM_POLL_BREAK) {
			/* nop */
		}
		break;
	}
	if (notify_event != SLIM_PAGEEVENT_TYPEID_NONE)
		TPageDepot_NotifyImageEvent(self, in_pix, notify_event);
exit:
	if ((in_incl->fState == SLIM_IMAGEINC_NEEDOPEN) ||
		(in_incl->fState == SLIM_IMAGEINC_DORMANT))
		sleep = SLIM_INT_MAX;

	TBrowser_SetMemoryCrisisType(TPageDepot_Browser(self), crisis_type);
	return sleep;
}

slim_int
TPageDepot_ImageDisplayProgress(TPageDepot *self, slim_pix in_pix, TPageInclusion_Image *in_incl)
{
	iTWWWImage *i_image;
	TWWWPixelMap *pixmap, *pixmap_next;
	slim_int curframe, delay_time, sleep, flag;
	slim_bool is_last_loop, increment, entire;
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE
    slim_int frames = 0; /* beirong_nds */
    iTWWWImage *img = slim_nil; /* beirong_nds */
#endif /* ASE_SLIM_CONFIG_USE_DRAWATONCE */

	if (in_incl->fBase.fRequestURL == slim_nil)
		return SLIM_INT_MAX;
	if (!(in_incl->fFlag & SLIM_IMAGEINC_DISPLAYPERMITTED))
		return SLIM_INT_MAX;
	if (in_incl->fFlag & SLIM_IMAGEINC_ALLBITS)
		return SLIM_INT_MAX;
	if (in_incl->fState != SLIM_IMAGEINC_PROGRESS && in_incl->fState != SLIM_IMAGEINC_DORMANT)
		return SLIM_INT_MAX;
	i_image = TWWWImage_Lock(in_incl->fImage);
	curframe = i_image->fCurFrame;
	if (i_image->fFrames == 0)
		goto escape;
	if (in_incl->fNextFrameExpire - slimGetTickCount() > 0)
		goto escape;
	if (curframe != -1){
		SLIM_ASSERT(i_image->fFrames > 1);
		is_last_loop = i_image->fLoops > 0 && i_image->fCurLoop == i_image->fLoops - 1;
		if (i_image->fCurFrame == (i_image->fFrames - 1)){
			if(!(in_incl->fFlag & SLIM_IMAGEINC_FRAMESDETERMINED)){
				increment = slim_false;
			}else if (is_last_loop) {
				increment = slim_true;
			}else{
				pixmap_next = TWWWImage_LockPixelMap(in_incl->fImage, 0);
				increment = pixmap_next->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_DECODED;
				TWWWImage_UnlockPixelMap(in_incl->fImage, 0);
			}
			if (increment) {
				if (i_image->fLoops == 0)	/* infinite */
					i_image->fCurLoop = 1;	/* to avoid overflow */
				else
					i_image->fCurLoop++;
				if (i_image->fCurLoop == i_image->fLoops){
					in_incl->fFlag |= SLIM_IMAGEINC_ALLBITS;
				}else{
					i_image->fCurFrame = 0;
				}
			}
		}else{
			pixmap_next = TWWWImage_LockPixelMap(in_incl->fImage, curframe + 1);
			if (pixmap_next->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_DECODED){
				i_image->fCurFrame = curframe + 1;
			}
			TWWWImage_UnlockPixelMap(in_incl->fImage, curframe + 1);
		}
		if (i_image->fCurFrame == curframe){
			in_incl->fNextFrameExpire = slimGetTickCount() + SLIM_IMAGEINC_UPDATEPERIOD;
			in_incl->fFlag |= SLIM_IMAGEINC_EXPIREUNCERTAIN;
			goto escape;
		}
		curframe = i_image->fCurFrame;
	}
	pixmap = TWWWImage_LockPixelMap(in_incl->fImage, curframe);
	if ((self->fClass->fMaxImageDelayTime > 0) && (pixmap->fDelayTime > self->fClass->fMaxImageDelayTime))
		delay_time = self->fClass->fMaxImageDelayTime;
	else if ((self->fClass->fMinImageDelayTime > 0) && (pixmap->fDelayTime < self->fClass->fMinImageDelayTime))
		delay_time = self->fClass->fMinImageDelayTime;
	else
		delay_time = pixmap->fDelayTime;
		
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE
	/* beirong_nds */	
	{
        img = TWWWImage_Locate(in_incl->fImage);
		frames = img->fFrames;
		TWWWImage_Unlocate(in_incl->fImage);
	}
#endif /* ASE_SLIM_CONFIG_USE_DRAWATONCE */
	
	if (i_image->fCurFrame == -1){
		entire = (pixmap->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_DECODED) ? slim_true : slim_false;
		if (pixmap->fDirtyLines != 0 || entire) {
			flag = entire ? (SLIM_NOTIFYIMG_ENTIRE | SLIM_NOTIFYIMG_1ST_FRAME_DECODED) : SLIM_FLAG_NONE;
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE
			if (TPageDepot_Browser(self)->fEnableDrawAtOnce) /* beirong_nds */
			{
#ifndef DRAWATONCE_EXPERIMENTAL_FIX //we can update image even if it's gif 
				if (frames > 1)
				{
#endif /*DRAWATONCE_EXPERIMENTAL_FIX*/
					TPageDepot_NotifyImageUpdate(self, in_pix, slim_pix_nil /* all page image */, flag);
#ifndef DRAWATONCE_EXPERIMENTAL_FIX
				}
#endif /*DRAWATONCE_EXPERIMENTAL_FIX*/
			}
			else{
				TPageDepot_NotifyImageUpdate(self, in_pix, slim_pix_nil /* all page image */, flag);
			}
#else
			TPageDepot_NotifyImageUpdate(self, in_pix, slim_pix_nil /* all page image */, flag);
#endif /* ASE_SLIM_CONFIG_USE_DRAWATONCE */
			pixmap->fDirtyLines = 0;
		}
		if (entire){
			if (in_incl->fState == SLIM_IMAGEINC_DORMANT && i_image->fFrames == 1){
				i_image->fCurFrame = 0;
				in_incl->fFlag |= SLIM_IMAGEINC_ALLBITS;
			}else if (i_image->fFrames > 1){
				in_incl->fNextFrameExpire = slimGetTickCount() + delay_time;
				in_incl->fFlag &= ~SLIM_IMAGEINC_EXPIREUNCERTAIN;
				i_image->fCurFrame = 0;
				in_incl->fTidyFrame = 0;
			}else{
				in_incl->fNextFrameExpire = slimGetTickCount() + SLIM_IMAGEINC_UPDATEPERIOD;
				in_incl->fFlag |= SLIM_IMAGEINC_EXPIREUNCERTAIN;
			}
		}else{
			in_incl->fNextFrameExpire = slimGetTickCount() + SLIM_IMAGEINC_UPDATEPERIOD;
			in_incl->fFlag |= SLIM_IMAGEINC_EXPIREUNCERTAIN;
		}
	}else{
		flag = SLIM_NOTIFYIMG_ENTIRE;
		if (i_image->fCurFrame == 0)
			flag |= SLIM_NOTIFYIMG_1ST_FRAME_DECODED;
		TPageDepot_NotifyImageUpdate(self, in_pix, slim_pix_nil /* all page image */, flag);
		pixmap->fDirtyLines = 0;
		in_incl->fNextFrameExpire = slimGetTickCount() + delay_time;
	}
	TWWWImage_UnlockPixelMap(in_incl->fImage, curframe);
escape:
	if (i_image->fFrames == 0)
		sleep = SLIM_INT_MAX;
	else {
		sleep = in_incl->fNextFrameExpire - slimGetTickCount();
		if (sleep < 0)
			sleep = 0;
	}
	/* tidy frame */
	if (i_image->fFrames > 1 && i_image->fCurFrame != -1 && in_incl->fTidyFrame != i_image->fCurFrame) {
		is_last_loop = i_image->fLoops > 0 && i_image->fCurLoop == i_image->fLoops - 1;
		if ((in_incl->fState == SLIM_IMAGEINC_PROGRESS && in_incl->fDecodedFrames >= in_incl->fKeepFrames)
			|| (is_last_loop && in_incl->fTidyFrame < i_image->fCurFrame)) {
			if (in_incl->fDecoder)
				(*in_incl->fDecoderInfo->fImageDecoderClass->fTidyFrameProc)(in_incl->fDecoder, in_incl->fImage, in_incl->fTidyFrame);
			else
				TWWWImage_TidyFrame(in_incl->fImage, in_incl->fTidyFrame);
			in_incl->fTidyFrame++;
			if (in_incl->fTidyFrame == i_image->fFrames) {
				SLIM_ASSERT(in_incl->fFlag & SLIM_IMAGEINC_FRAMESDETERMINED);
				in_incl->fTidyFrame = 0;
			}
			in_incl->fDecodedFrames--;
			if (in_incl->fState == SLIM_IMAGEINC_PROGRESS)
				sleep = 0; /* decode next frame */
		}
	}
	TWWWImage_Unlock(in_incl->fImage);

	if(self->fFlag & SLIM_DEPOT_SUSPEND_IMG_ANIMATION)
		sleep = SLIM_INT_MAX;
	return sleep;
}

static slim_pix
TPageDepot_FindImageInclusion(TPageDepot *self, TURLString in_url, slim_bool in_loaded, slim_bool in_not_loaded)
{
	TPageInclForeachArg arg;

	arg.fType = SLIM_PAGEINCL_FOREACH_FIND_IMG;
	arg.u.FindImg.fLoaded = in_loaded;
	arg.u.FindImg.fNotLoaded = in_not_loaded;
	arg.u.FindImg.fURL = in_url;
	return TPageDepot_ForeachInclusion(self, slim_pix_nil, &arg);	
}

static slim_pix
TPageDepot_LoadImageX(TPageDepot *self, slim_pix in_page_image_pix, slim_bool in_share)
{
	TPageEditor *editor;
	TPageInclusion *incl;
	TPageInclusion_Image *image_incl;
	TPageImage *page_image;
	TURLString image_url;
	slim_pix page_image_pix, image_incl_pix, prev_image_incl_pix;
	slim_bool root, is_image, found;

	editor = TPageDepot_PageEditor(self);
	page_image_pix = in_page_image_pix;
	if (page_image_pix == slim_nil) {
		return slim_pix_nil;
	}
	prev_image_incl_pix = TPageDepot_ParentItem(self, page_image_pix);
	if (prev_image_incl_pix == slim_pix_nil) {
		return slim_pix_nil;
	}
	incl = TPageDepot_LockItem(self, prev_image_incl_pix);
	is_image = (incl->fInclusionType == SLIM_PAGEINCL_TYPE_IMAGE);
	image_url = incl->fRequestURL;
	if (!is_image || image_url == slim_nil) {
		TPageDepot_UnlockItem(self, prev_image_incl_pix);
		return slim_pix_nil;
	}
	root = TURLString_EqualUS(image_url, TContent_URL(self->fPane->fContent));
	if (root) {
		if (incl->fContent == slim_nil) {
			incl->fContent = TContent_Duplicate(self->fPane->fContent);
		}
		image_incl_pix = prev_image_incl_pix;
	} else {
		TPageDepot_ForceRequestImageUS(self, image_url, &image_incl_pix);
	}
	TPageDepot_UnlockItem(self, prev_image_incl_pix);
	if (root)
		prev_image_incl_pix = slim_pix_nil;
	if (image_incl_pix != slim_pix_nil && image_incl_pix != prev_image_incl_pix) {
		image_incl = TPageDepot_LocateItem(self, image_incl_pix);
		image_incl->fFlag |= SLIM_IMAGEINC_DISPLAYPERMITTED;
		if (image_incl->fState == SLIM_IMAGEINC_NEEDOPEN)
			image_incl->fState = SLIM_IMAGEINC_NEEDCONTENTTYPE;
		TPageDepot_UnlocateItem(self, image_incl_pix);
		while (prev_image_incl_pix != slim_pix_nil) {
			if (page_image_pix != slim_pix_nil) {
				/* re-chain PageImage from unloaded incl pix to loaded incl pix */
				TPageDepot_ChainChildLast(self, image_incl_pix, page_image_pix);
				page_image = TPageDepot_LocateItem(self, page_image_pix);
				page_image->fPageImageFlag &= SLIM_PAGEIMAGE_IMAGEINPUT;
				if (page_image->fImage != slim_nil) {
					TWWWImage_Delete(page_image->fImage);
					page_image->fImage = slim_nil;
				}
				TPageDepot_UnlocateItem(self, page_image_pix);
				if (!TPageDepot_NotifyImageSizeChanged(self, page_image_pix, SLIM_FLAG_NONE)
					&& !(editor->fEditorFlag & SLIM_EDITOR_DRAWING)) {
					/* invalidate now */
					TPageDepot_NotifyImageUpdate(self, image_incl_pix, page_image_pix, SLIM_NOTIFYIMG_ENTIRE);
				}
			}
			if (TPageDepot_FirstChild(self, prev_image_incl_pix) == slim_pix_nil) {
				image_incl = TPageDepot_LockItem(self, prev_image_incl_pix);
				TPageDepot_TidyImageInclusion(self, prev_image_incl_pix, image_incl, slim_false);
				TPageDepot_TidyInclusion(self, prev_image_incl_pix, &image_incl->fBase);
				TPageDepot_UnlockItem(self, prev_image_incl_pix);
				TPageDepot_RemoveItem(self, prev_image_incl_pix);
			}

			/* search other PageImage to re-chain */
			/* in_share:true   all PageImage */
			/* in_share:false  PageImage without EditorElement  i.e. JS new Image() */
			page_image_pix = slim_pix_nil;
			prev_image_incl_pix = TPageDepot_FindImageInclusion(self, image_url, slim_false, slim_true);
			if (prev_image_incl_pix != slim_pix_nil) {
				page_image_pix = TPageDepot_FirstChild(self, prev_image_incl_pix);
			}
			if (!in_share) {
				while (page_image_pix != slim_pix_nil) {
					page_image = TPageDepot_LocateItem(self, page_image_pix);
					found = (page_image->fImageElement == slim_pix_nil);
					TPageDepot_UnlocateItem(self, page_image_pix);
					if (found)
						break;
					page_image_pix = TPageDepot_NextItem(self, page_image_pix);
				}
				if (page_image_pix == slim_pix_nil)
					prev_image_incl_pix = slim_pix_nil;
			}
		}
	}
	return image_incl_pix;
}

slim_bool
TPageDepot_LoadImage(TPageDepot *self, slim_pix in_page_image_pix, slim_bool in_share)
{
	slim_pix image_incl_pix;

	/* request image */
	image_incl_pix = TPageDepot_LoadImageX(self, in_page_image_pix, in_share);
	if (image_incl_pix == slim_pix_nil)
		return slim_false;

	/* on demand decoding */
	TBrowserPane_DeleteDispensableImage(self->fPane, image_incl_pix, slim_false);
	return slim_true;
}

static slim_bool
TPageDepot_ResetImageInclusionX(TPageDepot *self, slim_pix in_image_incl_pix, slim_bool in_reset_posted)
{
	slim_bool result = slim_false;
	TPageInclusion_Image *image_incl;

	if (in_image_incl_pix == slim_pix_nil)
		return result;

	image_incl = TPageDepot_LockItem(self, in_image_incl_pix);

#ifdef STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP
/*	It might happen that content is already null when we reset the pixmap.
	In this case nothing has to be done. */
	if(!image_incl->fBase.fContent) {
		TPageDepot_UnlockItem(self, in_image_incl_pix);
		return result;
	}
#endif /* STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP */

#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
/*	It might happen that when we are drawing an image as a background in repetition, 
	the image source from which we copy is deleted by the mem crisis handler.
	This flag prevents such a behavior. */
	if (image_incl->fFlag & SLIM_IMAGEINC_DRAWING_BG) {
		PRINT_IMAGE_URL(image_incl, "[LP_DEBUG] TPageDepot_ResetImageInclusionX() preventing used bgimage deletion: %s");
		TPageDepot_UnlockItem(self, in_image_incl_pix);
		return result;
	}
#endif /*STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP*/

	if (SLIM_PREF_WAITDECODEIMAGE_DISABLED == TBrowserWindow_WaitDecodeImage(TPageDepot_BrowserWindow(self)))
		image_incl->fFlag &= ~SLIM_IMAGEINC_WAITDECODE;
	else
		image_incl->fFlag |= SLIM_IMAGEINC_WAITDECODE;

	if (image_incl->fState != SLIM_IMAGEINC_PROGRESS &&
		image_incl->fState != SLIM_IMAGEINC_DORMANT) {
		TPageDepot_UnlockItem(self, in_image_incl_pix);
		return result;
	}

	image_incl->fFlag &= ~SLIM_IMAGEINC_FRAMESDETERMINED;
	image_incl->fFlag &= ~SLIM_IMAGEINC_ALLBITS;
	if (in_reset_posted) {
		image_incl->fFlag &= ~(SLIM_IMAGEINC_ONLOAD_POSTED | SLIM_IMAGEINC_ONLOAD_FIRED);
		image_incl->fFlag &= ~(SLIM_IMAGEINC_ONERROR_POSTED | SLIM_IMAGEINC_ONERROR_FIRED);
	} else {
		if ((image_incl->fFlag & (SLIM_IMAGEINC_ONLOAD_POSTED|SLIM_IMAGEINC_ONLOAD_FIRED))
			== SLIM_IMAGEINC_ONLOAD_POSTED)
			image_incl->fFlag &= ~SLIM_IMAGEINC_ONLOAD_POSTED;
		if ((image_incl->fFlag & (SLIM_IMAGEINC_ONERROR_POSTED|SLIM_IMAGEINC_ONERROR_FIRED))
			== SLIM_IMAGEINC_ONERROR_POSTED)
			image_incl->fFlag &= ~SLIM_IMAGEINC_ONERROR_POSTED;
	}

	image_incl->fState = SLIM_IMAGEINC_NEEDCONTENTTYPE;

	if(image_incl->fDecoder){
		(*image_incl->fDecoderInfo->fImageDecoderClass->fDeleteProc)(image_incl->fDecoder);
		image_incl->fDecoder = slim_nil;
		if ((image_incl->fFlag & SLIM_IMAGEINC_ANIMATION) == 0) {
			self->fClass->fActiveDecoders--;
			SLIM_ASSERT(self->fClass->fActiveDecoders >= 0);
		} else {
			self->fClass->fActiveAnimeDecoders--;
			SLIM_ASSERT(self->fClass->fActiveAnimeDecoders >= 0);
		}
		result = slim_true;
	}

#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
	PRINT_IMAGE_URL(image_incl, "[LP_DEBUG]TPageDepot_ResetImageInclusionX: %s ");
	gPixmapDeleted = slim_true;
#endif
	TWWWImage_Reset(image_incl->fImage);
	image_incl->fTidyFrame = -1;
	image_incl->fNextFrameExpire = slimGetTickCount();
	TPageDepot_UnlockItem(self, in_image_incl_pix);
	return result;
}

slim_bool
TPageDepot_ResetImageInclusion(TPageDepot *self, slim_pix in_image_incl_pix)
{
	return TPageDepot_ResetImageInclusionX(self, in_image_incl_pix, slim_false);
}

static slim_bool
TPageDepot_IsPageImgOutOfRect(TPageDepot *self, slim_pix in_pix, TPageImage *in_img, TRect *in_rect)
{
	TPageEditor *editor;
	TRect r;
	slim_bool out_of_rect;

	editor = TPageDepot_PageEditor(self);
	if(!in_rect)
		return slim_true;
	if(in_pix == editor->fPageLayout->fCanvasStyle.fBackgroundImage)
		return slim_false;
	if (!TPageDepot_PageImageRect(self, in_pix, slim_false, &r))
		return slim_true;
	out_of_rect = !TRect_IntersectRect(&r, in_rect, slim_nil);
	return out_of_rect;
}
#ifdef MEMORY_CRISIS_STB_PATCH_Bug939
slim_int TPageDepot_ImageInViewPort(TPageDepot *self)
{
	TRect view_r;
	TPageLayout *layout = slim_nil;
	TPageImage *page_image = slim_nil;
	slim_pix pix = slim_nil;
	slim_pix inclusion_pix = slim_nil;
/*	slim_bool is_image = slim_false;*/
	slim_int count = 0;
	TPageInclusion *inclusion = slim_nil;
	
	
	layout = TPageDepot_PageEditor(self)->fPageLayout;
	TRect_SetXYWH(&view_r, 0, 0, TPageLayout_ViewPortWidth(layout), TPageLayout_ViewPortHeight(layout));

	inclusion_pix = TPageDepot_FirstChild(self, self->fPageInclusionList);
	while (inclusion_pix)
	{
		pix = TPageDepot_FirstChild(self, inclusion_pix);
		while (pix)
		{
			inclusion = TPageDepot_LockItem(self, pix);
			if(inclusion->fInclusionType == SLIM_PAGEINCL_TYPE_IMAGE) 
			{
				if (!TPageDepot_IsPageImgOutOfRect(self, pix, page_image, &view_r))
				{
					count++;	
				}
			}
			TPageDepot_UnlockItem(self, pix);
			pix = TPageDepot_NextItem(self, pix);
		}
		inclusion_pix = TPageDepot_NextItem(self, inclusion_pix);	
	}
	return count;
}
#endif
slim_bool
TPageDepot_IsImgInclDisplayed(TPageDepot *self, slim_pix in_pix, TPageInclusion_Image *in_imgincl, TRect *in_rect)
{
	TRect view_r;
	TPageLayout *layout;
	slim_bool displayed;
	TPageImage *image;
	slim_pix pix;

	if(in_rect)
		view_r = *in_rect;
	else{
		layout = TPageDepot_PageEditor(self)->fPageLayout;
		TRect_SetXYWH(&view_r, 0, 0, TPageLayout_ViewPortWidth(layout), TPageLayout_ViewPortHeight(layout));
	}

	displayed = slim_false;
	pix = TPageDepot_FirstChild(self, in_pix);
	while(pix){
		image = TPageDepot_LocateItem(self, pix);
		if(!TPageDepot_IsPageImgOutOfRect(self, pix, image, &view_r)){
			displayed = slim_true;
		}
		TPageDepot_UnlocateItem(self, pix);
		if(displayed)
			break;
		pix = TPageDepot_NextItem(self, pix);
	}
	return displayed;
}

void
TPageDepot_LoadInsideImage(TPageDepot *self, slim_pix in_pix, TRect *in_rect)
{
	TPageInclusion_Image *image_incl;
	slim_pix pix;
	TPageImage *page_image;

	image_incl = TPageDepot_LocateItem(self, in_pix);
	if (image_incl->fImage == slim_nil ||
		(image_incl->fFlag & (SLIM_IMAGEINC_NOTFOUND|SLIM_IMAGEINC_NOTIMAGE|SLIM_IMAGEINC_CORRUPT_IMAGE))) {
		TPageDepot_UnlocateItem(self, in_pix);
		return;
	}
	TPageDepot_UnlocateItem(self, in_pix);
	pix = TPageDepot_FirstChild(self, in_pix);
	while (pix != slim_pix_nil) {
		page_image = TPageDepot_LockItem(self, pix);
		if (!TPageDepot_IsPageImgOutOfRect(self, pix, page_image, in_rect))
			TPageDepot_AutoLoadImage(self, pix);
		TPageDepot_UnlockItem(self, pix);
		pix = TPageDepot_NextItem(self, pix);
	}
}

void
TPageDepot_LoadAllImageInsideRegion(TPageDepot *self, TRect *in_rect)
{
	TPageInclusion *inclusion;
	slim_pix pix, next;
	slim_bool is_image;

	if (!TPageDepot_CheckFlag(self, SLIM_DEPOT_STARTED))
		return;

	pix = TPageDepot_FirstChild(self, self->fPageInclusionList);
	while (pix) {
		inclusion = TPageDepot_LocateItem(self, pix);
		next = TPageDepotItem_NextItem(inclusion);
		is_image = (inclusion->fInclusionType == SLIM_PAGEINCL_TYPE_IMAGE);
		TPageDepot_UnlocateItem(self, pix);
		if (is_image)
			TPageDepot_LoadInsideImage(self, pix, in_rect);
		pix = next;
	}
}

slim_bool
TPageDepot_DeleteOutsidePixmap(TPageDepot *self, slim_pix in_pix, TRect *in_rect, slim_bool in_only_anime)
{
	TPageInclusion_Image *image_incl;
	slim_pix pix;
	TPageImage *page_image;
#ifdef MEMORY_CRISIS_STB_PATCHES
#ifdef ASE_SLIM_CONFIG_USE_MEMORY_CRISIS_HANDLE
	slim_int memorysize = 0;
#endif
#endif
	slim_bool out_of_region = slim_true, result = slim_false;

	/* chage of page inclusion specified by in_pix being notified,
	   draw all children page images to pane */

	image_incl = TPageDepot_LocateItem(self, in_pix);
#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
	if ((image_incl->fState == SLIM_IMAGEINC_PROGRESS) 
		/*|| (image_incl->fState == SLIM_IMAGEINC_NEEDOPEN)*/)
	{
		TPageDepot_UnlockItem(self, in_pix);
		return result;
	}

/*	It might happen that when we are drawing an image as a background in repetition,
	the image source from which we copy is deleted by the mem crisis handler.
	This flag prevents such a behavior. */
	if (image_incl->fFlag & SLIM_IMAGEINC_DRAWING_BG) {
		PRINT_IMAGE_URL(image_incl, "[LP_DEBUG] TPageDepot_DeleteOutsidePixmap() preventing used bgimage deletion: %s");
		TPageDepot_UnlocateItem(self, in_pix);
		return result;
	}
#endif /*STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP*/

	if (image_incl->fImage == slim_nil) {
		TPageDepot_UnlocateItem(self, in_pix);
		return result;
	}
	if (in_only_anime && TWWWImage_Frames(image_incl->fImage) <= 1) {
		TPageDepot_UnlocateItem(self, in_pix);
		return result;
	}
	if (image_incl->fFlag & (SLIM_IMAGEINC_NOTFOUND|SLIM_IMAGEINC_NOTIMAGE|SLIM_IMAGEINC_CORRUPT_IMAGE)) {
		TPageDepot_UnlocateItem(self, in_pix);
		return result;
	}
	TPageDepot_UnlocateItem(self, in_pix);

	pix = TPageDepot_FirstChild(self, in_pix);
	if (pix == slim_pix_nil)
		return TPageDepot_ResetImageInclusionX(self, in_pix, slim_true);
	while (pix != slim_pix_nil) {
		page_image = TPageDepot_LockItem(self, pix);
		if (TPageDepot_IsPageImgOutOfRect(self, pix, page_image, in_rect)) {
			if (page_image->fImage) {
#ifdef MEMORY_CRISIS_STB_PATCHES
				TPageInclusion_Image *image_incl = slim_nil;
/*				TURLString image_url = slim_nil;*/
				image_incl = TPageDepot_LockItem(self, in_pix);
/*              image_url = image_incl->fBase.fRequestURL;
*/
				TPageDepot_UnlockItem(self, in_pix);
#ifdef ASE_SLIM_CONFIG_USE_MEMORY_CRISIS_HANDLE
				memorysize = slimMemoryAltTotalAllocatedMemory();
#endif
#endif
				TWWWImage_Delete(page_image->fImage);
#ifdef MEMORY_CRISIS_STB_PATCHES
#ifdef ASE_SLIM_CONFIG_USE_MEMORY_CRISIS_HANDLE
				memorysize = memorysize - slimMemoryAltTotalAllocatedMemory();
				if (memorysize > 0)
				{
					PRINT_IMAGE_URL_MEM_CRISIS(image_incl, "Deleted image: %s ");
#ifdef SLIM_PATCH_ACTIVE_RELEASE_OUTPUT
					SLIM_RP(("Free Memory: %d Byte, Current Memory: %d Byte", memorysize, slimMemoryAltTotalAllocatedMemory()));
#endif /*SLIM_PATCH_ACTIVE_RELEASE_OUTPUT*/
				}
#endif
#endif
			}
			page_image->fImage = slim_nil;
			if (in_only_anime) {
				TPageDepot_AllocTemporaryImage(self, pix, slim_nil, slim_true);
			}
		} else {
			out_of_region = slim_false;
		}
		TPageDepot_UnlockItem(self, pix);
		pix = TPageDepot_NextItem(self, pix);
	}

	if (out_of_region) {
#ifdef MEMORY_CRISIS_STB_PATCHES
		TPageInclusion_Image *image_incl = slim_nil;
/*		TURLString image_url = slim_nil;*/
		image_incl = TPageDepot_LockItem(self, in_pix);
/*		image_url = image_incl->fBase.fRequestURL;
*/
		TPageDepot_UnlockItem(self, in_pix);
#endif
		result = TPageDepot_ResetImageInclusionX(self, in_pix, in_only_anime);
	} else {
		image_incl = TPageDepot_LocateItem(self, in_pix);
		image_incl->fFlag &= ~SLIM_IMAGEINC_WAITDECODE;
		TPageDepot_UnlocateItem(self, in_pix);
	}
	return result;
}

slim_bool
TPageDepot_DelAllPixmapOutsideRegionX(TPageDepot *self, TRect *in_rect, slim_bool in_only_anime)
{
	TPageInclusion *inclusion;
	slim_pix pix, next;
	slim_bool result = slim_false;

	if (!TPageDepot_CheckFlag(self, SLIM_DEPOT_STARTED))
		return slim_false;

	pix = TPageDepot_FirstChild(self, self->fPageInclusionList);
	while(pix){
		inclusion = TPageDepot_LockItem(self, pix);
		if(inclusion->fInclusionType == SLIM_PAGEINCL_TYPE_IMAGE)
			result |= TPageDepot_DeleteOutsidePixmap(self, pix, in_rect, in_only_anime);
		next = TPageDepotItem_NextItem(inclusion);
		TPageDepot_UnlockItem(self, pix);
		pix = next;
	}
	return result;
}


#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
/**
@brief	Deletes all the pixmaps in the given depot that are not at least partially in the given rectangle.
@param	self			the depot including the images to be deleted
@param	in_rect			rectangle including the images to be kept
@param	in_check_need	if slim_true the delete operation stops when enough memory was cleaned up
@return	the number of deleted pixmaps
@note	in_rect can be null and than all the pixmaps from the depot are deleted
*/
slim_int
TPageDepot_DelAllPixmapOutsideRegionCrisis(TPageDepot *self, TRect *in_rect, slim_bool in_check_need)
{
	TPageInclusion *inclusion;
	slim_pix pix, next;
	slim_int pixmaps_no = 0;
#ifdef ASE_SLIM_CONFIG_USE_MEMORY_CRISIS_HANDLE
	slim_int memorysize = 0;
#endif
	
	if (!TPageDepot_CheckFlag(self, SLIM_DEPOT_STARTED))
		return slim_false;

	pix = TPageDepot_FirstChild(self, self->fPageInclusionList);
	while ( pix && 
			( (0 < slimMemoryAltNeededMemory()) || !in_check_need) ) {
		inclusion = TPageDepot_LockItem(self, pix);
		if(inclusion->fInclusionType == SLIM_PAGEINCL_TYPE_IMAGE) {
			gPixmapDeleted = slim_false;
#ifdef ASE_SLIM_CONFIG_USE_MEMORY_CRISIS_HANDLE
			memorysize = slimMemoryAltTotalAllocatedMemory();
#endif
			TPageDepot_DeleteOutsidePixmap(self, pix, in_rect, slim_false);
			if (gPixmapDeleted) {
#ifdef MEMORY_CRISIS_STB_PATCHES
				TPageInclusion_Image *image_incl = slim_nil;
				image_incl = TPageDepot_LockItem(self, pix);
#ifdef DRAWATONCE_EXPERIMENTAL_FIX
				/*if(image_incl->fFlag & SLIM_IMAGEINC_DELETED_BY_MC){*/
					/* set the flag only on the second time when we delete same image initially it is false
					   when we have image deleted for the second time we engage flag 
					   the draw can actually happens when DAO is enabled*/
				image_incl->fWasAlreadyDeletedByMC = slim_true;	
			/*	}*/
				/* we are setting the flag after MC hits . Second call should enable the MC flag and skip DAO  */
	
					SLIM_DP(("Setting flag, time : %d>  [%s],  fState is [%d] \n", slimGetTickCountPeer(),TURLString_Lock( (image_incl->fBase).fRequestURL ),image_incl->fState));
					TURLString_Unlock( (image_incl->fBase).fRequestURL );	
				
#endif /*DRAWATONCE_EXPERIMENTAL_FIX*/
				TPageDepot_UnlockItem(self, pix);
#ifdef ASE_SLIM_CONFIG_USE_MEMORY_CRISIS_HANDLE
				memorysize = memorysize - slimMemoryAltTotalAllocatedMemory();
				if (memorysize > 0){
					PRINT_IMAGE_URL_MEM_CRISIS(image_incl, "delete Image %s outside rect ");
#ifdef SLIM_PATCH_ACTIVE_RELEASE_OUTPUT
					SLIM_RP(("Free Memory: %d Byte, Current Memory: %d Byte", memorysize, slimMemoryAltTotalAllocatedMemory()));
#endif /*SLIM_PATCH_ACTIVE_RELEASE_OUTPUT*/
				}
#endif
#endif
				pixmaps_no++;
				gPixmapDeleted = slim_false;
			}
		}
		next = TPageDepotItem_NextItem(inclusion);
		TPageDepot_UnlockItem(self, pix);
		pix = next;
	}
	if ( pix && 
			 (0 >= slimMemoryAltNeededMemory()) ) {
		SLIM_DP(("[LP_DEBUG] TPageDepot_DelAllPixmapOutsideRegionCrisis() STOP enough mem released: current mem: %8d ", slimMemoryAltTotalAllocatedMemory()));
	}
	return pixmaps_no;
}
#endif /*STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP*/


void
TPageDepot_NotifyImageUpdate(TPageDepot *self, slim_pix in_pix, slim_pix in_page_image_pix, slim_int in_flag)
{
	TPageInclusion_Image *image_incl;
	iTWWWImage *www_image;
	TWWWPixelMap *pixmap, *cur_pixmap, resized_pixmap;
	slim_pix pix, para_pix, image_box_pix;
	TPageEditor *editor;
	TPageImage *page_image;
	TEditorItem *editor_box;
	TEditorItem_Image *editor_image;
	TEditorStyle_InlineDisplayEx *disp_style_ex;
	TRect r, rr, clip_r;
	slim_int visibility, para_x, para_y, y0, y1, y2;
	slim_bool clipped, invalidated, not_image;
	slim_pix  element_pix;

	/* chage of page inclusion specified by in_pix being notified,
	   draw all children page images to pane */

	invalidated = slim_false;
	image_incl = TPageDepot_LockItem(self, in_pix);
	not_image = (image_incl->fFlag & SLIM_IMAGEINC_NOTIMAGE);
	if ((image_incl->fFlag & (SLIM_IMAGEINC_NOTFOUND|SLIM_IMAGEINC_NOTIMAGE|SLIM_IMAGEINC_CORRUPT_IMAGE))
		|| in_pix == self->fLoadingImageIncl) {
		www_image = slim_nil;
		pixmap = slim_nil;
	} else if (image_incl->fImage == slim_nil) {
		TPageDepot_UnlockItem(self, in_pix);
		return;
	} else {
		www_image = TWWWImage_Lock(image_incl->fImage);
		pixmap = TWWWImage_LockPixelMap(image_incl->fImage, www_image->fCurFrame);
	}
	editor = TPageDepot_PageEditor(self);
	if (in_page_image_pix != slim_pix_nil) {
		pix = in_page_image_pix;
	} else {
		pix = TPageDepot_FirstChild(self, in_pix);
	}
	while (pix != slim_pix_nil) {
		page_image = TPageDepot_LockItem(self, pix);
		switch (page_image->fPageImageType) {
		case SLIM_PAGEIMAGE_NORMAL:
			if (www_image != slim_nil && www_image->fCurFrame == -1 &&
				pixmap->fDirtyLines == 0 && (in_flag & SLIM_NOTIFYIMG_1ST_FRAME_DECODED))
				break;
			image_box_pix = TPageDepot_PageImageBoxPix(self, pix);
			if (image_box_pix == slim_pix_nil)
				break;
			if (page_image->fPageImageFlag & SLIM_PAGEIMAGE_SIZEUNDETERMINED) {
				TPageDepot_NotifyImageSizeChanged(self, pix, SLIM_FLAG_NONE);
				break;
			}
			editor_box = TPageEditor_LockItem(editor, image_box_pix);
			editor_image = &editor_box->uImage;
			disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(editor, editor_image->fInline);
			visibility = disp_style_ex->fVisibility;
			TPageEditor_UnlocateInlineDisplayStyleEx(editor, editor_image->fInline);
			if (visibility != SLIM_STYLE_ENUM_VISIBLE) {
				TPageEditor_UnlockItem(editor, image_box_pix);
				break;
			}


			element_pix = page_image->fImageElement;
			if (element_pix == slim_pix_nil) {
				TPageEditor_UnlockItem(editor, image_box_pix);
				break;
			}
			if ( TPageEditor_IsDisplayNone(editor, element_pix) ){
				/* display of related element is none */
				/* will avoid drawing of image or backgroundimage */
				TPageEditor_UnlockItem(editor, image_box_pix);
				break;
			}

			/* calc absolute coordinate of image */
			para_pix = TEditorItem_ParentItem(editor_box);
			clipped = TPageEditor_TransCoordToView(editor, para_pix, &para_x, &para_y, &clip_r);
			r = editor_image->fInnerRect;
			TRect_Offset(&r, para_x + editor_image->fRect.fX, para_y + editor_image->fRect.fY);
			TPageEditor_OffsetRectAsRelativeInline(editor, editor_image->fInline, &r);

			/* resize image (pixel map) on demand */
			if (pixmap == slim_nil) {
				cur_pixmap = slim_nil;
			} else if (editor_image->fInnerRect.fWidth == image_incl->fWidth
					&& editor_image->fInnerRect.fHeight == image_incl->fHeight){
				cur_pixmap = pixmap;
			} else {
				TWWWPixelMap_Initialize(&resized_pixmap, &self->fClass->fWWWPixelMapClassPool);
				TWWWPixelMap_SetType(&resized_pixmap, pixmap->fPixelMapType);
				TWWWPixelMap_SetSize(&resized_pixmap,
					editor_image->fInnerRect.fWidth, editor_image->fInnerRect.fHeight);
				if (pixmap->fHeight > 0) {
					/* see: slim_wwwpixmap.c: TWWWPixelMap_ResizePartial()  */
					y0 = pixmap->fValidLines;
					y1 = pixmap->fDirtyLineStart;
					y2 = y1 + pixmap->fDirtyLines;
					y0 = (y0 * resized_pixmap.fHeight - pixmap->fHeight / 2) / pixmap->fHeight +
						((y0 * resized_pixmap.fHeight - pixmap->fHeight / 2) % pixmap->fHeight == 0 ? 0 : 1);
					y1 = (y1 * resized_pixmap.fHeight - pixmap->fHeight / 2) / pixmap->fHeight +
						((y1 * resized_pixmap.fHeight - pixmap->fHeight / 2) % pixmap->fHeight == 0 ? 0 : 1);
					y2 = (y2 * resized_pixmap.fHeight - pixmap->fHeight / 2) / pixmap->fHeight +
						((y2 * resized_pixmap.fHeight - pixmap->fHeight / 2) % pixmap->fHeight == 0 ? 0 : 1);
					resized_pixmap.fValidLines = y0;
					resized_pixmap.fDirtyLineStart = y1; resized_pixmap.fDirtyLines = y2 - y1;
				}
				cur_pixmap = &resized_pixmap;
			}

			/* invalidate pane area corresponding to dirty portion of image */
			if ((in_flag & SLIM_NOTIFYIMG_ENTIRE) || cur_pixmap == slim_nil || cur_pixmap->fDirtyLines >= cur_pixmap->fHeight) {
				if (!clipped || TRect_IntersectRect(&r, &clip_r, &r)) {
					TBrowserPane_AWSInvalRect(self->fPane, &r);
					invalidated = slim_true;
				}
			} else {
				if (cur_pixmap->fDirtyLineStart + cur_pixmap->fDirtyLines <= cur_pixmap->fHeight) {
					r.fY += cur_pixmap->fDirtyLineStart;
					r.fHeight = cur_pixmap->fDirtyLines;
					if (!clipped || TRect_IntersectRect(&r, &clip_r, &r)) {
						TBrowserPane_AWSInvalRect(self->fPane, &r);
						invalidated = slim_true;
					}
				} else {
					rr = r;
					rr.fY += cur_pixmap->fDirtyLineStart;
					rr.fHeight = cur_pixmap->fHeight - cur_pixmap->fDirtyLineStart;
					if (!clipped || TRect_IntersectRect(&rr, &clip_r, &rr)) {
						TBrowserPane_AWSInvalRect(self->fPane, &rr);
						invalidated = slim_true;
					}
					rr = r;
					rr.fHeight = cur_pixmap->fDirtyLines - (cur_pixmap->fHeight - cur_pixmap->fDirtyLineStart);
					if (!clipped || TRect_IntersectRect(&rr, &clip_r, &rr)) {
						TBrowserPane_AWSInvalRect(self->fPane, &rr);
						invalidated = slim_true;
					}
				}
			}
			if (cur_pixmap == &resized_pixmap) {
				TWWWPixelMap_Finalize(&resized_pixmap);
			}
			TPageEditor_UnlockItem(editor, image_box_pix);
			break;
		case SLIM_PAGEIMAGE_BACKGROUND:
		case SLIM_PAGEIMAGE_LISTITEM:
			if (page_image->fPageImageType == SLIM_PAGEIMAGE_BACKGROUND) {
				if (not_image)
					break;
			} else if (in_flag & SLIM_NOTIFYIMG_1ST_FRAME_DECODED) {
				/* marker image is decoded, change layout based on marker symbol */
				TPageDepot_NotifyImageSizeChanged(self, pix, SLIM_FLAG_NONE);
			}
			if ((in_flag & SLIM_NOTIFYIMG_ENTIRE) || (pixmap != slim_nil && (pixmap->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_DECODED))) {
				if (TPageDepot_PageImageRect(self, pix, slim_true, &r)) {
					TBrowserPane_AWSInvalRect(self->fPane, &r);
					invalidated = slim_true;
				}
			}
			break;
		}
		if ((in_flag & SLIM_NOTIFYIMG_1ST_FRAME_DECODED) && page_image->fImage != slim_nil) {
#ifdef SLIM_CONFIG_USE_SMIL
			/* for SMIL transition */
			if (!(page_image->fPageImageFlag & SLIM_PAGEIMAGE_DUMMYIMAGE)) {
				TWWWImage_Delete(page_image->fImage);
				page_image->fImage = slim_nil;
			}
#else
			TWWWImage_Delete(page_image->fImage);
			page_image->fImage = slim_nil;
#endif
		}
		TPageDepot_UnlockItem(self, pix);

		if (in_page_image_pix == pix)
			break;
		pix = TPageDepot_NextItem(self, pix);
	}
	if (pixmap != slim_nil) {
		TWWWImage_UnlockPixelMap(image_incl->fImage, www_image->fCurFrame);
	}
	if (www_image != slim_nil) {
		TWWWImage_Unlock(image_incl->fImage);
	}
	TPageDepot_UnlockItem(self, in_pix);

	if (invalidated) {
		TBrowserPane_AWSUpdatePane(self->fPane);
	}
}

slim_bool
TPageDepot_InitImageInclusion(TPageDepot *self, slim_pix in_pix,
							  slim_int in_flag, slim_int in_state)
{
	TPageInclusion_Image *image_inclusion;

	if(!TPageDepot_ChangeInclusionTypePix(self, in_pix, SLIM_PAGEINCL_TYPE_IMAGE))
		return slim_false;

	image_inclusion = TPageDepot_LockItem(self, in_pix);
	image_inclusion->fFlag = in_flag;
	switch (TBrowserWindow_WaitDecodeImage(TPageDepot_BrowserWindow(self))) {
	case SLIM_PREF_WAITDECODEIMAGE_DISABLED:
		image_inclusion->fFlag &= ~SLIM_IMAGEINC_WAITDECODE;
		break;
	case SLIM_PREF_WAITDECODEIMAGE_DELAYED:
		if (self->fFlag & SLIM_DEPOT_ENABLE_START_DECODE_IMAGE)
			image_inclusion->fFlag &= ~SLIM_IMAGEINC_WAITDECODE;
		else
			image_inclusion->fFlag |= SLIM_IMAGEINC_WAITDECODE;
		break;
	case SLIM_PREF_WAITDECODEIMAGE_ONDEMAND:
		image_inclusion->fFlag |= SLIM_IMAGEINC_WAITDECODE;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	image_inclusion->fState = in_state;
	image_inclusion->fDecoder = slim_nil;
	image_inclusion->fWidth = -1; image_inclusion->fHeight = -1;
	image_inclusion->fLogicalWidth = -1;
	image_inclusion->fLogicalHeight = -1;
	image_inclusion->fDecodedFrames = 0;
	image_inclusion->fImage = WWWImage_New(&self->fClass->fWWWImageClass);
	/* fNextFrameExpire will be compared by slimGetTickCount(), so should not be 0 */
	image_inclusion->fNextFrameExpire = slimGetTickCount();
	image_inclusion->fTidyFrame = -1;
#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
	image_inclusion->fVisible = 0;	/* hidden */
	image_inclusion->fLastDrawTimeStamp = image_inclusion->fNextFrameExpire; /* =slimGetTickCount() */
#endif
#ifdef DRAWATONCE_EXPERIMENTAL_FIX
	image_inclusion->fWasAlreadyDeletedByMC=slim_false;
#endif

	if (image_inclusion->fImage == slim_nil)
		goto error_exit;
	TPageDepot_UnlockItem(self, in_pix);
	return slim_true;
error_exit:
	TPageDepot_UnlockItem(self, in_pix);
	return slim_false;
}

slim_pix
TPageDepot_MakeImageInclusion(TPageDepot *self, TURLString in_url, TContent in_cont, slim_int in_flag)
{
	slim_pix pix;
	slim_int state, err;

	self->fFlag |= SLIM_DEPOT_PANEHAS_IMAGE;
	err = TPageDepot_NewInclusion(self, SLIM_PAGEINCL_TYPE_IMAGE, in_url, in_cont, SLIM_PAGEINCL_FLAG_CONTENT_DONE, &pix);
	if(err != SLIM_E_OK)
		return slim_pix_nil;

	if (in_flag & SLIM_IMAGEINC_NOTIMAGE)
		state = SLIM_IMAGEINC_DORMANT;
	else if (in_cont == slim_nil)
		state = SLIM_IMAGEINC_NEEDOPEN;
	else
		state = SLIM_IMAGEINC_NEEDCONTENTTYPE;
	if(!TPageDepot_InitImageInclusion(self, pix, in_flag, state)){
		TPageDepot_TidyInclusionPix(self, pix);
		TPageDepot_RemoveItem(self, pix);
		return slim_pix_nil;
	}
	return pix;
}

slim_int
TPageDepot_ReloadImage(TPageDepot *self, slim_pix in_incl_pix)
{
	slim_int err;
	TPageInclusion_Image *image_inclusion;
	slim_int state, open_flag;

	image_inclusion = TPageDepot_LockItem(self, in_incl_pix);
	if (image_inclusion->fState == SLIM_IMAGEINC_NEEDOPEN)
		state = SLIM_IMAGEINC_NEEDOPEN;
	else
		state = SLIM_IMAGEINC_NEEDCONTENTTYPE;
	TPageDepot_TidyImageInclForReload(self, in_incl_pix, image_inclusion);

	open_flag = TContent_RequestFlag(image_inclusion->fBase.fContent);
	open_flag &= ~SLIM_CONTENT_CACHEMASK;
	open_flag |= SLIM_CONTENT_CACHE_NOCACHE;
	
	err = TPageDepot_RestartInclusion(self, in_incl_pix, &image_inclusion->fBase, open_flag);
	TPageDepot_UnlockItem(self, in_incl_pix);
	if(err != SLIM_E_OK)
		return err;
	if(!TPageDepot_InitImageInclusion(self, in_incl_pix, SLIM_FLAG_NONE, state)){
		TPageDepot_TidyInclusionPix(self, in_incl_pix);
		TPageDepot_RemoveItem(self, in_incl_pix);
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

slim_int
TPageDepot_RequestImageUS(TPageDepot *self, TURLString in_url, slim_int in_charset, slim_int in_flag, slim_pix *out_pix)
{
	slim_int err, url_len, share_mode;
	TPageInclusion_Image *image_inclusion;
	TContentRequest req;
	slim_bool disable;

	self->fFlag |= SLIM_DEPOT_PANEHAS_IMAGE;

	disable = TBrowserWindow_AutoLoadImageBound(TPageDepot_BrowserWindow(self)) != -1;
	switch (in_flag & SLIM_DEPOT_REQIMG_PREF_MASK) {
	case SLIM_FLAG_NONE:
		disable = disable || !TBrowserPane_DisplayImage(self->fPane);
		break;
	case SLIM_DEPOT_REQIMG_BACKGROUND:
		disable = disable || !TBrowserPane_DisplayBackgroundImage(self->fPane);
		break;
	case SLIM_DEPOT_REQIMG_MARKER:
		disable = disable || !TBrowserPane_DisplayMarkerImage(self->fPane);
		break;
	case SLIM_DEPOT_REQIMG_ALWAYS:
		disable = slim_false;
		break;
	case SLIM_DEPOT_REQIMG_NEVER:
		disable = slim_true;
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
	if(in_url)
		url_len = TURLString_Length(in_url);
	else
		url_len = -1;

	if (disable) {
		if(url_len < 1){
			*out_pix = self->fLoadingImageIncl;
			return SLIM_E_OK;
		}else{
			*out_pix = TPageDepot_FindImageInclusion(self, in_url, slim_false, slim_true);
			if(!*out_pix)
				*out_pix = TPageDepot_MakeImageInclusion(self, in_url, slim_nil, SLIM_FLAG_NONE);
			if(!*out_pix)
				return SLIM_E_NOMEM;
			goto found;
		}
	}

	if(url_len < 0){
		*out_pix = self->fNotFoundImageIncl;
		return SLIM_E_OK;
	}else if(url_len == 0){
		*out_pix = self->fCorruptImageIncl;
		return SLIM_E_OK;
	}

	*out_pix = slim_pix_nil;
	if (!(self->fFlag & SLIM_DEPOT_BY_ANYPARSER)
	    && URLSchemeInfo_CompareURL(TBrowser_URLSchemeInfoClass(TBrowserPane_Browser(self->fPane)),
			in_url, TBrowserPane_URL(self->fPane), SLIM_URLSS_CMP_ALL)){
		/* this request has URL same as root content. */
		err = SLIM_PAGEINCL_E_INVAL;
	}else{
		err = TContentRequest_I18NInitializeUS(
			&req, &TPageDepot_Browser(self)->fContentClass,
			SLIM_CONTENT_ASIMAGE|SLIM_CONTENT_CACHE_INHERIT, SLIM_CONTENT_METHOD_GET, 
			TBrowserPane_URL(self->fPane), in_url, in_charset, self->fPane->fContent);
		if(err != SLIM_E_OK){
			if(err == SLIM_E_NOMEM)
				return SLIM_E_NOMEM;
			return SLIM_E_INVAL;
		}
		share_mode = (in_flag & SLIM_DEPOT_REQIMG_NO_SHARE) ? SLIM_DEPOT_REQINCL_NEW : SLIM_DEPOT_REQINCL_SHARE_INCL;
		err = TPageDepot_RequestInclusion(self, &req, SLIM_PAGEINCL_TYPE_IMAGE, SLIM_MIME_UNKNOWN, share_mode, out_pix);
		TContentRequest_Finalize(&req);
	}

	switch (err){
	case SLIM_PAGEINCL_E_ERROR:
		return SLIM_E_NOMEM;
	case SLIM_PAGEINCL_E_INVAL:
		*out_pix = TPageDepot_MakeImageInclusion(self, in_url, slim_nil, SLIM_IMAGEINC_NOTIMAGE|SLIM_IMAGEINC_NOTFOUND);
		if(!*out_pix)
			return SLIM_E_NOMEM;
		return SLIM_E_OK;
	case SLIM_PAGEINCL_E_FOUND:
		goto found;
	case SLIM_PAGEINCL_E_NEW:
		if (!TPageDepot_InitImageInclusion(self, *out_pix, SLIM_FLAG_NONE, SLIM_IMAGEINC_NEEDCONTENTTYPE)) {
			TPageDepot_TidyInclusionPix(self, *out_pix);
			TPageDepot_RemoveItem(self, *out_pix);
			*out_pix = slim_pix_nil;
			return SLIM_E_NOMEM;
		}
		return SLIM_E_OK;
	default:
		SLIM_ASSERT(slim_false);
		if(*out_pix){
			TPageDepot_TidyInclusionPix(self, *out_pix);
			TPageDepot_RemoveItem(self, *out_pix);
			*out_pix = slim_pix_nil;
		}			
		return SLIM_E_INVAL;
	}

found:
	image_inclusion = TPageDepot_LocateItem(self, *out_pix);
	image_inclusion->fFlag &= ~SLIM_IMAGEINC_WAITREQUEST;
	TPageDepot_UnlocateItem(self, *out_pix);
	return SLIM_E_OK;
}
slim_pix
#ifdef SLIM_CONFIG_USE_WEBGL
TPageDepot_RequestImageX(TPageDepot *self, TURLString in_base, slim_char *in_url, slim_int in_url_len, slim_int in_flag,slim_bool * out_dirty )
#else
TPageDepot_RequestImageX(TPageDepot *self, TURLString in_base, slim_char *in_url, slim_int in_url_len, slim_int in_flag)
#endif
{
	slim_int err;
	slim_pix pix;
	slim_split_ss ss;
	slim_int chset = SLIM_CHARSET_US_ASCII;
	TURLString url;

	if(in_url_len < 0){
		url = slim_nil;
		err = SLIM_E_OK;
	}else{
		if(in_url){
			SLIM_SPLIT_SS_SET(ss, in_url, in_url_len);
			slim_ss_skipwhite(&ss.s, &ss.len);
		}else{
			ss.len = 0;
		}
		if(ss.len < 1){
			url = URLString_NewSS(slim_nil, 0);
			err = url ? SLIM_E_OK : SLIM_E_NOMEM;
		}else{
			chset = TPageOutline_ContentStringCharSet(TPageDepot_PageOutline(self));
			if(in_flag & SLIM_DEPOT_REQIMG_NO_CDATA){
				err = slim_www_make_html_url_nocdata(in_base, in_url, in_url_len,
					chset, TPageOutline_OriginalCharSet(TPageDepot_PageOutline(self)),
					&TPageDepot_Browser(self)->fURLSchemeInfoClass, &url, &chset);
			}else{
				err = slim_www_make_html_url(in_base, in_url, in_url_len, chset,
					&TPageDepot_Browser(self)->fURLSchemeInfoClass, self->fPane, &url, &chset);
			}
		}
	}
	if(err != SLIM_E_OK)
		return slim_pix_nil;
	
	err = TPageDepot_RequestImageUS(self, url, chset, in_flag, &pix);
#ifdef SLIM_CONFIG_USE_WEBGL
	if(out_dirty)
	{
		if(in_url_len>4)
		{
			if(in_url[0]=='d' && in_url[1]=='a' && in_url[2]=='t' && in_url[3]=='a' && in_url[4]==':')
			{
				*out_dirty=slim_true;
			}
			else
			{
				*out_dirty=DOMUtil_CheckSameOriginPolicy(TBrowser_URLSchemeInfoClass(TBrowserPane_Browser(self->fPane)),in_base,url,slim_false);
			}
		}
		else
		{
			*out_dirty=DOMUtil_CheckSameOriginPolicy(TBrowser_URLSchemeInfoClass(TBrowserPane_Browser(self->fPane)),in_base,url,slim_false);
		}
		*out_dirty=!(*out_dirty);
	}
#endif
	if(url)
		TURLString_Delete(url);

	if(err != SLIM_E_OK)
		return slim_pix_nil;
	return pix;
}

/* Ugh!: YOU SHOULD ASSIGN appropriate editor element pix to fImageElement after NewPageImage() */
slim_pix
TPageDepot_NewPageImageX(TPageDepot *self, TPageImageInfo *in_info, slim_int in_flag)
{
	slim_pix image_incl_pix;
#ifdef SLIM_CONFIG_USE_WEBGL
	image_incl_pix = TPageDepot_RequestImageX(self, in_info->fBaseURL, in_info->fURL.s, in_info->fURL.len, in_flag,slim_nil);
#else
	image_incl_pix = TPageDepot_RequestImageX(self, in_info->fBaseURL, in_info->fURL.s, in_info->fURL.len, in_flag);
#endif
	if (image_incl_pix == slim_pix_nil)
		return slim_pix_nil;
	return TPageDepot_NewPageImageWithInclusion(self,
		image_incl_pix, slim_pix_nil, in_info->fOutlinePix, in_info->fImageInput);
}


slim_pix
TPageDepot_NewPageImageWithInclusion(TPageDepot *self, slim_pix in_incl_pix, slim_pix in_image_element_pix,
									 slim_pix in_outline_pix, slim_bool in_is_input)
{
	TPageImageElem *page_imageelem;
	TPageImageEntry *entry;
	slim_pix page_image_pix, image_entry_pix;

	/* find PageImageElem already created */
	page_image_pix = TPageDepot_FirstChild(self, in_incl_pix);
	while (page_image_pix) {
		page_imageelem = TPageDepot_LocateItem(self, page_image_pix);
		if (page_imageelem->fBase.fPageImageType == SLIM_PAGEIMAGE_NORMAL
			&& page_imageelem->fOutlinePix == in_outline_pix) {
			page_imageelem->fBase.fPageImageFlag &= ~SLIM_PAGEIMAGE_SWAPPED_OUT;
			page_imageelem->fBase.fImageElement = in_image_element_pix;
			TPageDepot_UnlocateItem(self, page_image_pix);
			return page_image_pix;
		}
		TPageDepot_UnlocateItem(self, page_image_pix);
		page_image_pix = TPageDepot_NextItem(self, page_image_pix);
	}

	if (in_is_input)
		page_image_pix = TPageDepot_NewItem(self, sizeof(TPageImageInput));
	else
		page_image_pix = TPageDepot_NewItem(self, sizeof(TPageImageElem));
	if (page_image_pix == slim_pix_nil)
		return slim_pix_nil;
	TPageDepot_ChainChildLast(self, in_incl_pix, page_image_pix);
	page_imageelem = TPageDepot_LocateItem(self, page_image_pix);
	page_imageelem->fBase.fPageImageType = SLIM_PAGEIMAGE_NORMAL;
	page_imageelem->fBase.fImage = slim_nil;
	page_imageelem->fBase.fAltText = slim_nil;
	page_imageelem->fBase.fImageElement = in_image_element_pix;
	page_imageelem->fBase.fDocWidth = -1;
	page_imageelem->fBase.fDocHeight = -1;
	page_imageelem->fOutlinePix = in_outline_pix;
	if (in_is_input) {
		page_imageelem->fBase.fPageImageFlag = SLIM_PAGEIMAGE_IMAGEINPUT;
		((TPageImageInput *)page_imageelem)->fPageInput = slim_pix_nil;
	} else {
		page_imageelem->fBase.fPageImageFlag = SLIM_FLAG_NONE;
	}
	TPageDepot_UnlocateItem(self, page_image_pix);

	/* in the case in_image_box_pix != slim_pix_nil (SwapImage), find ImageEntry already created */
	/* Ugh!: should check box pix? */
	if (in_outline_pix && in_image_element_pix) {
		image_entry_pix = TPageDepot_FirstChild(self, self->fImageEntryList);
		while (image_entry_pix) {
			entry = TPageDepot_LocateItem(self, image_entry_pix);
			if (entry->fCommon.fType == SLIM_PAGEFOCUSTARGET_TYPE_IMAGEENTRY
				&& entry->fCommon.fOutlinePix == in_outline_pix) {
				entry->fPageImage = page_image_pix;
				TPageDepot_UnlocateItem(self, image_entry_pix);
				return page_image_pix;
			}
			TPageDepot_UnlocateItem(self, image_entry_pix);
			image_entry_pix = TPageDepot_NextItem(self, image_entry_pix);
		}
	}

	image_entry_pix = TPageDepot_NewItem(self, sizeof(TPageImageEntry));
	if (image_entry_pix == slim_pix_nil) {
		TPageDepot_RemoveItem(self, page_image_pix);
		return slim_pix_nil;
	}
	TPageDepot_ChainChildLast(self, self->fImageEntryList, image_entry_pix);
	entry = TPageDepot_LocateItem(self, image_entry_pix);
	entry->fCommon.fType = SLIM_PAGEFOCUSTARGET_TYPE_IMAGEENTRY;
	entry->fCommon.fOutlinePix = in_outline_pix;
	entry->fPageImage = page_image_pix;
	TPageDepot_UnlocateItem(self, image_entry_pix);
	return page_image_pix;
}

void
TPageDepot_DeletePageImage(TPageDepot *self, slim_pix in_page_image_pix)
{
	TPageImage *page_image;
	slim_pix entry_pix;

	entry_pix = TPageDepot_FindFocusTargetByPageImage(self, in_page_image_pix);
	if (entry_pix) {
		if (self->fSelectedImageEntry == entry_pix)
			self->fSelectedImageEntry = slim_pix_nil;
		TPageDepot_RemoveItem(self, entry_pix);
	}
	page_image = TPageDepot_LocateItem(self, in_page_image_pix);
	if (page_image->fImage)
		TWWWImage_Delete(page_image->fImage);
	if (page_image->fAltText)
		TString_Delete(page_image->fAltText);
	TPageDepot_UnlocateItem(self, in_page_image_pix);
	TPageDepot_RemoveItem(self, in_page_image_pix);
}

slim_bool
TPageDepot_SetImageAltText(TPageDepot *self, slim_pix in_page_image_pix, TString in_alt_text)
{
	TString s;
	TPageImage *page_image;

	s = String_NewTS(in_alt_text);
	if (s == slim_nil)
		return slim_false;
	page_image = TPageDepot_LockItem(self, in_page_image_pix);
	if (page_image->fAltText)
		TString_Delete(page_image->fAltText);
	page_image->fAltText = s;
	TPageDepot_UnlockItem(self, in_page_image_pix);
	return slim_true;
}

slim_bool
TPageDepot_SetImageAltTextSS(TPageDepot *self, slim_pix in_page_image_pix, slim_char *in_value, slim_int in_value_len)
{
	TString s;
	slim_pix image_incl_pix;
	TPageImage *page_image;
	TPageInclusion_Image *image_incl;
	slim_int incl_flag;

	if (in_value) {
		s = String_NewSS(in_value, in_value_len);
		if (s == slim_nil)
			return slim_false;
	} else {
		s = slim_nil;
	}
	page_image = TPageDepot_LocateItem(self, in_page_image_pix);
	if (page_image->fAltText)
		TString_Delete(page_image->fAltText);
	page_image->fAltText = s;
	TPageDepot_UnlocateItem(self, in_page_image_pix);

	image_incl_pix = TPageDepot_ParentItem(self, in_page_image_pix);
	image_incl = TPageDepot_LocateItem(self, image_incl_pix);
	incl_flag = image_incl->fFlag;
	TPageDepot_UnlocateItem(self, image_incl_pix);
	if (incl_flag & SLIM_IMAGEINC_SIZEAVAIL) {
		/* redraw? */
	} else {
		/* resize */
		TPageDepot_NotifyImageSizeChanged(self, in_page_image_pix, SLIM_FLAG_NONE);
	}
	return slim_true;
}

slim_int
TPageDepot_NewPageBackgroundImage(TPageDepot *self, TURLString in_url, slim_pix in_element_pix,
								  slim_int in_attachment, slim_pix *out_pix)
{
	slim_int err;
	slim_pix image_incl_pix, page_image_pix;
	TPageImage *page_image;
	TPageInclusion_Image *image_incl;

	*out_pix = slim_pix_nil;

	image_incl_pix = TPageDepot_FindInclusionForRequest(self, SLIM_PAGEINCL_TYPE_IMAGE, in_url);
	if (image_incl_pix != slim_pix_nil) {
		page_image_pix = TPageDepot_FirstChild(self, image_incl_pix);
		while (page_image_pix != slim_pix_nil) {
			page_image = TPageDepot_LocateItem(self, page_image_pix);
			if (page_image->fImageElement == in_element_pix &&
				page_image->fPageImageType == SLIM_PAGEIMAGE_BACKGROUND) {
				page_image->fPageImageFlag &= ~SLIM_PAGEIMAGE_SWAPPED_OUT;
				if (page_image->fPageImageFlag & SLIM_PAGEIMAGE_FIXED) {
					if (in_attachment != SLIM_STYLE_ENUM_FIXED) {
						page_image->fPageImageFlag &= ~SLIM_PAGEIMAGE_FIXED;
						self->fPane->fPageLayout.fFlag |= SLIM_LAYOUT_FIXEDPOS_REMOVED;
						self->fPane->fPageLayout.fFixedPosBGImages--;
						SLIM_ASSERT(self->fPane->fPageLayout.fFixedPosBGImages >= 0);
					}
				} else {
					if (in_attachment == SLIM_STYLE_ENUM_FIXED) {
						page_image->fPageImageFlag |= SLIM_PAGEIMAGE_FIXED;
						self->fPane->fPageLayout.fFixedPosBGImages++;
					}
				}
				TPageDepot_UnlocateItem(self, page_image_pix);
				*out_pix = page_image_pix;
				return SLIM_E_OK;
			}
			TPageDepot_UnlocateItem(self, page_image_pix);
			page_image_pix = TPageDepot_NextItem(self, page_image_pix);
		}
	}

	err = TPageDepot_RequestBackgroundImageUS(self, in_url, &image_incl_pix);
	if (err != SLIM_E_OK){
		return err;
	}
	page_image_pix = TPageDepot_NewItem(self, sizeof(TPageImage));
	if (page_image_pix == slim_pix_nil){
		return SLIM_E_NOMEM;
	}
	TPageDepot_ChainChildLast(self, image_incl_pix, page_image_pix);
	image_incl = TPageDepot_LocateItem(self, image_incl_pix);
	if (!(image_incl->fFlag & SLIM_IMAGEINC_HAS_BACKGROUND)) {
		image_incl->fFlag |= SLIM_IMAGEINC_HAS_BACKGROUND;
		image_incl->fFlag &= ~SLIM_IMAGEINC_DECODEDSIZEAVAIL;
	}
	TPageDepot_UnlocateItem(self, image_incl_pix);
	page_image = TPageDepot_LocateItem(self, page_image_pix);
	page_image->fPageImageType = SLIM_PAGEIMAGE_BACKGROUND;
	if (in_attachment == SLIM_STYLE_ENUM_FIXED) {
		page_image->fPageImageFlag = SLIM_PAGEIMAGE_FIXED;
		self->fPane->fPageLayout.fFixedPosBGImages++;
	} else {
		page_image->fPageImageFlag = SLIM_FLAG_NONE;
	}
	page_image->fImage = slim_nil;
	page_image->fAltText = slim_nil;
	page_image->fImageElement = slim_pix_nil;
	page_image->fDocWidth = -1; page_image->fDocHeight = -1;
	TPageDepot_UnlocateItem(self, page_image_pix);
	*out_pix = page_image_pix;
	return SLIM_E_OK;
}

void
TPageDepot_DeletePageBackgroundImage(TPageDepot *self, slim_pix in_page_image_pix)
{
	TPageImage *page_image;

	slim_pix image_incl_pix;
	TPageInclusion_Image *image_incl;

	image_incl_pix = TPageDepot_ParentItem(self, in_page_image_pix);
	image_incl = TPageDepot_LocateItem(self, image_incl_pix);
	image_incl->fFlag |= SLIM_IMAGEINC_SWAPPED_OUT;
	TPageDepot_UnlocateItem(self, image_incl_pix);
	self->fFlag |= SLIM_DEPOT_HAS_SWAPPED_OUT_IMG;
	page_image = TPageDepot_LocateItem(self, in_page_image_pix);
	page_image->fPageImageFlag |= SLIM_PAGEIMAGE_SWAPPED_OUT;
	page_image->fImageElement = slim_pix_nil;
	if (page_image->fPageImageFlag & SLIM_PAGEIMAGE_FIXED) {
		self->fPane->fPageLayout.fFlag |= SLIM_LAYOUT_FIXEDPOS_REMOVED;
		self->fPane->fPageLayout.fFixedPosBGImages--;
		SLIM_ASSERT(self->fPane->fPageLayout.fFixedPosBGImages >= 0);
	}
	SLIM_ASSERT(page_image->fAltText == slim_nil);
	TPageDepot_UnlocateItem(self, in_page_image_pix);
}

static slim_pix
TPageDepot_FindPageListItemImage(TPageDepot *self, slim_pix in_incl_pix)
{
	TPageImage *page_image;
	slim_pix pix;
	
	pix = TPageDepot_FirstChild(self, in_incl_pix);
	while(pix) {
		page_image = TPageDepot_LocateItem(self, pix);
		if ((page_image->fPageImageType == SLIM_PAGEIMAGE_LISTITEM) &&
			(page_image->fImageElement == slim_pix_nil)) {
			TPageDepot_UnlocateItem(self, pix);
			return pix;
		}
		TPageDepot_UnlocateItem(self, pix);
		pix = TPageDepot_NextItem(self, pix);
	}
	return slim_pix_nil;
}

slim_pix
TPageDepot_NewPageListItemImage(TPageDepot *self, TURLString in_url)
{
	slim_int err;
	slim_pix image_incl_pix, page_image_pix;
	TPageImage *page_image;

	err = TPageDepot_RequestMarkerImageUS(self, in_url, &image_incl_pix);
	if (err != SLIM_E_OK)
		return slim_pix_nil;
	/* Ugh!: should use outline pix? */
	page_image_pix = TPageDepot_FindPageListItemImage(self, image_incl_pix);
	if (page_image_pix) {
		TPageInclusion_Image *image_incl;
		image_incl = TPageDepot_LocateItem(self, image_incl_pix);
		image_incl->fFlag &= ~SLIM_IMAGEINC_SWAPPED_OUT;
		TPageDepot_UnlocateItem(self, image_incl_pix);
		page_image = TPageDepot_LocateItem(self, page_image_pix);
		page_image->fPageImageFlag &= ~SLIM_PAGEIMAGE_SWAPPED_OUT;
		TPageDepot_UnlocateItem(self, page_image_pix);
		return page_image_pix;
	}
	page_image_pix = TPageDepot_NewItem(self, sizeof(TPageImage));
	if (page_image_pix == slim_pix_nil)
		return slim_pix_nil;
	TPageDepot_ChainChildLast(self, image_incl_pix, page_image_pix);
	page_image = TPageDepot_LocateItem(self, page_image_pix);
	page_image->fPageImageType = SLIM_PAGEIMAGE_LISTITEM;
	page_image->fPageImageFlag = SLIM_FLAG_NONE;
	page_image->fImage = slim_nil;
	page_image->fAltText = slim_nil;
	page_image->fImageElement = slim_pix_nil;
	page_image->fDocWidth = -1; page_image->fDocHeight = -1;
	TPageDepot_UnlocateItem(self, page_image_pix);
	return page_image_pix;
}

slim_int
TPageDepot_ImageSizeX(TPageDepot *self, slim_pix in_page_image_pix, slim_pix in_image_incl_pix,
					  slim_int *out_width, slim_int *out_height, slim_bool in_alt_rect)
{
	slim_pix page_font_pix;
	TPageInclusion_Image *image_incl;
	TPageImage *page_image;
	TString alt_text;
	TPageFont *page_font;
	TI18NCharLenInfo chlen_info;
	slim_char *s;
	slim_int width, height, flag, len, chset, border_w;
	slim_int config, icon_margin, icon_w, icon_h, alt_w, alt_h;

	width = height = -1;
	flag = SLIM_FLAG_NONE;

	if (in_image_incl_pix == slim_pix_nil)
		in_image_incl_pix = TPageDepot_ParentItem(self, in_page_image_pix);
	image_incl = TPageDepot_LockItem(self, in_image_incl_pix);
	page_image = TPageDepot_LockItem(self, in_page_image_pix);
	if (page_image->fPageImageType == SLIM_PAGEIMAGE_NORMAL) {
		config = TBrowserPane_PlaceHolderConfig(self->fPane);
		if (TBrowserPane_NeedAdjustMag(self->fPane)) {
			border_w = TBrowserPane_MagToExternal(self->fPane, 1);
			if (border_w == 0)
				border_w = 1;
		} else {
			border_w = 1;
		}
		if (self->fClass->fBuiltinImage[SLIM_BUILTINIMAGE_LOADING]) {
			icon_w = TWWWImage_Width(self->fClass->fBuiltinImage[SLIM_BUILTINIMAGE_LOADING]);
			icon_h = TWWWImage_Height(self->fClass->fBuiltinImage[SLIM_BUILTINIMAGE_LOADING]);
			icon_margin = TBrowserPane_PlaceHolderIconMargin(self->fPane);
			if (TBrowserPane_NeedAdjustMag(self->fPane)) {
				icon_w = TBrowserPane_MagToExternal(self->fPane, icon_w);
				icon_h = TBrowserPane_MagToExternal(self->fPane, icon_h);
				icon_margin = TBrowserPane_MagToExternal(self->fPane, icon_margin);
			}
			if (icon_margin < border_w)
				icon_margin = border_w;
		} else {
			icon_w = icon_h = 0;
			icon_margin = border_w;
		}

		page_font_pix = TPageDepot_DefaultPageFont(self);
		page_font = TPageDepot_LockItem(self, page_font_pix);
		alt_w = 0;
		alt_h = page_font->fFontMetricsInfo.fAscent + page_font->fFontMetricsInfo.fDescent;
		if (self->fClass->fGetImageAltText == slim_nil ||
			!(*self->fClass->fGetImageAltText)(self, in_page_image_pix, page_image, &alt_text, &chset)) {
			alt_text = page_image->fAltText;
			chset = TPageOutline_ContentStringCharSet(TPageDepot_PageOutline(self));
		}
		if (alt_text != slim_nil) {
			s = TString_Lock(alt_text);
			len = slim_strlen(s);
			if (len > 0) {
				TI18NCharLenInfo_Init(&chlen_info, chset);
				alt_w = TPageDepot_GetCharsWidth(self, page_font, s, len, chset, &chlen_info);
			}
			TString_Unlock(alt_text);
			if (alt_w > 0) {
				if (!(config & SLIM_DEPOT_IMGPH_NOICON_FOR_VALIDALTTEXT))
					flag |= SLIM_EDITOR_IMAGE_ICON_PLACEHOLDER;
				if (!(config & SLIM_DEPOT_IMGPH_NOALTTEXT))
					flag |= SLIM_EDITOR_IMAGE_ALT_PLACEHOLDER;
			} else {
				if (!(config & SLIM_DEPOT_IMGPH_NOICON_FOR_EMPTYALTTEXT))
					flag |= SLIM_EDITOR_IMAGE_ICON_PLACEHOLDER;
			}
		} else {
			if (!(config & SLIM_DEPOT_IMGPH_NOICON_FOR_NOALTTEXT))
				flag |= SLIM_EDITOR_IMAGE_ICON_PLACEHOLDER;
		}
		TPageDepot_UnlockItem(self, page_font_pix);

		if (flag & SLIM_EDITOR_IMAGE_ICON_PLACEHOLDER) {
			height = icon_margin * 2;
			width = height + icon_w;
			if (flag & SLIM_EDITOR_IMAGE_ALT_PLACEHOLDER) {
				width += icon_margin + alt_w;
				height += SLIM_MAX(alt_h, icon_h);
			} else {
				height += icon_h;
			}
		} else {
			width = border_w * 2;
			height = alt_h + width;
			if (flag & SLIM_EDITOR_IMAGE_ALT_PLACEHOLDER)
				width += alt_w;
		}
	}
	if ((image_incl->fFlag & SLIM_IMAGEINC_SIZEAVAIL) && !in_alt_rect){
		width = image_incl->fLogicalWidth;
		height = image_incl->fLogicalHeight;
		if (TBrowserPane_NeedAdjustMag(self->fPane)){
			width = TBrowserPane_MagToExternal(self->fPane, width);
			height = TBrowserPane_MagToExternal(self->fPane, height);
		}
		flag |= SLIM_EDITOR_IMAGE_ORIG_SIZE_AVAIL;
	}
	TPageDepot_UnlockItem(self, in_page_image_pix);
	TPageDepot_UnlockItem(self, in_image_incl_pix);

	*out_width = width;
	*out_height = height;

	return flag;
}

slim_bool
TPageDepot_ImageInclusionSizeReady(TPageDepot *self, slim_pix in_image_incl_pix)
{
	slim_bool ready;
	TPageInclusion_Image *image_incl;

	image_incl = TPageDepot_LocateItem(self, in_image_incl_pix);
	if (image_incl->fBase.fContent == slim_nil || TContent_CheckDone(image_incl->fBase.fContent)){
		ready = slim_true;
	}else if (image_incl->fFlag & SLIM_IMAGEINC_NOTIMAGE){
		ready = slim_true;
	}else{
		ready = ((image_incl->fFlag & SLIM_IMAGEINC_SIZEAVAIL) != 0);
	}
	TPageDepot_UnlocateItem(self, in_image_incl_pix);
	return ready;
}

slim_bool
TPageDepot_ImageSizeReady(TPageDepot *self, slim_pix in_page_image_pix)
{
	return TPageDepot_ImageInclusionSizeReady(self, TPageDepot_ParentItem(self, in_page_image_pix));
}

static void
TPageDepot_Draw3DBorder(TPageDepot *self, TAWSDrawContext in_aws_dc, TRect *in_r, slim_int in_border_width)
{
	TRect inner_r;
	TColor color[SLIM_STYLE_EDGES];
	slim_int style[SLIM_STYLE_EDGES];
	slim_int i;

	inner_r = *in_r;
	TRect_Inset(&inner_r, in_border_width, in_border_width);
	color[SLIM_STYLE_LEFT] = SLIM_COLOR_RGB(128, 128, 128); color[SLIM_STYLE_TOP] = color[SLIM_STYLE_LEFT];
	color[SLIM_STYLE_RIGHT] = SLIM_COLOR_RGB(192, 192, 192); color[SLIM_STYLE_BOTTOM] = color[SLIM_STYLE_RIGHT];
	for (i = 0; i < SLIM_STYLE_EDGES; i++)
		style[i] = SLIM_STYLE_ENUM_SOLID;
	TBrowserPane_AWSDrawBorder(self->fPane, in_aws_dc, in_r, &inner_r, color, style);
}

static void
TPageDepot_AllocTemporaryImage(TPageDepot *self, slim_pix in_pix, TEditorStyle_BGImageBlock *in_style,
							   slim_bool in_anime)
{
	slim_pix image_incl_pix, image_box_pix;
	TPageEditor *editor;
	TPageInclusion_Image *image_incl;
	TPageImage *page_image;
	TEditorItem_Image *editor_image;
	TWWWImage image, image2;
	iTWWWImage *i_image;
	TWWWPixelMap *pixmap;
	slim_int screen_width, screen_height, curframe;
	slim_bool repeat_x, repeat_y;

	editor = TPageDepot_PageEditor(self);
	image_incl_pix = TPageDepot_ParentItem(self, in_pix);
	image_incl = TPageDepot_LockItem(self, image_incl_pix);
	page_image = TPageDepot_LockItem(self, in_pix);
	if (!(image_incl->fFlag & SLIM_IMAGEINC_VALID_IMAGE) || !image_incl->fImage)
		goto exit;
	if (in_anime) {
		if (TWWWImage_Frames(image_incl->fImage) <= 1)
			goto exit;
		i_image = TWWWImage_Lock(image_incl->fImage);
		curframe = i_image->fCurFrame;
		TWWWImage_Unlock(image_incl->fImage);
		if (curframe < 0)
			goto exit;
	} else {
		if (!(image_incl->fFlag & SLIM_IMAGEINC_FRAMESDETERMINED) || TWWWImage_Frames(image_incl->fImage) != 1)
			goto exit;
		curframe = 0;
	}
	switch(page_image->fPageImageType) {
	case SLIM_PAGEIMAGE_NORMAL:
		image_box_pix = TPageDepot_PageImageBoxPix(self, in_pix);
		editor_image = TPageEditor_LocateItem(editor, image_box_pix);
		screen_width = editor_image->fInnerRect.fWidth;
		screen_height = editor_image->fInnerRect.fHeight;
		TPageEditor_UnlocateItem(editor, image_box_pix);
		if (page_image->fImage) {
			if (screen_width == TWWWImage_Width(page_image->fImage)
				&& screen_height == TWWWImage_Height(page_image->fImage))
				goto exit;
			TWWWImage_Delete(page_image->fImage);
			page_image->fImage = slim_nil;
		}
		break;
	case SLIM_PAGEIMAGE_BACKGROUND:
		if (page_image->fImage)
			goto exit;
		screen_width = image_incl->fLogicalWidth; screen_height = image_incl->fLogicalHeight;
		TPageDepot_AdjustBackgroundImageSize(self, &screen_width, &screen_height);
		break;
	default:
		SLIM_ASSERT(slim_false);
		goto exit;
	}

	pixmap = TWWWImage_LockPixelMap(image_incl->fImage, curframe);
	if (in_anime
		|| screen_width != image_incl->fWidth
		|| screen_height != image_incl->fHeight
		|| !(pixmap->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_OPTIMIZED)) {
		image = WWWImage_New(&self->fClass->fWWWImageClass);
		if (!image) {
			page_image->fPageImageFlag |= SLIM_PAGEIMAGE_NOTIMAGE;
			goto exit_2;
		}
		i_image = TWWWImage_Lock(image);
		if (!TWWWPixelMap_InitializePixelMap(&i_image->fPixelMap0,
			i_image->fClass->fPixelMapTypeTo[pixmap->fPixelMapType].fNativePixelMapType,
			screen_width, screen_height, pixmap)) {
			page_image->fPageImageFlag |= SLIM_PAGEIMAGE_NOTIMAGE;
			TWWWImage_Unlock(image);
			TWWWImage_Delete(image);
			goto exit_2;
		}
		i_image->fWidth = screen_width;
		i_image->fHeight = screen_height;
		i_image->fFrames = 1;
		TWWWImage_Unlock(image);
		if (!in_anime &&
			page_image->fPageImageType == SLIM_PAGEIMAGE_BACKGROUND) {
			repeat_x = (in_style->fBackgroundRepeat == SLIM_STYLE_ENUM_REPEAT ||
				in_style->fBackgroundRepeat == SLIM_STYLE_ENUM_REPEAT_X);
			repeat_y = (in_style->fBackgroundRepeat == SLIM_STYLE_ENUM_REPEAT ||
				in_style->fBackgroundRepeat == SLIM_STYLE_ENUM_REPEAT_Y);
			if ((repeat_x && screen_width <= 16) || (repeat_y && screen_height <= 16)){
				image2 = TWWWImage_NewTiledImage(image, repeat_x ? 32 : screen_width, repeat_y ? 32 : screen_height);
				TWWWImage_Delete(image);
				if (!image2) {
					page_image->fPageImageFlag |= SLIM_PAGEIMAGE_NOTIMAGE;
					goto exit_2;
				}
				page_image->fImage = image2;
			} else
				page_image->fImage = image;
		} else
			page_image->fImage = image;
		page_image->fPageImageFlag &= ~SLIM_PAGEIMAGE_NOTIMAGE;
	}
exit_2:
	TWWWImage_UnlockPixelMap(image_incl->fImage, curframe);
exit:
	TPageDepot_UnlockItem(self, in_pix);
	TPageDepot_UnlockItem(self, image_incl_pix);
}

static slim_int
TPageDepot_BitBltImage(TPageDepot *self, TAWSDrawContext in_awsdc, TWWWImage in_image,
					   slim_int in_image_width, slim_int in_image_height, TRect *in_r)
{
	slim_int threshold, pixels, x, y, w0, w, h, right, bottom;
	iTWWWImage *i_image;
	TWWWPixelMap *pixmap;
	TRect r, rr, dest_r;
	TWWWPixelMap resized_map;
	slim_int err;
	slim_bool noclip, b;

	i_image = TWWWImage_Lock(in_image);
	if (i_image->fFrames == 0) {
		TWWWImage_Unlock(in_image);
		return SLIM_E_WOULDBLOCK;
	}

	err = SLIM_E_OK;
	threshold = TPageDepot_BrowserPref(self)->fSplitBltThreshold;
	TRect_SetRect(&r, in_r);
	TRect_IntersectRect(&r, &self->fPane->fPageLayout.fClipRect, &rr);
	noclip = (r.fWidth == rr.fWidth && r.fHeight == rr.fHeight);
	pixels = r.fWidth * r.fHeight;
	pixmap = TWWWImage_LockPixelMap(in_image, i_image->fCurFrame);
	if (r.fWidth == in_image_width && r.fHeight == in_image_height
		&& (threshold >= 0 || (noclip && pixels <= -threshold))
		&& (pixmap->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_OPTIMIZED ||
			pixmap->fPixelMapType == i_image->fClass->fPixelMapTypeTo[pixmap->fPixelMapType].fNativePixelMapType)) {
		if (r.fHeight > pixmap->fValidLines)
			r.fHeight = pixmap->fValidLines;
#ifdef SLIM_CONFIG_USE_PLATE
		if (TPWSContext_IsEnableDrawMag(self->fPane->fBrowserWindow->fPlateWindowContext)) {
			if (!TBrowserPane_DrawMagBitBlt(self->fPane, in_awsdc, pixmap,
				i_image->fClass->fPixelMapTypeTo[pixmap->fPixelMapType].fNativePixelMapType, &r, 0, 0)) {
				err = SLIM_E_NOMEM;
			}
		} else {
			TBrowserPane_AWSBitBlt(self->fPane, in_awsdc, pixmap, &r, 0, 0);
		}
#else
		TBrowserPane_AWSBitBlt(self->fPane, in_awsdc, pixmap, &r, 0, 0);
#endif
	} else {
		threshold = SLIM_ABS(threshold);
		if (threshold == 0 || (noclip && pixels <= threshold)) {
#ifdef SLIM_CONFIG_USE_PLATE
			if (TPWSContext_IsEnableDrawMag(self->fPane->fBrowserWindow->fPlateWindowContext)) {
 				if (!TBrowserPane_DrawMagBitBlt(self->fPane, in_awsdc, pixmap,
					i_image->fClass->fPixelMapTypeTo[pixmap->fPixelMapType].fNativePixelMapType, in_r, 0, 0)) {
					err = SLIM_E_NOMEM;
				}
			} else {
#else
			{
#endif
#ifdef USE_EXT_RESIZE
        /* if (r.fHeight > pixmap->fValidLines) */
        /*  r.fHeight = pixmap->fValidLines; */
        TBrowserPane_AWSStretchBitBlt(self->fPane, in_awsdc, pixmap,slim_nil, &r, 0, 0);
        b=slim_true;
        /* waveStretchBltPeer(); */
#else
				b = TWWWPixelMap_InitializePixelMap(&resized_map,
						i_image->fClass->fPixelMapTypeTo[pixmap->fPixelMapType].fNativePixelMapType,
						r.fWidth, r.fHeight, pixmap);
				if (b) {
					if (r.fHeight > resized_map.fValidLines)
						r.fHeight = resized_map.fValidLines;
					TBrowserPane_AWSBitBlt(self->fPane, in_awsdc, &resized_map, &r, 0, 0);
					TWWWPixelMap_Finalize(&resized_map);
				} else {
					err = SLIM_E_NOMEM;
				}
#endif /*USE_EXT_RESIZE*/
			}
		} else if (!TRect_IsEmpty(&rr)) {
			TRect_Offset(&rr, -in_r->fX, -in_r->fY);
			right = rr.fX + rr.fWidth;
			bottom = rr.fY + rr.fHeight;
			w0 = rr.fWidth;
			h = threshold / w0;
			if (h == 0) {
				h = 1;
				w0 = threshold;
			}
			b = slim_true;
			for (y = rr.fY; y < bottom; y += h) {
				if (bottom - y < h)
					h = bottom - y;
				dest_r.fY = y;
				dest_r.fHeight = h;
				w = w0;
				for (x = rr.fX; x < right; x += w) {
					if (right - x < w0)
						w = right - x;
					dest_r.fX = x;
					dest_r.fWidth = w;
#ifdef SLIM_CONFIG_USE_PLATE
					if (TPWSContext_IsEnableDrawMag(self->fPane->fBrowserWindow->fPlateWindowContext)) {
						if (!TBrowserPane_DrawMagPartialBitBlt(self->fPane, in_awsdc, pixmap,
							i_image->fClass->fPixelMapTypeTo[pixmap->fPixelMapType].fNativePixelMapType, in_r, &dest_r)) {
							err = SLIM_E_NOMEM;
							break;
						}
					} else {
#else
					{
#endif
#ifdef USE_EXT_RESIZE
                        TRect_SetXYWH(&r, in_r->fX + x, in_r->fY + y, in_r->fWidth, in_r->fHeight);
                        /*if (r.fHeight > pixmap->fValidLines)*/
                        /*  r.fHeight = pixmap->fValidLines;*/
                        
                        /*SLIM_DP(("HERE"));*/
                        TBrowserPane_AWSStretchBitBlt(self->fPane, in_awsdc, pixmap,in_r, &r, 0, 0);
                        b=slim_true;
                        /*waveStretchBltPeer();*/
#else
						b = TWWWPixelMap_InitializePartialPixelMap(&resized_map,
								i_image->fClass->fPixelMapTypeTo[pixmap->fPixelMapType].fNativePixelMapType,
								in_r->fWidth, in_r->fHeight, &dest_r, pixmap);
						if (b) {
							TRect_SetXYWH(&r, in_r->fX + x, in_r->fY + y, w, h);
							if (r.fHeight > resized_map.fValidLines)
								r.fHeight = resized_map.fValidLines;
							TBrowserPane_AWSBitBlt(self->fPane, in_awsdc, &resized_map, &r, 0, 0);
							TWWWPixelMap_Finalize(&resized_map);
						} else {
							err = SLIM_E_NOMEM;
							break;
						}
#endif /* USE_EXT_RESIZE */
					}
				}
				if (!b)
					break;
			}
		}
	}
	TWWWImage_UnlockPixelMap(in_image, i_image->fCurFrame);
	TWWWImage_Unlock(in_image);
	return err;
}

static slim_int
TPageDepot_BitBltPageImage(TPageDepot *self, TAWSDrawContext in_awsdc, slim_pix in_pix, TRect *in_editor_rect)
{
	TPageInclusion_Image *image_incl;
	slim_pix image_incl_pix;
	slim_int image_width, image_height;
	TPageImage *page_image;
	TWWWImage image;
	slim_int err;

	image_incl_pix = TPageDepot_ParentItem(self, in_pix);
	image_incl = TPageDepot_LocateItem(self, image_incl_pix);
	page_image = TPageDepot_LocateItem(self, in_pix);
	if (image_incl->fState == SLIM_IMAGEINC_NEEDOPEN ||
		(image_incl->fFlag & SLIM_IMAGEINC_NOTIMAGE) ||
		(page_image->fPageImageFlag & SLIM_PAGEIMAGE_NOTIMAGE)) {
		err = SLIM_E_NOTFOUND;
		TPageDepot_UnlocateItem(self, image_incl_pix);
		TPageDepot_UnlocateItem(self, in_pix);
		return err;
	}
	if (page_image->fImage == slim_nil) {
		image = image_incl->fImage;
		image_width = image_incl->fWidth;
		image_height = image_incl->fHeight;
	} else {
		image = page_image->fImage;
		image_width = TWWWImage_Width(page_image->fImage);
		image_height = TWWWImage_Height(page_image->fImage);
	}
	if (image == slim_nil) {
		err = SLIM_E_NOTFOUND;
		TPageDepot_UnlocateItem(self, image_incl_pix);
		TPageDepot_UnlocateItem(self, in_pix);
		return err;
	}
	if (!(image_incl->fFlag & SLIM_IMAGEINC_SIZEAVAIL)) {
		err = SLIM_E_WOULDBLOCK;
		TPageDepot_UnlocateItem(self, image_incl_pix);
		TPageDepot_UnlocateItem(self, in_pix);
		return err;
	}
	TPageDepot_UnlocateItem(self, image_incl_pix);
	TPageDepot_UnlocateItem(self, in_pix);

	err = TPageDepot_BitBltImage(self, in_awsdc,
		image, image_width, image_height, in_editor_rect);
	return err;
}

static void
TPageDepot_DrawImageX(TPageDepot *self, TAWSDrawContext in_awsdc, slim_pix in_pix, slim_int in_x, slim_int in_y)
{
	slim_pix image_incl_pix, page_font_pix, image_box_pix;
	TPageEditor *editor;
	TPageInclusion_Image *image_incl;
	TPageImage *page_image;
	TEditorItem_Image *editor_image;
	TWWWImage image, icon_image;
	iTWWWImage *i_image;
	TWWWPixelMap *pixmap;
	TRect r, rsave, r_icon;
	slim_int incl_flag, border_w, icon, icon_w, icon_h, icon_margin, valid_lines, x, y, w, h, image_height;
	TPageFont *page_font;
	TString alt_text;
	slim_char *s;
	slim_int len, charset;
	slim_bool notfound, corrupt, draw, clipped;

	editor = TPageDepot_PageEditor(self);
	page_image = TPageDepot_LockItem(self, in_pix);
	image_box_pix = TPageDepot_PageImageBoxPix(self, in_pix);
	editor_image = TPageEditor_LockItem(editor, image_box_pix);

	image_incl_pix = TPageDepot_ParentItem(self, in_pix);
	image_incl = TPageDepot_LockItem(self, image_incl_pix);
	incl_flag = image_incl->fFlag;
	notfound = (incl_flag & SLIM_IMAGEINC_NOTFOUND);
	corrupt = (incl_flag & (SLIM_IMAGEINC_NOTIMAGE|SLIM_IMAGEINC_CORRUPT_IMAGE) || (page_image->fPageImageFlag & SLIM_PAGEIMAGE_NOTIMAGE));
	if (notfound && self->fClass->fBuiltinImage[SLIM_BUILTINIMAGE_NOTFOUND]) {
		icon = SLIM_BUILTINIMAGE_NOTFOUND;
	} else if (corrupt && self->fClass->fBuiltinImage[SLIM_BUILTINIMAGE_CORRUPT]) {
		icon = SLIM_BUILTINIMAGE_CORRUPT;
	} else if (self->fClass->fBuiltinImage[SLIM_BUILTINIMAGE_LOADING]) {
		icon = SLIM_BUILTINIMAGE_LOADING;
	} else {
		icon = -1;
	}

#ifdef STB_PATCHES_118
#ifdef STB_PATCHES_119
    if (!TBrowserPane_ImageDisplayLoadingIcon(self->fPane))
        icon = -1;
#endif /*STB_PATCHES_119*/
#endif /*STB_PATCHES_118*/

	if (TBrowserPane_NeedAdjustMag(self->fPane)) {
		border_w = TBrowserPane_MagToExternal(self->fPane, 1);
		if (border_w * 2 > editor_image->fInnerRect.fWidth) 
			border_w = editor_image->fInnerRect.fWidth / 2;
		if (border_w * 2 > editor_image->fInnerRect.fHeight) 
			border_w = editor_image->fInnerRect.fHeight / 2;
		if (border_w == 0)
			border_w = 1;
	} else {
		border_w = 1;
	}
	if (icon >= 0) {
		icon_image = self->fClass->fBuiltinImage[icon];
		icon_w = TWWWImage_Width(icon_image);
		icon_h = TWWWImage_Height(icon_image);
		icon_margin = TBrowserPane_PlaceHolderIconMargin(self->fPane);
		if (TBrowserPane_NeedAdjustMag(self->fPane)) {
			icon_w = TBrowserPane_MagToExternal(self->fPane, icon_w);
			icon_h = TBrowserPane_MagToExternal(self->fPane, icon_h);
			icon_margin = TBrowserPane_MagToExternal(self->fPane, icon_margin);
		}
		if (icon_margin < border_w)
			icon_margin = border_w;
	} else {
		icon_image = slim_nil;
		icon_w = icon_h = 0;
		icon_margin = border_w;
	}
	if (self->fClass->fGetImageAltText == slim_nil ||
		!(*self->fClass->fGetImageAltText)(self, in_pix, page_image, &alt_text, &charset)) {
		alt_text = page_image->fAltText;
		charset = TPageOutline_ContentStringCharSet(TPageDepot_PageOutline(self));
	}

	if (icon == SLIM_BUILTINIMAGE_LOADING && (self->fFlag & SLIM_DEPOT_NO_BUILTINIMAGE_LOADING)) {
		draw = slim_false;
	} else if (self->fClass->fNeedDrawingImageIcon) {
		draw = (*self->fClass->fNeedDrawingImageIcon)(self, icon, in_pix, image_incl);
	} else {
		slim_int check_flag, minsize, minsize_border, threshold_w, threshold_h;

		if (alt_text != slim_nil) {
			draw = slim_true;
		} else {
			draw = !(TBrowserPane_PlaceHolderConfig(self->fPane) & SLIM_DEPOT_IMGPH_HIDE_NOALTTEXT);
		}
		if (draw) {
			if (notfound) {
				check_flag = SLIM_DEPOT_IMGPH_HIDE_NOTFOUND;
			} else if (corrupt) {
				check_flag = SLIM_DEPOT_IMGPH_HIDE_CORRUPT;
			} else if (image_incl->fState == SLIM_IMAGEINC_NEEDOPEN) {
				check_flag = SLIM_DEPOT_IMGPH_HIDE_NOTDISPLAY;
			} else if (image_incl->fBase.fContent != slim_nil
				&& TContent_IsUseNet(image_incl->fBase.fContent)
				&& !TContent_IsReadFromCache(image_incl->fBase.fContent)) {
				check_flag = SLIM_DEPOT_IMGPH_HIDE_LOADFROMNET;
			} else {
				check_flag = SLIM_DEPOT_IMGPH_HIDE_LOADFROMLOCAL;
			}
			draw = !(TBrowserPane_PlaceHolderConfig(self->fPane) & check_flag);
		}
		if (draw) {
			minsize_border = border_w * 2 + 1;
			minsize = TBrowserPane_PlaceHolderDrawMinSize(self->fPane);
			if (TBrowserPane_NeedAdjustMag(self->fPane)) {
				minsize = TBrowserPane_MagToExternal(self->fPane, minsize);
				if (minsize < minsize_border)
					minsize = minsize_border;
			}
			if (editor_image->fEditorImageFlag & SLIM_EDITOR_IMAGE_ICON_PLACEHOLDER) {
				threshold_w = threshold_h = minsize;
			} else {
				if (editor_image->fEditorImageFlag & SLIM_EDITOR_IMAGE_WIDTH_SPECIFIED)
					threshold_w = minsize;
				else
					threshold_w = minsize_border;
				if (editor_image->fEditorImageFlag & SLIM_EDITOR_IMAGE_HEIGHT_SPECIFIED)
					threshold_h = minsize;
				else
					threshold_h = minsize_border;
			}
			if (editor_image->fInnerRect.fWidth < threshold_w
				|| editor_image->fInnerRect.fHeight < threshold_h) {
				draw = slim_false;
			}
		}
	}
	if (!draw) {
		TPageDepot_UnlockItem(self, image_incl_pix);
		TPageEditor_UnlockItem(editor, image_box_pix);
		TPageDepot_UnlockItem(self, in_pix);
		return;
	}
	if (page_image->fImage == slim_nil) {
		image = image_incl->fImage;
		image_height = image_incl->fHeight;
	} else {
		image = page_image->fImage;
		image_height = TWWWImage_Height(page_image->fImage);
	}
	
#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
	/* mark the last drawing time */
	image_incl->fLastDrawTimeStamp = slimGetTickCountPeer();
#endif
	
	TPageDepot_UnlockItem(self, image_incl_pix);

	if ((incl_flag & SLIM_IMAGEINC_NOTIMAGE) || image == slim_nil || (page_image->fPageImageFlag & SLIM_PAGEIMAGE_NOTIMAGE))
		i_image = slim_nil;
	else
		i_image = TWWWImage_Lock(image);
	if (i_image == slim_nil || !(incl_flag & SLIM_IMAGEINC_SIZEAVAIL) || i_image->fFrames == 0)
		pixmap = slim_nil;
	else
		pixmap = TWWWImage_LockPixelMap(image, i_image->fCurFrame);
	if (pixmap){
		if (i_image->fCurFrame <= 0){
			valid_lines = pixmap->fValidLines;
		}else{
			valid_lines = pixmap->fHeight;
		}
	}else{
		valid_lines = 0;
	}

	if (editor_image->fInnerRect.fHeight != image_height && valid_lines != 0){
		valid_lines = (valid_lines * editor_image->fInnerRect.fHeight - image_height / 2) / image_height +
			((valid_lines * editor_image->fInnerRect.fHeight - image_height / 2) % image_height == 0 ? 0 : 1);
	}
	if (valid_lines < editor_image->fInnerRect.fHeight){
		TBrowserPane_AWSGetClipRect(self->fPane, in_awsdc, &rsave);
		TRect_SetXYWH(&r, in_x, in_y + valid_lines,
			editor_image->fInnerRect.fWidth, editor_image->fInnerRect.fHeight - valid_lines);
		TRect_IntersectRect(&rsave, &r, &r);
		clipped = !TRect_IsEqual(&rsave, &r);
		if (clipped) {
			TBrowserPane_AWSSetClipRect(self->fPane, in_awsdc, &r);
		}

		if ((editor_image->fEditorImageFlag & SLIM_EDITOR_IMAGE_ICON_PLACEHOLDER) && icon >= 0) {
			x = y = icon_margin;
			w = TWWWImage_Width(icon_image);
			h = TWWWImage_Height(icon_image);
			TRect_SetXYWH(&r_icon, in_x + x, in_y + y, icon_w, icon_h);
			TPageDepot_BitBltImage(self, in_awsdc, icon_image, w, h, &r_icon);
			x += icon_w + icon_margin;
		} else {
			x = y = border_w;
		}
		if ((editor_image->fEditorImageFlag & SLIM_EDITOR_IMAGE_ALT_PLACEHOLDER) && alt_text != slim_nil) {
			slim_int alt_y, width_txt, height_txt;
			TEditorItem_Inline *inline_item;
			TEditorStyle_InlineEx *style_ex;
			TEditorStyle_InlineDisplayEx *disp_style_ex;
			TColor text_color;
			TDrawTextInfo text_info;

			SLIM_ASSERT(editor_image->fInline != slim_pix_nil);
			page_font_pix = TPageDepot_DefaultPageFont(self);
			page_font = TPageDepot_LockItem(self, page_font_pix);
			inline_item = TPageEditor_LockItem(editor, editor_image->fInline);
			if (inline_item->fDisplayStyle.fColor != SLIM_COLOR_TRANSPARENT) {
				style_ex = TPageEditor_LockInlineStyleEx(editor, editor_image->fInline);
				s = TString_Lock(alt_text);
				len = slim_strlen(s);
				if (len > 0) {
#ifdef SLIM_CONFIG_USE_BIDI
					TString display_text = slim_nil;
#endif
					width_txt = editor_image->fInnerRect.fWidth - x;
					alt_y = (editor_image->fInnerRect.fHeight
						- page_font->fFontMetricsInfo.fAscent - page_font->fFontMetricsInfo.fDescent) / 2;
					if (alt_y > y)
						alt_y = y;
					if (alt_y < 0)
						alt_y = 0;
					height_txt = editor_image->fInnerRect.fHeight - alt_y;
#ifdef SLIM_CONFIG_USE_BIDI
					{
						slim_int bidi_flag;
						if (style_ex->fDirection == SLIM_STYLE_ENUM_RTL) {
							bidi_flag = SLIM_BIDI_FLAG_RTL;
						} else {
							bidi_flag = SLIM_BIDI_FLAG_LTR;
						}
						if (style_ex->fUnicodeBidi == SLIM_STYLE_ENUM_BIDI_OVERRIDE) {
							bidi_flag |= SLIM_BIDI_FLAG_OVERRIDE;
						}
						slim_bidi_make_display_text(s, len, charset, bidi_flag, &display_text);
						if (display_text != slim_nil) {
							/* s and len are overridden. */
							s = TString_Lock(display_text);
							len = slim_strlen(s);
						}
					}
#endif
					disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(editor, editor_image->fInline);
					text_color = TPageEditor_GetTextColor(editor, &inline_item->fDisplayStyle,
						inline_item->fDisplayStyle.fColor, disp_style_ex->fOpaqueBGColor);
					TPageEditor_UnlocateInlineDisplayStyleEx(editor, editor_image->fInline);
					TDrawTextInfo_Initialize(&text_info, charset, in_x + x, in_y + y, width_txt, height_txt,
							slim_www_style_to_aws_mode(style_ex->fDirection, style_ex->fUnicodeBidi),
							style_ex->fLetterSpacing, style_ex->fWordSpacing, page_font->fAWSFont, text_color);
#ifdef STB_PATCHES_118
#ifdef STB_PATCHES_119
		if (TBrowserPane_ImageRectAlt(self->fPane))
#endif /*STB_PATCHES_119*/
#endif /*STB_PATCHES_118*/

					TBrowserPane_AWSDrawText(self->fPane, in_awsdc, s, len, &text_info);
#ifdef SLIM_CONFIG_USE_BIDI
					if (display_text != slim_nil) {
						TString_Unlock(display_text);
						TString_Delete(display_text);
					}
#endif
				}
				TString_Unlock(alt_text);
				TPageEditor_UnlockInlineStyleEx(editor, editor_image->fInline);
			}
			TPageEditor_UnlockItem(editor, editor_image->fInline);
			TPageDepot_UnlockItem(self, page_font_pix);
		}

#ifndef STB_PATCHES_119
		TRect_SetXYWH(&r, in_x, in_y, editor_image->fInnerRect.fWidth, editor_image->fInnerRect.fHeight);

#ifndef STB_PATCHES_150
		TPageDepot_Draw3DBorder(self, in_awsdc, &r, border_w);
#endif /* STB_PATCHES_150 */

#else

#ifdef STB_PATCHES_118
        if (TBrowserPane_ImageRectFrame(self->fPane))
        {
		TRect_SetXYWH(&r, in_x, in_y, editor_image->fInnerRect.fWidth, editor_image->fInnerRect.fHeight);
#ifndef STB_PATCHES_150
		TPageDepot_Draw3DBorder(self, in_awsdc, &r, border_w);
#endif /* STB_PATCHES_150 */
        }	
#endif /*STB_PATCHES_118*/	

#endif /*STB_PATCHES_119*/
		


		if (clipped) {
			TBrowserPane_AWSSetClipRect(self->fPane, in_awsdc, &rsave);
		}
	}
	TPageEditor_UnlockItem(editor, image_box_pix);
	if (pixmap)
		TWWWImage_UnlockPixelMap(image, i_image->fCurFrame);
	if (i_image)
		TWWWImage_Unlock(image);
	TPageDepot_UnlockItem(self, in_pix);
}

void
TPageDepot_DrawImage(TPageDepot *self, TAWSDrawContext in_awsdc, slim_pix in_pix, slim_int in_x, slim_int in_y)
{
	slim_int crisis_type;
	slim_pix image_box_pix;
	TPageEditor *editor;
	TEditorItem_Image *editor_image;
	TRect r;

	/* change memory crisis_type */
	crisis_type = TBrowser_SetMemoryCrisisType(TPageDepot_Browser(self), SLIM_BROWSER_MEMORYCRISIS_IMAGE);

	if (TPageDepot_BrowserPref(self)->fKeepResizedImage)
		TPageDepot_AllocTemporaryImage(self, in_pix, slim_nil, slim_false);
	TPageDepot_DrawImageX(self, in_awsdc, in_pix, in_x, in_y);
	editor = TPageDepot_PageEditor(self);
	image_box_pix = TPageDepot_PageImageBoxPix(self, in_pix);
	editor_image = TPageEditor_LocateItem(editor, image_box_pix);
	TRect_SetXYWH(&r, in_x, in_y, editor_image->fInnerRect.fWidth, editor_image->fInnerRect.fHeight);
	TPageEditor_UnlocateItem(editor, image_box_pix);
	TPageDepot_BitBltPageImage(self, in_awsdc, in_pix, &r);

	TBrowser_SetMemoryCrisisType(TPageDepot_Browser(self), crisis_type);
	return;
}

slim_int
TPageDepot_DrawItemImage(TPageDepot *self, TAWSDrawContext in_awsdc, slim_pix in_pix, slim_int in_x, slim_int in_y)
{
	slim_int crisis_type;
	slim_pix image_box_pix;
	TPageEditor *editor;
	TEditorItem_Marker *marker;
	TRect r;
	slim_int err;

	/* change memory crisis_type */
	crisis_type = TBrowser_SetMemoryCrisisType(TPageDepot_Browser(self), SLIM_BROWSER_MEMORYCRISIS_IMAGE);

	editor = TPageDepot_PageEditor(self);
	image_box_pix = TPageDepot_PageImageBoxPix(self, in_pix);
	marker = TPageEditor_LocateItem(editor, image_box_pix);
	TRect_SetXYWH(&r, in_x, in_y, marker->fRect.fWidth, marker->fRect.fHeight);
	TPageEditor_UnlocateItem(editor, image_box_pix);
	err = TPageDepot_BitBltPageImage(self, in_awsdc, in_pix, &r);

	TBrowser_SetMemoryCrisisType(TPageDepot_Browser(self), crisis_type);
	return err;
}

static slim_bool
TPageDepot_PrepareTilePixelMapParam(TPageDepot *self, slim_int in_width, slim_int in_height,
									slim_bool in_repeat_x, slim_bool in_repeat_y,
									slim_int *inout_pos_x, slim_int *inout_pos_y, TRect *inout_r)
{
	slim_int t1, t2;
	TRect r;

	if (!TRect_IntersectRect(inout_r, &self->fPane->fPageLayout.fClipRect, &r))
		return slim_false;
	if ((in_width == 0) || (in_height == 0))
		return slim_false;
	*inout_pos_x -= r.fX - inout_r->fX;
	*inout_pos_y -= r.fY - inout_r->fY;
	TRect_SetRect(inout_r, &r);

	if (in_repeat_x){
		if (*inout_pos_x >= 0)
			*inout_pos_x = SLIM_POSITIVE_MOD(*inout_pos_x, in_width);
		else
			*inout_pos_x = in_width - SLIM_POSITIVE_MOD(-(*inout_pos_x), in_width);
		if (*inout_pos_x != 0)
			*inout_pos_x -= in_width;
	} else {
		t1 = SLIM_MAX(*inout_pos_x, 0);
		t2 = SLIM_MIN(*inout_pos_x + in_width, inout_r->fWidth);
		if (t1 >= t2)
			return slim_false;
		inout_r->fX += t1;
		inout_r->fWidth = t2 - t1;
		*inout_pos_x -= t1;
	}

	if (in_repeat_y){
		if (*inout_pos_y >= 0)
			*inout_pos_y = SLIM_POSITIVE_MOD(*inout_pos_y, in_height);
		else
			*inout_pos_y = in_height - SLIM_POSITIVE_MOD(-(*inout_pos_y), in_height);
		if (*inout_pos_y != 0)
			*inout_pos_y -= in_height;
	} else {
		t1 = SLIM_MAX(*inout_pos_y, 0);
		t2 = SLIM_MIN(*inout_pos_y + in_height, inout_r->fHeight);
		if (t1 >= t2)
			return slim_false;
		inout_r->fY += t1;
		inout_r->fHeight = t2 - t1;
		*inout_pos_y -= t1;
	}

	return slim_true;
}

static void
TPageDepot_DrawTilePixelMap(TPageDepot *self, TAWSDrawContext in_awsdc, TWWWPixelMap *in_pixmap,
							TRect *in_r, slim_int in_pos_x, slim_int in_pos_y,
							slim_int in_full_width, slim_int in_full_height,
							slim_bool in_repeat_x, slim_bool in_repeat_y)
{
	TRect r, rr;
	slim_int right, bottom;

	right = in_r->fX + in_r->fWidth;
	bottom = in_r->fY + in_r->fHeight;
	r.fWidth  = in_pixmap->fWidth;
	r.fHeight = in_pixmap->fHeight;
	if (r.fHeight > in_pixmap->fValidLines)
		r.fHeight = in_pixmap->fValidLines;
	for (r.fY = in_r->fY + in_pos_y; r.fY < bottom; r.fY += in_full_height) {
		for (r.fX = in_r->fX + in_pos_x; r.fX < right; r.fX += in_full_width) {
			if (TRect_IntersectRect(&r, in_r, &rr))
				TBrowserPane_AWSBitBlt(self->fPane, in_awsdc, in_pixmap, &rr, rr.fX - r.fX, rr.fY - r.fY);
			if (!in_repeat_x)
				break;
		}
		if (!in_repeat_y)
			break;
	}
}

static slim_bool
TPageDepot_DrawBackgroundImageY(TPageDepot *self, TWWWImageClass *in_image_class, TAWSDrawContext in_awsdc,
								TWWWPixelMap *in_pixmap, TRect *in_draw_r, slim_int in_pos_x, slim_int in_pos_y,
								slim_int in_image_width, slim_int in_image_height,
								slim_bool in_repeat_x, slim_bool in_repeat_y,
								slim_int in_w0, slim_int in_h0, TRect *in_partial_r)
{
	slim_int x, y, w, h, right, bottom;
	TRect dest_r;
	TWWWPixelMap resized_map;
	slim_bool b;

	right = in_partial_r->fX + in_partial_r->fWidth;
	bottom = in_partial_r->fY + in_partial_r->fHeight;

	h = in_h0;
	for (y = in_partial_r->fY; y < bottom; y += h) {
		if (bottom - y < in_h0)
			h = bottom - y;
		dest_r.fY = y;
		dest_r.fHeight = h;
		w = in_w0;
		for (x = in_partial_r->fX; x < right; x += w) {
			if (right - x < in_w0)
				w = right - x;
			dest_r.fX = x;
			dest_r.fWidth = w;
#ifdef SLIM_CONFIG_USE_PLATE
			if (TPWSContext_IsEnableDrawMag(self->fPane->fBrowserWindow->fPlateWindowContext)) {
				if (!TBrowserPane_DrawMagTilePixelMap(self->fPane, in_awsdc, in_pixmap,
					in_image_class->fPixelMapTypeTo[in_pixmap->fPixelMapType].fNativePixelMapType,
					in_draw_r, in_pos_x, in_pos_y, in_repeat_x,	in_repeat_y, in_image_width, in_image_height, &dest_r)) {
					return slim_false;
				}
			} else {
#else
			{
#endif
				b = TWWWPixelMap_InitializePartialPixelMap(&resized_map,
						in_image_class->fPixelMapTypeTo[in_pixmap->fPixelMapType].fNativePixelMapType,
						in_image_width, in_image_height, &dest_r, in_pixmap);
				if (b) {
					TPageDepot_DrawTilePixelMap(self, in_awsdc, &resized_map, in_draw_r, in_pos_x + x, in_pos_y + y,
												in_image_width, in_image_height, in_repeat_x, in_repeat_y);
					TWWWPixelMap_Finalize(&resized_map);
				} else {
					return slim_false;
				}
			}
		}
	}
	return slim_true;
}

static void
TPageDepot_DrawBackgroundImageX(TPageDepot *self, TWWWImageClass *in_image_class, TAWSDrawContext in_awsdc,
		TWWWPixelMap *in_pixmap, slim_int in_width, slim_int in_height, TRect *in_r,
		slim_int in_pos_x, slim_int in_pos_y, slim_bool in_repeat_x, slim_bool in_repeat_y, slim_bool in_need_copy)
{
	TWWWPixelMap resized_map;
	TRect r, rr;
	slim_int image_width, image_height;
	slim_int threshold, pixels, w0, h0;
	slim_int x_1, x_2, w_1, w_2, y_1, y_2, h_1, h_2;
	slim_bool b, draw_all_pixels;

	image_width = in_width;
	image_height = in_height;
	threshold = TPageDepot_BrowserPref(self)->fSplitBltThreshold;
	pixels = image_width * image_height;
	draw_all_pixels = (in_r->fWidth >= image_width && in_r->fHeight >= image_height);
	if (image_width == in_pixmap->fWidth && image_height == in_pixmap->fHeight && !in_need_copy
		&& (threshold >= 0 || (draw_all_pixels && pixels <= -threshold))){
#ifdef SLIM_CONFIG_USE_PLATE
		if (TPWSContext_IsEnableDrawMag(self->fPane->fBrowserWindow->fPlateWindowContext)) {
			TBrowserPane_DrawMagTilePixelMap(self->fPane, in_awsdc, in_pixmap,
				in_image_class->fPixelMapTypeTo[in_pixmap->fPixelMapType].fNativePixelMapType,
				in_r, in_pos_x, in_pos_y, in_repeat_x, in_repeat_y, 0, 0, slim_nil);
		} else {
#else
		{
#endif
			if (in_pixmap->fHeight != in_pixmap->fValidLines) {
				TPageDepot_DrawTilePixelMap(self, in_awsdc, in_pixmap,
					in_r, in_pos_x, in_pos_y, in_pixmap->fWidth, in_pixmap->fHeight, in_repeat_x, in_repeat_y);
			} else {
				TBrowserPane_AWSTilePixelMap(self->fPane, in_awsdc, in_pixmap,
					in_r, in_pos_x, in_pos_y, in_repeat_x, in_repeat_y);
			}
		}
	} else {
		threshold = SLIM_ABS(threshold);
		if (threshold == 0 || (draw_all_pixels && pixels <= threshold)) {
#ifdef SLIM_CONFIG_USE_PLATE
			if (TPWSContext_IsEnableDrawMag(self->fPane->fBrowserWindow->fPlateWindowContext)) {
				TBrowserPane_DrawMagTilePixelMap(self->fPane, in_awsdc, in_pixmap,
				in_image_class->fPixelMapTypeTo[in_pixmap->fPixelMapType].fNativePixelMapType,
				in_r, in_pos_x, in_pos_y, in_repeat_x, in_repeat_y, image_width, image_height, slim_nil);
			} else  {
#else
			{
#endif
				b = TWWWPixelMap_InitializePixelMap(&resized_map,
						in_image_class->fPixelMapTypeTo[in_pixmap->fPixelMapType].fNativePixelMapType,
						image_width, image_height, in_pixmap);
				if (b) {
						if (resized_map.fHeight != resized_map.fValidLines) {
							TPageDepot_DrawTilePixelMap(self, in_awsdc, &resized_map,
								in_r, in_pos_x, in_pos_y, resized_map.fWidth, resized_map.fHeight, in_repeat_x, in_repeat_y);
						} else {
							TBrowserPane_AWSTilePixelMap(self->fPane, in_awsdc, &resized_map,
								in_r, in_pos_x, in_pos_y, in_repeat_x, in_repeat_y);
						}
						TWWWPixelMap_Finalize(&resized_map);
				}
			}
		} else {
			TRect_SetRect(&r, in_r);
			if (!TPageDepot_PrepareTilePixelMapParam(self, image_width, image_height, in_repeat_x, in_repeat_y,
													 &in_pos_x, &in_pos_y, &r))
				return;
			b = slim_true;

			if (image_width <= r.fWidth) {
				x_1 = 0; w_1 = image_width;
				x_2 = 0; w_2 = 0;
			} else if (image_width + in_pos_x >= r.fWidth) {
				x_1 = -in_pos_x; w_1 = r.fWidth;
				x_2 = 0; w_2 = 0;
			} else {
				x_1 = -in_pos_x; w_1 = image_width + in_pos_x;
				x_2 = 0; w_2 = r.fWidth - w_1;
			}
			if (image_height <= r.fHeight) {
				y_1 = 0; h_1 = image_height;
				y_2 = 0; h_2 = 0;
			} else if (image_height + in_pos_y >= r.fHeight) {
				y_1 = -in_pos_y; h_1 = r.fHeight;
				y_2 = 0; h_2 = 0;
			} else {
				y_1 = -in_pos_y; h_1 = image_height + in_pos_y;
				y_2 = 0; h_2 = r.fHeight - h_1;
			}

			if (w_1 > 0) {
				w0 = w_1;
				h0 = threshold / w0;
				if (h0 == 0) {
					h0 = 1; w0 = threshold;
				}
				TRect_SetXYWH(&rr, x_1, y_1, w_1, h_1);
				b = TPageDepot_DrawBackgroundImageY(self, in_image_class, in_awsdc, in_pixmap, &r, in_pos_x, in_pos_y,
													image_width, image_height, in_repeat_x, in_repeat_y,
													w0, h0, &rr);
				if (b) {
					TRect_SetXYWH(&rr, x_1, y_2, w_1, h_2);
					b = TPageDepot_DrawBackgroundImageY(self, in_image_class, in_awsdc, in_pixmap, &r, in_pos_x, in_pos_y,
														image_width, image_height, in_repeat_x, in_repeat_y,
														w0, h0, &rr);
				}
			}
			if (b && w_2 > 0) {
				w0 = w_2;
				h0 = threshold / w0;
				if (h0 == 0) {
					h0 = 1; w0 = threshold;
				}
				TRect_SetXYWH(&rr, x_2, y_1, w_2, h_1);
				b = TPageDepot_DrawBackgroundImageY(self, in_image_class, in_awsdc, in_pixmap, &r, in_pos_x, in_pos_y,
													image_width, image_height, in_repeat_x, in_repeat_y,
													w0, h0, &rr);
				if (b) {
					TRect_SetXYWH(&rr, x_2, y_2, w_2, h_2);
					b = TPageDepot_DrawBackgroundImageY(self, in_image_class, in_awsdc, in_pixmap, &r, in_pos_x, in_pos_y,
														image_width, image_height, in_repeat_x, in_repeat_y,
														w0, h0, &rr);
				}
			}
		}
	}
}

void
TPageDepot_DrawBackgroundImage(TPageDepot *self, TAWSDrawContext in_awsdc, TRect *in_r, TRect *in_base_r,
							   TEditorStyle_BGImageBlock *in_style)
{
	slim_int crisis_type;
	slim_pix page_image_pix, image_incl_pix;
	TRect view_r;
	TPageInclusion_Image *image_incl;
	TPageImage *page_image;
	TWWWImage image, new_image;
	iTWWWImage *i_image;
	TWWWPixelMap *pixmap, *new_pixmap;
	slim_int pos_x, pos_y, base_w, base_h, w, h, w_tile, h_tile;
	slim_bool repeat_x, repeat_y;
	slim_bool make_cache;
	slim_int cache_image_width;
	slim_int cache_image_height;
#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
	void *pixel_array, *pixel_mask;
#endif

	/* change memory crisis_type */
	crisis_type = TBrowser_SetMemoryCrisisType(TPageDepot_Browser(self), SLIM_BROWSER_MEMORYCRISIS_IMAGE);

	page_image_pix = in_style->fBackgroundImage;
	if (page_image_pix == slim_pix_nil){
		TBrowser_SetMemoryCrisisType(TPageDepot_Browser(self), crisis_type);
		return;
	}
	if (TPageDepot_BrowserPref(self)->fKeepResizedImage)
		TPageDepot_AllocTemporaryImage(self, page_image_pix, in_style, slim_false);

	TPageLayout_ContentRect(&self->fPane->fPageLayout, &view_r);
	if (in_style->fBackgroundAttachment == SLIM_STYLE_ENUM_FIXED) {
		pos_x = -in_r->fX;
		pos_y = -in_r->fY;
		base_w = view_r.fWidth;
		base_h = view_r.fHeight;
	} else {
		pos_x = in_base_r->fX - in_r->fX;
		pos_y = in_base_r->fY - in_r->fY;
		base_w = in_base_r->fWidth;
		base_h = in_base_r->fHeight;
	}

	/* start on-demand loaing and docoding */
	if (TRect_IntersectRect(in_r, &view_r, slim_nil)) {
		TPageDepot_AutoLoadImage(self, page_image_pix);
		TPageDepot_StartImageDecode(self, page_image_pix);
	}

	image_incl_pix = TPageDepot_ParentItem(self, page_image_pix);
	image_incl = TPageDepot_LockItem(self, image_incl_pix);
	page_image = TPageDepot_LockItem(self, page_image_pix);
#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
	/* PRINT_IMAGE_URL(image_incl, "[LP_DEBUG] TPageDepot_DrawBackgroundImage() protecting image: %s");*/
	image_incl->fFlag |= SLIM_IMAGEINC_DRAWING_BG;
#endif 
	if (page_image->fImage == slim_nil)
		image = image_incl->fImage;
	else
		image = page_image->fImage;
	if (image == slim_nil)
		goto escape;
	i_image = TWWWImage_Lock(image);
#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
	if ( image_incl->fState == SLIM_IMAGEINC_NEEDDECODE ) {
		PRINT_IMAGE_URL(image_incl, "[LP_DEBUG] TPageDepot_DrawBackgroundImage() prevent redrawing a NEEDDECODE background image : %s");
#ifdef DRAWATONCE_EXPERIMENTAL_FIX
		SLIM_DP(("Checking the inclusions flag check background : %d>[%s],  fState is [%d] was deleted : %d", slimGetTickCountPeer(), TURLString_Lock( image_incl->fBase.fRequestURL ),image_incl->fState,image_incl->fWasAlreadyDeletedByMC));
		TURLString_Unlock( image_incl->fBase.fRequestURL );	
#else 
		SLIM_DP(("Checking the inclusions flag check background : %d>[%s],  fState is [%d] ", slimGetTickCountPeer(), TURLString_Lock( image_incl->fBase.fRequestURL ),image_incl->fState));
		TURLString_Unlock( image_incl->fBase.fRequestURL );	
#endif /*DRAWATONCE_EXPERIMENTAL_FIX*/
		TPageDepot_Browser(self)->fBrowserFlag |= SLIM_BROWSER_REQUEST_ONEMORE_PROGRESS;
		goto escape1;
	}
#endif /*STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP*/
	
#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
	if ( !(image_incl->fFlag & SLIM_IMAGEINC_SIZEAVAIL)
		 || (image_incl->fFlag & SLIM_IMAGEINC_WAITDECODE)
		 || (image_incl->fFlag & SLIM_IMAGEINC_WAITREQUEST) )
#else
	if (!(image_incl->fFlag & SLIM_IMAGEINC_SIZEAVAIL))
#endif
		goto escape1;
	if (i_image->fFrames == 0)
		goto escape1;
	pixmap = TWWWImage_LockPixelMap(image, i_image->fCurFrame);
	if (!(pixmap->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_DECODED))
		goto escape2;
#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
	pixel_array = TWWWPixelMap_LockPixel(pixmap, &pixel_mask, slim_nil);
	if (!pixel_array) {
		PRINT_IMAGE_URL(image_incl, "[LP_DEBUG] TPageDepot_DrawBackgroundImage() trying to redraw a DELETED background image : %s");
		TWWWPixelMap_UnlockPixel(pixmap);
		goto escape2;
	}
	TWWWPixelMap_UnlockPixel(pixmap);
#endif
	repeat_x = (in_style->fBackgroundRepeat == SLIM_STYLE_ENUM_REPEAT ||
		in_style->fBackgroundRepeat == SLIM_STYLE_ENUM_REPEAT_X);
	repeat_y = (in_style->fBackgroundRepeat == SLIM_STYLE_ENUM_REPEAT ||
		in_style->fBackgroundRepeat == SLIM_STYLE_ENUM_REPEAT_Y);
	
	w = image_incl->fLogicalWidth; h = image_incl->fLogicalHeight;
	TPageDepot_AdjustBackgroundImageSize(self, &w, &h);
	if (in_style->fBackgroundPositionUnit[SLIM_STYLE_X] == SLIM_STYLE_UNIT_PX) {
		pos_x += in_style->fBackgroundPosition[SLIM_STYLE_X];
	} else {
		SLIM_ASSERT(in_style->fBackgroundPositionUnit[SLIM_STYLE_X] == SLIM_STYLE_UNIT_PERCENT);
		pos_x += slim_www_adjust_coord2(in_style->fBackgroundPosition[SLIM_STYLE_X],
			base_w - w, 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
	}
	if (in_style->fBackgroundPositionUnit[SLIM_STYLE_Y] == SLIM_STYLE_UNIT_PX) {
		pos_y += in_style->fBackgroundPosition[SLIM_STYLE_Y];
	} else {
		SLIM_ASSERT(in_style->fBackgroundPositionUnit[SLIM_STYLE_Y] == SLIM_STYLE_UNIT_PERCENT);
		pos_y += slim_www_adjust_coord2(in_style->fBackgroundPosition[SLIM_STYLE_Y],
			base_h - h, 100 * SLIM_DECIMAL_FIXED_POINT_DENOM(1));
	}
	if (page_image->fImage) {
		if (TPageDepot_BrowserPref(self)->fKeepResizedImage) {
			w_tile = i_image->fWidth / w;
			h_tile = i_image->fHeight / h;
		} else {
			w_tile = i_image->fWidth / TWWWImage_Width(image_incl->fImage);
			h_tile = i_image->fHeight / TWWWImage_Height(image_incl->fImage);
		}
	} else {
		w_tile = h_tile = 1;
	}

	cache_image_width = i_image->fWidth;
	cache_image_height = i_image->fHeight;
	make_cache = slim_false;
	if ((repeat_x && cache_image_width <= 16)) {
		make_cache = slim_true;
		cache_image_width = 32;
	}
	if ((repeat_y && i_image->fHeight <= 16)) {
		make_cache = slim_true;
		cache_image_height = 32;
	}
#ifdef SLIM_CONFIG_DRAWBACKGROUND_TILECACHELIMIT
	if (make_cache && (cache_image_width * cache_image_height) >= SLIM_CONFIG_DRAWBACKGROUND_TILECACHELIMIT) {
		make_cache = slim_false;
	}
#endif
	if (make_cache) {
		new_image = TWWWImage_NewTiledImage(image, cache_image_width, cache_image_height);
		if (new_image){
			new_pixmap = TWWWImage_LockPixelMap(new_image, 0);
			TPageDepot_DrawBackgroundImageX(self, i_image->fClass, in_awsdc, new_pixmap,
				w * (TWWWImage_Width(new_image)  / i_image->fWidth),
				h * (TWWWImage_Height(new_image) / i_image->fHeight),
				in_r, pos_x, pos_y, repeat_x, repeat_y, slim_false);
			TWWWImage_UnlockPixelMap(new_image, 0);
			if ((page_image->fImage == slim_nil) && (i_image->fFrames <= 1) && (pixmap->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_OPTIMIZED))
				page_image->fImage = new_image;
			else
				TWWWImage_Delete(new_image);
		}
	}else{
		TPageDepot_DrawBackgroundImageX(self, i_image->fClass, in_awsdc, pixmap,
			w * w_tile, h * h_tile, in_r, pos_x, pos_y, repeat_x, repeat_y, !(pixmap->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_OPTIMIZED));
	}
escape2:
	TWWWImage_UnlockPixelMap(image, i_image->fCurFrame);
escape1:
	TWWWImage_Unlock(image);
escape:
	TPageDepot_UnlockItem(self, page_image_pix);
	TPageDepot_UnlockItem(self, image_incl_pix);

	TBrowser_SetMemoryCrisisType(TPageDepot_Browser(self), crisis_type);
#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
	/* PRINT_IMAGE_URL(image_incl, "[LP_DEBUG] TPageDepot_DrawBackgroundImage() UNprotecting image: %s");*/
	image_incl->fFlag &= ~SLIM_IMAGEINC_DRAWING_BG;
#endif
	return;
}

void
TPageDepot_PermitImageDisplay(TPageDepot *self, slim_pix in_page_image_pix)
{
	slim_pix image_incl_pix;
	TPageInclusion_Image *image_incl;

	if (in_page_image_pix == slim_pix_nil)
		return;
	image_incl_pix = TPageDepot_ParentItem(self, in_page_image_pix);
	image_incl = TPageDepot_LocateItem(self, image_incl_pix);
	if (!(image_incl->fFlag & SLIM_IMAGEINC_DISPLAYPERMITTED)){
		image_incl->fFlag |= SLIM_IMAGEINC_DISPLAYPERMITTED;
		image_incl->fNextFrameExpire = slimGetTickCount();
	}
	TPageDepot_UnlocateItem(self, image_incl_pix);
}

void
TPageDepot_AutoLoadImage(TPageDepot *self, slim_pix in_page_image_pix)
{
	TPageImage *page_image;
	slim_bool disable;

	if (in_page_image_pix == slim_pix_nil)
		return;
	self->fFlag |= SLIM_DEPOT_PANEHAS_IMAGE;
	if (TBrowserWindow_AutoLoadImageBound(self->fPane->fBrowserWindow) < 0)
		return;
	page_image = TPageDepot_LocateItem(self, in_page_image_pix);
	switch (page_image->fPageImageType) {
	case SLIM_PAGEIMAGE_BACKGROUND:
		disable = !TBrowserPane_DisplayBackgroundImage(self->fPane);
		break;
	case SLIM_PAGEIMAGE_LISTITEM:
		disable = !TBrowserPane_DisplayMarkerImage(self->fPane);
		break;
	default:
		disable = !TBrowserPane_DisplayImage(self->fPane);
		break;
	}
	TPageDepot_UnlocateItem(self, in_page_image_pix);
	if (disable)
		return;
	TPageDepot_LoadImageX(self, in_page_image_pix, slim_false);
}

void
TPageDepot_StartImageDecode(TPageDepot *self, slim_pix in_page_image_pix)
{
	slim_pix image_incl_pix;
	TPageInclusion_Image *image_incl;

	if (in_page_image_pix == slim_pix_nil)
		return;
	if (TBrowserWindow_DeleteImageBound(TPageDepot_BrowserWindow(self)) == SLIM_INT_MIN)
		return;
	image_incl_pix = TPageDepot_ParentItem(self, in_page_image_pix);
	image_incl = TPageDepot_LocateItem(self, image_incl_pix);
	if (image_incl->fFlag & SLIM_IMAGEINC_WAITDECODE){
		image_incl->fFlag &= ~SLIM_IMAGEINC_WAITDECODE;
	}
	TPageDepot_UnlocateItem(self, image_incl_pix);
}

slim_int
TPageDepot_StartAllImageDecode(TPageDepot *self)
{
	slim_pix incl_pix;
	TPageInclusion_Image *incl;
	slim_int num;

	num = 0;
	self->fFlag |= SLIM_DEPOT_ENABLE_START_DECODE_IMAGE;
	incl_pix = TPageDepot_FirstChild(self, self->fPageInclusionList);
	while (incl_pix) {
		if (SLIM_PAGEINCL_TYPE_IMAGE == TPageDepot_GetInclusionType(self, incl_pix)) {
			incl = TPageDepot_LocateItem(self, incl_pix);
			if (incl->fFlag & SLIM_IMAGEINC_WAITDECODE) {
				incl->fFlag &= ~SLIM_IMAGEINC_WAITDECODE;
				num++;
			}
			TPageDepot_UnlocateItem(self, incl_pix);
		}
		incl_pix = TPageDepot_NextItem(self, incl_pix);
	}
	return num;
}

slim_bool
TPageDepot_IsValidImage(TPageDepot *self, slim_pix in_incl_pix)
{
	TPageInclusion *incl;
	TPageInclusion_Image *image_incl;
	slim_bool ok = slim_false;
	if(!in_incl_pix)
		return slim_false;
	incl = TPageDepot_LockItem(self, in_incl_pix);
	switch (incl->fInclusionType) {
	case SLIM_PAGEINCL_TYPE_IMAGE:
		image_incl = (TPageInclusion_Image *)incl;
		if (image_incl->fFlag & SLIM_IMAGEINC_FORBID_PIRACY) {
			/* treat as a invalid image */
			ok = slim_false;
		} else if (self->fClass->fIsValidImage) {
			ok = self->fClass->fIsValidImage(image_incl);
		} else if (incl->fContent) {
			ok = (image_incl->fFlag & SLIM_IMAGEINC_VALID_IMAGE) ||
				  (TContent_IsComplete(incl->fContent) &&
				   !(image_incl->fFlag & SLIM_IMAGEINC_NOTIMAGE));
		}
		break;
	case SLIM_PAGEINCL_TYPE_NSP_STREAM:
		if (self->fClass->fIsValidPluginImage)
			ok = self->fClass->fIsValidPluginImage((TPageInclusion_NPStream *)incl);
		break;
	default:
		break;
	}
	TPageDepot_UnlockItem(self, in_incl_pix);
	return ok;
}

static void
TPageDepot_RewindImageInclusionState(TPageDepot *self, slim_pix in_image_incl_pix, TPageInclusion_Image *in_image_incl)
{
#if defined STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
	PRINT_IMAGE_URL(in_image_incl, "[LP_DEBUG] TPageDepot_RewindImageInclusionState() : %s");
#endif
	if (TBrowserPane_DeleteImageContent(self->fPane)) {
		/* delete content */
#if defined STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
	SLIM_DP(( "[LP_DEBUG] TPageDepot_RewindImageInclusionState() deleting content."));
#endif
		in_image_incl->fFlag &= ~SLIM_IMAGEINC_NOTIMAGE;
		in_image_incl->fFlag &= ~(SLIM_IMAGEINC_ONLOAD_POSTED | SLIM_IMAGEINC_ONLOAD_FIRED);
		in_image_incl->fFlag &= ~(SLIM_IMAGEINC_ONERROR_POSTED | SLIM_IMAGEINC_ONERROR_FIRED);
		in_image_incl->fFlag |= SLIM_IMAGEINC_RECALCSIZE;
		TPageDepot_TidyInclusionContent(self, in_image_incl_pix, &in_image_incl->fBase);
	}

	/* delete pixmap (keep width, height, etc.) */
	if (in_image_incl->fImage != slim_nil) {
		TPageDepot_ResetImageInclusionX(self, in_image_incl_pix, slim_true);
	}
	/* wait to decode until somebody requests again */
	in_image_incl->fFlag |= SLIM_IMAGEINC_WAITREQUEST;
	if (SLIM_PREF_WAITDECODEIMAGE_DISABLED == TBrowserWindow_WaitDecodeImage(TPageDepot_BrowserWindow(self)))
		in_image_incl->fFlag &= ~SLIM_IMAGEINC_WAITDECODE;
	else
		in_image_incl->fFlag |= SLIM_IMAGEINC_WAITDECODE;
	in_image_incl->fState = SLIM_IMAGEINC_NEEDCONTENTTYPE;
}


#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP

/**
@brief This function returns the visibility state of the given image page inclusion
@param self					a pointer to the current depot
@param in_page_image_pix	the slim_pix of the page inclusion of the image to be tested
@return	Returns true if the given page inclusion is visible on the screen and false otherwise
@note one image inclusion can have more page inclusions
*/
static slim_bool
TPageDepot_PageImageVisibility(TPageDepot *self, slim_pix in_page_image_pix)
{
	TPageImage *page_image;
	slim_pix element_pix, image_box_pix;
	slim_int page_image_type, bind_type, visibility;
	TEditorItem *editor_box;
	TEditorItem_Image *editor_image;
	TEditorItem_Marker *editor_marker;
	TPageEditor *editor = TPageDepot_PageEditor(self);
	TEditorStyle_BlockDisplayEx *block_disp_style_ex;
	TEditorStyle_InlineDisplayEx *inline_disp_style_ex;
	TEditorStyle_TCellDisplayEx *tcell_disp_style_ex;
 
	page_image = TPageDepot_LocateItem(self, in_page_image_pix);
	element_pix = page_image->fImageElement;
	page_image_type = page_image->fPageImageType;
	TPageDepot_UnlocateItem(self, in_page_image_pix);
	if (element_pix == slim_pix_nil) {
		/* Suppose image is in layout processing currently so consider it visible */
		return slim_true;
	}
	image_box_pix = TPageDepot_PageImageBoxPix(self, in_page_image_pix);
	if (!image_box_pix) {
		/* Suppose image is in layout processing currently so consider it visible */
		return slim_true;
	}
	editor_box = TPageEditor_LocateItem(editor, image_box_pix);
	switch (page_image_type) {
	case SLIM_PAGEIMAGE_NORMAL:
		editor_image = &editor_box->uImage;
		inline_disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(editor, editor_image->fInline);
		visibility = inline_disp_style_ex->fVisibility;
		TPageEditor_UnlocateInlineDisplayStyleEx(editor, editor_image->fInline);
		if (visibility != SLIM_STYLE_ENUM_VISIBLE) {
			TPageEditor_UnlocateItem(editor, image_box_pix);
			return slim_false;
		}
		break;
	case SLIM_PAGEIMAGE_LISTITEM:
		editor_marker = &editor_box->uMarker;
		inline_disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(editor, editor_marker->fInline);
		visibility = inline_disp_style_ex->fVisibility;
		TPageEditor_UnlocateInlineDisplayStyleEx(editor, editor_marker->fInline);
		if (visibility != SLIM_STYLE_ENUM_VISIBLE) {
			TPageEditor_UnlocateItem(editor, image_box_pix);
			return slim_false;
		}
		break;
	case SLIM_PAGEIMAGE_BACKGROUND:
		bind_type = TPageEditor_ElementBindType(editor, element_pix);
		switch (bind_type) {
		case SLIM_EDITOR_BIND_ROOT:
			TPageEditor_UnlocateItem(editor, image_box_pix);
			block_disp_style_ex = TPageEditor_LocateBlockDisplayStyleEx(editor, image_box_pix);
			visibility = block_disp_style_ex->fVisibility;
			TPageEditor_UnlocateBlockDisplayStyleEx(editor, image_box_pix);
			if (visibility != SLIM_STYLE_ENUM_VISIBLE)
				return slim_false;
			break;
		case SLIM_EDITOR_BIND_INLINE:
			inline_disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(editor, image_box_pix);
			visibility = inline_disp_style_ex->fVisibility;
			TPageEditor_UnlocateInlineDisplayStyleEx(editor, image_box_pix);
			if (visibility != SLIM_STYLE_ENUM_VISIBLE) {
				TPageEditor_UnlocateItem(editor, image_box_pix);
				return slim_false;
			}
			break;
		case SLIM_EDITOR_BIND_TCELL:
			tcell_disp_style_ex = TPageEditor_LocateTCellDisplayStyleEx(editor, image_box_pix);
			visibility = tcell_disp_style_ex->fVisibility;
			TPageEditor_UnlocateTCellDisplayStyleEx(editor, image_box_pix);
			if (visibility != SLIM_STYLE_ENUM_VISIBLE) {
				TPageEditor_UnlocateItem(editor, image_box_pix);
				return slim_false;
			}
			break;
		case SLIM_EDITOR_BIND_TCAPTION:
			if (editor_box->uTCaption.fDisplayStyle.fVisibility != SLIM_STYLE_ENUM_VISIBLE) {
				TPageEditor_UnlocateItem(editor, image_box_pix);
				return slim_false;
			}
			break;
		case SLIM_EDITOR_BIND_TABLE:
		case SLIM_EDITOR_BIND_INLINETABLE:
		case SLIM_EDITOR_BIND_FLOATTABLE:
		case SLIM_EDITOR_BIND_ABSOLUTETABLE:
			if (editor_box->uTable.fDisplayStyle.fVisibility != SLIM_STYLE_ENUM_VISIBLE) {
				TPageEditor_UnlocateItem(editor, image_box_pix);
				return slim_false;
			}
			break;
		case SLIM_EDITOR_BIND_IMAGE:
		case SLIM_EDITOR_BIND_CANVAS:
		case SLIM_EDITOR_BIND_IFRAME:
		case SLIM_EDITOR_BIND_EMBED:
		case SLIM_EDITOR_BIND_INPUT:
		case SLIM_EDITOR_BIND_IMAGEINPUT:
			inline_disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(editor, editor_box->uReplaced.fInline);
			visibility = inline_disp_style_ex->fVisibility;
			TPageEditor_UnlocateInlineDisplayStyleEx(editor, editor_box->uReplaced.fInline);
			if (visibility != SLIM_STYLE_ENUM_VISIBLE) {
				TPageEditor_UnlocateItem(editor, image_box_pix);
				return slim_false;
			}
			break;
		case SLIM_EDITOR_BIND_BLOCKIMAGE:
		case SLIM_EDITOR_BIND_FLOATIMAGE:
		case SLIM_EDITOR_BIND_ABSOLUTEIMAGE:
		case SLIM_EDITOR_BIND_BLOCKCANVAS:
		case SLIM_EDITOR_BIND_FLOATCANVAS:
		case SLIM_EDITOR_BIND_ABSOLUTECANVAS:
		case SLIM_EDITOR_BIND_BLOCKIFRAME:
		case SLIM_EDITOR_BIND_FLOATIFRAME:
		case SLIM_EDITOR_BIND_ABSOLUTEIFRAME:
		case SLIM_EDITOR_BIND_BLOCKEMBED:
		case SLIM_EDITOR_BIND_FLOATEMBED:
		case SLIM_EDITOR_BIND_ABSOLUTEEMBED:
		case SLIM_EDITOR_BIND_BLOCKINPUT:
		case SLIM_EDITOR_BIND_FLOATINPUT:
		case SLIM_EDITOR_BIND_ABSOLUTEINPUT:
		case SLIM_EDITOR_BIND_BLOCKIMAGEINPUT:
		case SLIM_EDITOR_BIND_FLOATIMAGEINPUT:
		case SLIM_EDITOR_BIND_ABSOLUTEIMAGEINPUT:
			inline_disp_style_ex = TPageEditor_LocateInlineDisplayStyleEx(editor, editor_box->uReplaced.fInline);
			visibility = inline_disp_style_ex->fVisibility;
			TPageEditor_UnlocateInlineDisplayStyleEx(editor, editor_box->uReplaced.fInline);
			if (visibility != SLIM_STYLE_ENUM_VISIBLE) {
				TPageEditor_UnlocateItem(editor, image_box_pix);
				return slim_false;
			}
			break;
		default:
			SLIM_ASSERT(editor_box->uObject.fType->fID == SLIM_EDITOR_TYPEID_BLOCK);
			block_disp_style_ex = TPageEditor_LocateBlockDisplayStyleEx(editor, image_box_pix);
			visibility = block_disp_style_ex->fVisibility;
			TPageEditor_UnlocateBlockDisplayStyleEx(editor, image_box_pix);
			if (visibility != SLIM_STYLE_ENUM_VISIBLE) {
				TPageEditor_UnlocateItem(editor, image_box_pix);
				return slim_false;
			}
			break;
		}
		break;
	}
	TPageEditor_UnlocateItem(editor, image_box_pix);
	return slim_true;
}

/**
@brief This function returns the visibility state of the given image inclusion
@param self		a pointer to the current depot
@param in_pix	the slim_pix of the inclusion of the image to be tested
@return	Returns true if the given image is visible on the screen and false otherwise
*/
static slim_bool
TPageDepot_IsImgInclVisible(TPageDepot *self, slim_pix in_pix)
{
	TRect view_r;
	TPageLayout *layout;
	slim_bool displayed;
	slim_pix pix;
	TPageEditor *editor;

	editor = TPageDepot_PageEditor(self);

	layout = TPageDepot_PageEditor(self)->fPageLayout;
	TRect_SetXYWH(&view_r, 0, 0, TPageLayout_ViewPortWidth(layout), TPageLayout_ViewPortHeight(layout));

	displayed = slim_false;
	pix = TPageDepot_FirstChild(self, in_pix);
	while(pix) {
		if(pix == editor->fPageLayout->fCanvasStyle.fBackgroundImage) {
			displayed = slim_true;
			break;
		}
		if(TPageDepot_PageImageVisibility(self, pix)) {
			displayed = slim_true;
			break;
		}
		pix = TPageDepot_NextItem(self, pix);
	}
	return displayed;
}

/**
@brief Iterator function that fills in the fVisible field for the given image inclusion
@param in_pix		the slim_pix of the inclusion of the image to be tested
@param in_inclusion	the page inclusion of the image inclusion to be tested
@param in_arg		fill in with a pointer to the current TPageDepot
@return always SLIM_FOREACH_E_CONTINUE as requested by the caller
@note this function is supposed to be called by TPageDepot_InclusionList_Foreach()
*/
static slim_int 
TPageDepot_CheckImageVisibility( slim_pix in_pix, TPageInclusion *in_inclusion, slim_opaque in_arg)
{
	TPageInclusion_Image *inc_img = (TPageInclusion_Image *)in_inclusion;

	switch (inc_img->fBase.fInclusionType) {
		case SLIM_PAGEINCL_TYPE_IMAGE:
			if (inc_img->fBase.fContent
				&& TContent_CheckDone(inc_img->fBase.fContent)
				&& (TContent_CurrentLength(inc_img->fBase.fContent) > 0)
				&& (0 == (inc_img->fFlag & SLIM_IMAGEINC_SWAPPED_OUT))
				&& (inc_img->fState != SLIM_IMAGEINC_PROGRESS) 	) 
			{
					inc_img->fVisible = TPageDepot_IsImgInclVisible((TPageDepot*)in_arg, in_pix);
			}
			break;
	}
	return SLIM_FOREACH_E_CONTINUE;
}

/**
@brief Parses all the image inclusions in the given depot and fills in their fVisible field with the appropriate value
*/
static void 
TPageDepot_MaintainVisibleImages(TPageDepot *self)
{
	TPageDepot_InclusionList_Foreach(
		self, 
		slim_pix_nil, 
		TPageDepot_CheckImageVisibility, 
		(slim_opaque)self);
}


/**
@brief	Deletes all swapped images in the given depot, that were not used in the last in_time seconds.
@param	self			the depot including the images to be deleted
@param	in_time			number of seconds while the images were not used
@param	in_check_need	if slim_true the delete operation stops when enough memory was cleaned up
@return	the number of deleted pixmaps
@note	in_time can be <=0 and than all the swapped images are deleted regardless of their last access time
*/
slim_int
TPageDepot_DeleteSwappedImages(TPageDepot *self,  slim_int in_time, slim_bool in_check_need)
{
	TPageInclusion_Image *image_incl;
	TPageImage *page_image;
	slim_int bound, page_image_num, removed_page_image_num;
	slim_pix image_incl_pix, page_image_pix;
	slim_pix next_image_incl_pix, next_page_image_pix;
	slim_bool delete_dispensable_image, remove_image_incl, remove_page_image;
	slim_int last_access_time;
	slim_int pixmaps_no = 0;

	self->fFlag &= ~SLIM_DEPOT_HAS_SWAPPED_OUT_IMG;
	SLIM_ASSERT(self->fPageInclusionList != slim_pix_nil);

	/*compute the last accepted access time*/
	last_access_time = slimGetTickCount() - ((in_time > 0) ? in_time*1000 : 0);

	bound = TBrowserWindow_DeleteImageBound(TPageDepot_BrowserWindow(self));
	delete_dispensable_image = (bound == SLIM_INT_MIN || bound >= 0);

	image_incl_pix = TPageDepot_FirstChild(self, self->fPageInclusionList);
	while ( image_incl_pix && 
			( (0 < slimMemoryAltNeededMemory()) || !in_check_need) ) {

		remove_image_incl = slim_false;
		next_image_incl_pix = TPageDepot_NextItem(self, image_incl_pix);
		image_incl = TPageDepot_LockItem(self, image_incl_pix);

	
		if (		 image_incl->fBase.fInclusionType == SLIM_PAGEINCL_TYPE_IMAGE
				&&	(image_incl->fFlag & SLIM_IMAGEINC_SWAPPED_OUT) 
				&& 	(image_incl->fState != SLIM_IMAGEINC_PROGRESS) ) {
/*TODO: Here might be needed a test like in_incl->fState != SLIM_IMAGEINC_DORMANT or NEEDCONTENTYPE, etc*/
			PRINT_IMAGE_URL(image_incl, "[LP_DEBUG] TPageDepot_DeleteSwappedImages() CHECKING %s ");
			/* test the last access time */
			if (last_access_time >= image_incl->fLastDrawTimeStamp) 
			{
			image_incl->fFlag &= ~SLIM_IMAGEINC_SWAPPED_OUT;
			page_image_num = removed_page_image_num = 0;
			page_image_pix = TPageDepot_FirstChild(self, image_incl_pix);
			while (page_image_pix) {
				page_image_num++;
				page_image = TPageDepot_LocateItem(self, page_image_pix);
				if (page_image->fPageImageFlag & SLIM_PAGEIMAGE_SWAPPED_OUT) {
					remove_page_image = slim_true;
					removed_page_image_num++;
				} else {
					remove_page_image = slim_false;
				}
				TPageDepot_UnlocateItem(self, page_image_pix);
				next_page_image_pix = TPageDepot_NextItem(self, page_image_pix);
				if (remove_page_image)  {
					TPageDepot_DeletePageImage(self, page_image_pix);
				}
				page_image_pix = next_page_image_pix;
			}

			if (page_image_num >= 0 && page_image_num == removed_page_image_num) 
			{
				/* nobody uses this inclusion */
				SLIM_ASSERT(TPageDepot_FirstChild(self, image_incl_pix) == slim_pix_nil);
				if (image_incl->fBase.fContent == slim_nil) {
					/* delete this inclusion */
						SLIM_DP(("[LP_DEBUG] TPageDepot_DeleteSwappedImages() TIDY     inclusion     - current mem: %8d ", slimMemoryAltTotalAllocatedMemory()));
					remove_image_incl = TPageDepot_TidyImageInclusion(self,
						image_incl_pix, image_incl, SLIM_DEPOT_RENOVATE);
					if (remove_image_incl) {
						TPageDepot_TidyInclusion(self, image_incl_pix, &image_incl->fBase);

						/* count the deleted pixmaps */
						pixmaps_no++;
					} else {
						SLIM_ASSERT(slim_false);
					}
				} else {
					/* delete pixmap (keep content, width, height, etc.) */		
					if (image_incl->fImage != slim_nil) {
						TPageDepot_ResetImageInclusionX(self, image_incl_pix, slim_true);
						SLIM_DP(("[LP_DEBUG] TPageDepot_DeleteSwappedImages() RESET    inclusion     - current mem: %8d ", slimMemoryAltTotalAllocatedMemory()));
					} else	{
						SLIM_DP(("[LP_DEBUG] TPageDepot_DeleteSwappedImages() RESET 0  inclusion     - current mem: %8d ", slimMemoryAltTotalAllocatedMemory()));
					}

					/* wait to decode until somebody requests again */
					image_incl->fFlag |= SLIM_IMAGEINC_WAITREQUEST;
					if (SLIM_PREF_WAITDECODEIMAGE_DISABLED == TBrowserWindow_WaitDecodeImage(TPageDepot_BrowserWindow(self)))
						image_incl->fFlag &= ~SLIM_IMAGEINC_WAITDECODE;
					else
						image_incl->fFlag |= SLIM_IMAGEINC_WAITDECODE;
					SLIM_ASSERT(image_incl->fState != SLIM_IMAGEINC_NEEDOPEN);
					image_incl->fState = SLIM_IMAGEINC_NEEDCONTENTTYPE;

					/* count the deleted pixmaps */
					pixmaps_no++;
				}
			} else if (delete_dispensable_image) {
				TBrowserPane_DeleteDispensableImage(self->fPane, image_incl_pix, slim_false);
			} else {
					SLIM_DP(("[LP_DEBUG] TPageDepot_DeleteSwappedImages() USED     inclusion     - current mem: %8d ", slimMemoryAltTotalAllocatedMemory()));
				}
			} else {
				PRINT_IMAGE_URL(image_incl, "[LP_DEBUG] TPageDepot_DeleteSwappedImages() CHECKING %s ");
				SLIM_DP(("[LP_DEBUG] TPageDepot_DeleteSwappedImages() TOO YOUNG TO DIE inclusion %d %d   - current mem: %8d ", last_access_time, image_incl->fLastDrawTimeStamp, slimMemoryAltTotalAllocatedMemory() ));
			}
			SLIM_DP(("[LP_DEBUG] TPageDepot_DeleteSwappedImages() DONE     image release - current mem: %8d ", slimMemoryAltTotalAllocatedMemory()));
		}
		TPageDepot_UnlockItem(self, image_incl_pix);
		if (remove_image_incl)
			TPageDepot_RemoveItem(self, image_incl_pix);
		image_incl_pix = next_image_incl_pix;
	}

	if ( image_incl_pix && 
			(0 >= slimMemoryAltNeededMemory()) ) {
		SLIM_DP(("[LP_DEBUG] TPageDepot_DeleteSwappedImages() STOP enough mem released: current mem: %8d ", slimMemoryAltTotalAllocatedMemory()));
	}

	return pixmaps_no;
}


/**
@brief	Deletes all hidden images in the given depot, that were not used in the last in_time seconds.
@param	self	the depot including the images to be deleted
@param	in_time	number of seconds while the images were not used
@param	in_check_need	if slim_true the delete operation stops when enough memory was cleaned up
@return	the number of deleted pixmaps
@note	in_time can be <=0 and than all the hidden images are deleted regardless of their last access time
*/
slim_int
TPageDepot_DeleteInvisibleImages(TPageDepot *self, slim_int in_time, slim_bool in_check_need)
{
	TPageInclusion_Image *image_incl;
	slim_pix image_incl_pix;
	slim_pix next_image_incl_pix;
	slim_int last_access_time;
	slim_int pixmaps_no = 0;
#ifdef MEMORY_CRISIS_STB_PATCHES
#ifdef ASE_SLIM_CONFIG_USE_MEMORY_CRISIS_HANDLE
	slim_int memorysize = 0;
	memorysize = slimMemoryAltTotalAllocatedMemory();
#endif
#endif

	SLIM_ASSERT(self->fPageInclusionList != slim_pix_nil);

	/*update the list with the invisible images*/
	TPageDepot_MaintainVisibleImages(self);
	
	/*compute the last accepted access time*/
	last_access_time = slimGetTickCount() - ((in_time > 0) ? in_time*1000 : 0);
	
	SLIM_DP(("TPageDepot_DeleteInvisibleImages(): LIST OF IMAGES TO BE PROCESSED"));
	TPageDepot_ListAllImageInclusion(self, 2);

	/*parse the list and delete the invisible images*/
	image_incl_pix = TPageDepot_FirstChild(self, self->fPageInclusionList);
	while ( image_incl_pix && 
			( (0 < slimMemoryAltNeededMemory()) || !in_check_need) ) {

		next_image_incl_pix = TPageDepot_NextItem(self, image_incl_pix);
		image_incl = TPageDepot_LockItem(self, image_incl_pix);
	
		if (		 image_incl->fBase.fInclusionType == SLIM_PAGEINCL_TYPE_IMAGE
				&&  (0 == (image_incl->fFlag & SLIM_IMAGEINC_SWAPPED_OUT))
				&& 	(image_incl->fState != SLIM_IMAGEINC_PROGRESS) 
				&& 	(image_incl->fState != SLIM_IMAGEINC_NEEDOPEN)
			) 
		{
			if (slim_false == image_incl->fVisible) 
			{
				/* test the last access time */
				if (last_access_time >= image_incl->fLastDrawTimeStamp) 
				{
					/* delete pixmap (keep content, width, height, etc.) */
					if (image_incl->fImage != slim_nil) 
					{
						if (image_incl->fState == SLIM_IMAGEINC_PROGRESS || image_incl->fState == SLIM_IMAGEINC_DORMANT) 
						{
							PRINT_IMAGE_URL(image_incl, "[LP_DEBUG] TPageDepot_DeleteInvisibleImages() CHECKING %s ");
							TPageDepot_ResetImageInclusionX(self, image_incl_pix, slim_true);
							SLIM_DP(("[LP_DEBUG] TPageDepot_DeleteInvisibleImages() RESET    inclusion     - current mem: %8d ", slimMemoryAltTotalAllocatedMemory()));

							/* count the deleted pixmaps */
							pixmaps_no++;
						}
					} else {
						PRINT_IMAGE_URL(image_incl, "[LP_DEBUG] TPageDepot_DeleteInvisibleImages() CHECKING %s ");
						SLIM_DP(("[LP_DEBUG] TPageDepot_DeleteInvisibleImages() RESET 0  inclusion     - current mem: %8d ", slimMemoryAltTotalAllocatedMemory()));
					}

					/* wait to decode until it becomes visible again */
					image_incl->fFlag |= SLIM_IMAGEINC_SWAPPED_INVISIBLE;
					if (SLIM_PREF_WAITDECODEIMAGE_DISABLED == TBrowserWindow_WaitDecodeImage(TPageDepot_BrowserWindow(self)))
						image_incl->fFlag &= ~SLIM_IMAGEINC_WAITDECODE;
					else
						image_incl->fFlag |= SLIM_IMAGEINC_WAITDECODE;
					SLIM_ASSERT(image_incl->fState != SLIM_IMAGEINC_NEEDOPEN);
					image_incl->fState = SLIM_IMAGEINC_NEEDCONTENTTYPE;

				} else {
					PRINT_IMAGE_URL(image_incl, "[LP_DEBUG] TPageDepot_DeleteInvisibleImages() CHECKING %s ");
					SLIM_DP(("[LP_DEBUG] TPageDepot_DeleteInvisibleImages() TOO YOUNG TO DIE inclusion %d %d   - current mem: %8d ", last_access_time, image_incl->fLastDrawTimeStamp, slimMemoryAltTotalAllocatedMemory() ));
				}
			}
		}
		TPageDepot_UnlockItem(self, image_incl_pix);

		image_incl_pix = next_image_incl_pix;
	}

	if ( image_incl_pix && 
			(0 >= slimMemoryAltNeededMemory()) ) {
		SLIM_DP(("[LP_DEBUG] TPageDepot_DeleteInvisibleImages() STOP enough mem released: current mem: %8d ", slimMemoryAltTotalAllocatedMemory()));
	}
#ifdef MEMORY_CRISIS_STB_PATCHES
	if (gPixmapDeleted)
	{
#ifdef ASE_SLIM_CONFIG_USE_MEMORY_CRISIS_HANDLE
		memorysize = memorysize - slimMemoryAltTotalAllocatedMemory();
		if (memorysize > 0)
		{
			PRINT_IMAGE_URL_MEM_CRISIS(image_incl, "delete invisible image %s ");
#ifdef SLIM_PATCH_ACTIVE_RELEASE_OUTPUT
					SLIM_RP(("Free Memory: %d Byte, Current Memory: %d Byte", memorysize, slimMemoryAltTotalAllocatedMemory()));
#endif /*SLIM_PATCH_ACTIVE_RELEASE_OUTPUT*/
		}
#endif
	}
#endif
	return pixmaps_no;
}

#define IMAGE_INCL_BYTES_PER_PIXEL	4

#define IMAGE_STATE2STR(image_incl) \
((image_incl->fState == SLIM_IMAGEINC_DORMANT) ? SLIM_T("DORMANT") : (				\
  (image_incl->fState == SLIM_IMAGEINC_NEEDOPEN) ? SLIM_T("NEEDOPEN") : (               \
  (image_incl->fState == SLIM_IMAGEINC_NEEDCONTENTTYPE) ? SLIM_T("NEEDCONTENTTYPE") : ( \
  (image_incl->fState == SLIM_IMAGEINC_NEEDSIZE) ? SLIM_T("NEEDSIZE") : (               \
  (image_incl->fState == SLIM_IMAGEINC_NEEDDECODE) ? SLIM_T("NEEDDECODE") : (           \
  (image_incl->fState == SLIM_IMAGEINC_PROGRESS) ? SLIM_T("PROGRESS"): SLIM_T("UNKNOWN")))))))


/**
@brief	lists all image inclusions available in the given page depot
@param	in_disp_content		controls if content size and characteristics are displayed or not
							2 means only the original content size information is displayed
							1 means all the information available about the content is displayed
							0 means no information about the original content will be displayed
*/
void
TPageDepot_ListAllImageInclusion(TPageDepot *self, slim_int in_disp_content)
{
	TPageInclusion_Image *image_incl;
	slim_pix image_incl_pix;
	slim_pix next_image_incl_pix;
	slim_int	mem_total = 0;
	slim_int	content_total = 0;
	SLIM_ASSERT(self->fPageInclusionList != slim_pix_nil);

	image_incl_pix = TPageDepot_FirstChild(self, self->fPageInclusionList);
	while (image_incl_pix) {
		next_image_incl_pix = TPageDepot_NextItem(self, image_incl_pix);
		image_incl = TPageDepot_LockItem(self, image_incl_pix);


		if (image_incl->fBase.fInclusionType == SLIM_PAGEINCL_TYPE_IMAGE) {
			slim_char* s;
			if ( (image_incl->fBase).fRequestURL )
			{
				s = TURLString_Lock((image_incl->fBase).fRequestURL);
				if (image_incl->fImage) {
					iTWWWImage *wimage = TWWWImage_Lock(image_incl->fImage);
					SLIM_DP(("[LP_DEBUG] TPageDepot_ListImageInclusion %s, %dx%dx%d=%dK, flag 0x%x %s %s",
						s, 
						wimage->fWidth, wimage->fHeight, wimage->fFrames,
						wimage->fWidth * wimage->fHeight * wimage->fFrames * IMAGE_INCL_BYTES_PER_PIXEL / 1024, 
						image_incl->fFlag, 
						IMAGE_STATE2STR(image_incl), 
						( (image_incl->fVisible) ? SLIM_T("Vis") : SLIM_T("Hid") )
					));
					mem_total += wimage->fWidth * wimage->fHeight * wimage->fFrames * IMAGE_INCL_BYTES_PER_PIXEL / 1024;
					TWWWImage_Unlock(image_incl->fImage);
				} else {
					SLIM_DP(("[LP_DEBUG] TPageDepot_ListImageInclusion %s, width %d, height %d, flag %x ", s, image_incl->fWidth, image_incl->fHeight, image_incl->fFlag));
				}
				TURLString_Unlock((image_incl->fBase).fRequestURL);	

				if (image_incl->fBase.fContent)
				{
					iTContent *iself;
					TContentSpec spec;
					iTContentSpec *ispec;
					iTContentCoreSpec *core_spec;
					slim_char *s;
					
					iself = TContent_Lock(image_incl->fBase.fContent);
					spec = iself->fContentSpec;
					if (!spec) goto err_no_content;
					ispec = TContentSpec_Lock(spec);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
					if (!ispec) goto err_no_spec;
#endif
					core_spec = TContentCoreSpec_Lock(ispec->fCoreSpec);
					if (!core_spec) goto err_no_core_spec;
			
					switch(in_disp_content) 
					{
					case 2:
						SLIM_DP(("\tContentLength  = %dK CurrentLength  = %dK ContentType    = %d ", core_spec->fContentLength/1024, core_spec->fCurrentLength/1024, core_spec->fContentType));
						break;
					case 1:
						SLIM_DP(("\tRefCount       = %d ", ispec->fRefCount));
						if (ispec->fURL) {
							s = TURLString_Locate(ispec->fURL);
							SLIM_DP(("\tURL            = %s ", s));
							TString_Unlocate(ispec->fURL);
						} else {
							SLIM_DP(("\tURL            = slim_nil "));
						}
						if (ispec->fReferer) {
							s = TURLString_Locate(ispec->fReferer);
							SLIM_DP(("\tReferer        = %s ", s));
							TString_Unlocate(ispec->fReferer);
						} else {
							SLIM_DP(("\tReferer        = slim_nil "));
						}
						if (ispec->fPostData) {
							slim_int err, len;
							slim_vhandle vhdl;
							
							err = TPostData_MakeData(ispec->fPostData, &vhdl, &len);
							if (err == SLIM_E_OK && vhdl) {
								SLIM_DP(("\tPostData       = %.*s ", len, slim_vhandle_lock(vhdl)));
								slim_vhandle_unlock(vhdl);
								slim_vhandle_free(vhdl);
							}
						} else {
							SLIM_DP(("\tPostData       = slim_nil "));
						}

	/*					SLIM_DP(("---- Content Core Spec ---- "));*/
						/*SLIM_DP(("\tFlag           = %d", core_spec->fFlag_));*/
						SLIM_DP(("\tTime           = %d,%d ", core_spec->fTime.day, core_spec->fTime.msec));
						if (core_spec->fHeader) {
							s = TString_Locate(core_spec->fHeader);
							SLIM_DP(("\tHeader         =\n%s ", s));
							TString_Unlocate(core_spec->fHeader);
						} else {
							SLIM_DP(("\tHeader         = slim_nil "));
						}
						if (core_spec->fContent) {
							s = slim_vhandle_locate(core_spec->fContent);
							SLIM_DP(("\tContent        =\n%.180s ", s));
							slim_vhandle_unlocate(core_spec->fContent);
						} else {
							SLIM_DP(("\tContent        = slim_nil "));
						}

						SLIM_DP(("\tContentLength  = %d ", core_spec->fContentLength));
						SLIM_DP(("\tCurrentLength  = %d ", core_spec->fCurrentLength));
						SLIM_DP(("\tContentType    = %d ", core_spec->fContentType));
						SLIM_DP(("\tCertList       = %x ", (slim_int)core_spec->fCertList));
						SLIM_DP(("\tCertListSize   = %d ", core_spec->fCertListSize));
						break;
					default:
						break;
					}
					content_total += core_spec->fCurrentLength / 1024; 
err_no_core_spec:
					TContentCoreSpec_Unlock(ispec->fCoreSpec);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
err_no_spec:
					TContentSpec_Unlock(spec);
#endif
err_no_content:
					TContent_Unlock(image_incl->fBase.fContent);				
				}
			}
			else  
			{
				SLIM_DP(("[LP_DEBUG] TPageDepot_ListImageInclusion IMAGE INCLUSION WITH NO URL !!! "));
			}
		}
		TPageDepot_UnlockItem(self, image_incl_pix);
		image_incl_pix = next_image_incl_pix;
	}
	SLIM_DP(("[LP_DEBUG] TPageDepot_ListImageInclusion TOTAL MEMORY OCCUPIED BY PIXMAPS AND CONTENT cca. %dK + %dK = %dK  ", mem_total, content_total, mem_total+content_total));
}


#ifdef STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP
/**
@brief Resets an image inclusion to the initial state (this includes deleting its pixmap and content)
@note It sets a flag that prevents redownloading this image until it enters the viewport
*/
static void
TPageDepot_RewindImageInclusionState2(TPageDepot *self, slim_pix in_image_incl_pix, TPageInclusion_Image *in_image_incl)
{
#if defined STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
	/* PRINT_IMAGE_URL(in_image_incl, "[LP_DEBUG] TPageDepot_RewindImageInclusionState2() : %s"); */
#endif
	/* if (TBrowserPane_DeleteImageContent(self->fPane))*/ {
		/* delete content */
#if defined STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
	/* SLIM_DP(( "[LP_DEBUG] TPageDepot_RewindImageInclusionState2() deleting content.")); */
#endif
		in_image_incl->fFlag &= ~SLIM_IMAGEINC_NOTIMAGE;
		in_image_incl->fFlag &= ~(SLIM_IMAGEINC_ONLOAD_POSTED | SLIM_IMAGEINC_ONLOAD_FIRED);
		in_image_incl->fFlag &= ~(SLIM_IMAGEINC_ONERROR_POSTED | SLIM_IMAGEINC_ONERROR_FIRED);
		in_image_incl->fFlag |= SLIM_IMAGEINC_RECALCSIZE;
		in_image_incl->fFlag &= ~SLIM_IMAGEINC_DECODEDSIZEAVAIL;
	}

	/* delete pixmap (keep width, height, etc.) */
	if (in_image_incl->fImage != slim_nil) {
		TPageDepot_ResetImageInclusionX(self, in_image_incl_pix, slim_true);
	}

	TPageDepot_TidyInclusionContent(self, in_image_incl_pix, &in_image_incl->fBase);
	
	/* wait to decode until somebody requests again */
	/* in_image_incl->fFlag |= SLIM_IMAGEINC_WAITREQUEST;*/ /* Commented out stop --> no triggering if this flag is activated */
	if (SLIM_PREF_WAITDECODEIMAGE_DISABLED == TBrowserWindow_WaitDecodeImage(TPageDepot_BrowserWindow(self)))
		in_image_incl->fFlag &= ~SLIM_IMAGEINC_WAITDECODE;
	else
		in_image_incl->fFlag |= SLIM_IMAGEINC_WAITDECODE;
	/* Image inclusion will be restarted only if it enters in the view port*/
	in_image_incl->fFlag |= SLIM_IMAGEINC_RESTART_INCLUSION;
	in_image_incl->fState = SLIM_IMAGEINC_NEEDCONTENTTYPE;
}

/**
@brief	Deletes the content and pixmaps for ALL the images in the given depot outside of the given rectangle
@param	self			the depot from which the content of all the images will be rewinded (content+pixmap deleted, inclusion reinitialized)
@param	in_rect			the rectangle outside of which the images will be rewinded
@param	in_check_need	if slim_true the delete operation stops when enough memory was released
@return	the total number of rewinded image inclusions
*/

slim_int
TPageDepot_DeleteAllImageContent(TPageDepot *self, TRect *in_rect, slim_bool in_check_need)
{

	TPageInclusion_Image *image_incl;
	TPageImage *page_image;
	slim_pix image_incl_pix, page_image_pix;
	slim_pix next_image_incl_pix;
	slim_int rewinded_inclusions = 0;
	slim_int page_image_num, outside_page_image_num;
	iTContent *iself;
	
	SLIM_ASSERT(self->fPageInclusionList != slim_pix_nil);

	gInMemCrisisHandling = slim_true;
	/* Find the first image of the page inclusion */
	image_incl_pix = TPageDepot_FirstChild(self, self->fPageInclusionList);

	/* While there are some images, try to delete the contents to match in_check_need amount of memory */
	while (image_incl_pix && 
			( (0 < slimMemoryAltNeededMemory()) || !in_check_need)) 
	{
		next_image_incl_pix = TPageDepot_NextItem(self, image_incl_pix);

		/* Lock on first image of the inclusion list */
		image_incl = TPageDepot_LockItem(self, image_incl_pix);

		/* test if the inclusion item is image type and the image is not in decoding progress neither need to be open */
		if (image_incl->fBase.fInclusionType == SLIM_PAGEINCL_TYPE_IMAGE
				&& 	(image_incl->fState != SLIM_IMAGEINC_PROGRESS) 
				&& 	(image_incl->fState != SLIM_IMAGEINC_NEEDOPEN)	
			) 
		{
/*			PRINT_IMAGE_URL(image_incl, "[LP_DEBUG] TPageDepot_DeleteAllImageContent() CHECKING %s ");*/

			page_image_num = outside_page_image_num = 0;
			page_image_pix = TPageDepot_FirstChild(self, image_incl_pix);
			/* browse all the images */
			while (page_image_pix) 
			{
				page_image_num++;
				page_image = TPageDepot_LocateItem(self, page_image_pix);
				/* Test if this page inclusion is out of the viewport rectangle */
				if(TPageDepot_IsPageImgOutOfRect(self, page_image_pix, page_image, in_rect)){
					outside_page_image_num++;
				}
				TPageDepot_UnlocateItem(self, page_image_pix);
				page_image_pix = TPageDepot_NextItem(self, page_image_pix);
			}

			if (page_image_num >= 0 && page_image_num == outside_page_image_num)  
			{
				if(image_incl->fBase.fContent) 
				{
					iself = TContent_Lock(image_incl->fBase.fContent);

					/* Check if content is finished downloading */
					if( TContent_CheckDone(image_incl->fBase.fContent) &&
						!(TContentSpec_Flag(iself->fContentSpec) & SLIM_CONTENT_FLAG_MUTEX) )
						/* Avoid to delete a content that is currently being deleted */
					{
						/* delete the content and the pixmap of this image */
						TPageDepot_RewindImageInclusionState2(self, image_incl_pix, image_incl);
						rewinded_inclusions++;
/*						SLIM_DP(("[LP_DEBUG] TPageDepot_DeleteAllImageContent() RESET    inclusion     - current mem: %8d ",  slimMemoryAltTotalAllocatedMemory()));*/
					}
				}
			}
		}
		TPageDepot_UnlockItem(self, image_incl_pix);
		image_incl_pix = next_image_incl_pix;
	}

	gInMemCrisisHandling = slim_false;
	return	rewinded_inclusions;
}

/**
@brief	Deletes the content and pixmaps for all the INVISIBLE images in the given depot
@param	self			the depot from which the content of the invisible images will be rewinded (content+pixmap deleted, inclusion reinitialized)
@param	in_check_need	if slim_true the delete operation stops when enough memory was released
@return	the total number of rewinded image inclusions
*/
slim_int
TPageDepot_DeleteInvisibleImageContent(TPageDepot *self, slim_bool in_check_need)
{
	TPageInclusion_Image *image_incl;
	slim_pix image_incl_pix;
	slim_pix next_image_incl_pix;
	slim_int rewinded_inclusions = 0;
	iTContent *iself;

	SLIM_ASSERT(self->fPageInclusionList != slim_pix_nil);

	gInMemCrisisHandling = slim_true;
	
	/* update the list with the invisible images */
	TPageDepot_MaintainVisibleImages(self);

	/* parse the list and delete the invisible images */
	image_incl_pix = TPageDepot_FirstChild(self, self->fPageInclusionList);
	while ( image_incl_pix && 
			( (0 < slimMemoryAltNeededMemory()) || !in_check_need) ) 
	{
		next_image_incl_pix = TPageDepot_NextItem(self, image_incl_pix);
		image_incl = TPageDepot_LockItem(self, image_incl_pix);
	
		if (    image_incl->fBase.fInclusionType == SLIM_PAGEINCL_TYPE_IMAGE
				&&  (0 == (image_incl->fFlag & SLIM_IMAGEINC_SWAPPED_OUT))
				&& 	(image_incl->fState != SLIM_IMAGEINC_PROGRESS) 
				&& 	(image_incl->fState != SLIM_IMAGEINC_NEEDOPEN)
			) 
		{
			if (slim_false == image_incl->fVisible) 
			{
				if(image_incl->fBase.fContent) 
				{
					iself = TContent_Lock(image_incl->fBase.fContent);
					
					/* Check if content is finished downloading */
					if( TContent_CheckDone(image_incl->fBase.fContent) &&
						!(TContentSpec_Flag(iself->fContentSpec) & SLIM_CONTENT_FLAG_MUTEX) )
						/* Avoid to delete a content that is currently being deleted */
					{
						/* delete the content and the pixmap of this image */
						TPageDepot_RewindImageInclusionState2(self, image_incl_pix, image_incl);
						rewinded_inclusions++;
/*						SLIM_DP(("[LP_DEBUG] TPageDepot_DeleteInvisibleImageContent() RESET    inclusion     - current mem: %8d ",  slimMemoryAltTotalAllocatedMemory()));*/
					}
				}
			}
		}
		TPageDepot_UnlockItem(self, image_incl_pix);

		image_incl_pix = next_image_incl_pix;
	}
	gInMemCrisisHandling = slim_false;
	return rewinded_inclusions;
}

/**
@brief	Deletes the content and pixmaps for the UNUSED(swapped) images in the given depot
@param	self	the depot from which the content of the unused images will be rewinded (content+pixmap deleted, inclusion reinitialized)
@param	in_check_need	if slim_true the delete operation stops when enough memory was released
@return	the total number of rewinded image inclusions
*/
slim_int
TPageDepot_DeleteUswImageContent(TPageDepot *self, slim_bool in_check_need)
{
	TPageInclusion_Image *image_incl;
	TPageImage *page_image;
	slim_int bound, page_image_num, removed_page_image_num;
	slim_pix image_incl_pix, page_image_pix;
	slim_pix next_image_incl_pix, next_page_image_pix;
	slim_bool delete_dispensable_image, remove_image_incl, remove_page_image;
	slim_int cleaned_incl = 0;
	iTContent *iself;
	
	SLIM_ASSERT(self->fPageInclusionList != slim_pix_nil);

	gInMemCrisisHandling = slim_true;

	bound = TBrowserWindow_DeleteImageBound(TPageDepot_BrowserWindow(self));
	delete_dispensable_image = (bound == SLIM_INT_MIN || bound >= 0);

	/* parse the list and delete the invisible images */
	image_incl_pix = TPageDepot_FirstChild(self, self->fPageInclusionList);
	while ( image_incl_pix && 
			( (0 < slimMemoryAltNeededMemory()) || !in_check_need) ) 
	{
		remove_image_incl = slim_false;
		next_image_incl_pix = TPageDepot_NextItem(self, image_incl_pix);
		image_incl = TPageDepot_LockItem(self, image_incl_pix);
		
		if (image_incl->fBase.fInclusionType == SLIM_PAGEINCL_TYPE_IMAGE
				&& 	(image_incl->fState != SLIM_IMAGEINC_PROGRESS) 
				&& 	(image_incl->fState != SLIM_IMAGEINC_NEEDOPEN)
			) 
		{
			/* PRINT_IMAGE_URL(image_incl, "[LP_DEBUG] TPageDepot_DeleteUswImageContent() CHECKING %s "); */
			/* check all page inclusions of this image */
			page_image_num = removed_page_image_num = 0;
			page_image_pix = TPageDepot_FirstChild(self, image_incl_pix);
			while (page_image_pix) 
			{
				page_image_num++;
				page_image = TPageDepot_LocateItem(self, page_image_pix);
				if (page_image->fPageImageFlag & SLIM_PAGEIMAGE_SWAPPED_OUT) {
					remove_page_image = slim_true;
					removed_page_image_num++;
				} else {
					remove_page_image = slim_false;
				}
				TPageDepot_UnlocateItem(self, page_image_pix);
				next_page_image_pix = TPageDepot_NextItem(self, page_image_pix);
				if (remove_page_image)  {
					TPageDepot_DeletePageImage(self, page_image_pix);
				}
				page_image_pix = next_page_image_pix;
			}
			
			if (page_image_num >= 0 && page_image_num == removed_page_image_num) 
			{
				/* nobody uses this inclusion */
				SLIM_ASSERT(TPageDepot_FirstChild(self, image_incl_pix) == slim_pix_nil);
				
				if(image_incl->fBase.fContent) {
					iself = TContent_Lock(image_incl->fBase.fContent);
					/* Check if content is finished dowloading */
					if(TContent_CheckDone(image_incl->fBase.fContent) &&
					/* Avoid to delete a content that is already being deleted */
					!(TContentSpec_Flag(iself->fContentSpec) & SLIM_CONTENT_FLAG_MUTEX)) {
							/* I use this rewinding function to delete the content as soon as we are out of the viewport */
					TPageDepot_RewindImageInclusionState(self, image_incl_pix, image_incl);
					cleaned_incl++;
							/* SLIM_DP(("[LP_DEBUG] TPageDepot_DeleteUswImageContent() RESET    inclusion     - current mem: %8d ", slimMemoryAltTotalAllocatedMemory())); */
					}
				} else {
					 /* delete this inclusion */
					remove_image_incl = TPageDepot_TidyImageInclusion(self,
						image_incl_pix, image_incl, SLIM_DEPOT_RENOVATE);
					if (remove_image_incl) 
					{
						TPageDepot_TidyInclusion(self, image_incl_pix, &image_incl->fBase);
						cleaned_incl++;
						/* SLIM_DP(("[LP_DEBUG] TPageDepot_DeleteUswImageContent() TIDY    inclusion     - current mem: %8d ", slimMemoryAltTotalAllocatedMemory())); */
					} else {
						SLIM_ASSERT(slim_false);
					}
				}
			} else if (delete_dispensable_image) {
				TBrowserPane_DeleteDispensableImage(self->fPane, image_incl_pix, slim_false);
			} else {
				/* SLIM_DP(("[LP_DEBUG] TPageDepot_DeleteUswImageContent() USED    inclusion     - current mem: %8d ", slimMemoryAltTotalAllocatedMemory())); */
			}
		}
		TPageDepot_UnlockItem(self, image_incl_pix);
		if (remove_image_incl)
			TPageDepot_RemoveItem(self, image_incl_pix);
		image_incl_pix = next_image_incl_pix;
	}

	gInMemCrisisHandling = slim_false;
	return	cleaned_incl;
}

/**
@brief	Restart the image inclusion of images whose content has been deleted.
@param	self	the depot from which the image content will be redownloaded at next progress.
@return	void
*/
void
TPageDepot_RestartImageInclusion(TPageDepot *self)
{
	TPageInclusion_Image *image_incl;
	TPageImage *page_image;
	TRect ViewPort;
	slim_pix image_incl_pix, page_image_pix;
	slim_pix next_image_incl_pix, next_page_image_pix;
	slim_bool restart_image_incl;

	SLIM_ASSERT(self->fPageInclusionList != slim_pix_nil);

	if(!TPageLayout_BoundRectWithMargin(&self->fPane->fPageLayout, 0, &ViewPort))
		return;

	image_incl_pix = TPageDepot_FirstChild(self, self->fPageInclusionList);
#ifdef SLIM_MEM_CRISIS_FAILED_CHECK
/*
	This test will cancel the redownloading of any images if a memory crisis cleanup has failed
*/
	if(TBrowser_HasMemCrisisFailed(self->fPane->fBrowserWindow->fApp))
		return;
#endif /* SLIM_MEM_CRISIS_FAILED_CHECK */
	while (image_incl_pix) {
		next_image_incl_pix = TPageDepot_NextItem(self, image_incl_pix);
		image_incl = TPageDepot_LockItem(self, image_incl_pix);


		if (image_incl->fBase.fInclusionType == SLIM_PAGEINCL_TYPE_IMAGE
			/*&& (image_incl->fState == SLIM_IMAGEINC_NEEDCONTENTTYPE)*/
			&& (image_incl->fFlag & SLIM_IMAGEINC_RESTART_INCLUSION)) {
			page_image_pix = TPageDepot_FirstChild(self, image_incl_pix);
			while (page_image_pix) {
				page_image = TPageDepot_LocateItem(self, page_image_pix);
				if (!TPageDepot_IsPageImgOutOfRect(self, page_image_pix, page_image, &ViewPort)) {
					restart_image_incl = slim_true;
				} else {
					restart_image_incl = slim_false;
				}
				TPageDepot_UnlocateItem(self, page_image_pix);
				next_page_image_pix = TPageDepot_NextItem(self, page_image_pix);
				if (restart_image_incl)  {
					TPageDepot_RestartInclusion(self, page_image_pix, &image_incl->fBase, image_incl->fBase.fOpenFlag);
					image_incl->fFlag &= ~SLIM_IMAGEINC_RESTART_INCLUSION;
				}
				page_image_pix = next_page_image_pix;
			}
		}
		TPageDepot_UnlockItem(self, image_incl_pix);
		image_incl_pix = next_image_incl_pix;
	}
}

#endif /* STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP */
#endif /*STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP*/


void
TPageDepot_MaintainImageInclusion(TPageDepot *self)
{
	TPageInclusion_Image *image_incl;
	TPageImage *page_image;
	slim_int bound, page_image_num, removed_page_image_num;
	slim_pix image_incl_pix, page_image_pix;
	slim_pix next_image_incl_pix, next_page_image_pix;
	slim_bool delete_dispensable_image, remove_image_incl, remove_page_image;

	if (!(self->fFlag & SLIM_DEPOT_HAS_SWAPPED_OUT_IMG))
		return;
	self->fFlag &= ~SLIM_DEPOT_HAS_SWAPPED_OUT_IMG;
	SLIM_ASSERT(self->fPageInclusionList != slim_pix_nil);

	bound = TBrowserWindow_DeleteImageBound(TPageDepot_BrowserWindow(self));
	delete_dispensable_image = (bound == SLIM_INT_MIN || bound >= 0);

	image_incl_pix = TPageDepot_FirstChild(self, self->fPageInclusionList);
	while (image_incl_pix) {
		remove_image_incl = slim_false;
		next_image_incl_pix = TPageDepot_NextItem(self, image_incl_pix);
		image_incl = TPageDepot_LockItem(self, image_incl_pix);
		if (image_incl->fBase.fInclusionType == SLIM_PAGEINCL_TYPE_IMAGE
			&& (image_incl->fFlag & SLIM_IMAGEINC_SWAPPED_OUT)) {
			image_incl->fFlag &= ~SLIM_IMAGEINC_SWAPPED_OUT;
			page_image_num = removed_page_image_num = 0;
			page_image_pix = TPageDepot_FirstChild(self, image_incl_pix);
			while (page_image_pix) {
				page_image_num++;
				page_image = TPageDepot_LocateItem(self, page_image_pix);
				if (page_image->fPageImageFlag & SLIM_PAGEIMAGE_SWAPPED_OUT) {
					remove_page_image = slim_true;
					removed_page_image_num++;
				} else {
					remove_page_image = slim_false;
				}
				TPageDepot_UnlocateItem(self, page_image_pix);
				next_page_image_pix = TPageDepot_NextItem(self, page_image_pix);
				if (remove_page_image)  {
					TPageDepot_DeletePageImage(self, page_image_pix);
				}
				page_image_pix = next_page_image_pix;
			}

#ifndef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
			if (page_image_num > 0 && page_image_num == removed_page_image_num) {
				/* nobody uses this inclusion */
				SLIM_ASSERT(TPageDepot_FirstChild(self, image_incl_pix) == slim_pix_nil);
				if (image_incl->fBase.fContent != slim_nil) {
					TPageDepot_RewindImageInclusionState(self, image_incl_pix, image_incl);
				} else {
					/* delete this inclusion */
					remove_image_incl = TPageDepot_TidyImageInclusion(self,
						image_incl_pix, image_incl, SLIM_DEPOT_RENOVATE);
					if (remove_image_incl) {
						TPageDepot_TidyInclusion(self, image_incl_pix, &image_incl->fBase);
					} else {
						SLIM_ASSERT(slim_false);
					}
				}
			} else if (delete_dispensable_image) {
				TBrowserPane_DeleteDispensableImage(self->fPane, image_incl_pix, slim_false);
			}
#else  /*if defined STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP*/
			/* the memory crisis handler deletes the swapped images */
			if (page_image_num > 0 && page_image_num == removed_page_image_num) {
				/* nobody uses this inclusion */
				/* re-mark it as swapped so the memeory crisis handler will delete it */
				image_incl->fFlag |= SLIM_IMAGEINC_SWAPPED_OUT;
				/* re-mark the PageDepot as having swapped images */
				self->fFlag &= ~SLIM_DEPOT_HAS_SWAPPED_OUT_IMG;
			} else if (delete_dispensable_image) {
				TBrowserPane_DeleteDispensableImage(self->fPane, image_incl_pix, slim_false);
			}
#endif /*not defined STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP*/

		}
		TPageDepot_UnlockItem(self, image_incl_pix);
		if (remove_image_incl)
			TPageDepot_RemoveItem(self, image_incl_pix);
		image_incl_pix = next_image_incl_pix;
	}

#if defined STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
	/*Delete the content for the UNUSED images in this depot*/
	/* this function is obsolete and it is handled by TPageDepot_DeleteUswImageContent(TPageDepot *self, slim_bool in_check_need)
	 * it behaves the same (except the additional in-transit checking) if 'in_check_need' parameter is null */
/*	TPageDepot_MaintainImageContent(self);*/
#endif

}

void
TPageDepot_SwapImage(TPageDepot *self, slim_pix in_outline_pix,
					 slim_char *in_url, slim_int in_url_len, slim_bool in_is_input, slim_pix *inout_page_image_pix)
{
	TPageEditor *editor;
	TEditorItem_Image *image;
	TPageImage *page_image, *prev_page_image;
	TPageInclusion_Image *image_incl, *prev_image_incl;
	iTWWWImage *i_image;
	TPageOutline *outline;
	TOutlineItem_Element *ol_elem;
	TURLString base_url;
	TRect r;
	slim_int margin, w, h, prev_w, prev_h, editor_image_flag;
	slim_pix image_incl_pix, page_image_pix, prev_image_incl_pix, prev_page_image_pix, image_element_pix, image_box_pix;
	slim_bool need_update, onemore_progress;

	editor = TPageDepot_PageEditor(self);
	prev_page_image_pix = *inout_page_image_pix;
	base_url = TNetDoc_BaseURL(TBrowserPane_NetDoc(self->fPane));
	image_incl_pix = TPageDepot_RequestImage(self, base_url, in_url, in_url_len);
	if (image_incl_pix) {
		outline = TPageDepot_PageOutline(self);
		ol_elem = TPageOutline_LocateItem(outline, in_outline_pix);
		image_element_pix = ol_elem->fEditorElement;
		TPageOutline_UnlocateItem(outline, in_outline_pix);
		page_image_pix = TPageDepot_NewPageImageWithInclusion(self, image_incl_pix, image_element_pix,
			in_outline_pix, in_is_input);
		if (page_image_pix) {
			if (page_image_pix != prev_page_image_pix) {
				/* different image, change pointers, update image */
				*inout_page_image_pix = page_image_pix;
				page_image = TPageDepot_LockItem(self, page_image_pix);

				margin = TBrowserWindow_AutoLoadImageBound(TPageDepot_BrowserWindow(self));
				if (margin >= 0) {
					if (TPageLayout_BoundRectWithMargin(&self->fPane->fPageLayout, margin, &r)) {
						if (!TPageDepot_IsPageImgOutOfRect(self, page_image_pix, page_image, &r)) {
							TPageDepot_AutoLoadImage(self, page_image_pix);	/* inclusion pix may be changed */
							image_incl_pix = TPageDepot_ParentItem(self, page_image_pix);
						}
					}
				}

				image_incl = TPageDepot_LockItem(self, image_incl_pix);
				need_update = slim_false;
				if ((image_incl->fFlag & (SLIM_IMAGEINC_NOTFOUND|SLIM_IMAGEINC_NOTIMAGE|SLIM_IMAGEINC_CORRUPT_IMAGE))
					|| image_incl_pix == self->fLoadingImageIncl) {
					need_update = slim_true;
				} else {
					image_incl->fFlag |= SLIM_IMAGEINC_DISPLAYPERMITTED;
					if (image_incl->fFlag & SLIM_IMAGEINC_WAITDECODE) {
						margin = TBrowserWindow_DeleteImageBound(TPageDepot_BrowserWindow(self));
						if (margin != SLIM_INT_MIN) {
							if (margin < 0) {
								if (SLIM_PREF_WAITDECODEIMAGE_DISABLED == TBrowserWindow_WaitDecodeImage(TPageDepot_BrowserWindow(self)))
									margin = 0;
								else
									margin = SLIM_INT_MAX;;
							}
							if (TPageLayout_BoundRectWithMargin(&self->fPane->fPageLayout, margin, &r)) {
								if (!TPageDepot_IsPageImgOutOfRect(self, page_image_pix, page_image, &r))
									image_incl->fFlag &= ~SLIM_IMAGEINC_WAITDECODE;
							}
						}
					}
					i_image = TWWWImage_Lock(image_incl->fImage);
					if (i_image->fFrames > 0) {
						TWWWPixelMap *pixmap;
						pixmap = TWWWImage_LockPixelMap(image_incl->fImage, i_image->fCurFrame);
						SLIM_ASSERT((pixmap->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_DATAMASK) != SLIM_WWWPIXMAP_FLAG_NODATA);
						/* check decoded or not.
						   if decoded, update image now. if not, update image by finishing decoding */
						if (pixmap->fPixelMapFlag & SLIM_WWWPIXMAP_FLAG_DECODED) {
							need_update = slim_true;
						}
						TWWWImage_UnlockPixelMap(image_incl->fImage, i_image->fCurFrame);
					}
					TWWWImage_Unlock(image_incl->fImage);
					if (image_incl->fState == SLIM_IMAGEINC_NEEDOPEN || image_incl->fState == SLIM_IMAGEINC_DORMANT)
						need_update = slim_true;
				}

				prev_w = prev_h = 0;
				if (prev_page_image_pix) {
					prev_image_incl_pix = TPageDepot_ParentItem(self, prev_page_image_pix);
					if (image_element_pix != slim_pix_nil && TPageEditor_ElementBoxPix(editor, image_element_pix) != slim_pix_nil) {
						TPageDepot_ImageSizeX(self, prev_page_image_pix,
							prev_image_incl_pix, &prev_w, &prev_h, slim_false);
					}
					prev_image_incl = TPageDepot_LocateItem(self, prev_image_incl_pix);
					prev_image_incl->fFlag |= SLIM_IMAGEINC_SWAPPED_OUT;
#if defined STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
					PRINT_IMAGE_URL(prev_image_incl, "[LP_DEBUG] TPageDepot_SwapImage() SWAPPED_OUT : %s");
#endif
					TPageDepot_UnlocateItem(self, prev_image_incl_pix);
					prev_page_image = TPageDepot_LocateItem(self, prev_page_image_pix);
					if (prev_page_image->fAltText) {
						SLIM_ASSERT(page_image->fAltText == slim_nil);
						/* move TString of alt attribute value */
						page_image->fAltText = prev_page_image->fAltText;
						prev_page_image->fAltText = slim_nil;
					}
					if (in_is_input) {
						TPageImageInput *page_imageinput = (TPageImageInput *)page_image;
						TPageImageInput *prev_page_imageinput = (TPageImageInput *)prev_page_image;
						SLIM_ASSERT(prev_page_image->fPageImageFlag & SLIM_PAGEIMAGE_IMAGEINPUT);
						SLIM_ASSERT(page_image->fPageImageFlag & SLIM_PAGEIMAGE_IMAGEINPUT);
						SLIM_ASSERT(page_imageinput->fPageInput == slim_pix_nil);
						page_imageinput->fPageInput = prev_page_imageinput->fPageInput;
						prev_page_imageinput->fPageInput = slim_pix_nil;
					}
					self->fFlag |= SLIM_DEPOT_HAS_SWAPPED_OUT_IMG;
					prev_page_image->fPageImageFlag |= SLIM_PAGEIMAGE_SWAPPED_OUT;
					TPageDepot_UnlocateItem(self, prev_page_image_pix);
				}

				image_box_pix = TPageDepot_PageImageBoxPix(self, page_image_pix);
				if (image_box_pix) {
					onemore_progress = !need_update;
					editor_image_flag = TPageDepot_ImageSizeX(self, page_image_pix, image_incl_pix, &w, &h, slim_false);
					image = TPageEditor_LocateItem(editor, image_box_pix);
					image->fPageImage = page_image_pix;
					image->fEditorImageFlag &=
						~(SLIM_EDITOR_IMAGE_ORIG_SIZE_AVAIL|SLIM_EDITOR_IMAGE_ICON_PLACEHOLDER|SLIM_EDITOR_IMAGE_ALT_PLACEHOLDER);
					if (image->fEditorImageFlag & SLIM_EDITOR_IMAGE_SIZE_SPECIFIED) {
						/* style size is specified */
					} else if (need_update || (image_incl->fFlag & SLIM_IMAGEINC_SIZEAVAIL)) {
						/* size is determined */
						if (prev_page_image_pix == slim_pix_nil || w != prev_w || h != prev_h) {
							if (TPageDepot_NotifyImageSizeChanged(self, page_image_pix, SLIM_FLAG_NONE))
								need_update = slim_false;
						}
					} else {
						/* size is undetermined */
						page_image->fPageImageFlag |= SLIM_PAGEIMAGE_SIZEUNDETERMINED;
					}
					image->fEditorImageFlag |= editor_image_flag;
					TPageEditor_UnlocateItem(editor, image_box_pix);
					if (need_update)
						TPageDepot_NotifyImageUpdate(self, image_incl_pix, page_image_pix, SLIM_NOTIFYIMG_ENTIRE);
					if (onemore_progress)
						TPageDepot_Browser(self)->fBrowserFlag |= SLIM_BROWSER_REQUEST_ONEMORE_PROGRESS;
				}
				TPageDepot_UnlockItem(self, image_incl_pix);
				TPageDepot_UnlockItem(self, page_image_pix);
			} else {
				/* same content */
			}
			image_incl = TPageDepot_LockItem(self, image_incl_pix);
			if (image_incl->fFlag & SLIM_IMAGEINC_ONLOAD_FIRED)
				TPageDepot_NotifyImageEventToPageImage(self, page_image_pix, SLIM_PAGEEVENT_TYPEID_LOAD);
			if (image_incl->fFlag & SLIM_IMAGEINC_ONERROR_FIRED)
				TPageDepot_NotifyImageEventToPageImage(self, page_image_pix, SLIM_PAGEEVENT_TYPEID_ERROR);
			TPageDepot_UnlockItem(self, image_incl_pix);
		} else {
			/* Ugh!: error handling */
		}
	}
}

void
TPageDepot_FirePostedImageEvent(TPageDepot *self)
{
	slim_pix pix;
	TPageInclusion_Image *incl;

	self->fFlag |= SLIM_DEPOT_PERMIT_IMAGEEVENT;

	pix = TPageDepot_FirstChild(self, self->fPageInclusionList);
	while (pix) {
		incl = TPageDepot_LockItem(self, pix);
		if (incl->fBase.fInclusionType == SLIM_PAGEINCL_TYPE_IMAGE) {
			if ((incl->fFlag & (SLIM_IMAGEINC_ONERROR_POSTED|SLIM_IMAGEINC_ONERROR_FIRED)) == SLIM_IMAGEINC_ONERROR_POSTED)
				TPageDepot_NotifyImageEvent(self, pix, SLIM_PAGEEVENT_TYPEID_ERROR);
			if ((incl->fFlag & (SLIM_IMAGEINC_ONLOAD_POSTED|SLIM_IMAGEINC_ONLOAD_FIRED)) == SLIM_IMAGEINC_ONLOAD_POSTED)
				TPageDepot_NotifyImageEvent(self, pix, SLIM_PAGEEVENT_TYPEID_LOAD);
		}
		TPageDepot_UnlockItem(self, pix);
		pix = TPageDepot_NextItem(self, pix);
	}
}

void
TPageDepot_MaxImageWidthHeight(TPageDepot *self, slim_int *out_width, slim_int *out_height)
{
	TPageDepot_MaxImageWidthHeightX(self, out_width, out_height);
	if (*out_width < 0)
		*out_width = SLIM_INT_MAX;
	if (*out_height < 0)
		*out_height = SLIM_INT_MAX;
}
