/*
	svgdepot.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WWW_SVG_DEPOT_H_PRIVATE
#define SLIM_WWW_SVG_DEPOT_H_PRIVATE

#include <slim/libinet.h>
#include <slim/libcodec.h>
#include <slim/libeagle.h>
#include <slim/www/ml/svg/svg.h>
#include <slim/private/www/ml/svg/svgbase.h>
#include <slim/private/www/ml/svg/svgdoc.h>
#include <slim/private/www/ml/svg/gzip.h>


SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG

/* 
 * TSVGResourceDepot API
 */
enum {
	SLIM_SVG_INCL_ITEM_TYPE_ROOT,
	SLIM_SVG_INCL_ITEM_TYPE_UNCERTAIN,
	SLIM_SVG_INCL_ITEM_TYPE_IMAGE,
	SLIM_SVG_INCL_ITEM_TYPE_DOCUMENT,
	SLIM_SVG_INCL_ITEM_TYPE_GZIP,
	SLIM_SVG_INCL_ITEM_TYPE_STYLESHEET,
	SLIM_SVG_INCL_ITEM_TYPE_INVALID,
	SLIM_SVG_INCL_ITEM_TYPES
};


typedef struct TSVGResourceDepotClass_ TSVGResourceDepotClass;
typedef struct TSVGResourceDepot_      TSVGResourceDepot;

slim_bool  SVGResourceDepot_Initialize(TSVGResourceDepotClass* in_cls);
void       SVGResourceDepot_Finalize(TSVGResourceDepotClass* in_cls);
void       SVGResourceDepot_SetPref(TSVGResourceDepotClass* in_cls, TSVGPrefSet *in_pref);

slim_bool TSVGResourceDepot_Initialize(TSVGResourceDepotClass* in_cls, TSVGResourceDepot* self, TTree* in_allocator, TMessageQueue* in_queue);
void      TSVGResourceDepot_Finalize(TSVGResourceDepot* self);
void      TSVGResourceDepot_SetCurrentTick(TSVGResourceDepot* self, slim_int in_curr);
slim_int  TSVGResourceDepot_Progress(TSVGResourceDepot* self);
slim_int  TSVGResourceDepot_SleepTime(TSVGResourceDepot* self);

/* tree traversal */
slim_pix  TSVGResourceDepot_RootDocument(TSVGResourceDepot* self);
void      TSVGResourceDepot_Trav(TSVGResourceDepot* self, TTreeTraverse* out_trav);
slim_bool TSVGResourceDepot_Trav_Next(TSVGResourceDepot* self, TTreeTraverse* out_trav);

/* item creation/destruction */
void     TSVGResourceDepot_DisposeItem(TSVGResourceDepot* self, slim_pix in_pix);

/* tree operation */
void     TSVGResourceDepot_ChainItem(TSVGResourceDepot* self, slim_pix in_parent, slim_pix in_item);
slim_pix  TSVGResourceDepot_Parent(TSVGResourceDepot* self, slim_pix in_item);
slim_bool TSVGResourceDepot_IsDescendant(TSVGResourceDepot* self, slim_pix in_parent, slim_pix in_item);
/* dereference */
slim_int      TSVGResourceDepot_ItemType(TSVGResourceDepot* self, slim_pix in_pix);
TFixedString    TSVGResourceDepot_MakeURL(TSVGResourceDepot* self, slim_pix in_pix);
TSVGDocument* TSVGResourceDepot_Document(TSVGResourceDepot* self, slim_pix in_pix);
TSVGImage*    TSVGResourceDepot_Image(TSVGResourceDepot* self, slim_pix in_pix);
TRequestURLContext TSVGResourceDepot_Context(TSVGResourceDepot* self, slim_pix in_pix);
slim_pix      TSVGResourceDepot_FindItemByRequest(TSVGResourceDepot* self, TRequestURLContext in_ctx);
slim_int      TSVGResourceDepot_NotifyRequested(TSVGResourceDepot* self, TRequestURLContext in_ctx, slim_pix in_pix);

/*
 * for provider 
 */
