/*
	eagledraw.h
	Copyright(c) 2007-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_EAGLE_DRAW_H_PRIVATE
#define SLIM_EAGLE_DRAW_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_EAGLE

/*
 *
 * Draw Module API
 *
 */

/* utility */
slim_word slim_eagle_reduce_color(TColor in_c, slim_int in_type);

/* painter type */
enum {
	SLIM_DRAW_PAINT_TYPE_NONE,
	SLIM_DRAW_PAINT_TYPE_SOLID,
	SLIM_DRAW_PAINT_TYPE_LGRAD, /* linear gradient */
	SLIM_DRAW_PAINT_TYPE_RGRAD, /* radial gradient */
	SLIM_DRAW_PAINT_TYPE_IMAGE, 
	SLIM_DRAW_PAINT_TYPE_MASK,
	SLIM_DRAW_PAINT_TYPE_MASKSOLID, 
	SLIM_DRAW_PAINT_TYPE_MASKIMAGE,
	SLIM_DRAW_PAINT_TYPE_MASKLGRAD,
	SLIM_DRAW_PAINT_TYPE_MASKRGRAD,
	SLIM_DRAW_PAINT_TYPES
};

/* rasterizer type */
enum {
	SLIM_DRAW_RASTERIZE_TYPE_SIMPLE, /* no smoothing */
	SLIM_DRAW_RASTERIZE_TYPE_MIDDLE, /* anti-aliased from v3.3 */
	SLIM_DRAW_RASTERIZE_TYPE_SMOOTH, /* anti-aliased from v3.4 */
	SLIM_DRAW_RASTERIZE_TYPES
};

/* implemenation */
#define SLIM_DRAW_WINDMASK_EVENODD (0x01)
#define SLIM_DRAW_WINDMASK_NONZERO (SLIM_WORD_MAX)

/* storke-linejoin */
enum {
	SLIM_EAGLE_STROKE_JOIN_MITER,
	SLIM_EAGLE_STROKE_JOIN_BEVEL,
	SLIM_EAGLE_STROKE_JOIN_ROUND,
	SLIM_EAGLE_STROKE_JOINS
};

/* stroke-linecap */
enum {
	SLIM_EAGLE_STROKE_CAP_BUTT,
	SLIM_EAGLE_STROKE_CAP_SQUARE,
	SLIM_EAGLE_STROKE_CAP_ROUND,
	SLIM_EAGLE_STROKE_CAPS
};


typedef struct TPixelMapView_ TPixelMapView;
typedef struct TScreenBoundPixelMap_ TScreenBoundPixelMap;

typedef struct TEAGLEDraw_         TEAGLEDraw;
typedef struct TEAGLEDrawClass_    TEAGLEDrawClass;
typedef union  TPaintSpecifier_  TPaintSpecifier;
typedef struct TLineSpecifier_   TLineSpecifier;
typedef struct TGradientStop_    TGradientStop;

enum {
	SLIM_DRAW_PAINT_TARGET_FILL,
	SLIM_DRAW_PAINT_TARGET_STRK,
	SLIM_DRAW_PAINT_TARGETS
};

#define TEAGLEDraw_SetTransform(self, trans) \
     (self)->fTransform = (trans)
#define TEAGLEDraw_SetRasterizeType(self, type) \
     ((self)->fPaintSpecFill.uBase.fRasterizeType = \
      (self)->fPaintSpecStrk.uBase.fRasterizeType = (type))

#define TEAGLEDraw_SetOpacity(self, ops) \
     ((self)->fOpacity = (ops))

#define TEAGLEDraw_SetFillOpacity(self, ops) \
     ((self)->fPaintSpecFill.uBase.fOpacity = (ops))
#define TEAGLEDraw_SetWindMask(self, mask) \
     ((self)->fPaintSpecFill.uBase.fWindMask = (mask))

#define TEAGLEDraw_SetStrkOpacity(self, ops) \
     ((self)->fPaintSpecStrk.uBase.fOpacity = (ops))
