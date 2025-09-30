/*
	cea_cehtml.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/libwww.h>
#include <slim/www/npglue.h>

#include <slim/cehtml/cehtml.h>
#ifdef SLIM_CONFIG_DOM
#include <slim/cehtml/ceadom.h>
#endif /* SLIM_CONFIG_DOM */
#include <slim/private/token/cehtel.h>
#include <slim/private/token/cehtvkcode.h>

#define CEA_MIME_APPLICATION_CE_HTML_XML SLIM_T("application/ce-html+xml")
#define CEA_MIME_APPLICATION_X_CE_HTML_XML SLIM_T("application/x-ce-html+xml")
#ifdef SLIM_CONFIG_USE_HBBTV
#define HBBTV_MIME_HBBTV_XML SLIM_T("application/vnd.hbbtv.xhtml+xml")
#endif

static SLIM_ROM slim_char * SLIM_ROM cCEA_SupportType[] =
{
	CEA_MIME_APPLICATION_CE_HTML_XML,
	CEA_MIME_APPLICATION_X_CE_HTML_XML,
#ifdef SLIM_CONFIG_USE_HBBTV
	HBBTV_MIME_HBBTV_XML, 
#endif
	slim_nil /* terminator */
};

struct TCEHTMLEventListener_CallBack_ {
	TPageEventListener_CallBack fBase;
	TCEHTMLVKCode *fVKCode;
};
typedef struct TCEHTMLEventListener_CallBack_ TCEHTMLEventListener_CallBack;

#define CEHTMLUtil_IsCEHTMLElementID(id) (SLIM_CEHTML_TKID_OFFSET <= (id) && (id) < SLIM_TKID_CEHTEL_ID_ENUMS)

#ifdef SLIM_CONFIG_DOM
static void
CEHTML_ConvertToDOMKeyEvent(TBrowserPane *in_pane, TPageEvent *in_event,
	slim_int *out_dom_key_code, slim_int *out_dom_char_code, slim_int *out_modifiers)
{
	if (in_event->u.Object.fEventType->fID == SLIM_PAGEEVENT_TYPEID_KEYPRESS) {
#ifdef	STB_PATCHES_209
		if (in_event->u.Key.fKeyChar == 0x000A) {
			/* Other browsers uses 0x000D for ENTER key */
			*out_dom_key_code = *out_dom_char_code = 0x000D;
		}
		else
#endif /* STB_PATCHES_209 */
		*out_dom_key_code = *out_dom_char_code = in_event->u.Key.fKeyChar;
	} else {
		if (in_event->u.Key.fKeyCode == SLIM_VK_ENTER) {
			/* Other browsers uses 0x000D for ENTER key */
			*out_dom_key_code = 0x000D;
		} else if (in_event->u.Key.fKeyCode > SLIM_VK_USER_START) {
			*out_dom_key_code = in_event->u.Key.fKeyCode - SLIM_VK_USER_START;
		} else {
			*out_dom_key_code = in_event->u.Key.fKeyCode - SLIM_VKBASE;
		}
		*out_dom_char_code = 0;
	}
	*out_modifiers = in_event->u.Key.fModifiers;
}
#endif /* SLIM_CONFIG_DOM */

