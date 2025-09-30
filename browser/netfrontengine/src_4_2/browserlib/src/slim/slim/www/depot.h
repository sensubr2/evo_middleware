/*
	depot.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_DEPOT_H
#define SLIM_WWW_DEPOT_H

#ifdef SLIM_CONFIG_DOM
#ifdef SLIM_CONFIG_LOOM
#include <slim/www/loom_dom.h>
#else /* start !SLIM_CONFIG_LOOM */
#include <slim/www/dom.h>
#endif /* end !SLIM_CONFIG_LOOM */
#else
/* Ugh!: to avoid compile error */
typedef slim_opaque TDOMBind;
typedef slim_opaque TDOMBindClass;
#endif/* SLIM_CONFIG_DOM*/

#ifdef SLIM_CONFIG_USE_CANVAS
#include <slim/www/canvas.h>
#endif
#ifdef SLIM_CONFIG_USE_GEOLOCATION
#include <slim/www/geolocation.h>
#endif /* SLIM_CONFIG_USE_GEOLOCATION */

#ifndef SLIM_LIBWWW_H
#include <slim/www/wwwbase.h>
#include <slim/www/aws.h>
#include <slim/www/outline.h>
#include <slim/www/style.h>
#include <slim/www/css.h>
#include <slim/www/nsplugin.h>
#endif

#ifdef SLIM_CONFIG_LOOM
#include <jsb/jsbinding.h>
#endif /* SLIM_CONFIG_LOOM */

SLIM_BEGIN_C_LINKAGE


#ifdef SLIM_CONFIG_OUTLINE_DEBUG_DUMPTREE
typedef void (*PageDepot_DebugDumpTreeProc)(slim_opaque in_aux, char *in_format, ...);
#endif

/* config */

#define SLIM_DEPOT_MAXPOLYCOORDS					50
#define SLIM_DEPOT_MAX_PIXELS_PER_IMAGE				-1
#define SLIM_DEPOT_MAX_PIXELS_PER_DECODED_PIXELMAP	-1
#ifndef SLIM_DEPOT_FILE_INPUT_READCUNK
#define SLIM_DEPOT_FILE_INPUT_READCUNK SLIM_MEMORY_BSIZE
#endif
#ifndef SLIM_DEPOT_ICON_MARGIN
#define SLIM_DEPOT_ICON_MARGIN		5
#endif
#ifndef SLIM_DEPOT_PH_DRAW_MINSIZE
#define SLIM_DEPOT_PH_DRAW_MINSIZE	10
#endif

/* declare */
typedef struct TPageEvent_ TPageEvent;
typedef struct TPageInclusion_Image_ TPageInclusion_Image;
typedef struct TPageInclusion_NPStream_ TPageInclusion_NPStream;
typedef struct TPageThread_Event_ TPageThread_Event;

/*
 * DepotTree
 */
#ifdef SLIM_CONFIG_POINTER_MEMNODE
typedef TPtrTree TDepotTree;
typedef	TPtrTreeVisit TDepotTreeVisit;
typedef	TPtrTreeTraverse TDepotTreeTraverse;
#else
typedef TTree TDepotTree;
typedef	TTreeVisit TDepotTreeVisit;
typedef	TTreeTraverse TDepotTreeTraverse;
#endif


/*             */
/* page object */
/*             */

/* objects registered as page object will be automatically deleted when the page is finished */

#define SLIM_PAGEOBJECT_CONFIG_CHUNKSIZE	16

enum {
	SLIM_PAGEOBJECT_NONE,
	SLIM_PAGEOBJECT_TS,
	SLIM_PAGEOBJECT_FS,
	SLIM_PAGEOBJECT_US,
	SLIM_PAGEOBJECT_TYPES
};

struct TPageObject_ {
	slim_byte fType[SLIM_PAGEOBJECT_CONFIG_CHUNKSIZE];
	slim_object fObject[SLIM_PAGEOBJECT_CONFIG_CHUNKSIZE];
};
typedef struct TPageObject_ TPageObject;

/*           */
/* page font */
/*           */

#define SLIM_PAGEFONT_FONTSIZE_USE_FLOAT	0x00000001

struct TPageFont_ {
	slim_int fFontFlag;
	slim_opaque fActualSize;
	TFixedString fFontFamily;
	TFontStyle fFontStyle;
	TAWSFont fAWSFont;
	TFontMetricsInfo fFontMetricsInfo;
	TFontCharWidthInfo *fFontCharWidthInfo;
	slim_int fCharset;
};
typedef struct TPageFont_ TPageFont;


/*           */
/* named map */
/*           */

struct TPageNamedMap_ {
	TFixedString fName;
	slim_pix fElementPix;
};
typedef struct TPageNamedMap_ TPageNamedMap;

/*
 * MapArea
 */
enum {
	SLIM_PAGENAMEDMAP_AREA_DEFAULT,
	SLIM_PAGENAMEDMAP_AREA_RECT,
	SLIM_PAGENAMEDMAP_AREA_CIRCLE,
	SLIM_PAGENAMEDMAP_AREA_POLY,
	SLIM_PAGENAMEDMAP_AREAS
};

struct TPageMapArea_ {
	slim_int fType;	 	/* default, rect, circle, poly */
	slim_pix fEditorElement;
	slim_bool fHref;	/* href is specified or not */
	slim_bool fNoHref;	/* nohref is specified or not */
	slim_int fCoordsLen;/*       0,    4,      3,   2n */
	slim_int fCoords[1];
};
typedef struct TPageMapArea_ TPageMapArea;
	/* TPageMapArea is for children of TPageNamedMap */

/*
 * PageImageDecoder
 */
struct TPageImageDecoder_ {
	slim_int fContentType;	/* SLIM_MIME_UNCERTAIN means empty */
	TImageDecoderClass *fImageDecoderClass;
};
typedef struct TPageImageDecoder_ TPageImageDecoder;

/*                */
/* page inclusion */
/*                */
enum {
	SLIM_PAGEINCL_TYPE_BASE = -1,
	SLIM_PAGEINCL_TYPE_IMAGE = 0,
	SLIM_PAGEINCL_TYPE_NSP_STREAM,
	SLIM_PAGEINCL_TYPE_STYLESHEET,
	SLIM_PAGEINCL_TYPE_SCRIPT,
	SLIM_PAGEINCL_TYPE_OBJECT,
	SLIM_PAGEINCL_TYPE_ANON,
	SLIM_PAGEINCL_TYPE_NSPLUGIN,
	SLIM_PAGEINCL_TYPES
};

/* fInclFlag */
#define SLIM_PAGEINCL_FLAG_CONTENT_DONE			0x00000001
#define SLIM_PAGEINCL_FLAG_NOPAGESAVE			0x00000002
#define SLIM_PAGEINCL_FLAG_NOTOTALSIZE			0x00000004
#define SLIM_PAGEINCL_FLAG_WAIT_OPEN			0x00000008
#define SLIM_PAGEINCL_FLAG_WAIT_SHARE			0x00000010
#define SLIM_PAGEINCL_FLAG_PERMIT_ABANDON		0x00000020
#define SLIM_PAGEINCL_FLAG_DELETE_CONTENT		0x00000040
#define SLIM_PAGEINCL_FLAG_STAND_BY				0x00000080

/* fVirusFlag */
#define SLIM_PAGEINCL_MASK_VIRUSLEVEL		0x0000000F
#define SLIM_PAGEINCL_VIRUS_IGNORED			0x00000010
#define SLIM_PAGEINCL_POSTED_DETECTVIRUS	0x00000020

struct TPageInclusion_ {
	slim_short fOriginalType;
	slim_short fInclusionType;
	TURLString fRequestURL;
	TContent fContent;
	slim_int fInclFlag;
	/* virus check */
	slim_int fVirusFlag;
	slim_int fOpenFlag;
};
typedef struct TPageInclusion_ TPageInclusion;

/* image */
#define SLIM_IMAGEINC_SIZEAVAIL			0x00000001
#define SLIM_IMAGEINC_ALLBITS			0x00000002
#define SLIM_IMAGEINC_NOTIMAGE			0x00000004
#define SLIM_IMAGEINC_NOTFOUND			0x00000008
#define SLIM_IMAGEINC_DISPLAYPERMITTED	0x00000010
#define SLIM_IMAGEINC_WAITDECODE		0x00000020
#define SLIM_IMAGEINC_VALID_IMAGE		0x00000040
#define SLIM_IMAGEINC_FORBID_PIRACY		0x00000080
#define SLIM_IMAGEINC_CORRUPT_IMAGE		0x00000100
#define SLIM_IMAGEINC_FRAMESDETERMINED	0x00000200
#define SLIM_IMAGEINC_ONLOAD_POSTED		0x00000400
#define SLIM_IMAGEINC_ONLOAD_FIRED		0x00000800
#define SLIM_IMAGEINC_ONERROR_POSTED	0x00001000
#define SLIM_IMAGEINC_ONERROR_FIRED		0x00002000
#define SLIM_IMAGEINC_EXPIREUNCERTAIN	0x00004000
#define SLIM_IMAGEINC_DECODEDSIZEAVAIL	0x00008000
#define SLIM_IMAGEINC_HAS_BACKGROUND	0x00010000
#define SLIM_IMAGEINC_SWAPPED_OUT		0x00020000
#define SLIM_IMAGEINC_WAITREQUEST		0x00040000
#define SLIM_IMAGEINC_ANIMATION			0x00080000
#define SLIM_IMAGEINC_RECALCSIZE		0x00100000
#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
#define	SLIM_IMAGEINC_SWAPPED_INVISIBLE	0x00200000
#ifdef STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP
#define SLIM_IMAGEINC_RESTART_INCLUSION	0x00400000
#endif /* STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP */
#define	SLIM_IMAGEINC_DRAWING_BG		0x00800000
#endif

struct TPageInclusion_Image_ {
	TPageInclusion fBase;
	slim_int fFlag;
	slim_int fState;
	TPageImageDecoder *fDecoderInfo;
	TImageDecoder fDecoder;
	slim_int fWidth, fHeight;
	slim_int fLogicalWidth, fLogicalHeight;
	TWWWImage fImage;
	slim_int fNextFrameExpire;
	slim_int fDecodedFrames;
	slim_int fKeepFrames;
	slim_int fTidyFrame;
#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP
	slim_bool fVisible;	/*slim_false if embedded in a hidden block*/
	slim_int  fLastDrawTimeStamp;	/*tickcount from the moment of the last usage*/
#endif
#ifdef DRAWATONCE_EXPERIMENTAL_FIX
	slim_bool fWasAlreadyDeletedByMC;
#endif
};


/*LP_DEBUG*/
#ifdef SLIM_CONFIG_DEBUG
#ifdef STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP 
/**
@brief displays the URL of the given in_incl
@param	in_incl 	is a TPageInclusion_Image element already unlocked
@param	msg			the format string with a message to be displayed, it should contain %s
@note usage e.g.: PRINT_IMAGE_URL(in_incl, "Image URL: %s")
*/
#define PRINT_IMAGE_URL(in_incl, msg) \
{	\
	slim_char* s;	\
	if( (in_incl->fBase).fRequestURL )\
	{ \
		s = TURLString_Lock((in_incl->fBase).fRequestURL);	\
		SLIM_DP((msg,s));	\
		TURLString_Unlock((in_incl->fBase).fRequestURL);	\
	}\
	else \
	{\
		SLIM_DP((msg,0));\
	}\
}
#else /*STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP*/
#define PRINT_IMAGE_URL(in_incl, msg) {SLIM_ASSERT(slim_false);}
#endif /*STB_CONFIG_USE_ADVANCED_IMAGE_DEPOT_CLEANUP*/
#else
#define PRINT_IMAGE_URL(in_incl, msg) {SLIM_ASSERT(slim_false);}
#endif /*SLIM_CONFIG_DEBUG*/

#ifdef MEMORY_CRISIS_STB_PATCHES
#define PRINT_IMAGE_URL_MEM_CRISIS(in_incl, msg) \
{	\
	slim_char* s;	\
	if( (in_incl->fBase).fRequestURL )\
{ \
	s = TURLString_Lock((in_incl->fBase).fRequestURL);	\
	SLIM_RP((msg,s));	\
	TURLString_Unlock((in_incl->fBase).fRequestURL);	\
}\
	else \
{\
	SLIM_DP((msg,0));\
}\
}
#endif

/* NPStream */
typedef struct TPageInclNPStream_TmpFile_ TPageInclNPStream_TmpFile;
struct TPageInclNPStream_TmpFile_ {
	slim_int fFD;
	TString fFilename;
	slim_char *fNPFilename;
};

#define SLIM_NPSTREAMINC_FLAG_PRIMARY	0x00000001
#define SLIM_NPSTREAMINC_FLAG_URLNOTIFY	0x00000002
#define SLIM_NPSTREAMINC_FLAG_AVAILABLE	0x00000004
#define SLIM_NPSTREAMINC_FLAG_ERROR		0x00000008
#define SLIM_NPSTREAMINC_FLAG_BREAK		0x00000010

struct TPageInclusion_NPStream_ {
	TPageInclusion fBase;
	slim_int fStreamFlag;
	slim_int fState;
	slim_int fStreamType;
	slim_pix fNPInstancePix;
	slim_opaque fNPStream;
	slim_int fWriteLength;
	slim_opaque fNotifyData;
	slim_pix fTmpFile; /* for NP_ASFILE or NP_ASFILEONLY */
	TStreamContent fStreamContent;
	slim_pix fPageEmbed;
};

/* misc */
struct TPageInclusion_Stylesheet_ {
	TPageInclusion fBase;
	slim_int fRefCount;
};
typedef struct TPageInclusion_Stylesheet_ TPageInclusion_Stylesheet;

struct TPageInclusion_Script_ {
	TPageInclusion fBase;
	slim_int fRefCount;
};
typedef struct TPageInclusion_Script_ TPageInclusion_Script;

struct TPageInclusion_Anonymous_ {
	TPageInclusion fBase;
	slim_opaque fUserData;
	void (*fTidy)(slim_opaque in_userdata);
};
typedef struct TPageInclusion_Anonymous_ TPageInclusion_Anonymous;

