/*
	svgimake.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_SVG_IMAGE_MAKER_H_PRIVATE
#define SLIM_WWW_SVG_IMAGE_MAKER_H_PRIVATE


#include <slim/libinet.h>
#include <slim/libcodec.h>
#include <slim/libeagle.h>
#include <slim/libwww.h> /* just for TPageOutline */
#include <slim/www/ml/svg/svg.h>
#include <slim/www/ml/svg/svgplyr.h>
#include <slim/private/www/ml/svg/svgbase.h>
#include <slim/private/www/ml/svg/svgdoc.h>
#include <slim/private/www/ml/svg/svgdisp.h>
#include <slim/private/www/ml/svg/svglistn.h>
#include <slim/private/www/ml/svg/svgdom.h>


SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG

/*
 * API 
 */
typedef struct TSVGImageMaker_      TSVGImageMaker;
typedef struct TSVGImageMakerClass_ TSVGImageMakerClass;

/* contruct/destruct */
slim_bool SVGImageMaker_Initialize(TSVGImageMakerClass* in_cls);
void      SVGImageMaker_Finalize(TSVGImageMakerClass* self);
void      SVGImageMaker_SetPref(TSVGImageMakerClass* self, TSVGPrefSet* in_pref);
#define   SVGImageMaker_SetPixelMapClasses(cls, pmcls) SVGDisplay_SetPixelMapClasses(&((cls)->fDisplayClass), pmcls)
#define   SVGImageMaker_SetTextDraw(cls, draw) SVGDisplay_SetTextDraw(&((cls)->fDisplayClass), (draw))
slim_bool TSVGImageMaker_Initialize(TSVGImageMakerClass* in_cls, TSVGImageMaker* self, TMessageQueue* in_que, TTree* in_allocator);
void      TSVGImageMaker_Finalize(TSVGImageMaker* self);
#define   TSVGImageMaker_SetTextDC(self, dc) TSVGDisplay_SetTextDC(&((self)->fDisplay), (dc))

/* API with state change */
slim_int  TSVGImageMaker_Progress(TSVGImageMaker* self);
void      TSVGImageMaker_SetCurrentTick(TSVGImageMaker* self, slim_int in_curr);
slim_int  TSVGImageMaker_GetCurrentTick(TSVGImageMaker* self);
void      TSVGImageMaker_SetAnimationsPaused(TSVGImageMaker* self, slim_bool in_paused);
slim_int  TSVGImageMaker_GetCurrentDocTime(TSVGImageMaker* self, TSVGDocument* in_doc);
void	  TSVGImageMaker_NotifyAlertDone(TSVGImageMaker *self);

slim_int  TSVGImageMaker_Validate(TSVGImageMaker *self);
slim_int  TSVGImageMaker_Render(TSVGImageMaker* self, TWWWPixelMap* in_screen, TRect* in_clip, TRect* out_dirty);
void      TSVGImageMaker_AbortDisplay(TSVGImageMaker *self);

/* state query */
slim_int  TSVGImageMaker_SleepTime(TSVGImageMaker* self);
slim_bool TSVGImageMaker_IsInLockedState(TSVGImageMaker* self);
#define   TSVGImageMaker_IsInSafeState(self) (!TSVGImageMaker_IsInLockedState(self))
slim_bool TSVGImageMaker_IsProgressRequired(TSVGImageMaker* self);
slim_bool TSVGImageMaker_ShouldAnimationExpired(TSVGImageMaker* self);
slim_bool TSVGImageMaker_IsTimeProcessing(TSVGImageMaker *self);

/* resource registration */
slim_bool TSVGImageMaker_AppendRootDocument(TSVGImageMaker* self, TSVGDocument* in_doc);
slim_int  TSVGImageMaker_AppendDocument(TSVGImageMaker* self, TRequestURLContext in_req, TSVGDocument* in_doc);
slim_int  TSVGImageMaker_AppendImage(TSVGImageMaker* self, TRequestURLContext in_req, TSVGImage* in_image);
slim_int  TSVGImageMaker_SetRequestInvalid(TSVGImageMaker* self, TRequestURLContext in_req_context);
void      TSVGImageMaker_NotifyRespondRequest(TSVGImageMaker *self);