static slim_int
TCEHTMLPageMaker_LookUpCSSStyle(THTMLPageMaker *self, TOutlineItem *in_item, slim_pix *out_style_pix)
{
	slim_pix style_pix, dummy_pix;
	THTMLElementInfo *dummy_token = slim_nil;
	TxxMLInfo *info;
	THTMLElementInfo *elem_info;
	TPageOutline *outline;
	TOutlineNameID nameid;
	slim_int err;

	SLIM_ENTER(TCEHTMLPageMaker_LookUpCSSStyle);

	*out_style_pix = slim_pix_nil;
	if (in_item->uObject.fType->fID != SLIM_OUTLINE_TYPEID_ELEMENT)
		return SLIM_E_NOTFOUND;

	elem_info = TOutlineItem_GetHTMLElementInfo(in_item);
	switch (elem_info->fBase.fID) {
	case SLIM_TKID_CEHTEL_ID_op:
		dummy_token = SLIM_TOKEN_HTEL_a;
		break;
	}
	if (!dummy_token)
		return SLIM_E_NOTFOUND;

	outline = TPageMaker_PageOutline(self);
	info = TxxMLSchemaStore_FindInfoByID(outline->fClass->fSchemaStore, SLIM_xxML_HTML);
	TOutlineNameID_TK_Init(&nameid, info, (TToken *)dummy_token);
	dummy_pix = TPageOutline_NewElement(TPageMaker_PageOutline(self), &nameid, slim_pix_nil, -1);
	if (dummy_pix == slim_pix_nil) {
		return SLIM_E_NOMEM;
	}

	err = TPageMaker_LookUpCSSStyle0(&self->fBase, dummy_pix, slim_pix_nil, &style_pix);
	TPageMaker_RemoveItem(self, dummy_pix);
	if (err != SLIM_E_OK)
		return err;
	*out_style_pix = style_pix;
	return SLIM_E_OK;
}

static void
CEHTMLUtil_SendPluginEventFromFocusTarget(TNSPlugin *in_plugin, TBrowserPane *in_pane, slim_pix in_target, TAWSEvent *in_event)
{
	slim_bool is_plugin;
	TPageFocusTarget *target;
	slim_pix element_pix, plugin_pix;
	TPageDepot *depot;
	TPageEditor *editor;

	if (in_pane == slim_nil || in_target == slim_pix_nil) {
		return;
	}

	depot = TBrowserPane_PageDepot(in_pane);
	target = TPageDepot_LocateItem(depot, in_target);
	if (target->uCommon.fType == SLIM_PAGEFOCUSTARGET_TYPE_EVENTTARGET) {
		element_pix = target->uEventTarget.fEditorElement;
		is_plugin = (target->uEventTarget.fEventTargetFlag & SLIM_PAGEEVENT_TARGET_PLUGIN);
	} else {
		element_pix = slim_pix_nil;
		is_plugin = slim_false;
	}
	TPageDepot_UnlocateItem(depot, in_target);

	if (element_pix == slim_pix_nil || !is_plugin) {
		
		return;
	}

	editor = TBrowserPane_PageEditor(in_pane);
	plugin_pix = TNSPlugin_ElementPluginPix(in_plugin, editor, element_pix);
	if (plugin_pix != slim_pix_nil) {
		TNSPlugin_HandleEvent2(in_plugin, plugin_pix, in_event, slim_false);
	}
}

static void
CEHTML_BrowserWindow_AWSNotifyFocus(TBrowserWindow *self, TBrowserPane *in_focus_pane, slim_pix in_focus_target, TBrowserPane *in_blur_pane, slim_pix in_blur_target)
{
	TNSPlugin *plugin;
	TAWSEvent event;

	plugin = TPageEditor_NSPlugin(TBrowserPane_PageEditor(in_focus_pane));

	slim_memset(&event, 0, sizeof(TAWSEvent));
	event.fType = SLIM_EVENT_LOSTFOCUS;
	CEHTMLUtil_SendPluginEventFromFocusTarget(plugin, in_blur_pane, in_blur_target, &event);
	event.fType = SLIM_EVENT_GOTFOCUS;
	CEHTMLUtil_SendPluginEventFromFocusTarget(plugin, in_focus_pane, in_focus_target, &event);

	TBrowserWindow_DefaultAWSNotifyFocus(self, in_focus_pane, in_focus_target, in_blur_pane, in_blur_target);
}

#if !defined SLIM_CONFIG_CEA_2014_A_IGNORE_CONTENT_TYPE
static slim_bool
CEHTMLUtil_CheckTypeSS(slim_char *in_s, slim_int in_len)
{
	slim_int i;

	for (i = 0; cCEA_SupportType[i] != slim_nil; i++) {
		if (slim_ss_streq_cs(in_s, in_len, (slim_char*)cCEA_SupportType[i])) {
			return slim_true;
		}
	}

	return slim_false;
}

