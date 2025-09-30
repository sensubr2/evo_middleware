/*
	netdoc.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_NETDOC_H
#define SLIM_WWW_NETDOC_H

SLIM_BEGIN_C_LINKAGE

/*
 * ParserStore
 */

union TContentParserStore_ {
	TContentParser uContentParser;
	TTextHTMLParser uTextHTMLParser;
	TPlasticTextParser uTextPlainParser;
	TObjectAnyParser uObjectAnyParser;
	TViewerContentParser uViewerContentParser;
	TAnonymousParser uAnonymousParser;
#ifdef SLIM_CONFIG_USE_XML
	TXMLContentParser uXMLContentParser;
#endif
#ifdef SLIM_CONFIG_USE_RDF
	TRDFParser uRDFParser;
#endif
#ifdef SLIM_CONFIG_USE_RSS
	TRSSParser uRSSParser;
	TRSSTransformer uRSSTransformer;
#endif
#ifdef SLIM_CONFIG_USE_ATOM
	TAtomParser uAtomParser;
	TAtomTransformer uAtomTransformer;
#endif
#ifdef SLIM_CONFIG_USE_WML
	TWMLParser uWMLParser;
#endif
#ifdef SLIM_CONFIG_USE_SMIL
	TSMILParser uSMILParser;
#endif
#ifdef SLIM_CONFIG_USE_TINYHTML
	TTinyHTMLParser uTinyHTMLParser;
#endif
};
	/* only used for determining the max size of the union branches */

/*
 * NetDoc
 */
typedef slim_bool (*TNetDoc_StartProcessorProc)( TNetDoc* self );
typedef slim_bool (*NetDoc_NotifyMetainfoPoolProc)(TNetDoc *self, slim_int in_type, slim_pix in_pix);

struct TNetDocProcessorClass_ {
	TNetDoc_StartProcessorProc fStartProc;
	PageOutline_ItemSizeProc   fItemSizeProc;
};

struct TNetDocEvaluator_ {
	TContentParserClass *fContentParserClass;
	TNetDocProcessorClass *fNetDocProcessorClass;
};
typedef struct TNetDocEvaluator_ TNetDocEvaluator;

struct TNetDocClass_ {
	slim_int fMaxNetDocs;
	TNetDoc *fNetDoc;
	TBrowser *fBrowser;
	void *(*fAltAllocProc)(slim_int in_size);
	void (*fAltFreeProc)(void *self);
	TPageOutlineClass *fPageOutlineClass;
	TContentClass *fContentClass;
	TContentDeterminerClass *fDeterminerClass;
};
typedef struct TNetDocClass_ TNetDocClass;

#define SLIM_NETDOC_MAX_SCRIPT 8

struct TNetDocScript_ {
	slim_pix fPageThread;
	TString fWrittenText;
	slim_int fWrittenTextLen;
};
typedef struct TNetDocScript_ TNetDocScript;

#define SLIM_SCRIPTTYPE_FLAG_SCRIPTELEMENT_READY  (0x00000001)
#define SLIM_SCRIPTTYPE_FLAG_SCRIPTELEMENT_INTERRPUTED (0x00000002)
#define SLIM_SCRIPTTYPE_FLAG_SCRIPTELEMENT_ERROR (0x00000004)

struct TNetDoc_ {
	TNetDocClass *fClass;
	TNetDocChain *fNetDocChain;
	slim_int fFlag;
	TContent fContent;
	TNetDocEvaluator *fEvaluator;
	TURLString fBaseURL;
	TFixedString fBaseTarget;
	TContentParserStore fContentParserStore;
	TPageOutline fPageOutline;
	TNetDoc *fNext, *fPrev;
	slim_int fScriptDepth;
	slim_int fScriptType;
	slim_pix fAppendScriptElement;
	slim_pix fCurrentEventScript;
	TNetDocScript fScriptStack[SLIM_NETDOC_MAX_SCRIPT];
	TString fWrittenText;
	slim_int fWrittenTextLen;
	slim_int fWrittenTextCharSet;
	slim_int fDocWriteExpired;
	TURLString fWrittenTextURL;
	slim_int fWrittenTextMIMEType;
	TString fReplaceText;
	slim_int fReplaceTextLen;
	slim_pix fReplaceElement;
	slim_opaque fReplaceRequester;
	slim_int fReplaceType;
	slim_opaque fMetainfoPool;
	NetDoc_NotifyMetainfoPoolProc fNotifyMetainfoPoolProc;
	TInvokerInfo fInvokerInfo;

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
	slim_int fVirusFlag;
	TContentVirusChecker *fVirusChecker;
#endif
};

/*
 * NetDocChain
 */
struct TNetDocChainClass_ {
	TNetDocClass *fNetDocClass;
};
typedef struct TNetDocChainClass_ TNetDocChainClass;

struct TNetDocChain_ {
	TNetDocChainClass *fClass;
	TNetDoc fFirstNetDoc;
	TNetDoc *fLastNetDoc;
	TBrowserPane *fPane;
};


SLIM_END_C_LINKAGE

#endif
