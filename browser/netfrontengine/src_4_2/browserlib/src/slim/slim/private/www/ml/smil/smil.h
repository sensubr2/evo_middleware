/*
	smil.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_SMIL_H_PRIVATE
#define SLIM_WWW_SMIL_H_PRIVATE

#include <slim/private/www/ml/smil/smilel.h>
#include <slim/private/www/ml/smil/smilat.h>
#include <slim/private/www/ml/smil/smilkw.h>
#include <slim/private/www/ml/smil/smilft.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_DEBUG
#define SLIM_SMIL_TRACE() SLIM_DP(("[SMIL Trace] %s:%d", __FILE__, __LINE__))
#else
#define SLIM_SMIL_TRACE() ((void*)0)
#endif


/* SMILSchema */

/*
 * smil parser
 */
#define TSMILParser_Class(self) ((TSMILParserClass *)(self)->fBase.fClass)
#define TSMILParser_PageOutline(self) ((self)->fBase.fPageOutline)
#define TSMILParser_FindElementInfoBySS(self,s,len) ((TSMILElementInfo *)TxxMLSchema_FindElementBySS((self)->fDefaultSchema,(s),(len)))
#define TSMILParser_FindAttrInfoBySS(self,s,len) ((TSMILAttrInfo *)TxxMLSchema_FindAttrBySS((self)->fDefaultSchema,(s),(len)))
#define TSMILParser_FindAttrInfoByX(self,es,eli,as,ali) ((TSMILAttrInfo *)TxxMLSchema_FindAttrByX((self)->fDefaultSchema,(es),(eli),(as),(ali)))
#define TSMILParser_FindAttrInfoByIDSS(self,ei,as,al) (!(as) ? slim_nil : TSMILParser_FindAttrInfoByX((self),slim_nil,(ei),(as),(al)))

/* parser flags */
#define SLIM_SMIL_PARSER_FLAG_DONE		( 1 << 0 )
#define SLIM_SMIL_PARSER_FLAG_ERROR_SYNTAX	( 1 << 5 )
#define SLIM_SMIL_PARSER_FLAG_ERROR_NOMEM	( 1 << 6 )
#define SLIM_SMIL_PARSER_FLAG_ERROR_PARSER	( 1 << 7 )
#define SLIM_SMIL_PARSER_FLAG_ERRORMASK	( \
	SLIM_SMIL_PARSER_FLAG_ERROR_SYNTAX | \
	SLIM_SMIL_PARSER_FLAG_ERROR_NOMEM | \
	SLIM_SMIL_PARSER_FLAG_ERROR_PARSER \
)




/*
 * Timing value related
 */
typedef struct TTimingParseCtx_ TTimingParseCtx;
struct TTimingParseCtx_ {
	slim_int fFlag;
	slim_int fInt;
	slim_split_ss fTarget;
	slim_split_ss fEvent;
 	slim_int fAccesskey;
	slim_int fRepeatIteration;
	TSMILPageMaker *fMaker;
};

typedef struct TTimingValueItem_ TTimingValueItem;
struct TTimingValueItem_{
	slim_int fFlag; /*fFlag must be the same name as TTimingParseCtx (for HaveInt(), etc...) */
	slim_int fInt;
	slim_offlen fTarget;
	slim_offlen fEvent;
	slim_int fRepeatIteration; /* for only repeat-value */
	slim_pix fReceiver;
	slim_int fAtrID;
};


typedef struct TTimingHashItem_ TTimingHashItem;
struct TTimingHashItem_ {
	slim_offlen fTarget;
	slim_pix fNextPix;
};

enum {
	SLIM_SMILPMAKER_CONTROL_NONE,
	SLIM_SMILPMAKER_CONTROL_REPLAY_CURRENT_NODE,
	SLIM_SMILPMAKER_CONTROL_PLAY_PREV_NODE,
	SLIM_SMILPMAKER_CONTROL_PLAY_NEXT_NODE,
	SLIM_SMILPMAKER_CONTROL_PLAY_INDEX_NODE,
 	SLIM_SMILPMAKER_CONTROL_RESTORE
};


/*
 * TSMILPageMaker
 */
/* common */
#define TSMILPageMaker_Outline(self) ((self)->fBase.fPageOutline)
#define TSMILPageMaker_OutlineTree(self) (&TSMILPageMaker_Outline(self)->fTree.fBase)

enum {
	 SLIM_SMILPMAKER_STATE_WAIT_DOCTREE,
	 SLIM_SMILPMAKER_STATE_INCLUDE_MEDIA,
	 SLIM_SMILPMAKER_STATE_WAIT_MEDIA_LOAD,
	 SLIM_SMILPMAKER_STATE_NODE_INITIALIZE,
	 SLIM_SMILPMAKER_STATE_RENDER,
	 SLIM_SMILPMAKER_STATE_DONE,
	 SLIM_SMILPMAKER_STATE_CONTINUE, /* the same state as previous */
	 SLIM_SMILPMAKER_STATE_ERROR
};

#define SLIM_SMILMAKER_READY_OUTLINETREE	(1<<2)
#define SLIM_SMILMAKER_NEED_FORMATALL (1<<3)
#define SLIM_SMILMAKER_SUSPEND (1 << 4)
#define SLIM_SMILMAKER_READY_EDITOR	(1<<7)
#define SLIM_SMILMAKER_ERROR_GENERIC	(1<<11)
#define SLIM_SMILMAKER_ERROR_NOMEM	(1<<12)
#define SLIM_SMILMAKER_ERROR_CONTENT_SIZEOVER (1<<13)




/*
 * TSMILBox
 */
#define SLIM_SMILATTR_MAX_ITEMS 256

