/*
	svgse.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_SVG_SIDE_EFFECT_H_PRIVATE
#define SLIM_WWW_SVG_SIDE_EFFECT_H_PRIVATE


#include <slim/libinet.h>
#include <slim/libcodec.h>
#include <slim/libeagle.h>
#include <slim/libwww.h> /* just for TPageOutline */
#include <slim/www/ml/svg/svg.h>
#include <slim/private/www/ml/svg/svgbase.h>
#include <slim/private/www/ml/svg/svgtypes.h>
#include <slim/private/www/ml/svg/smilanim.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG

enum {
	SLIM_SVG_SEITEM_TYPE_UNKNOWN,
	SLIM_SVG_SEITEM_TYPE_VALUE, /* self-contained value */
	SLIM_SVG_SEITEM_TYPE_RECTINFO,
	SLIM_SVG_SEITEM_TYPE_VIEWBOX,
	SLIM_SVG_SEITEM_TYPE_TRANSFORM,
	SLIM_SVG_SEITEM_TYPE_SHAPE,
	SLIM_SVG_SEITEM_TYPE_RECT,
	SLIM_SVG_SEITEM_TYPE_LINE,
	SLIM_SVG_SEITEM_TYPE_CIRCLE,
	SLIM_SVG_SEITEM_TYPE_ELLIPSE,
	SLIM_SVG_SEITEM_TYPE_STAR,
	SLIM_SVG_SEITEM_TYPE_PATH,
	SLIM_SVG_SEITEM_TYPE_TEXT,
	SLIM_SVG_SEITEM_TYPE_MOTION,
	SLIM_SVG_SEITEM_TYPE_OFFLEN,
	SLIM_SVG_SEITEM_TYPES
};


#define SLIM_SVG_SEITEM_MEMBER_BASE \
	slim_int  fType;				\
	slim_int  fName;				\
	slim_bool fHasLast;

#define SLIM_SVG_SEITEM_MEMBER_SHAPE \
	SLIM_SVG_SEITEM_MEMBER_BASE		 \
	TFXPCode fCurrentCode;

struct TSideEffectItem_Base_ {
	SLIM_SVG_SEITEM_MEMBER_BASE
};
typedef struct TSideEffectItem_Base_ TSideEffectItem_Base;

struct TSideEffectItem_Value_ {
	SLIM_SVG_SEITEM_MEMBER_BASE
	slim_bool fIsOrigSpecified;
	slim_int  fUpdateCount;
	TSVGValue fOriginal;
	TSVGValue fCurrent;
	TSVGValue fLast;
};
typedef struct TSideEffectItem_Value_ TSideEffectItem_Value;

struct TSideEffectItem_RectInfo_ {
	SLIM_SVG_SEITEM_MEMBER_BASE
	TRectInfo fOriginal;
	TRectInfo fCurrent;
	TRectInfo fLast;
};
typedef struct TSideEffectItem_RectInfo_ TSideEffectItem_RectInfo;

struct TSideEffectItem_Transform_ {
	SLIM_SVG_SEITEM_MEMBER_BASE
	TFXPTransform fCurrent;
	TFXPTransform fOriginal;
	TFXPTransform fLast;
	TFXPTransform fAccumlatedTransform; /* value of accumlated "animateTransform" element  */
};
typedef struct TSideEffectItem_Transform_ TSideEffectItem_Transform;

struct TSideEffectItem_Viewbox_ {
	SLIM_SVG_SEITEM_MEMBER_BASE
	TFXPCode fOriginal;
	TFXPCode fCurrent;
	TFXPCode fLast;
};
typedef struct TSideEffectItem_Viewbox_ TSideEffectItem_Viewbox;

struct TSideEffectItem_Shape_ {
	SLIM_SVG_SEITEM_MEMBER_SHAPE
};
typedef struct TSideEffectItem_Shape_ TSideEffectItem_Shape;

struct TSideEffectItem_Rect_ {
	SLIM_SVG_SEITEM_MEMBER_SHAPE
	TShape_Rect fOriginal;
	TShape_Rect fCurrent;
	TShape_Rect fLast;
};
typedef struct TSideEffectItem_Rect_ TSideEffectItem_Rect;

