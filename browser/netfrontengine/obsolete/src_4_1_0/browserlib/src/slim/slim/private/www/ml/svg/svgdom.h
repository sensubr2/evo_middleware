/*
	svgdom.h
	Copyright(c) 2004-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_SVG_DOM_H_PRIVATE
#define SLIM_WWW_SVG_DOM_H_PRIVATE

#include <slim/slim.h>
#include <slim/libwww.h>
#include <slim/private/www/ml/svg/svgbase.h>
#include <slim/private/www/ml/svg/svgdoc.h>
#include <slim/private/www/ml/svg/svglistn.h>
#include <slim/www/ml/svg/svgdom.h>
#include <slim/libjs.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG

/*
 * for backword compatibility 
 */
#define JS_SVGProgress(self, maxstay) JS_Progress((self), (maxstay), (-1))
#define TPageOutline_SVGWritePreTabContentString(self, s, len, cdata, oo, ol) TPageOutline_WritePreContentString((self), (s), (len), (oo), (ol))
#define TPageOutline_SVGWriteContentString(self, s, len, oo, ol) TPageOutline_WriteContentString((self), (s), (len), (oo), (ol))
#define SLIM_SVG_DOM_DECL_OBJECTCLS_ID_FIELD(val) (val),

#ifdef SLIM_CONFIG_SVG_USE_DOM
/* only for v33.
 * see jsobj.h and jsresolve.c and [mod 2004-1216-200000 sy] on sw
 * for more detail. we actually do not need this.
 */
enum { 
	SLIM_SVG_OBJCLASS_JS_ELEMENT = SLIM_OBJCLASS_JS_enums + 1,
	SLIM_SVG_OBJCLASS_JS_EVENT,
	SLIM_SVG_OBJCLASS_JS_enums
};
#endif /* SLIM_CONFIG_SVG_USE_DOM */

/* this is used even if we turn off SLIM_CONFIG_SVG_USE_DOM */
enum {
	SLIM_SVG_BOUND_MSG_BEGINELEMAT,
	SLIM_SVG_BOUND_MSG_ENDELEMAT,
	SLIM_SVG_BOUND_MSG_GETSCREENBBOX,
	SLIM_SVG_BOUND_MSG_GETBBOX,
	SLIM_SVG_BOUND_MSG_GETCURRENTTIME,
	SLIM_SVG_BOUND_MSG_GETSCREENCTM,
	SLIM_SVG_BOUND_MSG_UPDATELISTENER,
	SLIM_SVG_BOUND_MSG_REMOVECHILD,
	SLIM_SVG_BOUND_MSG_SETCURRENTTIME,
	SLIM_SVG_BOUND_MSG_APPENDCHILD,
	SLIM_SVG_BOUND_MSG_INSERTBEFORE,
	SLIM_SVG_BOUND_MSG_SETFOCUS,
	SLIM_SVG_BOUND_MSG_ANIMATIONSPAUSED,
	SLIM_SVG_BOUND_MSG_PAUSEANIMATIONS,
	SLIM_SVG_BOUND_MSG_UNPAUSEANIMATIONS,
	SLIM_SVG_BOUND_MSG_VIEWPORT,
	SLIM_SVG_BOUND_MSG_CURRENTSCALE,
	SLIM_SVG_BOUND_MSG_CURRENTROTATE,
	SLIM_SVG_BOUND_MSG_CURRENTTRANSLATE,
	SLIM_SVG_BOUND_MSG_SETCURRENTSCALE,
	SLIM_SVG_BOUND_MSG_SETCURRENTROTATE,
	SLIM_SVG_BOUND_MSG_RENDEREDELEMENT,
	SLIM_SVG_BOUND_MSG_SETTRAIT,
	SLIM_SVG_BOUND_MSG_SETTRAITTEXT,
	SLIM_SVG_BOUND_MSG_ALERT,
	SLIM_SVG_BOUND_MSGS
};

