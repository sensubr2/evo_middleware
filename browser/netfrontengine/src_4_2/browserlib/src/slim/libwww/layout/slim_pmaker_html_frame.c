/*
	slim_pmaker_html_frame.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/token/htat.h>

static slim_pix
THTMLPageMaker_FindPageFrame(THTMLPageMaker *self, slim_pix in_box_pix, slim_pix in_page_frame_pix,
							 slim_pix *out_next_page_frame_pix)
{
	THTMLBox *box;
	THTMLElementInfo *info;
	TPageDepot *depot;
	TPageFrameBase *framebase;
	slim_int cmp;
	slim_pix pix, root_pix, page_frameset_pix, page_frame_pix;

	depot = TPageMaker_PageDepot(self);
	root_pix = THTMLPageMaker_Root(self);
	pix = in_box_pix;
	page_frameset_pix = slim_pix_nil;

	while (page_frameset_pix == slim_pix_nil) {
		pix = THTMLPageMaker_ParentItem(self, pix);
		if (pix == root_pix)
			break;
		box = THTMLPageMaker_LocateItem(self, pix);
		info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
		if (info == SLIM_TOKEN_HTEL_frameset) {
			page_frameset_pix = box->uFrameSetElement.fPageFrameSet;
		}
		THTMLPageMaker_UnlocateItem(self, pix);
	}

	if (out_next_page_frame_pix) {
		*out_next_page_frame_pix = slim_pix_nil;
		if (page_frameset_pix == slim_pix_nil)
			page_frame_pix = TPageDepot_LastChild(depot, depot->fPageFrameList);
		else
			page_frame_pix = TPageDepot_LastChild(depot, page_frameset_pix);
		while (page_frame_pix != slim_pix_nil) {
			framebase = TPageDepot_LocateItem(depot, page_frame_pix);
			if (framebase->fOutlinePix != slim_pix_nil) {
				cmp = TPageOutline_NodeCmp(TPageMaker_PageOutline(self),
					framebase->fOutlinePix, SLIM_DOWN, in_box_pix, SLIM_DOWN);
				if (cmp == SLIM_NODE_CMP_FOLLOWING || cmp == SLIM_NODE_CMP_DIFFERENT_TREE) {
					*out_next_page_frame_pix = page_frame_pix;
				} else if (cmp == SLIM_NODE_CMP_PRECEDING) {
					TPageDepot_UnlocateItem(depot, page_frame_pix);
					break;
				}
			}
			TPageDepot_UnlocateItem(depot, page_frame_pix);
			page_frame_pix = TPageDepot_PrevItem(depot, page_frame_pix);
		}
	}

	return page_frameset_pix;
}

slim_bool
THTMLPageMaker_CheckFrameSrcURL(THTMLPageMaker *self, TURLString in_source_url)
{
	TBrowserPane *pane;
	TURLString content_url;

	pane = self->fBase.fPane;
	while (pane) {
		content_url = (pane->fContent) ? TContent_URL(pane->fContent) : slim_nil;
		if (content_url) {
			if ((!TURLString_IsFILE(content_url)) && TURLString_IsFILE(in_source_url)) {
				/* Non-file content must not include a file as a frame.
				 * We can't check this rule by TURLString_CompareUS() with flag SLIM_URLSS_CMP_SCHEME
				 * because a HTTP content may include HTTPS content and vice versa. 
				 */
				return slim_false;
			}
			if (TURLString_CompareUS(content_url, in_source_url, SLIM_URLSS_CMP_NOFRAGMENT))
				return slim_false; /* invalid */
		}
		pane = pane->fParent;
	}
	return slim_true; /* valid */
}

