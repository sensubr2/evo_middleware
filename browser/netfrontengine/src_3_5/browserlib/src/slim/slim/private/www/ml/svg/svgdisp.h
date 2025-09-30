/*
	svgdisp.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_SVG_DISPLAY_H_PRIVATE
#define SLIM_WWW_SVG_DISPLAY_H_PRIVATE


#include <slim/libcore.h>
#include <slim/libcodec.h>
#include <slim/libeagle.h>
#include <slim/private/www/ml/svg/svgbase.h>
#include <slim/private/www/ml/svg/svgdraw.h>
#include <slim/private/www/ml/svg/svgtypes.h>
#include <slim/private/www/ml/svg/svgdraw.h>


SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG

/*
 * display tree
 */

/* inspection type for debug */
enum {
	SLIM_SVG_DISPLAYTREE_INSPECT_INIT,
	SLIM_SVG_DISPLAYTREE_INSPECT_TIDY,
	SLIM_SVG_DISPLAYTREE_INSPECT_ITEM_NEW,
	SLIM_SVG_DISPLAYTREE_INSPECT_ITEM_REMOVE,
	SLIM_SVG_DISPLAYTREE_INSPECT_GRAPH_NEW,
	SLIM_SVG_DISPLAYTREE_INSPECT_GRAPH_REMOVE,
	SLIM_SVG_DISPLAYTREE_INSPECT_STYLEITEM_NEW,
	SLIM_SVG_DISPLAYTREE_INSPECT_STYLEITEM_REMOVE,
	SLIM_SVG_DISPLAYTREE_INSPECT_COORD_NEW,
	SLIM_SVG_DISPLAYTREE_INSPECT_COORD_REMOVE,
	SLIM_SVG_DISPLAYTREE_INSPECTS
};

/* debug status */
struct TDisplayTree_Status_ {
	slim_int  fNumScopes;
	slim_int  fNumGroups;
	slim_int  fNumTranslate;
	slim_int  fNumViewports;
	slim_int  fNumGraphics;
	slim_int  fNumImages;
	slim_int  fNumShapes;
	slim_int  fNumTexts;
	slim_int  fNumRasterImages;
	slim_int  fNumPaintStyles;
	slim_int  fNumShapeStyles;
	slim_int  fNumFontStyles;
	slim_int  fNumCoords;
};
typedef struct TDisplayTree_Status_ TDisplayTree_Status;

struct TDisplayTree_ {
	TTree fTree;

#ifdef SLIM_CONFIG_DEBUG
	TDisplayTree_Status fDebugStatus;
#endif
};
typedef struct TDisplayTree_ TDisplayTree;

typedef void (*DisplayTree_TidyItemProc)(TTree* in_tree, slim_pix in_pix, slim_opaque in_ctx);

slim_bool TDisplayTree_Initialize(TDisplayTree* self);
void      TDisplayTree_Finalize(TDisplayTree* self);
#define   TDisplayTree_NewItem(self, sz) TTree_ZeroNewItem((&(self)->fTree), (sz))
void      TDisplayTree_TidyRemove(TDisplayTree* self, slim_pix in_pix, DisplayTree_TidyItemProc in_proc, slim_opaque in_ctx);
void	  TDisplayTree_Remove(TDisplayTree* self, slim_pix in_pix);

/* lock / unlock */
#define   TDisplayTree_LockItem(self, pix) TTree_LockItem((&(self)->fTree), pix)
#define   TDisplayTree_UnlockItem(self, pix) TTree_UnlockItem((&(self)->fTree), pix)
#define   TDisplayTree_LocateItem(self, pix) TTree_LocateItem((&(self)->fTree), pix)
#define   TDisplayTree_UnlocateItem(self, pix) TTree_UnlocateItem((&(self)->fTree), pix)

#define   TDisplayTree_BagNewItem(self, sz) TVarBag_NewItem(&((self)->fTree.fBase), (sz))
#define   TDisplayTree_BagRemove(self, pix) TVarBag_Remove(&((self)->fTree.fBase), (pix))
#define   TDisplayTree_BagLockItem(self, pix) TVarBag_LockItem(&((self)->fTree.fBase), pix)
#define   TDisplayTree_BagUnlockItem(self, pix) TVarBag_UnlockItem(&((self)->fTree.fBase), pix)
#define   TDisplayTree_BagLocateItem(self, pix) TVarBag_LocateItem(&((self)->fTree.fBase), pix)
#define   TDisplayTree_BagUnlocateItem(self, pix) TVarBag_UnlocateItem(&((self)->fTree.fBase), pix)

/* tree  traverse */
#define   TDisplayTree_SetRoot(self, pix) TTree_SetRoot(&((self)->fTree), (pix))
#define   TDisplayTree_Root(self) TTree_Root(&((self)->fTree))
#define   TDisplayTree_Parent(self, pix) TTree_Parent((&(self)->fTree), pix)
#define   TDisplayTree_FirstChild(self, pix) TTree_FirstChild((&(self)->fTree), pix)
#define   TDisplayTree_LastChild(self, pix) TTree_LastChild((&(self)->fTree), pix)
#define   TDisplayTree_Next(self, pix) TTree_Next((&(self)->fTree), pix)
#define   TDisplayTree_ChainChildAfter(self, parent, after, pix) TTree_ChainChildAfter((&(self)->fTree), (parent), (after), (pix))
#define   TDisplayTree_ChainChildBefore(self, parent, before, pix) TTree_ChainChildBefore((&(self)->fTree), (parent), (before), (pix))
#define   TDisplayTree_ChainChildLast(self, parent, pix) TTree_ChainChildBefore((&(self)->fTree), (parent), slim_pix_nil, (pix))
#define   TDisplayTree_IsChained(self, pix) TTree_IsChained((&(self)->fTree), (pix))

typedef TTreeTraverse TDisplayTreeTraverse;
#define TDisplayTreeTraverse_Initialize(self, pix, dir) TTreeTraverse_Initialize((self),(pix),(dir))
#define TDisplayTreeTraverse_Next(trav, tree, pix, dir) TTreeTraverse_Next((trav), &((tree)->fTree), (pix), (dir)) 
#define TDisplayTreeTraverse_Prev(trav, tree, pix, dir) TTreeTraverse_Prev((trav), &((tree)->fTree), (pix), (dir)) 
#define TDisplayTreeTraverse_SkipDescendants(trav) TTreeTraverse_SkipDescendants(trav)
#define TDisplayTreeTraverse_Visited(self, pix, dir) TTreeTraverse_Visited((self),(pix),(dir))
#define TDisplayTreeTraverse_SetVisited(self, b) ((self)->fVisited = (b))

/*
 * display style/coord
 */

enum {
	SLIM_SVG_FILLRULE_EVENODD,
	SLIM_SVG_FILLRULE_NONZERO,
	SLIM_SVG_FILLRULES
};

enum {
	SLIM_SVG_VISIBILITY_HIDDEN,
	SLIM_SVG_VISIBILITY_VISIBLE,
	SLIM_SVG_VISIBILITIES
};

enum {
	SLIM_SVG_DISPLAY_VISIBLE,
	SLIM_SVG_DISPLAY_NONE,
	SLIM_SVG_DISPLAYS
};

enum {
	SLIM_SVG_FOCUSABLE_FALSE,
	SLIM_SVG_FOCUSABLE_TRUE,
	SLIM_SVG_FOCUSABLES
};

enum {
	SLIM_SVG_COLOR_RENDERING_SPEED,
	SLIM_SVG_COLOR_RENDERING_MIDDLE,
	SLIM_SVG_COLOR_RENDERING_QUALITY,
	SLIM_SVG_COLOR_RENDERINGS
};

enum {
	SLIM_SVG_TEXT_ANCHOR_START,
	SLIM_SVG_TEXT_ANCHOR_END,
	SLIM_SVG_TEXT_ANCHOR_MIDDLE,
	SLIM_SVG_TEXT_ANCHORS
};

/*
 * TDisplayStyleItem, TDisplayStyle, TDisplayStyleWriter
 * 
 * don't touch TDisplayStyle: use TDisplayStyleWriter/Reader instead.
 */