struct TSVGBoundMsg_ {
	TMessageItem fBase;
	slim_pix fItem;
	union {
		struct TSVGBoundBeginElemArg {
			slim_pix fItem;
			slim_int fOffset;
		} uBegin;
		struct TSVGBoundAppendChildArg {
			slim_pix fChild;
		} uAppend;
		struct TSVGBoundInsertBeforeArg {
			slim_pix fChild;
			slim_pix fRefChild;
		} uInsert;
		struct TSVGBoundSetCurrentTimeArg {
			slim_fxp fTime;
		} uSetCurrentTime;
		struct TSVGBoundSetCurrentScaleArg {
			slim_fxp fScale;
		} uSetCurrentScale;
		struct TSVGBoundSetCurrentRotateArg {
			slim_fxp fRotate;
		} uSetCurrentRotate;
		struct TSVGBoundRenderedElementArg {
			slim_int fX;
			slim_int fY;
		} uRenderedElement;
		struct TSVGBoundAlert{
			TString fMessage;
		} uAlert;
	} fArg;
};
typedef struct TSVGBoundMsg_ TSVGBoundMsg;

enum {
	SLIM_SVG_DOMEVENT_UNSUPPORTED,
	SLIM_SVG_DOMEVENT_DOMACTIVATE,
	SLIM_SVG_DOMEVENT_DOMFOCUSIN,
	SLIM_SVG_DOMEVENT_DOMFOCUSOUT,
	SLIM_SVG_DOMEVENT_BEGINEVENT,
	SLIM_SVG_DOMEVENT_ENDEVENT,
	SLIM_SVG_DOMEVENT_REPEAT,
	SLIM_SVG_DOMEVENT_SVGLOAD,
	SLIM_SVG_DOMEVENT_SVGSCROLL,
	SLIM_SVG_DOMEVENT_SVGRESIZE,
	SLIM_SVG_DOMEVENT_SVGZOOM,
	SLIM_SVG_DOMEVENT_KEYDOWN,
	SLIM_SVG_DOMEVENT_KEYUP,
	SLIM_SVG_DOMEVENT_types
};

#ifdef SLIM_CONFIG_SVG_USE_DOM

enum {
	SLIM_SVG_BOUND_REPLY_NORMAL,
	SLIM_SVG_BOUND_REPLY_WAIT,
	SLIM_SVG_BOUND_REPLY_REPLIED,
	SLIM_SVG_BOUND_REPLYs
};

struct TSVGBoundMsgResult_ {
	union {
		TFXPRect  uRect;
		TSVGBBoxRect uBbox;
		TFXPTuple uTuple; 
		slim_pix uPix;
		slim_fxp uFxp;
		slim_bool uBool;
		TFXPTransform uTransform;
	} fItem;
};

typedef struct TSVGBoundMsgResult_ TSVGBoundMsgResult;

typedef struct TSVGBound_  TSVGBound;

struct TSVGBound_ {
	TSVGDocument *fDocument;
	TSideEffectUpdate fUpdate;
	TSVGListenerBag *fListener;
	TMessageQueue fQueue;
	slim_bool fModified;

	slim_int fReplyState;
	slim_int fWaitMsg;
	TSVGBoundMsgResult fMsgResult;
};

slim_bool TSVGBound_Initialize(TSVGBound *self, TSVGDocument *in_doc, TSVGListenerBag *in_bag, TTree *in_allocator);
void TSVGBound_Finalize(TSVGBound *self);
TSideEffectUpdate* TSVGBound_SideEffectUpdate(TSVGBound *self);

/* for Bind */
typedef void (*TSVGListenerItem_DOMFinalizeProc)(TSVGListenerItem *self, slim_opaque in_user_arg);