struct TSideEffectItem_Line_ {
	SLIM_SVG_SEITEM_MEMBER_SHAPE
	TShape_Line fOriginal;
	TShape_Line fCurrent;
	TShape_Line fLast;
};
typedef struct TSideEffectItem_Line_ TSideEffectItem_Line;

struct TSideEffectItem_Circle_ {
	SLIM_SVG_SEITEM_MEMBER_SHAPE
	TShape_Circle fOriginal;
	TShape_Circle fCurrent;
	TShape_Circle fLast;
};
typedef struct TSideEffectItem_Circle_ TSideEffectItem_Circle;

struct TSideEffectItem_Ellipse_ {
	SLIM_SVG_SEITEM_MEMBER_SHAPE
	TShape_Ellipse fOriginal;
	TShape_Ellipse fCurrent;
	TShape_Ellipse fLast;
};
typedef struct TSideEffectItem_Ellipse_ TSideEffectItem_Ellipse;

struct TSideEffectItem_Star_ {
	SLIM_SVG_SEITEM_MEMBER_SHAPE
	TShape_Star fOriginal;
	TShape_Star fCurrent;
	TShape_Star fLast;
};
typedef struct TSideEffectItem_Star_ TSideEffectItem_Star;


struct TSideEffectItem_Path_ {
	SLIM_SVG_SEITEM_MEMBER_SHAPE
	TFXPCode    fOriginal;
	TFXPCode    fCurrent; /* = fCurrentCode */
	TFXPCode    fLast;
};
typedef struct TSideEffectItem_Path_ TSideEffectItem_Path;

struct TSideEffectItem_Text_ {
	SLIM_SVG_SEITEM_MEMBER_BASE
	TTextPosition fOriginal;
	TTextPosition fCurrent;
	TTextPosition fLast;
};
typedef struct TSideEffectItem_Text_ TSideEffectItem_Text;

struct TSideEffectItem_Use_ {
	SLIM_SVG_SEITEM_MEMBER_BASE
	TPosition fOriginal;
	TPosition fCurrent;
	TPosition fLast;
};
typedef struct TSideEffectItem_Use_ TSideEffectItem_Use;

struct TSideEffectItem_Svg_ { /* don't use TRectInfo.fX and TRectInfo.fY; x and y don't occurs on svg element */
	SLIM_SVG_SEITEM_MEMBER_BASE
	TRectInfo fOriginal;
	TRectInfo fCurrent;
	TRectInfo fLast;
};
typedef struct TSideEffectItem_Svg_ TSideEffectItem_Svg;


struct TSideEffectItem_Motion_ {
	SLIM_SVG_SEITEM_MEMBER_BASE
	TFXPTransform fOriginal;
	TFXPTransform fCurrent;
	TFXPTransform fLast;
	TFXPTransform fTransform;	/* original "transform" attribute */
};
typedef struct TSideEffectItem_Motion_ TSideEffectItem_Motion;

struct TSideEffectItem_Offlen_ {
	SLIM_SVG_SEITEM_MEMBER_BASE
	slim_offlen fOriginal;
	slim_offlen fCurrent;
	slim_offlen fLast;
	TFixedString  fCurrentString;
	slim_bool fNeedApply;
	slim_pix fBox;  /* for id */
};
typedef struct TSideEffectItem_Offlen_ TSideEffectItem_Offlen;

union TSideEffectItem_ {
	TSideEffectItem_Base      uBase;
	TSideEffectItem_Value     uValue;
	TSideEffectItem_RectInfo  uRectInfo;
	TSideEffectItem_Transform uTransform;
	TSideEffectItem_Viewbox   uViewbox;
	TSideEffectItem_Shape     uShape;
	TSideEffectItem_Rect      uRect;
	TSideEffectItem_Line      uLine;
	TSideEffectItem_Circle    uCircle;
	TSideEffectItem_Ellipse   uEllipse;
	TSideEffectItem_Star      uStar;
	TSideEffectItem_Path      uPath;
	TSideEffectItem_Text      uText;
	TSideEffectItem_Use       uUse;
	TSideEffectItem_Svg       uSvg;
	TSideEffectItem_Motion    uMotion;
	TSideEffectItem_Offlen    uOfflen;
};
typedef union TSideEffectItem_ TSideEffectItem;

enum {
	SLIM_SVG_SIDEEFFECT_FILL_UNDEFINED = 0,
	SLIM_SVG_SIDEEFFECT_FILL_FROZEN,
	SLIM_SVG_SIDEEFFECT_FILL_REMOVED,
	SLIM_SVG_SIDEEFFECT_FILLS
};