static slim_bool
CEHTMLUtil_FindContentTypeFromMeta(TPageOutline *in_outline, slim_pix in_pix, slim_char *in_text)
{
	TOutlineItem *item;
	slim_offlen equivol, contol;
	slim_split_ss ss[2];

	SLIM_ENTER(CEHTMLUtil_FindContentTypeFromMeta);

	item = TPageOutline_LockItem(in_outline, in_pix);
	if (item->uObject.fType->fID != SLIM_OUTLINE_TYPEID_ELEMENT) {
		TPageOutline_UnlockItem(in_outline, in_pix);
		return slim_false;
	}
	if (!TOutlineNameID_MatchBySS(&item->uElement.fNameID, SLIM_T("meta"), 4, SLIM_xxML_ANON, slim_true)) {
		TPageOutline_UnlockItem(in_outline, in_pix);
		return slim_false;
	}
	TPageOutline_UnlockItem(in_outline, in_pix);

	if(!TPageOutline_FindElementAttributeBySS(in_outline, in_pix, SLIM_T("http-equiv"), 10, SLIM_xxML_ANON, &equivol.off, &equivol.len)){
		return slim_false;
	}
	if (!slim_ss_istreq_ss(in_text + equivol.off, equivol.len, SLIM_SS("content-type"))){
		return slim_false;
	}
	if(!TPageOutline_FindElementAttributeBySS(in_outline, in_pix, SLIM_T("content"), 7, SLIM_xxML_ANON, &contol.off, &contol.len)){
		return slim_false;
	}

	SLIM_SPLIT_SS_SET(ss[0], in_text + contol.off, contol.len);
	slim_splboth_char(ss, SLIM_C(';'));
	slim_ss_zapwhite(&ss[1].s, &ss[1].len);

	return CEHTMLUtil_CheckTypeSS(ss[1].s, ss[1].len);
}

static slim_bool
CEHTMLUtil_IsCEHTMLContentFromMeta(TPageOutline *in_outline)
{
	TPageOutlineTraverse trav;
	slim_pix root_pix, pix;
	slim_int dir;
	slim_char *text;
	slim_bool ret = slim_false;

	SLIM_ENTER(CEHTMLUtil_IsCEHTMLContentFromMeta);

	root_pix = TPageOutline_Root(in_outline);
	text = TPageOutline_LockContentString(in_outline, 0);
	TPageOutlineTraverse_Initialize(&trav, root_pix, SLIM_DOWN);
	for (;;){
		if (TPageOutlineTraverse_Visited(&trav, root_pix, SLIM_UP))
			break;
		TPageOutlineTraverse_Next(&trav, in_outline, &pix, &dir);
		if (dir == SLIM_DOWN) {
			if (CEHTMLUtil_FindContentTypeFromMeta(in_outline, pix, text)) {
				ret = slim_true;
				break;
			}
		}
	}
	TPageOutline_UnlockContentString(in_outline);

	return ret;
}

static slim_bool
CEHTMLUtil_IsCEHTMLContentFromHeader(TContent in_content)
{
	TContentSpec content_spec;
	TString header;
	slim_char *str;
	slim_bool ret = slim_false;
	slim_split_ss ss[3];

	SLIM_ENTER(CEHTMLUtil_IsCEHTMLContentFromHeader);

	content_spec = TContent_ContentSpec(in_content);
	header = TContentSpec_Header(content_spec);
	if (header == slim_nil) {
		return slim_false;
	}

	str = TString_Locate(header);
	SLIM_SPLIT_SS_SET(ss[0], str, slim_strlen(str));
	if (slim_inet_split_header_id(ss, SLIM_TKID_HPHDR_Content_Type_)) {
		ret = CEHTMLUtil_CheckTypeSS(ss[1].s, ss[1].len);
	}
	TString_Unlocate(header);

	return ret;
}