#define TEAGLEDraw_SetStrkMask(self, mask) \
     ((self)->fPaintSpecStrk.uBase.fWindMask = (mask))
#define TEAGLEDraw_SetLineWidth(self, width) \
     ((self)->fLineSpec.fWidth = (width))
#define TEAGLEDraw_SetLineWidthInt(self, width) \
     SLIM_FXP_SET_INT((self)->fLineSpec.fWidth, (width))
#define TEAGLEDraw_SetLineMiterLimit(self, limit) \
     ((self)->fLineSpec.fMiterLimit = (limit))
#define TEAGLEDraw_SetLineMiterLimitInt(self, limit) \
     SLIM_FXP_SET_INT((self)->fLineSpec.fMiterLimit, (limit))
#define TEAGLEDraw_SetLineJoin(self, join) \
     ((self)->fLineSpec.fJoin = (join))
#define TEAGLEDraw_SetLineCap(self, cap) \
     ((self)->fLineSpec.fCap = (cap))
#define TEAGLEDraw_SetLineDashArray(self, array, len) \
     {(self)->fLineSpec.fDash = (array); \
      (self)->fLineSpec.fDashLen = (len);} \

#define TEAGLEDraw_SetLineDashOffset(self, offs) \
     ((self)->fLineSpec.fDashOffset = (offs))
#define TEAGLEDraw_SetFontStyle(self, style) \
     ((self)->fFontSpec.fStyle  = *(style))
#define TEAGLEDraw_SetFontStyle_Size(self, val) \
     ((self)->fFontSpec.fStyle.fFontSize = (val))
#define TEAGLEDraw_SetFontStyle_SizeAdjust(self, val) \
     ((self)->fFontSpec.fStyle.fFontSizeAdjust = (val))
#define TEAGLEDraw_SetFontStyle_Stretch(self, val) \
     ((self)->fFontSpec.fStyle.fFontStretch = (val))
#define TEAGLEDraw_SetFontStyle_Style(self, val) \
     ((self)->fFontSpec.fStyle.fFontStyle = (val))
#define TEAGLEDraw_SetFontStyle_Variant(self, val) \
     ((self)->fFontSpec.fStyle.fFontVariant = (val))
#define TEAGLEDraw_SetFontStyle_Weight(self, val) \
     ((self)->fFontSpec.fStyle.fFontWeight = (val))

#define TEAGLEDraw_SetFontFamily(self, family) \
     ((self)->fFontSpec.fFamily = (family))


/*
 * TPixelMapView:
 *   interface to access virtually scrolled pixelmap.
 */
struct TPixelMapView_ {
	slim_int   fType; /* SLIM_WWWPIXMAP_* */
	slim_int   fPixelBytes;
	slim_int   fRowBytes;
	TRect      fLockedRect;
	slim_byte* fSafeHead;
	slim_byte* fSafeTail;
	slim_byte* fHead;
	slim_byte* fTail;
};


/* module private API */
#define    TPixelMapView_SeekX_Direct(self, x, y) ((self)->fHead + (self)->fRowBytes*(y) + (self)->fPixelBytes*(x))

#ifdef SLIM_CONFIG_DEBUG
# define TPixelMapView_Seek(self, x, y) TPixelMapView_SeekX_Checked((self), (x), (y))
#else
# define TPixelMapView_Seek(self, x, y) TPixelMapView_SeekX_Direct((self), (x), (y))
#endif

#define TPixelMapView_LockPixelMapPartial(self, pixmap,map_rect,lock_rect) TPixelMapView_LockPixelMapX((self), (pixmap),(map_rect),(lock_rect))

/*
 * TScreenBoundPixelMap:
 *   pixelmap for cache.
 */
struct TScreenBoundPixelMap_ {
	TWWWPixelMap fBase;
	slim_int fX;
	slim_int fY;
};

