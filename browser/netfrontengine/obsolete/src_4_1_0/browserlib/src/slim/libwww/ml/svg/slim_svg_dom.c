/*
	slim_svg_dom.c
	Copyright(c) 2004-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#include <slim/private/www/ml/svg/svgdom.h>
#include <slim/private/www/ml/svg/svgdgen.h>
#include <slim/private/www/ml/svg/svgkw.h>
#include <slim/private/www/ml/svg/markupc.h>
#include <slim/private/www/ml/svg/svgda.h>

#ifdef SLIM_CONFIG_USE_SVG
#ifdef SLIM_CONFIG_SVG_USE_DOM

#define SLIM_SVG_XMLNS_STRING SLIM_T("http://www.w3.org/2000/svg")

/* listener related */
#define TSVGListenerItem_IsDOMEqual(self, lang, eid, objtype, obj)  (((self)->fType == SLIM_SVG_LISTENER_TYPE_DOM) && \
																	   ((self)->u.DOM.fLang == (lang)) && \
																	   ((self)->u.DOM.fHandleTypeID == (eid)) && \
																	   ((self)->u.DOM.fObjType == (objtype)) && \
																	   ((self)->u.DOM.fObject == (obj)))

#define TSVGListenerItem_IsSameLang(item, lang) (((item)->fType == SLIM_SVG_LISTENER_TYPE_DOM) && ((item)->u.DOM.fLang == (lang))) 
#define TSVGListenerItem_IsJSListener(item) (TSVGListenerItem_IsSameLang((item),  SLIM_SVG_DOM_LISTENER_JS)) 
static void TSVGListenerItem_FinalizeJSItem(TSVGListenerItem *self, slim_opaque in_user_arg);

static slim_int
slim_svg_compute_dom_err(slim_int in_err)
{
	switch(in_err){
	case SLIM_SVG_E_DOM_SUCCESS:
		return SLIM_E_OK;
		break;
	case SLIM_SVG_E_DOM_NOMEM:
		return SLIM_E_NOMEM;
		break;
	case SLIM_SVG_E_DOM_YIELD:
		return SLIM_SVG_E_YIELD;
		break;
	case SLIM_SVG_E_DOM_GENERIC:
		return SLIM_E_GENERIC;
		break;
	case SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR:
		return SLIM_E_GENERIC;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
		break;
	}
}


slim_pix
TSVGListenerBag_FindSameDOMItem(TSVGListenerBag *self, slim_pix in_root_pix, slim_int in_lang, slim_int in_event_id, slim_int in_obj_type, slim_opaque in_obj)
{
	slim_pix pix;
	TSVGListenerItem *item;
	if (slim_pix_nil == in_root_pix)
		return slim_pix_nil;
	pix = TSVGListenerBag_FirstItem(self, in_root_pix);
	while (pix){
		item = TSVGListenerBag_LockItem(self, pix);
		if (TSVGListenerItem_IsDOMEqual(item, in_lang, in_event_id, in_obj_type, in_obj)){
			TSVGListenerBag_UnlockItem(self, pix);
			return pix;
		}
		TSVGListenerBag_UnlockItem(self, pix);
		pix = TSVGListenerBag_NextItem(self, pix);
	}
	return slim_false;
}

static slim_int
TSVGListenerBag_AppendDOMItem(TSVGListenerBag *self, TSVGDocument *in_doc, slim_pix in_elem_pix, slim_int in_lang, slim_int in_event_id, slim_int in_obj_type, slim_opaque in_obj, slim_pix *out_pix)
{
	slim_pix pix;
	TSVGListenerItem *item;

	*out_pix = slim_pix_nil;

	pix = TSVGListenerBag_FindSameDOMItem(self, TSVGDocument_BoxListener(in_doc, in_elem_pix), in_lang, in_event_id, in_obj_type, in_obj);
	if (pix != slim_pix_nil){
		*out_pix = pix;
		return SLIM_SVG_E_DOM_SAME_LISTENER;
	}

	pix = TSVGListenerBag_AppendItem(self, in_doc, in_elem_pix);

	if (slim_pix_nil == pix) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}
	
	item = TSVGListenerBag_LockItem(self, pix);
	item->fType = SLIM_SVG_LISTENER_TYPE_DOM;
	TSVGScope_Set(&(item->fOwner), SVGDocument_Handle(in_doc), in_elem_pix);
	item->u.DOM.fLang = in_lang;
	item->u.DOM.fHandleTypeID = in_event_id;
	item->u.DOM.fObjType = in_obj_type;
	item->u.DOM.fObject = in_obj;
	TSVGListenerBag_UnlockItem(self, pix);

	*out_pix = pix;
	return SLIM_SVG_E_DOM_SUCCESS;
}


static slim_bool
TSVGListenerBag_RemoveDOMEventListener(TSVGListenerBag *self, TSVGDocument *in_doc, slim_pix in_elem_pix, slim_int in_lang, slim_int in_event_id, slim_int in_obj_type, slim_opaque in_obj, TSVGListenerItem_DOMFinalizeProc in_proc, slim_opaque in_user_arg)
{
	slim_pix listn_pix;
	TSVGBox *box;
	TSVGListenerItem *item;
	slim_bool found = slim_false;

	box = TSVGDocument_LockBox(in_doc, in_elem_pix);
	if (TSVGBox_TypeID(box) != SLIM_OUTLINE_TYPEID_ELEMENT ||
		slim_pix_nil == TSVGBox_Listener(box)){
		TSVGDocument_UnlockBox(in_doc, in_elem_pix);
		return slim_false;
	}
	listn_pix = TSVGListenerBag_FirstItem(self, TSVGBox_Listener(box));
	while (listn_pix){
		item = TSVGListenerBag_LockItem(self, listn_pix);
		if (TSVGListenerItem_IsDOMEqual(item, in_lang, in_event_id, in_obj_type, in_obj)){
			found = slim_true;
			/* this depend on JS */
			(*in_proc)(item, in_user_arg);
			TSVGListenerBag_UnlockItem(self, listn_pix);
			TSVGListenerBag_DeleteItem(self, listn_pix);
			break;
		}
			

		TSVGListenerBag_UnlockItem(self, listn_pix);
		listn_pix = TSVGListenerBag_NextItem(self, listn_pix);
	}
	if (found) {
		if( slim_pix_nil == TSVGListenerBag_FirstItem(self, TSVGBox_Listener(box))){ /* no child */
			TSVGListenerBag_DeleteItem(self, TSVGBox_Listener(box));
			TSVGBox_SetListener(box, slim_pix_nil);
		}
	}
	TSVGDocument_UnlockBox(in_doc, in_elem_pix);
	return found;
}

static void
SVGBoundQueue_TidyItem(TMessageQueue* self, TMessageItem* in_item)
{
	TSVGBoundMsg *msg;
	msg = (TSVGBoundMsg *)in_item;

	if (in_item->fType == SLIM_SVG_BOUND_MSG_ALERT) {
		TString_Delete(msg->fArg.uAlert.fMessage);
	}
}


SLIM_ROM TMessageQueueClass cSlim_SVG_BoundMsgQueueClass
= { sizeof(TSVGBoundMsg), SVGBoundQueue_TidyItem };

static slim_bool
TSVGBoundQueue_Post_beginElementAt(TMessageQueue *self, slim_pix in_pix, slim_int in_offset)
{
	TSVGBoundMsg msg;

	msg.fBase.fType = SLIM_SVG_BOUND_MSG_BEGINELEMAT;
	msg.fArg.uBegin.fOffset = in_offset;
	msg.fArg.uBegin.fItem = in_pix;
	return TMessageQueue_Post(self, &msg.fBase);
}

static slim_bool
TSVGBoundQueue_Post_endElementAt(TMessageQueue *self, slim_pix in_pix, slim_int in_offset)
{
	TSVGBoundMsg msg;

	msg.fBase.fType = SLIM_SVG_BOUND_MSG_ENDELEMAT;
	msg.fArg.uBegin.fOffset = in_offset;
	msg.fArg.uBegin.fItem = in_pix;
	return TMessageQueue_Post(self, &msg.fBase);
}

static slim_bool
TSVGBoundQueue_Post_Msg(TMessageQueue *self, slim_pix in_pix, slim_int in_type)
{
	TSVGBoundMsg msg;

	msg.fBase.fType = in_type;
	msg.fItem = in_pix;
	return TMessageQueue_Post(self, &msg.fBase);
}

static slim_bool
TSVGBoundQueue_Post_appendChild(TMessageQueue *self, slim_pix in_pix, slim_pix in_child)
{
	TSVGBoundMsg msg;

	msg.fBase.fType = SLIM_SVG_BOUND_MSG_APPENDCHILD;
	msg.fItem = in_pix;
	msg.fArg.uAppend.fChild = in_child;
	return TMessageQueue_Post(self, &msg.fBase);
}

static slim_bool
TSVGBoundQueue_Post_insertBefore(TMessageQueue *self, slim_pix in_pix, slim_pix in_child, slim_pix in_ref_child)
{
	TSVGBoundMsg msg;

	msg.fBase.fType = SLIM_SVG_BOUND_MSG_INSERTBEFORE;
	msg.fItem = in_pix;
	msg.fArg.uInsert.fChild = in_child;
	msg.fArg.uInsert.fRefChild = in_ref_child;
	return TMessageQueue_Post(self, &msg.fBase);
}

static slim_bool
TSVGBoundQueue_Post_setCurrentTime(TMessageQueue *self, slim_pix in_pix, slim_fxp in_time)
{
	TSVGBoundMsg msg;

	msg.fBase.fType = SLIM_SVG_BOUND_MSG_SETCURRENTTIME;
	msg.fArg.uSetCurrentTime.fTime = in_time;
	return TMessageQueue_Post(self, &msg.fBase);
}

static slim_bool
TSVGBoundQueue_Post_getScreenCTM(TMessageQueue *self, slim_pix in_pix)
{
	TSVGBoundMsg msg;

	msg.fBase.fType = SLIM_SVG_BOUND_MSG_GETSCREENCTM;
	msg.fItem = in_pix;
	return TMessageQueue_Post(self, &msg.fBase);
}

static slim_bool
TSVGBoundQueue_Post_RenderedElement(TMessageQueue *self, slim_int in_x, slim_int in_y)
{
	TSVGBoundMsg msg;

	msg.fBase.fType = SLIM_SVG_BOUND_MSG_RENDEREDELEMENT;
	msg.fArg.uRenderedElement.fX = in_x;
	msg.fArg.uRenderedElement.fY = in_y;
	return TMessageQueue_Post(self, &msg.fBase);
}

static slim_bool
TSVGBoundQueue_Post_setCurrentScale(TMessageQueue *self, slim_pix in_pix, slim_fxp in_scale)
{
	TSVGBoundMsg msg;

	msg.fBase.fType = SLIM_SVG_BOUND_MSG_SETCURRENTSCALE;
	msg.fArg.uSetCurrentScale.fScale = in_scale;
	return TMessageQueue_Post(self, &msg.fBase);
}

static slim_bool
TSVGBoundQueue_Post_setCurrentRotate(TMessageQueue *self, slim_pix in_pix, slim_fxp in_rotate)
{
	TSVGBoundMsg msg;

	msg.fBase.fType = SLIM_SVG_BOUND_MSG_SETCURRENTROTATE;
	msg.fArg.uSetCurrentRotate.fRotate = in_rotate;
	return TMessageQueue_Post(self, &msg.fBase);
}

static slim_bool
TSVGBoundQueue_Post_setTrait(TMessageQueue *self, slim_pix in_pix)
{
	TSVGBoundMsg msg;

	msg.fBase.fType = SLIM_SVG_BOUND_MSG_SETTRAIT;
	msg.fItem = in_pix;
	return TMessageQueue_Post(self, &msg.fBase);
}

static slim_bool
TSVGBoundQueue_Post_setTraitText(TMessageQueue *self, slim_pix in_pix)
{
	TSVGBoundMsg msg;

	msg.fBase.fType = SLIM_SVG_BOUND_MSG_SETTRAITTEXT;
	msg.fItem = in_pix;
	return TMessageQueue_Post(self, &msg.fBase);
}

static slim_bool
TSVGBoundQueue_Post_alert(TMessageQueue *self, slim_char *in_s, slim_int in_s_len)
{
	TSVGBoundMsg msg;

	msg.fBase.fType = SLIM_SVG_BOUND_MSG_ALERT;
	msg.fItem = slim_pix_nil;
	msg.fArg.uAlert.fMessage = String_NewSS(in_s,in_s_len);
	if (slim_nil == msg.fArg.uAlert.fMessage) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	return TMessageQueue_Post(self, &msg.fBase);
}

#define TSVGBoundQueue_Post_getScreenBBox(self, pix) TSVGBoundQueue_Post_Msg((self), (pix), SLIM_SVG_BOUND_MSG_GETSCREENBBOX)
#define TSVGBoundQueue_Post_getBBox(self, pix) TSVGBoundQueue_Post_Msg((self), (pix), SLIM_SVG_BOUND_MSG_GETBBOX)
#define TSVGBoundQueue_Post_getCurrentTime(self, pix) TSVGBoundQueue_Post_Msg((self), (pix), SLIM_SVG_BOUND_MSG_GETCURRENTTIME)
#define TSVGBoundQueue_Post_animationsPaused(self, pix) TSVGBoundQueue_Post_Msg((self), (pix), SLIM_SVG_BOUND_MSG_ANIMATIONSPAUSED)

static slim_int TSVGListenerBag_AppendDOMItem(TSVGListenerBag *self, TSVGDocument *in_doc, slim_pix in_elem_pix, slim_int in_lang, slim_int in_event_id, slim_int in_obj_type, slim_opaque in_obj, slim_pix *out_pix);

static slim_int
TSVGBound_BoxElementID(TSVGBound *self, slim_pix in_bpix)
{
	return TSVGDocument_BoxElementID(TSVGBound_Document(self), in_bpix);
}

slim_bool
TSVGBound_Initialize(TSVGBound *self, TSVGDocument *in_doc, TSVGListenerBag *in_bag, TTree *in_allocator)
{
	slim_bool ret;
	self->fDocument = in_doc;
	self->fModified = slim_false;
	self->fListener = in_bag;
	self->fReplyState = SLIM_SVG_BOUND_REPLY_NORMAL;
	ret = TSideEffectUpdate_Initialize(&self->fUpdate, in_doc);
	if (!ret){
		return slim_false;
	}
	ret = TMessageQueue_Initialize((TMessageQueueClass*)&cSlim_SVG_BoundMsgQueueClass, &self->fQueue, in_allocator);
	if (!ret){
		TSideEffectUpdate_Finalize(&self->fUpdate);
		return slim_false;
	}
	return slim_true;
}

void
TSVGBound_Finalize(TSVGBound *self)
{
	TMessageQueue_Finalize(&self->fQueue);
	TSideEffectUpdate_Finalize(&self->fUpdate);
}

slim_int
TSVGBound_Document_getElementByIdSS(TSVGBound *self, slim_char *in_s, slim_int in_len, slim_pix *out_pix)
{
	slim_pix pix;

	pix = TSVGDocument_FindElementByID(TSVGBound_Document(self), in_s, in_len);
	*out_pix = pix;
	return SLIM_SVG_E_DOM_SUCCESS;
}

slim_int
TSVGBound_Document_documentElement(TSVGBound *self, slim_pix *out_pix)
{
	TPageOutline *outline;
	TSVGBox *box;
	slim_pix pix;
	*out_pix = slim_pix_nil; /* not found */
	outline = TSVGDocument_Outline(TSVGBound_Document(self));
	pix = TPageOutline_Root(outline);
	if(slim_pix_nil == pix){
		return SLIM_SVG_E_DOM_SUCCESS;
	}
	pix = TPageOutline_FirstChild(outline, pix);
	box = TPageOutline_LockItem(outline, pix);
	if ((TSVGBox_TypeID(box)  == SLIM_OUTLINE_TYPEID_ELEMENT) && (TSVGBox_ElementID(box) == SLIM_TKID_SVGEL_svg))
		*out_pix = pix;
	TPageOutline_UnlockItem(outline, pix);
	return SLIM_SVG_E_DOM_SUCCESS;
}

slim_int
TSVGBound_Document_createElementNSSS(TSVGBound *self, slim_char *in_s_0, slim_int in_len_0, slim_char *in_s_1, slim_int in_len_1, slim_pix *out_pix)
{
	slim_int err;

	err = TSVGDocument_NewElement(TSVGBound_Document(self), in_s_0, in_len_0, in_s_1, in_len_1, out_pix);
	if (SLIM_E_OK != err) {
		/*  TODO: convert SLIM error to JS error */
		SLIM_SVG_TRACE();
		return err;
	}

	SLIM_ASSERT(*out_pix);
	return SLIM_SVG_E_DOM_SUCCESS;
}

slim_int
TSVGBound_ElementTimeControl_beginElementAt(TSVGBound *self, slim_pix in_elem_pix, slim_fxp in_offset)
{
	slim_int offsetmsec;
	slim_bool bret;
	TMessageQueue *queue = TSVGBound_MessageQueue(self);

	/* ugh! overflow! */
	SLIM_FXP_IMULDIV_SAFE(in_offset, in_offset, 1000, 1);
	offsetmsec = SLIM_FXP_INT(in_offset);

	bret = TSVGBoundQueue_Post_beginElementAt(queue, in_elem_pix, offsetmsec);
	if (!bret) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}
	return SLIM_SVG_E_DOM_SUCCESS;
}

slim_int
TSVGBound_ElementTimeControl_beginElement(TSVGBound *self, slim_pix in_elem_pix)
{
	return TSVGBound_ElementTimeControl_beginElementAt(self, in_elem_pix, cSlim_fxp_zero);
}

/* almost the same as TSVGBound_ElementTimeControl_beginElementAt */
slim_int
TSVGBound_ElementTimeControl_endElementAt(TSVGBound *self, slim_pix in_elem_pix, slim_fxp in_offset)
{
	slim_int offsetmsec;
	slim_bool bret;
	TMessageQueue *queue = TSVGBound_MessageQueue(self);

	/* ugh! overflow! */
	SLIM_FXP_IMULDIV_SAFE(in_offset, in_offset, 1000, 1);
	offsetmsec = SLIM_FXP_INT(in_offset);

	bret = TSVGBoundQueue_Post_endElementAt(queue, in_elem_pix, offsetmsec);
	if (!bret) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}
	return SLIM_SVG_E_DOM_SUCCESS;
}

slim_int
TSVGBound_ElementTimeControl_endElement(TSVGBound *self, slim_pix in_elem_pix)
{
	return TSVGBound_ElementTimeControl_endElementAt(self, in_elem_pix, cSlim_fxp_zero);
}

#include "slim_svg_dom_switchs.inl"
#include "slim_svg_dom_attr_switchs.inl"

static slim_int
TSVGBound_InitNameIDAttr(TSVGBound *self, slim_pix in_outline_pix, slim_split_ss *in_name, TOutlineNameID *out_nameid)
{
	TxxMLInfo *ml_info;
	TxxMLAttrInfo *attr_info;
	TOutlineItem *item;
	TxxMLSchemaStore *schema_store;
	TSVGDocument *doc;
	TPageOutline *outline;

	doc = TSVGBound_Document(self);
	outline = TSVGDocument_Outline(doc);

	item = TPageOutline_LocateItem(outline, in_outline_pix);
	SLIM_ASSERT(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT);
	ml_info = item->uElement.fNameID.fxxMLInfo;
	TPageOutline_UnlocateItem(outline, in_outline_pix);

	attr_info = TxxMLSchema_FindAttrByIDSS(ml_info->fDefaultSchema, SLIM_TKID_xxMLEL_ANON, in_name->s, in_name->len);
	schema_store = outline->fClass->fSchemaStore;
	if (attr_info == slim_nil || attr_info->fBase.fID == SLIM_TKID_HTAT_UNKNOWN) {
		if (!TOutlineNameID_FS_Init(out_nameid, &schema_store->fAnonInfo, in_name->s, in_name->len)) {
			return SLIM_E_NOMEM;
		}
	} else {
		TOutlineNameID_TK_Init(out_nameid, ml_info, &attr_info->fBase);
	}
	return SLIM_E_OK;
}

static slim_int
TSVGBound_TraitAccess_setTraitAttr(TSVGBound *self, slim_pix in_bpix, slim_char *in_name, slim_int in_name_len, slim_char *in_val, slim_int in_val_len)
{
	TOutlineAttrItem *attr_item;
	slim_int flag = SLIM_FLAG_NONE;
	slim_pix index, attr_pix;
	TSVGDocument *doc;
	TOutlineNameID attr_id;
	slim_bool ok;
	slim_int err;
	TSVGBox *box;
	slim_split_ss ss;
		
	doc = TSVGBound_Document(self);
	box   = TSVGDocument_LockBox(doc, in_bpix);
	attr_pix = TSVGBox_AttrPix(box);

	index = TSVGDocument_FindAttribute(doc, attr_pix, in_name, in_name_len, slim_nil, slim_nil);
	TSVGDocument_UnlockBox(doc, in_bpix);

	if (index != slim_pix_nil) {
		attr_item = TPageOutline_LockItem(TSVGDocument_Outline(doc), index);
		ok = TOutlineAttrItem_Replace(attr_item, TSVGDocument_Outline(doc), in_val, in_val_len);
		TPageOutline_UnlockItem(TSVGDocument_Outline(doc), index);
	} else {
		SLIM_SPLIT_SS_SET(ss, in_name, in_name_len);
		err = TSVGBound_InitNameIDAttr(self, in_bpix, &ss, &attr_id);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			SLIM_ASSERT(SLIM_E_NOMEM == err);
			return err;
		}

		ok = TPageOutline_AppendAttributeNS(TSVGDocument_Outline(doc), in_bpix, attr_pix, slim_nil, slim_nil, &attr_id, in_val, in_val_len, flag);
	}
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}


	return SLIM_E_OK;
}

static slim_bool
SVGBound_FloatValueIsValid(slim_int in_attr_id, slim_fxp in_val)
{
	switch (in_attr_id) {
	case SLIM_TKID_SVGAT_audio_level:
	case SLIM_TKID_SVGAT_fill_opacity:
	case SLIM_TKID_SVGAT_offset:
	case SLIM_TKID_SVGAT_opacity:
	case SLIM_TKID_SVGAT_solid_opacity:
	case SLIM_TKID_SVGAT_stop_opacity:
	case SLIM_TKID_SVGAT_stroke_opacity:
	case SLIM_TKID_SVGAT_viewport_fill_opacity:
		if (SLIM_FXP_GE(in_val, cSlim_fxp_zero) && SLIM_FXP_LE(in_val, cSlim_fxp_one)) {
			return slim_true;
		} else {
			return slim_false;
		}
	case SLIM_TKID_SVGAT_font_size:
	case SLIM_TKID_SVGAT_height:
	case SLIM_TKID_SVGAT_r:
	case SLIM_TKID_SVGAT_rx:
	case SLIM_TKID_SVGAT_ry:
	case SLIM_TKID_SVGAT_snapshotTime:
	case SLIM_TKID_SVGAT_stroke_width:
	case SLIM_TKID_SVGAT_width:
		if (SLIM_FXP_GE(in_val, cSlim_fxp_zero)) {
			return slim_true;
		} else {
			return slim_false;
		}
	case SLIM_TKID_SVGAT_stroke_miterlimit:
		if (SLIM_FXP_GE(in_val, cSlim_fxp_one)) {
			return slim_true;
		} else {
			return slim_false;
		}
	default:
		return slim_true; /* other float traits don't have limitation about their values */
	}
}

slim_int
TSVGBound_TraitAccess_setFloatTrait(TSVGBound *self, slim_pix in_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_fxp in_val)
{
	slim_int iret, elem_id;
	TSVGAttributeInfo *attrinfo;
	TString str;
	TStringFormatCookie cookie;
	slim_bool ok;
	slim_char *fxp_val;
	slim_int fxp_val_len;
	TMessageQueue *queue;
	TSVGIgnoreCount ignore;
	slim_fxp fxp_int_part;
	slim_int frac_part, frac;
	TSVGBox *box;

	SLIM_ASSERT(slim_pix_nil != in_pix);

	attrinfo = SVGAttributeInfo_CaseFindSS(in_attr_name, in_attr_len);
	if (!attrinfo) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	}

	elem_id = TSVGBound_BoxElementID(self, in_pix);

	if (!SVGBound_IsTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	} else if (!SVGBound_IsFloatTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
	}

	if (!SVGBound_FloatValueIsValid(attrinfo->fBase.fID, in_val)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_INVALID_ACCESS_ERR;
	}

	str = String_NewSS(SLIM_T(""), 0);
	if (!str) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}

	TString_ContinueFormat(str, &cookie, 0);
	ok = TString_FormatInt(str, &cookie, SLIM_FXP_INT(in_val));
	if (!ok) {
		SLIM_SVG_TRACE();
		goto string_format_err;
	}

	if (!SLIM_FXP_IS_INT(in_val)) {
		ok = TString_FormatChar(str, &cookie, SLIM_C('.'));
		if (!ok) {
			SLIM_SVG_TRACE();
			goto string_format_err;
		}
		SLIM_FXP_FLOOR(fxp_int_part, in_val);
		frac_part = SLIM_FXP_FRAC(in_val) - SLIM_FXP_FRAC(fxp_int_part);
		frac = (frac_part * 10000) / 256;
		ok = TString_FormatInt(str, &cookie, frac);
		if (!ok) {
			SLIM_SVG_TRACE();
			goto string_format_err;
		}
	}

	TString_EndFormat(str, &cookie);
	fxp_val = TString_Lock(str);
	fxp_val_len = TString_Length(str);
	iret = TSVGBound_TraitAccess_setTraitAttr(self, in_pix, in_attr_name, in_attr_len, fxp_val, fxp_val_len);
	TString_Unlock(str);
	TString_Delete(str);
	if (SLIM_E_OK != iret) {
		SLIM_SVG_TRACE();
		SLIM_ASSERT(SLIM_E_NOMEM == iret);
		return SLIM_SVG_E_DOM_NOMEM;
	}
	box = TSVGDocument_LockBox(TSVGBound_Document(self), in_pix);
	iret = TSVGDocument_BoxSVGInit_Build(TSVGBound_Document(self), box, &ignore);
	TSVGDocument_UnlockBox(TSVGBound_Document(self), in_pix);
	SLIM_ASSERT(iret == SLIM_E_OK);

	queue = TSVGBound_MessageQueue(self);
	ok = TSVGBoundQueue_Post_setTrait(queue, in_pix);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}

	return SLIM_SVG_E_DOM_SUCCESS;

string_format_err:
	TString_EndFormat(str, &cookie);
	TString_Delete(str);
	return SLIM_SVG_E_DOM_NOMEM;
}

slim_int
TSVGBound_TraitAccess_getFloatTrait(TSVGBound *self, slim_pix in_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_fxp *out_fxp)
{
	slim_int elem_id;
	slim_int iret;
	TSVGValue val;
	TSVGAttributeInfo *attrinfo;
	slim_bool ok;
	slim_pix pix, root;
	TSVGBox *box;

	attrinfo = SVGAttributeInfo_CaseFindSS(in_attr_name, in_attr_len);
	if (!attrinfo) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	}

	elem_id = TSVGBound_BoxElementID(self, in_pix);

	if (!SVGBound_IsTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	} else if (!SVGBound_IsFloatTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
	}

	if (elem_id == SLIM_TKID_SVGEL_text && (attrinfo->fBase.fID == SLIM_TKID_SVGAT_x || attrinfo->fBase.fID == SLIM_TKID_SVGAT_y)){
		TSVGBox *target_box;
		TSVGDocument *doc;

		doc = TSVGBound_Document(self);
		target_box = TSVGDocument_LockBox(doc, in_pix);
		if (attrinfo->fBase.fID == SLIM_TKID_SVGAT_x) {
			TTextPosition_XAt(&target_box->uText.fPosition, TSVGDocument_CodeClass(doc), 0, out_fxp);
		} else {
			TTextPosition_YAt(&target_box->uText.fPosition, TSVGDocument_CodeClass(doc), 0, out_fxp);
		}
		TSVGDocument_UnlockBox(doc, in_pix);
	} else {
		pix = in_pix;
		root = TSVGDocument_Root(TSVGBound_Document(self));
		while (root != pix) {
			box = TSVGDocument_LockBox(TSVGBound_Document(self), pix);
			ok = TSVGDocument_IsInherit(TSVGBound_Document(self), box, attrinfo->fBase.fID);
			TSVGDocument_UnlockBox(TSVGBound_Document(self), pix);
			if (!ok) {
				break;
			}
			pix = TSVGDocument_ParentItem(TSVGBound_Document(self), pix);
		}

		if (root == pix) {
			box = TSVGDocument_LockBox(TSVGBound_Document(self), in_pix);
			slim_svg_default_value(TSVGBox_ElementID(box), attrinfo->fBase.fID, &val);
			TSVGDocument_UnlockBox(TSVGBound_Document(self), in_pix);
		} else {
			iret = TSVGDocument_BoxOriginalValue(TSVGBound_Document(self), pix, attrinfo->fBase.fID, &val);
			SLIM_ASSERT(iret == SLIM_E_OK);
		}
		TFXPQuantity_Resolve(&val.uQuantity, out_fxp);
	}

	return SLIM_SVG_E_DOM_SUCCESS;
}

static void
TSVGDocument_BoxCurrentFirstTextXY(TSVGDocument *self, slim_pix in_bpix, slim_int in_attr_id, slim_fxp *out_fxp)
{
	TSVGBox* target_box;
	TSideEffectClass *secls;
	TSideEffect *se;
	TSideEffectItem *item;
	slim_pix seipix;

	SLIM_ASSERT(TSVGDocument_BoxElementID(self, in_bpix) == SLIM_TKID_SVGEL_text && (in_attr_id == SLIM_TKID_SVGAT_x || in_attr_id == SLIM_TKID_SVGAT_y));


	target_box = TSVGDocument_LockBox(self, in_bpix);
	secls = TSVGDocument_SEClass(self);
	se = &target_box->uElement.fSideEffect;
	seipix = TSideEffect_LookUpSEItem(secls, se, SideEffect_ItemType(TSVGBox_ElementID(target_box), in_attr_id), in_attr_id);
	/*
	  why is this function's behaviour different?
	seipix = TSVGDocument_LookUpSEItem(self, target_box, in_attr_id);
	  */
	if (seipix) {
		item = TSideEffect_LockItem(secls, se, seipix);
		if (in_attr_id == SLIM_TKID_SVGAT_x) {
			TTextPosition_XAt(&item->uText.fCurrent, TSVGDocument_CodeClass(self), 0, out_fxp);
		} else {
			TTextPosition_YAt(&item->uText.fCurrent, TSVGDocument_CodeClass(self), 0, out_fxp);
		}
		TSideEffect_UnlockItem(secls, se, seipix);
	} else {
		if (in_attr_id == SLIM_TKID_SVGAT_x) {
			TTextPosition_XAt(&target_box->uText.fPosition, TSVGDocument_CodeClass(self), 0, out_fxp);
		} else {
			TTextPosition_YAt(&target_box->uText.fPosition, TSVGDocument_CodeClass(self), 0, out_fxp);
		}
	}

	TSVGDocument_UnlockBox(self, in_bpix);
}

slim_int
TSVGBound_TraitAccess_getFloatPresentationTrait(TSVGBound *self, slim_pix in_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_fxp *out_fxp)
{
	slim_int elem_id;
	slim_int iret;
	TSVGValue val;
	TSVGAttributeInfo *attrinfo;

	attrinfo = SVGAttributeInfo_CaseFindSS(in_attr_name, in_attr_len);
	if (!attrinfo) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	}

	elem_id = TSVGBound_BoxElementID(self, in_pix);

	if (!SVGBound_IsTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	} else if (!SVGBound_IsFloatTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
	}

	if (elem_id == SLIM_TKID_SVGEL_text && (attrinfo->fBase.fID == SLIM_TKID_SVGAT_x || attrinfo->fBase.fID == SLIM_TKID_SVGAT_y)){
		TSVGDocument_BoxCurrentFirstTextXY(TSVGBound_Document(self), in_pix, attrinfo->fBase.fID, out_fxp);
	} else {
		slim_bool given;
		iret = TSVGDocument_BoxCurrentValue(TSVGBound_Document(self), in_pix, attrinfo->fBase.fID, &val, &given);
		SLIM_ASSERT(iret == SLIM_E_OK);
		TFXPQuantity_Resolve(&val.uQuantity, out_fxp);
	}

	return SLIM_SVG_E_DOM_SUCCESS;
}

static slim_bool
SVGBound_IsColorProperty(slim_int in_elem_id, slim_int in_attr_id)
{
	slim_int type = slim_svg_value_type(in_elem_id, in_attr_id);
	return ((type == SLIM_SVG_VALUE_TYPE_PAINT) || (type == SLIM_SVG_VALUE_TYPE_COLOR));
}

#define SVGBound_IsColorTrait(elem, attr) SVGBound_IsColorProperty((elem), (attr))

slim_int
TSVGBound_TraitAccess_getRGBColorTrait(TSVGBound *self, slim_pix in_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_int *out_r, slim_int *out_g, slim_int *out_b)
{
	slim_int elem_id, type, iret;
	TSVGValue val;
	TColor col;
	TSVGAttributeInfo *attrinfo;
	slim_bool ok;
	slim_pix pix, root;
	TSVGBox *box;

	attrinfo = SVGAttributeInfo_CaseFindSS(in_attr_name, in_attr_len);
	if (!attrinfo) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	}

	elem_id = TSVGBound_BoxElementID(self, in_pix);
	if (!SVGBound_IsTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	} else if (!SVGBound_IsColorTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
	}
	

	pix = in_pix;
	root = TSVGDocument_Root(TSVGBound_Document(self));
	while (root != pix) {
		box = TSVGDocument_LockBox(TSVGBound_Document(self), pix);
		ok = TSVGDocument_IsInherit(TSVGBound_Document(self), box, attrinfo->fBase.fID);
		TSVGDocument_UnlockBox(TSVGBound_Document(self), pix);
		if (!ok) {
			break;
		}
		pix = TSVGDocument_ParentItem(TSVGBound_Document(self), pix);
	}

	if (root == pix) {
		box = TSVGDocument_LockBox(TSVGBound_Document(self), in_pix);
		slim_svg_default_value(TSVGBox_ElementID(box), attrinfo->fBase.fID, &val);
		TSVGDocument_UnlockBox(TSVGBound_Document(self), in_pix);
	} else {
		iret = TSVGDocument_BoxOriginalValue(TSVGBound_Document(self), pix, attrinfo->fBase.fID, &val);
		SLIM_ASSERT(iret == SLIM_E_OK);
	}

	type = slim_svg_value_type(elem_id, attrinfo->fBase.fID);
	SLIM_ASSERT(type == SLIM_SVG_VALUE_TYPE_COLOR || type == SLIM_SVG_VALUE_TYPE_PAINT);

	col = SLIM_COLOR_BLACK;
	if(type == SLIM_SVG_VALUE_TYPE_COLOR){
		col = val.uColor;
	}else if(type == SLIM_SVG_VALUE_TYPE_PAINT){
		switch(val.uPaint.fType){
		case SLIM_SVG_PAINT_TYPE_COLOR:
			col = val.uPaint.fVal.uColor;
			break;
		case SLIM_SVG_PAINT_TYPE_CONTEXT:
			iret = TSVGDocument_BoxOriginalValue(TSVGBound_Document(self), in_pix, SLIM_TKID_SVGAT_color, &val);
			SLIM_ASSERT(iret == SLIM_E_OK);
			SLIM_ASSERT(SLIM_SVG_VALUE_TYPE_COLOR == slim_svg_value_type(elem_id, SLIM_TKID_SVGAT_color));
			col = val.uColor;
			break;
		case SLIM_SVG_PAINT_TYPE_NONE: /* see also BugMemo/222 */
		case SLIM_SVG_PAINT_TYPE_REF:
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
			break;
		default:
			SLIM_ASSERT(slim_false);
			return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
			break;
		}
	}else {
		SLIM_ASSERT(slim_false);
	}
	*out_r = SLIM_COLOR_PEEK_RED(col);
	*out_g = SLIM_COLOR_PEEK_GREEN(col);
	*out_b = SLIM_COLOR_PEEK_BLUE(col);

	return SLIM_SVG_E_DOM_SUCCESS;
}

slim_int
TSVGBound_TraitAccess_getRGBColorPresentationTrait(TSVGBound *self, slim_pix in_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_int *out_r, slim_int *out_g, slim_int *out_b)
{
	slim_int elem_id, type, iret;
	TSVGValue val;
	TColor col;
	TSVGAttributeInfo *attrinfo;
	slim_bool given;

	attrinfo = SVGAttributeInfo_CaseFindSS(in_attr_name, in_attr_len);
	if (!attrinfo) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	}

	elem_id = TSVGBound_BoxElementID(self, in_pix);
	if (!SVGBound_IsTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	} else if (!SVGBound_IsColorTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
	}

	iret = TSVGDocument_BoxCurrentValue(TSVGBound_Document(self), in_pix, attrinfo->fBase.fID, &val, &given);
	SLIM_ASSERT(iret == SLIM_E_OK);

	type = slim_svg_value_type(elem_id, attrinfo->fBase.fID);
	SLIM_ASSERT(type == SLIM_SVG_VALUE_TYPE_COLOR || type == SLIM_SVG_VALUE_TYPE_PAINT);

	col = SLIM_COLOR_BLACK;
	if(type == SLIM_SVG_VALUE_TYPE_COLOR){
		col = val.uColor;
	}else if(type == SLIM_SVG_VALUE_TYPE_PAINT){
		switch(val.uPaint.fType){
		case SLIM_SVG_PAINT_TYPE_COLOR:
			col = val.uPaint.fVal.uColor;
			break;
		case SLIM_SVG_PAINT_TYPE_CONTEXT:
			iret = TSVGDocument_BoxCurrentValue(TSVGBound_Document(self), in_pix, SLIM_TKID_SVGAT_color, &val, &given);
			SLIM_ASSERT(iret == SLIM_E_OK);
			SLIM_ASSERT(SLIM_SVG_VALUE_TYPE_COLOR == slim_svg_value_type(elem_id, SLIM_TKID_SVGAT_color));
			col = val.uColor;
			break;
		case SLIM_SVG_PAINT_TYPE_NONE: /* see also BugMemo/222 */
		case SLIM_SVG_PAINT_TYPE_REF:
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
			break;
		default:
			SLIM_ASSERT(slim_false);
			return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
			break;
		}
	}else {
		SLIM_ASSERT(slim_false);
	}
	*out_r = SLIM_COLOR_PEEK_RED(col);
	*out_g = SLIM_COLOR_PEEK_GREEN(col);
	*out_b = SLIM_COLOR_PEEK_BLUE(col);

	return SLIM_SVG_E_DOM_SUCCESS;
}