#define SLIM_DISPLAYSTYLE_PAINT_FILL               0x000001
#define SLIM_DISPLAYSTYLE_PAINT_STROKE             0x000002
#define SLIM_DISPLAYSTYLE_PAINT_COLOR              0x000004
#define SLIM_DISPLAYSTYLE_PAINT_FILL_OPACITY       0x000008
#define SLIM_DISPLAYSTYLE_PAINT_STROKE_OPACITY     0x000010
#define SLIM_DISPLAYSTYLE_PAINT_FILL_RULE          0x000020
#define SLIM_DISPLAYSTYLE_PAINT_COLOR_RENDERING    0x000040
#define SLIM_DISPLAYSTYLE_PAINT_VISIBILITY         0x000080
#define SLIM_DISPLAYSTYLE_PAINT_OPACITY	           0x000100

#define SLIM_DISPLAYSTYLE_SHAPE_STROKE_WIDTH       0x000001
#define SLIM_DISPLAYSTYLE_SHAPE_STROKE_MITERLIMIT  0x000002
#define SLIM_DISPLAYSTYLE_SHAPE_STROKE_DASHOFFSET  0x000004
#define SLIM_DISPLAYSTYLE_SHAPE_STROKE_DASHARRAY   0x000008
#define SLIM_DISPLAYSTYLE_SHAPE_STROKE_LINECAP     0x000010
#define SLIM_DISPLAYSTYLE_SHAPE_STROKE_LINEJOIN    0x000020

#define SLIM_DISPLAYSTYLE_FONT_FONT_FAMILY         0x000001
#define SLIM_DISPLAYSTYLE_FONT_FONT_SIZE           0x000002
#define SLIM_DISPLAYSTYLE_FONT_FONT_SIZE_ADJUST    0x000004
#define SLIM_DISPLAYSTYLE_FONT_FONT_STRETCH        0x000008
#define SLIM_DISPLAYSTYLE_FONT_FONT_STYLE          0x000010
#define SLIM_DISPLAYSTYLE_FONT_FONT_VARIANT        0x000020
#define SLIM_DISPLAYSTYLE_FONT_FONT_WEIGHT         0x000040
#define SLIM_DISPLAYSTYLE_FONT_TEXT_ANCHOR         0x000080

#define SLIM_DISPLAYSTYLE_NONINHERIT_DISPLAY     0x000001

#define SLIM_DISPLAYSTYLE_ITEM_MEMBER_BASE					\
	slim_word fOwnProp;

struct TDisplayStyleItem_Base_ {
	SLIM_DISPLAYSTYLE_ITEM_MEMBER_BASE
};
typedef struct TDisplayStyleItem_Base_ TDisplayStyleItem_Base;

struct TDisplayStyleItem_Paint_ {
	SLIM_DISPLAYSTYLE_ITEM_MEMBER_BASE
	TPaintInfo fFill;
	TPaintInfo fStroke;
	TColor     fColor;
	slim_fxp   fFillOpacity;
	slim_fxp   fStrokeOpacity;
	slim_byte  fFillRule;
	slim_byte  fColorRendering;
	slim_byte  fVisibility;
	slim_fxp   fOpacity;
};
typedef struct TDisplayStyleItem_Paint_ TDisplayStyleItem_Paint;

struct TDisplayStyleItem_Shape_ {
	SLIM_DISPLAYSTYLE_ITEM_MEMBER_BASE
	TFXPQuantity fStrokeWidth;
	slim_fxp     fStrokeMiterLimit;
	TFXPQuantity fStrokeDashoffset;
	TFXPCode     fStrokeDasharray;
	slim_byte    fStrokeLinecap;
	slim_byte    fStrokeLinejoin;
};
typedef struct TDisplayStyleItem_Shape_ TDisplayStyleItem_Shape;

struct TDisplayStyleItem_Font_ {
	SLIM_DISPLAYSTYLE_ITEM_MEMBER_BASE
	slim_pix  fFontFamily;
	slim_fxp  fFontSize;
	slim_fxp  fFontSizeAdjust;
	slim_byte fFontStretch;
	slim_byte fFontStyle;
	slim_byte fFontVariant;
	slim_byte fFontWeight;
	/* following is not font property, here is shorthand ... */
	slim_byte fTextAnchor;
};
typedef struct TDisplayStyleItem_Font_ TDisplayStyleItem_Font;

union TDisplayStyleItem_ {
	TDisplayStyleItem_Base  uBase;
	TDisplayStyleItem_Paint uPaint;
	TDisplayStyleItem_Shape uShape;
	TDisplayStyleItem_Font  uFont;
};
typedef union TDisplayStyleItem_ TDisplayStyleItem;

#define SLIM_DISPLAYSTYLE_TYPE_PAINT  0x0001
#define SLIM_DISPLAYSTYLE_TYPE_SHAPE  0x0002
#define SLIM_DISPLAYSTYLE_TYPE_FONT   0x0004
#define SLIM_DISPLAYSTYLE_TYPE_ALL     \
       (SLIM_DISPLAYSTYLE_TYPE_PAINT|  \
        SLIM_DISPLAYSTYLE_TYPE_SHAPE|  \
        SLIM_DISPLAYSTYLE_TYPE_FONT)
#define SLIM_DISPLAYSTYLE_TYPE_NONINHERIT 0x1000

struct TDisplayStyle_ {
	/* state : union of SLIM_DISPLAYSTYLE_TYPE_* */
	slim_short fOwnItem;
	slim_short fSetItem;
	/* pix to inheritable items */
	slim_pix   fPaint;
	slim_pix   fShape;
	slim_pix   fFont;
	/* non-inherit values */
	slim_word  fDisplay;
	slim_word  fFocusable;
};
typedef struct TDisplayStyle_ TDisplayStyle;

/* module private API */

slim_bool  TDisplayStyle_InitAsChild(TDisplayStyle* self, TDisplayTree* in_tree, TDisplayStyle* in_parent);
slim_bool  TDisplayStyle_InitAsRoot(TDisplayStyle* self, TDisplayTree* in_tree);
void       TDisplayStyle_Finalize(TDisplayStyle* self, TDisplayTree* in_tree);
void DisplayStyle_ComputeDeriv(TDisplayStyle* in_parent, TDisplayStyle* in_child, TDisplayTree* in_tree);
void TDisplayStyle_SetValid(TDisplayStyle* self);

/* impl */
slim_bool TDisplayStyle_WriteItem(TDisplayStyle* self, TDisplayTree* in_tree, slim_word in_type, TDisplayStyleItem* in_src);
void      TDisplayStyle_ReadItem(TDisplayStyle* self, TDisplayTree* in_tree, slim_word in_type, TDisplayStyleItem* out_dst);
slim_int   DisplayStyle_ItemType(slim_int in_attr_id, slim_int* out_type, slim_word* out_prop);

/*
 *
 */
struct TDisplayStyleWriter_ {
	TDisplayTree*    fTree;
	TDisplayStyle*   fStyle;
	slim_word        fWrite;
	TDisplayStyleItem_Paint fPaint;
	TDisplayStyleItem_Shape fShape;
	TDisplayStyleItem_Font  fFont;
};
typedef struct TDisplayStyleWriter_ TDisplayStyleWriter;

void      TDisplayStyleWriter_Start(TDisplayStyleWriter* self, TDisplayTree* in_tree, TDisplayStyle* in_style);
slim_bool TDisplayStyleWriter_End(TDisplayStyleWriter* self);
void      TDisplayStyleWriter_MarkWrite(TDisplayStyleWriter* self, slim_word in_item, slim_word in_prop);
void      TDisplayStyleWriter_MarkRemove(TDisplayStyleWriter* self, slim_word in_item, slim_word in_prop);
void      TDisplayStyleWriter_MarkRemoveAll(TDisplayStyleWriter* self);
#define   TDisplayStyleWriter_SetDisplay(self, val) ((self)->fStyle->fDisplay = (val))
#define   TDisplayStyleWriter_SetFocusable(self, val) ((self)->fStyle->fFocusable = (val))