slim_bool TSVGResourceDepot_IsParental(TSVGResourceDepot* self, slim_pix in_item_pix);
slim_pix  TSVGResourceDepot_AppendSource(TSVGResourceDepot* self, TRequestURLContext in_ctx, TContentSource in_src);
slim_pix  TSVGResourceDepot_SetRootSource(TSVGResourceDepot* self, TContentSource in_src);
TContentSource TSVGResourceDepot_Source(TSVGResourceDepot* self, slim_pix in_pix);

/* internal message deliver */
slim_bool TSVGResourceDepot_PostNotify(TSVGResourceDepot* self, slim_int in_type, slim_pix in_item);

/* for set supporting language */
slim_int TSVGResourceDepot_SetSystemLanguageSS(TSVGResourceDepot *self, slim_char *in_s, slim_int in_len);

TMessageQueue* TSVGResourceDepot_NotifyList(TSVGResourceDepot* self);

/*
 * implementation:
 *
 * TSVGResourceDepot: 
 * external resouce container
 */

slim_bool TLinearArray_InitAsString(TLinearArray* self);
slim_int  TLinearArray_AppendConvertedOne(TLinearArray* self, slim_int in_to, slim_int in_from, slim_split_ss* inout_ss);
slim_int  TLinearArray_AppendConverted(TLinearArray* self, slim_int in_to, slim_int in_from, slim_split_ss* inout_ss);

enum {
	SLIM_SVG_DOCHOLDER_STATE_CREATED,
	SLIM_SVG_DOCHOLDER_STATE_PARSING,
	SLIM_SVG_DOCHOLDER_STATE_DONE,
	SLIM_SVG_DOCHOLDER_STATES
};

#define SLIM_SVG_MAX_DOCUMENTS  32

typedef struct TSVGDocumentHolder_   TSVGDocumentHolder;

struct TSVGDocumentBuilder_ {
	TXMLReaderInput    fReaderInput;
	TTextXMLReader     fReader;
	TXMLContentHandler fCntHandler;
	TXMLLexicalHandler fLexHandler;
	TXMLErrorHandler   fErrorHandler;
	TSVGOutlineBuildCookie fCookie;
	TLinearArray fText;
	slim_int     fTextCharset;
	slim_int     fSourceReadLength;
	slim_int     fLangset;
	TSVGContentError* fError;
};
typedef struct TSVGDocumentBuilder_ TSVGDocumentBuilder;

/* open just for test */
slim_bool TSVGDocumentBuilder_Init(TSVGDocumentBuilder* self, TSVGResourceDepotClass* in_cls, TSVGDocument* in_doc, TMessageQueue *fQueue);
void      TSVGDocumentBuilder_Tidy(TSVGDocumentBuilder* self);
slim_int  TSVGDocumentBuilder_AppendConverted(TSVGDocumentBuilder* self, TContentSourceInfo* in_src_ck);
slim_int  TSVGDocumentBuilder_ParseProgress(TSVGDocumentBuilder* self, TStayCookie* in_stay, TContentSourceInfo* in_src_ck);
#define   TSVGDocumentBuilder_SetContentError(self, err) ((self)->fError = (err))
struct TSVGDocumentHolder_ {
	slim_pix fIndex;
	slim_int fState;
	TSVGDocument fDocument;
	TSVGDocumentBuilder fBuilder;
};

/* export just for testing ... */
slim_bool TSVGDocumentHolder_Init(TSVGDocumentHolder* self, TSVGDocumentClass* in_dcls, slim_pix in_idx, TSVGSwitchInfo *in_switch);
void      TSVGDocumentHolder_Tidy(TSVGDocumentHolder* self);
slim_int  TSVGDocumentHolder_Progress(TSVGDocumentHolder* self, TSVGResourceDepot* in_depot, TStayCookie* in_stay, TContentSource in_src);

#define SLIM_SVG_MAX_IMAGES    128

typedef struct TSVGImageHolder_      TSVGImageHolder;