#define SLIM_SMILBOX_MEMBER_ELEMENT \
	TOutlineItem_Element fBase; \
	slim_int fState; \
	slim_int fFlag; \
	slim_int fStaticBegin; \
	slim_int fStaticDur; \
	slim_int fStaticEnd; \
	slim_int fStaticRepeatDur; \
	slim_pix fMinTimerPix; \
	slim_pix fMaxTimerPix; \
	slim_pix fDurTimerPix; \
	slim_pix fRepeatDurTimerPix; \
	slim_fixed_point fRestRepeatCount; \
	slim_int fRepeatIteration; \
	slim_int fBaseTickCount; \
	slim_int fResolvedEndTickCount; \
	slim_int fResolvedBeginTickCount; \
	slim_int fResolvedDur; \
	slim_int fFill; \
	slim_int fEndSync; \
	slim_int fAppearance;


#define SLIM_SMILMEDIA_MEMBER_COMMON \
	SLIM_SMILBOX_MEMBER_ELEMENT \
	slim_pix fTransitionCtxPix; \
	slim_pix fTransOutTimer; \
	slim_pix fCorruptImagePix; /* PageImage pix */ \
	slim_pix fMediaInfoPix; \
	slim_pix fParamList; \
	slim_pix fNamedMapPix;

struct TSMILBox_Root_ {
	SLIM_SMILBOX_MEMBER_ELEMENT
	slim_pix fEditorRootLayoutPix;
};
typedef struct TSMILBox_Root_ TSMILBox_Root;

struct TSMILBox_Object_ {
	TOutlineItem_Object fBase;
};
typedef struct TSMILBox_Object_ TSMILBox_Object;

struct TSMILBox_Element_ {
	SLIM_SMILBOX_MEMBER_ELEMENT
};
typedef struct TSMILBox_Element_ TSMILBox_Element;

struct TSMILBox_LayoutElement_ {
	SLIM_SMILBOX_MEMBER_ELEMENT
	slim_pix fPageStyle;
};
typedef struct TSMILBox_LayoutElement_ TSMILBox_LayoutElement;

struct TSMILBox_RegionElement_ {
	SLIM_SMILBOX_MEMBER_ELEMENT
	slim_pix fNext;
};
typedef struct TSMILBox_RegionElement_ TSMILBox_RegionElement;

struct TSMILBox_MediaElement_ {
	SLIM_SMILMEDIA_MEMBER_COMMON
};
typedef struct TSMILBox_MediaElement_ TSMILBox_MediaElement;

#define SLIM_SMIL_IMAGE_MEMBER_COMMON \
	SLIM_SMILMEDIA_MEMBER_COMMON \
	slim_pix fPageImage; \
	slim_pix fEditorImageElement;

struct TSMILBox_ImageElement_ {
	SLIM_SMIL_IMAGE_MEMBER_COMMON
};
typedef struct TSMILBox_ImageElement_ TSMILBox_ImageElement;

struct TSMILBox_TextElement_ {
	SLIM_SMILMEDIA_MEMBER_COMMON
	slim_pix fPageText;
	slim_int fTextLength;
	slim_pix fTextFragmentRoot;
	slim_pix fEditorTextNode;
};
typedef struct TSMILBox_TextElement_ TSMILBox_TextElement;

struct TSMILBox_EmbedElement_ {
	SLIM_SMILMEDIA_MEMBER_COMMON
	slim_bool fFound;
	slim_pix fPageEmbed;
	slim_pix fInclusion;
};
typedef struct TSMILBox_EmbedElement_ TSMILBox_EmbedElement;

struct TSMILBox_AnimationElement_ {
	SLIM_SMIL_IMAGE_MEMBER_COMMON /* inherit from ImageElement */
	slim_bool fIsEmbed;
	slim_bool fFound;
	slim_pix fPageEmbed;
	slim_pix fInclusion;
};
typedef struct TSMILBox_AnimationElement_ TSMILBox_AnimationElement;

struct TSMILBox_TransitionElement_ {
	SLIM_SMILBOX_MEMBER_ELEMENT
	slim_pix fTransitionPix;
};
typedef struct TSMILBox_TransitionElement_ TSMILBox_TransitionElement;

struct TSMILBox_AnimateElement_ {
	SLIM_SMILBOX_MEMBER_ELEMENT
	slim_pix fTargetOutline;
	slim_pix fCtxPix;
};
typedef struct TSMILBox_AnimateElement_ TSMILBox_AnimateElement;

struct TSMILBox_RefElement_ {
	union {
		TSMILBox_MediaElement uMediaElement;
		TSMILBox_ImageElement uImageElement;
		TSMILBox_AnimationElement uAnimationElement;
		TSMILBox_TextElement uTextElement;
		TSMILBox_EmbedElement uEmbedElement;
	} fPadding;
	TToken *fMediaToken;
	TToken *fRefToken;
};
typedef struct TSMILBox_RefElement_ TSMILBox_RefElement;

union TSMILBox_ {
	TSMILBox_Object uObject;
	TSMILBox_Element uElement;
	TSMILBox_Root uRoot;
	TSMILBox_LayoutElement uLayoutElement;
	TSMILBox_RegionElement uRegionElement;
	TSMILBox_MediaElement uMediaElement;
	TSMILBox_ImageElement uImageElement;
	TSMILBox_AnimationElement uAnimationElement;
	TSMILBox_TextElement uTextElement;
	TSMILBox_EmbedElement uEmbedElement;
	TSMILBox_TransitionElement uTransitionElement;
	TSMILBox_AnimateElement uAnimateElement;
	TSMILBox_RefElement uRefElement;
};


enum {
	SLIM_SMIL_ACTIVEELEMENT_INIT = 0,/*depend on zero alloc */
	SLIM_SMIL_ACTIVEELEMENT_GETTING,
	SLIM_SMIL_ACTIVEELEMENT_GOT,
	SLIM_SMIL_ACTIVEELEMENT_READY,
	SLIM_SMIL_ACTIVEELEMENT_WAITACTIVE,
	SLIM_SMIL_ACTIVEELEMENT_ACTIVE,
	SLIM_SMIL_ACTIVEELEMENT_ERROR
};


/*
 * TSMILMediaParam
 */
