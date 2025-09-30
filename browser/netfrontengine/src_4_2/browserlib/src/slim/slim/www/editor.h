/*
	editor.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_EDITOR_H
#define SLIM_WWW_EDITOR_H

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_POINTER_MEMNODE
struct TEditorTree_ {
	TPtrTree fBase;
};
typedef TPtrTreeTraverse TPageEditorTraverse;
typedef TPtrVarBag TEditorStyleExVarBag;
#else
struct TEditorTree_ {
	TTree fBase;
};
typedef TTreeTraverse TPageEditorTraverse;
typedef TVarBag TEditorStyleExVarBag;
#endif

typedef struct TEditorTree_ TEditorTree;

/* declare */
typedef struct TEditorReplacedInfo_ TEditorReplacedInfo;

/* EditorCaretPos */

struct TEditorCaretPos_ {
	slim_pix fPix;
	slim_int fOffset;
};
typedef struct TEditorCaretPos_ TEditorCaretPos;

/* EditorElementPos */

struct TEditorElementPos_ {
	slim_pix fPix;
	slim_int fDir;
	slim_int fOffset;
};
typedef struct TEditorElementPos_ TEditorElementPos;

/*
 * EditorSelection
 */
struct TEditorSelection_ {
	TEditorElementPos fHead, fTail;
};
typedef struct TEditorSelection_ TEditorSelection;

/*
 * EditorCompactStylePref
 */
struct TEditorCompactStylePref_ {
	slim_int fMarkerPadding;
	slim_int fNoneListItemMargin, fNoneListItemMarginDenom, fNoneListItemMarginUnit;
	slim_int fSymbolListItemMargin, fSymbolListItemMarginDenom, fSymbolListItemMarginUnit;
	slim_int fNumericListItemMargin, fNumericListItemMarginDenom, fNumericListItemMarginUnit;
};
typedef struct TEditorCompactStylePref_ TEditorCompactStylePref;

/*
 * PageEditor
 */

#ifdef SLIM_CONFIG_USE_CANVAS
#define SLIM_EDITOR_DEFAULT_CANVAS_WIDTH	300
#define SLIM_EDITOR_DEFAULT_CANVAS_HEIGHT	150
#define SLIM_EDITOR_MAX_CANVAS_SIZE			1000

#endif /* SLIM_CONFIG_USE_CANVAS */

#define SLIM_EDITOR_FLAG_NO_MOUSE_MOVE			0x00000001	/* convert mouse down -> mouse over, mouse up -> mouse out */
#define SLIM_EDITOR_FLAG_NO_POINTING_DEVICE		0x00000002	/* convert on focus -> mouse over, on blur -> mouse out */
#define SLIM_EDITOR_FLAG_RESTRICT_FOCUSBLUR		0x00000004	/* inhibit JS focus() or blur() methods in on focus or on blur */
#define SLIM_EDITOR_FLAG_PD_MASK				0x0000000F

#define SLIM_EDITOR_FLAG_DISABLE_SMARTLISTITEMMARGIN	0x00000010
#define SLIM_EDITOR_FLAG_ANCHORSTR_WITH_IMGALT			0x00000020
#define SLIM_EDITOR_FLAG_HTMLQUIRKSMODE					0x00000040
#define SLIM_EDITOR_FLAG_DEBUG_RANDOMBGCOLOR			0x00000080
#define SLIM_EDITOR_FLAG_DISABLE_SKIP_REFORMAT			0x80000000

enum {
	SLIM_EDITOR_STYLE_EX_BLOCK,
	SLIM_EDITOR_STYLE_EX_BLOCK_DISPLAY,
	SLIM_EDITOR_STYLE_EX_INLINE,
	SLIM_EDITOR_STYLE_EX_INLINE_DISPLAY,
	SLIM_EDITOR_STYLE_EX_TCELL,
	SLIM_EDITOR_STYLE_EX_TCELL_DISPLAY,
	SLIM_EDITOR_STYLE_EXS
};

struct TPageEditorClass_ {
	TNSPlugin *fNSPlugin;
	TEditorCompactStylePref *fCompactStylePref;
	slim_int fFlag;
	slim_int fMouseDragThreshold;
	void *fDefStyleEx[SLIM_EDITOR_STYLE_EXS];
	void (*fGetFocusColor)(TPageEditor *self, slim_pix in_inline_pix, TColor *out_text_color, TColor *out_bg_color);
	void (*fGetSelectedTextColor)(TPageEditor *self, slim_pix in_inline_pix, TColor *out_text_color, TColor *out_bg_color);
	slim_bool (*fComputeCurrentInputStyleProc)(TPageEditor *self, slim_pix in_element_pix);
	slim_int (*fGetCursorContextShapeProc)(TPageEditor *self, slim_pix in_element_pix, slim_pix in_box_pix, TAWSEvent *in_aws_event, TPageEvent *in_page_event);
	void (*fContBlockSizeOfFixedProc)(TPageEditor *self, slim_int *out_width, slim_int *out_height);
	void (*fAdjustBoxTypeStyleProc)(TPageEditor *self, slim_int *inout_display, slim_int *inout_position, slim_int *inout_flottante, slim_int *inout_overflow_x, slim_int *inout_overflow_y, slim_int *inout_overflow_style, slim_bool in_is_replaced);
	slim_int (*fReadElementStyleVisibilityProc)(TPageEditor *self, slim_pix in_element_pix, TElementStyleReader *in_reader);
	void (*fPreAdjustImageSize)(TPageEditor *self, TEditorReplacedInfo *inout_arg);
	void (*fPostAdjustImageSize)(TPageEditor *self, TEditorReplacedInfo *inout_arg);
	slim_int fMaxStayTimeFG, fMaxStayTimeBG;
#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL
	slim_int fDrawDelayPeriod;
#endif

	/* UI event handling */
	slim_opaque fUIEventHandler;
	slim_bool (*fEventDefaultActionProc)(TPageEditor *self, TPageEvent *in_event, slim_pix in_input_pix, slim_pix in_plugin_pix);

	slim_int fDefaultIFrameWidth, fDefaultIFrameHeight;
	slim_int fDefaultEmbedWidth, fDefaultEmbedHeight;
	/* for table */
	slim_int fMinTableScaleThreshold;
	/* for ContentString */
	slim_int fTabWidth;
#ifdef SLIM_CONFIG_USE_CANVAS
	/* for canvas */
	slim_int fDefaultCanvasWidth, fDefaultCanvasHeight;
#endif /* SLIM_CONFIG_USE_CANVAS */
};
typedef struct TPageEditorClass_ TPageEditorClass;

#define SLIM_PARAFMTCTX_IMPLICIT_BREAK			0x00000001
#define SLIM_PARAFMTCTX_NOWRAP					0x00000002
#define SLIM_PARAFMTCTX_MORE_BREAKABLE_BORDER	0x00000004
#define SLIM_PARAFMTCTX_BREAK_LONG_WORD			0x00000008

struct TEditorParaFormatProgress_ {
	slim_int fParaFormatProgressFlag;
	slim_int fMinLeft, fMaxRight;
	slim_int fMaxMarginRight;
	slim_int fRectWidth;
	slim_int fParaTop, fParaBottom;
	slim_int fLetterSpacing, fStyleWordSpacing;
	slim_int fClear;
#ifdef SLIM_CONFIG_USE_BIDI
	TBiDiContext fBiDiContext;
#endif
};
typedef struct TEditorParaFormatProgress_ TEditorParaFormatProgress;

#define SLIM_EDITORCTX_EVENIMAGEHEIGHT			0x00000001	/* for table layout */
#define SLIM_EDITORCTX_NEEDPARTIALFORMAT		0x00000002
#define SLIM_EDITORCTX_NEEDREFORMAT				0x00000004
#define SLIM_EDITORCTX_DIRTY					0x00000008
#define SLIM_EDITORCTX_MEASUREDIRTY				0x00000010

struct TEditorFormatCtx_ {
	slim_int fFormatFlag;
	TTreeTraverse fAppendedFormatTrav;
	slim_pix fNextPixInParagraph;
	TEditorParaFormatProgress fParaFormatProgress;
	slim_int fSizeFixedImageMinY;
	slim_pix fTopTablePix;
	TTreeTraverse fMeasureTableTrav;
	slim_int fTableImageHeightNumer, fTableImageHeightDenom; /* for table layout */
	slim_int fTCellMinWidth;
	slim_pix fClmnRndrngWidthCheckedFbPix;
};
typedef struct TEditorFormatCtx_ TEditorFormatCtx;

#define SLIM_EDITOR_FRAMESET_APPEAR			0x00000001
#define SLIM_EDITOR_MULTILAYERHINT			0x00000002
#define SLIM_EDITOR_FLAG_MODE_IMAGESELECT	0x00000004
#define SLIM_EDITOR_MOUSEDRAGGING			0x00000008
#define SLIM_EDITOR_APPENDFINISHED			0x00000020
#define SLIM_EDITOR_FORMATAPPENDEDDONE		0x00000040
#define SLIM_EDITOR_INHIBIT_FORMAT_FRAMESET	0x00000080
#define SLIM_EDITOR_DRAWING					0x00000100
#define SLIM_EDITOR_INHIBIT_FORMAT_PROGRESS	0x00000200
#define SLIM_EDITOR_MEASURING_TABLE			0x00000400
#define SLIM_EDITOR_NEEDCHECKCONTEXT		0x00000800
#define SLIM_EDITOR_DEBUG_DRAWBORDER		0x00001000
#define SLIM_EDITOR_ROOTISPREPARED			0x00002000
#define SLIM_EDITOR_HTMLQUIRKSMODE			0x00004000
#define SLIM_EDITOR_FULLSTANDARDSMODE		0x00008000
#define SLIM_EDITOR_TABLECELLHINT			0x00010000
#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL
#define SLIM_EDITOR_DRAW_DELAYED			0x00020000
#endif
#define SLIM_EDITOR_REPLACE_REDRAW			0x00040000
#define SLIM_EDITOR_REPLACE_REPOSITION		0x00080000
#define SLIM_EDITOR_MOUSEDOWNPASSED			0x00100000
#define SLIM_EDITOR_BLOCK_REPOSITION		0x00200000
#define SLIM_EDITOR_DISABLE_SKIP_REFORMAT	0x80000000

#define SLIM_CONFIG_EDITOR_STYLE_EX_HASH_SIZE	23
struct TPageEditor_ {
	TEditorTree fTree;
	TPageEditorClass *fClass;
	slim_int fEditorFlag;
	TNetDoc *fNetDoc;
	TBrowserPane *fPane;
	TAWSPane fAWSPane;
	TAWSInterface *fAWSInterface;
	slim_pix fElementRoot;
	slim_pix fContextRoot;
	slim_pix fFirstScroll;
	struct TPageLayout_ *fPageLayout;
	TPageDepot *fPageDepot;
	slim_pix fFocusedPluginPix;
	slim_pix fNextClickEventElementPix; /* element pix for the next click event after mouseup event */
	slim_pix fLastMouseDownPix;	/* element pix where the last mose down event occurred */
	slim_pix fLastMouseMovePix;	/* element pix where the last mose move event occurred */
	slim_pix fOmitDrawBGBoxPix;
#ifdef STB_PATCHES_CANCELED_EVENT_FIX
	TPageEvent *fCanceledEvent;
#endif /*f STB_PATCHES_CANCELED_EVENT_FIX */
	TEditorSelection fCurrentSelection;

	slim_pix fCursorPageInputPix;
	slim_pix fCursorPluginPix;
	slim_int fCursorContextShape;
	slim_opaque fCursorContextAux;

	slim_pix fFormattingContext;
	slim_int fDirtyContexts;
	TEditorFormatCtx fFormatCtx;

#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL
	/* draw optimization */
	slim_int fLastDrawTime;
#endif

	/* for style ex hash */
	TEditorStyleExVarBag fVarBag;
	THash fHash;
	slim_opaque fHashTable[SLIM_CONFIG_EDITOR_STYLE_EX_HASH_SIZE];

	slim_int fColumnRenderingResizedWidth;

#ifdef SLIM_CONFIG_DEBUG
	slim_int *fItemCount;
#endif	
	TContentString fContentString;
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE
	slim_bool fImageDocodeDone; /* beirong_nds */
#endif /* ASE_SLIM_CONFIG_USE_DRAWATONCE */
#ifdef STB_PATCHES_ONCHANGE
	slim_bool fFiredOnChangeByTextInput;
#endif /*STB_PATCHES_ONCHANGE*/
};