static slim_bool
SVGBound_IsRectTrait(slim_int in_elem_id, slim_int in_attr_id)
{
	return (in_elem_id == SLIM_TKID_SVGEL_svg && in_attr_id == SLIM_TKID_SVGAT_viewBox);
}

slim_int
TSVGBound_TraitAccess_getRectTrait(TSVGBound *self, slim_pix in_bpix, slim_char *in_attr_name, slim_int in_attr_len, slim_fxp *out_x, slim_fxp *out_y, slim_fxp *out_w, slim_fxp *out_h)
{
	TSVGAttributeInfo *attrinfo;
	TSVGBox* target_box;
	slim_int elem_id, iret;
	TFXPRect rect;

	attrinfo = SVGAttributeInfo_CaseFindSS(in_attr_name, in_attr_len);
	if (!attrinfo) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	}

	elem_id = TSVGBound_BoxElementID(self, in_bpix);

	if (!SVGBound_IsTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	} else if (!SVGBound_IsRectTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
	}

	TFXPRect_SetNil(&rect);
	target_box = TSVGBound_LockBox(self, in_bpix);
	iret = TSVGDocument_ReadOriginalViewbox(TSVGBound_Document(self), target_box, &rect, slim_nil);
	TSVGBound_UnlockBox(self, in_bpix);
	if (iret != SLIM_E_OK) {
		if (iret == SLIM_E_NOMEM) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOMEM;
		}
		SLIM_SVG_TRACE();
		SLIM_ASSERT(iret == SLIM_E_INVAL);
		return SLIM_SVG_E_DOM_INVALID;
	}
	
	if (TFXPRect_IsNil(&rect)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NULL;
	}

	*out_x = rect.fX;
	*out_y = rect.fY;
	*out_w = rect.fWidth;
	*out_h = rect.fHeight;
	return SLIM_SVG_E_DOM_SUCCESS;
}

slim_int
TSVGBound_TraitAccess_getRectPresentationTrait(TSVGBound *self, slim_pix in_bpix, slim_char *in_attr_name, slim_int in_attr_len, slim_fxp *out_x, slim_fxp *out_y, slim_fxp *out_w, slim_fxp *out_h)
{
	TSVGAttributeInfo *attrinfo;
	TSVGBox* target_box;
	slim_int elem_id, iret;
	TFXPRect rect;

	attrinfo = SVGAttributeInfo_CaseFindSS(in_attr_name, in_attr_len);
	if (!attrinfo) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	}

	elem_id = TSVGBound_BoxElementID(self, in_bpix);

	if (!SVGBound_IsTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	} else if (!SVGBound_IsRectTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
	}

	TFXPRect_SetNil(&rect);
	target_box = TSVGBound_LockBox(self, in_bpix);
	iret = TSVGDocument_ReadCurrentViewbox(TSVGBound_Document(self), target_box, &rect, slim_nil);
	TSVGBound_UnlockBox(self, in_bpix);
	if (iret != SLIM_E_OK) {
		if (iret == SLIM_E_NOMEM) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOMEM;
		}
		SLIM_SVG_TRACE();
		SLIM_ASSERT(iret == SLIM_E_INVAL);
		return SLIM_SVG_E_DOM_INVALID;
	}
	
	if (TFXPRect_IsNil(&rect)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NULL;
	}

	*out_x = rect.fX;
	*out_y = rect.fY;
	*out_w = rect.fWidth;
	*out_h = rect.fHeight;
	return SLIM_SVG_E_DOM_SUCCESS;
}

static slim_bool
SVGBound_IsMatrixTrait(slim_int in_elem_id, slim_int in_attr_id)
{
	return (in_attr_id == SLIM_TKID_SVGAT_transform);
}

slim_int
TSVGBound_TraitAccess_getMatrixTrait(TSVGBound *self, slim_pix in_bpix, slim_char *in_attr_name, slim_int in_attr_len, slim_fxp_h *out_a, slim_fxp_h *out_b, slim_fxp_h *out_c, slim_fxp_h *out_d, slim_fxp_h *out_e, slim_fxp_h *out_f)
{
	TSVGAttributeInfo *attrinfo;
	TSVGBox* target_box;
	slim_int elem_id, iret;
	TFXPTransform trans;

	attrinfo = SVGAttributeInfo_CaseFindSS(in_attr_name, in_attr_len);
	if (!attrinfo) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	}

	elem_id = TSVGBound_BoxElementID(self, in_bpix);

	if (!SVGBound_IsTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	} else if (!SVGBound_IsMatrixTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
	}

	target_box = TSVGBound_LockBox(self, in_bpix);
 	iret = TSVGDocument_ReadOriginalTransform(TSVGBound_Document(self), target_box, &trans);
	TSVGBound_UnlockBox(self, in_bpix);
	if (iret != SLIM_E_OK){
		if (iret == SLIM_E_NOMEM){
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOMEM;
		}
		SLIM_SVG_TRACE();
		SLIM_ASSERT(iret == SLIM_E_INVAL);
		TFXPTransform_SetIdentity(&trans);
	}

	*out_a = trans.fValues[0];
	*out_b = trans.fValues[3];
	*out_c = trans.fValues[1];
	*out_d = trans.fValues[4];
	*out_e = trans.fValues[2];
	*out_f = trans.fValues[5];
	
	return SLIM_SVG_E_DOM_SUCCESS;
}

slim_int
TSVGBound_TraitAccess_getMatrixPresentationTrait(TSVGBound *self, slim_pix in_bpix, slim_char *in_attr_name, slim_int in_attr_len, slim_fxp_h *out_a, slim_fxp_h *out_b, slim_fxp_h *out_c, slim_fxp_h *out_d, slim_fxp_h *out_e, slim_fxp_h *out_f)
{
	TSVGAttributeInfo *attrinfo;
	TSVGBox* target_box;
	slim_int elem_id, iret;
	TFXPTransform trans;

	attrinfo = SVGAttributeInfo_CaseFindSS(in_attr_name, in_attr_len);
	if (!attrinfo) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	}

	elem_id = TSVGBound_BoxElementID(self, in_bpix);

	if (!SVGBound_IsTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	} else if (!SVGBound_IsMatrixTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
	}

	target_box = TSVGBound_LockBox(self, in_bpix);
 	iret = TSVGDocument_ReadCurrentTransform(TSVGBound_Document(self), target_box, &trans);
	TSVGBound_UnlockBox(self, in_bpix);
	if (iret != SLIM_E_OK){
		if (iret == SLIM_E_NOMEM){
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOMEM;
		}
		SLIM_SVG_TRACE();
		SLIM_ASSERT(iret == SLIM_E_INVAL);
		TFXPTransform_SetIdentity(&trans);
	}

	*out_a = trans.fValues[0];
	*out_b = trans.fValues[3];
	*out_c = trans.fValues[1];
	*out_d = trans.fValues[4];
	*out_e = trans.fValues[2];
	*out_f = trans.fValues[5];
	
	return SLIM_SVG_E_DOM_SUCCESS;
}

static slim_bool
SVGBound_IsPathTrait(slim_int in_elem_id, slim_int in_attr_id)
{
	/*  animateMotion is not supported. */
	return (in_elem_id == SLIM_TKID_SVGEL_path && in_attr_id == SLIM_TKID_SVGAT_d);
}

slim_int
TSVGBound_TraitAccess_getPathTrait(TSVGBound *self, slim_pix in_bpix, slim_char *in_attr_name, slim_int in_attr_len, TSVGPath *out_path)
{
	slim_int err;
	slim_int elem_id;
	TSVGAttributeInfo *attrinfo;
	TSVGBox* target_box;
	TFXPCode code;

	attrinfo = SVGAttributeInfo_CaseFindSS(in_attr_name, in_attr_len);
	if (!attrinfo) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	}

	elem_id = TSVGBound_BoxElementID(self, in_bpix);

	if (!SVGBound_IsTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	} else if (!SVGBound_IsPathTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
	}

	target_box = TSVGBound_LockBox(self, in_bpix);
	err = TSVGDocument_GetAttrs_Path(TSVGBound_Document(self), target_box, &code);
	TSVGBound_UnlockBox(self, in_bpix);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_GENERIC;
	}

	out_path->fClass = TSVGDocument_CodeClass(TSVGBound_Document(self));
	err = FXPCode_Normalization(out_path->fClass, &code, out_path->fClass, &(out_path->fCode));
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}
	FXPCode_ReuseFreeList(out_path->fClass, &(out_path->fCode));
	
	return SLIM_SVG_E_DOM_SUCCESS;
}

slim_int
TSVGBound_TraitAccess_setRGBColorTrait(TSVGBound *self, slim_pix in_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_int in_r, slim_int in_g, slim_int in_b)
{
	slim_int iret, elem_id;
	TSVGAttributeInfo *attrinfo;
	TString str;
	TStringFormatCookie cookie;
	TMessageQueue *queue;
	slim_char *val;
	slim_int val_len;
	slim_bool ok;

	attrinfo = SVGAttributeInfo_CaseFindSS(in_attr_name, in_attr_len);
	if (!attrinfo) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	}

	elem_id = TSVGBound_BoxElementID(self, in_pix);
	if (!SVGBound_IsTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	} else if (!SVGBound_IsColorTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
	}

	str = String_NewSS(SLIM_T(""), 0);
	if (!str) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}
	TString_ContinueFormat(str, &cookie, 0);
	ok = TString_FormatSS(str, &cookie, SLIM_T("rgb("), 4);
	if (!ok) {
		SLIM_SVG_TRACE();
		goto string_format_err;
	}
	ok = TString_FormatInt(str, &cookie, in_r);
	if (!ok) {
		SLIM_SVG_TRACE();
		goto string_format_err;
	}

	ok = TString_FormatChar(str, &cookie, SLIM_C(','));
	if (!ok) {
		SLIM_SVG_TRACE();
		goto string_format_err;
	}
	ok = TString_FormatInt(str, &cookie, in_g);
	if (!ok) {
		SLIM_SVG_TRACE();
		goto string_format_err;
	}
	ok = TString_FormatChar(str, &cookie, SLIM_C(','));
	if (!ok) {
		SLIM_SVG_TRACE();
		goto string_format_err;
	}
	ok = TString_FormatInt(str, &cookie, in_b);
	if (!ok) {
		SLIM_SVG_TRACE();
		goto string_format_err;
	}
	ok = TString_FormatChar(str, &cookie, SLIM_C(')'));
	if (!ok) {
		SLIM_SVG_TRACE();
		goto string_format_err;
	}
	val_len = TString_EndFormat(str, &cookie);

	val = TString_Lock(str);
	iret = TSVGBound_TraitAccess_setTraitAttr(self, in_pix, in_attr_name, in_attr_len, val, val_len);
	TString_Unlock(str);
	TString_Delete(str);
	if (SLIM_E_OK != iret) {
		SLIM_SVG_TRACE();
		SLIM_ASSERT(SLIM_E_NOMEM == iret);
		return SLIM_SVG_E_DOM_NOMEM;
	}

	queue = TSVGBound_MessageQueue(self);
	ok = TSVGBoundQueue_Post_setTrait(queue, in_pix);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}

	return SLIM_SVG_E_DOM_SUCCESS;

string_format_err:
	TString_EndFormat(str, &cookie);
	TString_Delete(str);
	return SLIM_SVG_E_DOM_NOMEM;
}

slim_int
TSVGBound_TraitAccess_setRectTrait(TSVGBound *self, slim_pix in_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_fxp in_x, slim_fxp in_y, slim_fxp in_w, slim_fxp in_h)
{
	slim_int iret, elem_id;
	TSVGAttributeInfo *attrinfo;
	TString str;
	TStringFormatCookie cookie;
	slim_fxp fxp_int_part;
	slim_int frac_part, frac;
	slim_bool ok;
	slim_char *val;
	slim_int val_len;
	TMessageQueue *queue;

	if (!SLIM_FXP_GEZ(in_w) || !SLIM_FXP_GEZ(in_h)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_INVALID_ACCESS_ERR; 
	}

	attrinfo = SVGAttributeInfo_CaseFindSS(in_attr_name, in_attr_len);
	if (!attrinfo) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	}

	elem_id = TSVGBound_BoxElementID(self, in_pix);

	if (!SVGBound_IsTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	} else if (!SVGBound_IsRectTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
	}

	str = String_NewSS(SLIM_T(""), 0);
	if (!str) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}

	TString_ContinueFormat(str, &cookie, 0);
	ok = TString_FormatInt(str, &cookie, SLIM_FXP_INT(in_x));
	if (!ok) {
		SLIM_SVG_TRACE();
		goto string_format_err;
	}
	if (!SLIM_FXP_IS_INT(in_x)) {
		ok = TString_FormatChar(str, &cookie, SLIM_C('.'));
		if (!ok) {
			SLIM_SVG_TRACE();
			goto string_format_err;
		}
		SLIM_FXP_FLOOR(fxp_int_part, in_x);
		frac_part = SLIM_FXP_FRAC(in_x) - SLIM_FXP_FRAC(fxp_int_part);
		frac = (frac_part * 10000) / 256;
		ok = TString_FormatInt(str, &cookie, frac);
		if (!ok) {
			SLIM_SVG_TRACE();
			goto string_format_err;
		}
	}

	ok = TString_FormatChar(str, &cookie, SLIM_C(' '));
	if (!ok) {
		SLIM_SVG_TRACE();
		goto string_format_err;
	}
	ok = TString_FormatInt(str, &cookie, SLIM_FXP_INT(in_y));
	if (!ok) {
		SLIM_SVG_TRACE();
		goto string_format_err;
	}
	if (!SLIM_FXP_IS_INT(in_y)) {
		ok = TString_FormatChar(str, &cookie, SLIM_C('.'));
		if (!ok) {
			SLIM_SVG_TRACE();
			goto string_format_err;
		}
		SLIM_FXP_FLOOR(fxp_int_part, in_y);
		frac_part = SLIM_FXP_FRAC(in_y) - SLIM_FXP_FRAC(fxp_int_part);
		frac = (frac_part * 10000) / 256;
		ok = TString_FormatInt(str, &cookie, frac);
		if (!ok) {
			SLIM_SVG_TRACE();
			goto string_format_err;
		}
	}

	ok = TString_FormatChar(str, &cookie, SLIM_C(' '));
	if (!ok) {
		SLIM_SVG_TRACE();
		goto string_format_err;
	}
	ok = TString_FormatInt(str, &cookie, SLIM_FXP_INT(in_w));
	if (!ok) {
		SLIM_SVG_TRACE();
		goto string_format_err;
	}
	if (!SLIM_FXP_IS_INT(in_w)) {
		ok = TString_FormatChar(str, &cookie, SLIM_C('.'));
		if (!ok) {
			SLIM_SVG_TRACE();
			goto string_format_err;
		}
		SLIM_FXP_FLOOR(fxp_int_part, in_w);
		frac_part = SLIM_FXP_FRAC(in_w) - SLIM_FXP_FRAC(fxp_int_part);
		frac = (frac_part * 10000) / 256;
		ok = TString_FormatInt(str, &cookie, frac);
		if (!ok) {
			SLIM_SVG_TRACE();
			goto string_format_err;
		}
	}

	ok = TString_FormatChar(str, &cookie, SLIM_C(' '));
	if (!ok) {
		SLIM_SVG_TRACE();
		goto string_format_err;
	}
	ok = TString_FormatInt(str, &cookie, SLIM_FXP_INT(in_h));
	if (!ok) {
		SLIM_SVG_TRACE();
		goto string_format_err;
	}
	if (!SLIM_FXP_IS_INT(in_h)) {
		ok = TString_FormatChar(str, &cookie, SLIM_C('.'));
		if (!ok) {
			SLIM_SVG_TRACE();
			goto string_format_err;
		}
		SLIM_FXP_FLOOR(fxp_int_part, in_h);
		frac_part = SLIM_FXP_FRAC(in_h) - SLIM_FXP_FRAC(fxp_int_part);
		frac = (frac_part * 10000) / 256;
		ok = TString_FormatInt(str, &cookie, frac);
		if (!ok) {
			SLIM_SVG_TRACE();
			goto string_format_err;
		}
	}
	val_len = TString_EndFormat(str, &cookie);

	val = TString_Lock(str);
	iret = TSVGBound_TraitAccess_setTraitAttr(self, in_pix, in_attr_name, in_attr_len, val, val_len);
	TString_Unlock(str);
	TString_Delete(str);
	if (SLIM_E_OK != iret) {
		SLIM_SVG_TRACE();
		SLIM_ASSERT(SLIM_E_NOMEM == iret);
		return SLIM_SVG_E_DOM_NOMEM;
	}

	queue = TSVGBound_MessageQueue(self);
	ok = TSVGBoundQueue_Post_setTrait(queue, in_pix);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}

	return SLIM_SVG_E_DOM_SUCCESS;

string_format_err:
	TString_EndFormat(str, &cookie);
	TString_Delete(str);
	return SLIM_SVG_E_DOM_NOMEM;
}

slim_int
TSVGBound_TraitAccess_setMatrixTrait(TSVGBound *self, slim_pix in_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_fxp_h in_a, slim_fxp_h in_b, slim_fxp_h in_c, slim_fxp_h in_d, slim_fxp_h in_e, slim_fxp_h in_f)
{
	TSVGBox* box;
	slim_int err, elem_id;
	TSVGAttributeInfo *attrinfo;
	TFXPCodeBuilder builder;
	TSVGDocument *doc;
	TMessageQueue *queue;
	slim_fxp num;
	slim_bool ok;
	TFXPCodeIterator iter;
	slim_fxp* p;

	attrinfo = SVGAttributeInfo_CaseFindSS(in_attr_name, in_attr_len);
	if (!attrinfo) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	}

	elem_id = TSVGBound_BoxElementID(self, in_pix);
	if (!SVGBound_IsTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	} else if (!SVGBound_IsMatrixTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
	}

	doc = TSVGBound_Document(self);
	box = TSVGDocument_LockBox(doc, in_pix);

	if (TFXPCode_IsEmpty(&(box->uContainer.fTransform))) {
		TFXPCodeBuilder_Initialize(&builder, TSVGDocument_CodeClass(doc), &(box->uContainer.fTransform));
		err = TFXPCodeBuilder_AppendItem(&builder, SLIM_FXP_CODE_TRFM_MATRIX, 0);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			goto err_exit;
		}
		SLIM_FXP_SET_FXP_H(num, in_a);
		err = TFXPCodeBuilder_AppendParam(&builder, num);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			goto err_exit;
		}
		SLIM_FXP_SET_FXP_H(num, in_b);
		err = TFXPCodeBuilder_AppendParam(&builder, num);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			goto err_exit;
		}
		SLIM_FXP_SET_FXP_H(num, in_c);
		err = TFXPCodeBuilder_AppendParam(&builder, num);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			goto err_exit;
		}
		SLIM_FXP_SET_FXP_H(num, in_d);
		err = TFXPCodeBuilder_AppendParam(&builder, num);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			goto err_exit;
		}
		SLIM_FXP_SET_FXP_H(num, in_e);
		err = TFXPCodeBuilder_AppendParam(&builder, num);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			goto err_exit;
		}
		SLIM_FXP_SET_FXP_H(num, in_f);
		err = TFXPCodeBuilder_AppendParam(&builder, num);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			goto err_exit;
		}

		TFXPCodeBuilder_Finalize(&builder);
	} else {
		TFXPCodeIterator_Initialize(&iter, TSVGDocument_CodeClass(doc), &(box->uContainer.fTransform));

		ok = TFXPCodeIterator_Next(&iter);
		SLIM_ASSERT(ok);
		SLIM_ASSERT(SLIM_FXP_CODE_TRFM_MATRIX == TFXPCodeIterator_ItemType(&iter));

		p = TFXPCodeIterator_Param(&iter);
		SLIM_ASSERT(6 == TFXPCodeIterator_ParamLength(&iter));

		SLIM_FXP_SET_FXP_H(num, in_a);
		p[0] = num;
		SLIM_FXP_SET_FXP_H(num, in_b);
		p[1] = num;
		SLIM_FXP_SET_FXP_H(num, in_c);
		p[2] = num;
		SLIM_FXP_SET_FXP_H(num, in_d);
		p[3] = num;
		SLIM_FXP_SET_FXP_H(num, in_e);
		p[4] = num;
		SLIM_FXP_SET_FXP_H(num, in_f);
		p[5] = num;

		SLIM_ASSERT(!TFXPCodeIterator_Next(&iter));
		TFXPCodeIterator_Finalize(&iter);
	}

	TSVGDocument_UnlockBox(doc, in_pix);

	queue = TSVGBound_MessageQueue(self);
	ok = TSVGBoundQueue_Post_setTrait(queue, in_pix);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}

	return SLIM_SVG_E_DOM_SUCCESS;

err_exit:
	SLIM_ASSERT(SLIM_E_NOMEM == err);
	TFXPCodeBuilder_SetError(&builder);
	TFXPCodeBuilder_Finalize(&builder);
	TSVGDocument_UnlockBox(doc, in_pix);
	return SLIM_SVG_E_DOM_NOMEM;
}

slim_int
TSVGBound_TraitAccess_setPathTrait(TSVGBound *self, slim_pix in_bpix, slim_char *in_attr_name, slim_int in_attr_len, TSVGPath *in_path)
{
	slim_int err;
	slim_int elem_id;
	TSVGAttributeInfo *attrinfo;
	TSVGBox* target_box;
	TMessageQueue *queue;
	slim_bool ok;

	attrinfo = SVGAttributeInfo_CaseFindSS(in_attr_name, in_attr_len);
	if (!attrinfo) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	}

	elem_id = TSVGBound_BoxElementID(self, in_bpix);

	if (!SVGBound_IsTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	} else if (!SVGBound_IsPathTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
	}

	target_box = TSVGBound_LockBox(self, in_bpix);
	err = TSVGDocument_SetAttrs_Path(TSVGBound_Document(self), target_box, in_path->fCode);
	TSVGBound_UnlockBox(self, in_bpix);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_GENERIC;
	}

	queue = TSVGBound_MessageQueue(self);
	ok = TSVGBoundQueue_Post_setTrait(queue, in_bpix);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}

	return SLIM_SVG_E_DOM_SUCCESS;
}

/*
	DOMString type traits supported in the SVG Tiny 1.2 DOM 
*/
static slim_bool
SVGBound_IsGetTrait(slim_int in_elem_id, slim_int in_attr_id)
{
	switch(in_attr_id){
	case SLIM_TKID_SVGAT_baseProfile:
	case SLIM_TKID_SVGAT_calcMode:
	case SLIM_TKID_SVGAT_display:
	case SLIM_TKID_SVGAT_editable:
	case SLIM_TKID_SVGAT_fill:
	case SLIM_TKID_SVGAT_fill_rule:
	case SLIM_TKID_SVGAT_focusable:
	case SLIM_TKID_SVGAT_nav_right:
	case SLIM_TKID_SVGAT_nav_next:
	case SLIM_TKID_SVGAT_nav_up:
	case SLIM_TKID_SVGAT_nav_up_right:
	case SLIM_TKID_SVGAT_nav_up_left:
	case SLIM_TKID_SVGAT_nav_prev:
	case SLIM_TKID_SVGAT_nav_down:
	case SLIM_TKID_SVGAT_nav_down_right:
	case SLIM_TKID_SVGAT_nav_down_left:
	case SLIM_TKID_SVGAT_nav_left:
	case SLIM_TKID_SVGAT_font_family:
	case SLIM_TKID_SVGAT_font_style:
	case SLIM_TKID_SVGAT_font_weight:
	case SLIM_TKID_SVGAT_gradientUnits:
	case SLIM_TKID_SVGAT_id:
	case SLIM_TKID_SVGAT_restart:
	case SLIM_TKID_SVGAT_solid_color:
	case SLIM_TKID_SVGAT_stop_color:
	case SLIM_TKID_SVGAT_stroke:
	case SLIM_TKID_SVGAT_stroke_linecap:
	case SLIM_TKID_SVGAT_stroke_linejoin:
	case SLIM_TKID_SVGAT_target:
	case SLIM_TKID_SVGAT_text_anchor:
	case SLIM_TKID_SVGAT_transform:
	case SLIM_TKID_SVGAT_type:
	case SLIM_TKID_SVGAT_vector_effect:
	case SLIM_TKID_SVGAT_version:
	case SLIM_TKID_SVGAT_viewport_fill:
	case SLIM_TKID_SVGAT_visibility:
	case SLIM_TKID_SVGAT_zoomAndPan:
		return slim_true;
	default:
		return slim_false;
	}
}

static slim_int
TSVGBound_TraitAccess_getTraitText(TSVGBound *self, slim_pix in_bpix, TString *out_str)
{	
	TSVGDocument *doc;
	slim_int err;

	if (SLIM_TKID_SVGEL_text != TSVGBound_BoxElementID(self, in_bpix)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	}

	doc = TSVGBound_Document(self);
	err = TSVGDocument_GetOriginalTextTS(doc, in_bpix, out_str);
	if (SLIM_E_OK != err) {
		SLIM_ASSERT(SLIM_E_NOMEM == err);
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}
	return SLIM_SVG_E_DOM_SUCCESS;
}

static slim_int
TSVGBound_FontWeight_NumericValueKW(TSVGBound *self, slim_pix in_pix, slim_int in_kw)
{
	TSVGValue val;

	switch (in_kw) {
	case SLIM_TKID_SVGKW_normal:
		return SLIM_TKID_SVGKW_400;
	case SLIM_TKID_SVGKW_bold:
		return SLIM_TKID_SVGKW_700;
	case SLIM_TKID_SVGKW_bolder:
		TSVGDocument_ProcessBolder(TSVGBound_Document(self), in_pix, &val);
		return val.uID;
	case SLIM_TKID_SVGKW_lighter:
		TSVGDocument_ProcessLighter(TSVGBound_Document(self), in_pix, &val);
		return val.uID;
	default:
		return in_kw;
	}
}

static slim_int
TSVGBound_TraitAccess_getTraitTarget(TSVGBound *self, slim_pix in_pix, TString *out_str)
{
	TSVGDocument *doc = TSVGBound_Document(self);
	slim_int iret;
	slim_char *s;
	TFixedString fs;

	iret = TSVGDocument_BoxGetOriginalTargetFS(doc, in_pix, &fs);
	if (iret != SLIM_E_OK) {
		SLIM_ASSERT(SLIM_E_NOMEM == iret);
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}

	s = TFixedString_Lock(fs);
	*out_str = String_NewSS(s, TFixedString_Length(fs));
	TFixedString_Unlock(fs);
	TFixedString_Delete(fs);

	if (!*out_str) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}

	return SLIM_SVG_E_DOM_SUCCESS;
}

slim_int
TSVGBound_TraitAccess_getTrait(TSVGBound *self, slim_pix in_pix, slim_char *in_attr, slim_int in_attr_len, TString *out_str)
{
	slim_int elem_id, iret, type;
	TSVGValue val;
	TSVGKeywordInfo *info;
	slim_char *s;
	TSVGAttributeInfo *attrinfo;
	slim_bool ok;
	slim_pix pix, root;
	TSVGBox *box;

	if (slim_ss_streq_ss(in_attr, in_attr_len, SLIM_T("#text"), sizeof("#text")-1)) {
		return TSVGBound_TraitAccess_getTraitText(self, in_pix, out_str);
	}

	attrinfo = SVGAttributeInfo_CaseFindSS(in_attr, in_attr_len);
	if (!attrinfo) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	}

	elem_id = TSVGBound_BoxElementID(self, in_pix);
	if (!SVGBound_IsTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	} else if (!SVGBound_IsGetTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
	}

	if (SLIM_TKID_SVGAT_target == attrinfo->fBase.fID) {
		return TSVGBound_TraitAccess_getTraitTarget(self, in_pix, out_str);
	}

	pix = in_pix;
	root = TSVGDocument_Root(TSVGBound_Document(self));
	while (root != pix) {
		box = TSVGDocument_LockBox(TSVGBound_Document(self), pix);
		ok = TSVGDocument_IsInherit(TSVGBound_Document(self), box, attrinfo->fBase.fID);
		TSVGDocument_UnlockBox(TSVGBound_Document(self), pix);
		if (!ok) {
			break;
		}
		pix = TSVGDocument_ParentItem(TSVGBound_Document(self), pix);
	}

	if (root == pix) {
		box = TSVGDocument_LockBox(TSVGBound_Document(self), in_pix);
		slim_svg_default_value(TSVGBox_ElementID(box), attrinfo->fBase.fID, &val);
		TSVGDocument_UnlockBox(TSVGBound_Document(self), in_pix);
	} else {
		iret = TSVGDocument_BoxOriginalValue(TSVGBound_Document(self), pix, attrinfo->fBase.fID, &val);
		SLIM_ASSERT(iret == SLIM_E_OK);
	}

	type = slim_svg_value_type(elem_id, attrinfo->fBase.fID);

	if (type == SLIM_SVG_VALUE_TYPE_SYMBOL) {
		SLIM_ASSERT(val.uID >= 0 && val.uID < SLIM_TKID_SVGKW_ENUMS);
		if (SLIM_TKID_SVGAT_font_weight == attrinfo->fBase.fID) {
			val.uID = TSVGBound_FontWeight_NumericValueKW(self, pix, val.uID);
		}
		info = SVGKeywordInfo_GetItem(val.uID);
		*out_str = String_NewSS(TSVGKeywordInfo_NameCS(info), TSVGKeywordInfo_NameLen(info));
		if (!*out_str) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOMEM;
		}
		return SLIM_SVG_E_DOM_SUCCESS;
	} else if (type == SLIM_SVG_VALUE_TYPE_PAINT) {
		switch(val.uPaint.fType) {
		case SLIM_SVG_PAINT_TYPE_NONE:
			info = SVGKeywordInfo_GetItem(SLIM_TKID_SVGKW_none);
			*out_str = String_NewSS(TSVGKeywordInfo_NameCS(info), TSVGKeywordInfo_NameLen(info));
			if (!*out_str) {
				SLIM_SVG_TRACE();
				return SLIM_SVG_E_DOM_NOMEM;
			}
			return SLIM_SVG_E_DOM_SUCCESS;
		case SLIM_SVG_PAINT_TYPE_COLOR:
		case SLIM_SVG_PAINT_TYPE_CONTEXT:
		case SLIM_SVG_PAINT_TYPE_REF:
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
		default:
			SLIM_ASSERT(slim_false);
			return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
		}
	} else {
		SLIM_ASSERT(type == SLIM_SVG_VALUE_TYPE_OFFLEN);

		if (-1 == val.uOfflen.off && -1 == val.uOfflen.len) { /* when the attribute isn't on the element */
			*out_str = String_NewCS(SLIM_T(""));
		} else {
			s = TSVGDocument_LockContentString(TSVGBound_Document(self), val.uOfflen.off);
			*out_str = String_NewSS(s, val.uOfflen.len);
			TSVGDocument_UnlockContentString(TSVGBound_Document(self));
		}

		if (!*out_str) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOMEM;
		}
		return SLIM_SVG_E_DOM_SUCCESS;
	}
}

static slim_int
TSVGBound_TraitAccess_getPresentationTraitText(TSVGBound *self, slim_pix in_bpix, TString *out_str)
{	
	TSVGDocument *doc;
	slim_int err;

	if (SLIM_TKID_SVGEL_text != TSVGBound_BoxElementID(self, in_bpix)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	}

	doc = TSVGBound_Document(self);
	err = TSVGDocument_GetCurrentTextTS(doc, in_bpix, out_str);
	if (SLIM_E_OK != err) {
		SLIM_ASSERT(SLIM_E_NOMEM == err);
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}
	return SLIM_SVG_E_DOM_SUCCESS;
}

static slim_int
TSVGBound_TraitAccess_getPresentationTraitTarget(TSVGBound *self, slim_pix in_pix, TString *out_str)
{
	TSVGDocument *doc = TSVGBound_Document(self);
	slim_int iret;
	slim_char *s;
	TFixedString fs;

	iret = TSVGDocument_BoxGetCurrentTargetFS(doc, in_pix, &fs);

	if (iret == SLIM_E_NOTFOUND){
		*out_str = slim_nil;
		return SLIM_SVG_E_DOM_SUCCESS;
	}

	if (iret != SLIM_E_OK) {
		SLIM_ASSERT(iret == SLIM_E_NOMEM);
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}

	s = TFixedString_Lock(fs);
	*out_str = String_NewSS(s, TFixedString_Length(fs));
	TFixedString_Unlock(fs);
	TFixedString_Delete(fs);

	if (!*out_str) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}

	return SLIM_SVG_E_DOM_SUCCESS;
}

slim_int
TSVGBound_TraitAccess_getPresentationTrait(TSVGBound *self, slim_pix in_pix, slim_char *in_attr, slim_int in_attr_len, TString *out_str)
{
	slim_int elem_id, iret, type;
	TSVGValue val;
	TSVGKeywordInfo *info;
	slim_char *s;
	TSVGAttributeInfo *attrinfo;
	slim_bool given;

	if (slim_ss_streq_ss(in_attr, in_attr_len, SLIM_T("#text"), sizeof("#text")-1)) {
		return TSVGBound_TraitAccess_getPresentationTraitText(self, in_pix, out_str);
	}

	attrinfo = SVGAttributeInfo_CaseFindSS(in_attr, in_attr_len);
	if (!attrinfo) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	}

	elem_id = TSVGBound_BoxElementID(self, in_pix);
	if (!SVGBound_IsTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	} else if (!SVGBound_IsGetTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
	}

	if (SLIM_TKID_SVGAT_target == attrinfo->fBase.fID) {
		return TSVGBound_TraitAccess_getPresentationTraitTarget(self, in_pix, out_str);
	}

	iret = TSVGDocument_BoxCurrentValue(TSVGBound_Document(self), in_pix, attrinfo->fBase.fID, &val, &given);
	SLIM_ASSERT(iret == SLIM_E_OK);

	type = slim_svg_value_type(elem_id, attrinfo->fBase.fID);

	if (type == SLIM_SVG_VALUE_TYPE_SYMBOL) {
		SLIM_ASSERT(val.uID >= 0 && val.uID < SLIM_TKID_SVGKW_ENUMS);
		if (SLIM_TKID_SVGAT_font_weight == attrinfo->fBase.fID) {
			val.uID = TSVGBound_FontWeight_NumericValueKW(self, in_pix, val.uID);
		}
		info = SVGKeywordInfo_GetItem(val.uID);
		*out_str = String_NewSS(TSVGKeywordInfo_NameCS(info), TSVGKeywordInfo_NameLen(info));
		if (!*out_str) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOMEM;
		}
		return SLIM_SVG_E_DOM_SUCCESS;
	} else if (type == SLIM_SVG_VALUE_TYPE_PAINT) {
		switch(val.uPaint.fType) {
		case SLIM_SVG_PAINT_TYPE_NONE:
			info = SVGKeywordInfo_GetItem(SLIM_TKID_SVGKW_none);
			*out_str = String_NewSS(TSVGKeywordInfo_NameCS(info), TSVGKeywordInfo_NameLen(info));
			if (!*out_str) {
				SLIM_SVG_TRACE();
				return SLIM_SVG_E_DOM_NOMEM;
			}
			return SLIM_SVG_E_DOM_SUCCESS;
		case SLIM_SVG_PAINT_TYPE_COLOR:
		case SLIM_SVG_PAINT_TYPE_CONTEXT:
		case SLIM_SVG_PAINT_TYPE_REF:
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
		default:
			SLIM_ASSERT(slim_false);
			return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
		}
	} else {
		SLIM_ASSERT(type == SLIM_SVG_VALUE_TYPE_OFFLEN);

		if (-1 == val.uOfflen.off && -1 == val.uOfflen.len) { /* when the attribute isn't on the element */
			*out_str = String_NewCS(SLIM_T(""));
		} else {
			s = TSVGDocument_LockContentString(TSVGBound_Document(self), val.uOfflen.off);
			*out_str = String_NewSS(s, val.uOfflen.len);
			TSVGDocument_UnlockContentString(TSVGBound_Document(self));
		}

		if (!*out_str) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOMEM;
		}
		return SLIM_SVG_E_DOM_SUCCESS;
	}
}