struct TSMILMediaParam_ {
	slim_offlen fName;
	slim_offlen fValue;
};
typedef struct TSMILMediaParam_ TSMILMediaParam;


#define SMIL_EVENT_LISTENER_COMMON \
	TPageEventListener_CallBack fBase; \
        slim_bool fTidyWhenDelete

struct TSMILPageEventListener_Object_ {
	SMIL_EVENT_LISTENER_COMMON ;
};
typedef struct TSMILPageEventListener_Object_ TSMILPageEventListener_Object;

typedef struct TSMILPageEventListener_Timing_{
	SMIL_EVENT_LISTENER_COMMON ;
	slim_int fAtrID;
	slim_int fOffsetSec;
	slim_pix fListenElem;
}TSMILPageEventListener_Timing;

struct TPageEventListener_SMILObserveState_ {
	SMIL_EVENT_LISTENER_COMMON ;
	TElementStyle fStyle;
};
typedef struct TPageEventListener_SMILObserveState_ TPageEventListener_SMILObserveState;

struct TPageEventListener_SMILAccessKey_ {
	SMIL_EVENT_LISTENER_COMMON ;
	slim_int fAtrID;
	slim_int fOffsetSec;
	slim_pix fListenElem;
	slim_int fAccessKey;
};
typedef struct TPageEventListener_SMILAccessKey_ TPageEventListener_SMILAccessKey;


/* ugh! not consistent name */
union TSMILPageEventListener_CallBack_ {
	TSMILPageEventListener_Object uObject;
	TSMILPageEventListener_Timing uTiming;
	TPageEventListener_SMILObserveState uObserveState;
	TPageEventListener_SMILAccessKey uAccessKey;
};

typedef union TSMILPageEventListener_CallBack_ TSMILPageEventListener_CallBack;

enum {
	SLIM_SMILTIMER_BEGIN_STATIC,
	SLIM_SMILTIMER_BEGIN_EVENT_OFFSET,
	SLIM_SMILTIMER_END_STATIC,
	SLIM_SMILTIMER_END_EVENT_OFFSET,
	SLIM_SMILTIMER_DUR,
	SLIM_SMILTIMER_REPEATDUR,
	SLIM_SMILTIMER_MIN,
	SLIM_SMILTIMER_MAX,
	SLIM_SMILTIMER_ZERO_EXPIRE,
	SLIM_SMILTIMER_TRANSITION,
	SLIM_SMILTIMER_TRANSOUT_START,
	SLIM_SMILTIMER_ANIMATING,
	SLIM_SMILTIMER_POLL_ANIMATION,
	SLIM_SMILTIMER_POLL_PLUGIN
};


typedef struct TSMILTimer_ TSMILTimer;
struct TSMILTimer_ {
	TPageTimer_Object fBase;
	TSMILPageMaker *fMaker;
	slim_pix fTarget;
	slim_int fType;
};



#define TOutlineNameID_IsSMILE(self) (TOutlineNameID_xxMLID((self)) == SLIM_xxML_SMIL)
#define TOutlineItem_IsSMILElement(item)	((item)->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT && TOutlineNameID_IsSMILE(&(item)->uElement.fNameID))

#define TOutlineNameID_ToSMILElementInfo(self)	TOutlineNameID_ToSMILElementInfoX((self), slim_nil)
#define TOutlineItem_GetSMILElementInfo(self)	TOutlineItem_GetSMILElementInfoX((self), slim_nil)


/* protected */
#define TSMILPageMaker_SchemeInfoClass(self)	(&(self)->fBase.fPane->fClass->fBrowser->fURLSchemeInfoClass)

#define TSMILPageMaker_LockContentString(self, off) (TPageOutline_LockContentString(TSMILPageMaker_Outline(self), (off)))
#define TSMILPageMaker_UnlockContentString(self) (TPageOutline_UnlockContentString(TSMILPageMaker_Outline(self)))
#define TSMILPageMaker_LocateContentString(self, off) (TPageOutline_LocateContentString(TSMILPageMaker_Outline(self), (off)))
#define TSMILPageMaker_UnlocateContentString(self) (TPageOutline_UnlocateContentString(TSMILPageMaker_Outline(self)))
#define TSMILPageMaker_LocateItem(self, pix) TPageOutline_LocateItem(TSMILPageMaker_Outline(self), (pix))
#define TSMILPageMaker_UnlocateItem(self, pix) TPageOutline_UnlocateItem(TSMILPageMaker_Outline(self), (pix))
#define TSMILPageMaker_LockItem(self, pix) TPageOutline_LockItem(TSMILPageMaker_Outline(self), (pix))
#define TSMILPageMaker_UnlockItem(self, pix) TPageOutline_UnlockItem(TSMILPageMaker_Outline(self), (pix))
#define TSMILPageMaker_NewItem(self, size) TPageOutline_NewItem(TSMILPageMaker_Outline(self), (size))
#define TSMILPageMaker_ZeroNewItem(self, size) TPageOutline_ZeroNewItem(TSMILPageMaker_Outline(self), (size))
#define TSMILPageMaker_RemoveItem(self, size) TPageOutline_RemoveItem(TSMILPageMaker_Outline(self), (size))
#define TSMILPageMaker_NextItem(self, pix) TPageOutline_NextItem(TSMILPageMaker_Outline(self), (pix))
#define TSMILPageMaker_PrevItem(self, pix) TPageOutline_PrevItem(TSMILPageMaker_Outline(self), (pix))
#define TSMILPageMaker_FirstChild(self, pix) TPageOutline_FirstChild(TSMILPageMaker_Outline(self), (pix))
#define TSMILPageMaker_LastChild(self, pix) TPageOutline_LastChild(TSMILPageMaker_Outline(self), (pix))
#define TSMILPageMaker_ChainChildLast(self, par, chi) TPageOutline_ChainChildLast(TSMILPageMaker_Outline(self), (par), (chi))
#define TSMILPageMaker_ChainChildBefore(self, par, before, chi) TPageOutline_ChainChildBefore(TSMILPageMaker_Outline(self), (par), (before), (chi))
#define TSMILPageMaker_UnchainItem(self, pix) TPageOutline_UnchainItem(TSMILPageMaker_Outline(self), (pix))
#define TSMILPageMaker_BeginVisit(self, par, visit) TPageOutline_BeginVisit(TSMILPageMaker_Outline(self), (par), (visit))
#define TSMILPageMaker_VisitNext(self,  visit) TPageOutline_VisitNext(TSMILPageMaker_Outline(self), (visit))
#define TSMILPageMaker_EndVisit(self,  visit) TPageOutline_EndVisit(TSMILPageMaker_Outline(self), (visit))
#define TSMILPageMaker_VisitFirstChild(self, visit) TPageOutline_VisitFirstChild(TSMILPageMaker_Outline(self), (visit))
#define TSMILPageMaker_Class(self) ((TSMILPageMakerClass*)(self->fBase.fClass))
#define TSMILPageMaker_Editor(self) ((self)->fBase.fPageEditor)