#define TScreenBoundPixelMap_Finalize(self) TWWWPixelMap_Finalize(&((self)->fBase))
#define TScreenBoundPixelMap_SetType(self, type) TWWWPixelMap_SetType(&((self)->fBase), (type))
#define TScreenBoundPixelMap_SetSize(self, w, h) TWWWPixelMap_SetSize(&((self)->fBase), (w), (h))
#define TScreenBoundPixelMap_AllocPixels(self) TWWWPixelMap_AllocPixels(&((self)->fBase))
#define TScreenBoundPixelMap_FreePixels(self) TWWWPixelMap_FreePixels(&((self)->fBase))
#define TScreenBoundPixelMap_SetPosition(self, x, y) (((self)->fX = (x)), ((self)->fY = (y)))


/*
 * information to find font 
 */
struct TFontSpecifier_ {
	TFontStyle  fStyle;
	slim_char*  fFamily;
};
typedef struct TFontSpecifier_ TFontSpecifier;

enum {
	SLIM_DRAW_GRADIENT_SPREAD_TYPE_PAD,
	SLIM_DRAW_GRADIENT_SPREAD_TYPE_REFLECT,
	SLIM_DRAW_GRADIENT_SPREAD_TYPE_REPEAT,
	SLIM_DRAW_GRADIENT_SPREAD_TYPES
};

struct TGradientStop_ {
	TColor     fColor;
	slim_fxp_h fOffset;
};

typedef struct TGradientTable_     TGradientTable;
typedef struct TGradientTableItem_ TGradientTableItem;
typedef struct TGradientStopItem_  TGradientStopItem;

struct TGradientTable_ {
	TTree*   fAllocator;
	slim_pix fList;
	TWWWPixelMapClassPool* fPixelMapClasses;
};

struct TGradientTableItem_ {
	TWWWPixelMap fTable;
	slim_pix     fStopItem;
};

struct TGradientStopItem_ {
	slim_int      fLength;
	TGradientStop fStops[1];
};

#define   TGradientTable_SetPixelMapClasses(self, in_clses) ((self)->fPixelMapClasses = (in_clses))
#define   TGradientTable_PixelMapClasses(self) ((self)->fPixelMapClasses)
#define   TGradientTable_LockItem(self, item)   ((TGradientTableItem*)TTree_LockItem((self)->fAllocator, (item)))
#define   TGradientTable_UnlockItem(self, item) TTree_UnlockItem((self)->fAllocator, (item))
#define   TGradientTable_LockStopItem(self, item)   ((TGradientStopItem*)TTree_LockItem((self)->fAllocator, (item)))
#define   TGradientTable_UnlockStopItem(self, item) TTree_UnlockItem((self)->fAllocator, (item))
#define   TGradientTable_LocateItem(self, item)   ((TGradientTableItem*)TTree_LocateItem((self)->fAllocator, (item)))
#define   TGradientTable_UnlocateItem(self, item) TTree_UnlocateItem((self)->fAllocator, (item))

/*
 * TPainter: module private object
 * fill polygon with specified paint state.
 *
 */

/*
 *  paint specifier : module private object
 */
#define SLIM_DRAW_PAINTSPEC_MEMBER_BASE								\
	slim_opacity fOpacity;											\
	slim_int     fWindMask;											\
	slim_int     fRasterizeType; /* SLIM_DRAW_RASTERIZE_TYPE_* */	\
	slim_int     fPaintType;     /* SLIM_DRAW_PAINT_TYPE_* */

#define SLIM_DRAW_PAINTSPEC_MEMBER_GRAD								\
	SLIM_DRAW_PAINTSPEC_MEMBER_BASE									\
	slim_int       fSpread;											\
	TGradientStop* fStops;											\
	slim_int       fStopLen;										\
	TFXPTransform  fMap;											

struct TPaintSpecifier_Base_ {
	SLIM_DRAW_PAINTSPEC_MEMBER_BASE
};
typedef struct TPaintSpecifier_Base_ TPaintSpecifier_Base;

struct TPaintSpecifier_None_ {
	SLIM_DRAW_PAINTSPEC_MEMBER_BASE
};
typedef struct TPaintSpecifier_None_ TPaintSpecifier_None;

