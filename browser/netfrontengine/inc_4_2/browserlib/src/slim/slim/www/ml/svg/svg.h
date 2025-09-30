/*
	svg.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_SVG_H
#define SLIM_WWW_SVG_H

#include <slim/libcore.h>
#include <slim/libeagle.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG

/*
 * 
 */
typedef struct iTContentSource_      iTContentSource;
typedef struct iTContentSource_     **TContentSource;
typedef struct TContentSourceClass_   TContentSourceClass;
typedef struct TContentSourceInfo_    TContentSourceInfo;

typedef void     (*ContentSource_DeleteProc)(TContentSource self);
typedef void     (*ContentSource_StartReadProc)(TContentSource self, TContentSourceInfo* out_cookie);
typedef void     (*ContentSource_EndReadProc)(TContentSource self, TContentSourceInfo* out_cookie);
typedef slim_int (*ContentSource_ProgressProc)(TContentSource self);

struct TContentSourceClass_ {
	ContentSource_DeleteProc    fDeleteProc;
	ContentSource_StartReadProc fStartReadProc;
	ContentSource_EndReadProc   fEndReadProc;
	ContentSource_ProgressProc  fProgressProc;
};

struct iTContentSource_ {
	TContentSourceClass* fClass;
};

enum {
	SLIM_CONTSRC_STATE_OPENED,     /* just opened */
	SLIM_CONTSRC_STATE_INSPECTING, /* inspecting mimetype */
	SLIM_CONTSRC_STATE_EXPANDING,  /* expanding bytearray (implicate that mimetype is determinied) */
	SLIM_CONTSRC_STATE_DONE,       /* got whole content */
	SLIM_CONTSRC_STATE_ERROR,
	SLIM_CONTSRC_STATES
};

struct TContentSourceInfo_ {
	TFixedString fURL;
	slim_byte*   fHead;
	slim_int     fLen;
	slim_int     fMimeType;
	slim_int     fCharset;
	slim_int     fState; /* SLIM_CONTSRC_* */
};

SLIM_API TContentSourceClass* TContentSource_Class(TContentSource self);
#define TContentSource_Lock(self) (slim_handle_lock((slim_handle)self))
#define TContentSource_Unlock(self) (slim_handle_unlock((slim_handle)self))
#define TContentSource_StartRead(self, cookie) (TContentSource_Class(self)->fStartReadProc((self),(cookie)))
#define TContentSource_EndRead(self, cookie) (TContentSource_Class(self)->fEndReadProc((self),(cookie)))
#define TContentSource_Delete(self) (TContentSource_Class(self)->fDeleteProc(self))
#define TContentSource_Progress(self) (TContentSource_Class(self)->fProgressProc(self))

SLIM_API TFixedString TContentSource_MakeURL(TContentSource self);
SLIM_API slim_int     TContentSource_Charset(TContentSource self);
SLIM_API slim_int     TContentSource_MimeType(TContentSource self);
SLIM_API slim_int     TContentSource_State(TContentSource self);

/*
 *  HandleContentSource
 */

struct iTHandleContentSource_ {
	iTContentSource fBase;
	slim_vhandle fContent;
	TFixedString fURL;
	slim_int   fLen;
	slim_int   fMimeType;
	slim_int   fCharset;
	slim_int   fState; /* SLIM_CONTSRC_* */
};
typedef struct iTHandleContentSource_      iTHandleContentSource;
typedef struct iTHandleContentSource_     **THandleContentSource;

struct THandleContentSourceClass_ {
	TContentSourceClass fBase;
	slim_int fNumInstances;
};
typedef struct  THandleContentSourceClass_  THandleContentSourceClass;

slim_int HandleContentSource_Initialize(THandleContentSourceClass *in_cls);
void HandleContentSource_Finalize(THandleContentSourceClass *in_cls);
THandleContentSource HandleContentSource_New(THandleContentSourceClass *in_cls);
#define THandleContentSource_Lock(self) ((iTHandleContentSource *) slim_handle_lock((slim_handle) self))
#define THandleContentSource_Unlock(self) slim_handle_unlock((slim_handle) self)
#define THandleContentSource_Locate(self) ((iTHandleContentSource *) slim_handle_locate((slim_handle) self))
#define THandleContentSource_Unlocate(self) slim_handle_unlocate((slim_handle) self)

/*
 * device context for text drawing.
 */