/* Object */
union TPageInclusion_Object_ {
	TPageInclusion uBase;
	TPageInclusion_Image uImage;
	TPageInclusion_NPStream uNPStream;
	TPageInclusion_Anonymous uAnon;
};
typedef union TPageInclusion_Object_ TPageInclusion_Object;


/*
 * InclusionForeach
 */
enum {
	SLIM_PAGEINCL_FOREACH_FIND,
	SLIM_PAGEINCL_FOREACH_FIND_REQ, /* for RequestInclusionUS */
	SLIM_PAGEINCL_FOREACH_FIND_IMG,
	SLIM_PAGEINCL_FOREACH_SHARE,
	SLIM_PAGEINCL_FOREACHs
};

typedef struct {
	slim_int fType;
	union {
		struct {
			TURLString fURL;
			slim_int fInclType;
		}Find;
		struct {
			TURLString fURL;
			slim_bool fLoaded;
			slim_bool fNotLoaded;
		}FindImg;
		struct {
			TURLString fURL;
			slim_int fInclType;
			TContent fContent;
		}Share;
	}u;
} TPageInclForeachArg;

/*            */
/* page image */
/*            */

enum {
	SLIM_PAGEIMAGE_NORMAL,
	SLIM_PAGEIMAGE_BACKGROUND,
	SLIM_PAGEIMAGE_LISTITEM,
	SLIM_PAGEIMAGE_TYPES
};

#define SLIM_PAGEIMAGE_IMAGEINPUT	0x00000001
#define SLIM_PAGEIMAGE_NOTIMAGE		0x00000002
#define SLIM_PAGEIMAGE_SWAPPED_OUT	0x00000004
#define SLIM_PAGEIMAGE_FIXED		0x00000008	/* background-attachment: fixed; */
#define SLIM_PAGEIMAGE_SIZEUNDETERMINED	0x00000010	/* for swapimage */
#ifdef SLIM_CONFIG_USE_SMIL
#define SLIM_PAGEIMAGE_DUMMYIMAGE		0x00000020 /* for SMIL transition */
#endif
#ifdef SLIM_CONFIG_USE_WEBGL
#define SLIM_PAGEIMAGE_DIRTY		0x00000040
#endif

struct TPageImage_ {
	slim_int fPageImageType;
	slim_int fPageImageFlag;
	TWWWImage fImage;	/* if slim_nil, use parent fImage */
	TString fAltText;
	slim_pix fImageElement;
	slim_int fDocWidth, fDocHeight;	/* size before shrinked by fFitIntoPane */
};
typedef struct TPageImage_ TPageImage;

struct TPageImageElem_ {
	TPageImage fBase;
	slim_pix fOutlinePix;
};
typedef struct TPageImageElem_ TPageImageElem;

struct TPageImageInput_ {
	TPageImageElem fBase;
	slim_pix fPageInput;
};
typedef struct TPageImageInput_ TPageImageInput;

struct TPageImageInfo_ {
	TURLString fBaseURL;
	slim_split_ss fURL;
	slim_pix fOutlinePix;
	slim_bool fImageInput;
};
typedef struct TPageImageInfo_ TPageImageInfo;

/*             */
/* page canvas */
/*             */
#ifdef SLIM_CONFIG_USE_CANVAS
struct TPageCanvas_ {
	TWWWCanvas fCanvas;	/* if slim_nil, use parent fCanvas */
	slim_int fWidth;
	slim_int fHeight;
};
typedef struct TPageCanvas_ TPageCanvas;
#endif /* SLIM_CONFIG_USE_CANVAS */

/*
 * FocusTargetCommon
 */
typedef struct TPageFocusTargetCommon_ TPageFocusTargetCommon;
struct TPageFocusTargetCommon_ {
	slim_int fType;
	slim_pix fOutlinePix;
};

/*            */
/* page event */
/*            */

/* EventTarget */
#define SLIM_EVT_PREV		SLIM_LEFT
#define SLIM_EVT_NEXT		SLIM_RIGHT
#define SLIM_EVT_PREV_ALT	SLIM_UP
#define SLIM_EVT_NEXT_ALT	SLIM_DOWN
#define SLIM_EVT_DIRECTIONS	SLIM_DIRECTIONS

#define SLIM_PAGEEVENT_TARGET_TABSTOP			0x00000001
#define SLIM_PAGEEVENT_TARGET_INHIBITTABSTOP	0x00000002
#define SLIM_PAGEEVENT_TARGET_INCLUDESELF		0x00000004
#define SLIM_PAGEEVENT_TARGET_CONTROL			0x00000008
#define SLIM_PAGEEVENT_TARGET_IMAGE_INPUT		0x00000010
#define SLIM_PAGEEVENT_TARGET_BUTTON			0x00000020
#define SLIM_PAGEEVENT_TARGET_USEMAP			0x00000040
#define SLIM_PAGEEVENT_TARGET_AREAINSTANCE		0x00000080
#define SLIM_PAGEEVENT_TARGET_MAPANCHOR			0x00000100
#define SLIM_PAGEEVENT_TARGET_IFRAME			0x00000200
#define SLIM_PAGEEVENT_TARGET_LINK				0x00000400
#define SLIM_PAGEEVENT_TARGET_VISITED			0x00000800
#define SLIM_PAGEEVENT_TARGET_HOVER				0x00001000
#define SLIM_PAGEEVENT_TARGET_ACTIVE			0x00002000
#define SLIM_PAGEEVENT_TARGET_FOCUS				0x00004000
#define SLIM_PAGEEVENT_TARGET_DISABLED			0x00008000
#define SLIM_PAGEEVENT_TARGET_PLUGIN			0x00010000
#define SLIM_PAGEEVENT_TARGET_DISABLETABSTOP	0x00020000
#define SLIM_PAGEEVENT_TARGET_FIXED_POSITION	0x00040000
#define SLIM_PAGEEVENT_TARGET_HASIMAGE			0x00080000 /* has images as its descendants */
#define SLIM_PAGEEVENT_TARGET_HASCANVAS			0x00100000 /* has canvases as its descendants */
#define SLIM_PAGEEVENT_TARGET_HASINPUT			0x00200000 /* has inputs as its descendants */
#define SLIM_PAGEEVENT_TARGET_HASIFRAME			0x00400000 /* has iframes as its descendants */
#define SLIM_PAGEEVENT_TARGET_HASEMBED			0x00800000 /* has embeds as its descendants */
#define SLIM_PAGEEVENT_TARGET_BUTTON_PUSHED		0x01000000
#define SLIM_PAGEEVENT_TARGET_INVALIDATED		0x02000000 /* editor box pix is removed */
#define SLIM_PAGEEVENT_TARGET_BLOCK				0x04000000
#define SLIM_PAGEEVENT_TARGET_INHIBITUSEMAP		0x08000000
#define SLIM_PAGEEVENT_TARGET_SCRIPT_APPENDED	0x10000000 /* SLIM_PAGEEVENT_LISTENER_TYPE_SCRIPT/DOM is appended */
#define SLIM_PAGEEVENT_TARGET_FOR_EXTEND_RECT	0x20000000

#define SLIM_EVT_MASK_TABSTOP	(SLIM_PAGEEVENT_TARGET_TABSTOP|SLIM_PAGEEVENT_TARGET_INHIBITTABSTOP|SLIM_PAGEEVENT_TARGET_DISABLETABSTOP|SLIM_PAGEEVENT_TARGET_INVALIDATED)
#define SLIM_EVT_MASK_TABBABLE	(SLIM_EVT_MASK_TABSTOP|SLIM_PAGEEVENT_TARGET_DISABLED)
#define SLIM_EVT_MASK_ANCHOR	(SLIM_PAGEEVENT_TARGET_LINK|SLIM_PAGEEVENT_TARGET_VISITED)
#define SLIM_EVT_MASK_CONTROL	(SLIM_PAGEEVENT_TARGET_CONTROL|SLIM_PAGEEVENT_TARGET_BUTTON)
#define SLIM_EVT_MASK_USEMAP	(SLIM_PAGEEVENT_TARGET_TABSTOP|SLIM_PAGEEVENT_TARGET_USEMAP|SLIM_PAGEEVENT_TARGET_INHIBITUSEMAP)


struct TPageEventTarget_ {
	TPageFocusTargetCommon fCommon;
	slim_int fEventTargetFlag;
	slim_pix fEditorElement;
	slim_int fAccessKey;
	slim_int fTabIndex;
	TRect fBoundRect;
	slim_int fLeft;
	slim_int fBaseline;
	slim_pix fNeighbor[SLIM_EVT_DIRECTIONS];
};
typedef struct TPageEventTarget_ TPageEventTarget;

struct TPageEventTargetList_ {
	slim_pix fHead;
	slim_pix fTail;
};
typedef struct TPageEventTargetList_ TPageEventTargetList;

/* Listener */

enum {
	SLIM_PAGEEVENT_LISTENER_TYPE_SRCANCHOR,
	SLIM_PAGEEVENT_LISTENER_TYPE_ISMAPANCHOR,
	SLIM_PAGEEVENT_LISTENER_TYPE_USEMAP,
	SLIM_PAGEEVENT_LISTENER_TYPE_RADIO,
	SLIM_PAGEEVENT_LISTENER_TYPE_CHECKBOX,
	SLIM_PAGEEVENT_LISTENER_TYPE_LABEL,
	SLIM_PAGEEVENT_LISTENER_TYPE_OBSERVESTATE,
	SLIM_PAGEEVENT_LISTENER_TYPE_SCRIPT, /* for attribute or DOM0 */
	SLIM_PAGEEVENT_LISTENER_TYPE_DOM, /* for addEventListener */
	SLIM_PAGEEVENT_LISTENER_TYPE_CALLBACK,
	SLIM_PAGEEVENT_LISTENER_TYPE_MARQUEE,
	SLIM_PAGEEVENT_LISTENER_TYPES
};

#define SLIM_PAGELISTENER_FLAG_TABSTOP					0x0001
#define SLIM_PAGELISTENER_FLAG_DISABLE					0x0002
#define SLIM_PAGELISTENER_FLAG_SCRIPT_FUNCTION			0x0004 /* for type script */
#define SLIM_PAGELISTENER_FLAG_USECAPTURE				0x0008
#define SLIM_PAGELISTENER_FLAG_PROPAGATE_STOP			0x0010
#define SLIM_PAGELISTENER_FLAG_DEFAULTACTION_CANCEL		0x0020
#define SLIM_PAGELISTENER_FLAG_WOULDBLOCK				0x0040
#define SLIM_PAGELISTENER_FLAG_SCRIPTFIRED				0x0080
#define SLIM_PAGELISTENER_FLAG_UNCERTAIN_OBSERVER		0x0100
#define SLIM_PAGELISTENER_FLAG_REMOVE_CONCURRENTLY		0x0200	/* remove when editor box is removed */
#define SLIM_PAGELISTENER_FLAG_ACCEPT_MIX				0x0400
#define SLIM_PAGELISTENER_FLAG_INITIAL_LISTENER			0x0800
#define SLIM_PAGELISTENER_FLAG_WINDOWOBJ				0x1000

/* for ACCEPT_MIX */
#define SLIM_PAGELISTENER_ACCEPT_FOCUS (1 << 9)
#define SLIM_PAGELISTENER_ACCEPT_BLUR (1 << 10)
#define SLIM_PAGELISTENER_ACCEPT_MOUSEDOWN (1 << 11)
#define SLIM_PAGELISTENER_ACCEPT_MOUSEUP (1 << 12)
#define SLIM_PAGELISTENER_ACCEPT_MOUSEOUT (1 << 13)
#define SLIM_PAGELISTENER_ACCEPT_ACTIVATE (1 << 14)
#define SLIM_PAGELISTENER_ACCEPT_MOUSEOVER (1 << 15)
#define SLIM_PAGELISTENER_ACCEPT_ALL (1 << 16)
#define SLIM_PAGELISTENER_ACCEPT_MASK ( \
	SLIM_PAGELISTENER_ACCEPT_FOCUS| \
	SLIM_PAGELISTENER_ACCEPT_BLUR| \
	SLIM_PAGELISTENER_ACCEPT_MOUSEDOWN| \
	SLIM_PAGELISTENER_ACCEPT_MOUSEUP| \
	SLIM_PAGELISTENER_ACCEPT_MOUSEOUT| \
	SLIM_PAGELISTENER_ACCEPT_ACTIVATE| \
	SLIM_PAGELISTENER_ACCEPT_MOUSEOVER| \
	SLIM_PAGELISTENER_ACCEPT_ALL \
	)

#ifdef SLIM_CONFIG_DEBUG
#define SLIM_PAGEEVENT_LISTENERITEM_COMMON				\
	slim_short fEventListenerType;						\
	slim_short fListenerFlag;							\
	slim_int fAcceptEventType;							\
	TFixedString fAcceptEventTypeName;	/* for SLIM_PAGEEVENT_TYPEID_USER */	\
	slim_char *fDebugName;
#else
#define SLIM_PAGEEVENT_LISTENERITEM_COMMON				\
	slim_short fEventListenerType;						\
	slim_short fListenerFlag;							\
	slim_int fAcceptEventType;							\
	TFixedString fAcceptEventTypeName;	/* for SLIM_PAGEEVENT_TYPEID_USER */
#endif

struct TPageEventListener_Object_ {
	SLIM_PAGEEVENT_LISTENERITEM_COMMON
};
typedef struct TPageEventListener_Object_ TPageEventListener_Object;

struct TPageEventListener_SrcAnchor_ {
	SLIM_PAGEEVENT_LISTENERITEM_COMMON
	TURLString fURL;
	TFixedString fTarget;
};
typedef struct TPageEventListener_SrcAnchor_ TPageEventListener_SrcAnchor;

struct TPageEventListener_IsMapAnchor_ {
	SLIM_PAGEEVENT_LISTENERITEM_COMMON
	slim_pix fSrcAnchorListenerPix;
};
typedef struct TPageEventListener_IsMapAnchor_ TPageEventListener_IsMapAnchor;

struct TPageEventListener_UseMap_ {
	SLIM_PAGEEVENT_LISTENERITEM_COMMON
	TFixedString fName;
	slim_pix fMap;
};
typedef struct TPageEventListener_UseMap_ TPageEventListener_UseMap;