struct TPaintSpecifier_Solid_ {
	SLIM_DRAW_PAINTSPEC_MEMBER_BASE
	TColor fColor;
};
typedef struct TPaintSpecifier_Solid_ TPaintSpecifier_Solid;

struct TPaintSpecifier_Image_ {
	SLIM_DRAW_PAINTSPEC_MEMBER_BASE
	TWWWPixelMap*  fSource;
	TFXPRect       fRect;
	TFXPTransform  fTransform;
};
typedef struct TPaintSpecifier_Image_ TPaintSpecifier_Image;

struct TPaintSpecifier_MaskSolid_ {
	SLIM_DRAW_PAINTSPEC_MEMBER_BASE
	TWWWPixelMap*  fSource;
	TFXPRect       fRect;
	TFXPTransform  fTransform;
	TColor         fColor;
};
typedef struct TPaintSpecifier_MaskSolid_ TPaintSpecifier_MaskSolid;

struct TPaintSpecifier_LGrad_ {
	SLIM_DRAW_PAINTSPEC_MEMBER_GRAD
	TFXPTuple      fOrigin;
	TFXPTuple      fDir;
};
typedef struct TPaintSpecifier_LGrad_ TPaintSpecifier_LGrad;

struct TPaintSpecifier_RGrad_ {
	SLIM_DRAW_PAINTSPEC_MEMBER_GRAD
	TFXPTuple      fOrigin;
	slim_fxp       fRadius;
	TFXPTuple      fFocal;
	slim_int       fColorNum;
};
typedef struct TPaintSpecifier_RGrad_ TPaintSpecifier_RGrad;

union TPaintSpecifier_ {
	TPaintSpecifier_Base uBase;
	TPaintSpecifier_None uNone;
	TPaintSpecifier_Solid uSolid;
	TPaintSpecifier_Image uImage;
	TPaintSpecifier_LGrad uLGrad;
	TPaintSpecifier_RGrad uRGrad;
	TPaintSpecifier_MaskSolid uMaskSolid;
};

typedef struct TPainter_      TPainter;
typedef struct TPainterClass_ TPainterClass;

/*
 * PathLiner :
 *   translate path into polygon.
 *   module private object
 */
struct TLineSpecifier_ {
	slim_fxp  fWidth;
	slim_fxp  fMiterLimit;
	slim_int  fJoin;   /* SLIM_EAGLE_STROKE_JOIN_* */
	slim_int  fCap;    /* SLIM_EAGLE_STROKE_CAP_*  */
	slim_fxp* fDash;   /* can be nil */
	slim_int  fDashLen;
	slim_fxp  fDashOffset;
};

struct TPathLinerStream_ {
	/* translate status */
	TRect fFillLocalBound;
	TRect fStrkLocalBound;
	TRect fFillScreenBound;
	TRect fStrkScreenBound;

	/* stream */
	TFXPCodeClass* fPathClass;
	TFXPCode*      fPath;
	TFXPCodeClass* fVertClass;
	TFXPCode*      fFillVerts;
	TFXPCode*      fStrkVerts;
#if 0 /* future use */
	TFXPCodeClass* fTrVertClass; /* can be nil */
	TFXPCode*      fTrVerts;     /* can be nil */
#endif
	TFXPCodeClass* fPolyClass;
	TFXPCode*      fFill;
	TFXPCode*      fStrk;
	TFXPCodeClass* fTrPolyClass; /* can be nil */
	TFXPCode*      fTrFill;      /* can be nil */
	TFXPCode*      fTrStrk;      /* can be nil */
};
typedef struct TPathLinerStream_ TPathLinerStream;

#define   TPathLinerStream_Clear(self) slim_memset((self), 0, sizeof(TPathLinerStream))

typedef struct TPathLinerClass_ TPathLinerClass;
typedef struct TPathLiner_      TPathLiner;

struct TPathLinerCache_ {
	slim_opaque fDummy;
};
typedef struct TPathLinerCache_ TPathLinerCache;