typedef TEAGLETextDrawContext TSVGTextDrawContext;
typedef TEAGLETextDrawFont    TSVGTextDrawFont;
typedef TEAGLETextDraw        TSVGTextDraw;

#define TSVGTextDraw_FindFont(self, ctx, family, style, charset, actsize) TEAGLETextDraw_FindFont((self), (ctx), (family), (style), (charset), (actsize))
#define TSVGTextDraw_ForgetFont(self, ctx, font) TEAGLETextDraw_ForgetFont((self), (ctx), (font))
#define TSVGTextDraw_GetTextWidth(self, ctx, font, s, len, charset) TEAGLETextDraw_GetTextWidth((self), (ctx), (font), (s), (len), (charset))
#define TSVGTextDraw_GetFontMetrics(self, ctx, font, actsize, met) TEAGLETextDraw_GetFontMetrics((self), (ctx), (font), (actsize), (met))
#define TSVGTextDraw_DrawTextToPixelMap(self, ctx, pixmap, font, s, len, charset, x, y, width, height, color) TEAGLETextDraw_DrawTextToPixelMap((self), (ctx), (pixmap), (font), (s), (len), (charset), (x), (y), (width), (height), (color))

/*
 * utility
 */
#define TWWWPixelMap_SVGFillRect(in_pixelmap, in_rect, in_color) TWWWPixelMap_EAGLEFillRect((in_pixelmap), (in_rect), (in_color))
SLIM_API slim_int  slim_svg_guess_charset(slim_char *in_s, slim_int in_len);
SLIM_API void I18NConverter_SVGInitialize(TI18NConverterClass *in_class, slim_int in_arch_langset);
SLIM_API void I18NConverter_SVGFinalize(TI18NConverterClass *in_class);

/*
 * handles
 */
typedef struct slim_svg_content_  *slim_svg_content;
typedef struct slim_svg_request_  *slim_svg_request;
typedef struct slim_svg_document_ *slim_svg_document;

/*
 * UI Event
 */
struct TSVGUIEvent_ {
	slim_int fType; /* SLIM_EVENT_* */
	union {
		struct TSVGUIEventKey {
			slim_int fKeyCode;
		} uKey;
	} fValue;
};
typedef struct TSVGUIEvent_ TSVGUIEvent;

#define TSVGUIEvent_Type(evt) ((evt)->fType)
#define TSVGUIEvent_KeyCode(evt) ((evt)->fValue.uKey.fKeyCode)
SLIM_API void TSVGUIEvent_SetKeyPress(TSVGUIEvent* self, slim_int in_code);
SLIM_API void TSVGUIEvent_SetKeyRelease(TSVGUIEvent* self, slim_int in_code);
#define TSVGUIEvent_SetNil(evt) ((evt)->fType = SLIM_EVENT_NIL)
#define TSVGUIEvent_IsNil(evt) ((evt)->fType == SLIM_EVENT_NIL)

/*
 * TSVGContentError
 */

enum {
	SLIM_SVG_CONTENT_E_OK,
	SLIM_SVG_CONTENT_E_SAX,
	SLIM_SVG_CONTENT_E_READ,
	SLIM_SVG_CONTENT_E_INVALID,
	SLIM_SVG_CONTENT_E_OVERFLOW,
	SLIM_SVG_CONTENT_E_CONTENTSOURCE,
	SLIM_SVG_CONTENT_E_UNEXPECTED_MIME_TYPE,
	SLIM_SVG_CONTENT_E_IMAGEDECODE,
	SLIM_SVG_CONTENT_E_GZIP,
	SLIM_SVG_CONTENT_E_ID,
	SLIM_SVG_CONTENT_E_MISSING_REQUIRED,
	SLIM_SVG_CONTENT_Es
};

struct TSVGContentError_ {
	slim_int fType;				/* SLIM_SVG_CONTENT_E_* */
	union {
		struct {
			TString fID;
			slim_int fLine, fColumn;
		} uSAX;
	} fParameter;
};
typedef struct TSVGContentError_ TSVGContentError;

SLIM_API void TSVGContentError_Init(TSVGContentError *self);
SLIM_API slim_bool TSVGContentError_InitCopy(TSVGContentError *self, TSVGContentError* in_other);
SLIM_API void TSVGContentError_SetError(TSVGContentError *self, slim_int in_type);
SLIM_API slim_bool TSVGContentError_SetSAXError(TSVGContentError *self, TString in_id, slim_int in_line, slim_int in_col);
SLIM_API void TSVGContentError_Tidy(TSVGContentError *self);