struct TPageEventListener_Radio_ {
	SLIM_PAGEEVENT_LISTENERITEM_COMMON
	slim_pix fPageInput;
};
typedef struct TPageEventListener_Radio_ TPageEventListener_Radio;

struct TPageEventListener_Checkbox_ {
	SLIM_PAGEEVENT_LISTENERITEM_COMMON
	slim_pix fPageInput;
};
typedef struct TPageEventListener_Checkbox_ TPageEventListener_Checkbox;

struct TPageEventListener_Label_ {
	SLIM_PAGEEVENT_LISTENERITEM_COMMON
	TFixedString fName;
	slim_pix fControlElement;
};
typedef struct TPageEventListener_Label_ TPageEventListener_Label;

struct TPageEventListener_ObserveState_ {
	SLIM_PAGEEVENT_LISTENERITEM_COMMON
	slim_pix fStyle;
};
typedef struct TPageEventListener_ObserveState_ TPageEventListener_ObserveState;

struct TPageEventListener_Script_ {
	SLIM_PAGEEVENT_LISTENERITEM_COMMON
	TString fScript;
	slim_opaque fFunction;
};
typedef struct TPageEventListener_Script_ TPageEventListener_Script;

typedef struct TPageEventListener_CallBack_ TPageEventListener_CallBack;
typedef void (*slim_event_listener_handleproc)(TPageDepot *self, slim_pix in_listener_pix, TPageEventListener_CallBack *in_listener, TPageEvent *in_event);
typedef void (*slim_event_listener_tidyproc)(TPageEventListener_CallBack* in_listener);

struct TPageEventListener_CallBack_ {
	SLIM_PAGEEVENT_LISTENERITEM_COMMON
	slim_event_listener_handleproc fHandleProc;
	slim_event_listener_tidyproc fTidyProc;
};

struct TPageEventListener_Marquee_ {
	SLIM_PAGEEVENT_LISTENERITEM_COMMON
	slim_pix fPageMarquee;
};
typedef struct TPageEventListener_Marquee_ TPageEventListener_Marquee;

union TPageEventListener_ {
	TPageEventListener_Object uObject;
	TPageEventListener_SrcAnchor uSrcAnchor;
	TPageEventListener_IsMapAnchor uIsMapAnchor;
	TPageEventListener_UseMap uUseMap;
	TPageEventListener_Radio uRadio;
	TPageEventListener_Checkbox uCheckbox;
	TPageEventListener_Label uLabel;
	TPageEventListener_ObserveState uObserveState;
	TPageEventListener_Script uScript;
	TPageEventListener_CallBack uCallBack;
	TPageEventListener_Marquee uMarquee;
};
typedef union TPageEventListener_ TPageEventListener;

/* Event */

enum {
	SLIM_PAGEEVENT_TYPEID_NONE			=-1,
	SLIM_PAGEEVENT_TYPEID_FOCUSIN		= 0,
	SLIM_PAGEEVENT_TYPEID_FOCUSOUT,
	SLIM_PAGEEVENT_TYPEID_ACTIVATE,
	SLIM_PAGEEVENT_TYPEID_CLICK,
	SLIM_PAGEEVENT_TYPEID_DBLCLICK,
	SLIM_PAGEEVENT_TYPEID_MOUSEDOWN,
	SLIM_PAGEEVENT_TYPEID_MOUSEUP,
	SLIM_PAGEEVENT_TYPEID_MOUSEOVER,
	SLIM_PAGEEVENT_TYPEID_MOUSEMOVE,
	SLIM_PAGEEVENT_TYPEID_MOUSEOUT,
	SLIM_PAGEEVENT_TYPEID_MOUSEWHEEL,
	SLIM_PAGEEVENT_TYPEID_CONTEXTMENU,
	SLIM_PAGEEVENT_TYPEID_LOAD,
	SLIM_PAGEEVENT_TYPEID_UNLOAD,
	SLIM_PAGEEVENT_TYPEID_ABORT,
	SLIM_PAGEEVENT_TYPEID_ERROR,
	SLIM_PAGEEVENT_TYPEID_SELECT,
	SLIM_PAGEEVENT_TYPEID_CHANGE,
	SLIM_PAGEEVENT_TYPEID_SUBMIT,
	SLIM_PAGEEVENT_TYPEID_RESET,
	SLIM_PAGEEVENT_TYPEID_FOCUS,
	SLIM_PAGEEVENT_TYPEID_BLUR,
	SLIM_PAGEEVENT_TYPEID_RESIZE,
	SLIM_PAGEEVENT_TYPEID_SCROLL,
	SLIM_PAGEEVENT_TYPEID_WML_ACTION,
	SLIM_PAGEEVENT_TYPEID_PICK,
	SLIM_PAGEEVENT_TYPEID_KEYPRESS,
	SLIM_PAGEEVENT_TYPEID_KEYDOWN,
	SLIM_PAGEEVENT_TYPEID_KEYUP,
	SLIM_PAGEEVENT_TYPEID_SCRIPT_SCHEME, /* for javascript: */
	SLIM_PAGEEVENT_TYPEID_SMIL_BEGIN,
	SLIM_PAGEEVENT_TYPEID_SMIL_END,
	SLIM_PAGEEVENT_TYPEID_XUL_MOUSESCROLL,
	SLIM_PAGEEVENT_TYPEID_DOMCONTENTLOADED,
	SLIM_PAGEEVENT_TYPEID_USER,
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	SLIM_PAGEEVENT_TYPEID_ON_APPLICATION_LOAD_ERROR,
	SLIM_PAGEEVENT_TYPEID_ON_METADATA_UPDATE,
	SLIM_PAGEEVENT_TYPEID_ON_METADATA_SEARCH,
#endif
	SLIM_PAGEEVENT_TYPEID_CANPLAY,
	SLIM_PAGEEVENT_TYPEID_CANPLAYTHROUGH,
	SLIM_PAGEEVENT_TYPEID_DURATIONCHANGE,
	SLIM_PAGEEVENT_TYPEID_EMPTIED,
	SLIM_PAGEEVENT_TYPEID_ENDED,
	SLIM_PAGEEVENT_TYPEID_LOADEDDATA,
	SLIM_PAGEEVENT_TYPEID_LOADEDMETADATA,
	SLIM_PAGEEVENT_TYPEID_LOADSTART,
	SLIM_PAGEEVENT_TYPEID_PAUSE,
	SLIM_PAGEEVENT_TYPEID_PLAY,
	SLIM_PAGEEVENT_TYPEID_PLAYING,
	SLIM_PAGEEVENT_TYPEID_PROGRESS,
	SLIM_PAGEEVENT_TYPEID_RATECHANGE,
	SLIM_PAGEEVENT_TYPEID_SEEKED,
	SLIM_PAGEEVENT_TYPEID_SEEKING,
	SLIM_PAGEEVENT_TYPEID_STALLED,
	SLIM_PAGEEVENT_TYPEID_SUSPEND,
	SLIM_PAGEEVENT_TYPEID_TIMEUPDATE,
	SLIM_PAGEEVENT_TYPEID_VOLUMECHANGE,
	SLIM_PAGEEVENT_TYPEID_WAITING,
	SLIM_PAGEEVENT_TYPEID_STORAGE,
#ifdef SLIM_CONFIG_USE_XDM
	SLIM_PAGEEVENT_TYPEID_MESSAGE,
#endif /* SLIM_CONFIG_USE_XDM */
	SLIM_PAGEEVENT_TYPEID_POPSTATE,
	SLIM_PAGEEVENT_TYPEID_ON_STREAM_EVENT,
	SLIM_PAGEEVENT_TYPEID_ON_FULLSCREEN_CHANGE,
	SLIM_PAGEEVENT_TYPEID_ON_CHANNEL_CHANGE_ERROR,
	SLIM_PAGEEVENT_TYPEID_ON_PLAY_STATE_CHANGE,
	SLIM_PAGEEVENT_TYPEID_ON_CHANNEL_CHANGE_SUCCEEDED,
	SLIM_PAGEEVENT_TYPEID_ON_LOW_MEMORY,
	SLIM_PAGEEVENT_TYPEID_ON_APPLICATION_LOADED,
	SLIM_PAGEEVENT_TYPEID_ON_APPLICATION_UNLOADED,
	SLIM_PAGEEVENT_TYPEID_ON_DOWNLOAD_STATE_CHANGE,
	SLIM_PAGEEVENT_TYPEID_ON_PLAY_SPEED_CHANGED,
	SLIM_PAGEEVENT_TYPEID_ON_PLAY_POSITION_CHANGED, 
	SLIM_PAGEEVENT_TYPEID_ON_RECORDING_EVENT,
	SLIM_PAGEEVENT_TYPEID_ON_PROGRAMMES_CHANGED,
	SLIM_PAGEEVENT_TYPEID_ON_PARENTAL_RATING_CHANGE,
	SLIM_PAGEEVENT_TYPEID_ON_PARENTAL_RATING_ERROR,
	SLIM_PAGEEVENT_TYPEID_ON_DRM_MESSAGE_RESULT,
	SLIM_PAGEEVENT_TYPEID_ON_DRM_RIGHTS_ERROR,
	SLIM_PAGEEVENT_TYPEID_ON_CONTENT_PURCHASE,
	SLIM_PAGEEVENT_TYPEID_ON_CONTENT_PURCHASE_MESSAGE_RECEIVED,
	SLIM_PAGEEVENT_TYPES
};

#define SLIM_PAGEEVENT_MATCH_USER_FIELD(in_typeid) ((in_typeid)==SLIM_PAGEEVENT_TYPEID_ON_STREAM_EVENT || (in_typeid)==SLIM_PAGEEVENT_TYPEID_USER)
#define SLIM_PAGEEVENT_IS_STREAM_EVENT(event_type) ((event_type)==SLIM_PAGEEVENT_TYPEID_ON_STREAM_EVENT)
#define SLIM_PAGEEVENT_IS_HBBTV_EVENT(event_type) (((event_type)>=SLIM_PAGEEVENT_TYPEID_ON_STREAM_EVENT) && ((event_type)<SLIM_PAGEEVENT_TYPES))


#define SLIM_PAGEEVENT_FLAG_BUBBLESUP			0x00000001
#define SLIM_PAGEEVENT_FLAG_CANCELABLE			0x00000002
#define SLIM_PAGEEVENT_FLAG_STOPPED				0x00000004
#define SLIM_PAGEEVENT_FLAG_CANCELED			0x00000008
#define SLIM_PAGEEVENT_FLAG_CANCEL_BY_RETVAL	0x00000010
#define SLIM_PAGEEVENT_FLAG_AT_OPTION			0x00000020
#define SLIM_PAGEEVENT_FLAG_AT_OPTGROUP			0x00000040
#define SLIM_PAGEEVENT_FLAG_SELECT_CHANGE		0x00000080
#define SLIM_PAGEEVENT_FLAG_INSIDE_CONTROL		0x00000100
#define SLIM_PAGEEVENT_FLAG_HAS_INVOKER_INFO	0x00000200
#define SLIM_PAGEEVENT_FLAG_CANCELBUBBLE		0x00000400
#define SLIM_PAGEEVENT_FLAG_RETURNVALUE			0x00000800
#define SLIM_PAGEEVENT_FLAG_AT_WINDOW			0x00001000

struct TPageEventType_ {
	slim_int fID;
	slim_int fFlag;
};
typedef struct TPageEventType_ TPageEventType;

typedef slim_bool (*TPageEvent_CloneProc)(TBrowserPane *in_pane, TPageEvent *self, TPageEvent *in_event);
typedef	void (*TPageEvent_TidyProc)(TBrowserPane *in_pane, TPageEvent *self);

#define SLIM_PAGEEVENT_MEMBER_COMMON		\
	SLIM_ROM TPageEventType *fEventType;	\
	TFixedString fEventTypeName;	/* for SLIM_PAGEEVENT_TYPEID_USER */ \
	TPageEvent_CloneProc fCloneProc;		\
	TPageEvent_TidyProc fTidyProc;			\
	slim_pix fTarget;	/* element pix */	\
	slim_int fCurrentFlag;					\
	slim_pix fCurrentTarget;	/* element pix */	\
	slim_pix fCurrentListener;	/* depot pix */	\
	slim_int fEventPhase;					\
	slim_pix fParamHolderPix;				\
	TInvokerInfo fInvokerInfo;				\
	slim_opaque fDispatchEventObj;

struct TPageEvent_Object_ {
	SLIM_PAGEEVENT_MEMBER_COMMON
	slim_int fX, fY;				/* client area coord */
	slim_int fTargetX, fTargetY;	/* target item coord */
	TFixedString fSubType;	/* for user event type */
};
typedef struct TPageEvent_Object_ TPageEvent_Object;

struct TPageEvent_Key_ {
	SLIM_ROM TPageEventType *fEventType;
	TFixedString fEventTypeName;	/* for SLIM_PAGEEVENT_TYPEID_USER */
	TPageEvent_CloneProc fCloneProc;
	TPageEvent_TidyProc fTidyProc;
	slim_pix fTarget;	/* element pix */
	slim_int fCurrentFlag;
	slim_pix fCurrentTarget;	/* element pix */
	slim_pix fCurrentListener;	/* depot pix */
	slim_int fEventPhase;
	slim_pix fParamHolderPix;
	TInvokerInfo fInvokerInfo;
	slim_int fKeyCode;
	slim_int fKeyChar;
	slim_int fModifiers;
};
typedef struct TPageEvent_Key_ TPageEvent_Key;

struct TPageEvent_Mouse_ {
	SLIM_ROM TPageEventType *fEventType;
	TFixedString fEventTypeName;	/* for SLIM_PAGEEVENT_TYPEID_USER */
	TPageEvent_CloneProc fCloneProc;
	TPageEvent_TidyProc fTidyProc;
	slim_pix fTarget;	/* element pix */
	slim_int fCurrentFlag;
	slim_pix fCurrentTarget;	/* element pix */
	slim_pix fCurrentListener;	/* depot pix */
	slim_int fEventPhase;
	slim_pix fParamHolderPix;
	TInvokerInfo fInvokerInfo;
	slim_int fX, fY;					/* client area coord */
	slim_int fTargetX, fTargetY;		/* target item coord */
	slim_int fDocumentX, fDocumentY;	/* document coord */
	slim_int fScreenX, fScreenY;		/* screen coord */
	slim_int fButton;
	slim_int fModifiers;
	slim_pix fRelatedTarget;			/* element pix */
	slim_int fWheelDelta;
	slim_int fDetail;
};
typedef struct TPageEvent_Mouse_ TPageEvent_Mouse;