struct TDisplayStyleReader_ {
	TDisplayTree*    fTree;
	TDisplayStyle*   fStyle;
	slim_int         fType;
	TDisplayStyleItem_Paint* fPaint;
	TDisplayStyleItem_Shape* fShape;
	TDisplayStyleItem_Font*  fFont;
};
typedef struct TDisplayStyleReader_ TDisplayStyleReader;

void TDisplayStyleReader_Start(TDisplayStyleReader* self, TDisplayTree* in_tree, TDisplayStyle* in_style, slim_word in_type);
void TDisplayStyleReader_End(TDisplayStyleReader* self);
#define TDisplayStyleReader_Display(self) ((self)->fStyle->fDisplay)
#define TDisplayStyleReader_Focusable(self) ((self)->fStyle->fFocusable)
#define TDisplayStyleReader_Opacity(self) ((self)->fPaint->fOpacity)

struct TDisplayCoord_ {
	slim_pix      fOwner;
	TFXPTransform fLocal;
	TFXPTransform fView;
};
typedef struct TDisplayCoord_ TDisplayCoord;

struct TDisplayName_ {
	slim_int  fLen;
	slim_char fName[1];
};
typedef struct TDisplayName_ TDisplayName;

struct TDisplayScope_ {
	slim_vhandle   fContentString;
	TFXPCodeClass* fCodeClass;
};
typedef struct TDisplayScope_ TDisplayScope;

#define TDisplayScope_Set(self, contstr, ccls) ((self)->fContentString = (contstr), (self)->fCodeClass = (ccls))
#define TDisplayScope_LockContentString(self) ((slim_char*)slim_vhandle_lock((self)->fContentString))
#define TDisplayScope_UnlockContentString(self) slim_vhandle_unlock((self)->fContentString)
#define TDisplayScope_Equals(self, other) (((self)->fContentString == (other)->fContentString) && ((self)->fCodeClass == (other)->fCodeClass))

/*
 * node types
 */
enum {
    /* item node */
	SLIM_SVG_DISPLAY_ITEM_TYPE_ROOT,
	SLIM_SVG_DISPLAY_ITEM_TYPE_SCOPE,
	SLIM_SVG_DISPLAY_ITEM_TYPE_GROUP,
	SLIM_SVG_DISPLAY_ITEM_TYPE_IMAGE,
	SLIM_SVG_DISPLAY_ITEM_TYPE_TRANSLATE,
	SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT,
	SLIM_SVG_DISPLAY_ITEM_TYPE_TEXT,
	SLIM_SVG_DISPLAY_ITEM_TYPE_GRAPHICS,
	SLIM_SVG_DISPLAY_ITEM_TYPE_BIND, /* list of items */

    /* graphics node */
	SLIM_SVG_DISPLAY_GR_TYPE_SHAPE,
	SLIM_SVG_DISPLAY_GR_TYPE_IMAGE,
	SLIM_SVG_DISPLAY_GR_TYPE_TEXT,

	SLIM_SVG_DISPLAY_NODE_TYPE_GRAD,

	SLIM_SVG_DISPLAY_NODE_TYPE_FONT,
	SLIM_SVG_DISPLAY_NODE_TYPE_GLYPH,
	SLIM_SVG_DISPLAY_NODE_TYPE_KERN,
	
	SLIM_SVG_DISPLAY_NODE_TYPES
};

struct TDisplayNodeType_ {
	slim_int   fID; /* SLIM_SVG_DISPLAY_ITEM_TYPE_* */
#ifdef SLIM_CONFIG_DEBUG
	slim_char* fDebugName;
#endif
};
typedef struct TDisplayNodeType_ TDisplayNodeType;

typedef TDisplayNodeType TDisplayItemType;
typedef TDisplayNodeType TDisplayGraphicsType;

/* 
 * display item node
 */

/* valid flags */
#define SLIM_DISPLAYITEM_VALID_COORD     0x0001
#define SLIM_DISPLAYITEM_VALID_STYLE     0x0002
#define SLIM_DISPLAYITEM_VALID_ATTRIBUTE 0x0004
#define SLIM_DISPLAYITEM_VALID_ALL         \
       (SLIM_DISPLAYITEM_VALID_COORD     | \
        SLIM_DISPLAYITEM_VALID_STYLE     | \
        SLIM_DISPLAYITEM_VALID_ATTRIBUTE)

enum {
	SLIM_DISPLAYITEM_SUBTREE_STATE_CHANGED = 0,
	SLIM_DISPLAYITEM_SUBTREE_STATE_VALIDATED,
	SLIM_DISPLAYITEM_SUBTREE_STATES
};

enum {
	SLIM_DISPLAYITEM_ANCHOR_STATE_INVALID = 0,
	SLIM_DISPLAYITEM_ANCHOR_STATE_ANCHORED,
	SLIM_DISPLAYITEM_ANCHOR_STATES
};

#ifdef SLIM_CONFIG_DEBUG
#define SLIM_DISPLAYITEM_MEMBER_NAME						\
	TDisplayItemType* fType;								\
	slim_split_ss     fDebugBoundName;
#else
#define SLIM_DISPLAYITEM_MEMBER_NAME						\
	TDisplayItemType* fType;
#endif

#define SLIM_DISPLAYITEM_MEMBER_BIND						\
	SLIM_DISPLAYITEM_MEMBER_NAME							\
	slim_pix fHead;											\
	slim_pix fListener;

#define SLIM_DISPLAYITEM_MEMBER_COMMON						\
	SLIM_DISPLAYITEM_MEMBER_NAME							\
	slim_pix fBind;											\
	slim_pix fBindPrev;										\
	slim_pix fBindNext;										\
	slim_pix fCoord;										\
	TDisplayStyle fStyle;									\
	TFXPTransform fTransform;								\
	TSVGBBoxRect fBBox;										\
	TSVGBBoxRect fTrfmBBox;										\
	TRect fScreenBound; /* dirty region on screen */		\
	slim_half fValid;  /* SLIM_DISPLAYITEM_VALID_* */       \
	slim_byte fSubtreeState; /* SLIM_DISPLAYITEM_SUBTREE_STATE_* */ \
	slim_byte fAnchorState;  /* SLIM_DISPLAYITEM_ANCHOR_STATE_*  */

#define SLIM_DISPLAYITEM_MEMBER_CONTAINER					\
	SLIM_DISPLAYITEM_MEMBER_COMMON							

struct TDisplayItem_Name_ {  /* abstract */
	SLIM_DISPLAYITEM_MEMBER_NAME
};
typedef struct TDisplayItem_Name_ TDisplayItem_Name;

struct TDisplayItem_Bind_ {
	SLIM_DISPLAYITEM_MEMBER_BIND
};
typedef struct TDisplayItem_Bind_ TDisplayItem_Bind;

struct TDisplayItem_Base_ { /* abstract */
	SLIM_DISPLAYITEM_MEMBER_CONTAINER
};
typedef struct TDisplayItem_Base_ TDisplayItem_Base;

struct TDisplayItem_Container_ { /* abstract */
	SLIM_DISPLAYITEM_MEMBER_CONTAINER
};
typedef struct TDisplayItem_Container_ TDisplayItem_Container;

struct TDisplayItem_Root_ {
	SLIM_DISPLAYITEM_MEMBER_CONTAINER
};
typedef struct TDisplayItem_Root_ TDisplayItem_Root;

struct TDisplayItem_Scope_ {
	SLIM_DISPLAYITEM_MEMBER_CONTAINER
	TDisplayScope fScope;
};
typedef struct TDisplayItem_Scope_ TDisplayItem_Scope;

struct TDisplayItem_Group_ {
	SLIM_DISPLAYITEM_MEMBER_CONTAINER
};
typedef struct TDisplayItem_Group_ TDisplayItem_Group;

struct TDisplayItem_Image_ {
	SLIM_DISPLAYITEM_MEMBER_CONTAINER
};
typedef struct TDisplayItem_Image_ TDisplayItem_Image;

