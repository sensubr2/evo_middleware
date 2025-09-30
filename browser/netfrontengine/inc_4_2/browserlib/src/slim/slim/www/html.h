/*
	html.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_HTML_H
#define SLIM_WWW_HTML_H

#include <slim/www/htmltk.h>

SLIM_BEGIN_C_LINKAGE

/*-----------------------
	HTML URL Extractor
 -----------------------*/

typedef struct THTMLURLExtractor_ THTMLURLExtractor;

typedef slim_int (*HTMLURLExtractor_HandleElementProc)(THTMLURLExtractor *self, TxxMLToken *in_token, THTMLElementInfo *in_elem_info);

struct THTMLURLExtractorClass_ {
	slim_int fFlag;	/* SLIM_HTMLURLEXT_XXX */
	TMIMEInfoClass *fMIMEInfoClass;
	TURLSchemeInfoClass	*fURLSchemeInfoClass;
	TI18NConverterClass *fI18NConverterClass;
	TContentDeterminerClass *fContentDeterminerClass;
	THTMLTokenizerClass *fTokenizerClass;
	TTokenHandlerClass fTokenHandlerClass;
	HTMLURLExtractor_HandleElementProc fOpenElementProc;
	HTMLURLExtractor_HandleElementProc fCloseElementProc;
};
typedef struct THTMLURLExtractorClass_ THTMLURLExtractorClass;

/* don't delete in_url. need to duplicate in_url if necessary */
typedef slim_int (*HTMLURLExtractor_HandleURLProc)(THTMLURLExtractor *self, TURLString in_url, slim_int in_charset, THTMLElementInfo *in_elem_info, THTMLAttrInfo *in_attr_info, slim_int in_type);

struct THTMLURLExtractor_ {
	THTMLURLExtractorClass *fClass;
	slim_int fFlag;	/* SLIM_HTMLURLEXT_XXX */
	slim_short fModeTerminator;
	slim_short fObjectNests; /* be obsolete. remain for keeping data aligning */
	slim_int fMaxStayTime;
	TBrowserPane *fPane;
	TI18NConverter *fI18NConverter;
	TContentDeterminer fContentDeterminer;
	TURLString fBaseURL;
	TContent fContent;
	TTextContentReader fContentReader;
	THTMLTokenizer fTokenizer;
	TTokenHandler fTokenHandler;
	TReader fReader;
	TReaderInput fReaderInput;

	slim_opaque fUserData;
	HTMLURLExtractor_HandleURLProc fHandleURLProc;	/* virtual */
};

#define SLIM_HTMLURLEXT_NONE		0x00000000
#define SLIM_HTMLURLEXT_BASE		0x00000001
#define SLIM_HTMLURLEXT_FRAMESET	0x00000002
#define SLIM_HTMLURLEXT_IMAGE		0x00000004
#define SLIM_HTMLURLEXT_EMBED		0x00000008
#define SLIM_HTMLURLEXT_APPLET		0x00000010
#define SLIM_HTMLURLEXT_IFRAME		0x00000020
#define SLIM_HTMLURLEXT_FRAME		0x00000040
#define SLIM_HTMLURLEXT_SCRIPT		0x00000080
#define SLIM_HTMLURLEXT_EXT_STYLE	0x00000100
#define SLIM_HTMLURLEXT_EXT_SCRIPT	0x00000200

#define SLIM_HTMLURLEXT_ALL			(	SLIM_HTMLURLEXT_BASE		| \
										SLIM_HTMLURLEXT_FRAMESET	| \
										SLIM_HTMLURLEXT_IMAGE		| \
										SLIM_HTMLURLEXT_EMBED		| \
										SLIM_HTMLURLEXT_APPLET		| \
										SLIM_HTMLURLEXT_IFRAME		| \
										SLIM_HTMLURLEXT_FRAME		| \
										SLIM_HTMLURLEXT_SCRIPT		| \
										SLIM_HTMLURLEXT_EXT_STYLE	| \
										SLIM_HTMLURLEXT_EXT_SCRIPT		)

#define SLIM_HTMLURLEXT_DEFAULT		SLIM_HTMLURLEXT_ALL