#define TSMILBox_SMIL_TKID(item) TOutline_SMIL_TKID((TOutlineItem*) (item))
#define TSMILBox_TypeID(item) ((item)->uObject.fBase.fType->fID)

#define TSMILBox_IsSMILElem(box) TOutlineItem_IsSMILElement((TOutlineItem*) (box))
#define TSMILBox_IsAnimate(box) ((TSMILBox_SMIL_TKID((box)) == SLIM_TKID_SMILEL_animate) || (TSMILBox_SMIL_TKID((box)) == SLIM_TKID_SMILEL_animateColor))
#define TSMILBox_IsTransitioning(box) ((box)->uMediaElement.fTransitionCtxPix ? slim_true : slim_false)
#define TSMILBox_IsTextMedia(box) (TSMILBox_SMIL_TKID((box)) == SLIM_TKID_SMILEL_text || TSMILBox_SMIL_TKID((box)) == SLIM_TKID_SMILEL_textstream)
#define TSMILBox_IsAnimation(box) (TSMILBox_SMIL_TKID((box)) == SLIM_TKID_SMILEL_animation)
#define TSMILBox_IsEmbedAnimation(box) (TSMILBox_IsAnimation((box)) && (box)->uAnimationElement.fIsEmbed)
#define TSMILBox_IsImageAnimation(box) (TSMILBox_IsAnimation((box)) && ((box)->uAnimationElement.fIsEmbed == slim_false))
#define TSMILBox_IsEmbed(box) (TSMILBox_SMIL_TKID((box)) == SLIM_TKID_SMILEL_audio || TSMILBox_SMIL_TKID((box)) == SLIM_TKID_SMILEL_video || TSMILBox_IsEmbedAnimation((box)))
#define TSMILBox_IsAudio(box) (TSMILBox_SMIL_TKID((box)) == SLIM_TKID_SMILEL_audio)
#define TSMILBox_IsVideo(box) (TSMILBox_SMIL_TKID((box)) == SLIM_TKID_SMILEL_video)
#define TSMILBox_IsRef(box) (TSMILBox_SMIL_TKID((box)) == SLIM_TKID_SMILEL_ref)
#define TSMILBox_IsParam(box) (TSMILBox_SMIL_TKID((box)) == SLIM_TKID_SMILEL_param)
#define TSMILPageMaker_NeedFormatAll(self) ((self)->fFlag |= SLIM_SMILMAKER_NEED_FORMATALL)
#define TSMILPageMaker_IsNeedFormatAll(self) ((self)->fFlag & SLIM_SMILMAKER_NEED_FORMATALL)
#define TSMILPageMaker_FormatDone(self) ((self)->fFlag &= ~SLIM_SMILMAKER_NEED_FORMATALL)
#define TSMILPageMaker_PageDepot(self) (TPageMaker_PageDepot(&(self)->fBase))
#define TSMILPageMaker_ElementStyleClass(self) (&TSMILPageMaker_PageDepot(self)->fElementStyleClass)
#define TSMILPageMaker_Root(self) (TPageOutline_Root(TSMILPageMaker_Outline(self)))
#define TSMILPageMaker_NetDoc(self) ((self)->fBase.fNetDoc)
#define TSMILPageMaker_DeterminerClass(self) ((self)->fBase.fNetDoc->fClass->fDeterminerClass)
#define TSMILPageMaker_I18NConverter(self) (TSMILPageMaker_DeterminerClass(self)->fI18NConverterClass)
#define TSMILPageMaker_WriteContentString(self, s, len, oo, ol) TPageOutline_WriteContentString(TSMILPageMaker_Outline(self), (s), (len), (oo), (ol))
#define TSMILPageMaker_IsError(self) ((self)->fState == SLIM_SMILPMAKER_STATE_ERROR)
#define TSMILPageMaker_SetContinue(self) 			(self)->fState = SLIM_SMILPMAKER_STATE_CONTINUE;
#define TSMILPageMaker_IsContinue(self) 			((self)->fState == SLIM_SMILPMAKER_STATE_CONTINUE)
#define TSMILPageMaker_TimingValueDB(self)  (&(self)->fTimingValueDB)
#define TSMILPageMaker_Pane(self) ((TSMILPageMaker_PageDepot(self))->fPane)

#define TSMILPageMaker_ParentItem(self, pix) (TPageOutline_ParentItem(TSMILPageMaker_Outline(self), pix))

#define TSMILPageMaker_MIMEInfoClass(self) (&(self)->fBase.fPane->fClass->fBrowser->fMIMEInfoClass)
#define TSMILPageMaker_NSPlugin(self) (&(self)->fBase.fPane->fClass->fBrowser->fNSPlugin)

#define TSMILPageMaker_FindAttrIDSS(self, in_elem_id, in_s, in_len, out_result) TSMILParser_FindAttrIDSS(TSMILPageMaker_Parser(self), (in_elem_id), (in_s), (in_len), (out_result))
#define TPageOutline_FindSMILAttributeByTKID(self, pix, tkid, of, ol) TPageOutline_FindAttributeByX((self), (pix), slim_nil, (tkid), SLIM_xxML_SMIL, (of), (ol), slim_nil, slim_nil, slim_nil)