struct TDisplayItem_Translate_ { /* for <use> */
	SLIM_DISPLAYITEM_MEMBER_CONTAINER
	TFXPQuantity fX, fY;
	TFXPTuple fActual;
};
typedef struct TDisplayItem_Translate_ TDisplayItem_Translate;

struct TDisplayItem_Text_ {
	SLIM_DISPLAYITEM_MEMBER_CONTAINER
	TTextPosition fPosition;
};
typedef struct TDisplayItem_Text_ TDisplayItem_Text;


struct TDisplayItem_Viewport_ {
	SLIM_DISPLAYITEM_MEMBER_CONTAINER
	TViewportInfo fViewportInfo;
	TFXPRect      fActual;
	TFXPRect      fResolved;
};
typedef struct TDisplayItem_Viewport_ TDisplayItem_Viewport;

struct TDisplayItem_Graphics_ {
	SLIM_DISPLAYITEM_MEMBER_COMMON
	TRect fLocalBound;
	slim_pix fGraphics;
	TScreenBoundPixelMap fCache;
};
typedef struct TDisplayItem_Graphics_ TDisplayItem_Graphics;

union TDisplayItem_ {
	TDisplayItem_Name      uName;
	TDisplayItem_Bind      uBind;
	TDisplayItem_Base      uBase;
	TDisplayItem_Container uContainer;
	TDisplayItem_Root      uRoot;
	TDisplayItem_Scope     uScope;
	TDisplayItem_Group     uGroup;
	TDisplayItem_Translate uTranslate;
	TDisplayItem_Viewport  uViewport;
	TDisplayItem_Graphics  uGraphics;
	TDisplayItem_Text      uText;
};
typedef union TDisplayItem_ TDisplayItem;

slim_bool TDisplayItem_IsContainer(TDisplayItem* in_item);

/* flag operations */
#define TDisplayItem_IsValidX(self, flag) ((self)->uBase.fValid & (flag))
#define TDisplayItem_IsCoordValid(self) TDisplayItem_IsValidX((self), SLIM_DISPLAYITEM_VALID_COORD)
#define TDisplayItem_IsStyleValid(self) TDisplayItem_IsValidX((self), SLIM_DISPLAYITEM_VALID_STYLE)
#define TDisplayItem_IsAttributeValid(self) TDisplayItem_IsValidX((self), SLIM_DISPLAYITEM_VALID_ATTRIBUTE)
#define TDisplayItem_IsAllValid(self) ((self)->uBase.fValid == SLIM_DISPLAYITEM_VALID_ALL)


#define TDisplayItem_SetValidX(self,b,flag) ((b) ? ((self)->uBase.fValid |= (flag)) : ((self)->uBase.fValid &= ~(flag)))
#define TDisplayItem_SetCoordValid(self,b) TDisplayItem_SetValidX((self),(b),SLIM_DISPLAYITEM_VALID_COORD)
#define TDisplayItem_SetStyleValid(self,b) TDisplayItem_SetValidX((self),(b),SLIM_DISPLAYITEM_VALID_STYLE)
#define TDisplayItem_SetAttributeValid(self,b) TDisplayItem_SetValidX((self),(b),SLIM_DISPLAYITEM_VALID_ATTRIBUTE)
#define TDisplayItem_SetAllValid(self,b) TDisplayItem_SetValidX((self),(b),SLIM_DISPLAYITEM_VALID_ALL)

#define TDisplayItem_SetSubtreeChanged(self)   ((self)->uBase.fSubtreeState = SLIM_DISPLAYITEM_SUBTREE_STATE_CHANGED)
#define TDisplayItem_SetSubtreeValidated(self) ((self)->uBase.fSubtreeState = SLIM_DISPLAYITEM_SUBTREE_STATE_VALIDATED)

#define TDisplayItem_IsSubtreeChanged(self)   (SLIM_DISPLAYITEM_SUBTREE_STATE_CHANGED   == (self)->uBase.fSubtreeState)
#define TDisplayItem_IsSubtreeValidated(self) (SLIM_DISPLAYITEM_SUBTREE_STATE_VALIDATED == (self)->uBase.fSubtreeState)

#define TDisplayItem_SetAnchorInvalid(self)   ((self)->uBase.fAnchorState = SLIM_DISPLAYITEM_ANCHOR_STATE_INVALID)
#define TDisplayItem_SetAnchorAnchored(self) ((self)->uBase.fAnchorState = SLIM_DISPLAYITEM_ANCHOR_STATE_ANCHORED)

#define TDisplayItem_IsAnchorInvalid(self)   (SLIM_DISPLAYITEM_ANCHOR_STATE_INVALID == (self)->uBase.fAnchorState)
#define TDisplayItem_IsAnchorAnchored(self) (SLIM_DISPLAYITEM_ANCHOR_STATE_ANCHORED == (self)->uBase.fAnchorState)


/*
 * display graphics node
 */

#define SLIM_DISPLAY_GR_MEMBER_COMMON						\
	TDisplayGraphicsType* fType;

struct TDisplayGraphics_Base_ {
	SLIM_DISPLAY_GR_MEMBER_COMMON
};
typedef struct TDisplayGraphics_Base_ TDisplayGraphics_Base;

struct TDisplayGraphics_Shape_ {
	SLIM_DISPLAY_GR_MEMBER_COMMON
	TFXPCode   fPath;
};
typedef struct TDisplayGraphics_Shape_ TDisplayGraphics_Shape;

struct TDisplayGraphics_Image_ {
	SLIM_DISPLAY_GR_MEMBER_COMMON
	TWWWImage fImage;
	TFXPRect  fRect;
	TRectInfo fInfo;
	TRectInfo fViewport;
};
typedef struct TDisplayGraphics_Image_ TDisplayGraphics_Image;

struct TDisplayGraphics_Text_ {
	SLIM_DISPLAY_GR_MEMBER_COMMON
	slim_offlen fOfflen;
};
typedef struct TDisplayGraphics_Text_ TDisplayGraphics_Text;

union TDisplayGraphics_ {
	TDisplayGraphics_Base  uBase;
	TDisplayGraphics_Shape uShape;
	TDisplayGraphics_Image uImage;
	TDisplayGraphics_Text  uText;
};
typedef union TDisplayGraphics_ TDisplayGraphics;

/*
 * display gradient node
 */
struct TDisplayGrad_ {
	TDisplayNodeType* fType;
	TGradientInfo     fGradient;
	slim_int          fStopLen;
	TGradientStop     fStops[1]; /* variable length */
};
typedef struct TDisplayGrad_ TDisplayGrad;

/*
 * font node
 */
struct TDisplayFont_ {
	TDisplayNodeType* fType;
	TSVGFontInfo      fInfo;
	TSVGFontFaceInfo  fFaceInfo;
	TDisplayScope     fScope;
	slim_pix          fGlyphList;
	slim_pix          fKernList;
};
typedef struct TDisplayFont_ TDisplayFont;

struct TDisplayGlyph_ {
	TDisplayNodeType* fType;
	TSVGFontGlyphInfo fInfo;
	slim_pix          fRoot; /* slim_pix<TTree<TDisplayItem>> */
};
typedef struct TDisplayGlyph_ TDisplayGlyph;

struct TDisplayKern_ {
	TDisplayNodeType* fType;
	TSVGFontKernInfo  fInfo;
};
typedef struct TDisplayKern_ TDisplayKern;

struct TDisplayGlyphRef_ {
	slim_pix fPix;
};
typedef struct TDisplayGlyphRef_ TDisplayGlyphRef;

/* 
 * positioned text. module private 
 */
struct TDisplayText_ {
	slim_offlen fOfflen;
	slim_fxp fX;
	slim_fxp fY;
	slim_fxp fRotate;
	slim_fxp fWidth;
	slim_fxp fStart;
};
typedef struct TDisplayText_ TDisplayText;

enum {
	SLIM_SVG_DISPLAY_TEXT_CURSOR_PROGRESS,
	SLIM_SVG_DISPLAY_TEXT_CURSOR_END,
	SLIM_SVG_DISPLAY_TEXT_CURSORS
};

/*
 * module internal: iterating text and its position.
 */