slim_int TSVGBound_Document_getElementByIdSS(TSVGBound *self, slim_char *in_s, slim_int in_len, slim_pix *out_pix);
slim_int TSVGBound_EventTarget_addEventListener(TSVGBound *self, slim_pix in_elem_pix, slim_int in_lang, slim_char *in_event_name, slim_int in_event_name_len, slim_int in_obj_type, slim_opaque in_obj, slim_pix *out_pix);
slim_int TSVGBound_EventTarget_removeEventListener(TSVGBound *self, slim_pix in_elem_pix, slim_int in_lang, slim_char *in_event_name, slim_int in_event_name_len, slim_int in_obj_type, slim_opaque in_obj, TSVGListenerItem_DOMFinalizeProc in_proc, slim_opaque in_user_arg);
slim_int TSVGBound_Document_documentElement(TSVGBound *self, slim_pix *out_pix);
slim_int TSVGBound_Document_createElementNSSS(TSVGBound *self, slim_char *in_s_0, slim_int in_len_0, slim_char *in_s_1, slim_int in_len_1, slim_pix *out_pix);
slim_int TSVGBound_ElementTimeControl_beginElementAt(TSVGBound *self, slim_pix in_elem_pix, slim_fxp in_offset);
slim_int TSVGBound_ElementTimeControl_beginElement(TSVGBound *self, slim_pix in_elem_pix);
slim_int TSVGBound_ElementTimeControl_endElementAt(TSVGBound *self, slim_pix in_elem_pix, slim_fxp in_offset);
slim_int TSVGBound_ElementTimeControl_endElement(TSVGBound *self, slim_pix in_elem_pix);
slim_int TSVGBound_TraitAccess_getFloatTrait(TSVGBound *self, slim_pix in_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_fxp *out_fxp);
slim_int TSVGBound_TraitAccess_setFloatTrait(TSVGBound *self, slim_pix in_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_fxp in_val);
slim_int TSVGBound_TraitAccess_getRGBColorTrait(TSVGBound *self, slim_pix in_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_int *out_r, slim_int *out_g, slim_int *out_b);
slim_int TSVGBound_TraitAccess_getRectTrait(TSVGBound *self, slim_pix in_bpix, slim_char *in_attr_name, slim_int in_attr_len, slim_fxp *out_x, slim_fxp *out_y, slim_fxp *out_w, slim_fxp *out_h);
slim_int TSVGBound_TraitAccess_getMatrixTrait(TSVGBound *self, slim_pix in_bpix, slim_char *in_attr_name, slim_int in_attr_len, slim_fxp_h *out_a, slim_fxp_h *out_b, slim_fxp_h *out_c, slim_fxp_h *out_d, slim_fxp_h *out_e, slim_fxp_h *out_f);
slim_int TSVGBound_TraitAccess_getPathTrait(TSVGBound *self, slim_pix in_bpix, slim_char *in_attr_name, slim_int in_attr_len, TSVGPath *out_path);
slim_int TSVGBound_TraitAccess_getTrait(TSVGBound *self, slim_pix in_pix, slim_char *in_attr_name, slim_int in_attr_len, TString *out_str);
slim_int TSVGBound_TraitAccess_setTrait(TSVGBound *self, slim_pix in_bpix, slim_char *in_name, slim_int in_name_len, slim_char *in_val, slim_int in_val_len);
slim_int TSVGBound_TraitAccess_getTraitNS(TSVGBound *self, slim_pix in_pix, slim_char *in_namespae, slim_int in_namespace_len, slim_char *in_name, slim_int in_name_len, TString *out_str);
slim_int TSVGBound_TraitAccess_setTraitNS(TSVGBound *self, slim_pix in_pix, slim_char *in_namespace, slim_int in_namespace_len, slim_char *in_name, slim_int in_name_len, slim_char *in_val, slim_int in_val_len);
slim_int TSVGBound_TraitAccess_setRGBColorTrait(TSVGBound *self, slim_pix in_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_int in_r, slim_int in_g, slim_int in_b);
slim_int TSVGBound_TraitAccess_setRectTrait(TSVGBound *self, slim_pix in_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_fxp in_x, slim_fxp in_y, slim_fxp in_w, slim_fxp in_h);
slim_int TSVGBound_TraitAccess_setMatrixTrait(TSVGBound *self, slim_pix in_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_fxp_h in_a, slim_fxp_h in_b, slim_fxp_h in_c, slim_fxp_h in_d, slim_fxp_h in_e, slim_fxp_h in_f);
slim_int TSVGBound_TraitAccess_setPathTrait(TSVGBound *self, slim_pix in_bpix, slim_char *in_attr_name, slim_int in_attr_len, TSVGPath *in_path);
slim_pix TSVGBound_ElementTraversal_firstElementChild(TSVGBound *self, slim_pix in_bpix);
slim_pix TSVGBound_ElementTraversal_lastElementChild(TSVGBound *self, slim_pix in_bpix);
slim_pix TSVGBound_ElementTraversal_nextElementSibling(TSVGBound *self, slim_pix in_bpix);
slim_pix TSVGBound_ElementTraversal_previousElementSibling(TSVGBound *self, slim_pix in_bpix);
slim_int TSVGBound_SVGLocatable_getBBox(TSVGBound *self, slim_pix in_bpix, slim_fxp *out_x, slim_fxp *out_y, slim_fxp *out_width, slim_fxp *out_height);
slim_int TSVGBound_SVGLocatable_getScreenBBox(TSVGBound *self, slim_pix in_bpix, slim_fxp *out_x, slim_fxp *out_y, slim_fxp *out_width, slim_fxp *out_height);
slim_int TSVGBound_SVGSVGElement_getCurrentTime(TSVGBound* self, slim_pix in_bpix, slim_fxp *out_time);
slim_int TSVGBound_SVGSVGElement_setCurrentTime(TSVGBound* self, slim_pix in_bpix, slim_fxp in_time);
slim_int TSVGBound_SVGLocatable_getScreenCTM(TSVGBound* self, slim_pix in_bpix, TFXPTransform* out_trfm);
slim_int TSVGBound_RenderedElement(TSVGBound* self, slim_int in_x, slim_int in_y, slim_pix *out_bpix);
slim_int TSVGBound_Node_removeChild(TSVGBound *self, slim_pix in_bpix, slim_pix in_child, slim_pix *out_pix);
slim_int TSVGBound_SVGElement_id(TSVGBound *self, slim_pix in_pix, TString *out_str);
slim_int TSVGBound_TraitAccess_setId(TSVGBound *self, slim_pix in_bpix, slim_char *in_val, slim_int in_val_len);
slim_int TSVGBound_SVGElement_localName(TSVGBound *self, slim_pix in_pix, TString *out_str);
slim_int TSVGBound_SVGElement_namespaceURI(TSVGBound *self, slim_pix in_pix, TString *out_str);
slim_int TSVGBound_SVGSVGElement_currentScale(TSVGBound *self, slim_pix in_elem_pix, slim_fxp* out_fxp);
slim_int TSVGBound_SVGSVGElement_setCurrentScale(TSVGBound *self, slim_pix in_elem_pix, slim_fxp in_fxp);
slim_int TSVGBound_SVGSVGElement_currentRotate(TSVGBound *self, slim_pix in_elem_pix, slim_fxp* out_fxp);
slim_int TSVGBound_SVGSVGElement_setCurrentRotate(TSVGBound *self, slim_pix in_elem_pix, slim_fxp in_fxp);
slim_int TSVGBound_SVGSVGElement_currentTranslate(TSVGBound *self, slim_pix in_elem_pix, TFXPTuple* out_tuple);
slim_int TSVGBound_TraitAccess_getPresentationTrait(TSVGBound *self, slim_pix in_pix, slim_char *in_attr_name, slim_int in_attr_len, TString *out_str);
slim_int TSVGBound_TraitAccess_getFloatPresentationTrait(TSVGBound *self, slim_pix in_pix, slim_char *in_attr_name, slim_int in_attr_len, slim_fxp *out_fxp);
slim_int TSVGBound_TraitAccess_getRectPresentationTrait(TSVGBound *self, slim_pix in_bpix, slim_char *in_attr_name, slim_int in_attr_len, slim_fxp *out_x, slim_fxp *out_y, slim_fxp *out_w, slim_fxp *out_h);
slim_int TSVGBound_TraitAccess_getMatrixPresentationTrait(TSVGBound *self, slim_pix in_bpix, slim_char *in_attr_name, slim_int in_attr_len, slim_fxp_h *out_a, slim_fxp_h *out_b, slim_fxp_h *out_c, slim_fxp_h *out_d, slim_fxp_h *out_e, slim_fxp_h *out_f);
slim_int TSVGBound_TraitAccess_getPresentationTraitNS(TSVGBound *self, slim_pix in_pix, slim_char *in_namespace, slim_int in_namespace_len, slim_char *in_name, slim_int in_name_len, TString *out_str);
#define TSVGBound_Document(self) ((self)->fDocument)
#define TSVGBound_Outline(self) (&TSVGBound_Document(self)->fPageOutline)
#define TSVGBound_SEClass(self) TSVGDocument_SEClass(TSVGBound_Document(self))
#define TSVGBound_LockBox(self, pix) (TPageOutline_LockItem(TSVGBound_Outline(self), (pix)))
#define TSVGBound_UnlockBox(self, pix) (TPageOutline_UnlockItem(TSVGBound_Outline(self), (pix)))
#define TSVGBound_ParentBox(self, pix) (TPageOutline_ParentItem(TSVGBound_Outline(self), (pix)))
#define TSVGBound_ParentNode(self, pix) (TSVGBound_ParentBox((self), (pix)))
slim_bool TSVGBound_StartAppend(TSVGBound *self, slim_pix in_bpix, slim_pix in_child);
slim_int TSVGBound_StartInsertBefore(TSVGBound *self, slim_pix in_bpix, slim_pix in_child, slim_pix in_ref_child);
slim_bool TSVGBound_IsChained(TSVGBound *self, slim_pix in_bpix);
slim_bool TSVGBound_IsAncestorOrSelf(TSVGBound *self, slim_pix in_bpix, slim_pix in_may_parent);
slim_bool TSVGBound_IsChild(TSVGBound *self, slim_pix in_bpix, slim_pix in_child);