enum {
	SLIM_SVG_IMGHOLDER_STATE_CREATED,
	SLIM_SVG_IMGHOLDER_STATE_PREPARE_DECODING,
	SLIM_SVG_IMGHOLDER_STATE_DECODING,
	SLIM_SVG_IMGHOLDER_STATE_DELAY,
	SLIM_SVG_IMGHOLDER_STATE_DONE,
	SLIM_SVG_IMGHOLDER_STATE_ERROR,
	SLIM_SVG_IMGHOLDER_STATES
};

struct TSVGImageHolder_ {
	slim_pix fIndex;
	slim_int fState; 			/* SLIM_SVG_IMGHOLDER_STATE_* */
	TSVGImage fSVGImage;
	TImageDecoderClass *fImageDecoderClass;
	TImageDecoder fImageDecoder;
	slim_int fNextFrameExpire;
	slim_int fCurFrame;
	slim_int fDecodedLoop;
};

slim_bool TSVGImageHolder_Init(TSVGImageHolder* self, TSVGImageClass* in_icls, TImageDecoderClassPool* in_pool, slim_pix in_idx, slim_int in_mime_type);
void      TSVGImageHolder_Tidy(TSVGImageHolder* self);
slim_int  TSVGImageHolder_Progress(TSVGImageHolder* self, TSVGResourceDepot* in_depot, TStayCookie* in_stay, TContentSource in_src);

/* guess charset */
slim_int slim_svg_guess_charset(slim_char *in_s, slim_int in_len);

/* TSVGZHolder */

enum {
	SLIM_SVG_SVGZHOLDER_STATE_INFLATING,
	SLIM_SVG_SVGZHOLDER_STATE_DONE,
	SLIM_SVG_SVGZHOLDER_STATES
};

#define SLIM_SVG_MAX_SVGZ  32

typedef struct TSVGZHolder_ TSVGZHolder;

struct TSVGZHolder_ {
	slim_pix fIndex;
	slim_int fState;
	THandleContentSource fHCntSrc;
	TGZipInflater *fInflater;
	slim_int fInputed, fOutputed;
};

slim_bool TSVGZHolder_Init(TSVGZHolder* self, slim_pix in_idx);
void      TSVGZHolder_Tidy(TSVGZHolder* self);
slim_int  TSVGZHolder_Progress(TSVGZHolder *self, TSVGResourceDepot *in_depot, TStayCookie *in_stay, TContentSource in_src);
TSVGZHolder* TSVGResourceDepot_NewSVGZ(TSVGResourceDepot* in_depot, slim_pix in_idx);
void	TSVGResourceDepot_DeleteSVGZ(TSVGResourceDepot* in_depot, TSVGZHolder *self);

/* TSVGStyleSheetHolder */
typedef struct TSVGStyleSheetHolder_ TSVGStyleSheetHolder;

enum {
	SLIM_SVG_STYLESHEETHOLDER_STATE_CREATED,
	SLIM_SVG_STYLESHEETHOLDER_STATE_PROCESSING,
	SLIM_SVG_STYLESHEETHOLDER_STATE_DONE,
	SLIM_SVG_STYLESHEETHOLDER_STATE_ERROR,
	SLIM_SVG_STYLESHEETHOLDER_STATES
};
struct TSVGStyleSheetHolder_ {
	slim_pix fIndex;
	slim_int fState;
	/* more will come */
};

slim_bool TSVGStyleSheetHolder_Init(TSVGStyleSheetHolder *self, slim_pix in_idx);
void      TSVGStyleSheetHolder_Tidy(TSVGStyleSheetHolder *self);
slim_int  TSVGStyleSheetHolder_Progress(TSVGStyleSheetHolder *self, TSVGResourceDepot *in_depot, TStayCookie *in_stay, TContentSource in_src);
TSVGStyleSheetHolder* TSVGResourceDepot_NewStyleSheet(TSVGResourceDepot* in_depot, slim_pix in_idx);
void      TSVGResourceDepot_DeleteStyleSheet(TSVGResourceDepot* in_depot, TSVGStyleSheetHolder* self);

/* TSVGInclItem */

enum {
	SLIM_SVG_INCL_ITEM_STATE_CREATED,
	SLIM_SVG_INCL_ITEM_STATE_PROCESSING,
	SLIM_SVG_INCL_ITEM_STATE_DONE,
	SLIM_SVG_INCL_ITEM_STATE_ERROR,
	SLIM_SVG_INCL_ITEM_STATES,
};