#define   TSVGContentError_Type(self) ((self)->fType)
#define   TSVGContentError_SAXID(self) ((self)->fParameter.uSAX.fID)
#define   TSVGContentError_SAXLine(self) ((self)->fParameter.uSAX.fLine)
#define   TSVGContentError_SAXColumn(self) ((self)->fParameter.uSAX.fColumn)

#define   TSVGContentError_IsOK(self) (SLIM_SVG_CONTENT_E_OK == (self)->fType)

/*
 * generic tree operation;
 */
slim_int TTree_ListLength(TTree* self, slim_pix in_root);

/*
 *
 * Generic command queue implementation
 *
 */
struct TMessageItem_ {
	slim_int fType;
	slim_int fSubType;
	slim_int fFlag;
};
typedef struct TMessageItem_ TMessageItem;

typedef struct TMessageQueueClass_ TMessageQueueClass;
typedef struct TMessageQueue_ TMessageQueue;

typedef void (*MessageQueue_TidyItemProc)(TMessageQueue* self, TMessageItem* in_item);

struct TMessageQueueClass_ {
	slim_int fItemSize;
	MessageQueue_TidyItemProc fTidyItemProc;
};

struct TMessageQueue_ {
	TMessageQueueClass* fClass;
	TTree*   fAllocator;
	slim_pix fRoot;
};

slim_bool TMessageQueue_Initialize(TMessageQueueClass* in_cls, TMessageQueue* self, TTree* in_allocator);
void      TMessageQueue_Finalize(TMessageQueue* self);
slim_int  TMessageQueue_Length(TMessageQueue* self);
#define   TMessageQueue_HasMessage(self) (0 < TMessageQueue_Length(self))
slim_bool TMessageQueue_Post(TMessageQueue* self, TMessageItem* in_item);
slim_bool TMessageQueue_PostNoMem(TMessageQueue* self, TMessageItem* in_item);
slim_bool TMessageQueue_Remand(TMessageQueue* self, TMessageItem* in_item);
void      TMessageQueue_Peek(TMessageQueue* self, TMessageItem* out_item);
void      TMessageQueue_Get(TMessageQueue* self,  TMessageItem* out_item);
#define   TMessageQueue_TidyItem(self,item) ((self)->fClass->fTidyItemProc((self),(item)))

typedef   slim_bool (*MessageQueue_RemoveConditionProc)(TMessageQueue* self, TMessageItem* in_item, void* in_arg);
void      TMessageQueue_RemoveIf(TMessageQueue* self, MessageQueue_RemoveConditionProc in_proc, void* in_arg);

/*
 * callback based message handler
 */
typedef void (*MessageSlot_SignalProc)(slim_opaque in_env, TMessageItem* in_item);

struct TMessageSlot_ {
	slim_opaque fEnv;
	MessageSlot_SignalProc fSignalProc;
};
typedef struct TMessageSlot_ TMessageSlot;

void      TMessageSlot_Clear(TMessageSlot* self);
void      TMessageSlot_Set(TMessageSlot* self, MessageSlot_SignalProc in_proc, slim_opaque in_env);
slim_bool TMessageSlot_IsSet(TMessageSlot* self);
void      TMessageSlot_Signal(TMessageSlot* self, TMessageItem* in_item);

/*
 * SVG Engine Messages
 */
enum {
	SLIM_SVG_MESSAGE_TYPE_REQUEST_URL,
	SLIM_SVG_MESSAGE_TYPE_NOTIFY_ANCHOR_ACTIVATED,
	SLIM_SVG_MESSAGE_TYPE_NOTIFY_CONTENT_ERROR,
	SLIM_SVG_MESSAGE_TYPE_NOTIFY_DOC_ERROR,
	SLIM_SVG_MESSAGE_TYPE_NOTIFY_UI_EVENT,
	SLIM_SVG_MESSAGE_TYPE_NOTIFY_DOC_PARSED,
	SLIM_SVG_MESSAGE_TYPE_QUERY_ANIMATIONS_PAUSED,
	SLIM_SVG_MESSAGE_TYPE_PAUSE_ANIMATIONS,
	SLIM_SVG_MESSAGE_TYPE_UNPAUSE_ANIMATIONS,
	SLIM_SVG_MESSAGE_TYPE_ALERT,
	SLIM_SVG_MESSAGE_TYPES
};