void TSVGBound_SetMsgResultRect(TSVGBound *self, TFXPRect *in_rect);
void TSVGBound_SetMsgResultBBox(TSVGBound *self, TSVGBBoxRect *in_bbox);
void TSVGBound_SetMsgResultPix(TSVGBound *self, slim_pix in_pix);
void TSVGBound_SetMsgResultFxp(TSVGBound *self, slim_fxp in_fxp);
void TSVGBound_SetMsgResultBool(TSVGBound *self, slim_bool in_bool);
void TSVGBound_SetMsgResultTuple(TSVGBound *self, TFXPTuple* in_tuple);
void TSVGBound_SetMsgResultTransform(TSVGBound *self, TFXPTransform* in_trfm);

/* for test */
#define TSVGBound_MessageQueue(self) (&(self)->fQueue)


/* for js */

struct TSVGBindTree_ {
	TTree fBindTree;
};

typedef struct TSVGBindTree_ TSVGBindTree;
typedef TTreeVisit TSVGBindTreeVisit;

typedef struct TSVGBind_ TSVGBind;
struct TSVGBind_ {
	TSVGBound *fBound;
	TMessageQueue *fQueue; /* for outer */
	TMessageQueue fEventQueue; /* internal use */

	TSVGBindTree fTree;
	slim_int fState;