#ifdef SLIM_CONFIG_POINTER_MEMNODE
#define TPageEditor_ItemTypeID(self,in_pix) (((TEditorItem*)(in_pix))->uObject.fType->fID)
#define TPageEditor_ItemVariantFlag(self,in_pix) (((TEditorItem*)(in_pix))->uObject.fType->fVariantFlag)
#define TPageEditor_ElementBoxTypeID(self,in_pix) TPageEditor_ItemTypeID((self),(((TEditorItem_Element*)(in_pix))->fBox))
#define TPageEditor_ElementBoxPix(self,in_pix) (((TEditorItem_Element*)(in_pix))->fBox)
#define TPageEditor_ElementBindType(self,in_pix) (((TEditorItem_Element*)(in_pix))->fBindType)
#endif

/* for insert */

struct TEditorBeforeThis_ {
	slim_pix fElementPix; /* element or textnode */
	slim_pix fPartialBlockPix;
	slim_pix fBoxPix;
#ifdef CORE_BUG_PIERIS_214395
	slim_bool fIsBefore; /* for add TEditorItem_(Float/Block/Inline)Context */
#endif /* CORE_BUG_PIERIS_214395 */

};
typedef struct TEditorBeforeThis_ TEditorBeforeThis;

/*
 * FormatState
 */
enum {
	SLIM_EDITOR_FORMAT_RESIZED,
	SLIM_EDITOR_FORMAT_APPENDED,
	SLIM_EDITOR_FORMAT_STYLECHANGED,
	SLIM_EDITOR_FORMAT_MODES
};

struct TEditorFormatState_ {
	slim_int fMode;
	slim_int fParaLeft, fParaRight;
	slim_int fParaTop, fParaBottom;
	slim_int fFormatParaTimeout;
	slim_bool fNeedDraw;
	slim_bool fNeedRemand;
#ifdef SLIM_CONFIG_DEBUG
	slim_int fDebugFormatCount, fDebugSkipCount;
#endif
};
typedef struct TEditorFormatState_ TEditorFormatState;

/*
 * style
 */

#define SLIM_EDITORSTYLE_MEMBER_BGIMAGEBLOCK				\
	slim_int fBackgroundAttachment;							\
	slim_pix fBackgroundImage;								\
	slim_int fBackgroundPosition[SLIM_STYLE_AXES];			\
	slim_int fBackgroundPositionUnit[SLIM_STYLE_AXES];		\
	slim_int fBackgroundRepeat;

#define SLIM_EDITORITEM_BGIMAGEBLOCK(item) ((TEditorStyle_BGImageBlock*)(&(item)->fBackgroundAttachment))
	/* first member of TEditorStyle_BGImageBlock */

struct TEditorStyle_BGImageBlock_ {
	SLIM_EDITORSTYLE_MEMBER_BGIMAGEBLOCK
};
typedef struct TEditorStyle_BGImageBlock_ TEditorStyle_BGImageBlock;

struct TEditorStyle_Ex_ {
	slim_opaque fHashNext;	/* control info for hash */
	slim_int fUseCount;		/* control info for hash */
	slim_int fHash;			/* control info for hash */
	slim_int fType;			/* SLIM_EDITOR_STYLE_EX_xxxx */
};
typedef struct TEditorStyle_Ex_ TEditorStyle_Ex;

#if 0	/* reserved for future use */
struct TEditorStyle_Inline_ {
};
typedef struct TEditorStyle_Inline_ TEditorStyle_Inline;
#endif

struct TEditorStyle_InlineEx_ {
	TEditorStyle_Ex fBase;
	TAWSFont fAWSFont;
	slim_int fLineHeight;
	slim_pix fPageFont;
	slim_int fAscent, fDescent;
	slim_int fV;
	slim_int fVerticalAlignEnum;
	slim_int fVerticalAlignPx;
	slim_int fMargin[SLIM_STYLE_EDGES];
	slim_int fBorderWidth[SLIM_STYLE_EDGES];
	slim_int fPadding[SLIM_STYLE_EDGES];
	slim_int fWhiteSpace;
	slim_int fLetterSpacing, fWordSpacing;
	slim_int fWidth, fHeight;	/* used only by replaced inline elements */
	slim_int fRelX, fRelY;
	slim_int fDirection, fUnicodeBidi;
	slim_int fTextTransform;
};
typedef struct TEditorStyle_InlineEx_ TEditorStyle_InlineEx;

struct TEditorStyle_InlineDisplay_ {
	TColor fColor;
	TColor fUnderlineColor;
	slim_word fTextDecor;
};
typedef struct TEditorStyle_InlineDisplay_ TEditorStyle_InlineDisplay;

struct TEditorStyle_InlineDisplayEx_ {
	TEditorStyle_Ex fBase;
	SLIM_EDITORSTYLE_MEMBER_BGIMAGEBLOCK
	TColor fBackgroundColor;
	TColor fBorderColor[SLIM_STYLE_EDGES];
	slim_int fBorderStyle[SLIM_STYLE_EDGES];
	TColor fOverlineColor, fLineThroughColor;
	TColor fOpaqueBGColor;
	slim_int fVisibility;
	TColor fOutlineColor;
	slim_int fOutlineStyle;
	slim_int fOutlineWidth;
	slim_int fOutlineOffset;
};
typedef struct TEditorStyle_InlineDisplayEx_ TEditorStyle_InlineDisplayEx;

struct TEditorStyle_Block_ {
	slim_int fWidth;
	slim_int fMargin[SLIM_STYLE_EDGES];
};
typedef struct TEditorStyle_Block_ TEditorStyle_Block;

struct TEditorStyle_BlockEx_ {
	TEditorStyle_Ex fBase;
	slim_int fBorderWidth[SLIM_STYLE_EDGES];
	slim_int fPadding[SLIM_STYLE_EDGES];
	slim_int fClear;
	slim_int fTextAlign;
	slim_int fTextIndent;
	slim_int fHeight;
	slim_int fOriginHeight;
	slim_int fMaxWidth, fMinWidth;
	slim_int fMaxHeight, fMinHeight;
	slim_int fRelX, fRelY;
};
typedef struct TEditorStyle_BlockEx_ TEditorStyle_BlockEx;

#if 0	/* reserved for future use */
struct TEditorStyle_BlockDisplay_ {
};
typedef struct TEditorStyle_BlockDisplay_ TEditorStyle_BlockDisplay;
#endif

struct TEditorStyle_BlockDisplayEx_ {
	TEditorStyle_Ex fBase;
	SLIM_EDITORSTYLE_MEMBER_BGIMAGEBLOCK
	TColor fBackgroundColor;
	TColor fBorderColor[SLIM_STYLE_EDGES];
	slim_int fBorderStyle[SLIM_STYLE_EDGES];
	slim_int fClip[SLIM_STYLE_EDGES];
	slim_int fVisibility;
	TColor fOutlineColor;
	slim_int fOutlineStyle;
	slim_int fOutlineWidth;
	slim_int fOutlineOffset;
};
typedef struct TEditorStyle_BlockDisplayEx_ TEditorStyle_BlockDisplayEx;

struct TEditorStyle_Table_ {
	slim_int fWidth, fWidthIsAuto, fHeight;
	slim_int fBorderWidth[SLIM_STYLE_EDGES];
	slim_int fPadding[SLIM_STYLE_EDGES];
	slim_int fHSpacing, fVSpacing;
	slim_int fBorderCollapse;
	slim_int fTableAlign;
	slim_int fFrame;
	slim_int fRules;
	slim_int fTableLayout;
};
typedef struct TEditorStyle_Table_ TEditorStyle_Table;

struct TEditorStyle_TableDisplay_ {
	SLIM_EDITORSTYLE_MEMBER_BGIMAGEBLOCK
	TColor fBorderColor[SLIM_STYLE_EDGES];
	slim_int fBorderStyle[SLIM_STYLE_EDGES];
	TColor fBackgroundColor;
	slim_int fVisibility;
	TColor fOutlineColor;
	slim_int fOutlineStyle;
	slim_int fOutlineWidth;
	slim_int fOutlineOffset;
};
typedef struct TEditorStyle_TableDisplay_ TEditorStyle_TableDisplay;

struct TEditorStyle_TCaption_ {
	slim_int fWidth, fHeight;
	slim_int fCaptionSide;
	slim_int fTextAlign;
	slim_int fBorderWidth[SLIM_STYLE_EDGES];
	slim_int fPadding[SLIM_STYLE_EDGES];
	slim_int fMargin[SLIM_STYLE_EDGES];
};
typedef struct TEditorStyle_TCaption_ TEditorStyle_TCaption;

struct TEditorStyle_TCaptionDisplay_ {
	SLIM_EDITORSTYLE_MEMBER_BGIMAGEBLOCK
	TColor fBorderColor[SLIM_STYLE_EDGES];
	slim_int fBorderStyle[SLIM_STYLE_EDGES];
	TColor fBackgroundColor;
	slim_int fVisibility;
	TColor fOutlineColor;
	slim_int fOutlineStyle;
	slim_int fOutlineWidth;
	slim_int fOutlineOffset;
};
typedef struct TEditorStyle_TCaptionDisplay_ TEditorStyle_TCaptionDisplay;

struct TEditorStyle_TCell_ {
	slim_int fWidth, fHeight;
};
typedef struct TEditorStyle_TCell_ TEditorStyle_TCell;

struct TEditorStyle_TCellEx_ {
	TEditorStyle_Ex fBase;
	slim_int fVerticalAlign;
	slim_int fBorderWidth[SLIM_STYLE_EDGES];
	slim_int fPadding[SLIM_STYLE_EDGES];
};
typedef struct TEditorStyle_TCellEx_ TEditorStyle_TCellEx;

#if 0
struct TEditorStyle_TCellDisplay_ {
};
typedef struct TEditorStyle_TCellDisplay_ TEditorStyle_TCellDisplay;
#endif

struct TEditorStyle_TCellDisplayEx_ {
	TEditorStyle_Ex fBase;
	SLIM_EDITORSTYLE_MEMBER_BGIMAGEBLOCK
	TColor fBackgroundColor;
	TColor fBorderColor[SLIM_STYLE_EDGES];
	slim_int fBorderStyle[SLIM_STYLE_EDGES];
	slim_int fVisibility;
	TColor fOutlineColor;
	slim_int fOutlineStyle;
	slim_int fOutlineWidth;
	slim_int fOutlineOffset;
};
typedef struct TEditorStyle_TCellDisplayEx_ TEditorStyle_TCellDisplayEx;

/*               */
/* block related */
/*               */

struct TEditorBlockInfoEx_ {
	slim_int fOverhangWidth, fUnderhangWidth;
	slim_int fOverhangHeight, fUnderhangHeight;
};
typedef struct TEditorBlockInfoEx_ TEditorBlockInfoEx;

/*               */
/* table related */
/*               */

struct TEditorTableInfo_ {
	slim_int fRows, fCols, fCaps;
#ifdef SLIM_CONFIG_USE_BORDERSPACING_FIX
	slim_int fAnonymousCols;
#endif
	slim_handle fCellArray;
	slim_handle fColArray;
	slim_handle fRowArray;
	slim_handle fCaptionArray;
	slim_int fFitWidth;
	slim_int fMinWidth, fMaxWidth;
	slim_int fRectWidthEx[SLIM_STYLE_EDGES];
	slim_int fBoundWidthEx[SLIM_STYLE_EDGES];
};
typedef struct TEditorTableInfo_ TEditorTableInfo;

#define SLIM_EDITOR_TCELL_USED							0x00000001
#define SLIM_EDITOR_TCELL_EMPTY							0x00000002
#define SLIM_EDITOR_TCELL_WRAP							0x00000004

struct TEditorTCellInfo_ {
	slim_int fCellFlag;
	slim_pix fCellBox;
	slim_int fRowSpan, fColSpan;
	slim_int fFitWidthBP;
	slim_int fMinWidthBP, fMaxWidthBP;	/* min/max widths including border and padding */
	slim_int fUpperWidthBP;
	slim_int fPxWidth;
	slim_int fPerWidth;
	slim_int fActMaxWidthBP;
	slim_int fHeight, fPerHeight;
	slim_int fBorderWidthEx[SLIM_STYLE_EDGES];
	slim_int fBorderStyle[SLIM_STYLE_EDGES];
	slim_pix fBorderPix[SLIM_STYLE_EDGES];
	slim_int fFirstLineHeight;
	slim_int fSplitY;
};
typedef struct TEditorTCellInfo_ TEditorTCellInfo;