extern SLIM_ROM TMessageQueueClass cSlim_SVGMessageQueueClass;
slim_bool TSVGMessageQueue_Post_RequestURL(TMessageQueue* self, TFixedString in_url, slim_svg_request in_req);
slim_bool TSVGMessageQueue_Post_NotifyAnchorActivated(TMessageQueue* self, slim_svg_request in_req);
slim_bool TSVGMessageQueue_Post_NotifyContentError(TMessageQueue *self, slim_svg_content in_src, TSVGContentError *in_err);
slim_bool TSVGMessageQueue_Post_NotifyContentErrorByType(TMessageQueue *self, slim_svg_content in_src, slim_int in_type);
slim_bool TSVGMessageQueue_Post_NotifyDocError(TMessageQueue *self, slim_int in_type, slim_svg_content in_doc, slim_int in_elem_id);
slim_bool TSVGMessageQueue_Post_NotifyUIEvent(TMessageQueue *self, TSVGUIEvent* in_evt);
slim_bool TSVGMessageQueue_Post_NotifyDocParsed(TMessageQueue *self, slim_svg_request in_req);
slim_bool TSVGMessageQueue_Post_QueryAnimationsPaused(TMessageQueue *self);
slim_bool TSVGMessageQueue_Post_PauseAnimations(TMessageQueue *self);
slim_bool TSVGMessageQueue_Post_UnpauseAnimations(TMessageQueue *self);
slim_bool TSVGMessageQueue_Post_Alert(TMessageQueue *self, slim_char *in_s, slim_int in_len);

struct TSVGMessageItem_RequestURL_ {
	TMessageItem fBase;
	TFixedString fURL; /* requested URL */
	slim_svg_request fRequest; /* requesting context */
};
typedef struct TSVGMessageItem_RequestURL_ TSVGMessageItem_RequestURL;

struct TSVGMessageItem_NotifyAnchorActivated_ {
	TMessageItem fBase;
	slim_svg_request fRequest;
};
typedef struct TSVGMessageItem_NotifyAnchorActivated_ TSVGMessageItem_NotifyAnchorActivated;

struct TSVGMessageItem_NotifyContentError_ {
	TMessageItem fBase;
	slim_svg_content fContent;
	TSVGContentError fError;
};
typedef struct TSVGMessageItem_NotifyContentError_ TSVGMessageItem_NotifyContentError;

/*
 * Document Error
 */
enum {
	SLIM_SVG_DOC_ERROR_TYPE_URL_INVALID,
	SLIM_SVG_DOC_ERROR_TYPE_URL_NOTSUPPORTED,
	SLIM_SVG_DOC_ERROR_TYPE_URL_NOTFOUND,
	SLIM_SVG_DOC_ERROR_TYPE_ATTR_INVALID,
	SLIM_SVG_DOC_ERROR_TYPE_ATTR_NOTSPECIFIED,
	SLIM_SVG_DOC_ERROR_TYPEs
};

struct TSVGMessageItem_NotifyDocError_ {
	TMessageItem fBase;
	slim_int fErrorType;
	slim_svg_content fDocument;
	slim_int fElementID;
};
typedef struct TSVGMessageItem_NotifyDocError_ TSVGMessageItem_NotifyDocError;

struct TSVGMessageItem_NotifyUIEvent_ {
	TMessageItem fBase;
	TSVGUIEvent  fEvent;
};
typedef struct TSVGMessageItem_NotifyUIEvent_ TSVGMessageItem_NotifyUIEvent;

struct TSVGMessageItem_NotifyDocParsed_ {
	TMessageItem     fBase;
	slim_svg_request fRequest; /* requested associated with the document */
};
typedef struct TSVGMessageItem_NotifyDocParsed_ TSVGMessageItem_NotifyDocParsed;

struct TSVGMessageItem_QueryAnimationsPaused_ {
	TMessageItem fBase;
};
typedef struct TSVGMessageItem_QueryAnimationsPaused_ TSVGMessageItem_QueryAnimationsPaused;

struct TSVGMessageItem_PauseAnimations_ {
	TMessageItem fBase;
};
typedef struct TSVGMessageItem_PauseAnimations_ TSVGMessageItem_PauseAnimations;

struct TSVGMessageItem_UnpauseAnimations_ {
	TMessageItem fBase;
};
typedef struct TSVGMessageItem_UnpauseAnimations_ TSVGMessageItem_UnpauseAnimations;

struct TSVGMessageItem_Alert_ {
	TMessageItem fBase;
	TString fMessage;
};
typedef struct TSVGMessageItem_Alert_ TSVGMessageItem_Alert;