	/* thread */
	slim_pix fThreadRoot;

	TJSClass *fJSClass;
	TJSContext fJSContext;
	TJSObject fDocumentObj;

	slim_int fJSLastSleep;
};

slim_bool TSVGBind_Initialize(TSVGBind *self, TSVGBound *in_bound, TMessageQueue *in_queue, TJSContext in_jsctx);
void TSVGBind_Finalize(TSVGBind *self);
slim_int TSVGBind_Progress(TSVGBind *self, TStayCookie *in_stay);
slim_pix TSVGBind_EventThreadNew(TSVGBind *self, slim_pix in_start_outline, slim_int in_event_type, TSVGUIEvent *in_evt);
slim_bool TSVGBind_EventThreadRegister(TSVGBind *self, slim_pix in_start_outline, slim_int in_event_type, TSVGUIEvent *in_evt);

#define TSVGBind_IssuedSideEffect(self) (0 != TSideEffectUpdate_Length(TSVGBound_SideEffectUpdate((self)->fBound)))
#define TSVGBind_ClearSEUpdate(self) (TSideEffectUpdate_MakeEmpty(TSVGBound_SideEffectUpdate((self)->fBound)))
#define TSVGBind_Document(self) ((self)->fBound->fDocument)
#define TSVGBind_SideEffectUpdate(self) (TSVGBound_SideEffectUpdate((self)->fBound))
#define TSVGBind_FocusListenerBag(self) ((self)->fBound->fListener)

slim_bool JSContext_SVG_New(TJSContext self, TSVGBind *in_bind);
void JSContext_SVG_Delete(TJSContext self);

/* for test use only */
TJSObject TSVGBind_RegisterDocumentObject(TSVGBind *self, TJSContext in_ctx);
void TSVGBind_RemoveBox(TSVGBind *self, slim_pix in_bpix);


enum {
	SLIM_SVG_DOM_LISTENER_JS,
	SLIM_SVG_DOM_LISTENERS
};

enum {
	SLIM_SVG_DOM_JS_OFFLEN,
	SLIM_SVG_DOM_JS_OBJECT,
	SLIM_SVG_DOM_JS_types,
};

/* matrix */
struct TSVGMatrix_ {
	TFXPTransform fMatrix;
};