/*
http://www.w3.org/TR/SVG12/svgudom.html
A.8 Traits supported in the SVG Tiny 1.2 DOM 

  color
  display
  fill
  fill-rule
  stroke
  stroke-dashoffset
  stroke-linecap
  stroke-linejoin
  stroke-miterlimit
  stroke-width
  visibility
  font-family
  font-size
  font-style
  font-weight
  text-anchor
  target
  zoomAndPan
*/
static slim_bool
SVGBound_IsSetTrait(slim_int in_attr_id)
{
	switch(in_attr_id){
	case SLIM_TKID_SVGAT_color:
	case SLIM_TKID_SVGAT_display:
	case SLIM_TKID_SVGAT_fill:
	case SLIM_TKID_SVGAT_fill_rule:
	case SLIM_TKID_SVGAT_stroke:
	case SLIM_TKID_SVGAT_stroke_dashoffset:
	case SLIM_TKID_SVGAT_stroke_linecap:
	case SLIM_TKID_SVGAT_stroke_linejoin:
	case SLIM_TKID_SVGAT_stroke_miterlimit:
	case SLIM_TKID_SVGAT_stroke_width:
	case SLIM_TKID_SVGAT_visibility:
	case SLIM_TKID_SVGAT_font_family:
	case SLIM_TKID_SVGAT_font_size:
	case SLIM_TKID_SVGAT_font_style:
	case SLIM_TKID_SVGAT_font_weight:
	case SLIM_TKID_SVGAT_text_anchor:
	case SLIM_TKID_SVGAT_target:
	case SLIM_TKID_SVGAT_zoomAndPan:
		return slim_true;
	default:
		return slim_false;
	}
}

static slim_bool
SVGBound_IsSetTraitKW(slim_int in_attr_id)
{
	if (!SVGBound_IsSetTrait(in_attr_id))
		return slim_false;
	if (in_attr_id == SLIM_TKID_SVGAT_target)
		return slim_false;
	if (in_attr_id == SLIM_TKID_SVGAT_font_family)
		return slim_false;
	return slim_true;
}

static slim_bool
SVGBound_IsSetTraitValidKW(slim_int in_attr_id, slim_int in_kw)
{
	SLIM_ASSERT(SVGBound_IsSetTraitKW(in_attr_id));
	switch(in_attr_id){
	case SLIM_TKID_SVGAT_color:
		switch(in_kw){
		case SLIM_TKID_SVGKW_inherit:
			return slim_true;
		default:
			return slim_false;
		}
		break;
	case SLIM_TKID_SVGAT_display:
		switch(in_kw){
		case SLIM_TKID_SVGKW_inherit:
		case SLIM_TKID_SVGKW_inline:
		case SLIM_TKID_SVGKW_none:
			return slim_true;
		default:
			return slim_false;
		}
		break;
	case SLIM_TKID_SVGAT_fill:
		switch(in_kw){
		case SLIM_TKID_SVGKW_none:
		case SLIM_TKID_SVGKW_currentColor:
		case SLIM_TKID_SVGKW_inherit:
			return slim_true;
		default:
			return slim_false;
		}
		break;
	case SLIM_TKID_SVGAT_fill_rule:
		switch(in_kw){
		case SLIM_TKID_SVGKW_nonzero:
		case SLIM_TKID_SVGKW_evenodd:
		case SLIM_TKID_SVGKW_inherit:
			return slim_true;
		default:
			return slim_false;
		}
		break;
	case SLIM_TKID_SVGAT_stroke:
		switch(in_kw){
		case SLIM_TKID_SVGKW_none:
		case SLIM_TKID_SVGKW_currentColor:
		case SLIM_TKID_SVGKW_inherit:
			return slim_true;
		default:
			return slim_false;
		}
		break;
	case SLIM_TKID_SVGAT_stroke_dashoffset:
		switch(in_kw){
		case SLIM_TKID_SVGKW_inherit:
			return slim_true;
		default:
			return slim_false;
		}
		break;
	case SLIM_TKID_SVGAT_stroke_linecap:
		switch(in_kw){
		case SLIM_TKID_SVGKW_inherit:
		case SLIM_TKID_SVGKW_butt:
		case SLIM_TKID_SVGKW_round:
		case SLIM_TKID_SVGKW_square:
			return slim_true;
		default:
			return slim_false;
		}
		break;
	case SLIM_TKID_SVGAT_stroke_linejoin:
		switch(in_kw){
		case SLIM_TKID_SVGKW_miter:
		case SLIM_TKID_SVGKW_round:
		case SLIM_TKID_SVGKW_bevel:
		case SLIM_TKID_SVGKW_inherit:
			return slim_true;
		default:
			return slim_false;
		}
		break;
	case SLIM_TKID_SVGAT_stroke_miterlimit:
		switch(in_kw){
		case SLIM_TKID_SVGKW_inherit:
			return slim_true;
		default:
			return slim_false;
		}
		break;
	case SLIM_TKID_SVGAT_stroke_width:
		switch(in_kw){
		case SLIM_TKID_SVGKW_inherit:
			return slim_true;
		default:
			return slim_false;
		}
		break;
	case SLIM_TKID_SVGAT_visibility:
		switch(in_kw){
		case SLIM_TKID_SVGKW_visible:
		case SLIM_TKID_SVGKW_hidden:
		case SLIM_TKID_SVGKW_collapse:
		case SLIM_TKID_SVGKW_inherit:
			return slim_true;
		default:
			return slim_false;
		}
		break;
	case SLIM_TKID_SVGAT_font_size:
		switch(in_kw){
		case SLIM_TKID_SVGKW_inherit:
			return slim_true;
		default:
			return slim_false;
		}
		break;
	case SLIM_TKID_SVGAT_font_style:
		switch(in_kw){
		case SLIM_TKID_SVGKW_normal:
		case SLIM_TKID_SVGKW_italic:
		case SLIM_TKID_SVGKW_oblique:
		case SLIM_TKID_SVGKW_inherit:
			return slim_true;
		default:
			return slim_false;
		}
		break;
	case SLIM_TKID_SVGAT_font_weight:
		switch(in_kw){
		case SLIM_TKID_SVGKW_normal:
		case SLIM_TKID_SVGKW_bold:
		case SLIM_TKID_SVGKW_bolder:
		case SLIM_TKID_SVGKW_lighter:
		case SLIM_TKID_SVGKW_100:
		case SLIM_TKID_SVGKW_200:
		case SLIM_TKID_SVGKW_300:
		case SLIM_TKID_SVGKW_400:
		case SLIM_TKID_SVGKW_500:
		case SLIM_TKID_SVGKW_600:
		case SLIM_TKID_SVGKW_700:
		case SLIM_TKID_SVGKW_800:
		case SLIM_TKID_SVGKW_900:
		case SLIM_TKID_SVGKW_inherit:
			return slim_true;
		default:
			return slim_false;
		}
		break;
	case SLIM_TKID_SVGAT_text_anchor:
		switch(in_kw){
		case SLIM_TKID_SVGKW_start:
		case SLIM_TKID_SVGKW_middle:
		case SLIM_TKID_SVGKW_end:
		case SLIM_TKID_SVGKW_inherit:
			return slim_true;
		default:
			return slim_false;
		}
		break;
	case SLIM_TKID_SVGAT_zoomAndPan:
		switch(in_kw){
		case SLIM_TKID_SVGKW_disable:
		case SLIM_TKID_SVGKW_magnify:
			return slim_true;
		default:
			return slim_false;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
}

static slim_int
TSVGBound_TraitAccess_setTraitText(TSVGBound *self, slim_pix in_bpix, slim_char *in_name, slim_int in_name_len, slim_char *in_val, slim_int in_val_len)
{
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	/*TSVGAttributeInfo *attrinfo;*/
#else
	TSVGAttributeInfo *attrinfo;
#endif
	TSVGDocument *doc;
	slim_int space_type;
	slim_offlen new_off, old_off;
	slim_bool ok;
	slim_pix text_pix;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	SVGAttributeInfo_CaseFindSS(SLIM_T("text"), sizeof("text")-1);
#else
	attrinfo = SVGAttributeInfo_CaseFindSS(SLIM_T("text"), sizeof("text")-1);
	SLIM_ASSERT(attrinfo);
#endif
	doc = TSVGBound_Document(self);
	space_type = TSVGDocument_SpaceType(doc, in_bpix);

	text_pix = TSVGDocument_FirstChild(doc, in_bpix);
	if (!text_pix) {
		if (space_type == SLIM_SVG_SPACE_TYPE_PRESERVE){
			text_pix = TPageOutline_MAppendPreserveText(TSVGDocument_Outline(doc), in_bpix, in_val, in_val_len);
		} else {
			text_pix = TPageOutline_MAppendDefaultText(TSVGDocument_Outline(doc), in_bpix, in_val, in_val_len);
		}
		if (!text_pix) {
			SLIM_SVG_TRACE();
			return SLIM_E_NOMEM;
		}
		return SLIM_E_OK;
	}

	if (space_type == SLIM_SVG_SPACE_TYPE_PRESERVE){
		ok= TPageOutline_SVGWritePreTabContentString(TSVGDocument_Outline(doc), in_val, in_val_len, slim_false, &new_off.off, &new_off.len);
	}else {
		ok = TPageOutline_SVGWriteContentString(TSVGDocument_Outline(doc), in_val, in_val_len, &new_off.off, &new_off.len);
	}
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	TPageOutline_ModifyText(TSVGDocument_Outline(doc), text_pix, new_off.off, new_off.len, &old_off.off, &old_off.len);
	TPageOutline_FreeContentString(TSVGDocument_Outline(doc), old_off.off, old_off.len);

	return SLIM_E_OK;
}

slim_int
TSVGBound_TraitAccess_setTrait(TSVGBound *self, slim_pix in_bpix, slim_char *in_name, slim_int in_name_len, slim_char *in_val, slim_int in_val_len)
{
	slim_int elem_id;
	slim_int err;
	slim_bool ok;
	TSVGAttributeInfo *attrinfo;
	TSVGKeywordInfo *info = slim_nil;
	TMessageQueue *queue;

	if (slim_ss_streq_ss(in_name, in_name_len, SLIM_T("#text"), sizeof("#text")-1)) {
		if (SLIM_TKID_SVGEL_text != TSVGBound_BoxElementID(self, in_bpix)) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
		}

		err = TSVGBound_TraitAccess_setTraitText(self, in_bpix, in_name, in_name_len, in_val, in_val_len);

		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			SLIM_ASSERT(SLIM_E_NOMEM == err);
			return SLIM_SVG_E_DOM_NOMEM;
		}

		queue = TSVGBound_MessageQueue(self);
		ok = TSVGBoundQueue_Post_setTraitText(queue, in_bpix);
		if (!ok) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOMEM;
		}

		return SLIM_SVG_E_DOM_SUCCESS;
	}

	attrinfo = SVGAttributeInfo_CaseFindSS(in_name, in_name_len);
	if (!attrinfo) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	}
	
	elem_id = TSVGBound_BoxElementID(self, in_bpix);

	if (!SVGBound_IsTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	} else if (!SVGBound_IsSetTrait(attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
	}

	if (SVGBound_IsSetTraitKW(attrinfo->fBase.fID)) {
		info = SVGKeywordInfo_CaseFindSS(in_val, in_val_len);
		if (info == slim_nil) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_INVALID_ACCESS_ERR;
		}
		if (!SVGBound_IsSetTraitValidKW(attrinfo->fBase.fID, info->fBase.fID)) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_INVALID_ACCESS_ERR;
		}
	}

	err = TSVGBound_TraitAccess_setTraitAttr(self, in_bpix, in_name, in_name_len, in_val, in_val_len);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		SLIM_ASSERT(SLIM_E_NOMEM == err);
		return SLIM_SVG_E_DOM_NOMEM;
	}

	queue = TSVGBound_MessageQueue(self);
	ok = TSVGBoundQueue_Post_setTrait(queue, in_bpix);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}

	return SLIM_SVG_E_DOM_SUCCESS;
}

static slim_bool
SVGBound_IsTraitNS(slim_int in_elem_id, slim_char *in_name, slim_int in_name_len)
{
	switch(in_elem_id){
	case SLIM_TKID_SVGEL_a:
	case SLIM_TKID_SVGEL_image:
	case SLIM_TKID_SVGEL_use:
		return slim_ss_streq_ss(in_name, in_name_len, SLIM_T("href"), sizeof("href")-1);
		break;
	default:
		return slim_false;
		break;
	}
}

slim_int
TSVGBound_TraitAccess_getTraitNS(TSVGBound *self, slim_pix in_pix, slim_char *in_namespace, slim_int in_namespace_len, slim_char *in_name, slim_int in_name_len, TString *out_str)
{
	TSVGDocument *doc = TSVGBound_Document(self);
	slim_int iret, elem_id;
	slim_char *s;
	TFixedString url;
	TSVGAttributeInfo *attrinfo;

	SLIM_ASSERT((0 <= in_namespace_len) && (0 <= in_name_len));

	attrinfo = SVGAttributeInfo_CaseFindSS(in_name, in_name_len);
	if (!attrinfo) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	}

	elem_id = TSVGBound_BoxElementID(self, in_pix);
	if (!SVGBound_IsTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	} else if (!SVGBound_IsTraitNS(elem_id, in_name, in_name_len)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
	}
	
	iret = TSVGDocument_BoxGetOriginalHRefFS(doc, in_pix, &url);
	if (iret == SLIM_E_NOTFOUND){
		*out_str = slim_nil;
		return SLIM_SVG_E_DOM_SUCCESS;
	}

	if (iret != SLIM_E_OK) {
		SLIM_ASSERT(iret == SLIM_E_NOMEM);
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}

	s = TFixedString_Lock(url);
	*out_str = String_NewSS(s, TFixedString_Length(url));
	TFixedString_Unlock(url);
	TFixedString_Delete(url);

	if (!*out_str) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}

	return SLIM_SVG_E_DOM_SUCCESS;
}

slim_int
TSVGBound_TraitAccess_getPresentationTraitNS(TSVGBound *self, slim_pix in_pix, slim_char *in_namespace, slim_int in_namespace_len, slim_char *in_name, slim_int in_name_len, TString *out_str)
{
	TSVGDocument *doc = TSVGBound_Document(self);
	slim_int iret, elem_id;
	slim_char *s;
	TFixedString url;
	TSVGAttributeInfo *attrinfo;

	SLIM_ASSERT((0 <= in_namespace_len) && (0 <= in_name_len));

	attrinfo = SVGAttributeInfo_CaseFindSS(in_name, in_name_len);
	if (!attrinfo) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	}

	elem_id = TSVGBound_BoxElementID(self, in_pix);
	if (!SVGBound_IsTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	} else if (!SVGBound_IsTraitNS(elem_id, in_name, in_name_len)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
	}

	iret = TSVGDocument_BoxGetCurrentHRefFS(doc, in_pix, &url);

	if (iret == SLIM_E_NOTFOUND){
		*out_str = slim_nil;
		return SLIM_SVG_E_DOM_SUCCESS;
	}

	if (iret != SLIM_E_OK) {
		SLIM_ASSERT(iret == SLIM_E_NOMEM);
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}

	s = TFixedString_Lock(url);
	*out_str = String_NewSS(s, TFixedString_Length(url));
	TFixedString_Unlock(url);
	TFixedString_Delete(url);

	if (!*out_str) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}

	return SLIM_SVG_E_DOM_SUCCESS;
}

slim_int
TSVGBound_TraitAccess_setTraitNS(TSVGBound *self, slim_pix in_pix, slim_char *in_namespace, slim_int in_namespace_len, slim_char *in_name, slim_int in_name_len, slim_char *in_val, slim_int in_val_len)
{
	slim_int iret, elem_id;
	slim_bool ok;
	TSVGAttributeInfo *attrinfo;
	TMessageQueue *queue;

	SLIM_ASSERT((0 <= in_namespace_len) && (0 <= in_name_len) && (0 <= in_val_len));

	elem_id = TSVGBound_BoxElementID(self, in_pix);

	attrinfo = SVGAttributeInfo_CaseFindSS(in_name, in_name_len);
	if (!attrinfo) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	}

	if (!SVGBound_IsTrait(elem_id, attrinfo->fBase.fID)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	} else if (!SVGBound_IsTraitNS(elem_id, in_name, in_name_len)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_TYPE_MISMATCH_ERR;
	}

	if (slim_nil == in_val) { /* when input value is null */
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_INVALID_ACCESS_ERR; 
	}

	iret = TSVGBound_TraitAccess_setTraitAttr(self, in_pix, in_name, in_name_len, in_val, in_val_len);
	if (SLIM_E_OK != iret) {
		SLIM_SVG_TRACE();
		SLIM_ASSERT(SLIM_E_NOMEM == iret);
		return SLIM_SVG_E_DOM_NOMEM;
	}

	queue = TSVGBound_MessageQueue(self);
	ok = TSVGBoundQueue_Post_setTrait(queue, in_pix);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}

	return SLIM_SVG_E_DOM_SUCCESS;
}


static slim_int
slim_event_type_ss(slim_char *in_s, slim_int in_len)
{
	if(slim_ss_streq_cs(in_s, in_len, SLIM_T("repeat")) || slim_ss_streq_cs(in_s, in_len, SLIM_T("repeatEvent")))
		return SLIM_SVG_DOMEVENT_REPEAT;
	if(slim_ss_streq_cs(in_s, in_len, SLIM_T("endEvent")))
		return SLIM_SVG_DOMEVENT_ENDEVENT;
	if(slim_ss_streq_cs(in_s, in_len, SLIM_T("beginEvent")))
		return SLIM_SVG_DOMEVENT_BEGINEVENT;
	if(slim_ss_streq_cs(in_s, in_len, SLIM_T("DOMActivate")))
		return SLIM_SVG_DOMEVENT_DOMACTIVATE;
	if(slim_ss_streq_cs(in_s, in_len, SLIM_T("DOMFocusIn")))
		return SLIM_SVG_DOMEVENT_DOMFOCUSIN;
	if(slim_ss_streq_cs(in_s, in_len, SLIM_T("DOMFocusOut")))
		return SLIM_SVG_DOMEVENT_DOMFOCUSOUT;
	if(slim_ss_streq_cs(in_s, in_len, SLIM_T("SVGLoad")))
		return SLIM_SVG_DOMEVENT_SVGLOAD;
	if(slim_ss_streq_cs(in_s, in_len, SLIM_T("SVGScroll")))
		return SLIM_SVG_DOMEVENT_SVGSCROLL;
	if(slim_ss_streq_cs(in_s, in_len, SLIM_T("SVGResize")))
		return SLIM_SVG_DOMEVENT_SVGRESIZE;
	if(slim_ss_streq_cs(in_s, in_len, SLIM_T("SVGZoom")))
		return SLIM_SVG_DOMEVENT_SVGZOOM;
	if(slim_ss_streq_cs(in_s, in_len, SLIM_T("keydown")))
		return SLIM_SVG_DOMEVENT_KEYDOWN;
	if(slim_ss_streq_cs(in_s, in_len, SLIM_T("keyup")))
		return SLIM_SVG_DOMEVENT_KEYUP;
	return SLIM_SVG_DOMEVENT_UNSUPPORTED;
}

static slim_char*
slim_event_name_type(slim_int in_type)
{
	switch(in_type){
	case SLIM_SVG_DOMEVENT_DOMACTIVATE:
		return SLIM_T("DOMActivate");
		break;
	case SLIM_SVG_DOMEVENT_DOMFOCUSIN:
		return SLIM_T("DOMFocusIn");
		break;
	case SLIM_SVG_DOMEVENT_DOMFOCUSOUT:
		return SLIM_T("DOMFocusOut");
		break;
	case SLIM_SVG_DOMEVENT_SVGLOAD:
		return SLIM_T("SVGLoad");
		break;
	case SLIM_SVG_DOMEVENT_SVGSCROLL:
		return SLIM_T("SVGScroll");
		break;
	case SLIM_SVG_DOMEVENT_SVGRESIZE:
		return SLIM_T("SVGResize");
		break;
	case SLIM_SVG_DOMEVENT_SVGZOOM:
		return SLIM_T("SVGZoom");
		break;
	case SLIM_SVG_DOMEVENT_REPEAT:
		return SLIM_T("repeat");
	case SLIM_SVG_DOMEVENT_BEGINEVENT:
		return SLIM_T("beginEvent");
	case SLIM_SVG_DOMEVENT_ENDEVENT:
		return SLIM_T("endEvent");
		break;
	case SLIM_SVG_DOMEVENT_KEYDOWN:
		return SLIM_T("keydown");
	case SLIM_SVG_DOMEVENT_KEYUP:
		return SLIM_T("keyup");
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_T("Unknown");
		break;
	}
}



slim_int
TSVGBound_EventTarget_addEventListener(TSVGBound *self, slim_pix in_elem_pix, slim_int in_lang, slim_char *in_event_name, slim_int in_event_name_len, slim_int in_obj_type, slim_opaque in_obj, slim_pix *out_pix)
{
	slim_pix listn_pix;
	TSVGDocument *doc;
	slim_int iret, event_id;

	*out_pix = slim_pix_nil;

	event_id = slim_event_type_ss(in_event_name, in_event_name_len);
	if(event_id == SLIM_SVG_DOMEVENT_UNSUPPORTED) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	}

	doc = TSVGBound_Document(self);
	iret = TSVGListenerBag_AppendDOMItem(self->fListener, doc, in_elem_pix, in_lang, event_id, in_obj_type, in_obj, &listn_pix);
	switch(iret){
	case SLIM_SVG_E_DOM_SUCCESS:
		*out_pix = listn_pix;
		break;
	case SLIM_SVG_E_DOM_SAME_LISTENER:
		*out_pix = listn_pix;
		return SLIM_SVG_E_DOM_SAME_LISTENER;
		break;
	case SLIM_SVG_E_DOM_NOMEM:
		SLIM_SVG_TRACE();
		*out_pix = slim_pix_nil;
		return SLIM_SVG_E_DOM_NOMEM;
		break;
	default:
		SLIM_ASSERT(slim_false);
	}

	if (!TSVGBoundQueue_Post_Msg(TSVGBound_MessageQueue(self), in_elem_pix, SLIM_SVG_BOUND_MSG_UPDATELISTENER)){
		SLIM_SVG_TRACE();
		TSVGListenerBag_DeleteItem(self->fListener, listn_pix);
		return SLIM_SVG_E_DOM_NOMEM;
	}
	return SLIM_SVG_E_DOM_SUCCESS;
}

slim_int
TSVGBound_EventTarget_removeEventListener(TSVGBound *self, slim_pix in_elem_pix, slim_int in_lang, slim_char *in_event_name, slim_int in_event_name_len, slim_int in_obj_type, slim_opaque in_obj, TSVGListenerItem_DOMFinalizeProc in_proc, slim_opaque in_user_arg)
{
	slim_int event_id;

	event_id = slim_event_type_ss(in_event_name, in_event_name_len);
	if(event_id == SLIM_SVG_DOMEVENT_UNSUPPORTED) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	}

	if (!TSVGBoundQueue_Post_Msg(TSVGBound_MessageQueue(self), in_elem_pix, SLIM_SVG_BOUND_MSG_UPDATELISTENER)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}

	TSVGListenerBag_RemoveDOMEventListener(self->fListener, TSVGBound_Document(self), in_elem_pix, in_lang, event_id, in_obj_type, in_obj, in_proc, in_user_arg);
	return SLIM_SVG_E_DOM_SUCCESS;
}

slim_pix
TSVGBound_ElementTraversal_firstElementChild(TSVGBound *self, slim_pix in_bpix)
{
	TSVGDocument *doc;
	slim_pix pix;
	slim_int type;

	doc = TSVGBound_Document(self);
	pix = TSVGDocument_FirstChild(doc, in_bpix);
	while (slim_pix_nil != pix) {
		type = TSVGDocument_BoxTypeID(doc, pix);
		if(type == SLIM_OUTLINE_TYPEID_ELEMENT){
			return pix;
		}
		pix = TSVGDocument_NextItem(doc, pix);
	}
	return slim_pix_nil;
}

slim_pix
TSVGBound_ElementTraversal_lastElementChild(TSVGBound *self, slim_pix in_bpix)
{
	TSVGDocument *doc;
	slim_pix pix;
	slim_int type;

	doc = TSVGBound_Document(self);
	pix = TSVGDocument_LastChild(doc, in_bpix);
	while (slim_pix_nil != pix) {
		type = TSVGDocument_BoxTypeID(doc, pix);
		if(type == SLIM_OUTLINE_TYPEID_ELEMENT){
			return pix;
		}
		pix = TSVGDocument_PrevItem(doc, pix);
	}
	return slim_pix_nil;
}

slim_pix
TSVGBound_ElementTraversal_nextElementSibling(TSVGBound *self, slim_pix in_bpix)
{
	TSVGDocument *doc;
	slim_pix pix;
	slim_int type;

	doc = TSVGBound_Document(self);
	pix = TSVGDocument_NextItem(doc, in_bpix);
	while (slim_pix_nil != pix) {
		type = TSVGDocument_BoxTypeID(doc, pix);
		if(type == SLIM_OUTLINE_TYPEID_ELEMENT){
			return pix;
		}
		pix = TSVGDocument_NextItem(doc, pix);
	}
	return slim_pix_nil;
}

slim_pix
TSVGBound_ElementTraversal_previousElementSibling(TSVGBound *self, slim_pix in_bpix)
{
	TSVGDocument *doc;
	slim_pix pix;
	slim_int type;

	doc = TSVGBound_Document(self);
	pix = TSVGDocument_PrevItem(doc, in_bpix);
	while (slim_pix_nil != pix) {
		type = TSVGDocument_BoxTypeID(doc, pix);
		if(type == SLIM_OUTLINE_TYPEID_ELEMENT){
			return pix;
		}
		pix = TSVGDocument_PrevItem(doc, pix);
	}
	return slim_pix_nil;
}

slim_int
TSVGBound_SVGLocatable_getBBox(TSVGBound *self, slim_pix in_bpix, slim_fxp *out_x, slim_fxp *out_y, slim_fxp *out_width, slim_fxp *out_height)
{
	TSVGDocument *doc;

	switch(self->fReplyState){
	case SLIM_SVG_BOUND_REPLY_NORMAL:
		doc = TSVGBound_Document(self);
		if (!TSVGDocument_IsChained(doc, in_bpix)) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOTFOUND;
		}
		if (!TSVGBoundQueue_Post_getBBox(TSVGBound_MessageQueue(self), in_bpix)) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOMEM;
		}
		self->fReplyState = SLIM_SVG_BOUND_REPLY_WAIT;
		self->fWaitMsg = SLIM_SVG_BOUND_MSG_GETBBOX;
		return SLIM_SVG_E_DOM_YIELD;
	case SLIM_SVG_BOUND_REPLY_REPLIED:
		SLIM_ASSERT(self->fWaitMsg == SLIM_SVG_BOUND_MSG_GETBBOX);
		self->fReplyState = SLIM_SVG_BOUND_REPLY_NORMAL;

		if (TSVGBBoxRect_IsNull(&(self->fMsgResult.fItem.uBbox))) {
			return SLIM_SVG_E_DOM_NULL;
		}

		SLIM_FXP_SET_INT(*out_x, self->fMsgResult.fItem.uBbox.fBase.fX);
		SLIM_FXP_SET_INT(*out_y, self->fMsgResult.fItem.uBbox.fBase.fY);
		SLIM_FXP_SET_INT(*out_width, self->fMsgResult.fItem.uBbox.fBase.fWidth);
		SLIM_FXP_SET_INT(*out_height, self->fMsgResult.fItem.uBbox.fBase.fHeight);
		return SLIM_SVG_E_DOM_SUCCESS;
	case SLIM_SVG_BOUND_REPLY_WAIT:
		return SLIM_SVG_E_DOM_YIELD;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_SVG_E_DOM_GENERIC;
	}
}

slim_int
TSVGBound_SVGLocatable_getScreenBBox(TSVGBound *self, slim_pix in_bpix, slim_fxp *out_x, slim_fxp *out_y, slim_fxp *out_width, slim_fxp *out_height)
{
	TSVGDocument *doc;

	switch(self->fReplyState){
	case SLIM_SVG_BOUND_REPLY_NORMAL:
		doc = TSVGBound_Document(self);
		if (!TSVGDocument_IsChained(doc, in_bpix)) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOTFOUND;
		}
		if (!TSVGBoundQueue_Post_getScreenBBox(TSVGBound_MessageQueue(self), in_bpix)) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOMEM;
		}
		self->fReplyState = SLIM_SVG_BOUND_REPLY_WAIT;
		self->fWaitMsg = SLIM_SVG_BOUND_MSG_GETSCREENBBOX;
		return SLIM_SVG_E_DOM_YIELD;
	case SLIM_SVG_BOUND_REPLY_REPLIED:
		SLIM_ASSERT(self->fWaitMsg == SLIM_SVG_BOUND_MSG_GETSCREENBBOX);
		*out_x = self->fMsgResult.fItem.uRect.fX;
		*out_y = self->fMsgResult.fItem.uRect.fY;
		*out_width = self->fMsgResult.fItem.uRect.fWidth;
		*out_height = self->fMsgResult.fItem.uRect.fHeight;
		self->fReplyState = SLIM_SVG_BOUND_REPLY_NORMAL;
		return SLIM_SVG_E_DOM_SUCCESS;
	case SLIM_SVG_BOUND_REPLY_WAIT:
		return SLIM_SVG_E_DOM_YIELD;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_SVG_E_DOM_GENERIC;
	}
}

slim_int
TSVGBound_SVGSVGElement_getCurrentTime(TSVGBound* self, slim_pix in_bpix, slim_fxp *out_time)
{
	switch(self->fReplyState){
	case SLIM_SVG_BOUND_REPLY_NORMAL:
		if (!TSVGBoundQueue_Post_getCurrentTime(TSVGBound_MessageQueue(self), in_bpix)) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOMEM;
		}
		self->fReplyState = SLIM_SVG_BOUND_REPLY_WAIT;
		self->fWaitMsg = SLIM_SVG_BOUND_MSG_GETCURRENTTIME;
		return SLIM_SVG_E_DOM_YIELD;
	case SLIM_SVG_BOUND_REPLY_REPLIED:
		SLIM_ASSERT(self->fWaitMsg == SLIM_SVG_BOUND_MSG_GETCURRENTTIME);
		*out_time = self->fMsgResult.fItem.uFxp;
		self->fReplyState = SLIM_SVG_BOUND_REPLY_NORMAL;
		return SLIM_SVG_E_DOM_SUCCESS;
	case SLIM_SVG_BOUND_REPLY_WAIT:
		return SLIM_SVG_E_DOM_YIELD;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_SVG_E_DOM_GENERIC;
	}
}

slim_int
TSVGBound_SVGSVGElement_setCurrentTime(TSVGBound* self, slim_pix in_bpix, slim_fxp in_time)
{
	slim_bool bret;
	TMessageQueue *queue = TSVGBound_MessageQueue(self);

	bret = TSVGBoundQueue_Post_setCurrentTime(queue, in_bpix, in_time);
	if (!bret) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}
	return SLIM_SVG_E_DOM_SUCCESS;
}

slim_int
TSVGBound_SVGLocatable_getScreenCTM(TSVGBound* self, slim_pix in_bpix, TFXPTransform* out_trfm)
{
	TSVGDocument *doc;

	switch(self->fReplyState){
	case SLIM_SVG_BOUND_REPLY_NORMAL:
		doc = TSVGBound_Document(self);
		if (!TSVGDocument_IsChained(doc, in_bpix)) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOTFOUND;
		}
		if (!TSVGBoundQueue_Post_getScreenCTM(TSVGBound_MessageQueue(self), in_bpix)) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOMEM;
		}
		self->fReplyState = SLIM_SVG_BOUND_REPLY_WAIT;
		self->fWaitMsg = SLIM_SVG_BOUND_MSG_GETSCREENCTM;
		return SLIM_SVG_E_DOM_YIELD;
	case SLIM_SVG_BOUND_REPLY_REPLIED:
		SLIM_ASSERT(self->fWaitMsg == SLIM_SVG_BOUND_MSG_GETSCREENCTM);
		*out_trfm = self->fMsgResult.fItem.uTransform;
		self->fReplyState = SLIM_SVG_BOUND_REPLY_NORMAL;
		return SLIM_SVG_E_DOM_SUCCESS;
	case SLIM_SVG_BOUND_REPLY_WAIT:
		return SLIM_SVG_E_DOM_YIELD;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_SVG_E_DOM_GENERIC;
	}
}

slim_int
TSVGBound_RenderedElement(TSVGBound* self, slim_int in_x, slim_int in_y, slim_pix *out_bpix)
{
	switch(self->fReplyState){
	case SLIM_SVG_BOUND_REPLY_NORMAL:
		if (!TSVGBoundQueue_Post_RenderedElement(TSVGBound_MessageQueue(self), in_x, in_y)) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOMEM;
		}
		self->fReplyState = SLIM_SVG_BOUND_REPLY_WAIT;
		self->fWaitMsg = SLIM_SVG_BOUND_MSG_RENDEREDELEMENT;
		return SLIM_SVG_E_DOM_YIELD;
	case SLIM_SVG_BOUND_REPLY_REPLIED:
		SLIM_ASSERT(self->fWaitMsg == SLIM_SVG_BOUND_MSG_RENDEREDELEMENT);
		*out_bpix = self->fMsgResult.fItem.uPix;
		self->fReplyState = SLIM_SVG_BOUND_REPLY_NORMAL;
		return SLIM_SVG_E_DOM_SUCCESS;
	case SLIM_SVG_BOUND_REPLY_WAIT:
		return SLIM_SVG_E_DOM_YIELD;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_SVG_E_DOM_GENERIC;
	}
}

static slim_int
TSVGBound_SVGElement_setFocus(TSVGBound *self, slim_pix in_elem_pix)
{
	TMessageQueue *queue = TSVGBound_MessageQueue(self);
	
	if (!TSVGBoundQueue_Post_Msg(queue, in_elem_pix, SLIM_SVG_BOUND_MSG_SETFOCUS)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}

	return SLIM_SVG_E_DOM_SUCCESS;
}

static slim_int
TSVGDocument_BoxMakeAttributeString(TSVGDocument* self, slim_pix in_bpix, slim_int in_atid, TString* out_str)
{
	slim_int off, len;
	slim_char* s;
	slim_bool found;

	*out_str = slim_nil;
	found = TSVGDocument_BoxFindAttributeByTKID(self, in_bpix, in_atid, &off, &len);
	if (!found) {
		return SLIM_E_NOTFOUND;
	}

	s = TSVGDocument_LockContentString(self, off);
	*out_str = String_NewSS(s, len);
	TSVGDocument_UnlockContentString(self);

	if (!(*out_str)) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

slim_int
TSVGBound_SVGElement_id(TSVGBound *self, slim_pix in_pix, TString *out_str)
{
	slim_int err;
	TSVGDocument* doc;
	
	doc = TSVGBound_Document(self);
	err = TSVGDocument_BoxMakeAttributeString(doc, in_pix, SLIM_TKID_SVGAT_id, out_str);
	switch (err) {
	case SLIM_E_OK:
	case SLIM_E_NOTFOUND:
		return SLIM_SVG_E_DOM_SUCCESS;
	case SLIM_E_NOMEM:
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_SVG_E_DOM_GENERIC;
	}

}

slim_int
TSVGBound_TraitAccess_setId(TSVGBound *self, slim_pix in_bpix, slim_char *in_val, slim_int in_val_len)
{
	slim_int iret;

	iret = TSVGBound_TraitAccess_setTraitAttr(self, in_bpix, SLIM_T("id"), 2, in_val, in_val_len);
	if (SLIM_E_OK != iret) {
		SLIM_SVG_TRACE();
		SLIM_ASSERT(SLIM_E_NOMEM == iret);
		return SLIM_SVG_E_DOM_NOMEM;
	}

	return SLIM_SVG_E_DOM_SUCCESS;
}

slim_int
TSVGBound_SVGElement_localName(TSVGBound *self, slim_pix in_pix, TString *out_str)
{
	slim_int elem_id;
	TSVGElementInfo *info;
	
	elem_id = TSVGBound_BoxElementID(self, in_pix);

	info = SVGElementInfo_GetItem(elem_id);
	*out_str = String_NewSS(TSVGElementInfo_NameCS(info), TSVGElementInfo_NameLen(info));
	if (!(*out_str)) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

slim_int
TSVGBound_SVGElement_namespaceURI(TSVGBound *self, slim_pix in_pix, TString *out_str)
{
	*out_str = String_NewCS(SLIM_SVG_XMLNS_STRING);	/* TODO: get proper xmlns for element */
	if (!(*out_str)) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

static slim_int
TSVGBound_SVGSVGElement_animationsPaused(TSVGBound *self, slim_pix in_elem_pix, slim_bool *out_paused)
{
	switch(self->fReplyState){
	case SLIM_SVG_BOUND_REPLY_NORMAL:
		if (!TSVGBoundQueue_Post_animationsPaused(TSVGBound_MessageQueue(self), in_elem_pix))
			return SLIM_SVG_E_DOM_NOMEM;
		self->fReplyState = SLIM_SVG_BOUND_REPLY_WAIT;
		self->fWaitMsg = SLIM_SVG_BOUND_MSG_ANIMATIONSPAUSED;
		return SLIM_SVG_E_DOM_YIELD;
	case SLIM_SVG_BOUND_REPLY_REPLIED:
		SLIM_ASSERT(self->fWaitMsg == SLIM_SVG_BOUND_MSG_ANIMATIONSPAUSED);
		*out_paused = self->fMsgResult.fItem.uBool;
		self->fReplyState = SLIM_SVG_BOUND_REPLY_NORMAL;
		return SLIM_SVG_E_DOM_SUCCESS;
	case SLIM_SVG_BOUND_REPLY_WAIT:
		return SLIM_SVG_E_DOM_YIELD;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_SVG_E_DOM_GENERIC;
	}
}

static slim_int
TSVGBound_SVGSVGElement_pauseAnimations(TSVGBound *self, slim_pix in_elem_pix)
{
	TMessageQueue *queue = TSVGBound_MessageQueue(self);
	
	if (!TSVGBoundQueue_Post_Msg(queue, in_elem_pix, SLIM_SVG_BOUND_MSG_PAUSEANIMATIONS)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}

	return SLIM_SVG_E_DOM_SUCCESS;
}

static slim_int
TSVGBound_SVGSVGElement_unpauseAnimations(TSVGBound *self, slim_pix in_elem_pix)
{
	TMessageQueue *queue = TSVGBound_MessageQueue(self);
	
	if (!TSVGBoundQueue_Post_Msg(queue, in_elem_pix, SLIM_SVG_BOUND_MSG_UNPAUSEANIMATIONS)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}

	return SLIM_SVG_E_DOM_SUCCESS;
}

static slim_int
TSVGBound_SVGSVGElement_viewport(TSVGBound *self, slim_pix in_elem_pix, TFXPRect* out_rect)
{
	switch(self->fReplyState){
	case SLIM_SVG_BOUND_REPLY_NORMAL:
		if (!TSVGBoundQueue_Post_Msg(TSVGBound_MessageQueue(self), in_elem_pix, SLIM_SVG_BOUND_MSG_VIEWPORT)) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOMEM;
		}
		self->fReplyState = SLIM_SVG_BOUND_REPLY_WAIT;
		self->fWaitMsg = SLIM_SVG_BOUND_MSG_VIEWPORT;
		return SLIM_SVG_E_DOM_YIELD;
	case SLIM_SVG_BOUND_REPLY_REPLIED:
		SLIM_ASSERT(self->fWaitMsg == SLIM_SVG_BOUND_MSG_VIEWPORT);
		TFXPRect_Copy(out_rect, &(self->fMsgResult.fItem.uRect));
		self->fReplyState = SLIM_SVG_BOUND_REPLY_NORMAL;
		return SLIM_SVG_E_DOM_SUCCESS;
	case SLIM_SVG_BOUND_REPLY_WAIT:
		return SLIM_SVG_E_DOM_YIELD;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_SVG_E_DOM_GENERIC;
	}
}

slim_int
TSVGBound_SVGSVGElement_currentScale(TSVGBound *self, slim_pix in_elem_pix, slim_fxp* out_fxp)
{
	switch(self->fReplyState){
	case SLIM_SVG_BOUND_REPLY_NORMAL:
		if (!TSVGBoundQueue_Post_Msg(TSVGBound_MessageQueue(self), in_elem_pix, SLIM_SVG_BOUND_MSG_CURRENTSCALE)) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOMEM;
		}
		self->fReplyState = SLIM_SVG_BOUND_REPLY_WAIT;
		self->fWaitMsg = SLIM_SVG_BOUND_MSG_CURRENTSCALE;
		return SLIM_SVG_E_DOM_YIELD;
	case SLIM_SVG_BOUND_REPLY_REPLIED:
		SLIM_ASSERT(self->fWaitMsg == SLIM_SVG_BOUND_MSG_CURRENTSCALE);
		SLIM_FXP_SET(*out_fxp, self->fMsgResult.fItem.uFxp);
		self->fReplyState = SLIM_SVG_BOUND_REPLY_NORMAL;
		return SLIM_SVG_E_DOM_SUCCESS;
	case SLIM_SVG_BOUND_REPLY_WAIT:
		return SLIM_SVG_E_DOM_YIELD;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_SVG_E_DOM_GENERIC;
	}
}

slim_int
TSVGBound_SVGSVGElement_setCurrentScale(TSVGBound *self, slim_pix in_elem_pix, slim_fxp in_fxp)
{
	slim_bool bret;
	TMessageQueue *queue = TSVGBound_MessageQueue(self);

	if (SLIM_FXP_EQL(in_fxp, cSlim_fxp_zero)){
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_INVALID_ACCESS_ERR;
	}
	if (SLIM_FXP_LT(in_fxp, cSlim_fxp_zero)) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_INVALID;
	}

	bret = TSVGBoundQueue_Post_setCurrentScale(queue, in_elem_pix, in_fxp);
	if (!bret) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}

	return SLIM_SVG_E_DOM_SUCCESS;
}