#define TSMILPageMaker_FindAttribute(self, box, ID, oo, ol) TPageOutline_FindSMILAttributeByTKID(TPageMaker_PageOutline((self)), ((TOutlineItem_Element *)box)->fAttrPix, (ID), (oo), (ol))


#define TSMILPageMaker_BoxToWWWImage(self, in_pix, in_box) TPageDepot_PageImageToWWWImage(TSMILPageMaker_PageDepot(self), (in_box)->uImageElement.fPageImage)
#define TSMILPageMaker_ActiveMediaInfo(self) ((self)->fActiveMediaInfo)



#define TSMILBox_SetState(item, state) ((item)->uElement.fState = (state))
#define TSMILBox_IsType(item, state) ((item)->uElement.fState == (state))
#define TSMILBox_StateInit(item) TSMILBox_IsType((item), SLIM_SMIL_ACTIVEELEMENT_INIT)
#define TSMILBox_StateGetting(item) TSMILBox_IsType((item), SLIM_SMIL_ACTIVEELEMENT_GETTING)
#define TSMILBox_StateGot(item) TSMILBox_IsType((item), SLIM_SMIL_ACTIVEELEMENT_GOT)
#define TSMILBox_StateReady(item) TSMILBox_IsType((item), SLIM_SMIL_ACTIVEELEMENT_READY)
#define TSMILBox_StateWaitActive(item) TSMILBox_IsType((item), SLIM_SMIL_ACTIVEELEMENT_WAITACTIVE)
#define TSMILBox_StateActive(item) TSMILBox_IsType((item), SLIM_SMIL_ACTIVEELEMENT_ACTIVE)
#define TSMILBox_SetInit(item) TSMILBox_SetState((item), SLIM_SMIL_ACTIVEELEMENT_INIT)
#define TSMILBox_SetGetting(item) TSMILBox_SetState((item), SLIM_SMIL_ACTIVEELEMENT_GETTING)
#define TSMILBox_SetGot(item) TSMILBox_SetState((item), SLIM_SMIL_ACTIVEELEMENT_GOT)
#define TSMILBox_SetReady(item) TSMILBox_SetState((item), SLIM_SMIL_ACTIVEELEMENT_READY)
#define TSMILBox_SetWaitActive(item) TSMILBox_SetState((item), SLIM_SMIL_ACTIVEELEMENT_WAITACTIVE)
#define TSMILBox_SetActive(item) TSMILBox_SetState((item), SLIM_SMIL_ACTIVEELEMENT_ACTIVE)
#define TSMILBox_MinTimerPix(box) ((box)->uElement.fMinTimerPix)
#define TSMILBox_SetMinTimerPix(box, pix) ((box)->uElement.fMinTimerPix = (pix))
#define TSMILBox_MaxTimerPix(box) ((box)->uElement.fMaxTimerPix)
#define TSMILBox_SetMaxTimerPix(box, pix) ((box)->uElement.fMaxTimerPix = (pix))
#define TSMILBox_DurTimerPix(box) ((box)->uElement.fDurTimerPix)
#define TSMILBox_SetDurTimerPix(box, pix) ((box)->uElement.fDurTimerPix = (pix))
#define TSMILBox_RepeatDurTimerPix(box) ((box)->uElement.fRepeatDurTimerPix)
#define TSMILBox_SetRepeatDurTimerPix(box, pix) ((box)->uElement.fRepeatDurTimerPix = (pix))
#define TSMILBox_TransOutStartTimerPix(box) ((box)->uMediaElement.fTransOutTimer)
#define TSMILBox_SetTransOutStartTimerPix(box, pix) ((box)->uMediaElement.fTransOutTimer = (pix))



/* TSMILBox flag */
#define SLIM_SMILBOX_BEGIN_IMPLICIT             0x00000001
#define SLIM_SMILBOX_BEGIN_INDEFINITE           0x00000002
#define SLIM_SMILBOX_BEGIN_DEFINITE             0x00000004
#define SLIM_SMILBOX_BEGIN_NEEDRESOLVED         0x00000008
#define SLIM_SMILBOX_BEGIN_MASK                 0x0000000f

#define SLIM_SMILBOX_END_IMPLICIT               0x00000010
#define SLIM_SMILBOX_END_INDEFINITE             0x00000020
#define SLIM_SMILBOX_END_DEFINITE               0x00000040
#define SLIM_SMILBOX_END_NEEDRESOLVED           0x00000080
#define SLIM_SMILBOX_END_MASK                   0x000000f0

#define SLIM_SMILBOX_DUR_IMPLICIT               0x00000100
#define SLIM_SMILBOX_DUR_INDEFINITE             0x00000200
#define SLIM_SMILBOX_DUR_DEFINITE               0x00000400
#define SLIM_SMILBOX_DUR_MASK                   0x00000f00

#define SLIM_SMILBOX_REPEATCOUNT_IMPLICIT       0x00001000
#define SLIM_SMILBOX_REPEATCOUNT_INDEFINITE     0x00002000
#define SLIM_SMILBOX_REPEATCOUNT_DEFINITE       0x00004000
#define SLIM_SMILBOX_REPEATCOUNT_MASK           0x0000f000

#define SLIM_SMILBOX_REPEATDUR_IMPLICIT         0x00010000
#define SLIM_SMILBOX_REPEATDUR_INDEFINITE       0x00020000
#define SLIM_SMILBOX_REPEATDUR_DEFINITE         0x00040000
#define SLIM_SMILBOX_REPEATDUR_MASK             0x000f0000

#define SLIM_SMILBOX_IS_BEGIN_RESOLVED          0x00100000
#define SLIM_SMILBOX_IS_END_RESOLVED            0x00200000
#define SLIM_SMILBOX_IS_DUR_RESOLVED            0x00400000
#define SLIM_SMILBOX_IS_BASETICK_RESOLVED       0x00800000