struct TPathLinerClass_Status_ {
	slim_int fDummy;
};
typedef struct TPathLinerClass_Status_ TPathLinerClass_Status;

struct TPathLinerClass_ {
	slim_fxp       fVertDistance;
	slim_int       fDivDepthLimit;
#ifdef SLIM_CONFIG_DEBUG
	TPathLinerClass_Status fDebugStatus;
#endif
};

struct TPathLiner_ {
	TPathLinerClass* fClass;
	/* for transform */
	TFXPTransform* fTransform; 
	/* for tesselate */
	slim_bool      fNeedNormal;
	slim_bool      fSplitEachSegs;
};


/*
 * TPixelWriter:
 *   module private object
 *   interface for pixel filling algorithm.
 */

/* internal utility */
struct TImageCursor_ {
	TWWWPixelMap* fSource;
	/* cache of fSource */
	slim_byte* fPixels;
	slim_byte* fMasks;
	slim_int   fWidth;
	slim_int   fHeight;
	slim_int   fRowBytes;
	slim_int   fMaskRowBytes;
	/* cursor origin and direction */
	TFXPTuple  fOrigin;
	TFXPTuple  fDX;
	TFXPTuple  fDY;
	/* focal point : parasite for radial gradient */
	TFXPTuple    fFocalDir;
	slim_bool    fFocalGiven;
};
typedef struct TImageCursor_ TImageCursor;

typedef struct TPixelWriter_      TPixelWriter;
typedef struct TPixelWriterClass_ TPixelWriterClass;

typedef void   (*PixelWriter_WritePixelsProc)(TPixelWriter* self, slim_int in_x, slim_int in_y, slim_opacity* in_a, slim_int in_len);
typedef void   (*PixelWriter_WriteLineProc)(TPixelWriter* self, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len);

struct TPixelWriterClass_ {
	slim_int fPaintType;  /* SLIM_DRAW_PAINT_* */
	slim_int fPixelType;  /* SLIM_WWWPIXMAP_* */
	PixelWriter_WritePixelsProc fWritePixelsProc;
	PixelWriter_WriteLineProc   fWriteLineProc;
};

struct TPixelWriter_ {
	TPixelWriterClass* fClass;
	TPixelMapView*     fTarget;
};

struct TPixelWriter_Solid_ {
	TPixelWriter fBase;
	TImageCursor fCursor;
	slim_word    fColor;
};
typedef struct TPixelWriter_Solid_ TPixelWriter_Solid;
typedef TPixelWriter_Solid TPixelWriter_MaskSolid;

struct TPixelWriter_Image_ {
	TPixelWriter fBase;
	TImageCursor fCursor;
};
typedef struct TPixelWriter_Image_ TPixelWriter_Image;
typedef TPixelWriter_Image TPixelWriter_MaskImage;

struct TPixelWriter_Grad_ {
	TPixelWriter fBase;
	TImageCursor fCursor;
	slim_int     fSpread;
	TColor       fFirstStopColor;
	TColor       fLastStopColor;
};
typedef struct TPixelWriter_Grad_ TPixelWriter_Grad;
typedef TPixelWriter_Grad TPixelWriter_LGrad;
typedef TPixelWriter_Grad TPixelWriter_RGrad;
typedef TPixelWriter_Grad TPixelWriter_MaskLGrad;
typedef TPixelWriter_Grad TPixelWriter_MaskRGrad;

/* module private API */
#define   TPixelWriter_WritePixels(self, x, y, a, len) ((self)->fClass->fWritePixelsProc((self), (x), (y), (a), (len)))
#define   TPixelWriter_WriteLine(self, x, y, a, len) ((self)->fClass->fWriteLineProc((self), (x), (y), (a), (len)))

/*
 *
 * Rasterizer and its accompanyings :
 * module private object
 * rasterizer is the interface for polygon rasterize algorithms
 *
 */
/*
 * TMonoSegment: TPainter module private
 * polygon segment whose edges have same direction (up or down).
 */