slim_int
TSVGBound_SVGSVGElement_currentRotate(TSVGBound *self, slim_pix in_elem_pix, slim_fxp* out_fxp)
{
	switch(self->fReplyState){
	case SLIM_SVG_BOUND_REPLY_NORMAL:
		if (!TSVGBoundQueue_Post_Msg(TSVGBound_MessageQueue(self), in_elem_pix, SLIM_SVG_BOUND_MSG_CURRENTROTATE)) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOMEM;
		}
		self->fReplyState = SLIM_SVG_BOUND_REPLY_WAIT;
		self->fWaitMsg = SLIM_SVG_BOUND_MSG_CURRENTROTATE;
		return SLIM_SVG_E_DOM_YIELD;
	case SLIM_SVG_BOUND_REPLY_REPLIED:
		SLIM_ASSERT(self->fWaitMsg == SLIM_SVG_BOUND_MSG_CURRENTROTATE);
		SLIM_FXP_SET(*out_fxp, self->fMsgResult.fItem.uFxp);
		self->fReplyState = SLIM_SVG_BOUND_REPLY_NORMAL;
		return SLIM_SVG_E_DOM_SUCCESS;
	case SLIM_SVG_BOUND_REPLY_WAIT:
		return SLIM_SVG_E_DOM_YIELD;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_SVG_E_DOM_GENERIC;
	}
}

slim_int
TSVGBound_SVGSVGElement_setCurrentRotate(TSVGBound *self, slim_pix in_elem_pix, slim_fxp in_fxp)
{
	slim_bool bret;
	TMessageQueue *queue = TSVGBound_MessageQueue(self);

	bret = TSVGBoundQueue_Post_setCurrentRotate(queue, in_elem_pix, in_fxp);
	if (!bret) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}
	return SLIM_SVG_E_DOM_SUCCESS;
}

slim_int
TSVGBound_SVGSVGElement_currentTranslate(TSVGBound *self, slim_pix in_elem_pix, TFXPTuple* out_tuple)
{
	switch(self->fReplyState){
	case SLIM_SVG_BOUND_REPLY_NORMAL:
		if (!TSVGBoundQueue_Post_Msg(TSVGBound_MessageQueue(self), in_elem_pix, SLIM_SVG_BOUND_MSG_CURRENTTRANSLATE)) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOMEM;
		}
		self->fReplyState = SLIM_SVG_BOUND_REPLY_WAIT;
		self->fWaitMsg = SLIM_SVG_BOUND_MSG_CURRENTTRANSLATE;
		return SLIM_SVG_E_DOM_YIELD;
	case SLIM_SVG_BOUND_REPLY_REPLIED:
		SLIM_ASSERT(self->fWaitMsg == SLIM_SVG_BOUND_MSG_CURRENTTRANSLATE);
		SLIM_FXP_SET(*out_tuple, self->fMsgResult.fItem.uTuple);
		self->fReplyState = SLIM_SVG_BOUND_REPLY_NORMAL;
		return SLIM_SVG_E_DOM_SUCCESS;
	case SLIM_SVG_BOUND_REPLY_WAIT:
		return SLIM_SVG_E_DOM_YIELD;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_SVG_E_DOM_GENERIC;
	}
}


slim_bool
TSVGBound_IsChained(TSVGBound *self, slim_pix in_bpix)
{
	return TSVGDocument_IsChained(TSVGBound_Document(self), in_bpix);
}

static slim_bool
TSVGBound_IsAncestor(TSVGBound *self, slim_pix in_bpix, slim_pix in_may_parent)
{
	return TSVGDocument_IsAncestor(TSVGBound_Document(self), in_bpix, in_may_parent);
}

slim_bool
TSVGBound_IsAncestorOrSelf(TSVGBound *self, slim_pix in_bpix, slim_pix in_may_parent)
{
	if (in_bpix == in_may_parent)
		return slim_true;
	return TSVGBound_IsAncestor(self, in_bpix, in_may_parent);
}

slim_bool
TSVGBound_IsChild(TSVGBound *self, slim_pix in_bpix, slim_pix in_child)
{
	slim_pix pix;
	TSVGDocument *doc = TSVGBound_Document(self);
	pix = TSVGDocument_FirstChild(doc, in_bpix);
	while (pix) {
		if (pix == in_child)
			return slim_true;
		pix = TSVGDocument_NextItem(doc, pix);
	}
	return slim_false;
}

slim_int
TSVGBound_Node_removeChild(TSVGBound *self, slim_pix in_bpix, slim_pix in_child, slim_pix *out_pix)
{
	switch(self->fReplyState){
	case SLIM_SVG_BOUND_REPLY_NORMAL:
		if (!TSVGBound_IsChild(self, in_bpix, in_child)) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOT_FOUND_ERR;
		}

		if (!TSVGDocument_BoxIsRemovable(TSVGBound_Document(self), in_child)) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
		}
		if (!TSVGBoundQueue_Post_Msg(TSVGBound_MessageQueue(self), in_child, SLIM_SVG_BOUND_MSG_REMOVECHILD)) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOMEM;
		}
		self->fReplyState = SLIM_SVG_BOUND_REPLY_WAIT;
		self->fWaitMsg = SLIM_SVG_BOUND_MSG_REMOVECHILD;
		return SLIM_SVG_E_DOM_YIELD;
	case SLIM_SVG_BOUND_REPLY_REPLIED:
		SLIM_ASSERT(self->fWaitMsg == SLIM_SVG_BOUND_MSG_REMOVECHILD);
		SLIM_ASSERT(self->fMsgResult.fItem.uPix == in_child);
		if (out_pix)
			*out_pix = self->fMsgResult.fItem.uPix;
		self->fReplyState = SLIM_SVG_BOUND_REPLY_NORMAL;
		return SLIM_SVG_E_DOM_SUCCESS;
	case SLIM_SVG_BOUND_REPLY_WAIT:
		return SLIM_SVG_E_DOM_YIELD;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_SVG_E_DOM_GENERIC;
	}
}

slim_bool
TSVGBound_StartAppend(TSVGBound *self, slim_pix in_bpix, slim_pix in_child)
{
	if (!TSVGBoundQueue_Post_appendChild(TSVGBound_MessageQueue(self), in_bpix, in_child)){
		SLIM_SVG_TRACE();
		return slim_false;
	}
	self->fReplyState = SLIM_SVG_BOUND_REPLY_WAIT;
	self->fWaitMsg = SLIM_SVG_BOUND_MSG_APPENDCHILD;
	return slim_true;
}

slim_int
TSVGBound_StartInsertBefore(TSVGBound *self, slim_pix in_bpix, slim_pix in_child, slim_pix in_ref_child)
{
	if (!TSVGBoundQueue_Post_insertBefore(TSVGBound_MessageQueue(self), in_bpix, in_child, in_ref_child)){
		SLIM_SVG_TRACE();
		return slim_false;
	}
	self->fReplyState = SLIM_SVG_BOUND_REPLY_WAIT;
	self->fWaitMsg = SLIM_SVG_BOUND_MSG_INSERTBEFORE;
	return slim_true;
}



static void
TSVGBound_SetMsgResult(TSVGBound *self, TSVGBoundMsgResult *in_res)
{
	SLIM_ASSERT(self->fReplyState == SLIM_SVG_BOUND_REPLY_WAIT);
	slim_memcpy(&self->fMsgResult , in_res, sizeof(TSVGBoundMsgResult));
	self->fReplyState = SLIM_SVG_BOUND_REPLY_REPLIED;
}

void
TSVGBound_SetMsgResultRect(TSVGBound *self, TFXPRect *in_rect)
{
	TSVGBoundMsgResult res;
	res.fItem.uRect = *in_rect;
	TSVGBound_SetMsgResult(self, &res);
}

void
TSVGBound_SetMsgResultBBox(TSVGBound *self, TSVGBBoxRect *in_bbox)
{
	TSVGBoundMsgResult res;
	res.fItem.uBbox = *in_bbox;
	TSVGBound_SetMsgResult(self, &res);
}

void
TSVGBound_SetMsgResultPix(TSVGBound *self, slim_pix in_pix)
{
	TSVGBoundMsgResult res;
	res.fItem.uPix = in_pix;
	TSVGBound_SetMsgResult(self, &res);
}

void
TSVGBound_SetMsgResultFxp(TSVGBound *self, slim_fxp in_fxp)
{
	TSVGBoundMsgResult res;
	res.fItem.uFxp = in_fxp;
	TSVGBound_SetMsgResult(self, &res);
}

void
TSVGBound_SetMsgResultBool(TSVGBound *self, slim_bool in_bool)
{
	TSVGBoundMsgResult res;
	res.fItem.uBool = in_bool;
	TSVGBound_SetMsgResult(self, &res);
}

void
TSVGBound_SetMsgResultTransform(TSVGBound *self, TFXPTransform* in_trfm)
{
	TSVGBoundMsgResult res;
	res.fItem.uTransform = *in_trfm;
	TSVGBound_SetMsgResult(self, &res);
}

void
TSVGBound_SetMsgResultTuple(TSVGBound *self, TFXPTuple* in_tuple)
{
	TSVGBoundMsgResult res;
	res.fItem.uTuple = *in_tuple;
	TSVGBound_SetMsgResult(self, &res);
}

static slim_bool
TSVGBound_IsStateWaitReply(TSVGBound *self)
{
	return (self->fReplyState == SLIM_SVG_BOUND_REPLY_WAIT);
}

static slim_bool
TSVGBound_IsStateReplied(TSVGBound *self)
{
	return (self->fReplyState == SLIM_SVG_BOUND_REPLY_REPLIED);
}

TSideEffectUpdate *
TSVGBound_SideEffectUpdate(TSVGBound *self)
{
	return &self->fUpdate;
}

static int
TSVGBound_SVGGlobal_alert(TSVGBound *self, slim_char *in_s, slim_int in_len)
{
	TMessageQueue *queue;
	queue = TSVGBound_MessageQueue(self);

	switch(self->fReplyState){
	case SLIM_SVG_BOUND_REPLY_NORMAL:
		if (!TSVGBoundQueue_Post_alert(queue, in_s, in_len)) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOMEM;
		}
		self->fReplyState = SLIM_SVG_BOUND_REPLY_WAIT;
		self->fWaitMsg = SLIM_SVG_BOUND_MSG_ALERT;
		return SLIM_SVG_E_DOM_YIELD;
	case SLIM_SVG_BOUND_REPLY_REPLIED:
		SLIM_ASSERT(self->fWaitMsg == SLIM_SVG_BOUND_MSG_ALERT);
		self->fReplyState = SLIM_SVG_BOUND_REPLY_NORMAL;
		return SLIM_SVG_E_DOM_SUCCESS;
	case SLIM_SVG_BOUND_REPLY_WAIT:
		return SLIM_SVG_E_DOM_YIELD;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_SVG_E_DOM_GENERIC;
	}
}

/* path */
slim_int
TSVGPath_GetSegment(TSVGPath *self, slim_int in_cmd_idx, slim_int *out_cmd)
{
	slim_int err;
	slim_int cmd;

	err = FXPCode_ItemTypeAt(self->fClass, &self->fCode, in_cmd_idx, &cmd);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	switch(cmd) {
	case SLIM_FXP_CODE_PATH_M:
		*out_cmd = SLIM_SVG_DOM_PATH_MOVE_TO;
		break;
	case SLIM_FXP_CODE_PATH_L:
		*out_cmd = SLIM_SVG_DOM_PATH_LINE_TO;
		break;
	case SLIM_FXP_CODE_PATH_Q:
		*out_cmd = SLIM_SVG_DOM_PATH_QUAD_TO;
		break;
	case SLIM_FXP_CODE_PATH_C:
		*out_cmd = SLIM_SVG_DOM_PATH_CURVE_TO;
		break;
	case SLIM_FXP_CODE_PATH_Z:
		*out_cmd = SLIM_SVG_DOM_PATH_CLOSE;
		break;
	case SLIM_FXP_CODE_PATH_H:
	case SLIM_FXP_CODE_PATH_V:	
	case SLIM_FXP_CODE_PATH_S:
	case SLIM_FXP_CODE_PATH_T:
	case SLIM_FXP_CODE_PATH_A:
		/* TODO: impl */
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	return SLIM_E_OK;
}

slim_int
TSVGPath_GetSegmentParam(TSVGPath *self, slim_int in_cmd_idx, slim_int in_param_idx, slim_fxp *out_param)
{
	slim_int err;

	err = FXPCode_ParamAt(self->fClass, &self->fCode, in_cmd_idx, in_param_idx, out_param);
	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);

	return err;
}

slim_int
TSVGPath_SeekSegmentParam(TSVGPath *self, slim_int in_idx, slim_fxp *out_param)
{
	slim_int err;

	err = FXPCode_SeekParam(self->fClass, &self->fCode, in_idx, out_param);
	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);

	return err;
}

void
TSVGBound_InitSVGPath(TSVGBound *self, TSVGPath *out_path)
{
	out_path->fClass = TSVGDocument_CodeClass(TSVGBound_Document(self));
}

/* --- for js related ---- */

/*
 #define SLIM_CONFIG_DEBUG_SVG_DOM_JSLOCK
 */

#ifdef SLIM_CONFIG_DEBUG_SVG_DOM_JSLOCK
static void TSVGBind_Debug_ElementLockCount(TSVGBind *self, slim_pix in_elem_pix, TJSObject in_obj, char *in_filename, slim_int in_line);
static void TSVGBind_Debug_EventLockCount(TSVGBind *self, slim_pix in_evtthrd_pix, TJSObject in_obj, char *in_filename, slim_int in_line);
static void TJSObject_Debug_GenericLockCount(TJSClass *in_class, TJSObject in_obj, char *in_filename, slim_int in_line, slim_char *in_type);
#define SLIM_SVGBIND_ELEM_DUMP(self, elem, obj) TSVGBind_Debug_ElementLockCount((self), (elem), (obj), __FILE__, __LINE__)
#define SLIM_SVGBIND_EVT_DUMP(self, evt, obj) TSVGBind_Debug_EventLockCount((self), (evt), (obj), __FILE__, __LINE__)
#define SLIM_SVGBIND_GENERIC_DUMP(self, obj, type) TJSObject_Debug_GenericLockCount((self)->fJSClass, (obj), __FILE__, __LINE__, (type))
#define SLIM_JSCLASS_GENERIC_DUMP(classe, obj, type) TJSObject_Debug_GenericLockCount((classe), (obj), __FILE__, __LINE__, (type))
#else
#define SLIM_SVGBIND_ELEM_DUMP(self, elem, obj) ((void*)0)
#define SLIM_SVGBIND_EVT_DUMP(self, evt, obj) ((void*)0)
#define SLIM_SVGBIND_GENERIC_DUMP(self, obj, type) ((void*)0)
#define SLIM_JSCLASS_GENERIC_DUMP(classe, obj, type) ((void*)0)
#endif

#define TSVGBindTree_TreeInitialize(self) (TTree_Initialize(&(self)->fBindTree))
#define TSVGBindTree_TreeFinalize(self) (TTree_Finalize(&(self)->fBindTree))
#define TSVGBindTree_MakeEmpty(self) (TTree_MakeEmpty(&(self)->fBindTree))
#define TSVGBindTree_Root(self) (TTree_Root(&(self)->fBindTree))
#define TSVGBindTree_SetRoot(self,pix) (TTree_SetRoot(&(self)->fBindTree,(pix)))
#define TSVGBindTree_ParentItem(self,pix) (TTree_Parent(&(self)->fBindTree,(pix)))
#define TSVGBindTree_FirstChild(self,pix) (TTree_FirstChild(&(self)->fBindTree,(pix)))
#define TSVGBindTree_LastChild(self,pix) (TTree_LastChild(&(self)->fBindTree,(pix)))
#define TSVGBindTree_NextItem(self,pix) (TTree_Next(&(self)->fBindTree,(pix)))
#define TSVGBindTree_PrevItem(self,pix) (TTree_Prev(&(self)->fBindTree,(pix)))
#define TSVGBindTree_NewItem(self,size) (TTree_ZeroNewItem(&(self)->fBindTree,(size)))
#define TSVGBindTree_ZeroNewItem(self,size) (TTree_ZeroNewItem(&(self)->fBindTree,(size)))
#define TSVGBindTree_RemoveItem(self,pix) (TTree_Remove(&(self)->fBindTree,(pix)))
#define TSVGBindTree_LockItem(self,pix) (TTree_LockItem(&(self)->fBindTree,(pix)))
#define TSVGBindTree_UnlockItem(self,pix) (TTree_UnlockItem(&(self)->fBindTree,(pix)))
#define TSVGBindTree_LocateItem(self,pix) (TTree_LocateItem(&(self)->fBindTree,(pix)))
#define TSVGBindTree_UnlocateItem(self,pix) (TTree_UnlocateItem(&(self)->fBindTree,(pix)))
#define TSVGBindTree_ChainChildFirst(self,parent,pix) (TTree_ChainChildFirst(&(self)->fBindTree,(parent),(pix)))
#define TSVGBindTree_ChainChildLast(self,parent,pix) (TTree_ChainChildLast(&(self)->fBindTree,(parent),(pix)))
#define TSVGBindTree_ChainChildAfter(self,parent,after,pix) (TTree_ChainChildAfter(&(self)->fBindTree,(parent),(after),(pix)))
#define TSVGBindTree_ChainChildBefore(self,parent,before,pix) (TTree_ChainChildBefore(&(self)->fBindTree,(parent),(before),(pix)))
#define TSVGBindTree_UnchainItem(self,pix) (TTree_Unchain(&(self)->fBindTree,(pix)))
#define TSVGBindTree_GetItem(self,pix,buf,sz) (TTree_GetItem(&(self)->fBindTree,(pix),(buf),(sz)))
#define TSVGBindTree_SetItem(self,pix,buf,sz) (TTree_SetItem(&(self)->fBindTree,(pix),(buf),(sz)))

#define TSVGBindTree_Initialize(self) (TSVGBindTree_TreeInitialize((self)))
#define TSVGBindTree_Finalize(self) (TSVGBindTree_TreeFinalize((self)))

#define TSVGBindTree_BeginVisit(self, pix, visit) TTree_BeginVisit(&(self)->fBindTree, (pix), (visit))
#define TSVGBindTree_EndVisit(self, visit) TTree_EndVisit(&(self)->fBindTree, (visit))
#define TSVGBindTree_VisitFirstChild(self, visit) TTree_VisitFirstChild(&(self)->fBindTree, (visit))
#define TSVGBindTree_VisitLastChild(self, visit) TTree_VisitLastChild(&(self)->fBindTree, (visit))
#define TSVGBindTree_VisitAt(self, pix, visit) TTree_VisitAt(&(self)->fBindTree, (pix), (visit))
#define TSVGBindTree_VisitNext(self, visit) TTree_VisitNext(&(self)->fBindTree, (visit))
#define TSVGBindTree_VisitPrev(self, visit) TTree_VisitPrev(&(self)->fBindTree, (visit))

#include <slim/private/www/ml/svg/svgdoc.h>

#define TSVGBind_NewItem(self, size) (TSVGBindTree_NewItem(&(self)->fTree, (size)))
#define TSVGBind_RemoveItem(self, pix) (TSVGBindTree_RemoveItem(&(self)->fTree, (pix)))
#define TSVGBind_ChainChildLast(self, parent, pix) (TSVGBindTree_ChainChildLast(&(self)->fTree, (parent), (pix)))
#define TSVGBind_LockThread(self, pix) (TSVGBindTree_LockItem(&(self)->fTree, (pix)))
#define TSVGBind_UnlockThread(self, pix) (TSVGBindTree_UnlockItem(&(self)->fTree, (pix)))
#define TSVGBind_FirstChild(self, pix) (TSVGBindTree_FirstChild(&(self)->fTree, (pix)))
#define TSVGBind_NextItem(self, pix) (TSVGBindTree_NextItem(&(self)->fTree, (pix)))
#define TSVGBind_LockBox(self, pix) (TSVGBound_LockBox((self)->fBound, (pix)))
#define TSVGBind_UnlockBox(self, pix) (TSVGBound_UnlockBox((self)->fBound, (pix)))
#define TSVGBind_ParentBox(self, pix) (TSVGBound_ParentBox((self)->fBound, (pix)))


static void TSVGBind_ReleaseOutlineJSObj(TSVGBind *self);
static TJSClass* TSVGBind_JSClass(TSVGBind *self);
static void TSVGBind_EventThreadDelete(TSVGBind *self, slim_pix in_thrd_pix);
static void TSVGBind_EventThreadDefaultAction(TSVGBind *self, slim_pix in_thrd_pix);
static void TSVGBind_DeleteEventThreads(TSVGBind *self);

static void TSVGBind_TidyDocumentObject(TSVGBind *self);
SLIM_PROTECTED slim_bool TSVGBind_InitDocumentObject(TSVGBind *self, TJSThread in_thrd);

static TJSObject TJSThread_SVGRectObjNew(TJSThread self, slim_fxp in_x, slim_fxp in_y, slim_fxp in_width, slim_fxp in_height);
static TJSObject TJSThread_SVGPointObjNew(TJSThread self, slim_fxp in_x, slim_fxp in_y);
static TJSObject TJSThread_SVGExceptionObjNew(TJSThread self, slim_int in_code, slim_char* in_msg, slim_int in_msg_len);

static slim_bool TJSThread_SVG_ThrowExceptionSS(TJSThread self, slim_int in_code, slim_char* in_msg, slim_int in_msg_len);
#define TJSThread_SVG_ThrowExceptionCS(self, code, msg) TJSThread_SVG_ThrowExceptionSS(self, code, msg, slim_strlen(msg)) 
#define TJSThread_SVG_ThrowException(self, code) TJSThread_SVG_ThrowExceptionSS(self, code, slim_nil, 0) 

static slim_bool TJSValue_SVG_SetSS(TJSValue *self, slim_char *in_s, slim_int in_len);
#define          TJSValue_SVG_SetCS(self, in_s) TJSValue_SVG_SetSS(self, in_s, slim_strlen(in_s))

#define TSVGListenerItem_IsSameLang(item, lang) (((item)->fType == SLIM_SVG_LISTENER_TYPE_DOM) && ((item)->u.DOM.fLang == (lang))) 
#define TSVGListenerItem_IsJSListener(item) (TSVGListenerItem_IsSameLang((item),  SLIM_SVG_DOM_LISTENER_JS)) 

#ifdef SLIM_CONFIG_DEBUG
static slim_int TSVGBind_Debug_ObjLockCount(TSVGBind *self, TJSObject in_obj);
#endif

enum {
	SLIM_SVG_BIND_STATE_EVALUATE_SCRIPT,
	SLIM_SVG_BIND_STATE_EVENT_HANDLE,
	SLIM_SVG_BIND_STATE_types
};

/* thread */
#define SLIM_SVG_DOMEVENT_FLAG_BUBBLESUP 		0x00000001
#define SLIM_SVG_DOMEVENT_FLAG_CANCELABLE 		0x00000002
#define SLIM_SVG_DOMEVENT_FLAG_STOPPROP 		0x00000004
#define SLIM_SVG_DOMEVENT_FLAG_CANCELED 		0x00000008

enum {
	SLIM_SVG_DOMEVENT_AT_TARGET,
	SLIM_SVG_DOMEVENT_BUBBLING_PHASE,
	SLIM_SVG_DOMEVENT_PHASES
};

struct TSVGBindEventThread_ {
	slim_pix fCurrentOutline;
	slim_pix fTargetOutline;
	slim_pix fCurrentListener;
	slim_int fEventFlag;
	slim_int fEventPhase;
	slim_int fEventType; /* fEvent also has this */
	TJSThread fThread;
	TJSObject fEvent;
	TSVGUIEvent fOrgEvent;
};
typedef struct TSVGBindEventThread_ TSVGBindEventThread;


struct TSVGBindEventItem_ {
	TMessageItem fBase;
	slim_pix fStartOutline;
	TSVGUIEvent fOrgEvent;
};
typedef struct TSVGBindEventItem_ TSVGBindEventItem;


static void
SVGBindEventQueue_TidyItem(TMessageQueue* self, TMessageItem* in_item)
{
	/* do nothing */
}


SLIM_PRIVATE SLIM_ROM TMessageQueueClass cSlim_SVG_BindEventQueueClass
= { sizeof(TSVGBindEventItem), SVGBindEventQueue_TidyItem} ;

static slim_bool
TSVGBind_HasQueuedEvent(TSVGBind *self)
{
	return TMessageQueue_HasMessage(&self->fEventQueue);
}

static void
TSVGBind_GetQueuedEvent(TSVGBind *self, TSVGBindEventItem *out_evt)
{
	TMessageQueue_Get(&(self->fEventQueue), &out_evt->fBase);
}

slim_bool
TSVGBind_Initialize(TSVGBind *self, TSVGBound *in_bound, TMessageQueue *in_queue, TJSContext in_jsctx) 
{
	slim_bool bret;
	self->fBound = in_bound;
	self->fQueue = in_queue;
	self->fJSContext = in_jsctx;
	self->fJSClass = TJSContext_JSClass(in_jsctx);
	self->fDocumentObj = slim_nil;
	self->fJSLastSleep = SLIM_INT_MAX;
	self->fState = SLIM_SVG_BIND_STATE_EVALUATE_SCRIPT;
	bret = TSVGBindTree_Initialize(&self->fTree);
	if (!bret) 
		return slim_false;
	bret = TMessageQueue_Initialize((TMessageQueueClass*)&cSlim_SVG_BindEventQueueClass, &self->fEventQueue, &self->fTree.fBindTree);
	if (!bret) {
		TSVGBindTree_Finalize(&self->fTree);
		return slim_false;
	}
	self->fThreadRoot = TSVGBind_NewItem(self, 1);
	if (!self->fThreadRoot) {
		TMessageQueue_Finalize(&self->fEventQueue);
		TSVGBindTree_Finalize(&self->fTree);
		return slim_false;
	}
	return slim_true;
}

static void
TSVGBind_AbortMsg(TSVGBind *self)
{
	TSVGBound *bound = self->fBound;
	TJSObject obj;
	TSVGBox *box;
	if (bound->fReplyState != SLIM_SVG_BOUND_REPLY_REPLIED)
		return ;
	switch(bound->fWaitMsg) {
	case SLIM_SVG_BOUND_MSG_REMOVECHILD:
		box = TSVGBound_LockBox(bound, bound->fMsgResult.fItem.uPix);
		SLIM_ASSERT(box->uElement.fBind);
		obj = (TJSObject)box->uElement.fBind;
		TJSObject_GCUnlock(self->fJSClass, obj);
		SLIM_SVGBIND_ELEM_DUMP(self, bound->fMsgResult.fItem.uPix, obj);
		TSVGBound_UnlockBox(bound, bound->fMsgResult.fItem.uPix);
		break;
	case SLIM_SVG_BOUND_MSG_APPENDCHILD:
	case SLIM_SVG_BOUND_MSG_INSERTBEFORE:
		/* tree refer this object, so we must addref before finalize */
		box = TSVGBound_LockBox(bound, bound->fMsgResult.fItem.uPix);
		SLIM_ASSERT(box->uElement.fBind);
		obj = (TJSObject)box->uElement.fBind;
		TJSObject_GCLock(self->fJSClass, obj);
		SLIM_SVGBIND_ELEM_DUMP(self, bound->fMsgResult.fItem.uPix, obj);
		TSVGBound_UnlockBox(bound, bound->fMsgResult.fItem.uPix);
		break;
	}
}

void
TSVGBind_Finalize(TSVGBind *self)
{
	TSVGBind_AbortMsg(self);
	TSVGBind_TidyDocumentObject(self);
	TSVGBind_ReleaseOutlineJSObj(self);
	TSVGBind_DeleteEventThreads(self);
	TMessageQueue_Finalize(&self->fEventQueue);
	TSVGBindTree_Finalize(&self->fTree);
}

static void
SVGBind_ItemTidyJSListenerProc(TSVGListenerBag *in_bag, slim_pix in_pix, TSVGListenerItem* in_item, slim_opaque in_ctx)
{
	if(TSVGListenerItem_IsJSListener(in_item))
		TSVGListenerItem_FinalizeJSItem(in_item, in_ctx);
}

static void
TSVGBind_BoxRemoveFocusListener(TSVGBind *self, slim_pix in_bpix)
{
	TSVGDocument_BoxRemoveListener(TSVGBind_Document(self), self->fBound->fListener, SVGBind_ItemTidyJSListenerProc, in_bpix, (slim_opaque)TSVGBind_JSClass(self));
}

static void
TSVGDocument_BoxNotifyRemoveToTimingManager(TSVGDocument *self, slim_pix in_bpix)
{
	TSMILTimingManager* timing;
	slim_pix item_pix;
	slim_pix anim_pix;
	TSMILTimingItem *item;
	TAnimateItem*  anim_item;
	TSideEffectClass* secls;
	slim_bool match;

	timing  = TSVGDocument_Timing(self);
	item_pix = TSMILTimingManager_FirstChild(timing, timing->fTimingItemList);
	while (item_pix) {
		item = TSMILTimingManager_LockItem(timing, item_pix);
		anim_pix = (slim_pix)TSMILTimingItem_UserData(item);
		if (anim_pix) {
			secls = TSVGDocument_SEClass(self);
			match = slim_false;
			anim_item  = SideEffect_LockItem(secls, anim_pix);
			if (anim_item->fTarget == in_bpix)
				match = slim_true;
			SideEffect_UnlockItem(secls, anim_pix);
			if (match) {
				TSMILTimingItem_SetUserData(item, slim_nil);
				SideEffect_RemoveAnimateItem(secls, anim_pix);
			}
		}
		TSMILTimingManager_UnlockItem(timing, item_pix);
		item_pix = TSMILTimingManager_NextItem(timing, item_pix);
	}
}

static void
TSVGBind_BoxRemoveBind(TSVGBind *self, slim_pix in_bpix)
{
	TSVGBox *box;
	TSVGDocument *doc = TSVGBind_Document(self);

	box = TSVGDocument_LockBox(doc, in_bpix);
	SLIM_ASSERT(SLIM_OUTLINE_TYPEID_ELEMENT == TSVGBox_TypeID(box));
	if (TSideEffect_FirstItem(TSVGDocument_SEClass(doc), &box->uElement.fSideEffect)) {
		TSVGDocument_BoxRemoveSideEffect(doc, in_bpix);
		TSVGDocument_BoxNotifyRemoveToTimingManager(doc, in_bpix);
	}
	TSVGDocument_UnlockBox(doc, in_bpix);
}

static void
TSVGBind_BoxTidyItem(TSVGBind *self, slim_pix in_bpix)
{
	TSVGBox *box;
	TSVGBound *bound;

	bound = self->fBound;
	box = TSVGBound_LockBox(bound, in_bpix);

	if (box->uElement.fListener) 
		TSVGBind_BoxRemoveFocusListener(self, in_bpix);

	if (SLIM_OUTLINE_TYPEID_ELEMENT == TSVGBox_TypeID(box))
		TOutlineItem_Element_Tidy(&box->uElement.fBase, TSVGBound_Outline(bound));

	TSVGBound_UnlockBox(bound, in_bpix);
	TSVGBind_BoxRemoveBind(self, in_bpix);
}

static void
TSVGBind_BoxGCUnlockBind(TSVGBind *self, slim_pix in_bpix)
{
	TSVGBox *box;
	TSVGBound *bound = self->fBound;
	box = TSVGBound_LockBox(bound, in_bpix);
	SLIM_ASSERT(box->uElement.fBind);
	if(box->uElement.fBind) {
		SLIM_ASSERT(TSVGBind_Debug_ObjLockCount(self, (TJSObject)box->uElement.fBind) >= 1);
		TJSObject_GCUnlock(self->fJSClass, (TJSObject)box->uElement.fBind);
		SLIM_SVGBIND_ELEM_DUMP(self, in_bpix, (TJSObject)box->uElement.fBind);
	}
	TSVGBound_UnlockBox(bound, in_bpix);
}

#ifdef SLIM_CONFIG_DEBUG
static slim_bool
TSVGDocument_BoxIsAlive(TSVGDocument* self, slim_pix in_bpix)
{
	slim_pix root, pix;

	pix = in_bpix;
	do {
		root = TSVGDocument_ParentItem(self, pix);
		if (root) {
			pix  = root;
		} else {
			root = pix;
			break;
		}
	} while (root);

	return (root == TSVGDocument_Root(self));
}
#endif


void
TSVGBind_RemoveBoxOne(TSVGBind *self, slim_pix in_bpix)
{
	TSVGDocument *doc;
	doc = TSVGBind_Document(self);
	/* we need this code because remove timing of orphan's child is some times earlier than parent */
	if (TSVGDocument_IsChained(doc, in_bpix)) {
		TSVGDocument_UnchainItem(doc, in_bpix);
		TSVGBind_BoxGCUnlockBind(self, in_bpix);
	}
	SLIM_ASSERT(slim_pix_nil == TSVGDocument_BoxEditorElement(TSVGBind_Document(self), in_bpix));
	SLIM_ASSERT(slim_pix_nil == TSVGDocument_FirstChild(TSVGBind_Document(self), in_bpix));
	TSVGBind_BoxTidyItem(self, in_bpix);
	TPageOutline_RemoveItem(TSVGBound_Outline(self->fBound), in_bpix);
}

/*
 * peek next before current pix goes unchained.
 */
static void
TPageOutlineTraverse_PrefetchNext(TPageOutlineTraverse* self, TPageOutline* in_outline, slim_pix *out_pix, slim_int *out_dir)
{
	SLIM_ASSERT(self->fVisited);
	TPageOutlineTraverse_Next(self, in_outline, out_pix, out_dir);
	self->fVisited = 0;
}