/* inval-area */
void      TSVGImageMaker_MarkAreaInvalid(TSVGImageMaker* self, TRect* in_rect);
void      TSVGImageMaker_MarkWholeAreaInvalid(TSVGImageMaker* self);
#define   TSVGImageMaker_InvalArea(self) (&((self)->fInvalArea))
#define   TSVGImageMaker_HasInvalArea(self) (!TRect_IsEmpty(&((self)->fInvalArea)))

/* document/window information */
slim_int  TSVGImageMaker_SetWindowSize(TSVGImageMaker* self, slim_int in_width, slim_int in_height, slim_bool in_specified);
void      TSVGImageMaker_ContentBound(TSVGImageMaker *self, TRect *out_rect);
void      TSVGImageMaker_ApplyWindowSize(TSVGImageMaker* self, TSVGDocument* in_root_doc);
/* user operation */
slim_int  TSVGImageMaker_Scroll(TSVGImageMaker* self, slim_int in_dx, slim_int in_dy);
void      TSVGImageMaker_Rotate(TSVGImageMaker* self, slim_int in_deg, slim_int in_x, slim_int in_y);
slim_int  TSVGImageMaker_Scale(TSVGImageMaker* self, slim_int in_scale, slim_int in_x, slim_int in_y);
void      TSVGImageMaker_SetUserTransform(TSVGImageMaker* self, TFXPTransform* in_tm);
void      TSVGImageMaker_ResetView(TSVGImageMaker* self);
void      TSVGImageMaker_ViewportTransform(TSVGImageMaker* self, TFXPTransform* out_tm);

/* anchor */
slim_int TSVGImageMaker_SetAListener(TSVGImageMaker *self, TSVGDocument* in_doc, slim_pix in_box, slim_pix in_disp);
#define TSVGImageMaker_CurrentFocus(self) TSVGDisplay_CurrentFocus(&(self)->fDisplay)
void TSVGImageMaker_SetCurrentFocus(TSVGImageMaker *self, slim_pix in_focus);
#define TSVGImageMaker_FirstFocus(self) TSVGDisplay_FirstFocus(&(self)->fDisplay)
slim_pix TSVGImageMaker_FindFocusTargetByID(TSVGImageMaker *self, TSVGDocument *in_doc, slim_char *in_id, slim_int in_len);
slim_pix TSVGImageMaker_FindNextFocus(TSVGImageMaker *self, slim_pix in_focus);
slim_pix TSVGImageMaker_FindPrevFocus(TSVGImageMaker *self, slim_pix in_focus);
slim_pix TSVGImageMaker_Find8DirFocus(TSVGImageMaker *self, slim_pix in_focus, slim_int in_attr_id);
void TSVGImageMaker_FocusBound(TSVGImageMaker *self, slim_pix in_focus, TRect *out_rect);
slim_int TSVGImageMaker_ActivateFocus(TSVGImageMaker *self, slim_pix in_focus);
#define TSVGImageMaker_ListenerBag(self) ((self)->fAllocator)

/* animation related API */
slim_int TSVGImageMaker_SetURLFragment(TSVGImageMaker *self, TSVGDocument* in_doc, slim_char *in_s, slim_int in_len);
slim_int TSVGImageMaker_BeginElementById(TSVGImageMaker* self, TSVGDocument* in_doc, slim_char* in_s, slim_int in_len, slim_int in_time);
slim_int TSVGImageMaker_EndElementById(TSVGImageMaker* self, TSVGDocument* in_doc, slim_char* in_s, slim_int in_len, slim_int in_time);
slim_int TSVGImageMaker_BeginElement(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_box_pix, slim_int in_time);
slim_int TSVGImageMaker_EndElement(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_box_pix, slim_int in_time);

/* event */
slim_int  TSVGImageMaker_PostUIEvent(TSVGImageMaker *self, TSVGUIEvent *in_evt);
slim_pix TSVGImageMaker_FindEventTarget(TSVGImageMaker *self, slim_pix in_disp_pix);
slim_int TSVGImageMaker_NotifyAccessKey(TSVGImageMaker* self, slim_char in_char);

/*
 *
 * implementation
 *
 */