enum {
	SLIM_DRAW_DIRECTION_UP   = -1, /* dy <  0  */
	SLIM_DRAW_DIRECTION_DOWN =  1, /* 0  <= dy */
	SLIM_DRAW_DIRECTIONS
};
#define SLIM_DRAW_WINDCOUNT_ORD  (1)
#define SLIM_DRAW_WINDCOUNT_REV  (-1)

struct TMonoSegment_ {
	TFXPTuple* fHead;
	TFXPTuple* fTail;
	/* cache : set in ComputeRange() */
	slim_int   fDirection; /* SLIM_DRAW_DIRECTION_* */
	slim_fxp   fMinY;
	slim_fxp   fMaxY;
    /* workarea : modified while scanlining */
	slim_fxp   fIX;
	slim_fxp   fLastIX;
	slim_fxp   fLastIY;
	slim_fxp   fDeltaIX;		/* gradation.fY == 1.0 scaled fX */
	TFXPTuple  fCachedGrad;
	TFXPTuple* fCur;
	TFXPTuple  fCurGrad; /* current gradient */
};
typedef struct TMonoSegment_ TMonoSegment;

/* private API */
#define TMonoSegment_ClearState(self) ((self)->fCur = (self)->fHead)
#define TMonoSegment_Length(self) SLIM_ABS(((self)->fTail - (self)->fHead))
#define TMonoSegment_IsUp(self) (SLIM_DRAW_DIRECTION_UP == (self)->fDirection)
#define TMonoSegment_IsDown(self) (SLIM_DRAW_DIRECTION_DOWN == (self)->fDirection)
#define   MonoSegment_SortPtrsByMinY(in_seg, in_len) MonoSegment_SortPtrsX((in_seg), (in_len), SLIM_OFFSETOF(TMonoSegment, fMinY))
#define   MonoSegment_SortPtrsByMaxY(in_seg, in_len) MonoSegment_SortPtrsX((in_seg), (in_len), SLIM_OFFSETOF(TMonoSegment, fMaxY))
#define   MonoSegment_SortPtrsByIX(in_seg, in_len) MonoSegment_SortPtrsX((in_seg), (in_len), SLIM_OFFSETOF(TMonoSegment, fIX))

/*
 * TActiveSegList : TRasterizer module private
 * segment list that is intersect the current scanline
 */
#define SLIM_DRAW_ASL_MAXLEN (128)

struct TActiveSegList_ {
	TMonoSegment*  fAS0[SLIM_DRAW_ASL_MAXLEN]; /* sorted by MaxY */
	TMonoSegment*  fAS1[SLIM_DRAW_ASL_MAXLEN]; /* sorted by IX   */
	slim_int       fASLen;
	TMonoSegment** fSegHead;
	slim_int       fSegLen;
	slim_int       fLast;
};
typedef struct TActiveSegList_ TActiveSegList;

/*
 * TRasterizeLineBuffer : buffer for accumulate each opacity of pixels.
 */
struct TRasterizeLineBuffer_ {
	TLinearArray fArray;
	slim_int fOffset;
#ifdef SLIM_CONFIG_DEBUG
	slim_int fSetCount;
#endif
};
typedef struct TRasterizeLineBuffer_ TRasterizeLineBuffer;

/* private API */
#define TRasterizeLineBuffer_Length(self) TLinearArray_Length(&((self)->fArray))
#define TRasterizeLineBuffer_Offset(self) ((self)->fLength)
#define TRasterizeLineBuffer_LocateBuffer(self) ((slim_opacity*)TLinearArray_LocateBuffer(&((self)->fArray)))
#define TRasterizeLineBuffer_UnlocateBuffer(self) TLinearArray_UnlocateBuffer(&((self)->fArray))

/*
 * TRasterizeCookie : TPainter module private.
 * collection and storage for the rasterizer.
 */