struct TPageEvent_Form_ {
	SLIM_ROM TPageEventType *fEventType;
	TFixedString fEventTypeName;	/* for SLIM_PAGEEVENT_TYPEID_USER */
	TPageEvent_CloneProc fCloneProc;
	TPageEvent_TidyProc fTidyProc;
	slim_pix fTarget;	/* element pix */
	slim_int fCurrentFlag;
	slim_pix fCurrentTarget;	/* element pix */
	slim_pix fCurrentListener;	/* depot pix */
	slim_int fEventPhase;
	slim_pix fParamHolderPix;
	TInvokerInfo fInvokerInfo;
	slim_int fX, fY;				/* client area coord */
	slim_int fTargetX, fTargetY;	/* target item coord (necessary for image input) */
	slim_pix fForm;		/* depot pix */
	slim_pix fFiredInput;	/* depot pix */
};
typedef struct TPageEvent_Form_ TPageEvent_Form;

struct TPageEvent_Change_ {
	SLIM_ROM TPageEventType *fEventType;
	TFixedString fEventTypeName;	/* for SLIM_PAGEEVENT_TYPEID_USER */
	TPageEvent_CloneProc fCloneProc;
	TPageEvent_TidyProc fTidyProc;
	slim_pix fTarget;	/* element pix */
	slim_int fCurrentFlag;
	slim_pix fCurrentTarget;	/* element pix */
	slim_pix fCurrentListener;	/* depot pix */
	slim_int fEventPhase;
	slim_pix fParamHolderPix;
	TInvokerInfo fInvokerInfo;
	slim_int fFocusFlag;	/* if onChange is not canceled invoke EnterControlEdit/Click */
	TBrowserPane *fFocusPane, *fBlurPane;	/* pix of event target after onChange */
	slim_pix fFocusTarget, fBlurTarget;		/* pix of event target after onChange */
};
typedef struct TPageEvent_Change_ TPageEvent_Change;

enum {
	SLIM_PAGEEVENT_UNLOAD_BY_CHANGECONTENT,
	SLIM_PAGEEVENT_UNLOAD_BY_HISTORY,
	SLIM_PAGEEVENT_UNLOAD_BY_CLOSEWINDOW
};
struct TPageEvent_Unload_ {
	SLIM_ROM TPageEventType *fEventType;
	TFixedString fEventTypeName;	/* for SLIM_PAGEEVENT_TYPEID_USER */
	TPageEvent_CloneProc fCloneProc;
	TPageEvent_TidyProc fTidyProc;
	slim_pix fTarget;	/* element pix */
	slim_int fCurrentFlag;
	slim_pix fCurrentTarget;	/* element pix */
	slim_pix fCurrentListener;	/* depot pix */
	slim_int fEventPhase;
	slim_pix fParamHolderPix;
	TInvokerInfo fInvokerInfo;
	TBrowserPane *fTargetPane;
	slim_int fDescendants;
	slim_int fFiredBy;
	slim_int fBackForw;	/* SLIM_PAGEEVENT_UNLOAD_BY_HISTORY */
	TBrowserWindow *fWindow;	/* SLIM_PAGEEVENT_UNLOAD_BY_CLOSEWINDOW */
	slim_int fCloseBy; /* SLIM_PAGEEVENT_UNLOAD_BY_CLOSEWINDOW */
};
typedef struct TPageEvent_Unload_ TPageEvent_Unload;

/*Structures for each expected parameter list for external OIPF events*/
#define HBBTV_MAX_PARAMS_NUMBER 4

typedef struct THBBTVParam_Entry_
{
	slim_int      nType;
	slim_opaque  pParam;

}THBBTVParam_Entry;

typedef struct TPageEvent_StreamData_
{
	slim_int nCount;
	THBBTVParam_Entry data[HBBTV_MAX_PARAMS_NUMBER];

}TPageEvent_StreamData;

struct TPageEvent_Stream_ {
	SLIM_ROM TPageEventType *fEventType;
	TFixedString fEventTypeName;	/* for SLIM_PAGEEVENT_TYPEID_USER */
	TPageEvent_CloneProc fCloneProc;
	TPageEvent_TidyProc fTidyProc;
	slim_pix fTarget;	/* element pix */
	slim_int fCurrentFlag;
	slim_pix fCurrentTarget;	/* element pix */
	slim_pix fCurrentListener;	/* depot pix */
	slim_int fEventPhase;
	slim_pix fParamHolderPix;
	TInvokerInfo fInvokerInfo;
	TFixedString fEventTypeURL;	/* for SLIM_PAGEEVENT_TYPEID_ON_STREAM_EVENT */
	/* TTree fDataTree; */      /* for additional stream event data */
	TPageEvent_StreamData eventData;
};
typedef struct TPageEvent_Stream_ TPageEvent_Stream;

#ifdef SLIM_CONFIG_USE_WEBSTORAGE
struct TPageEvent_Storage_ {
	SLIM_ROM TPageEventType *fEventType;
	TFixedString fEventTypeName;	/* for SLIM_PAGEEVENT_TYPEID_USER */
	TPageEvent_CloneProc fCloneProc;
	TPageEvent_TidyProc fTidyProc;
	slim_pix fTarget;	/* element pix */
	slim_int fCurrentFlag;
	slim_pix fCurrentTarget;	/* element pix */
	slim_pix fCurrentListener;	/* depot pix */
	slim_int fEventPhase;
	slim_pix fParamHolderPix;
	TInvokerInfo fInvokerInfo;
	TDOMValue fKey; /* TDOMString */
	TDOMValue fOldValue; /* TDOMString */
	TDOMValue fNewValue; /* TDOMString */
	TURLString fURL;
	slim_int fStorageType;
	TDOMValue fStorageObj;
};
typedef struct TPageEvent_Storage_ TPageEvent_Storage;
#endif /* SLIM_CONFIG_USE_WEBSTORAGE*/

#ifdef SLIM_CONFIG_USE_XDM
struct TPageEvent_Message_ {
	SLIM_ROM TPageEventType *fEventType;
	TFixedString fEventTypeName;	/* for SLIM_PAGEEVENT_TYPEID_USER */
	TPageEvent_CloneProc fCloneProc;
	TPageEvent_TidyProc fTidyProc;
	slim_pix fTarget;	/* element pix */
	slim_int fCurrentFlag;
	slim_pix fCurrentTarget;	/* element pix */
	slim_pix fCurrentListener;	/* depot pix */
	slim_int fEventPhase;
	slim_pix fParamHolderPix;
	TInvokerInfo fInvokerInfo;
	TDOMValue fMessageData;
	TDOMValue fOrigin;
	TDOMValue fLastEventId;
	TDOMValue fSource;
	TDOMValue fMessagePortArray;
};
typedef struct TPageEvent_Message_ TPageEvent_Message;
#endif /* SLIM_CONFIG_USE_XDM */

struct TPageEvent_ {
	union {
		TPageEvent_Object Object;
		TPageEvent_Key Key;
		TPageEvent_Mouse Mouse;
		TPageEvent_Form Form;
		TPageEvent_Change Change;
		TPageEvent_Unload Unload;
#ifdef SLIM_CONFIG_USE_WEBSTORAGE
		TPageEvent_Storage Storage;
#endif /* SLIM_CONFIG_USE_WEBSTORAGE*/
#ifdef SLIM_CONFIG_USE_XDM
		TPageEvent_Message Message;
#endif /* SLIM_CONFIG_USE_XDM */
		TPageEvent_Stream Stream;
	} u;
};

/* HBBTV Events parameters */

enum {
		HBBTV_EVENT_PARAM_INT,
		HBBTV_EVENT_PARAM_STRING,
		HBBTV_EVENT_PARAM_STRING_OPTIONAL,
		HBBTV_EVENT_PARAM_OBJ,
		HBBTV_EVENT_PARAM_DOUBLE,
		HBBTV_EVENT_PARAM_END_OF_ENUM
};

typedef struct
{
	slim_int   type;
	slim_char* attr;
	slim_int   attrlen;
} HBBTVParamsInfo;

extern slim_int HBBTVEvent_GetNumberOfParameters(slim_int in_typeid);
extern SLIM_ROM HBBTVParamsInfo* HBBTVEvent_GetParametersInfo(slim_int in_typeid, slim_int param);
extern void TPageDepot_FreeStreamEventData(TPageEvent *in_event);


/* PageEventHolder */

#define SLIM_EVENTHOLDER_FLAG_PREPARED	0x00000001
#define SLIM_EVENTHOLDER_FLAG_WAIT		0x00000002

struct TPageEventHolder_Common_ {
	TPageEvent fPageEvent;
	slim_int fHolderFlag;
};
typedef struct TPageEventHolder_Common_ TPageEventHolder_Common;

struct TPageEventHolder_AWSEvent_ {
	TPageEvent fPageEvent;
	slim_int fHolderFlag;
	TAWSEvent fAWSEvent;
};
typedef struct TPageEventHolder_AWSEvent_ TPageEventHolder_AWSEvent;

struct iTPageEventWait_ {
	slim_int fResult;
	slim_pix fEventPix;
	slim_bool fReturnValue;
};
typedef struct iTPageEventWait_ iTPageEventWait;
typedef iTPageEventWait **TPageEventWait;

struct TPageEventHolder_Wait_ {
	TPageEvent fPageEvent;
	slim_int fHolderFlag;
	TPageEventWait fPageEventWait;
};
typedef struct TPageEventHolder_Wait_ TPageEventHolder_Wait;

union TPageEventHolder_ {
	TPageEventHolder_Common uCommon;
	TPageEventHolder_AWSEvent uAWSEvent;
	TPageEventHolder_Wait uWait;
};
typedef union TPageEventHolder_ TPageEventHolder;

/*
 * FocusTarget
 */
enum {
	SLIM_PAGEFOCUSTARGET_TYPE_IMAGEENTRY = 0,
	SLIM_PAGEFOCUSTARGET_TYPE_NPSTREAMENTRY,
	SLIM_PAGEFOCUSTARGET_TYPE_EVENTTARGET,
	SLIM_PAGEFOCUSTARGET_TYPEs
};
struct TPageImageEntry_ {
	TPageFocusTargetCommon fCommon;
	slim_pix fPageImage;
};
typedef struct TPageImageEntry_ TPageImageEntry;

struct TPageNPStreamEntry_ {
	TPageFocusTargetCommon fCommon;
	slim_pix fPageEmbed;
};
typedef struct TPageNPStreamEntry_ TPageNPStreamEntry;

typedef union TPageFocusTarget_ TPageFocusTarget;
union TPageFocusTarget_ {
	TPageFocusTargetCommon uCommon;
	TPageImageEntry uImageEntry;
	TPageNPStreamEntry uNPStreamEntry;
	TPageEventTarget uEventTarget;
};

/*            */
/* page timer */
/*            */

enum {
	SLIM_PAGETIMER_TYPE_BLINK,
	SLIM_PAGETIMER_TYPE_WMLTIMER,
	SLIM_PAGETIMER_TYPE_SMILTIMER,
	SLIM_PAGETIMER_TYPE_MARQUEE,
	SLIM_PAGETIMER_TYPES
};

#define SLIM_PAGETIMER_FLAG_SCHEDULED			0x00000001
#define SLIM_PAGETIMER_FLAG_PERIODIC			0x00000002

#define SLIM_PAGETIMER_MEMBER_COMMON						\
	slim_int fTimerType;									\
	slim_int fTimerFlag;									\
	slim_int fExpire;

#define SLIM_PAGETIMER_MEMBER_PERIODIC						\
	SLIM_PAGETIMER_MEMBER_COMMON							\
	slim_int fPeriod;

struct TPageTimer_Object_ {
	SLIM_PAGETIMER_MEMBER_COMMON
};
typedef struct TPageTimer_Object_ TPageTimer_Object;

struct TPageTimer_Periodic_ {
	SLIM_PAGETIMER_MEMBER_PERIODIC
};
typedef struct TPageTimer_Periodic_ TPageTimer_Periodic;

struct TPageTimer_Blink_ {
	SLIM_PAGETIMER_MEMBER_COMMON
};
typedef struct TPageTimer_Blink_ TPageTimer_Blink;

enum {
	SLIM_PAGEMARQUEE_REASON_FORMAT,
	SLIM_PAGEMARQUEE_REASON_MOUSEDOWN,
	SLIM_PAGEMARQUEE_REASON_DRAW,
	SLIM_PAGEMARQUEE_REASON_RESUME,
	SLIM_PAGEMARQUEE_REASONS
};
struct TPageTimer_Marquee_ {
	SLIM_PAGETIMER_MEMBER_COMMON
	slim_int fMin, fMax;
	slim_int fX, fY;
	slim_int fCurrentLoop;
	slim_int fCurrentDirection;
	slim_pix fEditorElement;
};
typedef struct TPageTimer_Marquee_ TPageTimer_Marquee;

union TPageTimer_ {
	TPageTimer_Object uObject;
	TPageTimer_Periodic uPeriodic;
	TPageTimer_Blink uBlink;
	TPageTimer_Marquee uMarquee;
};
typedef union TPageTimer_ TPageTimer;


/*              */
/* page blinker */
/*              */

#define SLIM_PAGEBLINKER_FLAG_STOP	0x00000001
#define SLIM_PAGEBLINKER_FLAG_INVAL	0x00000002

struct TPageBlinker_ {
	slim_pix fEditorElement;
	TRect fBoundRect;
	slim_int fBlinkerFlag;
	slim_int fStopTime;
};
typedef struct TPageBlinker_ TPageBlinker;

struct TPageMarquee_ {
	slim_pix fEditorElement;
	slim_pix fPageTimer;
	slim_int fMarqueeFlag;
};
typedef struct TPageMarquee_ TPageMarquee;