enum {
	SLIM_DOCTRAVITEM_TYPE_TRANSLATE,
	SLIM_DOCTRAVITEM_TYPE_REGISTER,
	SLIM_DOCTRAVITEM_TYPES
};

struct TDocTravItem_ {
	slim_int      fType;
	TSVGDocument* fDocument;
	slim_pix      fRoot;    /* outline traverse root */
	slim_bool     fError;

	/* traversing state */
	slim_int  fInvisibleDepth;
	slim_pix  fDispParent;
	slim_pix  fDispCurrent;
	TSVGBox*  fBox;
	TPageOutlineTraverse fTrav;

	/* registerig state */
	slim_int  fNumAnimate;
};
typedef struct TDocTravItem_ TDocTravItem;


void TDocTravItem_Set(TDocTravItem* self, slim_int in_type, TSVGDocument* in_doc, slim_pix in_docroot, slim_pix in_dispparent);
#define  TDocTravItem_WholeVisited(self) TPageOutlineTraverse_Visited(&((self)->fTrav), (self)->fRoot, SLIM_UP)

struct TDocTravList_ {
	TTree*   fAllocator;
	slim_pix fList;
};
typedef struct TDocTravList_ TDocTravList;

slim_bool TDocTravList_Initialize(TDocTravList* self, TTree* in_allocator);
void      TDocTravList_Finalize(TDocTravList* self);
slim_pix  TDocTravList_NewItem(TDocTravList* self, slim_int in_type, TSVGDocument* in_doc, slim_pix in_box, slim_pix in_disp);
#define   TDocTravList_NewTranslateItem(self, doc, box, disp) TDocTravList_NewItem((self), SLIM_DOCTRAVITEM_TYPE_TRANSLATE, (doc), (box), (disp))
#define   TDocTravList_NewRegisterItem(self, doc, box) TDocTravList_NewItem((self), SLIM_DOCTRAVITEM_TYPE_REGISTER, (doc), (box), slim_nil)


void      TDocTravList_Remove(TDocTravList* self, slim_pix in_item);
void      TDocTravList_Defer(TDocTravList* self, slim_pix in_item);
slim_pix  TDocTravList_SameDocItem(TDocTravList *self, TSVGDocument *in_doc, slim_int in_type);
#define   TDocTravList_Length(self) TTree_ListLength((self)->fAllocator, (self)->fList)
#define   TDocTravList_FirstChild(self) TTree_FirstChild((self)->fAllocator, (self)->fList)
#define   TDocTravList_Next(self, pix) TTree_Next((self)->fAllocator, (pix))
#define   TDocTravList_LockItem(self, item) TTree_LockItem((self)->fAllocator, item)
#define   TDocTravList_LocateItem(self, item) TTree_LocateItem((self)->fAllocator, item)
#define   TDocTravList_UnlockItem(self, item) TTree_UnlockItem((self)->fAllocator, item)
#define   TDocTravList_UnlocateItem(self, item) TTree_UnlocateItem((self)->fAllocator, item)
#define   TDocTravList_ChainItemLast(self, item) TTree_ChainChildLast((self)->fAllocator, (self)->fList, (item))
#define   TDocTravList_ChainItemFirst(self, item) TTree_ChainChildFirst((self)->fAllocator, (self)->fList, (item))

/* TDocTravContext */
struct TDocTravContext_ {
	TDocTravItem *fTravItem;
	TSVGIgnoreCount fIgnoreCount;
};
typedef struct TDocTravContext_ TDocTravContext;

#define SLIM_SVG_TICK_LE(a, b) (0 <= (b)-(a))
#define SLIM_SVG_TICK_LT(a, b) (0 <  (b)-(a))
#define SLIM_SVG_TICK_MIN(a, b) (SLIM_SVG_TICK_LE((a),(b))?(a):(b))

/* TDocAnimItem */
struct TDocAnimItem_ {
	TSVGDocument* fDocument;
	slim_bool     fActive;
	slim_bool     fVisited;
	slim_int      fNextExpire;
};
typedef struct TDocAnimItem_ TDocAnimItem;

struct TDocAnimList_ {
	TTree*   fAllocator;
	slim_pix fList;
};
typedef struct TDocAnimList_ TDocAnimList;