#define SLIM_EDITOR_TCOL_WRAP 0x00000001

struct TEditorTColInfo_ {
	slim_int fColFlag;
	slim_int fNextRow;
	TEditorTCellInfo *fCellInfo; /* temporal use */
	slim_pix fColGroupBox;
	slim_pix fColBox;
	slim_int fFitWidth;
	slim_int fMinWidth, fMaxWidth, fUpperWidth;
	slim_int fMdlWidth;
	slim_int fPxWidth;
	slim_int fPerWidth, fCalcPerWidth;
	slim_int fMultiWidth;
	slim_int fActMaxWidth;
	slim_int fTmpWidth;
};
typedef struct TEditorTColInfo_ TEditorTColInfo;

#define SLIM_EDITOR_TROW_HEIGHT_SOLID		0x00000001
#define SLIM_EDITOR_TROW_UNEXPECTED_SPLIT	0x00000002

struct TEditorTRowInfo_ {
	slim_int fRowFlag;
	slim_pix fRowBox;
	slim_int fHeight, fPerHeight;
	slim_int fMaxFirstLineHeight;
};
typedef struct TEditorTRowInfo_ TEditorTRowInfo;

struct TEditorTCaptionInfo_ {
	slim_pix fCaptionPix;
	slim_int fFitWidth;
	slim_int fMinWidth, fMaxWidth, fUpperWidth;
};
typedef struct TEditorTCaptionInfo_ TEditorTCaptionInfo;

struct TEditorTableState_ {
	TEditorTableInfo *fTableInfo;
	slim_int fCurRow, fCurCol;	/* index of <td> or <th> */
	slim_int fCurColGroup;	/* index of <col> or <colgroup> */
	TEditorTCellInfo *fCellArray;
	TEditorTCellInfo *fCurCell;
	TEditorTColInfo *fColArray;
	TEditorTRowInfo *fRowArray;
	TEditorTCaptionInfo *fCaptionArray;
	TEditorTCaptionInfo *fCurCaption;
};
typedef struct TEditorTableState_ TEditorTableState;

struct TPageTableAttr_ {
	slim_int fFrame;
	slim_int fRules;
};
typedef struct TPageTableAttr_ TPageTableAttr;

struct TPageTBodyAttr_ {
	slim_int fDummy;
};
typedef struct TPageTBodyAttr_ TPageTBodyAttr;

struct TPageTRowAttr_ {
	slim_int fDummy;
};
typedef struct TPageTRowAttr_ TPageTRowAttr;

struct TPageTCellAttr_ {
	slim_int fRowSpan, fColSpan;
	slim_bool fNoWrap;
};
typedef struct TPageTCellAttr_ TPageTCellAttr;

struct TPageTCaptionAttr_ {
	slim_bool fImplicitCaption;
};
typedef struct TPageTCaptionAttr_ TPageTCaptionAttr;

/*                   */
/* paragraph related */
/*                   */

struct TEditorParagraphInfoEx_ {
	slim_int fOverhangWidth, fUnderhangWidth;
	slim_int fOverhangHeight, fUnderhangHeight;
	slim_int fMaxLineOverhangHeight, fMaxLineUnderhangHeight;
};
typedef struct TEditorParagraphInfoEx_ TEditorParagraphInfoEx;

/*                             */
/* block and paragraph related */
/*                             */
struct TEditorItemHangArg_ {
	slim_int fPrevOverhangWidth, fPrevUnderhangWidth;
	slim_int fPrevOverhangHeight, fPrevUnderhangHeight;
	slim_bool fOverhangWidthDecreased, fUnderhangWidthDecreased;
	slim_bool fOverhangHeightDecreased, fUnderhangHeightDecreased;
};
typedef struct TEditorItemHangArg_ TEditorItemHangArg;

/*                          */
/* replaced element related */
/*                          */
struct TEditorReplacedLength_ {
	slim_int fValue;
	slim_int fUnit;
};
typedef struct TEditorReplacedLength_ TEditorReplacedLength;

struct TEditorReplacedInfo_ {
	TEditorReplacedLength fWidth;
	TEditorReplacedLength fHeight;
	TEditorReplacedLength fMinWidth;
	TEditorReplacedLength fMinHeight;
	TEditorReplacedLength fMaxWidth;
	TEditorReplacedLength fMaxHeight;
	slim_int fIntrinsicWidth;
	slim_int fIntrinsicHeight;
	slim_int fContainingWidth;
	slim_int fContainingHeight;
	slim_bool fSpecifiedWidthIsZero;
	slim_bool fSpecifiedHeightIsZero;
	slim_bool fKeepAspect;
};

/*                  */
/* page editor item */
/*                  */

enum {
	SLIM_EDITOR_TYPEID_NONE = -1,
	SLIM_EDITOR_TYPEID_ROOT = 0,
	SLIM_EDITOR_TYPEID_ELEMENT,
	SLIM_EDITOR_TYPEID_TEXTNODE,
	SLIM_EDITOR_TYPEID_CONTEXT,
	SLIM_EDITOR_TYPEID_FLOATCONTEXT,
	SLIM_EDITOR_TYPEID_BLOCKCONTEXT,
	SLIM_EDITOR_TYPEID_INLINECONTEXT,
	SLIM_EDITOR_TYPEID_FRAMESET,
	SLIM_EDITOR_TYPEID_FRAME,
	SLIM_EDITOR_TYPEID_IFRAME,
	SLIM_EDITOR_TYPEID_FLOATBASE,
	SLIM_EDITOR_TYPEID_FLOATROOT,
	SLIM_EDITOR_TYPEID_FLOATBAND,
	SLIM_EDITOR_TYPEID_BLOCK,
	SLIM_EDITOR_TYPEID_TABLE,
	SLIM_EDITOR_TYPEID_TCAPTION,
	SLIM_EDITOR_TYPEID_TBODY,
	SLIM_EDITOR_TYPEID_TROW,
	SLIM_EDITOR_TYPEID_TCELL,
	SLIM_EDITOR_TYPEID_TCOL,
	SLIM_EDITOR_TYPEID_TCOLGROUP,
	SLIM_EDITOR_TYPEID_PARAGRAPH,
	SLIM_EDITOR_TYPEID_INLINE,
	SLIM_EDITOR_TYPEID_TEXT,
	SLIM_EDITOR_TYPEID_TRANSFORMEDTEXT,
	SLIM_EDITOR_TYPEID_TEXTFRAGMENT,
	SLIM_EDITOR_TYPEID_TEXTFRAGMENT_EDITOR,
	SLIM_EDITOR_TYPEID_IMAGE,
	SLIM_EDITOR_TYPEID_CANVAS,
	SLIM_EDITOR_TYPEID_INPUT,
	SLIM_EDITOR_TYPEID_PROGRESS,
	SLIM_EDITOR_TYPEID_EMBED,
	SLIM_EDITOR_TYPEID_FLOATMARK,
	SLIM_EDITOR_TYPEID_ABSOLUTEMARK,
	SLIM_EDITOR_TYPEID_DELAYEDFORMATMARK,
	SLIM_EDITOR_TYPEID_LINEBREAK,
	SLIM_EDITOR_TYPEID_OPENINLINE,
	SLIM_EDITOR_TYPEID_CLOSEINLINE,
	SLIM_EDITOR_TYPEID_CLOSEINLINEBGMARK,
	SLIM_EDITOR_TYPEID_LINEBGMARK,
	SLIM_EDITOR_TYPEID_INLINEBGGAP,
	SLIM_EDITOR_TYPEID_INLINEBLOCKMARK,
	SLIM_EDITOR_TYPEID_MARKER,
	SLIM_EDITOR_TYPEID_MARKERMARK,
	SLIM_EDITOR_TYPEID_LINEROOT,
	SLIM_EDITOR_TYPEID_LINE,
	SLIM_EDITOR_TYPEID_MARQUEE,
	SLIM_EDITOR_TYPEID_SCROLL,
	SLIM_EDITOR_TYPEIDS
};

/* box type */

#define SLIM_EDITOR_BOX_FLOAT_NONE			(0<<0)
#define SLIM_EDITOR_BOX_FLOAT_LEFT			(1<<0)
#define SLIM_EDITOR_BOX_FLOAT_RIGHT			(2<<0)
#define SLIM_EDITOR_BOX_FLOATMASK			(3<<0)
#define SLIM_EDITOR_BOX_POSITION_STATIC		(0<<2)
#define SLIM_EDITOR_BOX_POSITION_RELATIVE	(1<<2)
#define SLIM_EDITOR_BOX_POSITION_ABSOLUTE	(2<<2)
#define SLIM_EDITOR_BOX_POSITION_FIXED		(3<<2)
#define SLIM_EDITOR_BOX_POSITIONMASK		(3<<2)
#define SLIM_EDITOR_BOX_OVERFLOW_VISIBLE	(0<<4)
#define SLIM_EDITOR_BOX_OVERFLOW_SCROLL		(1<<4)
#define SLIM_EDITOR_BOX_OVERFLOW_MARQUEE	(2<<4)
#define SLIM_EDITOR_BOX_OVERFLOWMASK		(3<<4)
#define SLIM_EDITOR_BOX_DISPLAY_INLINE		(0<<6)
#define SLIM_EDITOR_BOX_DISPLAY_BLOCK		(1<<6)
#define SLIM_EDITOR_BOX_DISPLAY_INLINEBLOCK	(2<<6)
#define SLIM_EDITOR_BOX_DISPLAY_LISTITEM	(3<<6)
#define SLIM_EDITOR_BOX_DISPLAY_NONE		(4<<6)
#define SLIM_EDITOR_BOX_DISPLAY_ROOT		(5<<6)
#define SLIM_EDITOR_BOX_DISPLAY_TABLE		(6<<6)
#define SLIM_EDITOR_BOX_DISPLAY_INLINETABLE	(7<<6)
#define SLIM_EDITOR_BOX_DISPLAY_TCAPTION	(8<<6)
#define SLIM_EDITOR_BOX_DISPLAY_THEAD		(9<<6)
#define SLIM_EDITOR_BOX_DISPLAY_TFOOT		(10<<6)
#define SLIM_EDITOR_BOX_DISPLAY_TBODY		(11<<6)
#define SLIM_EDITOR_BOX_DISPLAY_TROW		(12<<6)
#define SLIM_EDITOR_BOX_DISPLAY_TCOLGROUP	(13<<6)
#define SLIM_EDITOR_BOX_DISPLAY_TCOL		(14<<6)
#define SLIM_EDITOR_BOX_DISPLAY_TCELL		(15<<6)
#define SLIM_EDITOR_BOX_DISPLAY_MCELL		(16<<6)
#define SLIM_EDITOR_BOX_DISPLAY_SCELL		(17<<6)
#define SLIM_EDITOR_BOX_DISPLAYMASK			(31<<6)