struct TRasterizeCookie_ {
	TLinearArray   fSegs;       /* TLinearArray<TMonoSegment>  */
	TLinearArray   fSegPtrs;    /* TLinearArray<TMonoSegment*> */
	TActiveSegList fActiveSegs;
	TRasterizeLineBuffer fLineBuffer;
	slim_int*      fScanBuffer;
	slim_int       fScreenWidth; /* length of fLineBuffer and fScanBuffer */
	slim_opacity*  fLinePixels;
	slim_int       fLineWidth; /* length of fLinePixels */
};
typedef struct TRasterizeCookie_ TRasterizeCookie;

/* only for testing */
#define   TRasterizeCookie_SegPtrs(self) (&((self)->fSegPtrs))

/*
 * TPainter entity
 */
union TPixelWriterStore_ {
	TPixelWriter        uBase;
	TPixelWriter_Solid  uSolid;
	TPixelWriter_Image  uImage;
	TPixelWriter_LGrad  uLGrad;
	TPixelWriter_RGrad  uRGrad;
};
typedef union TPixelWriterStore_ TPixelWriterStore;

typedef void (*Painter_WritePixelsProc)(TRasterizeCookie *in_cookie, TPixelWriter *in_writer, slim_int in_x, slim_int in_y, slim_opacity *in_a, slim_int in_len, slim_int in_obj_x, slim_int in_obj_y);
typedef void (*Painter_WriteLineProc)(TRasterizeCookie *in_cookie, TPixelWriter *in_writer, slim_int in_x, slim_int in_y, slim_opacity in_a, slim_int in_len, slim_int in_obj_x, slim_int in_obj_y);

struct TPainterClass_ {
	TRasterizeCookie fRstCookie;
	TGradientTable fGradTable;
	Painter_WritePixelsProc fPainterWritePixelsProc;
	Painter_WriteLineProc fPainterWriteLineProc;
};

struct TPainter_ {
	TPainterClass*    fClass;
	TPixelWriterStore fPixelWriter;
	slim_pix          fGradItem;
};


/*
 * TEAGLEDraw
 */
struct TEAGLEDrawClass_ {
	TTree*          fAllocator;
	TPathLinerClass fLinerClass;
	TPainterClass   fPainterClass;
	TWWWPixelMapClassPool* fPixelMapClasses;
	TEAGLETextDraw*   fTextDraw;
};

struct TEAGLEDraw_ {
	TEAGLEDrawClass*  fClass;
	TFXPTransform*  fTransform;	
	TPaintSpecifier fPaintSpecFill;
	TPaintSpecifier fPaintSpecStrk;
	TLineSpecifier  fLineSpec;
	TFontSpecifier  fFontSpec;
	slim_opacity fOpacity;
};

/*
 * implementation. export just for test 
 */

/* pixel to TColor 8-bit component */
#define SLIM_EAGLE_PIXEL_PEEK_A_RGB32(c) SLIM_COLOR_PEEK_ALPHA(c)
#define SLIM_EAGLE_PIXEL_PEEK_R_RGB32(c) SLIM_COLOR_PEEK_RED(c)
#define SLIM_EAGLE_PIXEL_PEEK_G_RGB32(c) SLIM_COLOR_PEEK_GREEN(c)
#define SLIM_EAGLE_PIXEL_PEEK_B_RGB32(c) SLIM_COLOR_PEEK_BLUE(c)

#define SLIM_EAGLE_PIXEL_PEEK_A_ARGB32(c) SLIM_EAGLE_PIXEL_PEEK_A_RGB32(c)
#define SLIM_EAGLE_PIXEL_PEEK_R_ARGB32(c) SLIM_EAGLE_PIXEL_PEEK_R_RGB32(c)
#define SLIM_EAGLE_PIXEL_PEEK_G_ARGB32(c) SLIM_EAGLE_PIXEL_PEEK_G_RGB32(c)
#define SLIM_EAGLE_PIXEL_PEEK_B_ARGB32(c) SLIM_EAGLE_PIXEL_PEEK_B_RGB32(c)

