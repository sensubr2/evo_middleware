/*
	slim_pmaker_html_table.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/token/htat.h>

/* function */

void
THTMLPageMaker_InitTableAttr(THTMLPageMaker *self, TOutlineAttributesReader *in_reader, TPageTableAttr *out_attr)
{
	slim_char *s, *t;
	TOutlineNameID *id;
	slim_int  n, tlen, slen;
	slim_bool rules_flag = slim_false, frame_flag = slim_false;

	out_attr->fRules = SLIM_FLAG_NONE;
	out_attr->fFrame = SLIM_FLAG_NONE;
	while (TOutlineAttributesReader_Next(in_reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_rules:
			rules_flag = slim_true;
			out_attr->fRules = SLIM_FLAG_NONE;
			if (slim_ss_istreq_ss(s, slen, SLIM_SS("groups"))){
				out_attr->fRules = SLIM_TCELLEDGE_FLAG_RULES_GROUPS;
			}else if (slim_ss_istreq_ss(s, slen, SLIM_SS("rows"))){
				out_attr->fRules = SLIM_TCELLEDGE_FLAG_RULES_ROWS;
			}else if (slim_ss_istreq_ss(s, slen, SLIM_SS("cols"))){
				out_attr->fRules = SLIM_TCELLEDGE_FLAG_RULES_COLS;
			}else if (slim_ss_istreq_ss(s, slen, SLIM_SS("all"))){
				out_attr->fRules = SLIM_TCELLEDGE_FLAG_RULES_ALL;
			}
			break;
		case SLIM_TKID_HTAT_frame:
			frame_flag = slim_true;
			/* void|above|below|hsides|lhs|rhs|vsides|box|border */
			out_attr->fFrame = SLIM_FLAG_NONE;
			if (slim_ss_istreq_ss(s, slen, SLIM_SS("above"))){
				out_attr->fFrame = SLIM_TCELLEDGE_FLAG_FRAME_ABOVE;
			}else if (slim_ss_istreq_ss(s, slen, SLIM_SS("below"))){
				out_attr->fFrame = SLIM_TCELLEDGE_FLAG_FRAME_BELOW;
			}else if (slim_ss_istreq_ss(s, slen, SLIM_SS("hsides"))){
				out_attr->fFrame = SLIM_TCELLEDGE_FLAG_FRAME_HSIDES;
			}else if (slim_ss_istreq_ss(s, slen, SLIM_SS("lhs"))){
				out_attr->fFrame = SLIM_TCELLEDGE_FLAG_FRAME_LHS;
			}else if (slim_ss_istreq_ss(s, slen, SLIM_SS("rhs"))){
				out_attr->fFrame = SLIM_TCELLEDGE_FLAG_FRAME_RHS;
			}else if (slim_ss_istreq_ss(s, slen, SLIM_SS("vsides"))){
				out_attr->fFrame = SLIM_TCELLEDGE_FLAG_FRAME_VSIDES;
			}else if (slim_ss_istreq_ss(s, slen, SLIM_SS("box"))){
				out_attr->fFrame = SLIM_TCELLEDGE_FLAG_FRAME_BOX;
			}else if (slim_ss_istreq_ss(s, slen, SLIM_SS("border"))){
				out_attr->fFrame = SLIM_TCELLEDGE_FLAG_FRAME_BOX;
			}
			break;
		case SLIM_TKID_HTAT_border:
			n = slim_www_ss_atoui(s, slen, &t, &tlen);
			if (s == t || n > 0)
				n = 1;
			if (n == 0) {
				if (!rules_flag)
					out_attr->fRules = SLIM_FLAG_NONE;
				if (!frame_flag)
					out_attr->fFrame = SLIM_FLAG_NONE;
			} else {
				if (!rules_flag)
					out_attr->fRules = SLIM_TCELLEDGE_FLAG_RULES_ALL;
				if (!frame_flag)
					out_attr->fFrame = SLIM_TCELLEDGE_FLAG_FRAME_BOX;
			}
			break;
		}
	}
}

static void
THTMLPageMaker_InitTRowAttr(THTMLPageMaker *self, TOutlineAttributesReader *in_reader,
	TPageTRowAttr *out_attr)
{
}