static slim_bool
THTMLPageMaker_ReadFrameAttr(THTMLPageMaker *self, TOutlineAttributesReader *in_reader,
							 slim_pix in_page_frame_pix, slim_int in_elem_tkid)
{
	TPageOutline *outline;
	TPageDepot *depot;
	TFixedString frame_name;
	TURLString source_url;
	TPageFrame *page_frame;
	TColor border_color;
	slim_offlen src, name;
	slim_int err, chset, margin_width, margin_height, scrolling;
	slim_bool noresize, frame_border, ok;
	slim_char *s, *t;
	TOutlineNameID *id;
	slim_int len, n, tlen;

	outline = THTMLPageMaker_PageOutline(self);
	depot = THTMLPageMaker_PageDepot(self);
	src.off = name.off = -1;
	src.len = name.len = 0;
	margin_width = margin_height = -1;
	scrolling = SLIM_LAYOUT_SCROLLING_AUTO;
	noresize = slim_false;
	frame_name = slim_nil;
	source_url = slim_nil;

	page_frame = TPageDepot_LocateItem(depot, in_page_frame_pix);
	if (page_frame->fFrameName) {
		TFixedString_Delete(page_frame->fFrameName);
		page_frame->fFrameName = slim_nil;
	}
	if (page_frame->fSourceURL) {
		TURLString_Delete(page_frame->fSourceURL);
		page_frame->fSourceURL = slim_nil;
	}
	page_frame->fMarginWidth = margin_width;
	page_frame->fMarginHeight = margin_height;
	page_frame->fScrolling = scrolling;
	border_color = page_frame->fBorderColor;
	frame_border = (page_frame->fFrameFlag & SLIM_PAGEFRAME_FLAG_FRAMEBORDER);
	TPageDepot_UnlocateItem(depot, in_page_frame_pix);
	
	/* read attribute */
	while (TOutlineAttributesReader_Next(in_reader, &id, &s, &len)) {
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_src:
			if (in_elem_tkid != SLIM_TKID_HTEL_frame && in_elem_tkid != SLIM_TKID_HTEL_iframe)
				break;
			/* skip blank url, for avoiding infinit loop using frameset and frame */
			slim_ss_zapwhite(&s, &len);
			src.off = s - in_reader->fContentString;
			src.len = len;
			break;
		case SLIM_TKID_HTAT_data:
			if (in_elem_tkid != SLIM_TKID_HTEL_object)
				break;
			/* skip blank url, for avoiding infinit loop using frameset and frame */
			slim_ss_zapwhite(&s, &len);
			src.off = s - in_reader->fContentString;
			src.len = len;
			break;
		case SLIM_TKID_HTAT_name:
			slim_ss_zapwhite(&s, &len);
			name.off = s - in_reader->fContentString;
			name.len = len;
			break;
		case SLIM_TKID_HTAT_scrolling:
			scrolling = slim_www_read_html_scrolling(s, len);
			break;
		case SLIM_TKID_HTAT_marginwidth:
			n = slim_ss_atoui(s, len, &t, &tlen);
			if (s != t)
				margin_width = n;
			break;
		case SLIM_TKID_HTAT_marginheight:
			n = slim_ss_atoui(s, len, &t, &tlen);
			if (s != t)
				margin_height = n;
			break;
		case SLIM_TKID_HTAT_bordercolor:
			if (in_elem_tkid != SLIM_TKID_HTEL_frame)
				break;
			border_color = slim_www_read_html_color(s, len);
			break;
		case SLIM_TKID_HTAT_noresize:
			if (in_elem_tkid != SLIM_TKID_HTEL_frame)
				break;
			noresize = slim_true;
			break;
		case SLIM_TKID_HTAT_frameborder:
			if (in_elem_tkid != SLIM_TKID_HTEL_frame)
				break;
			frame_border = slim_www_read_html_yesno01(s, len);
			break;
		default:
			/* Ugh!: other attributes */
			break;
		}
	}

	ok = slim_true;
	s = TPageOutline_LockContentString(outline, 0);
	if (name.off >= 0) {
		frame_name = FixedString_NewSS(s + name.off, name.len);
		if (frame_name == slim_nil)
			ok = slim_false;
	}
	if (ok && src.len > 0) {
		chset = TPageOutline_ContentStringCharSet(outline);
		err = slim_www_make_html_url(
			TNetDoc_BaseURL(TPageMaker_NetDoc(self)), s + src.off, src.len,
			chset, &depot->fPane->fClass->fBrowser->fURLSchemeInfoClass,
			depot->fPane, &source_url, &chset);
		if (err == SLIM_E_NOMEM)
			ok = slim_false;
		if (err != SLIM_E_OK) {
			source_url = slim_nil;
		} else {
			if (!THTMLPageMaker_CheckFrameSrcURL(self, source_url)) {
				TURLString_Delete(source_url);
				source_url = slim_nil;
			}
		}
	}
	TPageOutline_UnlockContentString(outline);
	if (!ok)
		return slim_false;

	page_frame = TPageDepot_LocateItem(depot, in_page_frame_pix);
	page_frame->fFrameName = frame_name;
	page_frame->fSourceURL = source_url;
	page_frame->fMarginWidth = margin_width;
	page_frame->fMarginHeight = margin_height;
	page_frame->fScrolling = scrolling;
	if (TBrowserPane_ColumnRendering(self->fBase.fPane) && scrolling == SLIM_LAYOUT_SCROLLING_NO) {
		page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_STRETCH_HEIGHT;
		page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_SHRINK_HEIGHT;
	}
	if (border_color != SLIM_COLOR_TRANSPARENT)
		page_frame->fBorderColor = border_color;
	if (noresize)
		page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_NORESIZE;
	else
		page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_NORESIZE;
	if (frame_border)
		page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_FRAMEBORDER;
	else
		page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_FRAMEBORDER;
	TPageDepot_UnlocateItem(depot, in_page_frame_pix);

	return slim_true;
}