#define TSVGMatrix_SetMatrix(self, in_0, in_1, in_2, in_3, in_4, in_5) (TFXPTransform_SetMatrix(&((self)->fMatrix), (in_0), (in_2), (in_4), (in_1), (in_3), (in_5)))
#define TSVGMatrix_SetMatrixFXPH(self, in_0, in_1, in_2, in_3, in_4, in_5) (TFXPTransform_SetMatrixFXPH(&((self)->fMatrix), (in_0), (in_2), (in_4), (in_1), (in_3), (in_5)))
#define TSVGMatrix_Get(self, i, j, x) (TFXPTransform_Get(&((self)->fMatrix), (j), (i), (x)))
#define TSVGMatrix_GetFXP(self, i, j, x) (TFXPTransform_GetFXP(&((self)->fMatrix), (j), (i), (x)))
#define TSVGMatrix_SetRotate(self, x) (TFXPTransform_SetRotate(&((self)->fMatrix), (x)))
#define TSVGMatrix_SetAccumulate(self, in_t0, in_t1) TFXPTransform_SetAccumulate(&((self)->fMatrix), &((in_t0)->fMatrix), &((in_t1)->fMatrix))
#define TSVGMatrix_SetScale(self, x) TFXPTransform_SetScale(&((self)->fMatrix), (x), (x))
#define TSVGMatrix_SetTranslate(self, x, y) TFXPTransform_SetTranslate(&((self)->fMatrix), (x), (y))

/* path */
struct TSVGPath_ {
	TFXPCodeClass *fClass;
	TFXPCode fCode;
};

#define TSVGPath_NumberOfSegments(self) TFXPCode_Items(&((self)->fCode))
#define TSVGPath_NumberOfSegmentParams(self) FXPCode_ParamLen(((self)->fClass), (&(self)->fCode))
slim_int TSVGPath_GetSegment(TSVGPath *self, slim_int in_cmd_idx, slim_int *out_cmd);
slim_int TSVGPath_GetSegmentParam(TSVGPath *self, slim_int in_cmd_idx, slim_int in_param_idx, slim_fxp *out_param);
slim_int TSVGPath_SeekSegmentParam(TSVGPath *self, slim_int in_idx, slim_fxp *out_param);
#define TSVGPath_Free(self) FXPCode_Free(((self)->fClass), (&(self)->fCode))
#define TSVGPath_ReuseFreeList(self) FXPCode_ReuseFreeList(((self)->fClass), (&(self)->fCode))
void TSVGBound_InitSVGPath(TSVGBound *self, TSVGPath *out_path);

/* for slim_svg_domgen.c */
slim_bool TJSRegArray_SVG_ToFxp(TJSThread in_thrd, TJSRegArray *in_reg, slim_int in_num, slim_fxp *out_arg, slim_int *inout_flag);
slim_bool TJSRegArray_SVG_ToInt(TJSThread in_thrd, TJSRegArray *in_reg, slim_int in_num, slim_int *out_int, slim_int *inout_flag);
TSVGBind* TJSObject_SVG_SVGBind(TJSClass *in_class, TJSObject self);
slim_pix TJSObject_SVG_ElemPix(TJSClass *in_class, TJSObject self);

#define SLIM_SVG_DOMGEN_FLAG_ERR_TOSTRING	0x00000001
#define SLIM_SVG_DOMGEN_FLAG_ERR_TONUM		0x00000002

/* DOM interface */
struct TSVGDOM_ {
	TSVGBound *fBound;
};

/* script */
struct TSVGScript_ {
	TSVGBound fBound;
	slim_bool fBegin;

	/* js depend */
	TI18NConverterClass fConverterClass;
	TJSClass fJSClass;
	TJSContext fJSContext;
	TSVGBind fBind;
	TJSThread fScriptThread;

	TLinearArray fOffLens;
	slim_int fCurIdx; /* index for fOffLens */


	TMessageQueue *fQueue;
	
};
typedef struct TSVGScript_ TSVGScript;

#define      SVGScript_Entity(handle) ((TSVGScript*)(handle))
#define      SVGScript_Handle(entity) ((slim_svg_script)(entity))

TSVGScript*  SVGScript_New(TSVGDocument *in_doc, TMessageQueue *in_queue, TSVGListenerBag *in_bag, slim_int in_lang_set, slim_int in_charset, TTree *in_allocator);
void        TSVGScript_Delete(TSVGScript *self);
void        TSVGScript_Begin(TSVGScript *self);
slim_int    TSVGScript_Progress(TSVGScript *self, TStayCookie *in_stay);
slim_bool   TSVGScript_AddScript(TSVGScript *self, slim_int in_off, slim_int in_len);