slim_bool TDocAnimList_Initialize(TDocAnimList* self, TTree* in_alloc);
void      TDocAnimList_Finalize(TDocAnimList* self);
slim_pix  TDocAnimList_New(TDocAnimList* self, TSVGDocument* in_doc, slim_int in_nexp);
void      TDocAnimList_Remove(TDocAnimList* self, slim_pix in_item);
void      TDocAnimList_Unchain(TDocAnimList* self, slim_pix in_item);
slim_int  TDocAnimList_Insert(TDocAnimList* self, slim_pix in_item, slim_pix in_sentinel);
#define   TDocAnimList_FirstItem(self) TTree_FirstChild((self)->fAllocator, (self)->fList)
#define   TDocAnimList_Next(self, item) TTree_Next((self)->fAllocator, (item))
#define   TDocAnimList_LockItem(self, item) TTree_LockItem((self)->fAllocator, item)
#define   TDocAnimList_LocateItem(self, item) TTree_LocateItem((self)->fAllocator, item)
#define   TDocAnimList_UnlockItem(self, item) TTree_UnlockItem((self)->fAllocator, item)
#define   TDocAnimList_UnlocateItem(self, item) TTree_UnlocateItem((self)->fAllocator, item)
slim_int  TDocAnimList_NextExpire(TDocAnimList* self);

enum {
	SLIM_SVG_PLAY_START_EXPLICIT,
	SLIM_SVG_PLAY_START_SOLO,
	SLIM_SVG_PLAY_START_UNISON,
	SLIM_SVG_PLAY_STARTS
};

struct TSVGPlayInfo_ {
	slim_int  fStartType;
	slim_int  fCurrentTick;
	slim_bool fAllowStart;
	slim_int  fNumLoading;
	slim_int  fNumRequesting;
};
typedef struct TSVGPlayInfo_ TSVGPlayInfo;

void      TSVGPlayInfo_Clear(TSVGPlayInfo* self);
void      TSVGPlayInfo_NotifyStartLoad(TSVGPlayInfo* self);
void      TSVGPlayInfo_NotifyEndLoad(TSVGPlayInfo* self);
void      TSVGPlayInfo_NotifyPostRequest(TSVGPlayInfo* self);
void      TSVGPlayInfo_NotifyRespondRequest(TSVGPlayInfo* self);
#define   TSVGPlayInfo_AllReady(self) ((0 == (self)->fNumLoading) && (0 == (self)->fNumRequesting))
slim_bool TSVGPlayInfo_CanStart(TSVGPlayInfo* self);

/*
 * TUserTransform: module private
 */
enum {
	SLIM_SVG_USER_TRANS_TYPE_PARAMS,
	SLIM_SVG_USER_TRANS_TYPE_MATRIX,
	SLIM_SVG_USER_TRANS_TYPES
};

struct TUTParams_ {
	slim_int fRotate;
	slim_fxp fScale;
	TFXPTuple fScroll;
};
typedef struct TUTParams_ TUTParams;

struct TUserTransform_ {
	slim_int fType;
	union {
		TUTParams fParams;
		TFXPTransform fMatrix;
	} uValue;
};
typedef struct TUserTransform_ TUserTransform;

void TUserTransform_Clear(TUserTransform* self);

/* mutators for parameterized type */
void TUserTransform_Scroll(TUserTransform* self, TFXPTuple *in_d);
void TUserTransform_Rotate(TUserTransform* self, TFXPTuple *in_center, slim_int in_deg);
void TUserTransform_Scale(TUserTransform* self, TFXPTuple *in_center, slim_fxp in_scale);
/* mutators for matrix type */
void TUserTransform_SetMatrix(TUserTransform* self, TFXPTransform* in_tm);
/* accessors */
void TUserTransform_Transform(TUserTransform* self, TFXPTransform* out_trans);
void TUserTransform_Offset(TUserTransform* self, slim_int* out_x, slim_int* out_y);

void TUserTransform_OffsetToScreen(TUserTransform* self, TRect* inout_r);
void TUserTransform_OffsetToView(TUserTransform* self, TRect* inout_r);

#define SLIM_SVG_IMAKER_MAX_LP 4