struct TDisplayTextCursor_ {
	TTextPosition  fPosList;
	slim_int       fCharset;
	slim_bool      fOneByOne;
	/* state */
	slim_int       fIndex;
	slim_offlen    fContentRange;
	slim_fxp       fStartX;
	slim_fxp       fStartY;
	slim_fxp       fPositionX;
	slim_fxp       fPositionY;
	slim_int       fState;
};
typedef struct TDisplayTextCursor_ TDisplayTextCursor;

/* publish just for testing */

void TDisplayTextCursor_Set(TDisplayTextCursor* self, TTextPosition* in_pos);
void TDisplayTextCursor_SetText(TDisplayTextCursor* self, slim_int in_charset, slim_offlen* in_offlen);
void TDisplayTextCursor_CurrentPosition(TDisplayTextCursor* self, TFXPCodeClass* in_ccls, slim_fxp* out_x, slim_fxp* out_y, slim_fxp* out_r);
void TDisplayTextCursor_CurrentContent(TDisplayTextCursor* self, TFXPCodeClass* in_ccls, slim_vhandle in_content, slim_offlen* out_offlen);
void TDisplayTextCursor_NextContent(TDisplayTextCursor* self, TFXPCodeClass* in_ccls, slim_vhandle in_content, slim_offlen* out_offlen);
void TDisplayTextCursor_MoveNext(TDisplayTextCursor* self, slim_int in_consumed_len, slim_fxp in_last_x, slim_fxp in_last_y, slim_fxp in_width);
#define TDisplayTextCursor_IsEOL(self) ((0 == (self)->fContentRange.len))
#define TDisplayTextCursor_SetOneByOne(self, b) ((self)->fOneByOne = (b))
#define TDisplayTextCursor_IsProgress(self) (SLIM_SVG_DISPLAY_TEXT_CURSOR_PROGRESS == (self)->fState)
#define TDisplayTextCursor_IsEnd(self) (SLIM_SVG_DISPLAY_TEXT_CURSOR_END == (self)->fState)
#define TDisplayTextCursor_Start(self) ((self)->fState = SLIM_SVG_DISPLAY_TEXT_CURSOR_PROGRESS)
#define TDisplayTextCursor_End(self) ((self)->fState = SLIM_SVG_DISPLAY_TEXT_CURSOR_END)

enum {
	SLIM_SVG_DISPLAY_TEXT_RENDER_PROGRESS,
	SLIM_SVG_DISPLAY_TEXT_RENDER_END,
	SLIM_SVG_DISPLAY_TEXT_RENDERS
};

/*
 * state object for progressive text rendering
 */
struct TDisplayTextRender_ {
	slim_int fState;
	slim_pix fText;
};
typedef struct TDisplayTextRender_ TDisplayTextRender;


void TDisplayTextRender_Clear(TDisplayTextRender* self);
void TDisplayTextRender_Start(TDisplayTextRender* self, TDisplayTree* in_tree, slim_pix in_graphics);
void TDisplayTextRender_End(TDisplayTextRender* self);
void TDisplayTextRender_Next(TDisplayTextRender* self, TDisplayTree* in_tree);
#define TDisplayTextRender_Text(self) ((self)->fText)
#define TDisplayTextRender_IsEOL(self) (slim_pix_nil == (self)->fText)
#define TDisplayTextRender_IsProgress(self) (SLIM_SVG_DISPLAY_TEXT_RENDER_PROGRESS == (self)->fState)
#define TDisplayTextRender_IsDone(self) (SLIM_SVG_DISPLAY_TEXT_RENDER_END == (self)->fState)


enum {
	SLIM_DISPLAY_STATE_NONE = 0,
	SLIM_DISPLAY_STATE_VALIDATING,
	SLIM_DISPLAY_STATE_RENDERING,
	SLIM_DISPLAY_STATES
};

#define SLIM_DISPLAY_STATE_ATTR_NONE  0x0000
#define SLIM_DISPLAY_STATE_ATTR_GLYPH 0x0001

struct TDisplayState_ {
	slim_int  fState;
	slim_word fAttr;
	TRect fInvalArea;
	slim_pix fRoot; /* traversal root */
	TDisplayTreeTraverse fTrav; /* tree trav state */
	slim_int fWidth, fHeight;	/* screen size */
	slim_int fTextDepth;
	TDisplayTextCursor fTextCursor;
	TDisplayTextRender fTextRender;
};
typedef struct TDisplayState_ TDisplayState;

#define TDisplayState_IsGlyph(self) (0 != ((self)->fAttr & SLIM_DISPLAY_STATE_ATTR_GLYPH))

struct TDisplayContext_ {
	TDisplayState* fState;
	slim_int       fNumViews;
	TPixelMapView* fViewList;
	TDisplayScope  fScope;
	TFXPTuple      fViewportSize;
	slim_pix       fViewportItem;
	slim_pix       fScopeItem;
};
typedef struct TDisplayContext_ TDisplayContext;

#define TDisplayContext_Scope(self) (&((self)->fScope))
#define TDisplayContext_ContentString(self) ((self)->fScope.fContentString)
#define TDisplayContext_CodeClass(self) ((self)->fScope.fCodeClass)

/*
 * Item lock/locate wrapper
 */
/* bag item */
#define TDisplayTree_LockStyleItem(tree, pix) ((TDisplayStyleItem*)TDisplayTree_BagLockItem((tree), (pix)))
#define TDisplayTree_UnlockStyleItem(tree, pix) TDisplayTree_BagUnlockItem((tree), (pix)) 
#define TDisplayTree_LocateStyleItem(tree, pix) ((TDisplayStyleItem*)TDisplayTree_BagLocateItem((tree), (pix)))
#define TDisplayTree_UnlocateStyleItem(tree, pix) TDisplayTree_BagUnlocateItem((tree), (pix))
#define TDisplayTree_LockCoord(tree, pix) ((TDisplayCoord*)TDisplayTree_BagLockItem((tree), (pix)))
#define TDisplayTree_UnlockCoord(tree, pix) TDisplayTree_BagUnlockItem((tree), (pix)) 
#define TDisplayTree_LocateCoord(tree, pix) ((TDisplayCoord*)TDisplayTree_BagLocateItem((tree), (pix)))
#define TDisplayTree_UnlocateCoord(tree, pix) TDisplayTree_BagUnlocateItem((tree), (pix))
/* tree item */
#define TDisplayTree_LockName(tree, pix) ((TDisplayName*)TDisplayTree_LockItem((tree), (pix)))
#define TDisplayTree_UnlockName(tree, pix) TDisplayTree_UnlockItem((tree), (pix)) 
#define TDisplayTree_LocateName(tree, pix) ((TDisplayName*)TDisplayTree_LocateItem((tree), (pix)))
#define TDisplayTree_UnlocateName(tree, pix) TDisplayTree_UnlocateItem((tree), (pix))