#define SLIM_PAGEMARQUEE_FLAG_WAITSTART	0x00000001
#define SLIM_PAGEMARQUEE_FLAG_INVAL		0x00000002
#define SLIM_PAGEMARQUEE_FLAG_UPDATED	0x00000004

struct TPageMarquee_Signal_ {
	slim_pix fEventTarget;
};
typedef struct TPageMarquee_Signal_ TPageMarquee_Signal;

/*             */
/* page thread */
/*             */

enum {
	SLIM_PAGETHREAD_EVENT,
	SLIM_PAGETHREAD_SCHEME,
	SLIM_PAGETHREAD_TIMER,
	SLIM_PAGETHREAD_ELEMENT,
	SLIM_PAGETHREAD_USERSCRIPT,
	SLIM_PAGETHREADS
};

#define SLIM_PAGETHREAD_FLAG_MANUAL	0x00000001	/* manual progress */
#define SLIM_PAGETHREAD_FLAG_INTERRUPT	0x00000002

enum {
	SLIM_PAGETHREAD_STATE_DORMANT,
	SLIM_PAGETHREAD_STATE_QUERY_START_SCRIPT,
	SLIM_PAGETHREAD_STATE_EXECUTE_SCRIPT,
	SLIM_PAGETHREAD_STATES
};

#define SLIM_PAGETHREAD_MEMBER_EXECUTE	\
	slim_int fType;						\
	slim_int fThreadFlag;				\
	slim_int fThreadState;				\
	slim_opaque fThread;				\
	TPageDepotScriptEngine *fEngine;

struct TPageThread_Execute_ {
	SLIM_PAGETHREAD_MEMBER_EXECUTE
};
typedef struct TPageThread_Execute_ TPageThread_Execute;

struct TPageThread_Event_ {
	SLIM_PAGETHREAD_MEMBER_EXECUTE
	slim_pix fCurrentNode;	/* outline_pix */
	slim_pix fCurrentListener;	/* depot_pix */
	slim_int fEventPhase;
	slim_opaque fEventObject;
};

struct TPageThread_Scheme_ {
	SLIM_PAGETHREAD_MEMBER_EXECUTE
	TURLString fExecuteURL;
	slim_int fRequestFlag;
};
typedef struct TPageThread_Scheme_ TPageThread_Scheme;

typedef	void (*PageDepot_NotifyTimerDoneProc)(TPageDepotScriptEngine *self, slim_opaque in_thread, slim_opaque in_userdata, slim_pix in_page_thread_pix, slim_int in_err);

struct TPageThread_Timer_ {
	SLIM_PAGETHREAD_MEMBER_EXECUTE
	slim_opaque fUserData;
	PageDepot_NotifyTimerDoneProc fNotifyTimerDoneProc;
};
typedef struct TPageThread_Timer_ TPageThread_Timer;

struct TPageThread_Element_ {
	SLIM_PAGETHREAD_MEMBER_EXECUTE
	slim_pix fPageScript;
};
typedef struct TPageThread_Element_ TPageThread_Element;

typedef slim_int (*TPageThread_UserScript_NewThreadProc)(TPageDepot *self, slim_pix in_page_thread_pix, TPageDepotScriptEngine **out_engine, slim_opaque *out_thread);

#ifdef SLIM_CONFIG_LOOM_DEBUG
typedef void (*TPageDepot_AddScriptProc)(slim_handle arg,TPageDepot* in_pane, slim_pix in_pagescriptpix,slim_int in_scriptType,TURLString in_urlstring);
typedef void (*TPageDepot_OnTidyScriptsProc)(slim_handle arg,TPageDepot* in_pagedepot);
typedef void (*TPageDepot_AppendScriptSourceProc)(slim_handle arg,TPageDepot* in_pane, slim_pix in_pagescriptpix,TString in_source);
#endif

struct TPageThread_UserScript_ {
	SLIM_PAGETHREAD_MEMBER_EXECUTE
	slim_opaque fUserData;
	TPageThread_UserScript_NewThreadProc fNewThreadProc;
};
typedef struct TPageThread_UserScript_ TPageThread_UserScript;

union TPageThread_ {
	TPageThread_Execute uExecute;
	TPageThread_Event uEvent;
	TPageThread_Scheme uScheme;
	TPageThread_Timer uTimer;
	TPageThread_Element uElement;
	TPageThread_UserScript uUserScript;
};
typedef union TPageThread_ TPageThread;

/*             */
/* page script */
/*             */

#define SLIM_PAGESCRIPT_FLAG_EMBEDDED	0x00000001
#define SLIM_PAGESCRIPT_FLAG_EXTERNAL	0x00000002
#define SLIM_PAGESCRIPT_FLAG_DEFER		0x00000004
#define SLIM_PAGESCRIPT_FLAG_DEFER_STARTED	0x00000008
#define SLIM_PAGESCRIPT_FLAG_ELEMENT_DELETED	0x00000010
#define SLIM_PAGESCRIPT_FLAG_EXECUTE_STARTED	0x00000020
#define SLIM_PAGESCRIPT_FLAG_EXECUTE_DONE	0x00000040

struct TPageScript_ {
	slim_int fScriptFlag;
	slim_pix fOutlinePix;
	slim_pix fInclusionPix;
	slim_int fLineNumber;
	slim_int fUseCount;
	slim_int fCharset;
};
typedef struct TPageScript_ TPageScript;

/*
 * PageDepotScriptEngine
 */
struct TPageScriptInfo_ {
	slim_int fLineNumber;
	slim_int fContentType;
	#ifdef SLIM_CONFIG_LOOM_DEBUG
	slim_pix fScriptPix;
	#endif
	TURLString fURL;
	slim_int fCharset;
};
typedef struct TPageScriptInfo_ TPageScriptInfo;

enum {
	SLIM_DEPOT_NOTIFY_MUTATION_RESET,
	SLIM_DEPOT_NOTIFY_MUTATION_CHAIN,
	SLIM_DEPOT_NOTIFY_MUTATION_UNCHAIN,
	SLIM_DEPOT_NOTIFY_MUTATION_SPLITTEXT,
	SLIM_DEPOT_NOTIFY_MUTATIONS
};

/* class */
typedef slim_bool (*TPageDepotScriptEngine_InitializeProc)
	(TPageDepotScriptEngineClass *in_class, TNSPlugin *in_plugin);
typedef	slim_bool (*TPageDepotScriptEngine_SetNavigatorAttrProc)(TPageDepotScriptEngineClass *in_class, slim_int in_attr, slim_opaque in_value);
typedef	void (*TPageDepotScriptEngine_NotifyFinalizeProc)(TPageDepotScriptEngineClass *in_class);
typedef	void (*TPageDepotScriptEngine_FinalizeProc)(TPageDepotScriptEngineClass *in_class);
typedef	void (*TPageDepotScriptEngine_NotifyDeletePaneProc)(TPageDepotScriptEngineClass *in_class, TBrowserPane *in_pane, slim_bool in_delete);
typedef	void (*TPageDepotScriptEngine_QueryDeleteNodeProc)(TPageDepotScriptEngineClass *in_class, TNetDoc *in_netdoc, slim_pix in_pix, slim_bool *out_can_delete);
typedef	void (*TPageDepotScriptEngine_NotifyMutationProc)(TPageDepotScriptEngineClass *in_class, TNetDoc *in_netdoc, slim_int in_ntfy_type, slim_pix in_node_pix, slim_pix in_node2_pix, slim_pix in_node3_pix);
typedef	slim_int (*TPageDepotScriptEngine_PreProgressProc)(TPageDepotScriptEngineClass *in_class);
typedef	slim_int (*TPageDepotScriptEngine_PostProgressProc)(TPageDepotScriptEngineClass *in_class);
#ifdef SLIM_CONFIG_RECOVER_MEMORYCRISIS_FROMJSGC
typedef	slim_bool (*TPageDepotScriptEngine_RecoverMemoryCrisis)(slim_opaque in_arg, slim_int in_size);
#endif
#ifdef SLIM_CONFIG_USE_GEOLOCATION
typedef slim_int (*TPageDepotScriptEngine_NotifyGeolocationPositionProc)(TPageDepotScriptEngineClass *in_class, TGeolocationAsyncInfo in_async_info,
																		 TBrowserPane *in_pane, slim_int in_result_type, slim_opaque in_result_data);
#endif /* SLIM_CONFIG_USE_GEOLOCATION */

/* instance */
typedef	slim_bool (*TPageDepotScriptEngine_NewContextProc)
	(TPageDepotScriptEngine *self, TPageOutline *in_page, TContentParserStore *in_parser, TBrowserPane *in_pane);
typedef	slim_opaque (*TPageDepotScriptEngine_StartThreadProc)(TPageDepotScriptEngine *self, slim_char *in_script, slim_int in_len, TPageScriptInfo *in_info);
typedef	slim_int (*TPageDepotScriptEngine_ParseUserScriptProc)(TPageDepotScriptEngine *self, slim_char *in_script, slim_int in_len, TPageScriptInfo *in_info, slim_opaque *out_thread);
typedef	slim_int (*TPageDepotScriptEngine_ProgressProc)(TPageDepotScriptEngine *self, slim_bool in_pagemake);
typedef	slim_int (*TPageDepotScriptEngine_ThreadProgressProc)(TPageDepotScriptEngine *self, slim_opaque in_thread);
typedef	void (*TPageDepotScriptEngine_StopThreadProc)(TPageDepotScriptEngine *self, slim_opaque in_thread);
typedef	void (*TPageDepotScriptEngine_DeleteContextProc)(TPageDepotScriptEngine *self);
typedef slim_opaque (*TPageDepotScriptEngine_NewEventObjProc)(TPageDepotScriptEngine *self, TPageEvent *in_event);
typedef void (*TPageDepotScriptEngine_DeleteEventObjProc)(TPageDepotScriptEngine *self, slim_opaque in_event_obj);
typedef	slim_opaque (*TPageDepotScriptEngine_StartEventThreadProc)
	(TPageDepotScriptEngine *self, slim_char *in_str, slim_int in_len, TPageScriptInfo *in_info, slim_opaque in_function, TPageThread_Event *in_page_thread);
typedef void (*TPageDepotScriptEngine_StopEventThreadProc)(TPageDepotScriptEngine *self, slim_opaque in_thread, TPageEvent *inout_event);
typedef slim_bool (*TPageDepotScriptEngine_IsThreadRunningProc)(TPageDepotScriptEngine *self, slim_opaque in_thread);
typedef void (*TPageDepotScriptEngine_DeleteFuncObjProc)(TPageDepotScriptEngine *self, slim_opaque in_func_obj);
typedef void (*TPageDepotScriptEngine_AbortProc)(TPageDepotScriptEngine *self);

struct TPageDepotScriptEngineClass_ {
	slim_int fType;	/* mime type of this script */
	TDOMBindClass fDOMBindClass;
	TBrowser *fBrowser;
	slim_int fMaxStayTime;

	/* class */
	TPageDepotScriptEngine_InitializeProc fInitialize;
	TPageDepotScriptEngine_SetNavigatorAttrProc fSetNavigatorAttr;
	TPageDepotScriptEngine_NotifyFinalizeProc fNotifyFinalize;
	TPageDepotScriptEngine_FinalizeProc fFinalize;
	TPageDepotScriptEngine_NotifyDeletePaneProc fNotifyDeletePane;
	TPageDepotScriptEngine_QueryDeleteNodeProc fQueryDeleteNode;
	TPageDepotScriptEngine_NotifyMutationProc fNotifyMutation;
	TPageDepotScriptEngine_PreProgressProc fPreProgress;
	TPageDepotScriptEngine_PostProgressProc fPostProgress;
#ifdef SLIM_CONFIG_RECOVER_MEMORYCRISIS_FROMJSGC
	TPageDepotScriptEngine_RecoverMemoryCrisis fRecoverMemoryCrisis;
#endif
#ifdef SLIM_CONFIG_USE_GEOLOCATION
	TPageDepotScriptEngine_NotifyGeolocationPositionProc fNotifyGeolocationPosition;
#endif /* SLIM_CONFIG_USE_GEOLOCATION */
	/* method */
	TPageDepotScriptEngine_NewContextProc fNewContext;
	TPageDepotScriptEngine_StartThreadProc fStartThread;
	TPageDepotScriptEngine_ParseUserScriptProc fParseUserScript;
	TPageDepotScriptEngine_ProgressProc fProgress;
	TPageDepotScriptEngine_ThreadProgressProc fThreadProgress;
	TPageDepotScriptEngine_StopThreadProc fStopThread;
	TPageDepotScriptEngine_DeleteContextProc fDeleteContext;
	TPageDepotScriptEngine_NewEventObjProc fNewEventObj;
	TPageDepotScriptEngine_DeleteEventObjProc fDeleteEventObj;
	TPageDepotScriptEngine_StartEventThreadProc fStartEventThread;
	TPageDepotScriptEngine_StopEventThreadProc fStopEventThread;
	TPageDepotScriptEngine_IsThreadRunningProc fIsThreadRunning;
	TPageDepotScriptEngine_DeleteFuncObjProc fDeleteFuncObj;
	TPageDepotScriptEngine_AbortProc fAbort;
};

struct TPageDepotScriptEngine_ {
	TPageDepotScriptEngineClass *fClass;
    slim_opaque fContext;
	TDOMBind fDOMBind;
};

/*           */
/* page form */
/*           */

struct TPageForm_ {
	TFixedString fActionURL;		/* action url */
	TString fFormName;			/* form name attribute */
	TString fFormID;			/* form ID attribute */
	TFixedString fTarget;		/* target pane name */
	TString fAccept;			/* accept */
	slim_int fAcceptCharSet;	/* accept charset */
	slim_short fMethod;			/* SLIM_CONTENT_METHOD_GET or POST */
	slim_short fPostEncoding; 	/* post string encoding */
	slim_pix fOutlinePix;		/* for DOM */
	slim_pix fEditorElement;
};
typedef struct TPageForm_ TPageForm;

/*                */
/* Validity State */
/*                */