slim_bool
CEHTMLUtil_IsCEHTMLContent(TContent in_content, TPageOutline *in_outline)
{
	SLIM_ENTER(CEHTMLUtil_IsCEHTMLContent);

	if (in_content != slim_nil && CEHTMLUtil_IsCEHTMLContentFromHeader(in_content)) {
		return slim_true;
	}

	if (in_outline != slim_nil && CEHTMLUtil_IsCEHTMLContentFromMeta(in_outline)) {
		return slim_true;
	}

	return slim_false;
}
#endif /* !defined SLIM_CONFIG_CEA_IGNORE_CONTENT_TYPE */

/* initialize */
void
TBrowser_CEHTML_Initialize(TBrowser *self)
{
	TxxMLInfo *info;
	slim_int i;

	SLIM_ENTER(TBrowser_CEHTML_Initialize);

	/* CEHTML Info */
	info = TxxMLSchemaStore_FindInfoByID(&self->fSchemaStore, SLIM_xxML_XHTML);
	info->fGetElementInfoProc = TCEHTMLInfo_GetItemTokenProc;
	info =TxxMLSchemaStore_FindInfoByID(&self->fSchemaStore, SLIM_xxML_HTML);
	info->fGetElementInfoProc = TCEHTMLInfo_GetItemTokenProc;

	/* Parser */
	self->fTextHTMLParserClass.fTokenHandlerClass.fHandleStartTag = TCEHTMLParser_HandleStartTag;
	self->fTextHTMLParserClass.fTokenHandlerClass.fHandleEndTag = TCEHTMLParser_HandleEndTag;

	/* PageMaker */
	self->fHTMLPageMakerClass.fFormatHandlers.fElement.fOpen = TCEHTMLPageMaker_FormatOpenElement;
	self->fHTMLPageMakerClass.fFormatHandlers.fElement.fClose = TCEHTMLPageMaker_FormatCloseElement;

#ifdef SLIM_CONFIG_DOM
	/* DOM */
#ifndef STB_PATCHES_PERFORMANCE_UPGRADE
	self->fJavaScriptClass.fDOMBindClass.fSpecialProc = CEADOM_SpecialProc;
#endif /*STB_PATCHES_PERFORMANCE_UPGRADE*/

	/* Page Depot for DOM */
	self->fPageDepotClass.fConvertToDOMKeyEventProc = CEHTML_ConvertToDOMKeyEvent;
#endif /* SLIM_CONFIG_DOM */

	for (i = 0; cCEA_SupportType[i] != slim_nil; i++) {
		MIMEInfo_Register(&self->fMIMEInfoClass, (slim_char*)cCEA_SupportType[i], slim_nil, SLIM_MIME_APPLICATION_XHTML);
	}

	self->fBrowserWindowClass.fAWSNotifyFocus = CEHTML_BrowserWindow_AWSNotifyFocus;
}

/* Parser */
slim_int
TCEHTMLParser_HandleStartTag(TTextHTMLParser *self, TxxMLToken *in_token)
{
	SLIM_ENTER(TCEHTMLParser_HandleStartTag);

	return TTextHTMLParser_HandleStartTag(self, in_token);
}