#define TDisplayTree_LockGrad(tree, pix) ((TDisplayGrad*)TDisplayTree_LockItem((tree), (pix)))
#define TDisplayTree_UnlockGrad(tree, pix) TDisplayTree_UnlockItem((tree), (pix)) 
#define TDisplayTree_LocateGrad(tree, pix) ((TDisplayGrad*)TDisplayTree_LocateItem((tree), (pix)))
#define TDisplayTree_UnlocateGrad(tree, pix) TDisplayTree_UnlocateItem((tree), (pix))
#define TDisplayTree_LockFont(tree, pix) ((TDisplayFont*)TDisplayTree_LockItem((tree), (pix)))
#define TDisplayTree_UnlockFont(tree, pix) TDisplayTree_UnlockItem((tree), (pix)) 
#define TDisplayTree_LocateFont(tree, pix) ((TDisplayFont*)TDisplayTree_LocateItem((tree), (pix)))
#define TDisplayTree_UnlocateFont(tree, pix) TDisplayTree_UnlocateItem((tree), (pix))
#define TDisplayTree_LockGlyph(tree, pix) ((TDisplayGlyph*)TDisplayTree_LockItem((tree), (pix)))
#define TDisplayTree_UnlockGlyph(tree, pix) TDisplayTree_UnlockItem((tree), (pix)) 
#define TDisplayTree_LocateGlyph(tree, pix) ((TDisplayGlyph*)TDisplayTree_LocateItem((tree), (pix)))
#define TDisplayTree_UnlocateGlyph(tree, pix) TDisplayTree_UnlocateItem((tree), (pix))
#define TDisplayTree_LockKern(tree, pix) ((TDisplayKern*)TDisplayTree_LockItem((tree), (pix)))
#define TDisplayTree_UnlockKern(tree, pix) TDisplayTree_UnlockItem((tree), (pix)) 
#define TDisplayTree_LocateKern(tree, pix) ((TDisplayKern*)TDisplayTree_LocateItem((tree), (pix)))
#define TDisplayTree_UnlocateKern(tree, pix) TDisplayTree_UnlocateItem((tree), (pix))
#define TDisplayTree_LockDisplayGlyphRef(tree, pix) ((TDisplayGlyphRef*)TDisplayTree_LockItem((tree), (pix)))
#define TDisplayTree_UnlockDisplayGlyphRef(tree, pix) TDisplayTree_UnlockItem((tree), (pix)) 
#define TDisplayTree_LocateDisplayGlyphRef(tree, pix) ((TDisplayGlyphRef*)TDisplayTree_LocateItem((tree), (pix)))
#define TDisplayTree_UnlocateDisplayGlyphRef(tree, pix) TDisplayTree_UnlocateItem((tree), (pix))
#define TDisplayTree_LockDisplayItem(tree, pix) ((TDisplayItem*)TDisplayTree_LockItem((tree), (pix)))
#define TDisplayTree_UnlockDisplayItem(tree, pix) TDisplayTree_UnlockItem((tree), (pix)) 
#define TDisplayTree_LocateDisplayItem(tree, pix) ((TDisplayItem*)TDisplayTree_LocateItem((tree), (pix)))
#define TDisplayTree_UnlocateDisplayItem(tree, pix) TDisplayTree_UnlocateItem((tree), (pix))
#define TDisplayTree_LockText(tree, pix) ((TDisplayText*)TDisplayTree_LockItem((tree), (pix)))
#define TDisplayTree_UnlockText(tree, pix) TDisplayTree_UnlockItem((tree), (pix)) 
#define TDisplayTree_LocateText(tree, pix) ((TDisplayText*)TDisplayTree_LocateItem((tree), (pix)))
#define TDisplayTree_UnlocateText(tree, pix) TDisplayTree_UnlocateItem((tree), (pix))
#define TDisplayTree_LockGraphics(tree, pix) ((TDisplayGraphics*)TDisplayTree_LockItem((tree), (pix)))
#define TDisplayTree_UnlockGraphics(tree, pix) TDisplayTree_UnlockItem((tree), (pix)) 
#define TDisplayTree_LocateGraphics(tree, pix) ((TDisplayGraphics*)TDisplayTree_LocateItem((tree), (pix)))
#define TDisplayTree_UnlocateGraphics(tree, pix) TDisplayTree_UnlocateItem((tree), (pix))


/*
 * TSVGDisplay : facade for rendering engine.
 */

enum {
	SLIM_SVG_DISPLAY_SMOOTH_NONE,
	SLIM_SVG_DISPLAY_SMOOTH_MIDDLE,
	SLIM_SVG_DISPLAY_SMOOTH_ECC,
	SLIM_SVG_DISPLAY_SMOOTHS
};

typedef struct TSVGDisplayClass_ TSVGDisplayClass;
typedef struct TSVGDisplay_      TSVGDisplay;


struct TSVGDisplay_Status_ {
	slim_int    fValidateStart;
	slim_int    fRenderStart;
	slim_int    fNumValidate;
	slim_int    fNumRender;
	slim_int    fNumRenderSkip;
	slim_int    fNumRenderVisit;
	slim_int    fNumRenderDraw;
	slim_int    fNumValidateSkip;
	slim_int    fNumValidateVisit;

	slim_int    fTotalRenderTime;
	slim_int    fTotalRenderCount;
	slim_opaque fUserData;
};
typedef struct TSVGDisplay_Status_ TSVGDisplay_Status;

enum {
	SLIM_SVG_DISPLAY_INSPECT_INIT,
	SLIM_SVG_DISPLAY_INSPECT_TIDY,
	SLIM_SVG_DISPLAY_INSPECT_VALIDATING,
	SLIM_SVG_DISPLAY_INSPECT_VALIDATE_START,
	SLIM_SVG_DISPLAY_INSPECT_VALIDATE_END,
	SLIM_SVG_DISPLAY_INSPECT_VALIDATE_ITEM_DOWN,
	SLIM_SVG_DISPLAY_INSPECT_VALIDATE_ITEM_SKIP,
	SLIM_SVG_DISPLAY_INSPECT_VALIDATE_ITEM_UP,
	SLIM_SVG_DISPLAY_INSPECT_RENDERING,
	SLIM_SVG_DISPLAY_INSPECT_RENDER_START,
	SLIM_SVG_DISPLAY_INSPECT_RENDER_END,
	SLIM_SVG_DISPLAY_INSPECT_RENDER_ITEM_VISIT,
	SLIM_SVG_DISPLAY_INSPECT_RENDER_ITEM_SKIP,
	SLIM_SVG_DISPLAY_INSPECT_RENDER_ITEM_DRAW,
	SLIM_SVG_DISPLAY_INSPECTS
};

typedef void (*TSVGDisplay_InspectProc)(TSVGDisplay* self, slim_int in_type, void* in_p0, void* in_p1);

struct TSVGDisplayClass_ {
	slim_int fCharset;
	TWWWPixelMapClassPool* fPixelMapClasses;
	TSVGTextDraw* fTextDraw;
#ifdef SLIM_CONFIG_DEBUG
	slim_bool fDebugVerbose;
	TSVGDisplay_InspectProc fDebugInspectProc;
#endif
};

struct TSVGDisplay_ {
	TSVGDisplayClass* fClass;
	TSVGTextDrawContext fTextDC;
	TSVGDrawClass     fDrawClass;
	TDisplayTree      fTree;
	slim_pix          fNameList;
	slim_pix          fFontList;
	TFXPTransform     fUserTransform;
	slim_pix          fCurrentFocus;
	slim_int          fSmooth;
#ifdef  SLIM_CONFIG_DEBUG
	TSVGDisplay_Status fDebugStatus;
#endif/*SLIM_CONFIG_DEBUG*/
};

/*
 * implementation
 */
slim_pix TSVGDisplay_NewRootItem(TSVGDisplay* self);
slim_pix TSVGDisplay_NewChildItem(TSVGDisplay* self, slim_pix in_parent, slim_pix in_before, slim_int in_item_type);
slim_pix TSVGDisplay_NewBind(TSVGDisplay* self);
slim_pix TSVGDisplay_NewGraphics(TSVGDisplay* self, slim_pix in_item, slim_int in_graph_type);
slim_pix TSVGDisplay_NewFont(TSVGDisplay* self, TSVGFontInfo* in_info, TSVGFontFaceInfo* in_face, TFXPCodeClass* in_ccls, slim_vhandle in_contstr);
slim_pix TSVGDisplay_NewGrad(TSVGDisplay* self, TGradientInfo* in_info, slim_int in_stop_len);
slim_pix TSVGDisplay_NewGlyph(TSVGDisplay* self, TSVGFontGlyphInfo* in_info, slim_pix in_root);
slim_pix TSVGDisplay_NewKern(TSVGDisplay* self, TSVGFontKernInfo* in_info);
slim_pix TSVGDisplay_NewName(TSVGDisplay* self, slim_char* in_s, slim_int in_len);
void     TSVGDisplay_RemoveName(TSVGDisplay* self, slim_pix in_pix);
slim_pix TSVGDisplay_AppendItem(TSVGDisplay* self, slim_pix in_parent, slim_pix in_before, slim_int in_type);
void TSVGDisplay_ClearItem(TSVGDisplay* self, slim_pix in_item, slim_pix in_parent);
#define  TSVGDisplay_AppendGraphics(self, item, type) TSVGDisplay_NewGraphics((self), (item), (type))