slim_int
THTMLPageMaker_PrepareFRAMESET(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box,
							   slim_pix *inout_page_frameset_pix)
{
	TPageOutline *outline;
	TPageDepot *depot;
	TPageFrameSet *page_frameset;
	TOutlineAttributesReader reader;
	TOutlineNameID *id;
	TFixedString rows_str, cols_str;
	TColor border_color;
	slim_handle frame_info_h;
	slim_offlen rows_ol, cols_ol;
	slim_char *s, *t;
	slim_int n, len, tlen, border_width, rows, cols;
	slim_pix parent_page_frameset_pix, next_page_frame_pix;
	slim_bool frameset_nest, frameborder;

	outline = THTMLPageMaker_PageOutline(self);
	depot = THTMLPageMaker_PageDepot(self);

	if (*inout_page_frameset_pix == slim_pix_nil) {
		*inout_page_frameset_pix = TPageDepot_NewPageFrameSet(depot, in_pix);
		if (*inout_page_frameset_pix == slim_pix_nil)
			return SLIM_E_NOMEM;
	}

	parent_page_frameset_pix = THTMLPageMaker_FindPageFrame(self,
		in_pix, *inout_page_frameset_pix, &next_page_frame_pix);
	TPageDepot_ChainPageFrame(depot,
		parent_page_frameset_pix, next_page_frame_pix, *inout_page_frameset_pix);
	if (parent_page_frameset_pix != slim_pix_nil) {
		frameset_nest = slim_true;
		page_frameset = TPageDepot_LocateItem(depot, parent_page_frameset_pix);
		border_color = page_frameset->fBorderColor;
		border_width = page_frameset->fInfo.fBorderWidth;
		frameborder = (page_frameset->fFrameFlag & SLIM_PAGEFRAME_FLAG_FRAMEBORDER);
		TPageDepot_UnlocateItem(depot, parent_page_frameset_pix);
	} else {
		frameset_nest = slim_false;
		border_color = SLIM_COLOR_LIGHTGRAY;
		border_width = -1;
		frameborder = slim_true;
	}
	rows_ol.off = cols_ol.off = -1;
	rows_ol.len = cols_ol.len = 0;

	/* read attribute */
	THTMLPageMaker_StartReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
	while (TOutlineAttributesReader_Next(&reader, &id, &s, &len)) {
		switch (TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID) {
		case SLIM_TKID_HTAT_rows:
			rows_ol.off = s - reader.fContentString;
			rows_ol.len = len;
			break;
		case SLIM_TKID_HTAT_cols:
			cols_ol.off = s - reader.fContentString;
			cols_ol.len = len;
			break;
		case SLIM_TKID_HTAT_border:
			/*
			  BORDER="pixWidth" 

			  specifies the thickness of frame borders for all frames
			  in an outermost frameset. A setting of 0 causes all
			  frames in the frameset to have no border between them. A
			  setting of 3 causes a border of 3 pixels. If no BORDER
			  tag is present, the default is 5 pixels. The BORDER tag
			  can be used only on an outermost FRAMESET tag
			*/
			if (!frameset_nest) {
				n = slim_ss_atoui(s, len, &t, &tlen);
				if (s != t)
					border_width = n;
			}
			break;
		case SLIM_TKID_HTAT_bordercolor:
			border_color = slim_www_read_html_color(s, len);
			break;
		case SLIM_TKID_HTAT_frameborder:
			frameborder = slim_www_read_html_yesno01(s, len);
			break;
		}
	}
	THTMLPageMaker_EndReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
	if (border_width == -1) {
		if (frameborder)
			border_width = 6;
		else
			border_width = 2;
	}

	if (rows_ol.len > 0) {
		s = TPageOutline_LockContentString(outline, rows_ol.off);
		rows_str = FixedString_NewSS(s, rows_ol.len);
		TPageOutline_UnlockContentString(outline);
	} else {
		rows_str = FixedString_NewSS(SLIM_T("*"), 1);
	}
	if (rows_str == slim_nil)
		return SLIM_E_NOMEM;
	if (cols_ol.len > 0) {
		s = TPageOutline_LockContentString(outline, cols_ol.off);
		cols_str = FixedString_NewSS(s, cols_ol.len);
		TPageOutline_UnlockContentString(outline);
	} else {
		cols_str = FixedString_NewSS(SLIM_T("*"), 1);
	}
	if (cols_str == slim_nil) {
		TFixedString_Delete(rows_str);
		return SLIM_E_NOMEM;
	}

	rows = slim_www_parse_html_rows_cols(TFixedString_Locate(rows_str),
		TFixedString_Length(rows_str), slim_nil, slim_nil);
	cols = slim_www_parse_html_rows_cols(TFixedString_Locate(cols_str),
		TFixedString_Length(cols_str), slim_nil, slim_nil);
	TFixedString_Unlocate(rows_str);
	TFixedString_Unlocate(cols_str);
	frame_info_h = slim_handle_zeroalloc((rows + cols) * sizeof(TFrameInfo));
	if (frame_info_h == slim_nil) {
		TFixedString_Delete(cols_str);
		TFixedString_Delete(rows_str);
		return SLIM_E_NOMEM;
	}

	page_frameset = TPageDepot_LocateItem(depot, *inout_page_frameset_pix);
	page_frameset->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_CLOSED;
	if (page_frameset->fBrowserPane != slim_nil) {
		page_frameset->fBrowserPane->fPageFramePix = slim_pix_nil;/*The next step will update page_frameset->fBrowserPane*/
	}
	page_frameset->fBrowserPane = frameset_nest ? slim_nil : self->fBase.fPane;/*Before updating, its fPageFramePix should be set to null*/
	if (frameborder)
		page_frameset->fFrameFlag |= SLIM_PAGEFRAME_FLAG_FRAMEBORDER;
	else
		page_frameset->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_FRAMEBORDER;
	if (border_color != SLIM_COLOR_TRANSPARENT)
		page_frameset->fBorderColor = border_color;
	TFrameSetInfo_Tidy(&page_frameset->fInfo, slim_false);
	page_frameset->fInfo.fBorderWidth = border_width;
	page_frameset->fInfo.fRowsStr = rows_str;
	page_frameset->fInfo.fColsStr = cols_str;
	page_frameset->fInfo.fRows = rows;
	page_frameset->fInfo.fCols = cols;
	page_frameset->fInfo.fFrameInfoHandle = frame_info_h;
	TPageDepot_UnlocateItem(depot, *inout_page_frameset_pix);

	return SLIM_E_OK;
}