#define SLIM_SMILBOX_IS_PAD_EXPIRED             0x01000000
#define SLIM_SMILBOX_IS_STATIC_END_EXPIRED      0x02000000
#define SLIM_SMILBOX_ERROR                      0x10000000


#define TSMILBox_SetFlag(box, flag) ((box)->uElement.fFlag |= (flag))
#define TSMILBox_Flag(box) ((box)->uElement.fFlag)

/* static begin flag */
#define TSMILBox_IsBeginImplicit(box)     ((box)->uElement.fFlag & SLIM_SMILBOX_BEGIN_IMPLICIT)
#define TSMILBox_IsBeginIndefinite(box)   ((box)->uElement.fFlag & SLIM_SMILBOX_BEGIN_INDEFINITE)
#define TSMILBox_IsBeginDefinite(box)     ((box)->uElement.fFlag & SLIM_SMILBOX_BEGIN_DEFINITE)
#define TSMILBox_IsBeginNeedResolved(box) ((box)->uElement.fFlag & SLIM_SMILBOX_BEGIN_NEEDRESOLVED)
#define TSMILBox_ClearBeginFlag(box)      ((box)->uElement.fFlag &= ~SLIM_SMILBOX_BEGIN_MASK)

/* static end flag */
#define TSMILBox_IsEndImplicit(box)     ((box)->uElement.fFlag & SLIM_SMILBOX_END_IMPLICIT)
#define TSMILBox_IsEndIndefinite(box)   ((box)->uElement.fFlag & SLIM_SMILBOX_END_INDEFINITE)
#define TSMILBox_IsEndDefinite(box)     ((box)->uElement.fFlag & SLIM_SMILBOX_END_DEFINITE)
#define TSMILBox_IsEndNeedResolved(box) ((box)->uElement.fFlag & SLIM_SMILBOX_END_NEEDRESOLVED)
#define TSMILBox_ClearEndFlag(box)      ((box)->uElement.fFlag &= ~SLIM_SMILBOX_END_MASK)

/* static dur flag */
#define TSMILBox_IsDurImplicit(box)     ((box)->uElement.fFlag & SLIM_SMILBOX_DUR_IMPLICIT)
#define TSMILBox_IsDurIndefinite(box)   ((box)->uElement.fFlag & SLIM_SMILBOX_DUR_INDEFINITE)
#define TSMILBox_IsDurDefinite(box)     ((box)->uElement.fFlag & SLIM_SMILBOX_DUR_DEFINITE)
#define TSMILBox_ClearDurFlag(box)      ((box)->uElement.fFlag &= ~SLIM_SMILBOX_DUR_MASK)

/* static repeatCount flag */
#define TSMILBox_IsRepeatCountImplicit(box)     ((box)->uElement.fFlag & SLIM_SMILBOX_REPEATCOUNT_IMPLICIT)
#define TSMILBox_IsRepeatCountIndefinite(box)   ((box)->uElement.fFlag & SLIM_SMILBOX_REPEATCOUNT_INDEFINITE)
#define TSMILBox_IsRepeatCountDefinite(box)     ((box)->uElement.fFlag & SLIM_SMILBOX_REPEATCOUNT_DEFINITE)
#define TSMILBox_ClearRepeatCountFlag(box)      ((box)->uElement.fFlag &= ~SLIM_SMILBOX_REPEATCOUNT_MASK)

/* static repeatDur flag */
#define TSMILBox_IsRepeatDurImplicit(box)     ((box)->uElement.fFlag & SLIM_SMILBOX_REPEATDUR_IMPLICIT)
#define TSMILBox_IsRepeatDurIndefinite(box)   ((box)->uElement.fFlag & SLIM_SMILBOX_REPEATDUR_INDEFINITE)
#define TSMILBox_IsRepeatDurDefinite(box)     ((box)->uElement.fFlag & SLIM_SMILBOX_REPEATDUR_DEFINITE)
#define TSMILBox_ClearRepeatDurFlag(box)      ((box)->uElement.fFlag &= ~SLIM_SMILBOX_REPEATDUR_MASK)


#define TSMILBox_SetStaticBegin(box, val) ((box)->uElement.fStaticBegin = (val))
#define TSMILBox_SetStaticEnd(box, val) ((box)->uElement.fStaticEnd = (val))
#define TSMILBox_SetStaticDur(box, val) ((box)->uElement.fStaticDur = (val))
#define TSMILBox_SetStaticRepeatDur(box, val) ((box)->uElement.fStaticRepeatDur = (val))

#define TSMILBox_StaticRepeatDur(box) ((box)->uElement.fStaticRepeatDur)

#define TSMILBox_IsPADExpired(box) (TSMILBox_Flag((box)) & SLIM_SMILBOX_IS_PAD_EXPIRED)
#define TSMILBox_SetPADExpired(box) (TSMILBox_Flag((box)) |= SLIM_SMILBOX_IS_PAD_EXPIRED)
#define TSMILBox_ClearPADExpired(box) (TSMILBox_Flag((box)) &= ~SLIM_SMILBOX_IS_PAD_EXPIRED)
#define TSMILBox_IsStaticEndExpired(box) (TSMILBox_Flag((box)) & SLIM_SMILBOX_IS_STATIC_END_EXPIRED)
#define TSMILBox_SetStaticEndExpired(box) (TSMILBox_Flag((box)) |= SLIM_SMILBOX_IS_STATIC_END_EXPIRED)
#define TSMILBox_ClearStaticEndExpired(box) (TSMILBox_Flag((box)) &= ~SLIM_SMILBOX_IS_STATIC_END_EXPIRED)

#define TSMILBox_IsEndResolved(box) (TSMILBox_Flag((box)) & SLIM_SMILBOX_IS_END_RESOLVED)
#define TSMILBox_SetEndResolved(box) (TSMILBox_Flag((box)) |= SLIM_SMILBOX_IS_END_RESOLVED)
#define TSMILBox_ClearEndResolved(box) (TSMILBox_Flag((box)) &= ~SLIM_SMILBOX_IS_END_RESOLVED)