/* for compute item size */
union TSVGMessageItem_ {
	TMessageItem                   uBase;
	TSVGMessageItem_RequestURL     uRequestURL;
	TSVGMessageItem_NotifyAnchorActivated uNotifyAnchorActivated;
	TSVGMessageItem_NotifyContentError uNotifyContentError;
	TSVGMessageItem_NotifyDocError uNotifyDocError;
	TSVGMessageItem_NotifyUIEvent uNotifyUIEvent;
	TSVGMessageItem_NotifyDocParsed  uNotifyDocParsed;
	TSVGMessageItem_QueryAnimationsPaused  uQueryAnimationsPaused;
	TSVGMessageItem_PauseAnimations   uPauseAnimations;
	TSVGMessageItem_UnpauseAnimations   uUnpauseAnimations;
	TSVGMessageItem_Alert uAlert;
};
typedef union TSVGMessageItem_ TSVGMessageItem;

struct TSVGMessageResponse_RequestURL_ {
	TMessageItem fBase;
	slim_svg_request fRequest; /* requesting context */
	TContentSource   fSource; /* nil if invalid */
};
typedef struct TSVGMessageResponse_RequestURL_ TSVGMessageResponse_RequestURL;


struct TSVGMessageResponse_QueryAnimationsPaused_ {
	TMessageItem fBase;
	slim_bool    fPaused;
};
typedef struct TSVGMessageResponse_QueryAnimationsPaused_ TSVGMessageResponse_QueryAnimationsPaused;

struct TSVGMessageResponse_Alert_ {
	TMessageItem fBase;
};
typedef struct TSVGMessageResponse_Alert_ TSVGMessageResponse_Alert;

union TSVGMessageResponse_ {
	TMessageItem                   uBase;
	TSVGMessageResponse_RequestURL uRequestURL;
	TSVGMessageResponse_QueryAnimationsPaused uQueryAnimationsPaused;
	TSVGMessageResponse_Alert uAlert;
};
typedef union TSVGMessageResponse_ TSVGMessageResponse;

void TSVGMessageResponse_SetRequestURL(TSVGMessageResponse* self, slim_svg_request in_req, TContentSource in_source);
void TSVGMessageResponse_SetQueryAnimationPaused(TSVGMessageResponse* self, slim_bool in_paused);
void TSVGMessageResponse_SetAlert(TSVGMessageResponse* self);


/*
 * Preference: set by application
 */

enum {
	SLIM_SVG_SMOOTH_NONE,
	SLIM_SVG_SMOOTH_MIDDLE,
	SLIM_SVG_SMOOTH_FULL,
	SLIM_SVG_SMOOTHS
};



struct TSVGPref_ {
	slim_int  fLangset;
	slim_int  fCharset;
	slim_int  fMaxStayTotal;
	slim_int  fMaxStayDepot;
	slim_int  fMaxStayMake;
	slim_int fMaxStayRender;
	/* control anti-aliasing */
	slim_int  fSmooth;
	/* instance limits */
	slim_int  fPlayerLimit;
	slim_int  fDocumentLimit;
	slim_int  fImageLimit;
	/* followings are for debug */
	slim_bool fDebugVerbose;
	TColor	  fAnchorTextColor;
	slim_bool fReplaceResource;
	TString	  fSystemLanguage;
};
typedef struct TSVGPref_ TSVGPref;

extern SLIM_ROM TSVGPref cSlim_SVGPref_Default;

struct TSVGPrefFlag_ {
	slim_bool fLangset;
	slim_bool fCharset;
	slim_bool fMaxStayTotal;
	slim_bool fMaxStayDepot;
	slim_bool fMaxStayMake;
	slim_bool fMaxStayRender;
	slim_bool fSmooth;
	slim_bool fPlayerLimit;
	slim_bool fDocumentLimit;
	slim_bool fImageLimit;
	slim_bool fDebugVerbose;
	slim_bool fAnchorTextColor;
	slim_bool fReplaceResource;
	slim_bool fSystemLanguage;
};
typedef struct TSVGPrefFlag_ TSVGPrefFlag;

struct TSVGPrefSet_ {
	TSVGPref fPref;
	TSVGPrefFlag fFlag;
};
typedef struct TSVGPrefSet_ TSVGPrefSet;

/* API */
#define TSVGPrefSet_Set(self,name,val) ((self)->fPref.name = (val), (self)->fFlag.name = slim_true)
#define TSVGPrefSet_Pref(self,name) ((self)->fPref.name)
#define TSVGPrefSet_Flag(self,name) ((self)->fFlag.name)