#define SLIM_EDITOR_BOX_BLOCK \
	(SLIM_EDITOR_BOX_DISPLAY_BLOCK | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_BLOCK_LFLOAT \
	(SLIM_EDITOR_BOX_DISPLAY_BLOCK | SLIM_EDITOR_BOX_FLOAT_LEFT | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_BLOCK_RFLOAT \
	(SLIM_EDITOR_BOX_DISPLAY_BLOCK | SLIM_EDITOR_BOX_FLOAT_RIGHT | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_BLOCK_RELATIVE \
	(SLIM_EDITOR_BOX_DISPLAY_BLOCK | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_RELATIVE | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_BLOCK_LFLOAT_RELATIVE \
	(SLIM_EDITOR_BOX_DISPLAY_BLOCK | SLIM_EDITOR_BOX_FLOAT_LEFT | SLIM_EDITOR_BOX_POSITION_RELATIVE | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_BLOCK_RFLOAT_RELATIVE \
	(SLIM_EDITOR_BOX_DISPLAY_BLOCK | SLIM_EDITOR_BOX_FLOAT_RIGHT | SLIM_EDITOR_BOX_POSITION_RELATIVE | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_BLOCK_ABSOLUTE \
	(SLIM_EDITOR_BOX_DISPLAY_BLOCK | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_ABSOLUTE | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_BLOCK_FIXED \
	(SLIM_EDITOR_BOX_DISPLAY_BLOCK | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_FIXED | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)

#define SLIM_EDITOR_BOX_LISTITEM \
	(SLIM_EDITOR_BOX_DISPLAY_LISTITEM | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_LISTITEM_LFLOAT \
	(SLIM_EDITOR_BOX_DISPLAY_LISTITEM | SLIM_EDITOR_BOX_FLOAT_LEFT | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_LISTITEM_RFLOAT \
	(SLIM_EDITOR_BOX_DISPLAY_LISTITEM | SLIM_EDITOR_BOX_FLOAT_RIGHT | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_LISTITEM_RELATIVE \
	(SLIM_EDITOR_BOX_DISPLAY_LISTITEM | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_RELATIVE | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_LISTITEM_LFLOAT_RELATIVE \
	(SLIM_EDITOR_BOX_DISPLAY_LISTITEM | SLIM_EDITOR_BOX_FLOAT_LEFT | SLIM_EDITOR_BOX_POSITION_RELATIVE | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_LISTITEM_RFLOAT_RELATIVE \
	(SLIM_EDITOR_BOX_DISPLAY_LISTITEM | SLIM_EDITOR_BOX_FLOAT_RIGHT | SLIM_EDITOR_BOX_POSITION_RELATIVE | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_LISTITEM_ABSOLUTE \
	(SLIM_EDITOR_BOX_DISPLAY_LISTITEM | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_ABSOLUTE | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_LISTITEM_FIXED \
	(SLIM_EDITOR_BOX_DISPLAY_LISTITEM | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_FIXED | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)

#define SLIM_EDITOR_BOX_INLINE \
	(SLIM_EDITOR_BOX_DISPLAY_INLINE | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_INLINE_RELATIVE \
	(SLIM_EDITOR_BOX_DISPLAY_INLINE | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_RELATIVE | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)

#define SLIM_EDITOR_BOX_INLINEBLOCK \
	(SLIM_EDITOR_BOX_DISPLAY_INLINEBLOCK | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_INLINEBLOCK_RELATIVE \
	(SLIM_EDITOR_BOX_DISPLAY_INLINEBLOCK | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_RELATIVE | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)

#define SLIM_EDITOR_BOX_NONE \
	(SLIM_EDITOR_BOX_DISPLAY_NONE | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)

#define SLIM_EDITOR_BOX_ROOT \
	(SLIM_EDITOR_BOX_DISPLAY_ROOT | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)

#define SLIM_EDITOR_BOX_TABLE \
	(SLIM_EDITOR_BOX_DISPLAY_TABLE | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_TABLE_LFLOAT \
	(SLIM_EDITOR_BOX_DISPLAY_TABLE | SLIM_EDITOR_BOX_FLOAT_LEFT | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_TABLE_RFLOAT \
	(SLIM_EDITOR_BOX_DISPLAY_TABLE | SLIM_EDITOR_BOX_FLOAT_RIGHT | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_TABLE_RELATIVE \
	(SLIM_EDITOR_BOX_DISPLAY_TABLE | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_RELATIVE | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_TABLE_LFLOAT_RELATIVE \
	(SLIM_EDITOR_BOX_DISPLAY_TABLE | SLIM_EDITOR_BOX_FLOAT_LEFT | SLIM_EDITOR_BOX_POSITION_RELATIVE | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_TABLE_RFLOAT_RELATIVE \
	(SLIM_EDITOR_BOX_DISPLAY_TABLE | SLIM_EDITOR_BOX_FLOAT_RIGHT | SLIM_EDITOR_BOX_POSITION_RELATIVE | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_TABLE_ABSOLUTE \
	(SLIM_EDITOR_BOX_DISPLAY_TABLE | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_ABSOLUTE | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_TABLE_FIXED \
	(SLIM_EDITOR_BOX_DISPLAY_TABLE | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_FIXED | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)

#define SLIM_EDITOR_BOX_INLINETABLE \
	(SLIM_EDITOR_BOX_DISPLAY_INLINETABLE | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_INLINETABLE_RELATIVE \
	(SLIM_EDITOR_BOX_DISPLAY_INLINETABLE | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_RELATIVE | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)

#define SLIM_EDITOR_BOX_TCAPTION \
	(SLIM_EDITOR_BOX_DISPLAY_TCAPTION | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_THEAD \
	(SLIM_EDITOR_BOX_DISPLAY_THEAD | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_TFOOT \
	(SLIM_EDITOR_BOX_DISPLAY_TFOOT | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_TBODY \
	(SLIM_EDITOR_BOX_DISPLAY_TBODY | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_TROW \
	(SLIM_EDITOR_BOX_DISPLAY_TROW | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_TCOLGROUP \
	(SLIM_EDITOR_BOX_DISPLAY_TCOLGROUP | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_TCOL \
	(SLIM_EDITOR_BOX_DISPLAY_TCOL | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)

#define SLIM_EDITOR_BOX_TCELL \
	(SLIM_EDITOR_BOX_DISPLAY_TCELL | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_TCELL_RELATIVE \
	(SLIM_EDITOR_BOX_DISPLAY_TCELL | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_RELATIVE | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)

#define SLIM_EDITOR_BOX_MARQUEE \
	(SLIM_EDITOR_BOX_DISPLAY_BLOCK | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_MARQUEE)
#define SLIM_EDITOR_BOX_MARQUEE_LFLOAT \
	(SLIM_EDITOR_BOX_DISPLAY_BLOCK | SLIM_EDITOR_BOX_FLOAT_LEFT | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_MARQUEE)
#define SLIM_EDITOR_BOX_MARQUEE_RFLOAT \
	(SLIM_EDITOR_BOX_DISPLAY_BLOCK | SLIM_EDITOR_BOX_FLOAT_RIGHT | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_MARQUEE)
#define SLIM_EDITOR_BOX_MARQUEE_RELATIVE \
	(SLIM_EDITOR_BOX_DISPLAY_BLOCK | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_RELATIVE | SLIM_EDITOR_BOX_OVERFLOW_MARQUEE)
#define SLIM_EDITOR_BOX_MARQUEE_LFLOAT_RELATIVE \
	(SLIM_EDITOR_BOX_DISPLAY_BLOCK | SLIM_EDITOR_BOX_FLOAT_LEFT | SLIM_EDITOR_BOX_POSITION_RELATIVE | SLIM_EDITOR_BOX_OVERFLOW_MARQUEE)
#define SLIM_EDITOR_BOX_MARQUEE_RFLOAT_RELATIVE \
	(SLIM_EDITOR_BOX_DISPLAY_BLOCK | SLIM_EDITOR_BOX_FLOAT_RIGHT | SLIM_EDITOR_BOX_POSITION_RELATIVE | SLIM_EDITOR_BOX_OVERFLOW_MARQUEE)
#define SLIM_EDITOR_BOX_MARQUEE_ABSOLUTE \
	(SLIM_EDITOR_BOX_DISPLAY_BLOCK | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_ABSOLUTE | SLIM_EDITOR_BOX_OVERFLOW_MARQUEE)
#define SLIM_EDITOR_BOX_MARQUEE_FIXED \
	(SLIM_EDITOR_BOX_DISPLAY_BLOCK | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_FIXED | SLIM_EDITOR_BOX_OVERFLOW_MARQUEE)

#define SLIM_EDITOR_BOX_LISTITEM_MARQUEE \
	(SLIM_EDITOR_BOX_DISPLAY_LISTITEM | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_MARQUEE)
#define SLIM_EDITOR_BOX_LISTITEM_MARQUEE_LFLOAT \
	(SLIM_EDITOR_BOX_DISPLAY_LISTITEM | SLIM_EDITOR_BOX_FLOAT_LEFT | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_MARQUEE)
#define SLIM_EDITOR_BOX_LISTITEM_MARQUEE_RFLOAT \
	(SLIM_EDITOR_BOX_DISPLAY_LISTITEM | SLIM_EDITOR_BOX_FLOAT_RIGHT | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_MARQUEE)
#define SLIM_EDITOR_BOX_LISTITEM_MARQUEE_RELATIVE \
	(SLIM_EDITOR_BOX_DISPLAY_LISTITEM | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_RELATIVE | SLIM_EDITOR_BOX_OVERFLOW_MARQUEE)
#define SLIM_EDITOR_BOX_LISTITEM_MARQUEE_LFLOAT_RELATIVE \
	(SLIM_EDITOR_BOX_DISPLAY_LISTITEM | SLIM_EDITOR_BOX_FLOAT_LEFT | SLIM_EDITOR_BOX_POSITION_RELATIVE | SLIM_EDITOR_BOX_OVERFLOW_MARQUEE)
#define SLIM_EDITOR_BOX_LISTITEM_MARQUEE_RFLOAT_RELATIVE \
	(SLIM_EDITOR_BOX_DISPLAY_LISTITEM | SLIM_EDITOR_BOX_FLOAT_RIGHT | SLIM_EDITOR_BOX_POSITION_RELATIVE | SLIM_EDITOR_BOX_OVERFLOW_MARQUEE)
#define SLIM_EDITOR_BOX_LISTITEM_MARQUEE_ABSOLUTE \
	(SLIM_EDITOR_BOX_DISPLAY_LISTITEM | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_ABSOLUTE | SLIM_EDITOR_BOX_OVERFLOW_MARQUEE)
#define SLIM_EDITOR_BOX_LISTITEM_MARQUEE_FIXED \
	(SLIM_EDITOR_BOX_DISPLAY_LISTITEM | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_FIXED | SLIM_EDITOR_BOX_OVERFLOW_MARQUEE)

#define SLIM_EDITOR_BOX_INLINEMARQUEE \
	(SLIM_EDITOR_BOX_DISPLAY_INLINEBLOCK | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_MARQUEE)
#define SLIM_EDITOR_BOX_INLINEMARQUEE_RELATIVE \
	(SLIM_EDITOR_BOX_DISPLAY_INLINEBLOCK | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_RELATIVE | SLIM_EDITOR_BOX_OVERFLOW_MARQUEE)

#define SLIM_EDITOR_BOX_SCROLL \
	(SLIM_EDITOR_BOX_DISPLAY_BLOCK | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_SCROLL)
#define SLIM_EDITOR_BOX_SCROLL_LFLOAT \
	(SLIM_EDITOR_BOX_DISPLAY_BLOCK | SLIM_EDITOR_BOX_FLOAT_LEFT | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_SCROLL)
#define SLIM_EDITOR_BOX_SCROLL_RFLOAT \
	(SLIM_EDITOR_BOX_DISPLAY_BLOCK | SLIM_EDITOR_BOX_FLOAT_RIGHT | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_SCROLL)
#define SLIM_EDITOR_BOX_SCROLL_RELATIVE \
	(SLIM_EDITOR_BOX_DISPLAY_BLOCK | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_RELATIVE | SLIM_EDITOR_BOX_OVERFLOW_SCROLL)
#define SLIM_EDITOR_BOX_SCROLL_LFLOAT_RELATIVE \
	(SLIM_EDITOR_BOX_DISPLAY_BLOCK | SLIM_EDITOR_BOX_FLOAT_LEFT | SLIM_EDITOR_BOX_POSITION_RELATIVE | SLIM_EDITOR_BOX_OVERFLOW_SCROLL)
#define SLIM_EDITOR_BOX_SCROLL_RFLOAT_RELATIVE \
	(SLIM_EDITOR_BOX_DISPLAY_BLOCK | SLIM_EDITOR_BOX_FLOAT_RIGHT | SLIM_EDITOR_BOX_POSITION_RELATIVE | SLIM_EDITOR_BOX_OVERFLOW_SCROLL)
#define SLIM_EDITOR_BOX_SCROLL_ABSOLUTE \
	(SLIM_EDITOR_BOX_DISPLAY_BLOCK | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_ABSOLUTE | SLIM_EDITOR_BOX_OVERFLOW_SCROLL)
#define SLIM_EDITOR_BOX_SCROLL_FIXED \
	(SLIM_EDITOR_BOX_DISPLAY_BLOCK | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_FIXED | SLIM_EDITOR_BOX_OVERFLOW_SCROLL)

#define SLIM_EDITOR_BOX_LISTITEM_SCROLL \
	(SLIM_EDITOR_BOX_DISPLAY_LISTITEM | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_SCROLL)
#define SLIM_EDITOR_BOX_LISTITEM_SCROLL_LFLOAT \
	(SLIM_EDITOR_BOX_DISPLAY_LISTITEM | SLIM_EDITOR_BOX_FLOAT_LEFT | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_SCROLL)
#define SLIM_EDITOR_BOX_LISTITEM_SCROLL_RFLOAT \
	(SLIM_EDITOR_BOX_DISPLAY_LISTITEM | SLIM_EDITOR_BOX_FLOAT_RIGHT | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_SCROLL)
#define SLIM_EDITOR_BOX_LISTITEM_SCROLL_RELATIVE \
	(SLIM_EDITOR_BOX_DISPLAY_LISTITEM | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_RELATIVE | SLIM_EDITOR_BOX_OVERFLOW_SCROLL)
#define SLIM_EDITOR_BOX_LISTITEM_SCROLL_LFLOAT_RELATIVE \
	(SLIM_EDITOR_BOX_DISPLAY_LISTITEM | SLIM_EDITOR_BOX_FLOAT_LEFT | SLIM_EDITOR_BOX_POSITION_RELATIVE | SLIM_EDITOR_BOX_OVERFLOW_SCROLL)
#define SLIM_EDITOR_BOX_LISTITEM_SCROLL_RFLOAT_RELATIVE \
	(SLIM_EDITOR_BOX_DISPLAY_LISTITEM | SLIM_EDITOR_BOX_FLOAT_RIGHT | SLIM_EDITOR_BOX_POSITION_RELATIVE | SLIM_EDITOR_BOX_OVERFLOW_SCROLL)
#define SLIM_EDITOR_BOX_LISTITEM_SCROLL_ABSOLUTE \
	(SLIM_EDITOR_BOX_DISPLAY_LISTITEM | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_ABSOLUTE | SLIM_EDITOR_BOX_OVERFLOW_SCROLL)
#define SLIM_EDITOR_BOX_LISTITEM_SCROLL_FIXED \
	(SLIM_EDITOR_BOX_DISPLAY_LISTITEM | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_FIXED | SLIM_EDITOR_BOX_OVERFLOW_SCROLL)

#define SLIM_EDITOR_BOX_INLINESCROLL \
	(SLIM_EDITOR_BOX_DISPLAY_INLINEBLOCK | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_SCROLL)
#define SLIM_EDITOR_BOX_INLINESCROLL_RELATIVE \
	(SLIM_EDITOR_BOX_DISPLAY_INLINEBLOCK | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_RELATIVE | SLIM_EDITOR_BOX_OVERFLOW_SCROLL)

#define SLIM_EDITOR_BOX_MCELL \
	(SLIM_EDITOR_BOX_DISPLAY_MCELL | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)
#define SLIM_EDITOR_BOX_SCELL \
	(SLIM_EDITOR_BOX_DISPLAY_SCELL | SLIM_EDITOR_BOX_FLOAT_NONE | SLIM_EDITOR_BOX_POSITION_STATIC | SLIM_EDITOR_BOX_OVERFLOW_VISIBLE)


#define SLIM_EDITOR_FLOATBASE_ROOTDOC			0x00000000
#define SLIM_EDITOR_FLOATBASE_FLOAT				0x00000001
#define SLIM_EDITOR_FLOATBASE_ABSOLUTE			0x00000002
#define SLIM_EDITOR_FLOATBASE_FIXED				0x00000003
#define SLIM_EDITOR_FLOATBASE_INLINEBLOCK		0x00000004
#define SLIM_EDITOR_FLOATBASE_MARQUEE			0x00000005
#define SLIM_EDITOR_FLOATBASE_TABLECELL			0x00000006
#define SLIM_EDITOR_FLOATBASE_TABLECAPTION		0x00000007
#define SLIM_EDITOR_FLOATBASE_SCROLL			0x00000008
#define SLIM_EDITOR_FLOATBASE_UNKNOWN			0x0000000f
#define SLIM_EDITOR_FLOATBASE_DELAYEDFORMAT		0x00000010
#define SLIM_EDITOR_FLOATBASE_NORMALFLOW		0x00000020
#define SLIM_EDITOR_FLOATBASE_MEASURE_LOCALDONE	0x00000040
#define SLIM_EDITOR_FLOATBASE_MEASURE_START		0x00000080
#define SLIM_EDITOR_FLOATBASE_MEASURE_DONE		0x00000100
#define SLIM_EDITOR_FLOATBASE_FORMAT_DONE		0x00000200
#define SLIM_EDITOR_FLOATBASE_NEEDREFORMAT		0x00000400
#define SLIM_EDITOR_FLOATBASE_SHRINKTOFIT		0x00000800 /* for child block */
#define SLIM_EDITOR_FLOATBASE_EXPANDWIDTH		0x00001000 /* for child block */
#define SLIM_EDITOR_FLOATBASE_CLIPRECT			0x00002000
#define SLIM_EDITOR_FLOATBASE_NEEDCHECKRELATIVE	0x00004000 /* for float block */

#define SLIM_EDITOR_FLOATBASE_TYPE_MASK			0x0000000f

#define SLIM_EDITOR_FLOATBASE_ISROOTDOC(fb)		((((fb)->fFlag) & SLIM_EDITOR_FLOATBASE_TYPE_MASK) == SLIM_EDITOR_FLOATBASE_ROOTDOC)
#define SLIM_EDITOR_FLOATBASE_ISFLOATING(fb)	((((fb)->fFlag) & SLIM_EDITOR_FLOATBASE_TYPE_MASK) == SLIM_EDITOR_FLOATBASE_FLOAT)
#define SLIM_EDITOR_FLOATBASE_ISABSOLUTE(fb)	((((fb)->fFlag) & SLIM_EDITOR_FLOATBASE_TYPE_MASK) == SLIM_EDITOR_FLOATBASE_ABSOLUTE)
#define SLIM_EDITOR_FLOATBASE_HASFIXEDPOS(fb)	((((fb)->fFlag) & SLIM_EDITOR_FLOATBASE_TYPE_MASK) == SLIM_EDITOR_FLOATBASE_FIXED)
#define SLIM_EDITOR_FLOATBASE_ISINLINEBLOCK(fb)	((((fb)->fFlag) & SLIM_EDITOR_FLOATBASE_TYPE_MASK) == SLIM_EDITOR_FLOATBASE_INLINEBLOCK)
#define SLIM_EDITOR_FLOATBASE_ISMARQUEE(fb)		((((fb)->fFlag) & SLIM_EDITOR_FLOATBASE_TYPE_MASK) == SLIM_EDITOR_FLOATBASE_MARQUEE)
#define SLIM_EDITOR_FLOATBASE_ISTABLECELL(fb)	((((fb)->fFlag) & SLIM_EDITOR_FLOATBASE_TYPE_MASK) == SLIM_EDITOR_FLOATBASE_TABLECELL)
#define SLIM_EDITOR_FLOATBASE_ISTABLECAPTION(fb)	((((fb)->fFlag) & SLIM_EDITOR_FLOATBASE_TYPE_MASK) == SLIM_EDITOR_FLOATBASE_TABLECAPTION)
#define SLIM_EDITOR_FLOATBASE_ISSCROLL(fb)		((((fb)->fFlag) & SLIM_EDITOR_FLOATBASE_TYPE_MASK) == SLIM_EDITOR_FLOATBASE_SCROLL)
#define SLIM_EDITOR_FLOATBASE_ISNORMALFLOW(fb)	(((fb)->fFlag) & SLIM_EDITOR_FLOATBASE_NORMALFLOW)

enum {
	SLIM_EDITOR_TGROUP_THEAD,
	SLIM_EDITOR_TGROUP_TBODY,
	SLIM_EDITOR_TGROUP_TFOOT,
	SLIM_EDITOR_TGROUPS
};

enum {
	SLIM_EDITOR_BIND_NONE,
	SLIM_EDITOR_BIND_ROOT,
	SLIM_EDITOR_BIND_BLOCK,
	SLIM_EDITOR_BIND_FLOATBLOCK,
	SLIM_EDITOR_BIND_ABSOLUTEBLOCK,
	SLIM_EDITOR_BIND_INLINEBLOCK,
	SLIM_EDITOR_BIND_INLINE,
	SLIM_EDITOR_BIND_IMAGE,
	SLIM_EDITOR_BIND_FLOATIMAGE,
	SLIM_EDITOR_BIND_ABSOLUTEIMAGE,
	SLIM_EDITOR_BIND_BLOCKIMAGE,
	SLIM_EDITOR_BIND_CANVAS,
	SLIM_EDITOR_BIND_FLOATCANVAS,
	SLIM_EDITOR_BIND_ABSOLUTECANVAS,
	SLIM_EDITOR_BIND_BLOCKCANVAS,
	SLIM_EDITOR_BIND_TABLE,
	SLIM_EDITOR_BIND_INLINETABLE,
	SLIM_EDITOR_BIND_FLOATTABLE,
	SLIM_EDITOR_BIND_ABSOLUTETABLE,
	SLIM_EDITOR_BIND_TCAPTION,
	SLIM_EDITOR_BIND_TBODY,
	SLIM_EDITOR_BIND_TROW,
	SLIM_EDITOR_BIND_TCELL,
	SLIM_EDITOR_BIND_TCOLGROUP,
	SLIM_EDITOR_BIND_TCOL,
	SLIM_EDITOR_BIND_EMBED,
	SLIM_EDITOR_BIND_FLOATEMBED,
	SLIM_EDITOR_BIND_ABSOLUTEEMBED,
	SLIM_EDITOR_BIND_BLOCKEMBED,
	SLIM_EDITOR_BIND_PROG,
	SLIM_EDITOR_BIND_FLOATPROG,
	SLIM_EDITOR_BIND_ABSOLUTEPROG,
	SLIM_EDITOR_BIND_BLOCKPROG,
	SLIM_EDITOR_BIND_INPUT,
	SLIM_EDITOR_BIND_FLOATINPUT,
	SLIM_EDITOR_BIND_ABSOLUTEINPUT,
	SLIM_EDITOR_BIND_BLOCKINPUT,
	SLIM_EDITOR_BIND_IMAGEINPUT,
	SLIM_EDITOR_BIND_FLOATIMAGEINPUT,
	SLIM_EDITOR_BIND_ABSOLUTEIMAGEINPUT,
	SLIM_EDITOR_BIND_BLOCKIMAGEINPUT,
	SLIM_EDITOR_BIND_IFRAME,
	SLIM_EDITOR_BIND_FLOATIFRAME,
	SLIM_EDITOR_BIND_ABSOLUTEIFRAME,
	SLIM_EDITOR_BIND_BLOCKIFRAME,
	SLIM_EDITOR_BIND_MARQUEE,
	SLIM_EDITOR_BIND_FLOATMARQUEE,
	SLIM_EDITOR_BIND_ABSOLUTEMARQUEE,
	SLIM_EDITOR_BIND_INLINEMARQUEE,
	SLIM_EDITOR_BIND_SCROLL,
	SLIM_EDITOR_BIND_FLOATSCROLL,
	SLIM_EDITOR_BIND_ABSOLUTESCROLL,
	SLIM_EDITOR_BIND_INLINESCROLL,
	SLIM_EDITOR_BIND_LINEBREAK,
	SLIM_EDITOR_BIND_OPTION,
	SLIM_EDITOR_BIND_OPTGROUP,
	SLIM_EDITOR_BIND_FRAMESET,
	SLIM_EDITOR_BIND_FRAME,
	SLIM_EDITOR_BINDTYPES
};

struct TEditorItemType_ {
	slim_int fID;
	slim_int fVariantFlag;	/* do not use this field except the wizards */
#ifdef SLIM_CONFIG_DEBUG
	slim_char *fDebugName;
#endif
};
typedef struct TEditorItemType_ TEditorItemType;

#ifdef SLIM_CONFIG_DEBUG
#define SLIM_EDITORITEM_MEMBER_COMMON						\
	SLIM_ROM TEditorItemType *fType;						\
	slim_char *fDebugName;
#else
#define SLIM_EDITORITEM_MEMBER_COMMON						\
	SLIM_ROM TEditorItemType *fType;
#endif

#define SLIM_EDITORITEM_MEMBER_NODE							\
	SLIM_EDITORITEM_MEMBER_COMMON							\
	slim_pix fBox;

#define SLIM_EDITORITEM_MEMBER_CONTEXTBASE					\
	SLIM_EDITORITEM_MEMBER_COMMON							\
	slim_int fContextFlag;									\
	slim_int fZOrder;	/* relative to parent */			\
	slim_decimal_fixed_point fOpacity;						\
	slim_pix fElementPix;									\
	slim_pix fScrollPix;

#define SLIM_EDITORITEM_MEMBER_INLINEBASE					\
	SLIM_EDITORITEM_MEMBER_COMMON							\
	slim_pix fInline;										\
	TRect fRect;

#define SLIM_EDITORITEM_MEMBER_TEXTBASE     				\
	SLIM_EDITORITEM_MEMBER_COMMON							\
	slim_pix fInline;

#define SLIM_EDITORITEM_MEMBER_TEXTFRAGMENTBASE				\
	SLIM_EDITORITEM_MEMBER_COMMON							\
	slim_offlen fText;										\
	slim_int fX, fY, fWidth, fHeight;

#define SLIM_EDITORITEM_MEMBER_REPLACED						\
	SLIM_EDITORITEM_MEMBER_INLINEBASE						\
	TRect fInnerRect;

#define SLIM_EDITORITEM_MEMBER_SCROLL						\
	SLIM_EDITORITEM_MEMBER_COMMON							\
	slim_short fScrollFlag;									\
	slim_byte fOverflowX;									\
	slim_byte fOverflowY;									\
	slim_pix fParentScroll;									\
	slim_pix fNextScroll;									\
	slim_pix fPrevScroll;									\
	slim_pix fFirstChildScroll;								\
	TRect fScrollRect;										\
	TRect fClientRect;

#define SLIM_EDITOR_COMMONVARIANT_ANONYMOUS		0x40000000	/* for anonymous table related item */

struct TEditorItem_Object_ {
	SLIM_EDITORITEM_MEMBER_COMMON
};
typedef struct TEditorItem_Object_ TEditorItem_Object;

struct TEditorItem_Root_ {
	SLIM_EDITORITEM_MEMBER_COMMON
};
typedef struct TEditorItem_Root_ TEditorItem_Root;

#define SLIM_EDITOR_ELEMVARIANT_BEFORE			0x00000001
#define SLIM_EDITOR_ELEMVARIANT_AFTER			0x00000002
#define SLIM_EDITOR_ELEMVARIANT_REPLACED		0x00000004

#define SLIM_EDITOR_ELEM_FLAG_FOCUS			0x0001
#define SLIM_EDITOR_ELEM_FLAG_HOVER			0x0002
#define SLIM_EDITOR_ELEM_FLAG_PUSHED		0x0004
#define SLIM_EDITOR_ELEM_FLAG_ACTIVE		0x0008
#define SLIM_EDITOR_ELEM_FLAG_LINK			0x0010
#define SLIM_EDITOR_ELEM_FLAG_VISITED		0x0020
#define SLIM_EDITOR_ELEM_FLAG_HAS_GENCHILD_BEFORE	0x0040
#define SLIM_EDITOR_ELEM_FLAG_HAS_GENCHILD_AFTER	0x0080

#ifdef STB_PATCHES_182
#define SLIM_EDITOR_ELEM_FLAG_BECOME_VISIBLE		0x0100
#define SLIM_EDITOR_ELEM_FLAG_FOCUS_REQUESTED		0x0200
#endif

#define SLIM_EDITOR_ELEM_MASK_DYNPSD	(	SLIM_EDITOR_ELEM_FLAG_FOCUS		| \
											SLIM_EDITOR_ELEM_FLAG_HOVER		| \
											SLIM_EDITOR_ELEM_FLAG_PUSHED	| \
											SLIM_EDITOR_ELEM_FLAG_ACTIVE	)
#define SLIM_EDITOR_ELEM_MASK_ANCHOR	(	SLIM_EDITOR_ELEM_FLAG_LINK		| \
											SLIM_EDITOR_ELEM_FLAG_VISITED	)
#define SLIM_EDITOR_ELEM_FLAG_HAS_GENCHILD	(SLIM_EDITOR_ELEM_FLAG_HAS_GENCHILD_BEFORE|SLIM_EDITOR_ELEM_FLAG_HAS_GENCHILD_AFTER)

struct TEditorItem_Element_ {
	SLIM_EDITORITEM_MEMBER_NODE
	slim_byte fBindType;
	slim_byte fCursorEnum;
	slim_short fElementFlag;
	slim_pix fEventTarget;
	TElementStyle fElementStyle;
	TElementStyle fCurrentStyle;
#ifdef SLIM_CONFIG_DEBUG
	slim_pix fDebugOutlinePix;
#endif
};
typedef struct TEditorItem_Element_ TEditorItem_Element;

struct TEditorItem_TextNode_ {
	SLIM_EDITORITEM_MEMBER_NODE
	slim_offlen fText;
};
typedef struct TEditorItem_TextNode_ TEditorItem_TextNode;

#define SLIM_EDITOR_CONTEXT_Z_NONE	0x00000000
#define SLIM_EDITOR_CONTEXT_Z_AUTO	0x00000001
#define SLIM_EDITOR_CONTEXT_Z_FLOAT	0x00000002
#define SLIM_EDITOR_CONTEXT_ZMASK	0x00000003
#define SLIM_EDITOR_CONTEXT_DISPLAY_NONE	0x00000100

struct TEditorItem_ContextBase_ {
	SLIM_EDITORITEM_MEMBER_CONTEXTBASE
};
typedef struct TEditorItem_ContextBase_ TEditorItem_ContextBase;

struct TEditorItem_Context_ {
	SLIM_EDITORITEM_MEMBER_CONTEXTBASE
	slim_pix fFloatBase;
	TEditorFormatCtx fFormatCtx;
};
typedef struct TEditorItem_Context_ TEditorItem_Context;

struct TEditorItem_FloatContext_ {
	SLIM_EDITORITEM_MEMBER_CONTEXTBASE
	slim_pix fFloatBase;
};
typedef struct TEditorItem_FloatContext_ TEditorItem_FloatContext;

struct TEditorItem_BlockContext_ {
	SLIM_EDITORITEM_MEMBER_CONTEXTBASE
	slim_pix fBlockPix;
};
typedef struct TEditorItem_BlockContext_ TEditorItem_BlockContext;

struct TEditorItem_InlineContext_ {
	SLIM_EDITORITEM_MEMBER_CONTEXTBASE
	slim_pix fBlockPix;
	slim_pix fInlinePix;
	TRect fBoundRect;
};
typedef struct TEditorItem_InlineContext_ TEditorItem_InlineContext;

struct TEditorItem_FrameSet_ {
	SLIM_EDITORITEM_MEMBER_COMMON
	slim_pix fPageFrameSet;
};
typedef struct TEditorItem_FrameSet_ TEditorItem_FrameSet;

struct TEditorItem_Frame_ {
	SLIM_EDITORITEM_MEMBER_COMMON
	slim_pix fPageFrame;
};
typedef struct TEditorItem_Frame_ TEditorItem_Frame;

struct TEditorItem_IFrame_ {
	SLIM_EDITORITEM_MEMBER_REPLACED
	slim_pix fPageFrame;
};
typedef struct TEditorItem_IFrame_ TEditorItem_IFrame;

struct TEditorItem_FloatBase_ {
	SLIM_EDITORITEM_MEMBER_COMMON
	slim_int fFlag;
	slim_pix fContext;
	slim_pix fFloatBand;
	slim_int fX, fY;
	slim_pix fCoordRelativeTo, fCoordRelativeToX, fCoordRelativeToY;
	slim_pix fMark;
};
typedef struct TEditorItem_FloatBase_ TEditorItem_FloatBase;

struct TEditorItem_FloatRoot_ {
	SLIM_EDITORITEM_MEMBER_COMMON
};
typedef struct TEditorItem_FloatRoot_ TEditorItem_FloatRoot;

#define SLIM_EDITOR_BAND_LEFTFLOAT	0x00000001
#define SLIM_EDITOR_BAND_RIGHTFLOAT	0x00000002
#define SLIM_EDITOR_BAND_DONT_PUT_FLOAT	0x00000004

struct TEditorItem_FloatBand_ {
	SLIM_EDITORITEM_MEMBER_COMMON
	slim_int fBandFlag;
	slim_int fLeft, fRight;
	slim_int fTop, fHeight;
};
typedef struct TEditorItem_FloatBand_ TEditorItem_FloatBand;

struct TEditorItem_Block_ {
	SLIM_EDITORITEM_MEMBER_COMMON
	slim_int fBlockType;
	slim_int fBlockFlag;
	slim_pix fElement;
	TRect fRect;
	slim_pix fAnonInline;
	TEditorStyle_Block fStyle;
	slim_pix fStyleEx;
#if 0	/* reserved for future use */
	TEditorStyle_BlockDisplay fDisplayStyle;
#endif	
	slim_pix fDisplayStyleEx;
	slim_pix fInfoEx; /* TEditorBlockInfoEx */
};
typedef struct TEditorItem_Block_ TEditorItem_Block;

#define SLIM_EDITOR_BLOCK_AUTOWIDTH					0x00000001
#define SLIM_EDITOR_BLOCK_REPLACED					0x00000002	/* anonymous block for replaced element */
#define SLIM_EDITOR_BLOCK_USEAVAILWIDTH				0x00000004	/* considering floats when determining position esp. percent */
#define SLIM_EDITOR_BLOCK_BUTTON					0x00000008
#define SLIM_EDITOR_BLOCK_CONSTRAINED_HEIGHT		0x00000010
#define SLIM_EDITOR_BLOCK_CLEARED					0x00000020	/* used for margin collapsing */
#define SLIM_EDITOR_BLOCK_FORMATTED					0x00000040
#define SLIM_EDITOR_BLOCK_HAS_OUTLINE				0x00000080
#define SLIM_EDITOR_BLOCK_RELATIVE					0x00000200
#define SLIM_EDITOR_BLOCK_CONTAIN_ABSOLUTE			0x00000400
#define SLIM_EDITOR_BLOCK_DOCBASE					0x00001000	/* This block includes all of text and images etc. (ex. HTML or BODY) */
#define SLIM_EDITOR_BLOCK_HR						0x00002000
#define SLIM_EDITOR_BLOCK_IMPLICIT_MARGIN			0x00004000	
#define SLIM_EDITOR_BLOCK_IMPLICIT_MARGIN_TOP		0x00008000
#define SLIM_EDITOR_BLOCK_IMPLICIT_MARGIN_BOTTOM	0x00010000
#define SLIM_EDITOR_BLOCK_DRAWDESCENDANTS			0x00020000
#define SLIM_EDITOR_BLOCK_FLOATBASE_CHILD			0x00100000
#define SLIM_EDITOR_BLOCK_CLIPRECT					0x00200000
#define SLIM_EDITOR_BLOCK_LISTITEM					0x00400000
#define SLIM_EDITOR_BLOCK_HAS_MARKER				0x00800000
#define SLIM_EDITOR_BLOCK_BLOCKCONTEXT				0x01000000
#define SLIM_EDITOR_BLOCK_BORDER_BOX				0x02000000
#define SLIM_EDITOR_BLOCK_SPECIFIED_BGIMG			0x04000000


#define SLIM_EDITOR_TABLE_SPLIT 0x00000001
#define SLIM_EDITOR_TABLE_TABLEIMAGE 0x00000002
#define SLIM_EDITOR_TABLE_CLUMPSPLIT 0x00000004
#define SLIM_EDITOR_TABLE_CONTAIN_THEAD	0x00000008
#define SLIM_EDITOR_TABLE_CONTAIN_TFOOT	0x00000010

struct TEditorItem_Table_ {
	SLIM_EDITORITEM_MEMBER_COMMON
	slim_int fTableFlag;
	slim_pix fTableInfo;
	TRect fRect;
	/* slim_int fBoundRectX is always 0 */
	/* slim_int fBoundRectY is always 0 */
	slim_int fBoundRectWidth;
	slim_int fBoundRectHeight;
	TEditorStyle_Table fStyle;
	TEditorStyle_TableDisplay fDisplayStyle;
	slim_pix fInfoEx; /* TEditorBlockInfoEx */
};
typedef struct TEditorItem_Table_ TEditorItem_Table;

struct TEditorItem_TCaption_ {
	SLIM_EDITORITEM_MEMBER_COMMON
	TRect fRect;
	TEditorStyle_TCaption fStyle;
	TEditorStyle_TCaptionDisplay fDisplayStyle;
	slim_int fMeasureMinWidth;
	slim_int fMeasureMaxWidth;
	slim_int fMeasureFitWidth;
};
typedef struct TEditorItem_TCaption_ TEditorItem_TCaption;

struct TEditorItem_TBody_ {
	SLIM_EDITORITEM_MEMBER_COMMON
	slim_int fGroupType;
};
typedef struct TEditorItem_TBody_ TEditorItem_TBody;

struct TEditorItem_TRow_ {
	SLIM_EDITORITEM_MEMBER_COMMON
};
typedef struct TEditorItem_TRow_ TEditorItem_TRow;

	/* fEdgeFlag[] */
#define SLIM_TCELLEDGE_FLAG_RULES_GROUPS	0x01
#define SLIM_TCELLEDGE_FLAG_RULES_ROWS		0x02
#define SLIM_TCELLEDGE_FLAG_RULES_COLS		0x04
#define SLIM_TCELLEDGE_FLAG_FRAME_ABOVE		0x08
#define SLIM_TCELLEDGE_FLAG_FRAME_RHS		0x10
#define SLIM_TCELLEDGE_FLAG_FRAME_BELOW		0x20
#define SLIM_TCELLEDGE_FLAG_FRAME_LHS		0x40
#define SLIM_TCELLEDGE_FLAG_CLING			0x80

#define SLIM_TCELLEDGE_FLAG_RULES_ALL		(SLIM_TCELLEDGE_FLAG_RULES_ROWS|SLIM_TCELLEDGE_FLAG_RULES_COLS)
#define SLIM_TCELLEDGE_FLAG_FRAME_HSIDES	(SLIM_TCELLEDGE_FLAG_FRAME_ABOVE|SLIM_TCELLEDGE_FLAG_FRAME_BELOW)
#define SLIM_TCELLEDGE_FLAG_FRAME_VSIDES	(SLIM_TCELLEDGE_FLAG_FRAME_RHS|SLIM_TCELLEDGE_FLAG_FRAME_LHS)
#define SLIM_TCELLEDGE_FLAG_FRAME_BOX		(SLIM_TCELLEDGE_FLAG_FRAME_ABOVE|SLIM_TCELLEDGE_FLAG_FRAME_RHS|SLIM_TCELLEDGE_FLAG_FRAME_BELOW|SLIM_TCELLEDGE_FLAG_FRAME_LHS)

#define SLIM_TCELLEDGE_FLAG_RULES_MASK		(SLIM_TCELLEDGE_FLAG_RULES_GROUPS|SLIM_TCELLEDGE_FLAG_RULES_ROWS|SLIM_TCELLEDGE_FLAG_RULES_COLS)
#define SLIM_TCELLEDGE_FLAG_FRAME_MASK		(SLIM_TCELLEDGE_FLAG_FRAME_ABOVE|SLIM_TCELLEDGE_FLAG_FRAME_RHS|SLIM_TCELLEDGE_FLAG_FRAME_BELOW|SLIM_TCELLEDGE_FLAG_FRAME_LHS)

	/* fCellFlag */
#define SLIM_TCELL_FLAG_STYLE_NOWRAP			0x00000001
#define SLIM_TCELL_FLAG_STYLE_WIDTH_PX			0x00000002
#define SLIM_TCELL_FLAG_STYLE_WIDTH_PERCENT		0x00000004
#define SLIM_TCELL_FLAG_STYLE_HEIGHT_PX			0x00000008
#define SLIM_TCELL_FLAG_STYLE_HEIGHT_PERCENT	0x00000010
#define SLIM_TCELL_FLAG_STYLE_EMPTYCELLS_HIDE	0x00000020
#define SLIM_TCELL_FLAG_STYLE_OVERFLOW_HIDDEN	0x00000040
#define SLIM_TCELL_FLAG_FORMATTED				0x00000080
#define SLIM_TCELL_FLAG_EMPTY					0x00000100
#define SLIM_TCELL_FLAG_CONTAIN_TEXT			0x00000200
#define SLIM_TCELL_FLAG_CONTAIN_IMG				0x00000400
#define SLIM_TCELL_FLAG_CONTAIN_LARGEIMG		0x00000800
#define SLIM_TCELL_FLAG_PSEUDO_FRAME			0x00001000

struct TEditorItem_TCell_ {
	SLIM_EDITORITEM_MEMBER_COMMON
	slim_int fRowSpan, fColSpan;
	slim_int fCellRow, fCellCol;
	slim_byte fEdgeFlag[SLIM_STYLE_EDGES];
	slim_int fCellFlag;
	slim_pix fColPix; /* col or colgroup's pix */
	TRect fRect;
	TEditorStyle_TCell fStyle;
	slim_pix fStyleEx;
#if 0
	TEditorStyle_TCellDisplay fDisplayStyle;
#endif
	slim_pix fDisplayStyleEx;
	slim_int fMinWidth;
#ifdef SLIM_CONFIG_DEBUG
	slim_int fMaxWidth;
#endif
	slim_int fMeasureMinWidth;
	slim_int fMeasureMaxWidth;
	slim_int fMeasureActMaxWidth;
	slim_int fMeasureFitWidth;
	slim_int fFormatWidth;
};
typedef struct TEditorItem_TCell_ TEditorItem_TCell;

struct TEditorItem_TColGroup_ {
	SLIM_EDITORITEM_MEMBER_COMMON
	slim_pix fElement;
	slim_int fSpan;
	slim_int fWidth, fWUnit;
	slim_int fMultiWidth;
};
typedef struct TEditorItem_TColGroup_ TEditorItem_TColGroup;

struct TEditorItem_TCol_ {
	SLIM_EDITORITEM_MEMBER_COMMON
	slim_pix fElement;
	slim_int fSpan;
	slim_int fWidth, fWUnit;
	slim_int fMultiWidth;
};
typedef struct TEditorItem_TCol_ TEditorItem_TCol;

struct TEditorItem_Paragraph_ {
	SLIM_EDITORITEM_MEMBER_COMMON
	slim_int fParaFlag;
	TRect fRect;
	slim_pix fLineList;
	slim_pix fInfoEx; /* TEditorParagraphInfoEx */
};
typedef struct TEditorItem_Paragraph_ TEditorItem_Paragraph;

#define SLIM_EDITOR_PARA_FORMATTED				0x00000001
#define SLIM_EDITOR_PARA_CLOSED					0x00000002
#define SLIM_EDITOR_PARA_FORMATOPENED			0x00000004
#define SLIM_EDITOR_PARA_HASFLOATMARK			0x00000008
#define SLIM_EDITOR_PARA_HASISOLATEDITEM		0x00000010		/* Paragraph has items that are not belong to LINEBOX. */
	/* for fParaFlag */

struct TEditorItem_Inline_ {
	SLIM_EDITORITEM_MEMBER_COMMON
	slim_pix fElement;
#if 0	/* reserved for future use */
	TEditorStyle_Inline fStyle;
#endif
	slim_pix fStyleEx;
	TEditorStyle_InlineDisplay fDisplayStyle;
	slim_pix fDisplayStyleEx;
	slim_pix fParagraphItem;
	slim_pix fInlineContext;
};
typedef struct TEditorItem_Inline_ TEditorItem_Inline;

#define SLIM_EDITOR_INLINEVARIANT_RELATIVE		0x00000001
#define SLIM_EDITOR_INLINEVARIANT_HASCONTEXT	0x00000002

struct TEditorItem_TextBase_ {
	SLIM_EDITORITEM_MEMBER_TEXTBASE
};
typedef struct TEditorItem_TextBase_ TEditorItem_TextBase;

struct TEditorItem_Text_ {
	SLIM_EDITORITEM_MEMBER_TEXTBASE
	slim_pix fTextNode;
};
typedef struct TEditorItem_Text_ TEditorItem_Text;

struct TEditorItem_TransformedText_ {
	SLIM_EDITORITEM_MEMBER_TEXTBASE
	slim_offlen fText;
};
typedef struct TEditorItem_TransformedText_ TEditorItem_TransformedText;


#define SLIM_EDITOR_TEXTVARIANT_NBSP			0x00000001
#define SLIM_EDITOR_TEXTVARIANT_SHY				0x00000002

struct TEditorItem_TextFragmentBase_ {
	SLIM_EDITORITEM_MEMBER_TEXTFRAGMENTBASE
};
typedef struct TEditorItem_TextFragmentBase_ TEditorItem_TextFragmentBase;

struct TEditorItem_TextFragment_ {
	SLIM_EDITORITEM_MEMBER_TEXTFRAGMENTBASE
};
typedef struct TEditorItem_TextFragment_ TEditorItem_TextFragment;

struct TEditorItem_TextFragment_Editor_ {
	SLIM_EDITORITEM_MEMBER_TEXTFRAGMENTBASE
	slim_offlen fOutlineText;
};
typedef struct TEditorItem_TextFragment_Editor_ TEditorItem_TextFragment_Editor;

#define SLIM_EDITOR_TFRAGVARIANT_RTL			0x00000001

struct TEditorItem_Replaced_ {	/* pure vertual */
	SLIM_EDITORITEM_MEMBER_REPLACED
};
typedef struct TEditorItem_Replaced_ TEditorItem_Replaced;

#define SLIM_EDITOR_IMAGE_SIZE_SPECIFIED	0x00000001	/* SLIM_EDITOR_IMAGE_WIDTH_SPECIFIED && SLIM_EDITOR_IMAGE_HEIGHT_SPECIFIED */
#define SLIM_EDITOR_IMAGE_WIDTH_SPECIFIED	0x00000002
#define SLIM_EDITOR_IMAGE_HEIGHT_SPECIFIED	0x00000004
#define SLIM_EDITOR_IMAGE_ORIG_SIZE_AVAIL	0x00000008
#define SLIM_EDITOR_IMAGE_ICON_PLACEHOLDER	0x00000010
#define SLIM_EDITOR_IMAGE_ALT_PLACEHOLDER	0x00000020

struct TEditorItem_Image_ {
	SLIM_EDITORITEM_MEMBER_REPLACED
	slim_int fEditorImageFlag;
	slim_pix fPageImage;
};
typedef struct TEditorItem_Image_ TEditorItem_Image;

#ifdef SLIM_CONFIG_USE_CANVAS
struct TEditorItem_Canvas_ {
	SLIM_EDITORITEM_MEMBER_REPLACED
	slim_pix fPageCanvas;
};
typedef struct TEditorItem_Canvas_ TEditorItem_Canvas;
#endif

struct TEditorItem_Input_ {
	SLIM_EDITORITEM_MEMBER_REPLACED
	slim_pix fPageInput;
};
typedef struct TEditorItem_Input_ TEditorItem_Input;

struct TEditorItem_Embed_ {
	SLIM_EDITORITEM_MEMBER_REPLACED
	slim_pix fPageEmbed;
};
typedef struct TEditorItem_Embed_ TEditorItem_Embed;

struct TEditorItem_Prog_ {
	SLIM_EDITORITEM_MEMBER_REPLACED
	slim_pix fPageProg;
};
typedef struct TEditorItem_Prog_ TEditorItem_Prog;

#define SLIM_EDITOR_FLOATMARK_ADDED		0x00000001

struct TEditorItem_FloatMark_ {
	SLIM_EDITORITEM_MEMBER_COMMON
	slim_int fFloatMarkFlag;
	slim_pix fFloatBase;
	slim_int fAlign;	/* SLIM_LEFT or SLIM_RIGHT */
	slim_int fMinWidth, fMaxWidth;	/* Include widths of margins, borders and paddings of own float element */
	slim_int fContainingBlockWidth, fContainingBlockHeight;	
};
typedef struct TEditorItem_FloatMark_ TEditorItem_FloatMark;

struct TEditorItem_AbsoluteMark_ {
	SLIM_EDITORITEM_MEMBER_COMMON
	slim_pix fFloatBase;
	slim_pix fDelayedFormatMark;
	slim_int fX;
	slim_int fY;
	slim_int fMeasureMinWidth, fMeasureMaxWidth;	/* Exclude widths of margins, borders and paddings of own absolute element */
};
typedef struct TEditorItem_AbsoluteMark_ TEditorItem_AbsoluteMark;

struct TEditorItem_DelayedFormatMark_ {
	SLIM_EDITORITEM_MEMBER_COMMON
	slim_pix fContext;
};
typedef struct TEditorItem_DelayedFormatMark_ TEditorItem_DelayedFormatMark;

struct TEditorItem_LineBreak_ {
	SLIM_EDITORITEM_MEMBER_COMMON
	slim_pix fInline;
	slim_short fClear;
	slim_short fImplicitlyBroken;
};
typedef struct TEditorItem_LineBreak_ TEditorItem_LineBreak;

struct TEditorItem_InlineBase_ {	/* pure vertual */
	SLIM_EDITORITEM_MEMBER_INLINEBASE
};
typedef struct TEditorItem_InlineBase_ TEditorItem_InlineBase;

struct TEditorItem_OpenInline_ {
	SLIM_EDITORITEM_MEMBER_INLINEBASE
	slim_pix fCloseInline;
	slim_int fBGRight;
};
typedef struct TEditorItem_OpenInline_ TEditorItem_OpenInline;

struct TEditorItem_CloseInline_ {
	SLIM_EDITORITEM_MEMBER_INLINEBASE
	slim_int fBGLeft;
};
typedef struct TEditorItem_CloseInline_ TEditorItem_CloseInline;

struct TEditorItem_CloseInlineBGMark_ {
	SLIM_EDITORITEM_MEMBER_COMMON
	slim_pix fCloseInline;
};
typedef struct TEditorItem_CloseInlineBGMark_ TEditorItem_CloseInlineBGMark;

struct TEditorItem_LineBGMark_ {
	SLIM_EDITORITEM_MEMBER_COMMON
	slim_pix fInline;
	slim_pix fLine;
	slim_int fY, fHeight;
};
typedef struct TEditorItem_LineBGMark_ TEditorItem_LineBGMark;

struct TEditorItem_InlineBGGap_ {
	SLIM_EDITORITEM_MEMBER_COMMON
	slim_int fLeft, fRight;
};
typedef struct TEditorItem_InlineBGGap_ TEditorItem_InlineBGGap;

struct TEditorItem_InlineBlockMark_ {
	SLIM_EDITORITEM_MEMBER_REPLACED
	slim_pix fFloatBase;
	slim_int fMinWidth, fMaxWidth;	/* Include widths of margins, borders and paddings of own inline-block element */
};
typedef struct TEditorItem_InlineBlockMark_ TEditorItem_InlineBlockMark;

#define SLIM_EDITOR_MARKER_INSIDE	0x0001
#define SLIM_EDITOR_MARKER_PADDING	0x0002
#define SLIM_EDITOR_MARKER_IMAGEMETRICS	0x0004

struct TEditorItem_Marker_ {
	SLIM_EDITORITEM_MEMBER_INLINEBASE
	slim_short fSymbol;
	slim_short fMarkerFlag;
	slim_int fValue;
	slim_pix fPageImage;
	slim_pix fMark;
};
typedef struct TEditorItem_Marker_ TEditorItem_Marker;

struct TEditorItem_MarkerMark_ {
	SLIM_EDITORITEM_MEMBER_COMMON
	slim_pix fMarker;
};
typedef struct TEditorItem_MarkerMark_ TEditorItem_MarkerMark;

struct TEditorItem_LineRoot_ {
	SLIM_EDITORITEM_MEMBER_COMMON
};
typedef struct TEditorItem_LineRoot_ TEditorItem_LineRoot;

struct TEditorItem_Line_ {
	SLIM_EDITORITEM_MEMBER_COMMON
	TRect fRect;
	slim_pix fStartItem;
	slim_pix fEndItem;
};
typedef struct TEditorItem_Line_ TEditorItem_Line;

/* flags for TEditorItem_{Scroll,Marquee}::fScrollFlag */
#define SLIM_EDITOR_SCROLL_WCSS_MARQUEE			0x0001
#define SLIM_EDITOR_SCROLL_AUTO_WIDTH			0x0002
#define SLIM_EDITOR_SCROLL_MARQUEE_ELEM			0x0004
#define SLIM_EDITOR_SCROLL_NEED_START_MARQUEE	0x0008
#define SLIM_EDITOR_SCROLL_VSCROLLBAR			0x0010	/* has vertical scroll bar */
#define SLIM_EDITOR_SCROLL_HSCROLLBAR			0x0020	/* has horizontal scroll bar */

struct TEditorItem_Scroll_ {
	SLIM_EDITORITEM_MEMBER_SCROLL
};
typedef struct TEditorItem_Scroll_ TEditorItem_Scroll;

struct TEditorItem_Marquee_ {
	SLIM_EDITORITEM_MEMBER_SCROLL
	slim_pix fPageMarquee;
	slim_short fBehavior;
	slim_short fDirection;
	slim_int fLoop;
	slim_int fScrollAmount;
	slim_int fScrollDelay;
	slim_int fMeasureMaxWidth;
	slim_int fUnderhangWidth;
	slim_int fUnderhangHeight;
};
typedef struct TEditorItem_Marquee_ TEditorItem_Marquee;

union TEditorItem_ {
	TEditorItem_Object uObject;
	TEditorItem_Root uRoot;
	TEditorItem_Element uElement;
	TEditorItem_TextNode uTextNode;
	TEditorItem_ContextBase uContextBase;
	TEditorItem_Context uContext;
	TEditorItem_FloatContext uFloatContext;
	TEditorItem_BlockContext uBlockContext;
	TEditorItem_InlineContext uInlineContext;
	TEditorItem_FrameSet uFrameSet;
	TEditorItem_Frame uFrame;
	TEditorItem_IFrame uIFrame;
	TEditorItem_FloatBase uFloatBase;
	TEditorItem_FloatRoot uFloatRoot;
	TEditorItem_FloatBand uFloatBand;
	TEditorItem_Block uBlock;
	TEditorItem_Table uTable;
	TEditorItem_TCaption uTCaption;
	TEditorItem_TBody uTBody;
	TEditorItem_TRow uTRow;
	TEditorItem_TCell uTCell;
	TEditorItem_TColGroup uTColGroup;
	TEditorItem_TCol uTCol;
	TEditorItem_Paragraph uParagraph;
	TEditorItem_Inline uInline;
	TEditorItem_TextBase uTextBase;
	TEditorItem_Text uText;
	TEditorItem_TransformedText uTransformedText;
	TEditorItem_TextFragmentBase uTextFragmentBase;
	TEditorItem_TextFragment uTextFragment;
	TEditorItem_TextFragment_Editor uTextFragment_Editor;
	TEditorItem_Replaced uReplaced;
	TEditorItem_Image uImage;
#ifdef SLIM_CONFIG_USE_CANVAS
	TEditorItem_Canvas uCanvas;
#endif /* #ifdef SLIM_CONFIG_USE_CANVAS */
	TEditorItem_Input uInput;
	TEditorItem_Prog uProg;
	TEditorItem_Embed uEmbed;
	TEditorItem_FloatMark uFloatMark;
	TEditorItem_AbsoluteMark uAbsoluteMark;
	TEditorItem_DelayedFormatMark uDelayedFormatMark;
	TEditorItem_LineBreak uLineBreak;
	TEditorItem_InlineBase uInlineBase;
	TEditorItem_OpenInline uOpenInline;
	TEditorItem_CloseInline uCloseInline;
	TEditorItem_CloseInlineBGMark uCloseInlineBGMark;
	TEditorItem_LineBGMark uLineBGMark;
	TEditorItem_InlineBGGap uInlineBGGap;
	TEditorItem_InlineBlockMark uInlineBlockMark;
	TEditorItem_Marker uMarker;
	TEditorItem_MarkerMark uMarkerMark;
	TEditorItem_LineRoot uLineRoot;
	TEditorItem_Line uLine;
	TEditorItem_Scroll uScroll;
	TEditorItem_Marquee uMarquee;
};
typedef union TEditorItem_ TEditorItem;

/* TEditorAttrInfo */

struct TEditorAttrInfo_ {
	TPageTableAttr *fTable;
	TPageTBodyAttr *fTableGroup;
	TPageTRowAttr *fTableRow;
	TPageTCellAttr *fTableCell;
	TPageTCaptionAttr *fTableCaption;
	TEditorItem_TColGroup *fTableColGroup;
	TEditorItem_TCol *fTableCol;
	TEditorItem_Marker *fMarker;
};
typedef struct TEditorAttrInfo_ TEditorAttrInfo;


/* focus outline */

struct TPageEditorFocusOutlineInfo_ {
	slim_pix fFocusOutlineTargetPix;
	slim_pix fFocusOutlineElementPix;
	slim_pix fFocusOutlineBoxPix;
	slim_pix fFocusOutlineContextPix;
	slim_int fFocusOutlineWidth;
	slim_int fFocusOutlineExtent;
	slim_bool fFocusTargetIsAreaInstance;
};
typedef struct TPageEditorFocusOutlineInfo_ TPageEditorFocusOutlineInfo;


/*
 * PageElementInfo
 */
#define SLIM_PAGEELEMINFO_IS_FOCUSED	0x00000001
#define SLIM_PAGEELEMINFO_ANCHOR	0x00000002
#define SLIM_PAGEELEMINFO_ISMAP	0x00000004
#define SLIM_PAGEELEMINFO_ANCHOR_IS_ALLOCATED	0x00000008

#define SLIM_PAGEELEMINFO_TYPE_TEXT	0x00000010
#define SLIM_PAGEELEMINFO_TYPE_ELEMENT	0x00000020
#define SLIM_PAGEELEMINFO_TYPE_IMAGE	0x00000030
#define SLIM_PAGEELEMINFO_TYPE_EMBED	0x00000040
#define SLIM_PAGEELEMINFO_TYPE_INPUT	0x00000050
#define SLIM_PAGEELEMINFO_TYPE_IFRAME	0x00000060

#define SLIM_PAGEELEMINFO_TYPEMASK	0x000000f0

struct TPageElementInfo_ {
	slim_int fFlag;
	slim_pix fFocusTargetPix;
	slim_bool fFocused; /* obsolete: use IsFocused method instead */
	TURLString fAnchor;
	TString fAnchorString;
	TURLString fImg; /* obsolete */
	TContent fImgContent; /* obsolete */
	union {
		struct {
			TString fAltText;
			TContent fContent;
		}Image;
		struct {
			slim_int fType;
			TString fName;
			TAWSControl fAWSControl;
		}Input;
		struct {
			TBrowserPane *fPane;
		}IFrame;
		struct {
			TContent fContent;
			TAWSEmbedWindow fAWSEmbedWindow;
		}Embed;
	}u;

};
typedef struct TPageElementInfo_ TPageElementInfo;

#define TPageElementInfo_Type(self) ((self)->fFlag & SLIM_PAGEELEMINFO_TYPEMASK)
#define TPageElementInfo_FocusTargetPix(self) ((self)->fFocusTargetPix)
#define TPageElementInfo_IsFocused(self) ((self)->fFlag & SLIM_PAGEELEMINFO_IS_FOCUSED)
#define TPageElementInfo_IsAnchor(self) ((self)->fFlag & SLIM_PAGEELEMINFO_ANCHOR)
#define TPageElementInfo_IsISMAP(self) ((self)->fFlag & SLIM_PAGEELEMINFO_ISMAP)
#define TPageElementInfo_AnchorURL(self) ((self)->fAnchor)
#define TPageElementInfo_AnchorString(self) ((self)->fAnchorString)
/* for TYPE_IMAGE */
#define TPageElementInfo_ImageURL(self) ((self)->u.Image.fContent ? TContent_URL((self)->u.Image.fContent) : (TURLString)slim_nil)
#define TPageElementInfo_ImageContent(self) ((self)->u.Image.fContent)
#define TPageElementInfo_ImageAltText(self) ((self)->u.Image.fAltText)
/* for TYPE_INPUT */
#define TPageElementInfo_InputType(self) ((self)->u.Input.fType)
#define TPageElementInfo_InputName(self) ((self)->u.Input.fName)
#define TPageElementInfo_InputAWSControl(self) ((self)->u.Input.fAWSControl)
/* for TYPE_IFRAME */
#define TPageElementInfo_IFramePane(self) ((self)->u.IFrame.fPane)
/* for TYPE_EMBED */
#define TPageElementInfo_EmbedContent(self) ((self)->u.Embed.fContent)
#define TPageElementInfo_EmbedAWSEmbedWindow(self) ((self)->u.Embed.fAWSEmbedWindow)


#ifdef SLIM_CONFIG_DEBUG

struct TPageElementDebugInfo_ {
	slim_pix fEditorElementPix;
	slim_pix fOutlinePix;
};
typedef struct TPageElementDebugInfo_ TPageElementDebugInfo;

#endif

#define TPageEditor_ContentString(self) (TContentString_String(&(self)->fContentString))
#define TPageEditor_ContentStringCharSet(self) (TContentString_CharSet(&(self)->fContentString))
#define TPageEditor_ContentStringLen(self) (TContentString_Len(&(self)->fContentString))
#define TPageEditor_ContentStringLangSet(self) (cSlim_Token_CHSET[TPageOutline_ContentStringCharSet(self)].fLangSet)
#define TPageEditor_SetContentStringCharSet(self, in_charset) (TContentString_SetCharSet(&(self)->fContentString, (in_charset)))
#define TPageEditor_SetContentStringLen(self, in_len) (TContentString_SetLen(&(self)->fContentString, (in_len)))
#define TPageEditor_ContentStringFreeList(self) (TContentString_FreeList(&(self)->fContentString))

SLIM_END_C_LINKAGE

#endif