struct TValidityState_ {
	slim_bool fValueMissing;
	slim_bool fTypeMismatch;
	slim_bool fPatternMismatch;
	slim_bool fTooLong;
	slim_bool fRangeUnderflow;
	slim_bool fRangeOverflow;
	slim_bool fStepMismatch;
	slim_bool fCustomError;
	slim_bool fValid;
};
typedef struct TValidityState_ TValidityState;

enum {
	SLIM_PAGEINPUT_TEXT,
	SLIM_PAGEINPUT_PASSWORD,
	SLIM_PAGEINPUT_CHECKBOX,
	SLIM_PAGEINPUT_RADIO,
	SLIM_PAGEINPUT_SUBMIT,
	SLIM_PAGEINPUT_RESET,
	SLIM_PAGEINPUT_FILE,
	SLIM_PAGEINPUT_HIDDEN,
	SLIM_PAGEINPUT_IMAGE,
	SLIM_PAGEINPUT_BUTTON,
	SLIM_PAGEINPUT_TEXTAREA,
	SLIM_PAGEINPUT_SELECT,
	SLIM_PAGEINPUT_OPTION,
	SLIM_PAGEINPUT_OPTGROUP,
	SLIM_PAGEINPUT_SCROLLBAR,
	SLIM_PAGEINPUT_NUMBER,
	SLIM_PAGEINPUT_DATETIME,
	SLIM_PAGEINPUT_DATE,
	SLIM_PAGEINPUT_MONTH,
	SLIM_PAGEINPUT_WEEK,
	SLIM_PAGEINPUT_TIME,
	SLIM_PAGEINPUT_DATETIME_LOCAL,
	SLIM_PAGEINPUT_DATALIST,
	SLIM_PAGEOUTPUT,
	SLIM_FORMCONTROL_TYPES
};

enum {
	SLIM_PAGEINPUT_WRAP_DEFAULT,
	SLIM_PAGEINPUT_WRAP_OFF,
	SLIM_PAGEINPUT_WRAP_SOFT,
	SLIM_PAGEINPUT_WRAP_HARD,
	SLIM_PAGEINPUT_WRAP_TYPES
};

/* input flags */
	/* CURRENT: current, DEFAULT: specified, INITIAL: for onChange */
	/* common */
#define SLIM_PAGEINPUT_FLAG_INHIBIT_CREATE		0x00000001
#define SLIM_PAGEINPUT_FLAG_VISIBLE_VIEWABLE	0x00000002
#define SLIM_PAGEINPUT_FLAG_PENDING_NTFYFOCUS	0x00000004
#define SLIM_PAGEINPUT_FLAG_READONLY			0x00000008
#define SLIM_PAGEINPUT_FLAG_DISABLED			0x00000010
	/* RADIOBUTTON, CHECKBOX */
#define SLIM_PAGEINPUT_FLAG_CURRENT_CHECKED		0x00000020
#define SLIM_PAGEINPUT_FLAG_DEFAULT_CHECKED		0x00000040
#define SLIM_PAGEINPUT_FLAG_INITIAL_CHECKED		0x00000080
	/* SELECT */
#define SLIM_PAGEINPUT_FLAG_MULTIPLE			0x00000100
	/* OPTION */
#define SLIM_PAGEINPUT_FLAG_CURRENT_SELECTED	0x00000200
#define SLIM_PAGEINPUT_FLAG_DEFAULT_SELECTED	0x00000400
#define SLIM_PAGEINPUT_FLAG_INITIAL_SELECTED	0x00000800
	/* TEXT, PASSWORD, TEXTAREA, FILE */
#define SLIM_PAGEINPUT_FLAG_INPUT_REQUIRED		0x00001000
#define SLIM_PAGEINPUT_FLAG_VALUE_RECALLED		0x00002000
#define SLIM_PAGEINPUT_FLAG_SELECT_CLOSED		0x00004000
	/* HTML5 */
#define SLIM_PAGEINPUT_FLAG_REQUIRED			0x00008000

	/* NUMBER, DATETIME, MONTH, WEEK, TIME, DATETIME_LOCAL */
enum {
	SLIM_PAGEINPUT_FLOAT_NONE = 0,
	SLIM_PAGEINPUT_FLOAT_ANY,
	SLIM_PAGEINPUT_FLOAT_NUMBER,
	SLIM_PAGEINPUT_FLOAT_TYPES
};

struct TPageInputFloatAttr_ {
	slim_double fValue;
	slim_int fType;
};
typedef struct TPageInputFloatAttr_ TPageInputFloatAttr;

#define SLIM_FORMCONTROL_MEMBER_COMMON	\
	slim_int fControlType;				\
	slim_int fControlFlag;				\
	slim_pix fOutlinePix;				\
	slim_pix fFormPix;					\
	TString fName;						\
	TString fDefaultValue;

#define SLIM_PAGEINPUT_MEMBER_COMMON	\
	SLIM_FORMCONTROL_MEMBER_COMMON		\
	TString fValue;			/* for current */	\
	slim_int fInputType;				\
	slim_int fInputFlag;				\
	TAWSControl fAWSControl;	/* for OPTION and OPTGROUP, select control is assigned */	\
	slim_int fCharset;					\
	TColor fColor;						\
	TColor fBackgroundColor;			\
	TValidityState fValidity;			\
	slim_pix fDataListPix;

#define SLIM_PAGEINPUT_MEMBER_REPLACED	\
	SLIM_PAGEINPUT_MEMBER_COMMON		\
	slim_int fWidth;					\
	slim_int fHeight;					\
	slim_int fNaturalWidth;				\
	slim_int fNaturalHeight;			

	/* value is string type */
#define SLIM_PAGEINPUT_MEMBER_STRING	\
	SLIM_PAGEINPUT_MEMBER_REPLACED		\
	TString fInitialValue;	/* for onChange */	\
	TString fInputRestrictionArgs;		\
	slim_int fSize;						\
	TString fMax;	/* for HTML5 */		\
	TString fMin;	/* for HTML5 */		\
	slim_int fMaxLength;	/* for TEXT, PASSWORD, FILE */	\
	TString fInputModeValue;		/* for TEXT, PASSWORD, TEXTAREA */ \
	TString fPattern;		/* for HTML5 */	\
	TPageInputFloatAttr fStep;	/* fot NUMBER, DATETIME, MONTH, WEEK, TIME, DATETIME_LOCAL */ \
	TString fPlaceholder;			/* for TEXT, PASSWORD, TEXTAREA of HTML5 */

/* Option, OptGroup */
#define SLIM_PAGEINPUT_MEMBER_SELECTITEM	\
	SLIM_PAGEINPUT_MEMBER_COMMON	\
	slim_pix fSelectPix;	\
	slim_pix fOptGroupPix;	\
	TString fLabel;

struct TFormControl_Common_ {
	SLIM_FORMCONTROL_MEMBER_COMMON
	};
typedef struct TFormControl_Common_ TFormControl_Common;

/* Select, DataList */
#define SLIM_PAGEINPUT_MEMBER_SELECT	\
	SLIM_PAGEINPUT_MEMBER_REPLACED		\
	slim_int fSize;						\
	slim_int fLength;					\
	slim_int fOptIndexCookie;	/* to avoid calling TPageDepot_OptionIndex() for speedup */

struct TPageInput_Common_ {
	SLIM_PAGEINPUT_MEMBER_COMMON
};
typedef struct TPageInput_Common_ TPageInput_Common;

struct TPageInput_Replaced_ {
	SLIM_PAGEINPUT_MEMBER_REPLACED
};
typedef struct TPageInput_Replaced_ TPageInput_Replaced;

struct TPageInput_String_ {
	SLIM_PAGEINPUT_MEMBER_STRING
};
typedef struct TPageInput_String_ TPageInput_String;

struct TPageInput_Text_ {
	SLIM_PAGEINPUT_MEMBER_STRING
};
typedef struct TPageInput_Text_ TPageInput_Text;

struct TPageInput_Password_ {
	SLIM_PAGEINPUT_MEMBER_STRING
};
typedef struct TPageInput_Password_ TPageInput_Password;

struct TPageInput_TextArea_ {
	SLIM_PAGEINPUT_MEMBER_STRING
	slim_int fRows;
	slim_int fCols;
};
typedef struct TPageInput_TextArea_ TPageInput_TextArea;

struct TPageInput_Hidden_ {
	SLIM_PAGEINPUT_MEMBER_STRING
};
typedef struct TPageInput_Hidden_ TPageInput_Hidden;

struct TPageInput_File_ {
	SLIM_PAGEINPUT_MEMBER_STRING
	TString fAccept;
};
typedef struct TPageInput_File_ TPageInput_File;

struct TPageInput_Submit_ {
	SLIM_PAGEINPUT_MEMBER_REPLACED
};
typedef struct TPageInput_Submit_ TPageInput_Submit;

struct TPageInput_Reset_ {
	SLIM_PAGEINPUT_MEMBER_REPLACED
};
typedef struct TPageInput_Reset_ TPageInput_Reset;

struct TPageInput_Button_ {
	SLIM_PAGEINPUT_MEMBER_REPLACED
};
typedef struct TPageInput_Button_ TPageInput_Button;

struct TPageInput_Image_ {
	SLIM_PAGEINPUT_MEMBER_REPLACED
};
typedef struct TPageInput_Image_ TPageInput_Image;

struct TPageInput_CheckBox_ {
	SLIM_PAGEINPUT_MEMBER_REPLACED
};
typedef struct TPageInput_CheckBox_ TPageInput_CheckBox;

struct TPageInput_Radio_ {
	SLIM_PAGEINPUT_MEMBER_REPLACED
};
typedef struct TPageInput_Radio_ TPageInput_Radio;

struct TPageInput_Select_ {
	SLIM_PAGEINPUT_MEMBER_SELECT
};
typedef struct TPageInput_Select_ TPageInput_Select;

struct TPageInput_SelectItem_ {
	SLIM_PAGEINPUT_MEMBER_SELECTITEM
};
typedef struct TPageInput_SelectItem_ TPageInput_SelectItem;

struct TPageInput_Option_ {
	SLIM_PAGEINPUT_MEMBER_SELECTITEM
	TString fCDATA;
};
typedef struct TPageInput_Option_ TPageInput_Option;

struct TPageInput_OptGroup_ {
	SLIM_PAGEINPUT_MEMBER_SELECTITEM
	slim_opaque fAWSOptGroup;
};
typedef struct TPageInput_OptGroup_ TPageInput_OptGroup;

struct TPageInput_Number_ {
	SLIM_PAGEINPUT_MEMBER_STRING
};
typedef struct TPageInput_Number_ TPageInput_Number;

struct TPageInput_DateTime_ {
	SLIM_PAGEINPUT_MEMBER_STRING
};
typedef struct TPageInput_DateTime_ TPageInput_DateTime;

struct TPageInput_Date_ {
	SLIM_PAGEINPUT_MEMBER_STRING
};
typedef struct TPageInput_Date_ TPageInput_Date;

struct TPageInput_Month_ {
	SLIM_PAGEINPUT_MEMBER_STRING
};
typedef struct TPageInput_Month_ TPageInput_Month;

struct TPageInput_Week_ {
	SLIM_PAGEINPUT_MEMBER_STRING
};
typedef struct TPageInput_Week_ TPageInput_Week;

struct TPageInput_Time_ {
	SLIM_PAGEINPUT_MEMBER_STRING
};
typedef struct TPageInput_Time_ TPageInput_Time;

struct TPageInput_DateTime_Local_ {
	SLIM_PAGEINPUT_MEMBER_STRING
};
typedef struct TPageInput_DateTime_Local_ TPageInput_DateTime_Local;

struct TPageInput_DataList_ {
	SLIM_PAGEINPUT_MEMBER_SELECT
};
typedef struct TPageInput_DataList_ TPageInput_DataList;

union TFormControl_ {
	TFormControl_Common uCommon;
	TPageInput_Common uInputCommon;
	TPageInput_Replaced uReplaced;
	TPageInput_String uString;
	TPageInput_Text uText;
	TPageInput_Password uPassword;
	TPageInput_TextArea uTextArea;
	TPageInput_Hidden uHidden;
	TPageInput_File uFile;
	TPageInput_Submit uSubmit;
	TPageInput_Reset uReset;
	TPageInput_Button uButton;
	TPageInput_Image uImage;
	TPageInput_CheckBox uCheckBox;
	TPageInput_Radio uRadio;
	TPageInput_Select uSelect;
	TPageInput_SelectItem uSelectItem;
	TPageInput_Option uOption;
	TPageInput_OptGroup uOptGroup;
	TPageInput_DataList uDataList;
};
typedef union TFormControl_ TFormControl;
#define TPageInput TFormControl
#define TPageOutput TFormControl

struct TPageInputInfo_ {
	slim_pix fOutlinePix;			/* common */
	slim_pix fFormPix;				/* common */
	slim_pix fSelectPix;			/* for OPTION and OPTGROUP */
	slim_pix fOptGroupPix;			/* for OPTION and OPTGROUP */
	slim_pix fNextPageInputPix;		/* common */
	slim_int fInputType;			/* common */
	slim_int fCharset;
	slim_split_ss fAccept;			/* for FILE */
	slim_split_ss fName, fDefaultValue;	/* common, .s == slim_nil means not to be specified */
	slim_split_ss fPattern;			/* for HTML5 */
	slim_int fSize;					/* common, 0 means not to be specified (for TEXTAREA, specify wrap mode) */
	slim_int fMaxLength;			/* common, 0 means not to be specified */
	slim_split_ss fMax;			/* for HTML5 new attribute */
	slim_split_ss fMin;			/* for HTML5 new attribute */
	slim_split_ss fPlaceholder;		/* for HTML5 new attribute */
	slim_bool fDisabled;			/* common */
	slim_bool fReadonly;
	slim_bool fRequired;			/* for HTML5 new attribute */
	slim_int fAccessKey;			/* common */
	slim_int fTabIndex;			/* common */
	slim_bool fDefaultChecked;		/* for RADIO, CHECKBOX */
	slim_bool fDefaultSelected;		/* for OPTION */
	slim_int fRows;					/* for TEXTAREA */
	slim_int fCols;					/* for TEXTAREA */
	slim_split_ss fSrc;				/* for IMAGE .s == slim_nil means not to be specified */
	slim_bool fMultiple;			/* for SELECT */
	slim_int fOptions;				/* for SELECT */
	slim_split_ss fLabel;			/* for OPTION, OPTGROUP */
	slim_split_ss fCDATA;			/* for OPTION */
	slim_split_ss fAlt;				/* for IMAGE .s == slim_nil means not to be specified */
	TPageInputFloatAttr fStep;		/* fot NUMBER, DATETIME, MONTH, WEEK, TIME, DATETIME_LOCAL */
	slim_pix fPageFont;
	slim_int fInputRestriction;
	slim_split_ss fInputRestrictionArgs;
	slim_bool fInputRequired;
	TColor fColor;
	TColor fBackgroundColor;
	slim_int fDirection;
	slim_int fUnicodeBidi;
	slim_split_ss fInputModeValue;
	slim_bool fAutofocus;			/* for HTML5 new attribute */
};
typedef struct TPageInputInfo_ TPageInputInfo;