/* bind operation */
void      TSVGDisplay_BindChainItem(TSVGDisplay* self, slim_pix in_bind, slim_pix in_item);
void      TSVGDisplay_BindUnchainItem(TSVGDisplay* self, slim_pix in_item);
void      TSVGDisplay_BindRemoveItems(TSVGDisplay* self, slim_pix in_bind, TRect *out_dirty);
slim_pix  TSVGDisplay_ItemBind(TSVGDisplay* self, slim_pix in_item);
slim_pix  TSVGDisplay_BindFirstItem(TSVGDisplay* self, slim_pix in_bind);
slim_pix  TSVGDisplay_BindNextItem(TSVGDisplay* self, slim_pix in_bind, slim_pix in_item);


slim_pix  TSVGDisplay_FindFont(TSVGDisplay* self, TDisplayScope* in_scope, slim_char* in_family, slim_int in_family_len, slim_fxp in_size, slim_fxp in_size_adjust, slim_byte in_stretch, slim_int in_style, slim_int in_variant, slim_int in_weight);
slim_pix  TSVGDisplay_FontFindGlyph(TSVGDisplay* self, slim_pix in_font, slim_char* in_s, slim_int in_len);
#define   TSVGDisplay_FontFindGlyphCS(self, font, s) TSVGDisplay_FontFindGlyph((self), (font), (s), slim_strlen(s))

/*
 *
 * API
 *
 */
void       SVGDisplay_Initialize(TSVGDisplayClass* in_cls);
void       SVGDisplay_Finalize(TSVGDisplayClass* in_cls);
#define    SVGDisplay_SetCharset(cls, chset) ((cls)->fCharset = (chset))
#define    SVGDisplay_SetPixelMapClasses(cls, pmcls) ((cls)->fPixelMapClasses = (pmcls))
#define    SVGDisplay_SetTextDraw(cls, draw) ((cls)->fTextDraw = (draw))

slim_bool TSVGDisplay_Initialize(TSVGDisplayClass* in_cls, TSVGDisplay* self);
void      TSVGDisplay_Finalize(TSVGDisplay* self);

/* state query */
slim_bool TSVGDisplay_HasContent(TSVGDisplay* self);
slim_bool TSVGDisplay_IsValidated(TSVGDisplay* self);

/* setter */
#define   TSVGDisplay_SetTextDC(self, dc) ((self)->fTextDC = (dc))
void      TSVGDisplay_SetUserTransform(TSVGDisplay* self, TFXPTransform* in_user_trfm);

slim_bool TSVGDisplay_SetSmooth(TSVGDisplay* self, slim_int in_smooth);

/* render related */
void      TSVGDisplay_StateClear(TSVGDisplay* self, TDisplayState* in_state);
slim_bool TSVGDisplay_StateWholeVisited(TSVGDisplay* self, TDisplayState* in_state);
void      TSVGDisplay_StateInvalidateArea(TSVGDisplay* self, TDisplayState* in_state, TRect* in_area);
void      TSVGDisplay_StateInvalidArea(TSVGDisplay* self, TDisplayState* in_state, TRect* out_area);
#define   TSVGDisplay_StateValidating(self, state) (SLIM_DISPLAY_STATE_VALIDATING == (state)->fState)
#define   TSVGDisplay_StateRendering(self, state) (SLIM_DISPLAY_STATE_RENDERING == (state)->fState)
#define   TSVGDisplay_StateNone(self, state) (SLIM_DISPLAY_STATE_NONE == (state)->fState)
void      TSVGDisplay_StartValidate(TSVGDisplay* self, TDisplayState* in_state, slim_int in_width, slim_int in_height);
void      TSVGDisplay_EndValidate(TSVGDisplay* self, TDisplayState* in_state);
void      TSVGDisplay_StartRender(TSVGDisplay* self, TDisplayState* in_state, slim_int in_width, slim_int in_height);
void      TSVGDisplay_EndRender(TSVGDisplay* self, TDisplayState* in_state);
slim_int  TSVGDisplay_Validate(TSVGDisplay* self, TDisplayState* in_state, TStayCookie* in_stay);
slim_int  TSVGDisplay_Render(TSVGDisplay* self, TDisplayState* in_state, TPixelMapView* in_target, slim_int in_target_sz, TStayCookie* in_stay);

/* blocking */
slim_int TSVGDisplay_ValidatePartial(TSVGDisplay *self, slim_pix in_dstart, slim_int in_width, slim_int in_height);
slim_int TSVGDisplay_RenderPartial(TSVGDisplay* self, slim_pix in_dstart, slim_int in_width, slim_int in_height, TPixelMapView* in_target, slim_int in_target_sz, TRect* in_inval);
slim_int TSVGDisplay_ValidateGlyph(TSVGDisplay* self, slim_pix in_dstart, slim_int in_width, slim_int in_height);
slim_int TSVGDisplay_RenderGlyph(TSVGDisplay* self, slim_pix in_dstart, slim_int in_width, slim_int in_height, TPixelMapView* in_target, slim_int in_target_sz, TRect* in_inval);

/* tree item node  creation / deletion / read / write */
slim_pix TSVGDisplay_AppendRootItem(TSVGDisplay* self);
slim_pix TSVGDisplay_AppendScopeItem(TSVGDisplay* self, slim_pix in_parent, slim_pix in_before, TFXPCodeClass* in_ccls, slim_vhandle in_contstr);
slim_pix TSVGDisplay_AppendTranslateItem(TSVGDisplay *self, slim_pix in_parent, slim_pix in_before);
slim_pix TSVGDisplay_AppendViewportItem(TSVGDisplay *self, slim_pix in_parent, slim_pix in_before);
#define  TSVGDisplay_AppendGroupItem(self, parent, before) TSVGDisplay_AppendItem((self), (parent), (before), SLIM_SVG_DISPLAY_ITEM_TYPE_GROUP)
#define  TSVGDisplay_AppendImageItem(self, parent, before) TSVGDisplay_AppendItem((self), (parent), (before), SLIM_SVG_DISPLAY_ITEM_TYPE_IMAGE)
#define  TSVGDisplay_AppendTextItem(self, parent, before) TSVGDisplay_AppendItem((self), (parent), (before), SLIM_SVG_DISPLAY_ITEM_TYPE_TEXT)
#define  TSVGDisplay_AppendGraphicsItem(self, parent, before) TSVGDisplay_AppendItem((self), (parent), (before), SLIM_SVG_DISPLAY_ITEM_TYPE_GRAPHICS)
void     TSVGDisplay_ItemRemove(TSVGDisplay* self, slim_pix in_item);
void     TSVGDisplay_BindRemove(TSVGDisplay *self, slim_pix in_ditem);
void     TSVGDisplay_TidyRemoveAllGlyphRefLists(TSVGDisplay* self, slim_pix in_kern_list);
slim_int TSVGDisplay_NodeType(TSVGDisplay *self, slim_pix in_item);
#define  TSVGDisplay_ItemType(self, item) TSVGDisplay_NodeType((self), (item)) 
slim_bool TSVGDisplay_NodeIsItem(TSVGDisplay *self, slim_pix in_item);
slim_bool TSVGDisplay_NodeIsGraphics(TSVGDisplay *self, slim_pix in_item);
slim_bool TSVGDisplay_NodeIsBind(TSVGDisplay *self, slim_pix in_item);