static void
THTMLPageMaker_InitTCellAttr(THTMLPageMaker *self, TOutlineAttributesReader *in_reader,
	TPageTCellAttr *out_attr)
{
	slim_char *s, *t;
	TOutlineNameID *id;
	slim_int slen, tlen, n;
	slim_bool width, nowrap;

	out_attr->fRowSpan = 1;
	out_attr->fColSpan = 1;
	out_attr->fNoWrap = slim_false;
	width = nowrap = slim_false;

	while (TOutlineAttributesReader_Next(in_reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_rowspan:
			n = slim_www_ss_atoui(s, slen, &t, &tlen);
			if (s != t)
				out_attr->fRowSpan = n;
			break;
		case SLIM_TKID_HTAT_colspan:
			n = slim_www_ss_atoui(s, slen, &t, &tlen);
			if (s != t)
				out_attr->fColSpan = n;
			break;
		case SLIM_TKID_HTAT_nowrap:
			nowrap = slim_true;
			break;
		case SLIM_TKID_HTAT_width:
			n = slim_www_ss_atoui(s, slen, &t, &tlen);
			if (s != t && n > 0){
				if (tlen > 0 && *t == SLIM_C('%')){
				}else{
					width = slim_true;
				}
			}
			break;
		}
	}
	if (nowrap && width)
		out_attr->fNoWrap = slim_true;
	/* Ugh!: rowspan == 0 && colspan == 0 ? */
	if (out_attr->fRowSpan == 0 && out_attr->fColSpan == 0)
		out_attr->fColSpan = 1;

	if (THTMLPageMaker_QuirksMode(self)) {
		if (out_attr->fRowSpan <= 0)
			out_attr->fRowSpan = 1;
		if (out_attr->fColSpan <= 0)
			out_attr->fColSpan = 1;
	}
}

static void
THTMLPageMaker_InitTColGroupAttr(THTMLPageMaker *self, TOutlineAttributesReader *in_reader,
	TEditorItem_TColGroup *out_attr)
{
	slim_char *s, *t;
	TOutlineNameID *id;
	slim_int  slen, tlen, n;

	out_attr->fSpan = 1;
	out_attr->fMultiWidth = -1;

	while (TOutlineAttributesReader_Next(in_reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_span:
			n = slim_www_ss_atoui(s, slen, &t, &tlen);
			if (s != t)
				out_attr->fSpan = n;
			break;
		case SLIM_TKID_HTAT_width:
			n = slim_www_ss_atoui(s, slen, &t, &tlen);
			if (s == t) {
				if (tlen > 0 && *t == SLIM_C('*'))
					out_attr->fMultiWidth = 1;
			} else {
				if (tlen > 0 && *t == SLIM_C('*'))
					out_attr->fMultiWidth = n;
			}
			break;
		}
	}
}

static void
THTMLPageMaker_InitTColAttr(THTMLPageMaker *self, TOutlineAttributesReader *in_parent_reader,
							TOutlineAttributesReader *in_reader, TEditorItem_TCol *out_attr)
{
	slim_char *s, *t;
	TOutlineNameID *id;
	slim_int  slen, tlen, n;
	slim_bool width = slim_false;

	out_attr->fSpan = 1;
	out_attr->fMultiWidth = -1;

	while (TOutlineAttributesReader_Next(in_reader, &id, &s, &slen)){
		switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
		case SLIM_TKID_HTAT_span:
			n = slim_www_ss_atoui(s, slen, &t, &tlen);
			if (s != t)
				out_attr->fSpan = n;
			break;
		case SLIM_TKID_HTAT_width:
			n = slim_www_ss_atoui(s, slen, &t, &tlen);
			if (s == t) {
				if (tlen > 0 && *t == SLIM_C('*'))
					out_attr->fMultiWidth = 1;
			} else {
				if (tlen > 0 && *t == SLIM_C('*'))
					out_attr->fMultiWidth = n;
			}
			width = slim_true;
			break;
		}
	}

	if (!width) {
		while (TOutlineAttributesReader_Next(in_parent_reader, &id, &s, &slen)){
			switch(TOutlineNameID_ToHTMLAttrInfo(id)->fBase.fID){
			case SLIM_TKID_HTAT_width:
				n = slim_www_ss_atoui(s, slen, &t, &tlen);
				if (s == t) {
					if (tlen > 0 && *t == SLIM_C('*'))
						out_attr->fMultiWidth = 1;
				} else {
					if (tlen > 0 && *t == SLIM_C('*'))
						out_attr->fMultiWidth = n;
				}
				break;
			}
		}
	}
}

