/*
	layout.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_LAYOUT_H
#define SLIM_WWW_LAYOUT_H

SLIM_BEGIN_C_LINKAGE

struct TPageLayoutClass_ {
	slim_int fFlag;
	slim_int fColumnRenderingAvailWidth;
};
typedef struct TPageLayoutClass_ TPageLayoutClass;

struct TPageLayout_ {
	TPageLayoutClass *fClass;
	slim_int fFlag;
	TPageEditor fPageEditor;
	slim_int fViewPortWidth, fViewPortHeight;
	slim_int fRootBlockWidth, fRootBlockHeight;
	slim_int fVScrollBarWidth, fHScrollBarHeight;
	slim_int fOverflowVScrollBarWidth, fOverflowHScrollBarHeight;
	TRect fDrawRect, fClipRect;
	TColor fCanvasBackgroundColor;
	TEditorStyle_BlockDisplayEx fCanvasStyle;
	slim_int fReqMarginWidth, fReqMarginHeight;	/* -1 means values are not specified */
	TBrowserPane *fPane;
	slim_int fFixedPosLayers;
	slim_int fFixedPosBGImages;
	slim_int fDocumentWidth, fDocumentHeight;
	slim_int fDisplayLeft, fDisplayTop;

	slim_int fPendingDisplayLeft, fPendingDisplayTop; 	/* for restore scroll pos by history and refresh */
	slim_int fPendingFocusIndex; /* for restore focus index by history and refresh */

	slim_int fTrackingDisplayLeft, fTrackingDisplayTop;
	slim_int fTrackingFocusOffset;
	slim_pix fTrackingFocusTarget;
	slim_int fColumnRenderingAvailWidth;
};
typedef struct TPageLayout_ TPageLayout;

slim_int TPageLayout_CalcColumnRenderingAvailWidth(TPageLayout *self, slim_int in_viewport_width);

SLIM_END_C_LINKAGE

#endif