void     TSVGDisplay_SetItemTranslateXY(TSVGDisplay* self, slim_pix in_item, TFXPQuantity *in_x, TFXPQuantity *in_y);
void     TSVGDisplay_ItemViewport(TSVGDisplay* self, slim_pix in_item, TViewportInfo *out_info);
slim_int TSVGDisplay_RootViewport(TSVGDisplay* self, TViewportInfo *out_info);
void     TSVGDisplay_SetItemViewport(TSVGDisplay* self, slim_pix in_item, TViewportInfo *in_viewport_info);
void     TSVGDisplay_SetItemPAR(TSVGDisplay *self, slim_pix in_dpix, TPreserveAspectRatio* in_par);
void     TSVGDisplay_SetItemPort(TSVGDisplay *self, slim_pix in_dpix, TRectInfo* in_port);
void      TSVGDisplay_SetItemText(TSVGDisplay* self, slim_pix in_item, TTextPosition* in_pos);
void      TSVGDisplay_SetItemTransform(TSVGDisplay *self, slim_pix in_item, TFXPTransform *in_trfm);
slim_bool TSVGDisplay_SetItemCoord(TSVGDisplay* self, slim_pix in_item, TFXPTransform* in_trfm);
void      TSVGDisplay_ItemScreenBound(TSVGDisplay *self, slim_pix in_focus, TRect *out_rect);
void      TSVGDisplay_SetRootTransform(TSVGDisplay* self, slim_pix in_root, TFXPTransform* in_tm);
void      TSVGDisplay_ItemBBox(TSVGDisplay *self, slim_pix in_ditem, TSVGBBoxRect *out_bbox);

/*
 * tree graphics node creation / deletion / read / write 
 * note that pix points the graphics-item holding the display-graphics.
 * pix for display-graphics is never exposed.
 */
#define TSVGDisplay_AppendShapeGraphics(self, in_item) TSVGDisplay_AppendGraphics((self), (in_item), SLIM_SVG_DISPLAY_GR_TYPE_SHAPE)
#define TSVGDisplay_AppendImageGraphics(self, in_item) TSVGDisplay_AppendGraphics((self), (in_item), SLIM_SVG_DISPLAY_GR_TYPE_IMAGE)
#define TSVGDisplay_AppendTextGraphics(self, in_item) TSVGDisplay_AppendGraphics((self), (in_item), SLIM_SVG_DISPLAY_GR_TYPE_TEXT)

void      TSVGDisplay_SetGraphicsShape(TSVGDisplay* self, slim_pix in_item, TFXPCode* in_code);
void      TSVGDisplay_GraphicsShape(TSVGDisplay* self, slim_pix in_item, TFXPCode* out_code);
void      TSVGDisplay_SetGraphicsImage(TSVGDisplay* self, slim_pix in_item, TWWWImage in_image, TRectInfo* in_rect, TRectInfo* in_viewport);
void      TSVGDisplay_SetGraphicsText(TSVGDisplay* self, slim_pix in_item, slim_offlen* in_offlen);

/* other node */
#define  TSVGDisplay_AppendGrad(self, info, stop_len) TSVGDisplay_NewGrad((self), (info), (stop_len))
void     TSVGDisplay_RemoveGrad(TSVGDisplay* self, slim_pix in_pix);
void     TSVGDisplay_SetGradInfo(TSVGDisplay* self, slim_pix in_item, TGradientInfo* in_info);
void     TSVGDisplay_GradInfo(TSVGDisplay* self, slim_pix in_item, TGradientInfo* out_info);
void     TSVGDisplay_SetGradStop(TSVGDisplay* self, slim_pix in_item, slim_int in_index, TColor in_color, slim_opacity in_opacity, slim_fxp_h in_offset);
void     TSVGDisplay_GradStop(TSVGDisplay* self, slim_pix in_item, slim_int in_index, TColor* out_color, slim_opacity *out_opacity, slim_fxp_h *out_offset);
slim_int TSVGDisplay_GradStopLen(TSVGDisplay* self, slim_pix in_item);

slim_pix TSVGDisplay_AppendFont(TSVGDisplay* self, TSVGFontInfo* in_info, TSVGFontFaceInfo* in_face, TFXPCodeClass* in_ccls, slim_vhandle in_contstr);
slim_pix TSVGDisplay_AppendGlyph(TSVGDisplay* self, slim_pix in_parent, TSVGFontGlyphInfo* in_info, slim_pix in_root);
slim_pix TSVGDisplay_AppendKern(TSVGDisplay* self, slim_pix in_parent, TSVGFontKernInfo* in_info);

/* style read/write */
slim_bool TSVGDisplay_SetDefaultStyle(TSVGDisplay* self, slim_pix in_ditem);
void      TSVGDisplay_StartStyleRead(TSVGDisplay* self, slim_pix in_ditem, TDisplayStyleReader* out_reader);
void      TSVGDisplay_EndStyleRead(TSVGDisplay* self, slim_pix in_ditem, TDisplayStyleReader* out_reader);
void      TSVGDisplay_StartStyleWrite(TSVGDisplay* self, slim_pix in_ditem, TDisplayStyleWriter* out_writer);
slim_bool TSVGDisplay_EndStyleWrite(TSVGDisplay* self, slim_pix in_ditem, TDisplayStyleWriter* in_writer);

/* validity notification */
void      TSVGDisplay_PropagateChange(TSVGDisplay* self, slim_pix in_ditem);
void      TSVGDisplay_ItemSetInvalid(TSVGDisplay* self, slim_pix in_ditem, slim_word in_flg);

/* item tree traversal */
#define  TSVGDisplay_RootItem(self) TDisplayTree_Root(&((self)->fTree))
#define  TSVGDisplay_ParentItem(self, pix) TDisplayTree_Parent(&((self)->fTree), (pix))
#define  TSVGDisplay_FirstChildItem(self, pix) TDisplayTree_FirstChild(&((self)->fTree), (pix))
#define  TSVGDisplay_LastChildItem(self, pix) TDisplayTree_LastChild(&((self)->fTree), (pix))
#define  TSVGDisplay_NextItem(self, pix) TDisplayTree_Next(&((self)->fTree), (pix))
slim_pix TSVGDisplay_FindAscent(TSVGDisplay* self, slim_pix in_item, slim_int in_type);
slim_pix TSVGDisplay_FirstViewportItem(TSVGDisplay *self, slim_pix in_dpix);

/* debug utility */

#ifdef SLIM_CONFIG_DEBUG /* for debug */
void     TSVGDisplay_SetDebugBoundName(TSVGDisplay* self, slim_pix in_ditem, slim_split_ss* in_name);
void     TSVGDisplay_DebugBoundName(TSVGDisplay* self, slim_pix in_ditem, slim_split_ss* out_name);
#else
#define  TSVGDisplay_SetDebugBoundName(self, ditem, name) ((void*)0)
#define  TSVGDisplay_DebugBoundName(self, ditem, name) ((void*)0)
#endif

/* publish just for testing */
void TSVGDisplay_ItemLocalTransform(TSVGDisplay *self, slim_pix in_item_pix, TFXPTransform *out_trfm);
void TSVGDisplay_ItemViewTransform(TSVGDisplay *self, slim_pix in_item_pix, TFXPTransform *out_trfm);

/* Listener */
void       TSVGDisplay_ItemSetListener(TSVGDisplay *self, slim_pix in_ditem, slim_pix in_lsn);
slim_pix   TSVGDisplay_ItemListener(TSVGDisplay *self, slim_pix in_ditem);

/* anchor related operations */
slim_pix   TSVGDisplay_CurrentFocus(TSVGDisplay *self);
void       TSVGDisplay_SetCurrentFocus(TSVGDisplay *self, slim_pix in_focus);
slim_pix   TSVGDisplay_FirstFocus(TSVGDisplay *self);
slim_pix   TSVGDisplay_NextFocus(TSVGDisplay *self, slim_pix in_focus);
slim_pix   TSVGDisplay_PrevFocus(TSVGDisplay *self, slim_pix in_focus);
slim_pix   TSVGDisplay_AscentFocus(TSVGDisplay *self, slim_pix in_focus);
slim_bool  TSVGDisplay_IsFocusable(TSVGDisplay *self, slim_pix in_pix);

/* pointer listner related oprations */
slim_bool TSVGDisplay_HasAncestorTranslateItem(TSVGDisplay *self, slim_pix in_ditem);
slim_bool TSVGDisplay_HasAncestorImageItem(TSVGDisplay *self, slim_pix in_ditem);

#endif /* SLIM_CONFIG_USE_SVG */

SLIM_END_C_LINKAGE

#endif/*SLIM_WWW_SVG_DISPLAY_H_PRIVATE*/
