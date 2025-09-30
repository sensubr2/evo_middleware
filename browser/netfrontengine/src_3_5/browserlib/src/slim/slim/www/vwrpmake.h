/*
	vwrpmake.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_VIEWER_PMAKE_H
#define SLIM_WWW_VIEWER_PMAKE_H

SLIM_BEGIN_C_LINKAGE

/*
 * PageMaker
 */

typedef struct TViewerContentPageMakerClass_ TViewerContentPageMakerClass;
struct TViewerContentPageMakerClass_{
	THTMLPageMakerClass fBase;
};

typedef struct TViewerContentPageMaker_ TViewerContentPageMaker;
struct TViewerContentPageMaker_{
	THTMLPageMaker fBase;
	slim_int fPrepareMode;
	slim_int fCheckMode;
	slim_int fFormatMode;
};

/*
 * Event Handler
 */
typedef struct TPageEventListener_ViewerFormSubmit_ TPageEventListener_ViewerFormSubmit;
struct TPageEventListener_ViewerFormSubmit_ {
	TPageEventListener_CallBack fBase;
	slim_int fMode;
};

typedef struct TPageEventListener_ViewerSrcAnchor_ TPageEventListener_ViewerSrcAnchor;
struct TPageEventListener_ViewerSrcAnchor_ {
	TPageEventListener_CallBack fBase;
	TURLString fURL;
	TFixedString fTarget;
	slim_pix fOutlinePix;
	slim_int fMode;
};

SLIM_END_C_LINKAGE
#endif