slim_bool
THTMLPageMaker_OpenTABLE(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	TOutlineAttributesReader reader;
	TPageTableAttr info;

	THTMLPageMaker_StartReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
	THTMLPageMaker_InitTableAttr(self, &reader, &info);
	THTMLPageMaker_EndReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);

	if (!TPageEditor_AppendTableElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_style, &info, &in_box->uElement.fBase.fEditorElement))
		return slim_false;
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	return slim_true;
}

slim_bool
THTMLPageMaker_CloseTABLE(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box)
{
	if (in_box->uElement.fBase.fEditorElement
			&& !TPageEditor_AppendCloseElement(TPageMaker_PageEditor(self), in_before_info, in_box->uElement.fBase.fEditorElement))
		return slim_false;
	return slim_true;
}

slim_bool
THTMLPageMaker_OpenTCAPTION(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	THTMLElementInfo *element_info;
	TPageTCaptionAttr info;

	element_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
	if (element_info->fBase.fID == SLIM_TKID_HTEL_caption) {
		info.fImplicitCaption = slim_false;
	} else {
		SLIM_ASSERT(element_info->fBase.fID == SLIM_TKID_HTEL__x_caption ||
			element_info->fBase.fID == SLIM_TKID_HTEL__x_tr ||
			element_info->fBase.fID == SLIM_TKID_HTEL__x_td);
		info.fImplicitCaption = slim_true;
	}
	if (!TPageEditor_AppendTCaptionElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		 in_before_info, in_style, &info, &in_box->uElement.fBase.fEditorElement))
		return slim_false;
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	return slim_true;
}

slim_bool
THTMLPageMaker_CloseTCAPTION(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box)
{
	if (in_box->uElement.fBase.fEditorElement
			&& !TPageEditor_AppendCloseElement(TPageMaker_PageEditor(self), in_before_info, in_box->uElement.fBase.fEditorElement))
		return slim_false;
	return slim_true;
}

slim_bool
THTMLPageMaker_OpenTBODY(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	TPageTBodyAttr info;

	if (!TPageEditor_AppendTBodyElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_style, &info, &in_box->uElement.fBase.fEditorElement))
		return slim_false;
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	return slim_true;
}

slim_bool
THTMLPageMaker_CloseTBODY(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box)
{
	if (in_box->uElement.fBase.fEditorElement
			&& !TPageEditor_AppendCloseElement(TPageMaker_PageEditor(self), in_before_info, in_box->uElement.fBase.fEditorElement))
		return slim_false;
	return slim_true;
}

slim_bool
THTMLPageMaker_OpenTROW(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	TOutlineAttributesReader reader;
	TPageTRowAttr info;

	THTMLPageMaker_StartReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
	THTMLPageMaker_InitTRowAttr(self, &reader, &info);
	THTMLPageMaker_EndReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);

	if (!TPageEditor_AppendTRowElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_style, &info, &in_box->uElement.fBase.fEditorElement))
		return slim_false;
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	return slim_true;
}

slim_bool
THTMLPageMaker_CloseTROW(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box)
{
	if (in_box->uElement.fBase.fEditorElement
			&& !TPageEditor_AppendCloseElement(TPageMaker_PageEditor(self), in_before_info, in_box->uElement.fBase.fEditorElement))
		return slim_false;
	return slim_true;
}

slim_bool
THTMLPageMaker_OpenTCELL(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	TOutlineAttributesReader reader;
	TPageTCellAttr info;

	THTMLPageMaker_StartReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
	THTMLPageMaker_InitTCellAttr(self, &reader, &info);
	THTMLPageMaker_EndReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);

	if (!TPageEditor_AppendTCellElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_box_pix, in_style, &info, &in_box->uElement.fBase.fEditorElement))
		return slim_false;
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	return slim_true;
}