slim_int
THTMLPageMaker_PrepareFRAME(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box,
							slim_pix *inout_page_frame_pix, slim_bool in_is_iframe)
{
	TPageDepot *depot;
	TPageFrameSet *page_frameset;
	TPageFrame *page_frame;
	TOutlineAttributesReader reader;
	THTMLElementInfo *element_info;
	slim_int policy;
	slim_pix parent_page_frameset_pix, next_page_frame_pix;
	slim_bool ok;

	depot = TPageMaker_PageDepot(self);
	if (*inout_page_frame_pix == slim_pix_nil) {
		*inout_page_frame_pix = TPageDepot_NewPageFrame(depot, in_pix);
		if (*inout_page_frame_pix == slim_pix_nil)
			return SLIM_E_NOMEM;
	}
	parent_page_frameset_pix = THTMLPageMaker_FindPageFrame(self,
		in_pix, *inout_page_frame_pix, &next_page_frame_pix);

	page_frame = TPageDepot_LocateItem(depot, *inout_page_frame_pix);
	page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_CLOSED;
	if (parent_page_frameset_pix != slim_pix_nil) {
		page_frameset = TPageDepot_LocateItem(depot, parent_page_frameset_pix);
		page_frame->fBorderColor = page_frameset->fBorderColor;
		if (page_frameset->fFrameFlag & SLIM_PAGEFRAME_FLAG_FRAMEBORDER)
			page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_FRAMEBORDER;
		else
			page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_FRAMEBORDER;
		TPageDepot_UnlocateItem(depot, parent_page_frameset_pix);
	}
	if (in_is_iframe) {
		page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_IFRAME;
		page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_PSEUDO_FRAME;
		policy = TBrowserPane_IFrameWidthPolicy(depot->fPane);
		switch (policy) {
		case SLIM_PREF_IFRAMEWIDTHPOLICY_NORMAL:
		default:
			page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_FILL_WIDTH;
			page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_STRETCH_WIDTH;
			page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_SHRINK_WIDTH;
			break;
		case SLIM_PREF_IFRAMEWIDTHPOLICY_STRETCH:
			page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_FILL_WIDTH;
			page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_STRETCH_WIDTH;
			page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_SHRINK_WIDTH;
			break;
		case SLIM_PREF_IFRAMEWIDTHPOLICY_FILL:
			page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_FILL_WIDTH;
			page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_STRETCH_WIDTH;
			page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_SHRINK_WIDTH;
			break;
		}
		policy = TBrowserPane_IFrameHeightPolicy(depot->fPane);
		switch (policy) {
		case SLIM_PREF_IFRAMEHEIGHTPOLICY_NORMAL:
		default:
			page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_STRETCH_HEIGHT;
			page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_SHRINK_HEIGHT;
			break;
		case SLIM_PREF_IFRAMEHEIGHTPOLICY_FIT:
			page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_STRETCH_HEIGHT;
			page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_SHRINK_HEIGHT;
			break;
		case SLIM_PREF_IFRAMEHEIGHTPOLICY_STRETCH:
			page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_STRETCH_HEIGHT;
			page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_SHRINK_HEIGHT;
			break;
		}
		if (TBrowserPane_CollapseZeroSizeIFrame(depot->fPane)) {
			page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_COLLAPSE_ZEROSIZE;
		} else {
			page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_COLLAPSE_ZEROSIZE;
		}
	} else if (TBrowserPane_EnablePseudoFrame(depot->fPane)) {
		page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_IFRAME;
		page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_PSEUDO_FRAME;
		policy = TBrowserPane_FrameWidthPolicy(depot->fPane);
		switch (policy) {
		case SLIM_PREF_FRAMEWIDTHPOLICY_NORMAL:
		default:
			page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_FILL_WIDTH;
			page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_STRETCH_WIDTH;
			page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_SHRINK_WIDTH;
			break;
		case SLIM_PREF_FRAMEWIDTHPOLICY_STRETCH:
			page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_FILL_WIDTH;
			page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_STRETCH_WIDTH;
			page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_SHRINK_WIDTH;
			break;
		case SLIM_PREF_FRAMEWIDTHPOLICY_FILL:
			page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_FILL_WIDTH;
			page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_STRETCH_WIDTH;
			page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_SHRINK_WIDTH;
			break;
		}
		policy = TBrowserPane_FrameHeightPolicy(depot->fPane);
		switch (policy) {
		case SLIM_PREF_FRAMEHEIGHTPOLICY_NORMAL:
		default:
			page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_STRETCH_HEIGHT;
			page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_SHRINK_HEIGHT;
			break;
		case SLIM_PREF_FRAMEHEIGHTPOLICY_FIT:
			page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_STRETCH_HEIGHT;
			page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_SHRINK_HEIGHT;
			break;
		case SLIM_PREF_FRAMEHEIGHTPOLICY_STRETCH:
			page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_STRETCH_HEIGHT;
			page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_SHRINK_HEIGHT;
			break;
		}
		page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_COLLAPSE_ZEROSIZE;
	} else {
		page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_IFRAME;
		page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_PSEUDO_FRAME;
		page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_FILL_WIDTH;
		page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_STRETCH_WIDTH;
		page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_SHRINK_WIDTH;
		page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_STRETCH_HEIGHT;
		page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_SHRINK_HEIGHT;
		page_frame->fFrameFlag &= ~SLIM_PAGEFRAME_FLAG_COLLAPSE_ZEROSIZE;
	}
	TPageDepot_UnlocateItem(depot, *inout_page_frame_pix);

	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	THTMLPageMaker_StartReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
	ok = THTMLPageMaker_ReadFrameAttr(self, &reader, *inout_page_frame_pix, element_info->fBase.fID);
	THTMLPageMaker_EndReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
	if (!ok)
		return SLIM_E_NOMEM;


	TPageDepot_ChainPageFrame(TPageMaker_PageDepot(self),
		parent_page_frameset_pix, next_page_frame_pix, *inout_page_frame_pix);
	return SLIM_E_OK;
}