slim_bool TSVGScript_IssuedSideEffect(TSVGScript *self);
TSideEffectUpdate* TSVGScript_SideEffectUpdate(TSVGScript *self);
TSVGDocument* TSVGScript_Document(TSVGScript *self);
slim_int TSVGScript_AddListenerScript(TSVGScript *self,  slim_pix in_outline, slim_char *in_event_name, slim_int in_event_name_len, slim_int in_off, slim_int in_len);
slim_int TSVGScript_PostUIEvent(TSVGScript *self, slim_pix in_target_pix, TSVGUIEvent *in_evt);
slim_int TSVGScript_PostDOMEvent(TSVGScript *self, slim_pix in_target_pix, slim_int in_type, TSVGUIEvent *in_evt);
slim_int TSVGScript_PostDOMEventToSelf(TSVGScript *self, slim_int in_type);
TMessageQueue* TSVGScript_MsgQueue(TSVGScript *self);
slim_bool TSVGScript_IsRunning(TSVGScript *self);
void TSVGScript_SetMsgResultRect(TSVGScript *self, TFXPRect *in_rect);
void TSVGScript_SetMsgResultBBox(TSVGScript *self, TSVGBBoxRect *in_bbox);
void TSVGScript_SetMsgResultPix(TSVGScript *self, slim_pix in_bpix);
void TSVGScript_SetMsgResultFxp(TSVGScript *self, slim_fxp in_fxp);
void TSVGScript_SetMsgResultBool(TSVGScript *self, slim_bool in_bool);
void TSVGScript_SetMsgResultUndefined(TSVGScript *self);
void TSVGScript_SetMsgResultTransform(TSVGScript *self, TFXPTransform* in_trfm);
void TSVGScript_SetMsgResultTuple(TSVGScript *self, TFXPTuple* in_tuple);

#else /* SLIM_CONFIG_SVG_USE_DOM */

struct TSVGScript_ {
	slim_int fDummy;
};
typedef struct TSVGScript_ TSVGScript;

#define SVGScript_Entity(handle) ((TSVGScript*)(handle))
#define SVGScript_Handle(entity) ((slim_svg_script)(entity))
#define SVGScript_New(doc, queue, bag, lang, charset, alloc) ((TSVGScript*) 1)
#define TSVGScript_Delete(self) ((void*)0)
#define TSVGScript_Begin(self) ((void*)0)
#define TSVGScript_Progress(self, stay) SLIM_E_OK
#define TSVGScript_AddScript(self, off, len) slim_true
#define TSVGScript_IssuedSideEffect(self) slim_false
#define TSVGScript_SideEffectUpdate(self) slim_nil
#define TSVGScript_Document(self) slim_nil
#define TSVGBind_AddListenerScript(self,  in_outline, in_event_name, in_event_name_len, in_off, in_len) ((slim_pix)1)
#define TSVGScript_PostUIEvent(self, in_target_pix, in_evt) (SLIM_E_NOTFOUND)
#define TSVGScript_MsgQueue(self) ((void*) 0)
#define TSVGScript_IsRunning(self) (slim_false)
#define TSVGScript_PostDOMEvent(self, target_pix, in_type, in_evt) (SLIM_E_OK)
#define TSVGScript_PostDOMEventToSelf(self, in_type) (SLIM_E_OK)
#define TSVGScript_AddListenerScript(self,  outline, evt_name, evt_name_len, off, len) (SLIM_E_OK)
#define TSVGScript_SetMsgResultRect(self, in_rect) ((void)0)
#define TSVGScript_SetMsgResultBBox(self, in_bbox) ((void)0)
#define TSVGScript_SetMsgResultPix(self, in_bpix) ((void)0)
#define TSVGScript_SetMsgResultFxp(self, in_fxp) ((void)0)
#define TSVGScript_SetMsgResultBool(self, in_bool) ((void)0)
#define TSVGScript_SetMsgResultUndefined(self) ((void)0)
#define TSVGScript_SetMsgResultTransform(self, in_trfm) ((void)0)
#define TSVGScript_SetMsgResultTuple(self, in_tuple) ((void)0)
#endif

#endif /* SLIM_CONFIG_USE_SVG */

SLIM_END_C_LINKAGE

#endif