enum {
	SLIM_SVG_SIDEEFFECT_STATE_ACTIVE = 0,
	SLIM_SVG_SIDEEFFECT_STATE_POSTACTIVE,
	SLIM_SVG_SIDEEFFECT_STATES
};

struct TAnimateCursor_ {
	slim_int fProgress;
	slim_int fDuration;
	slim_int fRepeat;
	slim_int fFill;			/* SLIM_SVG_SIDEEFFECT_FILL_* */
	slim_int fState;		/* SLIM_SVG_SIDEEFFECT_STATE_* */
};
typedef struct TAnimateCursor_ TAnimateCursor;

typedef struct TAnimateItem_  TAnimateItem;
typedef struct TSideEffectClass_ TSideEffectClass;
typedef struct TSideEffect_      TSideEffect;

enum {
	SLIM_SMIL_ANIMATION_TYPE_SVG_PATH = SLIM_SMIL_ANIMATION_TYPES + 1,
	SLIM_SMIL_ANIMATION_TYPE_SVG_TYPES
};

struct TAnimateItem_ {
	slim_int    fValueType;
	slim_pix    fTarget;
	slim_pix    fAnimateBox;
	slim_int    fAttr;
	slim_short  fType; /* for animateTransform */
	TSVGValue   fRotate;     /* for animateMotion */
	slim_int    fRotateType; /* for animateMotion, SLIM_SVG_VALUE_TYPE_* */

	slim_offlen fFuncValues; /* function values (from/to/by/values) */
	slim_offlen fKeyTimes;
	slim_offlen fKeyPoints;

	TSMILAnimationItem fAnimation;

#if 0
	TSVGValue   fCurrent;
	TSVGValue   fOriginal;
#endif
	slim_pix    fSEItem;
};

void      TAnimateItem_Clear(TSideEffectClass* in_cls, TAnimateItem* self);
slim_bool TAnimateItem_AppendValue(TSideEffectClass* in_cls, TAnimateItem* self, TSVGValue* in_val);
slim_bool TAnimateItem_AppendValueOfflen(TSideEffectClass* in_cls, TAnimateItem* self, slim_int in_off, slim_int in_len);
void      TAnimateItem_StartAppendFuncValues(TSideEffectClass* in_cls, TAnimateItem* self);
void      TAnimateItem_EndAppendFuncValues(TSideEffectClass* in_cls, TAnimateItem* self);
slim_bool TAnimateItem_AppendFuncValOfflen(TSideEffectClass* in_cls, TAnimateItem* self, slim_int in_off, slim_int in_len);
void      TAnimateItem_StartAppendTRFMCode(TSideEffectClass* in_secls, TAnimateItem* self);
void      TAnimateItem_EndAppendTRFMCode(TSideEffectClass* in_secls, TAnimateItem* self);
slim_bool TAnimateItem_AppendTRFMCode(TSideEffectClass* in_secls, TAnimateItem* self, TFXPCodeClass*   in_ccls, slim_char* in_s, slim_int in_len);
void*     TAnimateItem_LockValues(TSideEffectClass* in_cls, TAnimateItem* self, slim_int in_offset);
void      TAnimateItem_UnlockValues(TSideEffectClass* in_cls, TAnimateItem* self);
slim_bool TAnimateItem_IsInterpolatable(TAnimateItem *self);
#define   TAnimateItem_FuncValueLength(self) ((self)->fFuncValues.len)
#define   TAnimateItem_KeyTimeLength(self) ((self)->fKeyTimes.len)
slim_int  TAnimateItem_Update(TSideEffectClass* in_cls, TFXPCodeClass* in_ccls,TAnimateItem* self, TAnimateCursor* in_cursor);

struct TSideEffectClass_ {
	TTree           fAllocator;
	TLinearArray    fValues;
	TPathLinerClass fLinerClass; /* for animateMotion */
	slim_pix        fRoot;
};

struct TSideEffect_ {
	slim_pix fList;
};