slim_int
THTMLPageMaker_PrepareCloseFRAMESET(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box, slim_pix in_page_frameset_pix)
{
	TPageDepot *depot;
	TPageFrameSet *page_frameset;

	depot = TPageMaker_PageDepot(self);
	page_frameset = TPageDepot_LocateItem(depot, in_page_frameset_pix);
	page_frameset->fFrameFlag |= SLIM_PAGEFRAME_FLAG_CLOSED;
	TPageDepot_UnlocateItem(depot, in_page_frameset_pix);
	return SLIM_E_OK;
}

slim_int
THTMLPageMaker_PrepareCloseFRAME(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box, slim_pix in_page_frame_pix)
{
	TPageDepot *depot;
	TPageFrame *page_frame;

	depot = TPageMaker_PageDepot(self);
	page_frame = TPageDepot_LocateItem(depot, in_page_frame_pix);
	page_frame->fFrameFlag |= SLIM_PAGEFRAME_FLAG_CLOSED;
	TPageDepot_UnlocateItem(depot, in_page_frame_pix);
	return SLIM_E_OK;
}

slim_int
THTMLPageMaker_CheckFRAMESET(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box, slim_pix in_page_frameset_pix)
{
	TPageDepot *depot;
	TPageFrameSet *page_frameset;
	slim_int err;

	depot = TPageMaker_PageDepot(self);
	page_frameset = TPageDepot_LocateItem(depot, in_page_frameset_pix);
	if (page_frameset->fFrameFlag & SLIM_PAGEFRAME_FLAG_CLOSED)
		err = SLIM_E_OK;
	else
		err = SLIM_E_WOULDBLOCK;
	TPageDepot_UnlocateItem(depot, in_page_frameset_pix);
	return err;
}