void
TSVGBind_RemoveBox(TSVGBind *self, slim_pix in_bpix)
{
	TPageOutlineTraverse trav;
	slim_pix pix, prev_pix, next_pix;
	TPageOutline *outline;
	TSVGBound *bound;
	slim_int dir, typeid;
	TSVGBox *box;
	slim_int box_id;
	TJSObject bind;

	bound = self->fBound;
	outline = TSVGBound_Outline(bound);

	TPageOutlineTraverse_Initialize(&trav, in_bpix, SLIM_DOWN);
	for (;;) {
		TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
		if (TPageOutlineTraverse_Visited(&trav, in_bpix, SLIM_UP))
			break;
		if (SLIM_DOWN == dir) {
			if (in_bpix == pix)
				continue;
			box    = TSVGBound_LockBox(bound, pix);
			box_id = TSVGBox_TypeID(box);
			bind   = (TJSObject)box->uElement.fBind;
			TSVGBound_UnlockBox(bound, pix);
			if (box_id == SLIM_OUTLINE_TYPEID_ELEMENT && bind) {
				TJSObject_GCUnlock(self->fJSClass, bind);
				SLIM_SVGBIND_ELEM_DUMP(self, pix, bind);
				TPageOutlineTraverse_SkipDescendants(&trav);
				TPageOutlineTraverse_Next(&trav, outline, &next_pix, &dir);
				TPageOutlineTraverse_PrefetchNext(&trav, outline, &next_pix, &dir);
				TSVGDocument_UnchainItem(TSVGBound_Document(bound), pix);
				continue;
			}
		} else { /* dir == SLIM_UP */
			typeid = TSVGDocument_BoxTypeID(TSVGBound_Document(bound), pix);
			if (SLIM_OUTLINE_TYPEID_ELEMENT == typeid) {
				box = TSVGBound_LockBox(bound, pix);
				SLIM_ASSERT(slim_nil == box->uElement.fBind);
				SLIM_ASSERT(TSVGDocument_BoxIsAlive(TSVGBound_Document(bound), pix) || slim_pix_nil == box->uElement.fBase.fEditorElement);
				SLIM_ASSERT(slim_pix_nil == TPageOutline_FirstChild(outline, pix));
				TSVGBind_BoxRemoveFocusListener(self, pix);
				TSVGBind_BoxRemoveBind(self, pix);
				TOutlineItem_Element_Tidy(&box->uElement.fBase, outline);
				TSVGBound_UnlockBox(bound, pix);
				prev_pix = pix;
				TPageOutlineTraverse_PrefetchNext(&trav, outline, &pix, &dir);
				TPageOutline_RemoveItem(outline, prev_pix);
			} else {
				prev_pix = pix;
				TPageOutlineTraverse_PrefetchNext(&trav, outline, &pix, &dir);
				TPageOutline_RemoveItem(outline, prev_pix);
			}
		}
	}
	TSVGBind_RemoveBoxOne(self, in_bpix);
}

/* currently, TSVGBind_BoxGCUnlockBind depend on bind, so we can't implement appendChild in bound layer. */
static slim_int
TSVGBind_Node_appendChild(TSVGBind *self, slim_pix in_bpix, slim_pix in_child, slim_pix *out_pix)
{
	TSVGBound *bound;
	slim_int iret;
	bound = self->fBound;
	if (bound->fReplyState == SLIM_SVG_BOUND_REPLY_NORMAL) {
		if (TSVGBound_IsAncestorOrSelf(bound, in_bpix, in_child))
			return SLIM_SVG_E_DOM_HIERARCHY_REQUEST_ERR;
		if (!TSVGDocument_BoxIsRemovable(TSVGBind_Document(self), in_child)) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
		}

		if (TSVGBound_IsChained(bound, in_child)) {
			iret = TSVGBound_Node_removeChild(bound, TSVGBound_ParentNode(bound, in_child), in_child, slim_nil);
			SLIM_SVG_TRACE_IF(iret != SLIM_SVG_E_DOM_YIELD);
			SLIM_ASSERT(bound->fWaitMsg == SLIM_SVG_BOUND_MSG_REMOVECHILD);
			return iret;
		} else {
			if(!TSVGBound_StartAppend(bound, in_bpix, in_child)) {
				SLIM_SVG_TRACE();
				return SLIM_SVG_E_DOM_NOMEM;
			}
			return SLIM_SVG_E_DOM_YIELD;
		}
	}
	switch(bound->fWaitMsg) {
	case SLIM_SVG_BOUND_MSG_REMOVECHILD:
		switch(bound->fReplyState){
		case SLIM_SVG_BOUND_REPLY_REPLIED:
			TSVGBind_BoxGCUnlockBind(self, in_child);
			if(!TSVGBound_StartAppend(bound, in_bpix, in_child)) {
				SLIM_SVG_TRACE();
				return SLIM_SVG_E_DOM_NOMEM;
			}
			return SLIM_SVG_E_DOM_YIELD;
		case SLIM_SVG_BOUND_REPLY_WAIT:
			return SLIM_SVG_E_DOM_YIELD;
		default:
			SLIM_ASSERT(slim_false);
			return SLIM_SVG_E_DOM_GENERIC;
		}
		break;
	case SLIM_SVG_BOUND_MSG_APPENDCHILD:
		switch(bound->fReplyState){
		case SLIM_SVG_BOUND_REPLY_REPLIED:
			SLIM_ASSERT(bound->fMsgResult.fItem.uPix == in_child);
			if (out_pix)
				*out_pix = bound->fMsgResult.fItem.uPix;
			bound->fReplyState = SLIM_SVG_BOUND_REPLY_NORMAL;
			return SLIM_SVG_E_DOM_SUCCESS;
		case SLIM_SVG_BOUND_REPLY_WAIT:
			return SLIM_SVG_E_DOM_YIELD;
		default:
			SLIM_ASSERT(slim_false);
			return SLIM_SVG_E_DOM_GENERIC;
		}
		break;
	default :
		SLIM_ASSERT(slim_false);
		return SLIM_SVG_E_DOM_GENERIC;
	}
}

/* almost the same as TSVGBind_Node_appendChild! */
static slim_int
TSVGBind_Node_insertBefore(TSVGBind *self, slim_pix in_bpix, slim_pix in_child, slim_pix in_ref_child, slim_pix *out_pix)
{
	TSVGBound *bound;
	slim_int iret;
	bound = self->fBound;
	if (bound->fReplyState == SLIM_SVG_BOUND_REPLY_NORMAL) {
		if (TSVGBound_IsAncestorOrSelf(bound, in_bpix, in_child)) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_HIERARCHY_REQUEST_ERR;
		}
		if (!TSVGBound_IsChild(bound, in_bpix, in_ref_child)) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOT_FOUND_ERR;
		}
		if(!TSVGDocument_BoxIsRemovable(TSVGBind_Document(self), in_child)) {
			SLIM_SVG_TRACE();
			return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
		}
		if (TSVGBound_IsChained(bound, in_child)) {
			iret = TSVGBound_Node_removeChild(bound, TSVGBound_ParentNode(bound, in_child), in_child, slim_nil);
			SLIM_SVG_TRACE_IF(iret != SLIM_SVG_E_DOM_YIELD);
			SLIM_ASSERT(bound->fWaitMsg == SLIM_SVG_BOUND_MSG_REMOVECHILD);
			return iret;
		} else {
			if(!TSVGBound_StartInsertBefore(bound, in_bpix, in_child, in_ref_child)) {
				SLIM_SVG_TRACE();
				return SLIM_SVG_E_DOM_NOMEM;
			}
			return SLIM_SVG_E_DOM_YIELD;
		}
	}
	switch(bound->fWaitMsg) {
	case SLIM_SVG_BOUND_MSG_REMOVECHILD:
		switch(bound->fReplyState){
		case SLIM_SVG_BOUND_REPLY_REPLIED:
			TSVGBind_BoxGCUnlockBind(self, in_child);
			if(!TSVGBound_StartInsertBefore(bound, in_bpix, in_child, in_ref_child)){
				SLIM_SVG_TRACE();
				return SLIM_SVG_E_DOM_NOMEM;
			}
			return SLIM_SVG_E_DOM_YIELD;
		case SLIM_SVG_BOUND_REPLY_WAIT:
			return SLIM_SVG_E_DOM_YIELD;
		default:
			SLIM_ASSERT(slim_false);
			return SLIM_SVG_E_DOM_GENERIC;
		}
		break;
	case SLIM_SVG_BOUND_MSG_INSERTBEFORE:
		switch(bound->fReplyState){
		case SLIM_SVG_BOUND_REPLY_REPLIED:
			SLIM_ASSERT(bound->fMsgResult.fItem.uPix == in_child);
			if (out_pix)
				*out_pix = bound->fMsgResult.fItem.uPix;
			bound->fReplyState = SLIM_SVG_BOUND_REPLY_NORMAL;
			return SLIM_SVG_E_DOM_SUCCESS;
		case SLIM_SVG_BOUND_REPLY_WAIT:
			return SLIM_SVG_E_DOM_YIELD;
		default:
			SLIM_ASSERT(slim_false);
			return SLIM_SVG_E_DOM_GENERIC;
		}
		break;
	default :
		SLIM_ASSERT(slim_false);
		return SLIM_SVG_E_DOM_GENERIC;
	}
}



SLIM_PROTECTED TJSObject JSSVG_Element_New(TSVGBind *in_bind, TJSThread in_thread, slim_pix in_pix);
static slim_bool TJSObject_SVG_IsElement(TJSClass *in_class, TJSObject self);
#define TJSObject_SVG_IsNode(classe, self) TJSObject_SVG_IsElement((classe), (self))
#define iTJSObect_SVG_SVGBind(iself) ((TSVGBind *)(iself)->fValue.uUserData.fUserData2)
#define iTJSObect_SVG_SVGBound(iself) (iTJSObect_SVG_SVGBind(iself)->fBound)
#define iTJSObject_SVG_SEUpdate(iself) (iTJSObect_SVG_SVGBind(iself)->fUpdate)
#define iTJSObject_SVG_ElemPix(iself) ((slim_pix)(iself)->fValue.uUserData.fUserData)
#define iTJSObject_SVG_SetElemPix(iself, pix) ((iself)->fValue.uUserData.fUserData = (slim_opaque)(pix))
#define TJSObject_SVG_IsDetached(classe, self) (slim_pix_nil == TJSObject_SVG_ElemPix(classe, self))

slim_pix
TJSObject_SVG_ElemPix(TJSClass *in_class, TJSObject self)
{
	iTJSObject *iself;
	slim_pix ret;
	iself = TJSObject_Lock(in_class, self);
	ret = iTJSObject_SVG_ElemPix(iself);
	TJSObject_Unlock(in_class, self);
	return ret;
}

TSVGBind*
TJSObject_SVG_SVGBind(TJSClass *in_class, TJSObject self)
{
	iTJSObject *iself;
	TSVGBind *ret;
	iself = TJSObject_Lock(in_class, self);
	ret = iTJSObect_SVG_SVGBind(iself);
	TJSObject_Unlock(in_class, self);
	return ret;
}

static void
TJSObject_SVG_Detach(TJSClass *in_class, TJSObject self)
{
	iTJSObject *iself;
	iself = TJSObject_Lock(in_class, self);
	iTJSObject_SVG_SetElemPix(iself, slim_pix_nil);
	TJSObject_Unlock(in_class, self);
}

static void
TJSObject_SVG_Attach(TJSClass *in_class, TJSObject self, TSVGBind* in_bind, slim_pix in_elem_pix)
{
	TJSValue value;

	value.uUserData.fType = SLIM_FLAG_NONE;
	value.uUserData.fUserData = (slim_opaque)in_elem_pix;
	value.uUserData.fUserData2 = (slim_opaque)in_bind;
	TJSObject_SetValue(in_class, self, &value);
}

static void
TJSValue_SetFxp(TJSValue *self, slim_fxp in_fxp)
{
	slim_double dbl;

	dbl = SLIM_FXP_DOUBLE(in_fxp);
	TJSValue_SetDouble(self, dbl);
}

static void
TJSValue_SetFxph(TJSValue *self, slim_fxp_h in_fxp_h)
{
	slim_double dbl;

	dbl = SLIM_FXP_H_DOUBLE(in_fxp_h);
	TJSValue_SetDouble(self, dbl);
}

slim_bool
TJSRegArray_SVG_ToFxp(TJSThread in_thrd, TJSRegArray *in_reg, slim_int in_num, slim_fxp *out_fxp, slim_int *inout_flag)
{
	TJSValue val;
	slim_bool bret;
	bret = TJSRegArray_ToNumber(in_thrd, in_reg, in_num, &val);
	if (!bret) {
		*inout_flag |= SLIM_SVG_DOMGEN_FLAG_ERR_TONUM;
		SLIM_SVG_TRACE();
		return slim_false;
	}

	if (!TJSValue_IsFinite(&val)) {
		/* ugh!: set NaN ? */
		SLIM_SVG_TRACE();
		return slim_false;
	}

	SLIM_FXP_SET_DOUBLE(*out_fxp, TJSValue_ToDouble(&val));
	return slim_true;
}

slim_bool
TJSRegArray_SVG_ToInt(TJSThread in_thrd, TJSRegArray *in_reg, slim_int in_num, slim_int *out_int, slim_int *inout_flag)
{
	TJSValue val;
	TJSContext ctx;
	slim_bool bret;
	bret = TJSRegArray_ToNumber(in_thrd, in_reg, in_num, &val);
	if (!bret) {
		*inout_flag |= SLIM_SVG_DOMGEN_FLAG_ERR_TONUM;
		SLIM_SVG_TRACE();
		return slim_false;
	}

	if (!TJSValue_IsFinite(&val)) {
		/* ugh!: set INT_MAX ? */
		SLIM_SVG_TRACE();
		return slim_false;
	}

	ctx = TJSThread_Context(in_thrd);
	*out_int = TJSValue_ToInt32(&val, ctx);
	return slim_true;
}


/* Obj object */
static slim_char*
TJSSVG_Obect_NameProc(TJSClass *in_class, TJSObject self)
{
	return SLIM_T("SVGObject");
}

static slim_int
TSVGBind_SetElementVal(TSVGBind* self, TJSThread in_thrd, slim_pix in_bpix, TJSValue *out_v)
{
	TJSObject oret;
	TJSClass *classe;

	if (slim_pix_nil != in_bpix) {
		classe = TJSThread_JSClass(in_thrd);
		oret = JSSVG_Element_New(self, in_thrd, in_bpix);
		if (oret) {
			TJSValue_SetObj(out_v, classe, oret);
			TJSObject_GCUnlock(classe, oret);
			SLIM_SVGBIND_ELEM_DUMP(self, in_bpix, (TJSObject)oret);
			return SLIM_SVG_E_DOM_SUCCESS;
		} else {
			TJSValue_SetNull(out_v);
			return SLIM_SVG_E_DOM_SUCCESS;
		}
	}

	TJSValue_SetNull(out_v);
	return SLIM_SVG_E_DOM_SUCCESS;
}

static slim_int
TSVGBind_SetRectVal(TSVGBind* self, TJSThread in_thrd, TFXPRect* in_r, TJSValue *out_v)
{
	TJSObject oret;
	TJSClass *classe;

	classe = TJSThread_JSClass(in_thrd);
	oret = TJSThread_SVGRectObjNew(in_thrd, in_r->fX, in_r->fY, in_r->fWidth, in_r->fHeight);
	if (oret) {
		TJSValue_SetObj(out_v, classe, oret);
		TJSObject_GCUnlock(classe, oret);
		SLIM_SVGBIND_GENERIC_DUMP(self, (TJSObject)oret, SLIM_T("rect"));
		return SLIM_SVG_E_DOM_SUCCESS;
	} else {
		TJSValue_SetNull(out_v);
		return SLIM_SVG_E_DOM_SUCCESS;
	}

}

static slim_int
TSVGBind_SetRectVal_viewport(TSVGBind* self, TJSThread in_thrd, slim_pix in_bpix, TJSValue *out_v)
{
	slim_int err;
	TFXPRect rect;

	if (SLIM_TKID_SVGEL_svg == TSVGDocument_BoxElementID(TSVGBound_Document(self->fBound), in_bpix)) {
		err = TSVGBound_SVGSVGElement_viewport(self->fBound, in_bpix, &rect);
		if (SLIM_SVG_E_DOM_SUCCESS == err) {
			err = TSVGBind_SetRectVal(self, in_thrd, &rect, out_v);
		}
	} else {
		err = SLIM_SVG_E_DOM_NOTFOUND;
	}

	return err;
}

static slim_int
TSVGBind_SetNumberVal_currentScale(TSVGBind* self, TJSThread in_thrd, slim_pix in_bpix, TJSValue *out_v)
{
	slim_int err;
	slim_fxp val;

	if (SLIM_TKID_SVGEL_svg == TSVGDocument_BoxElementID(TSVGBound_Document(self->fBound), in_bpix)) {
		err = TSVGBound_SVGSVGElement_currentScale(self->fBound, in_bpix, &val);
		if (SLIM_SVG_E_DOM_SUCCESS == err) {
			TJSValue_SetFxp(out_v, val);
		}
	} else {
		err = SLIM_SVG_E_DOM_NOTFOUND;
	}

	return err;
}

static slim_int
TSVGBind_SetNumberVal_currentRotate(TSVGBind* self, TJSThread in_thrd, slim_pix in_bpix, TJSValue *out_v)
{
	slim_int err;
	slim_fxp val;

	if (SLIM_TKID_SVGEL_svg == TSVGDocument_BoxElementID(TSVGBound_Document(self->fBound), in_bpix)) {
		err = TSVGBound_SVGSVGElement_currentRotate(self->fBound, in_bpix, &val);
		if (SLIM_SVG_E_DOM_SUCCESS == err) {
			TJSValue_SetFxp(out_v, val);
		}
	} else {
		err = SLIM_SVG_E_DOM_NOTFOUND;
	}

	return err;
}

static slim_int
TSVGBind_SetPointVal(TSVGBind* self, TJSThread in_thrd, TFXPTuple* in_p, TJSValue *out_v)
{
	TJSObject oret;
	TJSClass *classe;

	classe = TJSThread_JSClass(in_thrd);
	oret = TJSThread_SVGPointObjNew(in_thrd, in_p->fX, in_p->fY);
	if (oret) {
		TJSValue_SetObj(out_v, classe, oret);
		TJSObject_GCUnlock(classe, oret);
		SLIM_SVGBIND_GENERIC_DUMP(self, (TJSObject)oret, SLIM_T("point"));
		return SLIM_SVG_E_DOM_SUCCESS;
	} else {
		TJSValue_SetNull(out_v);
		return SLIM_SVG_E_DOM_SUCCESS;
	}

}

static slim_int
TSVGBind_SetPointVal_currentTranslate(TSVGBind* self, TJSThread in_thrd, slim_pix in_bpix, TJSValue *out_v)
{
	slim_int err;
	TFXPTuple tuple;
	TSVGBound *bound;

	bound = self->fBound;

	if (SLIM_TKID_SVGEL_svg == TSVGDocument_BoxElementID(TSVGBound_Document(bound), in_bpix)) {
		err = TSVGBound_SVGSVGElement_currentTranslate(bound, in_bpix, &tuple);
		if (SLIM_SVG_E_DOM_SUCCESS == err) {
			err = TSVGBind_SetPointVal(self, in_thrd, &tuple, out_v);
		}
	} else {
		err = SLIM_SVG_E_DOM_NOTFOUND;
	}

	return err;
}