void	TSVGPrefSet_Initialize(TSVGPrefSet *self);
void	TSVGPrefSet_Finalize(TSVGPrefSet *self);

slim_int TSVGPrefSet_Langset(TSVGPrefSet *self);
slim_int TSVGPrefSet_Charset(TSVGPrefSet *self);
slim_int TSVGPrefSet_MaxStayTotal(TSVGPrefSet *self);
slim_int TSVGPrefSet_MaxStayDepot(TSVGPrefSet *self);
slim_int TSVGPrefSet_MaxStayMake(TSVGPrefSet *self);
slim_int TSVGPrefSet_MaxStayRender(TSVGPrefSet *self);
slim_int TSVGPrefSet_Smooth(TSVGPrefSet *self);
slim_int TSVGPrefSet_PlayerLimit(TSVGPrefSet *self);
slim_int TSVGPrefSet_DocumentLimit(TSVGPrefSet *self);
slim_int TSVGPrefSet_ImageLimit(TSVGPrefSet *self);
slim_bool TSVGPrefSet_DebugVerbose(TSVGPrefSet *self);
slim_bool TSVGPrefSet_AnchorTextColor(TSVGPrefSet *self, TColor *out_color);
slim_bool TSVGPrefSet_ReplaceResource(TSVGPrefSet *self);
TString TSVGPrefSet_SystemLanguage(TSVGPrefSet *self);

/*
 * utilities
 */
/* elements which can have xlink:href */
enum {
	SLIM_SVG_ELEMENT_a,
	SLIM_SVG_ELEMENT_animate,
	SLIM_SVG_ELEMENT_animateColor,
	SLIM_SVG_ELEMENT_animateMotion,
	SLIM_SVG_ELEMENT_animateTransform,
	SLIM_SVG_ELEMENT_animation,
	SLIM_SVG_ELEMENT_audio,
	SLIM_SVG_ELEMENT_circle,
	SLIM_SVG_ELEMENT_ellipse,
	SLIM_SVG_ELEMENT_discard,
	SLIM_SVG_ELEMENT_font_face_uri,
	SLIM_SVG_ELEMENT_foreignObject,
	SLIM_SVG_ELEMENT_handler,
	SLIM_SVG_ELEMENT_image,
	SLIM_SVG_ELEMENT_line,
	SLIM_SVG_ELEMENT_mpath,
	SLIM_SVG_ELEMENT_path,
	SLIM_SVG_ELEMENT_polygon,
	SLIM_SVG_ELEMENT_polyline,
	SLIM_SVG_ELEMENT_prefetch,
	SLIM_SVG_ELEMENT_rect,
	SLIM_SVG_ELEMENT_script,
	SLIM_SVG_ELEMENT_set,
	SLIM_SVG_ELEMENT_star,
	SLIM_SVG_ELEMENT_svg,
	SLIM_SVG_ELEMENT_use,
	SLIM_SVG_ELEMENT_video,
	SLIM_SVG_ELEMENT_UNKNOWN,
	SLIM_SVG_ELEMENTS
};
SLIM_API slim_int slim_svg_read_document_size(slim_char* in_s, slim_int in_cur_len, slim_int in_whole_len, slim_int* out_width, slim_int* out_height, slim_bool* out_width_given, slim_bool* out_height_given);
SLIM_API TFixedString slim_svg_resolve_url(slim_char* in_base_s, slim_int in_base_len, slim_char* in_rela_s, slim_int in_rela_len);

/* for slim_svg_split_data_scheme_ss() */
enum {
	SLIM_SVG_SPLIT_DATA_SCHEME_MEDIATYPE, /* mediatype */
	SLIM_SVG_SPLIT_DATA_SCHEME_DATA, /* data */
	SLIM_SVG_SPLIT_DATA_SCHEMES
};

SLIM_API slim_bool slim_svg_split_data_scheme_ss(slim_split_ss* inout_ss);
SLIM_API slim_int slim_svg_read_base64(slim_char* in_s, slim_int in_len, slim_char* in_buf, slim_int in_buflen, slim_int* out_read);

#define SLIM_SVG_SIZEOF_BASE64(len) ((len)*3/4)

#endif /* SLIM_CONFIG_USE_SVG */

SLIM_END_C_LINKAGE

#endif/*SLIM_WWW_SVG_H*/