#define SLIM_EAGLE_PIXEL_PEEK_R_RGB12(c) (((c) & 0x0f00) >>  4)
#define SLIM_EAGLE_PIXEL_PEEK_G_RGB12(c) (((c) & 0x00f0) <<  0)
#define SLIM_EAGLE_PIXEL_PEEK_B_RGB12(c) (((c) & 0x000f) <<  4)

#define SLIM_EAGLE_PIXEL_PEEK_R_RGB16(c) (((c) & 0xf800) >>  8)
#define SLIM_EAGLE_PIXEL_PEEK_G_RGB16(c) (((c) & 0x07e0) >>  3)
#define SLIM_EAGLE_PIXEL_PEEK_B_RGB16(c) (((c) & 0x001f) <<  3)

/* 1 means transparent in argb16. see codec.h */
#define SLIM_EAGLE_PIXEL_PEEK_A_ARGB16(c) ((((c) & 0x8000) >>  8) ? SLIM_COLOR_ALPHA_TRANSPARENT : SLIM_COLOR_ALPHA_OPAQUE)
#define SLIM_EAGLE_PIXEL_PEEK_R_ARGB16(c)  (((c) & 0x7c00) >>  7)
#define SLIM_EAGLE_PIXEL_PEEK_G_ARGB16(c)  (((c) & 0x03e0) >>  2)
#define SLIM_EAGLE_PIXEL_PEEK_B_ARGB16(c)  (((c) & 0x001f) <<  3)

/* treat special16mask as rgb15mask... */
#define SLIM_EAGLE_PIXEL_PEEK_A_SPECIAL16(c)  SLIM_EAGLE_PIXEL_PEEK_A_ARGB16(c) /* just for consistency */
#define SLIM_EAGLE_PIXEL_PEEK_R_SPECIAL16(c)  SLIM_EAGLE_PIXEL_PEEK_R_ARGB16(c)
#define SLIM_EAGLE_PIXEL_PEEK_G_SPECIAL16(c)  SLIM_EAGLE_PIXEL_PEEK_G_ARGB16(c)
#define SLIM_EAGLE_PIXEL_PEEK_B_SPECIAL16(c)  SLIM_EAGLE_PIXEL_PEEK_B_ARGB16(c)

#define SLIM_EAGLE_PEEK_8_NE_AL(src) ((slim_byte)*((slim_byte*)(src)))
#define SLIM_EAGLE_POKE_8_NE_AL(dst,src) (*((slim_byte*)(dst)) = *((slim_byte*)(src)))

#define SLIM_EAGLE_PEEK_OPACITY_ARGB32(src) SLIM_COLOR_ALPHA_TO_OPAQUE(SLIM_EAGLE_PIXEL_PEEK_A_RGB32((SLIM_PEEK_32_NE_AL(src))))
#define SLIM_EAGLE_PEEK_OPACITY_ARGB16(src) SLIM_COLOR_ALPHA_TO_OPAQUE((SLIM_EAGLE_PIXEL_PEEK_A_ARGB16(SLIM_PEEK_16_NE_AL(src))))
#define SLIM_EAGLE_PEEK_OPACITY_INDEX8(src) SLIM_COLOR_ALPHA_TO_OPAQUE(SLIM_EAGLE_PEEK_8_NE_AL(src))

/* converet TColor to pixel native presentation */
#define   slim_eagle_c2p_rgb32(c) (c)
#define   slim_eagle_c2p_argb32(c) slim_eagle_c2p_rgb32(c)
slim_half slim_eagle_c2p_rgb12(TColor in_c);
slim_half slim_eagle_c2p_rgb16(TColor in_c);
slim_half slim_eagle_c2p_argb16(TColor in_c);
#define   slim_eagle_c2p_special16(c) slim_eagle_c2p_argb16(c)

void slim_eagle_compute_ring_radius(TFXPTuple* in_df, TFXPTuple* in_p, slim_fxp in_cr, slim_fxp* out_ring_radius);

#endif /*SLIM_CONFIG_USE_EAGLE*/

SLIM_END_C_LINKAGE

#endif/*SLIM_EAGLE_DRAW_H_PRIVATE*/