struct TPageOutputInfo_ {
	slim_int fCharset;
	slim_pix fOutlinePix;			/* common */
	slim_pix fFormPix;				/* common */
	slim_pix fNextPageOutputPix;		/* common */
	slim_split_ss fName;	/* common, .s == slim_nil means not to be specified */
};
typedef struct TPageOutputInfo_ TPageOutputInfo;

enum {
	SLIM_PAGEINPUT_VALUE_TEXT,
	SLIM_PAGEINPUT_VALUE_CHECKED,
	SLIM_PAGEINPUT_VALUE_SELECTED,
	SLIM_PAGEINPUT_VALUE_OPTION_TEXT,
	SLIM_PAGEINPUT_VALUE_OPTGROUP_LABEL,
	SLIM_PAGEINPUT_VALUE_FILE_FULLPATH,
	SLIM_PAGEINPUT_VALUE_FILE_MIMETYPE,
	SLIM_PAGEINPUT_VALUE_SCROLLBAR,
	SLIM_PAGEINPUT_VALUE_PLACEHOLDER,
	SLIM_PAGEINPUT_VALUE_LIST,
	SLIM_PAGEINPUT_VALUE_OPTION_LABEL,
	SLIM_PAGEINPUT_VALUE_DVALUE,
	SLIM_PAGEINPUT_VALUE_DMAX,
	SLIM_PAGEINPUT_VALUE_DMAXVALUE,
	SLIM_PAGEINPUT_STYLE_DISABLED,
	SLIM_PAGEINPUT_STYLE_OPTION_DISABLED,
	SLIM_PAGEINPUT_STYLE_OPTGROUP_DISABLED,
	SLIM_PAGEINPUT_STYLE_READONLY,
	SLIM_PAGEINPUT_STYLE_REQUIRED,
	SLIM_PAGEINPUT_STYLE_MAXLENGTH,
	SLIM_PAGEINPUT_STYLE_SELECT,
	SLIM_PAGEINPUT_STYLE_COLOR,
	SLIM_PAGEINPUT_STYLE_AWSFONT,
	SLIM_PAGEINPUT_STYLE_NATURALSIZE,
	SLIM_PAGEINPUT_STYLE_SIZE,
	SLIM_PAGEINPUT_STYLE_TEXTALIGN,
	SLIM_PAGEINPUT_STYLE_TEXTINDENT,
	SLIM_PAGEINPUT_STYLE_TEXTDECORATION,
	SLIM_PAGEINPUT_STYLE_WHITESPACE,
	SLIM_PAGEINPUT_STYLE_OVERFLOW,
	SLIM_PAGEINPUT_STYLE_SCROLLBARCOLOR,
	SLIM_PAGEINPUT_STYLE_DRAWTYPE,
	SLIM_PAGEINPUT_STYLE_FRAMEBORDER,
	SLIM_PAGEINPUT_STYLE_NORESIZE,
	SLIM_PAGEINPUT_STYLE_LINEHEIGHT,
	SLIM_PAGEINPUT_VALUES
};

struct TPageInputValue_ {
	slim_int fValueType;
	union {
		struct {
			TString fText;
			slim_int fCharset;
			slim_bool fSubmit;
			/* fSubmit: submit in HARD wrap mode, newlines should be inserted by AWS */ 
		} fText;
		slim_bool fChecked;
		struct {
			slim_bool fSelected;
			slim_int fIndex;
		} fOption;
		struct {
			TString fText;
			slim_int fCharset;
			slim_int fIndex;
		} fOptionText;
		struct {
			TString fLabel;
			slim_int fCharset;
			slim_int fIndex;
		} fOptionLabel;
		slim_bool fDisabled;
		struct {
			slim_bool fDisabled;
			slim_int fIndex;
		} fOptionDisabled;
		slim_bool fReadonly;
		slim_bool fRequired;
		slim_int fMaxLength;
		TString fMax;
		TString fMin;
		struct {
			TColor fColor;
			TColor fBackgroundColor;
		} fColor;
		TAWSFont fAWSFont;
		struct {
			TAWSControlInfo *fAWSControlInfo;
			slim_int fWidth;
			slim_int fHeight;
			slim_int fBorderWidth[4];
			slim_int fPadding[4];
		} fNaturalSize;
		struct {
			slim_int fWidth;
			slim_int fHeight;
			slim_int fBorderWidth[4];
			slim_int fPadding[4];
		} fSize;
		struct {
			TString fLabel;
			slim_int fCharset;
			slim_opaque fAWSOptGroup;
		} fOptGroupLabel;
		struct {
			slim_bool fDisabled;
			slim_opaque fAWSOptGroup;
		} fOptGroupDisabled;
		TString fFullPath;
		TString fMIMEType;
		TColor fBorderColor[4];
		slim_int fBorderStyle[4];
		slim_int fTextIndent;
		slim_int fTextDecoration;
		slim_int fWhiteSpace;
		struct {
			slim_int fOverflowX;
			slim_int fOverflowY;
		} fOverflow;
		slim_int fTextAlign;
		slim_int fLineHeight;
		struct {
			TColor f3DLight;
			TColor fArrow;
			TColor fBase;
			TColor fDarkShadow;
			TColor fFace;
			TColor fHighLight;
			TColor fShadow;
		} fScrollBarColor;
		struct {
			slim_int fStart;
			slim_int fLength;
			slim_int fDenom;
		} fScrollBar;
		TAWSControl fDataList;
		slim_bool fFrameBorder;
		slim_bool fNoResize;
		struct {
			slim_double fMax;
			slim_double fValue;
		} fDouble;
	} u;
};

/*            */
/* page embed */
/*            */

#define SLIM_PAGEEMBED_FLAG_INHIBIT_CREATE		0x00000001
#define SLIM_PAGEEMBED_FLAG_VISIBLE_VIEWABLE	0x00000002
#define SLIM_PAGEEMBED_FLAG_INHIBIT_REQUEST		0x00000004

struct TPageEmbed_ {
	slim_int fEmbedFlag;
	slim_pix fOutlinePix;
	slim_pix fNPStreamInclusionPix;
	slim_pix fPluginPix;
};
typedef struct TPageEmbed_ TPageEmbed;

/*               */
/* page progress */
/*               */

struct TPageProg_ {
	slim_pix fFormPix;
	slim_double fValue;
	slim_double fMax;
	TAWSControl fAWSControl;
};
typedef struct TPageProg_ TPageProg;

/*            */
/* page frame */
/*            */

#define SLIM_PAGEFRAME_FLAG_FRAMESET			0x00000001
#define SLIM_PAGEFRAME_FLAG_IFRAME				0x00000002
#define SLIM_PAGEFRAME_FLAG_INHIBIT_CREATE		0x00000004
#define SLIM_PAGEFRAME_FLAG_VISIBLE_VIEWABLE	0x00000008
#define SLIM_PAGEFRAME_FLAG_NORESIZE			0x00000010
#define SLIM_PAGEFRAME_FLAG_FRAMEBORDER			0x00000020
#define SLIM_PAGEFRAME_FLAG_ONLOAD_DONE			0x00000040
#define SLIM_PAGEFRAME_FLAG_CLOSED				0x00000080
#define SLIM_PAGEFRAME_FLAG_PSEUDO_FRAME		0x00000100
#define SLIM_PAGEFRAME_FLAG_FILL_WIDTH			0x00000200
#define SLIM_PAGEFRAME_FLAG_STRETCH_WIDTH		0x00000400
#define SLIM_PAGEFRAME_FLAG_SHRINK_WIDTH		0x00000800
#define SLIM_PAGEFRAME_FLAG_STRETCH_HEIGHT		0x00001000
#define SLIM_PAGEFRAME_FLAG_SHRINK_HEIGHT		0x00002000
#define SLIM_PAGEFRAME_FLAG_ZERO_WIDTH			0x00004000
#define SLIM_PAGEFRAME_FLAG_ZERO_HEIGHT			0x00008000
#define SLIM_PAGEFRAME_FLAG_COLLAPSE_ZEROSIZE	0x00010000
#define SLIM_PAGEFRAME_FLAG_DESELECTING			0x00020000

#define SLIM_PAGEFRAME_MEMBER_COMMON																			\
	slim_int fFrameFlag;																						\
	TBrowserPane *fBrowserPane;	/* may be slim_nil, when cols or rows are too small for number of frame tags */	\
	slim_pix fOutlinePix;																						\
	TColor fBorderColor;		/* <frame> <frameset> */														\
	slim_int fComputedWidth;	/* IFrame, FlxFrame, FlxFrameSet */												\
	slim_int fComputedHeight;	/* IFrame, FlxFrame, FlxFrameSet */												\

struct TPageFrameBase_ {
	SLIM_PAGEFRAME_MEMBER_COMMON
};
typedef struct TPageFrameBase_ TPageFrameBase;

struct TPageFrame_ {
	SLIM_PAGEFRAME_MEMBER_COMMON
	TFixedString fFrameName;
	TURLString fSourceURL;
	slim_int fMarginWidth;
	slim_int fMarginHeight;
	slim_int fScrolling;
	slim_int fForcedWidth;		/* IFrame, FlxFrame, FlxFrameSet */
	slim_int fForcedHeight;		/* IFrame, FlxFrame, FlxFrameSet */
};
typedef struct TPageFrame_ TPageFrame;

struct TPageFrameSet_ {
	SLIM_PAGEFRAME_MEMBER_COMMON
	TFrameSetInfo fInfo;
};
typedef struct TPageFrameSet_ TPageFrameSet;

/*               */
/* page stand by */
/*               */

struct TPageStandBy_ {
	slim_pix fOutlinePix;
	slim_pix fInclusionPix;
};
typedef struct TPageStandBy_ TPageStandBy;

/*            */
/* page style */
/*            */

#define SLIM_PAGESTYLE_SRC_EMBEDDED		0x00000000	/* embedded stylesheet */
#define SLIM_PAGESTYLE_SRC_LINKED		0x00000001	/* linked stylesheet */
#define SLIM_PAGESTYLE_SRC_IMPORTED		0x00000002	/* imported stylesheet */
#define SLIM_PAGESTYLE_SRCMASK			0x0000000F
#define SLIM_PAGESTYLE_FLAG_PROCESSED	0x00000010	/* handled by TPageDepot_ProcessStyleSheet() */
#define SLIM_PAGESTYLE_FLAG_SELECTED	0x00000020	/* persistent or selected preferred stylesheet */
#define SLIM_PAGESTYLE_FLAG_ALTERNATE	0x00000040	/* alternate stylesheet */
#define SLIM_PAGESTYLE_FLAG_INBODY		0x00000080
#define SLIM_PAGESTYLE_FLAG_MUTATED		0x00000100

enum {
	SLIM_PAGESTYLE_STATE_UNAPPLIED = 0,
	SLIM_PAGESTYLE_STATE_WAIT_REQUEST,
	SLIM_PAGESTYLE_STATE_WAIT_IMPORT,
	SLIM_PAGESTYLE_STATE_WAIT_APPLY,
	SLIM_PAGESTYLE_STATE_APPLIED,

	SLIM_PAGESTYLE_STATES
};

struct TPageStyle_ {
	slim_int fStyleFlag;
	slim_int fStyleState;
	slim_opaque fIdentifier;	/* outline pix (embedded/linked) or offset (imported) */
	slim_pix fOutlinePix;
	/* slim_int fMIMEType; */
	slim_int fCharSet;
	slim_int fMediaTypes;
	TURLString fURL;
	TFixedString fTitle;
	slim_pix fInclusionPix;
	slim_int fAtMediaTypes;
};
typedef struct TPageStyle_ TPageStyle;

/*
 * PageDepot
 */
#define SLIM_DEPOT_MAXIMAGEDECODERS					16
#define SLIM_DEPOT_MAX_SCRIPTENGINES 1

enum {
	SLIM_DEPOT_FOCUSOLWIDTH_GENERIC = 0,
	SLIM_DEPOT_FOCUSOLWIDTH_PLUGIN,
	SLIM_DEPOT_FOCUSOLWIDTH_INPUT,
	SLIM_DEPOT_FOCUSOLWIDTH_IFRAME,
	SLIM_DEPOT_FOCUSOLWIDTHs
};

enum {
	SLIM_BUILTINIMAGE_LOADING = 0,
	SLIM_BUILTINIMAGE_CORRUPT,
	SLIM_BUILTINIMAGE_NOTFOUND,
#ifdef _WIN32
	SLIM_BUILTINIMAGE_VBOPLUGIN,
#endif /* WIN32*/
/* for compatibility */
#define SLIM_BUILTINIMAGE_INVALID SLIM_BUILTINIMAGE_NOTFOUND
	SLIM_BUILTINIMAGES
};

/* class flag */
#define SLIM_DEPOT_DISABLE_CLIENTPULL			0x00000001
#define SLIM_DEPOT_DISABLE_REMEMBER_FORM		0x00000002
#define SLIM_DEPOT_ENABLE_PLUGIN_TABBABLE		0x00000008
#define SLIM_DEPOT_DRAWOL_INPUTINANCHOR			0x00000010
#define SLIM_DEPOT_DRAWOL_IFRAMEINANCHOR		0x00000020
#define SLIM_DEPOT_DRAWOL_EMBEDINANCHOR			0x00000040
#define SLIM_DEPOT_RESET_HIDDEN_MARQUEE			0x00000080
#define	SLIM_DEPOT_ENABLE_DYNPSEUDOCLASS		0x00000100
#define SLIM_DEPOT_MARQUEE_WCSS_MODE			0x00000200
#define SLIM_DEPOT_ENABLE_AUTOMATIC_MOUSECLICK	0x00000400
#define SLIM_DEPOT_DELETE_IMAGE_CONTENT			0x00000800
#define SLIM_DEPOT_CSS_USE_DETERMINER			0x00001000
#define SLIM_DEPOT_KEEP_QUEUED_MOUSEMOVE_EVENT	0x00002000