#define SLIM_HTMLPMAKER_IMGSIZE_THRESHOLD 15

slim_bool
THTMLPageMaker_CloseTCELL(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box)
{
	TPageOutlineTraverse trav;
	TPageOutline *outline;
	TOutlineItem *outline_item;
	TPageEditor *editor;
	TEditorItem_TCell *tcell;
	slim_split_ss ss[2];
	slim_char *s;
	slim_bool visible, text, img, check_img, large;
	slim_pix pix, tcell_pix;
	slim_int dir;
	THTMLElementInfo *info;
	THTMLBox *html_box;

	editor = TPageMaker_PageEditor(self);
	if (in_box->uElement.fBase.fEditorElement != slim_pix_nil) {
		if (!TPageEditor_AppendCloseElement(editor, in_before_info, in_box->uElement.fBase.fEditorElement))
			return slim_false;
	}
	tcell_pix = TPageEditor_ElementBoxPix(editor, in_box->uElement.fBase.fEditorElement);
	/* check display: none */
	if (tcell_pix == slim_pix_nil)
		return slim_true;
	if (TPageEditor_ElementBindType(editor, in_box->uElement.fBase.fEditorElement) != SLIM_EDITOR_BIND_TCELL)
		return slim_true;
	tcell_pix = TPageEditor_ParentItem(editor, tcell_pix);
	tcell_pix = TPageEditor_ParentItem(editor, tcell_pix);
	SLIM_ASSERT(TPageEditor_ItemTypeID(editor, tcell_pix) == SLIM_EDITOR_TYPEID_TCELL);
	outline = THTMLPageMaker_PageOutline(self);
	s = TPageOutline_LockContentString(outline, 0);

	check_img = TBrowserPane_IsFitIntoPane(TPageMaker_Pane(self)) || (THTMLPageMaker_TableLayout(self) == SLIM_PREF_TABLELAYOUT_SPLITBIGTABLE);
	visible = slim_false;
	text = img = large = slim_false;
	TPageOutlineTraverse_Initialize(&trav, in_box_pix, SLIM_DOWN);
	for (;;){
		if (TPageOutlineTraverse_Visited(&trav, in_box_pix, SLIM_UP))
			break;
		TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
		if (dir == SLIM_DOWN){
			outline_item = TPageOutline_LockItem(outline, pix);
			switch(outline_item->uObject.fType->fID) {
			case SLIM_OUTLINE_TYPEID_TEXT:
				if (outline_item->uObject.fType->fVariantFlag & SLIM_OUTLINE_TEXTVARIANT_NBSP) {
					visible = slim_true;
				} else {
					SLIM_SPLIT_SS_SET(ss[0], s + outline_item->uText.fOffset, outline_item->uText.fLength);
					if (slim_spltoken_delim(ss, SLIM_T("\x0a\x0d\x09 "))) {
						visible = slim_true;
						text = slim_true;
					}
				}
				break;
			case SLIM_OUTLINE_TYPEID_ELEMENT:
				if (pix != in_box_pix) {
					visible = slim_true;
					if (check_img) {
						info = TOutlineItem_GetHTMLElementInfo(outline_item);
						if (info == SLIM_TOKEN_HTEL_table) {
							TPageOutlineTraverse_SkipDescendants(&trav);
							text = slim_true;
						} else if (info == SLIM_TOKEN_HTEL_img) {
							html_box = (THTMLBox*)outline_item;
							if (html_box->uElement.fBase.fEditorElement) {
								TElementStyleClass *style_class;
								TEditorItem_Element *element;
								TElementStyleReader reader;
								slim_int width, height, wunit, hunit;
								style_class = TPageEditor_ElementStyleClass(editor);
								element = TPageEditor_LocateItem(editor, html_box->uElement.fBase.fEditorElement);
								TElementStyleReader_Locate(&reader, &element->fCurrentStyle, style_class);
								width = TElementStyleReader_Width(&reader, &wunit);
								height = TElementStyleReader_Height(&reader, &hunit);
								if ((width != -1 && wunit == SLIM_STYLE_UNIT_PX && width < SLIM_HTMLPMAKER_IMGSIZE_THRESHOLD) ||
									(height != -1 && hunit == SLIM_STYLE_UNIT_PX && height < SLIM_HTMLPMAKER_IMGSIZE_THRESHOLD)) {
									/* ignore small image */
								} else {
									large = slim_true;
								}
								img = slim_true;
								TElementStyleReader_Unlocate(&reader);
								TPageEditor_UnlocateItem(editor, html_box->uElement.fBase.fEditorElement);
							}
						}
					}
				}
				break;
			}
			TPageOutline_UnlockItem(outline, pix);
			if (!check_img) {
				if (visible)
					break;
			} else {
				if (visible && text)
					break;
			}
		}
	}
	TPageOutline_UnlockContentString(outline);

	tcell = TPageEditor_LocateItem(editor, tcell_pix);
	if (!visible)
		tcell->fCellFlag |= SLIM_TCELL_FLAG_EMPTY;
	if (text)
		tcell->fCellFlag |= SLIM_TCELL_FLAG_CONTAIN_TEXT;
	if (img)
		tcell->fCellFlag |= SLIM_TCELL_FLAG_CONTAIN_IMG;
	if (large)
		tcell->fCellFlag |= SLIM_TCELL_FLAG_CONTAIN_LARGEIMG;
	TPageEditor_UnlocateItem(editor, tcell_pix);
	return slim_true;
}