enum {
	SLIM_HTMLURLEXT_TYPE_IMAGE = 0,
	SLIM_HTMLURLEXT_TYPE_CSS,
	SLIM_HTMLURLEXT_TYPE_SCRIPT,
	SLIM_HTMLURLEXT_TYPES
};


/*-------------------------------
	HTML Inclusion Pre-Fetcher
 -------------------------------*/

struct THTMLInclPreFetcher_ {
	slim_int fFlag;
	THTMLURLExtractor fExtractor;
};
typedef struct THTMLInclPreFetcher_ THTMLInclPreFetcher;

#define SLIM_HTMLINCLPF_FLAG_NONE	0x00000000
#define SLIM_HTMLINCLPF_FLAG_DONE	0x00000001
#define SLIM_HTMLINCLPF_FLAG_ERROR	0x00000002


/* declare */
typedef struct TTextHTMLParser_ TTextHTMLParser;


/*
 * HTMLTokenHandler
 */
typedef slim_int (* TextHTMLParser_HandleTokenProc)(TTextHTMLParser *self, TxxMLToken *in_token);
typedef struct THTMLTokenHandlerClass_ THTMLTokenHandlerClass;
struct THTMLTokenHandlerClass_ {
	TTokenHandlerClass fBase;
	TextHTMLParser_HandleTokenProc fHandleText;
	TextHTMLParser_HandleTokenProc fHandleStartTag;
	TextHTMLParser_HandleTokenProc fHandleEndTag;
	TextHTMLParser_HandleTokenProc fHandleCDSect;
	TextHTMLParser_HandleTokenProc fHandleDTD;
	TextHTMLParser_HandleTokenProc fHandleComment;
	TextHTMLParser_HandleTokenProc fHandlePI;
	TextHTMLParser_HandleTokenProc fHandleReference;
};

typedef struct THTMLTokenHandler_ THTMLTokenHandler;
struct THTMLTokenHandler_ {
	TTokenHandler fBase;
};

/*
 * HTMLAttrBuilder
 */
typedef struct TTempHTMLAttrItem_ TTempHTMLAttrItem;
struct TTempHTMLAttrItem_ {
	TOutlineNameID fNameID;
	slim_split_ss fVal;
	slim_int fFlag;
};

typedef struct THTMLAttrBuilder_ THTMLAttrBuilder;

typedef slim_int (*HTMLAttrBuilder_ReviseAttrsProc)(THTMLAttrBuilder *self, THTMLElementInfo *in_info, slim_pix in_pix);
typedef struct THTMLAttrBuilderClass_ THTMLAttrBuilderClass;
struct THTMLAttrBuilderClass_ {
	HTMLAttrBuilder_ReviseAttrsProc fReviseAttrs;
	TxxMLSchemaStore *fSchemaStore;
};

struct THTMLAttrBuilder_ {
	THTMLAttrBuilderClass *fClass;
	slim_bool fHasFSItem;
	TSpecFastArray fAttrList;
#define SLIM_HTMLATTRBUILDER_EXISTFLAGSIZE 32	 /* needs more than (SLIM_TOKEN_HTAT_TOKENS(+UserDefinedIDs)/8) bytes */
	TVarLenBitFlag fExistFlag;
	slim_byte fBitField[SLIM_HTMLATTRBUILDER_EXISTFLAGSIZE];
	TxxMLSchema *fDefaultSchema;
	slim_opaque fUserData;
};

/*
 * HTMLParser
 */
struct TTextHTMLParserClass_ {
	TContentParserClass fBase;
	slim_int fFlag;
	THTMLTokenizerClass *fTokenizerClass;
	THTMLTokenHandlerClass fTokenHandlerClass;
	THTMLAttrBuilderClass fAttrBuilderClass;
#ifdef SLIM_CONFIG_USE_PREFETCH_INCLUSION
	THTMLURLExtractorClass fURLExtractorClass;
#endif
};
typedef struct TTextHTMLParserClass_ TTextHTMLParserClass;

struct TTextHTMLParserProgressState_ {
	slim_int fFlag;
	slim_pix fWriterPix;	/* of outline */
	slim_int fTokenizerMode;
	slim_short fModeTerminator;
	slim_short fTableNests;
	slim_short fPreNests;
	slim_pix fFormPix;
	slim_int fRewindOffset;
#if 0
	slim_pix fNSMapRoot;
#endif
};
typedef struct TTextHTMLParserProgressState_ TTextHTMLParserProgressState;