enum {
	SLIM_SVG_IMAGE_MAKER_STATE_IDLING,
	SLIM_SVG_IMAGE_MAKER_STATE_READY,
	SLIM_SVG_IMAGE_MAKER_STATE_STYLEPREPARING,
	SLIM_SVG_IMAGE_MAKER_STATE_STYLEPROCESSING,
	SLIM_SVG_IMAGE_MAKER_STATE_ANIMATING,
	SLIM_SVG_IMAGE_MAKER_STATE_DOCPROCESSING,
	SLIM_SVG_IMAGE_MAKER_STATE_SCRIPTING,
	SLIM_SVG_IMAGE_MAKER_STATE_OVER,
	SLIM_SVG_IMAGE_MAKER_STATE_ERROR,
	SLIM_SVG_IMAGE_MAKER_STATES
};

enum {
	SLIM_SVG_IMAGE_MAKER_ERR_STATE_OK,
	SLIM_SVG_IMAGE_MAKER_ERR_STATES
};

enum {
	SLIM_SVG_IMAGE_MAKER_INSPECT_INIT = 0,
	SLIM_SVG_IMAGE_MAKER_INSPECT_TIDY,
	SLIM_SVG_IMAGE_MAKER_INSPECT_APPEND_DOCUMENT,
	SLIM_SVG_IMAGE_MAKER_INSPECT_APPEND_IMAGE,
	SLIM_SVG_IMAGE_MAKER_INSPECT_INVALID_REQUEST,
	SLIM_SVG_IMAGE_MAKER_INSPECT_PROGRESS_BEGIN,
	SLIM_SVG_IMAGE_MAKER_INSPECT_PROGRESS_END,
	SLIM_SVG_IMAGE_MAKER_INSPECT_PREPARESTYLE_BEGIN,
	SLIM_SVG_IMAGE_MAKER_INSPECT_PREPARESTYLE_END,
	SLIM_SVG_IMAGE_MAKER_INSPECT_PROCESSSTYLE_BEGIN,
	SLIM_SVG_IMAGE_MAKER_INSPECT_PROCESSSTYLE_END,
	SLIM_SVG_IMAGE_MAKER_INSPECT_ANIM_BEGIN,
	SLIM_SVG_IMAGE_MAKER_INSPECT_ANIM_END,
	SLIM_SVG_IMAGE_MAKER_INSPECT_ANIM_LIST,
	SLIM_SVG_IMAGE_MAKER_INSPECT_ANIM_ITEM,
	SLIM_SVG_IMAGE_MAKER_INSPECT_TRAV_BEGIN,
	SLIM_SVG_IMAGE_MAKER_INSPECT_TRAV_END,
	SLIM_SVG_IMAGE_MAKER_INSPECT_TRAV_LIST_START,
	SLIM_SVG_IMAGE_MAKER_INSPECT_TRAV_LIST_END,
	SLIM_SVG_IMAGE_MAKER_INSPECT_TRAV_ITEM,
	SLIM_SVG_IMAGE_MAKER_INSPECT_SCRIPT_BEGIN,
	SLIM_SVG_IMAGE_MAKER_INSPECT_SCRIPT_END,
	SLIM_SVG_IMAGE_MAKER_INSPECTS
};

typedef void (*TSVGImageMaker_InspectProc)(TSVGImageMaker* self, slim_int in_type, void* in_p0, void* in_p1);

struct TSVGImageMaker_Status_ {
	slim_int    fProgressStart;
	slim_int    fAnimateStart;
	slim_int    fDocTravStart;
	slim_int    fDocTravItemCount;
	slim_int    fDocTravBoxCount;
	slim_int    fNumDocuments;
	slim_int    fNumImages;
	slim_int    fNumInvalid;
	slim_opaque fUserData;
};
typedef struct TSVGImageMaker_Status_ TSVGImageMaker_Status;

struct TSVGImageMakerClass_ {
	TSVGPrefSet* fPref;
	TSVGDisplayClass fDisplayClass;
#ifdef  SLIM_CONFIG_DEBUG
	slim_bool fDebugVerbose;
	TSVGImageMaker_InspectProc fDebugInspectProc;
#endif/*SLIM_CONFIG_DEBUG*/
};

struct TSVGImageMaker_ {

	TSVGImageMakerClass* fClass;
	TMessageQueue* fQueue;
	TTree*         fAllocator;