slim_bool
THTMLPageMaker_OpenTCOLGROUP(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	TOutlineAttributesReader reader;
	TEditorItem_TColGroup info;

	THTMLPageMaker_StartReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
	THTMLPageMaker_InitTColGroupAttr(self, &reader, &info);
	THTMLPageMaker_EndReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);

	if (!TPageEditor_AppendTColGroupElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_style, &info, &in_box->uElement.fBase.fEditorElement))
		return slim_false;
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	return slim_true;
}

slim_bool
THTMLPageMaker_OpenTCOL(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	TOutlineAttributesReader reader, parent_reader;
	TEditorItem_TCol info;

	THTMLPageMaker_StartReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);
	THTMLPageMaker_StartReadAttr(self, &parent_reader, in_parent->uElement.fBase.fAttrPix);
	THTMLPageMaker_InitTColAttr(self, &parent_reader, &reader, &info);
	THTMLPageMaker_EndReadAttr(self, &parent_reader, in_parent->uElement.fBase.fAttrPix);
	THTMLPageMaker_EndReadAttr(self, &reader, in_box->uElement.fBase.fAttrPix);

	if (!TPageEditor_AppendTColElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_style, &info, &in_box->uElement.fBase.fEditorElement))
		return slim_false;
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	return slim_true;
}

slim_bool
THTMLPageMaker_OpenTBLOCK(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	if (!TPageEditor_AppendBlockElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_box_pix, in_style, &in_box->uElement.fBase.fEditorElement))
		return slim_false;
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	return slim_true;
}

slim_bool
THTMLPageMaker_CloseTBLOCK(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box)
{
	if (in_box->uElement.fBase.fEditorElement
			&& !TPageEditor_AppendCloseElement(TPageMaker_PageEditor(self), in_before_info, in_box->uElement.fBase.fEditorElement))
		return slim_false;
	return slim_true;
}

slim_bool
THTMLPageMaker_OpenTINLINE(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box, TElementStyle *in_style)
{
	if (!TPageEditor_AppendStaticInlineElement(TPageMaker_PageEditor(self), in_parent->uElement.fBase.fEditorElement,
		in_before_info, in_box_pix, in_style, &in_box->uElement.fBase.fEditorElement))
		return slim_false;
	SLIM_MAKER_SETDEBUGNAME(&self->fBase, in_box);
	return slim_true;
}

slim_bool
THTMLPageMaker_CloseTINLINE(THTMLPageMaker *self, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
	THTMLBox *in_box)
{
	if (in_box->uElement.fBase.fEditorElement
			&& !TPageEditor_AppendCloseElement(TPageMaker_PageEditor(self), in_before_info, in_box->uElement.fBase.fEditorElement))
		return slim_false;
	return slim_true;
}