struct TTextHTMLParser_ {
	TContentParser fBase;
	slim_int fFlag;
	slim_pix fWriterPix;	/* of outline */
	slim_pix fPartialRoot;
	slim_short fModeTerminator;
	slim_short fTableNests;
	slim_short fPreNests;
	slim_pix fFormPix;
	THTMLTokenizer fTokenizer;
	THTMLTokenHandler fTokenHandler;
	TReader fReader;
	TReaderInput fInput;
	THTMLAttrBuilder fAttrBuilder;
	slim_int fEOLs;
	slim_int fRewindOffset;
	slim_pix fNSMapRoot;
	TxxMLSchema *fElementSchema;
	TTextHTMLParserProgressState fSaveStorage;
	slim_pix fScriptStatePix; /* for speculative parse */
#ifdef SLIM_CONFIG_USE_PREFETCH_INCLUSION
	THTMLInclPreFetcher fInclPreFetcher;
#endif
#ifdef SLIM_CONFIG_DEBUG
	slim_int fStartedScripts;
#endif
};

/*
 * ObjectAnyParser
 */
struct TObjectAnyParserClass_ {
	TTextHTMLParserClass fBase;
	slim_int fFlag;
};
typedef struct TObjectAnyParserClass_ TObjectAnyParserClass;

struct TObjectAnyParser_ {
	TTextHTMLParser fBase;
};
typedef struct TObjectAnyParser_ TObjectAnyParser;

/*
 * HTMLBox
 */

#define SLIM_HTMLBOX_MEMBER_ELEMENT							\
	TOutlineItem_Element fBase;							\
	slim_pix fStyle;

struct THTMLBox_Object_ {
	TOutlineItem_Object fBase;
};
typedef struct THTMLBox_Object_ THTMLBox_Object;

struct THTMLBox_Element_ {
	SLIM_HTMLBOX_MEMBER_ELEMENT
};
typedef struct THTMLBox_Element_ THTMLBox_Element;

struct THTMLBox_LinkElement_ {
	SLIM_HTMLBOX_MEMBER_ELEMENT
	slim_pix fPageStyle;
};
typedef struct THTMLBox_LinkElement_ THTMLBox_LinkElement;

struct THTMLBox_StyleElement_ {
	SLIM_HTMLBOX_MEMBER_ELEMENT
	slim_pix fPageStyle;
};
typedef struct THTMLBox_StyleElement_ THTMLBox_StyleElement;

struct THTMLBox_ImageElement_ {
	SLIM_HTMLBOX_MEMBER_ELEMENT
	slim_pix fPageImage;
};
typedef struct THTMLBox_ImageElement_ THTMLBox_ImageElement;

struct THTMLBox_FormElement_ {
	SLIM_HTMLBOX_MEMBER_ELEMENT
	slim_pix fPageForm;
};
typedef struct THTMLBox_FormElement_ THTMLBox_FormElement;

struct THTMLBox_InputElement_ {
	SLIM_HTMLBOX_MEMBER_ELEMENT
	slim_pix fPageImage;	/* for <input type="image" /> */
	slim_pix fPageInput;
};
typedef struct THTMLBox_InputElement_ THTMLBox_InputElement;

struct THTMLBox_ProgElement_ {
	SLIM_HTMLBOX_MEMBER_ELEMENT
	slim_pix fPageProg;
};
typedef struct THTMLBox_ProgElement_ THTMLBox_ProgElement;

struct THTMLBox_ListElement_ {
	SLIM_HTMLBOX_MEMBER_ELEMENT
	slim_int fCounter;
};
typedef struct THTMLBox_ListElement_ THTMLBox_ListElement;

struct THTMLBox_FrameSetElement_ {
	SLIM_HTMLBOX_MEMBER_ELEMENT
	slim_pix fPageFrameSet;
};
typedef struct THTMLBox_FrameSetElement_ THTMLBox_FrameSetElement;