slim_bool
THTMLPageMaker_OpenFRAMESET(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent,
	TEditorBeforeThis *in_before_info, slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style)
{
	TPageDepot *depot;
	TPageEditor *editor;
	THTMLElementInfo *elem_info;
	slim_pix parent_page_frameset_pix;
	slim_bool ok;

	if (in_box->uFrameSetElement.fPageFrameSet == slim_pix_nil)
		return slim_false;

	depot = THTMLPageMaker_PageDepot(self);
	editor = THTMLPageMaker_PageEditor(self);
	parent_page_frameset_pix = THTMLPageMaker_FindPageFrame(self, in_box_pix, in_box->uFrameSetElement.fPageFrameSet, slim_nil);
	elem_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_parent);

	if (TBrowserPane_EnablePseudoFrame(depot->fPane)) {
		if (elem_info == SLIM_TOKEN_HTEL_html){
			TElementStyleClass *style_class;
			TElementStyle html_style, root_style;
			slim_int overflow_x, overflow_y;
			slim_bool ignore_background, ignore_overflow;

			SLIM_BOOL_UNINITIALIZE(ignore_background);
			SLIM_BOOL_UNINITIALIZE(ignore_overflow);

			style_class = THTMLPageMaker_ElementStyleClass(self);
			TElementStyle_Initialize(&html_style, style_class);
			TElementStyle_Initialize(&root_style, style_class);
			
			ok = THTMLPageMaker_PrepareElementStyle(self, in_parent_pix, in_parent, &html_style);
			ok = ok && THTMLPageMaker_InitBODYStyle(self, &html_style, in_style, &root_style, &ignore_background, &ignore_overflow, &overflow_x, &overflow_y);
			if (ok)
				TPageLayout_StartBody(THTMLPageMaker_PageLayout(self));
			ok = ok && TPageEditor_StartBody(editor, in_box_pix,
				&root_style, in_style, ignore_overflow, &in_box->uElement.fBase.fEditorElement);

			TElementStyle_Tidy(&root_style, style_class);
			TElementStyle_Tidy(&html_style, style_class);

			if (ok)
				THTMLPageMaker_MarkBODYAsIgnoreBackground(self, in_box->uElement.fBase.fEditorElement, ignore_background);
		}else{
			ok = TPageEditor_AppendPseudoFramesetElement(editor, in_parent->uElement.fBase.fEditorElement,
				in_before_info, in_style, in_box->uFrameSetElement.fPageFrameSet, &in_box->uElement.fBase.fEditorElement);
		}
		if (in_box->uElement.fBase.fEditorElement != slim_pix_nil) {
			ok = ok && TPageEditor_HandlePseudoFrameSet(editor, in_box->uElement.fBase.fEditorElement,
				in_before_info, in_box->uFrameSetElement.fPageFrameSet, parent_page_frameset_pix);
		}
	} else {
		if (elem_info == SLIM_TOKEN_HTEL_html){
			ok = TPageEditor_StartFrameSet(editor,
				in_box->uFrameSetElement.fPageFrameSet, &in_box->uElement.fBase.fEditorElement);
		}else{
			ok = TPageEditor_AppendFrameSetElement(editor, in_parent->uElement.fBase.fEditorElement,
				in_before_info, in_box->uFrameSetElement.fPageFrameSet, &in_box->uElement.fBase.fEditorElement);
		}
	}
	if (!ok)
		return slim_false;
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	
	if (!TBrowserPane_EnablePseudoFrame(depot->fPane))
		editor->fEditorFlag |= SLIM_EDITOR_INHIBIT_FORMAT_FRAMESET;

	return slim_true;
}