#define TSMILBox_IsBeginResolved(box) (TSMILBox_Flag((box)) & SLIM_SMILBOX_IS_BEGIN_RESOLVED)
#define TSMILBox_SetBeginResolved(box) (TSMILBox_Flag((box)) |= SLIM_SMILBOX_IS_BEGIN_RESOLVED)
#define TSMILBox_ClearBeginResolved(box) (TSMILBox_Flag((box)) &= ~SLIM_SMILBOX_IS_BEGIN_RESOLVED)

#define TSMILBox_IsDurResolved(box) (TSMILBox_Flag((box)) & SLIM_SMILBOX_IS_DUR_RESOLVED)
#define TSMILBox_SetDurResolved(box) (TSMILBox_Flag((box)) |= SLIM_SMILBOX_IS_DUR_RESOLVED)
#define TSMILBox_ClearDurResolved(box) (TSMILBox_Flag((box)) &= ~SLIM_SMILBOX_IS_DUR_RESOLVED)

#define TSMILBox_IsBaseTickResolved(box) (TSMILBox_Flag((box)) & SLIM_SMILBOX_IS_BASETICK_RESOLVED)
#define TSMILBox_SetBaseTickResolved(box) (TSMILBox_Flag((box)) |= SLIM_SMILBOX_IS_BASETICK_RESOLVED)
#define TSMILBox_ClearBaseTickResolved(box) (TSMILBox_Flag((box)) &= ~SLIM_SMILBOX_IS_BASETICK_RESOLVED)

#define TSMILBox_IsError(box)  (TSMILBox_Flag((box)) & SLIM_SMILBOX_ERROR)
#define TSMILBox_SetError(box) (TSMILBox_Flag((box)) |= SLIM_SMILBOX_ERROR)
#define TSMILBox_ClearError(box) (TSMILBox_Flag((box)) &= ~SLIM_SMILBOX_ERROR)

/* fit */
enum {
	SLIM_E_SMIL_FIT_HIDDEN,
	SLIM_E_SMIL_FIT_FILL,
	SLIM_E_SMIL_FIT_MEET,
	SLIM_E_SMIL_FIT_MEETBEST,
	SLIM_E_SMIL_FIT_SCROLL,
	SLIM_E_SMIL_FIT_SLICE
};


/* fill */
enum {
	SLIM_E_SMIL_FILL_REMOVE,
	SLIM_E_SMIL_FILL_FREEZE
};

#define TSMILBox_Fill(box) ((box)->uElement.fFill)


/* endSync */
enum {
	SLIM_E_SMIL_ENDSYNC_FIRST,
	SLIM_E_SMIL_ENDSYNC_LAST,
	SLIM_E_SMIL_ENDSYNC_ALL
};

#define TSMILBox_EndSync(box) ((box)->uElement.fEndSync)

/* actuate */
enum {
	SLIM_SMIL_ACTUATE_TYPE_ONREQUEST = 0,
	SLIM_SMIL_ACTUATE_TYPE_ONLOAD,
	SLIM_SMIL_ACTUATE_TYPES
};


/* appearance state */
enum {
	SLIM_E_SMIL_APPEARANCE_NONE,
	SLIM_E_SMIL_APPEARANCE_ACTING,
	SLIM_E_SMIL_APPEARANCE_FROZEN
};

#define TSMILBox_Appearance(box) ((box)->uElement.fAppearance)








/*
 * transition
 */

/* transition types */
enum {
	SLIM_E_SMIL_TRANSITION_UNKNOWN = 0,
	SLIM_E_SMIL_TRANSITION_BARWIPE,
	SLIM_E_SMIL_TRANSITION_BOXWIPE,
	SLIM_E_SMIL_TRANSITION_IRISWIPE,
	SLIM_E_SMIL_TRANSITION_ELLIPSEWIPE,
	SLIM_E_SMIL_TRANSITION_SNAKEWIPE,
	SLIM_E_SMIL_TRANSITION_CLOCKWIPE,
	SLIM_E_SMIL_TRANSITION_PUSHWIPE,
	SLIM_E_SMIL_TRANSITION_SLIDEWIPE,
	SLIM_E_SMIL_TRANSITION_FADE,
	SLIM_E_SMIL_TRANSITION_AUDIOFADE
};


/* transition subtypes */
enum {
	SLIM_E_SMIL_TRANSITION_SUBTYPE_UNKNOWN = 0,

	/* barWipe */
	SLIM_E_SMIL_TRANSITION_SUBTYPE_LEFT_TO_RIGHT,
	SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_TO_BOTTOM,

	/* boxWipe */
	SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_LEFT,
	SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_RIGHT,
	SLIM_E_SMIL_TRANSITION_SUBTYPE_BOTTOM_RIGHT,
	SLIM_E_SMIL_TRANSITION_SUBTYPE_BOTTOM_LEFT,

	/* irisWipe */
	SLIM_E_SMIL_TRANSITION_SUBTYPE_RECTANGLE,

	/* ellipseWipe */
	SLIM_E_SMIL_TRANSITION_SUBTYPE_CIRCLE,

	/* snakeWipe */
	SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_LEFT_HORIZONTAL,
	SLIM_E_SMIL_TRANSITION_SUBTYPE_TOP_LEFT_VERTICAL,

	/* clockWipe */
	SLIM_E_SMIL_TRANSITION_SUBTYPE_CLOCK_WISE_TWELVE,

	/* pushWipe, slideWipe */
	SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_LEFT,
	SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_TOP,
	SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_RIGHT,
	SLIM_E_SMIL_TRANSITION_SUBTYPE_FROM_BOTTOM,

	/* fade */
	SLIM_E_SMIL_TRANSITION_SUBTYPE_CROSS_FADE,
	SLIM_E_SMIL_TRANSITION_SUBTYPE_FADE_FROM_COLOR,
	SLIM_E_SMIL_TRANSITION_SUBTYPE_FADE_TO_COLOR,