	TDocTravList fDocTravList;
	TDocAnimList fDocAnimList;
	TSVGScript*  fRootScript;

	TSVGDisplay  fDisplay;
	TDisplayState fDisplayState;

	TRect     fInvalArea;

	/* window size */
	slim_int  fWindowWidth;
	slim_int  fWindowHeight;
	slim_bool fWindowSizeSpecified;

	TUserTransform fUserTransform;

	/* state */
	slim_int     fState;
	slim_int     fErrorState;
	slim_int     fProcessStyleErrorState;
	slim_int     fProcessAnimErrorState;
	slim_int     fProcessTravErrorState;
	slim_int     fProcessScriptErrorState;
	TSVGPlayInfo fPlayInfo;

#ifdef SLIM_CONFIG_DEBUG
	TSVGImageMaker_Status fDebugStatus;
#endif
};

#ifdef SLIM_CONFIG_DEBUG
void     TSVGImageMaker_DebugInspect(TSVGImageMaker* self, slim_int in_type, void* in_p0, void* in_p1);
#else
#define  TSVGImageMaker_DebugInspect(self, type, ctx, param) ((void*)0)
#endif

slim_int TSVGImageMaker_PostContentError(TSVGImageMaker *self, TSVGDocument *in_doc);

slim_int TSVGImageMaker_Translate(TSVGImageMaker* self, TStayCookie* in_stay, TDocTravItem* inout_trav);
slim_int TSVGImageMaker_Register(TSVGImageMaker* self, TStayCookie* in_stay, TDocTravItem* inout_trav);
slim_int TSVGImageMaker_ProcessTravList(TSVGImageMaker* self, TStayCookie* in_stay);

/* for animation sub-module */
slim_int slim_svg_read_animate_value(slim_char* in_contstr, slim_int in_off, slim_int in_len, slim_int in_type, slim_int in_name, TFXPCodeClass* in_ccls, TSVGValue* out_val);
slim_bool SVGImageMaker_WriteTimingItem(TSMILTimingItem *in_item, TSMILTimingManager *in_mngr, TPageOutline *in_outline, TSVGBox *in_box, slim_char* in_contstr);
slim_int  SVGImageMaker_AppendValuesOfflen(TSideEffectClass *in_cls, TAnimateItem *in_item, slim_char* in_contstr, slim_int in_off, slim_int in_len);
slim_bool SVGImageMaker_WriteAnimationItem(TSMILAnimationItem *in_item, TPageOutline* in_outline, TSVGBox *in_box, slim_char* in_contstr);
slim_int TSVGImageMaker_WriteAnimateItem(TSVGImageMaker* self, TSVGDocument* in_doc, TAnimateItem *in_item, slim_pix in_box_pix, TSVGBox *in_box, slim_char* in_contstr);
slim_int SideEffectUpdate_UpdateItem(TSVGDocument* in_doc, TSMILTimingItem* in_titem, TAnimateItem* in_sitem);
slim_int SideEffectUpdate_UpdateBox(TSVGImageMaker* in_maker, TSVGDocument* in_doc, TSVGBox* in_box);
slim_int TSVGImageMaker_Animate(TSVGImageMaker* self, TStayCookie* in_stay, TSVGDocument* in_doc, slim_int* out_sleep);
slim_int TSVGImageMaker_UpdateTargetList(TSVGImageMaker* self, TSVGDocument* in_doc, TLinearArray* in_list);
slim_int TSVGImageMaker_String_AppendTextGraphics(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_parent, slim_int in_off, slim_int in_len);

void       SVGImageMaker_RemoveDisplayItem(TSVGDisplay* in_disp, TSVGDocument* in_doc, slim_pix in_box);
void       SVGImageMaker_RemoveDisplayChildren(TSVGDisplay* in_disp, TSVGDocument* in_doc, slim_pix in_box, TRect* out_dirty);
void	   SVGImageMaker_Image_SetViweportAndPixelMapSize(TWWWImage in_image, TViewportInfo *inout_viewport, TRectInfo *out_rect);