struct THTMLBox_FrameElement_ {
	SLIM_HTMLBOX_MEMBER_ELEMENT
	slim_pix fPageFrame;
};
typedef struct THTMLBox_FrameElement_ THTMLBox_FrameElement;

struct THTMLBox_EmbedElement_ {
	SLIM_HTMLBOX_MEMBER_ELEMENT
	slim_pix fPageEmbed;
};
typedef struct THTMLBox_EmbedElement_ THTMLBox_EmbedElement;

struct THTMLBox_ObjectElement_ {
	SLIM_HTMLBOX_MEMBER_ELEMENT
	slim_int fObjectType;	/* SLIM_TKID_HTEL_xxx */
	slim_bool fInPageStandBy;
	union {
		slim_pix fPageStandBy;
		slim_pix fPageImage;
		slim_pix fPageFrame;
		slim_pix fPageEmbed;
	} u;
};
typedef struct THTMLBox_ObjectElement_ THTMLBox_ObjectElement;

struct THTMLBox_AppletElement_ {
	SLIM_HTMLBOX_MEMBER_ELEMENT
	slim_pix fPageEmbed;
	slim_bool fEnable;
};
typedef struct THTMLBox_AppletElement_ THTMLBox_AppletElement;

struct THTMLBox_BGSoundElement_ {
	SLIM_HTMLBOX_MEMBER_ELEMENT
	slim_pix fInclPix;
};
typedef struct THTMLBox_BGSoundElement_ THTMLBox_BGSoundElement;

struct THTMLBox_ScriptElement_ {
	SLIM_HTMLBOX_MEMBER_ELEMENT
	slim_int fScriptFlag;
	slim_pix fStatePix;
	slim_pix fPageScript;
};
typedef struct THTMLBox_ScriptElement_ THTMLBox_ScriptElement;

struct THTMLBox_Text_ {
	TOutlineItem_Text fBase;
	slim_pix fEditorTextNode;
};
typedef struct THTMLBox_Text_ THTMLBox_Text;

#ifdef SLIM_CONFIG_USE_CANVAS
struct THTMLBox_CanvasElement_ {
	SLIM_HTMLBOX_MEMBER_ELEMENT
	slim_pix fPageCanvas;
	slim_bool fReplaced; /* If slim_true, the CANVAS element is enabled and visible. This is used only for turning on/off SLIM_HTMLMAKER_PREPARE_INOBJECT and SLIM_HTMLMAKER_CHECK_INOBJECT flags */
};
typedef struct THTMLBox_CanvasElement_ THTMLBox_CanvasElement;
#endif /* SLIM_CONFIG_USE_CANVAS */

#ifdef SLIM_CONFIG_USE_MEDIA
enum {
	SLIM_HTMLBOX_MEDIA_STATE_EMPTY = 0,
	SLIM_HTMLBOX_MEDIA_STATE_CREATED,
	SLIM_HTMLBOX_MEDIA_STATE_PREPARED,
	SLIM_HTMLBOX_MEDIA_STATES
};

struct THTMLBox_MediaElement_ {
	THTMLBox_EmbedElement fBase;
	slim_pix fCandidate;
	slim_pix fNextCandidate;
	slim_int fState;
	TPageEmbedInfo* fEmbedInfo;

};
typedef struct THTMLBox_MediaElement_ THTMLBox_MediaElement;
#endif /* SLIM_CONFIG_USE_MEDIA */

struct THTMLBox_OutputElement_ {
	SLIM_HTMLBOX_MEMBER_ELEMENT
	slim_pix fPageOutput;
};
typedef struct THTMLBox_OutputElement_ THTMLBox_OutputElement;

union THTMLBox_ {
	THTMLBox_Object uObject;
	THTMLBox_Element uElement;
	THTMLBox_LinkElement uLinkElement;
	THTMLBox_StyleElement uStyleElement;
	THTMLBox_ImageElement uImageElement;
	THTMLBox_FormElement uFormElement;
	THTMLBox_InputElement uInputElement;
	THTMLBox_ProgElement uProgElement;
	THTMLBox_ListElement uListElement;
	THTMLBox_FrameSetElement uFrameSetElement;
	THTMLBox_FrameElement uFrameElement;
	THTMLBox_EmbedElement uEmbedElement;
	THTMLBox_ObjectElement uObjectElement;
	THTMLBox_AppletElement uAppletElement;
	THTMLBox_BGSoundElement uBGSoundElement;
	THTMLBox_ScriptElement uScriptElement;
	THTMLBox_Text uText;
#ifdef SLIM_CONFIG_USE_CANVAS
	THTMLBox_CanvasElement uCanvasElement;
#endif /* SLIM_CONFIG_USE_CANVAS */
#ifdef SLIM_CONFIG_USE_MEDIA
	THTMLBox_MediaElement uMediaElement;
#endif /* SLIM_CONFIG_USE_MEDIA */
	THTMLBox_OutputElement uOutputElement;
};