	/* audioFade */
	SLIM_E_SMIL_TRANSITION_SUBTYPE_FADE
};


enum {
	SLIM_E_SMIL_TRANS_CTX_TEXT,
	SLIM_E_SMIL_TRANS_CTX_IMAGE,
	SLIM_E_SMIL_TRANS_CTX_AUDIO
};

typedef struct TTransition_ TTransition;
typedef struct TTransitionCtx_ TTransitionCtx;
typedef struct TTransitionImageCtx_ TTransitionImageCtx;
typedef struct TTransitionTextCtx_ TTransitionTextCtx;
typedef struct TTransitionAudioCtx_ TTransitionAudioCtx;

struct TTransition_ {
	slim_int fType;
	slim_int fSubType;
	slim_int fDur;
	TColor fFadeColor;
};

enum {
	SLIM_E_SMIL_CTX_PREPARING,
	SLIM_E_SMIL_CTX_TRANSITIONING,
	SLIM_E_SMIL_CTX_DONE,
	SLIM_E_SMIL_CTX_ERROR
};

#define IMAGE_CTX_FLAG_FG_PIXMAP 1
#define IMAGE_CTX_FLAG_BG_PIXMAP 2

typedef slim_int (*TransitionOneProc)(TTransitionCtx *self, TSMILPageMaker *in_maker, slim_pix in_pix, TSMILBox *in_box, slim_int in_cur_percent);
typedef slim_int (*TransitionPrepareProgressProc)(TSMILPageMaker *self, slim_pix in_box_pix, TSMILBox *in_box, slim_pix in_ctx_pix, TTransitionCtx *in_ctx);
typedef void (*TransitionCtxFinalizeProc)(TTransitionCtx *in_ctx, TSMILPageMaker *in_maker);


struct TTransitionCtx_{
	slim_pix fTransitionPix;
	slim_pix fActivePix;  /* for abort */
	slim_int fCtxType;
	slim_int fStartTick;
	slim_int fBaseTick;
	slim_bool fFirstTime;
	slim_int fPrevPercent; /* for hint */
	slim_int fState;
	slim_bool fIsTransIn;
	TransitionOneProc fTransitionOneProc;
	TransitionPrepareProgressProc fPrepareProgressProc;
	TransitionCtxFinalizeProc fFinalizeProc;
	TWWWPixelMap fBackground;
	slim_pix fOutlinePix;
};


struct TTransitionImageCtx_{
	TTransitionCtx fBase;
	TWWWPixelMap fForeground;
	slim_pix fOriginalPageImage;
	slim_pix fDummyPageImage;
	slim_int fFlag;
};

struct TTransitionTextCtx_{
	TTransitionImageCtx fBase;
	slim_pix fMediaBoxPix;
	slim_pix fImageElemPix;
	slim_pix fPageImagePix;
	slim_pix fOriginalBoxPix;
	slim_pix fDummyImageInclPix;
};

struct TTransitionAudioCtx_{
	TTransitionCtx fBase;
	slim_int fOrigLevel;
};

typedef struct TDummyPageImage_ TDummyPageImage;
struct TDummyPageImage_{
	TPageImage fBase;
	slim_bool fPrepared;
	slim_pix fInclPix;
};

typedef struct TTransitionUpdateRegion_ TTransitionUpdateRegion;
struct TTransitionUpdateRegion_ {
	TRect fRect[4];
	slim_int fNumRects;
};



#define TransitionImageCtx_ClearFlag(self) ((self)->fFlag = 0)
#define TransitionImageCtx_SetFG(self) ((self)->fFlag |= IMAGE_CTX_FLAG_FG_PIXMAP)
#define TransitionImageCtx_SetBG(self) ((self)->fFlag |= IMAGE_CTX_FLAG_BG_PIXMAP)
#define TransitionImageCtx_HaveFG(self) ((self)->fFlag & IMAGE_CTX_FLAG_FG_PIXMAP)
#define TransitionImageCtx_HaveBG(self) ((self)->fFlag & IMAGE_CTX_FLAG_BG_PIXMAP)





/*
 * animate
 */

/* similar to TTransitionCtx */
typedef struct TSMILAnimateCtx_ TSMILAnimateCtx;
struct TSMILAnimateCtx_ {
	slim_pix fAnimateBox;
	slim_pix fTargetEditorElement;
	slim_int fBaseTick;
	slim_int fStartTick;
	slim_bool fFirstTime;
	slim_int fDur;
	slim_int fPrevPercent; /* for hint */
	slim_bool fIsSoundLevel;
	slim_int fSoundLevelFrom;
	slim_int fSoundLevelTo;
	TStyleTuple fFrom;
	TStyleTuple fTo;
	TStyleTuple fOrg;
	slim_pix fTimerPix;
};




/*
 * TSMILEmbedInfo
 */
typedef struct TSMILEmbedInfo_ TSMILEmbedInfo;
struct TSMILEmbedInfo_ {
	TPageEmbedInfo fBase;

	slim_int fSMILInfoLen;
	TURLString fSrcURL;
	TString fClipBeginStr;
	TString fClipEndStr;
	TString fSysSoundVolumeStr;
	TString fSoundLevelStr;
	TString fSoundAlignStr;
	TString fRootLayoutStr;
	TString fNoDrawAreaStr;
};



#define SLIM_SMIL_DEFAULT_SOUND_LEVEL 100
#ifndef SLIM_CONFIG_SMIL_DEFAULT_BGCOLOR
#define SLIM_CONFIG_SMIL_DEFAULT_BGCOLOR SLIM_COLOR_WHITE
#endif


/*
 * API related
 */


/* others */
#define TPageDepot_IsImageInclusionSizeAvail(self, in_pix) ((TPageDepot_ImageInclusionFlag((self), (in_pix)) & SLIM_IMAGEINC_SIZEAVAIL) != 0)


/* util */

SLIM_END_C_LINKAGE

#endif