slim_int TSVGImageMaker_RequestImage(TSVGImageMaker* self, TSVGDocument* in_doc, TSVGBox* in_box, slim_pix in_box_pix);
slim_int TSVGImageMaker_RequestUse(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_box);
void TSVGImageMaker_ApplyDocumentViewport(TSVGImageMaker *self, TSVGDocument* in_doc, slim_pix in_dpix);
slim_int TSVGImageMaker_ApplyViewportFill(TSVGImageMaker* self, TSVGDocument* in_doc);

slim_int TSVGImageMaker_SetCurrentDocTime(TSVGImageMaker *self, TSVGDocument *in_doc, slim_int in_time);

/* sideeffects */
struct TSVGApply_ {
	/* assoc */
	TSVGDocument* fDocument;
	TSVGBox*      fBox;
	TSVGDisplay*  fDisplay;

	slim_pix      fDisplayBind;
	slim_pix      fDisplayItem;
	slim_pix      fBoxPix;

	TSVGListenerBag *fListenerBag;

	/* value */
	slim_word           fWritten;
	TDisplayStyleReader fStyleReader;
	TDisplayStyleWriter fStyleWriter;
	TFXPTransform       fTransform;
};
typedef struct TSVGApply_ TSVGApply;

enum {
	SLIM_SVG_STYLE_APPLY_ORIGIN_ATTR,
	SLIM_SVG_STYLE_APPLY_ORIGIN_STYLESHEET
};

#define   TSVGApply_SetBind(self, bind)((self)->fDisplayItem = (bind))
#define   TSVGApply_SideEffect(self) (&((self)->fBox->uElement.fSideEffect))
slim_bool TSVGApply_Next(TSVGApply* self);
slim_int  TSVGApply_ApplyStyle(TSVGApply* self, slim_int in_name, TSVGValue* in_value, slim_bool in_write, slim_int in_origin);
slim_int  TSVGApply_ApplyProperty(TSVGApply* self, slim_int in_name, TSVGValue* in_value, slim_bool in_write);
slim_int  TSVGApply_ApplyViewport(TSVGApply* self, TViewportInfo* in_info);

slim_int  TSVGApply_Flush(TSVGApply* self);

void TSVGImageMaker_StartApply(TSVGImageMaker* self, TSVGApply* in_apply, TSVGDocument* in_doc, slim_pix in_bpix, TSVGBox* in_box);
slim_int TSVGImageMaker_EndApply(TSVGImageMaker* self, TSVGApply* in_apply);

/* anchor related operations */
void SVGImageMaker_SetAnchorTextColor(TSVGDocument* in_doc, TSVGBox* in_box, slim_pix in_box_pix, TSVGApply* in_apply, TColor in_color);

/* for User interaction */
slim_int  TSVGImageMaker_CurrentViewBox(TSVGImageMaker *self, slim_int *out_x, slim_int *out_y, slim_int *out_width, slim_int *out_height);
void	  TSVGImageMaker_TransformViewBox(TSVGImageMaker *self, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TRect *out_rect);
slim_fxp  TSVGImageMaker_CurrentScale(TSVGImageMaker *self);

/* for test */
slim_int TSVGDocument_InitSEItem_Rect(TSVGDocument* in_doc, TSVGBox* in_box, TSideEffectItem *inout_item);
slim_int TSVGImageMaker_ApplySideEffect(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_box_pix);
slim_int TSVGImageMaker_BoxGetScreenCTM(TSVGImageMaker *self, TSVGDocument *in_doc, slim_pix in_bpix, TFXPTransform* out_trfm);
slim_pix TSVGImageMaker_RenderedElement(TSVGImageMaker *self, slim_int in_x, slim_int in_y);
slim_bool TDocAnimList_IsActive(TDocAnimList* self);
slim_pix TSVGImageMaker_MakeGlyphRefList(TSVGImageMaker* self, TSVGDocument *in_doc, slim_offlen *in_name, slim_pix in_glyph_list);
slim_int TSVGImageMaker_MakeGlyphRefListsForKernList(TSVGImageMaker *self, TSVGDocument *in_doc, slim_pix in_glyph_list, slim_pix in_kern_list);

#endif /* SLIM_CONFIG_USE_SVG*/

SLIM_END_C_LINKAGE

#endif/*SLIM_WWW_SVG_IMAGE_MAKER_H_PRIVATE*/