/*
 * HTMLPageMaker
 */
typedef struct THTMLPageMaker_ THTMLPageMaker;
typedef union THTMLBox_ THTMLBox;

struct THTMLPageMakerStylePref_ {
	slim_int fDDStartMargin, fDDStartMarginDenom, fDDStartMarginUnit;
	slim_int fDDStartPadding, fDDStartPaddingDenom, fDDStartPaddingUnit;
	slim_int fListStartMargin, fListStartMarginDenom, fListStartMarginUnit;
	slim_int fListStartPadding, fListStartPaddingDenom, fListStartPaddingUnit;
	slim_int fListTopMargin, fListBottomMargin, fListVertMarginDenom, fListVertMarginUnit;
	slim_int fPTopMargin, fPBottomMargin, fPVertMarginDenom, fPVertMarginUnit;
	slim_int fPreTopMargin, fPreBottomMargin, fPreVertMarginDenom, fPreVertMarginUnit;
	slim_int fBlockquoteTopMargin, fBlockquoteTopMarginDenom, fBlockquoteTopMarginUnit;
	slim_int fBlockquoteBottomMargin, fBlockquoteBottomMarginDenom, fBlockquoteBottomMarginUnit;
	slim_int fBlockquoteLeftMargin, fBlockquoteLeftMarginDenom, fBlockquoteLeftMarginUnit;
	slim_int fBlockquoteRightMargin, fBlockquoteRightMarginDenom, fBlockquoteRightMarginUnit;
	slim_int fH1TopMargin, fH1BottomMargin;
	slim_int fH2TopMargin, fH2BottomMargin;
	slim_int fH3TopMargin, fH3BottomMargin;
	slim_int fH4TopMargin, fH4BottomMargin;
	slim_int fH5TopMargin, fH5BottomMargin;
	slim_int fH6TopMargin, fH6BottomMargin;
};
typedef struct THTMLPageMakerStylePref_ THTMLPageMakerStylePref;

struct THTMLPageMakerCompactStylePref_ {
	slim_int fCanvasVertMargin, fCanvasVertMarginDenom, fCanvasVertMarginUnit;
	slim_int fCanvasHorzMargin, fCanvasHorzMarginDenom, fCanvasHorzMarginUnit;
	slim_int fDDStartMargin, fDDStartMarginDenom, fDDStartMarginUnit;
	slim_int fDDStartPadding, fDDStartPaddingDenom, fDDStartPaddingUnit;
	slim_int fListStartMargin, fListStartMarginDenom, fListStartMarginUnit;
	slim_int fListStartPadding, fListStartPaddingDenom, fListStartPaddingUnit;
	slim_int fListVertMargin, fListVertMarginDenom, fListVertMarginUnit;
	slim_int fPVertMargin, fPVertMarginDenom, fPVertMarginUnit;
	slim_int fPreVertMargin, fPreVertMarginDenom, fPreVertMarginUnit;
	slim_int fBlockquoteVertMargin, fBlockquoteVertMarginDenom, fBlockquoteVertMarginUnit;
	slim_int fBlockquoteLeftMargin, fBlockquoteLeftMarginDenom, fBlockquoteLeftMarginUnit;
	slim_int fBlockquoteRightMargin, fBlockquoteRightMarginDenom, fBlockquoteRightMarginUnit;
	slim_int fH1VertMargin, fH1VertMarginDenom, fH1VertMarginUnit;
	slim_int fH2VertMargin, fH2VertMarginDenom, fH2VertMarginUnit;
	slim_int fH3VertMargin, fH3VertMarginDenom, fH3VertMarginUnit;
	slim_int fH4VertMargin, fH4VertMarginDenom, fH4VertMarginUnit;
	slim_int fH5VertMargin, fH5VertMarginDenom, fH5VertMarginUnit;
	slim_int fH6VertMargin, fH6VertMarginDenom, fH6VertMarginUnit;
};
typedef struct THTMLPageMakerCompactStylePref_ THTMLPageMakerCompactStylePref;

