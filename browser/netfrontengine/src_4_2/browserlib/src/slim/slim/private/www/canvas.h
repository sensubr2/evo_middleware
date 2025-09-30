/*
	canvas.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_CANVAS_H_PRIVATE
#define SLIM_CANVAS_H_PRIVATE

#include <slim/libeagle.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_CANVAS

struct TCanvasContextStack_ {
	TSpecArray fArray;
};
typedef struct TCanvasContextStack_ TCanvasContextStack;

struct TGradientStopArray_ {
	TLinearArray fBase;
};
typedef struct TGradientStopArray_ TGradientStopArray;

struct TCanvasContext_ {
	TEAGLEDraw fDraw;
	TFXPTransform fTransform;
	slim_double fGlobalOpacity;
	slim_int fFillType;
	union {
		TColor fColor;
		TCanvasGradient fGrad;
	} uFillSpec;
	slim_int fStrkType;
	union {
		TColor fColor;
		TCanvasGradient fGrad;
	} uStrkSpec;
};
typedef struct TCanvasContext_ TCanvasContext;

struct iTWWWCanvas_ {
	TCanvasContext fCtx;
	TEAGLEDrawClass *fDrawClass;
	TFXPCodeClass *fCodeClass;
	TFXPCode *fCode;
	TFXPCodeBuilder fCodeBuilder;
	TPixelMapView fPixelMapView;
	TWWWPixelMap fPixelMap;
	slim_int fPixelMapType;
	TBrowserPane *fPane;
	TRect fBoundRect;
	TCanvasContextStack fCtxStack;
	slim_int fFlag;
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_bool fDirtyFlag;
	slim_handle fwebGLid;
#endif
};
typedef struct iTWWWCanvas_ iTWWWCanvas;

struct iTCanvasGradient_ {
	TGradientStopArray fStopArray;
	slim_int fType;
	union {
		struct {
			TFXPTuple fOrigin;
			TFXPTuple fDir;
		} LGrad;
		struct {
			TFXPTuple fOrigin;
			slim_fxp fRadius;
			TFXPTuple fFocal;
			slim_bool fReverse;
			slim_int fColorNum;
		} RGrad;
	} u;
};
typedef struct iTCanvasGradient_ iTCanvasGradient;

/* flags */
#define SLIM_WWWCANVAS_FLAG_NONE				0x00000000
#define SLIM_WWWCANVAS_FLAG_PIXMAP_ALLOCATED	0x00000001

/*
 * methods
 */
#ifndef SLIM_WWWCANVAS_DOUBLE
#define SLIM_WWWCANVAS_DOUBLE(x) ((slim_double)(x))
#endif
#ifndef SLIM_FXP_DRADIAN_TO_DEGREE
#define SLIM_FXP_DRADIAN_TO_DEGREE(ret, d) (SLIM_FXP_SET_DOUBLE((ret), (d) * 180.0 / 3.1415926535897931))
#endif

#define TFXPCodeBuilder_IsEmpty(self) ((TLinearArray_Length(&((self)->fCodeClass->fItemArray)) - (self)->fItemOffset) <= 0)

#define TCanvasContextStack_Initialize(self) (TSpecArray_Initialize(&(self)->fArray, sizeof(TCanvasContext)))
#define TCanvasContextStack_Finalize(self) (TSpecArray_Finalize(&(self)->fArray))
#define TCanvasContextStack_Push(self, item) (TSpecArray_Append(&(self)->fArray, (item)))
#define TCanvasContextStack_IsEmpty(self) (TSpecArray_IsEmpty(&(self)->fArray))
#define TCanvasContextStack_MakeEmpty(self) {TSpecArray_MakeEmpty(&(self)->fArray);}

#define TGradientStopArray_Initialize(self) (TLinearArray_Initialize(&(self)->fBase, sizeof(TGradientStop)))
#define TGradientStopArray_Finalize(self) (TLinearArray_Finalize(&(self)->fBase))
#define TGradientStopArray_SetLength(self, len) (TLinearArray_SetLength(&(self)->fBase, (len)))
#define TGradientStopArray_Length(self) (TLinearArray_Length(&(self)->fBase))
#define TGradientStopArray_Append(self, item) (TLinearArray_Append(&(self)->fBase, (item)))
#define TGradientStopArray_Lock(self) ((TGradientStop *)TLinearArray_LockBuffer(&(self)->fBase))
#define TGradientStopArray_Unlock(self) (TLinearArray_UnlockBuffer(&(self)->fBase))
#define TGradientStopArray_Locate(self) ((TGradientStop *)TLinearArray_LocateBuffer(&(self)->fBase))
#define TGradientStopArray_Unlocate(self) (TLinearArray_UnlocateBuffer(&(self)->fBase))

#define TCanvasGradient_Lock(self) ((iTCanvasGradient *)slim_handle_lock((slim_handle)self))
#define TCanvasGradient_Unlock(self) (slim_handle_unlock((slim_handle)self))
#define TCanvasGradient_Locate(self) ((iTCanvasGradient *)slim_handle_locate((slim_handle)self))
#define TCanvasGradient_Unlocate(self) (slim_handle_unlocate((slim_handle)self))

#define TWWWCanvas_Lock(self) ((iTWWWCanvas *)slim_handle_lock((slim_handle)self))
#define TWWWCanvas_Unlock(self) (slim_handle_unlock((slim_handle)self))
#define TWWWCanvas_Locate(self) ((iTWWWCanvas *)slim_handle_locate((slim_handle)self))
#define TWWWCanvas_Unlocate(self) (slim_handle_unlocate((slim_handle)self))

#define iTWWWCanvas_SetPixelMapAllocated(iself, val) (SLIM_FLAG_OP((iself), SLIM_WWWCANVAS_FLAG_PIXMAP_ALLOCATED, (val)))
#define iTWWWCanvas_IsPixelMapAllocated(iself) (SLIM_FLAG_CK((iself), SLIM_WWWCANVAS_FLAG_PIXMAP_ALLOCATED))

#endif /* SLIM_CONFIG_USE_CANVAS */

SLIM_END_C_LINKAGE

#endif