slim_bool
THTMLPageMaker_OpenFRAME(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info,
	slim_pix in_box_pix, THTMLBox *in_box, TElementStyle *in_style)
{
	slim_bool ok;

	SLIM_ASSERT(in_box->uFrameElement.fPageFrame != slim_pix_nil);
	ok = TPageEditor_AppendFrameElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_box->uFrameElement.fPageFrame, &in_box->uElement.fBase.fEditorElement);
	if (!ok)
		return slim_false;

	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	return slim_true;
}

slim_bool
THTMLPageMaker_OpenIFRAME(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	slim_pix page_frame_pix, event_target_pix, listener_pix;
	TPageDepot *depot;
	TPageEventTarget *event_target;
	TPageFrame *page_frame;
	THTMLElementInfo *element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	slim_bool ok;

	depot = THTMLPageMaker_PageDepot(self);
	if (element_info->fBase.fID == SLIM_TKID_HTEL_object) {
		page_frame_pix = in_box->uObjectElement.u.fPageFrame;
	} else {
		page_frame_pix = in_box->uFrameElement.fPageFrame;
	}
	if (page_frame_pix == slim_pix_nil) {
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	if (element_info->fBase.fID == SLIM_TKID_HTEL_frame) {
		ok = TPageEditor_AppendPseudoFrameElement(TPageMaker_PageEditor(self),
			in_parent->uElement.fBase.fEditorElement, in_before_info,
			in_style, page_frame_pix, &in_box->uElement.fBase.fEditorElement);
	} else {
		ok = TPageEditor_AppendIFrameElement(TPageMaker_PageEditor(self),
			in_parent->uElement.fBase.fEditorElement, in_before_info,
			in_style, page_frame_pix, &in_box->uElement.fBase.fEditorElement);
	}
	if (!ok)
		return slim_false;

	if (in_box->uElement.fBase.fEditorElement != slim_pix_nil) {
		event_target_pix = TPageEditor_ElementEventTarget(TPageMaker_PageEditor(self),
			in_box->uElement.fBase.fEditorElement, in_box_pix);
		if (event_target_pix == slim_pix_nil)
			return slim_false;
		page_frame = TPageDepot_LocateItem(depot, page_frame_pix);
		if (page_frame->fBrowserPane) {
			event_target = TPageDepot_LocateItem(depot, event_target_pix);
			event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_TABSTOP | SLIM_PAGEEVENT_TARGET_IFRAME;
			if(TPageDepot_CheckFlag(depot, SLIM_DEPOT_DISABLE_USERACTION))
				event_target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_DISABLETABSTOP;
			TPageDepot_UnlocateItem(depot, event_target_pix);
		}
		TPageDepot_UnlocateItem(depot, page_frame_pix);

		/* pseudo :focus */
		listener_pix = TPageDepot_NewOrOverrideObserveStateListener(depot, event_target_pix,
			SLIM_PAGELISTENER_ACCEPT_FOCUS|SLIM_PAGELISTENER_ACCEPT_BLUR, slim_pix_nil);
		if (listener_pix == slim_pix_nil)
			return slim_false;
	}

	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	return slim_true;
}