slim_bool SideEffect_Initialize(TSideEffectClass* in_cls);
void      SideEffect_Finalize(TSideEffectClass* in_cls);
#define   SideEffect_LockItem(cls, item) TTree_LockItem(&((cls)->fAllocator), (item))
#define   SideEffect_UnlockItem(cls, item) TTree_UnlockItem(&((cls)->fAllocator), (item))
#define   SideEffect_LocateItem(cls, item) TTree_LocateItem(&((cls)->fAllocator), (item))
#define   SideEffect_UnlocateItem(cls, item) TTree_UnlocateItem(&((cls)->fAllocator), (item))

slim_pix  SideEffect_NewAnimateItem(TSideEffectClass* in_cls);
#define   SideEffect_RemoveAnimateItem(cls, item) TTree_Remove(&((cls)->fAllocator), (item))

#define   TSideEffect_Clear(self) ((self)->fList = slim_pix_nil)
slim_pix  TSideEffect_NewItem(TSideEffectClass* in_cls, TSideEffect* self, slim_int in_type, slim_int in_name);
void      TSideEffect_RemoveItem(TSideEffectClass* in_cls, TSideEffect* self, slim_pix in_pix);
#define   TSideEffect_FirstItem(cls, self) ((self)->fList ? TTree_FirstChild(&((cls)->fAllocator), (self)->fList) : slim_pix_nil)
#define   TSideEffect_NextItem(cls, self, item) TTree_Next(&((cls)->fAllocator), (item))
#define   TSideEffect_LockItem(cls, self, item) TTree_LockItem(&((cls)->fAllocator), (item))
#define   TSideEffect_UnlockItem(cls, self, item) TTree_UnlockItem(&((cls)->fAllocator), (item))
#define   TSideEffect_LocateItem(cls, self, item) TTree_LocateItem(&((cls)->fAllocator), (item))
#define   TSideEffect_UnlocateItem(cls, self, item) TTree_UnlocateItem(&((cls)->fAllocator), (item))
slim_pix TSideEffect_LookUpSEItem(TSideEffectClass* in_cls, TSideEffect* self, slim_int in_type, slim_int in_name);
slim_pix TSideEffect_LookUpSEItemByType(TSideEffectClass* in_cls, TSideEffect* self, slim_int in_type);
slim_int SideEffect_ItemTypeByAnimateType(slim_int in_anim_type, slim_int in_elm_id, slim_int in_attr_id, slim_int* out_type);
slim_int SideEffect_ItemType(slim_int in_elm_id, slim_int in_attr_id);
void TSideEffect_ItemSetQuantity(TSideEffectClass *in_cls, TSideEffect *self, slim_pix in_ipix, slim_int in_elm_id, slim_int in_attr_id, TFXPQuantity *in_qval);
void TSideEffect_ItemSetColor(TSideEffectClass *in_cls, TSideEffect *self, slim_pix in_ipix, TColor in_color);
void TSideEffect_ItemSetPaint(TSideEffectClass *in_cls, TSideEffect *self, slim_pix in_ipix, TPaintInfo *in_info);
slim_int TSideEffect_ItemSetCurrentStringSS(TSideEffectClass *in_cls, TSideEffect *self, slim_pix in_ipix, slim_char *in_s, slim_int in_len);
void TSideEffect_ItemSetViewbox(TSideEffectClass *in_cls, TSideEffect *self, TFXPCodeClass *in_ccls, slim_pix in_ipix, TFXPRect *in_rect);
void TSideEffect_ItemSetTransform(TSideEffectClass *in_cls, TSideEffect *self, slim_pix in_ipix, TFXPTransform *in_trans);
void TSideEffect_ItemSetValue(TSideEffectClass *in_cls, TSideEffect *self, slim_pix in_ipix, TSVGValue *in_val);
void TSideEffect_ItemSetFXPToCode(TSideEffectClass *in_cls, TSideEffect *self, TFXPCodeClass *in_ccls, slim_pix in_ipix, slim_int in_elem_id, slim_int in_attr_id, slim_fxp in_q);
void TSideEffect_ItemSetOfflen(TSideEffectClass *in_cls, TSideEffect *self, slim_pix in_ipix, slim_int in_off, slim_int in_len);
slim_int TSideEffectItem_OfflenSetCurrentStringSS(TSideEffectItem *self, slim_char *in_s, slim_int in_len);


#endif /* SLIM_CONFIG_USE_SVG */

SLIM_END_C_LINKAGE

#endif/*SLIM_WWW_SVG_SIDE_EFFECT_H_PRIVATE*/