struct TSVGInclItem_ {
	slim_int           fState;
	slim_int           fType; /* SLIM_SVG_INCL_ITEM_TYPE_* */
	slim_bool          fRequestResponded;
	TContentSource     fSource;
	TRequestURLContext fContext;
	union {
		TSVGDocumentHolder* uDocument;
		TSVGImageHolder*    uImage;
		TSVGZHolder*        uSVGZ;
		TSVGStyleSheetHolder* uStyleSheet;
	} fHolder;
};
typedef struct TSVGInclItem_ TSVGInclItem;

/* implementation */
slim_bool TSVGInclItem_Initialize(TSVGInclItem* self, TSVGResourceDepot* in_depot, TContentSource in_source, TRequestURLContext in_ctx);
void      TSVGInclItem_Finalize(TSVGInclItem* self, TSVGResourceDepot* in_depot);
slim_int  TSVGInclItem_Progress(TSVGInclItem* self, slim_pix self_pix, TSVGResourceDepot* in_depot, TStayCookie* in_stay);
slim_int  TSVGInclItem_SetImage(TSVGInclItem* self, TSVGResourceDepot* in_depot);
slim_int  TSVGInclItem_SetDocument(TSVGInclItem* self, TSVGResourceDepot* in_depot);

slim_bool  slim_svg_uri_is_absolute(slim_char* in_s, slim_int in_len);
#define    slim_svg_uri_is_absolute_cs(s) slim_svg_uri_is_absolute(s, slim_strlen(s))
#define    slim_svg_resolve_url_cs(bs, rs) slim_svg_resolve_url(bs, slim_strlen(bs), rs, slim_strlen(rs))
TFixedString slim_svg_resolve_url_fs(TFixedString in_base, TFixedString in_rela);

struct TSVGResourceDepotClass_ {
	/* external classes : should be given */
	slim_bool fActivated;
	TSVGPrefSet* fPref;
	TTextXMLReaderClass* fXMLReaderClass;
	TImageDecoderClassPool* fImageDecoderClassPool;

	/* internal classes : set automatically or initialized internally */
	TXMLContentHandlerClass fSVGContentHandlerClass;
	TXMLLexicalHandlerClass fSVGLexicalHandlerClass;
	TXMLErrorHandlerClass   fSVGErrorHandlerClass;
	TSVGDocumentClass fDocumentClass;
	TSVGImageClass    fImageClass;
	THandleContentSourceClass fHCntSrcClass; /* for .svgz */

	TMemQuota fDocHolders;
	TMemQuota fImageHolders;
	TMemQuota fSVGZHolders;
	TMemQuota fStyleSheetHolders;
};

enum {
	SLIM_SVG_DEPOT_NOTIFY_DOCUMENT_CREATED,
	SLIM_SVG_DEPOT_NOTIFY_IMAGE_DECODED,
	SLIM_SVG_DEPOT_NOTIFY_REQUEST_DONE,
	SLIM_SVG_DEPOT_NOTIFY_INVALID_SOURCE,
	SLIM_SVG_DEPOT_NOTIFIES
};

struct TDepotNotifyItem_ {
	TMessageItem       fBase;
	slim_pix           fItem;
};
typedef struct TDepotNotifyItem_ TDepotNotifyItem;

struct TSVGResourceDepot_ {
	TSVGResourceDepotClass* fClass;

	/* implementation. */
	TMessageQueue* fQueue;
	TTree*   fAllocator;
	slim_pix fRoot;
	TMessageQueue  fNotifyList;

	slim_pix fCurrentItem;
	slim_int fCurrentDir;
	slim_int fSleeps;
	slim_int fAppends;

	slim_int fCurrent;			/* current time */
	slim_int fNextExpire;

	TSVGSwitchInfo fSwitchInfo;
};

#endif /* SLIM_CONFIG_USE_SVG */

SLIM_END_C_LINKAGE

#endif/*SLIM_WWW_SVG_DEPOT_H_PRIVATE*/