static slim_int
TSVGBind_SetStringVal_id(TSVGBind* self, TJSThread in_thrd, slim_pix in_bpix, TJSValue *out_v)
{
	slim_int err;
	slim_bool ok;
	TString ts;
	slim_char* s;

	err = TSVGBound_SVGElement_id(self->fBound, in_bpix, &ts);
	if (SLIM_SVG_E_DOM_SUCCESS != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	if (!ts) {
		TJSValue_SetNull(out_v);
		return SLIM_SVG_E_DOM_SUCCESS;
	}

	s = TString_Lock(ts);
	ok = TJSValue_SVG_SetCS(out_v, s); 
	TString_Unlock(ts);

	TString_Delete(ts);

	if (ok) {
		return SLIM_SVG_E_DOM_SUCCESS;
	} else {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}
}


static slim_int
TSVGBind_SetStringVal_localName(TSVGBind* self, TJSThread in_thrd, slim_pix in_bpix, TJSValue *out_v)
{
	slim_int err;
	slim_bool ok;
	TString ts;
	slim_char* s;

	err = TSVGBound_SVGElement_localName(self->fBound, in_bpix, &ts);
	if (SLIM_SVG_E_DOM_SUCCESS != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	if (!ts) {
		TJSValue_SetNull(out_v);
		return SLIM_SVG_E_DOM_SUCCESS;
	}

	s = TString_Lock(ts);
	ok = TJSValue_SVG_SetCS(out_v, s); 
	TString_Unlock(ts);

	TString_Delete(ts);

	if (ok) {
		return SLIM_SVG_E_DOM_SUCCESS;
	} else {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}
}

static slim_int
TSVGBind_SetStringVal_namespaceURI(TSVGBind* self, TJSThread in_thrd, slim_pix in_bpix, TJSValue *out_v)
{
	slim_int err;
	slim_bool ok;
	TString ts;
	slim_char* s;

	err = TSVGBound_SVGElement_namespaceURI(self->fBound, in_bpix, &ts);
	if (SLIM_SVG_E_DOM_SUCCESS != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	if (!ts) {
		TJSValue_SetNull(out_v);
		return SLIM_SVG_E_DOM_SUCCESS;
	}

	s = TString_Lock(ts);
	ok = TJSValue_SVG_SetCS(out_v, s); 
	TString_Unlock(ts);

	TString_Delete(ts);

	if (ok) {
		return SLIM_SVG_E_DOM_SUCCESS;
	} else {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}
}

static slim_bool
TJSSVG_Object_Get(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_flag,
				  TJSValue *out_v)
{
	slim_int err;
	slim_pix bpix;
	TSVGBound *bound;
	TSVGBind *bind;
	TJSClass *classe;
	TSVGDOMAttributeInfo* attr;

	err = SLIM_SVG_E_DOM_SUCCESS;
	classe = TJSThread_JSClass(in_thrd);
	bind = TJSObject_SVG_SVGBind(classe, in_obj);
	bpix = TJSObject_SVG_ElemPix(classe, in_obj);
	bound = bind->fBound;
	
	attr = SVGDOMAttributeInfo_CaseFindSS(TFixedString_Locate(in_prop), TFixedString_Length(in_prop));
	TFixedString_Unlocate(in_prop);

	if (attr) {
		switch (attr->fBase.fID) {
		case SLIM_TKID_SVGDA_firstElementChild:
			err = TSVGBind_SetElementVal(bind, in_thrd, TSVGBound_ElementTraversal_firstElementChild(bound, bpix), out_v);
			break;
		case SLIM_TKID_SVGDA_lastElementChild:
			err = TSVGBind_SetElementVal(bind, in_thrd, TSVGBound_ElementTraversal_lastElementChild(bound, bpix), out_v);
			break;
		case SLIM_TKID_SVGDA_nextElementSibling:
			err = TSVGBind_SetElementVal(bind, in_thrd, TSVGBound_ElementTraversal_nextElementSibling(bound, bpix), out_v);
			break;
		case SLIM_TKID_SVGDA_previousElementSibling:
			err = TSVGBind_SetElementVal(bind, in_thrd, TSVGBound_ElementTraversal_previousElementSibling(bound, bpix), out_v);
			break;
		case SLIM_TKID_SVGDA_viewport:
			err = TSVGBind_SetRectVal_viewport(bind, in_thrd, bpix, out_v);
			break;
		case SLIM_TKID_SVGDA_currentScale:
			err = TSVGBind_SetNumberVal_currentScale(bind, in_thrd, bpix, out_v);
			break;
		case SLIM_TKID_SVGDA_currentRotate:
			err = TSVGBind_SetNumberVal_currentRotate(bind, in_thrd, bpix, out_v);
			break;
		case SLIM_TKID_SVGDA_currentTranslate:
			err = TSVGBind_SetPointVal_currentTranslate(bind, in_thrd, bpix, out_v);
			break;
		case SLIM_TKID_SVGDA_id:
			err = TSVGBind_SetStringVal_id(bind, in_thrd, bpix, out_v);
			break;
		case SLIM_TKID_SVGDA_localName:
			err = TSVGBind_SetStringVal_localName(bind, in_thrd, bpix, out_v);
			break;
		case SLIM_TKID_SVGDA_namespaceURI:
			err = TSVGBind_SetStringVal_namespaceURI(bind, in_thrd, bpix, out_v);
			break;
		case SLIM_TKID_SVGDA_parentNode:
			err = TSVGBind_SetElementVal(bind, in_thrd, TSVGBound_ParentNode(bound, bpix), out_v);
			break;
		default:
			err = SLIM_SVG_E_DOM_GENERIC;
			SLIM_ASSERT(slim_false);
			break;
		}
	} else {
		err = SLIM_SVG_E_DOM_NOTFOUND;
	}

	switch (err) {
	case SLIM_SVG_E_DOM_SUCCESS:
		return slim_true;
	case SLIM_SVG_E_DOM_YIELD:
		TJSThread_WouldBlock(in_thrd);
		return slim_true;
	case SLIM_SVG_E_DOM_NOMEM:
		SLIM_SVG_TRACE();
		TJSThread_SetMemoryError(in_thrd);
		return slim_true;
	case SLIM_SVG_E_DOM_NOTFOUND:
		return TJSObject_Get(in_thrd, in_obj, in_prop, in_flag, out_v);
	case SLIM_SVG_E_DOM_GENERIC:
		SLIM_SVG_TRACE();
		return slim_false;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

}

void
TJSSVG_TraitAccess_setFloatTrait(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_slen_0, slim_fxp in_fxp_1, TJSThread in_thrd)
{
	slim_int iret;

	iret = TSVGBound_TraitAccess_setFloatTrait(self->fBound, in_elem_pix, in_s_0, in_slen_0, in_fxp_1);
	if (iret != SLIM_SVG_E_DOM_SUCCESS)
		goto undefined;
	TJSThread_ReturnSetUndefined(in_thrd);
	return;
	
undefined:
	TJSThread_ReturnSetUndefined(in_thrd);
}



void
TJSSVG_EventTarget_addEventListener(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, TJSObject in_obj_1, slim_bool in_bool_2, TJSThread in_thrd)
{
	slim_int iret;
	slim_pix f_pix;

	if (!in_js_obj)
		goto undefined;

	iret = TSVGBound_EventTarget_addEventListener(self->fBound, in_elem_pix, SLIM_SVG_DOM_LISTENER_JS, in_s_0, in_len_0, SLIM_SVG_DOM_JS_OBJECT, (slim_opaque)in_obj_1, &f_pix); 
	switch (iret){
	case SLIM_SVG_E_DOM_SUCCESS:
		TJSObject_GCLock(TJSThread_JSClass(in_thrd), in_obj_1);
		SLIM_SVGBIND_GENERIC_DUMP(self, in_obj_1, SLIM_T("listener"));
		goto undefined;
		break;
	case SLIM_SVG_E_DOM_SAME_LISTENER:
		goto undefined;
		break;
	case SLIM_SVG_E_DOM_NOMEM:
		SLIM_SVG_TRACE();
		TJSThread_SetMemoryError(in_thrd);
		return;
		break;
	case SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR:
		goto undefined;
		break;
	default:
		SLIM_ASSERT(slim_false);
		TJSThread_SetMemoryError(in_thrd);
		return;
	}

 undefined: 
	TJSThread_ReturnSetUndefined(in_thrd);
}

static void
TSVGListenerItem_FinalizeJSItem(TSVGListenerItem *self, slim_opaque in_user_arg)
{
	TJSClass *classe = (TJSClass *)in_user_arg;
	SLIM_ASSERT(TSVGListenerItem_IsJSListener(self));
	if(TSVGListenerItem_IsJSListener(self)){
		switch(self->u.DOM.fObjType){
		case SLIM_SVG_DOM_JS_OFFLEN:
			slim_handle_free((slim_handle)self->u.DOM.fObject);
			break;
		case SLIM_SVG_DOM_JS_OBJECT:
			TJSObject_GCUnlock(classe, ((TJSObject)self->u.DOM.fObject));
			SLIM_JSCLASS_GENERIC_DUMP(classe, ((TJSObject)self->u.DOM.fObject), SLIM_T("listener"));
			break;
		default:
			SLIM_ASSERT(slim_false);
		}
	}
}


void
TJSSVG_EventTarget_removeEventListener(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, TJSObject in_obj_1, slim_bool in_bool_2, TJSThread in_thrd)
{
	/* target.removeEventListener(String type, EventListener listener, boolean usecaption),  */
	slim_int iret;

	if (!in_js_obj)
		goto undefined;

	TJSObject_GCLock(TJSThread_JSClass(in_thrd), in_obj_1);
	SLIM_SVGBIND_GENERIC_DUMP(self, in_obj_1, SLIM_T("listener"));
	iret = TSVGBound_EventTarget_removeEventListener(self->fBound, in_elem_pix, SLIM_SVG_DOM_LISTENER_JS, in_s_0, in_len_0, SLIM_SVG_DOM_JS_OBJECT, (slim_opaque)in_obj_1, TSVGListenerItem_FinalizeJSItem, (slim_opaque)TJSThread_JSClass(in_thrd)); 
	TJSObject_GCUnlock(TJSThread_JSClass(in_thrd), in_obj_1);
	SLIM_SVGBIND_GENERIC_DUMP(self, in_obj_1, SLIM_T("listener"));
	switch(iret){
	case SLIM_SVG_E_DOM_NOMEM:
		SLIM_SVG_TRACE();
		TJSThread_SetMemoryError(in_thrd);
		break;
	case SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR:
	case SLIM_SVG_E_DOM_SUCCESS:
		goto undefined;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

 undefined: 
	TJSThread_ReturnSetUndefined(in_thrd);
}

static void
TJSSVG_Object_Finalize(TJSClass *in_class, TJSObject self)
{
	slim_pix bpix;
	TSVGBind *bind;

	if (TJSObject_SVG_IsDetached(in_class, self)) {
		TJSObject_Finalize(in_class, self);
		return ;
	}

	bpix = TJSObject_SVG_ElemPix(in_class, self);
	bind = TJSObject_SVG_SVGBind(in_class, self);
	TSVGBind_RemoveBox(bind, bpix);
	TJSObject_Finalize(in_class, self);
}


SLIM_PRIVATE SLIM_ROM TJSObjectClass cSlim_JSSVG_Element_ObjectClass =
{
	SLIM_SVG_DOM_DECL_OBJECTCLS_ID_FIELD(SLIM_SVG_OBJCLASS_JS_ELEMENT)
	TJSSVG_Obect_NameProc,
	TJSObject_TypeofProc,
	TJSSVG_Object_Get,
	TJSObject_Put,
	TJSObject_CanPut,
	TJSObject_HasProperty,
	TJSObject_Delete,
	TJSObject_DefaultValue,
	slim_nil,	/* fFirstEnumObject */
	TJSObject_Enumerate,
	TJSSVG_Object_Finalize,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil
};

static slim_bool
TJSObject_SVG_IsElement(TJSClass *in_class, TJSObject self)
{
	if (!self)
		return slim_false;
	return (TJSObject_Class(in_class, self) == &cSlim_JSSVG_Element_ObjectClass);
}

static slim_bool
SVGBind_IsLocatableElement(slim_int in_box_type)
{
	switch(in_box_type){
	case SLIM_TKID_SVGEL_g:
	case SLIM_TKID_SVGEL_defs:
	case SLIM_TKID_SVGEL_use:
	case SLIM_TKID_SVGEL_switch:
	case SLIM_TKID_SVGEL_path:
	case SLIM_TKID_SVGEL_rect:
	case SLIM_TKID_SVGEL_circle:
	case SLIM_TKID_SVGEL_ellipse:
	case SLIM_TKID_SVGEL_star:
	case SLIM_TKID_SVGEL_line:
	case SLIM_TKID_SVGEL_polyline:
	case SLIM_TKID_SVGEL_polygon:
	case SLIM_TKID_SVGEL_text:
	case SLIM_TKID_SVGEL_clipPath:
		return slim_true;
	default:
		return slim_false;
	}
}

static TJSObject TSVGBind_DocumentObj(TSVGBind *self, TJSThread in_thrd);


/* if already created, return that obj */
SLIM_PROTECTED TJSObject
JSSVG_Element_New(TSVGBind *in_bind, TJSThread in_thread, slim_pix in_pix)
{
	TJSObject obj, doc, context_object, internal_prototype;
	TJSClass *classe;
	TJSValue value;
	TSVGBox *box;

	box = TSVGBind_LockBox(in_bind, in_pix);
	if (TSVGBox_TypeID(box) != SLIM_OUTLINE_TYPEID_ELEMENT){
		TSVGBind_UnlockBox(in_bind, in_pix);
		return js_obj_nil;
	}
	classe = TJSThread_JSClass(in_thread);
	if (box->uElement.fBind){
		obj = (TJSObject)box->uElement.fBind;
		TJSObject_GCLock(classe, obj);
		SLIM_SVGBIND_ELEM_DUMP(in_bind, in_pix, obj);
		TSVGBind_UnlockBox(in_bind, in_pix);
		return obj;
	}

    /* we use GCLOCK instead of JS_OBJ_PERMANENT because we want to reproduce finalize related crash */
	context_object = TJSThread_ContextObject(in_thread);
	internal_prototype = TJSContextObject_ObjectPrototype(classe, context_object);
    obj = JSObject_New(in_thread, JS_OBJ_GCLOCK);
	if (!obj) {
		TSVGBind_UnlockBox(in_bind, in_pix);
		return slim_nil;
	}
	SLIM_SVGBIND_ELEM_DUMP(in_bind, in_pix, obj);
	TJSObject_SetClass(classe, obj, (TJSObjectClass*)&cSlim_JSSVG_Element_ObjectClass);
	TJSObject_SetPrototype(classe, obj, internal_prototype);
	if (obj) {
		TJSObject_SVG_Attach(classe, obj, in_bind, in_pix);
		doc = TSVGBind_DocumentObj(in_bind, in_thread);
		SLIM_ASSERT(doc);

		TJSValue_SetObj(&value, classe, doc);
		TJSObject_PutSS(in_thread, obj, SLIM_T("ownerDocument"), sizeof("ownerDocument")-1, &value, JS_A_READONLY);
    }
	if (TSVGBox_BoxType(box) == SLIM_SVG_BOX_TYPE_ANIMATE) {
		if (!TJSObject_SVGW_SVGTimedElement_PutDelayCCodeObj(in_thread, obj)){
			goto error_putdelay;
		}
	}else if(TSVGBox_ElementID(box) == SLIM_TKID_SVGEL_svg){
		if (!TJSObject_SVGW_SVGSVGElement_PutDelayCCodeObj(in_thread, obj)){
			goto error_putdelay;
		}
	}else if(SVGBind_IsLocatableElement(TSVGBox_ElementID(box))){
		if (!TJSObject_SVGW_SVGLocatableElement_PutDelayCCodeObj(in_thread, obj)){
			goto error_putdelay;
		}
	}else{
		if (!TJSObject_SVGW_SVGElement_PutDelayCCodeObj(in_thread, obj)){
			goto error_putdelay;
		}
	}
	box->uElement.fBind = (slim_opaque)obj;
	if (TSVGDocument_IsChained(TSVGBind_Document(in_bind), in_pix)) {
		TJSObject_GCLock(classe, obj); /* refered by tree */
	}

	SLIM_SVGBIND_ELEM_DUMP(in_bind, in_pix, obj);
	TSVGBind_UnlockBox(in_bind, in_pix);


	return obj;

error_putdelay:
	TSVGBind_UnlockBox(in_bind, in_pix);
	TJSObject_SVG_Detach(classe, obj);
	TJSObject_GCUnlock(classe, obj); /* PutDelayCCodeObj set MemoryError */
	SLIM_SVGBIND_ELEM_DUMP(in_bind, in_pix, obj);
	return js_obj_nil;
}

/* document */
static TJSObject TSVGBind_DocumentObj(TSVGBind *self, TJSThread in_thrd);

void
TJSSVG_Document_getElementById(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, TJSThread in_thrd)
{
	slim_int iret;
	slim_pix pix;
	TJSObject obj;

	iret = TSVGBound_Document_getElementByIdSS(self->fBound, in_s_0, in_len_0, &pix);
	if (iret != SLIM_SVG_E_DOM_SUCCESS || slim_pix_nil == pix){
		TJSThread_ReturnSetNull(in_thrd);
		return ;
	}
	obj = JSSVG_Element_New(self, in_thrd, pix);
	if (obj){
		TJSThread_ReturnSetObj(in_thrd, obj);
		TJSObject_GCUnlock(TJSThread_JSClass(in_thrd), obj);
		SLIM_SVGBIND_ELEM_DUMP(self, pix, obj);
		return;
	}
	return ; /* already set memory error */
}

void
TJSSVG_Document_createElementNS(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, slim_char *in_s_1, slim_int in_len_1, TJSThread in_thrd)
{

	slim_int err;
	slim_pix pix;
	TJSObject obj;

	err = TSVGBound_Document_createElementNSSS(self->fBound, in_s_0, in_len_0, in_s_1, in_len_1, &pix);
	if (err != SLIM_SVG_E_DOM_SUCCESS) {
		SLIM_SVG_TRACE();
		TJSThread_ReturnSetNull(in_thrd);
		return;
	}

	obj = JSSVG_Element_New(self, in_thrd, pix);
	if (obj) {
		TJSThread_ReturnSetObj(in_thrd, obj);
		TJSObject_GCUnlock(TJSThread_JSClass(in_thrd), obj);
		SLIM_SVGBIND_ELEM_DUMP(self, pix, obj);
		return;
	}

	return; /* already set memory error */
}

SLIM_PROTECTED slim_bool
SVGBind_Document_PutDocumentElement(TJSThread in_thrd, TJSObject in_doc)
{
	slim_int iret;
	slim_pix docpix;
	TJSObject docnode;
	TJSClass *classe;
	TJSValue value;
	TJSContext ctx;
	slim_bool bret;
	TSVGBind *bind;


	classe = TJSThread_JSClass(in_thrd);
	ctx = TJSThread_Context(in_thrd);
	bind = (TSVGBind*)TJSContext_UserData(ctx);
	SLIM_ASSERT(bind->fDocumentObj);

	iret = TSVGBound_Document_documentElement(bind->fBound , &docpix);
	if((iret != SLIM_SVG_E_DOM_SUCCESS) || docpix == slim_pix_nil)
		return slim_false;

	docnode = JSSVG_Element_New(bind, in_thrd, docpix);
	if(docnode == js_obj_nil)
		return slim_false;

	TJSValue_SetObj(&value, classe, docnode);
	bret = slim_true;
	if (!TJSObject_PutSS(in_thrd, in_doc, SLIM_T("documentElement"), sizeof("documentElement")-1, &value, JS_A_READONLY))
		bret = slim_false;
	TJSObject_GCUnlock(classe, docnode);
	return bret;
}

static TJSObject
TSVGBind_Document_New(TSVGBind *self, TJSThread in_thrd, slim_int in_state)
{
	TJSObject docobj;
	TJSClass *classe;
	TJSValue value;
	TJSContext ctx;

	classe = TJSThread_JSClass(in_thrd);

	docobj = JSObjectObject_New(in_thrd, TJSThread_ContextObject(in_thrd), in_state);
	if (!docobj)
		return js_obj_nil;
	SLIM_SVGBIND_GENERIC_DUMP(self, docobj, SLIM_T("document"));
	if (!TJSObject_SVGW_Document_PutDelayCCodeObj(in_thrd, docobj))
		goto error_1;

	ctx = TJSThread_Context(in_thrd);
	value.uUserData.fType = SLIM_FLAG_NONE;
	value.uUserData.fUserData2 = TJSContext_UserData(ctx); /* bind */
	value.uUserData.fUserData = (slim_opaque)slim_pix_nil;
	TJSObject_SetValue(classe, docobj, &value);

	return docobj;

error_1:
	TJSObject_GCUnlock(classe, docobj);
	SLIM_SVGBIND_GENERIC_DUMP(self, docobj, SLIM_T("document"));
	return js_obj_nil;
}

/* for test use */
TJSObject
TSVGBind_RegisterDocumentObject(TSVGBind *self, TJSContext in_ctx)
{
	TJSClass *classe;
	TJSThread thread;
	TJSObject gobj, docobj;
	TJSValue value;

	classe = TJSContext_JSClass(in_ctx);
	thread = JSThread_New(in_ctx);
	if (!thread)
		return slim_nil;

	docobj = TSVGBind_DocumentObj(self, thread);
	SLIM_ASSERT(docobj != slim_nil);

	gobj = TJSContext_GObj(in_ctx);
	TJSValue_SetObj(&value, classe, docobj);
	if(!TJSObject_PutSS(thread, gobj, SLIM_T("document"), sizeof("document") -1, &value, JS_A_READONLY)){
		TJSThread_Delete(thread);
		return slim_nil;
	}
	TJSThread_Delete(thread);
	return docobj;
}



static slim_int
SVGBind_Foreach_ReleaseJSObj(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	TOutlineItem *ol_item = (TOutlineItem *)in_item;
	TSVGBox *box = (TSVGBox*)in_item;
	TSVGBind *bind = (TSVGBind*)in_arg;

	if (ol_item->uObject.fType->fID != SLIM_OUTLINE_TYPEID_ELEMENT)
		return SLIM_TREE_FOREACH_CONTINUE;

	if(box->uElement.fBind){
		TJSObject_SVG_Detach(bind->fJSClass, (TJSObject)box->uElement.fBind);
		TJSObject_GCUnlock(bind->fJSClass, (TJSObject)box->uElement.fBind);
		SLIM_SVGBIND_ELEM_DUMP(bind, in_pix, (TJSObject)box->uElement.fBind);
	}
	TSVGBind_BoxRemoveFocusListener(bind, in_pix);
	return SLIM_TREE_FOREACH_CONTINUE;
}

static void
TSVGBind_ReleaseOutlineJSObj(TSVGBind *self)
{
	TPageOutline *outline;
	outline = TSVGDocument_Outline(TSVGBind_Document(self));
	TPageOutline_Foreach1(outline, slim_pix_nil, SVGBind_Foreach_ReleaseJSObj, (slim_opaque)self, slim_nil);
}


static void
TSVGBind_DeleteEventThreads(TSVGBind *self)
{
	slim_pix pix, next_pix;
	pix = TSVGBind_FirstChild(self, self->fThreadRoot);
	while(pix){
		next_pix = TSVGBind_NextItem(self, pix);
		TSVGBind_EventThreadDelete(self, pix);
		pix = next_pix;
	}
}

static slim_bool TJSSVG_Event_Get(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_flag, TJSValue *out_v);
static slim_char *TJSSVG_Event_NameProc(TJSClass *in_class, TJSObject self);

SLIM_PRIVATE SLIM_ROM TJSObjectClass cSlim_JSSVG_Event_ObjectClass =
{
	SLIM_SVG_DOM_DECL_OBJECTCLS_ID_FIELD(SLIM_SVG_OBJCLASS_JS_EVENT)
	TJSSVG_Event_NameProc,
	TJSObject_TypeofProc,
	TJSSVG_Event_Get,
	TJSObject_Put,
	TJSObject_CanPut,
	TJSObject_HasProperty,
	TJSObject_Delete,
	TJSObject_DefaultValue,
	slim_nil,	/* fFirstEnumObject */
	TJSObject_Enumerate,
	TJSObject_Finalize,
	slim_nil,
	slim_nil,
	slim_nil,
	slim_nil
};



static slim_char *
TJSSVG_Event_NameProc(TJSClass *in_class, TJSObject self)
{
	return SLIM_T("Event");
}

#define TJSSVG_Event_SVGBind(classe, self) TJSObject_SVG_SVGBind(classe, self)
#define TJSSVG_Event_DOMThreadPix(classe, self) TJSObject_SVG_ElemPix(classe, self)

static slim_char*
TSVGBind_LockThreadName(TSVGBind *self, slim_pix in_thrdpix)
{
	TSVGBindEventThread *thrd;
	slim_char *namecs;
	thrd = TSVGBind_LockThread(self, in_thrdpix);
	namecs = slim_event_name_type(thrd->fEventType);
	TSVGBind_UnlockThread(self, in_thrdpix);
	return namecs;
}

#define TSVGBind_UnlockThreadName(self, in_trdpix) ((void*) 0)

static slim_bool
TJSValue_SVG_SetSS(TJSValue *self, slim_char *in_s, slim_int in_len)
{
	TJSString jstr;

	jstr = JSString_NewSS(in_s, in_len);
	if(!jstr)
		return slim_false;
	TJSValue_SetNTS(self, jstr);
	return slim_true;
}

static slim_bool
TJSSVG_Event_Get(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_flag,
				  TJSValue *out_v)
{
	slim_pix tpix;
	TSVGBind *bind;
	TJSClass *classe;
	slim_char *namecs;

	classe = TJSThread_JSClass(in_thrd);
	bind = TJSSVG_Event_SVGBind(classe, in_obj);
	tpix = TJSSVG_Event_DOMThreadPix(classe, in_obj);
	
	if (TFixedString_EqualSS(in_prop, SLIM_T("type"), sizeof("type")-1)){
		namecs = TSVGBind_LockThreadName(bind, tpix);
		if(!TJSValue_SVG_SetCS(out_v, namecs)){
			TJSThread_SetMemoryError(in_thrd);
		}
		TSVGBind_UnlockThreadName(bind, tpix);
		return slim_true;
	}
	return TJSObject_Get(in_thrd, in_obj, in_prop, in_flag, out_v);
}

SLIM_PROTECTED slim_bool
TSVGBind_InitDocumentObject(TSVGBind *self, TJSThread in_thrd)
{
	TJSObject docobj;
	SLIM_ASSERT( slim_nil == self->fDocumentObj);
	docobj = TSVGBind_Document_New(self, in_thrd, JS_OBJ_PERMANENT);
	if (!docobj) {
		SLIM_SVG_TRACE();
		return slim_false;
	}
	self->fDocumentObj = docobj;
	/* this code may cause recursive call of Element_New and TSVGBind_DocumentObj, but only one depth. */
	if(!SVGBind_Document_PutDocumentElement(in_thrd, docobj)){
		SLIM_SVG_TRACE();
		TJSObject_GCUnlock(TJSThread_JSClass(in_thrd), docobj);
		self->fDocumentObj = slim_nil;
		SLIM_SVGBIND_GENERIC_DUMP(self, docobj, SLIM_T("document"));
		return slim_false;
	}
	return slim_true;
}

void
TSVGBind_TidyDocumentObject(TSVGBind *self)
{
	if(self->fDocumentObj){
		TJSObject_GCUnlock(self->fJSClass, self->fDocumentObj);
		SLIM_SVGBIND_GENERIC_DUMP(self, self->fDocumentObj, SLIM_T("document"));
	}
}

static TJSObject
TSVGBind_DocumentObj(TSVGBind *self, TJSThread in_thrd)
{
	return self->fDocumentObj;
}

/* public */
TJSObject
JSSVG_Event_New(TJSThread in_thrd, TSVGBind *in_bind, slim_pix in_domthread, slim_pix in_target_pix)
{
	TJSObject obj;
	TJSClass *classe;
	TJSValue v;

	classe = TJSThread_JSClass(in_thrd);
	obj = JSObjectObject_New(in_thrd, TJSThread_ContextObject(in_thrd), JS_OBJ_GCLOCK);
	if (!obj)
		return slim_nil;
	SLIM_SVGBIND_EVT_DUMP(in_bind, in_domthread, obj);
	TJSObject_SetClass(classe, obj, (TJSObjectClass*)&cSlim_JSSVG_Event_ObjectClass);
	v.uBase.fType = JS_PRM_USERDATA;
	v.uUserData.fUserData = (slim_opaque)in_domthread;
	v.uUserData.fUserData2 = (slim_opaque)in_bind;
	TJSObject_SetValue(classe, obj, &v);

	if (slim_pix_nil != in_target_pix) {
		TJSObject target_obj = JSSVG_Element_New(in_bind , in_thrd, in_target_pix); 
		if (!target_obj) {
			TJSObject_GCUnlock(classe, obj);
			SLIM_SVGBIND_EVT_DUMP(in_bind, in_domthread, obj);
			return slim_nil;
		}
		TJSValue_SetObj(&v, classe, target_obj);
		if(!TJSObject_PutSS(in_thrd, obj, SLIM_T("target"), sizeof("target") -1, &v, JS_A_READONLY)){
			TJSObject_GCUnlock(classe, target_obj);
			TJSObject_GCUnlock(classe, obj);
			SLIM_SVGBIND_ELEM_DUMP(in_bind, in_target_pix, target_obj);
			SLIM_SVGBIND_EVT_DUMP(in_bind, in_domthread, obj);
			return slim_nil;
		}
		TJSObject_GCUnlock(classe, target_obj);
		SLIM_SVGBIND_ELEM_DUMP(in_bind, in_target_pix, target_obj);
	} else {
		TJSValue_SetNull(&v);
		if(!TJSObject_PutSS(in_thrd, obj, SLIM_T("target"), sizeof("target") -1, &v, JS_A_READONLY)){
			TJSObject_GCUnlock(classe, obj);
			SLIM_SVGBIND_EVT_DUMP(in_bind, in_domthread, obj);
			return slim_nil;
		}
	}

	TJSObject_SVGW_Event_PutDelayCCodeObj(in_thrd, obj);

	return obj;
}

SLIM_PROTECTED slim_bool
TJSSVG_Event_PrepareDispatch(TJSThread in_thrd, TJSObject self,  TJSObject in_cur_node, slim_int in_event_phase)
{
	slim_bool ok;
	TJSValue v;
	TJSClass *classe = TJSThread_JSClass(in_thrd);

	/* Set currentNode and eventPhase */
	TJSValue_SetObj(&v, classe, in_cur_node);
	ok = TJSObject_PutSS(in_thrd, self, SLIM_T("currentNode"), sizeof("currentNode")-1, &v, JS_A_READONLY);
	if (!ok) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	TJSValue_SetInt(&v, in_event_phase);
	ok = TJSObject_PutSS(in_thrd, self, SLIM_T("eventPhase"), sizeof("eventPhase")-1, &v, JS_A_READONLY);
	if (!ok) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	return slim_true;
}

/* ugh! elem_pix is dom_thread_pix */
void
TJSSVG_Event_stopPropagation(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSThread in_thrd)
{
	TSVGBindEventThread *thrd;
	thrd = TSVGBind_LockThread(self, in_elem_pix);
	thrd->fEventFlag |= SLIM_SVG_DOMEVENT_FLAG_STOPPROP;
	TSVGBind_UnlockThread(self, in_elem_pix);
	TJSThread_ReturnSetUndefined(in_thrd);
}


void
TJSSVG_Event_preventDefault(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSThread in_thrd)
{
	TSVGBindEventThread *thrd;
	thrd = TSVGBind_LockThread(self, in_elem_pix);
	thrd->fEventFlag |= SLIM_SVG_DOMEVENT_FLAG_CANCELED;
	TSVGBind_UnlockThread(self, in_elem_pix);
	TJSThread_ReturnSetUndefined(in_thrd);
}




void
TJSSVG_Event_initEvent(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, slim_bool in_bool_1, slim_bool in_bool_2, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}




slim_bool
JSContext_SVG_New(TJSContext self, TSVGBind *in_bind)
{
	TJSClass *classe;
	TJSThread thread;
	TJSObject gobj;
	TJSValue value;

	TJSContext_SetUserData(self, (slim_opaque)in_bind);
	classe = TJSContext_JSClass(self);
	thread = JSThread_New(self);
	if (!thread) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	gobj = JSGlobalObject_New(self, thread);
	if (!gobj){
		SLIM_SVG_TRACE();
		TJSThread_Delete(thread);
		return slim_false;
	}
	SLIM_SVGBIND_GENERIC_DUMP(in_bind,  gobj, SLIM_T("global"));

	if (!TJSObject_SVGW_SVGGlobal_PutDelayCCodeObj(thread, gobj)) {
		SLIM_SVG_TRACE();
		/* gobj will be unlocked in TJSContext_Delete */
		TJSThread_Delete(thread);
		return slim_false;
	}

	if (!TSVGBind_InitDocumentObject(in_bind, thread)) {
		SLIM_SVG_TRACE();
		/* gobj will be unlocked in TJSContext_Delete */
		TJSThread_Delete(thread);
		return slim_false;
	}
	value.uUserData.fType = SLIM_FLAG_NONE;
	value.uUserData.fUserData2 = (slim_opaque)in_bind;
	value.uUserData.fUserData = (slim_opaque)slim_pix_nil;
	TJSObject_SetValue(classe, gobj, &value);

	TJSThread_Delete(thread);
	return slim_true;
}

void
JSContext_SVG_Delete(TJSContext self)
{
}

/* thread */



static slim_bool
TJSThread_SVG_IsThreadRunning(TJSThread self)
{
	return (TJSThread_IsProgress(self) && !TJSThread_CheckMemoryError(self));
}

/* currently this function is refered from TJSThreas_StopScriptThread */
static void
TJSThread_SVG_KillEventThread(TJSClass *in_class, TJSThread self)
{
	TJSThread_End(self);
	TJSThread_Delete(self);
	JSGC_CollectYoung(in_class);
}

static slim_bool
TJSThread_SVG_ThrowExceptionSS(TJSThread self, slim_int in_code, slim_char* in_msg, slim_int in_msg_len)
{
	TJSObject obj;
	TJSClass *classe;

	classe = TJSThread_JSClass(self);

	obj = TJSThread_SVGExceptionObjNew(self, in_code, in_msg, in_msg_len);
	if (!obj) {
		SLIM_SVG_TRACE();
		TJSThread_SetMemoryError(self);
		return slim_false;
	}

	TJSThread_SetUserErrorObject(self, obj);
	TJSObject_GCUnlock(classe, obj);

	return TJSThread_ThrowError(self);
}


static slim_pix
TSVGListenerBag_BoxFirstListener(TSVGListenerBag *self, TSVGBox *in_box)
{
	if (TSVGBox_TypeID(in_box) != SLIM_OUTLINE_TYPEID_ELEMENT)
		return slim_pix_nil;
	if (slim_pix_nil == TSVGBox_Listener(in_box))
		return slim_pix_nil;
	return TSVGListenerBag_FirstItem(self, TSVGBox_Listener(in_box));
}

static slim_pix
TSVGListenerBag_FindSibling(TSVGListenerBag *self, TSVGBox *in_box, slim_pix in_start_pix)
{
	slim_pix listn = in_start_pix;

	if(TSVGBox_TypeID(in_box) != SLIM_OUTLINE_TYPEID_ELEMENT)
		return slim_pix_nil;

	if(slim_pix_nil == listn)
		return TSVGListenerBag_BoxFirstListener(self, in_box);
	return TSVGListenerBag_NextItem(self, in_start_pix);
}

static slim_pix
TSVGBind_FindSiblingJSListener(TSVGBind *self, slim_int in_handle_type, TSVGBox *in_box, slim_pix in_listn_pix)
{
	TSVGListenerBag *bag;
	slim_pix pix;
	TSVGListenerItem *listener;
	bag = TSVGBind_FocusListenerBag(self);

	pix = TSVGListenerBag_FindSibling(bag, in_box, in_listn_pix);

	while (pix) {
		listener = TSVGListenerBag_LockItem(bag, pix);

		if (TSVGListenerItem_IsJSListener(listener)&& 
			(listener->u.DOM.fHandleTypeID == in_handle_type)){
			TSVGListenerBag_UnlockItem(bag, pix);
			return pix;
		}

		TSVGListenerBag_UnlockItem(bag, pix);
		pix = TSVGListenerBag_FindSibling(bag, in_box, pix);
	}

	return slim_pix_nil;
}

static slim_bool
TSVGBind_FindNextListener(TSVGBind *self, slim_int in_handle_type, slim_bool in_stop_prop, slim_pix *inout_elem, slim_pix *inout_listn)
{
	slim_pix elem = *inout_elem;
	slim_pix listn = *inout_listn;
	TSVGBox *box;

	SLIM_ASSERT(slim_pix_nil != elem);

	do {
		box = TSVGBind_LockBox(self, elem);
		listn = TSVGBind_FindSiblingJSListener(self, in_handle_type, box, listn);
		TSVGBind_UnlockBox(self, elem);
		if(listn){
			*inout_elem = elem;
			*inout_listn = listn;
			return slim_true;
		}
		if(in_stop_prop)
			goto notfound;

		elem = TSVGBind_ParentBox(self, elem);
	} while(elem != slim_pix_nil);

notfound:
	*inout_listn = slim_pix_nil;
	*inout_elem = slim_pix_nil;
	return slim_false;
}

SLIM_PROTECTED TJSObject
TSVGBind_NewEventObj(TSVGBind *self, slim_pix in_thrd_pix, slim_pix in_target_pix)
{
	TJSObject obj;
	TJSThread jsthrd;

	jsthrd = JSThread_New(self->fJSContext);
	if (slim_nil == jsthrd)
		return slim_nil;

	obj = JSSVG_Event_New(jsthrd, self, in_thrd_pix, in_target_pix);
	TJSThread_Delete(jsthrd);
	return obj;
}

TJSObject
TSVGBind_CreateListenerFuncObjSS(TSVGBind *self, slim_char *in_script, slim_int in_len, TJSThread in_thrd, TJSObject in_target_obj, TPageOutline *in_outline, slim_pix in_target_pix)
{
	TJSScope scope_last, scope_top;
	TJSObject func_obj, obj, global_obj, this_obj = in_target_obj, context_object;
	slim_pix root_pix, node_pix = in_target_pix;
	TJSClass *classe;
	
	scope_top = JSScope_New(this_obj, slim_nil);
	if(!scope_top)
		return slim_nil;
	scope_last = scope_top;

	classe = TJSContext_JSClass(self->fJSContext);
	global_obj = TJSContext_GObj(self->fJSContext);
	root_pix = TPageOutline_Root(in_outline);
	/* if we will support load and unload, we must modify here */
	node_pix = TPageOutline_ParentItem(in_outline, node_pix);
	while(node_pix) {
		if (node_pix == root_pix) 
			break;
		obj = JSSVG_Element_New(self, in_thrd, node_pix);
		if (!obj) {
			TJSScope_Delete(scope_top);
			return slim_nil;
		}
		SLIM_SVGBIND_ELEM_DUMP(self, node_pix, obj);
		scope_last = TJSScope_Append(scope_last, obj);
		TJSObject_GCUnlock(classe, obj);
		SLIM_SVGBIND_ELEM_DUMP(self, node_pix, obj);
		if (!scope_last) {
			TJSScope_Delete(scope_top);
			return slim_nil;
		}
		node_pix = TPageOutline_ParentItem(in_outline, node_pix);
	}
	scope_last = TJSScope_Append(scope_last, global_obj);
	if (!scope_last) {
		TJSScope_Delete(scope_top);
		return slim_nil;
	}
	context_object = TJSContext_ContextObject(self->fJSContext);
	func_obj = JSFunctionObject_NewSS(in_thrd, context_object, JS_OBJ_GCLOCK, scope_top, SLIM_T("evt"), 3, in_script, in_len,  0 /* in_info->fLineNumber */, JS_CODETYPE_FUNCTIONDECLARATION, SLIM_FLAG_NONE);
	TJSScope_Delete(scope_top);
	if (!func_obj)
		return slim_nil;
	SLIM_SVGBIND_GENERIC_DUMP(self, func_obj, SLIM_T("function"));
	return func_obj;
}

SLIM_PROTECTED TJSObject
TSVGBind_GetListenerFuncObj(TSVGBind *self, slim_pix in_listener, TJSThread in_thrd, TJSObject in_target_obj, slim_pix in_target_pix)
{
	TSVGListenerBag *bag;
	TSVGListenerItem *listener;
	TJSObject obj;
	TJSClass *classe;
	slim_offlen *offlen;
	TSVGDocument *doc;
	slim_char *s;

	obj = slim_nil;
	bag = TSVGBind_FocusListenerBag(self);
	listener = TSVGListenerBag_LockItem(bag, in_listener);
	SLIM_ASSERT(TSVGListenerItem_IsJSListener(listener));
	switch (listener->u.DOM.fObjType){
	case SLIM_SVG_DOM_JS_OFFLEN:
		doc = TSVGBound_Document(self->fBound);
		offlen = slim_handle_lock((slim_handle)listener->u.DOM.fObject);
		s = TSVGDocument_LockContentString(doc, offlen->off);
		obj = TSVGBind_CreateListenerFuncObjSS(self, s, offlen->len, in_thrd, in_target_obj, TSVGDocument_Outline(doc), in_target_pix);
		TSVGDocument_UnlockContentString(doc);
		slim_handle_unlock((slim_handle)listener->u.DOM.fObject);
		break;
	case SLIM_SVG_DOM_JS_OBJECT:
		obj = (TJSObject)listener->u.DOM.fObject;
		classe = TSVGBind_JSClass(self);
		TJSObject_GCLock(classe, obj);
		SLIM_SVGBIND_GENERIC_DUMP(self, obj, SLIM_T("listener"));
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TSVGListenerBag_UnlockItem(bag, in_listener);

	return obj;
}

SLIM_PROTECTED slim_bool
TSVGBind_NewOneListenerThread(TSVGBind *self, slim_pix in_thrd_pix, TSVGBindEventThread *in_thrd, slim_pix in_listner)
{
	TJSObject obj, func_obj;
	TJSValue v;
	TJSClass *classe;
	TJSRegArray *reg;
	TJSThread thrd;
	slim_bool bret;

	if (!in_thrd->fEvent){
		in_thrd->fEvent = TSVGBind_NewEventObj(self, in_thrd_pix, in_thrd->fTargetOutline);
		if (!in_thrd->fEvent)
			return slim_false;
	}
	in_thrd->fThread = JSThread_New(self->fJSContext);
	if (!in_thrd->fThread)
		return slim_false;

	thrd = in_thrd->fThread;
	
	obj = JSSVG_Element_New(self, thrd, in_thrd->fCurrentOutline);
	if (!obj)
		goto memory_error;

	func_obj = TSVGBind_GetListenerFuncObj(self, in_listner, thrd, obj, in_thrd->fCurrentOutline);
	TJSObject_GCUnlock(self->fJSClass, obj);
	SLIM_SVGBIND_ELEM_DUMP(self, in_thrd->fCurrentOutline, obj);
	SLIM_SVGBIND_GENERIC_DUMP(self, func_obj, SLIM_T("listener"));

	if (!func_obj)
		goto memory_error;   /* ugh! before unlock, we must implement finalize */

	classe = TSVGBind_JSClass(self);

#ifdef SLIM_CONFIG_LOOM
	/* please refer JSBind_StartEventThread() in slim_depot_js.c */
#else
	if(!TJSThread_Begin(thrd))
		goto memory_error2;  /* ugh! before unlock, we must implement finalize */

	bret = TJSSVG_Event_PrepareDispatch(thrd, in_thrd->fEvent, obj, in_thrd->fEventPhase);
	if (!bret) {
		goto memory_error2; /* ugh! before unlock, we must implement finalize */
	}
	TJSValue_SetObj(&v, classe, in_thrd->fEvent);


	reg = TJSThread_LockReg(thrd); 
	if (TJSRegArray_Append(reg, &v) < 0){
		TJSThread_UnlockReg(thrd);
		goto memory_error3; /* ugh! before unlock, we must implement finalize */
	}
	TJSRegArray_SetArgc(reg, 1);
	TJSThread_UnlockReg(thrd);

	bret = TJSThread_InvokeCall(thrd, obj, func_obj);
#endif /* end !SLIM_CONFIG_LOOM */

	if(bret){
		TJSObject_GCUnlock(classe, func_obj);
		SLIM_SVGBIND_GENERIC_DUMP(self, func_obj, SLIM_T("listener"));
		return slim_true;
	}

memory_error3:
	TJSThread_End(thrd);
memory_error2:
	TJSObject_GCUnlock(classe, func_obj);
	SLIM_SVGBIND_GENERIC_DUMP(self, func_obj, SLIM_T("listener"));

memory_error:
	TJSThread_Delete(in_thrd->fThread);
	in_thrd->fThread = slim_nil;
	return slim_false;
}

static void
TSVGBind_OneThreadDone(TSVGBind *self, slim_pix in_thrd_pix)
{
	TSVGBind_EventThreadDefaultAction(self, in_thrd_pix);
	TSVGBind_EventThreadDelete(self, in_thrd_pix);
}

#define TSVGBind_CanHandleEvent(self) ((self)->fState == SLIM_SVG_BIND_STATE_EVENT_HANDLE)

static slim_bool
TSVGBind_SetupEventProgress(TSVGBind *self, slim_pix in_thrd_pix, TSVGBindEventThread *in_thrd)
{
	slim_pix element_pix, listn_pix;
	slim_bool bret;

	if (in_thrd->fThread)
		return slim_true;

	element_pix = in_thrd->fCurrentOutline;
	listn_pix = in_thrd->fCurrentListener;

	bret = TSVGBind_FindNextListener(self, in_thrd->fEventType, in_thrd->fEventFlag & SLIM_SVG_DOMEVENT_FLAG_STOPPROP, &element_pix, &listn_pix);
	if (!bret) 	/* finish bubble */
		return slim_true;
	
	/* thread new */
	bret = TSVGBind_NewOneListenerThread(self, in_thrd_pix, in_thrd, listn_pix);
	if (!bret) {
		SLIM_SVG_TRACE();
		return slim_false; /* nomem */
	}
	in_thrd->fCurrentOutline = element_pix;
	in_thrd->fCurrentListener = listn_pix;
	return slim_true;
}

static slim_bool
TSVGBind_SetupProgress(TSVGBind *self)
{
	slim_pix pix;
	slim_int bret;
	TSVGBindEventThread *item;

	pix = TSVGBind_FirstChild(self, self->fThreadRoot);
	while(pix){
		item = TSVGBind_LockThread(self, pix);
		bret = TSVGBind_SetupEventProgress(self, pix, item);
		TSVGBind_UnlockThread(self, pix);

		if (!bret)
			return slim_false;
		pix = TSVGBind_NextItem(self, pix);
	}
	return slim_true;
}

static void
TSVGBind_FinishEventProgress(TSVGBind *self, slim_pix in_thrd_pix, TSVGBindEventThread *in_thrd, slim_bool *out_end)
{
	slim_pix element_pix, listn_pix;
	slim_bool bret;

	*out_end = slim_false;
	if(in_thrd->fThread){
		if (TJSThread_SVG_IsThreadRunning(in_thrd->fThread)){
			return ;
		}
		TJSThread_SVG_KillEventThread(self->fJSClass, in_thrd->fThread);
		in_thrd->fThread = slim_nil;
	}
	element_pix = in_thrd->fCurrentOutline;
	listn_pix = in_thrd->fCurrentListener;

	bret = TSVGBind_FindNextListener(self, in_thrd->fEventType, in_thrd->fEventFlag & SLIM_SVG_DOMEVENT_FLAG_STOPPROP, &element_pix, &listn_pix);
	if (bret)	
		return ;

	/* finish bubble */
	*out_end = slim_true;
	return ;
}


static void
TSVGBind_FinishProgress(TSVGBind *self, slim_bool *out_end)
{
	slim_pix pix, next_pix;
	TSVGBindEventThread *item;
	slim_bool bubble_end;

	*out_end = slim_true;
	pix = TSVGBind_FirstChild(self, self->fThreadRoot);
	while(pix){

		item = TSVGBind_LockThread(self, pix);
		TSVGBind_FinishEventProgress(self, pix, item, &bubble_end);
		TSVGBind_UnlockThread(self, pix);

		next_pix = TSVGBind_NextItem(self, pix); /* pix may be removed, so save next */

		if(bubble_end) {
			TSVGBind_OneThreadDone(self, pix);
		} else {
			*out_end = slim_false;
		}

		pix = next_pix;
	}
}

static slim_int
TSVGBind_JSProgress(TSVGBind *self, TStayCookie *in_stay)
{
	slim_int sleep;
	sleep = JS_SVGProgress(self->fJSClass, TStayCookie_TimeLeft(in_stay));
	self->fJSLastSleep = sleep;
	if (sleep == 0){
		return SLIM_E_WOULDBLOCK;
	}
	SLIM_ASSERT(sleep == SLIM_INT_MAX);
	if (self->fState == SLIM_SVG_BIND_STATE_EVALUATE_SCRIPT) {
		self->fState = SLIM_SVG_BIND_STATE_EVENT_HANDLE;
		return SLIM_E_WOULDBLOCK;
	}
	return SLIM_E_OK;
}

static slim_int
TSVGBind_HandleQueuedEvent(TSVGBind *self, TStayCookie *in_stay)
{
	TSVGBindEventItem evt;
	slim_pix epix;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&evt, 0, sizeof(TSVGBindEventItem));
#endif
	while (TSVGBind_CanHandleEvent(self) && TSVGBind_HasQueuedEvent(self)){
		TSVGBind_GetQueuedEvent(self, &evt);
		epix = TSVGBind_EventThreadNew(self, evt.fStartOutline, evt.fBase.fType, &evt.fOrgEvent);
		if(epix == slim_pix_nil) {
			SLIM_SVG_TRACE();
			return SLIM_E_NOMEM;
		}
		
		if(!TStayCookie_IsStayable(in_stay))
			return SLIM_E_WOULDBLOCK;
	} 
	return SLIM_E_OK;
}

slim_int
TSVGBind_Progress(TSVGBind *self, TStayCookie *in_stay)
{
	slim_int iret;
	slim_bool end_prog, bret;

	if (TSVGBound_IsStateWaitReply(self->fBound))
		return SLIM_E_OK;

	iret = TSVGBind_HandleQueuedEvent(self, in_stay);
	if(iret != SLIM_E_OK) {
		SLIM_SVG_TRACE_IF(!SLIM_SVG_IS_E_SAFE(iret));
		return iret;
	}

	bret = TSVGBind_SetupProgress(self);
	if (!bret) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	iret = TSVGBind_JSProgress(self, in_stay);

	TSVGBind_FinishProgress(self, &end_prog);

	SLIM_ASSERT(SLIM_SVG_IS_E_SAFE(iret));
	if (!end_prog) 
		iret = SLIM_E_WOULDBLOCK;

	if (TSVGBound_IsStateWaitReply(self->fBound))
		return SLIM_E_OK; /* yield to image maker */

	return iret;
}


slim_bool
TSVGBind_EventThreadRegister(TSVGBind *self, slim_pix in_start_outline, slim_int in_event_type, TSVGUIEvent *in_evt)
{
	TSVGBindEventItem item;
	item.fBase.fType = in_event_type;
	item.fStartOutline = in_start_outline;
	slim_memcpy(&item.fOrgEvent, in_evt, sizeof(TSVGUIEvent));
	return TMessageQueue_Post(&self->fEventQueue, &item.fBase);
}

slim_pix
TSVGBind_EventThreadNew(TSVGBind *self, slim_pix in_start_outline, slim_int in_event_type, TSVGUIEvent *in_evt)
{
	slim_pix pix;
	TSVGBindEventThread *thread;

	pix = TSVGBind_NewItem(self, sizeof(TSVGBindEventThread));
	if (slim_pix_nil == pix)
		return slim_pix_nil;
	thread = TSVGBind_LockThread(self, pix);
	thread->fTargetOutline = thread->fCurrentOutline = in_start_outline;
	thread->fCurrentListener = slim_pix_nil;
	thread->fEventFlag = SLIM_SVG_DOMEVENT_FLAG_BUBBLESUP;
	thread->fEventPhase = SLIM_SVG_DOMEVENT_AT_TARGET;
	thread->fEventType = in_event_type;
	thread->fThread = slim_nil;
	thread->fEvent = slim_nil;
	slim_memcpy(&thread->fOrgEvent, in_evt, sizeof(TSVGUIEvent));
	TSVGBind_UnlockThread(self, pix);
	TSVGBind_ChainChildLast(self, self->fThreadRoot, pix);
	return pix;
}

static void
TSVGBind_EventThreadDelete(TSVGBind *self, slim_pix in_thrd_pix)
{
	TSVGBindEventThread *thread;

	thread = TSVGBind_LockThread(self, in_thrd_pix);

	if (thread->fThread)
		TJSThread_SVG_KillEventThread(self->fJSClass, thread->fThread);

	if (thread->fEvent) {
		TJSObject_GCUnlock(TSVGBind_JSClass(self), thread->fEvent);
		SLIM_SVGBIND_EVT_DUMP(self, in_thrd_pix, thread->fEvent);
	}

	TSVGBind_UnlockThread(self, in_thrd_pix);
	TSVGBind_RemoveItem(self, in_thrd_pix);
}

static slim_bool
SVGBind_EventCancelable(slim_int in_type)
{
	switch(in_type){
	case SLIM_SVG_DOMEVENT_DOMACTIVATE:
		return slim_true;
		break;
	case SLIM_SVG_DOMEVENT_SVGLOAD:
	case SLIM_SVG_DOMEVENT_SVGSCROLL:
	case SLIM_SVG_DOMEVENT_SVGRESIZE:
	case SLIM_SVG_DOMEVENT_SVGZOOM:
	case SLIM_SVG_DOMEVENT_DOMFOCUSIN:
	case SLIM_SVG_DOMEVENT_DOMFOCUSOUT:
	case SLIM_SVG_DOMEVENT_BEGINEVENT:
	case SLIM_SVG_DOMEVENT_ENDEVENT:
	case SLIM_SVG_DOMEVENT_REPEAT:
	case SLIM_SVG_DOMEVENT_KEYDOWN:
	case SLIM_SVG_DOMEVENT_KEYUP:
		return slim_false;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
		break;
	}
}

static void
TSVGBind_EventThreadDefaultAction(TSVGBind *self, slim_pix in_thrd_pix)
{
	TSVGBindEventThread *thread;
	thread = TSVGBind_LockThread(self, in_thrd_pix);
	SLIM_ASSERT(slim_nil == thread->fThread);
	if ( !SVGBind_EventCancelable(thread->fEventType)
		  || (thread->fEventFlag & SLIM_SVG_DOMEVENT_FLAG_CANCELED)) {
		TSVGBind_UnlockThread(self, in_thrd_pix);
		return;
	}
	SLIM_ASSERT(!TSVGUIEvent_IsNil(&thread->fOrgEvent));
	TSVGMessageQueue_Post_NotifyUIEvent(self->fQueue, &thread->fOrgEvent);
	TSVGBind_UnlockThread(self, in_thrd_pix);
}

slim_int
TSVGBind_AddListenerScript(TSVGBind *self, slim_pix in_outline, slim_char *in_event_name, slim_int in_event_name_len, slim_int in_off, slim_int in_len, slim_pix *out_pix)
{
	slim_handle handle;
	slim_offlen *offlen;
	slim_pix pix;
	slim_int iret;

	handle = slim_handle_alloc(sizeof(slim_offlen));
	if (!handle) {
		SLIM_SVG_TRACE();
		return SLIM_SVG_E_DOM_NOMEM;
	}

	offlen = slim_handle_locate(handle);
	offlen->off = in_off;
	offlen->len = in_len;
	slim_handle_unlocate(handle);

	iret = TSVGBound_EventTarget_addEventListener(self->fBound, in_outline, SLIM_SVG_DOM_LISTENER_JS, in_event_name, in_event_name_len, SLIM_SVG_DOM_JS_OFFLEN, (slim_opaque)handle, &pix);
	switch (iret){
	case SLIM_SVG_E_DOM_SUCCESS:
		*out_pix = pix;
		return SLIM_SVG_E_DOM_SUCCESS;
	case SLIM_SVG_E_DOM_SAME_LISTENER:
		SLIM_ASSERT(slim_false);
		*out_pix = pix;
		return SLIM_SVG_E_DOM_SUCCESS;
	case SLIM_SVG_E_DOM_NOMEM:
		SLIM_SVG_TRACE();
		slim_handle_free(handle);
		return SLIM_SVG_E_DOM_NOMEM;
	case SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR:
		SLIM_SVG_TRACE();
		slim_handle_free(handle);
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
		break;
	default:
		SLIM_ASSERT(slim_false);
		slim_handle_free(handle);
		return SLIM_SVG_E_DOM_NOT_SUPPORTED_ERR;
	}
}

static slim_bool
TSVGBind_RemainEventThread(TSVGBind *self)
{
	slim_pix pix;
	pix = TSVGBind_FirstChild(self, self->fThreadRoot); /* main thread */
	if (slim_pix_nil == pix)
		return slim_false;
	pix = TSVGBind_NextItem(self, pix); /* first event thread */
	if (slim_pix_nil == pix)
		return slim_false;
	return slim_true;
}

static TJSClass*
TSVGBind_JSClass(TSVGBind *self)
{
	return self->fJSClass;
}

/* Locked */
static TJSObject
TJSThread_RGBColorObjNew(TJSThread self, slim_int in_r, slim_int in_g, slim_int in_b)
{
	TJSValue val;
	TJSObject obj;
	TJSClass *classe;
	slim_bool bret;

	classe = TJSThread_JSClass(self);

	obj = JSObjectObject_New(self, TJSThread_ContextObject(self), JS_OBJ_GCLOCK);
	if(slim_nil == obj){
		return slim_nil;
	}
	SLIM_JSCLASS_GENERIC_DUMP(classe, obj, SLIM_T("SVGRGBColor"));

	TJSValue_SetInt(&val, in_r);
	bret = TJSObject_PutSS(self, obj, SLIM_T("red"), sizeof("red")-1, &val, JS_A_READONLY);
	TJSValue_SetInt(&val, in_g);
	bret = bret && TJSObject_PutSS(self, obj, SLIM_T("green"), sizeof("green")-1, &val, JS_A_READONLY);
	TJSValue_SetInt(&val, in_b);
	bret = bret && TJSObject_PutSS(self, obj, SLIM_T("blue"), sizeof("blue")-1, &val, JS_A_READONLY);

	if(!bret){
		TJSObject_GCUnlock(classe, obj);
		SLIM_JSCLASS_GENERIC_DUMP(classe, obj, SLIM_T("SVGRGBColor"));
		return slim_nil;
	}

	return obj;
}

static slim_bool TJSObject_FindDoubleSS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_len, slim_double *out_val);

static slim_bool
TJSObject_FindFxpSS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_len, slim_fxp *out_val)
{
	slim_double dval;
	slim_bool bret;
	bret = TJSObject_FindDoubleSS(in_thrd, self, in_s, in_len, &dval);
	if(bret){
		SLIM_FXP_SET_DOUBLE(*out_val, dval);
	}
	return bret;
}

#define TJSObject_FindFxpCS(thrd, self, name, val) TJSObject_FindFxpSS((thrd), (self), (name), slim_strlen(name), (val))

static slim_bool
TJSObject_FindFxphSS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_len, slim_fxp_h *out_val)
{
	slim_double dval;
	slim_bool bret;
	bret = TJSObject_FindDoubleSS(in_thrd, self, in_s, in_len, &dval);
	if(bret){
		SLIM_FXP_H_SET_DOUBLE(*out_val, dval);
	}
	return bret;
}

#define TJSObject_FindFxphCS(thrd, self, name, val) TJSObject_FindFxphSS((thrd), (self), (name), slim_strlen(name), (val))


/* Locked */
static TJSObject
TJSThread_SVGRectObjNew(TJSThread self, slim_fxp in_x, slim_fxp in_y, slim_fxp in_width, slim_fxp in_height)
{
	TJSValue val;
	TJSObject obj;
	TJSClass *classe;
	slim_bool bret;

	classe = TJSThread_JSClass(self);

	obj = JSObjectObject_New(self, TJSThread_ContextObject(self), JS_OBJ_GCLOCK);
	if(slim_nil == obj){
		return slim_nil;
	}
	SLIM_JSCLASS_GENERIC_DUMP(classe, obj, SLIM_T("SVGRect"));

	TJSValue_SetFxp(&val, in_x);
	bret = TJSObject_PutSS(self, obj, SLIM_T("x"), sizeof("x")-1, &val, JS_A_DONTDELETE);
	TJSValue_SetFxp(&val, in_y);
	bret = bret && TJSObject_PutSS(self, obj, SLIM_T("y"), sizeof("y")-1, &val, JS_A_DONTDELETE);
	TJSValue_SetFxp(&val, in_width);
	bret = bret && TJSObject_PutSS(self, obj, SLIM_T("width"), sizeof("width")-1, &val, JS_A_DONTDELETE);
	TJSValue_SetFxp(&val, in_height);
	bret = bret && TJSObject_PutSS(self, obj, SLIM_T("height"), sizeof("height")-1, &val, JS_A_DONTDELETE);

	if(!bret){
		TJSObject_GCUnlock(classe, obj);
		SLIM_JSCLASS_GENERIC_DUMP(classe, obj, SLIM_T("SVGRect"));
		return slim_nil;
	}

	return obj;
}

/* Locked */
static TJSObject
TJSThread_SVGPointObjNew(TJSThread self, slim_fxp in_x, slim_fxp in_y)
{
	TJSValue val;
	TJSObject obj;
	TJSClass *classe;
	slim_bool bret;

	classe = TJSThread_JSClass(self);

	obj = JSObjectObject_New(self, TJSThread_ContextObject(self), JS_OBJ_GCLOCK);
	if(slim_nil == obj){
		return slim_nil;
	}
	SLIM_JSCLASS_GENERIC_DUMP(classe, obj, SLIM_T("SVGPoint"));

	TJSValue_SetFxp(&val, in_x);
	bret = TJSObject_PutSS(self, obj, SLIM_T("x"), sizeof("x")-1, &val, JS_A_DONTDELETE);
	TJSValue_SetFxp(&val, in_y);
	bret = bret && TJSObject_PutSS(self, obj, SLIM_T("y"), sizeof("y")-1, &val, JS_A_DONTDELETE);
	if(!bret){
		TJSObject_GCUnlock(classe, obj);
		SLIM_JSCLASS_GENERIC_DUMP(classe, obj, SLIM_T("SVGPoint"));
		return slim_nil;
	}

	return obj;
}

/* Locked */
static TJSObject
TJSThread_SVGMatrixObjNew(TJSThread self, TSVGBind* in_bind, slim_fxp_h in_a, slim_fxp_h in_b, slim_fxp_h in_c, slim_fxp_h in_d, slim_fxp_h in_e, slim_fxp_h in_f)
{
	TJSValue val;
	TJSObject obj;
	TJSClass *classe;
	slim_bool bret;
	TJSValue v;

	classe = TJSThread_JSClass(self);

	obj = JSObjectObject_New(self, TJSThread_ContextObject(self), JS_OBJ_GCLOCK);
	if(slim_nil == obj){
		return slim_nil;
	}

	if (!TJSObject_SVGW_SVGMatrix_PutDelayCCodeObj(self, obj)) {
		goto error_exit;
	}

	v.uBase.fType = JS_PRM_USERDATA;
	v.uUserData.fUserData = (slim_opaque)slim_nil;
	v.uUserData.fUserData2 = (slim_opaque)in_bind;
	TJSObject_SetValue(classe, obj, &v);

	SLIM_JSCLASS_GENERIC_DUMP(classe, obj, SLIM_T("SVGMatrix"));

	TJSValue_SetFxph(&val, in_a);
	bret = TJSObject_PutSS(self, obj, SLIM_T("a"), sizeof("a")-1, &val, JS_A_DONTDELETE);
	TJSValue_SetFxph(&val, in_b);
	bret = bret && TJSObject_PutSS(self, obj, SLIM_T("b"), sizeof("b")-1, &val, JS_A_DONTDELETE);
	TJSValue_SetFxph(&val, in_c);
	bret = bret && TJSObject_PutSS(self, obj, SLIM_T("c"), sizeof("c")-1, &val, JS_A_DONTDELETE);
	TJSValue_SetFxph(&val, in_d);
	bret = bret && TJSObject_PutSS(self, obj, SLIM_T("d"), sizeof("d")-1, &val, JS_A_DONTDELETE);
	TJSValue_SetFxph(&val, in_e);
	bret = bret && TJSObject_PutSS(self, obj, SLIM_T("e"), sizeof("e")-1, &val, JS_A_DONTDELETE);
	TJSValue_SetFxph(&val, in_f);
	bret = bret && TJSObject_PutSS(self, obj, SLIM_T("f"), sizeof("f")-1, &val, JS_A_DONTDELETE);

	if (!bret)
		goto error_exit;

	return obj;

 error_exit:
	TJSObject_GCUnlock(classe, obj);
	SLIM_JSCLASS_GENERIC_DUMP(classe, obj, SLIM_T("SVGMatrix"));
	return slim_nil;
}

/* Locked */
static TJSObject
TJSThread_SVGExceptionObjNew(TJSThread self, slim_int in_code, slim_char* in_msg, slim_int in_msg_len)
{
	TJSValue val;
	TJSObject obj;
	TJSClass *classe;
	slim_bool bret;

	classe = TJSThread_JSClass(self);

	obj = JSObjectObject_New(self, TJSThread_ContextObject(self), JS_OBJ_GCLOCK);
	if(slim_nil == obj){
		return slim_nil;
	}
	SLIM_JSCLASS_GENERIC_DUMP(classe, obj, SLIM_T("DOMException"));

	TJSValue_SetInt(&val, in_code);
	bret = TJSObject_PutSS(self, obj, SLIM_T("code"), sizeof("code")-1, &val, JS_A_DONTDELETE);

	if (in_msg) {
		bret = bret && TJSValue_SVG_SetSS(&val, in_msg, in_msg_len);
		bret = bret && TJSObject_PutSS(self, obj, SLIM_T("message"), sizeof("message")-1, &val, JS_A_DONTDELETE);
	}

	if(!bret){
		TJSObject_GCUnlock(classe, obj);
		SLIM_JSCLASS_GENERIC_DUMP(classe, obj, SLIM_T("DOMException"));
		return slim_nil;
	}

	return obj;
}

/* Script Interface */
#define TSVGScript_OffLens_Initialize(array) (TLinearArray_Initialize(array, sizeof(slim_offlen)))
#define TSVGScript_OffLens_Finalize(array) (TLinearArray_Finalize(array))
#define TSVGScript_OffLens_Add(array, offlen) (TLinearArray_Append(array, offlen))
#define TSVGScript_OffLens_Length(array) (TLinearArray_Length(array))

#define TSVGScript_RemainRegistration(self) ( (TSVGScript_OffLens_Length(&(self->fOffLens)) != 0) && (self->fCurIdx != (TSVGScript_OffLens_Length(&(self)->fOffLens))))
#define TSVGScript_OffLens_GetAt(self, i, out_item) (TLinearArray_GetAt(&(self->fOffLens), i, out_item))

#define TSVGScript_DocumentHasError(self) TSVGDocument_HasError(TSVGScript_Document(self))

static slim_int
TSVGScript_PostContentError(TSVGScript *self, TSVGDocument *in_doc)
{
	return TSVGDocument_PostContentError(in_doc, self->fQueue);
}



SLIM_PROTECTED slim_bool
TSVGScript_Initialize(TSVGScript *self, TSVGDocument *in_doc, TMessageQueue *in_queue, TSVGListenerBag *in_bag, slim_int in_lang_set, slim_int in_charset, TTree *in_allocator)
{
	slim_bool bret;

	self->fCurIdx = 0;
	self->fBegin = slim_false;
	self->fQueue = in_queue;

	I18NConverter_Initialize(&(self->fConverterClass), in_lang_set);
	bret = JS_Initialize(&(self->fJSClass), &(self->fConverterClass));
	if (!bret) {
		SLIM_SVG_TRACE();
		goto js_fail;
	}

	self->fJSContext = JSContext_New(&(self->fJSClass), in_charset);
	if (!self->fJSContext) {
		SLIM_SVG_TRACE();
		goto context_fail;
	}

	bret = TSVGBound_Initialize(&(self->fBound), in_doc, in_bag, in_allocator);
	if (!bret) {
		SLIM_SVG_TRACE();
		goto bound_fail;
	}

	bret = TSVGBind_Initialize(&(self->fBind), &(self->fBound), in_queue, self->fJSContext);
	if (!bret) {
		SLIM_SVG_TRACE();
		goto bind_fail;
	}

	bret = JSContext_SVG_New(self->fJSContext, &self->fBind);
	if (!bret) {
		SLIM_SVG_TRACE();
		goto svgctx_fail;
	}

	bret = TSVGScript_OffLens_Initialize(&(self->fOffLens));
	if (!bret) {
		SLIM_SVG_TRACE();
		goto linear_fail;
	}

	return slim_true;

linear_fail:
	JSContext_SVG_Delete(self->fJSContext);
svgctx_fail:
	TSVGBind_Finalize(&(self->fBind)); 
bind_fail:
	TSVGBound_Finalize(&(self->fBound));
bound_fail:
	TJSContext_Delete(self->fJSContext);
context_fail:
	JS_Finalize(&(self->fJSClass));
js_fail:
	I18NConverter_Finalize(&(self->fConverterClass));
	return slim_false;
}

static void
TSVGScript_Finalize(TSVGScript *self)
{
	TSVGScript_OffLens_Finalize(&(self->fOffLens));
	JSContext_SVG_Delete(self->fJSContext);
	TSVGBind_Finalize(&(self->fBind));
	TSVGBound_Finalize(&(self->fBound));
	TJSContext_Delete(self->fJSContext);
	JS_Finalize(&(self->fJSClass));
	I18NConverter_Finalize(&(self->fConverterClass));
}

void
TSVGScript_Begin(TSVGScript *self)
{
	/* error document is not executable */
	SLIM_ASSERT(!TSVGScript_DocumentHasError(self));
	self->fBegin = slim_true;
}

TSVGScript*
SVGScript_New(TSVGDocument *in_doc, TMessageQueue *in_queue, TSVGListenerBag *in_bag, slim_int in_lang_set, slim_int in_charset, TTree *in_allocator)
{
	TSVGScript *self;
	slim_bool bret;
	self = slim_memory_zeroalloc(sizeof(TSVGScript));
	if (!self) {
		SLIM_SVG_TRACE();
		return slim_nil;
	}
	bret = TSVGScript_Initialize(self, in_doc, in_queue, in_bag, in_lang_set, in_charset, in_allocator);
	if (!bret){
		SLIM_SVG_TRACE();
		slim_memory_free(self);
		return slim_nil;
	}
	return self;
}

void
TSVGScript_Delete(TSVGScript *self)
{
	TSVGScript_Finalize(self);
	slim_memory_free(self);
}

static slim_int
TSVGScript_BindProgress(TSVGScript *self, TStayCookie *in_stay)
{
	TSVGBind *bind = &self->fBind;
	slim_int iret;
	for (;;){
		iret = TSVGBind_Progress(bind, in_stay);

		if (!SLIM_SVG_IS_E_SAFE(iret)){
			SLIM_SVG_TRACE();
			return iret;
		}

		if(iret == SLIM_E_OK || TSVGBound_IsStateWaitReply(&self->fBound))
			return SLIM_E_OK;

		SLIM_ASSERT(iret == SLIM_E_WOULDBLOCK);
		if (!TStayCookie_IsStayable(in_stay))
			return SLIM_E_WOULDBLOCK;
	}
}

static TJSThread
TSVGScript_NewThreadScript(TSVGScript *self, slim_offlen *in_offlen)
{
	slim_char *s;
	TJSThread thread;
	TSVGDocument *doc = TSVGBind_Document(&self->fBind);
	s = TSVGDocument_LockContentString(doc, in_offlen->off);

	/* 
	 * - in_line is used only debug purpose, so we set it 0 
	 * - in_scope is nil because we are in global.
	 */
	thread = JSThread_NewSS( self->fJSContext, s, in_offlen->len, 0,
		JS_CODETYPE_GLOBAL, JS_FUNCTION_FLAG_INHIBIT_RETURN, slim_nil);
	TSVGDocument_UnlockContentString(doc);
	return thread;
}

static TJSThread
TSVGScript_RegisterOneScript(TSVGScript *self)
{
	slim_offlen offlen;
	TJSThread thread;

	SLIM_ASSERT(TSVGScript_RemainRegistration(self));
	TSVGScript_OffLens_GetAt(self, self->fCurIdx, &offlen);
	self->fCurIdx++;
	thread = TSVGScript_NewThreadScript(self, &offlen);
	if (!thread)
		return slim_nil;

	return thread;
}

#define TJSThread_StopScriptThread(classe, self) TJSThread_SVG_KillEventThread((classe), (self))

slim_int
TSVGScript_ProgressOne(TSVGScript *self, TStayCookie *in_stay)
{
	slim_int sleep, iret;
	if (self->fScriptThread){
		sleep = JS_SVGProgress(&self->fJSClass, TStayCookie_TimeLeft(in_stay));
		self->fBind.fJSLastSleep = sleep;
		if (TJSThread_SVG_IsThreadRunning(self->fScriptThread)){
			return SLIM_E_WOULDBLOCK;
		}
		TJSThread_StopScriptThread(&self->fJSClass, self->fScriptThread);
		self->fScriptThread = slim_nil;
	}
	if (TSVGScript_RemainRegistration(self)){
		self->fScriptThread = TSVGScript_RegisterOneScript(self);
		if(!self->fScriptThread) {
			SLIM_SVG_TRACE();
			/* currently, there are noway to distinguish nomem and invalid sytax. */
			iret = TSVGScript_PostContentError(self, TSVGScript_Document(self));
			if (iret != SLIM_E_OK){
				SLIM_SVG_TRACE();
				return iret;
			}
			return SLIM_E_WOULDBLOCK;
		}
		return SLIM_E_WOULDBLOCK;
	}
	return TSVGScript_BindProgress(self, in_stay);
}

slim_int
TSVGScript_Progress(TSVGScript *self, TStayCookie *in_stay)
{
	slim_int iret;

	if (!self->fBegin)
		return SLIM_E_OK;

	for (;;){
		iret = TSVGScript_ProgressOne(self, in_stay);
		SLIM_SVG_TRACE_IF(!SLIM_SVG_IS_E_SAFE(iret));
		if ((iret == SLIM_E_NOMEM) || (iret == SLIM_E_OK))
			return iret;
		
		if (!TStayCookie_IsStayable(in_stay))
			return SLIM_E_WOULDBLOCK;
	}
}

slim_bool
TSVGScript_AddScript(TSVGScript *self, slim_int in_off, slim_int in_len)
{
	slim_offlen offlen;
	offlen.off = in_off;
	offlen.len = in_len;
	return TSVGScript_OffLens_Add(&(self->fOffLens), &offlen);
}

slim_bool
TSVGScript_IssuedSideEffect(TSVGScript *self)
{
	return TSVGBind_IssuedSideEffect(&self->fBind);
}

TSideEffectUpdate *
TSVGScript_SideEffectUpdate(TSVGScript *self)
{
	return TSVGBind_SideEffectUpdate(&self->fBind);
}

TSVGDocument*
TSVGScript_Document(TSVGScript *self)
{
	return TSVGBind_Document(&self->fBind);
}

TMessageQueue*
TSVGScript_MsgQueue(TSVGScript *self)
{
	return TSVGBound_MessageQueue(self->fBind.fBound);
}

void
TSVGScript_SetMsgResultUndefined(TSVGScript *self)
{
	TSVGBoundMsgResult res;
	TSVGBound_SetMsgResult(self->fBind.fBound, &res);
}

void
TSVGScript_SetMsgResultRect(TSVGScript *self, TFXPRect *in_rect)
{
	TSVGBound_SetMsgResultRect(self->fBind.fBound, in_rect);
}

void
TSVGScript_SetMsgResultBBox(TSVGScript *self, TSVGBBoxRect *in_bbox)
{
	TSVGBound_SetMsgResultBBox(self->fBind.fBound, in_bbox);
}

void
TSVGScript_SetMsgResultPix(TSVGScript *self, slim_pix in_bpix)
{
	TSVGBound_SetMsgResultPix(self->fBind.fBound, in_bpix);
}

void
TSVGScript_SetMsgResultFxp(TSVGScript *self, slim_fxp in_fxp)
{
	TSVGBound_SetMsgResultFxp(self->fBind.fBound, in_fxp);
}

void
TSVGScript_SetMsgResultBool(TSVGScript *self, slim_bool in_bool)
{
	TSVGBound_SetMsgResultBool(self->fBind.fBound, in_bool);
}

void
TSVGScript_SetMsgResultTransform(TSVGScript *self, TFXPTransform* in_trfm)
{
	TSVGBound_SetMsgResultTransform(self->fBind.fBound, in_trfm);
}

void
TSVGScript_SetMsgResultTuple(TSVGScript *self, TFXPTuple* in_tuple)
{
	TSVGBound_SetMsgResultTuple(self->fBind.fBound, in_tuple);
}

slim_int
TSVGScript_AddListenerScript(TSVGScript *self,  slim_pix in_outline, slim_char *in_event_name, slim_int in_event_name_len, slim_int in_off, slim_int in_len)
{
	slim_pix pix;
	slim_int iret;

	iret = TSVGBind_AddListenerScript(&self->fBind, in_outline, in_event_name, in_event_name_len, in_off, in_len, &pix); 

	return slim_svg_compute_dom_err(iret);
}

static slim_int
TSVGScript_PostEventInternal(TSVGScript *self, slim_pix in_target_pix, slim_int in_internal_type, TSVGUIEvent *in_evt)
{
	slim_pix target_pix, listn_pix;
	target_pix = in_target_pix;
	listn_pix = slim_pix_nil;
	if (!TSVGBind_FindNextListener(&self->fBind, in_internal_type, slim_false, &target_pix, &listn_pix))
		return SLIM_E_NOTFOUND;
	if(!TSVGBind_EventThreadRegister(&self->fBind, in_target_pix, in_internal_type, in_evt)) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

slim_int
TSVGScript_PostUIEvent(TSVGScript *self, slim_pix in_target_pix, TSVGUIEvent *in_evt)
{
	if (in_evt->fType == SLIM_EVENT_KEYPRESS && (in_evt->fValue.uKey.fKeyCode == SLIM_VK_ENTER || in_evt->fValue.uKey.fKeyCode == SLIM_VKBASE + '\r')) {
		return TSVGScript_PostEventInternal(self, in_target_pix, SLIM_SVG_DOMEVENT_DOMACTIVATE, in_evt);
	}
	return SLIM_E_NOTFOUND;
}

slim_int
TSVGScript_PostDOMEvent(TSVGScript *self, slim_pix in_target_pix, slim_int in_type, TSVGUIEvent *in_evt)
{
	SLIM_ASSERT(!SVGBind_EventCancelable(in_type));
	return TSVGScript_PostEventInternal(self, in_target_pix, in_type, in_evt);
}

slim_int
TSVGScript_PostDOMEventToSelf(TSVGScript *self, slim_int in_type)
{
	slim_pix pix;
	slim_int iret;
	TSVGUIEvent nilevt;

	iret = TSVGBound_Document_documentElement(&(self->fBound), &pix);
	if (iret != SLIM_SVG_E_DOM_SUCCESS){
		SLIM_SVG_TRACE();
		return slim_svg_compute_dom_err(iret);
	}
	if (pix == slim_pix_nil){
		SLIM_SVG_TRACE();
		return SLIM_E_GENERIC;
	}

	TSVGUIEvent_SetNil(&nilevt);
	return TSVGScript_PostDOMEvent(self, pix, in_type, &nilevt);
}

slim_bool
TSVGScript_IsRunning(TSVGScript *self)
{
	if (TSVGScript_DocumentHasError(self))
		return slim_false;
	if (TSVGBound_IsStateWaitReply(&self->fBound))
		return slim_false;
	if (TSVGBound_IsStateReplied(&self->fBound))
		return slim_true;
	if (TSVGScript_RemainRegistration(self))
		return slim_true;
	if (TSVGBind_RemainEventThread(&self->fBind))
		return slim_true;
	return (0 == self->fBind.fJSLastSleep);
}


void
TJSSVG_ElementTimeControl_beginElementAt(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_fxp in_fxp_0, TJSThread in_thrd)
{
	slim_int iret;
	iret = TSVGBound_ElementTimeControl_beginElementAt(self->fBound, in_elem_pix, in_fxp_0);
	SLIM_ASSERT(iret == SLIM_SVG_E_DOM_SUCCESS);
	TJSThread_ReturnSetBool(in_thrd, slim_true);
}

void
TJSSVG_ElementTimeControl_beginElement(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSThread in_thrd)
{
	slim_int iret;

	iret = TSVGBound_ElementTimeControl_beginElement(self->fBound, in_elem_pix);
	SLIM_ASSERT(iret == SLIM_SVG_E_DOM_SUCCESS);
	TJSThread_ReturnSetBool(in_thrd, slim_true);
}

void
TJSSVG_ElementTimeControl_endElementAt(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_fxp in_fxp_0, TJSThread in_thrd)
{
	slim_int iret;
	iret = TSVGBound_ElementTimeControl_endElementAt(self->fBound, in_elem_pix, in_fxp_0);
	SLIM_ASSERT(iret == SLIM_SVG_E_DOM_SUCCESS);
	TJSThread_ReturnSetBool(in_thrd, slim_true);
}

void
TJSSVG_ElementTimeControl_endElement(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSThread in_thrd)
{
	slim_int iret;

	iret = TSVGBound_ElementTimeControl_endElement(self->fBound, in_elem_pix);
	SLIM_ASSERT(iret == SLIM_SVG_E_DOM_SUCCESS);
	TJSThread_ReturnSetBool(in_thrd, slim_true);
}

void
TJSSVG_SVGSVGElement_createSVGRGBColor(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_int in_int_0, slim_int in_int_1, slim_int in_int_2, TJSThread in_thrd)
{
	TJSObject obj;
	TJSClass *classe;
	
	classe = TJSThread_JSClass(in_thrd);

	obj = TJSThread_RGBColorObjNew(in_thrd, in_int_0, in_int_1, in_int_2);
	if(!obj){
		SLIM_SVG_TRACE();
		TJSThread_ReturnSetUndefined(in_thrd); /* nomem */
		return;
	}
	TJSThread_ReturnSetObj(in_thrd, obj);
	TJSObject_GCUnlock(classe, obj);
	SLIM_JSCLASS_GENERIC_DUMP(classe, obj, SLIM_T("SVGRGBColor"));
	return;
}

void
TJSSVG_SVGSVGElement_createSVGRect(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSThread in_thrd)
{
	TJSObject obj;
	TJSClass *classe;
	
	classe = TJSThread_JSClass(in_thrd);

	obj = TJSThread_SVGRectObjNew(in_thrd, cSlim_fxp_zero, cSlim_fxp_zero, cSlim_fxp_zero, cSlim_fxp_zero);
	if(!obj){
		SLIM_SVG_TRACE();
		TJSThread_ReturnSetUndefined(in_thrd); /* nomem */
		return;
	}
	TJSThread_ReturnSetObj(in_thrd, obj);
	TJSObject_GCUnlock(classe, obj);
	SLIM_JSCLASS_GENERIC_DUMP(classe, obj, SLIM_T("SVGRect"));
	return;
}


void
TJSThread_ReturnSetFxp(TJSThread self, slim_fxp in_fxp)
{
	TJSValue v;

	TJSValue_SetFxp(&v, in_fxp);
	TJSThread_ReturnSet(self, &v);
}

void
TJSSVG_TraitAccess_getFloatTrait(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, TJSThread in_thrd)
{
	slim_int iret;
	slim_fxp fxp;

	iret = TSVGBound_TraitAccess_getFloatTrait(self->fBound, in_elem_pix, in_s_0, in_len_0, &fxp);
	if (iret != SLIM_SVG_E_DOM_SUCCESS)
		goto undefined;
	TJSThread_ReturnSetFxp(in_thrd, fxp);
	return;
undefined:
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_TraitAccess_getFloatPresentationTrait(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, TJSThread in_thrd)
{
	slim_int iret;
	slim_fxp fxp;

	iret = TSVGBound_TraitAccess_getFloatPresentationTrait(self->fBound, in_elem_pix, in_s_0, in_len_0, &fxp);
	if (iret != SLIM_SVG_E_DOM_SUCCESS)
		goto undefined;
	TJSThread_ReturnSetFxp(in_thrd, fxp);
	return;
undefined:
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_TraitAccess_getRGBColorTrait(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, TJSThread in_thrd)
{
	slim_int iret;
	slim_int r, g, b;
	TJSObject obj;
	TJSClass *classe;

	iret = TSVGBound_TraitAccess_getRGBColorTrait(self->fBound, in_elem_pix, in_s_0, in_len_0, &r, &g, &b);
	if (iret != SLIM_SVG_E_DOM_SUCCESS)
		goto undefined;

	obj = TJSThread_RGBColorObjNew(in_thrd, r, g, b);
	if(!obj)
		goto undefined;

	classe = TJSThread_JSClass(in_thrd);

	TJSThread_ReturnSetObj(in_thrd, obj);
	TJSObject_GCUnlock(classe, obj);
	SLIM_JSCLASS_GENERIC_DUMP(classe, obj, SLIM_T("SVGRGBColor"));
	return;

undefined:
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_TraitAccess_getRGBColorPresentationTrait(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, TJSThread in_thrd)
{
	slim_int iret;
	slim_int r, g, b;
	TJSObject obj;
	TJSClass *classe;

	iret = TSVGBound_TraitAccess_getRGBColorPresentationTrait(self->fBound, in_elem_pix, in_s_0, in_len_0, &r, &g, &b);
	if (iret != SLIM_SVG_E_DOM_SUCCESS)
		goto undefined;

	obj = TJSThread_RGBColorObjNew(in_thrd, r, g, b);
	if(!obj)
		goto undefined;

	classe = TJSThread_JSClass(in_thrd);

	TJSThread_ReturnSetObj(in_thrd, obj);
	TJSObject_GCUnlock(classe, obj);
	SLIM_JSCLASS_GENERIC_DUMP(classe, obj, SLIM_T("SVGRGBColor"));
	return;

undefined:
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_TraitAccess_getRectTrait(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, TJSThread in_thrd)
{
	slim_int iret;
	slim_fxp x, y, w, h;
	TJSObject obj;
	TJSClass *classe;

	iret = TSVGBound_TraitAccess_getRectTrait(self->fBound, in_elem_pix, in_s_0, in_len_0, &x, &y, &w, &h);
	if (iret != SLIM_SVG_E_DOM_SUCCESS)
		goto undefined;

	obj = TJSThread_SVGRectObjNew(in_thrd, x, y, w, h);
	if(!obj)
		goto undefined;

	classe = TJSThread_JSClass(in_thrd);

	TJSThread_ReturnSetObj(in_thrd, obj);
	TJSObject_GCUnlock(classe, obj);
	return;

undefined:
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_TraitAccess_getRectPresentationTrait(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, TJSThread in_thrd)
{
	slim_int iret;
	slim_fxp x, y, w, h;
	TJSObject obj;
	TJSClass *classe;

	iret = TSVGBound_TraitAccess_getRectPresentationTrait(self->fBound, in_elem_pix, in_s_0, in_len_0, &x, &y, &w, &h);
	if (iret != SLIM_SVG_E_DOM_SUCCESS)
		goto undefined;

	obj = TJSThread_SVGRectObjNew(in_thrd, x, y, w, h);
	if(!obj)
		goto undefined;

	classe = TJSThread_JSClass(in_thrd);

	TJSThread_ReturnSetObj(in_thrd, obj);
	TJSObject_GCUnlock(classe, obj);
	return;

undefined:
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_TraitAccess_getMatrixTrait(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, TJSThread in_thrd)
{
	slim_int iret;
	slim_fxp_h a, b, c, d, e, f;
	TJSObject obj;
	TJSClass *classe;

	iret = TSVGBound_TraitAccess_getMatrixTrait(self->fBound, in_elem_pix, in_s_0, in_len_0, &a, &b, &c, &d, &e, &f);
	if (iret != SLIM_SVG_E_DOM_SUCCESS)
		goto undefined;

	obj = TJSThread_SVGMatrixObjNew(in_thrd, self, a, b, c, d, e, f);
	if(!obj)
		goto undefined;

	classe = TJSThread_JSClass(in_thrd);

	TJSThread_ReturnSetObj(in_thrd, obj);
	TJSObject_GCUnlock(classe, obj);
	return;

undefined:
	TJSThread_ReturnSetUndefined(in_thrd);
}


void
TJSSVG_TraitAccess_getMatrixPresentationTrait(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, TJSThread in_thrd)
{
	slim_int iret;
	slim_fxp_h a, b, c, d, e, f;
	TJSObject obj;
	TJSClass *classe;

	iret = TSVGBound_TraitAccess_getMatrixPresentationTrait(self->fBound, in_elem_pix, in_s_0, in_len_0, &a, &b, &c, &d, &e, &f);
	if (iret != SLIM_SVG_E_DOM_SUCCESS)
		goto undefined;

	obj = TJSThread_SVGMatrixObjNew(in_thrd, self, a, b, c, d, e, f);
	if(!obj)
		goto undefined;

	classe = TJSThread_JSClass(in_thrd);

	TJSThread_ReturnSetObj(in_thrd, obj);
	TJSObject_GCUnlock(classe, obj);
	return;

undefined:
	TJSThread_ReturnSetUndefined(in_thrd);
}


void
TJSSVG_TraitAccess_getTrait(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, TJSThread in_thrd)
{
	TJSString jstr;
	TString tstr;
	slim_int iret;

	iret = TSVGBound_TraitAccess_getTrait(self->fBound, in_elem_pix, in_s_0, in_len_0, &tstr);
	if (iret != SLIM_SVG_E_DOM_SUCCESS)
		goto undefined;
	jstr = JSString_NewTS(tstr);
	TString_Delete(tstr);
	if(!jstr)
		goto undefined;

	TJSThread_ReturnSetTS(in_thrd, jstr);
	return;

undefined:
	TJSThread_ReturnSetUndefined(in_thrd);
}


void
TJSSVG_TraitAccess_getPresentationTrait(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, TJSThread in_thrd)
{
	TJSString jstr;
	TString tstr;
	slim_int iret;

	iret = TSVGBound_TraitAccess_getPresentationTrait(self->fBound, in_elem_pix, in_s_0, in_len_0, &tstr);
	if (iret != SLIM_SVG_E_DOM_SUCCESS)
		goto undefined;
	jstr = JSString_NewTS(tstr);
	TString_Delete(tstr);
	if(!jstr)
		goto undefined;

	TJSThread_ReturnSetTS(in_thrd, jstr);
	return;

undefined:
	TJSThread_ReturnSetUndefined(in_thrd);
}


void
TJSSVG_TraitAccess_setTrait(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, slim_char *in_s_1, slim_int in_len_1, TJSThread in_thrd)
{
	slim_int iret;

	iret = TSVGBound_TraitAccess_setTrait(self->fBound, in_elem_pix, in_s_0, in_len_0, in_s_1, in_len_1);
	SLIM_SVG_TRACE_IF(iret != SLIM_SVG_E_DOM_SUCCESS);
	if (iret != SLIM_SVG_E_DOM_SUCCESS)
		goto undefined;
	TJSThread_ReturnSetUndefined(in_thrd);
	return;

undefined:
	TJSThread_ReturnSetUndefined(in_thrd);
}


void
TJSSVG_TraitAccess_getTraitNS(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, slim_char *in_s_1, slim_int in_len_1, TJSThread in_thrd)
{
	TJSString jstr;
	TString tstr;
	slim_int iret;

	iret = TSVGBound_TraitAccess_getTraitNS(self->fBound, in_elem_pix, in_s_0, in_len_0, in_s_1, in_len_1, &tstr);
	if (iret != SLIM_SVG_E_DOM_SUCCESS)
		goto undefined;
	if (tstr) {
		jstr = JSString_NewTS(tstr);
		TString_Delete(tstr);
	} else {
		jstr = JSString_NewSS(SLIM_T(""), 0);
	}
	if(!jstr)
		goto undefined;

	TJSThread_ReturnSetTS(in_thrd, jstr);
	return;

undefined:
	TJSThread_ReturnSetUndefined(in_thrd);
}


void
TJSSVG_TraitAccess_getPresentationTraitNS(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, slim_char *in_s_1, slim_int in_len_1, TJSThread in_thrd)
{
		TJSString jstr;
	TString tstr;
	slim_int iret;

	iret = TSVGBound_TraitAccess_getPresentationTraitNS(self->fBound, in_elem_pix, in_s_0, in_len_0, in_s_1, in_len_1, &tstr);
	if (iret != SLIM_SVG_E_DOM_SUCCESS)
		goto undefined;
	if (tstr) {
		jstr = JSString_NewTS(tstr);
		TString_Delete(tstr);
	} else {
		jstr = JSString_NewSS(SLIM_T(""), 0);
	}
	if(!jstr)
		goto undefined;

	TJSThread_ReturnSetTS(in_thrd, jstr);
	return;

undefined:
	TJSThread_ReturnSetUndefined(in_thrd);
}


void
TJSSVG_TraitAccess_setTraitNS(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, slim_char *in_s_1, slim_int in_len_1, slim_char *in_s_2, slim_int in_len_2, TJSThread in_thrd)
{
	slim_int iret;

	iret = TSVGBound_TraitAccess_setTraitNS(self->fBound, in_elem_pix, in_s_0, in_len_0, in_s_1, in_len_1, in_s_2, in_len_2);
	SLIM_SVG_TRACE_IF(iret != SLIM_SVG_E_DOM_SUCCESS);
	if (iret != SLIM_SVG_E_DOM_SUCCESS)
		goto undefined;
	TJSThread_ReturnSetUndefined(in_thrd);
	return;

undefined:
	TJSThread_ReturnSetUndefined(in_thrd);
}


static slim_bool
TJSObject_FindIntSS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_len, slim_int *out_val)
{
	slim_bool bret;
	TJSValue val;

	bret = TJSObject_InvokeGetSS(in_thrd, self, in_s, in_len, &val);
	if(!bret)
		return slim_false;
	if(TJSValue_IsInt(&val) && TJSValue_IsFinite(&val)){
		if(out_val)
			*out_val = TJSValue_Int(&val);
		return slim_true;
	}
	return slim_false;
}
#define TJSObject_FindIntCS(thrd, self, name, val) TJSObject_FindIntSS((thrd), (self), (name), slim_strlen(name), (val))

static slim_bool
TJSObject_FindDoubleSS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_len, slim_double *out_val)
{
	slim_bool bret;
	TJSValue val;

	bret = TJSObject_InvokeGetSS(in_thrd, self, in_s, in_len, &val);
	if(!bret)
		return slim_false;
	if(TJSValue_IsNumber(&val) && TJSValue_IsFinite(&val)){
		if(out_val)
			*out_val = TJSValue_ToDouble(&val);
		return slim_true;
	}
	return slim_false;
}
#define TJSObject_FindDoubleCS(thrd, self, name, val) TJSObject_FindDoubleSS((thrd), (self), (name), slim_strlen(name), (val))



static slim_bool
TJSObject_Color_RGB(TJSThread in_thrd, TJSObject self, slim_int *out_r, slim_int *out_g, slim_int *out_b)
{
	slim_bool bret;

	if (!self)
		return slim_false;
	bret = TJSObject_FindIntCS(in_thrd, self, SLIM_T("red"), out_r);
	bret = bret && TJSObject_FindIntCS(in_thrd, self, SLIM_T("green"), out_g);
	bret = bret && TJSObject_FindIntCS(in_thrd, self, SLIM_T("blue"), out_b);

	return bret;
}

static slim_bool
TJSObject_Rect_XYWH(TJSThread in_thrd, TJSObject self, slim_fxp *out_x, slim_fxp *out_y, slim_fxp *out_w, slim_fxp *out_h)
{
	slim_bool bret;

	if (!self)
		return slim_false;
	
	bret = TJSObject_FindFxpCS(in_thrd, self, SLIM_T("x"), out_x);
	bret = bret && TJSObject_FindFxpCS(in_thrd, self, SLIM_T("y"), out_y);
	bret = bret && TJSObject_FindFxpCS(in_thrd, self, SLIM_T("width"), out_w);
	bret = bret && TJSObject_FindFxpCS(in_thrd, self, SLIM_T("height"), out_h);

	return bret;
}

static slim_bool
TJSObject_Matrix(TJSThread in_thrd, TJSObject self, slim_fxp_h *out_a, slim_fxp_h *out_b, slim_fxp_h *out_c, slim_fxp_h *out_d, slim_fxp_h *out_e, slim_fxp_h *out_f)
{
	slim_bool bret;

	if (!self)
		return slim_false;
	
	bret = TJSObject_FindFxphCS(in_thrd, self, SLIM_T("a"), out_a);
	bret = bret && TJSObject_FindFxphCS(in_thrd, self, SLIM_T("b"), out_b);
	bret = bret && TJSObject_FindFxphCS(in_thrd, self, SLIM_T("c"), out_c);
	bret = bret && TJSObject_FindFxphCS(in_thrd, self, SLIM_T("d"), out_d);
	bret = bret && TJSObject_FindFxphCS(in_thrd, self, SLIM_T("e"), out_e);
	bret = bret && TJSObject_FindFxphCS(in_thrd, self, SLIM_T("f"), out_f);

	return bret;
}

static slim_bool
TJSObject_MatrixDouble(TJSThread in_thrd, TJSObject self, slim_double *out_a, slim_double *out_b, slim_double *out_c, slim_double *out_d, slim_double *out_e, slim_double *out_f)
{
	slim_fxp_h a, b, c, d, e, f;
	slim_bool bret;

	bret = TJSObject_Matrix(in_thrd, self, &a, &b, &c, &d, &e, &f);
	if (!bret){
		SLIM_SVG_TRACE();
		return slim_false;
	}

	*out_a = SLIM_FXP_H_DOUBLE(a);
	*out_b = SLIM_FXP_H_DOUBLE(b);
	*out_c = SLIM_FXP_H_DOUBLE(c);
	*out_d = SLIM_FXP_H_DOUBLE(d);
	*out_e = SLIM_FXP_H_DOUBLE(e);
	*out_f = SLIM_FXP_H_DOUBLE(f);

	return slim_true;
}

void
TJSSVG_TraitAccess_setRGBColorTrait(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, TJSObject in_obj_1, TJSThread in_thrd)
{
	slim_int r, g, b, iret;
	slim_bool bret;

	bret = TJSObject_Color_RGB(in_thrd, in_obj_1, &r, &g, &b);
	if (!bret)
		goto undefined;

	iret = TSVGBound_TraitAccess_setRGBColorTrait(self->fBound, in_elem_pix, in_s_0, in_len_0, r, g, b);
	if (iret != SLIM_SVG_E_DOM_SUCCESS)
		goto undefined;
	TJSThread_ReturnSetUndefined(in_thrd);
	return;

undefined:
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_TraitAccess_setRectTrait(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, TJSObject in_obj_1, TJSThread in_thrd)
{
	slim_int iret;
	slim_fxp x, y, w, h;
	slim_bool bret;

	bret = TJSObject_Rect_XYWH(in_thrd, in_obj_1, &x, &y, &w, &h);
	if (!bret)
		goto undefined;

	iret = TSVGBound_TraitAccess_setRectTrait(self->fBound, in_elem_pix, in_s_0, in_len_0, x, y, w, h);
	if (iret != SLIM_SVG_E_DOM_SUCCESS)
		goto undefined;
	TJSThread_ReturnSetUndefined(in_thrd);
	return;

undefined:
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_TraitAccess_setMatrixTrait(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, TJSObject in_obj_1, TJSThread in_thrd)
{
	slim_int iret;
	slim_fxp_h a, b, c, d, e, f;
	slim_bool bret;

	bret = TJSObject_Matrix(in_thrd, in_obj_1, &a, &b, &c, &d, &e, &f);
	if (!bret)
		goto undefined;

	iret = TSVGBound_TraitAccess_setMatrixTrait(self->fBound, in_elem_pix, in_s_0, in_len_0, a, b, c, d, e, f);
	if (iret != SLIM_SVG_E_DOM_SUCCESS)
		goto undefined;
	TJSThread_ReturnSetUndefined(in_thrd);
	return;

undefined:
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_SVGLocatable_getScreenBBox(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSThread in_thrd)
{
	slim_int iret;
	slim_fxp x, y, w, h;
	TJSObject obj;
	TJSClass *classe;

	iret = TSVGBound_SVGLocatable_getScreenBBox(self->fBound, in_elem_pix, &x, &y, &w, &h);
	if (iret == SLIM_SVG_E_DOM_YIELD) {
		TJSThread_WouldBlock(in_thrd);
		return ;
	}
	if (iret != SLIM_SVG_E_DOM_SUCCESS)
		goto undefined;
	obj = TJSThread_SVGRectObjNew(in_thrd, x, y, w, h);
	if(!obj)
		goto undefined;
	classe = TJSThread_JSClass(in_thrd);

	TJSThread_ReturnSetObj(in_thrd, obj);
	TJSObject_GCUnlock(classe, obj);
	SLIM_JSCLASS_GENERIC_DUMP(classe, obj, SLIM_T("SVGRect"));
	return;

undefined:
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_SVGLocatable_getBBox(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSThread in_thrd)
{
	slim_int iret;
	slim_fxp x, y, w, h;
	TJSObject obj;
	TJSClass *classe;

	iret = TSVGBound_SVGLocatable_getBBox(self->fBound, in_elem_pix, &x, &y, &w, &h);
	if (iret == SLIM_SVG_E_DOM_YIELD) {
		TJSThread_WouldBlock(in_thrd);
		return ;
	}
	if (iret != SLIM_SVG_E_DOM_SUCCESS)
		goto undefined;
	obj = TJSThread_SVGRectObjNew(in_thrd, x, y, w, h);
	if(!obj)
		goto undefined;
	classe = TJSThread_JSClass(in_thrd);

	TJSThread_ReturnSetObj(in_thrd, obj);
	TJSObject_GCUnlock(classe, obj);
	SLIM_JSCLASS_GENERIC_DUMP(classe, obj, SLIM_T("SVGRect"));
	return;

undefined:
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_Node_removeChild(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSObject in_obj_0, TJSThread in_thrd)
{
	slim_int iret;
	TJSObject obj;
	TJSClass *classe;
	slim_pix pix, child;

	classe = TJSThread_JSClass(in_thrd);

	if (!TJSObject_SVG_IsNode(classe, in_obj_0))
		goto undefined;

	child = TJSObject_SVG_ElemPix(classe, in_obj_0);
	iret = TSVGBound_Node_removeChild(self->fBound, in_elem_pix, child, &pix);
	if (iret == SLIM_SVG_E_DOM_YIELD) {
		TJSThread_WouldBlock(in_thrd);
		return ;
	}
	if (iret != SLIM_SVG_E_DOM_SUCCESS)
		goto undefined;
	SLIM_ASSERT(pix == child);

	obj = JSSVG_Element_New(self, in_thrd, child);
	SLIM_ASSERT(obj); /* obj must be created already */

	TJSThread_ReturnSetObj(in_thrd, obj);
	TJSObject_GCUnlock(classe, obj); /* for JSSVG_Element_New */
	TJSObject_GCUnlock(classe, obj); /* for unchain of tree */
	SLIM_SVGBIND_ELEM_DUMP(self, child, obj);
	return;

undefined:
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_Node_appendChild(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSObject in_obj_0, TJSThread in_thrd)
{
	slim_int iret;
	TJSClass *classe;
	slim_pix pix, child;

	classe = TJSThread_JSClass(in_thrd);
	if (!TJSObject_SVG_IsNode(classe, in_obj_0))
		goto undefined;
	
	child = TJSObject_SVG_ElemPix(classe, in_obj_0);
	iret = TSVGBind_Node_appendChild(self, in_elem_pix, child, &pix);
	if (iret == SLIM_SVG_E_DOM_YIELD) {
		TJSThread_WouldBlock(in_thrd);
		return ;
	}
	if (iret != SLIM_SVG_E_DOM_SUCCESS)
		goto undefined;
	SLIM_ASSERT(pix == child);

	TJSObject_GCLock(classe, in_obj_0); /* tree refere this node */
	SLIM_SVGBIND_ELEM_DUMP(self, child, in_obj_0);
	TJSThread_ReturnSetObj(in_thrd, in_obj_0);
	SLIM_SVGBIND_ELEM_DUMP(self, child, in_obj_0);
	return;

undefined:
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_Node_insertBefore(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSObject in_obj_0, TJSObject in_obj_1, TJSThread in_thrd)
{
	slim_int iret;
	TJSClass *classe;
	slim_pix pix, child, ref_child;

	classe = TJSThread_JSClass(in_thrd);
	if (!TJSObject_SVG_IsNode(classe, in_obj_0))
		goto undefined;

	child = TJSObject_SVG_ElemPix(classe, in_obj_0);
	if (slim_nil == in_obj_1) {
		iret = TSVGBind_Node_appendChild(self, in_elem_pix, child, &pix);
	} else {
		if (!TJSObject_SVG_IsNode(classe, in_obj_1))
			goto undefined;
		ref_child = TJSObject_SVG_ElemPix(classe, in_obj_1);
		iret = TSVGBind_Node_insertBefore(self, in_elem_pix, child, ref_child, &pix);
	}

	if (iret == SLIM_SVG_E_DOM_YIELD) {
		TJSThread_WouldBlock(in_thrd);
		return ;
	}
	if (iret != SLIM_SVG_E_DOM_SUCCESS)
		goto undefined;
	SLIM_ASSERT(pix == child);

	TJSObject_GCLock(classe, in_obj_0); /* tree refere this node */
	SLIM_SVGBIND_ELEM_DUMP(self, child, in_obj_0);
	TJSThread_ReturnSetObj(in_thrd, in_obj_0);
	SLIM_SVGBIND_ELEM_DUMP(self, child, in_obj_0);
	return;

undefined:
	TJSThread_ReturnSetUndefined(in_thrd);
}

#ifdef SLIM_CONFIG_DEBUG
static slim_int
TJSObject_Debug_LockCount(TJSClass *in_class, TJSObject in_obj)
{
	iTJSObject *iobj;
	slim_int count;
	iobj = TJSObject_Lock(in_class, in_obj);
	count = iobj->fGCLockCount;
	TJSObject_Unlock(in_class, in_obj);
	return count;
}

static slim_int
TSVGBind_Debug_ObjLockCount(TSVGBind *self, TJSObject in_obj)
{
	return TJSObject_Debug_LockCount(self->fJSClass, in_obj);
}
#endif

#ifdef SLIM_CONFIG_DEBUG_SVG_DOM_JSLOCK
static void
TSVGBind_Debug_ElementLockCount(TSVGBind *self, slim_pix in_elem_pix, TJSObject in_obj, char *in_filename, slim_int in_line)
{
	TSVGBound *bound;
	TSVGBox *target_box;
	slim_split_ss name;

	bound = self->fBound;
	target_box = TSVGBound_LockBox(bound, in_elem_pix);
	TOutlineNameID_LockElementName(&(target_box->uElement.fBase.fNameID), &name);
	SLIM_DP(("element: name=%.*s lockcount=%d obj=%x pix=%x file=%s line=%d", name.len, name.s, TSVGBind_Debug_ObjLockCount(self, in_obj), in_obj, in_elem_pix, in_filename, in_line));
	TOutlineNameID_UnlockElementName(&(target_box->uElement.fBase.fNameID));
	TSVGBound_UnlockBox(bound, in_elem_pix);
}
static void
TSVGBind_Debug_EventLockCount(TSVGBind *self, slim_pix in_evtthrd_pix, TJSObject in_obj, char *in_filename, slim_int in_line)
{
	slim_char *evtname;

	evtname = TSVGBind_LockThreadName(self, in_evtthrd_pix);
	SLIM_DP(("event: name=%s lockcount=%d obj=%x pix=%x file=%s line=%d", evtname, TSVGBind_Debug_ObjLockCount(self, in_obj), in_obj, in_evtthrd_pix, evtname, in_filename, in_line));
	TSVGBind_UnlockThreadName(self, in_evtthrd_pix);
}
static void
TJSObject_Debug_GenericLockCount(TJSClass *classe, TJSObject in_obj, char *in_filename, slim_int in_line, slim_char *in_type)
{
	SLIM_DP(("%s: lockcount=%d obj=%x file=%s line=%d", in_type,  TJSObject_Debug_LockCount(classe, in_obj), in_obj, in_filename, in_line));
}
#endif

void
TJSSVG_SVGSVGElement_getCurrentTime(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSThread in_thrd)
{
	slim_int iret;
	slim_fxp cur_time;

	iret = TSVGBound_SVGSVGElement_getCurrentTime(self->fBound, in_elem_pix, &cur_time);
	if (SLIM_SVG_E_DOM_YIELD == iret) {
		TJSThread_WouldBlock(in_thrd);
		return;
	}

	if (SLIM_SVG_E_DOM_SUCCESS != iret)
		goto undefined;
	TJSThread_ReturnSetFxp(in_thrd, cur_time);
	return;

undefined:
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_SVGElement_focus(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSThread in_thrd)
{
	slim_int err;

	err = TSVGBound_SVGElement_setFocus(self->fBound, in_elem_pix);
	if (err != SLIM_SVG_E_DOM_SUCCESS){
		SLIM_SVG_TRACE();
	}
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_SVGSVGElement_animationsPaused(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSThread in_thrd)
{
	slim_int err;
	slim_bool is_paused;

	err = TSVGBound_SVGSVGElement_animationsPaused(self->fBound, in_elem_pix, &is_paused);
	if (err == SLIM_SVG_E_DOM_YIELD) {
		TJSThread_WouldBlock(in_thrd);
		return ;
	}
	if (err != SLIM_SVG_E_DOM_SUCCESS){
		SLIM_SVG_TRACE();
		TJSThread_ReturnSetUndefined(in_thrd);
		return;
	}
	TJSThread_ReturnSetBool(in_thrd, is_paused);
}

void
TJSSVG_SVGSVGElement_pauseAnimations(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSThread in_thrd)
{
	slim_int err;

	err = TSVGBound_SVGSVGElement_pauseAnimations(self->fBound, in_elem_pix);
	if (err != SLIM_SVG_E_DOM_SUCCESS){
		SLIM_SVG_TRACE();
	}
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_SVGSVGElement_unpauseAnimations(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSThread in_thrd)
{
	slim_int err;

	err = TSVGBound_SVGSVGElement_unpauseAnimations(self->fBound, in_elem_pix);
	if (err != SLIM_SVG_E_DOM_SUCCESS){
		SLIM_SVG_TRACE();
	}
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_SVGSVGElement_createSVGMatrixComponents(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_fxp in_fxp_0, slim_fxp in_fxp_1, slim_fxp in_fxp_2, slim_fxp in_fxp_3, slim_fxp in_fxp_4, slim_fxp in_fxp_5, TJSThread in_thrd)
{
	TJSObject obj;
	TJSClass *classe;
	slim_fxp_h a, b, c, d, e, f;
	
	classe = TJSThread_JSClass(in_thrd);

	SLIM_FXP_H_SET_FXP(a, in_fxp_0);
	SLIM_FXP_H_SET_FXP(b, in_fxp_1);
	SLIM_FXP_H_SET_FXP(c, in_fxp_2);
	SLIM_FXP_H_SET_FXP(d, in_fxp_3);
	SLIM_FXP_H_SET_FXP(e, in_fxp_4);
	SLIM_FXP_H_SET_FXP(f, in_fxp_5);
	obj = TJSThread_SVGMatrixObjNew(in_thrd, self, a, b, c, d, e, f);
	if(!obj){
		SLIM_SVG_TRACE();
		TJSThread_ReturnSetUndefined(in_thrd); /* nomem */
		return;
	}
	TJSThread_ReturnSetObj(in_thrd, obj);
	TJSObject_GCUnlock(classe, obj);
	SLIM_JSCLASS_GENERIC_DUMP(classe, obj, SLIM_T("SVGMatrix"));
	return;
}

void
TJSSVG_SVGMatrix_getComponent(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_int in_int_0, TJSThread in_thrd)
{
	slim_bool bret;
	slim_fxp fxp;
	slim_fxp_h fxph;

	switch (in_int_0) {
	case 0:
		bret = TJSObject_FindFxphCS(in_thrd, in_js_obj, SLIM_T("a"), &fxph);
		break;
	case 1:
		bret = TJSObject_FindFxphCS(in_thrd, in_js_obj, SLIM_T("b"), &fxph);
		break;
	case 2:
		bret = TJSObject_FindFxphCS(in_thrd, in_js_obj, SLIM_T("c"), &fxph);
		break;
	case 3:
		bret = TJSObject_FindFxphCS(in_thrd, in_js_obj, SLIM_T("d"), &fxph);
		break;
	case 4:
		bret = TJSObject_FindFxphCS(in_thrd, in_js_obj, SLIM_T("e"), &fxph);
		break;
	case 5:
		bret = TJSObject_FindFxphCS(in_thrd, in_js_obj, SLIM_T("f"), &fxph);
		break;
	default:
		bret = slim_false;
		SLIM_FXP_H_SET(fxph, cSlim_fxp_h_zero);
		SLIM_SVG_TRACE();
	}

	if (!bret) {
		TJSThread_ReturnSetUndefined(in_thrd);
		return;
	}

	SLIM_FXP_SET_FXP_H(fxp, fxph);
	TJSThread_ReturnSetFxp(in_thrd, fxp);
}

void
TJSSVG_SVGMatrix_multiply(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSObject in_obj_0, TJSThread in_thrd)
{
	slim_bool bret;
	slim_double a1, b1, c1, d1, e1, f1;
	slim_double a2, b2, c2, d2, e2, f2;
	slim_fxp_h a3, b3, c3, d3, e3, f3;
	TJSObject obj;
	TJSClass *classe;

	SLIM_DOUBLE_UNINITIALIZE(a2);
	SLIM_DOUBLE_UNINITIALIZE(b2);
	SLIM_DOUBLE_UNINITIALIZE(c2);
	SLIM_DOUBLE_UNINITIALIZE(d2);
	SLIM_DOUBLE_UNINITIALIZE(e2);
	SLIM_DOUBLE_UNINITIALIZE(f2);

	classe = TJSThread_JSClass(in_thrd);

	bret = TJSObject_MatrixDouble(in_thrd, in_js_obj, &a1, &b1, &c1, &d1, &e1, &f1);
	bret = bret && TJSObject_MatrixDouble(in_thrd, in_obj_0, &a2, &b2, &c2, &d2, &e2, &f2);
	if (!bret) {
		SLIM_SVG_TRACE();
		TJSThread_ReturnSetUndefined(in_thrd);
		return;
	}

	SLIM_FXP_H_SET_DOUBLE(a3, a1*a2 + c1*b2);
	SLIM_FXP_H_SET_DOUBLE(b3, b1*a2 + d1*b2);
	SLIM_FXP_H_SET_DOUBLE(c3, a1*c2 + c1*d2);
	SLIM_FXP_H_SET_DOUBLE(d3, b1*c2 + d1*d2);
	SLIM_FXP_H_SET_DOUBLE(e3, a1*e2 + c1*f2 + e1);
	SLIM_FXP_H_SET_DOUBLE(f3, b1*e2 + d1*f2 + f1);

	obj = TJSThread_SVGMatrixObjNew(in_thrd, self, a3, b3, c3, d3, e3, f3);
	if (!obj){
		SLIM_SVG_TRACE();
		TJSThread_ReturnSetUndefined(in_thrd);
		return;
	}

	TJSThread_ReturnSetObj(in_thrd, obj);
	TJSObject_GCUnlock(classe, obj);
	SLIM_JSCLASS_GENERIC_DUMP(classe, obj, SLIM_T("SVGMatrix"));
}

void
TJSSVG_SVGMatrix_rotate(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_fxp in_fxp_0, TJSThread in_thrd)
{
	slim_bool bret;
	slim_double a1, b1, c1, d1, e1, f1;
	slim_double a2, b2, c2, d2;
	slim_fxp_h a3, b3, c3, d3, e3, f3;
	slim_fxp_h sin, cos;
	TJSObject obj;
	TJSClass *classe;

	classe = TJSThread_JSClass(in_thrd);

	bret = TJSObject_MatrixDouble(in_thrd, in_js_obj, &a1, &b1, &c1, &d1, &e1, &f1);
	if (!bret) {
		SLIM_SVG_TRACE();
		TJSThread_ReturnSetUndefined(in_thrd);
		return;
	}

	slim_trig_sin_cos(in_fxp_0, &sin, &cos);
	a2 = SLIM_FXP_H_DOUBLE(cos);
	b2 = SLIM_FXP_H_DOUBLE(sin);
	c2 = SLIM_FXP_H_DOUBLE(sin) * -1;
	d2 = SLIM_FXP_H_DOUBLE(cos);

	SLIM_FXP_H_SET_DOUBLE(a3, a1*a2 + c1*b2);
	SLIM_FXP_H_SET_DOUBLE(b3, b1*a2 + d1*b2);
	SLIM_FXP_H_SET_DOUBLE(c3, a1*c2 + c1*d2);
	SLIM_FXP_H_SET_DOUBLE(d3, b1*c2 + d1*d2);
	SLIM_FXP_H_SET_DOUBLE(e3, e1);
	SLIM_FXP_H_SET_DOUBLE(f3, f1);

	obj = TJSThread_SVGMatrixObjNew(in_thrd, self, a3, b3, c3, d3, e3, f3);
	if (!obj){
		SLIM_SVG_TRACE();
		TJSThread_ReturnSetUndefined(in_thrd);
		return;
	}

	TJSThread_ReturnSetObj(in_thrd, obj);
	TJSObject_GCUnlock(classe, obj);
	SLIM_JSCLASS_GENERIC_DUMP(classe, obj, SLIM_T("SVGMatrix"));
}

void
TJSSVG_SVGMatrix_scale(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_fxp in_fxp_0, TJSThread in_thrd)
{
	slim_bool bret;
	slim_double a1, b1, c1, d1, e1, f1;
	slim_double scale;
	slim_fxp_h a3, b3, c3, d3, e3, f3;
	TJSObject obj;
	TJSClass *classe;

	classe = TJSThread_JSClass(in_thrd);

	bret = TJSObject_MatrixDouble(in_thrd, in_js_obj, &a1, &b1, &c1, &d1, &e1, &f1);
	if (!bret) {
		SLIM_SVG_TRACE();
		TJSThread_ReturnSetUndefined(in_thrd);
		return;
	}

	scale = SLIM_FXP_DOUBLE(in_fxp_0);

	SLIM_FXP_H_SET_DOUBLE(a3, a1*scale);
	SLIM_FXP_H_SET_DOUBLE(b3, b1*scale);
	SLIM_FXP_H_SET_DOUBLE(c3, c1*scale);
	SLIM_FXP_H_SET_DOUBLE(d3, d1*scale);
	SLIM_FXP_H_SET_DOUBLE(e3, e1);
	SLIM_FXP_H_SET_DOUBLE(f3, f1);

	obj = TJSThread_SVGMatrixObjNew(in_thrd, self, a3, b3, c3, d3, e3, f3);
	if (!obj){
		SLIM_SVG_TRACE();
		TJSThread_ReturnSetUndefined(in_thrd);
		return;
	}

	TJSThread_ReturnSetObj(in_thrd, obj);
	TJSObject_GCUnlock(classe, obj);
	SLIM_JSCLASS_GENERIC_DUMP(classe, obj, SLIM_T("SVGMatrix"));
}

void
TJSSVG_SVGMatrix_translate(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_fxp in_fxp_0, slim_fxp in_fxp_1, TJSThread in_thrd)
{
	slim_bool bret;
	slim_double a1, b1, c1, d1, e1, f1;
	slim_double x, y;
	slim_fxp_h a3, b3, c3, d3, e3, f3;
	TJSObject obj;
	TJSClass *classe;

	classe = TJSThread_JSClass(in_thrd);

	bret = TJSObject_MatrixDouble(in_thrd, in_js_obj, &a1, &b1, &c1, &d1, &e1, &f1);
	if (!bret) {
		SLIM_SVG_TRACE();
		TJSThread_ReturnSetUndefined(in_thrd);
		return;
	}

	x = SLIM_FXP_DOUBLE(in_fxp_0);
	y = SLIM_FXP_DOUBLE(in_fxp_1);

	SLIM_FXP_H_SET_DOUBLE(a3, a1);
	SLIM_FXP_H_SET_DOUBLE(b3, b1);
	SLIM_FXP_H_SET_DOUBLE(c3, c1);
	SLIM_FXP_H_SET_DOUBLE(d3, d1);
	SLIM_FXP_H_SET_DOUBLE(e3, a1*x + c1*y + e1);
	SLIM_FXP_H_SET_DOUBLE(f3, b1*x + d1*y + f1);

	obj = TJSThread_SVGMatrixObjNew(in_thrd, self, a3, b3, c3, d3, e3, f3);
	if (!obj){
		SLIM_SVG_TRACE();
		TJSThread_ReturnSetUndefined(in_thrd);
		return;
	}

	TJSThread_ReturnSetObj(in_thrd, obj);
	TJSObject_GCUnlock(classe, obj);
	SLIM_JSCLASS_GENERIC_DUMP(classe, obj, SLIM_T("SVGMatrix"));
}

void
TJSSVG_SVGMatrix_inverse(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSThread in_thrd)
{
	slim_bool bret;
	slim_double a1, b1, c1, d1, e1, f1;
	slim_double determinant;
	slim_fxp_h a3, b3, c3, d3, e3, f3;
	TJSObject obj;
	TJSClass *classe;

	classe = TJSThread_JSClass(in_thrd);

	bret = TJSObject_MatrixDouble(in_thrd, in_js_obj, &a1, &b1, &c1, &d1, &e1, &f1);
	if (!bret) {
		SLIM_SVG_TRACE();
		TJSThread_ReturnSetUndefined(in_thrd);
		return;
	}

	determinant = a1*d1 + b1*c1;
	if (determinant == 0){
		/* inverse not exist */
		TJSThread_SVG_ThrowExceptionCS(in_thrd, 0, SLIM_T("SVG_MATRIX_NOT_INVERTABLE"));
		return;
	}

	/* inv(A) = adj(A) / determinant */
	SLIM_FXP_H_SET_DOUBLE(a3, d1 / determinant);
	SLIM_FXP_H_SET_DOUBLE(b3, (-1 * c1) / determinant);
	SLIM_FXP_H_SET_DOUBLE(c3, (-1 * b1) / determinant);
	SLIM_FXP_H_SET_DOUBLE(d3, a1 / determinant);
	SLIM_FXP_H_SET_DOUBLE(e3, 0);
	SLIM_FXP_H_SET_DOUBLE(f3, 0);
	/*SLIM_FXP_H_SET_DOUBLE(g3, (c1*f1 - d1*e1) / determinant);*/
	/*SLIM_FXP_H_SET_DOUBLE(h3, -1 * (a1*f1 - b1*e1) / determinant);*/
	/*SLIM_FXP_H_SET_DOUBLE(i3, (a1*f1 - b1*e1) / determinant);*/
	/* Ugh!: no property to set values for inv(A)
	   (a c e)
	   (b d f)
	   (g h i)
	*/
	
	obj = TJSThread_SVGMatrixObjNew(in_thrd, self, a3, b3, c3, d3, e3, f3);
	if (!obj){
		SLIM_SVG_TRACE();
		TJSThread_ReturnSetUndefined(in_thrd);
		return;
	}

	TJSThread_ReturnSetObj(in_thrd, obj);
	TJSObject_GCUnlock(classe, obj);
	SLIM_JSCLASS_GENERIC_DUMP(classe, obj, SLIM_T("SVGMatrix"));
}

void
TJSSVG_SVGMatrix_mMultiply(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSObject in_obj_0, TJSThread in_thrd)
{
	TJSSVG_SVGMatrix_multiply(self, in_js_obj, in_elem_pix, in_obj_0, in_thrd);
}

void
TJSSVG_SVGMatrix_mRotate(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_fxp in_fxp_0, TJSThread in_thrd)
{
	TJSSVG_SVGMatrix_rotate(self, in_js_obj, in_elem_pix, in_fxp_0, in_thrd);
}

void
TJSSVG_SVGMatrix_mScale(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_fxp in_fxp_0, TJSThread in_thrd)
{
	TJSSVG_SVGMatrix_scale(self, in_js_obj, in_elem_pix, in_fxp_0, in_thrd);
}

void
TJSSVG_SVGMatrix_mTranslate(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_fxp in_fxp_0, slim_fxp in_fxp_1, TJSThread in_thrd)
{
	TJSSVG_SVGMatrix_translate(self, in_js_obj, in_elem_pix, in_fxp_0, in_fxp_1, in_thrd);
}

void
TJSSVG_SVGLocatable_getScreenCTM(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSThread in_thrd)
{
	slim_int iret;
	TFXPTransform trfm;
	TJSObject obj;

	iret = TSVGBound_SVGLocatable_getScreenCTM(self->fBound, in_elem_pix, &trfm);
	if (SLIM_SVG_E_DOM_YIELD == iret) {
		TJSThread_WouldBlock(in_thrd);
		return;
	}

	if (SLIM_SVG_E_DOM_SUCCESS != iret) {
		TJSThread_ReturnSetUndefined(in_thrd);
		SLIM_SVG_TRACE();
		return;
	}

	obj = TJSThread_SVGMatrixObjNew(in_thrd, self, trfm.fValues[0], trfm.fValues[3], trfm.fValues[1], trfm.fValues[4], trfm.fValues[2], trfm.fValues[5]);
	if (!obj){
		SLIM_SVG_TRACE();
		TJSThread_ReturnSetUndefined(in_thrd);
		return;
	}

	TJSThread_ReturnSetObj(in_thrd, obj);
	TJSObject_GCUnlock(TJSThread_JSClass(in_thrd), obj);
	SLIM_SVGBIND_ELEM_DUMP(self, pix, obj);
	return;
}

void
TJSSVG_SVGSVGElement_setCurrentTime(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_fxp in_time, TJSThread in_thrd)
{
	slim_int err;

	err = TSVGBound_SVGSVGElement_setCurrentTime(self->fBound, in_elem_pix, in_time);
	SLIM_SVG_TRACE_IF(SLIM_SVG_E_DOM_SUCCESS != err);
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_SVGGlobal_fail(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, TJSThread in_thrd)
{
	slim_bool ok;

	ok = TJSThread_SVG_ThrowExceptionCS(in_thrd, 0, SLIM_T("fail"));
	SLIM_SVG_TRACE_IF(!ok);
}

void
TJSSVG_SVGGlobal_alert(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, TJSThread in_thrd)
{
	slim_int err;

	SLIM_ASSERT(slim_pix_nil == in_elem_pix);
	err = TSVGBound_SVGGlobal_alert(self->fBound, in_s_0, in_len_0);
	if (err == SLIM_SVG_E_DOM_YIELD) {
		TJSThread_WouldBlock(in_thrd);
		return ;
	}
	if (err != SLIM_SVG_E_DOM_SUCCESS){
		SLIM_SVG_TRACE();
	}
	TJSThread_ReturnSetUndefined(in_thrd);
}

/* templ */

void
TJSSVG_AsyncStatusCallback_operationComplete(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSObject in_obj_0, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_Connection_close(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_Connection_connect(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, slim_int in_int_1, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_Connection_send(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSObject in_obj_0, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_EventListenerInitializer2_createEventListener(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSObject in_obj_0, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_EventListenerInitializer2_initializeEventListeners(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSObject in_obj_0, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_EventListener_handleEvent(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSObject in_obj_0, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_Node_cloneNode(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_bool in_bool_0, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_SVGGlobal_binaryToString(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSObject in_obj_0, slim_char *in_s_1, slim_int in_len_1, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_SVGGlobal_createConnection(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_SVGGlobal_createTimer(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_int in_int_0, slim_int in_int_1, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_SVGGlobal_getURL(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, TJSObject in_obj_1, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_SVGGlobal_gotoLocation(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_SVGGlobal_parseXML(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, TJSObject in_obj_1, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_SVGGlobal_postURL(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, slim_char *in_s_1, slim_int in_len_1, TJSObject in_obj_2, slim_char *in_s_3, slim_int in_len_3, slim_char *in_s_4, slim_int in_len_4, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_SVGGlobal_stringToBinary(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, slim_char *in_s_1, slim_int in_len_1, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_SVGPath_close(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_SVGPath_curveTo(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_fxp in_fxp_0, slim_fxp in_fxp_1, slim_fxp in_fxp_2, slim_fxp in_fxp_3, slim_fxp in_fxp_4, slim_fxp in_fxp_5, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_SVGPath_getSegment(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_int in_int_0, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_SVGPath_getSegmentParam(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_int in_int_0, slim_int in_int_1, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_SVGPath_lineTo(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_fxp in_fxp_0, slim_fxp in_fxp_1, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_SVGPath_moveTo(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_fxp in_fxp_0, slim_fxp in_fxp_1, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_SVGPath_quadTo(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_fxp in_fxp_0, slim_fxp in_fxp_1, slim_fxp in_fxp_2, slim_fxp in_fxp_3, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_SVGSVGElement_createSVGPath(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_SVGTimedElement_pauseElement(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_SVGTimedElement_resumeElement(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_Timer_start(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_Timer_stop(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_TraitAccess_getPathTrait(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_TraitAccess_setPathTrait(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, TJSObject in_obj_1, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_ElementTimeControl_pauseElement(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_ElementTimeControl_resumeElement(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_Element_getAttributeNS(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, slim_char *in_s_1, slim_int in_len_1, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_Element_setAttributeNS(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, slim_char *in_s_1, slim_int in_len_1, slim_char *in_s_2, slim_int in_len_2, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_Element_getAttribute(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_Element_setAttribute(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, slim_char *in_s_1, slim_int in_len_1, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}


void
TJSSVG_EventTarget_addEventListenerNS(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, slim_char *in_s_1, slim_int in_len_1, TJSObject in_obj_2, slim_bool in_bool_3, TJSObject in_obj_4, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_EventTarget_removeEventListenerNS(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, slim_char *in_s_1, slim_int in_len_1, TJSObject in_obj_2, slim_bool in_bool_3, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}
void
TJSSVG_SVGSVGElement_getCurrentFocusedObject(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_SVGSVGElement_moveFocus(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_int in_int_0, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_SVGSVGElement_setFocus(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, TJSObject in_obj_0, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

void
TJSSVG_TraitAccess_getPathPresentationTrait(TSVGBind *self, TJSObject in_js_obj, slim_pix in_elem_pix, slim_char *in_s_0, slim_int in_len_0, TJSThread in_thrd)
{
	/* N/A */
	TJSThread_ReturnSetUndefined(in_thrd);
}

#else
typedef slim_opaque slim_this_is_just_a_trick_0;
#endif /* SLIM_CONFIG_SVG_USE_DOM */

#else
typedef slim_opaque slim_this_is_just_a_trick_1;
#endif /* SLIM_CONFIG_USE_SVG */