typedef slim_int (*HTMLBoxHandlers_HandleProc)(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box);
struct THTMLBoxHandlers_ {
	struct {
		HTMLBoxHandlers_HandleProc fOpen;
		HTMLBoxHandlers_HandleProc fClose;
	} fRoot;
	struct {
		HTMLBoxHandlers_HandleProc fOpen;
		HTMLBoxHandlers_HandleProc fClose;
	} fText;
	struct {
		HTMLBoxHandlers_HandleProc fOpen;
		HTMLBoxHandlers_HandleProc fClose;
	} fElement;
};
typedef struct THTMLBoxHandlers_ THTMLBoxHandlers;

typedef slim_bool (*HTMLPageMaker_InitStyleProc)(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
typedef slim_bool (*HTMLPageMaker_CallDefaultStyleProc)(THTMLPageMaker *self, slim_pix in_box_pix, THTMLBox *in_box, TElementStyleInitializer *in_style_init);
typedef void (*HTMLPageMaker_NotifyDoneProc)(THTMLPageMaker *self);

struct THTMLPageMakerClass_ {
	TPageMakerClass fBase;
	slim_int fFlag;
	slim_bool fEnableScriptEngine;
	THTMLPageMakerStylePref fStylePref;
	THTMLPageMakerCompactStylePref fCompactStylePref;
	THTMLBoxHandlers fPrepareHandlers;
	THTMLBoxHandlers fCheckHandlers;
	THTMLBoxHandlers fFormatHandlers;
	HTMLPageMaker_InitStyleProc *fInitElementStyleProcTable;
	slim_int fInitElementStyleProcTableSize;
	HTMLPageMaker_InitStyleProc *fInitAttrStyleProcTable;
	slim_int fInitAttrStyleProcTableSize;
	HTMLPageMaker_CallDefaultStyleProc fCallDefaultStyleProc;
	slim_int fDefaultBaseFontSize;
	HTMLPageMaker_NotifyDoneProc fNotifyDoneProc;
};
typedef struct THTMLPageMakerClass_ THTMLPageMakerClass;

struct THTMLPageMakerProgressState_ {
	slim_int fStateFlag;
	slim_int fState;
	TPageOutlineTraverse fTraversePrepare;
	TPageOutlineTraverse fTraverseCheck;
	TPageOutlineTraverse fTraverseFormat;
	slim_pix fCheckableBoxPix;
	slim_int fCheckableBoxDir;
	slim_pix fFormatableBoxPix;
	slim_int fFormatableBoxDir;
	slim_int fStopFormatCount;
	slim_int fStopCheckCount;
	slim_int fPseudoA;
	TColor fBasefontColor;
	slim_int fBasefontSize;
	TColor fBodyColor;	/* obsolete */
	slim_pix fPartialParentPix;
	slim_pix fPartialStartPix;
	slim_pix fPartialEndPix;
	slim_pix fUnformatParentPix;
	slim_pix fUnformatStartPix;
	slim_pix fUnformatEndPix;
	slim_bool fDeleteElement;
	TPageOutlineTraverse fTraverseUnformat;
	TInvokerInfo fInvokerInfo;
};
typedef struct THTMLPageMakerProgressState_ THTMLPageMakerProgressState;

struct THTMLMutateManager_ {
	TTree fTree;
};
typedef struct THTMLMutateManager_ THTMLMutateManager;

struct THTMLPageMaker_ {
	TPageMaker fBase;
	slim_int fPageMakerFlag;
	slim_int fNextFormatTime;
	THTMLPageMakerProgressState *fCurrentState;
	THTMLPageMakerProgressState fPrimaryState;
	THTMLPageMakerProgressState fPartialState;
	THTMLMutateManager fManager;
};

SLIM_END_C_LINKAGE

#endif