typedef slim_bool (*PageDepot_IsValidImageProc)(TPageInclusion_Image *in_imgincl);
typedef slim_bool (*PageDepot_IsValidPluginImageProc)(TPageInclusion_NPStream *in_streamincl);
typedef slim_bool (*PageDepot_GetImageAltTextProc)(TPageDepot *self, slim_pix in_page_image_pix, TPageImage *in_page_image, TString *out_alt_text, slim_int *out_charset);
typedef slim_bool (*PageDepot_NeedDrawingImageIconProc)(TPageDepot *self, slim_int in_icon, slim_pix in_page_image_pix, TPageInclusion_Image *in_imgincl);
typedef void (*PageDepot_PrepareNeighborEventTargetProc)(TPageDepot *self, slim_pix *out_head, slim_pix *out_tail, slim_pix *out_alt_head, slim_pix *out_alt_tail);
typedef void (*PageDepot_AutoSetFocusProc)(TPageDepot *self);
typedef void (*PageDepot_AutoClearFocusProc)(TPageDepot *self);
typedef slim_int (*PageDepot_OpenInclusionProc)(TPageDepot *self, TContentRequest *in_req, slim_int in_incl_type, slim_int in_mimetype, slim_pix in_pix, TContent *out_content);
typedef slim_int (*PageDepot_NotifyStartDocumentProc)(TPageDepot *self);

struct TPageDepotClass_ {
	TWWWPixelMapClassPool fWWWPixelMapClassPool;
	TWWWImageClass fWWWImageClass;
	TPageImageDecoder fImageDecoder[SLIM_DEPOT_MAXIMAGEDECODERS];
	TCSSParserClass fCSSParserClass;
	TI18NConverterClass *fI18NConverterClass;
	slim_int fDecoders;
	slim_int fMaxImageDelayTime, fMinImageDelayTime; /* < 0 no limit */
	slim_int fMaxImageWidth, fMaxImageHeight; /* < 0 fit with content width, == 0 nothing, > 0 specified size */
	slim_int fMaxPixelsPerImage; /* < 0 no limit */
	slim_int fMaxPixelsPerDecodedPixelMap; /* < 0 no limit */
	slim_int fMaxActiveDecoders;
	slim_int fImageDecodeMaxStayTime;
	slim_int fActiveAnimeDecoders;
	slim_int fActiveDecoders;
	slim_int fFocusOutlineWidth[SLIM_DEPOT_FOCUSOLWIDTHs];
	slim_int fDefaultMediaType;	/* default media type in specifying no media attribute */
	slim_int fFlag;
	TWWWImage fBuiltinImage[SLIM_BUILTINIMAGES];
	slim_int (*fHTTPSInclCallback)(TBrowserPane *in_pane, TURLString in_url, TURLString in_referer);
	PageDepot_IsValidImageProc fIsValidImage;
	PageDepot_IsValidPluginImageProc fIsValidPluginImage;
	PageDepot_GetImageAltTextProc fGetImageAltText;
	PageDepot_NeedDrawingImageIconProc fNeedDrawingImageIcon;
	PageDepot_PrepareNeighborEventTargetProc fPrepareNeighborEventTarget;
	PageDepot_AutoSetFocusProc fAutoSetFocus;
	PageDepot_AutoClearFocusProc fAutoClearFocus;
	PageDepot_OpenInclusionProc fOpenInclusion;
	void (*fFinishEventHandlingCallback)(slim_opaque in_opaque);
	slim_opaque fFinishEventHandlingCallbackAux;
	/* DOM key event convert */
	void (*fConvertToDOMKeyEventProc)(TBrowserPane *in_pane, TPageEvent *in_event, slim_int *out_dom_key_code, slim_int *out_dom_char_code, slim_int *out_modifiers);
	/* script engine */
	slim_int fScriptEngines;
	TPageDepotScriptEngineClass *fScriptEngineTable[SLIM_DEPOT_MAX_SCRIPTENGINES];
	slim_bool fEnableScriptEngineTable[SLIM_DEPOT_MAX_SCRIPTENGINES];
	/* default focus check proc */
	slim_bool (*fStyleEqualProc)(TElementStyle *self, TElementStyle *in_new, TElementStyleClass *in_class);
	TElementStylePreference *fElementStylePref;
	slim_bool (*fCheckSpecialFileControlValueCallBack)(TPageDepot *self, slim_char *in_str, slim_int in_len);
	slim_bool (*fPrepareSpecialFileQueryDataSetCallBack)(TPageDepot *self, TPostData in_post, TString in_name_str, TString in_arch_str);
	slim_int (*fProcessStyleSheetsProc)(TPageDepot *self, slim_int in_max_stay_time, slim_bool *out_applied);
	PageDepot_NotifyStartDocumentProc fNotifyStartDocumentProc;
	/* Default AltText */
	TString fDefaultAltInstance; /* singleton, referred by no alt images */
	slim_char *fDefaultAltCStr; /* pointer to const C string */
	slim_int fDefaultAltCharset; /* SLIM_CHARSET_XXX */
 
	#ifdef SLIM_CONFIG_LOOM_DEBUG
	TPageDepot_AddScriptProc fAddFile;
	TPageDepot_AppendScriptSourceProc fAppendSourceFile;
	TPageDepot_OnTidyScriptsProc fTidyScriptsList;
	
	slim_handle fAddFileArg;
	slim_handle fAppendSourceFileArg;
	slim_handle fTidyScriptsListArg;
	#endif
};
typedef struct TPageDepotClass_ TPageDepotClass;

/* instance flag */
#define SLIM_DEPOT_STARTED						0x00000001
#define SLIM_DEPOT_CLIENTPULL					0x00000002
#define SLIM_DEPOT_DONOTPROGRESS				0x00000004	/* for memory crisis */
#define SLIM_DEPOT_BLINKOFF						0x00000008
#define SLIM_DEPOT_FORMCHANGED					0x00000010
#define SLIM_DEPOT_INHIBIT_CLIENTPULL			0x00000020
#define SLIM_DEPOT_BY_ANYPARSER					0x00000040
#define SLIM_DEPOT_PERMIT_IMAGEEVENT			0x00000080
#define SLIM_DEPOT_ROBOTS_NOFOLLOW				0x00000100	/* for auto-crawling */

/* these flags means that this pane has requested more than one inclusion
 * (image, css, script or plugin) during page making
 * whether it actually was created or not. */
#define SLIM_DEPOT_PANEHAS_IMAGE				0x00000200
#define SLIM_DEPOT_PANEHAS_EXT_CSS				0x00000400
#define SLIM_DEPOT_PANEHAS_EXT_SCRIPT			0x00000800
#define SLIM_DEPOT_PANEHAS_NSP_STREAM			0x00001000

#define SLIM_DEPOT_DISABLE_USERACTION			0x00002000
#define SLIM_DEPOT_NO_BUILTINIMAGE_LOADING		0x00004000
#define SLIM_DEPOT_USECAPTURE_LISTENER_APPENDED 0x00008000
#define SLIM_DEPOT_REPLACE_IN_CLIENTPULL		0x00010000
#define SLIM_DEPOT_SUSPEND_IMG_ANIMATION		0x00020000
#define SLIM_DEPOT_SUSPEND_BLINK				0x00040000
#define SLIM_DEPOT_SUSPEND_MARQUEE				0x00080000
#define SLIM_DEPOT_HAS_SWAPPED_OUT_IMG			0x00100000
#define SLIM_DEPOT_WAIT_RESTART					0x00200000
#define SLIM_DEPOT_CHECK_ONLOAD					0x00400000
#define SLIM_DEPOT_ONLOAD_FIRED					0x00800000
#define SLIM_DEPOT_PERMIT_ABANDON_SCRIPTINCL	0x01000000
#define SLIM_DEPOT_INHIBIT_APPLYSTYLE			0x02000000
#define SLIM_DEPOT_ROOTELEM_LOOKEDUP			0x04000000
#define SLIM_DEPOT_RECALC_EVENTTARGET			0x08000000
#define SLIM_DEPOT_SORT_EVENTTARGET				0x10000000
#define SLIM_DEPOT_WAIT_EVENTTARGET_FORMATTED	0x20000000
#define SLIM_DEPOT_ENABLE_START_DECODE_IMAGE	0x40000000
#define SLIM_DEPOT_HAS_SWAPPED_OUT_CSS			0x80000000

/* mask of instance flags */ 
#define SLIM_DEPOT_SUSPEND_MASK	( \
	SLIM_DEPOT_SUSPEND_IMG_ANIMATION |\
	SLIM_DEPOT_SUSPEND_BLINK |\
	SLIM_DEPOT_SUSPEND_MARQUEE \
)

/* TPageDepot::fDepotFlag2 */
#define SLIM_DEPOT_FLAG2_QUERY_START_SCRIPT			0x00000001
#define SLIM_DEPOT_FLAG2_PERMIT_SCRIPT				0x00000002
#define SLIM_DEPOT_FLAG2_INHIBIT_SCRIPT				0x00000004
#define SLIM_DEPOT_FLAG2_INHIBIT_AUTHORSTYLE		0x00000008
#define SLIM_DEPOT_FLAG2_NOTIFY_START_DOCUMENT		0x00000010
#define SLIM_DEPOT_FLAG2_USERSCRIPT_DONE			0x00000020
#define SLIM_DEPOT_FLAG2_STYLETREE_APPENDED			0x00000040
#define SLIM_DEPOT_FLAG2_STYLETREE_MUTATED			0x00000080
#define SLIM_DEPOT_FLAG2_REUSE_INLINESTYLE_RESOLVER	0x00000100
/* #define SLIM_DEPOT_FLAG2_PEND_APPLYING_STYLE		0x00000200 == removed == */

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
/* virus flag */
#define SLIM_DEPOT_SUPPRESS_DETECTVIRUS	0x00000001
#define SLIM_DEPOT_HAS_VIRUS			0x00000002
#define SLIM_DEPOT_POSTED_DETECTVIRUS	0x00000004
#define SLIM_DEPOT_POSTED_VIRUSCHKLOG	0x00000008
#define SLIM_DEPOT_DONE_VIRUSCHECK		0x00000010
#define SLIM_DEPOT_ERROR_VIRUSCHECK		0x00000020
#define SLIM_DEPOT_VIRUS_DUMMYPROGCOUNT	0x00000040
#endif

/* abort flag */
#define SLIM_DEPOT_ABORTINCL_IMAGE		0x00000001
#define SLIM_DEPOT_ABORTINCL_NSP_STREAM	0x00000002
#define SLIM_DEPOT_ABORTINCL_STYLESHEET	0x00000004
#define SLIM_DEPOT_ABORTINCL_SCRIPT		0x00000008
#define SLIM_DEPOT_ABORTINCL_ANON		0x00000010
#define SLIM_DEPOT_ABORTINCL_OBJECT		0x00000020

#define SLIM_DEPOT_ABORTINCL_ALL		0x0000003F

struct TPageDepot_ {
	TDepotTree fTree;
	TPageDepotClass *fClass;
	slim_int fFlag;
	slim_int fDepotFlag2;
	TBrowserPane *fPane;
	slim_pix fPageObjectList;
	slim_pix fPageFontList;
	slim_pix fPageInclusionList;
	slim_pix fEventTargetList;
	slim_pix fNamedMapList;
	slim_pix fPageFormList;
	slim_pix fPageEmbedList;
	slim_pix fPageFrameList;
	slim_pix fPageStandByList;
	slim_pix fPageStyleTree;
	slim_pix fUnchainPageStyleTree;
	slim_pix fImageEntryList;
	slim_pix fSelectedImageEntry;
	slim_pix fPageProgList;
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_pix fPageCanvasList;
#endif /* SLIM_CONFIG_USE_CANVAS */
	slim_pix fEventList;
	slim_pix fScriptList;
	slim_pix fPageTimerList;
	slim_pix fPageBlinkerList;
	slim_pix fPageMarqueeList;
	TCSSParser fCSSParser;
	TElementStyleClass fElementStyleClass;
	slim_int fClientPullStart, fClientPullTime;
	TURLString fClientPullURL;
	slim_pix fHeadTabbableEventTarget, fTailTabbableEventTarget;
	slim_pix fAltHeadTabbableEventTarget, fAltTailTabbableEventTarget;
	slim_pix fIncrementalReflowPix;
	slim_int fTabIndexTargets;
	/* dummy incl pix */
	slim_pix fNotFoundImageIncl;
	slim_pix fCorruptImageIncl;
	slim_pix fLoadingImageIncl;
	/* script engine */
	TPageDepotScriptEngine fScriptEngine[SLIM_DEPOT_MAX_SCRIPTENGINES];

	/* cache for CSS inline style */
	TCSSStyleCascadeResolver fInlineStyleResolver;
	slim_pix fInlineStyleCachingOutlinePix;
	slim_int fInlineStyleCachingSerialNo;

	/* context for requesting inclusion */
	TInvokerInfo fInvokerInfo;
	TInvokerInfo fPendInvokerInfo;
#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
	/* virus check */
	slim_int fVirusFlag;
	TURLVirusChecker *fURLVirusChecker;
	slim_pix fLastDetectedVirusPix;
#endif
	slim_pix fDefaultPageFont;
	TAWSFont fDefaultAWSFont;
#ifdef STB_PATCHES_APA_DISPATCH_FIX
	slim_bool fApaCalledSetLocation;
#endif /*STB_PATCHES_APA_DISPATCH_FIX*/

};

#ifndef SLIM_CONFIG_CSS_MAX_CHARSET_LEN
#define SLIM_CONFIG_CSS_MAX_CHARSET_LEN 50
#endif

SLIM_END_C_LINKAGE

#endif