slim_int
TCEHTMLParser_HandleEndTag(TTextHTMLParser *self, TxxMLToken *in_token)
{
	slim_int depth;
	THTMLElementInfo *info, *find_info;

	SLIM_ENTER(TCEHTMLParser_HandleEndTag);


	info = (THTMLElementInfo *)CEHTMLElementInfo_CaseFindSS(in_token->u.Tag.fName.s, in_token->u.Tag.fName.len);
	if (info == slim_nil) {
		return TTextHTMLParser_HandleEndTag(self, in_token);
	}

	if (!CEHTMLUtil_IsCEHTMLContent(self->fBase.fContent, self->fBase.fPageOutline)) {
		return TTextHTMLParser_HandleEndTag(self, in_token);
	}

	switch (info->fBase.fID) {
	case SLIM_TKID_CEHTEL_ID_op:
		depth = TTextHTMLParser_FindAncestorOrTable(self, info, &find_info);
		if (info == find_info){
			TTextHTMLParser_DepthClose(self, depth);
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	return SLIM_TKHNDL_E_OK;
}


/* CEHTML Info */
TToken*
TCEHTMLInfo_GetItemTokenProc(TxxMLInfo *in_info, TxxMLItem *in_item, slim_split_ss *out_name)
{
	TToken *token;
	slim_char *str;
	slim_int len;

	SLIM_ENTER(TCEHTMLInfo_GetItemTokenProc);

	if (TxxMLInfo_DoesUseFS(in_info)) {
		if (in_item->u.FS != slim_nil) {
			str = TFixedString_Lock(in_item->u.FS);
			len = TFixedString_Length(in_item->u.FS);
			token = (TToken*)CEHTMLElementInfo_CaseFindSS(str, len);
			TFixedString_Unlock(in_item->u.FS);
			if (token != slim_nil) {
				if (out_name != slim_nil) {
					out_name->s = CEHTMLElementInfo_GetItemName(token->fID);
					out_name->len = CEHTMLElementInfo_GetItemNameLen(token->fID);
				}
				return token;
			}
		}
	} 

	return THTMLInfo_GetHTMLElementInfo(in_info, in_item, out_name);
}

/* page maker */
static void 
TPageDepot_CEHTML_HandleOp(TPageDepot *self, slim_pix in_listener_pix, TPageEventListener_CallBack *in_listener, TPageEvent *in_event)
{
	TCEHTMLEventListener_CallBack *listener;
	TCEHTMLVKCode *code;
	TAWSEventListener aws_listener;
	TBrowserWindow *window;

	SLIM_ENTER(TPageDepot_CEHTML_HandleOp);
	
	if (in_event->u.Object.fEventType->fID == SLIM_PAGEEVENT_TYPEID_ACTIVATE) {
		listener = (TCEHTMLEventListener_CallBack*)in_listener; /* Ugh! : Down cast */
		code = listener->fVKCode;
		SLIM_ASSERT(code != slim_nil);
		window = TBrowserPane_BrowserWindow(self->fPane);

		if (!TAWSWindowEventListener_Initialize(&aws_listener, window)) {
			return;
		}

		TAWSEventListener_OnKeyPress(&aws_listener, code->fKeyCode, SLIM_CHAR_UNDEFINED, 0);
		TAWSEventListener_OnKeyRelease(&aws_listener, code->fKeyCode, SLIM_CHAR_UNDEFINED, 0);

		TAWSEventListener_Finalize(&aws_listener);
	}
}

static void 
TPageDepot_CEHTML_TidyOp(TPageEventListener_CallBack* in_listener)
{
	/* nothing to do */
}

static slim_bool
TCEHTMLPageMaker_OpenOp(THTMLPageMaker *in_maker, slim_pix in_parent_pix, THTMLBox *in_parent, TEditorBeforeThis *in_before_info, slim_pix in_box_pix,
		THTMLBox *in_box, TElementStyle *in_style)
{
	THTMLPageMakerProgressState *state = in_maker->fCurrentState;
	TElementStyleClass *style_class;
	TElementStyle empty_style;
	TElementStyleInitializer style_init;
	slim_int pseudo;
	slim_pix event_target_pix, listener_pix;
	TEditorItem_Element *element;
	TPageEventTarget *target;
	TPageDepot *depot;
	TPageOutline *outline;
	TPageEditor *editor;
	slim_int off, len;
	TCEHTMLVKCode *code = slim_nil;
	TCEHTMLEventListener_CallBack *listener;
	slim_char *s;

	SLIM_ENTER(TCEHTMLPageMaker_OpenOp);

	depot = THTMLPageMaker_PageDepot(in_maker);
	editor = THTMLPageMaker_PageEditor(in_maker);
	style_class = THTMLPageMaker_ElementStyleClass(in_maker);
	outline = THTMLPageMaker_PageOutline(in_maker);

	if (THTMLPageMaker_FindAttribute(in_maker, &in_box->uElement, SLIM_TKID_HTAT_code, &off, &len) && (off >= 0)) {
		s = TPageOutline_LockContentString(outline, off);
		code = CEHTMLVKCode_CaseFindSS(s, len);
		TPageOutline_UnlockContentString(outline);
	}

	if (code != slim_nil) {
		TElementStyle_Initialize(&empty_style, style_class);
		if (!ElementStyle_StartInit(&style_init, style_class, in_style, &empty_style, SLIM_STYLE_TYPE_BROWSER)) {
			return slim_false;
		}

		/* append pseudo class style */
		pseudo = SLIM_CSS_PSEUDO_NONE;
		CSSParser_SetPseudo(pseudo, SLIM_TKID_CSSPD_link);
		CSSParser_SetPseudo(pseudo, SLIM_TKID_CSSPD_focus);
		ElementStyle_Init_SetPseudo(&style_init, pseudo);
		THTMLPageMaker_SetCSSStyleX(in_maker, &style_init, in_box->uElement.fStyle, -1);
		if (!ElementStyle_EndInit(&style_init)){
			return slim_false;
		}
		TElementStyle_Tidy(&empty_style, style_class);
		state->fPseudoA = pseudo;
	}

	/* append the element to the editor */
	if (!TPageEditor_AppendElement(editor, in_parent->uElement.fBase.fEditorElement,
		 in_before_info, in_box_pix, in_style, &in_box->uElement.fBase.fEditorElement)) {
		 return slim_false;
	}

	/* check display: none */
	if (!TPageEditor_ElementBoxPix(editor, in_box->uElement.fBase.fEditorElement)) {
		SLIM_MAKER_SETDEBUGNAME(&in_maker->fBase, in_box);
		return slim_true;
	}

	SLIM_MAKER_SETDEBUGNAME(&in_maker->fBase, in_box);

	if (code != slim_nil) {
		/* Create event target */
		event_target_pix = TPageEditor_ElementEventTarget(editor, in_box->uElement.fBase.fEditorElement, in_box_pix);
		if (event_target_pix == slim_pix_nil) {
			return slim_false;
		}
		target = TPageDepot_LocateItem(depot, event_target_pix);
		target->fEventTargetFlag = SLIM_FLAG_NONE;
		target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_TABSTOP;
		target->fEventTargetFlag |= SLIM_PAGEEVENT_TARGET_LINK;
		TPageDepot_UnlocateItem(depot, event_target_pix);
		element = TPageEditor_LocateItem(editor, in_box->uElement.fBase.fEditorElement);
		element->fElementFlag |= SLIM_EDITOR_ELEM_FLAG_LINK;
		TPageEditor_UnlocateItem(editor, in_box->uElement.fBase.fEditorElement);

		/* src anchor listener */
		listener_pix = TPageDepot_NewCallBackListener(depot, SLIM_PAGELISTENER_ACCEPT_ACTIVATE,
				SLIM_PAGELISTENER_FLAG_ACCEPT_MIX, TPageDepot_CEHTML_HandleOp, TPageDepot_CEHTML_TidyOp,
				sizeof(TCEHTMLEventListener_CallBack));
		if (listener_pix == slim_pix_nil) {
			return slim_false;
		}
		listener = TPageDepot_LocateItem(depot, listener_pix);
		listener->fVKCode = code;
		TPageDepot_UnlocateItem(depot, listener_pix);

		/* observe state listener */
		TPageDepot_AppendEventListener(depot, event_target_pix, listener_pix);
		listener_pix = TPageDepot_NewOrOverrideObserveStateListener(depot, event_target_pix, SLIM_PAGELISTENER_ACCEPT_ALL, in_box->uElement.fStyle);
		if (listener_pix == slim_pix_nil) {
			return slim_false;
		}

		TPageEditor_ElementValidateEventTarget(editor, in_box->uElement.fBase.fEditorElement);
	}

	return slim_true;
}

slim_int
TCEHTMLPageMaker_FormatOpenElement(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	slim_int ret;
	THTMLElementInfo *info;

	SLIM_ENTER(TCEHTMLPageMaker_FormatOpenElement);

	info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);

	if (!CEHTMLUtil_IsCEHTMLElementID(info->fBase.fID)) {
		return THTMLPageMaker_FormatOpenElement(self, in_pix, in_box);
	}

	if (!CEHTMLUtil_IsCEHTMLContent(self->fBase.fNetDoc->fContent, TPageMaker_PageOutline(self))) {
		return THTMLPageMaker_FormatOpenElement(self, in_pix, in_box);
	}

	switch (info->fBase.fID) {
	case SLIM_TKID_CEHTEL_ID_op:
		{
			slim_pix parent_pix;
			THTMLBox *parent;
			TElementStyle style;
			slim_bool ok;

			ret = TCEHTMLPageMaker_LookUpCSSStyle(self, (TOutlineItem*)in_box, &in_box->uElement.fStyle);
			if (ret != SLIM_E_OK) {
				break;
			}
			TElementStyle_Initialize(&style, THTMLPageMaker_ElementStyleClass(self));
			THTMLPageMaker_PrepareElementStyle(self, in_pix, in_box, &style);
			parent_pix = TPageMaker_ParentItem(self, in_pix);
			parent = TPageMaker_LockItem(self, parent_pix);
			ok = TCEHTMLPageMaker_OpenOp(self, parent_pix, parent, &self->fBase.fBeforeThis, in_pix, in_box, &style);
			TPageMaker_UnlockItem(self, parent_pix);
			TElementStyle_Tidy(&style, THTMLPageMaker_ElementStyleClass(self));
			ret = ok ? SLIM_E_OK : SLIM_E_NOMEM;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	return ret;
}

slim_int
TCEHTMLPageMaker_FormatCloseElement(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	slim_int ret = SLIM_E_OK;
	slim_bool ok;
	THTMLElementInfo *info;

	SLIM_ENTER(TCEHTMLPageMaker_FormatCloseElement);

	info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);

	if (!CEHTMLUtil_IsCEHTMLElementID(info->fBase.fID)) {
		return THTMLPageMaker_FormatCloseElement(self, in_pix, in_box);
	}
	if (!CEHTMLUtil_IsCEHTMLContent(self->fBase.fNetDoc->fContent, TPageMaker_PageOutline(self))) {
		return THTMLPageMaker_FormatCloseElement(self, in_pix, in_box);
	}

	switch (info->fBase.fID) {
	case SLIM_TKID_CEHTEL_ID_op:
		{
			THTMLPageMakerProgressState *state = self->fCurrentState;

			self->fBase.fBeforeThis.fElementPix = slim_pix_nil;
			if (state->fPartialStartPix && TPageMaker_ParentItem(self, state->fPartialStartPix) == TPageMaker_ParentItem(self, in_pix))
				self->fBase.fBeforeThis.fElementPix = THTMLPageMaker_CalcNextEditorPix(self, state->fPartialEndPix);
			state->fPseudoA = SLIM_CSS_PSEUDO_NONE;
			if (in_box->uElement.fBase.fEditorElement != slim_pix_nil) {
				ok = TPageEditor_AppendCloseElement(TPageMaker_PageEditor(self), &self->fBase.fBeforeThis,
					in_box->uElement.fBase.fEditorElement);
				ret = ok ? SLIM_E_OK : SLIM_E_GENERIC;
			}
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	return ret;
}

slim_bool
CEHTMLUtil_PluginSetFocus(slim_opaque in_instance)
{
	TNSPlugin_Instance *plugin_instance;
	TEditorItem_Element *element;
	TPageEditor *editor;
	slim_pix element_pix, event_target_pix;

	plugin_instance = ((NPP)in_instance)->ndata;

	element_pix = TNSPlugin_ElementPix(plugin_instance->fNSPlugin, plugin_instance->fNPInstancePix, &editor);
	if (element_pix == slim_pix_nil) {
		return slim_false;
	}

	element = TPageEditor_LocateItem(editor, element_pix);
	event_target_pix = element->fEventTarget;
	TPageEditor_UnlocateItem(editor, element_pix);
	return TBrowserWindow_SetFocus(editor->fPane->fBrowserWindow, editor->fPane, event_target_pix);
}

